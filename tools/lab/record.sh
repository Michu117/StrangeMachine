#!/usr/bin/env bash
# Record picture and sound of the game in the silent lab, 1920x1080 at 60 FPS, from a saved game or a new game.
#
#   tools/lab/record.sh NAME SAVE START LENGTH [ACTIONS_FILE] [-- GAME OPTIONS...]
#
# SAVE is a folder name in user/user/.../00000001, or "new" for New Game. It works on copies.
# START counts from the start of the program: a save is on screen after about 26 seconds.
# ACTIONS_FILE has lines like those of lab.sh, also counted from the start.
# GAME_BIN uses another build. Writes out/lab/record/NAME/video.mkv and sheet.png. The recordings show the game: never commit them.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -ge 4 ] || { sed -n '2,10p' "$0"; exit 2; }
name=$1 save=$2 start=$3 length=$4; shift 4
actions=; if [ $# -gt 0 ] && [ "$1" != -- ]; then actions=$1; shift; fi
[ "${1:-}" != -- ] || shift
root=$PWD out=$PWD/out/lab/record/$name part=B13EBABEBABEBABE/534507D2
rm -rf "$out"; mkdir -p "$out/root/user/$part"/{00000001,Headers/00000001}
cp -r user/user/534507D2 "$out/root/user/"; cp -r user/user/cache "$out/root/"
{
  for t in 5 8 11 14; do echo "$t hold Return 0.2"; done
  if [ "$save" = new ]; then
    echo "21 hold Return 0.2"
  else
    cp -r "user/user/$part/00000001/$save" "$out/root/user/$part/00000001/"
    cp "user/user/$part/Headers/00000001/$save.header" "$out/root/user/$part/Headers/00000001/"
    # The list opens on New Game: one up is Continue Game, which loads the only save.
    echo "19 hold w 0.15"; echo "21 hold Return 0.2"
  fi
  [ -z "$actions" ] || cat "$actions"
} >"$out/actions"
LAB_VIDEO="$start $length" tools/lab/lab.sh -r 1920x1080 -t $((start + length + 3)) -s 9999 -k "$out/actions" -o "$out" -- \
  "${GAME_BIN:-out/build/linux-amd64/Release/condemned}" --title.game_root="$root/game" --app.user_root="$out/root/user" \
  --app.cache_root="$out/root/cache" --launcher.show=false --launcher.frame_rate=60 "$@" >/dev/null 2>&1 || true
rm -rf "$out/root"
ffmpeg -v error -y -i "$out/video.mkv" -vf "fps=${SHEET_FPS:-1},scale=384:-1,tile=5x${SHEET_ROWS:-6}" -frames:v 1 "$out/sheet.png"
