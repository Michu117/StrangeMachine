// Mouse look.

#pragma once

#include <rex/hid/input_system.h>
#include <rex/setting.h>
#include <rex/types.h>

namespace condemned {

class ControlSettings : public rex::SettingOwner {
 public:
  ControlSettings() : SettingOwner("controls") {}

  REX_SETTING(bool, mouse_look, true, "The mouse turns the camera directly");
  REX_SETTING(f64, mouse_sensitivity, 1.0, "Mouse look sensitivity", rex::Range{0.05, 20.0});
};

// Call with null before the input system goes away.
void AttachMouseLook(rex::hid::IInputSystem* input, const ControlSettings* settings);

// The attached input system, or null.
rex::hid::IInputSystem* AttachedInput();

// True while the camera is being updated, which stops in menus.
bool IsPlaying();

}  // namespace condemned
