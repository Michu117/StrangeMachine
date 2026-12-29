// The size at which the game draws.
//
// The game asks for one video mode, 1280x720. A smaller one makes the graphics card do less for each
// frame, which slow cards need. Larger pictures come from the driver, see kResolutions.

#pragma once

#include <rex/types.h>

namespace condemned {

constexpr i32 kOriginalWidth = 1280;
constexpr i32 kOriginalHeight = 720;

// Takes effect when the game starts. The console copies pictures in blocks, so keep the width a
// multiple of 32 and the height of 8.
void SetRenderSize(i32 width, i32 height);

}  // namespace condemned
