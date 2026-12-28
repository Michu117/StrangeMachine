// Changes to the console variables that the game reads from autoexec.cfg when it starts.

#pragma once

#include <filesystem>

#include <rex/result.h>
#include <rex/platform.h>
#include <rex/types.h>

namespace condemned {

constexpr i32 kOriginalFrameRate = 45;
// Degrees from side to side in 16:9. The game itself stores 64.37 from top to bottom.
constexpr i32 kOriginalFieldOfView = 96;

// The antialiasing of the game is more than half of the work of the graphics card on a phone, and
// hard to see on its small screen.
#if REX_PLATFORM_ANDROID
constexpr bool kDefaultAntialiasing = false;
#else
constexpr bool kDefaultAntialiasing = true;
#endif

struct GameConfig {
  i32 frame_rate = kOriginalFrameRate;
  i32 field_of_view = kOriginalFieldOfView;
  bool antialiasing = true;

  bool operator==(const GameConfig&) const = default;
};

// Writes a copy of the game's autoexec.cfg with other values. Laid over the game's files, it
// changes them without touching the installed game.
rex::Result<void> WriteGameConfig(const std::filesystem::path& game,
                                  const std::filesystem::path& folder, const GameConfig& config);

}  // namespace condemned
