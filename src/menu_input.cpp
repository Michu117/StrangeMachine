// Escape, mouse buttons and wheel in the menus.
//
// The menus are XUI scenes that read pad keystrokes, and take both A and Start
// as accept. Escape is bound to Start to pause the game, so in a menu it is
// turned into B, which goes back. Mouse clicks and the wheel become keystrokes, and
// the pointer selects the item below it.
//
// The Xbox main menu has no way to leave the game. When no menu handles Escape,
// as in the main menu, a prompt offers to quit.

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <deque>
#include <iterator>
#include <mutex>
#include <utility>
#include <vector>

#include <rex/hid/pad.h>
#include <rex/memory.h>
#include <rex/ppc/hook.h>
#include <rex/xam/input.h>

#include "generated/default/condemned_funcs.h"
#include "key_bindings.h"
#include "menu_input.h"
#include "away.h"
#include "menu_overlay.h"
#include "mouse_look.h"
#include "touch_controls.h"
#include "xui.h"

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

std::atomic<rex::ui::IUISystem*> g_ui{nullptr};
std::atomic<MenuOverlay*> g_overlay{nullptr};

std::mutex g_mutex;
std::deque<Stroke> g_strokes;
bool g_escape_down = false;
bool g_escape_is_back = false;  // Chosen when Escape goes down, kept until the next press.
bool g_back_held = false;       // The menu saw B go down for Escape and waits for it to go up.
std::array<bool, 2> g_buttons{};
std::vector<KeyAction> g_mouse_actions;  // Pressed by a mouse button.
bool g_finger_click = false;     // A finger came up and its item gets the click.
bool g_click_from_menu = false;  // A mouse button went down outside play and is still down.

// The pointer, on the canvas of the menus. It shows after the mouse moves in a menu
// and hides when a key or a pad is used.
bool g_pointer_active = false;
u32 g_dragged_slider = 0;
std::chrono::steady_clock::time_point g_last_drag;
f32 g_pointer_x = kCanvasWidth / 2;
f32 g_pointer_y = kCanvasHeight / 2;

// XUIMessage: size, message, handled, data, data size.
constexpr u32 kMessageKeyDown = 36;

// True while a menu gets the press of Escape, on the thread that sends it.
thread_local bool t_sending_escape = false;
thread_local bool t_pad_back = false;  // The same for B of a real pad.
bool g_pad_hidden = false;  // Under g_mutex.

// Requires g_mutex.
void UpdateEscape(const rex::hid::IInputSystem& input) {
  const bool down = input.IsKeyDown(VirtualKey::kEscape);
  if (down && !g_escape_down) {
    g_escape_is_back = !IsPlaying();
  }
  g_escape_down = down;
}

void Press(VirtualKey key) {
  g_strokes.push_back({key, kKeyDown});
  g_strokes.push_back({key, kKeyUp});
}

// Requires g_mutex.
void HidePointer() {
  g_pointer_active = false;
  if (auto* overlay = g_overlay.load(std::memory_order_acquire)) {
    overlay->HidePointer();
  }
}

// Requires g_mutex. True when the pointer moved.
bool MovePointer(rex::hid::IInputSystem& input) {
  auto* overlay = g_overlay.load(std::memory_order_acquire);
  const auto motion = input.TakeMotion();
  const f32 width = overlay ? overlay->GetPictureWidth() : 0.0f;
  if ((motion.dx == 0.0f && motion.dy == 0.0f) || width <= 0.0f) {
    return false;
  }
  const f32 scale = kCanvasWidth / width;
  g_pointer_x = std::clamp(g_pointer_x + motion.dx * scale, 0.0f, kCanvasWidth - 1);
  g_pointer_y = std::clamp(g_pointer_y + motion.dy * scale, 0.0f, kCanvasHeight - 1);
  g_pointer_active = true;
  overlay->ShowPointer(g_pointer_x, g_pointer_y);
  return true;
}

// A list is moved with presses, one round at a time: the next look waits until the game has used them
// and shows the new place. Requires g_mutex.
constexpr auto kListSettles = std::chrono::milliseconds(90);
std::chrono::steady_clock::time_point g_list_moved;
bool g_list_wanted = false;  // The list is not yet where the pointer is.
bool g_list_click = false;   // Accept the entry once it is.

void UpdateList(xui::Menu& menu) {
  const auto now = std::chrono::steady_clock::now();
  if (!g_strokes.empty()) {
    g_list_moved = now;
    return;
  }
  if (!g_list_wanted || now - g_list_moved < kListSettles) {
    return;
  }
  const xui::Item item = menu.GetItemAt(g_pointer_x, g_pointer_y);
  for (int i = 0; item.in_list && i < std::min(std::abs(item.steps), 12); ++i) {
    Press(item.steps > 0 ? VirtualKey::kXInputPadDPadDown : VirtualKey::kXInputPadDPadUp);
  }
  if (item.steps == 0) {
    g_list_wanted = false;
    if (std::exchange(g_list_click, false) && item.in_list) {
      Press(VirtualKey::kXInputPadA);
    }
  }
}

void Select(xui::Menu& menu, const xui::Item& item) {
  g_list_wanted = item.in_list;
  if (!item.in_list) {
    g_list_click = false;
    menu.Select(item);
  }
}

// Requires g_mutex.
void Click(u8* memory) {
  xui::Menu menu(memory);
  if (!g_pointer_active || !menu.HasItems()) {
    // Nothing to point at, such as the title screen.
    Press(VirtualKey::kXInputPadA);
    return;
  }
  if (menu.IsBackAt(g_pointer_x, g_pointer_y)) {
    Press(VirtualKey::kXInputPadB);
    return;
  }
  const xui::Item item = menu.GetItemAt(g_pointer_x, g_pointer_y);
  if (!item.handle) {
    if (menu.HasOneItem()) {
      Press(VirtualKey::kXInputPadA);
    }
    return;
  }
  Select(menu, item);
  if (item.in_list) {
    g_list_click = true;
    return;
  }
  if (item.kind == xui::ItemKind::kSlider) {
    if (menu.IsOnSliderLine(item.handle, g_pointer_x, g_pointer_y)) {
      g_dragged_slider = item.handle;
    }
  } else if (item.kind == xui::ItemKind::kChoice) {
    Press(g_pointer_x < item.center_x ? VirtualKey::kXInputPadDPadLeft
                                      : VirtualKey::kXInputPadDPadRight);
  } else {
    Press(VirtualKey::kXInputPadA);
  }
}

// Requires g_mutex. Runs on the thread of the menus.
void UpdateMouse(rex::hid::IInputSystem& input, u8* memory) {
  const bool left = input.IsButtonDown(MouseButton::kLeft);
  const bool right = input.IsButtonDown(MouseButton::kRight);
  bool left_pressed = left && !std::exchange(g_buttons[0], left);
  const touch::MenuFinger finger = touch::TakeMenuFinger();
  const bool right_pressed = right && !std::exchange(g_buttons[1], right);
  g_buttons = {left, right};

  if (!left && !finger.down && !finger.released) {
    g_dragged_slider = 0;
  }

  if (IsPlaying()) {
    g_dragged_slider = 0;
    // The camera takes the motion.
    HidePointer();
    input.TakeWheel();
    return;
  }
  auto* ui = g_ui.load(std::memory_order_acquire);
  if (ui && ui->IsExclusiveInputActive()) {
    // The mouse is for the overlay above the menu.
    // A button still held when it closes is not a new press.
    g_buttons = {true, true};
    input.TakeMotion();
    input.TakeWheel();
    return;
  }
  if (touch::IsActive()) {
    if (xui::Menu(memory).HasItems()) {
      for (const VirtualKey key : touch::UpdateMenu()) {
        Press(key);
      }
    }
    if (touch::HoldsButton()) {
      input.TakeMotion();
      return;
    }
  }
  bool moved = MovePointer(input);
  // The motion of a finger is not a way from the last place: it points at where it is.
  if (auto* overlay = g_overlay.load(std::memory_order_acquire);
      overlay && touch::IsActive() && xui::Menu(memory).HasItems()) {
    // A list needs a moment to select what the finger is on, so the click comes when it goes up. A
    // slider is taken at once.
    left_pressed = std::exchange(g_finger_click, finger.released && !g_dragged_slider);
    moved = finger.moved;
    if (moved) {
      g_pointer_x = std::clamp(overlay->ToCanvasX(finger.x), 0.0f, kCanvasWidth - 1);
      g_pointer_y = std::clamp(overlay->ToCanvasY(finger.y), 0.0f, kCanvasHeight - 1);
      g_pointer_active = true;
    }
  }
  if (g_dragged_slider) {
    // Leave time for the thumb to get to its new place.
    const auto now = std::chrono::steady_clock::now();
    if (now - g_last_drag >= std::chrono::milliseconds(80)) {
      g_last_drag = now;
      xui::Menu menu(memory);
      if (menu) {
        menu.DragSlider(g_dragged_slider, g_pointer_x);
      }
    }
  } else if (moved) {
    xui::Menu menu(memory);
    Select(menu, menu.GetItemAt(g_pointer_x, g_pointer_y));
  }
  if (left_pressed) {
    Click(memory);
  } else if (finger.pressed && touch::IsActive()) {
    xui::Menu menu(memory);
    const xui::Item item = menu.HasItems() ? menu.GetItemAt(g_pointer_x, g_pointer_y) : xui::Item{};
    if (item.handle && item.kind == xui::ItemKind::kSlider &&
        menu.IsOnSliderLine(item.handle, g_pointer_x, g_pointer_y)) {
      g_dragged_slider = item.handle;
    }
  }
  if (right_pressed) {
    Press(VirtualKey::kXInputPadB);
  }
  if (g_list_wanted) {
    xui::Menu menu(memory);
    UpdateList(menu);
  }
  const i32 wheel = input.TakeWheel();
  const VirtualKey key = wheel > 0 ? VirtualKey::kXInputPadDPadUp : VirtualKey::kXInputPadDPadDown;
  for (i32 i = 0; i < std::min(std::abs(wheel), 8); ++i) {
    Press(key);
  }
}

// True while a pad answers the quit question, and after that until its buttons are released.
bool HidesPad(rex::hid::IInputSystem& input) {
  const auto* overlay = g_overlay.load(std::memory_order_acquire);
  if (overlay && overlay->IsPadAnswering()) {
    g_pad_hidden = true;
  } else if (g_pad_hidden) {
    const auto reading = input.GetState(0);
    g_pad_hidden = reading && reading->state.buttons != 0;
  }
  return g_pad_hidden;
}

// The mouse buttons are also buttons of the pad, by default the triggers and a shoulder, which
// change values in a menu. True for the press of such a button made with the mouse.
bool IsMousePadPress(const rex::hid::IInputSystem& input, VirtualKey key) {
  if (IsPlaying()) {
    return false;
  }
  return input.IsAnyButtonDown() &&
         std::ranges::find(g_mouse_actions, key, &KeyAction::pad) != g_mouse_actions.end();
}

// Requires g_mutex. Leaves out the buttons that the mouse presses.
void DropMouseButtons(rex::xam::X_INPUT_GAMEPAD& pad) {
  for (const KeyAction& action : g_mouse_actions) {
    pad.buttons = static_cast<u16>(pad.buttons & ~action.button);
    if (action.pad == VirtualKey::kXInputPadLTrigger) {
      pad.left_trigger = 0;
    } else if (action.pad == VirtualKey::kXInputPadRTrigger) {
      pad.right_trigger = 0;
    }
  }
}

bool IsUsed(const rex::xam::X_INPUT_GAMEPAD& pad) {
  return pad.buttons || pad.left_trigger || pad.right_trigger || pad.thumb_lx || pad.thumb_ly ||
         pad.thumb_rx || pad.thumb_ry;
}

}  // namespace

void AttachMenuInput(rex::ui::IUISystem* ui, MenuOverlay* overlay) {
  g_overlay.store(overlay, std::memory_order_release);
  g_ui.store(ui, std::memory_order_release);
  if (ui) {
    std::lock_guard lock(g_mutex);
    g_mouse_actions.clear();
    std::ranges::copy_if(GetKeyActions(), std::back_inserter(g_mouse_actions), IsOnMouse);
  } else {
    // The game can start again after the launcher: leave no key or button held.
    std::lock_guard lock(g_mutex);
    g_strokes.clear();
    g_escape_down = g_escape_is_back = g_back_held = false;
    g_buttons = {};
    g_click_from_menu = false;
    g_pad_hidden = false;
    g_pointer_active = false;
    g_dragged_slider = 0;
  }
}

}  // namespace condemned

// XInputGetState
REX_DETOUR(sub_826BB5E0, u32, (u32 user, rex::memory::MappedPtr<rex::xam::X_INPUT_STATE> state)) {
  condemned::away::WaitUntilBack();
  const u32 result = original(user, state);
  auto* input = condemned::AttachedInput();
  if (input && result == condemned::kSuccess && state) {
    std::lock_guard lock(condemned::g_mutex);
    if (condemned::HidesPad(*input)) {
      state->gamepad = {};
      return result;
    }
    condemned::UpdateEscape(*input);
    const u16 buttons = state->gamepad.buttons;
    if (condemned::g_escape_down && condemned::g_escape_is_back &&
        (buttons & rex::hid::kPadStart)) {
      state->gamepad.buttons =
          static_cast<u16>((buttons & ~rex::hid::kPadStart) | rex::hid::kPadB);
    }
    // A click that starts in a menu must not fire when the menu closes. Until then the
    // triggers have to pass: scenes with a fixed camera look like a menu to IsPlaying, and in
    // the last choice of the game the player has to shoot. The menus only read keystrokes.
    if (!input->IsAnyButtonDown()) {
      condemned::g_click_from_menu = false;
    } else if (!condemned::IsPlaying()) {
      condemned::g_click_from_menu = true;
    } else if (condemned::g_click_from_menu) {
      condemned::DropMouseButtons(state->gamepad);
    }
    if (condemned::touch::IsActive()) {
      if (condemned::touch::HasPlayButtons()) {
        // The first finger is a mouse too.
        condemned::DropMouseButtons(state->gamepad);
        if (condemned::IsUsed(state->gamepad) && !condemned::touch::HasFinger()) {
          condemned::touch::Deactivate();
        }
      }
      condemned::touch::AddTo(state->gamepad);
      if (condemned::touch::TakePause()) {
        condemned::Press(rex::VirtualKey::kXInputPadStart);
      }
    }
  }
  return result;
}

// XInputGetKeystroke
REX_DETOUR(sub_826BB640, u32,
           (u32 user, u32 flags, rex::memory::MappedPtr<rex::xam::X_INPUT_KEYSTROKE> stroke)) {
  using rex::VirtualKey;
  const u32 result = original(user, flags, stroke);
  condemned::t_sending_escape = condemned::t_pad_back = false;
  auto* input = condemned::AttachedInput();
  if (!input || !stroke) {
    return result;
  }
  std::lock_guard lock(condemned::g_mutex);
  if (condemned::HidesPad(*input)) {
    // Releases pass, so that the menus hold no button.
    return result == condemned::kSuccess && !(stroke->flags & condemned::kKeyUp)
               ? condemned::kErrorEmpty
               : result;
  }
  condemned::UpdateEscape(*input);
  // Guest memory is mapped in one piece, so any translated pointer gives its start.
  condemned::UpdateMouse(*input, reinterpret_cast<u8*>(&*stroke) - static_cast<u32>(stroke));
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
    // B of a real pad leaves the main menu too. The keyboard is a pad as well, and it has Escape.
    condemned::t_pad_back = !back && !up && !condemned::IsPlaying() && !input->IsAnyKeyDown() &&
                            stroke->virtual_key == static_cast<u16>(VirtualKey::kXInputPadB);
    condemned::t_sending_escape = (back && !up) || condemned::t_pad_back;
    if (!up) {
      condemned::HidePointer();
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

// XUI: sends a message to an element, then to its parents until one handles it.
REX_DETOUR(sub_82C86208, u32, (u32 object, rex::memory::MappedPtr<rex::be_u32> message)) {
  const u32 result = original(object, message);
  if (condemned::t_sending_escape && message && message[1] == condemned::kMessageKeyDown) {
    condemned::t_sending_escape = false;
    if (message[2] == 0u) {
      if (auto* overlay = condemned::g_overlay.load(std::memory_order_acquire)) {
        overlay->AskToQuit(condemned::t_pad_back);
      }
    }
  }
  return result;
}
