// Mouse look.

#pragma once

#include <string>

#include <rex/hid/input_system.h>
#include <rex/setting.h>
#include <rex/types.h>

namespace condemned {

class ControlSettings : public rex::SettingOwner {
 public:
  ControlSettings() : SettingOwner("controls") {}

  REX_SETTING(bool, mouse_look, true, "The mouse turns the camera directly");
  REX_SETTING(f64, mouse_sensitivity, 1.0, "Mouse look sensitivity", rex::Range{0.05, 20.0});
  REX_SETTING(f64, touch_sensitivity, 1.0, "How fast a finger on the screen turns the camera",
              rex::Range{0.1, 5.0});
  REX_SETTING(f64, touch_size, 1.0, "Size of the touch controls", rex::Range{0.6, 1.4});
  REX_SETTING(std::string, touch_layout, "", "Touch buttons that the player moved");
  REX_SETTING(f64, touch_opacity, 0.8, "How solid the touch controls are", rex::Range{0.1, 1.0});
};

// Call with null before the input system goes away.
void AttachMouseLook(rex::hid::IInputSystem* input, const ControlSettings* settings);

// The attached input system, or null.
rex::hid::IInputSystem* AttachedInput();
// The attached settings, or null.
const ControlSettings* AttachedSettings();

// True while the camera is being updated, which stops in menus.
bool IsPlaying();

}  // namespace condemned
