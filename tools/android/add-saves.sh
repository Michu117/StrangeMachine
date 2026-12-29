#!/usr/bin/env bash
# Add the saved games of this computer to the player's list on the phone, to test levels there. It never replaces or
# removes a file on the phone.
#
#   tools/android/add-saves.sh [PROFILE]        PROFILE: a user folder, by default user/user
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
from=${1:-user/user}/B13EBABEBABEBABE/534507D2
to=/storage/emulated/0/Android/data/io.github.michu117.strangemachine/files/condemned/user/B13EBABEBABEBABE/534507D2
adb shell "[ -d $to/00000001 ]" || { echo "add-saves.sh: save once in the game on the phone first" >&2; exit 1; }
for header in "$from"/Headers/00000001/*.header; do
  name=$(basename "$header" .header) title=$(strings -eb -n4 "$header" | head -1)
  if adb shell "[ -e $to/00000001/$name ] || [ -e $to/Headers/00000001/$name.header ]" </dev/null; then
    echo "already there: $title"; continue
  fi
  python3 tools/check_save.py "$from/00000001/$name/checkpoint.sav" >/dev/null
  adb shell mkdir "$to/00000001/$name" </dev/null
  adb push "$from/00000001/$name/checkpoint.sav" "$to/00000001/$name/" >/dev/null 2>&1 </dev/null
  adb push "$header" "$to/Headers/00000001/" >/dev/null 2>&1 </dev/null # Last: the game lists the headers.
  adb shell chmod -R 777 "$to/00000001/$name" "$to/Headers/00000001/$name.header" </dev/null
  want=$(sha256sum <"$from/00000001/$name/checkpoint.sav") got=$(adb shell sha256sum "$to/00000001/$name/checkpoint.sav" </dev/null)
  [ "${want%% *}" = "${got%% *}" ] || { echo "add-saves.sh: $name differs on the phone" >&2; exit 1; }
  echo "added: $title"
done
