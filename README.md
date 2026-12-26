# CondemnedRecomp

Native port of the Xbox 360 version of *Condemned: Criminal Origins*, built by
static recompilation with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

Work in progress. Targets: Linux x64 first, then Windows, then Android ARM64.

**No game data or recompiled game code is included.** You need your own copy of
the Xbox 360 game; the recompiled C++ is generated from it on your machine.

## Approach

1. Recompile `default.xex` and run it on the ReXGlue runtime.
2. Gradually replace recompiled functions with original, portable C++, keeping
   the game runnable at every step.

## Playing

After `tools/setup.sh`, run `tools/play.sh`. Keyboard and mouse use the default keys
of the PC version, listed in [docs/controls.md](docs/controls.md). Gamepads should
work through SDL, but are untested.

## Documentation

- [Roadmap](docs/roadmap.md): phases and tasks
- [Performance](docs/performance.md): frame rates and how to measure them
- [Progress](docs/progress.md): current state, log and crashes
- [Building](docs/building.md)
- [Controls](docs/controls.md)
- [Development lab](docs/lab.md)
- [Condemned 2 Recomp comparison](docs/condemned2-comparison.md)
- [Licensing notes](docs/licensing.md)

## License

Original code in this repository is BSD-3-Clause, see [LICENSE](LICENSE).
This project is not affiliated with the game's developers or publishers.
