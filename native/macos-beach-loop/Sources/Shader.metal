// BeachLoop scene shader -- Metal Shading Language (MSL), compiled by the
// Metal framework at runtime from this source (embedded in the app bundle).
// Native Metal only: no web layer anywhere in this application.
// Scene: 16 s seamless beach loop -- random-range wave swash, wet/dry sand,
// raised volumetric clouds, sun below the cloud deck back-lighting the
// camera, per-grain sand shading, solid SDF rocks. Ported from the
// Shuttleforge beach-video v2 finalised scene parameters.
#include <metal_stdlib>
using namespace metal;

// Promo preset m8_sunset_promo_20261225 (sun elev 2.6 deg, az -4 deg);
// tools/m8_preset_sync.py enforces single-source, preset wins.
constant float3 SUN_DIR = float3(-0.069685, 0.045363, -0.996537);
constant float3 SUN_COL = float3(1.0, 0.52, 0.26);
constant float COVERAGE = 0.480000;
constant float SLAB_LO = 300.000000;
constant float SLAB_HI = 620.000000;
constant float3 FIELD_OFF = float3(-700.000000, 0.000000, 950.000000);
constant float CAM_H = 6.000000;
constant float SHORE_Z = -26.000000;
constant float FLIP = -1.0;
struct Uniforms {
    float time;      // offset 0
    float resX;      // offset 4
    float resY;      // offset 8
    float pad0;      // offset 12
    int marchSteps;  // offset 16
    int lightSteps;  // offset 20
    int pad1;        // offset 24
    int pad2;        // offset 28  (total 32 bytes, matches Swift struct)
};

uint hash3(int3 p, constant Uniforms &U) {
  uint n = uint(p.x) * 1973u + uint(p.y) * 9277u + uint(p.z) * 26699u;
  n = (n << 13u) ^ n;
  return n * (n * n * 15731u + 789221u) + 1376312589u;
}
float hashf(int3 p, constant Uniforms &U) {
  return float(hash3(p, U) & 0xffffffu) / 16777216.0;
}
float vnoise(float3 p, constant Uniforms &U) {
  auto i = int3(floor(p));
  auto fr = p - floor(p);
  auto u = fr * fr * (3.0 - 2.0 * fr);
  auto n000 = hashf(i, U);
  auto n100 = hashf(i + int3(1, 0, 0), U);
  auto n010 = hashf(i + int3(0, 1, 0), U);
  auto n110 = hashf(i + int3(1, 1, 0), U);
  auto n001 = hashf(i + int3(0, 0, 1), U);
  auto n101 = hashf(i + int3(1, 0, 1), U);
  auto n011 = hashf(i + int3(0, 1, 1), U);
  auto n111 = hashf(i + int3(1, 1, 1), U);
  return mix(mix(mix(n000, n100, u.x), mix(n010, n110, u.x), u.y),
             mix(mix(n001, n101, u.x), mix(n011, n111, u.x), u.y), u.z);
}
float fbm(float3 p_in, int oct, constant Uniforms &U) {
  auto p = p_in;
  auto a = 0.5; auto s = 0.0; auto norm = 0.0;
  for (int k = 0; k < 4; k++) {
    if (k >= oct) { break; }
    s += a * vnoise(p, U); norm += a; a *= 0.5;
    p = p * 2.03 + float3(17.3, 9.1, 5.7);
  }
  return s / norm;
}

// ---- beach video dynamics: 16 s seamless loop (all terms periodic) ----
constant float LOOP_T = 16.0;
constant float SWASH_T = 4.0;
constant float TAU = 6.2831853;
float loop_w(constant Uniforms &U) { return TAU * U.time / LOOP_T; }
float gust(constant Uniforms &U) {
  auto w = loop_w(U);
  return clamp(0.55 + 0.30 * sin(w * 3.0 + 0.7) + 0.20 * sin(w * 7.0 + 2.1),
               0.05, 1.0);
}
float fmodp(float x, float y, constant Uniforms &U) { return x - y * floor(x / y); }
float wave_amp(float k, constant Uniforms &U) {
  auto ik = int(fmodp(k + 2.0, 4.0, U) + 0.5);
  auto r1 = hashf(int3(ik, 71, 3), U);
  auto r2 = hashf(int3(ik, 97, 5), U);
  auto a = 1.2 + 2.6 * r1;
  if (r2 > 0.85) { a = 3.8 + 1.2 * hashf(int3(ik, 113, 7), U); }
  return a;
}
float swash_profile(float u, constant Uniforms &U) {
  if (u < 0.38) { auto s = u / 0.38; auto q = 1.0 - s; return 1.0 - q * q * q; }
  auto s = (u - 0.38) / 0.62;
  return 1.0 - s * s * (3.0 - 2.0 * s);
}
float swash_tt(float x, constant Uniforms &U) {
  return U.time + 0.45 * sin(x * 0.045 + 1.3) + 0.20 * sin(x * 0.13);
}
float along_amp(float x, constant Uniforms &U) {
  return 0.88 + 0.20 * sin(x * 0.05 + 2.0) + 0.08 * sin(x * 0.17);
}
float tide_offset(constant Uniforms &U) { return 0.35 * sin(loop_w(U) - 1.2); }
float swash_edge(float x, constant Uniforms &U) {
  auto tt = swash_tt(x, U);
  auto k = floor(tt / SWASH_T);
  auto u = fract(tt / SWASH_T);
  auto a = wave_amp(k, U) * along_amp(x, U);
  return tide_offset(U) - 1.6 + (a + 1.6) * swash_profile(u, U);
}
float swash_phase(float x, constant Uniforms &U) { return fract(swash_tt(x, U) / SWASH_T); }
float backwash_env(float phase, constant Uniforms &U) {
  return smoothstep(0.38, 0.55, phase) * (1.0 - smoothstep(0.82, 1.0, phase));
}
float sand_wetness(float3 p, float d, constant Uniforms &U) {
  auto de = d + (fbm(float3(p.x * 0.35, 4.0, p.z * 0.35), 2, U) - 0.5) * 1.7;
  auto wet = 1.0 - smoothstep(0.2, 2.4, de - tide_offset(U));
  auto tt = swash_tt(p.x, U);
  auto k = floor(tt / SWASH_T);
  for (int j = 0; j < 6; j++) {
    auto kk = k - float(j);
    auto a = wave_amp(kk, U) * along_amp(p.x, U) + tide_offset(U);
    auto age = tt - (kk + 0.38) * SWASH_T;
    if (de < a + 0.3) {
      auto w = exp(-max(age, 0.0) / 26.0);
      w = w * (1.0 - smoothstep(a - 0.7, a + 0.3, de));
      if (age < 0.0) { w = w * clamp((swash_edge(p.x, U) - de) * 1.5 + 0.15, 0.0, 1.0); }
      wet = max(wet, w);
    }
  }
  return clamp(wet, 0.0, 1.0);
}
float foam_bubbles(float2 p, float scale, constant Uniforms &U) {
  auto cell = floor(p * scale);
  auto ic = int2(int(cell.x), int(cell.y));
  auto h = hashf(int3(ic.x, ic.y, 61), U);
  auto life = fract(h + U.time * 0.5);
  auto c = (cell + float2(hashf(int3(ic.x, ic.y, 67), U),
                            hashf(int3(ic.x, ic.y, 73), U))) / scale;
  auto dist = length(p - c) * scale;
  auto disc = 1.0 - smoothstep(0.16 + 0.20 * life, 0.34 + 0.24 * life, dist);
  return disc * (1.0 - life) * (0.35 + 0.65 * h);
}
float rivulet(float3 p, constant Uniforms &U) {
  auto n = fbm(float3(p.x * 1.7, 7.0, p.z * 0.20), 2, U);
  auto ridge = 1.0 - abs(2.0 * n - 1.0);
  return smoothstep(0.78, 0.96, ridge);
}

float cloud_profile(float hf, constant Uniforms &U) {
  return smoothstep(0.0, 0.22, hf) * (1.0 - 0.75 * smoothstep(0.55, 1.0, hf));
}
float worley3(float3 p, constant Uniforms &U) {
  float3 cell = floor(p);
  float f1 = 1e5;
  for (int k = -1; k <= 1; k++) {
    for (int j = -1; j <= 1; j++) {
      for (int i = -1; i <= 1; i++) {
        float3 cc = cell + float3(float(i), float(j), float(k));
        float3 jit = float3(hashf(int3(int(cc.x), int(cc.y), int(cc.z)) + int3(101, 0, 0), U),
                        hashf(int3(int(cc.x), int(cc.y), int(cc.z)) + int3(0, 103, 0), U),
                        hashf(int3(int(cc.x), int(cc.y), int(cc.z)) + int3(0, 0, 107), U));
        float dist = length(p - (cc + jit));
        f1 = min(f1, dist);
      }
    }
  }
  return clamp(1.0 - f1, 0.0, 1.0);
}
float cloud_base_shape(float3 p, constant Uniforms &U) {
  float3 warp = float3(fbm(p * 0.00045 + float3(3.0), 2, U) - 0.5,
                   fbm(p * 0.00045 + float3(13.0), 2, U) - 0.5,
                   fbm(p * 0.00045 + float3(23.0), 2, U) - 0.5);
  float3 q = p + FIELD_OFF + warp * float3(520.0, 80.0, 380.0)
           + float3(22.0 * sin(loop_w(U)) * (0.6 + 0.4 * gust(U)), 0.0,
                       6.0 * sin(loop_w(U) * 2.0 + 1.0));
  float3 aniso = float3(q.x * 0.0016, q.y * 0.0038, q.z * 0.0016);
  float s1 = 0.62 * fbm(aniso, 3, U) + 0.38 * fbm(aniso * 3.3 + float3(7.0), 2, U);
  float s2 = fbm(aniso * 0.62 + float3(40.0), 2, U) * 0.96;
  return max(s1, s2);
}
float cloud_density(float3 p, constant Uniforms &U) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < -0.05 || hf > 1.05) { return 0.0; }
  float shape = cloud_base_shape(p, U);
  float shape_frag_n = fbm(float3(p.x * 0.042, 151.0, p.z * 0.004), 2, U);
  shape = shape + (shape_frag_n - 0.54) * 0.14;
  float thr = (1.05 - COVERAGE) + hf * hf * 0.26;
  float dens = (shape - thr) * 8.0;
  if (dens < -0.35) { return 0.0; }
  float3 bq = float3(p.x * 0.0034, p.y * 0.0030, p.z * 0.0034);
  float billow = clamp((worley3(bq + FIELD_OFF * 0.0034, U) - 0.18) * 1.9, 0.0, 1.0);
  float billow2 = clamp((worley3(bq * 3.9 + float3(5.0), U) - 0.25) * 1.85, 0.0, 1.0);
  dens = dens + (billow - 0.45) * (0.40 + 2.0 * hf);
  dens = dens + (billow2 - 0.45) * 0.70 * hf;
  float tower = fbm(float3(p.x * 0.0019, p.y * 0.0012 + 43.0, p.z * 0.0019), 2, U);
  dens = dens + (tower - 0.50) * 1.15 * smoothstep(0.08, 0.55, hf);
  float tower_core = smoothstep(0.60, 0.74, tower);
  dens = dens + tower_core * 0.76 * smoothstep(0.08, 0.55, hf);
  dens = dens * mix(0.88, 0.67, hf);
  float top_ero = fbm(float3(p.x * 0.009, p.y * 0.009, p.z * 0.009) + float3(41.0), 2, U);
  dens = dens - max(top_ero - 0.40, 0.0) * 1.40 * smoothstep(0.45, 0.85, hf) * (1.0 - 0.65 * tower_core);
  float hole_band = smoothstep(-0.30, 0.05, dens) * (1.0 - smoothstep(0.30, 0.75, dens));
  float hole_n = fbm(float3(p.x * 0.045, p.y * 0.045, p.z * 0.045) + float3(61.0), 2, U);
  dens = dens + hole_band * 1.30 * (hole_n - 0.42) * (0.35 + 0.65 * hf);
  dens = dens - (1.0 - tower_core) * 0.42 * smoothstep(0.08, 0.55, hf) * smoothstep(0.10, 0.60, dens);
  float tower_flank = 4.0 * tower_core * (1.0 - tower_core);
  float flank_n = fbm(float3(p.x * 0.017, p.y * 0.017, p.z * 0.017) + float3(71.0), 2, U);
  dens = dens - tower_flank * max(flank_n - 0.40, 0.0) * 1.52 * smoothstep(0.08, 0.55, hf);
  float ero = fbm(float3(p.x * 0.021, p.y * 0.021, p.z * 0.021) + float3(7.0), 2, U);
  dens = dens - (ero - 0.5) * (0.30 + 1.0 * hf);
  float edge_band = smoothstep(-0.22, 0.12, dens) * (1.0 - smoothstep(0.50, 1.05, dens));
  float edge_n = fbm(float3(p.x * 0.060, p.y * 0.058, p.z * 0.060) + float3(17.0), 2, U);
  dens = dens - (edge_n - 0.44) * 1.55 * edge_band;
  float inner_band = smoothstep(0.35, 0.90, dens);
  float inner_n = fbm(float3(p.x * 0.034 + p.z * 0.013, p.y * 0.034, p.z * 0.034 - p.x * 0.013) + float3(29.0), 2, U);
  dens = dens + (inner_n - 0.50) * 1.55 * inner_band;
  float lens_band = smoothstep(-0.35, -0.05, dens) * (1.0 - smoothstep(0.05, 0.35, dens));
  float lens_n = fbm(float3(p.x * 0.036, 141.0, p.z * 0.004), 2, U);
  dens = dens + lens_band * (lens_n - 0.55) * 1.10 * (1.0 - smoothstep(0.40, 0.75, hf));
  float wing_band = smoothstep(-0.05, 0.08, dens) * (1.0 - smoothstep(0.30, 0.58, dens));
  float wing_n = fbm(float3(p.x * 0.052, p.y * 0.034 + 163.0, p.z * 0.006), 2, U);
  dens = dens * mix(1.0, 1.00 + 0.00 * wing_n, wing_band * (1.0 - smoothstep(0.35, 0.70, hf)));
  dens = max(dens - 0.05, 0.0) * 1.06;
  dens = clamp(dens, 0.0, 1.3);
  float base_n = fbm(float3(p.x * 0.006, 127.0, p.z * 0.006), 2, U);
  float base_frag_n = fbm(float3(p.x * 0.030, 139.0, p.z * 0.004), 2, U);
  float base_mod_n = fbm(float3(p.x * 0.004, 173.0, p.z * 0.0004), 2, U);
  float base_mod = 0.45 + 1.24 * base_mod_n;
  float base_flat = smoothstep(-0.035, 0.05, hf + (shape - 0.55) * 0.14 + ((base_n - 0.50) * 0.16 + (base_frag_n - 0.52) * 0.13) * base_mod + (base_mod_n - 0.66) * 0.26);
  float top_fade = 1.0 - smoothstep(0.82, 1.05, hf);
  dens = pow(clamp(dens / 1.3, 0.0, 1.0), 1.45) * 1.3;
  float dens_out = dens * base_flat * top_fade * mix(1.15, 1.0, smoothstep(0.0, 0.35, hf)) * 1.5;
  return 2.20 * tanh(dens_out / 2.20);
}
float cloud_density_cheap(float3 p, constant Uniforms &U) {
  float hf = (p.y - SLAB_LO) / (SLAB_HI - SLAB_LO);
  if (hf < 0.0 || hf > 1.0) { return 0.0; }
  float shape = cloud_base_shape(p, U);
  float thr = (1.05 - COVERAGE) + hf * hf * 0.26;
  float dens = clamp((shape - thr) * 8.0, 0.0, 1.3);
  float dens_raw = (shape - thr) * 8.0;
  float cheap_hole = smoothstep(-0.30, -0.05, dens_raw) * (1.0 - smoothstep(0.05, 0.30, dens_raw));
  dens = dens + cheap_hole * 0.17 * (0.15 + 0.85 * hf);
  float cheap_tower = fbm(float3(p.x * 0.0019, p.y * 0.0012 + 43.0, p.z * 0.0019), 2, U);
  float cheap_tower_core = smoothstep(0.60, 0.74, cheap_tower);
  dens = dens + cheap_hole * ((cheap_tower - 0.50) * 0.52 + cheap_tower_core * 0.35) * smoothstep(0.08, 0.55, hf);
  float cheap_lens_n = fbm(float3(p.x * 0.028, 143.0, p.z * 0.004), 2, U);
  dens = dens + cheap_hole * (cheap_lens_n - 0.30) * 0.65 * smoothstep(0.08, 0.55, hf);
  dens = pow(clamp(dens / 1.3, 0.0, 1.0), 1.45) * 1.3;
  float base_flat = smoothstep(-0.01, 0.03, hf);
  return dens * base_flat * (1.0 - smoothstep(0.82, 1.05, hf)) * mix(1.15, 1.0, smoothstep(0.0, 0.35, hf)) * 1.5;
}
float light_transmittance(float3 p, constant Uniforms &U) {
  auto acc = 0.0; auto dt = 17.0; auto t = 0.0;
  for (int k = 0; k < U.lightSteps; k++) {
    t += dt;
    acc += cloud_density_cheap(p + SUN_DIR * t, U) * dt;
    dt *= 1.55;
  }
  return exp(-acc * 0.017);
}
float3 sky_color(float3 dir, constant Uniforms &U) {
  float h = clamp(dir.y, 0.0, 1.0);
  float3 col = mix(float3(0.79, 0.43, 0.32), float3(0.537, 0.368, 0.320),
                 smoothstep(0.0, 0.014, h));
  col = mix(col, float3(0.488, 0.346, 0.312), smoothstep(0.034, 0.070, h));
  col = mix(col, float3(0.222, 0.208, 0.258), smoothstep(0.065, 0.34, h));
  float haze_var = fbm(float3(dir.x * 6.0, dir.y * 22.0, dir.z * 6.0), 2, U);
  col = col * (0.92 + 0.16 * haze_var * (1.0 - smoothstep(0.0, 0.25, h)));
  col = col + float3(0.85, 0.40, 0.22) * pow(1.0 - h, 10.0) * 0.09;
  float sky_lum = dot(col, float3(0.299, 0.587, 0.114));
  col = mix(float3(sky_lum), col, mix(1.0, 0.87, smoothstep(0.010, 0.080, h)));
  float sky_band_w = smoothstep(0.0, 0.004, h) * (1.0 - smoothstep(0.055, 0.11, h));
  float sky_band_lum = dot(col, float3(0.299, 0.587, 0.114));
  col = mix(float3(sky_band_lum), col, 1.0 - 0.14 * sky_band_w);
  col = col * (1.0 - 0.085 * sky_band_w);
  col = col * (1.0 - 0.12 * smoothstep(0.03, 0.30, h));
  float sd = max(dot(dir, SUN_DIR), 0.0);
  col = col + SUN_COL * (pow(sd, 10.0) * 0.055 + pow(sd, 200.0) * 0.044 + pow(sd, 1100.0) * 0.040 + pow(sd, 4200.0) * 0.055);
  float sun_fwd = 0.00010 * (1.0 - 0.98 * 0.98) / pow(1.0 + 0.98 * 0.98 - 2.0 * 0.98 * sd, 1.5);
  col = col + SUN_COL * sun_fwd;
  float3 sun_refr_dir = normalize(float3(dir.x, SUN_DIR.y + (dir.y - SUN_DIR.y) * 1.18, dir.z));
  float sd_disc = max(dot(sun_refr_dir, SUN_DIR), 0.0);
  float sun_disc = smoothstep(0.99991, 0.99995, sd_disc);
  float sun_mu = sqrt(clamp(1.0 - (1.0 - sd_disc) / (1.0 - 0.99995), 0.0, 1.0));
  float sun_limb = 0.08 + 0.92 * pow(sun_mu, 1.15);
  float3 sun_disc_col = mix(float3(0.97, 0.13, 0.03), float3(1.0, 0.155, 0.020), sun_limb) * 5.70 * mix(0.76, 1.0, sun_limb);
  sun_disc_col = sun_disc_col + float3(1.0, 0.45, 0.17) * 1.55 * pow(sun_mu, 3.60);
  float sun_moat_w = 1.0 - smoothstep(0.62, 0.92, sun_mu);
  sun_disc_col = sun_disc_col + float3(1.0, 0.55, 0.24) * 0.76 * sun_moat_w;
  float sun_vgrad = clamp(0.5 + (dir.y - SUN_DIR.y) * 79.0, 0.0, 1.0);
  sun_disc_col = sun_disc_col * (1.0 - 0.24 * (1.0 - sun_vgrad)) * mix(float3(1.0, 0.68, 0.48), float3(1.0, 1.0, 1.0), sun_vgrad);
  float sun_lower = clamp((SUN_DIR.y - dir.y) * 55.0, 0.0, 1.0);
  sun_disc_col = sun_disc_col * (1.0 - 0.13 * sun_lower * sun_lower) * mix(float3(1.0, 1.0, 1.0), float3(1.0, 0.72, 0.55), 0.13 * sun_lower);
  sun_disc_col = mix(col * 0.92, sun_disc_col, 1.0 - 0.55 * (1.0 - pow(sun_mu, 0.45)));
  col = mix(col, sun_disc_col, sun_disc * 0.96);
  float sun_edge_scatter_w = exp(-max(0.99995 - sd_disc, 0.0) / 0.000032) * (1.0 - sun_disc);
  col = col + float3(1.0, 0.42, 0.18) * 0.09 * sun_edge_scatter_w;
  return col;
}
float hg_phase(float mu, float g, constant Uniforms &U) {
  float den = 1.0 + g * g - 2.0 * g * mu;
  return (1.0 - g * g) / (den * sqrt(max(den, 0.001)));
}
float4 march_clouds(float3 ro, float3 dir, float jitter, constant Uniforms &U) {
  if (dir.y < 0.006) { return float4(0.0); }
  float t0 = (SLAB_LO - ro.y) / dir.y;
  float t1 = (SLAB_HI - ro.y) / dir.y;
  t1 = min(t1, 3800.0);
  if (t1 <= t0) { return float4(0.0); }
  float dt = (t1 - t0) / float(U.marchSteps);
  float mu = dot(dir, SUN_DIR);
  float phase = (0.66 * hg_phase(mu, 0.64, U) + 0.34 * hg_phase(mu, -0.28, U));
  phase = phase / (4.0 * 3.14159265) * 2.9;
  float3 acc = float3(0.0);
  float trans = 1.0;
  float t = t0 + dt * jitter;
  for (int k = 0; k < U.marchSteps; k++) {
    float3 p = ro + dir * t;
    float dens = cloud_density(p, U) * mix(1.0, 0.03, smoothstep(0.9992, 0.99995, mu));
    if (dens > 0.004) {
      float lt = light_transmittance(p, U);
      float cloud_lt_sharp = pow(lt, 1.08);
      float hf = clamp((p.y - SLAB_LO) / (SLAB_HI - SLAB_LO), 0.0, 1.0);
      float cloud_top_w = smoothstep(0.38, 0.88, hf);
      float cloud_vert_w = smoothstep(0.04, 0.80, hf);
      float3 ambient = mix(float3(0.065, 0.062, 0.075), float3(0.382, 0.362, 0.366), hf);
      float ao = exp(-dens * 2.0);
      ambient = ambient * (0.60 + 0.40 * ao);
      ambient = ambient * (1.0 + 0.75 * cloud_top_w * (1.0 - ao));
      ambient = ambient * mix(0.70, 1.0, cloud_vert_w);
      float3 sun_tint = mix(float3(0.80, 0.46, 0.30), float3(0.99, 0.73, 0.54), hf);
      sun_tint = sun_tint * mix(float3(1.0), float3(0.88, 0.98, 1.14),
                                0.35 * (1.0 - cloud_vert_w));
      float powder = 1.0 - exp(-dens * dt * 0.10);
      float3 direct = sun_tint * 2.02 * cloud_lt_sharp * phase * mix(0.35, 1.0, powder);
      float3 cloud_top_lit = sun_tint * 0.54 * cloud_top_w * (0.35 + 0.65 * cloud_lt_sharp) * mix(0.35, 1.0, powder);
      float3 cloud_bounce = float3(0.55, 0.42, 0.34) * 0.06 * (1.0 - cloud_lt_sharp) * (1.0 - cloud_top_w);
      float3 lit = direct + cloud_top_lit + cloud_bounce + ambient * (0.50 + 0.50 * cloud_lt_sharp);
      float cloud_mottle = fbm(float3(p.x * 0.018, p.y * 0.008, p.z * 0.018) + float3(53.0), 2, U);
      float cloud_inner_w = clamp(dens * 0.85, 0.0, 1.0) * (0.45 + 0.55 * cloud_top_w);
      lit = lit * (1.0 + (cloud_mottle - 0.39) * 1.38 * cloud_inner_w);
      float cloud_col = fbm(float3(p.x * 0.005, 97.0, p.z * 0.005), 2, U);
      lit = lit * (1.0 + (cloud_col - 0.50) * 0.80 * cloud_inner_w);
      float thin_w = smoothstep(0.02, 0.10, dens) * (1.0 - smoothstep(0.30, 0.65, dens));
      float thin_n = fbm(float3(p.x * 0.028, p.y * 0.028, p.z * 0.028) + float3(103.0), 2, U);
      lit = lit * (1.0 + (thin_n - 1.735) * 2.00 * thin_w);
      float lens_lit_w = smoothstep(0.02, 0.10, dens) * (1.0 - smoothstep(0.55, 1.05, dens));
      float lens_lit_n = fbm(float3(p.x * 0.048, p.y * 0.007, 137.0), 2, U);
      lit = lit * (1.0 + (lens_lit_n - 1.005) * 0.00 * lens_lit_w);
      lit = lit * (1.0 + 0.34 * (cloud_vert_w - 0.32) * cloud_inner_w * (0.35 + 0.65 * cloud_lt_sharp));
      float3 cloud_temp_tint = mix(float3(0.995, 1.00, 1.008), float3(1.010, 1.00, 0.990), lt);
      lit = lit * cloud_temp_tint;
      lit = max(lit, float3(0.0));
      float haze = 1.0 - exp(-t * 0.00032);
      lit = mix(lit, float3(0.395, 0.395, 0.398), haze * 0.22);
      float alpha = 1.0 - exp(-dens * dt * 0.0116);
      acc = acc + trans * alpha * lit;
      trans = trans * (1.0 - alpha);
      if (trans < 0.02) { break; }
    }
    t = t + dt;
  }
  float cum_alpha = 1.0 - trans;
  float3 cirrus_acc = float3(0.0);
  float cirrus_alpha = 0.0;
  if (dir.y > 0.025) {
    float ct0 = (1350.0 - ro.y) / dir.y;
    float ct1 = (1650.0 - ro.y) / dir.y;
    ct1 = min(ct1, ct0 + 6000.0);
    float cdt = (ct1 - ct0) / 8.0;
    float ctrans = 1.0;
    float ct = ct0 + cdt * jitter;
    for (int k = 0; k < 8; k++) {
      float3 p = ro + dir * ct;
      float3 cq = float3(p.x * 0.00032 + 0.02 * sin(loop_w(U) + 0.5),
                              p.y * 0.004, p.z * 0.0021);
      float wisp = fbm(cq + float3(31.0), 3, U);
      float dens = clamp((wisp - 0.58) * 2.6, 0.0, 1.0);
      float alpha = 1.0 - exp(-dens * cdt * 0.00065);
      float3 lit = mix(float3(0.365, 0.382, 0.420), float3(0.99, 0.705, 0.525),
                     pow(max(mu, 0.0), 3.0));
      cirrus_acc = cirrus_acc + ctrans * alpha * lit;
      ctrans = ctrans * (1.0 - alpha);
      ct = ct + cdt;
    }
    cirrus_alpha = 1.0 - ctrans;
  }
  float3 total = cirrus_acc * (1.0 - cum_alpha) + acc;
  float alpha_total = cum_alpha + cirrus_alpha * (1.0 - cum_alpha);
  float horizon_fade = smoothstep(0.006, 0.032, dir.y);
  return float4(total * horizon_fade, alpha_total * horizon_fade);
}
float wave_height(float2 p, constant Uniforms &U) {
  auto h = 0.0;
  auto w = loop_w(U);
  h += 0.22 * sin(dot(p, float2(0.06, 0.34)) - w * 9.0);
  h += 0.13 * sin(dot(p, float2(-0.21, 0.68)) + 1.7 - w * 14.0);
  h += 0.06 * sin(dot(p, float2(0.55, 1.35)) + 4.1 - w * 23.0);
  h += 0.03 * sin(dot(p, float2(-1.4, 2.6)) + 2.3 - w * 37.0);
  h += 0.045 * sin(dot(p, float2(0.83, -0.47)) + 0.9 - w * 29.0);
  h += 0.02 * sin(dot(p, float2(-2.9, 1.1)) + 5.2 - w * 47.0);
  return h * (0.80 + 0.35 * gust(U));
}
float3 water_normal(float2 p, float dist, constant Uniforms &U) {
  auto e = 0.35;
  auto hx = wave_height(p + float2(e, 0.0), U) - wave_height(p - float2(e, 0.0), U);
  auto hz = wave_height(p + float2(0.0, e), U) - wave_height(p - float2(0.0, e), U);
  auto n = normalize(float3(-hx / (2.0 * e), 1.0, -hz / (2.0 * e)));
  auto detail = exp(-dist * 0.012);
  if (detail > 0.02) {
    auto drift = float2(0.35 * sin(loop_w(U) * 5.0),
                          0.35 * sin(loop_w(U) * 7.0 + 1.0));
    auto n0 = fbm(float3(p * 0.55 + drift, 3.0), 2, U);
    auto nx = fbm(float3((p + float2(0.18, 0.0)) * 0.55 + drift, 3.0), 2, U);
    auto nz = fbm(float3((p + float2(0.0, 0.18)) * 0.55 + drift, 3.0), 2, U);
    n = normalize(n + float3((n0 - nx) * 2.4, 0.0, (n0 - nz) * 2.4) *
                  detail * (0.70 + 0.60 * gust(U)));
  }
  return n;
}
float ggx(float3 n, float3 v, float3 l, float rough, constant Uniforms &U) {
  auto h = normalize(v + l);
  auto ndh = max(dot(n, h), 0.0);
  auto ndl = max(dot(n, l), 0.0);
  auto ndv = max(dot(n, v), 0.0);
  auto a = rough * rough; auto a2 = a * a;
  auto den = ndh * ndh * (a2 - 1.0) + 1.0;
  auto d = a2 / (3.14159265 * den * den);
  auto k = rough * 0.5;
  auto gv = ndv / (ndv * (1.0 - k) + k);
  auto gl = ndl / (ndl * (1.0 - k) + k);
  return d * gv * gl / max(4.0 * ndv * ndl, 0.001);
}
float cloud_shadow(float3 p, constant Uniforms &U) {
  auto acc = 0.0;
  for (int k = 0; k < 4; k++) {
    auto target_y = SLAB_LO + 60.0 + float(k) * 70.0;
    auto t = (target_y - p.y) / SUN_DIR.y;
    acc += cloud_density_cheap(p + SUN_DIR * t, U);
  }
  return mix(0.35, 1.0, exp(-acc * 0.45));
}
float3 shade_ground(float3 ro, float3 dir, constant Uniforms &U) {
  auto t = -ro.y / dir.y;
  auto p = ro + dir * t;
  auto shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz, U) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  auto d = p.z - shore;
  auto shadow = cloud_shadow(p, U);
  auto v = -dir;
  float3 col;
  if (d < 0.0) {
    auto n = water_normal(p.xz, t, U);
    auto fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    auto refl = reflect(dir, n);
    refl.y = abs(refl.y);
    auto sky_refl = sky_color(refl, U);
    auto cloud_tint = fbm(float3(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2, U);
    sky_refl = mix(sky_refl, float3(0.85, 0.45, 0.38),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.55) * fres);
    auto deep = float3(0.008, 0.06, 0.09);
    auto crest = clamp(wave_height(p.xz, U) * 1.6 + 0.25, 0.0, 1.0);
    auto sss = float3(0.01, 0.11, 0.10) * crest *
              pow(max(dot(dir, SUN_DIR), 0.0), 3.0) * shadow;
    col = mix(deep, sky_refl, clamp(fres * 1.15, 0.0, 1.0)) + sss;
    auto rough = mix(0.06, 0.28, clamp(t / 900.0, 0.0, 1.0));
    col += SUN_COL * 3.0 * ggx(n, v, SUN_DIR, rough, U) *
           max(dot(n, SUN_DIR), 0.0) * shadow;
    auto lace = fbm(float3(p.x * 0.8, 5.0, p.z * 0.8), 3, U);
    auto band = sin(d * 2.4 + lace * 5.0);
    auto shore_foam = smoothstep(-4.5, -0.4, d) *
                     smoothstep(0.15, 0.75, band * 0.5 + lace * 0.7);
    auto crest_foam = smoothstep(0.72, 0.95, crest) *
                     smoothstep(0.55, 0.8, lace);
    auto foam = clamp(shore_foam + crest_foam * 0.7, 0.0, 1.0);
    col = mix(col, float3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), foam);
  } else {
    auto wet = 1.0 - smoothstep(2.0, 10.0, d);
    auto grain = fbm(float3(p.x * 5.0, 9.0, p.z * 5.0), 2, U);
    auto dry_albedo = float3(0.52, 0.40, 0.28) * (0.88 + 0.2 * grain);
    auto wet_albedo = float3(0.30, 0.22, 0.16) * (0.88 + 0.2 * grain);
    auto albedo = mix(dry_albedo, wet_albedo, wet);
    auto n = normalize(float3((grain - 0.5) * 0.25 * (1.0 - wet), 1.0,
                      (fbm(float3(p.x * 5.0 + 40.0, 9.0, p.z * 5.0), 2, U)
                       - 0.5) * 0.25 * (1.0 - wet)));
    auto ndl = max(dot(n, SUN_DIR), 0.0);
    col = albedo * (SUN_COL * 1.6 * ndl * shadow +
                    float3(0.22, 0.26, 0.38) * 0.55);
    auto fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    col += SUN_COL * 2.2 * ggx(n, v, SUN_DIR, 0.10, U) * ndl * shadow * wet;
    col += float3(0.85, 0.42, 0.30) * fres * wet * 0.55 * shadow;
    auto lace = fbm(float3(p.x * 0.8, 5.0, p.z * 0.8), 3, U);
    auto wash = (1.0 - smoothstep(0.0, 1.6, d)) *
               smoothstep(0.35, 0.8, lace + 0.25 * sin(d * 3.0));
    col = mix(col, float3(0.92, 0.88, 0.85) * (0.35 + 0.65 * shadow), wash);
  }
  auto fog = 1.0 - exp(-t * 0.0016);
  auto fog_col = mix(float3(0.95, 0.45, 0.26), float3(0.55, 0.32, 0.36),
                    clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}

float hash21(float2 cell, float seed, constant Uniforms &U) {
  return hashf(int3(int(cell.x), int(cell.y), int(seed)), U);
}
float3 rock_center(int i, constant Uniforms &U) {
  if (i == 0) { return float3(-10.5, 0.15, -22.0); }
  if (i == 1) { return float3(11.5, 0.1, -26.0); }
  if (i == 2) { return float3(-20.0, -0.1, -38.0); }
  if (i == 3) { return float3(21.0, -0.15, -44.0); }
  return float3(-4.6, -0.05, -14.0);
}
float3 rock_radii(int i, constant Uniforms &U) {
  if (i == 0) { return float3(2.4, 2.05, 1.8); }
  if (i == 1) { return float3(2.8, 2.2, 2.1); }
  if (i == 2) { return float3(3.4, 1.95, 2.4); }
  if (i == 3) { return float3(4.0, 2.15, 2.8); }
  return float3(0.8, 0.58, 0.7);
}
float rock_sdf_one(float3 p, int i, constant Uniforms &U) {
  float3 c = rock_center(i, U);
  float3 r = rock_radii(i, U);
  float3 q = (p - c) / r;
  float d = (length(q) - 1.0) * min(r.x, min(r.y, r.z));
  float disp = (fbm(p * 0.55 + c * 0.31, 3, U) - 0.5) * 1.05;
  disp = disp + (fbm(p * 1.8 + c * 0.17, 2, U) - 0.5) * 0.30;
  disp = disp + 0.025 * sin(p.y * 7.0 + fbm(p * 0.8, 2, U) * 6.0);
  float base_disp = (fbm(float3(p.x * 1.35, c.y * 7.0 + 3.0, p.z * 1.35), 2, U) - 0.5) * 0.62 *
                    (1.0 - smoothstep(-0.15, 0.85, p.y));
  return d + disp * smoothstep(-1.10, 0.35, p.y) + base_disp;
}
float rock_sdf(float3 p, constant Uniforms &U) {
  float d = 1e5;
  for (int i = 0; i < 5; i++) {
    float3 c = rock_center(i, U);
    float3 r = rock_radii(i, U);
    float bound = length(p - c) - max(r.x, max(r.y, r.z)) - 0.6;
    float di = bound;
    if (bound < 0.8) { di = rock_sdf_one(p, i, U); }
    d = min(d, di);
  }
  return d;
}
float3 rock_normal(float3 p, float eps, constant Uniforms &U) {
  float2 e = float2(1.0, -1.0) * eps;
  float d1 = rock_sdf(p + float3(e.x, e.y, e.y), U);
  float d2 = rock_sdf(p + float3(e.y, e.y, e.x), U);
  float d3 = rock_sdf(p + float3(e.y, e.x, e.y), U);
  float d4 = rock_sdf(p + float3(e.x, e.x, e.x), U);
  float3 g = float3(e.x, e.y, e.y) * d1 + float3(e.y, e.y, e.x) * d2;
  g = g + float3(e.y, e.x, e.y) * d3 + float3(e.x, e.x, e.x) * d4;
  return normalize(g);
}
float rock_soft_shadow(float3 p, constant Uniforms &U) {
  float res = 1.0;
  float t = 0.08;
  for (int k = 0; k < 10; k++) {
    float h = rock_sdf(p + SUN_DIR * t, U);
    res = min(res, 9.0 * h / t);
    t = t + clamp(h, 0.05, 0.6);
    if (res < 0.02) { break; }
    if (t > 7.0) { break; }
  }
  return clamp(res, 0.0, 1.0);
}
float rock_xz_dist(float2 p, constant Uniforms &U) {
  float d = 1e5;
  for (int i = 0; i < 5; i++) {
    float3 c = rock_center(i, U);
    float3 r = rock_radii(i, U);
    float2 q = (p - c.xz) / r.xz;
    float di = (length(q) - 1.0) * min(r.x, r.z);
    d = min(d, di);
  }
  return d;
}
float rock_ground_shadow(float2 p, constant Uniforms &U) {
  float shade = 1.0;
  float2 sdir = float2(0.09, 0.996);
  for (int i = 0; i < 5; i++) {
    float3 c = rock_center(i, U);
    float3 r = rock_radii(i, U);
    float len = min(9.0, (c.y + r.y) * 5.0);
    float2 a = c.xz;
    float2 b = c.xz + sdir * len;
    float2 pa = p - a;
    float2 ba = b - a;
    float h = clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0);
    float dist = length(pa - ba * h);
    float rad = r.x * (0.85 - 0.45 * h);
    float s = smoothstep(rad, rad * 0.35, dist) * (1.0 - h * 0.55);
    shade = min(shade, 1.0 - 0.22 * s);
  }
  return shade;
}
float3 shade_rock(float3 p, float3 dir, float t, constant Uniforms &U) {
  float eps = clamp(t * 0.0012, 0.012, 0.05);
  float3 n = rock_normal(p, eps, U);
  float3 bump_lo = float3(fbm(p * 0.90 + float3(3.0), 2, U), fbm(p * 0.90 + float3(12.0), 2, U),
                      fbm(p * 0.90 + float3(21.0), 2, U)) - 0.5;
  float3 bump_mid = float3(fbm(p * 3.5, 2, U), fbm(p * 3.5 + float3(9.0), 2, U),
                       fbm(p * 3.5 + float3(18.0), 2, U)) - 0.5;
  float3 bump_hi = float3(fbm(p * 11.0 + float3(6.0), 2, U), fbm(p * 11.0 + float3(15.0), 2, U),
                      fbm(p * 11.0 + float3(24.0), 2, U)) - 0.5;
  float3 bump = bump_lo * 1.10 + bump_mid * 0.65 + bump_hi * 0.40;
  n = normalize(n + bump);
  float3 v = -dir;
  float strata = 0.93 + 0.14 * sin(p.y * 3.1 + fbm(p * 0.7, 2, U) * 5.0);
  float tone = fbm(p * 0.85 + float3(3.0), 3, U);
  float3 albedo = mix(float3(0.14, 0.125, 0.11), float3(0.36, 0.30, 0.24), tone);
  albedo = albedo * strata;
  float crack_lo = 1.0 - smoothstep(0.0, 0.016, abs(fbm(p * 1.15 + float3(9.0), 3, U) - 0.5));
  float crack_hi = 1.0 - smoothstep(0.0, 0.011, abs(fbm(p * 3.4 + float3(19.0), 3, U) - 0.5));
  float crack = clamp(crack_lo + 0.55 * crack_hi, 0.0, 1.0);
  albedo = albedo * (1.0 - 0.32 * crack);
  float speck = hash21(floor(p.xz * 26.0) + floor(p.y * 26.0), 41.0, U);
  albedo = albedo * (0.9 + 0.25 * speck);
  float base_wob = (fbm(float3(p.x * 1.35, 3.0, p.z * 1.35), 2, U) - 0.5) * 0.55;
  auto wlevel = 0.42 + 0.28 * sin(loop_w(U) * 4.0 + p.x * 0.12);
  float wet = 1.0 - smoothstep(wlevel - 0.30, wlevel + 0.38, p.y + base_wob * 0.7);
  float algae = smoothstep(-0.15, 0.12, p.y) * smoothstep(0.45, 0.18, p.y);
  albedo = mix(albedo, float3(0.05, 0.10, 0.05), algae * 0.55);
  albedo = albedo * (1.0 - 0.45 * wet);
  float shadow = cloud_shadow(p, U) * rock_soft_shadow(p + n * 0.04, U);
  float wrap = clamp((dot(n, SUN_DIR) + 0.35) / 1.35, 0.0, 1.0);
  float3 col = albedo * (SUN_COL * 2.1 * wrap * shadow +
                       float3(0.20, 0.27, 0.42) * (0.55 + 0.45 * max(n.y, 0.0)));
  float rough = mix(0.88, 0.16, wet);
  col = col + SUN_COL * 1.6 * ggx(n, v, SUN_DIR, rough, U) *
        max(dot(n, SUN_DIR), 0.0) * shadow;
  float fres = pow(1.0 - max(dot(n, v), 0.0), 3.0);
  col = col + float3(1.0, 0.55, 0.30) * fres * 0.35 * shadow;
  float ao = (0.55 + 0.45 * clamp(p.y * 0.8 + 0.5, 0.0, 1.0)) * (1.0 - 0.30 * crack) *
             mix(0.74, 1.0, smoothstep(-0.10, 0.60, p.y + base_wob));
  return col * ao;
}
float3 sand_shade(float3 p, float d, float t, float3 v, float shadow, constant Uniforms &U) {
  float wet = sand_wetness(p, d, U);
  float fp = t * 0.00086352;
  float scale = 0.027 * (0.72 + 0.75 * fbm(float3(p.x * 0.07, 4.0, p.z * 0.07), 2, U));
  float2 gp = p.xz / scale;
  float2 cell = floor(gp);
  float f1 = 1e5;
  float f2 = 1e5;
  float2 feat = float2(0.0);
  float2 idcell = float2(0.0);
  for (int j = -1; j <= 1; j++) {
    for (int i = -1; i <= 1; i++) {
      float2 cc = cell + float2(float(i), float(j));
      float2 jit = float2(hash21(cc, 7.0, U), hash21(cc, 13.0, U));
      float2 pt = cc + 0.15 + 0.7 * jit;
      float dist = length(gp - pt);
      if (dist < f1) { f2 = f1; f1 = dist; feat = pt; idcell = cc; }
      else if (dist < f2) { f2 = dist; }
    }
  }
  float fade = clamp(0.027 / (fp * 2.4), 0.15, 1.0);
  float grain_fade = fade * exp(-max(t - 5.5, 0.0) * 0.070);
  float grain_norm = grain_fade * exp(-max(t - 5.0, 0.0) * 0.05);
  float r1 = hash21(idcell, 21.0, U);
  float r2 = hash21(idcell, 27.0, U);
  float3 albedo = float3(0.62, 0.50, 0.36);
  if (r1 < 0.55) { albedo = mix(float3(0.57, 0.45, 0.31), float3(0.69, 0.57, 0.41), r2); }
  else if (r1 < 0.75) { albedo = mix(float3(0.74, 0.62, 0.54), float3(0.80, 0.71, 0.62), r2); }
  else if (r1 < 0.94) { albedo = mix(float3(0.55, 0.38, 0.22), float3(0.68, 0.48, 0.28), r2); }
  else { albedo = mix(float3(0.16, 0.14, 0.13), float3(0.28, 0.24, 0.20), r2); }
  albedo = mix(float3(0.62, 0.50, 0.36), albedo, mix(0.38, 1.0, grain_fade));
  float fine = hash21(floor(p.xz / 0.009), 33.0, U);
  albedo = albedo * (0.915 + 0.17 * fine * grain_fade + 0.0425 * (1.0 - grain_fade));
  auto shell = hash21(floor(p.xz / 0.11), 83.0, U);
  if (shell > 0.996) { albedo = mix(albedo, float3(0.85, 0.72, 0.66), 0.8); }
  auto weed = smoothstep(0.72, 0.90, fbm(float3(p.x * 0.8, 11.0, p.z * 0.25), 2, U)) *
             (1.0 - smoothstep(2.0, 6.0, d));
  albedo = mix(albedo, float3(0.08, 0.14, 0.07), weed * 0.55);
  float edge = smoothstep(0.04, 0.34, f2 - f1);
  float dome = exp(-f1 * f1 * 2.2);
  albedo = albedo * mix(1.0, (0.70 + 0.30 * edge) * (0.90 + 0.18 * dome), grain_fade);
  float2 off = gp - feat;
  float2 tilt = float2(hash21(idcell, 37.0, U) - 0.5, hash21(idcell, 39.0, U) - 0.5) * 0.38;
  float3 gn = normalize(float3(off.x * 0.72 + tilt.x, 1.05, off.y * 0.72 + tilt.y));
  float wind_warp = fbm(float3(p.x * 0.14, 29.0, p.z * 0.14), 2, U);
  float wind_bend = fbm(float3(p.x * 0.22, 41.0, p.z * 0.22), 2, U) - 0.5;
  float wind_fjit = 1.0 + (fbm(float3(p.x * 0.16, 43.0, p.z * 0.16), 2, U) - 0.5) * 0.70;
  float wind_near_gate = exp(-max(t - 11.0, 0.0) * 0.14);
  float wind_dist_scale = clamp(pow(11.0 / max(t, 2.0), 0.55), 1.0, 2.40);
  float wind_coarse_scale = mix(1.0, wind_dist_scale, 0.85 * wind_near_gate);
  float2 sand_q = p.xz + float2(fbm(float3(p.x * 0.13, 63.0, p.z * 0.13), 2, U) - 0.5,
                            fbm(float3(p.x * 0.13, 67.0, p.z * 0.13), 2, U) - 0.5) * 3.0;
  float wind = fbm(float3(sand_q.x * 0.22 + sand_q.y * 0.10 + wind_bend * 0.80 * 0.42, 31.0, (sand_q.y * 2.40 - sand_q.x * 0.55) * wind_fjit * wind_coarse_scale + wind_warp * 1.6 + wind_bend * 0.80), 2, U);
  float wind_fine = fbm(float3(sand_q.x * 0.85 + sand_q.y * 0.35 + wind_bend * 0.80 * 0.54, 37.0, (sand_q.y * 6.50 - sand_q.x * 1.45) * wind_fjit * wind_coarse_scale + wind_warp * 3.0 + wind_bend * 0.80 * 1.62), 2, U);
  float wind_near = fbm(float3(sand_q.x * 1.10 + sand_q.y * 0.45 + wind_bend * 0.80 * 0.72, 47.0, (sand_q.y * 9.50 - sand_q.x * 1.90) * wind_fjit * wind_dist_scale + wind_warp * 4.2 + wind_bend * 0.80 * 2.40), 2, U);
  float sand_ripple_env_n = fbm(float3(p.x * 0.35, 71.0, p.z * 0.05), 2, U);
  float sand_ripple_env = mix(0.55, 1.82, sand_ripple_env_n);
  float wind_streak = (wind - 0.5) * mix(0.72, 0.10, wind_near_gate) + (wind_fine - 0.5) * 0.28 + (wind_near - 0.5) * 0.58 * wind_near_gate;
  float wind_fade = (1.0 - wet * 0.35) * clamp(1.15 - fp * 22.0, 0.35, 1.0);
  albedo = albedo * (1.0 + wind_streak * mix(0.35, 1.0, sand_ripple_env_n) * 0.30 * wind_fade);
  float ripple_ph = dot(sand_q, float2(0.30, 2.4)) * wind_coarse_scale + fbm(float3(p.x * 0.5, 2.0, p.z * 0.5), 2, U) * 4.0 + wind_bend * 0.80 * 1.80;
  float ripple_near_ph = dot(sand_q, float2(0.90, 7.20)) * wind_dist_scale + fbm(float3(p.x * 0.9, 3.0, p.z * 0.9), 2, U) * 5.0 + wind_bend * 0.80 * 2.60;
  float3 rn = float3(cos(ripple_ph) * 0.05, 0.0, cos(ripple_ph) * 0.16) * (1.0 - wet) * mix(0.40, 1.0, grain_fade) * mix(1.0, 0.14, wind_near_gate) * sand_ripple_env;
  rn = rn + float3(cos(ripple_near_ph) * 0.018, 0.0, cos(ripple_near_ph) * 0.058) * (1.0 - wet) * mix(0.40, 1.0, grain_fade) * wind_near_gate * 0.72 * sand_ripple_env;
  rn = rn + float3(wind_streak * 0.10, 0.0, wind_streak * 0.50) * wind_fade;
  float3 n = normalize(mix(float3(0.0, 1.0, 0.0), gn, grain_norm * (1.0 - wet * 0.72)) + rn);
  albedo = albedo * (1.0 - 0.48 * wet);
  float wrap = clamp((dot(n, SUN_DIR) + 0.30) / 1.30, 0.0, 1.0);
  float3 col = albedo * (SUN_COL * 1.9 * wrap * shadow +
                       float3(0.20, 0.27, 0.42) * 0.50);
  float3 h = normalize(v + SUN_DIR);
  float glint_id = step(0.90, hash21(idcell, 43.0, U));
  float glint = pow(max(dot(gn, h), 0.0), 70.0) * glint_id * grain_fade;
  glint = glint * exp(-max(t - 11.0, 0.0) * 0.045);
  col = col + SUN_COL * glint * 2.6 * shadow * (1.0 - wet * 0.85);
  float micro = step(0.986, fine) * pow(max(dot(n, h), 0.0), 40.0) * grain_fade;
  col = col + SUN_COL * micro * 1.4 * shadow * exp(-max(t - 11.0, 0.0) * 0.08);
  float3 sn = normalize(mix(n, float3(0.0, 1.0, 0.0), wet * 0.8));
  float ndl = max(dot(sn, SUN_DIR), 0.0);
  col = col + SUN_COL * 2.6 * ggx(sn, v, SUN_DIR, 0.09, U) * ndl * shadow * wet;
  float fres = 0.02 + 0.98 * pow(1.0 - max(dot(sn, v), 0.0), 5.0);
  col = col + float3(0.95, 0.50, 0.30) * fres * wet * 0.50 * shadow;
  auto ca = pow(abs(sin(p.x * 6.3 + 2.0 * sin(p.z * 5.1 + loop_w(U) * 6.0)) *
                   sin(p.z * 7.4 + 2.0 * sin(p.x * 4.7 - loop_w(U) * 5.0))), 3.0);
  col = col + SUN_COL * ca * wet * 0.20 * shadow;
  float lace = fbm(float3(p.x * 1.6, 5.0, p.z * 1.6), 3, U);
  float bubble = foam_bubbles(p.xz, 6.0, U);
  float foam_fine = fbm(float3(p.x * 13.0, 7.0, p.z * 13.0), 2, U);
  float foam_chip = fbm(float3(p.x * 24.0, 11.0, p.z * 24.0), 2, U);
  float foam_tex = clamp(lace + bubble * 0.60 + foam_fine * 0.60 + foam_chip * 0.65 - 0.88, 0.0, 1.0);
  float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(float3(p.x * 3.20, 15.0, p.z * 3.20), 2, U);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  float3 foam_col = mix(float3(0.52, 0.40, 0.30), float3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
  float sw_edge = swash_edge(p.x, U);
  float phase = swash_phase(p.x, U);
  float lead = (1.0 - smoothstep(0.0, 0.9, abs(d - sw_edge))) *
                  smoothstep(0.34, 0.90, lace + 0.45 * bubble + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
  float riv = rivulet(p, U) * backwash_env(phase, U) * wet *
                 smoothstep(0.35, 0.80,
                            fbm(float3(p.x * 2.2, 6.0, p.z * 0.45 + phase * 2.2), 2, U) +
                            0.4 * bubble);
  float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(float3(p.x * 0.62, 9.0, p.z * 0.62), 2, U)));
  float wash = clamp(lead + riv * 0.45, 0.0, 1.0) * foam_break;
  wash = wash * 0.68;
  wash = wash * mix(0.58, 1.0, foam_thick_gate);
  col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow), wash);
  return col;
}
float3 shade_ground_v2(float3 ro, float3 dir, constant Uniforms &U) {
  float t = -ro.y / dir.y;
  float3 p = ro + dir * t;
  float shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  if (p.z < shore) {
    t = (wave_height(p.xz, U) - ro.y) / dir.y;
    p = ro + dir * t;
    shore = SHORE_Z + 2.5 * sin(p.x * 0.045) + 1.2 * sin(p.x * 0.11 + 1.7);
  }
  float d = p.z - shore;
  float sw_edge = swash_edge(p.x, U);
  float phase = swash_phase(p.x, U);
  float shadow = cloud_shadow(p, U) * rock_ground_shadow(p.xz, U);
  float3 v = -dir;
  float3 col = float3(0.0);
  if (d < sw_edge) {
    float3 n = water_normal(p.xz, t, U);
    float3 n_base = n;
    float face_patch = fbm(float3(p.x * 0.18, 17.0, p.z * 0.38), 2, U);
    float rough_patch = fbm(float3(p.x * 0.55, 19.0, p.z * 0.55), 2, U);
    float sea_near_w = 1.0 - smoothstep(35.0, 90.0, t);
    float near_patch = fbm(float3(p.x * 0.38, 59.0, p.z * 0.60), 2, U);
    float near_patch_x = fbm(float3((p.x + 0.35) * 0.38, 59.0, p.z * 0.60), 2, U);
    float near_patch_z = fbm(float3(p.x * 0.38, 59.0, (p.z + 0.35) * 0.60), 2, U);
    float detail_patch = fbm(float3(p.x * 0.07, 27.0, p.z * 0.26), 2, U);
    float detail_freq = 2.30 * mix(1.0 - 0.62, 1.0 + 0.62, detail_patch);
    float ridge_warp_x = fbm(float3(p.x * 0.13, 83.0, p.z * 0.13), 2, U);
    float ridge_warp_z = fbm(float3(p.x * 0.13, 89.0, p.z * 0.13), 2, U);
    float2 ridge_p = p.xz + float2(ridge_warp_x - 0.5, ridge_warp_z - 0.5) * 2.0 * sea_near_w;
    detail_freq = detail_freq * mix(1.0, 1.18, sea_near_w);
    float slope_n0 = fbm(float3(ridge_p.x * detail_freq * 1.55, 13.0, ridge_p.y * detail_freq * 0.58), 2, U);
    float slope_nx = fbm(float3((ridge_p.x + 0.14) * detail_freq * 1.55, 13.0, ridge_p.y * detail_freq * 0.58), 2, U);
    float slope_nz = fbm(float3(ridge_p.x * detail_freq * 1.55, 13.0, (ridge_p.y + 0.14) * detail_freq * 0.58), 2, U);
    float slope_amp = 2.3 * exp(-t * 0.016);
    slope_amp = slope_amp * mix(1.0 - 0.34, 1.0 + 0.34, detail_patch);
    slope_amp = slope_amp * (1.0 + 0.42 * sea_near_w);
    slope_amp = slope_amp * mix(1.0, 0.82, sea_near_w);
    n = normalize(n + float3((slope_n0 - slope_nx) * slope_amp * 1.65, 0.0, (slope_n0 - slope_nz) * slope_amp));
    float slope_l0 = fbm(float3(p.x * 0.45, 23.0, p.z * 0.45), 2, U);
    float slope_lx = fbm(float3((p.x + 0.55) * 0.45, 23.0, p.z * 0.45), 2, U);
    float slope_lz = fbm(float3(p.x * 0.45, 23.0, (p.z + 0.55) * 0.45), 2, U);
    float slope_lamp = 1.25 * exp(-t * 0.010);
    n = normalize(n + float3((slope_l0 - slope_lx) * slope_lamp * 1.65, 0.0, (slope_l0 - slope_lz) * slope_lamp));
    n = normalize(mix(n, n_base, 0.42 * (1.0 - 0.45 * sea_near_w) * smoothstep(0.25, 0.75, face_patch)));
    n = normalize(n + float3((near_patch - near_patch_x) * 0.40, 0.0, (near_patch - near_patch_z) * 0.40) * sea_near_w);
    float fres = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    float3 refl = reflect(dir, n);
    refl.y = abs(refl.y);
    float3 sky_refl = sky_color(refl, U);
    float cloud_tint = fbm(float3(p.x * 0.004 - 3.6, 1.0, p.z * 0.004 + 2.0), 2, U);
    sky_refl = mix(sky_refl, float3(0.80, 0.48, 0.36),
                   clamp((cloud_tint - 0.42) * 1.6, 0.0, 0.36) * fres);
    float refl_excess = sky_refl.x - sky_refl.z - 0.37;
    float refl_warm = max(refl_excess, 0.0) * smoothstep(-0.10, 0.15, refl_excess);
    sky_refl = sky_refl - float3(refl_warm, refl_warm * 0.35, 0.0);
    float refl_lum = dot(sky_refl, float3(0.299, 0.587, 0.114));
    float refl_desat = mix(0.14, 0.39, clamp(t / 900.0, 0.0, 1.0));
    refl_desat = refl_desat * mix(1.0 - 0.22, 1.0 + 0.22, rough_patch);
    refl_desat = refl_desat + 0.16 * sea_near_w;
    refl_desat = refl_desat + 0.18 * sea_near_w * near_patch;
    sky_refl = mix(sky_refl, float3(refl_lum) * float3(0.99, 1.00, 1.01), refl_desat);
    float refl_mauve = max(min(sky_refl.x, sky_refl.z) - sky_refl.y, 0.0);
    sky_refl.y = sky_refl.y + refl_mauve * 0.40;
    float3 deep = float3(0.016, 0.038, 0.045);
    float wave_h = wave_height(p.xz, U);
    float crest = clamp(wave_h * 1.6 + 0.25, 0.0, 1.0);
    float trough = 1.0 - smoothstep(-0.16, 0.26, wave_h);
    deep = mix(deep, float3(0.040, 0.045, 0.045), trough * 0.80);
    float sss_gate = 0.10 + 0.90 * smoothstep(0.06, 0.32, wave_h);
    sss_gate = sss_gate * mix(0.32, 1.0, smoothstep(0.35, 0.70, face_patch));
    float3 sss = float3(0.024, 0.068, 0.056) * sss_gate * 0.60 *
               pow(max(dot(dir, SUN_DIR), 0.0), 4.0) * shadow;
    sss = sss * mix(1.0, 0.42, sea_near_w);
    float face_lift = 0.82 * trough * smoothstep(0.22, 0.78, face_patch);
    float face_fcurve = pow(clamp(fres, 0.0, 1.0), 0.60);
    float face_grad = smoothstep(0.02, 0.42, refl.y);
    face_grad = clamp(face_grad * (1.0 - 0.38) + (1.0 - face_fcurve) * 0.38, 0.0, 1.0);
    face_grad = clamp(face_grad + (0.5 - rough_patch) * 0.24, 0.0, 1.0);
    float face_disp = 0.18 * (0.5 + 0.5 * face_patch);
    float3 face_sky = mix(float3(0.54, 0.37, 0.36), float3(0.44, 0.37, 0.355), smoothstep(0.0, 0.45, face_grad));
    face_sky = mix(face_sky, float3(0.335, 0.345, 0.355), smoothstep(0.45, 1.0, face_grad));
    face_sky = face_sky + float3(0.145, 0.0, 0.035) * face_disp;
    float face_lum = dot(face_sky, float3(0.299, 0.587, 0.114));
    face_sky = mix(float3(face_lum), face_sky, 1.10 * (1.0 - 0.52 * sea_near_w));
    float3 face_col = face_sky * (max(refl_lum, 0.285) / max(face_lum, 0.001)) * 1.26;
    face_lift = face_lift * mix(0.78, 1.0, face_fcurve) * (1.0 + (slope_n0 - 0.5) * 0.48);
    face_lift = face_lift * mix(1.0, mix(0.95, 1.02, near_patch), sea_near_w);
    col = mix(deep, sky_refl, clamp(fres * 0.92, 0.0, 1.0));
    col = mix(col, face_col, clamp(face_lift, 0.0, 1.0)) + sss;
    float depth = sw_edge - d;
    float lace = fbm(float3(p.x * 1.7, 5.0, p.z * 1.7), 3, U);
    float3 shallow = float3(0.065, 0.085, 0.068) + SUN_COL * 0.06 * shadow;
    shallow = mix(shallow, float3(0.155, 0.135, 0.105), sea_near_w * 0.85);
    float shallow_mix = pow(smoothstep(-17.0, -1.0, d), 2.0) * (0.18 + 0.22 * lace);
    col = mix(col, shallow, shallow_mix);
    float rough = mix(0.075, 0.30, clamp(t / 900.0, 0.0, 1.0)) * mix(1.0 - 0.55, 1.0 + 0.55, rough_patch) * (1.0 + 1.35 * sea_near_w) * (0.75 + 0.50 * gust(U));
    rough = rough * mix(1.0, mix(1.0 - 0.22, 1.0 + 0.55, near_patch), sea_near_w);
    rough = max(rough, 4.27);
    float sea_spec_norm = pow(rough / 0.21, 1.6) * pow(0.21 / max(rough, 0.21), 2.0) * 0.72;
    float sea_spec_wide_norm = pow(0.16 / max(rough, 0.16), 1.0);
    col = col + SUN_COL * 0.000000000000000000000000000000000000000000000000000534552942018439129228116497642751873638359291436921155185004669253205460133226978314269217662513256072998046875 * sea_spec_norm * ggx(n, v, SUN_DIR, rough, U) *
          max(dot(n, SUN_DIR), 0.0) * shadow;
    col = col + SUN_COL * 0.0000000000000000000000000000000000000000000000000000534552942018439129228116497642751873638359291436921155185004669253205460133226978314269217662513256072998046875 * sea_spec_wide_norm * ggx(n, v, SUN_DIR, rough * 4.4, U) *
          max(dot(n, SUN_DIR), 0.0) * shadow;
    float bubble = foam_bubbles(p.xz, 6.0, U);
    float foam_fine = fbm(float3(p.x * 13.0, 7.0, p.z * 13.0), 2, U);
  float foam_chip = fbm(float3(p.x * 24.0, 11.0, p.z * 24.0), 2, U);
    float foam_tex = clamp(lace + bubble * 0.60 + foam_fine * 0.60 + foam_chip * 0.65 - 0.88, 0.0, 1.0);
    float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(float3(p.x * 3.20, 15.0, p.z * 3.20), 2, U);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  float3 foam_col = mix(float3(0.52, 0.40, 0.30), float3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
    float lead = exp(-abs(depth - 0.18) * 1.9) *
                    smoothstep(0.32, 0.90, lace + 0.50 * bubble + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
    float br = fract((-d) / 11.0 - U.time / SWASH_T + 0.15 * sin(p.x * 0.06));
    float breaker = smoothstep(0.0, 0.08, br) * (1.0 - smoothstep(0.08, 0.24, br)) *
                       (1.0 - smoothstep(-9.0, -4.0, d)) *
                       smoothstep(0.42, 0.93, lace + 0.4 * bubble + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
    float streak = backwash_env(phase, U) * (1.0 - smoothstep(0.0, 3.2, depth)) *
                      smoothstep(0.42, 0.82,
                                 fbm(float3(p.x * 2.4, 6.0, p.z * 0.38 + phase * 2.4), 2, U) +
                                 0.35 * bubble);
    float crest_foam = smoothstep(0.72, 0.95, crest) *
                          smoothstep(0.60, 1.10, lace + bubble * 0.35 + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80);
    float rd = rock_xz_dist(p.xz, U);
    float ring = smoothstep(1.5, 0.15, rd) * smoothstep(-0.4, 0.25, rd);
    float pulse = 0.55 + 0.85 * swash_profile(phase, U) * swash_profile(phase, U);
    float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(float3(p.x * 0.62, 9.0, p.z * 0.62), 2, U)));
    float ring_foam = ring * pulse *
                         smoothstep(0.40, 0.93, lace + bubble * 0.45 + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80) * foam_break;
    float foam = clamp(lead * mix(0.45, 1.0, foam_break) + breaker * 0.8 + streak * 0.55 +
                          crest_foam * 0.7 + ring_foam, 0.0, 1.0);
    foam = foam * 0.68;
    foam = foam * mix(0.58, 1.0, foam_thick_gate);
    col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow), foam);
  } else {
    col = sand_shade(p, d, t, v, shadow, U);
    float rd = rock_xz_dist(p.xz, U);
    float ring = smoothstep(1.2, 0.1, rd) * smoothstep(-0.3, 0.2, rd);
    float lace = fbm(float3(p.x * 1.4, 5.0, p.z * 1.4), 3, U);
    float foam_fine = fbm(float3(p.x * 13.0, 7.0, p.z * 13.0), 2, U);
  float foam_chip = fbm(float3(p.x * 24.0, 11.0, p.z * 24.0), 2, U);
    float foam_tex = clamp(lace + foam_fine * 0.60 + foam_chip * 0.65 - 0.58, 0.0, 1.0);
    float foam_shade = 0.55 + 0.45 * foam_tex;
  float foam_thick = fbm(float3(p.x * 3.20, 15.0, p.z * 3.20), 2, U);
  float foam_thick_gate = smoothstep(0.32, 0.72, foam_thick * 0.55 + foam_tex * (1.0 - 0.55));
  float3 foam_col = mix(float3(0.52, 0.40, 0.30), float3(0.93, 0.90, 0.87), mix(0.52, 1.0, foam_thick_gate));
    float foam_break = mix(0.10, 1.0, smoothstep(0.42, 0.78, fbm(float3(p.x * 0.62, 9.0, p.z * 0.62), 2, U)));
    col = mix(col, foam_col * foam_shade * (0.35 + 0.65 * shadow),
              ring * smoothstep(0.62, 1.05, lace + foam_fine * 0.30 + (foam_chip - 0.5) * 0.80) * 0.35 * foam_break * mix(0.58, 1.0, foam_thick_gate) *
              (0.55 + 0.85 * swash_profile(phase, U) * swash_profile(phase, U)));
  }
  float rd2 = rock_xz_dist(p.xz, U);
  float contact_core = mix(0.45, 1.0, smoothstep(-0.25, 0.50, rd2));
  float contact_skirt = mix(0.80, 1.0, smoothstep(0.10, 1.70, rd2));
  float contact_ao = contact_core * contact_skirt;
  col = col * contact_ao;
  float fog = 1.0 - exp(-t * 0.0014);
  float3 fog_col = mix(float3(0.96, 0.52, 0.30), float3(0.42, 0.38, 0.44),
                     clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
  return mix(col, fog_col, clamp(fog, 0.0, 1.0));
}
float3 shade_scene(float3 ro, float3 dir, constant Uniforms &U) {
  float t_ground = -ro.y / dir.y;
  float t = 0.5;
  float t_max = min(t_ground + 0.25, 90.0);
  float hit_t = -1.0;
  for (int k = 0; k < 72; k++) {
    float3 p = ro + dir * t;
    float dist = rock_sdf(p, U);
    if (dist < 0.012 && p.y > -0.55) { hit_t = t; break; }
    t = t + max(dist * 0.42, 0.025);
    if (t > t_max) { break; }
  }
  if (hit_t > 0.0) {
    float3 p = ro + dir * hit_t;
    float3 col = shade_rock(p, dir, hit_t, U);
    float fog = 1.0 - exp(-hit_t * 0.0014);
    float3 fog_col = mix(float3(0.96, 0.52, 0.30), float3(0.42, 0.38, 0.44),
                       clamp(dir.y * 4.0 + 0.5, 0.0, 1.0));
    return mix(col, fog_col, clamp(fog, 0.0, 1.0));
  }
  return shade_ground_v2(ro, dir, U);
}

float3 aces(float3 x, constant Uniforms &U) {
  return clamp((x * (2.51 * x + 0.03)) / (x * (2.58 * x + 0.59) + 0.14),
               float3(0.0), float3(1.0));
}
float3 to_srgb(float3 c, constant Uniforms &U) {
  return mix(c * 12.92, 1.055 * pow(c, float3(1.0 / 2.4)) - 0.055,
             step(float3(0.0031308), c));
}
float3 render_scene(float2 frag, constant Uniforms &U) {
  auto res = float2(U.resX, U.resY);
  auto ndc = (frag / res) * 2.0 - 1.0;
  ndc.y *= FLIP;
  auto w = loop_w(U);
  auto ro = float3(0.45 * sin(w), CAM_H + 0.14 * sin(w * 2.0 + 0.6),
                     0.85 * sin(w + 1.1));
  auto dir = normalize(float3(ndc.x * (res.x / res.y) * 0.466300 +
                                0.010 * sin(w * 2.0),
                                ndc.y * 0.466300 - 0.050000 +
                                0.006 * sin(w * 3.0 + 2.0), -1.0));
  float3 col;
  if (dir.y > 0.0) {
    col = sky_color(dir, U);
    auto jitter = fract(52.9829189 * fract(dot(frag, float2(0.06711056, 0.00583715))));
    auto clouds = march_clouds(ro, dir, jitter, U);
    col = col * (1.0 - clouds.a) + clouds.rgb;
    auto mu = max(dot(dir, SUN_DIR), 0.0);
    auto ang = atan2(dir.y - SUN_DIR.y, dir.x - SUN_DIR.x);
    auto shafts = pow(mu, 6.0) * (0.5 + 0.5 * sin(ang * 7.0 + 1.3)) *
                 (0.5 + 0.5 * sin(ang * 13.0));
    col = col + SUN_COL * shafts * 0.055 * (1.0 - clouds.a * 0.55);
  } else {
    col = shade_scene(ro, dir, U);
  }
  
  {
    float2 sun_ndc = float2(-0.1056, 0.2346);
    float2 fp = ndc - sun_ndc;
    float flare = exp(-dot(fp, fp) * 90.0) * 0.10;
    float2 ghost = ndc + sun_ndc * 0.9;
    flare = flare + exp(-dot(ghost, ghost) * 160.0) * 0.035;
    float2 ghost2 = ndc + sun_ndc * 0.35;
    flare = flare + exp(-dot(ghost2, ghost2) * 260.0) * 0.05;
    col = col + float3(1.0, 0.62, 0.38) * flare;
  }
  col = mix(float3(dot(col, float3(0.2126, 0.7152, 0.0722))), col, 1.08);
  auto exposure = 1.02 * (1.0 + 0.055 * sin(loop_w(U) * 2.0 + 1.7) +
                       0.03 * sin(loop_w(U) * 5.0));
  col = aces(col * exposure, U);
  col = to_srgb(col, U);
  auto grain_seed = fmodp(floor(U.time * 24.0), 384.0, U);
  auto dither = (hashf(int3(int(frag.x), int(frag.y),
                                int(grain_seed) + 13), U) - 0.5) * 0.012;
  return clamp(col + dither, float3(0.0), float3(1.0));
}

struct VertexOut {
    float4 position [[position]];
};

vertex VertexOut beach_vertex(uint vid [[vertex_id]]) {
    float x = float((vid << 1u) & 2u);
    float y = float(vid & 2u);
    VertexOut out;
    out.position = float4(x * 2.0 - 1.0, y * 2.0 - 1.0, 0.0, 1.0);
    return out;
}

fragment float4 beach_fragment(VertexOut in [[stage_in]],
                               constant Uniforms &U [[buffer(0)]]) {
    return float4(render_scene(in.position.xy, U), 1.0);
}
