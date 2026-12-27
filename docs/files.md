# Where the files are

The AppImage keeps everything in one folder of the player, `~/.config/strange-machine`, or
`$XDG_CONFIG_HOME/strange-machine` when that variable is set. The folder is hidden: most file managers show
it with Ctrl+H.

On Windows the folder is `%LOCALAPPDATA%\strange-machine`, with the same content. Write that in the address bar
of the file explorer to open it. Where this page says AppImage, read the folder extracted from the zip file. The
variable to choose another place is `STRANGE_MACHINE_DATA`, with the whole path.

| Inside | What | Size |
| --- | --- | --- |
| `game/` | the files copied from the disc image | 3.4 GB |
| `program/` | the game made for this computer | about 60 MB |
| `user/` | saved games, and the cache of the graphics driver | small, grows with play |
| `condemned.toml` | the settings of the launcher | tiny |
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
- **How do I update?** Download the new AppImage and open it. It makes the game again when its own code
  changed, without the disc image, and keeps saves and settings.
- **How do I uninstall?** Delete the AppImage and the folder. Copy `user/` first to keep the saves.
- **Can I choose another place?** Not in the launcher. Start the AppImage with `XDG_CONFIG_HOME` set to
  another folder; it must be set on every start, and other programs started from it would see it too.

A developer build started with `tools/play.sh` uses `user/` and `game/` in the repository instead.
