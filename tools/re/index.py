"""Index of the recompiled game: functions, strings, references and calls.

Import it from the other scripts, or run it to build the index. It reads generated/default and
out/re/image.bin (see docs/reverse-engineering.md) and keeps its result in out/re/index.pkl, which
holds game data and must never be committed.
"""
import collections
import glob
import os
import pickle
import re
import struct

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "out", "re")
BASE = 0x82000000

IMAGE = open(os.path.join(OUT, "image.bin"), "rb").read()


def string_at(address):
    """The text at an address, or None."""
    offset = address - BASE
    if not 0 <= offset < len(IMAGE):
        return None
    text = IMAGE[offset:IMAGE.find(b"\0", offset)]
    return text.decode() if 2 < len(text) < 200 and all(32 <= c < 127 for c in text) else None


def float_at(address):
    return struct.unpack_from(">f", IMAGE, address - BASE)[0]


def references(body):
    """Yields (instruction index, address) for the constant addresses in a function."""
    high = {}
    for i, text in enumerate(body):
        if m := re.match(r"lis (r\d+),(-?\d+)$", text):
            high[m[1]] = (int(m[2]) & 0xFFFF) << 16
        elif (m := re.match(r"addi (r\d+),(r\d+),(-?\d+)$", text)) and m[2] in high:
            yield i, (high[m[2]] + int(m[3])) & 0xFFFFFFFF
        elif (m := re.match(r"(?:lwz|lfs|lfd|stw|stfs|lbz|stb) \w+,(-?\d+)\((r\d+)\)$", text)) and m[2] in high:
            yield i, (high[m[2]] + int(m[1])) & 0xFFFFFFFF


def build():
    functions = {}
    for path in glob.glob(os.path.join(ROOT, "generated", "default", "condemned_recomp.*.cpp")):
        current = None
        for line in open(path):
            if m := re.match(r"DEFINE_REX_FUNC\((\w+)\)", line):
                current = functions[m[1]] = []
            elif current is not None and line.startswith(("\t// ", "loc_")):
                current.append(line.strip().replace("// ", ""))
    strings = {BASE + m.start(): m[0].decode() for m in re.finditer(rb"[ -~]{3,200}(?=\0)", IMAGE)}
    refs = collections.defaultdict(set)
    calls = collections.defaultdict(set)
    for name, body in functions.items():
        for _, address in references(body):
            refs[address].add(name)
        for text in body:
            if m := re.match(r"bl? 0x(\w+)$", text):
                calls["sub_" + m[1].upper()].add(name)
    return functions, strings, refs, calls


_path = os.path.join(OUT, "index.pkl")
if os.path.exists(_path):
    FUNCTIONS, STRINGS, REFS, CALLERS = pickle.load(open(_path, "rb"))
else:
    FUNCTIONS, STRINGS, REFS, CALLERS = build()
    pickle.dump((FUNCTIONS, STRINGS, REFS, CALLERS), open(_path, "wb"))

if __name__ == "__main__":
    print(len(FUNCTIONS), "functions,", len(STRINGS), "strings")
