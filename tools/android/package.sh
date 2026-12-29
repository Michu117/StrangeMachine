#!/usr/bin/env bash
# Build the app for players, which has no code of the game: the phone makes it from the disc.
#
#   tools/android/package.sh             writes out/android/StrangeMachine-android-arm64.apk
#   DEBUG=1 tools/android/package.sh     lets adb read the private files of the app, only for our own tests
#
# Needs tools/android/build-sdk.sh and tools/android/build-compiler.sh once. KEYSTORE and KEYSTORE_PASSWORD (a file
# with the password) sign a release. Without them the debug key of this computer signs, for tests: Android updates an
# app only with the same key.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
. tools/android/env.sh
strip=$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip
tools=$(ls -d "$ANDROID_HOME"/build-tools/* | sort -V | tail -1) platform=$ANDROID_HOME/platforms/android-34/android.jar
out=$PWD/out/android app=$PWD/out/android/app apk=$PWD/out/android/StrangeMachine-android-arm64.apk
rm -f "$out/no-game-code"; sources=$(tools/package/sources.sh android)
cmake -S . -B "$out/build" >/dev/null
nice cmake --build "$out/build" --config Release --target strange-machine rexglue_android_dex --parallel "${JOBS:-14}" | tail -1
nice cmake --build "$out/sdk-build" --config Release --target rexglue --parallel "${JOBS:-14}" | tail -1
tools/android/kit.sh
rm -rf "$app" "$apk"; libs=$app/stage/lib/arm64-v8a; mkdir -p "$libs" "$app/res"/{mipmap-xxxhdpi,mipmap-anydpi-v26,drawable,values}
for l in SDL3 TracyClient rexapp rexapu rexapu-sdl3 rexbase rexfilesystem rexgpu rexgpu-xenos-null rexgpu-xenos-vulkan \
  rexhid rexhid-sdl3 rexkernel rexppc rexui rexui-sdl3 rexxam rexxbdm; do cp -L "$out/sdk/lib/lib$l.so" "$libs/"; done
cp "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so "$libs/"
cp "$(find "$out/build" -path '*Release*' -name libstrange-machine.so | head -1)" "$libs/"
cp refs/rexglue-sdk/out/android-arm64/Release/rexglue "$libs/librexglue.so"; cp "$out/compiler/llvm" "$libs/libllvm.so"
"$strip" --strip-unneeded "$libs"/*.so
cp "$out/libkit.so" "$libs/"; cp "$out/build/rexglue_android/java/classes.dex" "$app/stage/"
# Licence texts, in the folder assets/licenses of the package.
licenses=$app/stage/assets/licenses; mkdir -p "$licenses/compiler"
cp LICENSE CREDITS.md "$licenses/"; cp src/fonts/OFL.txt "$licenses/Barlow-OFL.txt"
cp -r "$out/sdk/licenses" "$licenses/rexglue-sdk"; cp refs/rexglue-sdk/out/install/linux-amd64/bin/rexglue-*.txt "$licenses/"
cp "$out/compiler/LLVM-LICENSE.txt" "$licenses/compiler/llvm-clang-lld.txt"
cp "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/sysroot/NOTICE" "$licenses/compiler/ndk-sysroot.txt"
cp "$ANDROID_NDK_HOME/toolchains/llvm/prebuilt/linux-x86_64/NOTICE" "$licenses/compiler/ndk-toolchain.txt"
# The picture: the logo of the other packages on a dark ground, which each phone cuts to its own shape.
rsvg-convert -w 192 -h 192 tools/package/condemned.svg -o "$app/res/mipmap-xxxhdpi/icon.png"
rsvg-convert -w 250 -h 250 tools/package/condemned.svg | magick - -background none -gravity center -extent 432x432 "$app/res/drawable/front.png"
echo '<resources><color name="ground">#14110f</color></resources>' >"$app/res/values/colors.xml"
echo '<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android"><background android:drawable="@color/ground"/><foreground android:drawable="@drawable/front"/></adaptive-icon>' >"$app/res/mipmap-anydpi-v26/icon.xml"
"$tools/aapt2" compile --dir "$app/res" -o "$app/res.zip"
sed "s/@debuggable@/$([ -n "${DEBUG:-}" ] && echo true || echo false)/" tools/android/AndroidManifest.xml.in >"$app/AndroidManifest.xml"
version=$(sed -n 's/.*kVersion = "\(.*\)".*/\1/p' src/version.h); IFS=. read -r a b c <<<"$version"
"$tools/aapt2" link -I "$platform" --manifest "$app/AndroidManifest.xml" --min-sdk-version 34 --target-sdk-version 34 \
  --version-name "$version" --version-code $((a * 10000 + b * 100 + c)) -o "$app/unaligned.apk" "$app/res.zip"
if grep -rlaE '__imp__sub_82170010|condemned_recomp\.' "$app/stage" | grep -v '/librexglue.so$'; then
  echo "package.sh: the files above contain code of the game" >&2; exit 1
fi
(cd "$app/stage" && zip -q -r ../unaligned.apk classes.dex lib assets)
"$tools/zipalign" -f -p 4 "$app/unaligned.apk" "$app/aligned.apk"
if [ -n "${KEYSTORE:-}" ]; then key=(--ks "$KEYSTORE" --ks-pass "file:$KEYSTORE_PASSWORD")
else key=(--ks "$HOME/.android/debug.keystore" --ks-pass pass:android --ks-key-alias androiddebugkey); fi
"$tools/apksigner" sign "${key[@]}" --out "$apk" "$app/aligned.apk"
rm -f "$app"/*.apk; ls -lh "$apk"
# For release.sh, which takes only what players can use: signed with the real key and closed to adb.
[ -z "${KEYSTORE:-}" ] || [ -n "${DEBUG:-}" ] || echo "$sources" >"$out/no-game-code"
