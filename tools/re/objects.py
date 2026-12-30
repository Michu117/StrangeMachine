#!/usr/bin/env python3
"""List the objects of a level with their position.

Usage: objects.py FILE.WorldServer00p [PATTERN]

Prints name, x y z and yaw of the objects whose name matches the regular expression. Extract the file
with archive.py. A lab build can bring the player to any position: see "Reaching an event of a level" in
docs/reverse-engineering.md.
"""
import math
import re
import struct
import sys

if len(sys.argv) < 2:
    sys.exit(__doc__)
data = open(sys.argv[1], "rb").read()
pattern = re.compile(sys.argv[2] if len(sys.argv) > 2 else "", re.I)
for m in re.finditer(rb"Name\0+([\x20-\x7e]+)\0+Pos\0+", data):
    name = m.group(1).decode()
    if not pattern.search(name):
        continue
    # Values are aligned to 4 bytes from the start of the properties, which "Name" begins.
    at = data.index(b"Pos\0", m.start(1) + len(name)) + 4
    x, y, z = struct.unpack_from(">3f", data, at)
    turn = data.find(b"Rotation\0", at, at + 24)
    yaw = ""
    if turn >= 0:
        q = struct.unpack_from(">4f", data, turn + 12)
        yaw = f"{math.degrees(2 * math.atan2(q[1], q[3])):.0f}"
    print(f"{name:42} {x:9.1f} {y:9.1f} {z:9.1f}  yaw {yaw}")
