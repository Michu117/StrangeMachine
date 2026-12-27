#!/usr/bin/env python3
"""Draw the logo of Strange Machine: a gear with an eye and a broken tooth on a nailed red notice.

    tools/package/make_logo.py > tools/package/condemned.svg

Original art, drawn from numbers. It must stay readable at 32 pixels.
"""
import math

RED, DARK, BONE = "#a01e12", "#5c0f0a", "#f1ead6"
TEETH, BROKEN = 9, 1  # An odd number of teeth, and one of them snapped off.
ROOT, TIP = 128, 172


def point(radius, turn, cx=256, cy=256):
    angle = 2 * math.pi * turn - math.pi / 2
    return f"{cx + radius * math.cos(angle):.1f} {cy + radius * math.sin(angle):.1f}"


def gear():
    parts = []
    for i in range(TEETH):
        at = lambda offset: (i + offset) / TEETH
        if i == BROKEN:
            # A jagged stump in place of the tooth.
            tooth = [(ROOT, -.27), (145, -.20), (134, -.07), (150, .04), (137, .13), (ROOT, .27)]
        else:
            tooth = [(ROOT, -.27), (TIP, -.18), (TIP, .18), (ROOT, .27)]
        parts += [point(radius, at(offset)) for radius, offset in tooth]
        parts.append(f"A {ROOT} {ROOT} 0 0 1 {point(ROOT, at(1 - .27))}")
    text = "M " + parts[0]
    for part in parts[1:]:
        text += " " + (part if part[0] == "A" else "L " + part)
    return text + " Z"


nails = "".join(f'<circle cx="{x}" cy="{y}" r="13" fill="{DARK}"/><circle cx="{x - 3}" cy="{y - 4}" r="5" '
                f'fill="#c9b9a0"/>' for x in (76, 436) for y in (76, 436))
print(f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">
  <title>Strange Machine</title>
  <defs>
    <radialGradient id="light" cx=".62" cy=".3" r=".85">
      <stop offset="0" stop-color="#c62a18"/><stop offset=".55" stop-color="{RED}"/><stop offset="1" stop-color="#6d130c"/>
    </radialGradient>
  </defs>
  <g transform="rotate(-3 256 256)">
    <rect x="36" y="36" width="440" height="440" rx="10" fill="url(#light)"/>
    <rect x="54" y="54" width="404" height="404" rx="3" fill="none" stroke="{BONE}" stroke-width="8"/>
    {nails}
    <path d="{gear()}" fill="{BONE}"/>
    <path d="M 158 256 Q 256 146 354 256 Q 256 366 158 256 Z" fill="{DARK}"/>
    <circle cx="256" cy="256" r="47" fill="{BONE}"/>
    <path d="M 256 217 a 21 21 0 0 1 11 39 l 8 36 h -38 l 8 -36 a 21 21 0 0 1 11 -39 Z" fill="{DARK}"/>
  </g>
</svg>''')
