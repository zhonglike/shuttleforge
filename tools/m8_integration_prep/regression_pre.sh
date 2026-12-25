#!/usr/bin/env bash
# M8 candidate PRE-integration regression (local Ubuntu CPU ref).
# Flag-off fallback identity + flag-on determinism + full prep
# suite. Does NOT build mainline, NOT VERIFIED, no VM use.
set -euo pipefail
cd "$(dirname "$0")"
python3 test_m8_integration_prep.py
python3 test_m8_candidate_prep.py
python3 scene_sample.py
python3 scene_sample_extended.py
python3 lut_probe.py > /tmp/m8_lut_probe.json
python3 lut_dual_gate.py > /tmp/m8_lut_dual_gate.json
python3 ../m8_ocean_atmosphere_prototype/test_ocean_atmosphere.py
python3 ../m8_sky_prototype/test_sky_prototype.py
python3 - <<'PY'
# flag-off identity: fallback marker stable across generations
import sys; sys.path.insert(0, ".")
from datetime import datetime, timezone
from adapter import M8Adapter
utc = datetime(2026, 12, 16, tzinfo=timezone.utc)
for gen in range(3):
    a = M8Adapter().init({"lat_deg": 38.9, "lon_deg": 121.6,
                          "enabled": False})
    assert a.update(utc, 0.0) == {"fallback": "existing_sky_water_path"}
    a.shutdown()
print("flag-off fallback identity PASS (prep level only; mainline "
      "frame-identity proof belongs to integration branch)")
PY
echo "M8 candidate PRE regression OK [DRAFT, NOT VERIFIED]"
