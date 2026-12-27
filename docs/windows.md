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

## To do

- The graphics card of the launcher sets `gpu.vulkan.device`, so it does nothing with Direct3D 12, which has
  `gpu.d3d12.adapter`. The precise shader math for NVIDIA was only checked with Vulkan on Linux.
- Run on a real Windows in a virtual machine, then on a real graphics card.
- `src/game_build.cpp` starts the work with `posix_spawn` and `bash`. Windows needs its own version.
- **Making the game on the player's computer.** The files of Microsoft may not be redistributed inside our
  package. Candidates: download them on the player's computer after they accept the licence, or a toolchain
  with free libraries, for which the SDK would have to be built again. To be decided with the owner.
