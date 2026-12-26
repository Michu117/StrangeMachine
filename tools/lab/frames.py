#!/usr/bin/env python3
"""Summarize frame logs written with --stats.frame_log.

Usage: frames.py [--from SECONDS] [--to SECONDS] LOG...

fps is the average, 1% low is the rate of the slowest 1% of frames, and >50 ms counts
the frames a player notices as a hitch. "start" is the time to the first frame in play.
"""
import argparse

parser = argparse.ArgumentParser()
parser.add_argument("--from", dest="start", type=float, default=0)
parser.add_argument("--to", dest="end", type=float, default=1e9)
parser.add_argument("logs", nargs="+")
args = parser.parse_args()

print(f"{'log':40} {'frames':>6} {'fps':>6} {'median':>7} {'1% low':>7} {'worst ms':>8} {'>50 ms':>6} {'start':>6}")
for path in args.logs:
    rows = [line.split() for line in open(path)]
    rows = [(int(r[0]) / 1e6, r[1] == "1") for r in rows if len(r) == 2]
    playing = next((t for t, p in rows if p), float("nan"))
    times = [t for t, _ in rows if args.start <= t <= args.end]
    gaps = sorted((b - a) * 1000 for a, b in zip(times, times[1:]))
    if len(gaps) < 2:
        print(f"{path[-40:]:40} too few frames")
        continue
    slow = gaps[-max(1, len(gaps) // 100):]
    print(f"{path[-40:]:40} {len(gaps):6} {1000 * len(gaps) / sum(gaps):6.1f} "
          f"{1000 / gaps[len(gaps) // 2]:7.1f} {1000 * len(slow) / sum(slow):7.1f} "
          f"{gaps[-1]:8.1f} {sum(g > 50 for g in gaps):6} {playing:6.1f}")
