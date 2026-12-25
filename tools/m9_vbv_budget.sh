#!/usr/bin/env bash
# M9 strict-VBV budget re-verification (2026-12-25, 6th
# cut). Encodes the advance6 demo's 240 PPM frames with
# plan+cut-driven strict-profile args, then reconciles:
#   - keyframe indices == plan I-grid union cut frames
#   - sliding 1 s window bit sum <= maxrate (3 Mbps)
#   - measured per-GOP bits (grouped by actual keyframe
#     boundaries) <= strict cap bufsize + maxrate*duration
#     per GOP, overruns named VBV_GOP_MEASURED_OVERRUN
# Usage: tools/m9_vbv_budget.sh <frames_dir> <evidence_dir>
set -euo pipefail
FRAMES="${1:?usage: m9_vbv_budget.sh <frames_dir> <evidence_dir>}"
EVIDENCE="${2:?usage: m9_vbv_budget.sh <frames_dir> <evidence_dir>}"
mkdir -p "$EVIDENCE"
ARGS_LINE="$(head -1 "$FRAMES/ffmpeg_args.txt")"
# shellcheck disable=SC2086
eval "ffmpeg -y -v error -framerate 24 -i \"$FRAMES/frame_%04d.ppm\" \
  $ARGS_LINE \"$EVIDENCE/m9_vbv_budget.mp4\""
ffprobe -v error -select_streams v:0 \
  -show_entries frame=pict_type,pkt_size \
  -of csv=p=0 "$EVIDENCE/m9_vbv_budget.mp4" \
  > "$EVIDENCE/m9_vbv_budget_frames.csv"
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
        pathlib.Path(sys.argv[2], "m9_vbv_budget_frames.csv")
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
lines = [f"frames={len(bits)} keyframes={keys} "
         f"expect={expect_keys}",
         f"max_1s_window_bps={max_window} "
         f"worst_start_frame={worst} maxrate={maxrate} "
         f"window_ok={max_window <= maxrate}"]
violations = []
for gi, begin in enumerate(keys):
    end = keys[gi + 1] if gi + 1 < len(keys) else len(bits)
    measured = sum(bits[begin:end])
    cap = bufsize + round(maxrate * (end - begin) / fps)
    over = measured > cap
    lines.append(
        f"gop{gi} first={begin} frames={end - begin} "
        f"measured={measured} cap={cap} overrun={int(over)}")
    if over:
        violations.append(
            f"VBV_GOP_MEASURED_OVERRUN:gop{gi} "
            f"measured={measured} cap={cap}")
lines += violations
report = "\n".join(lines) + "\n"
print(report, end="")
pathlib.Path(sys.argv[2],
             "m9_vbv_budget_check.txt").write_text(report)
assert len(bits) == 240, len(bits)
assert keys == expect_keys, (keys, expect_keys)
assert max_window <= maxrate, (max_window, maxrate)
assert not violations, violations
print("M9_VBV_BUDGET OK keyframes + per-second window + "
      "per-GOP measured caps verified")
PYEOF
