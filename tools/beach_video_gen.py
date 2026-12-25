#!/usr/bin/env python3
"""Beach promo video shader generator (2026-12-25).

Evolves the tri-backend v2 still scene (sunset beach / ocean / volumetric
clouds) into a 16 s seamless-loop animated scene, same logic in GLSL
(OpenGL offline render) and WGSL (WebGPU page, Dawn -> Metal on macOS).

Loop design: every time-dependent term is periodic with LOOP_T=16 s.
- Swash: 4 wave cycles per loop (SWASH_T=4 s). Per-wave runup amplitude
  is a seeded hash table indexed mod 4, giving a wave set
  (small -> big -> medium-large -> medium), amplitudes in the
  1.2-3.8 m range with a seeded occasional big wave up to 5.0 m.
- Sand wetness is an analytic function of runup history over the last
  6 cycles (amplitudes periodic), so wet/dry state matches at loop wrap.
- Cloud drift, tide, camera path, gusts, exposure, grain seed: integer
  harmonics of the loop phase. Wave-height phases: integer cycles/loop.

Outputs (docs/reports/beach-video-20261225/):
  beach_scene_opengl.frag/.vert, beach_scene.wgsl, beach_video_webgpu.html
"""
import hashlib
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
V2 = ROOT / "docs/reports/tri-backend-20261225/v2"
OUT = ROOT / "docs/reports/beach-video-20261225"


def rep(src, old, new, count=1, label=""):
    n = src.count(old)
    if n < count:
        raise SystemExit(f"anchor not found ({n}<{count}) {label}: {old[:80]!r}")
    return src.replace(old, new, count)


# ---------------------------------------------------------------- GLSL dyn
GLSL_DYN = r"""
// ---- beach video dynamics: 16 s seamless loop (all terms periodic) ----
const float LOOP_T = 16.0;
const float SWASH_T = 4.0;
const float TAU = 6.2831853;
float loop_w() { return TAU * u_time / LOOP_T; }
float gust() {
  float w = loop_w();
  return clamp(0.55 + 0.30 * sin(w * 3.0 + 0.7) + 0.20 * sin(w * 7.0 + 2.1),
               0.05, 1.0);
}
// Seeded per-wave runup amplitude (m up the beach from still shoreline).
// Index mod 4 -> wave set per loop; range 1.2-3.8, seeded big wave to 5.0.
float wave_amp(float k) {
  int ik = int(mod(k + 2.0, 4.0) + 0.5);
  float r1 = hashf(ivec3(ik, 71, 3));
  float r2 = hashf(ivec3(ik, 97, 5));
  float a = 1.2 + 2.6 * r1;
  if (r2 > 0.85) a = 3.8 + 1.2 * hashf(ivec3(ik, 113, 7));
  return a;
}
// Uprush: fast then decelerating (cubic ease-out) to max runup at u=0.38;
// backwash: smooth retreat. Edge continuous across cycle/loop boundary.
float swash_profile(float u) {
  if (u < 0.38) { float s = u / 0.38; float q = 1.0 - s; return 1.0 - q * q * q; }
  float s = (u - 0.38) / 0.62;
  return 1.0 - s * s * (3.0 - 2.0 * s);
}
float swash_tt(float x) {
  return u_time + 0.45 * sin(x * 0.045 + 1.3) + 0.20 * sin(x * 0.13);
}
float along_amp(float x) {
  return 0.88 + 0.20 * sin(x * 0.05 + 2.0) + 0.08 * sin(x * 0.17);
}
float tide_offset() { return 0.35 * sin(loop_w() - 1.2); }
// Water edge position in d units (d>0 sand): truly moves over the sand.
float swash_edge(float x) {
  float tt = swash_tt(x);
  float k = floor(tt / SWASH_T);
  float u = fract(tt / SWASH_T);
  float a = wave_amp(k) * along_amp(x);
  return tide_offset() - 1.6 + (a + 1.6) * swash_profile(u);
}
float swash_phase(float x) { return fract(swash_tt(x) / SWASH_T); }
float backwash_env(float phase) {
  return smoothstep(0.38, 0.55, phase) * (1.0 - smoothstep(0.82, 1.0, phase));
}
// Wetness from runup history: last 6 cycles, drying tau=26 s. Amplitudes
// are loop-periodic and ages are absolute, so state is seamless at wrap.
float sand_wetness(vec3 p, float d) {
  float de = d + (fbm(vec3(p.x * 0.35, 4.0, p.z * 0.35), 2) - 0.5) * 1.7;
  float wet = 1.0 - smoothstep(0.2, 2.4, de - tide_offset());
  float tt = swash_tt(p.x);
  float k = floor(tt / SWASH_T);
  for (int j = 0; j < 6; j++) {
    float kk = k - float(j);
    float a = wave_amp(kk) * along_amp(p.x) + tide_offset();
    float age = tt - (kk + 0.38) * SWASH_T;
    if (de < a + 0.3) {
      float w = exp(-max(age, 0.0) / 26.0);
      w = w * (1.0 - smoothstep(a - 0.7, a + 0.3, de));
      if (age < 0.0) w = w * clamp((swash_edge(p.x) - de) * 1.5 + 0.15, 0.0, 1.0);
      wet = max(wet, w);
    }
  }
  return clamp(wet, 0.0, 1.0);
}
// Foam bubbles: born, expand/fade over a 2 s life (8 cycles per loop).
float foam_bubbles(vec2 p, float scale) {
  vec2 cell = floor(p * scale);
  ivec2 ic = ivec2(int(cell.x), int(cell.y));
  float h = hashf(ivec3(ic.x, ic.y, 61));
  float life = fract(h + u_time * 0.5);
  vec2 c = (cell + vec2(hashf(ivec3(ic.x, ic.y, 67)),
                        hashf(ivec3(ic.x, ic.y, 73)))) / scale;
  float dist = length(p - c) * scale;
  float disc = 1.0 - smoothstep(0.16 + 0.20 * life, 0.34 + 0.24 * life, dist);
  return disc * (1.0 - life) * (0.35 + 0.65 * h);
}
// Backwash rivulet channels: persistent branching drainage lines in sand.
float rivulet(vec3 p) {
  float n = fbm(vec3(p.x * 1.7, 7.0, p.z * 0.20), 2);
  float ridge = 1.0 - abs(2.0 * n - 1.0);
  return smoothstep(0.78, 0.96, ridge);
}
"""

WGSL_DYN = r"""
// ---- beach video dynamics: 16 s seamless loop (all terms periodic) ----
const LOOP_T: f32 = 16.0;
const SWASH_T: f32 = 4.0;
const TAU: f32 = 6.2831853;
fn loop_w() -> f32 { return TAU * U.time / LOOP_T; }
fn gust() -> f32 {
  let w = loop_w();
  return clamp(0.55 + 0.30 * sin(w * 3.0 + 0.7) + 0.20 * sin(w * 7.0 + 2.1),
               0.05, 1.0);
}
fn fmodp(x: f32, y: f32) -> f32 { return x - y * floor(x / y); }
fn wave_amp(k: f32) -> f32 {
  let ik = i32(fmodp(k + 2.0, 4.0) + 0.5);
  let r1 = hashf(vec3<i32>(ik, 71, 3));
  let r2 = hashf(vec3<i32>(ik, 97, 5));
  var a = 1.2 + 2.6 * r1;
  if (r2 > 0.85) { a = 3.8 + 1.2 * hashf(vec3<i32>(ik, 113, 7)); }
  return a;
}
fn swash_profile(u: f32) -> f32 {
  if (u < 0.38) { let s = u / 0.38; let q = 1.0 - s; return 1.0 - q * q * q; }
  let s = (u - 0.38) / 0.62;
  return 1.0 - s * s * (3.0 - 2.0 * s);
}
fn swash_tt(x: f32) -> f32 {
  return U.time + 0.45 * sin(x * 0.045 + 1.3) + 0.20 * sin(x * 0.13);
}
fn along_amp(x: f32) -> f32 {
  return 0.88 + 0.20 * sin(x * 0.05 + 2.0) + 0.08 * sin(x * 0.17);
}
fn tide_offset() -> f32 { return 0.35 * sin(loop_w() - 1.2); }
fn swash_edge(x: f32) -> f32 {
  let tt = swash_tt(x);
  let k = floor(tt / SWASH_T);
  let u = fract(tt / SWASH_T);
  let a = wave_amp(k) * along_amp(x);
  return tide_offset() - 1.6 + (a + 1.6) * swash_profile(u);
}
fn swash_phase(x: f32) -> f32 { return fract(swash_tt(x) / SWASH_T); }
fn backwash_env(phase: f32) -> f32 {
  return smoothstep(0.38, 0.55, phase) * (1.0 - smoothstep(0.82, 1.0, phase));
}
fn sand_wetness(p: vec3<f32>, d: f32) -> f32 {
  let de = d + (fbm(vec3<f32>(p.x * 0.35, 4.0, p.z * 0.35), 2) - 0.5) * 1.7;
  var wet = 1.0 - smoothstep(0.2, 2.4, de - tide_offset());
  let tt = swash_tt(p.x);
  let k = floor(tt / SWASH_T);
  for (var j: i32 = 0; j < 6; j++) {
    let kk = k - f32(j);
    let a = wave_amp(kk) * along_amp(p.x) + tide_offset();
    let age = tt - (kk + 0.38) * SWASH_T;
    if (de < a + 0.3) {
      var w = exp(-max(age, 0.0) / 26.0);
      w = w * (1.0 - smoothstep(a - 0.7, a + 0.3, de));
      if (age < 0.0) { w = w * clamp((swash_edge(p.x) - de) * 1.5 + 0.15, 0.0, 1.0); }
      wet = max(wet, w);
    }
  }
  return clamp(wet, 0.0, 1.0);
}
fn foam_bubbles(p: vec2<f32>, scale: f32) -> f32 {
  let cell = floor(p * scale);
  let ic = vec2<i32>(i32(cell.x), i32(cell.y));
  let h = hashf(vec3<i32>(ic.x, ic.y, 61));
  let life = fract(h + U.time * 0.5);
  let c = (cell + vec2<f32>(hashf(vec3<i32>(ic.x, ic.y, 67)),
                            hashf(vec3<i32>(ic.x, ic.y, 73)))) / scale;
  let dist = length(p - c) * scale;
  let disc = 1.0 - smoothstep(0.16 + 0.20 * life, 0.34 + 0.24 * life, dist);
  return disc * (1.0 - life) * (0.35 + 0.65 * h);
}
fn rivulet(p: vec3<f32>) -> f32 {
  let n = fbm(vec3<f32>(p.x * 1.7, 7.0, p.z * 0.20), 2);
  let ridge = 1.0 - abs(2.0 * n - 1.0);
  return smoothstep(0.78, 0.96, ridge);
}
"""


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


def make_glsl(src: str) -> str:
    s = src
    s = rep(s, "#version 330 core\n",
            "#version 330 core\nuniform float u_time;\nuniform vec2 u_res;\n",
            label="uniforms")
    s = rep(s, "const int MARCH_STEPS = 64;", "const int MARCH_STEPS = 64;",
            label="march steps (video perf)")
    s = rep(s, "const int LIGHT_STEPS = 8;", "const int LIGHT_STEPS = 8;",  # preset light_steps
            label="light steps (video perf)")
    s = rep(s, "float cloud_profile", GLSL_DYN + "\nfloat cloud_profile",
            label="dyn block")
    # cloud drift (periodic sway, gust-modulated) -> cloud shadows sweep too
    s = rep(s, "vec3 q = p + FIELD_OFF + warp * vec3(520.0, 80.0, 380.0);",
            "vec3 q = p + FIELD_OFF + warp * vec3(520.0, 80.0, 380.0)\n"
            "           + vec3(22.0 * sin(loop_w()) * (0.6 + 0.4 * gust()), 0.0,\n"
            "                  6.0 * sin(loop_w() * 2.0 + 1.0));",
            label="cloud drift")
    s = rep(s, "vec3 cq = vec3(p.x * 0.00032, p.y * 0.004, p.z * 0.0021);",
            "vec3 cq = vec3(p.x * 0.00032 + 0.02 * sin(loop_w() + 0.5),\n"
            "                     p.y * 0.004, p.z * 0.0021);",
            label="cirrus drift")
    # animated waves: integer cycles per loop, gust-modulated amplitude
    s = rep(s, """  h += 0.22 * sin(dot(p, vec2(0.06, 0.34)));
  h += 0.13 * sin(dot(p, vec2(-0.21, 0.68)) + 1.7);
  h += 0.06 * sin(dot(p, vec2(0.55, 1.35)) + 4.1);
  h += 0.03 * sin(dot(p, vec2(-1.4, 2.6)) + 2.3); h += 0.045 * sin(dot(p, vec2(0.83, -0.47)) + 0.9); h += 0.02 * sin(dot(p, vec2(-2.9, 1.1)) + 5.2);
  return h;""",
            """  float w = loop_w();
  h += 0.22 * sin(dot(p, vec2(0.06, 0.34)) - w * 9.0);
  h += 0.13 * sin(dot(p, vec2(-0.21, 0.68)) + 1.7 - w * 14.0);
  h += 0.06 * sin(dot(p, vec2(0.55, 1.35)) + 4.1 - w * 23.0);
  h += 0.03 * sin(dot(p, vec2(-1.4, 2.6)) + 2.3 - w * 37.0);
  h += 0.045 * sin(dot(p, vec2(0.83, -0.47)) + 0.9 - w * 29.0);
  h += 0.02 * sin(dot(p, vec2(-2.9, 1.1)) + 5.2 - w * 47.0);
  return h * (0.80 + 0.35 * gust());""", label="wave time")
    s = rep(s, """    float n0 = fbm(vec3(p * 0.55, 3.0), 2);
    float nx = fbm(vec3((p + vec2(0.18, 0.0)) * 0.55, 3.0), 2);
    float nz = fbm(vec3((p + vec2(0.0, 0.18)) * 0.55, 3.0), 2);
    n = normalize(n + vec3((n0 - nx) * 3.3, 0.0, (n0 - nz) * 3.3) * detail);""",
            """    vec2 drift = vec2(0.35 * sin(loop_w() * 5.0),
                              0.35 * sin(loop_w() * 7.0 + 1.0));
    float n0 = fbm(vec3(p * 0.55 + drift, 3.0), 2);
    float nx = fbm(vec3((p + vec2(0.18, 0.0)) * 0.55 + drift, 3.0), 2);
    float nz = fbm(vec3((p + vec2(0.0, 0.18)) * 0.55 + drift, 3.0), 2);
    n = normalize(n + vec3((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) *
                  detail * (0.70 + 0.60 * gust()));""",
            label="water detail drift+gust")
    # rock waterline follows swash period
    s = rep(s, "float wet = smoothstep(0.55, 0.05, p.y);",
            "float wlevel = 0.42 + 0.28 * sin(loop_w() * 4.0 + p.x * 0.12);\n"
            "  float wet = 1.0 - smoothstep(wlevel - 0.30, wlevel + 0.38, p.y);",
            label="rock wetline")
    # sand: dynamic wetness, shell/seaweed speckle, caustics, edge foam
    s = rep(s, "float wet = 1.0 - smoothstep(2.0, 10.0, d);",
            "float wet = sand_wetness(p, d);", label="sand wetness")
    s = rep(s, "albedo = albedo * (0.88 + 0.24 * fine * fade + 0.10 * (1.0 - fade));",
            """albedo = albedo * (0.88 + 0.24 * fine * fade + 0.10 * (1.0 - fade));
  float shell = hash21(floor(p.xz / 0.11), 83.0);
  if (shell > 0.996) albedo = mix(albedo, vec3(0.85, 0.72, 0.66), 0.8);
  float weed = smoothstep(0.72, 0.90, fbm(vec3(p.x * 0.8, 11.0, p.z * 0.25), 2)) *
               (1.0 - smoothstep(2.0, 6.0, d));
  albedo = mix(albedo, vec3(0.08, 0.14, 0.07), weed * 0.55);""",
            label="shell/seaweed")
    s = rep(s, "col = col + SUN_COL * glint * 3.2 * shadow;",
            "col = col + SUN_COL * glint * 3.2 * shadow * (1.0 - wet * 0.85);",
            label="glint wet weaken")
    s = rep(s, "col = col + vec3(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;",
            """col = col + vec3(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;
  float ca = pow(abs(sin(p.x * 6.3 + 2.0 * sin(p.z * 5.1 + loop_w() * 6.0)) *
                     sin(p.z * 7.4 + 2.0 * sin(p.x * 4.7 - loop_w() * 5.0))), 3.0);
  col = col + SUN_COL * ca * wet * 0.20 * shadow;""",
            label="wet film caustics")
    s = rep(s, """  float lace = fbm(vec3(p.x * 1.6, 5.0, p.z * 1.6), 3);
  float bubble = hash21(floor(p.xz * 13.0), 51.0);
  float wash = (1.0 - smoothstep(0.0, 1.7, d)) *
               smoothstep(0.32, 0.78, lace + 0.30 * bubble + 0.18 * sin(d * 3.2));""",
            """  float lace = fbm(vec3(p.x * 1.6, 5.0, p.z * 1.6), 3);
  float bubble = foam_bubbles(p.xz, 13.0);
  float sw_edge = swash_edge(p.x);
  float phase = swash_phase(p.x);
  float lead = (1.0 - smoothstep(0.0, 0.9, abs(d - sw_edge))) *
               smoothstep(0.22, 0.72, lace + 0.45 * bubble);
  float riv = rivulet(p) * backwash_env(phase) * wet *
              smoothstep(0.35, 0.80,
                         fbm(vec3(p.x * 2.2, 6.0, p.z * 0.45 + phase * 2.2), 2) +
                         0.4 * bubble);
  float wash = clamp(lead + riv * 0.45, 0.0, 1.0);""",
            label="sand edge foam + rivulet")
    # ground v2: moving water edge
    head, tail = s.split("vec3 shade_ground_v2", 1)
    tail = rep(tail, """  float d = p.z - shore;
  float shadow = cloud_shadow(p) * rock_ground_shadow(p.xz);""",
               """  float d = p.z - shore;
  float sw_edge = swash_edge(p.x);
  float phase = swash_phase(p.x);
  float shadow = cloud_shadow(p) * rock_ground_shadow(p.xz);""",
               label="ground edge")
    tail = rep(tail, "if (d < 0.0) {", "if (d < sw_edge) {", label="water region")
    tail = rep(tail, """    vec3 sss = vec3(0.01, 0.11, 0.10) * crest *
               pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0)) + sss;
    float rough = mix(0.028, 0.20, clamp(t / 900.0, 0.0, 1.0));""",
               """    vec3 sss = vec3(0.01, 0.13, 0.11) * crest *
               pow(max(dot(dir, SUN_DIR), 0.0), 4.0) * 1.1 * shadow;
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0)) + sss;
    float depth = sw_edge - d;
    float shallow = 1.0 - smoothstep(0.0, 2.6, depth);
    col = mix(col, vec3(0.16, 0.12, 0.09) * (0.4 + 0.6 * shadow) +
                   SUN_COL * 0.10, shallow * 0.30);
    float rough = mix(0.028, 0.20, clamp(t / 900.0, 0.0, 1.0)) *
                  (0.75 + 0.50 * gust());""",
               label="sss+shallow+gust rough")
    tail = rep(tail, """    float lace = fbm(vec3(p.x * 1.7, 5.0, p.z * 1.7), 3);
    float bubble = hash21(floor(p.xz * 11.0), 53.0);
    float band = sin(d * 2.4 + lace * 5.0);
    float shore_foam = smoothstep(-4.5, -0.4, d) *
                       smoothstep(0.58, 1.08, band * 0.5 + lace * 0.55 + bubble * 0.38);
    float crest_foam = smoothstep(0.72, 0.95, crest) *
                       smoothstep(0.55, 0.85, lace + bubble * 0.25);
    float rd = rock_xz_dist(p.xz);
    float ring = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    float ring_foam = ring * smoothstep(0.30, 0.75, lace + bubble * 0.35);
    vec3 shallow = vec3(0.10, 0.23, 0.22) + SUN_COL * 0.10 * shadow;
    col = mix(col, shallow, smoothstep(-8.0, -0.5, d) * 0.75);
    float foam = clamp(shore_foam + crest_foam * 0.7 + ring_foam, 0.0, 1.0) * 0.82;""",
               """    float lace = fbm(vec3(p.x * 0.9, 5.0, p.z * 0.9), 3);
    float bubble = foam_bubbles(p.xz, 11.0);
    float lead = exp(-abs(depth - 0.18) * 1.9) *
                 smoothstep(0.20, 0.72, lace + 0.50 * bubble);
    float br = fract((-d) / 11.0 - u_time / SWASH_T + 0.15 * sin(p.x * 0.06));
    float breaker = smoothstep(0.0, 0.08, br) * (1.0 - smoothstep(0.08, 0.24, br)) *
                    (1.0 - smoothstep(-9.0, -4.0, d)) *
                    smoothstep(0.30, 0.75, lace + 0.4 * bubble);
    float streak = backwash_env(phase) * (1.0 - smoothstep(0.0, 3.2, depth)) *
                   smoothstep(0.42, 0.82,
                              fbm(vec3(p.x * 2.4, 6.0, p.z * 0.38 + phase * 2.4), 2) +
                              0.35 * bubble);
    float crest_foam = smoothstep(0.72, 0.95, crest) *
                       smoothstep(0.55, 0.85, lace + bubble * 0.35);
    float rd = rock_xz_dist(p.xz);
    float ring = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    float pulse = 0.55 + 0.85 * swash_profile(phase) * swash_profile(phase);
    float ring_foam = ring * pulse *
                      smoothstep(0.28, 0.75, lace + bubble * 0.45);
    float foam = clamp(lead + breaker * 0.8 + streak * 0.55 +
                       crest_foam * 0.7 + ring_foam, 0.0, 1.0);""",
               label="water foam dynamics")
    tail = rep(tail, "ring * smoothstep(0.55, 0.9, lace) * 0.35);",
               "ring * smoothstep(0.55, 0.9, lace) * 0.35 *\n"
               "              (0.55 + 0.85 * swash_profile(phase) * swash_profile(phase)));",
               label="sand ring pulse")
    s = head + "vec3 shade_ground_v2" + tail
    # camera path (closed), god rays, exposure, grain
    s = rep(s, """  vec2 res = vec2(1920.000000, 1080.000000);
  vec2 ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  vec3 ro = vec3(0.0, CAM_H, 0.0);
  vec3 dir = normalize(vec3(ndc.x * 1.777778 * 0.466300,
                            ndc.y * 0.466300 - 0.050000, -1.0));""",
            """  vec2 res = u_res;
  vec2 ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  float w = loop_w();
  vec3 ro = vec3(0.45 * sin(w), CAM_H + 0.14 * sin(w * 2.0 + 0.6),
                 0.85 * sin(w + 1.1));
  vec3 dir = normalize(vec3(ndc.x * (res.x / res.y) * 0.466300 +
                            0.010 * sin(w * 2.0),
                            ndc.y * 0.466300 - 0.050000 +
                            0.006 * sin(w * 3.0 + 2.0), -1.0));""",
            label="camera loop path")
    s = rep(s, "    col = col * (1.0 - clouds.a) + clouds.rgb;",
            """    col = col * (1.0 - clouds.a) + clouds.rgb;
    float mu = max(dot(dir, SUN_DIR), 0.0);
    float ang = atan(dir.y - SUN_DIR.y, dir.x - SUN_DIR.x);
    float shafts = pow(mu, 6.0) * (0.5 + 0.5 * sin(ang * 7.0 + 1.3)) *
                   (0.5 + 0.5 * sin(ang * 13.0));
    col = col + SUN_COL * shafts * 0.055 * (1.0 - clouds.a * 0.55);""",
            label="god rays")
    s = rep(s, "col = aces(col * 1.02);",
            "float exposure = 1.02 * (1.0 + 0.055 * sin(loop_w() * 2.0 + 1.7) +\n"
            "                         0.03 * sin(loop_w() * 5.0));\n"
            "  col = aces(col * exposure);",
            label="exposure adapt (analytic approx)")
    s = rep(s, "float dither = (hashf(ivec3(int(frag.x), int(frag.y), 13)) - 0.5) / 255.0;",
            "float grain_seed = mod(floor(u_time * 24.0), 384.0);\n"
            "  float dither = (hashf(ivec3(int(frag.x), int(frag.y),\n"
            "                              int(grain_seed) + 13)) - 0.5) * 0.012;",
            label="film grain loop seed")
    return s


def make_wgsl(src: str) -> str:
    s = src
    s = rep(s, "const FLIP: f32 = -1.0;",
            "const FLIP: f32 = -1.0;\n"
            "struct Uniforms { time: f32, res: vec2<f32>, pad: f32 };\n"
            "@group(0) @binding(0) var<uniform> U: Uniforms;",
            label="wgsl uniforms")
    s = rep(s, "const MARCH_STEPS: i32 = 64;", "const MARCH_STEPS: i32 = 64;",
            label="wgsl march")
    s = rep(s, "const LIGHT_STEPS: i32 = 8;", "const LIGHT_STEPS: i32 = 8;",  # preset light_steps
            label="wgsl light")
    s = rep(s, "fn cloud_profile", WGSL_DYN + "\nfn cloud_profile",
            label="wgsl dyn")
    s = rep(s, "var q: vec3<f32> = p + FIELD_OFF + warp * vec3<f32>(520.0, 80.0, 380.0);",
            "var q: vec3<f32> = p + FIELD_OFF + warp * vec3<f32>(520.0, 80.0, 380.0)\n"
            "           + vec3<f32>(22.0 * sin(loop_w()) * (0.6 + 0.4 * gust()), 0.0,\n"
            "                       6.0 * sin(loop_w() * 2.0 + 1.0));",
            label="wgsl cloud drift")
    s = rep(s, "var cq: vec3<f32> = vec3<f32>(p.x * 0.00032, p.y * 0.004, p.z * 0.0021);",
            "var cq: vec3<f32> = vec3<f32>(p.x * 0.00032 + 0.02 * sin(loop_w() + 0.5),\n"
            "                              p.y * 0.004, p.z * 0.0021);",
            label="wgsl cirrus")
    s = rep(s, """  h += 0.22 * sin(dot(p, vec2<f32>(0.06, 0.34)));
  h += 0.13 * sin(dot(p, vec2<f32>(-0.21, 0.68)) + 1.7);
  h += 0.06 * sin(dot(p, vec2<f32>(0.55, 1.35)) + 4.1);
  h += 0.03 * sin(dot(p, vec2<f32>(-1.4, 2.6)) + 2.3); h += 0.045 * sin(dot(p, vec2<f32>(0.83, -0.47)) + 0.9); h += 0.02 * sin(dot(p, vec2<f32>(-2.9, 1.1)) + 5.2);
  return h;""",
            """  let w = loop_w();
  h += 0.22 * sin(dot(p, vec2<f32>(0.06, 0.34)) - w * 9.0);
  h += 0.13 * sin(dot(p, vec2<f32>(-0.21, 0.68)) + 1.7 - w * 14.0);
  h += 0.06 * sin(dot(p, vec2<f32>(0.55, 1.35)) + 4.1 - w * 23.0);
  h += 0.03 * sin(dot(p, vec2<f32>(-1.4, 2.6)) + 2.3 - w * 37.0);
  h += 0.045 * sin(dot(p, vec2<f32>(0.83, -0.47)) + 0.9 - w * 29.0);
  h += 0.02 * sin(dot(p, vec2<f32>(-2.9, 1.1)) + 5.2 - w * 47.0);
  return h * (0.80 + 0.35 * gust());""", label="wgsl wave time")
    s = rep(s, """    let n0 = fbm(vec3<f32>(p * 0.55, 3.0), 2);
    let nx = fbm(vec3<f32>((p + vec2<f32>(0.18, 0.0)) * 0.55, 3.0), 2);
    let nz = fbm(vec3<f32>((p + vec2<f32>(0.0, 0.18)) * 0.55, 3.0), 2);
    n = normalize(n + vec3<f32>((n0 - nx) * 3.3, 0.0, (n0 - nz) * 3.3) * detail);""",
            """    let drift = vec2<f32>(0.35 * sin(loop_w() * 5.0),
                          0.35 * sin(loop_w() * 7.0 + 1.0));
    let n0 = fbm(vec3<f32>(p * 0.55 + drift, 3.0), 2);
    let nx = fbm(vec3<f32>((p + vec2<f32>(0.18, 0.0)) * 0.55 + drift, 3.0), 2);
    let nz = fbm(vec3<f32>((p + vec2<f32>(0.0, 0.18)) * 0.55 + drift, 3.0), 2);
    n = normalize(n + vec3<f32>((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) *
                  detail * (0.70 + 0.60 * gust()));""",
            label="wgsl water detail")
    s = rep(s, "var wet: f32 = smoothstep(0.55, 0.05, p.y);",
            "let wlevel = 0.42 + 0.28 * sin(loop_w() * 4.0 + p.x * 0.12);\n"
            "  var wet: f32 = 1.0 - smoothstep(wlevel - 0.30, wlevel + 0.38, p.y);",
            label="wgsl rock wetline")
    s = rep(s, "var wet: f32 = 1.0 - smoothstep(2.0, 10.0, d);",
            "var wet: f32 = sand_wetness(p, d);", label="wgsl sand wetness")
    s = rep(s, "albedo = albedo * (0.88 + 0.24 * fine * fade + 0.10 * (1.0 - fade));",
            """albedo = albedo * (0.88 + 0.24 * fine * fade + 0.10 * (1.0 - fade));
  let shell = hash21(floor(p.xz / 0.11), 83.0);
  if (shell > 0.996) { albedo = mix(albedo, vec3<f32>(0.85, 0.72, 0.66), 0.8); }
  let weed = smoothstep(0.72, 0.90, fbm(vec3<f32>(p.x * 0.8, 11.0, p.z * 0.25), 2)) *
             (1.0 - smoothstep(2.0, 6.0, d));
  albedo = mix(albedo, vec3<f32>(0.08, 0.14, 0.07), weed * 0.55);""",
            label="wgsl shell/weed")
    s = rep(s, "col = col + SUN_COL * glint * 3.2 * shadow;",
            "col = col + SUN_COL * glint * 3.2 * shadow * (1.0 - wet * 0.85);",
            label="wgsl glint")
    s = rep(s, "col = col + vec3<f32>(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;",
            """col = col + vec3<f32>(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;
  let ca = pow(abs(sin(p.x * 6.3 + 2.0 * sin(p.z * 5.1 + loop_w() * 6.0)) *
                   sin(p.z * 7.4 + 2.0 * sin(p.x * 4.7 - loop_w() * 5.0))), 3.0);
  col = col + SUN_COL * ca * wet * 0.20 * shadow;""",
            label="wgsl caustics")
    s = rep(s, """  var lace: f32 = fbm(vec3<f32>(p.x * 1.6, 5.0, p.z * 1.6), 3);
  var bubble: f32 = hash21(floor(p.xz * 13.0), 51.0);
  var wash: f32 = (1.0 - smoothstep(0.0, 1.7, d)) *
               smoothstep(0.32, 0.78, lace + 0.30 * bubble + 0.18 * sin(d * 3.2));""",
            """  var lace: f32 = fbm(vec3<f32>(p.x * 1.6, 5.0, p.z * 1.6), 3);
  var bubble: f32 = foam_bubbles(p.xz, 13.0);
  var sw_edge: f32 = swash_edge(p.x);
  var phase: f32 = swash_phase(p.x);
  var lead: f32 = (1.0 - smoothstep(0.0, 0.9, abs(d - sw_edge))) *
                  smoothstep(0.22, 0.72, lace + 0.45 * bubble);
  var riv: f32 = rivulet(p) * backwash_env(phase) * wet *
                 smoothstep(0.35, 0.80,
                            fbm(vec3<f32>(p.x * 2.2, 6.0, p.z * 0.45 + phase * 2.2), 2) +
                            0.4 * bubble);
  var wash: f32 = clamp(lead + riv * 0.45, 0.0, 1.0);""",
            label="wgsl sand foam")
    head, tail = s.split("fn shade_ground_v2", 1)
    tail = rep(tail, """  var d: f32 = p.z - shore;
  var shadow: f32 = cloud_shadow(p) * rock_ground_shadow(p.xz);""",
               """  var d: f32 = p.z - shore;
  var sw_edge: f32 = swash_edge(p.x);
  var phase: f32 = swash_phase(p.x);
  var shadow: f32 = cloud_shadow(p) * rock_ground_shadow(p.xz);""",
               label="wgsl ground edge")
    tail = rep(tail, "if (d < 0.0) {", "if (d < sw_edge) {", label="wgsl water region")
    tail = rep(tail, """    var sss: vec3<f32> = vec3<f32>(0.01, 0.11, 0.10) * crest *
               pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0)) + sss;
    var rough: f32 = mix(0.028, 0.20, clamp(t / 900.0, 0.0, 1.0));""",
               """    var sss: vec3<f32> = vec3<f32>(0.01, 0.13, 0.11) * crest *
               pow(max(dot(dir, SUN_DIR), 0.0), 4.0) * 1.1 * shadow;
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0)) + sss;
    var depth: f32 = sw_edge - d;
    var shallow: f32 = 1.0 - smoothstep(0.0, 2.6, depth);
    col = mix(col, vec3<f32>(0.16, 0.12, 0.09) * (0.4 + 0.6 * shadow) +
                   SUN_COL * 0.10, shallow * 0.30);
    var rough: f32 = mix(0.028, 0.20, clamp(t / 900.0, 0.0, 1.0)) *
                     (0.75 + 0.50 * gust());""",
               label="wgsl sss shallow")
    tail = rep(tail, """    var lace: f32 = fbm(vec3<f32>(p.x * 1.7, 5.0, p.z * 1.7), 3);
    var bubble: f32 = hash21(floor(p.xz * 11.0), 53.0);
    var band: f32 = sin(d * 2.4 + lace * 5.0);
    var shore_foam: f32 = smoothstep(-4.5, -0.4, d) *
                       smoothstep(0.58, 1.08, band * 0.5 + lace * 0.55 + bubble * 0.38);
    var crest_foam: f32 = smoothstep(0.72, 0.95, crest) *
                       smoothstep(0.55, 0.85, lace + bubble * 0.25);
    var rd: f32 = rock_xz_dist(p.xz);
    var ring: f32 = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    var ring_foam: f32 = ring * smoothstep(0.30, 0.75, lace + bubble * 0.35);
    var shallow: vec3<f32> = vec3<f32>(0.10, 0.23, 0.22) + SUN_COL * 0.10 * shadow;
    col = mix(col, shallow, smoothstep(-8.0, -0.5, d) * 0.75);
    var foam: f32 = clamp(shore_foam + crest_foam * 0.7 + ring_foam, 0.0, 1.0) * 0.82;""",
               """    var lace: f32 = fbm(vec3<f32>(p.x * 1.7, 5.0, p.z * 1.7), 3);
    var bubble: f32 = foam_bubbles(p.xz, 11.0);
    var lead: f32 = exp(-abs(depth - 0.18) * 1.9) *
                    smoothstep(0.20, 0.72, lace + 0.50 * bubble);
    var br: f32 = fract((-d) / 11.0 - U.time / SWASH_T + 0.15 * sin(p.x * 0.06));
    var breaker: f32 = smoothstep(0.0, 0.08, br) * (1.0 - smoothstep(0.08, 0.24, br)) *
                       (1.0 - smoothstep(-9.0, -4.0, d)) *
                       smoothstep(0.30, 0.75, lace + 0.4 * bubble);
    var streak: f32 = backwash_env(phase) * (1.0 - smoothstep(0.0, 3.2, depth)) *
                      smoothstep(0.42, 0.82,
                                 fbm(vec3<f32>(p.x * 2.4, 6.0, p.z * 0.38 + phase * 2.4), 2) +
                                 0.35 * bubble);
    var crest_foam: f32 = smoothstep(0.72, 0.95, crest) *
                          smoothstep(0.55, 0.85, lace + bubble * 0.35);
    var rd: f32 = rock_xz_dist(p.xz);
    var ring: f32 = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    var pulse: f32 = 0.55 + 0.85 * swash_profile(phase) * swash_profile(phase);
    var ring_foam: f32 = ring * pulse *
                         smoothstep(0.28, 0.75, lace + bubble * 0.45);
    var foam: f32 = clamp(lead + breaker * 0.8 + streak * 0.55 +
                          crest_foam * 0.7 + ring_foam, 0.0, 1.0);""",
               label="wgsl water foam")
    tail = rep(tail, "ring * smoothstep(0.55, 0.9, lace) * 0.35);",
               "ring * smoothstep(0.55, 0.9, lace) * 0.35 *\n"
               "              (0.55 + 0.85 * swash_profile(phase) * swash_profile(phase)));",
               label="wgsl ring pulse")
    s = head + "fn shade_ground_v2" + tail
    s = rep(s, """  let res = vec2<f32>(1920.000000, 1080.000000);
  var ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  let ro = vec3<f32>(0.0, CAM_H, 0.0);
  let dir = normalize(vec3<f32>(ndc.x * 1.777778 * 0.466300,
                                ndc.y * 0.466300 - 0.050000, -1.0));""",
            """  let res = U.res;
  var ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  let w = loop_w();
  let ro = vec3<f32>(0.45 * sin(w), CAM_H + 0.14 * sin(w * 2.0 + 0.6),
                     0.85 * sin(w + 1.1));
  let dir = normalize(vec3<f32>(ndc.x * (res.x / res.y) * 0.466300 +
                                0.010 * sin(w * 2.0),
                                ndc.y * 0.466300 - 0.050000 +
                                0.006 * sin(w * 3.0 + 2.0), -1.0));""",
            label="wgsl camera")
    s = rep(s, "    col = col * (1.0 - clouds.a) + clouds.rgb;",
            """    col = col * (1.0 - clouds.a) + clouds.rgb;
    let mu = max(dot(dir, SUN_DIR), 0.0);
    let ang = atan2(dir.y - SUN_DIR.y, dir.x - SUN_DIR.x);
    let shafts = pow(mu, 6.0) * (0.5 + 0.5 * sin(ang * 7.0 + 1.3)) *
                 (0.5 + 0.5 * sin(ang * 13.0));
    col = col + SUN_COL * shafts * 0.055 * (1.0 - clouds.a * 0.55);""",
            label="wgsl god rays")
    s = rep(s, "col = aces(col * 1.02);",
            "let exposure = 1.02 * (1.0 + 0.055 * sin(loop_w() * 2.0 + 1.7) +\n"
            "                       0.03 * sin(loop_w() * 5.0));\n"
            "  col = aces(col * exposure);",
            label="wgsl exposure")
    s = rep(s, "let dither = (hashf(vec3<i32>(i32(frag.x), i32(frag.y), 13)) - 0.5) / 255.0;",
            "let grain_seed = fmodp(floor(U.time * 24.0), 384.0);\n"
            "  let dither = (hashf(vec3<i32>(i32(frag.x), i32(frag.y),\n"
            "                                i32(grain_seed) + 13)) - 0.5) * 0.012;",
            label="wgsl grain")
    s = brace_wgsl(s)
    assert_wgsl_braced(s, "beach wgsl")
    return s


HTML = r"""<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<title>Shuttleforge 观海 · 16s 无缝循环 (WebGPU/Metal)</title>
<style>
  body { margin:0; background:#0b0e14; color:#e8e4dc; font-family:system-ui,sans-serif; }
  header { padding:10px 14px; }
  h1 { font-size:17px; margin:0 0 6px; font-weight:600; }
  button { font-size:15px; padding:6px 14px; margin:4px 8px 4px 0; cursor:pointer; }
  button.on { outline:2px solid #e8a04c; }
  #status { font-size:13px; opacity:.85; white-space:pre-wrap; margin-top:6px; }
  canvas { width:100%; height:auto; display:block; background:#000; }
  a#dl { color:#e8a04c; font-size:15px; margin-left:8px; }
</style>
</head>
<body>
<header>
  <h1>Shuttleforge 观海宣传视频 · 16 秒无缝循环 · WebGPU（Mac 上底层 Metal 真 GPU）</h1>
  <div>
    <button data-mode="2880" class="on">2880×1800（2.8K 屏幕原生，默认）</button>
    <button data-mode="2560">2560×1440（2K）</button>
    <button data-mode="1920">1920×1080</button>
    <button data-quality="top" class="on">画质：顶级（云步进64/光8，同宣传预设）</button>
    <button data-quality="balanced">画质：均衡（云步进32/光6，保帧率，明示降档）</button>
    <button id="rec">录制完整一圈 16s WebM</button>
    <a id="dl" style="display:none">下载录制视频</a>
  </div>
  <div id="status">初始化 WebGPU…</div>
</header>
<canvas id="c" width="2880" height="1800"></canvas>
<script>
const WGSL = `__WGSL__`;
const LOOP_T = 16.0;
const LADDERS = {
  '2880': [[2880,1800],[2560,1600],[1920,1200],[1600,1000],[1280,800]],
  '2560': [[2560,1440],[1920,1080],[1600,900],[1280,720]],
  '1920': [[1920,1080],[1600,900],[1280,720],[960,540]],
};
let mode = '2880', rung = 0, recording = false;
const QUALITY = { top: [64, 8], balanced: [32, 6] };
let quality = 'top';
let device, ctx, pipeline, uniformBuf, bindGroup, canvasFormat;
const canvas = document.getElementById('c');
const statusEl = document.getElementById('status');
let adapterInfo = 'unknown';
let loopStart = performance.now();
let fpsEMA = 60, slowFrames = 0, lastT = performance.now();

// Seeded runup table, mirrors shader wave_amp() (hash mod 4 wave set).
function hashf(x, y, z) {
  let n = (Math.imul(x, 1973) + Math.imul(y, 9277) + Math.imul(z, 26699)) >>> 0;
  n = (((n << 13) >>> 0) ^ n) >>> 0;
  n = (Math.imul(n, (Math.imul(Math.imul(n, n), 15731) + 789221) >>> 0) + 1376312589) >>> 0;
  return (n & 0xffffff) / 16777216.0;
}
function waveAmp(k) {
  const ik = ((k + 2) % 4 + 4) % 4;
  const r1 = hashf(ik, 71, 3), r2 = hashf(ik, 97, 5);
  return r2 > 0.85 ? 3.8 + 1.2 * hashf(ik, 113, 7) : 1.2 + 2.6 * r1;
}
function setRes() {
  const [w, h] = LADDERS[mode][rung];
  canvas.width = w; canvas.height = h;
  if (ctx) ctx.configure({ device, format: canvasFormat, alphaMode: 'opaque' });
}
async function init() {
  if (!navigator.gpu) throw new Error('此浏览器无 WebGPU，请用 Chrome 打开');
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: 'high-performance' });
  if (!adapter) throw new Error('requestAdapter 返回空');
  try {
    const info = adapter.info || (adapter.requestAdapterInfo ? await adapter.requestAdapterInfo() : null);
    if (info) adapterInfo = [info.vendor, info.architecture, info.device, info.description]
      .filter(Boolean).join(' / ') || 'adapter info empty';
  } catch (e) { /* info optional */ }
  device = await adapter.requestDevice();
  device.lost.then(info => { statusEl.textContent = 'GPU device lost: ' + info.message; });
  ctx = canvas.getContext('webgpu');
  canvasFormat = navigator.gpu.getPreferredCanvasFormat();
  // WGSL uniform layout: time@0, res@8 (vec2 align 8), pad@16 -> 24 B
  uniformBuf = device.createBuffer({ size: 24, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
  await buildPipeline();
  setRes();
  loopStart = performance.now();
  requestAnimationFrame(frame);
}
async function buildPipeline() {
  const [march, light] = QUALITY[quality];
  const code = WGSL
    .replace('const MARCH_STEPS: i32 = 64;', `const MARCH_STEPS: i32 = ${march};`)
    .replace('const LIGHT_STEPS: i32 = 8;', `const LIGHT_STEPS: i32 = ${light};`);
  const module = device.createShaderModule({ code });
  const compilation = await module.getCompilationInfo();
  const errors = compilation.messages.filter(m => m.type === 'error');
  if (errors.length) throw new Error('WGSL 编译错误: ' +
    errors.map(m => `行${m.lineNum}: ${m.message}`).join('; '));
  pipeline = device.createRenderPipeline({
    layout: 'auto',
    vertex: { module, entryPoint: 'vs_main' },
    fragment: { module, entryPoint: 'fs_main', targets: [{ format: canvasFormat }] },
    primitive: { topology: 'triangle-list' },
  });
  bindGroup = device.createBindGroup({
    layout: pipeline.getBindGroupLayout(0),
    entries: [{ binding: 0, resource: { buffer: uniformBuf } }],
  });
}
function frame(now) {
  requestAnimationFrame(frame);
  const dt = now - lastT; lastT = now;
  if (dt > 0 && dt < 1000) fpsEMA = fpsEMA * 0.95 + (1000 / dt) * 0.05;
  // Auto-degrade internal resolution if sustained slow (not while recording).
  if (!recording && fpsEMA < 24 && rung < LADDERS[mode].length - 1) {
    if (++slowFrames > 120) { rung++; slowFrames = 0; setRes(); }
  } else slowFrames = 0;
  const t = ((now - loopStart) / 1000) % LOOP_T;
  const u = new Float32Array([t, 0, canvas.width, canvas.height, 0, 0]);  // res at byte 8
  device.queue.writeBuffer(uniformBuf, 0, u);
  const encoder = device.createCommandEncoder();
  const pass = encoder.beginRenderPass({
    colorAttachments: [{
      view: ctx.getCurrentTexture().createView(),
      loadOp: 'clear', clearValue: { r: 0, g: 0, b: 0, a: 1 }, storeOp: 'store',
    }],
  });
  pass.setPipeline(pipeline);
  pass.setBindGroup(0, bindGroup);
  pass.draw(3);
  pass.end();
  device.queue.submit([encoder.finish()]);
  const k = Math.floor(t / 4);
  statusEl.textContent =
    `adapter: ${adapterInfo}\n` +
    `内部渲染分辨率: ${canvas.width}×${canvas.height}` +
    (rung > 0 ? `（性能自动降档 ${rung}，显示为实际值）` : '（原生）') +
    `  FPS≈${fpsEMA.toFixed(1)}  画质=${quality === 'top' ? '顶级' : '均衡'}` +
    ` 云步进${QUALITY[quality][0]}/光${QUALITY[quality][1]}（实际值）` +
    `  循环 t=${t.toFixed(2)}/16s  ` +
    `本浪上冲目标≈${waveAmp(k).toFixed(2)}m（浪群组第 ${k + 1}/4 浪）` +
    (recording ? '\n录制中…完整一圈后自动停' : '');
}
for (const b of document.querySelectorAll('button[data-mode]')) {
  b.onclick = () => {
    mode = b.dataset.mode; rung = 0;
    document.querySelectorAll('button[data-mode]').forEach(x => x.classList.toggle('on', x === b));
    setRes();
  };
}
for (const b of document.querySelectorAll('button[data-quality]')) {
  b.onclick = async () => {
    quality = b.dataset.quality;
    document.querySelectorAll('button[data-quality]').forEach(x => x.classList.toggle('on', x === b));
    if (device) await buildPipeline();
  };
}
document.getElementById('rec').onclick = () => {
  if (recording) return;
  const mime = ['video/webm;codecs=vp9', 'video/webm;codecs=vp8', 'video/webm']
    .find(m => window.MediaRecorder && MediaRecorder.isTypeSupported(m));
  if (!mime) { statusEl.textContent = '此浏览器不支持 MediaRecorder WebM'; return; }
  recording = true;
  loopStart = performance.now();  // record exactly one full loop from t=0
  const stream = canvas.captureStream(30);
  const rec = new MediaRecorder(stream, { mimeType: mime, videoBitsPerSecond: 24_000_000 });
  const chunks = [];
  rec.ondataavailable = e => { if (e.data.size) chunks.push(e.data); };
  rec.onstop = () => {
    recording = false;
    const blob = new Blob(chunks, { type: 'video/webm' });
    const a = document.getElementById('dl');
    a.href = URL.createObjectURL(blob);
    a.download = `shuttleforge_beach_loop_${canvas.width}x${canvas.height}.webm`;
    a.style.display = 'inline';
    a.textContent = `下载录制视频（${(blob.size / 1048576).toFixed(1)} MB，${canvas.width}×${canvas.height}）`;
  };
  rec.start(250);
  setTimeout(() => rec.stop(), LOOP_T * 1000);
};
init().catch(e => { statusEl.textContent = '初始化失败: ' + e.message; });
</script>
</body>
</html>
"""


def hashf(x, y, z):
    n = (x * 1973 + y * 9277 + z * 26699) & 0xFFFFFFFF
    n = (((n << 13) & 0xFFFFFFFF) ^ n) & 0xFFFFFFFF
    n = (n * ((n * n * 15731 + 789221) & 0xFFFFFFFF) + 1376312589) & 0xFFFFFFFF
    return (n & 0xFFFFFF) / 16777216.0


def wave_amp(k):
    ik = (k + 2) % 4
    r1, r2 = hashf(ik, 71, 3), hashf(ik, 97, 5)
    return 3.8 + 1.2 * hashf(ik, 113, 7) if r2 > 0.85 else 1.2 + 2.6 * r1


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    frag = (V2 / "tri_scene_opengl.frag").read_text()
    vert = (V2 / "tri_scene_opengl.vert").read_text()
    wgsl = (V2 / "tri_scene.wgsl").read_text()
    for name, text in [("opengl.frag", frag), ("wgsl", wgsl)]:
        print(f"base {name} sha256={hashlib.sha256(text.encode()).hexdigest()[:16]}")
    glsl = make_glsl(frag)
    wgsl_out = make_wgsl(wgsl)
    (OUT / "beach_scene_opengl.frag").write_text(glsl)
    (OUT / "beach_scene_opengl.vert").write_text(vert)
    (OUT / "beach_scene.wgsl").write_text(wgsl_out)
    assert "`" not in wgsl_out and "${" not in wgsl_out
    (OUT / "beach_video_webgpu.html").write_text(HTML.replace("__WGSL__", wgsl_out))
    print("wave set amps (m):", [round(wave_amp(k), 2) for k in range(4)])
    print("wrote", sorted(p.name for p in OUT.iterdir()))


if __name__ == "__main__":
    main()
