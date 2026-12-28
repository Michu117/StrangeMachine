// Changes to the console variables that the game reads from autoexec.cfg when it starts.

#include "game_config.h"

#include <cmath>
#include <format>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string>
#include <string_view>

namespace condemned {
namespace {

constexpr std::string_view kFile = "autoexec.cfg";

rex::Result<void> Error(std::string message) {
  return rex::Err<void>(rex::ErrorCategory::kRuntime, std::move(message));
}

// The limiter of the game waits about half a millisecond too long for each frame.
f64 GetLimit(i32 frame_rate) { return 1000.0 / (1000.0 / frame_rate - 0.5); }

f64 GetVertical(i32 horizontal) {
  constexpr f64 kHalfDegree = std::numbers::pi / 360.0;
  return std::atan(std::tan(horizontal * kHalfDegree) * 9.0 / 16.0) / kHalfDegree;
}

}  // namespace

rex::Result<void> WriteGameConfig(const std::filesystem::path& game,
                                  const std::filesystem::path& folder, const GameConfig& config) {
  std::ifstream in(game / kFile, std::ios::binary);
  std::string text{std::istreambuf_iterator<char>(in), {}};
  if (text.empty()) {
    return Error("Cannot read autoexec.cfg.");
  }
  // The last value of a variable wins.
  if (config.frame_rate != kOriginalFrameRate) {
    text += std::format("\r\n\"MaxFPS\" \"{:.1f}\"", GetLimit(config.frame_rate));
  }
  if (config.field_of_view != kOriginalFieldOfView) {
    text += std::format("\r\n\"FovY\" \"{:.4f}\"", GetVertical(config.field_of_view));
  }
  if (!config.antialiasing) {
    text += "\r\n\"AntiAliasFSOverSample\" \"0\"";
  }
  text += "\r\n";

  std::error_code ec;
  std::filesystem::create_directories(folder, ec);
  std::ofstream out(folder / kFile, std::ios::binary | std::ios::trunc);
  out << text;
  out.close();
  return out ? rex::Result<void>() : Error("Cannot write autoexec.cfg.");
}

}  // namespace condemned
