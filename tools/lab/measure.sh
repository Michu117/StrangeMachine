#!/usr/bin/env bash
# Measure every level on both graphics cards, one run at a time, in about 40 minutes.
#
#   tools/lab/measure.sh OUTDIR PROFILE
#
# PROFILE is a lab profile that went through the main menu once; it is copied, not changed.
# cold: 45 limit, empty caches. fast: no limit, filled caches. warm: 45 limit, filled caches.
# Prints one line per run and keeps the frame logs in OUTDIR. Look at the sheet.png of every
# run before using its numbers, and leave the computer alone meanwhile.
[ $# -eq 2 ] || { sed -n '2,10p' "$0"; exit 2; }
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ "$(cat /sys/class/power_supply/A*/online 2>/dev/null || echo 1)" = 1 ] || { echo "measure.sh: connect the charger first" >&2; exit 1; }
work=$(realpath -m "$1") seed=$(realpath "$2") tag=$(basename "$1")
mkdir -p "$work"
declare -A S=([M01P01]=72 [M04P01]=94 [M05P01]=24 [M06P01]=44)
run(){ # pass level gpu
  local n=$tag-$1-$2-$3 prof=$work/prof-$2-$3 cv= vs=() s=${S[$2]:-14}
  if [ $1 = cold ]; then rm -rf "$prof"; cp -r "$seed" "$prof"; rm -rf "$prof/user/cache/shaders"; mkdir -p "$prof/driver"; fi
  if [ $1 = fast ]; then cv='"MaxFPS" "1000"'; vs=(--gpu.vsync=false); fi
  awk -v d=$((s-14)) '{$1+=d; print}' out/lab/walk.txt > $work/walk-$2.txt
  XDG_CACHE_HOME=$prof/driver __GL_SHADER_DISK_CACHE_PATH=$prof/driver LAB_CVARS=$cv LAB_PROFILE=$prof \
    tools/lab/level.sh $n $2 $((s+20)) $((s)),$((s+6)),$((s+13)),$((s+18)) $work/walk-$2.txt -- \
    --stats.frame_log=$work/$1-$2-$3.frames --gpu.vulkan.device=$3 "${vs[@]}" >/dev/null 2>&1
  local f=out/lab/$n
  echo "$n ac=$(cat /sys/class/power_supply/A*/online) exit=$(cat $f/exit-code) crash=$(grep -ciE 'SIGSEGV|crash report' $f/program.log) maxMB=$(awk '{if($2>m)m=$2}END{print int(m/1024)}' $f/memory.log) | $(python3 tools/lab/frames.py --from $s --to $((s+18)) $work/$1-$2-$3.frames | tail -1)"
}
for l in M03P01 M05P01 M08P01 M03P02 M06P01 M02P01 M045 M07P01 M01P01 M04P01; do for g in 0 1; do run cold $l $g; run fast $l $g; done; done
for l in M03P02 M05P01 M02P01; do for g in 0 1; do run warm $l $g; done; done
echo ALLDONE
