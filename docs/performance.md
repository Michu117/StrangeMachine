# Performance

**The tables by level were measured on 2026-12-26**, on Linux and mains power, with the screenshots of every run
checked. Earlier figures were withdrawn: they had measured a storage warning, not the
levels, because a new, empty `LAB_PROFILE` skips the setup done by the main menu. A second
batch was thrown away because another game was running at the same time.

Later sections give their own conditions. The phone is in [android.md](android.md#results-on-the-galaxy-a56).

Machine: Intel Iris Xe and NVIDIA RTX 3050 (laptop), 1280x720, balanced power profile.

## Frame rate without a limit

Average and slowest 1% over 18 seconds of each level, with filled shader caches.

| Level | Measured | Intel fps | Intel 1% low | NVIDIA fps | NVIDIA 1% low |
| --- | --- | --- | --- | --- | --- |
| M01P01 | scene, then alley | 68 | 48 | 171 | 109 |
| M02P01 | scene | 58 | 38 | 148 | 88 |
| M03P01 | play | 122 | 82 | 290 | 153 |
| M03P02 | play | 111 | 70 | 261 | 145 |
| M04P01 | play | 83 | 61 | 178 | 105 |
| M045 | scene | 81 | 62 | 173 | 124 |
| M05P01 | play | 84 | 36 | 251 | 112 |
| M06P01 | play | 71 | 35 | 176 | 118 |
| M07P01 | scene | 57 | 46 | 149 | 111 |
| M08P01 | scene in play view | 93 | 59 | 195 | 110 |

With the original limit of 45 fps, both cards averaged between 43.5 and 44.0 in every level.

Not covered: combat, crowded scenes, later parts of a level. Other resolutions are [below](#higher-resolutions). M02P01,
M045 and M07P01 open with a scene that cannot be skipped, so the scene was measured. A
browser and the file indexer used some processor time in a few runs (M06P01 Intel and
M08P01 NVIDIA the most), so those two may be a little low.

## Start time, hitches and memory

First visit: 45 fps limit with empty shader caches of the game and of the driver. Later
visit: no limit, filled caches. Start is the time from launch to the first frame in play,
opening the level directly. Hitches are frames over 50 ms from one second after the start
of play to the end of the run (30 to 110 s), first visit; the longest frame is in brackets.

| Level | Start, first visit | Start, later visit | Hitches Intel | Hitches NVIDIA | Peak memory Intel | Peak memory NVIDIA |
| --- | --- | --- | --- | --- | --- | --- |
| M01P01 | 3.7 / 3.7 s | 1.9 / 2.0 s | 2 (232 ms) | 2 (337 ms) | 1325 MB | 1479 MB |
| M02P01 | 4.8 / 4.7 s | 3.0 / 2.9 s | 0 (50 ms) | 1 (124 ms) | 1438 MB | 1553 MB |
| M03P01 | 3.4 / 3.4 s | 2.0 / 2.0 s | 0 (26 ms) | 0 (26 ms) | 1108 MB | 1223 MB |
| M03P02 | 4.2 / 4.2 s | 2.5 / 2.7 s | 0 (34 ms) | 1 (141 ms) | 1167 MB | 1283 MB |
| M04P01 | 4.2 / 4.0 s | 2.2 / 2.2 s | 1 (55 ms) | 0 (34 ms) | 1327 MB | 1469 MB |
| M045 | 3.3 / 3.4 s | 1.9 / 1.9 s | 0 (25 ms) | 0 (26 ms) | 1203 MB | 1283 MB |
| M05P01 | 4.3 / 4.4 s | 2.8 / 2.6 s | 0 (28 ms) | 0 (29 ms) | 1266 MB | 1344 MB |
| M06P01 | 4.7 / 4.7 s | 2.8 / 2.6 s | 1 (64 ms) | 1 (63 ms) | 1309 MB | 1462 MB |
| M07P01 | 4.6 / 4.5 s | 3.0 / 3.0 s | 0 (26 ms) | 0 (25 ms) | 1270 MB | 1349 MB |
| M08P01 | 4.1 / 4.2 s | 2.7 / 2.6 s | 0 (25 ms) | 0 (31 ms) | 1202 MB | 1386 MB |

Second visit with the 45 fps limit, in M02P01, M03P02 and M05P01: no hitch except one of 52
to 65 ms in M05P01, on both cards. It happens with full caches, so shaders do not cause it.

## Reloading and changing levels

NVIDIA card, 2 to 4 minutes each, no crash. The frame log confirms the number of reloads.

| Test | Times | Memory, start to end |
| --- | --- | --- |
| Restart chapter, M03P01 | 20 | 945 to 971 MB |
| Restore checkpoint, M03P01 | 20 | 948 to 987 MB |
| Quit to the main menu and continue, M03P01 | 11 | 942 to 986 MB |
| Load a save of the other level, M03P01 and M08P01 | 6 (2 min) | 955 MB, 1231 after the first change, 1252 at the end |

In real play, one session on the NVIDIA GPU, from M03P01 to the start of M08P01, had no
crash in 165 minutes. It used 1920 MB after 75 minutes, 1957 MB after 111, 2025 MB after
135 and 2131 MB after 165: slow growth, explained in "Where the memory goes".

Memory grows slowly, 1 to 4 MB per reload, and was still growing in the first three tests.
That is harmless for a normal session, but a leak that small is not ruled out.

A run counts only if:

- its screenshots show the level,
- `LAB_PROFILE` went through the main menu once before,
- the laptop was on mains power for the whole run.

## Memory in long sessions

Three levels played at the same time for 8 minutes on the Intel GPU, turning, walking and
using the flashlight in each. No crash. Stopped at 482 of 600 s because the owner needed
the laptop. Screenshots at 30 and 300 s show the levels.

| Level | At the start | 2 min | 4 min | 6 min | 8 min |
| --- | --- | --- | --- | --- | --- |
| M03P01 | 813 MB | 823 MB | 826 MB | 829 MB | 829 MB |
| M05P01 | 866 MB | 887 MB | 893 MB | 894 MB | 894 MB |
| M08P01 | 900 MB | 926 MB | 933 MB | 934 MB | 935 MB |

Memory levels off, so there is no sign of a leak while staying in one level. Sessions of
hours are not checked.

These runs also logged 16 to 24 fps, but three games shared the GPU on battery in the
power saver profile, so that is not a performance result.

## Where the memory goes

`tools/lab/tour.sh` loads chapters through the menus, round after round, and `tools/lab/memory.py`
splits the memory by kind. Two tours of four chapters each, three rounds, 2026-12-27, NVIDIA GPU, 24
loads, no crash. RSS in MB:

| Tour | End of round 1 | End of round 2 | End of round 3 |
| --- | --- | --- | --- |
| Chapters 1 to 4, all | 1705 | 1735 | 1745 |
| Chapters 1 to 4, heap | 843 | 844 | 844 |
| Chapters 5 to 8, all | 1624 | 1648 | 1673 |
| Chapters 5 to 8, heap | 787 | 789 | 789 |

- The heap (our code, the SDK and the driver's allocations) stops growing after the first round, so
  loading levels leaks nothing there.
- What still grows, less in each round, is mostly the memory of the emulated console: pages the game
  touches for the first time. The console has a fixed amount of it, so that growth has an end.
- RSS, the figure of system monitors and of all tables above, counts a page of the console once for
  each address it is mapped at. In a third run RSS showed 1736 MB where 1409 were in use. The 2131 MB
  of the 165 minute session were too high for the same reason.

So no leak was found, and nothing was changed. The long session itself was not repeated with this
tool: fights and long play in one level are not covered.

## How to measure

`--stats.frame_log=FILE` writes the time of every frame the game presents, and
`tools/lab/frames.py` sums it up. `tools/lab/measure.sh OUTDIR PROFILE` runs all levels on
both cards, one at a time since runs in parallel share the power budget, in about 40 minutes.
Its input is `out/lab/walk.txt`, moved to the measured part of each level:

```
14 mousemove_relative -- 500 0
16 hold w 2
19 mousemove_relative -- -900 0
21 hold w 2
24 mousemove_relative -- 600 0
26 hold w 2
29 mousemove_relative -- 900 0
```

## Higher resolutions

RTX 3050 Laptop, no 45 FPS limit, vsync off, window 1920x1080, mains power, exact shader math. Average
FPS and the slowest 1 %, one run of 12 s for each value.

| Level | 1280x720 | 2560x720 | 2560x1440 | 3840x2160 |
| --- | --- | --- | --- | --- |
| M02P01, scene | 142 / 70 | 109 / 51 | 46 / 29 | not measured |
| M08P01, scene | not repeated | 122 / 71 | 79 / 57 | not measured |
| M03P01, play | 281 / 146 | not measured | 107 / 59 | 45 / 29 |

- The game runs at 45, so a slowest 1 % below that shows as stutter. Only 2560x720 stays above it in
  the heaviest level. M03P01 is the lightest level: an earlier version of this page used it alone and
  wrongly found room to spare at 2560x1440, and playing there stuttered.
- With the fast shader math, 2560x1440 gives 68 in M02P01 and 95 in M08P01, but the volumetric lights
  break into blocks (bug 4 in [progress.md](progress.md)).
- The Iris Xe gives 31 / 20 at 2560x1440 in M03P01.
- The first start at a new resolution compiles the shaders again, which is slower and can stutter.
- Fights are not measured.

## More than 45 FPS

The question is whether the game runs at the same speed. Compared in the lab on the RTX 3050:

- **Scripts, voices and animation:** the sound of the opening scene of M08P01 was compared with the run
  at 45 in six places over 15 s. The offset was the same to the millisecond in all six at 60 and at
  120, so there is no drift. The offset itself is a different loading time.
- **Walking:** the same key press of 1.5 s in M03P01 ends in nearly the same place at 60, and slightly
  further at 120. The difference was judged from pictures, not measured.
- **Played by the user:** 13 minutes at 120 and 2560x720 on the RTX 3050, nothing strange seen and no
  crash in the log. Which fights and tools it covered was not recorded.

Measured with vsync: 60.0, 89.8 and 119.7 FPS in the main menu for the choices 60, 90 and 120.

In levels, at 1280x720 with vsync, one run each:

| Level | Choice | Average | Slowest 1 % | Worst frame |
| --- | --- | --- | --- | --- |
| M02P01, scene | 60 | 58.7 | 18.3 | 249 ms, one hitch, cause not found |
| M03P01, play | 60 | 59.8 | 50.7 | 20 ms |
| M08P01, scene | 60 | 60.0 | 50.9 | 21 ms |
| M08P01, scene | 120 | 108.4 | 56.0 | 20 ms |

The two M08P01 runs shared the graphics card, so 120 may do better alone.

## Veils of light

The last fight has 21 veils of light and shadow over the trees. A veil multiplies what is behind it by a
color and bends it a little, and for that the game copies the whole screen before each one. The console
did this almost for free. Here a copy moves the picture between several textures: with everything as in
the original, compute work and copies were 20.4 of the 34.6 ms of a frame on the Intel card.

With "Layered light effects" off, the first veil of a group keeps its copy, and the others multiply the
picture in place through the blending of the card (`src/screen_copies.cpp`). The colors stay the same and
only the bending of a veil by another is lost: pictures of both look almost equal. It applies only to that
shader, which is recognised by its code. Copies per frame go from 24 to 4.

`tools/lab/framecost` finds such costs. It is a Vulkan layer that times each pass, draw, compute job and
copy of four frames:

```
tools/lab/framecost/run.sh NAME [APP_SETTINGS...]
tools/lab/framecost/report.py out/lab/framecost/NAME.txt
```
The sum on the Intel card changes with its clock; compare the kinds of work, not only the total.
