#!/usr/bin/env bash
# Collect what makes the game on the phone, apart from the programs: headers, start files and our own list of
# hooks. Nothing here comes from the disc.
#
#   tools/android/kit.sh       writes out/android/kit (a folder) and out/android/libkit.so (a tar archive)
#
# The archive has the name of a library because Android installs nothing else as a file. Its first entry is the
# version: a phone makes the game again when it changes, which takes minutes, so it does not depend on the rest of
# our code. src/game_build_android.cpp reads all this.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
. tools/android/env.sh
ndk=$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64 sdk=out/android/sdk kit=out/android/kit
resource=$(ls -d out/android/llvm/llvm-project-*.src | sort -V | tail -1)
rm -rf "$kit"; mkdir -p "$kit"/{src,lib,clang,sysroot/usr}
cp -r "$ndk/sysroot/usr/include" "$kit/sysroot/usr/include"
rm -rf "$kit"/sysroot/usr/include/{arm-linux-androideabi,i686-linux-android,x86_64-linux-android,riscv64-linux-android}
for d in vulkan aaudio android camera media SLES OMXAL EGL GLES GLES2 GLES3 KHR amidi; do rm -rf "$kit/sysroot/usr/include/$d"; done
cp -r "$ndk/sysroot/usr/include/android" "$kit/sysroot/usr/include/android"  # libc needs api-level.h and more.
cp "$ndk"/sysroot/usr/lib/aarch64-linux-android/34/{crtbegin_so.o,crtend_so.o,libc.so,libm.so,libdl.so} "$kit/lib/"
cp "$ndk"/lib/clang/*/lib/linux/libclang_rt.builtins-aarch64-android.a "$ndk"/lib/clang/*/lib/linux/aarch64/libunwind.a "$kit/lib/"
# The headers of the compiler itself.
if [ -d out/android/compiler/clang ]; then cp -r out/android/compiler/clang/*/include "$kit/clang/include"
else cp -r "$(clang -print-resource-dir)/include" "$kit/clang/include"; fi # Before build-compiler.sh, for a test.
rm -rf "$kit"/clang/include/{cuda_wrappers,openmp_wrappers,llvm_libc_wrappers,hlsl,ppc_wrappers}
cp -r "$sdk/include" "$kit/sdk"
# The recompiler reads which functions of the game we replace, and only that.
cp src/game_module.h src/game_module_dll.cpp "$kit/src/"
{ echo '// Written by tools/android/kit.sh from the sources of Strange Machine.'
  grep -hoE '^REX_DETOUR\(sub_[0-9A-F]+' $(ls src/*.cpp | grep -v lab_commands) | LC_ALL=C sort -u | sed 's/$/, void, ()) {}/'
} >"$kit/src/hooks.cpp"
cp condemned_manifest.toml "$kit/"
cat >"$kit/flags" <<'F'
--target=aarch64-linux-android34
--sysroot=sysroot
-resource-dir
clang
-O3
-DNDEBUG
-DANDROID
-std=gnu++23
-march=armv8-a
-fPIC
-g0
-funwind-tables
-fasynchronous-unwind-tables
-DIMGUI_USER_CONFIG="rex/ui/imgui_config.h"
-DREX_PHYSICAL_OFFSET_IN_CODE=0
-Igenerated/default
-isystem
sdk
F
echo '{ global: condemned_game_module; local: *; };' >"$kit/exports"
cat >"$kit/link" <<'F'
-shared
--no-undefined
-EL
-z now
-z relro
-z max-page-size=16384
--hash-style=gnu
--pack-dyn-relocs=relr
--build-id=none
-s
-soname libgame.so
--version-script=exports
lib/crtbegin_so.o
@objects
-Llib
-lrexkernel
-lrexxam
-lrexxbdm
-lrexppc
-lrexbase
-lc++_shared
lib/libclang_rt.builtins-aarch64-android.a
lib/libunwind.a
-lm
-ldl
-lc
lib/libclang_rt.builtins-aarch64-android.a
lib/crtend_so.o
F
{ (cd "$kit" && find . -type f | LC_ALL=C sort | xargs -d '\n' sha256sum)
  for f in out/android/compiler/llvm refs/rexglue-sdk/out/android-arm64/Release/rexglue; do [ ! -f "$f" ] || sha256sum <"$f"; done
} | sha256sum | cut -c1-32 | tr -d '\n' >"$kit/version"
printf '%s\n' version >out/android/kit.list
(cd "$kit" && find . -mindepth 1 ! -path ./version | LC_ALL=C sort) >>out/android/kit.list
tar -C "$kit" --format=ustar --no-recursion --owner=0 --group=0 --numeric-owner --mtime=@0 -cf out/android/libkit.so -T out/android/kit.list
du -sh "$kit"; ls -lh out/android/libkit.so
