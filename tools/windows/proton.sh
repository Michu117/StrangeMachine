#!/usr/bin/env bash
# Run a Windows program with Proton, for tests on Linux.
#
#   tools/windows/proton.sh PREFIX PROGRAM.exe [ARGUMENTS...]
#
# PREFIX is a folder for the Windows system that Proton makes. PROTON is the folder of the Proton to use;
# the default is the newest UMU-Proton of Steam. In the lab:
#   tools/lab/lab.sh -t 60 -s 50 -o out/lab/win -- tools/windows/proton.sh out/win/prefix out/win/build/Release/condemned.exe
set -euo pipefail
[ $# -ge 2 ] || { sed -n '2,8p' "$0"; exit 2; }
proton=${PROTON:-$(ls -d ~/.local/share/Steam/compatibilitytools.d/UMU-Proton-* | sort -V | tail -1)}
export VKD3D_SHADER_CACHE_PATH=0  # It would write shaders of the game in the current folder.
mkdir -p "$1"; prefix=$(realpath "$1"); shift
export STEAM_COMPAT_DATA_PATH=$prefix STEAM_COMPAT_CLIENT_INSTALL_PATH=$HOME/.local/share/Steam
export SteamAppId=0 SteamGameId=0 UMU_ID=umu-default PROTONFIXES_DISABLE=1
exec "$proton/proton" waitforexitandrun "$@"
