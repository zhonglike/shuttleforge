#!/usr/bin/env python3
"""M9 per-frame true re-render capture frames (2026-12-25,
twelfth cut).

Renders 240 frames at the requested size through the tri
Vulkan shader (llvmpipe software rasterizer on this VM),
one full render per frame with the U_TIME time uniform
(push constant) advancing at 24fps: wave phase and cloud
drift move because the shader re-evaluates, NOT because a
still is panned/cropped (that was the eleventh-cut beach
content, disclosed there). Thirteenth cut: camera also
moves from U_TIME (yaw pan +-0.06rad, lateral sway, 2.2m
dolly-in, zero at t=0) so complexity includes true camera
motion over re-evaluated geometry -- measured, not hidden.

The shader dir must contain tri_vulkan.{vert,frag}.spv
generated at the SAME resolution (res is baked into the
shader): TRI_W=640 TRI_H=360 python3 tools/tri_backend_gen_v2.py <dir>
then glslangValidator -V both stages.

Segmented running for memory: M9_RERENDER_RANGE=start:end
renders only that slice (frames are independent); run
without it (or with M9_RERENDER_FINALIZE=1) to also write
plan_table.csv + capture_meta.txt from the PPMs on disk.
Render binary via M9_RENDER_BIN (default
/tmp/tri_backend_render, build line in its header).

Usage: m9_rerender_frames.py <out_dir> <shader_dir> [w h]
"""
import os
import pathlib
import subprocess
import sys

import numpy as np

FRAMES = 240
GOP = 48
CAP_BITS = 6_800_000
TOTAL_BITS = 20_000_000  # 2Mbps x 10s


def render_range(out, shader_dir, w, h, start, end, render_bin):
    rgba = pathlib.Path(shader_dir) / "tri_vulkan.rgba"
    for i in range(start, end):
        t = i / 24.0
        subprocess.run(
            [render_bin, shader_dir, "vulkan", str(w), str(h),
             f"{t:.6f}"],
            check=True, stdout=subprocess.DEVNULL)
        arr = np.fromfile(rgba, dtype=np.uint8)
        assert arr.size == w * h * 4, arr.size
        rgb = arr.reshape(h, w, 4)[..., :3]
        with open(out / f"frame_{i:04d}.ppm", "wb") as fh:
            fh.write(f"P6\n{w} {h}\n255\n".encode())
            fh.write(np.ascontiguousarray(rgb).tobytes())
        if (i - start + 1) % 24 == 0 or i == end - 1:
            print(f"rerender {i + 1}/{FRAMES} t={t:.2f}s",
                  flush=True)
    rgba.unlink(missing_ok=True)


def finalize(out, w, h):
    complexity = []
    prev = None
    for i in range(FRAMES):
        data = (out / f"frame_{i:04d}.ppm").read_bytes()
        header, _, pixels = data.partition(b"255\n")
        assert header.startswith(b"P6"), header
        arr = np.frombuffer(pixels, dtype=np.uint8) \
            .reshape(h, w, 3).astype(np.float32)
        if prev is None:
            complexity.append(0.0)  # patched to frame1 below
        else:
            complexity.append(
                float(np.abs(arr - prev).mean()) + 0.01)
        prev = arr
    complexity[0] = complexity[1]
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
            "source=per-frame true re-render, tri Vulkan shader "
            "(llvmpipe software) U_TIME push constant advancing "
            "at 24fps (wave phase + cloud drift + camera yaw pan/"
            "sway/dolly-in from U_TIME, zero at t=0); "
            "NOT pan-crop of a still\n"
            f"size={w}x{h} frames={FRAMES} fps=24 "
            f"complexity_min={min(complexity):.4f} "
            f"max={max(complexity):.4f}\n"
            f"gop_budget={budget} cap={CAP_BITS} "
            f"total={TOTAL_BITS}\n")
    print(f"M9_RERENDER_FRAMES_OK frames={FRAMES} size={w}x{h} "
          f"complexity {min(complexity):.3f}.."
          f"{max(complexity):.3f} gop_budget={budget}")


def main():
    out = pathlib.Path(sys.argv[1])
    shader_dir = sys.argv[2]
    w = int(sys.argv[3]) if len(sys.argv) > 3 else 640
    h = int(sys.argv[4]) if len(sys.argv) > 4 else 360
    out.mkdir(parents=True, exist_ok=True)
    render_bin = os.environ.get("M9_RENDER_BIN",
                                "/tmp/tri_backend_render")
    rng = os.environ.get("M9_RERENDER_RANGE", "")
    if rng:
        start, end = (int(x) for x in rng.split(":"))
        render_range(out, shader_dir, w, h, start, end,
                     render_bin)
        if os.environ.get("M9_RERENDER_FINALIZE") == "1":
            finalize(out, w, h)
    else:
        render_range(out, shader_dir, w, h, 0, FRAMES,
                     render_bin)
        finalize(out, w, h)


if __name__ == "__main__":
    main()
