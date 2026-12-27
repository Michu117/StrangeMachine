#!/usr/bin/env bash
# Run a program in an isolated lab: virtual display, private sound server.
# Nothing appears on the desktop and nothing reaches the real speakers.
#
#   tools/lab/lab.sh [-t SECONDS] [-s SHOT_TIMES] [-k ACTIONS] [-r SIZE] [-o OUTDIR] -- CMD [ARGS...]
#
#   -t  stop after this many seconds (default 30)
#   -s  comma separated seconds at which to take a screenshot (default 5,15,25)
#   -k  actions file: lines of "SECONDS xdotool-arguments", e.g. "8 key Return"
#   -r  screen size (default 1280x720)
#   -o  output folder (default out/lab/<timestamp>)
#
# Writes program.log, audio.wav, shot-*.png and exit-code to the output folder.
set -euo pipefail
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
root=$(cd "$here/../.." && pwd)
secs=30 shots=5,15,25 actions= out= size=${LAB_SIZE:-1280x720}
while getopts t:s:k:r:o:h o; do
  case $o in
    t) secs=$OPTARG ;; s) shots=$OPTARG ;; k) actions=$(realpath "$OPTARG") ;;
    r) size=$OPTARG ;; o) out=$OPTARG ;; *) sed -n '2,14p' "$0"; exit 2 ;;
  esac
done
shift $((OPTIND - 1))
[[ $secs =~ ^[0-9]+$ ]] || { echo "lab: -t takes whole seconds" >&2; exit 2; }
[ $# -gt 0 ] || { sed -n '2,14p' "$0"; exit 2; }
for t in bwrap gamescope pipewire wireplumber pw-record xdotool gamescopectl dbus-run-session; do
  command -v "$t" >/dev/null || { echo "lab: missing $t" >&2; exit 3; }
done
out=${out:-$root/out/lab/$(date +%Y%m%d-%H%M%S)}
mkdir -p "$out"; out=$(realpath "$out")

# /dev/snd and /run/user are hidden, so the real sound server and card are
# unreachable. The PID namespace ends every lab process with the lab.
exec bwrap --die-with-parent --unshare-pid --unshare-ipc \
  --dev-bind / / --proc /proc --tmpfs /dev/snd --tmpfs /run/user \
  --dir /run/user/lab --chmod 0700 /run/user/lab \
  --tmpfs /tmp --perms 1777 --dir /tmp/.X11-unix --bind "$out" "$out" \
  --unsetenv WAYLAND_DISPLAY --unsetenv DISPLAY --unsetenv PULSE_SERVER \
  --unsetenv DBUS_SESSION_BUS_ADDRESS --unsetenv PIPEWIRE_REMOTE \
  --setenv XDG_RUNTIME_DIR /run/user/lab --setenv XDG_CONFIG_HOME /run/user/lab/config \
  --setenv XDG_STATE_HOME /run/user/lab/state \
  --setenv DISABLE_LSFG 1 --setenv DISABLE_LSFGVK 1 --setenv DISABLE_MANGOHUD 1 \
  --setenv LAB_OUT "$out" --setenv LAB_SECS "$secs" --setenv LAB_SIZE "$size" --setenv LAB_SHOTS "$shots" \
  --setenv LAB_ACTIONS "$actions" --setenv LAB_HERE "$here" \
  dbus-run-session --config-file="$here/dbus.conf" -- "$here/session.sh" "$@"
