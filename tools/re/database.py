#!/usr/bin/env python3
"""Print a game database (.Gamdb00p, PC and Xbox 360): database.py FILE [CATEGORY]"""
import struct
import sys

HEADER = 28
FLOAT = 2
TEXTS = (3, 4, 5, 6, 8, 10)  # Offsets into the text block. The other types print as numbers.


def load(path):
    """Returns {category: {record: {attribute: [values]}}}."""
    data = open(path, "rb").read()
    order = "<" if data[:4] == b"GADB" else ">"
    text_size = struct.unpack_from(order + "I", data, 8)[0]
    at = HEADER + text_size

    def text(offset):
        if offset >= text_size:
            return hex(offset)
        start = HEADER + offset
        return data[start:data.index(b"\0", start)].decode("latin1")

    def take(count):
        nonlocal at
        values = struct.unpack_from(f"{order}{count}I", data, at)
        at += 4 * count
        return values

    def value(kind, raw):
        if kind == FLOAT:
            return round(struct.unpack(">f", struct.pack(">I", raw))[0], 4)
        return text(raw) if kind in TEXTS else raw

    result = {}
    for _ in range(take(1)[0]):
        name, record_count = take(2)
        records = result.setdefault(text(name), {})
        for _ in range(record_count):
            name, attribute_count = take(2)
            attributes = records.setdefault(text(name), {})
            for _ in range(attribute_count):
                name, kind, _, count = take(4)
                attributes[text(name)] = [value(kind, raw) for raw in take(count)]
    if at != len(data):
        print(f"warning: {len(data) - at} bytes not read", file=sys.stderr)
    return result


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for category, records in load(sys.argv[1]).items():
        if len(sys.argv) > 2 and sys.argv[2] not in category:
            continue
        for record, attributes in records.items():
            print(category, "/", record)
            for name, values in attributes.items():
                print("   ", name, *values)
