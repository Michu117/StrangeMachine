# Windows

**State, 2026-12-28: released in v1.0.0.** Built on Linux. Tested with Proton on an RTX 3050, and v0.5.0 also in a virtual
Windows 11 without a graphics card. Not tried yet on a real Windows computer with its own card.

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
| The `.exe` of v0.5.0 | unpacks itself, makes the game, opens the launcher again |
| New game and first save, with the `game.dll` made in the Windows machine | works |
| Continue with a save from Linux | works |

The owner installed the released `.exe` of v0.5.0 with Lutris on the same computer (2026-12-27): everything worked. The logs
show two sessions of a few minutes on the RTX 3050 with Direct3D 12, without a crash, and a saved game. In a virtual
machine the owner's attempt did not load, like ours below.

Not tested: gamepads, frame rate, other levels, the precise shader math for NVIDIA with Direct3D 12.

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

After the installation, `vm.py save installed` with the machine stopped, and `vm.py restore installed` before a test:
no test needs another installation. The machine was deleted on 2026-12-31 to free 30 GB: create it again before the next test. `tools/windows/vm/test.sh` installs and starts the game there.

It has no graphics card. Without one the program uses WARP, the software renderer of Direct3D 12, at about one
picture per second.

**No level was reached in this machine.** A new game stayed at the loading screen for more than seven minutes, until the
test was stopped (2026-12-27). The process kept reading its files, slowly, so the software renderer is the likely
cause, but this is not proven. With Proton and an RTX 3050 the same `.exe` and the same `game.dll` load the level.

| Tested in Windows 11 (26200), 16 processors, 8 GB, v0.5.0 | Result |
| --- | --- |
| Start without the Visual C++ libraries | the question, in the language of Windows |
| Unpacking, with a progress window | works |
| Installing from the disc image, with a space in its path | works |
| Making the game | 6 min 30 s from opening the `.exe` to the launcher |
| Launcher: Graphics, Controls, Settings | work with the keyboard |
| Player name | typed, saved, shown in the menu of the game |
| Second start | opens the game directly |
| Logos, title, main menu, loading screen | drawn correctly, slow |

The machine froze once after five minutes at the loading screen, with 8 GB. The cause is unknown; it was not seen again
in shorter runs with 14 GB.

## To do

- Try a real graphics card on a real Windows, above all that a level loads.
- The precise shader math for NVIDIA was only checked with Vulkan on Linux.
- The title of the window is still the one of the SDK.
