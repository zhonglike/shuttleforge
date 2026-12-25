// M8/M9/M10+/M11+ advance third-cut tests (2026-12-25).
// CPU software layer only; real GPU NOT_VERIFIED, formal
// assets do not exist, cloud shadow single-scattering.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/render/m8_m11_advance3.h"

using namespace wf;
using namespace wf::milestone;

namespace {
render::SoftImage solid_image(int w, int h, std::uint8_t r, std::uint8_t g,
                              std::uint8_t b, bool sky = false) {
  render::SoftImage img;
  img.width = w;
  img.height = h;
  img.rgb.assign(static_cast<std::size_t>(w * h * 3), 0);
  for (int i = 0; i < w * h; ++i) {
    img.rgb[i * 3] = r;
    img.rgb[i * 3 + 1] = g;
    img.rgb[i * 3 + 2] = b;
  }
  img.depth.assign(static_cast<std::size_t>(w * h),
                   sky ? std::numeric_limits<float>::infinity() : 10.0f);
  img.visibility.assign(static_cast<std::size_t>(w * h), 1.0f);
  return img;
}
CloudShadowMap step_map() {
  CloudShadowMap m;
  m.res_x = m.res_z = 65;
  m.min_x = m.min_z = -50.0f;
  m.extent_x_m = m.extent_z_m = 100.0f;
  m.transmittance.resize(65 * 65);
  for (int z = 0; z < 65; ++z)
    for (int x = 0; x < 65; ++x)
      m.transmittance[z * 65 + x] = x < 32 ? 0.15f : 1.0f;
  m.mean_transmittance = 0.575f;
  m.min_transmittance = 0.15f;
  return m;
}
framework::Skeleton arm_skeleton() {
  framework::Skeleton sk;
  sk.joint_names = {"root", "elbow", "wrist"};
  sk.parents = {-1, 0, 1};
  sk.bind_pose.resize(3);
  sk.bind_pose[1].translation = {0, 0.5f, 0};
  sk.bind_pose[2].translation = {0, 0.5f, 0};
  return sk;
}
framework::ChannelClip bend_clip() {
  framework::ChannelClip clip;
  clip.name = "bend";
  clip.duration_s = 2.0f;
  clip.loop = false;
  framework::AnimChannel rot;
  rot.joint = 1;
  rot.path = framework::AnimPath::Rotation;
  const float s = std::sin(0.7853981f), c = std::cos(0.7853981f);
  rot.quat_keys = {{0.0f, {0, 0, 0, 1}, {}, {}},
                   {2.0f, {0, 0, s, c}, {}, {}}};  // 90 deg about z
  clip.channels = {rot};
  return clip;
}
// Tube around the arm chain (bind pose along +y).
void arm_tube(std::vector<framework::SkinVertex>& verts,
              std::vector<std::array<std::uint32_t, 3>>& idx) {
  const int rings = 9, radial = 8;
  for (int i = 0; i < rings; ++i) {
    const float y = i * 0.125f;  // 0..1
    const int joint = y < 0.5f ? 0 : (y < 0.75f ? 1 : 2);
    for (int k = 0; k < radial; ++k) {
      const float th = 2.0f * 3.14159265f * k / radial;
      framework::SkinVertex v;
      v.position = {0.08f * std::cos(th), y, 0.08f * std::sin(th)};
      v.normal = {std::cos(th), 0, std::sin(th)};
      v.joints = {joint, 0, 0, 0};
      v.weights = {1.0f, 0, 0, 0};
      verts.push_back(v);
    }
  }
  for (int i = 0; i + 1 < rings; ++i)
    for (int k = 0; k < radial; ++k) {
      const std::uint32_t a = i * radial + k;
      const std::uint32_t b = i * radial + (k + 1) % radial;
      const std::uint32_t c = (i + 1) * radial + (k + 1) % radial;
      const std::uint32_t d = (i + 1) * radial + k;
      idx.push_back({a, b, c});
      idx.push_back({a, c, d});
    }
}
}  // namespace

TEST_CASE("M8 linear pipeline transfer round-trips and darkens more",
          "[m8_advance3]") {
  for (int b = 0; b < 256; ++b)
    REQUIRE(linear_to_srgb_byte(srgb_byte_to_linear(
                static_cast<std::uint8_t>(b))) == b);
  // Halving LINEAR radiance encodes back to ~147, while
  // halving the sRGB byte gives 100 -- byte-space
  // attenuation (second cut) over-darkens by ~4x in
  // radiance terms. This is why the linear pipeline matters.
  const std::uint8_t lin_half =
      linear_to_srgb_byte(srgb_byte_to_linear(200) * 0.5f);
  REQUIRE(lin_half > 140);
  REQUIRE(lin_half < 155);
}

TEST_CASE("M8 penumbra blur softens gradient, preserves mean",
          "[m8_advance3]") {
  const CloudShadowMap sharp = step_map();
  const float radius = cloud_shadow_penumbra_radius_m(300.0f, 1.0f);
  REQUIRE(radius > 5.0f);
  REQUIRE(radius < 8.0f);
  REQUIRE(cloud_shadow_penumbra_radius_m(300.0f, 0.0f) > 1.0f);
  REQUIRE(cloud_shadow_penumbra_radius_m(300.0f, 0.0f) < 2.0f);
  const CloudShadowMap soft = blur_cloud_shadow(sharp, radius);
  REQUIRE(cloud_shadow_gradient(soft) < cloud_shadow_gradient(sharp));
  REQUIRE(std::fabs(soft.mean_transmittance - sharp.mean_transmittance) <
          0.02f);
  // Edge texels far from the step stay put; centre texel
  // moves toward the mean.
  REQUIRE(soft.sample(-49.0f, 0.0f) < 0.2f);
  REQUIRE(soft.sample(49.0f, 0.0f) > 0.95f);
  const float centre = soft.sample(0.0f, 0.0f);
  REQUIRE(centre > 0.2f);
  REQUIRE(centre < 0.95f);
}

TEST_CASE("M8 linear cloud shadow touches ground, not sky",
          "[m8_advance3]") {
  render::SoftCamera cam;
  cam.pos = {0, 2.0f, 20.0f};
  cam.look = {0, 0.0f, -20.0f};
  const CloudShadowMap map = blur_cloud_shadow(
      step_map(), cloud_shadow_penumbra_radius_m(300.0f));
  render::SoftImage ground = solid_image(64, 36, 200, 190, 170);
  const CloudShadowStats st =
      apply_cloud_shadow_linear(ground, cam, map);
  REQUIRE(st.ground_pixels > 0);
  REQUIRE(st.mean_luminance_after < st.mean_luminance_before);
  render::SoftImage sky = solid_image(64, 36, 200, 190, 170, true);
  const std::uint64_t before = sky.fnv1a();
  const CloudShadowStats st2 = apply_cloud_shadow_linear(sky, cam, map);
  REQUIRE(st2.ground_pixels == 0);
  REQUIRE(sky.fnv1a() == before);
}

TEST_CASE("M8 promo preset registers and round-trips", "[m8_advance3]") {
  const M8SunsetPreset p;
  REQUIRE(p.valid());
  REQUIRE(p.cloud_base_m == 300.0f);
  REQUIRE(p.sun_elevation_deg == 2.6f);
  const Vec3 sun = p.sun_dir();
  REQUIRE(std::fabs(sun.y - std::sin(2.6f * 3.14159265f / 180.0f)) < 1e-4f);
  REQUIRE(sun.z < -0.99f);  // backlit toward camera looking -z
  const M8PresetParse back = m8_preset_from_json(m8_preset_to_json(p));
  REQUIRE(back.ok());
  REQUIRE(back.preset.name == p.name);
  REQUIRE(back.preset.cloud_base_m == p.cloud_base_m);
  REQUIRE(back.preset.march_steps == p.march_steps);
  REQUIRE(back.preset.light_steps == p.light_steps);
  REQUIRE(m8_preset_from_json("{}").error == "PRESET_BAD_FORMAT");
  std::string broken = m8_preset_to_json(p);
  broken.replace(broken.find("\"coverage\""), 10, "\"coveragX\"");
  REQUIRE(m8_preset_from_json(broken).error == "PRESET_MISSING:coverage");
}

TEST_CASE("M10 dissolve crossfade curve and linear mix", "[m10_advance3]") {
  REQUIRE(dissolve_weight(0.0, 1.0, 0.5) == 0.0f);
  REQUIRE(dissolve_weight(1.0, 1.0, 0.5) == 0.0f);
  REQUIRE(std::fabs(dissolve_weight(1.25, 1.0, 0.5) - 0.5f) < 1e-6f);
  REQUIRE(dissolve_weight(1.5, 1.0, 0.5) == 1.0f);
  REQUIRE(dissolve_weight(2.0, 1.0, 0.0) == 1.0f);  // hard cut
  const auto a = solid_image(8, 4, 0, 0, 0);
  const auto b = solid_image(8, 4, 255, 255, 255);
  const DissolveResult at0 = dissolve_crossfade(a, b, 0.0f);
  REQUIRE(at0.ok());
  REQUIRE(at0.image.fnv1a() == a.fnv1a());  // byte-identical
  const DissolveResult at1 = dissolve_crossfade(a, b, 1.0f);
  REQUIRE(at1.image.fnv1a() == b.fnv1a());
  const DissolveResult mid = dissolve_crossfade(a, b, 0.5f);
  // Linear midpoint of black/white encodes to ~188, not 128.
  REQUIRE(mid.image.rgb[0] > 180);
  REQUIRE(mid.image.rgb[0] < 196);
  const DissolveResult bad =
      dissolve_crossfade(a, solid_image(4, 4, 1, 2, 3), 0.5f);
  REQUIRE(bad.error == "DISSOLVE_SIZE_MISMATCH");
}

TEST_CASE("M10 cut events land on M9 frame grid", "[m10_advance3]") {
  std::vector<CameraCut> cuts = {
      {0.0, "wide", CutTransition::Hard, 0.0},
      {0.5, "close", CutTransition::Dissolve, 0.25},
      {0.9, "detail", CutTransition::Dissolve, 0.25},
  };
  const auto events = cut_events_to_frames(cuts, 24.0, 48, 12);
  REQUIRE(events.size() == 3);
  REQUIRE(events[0].frame == 0);
  REQUIRE(!events[0].dissolve);
  REQUIRE(events[1].frame == 12);
  REQUIRE(events[1].dissolve_end_frame == 17);
  REQUIRE(!events[1].crosses_gop);
  REQUIRE(events[2].frame == 22);  // ceil(0.9*24)=22
  REQUIRE(events[2].crosses_gop);  // 22..27 crosses GOP edge 24
}

TEST_CASE("M10 skin preview bends with clip", "[m10_advance3]") {
  std::vector<framework::SkinVertex> verts;
  std::vector<std::array<std::uint32_t, 3>> idx;
  arm_tube(verts, idx);
  const auto sk = arm_skeleton();
  const auto clip = bend_clip();
  const SkinPreviewResult bind =
      build_skin_preview(sk, clip, 0.0f, verts, idx, 0);
  REQUIRE(bind.ok());
  REQUIRE(bind.triangles.size() == idx.size());
  const SkinPreviewResult bent =
      build_skin_preview(sk, clip, 2.0f, verts, idx, 0);
  REQUIRE(bent.ok());
  // Wrist-end vertex (top ring) swings from +y toward -x
  // under +90 deg z rotation at the elbow.
  const auto& top_bind = bind.skinned.back().position;
  const auto& top_bent = bent.skinned.back().position;
  REQUIRE(top_bind.y > 0.95f);
  REQUIRE(top_bent.x < top_bind.x - 0.3f);
  REQUIRE(top_bent.y < top_bind.y - 0.2f);
  // Root ring stays put.
  REQUIRE(std::fabs(bent.skinned[0].position.y -
                    bind.skinned[0].position.y) < 1e-5f);
}

TEST_CASE("M11 beach anchor registers and round-trips", "[m11_advance3]") {
  const BeachAnchorScene s;
  REQUIRE(s.valid());
  REQUIRE(s.formal_assets == 0);
  REQUIRE(s.diamond_panorama_paused);
  const BeachAnchorParse back =
      beach_anchor_from_json(beach_anchor_to_json(s));
  REQUIRE(back.ok());
  REQUIRE(back.scene.name == s.name);
  REQUIRE(back.scene.formal_assets == 0);
  REQUIRE(back.scene.diamond_panorama_paused);
  REQUIRE(back.scene.preset.cloud_base_m == 300.0f);
  REQUIRE(back.scene.preset.sun_elevation_deg == 2.6f);
  REQUIRE(back.scene.formal_asset_gaps.size() ==
          s.formal_asset_gaps.size());
  REQUIRE(std::fabs(back.scene.camera_pos.z - s.camera_pos.z) < 1e-3f);
  REQUIRE(beach_anchor_from_json("{}").error == "ANCHOR_BAD_FORMAT");
}

TEST_CASE("M11 catenary wire sags exactly, tube not dashed",
          "[m11_advance3]") {
  std::vector<render::SoftTriangle> tris;
  const CatenaryWireStats st = build_catenary_wire(
      Vec3{-10, 6, 0}, Vec3{10, 6, 0}, 0.8f, 0.02f, 24, 6, 0, tris);
  REQUIRE(st.triangles == 24 * 6 * 2);
  REQUIRE(tris.size() == st.triangles);
  REQUIRE(std::fabs(st.chord_m - 20.0f) < 1e-4f);
  REQUIRE(st.arc_length_m > st.chord_m);
  REQUIRE(std::fabs(st.midpoint_sag_m - 0.8f) < 0.01f);
  // Lowest vertex sits near chord height - sag - radius.
  float min_y = 1e9f, max_y = -1e9f;
  for (const auto& t : tris)
    for (int k = 0; k < 3; ++k) {
      min_y = std::min(min_y, t.v[k].y);
      max_y = std::max(max_y, t.v[k].y);
    }
  REQUIRE(min_y > 6.0f - 0.8f - 0.05f);
  REQUIRE(min_y < 6.0f - 0.8f + 0.01f);
  REQUIRE(max_y <= 6.0f + 0.021f);
  // Degenerate input named by empty stats, no triangles.
  std::vector<render::SoftTriangle> none;
  const CatenaryWireStats bad = build_catenary_wire(
      Vec3{0, 0, 0}, Vec3{0, 0, 0}, 0.5f, 0.02f, 8, 6, 0, none);
  REQUIRE(bad.triangles == 0);
  REQUIRE(none.empty());
}
