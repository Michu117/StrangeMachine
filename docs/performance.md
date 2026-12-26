# Performance

**State: frame rates pending, memory checked.** The figures published on 2026-12-26 were withdrawn. Their
screenshots show that every run was stopped at a storage warning on a black screen
(`IDS_MORE_STORAGE_SPACE_REQUIRED_CHECKPOINT`), so they measured that dialog and not the
levels. The cause was a new, empty `LAB_PROFILE`: a level started directly skips the main
menu, which sets up the save storage.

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

Memory levels off, so there is no sign of a leak while staying in one level. Changing
levels, dying and reloading many times, and sessions of hours are not checked.

These runs also logged 16 to 24 fps, but three games shared the GPU on battery in the
power saver profile, so that is not a performance result.

## First valid frame rate run

`val-1`: M03P01, Intel GPU, original 45 fps limit, on battery in the power saver profile:
average 43.4, slowest 1% 16.7, two frames over 50 ms in the whole run, worst 335 ms, and
6.4 s from launch to play. Repeat it on mains power.

## How to measure

`--stats.frame_log=FILE` writes the time of every frame the game presents, and
`tools/lab/frames.py` sums it up. Run one level at a time and nothing else, since runs in
parallel share the processor and the power budget. From the root of the repository, with
0 for Intel and 1 for NVIDIA:

```bash
cat /sys/class/power_supply/A*/online   # must be 1
mkdir -p out/lab/perf
for l in M01P01 M02P01 M03P01 M03P02 M04P01 M045 M05P01 M06P01 M07P01 M08P01; do for d in 0 1; do
  LAB_CVARS='"MaxFPS" "1000"' LAB_PROFILE=$PWD/out/lab/fps$d \
    tools/lab/level.sh perf-$l-$d $l 34 14,20,27,32 out/lab/walk.txt -- \
    --stats.frame_log=$PWD/out/lab/perf/$l-gpu$d.frames \
    --gpu.vulkan.device=$d --gpu.vsync=false
done; done
python3 tools/lab/frames.py --from 14 --to 32 out/lab/perf/*.frames
```

`out/lab/fps0` and `fps1` are copies of a profile with a saved game and an empty shader
cache. Look at `sheet.png` of every run before using its numbers.

It takes about 12 minutes. `out/lab/walk.txt` holds the input: `mousemove_relative` turns
at 14, 19, 24 and 29 s and `hold w 2` at 16, 21 and 26 s. The
"start" column of `frames.py` is the time from launch to the first frame in play.
