#!/usr/bin/env python3
"""LUT azimuth-dimension comparison + HDR failure localization.

GPT 2026-12-16 01:59: azimuth is an OPEN DESIGN ISSUE -- it must
enter the LUT axis / partitions, or a frozen constraint with
illegal-use rejection + fallback; thresholds must not mask a
missing dimension. HDR 67.01% is a substantive problem, no
threshold change to paint it green. Dual-gate proposal
(abs<=1e-3 OR rel<=3%) is a candidate rule only, NOT frozen.

Schemes on ONE unified error matrix (same distributions, same
grids, no cherry-picking):
  A lut2d_az60            current 63x46, azimuth fixed 60
  B lut3d_az_step30/15/7.5  azimuth axis + trilinear
  C partition_k6/k12/k18  nearest azimuth partition, bilinear
  D constraint_pm15/pm30  2D LUT only inside |az-60|<=delta,
                          analytic fallback outside (exact,
                          cost counted); reject-variant = same
                          coverage, named error instead
Plus azimuth_sweep: truth azimuth 0..180 step 15, uniform grid.
CPU reference only, NOT VERIFIED, no GPU claim.
"""
import json
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..",
                                "m8_sky_prototype"))
from lut_probe import build_lut, sample_lut, _bracket   # noqa: E402
from lut_dual_gate import DISTRIBUTIONS, ABS_GATE, REL_GATE  # noqa: E402
from sky_prototype import sky_radiance_approx           # noqa: E402

GRID_N = 16          # 256 samples/distribution, light local run


def _grid(slo, shi, vlo, vhi, n=GRID_N):
    for a in range(n):
        sun = slo + (shi - slo) * (a + 0.5) / n
        for b in range(n):
            view = vlo + (vhi - vlo) * (b + 0.5) / n
            yield sun, view


class AzimuthLUT:
    """Planes of 2D LUTs over azimuth_diff in [0,180]."""

    def __init__(self, azimuths):
        self.azimuths = list(azimuths)
        self.planes = [build_lut(azimuth_diff=az)
                       for az in self.azimuths]

    @property
    def memory_bytes(self):
        return len(self.planes) * 63 * 46 * 3 * 4

    @property
    def build_evals(self):
        return len(self.planes) * 63 * 46

    def sample_trilinear(self, sun, view, az):
        az = min(max(az, 0.0), 180.0)
        if len(self.azimuths) == 1:
            return sample_lut(self.planes[0], sun, view)
        i, f = _bracket(self.azimuths, az)
        lo = sample_lut(self.planes[i], sun, view)
        hi = sample_lut(self.planes[i + 1], sun, view)
        return tuple(lo[c] * (1 - f) + hi[c] * f for c in range(3))

    def sample_nearest(self, sun, view, az):
        az = min(max(az, 0.0), 180.0)
        i = min(range(len(self.azimuths)),
                key=lambda k: abs(self.azimuths[k] - az))
        return sample_lut(self.planes[i], sun, view)


def _stats(rows):
    n = len(rows)
    abs_s = sorted(r[0] for r in rows)
    rel_s = sorted(r[1] for r in rows)
    fails = [r for r in rows
             if not (r[0] <= ABS_GATE or r[1] <= REL_GATE)]
    return {"samples": n,
            "dual_gate_pass_rate": 1.0 - len(fails) / n,
            "abs_p95": abs_s[min(n - 1, int(0.95 * n))],
            "abs_max": abs_s[-1],
            "rel_p95": rel_s[min(n - 1, int(0.95 * n))],
            "fail_count": len(fails)}


def evaluate():
    lut2d = AzimuthLUT([60.0])
    schemes = {
        "A_lut2d_az60": (lut2d, lambda s, v, az:
                         lut2d.sample_trilinear(s, v, az), 4),
        "B_lut3d_az_step30": (None, None, 8),
        "B_lut3d_az_step15": (None, None, 8),
        "B_lut3d_az_step7p5": (None, None, 8),
        "C_partition_k6": (None, None, 4),
        "C_partition_k12": (None, None, 4),
        "C_partition_k18": (None, None, 4),
    }
    built = {}
    for name, step in (("B_lut3d_az_step30", 30.0),
                       ("B_lut3d_az_step15", 15.0),
                       ("B_lut3d_az_step7p5", 7.5)):
        lut = AzimuthLUT([i * step for i in range(int(180 / step) + 1)])
        built[name] = lut
        schemes[name] = (lut, lut.sample_trilinear, 8)
    for name, k in (("C_partition_k6", 6), ("C_partition_k12", 12),
                    ("C_partition_k18", 18)):
        centers = [(i + 0.5) * 180.0 / k for i in range(k)]
        lut = AzimuthLUT(centers)
        built[name] = lut
        schemes[name] = (lut, lut.sample_nearest, 4)

    # Unified sample set: 7 registered distributions + sweep.
    sample_sets = {}
    for name, ((slo, shi), (vlo, vhi), az) in DISTRIBUTIONS.items():
        sample_sets[name] = [(sun, view, az)
                             for sun, view in _grid(slo, shi, vlo, vhi)]
    sweep = []
    for az in range(0, 181, 15):
        sweep += [(sun, view, float(az))
                  for sun, view in _grid(-1.0, 59.0, 1.0, 89.0)]
    sample_sets["azimuth_sweep_0_180"] = sweep
    # Offset sweep: azimuths BETWEEN 15-degree planes, so
    # trilinear interpolation (not node hits) is measured.
    offset = []
    for az in [7.5 + 15 * i for i in range(12)]:
        offset += [(sun, view, az)
                   for sun, view in _grid(-1.0, 59.0, 1.0, 89.0)]
    sample_sets["azimuth_sweep_offset"] = offset

    out = {"proposed_gate": {"abs": ABS_GATE, "rel": REL_GATE,
                             "frozen": False},
           "grid_per_distribution": GRID_N * GRID_N,
           "schemes": {}}
    for name, (lut, sampler, fetches) in schemes.items():
        entry = {"memory_bytes_rgb_f32": lut.memory_bytes,
                 "build_analytic_evals": lut.build_evals,
                 "texel_fetches_per_sample": fetches,
                 "distributions": {}}
        for dname, samples in sample_sets.items():
            rows = []
            for sun, view, az in samples:
                ref = sky_radiance_approx(sun, view, az)
                got = sampler(sun, view, az)
                err = max(abs(ref[c] - got[c]) for c in range(3))
                rows.append((err, err / max(max(ref), 1e-9)))
            entry["distributions"][dname] = _stats(rows)
        out["schemes"][name] = entry

    # D: constraint + analytic fallback (exact outside window).
    for delta in (15.0, 30.0):
        entry = {"memory_bytes_rgb_f32": lut2d.memory_bytes,
                 "build_analytic_evals": lut2d.build_evals,
                 "texel_fetches_per_sample": 4,
                 "distributions": {}}
        for dname, samples in sample_sets.items():
            rows, served, fallback = [], 0, 0
            for sun, view, az in samples:
                ref = sky_radiance_approx(sun, view, az)
                if abs(az - 60.0) <= delta:
                    got = sample_lut(lut2d.planes[0], sun, view)
                    served += 1
                else:
                    got = ref          # analytic fallback, exact
                    fallback += 1
                err = max(abs(ref[c] - got[c]) for c in range(3))
                rows.append((err, err / max(max(ref), 1e-9)))
            st = _stats(rows)
            st["lut_served_fraction"] = served / len(samples)
            st["analytic_fallback_fraction"] = fallback / len(samples)
            entry["distributions"][dname] = st
        out["schemes"][f"D_constraint_pm{int(delta)}_fallback"] = entry
    return out


def hdr_localization():
    """P2: where exactly does the 2D LUT fail in HDR range?
    Failure positions preserved, threshold unchanged."""
    lut = build_lut()
    (slo, shi), (vlo, vhi), az = DISTRIBUTIONS["high_dynamic_range"]
    fails, total = [], 0
    for sun, view in _grid(slo, shi, vlo, vhi, n=24):
        total += 1
        ref = sky_radiance_approx(sun, view, az)
        got = sample_lut(lut, sun, view)
        err = max(abs(ref[c] - got[c]) for c in range(3))
        rel = err / max(max(ref), 1e-9)
        if not (err <= ABS_GATE or rel <= REL_GATE):
            fails.append({"sun_elev_deg": sun, "view_elev_deg": view,
                          "abs_err": err, "rel_err": rel,
                          "ref_max": max(ref), "got_max": max(got)})
    def band(key, edges):
        counts = [0] * (len(edges) - 1)
        for f in fails:
            for i in range(len(edges) - 1):
                if edges[i] <= f[key] < edges[i + 1]:
                    counts[i] += 1
        return counts
    fails.sort(key=lambda f: -f["abs_err"])
    return {"samples": total, "fail_count": len(fails),
            "pass_rate": 1.0 - len(fails) / total,
            "fail_by_view_band_deg": {
                "edges": [0, 2, 4, 6, 8, 10],
                "counts": band("view_elev_deg", [0, 2, 4, 6, 8, 10.01])},
            "fail_by_sun_band_deg": {
                "edges": [45, 50, 55, 60],
                "counts": band("sun_elev_deg", [45, 50, 55, 60.01])},
            "fail_by_ref_radiance_band": {
                "edges": [0, 0.001, 0.01, 0.1, 10],
                "counts": band("ref_max", [0, 0.001, 0.01, 0.1, 10])},
            "worst_10": fails[:10],
            "note": "threshold unchanged; HDR failure is "
                    "substantive, not painted green"}


if __name__ == "__main__":
    print(json.dumps({"azimuth_compare": evaluate(),
                      "hdr_localization": hdr_localization()},
                     indent=2, sort_keys=True))
