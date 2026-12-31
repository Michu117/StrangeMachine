# Android

Test device: Samsung Galaxy A56, the daily phone of the owner.

**State, 2026-12-28:**

- **Test app**, with the game inside: playable, with touch controls. Only for our phone.
- **App for players**, which makes the game on the phone: [works on the Galaxy A56](#the-app-for-players), released in v1.0.0.
- What is left is in [roadmap.md](roadmap.md).

## Rules for the phone

- We only install, start and remove our own app, and read information. We change no setting of the phone.
- Everything of the app stays in the folders that Android removes with it. Nothing goes to the shared storage, except a
  file that the player exports.
- The app exports the saves and settings to one file, and imports them again.

## The phone against the needs of the SDK

Read with `adb shell cmd gpu vkjson` and `tools/android/vulkan.py`.

| | Galaxy A56 | Needed |
| --- | --- | --- |
| System | Android 17 (API 37), arm64-v8a, pages of 4 KiB | Android 14 (API 34), arm64-v8a |
| Processor | Exynos 1580: 1 core at 2.91 GHz, 3 at 2.6 GHz, 4 at 1.95 GHz | |
| Memory | 11.7 GB | |
| Graphics | Xclipse 540, Vulkan 1.3.304 | Vulkan |
| `independentBlend`, `fragmentStoresAndAtomics`, `vertexPipelineStoresAndAtomics` | yes | required |
| `geometryShader`, `fillModeNonSolid` | yes | optional |
| `textureCompressionBC` | **no** | the SDK decompresses these textures itself, which takes more memory |
| `VK_EXT_fragment_shader_interlock` | **no** | optional |

## Android versions

The app supports **Android 14 (API 34) and newer** (decision of the owner, 2026-12-28). The SDK does not support older
ones. The build targets `android-34`, so a newer function cannot slip in unnoticed. Only Android 17 is tested on a phone:
versions 14 to 16 need testers. An ARM64 emulator image does not run usefully on our x86 computer.

## Results on the Galaxy A56

| Tested with the test app, 2026-12-28 | Result |
| --- | --- |
| The generated game compiles for ARM64 | yes, without a change in the code; app of 84 MB |
| The launcher | full screen in 2340x1080; Vulkan and sound (AAudio) start |
| Menus, levels, saves | work; the owner plays on it |
| The last fight, the heaviest scene known | [43 FPS](#slow-final-fight-2026-12-28), with two effects off |
| Actions, saves, an Xbox pad over Bluetooth, 50 minutes in one session | played by the owner, no crash |
| Every other level | not tested |

## Saved games for tests

`tools/android/add-saves.sh` adds the saved games of the computer to the list on the phone and replaces none.
`tools/lab/save-tour.sh NAME...` opens a save in the silent lab and takes pictures. What they are good for (the time is
the one in the list of the game):

| Save | Starts with |
| --- | --- |
| 12/27/2026 2:44:09, station platforms | "Climb Onto Train": use |
| 12/27/2026 3:08:55, tunnels | rifle in hand, nobody near |
| 12/27/2026 3:40:20, department store | pipe |
| 12/27/2026 4:24:39, library | pistol in hand, somebody attacks at once |
| 12/27/2026 4:47:30, school | sledgehammer and taser |
| 12/27/2026 5:33:31, last chapters | long firearm and taser |
| 12/27/2026 5:38:04, last chapters | the last fight |

## The app for players

**State, 2026-12-28: it works. The Galaxy A56 made the game from the files of the disc, and plays it.** The package
`out/android/StrangeMachine-android-arm64.apk` has 47 MB, 159 MB unpacked, of which the compiler is 80 MB, and no code of the game.

| Making the game on the A56, on USB power | |
|---|---|
| Time | 10 minutes: 33 s for the recompiler, the rest for 204 files |
| Compilers at the same time | 7, together up to 1.3 GB; at least 4.4 GB of memory stayed free |
| Battery temperature | 34.3 to 36.2 C; Android reported moderate heat (status 2) from minute 5 |
| Result | `libgame.so`, 47 MB, in the private folder |
| Speed of the last fight | 42.4 FPS, the same as the test app (42.5) |
| Installing a newer app | kept the game, nothing was made again |

Leaving the app (measured on 2026-12-28):

- **While it makes the game** the work goes on, but Android gives it little power: in 45 seconds away the seven compilers finished
  no file, and on the screen they finish about 24 per minute. The text of the launcher asks to keep the app open.
- **While playing**, the game first went on in the background with full load, so enemies attacked and the phone stayed warm. Now `src/away.cpp`
  holds the main thread of the game and the sound until the return: 50 clock ticks in 4 seconds, not 534. The level goes on where it was.
- **From the disc image to play:** the whole first installation ran on the A56, from copying to loading a saved game. The second making took
  about 11 minutes, with the app away for two of them, and reached 37.7 C.
- **Copying the disc** takes about 15 seconds from the storage of the app. All 27 files were the same as our own extraction.

`tools/android/watch-making.sh` prints these numbers while the phone works. The first try failed at once with status 127: our code asked to reset
every signal for the new process, and `SIGKILL` and `SIGSTOP` cannot be changed. A phone with less memory runs fewer compilers and takes longer.

1. The launcher copies the disc image that the player picks, as on the other systems.
2. The phone makes `libgame.so` from `default.xex` (`src/game_build_android.cpp`), and the program loads it
   (`src/game_module_host.cpp`, shared with Windows).
3. The systems start again in the same process, now with the game.

How it is put together:

- Android runs programs only from the folder where it installs the libraries of an app. Clang with LLD
  (`libllvm.so`), the recompiler (`librexglue.so`, 4.4 MB) and a tar archive with headers (`libkit.so`, 55 MB) are
  therefore "libraries" of the app.
- The finished game goes to the private folder of the app. The shared storage cannot hold a library that runs.
  Android deletes both folders with the app.
- The version in the archive covers only what the game depends on: compiler, SDK, headers and the list of our hooks.
  An update of anything else does not make the game again.
- On the computer a large file needs up to 270 MB of memory in the compiler, and `condemned_init.cpp` 740 MB. The
  phone starts one compiler for each 500 MB of free memory, and leaves one processor free.

`tools/android/kit-test.sh all` made the whole library on the computer on 2026-12-28: 47 MB, every function it needs is
in the SDK or Android. It took 41 minutes of processor time in a power saving mode of the laptop, so it says little about the time on a phone.

Open questions:

1. Does the file picker give the disc image as well as a path does? The copy itself is tried, see above.
2. How long do slower phones take?

**The key.** Releases are signed with a key that only the owner has, outside this repository. Android updates an app only with the
same key: losing it means that every player has to uninstall. The apps before v1.0.0 had the debug key of the development computer, so
the owner's phone needs one uninstall too. To make a release:
`KEYSTORE=FOLDER/strange-machine.p12 KEYSTORE_PASSWORD=FOLDER/password.txt tools/android/package.sh`.

The compiler took about 25 minutes to build, part of it in a power saving mode. `llvm-tblgen`, a helper that
runs on the computer, crashed once with `free(): invalid pointer`. The cause is unknown; running the script again went on from
there and finished.

To build and install a test package: `tools/android/build-compiler.sh` (once), `tools/android/kit-test.sh all` (makes the library on the
computer with the files and options of the phone), `DEBUG=1 tools/android/package.sh`, and
`tools/android/phone.sh install out/android/StrangeMachine-android-arm64.apk`. This replaces the test app and keeps its
data. The first time, the game cannot be played until the phone has made it.

## Tools

The SDK needs an NDK with Clang 20 or newer (NDK 29), the platform `android-34`, build tools, `zip`, and a JDK 17 or
21. The JDK 25 of a new Android Studio does not work: `d8` answers "Unsupported class file major version 69".

| Tool | Use |
| --- | --- |
| `tools/android/env.sh` | the variables for the other tools |
| `tools/android/build-sdk.sh` | builds the SDK for Android, once |
| `tools/android/build-test.sh` | builds the test app, with the compiled game inside: never release it |
| `tools/android/phone.sh` | installs, starts and removes the test app, copies the files of the disc, takes pictures and logs |
| `tools/android/register_table.py` | rewrites one generated file that Clang for ARM64 compiles in many minutes; the build runs it |
| `tools/android/vulkan.py` | compares the graphics driver of a phone with the needs of the SDK |
| `tools/android/build-compiler.sh` | builds Clang and LLD for the phone, once. Leaves 9.5 GB in `out/android/llvm`; its `build` folder [can be deleted](building.md#disk-space) |
| `tools/android/kit.sh` | collects the headers and options that make the game on the phone |
| `tools/android/kit-test.sh` | makes the game library on the computer as the phone does |
| `tools/android/package.sh` | builds the app for players |
| `tools/android/watch-making.sh` | follows the phone while it makes the game |
| `tools/android/actions.sh` | presses touch buttons in a running level and takes pictures |
| `tools/android/add-saves.sh`, `profile.sh` | saved games for tests, see above and below |
| `tools/android/fight.sh`, `play_fps.py`, `turn.sh` | measure the [last fight](#slow-final-fight-2026-12-28) |

## Touch controls
Buttons are named after the actions of the game, with icons drawn by our own code. `src/touch_controls.cpp`
has the table of buttons; the launcher has a page to change their size, opacity, camera speed and places.
- Running is a switch in the game that lasts until the player stands still. The stick runs when it is
  pulled far out; coming back ends the run with a stop of 120 ms.
- The pause menu opens from a keystroke, not from the state of the pad.
- In menus there are buttons for directions, accept and back. A finger marks the entry it touches and
  accepts when it is lifted.
- A pad or a keyboard hides the touch controls, and a finger brings them back.

Checked by touch on the phone with `tools/android/actions.sh` (a picture during each press):

| Works | Not seen by the script |
| --- | --- |
| walk, run, block, attack, kick, taser, flashlight, the directions of the finishing moves, pause | use, weapon swap, ammunition and forensic tools: they need an object, a firearm or evidence in front; a real finishing move; the final choice |

The owner has tried every action by hand since then. Size, opacity, camera speed and places are not all tried.

## Slow final fight (2026-12-28)
The player saw the last fight run very slowly. Measured on the same saved game with `fight.sh`:

| Smooth edges | Layered light effects | FPS | GPU cycles per frame | GPU clock |
| --- | --- | --- | --- | --- |
| on | on | 10.8 | not counted | 1100 MHz |
| off | on | 21.3 | 58.0 million | 1235 MHz |
| off | off | **42.8** | 30.4 million | 1300 MHz |

The game limits itself to 45 FPS. Both options are on by default, as in the original, and the Graphics page
of the phone tells that the game is faster without them.
- **Heat.** A hot phone lowers its clocks: at the player's report the skin was at 45 C and the GPU at
  450 MHz. Compare runs only at similar clocks, because the cycles per frame change with the clock too.
- **Our own heat.** The interface thread used a whole core. SDL wakes the Android event loop each time
  it leaves its poll sentinel, so its wait never sleeps. `LetThreadSleep()` turns the sentinel off at
  the start: 100 % of a core became 3 %.
- **Smooth edges** is the antialiasing of the game (`AntiAliasFSOverSample`).
- **Layered light effects:** see [performance.md](performance.md#veils-of-light).
- **Not useful:** `ScreenGlowEnable`, `VolumetricLight`, `performancelevel`, `EnvironmentalDetail`,
  `gpu.xenos` readback and occlusion query options.
- **Smaller pictures** (1024x576 and 896x504, `src/render_size.cpp`) cost about 28 % less, but leave bars
  and misplaced menus. The launcher does not offer them until that is solved.

`tools/android/fight.sh` starts the last fight on a test profile, without sound, and measures it. `play_fps.py` reads the
frames per second and GPU cycles per frame of a log, and `turn.sh` turns the camera and takes pictures.

## Heat and the frame rate

The phone gets warm in long sessions, as the owner reported. The launcher now offers 30 FPS on all systems. In the last fight,
without smooth edges and layered light:

| Limit | Frame rate | GPU cycles per second | Processor time in 5 s |
|---|---|---|---|
| 45 | 42.5 FPS | 1.30 billion | 8.9 s |
| 30 | 30.1 FPS | 0.93 billion | 6.3 s |

So 30 FPS costs about 30 % less work. The temperature of a long session was not measured yet. 120 FPS
heats the phone for nothing in scenes that do not reach it.

## Test profile
`tools/android/profile.sh [copy]` starts the app on a copy of the saves of the computer, never on the
progress of the player.
