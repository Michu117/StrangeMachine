// The player's progress in one file, to keep it or to take it to another device.
//
// The file is a plain ZIP: the saved games, the achievements and the settings that mean the same on
// every device. The disc and the generated game are not in it.

#pragma once

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <rex/result.h>
#include <rex/types.h>

namespace condemned {

class ProgressBackup {
 public:
  using Entry = std::pair<std::string, std::vector<u8>>;

  // Reads the progress of this device. The folder is user_root.
  static rex::Result<ProgressBackup> Collect(const std::filesystem::path& folder);
  // Reads a backup and checks all of it.
  static rex::Result<ProgressBackup> Read(const std::filesystem::path& file);

  bool HasProgress() const;
  rex::Result<void> Write(const std::filesystem::path& file) const;
  // Replaces the progress of this device. The old files go only once all the new ones are there.
  rex::Result<void> Restore(const std::filesystem::path& folder) const;

 private:
  std::vector<Entry> entries_;  // Path with slashes, contents.
};

}  // namespace condemned
