# AppImage and releases

**State: the package of today contains the compiled game, so it is only for local tests.** The one to
release will contain no game code:

1. The launcher asks for the disc image, checks it and copies the files, as now.
2. The bundled `rexglue` generates the C++ from `default.xex` of the player.
3. A bundled Clang and lld compile it and link it with our code, which comes compiled.
4. The result stays in the player's folder and starts directly from then on.

`tools/package/toolkit.sh` collects the recompiler, compiler, headers and our compiled code (317 MB before
compression, no game code), and `tools/package/build-game.sh` makes the game with them. Neither is in the
AppImage yet, and the launcher does not call them yet.

One file that starts with a double click on most desktop Linux systems. The player chooses the disc
image once in the launcher.

| Step | Command | Time |
| --- | --- | --- |
| Build | `tools/package/package.sh` | about 10 minutes the first time |
| Test on clean systems | `tools/package/test.sh out/lab/appimage` | 3 minutes, then 1 minute |

## How it is built

- In an Ubuntu 24.04 container (podman), with Clang 20 and libstdc++ 13, against the released SDK
  v0.16.0 package. A program needs at least the glibc it was built with, and the development machine has
  a very new one. The downloads are pinned by hash.
- It uses the generated code of `tools/setup.sh`, so the disc is needed to build it.
- Inside: the program, the SDK libraries, SDL3 and the licences. Not inside: the graphics driver, X11,
  Wayland and libstdc++, which come from the system, because mixing drivers with other versions fails.

## Where it keeps things

The SDK recognises an AppImage and uses `~/.config/condemned` (`$XDG_CONFIG_HOME`): `game/` (3.4 GB from
the disc), `user/` (saves), `logs/` and `condemned.toml`. A new AppImage finds them again.

## Needs

- glibc 2.39: Ubuntu 24.04, Fedora 40, Debian 13 or newer, and the like.
- A Vulkan driver and a CPU as in the SDK's requirements.
- FUSE for the double click. Without it: `./CondemnedRecomp-x86_64.AppImage --appimage-extract-and-run`.

## Tested

2026-12-27, the local package with the game inside, in clean containers on the Intel GPU: Debian 13,
Fedora 42 and Ubuntu 24.04 show the launcher and reach the title screen of the game. Without sound, gamepad,
FUSE or an NVIDIA card, which these containers do not have.

The game keeps the memory of the console in `/dev/shm`. Where that is tiny, as the 64 MB of a container,
it stops with a bus error (exit 135).
