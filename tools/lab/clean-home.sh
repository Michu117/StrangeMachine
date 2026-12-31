#!/usr/bin/env bash
# Run a program as if in the home folder of somebody else, for recordings that must not show ours.
#
#   tools/lab/lab.sh ... -- tools/lab/clean-home.sh HOME_FOLDER CMD [ARGS...]
#
# HOME_FOLDER is seen as /home/jugador and its owner as "jugador"; the real /home is not there. Spanish, dark colors.
set -euo pipefail
home=$(realpath "$1"); shift
names=$(mktemp -d)
for f in passwd group; do sed "s/$(id -un)/jugador/g" /etc/$f >"$names/$f"; done
exec bwrap --dev-bind / / --tmpfs /home --bind "$home" /home/jugador --chdir /home/jugador \
  --ro-bind "$names/passwd" /etc/passwd --ro-bind "$names/group" /etc/group \
  --setenv HOME /home/jugador --setenv USER jugador --setenv LOGNAME jugador \
  --setenv XDG_CONFIG_HOME /home/jugador/.config --setenv XDG_DATA_HOME /home/jugador/.local/share \
  --setenv XDG_CACHE_HOME /home/jugador/.cache --setenv XDG_STATE_HOME /home/jugador/.local/state \
  --setenv LANG es_ES.UTF-8 --setenv LC_ALL es_ES.UTF-8 --setenv LANGUAGE es --setenv XDG_CURRENT_DESKTOP KDE \
  --setenv QT_QPA_PLATFORMTHEME kde --setenv APPIMAGE_EXTRACT_AND_RUN 1 --setenv ADW_DEBUG_COLOR_SCHEME prefer-dark "$@"
