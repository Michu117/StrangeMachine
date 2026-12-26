#!/usr/bin/env bash
# Play the game on the desktop, with sound, keyboard and mouse or a gamepad.
#
#   tools/play.sh [GAME_SETTINGS...]
#
# Saves, settings and logs live in user/. Useful settings: --ui.fullscreen=false,
# --gpu.vulkan.device=1, --controls.mouse_sensitivity=1.5. F4 opens the SDK settings.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
case ${1:-} in -h|--help) sed -n '2,7p' "$0"; exit 0 ;; esac
exe=$PWD/out/build/linux-amd64/Release/condemned
[ -x "$exe" ] || { echo "play.sh: build the game first with tools/setup.sh" >&2; exit 1; }
mkdir -p user
exec "$exe" --title.game_root="$PWD/game" --app.root="$PWD/user" --kernel.headless=true "$@"
