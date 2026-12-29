#!/usr/bin/env bash
# Build the ReXGlue SDK for Android in out/android/sdk, once. It also builds the rexglue tool for this computer.
#
#   tools/android/build-sdk.sh
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
. tools/android/env.sh
cmake -S refs/rexglue-sdk --preset android-arm64 -B "$PWD/out/android/sdk-build" \
  -DCMAKE_INSTALL_PREFIX="$PWD/out/android/sdk"
nice cmake --build out/android/sdk-build --config Release --target install --parallel "${JOBS:-14}"
# The install registers the package for every CMake project of the user, and a Linux build could then find it.
grep -lxF "$PWD/out/android/sdk" ~/.cmake/packages/rexglue/* 2>/dev/null | xargs -r rm
