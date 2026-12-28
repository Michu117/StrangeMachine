# Licensing notes

Project notes, not legal advice.

- Code in this repository: BSD-3-Clause.
- ReXGlue SDK libraries: the SDK's own BSD-style license.
- `rexglue` tool: GPL-2.0-or-later, because it includes the binutils PowerPC
  disassembler. The SDK states that games built with it do not link that code.
- FFmpeg and libmspack: LGPL, linked into the SDK libraries. Shipping binaries
  means including the license texts and source, and letting users replace them.
- Condemned 2 Recomp: BSD-3-Clause. Keep its copyright notice if code is reused.
- NocturneRecomp: MIT. Same rule.
- OpenCE: AGPL-3.0. Do not copy its code here.
- Barlow Condensed font in `src/fonts`: SIL Open Font License 1.1, built into the program. A binary
  release must include `src/fonts/OFL.txt`.
- Game data and generated C++: never in this repository.
- Releases contain no recompiled game code either (decision of the owner, 2026-12-27). The packages
  bring the recompiler and a compiler, and make the game from the player's disc on their computer.
- `tools/package/package.sh` and `tools/windows/package.sh` search the finished package for generated code and fail when they find any.
- The AppImage brings the GPL `rexglue` tool as a separate program, and the licences of the SDK, the
  compiler and its libraries. The Windows program has the same in its folder `licenses`. The release notes link to the source of the exact SDK version.
- Microsoft: our Windows program is built with the headers and libraries of the Visual Studio Build Tools, under
  their licence. The package has no file of Microsoft. The player gets the Visual C++ libraries from Microsoft,
  and the game is made with LLVM-MinGW, which is free, see [windows.md](windows.md).
- Android: the app for players brings Clang and LLD (Apache-2.0 with LLVM exceptions), the GPL `rexglue` tool as a separate
  program, and headers of the NDK. **It does not carry their licence texts yet: that must be solved before a release.**
  `tools/android/package.sh` searches it for generated code too. The test app has the game inside and is never published.
- RaymanOriginsRecomp: GPL-3.0. Only the idea of touch buttons for actions; none of its code or icons.
