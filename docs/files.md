# Where the files are

The AppImage keeps everything in one folder of the player, `~/.config/strange-machine`, or
`$XDG_CONFIG_HOME/strange-machine` when that variable is set. The folder is hidden: most file managers show
it with Ctrl+H.

On Windows it is `%LOCALAPPDATA%\strange-machine`, see [Windows](#windows). Both have the same content:

| Inside | What | Size |
| --- | --- | --- |
| `game/` | the files copied from the disc image | 3.4 GB |
| `program/` | the game made for this computer | about 60 MB |
| `user/` | saved games, and the cache of the graphics driver | small, grows with play |
| `condemned.toml` | the settings of the launcher | tiny |
| `package/` | Windows only: what the `.exe` unpacks at its first start; those of older versions are removed | 0.3 GB |
| `logs/` | the last two sessions, see [packaging.md](packaging.md#logs) | tiny |

## How it works

1. **First start:** the player chooses the disc image. Its `default.xex` is checked and the files are copied
   to `game/`.
2. **Making the game:** the recompiler turns `default.xex` into C++, and the compiler inside the AppImage
   builds it. The result goes to `program/`, and the temporary files in `program/build` are deleted.
3. **Every other start:** the launcher opens at once with what is there.

## Questions

- **Can I delete the disc image?** The port does not need it again. Keep a copy anyway.
- **Do I still need the AppImage?** Yes, it holds the libraries. It can be moved and renamed.
- **How do I keep a copy of my saves?** "Back up progress" in Settings writes them to one file, in versions after v0.5.0.
- **How do I update?** Download the new AppImage and open it. It makes the game again when its own code
  changed, without the disc image, and keeps saves and settings.
- **How do I uninstall?** Delete the AppImage and the folder. Copy `user/` first to keep the saves.
- **Can I choose another place?** Not in the launcher. Start the AppImage with `XDG_CONFIG_HOME` set to
  another folder; it must be set on every start, and other programs started from it would see it too.

## Windows

- **Where:** `C:\Users\NAME\AppData\Local\strange-machine`. `AppData` is hidden: write
  `%LOCALAPPDATA%\strange-machine` in the address bar of the file explorer and press Enter.
- **The download** is one file, `StrangeMachine-windows-x64.exe`. It can be anywhere, and be moved and renamed. It
  installs nothing: no entry in the list of programs, nothing in the registry, no administrator rights.
- **First start:** it unpacks itself to `package\` (0.3 GB: launcher, libraries and compiler). Then everything goes
  as in [How it works](#how-it-works): the disc is copied to `game\`, and the game is made from it in `program\`.
- **The game** is `program\game.dll`, made on this computer. It is not in the download.
- **Saves** are in `user\`. To take them to another computer, or between Linux and Windows, copy that folder while the
  game is closed.
- **Update:** open the new `.exe`. It unpacks itself, removes the old `package\`, and makes the game again when needed,
  without the disc image. Saves and settings stay.
- **Uninstall:** delete the `.exe` and the folder. Copy `user\` first to keep the saves. The Visual C++ libraries of
  Microsoft are a program of their own in Windows, which other programs may use.
- **Another place:** set the variable `STRANGE_MACHINE_DATA` to the whole path of a folder, on every start.

## Android

No release has the app yet, see [android.md](android.md). It keeps the same things in two folders, and **uninstalling the
app deletes both**, with the saves:

| Folder | What |
| --- | --- |
| shared storage, `Android/data/io.github.michu117.strangemachine/files/condemned` | `game/`, `user/`, `logs/` and `condemned.toml` |
| private folder of the app | `program/`, the game made on the phone |

Use "Back up progress" in Settings before uninstalling, and choose a place outside the app, such as Downloads.

A developer build started with `tools/play.sh` uses `user/` and `game/` in the repository instead.
