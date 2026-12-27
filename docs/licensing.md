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
- Releases contain no recompiled game code either (decision of the owner, 2026-12-27). The AppImage
  brings the recompiler and a compiler, and makes the game from the player's disc on their computer.
- `tools/package/package.sh` searches the finished package for generated code and fails when it finds any.
- The AppImage brings the GPL `rexglue` tool as a separate program, and the licences of the SDK, the
  compiler and its libraries. The release notes link to the source of the exact SDK version.
