# Strange Machine Roadmap

Strange Machine is the name of the project since 2026-12-27; before, it was CondemnedRecomp. The
programs and their files keep `condemned` in their technical names.

Goal: an open, native port of Condemned: Criminal Origins (Xbox 360). Each user supplies their own ISO.
This file tracks the state of every task. The log is in [progress.md](progress.md).

## Phase 0. Foundation (done)
- [x] Repo (private until 2026-12-27), BSD-3 license, `.gitignore` that excludes game data and generated code
- [x] References cloned and ISO extracted
- [x] C++ generated from `default.xex` with no analysis errors
- [x] First comparison with Condemned 2 Recomp
- [x] Lab with a virtual display and recorded sound
- [x] SDK v0.16.0 built and installed with audio
- [x] One setup script for a clean clone: SDK, game data, codegen and build
- **Done when:** a clean clone builds by following only the README.

## Phase 1. Boot to menu on Linux (done)
- [x] Compile the 204 generated `.cpp` files and link the executable
- [x] First boot in the lab; keep the log, screenshot and audio
- [x] Check in order: XEX loading, memory, threads, `.Arch00` files, GPU, audio
- [x] Add missing functions to the manifest (indirect calls that codegen did not find)
- [x] Check the WMV intro videos; if they fail, skip them for now with `DisableMovies` or `NoMovies`
- [x] Check the SDK stubs the game uses (network, profile, achievements) and fill in any that block
- [x] Validate lab input and navigate the menu
- **Done when:** the menu is visible, with sound and input, in 3 boots in a row.

## Phase 2. First level playable (done)
- [x] New game, level loading and character control
- [x] Save, quit, reopen and load
- [x] Graphics: no problem reported in chapter 1 except the freezes, now reduced
- [x] Audio: no problem reported in chapter 1
- [x] Combat, forensic tools and AI: chapter 1 finished with no problem reported
- [ ] Compare with the original game (Xenia or console) when in doubt (not needed so far)
- **Done when:** the first level can be finished with no crashes and working saves.

## Phase 3. Full campaign and performance (done)
- [x] One entry per level in `docs/compatibility.md`: state and issues (all 10 played)
- [x] Find a way to load levels directly, for faster testing (`tools/lab/level.sh`)
- [x] Measure FPS, load times and memory on the Intel Iris Xe and the RTX 3050, see [performance.md](performance.md)
- [x] Reduce shader compilation stutter: 0 to 2 hitches on a first visit, longest 0.34 s (combat not measured)
- [x] Test the 5 languages on the disc: menus and subtitles (dubbing not compared)
- [x] Long sessions, reloads and level changes: no crash and no large leak
- [x] Saves that the game called corrupt: found and fixed a bug of the original game
- **Done when:** the campaign can be finished with no blocking issues. Needs the project owner to play it.

## Phase 4. PC experience (done 2026-12-27)
- [x] Launcher with ISO picker, hash check and automatic extraction, see [launcher.md](launcher.md)
- [x] Settings saved to a file: language, mouse sensitivity, fullscreen
- [x] Keyboard and mouse with direct mouse look, not an emulated stick (done early, in phase 2)
- [x] Rebindable keys from the launcher
- [x] Mouse pointer that selects menu items (done early, in phase 2)
- [x] Field of view and 21:9 and 32:9 screens in the launcher
- [x] Shadow quality: nothing to add. The game has no lower setting, and `Light_ShadowBlur` shows no change
- [x] 60, 90 and 120 FPS in the launcher. Scripts and animations keep their speed
- [x] Played by the user at 120 FPS and 2560x720 for 13 minutes, nothing strange
- [x] Graphics card in the launcher, the dedicated one by default
- [x] Launcher and quit question in the five languages of the disc, with their own look
- [x] Resolution in the launcher: 720p, double width, 1440p and 4K
- [x] Gamepad in the launcher and the quit question, tested with a simulated pad
- [x] Played by the user with a real Xbox Series pad, works well
- [x] Choose the exact shader math by graphics card in the program, not in `tools/play.sh`
- [x] Find why memory grows 1 to 4 MB per minute in long sessions
- [x] AppImage without game code: it generates and compiles the game from the player's disc. Built on an
  old enough system to run on other distributions, tested on clean ones
  - [x] Build in an Ubuntu 24.04 container and package it (with the game inside, for local tests)
  - [x] Bundle the recompiler, Clang, lld and the headers, and build the game without anything installed
  - [x] First start in the launcher: disc, progress of the build, errors, enough memory and disk
  - [x] Test on clean distributions and publish as a release, v0.4.0
- [x] After v0.4.0: the player writes their own name in the launcher, for all platforms
- **Done when:** it can be installed, configured and played without a terminal.

## Phase 5. Windows x64 (in progress, see [windows.md](windows.md))
- [x] Our sources compile for Windows, checked on Linux
- [x] Build the program on Linux, without a VM
- [x] Test on a real Windows in a VM, without a graphics card
- [x] Quick test of the `.exe` on Linux with Proton, inside the lab: Direct3D 12 and Vulkan reach a level
- [ ] Graphics: a plain VM has no real GPU; look into passing through the RTX 3050
- [ ] Test Direct3D 12 and Vulkan on a real Windows with its own card (both work with Proton)
- [ ] Check gamepads. Paths and saves work with Proton
- [x] Package without game code and without files of Microsoft, one `.exe`, see [windows.md](windows.md)
- [x] Release for Windows and Linux together, v0.5.0
- [ ] Automated GitHub builds of our own code only, without game data
- **Done when:** results match Linux on Windows with a real GPU (VM with the RTX 3050, or an outside tester).

## Phase 6. Android ARM64 (in progress, see [android.md](android.md))
Test device: Samsung Galaxy A56, connected through `adb`. Android 14 or newer.

Test app, with the game inside, for our own phone only:
- [x] Tools: NDK 29, JDK 17, and a script for each step in `tools/android`
- [x] Check early on the A56: Android version, memory and the Vulkan features the SDK needs
- [x] Build the SDK and the game for ARM64 and produce an APK
- [x] Runs on the phone: launcher, menus, levels, saves and sound; played by the owner
- [x] The last fight: from 11 to 43 FPS on the A56, with options for its two heaviest effects
- [x] The interface no longer keeps a whole core busy

Controls and progress:
- [x] Touch controls named after the actions of the game, with our own icons, also in menus and the pause
- [x] Every action tried by the owner: use, weapon swap, ammunition, forensic tools, finishing moves, the final choice
- [x] Running lasts as long as the stick is pulled out
- [x] In a scene with a fixed camera, a touch brings the buttons for three seconds
- [ ] Size, opacity, camera speed and places of the buttons: written, not all tried on the phone
- [x] Gamepad on the phone: an Xbox Series pad over Bluetooth, tried by the owner
- [ ] Back up and restore the progress: tested on the computer without the window, the file pickers are not

App for players, without game code:
- [x] A Clang that runs on the phone, and the game library made on the computer in the same way
- [x] Package with icon and version, checked on the computer
- [x] The phone makes the game: 10 minutes on the A56, at most 36 C, and it plays as fast as the test app
- [x] An update of the app keeps the game
- [x] The whole first installation on the phone: copy the disc image, make the game, load a saved game
- [x] The game stops while the app is not on the screen
- [ ] Pick the disc image with the file picker of Android (by the owner: it shows personal files)
- [x] What happens when the player leaves the app while the game is made: it goes on, very slowly
- [x] Licence texts inside the app, as in the other packages
- [x] A key to sign releases, kept by the owner outside the repository
- [ ] Uninstalling removes everything, checked on the phone

Quality:
- [x] No white rim in the last fight without smooth edges
- [ ] Voices in chapter 1 with our own stereo mix: the owner listens again
- [ ] Half an hour of play: heat and frame rate; the other levels
- [ ] Smaller pictures for slower phones: they leave bars and misplaced menus, hidden until solved
- [ ] The look of normal levels without smooth edges
- [ ] The launcher draws only about 10 times per second
- [ ] The crash of 2026-12-28 while files were copied, see [progress.md](progress.md#crashes)
- [ ] Other phones and Android 14 to 16, through testers
- **Done when:** the first level is playable on the Galaxy A56 with the app for players.

## First official release (after phases 5 and 6)
- [x] Shared changes since v0.5.0 compile for Linux, Windows and Android
- [x] New AppImage and `.exe` with them. Each made the game from the disc image and loaded the second save of the list with one click
- [x] The final APK, with our own key. Its contents were tried on the A56 with the test key
- [ ] Same functions on the three, tried with the packages themselves: every row of [platforms.md](platforms.md) says yes or lab
- [x] Release with the three packages together: v1.0.0, published by decision of the owner with the row above still open

The versions before it, without the three packages, are pre-releases.

## Phase 7. Original code (gradual, from phase 3)
- [ ] Function map: names found through strings and comparison with the PC version
- [ ] Planned order: `.Arch00` files, configuration, input, menus, audio, rendering, game logic
- [ ] Per module: document, rewrite in C++, compare with the original, enable
- [ ] Switch to fall back to the original function if something breaks
- [ ] Track the share of functions that are original code
- **Each module is done when:** it behaves like the original in the tests.

## Going public (after phase 1, or when the owner decides)
- [x] Review the whole history: no game data, keys or local paths (2026-12-27, before the repo became public)
- [x] README with requirements, real status and build guide
- [ ] Pictures for the README: the repository takes no pictures of the game, so the owner has to decide
- [x] Third-party notices: [CREDITS.md](../CREDITS.md), and the licence texts inside each package
- [x] Executables are published without game code: the game is generated on the computer of the player
- [x] Contribution guide
- [ ] Issue templates
- **Done when:** the repo is public and someone else can build it with their own ISO.

## Working rules
- Everything in the project is in English: code, comments, docs, commits, issues and releases.
- `docs/roadmap.md` holds phases and tasks; `docs/progress.md` holds the log and crashes.
- Every crash entry has: symptom, log, cause, fix and commit.
- Phase states: pending, in progress, blocked, done.
- A phase closes only with saved evidence, and gets a git tag.
- Docs change in the same commit as the work.
- Large architecture changes need the owner's approval first.

## Risks
- **Young SDK:** pinned to v0.16.0; upgrade only between phases, then repeat the tests.
- **XEX built with a 2005 XDK:** it may use features the SDK has rarely been tested with.
- **Graphics:** the least predictable part; an SDK bug may need a patch.
- **Legal:** no game data or generated C++ in the repo, and no recompiled code in a release. The test app for Android has it inside and is never published.
- **Making the game on a phone:** works on the A56. Phones with little memory or an older processor are not tried.
- **Licenses:** ideas from OpenCE are fine; its code is not, because it is AGPL-3.0.

## Decided
- PC improvements (phase 4) come before Windows (phase 5).
- Android is tested on a Samsung Galaxy A56.
- Windows is tested in a VM and with Proton, since only Linux is available.
- The project is public since 2026-12-27.
- Every new function and fix goes to the three platforms.

## Open questions
- How long do slower phones take to make the game? The A56 takes 10 minutes.
- Who can test Windows with its own graphics card, and other phones?
