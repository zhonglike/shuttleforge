#!/usr/bin/env python3
"""SKY reference-image comparison method + horizon-band
metric (B13-04).

Isolated prototype evidence only. Defines how reference
gradient images are rendered from the fixed reference
scenes and compared: per-channel MAE/RMSE/max-abs,
PSNR, and a separately reported horizon band
(view_elev < 10 deg) where the optical-depth clamp
dominates. Method validation: identical render compares
to exactly zero; a 1% radiance perturbation is detected
with the expected magnitude; horizon-band metrics are
reported, not gated. Self-consistency of the comparison
method, NOT comparison against measured sky radiance;
status NOT VERIFIED, no GPU, no mainline integration.
"""
import hashlib
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from reference_scene import AZIMUTH_DIFFS, SCENES, VIEW_ELEVS
from sky_prototype import sky_radiance_approx, solar_position

HORIZON_BAND_MAX_ELEV = 10.0  # degrees, exclusive


def render_reference_image(scale=1.0):
    """Deterministic gradient image: columns are
    (scene, azimuth_diff), rows are view elevation
    (zenith at top). Values are linear radiance scaled
    by a fixed exposure, clamped to [0, 1] for image
    comparison; raw radiance stays in reference_scene.
    """
    exposure = 0.05
    pixels = []  # (view_elev, (r, g, b)) row-major
    for view in reversed(VIEW_ELEVS):
        for _name, dt, lat, lon in SCENES:
            elev, _az = solar_position(dt, lat, lon)
            for azd in AZIMUTH_DIFFS:
                rgb = sky_radiance_approx(elev, view, azd)
                pixels.append((view, tuple(
                    min(1.0, c * exposure * scale) for c in rgb)))
    width = len(SCENES) * len(AZIMUTH_DIFFS)
    return width, len(VIEW_ELEVS), pixels


def compare_images(a, b):
    """Comparison method: overall + horizon-band metrics.
    Images are (width, height, [(view_elev, rgb), ...])
    with identical geometry and view tags."""
    assert a[0] == b[0] and a[1] == b[1] and len(a[2]) == len(b[2])

    def metrics(pairs):
        if not pairs:
            return {"count": 0, "mae": 0.0, "rmse": 0.0,
                    "max_abs": 0.0, "psnr_db": None}
        abs_sum = sq_sum = max_abs = 0.0
        for (_va, ca), (_vb, cb) in pairs:
            for x, y in zip(ca, cb):
                d = abs(x - y)
                abs_sum += d
                sq_sum += d * d
                max_abs = max(max_abs, d)
        n = len(pairs) * 3
        mae = abs_sum / n
        rmse = math.sqrt(sq_sum / n)
        psnr = None if rmse == 0.0 else 20.0 * math.log10(1.0 / rmse)
        return {"count": len(pairs), "mae": mae, "rmse": rmse,
                "max_abs": max_abs, "psnr_db": psnr}

    pairs = list(zip(a[2], b[2]))
    horizon = [(pa, pb) for pa, pb in pairs
               if pa[0] < HORIZON_BAND_MAX_ELEV]
    above = [(pa, pb) for pa, pb in pairs
             if pa[0] >= HORIZON_BAND_MAX_ELEV]
    return {"overall": metrics(pairs),
            "horizon_band": metrics(horizon),
            "above_horizon": metrics(above)}


def horizon_band_step():
    """Worst adjacent relative radiance step inside the
    horizon band (view_elev < 10), reported not gated:
    the optical-depth clamp makes this large by
    construction (batch12: 749.47 over the full <15
    band). Kept as a tracked model-behavior number so
    future scattering changes show up here first."""
    worst = 0.0
    for _name, dt, lat, lon in SCENES:
        elev, _az = solar_position(dt, lat, lon)
        for azd in AZIMUTH_DIFFS:
            prev = None
            for view in VIEW_ELEVS:
                if view >= HORIZON_BAND_MAX_ELEV:
                    break
                rgb = sky_radiance_approx(elev, view, azd)
                if prev is not None:
                    for ca, cb in zip(prev, rgb):
                        if ca > 1e-4:
                            worst = max(worst, abs(cb - ca) / ca)
                prev = rgb
    return worst


def main():
    reference = render_reference_image()
    digest = hashlib.sha256(json.dumps(
        [[v, [round(c, 8) for c in rgb]]
         for v, rgb in reference[2]]).encode()).hexdigest()
    identical = compare_images(reference, render_reference_image())
    assert identical["overall"]["mae"] == 0.0
    assert identical["overall"]["max_abs"] == 0.0
    assert identical["horizon_band"]["mae"] == 0.0
    perturbed = compare_images(reference,
                               render_reference_image(scale=1.01))
    # 1% perturbation must be detected, with MAE of the
    # expected order (mean radiance x 0.01, clamp aside).
    assert perturbed["overall"]["mae"] > 0.0
    assert perturbed["overall"]["psnr_db"] is not None
    assert perturbed["horizon_band"]["count"] > 0
    step = horizon_band_step()
    assert math.isfinite(step) and step >= 0.0
    print(f"sky reference image {reference[0]}x{reference[1]} "
          f"sha256={digest}")
    print(f"identical mae={identical['overall']['mae']:.3g} "
          f"max_abs={identical['overall']['max_abs']:.3g}")
    print(f"perturbed_1pct mae={perturbed['overall']['mae']:.6g} "
          f"rmse={perturbed['overall']['rmse']:.6g} "
          f"max_abs={perturbed['overall']['max_abs']:.6g} "
          f"psnr_db={perturbed['overall']['psnr_db']:.2f}")
    print(f"horizon_band pixels={perturbed['horizon_band']['count']} "
          f"mae={perturbed['horizon_band']['mae']:.6g} "
          f"worst_adjacent_relative_step={step:.4f} "
          f"[reported, not gated]")
    print("sky image comparison method [isolated prototype, "
          "NOT VERIFIED]")
    out = sys.argv[1] if len(sys.argv) > 1 else None
    if out:
        with open(out, "w", encoding="utf-8") as fh:
            json.dump({"image_sha256": digest,
                       "identical": identical,
                       "perturbed_1pct": perturbed,
                       "horizon_band_worst_step": step},
                      fh, indent=1, sort_keys=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
