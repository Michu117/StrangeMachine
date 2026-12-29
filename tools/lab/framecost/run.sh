#!/usr/bin/env bash
# Measure in the lab what the frames of the last fight (or of SAVE) cost on the graphics card.
#
#   tools/lab/framecost/run.sh NAME [APP_SETTINGS...]
#
# Writes out/lab/framecost/NAME.txt for report.py, and NAME.png. GPU=1 picks another card, TURN=45 turns the camera.
set -eu
cd "$(dirname "$0")/../../.."
name=$1; shift
root=$PWD work=$PWD/out/lab/framecost layer=$PWD/out/tools/framecost
save=${SAVE:-2026_12_27_5_38_4}
mkdir -p "$work/$name-shaders" "$layer"
if [ tools/lab/framecost/framecost.cpp -nt "$layer/libframecost.so" ]; then
  headers=refs/rexglue-sdk/thirdparty/Vulkan-Headers/include
  clang++ -std=c++20 -O2 -fPIC -shared -fvisibility=hidden -I "$headers" \
    tools/lab/framecost/framecost.cpp -o "$layer/libframecost.so"
fi
cat >"$layer/framecost.json" <<J
{"file_format_version": "1.0.0", "layer": {"name": "VK_LAYER_CONDEMNED_framecost", "type": "GLOBAL",
 "library_path": "$layer/libframecost.so", "api_version": "1.3.0", "implementation_version": "1",
 "description": "Cost of a frame", "functions": {"vkGetInstanceProcAddr": "FramecostGetInstanceProcAddr",
 "vkGetDeviceProcAddr": "FramecostGetDeviceProcAddr"}}}
J
rm -rf "$work/$name-user"
source=$(echo user/user/B13EBABEBABEBABE/*/00000001/"$save")
folder=$work/$name-user/${source#user/user/}
mkdir -p "$(dirname "$folder")"
cp -r user/user/534507D2 "$work/$name-user/"; cp -r "$source" "$folder"
printf '%s\n' '5 hold Return 0.2' '8 hold Return 0.2' '11 hold Return 0.2' '14 hold Return 0.2' \
  '19 hold w 0.15' '21 hold Return 0.2' >"$work/$name-actions.txt"
[ -z "${TURN:-}" ] || for i in $(seq 0 100); do
  echo "$(awk "BEGIN{print 36+$i*0.1}") mousemove_relative -- $TURN 0"; done >>"$work/$name-actions.txt"
tools/lab/lab.sh -t 48 -s "${SHOTS:-42}" -k "$work/$name-actions.txt" -o "$work/$name-lab" -- env \
  VK_LAYER_PATH="$layer" VK_INSTANCE_LAYERS=VK_LAYER_CONDEMNED_framecost FRAMECOST_AT=${AT:-38} \
  FRAMECOST_OUT="$work/$name.txt" FRAMECOST_SHADERS="$work/$name-shaders" \
  out/build/linux-amd64/Release/condemned "--title.game_root=$root/game" --launcher.show=false \
  "--app.user_root=$work/$name-user" "--gpu.vulkan.device=${GPU:-0}" "$@"
cp "$work/$name-lab/shot-42.png" "$work/$name.png"
