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
- Roboto font in `src/fonts`: Apache-2.0, built into the program.
- Game data and generated C++: never in this repository.
