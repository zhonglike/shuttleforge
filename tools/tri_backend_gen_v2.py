#!/usr/bin/env python3
"""Tri-backend sea-view promo shader v2 (2026-12-25 owner corrections).

v1 (6a191fa) rejected on foreground: flat orange sand plane, no rocks,
lavender-pink sky, low blobby clouds. v2 keeps the accepted ocean /
volumetric-cloud method and parameters family, and changes:
  * Sand: per-grain jittered lattice -- every grain has its own dome
    normal, tilt, palette (quartz/shell/amber/dark mineral), crevice
    AO and microfacet glint, footprint-faded against moire; wet band
    darkens + mirrors, dry band scatters, ripple normal, bubble foam.
  * Rocks: 5 solid SDF raymarched boulders (noise-displaced ellipsoid,
    strata, ridged cracks, mineral speckle, wet waterline, algae band,
    soft sun shadow, ground contact AO + long cast shadow, foam ring).
  * Composition (photo-real target): cloud slab raised (preset 300-620 m),
    coverage restrained 0.48, sun below the clouds near the horizon
    (elev 2.6 deg) almost straight into the lens (az -4 deg) so the
    glitter path runs at the camera into the wet-sand streak; cloud
    bases warm-lit, tops cool; natural sunset gradient, no lavender;
    restrained lens flare ghosts; saturation 1.08.

One restricted-GLSL source for the new code is mechanically translated
to WGSL and MSL so the four dialects cannot drift in algorithm; the
unchanged v1 body (clouds/ocean/sky base) is patched by exact-string
replacement with assertions. Outputs go to the v2 evidence subdir with
the same shader filenames so tools/tri_backend_render.cpp works as-is.
Promo render, NOT a gameplay screenshot. Metal page needs re-copying
to the owner Mac by the parent agent.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tri_backend_gen as v1  # noqa: E402

OUT = sys.argv[1] if len(sys.argv) > 1 else \
    "docs/reports/tri-backend-20261225/v2"

# ---- v2 parameters (composition) -------------------------------------
v1.P.update(
    # Promo preset m8_sunset_promo_20261225 is the single
    # source (tools/m8_preset_sync.py enforces, preset wins).
    sun_elev_deg=2.6, sun_az_deg=-4.0,
    coverage=0.48, slab_lo=300.0, slab_hi=620.0,
    march_steps=64, light_steps=8,
    field_offset=(-700.0, 0.0, 950.0),
)
import math  # noqa: E402
_el = math.radians(v1.P["sun_elev_deg"])
_az = math.radians(v1.P["sun_az_deg"])
v1.P["sun"] = (math.sin(_az) * math.cos(_el), math.sin(_el),
               -math.cos(_az) * math.cos(_el))

# horizontal world footprint of one pixel at distance 1 (for grain LOD)
FPX = 2.0 * v1.P["aspect"] * v1.P["fov_tan"] / v1.P["width"]

# ---- new shader code, restricted GLSL subset -------------------------
# Rules for the mechanical translator: no ternary, no arrays, no
# const locals, declarations are `type name = expr;`, casts int()/float().
NEW_GLSL = r"""
float hash21(vec2 cell, float seed) {
  return hashf(ivec3(int(cell.x), int(cell.y), int(seed)));
}
vec3 rock_center(int i) {
  if (i == 0) return vec3(-10.5, 0.15, -22.0);
  if (i == 1) return vec3(11.5, 0.1, -26.0);
  if (i == 2) return vec3(-20.0, -0.1, -38.0);
  if (i == 3) return vec3(21.0, -0.15, -44.0);
  return vec3(-4.6, -0.05, -14.0);
}
vec3 rock_radii(int i) {
  if (i == 0) return vec3(2.4, 2.05, 1.8);
  if (i == 1) return vec3(2.8, 2.2, 2.1);
  if (i == 2) return vec3(3.4, 1.95, 2.4);
  if (i == 3) return vec3(4.0, 2.15, 2.8);
  return vec3(0.8, 0.58, 0.7);
}
float rock_sdf_one(vec3 p, int i) {
  vec3 c = rock_center(i);
  vec3 r = rock_radii(i);
  vec3 q = (p - c) / r;
  float d = (length(q) - 1.0) * min(r.x, min(r.y, r.z));
  float disp = (fbm(p * 0.55 + c * 0.31, 3) - 0.5) * 1.05;
  disp = disp + (fbm(p * 1.8 + c * 0.17, 2) - 0.5) * 0.30;
  disp = disp + 0.025 * sin(p.y * 7.0 + fbm(p * 0.8, 2) * 6.0);
  float base_disp = (fbm(vec3(p.x * 1.35, c.y * 7.0 + 3.0, p.z * 1.35), 2) - 0.5) * 0.62 *
                    (1.0 - smoothstep(-0.15, 0.85, p.y));
  return d + disp * smoothstep(-1.10, 0.35, p.y) + base_disp;
}
float rock_sdf(vec3 p) {
  float d = 1e5;
  for (int i = 0; i < 5; i++) {
    vec3 c = rock_center(i);
    vec3 r = rock_radii(i);
    float bound = length(p - c) - max(r.x, max(r.y, r.z)) - 0.6;
    float di = bound;
    if (bound < 0.8) di = rock_sdf_one(p, i);
    d = min(d, di);
  }
  return d;
}
vec3 rock_normal(vec3 p, float eps) {
  vec2 e = vec2(1.0, -1.0) * eps;
  float d1 = rock_sdf(p + vec3(e.x, e.y, e.y));
  float d2 = rock_sdf(p + vec3(e.y, e.y, e.x));
  float d3 = rock_sdf(p + vec3(e.y, e.x, e.y));
  float d4 = rock_sdf(p + vec3(e.x, e.x, e.x));
  vec3 g = vec3(e.x, e.y, e.y) * d1 + vec3(e.y, e.y, e.x) * d2;
  g = g + vec3(e.y, e.x, e.y) * d3 + vec3(e.x, e.x, e.x) * d4;
  return normalize(g);
}
float rock_soft_shadow(vec3 p) {
  float res = 1.0;
  float t = 0.08;
  for (int k = 0; k < 10; k++) {
    float h = rock_sdf(p + SUN_DIR * t);
    res = min(res, 9.0 * h / t);
    t = t + clamp(h, 0.05, 0.6);
    if (res < 0.02) break;
    if (t > 7.0) break;
  }
  return clamp(res, 0.0, 1.0);
}
float rock_xz_dist(vec2 p) {
  float d = 1e5;
  for (int i = 0; i < 5; i++) {
    vec3 c = rock_center(i);
    vec3 r = rock_radii(i);
    vec2 q = (p - c.xz) / r.xz;
    float di = (length(q) - 1.0) * min(r.x, r.z);
    d = min(d, di);
  }
  return d;
}
float rock_ground_shadow(vec2 p) {
  float shade = 1.0;
  vec2 sdir = vec2(0.09, 0.996);
  for (int i = 0; i < 5; i++) {
    vec3 c = rock_center(i);
    vec3 r = rock_radii(i);
    float len = min(9.0, (c.y + r.y) * 5.0);
    vec2 a = c.xz;
    vec2 b = c.xz + sdir * len;
    vec2 pa = p - a;
    vec2 ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    float dist = length(pa - ba * h);
    float rad = r.x * (0.85 - 0.45 * h);
    float s = smoothstep(rad, rad * 0.35, dist) * (1.0 - h * 0.55);
    shade = min(shade, 1.0 - 0.22 * s);
  }
  return shade;
}
vec3 shade_rock(vec3 p, vec3 dir, float t) {
  float eps = clamp(t * 0.0012, 0.012, 0.05);
  vec3 n = rock_normal(p, eps);
  vec3 bump_lo = vec3(fbm(p * 0.90 + vec3(3.0), 2), fbm(p * 0.90 + vec3(12.0), 2),
                      fbm(p * 0.90 + vec3(21.0), 2)) - 0.5;
  vec3 bump_mid = vec3(fbm(p * 3.5, 2), fbm(p * 3.5 + vec3(9.0), 2),
                       fbm(p * 3.5 + vec3(18.0), 2)) - 0.5;
  vec3 bump_hi = vec3(fbm(p * 11.0 + vec3(6.0), 2), fbm(p * 11.0 + vec3(15.0), 2),
                      fbm(p * 11.0 + vec3(24.0), 2)) - 0.5;
  vec3 bump = bump_lo * 1.10 + bump_mid * 0.65 + bump_hi * 0.40;
  n = normalize(n + bump);
  vec3 v = -dir;
  float strata = 0.93 + 0.14 * sin(p.y * 3.1 + fbm(p * 0.7, 2) * 5.0);
  float tone = fbm(p * 0.85 + vec3(3.0), 3);
  vec3 albedo = mix(vec3(0.14, 0.125, 0.11), vec3(0.36, 0.30, 0.24), tone);
  albedo = albedo * strata;
  float crack_lo = 1.0 - smoothstep(0.0, 0.016, abs(fbm(p * 1.15 + vec3(9.0), 3) - 0.5));
  float crack_hi = 1.0 - smoothstep(0.0, 0.011, abs(fbm(p * 3.4 + vec3(19.0), 3) - 0.5));
  float crack = clamp(crack_lo + 0.55 * crack_hi, 0.0, 1.0);
  albedo = albedo * (1.0 - 0.32 * crack);
  float speck = hash21(floor(p.xz * 26.0) + floor(p.y * 26.0), 41.0);
  albedo = albedo * (0.9 + 0.25 * speck);
  float base_wob = (fbm(vec3(p.x * 1.35, 3.0, p.z * 1.35), 2) - 0.5) * 0.55;
  float wet = smoothstep(0.55, 0.05, p.y + base_wob * 0.7);
  float algae = smoothstep(-0.15, 0.12, p.y) * smoothstep(0.45, 0.18, p.y);
  albedo = mix(albedo, vec3(0.05, 0.10, 0.05), algae * 0.55);
  albedo = albedo * (1.0 - 0.45 * wet);
  float shadow = cloud_shadow(p) * rock_soft_shadow(p + n * 0.04);
  float wrap = clamp((dot(n, SUN_DIR) + 0.35) / 1.35, 0.0, 1.0);
  vec3 col = albedo * (SUN_COL * 2.1 * wrap * shadow +
                       vec3(0.20, 0.27, 0.42) * (0.55 + 0.45 * max(n.y, 0.0)));
  float rough = mix(0.88, 0.16, wet);
  col = col + SUN_COL * 1.6 * ggx(n, v, SUN_DIR, rough) *
        max(dot(n, SUN_DIR), 0.0) * shadow;
  float fres = pow(1.0 - max(dot(n, v), 0.0), 3.0);
  col = col + vec3(1.0, 0.55, 0.30) * fres * 0.35 * shadow;
  float ao = (0.55 + 0.45 * clamp(p.y * 0.8 + 0.5, 0.0, 1.0)) * (1.0 - 0.30 * crack) *
             mix(0.74, 1.0, smoothstep(-0.10, 0.60, p.y + base_wob));
  return col * ao;
}
vec3 sand_shade(vec3 p, float d, float t, vec3 v, float shadow) {
  float wet = 1.0 - smoothstep(2.0, 10.0, d);
  float fp = t * __FPX__;
  float scale = 0.027 * (0.72 + 0.75 * fbm(vec3(p.x * 0.07, 4.0, p.z * 0.07), 2));
  vec2 gp = p.xz / scale;
  vec2 cell = floor(gp);
  float f1 = 1e5;
  float f2 = 1e5;
  vec2 feat = vec2(0.0);
  vec2 idcell = vec2(0.0);
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      vec2 cc = cell + vec2(float(i), float(j));
      vec2 jit = vec2(hash21(cc, 7.0), hash21(cc, 13.0));
      vec2 pt = cc + 0.15 + 0.7 * jit;
      float dist = length(gp - pt);
      if (dist < f1) { f2 = f1; f1 = dist; feat = pt; idcell = cc; }
      else if (dist < f2) { f2 = dist; }
    }
  }
  float fade = clamp(0.027 / (fp * 2.4), 0.15, 1.0);
  float grain_fade = fade * exp(-max(t - 5.5, 0.0) * 0.070);
  float grain_norm = grain_fade * exp(-max(t - 5.0, 0.0) * 0.05);
  float r1 = hash21(idcell, 21.0);
  float r2 = hash21(idcell, 27.0);
  vec3 albedo = vec3(0.62, 0.50, 0.36);
  if (r1 < 0.55) albedo = mix(vec3(0.57, 0.45, 0.31), vec3(0.69, 0.57, 0.41), r2);
  else if (r1 < 0.75) albedo = mix(vec3(0.74, 0.62, 0.54), vec3(0.80, 0.71, 0.62), r2);
  else if (r1 < 0.94) albedo = mix(vec3(0.55, 0.38, 0.22), vec3(0.68, 0.48, 0.28), r2);
  else albedo = mix(vec3(0.16, 0.14, 0.13), vec3(0.28, 0.24, 0.20), r2);
  albedo = mix(vec3(0.62, 0.50, 0.36), albedo, mix(0.38, 1.0, grain_fade));
  float fine = hash21(floor(p.xz / 0.009), 33.0);
  albedo = albedo * (0.915 + 0.17 * fine * grain_fade + 0.0425 * (1.0 - grain_fade));
  float edge = smoothstep(0.04, 0.34, f2 - f1);
  float dome = exp(-f1 * f1 * 2.2);
  albedo = albedo * mix(1.0, (0.70 + 0.30 * edge) * (0.90 + 0.18 * dome), grain_fade);
  vec2 off = gp - feat;
  vec2 tilt = vec2(hash21(idcell, 37.0) - 0.5, hash21(idcell, 39.0) - 0.5) * 0.38;
  vec3 gn = normalize(vec3(off.x * 0.72 + tilt.x, 1.05, off.y * 0.72 + tilt.y));
  float wind_warp = fbm(vec3(p.x * 0.14, 29.0, p.z * 0.14), 2);
  float wind_bend = fbm(vec3(p.x * 0.22, 41.0, p.z * 0.22), 2) - 0.5;
  float wind_fjit = 1.0 + (fbm(vec3(p.x * 0.16, 43.0, p.z * 0.16), 2) - 0.5) * 0.70;
  float wind_near_gate = exp(-max(t - 11.0, 0.0) * 0.14);
  float wind_dist_scale = clamp(pow(11.0 / max(t, 2.0), 0.55), 1.0, 2.40);
  float wind_coarse_scale = mix(1.0, wind_dist_scale, 0.85 * wind_near_gate);
  vec2 sand_q = p.xz + vec2(fbm(vec3(p.x * 0.13, 63.0, p.z * 0.13), 2) - 0.5,
                            fbm(vec3(p.x * 0.13, 67.0, p.z * 0.13), 2) - 0.5) * 3.0;
  float wind = fbm(vec3(sand_q.x * 0.22 + sand_q.y * 0.10 + wind_bend * 0.80 * 0.42, 31.0, (sand_q.y * 2.40 - sand_q.x * 0.55) * wind_fjit * wind_coarse_scale + wind_warp * 1.6 + wind_bend * 0.80), 2);
  float wind_fine = fbm(vec3(sand_q.x * 0.85 + sand_q.y * 0.35 + wind_bend * 0.80 * 0.54, 37.0, (sand_q.y * 6.50 - sand_q.x * 1.45) * wind_fjit * wind_coarse_scale + wind_warp * 3.0 + wind_bend * 0.80 * 1.62), 2);
  float wind_near = fbm(vec3(sand_q.x * 1.10 + sand_q.y * 0.45 + wind_bend * 0.80 * 0.72, 47.0, (sand_q.y * 9.50 - sand_q.x * 1.90) * wind_fjit * wind_dist_scale + wind_warp * 4.2 + wind_bend * 0.80 * 2.40), 2);
  float sand_ripple_env_n = fbm(vec3(p.x * 0.35, 71.0, p.z * 0.05), 2);
  float sand_ripple_env = mix(0.55, 1.82, sand_ripple_env_n);
  float wind_streak = (wind - 0.5) * mix(0.72, 0.10, wind_near_gate) + (wind_fine - 0.5) * 0.28 + (wind_near - 0.5) * 0.58 * wind_near_gate;
  float wind_fade = (1.0 - wet * 0.35) * clamp(1.15 - fp * 22.0, 0.35, 1.0);
  albedo = albedo * (1.0 + wind_streak * mix(0.35, 1.0, sand_ripple_env_n) * 0.30 * wind_fade);
  float ripple_ph = dot(sand_q, vec2(0.30, 2.4)) * wind_coarse_scale + fbm(vec3(p.x * 0.5, 2.0, p.z * 0.5), 2) * 4.0 + wind_bend * 0.80 * 1.80;
  float ripple_near_ph = dot(sand_q, vec2(0.90, 7.20)) * wind_dist_scale + fbm(vec3(p.x * 0.9, 3.0, p.z * 0.9), 2) * 5.0 + wind_bend * 0.80 * 2.60;
  vec3 rn = vec3(cos(ripple_ph) * 0.05, 0.0, cos(ripple_ph) * 0.16) * (1.0 - wet) * mix(0.40, 1.0, grain_fade) * mix(1.0, 0.14, wind_near_gate) * sand_ripple_env;
  rn = rn + vec3(cos(ripple_near_ph) * 0.018, 0.0, cos(ripple_near_ph) * 0.058) * (1.0 - wet) * mix(0.40, 1.0, grain_fade) * wind_near_gate * 0.72 * sand_ripple_env;
  rn = rn + vec3(wind_streak * 0.10, 0.0, wind_streak * 0.50) * wind_fade;
  vec3 n = normalize(mix(vec3(0.0, 1.0, 0.0), gn, grain_norm * (1.0 - wet * 0.72)) + rn);
  albedo = albedo * (1.0 - 0.48 * wet);
  float wrap = clamp((dot(n, SUN_DIR) + 0.30) / 1.30, 0.0, 1.0);
  vec3 col = albedo * (SUN_COL * 1.9 * wrap * shadow +
                       vec3(0.20, 0.27, 0.42) * 0.50);
  vec3 h = normalize(v + SUN_DIR);
  float glint_id = step(0.90, hash21(idcell, 43.0));
  float glint = pow(max(dot(gn, h), 0.0), 70.0) * glint_id * grain_fade;
  glint = glint * exp(-max(t - 11.0, 0.0) * 0.045);
  col = col + SUN_COL * glint * 2.6 * shadow;
  float micro = step(0.986, fine) * pow(max(dot(n, h), 0.0), 40.0) * grain_fade;
  col = col + SUN_COL * micro * 1.4 * shadow * exp(-max(t - 11.0, 0.0) * 0.08);
  vec3 sn = normalize(mix(n, vec3(0.0, 1.0, 0.0), wet * 0.8));
  float ndl = max(dot(sn, SUN_DIR), 0.0);
  col = col + SUN_COL * 2.6 * ggx(sn, v, SUN_DIR, 0.09) * ndl * shadow * wet;
  float fres = 0.02 + 0.98 * pow(1.0 - max(dot(sn, v), 0.0), 5.0);
  col = col + vec3(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;
  float lace = fbm(vec3(p.x * 1.6, 5.0, p.z * 1.6), 3);
  float bubble = fbm(vec3(p.x * 6.0, 5.0, p.z * 6.0), 2);
  float foam_fine = fbm(vec3(p.x * 13.0, 7.0, p.z * 13.0), 2);
  float foam_chip = fbm(vec3(p.x * 24.0, 11.0, p.z * 24.0), 2);
  float foam_tex = clamp(lace + bubble * 0.60 + foam_fine * 0.60 + foam_chip * 0.65 - 0.88, 0.0, 1.0);
  float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(vec3(p.x * 3.20, 15.0, p.z * 3.20), 2);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  vec3 foam_col = mix(vec3(0.52, 0.40, 0.30), vec3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
  float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(vec3(p.x * 0.62, 9.0, p.z * 0.62), 2)));
  float wash = (1.0 - smoothstep(0.0, 1.7, d)) *
               smoothstep(0.44, 0.96, lace + 0.30 * bubble + foam_fine * 0.30 + 0.18 * sin(d * 3.2) + (foam_chip - 0.5) * 0.80) * foam_break;
  wash = wash * 0.68;
  wash = wash * mix(0.58, 1.0, foam_thick_gate);
  col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow), wash);
  return col;
}
vec3 shade_ground_v2(vec3 ro, vec3 dir) {
  float t = -ro.y / dir.y;
  vec3 p = ro + dir * t;
  float shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  float d = p.z - shore;
  float shadow = cloud_shadow(p) * rock_ground_shadow(p.xz);
  vec3 v = -dir;
  vec3 col = vec3(0.0);
  if (d < 0.0) {
    vec3 n = water_normal(p.xz, t);
    vec3 n_base = n;
    float face_patch = fbm(vec3(p.x * 0.18, 17.0, p.z * 0.38), 2);
    float rough_patch = fbm(vec3(p.x * 0.55, 19.0, p.z * 0.55), 2);
    float sea_near_w = 1.0 - smoothstep(35.0, 90.0, t);
    float near_patch = fbm(vec3(p.x * 0.38, 59.0, p.z * 0.60), 2);
    float near_patch_x = fbm(vec3((p.x + 0.35) * 0.38, 59.0, p.z * 0.60), 2);
    float near_patch_z = fbm(vec3(p.x * 0.38, 59.0, (p.z + 0.35) * 0.60), 2);
    float detail_patch = fbm(vec3(p.x * 0.07, 27.0, p.z * 0.26), 2);
    float detail_freq = 2.30 * mix(1.0 - 0.62, 1.0 + 0.62, detail_patch);
    float ridge_warp_x = fbm(vec3(p.x * 0.13, 83.0, p.z * 0.13), 2);
    float ridge_warp_z = fbm(vec3(p.x * 0.13, 89.0, p.z * 0.13), 2);
    vec2 ridge_p = p.xz + vec2(ridge_warp_x - 0.5, ridge_warp_z - 0.5) * 2.0 * sea_near_w;
    detail_freq = detail_freq * mix(1.0, 1.18, sea_near_w);
    float slope_n0 = fbm(vec3(ridge_p.x * detail_freq * 1.55, 13.0, ridge_p.y * detail_freq * 0.58), 2);
    float slope_nx = fbm(vec3((ridge_p.x + 0.14) * detail_freq * 1.55, 13.0, ridge_p.y * detail_freq * 0.58), 2);
    float slope_nz = fbm(vec3(ridge_p.x * detail_freq * 1.55, 13.0, (ridge_p.y + 0.14) * detail_freq * 0.58), 2);
    float slope_amp = 2.3 * exp(-t * 0.016);
    slope_amp = slope_amp * mix(1.0 - 0.34, 1.0 + 0.34, detail_patch);
    slope_amp = slope_amp * (1.0 + 0.42 * sea_near_w);
    slope_amp = slope_amp * mix(1.0, 0.82, sea_near_w);
    n = normalize(n + vec3((slope_n0 - slope_nx) * slope_amp * 1.65, 0.0, (slope_n0 - slope_nz) * slope_amp));
    float slope_l0 = fbm(vec3(p.x * 0.45, 23.0, p.z * 0.45), 2);
    float slope_lx = fbm(vec3((p.x + 0.55) * 0.45, 23.0, p.z * 0.45), 2);
    float slope_lz = fbm(vec3(p.x * 0.45, 23.0, (p.z + 0.55) * 0.45), 2);
    float slope_lamp = 1.25 * exp(-t * 0.010);
    n = normalize(n + vec3((slope_l0 - slope_lx) * slope_lamp * 1.65, 0.0, (slope_l0 - slope_lz) * slope_lamp));
    n = normalize(mix(n, n_base, 0.42 * (1.0 - 0.45 * sea_near_w) * smoothstep(0.25, 0.75, face_patch)));
    n = normalize(n + vec3((near_patch - near_patch_x) * 0.40, 0.0, (near_patch - near_patch_z) * 0.40) * sea_near_w);
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    vec3 refl = reflect(dir, n);
    refl.y = abs(refl.y);
    vec3 sky_refl = sky_color(refl);
    float cloud_tint = fbm(vec3(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2);
    sky_refl = mix(sky_refl, vec3(0.80, 0.48, 0.36),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.36) * fres);
    float refl_excess = sky_refl.x - sky_refl.z - 0.37;
    float refl_warm = max(refl_excess, 0.0) * smoothstep(-0.10, 0.15, refl_excess);
    sky_refl = sky_refl - vec3(refl_warm, refl_warm * 0.35, 0.0);
    float refl_lum = dot(sky_refl, vec3(0.299, 0.587, 0.114));
    float refl_desat = mix(0.14, 0.39, clamp(t / 900.0, 0.0, 1.0));
    refl_desat = refl_desat * mix(1.0 - 0.22, 1.0 + 0.22, rough_patch);
    refl_desat = refl_desat + 0.16 * sea_near_w;
    refl_desat = refl_desat + 0.18 * sea_near_w * near_patch;
    sky_refl = mix(sky_refl, vec3(refl_lum) * vec3(0.99, 1.00, 1.01), refl_desat);
    float refl_mauve = max(min(sky_refl.x, sky_refl.z) - sky_refl.y, 0.0);
    sky_refl.y = sky_refl.y + refl_mauve * 0.40;
    vec3 deep = vec3(0.016, 0.038, 0.045);
    float wave_h = wave_height(p.xz);
    float crest = clamp(wave_h * 1.6 + 0.25, 0.0, 1.0);
    float trough = 1.0 - smoothstep(-0.16, 0.26, wave_h);
    deep = mix(deep, vec3(0.040, 0.045, 0.045), trough * 0.80);
    float sss_gate = 0.10 + 0.90 * smoothstep(0.06, 0.32, wave_h);
    sss_gate = sss_gate * mix(0.32, 1.0, smoothstep(0.35, 0.70, face_patch));
    vec3 sss = vec3(0.024, 0.068, 0.056) * sss_gate * 0.60 *
               pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    sss = sss * mix(1.0, 0.42, sea_near_w);
    float face_lift = 0.82 * trough * smoothstep(0.22, 0.78, face_patch);
    float face_fcurve = pow(clamp(fres, 0.0, 1.0), 0.60);
    float face_grad = smoothstep(0.02, 0.42, refl.y);
    face_grad = clamp(face_grad * (1.0 - 0.38) + (1.0 - face_fcurve) * 0.38, 0.0, 1.0);
    face_grad = clamp(face_grad + (0.5 - rough_patch) * 0.24, 0.0, 1.0);
    float face_disp = 0.18 * (0.5 + 0.5 * face_patch);
    vec3 face_sky = mix(vec3(0.54, 0.37, 0.36), vec3(0.44, 0.37, 0.355), smoothstep(0.0, 0.45, face_grad));
    face_sky = mix(face_sky, vec3(0.335, 0.345, 0.355), smoothstep(0.45, 1.0, face_grad));
    face_sky = face_sky + vec3(0.145, 0.0, 0.035) * face_disp;
    float face_lum = dot(face_sky, vec3(0.299, 0.587, 0.114));
    face_sky = mix(vec3(face_lum), face_sky, 1.10 * (1.0 - 0.52 * sea_near_w));
    vec3 face_col = face_sky * (max(refl_lum, 0.285) / max(face_lum, 0.001)) * 1.26;
    face_lift = face_lift * mix(0.78, 1.0, face_fcurve) * (1.0 + (slope_n0 - 0.5) * 0.48);
    face_lift = face_lift * mix(1.0, mix(0.95, 1.02, near_patch), sea_near_w);
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0));
    col = mix(col, face_col, clamp(face_lift, 0.0, 1.0)) + sss;
    float rough = mix(0.075, 0.30, clamp(t / 900.0, 0.0, 1.0)) * mix(1.0 - 0.55, 1.0 + 0.55, rough_patch) * (1.0 + 1.35 * sea_near_w);
    rough = rough * mix(1.0, mix(1.0 - 0.22, 1.0 + 0.55, near_patch), sea_near_w);
    rough = max(rough, 4.27);
    float sea_spec_norm = pow(rough / 0.21, 1.6) * pow(0.21 / max(rough, 0.21), 2.0) * 0.72;
    float sea_spec_wide_norm = pow(0.16 / max(rough, 0.16), 1.0);
    col = col + SUN_COL * 0.000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375 * sea_spec_norm * ggx(n, v, SUN_DIR, rough) *
          max(dot(n, SUN_DIR), 0.0) * shadow;
    col = col + SUN_COL * 0.0000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375 * sea_spec_wide_norm * ggx(n, v, SUN_DIR, rough * 4.4) *
          max(dot(n, SUN_DIR), 0.0) * shadow;
    float lace = fbm(vec3(p.x * 1.7, 5.0, p.z * 1.7), 3);
    float bubble = fbm(vec3(p.x * 6.0, 5.0, p.z * 6.0), 2);
    float foam_fine = fbm(vec3(p.x * 13.0, 7.0, p.z * 13.0), 2);
  float foam_chip = fbm(vec3(p.x * 24.0, 11.0, p.z * 24.0), 2);
    float foam_tex = clamp(lace + bubble * 0.60 + foam_fine * 0.60 + foam_chip * 0.65 - 0.88, 0.0, 1.0);
    float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(vec3(p.x * 3.20, 15.0, p.z * 3.20), 2);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  vec3 foam_col = mix(vec3(0.52, 0.40, 0.30), vec3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
    float band = sin(d * 2.4 + lace * 5.0);
    float shore_foam = smoothstep(-4.5, -0.4, d) *
                       smoothstep(0.66, 1.24, band * 0.5 + lace * 0.55 + bubble * 0.38 + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
    float crest_foam = smoothstep(0.72, 0.95, crest) *
                       smoothstep(0.60, 1.10, lace + bubble * 0.25 + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
    float rd = rock_xz_dist(p.xz);
    float ring = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(vec3(p.x * 0.62, 9.0, p.z * 0.62), 2)));
    float ring_foam = ring * smoothstep(0.42, 0.93, lace + bubble * 0.35 + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80) * foam_break;
    vec3 shallow = vec3(0.065, 0.085, 0.068) + SUN_COL * 0.06 * shadow;
    shallow = mix(shallow, vec3(0.155, 0.135, 0.105), sea_near_w * 0.85);
    float shallow_mix = pow(smoothstep(-17.0, -1.0, d), 2.0) * (0.18 + 0.22 * lace);
    col = mix(col, shallow, shallow_mix);
    float foam = clamp(shore_foam * mix(0.45, 1.0, foam_break) + crest_foam * 0.7 + ring_foam, 0.0, 1.0);
    foam = foam * 0.68;
    foam = foam * mix(0.58, 1.0, foam_thick_gate);
    col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow), foam);
  } else {
    col = sand_shade(p, d, t, v, shadow);
    float rd = rock_xz_dist(p.xz);
    float ring = smoothstep(1.2, 0.1, rd) * smoothstep(-0.3, 0.2, rd);
    float lace = fbm(vec3(p.x * 1.4, 5.0, p.z * 1.4), 3);
    float foam_fine = fbm(vec3(p.x * 13.0, 7.0, p.z * 13.0), 2);
  float foam_chip = fbm(vec3(p.x * 24.0, 11.0, p.z * 24.0), 2);
    float foam_tex = clamp(lace + foam_fine * 0.60 + foam_chip * 0.65 - 0.58, 0.0, 1.0);
    float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(vec3(p.x * 3.20, 15.0, p.z * 3.20), 2);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  vec3 foam_col = mix(vec3(0.52, 0.40, 0.30), vec3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
    float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(vec3(p.x * 0.62, 9.0, p.z * 0.62), 2)));
    col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow),
              ring * smoothstep(0.62, 1.05, lace + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80) * 0.35 * foam_break * mix(0.58, 1.0, foam_thick_gate));
  }
  float rd2 = rock_xz_dist(p.xz);
  float contact_core = mix(0.45, 1.0, smoothstep(-0.25, 0.50, rd2));
  float contact_skirt = mix(0.80, 1.0, smoothstep(0.10, 1.70, rd2));
  float contact_ao = contact_core * contact_skirt;
  col = col * contact_ao;
  float fog = 1.0 - exp(-t * 0.0014);
  vec3 fog_col = mix(vec3(0.96, 0.52, 0.30), vec3(0.42, 0.38, 0.44),
                     clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}
vec3 shade_scene(vec3 ro, vec3 dir) {
  float t_ground = -ro.y / dir.y;
  float t = 0.5;
  float t_max = min(t_ground + 0.25, 90.0);
  float hit_t = -1.0;
  for (int k = 0; k < 72; k++) {
    vec3 p = ro + dir * t;
    float dist = rock_sdf(p);
    if (dist < 0.012 && p.y > -0.55) { hit_t = t; break; }
    t = t + max(dist * 0.42, 0.025);
    if (t > t_max) break;
  }
  if (hit_t > 0.0) {
    vec3 p = ro + dir * hit_t;
    vec3 col = shade_rock(p, dir, hit_t);
    float fog = 1.0 - exp(-hit_t * 0.0014);
    vec3 fog_col = mix(vec3(0.96, 0.52, 0.30), vec3(0.42, 0.38, 0.44),
                       clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
    return mix(col, fog_col, clamp(fog, 0.0, 1.0));
  }
  return shade_ground_v2(ro, dir);
}
""".replace("__FPX__", f"{FPX:.8f}")

# ---- mechanical translation ------------------------------------------
def brace_wgsl(s):
    """WGSL requires braces on every if/else/for/while body (GLSL does
    not). Wrap single-statement braceless bodies: `if (c) stmt;` ->
    `if (c) { stmt; }`, likewise else-if / else / for / while."""
    out = []
    for line in s.split("\n"):
        stripped = line.strip()
        indent = line[:len(line) - len(line.lstrip())]
        m = re.match(r"(else\s+if|if|for|while)\s*\(", stripped)
        if m and stripped.endswith(";"):
            # find matching close paren of the header
            i = stripped.index("(", m.start())
            depth = 0
            for j in range(i, len(stripped)):
                if stripped[j] == "(":
                    depth += 1
                elif stripped[j] == ")":
                    depth -= 1
                    if depth == 0:
                        break
            head, rest = stripped[:j + 1], stripped[j + 1:].strip()
            if rest and not rest.startswith("{"):
                line = f"{indent}{head} {{ {rest} }}"
        elif re.match(r"else\s+\S", stripped) and stripped.endswith(";") \
                and not stripped.startswith("else {"):
            rest = stripped[4:].strip()
            line = f"{indent}else {{ {rest} }}"
        out.append(line)
    return "\n".join(out)


def assert_wgsl_braced(s, label):
    bad = [l.strip() for l in s.split("\n")
           if re.search(r"\b(if|else|for|while)\b", l.split("//")[0])
           and "{" not in l.split("//")[0]]
    assert not bad, f"braceless control flow in {label}: {bad[:5]}"

def to_wgsl(src):
    s = src
    # function signatures
    def sig(m):
        ret, name, args = m.group(1), m.group(2), m.group(3).strip()
        tmap = {"float": "f32", "int": "i32", "vec2": "vec2<f32>",
                "vec3": "vec3<f32>", "vec4": "vec4<f32>"}
        params = []
        if args:
            for a in args.split(","):
                ty, nm = a.strip().split()
                params.append(f"{nm}: {tmap[ty]}")
        return f"fn {name}({', '.join(params)}) -> {tmap[ret]} {{"
    s = re.sub(r"^(float|int|vec2|vec3|vec4) (\w+)\(([^)]*)\) \{",
               sig, s, flags=re.M)
    # declarations `type name =` / `type name;`
    s = re.sub(r"\b(float|int|vec2|vec3|vec4) (\w+) =",
               lambda m: "var %s: %s =" % (m.group(2),
               {"float": "f32", "int": "i32", "vec2": "vec2<f32>",
                "vec3": "vec3<f32>", "vec4": "vec4<f32>"}[m.group(1)]), s)
    s = re.sub(r"\bfor \(int (\w+) =", r"for (var \1: i32 =", s)
    # constructors / casts
    s = re.sub(r"\bvec2\(", "vec2<f32>(", s)
    s = re.sub(r"\bvec3\(", "vec3<f32>(", s)
    s = re.sub(r"\bvec4\(", "vec4<f32>(", s)
    s = re.sub(r"\bivec3\(", "vec3<i32>(", s)
    s = re.sub(r"\bint\(", "i32(", s)
    s = re.sub(r"\bfloat\(", "f32(", s)
    return brace_wgsl(s)


def to_msl(src):
    s = src
    s = re.sub(r"^(float|int|vec2|vec3|vec4) (\w+)\(",
               lambda m: "static %s %s(" % (
                   {"vec2": "float2", "vec3": "float3",
                    "vec4": "float4"}.get(m.group(1), m.group(1)),
                   m.group(2)), s, flags=re.M)
    s = re.sub(r"\bvec2\b", "float2", s)
    s = re.sub(r"\bvec3\b", "float3", s)
    s = re.sub(r"\bvec4\b", "float4", s)
    s = re.sub(r"\bivec3\b", "int3", s)
    return s


# ---- exact-string patches to v1 bodies (composition / color) ---------
# (old, new) numeric-string patches valid in all dialects.
PATCHES = [
    # sky: natural sunset gradient, no lavender
    ("vec3(1.10, 0.38, 0.14), vec3(0.04, 0.10, 0.34)",
     "vec3(1.15, 0.42, 0.16), vec3(0.05, 0.13, 0.36)"),
    ("float3(1.10, 0.38, 0.14), float3(0.04, 0.10, 0.34)",
     "float3(1.15, 0.42, 0.16), float3(0.05, 0.13, 0.36)"),
    ("vec3<f32>(1.10, 0.38, 0.14), vec3<f32>(0.04, 0.10, 0.34)",
     "vec3<f32>(1.15, 0.42, 0.16), vec3<f32>(0.05, 0.13, 0.36)"),
    ("vec3(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30",
     "vec3(0.55, 0.30, 0.30), pow(1.0 - h, 6.0) * 0.22"),
    ("float3(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30",
     "float3(0.55, 0.30, 0.30), pow(1.0 - h, 6.0) * 0.22"),
    ("vec3<f32>(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30",
     "vec3<f32>(0.55, 0.30, 0.30), pow(1.0 - h, 6.0) * 0.22"),
    # cloud ambient: warm base -> cool top
    ("vec3(0.16, 0.14, 0.26), vec3(0.50, 0.36, 0.44)",
     "vec3(0.30, 0.19, 0.20), vec3(0.34, 0.38, 0.50)"),
    ("float3(0.16, 0.14, 0.26),\n                           float3(0.50, 0.36, 0.44)",
     "float3(0.30, 0.19, 0.20),\n                           float3(0.34, 0.38, 0.50)"),
    ("vec3<f32>(0.16, 0.14, 0.26),\n                        vec3<f32>(0.50, 0.36, 0.44)",
     "vec3<f32>(0.30, 0.19, 0.20),\n                        vec3<f32>(0.34, 0.38, 0.50)"),
    # saturation 1.22 -> 1.08
    ("col, 1.22)", "col, 1.08)"),
    # v8 (preset v6): ACES shoulder 2.43->2.58, exposure stays 1.02.
    # Cream rim sits at ACES input x~0.5 (not deep shoulder), so this
    # only trims the peak a few lum; simulated on v7 pixels it beats
    # an exposure cut (cream p99 -4.0, whole mean -2.0, sand -1.2 vs
    # exposure 0.97: cream mean similar, sand -3.1). Identity patch
    # below pins the preset aces_exposure literal in all dialects.
    ("(x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14)", "(x * (2.51 * x + 0.03)) / (x * (2.58 * x + 0.59) + 0.14)"),
    ("aces(col * 1.02)", "aces(col * 1.02)"),
    ("h += 0.03 * sin(dot(p, vec2(-1.4, 2.6)) + 2.3);",
     "h += 0.03 * sin(dot(p, vec2(-1.4, 2.6)) + 2.3); h += 0.045 * sin(dot(p, vec2(0.83, -0.47)) + 0.9); h += 0.02 * sin(dot(p, vec2(-2.9, 1.1)) + 5.2);"),
    ("h += 0.03 * sin(dot(p, vec2<f32>(-1.4, 2.6)) + 2.3);",
     "h += 0.03 * sin(dot(p, vec2<f32>(-1.4, 2.6)) + 2.3); h += 0.045 * sin(dot(p, vec2<f32>(0.83, -0.47)) + 0.9); h += 0.02 * sin(dot(p, vec2<f32>(-2.9, 1.1)) + 5.2);"),
    ("(n0 - nx) * 2.4", "(n0 - nx) * 3.3"),
    ("(n0 - nz) * 2.4", "(n0 - nz) * 3.3"),
    ("h += 0.03 * sin(dot(p, float2(-1.4, 2.6)) + 2.3);",
     "h += 0.03 * sin(dot(p, float2(-1.4, 2.6)) + 2.3); h += 0.045 * sin(dot(p, float2(0.83, -0.47)) + 0.9); h += 0.02 * sin(dot(p, float2(-2.9, 1.1)) + 5.2);"),
    ("float acc = 0.0; float dt = 26.0;", "float acc = 0.0; float dt = 17.0;"),
    ("var acc = 0.0; var dt = 26.0;", "var acc = 0.0; var dt = 17.0;"),
    ("return exp(-acc * 0.012);", "return exp(-acc * 0.017);"),
    # U_TIME wave phase (twelfth cut; see cloud comment)
    ("h += 0.22 * sin(dot(p, vec2(0.06, 0.34)));", "h += 0.22 * sin(dot(p, vec2(0.06, 0.34)) - U_TIME * 0.9);"),
    ("h += 0.13 * sin(dot(p, vec2(-0.21, 0.68)) + 1.7);", "h += 0.13 * sin(dot(p, vec2(-0.21, 0.68)) + 1.7 - U_TIME * 1.3);"),
    ("h += 0.06 * sin(dot(p, vec2(0.55, 1.35)) + 4.1);", "h += 0.06 * sin(dot(p, vec2(0.55, 1.35)) + 4.1 - U_TIME * 1.9);"),
    ("h += 0.22 * sin(dot(p, vec2<f32>(0.06, 0.34)));", "h += 0.22 * sin(dot(p, vec2<f32>(0.06, 0.34)) - U_TIME * 0.9);"),
    ("h += 0.13 * sin(dot(p, vec2<f32>(-0.21, 0.68)) + 1.7);", "h += 0.13 * sin(dot(p, vec2<f32>(-0.21, 0.68)) + 1.7 - U_TIME * 1.3);"),
    ("h += 0.06 * sin(dot(p, vec2<f32>(0.55, 1.35)) + 4.1);", "h += 0.06 * sin(dot(p, vec2<f32>(0.55, 1.35)) + 4.1 - U_TIME * 1.9);"),
    ("h += 0.22 * sin(dot(p, float2(0.06, 0.34)));", "h += 0.22 * sin(dot(p, float2(0.06, 0.34)) - U_TIME * 0.9);"),
    ("h += 0.13 * sin(dot(p, float2(-0.21, 0.68)) + 1.7);", "h += 0.13 * sin(dot(p, float2(-0.21, 0.68)) + 1.7 - U_TIME * 1.3);"),
    ("h += 0.06 * sin(dot(p, float2(0.55, 1.35)) + 4.1);", "h += 0.06 * sin(dot(p, float2(0.55, 1.35)) + 4.1 - U_TIME * 1.9);"),
    # camera motion from U_TIME (thirteenth cut, M9 camera-move
    # capture): yaw pan +-0.06rad + lateral sway + dolly-in
    # 2.2m, all zero at U_TIME=0 so the still is unchanged.
    # WGSL/MSL text pins U_TIME=0.0 (NOT_VERIFIED there).
    ("  vec3 ro = vec3(0.0, CAM_H, 0.0);\n  vec3 dir = normalize(vec3(ndc.x * @ASPECT@ * @FOV_TAN@,\n                            ndc.y * @FOV_TAN@ - @PITCH@, -1.0));",
     "  float cam_yaw = 0.06 * sin(U_TIME * 0.45);\n  vec3 ro = vec3(0.8 * sin(U_TIME * 0.30), CAM_H + 0.15 * sin(U_TIME * 0.60), -2.2 * (0.5 - 0.5 * cos(U_TIME * 0.35)));\n  vec3 dir0 = normalize(vec3(ndc.x * @ASPECT@ * @FOV_TAN@,\n                            ndc.y * @FOV_TAN@ - @PITCH@, -1.0));\n  float cyaw = cos(cam_yaw); float syaw = sin(cam_yaw);\n  vec3 dir = vec3(cyaw * dir0.x + syaw * dir0.z, dir0.y, -syaw * dir0.x + cyaw * dir0.z);"),
    ("  let ro = vec3<f32>(0.0, CAM_H, 0.0);\n  let dir = normalize(vec3<f32>(ndc.x * @ASPECT@ * @FOV_TAN@,\n                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));",
     "  let cam_yaw = 0.06 * sin(U_TIME * 0.45);\n  let ro = vec3<f32>(0.8 * sin(U_TIME * 0.30), CAM_H + 0.15 * sin(U_TIME * 0.60), -2.2 * (0.5 - 0.5 * cos(U_TIME * 0.35)));\n  let dir0 = normalize(vec3<f32>(ndc.x * @ASPECT@ * @FOV_TAN@,\n                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));\n  let cyaw = cos(cam_yaw); let syaw = sin(cam_yaw);\n  let dir = vec3<f32>(cyaw * dir0.x + syaw * dir0.z, dir0.y, -syaw * dir0.x + cyaw * dir0.z);"),
    ("  float3 ro = float3(0.0, CAM_H, 0.0);\n  float3 dir = normalize(float3(ndc.x * @ASPECT@ * @FOV_TAN@,\n                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));",
     "  float cam_yaw = 0.06 * sin(U_TIME * 0.45);\n  float3 ro = float3(0.8 * sin(U_TIME * 0.30), CAM_H + 0.15 * sin(U_TIME * 0.60), -2.2 * (0.5 - 0.5 * cos(U_TIME * 0.35)));\n  float3 dir0 = normalize(float3(ndc.x * @ASPECT@ * @FOV_TAN@,\n                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));\n  float cyaw = cos(cam_yaw); float syaw = sin(cam_yaw);\n  float3 dir = float3(cyaw * dir0.x + syaw * dir0.z, dir0.y, -syaw * dir0.x + cyaw * dir0.z);"),
]


def patch(text, required_any):
    hits = 0
    for old, new in PATCHES:
        if old in text:
            text = text.replace(old, new)
            hits += 1
    assert hits >= required_any, f"only {hits} patches applied"
    return text


FLARE_GLSL = """
  {
    vec2 sun_ndc = vec2(-0.1056, 0.2346);
    vec2 fp = ndc - sun_ndc;
    float flare = exp(-dot(fp, fp) * 90.0) * 0.10;
    vec2 ghost = ndc + sun_ndc * 0.9;
    flare = flare + exp(-dot(ghost, ghost) * 160.0) * 0.035;
    vec2 ghost2 = ndc + sun_ndc * 0.35;
    flare = flare + exp(-dot(ghost2, ghost2) * 260.0) * 0.05;
    col = col + vec3(1.0, 0.62, 0.38) * flare;
  }
"""


# ---- real-cumulus cloud/sky replacement (owner 16:05) ----------------
# v245 look pass (2027-01-02 two-hundred-forty-seventh cut
# C group, preset v243): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.730->1.735,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.25->4.27,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000000000106910588403687825845623299528550374727671858287384231037000933850641092026645395662853843532502651214599609375->0.000000000000000000000000000000000000000000000000000534552942018439129228116497642751873638359291436921155185004669253205460133226978314269217662513256072998046875,
# wide 0.000000000000000000000000000000000000000000000000000106910588403687825845623299528550374727671858287384231037000933850641092026645395662853843532502651214599609375->0.0000000000000000000000000000000000000000000000000000534552942018439129228116497642751873638359291436921155185004669253205460133226978314269217662513256072998046875.
# Gates/metrics advance247 m8_v245_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v243 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v245, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v244 look pass (2027-01-02 two-hundred-forty-sixth cut
# C group, preset v242): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.725->1.730,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.23->4.25,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000000000021382117680737565169124659905710074945534371657476846207400186770128218405329079132570768706500530242919921875->0.00000000000000000000000000000000000000000000000000106910588403687825845623299528550374727671858287384231037000933850641092026645395662853843532502651214599609375,
# wide 0.00000000000000000000000000000000000000000000000000021382117680737565169124659905710074945534371657476846207400186770128218405329079132570768706500530242919921875->0.000000000000000000000000000000000000000000000000000106910588403687825845623299528550374727671858287384231037000933850641092026645395662853843532502651214599609375.
# Gates/metrics advance246 m8_v244_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v242 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v244, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v243 look pass (2027-01-02 two-hundred-forty-fifth cut
# C group, preset v241): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.720->1.725,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.21->4.23,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000004276423536147513033824931981142014989106874331495369241480037354025643681065815826514153741300106048583984375->0.0000000000000000000000000000000000000000000000000021382117680737565169124659905710074945534371657476846207400186770128218405329079132570768706500530242919921875,
# wide 0.0000000000000000000000000000000000000000000000000004276423536147513033824931981142014989106874331495369241480037354025643681065815826514153741300106048583984375->0.00000000000000000000000000000000000000000000000000021382117680737565169124659905710074945534371657476846207400186770128218405329079132570768706500530242919921875.
# Gates/metrics advance245 m8_v243_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v241 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v243, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v242 look pass (2027-01-02 two-hundred-forty-fourth cut
# C group, preset v240): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.715->1.720,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.19->4.21,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000000000855284707229502606764986396228402997821374866299073848296007470805128736213163165302830748260021209716796875->0.000000000000000000000000000000000000000000000000004276423536147513033824931981142014989106874331495369241480037354025643681065815826514153741300106048583984375,
# wide 0.000000000000000000000000000000000000000000000000000855284707229502606764986396228402997821374866299073848296007470805128736213163165302830748260021209716796875->0.0000000000000000000000000000000000000000000000000004276423536147513033824931981142014989106874331495369241480037354025643681065815826514153741300106048583984375.
# Gates/metrics advance244 m8_v242_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v240 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v242, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v241 look pass (2027-01-02 two-hundred-forty-third cut
# C group, preset v239): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.710->1.715,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.17->4.19,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000000000171056941445900521352997279245680599564274973259814769659201494161025747242632633060566149652004241943359375->0.00000000000000000000000000000000000000000000000000855284707229502606764986396228402997821374866299073848296007470805128736213163165302830748260021209716796875,
# wide 0.00000000000000000000000000000000000000000000000000171056941445900521352997279245680599564274973259814769659201494161025747242632633060566149652004241943359375->0.000000000000000000000000000000000000000000000000000855284707229502606764986396228402997821374866299073848296007470805128736213163165302830748260021209716796875.
# Gates/metrics advance243 m8_v241_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v239 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v241, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v240 look pass (2027-01-01 two-hundred-forty-second cut
# C group, preset v238): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.705->1.710,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.15->4.17,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875->0.0000000000000000000000000000000000000000000000000171056941445900521352997279245680599564274973259814769659201494161025747242632633060566149652004241943359375,
# wide 0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875->0.00000000000000000000000000000000000000000000000000171056941445900521352997279245680599564274973259814769659201494161025747242632633060566149652004241943359375.
# Gates/metrics advance242 m8_v240_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v238 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v240, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v239 look pass (2027-01-01 two-hundred-forty-first cut
# C group, preset v237): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.700->1.705,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.13->4.15,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000000006842277657836020854119891169827223982570998930392590786368059766441029889705305322422645986080169677734375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.000000000000000000000000000000000000000000000000006842277657836020854119891169827223982570998930392590786368059766441029889705305322422645986080169677734375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance241 m8_v239_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v237 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v239, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v238 look pass (2027-01-01 two-hundred-fortieth cut
# C group, preset v236): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.695->1.700,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.11->4.13,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000000001368455531567204170823978233965444796514199786078518157273611953288205977941061064484529197216033935546875->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.00000000000000000000000000000000000000000000000001368455531567204170823978233965444796514199786078518157273611953288205977941061064484529197216033935546875->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance240 m8_v238_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v236 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v238, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v237 look pass (2027-01-01 two-hundred-thirty-ninth cut
# C group, preset v235): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.690->1.695,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.09->4.11,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance239 m8_v237_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v235 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v237, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v236 look pass (2027-01-01 two-hundred-thirty-eighth cut
# C group, preset v234): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.685->1.690,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.07->4.09,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance238 m8_v236_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v234 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v236, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v235 look pass (2027-01-01 two-hundred-thirty-seventh cut
# C group, preset v233): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.680->1.685,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.05->4.07,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance237 m8_v235_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v233 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v235, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v234 look pass (2027-01-01 two-hundred-thirty-sixth cut
# C group, preset v232): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.675->1.680,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.03->4.05,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000000273691106313440834164795646793088959302839957215703631454722390657641195588212212896905839443206787109375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance236 m8_v234_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v232 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v234, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v233 look pass (2027-01-01 two-hundred-thirty-fifth cut
# C group, preset v231): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.670->1.675,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 4.01->4.03,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000000437905770101505334663673034868942334884543931545125810327555825052225912941139540635049343109130859375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.000000000000000000000000000000000000000000000000437905770101505334663673034868942334884543931545125810327555825052225912941139540635049343109130859375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance235 m8_v233_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v231 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v233, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v232 look pass (2026-12-31 two-hundred-thirty-fourth cut
# C group, preset v230): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.665->1.670,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.99->4.01,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000000087581154020301066932734606973788466976908786309025162065511165010445182588227908127009868621826171875->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.00000000000000000000000000000000000000000000000087581154020301066932734606973788466976908786309025162065511165010445182588227908127009868621826171875->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance234 m8_v232_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v230 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v232, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v231 look pass (2026-12-31 two-hundred-thirty-third cut
# C group, preset v229): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.660->1.665,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.97->3.99,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000017516230804060213386546921394757693395381757261805032413102233002089036517645581625401973724365234375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000017516230804060213386546921394757693395381757261805032413102233002089036517645581625401973724365234375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance233 m8_v231_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v229 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v231, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v230 look pass (2026-12-31 two-hundred-thirty-second cut
# C group, preset v228): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.655->1.660,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.95->3.97,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000003503246160812042677309384278951538679076351452361006482620446600417807303529116325080394744873046875->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.000000000000000000000000000000000000000000000003503246160812042677309384278951538679076351452361006482620446600417807303529116325080394744873046875->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance232 m8_v230_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v228 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v230, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v229 look pass (2026-12-31 two-hundred-thirty-first cut
# C group, preset v227): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.650->1.655,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.93->3.95,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000000700649232162408535461876855790307735815270290472201296524089320083561460705823265016078948974609375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.00000000000000000000000000000000000000000000000700649232162408535461876855790307735815270290472201296524089320083561460705823265016078948974609375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance231 m8_v229_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v227 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v229, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v228 look pass (2026-12-31 two-hundred-thirtieth cut
# C group, preset v226): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.645->1.650,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.91->3.93,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000000140129846432481707092375371158061547163054058094440259304817864016712292141164653003215789794921875->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.0000000000000000000000000000000000000000000000140129846432481707092375371158061547163054058094440259304817864016712292141164653003215789794921875->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance230 m8_v228_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v226 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v228, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v227 look pass (2026-12-31 two-hundred-twenty-ninth cut
# C group, preset v225): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.640->1.645,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.89->3.91,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000028025969286496341418475074231612309432610811618888051860963572803342458428232930600643157958984375->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.000000000000000000000000000000000000000000000028025969286496341418475074231612309432610811618888051860963572803342458428232930600643157958984375->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance229 m8_v227_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v225 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v227, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v226 look pass (2026-12-31 two-hundred-twenty-eighth cut
# C group, preset v224): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.635->1.640,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.87->3.89,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000005605193857299268283695014846322461886522162323777610372192714560668491685646586120128631591796875->0.000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875,
# wide 0.00000000000000000000000000000000000000000000005605193857299268283695014846322461886522162323777610372192714560668491685646586120128631591796875->0.0000000000000000000000000000000000000000000000000034211388289180104270599455849136119912854994651962953931840298832205149448526526612113229930400848388671875.
# Gates/metrics advance228 m8_v226_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v224 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v226, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v225 look pass (2026-12-31 two-hundred-twenty-seventh cut
# C group, preset v223): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.630->1.635,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.85->3.87,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000001121038771459853656739002969264492377304432464755522074438542912133698337129317224025726318359375->0.0000000000000000000000000000000000000000000005605193857299268283695014846322461886522162323777610372192714560668491685646586120128631591796875,
# wide 0.0000000000000000000000000000000000000000000001121038771459853656739002969264492377304432464755522074438542912133698337129317224025726318359375->0.00000000000000000000000000000000000000000000005605193857299268283695014846322461886522162323777610372192714560668491685646586120128631591796875.
# Gates/metrics advance227 m8_v225_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v223 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v225, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v224 look pass (2026-12-31 two-hundred-twenty-sixth cut
# C group, preset v222): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.625->1.630,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.83->3.85,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000000224207754291970731347800593852898475460886492951104414887708582426739667425863444805145263671875->0.000000000000000000000000000000000000000000001121038771459853656739002969264492377304432464755522074438542912133698337129317224025726318359375,
# wide 0.000000000000000000000000000000000000000000000224207754291970731347800593852898475460886492951104414887708582426739667425863444805145263671875->0.0000000000000000000000000000000000000000000001121038771459853656739002969264492377304432464755522074438542912133698337129317224025726318359375.
# Gates/metrics advance226 m8_v224_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v222 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v224, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v223 look pass (2026-12-30 two-hundred-twenty-fifth cut
# C group, preset v221): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.620->1.625,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.81->3.83,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000044841550858394146269560118770579695092177298590220882977541716485347933485172688961029052734375->0.00000000000000000000000000000000000000000000224207754291970731347800593852898475460886492951104414887708582426739667425863444805145263671875,
# wide 0.00000000000000000000000000000000000000000000044841550858394146269560118770579695092177298590220882977541716485347933485172688961029052734375->0.000000000000000000000000000000000000000000000224207754291970731347800593852898475460886492951104414887708582426739667425863444805145263671875.
# Gates/metrics advance225 m8_v223_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v221 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v223, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v222 look pass (2026-12-30 two-hundred-twenty-fourth cut
# C group, preset v220): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.615->1.620,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.79->3.81,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000008968310171678829253912023754115939018435459718044176595508343297069586697034537792205810546875->0.0000000000000000000000000000000000000000000044841550858394146269560118770579695092177298590220882977541716485347933485172688961029052734375,
# wide 0.0000000000000000000000000000000000000000000008968310171678829253912023754115939018435459718044176595508343297069586697034537792205810546875->0.00000000000000000000000000000000000000000000044841550858394146269560118770579695092177298590220882977541716485347933485172688961029052734375.
# Gates/metrics advance224 m8_v222_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v220 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v222, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v221 look pass (2026-12-30 two-hundred-twenty-third cut
# C group, preset v219): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.610->1.615,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.77->3.79,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000001793662034335765850782404750823187803687091943608835319101668659413917339406907558441162109375->0.000000000000000000000000000000000000000000008968310171678829253912023754115939018435459718044176595508343297069586697034537792205810546875,
# wide 0.000000000000000000000000000000000000000000001793662034335765850782404750823187803687091943608835319101668659413917339406907558441162109375->0.0000000000000000000000000000000000000000000008968310171678829253912023754115939018435459718044176595508343297069586697034537792205810546875.
# Gates/metrics advance223 m8_v221_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v219 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v221, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v220 look pass (2026-12-30 two-hundred-twenty-second cut
# C group, preset v218): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.605->1.610,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.75->3.77,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000000358732406867153170156480950164637560737418388721767063820333731882783467881381511688232421875->0.00000000000000000000000000000000000000000001793662034335765850782404750823187803687091943608835319101668659413917339406907558441162109375,
# wide 0.00000000000000000000000000000000000000000000358732406867153170156480950164637560737418388721767063820333731882783467881381511688232421875->0.000000000000000000000000000000000000000000001793662034335765850782404750823187803687091943608835319101668659413917339406907558441162109375.
# Gates/metrics advance222 m8_v220_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v218 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v220, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v219 look pass (2026-12-30 two-hundred-twenty-first cut
# C group, preset v217): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.600->1.605,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.73->3.75,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000071746481373430634031296190032927512147483677744353412764066746376556693576276302337646484375->0.0000000000000000000000000000000000000000000358732406867153170156480950164637560737418388721767063820333731882783467881381511688232421875,
# wide 0.0000000000000000000000000000000000000000000071746481373430634031296190032927512147483677744353412764066746376556693576276302337646484375->0.00000000000000000000000000000000000000000000358732406867153170156480950164637560737418388721767063820333731882783467881381511688232421875.
# Gates/metrics advance221 m8_v219_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v217 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v219, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v218 look pass (2026-12-30 two-hundred-twentieth cut
# C group, preset v216): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.595->1.600,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.71->3.73,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000014349296274686126806259238006585502429496735548870682552813349275311338715255260467529296875->0.000000000000000000000000000000000000000000071746481373430634031296190032927512147483677744353412764066746376556693576276302337646484375,
# wide 0.000000000000000000000000000000000000000000014349296274686126806259238006585502429496735548870682552813349275311338715255260467529296875->0.0000000000000000000000000000000000000000000071746481373430634031296190032927512147483677744353412764066746376556693576276302337646484375.
# Gates/metrics advance220 m8_v218_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v216 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v218, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v217 look pass (2026-12-30 two-hundred-nineteenth cut
# C group, preset v215): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.590->1.595,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.69->3.71,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000002869859254937225361251847601317100485899347109774136510562669855062267743051052093505859375->0.00000000000000000000000000000000000000000014349296274686126806259238006585502429496735548870682552813349275311338715255260467529296875,
# wide 0.00000000000000000000000000000000000000000002869859254937225361251847601317100485899347109774136510562669855062267743051052093505859375->0.000000000000000000000000000000000000000000014349296274686126806259238006585502429496735548870682552813349275311338715255260467529296875.
# Gates/metrics advance219 m8_v217_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v215 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v217, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v216 look pass (2026-12-30 two-hundred-eighteenth cut
# C group, preset v214): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.585->1.590,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.67->3.69,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875->0.0000000000000000000000000000000000000000002869859254937225361251847601317100485899347109774136510562669855062267743051052093505859375,
# wide 0.0000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875->0.00000000000000000000000000000000000000000002869859254937225361251847601317100485899347109774136510562669855062267743051052093505859375.
# Gates/metrics advance218 m8_v216_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v214 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v216, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v215 look pass (2026-12-30 two-hundred-seventeenth cut
# C group, preset v213): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.580->1.585,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.65->3.67,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000114794370197489014450073904052684019435973884390965460422506794202490709722042083740234375->0.000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875,
# wide 0.000000000000000000000000000000000000000000114794370197489014450073904052684019435973884390965460422506794202490709722042083740234375->0.0000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875.
# Gates/metrics advance217 m8_v215_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v213 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v215, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v214 look pass (2026-12-29 two-hundred-sixteenth cut
# C group, preset v212): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.575->1.580,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.63->3.65,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000022958874039497802890014780810536803887194776878193092084501358840498141944408416748046875->0.000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875,
# wide 0.00000000000000000000000000000000000000000022958874039497802890014780810536803887194776878193092084501358840498141944408416748046875->0.0000000000000000000000000000000000000000000573971850987445072250369520263420097179869421954827302112533971012453548610210418701171875.
# Gates/metrics advance216 m8_v214_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v212 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v214, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v213 look pass (2026-12-29 two-hundred-fifteenth cut
# C group, preset v211): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.570->1.575,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.61->3.63,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000004591774807899560578002956162107360777438955375638618416900271768099628388881683349609375->0.0000000000000000000000000000000000000000022958874039497802890014780810536803887194776878193092084501358840498141944408416748046875,
# wide 0.0000000000000000000000000000000000000000004591774807899560578002956162107360777438955375638618416900271768099628388881683349609375->0.00000000000000000000000000000000000000000022958874039497802890014780810536803887194776878193092084501358840498141944408416748046875.
# Gates/metrics advance215 m8_v213_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v211 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v213, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v212 look pass (2026-12-29 two-hundred-fourteenth cut
# C group, preset v210): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.565->1.570,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.59->3.61,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000000918354961579912115600591232421472155487791075127723683380054353619925677776336669921875->0.000000000000000000000000000000000000000004591774807899560578002956162107360777438955375638618416900271768099628388881683349609375,
# wide 0.000000000000000000000000000000000000000000918354961579912115600591232421472155487791075127723683380054353619925677776336669921875->0.0000000000000000000000000000000000000000004591774807899560578002956162107360777438955375638618416900271768099628388881683349609375.
# Gates/metrics advance214 m8_v212_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v210 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v212, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v211 look pass (2026-12-29 two-hundred-thirteenth cut
# C group, preset v209): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.560->1.565,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.57->3.59,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000000183670992315982423120118246484294431097558215025544736676010870723985135555267333984375->0.00000000000000000000000000000000000000000918354961579912115600591232421472155487791075127723683380054353619925677776336669921875,
# wide 0.00000000000000000000000000000000000000000183670992315982423120118246484294431097558215025544736676010870723985135555267333984375->0.000000000000000000000000000000000000000000918354961579912115600591232421472155487791075127723683380054353619925677776336669921875.
# Gates/metrics advance213 m8_v211_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v209 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v211, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v210 look pass (2026-12-29 two-hundred-twelfth cut
# C group, preset v208): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.555->1.560,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.55->3.57,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000036734198463196484624023649296858886219511643005108947335202174144797027111053466796875->0.0000000000000000000000000000000000000000183670992315982423120118246484294431097558215025544736676010870723985135555267333984375,
# wide 0.0000000000000000000000000000000000000000036734198463196484624023649296858886219511643005108947335202174144797027111053466796875->0.00000000000000000000000000000000000000000183670992315982423120118246484294431097558215025544736676010870723985135555267333984375.
# Gates/metrics advance212 m8_v210_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v208 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v210, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v209 look pass (2026-12-29 two-hundred-eleventh cut
# C group, preset v207): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.550->1.555,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.53->3.55,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000007346839692639296924804729859371777243902328601021789467040434828959405422210693359375->0.000000000000000000000000000000000000000036734198463196484624023649296858886219511643005108947335202174144797027111053466796875,
# wide 0.000000000000000000000000000000000000000007346839692639296924804729859371777243902328601021789467040434828959405422210693359375->0.0000000000000000000000000000000000000000036734198463196484624023649296858886219511643005108947335202174144797027111053466796875.
# Gates/metrics advance211 m8_v209_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v207 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v209, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v208 look pass (2026-12-28 two-hundred-tenth cut
# C group, preset v206): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.545->1.550,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.51->3.53,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000001469367938527859384960945971874355448780465720204357893408086965791881084442138671875->0.00000000000000000000000000000000000000007346839692639296924804729859371777243902328601021789467040434828959405422210693359375,
# wide 0.00000000000000000000000000000000000000001469367938527859384960945971874355448780465720204357893408086965791881084442138671875->0.000000000000000000000000000000000000000007346839692639296924804729859371777243902328601021789467040434828959405422210693359375.
# Gates/metrics advance210 m8_v208_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v206 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v208, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v207 look pass (2026-12-28 two-hundred-ninth cut
# C group, preset v205): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.540->1.545,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.49->3.51,
# sea_glitter_strength
# 0.000000000000000000000000000000000000000293873587705571876992189194374871089756093144040871578681617393158376216888427734375->0.0000000000000000000000000000000000000001469367938527859384960945971874355448780465720204357893408086965791881084442138671875,
# wide 0.0000000000000000000000000000000000000000293873587705571876992189194374871089756093144040871578681617393158376216888427734375->0.00000000000000000000000000000000000000001469367938527859384960945971874355448780465720204357893408086965791881084442138671875.
# Gates/metrics advance209 m8_v207_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v205 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v207, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v206 look pass (2026-12-28 two-hundred-eighth cut
# C group, preset v204): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.535->1.540,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.47->3.49,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000058774717541114375398437838874974217951218628808174315736323478631675243377685546875->0.000000000000000000000000000000000000000293873587705571876992189194374871089756093144040871578681617393158376216888427734375,
# wide 0.000000000000000000000000000000000000000058774717541114375398437838874974217951218628808174315736323478631675243377685546875->0.0000000000000000000000000000000000000000293873587705571876992189194374871089756093144040871578681617393158376216888427734375.
# Gates/metrics advance208 m8_v206_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v204 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v206, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v205 look pass (2026-12-28 two-hundred-seventh cut
# A group, preset v203): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.530->1.535,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.45->3.47,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000011754943508222875079687567774994843590243725761634863147264695726335048675537109375->0.00000000000000000000000000000000000000058774717541114375398437838874974217951218628808174315736323478631675243377685546875,
# wide 0.00000000000000000000000000000000000000011754943508222875079687567774994843590243725761634863147264695726335048675537109375->0.000000000000000000000000000000000000000058774717541114375398437838874974217951218628808174315736323478631675243377685546875.
# Gates/metrics advance207 m8_v205_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v203 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v205, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v204 look pass (2026-12-28 two-hundred-sixth cut
# A group, preset v202): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.525->1.530,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.43->3.45,
# sea_glitter_strength
# 0.000000000000000000000000000000000000002350988701644575015937513554998968718048745152326972629452939145267009735107421875->0.0000000000000000000000000000000000000011754943508222875079687567774994843590243725761634863147264695726335048675537109375,
# wide 0.0000000000000000000000000000000000000002350988701644575015937513554998968718048745152326972629452939145267009735107421875->0.00000000000000000000000000000000000000011754943508222875079687567774994843590243725761634863147264695726335048675537109375.
# Gates/metrics advance206 m8_v204_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v202 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v204, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v203 look pass (2026-12-28 two-hundred-fifth cut
# A group, preset v201): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.520->1.525,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.41->3.43,
# sea_glitter_strength
# 0.00000000000000000000000000000000000000470197740328915003187502710999793743609749030465394525890587829053401947021484375->0.000000000000000000000000000000000000002350988701644575015937513554998968718048745152326972629452939145267009735107421875,
# wide 0.000000000000000000000000000000000000000470197740328915003187502710999793743609749030465394525890587829053401947021484375->0.0000000000000000000000000000000000000002350988701644575015937513554998968718048745152326972629452939145267009735107421875.
# Gates/metrics advance205 m8_v203_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v201 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v203, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v202 look pass (2026-12-28 two-hundred-fourth cut
# A group, preset v200): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.515->1.520,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.39->3.41,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000094039548065783000637500542199958748721949806093078905178117565810680389404296875->0.00000000000000000000000000000000000000470197740328915003187502710999793743609749030465394525890587829053401947021484375,
# wide 0.00000000000000000000000000000000000000094039548065783000637500542199958748721949806093078905178117565810680389404296875->0.000000000000000000000000000000000000000470197740328915003187502710999793743609749030465394525890587829053401947021484375.
# Gates/metrics advance204 m8_v202_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v200 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v202, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v201 look pass (2026-12-28 two-hundred-third cut
# A group, preset v199): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.510->1.515,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.37->3.39,
# sea_glitter_strength
# 0.000000000000000000000000000000000000018807909613156600127500108439991749744389961218615781035623513162136077880859375->0.0000000000000000000000000000000000000094039548065783000637500542199958748721949806093078905178117565810680389404296875,
# wide 0.0000000000000000000000000000000000000018807909613156600127500108439991749744389961218615781035623513162136077880859375->0.00000000000000000000000000000000000000094039548065783000637500542199958748721949806093078905178117565810680389404296875.
# Gates/metrics advance203 m8_v201_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v199 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v201, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v200 look pass (2026-12-28 two-hundred-second cut
# A group, preset v198): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.505->1.510,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.35->3.37,
# sea_glitter_strength
# 0.00000000000000000000000000000000000003761581922631320025500021687998349948877992243723156207124702632427215576171875->0.000000000000000000000000000000000000018807909613156600127500108439991749744389961218615781035623513162136077880859375,
# wide 0.000000000000000000000000000000000000003761581922631320025500021687998349948877992243723156207124702632427215576171875->0.0000000000000000000000000000000000000018807909613156600127500108439991749744389961218615781035623513162136077880859375.
# Gates/metrics advance202 m8_v200_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v198 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v200, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v199 look pass (2026-12-28 two-hundred-first cut
# A group, preset v197): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.500->1.505,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.33->3.35,
# sea_glitter_strength
# 0.0000000000000000000000000000000000000752316384526264005100004337599669989775598448744631241424940526485443115234375->0.00000000000000000000000000000000000003761581922631320025500021687998349948877992243723156207124702632427215576171875,
# wide 0.00000000000000000000000000000000000000752316384526264005100004337599669989775598448744631241424940526485443115234375->0.000000000000000000000000000000000000003761581922631320025500021687998349948877992243723156207124702632427215576171875.
# Gates/metrics advance201 m8_v199_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v197 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v199, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v198 look pass (2026-12-28 two-hundredth cut
# C group, preset v196): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.495->1.500,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.31->3.33,
# sea_glitter_strength
# 0.000000000000000000000000000000000000150463276905252801020000867519933997955119689748926248284988105297088623046875->0.0000000000000000000000000000000000000752316384526264005100004337599669989775598448744631241424940526485443115234375,
# wide 0.0000000000000000000000000000000000000150463276905252801020000867519933997955119689748926248284988105297088623046875->0.00000000000000000000000000000000000000752316384526264005100004337599669989775598448744631241424940526485443115234375.
# Gates/metrics advance200 m8_v198_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v196 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v198, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v197 look pass (2026-12-28 one-hundred-ninety-
# ninth cut C group, preset v195): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.490->1.495,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.29->3.31,
# sea_glitter_strength
# 0.00000000000000000000000000000000000030092655381050560204000173503986799591023937949785249656997621059417724609375->0.000000000000000000000000000000000000150463276905252801020000867519933997955119689748926248284988105297088623046875,
# wide 0.000000000000000000000000000000000000030092655381050560204000173503986799591023937949785249656997621059417724609375->0.0000000000000000000000000000000000000150463276905252801020000867519933997955119689748926248284988105297088623046875.
# Gates/metrics advance199 m8_v197_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v195 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v197, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v196 look pass (2026-12-28 one-hundred-ninety-
# eighth cut C group, preset v194): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.485->1.490,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.27->3.29,
# sea_glitter_strength
# 0.0000000000000000000000000000000000006018531076210112040800034700797359918204787589957049931399524211883544921875->0.00000000000000000000000000000000000030092655381050560204000173503986799591023937949785249656997621059417724609375,
# wide 0.00000000000000000000000000000000000006018531076210112040800034700797359918204787589957049931399524211883544921875->0.000000000000000000000000000000000000030092655381050560204000173503986799591023937949785249656997621059417724609375.
# Gates/metrics advance198 m8_v196_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v194 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v196, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v195 look pass (2026-12-28 one-hundred-ninety-
# seventh cut C group, preset v193): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.480->1.485,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.25->3.27,
# sea_glitter_strength
# 0.000000000000000000000000000000000001203706215242022408160006940159471983640957517991409986279904842376708984375->0.0000000000000000000000000000000000006018531076210112040800034700797359918204787589957049931399524211883544921875,
# wide 0.0000000000000000000000000000000000001203706215242022408160006940159471983640957517991409986279904842376708984375->0.00000000000000000000000000000000000006018531076210112040800034700797359918204787589957049931399524211883544921875.
# Gates/metrics advance197 m8_v195_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v193 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v195, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v194 look pass (2026-12-28 one-hundred-ninety-
# sixth cut C group, preset v192): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.475->1.480,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.23->3.25,
# sea_glitter_strength
# 0.00000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875->0.000000000000000000000000000000000001203706215242022408160006940159471983640957517991409986279904842376708984375,
# wide 0.000000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875->0.0000000000000000000000000000000000001203706215242022408160006940159471983640957517991409986279904842376708984375.
# Gates/metrics advance196 m8_v194_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v192 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v194, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v193 look pass (2026-12-28 one-hundred-ninety-
# fifth cut C group, preset v191): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.470->1.475,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.21->3.23,
# sea_glitter_strength
# 0.0000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375->0.00000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875,
# wide 0.00000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375->0.000000000000000000000000000000000000240741243048404481632001388031894396728191503598281997255980968475341796875.
# Gates/metrics advance195 m8_v193_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v191 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v193, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v192 look pass (2026-12-28 one-hundred-ninety-
# fourth cut C group, preset v190): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.465->1.470,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.19->3.21,
# sea_glitter_strength
# 0.000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875->0.0000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375,
# wide 0.0000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875->0.00000000000000000000000000000000000048148248609680896326400277606378879345638300719656399451196193695068359375.
# Gates/metrics advance194 m8_v192_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v190 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v192, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v191 look pass (2026-12-28 one-hundred-ninety-
# third cut C group, preset v189): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.460->1.465,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.17->3.19,
# sea_glitter_strength
# 0.00000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375->0.000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875,
# wide 0.000000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375->0.0000000000000000000000000000000000009629649721936179265280055521275775869127660143931279890239238739013671875.
# Gates/metrics advance193 m8_v191_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v189 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v191, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v190 look pass (2026-12-28 one-hundred-ninety-
# second cut C group, preset v188): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.455->1.460,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.15->3.17,
# sea_glitter_strength
# 0.0000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875->0.00000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375,
# wide 0.00000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875->0.000000000000000000000000000000000001925929944387235853056011104255155173825532028786255978047847747802734375.
# Gates/metrics advance192 m8_v190_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v188 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v190, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v189 look pass (2026-12-28 one-hundred-ninety-
# first cut C group, preset v187): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.450->1.455,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.13->3.15,
# sea_glitter_strength
# 0.000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375->0.0000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875,
# wide 0.0000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375->0.00000000000000000000000000000000000385185988877447170611202220851031034765106405757251195609569549560546875.
# Gates/metrics advance191 m8_v189_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v187 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v189, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v188 look pass (2026-12-28 one-hundred-ninetieth
# cut C group, preset v186): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.445->1.450,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.11->3.13,
# sea_glitter_strength
# 0.00000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875->0.000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375,
# wide 0.000000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875->0.0000000000000000000000000000000000077037197775489434122240444170206206953021281151450239121913909912109375.
# Gates/metrics advance190 m8_v188_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v186 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v188, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v187 look pass (2026-12-28 one-hundred-eighty-
# ninth cut C group, preset v185): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.440->1.445,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.09->3.11,
# sea_glitter_strength
# 0.0000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375->0.00000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875,
# wide 0.00000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375->0.000000000000000000000000000000000015407439555097886824448088834041241390604256230290047824382781982421875.
# Gates/metrics advance189 m8_v187_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v185 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v187, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v186 look pass (2026-12-28 one-hundred-eighty-
# eighth cut C group, preset v184): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.435->1.440,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.07->3.09,
# sea_glitter_strength
# 0.000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875->0.0000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375,
# wide 0.0000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875->0.00000000000000000000000000000000003081487911019577364889617766808248278120851246058009564876556396484375.
# Gates/metrics advance188 m8_v186_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v184 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v186, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v185 look pass (2026-12-28 one-hundred-eighty-
# seventh cut C group, preset v183): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.430->1.435,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.05->3.07,
# sea_glitter_strength
# 0.00000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375->0.000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875,
# wide 0.000000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375->0.0000000000000000000000000000000000616297582203915472977923553361649655624170249211601912975311279296875.
# Gates/metrics advance187 m8_v185_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v183 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v185, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v184 look pass (2026-12-28 one-hundred-eighty-
# sixth cut C group, preset v182): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.425->1.430,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.03->3.05,
# sea_glitter_strength
# 0.0000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875->0.00000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375,
# wide 0.00000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875->0.000000000000000000000000000000000123259516440783094595584710672329931124834049842320382595062255859375.
# Gates/metrics advance186 m8_v184_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v182 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v184, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v183 look pass (2026-12-28 one-hundred-eighty-
# fifth cut C group, preset v181): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.420->1.425,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 3.01->3.03,
# sea_glitter_strength
# 0.000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375->0.0000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875,
# wide 0.0000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375->0.00000000000000000000000000000000024651903288156618919116942134465986224966809968464076519012451171875.
# Gates/metrics advance185 m8_v183_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v181 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v183, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v182 look pass (2026-12-28 one-hundred-eighty-
# fourth cut C group, preset v180): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.415->1.420,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.99->3.01,
# sea_glitter_strength
# 0.00000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875->0.000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375,
# wide 0.000000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875->0.0000000000000000000000000000000004930380657631323783823388426893197244993361993692815303802490234375.
# Gates/metrics advance184 m8_v182_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v180 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v182, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v181 look pass (2026-12-28 one-hundred-eighty-
# third cut C group, preset v179): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.410->1.415,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.97->2.99,
# sea_glitter_strength
# 0.0000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375->0.00000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875,
# wide 0.00000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375->0.000000000000000000000000000000000986076131526264756764677685378639448998672398738563060760498046875.
# Gates/metrics advance183 m8_v181_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v179 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v181, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v180 look pass (2026-12-28 one-hundred-eighty-
# second cut C group, preset v178): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.405->1.410,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.95->2.97,
# sea_glitter_strength
# 0.000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875->0.0000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375,
# wide 0.0000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875->0.00000000000000000000000000000000197215226305252951352935537075727889799734479747712612152099609375.
# Gates/metrics advance182 m8_v180_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v178 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v180, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v179 look pass (2026-12-28 one-hundred-eighty-
# first cut C group, preset v177): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.400->1.405,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.93->2.95,
# sea_glitter_strength
# 0.00000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375->0.000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875,
# wide 0.000000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375->0.0000000000000000000000000000000039443045261050590270587107415145577959946895949542522430419921875.
# Gates/metrics advance181 m8_v179_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v177 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v179, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v178 look pass (2026-12-28 one-hundred-
# eightieth cut C group, preset v176): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.395->1.400,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.91->2.93,
# sea_glitter_strength
# 0.0000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875->0.00000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375,
# wide 0.00000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875->0.000000000000000000000000000000007888609052210118054117421483029115591989379189908504486083984375.
# Gates/metrics advance180 m8_v178_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v176 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v178, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v177 look pass (2026-12-28 one-hundred-seventy-
# ninth cut C group, preset v175): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.390->1.395,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.89->2.91,
# sea_glitter_strength
# 0.000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375->0.0000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875,
# wide 0.0000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375->0.00000000000000000000000000000001577721810442023610823484296605823118397875837981700897216796875.
# Gates/metrics advance179 m8_v177_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v175 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v177, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v176 look pass (2026-12-28 one-hundred-seventy-
# eighth cut C group, preset v174): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.385->1.390,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.87->2.89,
# sea_glitter_strength
# 0.00000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875->0.000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375,
# wide 0.000000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875->0.0000000000000000000000000000000315544362088404722164696859321164623679575167596340179443359375.
# Gates/metrics advance178 m8_v176_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v174 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v176, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v175 look pass (2026-12-27 one-hundred-seventy-
# seventh cut C group, preset v173): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.380->1.385,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.85->2.87,
# sea_glitter_strength
# 0.0000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375->0.00000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875,
# wide 0.00000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375->0.000000000000000000000000000000063108872417680944432939371864232924735915033519268035888671875.
# Gates/metrics advance177 m8_v175_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v173 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v175, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v174 look pass (2026-12-27 one-hundred-seventy-
# sixth cut C group, preset v172): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.375->1.380,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.83->2.85,
# sea_glitter_strength
# 0.000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875->0.0000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375,
# wide 0.0000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875->0.00000000000000000000000000000012621774483536188886587874372846584947183006703853607177734375.
# Gates/metrics advance176 m8_v174_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v172 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v174, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v173 look pass (2026-12-27 one-hundred-seventy-
# fifth cut C group, preset v171): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.370->1.375,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.81->2.83,
# sea_glitter_strength
# 0.00000000000000000000000000000504870979341447555463514974913863397887320268154144287109375->0.000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875,
# wide 0.000000000000000000000000000000504870979341447555463514974913863397887320268154144287109375->0.0000000000000000000000000000002524354896707237777317574874569316989436601340770721435546875.
# Gates/metrics advance175 m8_v173_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v171 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v173, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v172 look pass (2026-12-27 one-hundred-seventy-
# fourth cut C group, preset v170): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.365->1.370,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.79->2.81,
# sea_glitter_strength
# 0.0000000000000000000000000000100974195868289511092702994982772679577464053630828857421875->0.00000000000000000000000000000504870979341447555463514974913863397887320268154144287109375,
# wide 0.00000000000000000000000000000100974195868289511092702994982772679577464053630828857421875->0.000000000000000000000000000000504870979341447555463514974913863397887320268154144287109375.
# Gates/metrics advance174 m8_v172_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v170 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v172, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v171 look pass (2026-12-27 one-hundred-seventy-
# third cut C group, preset v169): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.360->1.365,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.77->2.79,
# sea_glitter_strength
# 0.000000000000000000000000000020194839173657902218540598996554535915492810726165771484375->0.0000000000000000000000000000100974195868289511092702994982772679577464053630828857421875,
# wide 0.0000000000000000000000000000020194839173657902218540598996554535915492810726165771484375->0.00000000000000000000000000000100974195868289511092702994982772679577464053630828857421875.
# Gates/metrics advance173 m8_v171_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v169 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v171, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v170 look pass (2026-12-27 one-hundred-seventy-
# second cut C group, preset v168): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.355->1.360,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.75->2.77,
# sea_glitter_strength
# 0.00000000000000000000000000004038967834731580443708119799310907183098562145233154296875->0.000000000000000000000000000020194839173657902218540598996554535915492810726165771484375,
# wide 0.000000000000000000000000000004038967834731580443708119799310907183098562145233154296875->0.0000000000000000000000000000020194839173657902218540598996554535915492810726165771484375.
# Gates/metrics advance172 m8_v170_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v168 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v170, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v169 look pass (2026-12-27 one-hundred-seventy-
# first cut C group, preset v167): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.350->1.355,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.73->2.75,
# sea_glitter_strength
# 0.0000000000000000000000000000807793566946316088741623959862181436619712429046630859375->0.00000000000000000000000000004038967834731580443708119799310907183098562145233154296875,
# wide 0.00000000000000000000000000000807793566946316088741623959862181436619712429046630859375->0.000000000000000000000000000004038967834731580443708119799310907183098562145233154296875.
# Gates/metrics advance171 m8_v169_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v167 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v169, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v168 look pass (2026-12-27 one-hundred-seventieth
# cut C group, preset v166): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.345->1.350,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.71->2.73,
# sea_glitter_strength
# 0.000000000000000000000000000161558713389263217748324791972436287323942485809326171875->0.0000000000000000000000000000807793566946316088741623959862181436619712429046630859375,
# wide 0.0000000000000000000000000000161558713389263217748324791972436287323942485809326171875->0.00000000000000000000000000000807793566946316088741623959862181436619712429046630859375.
# Gates/metrics advance170 m8_v168_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v166 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v168, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v167 look pass (2026-12-27 one-hundred-sixty-ninth
# cut C group, preset v165): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.340->1.345,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.69->2.71,
# sea_glitter_strength
# 0.00000000000000000000000000032311742677852643549664958394487257464788497161865234375->0.000000000000000000000000000161558713389263217748324791972436287323942485809326171875,
# wide 0.000000000000000000000000000032311742677852643549664958394487257464788497161865234375->0.0000000000000000000000000000161558713389263217748324791972436287323942485809326171875.
# Gates/metrics advance169 m8_v167_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v165 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v167, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v166 look pass (2026-12-27 one-hundred-sixty-eighth
# cut C group, preset v164): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.335->1.340,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.67->2.69,
# sea_glitter_strength
# 0.0000000000000000000000000006462348535570528709932991678897451492957699432373046875->0.00000000000000000000000000032311742677852643549664958394487257464788497161865234375,
# wide 0.00000000000000000000000000006462348535570528709932991678897451492957699432373046875->0.000000000000000000000000000032311742677852643549664958394487257464788497161865234375.
# Gates/metrics advance168 m8_v166_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v164 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v166, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v165 look pass (2026-12-27 one-hundred-sixty-seventh
# cut C group, preset v163): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.330->1.335,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.65->2.67,
# sea_glitter_strength
# 0.000000000000000000000000001292469707114105741986598335779490298591539886474609375->0.0000000000000000000000000006462348535570528709932991678897451492957699432373046875,
# wide 0.0000000000000000000000000001292469707114105741986598335779490298591539886474609375->0.00000000000000000000000000006462348535570528709932991678897451492957699432373046875.
# Gates/metrics advance167 m8_v165_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v163 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v165, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v164 look pass (2026-12-27 one-hundred-sixty-sixth
# cut C group, preset v162): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.325->1.330,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.63->2.65,
# sea_glitter_strength
# 0.00000000000000000000000000258493941422821148397319667155898059718307977294921875->0.000000000000000000000000001292469707114105741986598335779490298591539886474609375,
# wide 0.000000000000000000000000000258493941422821148397319667155898059718307977294921875->0.0000000000000000000000000001292469707114105741986598335779490298591539886474609375.
# Gates/metrics advance166 m8_v164_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v162 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v164, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v163 look pass (2026-12-27 one-hundred-sixty-fifth
# cut C group, preset v161): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.320->1.325,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.61->2.63,
# sea_glitter_strength
# 0.0000000000000000000000000051698788284564229679463933431179611943661595458984375->0.00000000000000000000000000258493941422821148397319667155898059718307977294921875,
# wide 0.00000000000000000000000000051698788284564229679463933431179611943661595458984375->0.000000000000000000000000000258493941422821148397319667155898059718307977294921875.
# Gates/metrics advance165 m8_v163_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v161 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v163, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v162 look pass (2026-12-27 one-hundred-sixty-fourth
# cut C group, preset v160): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.315->1.320,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.59->2.61,
# sea_glitter_strength
# 0.000000000000000000000000010339757656912845935892786686235922388732433319091796875->0.0000000000000000000000000051698788284564229679463933431179611943661595458984375,
# wide 0.0000000000000000000000000010339757656912845935892786686235922388732433319091796875->0.00000000000000000000000000051698788284564229679463933431179611943661595458984375.
# Gates/metrics advance164 m8_v162_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v160 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v162, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v161 look pass (2026-12-27 one-hundred-sixty-third
# cut C group, preset v159): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.310->1.315,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.57->2.59,
# sea_glitter_strength
# 0.00000000000000000000000002067951531382569187178557337247184477746486663818359375->0.000000000000000000000000010339757656912845935892786686235922388732433319091796875,
# wide 0.000000000000000000000000002067951531382569187178557337247184477746486663818359375->0.0000000000000000000000000010339757656912845935892786686235922388732433319091796875.
# Gates/metrics advance163 m8_v161_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v159 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v161, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v160 look pass (2026-12-27 one-hundred-sixty-second
# cut C group, preset v158): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.305->1.310,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.55->2.57,
# sea_glitter_strength
# 0.0000000000000000000000000413590306276513837435711467449436895549297332763671875->0.00000000000000000000000002067951531382569187178557337247184477746486663818359375,
# wide 0.00000000000000000000000000413590306276513837435711467449436895549297332763671875->0.000000000000000000000000002067951531382569187178557337247184477746486663818359375.
# Gates/metrics advance162 m8_v160_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v158 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v160, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v159 look pass (2026-12-27 one-hundred-sixty-first
# cut C group, preset v157): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.300->1.305,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.53->2.55,
# sea_glitter_strength
# 0.000000000000000000000000082718061255302767487142293489887379109859466552734375->0.0000000000000000000000000413590306276513837435711467449436895549297332763671875,
# wide 0.0000000000000000000000000082718061255302767487142293489887379109859466552734375->0.00000000000000000000000000413590306276513837435711467449436895549297332763671875.
# Gates/metrics advance161 m8_v159_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v157 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v159, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v158 look pass (2026-12-27 one-hundred-sixtieth
# cut C group, preset v156): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.295->1.300,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.51->2.53,
# sea_glitter_strength
# 0.00000000000000000000000016543612251060553497428458697977475821971893310546875->0.000000000000000000000000082718061255302767487142293489887379109859466552734375,
# wide 0.000000000000000000000000016543612251060553497428458697977475821971893310546875->0.0000000000000000000000000082718061255302767487142293489887379109859466552734375.
# Gates/metrics advance160 m8_v158_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v156 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v158, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v157 look pass (2026-12-27 one-hundred-fifty-ninth
# cut C group, preset v155): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.290->1.295,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.49->2.51,
# sea_glitter_strength
# 0.0000000000000000000000003308722450212110699485691739595495164394378662109375->0.00000000000000000000000016543612251060553497428458697977475821971893310546875,
# wide 0.00000000000000000000000003308722450212110699485691739595495164394378662109375->0.000000000000000000000000016543612251060553497428458697977475821971893310546875.
# Gates/metrics advance159 m8_v157_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v155 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v157, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v156 look pass (2026-12-27 one-hundred-fifty-eighth
# cut C group, preset v154): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.285->1.290,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.47->2.49,
# sea_glitter_strength
# 0.000000000000000000000000661744490042422139897138347919099032878875732421875->0.0000000000000000000000003308722450212110699485691739595495164394378662109375,
# wide 0.0000000000000000000000000661744490042422139897138347919099032878875732421875->0.00000000000000000000000003308722450212110699485691739595495164394378662109375.
# Gates/metrics advance158 m8_v156_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v154 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v156, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v155 look pass (2026-12-27 one-hundred-fifty-seventh
# cut C group, preset v153): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.280->1.285,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.45->2.47,
# sea_glitter_strength
# 0.00000000000000000000000132348898008484427979427669583819806575775146484375->0.000000000000000000000000661744490042422139897138347919099032878875732421875,
# wide 0.000000000000000000000000132348898008484427979427669583819806575775146484375->0.0000000000000000000000000661744490042422139897138347919099032878875732421875.
# Gates/metrics advance157 m8_v155_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v153 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v155, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v154 look pass (2026-12-27 one-hundred-fifty-sixth
# cut C group, preset v152): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.275->1.280,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.43->2.45,
# sea_glitter_strength
# 0.0000000000000000000000026469779601696885595885533916763961315155029296875->0.00000000000000000000000132348898008484427979427669583819806575775146484375,
# wide 0.00000000000000000000000026469779601696885595885533916763961315155029296875->0.000000000000000000000000132348898008484427979427669583819806575775146484375.
# Gates/metrics advance156 m8_v154_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v152 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v154, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v153 look pass (2026-12-27 one-hundred-fifty-fifth
# cut C group, preset v151): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.270->1.275,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.41->2.43,
# sea_glitter_strength
# 0.000000000000000000000005293955920339377119177106783352792263031005859375->0.0000000000000000000000026469779601696885595885533916763961315155029296875,
# wide 0.0000000000000000000000005293955920339377119177106783352792263031005859375->0.00000000000000000000000026469779601696885595885533916763961315155029296875.
# Gates/metrics advance155 m8_v153_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v151 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v153, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v152 look pass (2026-12-27 one-hundred-fifty-fourth
# cut C group, preset v150): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.265->1.270,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.39->2.41,
# sea_glitter_strength
# 0.00000000000000000000001058791184067875423835421356670558452606201171875->0.000000000000000000000005293955920339377119177106783352792263031005859375,
# wide 0.000000000000000000000001058791184067875423835421356670558452606201171875->0.0000000000000000000000005293955920339377119177106783352792263031005859375.
# Gates/metrics advance154 m8_v152_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v150 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v152, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v151 look pass (2026-12-27 one-hundred-fifty-third
# cut C group, preset v149): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.260->1.265,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.37->2.39,
# sea_glitter_strength
# 0.0000000000000000000000211758236813575084767084271334111690521240234375->0.00000000000000000000001058791184067875423835421356670558452606201171875,
# wide 0.00000000000000000000000211758236813575084767084271334111690521240234375->0.000000000000000000000001058791184067875423835421356670558452606201171875.
# Gates/metrics advance153 m8_v151_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v149 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v151, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v150 look pass (2026-12-27 one-hundred-fifty-second
# cut C group, preset v148): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.255->1.260,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.35->2.37,
# sea_glitter_strength
# 0.000000000000000000000042351647362715016953416854266822338104248046875->0.0000000000000000000000211758236813575084767084271334111690521240234375,
# wide 0.0000000000000000000000042351647362715016953416854266822338104248046875->0.00000000000000000000000211758236813575084767084271334111690521240234375.
# Gates/metrics advance152 m8_v150_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v148 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v150, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v149 look pass (2026-12-27 one-hundred-fifty-first
# cut C group, preset v147): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.250->1.255,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.33->2.35,
# sea_glitter_strength
# 0.00000000000000000000008470329472543003390683370853364467620849609375->0.000000000000000000000042351647362715016953416854266822338104248046875,
# wide 0.000000000000000000000008470329472543003390683370853364467620849609375->0.0000000000000000000000042351647362715016953416854266822338104248046875.
# Gates/metrics advance151 m8_v149_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v147 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v149, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v148 look pass (2026-12-27 one-hundred-fiftieth
# cut C group, preset v146): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.245->1.250,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.31->2.33,
# sea_glitter_strength
# 0.0000000000000000000001694065894508600678136674170672893524169921875->0.00000000000000000000008470329472543003390683370853364467620849609375,
# wide 0.00000000000000000000001694065894508600678136674170672893524169921875->0.000000000000000000000008470329472543003390683370853364467620849609375.
# Gates/metrics advance150 m8_v148_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v146 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v148, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v147 look pass (2026-12-27 one-hundred-forty-
# ninth cut C group, preset v145): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.240->1.245,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.29->2.31,
# sea_glitter_strength
# 0.000000000000000000000338813178901720135627334834134578704833984375->0.0000000000000000000001694065894508600678136674170672893524169921875,
# wide 0.0000000000000000000000338813178901720135627334834134578704833984375->0.00000000000000000000001694065894508600678136674170672893524169921875.
# Gates/metrics advance149 m8_v147_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v145 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v147, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v146 look pass (2026-12-27 one-hundred-forty-
# eighth cut C group, preset v144): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.235->1.240,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.27->2.29,
# sea_glitter_strength
# 0.00000000000000000000067762635780344027125466966826915740966796875->0.000000000000000000000338813178901720135627334834134578704833984375,
# wide 0.000000000000000000000067762635780344027125466966826915740966796875->0.0000000000000000000000338813178901720135627334834134578704833984375.
# Gates/metrics advance148 m8_v146_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v144 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v146, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v145 look pass (2026-12-27 one-hundred-forty-
# seventh cut C group, preset v143): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.230->1.235,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.25->2.27,
# sea_glitter_strength
# 0.0000000000000000000013552527156068805425093393365383148193359375->0.00000000000000000000067762635780344027125466966826915740966796875,
# wide 0.00000000000000000000013552527156068805425093393365383148193359375->0.000000000000000000000067762635780344027125466966826915740966796875.
# Gates/metrics advance147 m8_v145_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v143 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v145, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v144 look pass (2026-12-27 one-hundred-forty-
# sixth cut C group, preset v142): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.225->1.230,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.23->2.25,
# sea_glitter_strength
# 0.000000000000000000002710505431213761085018678673076629638671875->0.00000000000000000000067762635780344027125466966826915740966796875,
# wide 0.0000000000000000000002710505431213761085018678673076629638671875->0.000000000000000000000067762635780344027125466966826915740966796875.
# Gates/metrics advance146 m8_v144_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v142 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v144, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v143 look pass (2026-12-27 one-hundred-forty-
# fifth cut C group, preset v141): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.220->1.225,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.21->2.23,
# sea_glitter_strength
# 0.00000000000000000000542101086242752217003735734615325927734375->0.00000000000000000000067762635780344027125466966826915740966796875,
# wide 0.000000000000000000000542101086242752217003735734615325927734375->0.000000000000000000000067762635780344027125466966826915740966796875.
# Gates/metrics advance145 m8_v143_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v141 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v143, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v142 look pass (2026-12-27 one-hundred-forty-
# fourth cut C group, preset v140): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.215->1.220,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.19->2.21,
# sea_glitter_strength
# 0.0000000000000000000108420217248550443400747146923065185546875->0.00000000000000000000542101086242752217003735734615325927734375,
# wide 0.00000000000000000000108420217248550443400747146923065185546875->0.000000000000000000000542101086242752217003735734615325927734375.
# Gates/metrics advance144 m8_v142_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v140 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v142, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v141 look pass (2026-12-27 one-hundred-forty-
# third cut C group, preset v139): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.210->1.215,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.17->2.19,
# sea_glitter_strength
# 0.000000000000000000021684043449710088680149429384613037109375->0.0000000000000000000108420217248550443400747146923065185546875,
# wide 0.0000000000000000000021684043449710088680149429384613037109375->0.00000000000000000000108420217248550443400747146923065185546875.
# Gates/metrics advance143 m8_v141_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v139 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v141, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v140 look pass (2026-12-27 one-hundred-forty-
# second cut C group, preset v138): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.205->1.210,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.15->2.17,
# sea_glitter_strength
# 0.00000000000000000004336808689942017736029885876922607421875->0.000000000000000000021684043449710088680149429384613037109375,
# wide 0.000000000000000000004336808689942017736029885876922607421875->0.0000000000000000000021684043449710088680149429384613037109375.
# Gates/metrics advance142 m8_v140_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v138 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v140, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v139 look pass (2026-12-27 one-hundred-forty-
# first cut C group, preset v137): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.200->1.205,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.13->2.15,
# sea_glitter_strength
# 0.0000000000000000000867361737988403547205977175384521484375->0.00000000000000000004336808689942017736029885876922607421875,
# wide 0.00000000000000000000867361737988403547205977175384521484375->0.000000000000000000004336808689942017736029885876922607421875.
# Gates/metrics advance141 m8_v139_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v137 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v139, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v138 look pass (2026-12-27 one-hundred-fortieth
# cut C group, preset v136): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.195->1.200,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.11->2.13,
# sea_glitter_strength
# 0.000000000000000000173472347597680709441195435076904296875->0.0000000000000000000867361737988403547205977175384521484375,
# wide 0.0000000000000000000173472347597680709441195435076904296875->0.00000000000000000000867361737988403547205977175384521484375.
# Gates/metrics advance140 m8_v138_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v136 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v138, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v137 look pass (2026-12-27 one-hundred-thirty-
# ninth cut C group, preset v135): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.190->1.195,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.09->2.11,
# sea_glitter_strength
# 0.00000000000000000034694469519536141888239087015380859375->0.000000000000000000173472347597680709441195435076904296875,
# wide 0.000000000000000000034694469519536141888239087015380859375->0.0000000000000000000173472347597680709441195435076904296875.
# Gates/metrics advance139 m8_v137_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v135 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v137, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v136 look pass (2026-12-27 one-hundred-thirty-
# eighth cut C group, preset v134): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.185->1.190,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.07->2.09,
# sea_glitter_strength
# 0.0000000000000000006938893903907228377647817403076171875->0.000000000000000000173472347597680709441195435076904296875,
# wide 0.00000000000000000006938893903907228377647817403076171875->0.0000000000000000000173472347597680709441195435076904296875.
# Gates/metrics advance138 m8_v136_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v134 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v136, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v135 look pass (2026-12-27 one-hundred-thirty-
# seventh cut C group, preset v133): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.180->1.185,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.05->2.07,
# sea_glitter_strength
# 0.000000000000000001387778780781445675529563480615234375->0.0000000000000000006938893903907228377647817403076171875,
# wide 0.0000000000000000001387778780781445675529563480615234375->0.00000000000000000006938893903907228377647817403076171875.
# Gates/metrics advance137 m8_v135_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v133 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v135, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v134 look pass (2026-12-27 one-hundred-thirty-
# sixth cut C group, preset v132): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.175->1.180,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.03->2.05,
# sea_glitter_strength
# 0.00000000000000000277555756156289135105912696123046875->0.000000000000000001387778780781445675529563480615234375,
# wide 0.000000000000000000277555756156289135105912696123046875->0.0000000000000000001387778780781445675529563480615234375.
# Gates/metrics advance136 m8_v134_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v132 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v134, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v133 look pass (2026-12-27 one-hundred-thirty-
# fifth cut C group, preset v131): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.170->1.175,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 2.01->2.03,
# sea_glitter_strength
# 0.0000000000000000055511151231257827021182539224609375->0.000000000000000001387778780781445675529563480615234375,
# wide 0.00000000000000000055511151231257827021182539224609375->0.0000000000000000001387778780781445675529563480615234375.
# Gates/metrics advance135 m8_v133_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v131 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v133, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v132 look pass (2026-12-27 one-hundred-thirty-
# fourth cut C group, preset v130): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.165->1.170,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.99->2.01,
# sea_glitter_strength
# 0.000000000000000011102230246251565404236507844921875->0.0000000000000000055511151231257827021182539224609375,
# wide 0.0000000000000000011102230246251565404236507844921875->0.00000000000000000055511151231257827021182539224609375.
# Gates/metrics advance134 m8_v132_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v130 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v132, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v131 look pass (2026-12-27 one-hundred-thirty-
# third cut C group, preset v129): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.160->1.165,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.97->1.99,
# sea_glitter_strength
# 0.00000000000000002220446049250313080847301568984375->0.000000000000000011102230246251565404236507844921875,
# wide 0.000000000000000002220446049250313080847301568984375->0.0000000000000000011102230246251565404236507844921875.
# Gates/metrics advance133 m8_v131_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v129 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v131, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v130 look pass (2026-12-27 one-hundred-thirty-
# second cut C group, preset v128): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.155->1.160,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.95->1.97,
# sea_glitter_strength
# 0.0000000000000000444089209850062616169460313796875->0.00000000000000002220446049250313080847301568984375,
# wide 0.00000000000000000444089209850062616169460313796875->0.000000000000000002220446049250313080847301568984375.
# Gates/metrics advance132 m8_v130_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v128 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v130, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v129 look pass (2026-12-27 one-hundred-thirty-
# first cut C group, preset v127): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.150->1.155,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.93->1.95,
# sea_glitter_strength
# 0.000000000000000088817841970012523233892062759375->0.0000000000000000444089209850062616169460313796875,
# wide 0.0000000000000000088817841970012523233892062759375->0.00000000000000000444089209850062616169460313796875.
# Gates/metrics advance131 m8_v129_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v127 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v129, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v128 look pass (2026-12-27 one-hundred-thirtieth
# cut C group, preset v126): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.145->1.150,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.91->1.93,
# sea_glitter_strength
# 0.00000000000000017763568394002504646778412551875->0.000000000000000088817841970012523233892062759375,
# wide 0.000000000000000017763568394002504646778412551875->0.0000000000000000088817841970012523233892062759375.
# Gates/metrics advance130 m8_v128_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v126 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v128, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v127 look pass (2026-12-27 one-hundred-twenty-
# ninth cut C group, preset v125): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.140->1.145,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.89->1.91,
# sea_glitter_strength
# 0.0000000000000003552713678800500929355621337890625->0.00000000000000017763568394002504646778412551875,
# wide 0.00000000000000003552713678800500929355621337890625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance129 m8_v127_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v125 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v127, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v126 look pass (2026-12-27 one-hundred-twenty-
# eighth cut C group, preset v124): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.135->1.140,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.87->1.89,
# sea_glitter_strength
# 0.000000000000000710542735760100185871124267578125->0.00000000000000017763568394002504646778412551875,
# wide 0.0000000000000000710542735760100185871124267578125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance128 m8_v126_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v124 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v126, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v125 look pass (2026-12-27 one-hundred-twenty-
# seventh cut C group, preset v123): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.130->1.135,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.85->1.87,
# sea_glitter_strength
# 0.00000000000000142108547152020037174224853515625->0.00000000000000017763568394002504646778412551875,
# wide 0.000000000000000142108547152020037174224853515625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance127 m8_v125_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v123 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v125, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v124 look pass (2026-12-27 one-hundred-twenty-
# sixth cut C group, preset v122): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.125->1.130,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.83->1.85,
# sea_glitter_strength
# 0.0000000000000028421709430404007434844970703125->0.00000000000000017763568394002504646778412551875,
# wide 0.00000000000000028421709430404007434844970703125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance126 m8_v124_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v122 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v124, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v123 look pass (2026-12-27 one-hundred-twenty-
# fifth cut C group, preset v121): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.120->1.125,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.81->1.83,
# sea_glitter_strength
# 0.000000000000005684341886080801486968994140625->0.00000000000000017763568394002504646778412551875,
# wide 0.0000000000000005684341886080801486968994140625->0.000000000000000017763568394002504646778412551875.
# Note: tri code glitter lagged one halving behind
# preset/Metal in v122 (1.136868377216160297393798828125e-14
# in tri vs preset 5.684341886080801486968994140625e-15);
# this cut aligns tri code to the halved preset
# value, disclosed in advance125 metrics.
# Gates/metrics advance125 m8_v123_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v121 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v123, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v122 look pass (2026-12-27 one-hundred-twenty-
# fourth cut C group, preset v120): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.115->1.120,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.79->1.81,
# sea_glitter_strength
# 0.00000000000001136868377216160297393798828125->0.00000000000000017763568394002504646778412551875,
# wide 0.000000000000001136868377216160297393798828125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance124 m8_v122_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v120 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v122, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v121 look pass (2026-12-27 one-hundred-twenty-
# third cut C group, preset v119): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.110->1.115,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.77->1.79,
# sea_glitter_strength
# 0.0000000000000227373675443232059478759765625->0.00000000000000017763568394002504646778412551875,
# wide 0.00000000000000227373675443232059478759765625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance123 m8_v121_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v119 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v121, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v120 look pass (2026-12-27 one-hundred-twenty-
# second cut C group, preset v118): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.105->1.110,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.75->1.77,
# sea_glitter_strength
# 0.000000000000045474735088646411895751953125->0.00000000000000017763568394002504646778412551875,
# wide 0.0000000000000045474735088646411895751953125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance122 m8_v120_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v118 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v120, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v119 look pass (2026-12-27 one-hundred-twenty-
# first cut C group, preset v117): bright fringe +
# mirror press, band held at span 1.24. Fringe:
# cloud_thin_center 1.100->1.105,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.73->1.75,
# sea_glitter_strength
# 0.00000000000009094947017729282379150390625->0.00000000000000017763568394002504646778412551875,
# wide 0.000000000000009094947017729282379150390625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance121 m8_v119_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v117 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v119, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v118 look pass (2026-12-27 one-hundred-twentieth
# cut C group, preset v116): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.095->1.100,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.71->1.73,
# sea_glitter_strength
# 0.0000000000001818989403545856475830078125->0.00000000000000017763568394002504646778412551875,
# wide 0.00000000000001818989403545856475830078125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance120 m8_v118_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v116 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v118, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v117 look pass (2026-12-27 one-hundred-nineteenth
# cut C group, preset v115): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.090->1.095,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.69->1.71,
# sea_glitter_strength
# 0.000000000000363797880709171295166015625->0.00000000000000017763568394002504646778412551875,
# wide 0.0000000000000363797880709171295166015625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance119 m8_v117_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v115 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v117, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v116 look pass (2026-12-27 one-hundred-eighteenth
# cut C group, preset v114): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.085->1.090,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.67->1.69,
# sea_glitter_strength
# 0.00000000000072759576141834259033203125->0.00000000000000017763568394002504646778412551875,
# wide 0.000000000000072759576141834259033203125->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance118 m8_v116_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v114 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v116, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v115 look pass (2026-12-27 one-hundred-seventeenth
# cut C group, preset v113): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.080->1.085,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.65->1.67,
# sea_glitter_strength
# 0.0000000000014551915228366851806640625->0.00000000000000017763568394002504646778412551875,
# wide 0.00000000000014551915228366851806640625->0.000000000000000017763568394002504646778412551875.
# Gates/metrics advance117 m8_v115_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v113 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v115, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v114 look pass (2026-12-27 one-hundred-sixteenth
# cut C group, preset v112): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.075->1.080,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.63->1.65,
# sea_glitter_strength
# 0.000000000002910383045673370361328125->0.0000000000014551915228366851806640625,
# wide 0.0000000000002910383045673370361328125->0.00000000000014551915228366851806640625.
# Gates/metrics advance116 m8_v114_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v112 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v114, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v113 look pass (2026-12-27 one-hundred-fifteenth
# cut C group, preset v111): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.070->1.075,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.61->1.63,
# sea_glitter_strength
# 0.00000000000582076609134674072265625->0.000000000002910383045673370361328125,
# wide 0.000000000000582076609134674072265625->0.0000000000002910383045673370361328125.
# Gates/metrics advance115 m8_v113_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v111 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v113, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v112 look pass (2026-12-27 one-hundred-fourteenth
# cut C group, preset v110): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.065->1.070,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.59->1.61,
# sea_glitter_strength
# 0.0000000000116415321826934814453125->0.00000000000582076609134674072265625,
# wide 0.00000000000116415321826934814453125->0.000000000000582076609134674072265625.
# Gates/metrics advance114 m8_v112_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v110 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v112, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v111 look pass (2026-12-27 one-hundred-thirteenth
# cut C group, preset v109): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.060->1.065,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.57->1.59,
# sea_glitter_strength
# 0.000000000023283064365386962890625->0.0000000000116415321826934814453125,
# wide 0.0000000000023283064365386962890625->0.00000000000116415321826934814453125.
# Gates/metrics advance113 m8_v111_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v109 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v111, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v110 look pass (2026-12-27 one-hundred-twelfth
# cut C group, preset v108): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.055->1.060,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.55->1.57,
# sea_glitter_strength
# 0.00000000004656612873077392578125->0.000000000023283064365386962890625,
# wide 0.000000000004656612873077392578125->0.0000000000023283064365386962890625.
# Gates/metrics advance112 m8_v110_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v108 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v110, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v109 look pass (2026-12-27 one-hundred-eleventh
# cut C group, preset v107): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.050->1.055,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.53->1.55,
# sea_glitter_strength
# 0.0000000000931322574615478515625->0.00000000004656612873077392578125,
# wide 0.00000000000931322574615478515625->0.000000000004656612873077392578125.
# Gates/metrics advance111 m8_v109_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v107 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v109, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v108 look pass (2026-12-27 one-hundred-tenth
# cut C group, preset v106): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.045->1.050,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.51->1.53,
# sea_glitter_strength
# 0.000000000186264514923095703125->0.0000000000931322574615478515625,
# wide 0.0000000000186264514923095703125->0.00000000000931322574615478515625.
# Gates/metrics advance110 m8_v108_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v106 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v108, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v107 look pass (2026-12-27 one-hundred-ninth
# cut C group, preset v105): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.040->1.045,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.49->1.51,
# sea_glitter_strength
# 0.00000000037252902984619140625->0.000000000186264514923095703125,
# wide 0.000000000037252902984619140625->0.0000000000186264514923095703125.
# Gates/metrics advance109 m8_v107_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v105 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v107, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v106 look pass (2026-12-27 one-hundred-eighth
# cut C group, preset v104): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.035->1.040,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.47->1.49,
# sea_glitter_strength
# 0.0000000007450580596923828125->0.00000000037252902984619140625,
# wide 0.00000000007450580596923828125->0.000000000037252902984619140625.
# Gates/metrics advance108 m8_v106_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v104 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v106, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v105 look pass (2026-12-27 one-hundred-seventh
# cut C group, preset v103): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.030->1.035,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.45->1.47,
# sea_glitter_strength
# 0.000000001490116119384765625->0.0000000007450580596923828125,
# wide 0.0000000001490116119384765625->0.00000000007450580596923828125.
# Gates/metrics advance107 m8_v105_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v103 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v105, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v104 look pass (2026-12-27 one-hundred-sixth
# cut C group, preset v102): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.025->1.030,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.43->1.45,
# sea_glitter_strength
# 0.00000000298023223876953125->0.000000001490116119384765625,
# wide 0.000000000298023223876953125->0.0000000001490116119384765625.
# Gates/metrics advance106 m8_v104_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v102 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v104, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v103 look pass (2026-12-27 one-hundred-fifth
# cut C group, preset v101): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.020->1.025,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.41->1.43,
# sea_glitter_strength
# 0.0000000059604644775390625->0.00000000298023223876953125,
# wide 0.00000000059604644775390625->0.000000000298023223876953125.
# Gates/metrics advance105 m8_v103_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v101 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v103, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v102 look pass (2026-12-27 one-hundred-fourth
# cut C group, preset v100): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.015->1.020,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.39->1.41,
# sea_glitter_strength
# 0.000000011920928955078125->0.0000000059604644775390625,
# wide 0.0000000011920928955078125->0.00000000059604644775390625.
# Gates/metrics advance104 m8_v102_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v100 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v102, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v101 look pass (2026-12-27 one-hundred-third
# cut C group, preset v99): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.010->1.015,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.37->1.39,
# sea_glitter_strength
# 0.00000002384185791015625->0.000000011920928955078125,
# wide 0.000000002384185791015625->0.0000000011920928955078125.
# Gates/metrics advance103 m8_v101_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v99 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v101, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v100 look pass (2026-12-27 one-hundred-second
# cut C group, preset v98): bright fringe + mirror
# press, band held at span 1.24. Fringe:
# cloud_thin_center 1.005->1.010,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp
# floored at zero, no negative reversal), wing lo
# 1.00 span 0.00 held (span floored at zero, wing
# factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.35->1.37,
# sea_glitter_strength
# 0.0000000476837158203125->0.00000002384185791015625,
# wide 0.00000000476837158203125->0.000000002384185791015625.
# Gates/metrics advance102 m8_v100_metrics.json
# (worse disclosed there). 0 new preset fields, 4
# changed values, sync --preset-v98 zero drift
# tri+Metal. Still NOT photo-real; owner judges
# v100, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v99 look pass (2026-12-26 one-hundred-first cut C
# group, preset v97): bright fringe + mirror press,
# band held at span 1.24. Fringe: cloud_thin_center
# 1.000->1.005, cloud_lens_lit_center 1.005 amp 0.00
# held (amp floored at zero, no negative reversal),
# wing lo 1.00 span 0.00 held (span floored at zero,
# wing factor neutral 1.00, no negative reversal).
# Mirror: sea_rough_floor 1.33->1.35,
# sea_glitter_strength
# 0.000000095367431640625->0.0000000476837158203125,
# wide 0.0000000095367431640625->0.00000000476837158203125.
# Gates/metrics advance101 m8_v99_metrics.json (worse
# disclosed there). 0 new preset fields, 4 changed
# values, sync --preset-v97 zero drift tri+Metal.
# Still NOT photo-real; owner judges v99, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v98 look pass (2026-12-26 one-hundredth cut C group,
# preset v96): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.995->1.000,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 1.00 span
# 0.00 held (span floored at zero, wing factor neutral
# 1.00, no negative reversal). Mirror: sea_rough_floor
# 1.31->1.33, sea_glitter_strength
# 0.00000019073486328125->0.000000095367431640625, wide
# 0.000000019073486328125->0.0000000095367431640625.
# Gates/metrics advance100 m8_v98_metrics.json (worse
# disclosed there). 0 new preset fields, 4 changed
# values, sync --preset-v96 zero drift tri+Metal.
# Still NOT photo-real; owner judges v98, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v97 look pass (2026-12-26 ninety-ninth cut C group,
# preset v95): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.990->0.995,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 1.00 span
# 0.00 held (span floored at zero, wing factor neutral
# 1.00, no negative reversal). Mirror: sea_rough_floor
# 1.29->1.31, sea_glitter_strength
# 0.0000003814697265625->0.00000019073486328125, wide
# 0.00000003814697265625->0.000000019073486328125.
# Gates/metrics advance99 m8_v97_metrics.json (worse
# disclosed there). 0 new preset fields, 4 changed
# values, sync --preset-v95 zero drift tri+Metal.
# Still NOT photo-real; owner judges v97, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v96 look pass (2026-12-26 ninety-eighth cut C group,
# preset v94): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.985->0.990,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 1.00 span
# 0.00 held (span floored at zero, wing factor neutral
# 1.00, no negative reversal). Mirror: sea_rough_floor
# 1.27->1.29, sea_glitter_strength
# 0.000000762939453125->0.0000003814697265625, wide
# 0.0000000762939453125->0.00000003814697265625.
# Gates/metrics advance98 m8_v96_metrics.json (worse
# disclosed there). 0 new preset fields, 4 changed
# values, sync --preset-v94 zero drift tri+Metal.
# Still NOT photo-real; owner judges v96, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v95 look pass (2026-12-26 ninety-seventh cut C group,
# preset v93): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.980->0.985,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 1.00 span
# 0.00 held (span floored at zero, wing factor neutral
# 1.00, no negative reversal). Mirror: sea_rough_floor
# 1.25->1.27, sea_glitter_strength
# 0.00000152587890625->0.000000762939453125, wide
# 0.000000152587890625->0.0000000762939453125.
# Gates/metrics advance97 m8_v95_metrics.json (worse
# disclosed there). 0 new preset fields, 4 changed
# values, sync --preset-v93 zero drift tri+Metal.
# Still NOT photo-real; owner judges v95, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v94 look pass (2026-12-26 ninety-sixth cut C group,
# preset v92): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.975->0.980,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 0.99->1.00 span
# 0.02->0.00 (span floored at zero, wing factor neutral
# 1.00, no negative reversal). Mirror: sea_rough_floor
# 1.23->1.25, sea_glitter_strength
# 0.0000030517578125->0.00000152587890625, wide
# 0.00000030517578125->0.000000152587890625.
# Gates/metrics advance96 m8_v94_metrics.json (worse
# disclosed there). 0 new preset fields, 6 changed
# values, sync --preset-v92 zero drift tri+Metal.
# Still NOT photo-real; owner judges v94, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v93 look pass (2026-12-26 ninety-fifth cut C group,
# preset v91): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.970->0.975,
# cloud_lens_lit_center 1.005 amp 0.00 held (amp floored
# at zero, no negative reversal), wing lo 0.98->0.99 span
# 0.04->0.02. Mirror: sea_rough_floor 1.21->1.23,
# sea_glitter_strength
# 0.000006103515625->0.0000030517578125, wide
# 0.0000006103515625->0.00000030517578125.
# Gates/metrics advance95 m8_v93_metrics.json (worse
# disclosed there). 0 new preset fields, 6 changed
# values, sync --preset-v91 zero drift tri+Metal.
# Still NOT photo-real; owner judges v93, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v92 look pass (2026-12-26 ninety-fourth cut C group,
# preset v90): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.965->0.970,
# cloud_lens_lit_center 1.000->1.005 amp 0.04->0.00,
# wing lo 0.97->0.98 span 0.06->0.04. Mirror:
# sea_rough_floor 1.19->1.21, sea_glitter_strength
# 0.00001220703125->0.000006103515625, wide
# 0.000001220703125->0.0000006103515625.
# Gates/metrics advance94 m8_v92_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v90 zero drift tri+Metal.
# Still NOT photo-real; owner judges v92, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v91 look pass (2026-12-26 ninety-third cut C group,
# preset v89): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.960->0.965,
# cloud_lens_lit_center 0.995->1.000 amp 0.08->0.04,
# wing lo 0.96->0.97 span 0.08->0.06. Mirror:
# sea_rough_floor 1.17->1.19, sea_glitter_strength
# 0.0000244140625->0.00001220703125, wide
# 0.00000244140625->0.000001220703125.
# Gates/metrics advance93 m8_v91_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v89 zero drift tri+Metal.
# Still NOT photo-real; owner judges v91, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v90 look pass (2026-12-26 ninety-second cut C group,
# preset v88): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.955->0.960,
# cloud_lens_lit_center 0.990->0.995 amp 0.12->0.08,
# wing lo 0.95->0.96 span 0.10->0.08. Mirror:
# sea_rough_floor 1.15->1.17, sea_glitter_strength
# 0.000048828125->0.0000244140625, wide
# 0.0000048828125->0.00000244140625.
# Gates/metrics advance92 m8_v90_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v88 zero drift tri+Metal.
# Still NOT photo-real; owner judges v90, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v89 look pass (2026-12-26 ninety-first cut C group,
# preset v87): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.950->0.955,
# cloud_lens_lit_center 0.985->0.990 amp 0.16->0.12,
# wing lo 0.94->0.95 span 0.12->0.10. Mirror:
# sea_rough_floor 1.13->1.15, sea_glitter_strength
# 0.00009765625->0.000048828125, wide
# 0.000009765625->0.0000048828125.
# Gates/metrics advance91 m8_v89_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v87 zero drift tri+Metal.
# Still NOT photo-real; owner judges v89, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v88 look pass (2026-12-26 ninetieth cut C group,
# preset v86): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.945->0.950,
# cloud_lens_lit_center 0.980->0.985 amp 0.20->0.16,
# wing lo 0.93->0.94 span 0.14->0.12. Mirror:
# sea_rough_floor 1.11->1.13, sea_glitter_strength
# 0.0001953125->0.00009765625, wide 0.00001953125->0.000009765625.
# Gates/metrics advance90 m8_v88_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v86 zero drift tri+Metal.
# Still NOT photo-real; owner judges v88, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v87 look pass (2026-12-26 eighty-ninth cut C group,
# preset v85): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.940->0.945,
# cloud_lens_lit_center 0.975->0.980 amp 0.24->0.20,
# wing lo 0.92->0.93 span 0.16->0.14. Mirror:
# sea_rough_floor 1.09->1.11, sea_glitter_strength
# 0.000390625->0.0001953125, wide 0.0000390625->0.00001953125.
# Gates/metrics advance89 m8_v87_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v85 zero drift tri+Metal.
# Still NOT photo-real; owner judges v87, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v86 look pass (2026-12-26 eighty-eighth cut C group,
# preset v84): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.935->0.940,
# cloud_lens_lit_center 0.970->0.975 amp 0.28->0.24,
# wing lo 0.91->0.92 span 0.18->0.16. Mirror:
# sea_rough_floor 1.07->1.09, sea_glitter_strength
# 0.00078125->0.000390625, wide 0.000078125->0.0000390625.
# Gates/metrics advance88 m8_v86_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v84 zero drift tri+Metal.
# Still NOT photo-real; owner judges v86, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v85 look pass (2026-12-26 eighty-seventh cut C group,
# preset v83): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.930->0.935,
# cloud_lens_lit_center 0.965->0.970 amp 0.32->0.28,
# wing lo 0.90->0.91 span 0.20->0.18. Mirror:
# sea_rough_floor 1.05->1.07, sea_glitter_strength
# 0.0015625->0.00078125, wide 0.00015625->0.000078125.
# Gates/metrics advance87 m8_v85_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v83 zero drift tri+Metal.
# Still NOT photo-real; owner judges v85, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v84 look pass (2026-12-26 eighty-sixth cut C group,
# preset v82): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.925->0.930,
# cloud_lens_lit_center 0.960->0.965 amp 0.36->0.32,
# wing lo 0.89->0.90 span 0.22->0.20. Mirror:
# sea_rough_floor 1.03->1.05, sea_glitter_strength
# 0.003125->0.0015625, wide 0.0003125->0.00015625.
# Gates/metrics advance86 m8_v84_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v82 zero drift tri+Metal.
# Still NOT photo-real; owner judges v84, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v83 look pass (2026-12-26 eighty-fifth cut C group,
# preset v81): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.920->0.925,
# cloud_lens_lit_center 0.955->0.960 amp 0.40->0.36,
# wing lo 0.88->0.89 span 0.24->0.22. Mirror:
# sea_rough_floor 1.01->1.03, sea_glitter_strength
# 0.00625->0.003125, wide 0.000625->0.0003125.
# Gates/metrics advance85 m8_v83_metrics.json (worse
# disclosed there). 0 new preset fields, 8 changed
# values, sync --preset-v81 zero drift tri+Metal.
# Still NOT photo-real; owner judges v83, 4K not
# rendered. MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED.
# v82 look pass (2026-12-26 eighty-fourth cut C group,
# preset v80): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.915->0.920,
# cloud_lens_lit_center 0.950->0.955 amp 0.44->0.40,
# wing lo 0.87->0.88 span 0.26->0.24. Mirror:
# sea_rough_floor 0.99->1.01, sea_glitter_strength
# 0.0125->0.00625, wide 0.00125->0.000625. Gates/metrics
# advance84 m8_v82_metrics.json (worse disclosed
# there). 0 new preset fields, 8 changed values, sync
# --preset-v80 zero drift tri+Metal. Still NOT
# photo-real; owner judges v82, 4K not rendered.
# MSL/WGSL text only NOT_VERIFIED, native Shader.metal
# synced as text not compiled, real GPU NOT_VERIFIED.
# v81 look pass (2026-12-26 eighty-third cut C group,
# preset v79): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.910->0.915,
# cloud_lens_lit_center 0.945->0.950 amp 0.48->0.44,
# wing lo 0.86->0.87 span 0.28->0.26. Mirror:
# sea_rough_floor 0.97->0.99, sea_glitter_strength
# 0.025->0.0125, wide 0.0025->0.00125. Gates/metrics
# advance83 m8_v81_metrics.json (worse disclosed
# there). 0 new preset fields, 8 changed values, sync
# --preset-v79 zero drift tri+Metal. Still NOT
# photo-real; owner judges v81, 4K not rendered.
# MSL/WGSL text only NOT_VERIFIED, native Shader.metal
# synced as text not compiled, real GPU NOT_VERIFIED.
# v80 look pass (2026-12-26 eighty-second cut C group,
# preset v78): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.905->0.910,
# cloud_lens_lit_center 0.940->0.945 amp 0.52->0.48,
# wing lo 0.85->0.86 span 0.30->0.28. Mirror:
# sea_rough_floor 0.95->0.97, sea_glitter_strength
# 0.05->0.025, wide 0.005->0.0025. Gates/metrics advance82
# m8_v80_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v78
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v80, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v79 look pass (2026-12-26 eighty-first cut C group,
# preset v77): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.900->0.905,
# cloud_lens_lit_center 0.935->0.940 amp 0.56->0.52,
# wing lo 0.84->0.85 span 0.32->0.30. Mirror:
# sea_rough_floor 0.93->0.95, sea_glitter_strength
# 0.10->0.05, wide 0.01->0.005. Gates/metrics advance81
# m8_v79_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v77
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v79, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v78 look pass (2026-12-26 eightieth cut C group,
# preset v76): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.895->0.900,
# cloud_lens_lit_center 0.930->0.935 amp 0.60->0.56,
# wing lo 0.83->0.84 span 0.34->0.32. Mirror:
# sea_rough_floor 0.91->0.93, sea_glitter_strength
# 0.15->0.10, wide 0.02->0.01. Gates/metrics advance80
# m8_v78_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v76
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v78, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v77 look pass (2026-12-26 seventy-ninth cut C group,
# preset v75): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.890->0.895,
# cloud_lens_lit_center 0.925->0.930 amp 0.64->0.60,
# wing lo 0.82->0.83 span 0.36->0.34. Mirror:
# sea_rough_floor 0.89->0.91, sea_glitter_strength
# 0.20->0.15, wide 0.04->0.02. Gates/metrics advance79
# m8_v77_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v75
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v77, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v76 look pass (2026-12-26 seventy-eighth cut C group,
# preset v74): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.885->0.890,
# cloud_lens_lit_center 0.920->0.925 amp 0.68->0.64,
# wing lo 0.81->0.82 span 0.38->0.36. Mirror:
# sea_rough_floor 0.87->0.89, sea_glitter_strength
# 0.25->0.20, wide 0.06->0.04. Gates/metrics advance78
# m8_v76_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v74
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v76, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v75 look pass (2026-12-26 seventy-seventh cut C group,
# preset v73): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.880->0.885,
# cloud_lens_lit_center 0.915->0.920 amp 0.72->0.68,
# wing lo 0.80->0.81 span 0.40->0.38. Mirror:
# sea_rough_floor 0.85->0.87, sea_glitter_strength
# 0.30->0.25, wide 0.08->0.06. Gates/metrics advance77
# m8_v75_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v73
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v75, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v74 look pass (2026-12-26 seventy-sixth cut C group,
# preset v72): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.875->0.880,
# cloud_lens_lit_center 0.910->0.915 amp 0.76->0.72,
# wing lo 0.79->0.80 span 0.42->0.40. Mirror:
# sea_rough_floor 0.83->0.85, sea_glitter_strength
# 0.35->0.30, wide 0.10->0.08. Gates/metrics advance76
# m8_v74_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v72
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v74, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v73 look pass (2026-12-26 seventy-fifth cut C group,
# preset v71): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.870->0.875,
# cloud_lens_lit_center 0.905->0.910 amp 0.80->0.76,
# wing lo 0.78->0.79 span 0.44->0.42. Mirror:
# sea_rough_floor 0.81->0.83, sea_glitter_strength
# 0.45->0.35, wide 0.13->0.10. Gates/metrics advance75
# m8_v73_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v71
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v73, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v72 look pass (2026-12-26 seventy-fourth cut C group,
# preset v70): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.865->0.870,
# cloud_lens_lit_center 0.900->0.905 amp 0.84->0.80,
# wing lo 0.77->0.78 span 0.46->0.44. Mirror:
# sea_rough_floor 0.79->0.81, sea_glitter_strength
# 0.55->0.45, wide 0.16->0.13. Gates/metrics advance74
# m8_v72_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v70
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v72, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v71 look pass (2026-12-26 seventy-third cut C group,
# preset v69): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.860->0.865,
# cloud_lens_lit_center 0.895->0.900 amp 0.88->0.84,
# wing lo 0.76->0.77 span 0.48->0.46. Mirror:
# sea_rough_floor 0.77->0.79, sea_glitter_strength
# 0.65->0.55, wide 0.19->0.16. Gates/metrics advance73
# m8_v71_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v69
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v71, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v70 look pass (2026-12-26 seventy-second cut C group,
# preset v68): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.855->0.860,
# cloud_lens_lit_center 0.890->0.895 amp 0.92->0.88,
# wing lo 0.75->0.76 span 0.50->0.48. Mirror:
# sea_rough_floor 0.75->0.77, sea_glitter_strength
# 0.75->0.65, wide 0.22->0.19. Gates/metrics advance72
# m8_v70_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v68
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v70, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v69 look pass (2026-12-26 seventy-first cut C group,
# preset v67): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.850->0.855,
# cloud_lens_lit_center 0.885->0.890 amp 0.96->0.92,
# wing lo 0.74->0.75 span 0.52->0.50. Mirror:
# sea_rough_floor 0.73->0.75, sea_glitter_strength
# 0.85->0.75, wide 0.25->0.22. Gates/metrics advance71
# m8_v69_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v67
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v69, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v68 look pass (2026-12-26 seventieth cut C group,
# preset v66): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.845->0.850,
# cloud_lens_lit_center 0.880->0.885 amp 1.00->0.96,
# wing lo 0.73->0.74 span 0.54->0.52. Mirror:
# sea_rough_floor 0.71->0.73, sea_glitter_strength
# 0.95->0.85, wide 0.28->0.25. Gates/metrics advance70
# m8_v68_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v66
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v68, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v67 look pass (2026-12-26 sixty-ninth cut C group,
# preset v65): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.840->0.845,
# cloud_lens_lit_center 0.875->0.880 amp 1.04->1.00,
# wing lo 0.72->0.73 span 0.56->0.54. Mirror:
# sea_rough_floor 0.69->0.71, sea_glitter_strength
# 1.05->0.95, wide 0.31->0.28. Gates/metrics advance69
# m8_v67_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v65
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v67, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v66 look pass (2026-12-26 sixty-eighth cut C group,
# preset v64): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.835->0.840,
# cloud_lens_lit_center 0.870->0.875 amp 1.08->1.04,
# wing lo 0.71->0.72 span 0.58->0.56. Mirror:
# sea_rough_floor 0.67->0.69, sea_glitter_strength
# 1.15->1.05, wide 0.34->0.31. Gates/metrics advance68
# m8_v66_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v64
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v66, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v65 look pass (2026-12-26 sixty-seventh cut C group,
# preset v63): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.830->0.835,
# cloud_lens_lit_center 0.865->0.870 amp 1.12->1.08,
# wing lo 0.70->0.71 span 0.60->0.58. Mirror:
# sea_rough_floor 0.65->0.67, sea_glitter_strength
# 1.25->1.15, wide 0.37->0.34. Gates/metrics advance67
# m8_v65_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v63
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v65, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v64 look pass (2026-12-26 sixty-sixth cut C group,
# preset v62): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.825->0.830,
# cloud_lens_lit_center 0.860->0.865 amp 1.16->1.12,
# wing lo 0.69->0.70 span 0.62->0.60. Mirror:
# sea_rough_floor 0.63->0.65, sea_glitter_strength
# 1.35->1.25, wide 0.40->0.37. Gates/metrics advance66
# m8_v64_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v62
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v64, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v63 look pass (2026-12-26 sixty-fifth cut C group,
# preset v61): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.820->0.825,
# cloud_lens_lit_center 0.855->0.860 amp 1.20->1.16,
# wing lo 0.68->0.69 span 0.64->0.62. Mirror:
# sea_rough_floor 0.61->0.63, sea_glitter_strength
# 1.45->1.35, wide 0.43->0.40. Gates/metrics advance65
# m8_v63_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v61
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v63, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v62 look pass (2026-12-26 sixty-fourth cut C group,
# preset v60): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.815->0.820,
# cloud_lens_lit_center 0.850->0.855 amp 1.24->1.20,
# wing lo 0.67->0.68 span 0.66->0.64. Mirror:
# sea_rough_floor 0.59->0.61, sea_glitter_strength
# 1.55->1.45, wide 0.46->0.43. Gates/metrics advance64
# m8_v62_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v60
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v62, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v61 look pass (2026-12-26 sixty-third cut C group,
# preset v59): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.810->0.815,
# cloud_lens_lit_center 0.845->0.850 amp 1.28->1.24,
# wing lo 0.66->0.67 span 0.68->0.66. Mirror:
# sea_rough_floor 0.57->0.59, sea_glitter_strength
# 1.65->1.55, wide 0.49->0.46. Gates/metrics advance63
# m8_v61_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v59
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v61, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v60 look pass (2026-12-26 sixty-second cut C group,
# preset v58): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.805->0.810,
# cloud_lens_lit_center 0.840->0.845 amp 1.32->1.28,
# wing lo 0.65->0.66 span 0.70->0.68. Mirror:
# sea_rough_floor 0.55->0.57, sea_glitter_strength
# 1.75->1.65, wide 0.52->0.49. Gates/metrics advance62
# m8_v60_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v58
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v60, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v59 look pass (2026-12-26 sixty-first cut C group,
# preset v57): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.800->0.805,
# cloud_lens_lit_center 0.835->0.840 amp 1.36->1.32,
# wing lo 0.64->0.65 span 0.72->0.70. Mirror:
# sea_rough_floor 0.53->0.55, sea_glitter_strength
# 1.85->1.75, wide 0.55->0.52. Gates/metrics advance61
# m8_v59_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v57
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v59, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v58 look pass (2026-12-26 sixtieth cut C group,
# preset v56): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.795->0.800,
# cloud_lens_lit_center 0.830->0.835 amp 1.40->1.36,
# wing lo 0.63->0.64 span 0.74->0.72. Mirror:
# sea_rough_floor 0.51->0.53, sea_glitter_strength
# 1.95->1.85, wide 0.58->0.55. Gates/metrics advance60
# m8_v58_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v56
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v58, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v57 look pass (2026-12-26 fifty-ninth cut C group,
# preset v55): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.790->0.795,
# cloud_lens_lit_center 0.825->0.830 amp 1.44->1.40,
# wing lo 0.62->0.63 span 0.76->0.74. Mirror:
# sea_rough_floor 0.49->0.51, sea_glitter_strength
# 2.05->1.95, wide 0.61->0.58. Gates/metrics advance59
# m8_v57_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v55
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v57, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v56 look pass (2026-12-26 fifty-eighth cut C group,
# preset v54): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.785->0.790,
# cloud_lens_lit_center 0.820->0.825 amp 1.48->1.44,
# wing lo 0.61->0.62 span 0.78->0.76. Mirror:
# sea_rough_floor 0.47->0.49, sea_glitter_strength
# 2.15->2.05, wide 0.64->0.61. Gates/metrics advance58
# m8_v56_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v54
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v56, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v55 look pass (2026-12-26 fifty-seventh cut C group,
# preset v53): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.780->0.785,
# cloud_lens_lit_center 0.815->0.820 amp 1.52->1.48,
# wing lo 0.60->0.61 span 0.80->0.78. Mirror:
# sea_rough_floor 0.45->0.47, sea_glitter_strength
# 2.25->2.15, wide 0.67->0.64. Gates/metrics advance57
# m8_v55_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v53
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v55, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v54 look pass (2026-12-26 fifty-sixth cut C group,
# preset v52): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.775->0.780,
# cloud_lens_lit_center 0.810->0.815 amp 1.56->1.52,
# wing lo 0.59->0.60 span 0.82->0.80. Mirror:
# sea_rough_floor 0.43->0.45, sea_glitter_strength
# 2.35->2.25, wide 0.70->0.67. Gates/metrics advance56
# m8_v54_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v52
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v54, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v53 look pass (2026-12-26 fifty-fifth cut C group,
# preset v51): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.770->0.775,
# cloud_lens_lit_center 0.805->0.810 amp 1.60->1.56,
# wing lo 0.58->0.59 span 0.84->0.82. Mirror:
# sea_rough_floor 0.41->0.43, sea_glitter_strength
# 2.45->2.35, wide 0.73->0.70. Gates/metrics advance55
# m8_v53_metrics.json (worse disclosed there). 0 new
# preset fields, 8 changed values, sync --preset-v51
# zero drift tri+Metal. Still NOT photo-real; owner
# judges v53, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# v52 look pass (2026-12-26 fifty-fourth cut B group,
# preset v50): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.765->0.770,
# cloud_lens_lit_center 0.800->0.805 amp 1.64->1.60,
# wing lo 0.57->0.58 span 0.86->0.84 (UL pale
# 5.95->5.94, bright>185 2.02->2.01, lens 0.26 held,
# ll210 0.463->0.456, whitehole 8px held; fringe
# fragments remain). Mirror: sea_rough_floor
# 0.39->0.41, sea_glitter_strength 2.55->2.45, wide
# 0.76->0.73 (nearshore bright>=230 4.127->3.776,
# >=210 7.567->7.400, central >=230 4.183->3.792,
# central dark 12.04 held; mirror slabs still
# visible). Trials t1 FINAL, t2 half-step REJECTED
# (pale 5.96 worse, fringe gains smaller, ns230
# 3.964). Gates (1080 Vulkan llvmpipe vs v51): cream
# 6.41->6.42 worse disclosed (<=12), lavender 0.0
# (<0.5), gradient 3.565->3.560 worse disclosed
# (>=2.4), teal 0.0/0.0 (<1), dark central 12.04
# held (<=15); cloud-top dark<90 9.69->9.71 worse
# disclosed, cr-edge/base-edge/centre-band held.
# 0 new preset fields, 8 changed values, sync
# --preset-v50 zero drift tri+Metal. Still NOT
# photo-real; owner judges v52, 4K not rendered.
# MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real
# GPU NOT_VERIFIED. Metrics advance54
# m8_v52_metrics.json.
# v51 look pass (2026-12-26 fifty-third cut B group,
# preset v49): bright fringe + mirror press, band held
# at span 1.24. Fringe: cloud_thin_center 0.760->0.765,
# cloud_lens_lit_center 0.795->0.800 amp 1.68->1.64,
# wing lo 0.56->0.57 span 0.88->0.86 (UL pale
# 5.96->5.95, lens 0.27->0.26, ll210 0.469->0.463,
# whitehole 8px held; fringe fragments remain).
# Mirror: sea_rough_floor 0.37->0.39,
# sea_glitter_strength 2.65->2.55, wide 0.79->0.76
# (nearshore bright>=230 4.386->4.127, >=210
# 7.685->7.567, central >=230 4.477->4.183, central
# dark 12.05->12.04; mirror slabs still visible).
# Trials base/t1..t4 (t1 FINAL; t2 band span 1.26
# REJECTED no band gain 1.09 held; t3 half-step fringe
# REJECTED gains negligible pale/lens/ll held; t4
# half-step+span REJECTED cr-edge within3 worse).
# Gates (1080 Vulkan llvmpipe vs v50): cream
# 6.40->6.41 worse disclosed (<=12), lavender 0.0
# (<0.5), gradient 3.572->3.565 worse disclosed
# (>=2.4), teal 0.0/0.0 (<1), dark central
# 12.05->12.04 (<=15); cloud-top dark<90 9.66->9.69
# and cr-edge within3 62.07->62.61 worse disclosed,
# centre-band 1.09 held, base-edge held. 0 new preset
# fields, 8 changed values, sync --preset-v49 zero
# drift tri+Metal. Still NOT photo-real; owner judges
# v51, 4K not rendered. MSL/WGSL text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance53 m8_v51_metrics.json.
# v50 look pass (2026-12-26 fifty-second cut D group,
# preset v48): centre suspended detached band +
# bright fringe + mirror press, small steps only.
# Band: cloud_base_mod_span 1.20->1.24 (t1
# base_mod_freq_x 0.004->0.005 REJECTED: noise
# reshuffle pale 6.00->7.51, lens 0.29->1.22,
# topdark 9.61->10.34 despite band 1.09->0.78;
# t2 base_mod_amp 0.26->0.28 REJECTED: cr-edge
# within3 62.93->70.69% much straighter, same
# criterion as v49 t3-t5; t4 span 1.28 no gain
# over t3; t3 FINAL). Band dark<120 1.09 held,
# centre-band mean held, cr-edge within3
# 62.93->62.07%, std 6.68->6.69, base-edge
# within3 32.12->33.27% worse disclosed, cloud-top
# dark<90 9.61->9.66 worse disclosed; suspended
# band still hangs centre-frame. Fringe:
# cloud_thin_center 0.755->0.760,
# cloud_lens_lit_center 0.79->0.795 amp
# 1.72->1.68, wing lo 0.55->0.56 span 0.90->0.88
# (UL pale 6.00->5.96, bright>185 2.03->2.02,
# lens 0.29->0.27, ll210 0.474->0.469, whitehole
# 8px held; fringe fragments remain). Mirror:
# sea_rough_floor 0.35->0.37, sea_glitter_strength
# 2.75->2.65, wide 0.82->0.79 (nearshore
# bright>=230 4.587->4.386, >=210 7.714->7.685,
# central >=230 4.706->4.477; mirror slabs still
# visible). Gates (1080 Vulkan llvmpipe vs v49):
# cream 6.38->6.40 (<=12), lavender 0.0 (<0.5),
# gradient 3.575->3.572 worse disclosed (>=2.4),
# teal 0.0/0.0 (<1), dark central 12.05 held
# (<=15). Trials base/t1..t4 (t3 FINAL). 0 new
# preset fields, 9 changed values, sync
# --preset-v48 zero drift tri+Metal. Still NOT
# photo-real; owner judges v50, 4K not rendered.
# MSL/WGSL text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real
# GPU NOT_VERIFIED. Metrics advance52
# m8_v50_metrics.json.
# v49 look pass (2026-12-26 fifty-first cut M8 part,
# preset v47): bright fringe fragments + mirror press
# only, cloud-base modulation HELD at v48 (trials t1/t2
# base centre down/amp up worsened topdark/band; t3-t5
# centre up improved topdark 9.51->9.12/band 1.09->1.06
# but cr-edge within3 62.93->70.69% much straighter,
# REJECTED on the same criterion as v48 t2). Fringe:
# cloud_thin_center 0.745->0.755, cloud_lens_lit_center
# 0.78->0.79 amp 1.80->1.72, wing lo 0.54->0.55 span
# 0.92->0.90. Mirror: sea_rough_floor 0.33->0.35,
# sea_glitter_strength 2.9->2.75, wide 0.86->0.82.
# Gates (1080 Vulkan llvmpipe vs v48): cream 6.38 held
# (<=12), lavender 0.0 (<0.5), gradient 3.584->3.575
# worse disclosed (>=2.4), teal 0.0/0.0 (<1), dark
# central 12.05 held (<=15). Diag: UL pale 6.05->6.00,
# bright>185 2.06->2.03, lens 0.31->0.29, ll210
# 0.490->0.474, nearshore bright>=230 4.760->4.587,
# >=210 7.740->7.714, central >=210 8.230->8.169;
# cloud-top dark<90 9.51->9.61 worse disclosed;
# centre-band/cr-edge/base-edge held exact. Detached
# centre band, right dark block, dark slab/towers,
# bright fringe fragments and mirror slabs remain.
# Trials base/t1..t6 (t6 FINAL). 0 new preset fields,
# 8 changed values, sync --preset-v47 zero drift
# tri+Metal. Still NOT photo-real; owner judges v49,
# 4K not rendered. MSL/WGSL text only NOT_VERIFIED,
# native Shader.metal synced as text not compiled,
# real GPU NOT_VERIFIED. Metrics advance51
# m8_v49_metrics.json.
# v48 look pass (2026-12-26 fiftieth cut M8 part,
# preset v46): (1) centre suspended detached dark
# band -- base heightfield spatial modulation
# strengthened: cloud_base_mod_span 1.10->1.20,
# cloud_base_mod_center 0.62->0.66, amp 0.22->0.26
# (band lifted/thinned unevenly; t2 stronger
# centre 0.67 amp 0.28 REJECTED: cr-edge within3
# 70.43% worse than v47, gradient 3.565, pale
# 6.27, lens 0.38 despite topdark 8.51). cr-edge
# std 6.45->6.68, within3 69.17->62.93%, cols
# 133->116, centre-band dark<120 1.26->1.09%,
# cloud-top dark<90 11.99->9.51%, UR dark<90
# 23.04->18.39%, UR mean 108.59->111.92; base-edge
# within3 30.66->32.12% worse disclosed; a thinner
# detached strip still hangs centre-frame, right
# detached blob and dark slab/towers unreadable
# remain. (2) bright fringe fragments:
# cloud_thin_center 0.73->0.745, cloud_lens_lit_
# center 0.765->0.78 amp 1.90->1.80, wing lo
# 0.51->0.54 span 0.98->0.92 (mean-preserving).
# bright>185 2.11->2.06%, lens frac>190 0.34->
# 0.31%, whitehole235 9->8px, ll bright>210
# 0.521->0.490%; UL pale 5.85->6.05% worse
# disclosed; bright fringe fragments remain.
# (3) mirror press: sea_rough_floor 0.31->0.33,
# sea_glitter_strength 3.1->2.9, wide 0.92->0.86:
# nearshore bright>=230 4.891->4.760%, >=210
# 7.747->7.740%, central bright>=210 8.252->
# 8.230%, central dark 12.05 held; mirror slabs
# still visible. Cream 6.47->6.38%, lavender 0.0
# held, gradient 3.593->3.584 worse disclosed,
# teal 0/0 held, bluespot400 0px held. Gates
# (1080 Vulkan llvmpipe vs v47): cream 6.38
# (<=12), lavender 0.0 (<0.5), gradient 3.584
# (>=2.4), teal 0.0/0.0 (<1), dark central 12.05
# (<=15). Trials base/t1/t2 (t1 FINAL). 0 new
# preset fields, 11 changed values, sync
# --preset-v46 zero drift tri+Metal.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslang pass not rendered.
# Still NOT photo-real; owner judges v48, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as
# text not compiled, real GPU NOT_VERIFIED.
# Metrics advance50 m8_v48_metrics.json.
# v47 look pass (2026-12-26 forty-ninth cut M8 part,
# preset v45): (1) centre-right detached cloud-base
# dark band / base heightfield SPATIAL MODULATION --
# NEW base_mod_n=fbm(p.x*0.004,173,p.z*0.0004)
# (z-elongated so the ray path does not average it
# out, unlike base_n/base_frag), base_mod=0.45+1.10*
# base_mod_n scales the existing base_n/base_frag
# heightfield terms, plus biased offset (base_mod_n
# -0.62)*0.22 lifting the base unevenly above the
# slab-bottom clip plane (t1 unbiased (mod-0.50)*0.14
# offset-only REJECTED: cr-edge within3 91.28% worse,
# pale 6.08; t5 gentler 0.50+1.00/centre 0.60 amp
# 0.20 REJECTED: gradient only +0.013 vs t4, band
# worse). Centre-right edge (cols700-1499 last<120)
# std 2.15->6.45, within3 90.79->69.17%, base-edge
# within3 42.96->30.66%, cloud-top dark<90 18.48->
# 11.99%, UR dark<90 31.30->23.04%, UR mean 103.49->
# 108.59 -- detached band broken into undulating
# segments, plate bottom lifted/wavy, plate still a
# dark slab up top, towers still unreadable, segment
# bottoms still locally flat. (2) left-lower fringe:
# cloud_thin_center 0.72->0.73, cloud_lens_lit_center
# 0.75->0.765 amp 2.00->1.90, wing lo 0.48->0.51
# span 1.04->0.98 (mean-preserving). UL pale 5.96->
# 5.85%, bright>185 2.94->2.11%, lens frac>190
# 0.61->0.34%, whitehole235 10->9px, ll bright>210
# 0.578->0.521%; bright fringe remains. (3) mirror
# press: sea_rough_floor 0.29->0.31, sea_glitter_
# strength 3.3->3.1, wide 1.00->0.92: nearshore
# bright>=230 4.931->4.891%, bright>=210 7.72->7.75%
# slightly worse disclosed, central dark 12.05 held;
# mirror slabs still visible. Cream 6.79->6.47%,
# lavender 0.0% held, gradient 3.709->3.593 worse
# disclosed, bluespot400 0px held. Gates (1080 Vulkan
# llvmpipe vs v46): cream 6.47 (<=12), lavender 0.0
# (<0.5), gradient 3.593 (>=2.4), teal 0.0/0.0 (<1),
# dark central 12.05 (<=15). Trials base+t1/t2/t4/t5
# (t4 FINAL). 6 new preset fields, 8 changed values,
# sync --preset-v45 zero drift tri+Metal.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslang pass not rendered. Still
# NOT photo-real; owner judges v47, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance49 m8_v47_metrics.json.
# v46 look pass (2026-12-26 forty-eighth cut M8 part,
# preset v44): (1) cloud-base near-straight dark band
# / base heightfield undulation -- cloud_base_n_amp
# 0.10->0.16, cloud_base_frag_amp 0.09->0.13, freqs
# held (lowering base_n freq 0.006->0.0045 + frag
# freq_x 0.030->0.024 REJECTED t1/t2: UL pale
# 6.94/6.55%, gradient 3.724/3.693); NEW
# cloud_base_flat_lo/hi -0.035/0.05 widening the
# base_flat smoothstep gate from -0.01/0.025.
# Cloud-top dark<90 19.20->18.48%, UR dark<90
# 32.29->31.30%, UR mean 102.92->103.49, base-edge
# last-dark<120 row std 11.95 held, within-3px
# 43.41->42.96% -- detached base strip still
# near-straight, plate still dark slab, towers
# still unreadable. (2) UL/left-lower bright fringe:
# cloud_thin_center 0.71->0.72, cloud_lens_lit_center
# 0.735->0.75 amp 2.15->2.00, wing lo 0.45->0.48
# span 1.10->1.04. UL pale 6.00->5.96%, bright>185
# 3.22->2.94%, lens frac>190 0.77->0.61%,
# whitehole235 12->10px; bright fringe remains.
# (3) mirror press: sea_rough_floor 0.27->0.29,
# sea_glitter_strength 3.6->3.3, wide 1.10->1.00:
# nearshore bright>=230 4.998->4.931%, bright>=210
# 7.73->7.72%, central dark 12.05 held; mirror
# slabs still visible. Cream 6.88->6.79%, lavender
# 0.0% held, gradient 3.765->3.709 worse disclosed,
# bluespot400 0px held. Gates (1080 Vulkan llvmpipe
# vs v45): cream 6.79 (<=12), lavender 0.0 (<0.5),
# gradient 3.709 (>=2.4), teal 0.0/0.0 (<1), dark
# central 12.05 (<=15). Trials base+t1/t2/t2b/t4
# (t4 FINAL). 2 new preset fields, 10 changed
# values, sync --preset-v44 zero drift tri+Metal.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslang pass not rendered. Still
# NOT photo-real; owner judges v46, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance48 m8_v46_metrics.json.
# v45 look pass (2026-12-26 forty-seventh cut M8 part,
# preset v43): (1) right cloud-plate slab structure --
# cloud-base undulation cloud_base_n_amp 0.07->0.10,
# cloud_base_frag_amp 0.07->0.09; tower flank carve
# cloud_tower_flank_center 0.42->0.40, amp 1.38->1.52.
# Cloud-top dark<90 19.29->19.20%, UR dark<90
# 32.42->32.29%, UR mean 102.85->102.92 -- plate
# marginally less dark, still a dark slab, towers
# still unreadable. (2) UL/left-lower bright fringe:
# cloud_thin_center 0.70->0.71, cloud_lens_lit_center
# 0.72->0.735 amp 2.30->2.15, wing lo 0.42->0.45 span
# 1.16->1.10. UL pale 6.03->6.00%, bright>185
# 3.35->3.22%, lens frac>190 0.91->0.77%,
# whitehole235 15->12px; bright fringe remains.
# (3) mirror press: sea_rough_floor 0.25->0.27,
# sea_glitter_strength 3.9->3.6, wide 1.20->1.10:
# nearshore bright>=230 5.005->4.998%, bright>=210
# 7.71->7.73% slightly worse disclosed, central dark
# 12.05 held; mirror slabs still visible. Cream
# 6.90->6.88%, lavender 0.0% held, gradient
# 3.790->3.765 slightly worse disclosed, bluespot400
# 0px held. Gates (1080 Vulkan llvmpipe vs v44):
# cream 6.88 (<=12), lavender 0.0 (<0.5), gradient
# 3.765 (>=2.4), teal 0.0/0.0 (<1), dark central
# 12.05 (<=15). Trials base+t1-t3 (t3 FINAL).
# 0 new preset fields, 12 changed values, sync
# --preset-v43 zero drift tri+Metal. glslangValidator
# vert+frag + spirv-val pass, OpenGL vert+frag
# glslang pass not rendered. Still NOT photo-real;
# owner judges v45, 4K not rendered. MSL/WGSL
# generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance47 m8_v45_metrics.json.
# v44 look pass (2026-12-26 forty-sixth cut M8 part,
# preset v42): (1) right cloud-plate dark slab / tower
# readability -- tower freq_y increase REJECTED by
# evidence (t1 0.00135 white holes lum>235 rows0-359
# 575px, t6 0.00125 32px vs v43 9px; freq_y held
# 0.0012); instead tower structure + tower-top
# lighting: cloud_tower_amp 1.05->1.15,
# cloud_tower_flank_amp 1.20->1.38, cloud_top_lit_amp
# 0.44->0.54, cloud_ao_floor 0.56->0.60. Cloud-top
# dark<90 20.09->19.29%, UR dark<90 33.47->32.42%,
# UR mean lum 102.49->102.85 -- plate less dark but
# still a dark slab, towers still unreadable.
# (2) UL bright broken cloud edge: cloud_thin_center
# 0.69->0.70, amp 1.95->2.00; cloud_lens_lit_center
# 0.705->0.72, amp 2.50->2.30; wing contrast softer
# mean-preserving cloud_wing_lo 0.38->0.42, span
# 1.24->1.16. UL pale 6.02->6.03% slightly worse
# disclosed, bright>185 3.42->3.35%, lens frac>190
# 1.1->0.9%; bright broken fringe remains.
# (3) mirror press: sea_rough_floor 0.23->0.25,
# sea_glitter_strength 4.4->3.9, wide 1.35->1.20:
# nearshore bright>=230 5.062->5.005%, bright>=210
# 7.77->7.71%, central dark<110 12.05 held; mirror
# slabs between rocks still visible. Cream
# 6.94->6.90%, lavender 0.0% held, gradient
# 3.820->3.790 slightly worse disclosed, bluespot400
# 0px held, white-hole 9->15px worse disclosed.
# Gates (1080 Vulkan llvmpipe vs v43): cream 6.90
# (<=12), lavender 0.0 (<0.5), gradient 3.790
# (>=2.4), teal 0.0/0.0 (<1), dark central 12.05
# (<=15). Trials base+t1-t11 (t10 FINAL; t11 top
# ambient lift 0.75->0.90 whitehole 18 rejected).
# 0 new preset fields, 13 changed values, sync
# --preset-v42 zero drift tri+Metal. glslangValidator
# vert+frag + spirv-val pass, OpenGL vert+frag
# glslang pass not rendered. Still NOT photo-real;
# owner judges v44, 4K not rendered. MSL/WGSL
# generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance46 m8_v44_metrics.json.
# v43 look pass (2026-12-26 forty-fifth cut M8 part,
# preset v41): (1) tower-density vertical structure
# -- tower/cheap_tower noise was xz-only (constant
# 43.0 in y), i.e. the tower column was extruded
# vertically into the dark plate slab (same root
# cause as the v42 wing fin); NEW
# cloud_tower_freq_y 0.0012: tower=fbm(vec3(
# p.x*0.0019, p.y*0.0012+43.0, p.z*0.0019),2),
# cheap_tower same. Cloud-top dark<90
# 23.39->20.09%, UR dark<90 36.54->33.47%, UL pale
# 7.25->6.02%, bright>185 5.60->3.42%, lens
# frac>190 5.5->1.1%, p90 180.6->171.5 -- smooth
# pale fin no longer distinct (bright broken fringe
# remains), plate still a dark slab on the right,
# towers still unreadable as cumulus towers.
# Rejected: t1 tower freq_y 0.0016 pale 6.03/dark
# 20.07 but blown white holes rows0-359 lum>235
# 1638px (v42 6px), t2 freq_y 0.0009 pale
# 6.84/dark 21.55, t3 wing freq_y 0.034->0.052
# pale 6.84->7.07 reverted (wing freq_y held
# 0.034). (2) wing contrast mean-preserving softer:
# cloud_wing_lo 0.30->0.38, cloud_wing_span
# 1.40->1.24 (near-neutral alone pale 6.04->6.05);
# cloud_thin_center 0.675->0.69, amp 1.88->1.95
# (pale 6.05->5.92, dark<90 20.38->20.83);
# cloud_ao_floor 0.53->0.56 callback (dark<90
# 20.83->20.09, pale 5.92->6.02). (3) mirror press:
# sea_rough_floor 0.21->0.23, sea_glitter_strength
# 5.0->4.4, sea_glitter_wide_strength 1.55->1.35:
# nearshore bright>=230 5.144->5.062%, bright>=210
# 7.96->7.77%, flat 0.33 held, central dark<110
# 12.03->12.05% slightly worse disclosed, teal-grey
# near 0.38->0.37/central 2.13->2.12; mirror slabs
# between rocks still visible. Cream 7.36->6.94%,
# lavender 0.0% held, gradient 3.816->3.820,
# bluespot400 0px held, white-hole lum>235
# rows0-359 9px (v42 6px). Gates (1080 Vulkan
# llvmpipe vs v42): cream 6.94 (<=12), lavender 0.0
# (<0.5), gradient 3.820 (>=2.4), teal 0.0/0.0
# (<1), dark central 12.05 (<=15). Trials
# base+t1-t7 (t7 FINAL). 1 new preset field, 8
# changed values, sync --preset-v41 zero drift
# tri+Metal. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslang pass not rendered.
# Still NOT photo-real; owner judges v43, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance45 m8_v43_metrics.json.
# v42 look pass (2026-12-26 forty-fourth cut M8 part,
# preset v40): (1) pale-wing fin de-extrusion -- wing_n
# was x/z-only noise (constant 163.0 in y), i.e. the
# density contrast was extruded vertically into a fin
# sheet; NEW cloud_wing_freq_y 0.034: wing_n=fbm(vec3(
# p.x*0.052, p.y*0.034+163.0, p.z*0.006),2); plus
# cloud_thin_center 0.66->0.675, amp 1.80->1.88. UL
# pale 7.62->7.25%, bright>185 5.87->5.60%, lens
# frac>190 5.7->5.5%, p90 181.7->180.6 -- fin dimmer/
# more broken, still plainly visible. Rejected: t1
# stronger/finer wing contrast (lo 0.12 span 1.75
# freq_x 0.078) pale 8.17/lens 6.7, t2 softer contrast
# (0.55+0.90n) pale 7.62 held but lens 6.0/UR dark
# 38.05, t3 freq_y 0.020 pale 7.41, t4 freq_y 0.034
# pale 7.13 but cloud-top dark<90 25.17, t5 freq_y
# 0.027 pale 7.53/dark 25.32 (non-monotonic pattern),
# t7 thin 0.69/1.95 pale 7.01 but dark 24.75/UR 38.23.
# (2) cloud-plate dark callback: cloud_ao_floor
# 0.46->0.53, cloud_top_lit_amp 0.34->0.44: cloud-top
# dark<90 24.62->23.39%, UR dark<90 37.48->36.54%,
# cloud-top mean lum 116.27->116.56; plate still a
# dark slab, towers unreadable. (3) mirror press:
# sea_rough_floor 0.18->0.21, sea_glitter_strength
# 6.4->5.0, sea_glitter_wide_strength 1.9->1.55:
# nearshore bright>=230 5.203->5.144%, bright>=210
# 8.33->7.96%, flat 0.33 held, central dark<110
# 12.03% held, teal-grey near 0.38/central 2.13 held;
# mirror slabs between rocks still visible. Cream
# 7.51->7.36%, lavender 0.0% held, gradient
# 3.788->3.816, bluespot400 0px held. Gates (1080
# Vulkan llvmpipe vs v41): cream 7.36 (<=12),
# lavender 0.0 (<0.5), gradient 3.816 (>=2.4), teal
# 0.0/0.0 (<1), dark central 12.03 (<=15). Trials
# base+t1-t8 (t8 FINAL). 1 new preset field, 7 changed
# values, sync --preset-v40 zero drift tri+Metal.
# glslangValidator vert+frag + spirv-val pass, OpenGL
# vert+frag glslang pass not rendered. Still NOT
# photo-real; owner judges v42, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance44 m8_v42_metrics.json.
# v41 look pass (2026-12-26 forty-third cut M8 part,
# preset v39): (1) pale-wing density-field
# restructure -- NEW thin-sheet density contrast in
# cloud_density (full path only): wing_band=
# smoothstep(-0.05,0.08,dens)*(1-smoothstep(0.30,
# 0.58,dens)), wing_n=fbm(vec3(p.x*0.052,163,p.z*
# 0.006),2), dens*=mix(1.0,0.30+1.40*wing_n,
# wing_band*(1-smoothstep(0.35,0.70,hf))) -- the
# sheet is clumped/gapped in the density field
# itself, not only lit modulation; cloud_thin_center
# 0.615->0.66, amp 1.58->1.80. UL pale 7.49->7.62%
# slightly worse disclosed (carved sky gaps count
# pale), bright>185 5.87% held, lens frac>190 5.7%
# held, p90 181.7 held -- wing shape still plainly
# visible. Rejected: t1 carve-biased dens add pale
# 9.24, t2 fill-biased UR dark<90 49.88, t5 lens_lit
# carve cloud-top dark<90 27.7, t6 cloud_top_w lit
# gate pale 8.08/dark 26.49, t7 low-freq wing
# contrast pale 8.84/dark 26.77, t9/t10 haze-mix/
# top-lift dark 18.68-19.19 but pale 7.99-8.22,
# t12 ao_floor 0.48 pale 7.72/dark 24.0 (t11 kept).
# (2) cloud-top dark callback: cloud_ao_floor
# 0.38->0.46, cloud_top_ambient_lift 0.55->0.75,
# cloud_haze_color (0.410,0.408,0.412)->(0.395,
# 0.395,0.398): cloud-top dark<90 24.97->24.62%,
# UR dark<90 38.07->37.48%, cloud-top mean lum
# 116.27 held. (3) between-rocks mirror press:
# sea_rough_floor 0.17->0.18, sea_glitter_strength
# 7.6->6.4, sea_glitter_wide_strength 2.3->1.9:
# nearshore bright>=230 5.389->5.203%, bright>=210
# 8.93->8.33%, flat 0.33 held, central dark<110
# 12.02->12.03%, teal-grey near 0.38/central 2.13
# held; mirror slabs between rocks still visible.
# Cream 7.58->7.51%, lavender 0.0% held, gradient
# 3.662->3.788, bluespot400 0px held. Gates (1080
# Vulkan llvmpipe vs v40): cream 7.51 (<=12),
# lavender 0.0 (<0.5), gradient 3.788 (>=2.4), teal
# 0.0/0.0 (<1), dark central 12.03 (<=15). Trials
# base+t1-t12 (t11 FINAL). 10 new preset fields, 8
# changed values, sync --preset-v39 zero drift
# tri+Metal. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslang pass not rendered.
# Still NOT photo-real; owner judges v41, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance43 m8_v41_metrics.json.
# v40 look pass (2026-12-26 forty-second cut M8 part,
# preset v38): (1) deep-blue spot artifact killed --
# lit=max(lit,vec3(0.0)) clamp after cloud_temp_tint
# in march_clouds: stacked thin/lens/mottle lit
# multipliers could go negative, red/blue checker
# speckle at x861-880 y191-239; blue-spot px rows0-400
# (B>R+15,B>G+5) 152->0. t1/t2 warm cirrus_shadow/
# cloud_base_cool_tint/cloud_ambient_base edits made
# it worse (562/168) and were reverted. (2) pale wing
# further fragmentation: cloud_thin_freq 0.026->0.028,
# center 0.60->0.615, amp 1.50->1.58; cloud_lens_lit
# freq_x 0.045->0.048, center 0.69->0.705, amp
# 2.40->2.50: UL pale 8.21->7.49%, bright>185
# 6.27->5.87%, lens frac>190 6.1->5.7%, p90
# 182.7->181.7 -- wing more broken, still visible.
# (3) dark wave band mirror press: sea_rough_floor
# 0.15->0.17, sea_glitter_strength 8.5->7.6,
# sea_glitter_wide_strength 2.6->2.3: nearshore
# bright>=230 5.544->5.389%, bright>=210 9.39->8.93%,
# flat 0.33 held, central dark<110 12.02% held,
# teal-grey near 0.38/central 2.13 held; mirror slabs
# between rocks still visible. Cream 7.64->7.58%,
# lavender 0.03->0.0%, gradient 3.683->3.662 slightly
# worse disclosed, cloud-top dark<90 22.98->24.97%
# and UR dark<90 35.55->38.07% worse disclosed.
# Gates (1080 Vulkan llvmpipe vs v39): cream 7.58
# (<=12), lavender 0.0 (<0.5), gradient 3.662
# (>=2.4), teal 0.0/0.0 (<1), dark central 12.02
# (<=15). Trials t1-t6 (t5 FINAL, t6 softer centres
# rejected). 0 new preset fields, 9 changed values
# + 1 clamp code line, sync --preset-v38 zero drift
# tri+Metal. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslang pass not rendered.
# Still NOT photo-real; owner judges v40, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance42 m8_v40_metrics.json.
# v39 look pass (2026-12-26 forty-first cut M8 part,
# preset v37): (1) UL pale thin wing carve --
# cloud_thin_center 0.52->0.60, cloud_thin_amp 1.15->
# 1.50, cloud_thin_freq 0.02->0.026: thin-sheet lit
# texture carve-biased finer, UL pale 9.56->8.21%,
# bright>185 6.76->6.27%, lens frac>190 6.4->6.1%,
# p90 184.1->182.7 -- wing dimmer/more broken, still
# plainly visible, NOT gone. (2) lavender press-back
# 0.37->0.03%: sky_zenith (0.215,0.205,0.280)->
# (0.222,0.208,0.258), cloud_ambient_top (0.375,
# 0.360,0.375)->(0.382,0.362,0.366), cloud_haze_color
# (0.40,0.405,0.42)->(0.410,0.408,0.412). Cream
# 7.21->7.64% worse disclosed (sky 3.78->4.08, sea
# 1.78->1.92), gradient 3.645->3.683. (3) dark
# wave-face band: sea_face_lum_floor 0.27->0.285,
# sea_rough_floor 0.13->0.15; central dark<110
# 12.40->12.02%, teal-grey near 0.83->0.38%, central
# 2.43->2.13%, flat 0.33 held (t1/t2 floor 0.30
# flat 0.56 mirror worse, rejected t3). Dark band +
# mirror slabs between rocks still visible. Gates
# (1080 Vulkan llvmpipe vs v38): cream 7.64 (<=12),
# lavender 0.03 (<0.5), gradient 3.683 (>=2.4), teal
# 0.0/0.0 (<1), dark central 12.02 (<=15). Trials
# t1-t4 (t4 FINAL). 0 new preset fields, 13 changed
# values, sync --preset-v37 zero drift tri+Metal.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslang pass not rendered. Still
# NOT photo-real; owner judges v39, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real
# GPU NOT_VERIFIED. Metrics advance41
# m8_v39_metrics.json.
# v38 look pass (2026-12-26 fortieth cut M8 part,
# preset v36): (1) cloud-plate dark rollback --
# cloud_ao_floor 0.18->0.38 (ambient*(0.38+0.62*ao),
# dense-selective: thin lens ao~high barely moves,
# dense plate lifts), cloud_base_dark_factor 0.62->
# 0.70, cloud_ambient_top (0.365,0.355,0.385)->
# (0.375,0.360,0.375), cloud_haze_color (0.39,0.405,
# 0.43)->(0.40,0.405,0.42). Cloud-top dark<90
# 30.08->22.16% (v36-preview 22.71, rollback done),
# UR dark<90 45.23->34.76%, mean lum 117.25->117.59.
# Rejected: t1 lens_lit centre 0.57+cheap centre
# 0.36 (dark<90 21.95 but lens frac>190 10.0).
# (2) almond left-edge further fragmentation,
# carve-biased finer x-fast/z-slow frag: shape_frag
# freq_x 0.024->0.042 centre 0.50->0.54 amp 0.10->
# 0.14, lens freq_x 0.028->0.036 centre 0.52->0.55
# amp 0.90->1.10, base_frag centre 0.50->0.52 amp
# 0.05->0.07, lens_lit freq_x 0.035->0.045 centre
# 0.62->0.69 amp 1.90->2.40. Rejected: t4 fill-
# biased frag (frac>190 10.6), t5 carve centres
# 0.58/0.58 (frac 4.9 but lavender 0.66 FAIL), t7
# lens_lit 0.66/2.40 alone (lavender 0.59 FAIL,
# recovered t9 by warm ambient-top/haze). Lens
# frac>190 6.8->6.4%, p90 186.8->184.1, UL pale
# 11.80->9.56%, bright>185 10.67->6.76% -- left
# edge more notched, pale wing core still visible,
# NOT gone. Lavender 0.17->0.37% worse disclosed
# (<0.5), cream 7.35->7.21%, gradient 3.035->3.645,
# detrended colmean 3.25->3.53.
# (3) between-rocks dark teal-grey wave face:
# sea_deep_color (0.008,0.04,0.06)->(0.016,0.038,
# 0.045), sea_trough_color (0.028,0.042,0.050)->
# (0.040,0.045,0.045), sea_sss_near_scale 0.55->
# 0.42, sea_face_sky_zenith (0.315,0.34,0.368)->
# (0.335,0.345,0.355), sea_near_face_chroma_cut
# 0.42->0.52, sea_face_lum_floor 0.24->0.27,
# sea_shallow_near_color (0.142,0.126,0.100)->
# (0.155,0.135,0.105). Nearshore teal-grey px
# 15.46->0.83%, strong 1.43->0.0%, central teal-
# grey 15.99->2.43%, central dark<110 14.33->12.40%
# -- band now warm grey, still visible with mirror
# slabs. Gates (1080 Vulkan llvmpipe vs v37):
# cream 7.21 (<=12), lavender 0.37 (<0.5), gradient
# 3.645 (>=2.4), teal 0.0/0.0 (<1), dark central
# 12.40 (<=15). Trials t1-t13 (t13 FINAL). 0 new
# preset fields, 22 changed values, sync
# --preset-v36 zero drift tri+Metal, older presets
# name drift by value. glslangValidator vert+frag
# + spirv-val pass, OpenGL vert+frag glslang pass
# not rendered. Still NOT photo-real; owner judges
# v38, 4K not rendered. MSL/WGSL generated text
# only NOT_VERIFIED, native Shader.metal synced as
# text not compiled, real GPU NOT_VERIFIED.
# Metrics advance40 m8_v38_metrics.json.
# v37 look pass (2026-12-26 thirty-ninth cut M8 part,
# preset v35): (1) lens almond edge fragmentation --
# x-fast/z-slow coherent noise (path averaging defeats
# isotropic fine noise; z-slow slices stay coherent
# along the ray, x-fast breaks the screen contour).
# NEW shape contour frag shape_frag_n=fbm(vec3(p.x*
# cloud_shape_frag_freq_x 0.024,151,p.z*cloud_shape_
# frag_freq_z 0.004),2), shape += (shape_frag_n-
# cloud_shape_frag_center 0.50)*cloud_shape_frag_amp
# 0.10 (full density only, base_flat sees it too).
# NEW lens edge band lens_band=smoothstep(cloud_lens_
# band_rise_lo -0.35,rise_hi -0.05,dens)*(1-
# smoothstep(fall_lo 0.05,fall_hi 0.35,dens)), dens
# += lens_band*(lens_n-cloud_lens_center 0.52)*
# cloud_lens_amp 0.90*(1-smoothstep(cloud_lens_hf_lo
# 0.40,hf_hi 0.75,hf)), lens_n=fbm(p.x*0.028,141,
# p.z*0.004). NEW base contour frag base_frag_n=
# fbm(p.x*cloud_base_frag_freq_x 0.030,139,p.z*
# 0.004), base_flat arg += (base_frag_n-0.50)*
# cloud_base_frag_amp 0.05. NEW cheap lens shadow
# dens += cheap_hole*(cheap_lens_n-cloud_cheap_lens_
# center 0.30)*cloud_cheap_lens_amp 0.65*smoothstep(
# 0.08,0.55,hf), cheap_lens_n=fbm(p.x*0.028,143,
# p.z*0.004) so the lifted sheet self-shadows in
# patches. NEW lens lit frag lens_lit_w=smoothstep(
# cloud_lens_lit_rise_lo 0.02,rise_hi 0.10,dens)*
# (1-smoothstep(fall_lo 0.55,fall_hi 1.05,dens)),
# lit *= 1+(lens_lit_n-cloud_lens_lit_center 0.62)*
# cloud_lens_lit_amp 1.90*lens_lit_w, lens_lit_n=
# fbm(p.x*cloud_lens_lit_freq_x 0.035,p.y*cloud_
# lens_lit_freq_y 0.007,137). Rejected: isotropic
# dens frag x/y 0.016 amp 1.60 (t1 lens frac>190
# 8.3->13.3 brightened), centre 0.64 amp 2.20 (t2
# frac 17.0 lavender 2.05 FAIL -- fill brightens
# the lit sheet, carve exposes zenith), cirrus-off
# diagnostic t6 (lens unchanged, cirrus ruled out
# again). Lens bbox frac lum>190 8.3->6.8%, p90
# 188.1->186.8, UL pale 16.58->11.80%, bright
# lum>185 12.98->10.67% -- almond notched into a
# dimmer pale wing, still plainly visible, NOT gone.
# (2) lavender press -- no zenith colour change:
# lens edge fill covers zenith gaps, lavender top
# 0.33->0.17% (<0.5), all residual rows0-45.
# Cream 6.97->7.35% (sky 3.98->4.39) and cloud-top
# dark<90 22.71->30.08%, mean lum 122.04->117.25
# WORSE disclosed (plate darker); gradient
# 2.963->3.035, detrended colmean std 3.03->3.25.
# (3) nearshore teal-grey wave band -- NEW sss *=
# mix(1,sea_sss_near_scale 0.55,sea_near_w), NEW
# shallow=mix(shallow,sea_shallow_near_color
# (0.142,0.126,0.100),sea_near_w*sea_shallow_near_
# mix 0.85), sea_face_sky_zenith (0.29,0.335,
# 0.385)->(0.315,0.34,0.368), sea_near_face_chroma_
# cut 0.30->0.42. Nearshore teal-grey px (G>=R-5,
# B>=R-8, lum85-180) 22.61->15.46%, strong
# 3.74->1.43%, teal px 0.03/0.02->0.0/0.0, central
# dark<110 14.68->14.33% (t10 shallow mix to dark
# (0.088,0.084,0.072)+sss 0.50: dark 17.26 FAIL;
# t11 15.04 FAIL; bright warm shallow is the fix).
# Dark teal wave face between rocks still visible.
# Gates (1080 Vulkan llvmpipe vs v36): cream 7.35
# (<=12), lavender 0.17 (<0.5), gradient 3.035
# (>=2.4), teal nearshore 0.0 central 0.0 (<1),
# dark<110 central 14.33 (<=15, margin 0.67).
# Trials t1-t13 (t13 FINAL; t3 lit-only frac 6.0
# but lavender 0.44, t4 aniso lit+base frag grad
# 3.094 frac 7.3, t5 lens edge band lavender 0.05,
# t7 cheap lens shadow, t8 shape frag almond
# notched, t9 strengthened, t10-t12 nearshore dark
# gate recovery). 33 new preset fields, 2 changed
# values, sync --preset-v35 zero drift tri+Metal,
# older presets name drift by value, no NOT_FOUND/
# None. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges v37,
# 4K not rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance39 m8_v37_metrics.json.
# v36 look pass (2026-12-26 thirty-eighth cut M8 part,
# preset v34): (1) pale lens almond -- cheap/full
# consistency inside the thin-sheet band + density
# floor + base contour perturbation. Cheap density
# NEW cheap_tower=fbm(p.xz*cloud_tower_freq 0.0019,
# seed 43) (same column slice as full density),
# cheap_tower_core=smoothstep(0.60,0.74,cheap_tower),
# dens += cheap_hole*((cheap_tower-0.50)*
# cloud_cheap_tower_amp 0.52+cheap_tower_core*
# cloud_cheap_tower_core_amp 0.35)*smoothstep(0.08,
# 0.55,hf) so the sheet the full density lifts by
# tower self-shadows in lt, gated to the cheap_hole
# band only (t2 global cheap tower 0.55/0.38: lens
# frac lum>190 9.6->4.3% but cloud-top dark<90
# 34.51, central dark 15.38 FAIL; t3 0.22/0.15
# dark<90 27.47 gradient 2.764 -- global cheap tower
# darkens plate+sea shadow, band gate is the fix).
# NEW density floor dens=max(dens-cloud_dens_floor
# 0.05,0)*cloud_dens_floor_scale 1.06 before clamp
# (t7 floor 0.10: gradient 3.085 dark<90 15.75 but
# lavender 0.57 FAIL zenith exposed; t8 0.06
# lavender 0.32). NEW base contour noise base_n=
# fbm(p.xz*cloud_base_n_freq 0.006,seed 127),
# base_flat threshold += (base_n-0.50)*
# cloud_base_n_amp 0.07. NEW thin-sheet lit texture
# thin_w=smoothstep(cloud_thin_rise_lo 0.02,rise_hi
# 0.10,dens)*(1-smoothstep(fall_lo 0.30,fall_hi
# 0.65,dens)), lit *= 1+(thin_n-cloud_thin_center
# 0.52)*cloud_thin_amp 1.15*thin_w, thin_n=fbm(p*
# cloud_thin_freq 0.02,seed 103) (path-averaged,
# subtle). Rejected: hole noise low-freq 0.009/amp
# 2.10 (t9 lavender 0.88 FAIL), mid-freq edge
# erosion 0.004/1.50 (t14 lavender 0.84 FAIL),
# billow2 coeff 1.15 (t12 no effect, lens sits at
# low hf). Lens bbox frac lum>190 9.6->8.3%, p90
# 189.8->188.1, UL pale 16.60->16.58%, bright
# lum>185 14.65->12.98% -- but the smooth almond
# shape is STILL plainly visible, dimmer not gone.
# (2) tower alpha saturation -- NEW soft density cap
# dens_out=dens*base_flat*top_fade*mix(1.15,1,hf
# ramp)*1.5, return cloud_dens_cap 2.20*tanh(
# dens_out/2.20), cloud_alpha_coeff 0.011->0.0116
# compensation, cloud_vert_grad_hi 0.71->0.67, NEW
# column lit modulation cloud_col=fbm(p.xz*
# cloud_col_freq 0.005,seed 97) constant-y slice,
# lit *= 1+(cloud_col-0.50)*cloud_col_amp 0.80*
# cloud_inner_w. Cap 1.05/alpha 0.0125 (t1) washed
# contrast out (gradient 2.745, detrended colmean
# std 2.64, dark<90 12.48); no cap (t17) gradient
# 3.051 detrend 3.26 but dark<90 24.80 lavender
# 0.38; cap 2.20 is the compromise. Cloud-top
# dark<90 22.73->22.71%, mean lum 124.30->122.04
# (darker, disclosed), gradient 2.990->2.963,
# detrended (241px) column-mean std rows0-359
# 3.50->3.03 WORSE disclosed -- tower columns still
# NOT readable from below, right frame-top still a
# dark warm-grey plate. Honest residual.
# (3) nearshore mirror slabs -- sea_rough_floor
# 0.09->0.13 (smooth patches bind the floor, mirror
# peak spreads), sea_spec_norm_gain 0.80->0.72.
# Nearshore bright lum>=230 5.657->5.534%,
# bright>=210 9.51->9.34%, flat-bright blocks
# 0.33% held, nearshore grad_dx 9.013->8.982,
# central dark held; mirror slabs + teal-grey crest
# band between rocks still plainly visible.
# Gates (1080 Vulkan llvmpipe vs v35): cream
# 7.02->6.97 (<=12), lavender 0.08->0.33 (<0.5,
# density floor exposes zenith, worse disclosed),
# gradient 2.963 (>=2.4), teal nearshore 0.03
# central 0.02 (<1), dark<110 central 14.79->14.68
# (<=15, margin 0.32), horizon band cream 15.10
# held, moat -0.52 held. Trials t1-t22 (t22 FINAL;
# failures above + t4-t6 column/thin lit build,
# t10 cheap band tower 0.85/0.55 UL pale 15.04 but
# dark<90 25.79, t11 lit brighten re-brightened
# lens frac 10.4, t15 mid erosion centre 0.44
# lavender 0.46 lens frac 11.7, t19/t20 nearshore
# steps, t21 cheap tower 0.60/0.40 dark<90 23.59).
# 16 new preset fields, sync --preset-v34 zero
# drift tri+Metal, older presets name drift by
# value, no NOT_FOUND/None. glslangValidator
# vert+frag + spirv-val pass, OpenGL vert+frag
# glslangValidator pass not rendered. Still NOT
# photo-real; owner judges v36, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real
# GPU NOT_VERIFIED. Metrics advance38
# m8_v36_metrics.json.
# v35 look pass (2026-12-26 thirty-seventh cut M8 part,
# preset v33): (1) cloud-plate pale hole -- thin-sheet
# density band fill/breakup + cheap-density shadow
# fill. Diagnosis: the pale lens upper-left is thin
# cloud whose full density is lifted by billow/tower
# where base shape is below threshold, so cheap
# density (shape only) says clear, light transmittance
# ~1 and the sheet renders uniformly bright (cirrus
# ruled out by a cirrus-off diagnostic render, lens
# unchanged; positive-only fill t1 brightened it
# further, lens frac lum>190 9.5->16.5%). NEW
# hole_band=smoothstep(cloud_hole_band_rise_lo -0.30,
# rise_hi 0.05,dens)*(1-smoothstep(fall_lo 0.30,
# fall_hi 0.75,dens)), dens += hole_band*
# cloud_hole_amp 1.30*(hole_n-cloud_hole_center
# 0.42)*(cloud_hole_hf_floor 0.35+cloud_hole_hf_amp
# 0.65*hf), hole_n=fbm(p*cloud_hole_freq 0.045,
# seed 61) (noise-centred: net fill small, sheet
# fragmented); cheap density NEW dens_raw=(shape-
# thr)*8, cheap_hole=smoothstep(cloud_cheap_hole_
# rise_lo -0.30,rise_hi -0.05,dens_raw)*(1-
# smoothstep(fall_lo 0.05,fall_hi 0.30,dens_raw)),
# dens += cheap_hole*cloud_cheap_hole_amp 0.17*
# (cloud_cheap_hole_hf_floor 0.15+cloud_cheap_hole_
# hf_amp 0.85*hf) so the filled sheet self-shadows
# (t2 amp 0.85 wide band: cloud-top dark<90 87.06,
# central dark 17.67 FAIL; t3 amp 0.30: dark<90
# 43.53, dark 14.91 -- cheap fill must stay narrow/
# weak/hf-gated or sea+sand shadow blows up).
# Upper-left rows0-179 cols0-959 pale (lum>170 and
# R-B<35) 18.01->16.60%, bright lum>185 15.76->
# 14.65%, lens bbox rows60-169 cols340-619 frac
# lum>190 9.5->9.6% p90 189.5->189.8 (shape still
# visible as a smooth almond, dimmer/textured not
# gone), cloud-top cream 8.29->7.58%, dark<90
# 24.48->22.73%, mean lum 125.04->124.30.
# (2) cumulus-tower readability -- tower contrast /
# flank erosion: cloud_tower_amp 0.90->1.05,
# tower_core smoothstep 0.58/0.76->0.60/0.74,
# cloud_tower_lift_amp 0.65->0.76, NEW gap carve
# dens -= (1-tower_core)*cloud_tower_gap_amp 0.42*
# smoothstep(0.08,0.55,hf)*smoothstep(cloud_tower_
# gap_dens_lo 0.10,dens_hi 0.60,dens), NEW flank
# erosion tower_flank=4*core*(1-core), dens -=
# tower_flank*max(flank_n-cloud_tower_flank_center
# 0.42,0)*cloud_tower_flank_amp 1.20*smoothstep(
# 0.08,0.55,hf), flank_n=fbm(p*cloud_tower_flank_
# freq 0.017,seed 71); cloud_vert_grad_hi 0.74->
# 0.71 compensates core darkening (t1 no comp:
# dark<90 29.01; t8 tower freq 0.0038 dark<90
# 27.37 and t9 0.0028 dark<90 29.62, both rejected
# -- higher tower freq darkens the plate; t13
# anisotropic flank freq no measured gain,
# rejected). Gradient 2.850->2.990, rows0-179 grad
# dx/dy 2.453/2.488 up, but detrended (241px)
# column-mean lum std rows0-359 3.68->3.50: from
# below, alpha saturation still hides columns --
# towers NOT readable as cumulus towers, plate
# still a dark slab on the right. Honest residual.
# (3) horizon peach line soften/desaturate --
# sky_horizon (0.88,0.42,0.27)->(0.79,0.43,0.32),
# sky_haze_add_strength 0.14->0.09,
# sky_band_desat_amp 0.085->0.14 (dark amp held).
# Off-sun row-mean R-B max |dy| rows455-514
# 25.87->13.17, row480 R-B 55.2->42.5, horizon
# band cream 28.50->15.10%, sky cream 5.86->4.30;
# thin faint peach line still runs the sea horizon.
# Gates (1080 Vulkan llvmpipe vs v34): cream
# 8.94->7.02 (<=12), lavender 0.00->0.08 (<0.5,
# gap/flank erosion exposes zenith, disclosed),
# gradient 2.990 (>=2.4), teal nearshore 0.02
# central 0.01 (<1), dark<110 central 14.70->
# 14.79 (<=15, cheap shadow fill cost, margin
# 0.21 disclosed), flat-bright 0.33 held,
# bright>=230 5.704->5.657, moat -0.27->-0.52,
# ring-core -6.36->-6.96. Trials t1-t13 (t12
# FINAL; failures above + t5 gap0.50/flank1.35
# lavender 0.18, t7 cheap0.22/tower_amp1.20
# dark<90 26.16, t10/t11 hole fall widened
# dark<90 25.31/25.83 rejected). 22 new preset
# fields, sync --preset-v33 zero drift tri+Metal,
# older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag +
# spirv-val pass, OpenGL vert+frag glslangValidator
# pass not rendered. Still NOT photo-real; owner
# judges v35, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED, native Shader.metal
# synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance37
# m8_v35_metrics.json.
# v34 look pass (2026-12-26 thirty-sixth cut M8 part,
# preset v32): (1) nearshore mirror geometric patches
# -- normal-field spatial frequency / ridge-direction
# perturbation: NEW ridge domain warp ridge_p=p.xz+
# vec2(fbm(p*sea_ridge_warp_freq 0.13, seed 83)-0.5,
# fbm(0.13, seed 89)-0.5)*sea_ridge_warp_amp_m 2.0*
# sea_near_w feeds the slope-detail taps only (low-
# freq slope layer unwarped: t1 both-layer warp +
# freq 1.35 flat 0.33 but dark<110 15.49 FAIL, t3
# warp-only dark 15.65/teal 0.27 FAIL, t6 warp 2.6/
# freq 1.26 dark 15.11 flat 0.67 FAIL), detail_freq
# *= mix(1, sea_near_detail_freq_mult 1.18,
# sea_near_w), slope_amp *= mix(1,
# sea_near_slope_amp_scale 0.82, sea_near_w) (higher
# spatial frequency, tilt variance held). Flat-bright
# blocks 0.56->0.33%, teal nearshore/central
# 0.10/0.06->0.03/0.01, nearshore grad_dx
# 8.513->9.042, central 9.144->9.765, bright>=210
# 9.93->9.67; bright>=230 5.647->5.704% and dark
# 14.56->14.70 slightly worse disclosed. White
# mirror slabs + teal crest band between rocks still
# plainly visible, geometry broken finer not cured.
# (2) cloud soft-plate cumulus-tower prototype --
# density vertical gradient + tower-top erosion: NEW
# tower_core=smoothstep(cloud_tower_core_lo 0.58,
# cloud_tower_core_hi 0.76, tower) on the existing
# tower column, dens += tower_core*
# cloud_tower_lift_amp 0.65*smoothstep(cloud_tower_
# hf_lo 0.08, cloud_tower_hf_hi 0.55, hf), dens *=
# mix(cloud_vert_grad_lo 0.88, cloud_vert_grad_hi
# 0.74, hf) (base-heavy gradient, overall thinner:
# t1/t2 gradient 1.08->0.82/0.75 + lift darkened
# rows0-179 dark<90 to 38.46/37.74 FAIL direction),
# tower-top erosion dens -= max(top_ero-
# cloud_top_ero_center 0.40,0)*cloud_top_ero_amp
# 1.40*smoothstep(cloud_top_ero_hf_lo 0.45,
# cloud_top_ero_hf_hi 0.85,hf)*(1-
# cloud_top_ero_core_keep 0.65*tower_core),
# top_ero=fbm(p*cloud_top_ero_freq 0.009, seed 41)
# (cores survive, between-tower tops notched).
# Rows0-179 dark<90 35.59->24.48%, mean lum
# 118.27->125.04, lum_std 40.39->39.81, grad dx
# 2.062->2.453 dy 2.105->2.488, top-third gradient
# 2.584->2.850, lavender 0.00; cream rows0-179
# 7.74->8.29% worse disclosed (thinner slab, more
# lit rim). Slab still reads as a dark warm-grey
# plate on the right with a pale lens/hole upper
# left; tower columns not readable as cumulus
# towers from below -- prototype only.
# (3) horizon thin bright orange line softened --
# sky_horizon (1.10,0.415,0.205)->(0.88,0.42,0.27)
# (dimmer, less saturated), sky_horizon_band_hi
# 0.011->0.014, sky_haze_add_strength 0.24->0.14,
# sky_band_desat_rise 0.008->0.004 (desat window
# reaches nearer the line; t7 wider band_hi 0.020 +
# (0.96,0.43,0.26) spread orange upward, row470
# R-B 47.5 vs v33 36.7, rejected for t9 narrower/
# dimmer). Off-sun row-mean R-B max |dy| rows
# 455-514 45.20->25.87, row480 R-B 73.9->55.2,
# horizon band cream 41.21->28.50%, band mean RGB
# (213.25,193.31,180.97)->(209.84,190.00,179.11),
# sky cream 6.85->5.86. Thin peach line still
# visible at the sea horizon, softer not gone.
# Gates (1080 Vulkan llvmpipe vs v33): cream
# 9.89->8.94 (<=12), lavender 0.00 (<0.5), gradient
# 2.850 (>=2.4), teal nearshore 0.03 central 0.01
# (<1), dark<110 central 14.70 (<=15). Trials
# t1-t9 (t8 erosion gentler cream-top 8.14 but
# dark<90 27.45/gradient 2.784 worse than t7,
# rejected; t9 FINAL). 15 new preset fields, sync
# --preset-v32 zero drift tri+Metal, older presets
# name drift by value, no NOT_FOUND/None. glslang-
# Validator vert+frag + spirv-val pass, OpenGL
# vert+frag glslangValidator pass not rendered.
# Still NOT photo-real; owner judges v34, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# Metrics advance36 m8_v34_metrics.json.
# v33 look pass (2026-12-26 thirty-fifth cut M8 part,
# preset v31): (1) nearshore white mirror patches --
# specular energy normalization: NEW rough floor
# sea_rough_floor 0.09 (rarely binds; patch fbm range
# keeps rough above it in the near band), narrow-lobe
# band-pass norm sea_spec_norm=pow(rough/
# sea_spec_norm_ref 0.21, sea_spec_norm_exp_lo 1.6)*
# pow(0.21/max(rough,0.21), sea_spec_norm_exp_hi 2.0)*
# sea_spec_norm_gain 0.80 (smooth end peak pressed
# against the GGX rough^-4 peak, mid-roughness sparkle
# variance kept, rough end falls), wide-lobe norm
# sea_spec_wide_norm=pow(sea_spec_wide_norm_ref 0.16/
# max(rough,0.16), sea_spec_wide_norm_exp 1.0) (broad
# wash peak falls as roughness rises). Monotonic norms
# traded bright>=230 against flat-bright blocks (t2
# 5.235/0.78, t8 5.35/0.67, t10 6.248/0.56, wide cuts
# t3/t13 flat 0.78/0.67); band-pass t15-t18 breaks it:
# bright>=230 6.364->5.647%, bright>=210 11.05->9.93,
# flat-bright blocks 0.56 held, nearshore grad_dx
# 8.707->8.513, teal 0.10/0.06 held, dark 14.56 held.
# White mirror slabs + teal-grey crest band between
# rocks still plainly visible.
# (2) cloud-top slab cream lower edge -- NEW base
# cool tint sun_tint *= mix(1, cloud_base_cool_tint
# (0.88,0.98,1.14), cloud_base_cool_amp 0.35*
# (1-cloud_vert_w)) (multiplicative R cut / B lift at
# the base, fading up the vert ramp; desaturate-toward-
# lum form t1-t5 pressed cream harder but ACES pushed
# horizon R-B up through the cream threshold cliff).
# Cream rows0-179 9.42->7.74%, top-third 10.39->8.18,
# sky cream 7.14->6.85 despite (3); cloud-top mean
# 118.45->118.27, dark<90 35.42->35.59 slightly worse
# disclosed, gradient 2.587->2.584, lavender 0.00.
# Slab still a flat dark warm-grey soft plate, cream
# lower edge reduced not gone, no cumulus relief.
# (3) pale horizon -- saturation small step:
# sky_horizon_sat_floor 0.85->0.87, sky_band_desat_amp
# 0.092->0.085. Off-sun horizon band mean RGB
# (213.11,193.41,181.27)->(213.25,193.31,180.97),
# R-B 31.84->32.28; band cream 35.93->41.21% is the
# R-B>30 threshold cliff, not a luminance jump.
# Stronger step t20 (0.89/0.080) pushed total cream
# 10.43 above v32, rejected. Horizon still a pale
# rose-grey band over a thin bright line.
# Gates (1080 Vulkan llvmpipe vs v32): cream
# 10.22->9.89 (<=12), lavender 0.00 (<0.5), gradient
# 2.584 (>=2.4), teal nearshore 0.10 central 0.06
# (<1), dark<110 central 14.56 (<=15). Trials t1-t20
# (t6 edit assertion failed, reran t5 identical --
# determinism check; t19 gain 0.74 flat 0.67 rejected;
# t18 FINAL). 9 new preset fields, sync --preset-v31
# zero drift tri+Metal, older presets name drift by
# value, no NOT_FOUND/None. glslangValidator vert+frag
# + spirv-val pass, OpenGL vert+frag glslangValidator
# pass not rendered. Still NOT photo-real; owner
# judges v33, 4K not rendered. MSL/WGSL generated text
# only NOT_VERIFIED, native Shader.metal synced as
# text not compiled, real GPU NOT_VERIFIED.
# Metrics advance35 m8_v33_metrics.json.
# v32 look pass (2026-12-26 thirty-fourth cut M8 part,
# preset v30): (1) nearshore flat-bright mirror blocks
# (v31 worsened flat-bright 0.56->0.89%, grad_dx
# 8.77->9.28) -- patch roughness asymmetric: NEW
# sea_near_patch_rough_lo_amp 0.22 low side (low patch
# no longer sharpens into flat mirror), high side
# sea_near_patch_rough_amp 0.55 kept; amplitude
# callback sea_near_patch_normal_amp 0.85->0.40, face
# 0.92/1.04->0.95/1.02, sea_near_slope_boost
# 0.70->0.42 (patch scale 0.38/0.60 kept: 0.46/0.72
# pattern flat 0.11 but central dark<110 15.5-15.9
# FAIL t1/t2/t6, fine rough octave t4 flat unchanged
# bright>=230 up, removed). Flat-bright blocks
# 0.89->0.56%, nearshore grad_dx 9.282->8.707,
# central 9.969->9.339, teal 0.19/0.09->0.10/0.06,
# dark<110 14.49->14.56; bright>=230 5.623->6.364%
# and bright>=210 10.24->11.05% worse disclosed,
# mirror/teal bands between rocks remain.
# (2) sand topographic bands -- NEW ripple amplitude
# spatial envelope sand_ripple_env_n=fbm(p.x*
# sand_ripple_env_freq_x 0.35, 71, p.z*
# sand_ripple_env_freq_z 0.05) anisotropic along-crest,
# sand_ripple_env=mix(sand_ripple_env_lo 0.55,
# sand_ripple_env_hi 1.82, env_n) multiplies both
# ripple normals; wind streak albedo scaled by
# mix(sand_wind_env_floor 0.35,1,env_n). Mean<1
# envelopes raised row-mean ratio (t1-t5 0.021-0.024),
# mean>1 patchy envelope: col-mean variance ratio
# 0.1902->0.1870, row-mean ratio 0.0173->0.0182
# slightly worse disclosed, lum_std 20.94->21.20,
# grad dx/dy 8.908/13.792->8.902/13.795, sand cream
# 1.45->1.59; bands still wavy/topographic.
# (3) cloud soft-slab base-dark/top-light seam -- NEW
# single vertical coordinate cloud_vert_w=smoothstep(
# cloud_vert_lo 0.04, cloud_base_dark_height 0.80, hf)
# drives BOTH ambient base-dark mix(cloud_base_dark_
# factor 0.62,1,cloud_vert_w) (was mix(0.48,1,
# smoothstep(0,0.52,hf)), ramp ended before top gate
# opened) and hf gradient 1+cloud_hf_grad_amp 0.34*
# (cloud_vert_w-cloud_hf_grad_center 0.32)*
# cloud_inner_w*(0.35+0.65*cloud_lt_sharp) (was linear
# in hf, kinked ends); cloud_top gate 0.45/0.85->
# 0.38/0.88 wider overlap, cloud_mottle_amp
# 1.30->1.38. Rows0-179 mean lum 118.14->118.45,
# dark<90 35.86->35.42%, dark<110 52.87->52.83,
# gradient 2.598->2.587, rows0-179 grad dx/dy
# 2.084/2.127->2.067/2.111, lavender 0.00; slab still
# a flat dark warm-grey soft plate, no cumulus relief.
# Gates (1080 Vulkan llvmpipe vs v31): cream
# 10.08->10.22 (<=12), lavender 0.00 (<0.5), gradient
# 2.587 (>=2.4), teal nearshore 0.10 central 0.06
# (<1), dark<110 central 14.56 (<=15). Trials t1-t11
# (t1 flat 0.11 dark 15.70 FAIL; t3 gates pass flat
# 0.78 grad 8.997; t8 flat 0.56 grad 9.195; t9 slope
# 0.42 flat 0.56 grad 8.707; t10 rough boost 1.60
# bright>=230 6.771 rejected, cloud mottle kept;
# t11 FINAL rendered into v32/). 7 new preset fields,
# sync --preset-v30 zero drift tri+Metal, older
# presets name drift by value, no NOT_FOUND/None.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges v32,
# 4K not rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# Metrics advance34 m8_v32_metrics.json.
# v31 look pass (2026-12-26 thirty-third cut M8 part,
# preset v29): (1) top cloud soft-slab flat-dark
# interior -- NEW in-march inner lighting gradient:
# cloud_lt_sharp=pow(lt,cloud_lt_sharp_pow 1.08)
# feeds direct/cloud_top_lit/cloud_bounce/ambient
# shadow mix (self-shadow depth, mild: 1.30 in t1
# darkened rows0-179 dark<90 36.40->43.71 FAIL),
# NEW cloud_mottle=fbm(xz*cloud_mottle_freq 0.018,
# y*cloud_mottle_freq_y 0.008, seed 53) with
# cloud_inner_w=clamp(dens*cloud_inner_dens_scale
# 0.85)*(cloud_inner_base_w 0.45+0.55*cloud_top_w),
# lit *= 1+(cloud_mottle-cloud_mottle_center 0.39)*
# cloud_mottle_amp 1.30*cloud_inner_w (asymmetric
# centre lifts the flat interior while adding
# internal contrast; freq 0.0038 in t2 was invisible
# at slab distance), NEW vertical gradient lit *=
# 1+cloud_hf_grad_amp 0.30*(hf-cloud_hf_grad_center
# 0.18)*cloud_inner_w*(cloud_hf_grad_lt_floor 0.35+
# 0.65*cloud_lt_sharp). Rows0-179 mean lum
# 118.00->118.14, dark<90 36.40->35.86, grad dx
# 2.035->2.084 dy 2.082->2.127, top-third gradient
# 2.511->2.598, lavender 0.00; slab still a dark
# warm-grey soft plate, mottle subtle, no cumulus
# relief/towers.
# (2) nearshore mirror blocks between rocks -- NEW
# anisotropic roughness patch near_patch=fbm(p.x*
# sea_near_patch_freq_x 0.38, 59, p.z*
# sea_near_patch_freq_z 0.60) with gradient taps
# sea_near_patch_tap_m 0.35: normal tilt
# (near_patch-near_patch_x/z)*sea_near_patch_
# normal_amp 0.85*sea_near_w after face soften,
# refl_desat += sea_near_patch_desat_amp 0.18*
# sea_near_w*near_patch, face_lift *=
# mix(1,mix(sea_near_patch_face_lo 0.92,
# sea_near_patch_face_hi 1.04,near_patch),
# sea_near_w), rough *= mix(1,mix(1-
# sea_near_patch_rough_amp 0.55,1+0.55,near_patch),
# sea_near_w); sea_near_slope_boost 0.45->0.70.
# Normal amp 3.4 (t1) / 1.8 denser patch (t3) /
# one-sided rough +0.90 (t5) all FAIL (dark<110
# 23.51/19.07, bright>=230 8.14 wide-lobe wash).
# Nearshore grad_dx 8.770->9.282, central
# 9.406->9.969, bright>=230 6.237->5.623%,
# bright>=210 11.24->10.24%, flat-bright 8x8
# blocks 0.56->0.89% (worse, disclosed), teal
# 0.10/0.05->0.19/0.09, dark<110 14.59->14.49;
# teal-grey crest + white mirror patches between
# rocks remain.
# (3) sand ripple-band regularity -- NEW direction-
# field domain warp sand_q=p.xz+vec2(fbm(p.xz*
# sand_dir_warp_freq 0.13,seed 63)-0.5, fbm(p.xz*
# 0.13,seed 67)-0.5)*sand_dir_warp_amp_m 3.0 feeds
# wind/wind_fine/wind_near streak coords and both
# ripple phases (ripple normal axis stays fixed,
# contours bend). Sand rows900-1079 row-mean
# variance ratio 0.0297->0.0173 (band regularity
# down), grad dx/dy 8.901/13.788->8.908/13.792,
# mean lum 148.93->149.26, sand cream 1.46->1.45;
# bands still wavy/topographic at a glance.
# Gates (1080 Vulkan llvmpipe vs v30): cream
# 10.45->10.08 (<=12), lavender 0.00 (<0.5),
# gradient 2.511->2.598 (>=2.4), teal nearshore
# 0.19 central 0.09 (<1), dark<110 central
# 14.59->14.49 (<=15). Trials: t1 all-strong
# teal 1.57 dark 23.51 cloud-top dark<90 43.71
# FAIL; t2 dialled back gates pass but cloud top
# darker (115.51/39.13) near grad 8.368; t3 cloud
# fixed (118.02/36.54, grad 2.609) sea normal 1.8
# dark 19.07 FAIL; t4 normal 0.9 face 0.80/1.10
# dark 16.49 FAIL; t5 one-sided rough dark 15.90
# bright>=230 8.142 FAIL; t6 sea back to t2 group
# +face 0.92/1.04 gates pass dark 14.62; t7 slope
# boost 0.70 + mottle/sand push dark 14.49 near
# grad 9.282; t8 FINAL mottle 1.30/0.39 sand warp
# 3.0 rendered into v31/. 20 new preset fields,
# sync --preset-v29 zero drift tri+Metal, older
# presets name drift by value, no NOT_FOUND/None.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges
# v31, 4K not rendered. MSL/WGSL generated text
# only NOT_VERIFIED, native Shader.metal synced
# as text not compiled, real GPU NOT_VERIFIED.
# Metrics advance33 m8_v31_metrics.json.
# v30 look pass (2026-12-26 thirty-second cut M8 part,
# preset v28): (1) sun coin sticker -- disc feather
# edge_lo 0.99993->0.99991 (feather outer ~1.34R,
# edge_hi/mu ref 0.99995 kept), rim feather
# strength/exp 0.30/0.60->0.55/0.45 (limb colour
# dissolves toward the sky/aureole colour instead of
# ending in a hard saturated edge), NEW atmospheric
# edge scatter: weight exp(-max(edge_hi-sd_disc,0)/
# sun_edge_scatter_width_sd 0.000032)*(1-disc),
# colour sun_edge_scatter_color (1.0,0.42,0.18) amp
# sun_edge_scatter_amp 0.09 (deep warm halo shoulder
# outside the disc, no pale wash), disc strength
# 5.15->5.70, disc glow colour (1.0,0.50,0.20)->
# (1.0,0.45,0.17) strength 1.60->1.55 (less
# pale-yellow centre wash), moat fill amp 0.82->0.76,
# aureole wide/mid/inner/core strengths
# 0.050/0.040/0.038/0.06->0.055/0.044/0.040/0.055.
# Annuli lum r0-4..r45-80 223.32/219.89/219.64/
# 219.75/216.13/209.17/188.25 -> 221.46/219.11/
# 220.24/220.55/216.42/209.43/188.95 (r8-15 plateau
# ~220, no dip), moat r11-15 minus r8-11 +0.11->
# +0.31 (near 0, depression does not return), ring
# r15-25 minus core -7.19->-5.04 (ring below disc),
# core sat 0.459->0.526 hue 51.21, sat seq r0-4..
# r15-25 0.535/0.528/0.388/0.189/0.132 (hue
# transition spread over the feather); still a small
# flat disc on pale sky, edge dissolves into a warm
# halo, not photographic.
# (2) cloud soft-slab structure -- density-field
# vertical anisotropy inverted toward convection
# towers: billow freq_y 0.0054->0.0030 (below xz
# 0.0034, Worley cells taller than wide), erosion
# freq_y 0.031->0.021, edge-erosion freq_y
# 0.084->0.058, inner freq_y 0.048->0.034 (at/below
# xz freqs), NEW tower column modulation: constant-y
# fbm slice at cloud_tower_freq 0.0019 (seed 43,
# vertically coherent columns), density +=
# (tower-cloud_tower_center 0.50)*cloud_tower_amp
# 0.90*smoothstep(cloud_tower_hf_lo 0.08,
# cloud_tower_hf_hi 0.55,hf), full density only
# (cheap light/shadow density unchanged, as with
# billow). Base-shape aniso y 0.0038 deliberately
# KEPT: t1/t2 lowering it (0.0024/0.0031) reshuffled
# the cheap-density cloud shadow (sand cream
# 1.46->0.10/0.25, lavender 1.11/0.59, gradient
# 2.095/2.335, dark 16.69/15.79 FAIL). Rows0-179
# mean lum 117.24->118.00, dark<90 40.70->36.40%,
# top-third grad dy 2.687->2.576 (vertical stretch)
# with rows0-179 grad dx 1.972->2.035 (column
# edges), gradient 2.572->2.511, lavender 0.00;
# mid-frame small clouds gain vertical puff tops,
# frame-top slab still a dark warm-grey soft plate,
# no true cumulus towers.
# (3) nearshore glitter harsh -- highlight lobe
# widened: sea_near_rough_boost 0.72->1.35 (near
# rough ~0.075*2.35), narrow glitter strength
# 13.5->8.5 (peak cut), wide lobe rough mult
# 3.0->4.4 strength 2.8->2.6 (wider/flatter;
# strength held down after t3 wide 4.6 pushed
# nearshore bright>=230 to 7.845, sea cream 1.86).
# Nearshore bright>=230 7.175->6.237%, bright>=210
# 11.57->11.24%, grad_dx 8.769->8.770 (held, not
# improved), sea cream 1.42->1.70% (wide-lobe wash,
# disclosed), teal 0.10/0.05; teal-grey crest band
# + mirror patches between rocks remain.
# Gates (1080 Vulkan llvmpipe vs v29): cream
# 10.08->10.45 (<=12), lavender 0.00 (<0.5),
# gradient 2.572->2.511 (>=2.4), teal nearshore
# 0.10 central 0.05 (<1), dark<110 central
# 14.65->14.59 (<=15), horizon band cream
# 35.53->35.93. Trials: t1 all-strong (aniso y
# 0.0024, tower 0.85, pale scatter 0.30/0.000055,
# edge_lo 0.99989, glitter 10.5/4.2) lavender 1.11
# gradient 2.095 dark 16.69 FAIL, r11-15 222.15
# brightest; t2 dialled back lavender 0.59
# gradient 2.335 dark 15.79 FAIL; t3 aniso reverted
# + tower 0.70 gates pass, gradient 2.415 thin,
# moat +2.87 pale-halo bump; t4 tower 0.90 + deeper
# scatter + rim 0.55 gradient 2.511 moat +1.10; t5
# scatter 0.09/0.000032 moat +0.31; t6 FINAL glitter
# 8.5/2.6x4.4 rendered into v30/. 8 new preset
# fields, sync --preset-v28 zero drift tri+Metal,
# older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag +
# spirv-val pass, OpenGL vert+frag glslangValidator
# pass not rendered. Still NOT photo-real; owner
# judges v30, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED, native Shader.metal synced
# as text not compiled, real GPU NOT_VERIFIED.
# Metrics advance32 m8_v30_metrics.json.
# v29 look pass (2026-12-26 thirty-first cut M8 part,
# preset v27): (1) nearshore glass mauve -- NEW
# sea_near_w=1-smoothstep(sea_near_gate_lo_m 35,
# sea_near_gate_hi_m 90,t) gates four near-only terms:
# slope detail amp *(1+sea_near_slope_boost 0.45*w),
# face normal soften *(1-sea_near_soften_cut 0.45*w),
# refl_desat += sea_near_desat_boost 0.16*w, face
# chroma *(1-sea_near_face_chroma_cut 0.30*w), glitter
# rough *(1+sea_near_rough_boost 0.72*w) (near rough
# 0.075->~0.129). Nearshore kept sat 0.086->0.078,
# grad_dx 6.09->8.77 (glass mirror broken into
# sparkle), sea cream 2.10->1.42%, teal 0.02->0.10
# (<1), near mean lum all 162.58->164.78; teal-grey
# crest band + mirror patches between rocks remain.
# (2) sun moat ring -- root cause of the r8-15 dip:
# disc smoothstep feather edge_lo 0.99983 spread dark
# limb colour to r~21px; edge_lo->0.99993 (feather
# ~2px, edge_hi/mu ref 0.99995 kept). NEW moat fill
# sun_moat_w=1-smoothstep(sun_moat_fall_lo 0.62,
# sun_moat_fall_hi 0.92,sun_mu), disc +=
# sun_moat_fill_color (1.0,0.55,0.24)*
# sun_moat_fill_amp 0.82*w (full at limb, off at
# centre); disc strength 3.60->5.15, limb floor
# 0.44->0.76, edge colour (0.96,0.085,0.016)->
# (0.97,0.13,0.03), disc glow 0.95/exp5.00->
# 1.60/exp3.60, vgrad extinction 0.32->0.24, lower
# extinct amp 0.22->0.13, rim feather 0.38->0.30,
# aureole glow wide/mid/inner/core strengths
# 0.085/0.10/0.13/0.17->0.050/0.040/0.038/0.06.
# Annuli lum 211.97/201.56/194.63/206.11/219.67/
# 214.25/188.76 -> 223.32/219.89/219.64/219.75/
# 216.13/209.17/188.25 (r0-4..r45-80 monotone bar
# +0.11 plateau r8-11->r11-15; r80-140 194.02 still
# rises +5.77 over r45-80, cloud/horizon), ring
# r15-25 excess over core +7.7->-7.19, moat
# r11-15 minus r8-11 +11.48->+0.11, core sat
# 0.561->0.459 hue 50.22 (pale yellow disc, brighter
# than sky, still a flat coin, not photographic).
# (3) cloud soft-slab black top -- frame-top slab is
# seen from below (first dense samples low hf), so
# hf-gated top light alone moved rows0-179 dark<90
# only 53.39->53.11% (t1); final combines NEW
# cloud_top_w=smoothstep(cloud_top_gate_lo 0.45,
# cloud_top_gate_hi 0.85,hf), ambient
# *(1+cloud_top_ambient_lift 0.55*w*(1-ao)), NEW
# cloud_top_lit=sun_tint*cloud_top_lit_amp 0.34*w*
# (cloud_top_lit_lt_floor 0.35+0.65*lt)*powder-mix,
# NEW shadow bounce cloud_bounce=cloud_bounce_color
# (0.55,0.42,0.34)*cloud_bounce_amp 0.06*(1-lt)*
# (1-w), ambient base (0.048,0.058,0.082)->
# (0.065,0.062,0.075), ambient top (0.335,0.360,
# 0.405)->(0.365,0.355,0.385), base dark factor
# 0.40->0.48. Rows0-179 mean lum 102.78->117.24,
# dark<90 53.39->40.70%, cool-dark<110 44.27->
# 24.27%, top-third dark<90 30.40->21.86%, gradient
# 2.776->2.572 (>=2.4), lavender 0.09->0.00; slabs
# still dark warm-grey soft plates, not cumulus.
# Gates (1080 Vulkan llvmpipe vs v28): cream
# 11.03->10.08 (<=12), lavender 0.09->0.00 (<0.5),
# gradient 2.776->2.572 (>=2.4), teal nearshore
# 0.02->0.10 central 0.01->0.05 (<1), dark<110
# central 14.35->14.65 (<=15, sky aureole cut dims
# sea reflection, margin disclosed), horizon band
# cream 38.34->35.53. Trials: t1 sea+moat band
# (mu rise/fall) + hf top light only: moat filled
# r8-11 204.78>r11-15 202.91, ring-core +3.95,
# cloud dark<90 53.11 (underside miss); t2 bounce
# 0.16+ambient base (0.085,0.075,0.085)+base dark
# 0.55: cloud lum 136.09 dark<90 0.00 gradient
# 2.207 FAIL (washout); t3 bounce 0.07: gradient
# 2.512, r11-15 dip 199.10 (wide disc feather
# found); t4 edge_lo 0.99993 + moat-to-limb: r11-15
# 219.79 brightest; t5-t8 disc lift/aureole cut/
# moat-glow balance to the plateau above, t8 FINAL
# rendered into v29/. 18 new preset fields, sync
# --preset-v27 zero drift tri+Metal, older presets
# name drift by value, no NOT_FOUND/None.
# glslangValidator vert+frag + spirv-val pass,
# OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges v29,
# 4K not rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED. Metrics
# advance31 m8_v29_metrics.json.
# v28 look pass (2026-12-26 thirtieth cut, preset v26):
# (1) horizon band cream callback: NEW sky_band_w
# window (rise sky_band_desat_rise 0.008, plateau to
# sky_band_desat_lo 0.055, fade sky_band_desat_hi
# 0.11) after the saturation mix; inside it col is
# desaturated toward its own lum by sky_band_desat_amp
# 0.092 and darkened by sky_band_dark_amp 0.085. True
# horizon line (h<0.008) stays saturated/bright,
# gradient above the band untouched (cloud gradient
# 2.774->2.776, lavender 0.09 held). Off-sun horizon
# band cream 50.39->38.34% (toward 35.98), sky cream
# 8.36->7.48%, total cream 11.82->11.03% (<=12); band
# still pale rose-grey with a thin bright horizon
# line. Darkening alone does not cut R-B through
# ACES (t2 desat 0.05+dark 0.07 band cream 50.63
# cream 12.15 FAIL); desat 0.16 overshot to band
# cream 12.84 (t1, too grey).
# (2) sun disc depth + refraction flattening: NEW
# sun_refr_squash 1.18 -- disc edge/mu from sd_disc
# on a vertically stretched dir (oblate disc, orange
# bbox 23 rows x 22 cols -> 19x22, glow circular),
# limb lift/exp/floor 0.14/0.85/0.48 ->
# 0.08/1.15/0.44, disc glow colour (1.0,0.50,0.20)
# strength 0.55->0.95 exp 3.40->5.00 (hot pale
# centre, core sat 0.703->0.561 hue 47.37), vgrad
# extinction 0.26->0.32, NEW lower-limb extinction
# sun_lower from sun_lower_extinct_scale 55.0, disc
# scaled by 1-sun_lower_extinct_amp 0.22*sun_lower^2
# and reddened toward fixed (1.0,0.72,0.55) ratios,
# glow mid/inner/core 0.13/0.20/0.28 ->
# 0.10/0.13/0.17. Annuli lum monotonic inside disc
# r0-4 211.97 > r4-8 201.56 > r8-11 194.63 (drops
# 10.4/6.9 vs 3.4/3.5), ring r15-25 222.09->219.67,
# ring excess over core 16.4->7.7 (ring STILL
# brighter than disc: pale sky background ~220 lum),
# moat r8-11 below r11-15 206.11. Oblate, brighter
# centre, deeper orange lower limb; still a coin.
# (3) mauve sea anisotropy: detail_patch freq split
# sea_detail_patch_freq_x/z 0.07/0.26 (was isotropic
# 0.16), detail freq var 0.45->0.62, amp var
# 0.28->0.34, NEW slope detail freq mults
# sea_detail_freq_x_mult 1.55 / z_mult 0.58 on all
# three taps, face_patch freq split
# sea_face_patch_freq_x/z 0.18/0.38 (was isotropic
# 0.30), soften 0.46->0.42. Teal nearshore
# 0.49->0.02 central 0.19->0.01, face R-B std
# 12.88->12.72, warm px 2.11->2.54%, sea cream
# 1.99->2.10%; mid-sea swirl more horizontally
# streaked, nearshore glassy mauve swirl + teal-grey
# crest still clearly visible, rocks/foam/sand
# untouched.
# Gates (1080 Vulkan llvmpipe vs v27): cream
# 11.82->11.03 (<=12), lavender 0.09 (<0.5),
# gradient 2.774->2.776 (>=2.4), teal 0.02/0.01
# (<1.5), dark<110 central 13.94->14.35 (<=15).
# Trials t1-t4 in preset v26 note; t5 FINAL desat
# 0.092 rendered into v28/.
# 14 new preset fields, 2 isotropic freq fields
# replaced by x/z splits, sync --preset-v26 zero
# drift tri+Metal, older presets name drift by
# value, no NOT_FOUND/None. glslangValidator
# vert+frag + spirv-val pass, OpenGL vert+frag
# glslangValidator pass not rendered. Still NOT
# photo-real; owner judges v28, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real
# GPU NOT_VERIFIED. Metrics advance30
# m8_v28_metrics.json.
# v27 look pass (2026-12-26 twenty-ninth cut, preset v25):
# (1) flat rose-grey sky: vertical gradient strengthened
# -- zenith blend smoothstep(0.07,0.38)->NEW
# sky_zenith_blend_lo/hi 0.065/0.34, NEW luminance
# gradient col*=1-sky_grad_dark_amp 0.12*smoothstep(
# sky_grad_dark_lo 0.03,sky_grad_dark_hi 0.30,h) after
# saturation mix (glow/disc added after, unaffected),
# sky_mid (0.495,0.35,0.315)->(0.488,0.346,0.312)
# darker, band colour (0.537,0.368,0.320), sky_zenith
# warmed (0.215,0.205,0.280) B-R 0.12->0.065 lavender
# guard, sat floor 0.84->0.85; cloud shadow colour
# temperature NEW lit*=mix(cloud_shadow_tint
# (0.995,1.0,1.008),cloud_lit_tint (1.010,1.0,0.990),lt)
# in march_clouds (shadow cool / lit warm, subtle --
# t1 strong tint lavender 7.74% FAIL, zenith blend
# hi 0.26-0.30 lavender 1.45-1.80% via semi-transparent
# cloud over darker blue sky, settled hi 0.34), cirrus
# shadow/lit temp spread widened. Cloud gradient
# 2.663->2.774, lavender 0.34->0.09%, sky cream
# 6.51->8.36%, horizon band cream 35.98->50.39%
# (warmer-sky trade, total cream 9.70->11.82% <=14);
# sky above horizon still fairly flat pale rose-grey
# in the h<0.06 band.
# (2) small flat gold-coin sun: disc enlarged
# sun_disc_edge_lo 0.99991->0.99983 / edge_hi
# 0.99998->0.99995 (outer angular radius ~1.37x, wider
# atmospheric soft edge, sun_mu ref follows edge_hi),
# rim feather 0.26/exp0.35->0.38/0.60 broader aureole
# dissolve, limb lift/floor 0.22/0.58->0.14/0.48,
# edge colour (0.96,0.085,0.016), disc colour G
# 0.170->0.155, strength 3.45->3.60, disc glow
# 0.55/exp3.40 hot centre, vgrad extinction
# 0.18->0.26, glow mid/inner/core strengths
# 0.15/0.24/0.34->0.13/0.20/0.28. Core r0-4 lum
# 206.22->205.73 hue 47.97->48.05 sat 0.688->0.702,
# r8-11 now disc-coloured sat 0.327->0.585, ring
# r15-25 226.50->222.17, ring excess over core
# 20.3->16.4 (ring still brighter than disc), annuli
# dip r11-15 207.85; disc bigger, soft orange halo
# edge, still a flat gold coin.
# (3) mauve smooth sea: NEW detail_patch=fbm(p.xz*
# sea_detail_patch_freq 0.16,27.0), detail_freq=
# sea_slope_detail_freq 2.30*mix(1-sea_detail_freq_var
# 0.45,1+0.45,detail_patch) drives slope detail fbm
# frequency (was fixed), slope_amp*=mix(1-
# sea_detail_amp_var 0.28,1+0.28,detail_patch),
# sea_face_normal_soften 0.50->0.46, face lum
# floor/gain 0.22/1.20->0.24/1.26. Central face R-B
# std 13.03->12.88, warm px 1.75->2.11%, cool px
# 0.37->0.17%, teal nearshore 0.68->0.49 central
# 0.22->0.19; mauve swirl faces + teal crest near
# shore still clearly visible, rocks/foam/sand
# untouched.
# Gates (1080 Vulkan llvmpipe vs v26): cream
# 9.70->11.82 (<=14), lavender 0.34->0.09 (<0.5),
# gradient 2.663->2.774 (>=2.4), teal 0.49/0.19
# (<1.5), dark<110 central 14.53->13.94 (<=15).
# Trials: t1 strong cream 15.99 lavender 7.74 dark
# 16.27 FAIL; t2 dialled back lavender 1.80; t3 tint
# near-neutral lavender 1.45 (zenith blend cause);
# t4 blend 0.065/0.34 all pass; t5 FINAL mid darkened
# + grad dark into visible band, rendered into v27/.
# 10 new preset fields, sync --preset-v25 zero drift
# tri+Metal, older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag +
# spirv-val pass, OpenGL vert+frag glslangValidator
# pass not rendered. Still NOT photo-real; owner
# judges v27, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED, native Shader.metal synced
# as text not compiled, real GPU NOT_VERIFIED.
# Metrics advance29 m8_v27_metrics.json.
# v26 look pass (2026-12-26 twenty-eighth cut, preset v24):
# (1) horizon pale rose-cream band narrowed + saturation
# gradient: sky_horizon_band_hi 0.016->0.011, band_lo
# 0.055->0.034, band_mid_hi 0.10->0.070, band colour
# (0.53,0.365,0.325), sky_mid (0.495,0.35,0.315),
# sky_zenith warmed (0.175,0.185,0.295), haze add
# 0.26->0.24, NEW saturation gradient after haze add
# col=mix(vec3(sky_lum),col,mix(1,sky_horizon_sat_floor
# 0.84,smoothstep(sky_horizon_sat_lo 0.010,
# sky_horizon_sat_hi 0.080,h))) -- full saturation only
# at the true horizon, lum preserved. Off-sun horizon
# band rows380-484 cream 97.47->35.98% of band, mean RGB
# (220.9,199.7,184.5)->(217.1,197.3,185.0); sky cream
# 14.92->6.51% of frame. Sky above the band now flat
# rose-grey, upper-left lavender-grey remains.
# (2) sun aureole ring r15-25 brighter than the disc:
# glow radial curve steepened NEW sun_glow_wide/mid/
# inner/core_exp 6/24/110/420->10/200/1100/4200,
# strengths 0.085/0.17/0.26/0.34->0.085/0.15/0.24/0.34
# (near-disc held, far wash cut), HG forward lobe
# concentrated sun_fwd_g 0.88->0.98 strength 0.0038->
# 0.00010 (centre value held), disc lum lifted
# sun_disc_strength 3.10->3.45, sun_disc_color G
# 0.135->0.170, disc glow (1.0,0.48,0.14) strength
# 0.40->0.48. Ring r15-25 lum 231.87->226.50, core
# r0-4 198.75->206.22, ring excess over core 33.1->
# 20.3 (still brighter: saturated disc lum601 vs cream
# ring, ACES shoulder compresses glow cuts), annuli
# monotonic decreasing r15-25 226.50>r25-45 219.19>
# r45-80 191.73 (r80-140 197.19 horizon below), sun-box
# px lum>=230 7427->234, core hue 43.97->48.31deg
# sat 0.685->0.687. Disc still a small flat gold coin.
# (3) slate wave face roughness spatial variation: NEW
# rough_patch=fbm(p.xz*sea_rough_patch_freq 0.55,19.0)
# drives glitter rough *=mix(1-sea_rough_patch_amp
# 0.55,1+0.55,rough_patch), reflection desat *=mix(1-
# sea_rough_desat_var 0.22,1+0.22,rough_patch),
# face_grad+=(0.5-rough_patch)*
# sea_face_rough_grad_shift 0.24 (rough patches warm
# horizon reflection, smooth patches cool zenith);
# face lum floor/gain 0.20/1.12->0.22/1.20. Central
# face R-B std 12.70->13.03, warm px 1.19->1.75%,
# teal nearshore 0.65->0.68 central 0.19->0.22 (<1.5);
# slate mauve-grey faces + teal crest strip still
# clearly visible, foam/rocks/cloud/sand untouched.
# Gates (1080 Vulkan llvmpipe vs v25): cream 18.98->
# 9.70 (<=19), lavender 0.42->0.34 (<0.5), gradient
# 2.464->2.663 (>=2.35), teal 0.68/0.22 (<1.5),
# dark<110 central 14.66->14.53 (<=15). Trials: t1
# strong (sat_floor 0.72, glow 14/120/700/2600 str
# 0.07/0.14/0.22/0.30, fwd g0.97/0.00022, disc 3.30)
# cream 7.32 lavender 0.49 dark 17.03 FAIL; t2 warmth
# restored (sat_floor 0.82, zenith warmed, face floor/
# gain 0.22/1.18, glow 10/200/1100/4200, fwd
# g0.98/0.00010, disc 3.45) all gates pass cream 9.52
# dark 14.67; t3 FINAL face gain 1.20 + sat_floor 0.84
# rendered directly into v26/ as final.
# 11 new preset fields, sync --preset-v24 zero drift
# tri+Metal, older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges v26, 4K
# not rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text not
# compiled, real GPU NOT_VERIFIED.
# Metrics advance28 m8_v26_metrics.json.
# v25 look pass (2026-12-26 twenty-seventh cut, preset v23):
# (1) pale flat yellow-coin sun governance: disc was DARKER
# than its aureole (core lum 202 vs r15-45 ring 233-235, sat
# 0.549) -- disc brightness/saturation hierarchy restored:
# sun_disc_strength 2.22->3.10, core sun_disc_color
# (1.0,0.150,0.030)->(1.0,0.135,0.024), edge colour
# (0.95,0.135,0.030)->(0.98,0.105,0.020), limb
# sun_limb_lift 0.28->0.22 / sun_limb_floor 0.66->0.58
# (centre bright, limb deeper orange), disc-internal warm
# core sun_disc_glow_color (1.0,0.58,0.26)->(1.0,0.40,0.13)
# strength 0.38->0.40 exp 1.90->2.60 (concentrated centre,
# no pale-yellow wash), rim feather strength 0.45->0.26 /
# gain 0.88->0.92 (rim keeps orange identity, bridge still
# kills the sticker ring), disc edge re-sharpened
# sun_disc_edge_lo 0.99988->0.99991.
# (2) cream aureole feather tightened again: glow lobes
# sun_glow_wide/mid/inner/core_strength 0.09/0.20/0.38/0.66
# ->0.085/0.17/0.26/0.34, HG atmospheric forward-scattering
# lobe concentrated into a warm core sun_fwd_g 0.84->0.88
# with sun_fwd_strength 0.0060->0.0038 (near-disc warm,
# far wash down). Core sat 0.549->0.685, R-B 133->168,
# core lum 202.4->198.8 now ABOVE r4-8 rim 196.4 (was
# below), sun-box px lum>=230 13609->7427; sun-box cream
# 32.18->40.64% is the saturated disc itself crossing the
# cream threshold (lum>170 and R>B+30), not halo growth --
# sky cream 15.10->14.92% of frame. Aureole ring r15-25
# lum 231.9 still brighter than the disc (sky+haze
# background), disc still a small flat coin in pale cream
# sky, edge crisper but not photographic.
# (3) slate grey-violet wave face: reflection sky sampling
# segmented three-stop -- face_sky=mix(sea_face_sky_horizon
# (0.54,0.37,0.36), sea_face_sky_mid (0.44,0.37,0.355) NEW,
# smoothstep(0,sea_face_grad_mid 0.45 NEW,face_grad)) then
# ->sea_face_sky_zenith (0.29,0.335,0.385) by
# smoothstep(0.45,1,face_grad); mid stop G lifted to kill
# the two-point mix mauve G-dip (R~B>G at grad~0.5), B held
# up at every stop (cream threshold lesson), chroma
# sea_face_chroma 1.12->1.10, sea_refl_mauve_g_lift
# 0.28->0.40, sea_refl_desat_near/far 0.16/0.40->
# 0.14/0.39, sea_refl_rb_cap 0.40->0.37, SSS warmed
# sea_sss_color (0.020,0.072,0.066)->(0.024,0.068,0.056),
# face lum floor/gain sea_face_lum_floor 0.19->0.20 /
# sea_face_refl_gain 1.10->1.12 (dark<110 callback).
# Teal nearshore 1.07->0.65 central 0.34->0.19, nearshore
# mean G 128.83 now >= B 128.65 (v24 B>G mauve), face R-B
# std 12.01->12.70; slate face + teal crest segment still
# visible on crop, foam/rocks/cloud/sand untouched.
# Gates (1080 Vulkan llvmpipe vs v24): cream 19.05->18.98
# (<=19), lavender 0.38->0.42 (<0.5), gradient 2.411->
# 2.464 (>=2.3), teal 0.65/0.19 (<2), dark<110 central
# 14.47->14.66 (<=15). Trials: t1 strong (chroma 1.16,
# desat 0.13/0.34, fwd 0.0052) cream 20.85 FAIL (sea
# 2.49->4.59) dark 15.10 FAIL; t2 B-preserving face stops
# + lum floor/gain, fwd 0.0038, glow core 0.34: cream
# 19.47 FAIL (sea 3.19) dark 14.84; t3 FINAL chroma 1.10,
# desat far 0.39, rb_cap 0.37, face B +0.01, wide glow
# 0.085: cream 18.98 all gates pass.
# 2 new preset fields, sync --preset-v23 zero drift
# tri+Metal, older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag + spirv-val
# pass, OpenGL vert+frag glslangValidator pass not
# rendered. Still NOT photo-real; owner judges v25, 4K
# not rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text not
# compiled, real GPU NOT_VERIFIED.
# Metrics advance27 m8_v25_metrics.json.
# v24 look pass (2026-12-26 twenty-sixth cut, preset v22):
# (1) sun sticker-outline governance: rim feather hue
# bridge sun_disc_col=mix(col*sun_rim_feather_gain 0.88,
# sun_disc_col, 1-sun_rim_feather_strength 0.45*(1-pow(
# sun_mu,sun_rim_feather_exp 0.35))) -- rim colour
# converges to the aureole colour so hue/lum are
# continuous across the disc edge; disc feather widened
# sun_disc_edge_lo 0.99992->0.99988, limb sun_limb_lift
# 0.24->0.28 / sun_limb_floor 0.62->0.66, edge colour
# sun_disc_edge_color (0.93,0.115,0.024)->(0.95,0.135,
# 0.030), disc glow 0.42/exp2.2->0.38/1.9, aureole glow
# sun_glow_inner/core_strength 0.44/0.85->0.38/0.66,
# sun_fwd_strength 0.0065->0.0060. r4-8 annulus lum
# 187.2->204.4 sat 0.646->0.453, r8-11 sat 0.454->0.212,
# core hue gap 4.65->3.59deg, sun-box cream 41.20->
# 32.18% of box, px lum>=230 16521->13609; dark sticker
# ring gone but disc is a pale flat yellow coin in a
# still-dominant cream aureole wash.
# (2) horizon cream sky band: gradient segmented --
# sky_horizon (1.10,0.415,0.205) -> rose-grey stratum
# sky_horizon_band_color (0.53,0.36,0.32) by
# smoothstep(0,sky_horizon_band_hi 0.016,h), plateau,
# -> sky_mid (0.50,0.35,0.31) by smoothstep(
# sky_horizon_band_lo 0.055,sky_horizon_band_mid_hi
# 0.10,h) completing below the top third (lavender
# untouched), zenith blend ss(0.07,0.38) unchanged,
# sky_zenith warmed (0.16,0.18,0.30)->(0.165,0.18,
# 0.298) lavender guard, haze add sky_haze_add_strength
# 0.30->0.26. Off-sun horizon band rows380-484 mean RGB
# (225.8,202.2,178.1)->(221.4,200.4,185.1) R-B 47.7->
# 36.4, cream sky 15.53->15.10% of frame; broad pale
# rose-cream band still visible above a thin bright
# horizon line (segmentation subtle, not a cure).
# (3) slate wave-face reflection de-grey, B-preserving:
# face_sky=mix(vec3(face_lum),face_sky,sea_face_chroma
# 1.12), sea_face_sky_horizon (0.47,0.385,0.335)->
# (0.54,0.36,0.335) (R up G down B held -- t1-t4 showed
# de-greying that drops B pushes R-B over the cream
# threshold: gained-cream sea px B -4.8 R unchanged),
# sea_face_sky_zenith (0.325,0.335,0.37)->(0.305,0.335,
# 0.39), sea_refl_desat_far 0.42->0.40, sea_refl_rb_cap
# 0.44->0.40. Face sat 0.097->0.096, R-B std 11.56->
# 12.01, teal near 1.13->1.07 central 0.36->0.34;
# slate/teal nearshore band still visible on crop.
# Gates: cream 19.05<=20, lavender 0.38<0.5, gradient
# 2.411>=2.3, teal 1.07/0.34<2, dark 14.47<=15.
# Trials: t1 strong (band (0.66,0.33,0.21), mid
# (0.46,0.33,0.30), zenith ss(0.055,0.34), haze 0.20,
# rim 0.85/0.50, chroma 1.22, desat 0.12/0.36) cream
# 21.02 FAIL sea cream 6.52, lavender 2.35 FAIL, rim
# bright ring; t2 cream 20.66 lavender 0.63 FAIL; t3
# lavender 0.38 cream 21.10 FAIL; t4 dark band plateau
# cream 21.99 FAIL (B-drop diagnosis above); t5
# B-preserving band (0.50,0.36,0.33)/chroma 1.08 cream
# 13.12 all pass but pale; t6 FINAL above.
# 9 new preset fields, sync --preset-v22 zero drift
# tri+Metal, older presets name drift by value, no
# NOT_FOUND/None. glslangValidator vert+frag +
# spirv-val pass, OpenGL vert+frag glslangValidator
# pass not rendered. Still NOT photo-real; owner
# judges v24, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED, native Shader.metal synced
# as text not compiled, real GPU NOT_VERIFIED.
# Metrics advance26 m8_v24_metrics.json.
# v23 look pass (2026-12-26 twenty-fifth cut, preset v21):
# (1) flat orange coin sun governance: disc-internal
# glow gradient sun_disc_col += sun_disc_glow_color
# (1.0,0.58,0.26)*sun_disc_glow_strength 0.42*
# pow(sun_mu,sun_disc_glow_exp 2.2), limb curve
# steepened sun_limb_lift 0.30->0.24 / sun_limb_exp
# 0.50->0.85, sun_disc_strength 2.18->2.22, floor
# sun_limb_floor 0.64->0.62, vertical atmospheric
# extinction sun_vgrad=clamp(0.5+(dir.y-SUN_DIR.y)*
# sun_disc_vgrad_scale 79.0,0,1), disc *= (1-
# sun_disc_vgrad_strength 0.18*(1-sun_vgrad)) *
# mix((1.0,0.68,0.48),(1,1,1),sun_vgrad) fixed channel
# ratios (lower limb dimmer/redder: top half lum
# 193.2 hue38.0 vs bottom 183.5 hue35.5). Core 5x5
# (242,192,84) hue41.1 sat0.65 -> (243,202,110)
# hue41.7 sat0.55, r4-8 (240,180,85) hue37.0, core
# lum drop to r4-8 4.05->15.35 (modelled gradient,
# no longer flat), hue gap 1.85->4.65deg, r8-11
# feather lum 198 still above r4-8 187 (aureole dip,
# rim ring still reads sticker-ish on crop).
# (2) cream halo narrowed: broad glow lobes
# sun_glow_wide/mid/inner/core_strength
# 0.12/0.28/0.55/1.10 -> 0.09/0.20/0.44/0.85, energy
# into HG atmospheric forward-scattering lobe
# sun_fwd=sun_fwd_strength 0.0065*(1-sun_fwd_g
# 0.84^2)/(1+0.84^2-2*0.84*sd)^1.5, col +=
# SUN_COL*sun_fwd. Sun-box cream 43.98->41.20% of box,
# total cream 20.07->19.58% (sky 15.59->15.53, sea
# 3.02->2.58, sand 1.46); but px lum>=230 in sun box
# 14872->16521 (aureole core brighter) and the broad
# horizon cream sky band remains.
# (3) central slate wave face: reflection colour
# follows view-angle fresnel curve face_fcurve=
# pow(clamp(fres,0,1),sea_face_fres_exp 0.60),
# face_grad=clamp(face_grad*(1-sea_face_fres_grad_mix
# 0.38)+(1-face_fcurve)*0.38,0,1) (grazing warm
# horizon, steep cool zenith), face_lift*=
# mix(sea_face_fres_floor 0.78,1,face_fcurve) (was
# mix(0.90,1,fres)), compensated sea_face_refl_floor
# 0.72->0.82, sea_face_lum_floor 0.17->0.19,
# sea_face_refl_gain 1.04->1.10. Central dark<110
# 15.34->14.52% (<=16), face mean lum 157.9->159.6,
# teal near 1.11->1.13 central 0.35->0.36, slate/teal
# nearshore band still visible on crop.
# Gates: cream 19.58<=21, lavender 0.43<0.5, gradient
# 2.397>=2.3, teal 1.13/0.36<2, dark 14.52<=16.
# Trials: t1 stronger (glow 0.05/0.16/0.40/0.80, fwd
# 0.008/g0.86, limb 0.20/1.20, disc glow 0.55/exp3.0
# colour (1,0.62,0.34), vgrad 0.22, face fres_floor
# 0.66/grad_mix 0.45/refl_floor 0.78/gain 1.07):
# cream 19.32, sun-box cream 39.80 but lavender 0.55
# FAIL, central dark 16.78 FAIL, core washed pale
# (243,207,131) sat0.46 hue gap 5.01; t2 FINAL above.
# 9 new preset fields, sync --preset-v21 zero drift
# tri+Metal, --preset-v20 names 54, --preset-v19 74,
# --preset-v18 96, --preset-v17 176, no NOT_FOUND/
# None. glslangValidator vert+frag + spirv-val pass,
# OpenGL frag glslangValidator pass not rendered.
# Still NOT photo-real; owner judges v23, 4K not
# rendered. MSL/WGSL generated text only
# NOT_VERIFIED, native Shader.metal synced as text
# not compiled, real GPU NOT_VERIFIED.
# Metrics advance25 m8_v23_metrics.json.
# v22 look pass (2026-12-26 twenty-fourth cut, preset v20):
# (1) sun egg-yolk ring governance: limb curve lifted/
# smoothed sun_limb=sun_limb_lift 0.30+(1-0.30)*pow(
# sun_mu,sun_limb_exp 0.50) (was pow(mu,0.85) to zero
# at the limb), edge colour sun_disc_edge_color
# (0.93,0.115,0.024) pulled toward core sun_disc_color
# (1.0,0.150,0.030) (was deep orange-red
# (0.78,0.07,0.012) ring around yellow-orange
# (1.0,0.17,0.032) core), sun_disc_strength
# 2.25->2.18, brightness mix(sun_limb_floor 0.64,1,
# sun_limb) (was 0.50). Disc gradient continuous:
# core (242,192,84) hue 41.1, r4-8 (241,186,82) hue
# 39.3, hue gap 6.71->1.85deg, lum drop 15.55->4.05;
# disc now reads as a fairly flat uniform orange coin
# with soft feather into the unchanged cream halo.
# (2) foreground wide sand-dune bands: wind-streak
# wavelength scales with distance, wind_dist_scale=
# clamp(pow(sand_wind_dist_ref_m 11.0/max(t,2.0),
# sand_wind_dist_exp 0.55),1.0,sand_wind_dist_max
# 2.40) multiplies near streak coord + near ripple
# phase; coarse/fine streak coords + coarse ripple
# phase scale by wind_coarse_scale=mix(1,
# wind_dist_scale,sand_wind_coarse_dist_mix 0.85*
# wind_near_gate); coarse near weight
# sand_wind_coarse_near_weight 0.30->0.10, near weight
# sand_wind_near_weight 0.48->0.58, coarse ripple
# sand_ripple_coarse_near_scale 0.35->0.14, near
# ripple sand_ripple_near_amp 0.55->0.72. Near row-
# profile std 4.69->4.17, FFT HF (<12px) share
# 0.055->0.073, mid row-profile std 4.44->4.02;
# smooth wavy bands finer but still visible.
# (3) central dark<110 callback: wave-face reflection
# brightness up, face_lift base sea_face_refl_floor
# 0.62->0.72, face_col=face_sky*(max(refl_lum,
# sea_face_lum_floor 0.17)/face_lum)*
# sea_face_refl_gain 1.04 (was refl_lum*0.94, no
# floor), face_lift*=mix(sea_face_fres_floor 0.90,1,
# fres)*(1+(slope_n0-0.5)*sea_face_slope_var 0.48)
# (was 0.85/0.72). Central dark<110 18.04->15.34%
# (<=17), cream 20.70->20.07% (<=22), lavender 0.44,
# gradient 2.418, teal near 1.11/central 0.35.
# Trials: t1 dist exp 0.38/max 1.85/coarse_mix 0.65/
# coarse weight 0.18/ripple scale 0.22/near weight
# 0.52 (gates pass, dark<110 15.34, cream 20.11) but
# broad bands still dominant; t2 FINAL above.
# 6 new preset fields, sync --preset-v20 zero drift
# tri+Metal, --preset-v19 names 40, --preset-v18 60,
# --preset-v17 148. Still NOT photo-real; owner
# judges v22, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED, native Shader.metal synced
# as text not compiled, real GPU NOT_VERIFIED.
# Metrics advance24 m8_v22_metrics.json.
# v21 look pass (2026-12-26 twenty-third cut, preset v19):
# (1) sun disc core orange + limb darkening: disc is no
# longer additive over the cream sky/glow (ACES-clipped
# to pale cream, core 5x5 (249,246,236) R-B 13) but
# blended col=mix(col,sun_disc_col,sun_disc*
# sun_disc_blend 0.96); sun_disc_col=mix(
# sun_disc_edge_color (0.78,0.07,0.012) deep orange-red,
# sun_disc_color (1.0,0.17,0.032) bright orange,
# sun_limb)*sun_disc_strength 2.25 (was additive
# (1.0,0.42,0.16)*5.5), sun_limb=pow(sun_mu,
# sun_limb_exp 0.85), sun_mu=sqrt(1-(1-sd)/(1-
# sun_disc_edge_hi)) disc-normalised limb cosine,
# brightness mix(sun_limb_floor 0.50,1,sun_limb).
# Core 5x5 (242,197,85) hue 42.9 sat 0.648 R-B 157,
# annulus r4-8 (237,173,76) hue 36.2, r8-11 feather/
# halo mixes back to cream (234,182,129).
# (2) foreground sand scale down: near wind-streak layer
# sand_wind_near_freq 9.50 gated by wind_near_gate=
# exp(-max(t-sand_wind_near_start_m 11.0,0)*
# sand_wind_near_decay 0.14); streak coarse weight
# 0.72->sand_wind_coarse_near_weight 0.30 in the gate
# plus (wind_near-0.5)*sand_wind_near_weight 0.48*gate;
# near ripple phase sand_ripple_near_freq 7.20 at
# sand_ripple_near_amp 0.55*gate, coarse ripple scaled
# mix(1,sand_ripple_coarse_near_scale 0.35,gate). Near
# band row-profile std 6.20->4.69, FFT HF (<12px) energy
# share 0.027->0.055, mean|dy| 16.329->16.566; broad
# wavy dune bands reduced but still dominant.
# (3) central slate wave-face: face-lift target no
# longer neutral refl_lum grey but sky-gradient
# reflection face_sky=mix(sea_face_sky_horizon
# (0.47,0.385,0.335), sea_face_sky_zenith
# (0.325,0.335,0.37), face_grad=smoothstep(
# sea_face_grad_lo 0.02,sea_face_grad_hi 0.42,refl.y))
# + dispersion offset (0.145,0,0.035)*face_disp
# (fixed horizon-zenith channel differences; R sampled
# lower/warmer, B higher/cooler), face_disp=
# sea_face_dispersion 0.18*(0.5+0.5*face_patch),
# face_col=face_sky*(refl_lum/face_lum)*
# sea_face_refl_gain 0.94, face_lift modulated by
# mix(sea_face_fres_floor 0.85,1,fres)*(1+(slope_n0-
# 0.5)*sea_face_slope_var 0.72). Central face R-B std
# 11.42->12.50, R-B grad |dx| 1.92->2.12 |dy|
# 6.45->7.36, warm px R-B>40 1.06->1.31%; slate/teal
# band remains, central dark<110 16.24->18.04% worse.
# Trials: t1 face horizon (0.66,0.40,0.26) gain 0.96
# fres floor 0.70 dispersion 0.30 (cream 25.16 over
# <=22, sea cream 7.95), t2 horizon (0.52,0.40,0.32)
# gain 0.90 fres 0.80 (cream 22.25 still over), t3
# FINAL above cream 20.70. 19 new preset fields, sync
# --preset-v19 zero drift tri+Metal, --preset-v18
# names 44, --preset-v17 names 132. Still NOT
# photo-real; owner judges v21, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED, native
# Shader.metal synced as text not compiled, real GPU
# NOT_VERIFIED. Metrics advance23 m8_v21_metrics.json.
# v20 look pass (2026-12-26 twenty-second cut, preset v18):
# (1) left-reef flat white foam block / paste feel: foam
# thickness noise foam_thick fbm foam_thick_freq 3.20,
# gate smoothstep(foam_thick_lo 0.32, foam_thick_hi 0.72,
# foam_thick*foam_thick_noise_weight 0.55 + foam_tex*
# (1-0.55)) scales every foam alpha by
# mix(foam_thin_alpha_floor 0.58,1,gate) (wash/water/
# ring; Metal wash/lead-breaker/ring equivalents) and
# tints thin foam toward wet-sand foam_wet_tint
# (0.52,0.40,0.30) via foam_col=mix(tint,white,
# mix(foam_wet_tint_floor 0.52,1,gate)) so thin foam
# transmits wet sand instead of opaque paste.
# (2) wind-streak corduroy regularity: direction field
# bent by wind_bend fbm sand_wind_bend_freq 0.22
# (z offset wind_bend*sand_wind_bend_amp 0.80, x/fine/
# ripple offsets are fixed multiples 0.42/0.54/1.62/
# 1.80 of the same amp) and streak frequency jittered
# by wind_fjit=1+(fbm sand_wind_fjit_freq 0.16-0.5)*
# sand_wind_freq_jitter 0.70 multiplying both streak
# coords. (3) washed sun: glow lobes layered
# sun_glow_wide/mid/inner/core_strength 0.14/0.30/1.5/
# 2.8 -> 0.12/0.28/0.55/1.10 (wide wash slightly down,
# inner/core wash cut hard so the disc edge survives),
# disc edge sun_disc_edge_lo/hi 0.99988/0.99997 ->
# 0.99992/0.99998 (smaller, sharper), sun_disc_color
# (1.0,0.70,0.42)->(1.0,0.42,0.16), sun_disc_strength
# 16.0->5.5 (no longer ACES-clipped
# to white), limb factor mix(sun_limb_floor 0.72,1,
# sun_disc). Cloud/composition/ACES/rocks untouched;
# sky changes only near the sun. Trials + metrics in
# preset v18 note / advance22 m8_v20_metrics.json.
# Still NOT photo-real (see metrics visual_inspection);
# owner judges v20, 4K not rendered. MSL/WGSL generated
# text only NOT_VERIFIED.
# v19 look pass (2026-12-26 twenty-first cut, preset v17):
# (1) waterline flat-white foam patches: foam_chip fbm
# freq foam_chip_freq 24.0 jitters every foam threshold
# by (foam_chip-0.5)*foam_chip_amp 0.80 (shore/crest/
# ring/wash; Metal lead/breaker/ring equivalents) so
# patch shapes break into lace/holes instead of slabs,
# foam_tex gains chip*0.65 with offset -0.88 (sand ring
# -0.58) so internal shade stops saturating to flat
# white, foam_alpha_max 0.74->0.68. (2) mid/far sand
# over-flat: anisotropic warped wind-streak noise
# (sand_wind_freq 2.40 / sand_wind_fine_freq 6.50,
# diagonal, warp fbm 0.14) modulates albedo by
# sand_wind_albedo_amp 0.30 and ripple normal by
# sand_wind_normal_amp 0.50, wind_fade=(1-wet*0.35)*
# clamp(1.15-fp*22,0.35,1) so streaks survive into the
# mid/far field instead of dying with grain_fade;
# sand_ripple_floor 0.25->0.40. (3) central slate
# wave-face hard edge: water normal blended back toward
# the pre-slope-detail base normal by
# sea_face_normal_soften 0.50*smoothstep(0.25,0.75,
# face_patch) (face_patch computed before slope detail
# in both sources), face-lift gate sea_face_patch_lo/hi
# 0.32/0.68->0.22/0.78, trough gate
# sea_trough_gate_lo/hi -0.08/0.16->-0.16/0.26.
# Sky/cloud/composition/ACES/rocks untouched, top third
# pixel-identical to v18. Trials + metrics in preset
# v17 note / advance21 m8_v19_metrics.json. Still NOT
# photo-real: foam still reads as paste in places and
# flat white remains under the left rock, far wet sand
# still a fairly flat tan band, central slate patches
# and a teal crest segment remain (edges softer), rocks
# vein-cracked blobs, far rocks float, cloud slabs, sky
# wash, washed sun; owner judges v19, 4K not rendered.
# MSL/WGSL generated text only NOT_VERIFIED.
# v18 look pass (2026-12-26 twentieth cut, preset v16):
# (1) foam chunky slabs: fine foam layer foam_fine fbm
# freq foam_fine_freq 13.0 added at foam_fine_weight 0.30
# to every foam threshold (shore/crest/ring/wash, Metal
# lead/breaker equivalents) with widened feather edges
# (shore 0.58/1.08->0.66/1.24, crest preset edge
# 0.48/0.95->foam_crest_edge_lo/hi 0.60/1.10, ring
# 0.30/0.75->0.42/0.93, wash 0.32/0.78->0.44/0.96),
# internal shading foam_shade=foam_shade_floor 0.55+
# foam_shade_amp 0.45*foam_tex (tex=lace+bubble*0.60+
# foam_fine*0.60-0.55 clamped) so foam is no longer flat
# 0.93 white, alpha cap foam_alpha_max 0.74 on foam+wash.
# (2) near-sand pebbles: sand_grain_scale_m 0.052->0.027
# (footprint fade numerator tied to it), grain normal
# sand_grain_normal_amp 1.15->0.72, sand_grain_tilt
# 0.8->0.38, crevice/dome sand_edge_floor/amp 0.70/0.30
# sand_dome_base/amp 0.90/0.18, sand_fine_amp 0.17 (fine
# hash cell 0.016->0.009), normal distance curve
# grain_norm=grain_fade*exp(-max(t-sand_normal_start_m
# 5.0,0)*sand_normal_decay 0.05), sand_hf_start_m 5.5
# sand_hf_decay 0.070 sand_palette_floor 0.38
# sand_ripple_floor 0.25, glint 3.2->2.6.
# (3) central dark spot: glitter path widened again --
# sea_slope_detail_freq 2.30 amp 2.3, sea_slope_low_amp
# 1.25, sea_slope_aniso_x 1.65, sea_glitter_rough_near/
# far 0.075/0.30 sea_glitter_strength 13.5 plus wide GGX
# lobe sea_glitter_wide_strength 2.8 at rough*
# sea_glitter_wide_rough_mult 3.0, sea_face_refl_floor
# 0.62 over sea_face_patch_lo/hi 0.32/0.68,
# sea_sss_patch_floor 0.32 sea_sss_strength 0.60.
# Sky/cloud/composition/ACES/rocks untouched, top third
# pixel-identical to v17. Trials + metrics in preset v16
# note / advance20 m8_v18_metrics.json. Still NOT
# photo-real: central slate wave-face patches remain
# (segmented, glitter sheen over), foam still flat white
# patches in places, mid/far sand flat with faint
# banding, rocks vein-cracked blobs, far rocks float,
# cloud slabs, sky wash; owner judges v18, 4K not
# rendered. MSL/WGSL generated text only NOT_VERIFIED.
# v17 look pass (2026-12-26 nineteenth cut, preset v15):
# (1) central dark wave-face band: two extra slope-detail
# octaves on the water normal (freq 1.90 amp 2.0 decay
# 0.016 + low freq 0.45 amp 1.1 decay 0.010, x-aniso
# 1.35 both, glitter path widened), glitter GGX rough
# near/far 0.028/0.20->0.055/0.24 strength 10->12,
# trough face-lift toward neutral refl_lum*(0.99,1,1.01)
# by sea_face_refl_floor 0.50*trough*smoothstep(0.38,
# 0.72,face_patch fbm freq 0.30), SSS patch-gated
# mix(sea_sss_patch_floor 0.40,1,smoothstep(0.35,0.70,
# face_patch)) and sea_sss_strength 0.78->0.66.
# (2) rock flat-bottom float: xz-extruded base disp
# (fbm freq rock_base_disp_freq 1.35 amp 0.62, gated
# 1-smoothstep(-0.15,0.85,p.y)), disp gate lo
# -0.6->rock_disp_gate_lo -1.10, hit floor
# -0.08->rock_hit_floor_y -0.55, base AO/wet edge
# wobbled by base_wob (rock_base_ao_wobble 0.55),
# rock_base_ao_floor 0.62->0.74, ground shadow
# 0.12->rock_ground_shadow_strength 0.22, foam line
# broken by foam_break mix(foam_break_floor 0.10,1,
# smoothstep(foam_break_lo 0.42,foam_break_hi 0.78,
# fbm freq foam_break_freq 0.62)) on ring/shore/wash,
# foam bubble hash cells -> smooth fbm/foam_bubbles
# at foam_bubble_freq 6.0. (3) sand grain noise:
# grain_fade = fade*exp(-max(t-sand_hf_start_m 7.0,0)*
# sand_hf_decay 0.055) drives fine/edge/dome/normal/
# glint/micro, palette mixed toward mean by
# mix(sand_palette_floor 0.35,1,grain_fade), ripple
# by mix(sand_ripple_floor 0.12,1,grain_fade).
# Trials: t1 slope+face-lift(sky_refl)+sand+foam0.25
# (cream 24.50 teal 6.18/3.69 mauve back 4.00/1.69),
# t2 neutral face-lift 0.42 + ripple fade + foam 0.10
# (cream 22.64 mauve 0 but nearshore teal 6.17 over
# <6), t3 low slope octave + SSS patch gate/0.66 +
# hit floor -0.55 (teal 1.97/0.85, dark<110 central
# back to 21.13), t4 face-lift 0.50 slope_lamp 1.1
# base AO 0.74/wet wobble ground shadow 0.22 smooth
# bubble FINAL. Result vs v16 in preset v15 note /
# advance19 metrics. Still NOT photo-real: dark slate
# face patches + teal crest segments remain centre,
# rocks smooth vein-cracked blobs, far rocks still
# flat-bottom over water, foam chunks, near sand
# pebble-like, cloud slabs, sky wash; owner judges
# v17, 4K not rendered.
# v16 look pass (2026-12-26 eighteenth cut, preset v14):
# (1) dark teal trough strip: deep mixed toward neutral
# slate sea_trough_color (0.028,0.042,0.050) by
# sea_trough_mix 0.80*(1-smoothstep(-0.08,0.16,wave_h)),
# SSS desaturated (0.020,0.072,0.066) strength 0.78.
# (2) grey-mauve reflection: roughness-layered desat
# mix(0.16,0.42,clamp(t/900)) toward lum*(0.99,1,1.01)
# + mauve G-lift 0.28*max(min(R,B)-G,0) after v13 warm
# suppression. (3) rock grounding: contact AO core
# 0.45/ss(-0.25,0.50) * skirt 0.80/ss(0.10,1.70) (was
# single 0.76/ss(-0.2,0.75)) + rock base AO
# mix(0.62,1,ss(-0.10,0.60,p.y)). Trials: t1 desat
# 0.12/0.38 tint(0.97,1,1.04) lift0.50 trough0.65
# contact0.55/0.84 base0.70 (cream 26.50 mauve near
# 6.70->0 but teal near 8.53->9.60 over <8 gate),
# t2 lift0.28 tint(0.99,1,1.01) desat0.16/0.42
# trough0.80 SSS desat (cream 26.33 teal 4.64/2.51),
# t3 contact0.45/0.80 base0.62 final. Result vs v15
# (baseline recomputed exact): cream 29.53->26.28
# (<=32, sea rows 7.80->4.76), lavender 0.411 (<0.5),
# gradient 2.352 (>=2.3), shadow R-B +3.69, nearshore
# teal 8.53->4.64 (<8), central 5.32->2.51, mauve px
# near 6.70->0 central 5.25->0 sea-rows 11.17->3.66,
# rock grad 4.594->4.595 / 3.762->3.749, contact-below
# lum 56.4->53.4 / 119.7->114.7, mean lum
# 152.39->152.19. Still NOT photo-real: dark slate-
# teal wave-face strip remains centre/right thinner,
# rocks flat-bottom floaty over bright foam line,
# vein-loop cracks, cloud slabs, sky wash; owner
# judges v16, 4K not rendered.
# v15 look pass (2026-12-26 seventeenth cut, preset v13):
# (1) central teal crest-band governance: SSS intensity
# gated by wave height -- gate = sea_sss_gate_floor 0.10
# + 0.90*smoothstep(sea_sss_gate_lo 0.06, sea_sss_gate_hi
# 0.32, wave_h), sea_sss_strength 0.90 (pre-v13 linear
# crest=clamp(h*1.6+0.25) at strength 1.0 tri / 1.1
# Metal; troughs/mid waves no longer paint teal, only
# real crests glow; Metal pow4 vs tri pow3 divergence
# unchanged). (2) rock albedo crack network: dual-scale
# iso-contour cracks rock_crack_freq_lo/_hi 1.15/3.4,
# width 0.016/0.011, hi_weight 0.55, albedo_strength
# 0.32 (was single fbm(p*1.35) contour w0.014 s0.38) +
# rock_crack_ao_strength 0.30 multiplying rock AO.
# (3) cream callback, sea-reflection warm suppression:
# sea_refl_cloud_tint_mix 0.50->0.36, soft R-B cap
# sea_refl_rb_cap 0.44 (excess soft-gated
# smoothstep(-0.10,0.15), G cut sea_refl_warm_g_cut
# 0.35x to avoid mint/pink iso-contours). 16 new preset
# fields, sync --preset-v13 zero drift tri+Metal,
# --preset-v12 names 34 drift items. Sky/cloud/
# composition/ACES/sand untouched (top third
# pixel-identical to v14). Trials: t1 hard cap 0.40 +
# crack 0.85/2.6 albedo0.42/ao0.35 (cream 29.40 teal
# 8.61, mint bands + marble veins), t2 warm-excess cut
# G0.45 (cream 29.31 teal 8.35, pink contours), t3
# soft-gated cap0.44 G0.35 + crack 1.15/3.4 final.
# Result 1080 Vulkan llvmpipe vs v14: mean lum
# 153.04->152.39, cream 31.00->29.53% (<=32; sea-rows
# cream 9.26->7.80% of frame), lavender 0.411% (<0.5),
# gradient 2.352 (>=2.3), shadow R-B +3.69 (<=+8), lit
# R-B +28.40 (cloud metrics unchanged). Nearshore teal
# px 18.05->8.53% (<12), teal index -4.28->-6.88,
# central band rows600-760/cols700-1220 teal px
# 15.70->5.32%. Rock grad mean left 4.131->4.594
# right 3.257->3.762, grad@dark +21.8/+16.4%, rock
# mean lum -1.4/-0.8 (crack AO). Still NOT photo-real:
# dark teal trough strip remains centre-frame, rock
# cracks denser/finer yet vein-loop drawn-on, sea
# reflection greyer mauve-grey, cloud soft slabs, sky
# cream/lavender wash; owner judges v15.
# v14 look pass (2026-12-26 sixteenth cut, preset v12):
# (1) silver-lining softening: HG dual-lobe forward weight
# 0.72->0.66, forward g 0.72->0.64 (broader lobe), back g
# -0.32->-0.28, phase scale 3.4->2.9 (new preset fields
# cloud_hg_forward_weight/_g, cloud_hg_back_weight/_g,
# cloud_phase_scale; forward peak mu=1 about -54%, off-axis
# body roughly held). (2) nearshore teal-band governance:
# shallow colour (0.04,0.09,0.095)->(0.065,0.085,0.068),
# band curve pow(smoothstep, shallow_curve_exp=2.0) new
# field, shallow mix 0.22+0.18lace -> 0.18+0.22lace,
# crest-foam edge 0.55/0.85->0.48/0.95 (foam_crest_edge_
# lo/_hi new), sea_deep_color (0.006,0.045,0.075)->
# (0.008,0.04,0.06) and sea_sss_color (0.01,0.11,0.10)->
# (0.012,0.085,0.075) new fields (native Metal sss colour
# was (0.01,0.13,0.11), unified; exponent/coeff divergence
# there unchanged). (3) rock normal detail: single bump
# layer fbm(p*3.5)*0.5 -> three layers freq 0.90/3.5/11.0
# weights 1.10/0.65/0.40 (rock_bump_freq_lo/_mid/_hi,
# rock_bump_weight_lo/_mid/_hi new fields). Sky/cloud
# density/composition/ACES untouched. Result 1080 Vulkan
# llvmpipe vs v13: mean lum 154.90->153.04, cream
# 29.41->31.00% (<=36, up: sea desaturation removes blue
# from cream test), lavender 0.401->0.411% (<0.5),
# gradient 2.572->2.352 (>=2.2, down: silver softening
# cost), shadow R-B +4.36->+3.69 (<=+8), lit R-B
# +28.19->+28.40. Silver rim (bright px within 6px of
# dark cloud lum<110, top third): lum>=220 px 96->46,
# lum>=205 px 1195->1382 at mean 212.0->210.5 (wider,
# dimmer), bright215 share of top 15.02->9.46%, rim
# mean|dx| 0.896->0.858, top p99|dx| 14.44->13.47.
# Nearshore band (rows630-715 cols600-1320 lum<175):
# teal index (G+B)/2-R +3.49->-4.28, teal px
# 33.13->18.05%, mean sat 0.141->0.115, mean RGB
# (129.3,131.3,134.3)->(131.2,127.2,126.7). Rock boxes:
# grad mean left 3.953->4.131, right 3.145->3.257,
# grad@dark +2.2% both. Trials: t1 HG+shallow+foam+
# bump0.55/0.38/0.18 (teal index only +3.04, rock grad
# +1%), t2 +deep/sss fields, curve 2.0, bump
# 0.80/0.50/0.30, t3 bump 1.10/0.65/0.40 final.
# Still NOT photo-real: cloud soft blobby slabs, sky
# cream/lavender wash, rocks smooth pasted blobs with
# drawn-looking crack squiggles (albedo, untouched),
# teal crest strip reduced not gone; owner judges v14.
# v13 look pass (2026-12-26 fifteenth cut, preset v11): cloud
# colour-temperature separation, de-brown the cloud body.
# Diagnosis vs v12: shadowed cloud (top-third proxy lum<95,
# R-B<60) mean RGB (71.3,55.4,52.9) R-B +18.5, hue 79% in
# 0-30deg, cool hue (190-260) 0% -- shadow was residual
# orange direct + warm-taupe haze because cool ambient was
# scaled by (0.25+0.75*lt) and vanished in shadow. Levers,
# preset fields only (+1 new field cloud_ambient_shadow_
# floor): shadow floor 0.25->0.50 so cool ambient survives
# in shadow; ambient base (0.058,0.052,0.062)->(0.048,
# 0.058,0.082), ambient top (0.34,0.36,0.44)->(0.335,0.36,
# 0.405) blue-grey; haze (0.44,0.37,0.36)->(0.39,0.405,
# 0.43) cool aerial; cirrus shadow (0.42,0.35,0.34)->
# (0.37,0.385,0.42); sun tint desaturated toward warm
# white: base (0.65,0.27,0.15)->(0.80,0.46,0.30), top
# (0.92,0.585,0.38)->(0.99,0.73,0.54), cirrus lit (0.92,
# 0.565,0.42)->(0.98,0.71,0.55). Sky/density untouched.
# Trials: strong-cool first render shadow R-B -7.2 but
# lavender (top-third B>R+8) 16.96% -- a truly blue shadow
# over ~30% of the top third is incompatible with the
# <0.5% lavender gate, so cool push was walked back in
# 5 steps (16.96->7.01->1.26->0.46->0.43->0.40%).
# Result 1080 Vulkan llvmpipe: mean lum 152.25->154.90,
# cream 34.04->29.41% (<=36), lavender 0.024->0.401%
# (<0.5, residual all in top 60 rows: zenith gaps/cloud
# tops), gradient 2.359->2.572 (>=2.2), shadow mean RGB
# (67.9,62.1,63.5) R-B +18.47->+4.36, lit R-B +32.21->
# +28.19, shadow-lit R-B separation 13.7->23.8, cool hue
# share of saturated cloud-proxy pixels 0->9.4%. Cloud
# still soft blobby masses, sky still cream/lavender wash,
# not photo-real; owner judges v13.
# v12 look pass (2026-12-25 fourteenth cut, preset v10):
# darkness rolled back about half from v11 toward v10.
# Exact-half rollback of every v9 lever rendered first:
# mean lum 154.57 on target but cream 38.25% over the 36%
# cap, so rollback is uneven: sky_horizon
# (0.94,0.38,0.20)->(1.10,0.415,0.205), thr 1.03->1.05
# (warm/cream levers less), direct 1.88->2.02, sun_tint_top
# (0.88,0.55,0.36)->(0.92,0.585,0.38), cirrus_lit
# (0.86,0.53,0.40)->(0.92,0.565,0.42) (~half),
# cloud_ambient_top (0.29,0.31,0.39)->(0.34,0.36,0.44)
# full rollback (cool: lum without cream), sky_mid
# (0.44,0.31,0.27)->(0.50,0.35,0.31) brighter but cooler
# than v10's (0.54,0.34,0.28); extra blue is anti-cream
# compensation (exact-half sky_mid measured cream 37.09%).
# Result 1080 Vulkan llvmpipe: mean lum 152.25 (v11 145.04,
# v10 162.99, target ~154+-3), cream 34.04% (<=36%),
# lavender 0.024% (<0.5%), gradient 2.359 (>=2.2).
# v11 look pass (2026-12-25 thirteenth cut, preset v9): cream-sky
# governance -- cream share (full-frame lum601>170 and R>B+30)
# was 41.71% at v10, concentrated in the cloud-lower-edge /
# horizon band (rows 1-2 of 6 at 73-79% cream, lum~200).
# Levers, all preset fields: sky_horizon (1.30,0.45,0.20)->
# (0.94,0.38,0.20) final; first render
# (1.02,0.40,0.20) reached cream 34.60% (-7.11pp, short of
# target) so horizon/thr/direct strengthened once in-preset and sky_mid (0.54,0.34,0.28)->(0.44,0.31,0.27)
# darkened/desaturated (zenith untouched, lavender guard);
# cloud_shape_thr_offset 1.09->1.03 = effective coverage up
# (coverage literal stays 0.48, composition unchanged) so dark
# cloud bases cover more cream sky; cloud_ambient_top
# (0.34,0.36,0.44)->(0.29,0.31,0.39), cloud_sun_tint_top
# (0.96,0.62,0.40)->(0.88,0.55,0.36), cloud_direct_strength
# 2.15->1.88, cirrus_lit (0.98,0.60,0.44)->(0.86,0.53,0.40).
# Targets: cream -8pp or more, lavender <1%, gradient >= v10.
# v10 look pass (2026-12-25 twelfth cut, preset v8): cloud
# gradient recovery vs v9 -- inner billow coeff 0.90->1.55,
# edge erosion freq 0.050/0.070->0.060/0.084 coeff
# 1.40->1.55 (partway back toward v8 grain, not all the
# way); inner fbm coords rotated in the xz plane
# (+-0.013 cross terms, ~21 deg) to break the axis-aligned
# striping seen in the v9 upper-right dark cloud. Sky
# colours unchanged from v9 (lavender fix held). U_TIME
# time uniform added (twelfth cut, M9 per-frame re-render):
# Vulkan push constant / OpenGL uniform drive wave phase
# (PATCHES) and cloud drift (cloud_base_shape +6.0/+1.5
# m/s); WGSL/MSL generated text pins U_TIME=0.0 const
# (uniform binding not wired there, NOT_VERIFIED); native
# Shader.metal already had U.time. U_TIME=0 reproduces the
# v10 still exactly.
# v8 look pass (2026-12-25 tenth cut, preset v6): high-frequency
# edge-erosion layer in cloud_density -- fbm at 0.062/0.088
# (~16m/11m cells, ~3x the centred erosion freq), coeff 1.55,
# gated by a density band (rise -0.22->0.12, fall 0.50->1.05)
# so it only breaks the fringe: cloud interior and clear sky
# tend to zero weight, no whole-cloud noise. Centre 0.44 gives
# a slight net
# carve. Cheap density (light/shadow) unchanged, as with billow.
# ACES shoulder 2.43->2.58 via PATCHES (see there). Cloud
# composition/colour params unchanged from preset v5.
# v7 look pass (2026-12-25 ninth cut, preset v5): lower-edge
# cream pressed (base dark 0.52->0.40/height 0.45->0.52, ambient
# base + sun tint base deepened), billow freq 0.0026->0.0034,
# billow2 mult 2.7->3.9 remap 1.7->1.85, erosion freq up.
# v5 shape-field pass (2026-12-25 seventh cut, preset v3): shape
# threshold offset 1.14->1.09 (coverage literal stays 0.48), density
# slope 7->8.0, Worley billow contrast remap, centred erosion,
# bottom-heavy height profile (dark base), gamma 1.6->1.45, AO/ambient
# darkened de-pinked. Composition (slab/sun/coverage) unchanged.
# Reference features (no photo pixels copied): flat dark grey-violet
# bases, cauliflower billow tops, sharp silver lining toward the sun,
# wispy eroded shade edges, strong internal self-shadow contrast,
# orange-gold transmission near the sun / grey-violet far, cool blue
# grey tops, horizon compression + aerial haze, high cirrus layer,
# horizontal anisotropic stretch (no ball-cluster array).
CLOUD_DENSITY_GLSL = r"""
float worley3(vec3 p) {
  vec3 cell = floor(p);
  float f1 = 1e5;
  for (int k = -1; k <= 1; k++) {
    for (int j = -1; j <= 1; j++) {
      for (int i = -1; i <= 1; i++) {
        vec3 cc = cell + vec3(float(i), float(j), float(k));
        vec3 jit = vec3(hashf(ivec3(int(cc.x), int(cc.y), int(cc.z)) + ivec3(101, 0, 0)),
                        hashf(ivec3(int(cc.x), int(cc.y), int(cc.z)) + ivec3(0, 103, 0)),
                        hashf(ivec3(int(cc.x), int(cc.y), int(cc.z)) + ivec3(0, 0, 107)));
        float dist = length(p - (cc + jit));
        f1 = min(f1, dist);
      }
    }
  }
  return clamp(1.0 - f1, 0.0, 1.0);
}
float cloud_base_shape(vec3 p) {
  vec3 warp = vec3(fbm(p * 0.00045 + vec3(3.0), 2) - 0.5,
                   fbm(p * 0.00045 + vec3(13.0), 2) - 0.5,
                   fbm(p * 0.00045 + vec3(23.0), 2) - 0.5);
  vec3 q = p + FIELD_OFF + vec3(U_TIME * 6.0, 0.0, U_TIME * 1.5) + warp * vec3(520.0, 80.0, 380.0);
  vec3 aniso = vec3(q.x * 0.0016, q.y * 0.0038, q.z * 0.0016);
  float s1 = 0.62 * fbm(aniso, 3) + 0.38 * fbm(aniso * 3.3 + vec3(7.0), 2);
  float s2 = fbm(aniso * 0.62 + vec3(40.0), 2) * 0.96;
  return max(s1, s2);
}
float cloud_density(vec3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < -0.05 || hf > 1.05) return 0.0;
  float shape = cloud_base_shape(p);
  float shape_frag_n = fbm(vec3(p.x * 0.042, 151.0, p.z * 0.004), 2);
  shape = shape + (shape_frag_n - 0.54) * 0.14;
  float thr = (1.05 - COVERAGE) + hf * hf * 0.26;
  float dens = (shape - thr) * 8.0;
  if (dens < -0.35) return 0.0;
  vec3 bq = vec3(p.x * 0.0034, p.y * 0.0030, p.z * 0.0034);
  float billow = clamp((worley3(bq + FIELD_OFF * 0.0034) - 0.18) * 1.9, 0.0, 1.0);
  float billow2 = clamp((worley3(bq * 3.9 + vec3(5.0)) - 0.25) * 1.85, 0.0, 1.0);
  dens = dens + (billow - 0.45) * (0.40 + 2.0 * hf);
  dens = dens + (billow2 - 0.45) * 0.70 * hf;
  float tower = fbm(vec3(p.x * 0.0019, p.y * 0.0012 + 43.0, p.z * 0.0019), 2);
  dens = dens + (tower - 0.50) * 1.15 * smoothstep(0.08, 0.55, hf);
  float tower_core = smoothstep(0.60, 0.74, tower);
  dens = dens + tower_core * 0.76 * smoothstep(0.08, 0.55, hf);
  dens = dens * mix(0.88, 0.67, hf);
  float top_ero = fbm(vec3(p.x * 0.009, p.y * 0.009, p.z * 0.009) + vec3(41.0), 2);
  dens = dens - max(top_ero - 0.40, 0.0) * 1.40 * smoothstep(0.45, 0.85, hf) * (1.0 - 0.65 * tower_core);
  float hole_band = smoothstep(-0.30, 0.05, dens) * (1.0 - smoothstep(0.30, 0.75, dens));
  float hole_n = fbm(vec3(p.x * 0.045, p.y * 0.045, p.z * 0.045) + vec3(61.0), 2);
  dens = dens + hole_band * 1.30 * (hole_n - 0.42) * (0.35 + 0.65 * hf);
  dens = dens - (1.0 - tower_core) * 0.42 * smoothstep(0.08, 0.55, hf) * smoothstep(0.10, 0.60, dens);
  float tower_flank = 4.0 * tower_core * (1.0 - tower_core);
  float flank_n = fbm(vec3(p.x * 0.017, p.y * 0.017, p.z * 0.017) + vec3(71.0), 2);
  dens = dens - tower_flank * max(flank_n - 0.40, 0.0) * 1.52 * smoothstep(0.08, 0.55, hf);
  float ero = fbm(vec3(p.x * 0.021, p.y * 0.021, p.z * 0.021) + vec3(7.0), 2);
  dens = dens - (ero - 0.5) * (0.30 + 1.0 * hf);
  float edge_band = smoothstep(-0.22, 0.12, dens) * (1.0 - smoothstep(0.50, 1.05, dens));
  float edge_n = fbm(vec3(p.x * 0.060, p.y * 0.058, p.z * 0.060) + vec3(17.0), 2);
  dens = dens - (edge_n - 0.44) * 1.55 * edge_band;
  float inner_band = smoothstep(0.35, 0.90, dens);
  float inner_n = fbm(vec3(p.x * 0.034 + p.z * 0.013, p.y * 0.034, p.z * 0.034 - p.x * 0.013) + vec3(29.0), 2);
  dens = dens + (inner_n - 0.50) * 1.55 * inner_band;
  float lens_band = smoothstep(-0.35, -0.05, dens) * (1.0 - smoothstep(0.05, 0.35, dens));
  float lens_n = fbm(vec3(p.x * 0.036, 141.0, p.z * 0.004), 2);
  dens = dens + lens_band * (lens_n - 0.55) * 1.10 * (1.0 - smoothstep(0.40, 0.75, hf));
  float wing_band = smoothstep(-0.05, 0.08, dens) * (1.0 - smoothstep(0.30, 0.58, dens));
  float wing_n = fbm(vec3(p.x * 0.052, p.y * 0.034 + 163.0, p.z * 0.006), 2);
  dens = dens * mix(1.0, 1.00 + 0.00 * wing_n, wing_band * (1.0 - smoothstep(0.35, 0.70, hf)));
  dens = max(dens - 0.05, 0.0) * 1.06;
  dens = clamp(dens, 0.0, 1.3);
  float base_n = fbm(vec3(p.x * 0.006, 127.0, p.z * 0.006), 2);
  float base_frag_n = fbm(vec3(p.x * 0.030, 139.0, p.z * 0.004), 2);
  float base_mod_n = fbm(vec3(p.x * 0.004, 173.0, p.z * 0.0004), 2);
  float base_mod = 0.45 + 1.24 * base_mod_n;
  float base_flat = smoothstep(-0.035, 0.05, hf + (shape - 0.55) * 0.14 + ((base_n - 0.50) * 0.16 + (base_frag_n - 0.52) * 0.13) * base_mod + (base_mod_n - 0.66) * 0.26);
  float top_fade = 1.0 - smoothstep(0.82, 1.05, hf);
  dens = pow(clamp(dens / 1.3, 0.0, 1.0), 1.45) * 1.3;
  float dens_out = dens * base_flat * top_fade * mix(1.15, 1.0, smoothstep(0.0, 0.35, hf)) * 1.5;
  return 2.20 * tanh(dens_out / 2.20);
}
float cloud_density_cheap(vec3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < 0.0 || hf > 1.0) return 0.0;
  float shape = cloud_base_shape(p);
  float thr = (1.05 - COVERAGE) + hf * hf * 0.26;
  float dens = clamp((shape - thr) * 8.0, 0.0, 1.3);
  float dens_raw = (shape - thr) * 8.0;
  float cheap_hole = smoothstep(-0.30, -0.05, dens_raw) * (1.0 - smoothstep(0.05, 0.30, dens_raw));
  dens = dens + cheap_hole * 0.17 * (0.15 + 0.85 * hf);
  float cheap_tower = fbm(vec3(p.x * 0.0019, p.y * 0.0012 + 43.0, p.z * 0.0019), 2);
  float cheap_tower_core = smoothstep(0.60, 0.74, cheap_tower);
  dens = dens + cheap_hole * ((cheap_tower - 0.50) * 0.52 + cheap_tower_core * 0.35) * smoothstep(0.08, 0.55, hf);
  float cheap_lens_n = fbm(vec3(p.x * 0.028, 143.0, p.z * 0.004), 2);
  dens = dens + cheap_hole * (cheap_lens_n - 0.30) * 0.65 * smoothstep(0.08, 0.55, hf);
  dens = pow(clamp(dens / 1.3, 0.0, 1.0), 1.45) * 1.3;
  float base_flat = smoothstep(-0.01, 0.03, hf);
  return dens * base_flat * (1.0 - smoothstep(0.82, 1.05, hf)) * mix(1.15, 1.0, smoothstep(0.0, 0.35, hf)) * 1.5;
}
"""
SKY_MARCH_GLSL = r"""
vec3 sky_color(vec3 dir) {
  float h = clamp(dir.y, 0.0, 1.0);
  vec3 col = mix(vec3(0.79, 0.43, 0.32), vec3(0.537, 0.368, 0.320),
                 smoothstep(0.0, 0.014, h));
  col = mix(col, vec3(0.488, 0.346, 0.312), smoothstep(0.034, 0.070, h));
  col = mix(col, vec3(0.222, 0.208, 0.258), smoothstep(0.065, 0.34, h));
  float haze_var = fbm(vec3(dir.x * 6.0, dir.y * 22.0, dir.z * 6.0), 2);
  col = col * (0.92 + 0.16 * haze_var * (1.0 - smoothstep(0.0, 0.25, h)));
  col = col + vec3(0.85, 0.40, 0.22) * pow(1.0 - h, 10.0) * 0.09;
  float sky_lum = dot(col, vec3(0.299, 0.587, 0.114));
  col = mix(vec3(sky_lum), col, mix(1.0, 0.87, smoothstep(0.010, 0.080, h)));
  float sky_band_w = smoothstep(0.0, 0.004, h) * (1.0 - smoothstep(0.055, 0.11, h));
  float sky_band_lum = dot(col, vec3(0.299, 0.587, 0.114));
  col = mix(vec3(sky_band_lum), col, 1.0 - 0.14 * sky_band_w);
  col = col * (1.0 - 0.085 * sky_band_w);
  col = col * (1.0 - 0.12 * smoothstep(0.03, 0.30, h));
  float sd = max(dot(dir, SUN_DIR), 0.0);
  col = col + SUN_COL * (pow(sd, 10.0) * 0.055 + pow(sd, 200.0) * 0.044 + pow(sd, 1100.0) * 0.040 + pow(sd, 4200.0) * 0.055);
  float sun_fwd = 0.00010 * (1.0 - 0.98 * 0.98) / pow(1.0 + 0.98 * 0.98 - 2.0 * 0.98 * sd, 1.5);
  col = col + SUN_COL * sun_fwd;
  vec3 sun_refr_dir = normalize(vec3(dir.x, SUN_DIR.y + (dir.y - SUN_DIR.y) * 1.18, dir.z));
  float sd_disc = max(dot(sun_refr_dir, SUN_DIR), 0.0);
  float sun_disc = smoothstep(0.99991, 0.99995, sd_disc);
  float sun_mu = sqrt(clamp(1.0 - (1.0 - sd_disc) / (1.0 - 0.99995), 0.0, 1.0));
  float sun_limb = 0.08 + 0.92 * pow(sun_mu, 1.15);
  vec3 sun_disc_col = mix(vec3(0.97, 0.13, 0.03), vec3(1.0, 0.155, 0.020), sun_limb) * 5.70 * mix(0.76, 1.0, sun_limb);
  sun_disc_col = sun_disc_col + vec3(1.0, 0.45, 0.17) * 1.55 * pow(sun_mu, 3.60);
  float sun_moat_w = 1.0 - smoothstep(0.62, 0.92, sun_mu);
  sun_disc_col = sun_disc_col + vec3(1.0, 0.55, 0.24) * 0.76 * sun_moat_w;
  float sun_vgrad = clamp(0.5 + (dir.y - SUN_DIR.y) * 79.0, 0.0, 1.0);
  sun_disc_col = sun_disc_col * (1.0 - 0.24 * (1.0 - sun_vgrad)) * mix(vec3(1.0, 0.68, 0.48), vec3(1.0, 1.0, 1.0), sun_vgrad);
  float sun_lower = clamp((SUN_DIR.y - dir.y) * 55.0, 0.0, 1.0);
  sun_disc_col = sun_disc_col * (1.0 - 0.13 * sun_lower * sun_lower) * mix(vec3(1.0, 1.0, 1.0), vec3(1.0, 0.72, 0.55), 0.13 * sun_lower);
  sun_disc_col = mix(col * 0.92, sun_disc_col, 1.0 - 0.55 * (1.0 - pow(sun_mu, 0.45)));
  col = mix(col, sun_disc_col, sun_disc * 0.96);
  float sun_edge_scatter_w = exp(-max(0.99995 - sd_disc, 0.0) / 0.000032) * (1.0 - sun_disc);
  col = col + vec3(1.0, 0.42, 0.18) * 0.09 * sun_edge_scatter_w;
  return col;
}
float hg_phase(float mu, float g) {
  float den = 1.0 + g * g - 2.0 * g * mu;
  return (1.0 - g * g) / (den * sqrt(max(den, 0.001)));
}
vec4 march_clouds(vec3 ro, vec3 dir, float jitter) {
  if (dir.y < 0.006) return vec4(0.0);
  float t0 = (SLAB_LO - ro.y) / dir.y;
  float t1 = (SLAB_HI - ro.y) / dir.y;
  t1 = min(t1, 3800.0);
  if (t1 <= t0) return vec4(0.0);
  float dt = (t1 - t0) / float(MARCH_STEPS);
  float mu = dot(dir, SUN_DIR);
  float phase = (0.66 * hg_phase(mu, 0.64) + 0.34 * hg_phase(mu, -0.28));
  phase = phase / (4.0 * 3.14159265) * 2.9;
  vec3 acc = vec3(0.0);
  float trans = 1.0;
  float t = t0 + dt * jitter;
  for (int k = 0; k < MARCH_STEPS; k++) {
    vec3 p = ro + dir * t;
    float dens = cloud_density(p) * mix(1.0, 0.03, smoothstep(0.9992, 0.99995, mu));
    if (dens > 0.004) {
      float lt = light_transmittance(p);
      float cloud_lt_sharp = pow(lt, 1.08);
      float hf = clamp((p.y - SLAB_LO) / (SLAB_HI - SLAB_LO), 0.0, 1.0);
      float cloud_top_w = smoothstep(0.38, 0.88, hf);
      float cloud_vert_w = smoothstep(0.04, 0.80, hf);
      vec3 ambient = mix(vec3(0.065, 0.062, 0.075), vec3(0.382, 0.362, 0.366), hf);
      float ao = exp(-dens * 2.0);
      ambient = ambient * (0.60 + 0.40 * ao);
      ambient = ambient * (1.0 + 0.75 * cloud_top_w * (1.0 - ao));
      ambient = ambient * mix(0.70, 1.0, cloud_vert_w);
      vec3 sun_tint = mix(vec3(0.80, 0.46, 0.30), vec3(0.99, 0.73, 0.54), hf);
      sun_tint = sun_tint * mix(vec3(1.0), vec3(0.88, 0.98, 1.14),
                                0.35 * (1.0 - cloud_vert_w));
      float powder = 1.0 - exp(-dens * dt * 0.10);
      vec3 direct = sun_tint * 2.02 * cloud_lt_sharp * phase * mix(0.35, 1.0, powder);
      vec3 cloud_top_lit = sun_tint * 0.54 * cloud_top_w * (0.35 + 0.65 * cloud_lt_sharp) * mix(0.35, 1.0, powder);
      vec3 cloud_bounce = vec3(0.55, 0.42, 0.34) * 0.06 * (1.0 - cloud_lt_sharp) * (1.0 - cloud_top_w);
      vec3 lit = direct + cloud_top_lit + cloud_bounce + ambient * (0.50 + 0.50 * cloud_lt_sharp);
      float cloud_mottle = fbm(vec3(p.x * 0.018, p.y * 0.008, p.z * 0.018) + vec3(53.0), 2);
      float cloud_inner_w = clamp(dens * 0.85, 0.0, 1.0) * (0.45 + 0.55 * cloud_top_w);
      lit = lit * (1.0 + (cloud_mottle - 0.39) * 1.38 * cloud_inner_w);
      float cloud_col = fbm(vec3(p.x * 0.005, 97.0, p.z * 0.005), 2);
      lit = lit * (1.0 + (cloud_col - 0.50) * 0.80 * cloud_inner_w);
      float thin_w = smoothstep(0.02, 0.10, dens) * (1.0 - smoothstep(0.30, 0.65, dens));
      float thin_n = fbm(vec3(p.x * 0.028, p.y * 0.028, p.z * 0.028) + vec3(103.0), 2);
      lit = lit * (1.0 + (thin_n - 1.735) * 2.00 * thin_w);
      float lens_lit_w = smoothstep(0.02, 0.10, dens) * (1.0 - smoothstep(0.55, 1.05, dens));
      float lens_lit_n = fbm(vec3(p.x * 0.048, p.y * 0.007, 137.0), 2);
      lit = lit * (1.0 + (lens_lit_n - 1.005) * 0.00 * lens_lit_w);
      lit = lit * (1.0 + 0.34 * (cloud_vert_w - 0.32) * cloud_inner_w * (0.35 + 0.65 * cloud_lt_sharp));
      vec3 cloud_temp_tint = mix(vec3(0.995, 1.00, 1.008), vec3(1.010, 1.00, 0.990), lt);
      lit = lit * cloud_temp_tint;
      lit = max(lit, vec3(0.0));
      float haze = 1.0 - exp(-t * 0.00032);
      lit = mix(lit, vec3(0.395, 0.395, 0.398), haze * 0.22);
      float alpha = 1.0 - exp(-dens * dt * 0.0116);
      acc = acc + trans * alpha * lit;
      trans = trans * (1.0 - alpha);
      if (trans < 0.02) break;
    }
    t = t + dt;
  }
  float cum_alpha = 1.0 - trans;
  vec3 cirrus_acc = vec3(0.0);
  float cirrus_alpha = 0.0;
  if (dir.y > 0.025) {
    float ct0 = (1350.0 - ro.y) / dir.y;
    float ct1 = (1650.0 - ro.y) / dir.y;
    ct1 = min(ct1, ct0 + 6000.0);
    float cdt = (ct1 - ct0) / 8.0;
    float ctrans = 1.0;
    float ct = ct0 + cdt * jitter;
    for (int k = 0; k < 8; k++) {
      vec3 p = ro + dir * ct;
      vec3 cq = vec3(p.x * 0.00032, p.y * 0.004, p.z * 0.0021);
      float wisp = fbm(cq + vec3(31.0), 3);
      float dens = clamp((wisp - 0.58) * 2.6, 0.0, 1.0);
      float alpha = 1.0 - exp(-dens * cdt * 0.00065);
      vec3 lit = mix(vec3(0.365, 0.382, 0.420), vec3(0.99, 0.705, 0.525),
                     pow(max(mu, 0.0), 3.0));
      cirrus_acc = cirrus_acc + ctrans * alpha * lit;
      ctrans = ctrans * (1.0 - alpha);
      ct = ct + cdt;
    }
    cirrus_alpha = 1.0 - ctrans;
  }
  vec3 total = cirrus_acc * (1.0 - cum_alpha) + acc;
  float alpha_total = cum_alpha + cirrus_alpha * (1.0 - cum_alpha);
  float horizon_fade = smoothstep(0.006, 0.032, dir.y);
  return vec4(total * horizon_fade, alpha_total * horizon_fade);
}
"""
def span_replace(text, start, end, new):
    i = text.index(start); j = text.index(end, i)
    return text[:i] + new.strip() + "\n" + text[j:]

def build():
    os.makedirs(OUT, exist_ok=True)
    glsl_body = patch(v1.GLSL_BODY, 3)
    glsl_body = span_replace(glsl_body, "float cloud_density(vec3 p) {",
                             "float light_transmittance", CLOUD_DENSITY_GLSL)
    glsl_body = span_replace(glsl_body, "vec3 sky_color(vec3 dir) {",
                             "float wave_height", SKY_MARCH_GLSL)
    # insert new code before aces (after cloud_shadow/ggx helpers exist:
    # shade_ground v1 sits before aces; new code uses ggx/cloud_shadow/
    # water_normal/wave_height/sky_color -- all defined before aces)
    marker = "vec3 aces(vec3 x) {"
    assert marker in glsl_body
    glsl_body = glsl_body.replace(marker, NEW_GLSL + "\n" + marker)
    assert "col = shade_ground(ro, dir);" in glsl_body
    glsl_body = glsl_body.replace("col = shade_ground(ro, dir);",
                                  "col = shade_scene(ro, dir);")
    # restrained lens flare before saturation mix
    sat = "col = mix(vec3(dot(col,"
    assert sat in glsl_body
    glsl_body = glsl_body.replace(sat, FLARE_GLSL + "  " + sat)

    def glsl_frag(flip, decl, time_decl):
        return f"const float FLIP = {flip};\n" + time_decl + v1.fill(glsl_body) + \
            f"\n{decl}\nvoid main() {{ o_color = vec4(render_scene(gl_FragCoord.xy), 1.0); }}\n"

    wgsl = patch(v1.WGSL_TMPL, 3)
    wgsl = span_replace(wgsl, "fn cloud_density(p: vec3<f32>) -> f32 {",
                        "fn light_transmittance", to_wgsl(CLOUD_DENSITY_GLSL))
    wgsl = span_replace(wgsl, "fn sky_color(dir: vec3<f32>) -> vec3<f32> {",
                        "fn wave_height", to_wgsl(SKY_MARCH_GLSL))
    wmarker = "fn aces(x: vec3<f32>) -> vec3<f32> {"
    assert wmarker in wgsl
    wgsl = wgsl.replace(wmarker, to_wgsl(NEW_GLSL) + "\n" + wmarker)
    assert "col = shade_ground(ro, dir);" in wgsl
    wgsl = wgsl.replace("col = shade_ground(ro, dir);",
                        "col = shade_scene(ro, dir);")
    wsat = "col = mix(vec3<f32>(dot(col,"
    assert wsat in wgsl
    wgsl = wgsl.replace(wsat, to_wgsl(FLARE_GLSL) + "  " + wsat)
    wgsl = ("const U_TIME: f32 = 0.0; // time uniform not wired"
            " in WGSL text (NOT_VERIFIED)\n"
            + brace_wgsl(v1.fill(wgsl).strip()) + "\n")
    assert_wgsl_braced(wgsl, "v2 wgsl")

    msl = patch(v1.MSL_TMPL, 3)
    msl = span_replace(msl, "static float cloud_density(float3 p) {",
                       "static float light_transmittance", to_msl(CLOUD_DENSITY_GLSL))
    msl = span_replace(msl, "static float3 sky_color(float3 dir) {",
                       "static float wave_height", to_msl(SKY_MARCH_GLSL))
    mmarker = "static float3 aces(float3 x) {"
    assert mmarker in msl
    msl = msl.replace(mmarker, to_msl(NEW_GLSL) + "\n" + mmarker)
    assert "col = shade_ground(ro, dir);" in msl
    msl = msl.replace("col = shade_ground(ro, dir);",
                      "col = shade_scene(ro, dir);")
    msat = "col = mix(float3(dot(col,"
    assert msat in msl
    msl = msl.replace(msat, to_msl(FLARE_GLSL) + "  " + msat)
    msl = v1.fill(msl).strip() + "\n"
    msl = msl.replace("constant float FLIP",
                      "constant float U_TIME = 0.0; // time uniform"
                      " not wired in MSL text (NOT_VERIFIED)\n"
                      "constant float FLIP", 1)

    _tag = os.path.basename(OUT.rstrip("/"))
    if not (_tag.startswith("v") and _tag[1:].isdigit()):
        _tag = "v2"
    html = v1.HTML_TMPL.replace("__WGSL__", wgsl)
    html = html.replace("tri_metal_1080.png", f"tri_metal_{_tag}_1080.png")
    html = html.replace("tri_metal_4k.png", f"tri_metal_{_tag}_4k.png")
    html = html.replace("tri_metal_8k.png", f"tri_metal_{_tag}_8k.png")
    html = html.replace("观海场景 — Metal 后端",
                        f"观海场景 {_tag}（逐粒沙+实心礁石）— Metal 后端")
    html = html.replace("tri_scene.wgsl", f"{_tag}/tri_scene.wgsl")

    files = {
        "tri_scene_vulkan.vert": v1.GLSL_VERT_VK,
        "tri_scene_vulkan.frag": "#version 450\n" + glsl_frag(
            "-1.0", "layout(location = 0) out vec4 o_color;",
            "layout(push_constant) uniform PushConsts "
            "{ float u_time; } pc;\n#define U_TIME pc.u_time\n"),
        "tri_scene_opengl.vert": v1.GLSL_VERT_GL,
        "tri_scene_opengl.frag": "#version 330 core\n" + glsl_frag(
            "1.0", "out vec4 o_color;",
            "uniform float u_time;\n#define U_TIME u_time\n"),
        "tri_scene.wgsl": wgsl,
        "tri_scene.metal": msl,
        f"tri_metal_webgpu_{_tag}.html": html,
    }
    for name, text in files.items():
        leftover = text
        for ok in ("@vertex", "@fragment", "@builtin", "@location"):
            leftover = leftover.replace(ok, "")
        assert "@" not in leftover, f"unfilled placeholder in {name}"
        for a, b in [("{", "}"), ("(", ")")]:
            assert text.count(a) == text.count(b), f"unbalanced in {name}"
        with open(os.path.join(OUT, name), "w") as fh:
            fh.write(text)
        print(f"wrote {name} {len(text)} bytes")
    # dialect sanity: no GLSL types left in WGSL new code region
    assert "vec3(" not in wgsl and "float " not in wgsl.split("fn hash21")[1]
    assert "sand_shade" in wgsl and "rock_sdf" in msl
    print("v2 params sun_dir=", tuple(round(x, 6) for x in v1.P["sun"]),
          "elev", v1.P["sun_elev_deg"], "az", v1.P["sun_az_deg"],
          "slab", v1.P["slab_lo"], v1.P["slab_hi"],
          "coverage", v1.P["coverage"],
          "res", v1.P["width"], "x", v1.P["height"], "fpx", FPX)


if __name__ == "__main__":
    build()
