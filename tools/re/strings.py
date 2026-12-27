#!/usr/bin/env python3
"""Find strings by regular expression and the functions that use them: strings.py PATTERN"""
import re
import sys

from index import FUNCTIONS, REFS, STRINGS

pattern = re.compile(sys.argv[1])
for address, text in STRINGS.items():
    if pattern.search(text):
        users = [f"{name}({len(FUNCTIONS[name])})" for name in sorted(REFS.get(address, ()))[:6]]
        print(hex(address), text[:110], *users)
