#!/usr/bin/env python3
"""Prototype self-tests: sanity ranges only, NOT ephemeris
verification. Run: python3 test_sky_prototype.py"""
import math
import sys
from datetime import datetime, timezone

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from sky_prototype import sky_radiance_approx, solar_position

fails = 0


def check(name, cond):
    global fails
    print(("PASS " if cond else "FAIL ") + name)
    fails += 0 if cond else 1


# Equator, equinox noon UTC at lon 0: sun near overhead.
elev, _ = solar_position(datetime(2026, 3, 20, 12, 0, tzinfo=timezone.utc), 0.0, 0.0)
check(f"equator equinox noon elev={elev:.1f} in (80,90]", 80 < elev <= 90)
# Midnight: below horizon.
elev, _ = solar_position(datetime(2026, 3, 20, 0, 0, tzinfo=timezone.utc), 0.0, 0.0)
check(f"equator midnight elev={elev:.1f} < -80", elev < -80)
# Dalian winter morning UTC 00:00 = 08:00 CST: sun up, SE-ish.
elev, az = solar_position(datetime(2026, 12, 12, 0, 0, tzinfo=timezone.utc), 38.9, 121.6)
check(f"dalian winter 08CST elev={elev:.1f} in (0,25)", 0 < elev < 25)
check(f"dalian winter 08CST az={az:.1f} in (110,160)", 110 < az < 160)
# Sky: daytime blue channel > red away from sun; night zero.
r, g, b = sky_radiance_approx(45.0, 30.0, 90.0)
check(f"day sky blue>red ({b:.4f}>{r:.4f})", b > r > 0)
check("night sky zero", sky_radiance_approx(-10.0, 30.0, 0.0) == (0.0, 0.0, 0.0))
# Sunset reddening: red/blue ratio rises as sun lowers.
r1, _, b1 = sky_radiance_approx(45.0, 5.0, 0.0)
r2, _, b2 = sky_radiance_approx(3.0, 5.0, 0.0)
check("sunset redder", (r2 / max(b2, 1e-12)) > (r1 / max(b1, 1e-12)))
print(f"fails={fails}")
sys.exit(1 if fails else 0)
