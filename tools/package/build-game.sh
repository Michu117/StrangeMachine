#!/usr/bin/env bash
# Make the game from the player's default.xex. Runs on their computer, from the AppImage.
#
#   build-game.sh TOOLKIT LIBRARIES GAME OUTPUT [JOBS]
#
# LIBRARIES is the folder of the SDK libraries and GAME the copied disc. Prints "PROGRESS done total".
# The result, OUTPUT/condemned, replaces an older one only when it is complete.
set -euo pipefail
kit=$(realpath "$1") libs=$(realpath "$2") game=$(realpath "$3"); mkdir -p "$4"; out=$(realpath "$4")
if [ -z "${5:-}" ]; then # 1.5 GB for each compiler, and one thread for the player.
  mem=$(awk '/MemAvailable/ {print int($2 / 1572864)}' /proc/meminfo) cpu=$(($(nproc) - 1))
  jobs=$((mem < cpu ? mem : cpu)); [ "$jobs" -ge 1 ] || jobs=1
else jobs=$5; fi
trap 'rm -rf "$out/build"' EXIT; trap 'exit 1' TERM INT
work=$out/build; rm -rf "$work"; mkdir -p "$work"; cd "$work"
export LD_LIBRARY_PATH=$kit/lib PATH=$kit/bin:$PATH
ln -s "$game" game; ln -s "$kit/src" src; cp "$kit/condemned_manifest.toml" .
LD_LIBRARY_PATH=$libs:$LD_LIBRARY_PATH rexglue codegen condemned_manifest.toml >&2
gen=$work/generated/default
flags=(--sysroot="$kit/sysroot" -resource-dir "$kit/lib/clang/20" -O3 -DNDEBUG -std=gnu++23 -mcmodel=medium
  -msse4.1 -fasynchronous-unwind-tables -g0 '-DIMGUI_USER_CONFIG="rex/ui/imgui_config.h"'
  -DREX_PHYSICAL_OFFSET_IN_CODE=0 -I"$gen" -isystem "$kit/include")
clang++ "${flags[@]}" -x c++-header "$gen/condemned_pch.h" -o pch.pch
total=$(ls "$gen"/*.cpp | wc -l)
printf '%s\0' "${flags[@]}" >flags
ls "$gen"/*.cpp | xargs -P "$jobs" -I{} bash -c 'mapfile -d "" f <flags
  clang++ "${f[@]}" -include-pch pch.pch -c "$1" -o "$(basename "$1" .cpp).o" && echo done || exit 255' _ {} |
  { n=0; while read -r _; do n=$((n + 1)); echo "PROGRESS $n $total"; done; }
clang++ --sysroot="$kit/sysroot" -resource-dir "$kit/lib/clang/20" -fuse-ld=lld -Wl,--no-relax -O3 -s \
  *.o "$kit"/ours/*.o "$kit/ours/librexxenos.a" "$libs"/librex{xam,xbdm,app,kernel,ppc,base,gpu,ui,hid}.so -ldl \
  -Wl,--allow-shlib-undefined -Wl,-rpath,'$ORIGIN' -o condemned.new
rm -f "$out/version"; mv condemned.new "$out/condemned"; cp "$kit/version" "$out/version"
cd "$out"; rm -rf "$work"
echo "PROGRESS $total $total"
