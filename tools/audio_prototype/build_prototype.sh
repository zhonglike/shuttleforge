#!/bin/sh
# D2 isolated prototype build: downloads the pinned
# miniaudio header, verifies SHA-256, compiles and runs
# outside the engine build. Nothing here enters the
# shipping default path; Null backend is retained.
set -eu
VERSION="0.11.26"
COMMIT="877ea4a7c2601c7b0f2a44e83dfac42e6470fea6"
SHA256="6b376c7fbb1352ba1e0e432ab66069b335ea9405e45cb6c30b97ef0f3c9c3e0e"
DIR="$(cd "$(dirname "$0")" && pwd)"
WORK="${TMPDIR:-/tmp}/wf-miniaudio-prototype"
mkdir -p "$WORK"
curl -sL --max-time 120 -o "$WORK/miniaudio.h" \
  "https://raw.githubusercontent.com/mackron/miniaudio/$COMMIT/miniaudio.h"
echo "$SHA256  $WORK/miniaudio.h" | sha256sum -c -
cc -O2 -std=c99 -Wall -I"$WORK" "$DIR/miniaudio_prototype.c" \
  -o "$WORK/miniaudio_prototype" -lm -lpthread -ldl
"$WORK/miniaudio_prototype"
