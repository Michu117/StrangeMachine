# Windows

**State: started, there is no Windows program yet.**

## Checked, 2026-12-27

- All of `src` and three files of the generated game compile for `x86_64-pc-windows-msvc` with Clang 22 on
  Linux (`tools/windows/check.sh`). Nothing was linked or run.
- The SDK has a Windows package with Direct3D 12 and Vulkan (`rexglue-sdk-0.16.0-win-amd64.zip`).

## Plan

1. Build the program on Linux: Clang, `lld-link`, the SDK package, and the headers and libraries of Microsoft
   that `xwin` downloads. Their licence has to be accepted by the owner of the computer.
2. Run it with Proton in the lab.
3. Run it on a real Windows in a virtual machine: installation, paths, saves, gamepads.
4. Direct3D 12 and Vulkan on a real graphics card.

## Open

- **Making the game on the player's computer.** The Linux package brings a compiler and free system headers.
  The headers and libraries of Microsoft may not be redistributed inside our package. Candidates: download
  them on the player's computer, after they accept the licence, or a toolchain with free libraries, for which
  the SDK would have to be built again.
- `src/game_build.cpp` starts the work with `posix_spawn` and `bash`. Windows needs its own version.
