// The frame rate limit of the game.

#pragma once

#include <filesystem>

#include <rex/result.h>
#include <rex/types.h>

namespace condemned {

constexpr i32 kOriginalFrameRate = 45;

// Writes a copy of the game's autoexec.cfg with another limit. Laid over the game's files, it
// changes the limit without touching them.
rex::Result<void> WriteFrameRate(const std::filesystem::path& game, const std::filesystem::path& folder,
                                 i32 frame_rate);

}  // namespace condemned
