#!/usr/bin/env bash
# M9 real-capture-frame chain (2026-12-25, eighth cut):
# software-renderer captured frames -> SHA manifest build +
# verify (+ tamper named-reject) -> plan/budget reallocation
# (in the demo) -> ffmpeg strict-VBV encode -> ffprobe frame
# / keyframe grid -> framemd5 decode count -> deterministic
# re-encode byte-identity -> sliding 1s window bitrate check.
# CPU only, 160x90 proof size; real GPU / hardware encode
# NOT_VERIFIED. Usage: tools/m9_capture_chain.sh [workdir]
set -euo pipefail
cd "$(dirname "$0")/.."
WORK="${1:-/tmp/m9_capture_chain_work}"
mkdir -p "$WORK/frames"

g++ -std=c++20 -O1 -Wall -Wextra -I include \
  tools/m9_capture_chain_demo.cpp -o "$WORK/m9_capture_chain"
"$WORK/m9_capture_chain" "$WORK/frames" | tee "$WORK/demo.log"

python3 - "$WORK" <<'PYEOF'
import glob, hashlib, json, os, sys
sys.path.insert(0, "tools")
import m9_capture_manifest as mm
work = sys.argv[1]
paths = sorted(glob.glob(os.path.join(work, "frames", "frame_*.ppm")))
assert len(paths) == 240, len(paths)
frames = [(i, i / 24.0, open(p, "rb").read())
          for i, p in enumerate(paths)]
manifest = mm.build_manifest(frames, 24.0)
n = mm.verify_manifest(manifest, {i: d for i, _, d in frames})
assert n == 240
with open(os.path.join(work, "manifest.json"), "w") as f:
    json.dump(manifest, f)
# Tamper one frame: verify must named-reject, never skip.
bad = {i: d for i, _, d in frames}
bad[100] = bad[100][:-1] + bytes([bad[100][-1] ^ 0xFF])
try:
    mm.verify_manifest(manifest, bad)
    raise SystemExit("tamper NOT caught")
except mm.ManifestError as e:
    print(f"manifest tamper named-reject: {e.code}")
print(f"M9_MANIFEST_OK frames={n} "
      f"sha256_frame0={manifest['frames'][0]['sha256'][:16]}...")
PYEOF

encode() {
  ffmpeg -v error -y -framerate 24 \
    -i "$WORK/frames/frame_%04d.ppm" \
    -c:v libx264 -pix_fmt yuv420p -r 24 \
    -b:v 2000000 -maxrate 3000000 -bufsize 800000 \
    -g 48 -keyint_min 48 -sc_threshold 0 \
    -x264-params threads=1 -movflags +faststart "$1"
}
encode "$WORK/capture_chain.mp4"
encode "$WORK/capture_chain_re.mp4"
H1=$(sha256sum "$WORK/capture_chain.mp4" | cut -d' ' -f1)
H2=$(sha256sum "$WORK/capture_chain_re.mp4" | cut -d' ' -f1)
[ "$H1" = "$H2" ] || { echo "re-encode NOT byte-identical"; exit 1; }
echo "re-encode byte-identical sha256=$H1"

ffprobe -v error -select_streams v:0 -count_frames \
  -show_entries stream=nb_read_frames,width,height,r_frame_rate \
  -of default=noprint_wrappers=1 "$WORK/capture_chain.mp4" \
  | tee "$WORK/probe.txt"
grep -q "nb_read_frames=240" "$WORK/probe.txt"

ffmpeg -v error -i "$WORK/capture_chain.mp4" -f framemd5 \
  "$WORK/framemd5.txt"
MD5_COUNT=$(grep -vc '^#' "$WORK/framemd5.txt")
[ "$MD5_COUNT" = "240" ] || { echo "framemd5 count $MD5_COUNT"; exit 1; }
echo "framemd5 frames=$MD5_COUNT"

python3 - "$WORK" <<'PYEOF'
import subprocess, sys
work = sys.argv[1]
out = subprocess.check_output(
    ["ffprobe", "-v", "error", "-select_streams", "v:0",
     "-show_entries", "packet=pts_time,size,flags",
     "-of", "csv=p=0", f"{work}/capture_chain.mp4"], text=True)
packets = []
keys = []
for line in out.strip().splitlines():
    parts = line.split(",")
    pts, size, flags = float(parts[0]), int(parts[1]), parts[2]
    packets.append((pts, size))
    if "K" in flags:
        keys.append(round(pts * 24))
assert keys == [0, 48, 96, 144, 192], keys
worst = 0
for t0, _ in packets:
    bits = sum(s * 8 for t, s in packets if t0 <= t < t0 + 1.0)
    worst = max(worst, bits)
print(f"keyframe grid exact {keys}")
print(f"worst sliding 1s window bits={worst} "
      f"({worst/1e6:.3f} Mbps, maxrate 3.000)")
assert worst <= 3_000_000, worst
total = sum(s * 8 for _, s in packets)
print(f"encoded total bits={total} avg={total/10/1e6:.3f} Mbps "
      f"(target 2.000, 10s)")
print("M9_CAPTURE_CHAIN_SH_OK")
PYEOF
cp "$WORK/frames/plan_table.csv" "$WORK/frames/capture_meta.txt" \
   "$WORK/" 2>/dev/null || true
ls -l "$WORK/capture_chain.mp4"
