# Performance

**State: incomplete.** 4 of 20 runs were done on 2026-12-26 before the owner paused the
work. The other 16 (8 levels on 2 GPUs) are pending.

Machine: Intel Iris Xe (ADL GT2) and NVIDIA GeForce RTX 3050 Laptop, 1280x720, lab
display, balanced power profile, on mains power.

## With the original limit

The disc sets `"MaxFPS" "45"`. M05P01 on the Intel GPU, 20 to 32 s: average 43.9,
slowest 1% 40.6, worst frame 25.0 ms.

## Without a limit

`MaxFPS` 1000 and `gpu.vsync` off, to see the headroom. Frames from 14 to 32 s.

| Level | GPU | Average | Slowest 1% | Worst frame | Top memory |
| --- | --- | --- | --- | --- | --- |
| M01P01 | Intel | 189.8 | 123.6 | 10.1 ms | 722 MB |
| M01P01 | RTX 3050 | 461.1 | 245.7 | 5.4 ms | 929 MB |
| M02P01 | Intel | 92.1 | 67.8 | 15.8 ms | 844 MB |
| M02P01 | RTX 3050 | 196.7 | 120.7 | 11.6 ms | 1317 MB |
| M05P01 (pilot, 20 to 32 s) | Intel | 169.9 | 104.4 | 10.8 ms | not read |

- These parts are opening scenes, so they do not stand for combat or busy rooms.
- Over the whole run, start and loading included, each of the four level runs had two
  frames over 50 ms. The worst was 325 to 818 ms. Their cause was not looked into.
- Nothing here says the game behaves well above 45 FPS. Physics, animations and scripts
  have to be checked first (phase 4).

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
