# Performance

**State: no valid results yet.** The figures published on 2026-12-26 were withdrawn. Their
screenshots show that every run was stopped at a storage warning on a black screen
(`IDS_MORE_STORAGE_SPACE_REQUIRED_CHECKPOINT`), so they measured that dialog and not the
levels. The cause was a new, empty `LAB_PROFILE`: a level started directly skips the main
menu, which sets up the save storage.

A run counts only if:

- its screenshots show the level,
- `LAB_PROFILE` went through the main menu once before,
- the laptop was on mains power for the whole run.

## How to measure

`--stats.frame_log=FILE` writes the time of every frame the game presents, and
`tools/lab/frames.py` sums it up. Run one level at a time and nothing else, since runs in
parallel share the processor and the power budget. From the root of the repository, with
0 for Intel and 1 for NVIDIA:

```bash
mkdir -p out/lab/perf
for l in M03P01 M03P02 M04P01 M045 M05P01 M06P01 M07P01 M08P01; do for d in 0 1; do
  LAB_CVARS='"MaxFPS" "1000"' LAB_PROFILE=$PWD/out/lab/fps-cold$d \
    tools/lab/level.sh perf-$l-$d $l 34 14,20,27,32 out/lab/walk.txt -- \
    --stats.frame_log=$PWD/out/lab/perf/$l-gpu$d.frames \
    --gpu.vulkan.device=$d --gpu.vsync=false
done; done
python3 tools/lab/frames.py --from 14 --to 32 out/lab/perf/*.frames
```

It takes about 10 minutes. `out/lab/walk.txt` holds the input: `mousemove_relative` turns
at 14, 19, 24 and 29 s and `hold w 2` at 16, 21 and 26 s. The "start" column of
`frames.py` stayed empty in these runs, because the camera check that marks play never
turned on. Find out why before using it for load times.
