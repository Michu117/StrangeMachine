// Makes the game from the player's default.xex, for a package that comes without it.

#include "game_build.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <format>
#include <utility>

#include <rex/string/text.h>

#include "text.h"

#if defined(__linux__) && !defined(__ANDROID__)
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

// Only the programs of a package define it.
extern "C" __attribute__((weak)) bool condemned_is_setup_program();

namespace condemned {
namespace {

namespace fs = std::filesystem;

constexpr u64 kNeededSpace = 1'500'000'000;  // The generated code, its objects and the program.

}  // namespace

bool IsSetupProgram() {
  return condemned_is_setup_program && condemned_is_setup_program();
}

void GameBuild::Start(fs::path game) {
  if (state_ == State::kRunning) {
    return;
  }
  Stop();
  stopped_ = false;
  progress_ = 0;
  state_ = State::kRunning;
  thread_ = std::thread([this, game = std::move(game)] {
    const bool made = Run(game);
    state_ = made ? State::kDone : stopped_ ? State::kIdle : State::kFailed;
  });
}

void GameBuild::Fail(std::string message) {
  std::scoped_lock lock(mutex_);
  error_ = std::move(message);
}

std::string GameBuild::GetError() const {
  std::scoped_lock lock(mutex_);
  return error_;
}

bool GameBuild::HasSpace(const fs::path& program) {
  std::error_code ec;
  fs::create_directories(program, ec);
  const auto space = fs::space(program, ec);
  if (!ec && space.available < kNeededSpace) {
    const std::string needed = std::format("{:.1f}", static_cast<f64>(kNeededSpace) / 1e9);
    const std::string free = std::format("{:.1f}", static_cast<f64>(space.available) / 1e9);
    Fail(std::vformat(GetText(Text::kNoSpace), std::make_format_args(needed, free)));
    return false;
  }
  return true;
}

#if defined(__linux__) && !defined(__ANDROID__)

std::optional<Package> GetPackage() {
  // The start script of the package sets these.
  const char* kit = std::getenv("CONDEMNED_KIT");
  const char* libraries = std::getenv("CONDEMNED_LIBRARIES");
  const char* program = std::getenv("CONDEMNED_PROGRAM");
  if (!kit || !libraries || !program) {
    return std::nullopt;
  }
  return Package{kit, libraries, program, fs::path(program).parent_path() / "logs"};
}

std::string GetPackageVersion() {
  return {};  // The start script compares the versions.
}

rex::CLIArgList PrepareRun(const rex::CLIArgList& arguments) {
  return arguments;
}

void GameBuild::Stop() {
  stopped_ = true;
  if (const int process = process_; process > 0) {
    // Not SIGTERM: the recompiler finishes its work first, and the window would wait for it.
    kill(-process, SIGKILL);
  }
  if (thread_.joinable()) {
    thread_.join();
  }
  if (const auto package = GetPackage()) {
    std::error_code ec;
    fs::remove_all(package->program / "build", ec);
  }
}

bool GameBuild::Run(const fs::path& game) {
  const auto package = GetPackage();
  if (!package) {
    Fail(GetText(Text::kInternal));
    return false;
  }
  const std::string kit = package->kit.string();
  const std::string libraries = package->libraries.string();
  const std::string program = package->program.string();
  if (!HasSpace(program)) {
    return false;
  }

  const std::string script = kit + "/build-game.sh";
  const std::string game_text = rex::string::PathToUTF8(game);
  const std::string log = (package->logs / "build.log").string();
  std::array<const char*, 7> arguments = {"bash",    script.c_str(),  kit.c_str(), libraries.c_str(),
                                          game_text.c_str(), program.c_str(), nullptr};
  std::array<int, 2> pipe_ends{};
  if (pipe2(pipe_ends.data(), O_CLOEXEC) != 0) {
    Fail(GetText(Text::kInternal));
    return false;
  }
  posix_spawn_file_actions_t files;
  posix_spawn_file_actions_init(&files);
  posix_spawn_file_actions_adddup2(&files, pipe_ends[1], STDOUT_FILENO);
  posix_spawn_file_actions_addopen(&files, STDERR_FILENO, log.c_str(),
                                   O_WRONLY | O_CREAT | O_TRUNC, 0644);
  // Its own group, so that Stop also ends the compilers.
  posix_spawnattr_t attributes;
  posix_spawnattr_init(&attributes);
  posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETPGROUP);
  posix_spawnattr_setpgroup(&attributes, 0);
  pid_t process = 0;
  const int spawned = posix_spawnp(&process, "bash", &files, &attributes,
                                   const_cast<char* const*>(arguments.data()), environ);
  posix_spawn_file_actions_destroy(&files);
  posix_spawnattr_destroy(&attributes);
  close(pipe_ends[1]);
  int status = -1;
  if (spawned == 0) {
    process_ = process;
    if (stopped_) {
      kill(-process, SIGKILL);  // Stop came before there was a process.
    }
    if (FILE* output = fdopen(pipe_ends[0], "r")) {
      std::array<char, 256> line{};
      while (std::fgets(line.data(), static_cast<int>(line.size()), output)) {
        int done = 0;
        int total = 0;
        if (std::sscanf(line.data(), "PROGRESS %d %d", &done, &total) == 2 && total > 0) {
          progress_ = static_cast<f32>(done) / static_cast<f32>(total);
        }
      }
      std::fclose(output);
    }
    waitpid(process, &status, 0);
    process_ = 0;
  } else {
    close(pipe_ends[0]);
  }
  if (status == 0) {
    return true;
  }
  if (!stopped_) {
    Fail(std::vformat(GetText(Text::kBuildFailed), std::make_format_args(log)));
  }
  return false;
}

#endif

}  // namespace condemned
