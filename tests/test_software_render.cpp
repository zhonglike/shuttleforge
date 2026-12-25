// CPU software-render reference tests (2026-12-25).
// Simplified geometry + CPU rasterizer only; NOT formal
// assets, NOT the engine GPU image, real GPU
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <limits>
#include <vector>

#include "weftforge/render/software_render.h"

using namespace wf;
using namespace wf::render;

namespace {
SoftMaterial flat(Vec3 c, float rough = 0.8f) {
  SoftMaterial m;
  m.pbr.basecolor = c;
  m.pbr.roughness = rough;
  return m;
}
SoftTriangle tri(Vec3 a, Vec3 b, Vec3 c, std::uint32_t mat) {
  SoftTriangle t;
  t.v[0] = a; t.v[1] = b; t.v[2] = c;
  t.n[0] = t.n[1] = t.n[2] = {0, 0, 1};
  t.material = mat;
  return t;
}
SoftCamera cam_at_origin() {
  SoftCamera cam;
  cam.pos = {0, 0, 0};
  cam.look = {0, 0, -1};
  cam.fov_deg = 60.0f;
  return cam;
}
}  // namespace

TEST_CASE("software render triangle coverage and depth occlusion",
          "[software_render]") {
  const SoftEnvironment env = soft_environment_at(12.0f);
  std::vector<SoftMaterial> mats = {flat({0.8f, 0.1f, 0.1f}),
                                    flat({0.1f, 0.8f, 0.1f})};
  // One triangle 5m ahead covering the center.
  std::vector<SoftTriangle> one = {
      tri({-2, -2, -5}, {2, -2, -5}, {0, 2.5f, -5}, 0)};
  const SoftImage img =
      render_software(one, mats, cam_at_origin(), env, 64, 64, 64);
  std::size_t covered = 0;
  for (float d : img.depth)
    if (std::isfinite(d)) ++covered;
  REQUIRE(covered > 400);
  REQUIRE(covered < 64u * 64u);  // corners stay sky
  const std::size_t center = 32 * 64 + 32;
  REQUIRE(std::isfinite(img.depth[center]));
  REQUIRE(std::abs(img.depth[center] - 5.0f) < 0.2f);
  REQUIRE(img.rgb[center * 3] > img.rgb[center * 3 + 1]);  // red wins

  // Nearer green triangle occludes the red one at center,
  // regardless of submission order.
  std::vector<SoftTriangle> two = {
      tri({-2, -2, -5}, {2, -2, -5}, {0, 2.5f, -5}, 0),
      tri({-1, -1, -2.5f}, {1, -1, -2.5f}, {0, 1.25f, -2.5f}, 1)};
  const SoftImage img2 =
      render_software(two, mats, cam_at_origin(), env, 64, 64, 64);
  REQUIRE(std::abs(img2.depth[center] - 2.5f) < 0.2f);
  REQUIRE(img2.rgb[center * 3 + 1] > img2.rgb[center * 3]);
  std::vector<SoftTriangle> reversed = {two[1], two[0]};
  const SoftImage img3 =
      render_software(reversed, mats, cam_at_origin(), env, 64, 64, 64);
  REQUIRE(img3.rgb == img2.rgb);
}

TEST_CASE("software render GGX energy and tonemap monotonicity",
          "[software_render]") {
  // GGX peak falls as roughness rises; values stay finite
  // and positive across the usable range.
  float prev_peak = std::numeric_limits<float>::max();
  for (float rough : {0.05f, 0.2f, 0.5f, 0.9f}) {
    const float peak = ggx_distribution(1.0f, rough);
    REQUIRE(std::isfinite(peak));
    REQUIRE(peak > 0.0f);
    REQUIRE(peak < prev_peak);
    prev_peak = peak;
    // Hemispherical energy sanity: numeric integral of
    // D * cos(theta) over the hemisphere is ~1 (the
    // normalization identity), within quadrature error.
    if (rough < 0.1f) continue;  // peak too sharp for grid
    // Integral over d-omega of D*(n.h) = 1 exactly for
    // GGX; with u = cos(theta), d-omega = 2*pi*du.
    double integral = 0.0;
    const int kSteps = 20000;
    for (int i = 0; i < kSteps; ++i) {
      const float u = (i + 0.5f) / kSteps;
      integral += ggx_distribution(u, rough) * u * 2.0 * 3.14159265 /
                  kSteps;
    }
    REQUIRE(integral > 0.85);
    REQUIRE(integral < 1.15);
  }
  // ACES approx: monotonic, bounded, fixes black.
  REQUIRE(aces_approx(0.0f) == 0.0f);
  float prev = 0.0f;
  for (float x = 0.0f; x <= 16.0f; x += 0.05f) {
    const float y = aces_approx(x);
    REQUIRE(y >= prev);
    REQUIRE(y <= 1.0f);
    prev = y;
  }
  REQUIRE(aces_approx(100.0f) > 0.95f);
  // sRGB encode monotonic and endpoint-exact.
  REQUIRE(linear_to_srgb(0.0f) == 0.0f);
  REQUIRE(std::abs(linear_to_srgb(1.0f) - 1.0f) < 1e-6f);
}

TEST_CASE("software render fog endpoints and M8 sunset mirror",
          "[software_render]") {
  const SoftEnvironment env = soft_environment_at(18.7f);
  // Sunset keyframe mirrors tools/m8_day_cycle.py.
  REQUIRE(std::abs(env.sun_elevation_deg - 4.5f) < 1e-4f);
  REQUIRE(env.fog_start_m == 180.0f);
  REQUIRE(env.fog_end_m == 520.0f);
  REQUIRE(std::abs(env.sun_direction.length() - 1.0f) < 1e-5f);
  REQUIRE(soft_fog_factor(0.0f, env) == 0.0f);
  REQUIRE(soft_fog_factor(180.0f, env) == 0.0f);
  REQUIRE(std::abs(soft_fog_factor(350.0f, env) - 0.5f) < 1e-6f);
  REQUIRE(soft_fog_factor(520.0f, env) == 1.0f);
  REQUIRE(soft_fog_factor(5000.0f, env) == 1.0f);
  // Midnight continuity across the wrap.
  const SoftEnvironment a = soft_environment_at(23.999f);
  const SoftEnvironment b = soft_environment_at(0.001f);
  REQUIRE(std::abs(a.exposure_ev - b.exposure_ev) < 0.01f);
}

TEST_CASE("software render shadow map occludes and is deterministic",
          "[software_render]") {
  // Ground plane + occluder box between low sun and part
  // of the ground; shadowed pixels must exist, lit ground
  // must remain, and two runs must be byte-identical.
  std::vector<SoftTriangle> tris;
  std::vector<SoftMaterial> mats;
  REQUIRE(build_saltflat_reference_scene(tris, mats));
  const SoftEnvironment env = soft_environment_at(18.7f);
  SoftCamera cam;
  const SoftImage img = render_software(tris, mats, cam, env, 320, 180, 512);
  REQUIRE(img.stats.shadow_valid);
  REQUIRE(img.stats.shadow_texel_world_m > 0.0f);
  REQUIRE(img.stats.shadow_samples > 0);
  REQUIRE(img.stats.shadowed_pixels > 100);
  std::size_t lit_ground = 0, sky = 0;
  for (std::size_t i = 0; i < img.depth.size(); ++i) {
    if (!std::isfinite(img.depth[i])) ++sky;
    else if (img.visibility[i] > 0.99f) ++lit_ground;
  }
  REQUIRE(sky > 1000);
  REQUIRE(lit_ground > 1000);
  const SoftImage img2 = render_software(tris, mats, cam, env, 320, 180, 512);
  REQUIRE(img.rgb == img2.rgb);
  REQUIRE(img.fnv1a() == img2.fnv1a());
  // Texel snapping: shifting the camera by a quarter
  // shadow texel along light-right must not move the
  // snapped cascade center (no shadow swimming).
  const Vec3 fwd = (cam.look - cam.pos).normalized();
  const Vec3 right = fwd.cross(Vec3{0, 1, 0}).normalized();
  const Vec3 up = right.cross(fwd).normalized();
  const float fov = cam.fov_deg * 3.14159265f / 180.0f;
  const CascadeFit c0 = fit_cascade(cam.pos, fwd, right, up, fov, 16.0f / 9.0f,
                                    0.5f, 110.0f, -env.sun_direction, 512,
                                    45.0f);
  REQUIRE(c0.valid);
  const Vec3 light_right =
      Vec3{0, 1, 0}.cross(-env.sun_direction).normalized();
  const CascadeFit c1 =
      fit_cascade(cam.pos + light_right * (c0.texel_world_size * 0.25f), fwd,
                  right, up, fov, 16.0f / 9.0f, 0.5f, 110.0f,
                  -env.sun_direction, 512, 45.0f);
  REQUIRE(c1.valid);
  // Snapping invariant: the snapped center only ever
  // moves in whole-texel steps (0 or 1 here), so shadow
  // texels stay glued to the world grid instead of
  // swimming continuously with the camera.
  const float snapped_shift =
      std::abs((c1.snapped_center - c0.snapped_center).dot(light_right));
  const float shift_texels = snapped_shift / c0.texel_world_size;
  REQUIRE(shift_texels < 1.01f);
  REQUIRE(std::abs(shift_texels - std::round(shift_texels)) < 0.02f);
  // A fixed world point projects to texel coordinates
  // differing by an integer between the two fits.
  const Vec3 probe{4.5f, 1.0f, -4.5f};
  const Vec3 n0 = transform_point(c0.light_view_proj, probe);
  const Vec3 n1 = transform_point(c1.light_view_proj, probe);
  const float du = (n1.x - n0.x) * 0.5f * 512.0f;
  REQUIRE(std::abs(du - std::round(du)) < 0.02f);
  // PNG encoder emits a valid signature + IHDR.
  const std::vector<std::uint8_t> png = soft_encode_png(img);
  REQUIRE(png.size() > 100);
  REQUIRE(png[0] == 137);
  REQUIRE(png[1] == 'P');
  REQUIRE(png[12] == 'I');
  REQUIRE(png[13] == 'H');
}

TEST_CASE("software render fresnel foam and ice transmission endpoints",
          "[software_render]") {
  // Schlick: f0 at normal incidence, 1 at grazing,
  // monotonic as the view goes grazing.
  REQUIRE(std::abs(schlick_fresnel(1.0f, 0.02f) - 0.02f) < 1e-6f);
  REQUIRE(std::abs(schlick_fresnel(0.0f, 0.02f) - 1.0f) < 1e-6f);
  REQUIRE(std::abs(schlick_fresnel(2.0f, 0.04f) - 0.04f) < 1e-6f);
  float prev = 0.0f;
  for (float c = 1.0f; c >= 0.0f; c -= 0.05f) {
    const float f = schlick_fresnel(c, 0.02f);
    REQUIRE(f >= prev);
    REQUIRE(f <= 1.0f);
    prev = f;
  }
  // Foam: none inland / far offshore for any noise,
  // present in the swash band, bounded 0..1 everywhere.
  for (float n : {0.0f, 0.5f, 1.0f}) {
    REQUIRE(foam_coverage(-20.0f, n) == 0.0f);
    REQUIRE(foam_coverage(-3.0f, n) == 0.0f);
    REQUIRE(foam_coverage(15.0f, n) == 0.0f);
    REQUIRE(foam_coverage(100.0f, n) == 0.0f);
  }
  REQUIRE(foam_band_envelope(2.0f) > 0.9f);
  REQUIRE(foam_coverage(2.0f, 1.0f) > 0.5f);
  REQUIRE(foam_coverage(2.0f, 0.0f) < foam_coverage(2.0f, 1.0f));
  for (float z = -30.0f; z <= 30.0f; z += 0.37f)
    for (float n : {0.0f, 0.33f, 0.71f, 1.0f}) {
      const float cov = foam_coverage(z, n);
      REQUIRE(cov >= 0.0f);
      REQUIRE(cov <= 1.0f);
    }
  // Ice transmission approximation: max looking straight
  // toward the sun through thin ice, zero with the sun
  // behind the camera, thicker transmits less.
  const Vec3 sun{0, 0, 1};
  REQUIRE(ice_transmission_factor({0, 0, 1}, sun, 0.0f) == 1.0f);
  REQUIRE(ice_transmission_factor({0, 0, -1}, sun, 0.0f) == 0.0f);
  REQUIRE(ice_transmission_factor({1, 0, 0}, sun, 0.0f) == 0.0f);
  REQUIRE(ice_transmission_factor({0, 0, 1}, sun, 1.0f) <
          ice_transmission_factor({0, 0, 1}, sun, 0.0f));
  REQUIRE(ice_transmission_factor({0, 0, 1}, sun, 1.0f) > 0.0f);
}

TEST_CASE("software render SSAA downsample analytic and AA diff",
          "[software_render]") {
  // 2x2 -> 1x1 rounded byte mean, nearest depth, mean
  // visibility: exact analytic values.
  SoftImage hi;
  hi.width = 2;
  hi.height = 2;
  hi.rgb = {0, 10, 255, 100, 20, 255, 200, 30, 0, 255, 41, 0};
  hi.depth = {5.0f, 3.0f, 9.0f, 7.0f};
  hi.visibility = {1.0f, 0.5f, 0.0f, 0.5f};
  const SoftImage lo = downsample_ssaa2x2(hi);
  REQUIRE(lo.width == 1);
  REQUIRE(lo.height == 1);
  REQUIRE(lo.rgb[0] == 139);  // (0+100+200+255+2)/4
  REQUIRE(lo.rgb[1] == 25);   // (10+20+30+41+2)/4 = 25 (int)
  REQUIRE(lo.rgb[2] == 128);  // (255+255+0+0+2)/4
  REQUIRE(lo.depth[0] == 3.0f);
  REQUIRE(std::abs(lo.visibility[0] - 0.5f) < 1e-6f);
  // Constant image is SSAA-invariant; diff vs itself zero.
  SoftImage flat_img;
  flat_img.width = 4;
  flat_img.height = 4;
  flat_img.rgb.assign(4 * 4 * 3, 77);
  flat_img.depth.assign(16, 2.0f);
  flat_img.visibility.assign(16, 1.0f);
  const SoftImage flat_lo = downsample_ssaa2x2(flat_img);
  REQUIRE(flat_lo.rgb == std::vector<std::uint8_t>(2 * 2 * 3, 77));
  const SoftImageDiff self = soft_image_diff(flat_lo, flat_lo);
  REQUIRE(self.same_size);
  REQUIRE(self.changed_pixels == 0);
  REQUIRE(self.mean_abs_channel == 0.0);
  REQUIRE(self.max_abs_channel == 0);
  // Known diff: one channel of one pixel off by 40.
  SoftImage other = flat_lo;
  other.rgb[0] = 77 + 40;
  const SoftImageDiff d = soft_image_diff(flat_lo, other);
  REQUIRE(d.changed_pixels == 1);
  REQUIRE(d.max_abs_channel == 40);
  REQUIRE(std::abs(d.mean_abs_channel - 40.0 / 12.0) < 1e-9);
  REQUIRE(!soft_image_diff(flat_lo, flat_img).same_size);
  // AA render path: same output size, deterministic, and
  // actually changes edge pixels vs no AA on the
  // salt-flat scene (small size for test speed).
  std::vector<SoftTriangle> tris;
  std::vector<SoftMaterial> mats;
  REQUIRE(build_saltflat_reference_scene(tris, mats));
  const SoftEnvironment env = soft_environment_at(18.7f);
  const SoftCamera cam;
  const SoftImage plain =
      render_software_aa(tris, mats, cam, env, 160, 90, 256, false);
  const SoftImage ssaa =
      render_software_aa(tris, mats, cam, env, 160, 90, 256, true);
  const SoftImage ssaa2 =
      render_software_aa(tris, mats, cam, env, 160, 90, 256, true);
  REQUIRE(ssaa.width == 160);
  REQUIRE(ssaa.height == 90);
  REQUIRE(ssaa.rgb == ssaa2.rgb);
  const SoftImageDiff aa = soft_image_diff(plain, ssaa);
  REQUIRE(aa.same_size);
  REQUIRE(aa.changed_pixels > 100);
  REQUIRE(aa.mean_abs_channel > 0.0);
  REQUIRE(aa.mean_abs_channel < 20.0);
}

TEST_CASE("software render diamond beach scene deterministic",
          "[software_render]") {
  std::vector<SoftTriangle> tris;
  std::vector<SoftMaterial> mats;
  REQUIRE(build_diamond_beach_reference_scene(tris, mats));
  // 140 ice chunks x 20 faces + sand grid + ocean quad.
  REQUIRE(tris.size() == 140u * 20u + 16u * 10u * 2u + 2u);
  const SoftEnvironment env = diamond_beach_environment();
  REQUIRE(std::abs(env.sun_elevation_deg - 4.0f) < 1e-4f);
  REQUIRE(env.fog_start_m == 150.0f);
  REQUIRE(env.fog_end_m == 460.0f);
  REQUIRE(env.sun_direction.z > 0.5f);  // sun over the ocean
  REQUIRE(std::abs(env.sun_direction.length() - 1.0f) < 1e-5f);
  const SoftCamera cam = diamond_beach_camera();
  const SoftImage img = render_software(tris, mats, cam, env, 320, 180, 512);
  REQUIRE(img.stats.shadow_valid);
  REQUIRE(img.stats.shadow_samples > 0);
  std::size_t sky = 0, ground = 0, bright = 0;
  for (std::size_t i = 0; i < img.depth.size(); ++i) {
    if (!std::isfinite(img.depth[i])) {
      ++sky;
    } else {
      ++ground;
      const int lum = img.rgb[i * 3] + img.rgb[i * 3 + 1] + img.rgb[i * 3 + 2];
      if (lum > 330) ++bright;  // foam / lit ice highlights exist
    }
  }
  REQUIRE(sky > 1000);
  REQUIRE(ground > 10000);
  REQUIRE(bright > 50);
  const SoftImage img2 = render_software(tris, mats, cam, env, 320, 180, 512);
  REQUIRE(img.rgb == img2.rgb);
  REQUIRE(img.fnv1a() == img2.fnv1a());
}
