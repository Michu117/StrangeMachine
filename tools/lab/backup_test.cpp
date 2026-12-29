// Tests the backup of the progress on copies: backup_test PROGRESS_FOLDER EMPTY_WORK_FOLDER

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "progress_backup.h"

namespace fs = std::filesystem;
using condemned::ProgressBackup;
using Files = std::map<std::string, std::string>;

static int g_failed = 0;

static void Check(bool good, const char* what) {
  std::printf("%s  %s\n", good ? "ok  " : "FAIL", what);
  g_failed += !good;
}

static std::string Load(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}
static void Save(const fs::path& file, const std::string& data) {
  fs::create_directories(file.parent_path());
  std::ofstream(file, std::ios::binary) << data;
}

// The progress, without what a backup leaves out.
static Files List(const fs::path& folder) {
  Files files;
  for (const auto& entry : fs::recursive_directory_iterator(folder)) {
    const std::string name = entry.path().lexically_relative(folder).generic_string();
    if (entry.is_regular_file() && !name.starts_with("cache/") && !name.starts_with("overlay/") &&
        name.find('/') != name.npos) {
      files[name] = Load(entry.path());
    }
  }
  return files;
}

int main(int, char** argv) {
  const fs::path work = argv[2];
  const fs::path source = work / "source/user", file = work / "backup.zip";
  fs::create_directories(source);
  fs::copy(argv[1], source, fs::copy_options::recursive);
  const Files original = List(source);

  const auto made = ProgressBackup::Collect(source);
  Check(made && made->HasProgress() && made->Write(file).has_value(), "writes a backup");
  const auto read = ProgressBackup::Read(file);
  Check(read.has_value(), "reads it");
  if (!read) return 1;

  const fs::path empty = work / "empty/user";
  Check(read->Restore(empty) && List(empty) == original, "restores to a new device");

  const fs::path used = work / "used/user";
  Save(used / "OTHER/save.sav", "other");
  Save(used / "cache/shader", "cache");
  Check(read->Restore(used) && List(used) == original, "replaces another progress");
  Check(Load(used / "cache/shader") == "cache", "keeps the cache of the device");
  Check(!fs::exists(work / "used/restore-new") && !fs::exists(work / "used/restore-old"),
        "leaves nothing behind");

  const fs::path cut = work / "cut/user";
  Save(work / "cut/restore-old/MINE/save.sav", "mine");
  fs::create_directories(cut);
  fs::permissions(cut, fs::perms::owner_read | fs::perms::owner_exec);
  Check(!read->Restore(cut), "fails on a folder that it cannot write");
  Check(Load(work / "cut/restore-old/MINE/save.sav") == "mine", "keeps what a cut restore left");
  fs::permissions(cut, fs::perms::owner_all);

  const std::string good = Load(file);
  int accepted = 0;
  for (size_t at = 0; at < good.size(); at += good.size() / 400 + 1) {
    Save(work / "bad.zip", good.substr(0, at));
    accepted += ProgressBackup::Read(work / "bad.zip").has_value();
  }
  Check(accepted == 0, "refuses 400 truncated files");
  accepted = 0;
  const size_t data = good.find("progress/") + 200;
  for (size_t at = data; at < good.size() / 2; at += good.size() / 400 + 1) {
    std::string bad = good;
    bad[at] = static_cast<char>(bad[at] ^ 0x55);
    Save(work / "bad.zip", bad);
    const auto result = ProgressBackup::Read(work / "bad.zip");
    if (result) {
      const fs::path out = work / "flip/user";
      fs::remove_all(out);
      accepted += !result->Restore(out) || List(out) != original;
    }
  }
  Check(accepted == 0, "never restores changed contents");

  std::string evil = good;
  for (size_t at = 0; (at = evil.find("progress/", at)) != evil.npos; at += 9) {
    evil.replace(at, 12, "progress/../");
  }
  Save(work / "evil.zip", evil);
  Check(!ProgressBackup::Read(work / "evil.zip"), "refuses paths that leave the folder");
  Save(work / "text.zip", "hello");
  Check(!ProgressBackup::Read(work / "text.zip"), "refuses another file");
  Check(List(source) == original, "does not touch the source");
  return g_failed != 0;
}
