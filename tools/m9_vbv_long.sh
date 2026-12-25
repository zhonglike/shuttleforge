#!/usr/bin/env bash
# M9 long-form VBV + cut-keyframe verification (2026-12-25,
# 5th cut). Encodes the advance5 demo's 240 PPM frames
# (10 s @24fps, hard cuts at frames 72/168, complexity
# spike seconds 4-6) with plan+cut-driven ffmpeg args,
# then reconciles ffprobe packet accounting:
#   - keyframe indices == plan I-grid union cut frames
#   - sliding 1 s window bit sum <= maxrate (3 Mbps)
#   - token bucket (bufsize 0.8 Mbit strict profile,
#     drain maxrate) never
#     overflows -- same model as check_vbv in
#     include/weftforge/render/m8_m11_advance5.h
# Usage: tools/m9_vbv_long.sh <frames_dir> <evidence_dir>
set -euo pipefail
FRAMES="${1:?usage: m9_vbv_long.sh <frames_dir> <evidence_dir>}"
EVIDENCE="${2:?usage: m9_vbv_long.sh <frames_dir> <evidence_dir>}"
mkdir -p "$EVIDENCE"
ARGS_LINE="$(head -1 "$FRAMES/ffmpeg_args.txt")"
# shellcheck disable=SC2086
eval "ffmpeg -y -v error -framerate 24 -i \"$FRAMES/frame_%04d.ppm\" \
  $ARGS_LINE \"$EVIDENCE/m9_vbv_long.mp4\""
ffprobe -v error -select_streams v:0 \
  -show_entries frame=pict_type,pkt_size \
  -of csv=p=0 "$EVIDENCE/m9_vbv_long.mp4" \
  > "$EVIDENCE/m9_vbv_frames.csv"
python3 - "$FRAMES/ffmpeg_args.txt" "$EVIDENCE" <<'PYEOF'
import pathlib, sys
meta = {}
for line in pathlib.Path(sys.argv[1]).read_text().splitlines()[1:]:
    parts = line.split()
    if parts:
        meta[parts[0]] = parts[1:]
expect_keys = [int(x) for x in meta["expected_keyframes"]]
maxrate = int(meta["maxrate_bps"][0])
bufsize = int(meta["bufsize_bits"][0])
rows = [l.strip().split(",") for l in
        pathlib.Path(sys.argv[2], "m9_vbv_frames.csv")
        .read_text().splitlines() if l.strip()]
types = [r[1] for r in rows]
bits = [int(r[0]) * 8 for r in rows]
keys = [i for i, t in enumerate(types) if t == "I"]
fps, win = 24, 24
max_window, worst = 0, -1
for i in range(len(bits)):
    s = sum(bits[max(0, i - win + 1):i + 1])
    if i + 1 >= win and s > max_window:
        max_window, worst = s, i + 1 - win
bucket, max_bucket, overflow = 0.0, 0.0, -1
drain = maxrate / fps
for i, b in enumerate(bits):
    bucket = max(0.0, bucket - drain) + b
    max_bucket = max(max_bucket, bucket)
    if bucket > bufsize and overflow < 0:
        overflow = i
mean_bps = sum(bits) * fps / len(bits)
spike = sum(bits[96:144]) * fps / 48
calm = sum(bits[0:72]) * fps / 72
report = (
    f"frames={len(bits)} keyframes={keys} expect={expect_keys}\n"
    f"max_1s_window_bps={max_window} worst_start_frame={worst} "
    f"maxrate={maxrate} window_ok={max_window <= maxrate}\n"
    f"max_bucket_bits={int(max_bucket)} bufsize={bufsize} "
    f"overflow_frame={overflow}\n"
    f"mean_bps={int(mean_bps)} spike_4_6s_bps={int(spike)} "
    f"calm_0_3s_bps={int(calm)}\n")
print(report, end="")
pathlib.Path(sys.argv[2], "m9_vbv_check.txt").write_text(report)
assert len(bits) == 240, len(bits)
assert keys == expect_keys, (keys, expect_keys)
assert max_window <= maxrate, (max_window, maxrate)
assert overflow < 0, overflow
print("M9_VBV_LONG OK keyframes + per-second VBV verified")
PYEOF
