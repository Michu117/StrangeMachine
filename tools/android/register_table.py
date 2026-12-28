#!/usr/bin/env python3
"""Rewrite the generated function registration as a table and a loop.

  register_table.py condemned_register.cpp OUTPUT.cpp

The SDK writes one function with a call for each function of the game. The time Clang for ARM64 takes for it grows
with the square of its length: many minutes for ours, at any optimisation level. A table takes about a second.
"""
import pathlib
import re
import sys

CALL = re.compile(r'^\s*registrar->SetFunction\((0x[0-9A-F]+), (\w+)\);\s*$')
source, target = map(pathlib.Path, sys.argv[1:3])
head, entries, tail = [], [], []
for line in source.read_text().splitlines():
    if match := CALL.match(line):
        if tail:
            sys.exit('register_table.py: the calls are not one block, the SDK changed the file')
        entries.append(match.groups())
    elif entries and line.strip():
        tail.append(line)
    elif line.strip():
        head.append(line)
if not entries or tail != ['}'] or not head[-1].startswith('void ') or not head[-1].endswith('{'):
    sys.exit('register_table.py: the SDK changed the file, see its last lines')
rows = '\n'.join(f'    {{{address}, {name}}},' for address, name in entries)
target.parent.mkdir(parents=True, exist_ok=True)
target.write_text('\n'.join(head[:-1]) + f'''

namespace {{
struct Entry {{
  u32 address;
  PPCFunc* function;
}};
const Entry kFunctions[] = {{
{rows}
}};
}}  // namespace

{head[-1]}
  for (const Entry& entry : kFunctions) {{
    registrar->SetFunction(entry.address, entry.function);
  }}
}}
''')
print(f'register_table.py: {len(entries)} functions')
