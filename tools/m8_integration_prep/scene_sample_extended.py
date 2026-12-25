#!/usr/bin/env python3
"""Extended minimal-scene call sample (candidate prep).

Four times of day at Dalian (38.9N 121.6E) through the adapter:
flag-on linear output, gameplay query gate stays OFF, exposure
never applied in M8. Deterministic: same inputs, same outputs.
CPU reference stand-in, NOT a renderer, NOT VERIFIED.
"""
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import M8Adapter, M8AdapterError  # noqa: E402

# UTC instants; Dalian local = UTC+8 (winter, no DST).
SEQUENCE = [("night", datetime(2026, 12, 15, 18, 0,
                                tzinfo=timezone.utc)),    # 02:00 local
            ("sunrise", datetime(2026, 12, 15, 23, 0,
                                  tzinfo=timezone.utc)),  # 07:00 local
            ("noon", datetime(2026, 12, 16, 4, 0,
                               tzinfo=timezone.utc)),     # 12:00 local
            ("dusk", datetime(2026, 12, 16, 8, 30,
                               tzinfo=timezone.utc))]     # 16:30 local


def run_sequence():
    # BATCH-05 C4.2: use_lut now really samples frozen
    # LUT-BR-1.0.0; night/dusk sun is below the [-2,60]
    # domain, so this sample opts into EXPLICIT observable
    # clamp (lut_clamped recorded per row, never silent).
    cfg = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": True,
           "use_lut": True, "lut_clamp": True}
    rows = []
    a = M8Adapter().init(cfg)
    for i, (label, utc) in enumerate(SEQUENCE):
        state = a.update(utc, float(i * 3600))
        out = a.render_pass_draft((0.0, 2.0, 0.0), (0.0, 0.3, -0.95))
        try:
            a.sample_height_normal(0.0, 0.0, float(i * 3600))
            gate = "OPEN"
        except M8AdapterError as e:
            gate = e.code
        rows.append({
            "label": label,
            "sun_elev_deg": round(state["sun_elev_deg"], 4),
            "linear_sky_radiance":
                [round(v, 6) for v in out["linear_sky_radiance"]],
            "linear_ocean_color":
                [round(v, 6) for v in out["linear_ocean_color"]],
            "exposure_applied": out["exposure_applied"],
            "lut_clamped": out["lut_clamped"],
            "lut_clamped_axes": out["lut_clamped_axes"],
            "query_gate": gate,
        })
    a.shutdown()
    assert a.live_resources == 0
    return rows


if __name__ == "__main__":
    for row in run_sequence():
        print(row)
    print("M8 extended scene sample OK [DRAFT, NOT VERIFIED]")
