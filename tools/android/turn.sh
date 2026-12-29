#!/usr/bin/env bash
# Turn the camera of the running game with a slow swipe and take pictures during it: turn.sh NAME
set -eu
cd "$(dirname "$0")/../.."
out=out/android/turn; mkdir -p "$out"
tools/android/phone.sh shot "$out/$1-0.png"
adb shell input swipe 1300 420 700 420 3500 &
for i in 1 2 3; do sleep 0.3; tools/android/phone.sh shot "$out/$1-$i.png"; done
wait
ffmpeg -v error -y -i "$out/$1-%d.png" -vf "scale=1000:-1,tile=2x2" -frames:v 1 "$out/$1.png"
