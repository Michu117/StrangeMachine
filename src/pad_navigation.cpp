// Lets a gamepad move through our own windows.

#include "pad_navigation.h"

#include <array>
#include <utility>

#include <rex/hid/pad.h>

namespace condemned {
namespace {

constexpr i16 kStickLimit = 16000;  // About half way.

constexpr std::array<std::pair<ImGuiKey, u16>, 6> kButtons = {{
    {ImGuiKey_GamepadDpadUp, rex::hid::kPadDPadUp},
    {ImGuiKey_GamepadDpadDown, rex::hid::kPadDPadDown},
    {ImGuiKey_GamepadDpadLeft, rex::hid::kPadDPadLeft},
    {ImGuiKey_GamepadDpadRight, rex::hid::kPadDPadRight},
    {ImGuiKey_GamepadFaceDown, rex::hid::kPadA},
    {ImGuiKey_GamepadFaceRight, rex::hid::kPadB},
}};

void Feed(ImGuiIO& io, u16 buttons) {
  for (const auto& [key, button] : kButtons) {
    io.AddKeyEvent(key, (buttons & button) != 0);
  }
}

}  // namespace

void FeedPad(ImGuiIO& io, rex::hid::IInputSystem& input) {
  io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
  u16 buttons = 0;
  // The keyboard and mouse are also a pad, and ImGui already has their keys.
  if (!input.IsAnyKeyDown() && !input.IsAnyButtonDown()) {
    if (const auto reading = input.GetState(0)) {
      const rex::hid::PadState& state = reading->state;
      buttons = state.buttons;
      // The stick moves like the directional pad.
      buttons |= state.thumb_ly > kStickLimit ? rex::hid::kPadDPadUp : 0;
      buttons |= state.thumb_ly < -kStickLimit ? rex::hid::kPadDPadDown : 0;
      buttons |= state.thumb_lx < -kStickLimit ? rex::hid::kPadDPadLeft : 0;
      buttons |= state.thumb_lx > kStickLimit ? rex::hid::kPadDPadRight : 0;
    }
  }
  Feed(io, buttons);
}

void ReleasePad(ImGuiIO& io) { Feed(io, 0); }

}  // namespace condemned
