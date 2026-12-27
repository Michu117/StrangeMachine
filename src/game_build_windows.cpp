// Makes the game library from the player's default.xex on Windows. tools/package/build-game.sh is the same
// work on Linux. The result is a library and not a program, see game_module.h.

#include "game_build.h"

#include <rex/platform.h>

#if REX_PLATFORM_WIN32

#include <algorithm>
#include <format>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include <rex/string/text.h>

#include "package.h"
#include "text.h"
#include "windows_process.h"

namespace condemned {
namespace {

namespace fs = std::filesystem;

constexpr const char* kTarget = "--target=x86_64-w64-windows-gnu";
constexpr u64 kMemoryForEach = 1'500'000'000;

// How many compilers fit in the memory, and one processor for the player.
size_t GetJobCount() {
  MEMORYSTATUSEX memory{};
  memory.dwLength = sizeof(memory);
  GlobalMemoryStatusEx(&memory);
  const u64 by_memory = memory.ullAvailPhys / kMemoryForEach;
  const u64 processors = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
  const u64 by_processor = processors > 1 ? processors - 1 : 1;
  // A wait takes 64 processes at most.
  return static_cast<size_t>(std::clamp<u64>(std::min(by_memory, by_processor), 1, 60));
}

// Waits for the program, and returns whether it succeeded.
bool Finish(HANDLE process) {
  if (!process) {
    return false;
  }
  WaitForSingleObject(process, INFINITE);
  DWORD code = 1;
  GetExitCodeProcess(process, &code);
  CloseHandle(process);
  return code == 0;
}

}  // namespace

void GameBuild::Stop() {
  stopped_ = true;
  {
    std::scoped_lock lock(mutex_);
    if (job_) {
      TerminateJobObject(job_, 1);
    }
  }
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
  SECURITY_ATTRIBUTES inherited{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
  const HANDLE output = CreateFileW(log.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    &inherited, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  const HANDLE job = CreateJobObjectW(nullptr, nullptr);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
  limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
  {
    std::scoped_lock lock(mutex_);
    job_ = job;
  }
  std::error_code ec;
  fs::remove_all(work, ec);
  const bool made = output != INVALID_HANDLE_VALUE && job && Make(*package, game, work, output, job);
  {
    std::scoped_lock lock(mutex_);
    job_ = nullptr;
  }
  CloseHandle(job);
  CloseHandle(output);
  fs::remove_all(work, ec);
  if (!made && !stopped_) {
    const std::string name = rex::string::PathToUTF8(log);
    Fail(std::vformat(GetText(Text::kBuildFailed), std::make_format_args(name)));
  }
  return made;
}

bool GameBuild::Make(const Package& package, const fs::path& game, const fs::path& work, void* output,
                     void* job) {
  const auto run = [&](std::vector<std::string> command) {
    return stopped_ ? nullptr : StartProcess(command, work, output, job);
  };
  const fs::path& kit = package.kit;
  const std::string kit_text = rex::string::PathToUTF8(kit);

  // The recompiler reads the executable, and in our code which functions of the game it replaces.
  std::error_code ec;
  fs::create_directories(work / "game", ec);
  if (!fs::copy_file(game / "default.xex", work / "game" / "default.xex", ec) || ec) {
    return false;
  }
  fs::copy(kit / "src", work / "src", fs::copy_options::recursive, ec);
  if (ec || !fs::copy_file(kit / "condemned_manifest.toml", work / "condemned_manifest.toml", ec)) {
    return false;
  }
  if (!Finish(run({rex::string::PathToUTF8(package.libraries / "rexglue.exe"), "codegen",
                   "condemned_manifest.toml"}))) {
    return false;
  }

  std::vector<fs::path> sources = {"src/game_module_dll.cpp"};
  for (const auto& entry : fs::directory_iterator(work / "generated" / "default", ec)) {
    // Not the registration, which only a program without a function table needs.
    if (entry.path().extension() == ".cpp" && entry.path().filename() != "condemned_register.cpp") {
      sources.push_back(fs::path("generated/default") / entry.path().filename());
    }
  }

  // Relative paths where possible: the current folder is the work folder.
  const std::string compiler = kit_text + "\\bin\\clang++.exe";
  const std::vector<std::string> flags = {compiler, kTarget, "-O3", "-DNDEBUG", "-std=gnu++23",
                                          "-march=x86-64-v2", "-g0", "-DNOMINMAX", "-DWIN32_LEAN_AND_MEAN",
                                          "-DREX_PHYSICAL_OFFSET_IN_CODE=0",
                                          "-DIMGUI_USER_CONFIG=\"rex/ui/imgui_config.h\"",
                                          "-Igenerated/default", "-isystem", kit_text + "\\include-sdk"};
  const auto with = [](std::vector<std::string> words, const std::vector<std::string>& more) {
    words.insert(words.end(), more.begin(), more.end());
    return words;
  };
  if (!Finish(run(with(flags, {"-x", "c++-header", "generated/default/condemned_pch.h", "-o", "pch.pch"})))) {
    return false;
  }

  std::vector<std::string> link = {compiler, kTarget, "-shared", "-static", "-s"};
  std::vector<HANDLE> running;
  const size_t jobs = GetJobCount();
  size_t next = 0;
  size_t done = 0;
  bool good = true;
  while (good && done < sources.size()) {
    while (good && running.size() < jobs && next < sources.size()) {
      const std::string source = rex::string::PathToUTF8(sources[next]);
      const std::string object = std::format("{}.o", next);
      const HANDLE process = run(with(flags, {"-include-pch", "pch.pch", "-c", source, "-o", object}));
      if (process) {
        running.push_back(process);
        link.push_back(object);
        ++next;
      } else {
        good = false;
      }
    }
    if (!running.empty()) {
      const DWORD ended =
          WaitForMultipleObjects(static_cast<DWORD>(running.size()), running.data(), FALSE, INFINITE);
      const size_t index = ended - WAIT_OBJECT_0;
      if (index >= running.size()) {
        good = false;
        break;
      }
      good = Finish(running[index]) && good;
      running.erase(running.begin() + static_cast<std::ptrdiff_t>(index));
      ++done;
      progress_ = static_cast<f32>(done) / static_cast<f32>(sources.size() + 1);
    }
  }
  if (!running.empty()) {
    TerminateJobObject(job, 1);
    for (const HANDLE process : running) {
      Finish(process);
    }
  }
  if (!good) {
    return false;
  }

  const std::string libraries = kit_text + "\\lib-sdk\\";
  link = with(std::move(link), {libraries + "librexppc.a", libraries + "librexbase.a",
                                libraries + "rexkernel.lib", libraries + "rexxam.lib",
                                libraries + "rexxbdm.lib", "-o", "game.dll"});
  if (!Finish(run(link))) {
    return false;
  }
  // The version goes last: the program takes the library only with the right one.
  fs::remove(package.program / "version", ec);
  fs::rename(work / "game.dll", package.program / "game.dll", ec);
  if (ec) {
    return false;
  }
  return fs::copy_file(kit / "version", package.program / "version", ec) && !ec;
}

}  // namespace condemned

#endif
