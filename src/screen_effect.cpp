#include "screen_effect.h"

#include <atomic>
#include <string_view>

#include <rex/memory.h>
#include <rex/ppc/hook.h>
#include <rex/types.h>

#include "generated/default/condemned_funcs.h"

namespace condemned {
namespace {

std::atomic<bool> g_smooth{true};

// The shader takes the brightest pixel around each one, multiplies it by this value and squares it.
constexpr std::string_view kGain = "BleachBypass";
// Only the last fight asks for more than 1: it uses 3. With 0.8 and hard edges the picture is close to the
// one with 3 and smooth edges.
constexpr f32 kHighGain = 1.0f;
constexpr f32 kGainForHardEdges = 0.8f;

}  // namespace

void SetSmoothEdges(bool smooth) { g_smooth = smooth; }

}  // namespace condemned

// Sets a number of a material: renderer, material, name, value.
REX_DETOUR(sub_822747F8, u32,
           (u32 renderer, u32 material, rex::memory::MappedPtr<char> name, f32 value)) {
  if (value > condemned::kHighGain && !condemned::g_smooth && name &&
      name.GetHostPtr() == condemned::kGain) {
    value = condemned::kGainForHardEdges;
  }
  return original(renderer, material, name, value);
}
