#pragma once

// Shuttleforge M8/M9/M10+/M11+ advance, third cut
// (2026-12-25). Owner direction unchanged: skip the M7
// delivery gate, advance M8/M9/M10+/M11+. Promo image /
// video batches delivered separately, not repeated here.
//  M8: cloud-shadow attenuation in LINEAR space (sRGB
//      decode -> attenuate -> encode; second cut applied
//      in sRGB byte space, recorded there) + penumbra
//      blur whose radius derives from cloud-base height
//      and sun angular radius; promo-locked sunset
//      parameters registered as a named M8 preset with
//      JSON serialization round-trip.
//  M10+: dissolve as real two-frame image crossfade with
//      a weight curve (second cut blended camera pose
//      only); skeletal skinning preview frame through
//      animation_clip CPU skinning into the software
//      rasterizer; camera cut events mapped onto the M9
//      encode-plan frame grid.
//  M11+: beach-view anchor scene registration (promo
//      composition parameters + camera anchor + formal
//      asset gap list, diamond panorama paused flag);
//      catenary wire tube geometry replacing the floating
//      dashed wire segments in the salt-flat census.
// M9 real-frame chain lives in tools/m9_real_chain.sh +
// the advance3 demo (real rendered pixels -> manifest ->
// embedded plan -> ffmpeg -> framemd5 -> resume).
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched (canonical verification excepted per owner
// order when the memory gate opens; it did not).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/m8_m11_advance2.h"

namespace wf::milestone {

// ============================ M8 ============================
// Exact sRGB transfer functions (IEC 61966-2-1 piecewise),
// not the gamma-2.2 shortcut: linear-pipeline attenuation
// must round-trip bytes when attenuation == 1.
inline float srgb_byte_to_linear(std::uint8_t b) {
  const float s = b / 255.0f;
  return s <= 0.04045f ? s / 12.92f
                       : std::pow((s + 0.055f) / 1.055f, 2.4f);
}
inline std::uint8_t linear_to_srgb_byte(float lin) {
  const float l = std::clamp(lin, 0.0f, 1.0f);
  const float s = l <= 0.0031308f
                      ? l * 12.92f
                      : 1.055f * std::pow(l, 1.0f / 2.4f) - 0.055f;
  return static_cast<std::uint8_t>(std::clamp(s * 255.0f + 0.5f, 0.0f, 255.0f));
}

// Penumbra radius on the ground: sun disc angular radius
// (0.265 deg) plus a multiple-scattering widening term,
// projected from cloud-base height. At the promo preset
// base 300 m this is ~1.4 m (sun disc alone) widening to
// ~6.6 m with 1 deg scatter -- soft but not washed out.
inline float cloud_shadow_penumbra_radius_m(float cloud_base_m,
                                            float scatter_deg = 1.0f) {
  if (!(cloud_base_m > 0.0f)) return 0.0f;
  const float ang = (0.265f + std::max(scatter_deg, 0.0f)) *
                    3.14159265f / 180.0f;
  return cloud_base_m * std::tan(ang);
}

// Separable box blur x2 (Gaussian approximation) over the
// transmittance grid, edge-clamped. Radius in metres is
// converted through the map texel size; radius < half a
// texel returns the map unchanged (named by stats caller).
inline CloudShadowMap blur_cloud_shadow(const CloudShadowMap& map,
                                        float radius_m) {
  CloudShadowMap out = map;
  if (!map.valid() || !(radius_m > 0.0f)) return out;
  const float texel_m = map.extent_x_m / (map.res_x - 1);
  const int r = static_cast<int>(std::lround(radius_m / texel_m));
  if (r < 1) return out;
  std::vector<float> tmp(map.transmittance.size());
  auto box_pass = [&](const std::vector<float>& src,
                      std::vector<float>& dst, bool horizontal) {
    const int nx = map.res_x, nz = map.res_z;
    for (int z = 0; z < nz; ++z)
      for (int x = 0; x < nx; ++x) {
        double sum = 0.0;
        int count = 0;
        for (int k = -r; k <= r; ++k) {
          const int sx = horizontal ? std::clamp(x + k, 0, nx - 1) : x;
          const int sz = horizontal ? z : std::clamp(z + k, 0, nz - 1);
          sum += src[static_cast<std::size_t>(sz * nx + sx)];
          ++count;
        }
        dst[static_cast<std::size_t>(z * nx + x)] =
            static_cast<float>(sum / count);
      }
  };
  for (int pass = 0; pass < 2; ++pass) {
    box_pass(out.transmittance, tmp, true);
    box_pass(tmp, out.transmittance, false);
  }
  double sum = 0.0;
  float mn = 1.0f;
  for (float t : out.transmittance) {
    sum += t;
    mn = std::min(mn, t);
  }
  out.mean_transmittance =
      static_cast<float>(sum / out.transmittance.size());
  out.min_transmittance = mn;
  return out;
}

// Mean absolute neighbour difference of the transmittance
// grid: penumbra evidence (blur must reduce it while the
// mean stays ~unchanged).
inline double cloud_shadow_gradient(const CloudShadowMap& map) {
  if (!map.valid()) return 0.0;
  double sum = 0.0;
  std::uint64_t n = 0;
  for (int z = 0; z < map.res_z; ++z)
    for (int x = 0; x < map.res_x; ++x) {
      const float t =
          map.transmittance[static_cast<std::size_t>(z * map.res_x + x)];
      if (x + 1 < map.res_x) {
        sum += std::fabs(map.transmittance[static_cast<std::size_t>(
                             z * map.res_x + x + 1)] - t);
        ++n;
      }
      if (z + 1 < map.res_z) {
        sum += std::fabs(map.transmittance[static_cast<std::size_t>(
                             (z + 1) * map.res_x + x)] - t);
        ++n;
      }
    }
  return n ? sum / static_cast<double>(n) : 0.0;
}

// Linear-space cloud-shadow application. Same coverage /
// sky rules as apply_cloud_shadow (second cut); the only
// change is the transfer space, which matters: attenuating
// sRGB bytes by 0.5 darkens far less than attenuating
// linear radiance by 0.5.
inline CloudShadowStats apply_cloud_shadow_linear(
    render::SoftImage& img, const render::SoftCamera& cam,
    const CloudShadowMap& map, float strength = 1.0f,
    float ambient_floor = 0.35f) {
  CloudShadowStats st;
  if (!map.valid() || img.width <= 0 || img.height <= 0) return st;
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  if (right.length() < 0.5f) right = Vec3{1, 0, 0};
  const Vec3 up = right.cross(fwd).normalized();
  const float tan_half = std::tan(cam.fov_deg * 3.14159265f / 360.0f);
  const float aspect =
      static_cast<float>(img.width) / static_cast<float>(img.height);
  double att_sum = 0.0, lum_before = 0.0, lum_after = 0.0;
  for (int y = 0; y < img.height; ++y)
    for (int x = 0; x < img.width; ++x) {
      const std::size_t i = static_cast<std::size_t>(y * img.width + x);
      const float vz = img.depth[i];
      if (!std::isfinite(vz)) continue;  // sky untouched
      const float ndc_x = (2.0f * (x + 0.5f) / img.width - 1.0f) * aspect;
      const float ndc_y = 1.0f - 2.0f * (y + 0.5f) / img.height;
      const Vec3 world = cam.pos + fwd * vz +
                         right * (ndc_x * tan_half * vz) +
                         up * (ndc_y * tan_half * vz);
      if (world.x < map.min_x || world.z < map.min_z ||
          world.x > map.min_x + map.extent_x_m ||
          world.z > map.min_z + map.extent_z_m)
        continue;
      const float t = map.sample(world.x, world.z);
      const float att = ambient_floor +
                        (1.0f - ambient_floor) *
                            std::pow(std::clamp(t, 0.0f, 1.0f), strength);
      std::uint8_t* px = &img.rgb[i * 3];
      const double lb = 0.2126 * px[0] + 0.7152 * px[1] + 0.0722 * px[2];
      for (int c = 0; c < 3; ++c)
        px[c] = linear_to_srgb_byte(srgb_byte_to_linear(px[c]) * att);
      const double la = 0.2126 * px[0] + 0.7152 * px[1] + 0.0722 * px[2];
      ++st.ground_pixels;
      if (att < 0.98f) ++st.darkened_pixels;
      att_sum += att;
      lum_before += lb;
      lum_after += la;
    }
  if (st.ground_pixels > 0) {
    st.mean_attenuation = att_sum / st.ground_pixels;
    st.mean_luminance_before = lum_before / st.ground_pixels;
    st.mean_luminance_after = lum_after / st.ground_pixels;
  }
  return st;
}

// Promo-locked M8 sunset preset (owner-approved flagship
// composition 2026-12-25: cloud base 300 m, sun 2.6 deg
// elevation below the cloud deck, backlit toward camera).
// Registered as data so M8/M11/video share one source
// instead of copying magic numbers.
struct M8SunsetPreset {
  std::string name = "m8_sunset_promo_20261225";
  float cloud_base_m = 300.0f;
  float cloud_top_m = 620.0f;
  float coverage = 0.48f;
  float density_scale = 1.0f;
  float sun_elevation_deg = 2.6f;
  float sun_azimuth_deg = -4.0f;
  float exposure = 1.0f;
  int march_steps = 64;
  int light_steps = 8;
  bool valid() const {
    return !name.empty() && cloud_base_m > 0.0f &&
           cloud_top_m > cloud_base_m && coverage >= 0.0f &&
           coverage <= 1.0f && density_scale > 0.0f &&
           sun_elevation_deg > -5.0f && sun_elevation_deg < 30.0f &&
           exposure > 0.0f && march_steps >= 8 && light_steps >= 2;
  }
  // Sun direction (toward the sun), azimuth 0 = -z (into
  // the scene, backlit toward a camera looking -z).
  Vec3 sun_dir() const {
    const float el = sun_elevation_deg * 3.14159265f / 180.0f;
    const float az = sun_azimuth_deg * 3.14159265f / 180.0f;
    return Vec3{std::sin(az) * std::cos(el), std::sin(el),
                -std::cos(az) * std::cos(el)}
        .normalized();
  }
};

inline std::string m8_preset_to_json(const M8SunsetPreset& p) {
  char buf[1024];
  std::snprintf(
      buf, sizeof(buf),
      "{\"format\":\"wf-m8-sunset-preset\",\"version\":1,\"name\":\"%s\","
      "\"cloud_base_m\":%.4f,\"cloud_top_m\":%.4f,\"coverage\":%.4f,"
      "\"density_scale\":%.4f,\"sun_elevation_deg\":%.4f,"
      "\"sun_azimuth_deg\":%.4f,\"exposure\":%.4f,\"march_steps\":%d,"
      "\"light_steps\":%d}",
      p.name.c_str(), p.cloud_base_m, p.cloud_top_m, p.coverage,
      p.density_scale, p.sun_elevation_deg, p.sun_azimuth_deg, p.exposure,
      p.march_steps, p.light_steps);
  return buf;
}

struct M8PresetParse {
  std::string error;  // named, empty = ok
  M8SunsetPreset preset;
  bool ok() const { return error.empty(); }
};
inline M8PresetParse m8_preset_from_json(const std::string& json) {
  M8PresetParse out;
  if (json.find("\"wf-m8-sunset-preset\"") == std::string::npos) {
    out.error = "PRESET_BAD_FORMAT";
    return out;
  }
  auto get_d = [&](const char* key, double& v) {
    const std::size_t p = m9json::find_key(json, key, 0);
    return p != std::string::npos && m9json::read_double(json, p, v);
  };
  double v = 0.0;
  std::size_t np = m9json::find_key(json, "name", 0);
  if (np == std::string::npos ||
      !m9json::read_string(json, np, out.preset.name)) {
    out.error = "PRESET_MISSING:name";
    return out;
  }
  struct Field {
    const char* key;
    float* dst;
  };
  const Field fields[] = {
      {"cloud_base_m", &out.preset.cloud_base_m},
      {"cloud_top_m", &out.preset.cloud_top_m},
      {"coverage", &out.preset.coverage},
      {"density_scale", &out.preset.density_scale},
      {"sun_elevation_deg", &out.preset.sun_elevation_deg},
      {"sun_azimuth_deg", &out.preset.sun_azimuth_deg},
      {"exposure", &out.preset.exposure},
  };
  for (const Field& f : fields) {
    if (!get_d(f.key, v)) {
      out.error = std::string("PRESET_MISSING:") + f.key;
      return out;
    }
    *f.dst = static_cast<float>(v);
  }
  std::int64_t iv = 0;
  auto get_i = [&](const char* key, int& dst) {
    const std::size_t p = m9json::find_key(json, key, 0);
    return p != std::string::npos && m9json::read_ll(json, p, iv) &&
           (dst = static_cast<int>(iv), true);
  };
  if (!get_i("march_steps", out.preset.march_steps) ||
      !get_i("light_steps", out.preset.light_steps)) {
    out.error = "PRESET_MISSING:steps";
    return out;
  }
  if (!out.preset.valid()) out.error = "PRESET_INVALID_VALUES";
  return out;
}

// ============================ M10+ ===========================
// Dissolve as a real image crossfade: two rendered frames
// mixed in LINEAR space with a smoothstep weight curve
// over the dissolve window. Outside the window the result
// is byte-identical to the active frame (no resampling).
inline float dissolve_weight(double t, double cut_at_s,
                             double dissolve_s) {
  if (!(dissolve_s > 0.0)) return t >= cut_at_s ? 1.0f : 0.0f;
  const double u = std::clamp((t - cut_at_s) / dissolve_s, 0.0, 1.0);
  return static_cast<float>(u * u * (3.0 - 2.0 * u));
}

struct DissolveResult {
  std::string error;  // named, empty = ok
  render::SoftImage image;
  float weight = 0.0f;  // weight of frame B
  bool ok() const { return error.empty(); }
};
inline DissolveResult dissolve_crossfade(const render::SoftImage& a,
                                         const render::SoftImage& b,
                                         float weight_b) {
  DissolveResult out;
  out.weight = std::clamp(weight_b, 0.0f, 1.0f);
  if (a.width != b.width || a.height != b.height || a.width <= 0 ||
      a.rgb.size() != b.rgb.size()) {
    out.error = "DISSOLVE_SIZE_MISMATCH";
    return out;
  }
  out.image = (out.weight <= 0.0f) ? a : b;
  if (out.weight <= 0.0f || out.weight >= 1.0f) return out;
  const float w = out.weight;
  for (std::size_t i = 0; i < a.rgb.size(); ++i) {
    const float la = srgb_byte_to_linear(a.rgb[i]);
    const float lb = srgb_byte_to_linear(b.rgb[i]);
    out.image.rgb[i] = linear_to_srgb_byte(la + (lb - la) * w);
  }
  // Depth follows the dominant frame (documented: a true
  // dissolve has no single depth; preview/encode use RGB).
  out.image.depth = (w < 0.5f) ? a.depth : b.depth;
  return out;
}

// Camera cut events mapped onto the M9 encode-plan frame
// grid: each cut lands on the first frame at/after its
// time; dissolve spans report their frame range so the
// encoder plan can force a keyframe at the cut and avoid
// splitting a dissolve across GOPs unknowingly.
struct CutFrameEvent {
  int frame = -1;         // first frame of the new shot
  int dissolve_end_frame = -1;  // inclusive; == frame if hard
  std::string shot;
  bool dissolve = false;
  bool crosses_gop = false;  // dissolve span crosses a GOP edge
};
inline std::vector<CutFrameEvent> cut_events_to_frames(
    const std::vector<CameraCut>& cuts, double fps, int frame_count,
    int gop_frames) {
  std::vector<CutFrameEvent> out;
  if (!(fps > 0.0) || frame_count <= 0) return out;
  std::vector<CameraCut> sorted = cuts;
  std::sort(sorted.begin(), sorted.end(),
            [](const CameraCut& a, const CameraCut& b) {
              return a.at_s < b.at_s;
            });
  for (const CameraCut& c : sorted) {
    CutFrameEvent e;
    e.frame = static_cast<int>(std::ceil(c.at_s * fps - 1e-9));
    e.frame = std::clamp(e.frame, 0, frame_count - 1);
    e.shot = c.shot;
    e.dissolve = c.transition == CutTransition::Dissolve &&
                 c.dissolve_s > 0.0;
    e.dissolve_end_frame =
        e.dissolve
            ? std::clamp(
                  static_cast<int>(std::ceil(
                      (c.at_s + c.dissolve_s) * fps - 1e-9)) - 1,
                  e.frame, frame_count - 1)
            : e.frame;
    if (gop_frames > 0 && e.dissolve)
      e.crosses_gop =
          (e.frame / gop_frames) != (e.dissolve_end_frame / gop_frames);
    out.push_back(e);
  }
  return out;
}

// Skeletal skinning preview: sample clip -> FK -> palette
// -> CPU skinning -> software-rasterizer triangles.
// Caller supplies bind-pose skin vertices + index triples;
// normals come from skinning. Named error on any stage.
struct SkinPreviewResult {
  std::string error;
  std::vector<render::SoftTriangle> triangles;
  std::vector<framework::SkinnedVertex> skinned;
  bool ok() const { return error.empty(); }
};
inline SkinPreviewResult build_skin_preview(
    const framework::Skeleton& skeleton, const framework::ChannelClip& clip,
    float time_s, const std::vector<framework::SkinVertex>& vertices,
    const std::vector<std::array<std::uint32_t, 3>>& indices,
    std::uint32_t material) {
  SkinPreviewResult out;
  std::vector<framework::JointPose> pose;
  if (auto st = framework::sample_channel_clip(skeleton, clip, time_s, &pose);
      !st) {
    out.error = "SKIN_SAMPLE_FAILED";
    return out;
  }
  std::vector<framework::AnimMat4> world, inv_bind, palette;
  if (auto st = framework::compute_world_matrices(skeleton, pose, &world);
      !st) {
    out.error = "SKIN_FK_FAILED";
    return out;
  }
  if (auto st = framework::compute_inverse_bind(skeleton, &inv_bind); !st) {
    out.error = "SKIN_INVERSE_BIND_FAILED";
    return out;
  }
  if (auto st = framework::build_skin_palette(world, inv_bind, &palette);
      !st) {
    out.error = "SKIN_PALETTE_FAILED";
    return out;
  }
  if (auto st = framework::skin_vertices_cpu(palette, vertices,
                                             /*strict_weights=*/true,
                                             &out.skinned);
      !st) {
    out.error = "SKIN_VERTICES_FAILED";
    return out;
  }
  for (const auto& tri : indices) {
    render::SoftTriangle t;
    for (int k = 0; k < 3; ++k) {
      if (tri[k] >= out.skinned.size()) {
        out.error = "SKIN_INDEX_OUT_OF_RANGE";
        out.triangles.clear();
        return out;
      }
      const auto& sv = out.skinned[tri[k]];
      t.v[k] = Vec3{sv.position.x, sv.position.y, sv.position.z};
      t.n[k] = Vec3{sv.normal.x, sv.normal.y, sv.normal.z};
      t.uv[k] = Vec2{0.0f, 0.0f};
    }
    t.material = material;
    t.cast_shadow = true;
    out.triangles.push_back(t);
  }
  return out;
}

// ============================ M11+ ===========================
// Beach-view anchor scene registration: promo composition
// as scene data (not just a render script), formal-asset
// gap list kept explicit, diamond panorama paused per
// owner direction 2026-12-25.
struct BeachAnchorScene {
  std::string name = "m11_beach_view_anchor";
  M8SunsetPreset preset;
  Vec3 camera_pos{0.0f, 1.7f, 14.0f};
  Vec3 camera_look{0.0f, 1.2f, -40.0f};
  float camera_fov_deg = 52.0f;
  int formal_assets = 0;
  bool diamond_panorama_paused = true;
  std::vector<std::string> formal_asset_gaps = {
      "sand: procedural grain shading, no scanned sand asset",
      "rocks: SDF procedural, no sculpted rock meshes",
      "ocean: Gerstner/analytic, no FFT or fluid sim asset",
      "clouds: volumetric density field, no cloud textures",
      "vegetation/props: none placed in anchor frame",
  };
  bool valid() const {
    return !name.empty() && preset.valid() && camera_fov_deg > 10.0f &&
           camera_fov_deg < 120.0f && formal_assets >= 0;
  }
};

inline std::string beach_anchor_to_json(const BeachAnchorScene& s) {
  std::string out = "{\"format\":\"wf-m11-beach-anchor\",\"version\":1,";
  char buf[1024];
  std::snprintf(buf, sizeof(buf),
                "\"name\":\"%s\",\"camera_pos\":[%.4f,%.4f,%.4f],"
                "\"camera_look\":[%.4f,%.4f,%.4f],\"camera_fov_deg\":%.3f,"
                "\"formal_assets\":%d,\"diamond_panorama_paused\":%s,",
                s.name.c_str(), s.camera_pos.x, s.camera_pos.y,
                s.camera_pos.z, s.camera_look.x, s.camera_look.y,
                s.camera_look.z, s.camera_fov_deg, s.formal_assets,
                s.diamond_panorama_paused ? "true" : "false");
  out += buf;
  out += "\"preset\":" + m8_preset_to_json(s.preset) + ",";
  out += "\"formal_asset_gaps\":[";
  for (std::size_t i = 0; i < s.formal_asset_gaps.size(); ++i) {
    if (i) out += ",";
    out += "\"" + s.formal_asset_gaps[i] + "\"";
  }
  out += "]}";
  return out;
}

struct BeachAnchorParse {
  std::string error;
  BeachAnchorScene scene;
  bool ok() const { return error.empty(); }
};
inline BeachAnchorParse beach_anchor_from_json(const std::string& json) {
  BeachAnchorParse out;
  if (json.find("\"wf-m11-beach-anchor\"") == std::string::npos) {
    out.error = "ANCHOR_BAD_FORMAT";
    return out;
  }
  std::size_t np = m9json::find_key(json, "name", 0);
  if (np == std::string::npos ||
      !m9json::read_string(json, np, out.scene.name)) {
    out.error = "ANCHOR_MISSING:name";
    return out;
  }
  auto get_vec3 = [&](const char* key, Vec3& v) {
    const std::size_t p = m9json::find_key(json, key, 0);
    if (p == std::string::npos) return false;
    const std::size_t open = json.find('[', p);
    if (open == std::string::npos) return false;
    double a = 0, b = 0, c = 0;
    std::size_t q = open + 1;
    if (!m9json::read_double(json, q, a)) return false;
    q = json.find(',', q);
    if (q == std::string::npos || !m9json::read_double(json, q + 1, b))
      return false;
    q = json.find(',', q + 1);
    if (q == std::string::npos || !m9json::read_double(json, q + 1, c))
      return false;
    v = Vec3{static_cast<float>(a), static_cast<float>(b),
             static_cast<float>(c)};
    return true;
  };
  if (!get_vec3("camera_pos", out.scene.camera_pos) ||
      !get_vec3("camera_look", out.scene.camera_look)) {
    out.error = "ANCHOR_MISSING:camera";
    return out;
  }
  double dv = 0.0;
  std::size_t fp = m9json::find_key(json, "camera_fov_deg", 0);
  if (fp == std::string::npos || !m9json::read_double(json, fp, dv)) {
    out.error = "ANCHOR_MISSING:camera_fov_deg";
    return out;
  }
  out.scene.camera_fov_deg = static_cast<float>(dv);
  std::int64_t iv = 0;
  std::size_t ap = m9json::find_key(json, "formal_assets", 0);
  if (ap == std::string::npos || !m9json::read_ll(json, ap, iv)) {
    out.error = "ANCHOR_MISSING:formal_assets";
    return out;
  }
  out.scene.formal_assets = static_cast<int>(iv);
  out.scene.diamond_panorama_paused =
      json.find("\"diamond_panorama_paused\":true") != std::string::npos;
  const std::size_t pp = json.find("\"preset\":");
  if (pp == std::string::npos) {
    out.error = "ANCHOR_MISSING:preset";
    return out;
  }
  std::string preset_json;
  const std::size_t brace = json.find('{', pp);
  if (brace == std::string::npos ||
      !m9json::object_slice(json, brace, preset_json)) {
    out.error = "ANCHOR_BAD_PRESET";
    return out;
  }
  const M8PresetParse preset = m8_preset_from_json(preset_json);
  if (!preset.ok()) {
    out.error = preset.error;
    return out;
  }
  out.scene.preset = preset.preset;
  // Gap list: count quoted strings inside the array.
  out.scene.formal_asset_gaps.clear();
  const std::size_t gp = json.find("\"formal_asset_gaps\":[");
  if (gp != std::string::npos) {
    std::size_t q = gp + 21;
    while (q < json.size() && json[q] != ']') {
      if (json[q] == '"') {
        std::string item;
        if (m9json::read_string(json, q, item)) {
          out.scene.formal_asset_gaps.push_back(item);
          q = json.find('"', q + 1);
          if (q == std::string::npos) break;
        }
      }
      ++q;
    }
  }
  if (!out.scene.valid()) out.error = "ANCHOR_INVALID_VALUES";
  return out;
}

// Catenary wire tube: replaces floating dashed wire
// segments (salt-flat census wire_segment x84) with a
// sagging tube mesh. Curve is a true cosh catenary fitted
// so midpoint sag matches sag_m exactly (bisection on the
// catenary parameter); tube rings follow the curve frame.
struct CatenaryWireStats {
  std::size_t triangles = 0;
  float chord_m = 0.0f;
  float arc_length_m = 0.0f;
  float midpoint_sag_m = 0.0f;  // below chord midpoint
};
inline CatenaryWireStats build_catenary_wire(
    Vec3 from, Vec3 to, float sag_m, float radius_m, int segments,
    int radial, std::uint32_t material,
    std::vector<render::SoftTriangle>& tris) {
  CatenaryWireStats st;
  const Vec3 chord = to - from;
  st.chord_m = chord.length();
  if (!(st.chord_m > 0.01f) || !(sag_m > 0.0f) || !(radius_m > 0.0f) ||
      segments < 2 || radial < 3)
    return st;
  const Vec3 axis = chord * (1.0f / st.chord_m);
  // Sag direction: world down projected off the axis.
  Vec3 down{0, -1, 0};
  Vec3 sag_dir = down - axis * down.dot(axis);
  if (sag_dir.length() < 1e-4f) sag_dir = Vec3{0, 0, -1};
  sag_dir = sag_dir.normalized();
  const Vec3 side = axis.cross(sag_dir).normalized();
  // Catenary y(u) = a*(cosh((u-0.5)*L/a) - cosh(L/(2a)))
  // in sag units; solve a so y(0.5) = -sag_m. As a->inf the
  // curve tends to the parabola with sag L^2/(8a).
  const float L = st.chord_m;
  auto sag_of_a = [&](double a) {
    return a * (std::cosh(L / (2.0 * a)) - 1.0);
  };
  double lo = 1e-3, hi = 1e7;
  for (int i = 0; i < 80; ++i) {
    const double mid = std::sqrt(lo * hi);
    if (sag_of_a(mid) > sag_m)
      lo = mid;
    else
      hi = mid;
  }
  const double a = std::sqrt(lo * hi);
  auto point_at = [&](float u) {
    const double x = (u - 0.5) * L;
    const double y = a * (std::cosh(x / a) - std::cosh(L / (2.0 * a)));
    return from + axis * (u * L) + sag_dir * static_cast<float>(-y);
  };
  // Rings along the curve.
  std::vector<std::vector<Vec3>> rings;
  std::vector<Vec3> centers;
  for (int i = 0; i <= segments; ++i) {
    const float u = static_cast<float>(i) / segments;
    const Vec3 c = point_at(u);
    centers.push_back(c);
    const float du = 0.001f;
    Vec3 tangent =
        (point_at(std::min(u + du, 1.0f)) -
         point_at(std::max(u - du, 0.0f)))
            .normalized();
    Vec3 n1 = side;
    Vec3 n2 = tangent.cross(n1).normalized();
    n1 = n2.cross(tangent).normalized();
    std::vector<Vec3> ring;
    for (int k = 0; k < radial; ++k) {
      const float th = 2.0f * 3.14159265f * k / radial;
      ring.push_back(c + (n1 * std::cos(th) + n2 * std::sin(th)) * radius_m);
    }
    rings.push_back(ring);
  }
  for (int i = 0; i < segments; ++i) {
    st.arc_length_m += (centers[i + 1] - centers[i]).length();
    for (int k = 0; k < radial; ++k) {
      const int k2 = (k + 1) % radial;
      const Vec3 quad[4] = {rings[i][k], rings[i][k2], rings[i + 1][k2],
                            rings[i + 1][k]};
      const int idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
      for (const auto& q : idx) {
        render::SoftTriangle t;
        for (int v = 0; v < 3; ++v) {
          t.v[v] = quad[q[v]];
          t.n[v] = (quad[q[v]] - centers[i + (q[v] >= 2 ? 1 : 0)])
                       .normalized();
          t.uv[v] = Vec2{0.0f, 0.0f};
        }
        t.material = material;
        t.cast_shadow = true;
        tris.push_back(t);
        ++st.triangles;
      }
    }
  }
  const Vec3 mid = point_at(0.5f);
  const Vec3 chord_mid = (from + to) * 0.5f;
  st.midpoint_sag_m = (mid - chord_mid).dot(sag_dir);
  return st;
}

}  // namespace wf::milestone
