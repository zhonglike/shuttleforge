#pragma once

// Shuttleforge M8/M9/M10+/M11+ advance, second cut
// (2026-12-25). Owner direction unchanged: do not stall
// on the M7 delivery gate; advance M8, M9, M10+, M11+.
// Builds on m8_m11_advance.h (first cut, efaefc8):
//  M8: cloud-shadow attenuation map projected from the
//      volumetric density field along the sun direction,
//      applied over the CSM software path (per-pixel
//      world reconstruction from view depth); Gerstner
//      displaced ocean surface mesh for the software
//      rasterizer.
//  M9: encode plan embedded into the real capture
//      manifest file format (tools/m9_capture_manifest.py
//      schema wf-m9-capture-manifest v1, extra top-level
//      "encode_plan" field), validated on load, resume
//      classified against the embedded plan; tampered
//      plan fields are named refusals.
//  M10+: skeletal track (animation_clip ChannelClip
//      sampling), camera cut track (hard cut / dissolve,
//      cut events), time-remap track (slow-motion curve);
//      deterministic frame snapshot hashes.
//  M11+: full-census instance JSON parsing (the
//      m11_render_instances.py output) into render
//      instances for both anchors, no subset.
// CPU software layer only. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE, M7 gate
// untouched. Formal scene assets still do not exist.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/animation_clip.h"
#include "weftforge/render/m8_m11_advance.h"

namespace wf::milestone {

// ============================ M8 ============================
// Cloud-shadow map: ground-plane grid of sun transmittance
// through the cloud column (cloud_sun_transmittance
// marched along the sun direction from each ground texel).
// This is the software-path counterpart of a CSM cascade
// texel: the rasterizer's own shadow map still handles
// geometry occlusion; this map multiplies direct sun by
// cloud attenuation. Approximation: single scattering,
// no penumbra blur beyond bilinear texel filtering.
struct CloudShadowMap {
  int res_x = 0;
  int res_z = 0;
  float min_x = 0.0f, min_z = 0.0f;
  float extent_x_m = 0.0f, extent_z_m = 0.0f;
  float ground_y = 0.0f;
  std::vector<float> transmittance;  // row-major z*x, 0..1
  float mean_transmittance = 1.0f;
  float min_transmittance = 1.0f;
  bool valid() const {
    return res_x > 1 && res_z > 1 &&
           transmittance.size() ==
               static_cast<std::size_t>(res_x * res_z);
  }
  // Bilinear sample; outside the map = unattenuated (1).
  float sample(float x, float z) const {
    if (!valid()) return 1.0f;
    const float u = (x - min_x) / extent_x_m * (res_x - 1);
    const float v = (z - min_z) / extent_z_m * (res_z - 1);
    if (u < 0.0f || v < 0.0f || u > res_x - 1 || v > res_z - 1)
      return 1.0f;
    const int x0 = std::min(static_cast<int>(u), res_x - 2);
    const int z0 = std::min(static_cast<int>(v), res_z - 2);
    const float fx = u - x0, fz = v - z0;
    auto at = [&](int ix, int iz) {
      return transmittance[static_cast<std::size_t>(iz * res_x + ix)];
    };
    const float a = at(x0, z0) + (at(x0 + 1, z0) - at(x0, z0)) * fx;
    const float b =
        at(x0, z0 + 1) + (at(x0 + 1, z0 + 1) - at(x0, z0 + 1)) * fx;
    return a + (b - a) * fz;
  }
};

inline CloudShadowMap build_cloud_shadow_map(const CloudParams& cloud,
                                             Vec3 sun_dir, float time_s,
                                             float center_x, float center_z,
                                             float extent_m, int res,
                                             float ground_y = 0.0f,
                                             int march_steps = 16) {
  CloudShadowMap map;
  if (!cloud.valid() || res < 2 || !(extent_m > 0.0f)) return map;
  map.res_x = map.res_z = res;
  map.extent_x_m = map.extent_z_m = extent_m;
  map.min_x = center_x - extent_m * 0.5f;
  map.min_z = center_z - extent_m * 0.5f;
  map.ground_y = ground_y;
  map.transmittance.resize(static_cast<std::size_t>(res * res));
  double sum = 0.0;
  float mn = 1.0f;
  for (int iz = 0; iz < res; ++iz)
    for (int ix = 0; ix < res; ++ix) {
      const float x = map.min_x + extent_m * ix / (res - 1);
      const float z = map.min_z + extent_m * iz / (res - 1);
      const float t = cloud_sun_transmittance(
          cloud, {x, ground_y, z}, sun_dir, time_s, march_steps);
      map.transmittance[static_cast<std::size_t>(iz * res + ix)] = t;
      sum += t;
      mn = std::min(mn, t);
    }
  map.mean_transmittance =
      static_cast<float>(sum / static_cast<double>(res * res));
  map.min_transmittance = mn;
  return map;
}

struct CloudShadowStats {
  std::uint64_t ground_pixels = 0;    // finite depth, in map
  std::uint64_t darkened_pixels = 0;  // attenuation < 0.98
  double mean_attenuation = 1.0;      // over ground pixels
  double mean_luminance_before = 0.0; // sRGB byte luminance
  double mean_luminance_after = 0.0;
};

// Apply cloud-shadow attenuation over a rendered image.
// World position per pixel is reconstructed from the
// renderer's forward view depth (vz) and camera basis,
// matching render_software's projection exactly. Only
// finite-depth pixels inside the map are touched; sky is
// untouched. Attenuation is applied in sRGB byte space
// with a floor so ambient light is not fully removed:
// factor = floor + (1-floor) * transmittance^strength.
inline CloudShadowStats apply_cloud_shadow(render::SoftImage& img,
                                           const render::SoftCamera& cam,
                                           const CloudShadowMap& map,
                                           float strength = 1.0f,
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
      if (!std::isfinite(vz)) continue;  // sky
      const float ndc_x =
          (2.0f * (x + 0.5f) / img.width - 1.0f) * aspect;
      const float ndc_y = 1.0f - 2.0f * (y + 0.5f) / img.height;
      const Vec3 world = cam.pos + fwd * vz +
                         right * (ndc_x * tan_half * vz) +
                         up * (ndc_y * tan_half * vz);
      const float t = map.sample(world.x, world.z);
      // sample()==1 also means outside map; distinguish by
      // bounds so stats only count covered ground.
      if (world.x < map.min_x || world.z < map.min_z ||
          world.x > map.min_x + map.extent_x_m ||
          world.z > map.min_z + map.extent_z_m)
        continue;
      const float att = ambient_floor +
                        (1.0f - ambient_floor) *
                            std::pow(std::clamp(t, 0.0f, 1.0f), strength);
      std::uint8_t* px = &img.rgb[i * 3];
      const double lb = 0.2126 * px[0] + 0.7152 * px[1] + 0.0722 * px[2];
      for (int c = 0; c < 3; ++c)
        px[c] = static_cast<std::uint8_t>(
            std::clamp(px[c] * att + 0.5f, 0.0f, 255.0f));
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

// Gerstner displaced ocean surface mesh for the software
// rasterizer: grid vertices displaced by OceanSpectrum
// sampling (horizontal pinch included), analytic normals.
inline std::size_t build_ocean_mesh(const OceanSpectrum& ocean,
                                    float center_x, float center_z,
                                    float extent_m, int cells,
                                    float time_s, std::uint32_t material,
                                    std::vector<render::SoftTriangle>& tris) {
  if (!ocean.valid() || cells < 1 || !(extent_m > 0.0f)) return 0;
  const int verts = cells + 1;
  std::vector<Vec3> pos(static_cast<std::size_t>(verts * verts));
  std::vector<Vec3> nrm(static_cast<std::size_t>(verts * verts));
  for (int iz = 0; iz < verts; ++iz)
    for (int ix = 0; ix < verts; ++ix) {
      const float x = center_x - extent_m * 0.5f +
                      extent_m * ix / cells;
      const float z = center_z - extent_m * 0.5f +
                      extent_m * iz / cells;
      const OceanSample s = ocean.sample(x, z, time_s);
      pos[static_cast<std::size_t>(iz * verts + ix)] = s.displaced;
      nrm[static_cast<std::size_t>(iz * verts + ix)] = s.normal;
    }
  std::size_t added = 0;
  for (int iz = 0; iz < cells; ++iz)
    for (int ix = 0; ix < cells; ++ix) {
      const int a = iz * verts + ix, b = a + 1, c = a + verts, d = c + 1;
      const int quad[2][3] = {{a, c, b}, {b, c, d}};
      for (const auto& q : quad) {
        render::SoftTriangle t;
        for (int k = 0; k < 3; ++k) {
          t.v[k] = pos[static_cast<std::size_t>(q[k])];
          t.n[k] = nrm[static_cast<std::size_t>(q[k])];
        }
        t.uv[0] = {0, 0};
        t.uv[1] = {0, 1};
        t.uv[2] = {1, 0};
        t.material = material;
        t.cast_shadow = false;
        tris.push_back(t);
        ++added;
      }
    }
  return added;
}

// ============================ M9 ============================
// Encode plan embedded in the capture manifest file.
// Manifest schema (tools/m9_capture_manifest.py):
//   {"format":"wf-m9-capture-manifest","version":1,
//    "fps":24.0,"frame_count":N,
//    "frames":[{"index":i,"time_s":t,"size":s,
//               "sha256":"..."}...],
//    "encode_plan":{...this section...}}
// The Python tool validates the same encode_plan schema
// and its digest sidecar covers the whole manifest, so a
// plan edited after save breaks the sidecar digest; the
// plan's own plan_digest additionally binds plan fields
// together when the manifest is handled without sidecar.
inline std::string hex64(std::uint64_t v) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(v));
  return buf;
}
inline bool parse_hex64(const std::string& s, std::uint64_t& out) {
  if (s.size() != 16) return false;
  out = 0;
  for (char c : s) {
    out <<= 4;
    if (c >= '0' && c <= '9') out |= static_cast<std::uint64_t>(c - '0');
    else if (c >= 'a' && c <= 'f')
      out |= static_cast<std::uint64_t>(c - 'a' + 10);
    else if (c >= 'A' && c <= 'F')
      out |= static_cast<std::uint64_t>(c - 'A' + 10);
    else return false;
  }
  return true;
}
// Canonical plan digest over every field that must not
// drift: gop, fps(milli), counts, per-frame kind/gop/
// bits/chain, audio packet count, total bits.
inline std::uint64_t encode_plan_digest(const EncodePlan& plan,
                                        int gop_frames, double fps) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&](std::uint64_t v) { h = hash_mix64(h ^ v); };
  mix(static_cast<std::uint64_t>(gop_frames));
  mix(static_cast<std::uint64_t>(std::llround(fps * 1000.0)));
  mix(plan.frames.size());
  mix(static_cast<std::uint64_t>(plan.total_video_bits));
  mix(plan.audio_packets.size());
  for (const auto& f : plan.frames) {
    mix(static_cast<std::uint64_t>(f.index));
    mix(static_cast<std::uint64_t>(f.kind));
    mix(static_cast<std::uint64_t>(f.gop_index));
    mix(static_cast<std::uint64_t>(f.bits_budget));
    mix(f.hash_chain);
  }
  return h;
}

inline std::string encode_plan_to_json(const EncodePlan& plan,
                                       int gop_frames, double fps) {
  std::string s = "{\"format\":\"wf-m9-encode-plan\",\"version\":1";
  char buf[256];
  std::snprintf(buf, sizeof(buf),
                ",\"gop_frames\":%d,\"fps\":%.3f,\"frame_count\":%zu,"
                "\"total_video_bits\":%lld,\"audio_packets\":%zu,"
                "\"plan_digest\":\"%s\",\"frames\":[",
                gop_frames, fps, plan.frames.size(),
                static_cast<long long>(plan.total_video_bits),
                plan.audio_packets.size(),
                hex64(encode_plan_digest(plan, gop_frames, fps)).c_str());
  s += buf;
  for (std::size_t i = 0; i < plan.frames.size(); ++i) {
    const PlannedFrame& f = plan.frames[i];
    std::snprintf(buf, sizeof(buf),
                  "%s{\"index\":%d,\"kind\":\"%c\",\"gop\":%d,"
                  "\"bits\":%lld,\"chain\":\"%s\"}",
                  i ? "," : "", f.index,
                  f.kind == FrameKind::I ? 'I'
                                         : (f.kind == FrameKind::P ? 'P' : 'B'),
                  f.gop_index, static_cast<long long>(f.bits_budget),
                  hex64(f.hash_chain).c_str());
    s += buf;
  }
  s += "]}";
  return s;
}

// Minimal JSON field extraction for the manifest/plan
// schemas above (numbers, strings, flat frame objects).
// Not a general JSON parser; structural surprises are
// named refusals, never silent defaults.
namespace m9json {
inline std::size_t find_key(const std::string& s, const std::string& key,
                            std::size_t from = 0) {
  const std::string pat = "\"" + key + "\"";
  std::size_t p = s.find(pat, from);
  if (p == std::string::npos) return p;
  p = s.find(':', p + pat.size());
  if (p == std::string::npos) return p;
  ++p;
  while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\n'))
    ++p;
  return p;
}
inline bool read_ll(const std::string& s, std::size_t p,
                    std::int64_t& out) {
  if (p >= s.size()) return false;
  char* end = nullptr;
  out = std::strtoll(s.c_str() + p, &end, 10);
  return end != s.c_str() + p;
}
inline bool read_double(const std::string& s, std::size_t p, double& out) {
  if (p >= s.size()) return false;
  char* end = nullptr;
  out = std::strtod(s.c_str() + p, &end);
  return end != s.c_str() + p;
}
inline bool read_string(const std::string& s, std::size_t p,
                        std::string& out) {
  if (p >= s.size() || s[p] != '"') return false;
  const std::size_t e = s.find('"', p + 1);
  if (e == std::string::npos) return false;
  out = s.substr(p + 1, e - p - 1);
  return true;
}
// Matching-brace slice starting at s[p]=='{'.
inline bool object_slice(const std::string& s, std::size_t p,
                         std::string& out, std::size_t* end_out = nullptr) {
  if (p >= s.size() || s[p] != '{') return false;
  int depth = 0;
  bool in_str = false;
  for (std::size_t i = p; i < s.size(); ++i) {
    const char c = s[i];
    if (in_str) {
      if (c == '"') in_str = false;
      continue;
    }
    if (c == '"') in_str = true;
    else if (c == '{') ++depth;
    else if (c == '}' && --depth == 0) {
      out = s.substr(p, i - p + 1);
      if (end_out) *end_out = i + 1;
      return true;
    }
  }
  return false;
}
}  // namespace m9json

struct ManifestPlanCheck {
  std::string error;  // named, empty = ok
  EncodePlan plan;    // reconstructed embedded plan
  int gop_frames = 0;
  double fps = 0.0;
  int manifest_frame_count = -1;
  bool ok() const { return error.empty(); }
};

// Parse + validate the encode_plan embedded in manifest
// JSON text. Named refusals: MANIFEST_BAD_FORMAT,
// MANIFEST_FRAME_COUNT_MISSING, PLAN_MISSING,
// PLAN_BAD_FORMAT, PLAN_FRAME_COUNT_MISMATCH,
// PLAN_STRUCTURE_INVALID (kind/gop/index inconsistency),
// PLAN_BITS_MISMATCH, PLAN_DIGEST_MISMATCH (tampered).
inline ManifestPlanCheck parse_manifest_encode_plan(
    const std::string& manifest_json) {
  using namespace m9json;
  ManifestPlanCheck out;
  std::string format;
  if (!read_string(manifest_json, find_key(manifest_json, "format"),
                   format) ||
      format != "wf-m9-capture-manifest") {
    out.error = "MANIFEST_BAD_FORMAT";
    return out;
  }
  std::int64_t mfc = -1;
  if (!read_ll(manifest_json, find_key(manifest_json, "frame_count"),
               mfc) ||
      mfc < 0) {
    out.error = "MANIFEST_FRAME_COUNT_MISSING";
    return out;
  }
  out.manifest_frame_count = static_cast<int>(mfc);
  const std::size_t plan_at = find_key(manifest_json, "encode_plan");
  std::string plan_json;
  if (plan_at == std::string::npos ||
      !object_slice(manifest_json, plan_at, plan_json)) {
    out.error = "PLAN_MISSING";
    return out;
  }
  std::string pformat;
  std::int64_t version = 0, gop = 0, pfc = -1, total_bits = 0, audio = 0;
  double fps = 0.0;
  std::string digest_hex;
  if (!read_string(plan_json, find_key(plan_json, "format"), pformat) ||
      pformat != "wf-m9-encode-plan" ||
      !read_ll(plan_json, find_key(plan_json, "version"), version) ||
      version != 1 ||
      !read_ll(plan_json, find_key(plan_json, "gop_frames"), gop) ||
      gop <= 0 ||
      !read_double(plan_json, find_key(plan_json, "fps"), fps) ||
      !(fps > 0.0) ||
      !read_ll(plan_json, find_key(plan_json, "frame_count"), pfc) ||
      !read_ll(plan_json, find_key(plan_json, "total_video_bits"),
               total_bits) ||
      !read_ll(plan_json, find_key(plan_json, "audio_packets"), audio) ||
      audio < 0 ||
      !read_string(plan_json, find_key(plan_json, "plan_digest"),
                   digest_hex)) {
    out.error = "PLAN_BAD_FORMAT";
    return out;
  }
  out.gop_frames = static_cast<int>(gop);
  out.fps = fps;
  if (pfc != mfc) {
    out.error = "PLAN_FRAME_COUNT_MISMATCH";
    return out;
  }
  // Per-frame objects inside "frames":[...]. Frame objects
  // are the only nested objects in the plan schema.
  const std::size_t frames_at = find_key(plan_json, "frames");
  if (frames_at == std::string::npos || plan_json[frames_at] != '[') {
    out.error = "PLAN_BAD_FORMAT";
    return out;
  }
  std::int64_t bits_sum = 0;
  std::size_t cursor = frames_at;
  for (std::int64_t expect = 0; expect < pfc; ++expect) {
    const std::size_t obj_at = plan_json.find('{', cursor);
    std::string obj;
    std::size_t obj_end = 0;
    if (obj_at == std::string::npos ||
        !object_slice(plan_json, obj_at, obj, &obj_end)) {
      out.error = "PLAN_STRUCTURE_INVALID";
      return out;
    }
    cursor = obj_end;
    std::int64_t index = -1, g = -1, bits = 0;
    std::string kind, chain_hex;
    std::uint64_t chain = 0;
    if (!read_ll(obj, find_key(obj, "index"), index) ||
        !read_string(obj, find_key(obj, "kind"), kind) ||
        !read_ll(obj, find_key(obj, "gop"), g) ||
        !read_ll(obj, find_key(obj, "bits"), bits) ||
        !read_string(obj, find_key(obj, "chain"), chain_hex) ||
        !parse_hex64(chain_hex, chain)) {
      out.error = "PLAN_STRUCTURE_INVALID";
      return out;
    }
    FrameKind fk;
    if (kind == "I") fk = FrameKind::I;
    else if (kind == "P") fk = FrameKind::P;
    else if (kind == "B") fk = FrameKind::B;
    else {
      out.error = "PLAN_STRUCTURE_INVALID";
      return out;
    }
    // Structure must match the planner's own rules: index
    // sequence, gop = index/gop_frames, I exactly at GOP
    // boundaries, P every 4th non-I frame.
    const FrameKind want_kind =
        (index % gop == 0) ? FrameKind::I
                           : (index % 4 == 0 ? FrameKind::P : FrameKind::B);
    if (index != expect || g != index / gop || fk != want_kind ||
        bits < 0) {
      out.error = "PLAN_STRUCTURE_INVALID";
      return out;
    }
    PlannedFrame f;
    f.index = static_cast<int>(index);
    f.pts_s = fps > 0.0 ? index / fps : 0.0;
    f.kind = fk;
    f.gop_index = static_cast<int>(g);
    f.bits_budget = bits;
    f.hash_chain = chain;
    bits_sum += bits;
    out.plan.frames.push_back(f);
  }
  if (bits_sum != total_bits) {
    out.error = "PLAN_BITS_MISMATCH";
    return out;
  }
  out.plan.total_video_bits = total_bits;
  out.plan.duration_s = fps > 0.0 ? pfc / fps : 0.0;
  out.plan.audio_packets.resize(static_cast<std::size_t>(audio));
  std::uint64_t want_digest = 0;
  if (!parse_hex64(digest_hex, want_digest) ||
      encode_plan_digest(out.plan, out.gop_frames, fps) != want_digest) {
    out.error = "PLAN_DIGEST_MISMATCH";
    return out;
  }
  return out;
}

// Embed a plan into manifest JSON text: inserts the
// "encode_plan" field before the manifest object's final
// closing brace. Refuses (empty return) when the text is
// not a manifest object or already carries a plan.
inline std::string embed_encode_plan(const std::string& manifest_json,
                                     const EncodePlan& plan,
                                     int gop_frames, double fps) {
  if (manifest_json.find("\"encode_plan\"") != std::string::npos)
    return "";
  const std::size_t close = manifest_json.rfind('}');
  if (close == std::string::npos) return "";
  std::string out = manifest_json.substr(0, close);
  if (!out.empty() && out.back() != '{') out += ",";
  out += "\"encode_plan\":";
  out += encode_plan_to_json(plan, gop_frames, fps);
  out += "}";
  return out;
}

struct ManifestResumeCheck {
  std::string error;
  std::vector<int> encoded_verified;  // kept, untouched GOPs
  std::vector<int> missing;
  std::vector<int> corrupt;
  std::vector<int> frames_to_encode;  // GOP-expanded
  bool encode_ready = false;          // nothing to (re)encode
  bool ok() const { return error.empty(); }
};
// Resume classification against the embedded plan:
// verified/corrupt come from manifest frame hashing
// (resume_plan in the Python tool); missing is derived
// as neither verified nor corrupt. Any hole expands to
// its whole GOP via resume_encode.
inline ManifestResumeCheck manifest_resume_check(
    const std::string& manifest_json, const std::set<int>& verified,
    const std::set<int>& corrupt) {
  ManifestResumeCheck out;
  const ManifestPlanCheck check = parse_manifest_encode_plan(manifest_json);
  if (!check.ok()) {
    out.error = check.error;
    return out;
  }
  const ResumeEncodePlan resume =
      resume_encode(check.plan, verified, corrupt);
  if (resume.error != M9Error::None) {
    out.error = "RESUME_OUT_OF_RANGE";
    return out;
  }
  out.frames_to_encode = resume.frames_to_encode;
  out.encode_ready = resume.complete;
  const std::set<int> redo(resume.frames_to_encode.begin(),
                           resume.frames_to_encode.end());
  for (int i = 0; i < check.manifest_frame_count; ++i) {
    if (corrupt.count(i)) out.corrupt.push_back(i);
    else if (verified.count(i) == 0) out.missing.push_back(i);
    else if (redo.count(i) == 0) out.encoded_verified.push_back(i);
  }
  return out;
}

// ============================ M10+ ============================
// Skeletal track: ChannelClip sampling (animation_clip)
// placed on the sequencer timeline with fade weight.
// Overlapping skeletal clips blend by normalized weight
// via blend_masked; a lone clip fading in blends from
// bind pose so weight is meaningful at clip edges.
struct SkeletalClip {
  std::string name;
  framework::Skeleton skeleton;
  framework::ChannelClip clip;
  double start_s = 0.0;
  double end_s = 0.0;
  double fade_in_s = 0.0;
  double fade_out_s = 0.0;
  double time_offset_s = 0.0;  // clip-local time at start_s
  double weight_at(double t) const {
    if (t < start_s || t > end_s) return 0.0;
    double w = 1.0;
    if (fade_in_s > 0.0) w = std::min(w, (t - start_s) / fade_in_s);
    if (fade_out_s > 0.0) w = std::min(w, (end_s - t) / fade_out_s);
    const double u = std::clamp(w, 0.0, 1.0);
    return u * u * (3.0 - 2.0 * u);
  }
};

// Camera cut track: named shots switched at cut times.
// Hard cut = instant; Dissolve = linear blend over
// dissolve_s after the cut. Cut events fire exactly once
// when the playhead crosses (prev_t, t].
struct CameraShot {
  std::string name;
  Vec3 pos{0, 1.7f, 6};
  Vec3 look{0, 1.2f, 0};
  float fov_deg = 52.0f;
};
enum class CutTransition : std::uint8_t { Hard, Dissolve };
struct CameraCut {
  double at_s = 0.0;
  std::string shot;  // shot active from at_s
  CutTransition transition = CutTransition::Hard;
  double dissolve_s = 0.0;
};

// Time-remap track: timeline seconds -> source seconds,
// piecewise linear. Slow motion = slope < 1 segments.
// Both axes must be strictly increasing (named refusal
// via valid()==false; evaluate falls back to identity
// only when no keys are authored).
struct TimeRemap {
  std::vector<std::pair<double, double>> keys;  // (timeline, source)
  bool valid() const {
    for (std::size_t i = 1; i < keys.size(); ++i)
      if (!(keys[i].first > keys[i - 1].first) ||
          !(keys[i].second > keys[i - 1].second))
        return false;
    return true;
  }
  double map(double timeline_t) const {
    if (keys.empty() || !valid()) return timeline_t;
    if (timeline_t <= keys.front().first) {
      // Extrapolate with first segment slope (or identity).
      if (keys.size() < 2) return keys.front().second;
      const double slope = (keys[1].second - keys[0].second) /
                           (keys[1].first - keys[0].first);
      return keys.front().second + (timeline_t - keys.front().first) * slope;
    }
    for (std::size_t i = 0; i + 1 < keys.size(); ++i) {
      if (timeline_t <= keys[i + 1].first) {
        const double u = (timeline_t - keys[i].first) /
                         (keys[i + 1].first - keys[i].first);
        return keys[i].second + (keys[i + 1].second - keys[i].second) * u;
      }
    }
    const std::size_t n = keys.size();
    const double slope =
        n < 2 ? 1.0
              : (keys[n - 1].second - keys[n - 2].second) /
                    (keys[n - 1].first - keys[n - 2].first);
    return keys.back().second + (timeline_t - keys.back().first) * slope;
  }
  // Local playback rate (source sec per timeline sec).
  double rate_at(double timeline_t) const {
    if (keys.size() < 2 || !valid()) return 1.0;
    for (std::size_t i = 0; i + 1 < keys.size(); ++i)
      if (timeline_t < keys[i + 1].first)
        return (keys[i + 1].second - keys[i].second) /
               (keys[i + 1].first - keys[i].first);
    const std::size_t n = keys.size();
    return (keys[n - 1].second - keys[n - 2].second) /
           (keys[n - 1].first - keys[n - 2].first);
  }
};

struct Seq2Snapshot {
  double timeline_t = 0.0;
  double source_t = 0.0;   // after time remap
  double playback_rate = 1.0;
  SeqSnapshot base;        // first-cut tracks at source_t
  // Skeletal pose (local TRS), empty when no skeletal clip
  // covers source_t. Skeleton identity = first covering
  // clip's skeleton (all skeletal clips must share joint
  // count to blend; mismatched clips are skipped, named
  // in skeletal_error).
  std::vector<framework::JointPose> pose;
  std::string skeletal_clip;   // dominant clip name
  std::string skeletal_error;  // named, empty = ok
  // Camera cut state (timeline domain).
  std::string active_shot;
  std::string dissolve_from;   // empty unless dissolving
  float dissolve_alpha = 1.0f; // 1 = fully on active_shot
  std::vector<std::string> cut_events_fired;  // shot names
  Vec3 camera_pos{};
  Vec3 camera_look{};
  float camera_fov_deg = 52.0f;
  std::uint64_t hash = 0;
};

struct Sequencer2 {
  Sequencer base;
  std::vector<SkeletalClip> skeletal;
  std::vector<CameraShot> shots;
  std::vector<CameraCut> cuts;  // sorted by at_s on use
  TimeRemap remap;

  const CameraShot* find_shot(const std::string& name) const {
    for (const auto& s : shots)
      if (s.name == name) return &s;
    return nullptr;
  }

  Seq2Snapshot evaluate(double timeline_t, double prev_timeline_t) const {
    Seq2Snapshot out;
    out.timeline_t = timeline_t;
    out.source_t = remap.map(timeline_t);
    out.playback_rate = remap.rate_at(timeline_t);
    const double prev_source = remap.map(prev_timeline_t);
    out.base = base.evaluate(out.source_t, prev_source);

    // --- skeletal track (source domain) ---
    struct Covering {
      const SkeletalClip* clip;
      double weight;
      std::vector<framework::JointPose> pose;
    };
    std::vector<Covering> covering;
    for (const auto& sc : skeletal) {
      const double w = sc.weight_at(out.source_t);
      if (w <= 0.0) continue;
      std::vector<framework::JointPose> pose;
      const float local = static_cast<float>(out.source_t - sc.start_s +
                                             sc.time_offset_s);
      if (auto st = framework::sample_channel_clip(sc.skeleton, sc.clip,
                                                   local, &pose);
          !st) {
        out.skeletal_error = "SKELETAL_SAMPLE_FAILED:" + sc.name;
        continue;
      }
      covering.push_back({&sc, w, std::move(pose)});
    }
    if (!covering.empty()) {
      const std::size_t joints = covering[0].pose.size();
      double wsum = 0.0;
      for (const auto& c : covering) {
        if (c.pose.size() != joints) {
          out.skeletal_error =
              "SKELETAL_JOINT_MISMATCH:" + c.clip->name;
          continue;
        }
        wsum += c.weight;
      }
      // Start from bind pose of the dominant clip so a lone
      // fading clip blends in from bind; weights normalize
      // against max(1, wsum) for the same reason.
      const Covering* dominant = &covering[0];
      for (const auto& c : covering)
        if (c.weight > dominant->weight) dominant = &c;
      out.skeletal_clip = dominant->clip->name;
      // Weighted pose mix via cumulative-weight sequential
      // blending: step_i = w_i / (w_0+...+w_i) yields the
      // exact normalized weighted average for translation/
      // scale and a stable slerp chain for rotation. Bind
      // pose participates with weight max(0, 1-wsum) so a
      // lone fading clip blends in from bind.
      std::vector<std::pair<const std::vector<framework::JointPose>*,
                            double>>
          layers;
      const std::vector<framework::JointPose> bind =
          dominant->clip->skeleton.bind_pose;
      if (wsum < 1.0) layers.push_back({&bind, 1.0 - wsum});
      for (const auto& c : covering)
        if (c.pose.size() == joints) layers.push_back({&c.pose, c.weight});
      std::vector<framework::JointPose> acc = *layers[0].first;
      double cumulative = layers[0].second;
      for (std::size_t i = 1; i < layers.size(); ++i) {
        cumulative += layers[i].second;
        const double step =
            cumulative > 0.0 ? layers[i].second / cumulative : 0.0;
        std::vector<framework::JointPose> blended;
        if (auto st = framework::blend_masked(
                acc, *layers[i].first,
                static_cast<float>(std::clamp(step, 0.0, 1.0)), {},
                &blended);
            st)
          acc = std::move(blended);
      }
      out.pose = std::move(acc);
    }

    // --- camera cut track (timeline domain) ---
    std::vector<CameraCut> sorted = cuts;
    std::sort(sorted.begin(), sorted.end(),
              [](const CameraCut& a, const CameraCut& b) {
                return a.at_s < b.at_s;
              });
    const CameraCut* active_cut = nullptr;
    const CameraCut* prev_cut = nullptr;
    for (const auto& cut : sorted) {
      if (cut.at_s > prev_timeline_t && cut.at_s <= timeline_t)
        out.cut_events_fired.push_back(cut.shot);
      if (cut.at_s <= timeline_t) {
        prev_cut = active_cut;
        active_cut = &cut;
      }
    }
    if (active_cut != nullptr) {
      out.active_shot = active_cut->shot;
      const CameraShot* shot = find_shot(active_cut->shot);
      const CameraShot* from =
          prev_cut ? find_shot(prev_cut->shot) : nullptr;
      float alpha = 1.0f;
      if (active_cut->transition == CutTransition::Dissolve &&
          active_cut->dissolve_s > 0.0 && from != nullptr) {
        alpha = static_cast<float>(std::clamp(
            (timeline_t - active_cut->at_s) / active_cut->dissolve_s,
            0.0, 1.0));
        if (alpha < 1.0f) out.dissolve_from = prev_cut->shot;
      }
      out.dissolve_alpha = alpha;
      if (shot != nullptr) {
        if (from != nullptr && alpha < 1.0f) {
          auto lp3 = [](Vec3 a, Vec3 b, float u) {
            return Vec3{a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u,
                        a.z + (b.z - a.z) * u};
          };
          out.camera_pos = lp3(from->pos, shot->pos, alpha);
          out.camera_look = lp3(from->look, shot->look, alpha);
          out.camera_fov_deg =
              from->fov_deg + (shot->fov_deg - from->fov_deg) * alpha;
        } else {
          out.camera_pos = shot->pos;
          out.camera_look = shot->look;
          out.camera_fov_deg = shot->fov_deg;
        }
      } else {
        out.skeletal_error = out.skeletal_error.empty()
                                 ? "CAMERA_SHOT_MISSING:" + active_cut->shot
                                 : out.skeletal_error;
        out.camera_pos = out.base.camera_pos;
        out.camera_look = out.base.camera_look;
        out.camera_fov_deg = out.base.camera_fov_deg;
      }
    } else {
      // No cut yet: first-cut camera track drives.
      out.camera_pos = out.base.camera_pos;
      out.camera_look = out.base.camera_look;
      out.camera_fov_deg = out.base.camera_fov_deg;
    }

    // --- deterministic hash over quantized state ---
    std::uint64_t h = out.base.hash;
    auto mixf = [&](float f) {
      const std::int64_t q =
          static_cast<std::int64_t>(std::llround(f * 10000.0f));
      h = hash_mix64(h ^ static_cast<std::uint64_t>(q));
    };
    mixf(static_cast<float>(out.source_t));
    mixf(out.camera_pos.x);
    mixf(out.camera_pos.y);
    mixf(out.camera_pos.z);
    mixf(out.camera_look.x);
    mixf(out.camera_look.y);
    mixf(out.camera_look.z);
    mixf(out.camera_fov_deg);
    mixf(out.dissolve_alpha);
    h = fnv1a64(reinterpret_cast<const std::uint8_t*>(out.active_shot.data()),
                out.active_shot.size(), h);
    for (const auto& j : out.pose) {
      mixf(j.translation.x);
      mixf(j.translation.y);
      mixf(j.translation.z);
      mixf(j.rotation.x);
      mixf(j.rotation.y);
      mixf(j.rotation.z);
      mixf(j.rotation.w);
      mixf(j.scale.x);
      mixf(j.scale.y);
      mixf(j.scale.z);
    }
    out.hash = h;
    return out;
  }

  std::vector<Seq2Snapshot> frame_snapshots(double fps,
                                            double duration_s) const {
    std::vector<Seq2Snapshot> out;
    if (!(fps > 0.0) || !(duration_s > 0.0)) return out;
    const int n = static_cast<int>(std::llround(fps * duration_s));
    double prev = -1.0 / fps;
    for (int i = 0; i < n; ++i) {
      const double t = i / fps;
      out.push_back(evaluate(t, prev));
      prev = t;
    }
    return out;
  }
};

// ============================ M11+ ============================
// Parse the full-census instance JSON emitted by
// tools/m11_render_instances.py (format
// wf-m11-render-instances). Extracts per-scene entity
// inputs + camera anchors; geometry/gap fields are
// recomputed by build_render_instances, counts cross-
// checked against instance_count when present.
struct SceneCensus {
  std::string error;  // named, empty = ok
  std::vector<SceneEntityInput> entities;
  struct Anchor {
    std::string name;
    Vec3 pos{};
    Vec3 look{};
    float fov_deg = 52.0f;
  };
  std::vector<Anchor> anchors;
  int declared_instance_count = -1;
  std::map<std::string, int> kind_counts;
  bool ok() const { return error.empty(); }
};

namespace m11json {
inline bool read_vec3(const std::string& obj, const std::string& key,
                      Vec3& out) {
  using namespace m9json;
  std::size_t p = find_key(obj, key);
  if (p == std::string::npos || obj[p] != '[') return false;
  double v[3];
  ++p;
  for (int i = 0; i < 3; ++i) {
    if (!read_double(obj, p, v[i])) return false;
    p = obj.find(i < 2 ? ',' : ']', p);
    if (p == std::string::npos) return false;
    ++p;
  }
  out = {static_cast<float>(v[0]), static_cast<float>(v[1]),
         static_cast<float>(v[2])};
  return true;
}
}  // namespace m11json

// scene_index selects scenes[scene_index] by order in the
// file (0 = saltflat, 1 = diamond beach in current data).
inline SceneCensus parse_instance_census(const std::string& json,
                                         std::size_t scene_index) {
  using namespace m9json;
  SceneCensus out;
  std::string format;
  if (!read_string(json, find_key(json, "format"), format) ||
      format != "wf-m11-render-instances") {
    out.error = "CENSUS_BAD_FORMAT";
    return out;
  }
  const std::size_t scenes_at = find_key(json, "scenes");
  if (scenes_at == std::string::npos || json[scenes_at] != '[') {
    out.error = "CENSUS_NO_SCENES";
    return out;
  }
  // Walk scene objects (brace depth 1 inside the array).
  std::size_t cursor = scenes_at;
  std::string scene;
  for (std::size_t i = 0;; ++i) {
    const std::size_t obj_at = json.find('{', cursor);
    if (obj_at == std::string::npos) {
      out.error = "CENSUS_SCENE_MISSING";
      return out;
    }
    std::size_t obj_end = 0;
    if (!object_slice(json, obj_at, scene, &obj_end)) {
      out.error = "CENSUS_SCENE_MISSING";
      return out;
    }
    cursor = obj_end;
    if (i == scene_index) break;
  }
  std::int64_t declared = -1;
  if (read_ll(scene, find_key(scene, "instance_count"), declared))
    out.declared_instance_count = static_cast<int>(declared);
  // Camera anchors.
  const std::size_t cams_at = find_key(scene, "cameras");
  if (cams_at != std::string::npos && scene[cams_at] == '[') {
    std::size_t c = cams_at;
    while (true) {
      const std::size_t obj_at = scene.find('{', c);
      const std::size_t arr_end = scene.find(']', c);
      if (obj_at == std::string::npos || obj_at > arr_end) break;
      std::string obj;
      std::size_t obj_end = 0;
      if (!object_slice(scene, obj_at, obj, &obj_end)) break;
      c = obj_end;
      SceneCensus::Anchor anchor;
      double fov = 52.0;
      if (!read_string(obj, find_key(obj, "name"), anchor.name) ||
          !m11json::read_vec3(obj, "pos", anchor.pos) ||
          !m11json::read_vec3(obj, "look_at", anchor.look)) {
        out.error = "CENSUS_BAD_CAMERA";
        return out;
      }
      if (read_double(obj, find_key(obj, "fov_deg"), fov))
        anchor.fov_deg = static_cast<float>(fov);
      out.anchors.push_back(anchor);
    }
  }
  // Instances: flat objects in the "instances" array.
  const std::size_t inst_at = find_key(scene, "instances");
  if (inst_at == std::string::npos || scene[inst_at] != '[') {
    out.error = "CENSUS_NO_INSTANCES";
    return out;
  }
  std::size_t c = inst_at;
  while (true) {
    const std::size_t obj_at = scene.find('{', c);
    // Array ends at the matching ']' at depth 0; instance
    // objects contain no nested arrays except vec3 fields,
    // so scan for "]" only after at least one object or
    // when the next non-space char is ']'.
    std::size_t probe = c + 1;
    while (probe < scene.size() &&
           (scene[probe] == ' ' || scene[probe] == ',' ||
            scene[probe] == '\n' || scene[probe] == '\t'))
      ++probe;
    if (probe >= scene.size() || scene[probe] == ']') break;
    if (obj_at == std::string::npos) break;
    std::string obj;
    std::size_t obj_end = 0;
    if (!object_slice(scene, obj_at, obj, &obj_end)) {
      out.error = "CENSUS_BAD_INSTANCE";
      return out;
    }
    c = obj_end;
    SceneEntityInput e;
    double rot = 0.0;
    if (!read_string(obj, find_key(obj, "kind"), e.kind) ||
        !read_string(obj, find_key(obj, "material"), e.material) ||
        !m11json::read_vec3(obj, "pos", e.pos) ||
        !m11json::read_vec3(obj, "scale_m", e.scale)) {
      out.error = "CENSUS_BAD_INSTANCE";
      return out;
    }
    if (read_double(obj, find_key(obj, "rot_y_deg"), rot))
      e.rot_y_deg = static_cast<float>(rot);
    Vec3 wire_to;
    if (m11json::read_vec3(obj, "wire_to", wire_to)) {
      e.wire_to = wire_to;
      e.has_wire_to = true;
    }
    out.kind_counts[e.kind]++;
    out.entities.push_back(e);
  }
  if (out.declared_instance_count >= 0 &&
      static_cast<int>(out.entities.size()) !=
          out.declared_instance_count) {
    out.error = "CENSUS_COUNT_MISMATCH";
    return out;
  }
  return out;
}

}  // namespace wf::milestone
