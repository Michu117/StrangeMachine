#!/usr/bin/env python3
"""Print functions with their constants resolved and their callers: function.py sub_ADDRESS..."""
import sys

from index import CALLERS, FUNCTIONS, float_at, references, string_at

for name in sys.argv[1:]:
    body = FUNCTIONS[name]
    notes = dict(references(body))
    print(f"== {name}, {len(body)} lines, callers: {sorted(CALLERS.get(name, ()))[:12]}")
    for i, text in enumerate(body):
        note = ""
        if i in notes:
            note = f"  ; {notes[i]:#x}"
            if text.startswith("lfs") and notes[i] < 0x82200000:
                note += f" = {float_at(notes[i]):g}"
            elif string := string_at(notes[i]):
                note += f' "{string}"'
        print(f"{text}{note}")
