# Strange Machine

Native port of the Xbox 360 version of *Condemned: Criminal Origins*, built by
static recompilation with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

Work in progress. Targets: Linux x64 first, then Windows, then Android ARM64.

You need your own copy of the Xbox 360 game (USA, Europe disc). **This repository has no
game data and no recompiled game code**: the C++ is generated from your disc when you build.
The releases will have neither: they generate the game from your disc on your computer.

## Approach

1. Recompile `default.xex` and run it on the ReXGlue runtime.
2. Gradually replace recompiled functions with original, portable C++, keeping
   the game runnable at every step.

## Playing on Linux

The AppImage is not released yet. When it is:

1. Download `StrangeMachine-x86_64.AppImage` from the releases of this repository.
2. Allow it to run (file properties, or `chmod +x`) and double click it.
3. Choose your disc image once. Graphics, controls and language are in the launcher.

It needs a Vulkan driver and a system from 2024 or later, see
[docs/packaging.md](docs/packaging.md). Keyboard and mouse use the default keys of the PC
version, listed in [docs/controls.md](docs/controls.md). An Xbox Series pad works too.

From a build of your own: `tools/setup.sh`, then `tools/play.sh`.

## Documentation

- [Roadmap](docs/roadmap.md): phases and tasks
- [Performance](docs/performance.md): frame rates and how to measure them
- [Progress](docs/progress.md): current state, log and crashes
- [Building](docs/building.md)
- [AppImage and releases](docs/packaging.md)
- [Controls](docs/controls.md)
- [Development lab](docs/lab.md)
- [Condemned 2 Recomp comparison](docs/condemned2-comparison.md)
- [Licensing notes](docs/licensing.md)

## Credits

Built on the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk), which builds on
[Xenia](https://github.com/xenia-project/xenia) and
[XenonRecomp](https://github.com/hedge-dev/XenonRecomp). The game is the work of Monolith
Productions and SEGA. Everyone else is in [CREDITS.md](CREDITS.md).

## License

Original code in this repository is BSD-3-Clause, see [LICENSE](LICENSE).
The project was called CondemnedRecomp until December 2026. It is not affiliated with the game's developers or publishers.
