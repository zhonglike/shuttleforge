#!/usr/bin/env python3
"""SKY reference scenes + gradient error metrics (B12-05).

Isolated prototype evidence only. Defines fixed
reference scenes (place/date/time -> solar position ->
view-elevation gradient profile) and numeric gradient
error metrics used as regression gates for the
prototype: adjacent-step smoothness, zenith-gradient
monotonicity away from the sun, azimuth symmetry, and
a reproducibility hash of the numeric table. These are
self-consistency metrics, NOT comparison against
measured sky radiance; status remains NOT VERIFIED,
no GPU, no mainline integration.
"""
import hashlib
import json
import math
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sky_prototype import sky_radiance_approx, solar_position

# Reference scenes: (name, UTC datetime, lat, lon).
# Dalian 38.9N 121.6E (owner region) + equator control.
SCENES = (
    ("dalian_winter_morning", datetime(2026, 12, 12, 0, 0,
                                       tzinfo=timezone.utc),
     38.9, 121.6),
    ("dalian_winter_noon", datetime(2026, 12, 12, 4, 0,
                                    tzinfo=timezone.utc),
     38.9, 121.6),
    ("dalian_summer_noon", datetime(2026, 6, 21, 4, 0,
                                    tzinfo=timezone.utc),
     38.9, 121.6),
    ("equator_equinox_noon", datetime(2026, 3, 20, 12, 0,
                                      tzinfo=timezone.utc),
     0.0, 0.0),
)
VIEW_ELEVS = tuple(float(v) for v in range(0, 91, 5))
AZIMUTH_DIFFS = (0.0, 45.0, 90.0, 135.0, 180.0)


def scene_table():
    rows = []
    for name, dt, lat, lon in SCENES:
        elev, az = solar_position(dt, lat, lon)
        for azd in AZIMUTH_DIFFS:
            for view in VIEW_ELEVS:
                rgb = sky_radiance_approx(elev, view, azd)
                rows.append({
                    "scene": name, "sun_elev": round(elev, 6),
                    "sun_az": round(az, 6), "azimuth_diff": azd,
                    "view_elev": view,
                    "rgb": [round(c, 8) for c in rgb],
                })
    return rows


def gradient_metrics(rows):
    # Smoothness: worst adjacent relative step along the
    # view-elevation gradient (per scene/azimuth/channel),
    # skipping near-zero radiance (night/horizon floor).
    worst_step = 0.0
    worst_step_horizon = 0.0
    # Gradient direction: away from sun
    # (azimuth_diff=180), count adjacent pairs where
    # blue radiance increases toward zenith. Direction
    # is reported as measured model behavior, not
    # asserted as physical truth (single-scattering
    # prototype, no multiple scattering/albedo).
    mono_violations = 0
    mono_pairs = 0
    groups = {}
    for r in rows:
        groups.setdefault((r["scene"], r["azimuth_diff"]),
                          []).append(r)
    for (scene, azd), group in groups.items():
        group.sort(key=lambda r: r["view_elev"])
        for a, b in zip(group, group[1:]):
            for ca, cb in zip(a["rgb"], b["rgb"]):
                if ca > 1e-4:
                    step = abs(cb - ca) / ca
                    if a["view_elev"] >= 15.0:
                        worst_step = max(worst_step, step)
                    else:
                        # Horizon band: optical-depth clamp
                        # dominates; reported, not gated.
                        worst_step_horizon = max(
                            worst_step_horizon, step)
            if azd == 180.0 and a["sun_elev"] > 10.0:
                mono_pairs += 1
                if b["rgb"][2] > a["rgb"][2] * 1.02:
                    mono_violations += 1
    # Azimuth symmetry: radiance(azimuth_diff) must equal
    # radiance(-azimuth_diff); model uses cos, so this is
    # an exactness check on the implementation.
    worst_sym = 0.0
    for name, dt, lat, lon in SCENES:
        elev, _ = solar_position(dt, lat, lon)
        for azd in (30.0, 75.0, 120.0):
            for view in (10.0, 30.0, 60.0):
                a = sky_radiance_approx(elev, view, azd)
                b = sky_radiance_approx(elev, view, -azd)
                worst_sym = max(worst_sym, max(
                    abs(x - y) for x, y in zip(a, b)))
    return (worst_step, worst_step_horizon,
            mono_violations, mono_pairs, worst_sym)


def main():
    rows = scene_table()
    for r in rows:
        assert all(math.isfinite(c) and c >= 0.0
                   for c in r["rgb"]), r
    (worst_step, worst_horizon, mono_v, mono_p,
     worst_sym) = gradient_metrics(rows)
    # Regression gates (prototype self-consistency only).
    assert worst_step < 1.0, worst_step
    assert worst_sym == 0.0, worst_sym
    table = json.dumps(rows, sort_keys=True).encode()
    digest = hashlib.sha256(table).hexdigest()
    scenes = {}
    for r in rows:
        scenes[r["scene"]] = (r["sun_elev"], r["sun_az"])
    for name, (elev, az) in scenes.items():
        print(f"scene {name} sun_elev={elev:.2f} sun_az={az:.2f}")
    print(f"sky reference scenes rows={len(rows)} "
          f"worst_adjacent_relative_step_view_ge15={worst_step:.4f} "
          f"horizon_band_step_reported={worst_horizon:.4f} "
          f"zenith_blue_increase_pairs={mono_v}/{mono_p} "
          f"azimuth_symmetry_max_diff={worst_sym:.3g}")
    print(f"sky reference table sha256={digest} "
          f"[isolated prototype, NOT VERIFIED]")
    out = sys.argv[1] if len(sys.argv) > 1 else None
    if out:
        with open(out, "wb") as fh:
            fh.write(table)
    return 0


if __name__ == "__main__":
    sys.exit(main())
