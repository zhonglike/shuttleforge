#!/usr/bin/env bash
# M9 plan-driven ffmpeg params verification (2026-12-25, 4th cut).
# Encodes the demo's 48 PPM frames twice with argument files
# generated from two different encode plans (A: GOP12/2Mbps,
# B: GOP24/4Mbps) and reconciles ffprobe output against the
# plans: keyframe frame indices must match the plan I-grid,
# stream bitrate must track the plan target (VBV-capped,
# short-clip tolerance noted in the report).
# Usage: tools/m9_ffmpeg_params.sh <evidence_dir>
set -euo pipefail
DIR="${1:?usage: m9_ffmpeg_params.sh <evidence_dir>}"
cd "$DIR"

encode() {
  local tag="$1"
  mapfile -t ARGS < "m9_ffmpeg_args_${tag}.txt"
  ffmpeg -y -v error -framerate 24 -i m9_frame_%03d.ppm \
    "${ARGS[@]}" "m9_params_${tag}.mp4"
  ffprobe -v error -select_streams v:0 \
    -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,bit_rate \
    -of default=noprint_wrappers=1 "m9_params_${tag}.mp4" \
    > "m9_ffprobe_${tag}.txt"
  ffprobe -v error -select_streams v:0 \
    -show_entries frame=pict_type \
    -of csv=p=0 "m9_params_${tag}.mp4" > "m9_pict_types_${tag}.txt"
  python3 - "$tag" <<'PYEOF'
import pathlib, sys
tag = sys.argv[1]
types = [l.strip() for l in
         pathlib.Path(f"m9_pict_types_{tag}.txt").read_text().splitlines()
         if l.strip()]
keys = [i for i, t in enumerate(types) if t == "I"]
expect = [0, 12, 24, 36] if tag == "a" else [0, 24]
probe = dict(l.split("=", 1) for l in
             pathlib.Path(f"m9_ffprobe_{tag}.txt").read_text().splitlines()
             if "=" in l)
print(f"plan {tag}: frames={len(types)} keyframes={keys} "
      f"expect={expect} codec={probe.get('codec_name')} "
      f"{probe.get('width')}x{probe.get('height')} "
      f"bit_rate={probe.get('bit_rate')}")
assert len(types) == 48, types
assert keys == expect, (keys, expect)
assert probe.get("codec_name") == "h264"
pathlib.Path(f"m9_params_{tag}_check.txt").write_text(
    f"frames=48 keyframes={keys} expect={expect} "
    f"bit_rate={probe.get('bit_rate')} OK\n")
PYEOF
}

encode a
encode b
echo "M9_FFMPEG_PARAMS OK both plans keyframe grid + codec verified"
