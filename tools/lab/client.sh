#!/usr/bin/env bash
# Runs on the lab display: starts the program, takes shots, sends input.
set -u
shot() {
  # Through the compositor: Vulkan windows bypass X, so X tools see nothing.
  gamescopectl screenshot "$LAB_OUT/shot-$1.png"
  for _ in $(seq 100); do [ -s "$LAB_OUT/shot-$1.png" ] && return; sleep 0.1; done
  echo "lab: screenshot at $1 failed"
}
"$@" >"$LAB_OUT/program.log" 2>&1 &
pid=$!
IFS=, read -ra times <<<"$LAB_SHOTS"
for t in "${times[@]}"; do (sleep "$t"; kill -0 $pid 2>/dev/null && shot "$t") & done
if [ -n "$LAB_ACTIONS" ]; then
  while read -r t args; do
    case $t in ''|\#*) continue ;; esac
    # shellcheck disable=SC2086
    (sleep "$t"; kill -0 $pid 2>/dev/null && xdotool $args) &
  done <"$LAB_ACTIONS"
fi
(sleep "$LAB_SECS"; echo "lab: time limit reached" >>"$LAB_OUT/program.log"; kill -TERM $pid; sleep 4; kill -KILL $pid) 2>/dev/null &
wait $pid
echo $? >"$LAB_OUT/exit-code"
