#!/bin/sh
# stb_vorbis independent validation build. Downloads the
# pinned stb_vorbis.c, verifies SHA-256, generates
# synthetic test oggs with ffmpeg, compiles and runs
# outside the engine build. Not in shipping.
set -eu
COMMIT="21866938dc8288aec83f31bb02e655a0d3847cd7"
SHA256="97a8febc738e6a29fafc8d8bc557c7f17ad3db7ba6544485f59395cc6008b764"
DIR="$(cd "$(dirname "$0")" && pwd)"
WORK="${TMPDIR:-/tmp}/wf-stb-vorbis-probe"
mkdir -p "$WORK"
curl -sL --max-time 120 -o "$WORK/stb_vorbis.c" \
  "https://raw.githubusercontent.com/nothings/stb/$COMMIT/stb_vorbis.c"
echo "$SHA256  $WORK/stb_vorbis.c" | sha256sum -c -
ffmpeg -v error -y -f lavfi -i "sine=frequency=440:sample_rate=22050" \
  -t 1 -ac 1 -c:a libvorbis "$WORK/mono.ogg"
ffmpeg -v error -y -f lavfi -i "sine=frequency=660:sample_rate=48000" \
  -t 1 -ac 2 -c:a libvorbis "$WORK/stereo.ogg"
cc -O2 -std=c99 -Wall -I"$WORK" "$DIR/stb_vorbis_probe.c" \
  -o "$WORK/stb_vorbis_probe" -lm -lpthread
timeout 60 "$WORK/stb_vorbis_probe" "$WORK/mono.ogg" "$WORK/stereo.ogg"
