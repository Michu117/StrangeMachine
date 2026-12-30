#!/usr/bin/env bash
# Play several steps in a game that waits, and join the picture after each one.
#
#   tools/lab/steps.sh NAME SECONDS STEP [SECONDS STEP ...]
#
# NAME is the folder in out/lab/record of a game that waits for live.sh. SECONDS and STEP are those of
# live.sh. The steps are kept in steps.txt, to play them again without stops, and the pictures are
# joined, brighter, in look.png.
set -euo pipefail
[ $# -ge 3 ] && [ $(($# % 2)) = 1 ] || { sed -n '2,8s/^# \{0,1\}//p' "$0"; exit 2; }
cd "$(dirname "$0")/../.."
out=$PWD/out/lab/record/$1; shift
pictures=()
while [ $# -gt 0 ]; do
  echo "$1 $2" >> "$out/steps.txt"
  pictures+=("$(tools/lab/live.sh "$out" "$1" "$2")")
  shift 2
done
inputs=(); filter=; rows=0
for i in "${!pictures[@]}"; do
  inputs+=(-i "${pictures[i]}")
  filter+="[$i]scale=640:360,eq=gamma=1.5[p$i];"
done
for i in "${!pictures[@]}"; do filter+="[p$i]"; done
filter+="concat=n=${#pictures[@]},tile=3x$(((${#pictures[@]} + 2) / 3))"
ffmpeg -v error -y "${inputs[@]}" -filter_complex "$filter" -frames:v 1 "$out/look.png"
echo "$out/look.png"
