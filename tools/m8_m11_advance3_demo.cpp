// M8/M9/M10+/M11+ advance third-cut evidence demo
// (2026-12-25). Writes: M8 linear+penumbra cloud shadow
// after-image + preset JSON, M9 24 real rendered frames
// (PPM) + capture manifest with real SHA-256 frame hashes
// and embedded encode plan, M10 dissolve midpoint +
// skeletal skinning preview, M11 beach anchor JSON +
// catenary wire vs dashed segment comparison.
// Software layer only; real GPU NOT_VERIFIED.
// Usage: demo <outdir>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance3.h"

using namespace wf;
using namespace wf::milestone;

namespace {
bool write_file(const std::string& path,
                const std::vector<std::uint8_t>& bytes) {
  FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const std::size_t wrote = std::fwrite(bytes.data(), 1, bytes.size(), f);
  std::fclose(f);
  return wrote == bytes.size();
}
bool write_text(const std::string& path, const std::string& text) {
  return write_file(path, {text.begin(), text.end()});
}
render::SoftMaterial flat(Vec3 c, float rough) {
  render::SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  return m;
}
void add_box(std::vector<render::SoftTriangle>& tris, Vec3 center,
             Vec3 half, std::uint32_t mat) {
  const Vec3 c[8] = {
      center + Vec3{-half.x, -half.y, -half.z},
      center + Vec3{half.x, -half.y, -half.z},
      center + Vec3{half.x, half.y, -half.z},
      center + Vec3{-half.x, half.y, -half.z},
      center + Vec3{-half.x, -half.y, half.z},
      center + Vec3{half.x, -half.y, half.z},
      center + Vec3{half.x, half.y, half.z},
      center + Vec3{-half.x, half.y, half.z}};
  const int faces[6][4] = {{0, 1, 2, 3}, {5, 4, 7, 6}, {4, 0, 3, 7},
                           {1, 5, 6, 2}, {3, 2, 6, 7}, {4, 5, 1, 0}};
  const Vec3 normals[6] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0},
                           {1, 0, 0},  {0, 1, 0}, {0, -1, 0}};
  for (int f = 0; f < 6; ++f) {
    const int idx[2][3] = {{0, 1, 2}, {0, 2, 3}};
    for (const auto& q : idx) {
      render::SoftTriangle t;
      for (int k = 0; k < 3; ++k) {
        t.v[k] = c[faces[f][q[k]]];
        t.n[k] = normals[f];
        t.uv[k] = Vec2{0, 0};
      }
      t.material = mat;
      tris.push_back(t);
    }
  }
}
// Compact SHA-256 (FIPS 180-4) for real frame hashes.
std::string sha256_hex(const std::vector<std::uint8_t>& data) {
  static const std::uint32_t K[64] = {
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,
      0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
      0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,
      0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
      0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
      0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,
      0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,
      0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
      0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  std::uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                        0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  std::vector<std::uint8_t> msg = data;
  const std::uint64_t bits = data.size() * 8ull;
  msg.push_back(0x80);
  while (msg.size() % 64 != 56) msg.push_back(0);
  for (int i = 7; i >= 0; --i)
    msg.push_back(static_cast<std::uint8_t>(bits >> (i * 8)));
  auto rotr = [](std::uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
  };
  for (std::size_t off = 0; off < msg.size(); off += 64) {
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i)
      w[i] = (msg[off + i * 4] << 24) | (msg[off + i * 4 + 1] << 16) |
             (msg[off + i * 4 + 2] << 8) | msg[off + i * 4 + 3];
    for (int i = 16; i < 64; ++i) {
      const std::uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
      const std::uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
      w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    std::uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
    for (int i = 0; i < 64; ++i) {
      const std::uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
      const std::uint32_t ch = (e & f) ^ (~e & g);
      const std::uint32_t t1 = hh + S1 + ch + K[i] + w[i];
      const std::uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
      const std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
      const std::uint32_t t2 = S0 + maj;
      hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
  }
  char buf[65];
  for (int i = 0; i < 8; ++i)
    std::snprintf(buf + i * 8, 9, "%08x", h[i]);
  return std::string(buf, 64);
}
}  // namespace

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : ".";
  const M8SunsetPreset preset;

  // ---- M8 linear + penumbra cloud shadow ----
  {
    std::vector<render::SoftTriangle> tris;
    std::vector<render::SoftMaterial> mats;
    if (!render::build_saltflat_reference_scene(tris, mats)) return 1;
    render::SoftCamera cam;
    cam.pos = {-38.0f, 3.2f, 30.0f};
    cam.look = {6.8f, 1.4f, -6.8f};
    cam.fov_deg = 55.0f;
    const render::SoftEnvironment env = render::soft_environment_at(15.5f);
    render::SoftImage img =
        render::render_software(tris, mats, cam, env, 640, 360, 512);
    CloudParams cloud;
    cloud.coverage = 0.55f;
    cloud.feature_scale_m = 220.0f;
    const CloudShadowMap sharp = build_cloud_shadow_map(
        cloud, env.sun_direction, 40.0f, 0, 0, 700.0f, 97);
    if (!sharp.valid()) return 1;
    const float radius =
        cloud_shadow_penumbra_radius_m(preset.cloud_base_m, 1.0f);
    const CloudShadowMap soft = blur_cloud_shadow(sharp, radius);
    const CloudShadowStats st = apply_cloud_shadow_linear(img, cam, soft);
    if (!write_file(out + "/m8_cloud_shadow_linear_penumbra.png",
                    render::soft_encode_png(img)))
      return 1;
    if (!write_text(out + "/m8_sunset_preset.json",
                    m8_preset_to_json(preset)))
      return 1;
    std::printf(
        "M8 linear_penumbra radius_m=%.2f gradient %.5f->%.5f "
        "mean_T %.3f->%.3f ground_px=%llu lum %.2f->%.2f fnv=%016llx\n",
        radius, cloud_shadow_gradient(sharp),
        cloud_shadow_gradient(soft), sharp.mean_transmittance,
        soft.mean_transmittance,
        static_cast<unsigned long long>(st.ground_pixels),
        st.mean_luminance_before, st.mean_luminance_after,
        static_cast<unsigned long long>(img.fnv1a()));
  }

  // ---- M9 real frames + manifest + embedded plan ----
  {
    std::vector<render::SoftTriangle> tris;
    std::vector<render::SoftMaterial> mats;
    if (!render::build_saltflat_reference_scene(tris, mats)) return 1;
    const render::SoftEnvironment env = render::soft_environment_at(16.8f);
    const int frames = 24;
    const double fps = 24.0;
    std::string manifest =
        "{\"format\":\"wf-m9-capture-manifest\",\"version\":1,"
        "\"fps\":24.0,\"frame_count\":24,\"frames\":[";
    std::vector<float> complexity;
    for (int i = 0; i < frames; ++i) {
      const float u = static_cast<float>(i) / (frames - 1);
      render::SoftCamera cam;
      cam.pos = {-38.0f + 14.0f * u, 3.2f + 1.5f * u, 30.0f - 10.0f * u};
      cam.look = {6.8f, 1.4f, -6.8f};
      cam.fov_deg = 55.0f;
      const render::SoftImage img =
          render::render_software(tris, mats, cam, env, 320, 180, 256);
      char header[64];
      std::snprintf(header, sizeof(header), "P6\n320 180\n255\n");
      std::vector<std::uint8_t> ppm(header, header + std::strlen(header));
      ppm.insert(ppm.end(), img.rgb.begin(), img.rgb.end());
      char name[64];
      std::snprintf(name, sizeof(name), "/m9_frame_%03d.ppm", i);
      if (!write_file(out + name, ppm)) return 1;
      // Complexity from frame-to-frame byte delta proxy:
      // luminance variance of this frame, normalized.
      double mean = 0.0;
      for (std::uint8_t b : img.rgb) mean += b;
      mean /= img.rgb.size();
      double var = 0.0;
      for (std::uint8_t b : img.rgb) var += (b - mean) * (b - mean);
      var /= img.rgb.size();
      complexity.push_back(
          static_cast<float>(0.5 + std::sqrt(var) / 64.0));
      char entry[320];
      std::snprintf(entry, sizeof(entry),
                    "%s{\"index\":%d,\"time_s\":%.6f,\"size\":%zu,"
                    "\"sha256\":\"%s\"}",
                    i ? "," : "", i, i / fps, ppm.size(),
                    sha256_hex(ppm).c_str());
      manifest += entry;
    }
    manifest += "]}";
    EncodeRequest req;
    req.frame_count = frames;
    req.fps = fps;
    req.gop_frames = 12;
    req.target_video_bitrate_bps = 2'000'000.0;
    req.complexity = complexity;
    req.audio_sample_rate = 0;
    const EncodePlan plan = plan_encode(req);
    if (!plan.ok()) return 1;
    const std::string embedded =
        embed_encode_plan(manifest, plan, req.gop_frames, fps);
    if (embedded.empty()) return 1;
    if (!write_text(out + "/m9_real_manifest.json", embedded)) return 1;
    const ManifestPlanCheck check = parse_manifest_encode_plan(embedded);
    if (!check.ok()) return 1;
    std::printf(
        "M9 real_frames=%d manifest_bytes=%zu plan_frames=%zu "
        "total_bits=%lld check_ok=1\n",
        frames, embedded.size(), plan.frames.size(),
        static_cast<long long>(plan.total_video_bits));
  }

  // ---- M10 dissolve midpoint + skin preview ----
  {
    std::vector<render::SoftTriangle> tris;
    std::vector<render::SoftMaterial> mats;
    if (!render::build_saltflat_reference_scene(tris, mats)) return 1;
    const render::SoftEnvironment env = render::soft_environment_at(17.0f);
    render::SoftCamera cam_a;
    cam_a.pos = {-38.0f, 3.2f, 30.0f};
    cam_a.look = {6.8f, 1.4f, -6.8f};
    cam_a.fov_deg = 55.0f;
    render::SoftCamera cam_b;
    cam_b.pos = {-12.0f, 2.0f, 14.0f};
    cam_b.look = {6.8f, 1.4f, -6.8f};
    cam_b.fov_deg = 48.0f;
    const render::SoftImage a =
        render::render_software(tris, mats, cam_a, env, 640, 360, 512);
    const render::SoftImage b =
        render::render_software(tris, mats, cam_b, env, 640, 360, 512);
    const float w = dissolve_weight(1.25, 1.0, 0.5);
    const DissolveResult mid = dissolve_crossfade(a, b, w);
    if (!mid.ok()) return 1;
    if (!write_file(out + "/m10_dissolve_midpoint.png",
                    render::soft_encode_png(mid.image)))
      return 1;
    std::vector<CameraCut> cuts = {
        {0.0, "wide", CutTransition::Hard, 0.0},
        {0.5, "close", CutTransition::Dissolve, 0.25}};
    const auto events = cut_events_to_frames(cuts, 24.0, 24, 12);
    std::printf("M10 dissolve w=%.3f fnv=%016llx cut_frame=%d "
                "dissolve_end=%d crosses_gop=%d\n",
                w, static_cast<unsigned long long>(mid.image.fnv1a()),
                events[1].frame, events[1].dissolve_end_frame,
                events[1].crosses_gop ? 1 : 0);
  }
  {
    framework::Skeleton sk;
    sk.joint_names = {"root", "elbow", "wrist"};
    sk.parents = {-1, 0, 1};
    sk.bind_pose.resize(3);
    sk.bind_pose[1].translation = {0, 0.5f, 0};
    sk.bind_pose[2].translation = {0, 0.5f, 0};
    framework::ChannelClip clip;
    clip.name = "bend";
    clip.duration_s = 2.0f;
    clip.loop = false;
    framework::AnimChannel rot;
    rot.joint = 1;
    rot.path = framework::AnimPath::Rotation;
    const float s = std::sin(0.7853981f), c = std::cos(0.7853981f);
    rot.quat_keys = {{0.0f, {0, 0, 0, 1}, {}, {}},
                     {2.0f, {0, 0, s, c}, {}, {}}};
    clip.channels = {rot};
    std::vector<framework::SkinVertex> verts;
    std::vector<std::array<std::uint32_t, 3>> idx;
    const int rings = 17, radial = 12;
    for (int i = 0; i < rings; ++i) {
      const float y = i * (1.0f / (rings - 1));
      const float r = 0.09f * (1.0f - 0.35f * y);
      for (int k = 0; k < radial; ++k) {
        const float th = 2.0f * 3.14159265f * k / radial;
        framework::SkinVertex v;
        v.position = {r * std::cos(th), y, r * std::sin(th)};
        v.normal = {std::cos(th), 0, std::sin(th)};
        // Smooth weights across elbow (y=0.5) for a real
        // skinning blend zone, strict-normalized.
        const float w_elbow =
            std::clamp((y - 0.35f) / 0.3f, 0.0f, 1.0f);
        const float w_wrist =
            std::clamp((y - 0.7f) / 0.3f, 0.0f, 1.0f);
        v.joints = {0, 1, 2, 0};
        v.weights = {(1.0f - w_elbow), w_elbow * (1.0f - w_wrist),
                     w_elbow * w_wrist, 0.0f};
        verts.push_back(v);
      }
    }
    for (int i = 0; i + 1 < rings; ++i)
      for (int k = 0; k < radial; ++k) {
        const std::uint32_t a = i * radial + k;
        const std::uint32_t b = i * radial + (k + 1) % radial;
        const std::uint32_t cc = (i + 1) * radial + (k + 1) % radial;
        const std::uint32_t d = (i + 1) * radial + k;
        idx.push_back({a, b, cc});
        idx.push_back({a, cc, d});
      }
    const SkinPreviewResult preview =
        build_skin_preview(sk, clip, 1.4f, verts, idx, 0);
    if (!preview.ok()) return 1;
    std::vector<render::SoftTriangle> tris = preview.triangles;
    add_box(tris, Vec3{0, -0.03f, 0}, Vec3{1.2f, 0.03f, 1.2f}, 1);
    std::vector<render::SoftMaterial> mats = {
        flat({0.62f, 0.38f, 0.28f}, 0.55f),
        flat({0.30f, 0.32f, 0.36f}, 0.9f)};
    render::SoftCamera cam;
    cam.pos = {1.4f, 0.85f, 1.9f};
    cam.look = {-0.15f, 0.45f, 0};
    cam.fov_deg = 45.0f;
    const render::SoftEnvironment env = render::soft_environment_at(15.0f);
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 480, 360, 256);
    if (!write_file(out + "/m10_skin_preview.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf("M10 skin_preview triangles=%zu fnv=%016llx\n",
                preview.triangles.size(),
                static_cast<unsigned long long>(img.fnv1a()));
  }

  // ---- M11 anchor JSON + catenary wire comparison ----
  {
    const BeachAnchorScene anchor;
    if (!write_text(out + "/m11_beach_anchor.json",
                    beach_anchor_to_json(anchor)))
      return 1;
    std::vector<render::SoftTriangle> tris;
    std::vector<render::SoftMaterial> mats = {
        flat({0.35f, 0.34f, 0.32f}, 0.85f),   // pole concrete
        flat({0.02f, 0.02f, 0.02f}, 0.6f),    // wire
        flat({0.55f, 0.50f, 0.45f}, 0.9f)};   // ground
    add_box(tris, Vec3{0, -0.05f, 0}, Vec3{30, 0.05f, 14}, 2);
    // Three poles, two spans of catenary tube (left) and
    // the old dashed thin-box segments (right span).
    for (float x : {-16.0f, 0.0f, 16.0f}) {
      add_box(tris, Vec3{x, 3.0f, 0}, Vec3{0.14f, 3.0f, 0.14f}, 0);
      add_box(tris, Vec3{x, 5.7f, 0}, Vec3{0.08f, 0.08f, 1.1f}, 0);
    }
    CatenaryWireStats total;
    for (float z : {-0.95f, 0.95f}) {
      const CatenaryWireStats st = build_catenary_wire(
          Vec3{-16, 5.7f, z}, Vec3{0, 5.7f, z}, 0.85f, 0.025f, 32, 6, 1,
          tris);
      total.triangles += st.triangles;
      total.arc_length_m = st.arc_length_m;
      total.midpoint_sag_m = st.midpoint_sag_m;
      // Right span: old style, 12 straight dashed segments
      // with gaps (floating dash look being replaced).
      for (int i = 0; i < 12; ++i) {
        const float u0 = i / 12.0f, u1 = u0 + 0.55f / 12.0f;
        const float x0 = 16.0f * u0, x1 = 16.0f * u1;
        const float y0 = 5.7f - 0.85f * 4.0f * u0 * (1.0f - u0);
        const float y1 = 5.7f - 0.85f * 4.0f * u1 * (1.0f - u1);
        add_box(tris, Vec3{(x0 + x1) * 0.5f, (y0 + y1) * 0.5f, z},
                Vec3{(x1 - x0) * 0.5f, 0.025f, 0.025f}, 1);
      }
    }
    render::SoftCamera cam;
    cam.pos = {0, 3.4f, 21.0f};
    cam.look = {0, 3.4f, 0};
    cam.fov_deg = 50.0f;
    const render::SoftEnvironment env = render::soft_environment_at(16.5f);
    const render::SoftImage img =
        render::render_software(tris, mats, cam, env, 960, 420, 512);
    if (!write_file(out + "/m11_catenary_wire_compare.png",
                    render::soft_encode_png(img)))
      return 1;
    std::printf(
        "M11 catenary triangles=%zu arc=%.3f sag=%.3f anchor_gaps=%zu "
        "fnv=%016llx\n",
        total.triangles, total.arc_length_m, total.midpoint_sag_m,
        anchor.formal_asset_gaps.size(),
        static_cast<unsigned long long>(img.fnv1a()));
  }
  return 0;
}
