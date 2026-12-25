#pragma once

// Shuttleforge M8 flagship frame: ocean + volumetric clouds
// at sunset (2026-12-25, owner verdict on the previous frame:
// volumetric clouds / sunlight "一点毛病没有", ocean "很一般"
// -- do the sea and the clouds at top-spec generated quality).
//
// Clouds reuse the owner-accepted volumetric_sunset.h density
// field unchanged (3D fBm shape + erosion, slab profile,
// HG silver lining), with MORE steps than the accepted frame
// (view 64 vs 44, light 8 vs 6) and interleaved-gradient-noise
// jitter instead of white hash jitter for less edge grain.
//
// Foreground (owner 15:39: M11 panoramic Diamond Beach paused,
// a place to view sea + beach + clouds + sun takes priority;
// this frame doubles as the M11 sea-view anchor): diagonal
// shoreline, wet-sand sunset reflection, swash foam lines,
// dry/wet sand boundary, a few basalt rock silhouettes
// (simplified ellipsoid geometry, declared).
//
// Ocean is a true Gerstner surface: 8-wave spectrum from
// m8_m11_advance.h OceanSpectrum (wavelengths 120..1.8 m),
// ray-marched heightfield intersection with bisection refine,
// analytic Gerstner normal + 3-scale procedural detail-normal
// perturbation (distance-faded), GGX sun glitter with
// distance-widened roughness, Schlick Fresnel reflection of
// the same sky gradient (+ cheap cloud-density sampling along
// the reflected ray so clouds darken/warm the reflection),
// turquoise crest back-light (SSS approximation), crest foam
// (height + steepness threshold broken by stretched noise),
// cloud shadow on the sea (cheap density march from the hit
// point through the slab toward the sun), warm distance fog.
//
// Scope honesty: CPU software reference only. Gerstner waves,
// NOT an FFT ocean; single-scattering cloud approximation, no
// multiple scattering / temporal reprojection; SSS is a
// back-light tint approximation, not volumetric transport;
// sun disk angular radius exaggerated. This is NOT the engine
// GPU image. Real GPU NOT_VERIFIED; carrier 0/4, template 0/7,
// READY NONE unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <thread>
#include <vector>

#include "weftforge/render/m8_m11_advance.h"    // OceanSpectrum
#include "weftforge/render/software_render.h"   // SoftImage, ACES, sRGB
#include "weftforge/render/volumetric_sunset.h" // accepted cloud field

namespace wf::render {

struct OceanFlagshipParams {
  int width = 1280;
  int height = 720;
  int march_steps = 64;  // cloud view-ray steps (accepted: 44)
  int light_steps = 8;   // cloud light steps (accepted: 6)
  int threads = 4;
  float coverage = 0.48f;
  float density_scale = 1.0f;
  float sun_elevation_deg = 2.6f;
  float sun_azimuth_deg = -4.0f;
  float exposure = 1.0f;
  float wave_amp_scale = 1.35f;
  float foam_gain = 1.25f;
  float time_s = 13.7f;
  Vec3 field_offset{-760.0f, 0.0f, 380.0f};  // seed shifted for sun gap
  int samples_per_pixel = 1;  // SSAA sub-samples (1/2/4)
  int tile_rows = 128;        // row-tile height (memory bound)
};

struct OceanFlagshipStats {
  std::uint64_t density_samples = 0;
  std::uint64_t light_samples = 0;
  std::uint64_t cloud_pixels = 0;
  std::uint64_t ocean_pixels = 0;
  std::uint64_t foam_pixels = 0;      // foam factor > 0.35
  std::uint64_t sand_pixels = 0;
  std::uint64_t rock_pixels = 0;
  std::uint64_t height_samples = 0;   // ocean march evals
  double glitter_near_sun = 0.0;      // spec energy, sun column
  double glitter_away = 0.0;          // spec energy, opposite side
  float mean_transmittance = 1.0f;
  int samples_per_pixel = 1;
  float ocean_height_min = 0.0f;
  float ocean_height_max = 0.0f;
};

namespace ocean_flagship_detail {

using namespace sunset_detail;  // cloud_density, noise, fbm, hg, ...

inline float ign_jitter(int x, int y) {
  // Interleaved gradient noise (Jimenez): blue-noise-like
  // spatial distribution, deterministic per pixel.
  const float f = 0.06711056f * static_cast<float>(x) +
                  0.00583715f * static_cast<float>(y);
  const float g = 52.9829189f * (f - std::floor(f));
  return g - std::floor(g);
}

inline float fbm2(float x, float y, int octaves) {
  float sum = 0.0f, amp = 0.5f, norm = 0.0f;
  for (int i = 0; i < octaves; ++i) {
    sum += amp * noise2(x, y);
    norm += amp;
    x = x * 2.03f + 11.3f;
    y = y * 2.03f + 5.7f;
    amp *= 0.5f;
  }
  return sum / norm;
}

// 8-wave Gerstner spectrum: long swell to chop. Directions
// spread around onshore propagation (+z toward camera).
inline milestone::OceanSpectrum flagship_spectrum(float amp_scale) {
  milestone::OceanSpectrum s;
  s.waves = {
      {{0.25f, 0, 1.0f}, 120.0f, 0.45f, 0.50f, 1.0f},
      {{-0.35f, 0, 1.0f}, 64.0f, 0.30f, 0.58f, 1.0f},
      {{0.70f, 0, 0.70f}, 37.0f, 0.19f, 0.66f, 1.02f},
      {{-0.80f, 0, 0.60f}, 21.0f, 0.11f, 0.72f, 1.05f},
      {{0.15f, 0, 1.0f}, 12.0f, 0.065f, 0.78f, 1.08f},
      {{1.0f, 0, 0.20f}, 6.5f, 0.035f, 0.82f, 1.12f},
      {{-0.20f, 0, 1.0f}, 3.4f, 0.018f, 0.85f, 1.18f},
      {{0.90f, 0, -0.40f}, 1.8f, 0.009f, 0.85f, 1.25f},
  };
  for (auto& w : s.waves) w.amplitude_m *= amp_scale;
  return s;
}

// Height-only fast path derived from the same wave list
// (final hit shading uses OceanSpectrum::sample for the
// analytic normal). Small waves skipped far away (their
// combined amplitude is < 3 cm, below march precision there).
struct HeightField {
  struct W { float dx, dz, k, omega, amp; };
  std::vector<W> waves;
  float amp_total = 0.0f;
  explicit HeightField(const milestone::OceanSpectrum& s) {
    for (const auto& w : s.waves) {
      Vec3 d{w.direction.x, 0.0f, w.direction.z};
      d = d.normalized();
      const float k = 6.2831853f / w.wavelength_m;
      waves.push_back({d.x, d.z, k,
                       std::sqrt(9.81f * k) * w.speed_scale,
                       w.amplitude_m});
      amp_total += w.amplitude_m;
    }
  }
  float height(float x, float z, float t, float dist) const {
    float h = 0.0f;
    const std::size_t n =
        dist > 350.0f ? std::min<std::size_t>(waves.size(), 6)
                      : waves.size();
    for (std::size_t i = 0; i < n; ++i) {
      const W& w = waves[i];
      h += w.amp * std::sin(w.k * (w.dx * x + w.dz * z) - w.omega * t);
    }
    return h;
  }
};

// Procedural detail-normal slope perturbation, 3 scales,
// each faded when its wavelength approaches the pixel
// footprint so the far field does not sparkle-alias.
inline Vec3 detail_slope(float x, float z, float t, float footprint_m) {
  struct Scale { float wavelength, strength, scroll_x, scroll_z; };
  const Scale scales[] = {{0.9f, 0.30f, 0.11f, 0.23f},
                          {0.28f, 0.22f, -0.31f, 0.42f},
                          {0.09f, 0.12f, 0.55f, -0.68f}};
  float sx = 0.0f, sz = 0.0f;
  for (const Scale& s : scales) {
    const float fade =
        clamp01((s.wavelength / std::max(footprint_m, 1e-4f) - 2.0f) /
                6.0f);
    if (fade <= 0.001f) continue;
    const float f = 1.0f / s.wavelength;
    const float px = x * f + s.scroll_x * t;
    const float pz = z * f + s.scroll_z * t;
    const float e = 0.14f;
    const float gx = fbm2(px + e, pz, 2) - fbm2(px - e, pz, 2);
    const float gz = fbm2(px, pz + e, 2) - fbm2(px, pz - e, 2);
    sx += gx * s.strength * fade;
    sz += gz * s.strength * fade;
  }
  return {sx * 3.0f, 0.0f, sz * 3.0f};
}


// Per-grain microfacet approximation (owner 16:03: sand must
// read as individual grains, not a yellow plane). Hash-grid
// cells: each cell is one grain with a random tilt, a mineral
// type colour (quartz / shell pink / dark mineral / tan) and
// a sparkle gate. NOT per-grain geometry -- microfacet
// shading approximation, declared; visual grain must hold
// in the foreground and fade out with pixel footprint so the
// far field does not turn to noise/moire.
struct GrainSample {
  Vec3 albedo{0.34f, 0.26f, 0.18f};
  Vec3 tilt{0.0f, 0.0f, 0.0f};  // xz normal tilt
  float sparkle = 0.0f;
  float shade = 1.0f;
};
inline GrainSample sand_grain(float x, float z, float cell, int seed) {
  const int ix = static_cast<int>(std::floor(x / cell));
  const int iz = static_cast<int>(std::floor(z / cell));
  const float h_type = hash3i(ix, iz, seed);
  const float h_tilt = hash3i(ix, iz, seed + 101);
  const float h_tilt2 = hash3i(ix, iz, seed + 202);
  const float h_shade = hash3i(ix, iz, seed + 303);
  GrainSample g;
  if (h_type < 0.52f)
    g.albedo = {0.50f, 0.46f, 0.40f};       // quartz white
  else if (h_type < 0.67f)
    g.albedo = {0.47f, 0.33f, 0.29f};       // shell pink
  else if (h_type < 0.79f)
    g.albedo = {0.075f, 0.068f, 0.070f};    // dark mineral
  else
    g.albedo = {0.42f, 0.32f, 0.21f};       // tan
  g.tilt = {(h_tilt - 0.5f) * 1.15f, 0.0f, (h_tilt2 - 0.5f) * 1.15f};
  g.sparkle = h_shade > 0.68f ? 1.0f : 0.0f;
  g.shade = 0.72f + 0.56f * h_shade;
  return g;
}
inline float grain_fade(float cell_m, float footprint_m) {
  // Visible while a grain spans roughly >= half a pixel.
  return sstep(2.4f, 0.65f, footprint_m / std::max(cell_m, 1e-4f));
}


// ---- Cloud v2 (owner 16:05: match real sunset cumulus /
// stratocumulus photo features, not soft pink blobs):
// flat dark base, cauliflower billow tops (Worley cellular),
// silver-lining forward phase + wispy eroded edges, strong
// self-shadowing, colour by sun-path optical depth (thin =
// orange-gold, thick = grey-violet, top cold blue-grey),
// horizontal anisotropy, separate thin cirrus layer above.
// Reference: real sunset cumulus beach / stratocumulus photo
// features as briefed; no photo pixels copied.
inline float worley2(float x, float z, int seed) {
  const int ix = static_cast<int>(std::floor(x));
  const int iz = static_cast<int>(std::floor(z));
  float f1 = 1e9f;
  for (int dz = -1; dz <= 1; ++dz)
    for (int dx = -1; dx <= 1; ++dx) {
      const int cx = ix + dx, cz = iz + dz;
      const float px = cx + hash3i(cx, cz, seed);
      const float pz = cz + hash3i(cx, cz, seed + 57);
      const float ddx = px - x, ddz = pz - z;
      f1 = std::min(f1, ddx * ddx + ddz * ddz);
    }
  return std::sqrt(f1);  // 0 at cell centre
}

inline float cloud_density_v2(const Vec3& p,
                              const SunsetCloudParams& prm, bool cheap) {
  const float base_var =
      (noise2(p.x * 0.0006f + 7.0f, p.z * 0.0006f - 3.0f) - 0.5f) * 36.0f;
  // Billow tops raise the deck locally (cauliflower relief).
  const float top_var =
      (fbm3(Vec3{p.x * 0.0011f, 2.0f, p.z * 0.0011f}, 2) - 0.5f) * 260.0f;
  const float base = prm.cloud_base_m + base_var;
  const float top = prm.cloud_top_m + top_var;
  const float hf = (p.y - base) / std::max(top - base, 1.0f);
  if (hf <= 0.0f || hf >= 1.0f) return 0.0f;
  // Flat base (steep rise), tapered top.
  const float profile = sstep(0.0f, 0.065f, hf) * sstep(1.0f, 0.52f, hf);
  if (profile <= 0.001f) return 0.0f;
  // Anisotropic domain: horizontal features ~2.4x wider than
  // vertical (stratocumulus sheets, not sphere arrays).
  const Vec3 q{(p.x + prm.field_offset.x) * 0.00105f,
               p.y * 0.0026f,
               (p.z + prm.field_offset.z) * 0.00105f};
  const float warp = fbm3(q * 0.65f + Vec3{4.7f, 1.3f, 8.9f}, 2) - 0.5f;
  const Vec3 qw = q + Vec3{warp * 0.85f, warp * 0.22f, warp * 0.85f};
  float shape = fbm3(qw, cheap ? 2 : 5);
  if (!cheap) {
    // Worley billow: cellular cauliflower bumps, strongest
    // in the upper half of the deck.
    const float w = worley2((p.x + prm.field_offset.x) * 0.0028f,
                            (p.z + prm.field_offset.z) * 0.0028f, 913);
    const float billow = clamp01(1.0f - w * 1.35f);
    shape = shape * 0.80f + billow * billow * 0.26f *
                                (0.15f + 0.85f * hf);
  }
  const float thr = prm.coverage - 0.06f * (1.0f - hf);
  float d = sstep(thr, thr + 0.23f, shape);
  if (d <= 0.001f) return 0.0f;
  if (!cheap) {
    // Erosion grows with height: flat base stays solid,
    // tops break into cauliflower + wispy streaks.
    const float detail =
        fbm3(Vec3{(p.x + prm.field_offset.x) * 0.016f,
                  p.y * 0.024f,
                  (p.z + prm.field_offset.z) * 0.016f} +
                 Vec3{19.1f, 3.3f, 12.7f}, 3);
    const float wispy =
        fbm3(Vec3{(p.x + prm.field_offset.x) * 0.0045f,
                  p.y * 0.030f,
                  (p.z + prm.field_offset.z) * 0.0045f} +
                 Vec3{7.0f, 9.0f, 2.0f}, 3);
    const float erode_strength = 0.10f + 0.90f * hf;
    d -= (0.78f * detail + 0.38f * wispy) * (1.0f - d) * erode_strength;
    d = clamp01(d);
  }
  return d * profile * prm.density_scale;
}

inline float cloud_light_transmittance_v2(const Vec3& p,
                                          const Vec3& sun_dir,
                                          const SunsetCloudParams& prm,
                                          std::uint64_t* counter) {
  float tau = 0.0f;
  float step = 26.0f;
  Vec3 q = p;
  for (int i = 0; i < prm.light_steps; ++i) {
    q = q + sun_dir * step;
    if (counter) ++*counter;
    tau += cloud_density_v2(q, prm, true) * step;
    step *= 1.45f;
  }
  return std::exp(-tau * 0.0028f);
}

// Thin high cirrus streaks on a plane layer, composited
// behind the cumulus deck.
inline Vec3 cirrus_layer(const Vec3& cam, const Vec3& dir,
                         const Vec3& sun_dir, const Vec3& behind) {
  (void)cam;
  if (dir.y < 0.03f) return behind;
  // Sky-plane projection coords: streaks stretch horizontally
  // and compress toward the horizon naturally.
  const float u = dir.x / (dir.y + 0.14f);
  const float v = 1.0f / (dir.y + 0.14f);
  const float warp = fbm2(u * 0.35f + 3.0f, v * 0.35f, 2) - 0.5f;
  const float streak =
      fbm2(u * 0.55f + warp * 1.4f, v * 1.1f - warp * 0.5f, 4);
  const float detail = fbm2(u * 2.4f, v * 7.0f, 3);
  float alpha = sstep(0.56f, 0.84f, streak * 0.80f + detail * 0.20f);
  alpha *= 0.18f * sstep(0.03f, 0.12f, dir.y);
  const float sun_prox = std::pow(clamp01(dir.dot(sun_dir)), 3.0f);
  const Vec3 cirrus_col = lerp3(Vec3{0.30f, 0.32f, 0.44f},
                                Vec3{0.85f, 0.48f, 0.30f}, sun_prox);
  return lerp3(behind, cirrus_col, clamp01(alpha));
}

}  // namespace ocean_flagship_detail

// Tile callback receives (tile_y0, tile image of height
// <= prm.tile_rows) so 8K renders never hold a full frame
// (7680x4320 rgb+depth+visibility would be ~364 MB).
using OceanTileCallback =
    std::function<void(int, const SoftImage&)>;

inline void render_ocean_flagship_tiled(const OceanFlagshipParams& prm,
                                        OceanFlagshipStats* stats,
                                        const OceanTileCallback& on_tile) {
  using namespace ocean_flagship_detail;
  const std::size_t npix =
      static_cast<std::size_t>(prm.width) * prm.height;
  const int spp = prm.samples_per_pixel >= 4 ? 4
                  : prm.samples_per_pixel >= 2 ? 2 : 1;

  // Cloud params: accepted field, more steps.
  SunsetCloudParams cloud;
  cloud.width = prm.width;
  cloud.height = prm.height;
  cloud.march_steps = prm.march_steps;
  cloud.light_steps = prm.light_steps;
  cloud.coverage = prm.coverage;
  cloud.density_scale = prm.density_scale;
  cloud.sun_elevation_deg = prm.sun_elevation_deg;
  cloud.sun_azimuth_deg = prm.sun_azimuth_deg;
  cloud.field_offset = prm.field_offset;
  cloud.cloud_base_m = 300.0f;
  cloud.cloud_top_m = 740.0f;

  const float el = prm.sun_elevation_deg * 3.14159265f / 180.0f;
  const float az = prm.sun_azimuth_deg * 3.14159265f / 180.0f;
  const Vec3 sun_dir = Vec3{std::sin(az) * std::cos(el), std::sin(el),
                            -std::cos(az) * std::cos(el)}
                           .normalized();
  const Vec3 cam{0.0f, 5.6f, 0.0f};
  const float fov_y = 52.0f * 3.14159265f / 180.0f;
  const float tan_half = std::tan(fov_y * 0.5f);
  const float aspect = static_cast<float>(prm.width) / prm.height;
  const float tilt = -6.5f * 3.14159265f / 180.0f;  // horizon ~41% height
  const Vec3 fwd{0.0f, std::sin(tilt), -std::cos(tilt)};
  const Vec3 right{1.0f, 0.0f, 0.0f};
  const Vec3 up = right.cross(fwd).normalized();
  const float pixel_angle = 2.0f * tan_half / prm.height;

  const Vec3 sun_color{2.2f, 0.92f, 0.38f};
  const Vec3 zenith{0.030f, 0.070f, 0.205f};
  const Vec3 horizon_away{0.30f, 0.17f, 0.155f};
  const Vec3 horizon_sun{0.86f, 0.30f, 0.10f};
  const Vec3 fog_color{0.48f, 0.26f, 0.18f};

  auto sky_color = [&](const Vec3& dir, bool disk) {
    const float cos_sun = dir.dot(sun_dir);
    const float horizon_mix =
        std::pow(clamp01(1.0f - std::max(dir.y, 0.0f) * 3.4f), 1.7f);
    const float sun_side =
        std::pow(clamp01(cos_sun * 0.5f + 0.5f), 3.0f);
    Vec3 sky = lerp3(zenith, lerp3(horizon_away, horizon_sun, sun_side),
                     horizon_mix);
    const float glow = std::pow(clamp01(cos_sun), 30.0f) * 0.22f +
                       std::pow(clamp01(cos_sun), 600.0f) * 0.55f;
    sky = sky + sun_color * glow;
    if (disk) {
      const float d = sstep(0.99972f, 0.99990f, cos_sun);
      sky = sky + Vec3{3.4f, 1.25f, 0.38f} * d;
    }
    return sky;
  };

  // Diagonal shoreline: sand foreground bottom-left, sea
  // reaching bottom-right. shore_z flattens far right so the
  // coast does not block the horizon.
  // Coast line through (-6,-16) heading right-and-away;
  // land normal points bottom-left, so sand fills the
  // bottom-left foreground and sea reaches bottom-right.
  auto sand_height = [](float x, float z) {
    const float wobble = 2.6f * std::sin(x * 0.05f + z * 0.03f + 1.7f);
    const float d = -0.84f * (x + 6.0f) + 0.54f * (z + 16.0f) + wobble;
    float h = d * 0.085f - 0.15f;
    if (h > 0.0f) h = 2.2f * std::tanh(h / 2.2f);  // dune plateau
    return h;
  };
  const milestone::OceanSpectrum spectrum =
      flagship_spectrum(prm.wave_amp_scale);
  const HeightField field(spectrum);
  const float t_anim_fwd = prm.time_s;
  auto surface_height = [&](float x, float z, float dist) {
    return std::max(field.height(x, z, t_anim_fwd, dist), sand_height(x, z));
  };
  const float t_anim = prm.time_s;

  struct ThreadStats {
    OceanFlagshipStats st;
    double trans_sum = 0.0;
  };
  const int nthreads = std::max(1, std::min(prm.threads, prm.height));
  std::vector<ThreadStats> per_thread(static_cast<std::size_t>(nthreads));

  auto render_rows = [&](SoftImage& img, int y_base, int y0, int y1,
                         int tid) {
    ThreadStats& ts = per_thread[static_cast<std::size_t>(tid)];
    OceanFlagshipStats& st = ts.st;
    const float sample_offsets[4][2] = {
        {0.5f, 0.5f}, {0.25f, 0.25f}, {0.75f, 0.75f}, {0.75f, 0.25f}};
    const float sample_offsets4[4][2] = {
        {0.25f, 0.25f}, {0.75f, 0.25f}, {0.25f, 0.75f}, {0.75f, 0.75f}};
    for (int y = y0; y < y1; ++y) {
      for (int x = 0; x < prm.width; ++x) {
        Vec3 accum{0.0f, 0.0f, 0.0f};
        float trans_acc = 0.0f;
        float depth0 = std::numeric_limits<float>::infinity();
        for (int sidx = 0; sidx < spp; ++sidx) {
        const float off_x = spp == 4 ? sample_offsets4[sidx][0]
                                     : sample_offsets[sidx][0];
        const float off_y = spp == 4 ? sample_offsets4[sidx][1]
                                     : sample_offsets[sidx][1];
        const float ndc_x = (2.0f * (x + off_x) / prm.width - 1.0f) *
                            aspect * tan_half;
        const float ndc_y = (1.0f - 2.0f * (y + off_y) / prm.height) *
                            tan_half;
        const Vec3 dir = (fwd + right * ndc_x + up * ndc_y).normalized();
        const float cos_sun = dir.dot(sun_dir);
        Vec3 behind = sky_color(dir, true);
        float t_hit = std::numeric_limits<float>::infinity();

        // ---- ocean: heightfield ray march + bisection ----
        if (dir.y < 0.004f) {
          float t = 1.6f;
          float px = cam.x + dir.x * t, pz = cam.z + dir.z * t;
          ++st.height_samples;
          float d_prev = (cam.y + dir.y * t) -
                         surface_height(px, pz, t);
          float t_prev = t;
          bool hit = false;
          while (t < 7000.0f) {
            float dt = std::clamp(t * 0.020f, 0.14f, 34.0f);
            dt = std::min(dt, 0.42f / std::max(-dir.y, 0.0035f));
            t += dt;
            px = cam.x + dir.x * t;
            pz = cam.z + dir.z * t;
            ++st.height_samples;
            const float d = (cam.y + dir.y * t) -
                            surface_height(px, pz, t);
            if (d < 0.0f) {
              float lo = t_prev, hi = t;
              for (int i = 0; i < 7; ++i) {
                const float mid = 0.5f * (lo + hi);
                const float mx = cam.x + dir.x * mid;
                const float mz = cam.z + dir.z * mid;
                ++st.height_samples;
                const float dm = (cam.y + dir.y * mid) -
                                 surface_height(mx, mz, mid);
                if (dm < 0.0f) hi = mid; else lo = mid;
              }
              t_hit = 0.5f * (lo + hi);
              hit = true;
              break;
            }
            d_prev = d;
            t_prev = t;
            (void)d_prev;
          }
          if (hit) {
            const float hx = cam.x + dir.x * t_hit;
            const float hz = cam.z + dir.z * t_hit;
            const float sand_h = sand_height(hx, hz);
            const float wave_h = field.height(hx, hz, t_anim, t_hit);
            // Solid rocks: SDF raymarch (owner 16:03: real
            // stone, not grey polygon blocks). Ellipsoid base
            // + fBm noise displacement + seeded planar cuts;
            // strata/crack/moss/barnacle procedural surface.
            struct RockDef { Vec3 c; Vec3 r; float seed; };
            const RockDef rocks[] = {
                {{-14.5f, 0.15f, -28.0f}, {2.6f, 1.9f, 2.2f}, 3.0f},
                {{-19.0f, -0.1f, -40.0f}, {3.5f, 2.4f, 2.9f}, 7.0f},
                {{-9.8f, -0.25f, -35.0f}, {1.7f, 1.25f, 1.45f}, 11.0f},
                {{12.5f, -0.35f, -47.0f}, {2.3f, 1.5f, 1.9f}, 17.0f},
            };
            auto rock_sdf = [](const Vec3& p, const RockDef& rock) {
              const Vec3 q{(p.x - rock.c.x) / rock.r.x,
                           (p.y - rock.c.y) / rock.r.y,
                           (p.z - rock.c.z) / rock.r.z};
              const float min_r =
                  std::min(rock.r.x, std::min(rock.r.y, rock.r.z));
              float d = (q.length() - 1.0f) * min_r;
              const float disp =
                  (fbm3(p * 0.72f + Vec3{rock.seed, rock.seed * 0.7f,
                                         rock.seed * 1.3f}, 3) - 0.5f) *
                      0.62f +
                  (fbm3(p * 2.7f + Vec3{rock.seed * 2.0f, 1.0f, 4.0f},
                        2) - 0.5f) * 0.18f;
              d -= disp;
              // Seeded planar cuts (fracture faces).
              for (int i = 0; i < 3; ++i) {
                const float a = rock.seed * 1.7f + i * 2.39f;
                const Vec3 pn = Vec3{std::sin(a), 0.45f + 0.3f * std::cos(a * 1.3f),
                                     std::cos(a)}
                                    .normalized();
                const float pd = (0.52f + 0.16f * i) *
                                 std::max(rock.r.x, rock.r.z);
                d = std::max(d, (p - rock.c).dot(pn) - pd);
              }
              return d;
            };
            float rock_t = std::numeric_limits<float>::infinity();
            Vec3 rock_n{0, 1, 0};
            const RockDef* rock_hit = nullptr;
            for (const RockDef& rock : rocks) {
              const float bound_r =
                  std::max(rock.r.x, std::max(rock.r.y, rock.r.z)) * 1.45f;
              const Vec3 oc = cam - rock.c;
              const float b = oc.dot(dir);
              const float c0 = oc.dot(oc) - bound_r * bound_r;
              const float disc = b * b - c0;
              if (disc < 0.0f) continue;
              float t = std::max(-b - std::sqrt(disc), 0.05f);
              const float t_end = std::min(-b + std::sqrt(disc), t_hit);
              if (t >= t_end || t >= rock_t) continue;
              bool found = false;
              for (int i = 0; i < 56; ++i) {
                const Vec3 p = cam + dir * t;
                const float d = rock_sdf(p, rock);
                if (d < 0.0035f + 0.0009f * t) { found = true; break; }
                t += std::max(d * 0.62f, 0.012f);
                if (t > t_end) break;
              }
              if (!found || t >= rock_t) continue;
              const Vec3 p = cam + dir * t;
              const float e = 0.035f;
              const Vec3 k1{1, -1, -1}, k2{-1, -1, 1}, k3{-1, 1, -1},
                  k4{1, 1, 1};
              Vec3 grad = k1 * rock_sdf(p + k1 * e, rock) +
                          k2 * rock_sdf(p + k2 * e, rock) +
                          k3 * rock_sdf(p + k3 * e, rock) +
                          k4 * rock_sdf(p + k4 * e, rock);
              rock_t = t;
              rock_hit = &rock;
              rock_n = grad.normalized();
            }
            if (rock_t < t_hit && rock_hit != nullptr) {
              ++st.rock_pixels;
              t_hit = rock_t;
              const Vec3 hp = cam + dir * rock_t;
              // Surface detail normal perturbation (roughness
              // variation), stronger near.
              const float fp = rock_t * pixel_angle;
              const Vec3 jitter_n{
                  fbm3(hp * 3.1f + Vec3{3.0f, 8.0f, 1.0f}, 3) - 0.5f,
                  fbm3(hp * 3.1f + Vec3{9.0f, 2.0f, 6.0f}, 3) - 0.5f,
                  fbm3(hp * 3.1f + Vec3{5.0f, 4.0f, 11.0f}, 3) - 0.5f};
              const Vec3 n_shade =
                  (rock_n + jitter_n *
                                (0.55f * grain_fade(0.05f, fp) + 0.18f))
                      .normalized();
              const float strata =
                  0.5f + 0.5f * std::sin(hp.y * 4.2f +
                                         fbm3(hp * 0.9f, 2) * 5.0f);
              const float crack_ridge =
                  1.0f - std::abs(2.0f * fbm3(hp * 1.35f +
                                                  Vec3{rock_hit->seed, 0, 0},
                                              3) - 1.0f);
              const float crack = sstep(0.92f, 0.99f, crack_ridge);
              const float grain = fbm3(hp * 5.5f, 3);
              Vec3 albedo = lerp3(Vec3{0.038f, 0.036f, 0.038f},
                                  Vec3{0.082f, 0.072f, 0.064f},
                                  strata * 0.55f + grain * 0.45f);
              albedo = albedo * (1.0f - 0.38f * crack);
              // Moss on up-facing patches above the wet band.
              const float moss =
                  sstep(0.45f, 0.75f, rock_n.y) *
                  sstep(0.55f, 0.78f, fbm3(hp * 1.6f + Vec3{8, 2, 5}, 3)) *
                  sstep(0.35f, 0.9f, hp.y);
              albedo = lerp3(albedo, Vec3{0.035f, 0.075f, 0.028f},
                             moss * 0.75f);
              // Barnacle speckle near the waterline.
              const float barn_cell = 0.045f;
              const float barn_hash = hash3i(
                  static_cast<int>(std::floor(hp.x / barn_cell)),
                  static_cast<int>(std::floor(hp.y / barn_cell)),
                  static_cast<int>(std::floor(hp.z / barn_cell)));
              const float barnacle =
                  sstep(0.82f, 0.9f, barn_hash) *
                  sstep(0.75f, 0.35f, hp.y) * sstep(-0.35f, 0.02f, hp.y) *
                  grain_fade(barn_cell, fp);
              albedo = lerp3(albedo, Vec3{0.38f, 0.36f, 0.33f},
                             barnacle * 0.85f);
              const float wet_r = sstep(0.85f, 0.12f, hp.y);
              albedo = albedo * (1.0f - 0.48f * wet_r);
              const float ndotl = clamp01(n_shade.dot(sun_dir));
              Vec3 col = mul3(albedo, Vec3{0.55f, 0.44f, 0.48f}) +
                         mul3(albedo, sun_color) * (ndotl * 0.62f);
              const Vec3 view = dir * -1.0f;
              const Vec3 hv = (view + sun_dir).normalized();
              const float rough_r = 0.62f - 0.38f * wet_r;
              float spec = ggx_distribution(clamp01(n_shade.dot(hv)),
                                            rough_r) *
                           schlick_fresnel(clamp01(view.dot(hv)), 0.03f) *
                           ndotl * (0.25f + 0.75f * wet_r);
              spec = spec / (1.0f + spec * 0.4f);
              col = col + sun_color * (spec * 0.5f);
              const float rim =
                  std::pow(1.0f - clamp01(rock_n.dot(view)), 3.0f) *
                  std::pow(clamp01(dir.dot(sun_dir)), 2.0f);
              col = col + sun_color * (rim * 0.16f);
              // Foam collar with bubble texture at waterline.
              const float bubble = sand_grain(hp.x, hp.z, 0.035f, 77).shade;
              const float collar =
                  sstep(0.40f, 0.04f, std::abs(hp.y - 0.04f)) *
                  sstep(0.32f, 0.62f,
                        fbm2(hp.x * 1.5f, hp.z * 1.5f - t_anim * 0.2f, 3)) *
                  (0.55f + 0.45f * bubble);
              col = lerp3(col, Vec3{0.40f, 0.35f, 0.33f},
                          clamp01(collar) * 0.85f);
              const float fog = 1.0f - std::exp(-rock_t * 0.00085f);
              behind = lerp3(col, fog_color, clamp01(fog * fog * 1.15f));
            } else if (sand_h >= wave_h - 0.03f) {
              // ---- beach: grain-level sand (microfacet
              // approximation), ripples, footprints, wet
              // mirror, swash foam with bubble texture ----
              ++st.sand_pixels;
              const float cap_scale =
                  sand_h > 0.0f
                      ? 1.0f / std::pow(std::cosh(sand_h / 2.2f), 2.0f)
                      : 1.0f;
              Vec3 n = Vec3{0.085f * 0.84f * cap_scale, 1.0f,
                            -0.085f * 0.54f * cap_scale}
                           .normalized();
              const float footprint = t_hit * pixel_angle;
              const float patch = fbm2(hx * 0.22f + 9.0f, hz * 0.22f, 3);
              const float wet = sstep(0.95f, 0.22f,
                                      sand_h + (patch - 0.5f) * 0.45f);
              // Wind/water ripple ridges across the shore.
              const float ripple_phase =
                  (hx * 0.54f + hz * 0.84f) * 33.0f +
                  fbm2(hx * 0.8f, hz * 0.8f, 2) * 6.0f;
              const float ripple_fade = grain_fade(0.19f, footprint);
              const float ripple_slope =
                  std::cos(ripple_phase) * 0.16f * ripple_fade *
                  (1.0f - wet * 0.6f);
              n = Vec3{n.x + 0.54f * ripple_slope, n.y,
                       n.z + 0.84f * ripple_slope}
                      .normalized();
              // Grain layers coarse -> fine.
              const GrainSample g_coarse = sand_grain(hx, hz, 0.14f, 11);
              const GrainSample g_mid = sand_grain(hx, hz, 0.05f, 23);
              const GrainSample g_fine = sand_grain(hx, hz, 0.018f, 37);
              const float f_coarse = grain_fade(0.14f, footprint);
              const float f_mid = grain_fade(0.05f, footprint);
              const float f_fine = grain_fade(0.018f, footprint);
              Vec3 albedo = lerp3(Vec3{0.37f, 0.29f, 0.205f},
                                  Vec3{0.150f, 0.115f, 0.088f}, wet);
              albedo = albedo * (0.86f + 0.28f * patch);
              const float wet_mul = 1.0f - 0.52f * wet;
              albedo = lerp3(albedo, g_coarse.albedo * wet_mul *
                                          g_coarse.shade,
                             f_coarse * 0.55f);
              albedo = lerp3(albedo, g_mid.albedo * wet_mul * g_mid.shade,
                             f_mid * 0.72f);
              albedo = lerp3(albedo,
                             g_fine.albedo * wet_mul * g_fine.shade,
                             f_fine * 0.82f);
              // Ripple trough shading.
              albedo = albedo * (1.0f + 0.10f * std::sin(ripple_phase) *
                                            ripple_fade);
              // Footprints on dry sand (ellipse depressions).
              float footprint_dark = 0.0f;
              {
                const float prints[][2] = {
                    {-7.5f, -15.5f}, {-6.6f, -17.2f}, {-7.8f, -18.9f},
                    {-6.9f, -20.6f}, {-8.1f, -22.3f}, {-7.2f, -24.0f}};
                for (const auto& fp2 : prints) {
                  const float dx = (hx - fp2[0]) / 0.13f;
                  const float dz = (hz - fp2[1]) / 0.30f;
                  const float dd = dx * dx + dz * dz;
                  footprint_dark = std::max(
                      footprint_dark, sstep(1.0f, 0.35f, dd));
                }
                footprint_dark *= (1.0f - wet) *
                                  grain_fade(0.10f, footprint);
              }
              albedo = albedo * (1.0f - 0.34f * footprint_dark);
              // Shading normal: macro + grain tilts.
              const Vec3 n_shade =
                  Vec3{n.x + g_fine.tilt.x * 0.50f * f_fine +
                           g_mid.tilt.x * 0.30f * f_mid,
                       n.y,
                       n.z + g_fine.tilt.z * 0.50f * f_fine +
                           g_mid.tilt.z * 0.30f * f_mid}
                      .normalized();
              // Rock long shadows + contact darkening on sand,
              // plus cloud shadow (cheap slab march).
              float shadow = 1.0f;
              {
                const Vec3 axis =
                    Vec3{-sun_dir.x, 0.0f, -sun_dir.z}.normalized();
                for (const RockDef& rock : rocks) {
                  const Vec3 rel{hx - rock.c.x, 0.0f, hz - rock.c.z};
                  const float along = rel.dot(axis);
                  const float len = (rock.c.y + rock.r.y) /
                                    std::max(std::tan(el), 0.03f);
                  if (along > -rock.r.x && along < len) {
                    const Vec3 perp = rel - axis * along;
                    const float pd =
                        std::sqrt(perp.x * perp.x + perp.z * perp.z);
                    const float width =
                        rock.r.x * (1.05f - 0.45f * clamp01(along / len));
                    shadow = std::min(
                        shadow, 0.38f + 0.62f * sstep(width * 0.55f,
                                                      width * 1.25f, pd));
                  }
                  const float base_d = std::sqrt(rel.x * rel.x +
                                                 rel.z * rel.z);
                  shadow = std::min(
                      shadow, 0.55f + 0.45f * sstep(rock.r.x * 0.9f,
                                                    rock.r.x * 1.9f,
                                                    base_d));
                }
                const Vec3 p0{hx, sand_h, hz};
                const float t_base = (cloud.cloud_base_m - sand_h) /
                                     std::max(sun_dir.y, 0.01f);
                const float t_top = (cloud.cloud_top_m - sand_h) /
                                    std::max(sun_dir.y, 0.01f);
                float tau = 0.0f;
                const float seg = (t_top - t_base) / 6.0f;
                for (int i = 0; i < 6; ++i)
                  tau += cloud_density_cheap(
                             p0 + sun_dir * (t_base + (i + 0.5f) * seg),
                             cloud) * seg;
                shadow *= 0.35f + 0.65f * std::exp(-tau * 0.011f);
              }
              const float ndotl = clamp01(n_shade.dot(sun_dir));
              const Vec3 view = dir * -1.0f;
              const float ndotv = clamp01(n.dot(view));
              Vec3 col = mul3(albedo, Vec3{0.52f, 0.42f, 0.46f}) +
                         mul3(albedo, sun_color) *
                             (ndotl * 0.36f * shadow);
              // Wet-sand mirror: Fresnel sky reflection + GGX
              // sun glint (sunset path continues on sand).
              Vec3 refl = dir - n * (2.0f * dir.dot(n));
              refl.y = std::abs(refl.y);
              refl = refl.normalized();
              const float fresnel = schlick_fresnel(ndotv, 0.02f);
              const Vec3 refl_col =
                  mul3(sky_color(refl, false), Vec3{0.53f, 0.46f, 0.43f});
              col = lerp3(col, refl_col,
                          wet * clamp01(fresnel * 0.85f) *
                              (0.45f + 0.55f * shadow));
              const Vec3 hv = (view + sun_dir).normalized();
              float spec = ggx_distribution(clamp01(n_shade.dot(hv)),
                                            0.16f) *
                           schlick_fresnel(clamp01(view.dot(hv)), 0.02f) *
                           ndotl * wet * shadow;
              spec = spec / (1.0f + spec * 0.30f);
              col = col + sun_color * (spec * 0.55f);
              // Per-grain sun glints (microfacet sparkle,
              // density fades with footprint vs grain size).
              const Vec3 n_glint =
                  Vec3{n.x + g_fine.tilt.x * 0.85f, n.y,
                       n.z + g_fine.tilt.z * 0.85f}
                      .normalized();
              const float glint =
                  std::pow(clamp01(n_glint.dot(hv)), 70.0f) *
                  g_fine.sparkle * f_fine * shadow *
                  (0.30f + 0.70f * wet);
              const Vec3 n_glint_mid =
                  Vec3{n.x + g_mid.tilt.x * 0.85f, n.y,
                       n.z + g_mid.tilt.z * 0.85f}
                      .normalized();
              const float glint_mid =
                  std::pow(clamp01(n_glint_mid.dot(hv)), 70.0f) *
                  g_mid.sparkle * f_mid * (1.0f - f_fine) * shadow *
                  (0.30f + 0.70f * wet);
              col = col + sun_color * ((glint + glint_mid) * 1.15f);
              // Swash foam: moving waterline + previous line,
              // bubble-cell texture inside the foam.
              const float swash = 0.10f +
                                  0.16f * std::sin(t_anim * 0.45f +
                                                   hx * 0.06f) +
                                  0.12f * (patch - 0.5f);
              const float lace = fbm2(hx * 5.2f + 4.0f,
                                      hz * 5.2f - t_anim * 0.13f, 3);
              const GrainSample bubble =
                  sand_grain(hx, hz, 0.028f, 91);
              float foam_s =
                  sstep(0.30f, 0.04f, std::abs(sand_h - swash)) *
                  sstep(0.55f, 0.80f, lace) *
                  sstep(0.95f, 0.45f, sand_h);
              foam_s += 0.25f *
                        sstep(0.22f, 0.03f,
                              std::abs(sand_h - swash - 0.42f)) *
                        sstep(0.55f, 0.80f, lace);
              foam_s = clamp01(foam_s) *
                       (0.45f + 0.55f * bubble.shade *
                                   grain_fade(0.028f, footprint) +
                        0.30f * (1.0f - grain_fade(0.028f, footprint)));
              if (foam_s > 0.35f) ++st.foam_pixels;
              col = lerp3(col, Vec3{0.40f, 0.35f, 0.32f},
                          clamp01(foam_s) * 0.50f);
              const float fog = 1.0f - std::exp(-t_hit * 0.0016f);
              behind = lerp3(col, fog_color, clamp01(fog * fog * 1.15f));
            } else {
            ++st.ocean_pixels;
            const milestone::OceanSample os =
                spectrum.sample(hx, hz, t_anim);
            const float h = os.height_m;
            st.ocean_height_min = std::min(st.ocean_height_min, h);
            st.ocean_height_max = std::max(st.ocean_height_max, h);
            const float footprint = t_hit * pixel_angle;
            const Vec3 slope = detail_slope(hx, hz, t_anim, footprint);
            Vec3 n = Vec3{os.normal.x - slope.x, os.normal.y,
                          os.normal.z - slope.z}
                         .normalized();
            const Vec3 view = dir * -1.0f;
            const float ndotv = clamp01(n.dot(view));
            const float ndotl = clamp01(n.dot(sun_dir));
            const float fresnel = schlick_fresnel(ndotv, 0.02f);

            // Cloud shadow: cheap density march from the hit
            // point through the slab toward the sun.
            float cloud_shadow = 1.0f;
            {
              const Vec3 p0{hx, h, hz};
              const float t_base =
                  (cloud.cloud_base_m - h) / std::max(sun_dir.y, 0.01f);
              const float t_top =
                  (cloud.cloud_top_m - h) / std::max(sun_dir.y, 0.01f);
              float tau = 0.0f;
              const int shadow_steps = 6;
              const float seg = (t_top - t_base) / shadow_steps;
              for (int i = 0; i < shadow_steps; ++i) {
                const Vec3 q =
                    p0 + sun_dir * (t_base + (i + 0.5f) * seg);
                tau += cloud_density_cheap(q, cloud) * seg;
              }
              cloud_shadow = std::exp(-tau * 0.011f);
              cloud_shadow = 0.25f + 0.75f * cloud_shadow;
            }

            // Reflection: same sky gradient + cheap cloud
            // sampling along the reflected ray.
            Vec3 refl = dir - n * (2.0f * dir.dot(n));
            refl.y = std::abs(refl.y);
            refl = refl.normalized();
            Vec3 refl_col = sky_color(refl, false);
            {
              const float rs = clamp01(refl.dot(sun_dir) * 0.5f + 0.5f);
              refl_col = mul3(refl_col,
                              lerp3(Vec3{0.42f, 0.55f, 0.85f},
                                    Vec3{0.88f, 0.88f, 0.88f}, rs * rs));
            }
            if (refl.y > 0.02f) {
              const float t0 = (cloud.cloud_base_m - h) / refl.y;
              const float t1 = std::min(
                  (cloud.cloud_top_m - h) / refl.y, 5200.0f);
              if (t1 > t0) {
                float tau = 0.0f;
                const int rsteps = 4;
                const float seg = (t1 - t0) / rsteps;
                for (int i = 0; i < rsteps; ++i) {
                  const Vec3 q = Vec3{hx, h, hz} +
                                 refl * (t0 + (i + 0.5f) * seg);
                  tau += cloud_density_cheap(q, cloud) * seg;
                }
                const float ct = std::exp(-tau * 0.011f);
                const Vec3 cloud_refl{0.30f, 0.17f, 0.20f};
                refl_col = lerp3(cloud_refl, refl_col, ct);
              }
            }

            // Water body: deep teal -> crest turquoise.
            const float crest01 =
                clamp01((h / std::max(field.amp_total, 1e-3f)) * 0.5f +
                        0.5f);
            Vec3 body = lerp3(Vec3{0.0015f, 0.010f, 0.026f},
                              Vec3{0.002f, 0.034f, 0.048f}, crest01);
            body = body * (0.72f + 0.50f * crest01) *
                   (0.82f + 0.36f * fbm2(hx * 0.045f + 5.0f,
                                         hz * 0.045f - 2.0f, 3));
            // Sky ambient on the body.
            body = body + Vec3{0.004f, 0.010f, 0.028f} *
                              (0.4f + 0.6f * n.y);
            // Crest back-light (SSS approximation): turquoise
            // glow when looking toward the sun through a crest.
            const float back = std::pow(clamp01(cos_sun), 3.0f);
            const float sss = back * sstep(0.45f, 0.95f, crest01) *
                              cloud_shadow;
            body = body + Vec3{0.02f, 0.30f, 0.26f} * (sss * 0.22f) +
                   mul3(sun_color, Vec3{1, 1, 1}) * (sss * 0.10f);

            // GGX sun glitter; roughness widens with distance
            // (slope variance of unresolved waves).
            const float rough = std::clamp(
                0.11f + 0.20f * sstep(30.0f, 900.0f, t_hit), 0.06f, 0.45f);
            const Vec3 hv = (view + sun_dir).normalized();
            const float ndoth = clamp01(n.dot(hv));
            const float vdoth = clamp01(view.dot(hv));
            const float spec_d = ggx_distribution(ndoth, rough);
            const float spec_g = smith_g1(ndotv, rough) *
                                 smith_g1(ndotl, rough);
            const float spec_f = schlick_fresnel(vdoth, 0.02f);
            float spec = spec_d * spec_g * spec_f /
                         std::max(4.0f * ndotv * ndotl, 1e-3f);
            spec *= ndotl * cloud_shadow;
            spec = spec / (1.0f + spec * 0.22f);  // soft clamp
            // Broad warm sheen along the glitter path.
            const float sheen =
                std::pow(clamp01(refl.dot(sun_dir)), 14.0f) * 0.15f *
                cloud_shadow;
            const double spec_energy = spec + sheen;
            if (std::abs(ndc_x - std::tan(az)) < 0.22f)
              st.glitter_near_sun += spec_energy;
            else if (ndc_x > 0.35f)
              st.glitter_away += spec_energy;

            // Crest foam: height + steepness, noise-broken,
            // stretched along wind (+z) into streaks.
            const float steep = 1.0f - os.normal.y;
            float foam = sstep(0.56f, 0.94f,
                               crest01 * 0.85f + steep * 3.4f);
            const float breakup =
                fbm2(hx * 0.55f + 3.1f, hz * 0.16f - t_anim * 0.05f, 3);
            const float breakup2 =
                fbm2(hx * 2.4f - 7.7f, hz * 0.8f + t_anim * 0.11f, 2);
            foam *= sstep(0.30f, 0.64f, breakup * 0.65f + breakup2 * 0.45f);
            foam = clamp01(std::pow(foam, 1.6f) * prm.foam_gain *
                           sstep(2600.0f, 700.0f, t_hit));
            if (foam > 0.35f) ++st.foam_pixels;
            const Vec3 foam_col =
                Vec3{0.42f, 0.36f, 0.34f} *
                    (0.45f + 0.55f * cloud_shadow) +
                mul3(sun_color, Vec3{1, 1, 1}) *
                    (0.10f * ndotl * cloud_shadow);

            Vec3 col = body * (1.0f - fresnel) + refl_col * fresnel;
            col = col + sun_color * (spec * 0.85f + sheen);
            col = lerp3(col, foam_col, foam * 0.85f);
            // Warm distance fog / aerial perspective.
            const float fog = 1.0f - std::exp(-t_hit * 0.00085f);
            behind = lerp3(col, fog_color, clamp01(fog * fog * 1.15f));
            }  // ocean
          }
        }

        behind = cirrus_layer(cam, dir, sun_dir, behind);
        // ---- volumetric clouds v2 (real-photo features) ----
        Vec3 cloud_col{0.0f, 0.0f, 0.0f};
        float transmittance = 1.0f;
        if (dir.y > 0.0015f) {
          float t0 = (cloud.cloud_base_m - cam.y) / dir.y;
          float t1 = (cloud.cloud_top_m - cam.y) / dir.y;
          t1 = std::min(t1, 16000.0f);
          t1 = std::min(t1, t_hit);
          if (t1 > t0) {
            const float dt = (t1 - t0) /
                             static_cast<float>(cloud.march_steps);
            const float jitter =
                ign_jitter(x * 2 + (sidx & 1), y * 2 + ((sidx >> 1) & 1)) *
                    std::min(1.0f, 90.0f / std::max(dt, 1.0f));
            const float phase =
                (0.74f * hg_phase(cos_sun, 0.62f) +
                 0.26f * hg_phase(cos_sun, -0.28f)) * 12.566f;
            const float sigma = 0.0150f;
            for (int i = 0; i < cloud.march_steps; ++i) {
              if (transmittance < 0.012f) break;
              const float t = t0 + (static_cast<float>(i) + jitter) * dt;
              const Vec3 p = cam + dir * t;
              ++st.density_samples;
              const float d = cloud_density_v2(p, cloud, t > 4200.0f);
              if (d <= 0.002f) continue;
              float alpha =
                  1.0f - std::exp(-d * sigma * std::min(dt, 130.0f));
              alpha *= 0.04f + 0.96f * sstep(0.048f, 0.135f, dir.y);
              const float hf = clamp01(
                  (p.y - cloud.cloud_base_m) /
                  (cloud.cloud_top_m - cloud.cloud_base_m));
              const float lt = cloud_light_transmittance_v2(
                  p, sun_dir, cloud, &st.light_samples);
              // Ambient occlusion by height + local density:
              // dark flat base, lit tops, shadowed concavities.
              const float ao =
                  (0.38f + 0.62f * std::pow(hf, 0.65f)) *
                  (1.0f - 0.38f * d);
              Vec3 ambient = lerp3(Vec3{0.078f, 0.066f, 0.102f},
                                   Vec3{0.205f, 0.235f, 0.330f}, hf);
              ambient = ambient * ao * (0.45f + 0.55f * lt);
              // Beer-Powder: thin edges glow, thick cores go
              // grey-violet; colour follows sun-path depth.
              const float powder = 1.0f - std::exp(-d * 3.2f);
              const float sun_term =
                  lt * (0.30f + 0.70f * powder);
              const Vec3 thin_col{1.05f, 0.46f, 0.17f};
              const Vec3 thick_col{0.145f, 0.135f, 0.205f};
              const Vec3 scatter_col =
                  lerp3(thick_col, thin_col,
                        clamp01(lt * 1.25f - 0.12f));
              const Vec3 scatter =
                  scatter_col * (sun_term * (0.85f + 1.15f * phase) *
                                 (1.12f - 0.42f * hf));
              Vec3 lit = ambient + scatter;
              lit = lerp3(lit, fog_color * 0.85f,
                          sstep(2500.0f, 9000.0f, t) * 0.85f);
              cloud_col = cloud_col + lit * (transmittance * alpha);
              transmittance *= (1.0f - alpha);
            }
          }
        }
        if (transmittance < 0.98f) ++st.cloud_pixels;
        ts.trans_sum += transmittance;

        Vec3 col = cloud_col + behind * transmittance;
        // Subtle lens flare (backlit composition): two faint
        // warm ghosts on the sun-centre axis + soft halo.
        {
          const float zc = sun_dir.dot(fwd);
          const float su = 0.5f + 0.5f * (sun_dir.dot(right) / zc) /
                                      (aspect * tan_half);
          const float sv = 0.5f - 0.5f * (sun_dir.dot(up) / zc) / tan_half;
          const float pu = (x + 0.5f) / prm.width;
          const float pv = (y + 0.5f) / prm.height;
          float flare = 0.0f;
          for (float k : {0.55f, 1.15f}) {
            const float gu = 0.5f + (0.5f - su) * k;
            const float gv = 0.5f + (0.5f - sv) * k;
            const float dd = (pu - gu) * (pu - gu) * 1.78f +
                             (pv - gv) * (pv - gv);
            flare += 0.028f * std::exp(-dd * 260.0f);
          }
          const float hd = (pu - su) * (pu - su) * 1.78f +
                           (pv - sv) * (pv - sv);
          flare += 0.05f * std::exp(-hd * 55.0f);
          col = col + Vec3{1.0f, 0.55f, 0.28f} *
                          (flare * (0.45f + 0.55f * transmittance));
        }
        // Subtle vignette.
        const float vx = 2.0f * (x + 0.5f) / prm.width - 1.0f;
        const float vy = 2.0f * (y + 0.5f) / prm.height - 1.0f;
        const float vig = 1.0f - 0.13f * clamp01(vx * vx + vy * vy - 0.35f);
        col = col * (prm.exposure * vig);
        accum = accum + col;
        trans_acc += transmittance;
        if (sidx == 0) depth0 = t_hit;
        }  // SSAA samples
        const Vec3 col = accum * (1.0f / static_cast<float>(spp));
        const std::size_t idx =
            static_cast<std::size_t>((y - y_base) * prm.width + x);
        img.rgb[idx * 3 + 0] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.x)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.rgb[idx * 3 + 1] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.y)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.rgb[idx * 3 + 2] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.z)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.depth[idx] = depth0;
        img.visibility[idx] = trans_acc / static_cast<float>(spp);
      }
    }
  };

  const int tile_rows = std::max(16, prm.tile_rows);
  for (int tile_y0 = 0; tile_y0 < prm.height; tile_y0 += tile_rows) {
    const int tile_h = std::min(tile_rows, prm.height - tile_y0);
    SoftImage tile;
    tile.width = prm.width;
    tile.height = tile_h;
    const std::size_t tile_npix =
        static_cast<std::size_t>(prm.width) * tile_h;
    tile.rgb.assign(tile_npix * 3, 0);
    tile.depth.assign(tile_npix,
                      std::numeric_limits<float>::infinity());
    tile.visibility.assign(tile_npix, 1.0f);
    if (nthreads == 1) {
      render_rows(tile, tile_y0, tile_y0, tile_y0 + tile_h, 0);
    } else {
      std::vector<std::thread> pool;
      const int rows = (tile_h + nthreads - 1) / nthreads;
      for (int i = 0; i < nthreads; ++i) {
        const int y0 = tile_y0 + i * rows;
        const int y1 = std::min(tile_y0 + tile_h, y0 + rows);
        if (y0 < y1)
          pool.emplace_back(render_rows, std::ref(tile), tile_y0, y0, y1, i);
      }
      for (auto& th : pool) th.join();
    }
    if (on_tile) on_tile(tile_y0, tile);
  }

  if (stats) {
    double tsum = 0.0;
    bool first = true;
    for (const auto& ts : per_thread) {
      stats->density_samples += ts.st.density_samples;
      stats->light_samples += ts.st.light_samples;
      stats->cloud_pixels += ts.st.cloud_pixels;
      stats->ocean_pixels += ts.st.ocean_pixels;
      stats->foam_pixels += ts.st.foam_pixels;
      stats->sand_pixels += ts.st.sand_pixels;
      stats->rock_pixels += ts.st.rock_pixels;
      stats->height_samples += ts.st.height_samples;
      stats->glitter_near_sun += ts.st.glitter_near_sun;
      stats->glitter_away += ts.st.glitter_away;
      if (first) {
        stats->ocean_height_min = ts.st.ocean_height_min;
        stats->ocean_height_max = ts.st.ocean_height_max;
        first = false;
      } else {
        stats->ocean_height_min =
            std::min(stats->ocean_height_min, ts.st.ocean_height_min);
        stats->ocean_height_max =
            std::max(stats->ocean_height_max, ts.st.ocean_height_max);
      }
      tsum += ts.trans_sum;
    }
    stats->samples_per_pixel = spp;
    stats->mean_transmittance = static_cast<float>(
        tsum / (static_cast<double>(npix) * spp));
  }
}

// Whole-frame convenience wrapper (preview resolutions).
inline SoftImage render_ocean_flagship(const OceanFlagshipParams& prm,
                                       OceanFlagshipStats* stats = nullptr) {
  SoftImage img;
  img.width = prm.width;
  img.height = prm.height;
  const std::size_t npix =
      static_cast<std::size_t>(prm.width) * prm.height;
  img.rgb.assign(npix * 3, 0);
  img.depth.assign(npix, std::numeric_limits<float>::infinity());
  img.visibility.assign(npix, 1.0f);
  render_ocean_flagship_tiled(
      prm, stats, [&](int tile_y0, const SoftImage& tile) {
        const std::size_t row_rgb = static_cast<std::size_t>(prm.width) * 3;
        const std::size_t row_f = static_cast<std::size_t>(prm.width);
        for (int r = 0; r < tile.height; ++r) {
          std::copy_n(tile.rgb.begin() + r * row_rgb, row_rgb,
                      img.rgb.begin() + (tile_y0 + r) * row_rgb);
          std::copy_n(tile.depth.begin() + r * row_f, row_f,
                      img.depth.begin() + (tile_y0 + r) * row_f);
          std::copy_n(tile.visibility.begin() + r * row_f, row_f,
                      img.visibility.begin() + (tile_y0 + r) * row_f);
        }
      });
  return img;
}

}  // namespace wf::render
