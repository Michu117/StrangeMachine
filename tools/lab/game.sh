#!/usr/bin/env bash
# Run the game in the lab.
#
#   tools/lab/game.sh NAME SECONDS SHOT_TIMES [ACTIONS_FILE] [-- GAME_SETTINGS...]
#
# Saves and shader caches live in out/lab/profile, or in LAB_PROFILE if set.
# Give each run its own LAB_PROFILE when runs overlap.
# Writes out/lab/NAME, with a contact sheet of the shots in sheet.png.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
root=$PWD
[ $# -ge 3 ] || { sed -n '2,8p' "$0"; exit 2; }
name=$1 secs=$2 shots=$3; shift 3
actions=
if [ $# -gt 0 ] && [ "$1" != -- ]; then actions=$1; shift; fi
[ "${1:-}" != -- ] || shift
out=$root/out/lab/$name
[ ! -e "$out" ] || { echo "game.sh: $out exists, pick another name" >&2; exit 1; }
profile=${LAB_PROFILE:-$root/out/lab/profile}
mkdir -p "$profile"
opts=(-t "$secs" -s "$shots" -o "$out")
[ -z "$actions" ] || opts+=(-k "$actions")
"$root/tools/lab/lab.sh" "${opts[@]}" -- "$root/out/build/linux-amd64/Release/condemned" \
  --title.game_root="$root/game" --app.root="$profile" --kernel.headless=true \
  --hid.mnk_mode=true --launcher.show=false "$@"
grep -E 'exception:|unhandled| E ' "$out/program.log" | cut -c1-200 | head || true
n=$(find "$out" -name 'shot-*.png' | wc -l)
[ "$n" -eq 0 ] || find "$out" -name 'shot-*.png' | sort -V | sed "s/.*/file '&'/" >"$out/shots.txt"
[ "$n" -eq 0 ] || ffmpeg -v error -y -f concat -safe 0 -i "$out/shots.txt" \
  -vf "scale=480:-1,tile=3x$(((n + 2) / 3))" -frames:v 1 "$out/sheet.png"
