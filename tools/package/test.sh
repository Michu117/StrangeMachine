#!/usr/bin/env bash
# Install and play from the AppImage in clean containers of other distributions, without network, on a
# screen nobody sees and without sound.
#
#   tools/package/test.sh OUTDIR DISC.iso [IMAGE...]
#
# Default images: Debian 13, Fedora 42 and Ubuntu 24.04, at the same time, each with an equal part of the
# processor. Each has only its Vulkan driver and a small desktop. Uses the Mesa driver of /dev/dri. Copies
# the disc, makes the game and starts it twice, about 8 minutes. Pictures: the first window, the work, the
# launcher, and the game. Look at them: exit codes are not enough. Needs 6 GB for each system in OUTDIR.
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -ge 2 ] && [ -f "$2" ] || { sed -n '2,11p' "$0"; exit 2; }
mkdir -p "$1"; out=$(realpath "$1") disc=$(realpath "$2"); shift 2
[ $# -gt 0 ] || set -- docker.io/library/debian:13 docker.io/library/fedora:42 docker.io/library/ubuntu:24.04
cat >"$out/inside.sh" <<'I'
export XDG_RUNTIME_DIR=/tmp/run HOME=/tmp/home; mkdir -p -m 700 $XDG_RUNTIME_DIR $HOME; cd /tmp
weston --backend=headless --idle-time=0 --renderer=gl --width=1280 --height=720 --socket=t --debug >/out/weston.log 2>&1 &
sleep 3; export WAYLAND_DISPLAY=t
shot() { rm -f wayland-screenshot*; weston-screenshooter; mv wayland-screenshot*.png /out/$1.png; }
/app --appimage-extract >/dev/null
export APPIMAGE=/app XDG_CONFIG_HOME=/out/config; app=/tmp/squashfs-root/AppRun
command -v clang gcc ld && echo "this system has a compiler: not a clean test"
timeout 8 $app >/out/first.log 2>&1 & sleep 5; shot 1-first; wait $!; echo "first exit $?"
# The disc is the first argument, as if the player had chosen it.
start=$(date +%s); $app /disc.iso >/out/install.log 2>&1 & p=$!
until [ -d $XDG_CONFIG_HOME/strange-machine/program ] || ! kill -0 $p; do sleep 1; done
echo "copied after $(($(date +%s) - start)) s"; sleep 60; shot 2-work
until [ -f $XDG_CONFIG_HOME/strange-machine/program/version ] || ! kill -0 $p; do sleep 1; done
echo "made after $(($(date +%s) - start)) s"; sleep 10; shot 3-launcher
kill $p; wait $p; echo "install exit $?"
timeout 40 $app --launcher.show=false >/out/game.log 2>&1 & sleep 34; shot 4-game; wait $!; echo "game exit $? (124: still running at the end)"
[ ! -e $XDG_CONFIG_HOME/strange-machine/logs/build.log ] || echo "FAILED: the second start made the game again"
for l in $XDG_CONFIG_HOME/strange-machine/logs/*; do echo "$l $(wc -l <$l) lines"; done; grep "Strange Machine" $XDG_CONFIG_HOME/strange-machine/logs/latest.log
grep -hE 'SIGSEGV|crash report' /out/*.log | head -3; ls -la $XDG_CONFIG_HOME/strange-machine $XDG_CONFIG_HOME/strange-machine/program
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
cpus=$(($(nproc) / $#)) first=0
for image in "$@"; do
  name=$(basename "${image//:/-}"); mkdir -p "$out/$name"; rm -rf "$out/$name"/*.png "$out/$name/config"
  test_image "$image" "$name" && podman run --rm --security-opt label=disable --shm-size=2g --network none --device /dev/dri \
    -v "$PWD/out/appimage/StrangeMachine-x86_64.AppImage:/app:ro" -v "$disc:/disc.iso:ro" \
    -v "$out/inside.sh:/inside.sh:ro" -v "$out/$name:/out" "condemned-test-$name" taskset -c $first-$((first + cpus - 1)) bash /inside.sh >"$out/$name/result.txt" 2>&1 &
  first=$((first + cpus))
done
wait
tail -n +1 "$out"/*/result.txt
