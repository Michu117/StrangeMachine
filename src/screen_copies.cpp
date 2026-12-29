// Fewer copies of the screen for the veils of light and shadow.

#include "screen_copies.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <span>

#include <rex/kernel/guest_memory.h>
#include <rex/kernel/title_runtime.h>
#include <rex/memory.h>
#include <rex/ppc/hook.h>

#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

using Words = rex::memory::MappedPtr<rex::be_u32>;

constexpr u32 kDevice = 0x831AA138;          // The game's Direct3D device.
constexpr u32 kScreenParameter = 0x831AB3A4;  // The shaders' tCurFrameMap.
constexpr u32 kParameterSlot = 12;            // Its low half is 0xFFFF when the shader has none.
constexpr u32 kParameterValue = 32;

// Inside the device.
constexpr u32 kDirty = 40;
constexpr u32 kPixelShader = 12944;
constexpr std::array<u32, 4> kBlendControl = {11640, 11672, 11676, 11680};
constexpr u32 kDirtyBlendHigh = 1u << 4;  // The first target, in the upper half of the mask.
constexpr u32 kDirtyBlendLow = 0x1C000000;  // The other three.

constexpr u32 kBlendNone = 0x00010001;      // Source * 1 + picture * 0.
constexpr u32 kBlendMultiply = 0x000A0008;  // Source * picture.

// Inside a pixel shader: where its code is and its size, after the object's own 52 bytes.
constexpr u32 kShaderCode = 12;
constexpr u32 kShaderCodeSize = 60;
constexpr u32 kVeilCodeSize = 252;
constexpr u64 kVeilCodeHash = 0xBE1F3482D2E3D8D9;

// A Direct3D texture, and the word that says which channels it gives.
constexpr u32 kTextureSize = 40;
constexpr u32 kTextureSwizzle = 28;
constexpr u32 kSwizzleMask = 0xFFF << 1;
constexpr u32 kSwizzleOnes = 0xB6D << 1;

std::atomic<bool> g_layered{true};

// Inside a group of translucent things, and whether a veil of it had its copy of the screen.
thread_local bool t_in_group = false;
thread_local bool t_copied = false;
thread_local bool t_skip_copy = false;

// What to put back after a veil was drawn without a copy.
struct Saved {
  bool active = false;
  u32 screen = 0;
  std::array<u32, kBlendControl.size()> blend{};
};
thread_local Saved t_saved;

REX_IMPORT(sub_8229BEB8, SetTextureParameter, u32(u32, u32));  // Texture, parameter.

// Reads and writes the game's memory next to a pointer that it gave us.
class Memory {
 public:
  explicit Memory(Words near)
      : base_(reinterpret_cast<u8*>(near.GetHostPtr()) - near.GetGuestAddress()) {}
  rex::be_u32& operator[](u32 address) const {
    return *reinterpret_cast<rex::be_u32*>(base_ + address);
  }

 private:
  u8* base_;
};

bool IsVeil(const Memory& memory, u32 shader) {
  if (!shader || memory[shader + kShaderCodeSize] != kVeilCodeSize) {
    return false;
  }
  const auto code = REX_GUEST_MEMORY()->GetReadOnlySpan(memory[shader + kShaderCode], kVeilCodeSize);
  if (!code) {
    return false;
  }
  u64 hash = 14695981039346656037ull;
  for (size_t i = 0; i < code->size(); i += sizeof(u32)) {
    hash = (hash ^ u32(*reinterpret_cast<const rex::be_u32*>(code->data() + i))) * 1099511628211ull;
  }
  return hash == kVeilCodeHash;
}

// A white texture: the header of the screen's one, with every channel set to one.
u32 GetWhite(const Memory& memory, u32 screen) {
  static const u32 white = [] {
    const auto address = REX_GUEST_MEMORY()->Allocate(
        kTextureSize, 16, rex::kernel::GuestProtect::kReadWrite, rex::kernel::GuestHeap::kSystem);
    return address ? *address : 0;
  }();
  if (white) {
    for (u32 at = 0; at < kTextureSize; at += sizeof(u32)) {
      memory[white + at] = u32(memory[screen + at]);
    }
    memory[white + kTextureSwizzle] =
        (u32(memory[screen + kTextureSwizzle]) & ~kSwizzleMask) | kSwizzleOnes;
  }
  return white;
}

void MarkBlend(const Memory& memory, u32 device) {
  memory[device + kDirty] = u32(memory[device + kDirty]) | kDirtyBlendHigh;
  memory[device + kDirty + 4] = u32(memory[device + kDirty + 4]) | kDirtyBlendLow;
}

// Makes the next draw multiply the picture instead of reading a copy of it.
bool MultiplyNext(const Memory& memory) {
  const u32 device = memory[kDevice];
  const u32 screen = memory[kScreenParameter + kParameterValue];
  if (!screen || memory[device + kBlendControl[0]] != kBlendNone) {
    return false;
  }
  const u32 white = GetWhite(memory, screen);
  if (!white) {
    return false;
  }
  t_saved.active = true;
  t_saved.screen = screen;
  for (size_t i = 0; i < kBlendControl.size(); ++i) {
    t_saved.blend[i] = memory[device + kBlendControl[i]];
    memory[device + kBlendControl[i]] = kBlendMultiply;
  }
  MarkBlend(memory, device);
  SetTextureParameter(white, kScreenParameter);
  return true;
}

void Restore(const Memory& memory) {
  if (!t_saved.active) {
    return;
  }
  t_saved.active = false;
  const u32 device = memory[kDevice];
  for (size_t i = 0; i < kBlendControl.size(); ++i) {
    memory[device + kBlendControl[i]] = t_saved.blend[i];
  }
  MarkBlend(memory, device);
  SetTextureParameter(t_saved.screen, kScreenParameter);
}

}  // namespace

void SetLayeredEffects(bool on) { g_layered = on; }

}  // namespace condemned

// Draws a group of translucent things from the farthest to the nearest.
REX_DETOUR(sub_822AB678, u32,
           (u32 group, condemned::Words view, u32 b, u32 c, u32 d, u32 e, u32 f, u32 g)) {
  const bool outer_group = condemned::t_in_group;
  const bool outer_copied = condemned::t_copied;
  condemned::t_in_group = true;
  condemned::t_copied = false;
  const u32 result = original(group, view, b, c, d, e, f, g);
  condemned::Restore(condemned::Memory(view));
  condemned::t_in_group = outer_group;
  condemned::t_copied = outer_copied;
  return result;
}

// Begins and ends a material. What a veil changed goes back before that, while its material is still
// the one that the parameters of the shaders belong to.
REX_DETOUR(sub_82296C38, u32, (condemned::Words material, u32 b, u32 c, u32 d)) {
  if (condemned::t_saved.active) {
    condemned::Restore(condemned::Memory(material));
  }
  return original(material, b, c, d);
}
REX_DETOUR(sub_82296D10, u32, (condemned::Words material)) {
  if (condemned::t_saved.active) {
    condemned::Restore(condemned::Memory(material));
  }
  return original(material);
}

// Begins a pass of a material, which sets its own blending.
REX_DETOUR(sub_82296038, u32, (condemned::Words material, u32 pass)) {
  if (condemned::t_saved.active) {
    condemned::Restore(condemned::Memory(material));
  }
  return original(material, pass);
}

// Sets what changes with each thing of a group, and copies the screen when its shader reads it.
REX_DETOUR(sub_822AB060, void, (u32 a, u32 b, u32 c, u32 d, condemned::Words view)) {
  const condemned::Memory memory(view);
  condemned::Restore(memory);
  if (condemned::t_in_group && !condemned::g_layered.load(std::memory_order_relaxed) &&
      (memory[condemned::kScreenParameter + condemned::kParameterSlot] & 0xFFFF) != 0xFFFF &&
      condemned::IsVeil(memory, memory[memory[condemned::kDevice] + condemned::kPixelShader])) {
    condemned::t_skip_copy = condemned::t_copied && condemned::MultiplyNext(memory);
    condemned::t_copied = true;
  }
  original(a, b, c, d, view);
  condemned::t_skip_copy = false;
}

// Copies the screen to the texture that the next effect reads.
REX_DETOUR(sub_82286258, u32, (u32 view, u32 flag)) {
  return condemned::t_skip_copy ? 1 : original(view, flag);
}
