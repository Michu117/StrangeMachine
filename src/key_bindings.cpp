// The keys of the game: their defaults, and changes by the player.

#include "key_bindings.h"

#include <algorithm>
#include <utility>
#include <vector>

#include <imgui.h>

#include <rex/hid/pad.h>

namespace condemned {
namespace {

using rex::VirtualKey;

// From ProfileDatabase\Defaults.Gamdb00p of the PC version, through the button that has the same
// action in the Xbox version. Leaning (Q, E) has no button.
constexpr KeyAction kActions[] = {
    {"hid.keybind_lstick_up", Text::kForward, "W", "", VirtualKey::kXInputPadLThumbUp, 0},
    {"hid.keybind_lstick_down", Text::kBackward, "S", "", VirtualKey::kXInputPadLThumbDown, 0},
    {"hid.keybind_lstick_left", Text::kLeft, "A", "", VirtualKey::kXInputPadLThumbLeft, 0},
    {"hid.keybind_lstick_right", Text::kRight, "D", "", VirtualKey::kXInputPadLThumbRight, 0},
    {"hid.keybind_lstick_press", Text::kRun, "Shift", "", VirtualKey::kXInputPadLThumbPress,
     rex::hid::kPadLeftThumb},
    {"hid.keybind_a", Text::kUse, "E", "Return", VirtualKey::kXInputPadA, rex::hid::kPadA},
    {"hid.keybind_b", Text::kFlashlight, "F", "Backspace", VirtualKey::kXInputPadB,
     rex::hid::kPadB},
    {"hid.keybind_x", Text::kTools, "T", "", VirtualKey::kXInputPadX, rex::hid::kPadX},
    {"hid.keybind_y", Text::kAmmo, "R", "", VirtualKey::kXInputPadY, rex::hid::kPadY},
    {"hid.keybind_right_trigger", Text::kAttack, "LMB", "", VirtualKey::kXInputPadRTrigger, 0},
    {"hid.keybind_left_trigger", Text::kBlock, "RMB", "", VirtualKey::kXInputPadLTrigger, 0},
    {"hid.keybind_rstick_press", Text::kKick, "Space", "", VirtualKey::kXInputPadRThumbPress,
     rex::hid::kPadRightThumb},
    {"hid.keybind_left_shoulder", Text::kTaser, "MMB", "", VirtualKey::kXInputPadLShoulder,
     rex::hid::kPadLeftShoulder},
    {"hid.keybind_right_shoulder", Text::kMelee, "Tab", "", VirtualKey::kXInputPadRShoulder,
     rex::hid::kPadRightShoulder},
    {"hid.keybind_dpad_up", Text::kFinish1, "1", "Up", VirtualKey::kXInputPadDPadUp,
     rex::hid::kPadDPadUp},
    {"hid.keybind_dpad_right", Text::kFinish2, "2", "Right", VirtualKey::kXInputPadDPadRight,
     rex::hid::kPadDPadRight},
    {"hid.keybind_dpad_down", Text::kFinish3, "3", "Down", VirtualKey::kXInputPadDPadDown,
     rex::hid::kPadDPadDown},
    {"hid.keybind_dpad_left", Text::kFinish4, "4", "Left", VirtualKey::kXInputPadDPadLeft,
     rex::hid::kPadDPadLeft},
    // Not shown. The launcher never gives Escape to an action.
    {"hid.keybind_back", Text::kCount, "", "Z", VirtualKey::kXInputPadBack, rex::hid::kPadBack},
    {"hid.keybind_start", Text::kCount, "", "Escape", VirtualKey::kXInputPadStart,
     rex::hid::kPadStart},
};
static_assert(kActions[kShownActions - 1].label != Text::kCount &&
              kActions[kShownActions].label == Text::kCount);

std::vector<std::string> Split(const std::string& list) {
  std::vector<std::string> items;
  for (size_t start = 0; start <= list.size() && !list.empty();) {
    const size_t end = std::min(list.find(',', start), list.size());
    items.push_back(list.substr(start, end - start));
    start = end + 1;
  }
  return items;
}

std::vector<std::string> GetList(const KeyAction& action) {
  const auto setting = REX_SETTINGS().Find(action.setting);
  return setting ? Split((*setting)->GetText()) : std::vector<std::string>();
}

std::string Join(const KeyAction& action, const std::string& key, const KeyList& used) {
  const std::string_view menu = action.menu_key;
  if (menu.empty() || std::ranges::find(used, menu) != used.end()) {
    return key;
  }
  return key.empty() ? std::string(menu) : key + "," + std::string(menu);
}

KeyList GetDefaults() {
  KeyList keys;
  for (size_t i = 0; i < kShownActions; ++i) {
    keys[i] = kActions[i].key;
  }
  return keys;
}

void SetKeys(const KeyList& keys) {
  for (size_t i = 0; i < std::size(kActions); ++i) {
    const std::string list = Join(kActions[i], i < kShownActions ? keys[i] : std::string(), keys);
    const auto setting = REX_SETTINGS().Find(kActions[i].setting);
    if (setting && (*setting)->GetText() != list) {
      static_cast<void>((*setting)->SetText(rex::SettingLayer::kRuntime, list));
    }
  }
}

// ImGui has separate keys for the two sides of the keyboard. The game takes either side.
constexpr std::pair<ImGuiKey, std::string_view> kKeyNames[] = {
    {ImGuiKey_MouseLeft, "LMB"},
    {ImGuiKey_MouseRight, "RMB"},
    {ImGuiKey_MouseMiddle, "MMB"},
    {ImGuiKey_MouseX1, "Mouse4"},
    {ImGuiKey_MouseX2, "Mouse5"},
    {ImGuiKey_LeftShift, "Shift"},
    {ImGuiKey_RightShift, "Shift"},
    {ImGuiKey_LeftCtrl, "Control"},
    {ImGuiKey_RightCtrl, "Control"},
    {ImGuiKey_LeftAlt, "Alt"},
    {ImGuiKey_RightAlt, "Alt"},
    {ImGuiKey_Tab, "Tab"},
    {ImGuiKey_LeftArrow, "Left"},
    {ImGuiKey_RightArrow, "Right"},
    {ImGuiKey_UpArrow, "Up"},
    {ImGuiKey_DownArrow, "Down"},
    {ImGuiKey_PageUp, "PageUp"},
    {ImGuiKey_PageDown, "PageDown"},
    {ImGuiKey_Home, "Home"},
    {ImGuiKey_End, "End"},
    {ImGuiKey_Insert, "Insert"},
    {ImGuiKey_Delete, "Delete"},
    {ImGuiKey_Backspace, "Backspace"},
    {ImGuiKey_Space, "Space"},
    {ImGuiKey_Enter, "Return"},
    {ImGuiKey_Apostrophe, "Quote"},
    {ImGuiKey_Comma, "Comma"},
    {ImGuiKey_Minus, "Minus"},
    {ImGuiKey_Period, "Period"},
    {ImGuiKey_Slash, "Slash"},
    {ImGuiKey_Semicolon, "Semicolon"},
    {ImGuiKey_Equal, "Plus"},
    {ImGuiKey_LeftBracket, "LBracket"},
    {ImGuiKey_Backslash, "Backslash"},
    {ImGuiKey_RightBracket, "RBracket"},
    {ImGuiKey_GraveAccent, "Backtick"},
    {ImGuiKey_CapsLock, "CapsLock"},
    {ImGuiKey_KeypadDecimal, "NumpadPeriod"},
    {ImGuiKey_KeypadDivide, "NumpadSlash"},
    {ImGuiKey_KeypadMultiply, "NumpadStar"},
    {ImGuiKey_KeypadSubtract, "NumpadMinus"},
    {ImGuiKey_KeypadAdd, "NumpadPlus"},
};

constexpr std::pair<std::string_view, Text> kLabels[] = {
    {"LMB", Text::kLeftButton},    {"RMB", Text::kRightButton}, {"MMB", Text::kMiddleButton},
    {"Mouse4", Text::kButton4},    {"Mouse5", Text::kButton5},  {"Space", Text::kSpace},
    {"Return", Text::kEnter},      {"Up", Text::kArrowUp},      {"Down", Text::kArrowDown},
    {"Left", Text::kArrowLeft},    {"Right", Text::kArrowRight},
};

constexpr std::string_view kLetters[] = {"A", "B", "C", "D", "E", "F", "G", "H", "I",
                                         "J", "K", "L", "M", "N", "O", "P", "Q", "R",
                                         "S", "T", "U", "V", "W", "X", "Y", "Z"};
constexpr std::string_view kDigits[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
constexpr std::string_view kPad[] = {"Numpad0", "Numpad1", "Numpad2", "Numpad3", "Numpad4",
                                     "Numpad5", "Numpad6", "Numpad7", "Numpad8", "Numpad9"};

}  // namespace

std::span<const KeyAction> GetKeyActions() {
  return kActions;
}

rex::Result<void> SetDefaultKeys(rex::SettingsRegistry& settings) {
  const auto set = [&](const char* name, const std::string& value) {
    return settings.SetText(rex::SettingLayer::kTitle, name, value);
  };
  if (auto result = set("hid.mnk_mode", "true"); !result) {
    return result;
  }
  // The camera takes the mouse directly, and the defaults of the SDK here are the arrows.
  for (const char* name : {"hid.keybind_rstick_up", "hid.keybind_rstick_down",
                           "hid.keybind_rstick_left", "hid.keybind_rstick_right"}) {
    if (auto result = set(name, ""); !result) {
      return result;
    }
  }
  const KeyList keys = GetDefaults();
  for (const KeyAction& action : kActions) {
    if (auto result = set(action.setting, Join(action, action.key, keys)); !result) {
      return result;
    }
  }
  return {};
}

KeyList GetKeys() {
  KeyList keys;
  for (size_t i = 0; i < kShownActions; ++i) {
    const std::vector<std::string> list = GetList(kActions[i]);
    const auto own = std::ranges::find_if(
        list, [&](const std::string& key) { return key != kActions[i].menu_key; });
    keys[i] = own != list.end() ? *own : list.empty() ? std::string() : list.front();
  }
  return keys;
}

void ChangeKey(size_t action, std::string_view key) {
  KeyList keys = GetKeys();
  const auto owner = std::ranges::find(keys, key);
  if (owner != keys.end()) {
    *owner = keys[action];
  }
  keys[action] = key;
  SetKeys(keys);
}

void ResetKeys() {
  SetKeys(GetDefaults());
}

bool IsOnMouse(const KeyAction& action) {
  return std::ranges::any_of(GetList(action), [](const std::string& key) {
    return key == "LMB" || key == "RMB" || key == "MMB" || key == "Mouse4" || key == "Mouse5";
  });
}

std::string GetKeyLabel(std::string_view key) {
  const auto label = std::ranges::find(kLabels, key, &std::pair<std::string_view, Text>::first);
  return label != std::end(kLabels) ? GetText(label->second) : std::string(key);
}

std::string_view GetPressedKey() {
  for (const auto& [key, name] : kKeyNames) {
    if (ImGui::IsKeyPressed(key, false)) {
      return name;
    }
  }
  const auto find = [](ImGuiKey first, std::span<const std::string_view> names) {
    for (size_t i = 0; i < names.size(); ++i) {
      if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(first + static_cast<int>(i)), false)) {
        return names[i];
      }
    }
    return std::string_view();
  };
  for (const auto& found :
       {find(ImGuiKey_A, kLetters), find(ImGuiKey_0, kDigits), find(ImGuiKey_Keypad0, kPad)}) {
    if (!found.empty()) {
      return found;
    }
  }
  return {};
}

}  // namespace condemned
