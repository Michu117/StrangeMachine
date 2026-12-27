#!/usr/bin/env python3
"""Show which part of the game's memory grows: memory.py PID [SECONDS_BETWEEN] [SAMPLES]

Prints MB in RAM by kind: the memory of the emulated console, the heap of the program (malloc and
its arenas), shader files and libraries, and the graphics driver. PID can be "wait", which takes the
next game that starts. Ends with the mappings that grew most.

The console memory is mapped at several addresses. The memory that the system shows for the process
(RSS, last column) counts such a page once per address; the other columns count it once.
"""
import collections
import re
import subprocess
import sys
import time


def kind_of(name, permissions):
    if "/dev/nvidia" in name or "/dev/dri" in name or "i915" in name:
        return "driver"
    if name.startswith("/dev/shm") or "memfd" in name or "rex" in name and "(deleted)" in name:
        return "console"
    if name == "[heap]" or name == "":
        return "code" if "x" in permissions else "heap"
    if name.startswith("[anon:"):
        return name
    return "files"


def read(pid):
    kinds, maps = collections.Counter(), {}
    key = None
    for line in open(f"/proc/{pid}/smaps"):
        if m := re.match(r"([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \d+\s*(.*)", line):
            key, kind = (m[1], m[4]), kind_of(m[4], m[3])
        elif line.startswith("Pss:"):
            size = int(line.split()[1])
            kinds[kind] += size
            maps[key] = maps.get(key, 0) + size
    return kinds, maps


if len(sys.argv) < 2:
    sys.exit(__doc__)
pid = sys.argv[1]
while pid == "wait":
    found = subprocess.run(["pgrep", "-nx", "condemned"], capture_output=True, text=True).stdout.strip()
    pid = found or pid
    time.sleep(0.5)
pause = float(sys.argv[2]) if len(sys.argv) > 2 else 10
samples = int(sys.argv[3]) if len(sys.argv) > 3 else 10**9
start, first, last = time.time(), None, None
columns = ("console", "heap", "driver", "files", "code")
print("second", "total", *columns, "other", "rss")
for _ in range(samples):
    try:
        kinds, last = read(pid)
    except (FileNotFoundError, ProcessLookupError):
        break
    rss = int(re.search(r"VmRSS:\s+(\d+)", open(f"/proc/{pid}/status").read())[1]) // 1024
    if not kinds:
        break
    if first is None and time.time() - start > 25:  # After the first load.
        first = last
    print(int(time.time() - start), sum(kinds.values()) // 1024, *(kinds[k] // 1024 for k in columns),
          sum(v for k, v in kinds.items() if k not in columns) // 1024, rss, flush=True)
    time.sleep(pause)
if first and last:
    growth = sorted(((size - first.get(key, 0), key) for key, size in last.items()), reverse=True)[:12]
    for size, (address, name) in growth:
        print(f"+{size} kB at {address} {name or '(anonymous)'}")
