#!/usr/bin/env bash
# M9 real-capture-frame chain (2026-12-25, eighth cut):
# software-renderer captured frames -> SHA manifest build +
# verify (+ tamper named-reject) -> plan/budget reallocation
# (in the demo) -> ffmpeg strict-VBV encode -> ffprobe frame
# / keyframe grid -> framemd5 decode count -> deterministic
# re-encode byte-identity -> sliding 1s window bitrate check.
# CPU only; real GPU / hardware encode NOT_VERIFIED.
# Size via M9_WIDTH/M9_HEIGHT env (default 160x90 proof
# size; M9_WIDTH=640 M9_HEIGHT=360 for the ninth-cut
# bitrate-spend re-verification). Frames stay in workdir
# (put it in /tmp for 640x360: ~165MB of PPM).
#
# VBV profile via M9_MAXRATE/M9_BUFSIZE env (bits/s and
# bits; tenth cut). DEFAULT CHANGED in the tenth cut:
# was maxrate=3000000 bufsize=800000, whose VBV bucket
# bound on any sliding 1s window is maxrate+bufsize =
# 3.8Mbps -- above the 3.0Mbps window gate, and the
# ninth-cut 640x360 run measured 3.207Mbps (red, kept in
# docs/reports/m8-m11-advance9-20261225/). The new default
# maxrate=2400000 bufsize=600000 bounds the window at
# exactly 3.0Mbps while keeping the 2.0Mbps average
# target. Chosen over 2700000/300000 by measurement on
# the same 640x360 frames (tenth cut): bucket depth
# matters more than peak for the spike GOP -- 2.4M/600k
# spent avg 1.715Mbps (97% of the old 1.765) at PSNR
# 56.24dB vs source (old 56.57), worst window 2.553Mbps;
# 2.7M/300k spent only 1.502Mbps at 55.62dB. Peak
# headroom over average is 1.2x (was 1.5x), bucket holds
# 0.25s at maxrate. Reproduce the
# old profile with M9_MAXRATE=3000000 M9_BUFSIZE=800000
# (the window gate below then fails again, by design).
# M9_WINDOW_CAP_BPS overrides the sliding-window gate
# (default 3000000). See VbvProfile in
# include/weftforge/render/m8_m11_advance10.h.
#
# Named profile via M9_PROFILE (fifteenth cut, mirrors
# the VbvProfileRegistry in m8_m11_advance15.h):
#   default_2m  bitrate=2000000 maxrate=2400000
#               bufsize=600000; VBV bound 3000000 ==
#               window cap, sliding 1s window
#               guaranteed <= 3.0Mbps. The default.
#   tight_2p5m  bitrate=2500000 maxrate=2800000
#               bufsize=560000; VBV bound 3360000 >
#               window cap 3000000, sliding 1s window
#               <= 3.0Mbps NOT guaranteed (the window
#               gate below may fail, by design; the cap
#               is NOT silently raised for this profile).
# Unknown M9_PROFILE is named-refused
# (M9_PROFILE_UNKNOWN) before anything runs.
# M9_PROFILE=auto (eighteenth cut): the advance17
# encode-profile recommender picks default_2m /
# tight_2p5m from frame-diff complexity statistics
# supplied via M9_COMPLEXITY_MEAN / M9_COMPLEXITY_PEAK
# / M9_FRAME_PAIRS (capture-chain complexity unit
# mean|frame diff|+0.01), window cap from
# M9_WINDOW_CAP_BPS (default 3000000) and optional
# M9_REQUIRE_WINDOW_GUARANTEE=1. Resolution runs the
# advance18 resolver through tools/
# m9_profile_auto_demo.cpp built to
# $M9_PROFILE_AUTO_BIN (default
# /tmp/m9_profile_auto_demo; build:
#   g++ -std=c++20 -Iinclude -O1 -Wall -Wextra \
#     tools/m9_profile_auto_demo.cpp -pthread \
#     -o /tmp/m9_profile_auto_demo
# ). The named selection log (reason band, profile,
# VBV bound vs cap, guarantees_window_cap) is printed
# verbatim; missing statistics / missing resolver /
# recommender refusal are named-refused before
# anything runs, never a silent default fallback.
# Explicit/default modes are unchanged.
# Priority, highest first, per field: explicit
# M9_BITRATE / M9_MAXRATE / M9_BUFSIZE /
# M9_WINDOW_CAP_BPS env > M9_PROFILE values > the
# default_2m values above. So the old env-only usage
# (M9_MAXRATE=3000000 M9_BUFSIZE=800000, no profile)
# behaves exactly as before, and
# M9_PROFILE=tight_2p5m M9_BUFSIZE=200000 keeps the
# tight bitrate/maxrate with a 200k bucket (bound
# 3000000, guarantee restored). M9_DRY_RUN=1 prints
# the resolved mapping and exits 0 without rendering
# or encoding (lightweight profile verification).
# Usage: tools/m9_capture_chain.sh [workdir]
set -euo pipefail
cd "$(dirname "$0")/.."
WORK="${1:-/tmp/m9_capture_chain_work}"
M9_WIDTH="${M9_WIDTH:-160}"
M9_HEIGHT="${M9_HEIGHT:-90}"
M9_PROFILE="${M9_PROFILE:-default_2m}"
M9_PROFILE_RESOLVED="$M9_PROFILE"
case "$M9_PROFILE" in
  default_2m)
    P_BITRATE=2000000; P_MAXRATE=2400000; P_BUFSIZE=600000 ;;
  tight_2p5m)
    P_BITRATE=2500000; P_MAXRATE=2800000; P_BUFSIZE=560000 ;;
  auto)
    M9_PROFILE_AUTO_BIN="${M9_PROFILE_AUTO_BIN:-/tmp/m9_profile_auto_demo}"
    if [ ! -x "$M9_PROFILE_AUTO_BIN" ]; then
      echo "M9_PROFILE_AUTO_RESOLVER_MISSING:" \
           "$M9_PROFILE_AUTO_BIN build:" \
           "g++ -std=c++20 -Iinclude -O1 -Wall -Wextra" \
           "tools/m9_profile_auto_demo.cpp -pthread" \
           "-o $M9_PROFILE_AUTO_BIN" >&2
      exit 2
    fi
    if [ -z "${M9_COMPLEXITY_MEAN:-}" ] || \
       [ -z "${M9_COMPLEXITY_PEAK:-}" ] || \
       [ -z "${M9_FRAME_PAIRS:-}" ]; then
      echo "M9_PROFILE_AUTO_COMPLEXITY_MISSING:" \
           "set M9_COMPLEXITY_MEAN M9_COMPLEXITY_PEAK" \
           "M9_FRAME_PAIRS (refusing silent default" \
           "fallback)" >&2
      exit 2
    fi
    AUTO_ARGS="--mode auto"
    AUTO_ARGS="$AUTO_ARGS --complexity-mean $M9_COMPLEXITY_MEAN"
    AUTO_ARGS="$AUTO_ARGS --complexity-peak $M9_COMPLEXITY_PEAK"
    AUTO_ARGS="$AUTO_ARGS --frame-pairs $M9_FRAME_PAIRS"
    AUTO_ARGS="$AUTO_ARGS --window-cap-bps ${M9_WINDOW_CAP_BPS:-3000000}"
    if [ "${M9_REQUIRE_WINDOW_GUARANTEE:-}" = "1" ]; then
      AUTO_ARGS="$AUTO_ARGS --require-window-guarantee"
    fi
    # Named selection log printed verbatim; the last
    # M9_PROFILE_RESOLVED line carries the mapping.
    if ! AUTO_OUT="$("$M9_PROFILE_AUTO_BIN" $AUTO_ARGS)"; then
      echo "M9_PROFILE_AUTO_RESOLVE_FAILED" >&2
      exit 2
    fi
    echo "$AUTO_OUT"
    RESOLVED_LINE="$(echo "$AUTO_OUT" | \
      grep '^M9_PROFILE_RESOLVED ' | tail -n 1)"
    M9_PROFILE_RESOLVED="$(echo "$RESOLVED_LINE" | \
      sed -n 's/.*profile=\([^ ]*\).*/\1/p')"
    P_BITRATE="$(echo "$RESOLVED_LINE" | \
      sed -n 's/.*bitrate=\([0-9]*\).*/\1/p')"
    P_MAXRATE="$(echo "$RESOLVED_LINE" | \
      sed -n 's/.*maxrate=\([0-9]*\).*/\1/p')"
    P_BUFSIZE="$(echo "$RESOLVED_LINE" | \
      sed -n 's/.*bufsize=\([0-9]*\).*/\1/p')"
    case "$M9_PROFILE_RESOLVED" in
      default_2m|tight_2p5m) ;;
      *)
        echo "M9_PROFILE_AUTO_RESOLVED_UNKNOWN:" \
             "$M9_PROFILE_RESOLVED" >&2
        exit 2 ;;
    esac
    ;;
  *)
    echo "M9_PROFILE_UNKNOWN: $M9_PROFILE" \
         "known=default_2m,tight_2p5m,auto" >&2
    exit 2 ;;
esac
M9_BITRATE="${M9_BITRATE:-$P_BITRATE}"
M9_MAXRATE="${M9_MAXRATE:-$P_MAXRATE}"
M9_BUFSIZE="${M9_BUFSIZE:-$P_BUFSIZE}"
M9_WINDOW_CAP_BPS="${M9_WINDOW_CAP_BPS:-3000000}"
for v in "$M9_WIDTH" "$M9_HEIGHT" "$M9_BITRATE" \
         "$M9_MAXRATE" "$M9_BUFSIZE" "$M9_WINDOW_CAP_BPS"; do
  case "$v" in
    ''|*[!0-9]*)
      echo "M9_CHAIN_ENV_NOT_A_NONNEGATIVE_INTEGER: $v" >&2
      exit 2 ;;
  esac
done
if [ "$M9_BITRATE" -eq 0 ] || [ "$M9_MAXRATE" -eq 0 ] || \
   [ "$M9_BUFSIZE" -eq 0 ] || \
   [ "$M9_WINDOW_CAP_BPS" -eq 0 ]; then
  echo "M9_CHAIN_VBV_PROFILE_INVALID:" \
       "bitrate/maxrate/bufsize/cap must be > 0" >&2
  exit 2
fi
if [ "$M9_MAXRATE" -lt "$M9_BITRATE" ]; then
  echo "M9_CHAIN_VBV_PROFILE_INVALID: maxrate $M9_MAXRATE" \
       "below bitrate $M9_BITRATE" >&2
  exit 2
fi
M9_VBV_BOUND=$((M9_MAXRATE + M9_BUFSIZE))
if [ "$M9_VBV_BOUND" -le "$M9_WINDOW_CAP_BPS" ]; then
  M9_WINDOW_GUARANTEED=yes
else
  M9_WINDOW_GUARANTEED=no
fi
echo "vbv profile=$M9_PROFILE" \
     "resolved_profile=$M9_PROFILE_RESOLVED" \
     "bitrate=$M9_BITRATE" \
     "maxrate=$M9_MAXRATE bufsize=$M9_BUFSIZE" \
     "window_bound=$M9_VBV_BOUND" \
     "window_cap=$M9_WINDOW_CAP_BPS" \
     "window_guaranteed=$M9_WINDOW_GUARANTEED"
if [ "$M9_VBV_BOUND" -gt "$M9_WINDOW_CAP_BPS" ]; then
  echo "VBV_WINDOW_BOUND_EXCEEDS_CAP: bound=$M9_VBV_BOUND" \
       "cap=$M9_WINDOW_CAP_BPS suggested_bufsize_max=" \
       "$((M9_WINDOW_CAP_BPS - M9_MAXRATE)) (encoding" \
       "anyway; the measured window gate decides)"
fi
if [ -n "${M9_DRY_RUN:-}" ]; then
  echo "M9_DRY_RUN_OK profile=$M9_PROFILE" \
       "resolved_profile=$M9_PROFILE_RESOLVED" \
       "bitrate=$M9_BITRATE maxrate=$M9_MAXRATE" \
       "bufsize=$M9_BUFSIZE window_bound=$M9_VBV_BOUND" \
       "window_cap=$M9_WINDOW_CAP_BPS" \
       "window_guaranteed=$M9_WINDOW_GUARANTEED"
  exit 0
fi
mkdir -p "$WORK/frames"
echo "capture size ${M9_WIDTH}x${M9_HEIGHT} frames=240 fps=24"

if [ -n "${M9_RERENDER_SHADER_DIR:-}" ]; then
  # Twelfth cut: per-frame true re-render (U_TIME push
  # constant, wave phase + cloud drift), static camera.
  # Shader dir must hold SPIR-V generated at M9_WIDTH x
  # M9_HEIGHT (TRI_W/TRI_H). Frames may be pre-rendered in
  # segments into $WORK/frames; set M9_RERENDER_SKIP=1 to
  # only finalize plan/meta from existing PPMs.
  if [ -n "${M9_RERENDER_SKIP:-}" ]; then
    M9_RERENDER_RANGE=0:0 M9_RERENDER_FINALIZE=1 \
      python3 tools/m9_rerender_frames.py "$WORK/frames" \
        "$M9_RERENDER_SHADER_DIR" "$M9_WIDTH" "$M9_HEIGHT" \
      | tee "$WORK/demo.log"
  else
    python3 tools/m9_rerender_frames.py "$WORK/frames" \
      "$M9_RERENDER_SHADER_DIR" "$M9_WIDTH" "$M9_HEIGHT" \
      | tee "$WORK/demo.log"
  fi
elif [ -n "${M9_BEACH_PNG:-}" ]; then
  # Eleventh cut: real beach-content frames (pan-crop over
  # one engine render, disclosed in capture_meta.txt)
  # instead of the synthetic-scene demo.
  python3 tools/m9_beach_frames.py "$WORK/frames" \
    "$M9_BEACH_PNG" "$M9_WIDTH" "$M9_HEIGHT" \
    | tee "$WORK/demo.log"
else
  g++ -std=c++20 -O1 -Wall -Wextra -I include \
    tools/m9_capture_chain_demo.cpp -o "$WORK/m9_capture_chain"
  "$WORK/m9_capture_chain" "$WORK/frames" "$M9_WIDTH" "$M9_HEIGHT" \
    | tee "$WORK/demo.log"
fi

python3 - "$WORK" <<'PYEOF'
import glob, hashlib, json, os, sys
sys.path.insert(0, "tools")
import m9_capture_manifest as mm
work = sys.argv[1]
paths = sorted(glob.glob(os.path.join(work, "frames", "frame_*.ppm")))
assert len(paths) == 240, len(paths)
# Stream frames one at a time (640x360x240 PPM is ~165MB;
# never hold the whole capture in RAM).
manifest = mm.build_manifest(
    ((i, i / 24.0, open(p, "rb").read())
     for i, p in enumerate(paths)), 24.0)
class FrameFiles:
    def __iter__(self):
        return iter(range(len(paths)))
    def __getitem__(self, i):
        return open(paths[i], "rb").read()
n = mm.verify_manifest(manifest, FrameFiles())
assert n == 240
with open(os.path.join(work, "manifest.json"), "w") as f:
    json.dump(manifest, f)
# Tamper one frame: verify must named-reject, never skip.
class Tampered(FrameFiles):
    def __getitem__(self, i):
        d = super().__getitem__(i)
        return d[:-1] + bytes([d[-1] ^ 0xFF]) if i == 100 else d
bad = Tampered()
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
    -b:v "$M9_BITRATE" -maxrate "$M9_MAXRATE" -bufsize "$M9_BUFSIZE" \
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
grep -q "width=$M9_WIDTH" "$WORK/probe.txt"
grep -q "height=$M9_HEIGHT" "$WORK/probe.txt"

ffmpeg -v error -i "$WORK/capture_chain.mp4" -f framemd5 \
  "$WORK/framemd5.txt"
MD5_COUNT=$(grep -vc '^#' "$WORK/framemd5.txt")
[ "$MD5_COUNT" = "240" ] || { echo "framemd5 count $MD5_COUNT"; exit 1; }
echo "framemd5 frames=$MD5_COUNT"

python3 - "$WORK" "$M9_WINDOW_CAP_BPS" "$M9_MAXRATE" \
  "$M9_BUFSIZE" "$M9_BITRATE" "$M9_PROFILE" <<'PYEOF'
import subprocess, sys
work = sys.argv[1]
cap = int(sys.argv[2]); maxrate = int(sys.argv[3])
bufsize = int(sys.argv[4])
bitrate = int(sys.argv[5]); profile = sys.argv[6]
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
      f"({worst/1e6:.3f} Mbps, cap {cap/1e6:.3f}, "
      f"maxrate {maxrate/1e6:.3f}, bufsize {bufsize}, "
      f"vbv bound {(maxrate+bufsize)/1e6:.3f})")
assert worst <= cap, worst
total = sum(s * 8 for _, s in packets)
print(f"encoded total bits={total} avg={total/10/1e6:.3f} Mbps "
      f"(profile {profile}, target {bitrate/1e6:.3f}, 10s)")
print("M9_CAPTURE_CHAIN_SH_OK")
PYEOF
cp "$WORK/frames/plan_table.csv" "$WORK/frames/capture_meta.txt" \
   "$WORK/" 2>/dev/null || true
ls -l "$WORK/capture_chain.mp4"
