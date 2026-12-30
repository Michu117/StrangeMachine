#!/usr/bin/env python3
"""Write a trimmed copy of an Xbox 360 disc image: only the game partition, up to its last file.

  tools/lab/trim_image.py IMAGE OUTPUT [--other-version]

--other-version changes one byte of default.xex, to test how the launcher refuses another version.
The output is game data: keep it in out/ and never commit it.
"""
import os
import struct
import sys

MAGIC = b"MICROSOFT*XBOX*MEDIA"
SECTOR = 2048

source, target = sys.argv[1:3]
with open(source, "rb") as image:
    for base in (0, 0xFD90000, 0x2080000, 0x18300000):
        image.seek(base + 32 * SECTOR)
        header = image.read(28)
        if header.startswith(MAGIC):
            break
    else:
        sys.exit("not an Xbox disc image")
    root, size = struct.unpack("<II", header[20:28])
    end, program, folders = 33 * SECTOR, None, [(root, size)]
    while folders:
        sector, size = folders.pop()
        image.seek(base + sector * SECTOR)
        table = image.read(size)
        end = max(end, sector * SECTOR + size)
        nodes, seen = [0], set()
        while nodes:
            at = nodes.pop()
            if at in seen or at + 14 > len(table):
                continue
            seen.add(at)
            left, right, start, length, flags, n = struct.unpack("<HHIIBB", table[at : at + 14])
            if left == 0xFFFF:
                continue
            nodes += [x * 4 for x in (left, right) if x]
            if flags & 16:
                if length:
                    folders.append((start, length))
                continue
            end = max(end, start * SECTOR + length)
            if table[at + 14 : at + 14 + n].lower() == b"default.xex":
                program = start * SECTOR + length // 2
    end = -(-end // SECTOR) * SECTOR
    with open(target, "wb") as out:
        done = 0
        while done < end:
            n = os.copy_file_range(image.fileno(), out.fileno(), min(1 << 30, end - done), base + done, done)
            if not n:
                sys.exit("the image ends early")
            done += n
    if "--other-version" in sys.argv:
        with open(target, "r+b") as out:
            out.seek(program)
            byte = out.read(1)[0]
            out.seek(program)
            out.write(bytes([byte ^ 1]))
print(f"{target}: {end} bytes")
