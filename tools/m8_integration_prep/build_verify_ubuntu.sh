#!/usr/bin/env bash
# M8 integration-prep Ubuntu verification (local CPU reference).
# Does NOT build mainline, does NOT claim GPU/VERIFIED.
set -euo pipefail
cd "$(dirname "$0")"
python3 test_m8_integration_prep.py
python3 scene_sample.py
python3 lut_probe.py
python3 ../m8_ocean_atmosphere_prototype/test_ocean_atmosphere.py
python3 ../m8_sky_prototype/test_sky_prototype.py
echo "M8 integration prep Ubuntu verify OK [DRAFT, NOT VERIFIED]"
