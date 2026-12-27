// The parts of the package for Windows, which has this program in "files" beside "kit", and what the start script does on Linux. See package.h.

#include "package.h"

#include <rex/platform.h>

#if REX_PLATFORM_WIN32

#include <string>
#include <system_error>
#include <vector>

#include <windows.h>
#include <shlobj.h>

#include <rex/string/text.h>

#include "game_build.h"
#include "windows_process.h"

namespace condemned {
namespace {

namespace fs = std::filesystem;

fs::path GetProgramFile() {
  std::wstring name(32768, L'\0');
  name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
  return name;
}

// %LOCALAPPDATA%\strange-machine, or the folder in STRANGE_MACHINE_DATA.
fs::path GetPlayerFolder() {
  std::wstring chosen(32768, L'\0');
  chosen.resize(GetEnvironmentVariableW(L"STRANGE_MACHINE_DATA", chosen.data(),
                                        static_cast<DWORD>(chosen.size())));
  if (!chosen.empty()) {
    return chosen;
  }
  PWSTR local = nullptr;
  fs::path folder;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
    folder = fs::path(local) / "strange-machine";
  }
  CoTaskMemFree(local);
  return folder;
}

}  // namespace

std::optional<Package> GetPackage() {
  static const std::optional<Package> package = []() -> std::optional<Package> {
    const fs::path folder = GetProgramFile().parent_path();
    const fs::path player = GetPlayerFolder();
    std::error_code ec;
    if (player.empty() || !fs::exists(folder / "kit" / "version", ec)) {
      return std::nullopt;
    }
    return Package{folder / "kit", folder, player / "program", player / "logs"};
  }();
  return package;
}

rex::CLIArgList PrepareRun(const rex::CLIArgList& arguments) {
  const auto package = GetPackage();
  if (!package) {
    return arguments;
  }
  std::error_code ec;
  fs::create_directories(package->logs, ec);
  std::string log = "install.log";
  if (!IsSetupProgram()) {
    // Two logs: this session and the one before, for a player who starts the game again after a problem.
    log = "latest.log";
    if (fs::exists(package->logs / log, ec) && fs::file_size(package->logs / log, ec) > 0) {
      fs::rename(package->logs / log, package->logs / "previous.log", ec);
    }
    // Of use only when the setup fails.
    fs::remove(package->logs / "install.log", ec);
    fs::remove(package->logs / "build.log", ec);
  }
  std::vector<std::string> all = {
      "--app.root=" + rex::string::PathToUTF8(package->program.parent_path()),
      "--log.file_name=" + rex::string::PathToUTF8(package->logs / log)};
  for (const std::string& argument : arguments.GetAll()) {
    all.push_back(argument);
  }
  return rex::CLIArgList::Parse(all);
}

int FinishRun(int code, const rex::CLIArgList& arguments) {
  if (!GetPackage() || code != kGameReadyExitCode) {
    return code;
  }
  std::vector<std::string> command = {rex::string::PathToUTF8(GetProgramFile())};
  bool image = true;
  for (const std::string& argument : arguments.GetAll()) {
    // The setup has used the disc image of the first argument: the game must not copy it again.
    if (image && !argument.starts_with("-")) {
      image = false;
      continue;
    }
    command.push_back(argument);
  }
  const HANDLE process = StartProcess(command, {}, nullptr, nullptr);
  if (process) {
    CloseHandle(process);
  }
  return process ? 0 : 1;
}

}  // namespace condemned

#endif
