#!/usr/bin/env bash
# Play the game on the desktop, with sound, keyboard and mouse or a gamepad.
#
#   tools/play.sh [GAME_SETTINGS...]
#
# Opens the launcher first; --launcher.show=false starts the game directly.
# Saves, settings and logs live in user/. Useful settings: --ui.fullscreen=false,
# --gpu.vulkan.device=1, --controls.mouse_sensitivity=1.5.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
case ${1:-} in -h|--help) sed -n '2,8p' "$0"; exit 0 ;; esac
exe=$PWD/out/build/linux-amd64/Release/condemned
[ -x "$exe" ] || { echo "play.sh: build the game first with tools/setup.sh" >&2; exit 1; }
mkdir -p user

# On NVIDIA the shadows of volumetric lights break into blocks with the fast shader math, see
# docs/progress.md. The exact math costs about 14 % there. Other settings on the command line win.
exact=()
device=
for arg in "$@"; do
  case $arg in --gpu.vulkan.device=*) device=${arg#*=} ;; esac
done
if [ -n "$device" ] && command -v vulkaninfo >/dev/null &&
  vulkaninfo --summary 2>/dev/null | grep -A8 "^GPU$device:" | grep -qi 'vendorID *= *0x10de'; then
  exact=(--gpu.xenos.texture_fetch=exact --gpu.xenos.depth_float24_round=true
    --gpu.xenos.depth_float24_convert_in_pixel_shader=true)
fi
exec "$exe" --title.game_root="$PWD/game" --app.root="$PWD/user" "${exact[@]}" "$@"
