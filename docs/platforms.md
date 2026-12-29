# The same functions on every platform

Rule of the owner (2026-12-28): before a release, Linux, Windows and Android have the same functions. Only what belongs to a
touch screen or to one system may differ. All of them are built from the same sources in `src/`.

Fill in this table again with the packages of each release, not with development builds. **yes** means tried in the way a player
does it, **lab** means tried by our tools, **built** means that it is in the program and nobody tried it there.
State of v1.0.0, 2026-12-28. Windows means Proton with an RTX 3050 here, not yet a real Windows computer with its own card:

| Function | Linux | Windows | Android |
|---|---|---|---|
| Copy the disc from an ISO | yes | yes | lab, without the file picker |
| Make the game on the player's device | yes | yes | yes |
| Launcher in five languages, player name | yes | yes | yes, name not tried |
| Resolution, frame rate, field of view, screen shape | yes | lab, not all | built, frame rate lab |
| 30 FPS choice | built | built | lab |
| Smooth edges, layered light effects, marked "(original)" | lab | shown, not compared | lab |
| Last fight without a white rim | lab | built | lab |
| Choice of the graphics card | yes | yes | built, a phone has one |
| Saves, and the right one from the list | lab | lab | yes |
| Export and import the progress | lab, without the window | built | built |
| Gamepad | yes | built | yes |
| Keyboard and mouse, keys of the player's choice | yes | yes | built |
| Menus by pointer | yes | yes | yes, by finger |
| Final choice can be made | yes | built | yes |
| Short logs for reports | yes | yes | lab |

## Allowed differences
- **Android only:** touch buttons and their page (size, opacity, camera speed, places), buttons in menus, larger rows in the
  launcher, the note that the game is faster without the two light options, our own stereo mix, and waiting for the screen.
- **Android only, too:** the game and its sound stop while the app is not on the screen (`src/away.cpp`).
- **Windows only:** Direct3D 12 besides Vulkan, and the offer to get the Visual C++ libraries.
- **NVIDIA only:** exact depth and texture reads, see [progress.md](progress.md#crashes).
- **Defaults** are the same everywhere, and are those of the original game.

`grep -n REX_PLATFORM_ src/*` lists every place where the code differs. A new one needs a line here.
