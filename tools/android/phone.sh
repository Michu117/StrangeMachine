#!/usr/bin/env bash
# Install, start and remove the test app on the phone. It changes no setting of the phone.
#
#   tools/android/phone.sh install            install or update the app, its data stays
#   tools/android/phone.sh game FOLDER        copy the files of the disc into the folder of the app
#   tools/android/phone.sh start [ARG...]     start it, with arguments of the program
#   tools/android/phone.sh stop
#   tools/android/phone.sh shot FILE.png      picture of the screen, only while our app is in front
#   tools/android/phone.sh log                the last log of the app
#   tools/android/phone.sh remove             uninstall: Android deletes all data of the app
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
app=io.github.michu117.strangemachine
files=/storage/emulated/0/Android/data/$app/files
case "${1:-}" in
  install) adb install --user 0 -r out/android/build/condemned-test/Release/condemned-test.apk ;;
  game)
    adb shell mkdir -p "$files/condemned/game"
    adb push --sync "$2/." "$files/condemned/game/"
    adb shell chmod -R 777 "$files/condemned" ;;
  start)
    shift
    args=()
    [ $# -eq 0 ] || args=(--esa args "$(IFS=,; echo "$*")")
    adb shell am start --user 0 -n "$app/dev.rexglue.app.ReXActivity" "${args[@]}" ;;
  stop) adb shell am force-stop --user 0 "$app" ;;
  shot)
    # The phone is somebody's daily phone: never take a picture of anything but our app.
    adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|ResumedActivity' | grep -q "$app" ||
      { echo "phone.sh: our app is not in front" >&2; exit 1; }
    adb exec-out screencap -p >"$2" ;;
  log) adb shell "ls -t $files/condemned/logs/*.log | head -1 | xargs cat" ;;
  remove) adb uninstall --user 0 "$app" ;;
  *) sed -n '2,11p' "$0"; exit 2 ;;
esac
