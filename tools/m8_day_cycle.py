#!/usr/bin/env python3
"""M8 day-cycle environment state (2026-12-24, owner-directed M8-M11 push).

Software-side advance for SKY+OCEAN: one deterministic function from
time-of-day to the coupled environment parameters the renderer
consumes together -- sun direction/elevation, fog band, exposure,
sky/ocean/fog colors -- so atmosphere, ocean glitter and distance
fog can never drift out of sync (the WF-WES-002 consistency
requirement, software path only). Keyframe table over 24h with
smoothstep interpolation; colors in linear RGB. Pure stdlib, no
GPU. Status IMPLEMENTED (prototype) / NOT VERIFIED against real
hardware or measured sky radiance; C5 overall stays OPEN, real
GPU NOT_VERIFIED. Run with --self-test.
"""
import math, sys

class DayCycleError(Exception):
    def __init__(self, code, msg):
        super().__init__(f"{code}: {msg}"); self.code = code

# hour, sun_elev_deg, exposure_ev, fog_start_m, fog_end_m,
# sky_rgb, ocean_rgb, fog_rgb  (linear)
_KEYS = [
    (0.0,  -18.0, -2.0,  60.0, 300.0, (0.004,0.006,0.014),(0.002,0.004,0.008),(0.006,0.008,0.016)),
    (5.0,  -6.0,  -1.0,  80.0, 380.0, (0.020,0.028,0.055),(0.006,0.012,0.025),(0.030,0.035,0.060)),
    (6.5,   2.0,   0.2, 120.0, 460.0, (0.180,0.140,0.160),(0.030,0.050,0.080),(0.240,0.160,0.150)),
    (8.0,  18.0,   1.0, 220.0, 700.0, (0.300,0.450,0.700),(0.020,0.080,0.130),(0.380,0.460,0.580)),
    (12.0, 55.0,   1.3, 300.0, 900.0, (0.320,0.520,0.850),(0.015,0.090,0.150),(0.420,0.520,0.650)),
    (17.0, 16.0,   1.0, 220.0, 700.0, (0.310,0.440,0.680),(0.022,0.080,0.125),(0.400,0.450,0.560)),
    (18.7,  4.5,   0.4, 180.0, 520.0, (0.340,0.200,0.260),(0.040,0.060,0.090),(0.420,0.240,0.260)),
    (19.6, -1.0,  -0.2, 120.0, 440.0, (0.150,0.090,0.170),(0.020,0.035,0.065),(0.200,0.120,0.200)),
    (21.0, -10.0, -1.4,  80.0, 340.0, (0.012,0.018,0.040),(0.004,0.008,0.018),(0.020,0.025,0.045)),
    (24.0, -18.0, -2.0,  60.0, 300.0, (0.004,0.006,0.014),(0.002,0.004,0.008),(0.006,0.008,0.016)),
]

def _smooth(u):
    return u * u * (3.0 - 2.0 * u)

def _lerp(a, b, u):
    return a + (b - a) * u

def _lerp3(a, b, u):
    return tuple(_lerp(a[i], b[i], u) for i in range(3))

def environment_at(hour):
    """Coupled environment state at hour in [0, 24). Deterministic,
    continuous across keyframes and across midnight wrap."""
    if not isinstance(hour, (int, float)) or not math.isfinite(hour):
        raise DayCycleError("INVALID_HOUR", repr(hour))
    h = float(hour) % 24.0
    for k0, k1 in zip(_KEYS, _KEYS[1:]):
        if k0[0] <= h <= k1[0]:
            u = _smooth((h - k0[0]) / (k1[0] - k0[0]))
            elev = _lerp(k0[1], k1[1], u)
            # Azimuth sweeps east->west with hour; fixed convention:
            # 06h east (+x), 12h south (+z in engine space), 18h west.
            az = math.radians((h - 6.0) * 15.0)
            el = math.radians(elev)
            sun_dir = (math.cos(el) * math.cos(az), math.sin(el),
                       math.cos(el) * math.sin(az))
            fog_start = _lerp(k0[3], k1[3], u)
            fog_end = _lerp(k0[4], k1[4], u)
            if not fog_end > fog_start > 0:
                raise DayCycleError("FOG_BAND_INVALID", f"{fog_start}..{fog_end}")
            return {
                "hour": h,
                "sun_elevation_deg": elev,
                "sun_direction": sun_dir,
                "sun_above_horizon": elev > 0.0,
                "exposure_ev": _lerp(k0[2], k1[2], u),
                "fog_start_m": fog_start,
                "fog_end_m": fog_end,
                "sky_color": _lerp3(k0[5], k1[5], u),
                "ocean_color": _lerp3(k0[6], k1[6], u),
                "fog_color": _lerp3(k0[7], k1[7], u),
            }
    raise AssertionError("unreachable")

def fog_factor(distance_m, env):
    """Linear distance-fog blend factor in [0,1] for env's band;
    same band the scene_prep fog entries declare (start/end m)."""
    if not math.isfinite(distance_m) or distance_m < 0:
        raise DayCycleError("INVALID_DISTANCE", repr(distance_m))
    s, e = env["fog_start_m"], env["fog_end_m"]
    if distance_m <= s:
        return 0.0
    if distance_m >= e:
        return 1.0
    return (distance_m - s) / (e - s)

def _self_test():
    # determinism + midnight continuity
    assert environment_at(18.7) == environment_at(18.7)
    a, b = environment_at(23.999), environment_at(0.001)
    assert abs(a["exposure_ev"] - b["exposure_ev"]) < 0.01
    assert abs(a["sun_elevation_deg"] - b["sun_elevation_deg"]) < 0.1
    # sunset keyframe matches scene_prep saltflat sun ~5deg/fog 180..520
    env = environment_at(18.7)
    assert abs(env["sun_elevation_deg"] - 4.5) < 1e-9
    assert env["fog_start_m"] == 180.0 and env["fog_end_m"] == 520.0
    assert env["sun_above_horizon"] and not environment_at(0.0)["sun_above_horizon"]
    # sun direction unit length all day; elevation peaks near noon
    for i in range(97):
        e = environment_at(i * 0.25)
        ln = math.sqrt(sum(c * c for c in e["sun_direction"]))
        assert abs(ln - 1.0) < 1e-9
        assert e["fog_end_m"] > e["fog_start_m"] > 0
    assert environment_at(12.0)["sun_elevation_deg"] > environment_at(8.0)["sun_elevation_deg"]
    # no parameter jumps: max step over 1-minute samples bounded
    prev = environment_at(0.0)
    for i in range(1, 1441):
        cur = environment_at(i / 60.0)
        assert abs(cur["exposure_ev"] - prev["exposure_ev"]) < 0.05
        assert abs(cur["sun_elevation_deg"] - prev["sun_elevation_deg"]) < 1.0
        prev = cur
    # fog factor endpoints/midpoint
    assert fog_factor(0, env) == 0.0 and fog_factor(9999, env) == 1.0
    assert abs(fog_factor(350.0, env) - 0.5) < 1e-9
    def code(fn):
        try: fn(); return None
        except DayCycleError as e: return e.code
    assert code(lambda: environment_at(float("nan"))) == "INVALID_HOUR"
    assert code(lambda: fog_factor(-1, env)) == "INVALID_DISTANCE"
    print("M8_DAY_CYCLE SELF-TEST ALL OK (24h coupled sun/fog/exposure/"
          "colors, continuity 1440 samples, sunset keyframe = scene_prep "
          "fog band; no GPU, NOT VERIFIED)")

if __name__ == "__main__":
    if "--self-test" in sys.argv:
        _self_test()
    else:
        print(__doc__)
