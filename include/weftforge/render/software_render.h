#pragma once

// Shuttleforge CPU software-render reference frame
// (2026-12-25). Purpose: verify PBR / day-cycle / CSM
// shadow math end to end and produce a viewable frame
// without a GPU. This is a small triangle rasterizer
// with a single-cascade shadow map (fit + texel
// snapping from csm_drs.h), GGX direct sun, hemisphere
// ambient, distance fog, ACES-approx tonemap and sRGB
// output.
//
// Scope honesty: the salt-flat scene below is simplified
// box geometry built in code -- NOT formal art assets,
// NOT the M11 formal scene, and this CPU frame is NOT
// the engine GPU image. Real GPU NOT_VERIFIED; carrier
// 0/4, template 0/7, READY NONE unchanged. Environment
// keyframes mirror tools/m8_day_cycle.py (M8 software
// path); vending/glass PBR parameters are produced by
// evaluating a MaterialGraph (material_graph.h).
//
// Diamond Beach addition (2026-12-25): black-sand / ice /
// ocean-foam procedural materials and a simplified
// polyhedron ice scene at scene_prep positions, plus
// optional 2x2 SSAA. Ice translucency is an explicit
// approximation (transmission tint + Fresnel rim + bubble
// noise), NOT true subsurface scattering or refraction.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/render/csm_drs.h"
#include "weftforge/render/material_graph.h"

namespace wf::render {

// ---- environment (mirror of tools/m8_day_cycle.py) -------------------
struct SoftEnvironment {
  float hour = 18.7f;
  float sun_elevation_deg = 4.5f;
  Vec3 sun_direction{0.0f, 1.0f, 0.0f};  // toward the sun
  float exposure_ev = 0.4f;
  float fog_start_m = 180.0f;
  float fog_end_m = 520.0f;
  Vec3 sky_color{0.34f, 0.20f, 0.26f};    // linear
  Vec3 ocean_color{0.04f, 0.06f, 0.09f};  // linear
  Vec3 fog_color{0.42f, 0.24f, 0.26f};    // linear
  // Procedural distant-ridge silhouette in sky_radiance;
  // region-scale terrain renders disable it (the real
  // heightfield is the horizon there).
  bool distant_ridge = true;
};

inline SoftEnvironment soft_environment_at(float hour) {
  // hour, elev, ev, fog0, fog1, sky, ocean, fog (linear)
  struct Key {
    float h, elev, ev, f0, f1;
    Vec3 sky, ocean, fog;
  };
  static const Key kKeys[] = {
      {0.0f, -18.0f, -2.0f, 60.0f, 300.0f, {0.004f, 0.006f, 0.014f},
       {0.002f, 0.004f, 0.008f}, {0.006f, 0.008f, 0.016f}},
      {5.0f, -6.0f, -1.0f, 80.0f, 380.0f, {0.020f, 0.028f, 0.055f},
       {0.006f, 0.012f, 0.025f}, {0.030f, 0.035f, 0.060f}},
      {6.5f, 2.0f, 0.2f, 120.0f, 460.0f, {0.180f, 0.140f, 0.160f},
       {0.030f, 0.050f, 0.080f}, {0.240f, 0.160f, 0.150f}},
      {8.0f, 18.0f, 1.0f, 220.0f, 700.0f, {0.300f, 0.450f, 0.700f},
       {0.020f, 0.080f, 0.130f}, {0.380f, 0.460f, 0.580f}},
      {12.0f, 55.0f, 1.3f, 300.0f, 900.0f, {0.320f, 0.520f, 0.850f},
       {0.015f, 0.090f, 0.150f}, {0.420f, 0.520f, 0.650f}},
      {17.0f, 16.0f, 1.0f, 220.0f, 700.0f, {0.310f, 0.440f, 0.680f},
       {0.022f, 0.080f, 0.125f}, {0.400f, 0.450f, 0.560f}},
      {18.7f, 4.5f, 0.4f, 180.0f, 520.0f, {0.340f, 0.200f, 0.260f},
       {0.040f, 0.060f, 0.090f}, {0.420f, 0.240f, 0.260f}},
      {19.6f, -1.0f, -0.2f, 120.0f, 440.0f, {0.150f, 0.090f, 0.170f},
       {0.020f, 0.035f, 0.065f}, {0.200f, 0.120f, 0.200f}},
      {21.0f, -10.0f, -1.4f, 80.0f, 340.0f, {0.012f, 0.018f, 0.040f},
       {0.004f, 0.008f, 0.018f}, {0.020f, 0.025f, 0.045f}},
      {24.0f, -18.0f, -2.0f, 60.0f, 300.0f, {0.004f, 0.006f, 0.014f},
       {0.002f, 0.004f, 0.008f}, {0.006f, 0.008f, 0.016f}},
  };
  float h = std::fmod(hour, 24.0f);
  if (h < 0.0f) h += 24.0f;
  const Key* a = &kKeys[0];
  const Key* b = &kKeys[1];
  for (std::size_t i = 0; i + 1 < sizeof(kKeys) / sizeof(kKeys[0]); ++i) {
    if (h >= kKeys[i].h && h <= kKeys[i + 1].h) {
      a = &kKeys[i];
      b = &kKeys[i + 1];
      break;
    }
  }
  float u = (b->h > a->h) ? (h - a->h) / (b->h - a->h) : 0.0f;
  u = u * u * (3.0f - 2.0f * u);  // smoothstep, as M8
  auto lp = [u](float x, float y) { return x + (y - x) * u; };
  auto lp3 = [u](const Vec3& x, const Vec3& y) {
    return Vec3{x.x + (y.x - x.x) * u, x.y + (y.y - x.y) * u,
                x.z + (y.z - x.z) * u};
  };
  SoftEnvironment e;
  e.hour = h;
  e.sun_elevation_deg = lp(a->elev, b->elev);
  const float az = (h - 6.0f) * 15.0f * 3.14159265f / 180.0f;
  const float el = e.sun_elevation_deg * 3.14159265f / 180.0f;
  e.sun_direction = Vec3{std::cos(el) * std::cos(az), std::sin(el),
                         std::cos(el) * std::sin(az)}
                        .normalized();
  e.exposure_ev = lp(a->ev, b->ev);
  e.fog_start_m = lp(a->f0, b->f0);
  e.fog_end_m = lp(a->f1, b->f1);
  e.sky_color = lp3(a->sky, b->sky);
  e.ocean_color = lp3(a->ocean, b->ocean);
  e.fog_color = lp3(a->fog, b->fog);
  return e;
}

inline float soft_fog_factor(float distance_m, const SoftEnvironment& e) {
  if (!(distance_m > e.fog_start_m)) return 0.0f;
  if (distance_m >= e.fog_end_m) return 1.0f;
  return (distance_m - e.fog_start_m) / (e.fog_end_m - e.fog_start_m);
}

// ---- shading primitives (unit-tested) --------------------------------
inline float ggx_distribution(float ndoth, float roughness) {
  const float a = std::max(roughness * roughness, 1e-4f);
  const float a2 = a * a;
  const float d = ndoth * ndoth * (a2 - 1.0f) + 1.0f;
  return a2 / (3.14159265f * d * d);
}
inline float smith_g1(float ndotx, float roughness) {
  const float a = roughness * roughness;
  const float k = a * 0.5f;
  return ndotx / (ndotx * (1.0f - k) + k + 1e-6f);
}
// ACES filmic approximation (Narkowicz fit), monotonic.
inline float aces_approx(float x) {
  x = std::max(x, 0.0f);
  return std::clamp((x * (2.51f * x + 0.03f)) /
                        (x * (2.43f * x + 0.59f) + 0.14f),
                    0.0f, 1.0f);
}
inline float linear_to_srgb(float x) {
  x = std::clamp(x, 0.0f, 1.0f);
  return x <= 0.0031308f ? x * 12.92f
                         : 1.055f * std::pow(x, 1.0f / 2.4f) - 0.055f;
}
// Schlick Fresnel (scalar): f0 at normal incidence,
// approaching 1 at grazing angles. cos_theta clamped.
inline float schlick_fresnel(float cos_theta, float f0) {
  const float c = std::clamp(cos_theta, 0.0f, 1.0f);
  const float m = 1.0f - c;
  const float m2 = m * m;
  return f0 + (1.0f - f0) * m2 * m2 * m;
}
// Ice transmission approximation factor in [0,1]: peaks
// when looking toward the sun through the ice
// (view_dir = camera->fragment), zero when the sun is
// behind the camera. thickness01 is a 0..1 proxy
// (thicker ice transmits less). This is a tint term,
// NOT subsurface scattering / refraction simulation.
inline float ice_transmission_factor(const Vec3& view_dir,
                                     const Vec3& sun_direction,
                                     float thickness01) {
  const float align = std::max(view_dir.normalized().dot(
                                   sun_direction.normalized()),
                               0.0f);
  const float t = std::clamp(thickness01, 0.0f, 1.0f);
  return std::pow(align, 4.0f) * (1.0f - 0.65f * t);
}
// Surf foam band envelope by signed distance to the
// waterline (scene_prep: waterline z=0, foam_band 6m,
// ocean z>0). Zero inland and far offshore, peak in the
// swash zone. Coverage folds in a 0..1 noise value so
// foam breaks into patches instead of a solid stripe.
inline float foam_band_envelope(float z_m) {
  auto ss = [](float e0, float e1, float x) {
    const float u = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
  };
  return ss(-2.5f, 0.5f, z_m) * (1.0f - ss(6.0f, 11.0f, z_m));
}
inline float foam_coverage(float z_m, float noise01) {
  const float env = foam_band_envelope(z_m);
  if (env <= 0.0f) return 0.0f;
  const float n = std::clamp(noise01, 0.0f, 1.0f);
  const float patch = std::clamp((n + 0.50f * env - 0.52f) / 0.30f,
                                 0.0f, 1.0f);
  return env * patch;
}

namespace soft_detail {
inline Vec3 mul(const Vec3& a, const Vec3& b) {
  return {a.x * b.x, a.y * b.y, a.z * b.z};
}
inline Vec3 lerp3(const Vec3& a, const Vec3& b, float u) {
  return a + (b - a) * u;
}
inline float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }
inline float smoothstep(float e0, float e1, float x) {
  const float u = clamp01((x - e0) / (e1 - e0));
  return u * u * (3.0f - 2.0f * u);
}
inline std::uint32_t hash2(int x, int y) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 0x9E3779B1u ^
                    static_cast<std::uint32_t>(y) * 0x85EBCA77u;
  h ^= h >> 13;
  h *= 0xC2B2AE3Du;
  h ^= h >> 16;
  return h;
}
inline float hashf(int x, int y) {
  return static_cast<float>(hash2(x, y) & 0xFFFFFFu) /
         static_cast<float>(0x1000000u);
}
inline float value_noise(float x, float y) {
  const int ix = static_cast<int>(std::floor(x));
  const int iy = static_cast<int>(std::floor(y));
  const float fx = x - static_cast<float>(ix);
  const float fy = y - static_cast<float>(iy);
  const float ux = fx * fx * (3.0f - 2.0f * fx);
  const float uy = fy * fy * (3.0f - 2.0f * fy);
  const float a = hashf(ix, iy), b = hashf(ix + 1, iy);
  const float c = hashf(ix, iy + 1), d = hashf(ix + 1, iy + 1);
  return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}
// Voronoi F2-F1 edge distance in cell units (salt crust).
inline float voronoi_edge(float x, float y) {
  const int ix = static_cast<int>(std::floor(x));
  const int iy = static_cast<int>(std::floor(y));
  float f1 = 1e9f, f2 = 1e9f;
  for (int j = -1; j <= 1; ++j)
    for (int i = -1; i <= 1; ++i) {
      const int cx = ix + i, cy = iy + j;
      const float px = static_cast<float>(cx) + hashf(cx, cy);
      const float py = static_cast<float>(cy) + hashf(cx + 7919, cy - 104729);
      const float dx = px - x, dy = py - y;
      const float d = dx * dx + dy * dy;
      if (d < f1) {
        f2 = f1;
        f1 = d;
      } else if (d < f2) {
        f2 = d;
      }
    }
  return std::sqrt(f2) - std::sqrt(f1);
}
}  // namespace soft_detail

// ---- scene types ------------------------------------------------------
enum class SoftProcedural {
  None,
  Ground,
  VendingFront,
  BlackSand,
  Ice,
  Ocean
};

struct SoftMaterial {
  PbrParams pbr;
  SoftProcedural procedural = SoftProcedural::None;
};
struct SoftTriangle {
  Vec3 v[3];
  Vec3 n[3];
  Vec2 uv[3];
  std::uint32_t material = 0;
  bool cast_shadow = true;
};
struct SoftCamera {
  Vec3 pos{19.0f, 2.3f, 7.5f};
  Vec3 look{4.5f, 1.25f, -5.0f};
  float fov_deg = 52.0f;
};
struct SoftStats {
  std::uint64_t triangles = 0;
  std::uint64_t pixels_shaded = 0;
  std::uint64_t shadow_samples = 0;
  std::uint64_t shadowed_pixels = 0;
  float shadow_texel_world_m = 0.0f;
  Vec3 shadow_snapped_center{};
  bool shadow_valid = false;
};
struct SoftImage {
  int width = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;      // sRGB bytes
  std::vector<float> depth;           // view depth, inf = sky
  std::vector<float> visibility;      // sun visibility 0..1
  SoftStats stats;
  std::uint64_t fnv1a() const {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint8_t b : rgb) {
      h ^= b;
      h *= 1099511628211ull;
    }
    return h;
  }
};

namespace soft_detail {
// Procedural salt-flat / wet-asphalt ground. Road runs
// (-250,-250)->(250,250), width 7m (scene_prep data).
inline PbrParams ground_pbr(const Vec3& w) {
  const float along = (w.x + w.z) * 0.70710678f;
  const float lateral = (w.x - w.z) * 0.70710678f;
  // Salt crust: voronoi plates, dark cracks, wet patches.
  const float edge = voronoi_edge(w.x * 1.55f, w.z * 1.55f);
  const float crack = 1.0f - smoothstep(0.0f, 0.055f, edge);
  const float tone = value_noise(w.x * 0.08f, w.z * 0.08f);
  const float wet = smoothstep(0.55f, 0.75f,
                               value_noise(w.x * 0.05f + 31.0f,
                                           w.z * 0.05f - 17.0f));
  Vec3 salt = lerp3(Vec3{0.50f, 0.46f, 0.42f}, Vec3{0.74f, 0.69f, 0.63f},
                    tone);
  salt = salt * (1.0f - 0.38f * crack);
  salt = salt * (1.0f - 0.35f * wet);
  PbrParams p;
  p.basecolor = salt;
  p.roughness = 0.62f - 0.48f * wet;
  p.metallic = 0.0f;
  // Wet asphalt road with worn dashes / edge lines.
  const float road = 1.0f - smoothstep(3.45f, 3.75f, std::abs(lateral));
  if (road > 0.0f) {
    const float grain = value_noise(w.x * 2.5f, w.z * 2.5f);
    Vec3 asphalt = Vec3{0.055f, 0.06f, 0.075f} * (0.8f + 0.5f * grain);
    const float track =
        std::exp(-std::pow((std::abs(lateral) - 1.55f) / 0.55f, 2.0f));
    asphalt = asphalt * (1.0f - 0.35f * track);
    const float dash = (std::abs(lateral) < 0.09f &&
                        std::fmod(std::abs(along), 7.5f) < 3.0f)
                           ? 1.0f
                           : 0.0f;
    const float edge_line =
        smoothstep(0.14f, 0.05f, std::abs(std::abs(lateral) - 3.15f));
    const float paint = std::max(dash, edge_line) *
                        (0.35f + 0.45f * grain);
    asphalt = lerp3(asphalt, Vec3{0.55f, 0.53f, 0.48f}, paint);
    p.basecolor = lerp3(p.basecolor, asphalt, road);
    p.roughness = p.roughness + (0.38f - p.roughness) * road;
  }
  p.normal = Vec3{(value_noise(w.x * 0.9f, w.z * 0.9f) - 0.5f) * 0.08f,
                  1.0f,
                  (value_noise(w.x * 0.9f + 57.0f, w.z * 0.9f) - 0.5f) *
                      0.08f}
                 .normalized();
  return p;
}
// Vending-machine front: emissive drink rows behind glass,
// uv in [0,1] across the front face.
inline PbrParams vending_front_pbr(const PbrParams& base, const Vec2& uv) {
  PbrParams p = base;
  const float cols = 5.0f, rows = 4.0f;
  const int cx = std::min(static_cast<int>(uv.x * cols), 4);
  const int cy = std::min(static_cast<int>(uv.y * rows), 3);
  const float fx = uv.x * cols - static_cast<float>(cx);
  const float fy = uv.y * rows - static_cast<float>(cy);
  static const Vec3 kCans[5] = {{0.75f, 0.10f, 0.08f}, {0.05f, 0.35f, 0.75f},
                                {0.05f, 0.60f, 0.25f}, {0.90f, 0.55f, 0.05f},
                                {0.55f, 0.15f, 0.65f}};
  const bool can = fx > 0.18f && fx < 0.82f && fy > 0.15f && fy < 0.85f;
  const bool shelf = fy < 0.08f;
  Vec3 glow{0.10f, 0.16f, 0.24f};  // cool interior light
  if (can) glow = kCans[(cx + cy * 2) % 5] * 0.95f + Vec3{0.06f, 0.08f, 0.10f};
  if (shelf) glow = Vec3{0.12f, 0.14f, 0.16f};
  p.basecolor = Vec3{0.03f, 0.04f, 0.05f};
  p.emissive = glow * 0.9f;
  p.roughness = 0.18f;
  return p;
}
// Black sand (Diamond Beach): dry grains inland, wet
// mirror band near the waterline (scene_prep wet_band
// 18m, wet roughness 0.18). Wet reflection is the
// renderer's sky-reflection approximation driven by low
// roughness, not planar reflection.
inline PbrParams black_sand_pbr(const Vec3& w) {
  const float grain = value_noise(w.x * 6.0f, w.z * 6.0f);
  const float sparkle = hashf(static_cast<int>(std::floor(w.x * 14.0f)),
                              static_cast<int>(std::floor(w.z * 14.0f)));
  // Wettest at/above the waterline, drying inland over
  // the 18m wet band; damp patches linger further up.
  const float inland_m = std::max(-w.z, 0.0f);
  const float wet_core = 1.0f - smoothstep(2.0f, 18.0f, inland_m);
  const float damp = smoothstep(0.45f, 0.8f,
                                value_noise(w.x * 0.06f + 9.0f,
                                            w.z * 0.06f)) *
                     0.35f;
  const float w01 = clamp01(wet_core + damp * (1.0f - wet_core));
  PbrParams p;
  // scene_prep albedo_srgb dry 0.045 / wet 0.03 -> linear
  // approx 0.0037 / 0.0023; lifted slightly so the CPU
  // reference frame stays readable at dusk (recorded
  // deviation, not a silent asset change).
  const Vec3 dry{0.030f, 0.029f, 0.034f};
  const Vec3 wet_c{0.014f, 0.015f, 0.019f};
  p.basecolor = lerp3(dry, wet_c, w01) * (0.75f + 0.6f * grain) +
                Vec3{0.05f, 0.05f, 0.055f} *
                    smoothstep(0.985f, 1.0f, sparkle);
  p.roughness = 0.95f + (0.30f - 0.95f) * w01;
  p.metallic = 0.0f;
  const float ripple = (1.0f - w01) * 0.05f + w01 * 0.055f;
  p.normal = Vec3{(value_noise(w.x * 1.7f, w.z * 1.7f) - 0.5f) * ripple,
                  1.0f,
                  (value_noise(w.x * 1.7f + 41.0f, w.z * 1.7f) - 0.5f) *
                      ripple}
                 .normalized();
  return p;
}
// Ocean surface with surf foam: foam coverage from the
// shoreline band + patch noise (foam_band_envelope /
// foam_coverage), wave-normal stripes, low roughness so
// the sky-reflection approximation reads as water sheen.
inline PbrParams ocean_pbr(const Vec3& w, const SoftEnvironment& /*e*/) {
  // Contrast-stretched so foam breaks into patches
  // instead of saturating the whole band.
  const float foam_raw =
      0.55f * value_noise(w.x * 1.4f, w.z * 2.2f) +
      0.45f * value_noise(w.x * 4.5f + 13.0f, w.z * 6.0f);
  const float foam_noise = clamp01((foam_raw - 0.5f) * 1.9f + 0.5f);
  const float foam = foam_coverage(w.z, foam_noise);
  const float lace = foam_coverage(
      w.z, value_noise(w.x * 5.0f + 71.0f, w.z * 6.5f));
  PbrParams p;
  p.basecolor = lerp3(Vec3{0.012f, 0.045f, 0.085f},
                      Vec3{0.75f, 0.79f, 0.81f},
                      clamp01(foam * 0.9f + lace * 0.5f));
  p.roughness = 0.22f + 0.45f * clamp01(foam + lace * 0.6f);
  // Sky-lit foam lift: at 4deg sun the diffuse term is
  // near zero, so foam would read as mud without it.
  p.emissive = Vec3{0.30f, 0.32f, 0.34f} *
               clamp01(foam * 0.85f + lace * 0.45f) * 0.12f;
  p.metallic = 0.0f;
  const float wave = std::sin(w.z * 1.35f +
                              value_noise(w.x * 0.22f, w.z * 0.22f) * 4.0f);
  const float chop = value_noise(w.x * 1.3f, w.z * 1.9f) - 0.5f;
  p.normal = Vec3{chop * 0.022f, 1.0f, wave * 0.010f + chop * 0.012f}
                 .normalized();
  return p;
}
// Ice chunk surface approximation: pale blue body, bubble
// noise + voronoi crack brightening in emissive, alpha
// carries the thickness proxy for the transmission term
// in the render loop. NOT true SSS/refraction.
inline PbrParams ice_pbr(const Vec3& w, const Vec3& face_normal) {
  const float bubbles =
      value_noise(w.x * 7.0f + w.y * 5.0f, w.z * 7.0f - w.y * 3.0f);
  const float crack_edge =
      voronoi_edge(w.x * 2.2f + w.y * 1.4f, w.z * 2.2f);
  const float crack = 1.0f - smoothstep(0.0f, 0.045f, crack_edge);
  const float up = clamp01(face_normal.y * 0.5f + 0.5f);
  PbrParams p;
  p.basecolor = lerp3(Vec3{0.03f, 0.12f, 0.24f},
                      Vec3{0.16f, 0.38f, 0.58f},
                      clamp01(0.35f * bubbles + 0.45f * up));
  p.basecolor = p.basecolor * (1.0f + 0.35f * crack);
  p.roughness = 0.12f + 0.18f * bubbles;
  p.metallic = 0.0f;
  // Bubble/crack glow stands in for internal scattering.
  p.emissive = Vec3{0.025f, 0.065f, 0.11f} *
               (0.25f + 0.75f * bubbles) * (0.4f + 0.6f * crack);
  p.alpha = clamp01(0.85f - 0.5f * bubbles);  // thickness proxy
  return p;
}
inline Vec3 sky_radiance(const Vec3& dir, const SoftEnvironment& e) {
  const float t = clamp01(dir.y * 2.2f + 0.12f);
  Vec3 zenith = mul(e.sky_color, Vec3{0.30f, 0.42f, 1.05f}) * 1.15f;
  Vec3 horizon = e.fog_color * 0.92f;
  // Warm band toward the sun azimuth.
  const Vec3 flat_dir = Vec3{dir.x, 0.0f, dir.z}.normalized();
  const Vec3 flat_sun =
      Vec3{e.sun_direction.x, 0.0f, e.sun_direction.z}.normalized();
  const float az = std::max(flat_dir.dot(flat_sun), 0.0f);
  horizon = horizon + Vec3{0.85f, 0.32f, 0.10f} * (az * az * az * 0.55f);
  Vec3 col = lerp3(horizon, zenith, std::pow(t, 0.65f));
  // Distant mountain silhouette ridge (procedural, far fog).
  const float ang = std::atan2(dir.z, dir.x);
  const float ridge = 0.020f + 0.011f * std::sin(ang * 3.0f + 1.7f) +
                      0.007f * std::sin(ang * 7.0f + 0.5f) +
                      0.004f * std::sin(ang * 13.0f + 2.9f);
  if (e.distant_ridge && dir.y < ridge && dir.y > -0.02f) {
    const float m = smoothstep(ridge, ridge - 0.004f, dir.y);
    const Vec3 rock = lerp3(e.fog_color * 0.55f, Vec3{0.10f, 0.09f, 0.13f},
                            0.55f);
    col = lerp3(col, rock, m * 0.85f);
  }
  // Sun disk + glow (only above horizon).
  const float sd = dir.dot(e.sun_direction);
  if (e.sun_elevation_deg > -0.5f) {
    col = col + Vec3{1.0f, 0.42f, 0.16f} *
                    (std::pow(std::max(sd, 0.0f), 600.0f) * 2.2f +
                     std::pow(std::max(sd, 0.0f), 24.0f) * 0.35f);
    if (sd > 0.9998f) col = col + Vec3{6.0f, 2.6f, 1.1f};
  }
  return col;
}
inline Vec3 shade(const PbrParams& p, const Vec3& pos, const Vec3& normal,
                  const Vec3& cam_pos, const SoftEnvironment& e,
                  float visibility) {
  Vec3 n = normal.normalized();
  const Vec3 v = (cam_pos - pos).normalized();
  if (n.dot(v) < 0.0f) n = -n;  // two-sided reference lighting
  const Vec3 l = e.sun_direction;
  const float ndotl = std::max(n.dot(l), 0.0f);
  const float ndotv = std::max(n.dot(v), 1e-4f);
  const Vec3 h = (l + v).normalized();
  const float ndoth = std::max(n.dot(h), 0.0f);
  const float vdoth = std::max(v.dot(h), 0.0f);
  const float rough = std::clamp(p.roughness, 0.03f, 1.0f);
  const Vec3 f0 = lerp3(Vec3{0.04f, 0.04f, 0.04f}, p.basecolor,
                        std::clamp(p.metallic, 0.0f, 1.0f));
  const float fres = std::pow(1.0f - vdoth, 5.0f);
  const Vec3 f = f0 + (Vec3{1, 1, 1} - f0) * fres;
  const float d = ggx_distribution(ndoth, rough);
  const float g = smith_g1(ndotl, rough) * smith_g1(ndotv, rough);
  Vec3 spec = f * (d * g / std::max(4.0f * ndotl * ndotv, 1e-4f));
  spec = {std::min(spec.x, 1.6f), std::min(spec.y, 1.6f),
          std::min(spec.z, 1.6f)};
  const Vec3 kd = (Vec3{1, 1, 1} - f) * (1.0f - p.metallic);
  // Sun radiance warms and dims near the horizon.
  const float elev = std::clamp(e.sun_elevation_deg / 20.0f, 0.0f, 1.0f);
  const Vec3 sun_col = lerp3(Vec3{1.0f, 0.40f, 0.17f},
                             Vec3{1.0f, 0.92f, 0.82f}, elev);
  const float sun_i = e.sun_elevation_deg > 0.0f
                          ? 3.4f * (0.35f + 0.65f * elev)
                          : 0.0f;
  Vec3 col = mul(kd, p.basecolor) * (1.0f / 3.14159265f) + spec;
  col = mul(col, sun_col) * (sun_i * ndotl * visibility);
  // Hemisphere ambient + sky reflection approximation.
  const float hemi = 0.5f + 0.5f * n.y;
  const Vec3 ambient = lerp3(e.fog_color * 0.35f, e.sky_color * 0.85f, hemi);
  col = col + mul(p.basecolor, ambient) *
              (0.38f + 0.38f * (1.0f - std::abs(n.y)));
  const Vec3 refl = n * (2.0f * ndotv) - v;
  const Vec3 env_spec = sky_radiance(refl, e);
  const float fres_v = std::pow(1.0f - ndotv, 5.0f);
  col = col + mul(env_spec, f0 + (Vec3{1, 1, 1} - f0) * fres_v) *
                  (1.0f - rough) * (1.0f - rough) * 0.45f;
  col = col + p.emissive;
  // Distance fog toward fog color (linear space).
  const float dist = (pos - cam_pos).length();
  const float ff = soft_fog_factor(dist, e);
  col = lerp3(col, e.fog_color * 0.88f, ff);
  return col;
}
}  // namespace soft_detail

// ---- renderer ----------------------------------------------------------
inline SoftImage render_software(const std::vector<SoftTriangle>& tris,
                                 const std::vector<SoftMaterial>& mats,
                                 const SoftCamera& cam,
                                 const SoftEnvironment& env, int width,
                                 int height, int shadow_resolution = 1024,
                                 float shadow_far_m = 110.0f,
                                 float shadow_depth_pad_m = 45.0f) {
  using namespace soft_detail;
  SoftImage img;
  img.width = width;
  img.height = height;
  img.rgb.assign(static_cast<std::size_t>(width * height * 3), 0);
  img.depth.assign(static_cast<std::size_t>(width * height),
                   std::numeric_limits<float>::infinity());
  img.visibility.assign(static_cast<std::size_t>(width * height), 1.0f);
  img.stats.triangles = tris.size();
  if (width <= 0 || height <= 0 || mats.empty()) return img;

  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  const float tan_half = std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  const float aspect = static_cast<float>(width) / static_cast<float>(height);
  const float exposure = std::pow(2.0f, env.exposure_ev);

  auto to_srgb_byte = [](float linear) {
    return static_cast<std::uint8_t>(
        std::clamp(linear_to_srgb(aces_approx(linear)) * 255.0f + 0.5f,
                   0.0f, 255.0f));
  };

  // Sky background pass.
  std::vector<Vec3> hdr(static_cast<std::size_t>(width * height));
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) {
      const float ndc_x = (2.0f * (x + 0.5f) / width - 1.0f) * aspect;
      const float ndc_y = 1.0f - 2.0f * (y + 0.5f) / height;
      const Vec3 dir = (fwd + right * (ndc_x * tan_half) +
                        up * (ndc_y * tan_half))
                           .normalized();
      hdr[static_cast<std::size_t>(y * width + x)] =
          sky_radiance(dir, env) * exposure;
    }

  // Single-cascade shadow map via CSM fit (texel snapped).
  const CascadeFit cascade =
      fit_cascade(cam.pos, fwd, right, up, cam.fov_deg * 3.14159265f / 180.0f,
                  aspect, 0.5f, shadow_far_m, -env.sun_direction,
                  static_cast<std::uint32_t>(std::max(shadow_resolution, 16)),
                  shadow_depth_pad_m);
  const int sres = std::max(shadow_resolution, 16);
  std::vector<float> shadow_map(static_cast<std::size_t>(sres * sres),
                                std::numeric_limits<float>::infinity());
  img.stats.shadow_valid = cascade.valid;
  if (cascade.valid) {
    img.stats.shadow_texel_world_m = cascade.texel_world_size;
    img.stats.shadow_snapped_center = cascade.snapped_center;
    for (const SoftTriangle& t : tris) {
      if (!t.cast_shadow) continue;
      float sx[3], sy[3], sz[3];
      for (int i = 0; i < 3; ++i) {
        const Vec3 ndc = transform_point(cascade.light_view_proj, t.v[i]);
        sx[i] = (ndc.x * 0.5f + 0.5f) * sres;
        sy[i] = (0.5f - ndc.y * 0.5f) * sres;
        sz[i] = ndc.z;
      }
      const float area =
          (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
      if (std::abs(area) < 1e-9f) continue;
      const int x0 = std::max(0, static_cast<int>(std::floor(
                                     std::min({sx[0], sx[1], sx[2]}))));
      const int x1 = std::min(sres - 1, static_cast<int>(std::ceil(
                                            std::max({sx[0], sx[1], sx[2]}))));
      const int y0 = std::max(0, static_cast<int>(std::floor(
                                     std::min({sy[0], sy[1], sy[2]}))));
      const int y1 = std::min(sres - 1, static_cast<int>(std::ceil(
                                            std::max({sy[0], sy[1], sy[2]}))));
      for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
          const float px = x + 0.5f, py = y + 0.5f;
          const float w0 = ((sx[1] - px) * (sy[2] - py) -
                            (sx[2] - px) * (sy[1] - py)) /
                           area;
          const float w1 = ((sx[2] - px) * (sy[0] - py) -
                            (sx[0] - px) * (sy[2] - py)) /
                           area;
          const float w2 = 1.0f - w0 - w1;
          if (w0 < 0 || w1 < 0 || w2 < 0) continue;
          const float z = w0 * sz[0] + w1 * sz[1] + w2 * sz[2];
          float& cell = shadow_map[static_cast<std::size_t>(y * sres + x)];
          if (z < cell) cell = z;
        }
    }
  }
  auto shadow_visibility = [&](const Vec3& world) -> float {
    if (!cascade.valid || env.sun_elevation_deg <= 0.0f) return 1.0f;
    const Vec3 ndc = transform_point(cascade.light_view_proj, world);
    if (ndc.x < -1.0f || ndc.x > 1.0f || ndc.y < -1.0f || ndc.y > 1.0f ||
        ndc.z < 0.0f || ndc.z > 1.0f)
      return 1.0f;
    const float u = (ndc.x * 0.5f + 0.5f) * sres;
    const float v = (0.5f - ndc.y * 0.5f) * sres;
    const float bias = 0.0009f;
    int lit = 0, total = 0;
    for (int dy = -1; dy <= 1; ++dy)
      for (int dx = -1; dx <= 1; ++dx) {
        const int tx = std::clamp(static_cast<int>(u) + dx, 0, sres - 1);
        const int ty = std::clamp(static_cast<int>(v) + dy, 0, sres - 1);
        ++total;
        ++img.stats.shadow_samples;
        if (ndc.z - bias <=
            shadow_map[static_cast<std::size_t>(ty * sres + tx)])
          ++lit;
      }
    return static_cast<float>(lit) / static_cast<float>(total);
  };

  // Triangle rasterization with near-plane clipping.
  struct Vert {
    Vec3 world, normal;
    Vec2 uv;
    float vx, vy, vz;  // view space, vz = forward depth
  };
  const float kNear = 0.12f;
  for (const SoftTriangle& t : tris) {
    std::vector<Vert> poly;
    for (int i = 0; i < 3; ++i) {
      const Vec3 rel = t.v[i] - cam.pos;
      poly.push_back({t.v[i], t.n[i], t.uv[i], rel.dot(right), rel.dot(up),
                      rel.dot(fwd)});
    }
    std::vector<Vert> clipped;
    for (std::size_t i = 0; i < poly.size(); ++i) {
      const Vert& a = poly[i];
      const Vert& b = poly[(i + 1) % poly.size()];
      auto emit = [&](const Vert& vtx) { clipped.push_back(vtx); };
      auto cross_pt = [&](const Vert& p, const Vert& q) {
        const float u = (kNear - p.vz) / (q.vz - p.vz);
        Vert r;
        r.world = lerp3(p.world, q.world, u);
        r.normal = lerp3(p.normal, q.normal, u);
        r.uv = {p.uv.x + (q.uv.x - p.uv.x) * u,
                p.uv.y + (q.uv.y - p.uv.y) * u};
        r.vx = p.vx + (q.vx - p.vx) * u;
        r.vy = p.vy + (q.vy - p.vy) * u;
        r.vz = kNear;
        return r;
      };
      if (a.vz >= kNear) emit(a);
      if ((a.vz >= kNear) != (b.vz >= kNear)) emit(cross_pt(a, b));
    }
    if (clipped.size() < 3) continue;
    const SoftMaterial& mat = mats[std::min<std::size_t>(
        t.material, mats.size() - 1)];
    for (std::size_t f = 1; f + 1 < clipped.size(); ++f) {
      const Vert* tri[3] = {&clipped[0], &clipped[f], &clipped[f + 1]};
      float sx[3], sy[3], invw[3];
      for (int i = 0; i < 3; ++i) {
        invw[i] = 1.0f / tri[i]->vz;
        sx[i] = (0.5f + 0.5f * (tri[i]->vx * invw[i]) /
                             (tan_half * aspect)) *
                width;
        sy[i] = (0.5f - 0.5f * (tri[i]->vy * invw[i]) / tan_half) * height;
      }
      const float area =
          (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
      if (std::abs(area) < 1e-9f) continue;
      const int x0 = std::max(0, static_cast<int>(std::floor(
                                     std::min({sx[0], sx[1], sx[2]}))));
      const int x1 = std::min(width - 1, static_cast<int>(std::ceil(
                                             std::max({sx[0], sx[1], sx[2]}))));
      const int y0 = std::max(0, static_cast<int>(std::floor(
                                     std::min({sy[0], sy[1], sy[2]}))));
      const int y1 = std::min(height - 1, static_cast<int>(std::ceil(
                                              std::max({sy[0], sy[1], sy[2]}))));
      for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
          const float px = x + 0.5f, py = y + 0.5f;
          const float w0 = ((sx[1] - px) * (sy[2] - py) -
                            (sx[2] - px) * (sy[1] - py)) /
                           area;
          const float w1 = ((sx[2] - px) * (sy[0] - py) -
                            (sx[0] - px) * (sy[2] - py)) /
                           area;
          const float w2 = 1.0f - w0 - w1;
          if (w0 < -1e-6f || w1 < -1e-6f || w2 < -1e-6f) continue;
          const float iw = w0 * invw[0] + w1 * invw[1] + w2 * invw[2];
          if (iw <= 0.0f) continue;
          const float depth = 1.0f / iw;
          const std::size_t idx = static_cast<std::size_t>(y * width + x);
          if (depth >= img.depth[idx]) continue;
          auto interp3 = [&](const Vec3& a, const Vec3& b, const Vec3& c) {
            return (a * (w0 * invw[0]) + b * (w1 * invw[1]) +
                    c * (w2 * invw[2])) *
                   depth;
          };
          const Vec3 world =
              interp3(tri[0]->world, tri[1]->world, tri[2]->world);
          Vec3 normal =
              interp3(tri[0]->normal, tri[1]->normal, tri[2]->normal)
                  .normalized();
          const Vec2 uv{
              (tri[0]->uv.x * w0 * invw[0] + tri[1]->uv.x * w1 * invw[1] +
               tri[2]->uv.x * w2 * invw[2]) *
                  depth,
              (tri[0]->uv.y * w0 * invw[0] + tri[1]->uv.y * w1 * invw[1] +
               tri[2]->uv.y * w2 * invw[2]) *
                  depth};
          PbrParams p = mat.pbr;
          if (mat.procedural == SoftProcedural::Ground) {
            p = ground_pbr(world);
            normal = p.normal;
          } else if (mat.procedural == SoftProcedural::VendingFront) {
            p = vending_front_pbr(mat.pbr, uv);
          } else if (mat.procedural == SoftProcedural::BlackSand) {
            p = black_sand_pbr(world);
            normal = p.normal;
          } else if (mat.procedural == SoftProcedural::Ocean) {
            p = ocean_pbr(world, env);
            normal = p.normal;
          } else if (mat.procedural == SoftProcedural::Ice) {
            p = ice_pbr(world, normal);
          }
          const float vis = shadow_visibility(world);
          img.depth[idx] = depth;
          img.visibility[idx] = vis;
          if (vis < 0.99f) ++img.stats.shadowed_pixels;
          ++img.stats.pixels_shaded;
          Vec3 lit = shade(p, world, normal, cam.pos, env, vis);
          if (mat.procedural == SoftProcedural::Ice) {
            // Translucency approximation (not SSS): sun
            // tint through the chunk when backlit + Schlick
            // Fresnel sky rim at grazing angles.
            const Vec3 view_dir = (world - cam.pos).normalized();
            const float trans = ice_transmission_factor(
                view_dir, env.sun_direction, p.alpha);
            lit = lit + Vec3{0.08f, 0.35f, 0.65f} * (trans * 0.50f);
            const float ndotv =
                std::abs(normal.normalized().dot(-view_dir));
            lit = lit + env.sky_color *
                            (schlick_fresnel(ndotv, 0.02f) * 0.35f);
          }
          hdr[idx] = lit * exposure;
        }
    }
  }
  for (std::size_t i = 0; i < hdr.size(); ++i) {
    img.rgb[i * 3 + 0] = to_srgb_byte(hdr[i].x);
    img.rgb[i * 3 + 1] = to_srgb_byte(hdr[i].y);
    img.rgb[i * 3 + 2] = to_srgb_byte(hdr[i].z);
  }
  return img;
}

// ---- 2x2 SSAA + image diff ---------------------------------------------
// Box downsample of a 2x render. Averaging is in sRGB
// byte space (recorded approximation; a linear-space
// resolve would need the HDR buffer retained). Odd
// dimensions crop the last row/column. Depth keeps the
// nearest sample, visibility the mean.
inline SoftImage downsample_ssaa2x2(const SoftImage& hi) {
  SoftImage out;
  out.width = hi.width / 2;
  out.height = hi.height / 2;
  out.stats = hi.stats;
  if (out.width <= 0 || out.height <= 0) return out;
  out.rgb.assign(static_cast<std::size_t>(out.width * out.height * 3), 0);
  out.depth.assign(static_cast<std::size_t>(out.width * out.height),
                   std::numeric_limits<float>::infinity());
  out.visibility.assign(static_cast<std::size_t>(out.width * out.height),
                        1.0f);
  for (int y = 0; y < out.height; ++y)
    for (int x = 0; x < out.width; ++x) {
      const std::size_t o = static_cast<std::size_t>(y * out.width + x);
      float vis_sum = 0.0f;
      float depth_min = std::numeric_limits<float>::infinity();
      for (int c = 0; c < 3; ++c) {
        int sum = 0;
        for (int dy = 0; dy < 2; ++dy)
          for (int dx = 0; dx < 2; ++dx) {
            const std::size_t i = static_cast<std::size_t>(
                (2 * y + dy) * hi.width + (2 * x + dx));
            sum += hi.rgb[i * 3 + static_cast<std::size_t>(c)];
          }
        out.rgb[o * 3 + static_cast<std::size_t>(c)] =
            static_cast<std::uint8_t>((sum + 2) / 4);  // rounded mean
      }
      for (int dy = 0; dy < 2; ++dy)
        for (int dx = 0; dx < 2; ++dx) {
          const std::size_t i = static_cast<std::size_t>(
              (2 * y + dy) * hi.width + (2 * x + dx));
          vis_sum += hi.visibility[i];
          depth_min = std::min(depth_min, hi.depth[i]);
        }
      out.visibility[o] = vis_sum * 0.25f;
      out.depth[o] = depth_min;
    }
  return out;
}
// Render at width x height, optionally with 2x2 SSAA
// (renders 2x in each axis, box-downsamples back).
inline SoftImage render_software_aa(const std::vector<SoftTriangle>& tris,
                                    const std::vector<SoftMaterial>& mats,
                                    const SoftCamera& cam,
                                    const SoftEnvironment& env, int width,
                                    int height, int shadow_resolution = 1024,
                                    bool ssaa2x2 = false,
                                    float shadow_far_m = 110.0f,
                                    float shadow_depth_pad_m = 45.0f) {
  if (!ssaa2x2)
    return render_software(tris, mats, cam, env, width, height,
                           shadow_resolution, shadow_far_m,
                           shadow_depth_pad_m);
  return downsample_ssaa2x2(render_software(
      tris, mats, cam, env, width * 2, height * 2, shadow_resolution,
      shadow_far_m, shadow_depth_pad_m));
}
struct SoftImageDiff {
  std::uint64_t pixels = 0;
  std::uint64_t changed_pixels = 0;  // any channel differs
  double mean_abs_channel = 0.0;     // 0..255 byte units
  int max_abs_channel = 0;
  bool same_size = false;
};
inline SoftImageDiff soft_image_diff(const SoftImage& a,
                                     const SoftImage& b) {
  SoftImageDiff d;
  d.same_size = a.width == b.width && a.height == b.height &&
                a.rgb.size() == b.rgb.size();
  if (!d.same_size) return d;
  d.pixels = static_cast<std::uint64_t>(a.width) *
             static_cast<std::uint64_t>(a.height);
  double sum = 0.0;
  for (std::size_t i = 0; i < d.pixels; ++i) {
    bool changed = false;
    for (int c = 0; c < 3; ++c) {
      const int delta = std::abs(static_cast<int>(a.rgb[i * 3 + c]) -
                                 static_cast<int>(b.rgb[i * 3 + c]));
      sum += delta;
      d.max_abs_channel = std::max(d.max_abs_channel, delta);
      if (delta > 0) changed = true;
    }
    if (changed) ++d.changed_pixels;
  }
  if (d.pixels > 0)
    d.mean_abs_channel = sum / (static_cast<double>(d.pixels) * 3.0);
  return d;
}

// ---- minimal PNG writer (stored deflate, no dependency) ---------------
inline std::vector<std::uint8_t> soft_encode_png(const SoftImage& img) {
  auto crc32 = [](const std::uint8_t* data, std::size_t len) {
    std::uint32_t c = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < len; ++i) {
      c ^= data[i];
      for (int k = 0; k < 8; ++k)
        c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return c ^ 0xFFFFFFFFu;
  };
  std::vector<std::uint8_t> out = {137, 80, 78, 71, 13, 10, 26, 10};
  auto put32 = [&](std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x >> 24));
    v.push_back(static_cast<std::uint8_t>(x >> 16));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x));
  };
  auto chunk = [&](const char* type, const std::vector<std::uint8_t>& body) {
    put32(out, static_cast<std::uint32_t>(body.size()));
    const std::size_t crc_begin = out.size();
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(type[i]));
    out.insert(out.end(), body.begin(), body.end());
    put32(out, crc32(out.data() + crc_begin, out.size() - crc_begin));
  };
  std::vector<std::uint8_t> ihdr;
  put32(ihdr, static_cast<std::uint32_t>(img.width));
  put32(ihdr, static_cast<std::uint32_t>(img.height));
  ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});  // 8-bit RGB
  chunk("IHDR", ihdr);
  // Raw scanlines with filter byte 0, zlib stored blocks.
  std::vector<std::uint8_t> raw;
  raw.reserve(static_cast<std::size_t>(img.height) * (1 + img.width * 3));
  for (int y = 0; y < img.height; ++y) {
    raw.push_back(0);
    const auto* row = &img.rgb[static_cast<std::size_t>(y * img.width * 3)];
    raw.insert(raw.end(), row, row + img.width * 3);
  }
  std::vector<std::uint8_t> z = {0x78, 0x01};
  std::size_t off = 0;
  while (off < raw.size() || off == 0) {
    const std::size_t n = std::min<std::size_t>(raw.size() - off, 65535);
    const bool last = (off + n >= raw.size());
    z.push_back(last ? 1 : 0);
    z.push_back(static_cast<std::uint8_t>(n & 0xFF));
    z.push_back(static_cast<std::uint8_t>((n >> 8) & 0xFF));
    z.push_back(static_cast<std::uint8_t>(~n & 0xFF));
    z.push_back(static_cast<std::uint8_t>((~n >> 8) & 0xFF));
    z.insert(z.end(), raw.begin() + static_cast<long>(off),
             raw.begin() + static_cast<long>(off + n));
    off += n;
    if (last) break;
  }
  std::uint32_t a = 1, b = 0;  // Adler-32
  for (std::uint8_t byte : raw) {
    a = (a + byte) % 65521;
    b = (b + a) % 65521;
  }
  put32(z, (b << 16) | a);
  chunk("IDAT", z);
  chunk("IEND", {});
  return out;
}

// ---- simplified salt-flat reference scene ------------------------------
// Box-geometry stand-ins at scene_prep positions (bus stop
// 4.5,0,-4.5 / vending 6.8,0,-6.8, road diagonal, poles
// along it). Explicitly NOT formal assets or the M11
// formal scene. Returns false if a material graph fails.
inline bool build_saltflat_reference_scene(
    std::vector<SoftTriangle>& tris, std::vector<SoftMaterial>& mats) {
  tris.clear();
  mats.clear();
  auto add_mat = [&](PbrParams p, SoftProcedural proc = SoftProcedural::None) {
    SoftMaterial m;
    m.pbr = p;
    m.procedural = proc;
    mats.push_back(m);
    return static_cast<std::uint32_t>(mats.size() - 1);
  };
  auto plain = [](Vec3 c, float rough, float metal = 0.0f,
                  Vec3 emissive = {0, 0, 0}) {
    PbrParams p;
    p.basecolor = c;
    p.roughness = rough;
    p.metallic = metal;
    p.emissive = emissive;
    return p;
  };
  // Material-graph evaluation for vending glass + bus glass:
  // basecolor = mix(dark, teal, 0.35), roughness clamped,
  // emissive constant. Proves the graph evaluator feeds
  // the renderer; per-pixel procedural detail layers on top.
  auto graph_material = [&](Vec3 dark, Vec3 tint, float rough,
                            Vec3 emissive) -> PbrParams {
    MaterialGraph g;
    auto node = [](std::uint32_t id, MatNodeKind kind) {
      MatNode n;
      n.id = id;
      n.kind = kind;
      return n;
    };
    auto constant = [&](std::uint32_t id, MatType type,
                        std::array<float, 4> v) {
      MatNode n = node(id, MatNodeKind::Constant);
      n.params.const_type = type;
      n.params.const_value = v;
      return n;
    };
    bool ok = true;
    ok &= g.add_node(constant(1, MatType::Vec3, {dark.x, dark.y, dark.z, 0})) ==
          MatError::Ok;
    ok &= g.add_node(constant(2, MatType::Vec3, {tint.x, tint.y, tint.z, 0})) ==
          MatError::Ok;
    ok &= g.add_node(constant(3, MatType::Scalar, {0.35f, 0, 0, 0})) ==
          MatError::Ok;
    ok &= g.add_node(node(4, MatNodeKind::Mix)) == MatError::Ok;
    ok &= g.add_node(constant(5, MatType::Scalar, {rough, 0, 0, 0})) ==
          MatError::Ok;
    ok &= g.add_node(constant(6, MatType::Vec3,
                              {emissive.x, emissive.y, emissive.z, 0})) ==
          MatError::Ok;
    ok &= g.add_node(node(7, MatNodeKind::PbrOutput)) == MatError::Ok;
    ok &= g.connect(1, 4, 0) == MatError::Ok;
    ok &= g.connect(2, 4, 1) == MatError::Ok;
    ok &= g.connect(3, 4, 2) == MatError::Ok;
    ok &= g.connect(4, 7, 0) == MatError::Ok;
    ok &= g.connect(5, 7, 1) == MatError::Ok;
    ok &= g.connect(6, 7, 4) == MatError::Ok;
    if (!ok || g.validate() != MatError::Ok) return plain(dark, rough);
    MatEvalContext ctx;
    const auto r = g.evaluate(ctx);
    if (r.error != MatError::Ok) return plain(dark, rough);
    return r.pbr;
  };

  const std::uint32_t m_ground =
      add_mat(plain({0.6f, 0.52f, 0.47f}, 0.6f), SoftProcedural::Ground);
  const std::uint32_t m_metal =
      add_mat(plain({0.16f, 0.18f, 0.20f}, 0.42f, 0.85f));
  const std::uint32_t m_pole =
      add_mat(plain({0.10f, 0.085f, 0.07f}, 0.8f));
  const std::uint32_t m_glass = add_mat(graph_material(
      {0.05f, 0.10f, 0.14f}, {0.28f, 0.48f, 0.58f}, 0.08f, {0, 0, 0}));
  const std::uint32_t m_bench =
      add_mat(plain({0.28f, 0.17f, 0.10f}, 0.75f));
  const std::uint32_t m_vend_body =
      add_mat(plain({0.45f, 0.06f, 0.05f}, 0.38f, 0.2f));
  const std::uint32_t m_vend_front =
      add_mat(graph_material({0.02f, 0.03f, 0.04f}, {0.10f, 0.25f, 0.35f},
                             0.18f, {0.4f, 0.55f, 0.7f}),
              SoftProcedural::VendingFront);
  const std::uint32_t m_sign = add_mat(
      plain({0.05f, 0.08f, 0.10f}, 0.4f, 0.0f, {0.22f, 0.34f, 0.48f}));
  const std::uint32_t m_grass =
      add_mat(plain({0.32f, 0.27f, 0.12f}, 0.95f));
  const std::uint32_t m_rock =
      add_mat(plain({0.30f, 0.26f, 0.23f}, 0.9f));
  const std::uint32_t m_wire = add_mat(plain({0.02f, 0.02f, 0.02f}, 0.6f));

  auto rot_y = [](const Vec3& p, float yaw) {
    const float c = std::cos(yaw), s = std::sin(yaw);
    return Vec3{p.x * c + p.z * s, p.y, -p.x * s + p.z * c};
  };
  auto push_tri = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 n, std::uint32_t mat,
                      bool cast = true) {
    SoftTriangle t;
    t.v[0] = a; t.v[1] = b; t.v[2] = c;
    t.n[0] = t.n[1] = t.n[2] = n;
    t.uv[0] = {0, 0}; t.uv[1] = {1, 0}; t.uv[2] = {1, 1};
    t.material = mat;
    t.cast_shadow = cast;
    tris.push_back(t);
  };
  // Axis box rotated by yaw; face_mats order +x,-x,+y,-y,+z,-z.
  auto add_box = [&](Vec3 center, Vec3 half, float yaw,
                     const std::array<std::uint32_t, 6>& face_mats) {
    const Vec3 corner[8] = {
        {-half.x, -half.y, -half.z}, {half.x, -half.y, -half.z},
        {half.x, half.y, -half.z},   {-half.x, half.y, -half.z},
        {-half.x, -half.y, half.z},  {half.x, -half.y, half.z},
        {half.x, half.y, half.z},    {-half.x, half.y, half.z}};
    Vec3 w[8];
    for (int i = 0; i < 8; ++i) w[i] = center + rot_y(corner[i], yaw);
    struct Face { int a, b, c, d; Vec3 n; };
    const Face faces[6] = {
        {1, 2, 6, 5, {1, 0, 0}},  {4, 7, 3, 0, {-1, 0, 0}},
        {3, 7, 6, 2, {0, 1, 0}},  {0, 1, 5, 4, {0, -1, 0}},
        {5, 6, 7, 4, {0, 0, 1}},  {0, 3, 2, 1, {0, 0, -1}}};
    for (int fi = 0; fi < 6; ++fi) {
      const Face& f = faces[fi];
      const Vec3 n = rot_y(f.n, yaw);
      auto quad_tri = [&](int a, int b, int c, Vec2 ua, Vec2 ub, Vec2 uc) {
        SoftTriangle t;
        t.v[0] = w[a]; t.v[1] = w[b]; t.v[2] = w[c];
        t.n[0] = t.n[1] = t.n[2] = n;
        t.uv[0] = ua; t.uv[1] = ub; t.uv[2] = uc;
        t.material = face_mats[static_cast<std::size_t>(fi)];
        tris.push_back(t);
      };
      quad_tri(f.a, f.b, f.c, {0, 0}, {0, 1}, {1, 1});
      quad_tri(f.a, f.c, f.d, {0, 0}, {1, 1}, {1, 0});
    }
  };
  auto box1 = [&](Vec3 c, Vec3 half, float yaw, std::uint32_t m) {
    add_box(c, half, yaw, {m, m, m, m, m, m});
  };
  // Beam between two points (wires).
  auto add_beam = [&](Vec3 a, Vec3 b, float thick, std::uint32_t mat) {
    const Vec3 axis = (b - a).normalized();
    Vec3 side = axis.cross(Vec3{0, 1, 0});
    if (side.length() < 0.1f) side = Vec3{1, 0, 0};
    side = side.normalized() * thick;
    const Vec3 upv = axis.cross(side).normalized() * thick;
    const Vec3 p[4] = {a + side + upv, a - side + upv, a - side - upv,
                       a + side - upv};
    const Vec3 q[4] = {b + side + upv, b - side + upv, b - side - upv,
                       b + side - upv};
    for (int i = 0; i < 4; ++i) {
      const int j = (i + 1) % 4;
      const Vec3 n = (p[j] - p[i]).cross(b - a).normalized();
      push_tri(p[i], p[j], q[j], n, mat);
      push_tri(p[i], q[j], q[i], n, mat);
    }
  };

  // Ground 500x500 (scene extent), procedural salt/road.
  {
    SoftTriangle t;
    t.material = m_ground;
    t.cast_shadow = false;
    t.n[0] = t.n[1] = t.n[2] = {0, 1, 0};
    t.v[0] = {-250, 0, -250}; t.v[1] = {250, 0, -250}; t.v[2] = {250, 0, 250};
    tris.push_back(t);
    t.v[0] = {-250, 0, -250}; t.v[1] = {250, 0, 250}; t.v[2] = {-250, 0, 250};
    tris.push_back(t);
  }
  const float kYaw = 0.78539816f;  // fronts face SE toward road/camera
  // Bus stop (4.5,0,-4.5) 4.2 x 2.6 x 1.6: roof, posts,
  // back glass, bench, side glass.
  {
    const Vec3 base{4.5f, 0.0f, -4.5f};
    auto local = [&](Vec3 off) { return base + rot_y(off, kYaw); };
    box1(local({0, 2.62f, 0}), {2.25f, 0.07f, 0.95f}, kYaw, m_metal);
    for (float sx : {-2.0f, 2.0f})
      for (float sz : {-0.7f, 0.7f})
        box1(local({sx, 1.3f, sz}), {0.045f, 1.3f, 0.045f}, kYaw, m_metal);
    box1(local({0, 1.35f, -0.72f}), {2.0f, 1.15f, 0.03f}, kYaw, m_glass);
    box1(local({-2.02f, 1.35f, 0}), {0.03f, 1.15f, 0.7f}, kYaw, m_glass);
    box1(local({0, 0.48f, -0.35f}), {1.8f, 0.05f, 0.28f}, kYaw, m_bench);
    box1(local({0, 2.28f, 0.78f}), {2.1f, 0.16f, 0.03f}, kYaw, m_sign);
    // Sign pole beside the stop.
    const Vec3 sp = local({2.9f, 0, 0.9f});
    box1(sp + Vec3{0, 1.6f, 0}, {0.04f, 1.6f, 0.04f}, 0, m_metal);
    box1(sp + Vec3{0, 3.05f, 0}, {0.42f, 0.30f, 0.03f}, kYaw, m_sign);
  }
  // Vending machine (6.8,0,-6.8) 1.1 x 1.9 x 0.7, emissive.
  {
    const Vec3 c{6.8f, 0.95f, -6.8f};
    add_box(c, {0.55f, 0.95f, 0.35f}, kYaw,
            {m_vend_body, m_vend_body, m_vend_body, m_vend_body,
             m_vend_front, m_vend_body});
    const Vec3 top = c + rot_y(Vec3{0, 0.78f, 0.36f}, kYaw);
    box1(top, {0.5f, 0.13f, 0.02f}, kYaw, m_sign);
  }
  // Utility poles along the road (NW side) + sagging wires.
  {
    const Vec3 road_dir{0.70710678f, 0, 0.70710678f};
    const Vec3 perp{-0.70710678f, 0, 0.70710678f};  // toward camera side
    std::vector<std::array<Vec3, 3>> wire_pts;
    for (int i = -4; i <= 4; ++i) {
      const Vec3 base = road_dir * (static_cast<float>(i) * 26.0f) +
                        perp * 9.5f;
      box1(base + Vec3{0, 4.5f, 0}, {0.11f, 4.5f, 0.11f}, 0, m_pole);
      const Vec3 arm_c = base + Vec3{0, 8.2f, 0};
      // Crossarm perpendicular to road.
      const Vec3 a0 = arm_c - perp * 1.3f, a1 = arm_c + perp * 1.3f;
      add_beam(a0, a1, 0.06f, m_pole);
      wire_pts.push_back({arm_c - perp * 1.1f, arm_c, arm_c + perp * 1.1f});
    }
    for (std::size_t i = 0; i + 1 < wire_pts.size(); ++i)
      for (int w = 0; w < 3; ++w) {
        Vec3 prev = wire_pts[i][static_cast<std::size_t>(w)];
        for (int s = 1; s <= 8; ++s) {
          const float u = static_cast<float>(s) / 8.0f;
          Vec3 p = soft_detail::lerp3(
              wire_pts[i][static_cast<std::size_t>(w)],
              wire_pts[i + 1][static_cast<std::size_t>(w)], u);
          p.y -= 0.9f * 4.0f * u * (1.0f - u);  // catenary approx
          add_beam(prev, p, 0.018f, m_wire);
          prev = p;
        }
      }
  }
  // Dry grass tufts (deterministic scatter off the road).
  {
    std::uint32_t seed = 20261225u;
    auto rnd = [&]() {
      seed = seed * 1664525u + 1013904223u;
      return static_cast<float>((seed >> 8) & 0xFFFFFFu) /
             static_cast<float>(0x1000000u);
    };
    for (int i = 0; i < 420; ++i) {
      const float along = (rnd() - 0.35f) * 130.0f;
      float lateral = 4.2f + rnd() * 26.0f;
      if (rnd() < 0.5f) lateral = -lateral;
      const Vec3 base{(along + lateral) * 0.70710678f, 0,
                      (along - lateral) * 0.70710678f};
      const float h = 0.20f + rnd() * 0.24f;
      const float lean = (rnd() - 0.5f) * 0.18f;
      for (int blade = 0; blade < 3; ++blade) {
        const float ang = rnd() * 6.2831853f;
        const Vec3 dir{std::cos(ang), 0, std::sin(ang)};
        const Vec3 tip = base + dir * lean + Vec3{0, h, 0};
        push_tri(base - dir * 0.02f, base + dir * 0.02f, tip, {0, 1, 0},
                 m_grass, false);
      }
    }
    // A few salt rocks.
    for (int i = 0; i < 14; ++i) {
      const float along = (rnd() - 0.4f) * 90.0f;
      float lateral = 5.0f + rnd() * 20.0f;
      if (rnd() < 0.5f) lateral = -lateral;
      const Vec3 c{(along + lateral) * 0.70710678f, 0.05f,
                   (along - lateral) * 0.70710678f};
      const float r = 0.12f + rnd() * 0.30f;
      box1(c, {r, r * 0.55f, r * 0.8f}, rnd() * 3.14f, m_rock);
    }
  }
  return true;
}

// ---- simplified Diamond Beach reference scene --------------------------
// Ice chunk positions/scales/seeds transcribed from
// assets/scene_prep/diamond_beach.json (140 chunks,
// waterline z=0, ocean z>0); geometry is a jittered
// icosahedron stand-in per chunk -- NOT formal assets,
// NOT the M11 formal scene. Ice shading is the
// transmission/Fresnel/bubble approximation above, NOT
// true SSS or refraction.
inline SoftEnvironment diamond_beach_environment() {
  SoftEnvironment e = soft_environment_at(18.7f);  // dusk base (M8)
  // Scene sun (scene_prep: elevation 4deg, azimuth 248deg)
  // placed over the ocean (+z) and to the left (-x) so
  // ice reads backlit from the beach camera; fog band
  // from scene_prep (150-460m).
  const float el = 4.0f * 3.14159265f / 180.0f;
  e.sun_elevation_deg = 4.0f;
  e.sun_direction = Vec3{-0.60f * std::cos(el), std::sin(el),
                         0.80f * std::cos(el)}
                        .normalized();
  e.fog_start_m = 150.0f;
  e.fog_end_m = 460.0f;
  return e;
}
inline SoftCamera diamond_beach_camera() {
  SoftCamera cam;
  cam.pos = {7.5f, 1.7f, -13.0f};
  cam.look = {-1.5f, 0.35f, 9.0f};
  cam.fov_deg = 50.0f;
  return cam;
}
inline bool build_diamond_beach_reference_scene(
    std::vector<SoftTriangle>& tris, std::vector<SoftMaterial>& mats) {
  tris.clear();
  mats.clear();
  auto add_mat = [&](SoftProcedural proc) {
    SoftMaterial m;
    m.procedural = proc;
    mats.push_back(m);
    return static_cast<std::uint32_t>(mats.size() - 1);
  };
  const std::uint32_t m_sand = add_mat(SoftProcedural::BlackSand);
  const std::uint32_t m_ocean = add_mat(SoftProcedural::Ocean);
  const std::uint32_t m_ice = add_mat(SoftProcedural::Ice);

  auto push_quad = [&](Vec3 a, Vec3 b, Vec3 c, Vec3 d, std::uint32_t mat) {
    // a-b-c-d counter-clockwise seen from above (+y).
    for (int k = 0; k < 2; ++k) {
      SoftTriangle t;
      t.material = mat;
      t.cast_shadow = false;
      t.n[0] = t.n[1] = t.n[2] = {0, 1, 0};
      if (k == 0) {
        t.v[0] = a; t.v[1] = b; t.v[2] = c;
      } else {
        t.v[0] = a; t.v[1] = c; t.v[2] = d;
      }
      tris.push_back(t);
    }
  };
  // Black sand: 400x200 scene extent, gentle 2.5deg slope
  // down toward the waterline (y rises inland).
  {
    const float slope = 0.0437f;  // tan(2.5deg)
    auto sand_y = [&](float z) { return -z * slope; };
    const int kSegX = 16, kSegZ = 10;
    for (int iz = 0; iz < kSegZ; ++iz)
      for (int ix = 0; ix < kSegX; ++ix) {
        const float x0 = -200.0f + 400.0f * ix / kSegX;
        const float x1 = -200.0f + 400.0f * (ix + 1) / kSegX;
        const float z0 = -100.0f + 104.0f * iz / kSegZ;
        const float z1 = -100.0f + 104.0f * (iz + 1) / kSegZ;
        push_quad({x0, sand_y(z0), z0}, {x1, sand_y(z0), z0},
                  {x1, sand_y(z1), z1}, {x0, sand_y(z1), z1}, m_sand);
      }
  }
  // Ocean plane from just inside the waterline to the
  // horizon; foam band procedural in the material.
  push_quad({-220, 0.02f, -1.5f}, {220, 0.02f, -1.5f},
            {220, 0.02f, 260}, {-220, 0.02f, 260}, m_ocean);

  // Ice chunks: jittered icosahedra (20 faces), flat
  // normals, deterministic per-chunk seed. y from scene
  // data already accounts for partial burial; chunks sit
  // on the sloped sand approximately (recorded approx).
  struct Chunk {
    float x, y, z, scale;
    std::uint32_t seed;
  };
  static const Chunk kChunks[] = {
      {-36.706f, 0.082f, 6.452f, 0.289f, 887800085u},
      {84.337f, 0.211f, -8.974f, 0.480f, 448705008u},
      {-115.467f, 0.135f, -26.267f, 0.497f, 807230535u},
      {-141.534f, 0.080f, -18.625f, 0.250f, 602838944u},
      {3.053f, 0.229f, -4.894f, 1.006f, 297224289u},
      {-40.203f, 0.337f, -4.350f, 0.781f, 737388355u},
      {130.670f, 0.203f, -0.725f, 1.257f, 194679513u},
      {-137.204f, 0.148f, -0.737f, 0.507f, 440604829u},
      {136.066f, 0.140f, -8.022f, 0.480f, 650305855u},
      {88.117f, 0.147f, 11.755f, 0.786f, 935415343u},
      {-105.102f, 0.483f, -1.668f, 1.390f, 971103311u},
      {78.832f, 0.322f, 4.358f, 0.751f, 843673087u},
      {71.503f, 0.243f, -7.605f, 0.736f, 603689088u},
      {34.511f, 0.309f, -11.904f, 0.891f, 149719938u},
      {57.179f, 0.150f, 3.706f, 0.339f, 1053174824u},
      {56.690f, 0.336f, -16.814f, 1.345f, 1043630128u},
      {115.195f, 0.194f, 20.689f, 1.226f, 3596100u},
      {25.836f, 0.143f, 3.715f, 0.829f, 356821193u},
      {86.947f, 0.277f, 3.690f, 1.001f, 191977212u},
      {-4.103f, 0.098f, 13.081f, 0.499f, 644644101u},
      {-114.000f, 0.313f, 7.084f, 1.559f, 1025999394u},
      {-51.068f, 0.303f, 18.188f, 0.750f, 350047507u},
      {-21.521f, 0.091f, -1.320f, 0.390f, 294893446u},
      {109.956f, 0.078f, 1.005f, 0.207f, 355709066u},
      {78.954f, 0.218f, -18.734f, 1.090f, 831778787u},
      {-96.362f, 0.070f, -4.302f, 0.299f, 926493972u},
      {24.046f, 0.288f, 26.324f, 0.675f, 938718554u},
      {-44.969f, 0.240f, -1.383f, 1.124f, 572194276u},
      {123.743f, 0.040f, -13.027f, 0.243f, 197569048u},
      {-152.879f, 0.195f, 7.628f, 0.433f, 916129508u},
      {-63.048f, 0.098f, 0.922f, 0.314f, 649196570u},
      {27.130f, 0.151f, 14.577f, 0.785f, 52682741u},
      {6.657f, 0.303f, 13.715f, 1.079f, 163684664u},
      {-6.826f, 0.331f, 21.745f, 1.661f, 103231261u},
      {-65.684f, 0.327f, 0.615f, 0.749f, 467366003u},
      {-150.934f, 0.556f, -0.639f, 2.075f, 8765651u},
      {81.109f, 0.111f, -21.819f, 0.333f, 185984265u},
      {-65.987f, 0.220f, 9.685f, 0.575f, 191886903u},
      {139.616f, 0.551f, 14.224f, 1.354f, 878555350u},
      {149.283f, 0.132f, 1.632f, 0.710f, 718664440u},
      {-109.764f, 0.645f, -8.446f, 1.839f, 666160008u},
      {6.576f, 0.110f, -10.953f, 0.515f, 476884568u},
      {43.694f, 0.057f, -27.697f, 0.248f, 481379818u},
      {-45.212f, 0.050f, -10.992f, 0.111f, 9086990u},
      {12.479f, 0.100f, -5.039f, 0.372f, 345992723u},
      {82.311f, 0.042f, -3.337f, 0.257f, 178816943u},
      {32.828f, 0.176f, 3.414f, 0.595f, 238881400u},
      {126.651f, 0.442f, -4.213f, 1.097f, 595506671u},
      {-52.381f, 0.640f, 6.457f, 2.396f, 692696743u},
      {155.266f, 0.127f, -7.202f, 0.502f, 344323559u},
      {143.404f, 0.206f, -27.011f, 0.496f, 930627025u},
      {87.740f, 0.383f, 3.785f, 1.065f, 204896066u},
      {25.115f, 0.145f, -10.334f, 0.415f, 328184864u},
      {17.419f, 0.272f, -12.140f, 1.075f, 662318614u},
      {-159.286f, 0.053f, -22.276f, 0.272f, 152033684u},
      {-70.020f, 0.255f, -13.902f, 0.912f, 250916793u},
      {45.772f, 0.454f, -12.422f, 1.116f, 468116141u},
      {108.795f, 0.051f, -14.232f, 0.266f, 680786950u},
      {4.009f, 0.153f, 14.731f, 0.492f, 915716954u},
      {-110.946f, 0.291f, 0.002f, 0.800f, 243449598u},
      {83.575f, 0.126f, -12.896f, 0.559f, 211130691u},
      {-59.528f, 0.381f, -8.750f, 1.006f, 943631260u},
      {-126.586f, 0.072f, -5.584f, 0.386f, 255655153u},
      {137.978f, 0.130f, 0.995f, 0.577f, 981471264u},
      {0.660f, 0.105f, 11.055f, 0.326f, 53551260u},
      {141.391f, 0.194f, 8.070f, 0.786f, 606949945u},
      {140.543f, 0.189f, 4.638f, 0.478f, 962156508u},
      {-152.459f, 0.291f, -6.990f, 1.049f, 610601718u},
      {-86.276f, 0.198f, -3.237f, 0.443f, 116699651u},
      {-40.445f, 0.512f, -2.831f, 1.972f, 669944791u},
      {115.685f, 0.182f, 3.507f, 0.684f, 954214292u},
      {133.249f, 1.722f, -17.691f, 4.155f, 720539501u},
      {-157.646f, 0.175f, -9.782f, 0.407f, 610757915u},
      {-32.891f, 0.339f, -10.521f, 0.790f, 705983407u},
      {80.223f, 0.052f, -7.283f, 0.216f, 898692014u},
      {104.770f, 0.612f, 25.098f, 1.475f, 1062434879u},
      {70.649f, 0.450f, 5.716f, 1.233f, 872623224u},
      {75.398f, 0.285f, -19.670f, 0.647f, 738108802u},
      {-29.979f, 0.085f, -20.341f, 0.230f, 325853608u},
      {-147.438f, 0.418f, 6.076f, 1.196f, 993940697u},
      {-158.789f, 0.153f, 10.767f, 0.362f, 160252401u},
      {-93.447f, 0.324f, -13.725f, 0.957f, 691447705u},
      {133.905f, 0.574f, -2.190f, 1.425f, 49059842u},
      {-0.802f, 0.091f, -25.729f, 0.282f, 1001564564u},
      {21.542f, 0.164f, -7.221f, 0.576f, 1057724959u},
      {77.290f, 0.309f, 16.507f, 1.277f, 287381232u},
      {65.829f, 0.214f, -2.859f, 0.684f, 755832136u},
      {93.665f, 0.096f, -17.630f, 0.295f, 684036366u},
      {49.226f, 0.401f, 2.827f, 1.100f, 148974303u},
      {-145.702f, 0.149f, 0.591f, 0.810f, 662266588u},
      {-16.334f, 0.211f, 9.043f, 0.751f, 153863295u},
      {158.391f, 0.300f, 4.334f, 0.873f, 889575062u},
      {-30.278f, 0.157f, 3.217f, 0.641f, 196108934u},
      {26.228f, 0.092f, 5.726f, 0.274f, 684254741u},
      {36.570f, 0.137f, -13.668f, 0.486f, 757795962u},
      {-130.679f, 0.922f, 4.611f, 2.277f, 1007998993u},
      {-61.058f, 0.221f, 2.901f, 0.613f, 584916241u},
      {-145.987f, 0.099f, -8.712f, 0.289f, 379028507u},
      {78.323f, 0.223f, -5.101f, 0.723f, 35709750u},
      {145.436f, 0.162f, -7.613f, 0.384f, 124787380u},
      {-131.762f, 0.582f, -2.999f, 1.428f, 260694004u},
      {-75.798f, 0.124f, 0.439f, 0.498f, 170250343u},
      {-134.080f, 0.562f, 4.356f, 1.822f, 732151097u},
      {-73.679f, 0.312f, 3.017f, 1.473f, 693872466u},
      {63.031f, 0.083f, 15.817f, 0.227f, 714884059u},
      {13.828f, 0.034f, -13.974f, 0.214f, 959017650u},
      {44.584f, 0.206f, 11.798f, 0.696f, 153550754u},
      {-15.933f, 0.121f, -5.228f, 0.289f, 269247758u},
      {143.200f, 0.264f, -2.199f, 1.276f, 631883072u},
      {-62.369f, 0.430f, 13.742f, 1.201f, 396905779u},
      {-49.109f, 0.043f, -3.405f, 0.246f, 365551144u},
      {18.278f, 0.155f, 37.955f, 0.362f, 112284435u},
      {-17.418f, 0.090f, -21.523f, 0.578f, 333030387u},
      {-98.152f, 0.033f, -13.482f, 0.215f, 433791246u},
      {127.553f, 0.275f, 23.276f, 0.770f, 956708395u},
      {123.557f, 0.037f, 5.666f, 0.135f, 108105675u},
      {138.705f, 0.408f, -2.922f, 1.689f, 494672440u},
      {73.581f, 0.098f, 16.166f, 0.520f, 168853009u},
      {16.697f, 0.311f, -0.794f, 0.844f, 611938719u},
      {5.276f, 0.203f, -14.171f, 0.532f, 546246456u},
      {-148.066f, 0.147f, 9.906f, 0.575f, 684597538u},
      {120.425f, 0.072f, -0.849f, 0.414f, 400374939u},
      {-48.468f, 0.162f, 28.042f, 0.413f, 217168609u},
      {-18.201f, 0.266f, 24.346f, 0.724f, 345500016u},
      {-135.156f, 0.675f, -29.180f, 2.710f, 221072073u},
      {-133.710f, 0.232f, 9.410f, 1.192f, 935064526u},
      {84.946f, 0.089f, 9.661f, 0.560f, 1065751155u},
      {5.019f, 0.238f, -7.559f, 0.617f, 913639277u},
      {147.431f, 0.202f, -7.556f, 0.849f, 878977638u},
      {-88.265f, 0.099f, 8.978f, 0.389f, 288774326u},
      {4.471f, 0.072f, -4.899f, 0.295f, 253493593u},
      {19.419f, 0.548f, -0.827f, 1.706f, 719340966u},
      {-49.206f, 0.301f, -17.372f, 1.313f, 123180110u},
      {123.013f, 0.178f, -6.057f, 1.120f, 749413839u},
      {62.069f, 0.114f, 27.352f, 0.423f, 554320041u},
      {-88.178f, 0.114f, -10.832f, 0.302f, 230394413u},
      {0.647f, 0.123f, 18.478f, 0.379f, 461349611u},
      {-157.132f, 0.222f, 5.682f, 0.632f, 151985995u},
      {-108.247f, 0.553f, 1.059f, 1.428f, 490522473u},
      {-153.403f, 0.101f, -8.840f, 0.529f, 46279274u},
  };
  const float t = 1.61803398875f;  // golden ratio
  const Vec3 ico_v[12] = {
      {-1, t, 0}, {1, t, 0}, {-1, -t, 0}, {1, -t, 0},
      {0, -1, t}, {0, 1, t}, {0, -1, -t}, {0, 1, -t},
      {t, 0, -1}, {t, 0, 1}, {-t, 0, -1}, {-t, 0, 1}};
  const int ico_f[20][3] = {
      {0, 11, 5}, {0, 5, 1},  {0, 1, 7},  {0, 7, 10}, {0, 10, 11},
      {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
      {3, 9, 4},  {3, 4, 2},  {3, 2, 6},  {3, 6, 8},  {3, 8, 9},
      {4, 9, 5},  {2, 4, 11}, {6, 2, 10}, {8, 6, 7},  {9, 8, 1}};
  for (const Chunk& c : kChunks) {
    std::uint32_t seed = c.seed ? c.seed : 1u;
    auto rnd = [&]() {
      seed = seed * 1664525u + 1013904223u;
      return static_cast<float>((seed >> 8) & 0xFFFFFFu) /
             static_cast<float>(0x1000000u);
    };
    const float yaw = rnd() * 6.2831853f;
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    Vec3 v[12];
    for (int i = 0; i < 12; ++i) {
      Vec3 p = ico_v[i].normalized();
      const float r = c.scale * 0.62f * (0.72f + 0.55f * rnd());
      p = p * r;
      p.y *= 0.78f;  // settled, slightly flattened
      v[i] = {c.x + p.x * cy + p.z * sy,
              c.y + p.y + c.scale * 0.18f,
              c.z - p.x * sy + p.z * cy};
    }
    for (const auto& f : ico_f) {
      SoftTriangle tri;
      tri.material = m_ice;
      tri.cast_shadow = true;
      tri.v[0] = v[f[0]];
      tri.v[1] = v[f[1]];
      tri.v[2] = v[f[2]];
      const Vec3 n =
          (tri.v[1] - tri.v[0]).cross(tri.v[2] - tri.v[0]).normalized();
      tri.n[0] = tri.n[1] = tri.n[2] = n;
      tris.push_back(tri);
    }
  }
  return true;
}

}  // namespace wf::render
