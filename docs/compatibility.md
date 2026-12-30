# Compatibility by level

States: **loads** (starts with picture and sound, checked for under a minute in the lab),
**played** (finished by a person), **issues** (see the notes). A level that loads has not
been checked for combat, forensic tools, scripts or its ending.

Linux. Loading was checked on the Intel Iris Xe on 2026-12-26, and the campaign was finished on 2026-12-27. For Windows and
Android see [platforms.md](platforms.md): not every level was tried there. Screenshots are kept out of the repository because they
show the game; the runs are `lv-LEVEL` and `rwa-001` (M02P01) in `out/lab`.

| Level | State | Notes |
| --- | --- | --- |
| M01P01 | Played | Intro, alley. Finished by the project owner with no crash |
| M02P01 | Played | Finished by the project owner on the Intel GPU in a 26 minute session, no crash and no issues reported |
| M03P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash and no issues reported |
| M03P02 | Played | Finished by the project owner on the NVIDIA GPU, in the same 40 minute session as M03P01, no crash |
| M04P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash and no issues reported |
| M045 | Played | Finished by the project owner on the NVIDIA GPU, no crash |
| M05P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash |
| M06P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash |
| M07P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash. Light in blocks in the kitchen, fixed |
| M08P01 | Played | Finished by the project owner on the NVIDIA GPU, no crash. The last shot did not work with the mouse, fixed |

No crash and no silent run in the lab. Starting a level directly skips what the game carries over
from the level before, such as weapons, so problems with that would not show here.

## Saves

The checkpoint at the start of every level loads with Continue Game. M07P01 needed the fix in
`src/save_fix.cpp`, see "Saves called corrupt" in [progress.md](progress.md).

## Languages

`--kernel.user_language` picks one: 1 English, 3 German, 4 French, 5 Spanish, 6 Italian.
Main menu, Options and the subtitles of M04P01 are translated in all five, accents
included. Whether the voices are dubbed was not checked.
