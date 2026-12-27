// Pictures wider than 16:9.
//
// The game always draws 1280x720. For a wider screen its cameras see more to the sides, which
// squeezes the picture, and the driver then shows it in the shape of the screen.

#pragma once

#include <array>

#include <rex/types.h>

namespace condemned {

struct ScreenShape {
  const char* name;
  const char* present;  // Value of gpu.xenos.present_aspect, empty for that of the game.
  f32 scale;            // Width compared to 16:9.
};

// Screens sold as 21:9 are close to 64:27.
inline constexpr std::array<ScreenShape, 3> kScreenShapes = {
    {{"16:9", "", 1.0f}, {"21:9", "64:27", 4.0f / 3.0f}, {"32:9", "32:9", 2.0f}}};

// Takes effect for the next camera. The first shape changes nothing.
void SetScreenShape(const ScreenShape& shape);

// True while the game draws through the camera of a level, during play and in its scenes. False in
// menus, which are made for 16:9.
bool IsShowingLevel();

}  // namespace condemned
