#!/usr/bin/env bash
# Make some files of the game on this computer exactly as the phone does, to test out/android/kit.
#
#   tools/android/kit-test.sh [COUNT]      COUNT largest files, or "all" to link libgame.so too
#
# The compiler is the Clang of this computer, which must have the version of tools/android/build-compiler.sh.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
work=$PWD/out/android/kit-test libs=$PWD/out/android/sdk/lib count=${1:-4} jobs=${JOBS:-6}
if [ ! -f "$work/generated/default/condemned_pch.h" ]; then
  rm -rf "$work"; cp -r out/android/kit "$work"; mkdir "$work/game"; cp game/default.xex "$work/game/"
  (cd "$work" && ../sdk/host/bin/rexglue codegen condemned_manifest.toml | tail -1)
fi
cp out/android/kit/{flags,link,exports} "$work/"; cp out/android/kit/src/* "$work/src/"
cd "$work"; mapfile -t flags <flags
time clang++ "${flags[@]}" -x c++-header generated/default/condemned_pch.h -o pch.pch
files=$(ls -S src/game_module_dll.cpp generated/default/*.cpp | grep -v condemned_register)
[ "$count" = all ] || files=$(head -"$count" <<<"$files"; echo src/game_module_dll.cpp)
export JOINED; JOINED=$(printf '%s\n' "${flags[@]}")
time xargs -P "$jobs" -I{} bash -c 'mapfile -t f <<<"$JOINED"
  /usr/bin/time -f "%es %MKB $1" clang++ "${f[@]}" -include-pch pch.pch -c "$1" -o "$(basename "$1" .cpp).o"' _ {} <<<"$files" 2>&1 | sort -n | tail -8
[ "$count" = all ] || exit 0
for f in $files; do echo "$(basename "$f" .cpp).o"; done >objects
cp "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so lib/ 2>/dev/null || true
time ld.lld @link -L"$libs" -o libgame.so; ls -l libgame.so
