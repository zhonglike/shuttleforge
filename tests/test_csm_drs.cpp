// P1 CSM/DRS/quality presets CPU reference tests
// (2026-12-25). Software layer only; real GPU
// NOT_VERIFIED, no frame-cost or image-quality claim.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstring>
#include <vector>

#include "weftforge/render/csm_drs.h"

using namespace wf;
using namespace wf::render;

namespace {
bool near(float a, float b, float eps = 1e-4f) {
  return std::abs(a - b) <= eps;
}
}  // namespace

TEST_CASE("cascade splits are monotonic and cover range", "[csm]") {
  for (float lambda : {0.0f, 0.5f, 0.75f, 1.0f}) {
    const auto s = cascade_splits(0.5f, 300.0f, 4, lambda);
    REQUIRE(s.size() == 5);
    REQUIRE(near(s.front(), 0.5f));
    REQUIRE(near(s.back(), 300.0f));
    for (std::size_t i = 1; i < s.size(); ++i) REQUIRE(s[i] > s[i - 1]);
  }
  // Logarithmic bias packs more cascades near the camera.
  const auto uni = cascade_splits(0.5f, 300.0f, 4, 0.0f);
  const auto log = cascade_splits(0.5f, 300.0f, 4, 1.0f);
  REQUIRE(log[1] < uni[1]);
  REQUIRE(log[2] < uni[2]);
  // Invalid input rejected, not silently repaired.
  REQUIRE(cascade_splits(0.0f, 10.0f, 4, 0.5f).empty());
  REQUIRE(cascade_splits(10.0f, 5.0f, 4, 0.5f).empty());
  REQUIRE(cascade_splits(0.5f, 10.0f, 0, 0.5f).empty());
  REQUIRE(cascade_splits(0.5f, 10.0f, 4, 1.5f).empty());
}

TEST_CASE("cascade fit contains frustum slice in light NDC", "[csm]") {
  const Vec3 cam{10.0f, 5.0f, -20.0f};
  const Vec3 fwd{0.0f, 0.0f, 1.0f}, right{1.0f, 0.0f, 0.0f},
      up{0.0f, 1.0f, 0.0f};
  const Vec3 sun_dir{-0.4f, -1.0f, 0.25f};
  const auto splits = cascade_splits(0.5f, 160.0f, 3, 0.8f);
  for (std::uint32_t i = 0; i < 3; ++i) {
    const CascadeFit fit =
        fit_cascade(cam, fwd, right, up, 1.05f, 16.0f / 9.0f, splits[i],
                    splits[i + 1], sun_dir, 2048, 30.0f);
    REQUIRE(fit.valid);
    REQUIRE(fit.sphere_radius > 0.0f);
    REQUIRE(near(fit.texel_world_size,
                 2.0f * fit.sphere_radius / 2048.0f, 1e-6f));
    // All 8 slice corners project inside the ortho box.
    for (float d : {splits[i], splits[i + 1]}) {
      const float h = std::tan(1.05f * 0.5f) * d;
      const float w = h * (16.0f / 9.0f);
      for (float sx : {-1.0f, 1.0f})
        for (float sy : {-1.0f, 1.0f}) {
          const Vec3 corner = cam + fwd * d + right * (sx * w) + up * (sy * h);
          const Vec3 ndc = transform_point(fit.light_view_proj, corner);
          REQUIRE(ndc.x >= -1.001f);
          REQUIRE(ndc.x <= 1.001f);
          REQUIRE(ndc.y >= -1.001f);
          REQUIRE(ndc.y <= 1.001f);
          REQUIRE(ndc.z >= -0.001f);
          REQUIRE(ndc.z <= 1.001f);
        }
    }
  }
  REQUIRE(!fit_cascade(cam, fwd, right, up, 1.05f, 1.7f, 5.0f, 5.0f,
                        sun_dir, 1024, 0.0f)
               .valid);
}

TEST_CASE("texel snapping is stable under sub-texel camera motion",
          "[csm]") {
  const Vec3 fwd{0.0f, 0.0f, 1.0f}, right{1.0f, 0.0f, 0.0f},
      up{0.0f, 1.0f, 0.0f};
  const Vec3 sun_dir{0.0f, -1.0f, 0.35f};
  const CascadeFit a = fit_cascade({0, 2, 0}, fwd, right, up, 1.0f, 1.7f,
                                   0.5f, 40.0f, sun_dir, 1024, 10.0f);
  REQUIRE(a.valid);
  // Move camera by a quarter texel sideways: snapped
  // center must not move (no shadow swimming).
  const float shift = a.texel_world_size * 0.25f;
  const CascadeFit b = fit_cascade({shift, 2, 0}, fwd, right, up, 1.0f,
                                   1.7f, 0.5f, 40.0f, sun_dir, 1024, 10.0f);
  REQUIRE(b.valid);
  REQUIRE(near(a.snapped_center.x, b.snapped_center.x, 1e-5f));
  REQUIRE(near(a.snapped_center.y, b.snapped_center.y, 1e-5f));
  REQUIRE(near(a.snapped_center.z, b.snapped_center.z, 1e-5f));
}

TEST_CASE("cascade selection blends at far edge", "[csm]") {
  const auto splits = cascade_splits(0.5f, 160.0f, 3, 0.8f);
  const auto near_sel = cascade_for_distance(1.0f, splits, 0.1f);
  REQUIRE(near_sel.index == 0);
  REQUIRE(near_sel.blend_to_next == 0.0f);
  const float edge = splits[1] - (splits[1] - splits[0]) * 0.05f;
  const auto blend_sel = cascade_for_distance(edge, splits, 0.1f);
  REQUIRE(blend_sel.index == 0);
  REQUIRE(blend_sel.blend_to_next > 0.4f);
  REQUIRE(blend_sel.blend_to_next < 0.6f);
  const auto far_sel = cascade_for_distance(10000.0f, splits, 0.1f);
  REQUIRE(far_sel.index == 2);
  REQUIRE(far_sel.blend_to_next == 0.0f);
}

TEST_CASE("DRS shrinks over budget, grows under, holds in band", "[drs]") {
  DrsConfig cfg;
  cfg.target_frame_ms = 33.3f;
  cfg.min_scale = 0.5f;
  cfg.max_scale = 1.0f;
  DynamicResolutionController drs(cfg);
  float prev = drs.scale();
  for (int i = 0; i < 300; ++i) {
    const float s = drs.update(50.0f);  // sustained over budget
    REQUIRE(s <= prev + 1e-6f);
    REQUIRE(s >= 0.5f);
    prev = s;
  }
  REQUIRE(near(drs.scale(), 0.5f, 1e-4f));  // bottoms at floor

  DynamicResolutionController fast(cfg);
  fast.update(50.0f);
  for (int i = 0; i < 600; ++i) fast.update(10.0f);
  REQUIRE(near(fast.scale(), 1.0f, 1e-4f));  // recovers to ceiling

  DynamicResolutionController band(cfg);
  for (int i = 0; i < 120; ++i) band.update(33.3f);  // in dead band
  REQUIRE(band.scale() == 1.0f);
  REQUIRE(band.adjustments() == 0);

  // Invalid samples ignored, scale unchanged.
  const float before = band.scale();
  REQUIRE(band.update(0.0f) == before);
  REQUIRE(band.update(-5.0f) == before);
  REQUIRE(band.update(std::numeric_limits<float>::quiet_NaN()) == before);
}

TEST_CASE("DRS is deterministic for a fixed frame sequence", "[drs]") {
  auto run = [] {
    DynamicResolutionController d;
    std::vector<float> out;
    std::uint32_t seed = 12345;
    for (int i = 0; i < 500; ++i) {
      seed = seed * 1664525u + 1013904223u;
      const float ms = 12.0f + static_cast<float>((seed >> 16) % 4000) / 100.0f;
      out.push_back(d.update(ms));
    }
    return out;
  };
  const auto a = run();
  const auto b = run();
  REQUIRE(a.size() == b.size());
  REQUIRE(std::memcmp(a.data(), b.data(), a.size() * sizeof(float)) == 0);
  for (float s : a) {
    REQUIRE(s >= 0.5f);
    REQUIRE(s <= 1.0f);
  }
}

TEST_CASE("quality presets map to tiers and auto-select by headroom",
          "[drs]") {
  REQUIRE(quality_preset_low().quality_tier == 1);
  REQUIRE(quality_preset_medium().quality_tier == 2);
  REQUIRE(quality_preset_high().quality_tier == 3);
  REQUIRE(quality_preset_low().shadow_cascades <
          quality_preset_high().shadow_cascades);
  REQUIRE(quality_preset_low().drs_max_scale <=
          quality_preset_medium().drs_max_scale);
  REQUIRE(std::strcmp(auto_select_preset(10.0f, 33.3f).name, "high") == 0);
  REQUIRE(std::strcmp(auto_select_preset(30.0f, 33.3f).name, "medium") == 0);
  REQUIRE(std::strcmp(auto_select_preset(50.0f, 33.3f).name, "low") == 0);
  REQUIRE(std::strcmp(auto_select_preset(0.0f, 33.3f).name, "low") == 0);
  const DrsConfig c = drs_config_for_preset(quality_preset_low());
  REQUIRE(near(c.target_frame_ms, 1000.0f / 30.0f, 1e-3f));
  REQUIRE(c.min_scale == quality_preset_low().drs_min_scale);
}
