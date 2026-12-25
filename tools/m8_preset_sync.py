#!/usr/bin/env python3
"""M8 promo preset single-source check (2026-12-25, 4th cut).

Preset JSON m8_sunset_promo_20261225 is the authority.
Checked against it, item by item, drift named:
  1. tools/tri_backend_gen_v2.py composition params
     (sun elev/az, coverage, slab lo/hi, march/light steps)
  2. generated beach video shader constants
     (docs/reports/beach-video-20261225/beach_scene_opengl.frag:
      SUN_DIR, COVERAGE, SLAB_LO/HI, MARCH/LIGHT_STEPS)
  3. native Metal app constants
     (native/macos-beach-loop/Sources/Shader.metal SUN_DIR /
      COVERAGE / SLAB_LO/HI, main.swift top-quality steps)

With --preset-v2, additionally checks the v2 look
parameters (cloud contrast/ambient/AO/haze, shallow
water, rock height radii; sixth cut) in
tools/tri_backend_gen_v2.py against
docs/reports/m8-m11-advance6-20261225/
m8_sunset_preset_v2.json. Composition fields are
unchanged from v1, so the v1 checks still apply.

Exit 0 = zero drift; exit 1 = drift list printed as
PRESET_DRIFT:<source>:<field> preset=<v> actual=<v>.
Fix drift by editing the source to the preset value and
regenerating (tri_backend_gen_v2.py, then beach_video_gen.py).
"""
import json
import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PRESET = ROOT / "docs/reports/m8-m11-advance3-20261225/m8_sunset_preset.json"
TOL = 1e-4


def sun_dir(el_deg, az_deg):
    el, az = math.radians(el_deg), math.radians(az_deg)
    return (math.sin(az) * math.cos(el), math.sin(el),
            -math.cos(az) * math.cos(el))


def main():
    preset = json.loads(PRESET.read_text())
    drift = []

    def check(source, field, want, got, tol=TOL):
        if got is None or abs(want - got) > tol:
            drift.append(f"PRESET_DRIFT:{source}:{field} "
                         f"preset={want} actual={got}")

    def check_dir(source, got):
        want = sun_dir(preset["sun_elevation_deg"],
                       preset["sun_azimuth_deg"])
        if got is None or any(abs(a - b) > 2e-6
                              for a, b in zip(want, got)):
            drift.append(f"PRESET_DRIFT:{source}:sun_dir "
                         f"preset={tuple(round(x,6) for x in want)} "
                         f"actual={got}")

    # 1. tri-backend v2 generator params
    gen = (ROOT / "tools/tri_backend_gen_v2.py").read_text()
    m = re.search(
        r"sun_elev_deg=([\d.]+), sun_az_deg=(-?[\d.]+),\s*"
        r"coverage=([\d.]+), slab_lo=([\d.]+), slab_hi=([\d.]+),\s*"
        r"march_steps=(\d+), light_steps=(\d+)", gen)
    if not m:
        drift.append("PRESET_DRIFT:tri_gen_v2:params_block actual=NOT_FOUND")
    else:
        el, az, cov, lo, hi, march, light = m.groups()
        check("tri_gen_v2", "sun_elevation_deg",
              preset["sun_elevation_deg"], float(el))
        check("tri_gen_v2", "sun_azimuth_deg",
              preset["sun_azimuth_deg"], float(az))
        check("tri_gen_v2", "coverage", preset["coverage"], float(cov))
        check("tri_gen_v2", "cloud_base_m", preset["cloud_base_m"],
              float(lo))
        check("tri_gen_v2", "cloud_top_m", preset["cloud_top_m"],
              float(hi))
        check("tri_gen_v2", "march_steps", preset["march_steps"],
              int(march), tol=0)
        check("tri_gen_v2", "light_steps", preset["light_steps"],
              int(light), tol=0)

    # 2. generated beach video shader constants
    frag = (ROOT / "docs/reports/beach-video-20261225/"
            "beach_scene_opengl.frag").read_text()

    def const_float(text, name):
        mm = re.search(rf"{name} = (-?[\d.]+);", text)
        return float(mm.group(1)) if mm else None

    def const_int(text, name):
        mm = re.search(rf"{name} = (\d+);", text)
        return int(mm.group(1)) if mm else None

    def const_vec3(text, name):
        mm = re.search(
            rf"{name} = \w+\((-?[\d.]+), (-?[\d.]+), (-?[\d.]+)\)", text)
        return tuple(float(x) for x in mm.groups()) if mm else None

    check_dir("beach_frag", const_vec3(frag, "SUN_DIR"))
    check("beach_frag", "coverage", preset["coverage"],
          const_float(frag, "COVERAGE"))
    check("beach_frag", "cloud_base_m", preset["cloud_base_m"],
          const_float(frag, "SLAB_LO"))
    check("beach_frag", "cloud_top_m", preset["cloud_top_m"],
          const_float(frag, "SLAB_HI"))
    check("beach_frag", "march_steps", preset["march_steps"],
          const_int(frag, "MARCH_STEPS"), tol=0)
    check("beach_frag", "light_steps", preset["light_steps"],
          const_int(frag, "LIGHT_STEPS"), tol=0)

    # 3. native Metal app constants
    metal = (ROOT / "native/macos-beach-loop/Sources/"
             "Shader.metal").read_text()
    check_dir("shader_metal", const_vec3(metal, "SUN_DIR"))
    check("shader_metal", "coverage", preset["coverage"],
          const_float(metal, "COVERAGE"))
    check("shader_metal", "cloud_base_m", preset["cloud_base_m"],
          const_float(metal, "SLAB_LO"))
    check("shader_metal", "cloud_top_m", preset["cloud_top_m"],
          const_float(metal, "SLAB_HI"))
    swift = (ROOT / "native/macos-beach-loop/Sources/"
             "main.swift").read_text()
    mm = re.search(r"u\.marchSteps = topQuality \? (\d+)", swift)
    check("main_swift", "march_steps", preset["march_steps"],
          int(mm.group(1)) if mm else None, tol=0)
    mm = re.search(r"u\.lightSteps = topQuality \? (\d+)", swift)
    check("main_swift", "light_steps", preset["light_steps"],
          int(mm.group(1)) if mm else None, tol=0)

    # 4. preset v2 look parameters in the generator source
    if "--preset-v2" in sys.argv:
        v2 = json.loads((ROOT / "docs/reports/"
                         "m8-m11-advance6-20261225/"
                         "m8_sunset_preset_v2.json").read_text())
        for field in ("cloud_base_m", "cloud_top_m", "coverage",
                      "sun_elevation_deg", "sun_azimuth_deg",
                      "march_steps", "light_steps"):
            check("preset_v2_composition", field,
                  preset[field], v2[field], tol=0)

        def lit_vec3(pattern):
            mm = re.search(pattern, gen)
            return tuple(float(x) for x in mm.groups()) \
                if mm else None

        def check_vec3(field, pattern):
            got = lit_vec3(pattern)
            want = tuple(v2[field])
            if got is None or any(abs(a - b) > 1e-6
                                  for a, b in zip(want, got)):
                drift.append(
                    f"PRESET_DRIFT:tri_gen_v2:{field} "
                    f"preset={want} actual={got}")

        def check_lit(field, pattern):
            mm = re.search(pattern, gen)
            check("tri_gen_v2", field, v2[field],
                  float(mm.group(1)) if mm else None, tol=1e-6)

        check_vec3("cloud_ambient_base",
                   r"ambient = mix\(vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\), vec3\(")
        check_vec3("cloud_ambient_top",
                   r"ambient = mix\(vec3\([\d.]+, [\d.]+, "
                   r"[\d.]+\), vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\), hf\)")
        check_vec3("cloud_haze_color",
                   r"lit = mix\(lit, vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\), haze")
        check_vec3("shallow_color",
                   r"shallow = vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\)")
        check_lit("cloud_density_contrast_exp",
                  r"pow\(clamp\(dens / 1\.3, 0\.0, 1\.0\), "
                  r"([\d.]+)\)")
        check_lit("cloud_ao_strength",
                  r"ao = exp\(-dens \* ([\d.]+)\)")
        check_lit("cloud_ao_floor",
                  r"ambient \* \(([\d.]+) \+ [\d.]+ \* ao\)")
        check_lit("cloud_haze_mix", r"haze \* ([\d.]+)\)")
        check_lit("shallow_sun_add",
                  r"SUN_COL \* ([\d.]+) \* shadow;\n"
                  r"    float shallow_mix")
        check_lit("shallow_mix_base",
                  r"shallow_mix = smoothstep\(-[\d.]+, -[\d.]+, "
                  r"d\) \* \(([\d.]+) \+")
        check_lit("shallow_mix_lace",
                  r"shallow_mix = smoothstep\(-[\d.]+, -[\d.]+, "
                  r"d\) \* \([\d.]+ \+ ([\d.]+) \* lace\)")
        mm = re.search(
            r"shallow_mix = smoothstep\((-[\d.]+), (-[\d.]+), d\)",
            gen)
        check("tri_gen_v2", "shallow_band_lo_m",
              v2["shallow_band_lo_m"],
              float(mm.group(1)) if mm else None, tol=1e-6)
        check("tri_gen_v2", "shallow_band_hi_m",
              v2["shallow_band_hi_m"],
              float(mm.group(2)) if mm else None, tol=1e-6)
        check_vec3("cloud_sun_tint_base",
                   r"sun_tint = mix\(vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\), vec3\(")
        check_vec3("cloud_sun_tint_top",
                   r"sun_tint = mix\(vec3\([\d.]+, [\d.]+, "
                   r"[\d.]+\), vec3\(([\d.]+), ([\d.]+), "
                   r"([\d.]+)\), hf\)")
        check_lit("cloud_direct_strength",
                  r"direct = sun_tint \* ([\d.]+) \* lt")
        check_lit("cloud_alpha_coeff",
                  r"alpha = 1\.0 - exp\(-dens \* dt \* "
                  r"([\d.]+)\)")
        centers = re.findall(
            r"return vec3\(-?[\d.]+, (-?[\d.]+), "
            r"-[\d.]+\);", gen)
        want_c = v2["rock_centers_y"]
        got_c = [float(x) for x in centers[:5]]
        if len(got_c) != 5 or any(abs(a - b) > 1e-6
                                  for a, b in zip(want_c, got_c)):
            drift.append(
                f"PRESET_DRIFT:tri_gen_v2:rock_centers_y "
                f"preset={want_c} actual={got_c}")
        radii = re.findall(
            r"return vec3\([\d.]+, ([\d.]+), [\d.]+\);", gen)
        want_r = v2["rock_radii_y"]
        got_r = [float(x) for x in radii[:5]]
        if len(got_r) != 5 or any(abs(a - b) > 1e-6
                                  for a, b in zip(want_r, got_r)):
            drift.append(
                f"PRESET_DRIFT:tri_gen_v2:rock_radii_y "
                f"preset={want_r} actual={got_r}")

    if drift:
        print("\n".join(drift))
        print(f"M8_PRESET_SYNC DRIFT {len(drift)} item(s), "
              f"preset {preset['name']} wins")
        return 1
    print(f"M8_PRESET_SYNC OK zero drift "
          f"(preset {preset['name']}: base {preset['cloud_base_m']:.0f}m "
          f"top {preset['cloud_top_m']:.0f}m cov {preset['coverage']} "
          f"sun {preset['sun_elevation_deg']}deg/"
          f"{preset['sun_azimuth_deg']}deg "
          f"steps {preset['march_steps']}/{preset['light_steps']}; "
          f"tri_gen_v2 + beach_frag + Shader.metal + main.swift"
          + (" + preset_v2 look" if "--preset-v2" in sys.argv
             else "") + ")")
    return 0


if __name__ == "__main__":
    sys.exit(main())
