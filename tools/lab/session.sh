#!/usr/bin/env bash
# Runs inside the lab sandbox: sound server, recorder, then the display.
set -u
log=$LAB_OUT/lab.log
mkdir -p "$XDG_CONFIG_HOME/pipewire/pipewire.conf.d" "$XDG_CONFIG_HOME/wireplumber/wireplumber.conf.d" "$XDG_STATE_HOME"
cat > "$XDG_CONFIG_HOME/pipewire/pipewire.conf.d/lab.conf" <<'C'
context.objects = [
  { factory = adapter
    args = { factory.name = support.null-audio-sink node.name = lab_sink
             media.class = Audio/Sink audio.position = [ FL FR ]
             monitor.channel-volumes = true } }
]
C
cat > "$XDG_CONFIG_HOME/wireplumber/wireplumber.conf.d/lab.conf" <<'C'
wireplumber.profiles = {
  main = { hardware.audio = disabled hardware.bluetooth = disabled hardware.video-capture = disabled }
}
C
pipewire >>"$log" 2>&1 &
for _ in $(seq 50); do [ -S "$XDG_RUNTIME_DIR/pipewire-0" ] && break; sleep 0.1; done
wireplumber >>"$log" 2>&1 &
command -v pipewire-pulse >/dev/null && { pipewire-pulse >>"$log" 2>&1 & }
sleep 1.5
pw-record --rate 48000 --channels 2 -P '{ stream.capture.sink = true target.object = lab_sink }' \
  "$LAB_OUT/audio.wav" >>"$log" 2>&1 &
rec=$!
timeout -k 5 $((LAB_SECS + 15)) gamescope --backend headless -W "${LAB_SIZE%x*}" -H "${LAB_SIZE#*x}" -w "${LAB_SIZE%x*}" -h "${LAB_SIZE#*x}" -r 60 -- \
  "$LAB_HERE/client.sh" "$@" >>"$log" 2>&1
kill -INT "$rec" 2>/dev/null; wait "$rec" 2>/dev/null
echo "lab: output in $LAB_OUT (program exit $(cat "$LAB_OUT/exit-code" 2>/dev/null || echo unknown))"
