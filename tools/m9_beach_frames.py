#!/usr/bin/env python3
"""M9 beach-content frames (2026-12-25, eleventh cut).

Derives 240 capture frames at the requested size from ONE
real engine render (the M8 v9 1920x1080 llvmpipe beach
still) by a moving crop window: slow sinusoidal pan,
frames 96-143 fast pan (complexity spike, same layout as
the synthetic capture demo), slight vertical bob. This is
real rendered beach content (sand grain / ocean / cloud
detail), NOT synthetic colour blocks -- but it is a pan
over a single still, NOT 240 independently re-rendered
frames; disclosed as such wherever the numbers are used.
Per-frame complexity is measured from actual pixel deltas
and the GOP budget table uses the same cap + water-filling
reallocation shape as the C++ chain (cap 6.8Mbit/GOP).

Usage: m9_beach_frames.py <out_dir> <png> [width height]
"""
import math
import pathlib
import sys

import numpy as np
from PIL import Image

FRAMES = 240
GOP = 48
CAP_BITS = 6_800_000
TOTAL_BITS = 20_000_000  # 2Mbps x 10s


def main():
    out = pathlib.Path(sys.argv[1])
    src = Image.open(sys.argv[2]).convert("RGB")
    w = int(sys.argv[3]) if len(sys.argv) > 3 else 640
    h = int(sys.argv[4]) if len(sys.argv) > 4 else 360
    out.mkdir(parents=True, exist_ok=True)
    # Crop window keeps output aspect; source 16:9, window
    # 1280x720 from 1920x1080 leaves +-320px pan travel.
    cw = min(src.width, int(src.height * w / h))
    ch = int(cw * h / w)
    if ch > src.height:
        ch = src.height
        cw = int(ch * w / h)
    max_x = src.width - cw
    max_y = src.height - ch
    prev = None
    complexity = []
    for i in range(FRAMES):
        t = i / (FRAMES - 1)
        # Slow pan + fast-pan segment 96..143 (extra travel
        # compressed into that window, then ease back).
        slow = 0.5 + 0.5 * math.sin(t * math.pi * 2 - math.pi / 2)
        if 96 <= i <= 143:
            fast = (i - 96) / 47.0
            fx = 0.5 + 0.5 * math.sin(fast * math.pi * 2)
            x = int(max_x * (0.25 + 0.5 * fx))
        else:
            x = int(max_x * slow)
        y = int(max_y * (0.5 + 0.3 * math.sin(t * math.pi * 4)))
        # Zoom oscillation: crop window breathes 1280->920px
        # wide (2 cycles) so detail scale changes per frame,
        # like a slow dolly; fast segment adds a third cycle.
        zoom = 0.5 + 0.5 * math.sin(t * math.pi * 4)
        if 96 <= i <= 143:
            zoom = 0.5 + 0.5 * math.sin((i - 96) / 47.0
                                        * math.pi * 2)
        zw = int(cw * (0.72 + 0.28 * zoom))
        zh = int(zw * h / w)
        zx = min(max(x + (cw - zw) // 2, 0), src.width - zw)
        zy = min(max(y + (ch - zh) // 2, 0), src.height - zh)
        frame = src.crop((zx, zy, zx + zw, zy + zh)).resize(
            (w, h), Image.LANCZOS)
        arr = np.asarray(frame).astype(np.float64)
        if prev is None:
            complexity.append(0.0)  # patched to frame1 below
        else:
            complexity.append(
                float(np.abs(arr - prev).mean()) + 0.01)
        prev = arr
        with open(out / f"frame_{i:04d}.ppm", "wb") as fh:
            fh.write(f"P6\n{w} {h}\n255\n".encode())
            fh.write(np.asarray(frame, dtype=np.uint8).tobytes())
    complexity[0] = complexity[1]
    # GOP budget: proportional to measured complexity,
    # water-filling cap, total conserved exactly.
    gops = [sum(complexity[g * GOP:(g + 1) * GOP])
            for g in range(FRAMES // GOP)]
    raw = [TOTAL_BITS * g / sum(gops) for g in gops]
    budget = [min(r, CAP_BITS) for r in raw]
    moved = sum(r - b for r, b in zip(raw, budget))
    room = [CAP_BITS - b for b in budget]
    if moved > 0 and sum(room) > 0:
        budget = [b + moved * r / sum(room)
                  for b, r in zip(budget, room)]
    budget = [int(round(b)) for b in budget]
    budget[-1] += TOTAL_BITS - sum(budget)
    assert all(b <= CAP_BITS for b in budget), budget
    assert sum(budget) == TOTAL_BITS
    with open(out / "plan_table.csv", "w") as fh:
        fh.write("gop,complexity,raw_bits,budget_bits,cap_bits\n")
        for i, (g, r, b) in enumerate(zip(gops, raw, budget)):
            fh.write(f"{i},{g:.4f},{int(r)},{b},{CAP_BITS}\n")
    with open(out / "capture_meta.txt", "w") as fh:
        fh.write(
            f"source=single engine render {sys.argv[2]} "
            f"pan-crop (not per-frame re-render)\n"
            f"size={w}x{h} frames={FRAMES} fps=24 "
            f"complexity_min={min(complexity):.4f} "
            f"max={max(complexity):.4f}\n"
            f"gop_budget={budget} cap={CAP_BITS} "
            f"total={TOTAL_BITS}\n")
    print(f"M9_BEACH_FRAMES_OK frames={FRAMES} size={w}x{h} "
          f"complexity {min(complexity):.3f}.."
          f"{max(complexity):.3f} gop_budget={budget}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
