// Fewer copies of the screen for the veils of light and shadow.
//
// Before it draws an effect that bends what is behind it, the game copies the whole picture. The
// console did that almost for free. Here each copy is some of the most expensive work of a frame,
// and the last fight, with its rows of veils, makes 24 of them: half the time of the graphics card.
//
// A veil multiplies the bent picture by its color. After the first veil of a group, which keeps its
// copy, the others multiply the picture in place, so that only their slight bending is lost.

#pragma once

#include <rex/platform.h>
#include <rex/types.h>

namespace condemned {

#if REX_PLATFORM_ANDROID
constexpr bool kDefaultLayeredEffects = false;
#else
constexpr bool kDefaultLayeredEffects = true;
#endif

// On, as in the original: every veil bends the ones behind it.
void SetLayeredEffects(bool on);

}  // namespace condemned
