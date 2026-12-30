# AppImage and releases

The package contains no game code. On the first start:

1. The launcher asks for the disc image, checks it and copies the files, as now.
2. The bundled `rexglue` generates the C++ from `default.xex` of the player.
3. A bundled Clang and lld compile it and link it with our code, which comes compiled.
4. The result stays in the player's folder and starts directly from then on.

| File in `tools/package` | What it does |
| --- | --- |
| `package.sh` | builds everything in the container and makes the AppImage |
| `toolkit.sh` | collects recompiler, compiler, headers, licences and our compiled code (317 MB uncompressed) |
| `AppRun` | starts the finished game, or the setup program when there is none or the package is newer |
| `build-game.sh` | makes the game on the player's computer |
| `make_logo.py` | draws the logo, `condemned.svg`: a gear with an eye and a broken tooth on the red notice of the launcher |
| `test.sh` | does the whole installation on clean systems |
| `release.sh` | publishes the three packages, and refuses one that has game code or was made of other sources |
| `sources.sh` | prints a hash of the sources of a package, which `release.sh` compares |

The setup program is the launcher itself, linked with `src/setup_stub.cpp` in place of the game
(`src/game_build.h`). It ends with code 76 when the game is ready, and `AppRun` then starts it.

One file that starts with a double click on most desktop Linux systems. The player chooses the disc
image once in the launcher.

| Step | Command | Time |
| --- | --- | --- |
| Build | `tools/package/package.sh` | about 10 minutes the first time |
| Test on clean systems | `tools/package/test.sh out/lab/appimage DISC.iso` | about 10 minutes |
| Publish | `tools/package/release.sh VERSION NOTES.md` | the upload |

## How it is built

- In an Ubuntu 24.04 container (podman), with Clang 20 and libstdc++ 13, against the released SDK
  v0.16.0 package. A program needs at least the glibc it was built with, and the development machine has
  a very new one. The downloads are pinned by hash.
- It needs a finished `tools/setup.sh`, so the disc is needed to build it, but no generated code goes in.
- Inside: the program, the SDK libraries, SDL3, the toolkit and the licences. Not inside: the graphics driver, X11,
  Wayland and libstdc++, which come from the system, because mixing drivers with other versions fails.

## Where it keeps things

`AppRun` passes `~/.config/strange-machine` (or `$XDG_CONFIG_HOME/strange-machine`) as `app.root`: `game/` (3.4 GB from
the disc), `program/` (the made game), `user/` (saves), `logs/` (see [Logs](#logs)) and `condemned.toml`. A new AppImage finds them again.

## Needs

- glibc 2.39: Ubuntu 24.04, Fedora 40, Debian 13 or newer, and the like.
- A Vulkan driver and a CPU as in the SDK's requirements.
- FUSE for the double click. Without it: `./StrangeMachine-x86_64.AppImage --appimage-extract-and-run`.

## Tested

2026-12-28, v1.0.0 (93 MB): the same three systems, up to the title screen. Everything ran at the same time on a laptop in
power saving mode, so it took 17 to 19 minutes.

2026-12-27, v0.5.0 (89 MB), the same installation, one system after the other with all 20 threads (a Windows
installation ran beside them):

| System | Disc copied | Game ready | Second start |
| --- | --- | --- | --- |
| Debian 13 | 2 s | 3 min 42 s | title screen |
| Fedora 42 | 5 s | 3 min 36 s | title screen |
| Ubuntu 24.04 | 6 s | 3 min 48 s | title screen |

2026-12-27, v0.4.0 (89 MB), from the disc image to the title screen in clean containers without compiler and
network, on the Intel GPU:

| System | Disc copied | Game ready | Second start |
| --- | --- | --- | --- |
| Debian 13 | 4 s | 7 min 38 s | title screen |
| Fedora 42 | 4 s | 7 min 38 s | title screen |
| Ubuntu 24.04 | 4 s | 8 min 57 s | title screen |

The three ran at the same time, each with 6 of the 20 threads of an i7 laptop. The game alone, with 18 jobs,
took 2 min 45 s. The last package differs from the one of the whole installation only in `AppRun`, and its
second start was tested again. On the development system the AppImage mounts through FUSE, and the game starts
from that mount with the RTX 3050. Also tested in the lab: cancel, retry, and a compiler that fails. The containers have no sound, gamepad
or NVIDIA card.

The game keeps the memory of the console in `/dev/shm`. Where that is tiny, as the 64 MB of a container,
it stops with a bus error (exit 135).

## Logs

The AppImage keeps `latest.log` and `previous.log`, with warnings, errors and crashes only. `install.log` and
`build.log` remain only after a failed installation. `AppRun` sets the files and `OnConfigure` in
`src/main.cpp` the levels. The variable `CONDEMNED_KIT`, which `AppRun` sets, tells a package from a
developer build, whose logs stay complete and numbered. `--log.level=info` gives a player the full log.
