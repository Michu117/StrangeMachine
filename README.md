# Strange Machine
### Condemned: Criminal Origins Recompiled

<img src="tools/package/condemned.svg" alt="A red notice with a gear that has an eye and a broken tooth" width="160">

Native port of the Xbox 360 version of *Condemned: Criminal Origins*, built by
static recompilation with the [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

Runs on Linux and Windows, 64-bit, and on Android 14 or newer. The whole game can be played.

You need your own copy of the Xbox 360 game, see [The disc you need](#the-disc-you-need). **This repository has no
game data and no recompiled game code**: the C++ is generated from your disc when you build.
The releases have neither: they generate the game from your disc on your computer or phone.

## Approach

1. Recompile `default.xex` and run it on the ReXGlue runtime.
2. Gradually replace recompiled functions with original, portable C++, keeping
   the game runnable at every step.

## Playing on Linux

1. Download `StrangeMachine-x86_64.AppImage` from the
   [releases](https://github.com/Michu117/StrangeMachine-Condemned-Criminal-Origins-Recomp/releases).
2. Allow it to run (file properties, or `chmod +x`) and double click it.
3. Choose your disc image once. The game is then made from it on your computer, which takes 3 to 20 minutes.
   Graphics, controls and language are in the launcher.

It needs a Vulkan driver and a system from 2024 or later, see
[docs/packaging.md](docs/packaging.md). Keyboard and mouse use the default keys of the PC
version, listed in [docs/controls.md](docs/controls.md). An Xbox Series pad works too.

Everything is kept in `~/.config/strange-machine`: [where the files are](docs/files.md), how to update and
how to uninstall.

From a build of your own: `tools/setup.sh`, then `tools/play.sh`.

## Playing on Windows

1. Download `StrangeMachine-windows-x64.exe` from the
   [releases](https://github.com/Michu117/StrangeMachine-Condemned-Criminal-Origins-Recomp/releases). It is one file, without installer.
2. Open it. If Microsoft's Visual C++ libraries are missing, it offers their download.
   Windows may warn that the program is unknown, because it is not signed.
3. Choose your disc image once, as on Linux.

It needs 64-bit Windows 10 or 11 and a graphics card with Direct3D 12. Everything is kept in
`%LOCALAPPDATA%\strange-machine`: [where the files are](docs/files.md#windows). How it is built and tested: [docs/windows.md](docs/windows.md).

## Playing on Android

1. Copy your disc image to the phone, for example to Downloads.
2. Download `StrangeMachine-android-arm64.apk` from the
   [releases](https://github.com/Michu117/StrangeMachine-Condemned-Criminal-Origins-Recomp/releases) and open it. Android asks you to allow the installation.
3. Choose your disc image once. Connect the charger and keep the app open: a Galaxy A56 makes the game in 10 minutes.
   Then you can delete the disc image from the phone.

It needs Android 14 or newer, a 64-bit ARM processor and about 6 GB besides the disc image. Touch buttons, a pad or a keyboard work.
If the phone gets warm or slow, choose 30 FPS and turn off the two light options in Graphics. **Uninstalling
deletes everything, also the saves**: use "Back up progress" in Settings first. More: [files](docs/files.md#android), [Android](docs/android.md).

## If something goes wrong

Open an issue and attach `latest.log` from the folder `logs`, which is in `~/.config/strange-machine` on Linux,
in `%LOCALAPPDATA%\strange-machine` on Windows, and in `Android/data/io.github.michu117.strangemachine/files/condemned` on Android (read it from a computer), or `previous.log` if you have started the game again since. They are short: version, system, graphics card, warnings, errors and crashes.
They can contain the names of your folders. When the installation fails, attach `install.log` and
`build.log` instead. Start with `--log.level=info` for a full log.

## The disc you need

An image (`.iso`) of your own Xbox 360 disc. The files of the PC version do not work.

| | |
| --- | --- |
| Game | Condemned: Criminal Origins, Xbox 360 |
| Version | USA, Europe: one disc with English, French, German, Spanish and Italian |
| Title ID | `534507D2` |
| Size of the full image | 7,834,892,288 bytes (7.3 GiB) |
| SHA-1 of the full image | `f24341436243e69868e598ac6bfe4b82aa1ce530` |
| MD5 of the full image | `93d95c904114212cf4362163781a3c28` |
| SHA-256 of `default.xex` | `9d2dbd7a709b68f587e59564819315f3955585b91a533ddae241cc832da59fcf` |

- **What is checked:** only `default.xex`, the program on the disc. An image without the empty parts of the
  disc has another size and hash, and should work if it is still a disc image, but only the full image was
  tested.
- **Other versions**, such as a Japanese disc, a demo or a modified `default.xex`, are refused: the port
  is made for the exact addresses of this one.
- **Not accepted:** `.7z`, `.rar` or `.zip` files (extract the `.iso` first), and GOD or XEX folders.
- **Getting it:** make the image from a disc you own. This project does not provide it.

To compare yours: `sha1sum your-image.iso`.

## Documentation

- [Roadmap](docs/roadmap.md): phases and tasks
- [Platforms](docs/platforms.md): what works and what was tried on each system
- [Compatibility](docs/compatibility.md): state of every level
- [Performance](docs/performance.md): frame rates and how to measure them
- [Progress](docs/progress.md): current state, log and crashes
- [Building](docs/building.md)
- [Contributing](CONTRIBUTING.md): branches and pull requests
- [Where the files are](docs/files.md): for players
- [AppImage and releases](docs/packaging.md)
- [Launcher](docs/launcher.md)
- [Controls](docs/controls.md)
- [Windows](docs/windows.md) and [Android](docs/android.md)
- [Reverse engineering tools](docs/reverse-engineering.md)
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

<sub>[linktr.ee/Michu117](https://linktr.ee/Michu117)</sub>
