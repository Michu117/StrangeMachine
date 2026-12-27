// Copies the game out of the player's disc image into the app folder.

#include "game_install.h"

#include <algorithm>
#include <format>
#include <fstream>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include <rex/bit.h>
#include <rex/filesystem/file_system_factory.h>
#include <rex/filesystem/stfs.h>
#include <rex/hash.h>
#include <rex/module.h>
#include <rex/string/text.h>

namespace condemned {
namespace {

namespace fs = std::filesystem;

// default.xex of the USA, Europe disc, the version this port was generated from.
constexpr u64 kExecutableSize = 19841024;
constexpr u64 kExecutableHash = 0xE96589BBC1E10F84ull;
constexpr size_t kChunkSize = 4 * 1024 * 1024;
// Room to leave on the disk for saves and shader caches.
constexpr u64 kSpareSpace = 512ull * 1024 * 1024;

bool IsSafeName(std::string_view name) {
  return !name.empty() && name != "." && name != ".." &&
         name.find_first_of(std::string_view("/\\:\0", 4)) == std::string_view::npos;
}

bool IsFolder(const rex::filesystem::ContainerNode& node) {
  return rex::HasFlags(node.info.attributes, rex::filesystem::FileAttributes::kDirectory);
}

}  // namespace

bool IsGameFolder(const fs::path& folder) {
  std::error_code ec;
  return fs::file_size(folder / "default.xex", ec) == kExecutableSize && !ec;
}

void GameInstall::Start(fs::path image, fs::path folder) {
  if (state_ == State::kRunning) {
    return;
  }
  bytes_done_ = 0;
  bytes_total_ = 0;
  state_ = State::kRunning;
  thread_ = std::jthread([this, image = std::move(image),
                          folder = std::move(folder)](std::stop_token stop) {
    auto result = Install(stop, image, folder);
    if (!result) {
      // A folder that is not in the way stays: only the partial copy is ours.
      fs::path partial = folder;
      partial += ".partial";
      std::error_code ec;
      fs::remove_all(partial, ec);
      if (stop.stop_requested()) {
        state_ = State::kIdle;
        return;
      }
      std::scoped_lock lock(mutex_);
      error_ = result.error();
    }
    state_ = result ? State::kDone : State::kFailed;
  });
}

void GameInstall::Stop() {
  if (thread_.joinable()) {
    thread_.request_stop();
    thread_.join();
  }
}

f32 GameInstall::GetProgress() const {
  const u64 total = bytes_total_;
  return total ? static_cast<f32>(static_cast<f64>(bytes_done_) / static_cast<f64>(total)) : 0.0f;
}

std::string GameInstall::GetError() const {
  std::scoped_lock lock(mutex_);
  return std::vformat(GetText(error_.text), std::make_format_args(error_.first, error_.second));
}

GameInstall::Outcome GameInstall::CheckExecutable(const rex::filesystem::IContainerImage& image) {
  const auto* node = image.Find("default.xex");
  if (!node) {
    return std::unexpected(Error{Text::kWrongDisc});
  }
  if (node->info.size != kExecutableSize) {
    return std::unexpected(Error{Text::kWrongDisc});
  }
  std::vector<u8> data(kExecutableSize);
  for (size_t offset = 0; offset < data.size();) {
    const auto read = image.Read(*node, offset, std::span(data).subspan(offset));
    if (!read || *read == 0) {
      return std::unexpected(Error{Text::kDamaged});
    }
    offset += *read;
  }
  if (rex::HashXXH3(data) != kExecutableHash) {
    return std::unexpected(Error{Text::kWrongDisc});
  }
  return {};
}

GameInstall::Outcome GameInstall::Install(std::stop_token stop, const fs::path& image_path,
                                       const fs::path& folder) {
  std::error_code ec;
  if (fs::exists(folder, ec) && !fs::is_empty(folder, ec)) {
    return std::unexpected(Error{Text::kFolderInUse, rex::string::PathToUTF8(folder)});
  }
  rex::filesystem::IFileSystemFactory* files = REX_FILES();
  if (!files) {
    return std::unexpected(Error{Text::kInternal});
  }
  auto opened = files->OpenContainer(image_path);
  if (!opened) {
    return std::unexpected(Error{Text::kNotADisc});
  }
  const std::unique_ptr<rex::filesystem::IContainerImage> image = std::move(*opened);
  if (auto checked = CheckExecutable(*image); !checked) {
    return checked;
  }

  const auto nodes = image->GetNodes();
  u64 total = 0;
  for (const auto& node : nodes) {
    total += IsFolder(node) ? 0 : node.info.size;
  }
  bytes_total_ = total;

  fs::create_directories(folder.parent_path(), ec);
  const auto space = fs::space(folder.parent_path(), ec);
  if (!ec && space.available < total + kSpareSpace) {
    return std::unexpected(Error{Text::kNoSpace,
                                 std::format("{:.1f}", static_cast<f64>(total + kSpareSpace) / 1e9),
                                 std::format("{:.1f}", static_cast<f64>(space.available) / 1e9)});
  }

  fs::path partial = folder;
  partial += ".partial";
  fs::remove_all(partial, ec);
  fs::create_directories(partial, ec);
  if (ec) {
    return std::unexpected(Error{Text::kCannotWrite, rex::string::PathToUTF8(partial)});
  }

  std::vector<fs::path> paths(nodes.size());
  paths[0] = partial;
  std::vector<u8> chunk(kChunkSize);
  for (size_t i = 1; i < nodes.size(); ++i) {
    const auto& node = nodes[i];
    if (!IsSafeName(node.info.name)) {
      return std::unexpected(Error{Text::kDamaged});
    }
    // A parent comes before its children.
    paths[i] = paths[node.parent] / rex::string::to_path(node.info.name);
    if (IsFolder(node)) {
      fs::create_directories(paths[i], ec);
      if (ec) {
        return std::unexpected(Error{Text::kCannotWrite, rex::string::PathToUTF8(paths[i])});
      }
      continue;
    }
    std::ofstream out(paths[i], std::ios::binary | std::ios::trunc);
    for (u64 offset = 0; offset < node.info.size;) {
      if (stop.stop_requested()) {
        return std::unexpected(Error{Text::kInternal})  /* Not shown. */;
      }
      const size_t size = static_cast<size_t>(std::min<u64>(kChunkSize, node.info.size - offset));
      const auto read = image->Read(node, offset, std::span(chunk).first(size));
      if (!read || *read == 0) {
        return std::unexpected(Error{Text::kDamaged});
      }
      out.write(reinterpret_cast<const char*>(chunk.data()), static_cast<std::streamsize>(*read));
      offset += *read;
      bytes_done_ += *read;
    }
    out.close();
    if (!out) {
      return std::unexpected(Error{Text::kCannotWrite, rex::string::PathToUTF8(paths[i])});
    }
  }

  fs::remove(folder, ec);  // Only an empty folder can be here.
  fs::rename(partial, folder, ec);
  if (ec) {
    return std::unexpected(Error{Text::kCannotWrite, rex::string::PathToUTF8(folder)});
  }
  return {};
}

}  // namespace condemned
