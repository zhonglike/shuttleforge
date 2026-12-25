#!/usr/bin/env bash
# M9 real-frame chain (2026-12-25, third cut):
# real rendered PPM frames -> manifest (real SHA-256) with
# embedded encode plan -> ffmpeg H.264 encode -> framemd5
# -> simulated missing+corrupt frames -> resume
# classification against the embedded plan (GOP-expanded)
# -> restore -> re-encode -> framemd5 must match exactly.
# Usage: tools/m9_real_chain.sh <evidence_dir>
set -euo pipefail
DIR="${1:?evidence dir required}"
cd "$(dirname "$0")/.."

echo "== python manifest validate (plan + frame hashes) =="
python3 - "$DIR" <<'PY'
import json, sys, hashlib, pathlib
sys.path.insert(0, "tools")
import m9_capture_manifest as m9
d = pathlib.Path(sys.argv[1])
manifest = json.loads((d / "m9_real_manifest.json").read_text())
m9.validate_manifest(manifest)
frames = {}
for i in range(manifest["frame_count"]):
    frames[i] = (d / f"m9_frame_{i:03d}.ppm").read_bytes()
verified = m9.verify_manifest(manifest, frames)
print(f"validate ok frames={manifest['frame_count']} verified={verified}")
assert verified == manifest["frame_count"]
PY

encode() {
  ffmpeg -y -v error -framerate 24 -i "$DIR/m9_frame_%03d.ppm" \
    -c:v libx264 -pix_fmt yuv420p -g 12 -b:v 2M \
    -x264-params deterministic=1:threads=1 "$1"
}
echo "== ffmpeg encode (GOP 12 = plan) =="
encode "$DIR/m9_real_chain.mp4"
ffmpeg -y -v error -i "$DIR/m9_real_chain.mp4" -f framemd5 \
  "$DIR/m9_framemd5.txt"
grep -c "^0," "$DIR/m9_framemd5.txt" | sed 's/^/framemd5 lines=/'

echo "== resume: frame 13 missing, frame 5 corrupt =="
python3 - "$DIR" <<'PY'
import json, sys, pathlib
sys.path.insert(0, "tools")
import m9_capture_manifest as m9
d = pathlib.Path(sys.argv[1])
manifest = json.loads((d / "m9_real_manifest.json").read_text())
frames = {}
for i in range(manifest["frame_count"]):
    if i == 13:
        continue  # missing
    data = (d / f"m9_frame_{i:03d}.ppm").read_bytes()
    if i == 5:
        data = data[:-16] + b"\x00" * 16  # corrupt tail
    frames[i] = data
plan = m9.resume_encode_plan(manifest, frames)
print("resume:", plan)
# GOP=12: corrupt 5 expands to 0..11, missing 13 to 12..23
assert plan["frames_to_encode"] == list(range(24)), plan
print("resume GOP expansion ok: both GOPs flagged for re-encode")
PY

echo "== re-encode after restore, framemd5 must match =="
encode "$DIR/m9_real_chain_reencode.mp4"
ffmpeg -y -v error -i "$DIR/m9_real_chain_reencode.mp4" -f framemd5 \
  "$DIR/m9_framemd5_reencode.txt"
if cmp -s "$DIR/m9_framemd5.txt" "$DIR/m9_framemd5_reencode.txt"; then
  echo "framemd5 identical: deterministic re-encode verified"
else
  echo "framemd5 MISMATCH" >&2
  exit 1
fi
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames \
  -of default=noprint_wrappers=1 "$DIR/m9_real_chain.mp4"
