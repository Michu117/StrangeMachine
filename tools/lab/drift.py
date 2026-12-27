#!/usr/bin/env python3
"""Compare the speed of the game between lab runs by their sound.

Usage: drift.py REFERENCE_RUN RUN...      (names of folders in out/lab)

Takes 4 seconds of the reference every 3 seconds and finds them in the other run. Prints the offset
in seconds and, in brackets, how alike the sound is, 1 at most. The same offset all along means the
same speed; an offset that grows means that one runs faster. Needs numpy and ffmpeg.
"""
import subprocess
import sys

import numpy as np

RATE = 8000
LENGTH, SEARCH = 4, 3


def load(run):
    command = ["ffmpeg", "-v", "error", "-i", f"out/lab/{run}/audio.wav", "-ac", "1", "-ar", str(RATE), "-f", "f32le", "-"]
    return np.frombuffer(subprocess.run(command, capture_output=True, check=True).stdout, np.float32)


def offset(a, b, second):
    x = a[second * RATE:(second + LENGTH) * RATE]
    y = b[(second - SEARCH) * RATE:(second + LENGTH + SEARCH) * RATE]
    n = len(x) + len(y)
    match = np.fft.irfft(np.fft.rfft(y, n) * np.conj(np.fft.rfft(x, n)), n)[:len(y) - len(x) + 1]
    energy = np.sqrt(np.convolve(y * y, np.ones(len(x)), "valid") * np.sum(x * x)) + 1e-9
    likeness = match / energy
    best = int(np.argmax(likeness))
    return best / RATE - SEARCH, likeness[best]


if len(sys.argv) < 3:
    sys.exit(__doc__)
reference = load(sys.argv[1])
for run in sys.argv[2:]:
    other = load(run)
    seconds = range(8, min(len(reference), len(other)) // RATE - LENGTH - SEARCH, 3)
    print(run, *("%ds:%+.3f(%.2f)" % (s, *offset(reference, other, s)) for s in seconds))
