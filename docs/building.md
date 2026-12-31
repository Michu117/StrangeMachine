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

## Disk space

Git holds about 1.5 MB. Everything large is ignored by it, and almost all of it is in `out/`, which grew to 129 GB before the
cleaning of 2026-12-31. See what takes the space with `du -xh --max-depth=2 out | sort -rh | head -30`.

These can be deleted when no test uses them:

| Folder | What it is | How to get it again |
| --- | --- | --- |
| `out/lab/appimage` | Test installations in three clean systems, 10 GB | `tools/package/test.sh out/lab/appimage DISC.iso` |
| `out/lab/disc` | Trimmed disc images, 5 GB each | `tools/lab/trim_image.py IMAGE OUTPUT`, see [lab.md](lab.md#disc-images) |
| `out/lab/*/home`, `out/lab/record/*/config` | Copies of the installed game or of the image, made by tests of the launcher | install again from the image |
| `out/vm` | The Windows test machine, 30 GB | `tools/windows/vm/vm.py create`, see [windows.md](windows.md#test-machine) |
| `out/android/llvm/build` | Intermediate files of the compiler for the phone, 7.5 GB | `tools/android/build-compiler.sh`; only needed to change the compiler |

Keep these:

- `game/` and `user/`: the game data and the saved games.
- `out/lab/record/*/video.mkv`: recordings. They can't be repeated exactly, and videos may link to them.
- `out/android/compiler` and `out/android/llvm/llvm-project-*.src`: the finished compiler and the headers that `kit.sh` takes.
- `refs/`, `sdk/`, `generated/` and the rest of `out/android` and `out/win`: the builds need them.

A test that installs the game leaves 3.5 GB or more: delete that copy when the test is over. On btrfs, copies can share their blocks, so
deleting frees less than `du` says; `btrfs filesystem du -s FOLDER` shows the real size under "Exclusive".
