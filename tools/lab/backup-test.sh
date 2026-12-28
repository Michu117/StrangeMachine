#!/usr/bin/env bash
# Test the backup of the progress on a copy of the saved games in user/user, which is only read.
set -eu
cd "$(dirname "$0")/../.."
cmake --build --preset linux-amd64-release --parallel 8 --target condemned-backup-test | tail -1
work=$(mktemp -d out/lab/backup.XXXXXX)
trap 'chmod -R u+w "$work"; rm -rf "$work"' EXIT
mkdir "$work/in"
cp -r user/user/{B13EBABEBABEBABE,534507D2,achievements} "$work/in/"
out/build/linux-amd64/Release/condemned-backup-test "$work/in" "$work/run"
unzip -tq "$work/run/backup.zip"
