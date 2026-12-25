// WEFTFORGE M6 stage 5 (WF-M6-018) tests: WEFT LIGHT FX
// foundation + complex debug draw. Gates G1-G11 in
// docs/design/M6_STAGE5_LIGHTFX_DEBUGDRAW.md. Lavapipe
// functional verification only; GPU performance, real-GPU
// visual quality, Windows, point-light shadows and
// multi-frame motion correctness stay NOT VERIFIED
// (stage-4 carry-over ledger).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <vector>

#include "weftforge/assets/image_io.h"
#include "weftforge/render/debug_draw.h"
#include "weftforge/render/forward_plus.h"
#include "weftforge/render/light_fx.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

using namespace wf::render;

namespace {

struct FpFixture {
  std::unique_ptr<wf::rhi::Device> device;
  FpFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
  }
};

ForwardPlusRenderer make_renderer(wf::rhi::Device& device) {
  ForwardPlusRenderer renderer;
  const auto config = forward_plus_budget(QualityTier::L1).grid;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());
  return renderer;
}

double image_mean(const wf::RenderedImage& image, int channel) {
  double sum = 0.0;
  const std::size_t pixels = static_cast<std::size_t>(image.width) * image.height;
  for (std::size_t i = 0; i < pixels; ++i) sum += image.rgba[i * 4 + channel];
  return sum / static_cast<double>(pixels);
}

std::uint8_t pixel_at(const wf::RenderedImage& image, std::uint32_t x, std::uint32_t y,
                      int channel) {
  return image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4 + channel];
}

std::string evidence_path(const std::string& name) {
  for (const char* prefix : {"docs/evidence/", "../docs/evidence/", "../../docs/evidence/"}) {
    if (std::filesystem::exists(std::string(prefix) + "m6_stage4_results.md")) {
      return std::string(prefix) + name;
    }
  }
  return name;
}

HdrImage solid_hdr(std::uint32_t w, std::uint32_t h, wf::Vec3 color) {
  HdrImage image;
  image.width = w;
  image.height = h;
  image.pixels.assign(static_cast<std::size_t>(w) * h, color);
  return image;
}

}  // namespace

// --- G1: exposure ---------------------------------------------------

TEST_CASE("lightfx: aces and exposure are exact and monotone", "[m6][stage5]") {
  REQUIRE(aces_tonemap(0.0f) == 0.0f);
  float prev = -1.0f;
  for (float x : {0.0f, 0.1f, 0.5f, 1.0f, 2.0f, 8.0f, 64.0f}) {
    const float y = aces_tonemap(x);
    // Strictly increasing below saturation; the ACES fit
    // clamps to 1.0 for large inputs (non-decreasing).
    REQUIRE(y >= prev);
    if (x <= 2.0f) REQUIRE(y > prev);
    REQUIRE(y >= 0.0f);
    REQUIRE(y <= 1.0f);
    prev = y;
  }
  // EV +1 doubles the pre-tonemap value: tonemap output at
  // EV e+1 equals tonemap of 2x at EV e (same ACES input).
  const wf::Vec3 hdr{0.3f, 0.6f, 0.9f};
  const wf::Vec3 a = apply_exposure_tonemap(hdr, 1.0f);
  const wf::Vec3 b = apply_exposure_tonemap(hdr * 2.0f, 0.0f);
  REQUIRE(a.x == b.x);
  REQUIRE(a.y == b.y);
  REQUIRE(a.z == b.z);
}

TEST_CASE("lightfx: metering converges to analytic EV and lock freezes", "[m6][stage5]") {
  const std::vector<float> constant_lum(1024, 0.5f);
  const float ev = meter_exposure_ev(constant_lum, 0.18f, -4.0f, 4.0f);
  REQUIRE(std::fabs(ev - std::log2(0.18f / 0.5f)) < 0.05f);
  REQUIRE(meter_exposure_ev({}, 0.18f, -4.0f, 4.0f) == 4.0f);
  REQUIRE(meter_exposure_ev({1e-6f}, 0.18f, -4.0f, 4.0f) == 4.0f);

  AutoExposureState state;
  state.current_ev = 0.0f;
  const float moved = state.update(2.0f, 0.25f, 2.0f);
  REQUIRE(moved == 0.5f);  // rate-limited, no overshoot
  REQUIRE(state.update(2.0f, 10.0f, 2.0f) == 2.0f);
  state.locked = true;
  REQUIRE(state.update(-3.0f, 10.0f, 2.0f) == 2.0f);
}

// --- G2: bloom CPU --------------------------------------------------

TEST_CASE("lightfx: bloom zero input yields zero output", "[m6][stage5]") {
  BloomSettings settings;
  const HdrImage out = bloom_cpu(solid_hdr(64, 64, {0.0f, 0.0f, 0.0f}), settings);
  for (const wf::Vec3& p : out.pixels) {
    REQUIRE(p.x == 0.0f);
    REQUIRE(p.y == 0.0f);
    REQUIRE(p.z == 0.0f);
  }
  // Below threshold-knee: also exactly zero.
  const HdrImage dim = bloom_cpu(solid_hdr(64, 64, {0.4f, 0.4f, 0.4f}), settings);
  for (const wf::Vec3& p : dim.pixels) REQUIRE(p.x == 0.0f);
}

TEST_CASE("lightfx: bloom constant field reaches analytic value", "[m6][stage5]") {
  BloomSettings settings;
  settings.threshold = 1.0f;
  settings.intensity = 0.6f;
  settings.max_mips = 4;
  const HdrImage out = bloom_cpu(solid_hdr(128, 128, {2.0f, 2.0f, 2.0f}), settings);
  const wf::Vec3 center = out.pixels[64 * 128 + 64];
  // Extract = 2.0 (above threshold+knee); equal level
  // weights -> intensity * 2.0 = 1.2.
  REQUIRE(std::fabs(center.x - 1.2f) < 0.05f);
}

TEST_CASE("lightfx: bloom impulse energy is conserved", "[m6][stage5]") {
  BloomSettings settings;
  settings.threshold = 0.5f;
  settings.intensity = 1.0f;
  settings.max_mips = 4;
  HdrImage hdr = solid_hdr(128, 128, {0.0f, 0.0f, 0.0f});
  hdr.pixels[64 * 128 + 64] = {16.0f, 16.0f, 16.0f};
  const HdrImage out = bloom_cpu(hdr, settings);
  double sum = 0.0;
  for (const wf::Vec3& p : out.pixels) sum += p.x;
  // Extracted energy at full res = 16 (single pixel);
  // pyramid accumulation preserves it within 10%.
  REQUIRE(sum > 14.4);
  REQUIRE(sum < 17.6);
}

// --- G3: volumetrics CPU --------------------------------------------

TEST_CASE("lightfx: volumetric transmittance matches Beer-Lambert", "[m6][stage5]") {
  VolumetricSettings settings;
  settings.density = 0.02f;
  settings.height_falloff = 0.0f;
  settings.steps = 32;
  const VolumetricResult result = volumetric_march_cpu(
      settings, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, 50.0f, {0.0f, 1.0f, 0.0f});
  const float expected = std::exp(-0.02f * 50.0f);
  REQUIRE(std::fabs(result.transmittance - expected) / expected < 1e-3f);
  // Height falloff reduces density above base height.
  settings.height_falloff = 0.05f;
  const VolumetricResult high = volumetric_march_cpu(
      settings, {0.0f, 100.0f, 0.0f}, {0.0f, 0.0f, -1.0f}, 50.0f, {0.0f, 1.0f, 0.0f});
  REQUIRE(high.transmittance > result.transmittance);
}

TEST_CASE("lightfx: HG phase integrates to one and beams follow the sun", "[m6][stage5]") {
  for (float g : {-0.5f, 0.0f, 0.3f, 0.8f}) {
    double integral = 0.0;
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
      const float cos_theta = -1.0f + 2.0f * (i + 0.5f) / n;
      integral += henyey_greenstein(cos_theta, g) * (2.0 / n);
    }
    integral *= 2.0 * 3.14159265358979;
    REQUIRE(std::fabs(integral - 1.0) < 1e-3);
  }
  VolumetricSettings settings;
  settings.density = 0.03f;
  settings.height_falloff = 0.0f;
  settings.anisotropy_g = 0.6f;
  const wf::Vec3 sun{0.0f, 0.0f, -1.0f};
  const auto toward = volumetric_march_cpu(settings, {0, 0, 0}, {0, 0, -1}, 40.0f, sun);
  const auto away = volumetric_march_cpu(settings, {0, 0, 0}, {0, 0, 1}, 40.0f, sun);
  REQUIRE(toward.inscatter.x > away.inscatter.x * 2.0f);
}

// --- G4: animation --------------------------------------------------

TEST_CASE("lightfx: animation tracks are exact and deterministic", "[m6][stage5]") {
  LightAnimationTrack track;
  track.keyframes = {{0.0f, 1.0f, {1, 1, 1}}, {2.0f, 3.0f, {1, 0, 0}}, {4.0f, 1.0f, {0, 0, 1}}};
  REQUIRE(sample_light_animation(track, 0.0f).intensity == 1.0f);
  REQUIRE(sample_light_animation(track, 2.0f).intensity == 3.0f);
  REQUIRE(sample_light_animation(track, 1.0f).intensity == 2.0f);
  REQUIRE(sample_light_animation(track, 3.0f).color.x == 0.5f);
  REQUIRE(sample_light_animation(track, 99.0f).intensity == 1.0f);
  track.loop = true;
  track.duration = 4.0f;
  REQUIRE(sample_light_animation(track, 5.0f).intensity ==
          sample_light_animation(track, 1.0f).intensity);
  // Flicker: deterministic and bounded.
  const float a = light_flicker_multiplier(42, 1.234f, 12.0f, 0.3f);
  const float b = light_flicker_multiplier(42, 1.234f, 12.0f, 0.3f);
  REQUIRE(a == b);
  REQUIRE(a >= 0.7f);
  REQUIRE(a <= 1.3f);
  REQUIRE(light_flicker_multiplier(42, 1.0f, 12.0f, 0.0f) == 1.0f);
}

// --- G5: tiers + environment ----------------------------------------

TEST_CASE("lightfx: tier profiles are monotone and world-invariant", "[m6][stage5]") {
  std::uint32_t prev_mips = 0;
  std::uint32_t prev_steps = 0;
  for (int i = 0; i < 5; ++i) {
    const auto profile = light_fx_tier_profile(static_cast<QualityTier>(i));
    REQUIRE(profile.bloom_mips >= prev_mips);
    REQUIRE(profile.volumetric_steps >= prev_steps);
    prev_mips = profile.bloom_mips;
    prev_steps = profile.volumetric_steps;
  }
  REQUIRE(light_fx_tier_profile(QualityTier::L0).volumetric_steps == 0);

  LightFxEnvironment env;
  env.sun_direction_to_light = {0.3f, 0.8f, 0.5f};
  env.fog_density = 0.015f;
  const std::uint64_t before = light_fx_environment_hash(env);
  LightFxSettings settings;
  for (int i = 0; i < 5; ++i) {
    LightFxSettings applied = light_fx_apply_tier(settings, static_cast<QualityTier>(i));
    applied.volumetrics = light_fx_apply_environment(applied.volumetrics, env);
    REQUIRE(applied.volumetrics.density == env.fog_density);
  }
  REQUIRE(light_fx_environment_hash(env) == before);
}

TEST_CASE("lightfx: flare ghosts lie on the sun axis", "[m6][stage5]") {
  FlareSettings settings;
  settings.enabled = true;
  settings.ghost_count = 4;
  const auto ghosts = flare_ghosts_cpu({0.2f, 0.3f}, settings, 1.0f);
  REQUIRE(ghosts.size() == 4);
  // Ghost i: center + (center-light)*spacing*i.
  REQUIRE(std::fabs(ghosts[0].position.x - (0.5f + 0.3f * 0.35f)) < 1e-6f);
  REQUIRE(std::fabs(ghosts[0].position.y - (0.5f + 0.2f * 0.35f)) < 1e-6f);
  REQUIRE(ghosts[1].intensity < ghosts[0].intensity);
  const auto occluded = flare_ghosts_cpu({0.2f, 0.3f}, settings, 0.0f);
  REQUIRE(occluded[0].intensity == 0.0f);
  settings.enabled = false;
  REQUIRE(flare_ghosts_cpu({0.2f, 0.3f}, settings, 1.0f).empty());
}

// --- G8: debug draw CPU ---------------------------------------------

TEST_CASE("debugdraw: primitive vertex counts are exact", "[m6][stage5]") {
  DebugDrawList list;
  list.begin_frame(0.0);
  list.line({0, 0, 0}, {1, 0, 0}, {1, 1, 1, 1});
  list.box({0, 0, 0}, {1, 1, 1}, {1, 0, 0, 1});
  list.sphere({0, 0, 0}, 1.0f, {0, 1, 0, 1}, 24);
  list.cross({0, 0, 0}, 0.5f, {0, 0, 1, 1});
  list.arrow({0, 0, 0}, {1, 0, 0}, {1, 1, 0, 1});
  const auto batches = list.build_batches();
  REQUIRE(batches.size() == 1);
  // 2 + 24 + 144 + 6 + 6 = 182 line vertices.
  REQUIRE(batches[0].line_vertices.size() == 182);
  REQUIRE(batches[0].tri_vertices.empty());
}

TEST_CASE("debugdraw: categories, caps and expiry are named and exact", "[m6][stage5]") {
  DebugDrawList list;
  list.begin_frame(0.0);
  list.box({0, 0, 0}, {1, 1, 1}, {1, 0, 0, 1}, DebugCategory::Physics);
  list.set_category_enabled(DebugCategory::Physics, false);
  REQUIRE(list.build_batches().empty());
  list.set_category_enabled(DebugCategory::Physics, true);
  list.set_vertex_cap(10);
  const auto batches = list.build_batches();
  REQUIRE(batches.size() == 1);
  REQUIRE(batches[0].line_vertices.empty());
  REQUIRE(batches[0].dropped_primitives == 1);
  REQUIRE(batches[0].dropped_vertices == 24);

  DebugDrawList persistent;
  persistent.begin_frame(0.0);
  persistent.persistent_line({0, 0, 0}, {1, 0, 0}, {1, 1, 1, 1}, 2.0);
  REQUIRE(persistent.stats().persistent_primitives == 1);
  persistent.begin_frame(1.0);
  REQUIRE(persistent.stats().persistent_primitives == 1);
  persistent.begin_frame(2.5);
  REQUIRE(persistent.stats().persistent_primitives == 0);
}

TEST_CASE("debugdraw: text glyphs produce exact quad counts", "[m6][stage5]") {
  // 'A' rows {2,5,7,5,5} -> 1+2+3+2+2 = 10 pixels.
  REQUIRE(DebugDrawList::text_pixel_count("A") == 10);
  REQUIRE(DebugDrawList::text_pixel_count("a") == 10);
  REQUIRE(DebugDrawList::text_pixel_count(" ") == 0);
  DebugDrawList list;
  list.begin_frame(0.0);
  list.text({0, 0, 0}, 1.0f, "A1", {1, 1, 1, 1}, {1, 0, 0}, {0, 1, 0});
  const auto batches = list.build_batches();
  REQUIRE(batches.size() == 1);
  const std::uint32_t pixels = DebugDrawList::text_pixel_count("A1");
  REQUIRE(batches[0].tri_vertices.size() == pixels * 6);
  REQUIRE(std::fabs(DebugDrawList::text_width(1.0f, "A1") - 0.2f * 7.0f) < 1e-6f);
}

// --- G6/G7/G9: GPU probes -------------------------------------------

TEST_CASE("lightfx gpu: bloom brightens above-threshold scene only", "[m6][stage5][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  scene.value().materials[1].emissive_factor = {4.0f, 4.0f, 4.0f};
  auto renderer = make_renderer(device);

  LightFxSettings fx;
  fx.enabled = true;
  fx.bloom.threshold = 0.5f;
  fx.bloom.intensity = 1.0f;
  fx.volumetrics.enabled = false;
  renderer.set_light_fx(fx);
  auto bloomed = renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(bloomed.ok());
  REQUIRE(renderer.light_fx_stats().active);
  REQUIRE(renderer.light_fx_stats().bloom_mips_used > 0);
  REQUIRE(!renderer.light_fx_stats().bloom_unavailable);
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);

  fx.bloom.threshold = 100.0f;
  renderer.set_light_fx(fx);
  auto unbloomed =
      renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(unbloomed.ok());
  REQUIRE(image_mean(bloomed.value(), 0) > image_mean(unbloomed.value(), 0) + 1.0);

  // Disabled LIGHT FX reproduces the legacy path exactly.
  LightFxSettings off;
  renderer.set_light_fx(off);
  auto legacy = renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(legacy.ok());
  auto legacy2 = renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(legacy2.ok());
  REQUIRE(legacy.value().rgba.size() == legacy2.value().rgba.size());
  REQUIRE(std::equal(legacy.value().rgba.begin(), legacy.value().rgba.end(),
                     legacy2.value().rgba.begin()));
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("lightfx gpu: volumetrics match CPU reference on background", "[m6][stage5][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  renderer.set_tier(QualityTier::L1);

  LightFxSettings fx;
  fx.enabled = true;
  fx.bloom.enabled = false;
  fx.volumetrics.enabled = true;
  fx.volumetrics.density = 0.02f;
  fx.volumetrics.height_falloff = 0.0f;
  fx.volumetrics.max_distance = 50.0f;
  fx.volumetrics.fog_color = {0.6f, 0.65f, 0.7f};
  fx.volumetrics.sun_intensity = 1.0f;
  fx.volumetrics.anisotropy_g = 0.0f;
  renderer.set_light_fx(fx);
  LightFxEnvironment env;
  env.sun_direction_to_light = scene.value().directional_light.direction_to_light;
  env.fog_density = 0.02f;
  env.fog_color = fx.volumetrics.fog_color;
  env.sun_intensity = 1.0f;
  renderer.set_light_fx_environment(env);

  auto image = renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(image.ok());
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);

  // Top-center pixel is background (clear color). CPU
  // expectation: HDR = clear*T + inscatter along the
  // camera forward ray clamped to max_distance.
  const wf::Camera& camera = scene.value().camera;
  const wf::Vec3 forward = (camera.target - camera.position()).normalized();
  VolumetricSettings vol = light_fx_apply_environment(
      light_fx_apply_tier(fx, QualityTier::L1).volumetrics, env);
  const VolumetricResult march = volumetric_march_cpu(
      vol, camera.position(), forward, vol.max_distance, env.sun_direction_to_light);
  const wf::Vec3 clear{0.08f, 0.09f, 0.11f};
  const wf::Vec3 hdr = clear * march.transmittance + march.inscatter;
  const wf::Vec3 expected = apply_exposure_tonemap(hdr, 0.0f);
  auto to_byte = [](float linear) {
    const float srgb = linear <= 0.0031308f
                           ? linear * 12.92f
                           : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
    return static_cast<int>(std::lround(std::clamp(srgb, 0.0f, 1.0f) * 255.0f));
  };
  // Composite exposure includes the legacy 1.1 factor.
  const int expected_r = to_byte(aces_tonemap(hdr.x * 1.1f));
  const int got_r = pixel_at(image.value(), 80, 4, 0);
  INFO("expected R=" << expected_r << " got=" << got_r << " T=" << march.transmittance);
  REQUIRE(std::abs(got_r - expected_r) <= 10);
  (void)expected;
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("lightfx gpu: auto exposure meters and adapts", "[m6][stage5][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  LightFxSettings fx;
  fx.enabled = true;
  fx.exposure_mode = ExposureMode::Auto;
  fx.exposure_ev = 0.0f;
  fx.adaptation_rate = 100.0f;  // converge in one frame for the probe
  renderer.set_light_fx(fx);
  auto first = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(first.ok());
  auto second = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(second.ok());
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);
  // Metered EV for this scene differs from 0 (dark clear +
  // lit geometry); adaptation moved the applied EV.
  REQUIRE(renderer.light_fx_stats().exposure_ev_applied != 0.0f);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("debugdraw gpu: depth-tested occluded, overlay visible", "[m6][stage5][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  const wf::Camera& camera = scene.value().camera;

  auto base = renderer.render_offscreen(device, scene.value(), camera, 160, 120);
  REQUIRE(base.ok());

  auto magenta_count = [](const wf::RenderedImage& image, std::uint32_t y0, std::uint32_t y1) {
    int count = 0;
    for (std::uint32_t y = y0; y < y1; ++y) {
      for (std::uint32_t x = 60; x < 100; ++x) {
        if (pixel_at(image, x, y, 0) > 150 && pixel_at(image, x, y, 2) > 150 &&
            pixel_at(image, x, y, 1) < 120) {
          ++count;
        }
      }
    }
    return count;
  };
  REQUIRE(magenta_count(base.value(), 0, 120) == 0);

  // Vertical line behind the box (box at origin, camera
  // orbiting at +z): z=-3, spanning y=-1..3. The box
  // occludes the center band; the segment above the box
  // stays visible when depth-tested.
  DebugDrawList tested;
  tested.begin_frame(0.0);
  tested.line({0, -1.0f, -3}, {0, 3.0f, -3}, {1, 0, 1, 1}, DebugCategory::Render,
              DebugDepthMode::DepthTested);
  renderer.set_debug_draw(&tested);
  auto occluded = renderer.render_offscreen(device, scene.value(), camera, 160, 120);
  REQUIRE(occluded.ok());
  const int occluded_band = magenta_count(occluded.value(), 55, 75);
  REQUIRE(magenta_count(occluded.value(), 0, 120) > 0);

  DebugDrawList overlay;
  overlay.begin_frame(0.0);
  overlay.line({0, -1.0f, -3}, {0, 3.0f, -3}, {1, 0, 1, 1}, DebugCategory::Render,
               DebugDepthMode::Overlay);
  renderer.set_debug_draw(&overlay);
  auto visible = renderer.render_offscreen(device, scene.value(), camera, 160, 120);
  REQUIRE(visible.ok());
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);
  // The box occludes most of the center band when
  // depth-tested; overlay draws the full segment.
  const int overlay_band = magenta_count(visible.value(), 55, 75);
  INFO("occluded_band=" << occluded_band << " overlay_band=" << overlay_band);
  REQUIRE(overlay_band > 0);
  REQUIRE(occluded_band * 2 < overlay_band);
  REQUIRE(renderer.debug_draw_stats().line_vertices == 2);
  renderer.set_debug_draw(nullptr);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

// --- G11: HQ screenshots --------------------------------------------

TEST_CASE("lightfx gpu: HQ screenshots 1920x1080", "[m6][stage5][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  scene.value().materials[1].emissive_factor = {2.5f, 1.8f, 1.2f};
  auto renderer = make_renderer(device);
  renderer.set_tier(QualityTier::L3);
  LightFxSettings fx;
  fx.enabled = true;
  fx.bloom.threshold = 0.7f;
  fx.bloom.intensity = 0.8f;
  fx.volumetrics.density = 0.015f;
  fx.volumetrics.height_falloff = 0.02f;
  fx.flare.enabled = true;
  renderer.set_light_fx(fx);
  LightFxEnvironment env;
  env.sun_direction_to_light = scene.value().directional_light.direction_to_light;
  env.fog_density = 0.015f;
  renderer.set_light_fx_environment(env);

  auto fx_image =
      renderer.render_offscreen(device, scene.value(), scene.value().camera, 1920, 1080);
  REQUIRE(fx_image.ok());
  REQUIRE(wf::write_png(evidence_path("hq_m6_stage5_lightfx.png"), fx_image.value()).ok());

  DebugDrawList debug;
  debug.begin_frame(0.0);
  debug.box({0, 0.75f, 0}, {1.0f, 1.0f, 1.0f}, {0, 1, 1, 1}, DebugCategory::Physics);
  debug.sphere({2.5f, 1.0f, 0}, 0.8f, {1, 1, 0, 1}, 32, DebugCategory::World);
  debug.arrow({-3, 0.2f, 0}, {-1, 1.5f, 0}, {1, 0, 0, 1}, DebugCategory::Gameplay);
  const wf::Camera& camera = scene.value().camera;
  const wf::Vec3 forward = (camera.target - camera.position()).normalized();
  const wf::Vec3 right = forward.cross({0, 1, 0}).normalized();
  const wf::Vec3 up = right.cross(forward).normalized();
  debug.text({-2.5f, 2.2f, 0}, 0.35f, "WEFT LIGHT FX", {1, 1, 1, 1}, right, up,
             DebugCategory::LightFx, DebugDepthMode::Overlay);
  renderer.set_debug_draw(&debug);
  auto debug_image =
      renderer.render_offscreen(device, scene.value(), scene.value().camera, 1920, 1080);
  REQUIRE(debug_image.ok());
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);
  REQUIRE(wf::write_png(evidence_path("hq_m6_stage5_debugdraw.png"), debug_image.value())
              .ok());
  renderer.set_debug_draw(nullptr);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}
