// Escape, mouse and wheel in the menus, and the way out of the game.

#pragma once

#include <rex/ui/ui_system.h>

namespace condemned {

class MenuOverlay;

// Call with null before the UI system goes away.
void AttachMenuInput(rex::ui::IUISystem* ui, MenuOverlay* overlay);

}  // namespace condemned
