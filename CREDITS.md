# Credits

Strange Machine stands on the work of others. Thank you.

## The game

*Condemned: Criminal Origins* was developed by Monolith Productions and published by SEGA. The game,
its name and its art belong to their owners. This project is not affiliated with them, has none of
their files, and needs your own copy of the disc.

## What this project is built on

- **[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk)** by Tom Clay (crack), Rien (graine),
  Carlos Estrague (mrcmunir) and contributors: the recompiler and the runtime that make this port
  possible. BSD-3-Clause; the `rexglue` tool is
  GPL-2.0-or-later.
- **[Xenia](https://github.com/xenia-project/xenia)** by Ben Vanik and contributors: the Xbox 360
  emulator whose research and code ReXGlue builds on. BSD-3-Clause.
- **[XenonRecomp and XenosRecomp](https://github.com/hedge-dev)** by hedge-dev: the static
  recompilation approach for the Xbox 360 that ReXGlue follows. MIT.
- **[rexdex's recompiler](https://github.com/rexdex/recompiler)**: the first static recompiler for the
  Xbox 360, credited by ReXGlue.

## What helped as a reference

- **[Condemned 2 Recomp](https://github.com/psxrestore/Condemned2Recomp)** by psxrestore: which engine
  settings and patches matter in the sequel, compared in
  [docs/condemned2-comparison.md](docs/condemned2-comparison.md). BSD-3-Clause. No code was copied.
- **[NocturneRecomp](https://github.com/birabittoh/NocturneRecomp)** by Marco Andronaco (birabittoh):
  an Android build of a ReXGlue port, and the script that dumps the program image for our analysis
  tools (used from its own checkout, not copied). MIT.
- **[OpenCE](https://github.com/OpenCommunityEdition/OpenCE)**: the kind of result this project aims
  for. No code was used.
- **[RaymanOriginsRecomp](https://github.com/XDanfr/RaymanOriginsRecomp)**: the idea of touch buttons named after the actions of
  the game. GPL-3.0. No code or icon was used.

## Libraries and other parts

| Part | Used for | Licence |
| --- | --- | --- |
| [SDL](https://libsdl.org) | window, sound, gamepads | Zlib |
| [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut | launcher | MIT |
| [FFmpeg](https://ffmpeg.org) | sound decoding | LGPL |
| [libmspack](https://www.cabextract.org.uk/libmspack/) by Stuart Caie | game file decompression | LGPL |
| [Barlow Condensed](https://github.com/jpt/barlow) by the Barlow Project Authors | launcher font | OFL 1.1 |
| [LLVM, Clang and lld](https://llvm.org) | compile the game on the player's computer or phone | Apache 2.0 with LLVM exceptions |
| libstdc++ and libgcc of [GCC](https://gcc.gnu.org), [glibc](https://www.gnu.org/software/libc/) | headers and start files for that compiler | GPL with runtime exception, LGPL |
| [Android NDK](https://developer.android.com/ndk) | headers and C++ library in the Android app | Apache 2.0 and others, in the package |
| [Zstandard](https://github.com/facebook/zstd) | unpacks the Windows program | BSD |
| [AppImage](https://appimage.org) | the Linux package | MIT |
| [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw) by Martin Storsjö, with LLVM and mingw-w64 | makes the game on the player's Windows computer | Apache-2.0 with LLVM exceptions; mingw-w64: ZPL and others, in the package |

The SDK has more parts, listed in its
[third-party page](https://github.com/rexglue/rexglue-sdk/blob/v0.16.0/docs/site/pages/appendix/third-party.md).
A package carries every licence text in `usr/share/licenses/condemned`.

A name missing or wrong here is a mistake: please open an issue.
