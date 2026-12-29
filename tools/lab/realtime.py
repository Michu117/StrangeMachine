#!/usr/bin/env python3
"""Turn the steps of a live.sh session into one list of actions for record.sh, to play them again without stops.

    realtime.py START_SECOND SECONDS "ACTIONS" [SECONDS "ACTIONS"]... > actions
"""
import sys

t, steps = float(sys.argv[1]), sys.argv[2:]
for seconds, actions in zip(steps[::2], steps[1::2]):
    for action in actions.split(";"):
        action = action.split(None, 1)
        if action:
            print(f"{t + float(action[0]):.2f} {action[1].strip()}")
    t += float(seconds)
