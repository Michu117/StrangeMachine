# Windows

**State, 2026-12-27: the program is built on Linux and runs with Proton. Not run on a real Windows yet, and
there is no package for players.** The work is in the branch `port/windows`.

## Build on Linux

Needs Clang 22, lld, `xwin` and a finished `tools/setup.sh`. The headers and libraries of Microsoft come under
the [licence of the Visual Studio Build Tools](https://visualstudio.microsoft.com/license-terms/): read it, and
use `--accept-license` only if you accept it. Everything goes to `out/win`, which is not in the repository.

```
gh release download v0.16.0 -R rexglue/rexglue-sdk -p '*win-amd64.zip' -O out/win/sdk.zip
unzip -q out/win/sdk.zip -d out/win/sdk
xwin --accept-license --manifest-version 18 --arch x86_64 --cache-dir out/win/xwin-cache splat --output out/win/xwin
cmake -S . -B out/win/build -G "Ninja Multi-Config" -DCMAKE_CONFIGURATION_TYPES=Release \
  -DCMAKE_TOOLCHAIN_FILE=$PWD/tools/windows/toolchain.cmake -DCMAKE_PREFIX_PATH=$PWD/out/win/sdk/win-amd64 \
  -DREXGLUE_HOST_TOOL=PATH_TO_A_LINUX_SDK/bin/rexglue
cmake --build out/win/build --config Release --parallel --target condemned
```

- Manifest 18 is Visual Studio 2026, whose C++ library the SDK package was built with.
- `REXGLUE_HOST_TOOL` is the recompiler for Linux: the one of the Windows package cannot run here.
- `tools/windows/check.sh` only checks that sources compile.

## Run with Proton

`tools/windows/proton.sh PREFIX PROGRAM.exe [ARGUMENTS...]`, inside the lab. Paths in arguments are Windows
paths, such as `Z:\\home\\...`.

| Tested in the lab, RTX 3050 | Result |
| --- | --- |
| Logos, title, demo video (Direct3D 12) | works |
| M03P01 with Direct3D 12, the default, and with Vulkan (`--gpu.driver=vulkan`) | starts, walks, has sound; with a still camera both look like Linux |
| Launcher, Graphics page | opens, keyboard works |
| Player name | typed in the launcher, saved, and shown in the main menu of the game, also with accents |
| Crashes | none, in runs of up to 60 seconds |

Not tested: a real Windows, installing from a disc image, saving, gamepads, frame rate, other levels.

## The package for players

`tools/windows/package.sh` makes `out/win/StrangeMachine-windows-x64.exe`, one file. Like the AppImage, it has nothing of
the game: the player's computer makes it from the disc. It also has no file of Microsoft, whose compiler
libraries may not be passed on. So the game is in two parts, each built with its own toolchain:

| Part | Built with | Where |
| --- | --- | --- |
| `files\strange-machine.exe`: launcher, settings, our replacements of game functions | Clang and the libraries of Microsoft | by us, in the package |
| `game.dll`: the recompiled code | [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw), free, in `files\kit` | on the player's computer |
| `StrangeMachine-windows-x64.exe`: what the player opens, with the rest inside. Finds out if the Visual C++ libraries are missing and leads to Microsoft's download, unpacks the rest and starts it | LLVM-MinGW | by us, in the package |

- **One file:** `src/windows/unpack.cpp` unpacks to `package\ID` in the player's folder, once for each version, with
  a progress window, and removes older ones. It is a tar file compressed with Zstandard at the end of the `.exe`.
- **The seam** is `src/game_module.h`. Two compilers with different C++ libraries meet there, so only plain data
  and functions pass: the library exports one table with the image and the functions that we replace or call.
  `src/game_module_dll.cpp` is the side of the library and `src/game_module_host.cpp` that of the program.
- **C++ names of the SDK:** the generated code calls eight functions of the SDK by a C++ name, and the names differ
  between the compilers. `tools/windows/kit/*.def` maps them. A new SDK version may need changes there: the link
  of `game.dll` fails with the missing name.
- **Making the game** is `src/game_build_windows.cpp`: `rexglue.exe`, then one compiler for each file, as many as
  fit in the memory, then the linker. All run in a job object, so that nothing stays behind when the player cancels.
- **One program** is both setup and game: without a `game.dll` of its version it shows the setup, and
  `src/windows/start.cpp` starts it again when the game is ready.
- **Player's folder:** `%LOCALAPPDATA%\strange-machine`, with the same content as on Linux. The variable
  `STRANGE_MACHINE_DATA` chooses another.

## Test machine

`tools/windows/vm/vm.py` installs a Windows 11 without questions in `out/vm` and runs commands in it: `vm.py` without
arguments shows the help. It has no window, no sound and no network. It needs a Windows image of yours, and
`create accept-license` only if you accept the [licence of Windows](https://microsoft.com/useterms). It is
never activated. `autounattend.xml` is for the Spanish image: another language needs its own locale. `agent.ps1` installs itself
as the system during the installation, and makes the user `lab` an administrator.

It has no graphics card. Without one the program uses WARP, the software renderer of Direct3D 12.

## To do

- Try a real graphics card on a real Windows.
- The precise shader math for NVIDIA was only checked with Vulkan on Linux.
