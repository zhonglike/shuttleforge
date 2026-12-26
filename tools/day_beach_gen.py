#!/usr/bin/env python3
"""Daytime beach replica preset generator (2026-12-26).

Derives a Vulkan GLSL 450 fragment shader from the sunset beach-loop
shader (docs/reports/beach-video-20261225/beach_scene_opengl.frag)
without overwriting it: daytime blue sky, sun right-of-center behind a
cloud gap with god rays, turquoise sea, diagonal shoreline (far left,
near right), green headland far left, no rocks. 4 s seamless loop
(swash 4 s x1, all dynamics periodic in 4 s).
Output: docs/reports/day-beach-replica-20261226/day_beach_vulkan.{frag,vert}
"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "docs/reports/beach-video-20261225/beach_scene_opengl.frag"
OUT = ROOT / "docs/reports/day-beach-replica-20261226"
# v2 (2026-12-26): `day_beach_gen.py v2` writes OUT/v2/ with iteration-11
# tuning toward the reference (cumulus towers/dark bases/gold rims,
# stronger god rays, deeper teal sea + gold glitter path, warmer sand,
# wider foam lace). Default invocation regenerates v1 unchanged.
# v3 (2026-12-26, fifty-fourth cut B): `day_beach_gen.py v3` writes
# OUT/v3/ = v2 + iteration-12 small step (taller/narrower cloud
# towers, wider foam swash/breaker lace). v1/v2 outputs unchanged.
V3 = len(sys.argv) > 1 and sys.argv[1] == "v3"
V2 = V3 or (len(sys.argv) > 1 and sys.argv[1] == "v2")
if V3:
    OUT = OUT / "v3"
elif V2:
    OUT = OUT / "v2"
s = SRC.read_text()

def sub(old, new, count=1):
    global s
    assert old in s, f"anchor missing: {old[:70]}"
    s = s.replace(old, new, count)

# --- Vulkan header / push constants (FLIP=-1: Vulkan fragcoord y-down) ---
sub("#version 330 core\nuniform float u_time;\nuniform vec2 u_res;\nconst float FLIP = 1.0;",
    "#version 450\nlayout(push_constant) uniform PC { vec4 v; } pc;\n"
    "#define u_time pc.v.x\n#define u_res pc.v.yz\nconst float FLIP = -1.0;")
sub("out vec4 o_color;", "layout(location = 0) out vec4 o_color;")

# --- daytime sun / sky / clouds ---
sub("const vec3 SUN_DIR = vec3(-0.069685, 0.045363, -0.996537);",
    "const vec3 SUN_DIR = vec3(-0.2170, 0.1010, -0.9710);")
sub("const vec3 SUN_COL = vec3(1.0, 0.52, 0.26);",
    "const vec3 SUN_COL = vec3(1.0, 0.74, 0.45);")
sub("const float COVERAGE = 0.480000;", "const float COVERAGE = 0.550000;")
sub("const int MARCH_STEPS = 64;", "const int MARCH_STEPS = 24;")
sub("const float SLAB_LO = 300.000000;", "const float SLAB_LO = 190.000000;")
sub("const float SLAB_HI = 620.000000;", "const float SLAB_HI = 780.000000;")
sub("const vec3 FIELD_OFF = vec3(-700.000000, 0.000000, 950.000000);",
    "const vec3 FIELD_OFF = vec3(-620.000000, 0.000000, 420.000000);")
sub("const float CAM_H = 6.000000;", "const float CAM_H = 3.600000;")
sub("const float SHORE_Z = -26.000000;", "const float SHORE_Z = -34.000000;")

# --- 8 s seamless loop ---
sub("const float LOOP_T = 16.0;", "const float LOOP_T = 4.0;")
sub("int ik = int(mod(k + 2.0, 4.0) + 0.5);",
    "int ik = 0;")

# --- sky_color: daytime blue with warm horizon + gold sun glow ---
sky_old = re.search(r"vec3 sky_color\(vec3 dir\) \{.*?\n\}\n", s, re.S).group(0)
sky_new = """vec3 sky_color(vec3 dir) {
  float h = clamp(dir.y, 0.0, 1.0);
  vec3 col = mix(vec3(1.12, 0.82, 0.55), vec3(0.55, 0.68, 0.88),
                 smoothstep(0.0, 0.055, h));
  col = mix(col, vec3(0.10, 0.34, 0.80), smoothstep(0.06, 0.42, h));
  float haze_var = fbm(vec3(dir.x * 6.0, dir.y * 22.0, dir.z * 6.0), 2);
  col = col * (0.94 + 0.12 * haze_var * (1.0 - smoothstep(0.0, 0.25, h)));
  float sd = max(dot(dir, SUN_DIR), 0.0);
  col = col + SUN_COL * (pow(sd, 6.0) * 0.20 + pow(sd, 24.0) * 0.45 +
                         pow(sd, 110.0) * 2.2 + pow(sd, 420.0) * 3.5);
  col = col + vec3(1.0, 0.82, 0.55) * 20.0 * smoothstep(0.99988, 0.99997, sd);
  return col;
}
"""
s = s.replace(sky_old, sky_new)

# --- cloud lighting: bright white tops, blue-grey bases, gold rims ---
sub("vec3 ambient = mix(vec3(0.25, 0.21, 0.27), vec3(0.46, 0.54, 0.70), hf);",
    "vec3 ambient = mix(vec3(0.34, 0.38, 0.48), vec3(0.62, 0.70, 0.86), hf);")
sub("vec3 sun_tint = mix(vec3(1.0, 0.36, 0.11), vec3(1.0, 0.63, 0.40), hf);",
    "vec3 sun_tint = mix(vec3(1.0, 0.62, 0.34), vec3(1.0, 0.86, 0.66), hf);")
sub("lit = mix(lit, vec3(0.58, 0.42, 0.38), haze * 0.32);",
    "lit = mix(lit, vec3(0.62, 0.68, 0.80), haze * 0.30);")
sub("vec3 lit = mix(vec3(0.42, 0.47, 0.62), vec3(0.98, 0.60, 0.44),",
    "vec3 lit = mix(vec3(0.66, 0.72, 0.86), vec3(1.05, 0.82, 0.60),")
# stronger god-ray shafts, fan below sun
sub("col = col + SUN_COL * shafts * 0.055 * (1.0 - clouds.a * 0.55);",
    "col = col + SUN_COL * shafts * 0.16 * (1.0 - clouds.a * 0.35);")

# --- diagonal shoreline: far at left, near at right (all shore lines) ---
s = s.replace("float shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);",
              "float shore = SHORE_Z + p.x * 0.45 + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);")
s = s.replace("shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);",
              "shore = SHORE_Z + p.x * 0.45 + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);")

# --- turquoise sea (both ground paths), pale fog, bright sand ---
s = s.replace("vec3 deep = vec3(0.006, 0.045, 0.075);",
              "vec3 deep = vec3(0.004, 0.30, 0.34);")
s = s.replace("vec3 sss = vec3(0.01, 0.13, 0.11) * crest *",
              "vec3 sss = vec3(0.02, 0.42, 0.36) * crest *")
s = s.replace("sky_refl = mix(sky_refl, vec3(0.85, 0.45, 0.38),",
              "sky_refl = mix(sky_refl, vec3(0.95, 0.78, 0.55),")
s = s.replace("sky_refl = mix(sky_refl, vec3(0.80, 0.48, 0.36),",
              "sky_refl = mix(sky_refl, vec3(0.95, 0.78, 0.55),")
s = s.replace("col = mix(col, vec3(0.16, 0.12, 0.09) * (0.4 + 0.6 * shadow) +",
              "col = mix(col, vec3(0.35, 0.55, 0.45) * (0.4 + 0.6 * shadow) +")
s = s.replace("vec3 fog_col = mix(vec3(0.96, 0.52, 0.30), vec3(0.42, 0.38, 0.44),",
              "vec3 fog_col = mix(vec3(0.98, 0.80, 0.58), vec3(0.55, 0.66, 0.84),")
s = s.replace("vec3 albedo = vec3(0.62, 0.50, 0.36);",
              "vec3 albedo = vec3(0.82, 0.64, 0.42);")
s = s.replace("col = col + vec3(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;",
              "col = col + vec3(0.98, 0.80, 0.55) * fres * wet * 0.55 * shadow;")

# --- no rocks in reference: shade_scene goes straight to ground ---
scene_old = re.search(r"vec3 shade_scene\(vec3 ro, vec3 dir\) \{.*?\n\}\n", s, re.S).group(0)
s = s.replace(scene_old,
              "vec3 shade_scene(vec3 ro, vec3 dir) {\n"
              "  return shade_ground_v2(ro, dir);\n}\n")
# rock shadow/AO/foam rings off (distance huge)
s = s.replace("float shadow = cloud_shadow(p) * rock_ground_shadow(p.xz);",
              "float shadow = cloud_shadow(p);")

# --- camera: horizon at frame center, sun upper right; headland + flare ---
sub("ndc.y * 0.466300 - 0.050000 +", "ndc.y * 0.466300 - 0.005000 +")
sub("vec2 sun_ndc = vec2(-0.1056, 0.2346);",
    "vec2 sun_ndc = vec2(0.2740, 0.2160);")
sub("col = col + vec3(1.0, 0.62, 0.38) * flare;",
    "col = col + vec3(1.0, 0.80, 0.52) * flare;")
# green headland far left, inserted before tonemap saturation mix
sub("col = mix(vec3(dot(col, vec3(0.2126, 0.7152, 0.0722))), col, 1.08);",
    """{
    float hill_top = -0.005 + 0.055 * smoothstep(-1.0, -0.62, ndc.x)
                   + 0.012 * sin(ndc.x * 23.0);
    float hill = smoothstep(0.004, -0.004, ndc.y - hill_top)
               * smoothstep(-0.52, -0.60, ndc.x)
               * smoothstep(-0.10, -0.03, ndc.y);
    float veg = fbm(vec3(ndc.x * 90.0, ndc.y * 90.0, 4.0), 3);
    vec3 hill_col = mix(vec3(0.03, 0.16, 0.05), vec3(0.10, 0.34, 0.10), veg);
    col = mix(col, hill_col, hill * 0.96);
  }
  col = mix(vec3(dot(col, vec3(0.2126, 0.7152, 0.0722))), col, 1.20);""")
sub("float exposure = 1.02 *", "float exposure = 1.10 *")


# --- iteration 2: contrast, sun, headland, speed ---
sub("vec3 ambient = mix(vec3(0.34, 0.38, 0.48), vec3(0.62, 0.70, 0.86), hf);",
    "vec3 ambient = mix(vec3(0.20, 0.24, 0.36), vec3(0.55, 0.64, 0.82), hf);")
sub("vec3 direct = sun_tint * 3.6 * lt * phase",
    "vec3 direct = sun_tint * 4.6 * lt * phase")
sub("col = col + SUN_COL * shafts * 0.16 * (1.0 - clouds.a * 0.35);",
    "col = col + SUN_COL * shafts * 0.34 * (1.0 - clouds.a * 0.30);")
sub("float hill_top = -0.005 + 0.055 * smoothstep(-1.0, -0.62, ndc.x)",
    "float hill_top = -0.012 + 0.038 * smoothstep(-1.0, -0.66, ndc.x)")
sub("* smoothstep(-0.52, -0.60, ndc.x)", "* smoothstep(-0.60, -0.68, ndc.x)")
sub("vec3 hill_col = mix(vec3(0.03, 0.16, 0.05), vec3(0.10, 0.34, 0.10), veg);",
    "vec3 hill_col = mix(vec3(0.015, 0.09, 0.03), vec3(0.05, 0.20, 0.06), veg);")
sub("col = mix(col, hill_col, hill * 0.96);",
    "col = mix(col, hill_col, hill * 0.92);")
# speed: fbm billow instead of 27-tap worley x2; fewer light/shadow taps
sub("float billow = worley3(bq + FIELD_OFF * 0.0026);",
    "float billow = fbm(bq * 1.7 + FIELD_OFF * 0.0026, 3);")
sub("float billow2 = worley3(bq * 2.7 + vec3(5.0));",
    "float billow2 = fbm(bq * 4.5 + vec3(5.0), 2);")
sub("const int LIGHT_STEPS = 8;", "const int LIGHT_STEPS = 5;")
sub("for (int k = 0; k < 4; k++) {\n    float target_y",
    "for (int k = 0; k < 2; k++) {\n    float target_y")
sub("float scale = 0.052 *", "float scale = 0.034 *")
sub("float exposure = 1.10 *", "float exposure = 0.96 *")


# --- iteration 3: blue gaps back, sun disc tame, speed ---
sub("vec3 ambient = mix(vec3(0.20, 0.24, 0.36), vec3(0.55, 0.64, 0.82), hf);",
    "vec3 ambient = mix(vec3(0.30, 0.34, 0.46), vec3(0.62, 0.70, 0.86), hf);")
sub("col = col + vec3(1.0, 0.82, 0.55) * 20.0 * smoothstep(0.99988, 0.99997, sd);",
    "col = col + vec3(1.0, 0.82, 0.55) * 5.0 * smoothstep(0.99993, 0.99998, sd);")
sub("col = col + SUN_COL * shafts * 0.34 * (1.0 - clouds.a * 0.30);",
    "col = col + SUN_COL * shafts * 0.20 * (1.0 - clouds.a * 0.30);")
sub("const int LIGHT_STEPS = 5;", "const int LIGHT_STEPS = 4;")
sub("for (int k = 0; k < 8; k++) {\n      vec3 p = ro + dir * ct;",
    "for (int k = 0; k < 4; k++) {\n      vec3 p = ro + dir * ct;")
sub("float cdt = (ct1 - ct0) / 8.0;", "float cdt = (ct1 - ct0) / 4.0;")


# --- iteration 4: plane-projected cumulus (composition + speed) ---
march_old = re.search(r"vec4 march_clouds\(vec3 ro, vec3 dir, float jitter\) \{.*?\n\}\n", s, re.S).group(0)
march_new = """vec4 march_clouds(vec3 ro, vec3 dir, float jitter) {
  if (dir.y < 0.004) return vec4(0.0);
  float mu = max(dot(dir, SUN_DIR), 0.0);
  // project onto cloud plane; u stretches near horizon like perspective
  vec2 cp = vec2(dir.x / max(dir.y, 0.03), 1.0 / max(dir.y, 0.03));
  vec2 q = vec2(cp.x * 0.16, cp.y * 0.055);
  q += vec2(0.05 * sin(loop_w()), 0.0);
  vec2 warp = vec2(fbm(vec3(q * 1.4, 3.0), 3), fbm(vec3(q * 1.4 + 7.0, 5.0), 3)) - 0.5;
  vec2 wq = q + warp * 0.55;
  float shape = 0.62 * fbm(vec3(wq * 1.15, 1.0), 4)
              + 0.38 * fbm(vec3(wq * 3.1 + 4.0, 2.0), 3);
  // composition masks in view space: tower left-center, band right,
  // blue gaps top corners, cloud deck across sun height
  float vx = dir.x / max(-dir.z, 0.2);
  float vy = dir.y / max(-dir.z, 0.2);
  float tower = exp(-pow((vx + 0.34) / 0.42, 2.0)) * smoothstep(0.02, 0.30, vy);
  float band = smoothstep(0.05, 0.55, vx) * exp(-pow((vy - 0.16) / 0.20, 2.0));
  float deck = exp(-pow((vy - 0.10) / 0.11, 2.0));
  float topgap = smoothstep(0.42, 0.75, vy) * (0.45 + 0.55 * smoothstep(0.1, 0.7, abs(vx)));
  float cover = shape + tower * 0.30 + band * 0.16 + deck * 0.13 - topgap * 0.30;
  float dens = smoothstep(0.52, 0.78, cover);
  // billow detail + erosion
  float bil = fbm(vec3(wq * 5.2 + 9.0, 6.0), 3);
  dens *= 0.75 + 0.45 * bil;
  dens = clamp(dens, 0.0, 1.0);
  if (dens < 0.003) return vec4(0.0);
  // fake volume lighting: vertical gradient + density AO + sun rim
  float grad = fbm(vec3(wq * 1.15 + vec2(0.0, 0.06), 1.0), 3)
             - fbm(vec3(wq * 1.15 - vec2(0.0, 0.06), 1.0), 3);
  float lit_top = clamp(0.55 + grad * 2.6 + vy * 0.9, 0.0, 1.0);
  vec3 base_col = vec3(0.30, 0.34, 0.46);
  vec3 top_col = vec3(1.18, 1.10, 1.02);
  vec3 col = mix(base_col, top_col, lit_top);
  col = mix(col, vec3(1.25, 0.92, 0.62), pow(mu, 5.0) * 0.75);
  col *= 0.72 + 0.38 * bil;
  float alpha = dens * 0.96 * smoothstep(0.004, 0.030, dir.y);
  return vec4(col * alpha, alpha);
}
"""
s = s.replace(march_old, march_new)
# cloud_shadow: cheap analytic (no density taps)
shadow_old = re.search(r"float cloud_shadow\(vec3 p\) \{.*?\n\}\n", s, re.S).group(0)
s = s.replace(shadow_old,
  "float cloud_shadow(vec3 p) {\n"
  "  float n = fbm(vec3(p.x * 0.006 + 0.4 * sin(loop_w()), 2.0, p.z * 0.006), 2);\n"
  "  return mix(0.55, 1.0, smoothstep(0.35, 0.75, n));\n}\n")


# --- iteration 5: yaw along coast, cloud density, sky contrast ---
sub("float dens = smoothstep(0.52, 0.78, cover);",
    "float dens = smoothstep(0.38, 0.62, cover);")
sub("vec3 base_col = vec3(0.30, 0.34, 0.46);",
    "vec3 base_col = vec3(0.22, 0.27, 0.40);")
sub("col = mix(col, vec3(0.10, 0.34, 0.80), smoothstep(0.06, 0.42, h));",
    "col = mix(col, vec3(0.04, 0.26, 0.74), smoothstep(0.05, 0.34, h));")
sub("col = col + SUN_COL * (pow(sd, 6.0) * 0.20 + pow(sd, 24.0) * 0.45 +",
    "col = col + SUN_COL * (pow(sd, 6.0) * 0.08 + pow(sd, 24.0) * 0.28 +")
sub("vec3 deep = vec3(0.004, 0.30, 0.34);",
    "vec3 deep = vec3(0.002, 0.20, 0.28);")
sub("float scale = 0.034 *", "float scale = 0.020 *")
sub("float wet = 1.0 - smoothstep(2.0, 10.0, d);",
    "float wet = 1.0 - smoothstep(3.0, 17.0, d);")
# camera yaw 0.45 rad along coast: rotate view dir into world
sub("vec3 col;\n  if (dir.y > 0.0) {",
    "float cy = cos(0.45); float sy = sin(0.45);\n"
    "  dir = normalize(vec3(cy * dir.x + sy * dir.z, dir.y,\n"
    "                       -sy * dir.x + cy * dir.z));\n"
    "  vec3 col;\n  if (dir.y > 0.0) {")
sub("float tower = exp(-pow((vx + 0.34) / 0.42, 2.0))",
    "float tower = exp(-pow((vx + 0.10) / 0.42, 2.0))")


# --- iteration 6: puffy cumulus in view space, camera to shoreline ---
sub("vec2 cp = vec2(dir.x / max(dir.y, 0.03), 1.0 / max(dir.y, 0.03));\n  vec2 q = vec2(cp.x * 0.16, cp.y * 0.055);",
    "float pvx = dir.x / max(-dir.z, 0.2);\n  float pvy = dir.y / max(-dir.z, 0.2);\n"
    "  vec2 q = vec2(pvx * 1.35, pvy * 2.1);")
sub("float dens = smoothstep(0.38, 0.62, cover);",
    "float dens = smoothstep(0.44, 0.66, cover);")
sub("vec3 base_col = vec3(0.22, 0.27, 0.40);",
    "vec3 base_col = vec3(0.16, 0.20, 0.32);")
sub("vec3 top_col = vec3(1.18, 1.10, 1.02);",
    "vec3 top_col = vec3(1.05, 1.00, 0.94);")
sub("col = mix(col, vec3(1.25, 0.92, 0.62), pow(mu, 5.0) * 0.75);",
    "col = mix(col, vec3(1.20, 0.90, 0.60), pow(mu, 5.0) * 0.45);")
sub("0.85 * sin(w + 1.1));", "-15.0 + 0.85 * sin(w + 1.1));")
sub("const float CAM_H = 3.600000;", "const float CAM_H = 2.800000;")


# --- iteration 7: cloud internal shading, sun gap, closer shore ---
sub("vec2 q = vec2(pvx * 1.35, pvy * 2.1);",
    "vec2 q = vec2(pvx * 2.0, pvy * 3.0);")
sub("col *= 0.72 + 0.38 * bil;",
    "col *= 0.42 + 0.75 * bil;\n"
    "  col *= mix(0.55, 1.05, clamp(vy * 2.2, 0.0, 1.0));\n"
    "  dens *= 1.0 - 0.60 * pow(mu, 30.0);")
sub("-15.0 + 0.85 * sin(w + 1.1));", "-22.0 + 0.85 * sin(w + 1.1));")
sub("const float CAM_H = 2.800000;", "const float CAM_H = 2.400000;")
sub("vec3 hill_col = mix(vec3(0.015, 0.09, 0.03), vec3(0.05, 0.20, 0.06), veg);",
    "vec3 hill_col = mix(vec3(0.02, 0.07, 0.03), vec3(0.06, 0.16, 0.07), veg);\n"
    "    hill_col = mix(hill_col, vec3(0.45, 0.55, 0.62), 0.35);")


# --- iteration 8: tower left, cloud contrast, sun glow tame ---
sub("float tower = exp(-pow((vx + 0.10) / 0.42, 2.0)) * smoothstep(0.02, 0.30, vy);",
    "float tower = exp(-pow((vx + 0.38) / 0.40, 2.0)) * smoothstep(0.02, 0.30, vy);")
sub("float cover = shape + tower * 0.30 + band * 0.16 + deck * 0.13 - topgap * 0.30;",
    "float cover = shape + tower * 0.52 + band * 0.16 + deck * 0.13 - topgap * 0.30;")
sub("float dens = smoothstep(0.44, 0.66, cover);",
    "float dens = smoothstep(0.46, 0.60, cover);")
sub("vec3 base_col = vec3(0.16, 0.20, 0.32);",
    "vec3 base_col = vec3(0.12, 0.16, 0.28);")
sub("pow(sd, 110.0) * 2.2 + pow(sd, 420.0) * 3.5",
    "pow(sd, 110.0) * 1.1 + pow(sd, 420.0) * 2.0")


# --- iteration 9: view-space masks after yaw, wash tame ---
sub("float tower = exp(-pow((vx + 0.38) / 0.40, 2.0)) * smoothstep(0.02, 0.30, vy);",
    "float tower = exp(-pow((vx + 0.85) / 0.38, 2.0)) * smoothstep(0.02, 0.30, vy);")
sub("float band = smoothstep(0.05, 0.55, vx)",
    "float band = smoothstep(-0.35, 0.10, vx)")
sub("col *= 0.42 + 0.75 * bil;",
    "col *= 0.35 + 0.55 * bil + 0.45 * cover;")
sub("float wash = clamp(lead + riv * 0.45, 0.0, 1.0);",
    "float wash = clamp(lead * 0.8 + riv * 0.18, 0.0, 1.0);")


# --- iteration 10: cloud shading depth, seamless grain ---
sub("float lit_top = clamp(0.55 + grad * 2.6 + vy * 0.9, 0.0, 1.0);",
    "float lit_top = clamp(0.30 + grad * 4.5 + vy * 0.8, 0.0, 1.0);")
sub("col *= 0.35 + 0.55 * bil + 0.45 * cover;",
    "col *= 0.28 + 0.45 * bil + 0.40 * cover;")
sub("float grain_seed = mod(floor(u_time * 24.0), 384.0);",
    "float grain_seed = mod(floor(u_time * 60.0), 240.0);")

if V2:
    # --- iteration 11 (v2): cumulus towers, god rays, sea, sand, foam ---
    # clouds: less coverage (blue gaps), smaller puffs, darker bases,
    # brighter warm tops, stronger gold rim toward sun
    sub("vec2 q = vec2(pvx * 2.0, pvy * 3.0);",
        "vec2 q = vec2(pvx * 2.6, pvy * 3.6);")
    sub("float tower = exp(-pow((vx + 0.85) / 0.38, 2.0)) * smoothstep(0.02, 0.30, vy);",
        "float tower = exp(-pow((vx + 0.85) / 0.32, 2.0)) * smoothstep(0.02, 0.30, vy)\n"
        "                + 0.7 * exp(-pow((vx - 0.55) / 0.30, 2.0)) * smoothstep(0.05, 0.35, vy);")
    sub("float cover = shape + tower * 0.52 + band * 0.16 + deck * 0.13 - topgap * 0.30;",
        "float cover = shape + tower * 0.58 + band * 0.22 + deck * 0.08 - topgap * 0.42;")
    sub("float dens = smoothstep(0.46, 0.60, cover);",
        "float dens = smoothstep(0.52, 0.68, cover);")
    sub("float lit_top = clamp(0.30 + grad * 4.5 + vy * 0.8, 0.0, 1.0);",
        "float lit_top = clamp(0.12 + grad * 6.0 + vy * 0.7, 0.0, 1.0);")
    sub("vec3 base_col = vec3(0.12, 0.16, 0.28);",
        "vec3 base_col = vec3(0.07, 0.10, 0.20);")
    sub("vec3 top_col = vec3(1.05, 1.00, 0.94);",
        "vec3 top_col = vec3(1.18, 1.12, 1.04);")
    sub("col = mix(col, vec3(1.20, 0.90, 0.60), pow(mu, 5.0) * 0.45);",
        "col = mix(col, vec3(1.25, 0.92, 0.60), pow(mu, 8.0) * 0.55);")
    sub("col *= 0.28 + 0.45 * bil + 0.40 * cover;",
        "col *= 0.18 + 0.60 * bil + 0.34 * cover;")
    sub("float alpha = dens * 0.96 * smoothstep(0.004, 0.030, dir.y);",
        "float alpha = dens * 0.98 * smoothstep(0.004, 0.030, dir.y);")
    # sun + god rays: warmer, stronger radial shafts blocked by cloud
    sub("const vec3 SUN_COL = vec3(1.0, 0.74, 0.45);",
        "const vec3 SUN_COL = vec3(1.0, 0.70, 0.38);")
    sub("pow(sd, 110.0) * 1.1 + pow(sd, 420.0) * 2.0",
        "pow(sd, 110.0) * 1.8 + pow(sd, 420.0) * 3.2")
    sub("col = col + vec3(1.0, 0.82, 0.55) * 5.0 * smoothstep(0.99993, 0.99998, sd);",
        "col = col + vec3(1.0, 0.82, 0.55) * 9.0 * smoothstep(0.99993, 0.99998, sd);")
    sub("float shafts = pow(mu, 6.0) * (0.5 + 0.5 * sin(ang * 7.0 + 1.3)) *\n"
        "                   (0.5 + 0.5 * sin(ang * 13.0));",
        "float shafts = pow(mu, 3.5) * (0.5 + 0.5 * sin(ang * 9.0 + 1.3)) *\n"
        "                   (0.5 + 0.5 * sin(ang * 17.0));")
    sub("col = col + SUN_COL * shafts * 0.20 * (1.0 - clouds.a * 0.30);",
        "col = col + SUN_COL * shafts * 0.45 * (1.0 - clouds.a * 0.55);")
    # sea: deeper teal, broader/stronger gold glitter path
    s = s.replace("vec3 deep = vec3(0.002, 0.20, 0.28);",
                  "vec3 deep = vec3(0.002, 0.13, 0.20);")
    s = s.replace("vec3 sss = vec3(0.02, 0.42, 0.36) * crest *",
                  "vec3 sss = vec3(0.01, 0.34, 0.30) * crest *")
    sub("float rough = mix(0.028, 0.20, clamp(t / 900.0, 0.0, 1.0)) *",
        "float rough = mix(0.05, 0.12, clamp(t / 900.0, 0.0, 1.0)) *")
    sub("col = col + SUN_COL * 10.0 * ggx(n, v, SUN_DIR, rough) *",
        "col = col + SUN_COL * 30.0 * ggx(n, v, SUN_DIR, rough) *")
    sub("col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0)) + sss;",
        "col = mix(deep, sky_refl, clamp(fres * 0.78, 0.0, 1.0)) + sss;")
    sub("col *= mix(0.55, 1.05, clamp(vy * 2.2, 0.0, 1.0));",
        "col *= mix(0.38, 1.05, clamp(vy * 2.6, 0.0, 1.0));")
    sub("clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.50) * fres);",
        "clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.30) * fres);")
    sub("smoothstep(0.20, 0.72, lace + 0.50 * bubble);",
        "smoothstep(0.10, 0.55, lace + 0.50 * bubble);")
    # foam lace wider/brighter
    sub("float lead = exp(-abs(depth - 0.18) * 1.9) *",
        "float lead = exp(-abs(depth - 0.18) * 1.1) *")
    sub("float foam = clamp(lead + breaker * 0.8 + streak * 0.55 +",
        "float foam = clamp(lead + breaker * 1.0 + streak * 0.8 +")
    # sand warmer gold, finer grain; headland darker green, less haze
    s = s.replace("vec3 albedo = vec3(0.82, 0.64, 0.42);",
                  "vec3 albedo = vec3(0.95, 0.72, 0.44);")
    sub("float scale = 0.020 *", "float scale = 0.013 *")
    sub("vec3 hill_col = mix(vec3(0.02, 0.07, 0.03), vec3(0.06, 0.16, 0.07), veg);",
        "vec3 hill_col = mix(vec3(0.01, 0.06, 0.02), vec3(0.04, 0.15, 0.05), veg);")
    sub("hill_col = mix(hill_col, vec3(0.45, 0.55, 0.62), 0.35);",
        "hill_col = mix(hill_col, vec3(0.45, 0.55, 0.62), 0.12);")
    sub("col = mix(col, hill_col, hill * 0.92);",
        "col = mix(col, hill_col, hill * 0.97);")
    sub("col = mix(vec3(dot(col, vec3(0.2126, 0.7152, 0.0722))), col, 1.20);",
        "col = mix(vec3(dot(col, vec3(0.2126, 0.7152, 0.0722))), col, 1.26);")
    sub("float exposure = 0.96 *", "float exposure = 1.00 *")

if V3:
    # --- iteration 12 (v3): cloud towers + foam, small step ---
    # towers: main tower narrower/taller, secondary tower
    # lifted, tower weight up, density threshold up so blue
    # gaps survive the extra tower mass; top lighting steeper
    sub("float tower = exp(-pow((vx + 0.85) / 0.32, 2.0)) * smoothstep(0.02, 0.30, vy)\n"
        "                + 0.7 * exp(-pow((vx - 0.55) / 0.30, 2.0)) * smoothstep(0.05, 0.35, vy);",
        "float tower = exp(-pow((vx + 0.85) / 0.27, 2.0)) * smoothstep(0.01, 0.42, vy)\n"
        "                + 0.75 * exp(-pow((vx - 0.55) / 0.26, 2.0)) * smoothstep(0.03, 0.45, vy);")
    sub("float cover = shape + tower * 0.58 + band * 0.22 + deck * 0.08 - topgap * 0.42;",
        "float cover = shape + tower * 0.64 + band * 0.22 + deck * 0.06 - topgap * 0.46;")
    sub("float dens = smoothstep(0.52, 0.68, cover);",
        "float dens = smoothstep(0.54, 0.70, cover);")
    sub("float lit_top = clamp(0.12 + grad * 6.0 + vy * 0.7, 0.0, 1.0);",
        "float lit_top = clamp(0.10 + grad * 6.5 + vy * 0.75, 0.0, 1.0);")
    # foam: wider swash lead + breaker/streak lace, wash up
    sub("float lead = exp(-abs(depth - 0.18) * 1.1) *",
        "float lead = exp(-abs(depth - 0.18) * 0.85) *")
    sub("float foam = clamp(lead + breaker * 1.0 + streak * 0.8 +",
        "float foam = clamp(lead + breaker * 1.15 + streak * 0.95 +")
    sub("float wash = clamp(lead * 0.8 + riv * 0.18, 0.0, 1.0);",
        "float wash = clamp(lead * 0.9 + riv * 0.22, 0.0, 1.0);")
    sub("smoothstep(0.10, 0.55, lace + 0.50 * bubble);",
        "smoothstep(0.06, 0.48, lace + 0.50 * bubble);")

OUT.mkdir(parents=True, exist_ok=True)
(OUT / "day_beach_vulkan.frag").write_text(s)
(OUT / "day_beach_vulkan.vert").write_text(
    "#version 450\nvoid main() {\n"
    "  vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));\n"
    "  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n}\n")
print("wrote", OUT / "day_beach_vulkan.frag", len(s), "bytes")
