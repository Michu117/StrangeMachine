# Reverse engineering tools

Own scripts to read the game. Everything that they extract or index is game data, goes to `out/`
(ignored by git) and must never be committed.

## Index of the executable

```
python3 refs/NocturneRecomp/scripts/re/dump_xex_image.py game/default.xex out/re/image.bin
python3 tools/re/index.py
```

The first line unpacks the executable, with a script of NocturneRecomp that needs pycryptodome. The
second reads it and `generated/default` and keeps the index in `out/re/index.pkl`. Delete that file
after a new codegen.

| Tool | Use |
| --- | --- |
| `tools/re/strings.py PATTERN` | Strings that match, and the functions that use them |
| `tools/re/function.py sub_ADDRESS` | A function with its constants resolved, and its callers |
| `tools/re/index.py` | Import it for other searches: `FUNCTIONS`, `STRINGS`, `REFS`, `CALLERS` |

`REFS` only knows addresses built from constants, and `CALLERS` only direct calls. A function without
callers may be called through a table.

## Game files

| Tool | Use |
| --- | --- |
| `tools/re/archive.py ARCHIVE PATTERN [FOLDER]` | List or extract files of an `.Arch00`, PC or Xbox 360 |
| `tools/re/database.py FILE [CATEGORY]` | Print a `.Gamdb00p`, such as the weapons and keys |
| `tools/check_save.py FILE...` | Check a `checkpoint.sav`, only reads |

## Reaching an event of a level

Build with `-DCONDEMNED_LAB_COMMANDS=ON` and pass commands for the level in `CONDEMNED_COMMANDS`, one
per line with its second. This one goes straight to the last choice of the game:

```
CONDEMNED_COMMANDS='6|cmd msg M08_SKX_SKXSuicide_SPWN Spawn
8|cmd msg M08_CarRideKillSKX_CleanUp.CO on' tools/lab/level.sh choice M08P01 26 9,17,20
```

The names of the objects are in the saves of the level. The option is off by default and must stay
off in anything given to players.

## Comparing the speed of two runs

`tools/lab/drift.py REFERENCE RUN` finds the sound of one lab run in another. See
[performance.md](performance.md#more-than-45-fps).

## Known functions

| Address | What it does |
| --- | --- |
| `sub_821D9AD8` | Seek in the stream of a save, see [crash 2](progress.md#crashes) |
| `sub_822747F8` | Sets a number of a material |
| `sub_822AB678` | Draws a group of translucent things from the farthest to the nearest |
| `sub_82286258` | Copies the screen to the texture that the next effect reads |
| `sub_826BB5E0`, `sub_826BB640` | State and keystrokes of the pad (XInput) |
| `sub_828E2F20` | Start of the client, reads `runworld` |
| `sub_822DCB68` | Creates a console variable: object, engine, name, flags, default |
| `sub_828F8DE0` | Angles of a camera from its vertical angle. All cameras use it |
| `sub_8295A730` | Update of the camera of the player, only during play |
| `sub_8292D758` | Reads an analog command, such as the look axes |
| `sub_82969A70` | Movement of the player |
| `sub_82997E30` | Update of the camera of a level in every mode, also in scenes |
| `sub_829789E8` | Sets up the interface and the camera behind the main menu |
| `sub_826CA558` | Direct3D present |
| `sub_82B5A670` | `XamUserGetName`, the name of the player |
| `sub_82C86208` | Sends a message to an element of a menu (XUI) |

`src/game_module.h` lists every function that the port replaces or calls, and [controls.md](controls.md) explains those of the
menus and the camera.

Any console variable can be set in `autoexec.cfg`, and the last value of a name wins.
