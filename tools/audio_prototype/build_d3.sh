#!/bin/sh
# D3 isolated validation build (see miniaudio_d3.c).
# Downloads pinned header, verifies SHA-256, compiles
# outside the engine build. Not in shipping default.
set -eu
COMMIT="877ea4a7c2601c7b0f2a44e83dfac42e6470fea6"
SHA256="6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e"
DIR="$(cd "$(dirname "$0")" && pwd)"
WORK="${TMPDIR:-/tmp}/wf-miniaudio-prototype"
mkdir -p "$WORK"
curl -sL --max-time 120 -o "$WORK/miniaudio.h" \
  "https://raw.githubusercontent.com/mackron/miniaudio/$COMMIT/miniaudio.h"
echo "$SHA256  $WORK/miniaudio.h" | sha256sum -c -
cc -O2 -std=c99 -Wall -I"$WORK" "$DIR/miniaudio_d3.c" \
  -o "$WORK/miniaudio_d3" -lm -lpthread -ldl
for b in alsa pulseaudio jack null; do
  echo "== backend $b =="
  timeout 60 "$WORK/miniaudio_d3" "$b" 2>/dev/null || echo "backend $b exit=$? (crash/failure recorded, isolated)"
done
