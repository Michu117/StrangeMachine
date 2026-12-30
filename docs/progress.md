# Progress

Plan and phases: [roadmap.md](roadmap.md).

## Status

| Step | State |
| --- | --- |
| Clone references | Done |
| Build ReXGlue on Linux | Done, v0.16.0 from source, with PipeWire, PulseAudio and ALSA |
| Analyze `default.xex` and generate C++ | Done, no analysis errors |
| Compare with Condemned 2 Recomp | First pass done, see [comparison](condemned2-comparison.md) |
| Setup script on a clean clone | Done |
| Compile the game | Done |
| Boot to menu | Done |
| First level playable | Done: chapter 1 finished by the project owner |
| Full campaign playable | Done: finished by the project owner |
| Launcher with disc install | Done, see [launcher.md](launcher.md) |
| Package for Linux | Done, see [packaging.md](packaging.md) |
| Package for Windows | Done, see [windows.md](windows.md). Not tried on a real graphics card under Windows |
| Test app for Android | Playable on the Galaxy A56, see [android.md](android.md) |
| Touch controls | Done, every action tried by the owner; the page with their size and places is not all tried |
| Package for Android | Done: the Galaxy A56 makes the game and plays it. Other phones are not tried |
| First official release | Done: v1.0.0, for the three systems |

## Target executable

- Disc: USA, Europe (En, Fr, De, Es, It). Title ID `534507D2`, version 0.0.0.2
- `default.xex` SHA-256: `9d2dbd7a709b68f587e59564819315f3955585b91a533ddae241cc832da59fcf`
- Load address `0x82000000`, entry point `0x821740A8`
- Archives use the magic `RATL`, version 3: byte-swapped form of the PC `LTAR`

## Log

### SDK: configure failed on missing packages

SDL3 stopped with `Couldn't find dependency package for XCURSOR`. Fixed by
installing the X11, Wayland, GTK and audio development packages.

### Lab

`tools/lab` runs the game on a virtual display with recorded, silent audio. See
[lab.md](lab.md). Self-test passed with a Vulkan window and a 440 Hz tone.

### Phase 0 closed (2026-12-25)

A fresh clone of commit `9c44366` was built with `tools/setup.sh <iso>` and no
other step:

- Exit code 0 in 8 min 44 s with 14 jobs: SDK clone and build, disc extraction,
  hash check, codegen, and compiling and linking the game (64 MB executable).
- A second run finds nothing to do and takes under a second.
- All shared libraries resolve. The game itself has not been started.

Tested on the development machine only, which already had the system packages.

### Phase 1 closed (2026-12-25)

Three boots in a row in the lab (`menu-001` to `menu-003`) reached the main menu
with working keyboard input and sound in the recording, and no crash. Intro
videos and the title screen also show. The lab stopped each run after 43 to
56 seconds, so longer sessions are untested.

Runtime settings used: `kernel.headless=true`, `hid.mnk_mode=true`,
`hid.keybind_dpad_down=Down`. The SDK chose the Intel Iris Xe GPU.

No SDK stub blocked the boot. Screenshots and recordings stay in `out/lab`,
outside Git, because they show game content.

### Menu soak test on both GPUs (2026-12-25)

Two 390 s runs at the same time, with a key press every minute. No crash, no
error in the log, and sound until the end.

| GPU | Memory after 1 min | Memory at the end |
| --- | --- | --- |
| Intel Iris Xe | 596 MB | 599 MB |
| NVIDIA RTX 3050 Laptop | 804 MB | 807 MB |

Select the GPU with `--gpu.vulkan.device=0` (Intel) or `1` (NVIDIA). This covers
the main menu only.

### First level, first look (2026-12-25)

Lab runs `newgame-001`, `level1-001` (250 s) and `load-001`, Intel GPU. No crash.

Seen working: loading screen, intro credits, the car cutscene with subtitles and
recorded sound, dynamic police lights, shadows, HUD, walking, camera, a line
triggered by waiting, and the pause menu with the objective. Memory stayed near 930 MB.

Saves: the game writes `checkpoint.sav` when the level starts. After a restart the
menu offers "Continue Game", and "Load Game" lists and loads it. This checkpoint
is at the start of the level, so a save made mid-level is still untested.

Not tested yet: getting past the police tape, combat, forensic tools, AI, the
flashlight, frame rate, and the level on the NVIDIA GPU. Image correctness has
not been compared with the original.

Log messages to look into if something misbehaves: `Unimplemented XGI message
app=000000FB, msg=000B0013` and the missing `s_autoexec.cfg`.

### PC controls and mouse look (2026-12-26)

First desktop session by hand: the controls were uncomfortable and the camera turned
too slowly with the mouse. The log of that session shows no crash.

The keyboard now uses the PC default layout and the mouse feeds the camera directly.
See [controls.md](controls.md).

Lab runs `pcmenu-001` and `pclevel-001` (196 s), Intel GPU, no crash:

- Menus: Enter, arrows and Backspace work, also on the title screen.
- Mouse motion of 100, 400 and -500 counts in one frame gave a rotation of 0.085,
  0.343 and -0.427 radians in that frame, so there is no turn rate limit. Pitch works.
- Walking and the pause menu on Escape work.
- Flashlight, kick, attack, tools and run gave no visible result at the start of the
  level, before the police tape. They still have to be checked further on.

### Escape and mouse in the menus (2026-12-26)

Reported in a desktop session: Escape accepted instead of going back, because the
menus take Start as accept. Fixed in `src/menu_input.cpp`; see [controls.md](controls.md).

Lab runs `esc1-001`, `esc2-001` (190 s) and `click-001`, no crash: Escape goes back in
the front end, pauses during play and resumes from the pause menu, also when held for
0.8 s. Wheel, left click and right click work in the front end. In these runs the first
wheel step after a pause was sometimes lost; not checked with a real mouse.

`click-001` also showed a right click changing the difficulty while going back, because
the button was still the left trigger. Fixed; `click-002` keeps every value.

### Chapter 1 finished, freezes, quitting and the pointer (2026-12-26)

The project owner finished chapter 1 on the desktop with no crash. Saves load after a
restart. The game returns to fixed checkpoints and not to the exact place, as designed.
They reported two problems and asked for a menu pointer:

- **Short freezes when shooting.** By default the SDK shows no frame while a pipeline it
  needs is still compiling (`gpu.vulkan.async_skip_incomplete_frames`). With an empty
  cache on the Intel GPU, the lab measured up to 4616 ms without a frame while loading,
  and 2716 and 867 ms later. With the option off, the two later gaps fell to 650 and
  150 ms. The game now turns it off. An effect may be missing for a moment the first time
  it appears. Not measured in a real shooting scene.
- **No way to quit.** Escape on the main menu now asks to quit to the desktop.
- **Pointer.** See [controls.md](controls.md).

Lab runs `ptr1` to `ptr11` and `ptrA` to `ptrF`, no crash. Checked: main menu, Options,
Audio, Video, Load Chapter and pause; the quit question with keyboard and mouse. Fixed
on the way: a click on Cancel also reached the menu below. Not checked: windows that are
not 16:9, a real mouse, and the forensic tools.

### Phase 2 closed, phase 3 started (2026-12-26)

Phase 2 is tagged `phase-2`. The last check, `ptrF-001` (175 s in the level), showed the
camera and walking working with no pointer on screen.

**Starting a level directly.** The game never reads a command line, so `+runworld` in
`kernel.command_line` does nothing. `runworld` is also a console variable, read in
`sub_828E2F20`, and `autoexec.cfg` can set it. The value is the full path in the archive
with no extension, such as `m02_03\working_layouts_m2\M02P01`; the bare name or a path with
`.World00p` gives a black screen. `tools/lab/level.sh` puts a changed copy of the file in
an SDK overlay, so the disc files stay as they are. A level appears in about 10 s.

All 10 levels load with picture and sound. See [compatibility.md](compatibility.md).

### Frame rate measurement started, then paused (2026-12-26)

**Correction:** those runs measured a storage warning and not the levels. The figures were
withdrawn, and every level has to be measured again. See [performance.md](performance.md).

The port can log every frame (`src/frame_log.cpp`), and 4 of 20 runs are done. The fifth
was stopped on purpose and dropped. Results and method: [performance.md](performance.md).

### Phase 3: performance, reloads and a broken save (2026-12-26)

- Measured all 10 levels on both graphics cards: see [performance.md](performance.md).
- Restarting, restoring, quitting and continuing, and switching levels were repeated to look
  for leaks and crashes.
- Switching levels showed that the save of M07P01 never loaded. Cause and fix are below, in
  "Saves called corrupt". Nine levels loaded before the fix; M07P01
  loads with it, and M05P01 and M08P01 were checked again.
- Added `tools/check_save.py`, which checks the structure of a save. The saves of the
  project owner are good.

### Phase 3 closed (2026-12-27)

The project owner finished the campaign: chapters 1 and 2 on the Intel GPU, the rest in one
session of about three hours on the NVIDIA GPU, with no crash. They reported two problems, both
fixed: crashes and bugs 3 and 4 below. Ask the owner before starting phase 4.

### Phase 4 (started 2026-12-27)

Order agreed with the project owner: launcher, then controls and picture settings in it, then the
AppImage, then more than 45 FPS and field of view.

- **Launcher and disc install:** done. Checked in the lab: the files copied from the real disc
  image are identical to `game/`; a file that is not a disc image is refused; the file dialog
  (zenity) opens and cancels; Cancel and exit during the copy leave no files; keyboard and mouse;
  the language is saved and the game starts in it; from the
  main menu back to the launcher, another language, and into the game again in one process. Not checked: the desktop's own file dialog
  (portal), a disc of another region, and a full disk.

- **Graphics card:** done. The dedicated card is the default and the launcher can change it. Checked
  in the lab with both cards: default, command line, saved choice, and a change from NVIDIA to Intel
  followed by the game, the launcher and the game again.
- **Look and languages of the launcher:** done. Checked in the lab: every page, both error blocks, a
  full install identical to the first one, a language change while open, the quit question, starting
  the game, and five screen sizes. The translations have not been read by native speakers.
- **Keys and resolution in the launcher:** done. Checked in the lab: changing keys with the keyboard and
  the mouse, exchange, cancel, default keys, saving, a changed key in a level, and 2560x1440 chosen in
  the launcher. Three levels at double resolution showed no picture faults next to the original.
- **Stutter at higher resolutions:** reported by the user. 2560x1440 is too much for the RTX 3050 in the
  heavy levels. Added 2560x720, which holds the limit of 45, and a hint in the launcher.
- **More than 45 FPS:** added to the launcher, 45 stays the default. No change of speed was found in a
  scripted scene, see [performance.md](performance.md#more-than-45-fps). Fights need a player.
- **Field of view and wide screens:** in the launcher, which now has its own graphics page. The game's
  `FovAspectRatioScale` was not used: it multiplies the angle, which would deform the picture.
- **Sliders of the launcher:** Enter asked for a typed number and the handle covered the value. Fixed.
- **Gamepad:** the launcher and the quit question work with a pad, and B in the main menu opens the
  question. Checked with a simulated Xbox Series pad, also walking and pausing in a level, and
  by the user with a real one.
- **Memory:** no leak found in 24 chapter loads. The growth is console memory touched for the first
  time, and system monitors count it more than once (`docs/performance.md`).
- **Name:** the project is called Strange Machine, chosen by its owner. `CREDITS.md` names everyone it
  builds on.
- **Package:** the AppImage brings a compiler and makes the game from the player's disc. The build alone
  took 2 min 45 s with 18 jobs in a clean Debian 13 without network, and that game started in the lab.
  The results of the whole installation are in `docs/packaging.md`.
- **Public:** the repository is public since 2026-12-27, after a check of the whole history for private
  data, game data and generated code.
- **Logo:** original, drawn by `tools/package/make_logo.py`.
- **Logs:** the package keeps two short logs, developer builds the full ones. A start of the game takes 15
  lines instead of 111.
- **Fixed before the release:** cancelling the work of the setup program froze the window until the
  recompiler ended, because it does not stop for SIGTERM, and the Cancel button ignored keyboard and pad,
  because the page never gave it the focus. The game copied the disc a second time after the setup.
  On a system without `cmp`, such as a small Fedora, every start made the game again.
- **Tools:** the analysis scripts are now in the repository, see
  [reverse-engineering.md](reverse-engineering.md).

### Phase 5 (started 2026-12-27)

- **Player name:** in Settings, for Linux and Windows. The game shows it in its menu.
- **Windows program:** built on Linux with Clang and the libraries of Microsoft, `docs/windows.md`.
- **Game without Microsoft's compiler:** those files may not be passed on, so the player's computer makes only
  `game.dll`, with LLVM-MinGW. Our program loads it through a table of plain functions.
- **One file:** the owner wanted a single `.exe`, as the AppImage. It unpacks itself in the player's folder.
- **Test machine:** the first three installations of Windows left the user without administrator rights: the computer
  and the user had the same name, and Windows took one for the other. `vm.py save` now keeps the
  installed state, so that no test needs another installation.

### Menus with lists (2026-12-28)
Clicking a saved game always loaded the first one of the list, on every platform: the list keeps its
own place, which setting the focus does not change, so two entries looked selected. The pointer now
moves the list with presses of up and down. Checked in the lab with the mouse on a copy of the saves.

### The last fight on the phone (2026-12-28)
From 11 to 43 FPS on the Galaxy A56: antialiasing became an option, the veils of light no longer copy the
screen each time, and the interface thread sleeps. Details in [android.md](android.md).

### Backup of the progress (2026-12-28)
`tools/lab/backup-test.sh` tests it on a copy of real saves: write, read, restore on a new and on a used
device, and refuse truncated, changed and hostile files. All pass. Fixed on the way: a restore that was
cut short lost the progress at the next attempt. The file pickers of the launcher are not tested yet.

### Making the game on the phone (2026-12-28)
Written before the first run; the phone made the game later the same day, see [android.md](android.md#the-app-for-players).

The app without game code, the generation on the phone and its package are written, see
[android.md](android.md#the-app-for-players). The package is built and not run on a phone yet: that is the next step, with
the phone connected and charging. The player also has a list of touch actions to try, with a saved game for each. The recompiler needs only the names of our hooks,
not our sources: with them it writes the same functions. The list of hooks in `src/game_module.h` had missed those of the
last days, which would have broken the next packages for Windows and Linux. `src/setup_stub.cpp` now uses that list too.

### v1.0.0, the first official release (2026-12-28)
- Three packages from the same sources: AppImage, `.exe` and APK. `release.sh` compares a hash of the sources of each.
- **Linux:** installed from the disc image in clean Debian 13, Fedora 42 and Ubuntu 24.04, up to the title screen. The four installations
  ran at the same time on a laptop in power saving mode, so they took 17 to 19 minutes.
- **Windows:** the `.exe` with Proton: unpacked, copied the disc, made the game in 9 minutes, new game with sound, and loaded a save.
- **Android:** see [android.md](android.md). The package with the final key cannot replace the test app on the owner's phone without
  uninstalling it, so the same contents were tried with the test key.
- **Open:** a real Windows computer with its own graphics card, AMD cards, other phones, the file picker on Android, and the voices of chapter 1.

### After v1.0.0 (2026-12-29)
- **Video in the lab:** tools to record a scene and to play it step by step, see [lab.md](lab.md#recording-video).
- **Documentation:** every page was compared with the code, the tools and the releases, and outdated statements were corrected.

## Crashes

### 1. Null read at `0x1A4` during boot (fixed)

- **Symptom:** SIGSEGV on the main thread about a second after start, black
  screen. Repeated on two boots.
- **Log:** `unhandled title read of 0x000001A4`, in `sub_82718EA0`, called
  through `sub_826FC238` and `sub_826FEE80`.
- **Cause:** `sub_826FEE80` tries one image decoder after another. When libjpeg
  rejects data in another format, its error handler leaves with `longjmp`. The
  manifest did not name `setjmp` and `longjmp`, so the call returned into the
  marker loop with the wrong registers.
- **Fix:** `setjmp_address = 0x82B0D9E0` and `longjmp_address = 0x82B0D790`,
  found by their register save and restore sequences.
- **Ruled out:** the denied creation of `D:\Save`. The crash was the same with
  that folder present.
- **Commit:** the one that adds this entry.

### 2. Saves called corrupt (fixed, bug of the original game)

- **Symptom:** "Your save game data is corrupt" when loading the checkpoint at the start of
  M07P01, always, even after saving it again. The other nine levels loaded.
- **Cause:** a save is built in a stream of 65524 byte chunks. After each object the game
  seeks back to write its header, then forward to its end. The seek (`sub_821D9AD8`) fails
  if the end is also the end of the last chunk, because that chunk only accepts positions
  below its size (`sub_82244630`). The game ignores the error, so the next object overwrites
  the current one. When loading, object 465 has no valid class name and the engine returns
  `LT_CANTRESTOREOBJECT`.
- **Not the recompilation:** the generated code of both functions follows the original
  instructions. It should then happen on the console too, but that was not checked.
- **Reach:** any save can hit it by chance. From the sizes seen (13 to 30 chunk ends per
  save, objects of about 450 bytes) a rough estimate is 3 to 7% of saves.
- **Fix:** `src/save_fix.cpp` makes that seek succeed. In the new save of M07P01 an object
  still ends at `0x3FFD0`, a chunk end, and the save loads.
- **Limit:** saves written broken before the fix cannot be repaired, since one object is lost.
  `tools/check_save.py FILE` finds them.

### 3. The player cannot shoot in the last choice (fixed, bug of the port)

- **Symptom:** in the final scene of M08P01 ("You've got 5 seconds") the left mouse button did
  nothing, so only one of the two endings was possible with the mouse.
- **Cause:** `src/menu_input.cpp` cleared the triggers while a mouse button was down outside
  play, to keep clicks in a menu out of the game. "Outside play" means that the camera is not
  updated, and in this scene the camera is fixed.
- **Fix:** the triggers pass, except for a click that began outside play and is still held when
  play starts. Menus only use keystrokes, which have their own filter.
- **Checked:** with the mouse, the scene now gives the revenge ending and its achievement. A right
  click in Options still does not change the difficulty.
- **Dead ends:** "a menu has the focus" and "the menu has items" are both true in that scene.
  Starting only the last part of the scene does not show the bug, since the camera moves there.

### 4. Volumetric light in blocks on NVIDIA (worked around)

- **Symptom:** in the kitchen of M07P01 the light from the window (`Outside_VolumetricSpot2`)
  is a cloud of flickering white blocks. Reported with a photo by the project owner. It shows on
  the RTX 3050 and not on the Iris Xe, in the same place.
- **Cause:** probably the precision of the shadow depth of that light: the settings that fix it
  change only how depth is stored and textures are read. Not traced further.
- **Tried on the RTX 3050:** `texture_fetch=exact` alone leaves some blocks. Exact depth with
  exact vertex math, exact texture and vertex math, and `direct_host_resolve=false` do not fix it.
  `render_target_path=fsi` fixes it.
- **Fix:** `texture_fetch=exact`, `depth_float24_round` and
  `depth_float24_convert_in_pixel_shader` together. The program sets them
  when it runs on an NVIDIA card. Speed in M03P01 with no limit: 306 FPS before, 264
  with this fix, 189 with `fsi`.
- **Limit:** AMD and the Xclipse
  GPU of the Android test device were not checked.

### Faults reported from the phone, 2026-12-28 (fixed)

These did not close the game. The owner played the first chapters and the last fight on the Galaxy A56.

- **White rim in the last fight.** When the camera turns, the rim of the picture went white. The flash is the game's own: it
  shows with the original settings too, in grey. The fight sets the screen effect to `DarkEffect_Sharpen` 5000 and
  `BleachBypass` 3. Its shader takes the brightest pixel around each one, multiplies and squares. Without "Smooth edges"
  there are more lone bright pixels, so the rim saturates. Mean brightness of the rim in the lab at its strongest: about 230
  without smooth edges, 120 to 165 with them.
  - **Fix:** `src/screen_effect.cpp` replaces the setter of material numbers (`sub_822747F8`) and passes 0.8 for a
    `BleachBypass` above 1 while edges are not smooth. The rim is then 113 to 171, and the still picture looks the same.
  - **Not the cause:** the veils option, bloom, the frame rate (30 to 120), the way render targets are copied or stored.
    Lowering the sharpening removes the white but also the dark middle, which is the look of the scene.
- **Running stopped at once.** The touch stick sent a short press of the pad. The game starts a run only at walking speed,
  and asks every frame whether the command (number 16) is still on. **Fix:** the movement update (`sub_82969A70`) is
  replaced and sets the command for as long as the stick is pulled out. Checked on the phone: stamina drains until the
  finger comes back.
- **Faint voice in chapter 1.** Probable cause: the phone accepted six channels and mixed them itself, and voices are on the
  center channel. **Fix:** `apu.force_stereo` on Android. The log now says 2 channels; the owner has to listen again.

### Android: crash while the game files were copied (open)
- **Symptom:** the app closed on the Galaxy A56 on 2026-12-28 at 10:46:47, while `adb` was still copying the files of the disc.
- **Log:** a thread of the game wrote to memory that is not mapped, inside the program library.
- **Cause:** not traced. Probably an incomplete file, since the app reads the folder as soon as `default.xex` is there.
  The app for players is not exposed to that: the launcher gives the folder its name only when the copy is complete.
- **Since then:** not seen again.

## Open issues

- The crash above. Nothing else is known to block; the tasks are in [roadmap.md](roadmap.md).

## Checked and closed

- **`D:\Save` fails with `0xC0000022`:** expected. `D:` stands for the disc, which
  is read-only on the console too. Strings and imports show that the game saves
  through the content API (`save:\`). Confirmed: a checkpoint was written and loaded.
- **Trimmed disc image (2026-12-30):** works. An image with only the game partition, up to its last file (5,758,017,536 bytes
  in place of 7,834,892,288), was installed with the AppImage of v1.0.0: the copied files are identical to those of the full image,
  the game was made and its launcher opened. The same image with one byte of `default.xex` changed was refused as another
  version, and a `.zip` as not a disc image. A real disc of another version was never tried.
- **Any scene of a level can be reached (2026-12-30):** a lab build starts events by name and brings the player to any position, see
  [reverse-engineering.md](reverse-engineering.md#reaching-an-event-of-a-level). Used to record the birds, the hideout and the
  fall from the window without playing up to them. Players' builds are not affected.
- **Missed key presses:** only instant synthetic presses were lost. Presses of
  60, 100 and 150 ms all registered.

## Documentation policy

Every change updates the docs in the same commit: status, log entries and crashes
here, and larger topics in their own file under `docs/`.
