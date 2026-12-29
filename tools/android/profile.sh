#!/usr/bin/env bash
# Start the app on a test profile, never the player's: a copy of the saved games of this computer in
# files/condemned/test/user on the phone. Stops at the main menu of the game. Muted.
set -eu
cd "$(dirname "$0")/../.."
phone=tools/android/phone.sh
files=/storage/emulated/0/Android/data/io.github.michu117.strangemachine/files/condemned
$phone stop
if [ "${1:-}" = copy ]; then
  adb shell rm -rf "$files/test/user"
  adb shell mkdir -p "$files/test/user"
  for part in B13EBABEBABEBABE 534507D2 achievements; do
    adb push "user/user/$part" "$files/test/user/" >/dev/null 2>&1
  done
fi
$phone start --launcher.show=false --apu.mute=true "--app.user_root=$files/test/user" "--app.cache_root=$files/user/cache" >/dev/null
sleep 9
for _ in 1 2 3; do $phone tap 1170 540; sleep 2.5; done
sleep 5
$phone tap 1170 540
sleep 4
