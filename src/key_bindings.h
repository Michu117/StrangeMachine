// The keys of the game: their defaults, and changes by the player.

#pragma once

#include <array>
#include <span>
#include <string>
#include <string_view>

#include <rex/input_keys.h>
#include <rex/result.h>
#include <rex/settings_registry.h>
#include <rex/types.h>

#include "text.h"

namespace condemned {

struct KeyAction {
  const char* setting;    // Holds a list of keys. The first one that is not a menu key is shown.
  Text label;             // kCount for an action that the launcher does not show.
  const char* key;        // Default key.
  const char* menu_key;   // Also presses the button, for the menus, unless an action uses it.
  rex::VirtualKey pad;    // The button as the menus see it.
  u16 button;             // Its bit in the state of the pad, 0 for a trigger or a stick.
};

constexpr size_t kShownActions = 18;

// The shown actions come first, in the order of the launcher.
std::span<const KeyAction> GetKeyActions();

// Makes the keyboard and mouse a pad with the default keys of the PC version.
// The config file and the command line still override every key.
rex::Result<void> SetDefaultKeys(rex::SettingsRegistry& settings);

// The key of each shown action, by its SDK name.
using KeyList = std::array<std::string, kShownActions>;
KeyList GetKeys();

// Gives the action this key. An action that had it gets the old key of this one.
void ChangeKey(size_t action, std::string_view key);
void ResetKeys();

// True when a mouse button presses this action.
bool IsOnMouse(const KeyAction& action);

// The name to show for a key.
std::string GetKeyLabel(std::string_view key);

// The SDK name of the key or mouse button that went down in this ImGui frame, or empty.
std::string_view GetPressedKey();

}  // namespace condemned
