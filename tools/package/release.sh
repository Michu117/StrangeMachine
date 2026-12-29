#!/usr/bin/env bash
# Upload the tested packages for Linux, Windows and Android as a GitHub release of the commit that is checked out.
#
#   tools/package/release.sh VERSION NOTES.md        for example v1.0.0
#
# Run package.sh and test.sh before, tools/windows/package.sh, and tools/android/package.sh with KEYSTORE. Everything must be committed and pushed.
# The packages must not contain the compiled game, see docs/licensing.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -eq 2 ] && [ -f "$2" ] || { sed -n '2,7p' "$0"; exit 2; }
[ -z "$(git status --porcelain)" ] || { echo "release.sh: commit your changes first" >&2; exit 1; }
git fetch -q
[ "$(git rev-parse HEAD)" = "$(git rev-parse '@{upstream}')" ] || { echo "release.sh: push first" >&2; exit 1; }
[ "$1" = "v$(sed -n 's/.*kVersion = "\(.*\)".*/\1/p' src/version.h)" ] ||
  { echo "release.sh: src/version.h has another version" >&2; exit 1; }
files=(out/appimage/StrangeMachine-x86_64.AppImage out/win/StrangeMachine-windows-x64.exe out/android/StrangeMachine-android-arm64.apk)
systems=(linux windows android)
for i in 0 1 2; do
  file=${files[i]} mark=$(dirname "${files[i]}")/no-game-code
  [ -f "$file" ] || { echo "release.sh: $file is missing, make the package first" >&2; exit 1; }
  # Releases have no game code. Each package.sh leaves this mark only for a package without it.
  [ -f "$mark" ] || { echo "release.sh: $file may contain the compiled game, see docs/packaging.md" >&2; exit 1; }
  [ "$(cat "$mark")" = "$(tools/package/sources.sh "${systems[i]}")" ] ||
    { echo "release.sh: the sources are not those of $file, make the package again" >&2; exit 1; }
done
sha256sum "${files[@]}" | sed 's# out/.*/# #' >out/SHA256SUMS
gh release create "$1" "${files[@]}" out/SHA256SUMS --target "$(git rev-parse HEAD)" \
  --title "Strange Machine $1" --notes-file "$2"
