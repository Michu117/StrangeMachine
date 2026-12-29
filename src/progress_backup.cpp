// The player's progress in one ZIP file. The entries are stored without compression: the saves are
// small and the game has already packed them.

#include "progress_backup.h"

#include <algorithm>
#include <array>
#include <span>
#include <string_view>
#include <system_error>

#include <rex/platform/file.h>
#include <rex/settings_registry.h>
#include <rex/string/text.h>

namespace condemned {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kProgress = "progress/";
constexpr std::string_view kSettings = "settings.txt";

// Made again by the program, or for one device only.
constexpr std::array<std::string_view, 2> kSkipped = {"cache", "overlay"};

// Not the graphics settings: a phone and a computer need their own.
constexpr std::array<std::string_view, 5> kSettingNames = {
    "launcher.player_name", "launcher.field_of_view", "kernel.user_language", "controls.",
    "hid.keybind_"};

constexpr u32 kLocalHeader = 0x04034B50;
constexpr u32 kCentralHeader = 0x02014B50;
constexpr u32 kEnd = 0x06054B50;
constexpr size_t kMaxSize = 256u << 20;

u32 Checksum(std::span<const u8> data) {
  static const auto kTable = [] {
    std::array<u32, 256> table{};
    for (u32 i = 0; i < 256; ++i) {
      u32 value = i;
      for (int bit = 0; bit < 8; ++bit) {
        value = (value >> 1) ^ (value & 1 ? 0xEDB88320u : 0);
      }
      table[i] = value;
    }
    return table;
  }();
  u32 crc = ~0u;
  for (const u8 byte : data) {
    crc = (crc >> 8) ^ kTable[(crc ^ byte) & 0xFF];
  }
  return ~crc;
}

class Writer {
 public:
  void Put16(u32 value) {
    data.push_back(static_cast<u8>(value));
    data.push_back(static_cast<u8>(value >> 8));
  }
  void Put32(u32 value) {
    Put16(value & 0xFFFF);
    Put16(value >> 16);
  }
  template <typename Range>
  void Put(const Range& range) {
    data.insert(data.end(), range.begin(), range.end());
  }
  std::vector<u8> data;
};

u32 Get16(std::span<const u8> data, size_t at) {
  return at + 2 <= data.size() ? data[at] | (static_cast<u32>(data[at + 1]) << 8) : 0;
}
u32 Get32(std::span<const u8> data, size_t at) {
  return Get16(data, at) | (Get16(data, at + 2) << 16);
}

bool IsSafe(std::string_view name) {
  if (name.empty() || name.front() == '/' || name.find('\\') != name.npos ||
      name.find(':') != name.npos || name.find('\0') != name.npos) {
    return false;
  }
  for (size_t start = 0; start <= name.size();) {
    const size_t end = std::min(name.find('/', start), name.size());
    const std::string_view part = name.substr(start, end - start);
    if (part.empty() || part == "." || part == "..") {
      return false;
    }
    start = end + 1;
  }
  return true;
}

bool IsKept(const fs::path& entry) {
  return std::ranges::none_of(kSkipped, [&](std::string_view name) { return entry.filename() == name; });
}

bool IsPortable(std::string_view name) {
  return std::ranges::any_of(kSettingNames,
                             [&](std::string_view prefix) { return name.starts_with(prefix); });
}

auto Fail(std::string message) {
  return std::unexpected(rex::Err(rex::ErrorCategory::kIO, std::move(message)).error());
}

std::string ToText(const fs::path& path) {
  const std::u8string text = path.generic_u8string();
  return {text.begin(), text.end()};
}

}  // namespace

rex::Result<ProgressBackup> ProgressBackup::Collect(const fs::path& folder) {
  ProgressBackup backup;
  std::error_code error;
  for (const fs::directory_entry& top : fs::directory_iterator(folder, error)) {
    if (!top.is_directory(error) || !IsKept(top.path())) {
      continue;
    }
    for (auto it = fs::recursive_directory_iterator(top.path(), error);
         !error && it != fs::recursive_directory_iterator(); it.increment(error)) {
      if (!it->is_regular_file()) {
        continue;
      }
      auto data = rex::platform::ReadHostFile(it->path());
      if (!data) {
        return std::unexpected(data.error());
      }
      backup.entries_.emplace_back(
          std::string(kProgress) + ToText(it->path().lexically_relative(folder)),
          std::move(*data));
    }
    if (error) {
      return Fail(error.message());
    }
  }
  std::string settings;
  for (rex::SettingBase* setting : REX_SETTINGS().Enumerate()) {
    if (IsPortable(setting->GetName())) {
      settings += std::string(setting->GetName()) + "=" + setting->GetText() + "\n";
    }
  }
  backup.entries_.emplace_back(kSettings, std::vector<u8>(settings.begin(), settings.end()));
  return backup;
}

bool ProgressBackup::HasProgress() const {
  return std::ranges::any_of(entries_,
                             [](const Entry& entry) { return entry.first.starts_with(kProgress); });
}

rex::Result<void> ProgressBackup::Write(const fs::path& file) const {
  Writer out;
  Writer directory;
  for (const auto& [name, data] : entries_) {
    const u32 offset = static_cast<u32>(out.data.size());
    const u32 size = static_cast<u32>(data.size());
    Writer common;
    common.Put16(20);      // Version needed.
    common.Put16(0x0800);  // Names are UTF-8.
    common.Put16(0);       // Stored.
    common.Put16(0);       // Time.
    common.Put16(0x0021);  // 1 January 1980.
    common.Put32(Checksum(data));
    common.Put32(size);
    common.Put32(size);
    common.Put16(static_cast<u32>(name.size()));
    common.Put16(0);
    out.Put32(kLocalHeader);
    out.Put(common.data);
    out.Put(name);
    out.Put(data);
    directory.Put32(kCentralHeader);
    directory.Put16(20);
    directory.Put(common.data);
    directory.Put16(0);  // Comment.
    directory.Put16(0);  // Disk.
    directory.Put16(0);
    directory.Put32(0);
    directory.Put32(offset);
    directory.Put(name);
  }
  const u32 start = static_cast<u32>(out.data.size());
  out.Put(directory.data);
  out.Put32(kEnd);
  out.Put32(0);
  out.Put16(static_cast<u32>(entries_.size()));
  out.Put16(static_cast<u32>(entries_.size()));
  out.Put32(static_cast<u32>(directory.data.size()));
  out.Put32(start);
  out.Put16(0);
  return rex::platform::WriteHostFile(file, out.data);
}

rex::Result<ProgressBackup> ProgressBackup::Read(const fs::path& file) {
  const auto info = rex::platform::GetHostFileInfo(file);
  if (!info) {
    return std::unexpected(info.error());
  }
  if (info->size > kMaxSize) {
    return Fail("too large");
  }
  const auto read = rex::platform::ReadHostFile(file);
  if (!read) {
    return std::unexpected(read.error());
  }
  const std::span<const u8> data = *read;
  // Our files have no comment, so the end record is the last 22 bytes. Any other ZIP is refused.
  constexpr size_t kEndSize = 22;
  if (data.size() < kEndSize || Get32(data, data.size() - kEndSize) != kEnd) {
    return Fail("not a backup");
  }
  const size_t end = data.size() - kEndSize;
  const u32 count = Get16(data, end + 10);
  size_t at = Get32(data, end + 16);
  ProgressBackup backup;
  for (u32 i = 0; i < count; ++i) {
    const size_t size = Get32(data, at + 20);
    const size_t name_size = Get16(data, at + 28);
    const size_t local = Get32(data, at + 42);
    if (Get32(data, at) != kCentralHeader || at + 46 + name_size > end) {
      return Fail("damaged");
    }
    const std::string name(reinterpret_cast<const char*>(&data[at + 46]), name_size);
    const size_t start = local + 30 + Get16(data, local + 26) + Get16(data, local + 28);
    if (Get16(data, at + 10) != 0 || Get32(data, local) != kLocalHeader || start > end ||
        size > end - start || !IsSafe(name) ||
        (name != kSettings && !name.starts_with(kProgress))) {
      return Fail("not a backup");
    }
    const std::span<const u8> contents = data.subspan(start, size);
    if (Checksum(contents) != Get32(data, at + 16)) {
      return Fail("damaged");
    }
    backup.entries_.emplace_back(name, std::vector<u8>(contents.begin(), contents.end()));
    at += 46 + name_size + Get16(data, at + 30) + Get16(data, at + 32);
  }
  if (!backup.HasProgress()) {
    return Fail("not a backup");
  }
  return backup;
}

rex::Result<void> ProgressBackup::Restore(const fs::path& folder) const {
  const fs::path fresh = folder.parent_path() / "restore-new";
  const fs::path old = folder.parent_path() / "restore-old";
  std::error_code error;
  // A restore that was cut short left the progress of this device here.
  for (const auto& entry : fs::directory_iterator(old, error)) {
    if (!fs::exists(folder / entry.path().filename())) {
      fs::create_directories(folder, error);
      fs::rename(entry.path(), folder / entry.path().filename(), error);
      if (error) {
        return Fail(error.message());
      }
    }
  }
  fs::remove_all(fresh, error);
  fs::remove_all(old, error);
  for (const auto& [name, data] : entries_) {
    if (name.starts_with(kProgress)) {
      const std::string_view relative = std::string_view(name).substr(kProgress.size());
      if (auto written = rex::platform::WriteHostFile(fresh / rex::string::to_path(relative), data); !written) {
        fs::remove_all(fresh, error);
        return written;
      }
    }
  }
  fs::create_directories(old, error);
  fs::create_directories(folder, error);
  const auto move = [&error](const fs::path& from, const fs::path& to) {
    std::vector<fs::path> entries;
    for (const auto& entry : fs::directory_iterator(from, error)) {
      if (IsKept(entry.path())) {
        entries.push_back(entry.path());
      }
    }
    for (const fs::path& entry : entries) {
      if (!error) {
        fs::rename(entry, to / entry.filename(), error);
      }
    }
    return !error;
  };
  if (!move(folder, old) || !move(fresh, folder)) {
    const std::string message = error.message();
    // Put back what was there.
    std::error_code ignored;
    for (const auto& entry : fs::directory_iterator(old, ignored)) {
      fs::remove_all(folder / entry.path().filename(), ignored);
      fs::rename(entry.path(), folder / entry.path().filename(), ignored);
    }
    fs::remove_all(fresh, ignored);
    return Fail(message);
  }
  fs::remove_all(old, error);
  fs::remove_all(fresh, error);

  for (const auto& [name, data] : entries_) {
    if (name != kSettings) {
      continue;
    }
    const std::string text(data.begin(), data.end());
    for (size_t start = 0; start < text.size();) {
      const size_t end = std::min(text.find('\n', start), text.size());
      const std::string line = text.substr(start, end - start);
      start = end + 1;
      const size_t equals = line.find('=');
      if (equals == line.npos || !IsPortable(line.substr(0, equals))) {
        continue;
      }
      if (auto setting = REX_SETTINGS().Find(line.substr(0, equals))) {
        // A value that this version refuses keeps the one of this device.
        static_cast<void>((*setting)->SetText(rex::SettingLayer::kRuntime, line.substr(equals + 1)));
      }
    }
  }
  return {};
}

}  // namespace condemned
