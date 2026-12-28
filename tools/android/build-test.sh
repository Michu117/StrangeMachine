#!/usr/bin/env bash
# Build the test app with the compiled game inside. Only for our own phone: it must never be released.
#
#   tools/android/build-test.sh        writes out/android/build/condemned-test/Release/condemned-test.apk
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
. tools/android/env.sh
cmake -S . -B out/android/build -G "Ninja Multi-Config" \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-34 -DANDROID_STL=c++_shared \
  -DCMAKE_CONFIGURATION_TYPES=Release \
  -Drexglue_DIR="$PWD/out/android/sdk/lib/cmake/rexglue"
nice cmake --build out/android/build --config Release --target condemned-test --parallel "${JOBS:-14}"
