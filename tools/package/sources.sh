#!/usr/bin/env bash
# Print a hash of the sources that a package is made of, so that release.sh can tell whether it is up to date.
#
#   tools/package/sources.sh linux|windows|android
#
# What only another system uses does not count.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
case ${1:-} in
  linux) skip='^src/windows/|_windows\.|/windows_|_android\.' ;;
  windows) skip='_android\.' ;;
  android) skip='^src/windows/|_windows\.|/windows_' ;;
  *) sed -n '2,6p' "$0"; exit 2 ;;
esac
git ls-files src CMakeLists.txt condemned_manifest.toml CREDITS.md LICENSE | grep -vE "$skip" | LC_ALL=C sort |
  xargs -d '\n' sha256sum | sha256sum | cut -c1-32
