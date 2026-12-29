#!/usr/bin/env bash
# Play a lab run step by step. Start the run with LAB_LIVE=SECOND, which stops the program at that second.
#
#   tools/lab/live.sh OUTDIR SECONDS "0 hold w 1; 0.5 press 1 0.2; 0.8 mousemove_relative -- 200 0"
#
# The program goes on for SECONDS while the actions are sent, each at its second, and stops again.
# Prints the picture taken then. thaw.py cuts the stopped parts out of a recording.
set -euo pipefail
out=$1 secs=$2 steps=${3:-}
[ -p "$out/live.fifo" ] || { echo "live.sh: nothing runs in $out" >&2; exit 1; }
id=$(date +%s%N)
timeout 10 bash -c 'echo "$1" >"$2"' _ "$id $secs $steps" "$out/live.fifo"
for _ in $(seq $((${secs%.*} * 10 + 80))); do [ -s "$out/shot-live-$id.png" ] && break; sleep 0.1; done
sleep 0.3; echo "$out/shot-live-$id.png"
