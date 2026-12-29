#!/usr/bin/env bash
# Turn the camera in the last fight (or in SAVE) in the silent lab, on a copy of the save: fight-turn.sh NAME [APP_SETTINGS...]
#
# Writes out/lab/turn/NAME.png, pictures during the turn (SHOTS). STEP is the speed of the mouse; STICK=rright or rslow turns with a
# simulated pad instead, one such run at a time. Other runs with different names can overlap.
set -eu
cd "$(dirname "$0")/../.."
name=$1; shift
root=$PWD out=$PWD/out/lab/turn/$name
save=${SAVE:-2026_12_27_5_38_4}
source=$(echo user/user/B13EBABEBABEBABE/*/00000001/"$save")
folder=$out/user/${source#user/user/}
rm -rf "$out"; mkdir -p "$(dirname "$folder")"
cp -r user/user/534507D2 "$out/user/"; cp -r "$source" "$folder"
{
  printf '%s\n' '5 hold Return 0.2' '8 hold Return 0.2' '11 hold Return 0.2' '14 hold Return 0.2' \
    '19 hold w 0.15' '21 hold Return 0.2'
  [ -z "${STICK:-}" ] || echo "38 pad $STICK 12"
  [ -n "${STICK:-}" ] || for i in $(seq 0 59); do echo "$(awk "BEGIN{print 38+$i*0.2}") mousemove_relative -- ${STEP:-90} 0"; done
} >"$out/actions"
tools/lab/lab.sh -t 52 -s "${SHOTS:-37,39,40.5,42,43.5,45,46.5,48}" -k "$out/actions" -o "$out" -- \
  out/build/linux-amd64/Release/condemned "--title.game_root=$root/game" --launcher.show=false \
  "--app.user_root=$out/user" "$@" >/dev/null 2>&1 || true
rm -rf "$out/user"
find "$out" -name 'shot-*.png' | sort -V | sed "s/.*/file '&'/" >"$out/shots.txt"
ffmpeg -v error -y -f concat -safe 0 -i "$out/shots.txt" -vf "scale=640:360,tile=4x3" -frames:v 1 "$out.png"
