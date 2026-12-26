#!/usr/bin/env bash
# Start the game in the lab directly in a level, without the menus.
#
#   tools/lab/level.sh NAME LEVEL SECONDS SHOT_TIMES [ACTIONS] [-- GAME OPTIONS...]
#
# LEVEL is one of: M01P01 M02P01 M03P01 M03P02 M04P01 M045 M05P01 M06P01 M07P01 M08P01
# Sets the console variable "runworld" in a copy of autoexec.cfg laid over the disc.
# LAB_CVARS adds lines to that copy, such as LAB_CVARS='"MaxFPS" "0"'.
# The other arguments and LAB_PROFILE are those of game.sh.
set -euo pipefail
[ $# -ge 4 ] || { sed -n '2,9p' "$0"; exit 2; }
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
name=$1 level=$2 secs=$3 shots=$4; shift 4
case $level in
  M01P01) dir='m01\working_layouts' ;;
  M02P01) dir='m02_03\working_layouts_m2' ;;
  M03P01 | M03P02) dir='m02_03\working_layouts_m3' ;;
  M04P01 | M045) dir='m04\working_layouts' ;;
  M05P01) dir='m05\working_layouts' ;;
  M06P01) dir='m06\working_layouts' ;;
  M07P01) dir='m07_08\working_layouts_m7' ;;
  M08P01) dir='m07_08\working_layouts_m8' ;;
  *) echo "level.sh: unknown level $level" >&2; exit 2 ;;
esac
actions=()
if [ $# -gt 0 ] && [ "$1" != -- ]; then actions=("$1"); shift; fi
[ "${1:-}" != -- ] || shift
overlay=$PWD/out/lab/overlay/$name
mkdir -p "$overlay"
{ cat game/autoexec.cfg; printf '\r\n"runworld" "%s"\r\n' "$dir\\$level"
  printf '%s\r\n' "${LAB_CVARS:-}"; } >"$overlay/autoexec.cfg"
exec tools/lab/game.sh "$name" "$secs" "$shots" "${actions[@]}" -- \
  "--title.game_vfs_overlay=$overlay" "$@"
