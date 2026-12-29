#!/usr/bin/env python3
"""A simulated Xbox Series pad for the lab. Reads "BUTTON SECONDS" lines from a FIFO: pad.py FIFO

Buttons: a b x y lb rb back start up down left right, lup ldown lleft lright for the left stick, and
rleft rright rslow for the right one.
The whole computer sees this pad while it exists, so other programs that read pads can react to it.
Needs python-evdev and write access to /dev/uinput.
"""
import sys
import threading
import time

from evdev import AbsInfo, UInput, ecodes as e

KEYS = {"a": e.BTN_SOUTH, "b": e.BTN_EAST, "x": e.BTN_NORTH, "y": e.BTN_WEST, "lb": e.BTN_TL,
        "rb": e.BTN_TR, "back": e.BTN_SELECT, "start": e.BTN_START}
AXES = {"up": (e.ABS_HAT0Y, -1), "down": (e.ABS_HAT0Y, 1), "left": (e.ABS_HAT0X, -1),
        "right": (e.ABS_HAT0X, 1), "lup": (e.ABS_Y, -32768), "ldown": (e.ABS_Y, 32767),
        "lleft": (e.ABS_X, -32768), "lright": (e.ABS_X, 32767),
        "rleft": (e.ABS_RX, -32768), "rright": (e.ABS_RX, 32767), "rslow": (e.ABS_RX, 18000)}
STICK = AbsInfo(0, -32768, 32767, 16, 128, 0)
TRIGGER = AbsInfo(0, 0, 1023, 0, 0, 0)
HAT = AbsInfo(0, -1, 1, 0, 0, 0)
CAPABILITIES = {
    e.EV_KEY: [*KEYS.values(), e.BTN_MODE, e.BTN_THUMBL, e.BTN_THUMBR],
    e.EV_ABS: [(e.ABS_X, STICK), (e.ABS_Y, STICK), (e.ABS_RX, STICK), (e.ABS_RY, STICK),
               (e.ABS_Z, TRIGGER), (e.ABS_RZ, TRIGGER), (e.ABS_HAT0X, HAT), (e.ABS_HAT0Y, HAT)]}

pad = UInput(CAPABILITIES, name="Xbox Series X Controller (lab)", vendor=0x045E, product=0x0B12,
             version=0x0507, bustype=e.BUS_USB)


def press(button, seconds):
    kind, code, value = (e.EV_KEY, KEYS[button], 1) if button in KEYS else (e.EV_ABS, *AXES[button])
    for v in (value, 0):
        pad.write(kind, code, v)
        pad.syn()
        time.sleep(seconds if v else 0)


while True:
    with open(sys.argv[1]) as fifo:
        for line in fifo:
            button, seconds = line.split()
            threading.Thread(target=press, args=(button, float(seconds))).start()
