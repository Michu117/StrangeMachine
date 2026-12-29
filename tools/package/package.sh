#!/usr/bin/env bash
# Build the AppImage, inside an Ubuntu 24.04 container so that it runs on other distributions.
#
#   tools/package/package.sh
#
# Needs podman, curl, unzip, about 4 GB in out/, and a finished tools/setup.sh (our code compiles against
# the generated headers). JOBS=<n> sets the parallel jobs. The result is
# out/appimage/StrangeMachine-x86_64.AppImage. It has nothing of the game: neither files of the disc nor
# recompiled code. It makes the game on the player's computer, see docs/packaging.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
case ${1:-} in -h|--help) sed -n '2,9p' "$0"; exit 0 ;; esac
root=$PWD out=$PWD/out/appimage
[ -f generated/default/condemned_register.cpp ] || ls generated/default/*.cpp >/dev/null 2>&1 ||
  { echo "package.sh: run tools/setup.sh first" >&2; exit 1; }
mkdir -p "$out"; rm -f "$out/no-game-code"; sources=$(tools/package/sources.sh linux)

fetch() { # url sha256 file
  [ -f "$3" ] || { curl -fsSL "$1" -o "$3.part" && mv "$3.part" "$3"; }
  echo "$2  $3" | sha256sum --check --quiet
}
github=https://github.com
sdk=$out/sdk/linux-amd64
if [ ! -d "$sdk" ]; then
  fetch $github/rexglue/rexglue-sdk/releases/download/v0.16.0/rexglue-sdk-0.16.0-linux-amd64.zip \
    4a7ac93541ddfbd3b74f3f47d1407c93c67798f2b3fe685e70f5c7623502cb45 "$out/sdk.zip"
  rm -rf "$out/sdk.partial"; unzip -q "$out/sdk.zip" -d "$out/sdk.partial"; mv -T "$out/sdk.partial" "$out/sdk"
fi
fetch $github/AppImage/appimagetool/releases/download/1.9.1/appimagetool-x86_64.AppImage \
  ed4ce84f0d9caff66f50bcca6ff6f35aae54ce8135408b3fa33abfc3cb384eb0 "$out/appimagetool"
fetch $github/AppImage/type2-runtime/releases/download/20251108/runtime-x86_64 \
  2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d "$out/runtime"
chmod +x "$out/appimagetool"

if [ -z "${JOBS:-}" ]; then # As in setup.sh: 2 GB for each job, and two threads free.
  mem=$(awk '/MemAvailable/ {print int($2 / 2097152)}' /proc/meminfo) cpu=$(($(nproc) - 2))
  JOBS=$((mem < cpu ? mem : cpu)); [ "$JOBS" -ge 1 ] || JOBS=1
fi
podman build -q -t condemned-package -f tools/package/Containerfile tools/package
# The same path inside, because the build files hold absolute paths.
podman run --rm --security-opt label=disable -v "$root:$root" -w "$root" condemned-package bash -euc "
  cmake --preset linux-amd64 -B '$out/build' -DCMAKE_PREFIX_PATH='$sdk' -DCONDEMNED_LAB_COMMANDS=OFF -DCMAKE_CXX_FLAGS='-ffile-prefix-map=$root=.'
  cmake --build '$out/build' --config Release --parallel $JOBS --target condemned condemned-setup
  tools/package/toolkit.sh '$out/build' '$sdk' '$out/toolkit'"

app=$out/AppDir
rm -rf "$app"; mkdir -p "$app/usr/bin" "$app/usr/lib" "$app/usr/share/licenses/condemned"
cp -a "$out/build/Release/condemned-setup" "$out"/build/Release/*.so* "$app/usr/bin/"
rm -f "$app"/usr/bin/librexgpu-xenos-null.so
strip --strip-unneeded "$app"/usr/bin/*
cp -a "$out/toolkit" "$app/usr/lib/condemned"
mv "$app/usr/lib/condemned/licenses" "$app/usr/share/licenses/condemned/compiler"
mv "$app"/usr/lib/condemned/rexglue-* "$app/usr/share/licenses/condemned/"
# The build tree also has the game. None of its functions may be here, whatever file they are in.
if grep -rlaE '__imp__sub_82170010|condemned_recomp' "$app" | grep -vE '/bin/rexglue$|/build-game.sh$'; then
  echo "package.sh: the files above contain code of the game" >&2; exit 1
fi
cp tools/package/condemned.{desktop,svg} tools/package/AppRun "$app/"; ln -s condemned.svg "$app/.DirIcon"
cp LICENSE CREDITS.md "$app/usr/share/licenses/condemned/"
cp src/fonts/OFL.txt "$app/usr/share/licenses/condemned/Barlow-OFL.txt"
cp -r "$sdk/licenses" "$app/usr/share/licenses/condemned/rexglue-sdk"
(cd "$out" && ARCH=x86_64 ./appimagetool --appimage-extract-and-run --runtime-file runtime \
  AppDir StrangeMachine-x86_64.AppImage)
echo "$sources" >"$out/no-game-code"  # For release.sh.
echo "newest system symbols needed:" $(objdump -T "$app"/usr/bin/* | grep -oE 'GLIBC(XX)?_[0-9.]+' | sort -Vu |
  awk -F_ '{l[$1]=$2} END {for (k in l) print k, l[k]}')
ls -lh "$out/StrangeMachine-x86_64.AppImage"
