// Escape, mouse buttons and wheel in the menus.
//
// The menus are XUI scenes that read pad keystrokes, and take both A and Start
// as accept. Escape is bound to Start to pause the game, so in a menu it is
// turned into B, which goes back. Mouse clicks and the wheel become keystrokes.

#include <array>
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <utility>

#include <rex/hid/pad.h>
#include <rex/memory.h>
#include <rex/ppc/hook.h>
#include <rex/xam/input.h>

#include "generated/default/condemned_funcs.h"
#include "mouse_look.h"

namespace condemned {
namespace {

using rex::MouseButton;
using rex::VirtualKey;

constexpr u32 kSuccess = 0;
constexpr u32 kErrorEmpty = 0x10D2;
constexpr u16 kKeyDown = 0x0001;
constexpr u16 kKeyUp = 0x0002;

struct Stroke {
  VirtualKey key;
  u16 flags;
};

std::mutex g_mutex;
std::deque<Stroke> g_strokes;
bool g_escape_down = false;
bool g_escape_is_back = false;  // Chosen when Escape goes down, kept until the next press.
bool g_back_held = false;       // The menu saw B go down for Escape and waits for it to go up.
std::array<bool, 2> g_buttons{};

// Requires g_mutex.
void UpdateEscape(const rex::hid::IInputSystem& input) {
  const bool down = input.IsKeyDown(VirtualKey::kEscape);
  if (down && !g_escape_down) {
    g_escape_is_back = !IsPlaying();
  }
  g_escape_down = down;
}

// Requires g_mutex.
void QueueMouse(rex::hid::IInputSystem& input) {
  static constexpr std::array<std::pair<MouseButton, VirtualKey>, 2> kMap = {{
      {MouseButton::kLeft, VirtualKey::kXInputPadA},
      {MouseButton::kRight, VirtualKey::kXInputPadB},
  }};
  const bool playing = IsPlaying();
  for (size_t i = 0; i < kMap.size(); ++i) {
    const bool down = input.IsButtonDown(kMap[i].first);
    // A press made during play belongs to the game, but a release always ends a menu press.
    if (down != g_buttons[i] && (!playing || !down)) {
      g_strokes.push_back({kMap[i].second, down ? kKeyDown : kKeyUp});
    }
    g_buttons[i] = down;
  }
  const i32 wheel = input.TakeWheel();
  if (playing) {
    return;
  }
  const VirtualKey key = wheel > 0 ? VirtualKey::kXInputPadDPadUp : VirtualKey::kXInputPadDPadDown;
  for (i32 i = 0; i < std::min(std::abs(wheel), 8); ++i) {
    g_strokes.push_back({key, kKeyDown});
    g_strokes.push_back({key, kKeyUp});
  }
}

// The mouse buttons are also triggers and a shoulder of the pad, which change
// values in a menu. True for the press of such a button made with the mouse.
bool IsMousePadPress(const rex::hid::IInputSystem& input, VirtualKey key) {
  if (IsPlaying()) {
    return false;
  }
  switch (key) {
    case VirtualKey::kXInputPadRTrigger:
    case VirtualKey::kXInputPadLTrigger:
    case VirtualKey::kXInputPadLShoulder:
      return input.IsAnyButtonDown();
    default:
      return false;
  }
}

}  // namespace
}  // namespace condemned

// XInputGetState
REX_DETOUR(sub_826BB5E0, u32, (u32 user, rex::memory::MappedPtr<rex::xam::X_INPUT_STATE> state)) {
  const u32 result = original(user, state);
  auto* input = condemned::AttachedInput();
  if (input && result == condemned::kSuccess && state) {
    std::lock_guard lock(condemned::g_mutex);
    condemned::UpdateEscape(*input);
    const u16 buttons = state->gamepad.buttons;
    if (condemned::g_escape_down && condemned::g_escape_is_back &&
        (buttons & rex::hid::kPadStart)) {
      state->gamepad.buttons =
          static_cast<u16>((buttons & ~rex::hid::kPadStart) | rex::hid::kPadB);
    }
    if (!condemned::IsPlaying() && input->IsAnyButtonDown()) {
      state->gamepad.left_trigger = 0;
      state->gamepad.right_trigger = 0;
    }
  }
  return result;
}

// XInputGetKeystroke
REX_DETOUR(sub_826BB640, u32,
           (u32 user, u32 flags, rex::memory::MappedPtr<rex::xam::X_INPUT_KEYSTROKE> stroke)) {
  using rex::VirtualKey;
  const u32 result = original(user, flags, stroke);
  auto* input = condemned::AttachedInput();
  if (!input || !stroke) {
    return result;
  }
  std::lock_guard lock(condemned::g_mutex);
  condemned::UpdateEscape(*input);
  condemned::QueueMouse(*input);
  const bool dropped =
      result == condemned::kSuccess && !(stroke->flags & condemned::kKeyUp) &&
      condemned::IsMousePadPress(
          *input, static_cast<VirtualKey>(static_cast<u16>(stroke->virtual_key)));
  if (result == condemned::kSuccess && !dropped) {
    const bool up = stroke->flags & condemned::kKeyUp;
    const bool back = up ? condemned::g_back_held
                         : condemned::g_escape_down && condemned::g_escape_is_back;
    if (stroke->virtual_key == static_cast<u16>(VirtualKey::kXInputPadStart) && back) {
      stroke->virtual_key = static_cast<u16>(VirtualKey::kXInputPadB);
      condemned::g_back_held = !up;
    }
    return result;
  }
  if (!dropped && result != condemned::kErrorEmpty) {
    return result;
  }
  if (condemned::g_strokes.empty()) {
    return condemned::kErrorEmpty;
  }
  const condemned::Stroke next = condemned::g_strokes.front();
  condemned::g_strokes.pop_front();
  *stroke = {};
  stroke->virtual_key = static_cast<u16>(next.key);
  stroke->flags = next.flags;
  return condemned::kSuccess;
}
