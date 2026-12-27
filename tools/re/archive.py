#!/usr/bin/env python3
"""List or extract files of a game archive (LTAR version 3, PC and Xbox 360).

Usage: archive.py ARCHIVE PATTERN [FOLDER]

Prints path, stored size, real size and compression of the files that match the regular
expression. With a folder, extracts them there. Extracted files are game data: keep them in out/.
"""
import os
import re
import struct
import sys
import zlib

if len(sys.argv) < 3:
    sys.exit(__doc__)
f = open(sys.argv[1], "rb")
header = f.read(48)
order = ">" if header[:4] == b"LTAR" and header[4] == 0 or header[:4] == b"RATL" else "<"
name_size, folder_count, file_count = struct.unpack(order + "3I", header[8:20])
names = f.read(name_size)
files = [struct.unpack(order + "I3QI", f.read(32)) for _ in range(file_count)]
folders = [struct.unpack(order + "4I", f.read(16)) for _ in range(folder_count)]


def name_at(offset):
    return names[offset:names.index(b"\0", offset)].decode("latin1")


def read(entry):
    _, offset, stored, _, compressed = entry
    f.seek(offset)
    data = f.read(stored)
    if not compressed:
        return data
    if order == ">":  # The Xbox 360 compresses the whole file.
        return zlib.decompress(data)
    out, at = [], 0
    while at < len(data):  # Chunks, each one stored or zlib, padded to 4 bytes.
        size, real = struct.unpack_from(order + "2I", data, at)
        chunk = data[at + 8:at + 8 + size]
        out.append(chunk if size == real else zlib.decompress(chunk))
        at += 8 + (size + 3 & ~3)
    return b"".join(out)


pattern = re.compile(sys.argv[2], re.I)
index = 0
for folder in folders:
    for entry in files[index:index + folder[3]]:
        path = name_at(folder[0]) + "\\" + name_at(entry[0])
        if pattern.search(path):
            print(path, *entry[2:])
            if len(sys.argv) > 3:
                # Only the file name: a path from an archive must not leave the folder.
                target = os.path.join(sys.argv[3], os.path.basename(name_at(entry[0]).replace("\\", "/")))
                open(target, "wb").write(read(entry))
    index += folder[3]
