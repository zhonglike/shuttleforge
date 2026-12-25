#!/usr/bin/env python3
"""B10-05 independent numeric reference for the SKY
prototype solar position. Reference = Meeus low-precision
solar coordinates (Astronomical Algorithms ch.25,
~0.01 deg class) + standard hour-angle conversion — a
different formulation from the prototype's NOAA worksheet
path, so agreement is a real cross-check, not a copy.
Isolated prototype tooling; NOT mainline, NOT VERIFIED
against a precision ephemeris (that remains the M8
admission condition)."""
import math
import sys
from datetime import datetime, timedelta, timezone

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from sky_prototype import solar_position


def meeus_solar_position(dt_utc, lat_deg, lon_deg):
    jd = dt_utc.timestamp() / 86400.0 + 2440587.5
    t = (jd - 2451545.0) / 36525.0
    # Geometric mean longitude / anomaly (Meeus 25.2/25.3)
    l0 = (280.46646 + t * (36000.76983 + 0.0003032 * t)) % 360.0
    m = 357.52911 + t * (35999.05029 - 0.0001537 * t)
    mr = math.radians(m)
    c = ((1.914602 - t * (0.004817 + 0.000014 * t)) * math.sin(mr)
         + (0.019993 - 0.000101 * t) * math.sin(2 * mr)
         + 0.000289 * math.sin(3 * mr))
    true_long = l0 + c
    omega = 125.04 - 1934.136 * t
    lam = true_long - 0.00569 - 0.00478 * math.sin(math.radians(omega))
    eps0 = 23 + (26 + (21.448 - t * (46.815 + t * (0.00059 - t * 0.001813))) / 60) / 60
    eps = eps0 + 0.00256 * math.cos(math.radians(omega))
    lam_r, eps_r = math.radians(lam), math.radians(eps)
    decl = math.asin(math.sin(eps_r) * math.sin(lam_r))
    ra = math.atan2(math.cos(eps_r) * math.sin(lam_r), math.cos(lam_r))
    # Greenwich mean sidereal time (Meeus 12.4), degrees
    gmst = (280.46061837 + 360.98564736629 * (jd - 2451545.0)
            + 0.000387933 * t * t) % 360.0
    ha = math.radians((gmst + lon_deg - math.degrees(ra) + 540.0) % 360.0 - 180.0)
    lat_r = math.radians(lat_deg)
    elev = math.asin(max(-1.0, min(1.0,
        math.sin(lat_r) * math.sin(decl)
        + math.cos(lat_r) * math.cos(decl) * math.cos(ha))))
    az = math.atan2(math.sin(ha),
                    math.cos(ha) * math.sin(lat_r)
                    - math.tan(decl) * math.cos(lat_r))
    # atan2 form gives azimuth from south, westward; convert
    # to clockwise from north.
    azimuth = (math.degrees(az) + 180.0) % 360.0
    return math.degrees(elev), azimuth


def ang_diff(a, b):
    return abs((a - b + 540.0) % 360.0 - 180.0)


def main():
    cases = []
    # Date/time grid incl. solstices, equinoxes, leap day,
    # year boundary; lat/lon incl. equator, poles-adjacent,
    # date line both sides, southern hemisphere.
    dates = [datetime(2026, 3, 20, 12, tzinfo=timezone.utc),
             datetime(2026, 6, 21, 0, tzinfo=timezone.utc),
             datetime(2026, 9, 22, 18, tzinfo=timezone.utc),
             datetime(2026, 12, 21, 6, tzinfo=timezone.utc),
             datetime(2028, 2, 29, 23, 30, tzinfo=timezone.utc),
             datetime(2026, 12, 31, 23, 59, tzinfo=timezone.utc),
             datetime(2027, 1, 1, 0, 1, tzinfo=timezone.utc)]
    places = [(0.0, 0.0), (38.9, 121.6), (-33.9, 151.2),
              (64.1, -21.9), (89.0, 0.0), (-89.0, 45.0),
              (10.0, 179.9), (10.0, -179.9), (51.5, -0.12)]
    for d in dates:
        for lat, lon in places:
            cases.append((d, lat, lon))
    # Timezone boundary: same instant expressed via offsets
    # must give identical results (API takes UTC instants).
    base = datetime(2026, 12, 12, 0, 0, tzinfo=timezone.utc)
    via_cst = (base.astimezone(timezone(timedelta(hours=8)))
               .astimezone(timezone.utc))
    e1 = solar_position(base, 38.9, 121.6)
    e2 = solar_position(via_cst, 38.9, 121.6)
    tz_ok = e1 == e2

    worst_elev = worst_az = 0.0
    worst_case = None
    for dt, lat, lon in cases:
        e_p, a_p = solar_position(dt, lat, lon)
        e_r, a_r = meeus_solar_position(dt, lat, lon)
        de, da = abs(e_p - e_r), ang_diff(a_p, a_r)
        # Azimuth is ill-defined near zenith/nadir; only
        # score it when the sun is away from both.
        if abs(e_r) > 85.0:
            da = 0.0
        if de > worst_elev or da > worst_az:
            worst_case = (dt.isoformat(), lat, lon, e_p, e_r, a_p, a_r)
        worst_elev = max(worst_elev, de)
        worst_az = max(worst_az, da)
    print(f"cases={len(cases)} tz_invariant={tz_ok}")
    print(f"worst_elev_diff_deg={worst_elev:.4f} "
          f"worst_az_diff_deg={worst_az:.4f}")
    print(f"worst_case={worst_case}")
    ok = tz_ok and worst_elev < 0.1 and worst_az < 0.5
    print("REFERENCE_CHECK_PASS" if ok else "REFERENCE_CHECK_FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
