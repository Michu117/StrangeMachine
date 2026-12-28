#!/usr/bin/env bash
# Press touch buttons in the running level and take a picture during each: actions.sh NAME X,Y ...
# A picture is taken DELAY seconds (0.25) after the finger goes down, which holds for 0.6 seconds.
# Writes out/android/actions-NAME.png with a picture for each button, in order.
set -eu
cd "$(dirname "$0")/../.."
name=$1; shift
out=out/android/actions; rm -rf "$out"; mkdir -p "$out"
adb shell dumpsys activity activities | grep -m1 topResumedActivity | grep -q strangemachine ||
  { echo "the app is not in front"; exit 1; }
n=0
for point in "$@"; do
  x=${point%,*} y=${point#*,}
  adb shell "input motionevent DOWN $x $y; sleep 0.6; input motionevent UP $x $y" &
  sleep "${DELAY:-0.25}"
  adb exec-out screencap -p >"$out/$(printf %02d $n).png"
  wait; sleep 1.2
  n=$((n + 1))
done
ffmpeg -v error -y -pattern_type glob -i "$out/*.png" -vf "scale=800:-1,tile=2x$(((n + 1) / 2))" -frames:v 1 "out/android/actions-$name.png"
