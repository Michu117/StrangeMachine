#!/usr/bin/env python3
"""Summarise a frame cost log: report.py FILE [--passes]. Times are milliseconds per frame."""
import collections
import sys

lines = open(sys.argv[1]).read().splitlines()
frames = int(lines[0].split()[1])
kinds = collections.Counter()
passes = collections.defaultdict(lambda: [0, 0, 0])
draws = collections.defaultdict(lambda: [0, 0, 0, ""])
extra = collections.defaultdict(lambda: [0, 0])
order, current, cost, count = [], None, 0, 0
for line in lines[1:]:
    time, kind, *rest = line.split(" ")
    ms = float(time) / 1000 / frames
    kinds[kind] += ms
    if kind in ("dispatch", "copytoimage"):
        entry = extra[f"{kind} {' '.join(rest)}"]
        entry[0] += ms
        entry[1] += 1
    if kind == "pass":
        current, cost, count = " ".join(rest), ms, 0
    elif kind == "draw":
        cost += ms
        count += 1
        entry = draws[rest[1]]
        entry[0] += ms
        entry[1] += 1
        entry[2] += int(rest[0])
        entry[3] = current
    elif kind == "endpass" and current:
        cost += ms
        entry = passes[current]
        entry[0] += cost
        entry[1] += 1
        entry[2] += count
        order.append((cost, count, current))
        current = None
print(f"{sum(kinds.values()):.2f} ms per frame, {frames} frames")
print("  ".join(f"{k} {v:.2f}" for k, v in kinds.most_common()))
print("\nRender targets: ms, passes and draws per frame")
for name, (ms, n, d) in sorted(passes.items(), key=lambda x: -x[1][0])[:14]:
    print(f"{ms:7.2f} {n / frames:6.1f} {d / frames:7.1f}  {name}")
print("\nShaders: ms, draws and vertices per frame, last target")
for name, (ms, n, v, target) in sorted(draws.items(), key=lambda x: -x[1][0])[:18]:
    print(f"{ms:7.2f} {n / frames:6.1f} {v / frames:9.0f}  {name}  {target}")
print("\nCompute and copies: ms and count per frame")
for name, (ms, n) in sorted(extra.items(), key=lambda x: -x[1][0])[:24]:
    print(f"{ms:7.2f} {n / frames:6.1f}  {name}")
if "--passes" in sys.argv:
    print("\nPasses of all frames in order")
    for ms, d, name in order:
        print(f"{ms * frames:7.3f} {d:5}  {name}")
