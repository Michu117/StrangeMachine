// Stops the game while its app is not on the screen, as a phone needs: otherwise the enemies go on, and
// the game takes the same power as during play.

#pragma once

#include <functional>

#include <rex/utility.h>

namespace condemned::away {

// Follows the app until the guard goes away. set_paused(true) runs when the player leaves and
// set_paused(false) on the return. Does nothing on systems other than Android, where a window can be
// out of sight and in use.
rex::ScopeGuard Listen(std::function<void(bool paused)> set_paused);

// Called by the main thread of the game in each frame. Comes back when the app is on the screen.
void WaitUntilBack();

}  // namespace condemned::away
