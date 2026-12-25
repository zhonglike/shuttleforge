#!/usr/bin/env python3
"""Tri-backend same-scene shader generator (2026-12-25).

One parameter set -> four dialect sources of the SAME scene logic:
  Vulkan GLSL 450 / OpenGL GLSL 330 / WGSL (WebGPU->Metal on macOS)
  / native MSL text (uncompiled until Xcode on the owner Mac).

Scene: viewpoint over a beach at sunset -- dry/wet sand foreground with
sun streak, shoreline foam, ocean with GGX glitter + fresnel sky/cloud
reflection + crest foam, volumetric cloud slab ray march (>=48 view
steps, >=8 light steps, HG silver lining), sun disk + halo, ACES+sRGB.
This is the M11 sea-view anchor scene (full Diamond Beach panorama
paused by owner 2026-12-25); simplified analytic geometry, no formal
assets. Constants are injected from PARAMS into every dialect so the
backends cannot drift in parameters; algorithm text is mirrored.
"""
import math
import os
import sys

OUT = sys.argv[1] if len(sys.argv) > 1 else "docs/reports/tri-backend-20261225"
import os as _os
_W = int(_os.environ.get("TRI_W", "1920")); _H = int(_os.environ.get("TRI_H", "1080"))

P = dict(
    width=_W, height=_H,
    sun_elev_deg=5.2, sun_az_deg=-14.0,
    coverage=0.50, march_steps=64, light_steps=10,
    slab_lo=240.0, slab_hi=520.0,
    field_offset=(-1500.0, 0.0, 950.0),
    cam_h=6.0, shore_z=-26.0, fov_tan=0.4663, pitch=0.05,
)
el = math.radians(P["sun_elev_deg"]); az = math.radians(P["sun_az_deg"])
SUN = (math.sin(az) * math.cos(el), math.sin(el), -math.cos(az) * math.cos(el))
P["sun"] = SUN
P["aspect"] = P["width"] / P["height"]


def f(x):
    return f"{x:.6f}"


# ---------------------------------------------------------------- GLSL body
# Shared verbatim by Vulkan (450) and OpenGL (330); only the header and
# FLIP differ (Vulkan fragcoord origin top-left, GL bottom-left).
GLSL_BODY = r"""
const vec3 SUN_DIR = vec3(@SUN@);
const vec3 SUN_COL = vec3(1.0, 0.52, 0.26);
const float COVERAGE = @COVERAGE@;
const int MARCH_STEPS = @MARCH@;
const int LIGHT_STEPS = @LIGHT@;
const float SLAB_LO = @SLAB_LO@;
const float SLAB_HI = @SLAB_HI@;
const vec3 FIELD_OFF = vec3(@OFF@);
const float CAM_H = @CAM_H@;
const float SHORE_Z = @SHORE_Z@;

uint hash3(ivec3 p) {
  uint n = uint(p.x) * 1973u + uint(p.y) * 9277u + uint(p.z) * 26699u;
  n = (n << 13u) ^ n;
  return n * (n * n * 15731u + 789221u) + 1376312589u;
}
float hashf(ivec3 p) { return float(hash3(p) & 0xffffffu) / 16777216.0; }

float vnoise(vec3 p) {
  ivec3 i = ivec3(floor(p));
  vec3 fr = p - floor(p);
  vec3 u = fr * fr * (3.0 - 2.0 * fr);
  float n000 = hashf(i);                 float n100 = hashf(i + ivec3(1,0,0));
  float n010 = hashf(i + ivec3(0,1,0));  float n110 = hashf(i + ivec3(1,1,0));
  float n001 = hashf(i + ivec3(0,0,1));  float n101 = hashf(i + ivec3(1,0,1));
  float n011 = hashf(i + ivec3(0,1,1));  float n111 = hashf(i + ivec3(1,1,1));
  return mix(mix(mix(n000,n100,u.x), mix(n010,n110,u.x), u.y),
             mix(mix(n001,n101,u.x), mix(n011,n111,u.x), u.y), u.z);
}
float fbm(vec3 p, int oct) {
  float a = 0.5; float s = 0.0; float norm = 0.0;
  for (int k = 0; k < 4; k++) {
    if (k >= oct) break;
    s += a * vnoise(p); norm += a; a *= 0.5;
    p = p * 2.03 + vec3(17.3, 9.1, 5.7);
  }
  return s / norm;
}
float cloud_profile(float hf) {
  return smoothstep(0.0, 0.22, hf) * (1.0 - 0.75 * smoothstep(0.55, 1.0, hf));
}
float cloud_density(vec3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO)
           + (fbm(vec3(p.x * 0.0018, 4.0, p.z * 0.0018), 2) - 0.5) * 0.35;
  if (hf < 0.0 || hf > 1.0) return 0.0;
  float warp = vnoise(p * 0.0016 + vec3(11.0)) - 0.5;
  vec3 q = p + FIELD_OFF + vec3(warp * 300.0, warp * 60.0, warp * 220.0);
  float shape = fbm(q * 0.0016, 4);
  float thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  float dens = clamp((shape - thr) * 3.2, 0.0, 1.0);
  float ero = fbm(p * 0.013 + vec3(7.0), 2);
  dens = clamp(dens - 0.30 * ero * (1.0 - 0.6 * hf), 0.0, 1.2);
  return dens * cloud_profile(hf) * 1.4;
}
float cloud_density_cheap(vec3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < 0.0 || hf > 1.0) return 0.0;
  float shape = fbm((p + FIELD_OFF) * 0.0016, 2);
  float thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  return clamp((shape - thr) * 3.2, 0.0, 1.0) * cloud_profile(hf) * 1.4;
}
float light_transmittance(vec3 p) {
  float acc = 0.0; float dt = 26.0; float t = 0.0;
  for (int k = 0; k < LIGHT_STEPS; k++) {
    t += dt;
    acc += cloud_density_cheap(p + SUN_DIR * t) * dt;
    dt *= 1.55;
  }
  return exp(-acc * 0.012);
}
vec3 sky_color(vec3 dir) {
  float h = clamp(dir.y, 0.0, 1.0);
  vec3 col = mix(vec3(1.10, 0.38, 0.14), vec3(0.04, 0.10, 0.34),
                 pow(h, 0.30));
  col = mix(col, vec3(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30);
  float sd = max(dot(dir, SUN_DIR), 0.0);
  col += SUN_COL * (pow(sd, 6.0) * 0.12 + pow(sd, 60.0) * 0.85);
  col += SUN_COL * 10.0 * smoothstep(0.99935, 0.99965, sd);  // sun disk
  return col;
}
vec4 march_clouds(vec3 ro, vec3 dir, float jitter) {
  if (dir.y < 0.008) return vec4(0.0);
  float t0 = (SLAB_LO - ro.y) / dir.y;
  float t1 = (SLAB_HI - ro.y) / dir.y;
  t1 = min(t1, t0 + 3500.0);
  float dt = (t1 - t0) / float(MARCH_STEPS);
  float mu = dot(dir, SUN_DIR);
  float g = 0.55;
  float phase = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * mu, 1.5);
  phase = phase / (4.0 * 3.14159265) * 3.2;  // scaled HG, silver lining
  vec3 acc = vec3(0.0); float trans = 1.0;
  float t = t0 + dt * jitter;
  for (int k = 0; k < MARCH_STEPS; k++) {
    vec3 p = ro + dir * t;
    float dens = cloud_density(p);
    if (dens > 0.004) {
      float lt = light_transmittance(p);
      float hf = clamp((p.y - SLAB_LO) / (SLAB_HI - SLAB_LO), 0.0, 1.0);
      vec3 ambient = mix(vec3(0.16, 0.14, 0.26), vec3(0.50, 0.36, 0.44), hf);
      vec3 lit = SUN_COL * 3.4 * lt * phase + ambient * (0.30 + 0.70 * lt);
      float alpha = 1.0 - exp(-dens * dt * 0.012);
      acc += trans * alpha * lit;
      trans *= 1.0 - alpha;
      if (trans < 0.02) break;
    }
    t += dt;
  }
  float horizon_fade = smoothstep(0.008, 0.05, dir.y);
  return vec4(acc * horizon_fade, (1.0 - trans) * horizon_fade);
}
float wave_height(vec2 p) {
  float h = 0.0;
  h += 0.22 * sin(dot(p, vec2(0.06, 0.34)));
  h += 0.13 * sin(dot(p, vec2(-0.21, 0.68)) + 1.7);
  h += 0.06 * sin(dot(p, vec2(0.55, 1.35)) + 4.1);
  h += 0.03 * sin(dot(p, vec2(-1.4, 2.6)) + 2.3);
  return h;
}
vec3 water_normal(vec2 p, float dist) {
  float e = 0.35;
  float hx = wave_height(p + vec2(e, 0.0)) - wave_height(p - vec2(e, 0.0));
  float hz = wave_height(p + vec2(0.0, e)) - wave_height(p - vec2(0.0, e));
  vec3 n = normalize(vec3(-hx / (2.0 * e), 1.0, -hz / (2.0 * e)));
  float detail = exp(-dist * 0.012);
  if (detail > 0.02) {
    float n0 = fbm(vec3(p * 0.55, 3.0), 2);
    float nx = fbm(vec3((p + vec2(0.18, 0.0)) * 0.55, 3.0), 2);
    float nz = fbm(vec3((p + vec2(0.0, 0.18)) * 0.55, 3.0), 2);
    n = normalize(n + vec3((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) * detail);
  }
  return n;
}
float ggx(vec3 n, vec3 v, vec3 l, float rough) {
  vec3 h = normalize(v + l);
  float ndh = max(dot(n, h), 0.0);
  float ndl = max(dot(n, l), 0.0);
  float ndv = max(dot(n, v), 0.0);
  float a = rough * rough; float a2 = a * a;
  float den = ndh * ndh * (a2 - 1.0) + 1.0;
  float d = a2 / (3.14159265 * den * den);
  float k = rough * 0.5;
  float gv = ndv / (ndv * (1.0 - k) + k);
  float gl = ndl / (ndl * (1.0 - k) + k);
  return d * gv * gl / max(4.0 * ndv * ndl, 0.001);
}
float cloud_shadow(vec3 p) {
  float acc = 0.0;
  for (int k = 0; k < 4; k++) {
    float target_y = SLAB_LO + 60.0 + float(k) * 70.0;
    float t = (target_y - p.y) / SUN_DIR.y;
    acc += cloud_density_cheap(p + SUN_DIR * t);
  }
  return mix(0.35, 1.0, exp(-acc * 0.45));
}
vec3 shade_ground(vec3 ro, vec3 dir) {
  float t = -ro.y / dir.y;
  vec3 p = ro + dir * t;
  // one wave-height refinement on the water side
  float shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  float d = p.z - shore;  // >0 sand, <0 water
  float shadow = cloud_shadow(p);
  vec3 v = -dir;
  vec3 col;
  if (d < 0.0) {
    vec3 n = water_normal(p.xz, t);
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    vec3 refl = reflect(dir, n);
    refl.y = abs(refl.y);
    vec3 sky_refl = sky_color(refl);
    float cloud_tint = fbm(vec3(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2);
    sky_refl = mix(sky_refl, vec3(0.85, 0.45, 0.38),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.55) * fres);
    vec3 deep = vec3(0.008, 0.06, 0.09);
    float crest = clamp(wave_height(p.xz) * 1.6 + 0.25, 0.0, 1.0);
    vec3 sss = vec3(0.01, 0.11, 0.10) * crest *
               pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 1.15, 0.0, 1.0)) + sss;
    float rough = mix(0.06, 0.28, clamp(t / 900.0, 0.0, 1.0));
    col += SUN_COL * 3.0 * ggx(n, v, SUN_DIR, rough) *
           max(dot(n, SUN_DIR), 0.0) * shadow;
    // foam: shoreline lace + crest flecks
    float lace = fbm(vec3(p.x * 0.8, 5.0, p.z * 0.8), 3);
    float band = sin(d * 2.4 + lace * 5.0);
    float shore_foam = smoothstep(-4.5, -0.4, d) *
                       smoothstep(0.15, 0.75, band * 0.5 + lace * 0.7);
    float crest_foam = smoothstep(0.72, 0.95, crest) *
                       smoothstep(0.55, 0.8, lace);
    float foam = clamp(shore_foam + crest_foam * 0.7, 0.0, 1.0);
    col = mix(col, vec3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), foam);
  } else {
    float wet = 1.0 - smoothstep(2.0, 10.0, d);
    float grain = fbm(vec3(p.x * 5.0, 9.0, p.z * 5.0), 2);
    vec3 dry_albedo = vec3(0.52, 0.40, 0.28) * (0.88 + 0.2 * grain);
    vec3 wet_albedo = vec3(0.30, 0.22, 0.16) * (0.88 + 0.2 * grain);
    vec3 albedo = mix(dry_albedo, wet_albedo, wet);
    vec3 n = normalize(vec3((grain - 0.5) * 0.25 * (1.0 - wet), 1.0,
                            (fbm(vec3(p.x * 5.0 + 40.0, 9.0, p.z * 5.0), 2)
                             - 0.5) * 0.25 * (1.0 - wet)));
    float ndl = max(dot(n, SUN_DIR), 0.0);
    col = albedo * (SUN_COL * 1.6 * ndl * shadow +
                    vec3(0.22, 0.26, 0.38) * 0.55);
    // wet-sand sun streak + sky sheen
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    col += SUN_COL * 2.2 * ggx(n, v, SUN_DIR, 0.10) * ndl * shadow * wet;
    col += vec3(0.85, 0.42, 0.30) * fres * wet * 0.55 * shadow;
    // foam wash reaching onto the sand edge
    float lace = fbm(vec3(p.x * 0.8, 5.0, p.z * 0.8), 3);
    float wash = (1.0 - smoothstep(0.0, 1.6, d)) *
                 smoothstep(0.35, 0.8, lace + 0.25 * sin(d * 3.0));
    col = mix(col, vec3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), wash);
  }
  float fog = 1.0 - exp(-t * 0.0016);
  vec3 fog_col = mix(vec3(0.95, 0.45, 0.26), vec3(0.55, 0.32, 0.36),
                     clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}
vec3 aces(vec3 x) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14),
               0.0, 1.0);
}
vec3 to_srgb(vec3 c) {
  return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055,
             step(vec3(0.0031308), c));
}
vec3 render_scene(vec2 frag) {
  vec2 res = vec2(@W@, @H@);
  vec2 ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  vec3 ro = vec3(0.0, CAM_H, 0.0);
  vec3 dir = normalize(vec3(ndc.x * @ASPECT@ * @FOV_TAN@,
                            ndc.y * @FOV_TAN@ - @PITCH@, -1.0));
  vec3 col;
  if (dir.y > 0.0) {
    col = sky_color(dir);
    float jitter = fract(52.9829189 * fract(dot(frag, vec2(0.06711056, 0.00583715))));
    vec4 clouds = march_clouds(ro, dir, jitter);
    col = col * (1.0 - clouds.a) + clouds.rgb;
  } else {
    col = shade_ground(ro, dir);
  }
  col = mix(vec3(dot(col, vec3(0.2126, 0.7152, 0.0722))), col, 1.22);
  col = aces(col * 1.02);
  col = to_srgb(col);
  float dither = (hashf(ivec3(int(frag.x), int(frag.y), 13)) - 0.5) / 255.0;
  return clamp(col + dither, 0.0, 1.0);
}
"""

GLSL_VERT_VK = """#version 450
void main() {
  vec2 p = vec2(float((gl_VertexIndex << 1) & 2), float(gl_VertexIndex & 2));
  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
"""
GLSL_VERT_GL = """#version 330 core
void main() {
  vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
  gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
"""


def fill(tmpl):
    s = tmpl
    s = s.replace("@SUN@", ", ".join(f(x) for x in P["sun"]))
    s = s.replace("@COVERAGE@", f(P["coverage"]))
    s = s.replace("@MARCH@", str(P["march_steps"]))
    s = s.replace("@LIGHT@", str(P["light_steps"]))
    s = s.replace("@SLAB_LO@", f(P["slab_lo"]))
    s = s.replace("@SLAB_HI@", f(P["slab_hi"]))
    s = s.replace("@OFF@", ", ".join(f(x) for x in P["field_offset"]))
    s = s.replace("@CAM_H@", f(P["cam_h"]))
    s = s.replace("@SHORE_Z@", f(P["shore_z"]))
    s = s.replace("@W@", f(float(P["width"])))
    s = s.replace("@H@", f(float(P["height"])))
    s = s.replace("@ASPECT@", f(P["aspect"]))
    s = s.replace("@FOV_TAN@", f(P["fov_tan"]))
    s = s.replace("@PITCH@", f(P["pitch"]))
    return s


def glsl_frag(flip, out_decl):
    header = (f"const float FLIP = {flip};\n")
    return header + fill(GLSL_BODY) + \
        f"\n{out_decl}\nvoid main() {{ o_color = vec4(render_scene(gl_FragCoord.xy), 1.0); }}\n"


# ---------------------------------------------------------------- WGSL
# Mirrored translation of the GLSL body (same constants via fill()).
WGSL_TMPL = r"""
// Tri-backend scene -- WGSL for WebGPU (Chrome Dawn -> Metal on macOS).
// Same parameters/algorithm as tri_scene_vulkan.frag / tri_scene_opengl.frag.
const SUN_DIR: vec3<f32> = vec3<f32>(@SUN@);
const SUN_COL: vec3<f32> = vec3<f32>(1.0, 0.52, 0.26);
const COVERAGE: f32 = @COVERAGE@;
const MARCH_STEPS: i32 = @MARCH@;
const LIGHT_STEPS: i32 = @LIGHT@;
const SLAB_LO: f32 = @SLAB_LO@;
const SLAB_HI: f32 = @SLAB_HI@;
const FIELD_OFF: vec3<f32> = vec3<f32>(@OFF@);
const CAM_H: f32 = @CAM_H@;
const SHORE_Z: f32 = @SHORE_Z@;
const FLIP: f32 = -1.0;

fn hash3(p: vec3<i32>) -> u32 {
  var n: u32 = u32(p.x) * 1973u + u32(p.y) * 9277u + u32(p.z) * 26699u;
  n = (n << 13u) ^ n;
  return n * (n * n * 15731u + 789221u) + 1376312589u;
}
fn hashf(p: vec3<i32>) -> f32 {
  return f32(hash3(p) & 0xffffffu) / 16777216.0;
}
fn vnoise(p: vec3<f32>) -> f32 {
  let i = vec3<i32>(floor(p));
  let fr = p - floor(p);
  let u = fr * fr * (3.0 - 2.0 * fr);
  let n000 = hashf(i);
  let n100 = hashf(i + vec3<i32>(1, 0, 0));
  let n010 = hashf(i + vec3<i32>(0, 1, 0));
  let n110 = hashf(i + vec3<i32>(1, 1, 0));
  let n001 = hashf(i + vec3<i32>(0, 0, 1));
  let n101 = hashf(i + vec3<i32>(1, 0, 1));
  let n011 = hashf(i + vec3<i32>(0, 1, 1));
  let n111 = hashf(i + vec3<i32>(1, 1, 1));
  return mix(mix(mix(n000, n100, u.x), mix(n010, n110, u.x), u.y),
             mix(mix(n001, n101, u.x), mix(n011, n111, u.x), u.y), u.z);
}
fn fbm(p_in: vec3<f32>, oct: i32) -> f32 {
  var p = p_in;
  var a = 0.5; var s = 0.0; var norm = 0.0;
  for (var k = 0; k < 4; k++) {
    if (k >= oct) { break; }
    s += a * vnoise(p); norm += a; a *= 0.5;
    p = p * 2.03 + vec3<f32>(17.3, 9.1, 5.7);
  }
  return s / norm;
}
fn cloud_profile(hf: f32) -> f32 {
  return smoothstep(0.0, 0.22, hf) * (1.0 - 0.75 * smoothstep(0.55, 1.0, hf));
}
fn cloud_density(p: vec3<f32>) -> f32 {
  let hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO)
           + (fbm(vec3<f32>(p.x * 0.0018, 4.0, p.z * 0.0018), 2) - 0.5) * 0.35;
  if (hf < 0.0 || hf > 1.0) { return 0.0; }
  let warp = vnoise(p * 0.0016 + vec3<f32>(11.0)) - 0.5;
  let q = p + FIELD_OFF + vec3<f32>(warp * 300.0, warp * 60.0, warp * 220.0);
  let shape = fbm(q * 0.0016, 4);
  let thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  var dens = clamp((shape - thr) * 3.2, 0.0, 1.0);
  let ero = fbm(p * 0.013 + vec3<f32>(7.0), 2);
  dens = clamp(dens - 0.30 * ero * (1.0 - 0.6 * hf), 0.0, 1.2);
  return dens * cloud_profile(hf) * 1.4;
}
fn cloud_density_cheap(p: vec3<f32>) -> f32 {
  let hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < 0.0 || hf > 1.0) { return 0.0; }
  let shape = fbm((p + FIELD_OFF) * 0.0016, 2);
  let thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  return clamp((shape - thr) * 3.2, 0.0, 1.0) * cloud_profile(hf) * 1.4;
}
fn light_transmittance(p: vec3<f32>) -> f32 {
  var acc = 0.0; var dt = 26.0; var t = 0.0;
  for (var k = 0; k < LIGHT_STEPS; k++) {
    t += dt;
    acc += cloud_density_cheap(p + SUN_DIR * t) * dt;
    dt *= 1.55;
  }
  return exp(-acc * 0.012);
}
fn sky_color(dir: vec3<f32>) -> vec3<f32> {
  let h = clamp(dir.y, 0.0, 1.0);
  var col = mix(vec3<f32>(1.10, 0.38, 0.14), vec3<f32>(0.04, 0.10, 0.34),
                pow(h, 0.30));
  col = mix(col, vec3<f32>(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30);
  let sd = max(dot(dir, SUN_DIR), 0.0);
  col += SUN_COL * (pow(sd, 6.0) * 0.12 + pow(sd, 60.0) * 0.85);
  col += SUN_COL * 10.0 * smoothstep(0.99935, 0.99965, sd);
  return col;
}
fn march_clouds(ro: vec3<f32>, dir: vec3<f32>, jitter: f32) -> vec4<f32> {
  if (dir.y < 0.008) { return vec4<f32>(0.0); }
  let t0 = (SLAB_LO - ro.y) / dir.y;
  var t1 = (SLAB_HI - ro.y) / dir.y;
  t1 = min(t1, t0 + 3500.0);
  let dt = (t1 - t0) / f32(MARCH_STEPS);
  let mu = dot(dir, SUN_DIR);
  let g = 0.55;
  var phase = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * mu, 1.5);
  phase = phase / (4.0 * 3.14159265) * 3.2;
  var acc = vec3<f32>(0.0); var trans = 1.0;
  var t = t0 + dt * jitter;
  for (var k = 0; k < MARCH_STEPS; k++) {
    let p = ro + dir * t;
    let dens = cloud_density(p);
    if (dens > 0.004) {
      let lt = light_transmittance(p);
      let hf = clamp((p.y - SLAB_LO) / (SLAB_HI - SLAB_LO), 0.0, 1.0);
      let ambient = mix(vec3<f32>(0.16, 0.14, 0.26),
                        vec3<f32>(0.50, 0.36, 0.44), hf);
      let lit = SUN_COL * 3.4 * lt * phase + ambient * (0.30 + 0.70 * lt);
      let alpha = 1.0 - exp(-dens * dt * 0.012);
      acc += trans * alpha * lit;
      trans *= 1.0 - alpha;
      if (trans < 0.02) { break; }
    }
    t += dt;
  }
  let horizon_fade = smoothstep(0.008, 0.05, dir.y);
  return vec4<f32>(acc * horizon_fade, (1.0 - trans) * horizon_fade);
}
fn wave_height(p: vec2<f32>) -> f32 {
  var h = 0.0;
  h += 0.22 * sin(dot(p, vec2<f32>(0.06, 0.34)));
  h += 0.13 * sin(dot(p, vec2<f32>(-0.21, 0.68)) + 1.7);
  h += 0.06 * sin(dot(p, vec2<f32>(0.55, 1.35)) + 4.1);
  h += 0.03 * sin(dot(p, vec2<f32>(-1.4, 2.6)) + 2.3);
  return h;
}
fn water_normal(p: vec2<f32>, dist: f32) -> vec3<f32> {
  let e = 0.35;
  let hx = wave_height(p + vec2<f32>(e, 0.0)) - wave_height(p - vec2<f32>(e, 0.0));
  let hz = wave_height(p + vec2<f32>(0.0, e)) - wave_height(p - vec2<f32>(0.0, e));
  var n = normalize(vec3<f32>(-hx / (2.0 * e), 1.0, -hz / (2.0 * e)));
  let detail = exp(-dist * 0.012);
  if (detail > 0.02) {
    let n0 = fbm(vec3<f32>(p * 0.55, 3.0), 2);
    let nx = fbm(vec3<f32>((p + vec2<f32>(0.18, 0.0)) * 0.55, 3.0), 2);
    let nz = fbm(vec3<f32>((p + vec2<f32>(0.0, 0.18)) * 0.55, 3.0), 2);
    n = normalize(n + vec3<f32>((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) * detail);
  }
  return n;
}
fn ggx(n: vec3<f32>, v: vec3<f32>, l: vec3<f32>, rough: f32) -> f32 {
  let h = normalize(v + l);
  let ndh = max(dot(n, h), 0.0);
  let ndl = max(dot(n, l), 0.0);
  let ndv = max(dot(n, v), 0.0);
  let a = rough * rough; let a2 = a * a;
  let den = ndh * ndh * (a2 - 1.0) + 1.0;
  let d = a2 / (3.14159265 * den * den);
  let k = rough * 0.5;
  let gv = ndv / (ndv * (1.0 - k) + k);
  let gl = ndl / (ndl * (1.0 - k) + k);
  return d * gv * gl / max(4.0 * ndv * ndl, 0.001);
}
fn cloud_shadow(p: vec3<f32>) -> f32 {
  var acc = 0.0;
  for (var k = 0; k < 4; k++) {
    let target_y = SLAB_LO + 60.0 + f32(k) * 70.0;
    let t = (target_y - p.y) / SUN_DIR.y;
    acc += cloud_density_cheap(p + SUN_DIR * t);
  }
  return mix(0.35, 1.0, exp(-acc * 0.45));
}
fn shade_ground(ro: vec3<f32>, dir: vec3<f32>) -> vec3<f32> {
  var t = -ro.y / dir.y;
  var p = ro + dir * t;
  var shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  let d = p.z - shore;
  let shadow = cloud_shadow(p);
  let v = -dir;
  var col: vec3<f32>;
  if (d < 0.0) {
    let n = water_normal(p.xz, t);
    let fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    var refl = reflect(dir, n);
    refl.y = abs(refl.y);
    var sky_refl = sky_color(refl);
    let cloud_tint = fbm(vec3<f32>(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2);
    sky_refl = mix(sky_refl, vec3<f32>(0.85, 0.45, 0.38),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.55) * fres);
    let deep = vec3<f32>(0.008, 0.06, 0.09);
    let crest = clamp(wave_height(p.xz) * 1.6 + 0.25, 0.0, 1.0);
    let sss = vec3<f32>(0.01, 0.11, 0.10) * crest *
              pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 1.15, 0.0, 1.0)) + sss;
    let rough = mix(0.06, 0.28, clamp(t / 900.0, 0.0, 1.0));
    col += SUN_COL * 3.0 * ggx(n, v, SUN_DIR, rough) *
           max(dot(n, SUN_DIR), 0.0) * shadow;
    let lace = fbm(vec3<f32>(p.x * 0.8, 5.0, p.z * 0.8), 3);
    let band = sin(d * 2.4 + lace * 5.0);
    let shore_foam = smoothstep(-4.5, -0.4, d) *
                     smoothstep(0.15, 0.75, band * 0.5 + lace * 0.7);
    let crest_foam = smoothstep(0.72, 0.95, crest) *
                     smoothstep(0.55, 0.8, lace);
    let foam = clamp(shore_foam + crest_foam * 0.7, 0.0, 1.0);
    col = mix(col, vec3<f32>(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), foam);
  } else {
    let wet = 1.0 - smoothstep(2.0, 10.0, d);
    let grain = fbm(vec3<f32>(p.x * 5.0, 9.0, p.z * 5.0), 2);
    let dry_albedo = vec3<f32>(0.52, 0.40, 0.28) * (0.88 + 0.2 * grain);
    let wet_albedo = vec3<f32>(0.30, 0.22, 0.16) * (0.88 + 0.2 * grain);
    let albedo = mix(dry_albedo, wet_albedo, wet);
    let n = normalize(vec3<f32>((grain - 0.5) * 0.25 * (1.0 - wet), 1.0,
                      (fbm(vec3<f32>(p.x * 5.0 + 40.0, 9.0, p.z * 5.0), 2)
                       - 0.5) * 0.25 * (1.0 - wet)));
    let ndl = max(dot(n, SUN_DIR), 0.0);
    col = albedo * (SUN_COL * 1.6 * ndl * shadow +
                    vec3<f32>(0.22, 0.26, 0.38) * 0.55);
    let fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    col += SUN_COL * 2.2 * ggx(n, v, SUN_DIR, 0.10) * ndl * shadow * wet;
    col += vec3<f32>(0.85, 0.42, 0.30) * fres * wet * 0.55 * shadow;
    let lace = fbm(vec3<f32>(p.x * 0.8, 5.0, p.z * 0.8), 3);
    let wash = (1.0 - smoothstep(0.0, 1.6, d)) *
               smoothstep(0.35, 0.8, lace + 0.25 * sin(d * 3.0));
    col = mix(col, vec3<f32>(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), wash);
  }
  let fog = 1.0 - exp(-t * 0.0016);
  let fog_col = mix(vec3<f32>(0.95, 0.45, 0.26), vec3<f32>(0.55, 0.32, 0.36),
                    clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}
fn aces(x: vec3<f32>) -> vec3<f32> {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14),
               vec3<f32>(0.0), vec3<f32>(1.0));
}
fn to_srgb(c: vec3<f32>) -> vec3<f32> {
  return mix(c * 12.92, 1.055 * pow(c, vec3<f32>(1.0 / 2.4)) - 0.055,
             step(vec3<f32>(0.0031308), c));
}
fn render_scene(frag: vec2<f32>) -> vec3<f32> {
  let res = vec2<f32>(@W@, @H@);
  var ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  let ro = vec3<f32>(0.0, CAM_H, 0.0);
  let dir = normalize(vec3<f32>(ndc.x * @ASPECT@ * @FOV_TAN@,
                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));
  var col: vec3<f32>;
  if (dir.y > 0.0) {
    col = sky_color(dir);
    let jitter = fract(52.9829189 * fract(dot(frag, vec2<f32>(0.06711056, 0.00583715))));
    let clouds = march_clouds(ro, dir, jitter);
    col = col * (1.0 - clouds.a) + clouds.rgb;
  } else {
    col = shade_ground(ro, dir);
  }
  col = mix(vec3<f32>(dot(col, vec3<f32>(0.2126, 0.7152, 0.0722))), col, 1.22);
  col = aces(col * 1.02);
  col = to_srgb(col);
  let dither = (hashf(vec3<i32>(i32(frag.x), i32(frag.y), 13)) - 0.5) / 255.0;
  return clamp(col + dither, vec3<f32>(0.0), vec3<f32>(1.0));
}
@vertex
fn vs_main(@builtin(vertex_index) idx: u32) -> @builtin(position) vec4<f32> {
  let x = f32((idx << 1u) & 2u);
  let y = f32(idx & 2u);
  return vec4<f32>(x * 2.0 - 1.0, y * 2.0 - 1.0, 0.0, 1.0);
}
@fragment
fn fs_main(@builtin(position) pos: vec4<f32>) -> @location(0) vec4<f32> {
  return vec4<f32>(render_scene(pos.xy), 1.0);
}
"""

# ---------------------------------------------------------------- MSL
# Mirrored translation; NOT compiled (no Metal toolchain here).
MSL_TMPL = r"""
// Tri-backend scene -- native Metal Shading Language.
// Same parameters/algorithm as tri_scene_vulkan.frag.
// STATUS: text only, never compiled by a Metal toolchain; first compile
// happens in Xcode / metal CLI on the owner Mac.
#include <metal_stdlib>
using namespace metal;

constant float3 SUN_DIR = float3(@SUN@);
constant float3 SUN_COL = float3(1.0, 0.52, 0.26);
constant float COVERAGE = @COVERAGE@;
constant int MARCH_STEPS = @MARCH@;
constant int LIGHT_STEPS = @LIGHT@;
constant float SLAB_LO = @SLAB_LO@;
constant float SLAB_HI = @SLAB_HI@;
constant float3 FIELD_OFF = float3(@OFF@);
constant float CAM_H = @CAM_H@;
constant float SHORE_Z = @SHORE_Z@;
constant float FLIP = -1.0;

static uint hash3(int3 p) {
  uint n = uint(p.x) * 1973u + uint(p.y) * 9277u + uint(p.z) * 26699u;
  n = (n << 13u) ^ n;
  return n * (n * n * 15731u + 789221u) + 1376312589u;
}
static float hashf(int3 p) { return float(hash3(p) & 0xffffffu) / 16777216.0; }
static float vnoise(float3 p) {
  int3 i = int3(floor(p));
  float3 fr = p - floor(p);
  float3 u = fr * fr * (3.0 - 2.0 * fr);
  float n000 = hashf(i);                float n100 = hashf(i + int3(1,0,0));
  float n010 = hashf(i + int3(0,1,0));  float n110 = hashf(i + int3(1,1,0));
  float n001 = hashf(i + int3(0,0,1));  float n101 = hashf(i + int3(1,0,1));
  float n011 = hashf(i + int3(0,1,1));  float n111 = hashf(i + int3(1,1,1));
  return mix(mix(mix(n000,n100,u.x), mix(n010,n110,u.x), u.y),
             mix(mix(n001,n101,u.x), mix(n011,n111,u.x), u.y), u.z);
}
static float fbm(float3 p, int oct) {
  float a = 0.5; float s = 0.0; float norm = 0.0;
  for (int k = 0; k < 4; k++) {
    if (k >= oct) break;
    s += a * vnoise(p); norm += a; a *= 0.5;
    p = p * 2.03 + float3(17.3, 9.1, 5.7);
  }
  return s / norm;
}
static float cloud_profile(float hf) {
  return smoothstep(0.0f, 0.22f, hf) * (1.0f - 0.75f * smoothstep(0.55f, 1.0f, hf));
}
static float cloud_density(float3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO)
           + (fbm(float3(p.x * 0.0018, 4.0, p.z * 0.0018), 2) - 0.5) * 0.35;
  if (hf < 0.0 || hf > 1.0) return 0.0;
  float warp = vnoise(p * 0.0016 + float3(11.0)) - 0.5;
  float3 q = p + FIELD_OFF + float3(warp * 300.0, warp * 60.0, warp * 220.0);
  float shape = fbm(q * 0.0016, 4);
  float thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  float dens = clamp((shape - thr) * 3.2, 0.0, 1.0);
  float ero = fbm(p * 0.013 + float3(7.0), 2);
  dens = clamp(dens - 0.30 * ero * (1.0 - 0.6 * hf), 0.0, 1.2);
  return dens * cloud_profile(hf) * 1.4;
}
static float cloud_density_cheap(float3 p) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < 0.0 || hf > 1.0) return 0.0;
  float shape = fbm((p + FIELD_OFF) * 0.0016, 2);
  float thr = (1.05 - COVERAGE) - 0.10 * (1.0 - hf);
  return clamp((shape - thr) * 3.2, 0.0, 1.0) * cloud_profile(hf) * 1.4;
}
static float light_transmittance(float3 p) {
  float acc = 0.0; float dt = 26.0; float t = 0.0;
  for (int k = 0; k < LIGHT_STEPS; k++) {
    t += dt;
    acc += cloud_density_cheap(p + SUN_DIR * t) * dt;
    dt *= 1.55;
  }
  return exp(-acc * 0.012);
}
static float3 sky_color(float3 dir) {
  float h = clamp(dir.y, 0.0, 1.0);
  float3 col = mix(float3(1.10, 0.38, 0.14), float3(0.04, 0.10, 0.34),
                   pow(h, 0.30));
  col = mix(col, float3(0.45, 0.22, 0.34), pow(1.0 - h, 6.0) * 0.30);
  float sd = max(dot(dir, SUN_DIR), 0.0);
  col += SUN_COL * (pow(sd, 6.0) * 0.12 + pow(sd, 60.0) * 0.85);
  col += SUN_COL * 10.0 * smoothstep(0.99935f, 0.99965f, sd);
  return col;
}
static float4 march_clouds(float3 ro, float3 dir, float jitter) {
  if (dir.y < 0.008) return float4(0.0);
  float t0 = (SLAB_LO - ro.y) / dir.y;
  float t1 = min((SLAB_HI - ro.y) / dir.y, t0 + 3500.0);
  float dt = (t1 - t0) / float(MARCH_STEPS);
  float mu = dot(dir, SUN_DIR);
  float g = 0.55;
  float phase = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * mu, 1.5);
  phase = phase / (4.0 * 3.14159265) * 3.2;
  float3 acc = float3(0.0); float trans = 1.0;
  float t = t0 + dt * jitter;
  for (int k = 0; k < MARCH_STEPS; k++) {
    float3 p = ro + dir * t;
    float dens = cloud_density(p);
    if (dens > 0.004) {
      float lt = light_transmittance(p);
      float hf = clamp((p.y - SLAB_LO) / (SLAB_HI - SLAB_LO), 0.0, 1.0);
      float3 ambient = mix(float3(0.16, 0.14, 0.26),
                           float3(0.50, 0.36, 0.44), hf);
      float3 lit = SUN_COL * 3.4 * lt * phase + ambient * (0.30 + 0.70 * lt);
      float alpha = 1.0 - exp(-dens * dt * 0.012);
      acc += trans * alpha * lit;
      trans *= 1.0 - alpha;
      if (trans < 0.02) break;
    }
    t += dt;
  }
  float horizon_fade = smoothstep(0.008f, 0.05f, dir.y);
  return float4(acc * horizon_fade, (1.0 - trans) * horizon_fade);
}
static float wave_height(float2 p) {
  float h = 0.0;
  h += 0.22 * sin(dot(p, float2(0.06, 0.34)));
  h += 0.13 * sin(dot(p, float2(-0.21, 0.68)) + 1.7);
  h += 0.06 * sin(dot(p, float2(0.55, 1.35)) + 4.1);
  h += 0.03 * sin(dot(p, float2(-1.4, 2.6)) + 2.3);
  return h;
}
static float3 water_normal(float2 p, float dist) {
  float e = 0.35;
  float hx = wave_height(p + float2(e, 0.0)) - wave_height(p - float2(e, 0.0));
  float hz = wave_height(p + float2(0.0, e)) - wave_height(p - float2(0.0, e));
  float3 n = normalize(float3(-hx / (2.0 * e), 1.0, -hz / (2.0 * e)));
  float detail = exp(-dist * 0.012);
  if (detail > 0.02) {
    float n0 = fbm(float3(p * 0.55, 3.0), 2);
    float nx = fbm(float3((p + float2(0.18, 0.0)) * 0.55, 3.0), 2);
    float nz = fbm(float3((p + float2(0.0, 0.18)) * 0.55, 3.0), 2);
    n = normalize(n + float3((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) * detail);
  }
  return n;
}
static float ggx(float3 n, float3 v, float3 l, float rough) {
  float3 h = normalize(v + l);
  float ndh = max(dot(n, h), 0.0);
  float ndl = max(dot(n, l), 0.0);
  float ndv = max(dot(n, v), 0.0);
  float a = rough * rough; float a2 = a * a;
  float den = ndh * ndh * (a2 - 1.0) + 1.0;
  float d = a2 / (3.14159265 * den * den);
  float k = rough * 0.5;
  float gv = ndv / (ndv * (1.0 - k) + k);
  float gl = ndl / (ndl * (1.0 - k) + k);
  return d * gv * gl / max(4.0 * ndv * ndl, 0.001);
}
static float cloud_shadow(float3 p) {
  float acc = 0.0;
  for (int k = 0; k < 4; k++) {
    float target_y = SLAB_LO + 60.0 + float(k) * 70.0;
    float t = (target_y - p.y) / SUN_DIR.y;
    acc += cloud_density_cheap(p + SUN_DIR * t);
  }
  return mix(0.35f, 1.0f, exp(-acc * 0.45f));
}
static float3 shade_ground(float3 ro, float3 dir) {
  float t = -ro.y / dir.y;
  float3 p = ro + dir * t;
  float shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  float d = p.z - shore;
  float shadow = cloud_shadow(p);
  float3 v = -dir;
  float3 col;
  if (d < 0.0) {
    float3 n = water_normal(p.xz, t);
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    float3 refl = reflect(dir, n);
    refl.y = abs(refl.y);
    float3 sky_refl = sky_color(refl);
    float cloud_tint = fbm(float3(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2);
    sky_refl = mix(sky_refl, float3(0.85, 0.45, 0.38),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.55) * fres);
    float3 deep = float3(0.008, 0.06, 0.09);
    float crest = clamp(wave_height(p.xz) * 1.6 + 0.25, 0.0, 1.0);
    float3 sss = float3(0.01, 0.11, 0.10) * crest *
                 pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 1.15, 0.0, 1.0)) + sss;
    float rough = mix(0.06f, 0.28f, clamp(t / 900.0, 0.0, 1.0));
    col += SUN_COL * 3.0 * ggx(n, v, SUN_DIR, rough) *
           max(dot(n, SUN_DIR), 0.0) * shadow;
    float lace = fbm(float3(p.x * 0.8, 5.0, p.z * 0.8), 3);
    float band = sin(d * 2.4 + lace * 5.0);
    float shore_foam = smoothstep(-4.5f, -0.4f, d) *
                       smoothstep(0.15f, 0.75f, band * 0.5 + lace * 0.7);
    float crest_foam = smoothstep(0.72f, 0.95f, crest) *
                       smoothstep(0.55f, 0.8f, lace);
    float foam = clamp(shore_foam + crest_foam * 0.7, 0.0, 1.0);
    col = mix(col, float3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), foam);
  } else {
    float wet = 1.0 - smoothstep(2.0f, 10.0f, d);
    float grain = fbm(float3(p.x * 5.0, 9.0, p.z * 5.0), 2);
    float3 dry_albedo = float3(0.52, 0.40, 0.28) * (0.88 + 0.2 * grain);
    float3 wet_albedo = float3(0.30, 0.22, 0.16) * (0.88 + 0.2 * grain);
    float3 albedo = mix(dry_albedo, wet_albedo, wet);
    float3 n = normalize(float3((grain - 0.5) * 0.25 * (1.0 - wet), 1.0,
                         (fbm(float3(p.x * 5.0 + 40.0, 9.0, p.z * 5.0), 2)
                          - 0.5) * 0.25 * (1.0 - wet)));
    float ndl = max(dot(n, SUN_DIR), 0.0);
    col = albedo * (SUN_COL * 1.6 * ndl * shadow +
                    float3(0.22, 0.26, 0.38) * 0.55);
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    col += SUN_COL * 2.2 * ggx(n, v, SUN_DIR, 0.10) * ndl * shadow * wet;
    col += float3(0.85, 0.42, 0.30) * fres * wet * 0.55 * shadow;
    float lace = fbm(float3(p.x * 0.8, 5.0, p.z * 0.8), 3);
    float wash = (1.0 - smoothstep(0.0f, 1.6f, d)) *
                 smoothstep(0.35f, 0.8f, lace + 0.25 * sin(d * 3.0));
    col = mix(col, float3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), wash);
  }
  float fog = 1.0 - exp(-t * 0.0016);
  float3 fog_col = mix(float3(0.95, 0.45, 0.26), float3(0.55, 0.32, 0.36),
                       clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}
static float3 aces(float3 x) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14),
               0.0, 1.0);
}
static float3 to_srgb(float3 c) {
  return mix(c * 12.92, 1.055 * pow(c, float3(1.0 / 2.4)) - 0.055,
             step(float3(0.0031308), c));
}
static float3 render_scene(float2 frag) {
  float2 res = float2(@W@, @H@);
  float2 ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  float3 ro = float3(0.0, CAM_H, 0.0);
  float3 dir = normalize(float3(ndc.x * @ASPECT@ * @FOV_TAN@,
                                ndc.y * @FOV_TAN@ - @PITCH@, -1.0));
  float3 col;
  if (dir.y > 0.0) {
    col = sky_color(dir);
    float jitter = fract(52.9829189f * fract(dot(frag, float2(0.06711056f, 0.00583715f))));
    float4 clouds = march_clouds(ro, dir, jitter);
    col = col * (1.0 - clouds.a) + clouds.rgb;
  } else {
    col = shade_ground(ro, dir);
  }
  col = mix(float3(dot(col, float3(0.2126, 0.7152, 0.0722))), col, 1.22);
  col = aces(col * 1.02);
  col = to_srgb(col);
  float dither = (hashf(int3(int(frag.x), int(frag.y), 13)) - 0.5) / 255.0;
  return clamp(col + dither, 0.0, 1.0);
}
vertex float4 tri_vs(uint vid [[vertex_id]]) {
  float2 p = float2(float((vid << 1) & 2), float(vid & 2));
  return float4(p * 2.0 - 1.0, 0.0, 1.0);
}
fragment float4 tri_fs(float4 pos [[position]]) {
  return float4(render_scene(pos.xy), 1.0);
}
"""

HTML_TMPL = r"""<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<title>Shuttleforge 三后端同场景 — Metal (WebGPU) 待渲染</title>
<style>
  body { background:#111; color:#eee; font-family:system-ui,sans-serif; margin:16px; }
  canvas { width:100%; height:auto; background:#000; display:block; }
  #status { font-size:18px; margin:8px 0; }
  button { font-size:16px; padding:6px 14px; margin:8px 8px 8px 0; }
</style>
</head>
<body>
<h2>Shuttleforge 观海场景 — Metal 后端（WebGPU / Dawn → Metal 真 GPU）</h2>
<div id="status">状态：初始化 WebGPU…</div>
<div id="adapter">adapter：查询中…</div>
<div>
  <button data-mode="1080">1080 预览 1920×1080</button>
  <button data-mode="4k">4K 原生 3840×2160（默认，分块）</button>
  <button data-mode="8k">8K 原生 7680×4320（分块，慢）</button>
  <button id="dl" disabled>一键下载 PNG</button>
</div>
<canvas id="c" width="1920" height="1080"></canvas>
<div id="datalen"></div>
<script type="module">
const statusEl = document.getElementById('status');
const adapterEl = document.getElementById('adapter');
const WGSL_BASE = `__WGSL__`;
const MODES = {
  '1080': { w: 1920, h: 1080, tilesX: 1, tilesY: 1, name: 'tri_metal_1080.png' },
  '4k':   { w: 3840, h: 2160, tilesX: 2, tilesY: 2, name: 'tri_metal_4k.png' },
  '8k':   { w: 7680, h: 4320, tilesX: 4, tilesY: 4, name: 'tri_metal_8k.png' },
};
let device = null;
let currentMode = '4k';
let finalCanvas = null;  // offscreen composite at native resolution

function wgslFor(mode, ox, oy) {
  // Same shader text as tri_scene.wgsl; only the baked resolution
  // constants and the fragment-position tile offset are substituted.
  return WGSL_BASE
    .replace('1920.000000', mode.w.toFixed(1))
    .replace('1080.000000', mode.h.toFixed(1))
    .replace('render_scene(pos.xy)',
             'render_scene(pos.xy + vec2<f32>(' + ox.toFixed(1) + ', ' + oy.toFixed(1) + '))');
}

async function init() {
  if (!navigator.gpu) throw new Error('本浏览器无 WebGPU（请用最新 Chrome 打开）');
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: 'high-performance' });
  if (!adapter) throw new Error('requestAdapter 返回空');
  let infoText = 'adapter：';
  try {
    const info = adapter.info || (adapter.requestAdapterInfo ? await adapter.requestAdapterInfo() : null);
    infoText += info
      ? ' vendor=' + (info.vendor || '?') + ' architecture=' + (info.architecture || '?') +
        ' device=' + (info.device || '?') + ' description=' + (info.description || '?')
      : '（info 不可得）';
  } catch (e) { infoText += '（info 读取失败：' + e + '）'; }
  adapterEl.textContent = infoText;
  device = await adapter.requestDevice();
}

async function render(modeKey) {
  const mode = MODES[modeKey];
  currentMode = modeKey;
  document.getElementById('dl').disabled = true;
  const tileW = mode.w / mode.tilesX;
  const tileH = mode.h / mode.tilesY;
  const format = 'rgba8unorm';  // shader outputs sRGB-encoded values already
  finalCanvas = document.createElement('canvas');
  finalCanvas.width = mode.w; finalCanvas.height = mode.h;
  const fctx = finalCanvas.getContext('2d');
  const bytesPerRow = Math.ceil(tileW * 4 / 256) * 256;
  device.pushErrorScope('validation');
  const t0 = performance.now();
  let done = 0;
  const total = mode.tilesX * mode.tilesY;
  for (let ty = 0; ty < mode.tilesY; ty++) {
    for (let tx = 0; tx < mode.tilesX; tx++) {
      statusEl.textContent = '状态：渲染中 ' + mode.w + '×' + mode.h +
        ' 分块 ' + (done + 1) + '/' + total + '…';
      const module = device.createShaderModule({
        code: wgslFor(mode, tx * tileW, ty * tileH) });
      const pipeline = device.createRenderPipeline({
        layout: 'auto',
        vertex: { module, entryPoint: 'vs_main' },
        fragment: { module, entryPoint: 'fs_main', targets: [{ format }] },
        primitive: { topology: 'triangle-list' },
      });
      const tex = device.createTexture({
        size: [tileW, tileH], format,
        usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC,
      });
      const buf = device.createBuffer({
        size: bytesPerRow * tileH,
        usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ,
      });
      const encoder = device.createCommandEncoder();
      const pass = encoder.beginRenderPass({
        colorAttachments: [{
          view: tex.createView(),
          loadOp: 'clear', clearValue: { r: 0, g: 0, b: 0, a: 1 }, storeOp: 'store',
        }],
      });
      pass.setPipeline(pipeline);
      pass.draw(3);
      pass.end();
      encoder.copyTextureToBuffer(
        { texture: tex }, { buffer: buf, bytesPerRow }, [tileW, tileH]);
      device.queue.submit([encoder.finish()]);
      await buf.mapAsync(GPUMapMode.READ);
      const src = new Uint8Array(buf.getMappedRange());
      const img = fctx.createImageData(tileW, tileH);
      for (let y = 0; y < tileH; y++) {
        img.data.set(src.subarray(y * bytesPerRow, y * bytesPerRow + tileW * 4),
                     y * tileW * 4);
      }
      buf.unmap();
      fctx.putImageData(img, tx * tileW, ty * tileH);
      tex.destroy(); buf.destroy();
      done++;
    }
  }
  const err = await device.popErrorScope();
  if (err) throw new Error('validation error: ' + err.message);
  // Visible preview: 2d canvas scaled copy of the native composite.
  const canvas = document.getElementById('c');
  canvas.width = 1920; canvas.height = 1080;
  canvas.getContext('2d').drawImage(finalCanvas, 0, 0, 1920, 1080);
  const ms = (performance.now() - t0).toFixed(1);
  statusEl.textContent = '状态：DONE ' + mode.w + '×' + mode.h + ' 原生渲染完成（' +
    total + ' 块），耗时 ' + ms + ' ms，format=' + format +
    '；页面为缩放预览，完整原生图点下载';
  document.title = 'DONE tri_metal_webgpu ' + mode.w + 'x' + mode.h;
  const btn = document.getElementById('dl');
  btn.disabled = false;
  btn.textContent = '一键下载 PNG ' + mode.w + '×' + mode.h + '（' + mode.name + '）';
  try {
    const url = finalCanvas.toDataURL('image/png');
    document.getElementById('datalen').textContent =
      'dataURL 长度：' + url.length + ' 字符';
  } catch (e) {
    document.getElementById('datalen').textContent = 'dataURL 读取失败：' + e;
  }
}

document.getElementById('dl').onclick = () => {
  if (!finalCanvas) return;
  const a = document.createElement('a');
  a.href = finalCanvas.toDataURL('image/png');
  a.download = MODES[currentMode].name;
  a.click();
};
for (const b of document.querySelectorAll('button[data-mode]')) {
  b.onclick = () => render(b.dataset.mode).catch(fail);
}
function fail(e) {
  statusEl.textContent = '状态：FAILED ' + e;
  document.title = 'FAILED tri_metal_webgpu';
}
init().then(() => render('4k')).catch(fail);
</script>
</body>
</html>
"""


def main():
    os.makedirs(OUT, exist_ok=True)
    vk_frag = "#version 450\n" + glsl_frag("-1.0", "layout(location = 0) out vec4 o_color;")
    gl_frag = "#version 330 core\n" + glsl_frag("1.0", "out vec4 o_color;")
    wgsl = fill(WGSL_TMPL).strip() + "\n"
    msl = fill(MSL_TMPL).strip() + "\n"
    files = {
        "tri_scene_vulkan.vert": GLSL_VERT_VK,
        "tri_scene_vulkan.frag": vk_frag,
        "tri_scene_opengl.vert": GLSL_VERT_GL,
        "tri_scene_opengl.frag": gl_frag,
        "tri_scene.wgsl": wgsl,
        "tri_scene.metal": msl,
        "tri_metal_webgpu.html": HTML_TMPL.replace("__WGSL__", wgsl),
    }
    for name, text in files.items():
        assert "@" not in text.replace("@vertex", "").replace(
            "@fragment", "").replace("@builtin", "").replace(
            "@location", ""), f"unfilled placeholder in {name}"
        with open(os.path.join(OUT, name), "w") as fh:
            fh.write(text)
        # structural self-check: balanced braces/parens
        for a, b in [("{", "}"), ("(", ")")]:
            assert text.count(a) == text.count(b), f"unbalanced {a}{b} in {name}"
        print(f"wrote {name} {len(text)} bytes")
    # entry points present
    assert "vs_main" in wgsl and "fs_main" in wgsl
    assert "tri_vs" in msl and "tri_fs" in msl
    assert "DONE" in files["tri_metal_webgpu.html"]
    print("params sun_dir=", tuple(round(x, 6) for x in P["sun"]),
          "march", P["march_steps"], "light", P["light_steps"],
          "coverage", P["coverage"], "res", P["width"], "x", P["height"])


if __name__ == "__main__":
    main()
