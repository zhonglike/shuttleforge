#pragma once

// Shuttleforge M8 sunset volumetric-cloud reference frame
// (2026-12-25, owner asked to see sunset + sun + volumetric
// clouds). CPU ray-marched clouds: a true 3D density field
// (4-octave value-noise fBm + high-frequency erosion octave)
// inside a horizontal slab, front-to-back compositing with
// per-step light marching toward the sun (self-shadowing /
// silver lining via Henyey-Greenstein phase). NOT a texture,
// NOT a flat noise plane. Salt-flat ground with a wet road,
// utility-pole silhouettes with analytic long shadows, warm
// fog, ACES-approx tonemap, sRGB output.
//
// Scope honesty: CPU software reference only, simplified
// analytic geometry (plane + cylinders), sun disk angular
// radius exaggerated for readability, cloud lighting is a
// single-scattering approximation with an ambient term (no
// multiple scattering, no temporal reprojection). This is
// NOT the engine GPU image. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE unchanged.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>

#include "weftforge/render/software_render.h"  // SoftImage, ACES, sRGB, PNG

namespace wf::render {

struct SunsetCloudParams {
  int width = 960;
  int height = 540;
  int march_steps = 44;    // view-ray steps through the slab
  int light_steps = 6;     // steps toward the sun per sample
  int threads = 4;
  float cloud_base_m = 240.0f;
  float cloud_top_m = 520.0f;
  float coverage = 0.55f;  // fBm threshold centre
  float density_scale = 1.0f;
  float sun_elevation_deg = 5.2f;
  float sun_azimuth_deg = -14.0f;  // left of view centre
  float exposure = 0.95f;
  Vec3 field_offset{-900.0f, 0.0f, 500.0f};  // seed shift; gap at sun
};

struct SunsetCloudStats {
  std::uint64_t density_samples = 0;
  std::uint64_t light_samples = 0;
  std::uint64_t cloud_pixels = 0;  // transmittance < 0.98
  float mean_transmittance = 1.0f;
};

namespace sunset_detail {

inline float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }
inline float sstep(float e0, float e1, float x) {
  const float u = clamp01((x - e0) / (e1 - e0));
  return u * u * (3.0f - 2.0f * u);
}
inline Vec3 lerp3(const Vec3& a, const Vec3& b, float u) {
  return {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u,
          a.z + (b.z - a.z) * u};
}
inline Vec3 mul3(const Vec3& a, const Vec3& b) {
  return {a.x * b.x, a.y * b.y, a.z * b.z};
}

// Deterministic integer hash -> [0,1). Splitmix-style finalizer.
inline float hash3i(int x, int y, int z) {
  std::uint32_t h = static_cast<std::uint32_t>(x) * 0x8da6b343u ^
                    static_cast<std::uint32_t>(y) * 0xd8163841u ^
                    static_cast<std::uint32_t>(z) * 0xcb1ab31fu;
  h ^= h >> 16;
  h *= 0x7feb352du;
  h ^= h >> 15;
  h *= 0x846ca68bu;
  h ^= h >> 16;
  return static_cast<float>(h >> 8) * (1.0f / 16777216.0f);
}

// Trilinear value noise in 3D, smoothstep interpolation.
inline float noise3(const Vec3& p) {
  const int ix = static_cast<int>(std::floor(p.x));
  const int iy = static_cast<int>(std::floor(p.y));
  const int iz = static_cast<int>(std::floor(p.z));
  const float fx = p.x - static_cast<float>(ix);
  const float fy = p.y - static_cast<float>(iy);
  const float fz = p.z - static_cast<float>(iz);
  const float ux = fx * fx * (3.0f - 2.0f * fx);
  const float uy = fy * fy * (3.0f - 2.0f * fy);
  const float uz = fz * fz * (3.0f - 2.0f * fz);
  float c[2][2][2];
  for (int dz = 0; dz < 2; ++dz)
    for (int dy = 0; dy < 2; ++dy)
      for (int dx = 0; dx < 2; ++dx)
        c[dz][dy][dx] = hash3i(ix + dx, iy + dy, iz + dz);
  const float x00 = c[0][0][0] + (c[0][0][1] - c[0][0][0]) * ux;
  const float x10 = c[0][1][0] + (c[0][1][1] - c[0][1][0]) * ux;
  const float x01 = c[1][0][0] + (c[1][0][1] - c[1][0][0]) * ux;
  const float x11 = c[1][1][0] + (c[1][1][1] - c[1][1][0]) * ux;
  const float y0 = x00 + (x10 - x00) * uy;
  const float y1 = x01 + (x11 - x01) * uy;
  return y0 + (y1 - y0) * uz;
}

inline float fbm3(Vec3 p, int octaves) {
  float sum = 0.0f;
  float amp = 0.5f;
  float norm = 0.0f;
  for (int i = 0; i < octaves; ++i) {
    sum += amp * noise3(p);
    norm += amp;
    p = p * 2.03f + Vec3{11.3f, 7.1f, 5.7f};
    amp *= 0.5f;
  }
  return sum / norm;  // ~[0,1], mean ~0.5
}

inline float noise2(float x, float y) {
  return noise3({x, 3.7f, y});
}

// Cloud density at world position. Returns 0 outside the slab.
// Shape: low-frequency fBm billows, height profile (flat-ish
// base, tapering top), high-frequency erosion near edges.
inline float cloud_density(const Vec3& p, const SunsetCloudParams& prm) {
  // Cloud-base height varies with a low-frequency field so the
  // deck bottom is not a ruler-straight line at distance.
  const float base_var =
      (noise2(p.x * 0.0009f + 7.0f, p.z * 0.0009f - 3.0f) - 0.5f) * 110.0f;
  const float hf = (p.y - prm.cloud_base_m - base_var) /
                   (prm.cloud_top_m - prm.cloud_base_m);
  if (hf <= 0.0f || hf >= 1.0f) return 0.0f;
  // Height profile: quick rise from base, long taper to top.
  const float profile = sstep(0.0f, 0.16f, hf) * sstep(1.0f, 0.45f, hf);
  if (profile <= 0.001f) return 0.0f;
  // Domain warp for billow shapes.
  const Vec3 q = (p + prm.field_offset) * 0.0019f;
  const float warp = fbm3(q * 0.7f + Vec3{4.7f, 1.3f, 8.9f}, 2) - 0.5f;
  float shape = fbm3(q + Vec3{warp * 0.55f, warp * 0.18f, warp * 0.55f}, 4);
  // Coverage threshold; slightly denser toward the base.
  const float thr = prm.coverage - 0.10f * (1.0f - hf);
  float d = sstep(thr, thr + 0.30f, shape);
  if (d <= 0.001f) return 0.0f;
  // Erosion detail, strongest near edges / top.
  const float detail = fbm3((p + prm.field_offset) * 0.0105f + Vec3{19.1f, 3.3f, 12.7f}, 3);
  d -= 0.52f * detail * (1.0f - d) * (0.35f + 0.65f * hf);
  d = clamp01(d);
  return d * profile * prm.density_scale;
}

// Optical depth toward the sun from p (light marching).
// Cheap density for light marching: height profile + 2-octave
// shape only (no warp, no erosion detail). Standard practice;
// view-ray samples use the full cloud_density above.
inline float cloud_density_cheap(const Vec3& p,
                                 const SunsetCloudParams& prm) {
  const float base_var =
      (noise2(p.x * 0.0009f + 7.0f, p.z * 0.0009f - 3.0f) - 0.5f) * 110.0f;
  const float hf = (p.y - prm.cloud_base_m - base_var) /
                   (prm.cloud_top_m - prm.cloud_base_m);
  if (hf <= 0.0f || hf >= 1.0f) return 0.0f;
  const float profile = sstep(0.0f, 0.16f, hf) * sstep(1.0f, 0.45f, hf);
  if (profile <= 0.001f) return 0.0f;
  const float shape = fbm3((p + prm.field_offset) * 0.0019f, 2);
  const float thr = prm.coverage - 0.10f * (1.0f - hf);
  return sstep(thr, thr + 0.30f, shape) * profile * prm.density_scale;
}

inline float light_transmittance(const Vec3& p, const Vec3& sun_dir,
                                 const SunsetCloudParams& prm,
                                 std::uint64_t* counter) {
  float tau = 0.0f;
  float step = 26.0f;
  Vec3 q = p;
  for (int i = 0; i < prm.light_steps; ++i) {
    q = q + sun_dir * step;
    if (counter) ++*counter;
    tau += cloud_density_cheap(q, prm) * step;
    step *= 1.55f;  // growing steps: ~26..230 m reach
  }
  return std::exp(-tau * 0.011f);
}

inline float hg_phase(float cos_theta, float g) {
  const float g2 = g * g;
  const float denom = std::pow(1.0f + g2 - 2.0f * g * cos_theta, 1.5f);
  return (1.0f - g2) / (4.0f * 3.14159265f * std::max(denom, 1e-4f));
}

}  // namespace sunset_detail

namespace sunset_detail {
// Ray vs capsule (segment a-b, radius r): returns t or +inf.
inline float ray_capsule(const Vec3& ro, const Vec3& rd, const Vec3& a,
                         const Vec3& b, float r) {
  const Vec3 ba = b - a;
  const Vec3 oa = ro - a;
  const float baba = ba.dot(ba);
  const float bard = ba.dot(rd);
  const float baoa = ba.dot(oa);
  const float rdoa = rd.dot(oa);
  const float oaoa = oa.dot(oa);
  const float A = baba - bard * bard;
  const float B = baba * rdoa - baoa * bard;
  const float C = baba * oaoa - baoa * baoa - r * r * baba;
  float h = B * B - A * C;
  if (h < 0.0f || A < 1e-8f) return std::numeric_limits<float>::infinity();
  h = std::sqrt(h);
  float t = (-B - h) / A;
  const float y = baoa + t * bard;
  if (t > 0.0f && y > 0.0f && y < baba) return t;
  // End caps.
  const Vec3 oc = (y <= 0.0f) ? oa : (ro - b);
  const float bq = oc.dot(rd);
  const float cq = oc.dot(oc) - r * r;
  h = bq * bq - cq;
  if (h < 0.0f) return std::numeric_limits<float>::infinity();
  t = -bq - std::sqrt(h);
  return t > 0.0f ? t : std::numeric_limits<float>::infinity();
}
}  // namespace sunset_detail

// Renders the sunset frame. Deterministic: per-pixel jitter is
// a fixed hash of pixel coords; thread count does not change
// the result.
inline SoftImage render_sunset_volumetric(const SunsetCloudParams& prm,
                                          SunsetCloudStats* stats = nullptr) {
  using namespace sunset_detail;
  SoftImage img;
  img.width = prm.width;
  img.height = prm.height;
  img.rgb.assign(static_cast<std::size_t>(prm.width) * prm.height * 3, 0);
  img.depth.assign(static_cast<std::size_t>(prm.width) * prm.height,
                   std::numeric_limits<float>::infinity());
  img.visibility.assign(static_cast<std::size_t>(prm.width) * prm.height,
                        1.0f);

  const float el = prm.sun_elevation_deg * 3.14159265f / 180.0f;
  const float az = prm.sun_azimuth_deg * 3.14159265f / 180.0f;
  // Toward the sun; view looks along -Z.
  const Vec3 sun_dir = Vec3{std::sin(az) * std::cos(el), std::sin(el),
                            -std::cos(az) * std::cos(el)}
                           .normalized();
  const Vec3 cam{0.0f, 2.3f, 0.0f};
  const float fov_y = 50.0f * 3.14159265f / 180.0f;
  const float tan_half = std::tan(fov_y * 0.5f);
  const float aspect = static_cast<float>(prm.width) / prm.height;
  // Slight upward tilt so the cloud deck and sun share frame.
  const float tilt = 4.5f * 3.14159265f / 180.0f;
  const Vec3 fwd{0.0f, std::sin(tilt), -std::cos(tilt)};
  const Vec3 right{1.0f, 0.0f, 0.0f};
  const Vec3 up = right.cross(fwd).normalized();

  const Vec3 sun_color{2.2f, 0.92f, 0.38f};      // warm, HDR
  const Vec3 zenith{0.020f, 0.055f, 0.22f};
  const Vec3 horizon_away{0.34f, 0.16f, 0.24f};
  const Vec3 horizon_sun{0.92f, 0.34f, 0.12f};
  const Vec3 fog_color{0.46f, 0.23f, 0.18f};

  // Utility poles along the road (right side, receding).
  struct Pole { float x, z, h; };
  const Pole poles[] = {{7.5f, -16.0f, 7.5f}, {8.6f, -34.0f, 7.5f},
                        {10.2f, -60.0f, 7.5f}, {12.6f, -98.0f, 7.5f},
                        {16.0f, -150.0f, 7.5f}};
  const Vec3 shadow_dir =
      Vec3{-sun_dir.x, 0.0f, -sun_dir.z}.normalized();

  std::vector<SunsetCloudStats> per_thread(
      static_cast<std::size_t>(std::max(1, prm.threads)));
  std::vector<double> trans_sum(per_thread.size(), 0.0);

  auto render_rows = [&](int y0, int y1, int tid) {
    SunsetCloudStats& st = per_thread[static_cast<std::size_t>(tid)];
    double tsum = 0.0;
    for (int y = y0; y < y1; ++y) {
      for (int x = 0; x < prm.width; ++x) {
        const float ndc_x = (2.0f * (x + 0.5f) / prm.width - 1.0f) *
                            aspect * tan_half;
        const float ndc_y = (1.0f - 2.0f * (y + 0.5f) / prm.height) *
                            tan_half;
        const Vec3 dir =
            (fwd + right * ndc_x + up * ndc_y).normalized();
        const float cos_sun = dir.dot(sun_dir);

        // ---- sky + sun disk + halo (background) ----
        const float horizon_mix =
            std::pow(clamp01(1.0f - std::max(dir.y, 0.0f) * 3.4f), 1.7f);
        const float sun_side =
            std::pow(clamp01(cos_sun * 0.5f + 0.5f), 3.0f);
        Vec3 horizon = lerp3(horizon_away, horizon_sun, sun_side);
        Vec3 sky = lerp3(zenith, horizon, horizon_mix);
        // Warm glow around the sun + disk (radius exaggerated).
        const float glow = std::pow(clamp01(cos_sun), 30.0f) * 0.22f +
                           std::pow(clamp01(cos_sun), 600.0f) * 0.55f;
        sky = sky + mul3(sun_color, Vec3{glow, glow, glow});
        const float disk = sstep(0.99972f, 0.99990f, cos_sun);
        sky = sky + Vec3{3.4f, 1.25f, 0.38f} * disk;

        // ---- ground plane / poles (behind clouds) ----
        float t_ground = std::numeric_limits<float>::infinity();
        Vec3 behind = sky;
        if (dir.y < -0.0004f) {
          t_ground = -cam.y / dir.y;
          const Vec3 g = cam + dir * t_ground;
          // Salt flat with crack-ish noise + wet patches.
          const float tone = noise2(g.x * 0.06f, g.z * 0.06f);
          const float crack =
              1.0f - sstep(0.0f, 0.06f,
                           std::abs(noise2(g.x * 2.3f, g.z * 2.3f) - 0.5f));
          Vec3 salt = lerp3(Vec3{0.20f, 0.16f, 0.15f},
                            Vec3{0.38f, 0.30f, 0.26f}, tone);
          salt = salt * (1.0f - 0.13f * crack);
          const float wet = sstep(0.52f, 0.78f,
                                  noise2(g.x * 0.045f + 31.0f,
                                         g.z * 0.045f - 17.0f));
          // Diagonal wet road.
          const float road_c = 7.6f + g.z * 0.030f;
          const float road =
              1.0f - sstep(2.9f, 3.3f, std::abs(g.x - road_c));
          Vec3 ground = salt * (1.0f - 0.35f * wet);
          ground = lerp3(ground, Vec3{0.085f, 0.076f, 0.085f}, road);
          const float lat = std::abs(g.x - road_c);
          const float dash = (lat < 0.09f &&
                              std::fmod(std::abs(g.z), 7.5f) < 3.0f)
                                 ? 1.0f : 0.0f;
          const float edge_line = sstep(0.16f, 0.05f, std::abs(lat - 2.75f));
          ground = lerp3(ground, Vec3{0.42f, 0.40f, 0.36f},
                         road * std::max(dash, edge_line * 0.8f));
          // Sunset ambient + sun glint on wet surfaces.
          Vec3 col = mul3(ground, Vec3{0.85f, 0.55f, 0.48f});
          const Vec3 refl{dir.x, -dir.y, dir.z};
          const float glint =
              std::pow(clamp01(refl.dot(sun_dir)), 90.0f) *
              (0.25f + 0.75f * std::max(wet, road));
          col = col + mul3(sun_color, Vec3{glint, glint, glint}) * 0.55f;
          // Analytic long pole shadows on the ground.
          float shade = 1.0f;
          for (const Pole& pole : poles) {
            const Vec3 base{pole.x, 0.0f, pole.z};
            const float len = pole.h / std::max(std::tan(el), 0.03f);
            const Vec3 rel = g - base;
            const float along = rel.dot(shadow_dir);
            if (along > 0.0f && along < len) {
              const Vec3 perp = rel - shadow_dir * along;
              const float d = std::sqrt(perp.x * perp.x + perp.z * perp.z);
              shade = std::min(shade, 0.45f + 0.55f * sstep(0.10f, 0.55f, d));
            }
          }
          col = col * (0.55f + 0.45f * shade);
          // Warm distance fog.
          const float fog = 1.0f - std::exp(-t_ground * 0.0026f);
          behind = lerp3(col, fog_color, clamp01(fog));
        }
        // Pole silhouettes (vertical cylinders + crossarm stub).
        float t_pole = std::numeric_limits<float>::infinity();
        for (const Pole& pole : poles) {
          const float ox = cam.x - pole.x, oz = cam.z - pole.z;
          const float a = dir.x * dir.x + dir.z * dir.z;
          const float b = 2.0f * (ox * dir.x + oz * dir.z);
          const float c = ox * ox + oz * oz - 0.10f * 0.10f;
          const float disc = b * b - 4.0f * a * c;
          if (disc < 0.0f || a < 1e-6f) continue;
          const float t = (-b - std::sqrt(disc)) / (2.0f * a);
          if (t <= 0.0f) continue;
          const float hy = cam.y + dir.y * t;
          if (hy >= 0.0f && hy <= pole.h) t_pole = std::min(t_pole, t);
          // Crossarm near the top.
          const float ta = ray_capsule(
              cam, dir, {pole.x - 1.05f, pole.h - 0.45f, pole.z},
              {pole.x + 1.05f, pole.h - 0.45f, pole.z}, 0.055f);
          t_pole = std::min(t_pole, ta);
        }
        // Sagging wires between consecutive pole tops (capsule
        // segments approximating a catenary, 6 per span).
        for (int wi = 0; wi + 1 < 5; ++wi) {
          for (float side : {-0.95f, 0.95f}) {
            const Vec3 a{poles[wi].x + side, poles[wi].h - 0.45f,
                         poles[wi].z};
            const Vec3 b{poles[wi + 1].x + side,
                         poles[wi + 1].h - 0.45f, poles[wi + 1].z};
            Vec3 prev = a;
            for (int seg = 1; seg <= 6; ++seg) {
              const float u = seg / 6.0f;
              Vec3 pt = lerp3(a, b, u);
              pt.y -= 0.85f * 4.0f * u * (1.0f - u);
              t_pole = std::min(t_pole,
                                ray_capsule(cam, dir, prev, pt, 0.022f));
              prev = pt;
            }
          }
        }
        if (t_pole < t_ground) {
          const float fog = 1.0f - std::exp(-t_pole * 0.0026f);
          behind = lerp3(Vec3{0.030f, 0.022f, 0.028f}, fog_color,
                         clamp01(fog));
          t_ground = t_pole;
        }

        // ---- volumetric cloud slab ray march ----
        Vec3 cloud_col{0.0f, 0.0f, 0.0f};
        float transmittance = 1.0f;
        if (dir.y > 0.0015f) {
          float t0 = (prm.cloud_base_m - cam.y) / dir.y;
          float t1 = (prm.cloud_top_m - cam.y) / dir.y;
          t1 = std::min(t1, 5200.0f);
          t1 = std::min(t1, t_ground);
          if (t1 > t0) {
            const float seg = t1 - t0;
            const float dt = seg / static_cast<float>(prm.march_steps);
            // Deterministic per-pixel jitter breaks banding.
            const float jitter = hash3i(x * 7 + 1, y * 13 + 5, 97);
            const float phase = hg_phase(cos_sun, 0.55f) * 12.566f;
            const float sigma = 0.0135f;
            for (int i = 0; i < prm.march_steps; ++i) {
              if (transmittance < 0.012f) break;
              const float t = t0 + (static_cast<float>(i) + jitter) * dt;
              const Vec3 p = cam + dir * t;
              ++st.density_samples;
              const float d = cloud_density(p, prm);
              if (d <= 0.002f) continue;
              const float alpha = 1.0f - std::exp(-d * sigma * dt);
              const float hf = clamp01((p.y - prm.cloud_base_m) /
                                       (prm.cloud_top_m - prm.cloud_base_m));
              const float lt = light_transmittance(
                  p, sun_dir, prm, &st.light_samples);
              // Ambient: dark mauve base -> lit pink-grey top.
              Vec3 ambient = lerp3(Vec3{0.052f, 0.036f, 0.072f},
                                   Vec3{0.34f, 0.23f, 0.30f}, hf);
              ambient = ambient * (0.55f + 0.45f * lt);
              // Direct sun scatter: warm, forward-peaked.
              const Vec3 scatter =
                  mul3(sun_color, Vec3{1.0f, 1.0f, 1.0f}) *
                  (lt * (0.10f + 0.17f * phase));
              const Vec3 lit = ambient + scatter;
              cloud_col = cloud_col + lit * (transmittance * alpha);
              transmittance *= (1.0f - alpha);
            }
          }
        }
        if (transmittance < 0.98f) ++st.cloud_pixels;
        tsum += transmittance;

        Vec3 col = cloud_col + behind * transmittance;
        col = col * prm.exposure;
        const std::size_t idx =
            static_cast<std::size_t>(y * prm.width + x);
        img.rgb[idx * 3 + 0] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.x)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.rgb[idx * 3 + 1] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.y)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.rgb[idx * 3 + 2] = static_cast<std::uint8_t>(std::clamp(
            linear_to_srgb(aces_approx(col.z)) * 255.0f + 0.5f, 0.0f, 255.0f));
        img.depth[idx] = t_ground;
        img.visibility[idx] = transmittance;
      }
    }
    trans_sum[static_cast<std::size_t>(tid)] = tsum;
  };

  const int nthreads = std::max(1, std::min(prm.threads, prm.height));
  if (nthreads == 1) {
    render_rows(0, prm.height, 0);
  } else {
    std::vector<std::thread> pool;
    const int rows = (prm.height + nthreads - 1) / nthreads;
    for (int i = 0; i < nthreads; ++i) {
      const int y0 = i * rows;
      const int y1 = std::min(prm.height, y0 + rows);
      if (y0 < y1) pool.emplace_back(render_rows, y0, y1, i);
    }
    for (auto& th : pool) th.join();
  }

  if (stats) {
    double tsum = 0.0;
    for (std::size_t i = 0; i < per_thread.size(); ++i) {
      stats->density_samples += per_thread[i].density_samples;
      stats->light_samples += per_thread[i].light_samples;
      stats->cloud_pixels += per_thread[i].cloud_pixels;
      tsum += trans_sum[i];
    }
    const double px = static_cast<double>(prm.width) * prm.height;
    stats->mean_transmittance = static_cast<float>(tsum / px);
  }
  return img;
}

}  // namespace wf::render
