# Condemned 2 Recomp: what applies here

Compared against `psxrestore/Condemned2Recomp` at `3fa4cb9` (BSD-3-Clause), which
pins an older SDK (manifest says 0.10.0; this project uses 0.16.0).

No guest address carries over: the executables are different builds. "Present"
below only means the name exists as a string in our decrypted `default.xex`.
The matching functions have not been located yet.

| Condemned 2 feature | Evidence in Condemned 1 | Plan |
| --- | --- | --- |
| Frame limiter off (`MaxFPS`) | Present; disc `autoexec.cfg` sets 45 | Test through config first |
| V-sync off (`VSyncOnFlip`) | Present; disc `autoexec.cfg` sets 1 | Test through config first |
| Snow toggle (`SnowEnable`) | Present | Optional, later |
| Screen effects (`EnableScreenEffects`) | Not in XEX (it is in the PC client) | Does not apply as is |
| FOV scale | `CameraFOV`, `CameraFovX`, `CameraFovY` present | Locate and hook, later |
| Shadow LOD | `ShadowLOD`, `LightShadowLOD` present | Locate and hook, later |
| Native mouse look | `MouseSensitivity` present | Investigate after the menu works |
| Resolution mid-asm hooks | Not checked | Investigate after the menu works |
| `_stricmp` replacement | Not checked | Only if the same bug appears |
| Extra function starts, switch table | Codegen validates without any | Not needed so far |
| Bundles / SWF hooks | Different assets here (`.Arch00`) | Not expected to apply |

Its hook code calls Windows APIs (`VirtualAlloc`, `sscanf_s`) and its README marks
Linux as untested, so ideas are reusable but the code is not portable as is.

## PC version as a naming reference

Strings of 8+ characters from the PC binaries that also occur in the XEX:

| PC binary | Shared | Total |
| --- | --- | --- |
| `GameServer.dll` | 5435 | 8648 |
| `GameClient.dll` | 3282 | 5718 |
| `EngineServer.dll` | 804 | 1689 |
| `Condemned.exe` | 1267 | 3048 |
