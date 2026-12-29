// The icons of the touch controls. Drawn by code, no art of the game is used.

#pragma once

#include <imgui.h>

#include <rex/types.h>

namespace condemned::touch {

enum class Icon {
  kAttack, kBlock, kKick, kUse, kFlashlight, kTaser, kTools, kAmmo, kMelee, kRun, kPause, kFinish,
  kUp, kRight, kDown, kLeft, kAccept, kBack,
};

// The icon fills a circle of this radius. The ink fills holes, such as the eyes of a skull.
void DrawIcon(ImDrawList* list, Icon icon, ImVec2 center, f32 radius, ImU32 color, ImU32 ink);

}  // namespace condemned::touch
