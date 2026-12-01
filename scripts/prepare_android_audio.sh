#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SRC_AUDIO="$ROOT_DIR/assets/audio"
DST_AUDIO="$ROOT_DIR/android/assets/audio"

if [[ ! -d "$SRC_AUDIO/sfx" || ! -d "$SRC_AUDIO/music" ]]; then
    echo "Error: expected $SRC_AUDIO/sfx and $SRC_AUDIO/music" >&2
    exit 1
fi

rm -rf "$DST_AUDIO"
mkdir -p "$DST_AUDIO/sfx" "$DST_AUDIO/music"

# Copy only canonical sfx/ and music/ (skips duplicate engine/, environment/, impacts/, vehicle/ dirs)
cp -a "$SRC_AUDIO/sfx/." "$DST_AUDIO/sfx/"
cp -a "$SRC_AUDIO/music/." "$DST_AUDIO/music/"

echo "Prepared deduplicated Android audio assets in $DST_AUDIO:"
du -sh "$DST_AUDIO" "$DST_AUDIO/sfx" "$DST_AUDIO/music"
