#!/usr/bin/env bash
# Runs on the lab display: starts the program, takes shots, sends input.
set -u
shot() {
  # Through the compositor: Vulkan windows bypass X, so X tools see nothing.
  gamescopectl screenshot "$LAB_OUT/shot-$1.png"
  for _ in $(seq 100); do [ -s "$LAB_OUT/shot-$1.png" ] && return; sleep 0.1; done
  echo "lab: screenshot at $1 failed"
}
# "hold KEY SECONDS" presses a key for that long, "press BUTTON SECONDS" a mouse button, "pad BUTTON SECONDS" a button of a simulated pad; anything else goes to xdotool.
act() {
  if [ "$1" = hold ]; then
    xdotool keydown "$2"; sleep "${3:-0.15}"; xdotool keyup "$2"
  elif [ "$1" = press ]; then
    xdotool mousedown "$2"; sleep "${3:-0.1}"; xdotool mouseup "$2"
  elif [ "$1" = pad ]; then
    echo "$2 ${3:-0.12}" >"$LAB_OUT/pad.fifo"
  else
    xdotool "$@"
  fi
}
if [ -n "$LAB_ACTIONS" ] && grep -qE '^[0-9.]+ pad ' "$LAB_ACTIONS"; then
  rm -f "$LAB_OUT/pad.fifo"; mkfifo "$LAB_OUT/pad.fifo"
  "$LAB_HERE/pad.py" "$LAB_OUT/pad.fifo" 2>>"$LAB_OUT/lab.log" &
  sleep 1  # The program finds the pad when it starts.
fi
"$@" >"$LAB_OUT/program.log" 2>&1 &
pid=$!
(while kill -0 $pid 2>/dev/null; do
  echo "$(date +%s) $(awk '/VmRSS/ {print $2}' /proc/$pid/status 2>/dev/null)"; sleep 5
done >"$LAB_OUT/memory.log") &
IFS=, read -ra times <<<"$LAB_SHOTS"
for t in "${times[@]}"; do (sleep "$t"; kill -0 $pid 2>/dev/null && shot "$t") & done
if [ -n "$LAB_ACTIONS" ]; then
  while read -r t args; do
    case $t in ''|\#*) continue ;; esac
    (sleep "$t"; kill -0 $pid 2>/dev/null && act $args) &
  done <"$LAB_ACTIONS"
fi
(sleep "$LAB_SECS"; echo "lab: time limit reached" >>"$LAB_OUT/program.log"; kill -TERM $pid; sleep 4; kill -KILL $pid) 2>/dev/null &
wait $pid
echo $? >"$LAB_OUT/exit-code"
