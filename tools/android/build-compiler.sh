#!/usr/bin/env bash
# Build Clang and LLD to run on Android phones, once. The app makes the game with them.
#
#   tools/android/build-compiler.sh      writes out/android/compiler/llvm, one program with both
#
# Source: the LLVM release, checked with GitHub's digest. Only the ARM64 target, without debug data.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
. tools/android/env.sh
version=${LLVM_VERSION:-22.1.8}
work=$PWD/out/android/llvm; mkdir -p "$work" out/android/compiler
archive=llvm-project-$version.src.tar.xz
if [ ! -d "$work/llvm-project-$version.src" ]; then
  gh release download "llvmorg-$version" -R llvm/llvm-project -p "$archive" -D "$work" --clobber
  want=$(gh api "repos/llvm/llvm-project/releases/tags/llvmorg-$version" \
    --jq ".assets[] | select(.name == \"$archive\") | .digest")
  [ "sha256:$(sha256sum "$work/$archive" | cut -d' ' -f1)" = "$want" ] || { echo "wrong digest: $want" >&2; exit 1; }
  tar -C "$work" -xf "$work/$archive" --wildcards "*/llvm" "*/clang" "*/lld" "*/cmake" "*/third-party" "*/libunwind/include"
fi
cmake -S "$work/llvm-project-$version.src/llvm" -B "$work/build" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-34 -DANDROID_STL=c++_static \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O2 -DNDEBUG" -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" \
  -DCMAKE_EXE_LINKER_FLAGS="-s -Wl,--gc-sections" \
  -DLLVM_ENABLE_PROJECTS="clang;lld" -DLLVM_TARGETS_TO_BUILD=AArch64 \
  -DLLVM_HOST_TRIPLE=aarch64-linux-android34 -DLLVM_DEFAULT_TARGET_TRIPLE=aarch64-linux-android34 \
  -DLLVM_TOOL_LLVM_DRIVER_BUILD=ON -DLLVM_ENABLE_PIC=ON -DLLVM_USE_HOST_TOOLS=ON \
  -DLLVM_ENABLE_ZLIB=OFF -DLLVM_ENABLE_ZSTD=OFF -DLLVM_ENABLE_LIBXML2=OFF -DLLVM_ENABLE_LIBEDIT=OFF \
  -DLLVM_ENABLE_TERMINFO=OFF -DLLVM_ENABLE_PLUGINS=OFF -DLLVM_ENABLE_UNWIND_TABLES=OFF \
  -DLLVM_INCLUDE_TESTS=OFF -DLLVM_INCLUDE_BENCHMARKS=OFF -DLLVM_INCLUDE_EXAMPLES=OFF -DLLVM_INCLUDE_DOCS=OFF \
  -DCLANG_ENABLE_STATIC_ANALYZER=OFF -DCLANG_ENABLE_OBJC_REWRITER=OFF -DCLANG_PLUGIN_SUPPORT=OFF \
  -DCLANG_INCLUDE_TESTS=OFF -DCLANG_INCLUDE_DOCS=OFF -DCLANG_ENABLE_LIBXML2=OFF
nice cmake --build "$work/build" --parallel "${JOBS:-14}" --target llvm-driver clang-resource-headers
cp "$work/build/bin/llvm" out/android/compiler/llvm
cp -r "$work/build/lib/clang" out/android/compiler/
cp "$work/llvm-project-$version.src/llvm/LICENSE.TXT" out/android/compiler/LLVM-LICENSE.txt
ls -lh out/android/compiler
