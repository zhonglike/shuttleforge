#!/usr/bin/env python3
"""Minimal scene call sample for M8 integration preparation.
Local runnable: flag-off fallback, flag-on linear output,
gameplay query flag gate, clean shutdown. NOT a renderer."""
import os
import sys
from datetime import datetime, timezone

sys.path.insert(0, os.path.dirname(__file__))
from adapter import M8Adapter, M8AdapterError  # noqa: E402


def main():
    cfg = {"lat_deg": 38.9, "lon_deg": 121.6, "enabled": False}
    a = M8Adapter().init(cfg)
    print("flag-off update:", a.update(datetime(2026, 12, 16, 0, 0,
                                      tzinfo=timezone.utc), 0.0))
    a.shutdown()

    cfg["enabled"] = True
    a = M8Adapter().init(cfg)
    state = a.update(datetime(2026, 12, 16, 0, 0, tzinfo=timezone.utc), 12.5)
    print("flag-on state:", {k: round(v, 3) for k, v in state.items()})
    out = a.render_pass_draft((0.0, 2.0, 0.0), (0.0, 0.3, -0.95))
    print("linear sky:", tuple(round(v, 5) for v in out["linear_sky_radiance"]))
    print("linear ocean:", tuple(round(v, 5) for v in out["linear_ocean_color"]))
    print("exposure_applied:", out["exposure_applied"])
    try:
        a.sample_height_normal(0.0, 0.0, 12.5)
    except M8AdapterError as e:
        print("gameplay query gate:", e.code)
    a.shutdown()
    # BATCH-05 C1.1: second shutdown is a named LIFECYCLE
    # error (no silent no-op), was idempotent before.
    try:
        a.shutdown()
        print("second shutdown: NO_ERROR (unexpected)")
    except M8AdapterError as e:
        print("second shutdown:", e.code)
    print("live resources after shutdown:", a.live_resources)
    print("M8 integration prep scene sample OK [DRAFT, NOT VERIFIED]")


if __name__ == "__main__":
    main()
