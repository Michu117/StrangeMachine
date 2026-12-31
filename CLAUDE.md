# Strange Machine

Native port of Condemned: Criminal Origins (Xbox 360) for Linux x64, Windows x64 and Android ARM64, made by static recompilation with
the ReXGlue SDK. Every player makes the game on their own device from their own disc. The local folder may still be called
`CondemnedRecomp`, an older name.

This page holds the rules and says where to look. Read the page of your subject in `docs/` before you start; do not repeat it here.

## Rules
- **Language:** everything in the project is in English: code, comments, docs, commits, pull requests. The launcher has five languages, in
  `src/text.cpp`: a new text needs all of them. Talk to the owner in the language they write in.
- **Nothing of the game leaves this computer:** no game files, generated C++, shaders, or pictures and recordings of the game in commits,
  issues or releases. They belong in `game/`, `generated/`, `user/` and `out/`, which git ignores. The Android *test* app contains the
  game and is never published.
- **Branches:** never commit to `main`. One subject per branch, a pull request, a merge commit. Keep the branch after the merge; only merged `docs/` branches are deleted. See
  [CONTRIBUTING.md](CONTRIBUTING.md).
- **All three platforms:** a new function or fix goes to Linux, Windows and Android. Only touch controls and what belongs to one system
  may differ, and that needs a line in [docs/platforms.md](docs/platforms.md).
- **Defaults are those of the original game.** Options that change the picture or save work are the player's choice.
- **Document in the same commit:** the page of the subject, and `docs/progress.md` for crashes (symptom, log, cause, fix, commit).
- **Keep every tool:** a script worth using twice goes to `tools/`, explained at its top and in `docs/`.
- **Licences:** no code from OpenCE (AGPL) or RaymanOriginsRecomp (GPL). New third-party parts go in [CREDITS.md](CREDITS.md).
- **Ask the owner first** for a release, the next phase of the roadmap, a large change of architecture, an SDK upgrade, or deleting
  something you did not make.
- **Report honestly:** say what was tested, where and how, and what was not. "It builds" is not "it works".

## Testing without disturbing
- Run the game only in the silent lab (`tools/lab/`), never on the desktop: no window and no sound for the owner. `tools/play.sh` is for them.
- `user/` holds the owner's saves and settings: read or copy them, never write there. Lab runs use `out/lab/profile` or `LAB_PROFILE`.
- A phone may be someone's daily phone: only install, start and stop our own app, muted. Change no setting of the phone, leave nothing in
  its shared storage, and take pictures only while our app is in front.
- Do not run several heavy jobs at once (SDK or package builds, the Windows machine): they compete for memory.
- Stop only processes you started.

## Where things are

| Subject | Code | Read | Tools |
| --- | --- | --- | --- |
| Build | `CMakeLists.txt`, `condemned_manifest.toml` | [building](docs/building.md) | `tools/setup.sh` |
| Tests and recordings | `src/lab_commands.cpp`, `src/frame_log.cpp` | [lab](docs/lab.md) | `tools/lab/` |
| How the original game works | `src/condemned_hooks.cpp` | [reverse-engineering](docs/reverse-engineering.md) | `tools/re/` |
| Launcher, disc, languages | `src/launcher*`, `src/game_install*`, `src/text*` | [launcher](docs/launcher.md), [files](docs/files.md) | |
| Making the game on the device | `src/game_build*`, `src/game_module*`, `src/setup_stub.cpp` | [packaging](docs/packaging.md) | `tools/package/` |
| Keyboard, mouse, pad, menus | `src/mouse_look*`, `src/key_bindings*`, `src/menu_*`, `src/pad_navigation*` | [controls](docs/controls.md) | `tools/lab/pad.py` |
| Picture and speed | `src/render_size*`, `src/screen_*`, `src/wide_screen*` | [performance](docs/performance.md) | `tools/lab/frames.py`, `tools/lab/framecost/` |
| Saves and backup | `src/save_fix.cpp`, `src/progress_backup*` | [files](docs/files.md) | `tools/check_save.py`, `tools/lab/backup-test.sh` |
| Linux package | | [packaging](docs/packaging.md) | `tools/package/` |
| Windows | `src/windows/`, `src/*_windows.cpp`, `src/windows_process*` | [windows](docs/windows.md) | `tools/windows/` |
| Android | `src/*_android.cpp`, `src/touch_*`, `src/away*` | [android](docs/android.md) | `tools/android/` |

What is done and what is next: [roadmap](docs/roadmap.md). Known crashes and their causes: [progress](docs/progress.md), worth a search before
you study a new one. Levels tried: [compatibility](docs/compatibility.md).

`src/version.h` holds the version. `refs/` holds the SDK (pinned to v0.16.0) and projects to compare with; none of it is committed.

## Everyday commands

```
cmake --build --preset linux-amd64-release            # build for Linux
tools/lab/level.sh NAME M05P01 48 12,24,36            # open a level in the lab, with pictures at those seconds
tools/lab/game.sh NAME 60 20,40 [ACTIONS]             # start from the menus
tools/windows/check.sh                                # do the sources compile for Windows? Quick, links nothing
tools/windows/package.sh                              # Windows package
tools/android/build-test.sh && tools/android/phone.sh install   # test app on our own phone
```

Every tool explains itself in its first lines. Results go to `out/`.

## A usual change
1. `git fetch`, then `git switch -c fix/NAME origin/main`.
2. Reproduce the problem in the lab before changing anything, and keep the evidence in `out/`.
3. Fix it in the shared code if possible. Test on Linux, run `tools/windows/check.sh`, and try Android when the change can matter there.
4. Update the docs, open the pull request and say what was not tested.

## A release
Only when the owner asks, and the three packages together:

1. Raise `src/version.h` and merge everything into `main`.
2. Build the three packages: `tools/package/package.sh`, `tools/windows/package.sh`, `tools/android/package.sh`.
3. Test the packages themselves, not development builds, and fill in the table of [docs/platforms.md](docs/platforms.md) again.
4. `tools/package/release.sh vX.Y.Z NOTES.md`. It refuses packages older than the sources.

The key that signs the Android app is outside the repository and belongs to the owner. Never copy, print or commit it.
