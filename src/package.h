// The parts of a package for players, which makes the game from their disc. A developer build has none.

#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include <rex/cli.h>

namespace condemned {

struct Package {
  std::filesystem::path kit;        // The recompiler, the compiler and our own files.
  std::filesystem::path libraries;  // The SDK.
  std::filesystem::path program;    // In the folder of the player: the finished game.
  std::filesystem::path logs;       // In the folder of the player.
};

// On Linux the start script of the AppImage tells where they are. On Windows they are beside the program.
// On Android the kit is one file in the app, which the work unpacks, and the program is in the private folder.
std::optional<Package> GetPackage();

// What the finished game depends on. A game of another version is made again. Empty without a package.
std::string GetPackageVersion();

// The command line for the app. On Windows it adds what the start script does on Linux: the folder of the
// player and the names of the logs.
rex::CLIArgList PrepareRun(const rex::CLIArgList& arguments);

}  // namespace condemned
