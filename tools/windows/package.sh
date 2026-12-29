#!/usr/bin/env bash
# Build the package for Windows players, on Linux.
#
#   tools/windows/package.sh
#
# Needs the build folder out/win/build of docs/windows.md, the SDK for Windows in out/win/sdk/win-amd64 and
# LLVM-MinGW for Windows in out/win/mingw/win. The result is out/win/StrangeMachine-windows-x64.exe, one
# file that unpacks itself at the first start. It has nothing of the game and nothing of Microsoft's compiler: the player's computer makes the game from the
# disc with a free toolchain, see docs/windows.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
case ${1:-} in -h|--help) sed -n '2,10p' "$0"; exit 0 ;; esac
win=$PWD/out/win sdk=$PWD/out/win/sdk/win-amd64
mingw=$(ls -d "$win"/mingw/win/llvm-mingw-*-ucrt-x86_64 | sort -V | tail -1)
app=$win/StrangeMachine files=$win/StrangeMachine/files kit=$win/StrangeMachine/files/kit
rm -f "$win/no-game-code"; sources=$(tools/package/sources.sh windows)
cmake --build "$win/build" --config Release --parallel "${JOBS:-8}" --target strange-machine
rm -rf "$app"; mkdir -p "$kit"/{bin,lib-sdk} "$app/licenses/compiler"

# The program and the SDK.
cp "$win/build/Release/strange-machine.exe" "$files/"
# The program that the player opens: it checks for Microsoft's libraries, see src/windows/start.cpp.
minor=$(tr -d '\r' <"$win/xwin/crt/include/crtversion.h" | awk '/^#define _VC_CRT_MINOR_VERSION/ {print $3}')
clang=$win/mingw/linux/bin
"$clang/llvm-windres" --target=x86_64-w64-mingw32 -Isrc/windows src/windows/strange_machine.rc -O coff -o "$win/icon.o"
# Zstandard, only what unpacks.
zstd=$PWD/refs/rexglue-sdk/thirdparty/zstd zstd_objects=()
mkdir -p "$win/zstd"; ln -sfn "$zstd/lib" "$win/zstd-lib"
for f in "$zstd"/lib/{common,decompress}/*.c; do
  o=$win/zstd/$(basename "$f" .c).o; zstd_objects+=("$o")
  [ -f "$o" ] || "$clang/x86_64-w64-mingw32-clang" -O2 -DZSTD_DISABLE_ASM -c "$f" -o "$o"
done
"$clang/x86_64-w64-mingw32-clang++" -std=c++20 -D_WIN32_WINNT=0x0A00 -O2 -s -static -municode -mwindows -DCONDEMNED_VC_MINOR="$minor" -I"$win/zstd-lib" \
  src/windows/start.cpp src/windows/unpack.cpp "$win/icon.o" "${zstd_objects[@]}" -lcomctl32 -lole32 -luuid -o "$win/starter.exe"
sed 's/$/\r/' tools/windows/kit/README.txt >"$app/README.txt"
for f in "$sdk"/bin/*.dll; do
  case $(basename "$f") in *rd.dll | *xenos-null* ) continue ;; esac
  [ -f "$win/build/Release/$(basename "$f")" ] && cp "$f" "$files/"
done
cp "$sdk/bin/rexglue.exe" "$files/"; cp "$sdk"/bin/rexglue-*.txt "$app/licenses/"
cp -r "$sdk/licenses" "$app/licenses/rexglue-sdk"
cp LICENSE CREDITS.md "$app/licenses/"; cp src/fonts/OFL.txt "$app/licenses/Barlow-OFL.txt"; cp "$zstd/LICENSE" "$app/licenses/zstd.txt"

# The compiler: only what makes a 64-bit library in C++.
cp "$mingw/bin/clang-23.exe" "$kit/bin/clang++.exe"
cp "$mingw"/bin/{ld.lld.exe,libLLVM-23.dll,libclang-cpp.dll,libc++.dll,x86_64-w64-windows-gnu.cfg,mingw32-common.cfg} "$kit/bin/"
[ ! -f "$mingw/bin/libunwind.dll" ] || cp "$mingw/bin/libunwind.dll" "$kit/bin/"
cp -r "$mingw/include" "$kit/include"
mkdir -p "$kit/x86_64-w64-mingw32/lib" "$kit/lib/clang/23/lib/windows"
cp "$mingw"/x86_64-w64-mingw32/lib/{crt2.o,dllcrt2.o,crtbegin.o,crtend.o} "$kit/x86_64-w64-mingw32/lib/"
for l in c++ c++abi unwind mingw32 mingwex moldname msvcrt ucrt ucrtbase pthread winpthread advapi32 shell32 user32 kernel32 api-ms-win-crt-private-l1-1-0; do
  f=$mingw/x86_64-w64-mingw32/lib/lib$l.a; [ ! -f "$f" ] || cp "$f" "$kit/x86_64-w64-mingw32/lib/"
done
cp -r "$mingw/lib/clang/23/include" "$kit/lib/clang/23/"
cp "$mingw/lib/clang/23/lib/windows/libclang_rt.builtins-x86_64.a" "$kit/lib/clang/23/lib/windows/"
cp "$mingw/LICENSE.TXT" "$app/licenses/compiler/LLVM-MinGW.txt"
cp "$mingw"/x86_64-w64-mingw32/share/mingw32/COPYING* "$app/licenses/compiler/"

# What the game library is made of, apart from the disc.
cp -r "$sdk/include" "$kit/include-sdk"
for l in rexppc rexbase; do
  "$win/mingw/linux/bin/llvm-dlltool" -m i386:x86-64 -d "tools/windows/kit/$l.def" -l "$kit/lib-sdk/lib$l.a"
done
cp "$sdk"/lib/{rexkernel,rexxam,rexxbdm}.lib "$kit/lib-sdk/"
cp condemned_manifest.toml "$kit/"; mkdir "$kit/src"; cp src/*.cpp src/*.h "$kit/src/"  # Shows the recompiler which functions we replace.
# The game is made again when any of this, or the program, changes.
(cd "$files" && find strange-machine.exe rexglue.exe kit -type f | LC_ALL=C sort | xargs -d '\n' sha256sum | sha256sum | cut -c1-32) >"$kit/version"

if grep -rlaE '__imp__sub_82170010|condemned_recomp' "$app" | grep -v '/rexglue.exe$'; then
  echo "package.sh: the files above contain code of the game" >&2; exit 1
fi
if find "$app" -iname 'msvcp*' -o -iname 'vcruntime*' -o -iname '*.pdb' | grep .; then
  echo "package.sh: the files above are Microsoft's or symbols" >&2; exit 1
fi
# One file: the starter, the package and the trailer that src/windows/unpack.cpp describes.
file=$win/StrangeMachine-windows-x64.exe; rm -f "$file"
tar -C "$app" --format=ustar --sort=name --owner=0 --group=0 --numeric-owner --mtime=@0 -cf - . |
  zstd -q -19 -T0 --check -o "$win/package.tar.zst" -f
python3 - "$win/starter.exe" "$win/package.tar.zst" "$file" <<'P'
import hashlib, sys
starter, package = (open(p, 'rb').read() for p in sys.argv[1:3])
name = hashlib.sha256(package).hexdigest()[:16].encode()
open(sys.argv[3], 'wb').write(starter + package + b'STRANGE1' + len(package).to_bytes(8, 'little') + name)
P
echo "$sources" >"$win/no-game-code"  # For release.sh.
echo "libraries needed from the system:" $(for f in "$file" "$files"/*.exe "$files"/*.dll; do llvm-readobj --coff-imports "$f" | awk '/^  Name:/{print $2}'; done |
  sort -uf | while read -r n; do [ -f "$files/$n" ] || echo "$n"; done | grep -viE '^api-ms-')
du -sh "$app" "$kit"; ls -lh "$file"
