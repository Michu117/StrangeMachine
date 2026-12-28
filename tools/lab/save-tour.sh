#!/usr/bin/env bash
# Load each given saved game in the silent lab, on copies, and take pictures: where it starts and what is in hand.
#
#   tools/lab/save-tour.sh NAME...       names of folders in user/user/.../00000001. One after the other: start several of these for a few at a time.
#
# Writes out/lab/saves/NAME/shot-*.png. SHOTS and SECS change the times, ACTIONS adds a file of actions.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
from=user/user part=B13EBABEBABEBABE/534507D2
for name in "$@"; do
  out=$PWD/out/lab/saves/$name; rm -rf "$out"; mkdir -p "$out/root/user/$part"/{00000001,Headers/00000001}
  cp -r "$from/534507D2" "$out/root/user/"
  cp -r "$from/$part/00000001/$name" "$out/root/user/$part/00000001/"
  cp "$from/$part/Headers/00000001/$name.header" "$out/root/user/$part/Headers/00000001/"
  cp -r "$from/cache" "$out/root/"
  # The list opens on New Game: one up is Continue Game, which loads the only save.
  { for t in 9 11.5 14 20; do echo "$t hold Return 0.15"; done; echo "26 hold Up 0.12"; echo "28 hold Return 0.15"; [ -z "${ACTIONS:-}" ] || cat "$ACTIONS"; } >"$out/actions"
  tools/lab/lab.sh -t "${SECS:-56}" -s "${SHOTS:-27,45,54}" -k "$out/actions" -o "$out" -- \
    out/build/linux-amd64/Release/condemned --title.game_root="$PWD/game" --app.user_root="$out/root/user" \
    --app.cache_root="$out/root/cache" --launcher.show=false >/dev/null 2>&1 || true
  rm -rf "$out/root"
done
