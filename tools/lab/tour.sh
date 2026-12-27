#!/usr/bin/env bash
# Load chapters one after another through the menus and record the memory by kind, to find leaks.
#
#   tools/lab/tour.sh NAME PROFILE ROUNDS CHAPTER...     (CHAPTER: position in Load Chapter, from 1)
#
# PROFILE is a lab profile with those chapters unlocked; it is copied, not changed. Each load takes
# 32 s. Prints the memory of the same chapter in every round: growth from round to round is a leak,
# growth only in the first round is a cache. Look at the screenshots: one per load must show a level.
[ $# -ge 4 ] || { sed -n '2,9p' "$0"; exit 2; }
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
name=$1 seed=$(realpath "$2") rounds=$3; shift 3
work=$PWD/out/lab/tour-$name; rm -rf "$work"; mkdir -p "$work/profile"; cp -r "$seed/user" "$work/profile/"
t=14 shots= actions=$work/actions.txt
at(){ awk -v t=$t -v d=$1 -v k=$2 'BEGIN{print t+d, "hold", k, 0.12}' >>"$actions"; }
for ((r = 1; r <= rounds; r++)); do for c in "$@"; do
  at 0 Escape; at 1.2 w; at 2.2 Return; at 3.7 Return
  for d in 9.5 10 10.5 11; do at $d Down; done; at 12 Return
  for ((i = 1; i < c; i++)); do at $(awk -v i=$i 'BEGIN{print 13.5+i*0.5}') Down; done; at 19 Return
  t=$((t + 32)); shots+=$((t - 1)),
  echo "$((t - 1)) $r $c" >>"$work/loads.txt"
done; done
LAB_PROFILE=$work/profile tools/lab/level.sh tour-run-$name M03P01 $((t + 2)) ${shots%,} "$actions" -- \
  --gpu.vulkan.device=${GPU:-1} >/dev/null 2>&1 &
lab=$!
# The game of this run, and not of another tour: it has our profile in its command line or folder.
while kill -0 $lab 2>/dev/null; do
  for p in $(pgrep -x condemned); do
    tr '\0' ' ' </proc/$p/cmdline | grep -q "$work/" && break 2
  done; sleep 0.5
done
python3 tools/lab/memory.py $p 4 >"$work/memory.txt" & wait $lab; wait
echo "exit $(cat out/lab/tour-run-$name/exit-code) crash $(grep -ciE 'SIGSEGV|crash report' out/lab/tour-run-$name/program.log)"
awk 'FNR==NR{if($1~/^[0-9]+$/){s[++n]=$1;l[n]=$0}else if($1=="second")print "round chapter",$0;next}
  {for(i=1;i<=n&&s[i]<=$1;i++);print $2,$3,l[i-1]}' "$work/memory.txt" "$work/loads.txt"
