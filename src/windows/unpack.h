// The package inside StrangeMachine.exe: like an AppImage, the player downloads one file.

#pragma once

#include <string>

namespace condemned {

// The folder with the unpacked package: "package\ID" in the player's folder. Unpacks it at the first
// start of this version, with a window that shows the progress, and removes those of other versions.
// Without a package in this program (a folder for tests), the folder of the program. Empty after an
// error, which the player has seen, or when they closed the window.
std::wstring GetPackageFolder();

}  // namespace condemned
