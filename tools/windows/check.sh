#!/usr/bin/env bash
# Check on Linux that sources compile for 64-bit Windows. Links nothing and writes no program.
#
#   tools/windows/check.sh [FILE.cpp...]        default: all of src
#
# Needs a sysroot of xwin (https://github.com/Jake-Shadle/xwin) in XWIN_SYSROOT, which contains headers of
# Microsoft under their licence, and the Windows package of the ReXGlue SDK in REXGLUE_WINDOWS.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
x=${XWIN_SYSROOT:-out/win/xwin} sdk=${REXGLUE_WINDOWS:-out/win/sdk/win-amd64} logs=out/win/check
[ -d "$x/crt/include" ] && [ -d "$sdk/include" ] || { sed -n '2,7p' "$0"; exit 2; }
mkdir -p $logs
# The headers of the compiler go first: those of Microsoft with the same names lack its intrinsics.
flags=(--target=x86_64-pc-windows-msvc -fms-compatibility-version=19.44 -fsyntax-only -std=gnu++23 -O2 -DNDEBUG
  -march=x86-64-v2 -fms-runtime-lib=dll -fasync-exceptions -DNOMINMAX -DWIN32_LEAN_AND_MEAN
  '-DIMGUI_USER_CONFIG="rex/ui/imgui_config.h"' -DREX_PHYSICAL_OFFSET_IN_CODE=0 -Wno-everything
  -isystem "$(clang++ -print-resource-dir)/include" -isystem "$sdk/include"
  -Irefs/rexglue-sdk/thirdparty/Vulkan-Headers/include -I. -Isrc -Igenerated/default -isystem "$x/crt/include")
for d in ucrt um shared winrt; do flags+=(-isystem "$x/sdk/include/$d"); done
[ $# -gt 0 ] || set -- src/*.cpp
printf '%s\0' "$@" | xargs -0 -P "$(nproc)" -I{} bash -c 'log=$1/$(basename "$2").txt; file=$2; shift 2
  if clang++ "$@" "$file" >"$log" 2>&1; then echo "ok   $file"
  else echo "FAIL $file: $(grep -m1 error: "$log" | cut -c1-200)"; exit 1; fi' _ $logs {} "${flags[@]}"
