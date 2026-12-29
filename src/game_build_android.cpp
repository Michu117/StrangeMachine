// Makes the game library from the player's default.xex on the phone. game_build_windows.cpp is the same work
// on Windows, and tools/android/kit.sh collects what it needs.

#include "game_build.h"

#include <rex/platform.h>

#if REX_PLATFORM_ANDROID

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include "package.h"
#include "text.h"

extern char** environ;

namespace condemned {
namespace {

namespace fs = std::filesystem;
using Words = std::vector<std::string>;

constexpr u64 kMemoryForEach = 500'000'000;  // See docs/android.md for the measurement.
constexpr int kNice = 5;                     // The window stays usable.

// How many compilers fit in the free memory, and one processor for the window.
size_t GetJobCount() {
  std::ifstream in("/proc/meminfo");
  u64 available = 0;
  for (std::string line; std::getline(in, line);) {
    if (line.starts_with("MemAvailable:")) {
      available = std::strtoull(line.c_str() + std::strlen("MemAvailable:"), nullptr, 10) * 1024;
    }
  }
  const u64 processors = static_cast<u64>(std::max(2L, sysconf(_SC_NPROCESSORS_ONLN)));
  return static_cast<size_t>(std::clamp<u64>(available / kMemoryForEach, 1, processors - 1));
}

// Unpacks a tar archive in the ustar format that our own script wrote: folders and files.
bool Unpack(const fs::path& archive, const fs::path& folder, const std::atomic<bool>& stopped) {
  std::ifstream in(archive, std::ios::binary);
  std::array<char, 512> header{};
  std::vector<char> data;
  std::error_code ec;
  while (!stopped && in.read(header.data(), header.size())) {
    const auto field = [&](size_t offset, size_t size) {
      const char* begin = header.data() + offset;
      return std::string(begin, strnlen(begin, size));
    };
    if (header[0] == '\0') {
      return true;  // The end of the archive.
    }
    const std::string prefix = field(345, 155);
    const std::string name = prefix.empty() ? field(0, 100) : prefix + "/" + field(0, 100);
    const u64 size = std::strtoull(field(124, 12).c_str(), nullptr, 8);
    const fs::path target = folder / name;
    if (name.contains("..") || name.starts_with('/') || size > 1'000'000'000) {
      return false;
    }
    if (header[156] == '5') {
      fs::create_directories(target, ec);
      continue;
    }
    if (header[156] != '0') {
      return false;
    }
    data.resize((size + 511) / 512 * 512);
    if (!in.read(data.data(), static_cast<std::streamsize>(data.size()))) {
      return false;
    }
    std::ofstream out(target, std::ios::binary | std::ios::trunc);
    if (!out.write(data.data(), static_cast<std::streamsize>(size)) || !out.flush()) {
      return false;
    }
  }
  return false;
}

// Starts a program in a folder, with its output in a file. Returns 0 on failure.
pid_t Run(const Words& command, const fs::path& folder, const fs::path& libraries, const fs::path& log) {
  std::vector<char*> arguments;
  for (const std::string& word : command) {
    arguments.push_back(const_cast<char*>(word.c_str()));
  }
  arguments.push_back(nullptr);
  const std::string path = "LD_LIBRARY_PATH=" + libraries.string();
  std::vector<char*> environment;
  for (char** variable = environ; *variable; ++variable) {
    if (!std::string_view(*variable).starts_with("LD_LIBRARY_PATH=")) {
      environment.push_back(*variable);
    }
  }
  environment.push_back(const_cast<char*>(path.c_str()));
  environment.push_back(nullptr);

  posix_spawn_file_actions_t files{};
  posix_spawn_file_actions_init(&files);
  posix_spawn_file_actions_addopen(&files, STDOUT_FILENO, log.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
  posix_spawn_file_actions_adddup2(&files, STDOUT_FILENO, STDERR_FILENO);
  posix_spawn_file_actions_addchdir_np(&files, folder.c_str());
  // The app ignores or blocks some signals, and the program must not.
  posix_spawnattr_t attributes{};
  posix_spawnattr_init(&attributes);
  sigset_t none;
  sigemptyset(&none);
  sigset_t all;
  sigfillset(&all);
  // Nobody can change these two, and trying ends the new process with status 127.
  sigdelset(&all, SIGKILL);
  sigdelset(&all, SIGSTOP);
  posix_spawnattr_setsigmask(&attributes, &none);
  posix_spawnattr_setsigdefault(&attributes, &all);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF);
  pid_t process = 0;
  const int result = posix_spawn(&process, command.front().c_str(), &files, &attributes, arguments.data(),
                                 environment.data());
  posix_spawnattr_destroy(&attributes);
  posix_spawn_file_actions_destroy(&files);
  if (result != 0) {
    std::ofstream(log, std::ios::app) << command.front() << ": " << std::strerror(result) << "\n";
    return 0;
  }
  setpriority(PRIO_PROCESS, static_cast<id_t>(process), kNice);
  return process;
}

}  // namespace

void GameBuild::Stop() {
  stopped_ = true;  // The work looks at it every few milliseconds, and ends its programs.
  if (thread_.joinable()) {
    thread_.join();
  }
}

bool GameBuild::Run(const fs::path& game) {
  const auto package = GetPackage();
  if (!package) {
    Fail(GetText(Text::kInternal));
    return false;
  }
  if (!HasSpace(package->program)) {
    return false;
  }
  const fs::path work = package->program / "build";
  const fs::path log = package->logs / "build.log";
  std::error_code ec;
  fs::create_directories(package->logs, ec);
  fs::remove(log, ec);
  fs::remove_all(work, ec);
  fs::create_directories(work, ec);
  const bool made = Make(*package, game, work, log);
  fs::remove_all(work, ec);
  if (!made && !stopped_) {
    const std::string name = log.string();
    Fail(std::vformat(GetText(Text::kBuildFailed), std::make_format_args(name)));
  }
  return made;
}

// Runs the commands, several at the same time. False when one fails or the player cancels.
bool GameBuild::RunAll(const std::vector<Words>& commands, const fs::path& work, const fs::path& libraries,
                       const fs::path& log, f32 begin, f32 end) {
  const size_t jobs = GetJobCount();
  std::vector<pid_t> running;
  size_t next = 0;
  size_t done = 0;
  bool good = true;
  while (good && done < commands.size()) {
    while (running.size() < jobs && next < commands.size()) {
      const pid_t process = condemned::Run(commands[next++], work, libraries, log);
      if (process == 0) {
        good = false;
        break;
      }
      running.push_back(process);
    }
    for (size_t i = 0; good && i < running.size();) {
      int status = 0;
      if (waitpid(running[i], &status, WNOHANG) == 0) {
        ++i;
        continue;
      }
      good = WIFEXITED(status) && WEXITSTATUS(status) == 0;
      if (!good) {
        std::ofstream(log, std::ios::app) << std::format("a program ended with status {:#x}\n", status);
      }
      running.erase(running.begin() + static_cast<std::ptrdiff_t>(i));
      ++done;
      progress_ = begin + (end - begin) * static_cast<f32>(done) / static_cast<f32>(commands.size());
    }
    good = good && !stopped_;
    usleep(20'000);
  }
  for (const pid_t process : running) {
    kill(process, SIGKILL);
    waitpid(process, nullptr, 0);
  }
  return good;
}

bool GameBuild::Make(const Package& package, const fs::path& game, const fs::path& work, const fs::path& log) {
  const fs::path& libraries = package.libraries;
  std::error_code ec;
  if (!Unpack(package.kit, work, stopped_)) {
    return false;
  }
  // The recompiler reads the executable, and in the list of our hooks which functions of the game they replace.
  fs::create_directories(work / "game", ec);
  if (!fs::copy_file(game / "default.xex", work / "game" / "default.xex", ec) || ec) {
    return false;
  }
  if (!RunAll({{(libraries / "librexglue.so").string(), "codegen", "condemned_manifest.toml"}}, work, libraries,
              log, 0.0f, 0.02f)) {
    return false;
  }

  Words sources = {"src/game_module_dll.cpp"};
  for (const auto& entry : fs::directory_iterator(work / "generated" / "default", ec)) {
    // Not the registration, which only a program without a function table needs.
    if (entry.path().extension() == ".cpp" && entry.path().filename() != "condemned_register.cpp") {
      sources.push_back("generated/default/" + entry.path().filename().string());
    }
  }
  std::ranges::sort(sources);

  Words flags = {(libraries / "libllvm.so").string(), "clang++"};
  std::ifstream options(work / "flags");  // One in each line. The same file builds the test on the computer.
  for (std::string line; std::getline(options, line);) {
    flags.push_back(line);
  }
  const auto with = [&flags](std::initializer_list<std::string> more) {
    Words words = flags;
    words.insert(words.end(), more);
    return words;
  };
  if (!RunAll({with({"-x", "c++-header", "generated/default/condemned_pch.h", "-o", "pch.pch"})}, work, libraries,
              log, 0.02f, 0.03f)) {
    return false;
  }
  std::vector<Words> compile;
  std::ofstream objects(work / "objects");
  for (size_t i = 0; i < sources.size(); ++i) {
    const std::string object = std::format("{}.o", i);
    compile.push_back(with({"-include-pch", "pch.pch", "-c", sources[i], "-o", object}));
    objects << object << "\n";
  }
  objects.close();
  if (!RunAll(compile, work, libraries, log, 0.03f, 0.98f)) {
    return false;
  }
  if (!RunAll({{(libraries / "libllvm.so").string(), "ld.lld", "@link", "-L" + libraries.string(), "-o",
                "libgame.so"}},
              work, libraries, log, 0.98f, 1.0f)) {
    return false;
  }

  // The version goes last: without it the game does not count as made. Newer versions of Android may load only
  // libraries that nobody can write.
  const fs::path library = package.program / "libgame.so";
  fs::remove(package.program / "version", ec);
  fs::remove(library, ec);
  fs::rename(work / "libgame.so", library, ec);
  if (ec) {
    return false;
  }
  fs::permissions(library, fs::perms::owner_read | fs::perms::owner_exec, ec);
  return fs::copy_file(work / "version", package.program / "version", fs::copy_options::overwrite_existing, ec);
}

}  // namespace condemned

#endif
