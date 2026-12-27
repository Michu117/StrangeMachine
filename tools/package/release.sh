#!/usr/bin/env bash
# Upload the tested packages for Linux and Windows as a GitHub release of the commit that is checked out.
#
#   tools/package/release.sh VERSION NOTES.md        for example v0.5.0
#
# Run package.sh and test.sh before, and tools/windows/package.sh. Everything must be committed and pushed.
# The packages must not contain the compiled game, see docs/licensing.md.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
[ $# -eq 2 ] && [ -f "$2" ] || { sed -n '2,7p' "$0"; exit 2; }
[ -z "$(git status --porcelain)" ] || { echo "release.sh: commit your changes first" >&2; exit 1; }
git fetch -q
[ "$(git rev-parse HEAD)" = "$(git rev-parse '@{upstream}')" ] || { echo "release.sh: push first" >&2; exit 1; }
[ "$1" = "v$(sed -n 's/.*kVersion = "\(.*\)".*/\1/p' src/version.h)" ] ||
  { echo "release.sh: src/version.h has another version" >&2; exit 1; }
files=(out/appimage/StrangeMachine-x86_64.AppImage out/win/StrangeMachine-windows-x64.exe)
for file in "${files[@]}"; do
  [ -f "$file" ] || { echo "release.sh: $file is missing, make the package first" >&2; exit 1; }
  # Releases have no game code. Each package.sh leaves this mark only for a package without it.
  [ -f "$(dirname "$file")/no-game-code" ] ||
    { echo "release.sh: $file may contain the compiled game, see docs/packaging.md" >&2; exit 1; }
  # What only Windows uses does not change the AppImage.
  others=(); [[ $file != *.AppImage ]] || others=(-not -path 'src/windows/*' -not -name '*_windows.*' -not -name 'windows_*')
  [ -z "$(find src CMakeLists.txt condemned_manifest.toml -type f "${others[@]}" -newer "$file")" ] ||
    { echo "release.sh: the sources are newer than $file, make the package again" >&2; exit 1; }
done
sha256sum "${files[@]}" | sed 's# out/.*/# #' >out/SHA256SUMS
gh release create "$1" "${files[@]}" out/SHA256SUMS --target "$(git rev-parse HEAD)" \
  --title "Strange Machine $1" --notes-file "$2" --prerelease
