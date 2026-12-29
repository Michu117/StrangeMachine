#!/usr/bin/env python3
"""Brightness of the left, right and lower rim of pictures, to find the white flash of the last fight: rim.py FOLDER..."""
import glob
import re
import subprocess
import sys

import numpy as np

for folder in sys.argv[1:]:
    row = []
    for shot in sorted(glob.glob(folder + "/shot-*.png"), key=lambda f: float(re.findall(r"shot-([\d.]+)\.png", f)[0])):
        raw = subprocess.run(["ffmpeg", "-v", "error", "-i", shot, "-vf", "scale=320:180", "-f", "rawvideo", "-pix_fmt", "gray", "-"],
                             capture_output=True).stdout
        p = np.frombuffer(raw, np.uint8).reshape(180, 320)
        row.append(np.mean([p[100:, :10].mean(), p[100:, -10:].mean(), p[-6:].mean()]))
    print(f"{folder.split('/')[-1]:8}", " ".join(f"{v:4.0f}" for v in row))
