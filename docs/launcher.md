# Launcher

The program opens a window before the game. It is drawn with ImGui in the game window, so it needs
no other toolkit and is the same program on every platform.

- **First start:** asks for the disc image (ISO), checks it and copies the game files to
  `{app.root}/game` (3.4 GB). The image is not needed after that.
- **Later starts:** Play, Graphics, Touch controls (Android), Controls, Settings and Quit.
- **Controls:** the key of each action, see [controls.md](controls.md#changing-keys).
- **Graphics:** graphics card, resolution, frame rate, field of view, screen shape, smooth edges, layered
  light effects and fullscreen.
- **Settings:** player name, game language, mouse sensitivity, backup of the progress, and whether this window shows.
- All choices are saved to `{app.root}/condemned.toml` when the page or the window closes. Only options that the game does not
  offer in its own menus belong here.

Keyboard, mouse, gamepad and, on Android, touch work.

Escape in the main menu of the game asks whether to quit, and its Launcher button unloads
the game and comes back to this window. It works with the last option off too. The program does not
restart its process for this, because the SDK cannot do that under gamescope.

## Look

A red condemnation notice nailed to a tiled wall in the dark. A flashlight follows the mouse, or
rests beside the selected item when the keyboard is used. `src/launcher_art.cpp` draws all of it
with code: no picture, and nothing from the game. The quit question in the game uses the same notice.
The font is Barlow Condensed. The layout scales with the window and was checked from 640x480 to
2560x1080.

## Languages

The texts are in `src/text.cpp`, one row for each text, in the five languages of the disc: English,
French, German, Spanish and Italian. They follow the game language, which is English until the
player changes it, and a change shows at once. A new text needs an entry in `Text` and a row at the
same place; the build fails when the counts differ. Details of an error that come from the system
stay in the language of the system.

## Player name

The main menu of the game shows the name of the profile, which the SDK fixes to "User". The game asks
for it in one place, `XamUserGetName`, and `src/player_name.cpp` gives it `launcher.player_name` there.

- Up to 15 characters, the limit of the console, also for the 16 bytes that the game keeps. An empty
  name is "User".
- Letters with accents work: the game takes Latin-1, the setting is UTF-8. The field refuses others.
- Saves belong to the user ID of the SDK, so another name keeps them.
- The name is not written to the log.
- A gamepad can choose the field, but a name needs a keyboard.

## Backup of the progress

"Back up progress" and "Restore progress" in Settings write and read one file (`src/progress_backup.cpp`), to keep it or to take
it to another device, also between Linux, Windows and Android.

- The file is a plain ZIP with the saved games, the achievements and the settings that mean the same on every device.
  Graphics settings, the disc and the game are not in it.
- Restoring asks first, because it **replaces** the progress of the device. The file is checked completely before
  anything changes, and the old progress goes only when all the new files are there.
- Tested with `tools/lab/backup-test.sh` on Linux. The file pickers are not tested yet on any platform.

## Install

`src/game_install.cpp` opens the image with the SDK's container reader. It requires the size and
the XXH3 hash of the supported `default.xex` and enough free disk space. Files go to `game.partial`,
which gets its final name only when complete, and is removed on error, on Cancel and on exit. An
existing `game` folder that is not empty is never changed.

## Graphics card

The game runs on the dedicated card unless the player chooses another. `src/graphics_card.cpp` lists
the cards through Vulkan, without software renderers. The choice is saved by name, since the number
of a card can change, and a card that is gone falls back to the dedicated one.

- `--gpu.vulkan.device=N` on the command line wins over the choice.
- NVIDIA cards get the exact shader math that the volumetric lights need, see bug 4 in
  [progress.md](progress.md).
- The driver takes its card when it starts. After a change, Play starts the systems again in the
  same process (`RequestReload`), and the window closes and opens once.

## Resolution

The game always draws 1280x720, also when the console reports 1920x1080. The driver can draw it at
whole multiples of the width and the height, so the choices are 1280x720, 2560x720, 2560x1440 and
3840x2160 (`launcher.resolution` 1 to 4), and the picture is then scaled to the window. Doubling only
the width removes most of the jagged edges and costs much less than doubling both. The default is the original, because slower cards do not hold 45 FPS with more. Figures
are in [performance.md](performance.md#higher-resolutions). A change needs a new start of the driver,
like the graphics card. `--gpu.resolution_scale_x` and `_y` on the command line win.

## Smooth edges and layered light effects

`launcher.antialiasing` is the antialiasing of the game, and `launcher.layered_effects` lets veils of
light bend each other. Both cost much on slow cards. They are on by default on every system, as in the original
(decision of the owner), and the player can turn them off for speed. "(original)" stands beside each graphics choice that is as in the original.
See [performance.md](performance.md#veils-of-light) and [android.md](android.md#slow-final-fight-2026-12-28).

## Frame rate

The disc limits the game to 45 FPS with `MaxFPS` in `autoexec.cfg`. The choices are 30, 45, 60, 90 and
120 (`launcher.frame_rate`), and the default is the original.

- For another choice, `src/game_config.cpp` writes a copy of the file with the new limit to
  `{app.user_root}/overlay`, which is laid over the game's files. The installed game does not change.
- The limiter waits about half a millisecond too long for each frame, so the value written is a
  little higher: 61.9 gives 60.
- With vsync the game also waits for the vertical blank of the console, 60 times per second. Above 60
  the program raises `gpu.vblank_rate` to the choice.

Whether the speed of the game holds is in [performance.md](performance.md#more-than-45-fps).

## Field of view

`launcher.field_of_view` goes from 80 to 120 degrees from side to side in 16:9. The original is 96,
which the game stores as `FovY` 64.3664 from top to bottom. Other values go to the same copy of
`autoexec.cfg` as the frame rate. Checked at 120 with a rifle in hand: arms and weapon are complete.

## Screen shape

`launcher.screen_shape` is 16:9, 21:9 or 32:9. The game always draws 1280x720, so for a wider screen
`src/wide_screen.cpp` widens the angle of every camera of a level, which squeezes the picture, and
`gpu.xenos.present_aspect` shows it in its real shape. More is seen to the sides and nothing is lost
above or below.

- Menus and the pause screen are shown in 16:9, because they are made for it.
- The health bar and the subtitles are stretched during play.
- Checked in a 2560x1080 window during play, in two scenes and in the pause menu. 32:9 and a real wide
  screen are not checked.

## Gamepad

A pad moves through the launcher like the keyboard (`src/pad_navigation.cpp`): directional pad or left
stick, A to choose, B to go back. A slider needs A first, and then left and right. The page of keys only
changes the keyboard and the mouse.

In the game, B in the main menu asks to quit, as Escape does, because a player with only a pad had no
way out. While the pad answers, its buttons are hidden from the game until they are released.

## Command line

| Argument | Effect |
| --- | --- |
| `condemned /path/to/disc.iso` | Installs that image without the file dialog |
| `--launcher.show=false` | Starts the game directly. The launcher still opens when no game is installed |
| `--title.game_root=PATH` | Uses game files from another folder |

A value on the command line wins over the saved file, and a choice made in the launcher wins over
both until the program ends.

In a package, `{app.root}` is the folder of the player, see [files.md](files.md). In a build of your own it is the folder of the
program, or `~/.config/condemned` when the program cannot write there. `tools/play.sh` uses `user/` and the developer's `game/`.

## Notes

- After `RequestReload` the SDK keeps every setting, and then fails to start when `app.root` came
  from the command line. `ResetForSecondRun` in `src/main.cpp` puts the settings back first. The
  settings of the app must be reset before `Init` sets their defaults, and the others after.

- `dynamic_cast` of an SDK setting to `rex::Setting<T>` fails across its libraries. Use the text
  calls (`GetText`, `SetText`).
- The file dialog runs from a posted task, not from `Draw`, because it waits for the player.
- zenity answers Cancel with one empty path.
