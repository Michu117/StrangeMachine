// The parts of the app for Android. See package.h.
//
// Android runs programs only from the folder where it installs the libraries of an app, so the compiler, the
// recompiler and an archive with everything else are "libraries" of the app. The finished game is a real library in
// the private folder, which Android allows to load, unlike the shared storage where the game files are.

#include "package.h"

#include <rex/platform.h>

#if REX_PLATFORM_ANDROID

#include <array>
#include <fstream>
#include <system_error>
#include <vector>

#include <SDL3/SDL_system.h>
#include <dlfcn.h>

#include "game_build.h"

namespace condemned {
namespace {

namespace fs = std::filesystem;

// The version is the first file of the archive, which tools/android/kit.sh writes.
constexpr std::streamoff kVersionOffset = 512;
constexpr size_t kVersionSize = 32;

}  // namespace

std::optional<Package> GetPackage() {
  static const std::optional<Package> package = []() -> std::optional<Package> {
    Dl_info library{};
    const char* files = SDL_GetAndroidInternalStoragePath();
    const char* shared = SDL_GetAndroidExternalStoragePath();
    if (!files || !shared || !dladdr(reinterpret_cast<const void*>(&GetPackageVersion), &library)) {
      return std::nullopt;
    }
    const fs::path libraries = fs::path(library.dli_fname).parent_path();
    std::error_code ec;
    if (!fs::exists(libraries / "libkit.so", ec)) {
      return std::nullopt;  // A test app with the game inside.
    }
    return Package{libraries / "libkit.so", libraries, fs::path(files) / "program",
                   fs::path(shared) / "condemned" / "logs"};
  }();
  return package;
}

std::string GetPackageVersion() {
  const auto package = GetPackage();
  std::string version(kVersionSize, '\0');
  std::ifstream in(package ? package->kit : fs::path(), std::ios::binary);
  in.seekg(kVersionOffset);
  return in.read(version.data(), kVersionSize) ? version : std::string();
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
  std::vector<std::string> all = {"--log.file_name=" + (package->logs / log).string()};
  for (const std::string& argument : arguments.GetAll()) {
    all.push_back(argument);
  }
  return rex::CLIArgList::Parse(all);
}

}  // namespace condemned

#endif
