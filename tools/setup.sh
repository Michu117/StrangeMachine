#!/usr/bin/env bash
# Prepare and build everything from a clean clone, on Linux x64.
#
#   tools/setup.sh /path/to/disc.iso      first run
#   tools/setup.sh                        later runs, once game/ exists
#
# Steps: check tools, build the pinned SDK, extract the disc, build the game.
# Finished steps are skipped. JOBS=<n> overrides the number of parallel jobs.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
root=$PWD
sdk_tag=v0.16.0
sdk_commit=f46d2b82
xex_sha256=9d2dbd7a709b68f587e59564819315f3955585b91a533ddae241cc832da59fcf
sdk=$root/refs/rexglue-sdk
prefix=$sdk/out/install/linux-amd64
iso=${1:-}

say() { printf '\n== %s\n' "$*"; }
die() { printf 'setup: %s\n' "$*" >&2; exit 1; }

case $iso in -h|--help) sed -n '2,8p' "$0"; exit 0 ;; esac
[[ $root != *[[:space:]\&]* ]] || die "the project path must not contain spaces or '&': $root"
[ -z "$iso" ] || [ -f "$iso" ] || die "disc image not found: $iso"
[ -n "$iso" ] || [ -f game/default.xex ] || die "pass the path of your Xbox 360 disc image"

say "Checking tools"
for t in git cmake ninja clang clang++ lld pkg-config sha256sum; do
  command -v "$t" >/dev/null || die "missing tool: $t (see docs/building.md)"
done
clang_major=$(clang -dumpversion | cut -d. -f1)
[ "$clang_major" -ge 20 ] || die "Clang 20 or newer is required, found $clang_major"
missing=()
for m in gtk+-3.0 xscrnsaver xcursor xi xrandr xfixes xtst wayland-protocols \
         libdecor-0 alsa libpulse libpipewire-0.3 egl; do
  pkg-config --exists "$m" || missing+=("$m")
done
[ ${#missing[@]} -eq 0 ] || die "missing development packages: ${missing[*]} (see docs/building.md)"

# About 2 GB of memory per compiler process, and leave two threads free.
if [ -z "${JOBS:-}" ]; then
  mem=$(awk '/MemAvailable/ {print int($2 / 2097152)}' /proc/meminfo)
  cpu=$(($(nproc) - 2))
  JOBS=$((mem < cpu ? mem : cpu))
  [ "$JOBS" -ge 1 ] || JOBS=1
fi
echo "parallel jobs: $JOBS"

if [ ! -d "$sdk/.git" ]; then
  say "Cloning ReXGlue SDK $sdk_tag"
  git -c advice.detachedHead=false clone --depth 1 --branch "$sdk_tag" \
    --recurse-submodules --shallow-submodules https://github.com/rexglue/rexglue-sdk "$sdk"
fi
case $(git -C "$sdk" rev-parse HEAD) in
  "$sdk_commit"*) ;;
  *) die "refs/rexglue-sdk is not at the pinned commit $sdk_commit ($sdk_tag)" ;;
esac
if [ ! -f "$prefix/.setup-complete" ]; then
  say "Building the SDK"
  (cd "$sdk" && cmake --preset linux-amd64)
  cmake --build "$sdk/out/build/linux-amd64" --config Release --target install --parallel "$JOBS"
  touch "$prefix/.setup-complete"
fi

if [ ! -f game/default.xex ]; then
  say "Extracting the disc image"
  rm -rf game.partial
  "$prefix/bin/rexglue" vfs dump "$iso" game.partial
  [ -f game.partial/default.xex ] || die "the image has no default.xex"
  mv -T game.partial game
fi
say "Checking default.xex"
echo "$xex_sha256  game/default.xex" | sha256sum --check --quiet ||
  die "game/default.xex is not the supported version (USA, Europe disc)"

say "Building the game"
cmake --preset linux-amd64 -DCMAKE_PREFIX_PATH="$prefix"
cmake --build --preset linux-amd64-release --parallel "$JOBS"
say "Done: out/build/linux-amd64/Release/condemned"
