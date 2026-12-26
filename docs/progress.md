# Progress

Plan and phases: [roadmap.md](roadmap.md).

## Status

| Step | State |
| --- | --- |
| Clone references | Done |
| Build ReXGlue on Linux | Done, v0.16.0 from source, with PipeWire, PulseAudio and ALSA |
| Analyze `default.xex` and generate C++ | Done, no analysis errors |
| Compare with Condemned 2 Recomp | First pass done, see [comparison](condemned2-comparison.md) |
| Compile the game | In progress |
| Boot to menu | Not started |

## Target executable

- Disc: USA, Europe (En, Fr, De, Es, It). Title ID `534507D2`, version 0.0.0.2
- `default.xex` SHA-256: `9d2dbd7a709b68f587e59564819315f3955585b91a533ddae241cc832da59fcf`
- Load address `0x82000000`, entry point `0x821740A8`
- Archives use the magic `RATL`, version 3: byte-swapped form of the PC `LTAR`

## Log

### SDK: configure failed on missing packages

SDL3 stopped with `Couldn't find dependency package for XCURSOR`. Fixed by
installing the X11, Wayland, GTK and audio development packages.

### Lab

`tools/lab` runs the game on a virtual display with recorded, silent audio. See
[lab.md](lab.md). Self-test passed with a Vulkan window and a 440 Hz tone.

## Crashes

None recorded yet; the game has not been run.

## Documentation policy

Every change updates the docs in the same commit: status, log entries and crashes
here, and larger topics in their own file under `docs/`.
