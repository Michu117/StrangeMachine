// The frame rate limit of the game.

#include "frame_rate.h"

#include <format>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace condemned {
namespace {

constexpr std::string_view kFile = "autoexec.cfg";

rex::Result<void> Error(std::string message) {
  return rex::Err<void>(rex::ErrorCategory::kRuntime, std::move(message));
}

}  // namespace

rex::Result<void> WriteFrameRate(const std::filesystem::path& game,
                                 const std::filesystem::path& folder, i32 frame_rate) {
  std::ifstream in(game / kFile, std::ios::binary);
  std::string text{std::istreambuf_iterator<char>(in), {}};
  constexpr std::string_view kLimit = "\"MaxFPS\" \"";
  const size_t at = text.find(kLimit);
  const size_t start = at + kLimit.size();
  const size_t end = at == std::string::npos ? at : text.find('"', start);
  if (end == std::string::npos) {
    return Error("The frame rate limit is not in autoexec.cfg.");
  }
  // The limiter of the game waits about half a millisecond too long for each frame.
  const f64 limit = 1000.0 / (1000.0 / frame_rate - 0.5);
  text.replace(start, end - start, std::format("{:.1f}", limit));

  std::error_code ec;
  std::filesystem::create_directories(folder, ec);
  std::ofstream out(folder / kFile, std::ios::binary | std::ios::trunc);
  out << text;
  out.close();
  return out ? rex::Result<void>() : Error("Cannot write the frame rate limit.");
}

}  // namespace condemned
