#!/usr/bin/env bash
# Runs on the lab display: starts the program, takes shots, sends input.
set -u
shot() {
  # Through the compositor: Vulkan windows bypass X, so X tools see nothing.
  gamescopectl screenshot "$LAB_OUT/shot-$1.png"
  for _ in $(seq 100); do [ -s "$LAB_OUT/shot-$1.png" ] && return; sleep 0.1; done
  echo "lab: screenshot at $1 failed"
}
# "hold KEY SECONDS" presses a key for that long, "press BUTTON SECONDS" a mouse button, "pad BUTTON SECONDS" a button of a simulated pad, "turn DX DY SECONDS" moves the mouse evenly; anything else goes to xdotool.
act() {
  if [ "$1" = hold ]; then
    xdotool keydown "$2"; sleep "${3:-0.15}"; xdotool keyup "$2"
  elif [ "$1" = press ]; then
    xdotool mousedown "$2"; sleep "${3:-0.1}"; xdotool mouseup "$2"
  elif [ "$1" = turn ]; then
    local n; n=$(awk "BEGIN{print int(${4:-0.5}*50)}")
    for ((i = 1; i <= n; i++)); do
      xdotool mousemove_relative -- $(($2 * i / n - $2 * (i - 1) / n)) $(($3 * i / n - $3 * (i - 1) / n)); sleep 0.018
    done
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
# LAB_VIDEO="START LENGTH" records picture and sound together to video.mkv.
if [ -n "${LAB_VIDEO:-}" ]; then
  read -r from length <<<"$LAB_VIDEO"
  (sleep "$from"
  timeout -s INT "$length" gst-launch-1.0 -e matroskamux name=mux ! filesink location="$LAB_OUT/video.mkv" \
    pipewiresrc target-object=gamescope do-timestamp=true ! queue max-size-time=0 max-size-bytes=0 max-size-buffers=60 ! \
    videoconvert n-threads=4 ! videorate ! video/x-raw,format=NV12,framerate=60/1 ! \
    nvh264enc preset=hq rc-mode=constqp qp-const=16 ! h264parse ! mux. \
    pulsesrc device=lab_sink.monitor ! queue max-size-time=0 max-size-bytes=0 max-size-buffers=0 ! audioconvert ! flacenc ! mux. \
    >"$LAB_OUT/video.log" 2>&1) &
fi
IFS=, read -ra times <<<"$LAB_SHOTS"
for t in "${times[@]}"; do (sleep "$t"; kill -0 $pid 2>/dev/null && shot "$t") & done
if [ -n "$LAB_ACTIONS" ]; then
  while read -r t args; do
    case $t in ''|\#*) continue ;; esac
    (sleep "$t"; kill -0 $pid 2>/dev/null && act $args) &
  done <"$LAB_ACTIONS"
fi
# LAB_LIVE=SECOND stops the program at that second and then plays it step by step: see live.sh.
if [ -n "${LAB_LIVE:-}" ]; then
  rm -f "$LAB_OUT/live.fifo"; mkfifo "$LAB_OUT/live.fifo"
  (sleep "$LAB_LIVE"; kill -STOP $pid; shot live-0
  while kill -0 $pid 2>/dev/null; do
    read -r id secs steps <"$LAB_OUT/live.fifo" || continue
    kill -CONT $pid
    IFS=';' read -ra list <<<"$steps"
    for step in "${list[@]}"; do
      read -r t args <<<"$step"
      [ -z "$t" ] || (sleep "$t"; act $args) &
    done
    sleep "$secs"; kill -STOP $pid; shot "live-$id"
  done) &
fi
(sleep "$LAB_SECS"; echo "lab: time limit reached" >>"$LAB_OUT/program.log"; kill -CONT $pid; kill -TERM $pid; sleep 4; kill -KILL $pid) 2>/dev/null &
wait $pid
echo $? >"$LAB_OUT/exit-code"
