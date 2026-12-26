#!/usr/bin/env bash
# Play the game on the desktop, with sound, keyboard and mouse or a gamepad.
#
#   tools/play.sh [GAME_SETTINGS...]
#
# Saves, settings and logs live in user/. Useful settings: --ui.fullscreen=false,
# --gpu.vulkan.device=1, --hid.mnk_sensitivity=1.5. F4 opens the SDK settings.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
case ${1:-} in -h|--help) sed -n '2,7p' "$0"; exit 0 ;; esac
exe=$PWD/out/build/linux-amd64/Release/condemned
[ -x "$exe" ] || { echo "play.sh: build the game first with tools/setup.sh" >&2; exit 1; }
mkdir -p user
exec "$exe" --title.game_root="$PWD/game" --app.root="$PWD/user" --kernel.headless=true \
  --hid.mnk_mode=true --hid.mnk_mouse=true \
  --hid.keybind_a=Space --hid.keybind_b=C --hid.keybind_x=E --hid.keybind_y=R \
  --hid.keybind_left_trigger=RMB --hid.keybind_right_trigger=LMB \
  --hid.keybind_left_shoulder=Q --hid.keybind_right_shoulder=F \
  --hid.keybind_lstick_press=Shift --hid.keybind_rstick_press=MMB \
  --hid.keybind_dpad_up=Up --hid.keybind_dpad_down=Down \
  --hid.keybind_dpad_left=Left --hid.keybind_dpad_right=Right \
  --hid.keybind_rstick_up= --hid.keybind_rstick_down= \
  --hid.keybind_rstick_left= --hid.keybind_rstick_right= \
  --hid.keybind_start=Return --hid.keybind_back=Tab "$@"
