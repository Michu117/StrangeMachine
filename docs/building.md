# Building on Linux

For the other systems, also built on Linux: [Windows](windows.md#build-on-linux) and [Android](android.md#tools). The packages for
players are in [packaging.md](packaging.md).

Install the packages below, then run:

```
tools/setup.sh /path/to/your/disc.iso
```

The script builds the pinned SDK, extracts the disc to `game/`, checks the hash
of `default.xex` and builds the game. It skips finished steps when run again.
The sections after the packages describe the same steps by hand.

Developed on Nobara 44 with Clang 22 and GCC 16.

## 1. Packages

Clang 20 or newer, lld, CMake 3.25 or newer, Ninja, and on Fedora-based systems:

```
sudo dnf install gtk3-devel libXScrnSaver-devel libXcursor-devel libXi-devel \
  libXrandr-devel libXfixes-devel libXtst-devel wayland-protocols-devel \
  libdecor-devel alsa-lib-devel pulseaudio-libs-devel pipewire-devel mesa-libEGL-devel
```

## 2. SDK

The SDK is built from source because its release packages require libstdc++ 13.
Use a path without spaces or `&`.

```
git clone --recursive --branch v0.16.0 https://github.com/rexglue/rexglue-sdk refs/rexglue-sdk
cd refs/rexglue-sdk
cmake --preset linux-amd64
cmake --build out/build/linux-amd64 --config Release --target install
cd ../..
```

## 3. Game data

```
refs/rexglue-sdk/out/install/linux-amd64/bin/rexglue vfs dump /path/to/disc.iso game
```

This gives `game/default.xex`. The expected hash is in [progress.md](progress.md). Git ignores this folder.

## 4. Game

```
cmake --preset linux-amd64 -DCMAKE_PREFIX_PATH=$PWD/refs/rexglue-sdk/out/install/linux-amd64
cmake --build --preset linux-amd64-release
```

The build runs codegen first and writes about 219 MB of C++ to `generated/`.
Do not commit or publish that folder: it is derived from the game.

## Useful runtime settings

Pass them as `--name=value`.

| Setting | Use |
| --- | --- |
| `title.game_root` | Folder with the game data |
| `title.game_vfs_overlay` | Folder whose files replace the game's, without changing the originals |
| `kernel.headless` | System dialogs return at once |
| `log.level` | `trace`, `debug`, `info`, `warn`, `error` |
| `gpu.vulkan.device` | Physical GPU index. The default is the dedicated card, see [launcher.md](launcher.md) |

For test runs, use the [lab](lab.md).
