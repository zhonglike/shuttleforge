#!/usr/bin/env bash
# Seven-conditions #1/#2 platform build verification (Ubuntu leg).
# #1 sky numeric reference + #2 sky interface contract surface.
# Local CPU reference; Windows leg is write-only until VM returns.
set -euo pipefail
cd "$(dirname "$0")"
python3 ../m8_sky_prototype/test_sky_prototype.py
python3 ../m8_ocean_atmosphere_prototype/test_ocean_atmosphere.py
bash regression_pre.sh
echo "Ubuntu platform verify OK [#1/#2 prep evidence, NOT VERIFIED]"
