#!/usr/bin/env python3
"""Frames per second in play, from frame logs. Skips the first 5 seconds of play (shaders)."""
import os
import sys

for path in sys.argv[1:]:
    rows = [line.split() for line in open(path)]
    times = [int(r[0]) / 1e6 for r in rows if len(r) == 2 and r[1] == "1"]
    if len(times) < 10:
        print(f"{path}: no play")
        continue
    times = [t for t in times if t > times[0] + 5]
    gaps = sorted(b - a for a, b in zip(times, times[1:]))
    if len(gaps) < 5:
        print(f"{path}: too short")
        continue
    slow = gaps[-max(1, len(gaps) // 100):]
    print(f"{path.split('/')[-1]:24} {len(gaps) / sum(gaps):6.1f} FPS  median {1 / gaps[len(gaps) // 2]:5.1f}"
          f"  1% low {len(slow) / sum(slow):5.1f}  {sum(gaps):.0f} s")
    gpu = path.removesuffix(".frames") + ".gpu"
    if os.path.exists(gpu):
        samples = [[int(x) for x in line.replace("%", "").split()[:2]] for line in open(gpu) if line.strip()]
        cycles = sum(busy / 100 * clock for busy, clock in samples) / len(samples) * 1000
        last = [t for t in times if t > times[-1] - 10]
        rate = (len(last) - 1) / (last[-1] - last[0])
        print(f"{'':24} {cycles / rate / 1e6:6.1f} million GPU cycles per frame,"
              f" clock {sum(c for _, c in samples) / len(samples) / 1000:.0f} MHz")
