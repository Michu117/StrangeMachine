// Touch controls: a stick, a button for each action of the game, and a drag to look around.
//
// They show during play while the player uses the screen, and hide when a pad or a keyboard is used.
// Menus need none of this: there a touch is a click.

#pragma once

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <imgui.h>

#include <rex/utility.h>
#include <rex/input_keys.h>
#include <rex/types.h>
#include <rex/xam/input.h>

namespace condemned::touch {

enum class Phase { kDown, kMove, kUp };

// Any thread. The position is a share of the width and height of the screen, 0 to 1.
void OnFinger(u64 finger, Phase phase, f32 x, f32 y);

// Passes the fingers of the screen to OnFinger until the guard goes away. Does nothing on systems
// other than Android.
rex::ScopeGuard Listen();
// Call it before anything waits for events.
void LetThreadSleep();

// True while the screen is the player's input device.
bool IsActive();
// A pad or a keyboard was used.
void Deactivate();
bool HasFinger();

// Adds what the fingers hold to the state that the game reads.
void AddTo(rex::xam::X_INPUT_GAMEPAD& pad);

// True while the buttons of the game are on the screen, in a scene too.
bool HasPlayButtons();

// True while the player holds the stick in a way that means running.
bool WantsRun();

// True once for each touch of the pause button. The game opens its menu for a keystroke only.
bool TakePause();

// Called by the thread of the menus while one that has items is open. Gives the presses of the
// buttons that are shown then.
std::vector<rex::VirtualKey> UpdateMenu();
// The finger that points at the menu itself, not at our buttons.
struct MenuFinger {
  f32 x, y;      // As shares of the screen.
  bool moved;    // Since the last call. True for a new finger too.
  bool pressed;  // Went down since the last call.
  bool released;  // Came up since the last call.
  bool down;
};
MenuFinger TakeMenuFinger();
// True while a finger holds one of our buttons: then the click of that finger is not for the menu.
bool HoldsButton();

// Yaw and pitch in radians since the last call, at sensitivity 1.
std::pair<f32, f32> TakeLook();

// UI thread. Size of the controls compared to the default, and how solid they are, 0 to 1.
void Draw(ImDrawList* list, ImVec2 screen, f32 size, f32 opacity);

// Where the player put the buttons, as the text of a setting. Empty for the default places.
void SetLayout(std::string_view layout);
std::string GetLayout();

// UI thread, in the launcher. Shows all buttons, and moves the one that is dragged. Returns true
// when a button was let go in a new place.
bool Arrange(const ImGuiIO& io, ImDrawList* list, f32 size, f32 opacity);
// Shows the buttons as they would look in the game.
void Preview(ImDrawList* list, ImVec2 screen, f32 size, f32 opacity);

}  // namespace condemned::touch
