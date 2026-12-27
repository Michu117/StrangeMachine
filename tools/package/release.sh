#!/usr/bin/env bash
# Upload the tested AppImage as a GitHub release of the commit that is checked out.
#
#   tools/package/release.sh VERSION NOTES.md        for example v0.4.0
#
# Run package.sh and test.sh before. Everything must be committed and pushed. The
# package must not contain the compiled game, see docs/licensing.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -eq 2 ] && [ -f "$2" ] || { sed -n '2,7p' "$0"; exit 2; }
file=out/appimage/StrangeMachine-x86_64.AppImage
[ -f $file ] || { echo "release.sh: run tools/package/package.sh first" >&2; exit 1; }
# Releases have no game code. package.sh leaves this mark only for a package without it.
[ -f out/appimage/no-game-code ] ||
  { echo "release.sh: this AppImage contains the compiled game, see docs/packaging.md" >&2; exit 1; }
[ -z "$(git status --porcelain)" ] || { echo "release.sh: commit your changes first" >&2; exit 1; }
git fetch -q
[ "$(git rev-parse HEAD)" = "$(git rev-parse '@{upstream}')" ] || { echo "release.sh: push first" >&2; exit 1; }
[ -z "$(find src CMakeLists.txt condemned_manifest.toml -newer $file)" ] ||
  { echo "release.sh: the sources are newer than the AppImage, run package.sh again" >&2; exit 1; }
[ "$1" = "v$(sed -n 's/.*kVersion = "\(.*\)".*/\1/p' src/version.h)" ] ||
  { echo "release.sh: src/version.h has another version" >&2; exit 1; }
(cd out/appimage && sha256sum StrangeMachine-x86_64.AppImage >SHA256SUMS)
gh release create "$1" $file out/appimage/SHA256SUMS --target "$(git rev-parse HEAD)" \
  --title "Strange Machine $1" --notes-file "$2" --prerelease
