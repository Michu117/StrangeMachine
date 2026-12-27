#!/usr/bin/env python3
"""Check Condemned checkpoint.sav files. Only reads them.

Usage: check_save.py FILE...

Layout, all big endian: a page count, then pages of a CRC-32 and 65524 bytes. The pages
join into a stream of zlib blocks, each after its length. Inside, every saved object starts
with the position of its end, a position inside it, and its class name.
"""
import struct
import sys
import zlib

PAGE = 65524


def decode(data):
    count, = struct.unpack_from(">I", data)
    stream = b""
    for i in range(count):
        page = data[4 + i * (PAGE + 4):4 + (i + 1) * (PAGE + 4)]
        if zlib.crc32(page[4:]) != struct.unpack_from(">I", page)[0]:
            raise ValueError(f"wrong checksum in page {i}")
        stream += page[4:]
    pos, blocks = 0, []
    while pos + 4 <= len(stream):
        size, = struct.unpack_from(">I", stream, pos)
        if not size:
            break
        blocks.append(zlib.decompress(stream[pos + 4:pos + 4 + size]))
        pos += 4 + size
    return b"".join(blocks)


def record(raw, pos):
    """The end and class name of the object at pos, or None."""
    if pos + 10 > len(raw):
        return None
    end, inner, length = struct.unpack_from(">IIH", raw, pos)
    name = raw[pos + 10:pos + 10 + length]
    if not pos < inner <= end <= len(raw) or not 1 < length < 64 or not name.isascii() or not name.isalnum():
        return None
    return end, name.decode()


def check(raw):
    """The number of objects, or an error. The list ends with 0xFFFFFFFF."""
    limit = 1 << 17
    for start in range(limit):
        # The first object is the first place from which a long chain can be followed.
        pos, count = start, 0
        while (found := record(raw, pos)):
            pos, count = found[0], count + 1
        if count >= 3:
            ok = raw[pos:pos + 4] == b"\xff" * 4
            return count, None if ok else f"broken after {count} objects, at {pos:#x}"
    return 0, "no objects found"


bad = 0
for path in sys.argv[1:]:
    try:
        count, error = check(decode(open(path, "rb").read()))
    except (ValueError, zlib.error, struct.error) as e:
        count, error = 0, str(e)
    bad += error is not None
    print(f"{path}: {error or f'good, {count} objects'}")
sys.exit(bad > 0)
