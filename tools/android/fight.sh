#!/usr/bin/env bash
# Measure a saved game on the phone, muted, on a test profile that holds only that save.
#
#   tools/android/fight.sh NAME SECONDS ["VARIABLE" "VALUE"]... [-- APP_SETTINGS...]
#
# The variables go to the autoexec.cfg of the game. SAVE picks the save, by default the last fight.
# Writes out/android/fight/NAME.frames and NAME.png, and prints the frame rate and the GPU cycles of a frame.
set -eu
cd "$(dirname "$0")/../.."
name=$1 secs=$2; shift 2
save=${SAVE:-2026_12_27_5_38_4}
phone=tools/android/phone.sh
files=/storage/emulated/0/Android/data/io.github.michu117.strangemachine/files/condemned
work=out/android/fight; mkdir -p "$work"
$phone stop
adb logcat -c >/dev/null 2>&1 || true
source=$(echo user/user/B13EBABEBABEBABE/*/00000001/"$save")
folder=$files/test/fight/${source#user/user/}
if ! adb shell "[ -d '$folder' ]"; then
  adb shell "rm -rf '$files/test/fight'; mkdir -p '$(dirname "$folder")'"
  adb push user/user/534507D2 "$files/test/fight/" >/dev/null 2>&1
  adb push "$source" "$(dirname "$folder")/" >/dev/null 2>&1
fi
cp game/autoexec.cfg "$work/autoexec.cfg"
while [ $# -gt 0 ] && [ "$1" != -- ]; do
  printf '\r\n"%s" "%s"\r\n' "$1" "$2" >>"$work/autoexec.cfg"; shift 2
done
[ "${1:-}" != -- ] || shift
adb shell mkdir -p "$files/test/overlay"
adb push "$work/autoexec.cfg" "$files/test/overlay/" >/dev/null
adb shell rm -f "$files/test/frames.txt"
$phone start --launcher.show=false --apu.mute=true "--app.user_root=$files/test/fight" \
  "--app.cache_root=$files/user/cache" "--title.game_vfs_overlay=$files/test/overlay" \
  "--stats.frame_log=$files/test/frames.txt" "$@" >/dev/null
sleep 8
for _ in 1 2 3 4 5 6 7; do $phone tap 1170 540; sleep 1.5; done  # Nothing in the main menu is there.
[ -z "${LOOK:-}" ] || $phone shot "$work/$name-menu.png"
$phone tap 640 425   # Continue Game, if the title is gone.
# The clock falls with heat, so the cost is counted in GPU cycles for each frame, from the last 10 s.
sleep $((secs - 10))
adb shell 'for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  echo $(cat /sys/kernel/gpu/gpu_busy /sys/kernel/gpu/gpu_clock); sleep 0.45; done' >"$work/$name.gpu"
$phone shot "$work/$name.png"
adb pull "$files/test/frames.txt" "$work/$name.frames" >/dev/null 2>&1 || true
[ -n "${KEEP:-}" ] || $phone stop
tools/android/play_fps.py "$work/$name.frames"
