#!/usr/bin/env bash
# Run the AppImage in clean containers of other distributions, on a screen nobody sees, without sound.
#
#   tools/package/test.sh OUTDIR [IMAGE...]
#
# Default images: Debian 13, Fedora 42 and Ubuntu 24.04. Each one has only its Vulkan driver and a small
# desktop. Uses the Mesa driver of /dev/dri. Takes a picture of the launcher, with no game installed, and
# one of the game itself, with game/ mounted read only. Look at the pictures: exit codes are not enough.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -ge 1 ] || { sed -n '2,8p' "$0"; exit 2; }
mkdir -p "$1"; out=$(realpath "$1"); shift
[ $# -gt 0 ] || set -- docker.io/library/debian:13 docker.io/library/fedora:42 docker.io/library/ubuntu:24.04
cat >"$out/inside.sh" <<'I'
export XDG_RUNTIME_DIR=/tmp/run HOME=/tmp/home; mkdir -p -m 700 $XDG_RUNTIME_DIR $HOME; cd /tmp
weston --backend=headless --renderer=gl --width=1280 --height=720 --socket=t --debug >/out/weston.log 2>&1 &
sleep 3; export WAYLAND_DISPLAY=t
shot() { rm -f wayland-screenshot*; weston-screenshooter; mv wayland-screenshot*.png /out/$1.png; }
(cd /tmp && /app --appimage-extract >/dev/null)  # Once: the runs below are killed and would leave half a copy.
run() { # name seconds args
  timeout $2 env APPIMAGE=/app /tmp/squashfs-root/AppRun "${@:3}" >/out/$1.log 2>&1 & p=$!
  sleep $(($2 - 4)); shot $1; wait $p; echo "$1 exit $? (124: still running at the end)"
}
run launcher 14
run game 40 --title.game_root=/game --launcher.show=false
find $HOME -maxdepth 4 | head -20
I
cat >"$out/install.sh" <<'I'
if command -v apt-get; then
  apt-get update; DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    weston mesa-vulkan-drivers libvulkan1 libgl1-mesa-dri libegl1 libx11-6 libx11-xcb1 libxcb1 libxkbcommon0
else dnf install -y --setopt=install_weak_deps=False weston mesa-vulkan-drivers vulkan-loader \
    mesa-dri-drivers libX11-xcb libxkbcommon; fi
I
test_image() { # The system with its desktop, kept as condemned-test-NAME for the next time.
  podman image exists "condemned-test-$2" || printf 'FROM %s\nCOPY install.sh /\nRUN bash /install.sh\n' "$1" |
    podman build -q -t "condemned-test-$2" -f - "$out" >"$out/$2/install.log" 2>&1
}
for image in "$@"; do
  name=$(basename "${image//:/-}"); mkdir -p "$out/$name"; rm -f "$out/$name"/*.png
  test_image "$image" "$name" && podman run --rm --security-opt label=disable --shm-size=2g --device /dev/dri \
    -v "$PWD/out/appimage/CondemnedRecomp-x86_64.AppImage:/app:ro" -v "$PWD/game:/game:ro" \
    -v "$out/inside.sh:/inside.sh:ro" -v "$out/$name:/out" "condemned-test-$name" bash /inside.sh >"$out/$name/result.txt" 2>&1 &
done
wait
tail -n +1 "$out"/*/result.txt
