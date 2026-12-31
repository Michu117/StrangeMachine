# Development lab

The game runs on the dedicated card by default. Pass `--gpu.vulkan.device=0` or `1` to
`tools/lab/game.sh` when a test needs a fixed card.

`tools/lab/lab.sh` runs a program without touching the desktop session: it uses a
headless gamescope display and a private PipeWire server with a null output.
`/dev/snd` and the user's runtime folder are hidden from the sandbox, so the
program cannot reach the real speakers. Sound is recorded to a file instead.

The lab isolates display and sound only. It is not a security sandbox: the
program can still read and write the user's files.

```
tools/lab/lab.sh -t 40 -s 10,20,35 -k actions.txt -- ./program --args
# -r 800x600 changes the size of the screen, 1280x720 by default. LAB_SIZE does it for game.sh and level.sh.
```

Each run writes `program.log`, `audio.wav`, `shot-*.png`, `lab.log` and
`exit-code` to `out/lab/<timestamp>`. An actions file holds one input per line,
the second at which to send it and then `xdotool` arguments: `12 key Return`.
The extra action
`press BUTTON SECONDS` holds a mouse button and
`hold KEY SECONDS` presses a key for that long, which the game needs: it can miss
instant presses. `turn DX DY SECONDS` moves the mouse evenly.
`pad BUTTON SECONDS` presses a button of a simulated Xbox Series pad (`tools/lab/pad.py`, needs
python-evdev and access to `/dev/uinput`). The pad belongs to the whole computer and not only to the
lab: run one such test at a time, and none while playing.

## Running the game

```
tools/lab/game.sh NAME SECONDS SHOT_TIMES [ACTIONS_FILE] [-- GAME_SETTINGS...]
```

It keeps saves and shader caches in `out/lab/profile` (`LAB_PROFILE` changes the
folder; use one per run when runs overlap), logs memory every 5 seconds, and
joins the screenshots in `sheet.png`. The keyboard acts as a gamepad.

Needs: bubblewrap, gamescope, PipeWire, WirePlumber, xdotool.

## Starting in a level

`tools/lab/level.sh NAME LEVEL SECONDS SHOT_TIMES` skips the menus and opens a level, for
example `tools/lab/level.sh test-1 M05P01 48 12,24,36`. The script lists the levels.

## Memory

`tools/lab/memory.py PID` (or `wait` for the next game) prints the memory of a running game by kind
every few seconds, and `tools/lab/tour.sh NAME PROFILE ROUNDS CHAPTER...` loads chapters through the
menus while it records. Both explain themselves at the top of the file.

## Saved games and backup

`tools/lab/save-tour.sh NAME...` opens saved games on copies and takes pictures. Start a few at the same time to save time.
`tools/lab/backup-test.sh` tests the backup of the progress, also on copies.

## Cost of a frame

`tools/lab/fight-turn.sh NAME` turns the camera in the last fight and takes pictures, and `tools/lab/rim.py` prints how bright
the rim of each one is. They measured the [white rim](progress.md#crashes).

`tools/lab/framecost/run.sh` puts a small Vulkan layer under the game that times every step of the graphics card, and
`tools/lab/framecost/report.py` sums it up. It found the cost of the [veils of light](performance.md#veils-of-light).

## Recording video

`tools/lab/record.sh NAME SAVE START LENGTH [ACTIONS]` records picture and sound at 1920x1080 and 60 FPS from a copy of a saved game,
or from `new` for New Game. The recordings show the game: they stay in `out/` and are never committed.

To find the way through a scene, play it step by step: start the recording with `LAB_LIVE=SECOND`, which stops the game at that second,
and send every step with `tools/lab/live.sh`, which prints a picture after it. `tools/lab/steps.sh NAME SECONDS STEP ...` sends
several, keeps them in `steps.txt` and joins the pictures. `tools/lab/thaw.py` cuts the stops out, but the result
is only good for looking: in the first fight recorded this way 35 % of the pictures at 30 FPS were repeated, and the sound was broken
at every step. For a video, turn the steps into one list with `tools/lab/realtime.py` and record it again without stops: 1 %.
`tools/lab/smooth.py` measures it.

A scene that is far from every saved game is reached with a [lab build and level commands](reverse-engineering.md#reaching-an-event-of-a-level):
pass the program in `GAME_BIN` and the commands in `CONDEMNED_COMMANDS`.

### Desktop programs and a clean home

`tools/lab/clean-home.sh HOME_FOLDER CMD` runs a program as if in the home folder of somebody called "jugador", in Spanish and dark:
our name, paths and files are not on the screen. It goes after the `--` of `lab.sh`. This recorded the installation of the published
AppImage, with the file manager and the disc picker:

    tools/lab/lab.sh -r 1620x1800 -t 300 -s 9,15 -k ACTIONS -o out/lab/install -- \
      tools/lab/clean-home.sh out/lab/home bash -c 'cp Descargas/*.AppImage /tmp/a; chmod +x /tmp/a; exec /tmp/a --kernel.user_language=5'

- A tall `-r` gives a picture that fits a vertical video.
- Click with `press 1 0.15`. A plain `click 1` is too short for the launcher.
- Dialogs are windows of their own: `search --onlyvisible --name TITLE mousemove --window %1 X Y` counts from their corner.
- When the time runs out the lab closes the screen first, and the program then writes a crash report in the gamescope layer. It is not
  a fault of the program.

### Scenes of the last level

These commands start the scenes of M08P01 from a saved game of that level, with the lab build. The seconds in
`CONDEMNED_COMMANDS` count from the first camera frame. In our runs that was near second 29 of `record.sh`.

| Command | Scene |
| --- | --- |
| `msg M08_CarRideKillSKX.CO on` | The car, the trunk and the final choice, about 145 seconds |
| `msg MCS_BarScene.CO on` | The bar and the mirror, about 200 seconds of program from the start to the end |
| `msg M08_final_death_CO on` | The defeat of the last enemy; needs a save inside the last fight |
| `msg M08_BurningBarn.CO on` | The burning barn, in black and white, about 35 seconds |
| `msg M08_SKXSuicide.CO on` | A pistol in the hand and a fade to black; then the bar scene starts |
| `msg player (candamage 0)` | Ethan loses no health, to record a fight |

The `damage` message to `<CAI>AI_Dark_02` has no visible effect. No scripted fight reached the moment
in which Ethan pulls the metal out of the enemy.

## Disc images

`tools/lab/trim_image.py IMAGE OUTPUT` writes a trimmed copy of a disc image. With `--other-version` it changes one byte of
`default.xex`, to see how the launcher refuses another version. The copies are game data: keep them in `out/`.

## Clicks in tests

`xdotool click 1` presses and releases at once, and the menus can miss it. Write `42 mousedown 1` and `42.1 mouseup 1`. In the game the
pointer moves with `mousemove_relative`, and with Proton only after a first click, because the lab has no window manager.
