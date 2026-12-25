// WEFTFORGE M6 stage 4 (WF-M6-015) tests: temporal
// interfaces + motion vectors. Lavapipe functional
// verification only; GPU performance, RT, Windows and
// multi-frame motion correctness stay NOT VERIFIED
// (stage-4 admission: no inheritance from stage 3 PASS).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "weftforge/render/forward_plus.h"
#include "weftforge/render/temporal.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

using wf::render::FrameGenerationBackend;
using wf::render::HistoryResetReason;
using wf::render::MotionField;
using wf::render::MotionProbeInput;
using wf::render::RayReconstructionBackend;
using wf::render::SuperResolutionBackend;
using wf::render::TemporalFrameContext;
using wf::render::TemporalHistoryState;
using wf::render::TemporalImage;
using wf::render::TemporalInputs;
using wf::render::TemporalReconstructionBackend;

namespace {

wf::Mat4 test_vp(const wf::Vec3& eye, const wf::Vec3& target) {
  const wf::Mat4 view = wf::Mat4::look_at(eye, target, {0.0f, 1.0f, 0.0f});
  const wf::Mat4 proj = wf::Mat4::perspective(1.5707963f, 1.0f, 0.1f, 100.0f);
  return proj * view;
}

MotionProbeInput probe_input(const wf::Mat4& vp, const wf::Mat4& prev_vp,
                             const std::vector<wf::Vec3>& points) {
  MotionProbeInput input;
  input.width = static_cast<std::uint32_t>(points.size());
  input.height = 1;
  input.world_positions = points;
  input.previous_world_positions = points;
  input.covered.assign(points.size(), 1);
  input.view_proj = vp;
  input.previous_view_proj = prev_vp;
  return input;
}

TemporalImage solid_image(std::uint32_t w, std::uint32_t h, float r, float g, float b) {
  TemporalImage image;
  image.width = w;
  image.height = h;
  image.rgba.assign(static_cast<std::size_t>(w) * h * 4, 1.0f);
  for (std::size_t i = 0; i < static_cast<std::size_t>(w) * h; ++i) {
    image.rgba[i * 4] = r;
    image.rgba[i * 4 + 1] = g;
    image.rgba[i * 4 + 2] = b;
  }
  return image;
}

TemporalFrameContext base_frame(std::uint32_t w, std::uint32_t h) {
  TemporalFrameContext frame;
  frame.render_width = w;
  frame.render_height = h;
  frame.output_width = w;
  frame.output_height = h;
  frame.tier = wf::render::QualityTier::L1;
  frame.projection = wf::Mat4::perspective(1.0f, 1.0f, 0.1f, 100.0f);
  frame.frame_index = 1;
  return frame;
}

MotionField zero_motion(std::uint32_t w, std::uint32_t h) {
  MotionField field;
  field.width = w;
  field.height = h;
  field.pixels.assign(static_cast<std::size_t>(w) * h, wf::render::MotionVector{0.0f, 0.0f, true});
  return field;
}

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

float median_of(std::vector<float> values) {
  REQUIRE(!values.empty());
  std::sort(values.begin(), values.end());
  return values[values.size() / 2];
}

std::vector<float> valid_dx(const MotionField& field) {
  std::vector<float> out;
  for (const auto& pixel : field.pixels) {
    if (pixel.valid) out.push_back(pixel.dx_uv);
  }
  return out;
}

wf::render::ForwardPlusRenderer make_renderer(wf::rhi::Device& device) {
  wf::render::ForwardPlusRenderer renderer;
  const auto config = wf::render::forward_plus_budget(wf::render::QualityTier::L1).grid;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());
  return renderer;
}

}  // namespace

TEST_CASE("temporal: motion definition static probe is zero", "[m6][stage4]") {
  const wf::Mat4 vp = test_vp({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});
  const std::vector<wf::Vec3> points = {{0.0f, 0.0f, 0.0f}, {1.0f, 0.5f, -1.0f},
                                        {-2.0f, -1.0f, 1.0f}};
  auto field = wf::render::compute_motion_field_cpu(probe_input(vp, vp, points));
  REQUIRE(field.ok());
  REQUIRE(field.value().valid_count() == 3);
  for (const auto& pixel : field.value().pixels) {
    REQUIRE(pixel.valid);
    REQUIRE(pixel.dx_uv == Catch::Approx(0.0f).margin(1e-6f));
    REQUIRE(pixel.dy_uv == Catch::Approx(0.0f).margin(1e-6f));
  }
}

TEST_CASE("temporal: motion definition translation probe", "[m6][stage4]") {
  // Previous camera at x=0, current camera translated
  // +1 in x (same orientation). Point at origin, depth 5,
  // fov 90 (f=1): previous uv.x = 0.5, current ndc.x =
  // -1/5 = -0.2 -> uv.x = 0.4, so dx = +0.1 exactly.
  const wf::Mat4 prev_vp = test_vp({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});
  const wf::Mat4 vp = test_vp({1.0f, 0.0f, 5.0f}, {1.0f, 0.0f, 0.0f});
  const std::vector<wf::Vec3> points = {{0.0f, 0.0f, 0.0f}};
  auto field = wf::render::compute_motion_field_cpu(probe_input(vp, prev_vp, points));
  REQUIRE(field.ok());
  REQUIRE(field.value().pixels[0].valid);
  REQUIRE(field.value().pixels[0].dx_uv == Catch::Approx(0.1f).margin(1e-5f));
  REQUIRE(field.value().pixels[0].dy_uv == Catch::Approx(0.0f).margin(1e-5f));
}

TEST_CASE("temporal: motion definition rotation probe", "[m6][stage4]") {
  // Camera yaws right (target shifts +x): fixed points
  // move left on screen, so previous_uv - current_uv > 0
  // across the field, with perspective variation.
  const wf::Mat4 prev_vp = test_vp({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});
  const wf::Mat4 vp = test_vp({0.0f, 0.0f, 5.0f}, {0.5f, 0.0f, 0.0f});
  const std::vector<wf::Vec3> points = {{-2.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                                        {2.0f, 0.0f, 0.0f}};
  auto field = wf::render::compute_motion_field_cpu(probe_input(vp, prev_vp, points));
  REQUIRE(field.ok());
  for (const auto& pixel : field.value().pixels) {
    REQUIRE(pixel.valid);
    REQUIRE(pixel.dx_uv > 0.01f);
  }
  // Rotation field is not a constant shift.
  REQUIRE(std::fabs(field.value().pixels[0].dx_uv - field.value().pixels[2].dx_uv) > 0.001f);
}

TEST_CASE("temporal: motion invalid cases and jitter", "[m6][stage4]") {
  const wf::Mat4 vp = test_vp({0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 0.0f});
  MotionProbeInput input = probe_input(vp, vp, {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
                                                {0.0f, 0.0f, 0.0f}});
  input.previous_world_positions[0] = {0.0f, 0.0f, 10.0f};  // behind previous camera
  input.covered[1] = 0;                                     // no surface
  input.jitter_uv = {0.001f, -0.002f};
  auto field = wf::render::compute_motion_field_cpu(input);
  REQUIRE(field.ok());
  REQUIRE(!field.value().pixels[0].valid);
  REQUIRE(field.value().pixels[0].dx_uv == wf::render::kMotionInvalid);
  REQUIRE(!field.value().pixels[1].valid);
  // Static geometry + jitter delta: motion = prev jitter
  // - current jitter = (-0.001, +0.002).
  REQUIRE(field.value().pixels[2].valid);
  REQUIRE(field.value().pixels[2].dx_uv == Catch::Approx(-0.001f).margin(1e-6f));
  REQUIRE(field.value().pixels[2].dy_uv == Catch::Approx(0.002f).margin(1e-6f));
}

TEST_CASE("temporal: history reset reasons", "[m6][stage4]") {
  TemporalHistoryState state;
  TemporalFrameContext frame = base_frame(64, 64);
  frame.frame_index = 0;
  REQUIRE(state.evaluate(frame) == HistoryResetReason::FirstFrame);
  frame.frame_index = 3;
  REQUIRE(state.evaluate(frame) == HistoryResetReason::HistoryMissing);
  state.commit(frame);
  REQUIRE(state.evaluate(frame) == HistoryResetReason::None);

  TemporalFrameContext cut = frame;
  cut.camera_cut = true;
  REQUIRE(state.evaluate(cut) == HistoryResetReason::CameraCut);
  TemporalFrameContext resized = frame;
  resized.render_width = 32;
  REQUIRE(state.evaluate(resized) == HistoryResetReason::ResolutionChange);
  TemporalFrameContext tiered = frame;
  tiered.tier = wf::render::QualityTier::L2;
  REQUIRE(state.evaluate(tiered) == HistoryResetReason::TierChange);
  TemporalFrameContext projected = frame;
  projected.projection = wf::Mat4::perspective(1.2f, 1.0f, 0.1f, 100.0f);
  REQUIRE(state.evaluate(projected) == HistoryResetReason::ProjectionChange);
  TemporalFrameContext no_motion = frame;
  no_motion.motion_vectors_available = false;
  REQUIRE(state.evaluate(no_motion) == HistoryResetReason::CapabilityMissing);
  TemporalFrameContext no_history = frame;
  no_history.color_history_available = false;
  REQUIRE(state.evaluate(no_history) == HistoryResetReason::HistoryMissing);
  state.invalidate();
  REQUIRE(state.evaluate(frame) == HistoryResetReason::HistoryMissing);
}

TEST_CASE("temporal: reconstruction accepts static history", "[m6][stage4]") {
  TemporalReconstructionBackend backend;
  TemporalImage current = solid_image(4, 4, 0.5f, 0.25f, 0.75f);
  TemporalImage history = solid_image(4, 4, 0.5f, 0.25f, 0.75f);
  MotionField motion = zero_motion(4, 4);
  std::vector<float> depth(16, 5.0f);
  TemporalFrameContext frame = base_frame(4, 4);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &history;
  inputs.motion = &motion;
  inputs.current_depth = &depth;
  inputs.history_depth = &depth;
  inputs.frame = &frame;
  auto output = backend.execute(inputs);
  REQUIRE(output.ok());
  REQUIRE(output.value().history_used);
  REQUIRE(output.value().accepted_pixels == 16);
  REQUIRE(output.value().rejected_pixels == 0);
  REQUIRE(output.value().color.rgba == current.rgba);
}

TEST_CASE("temporal: reconstruction rejects disocclusion, clamps history", "[m6][stage4]") {
  TemporalReconstructionBackend backend;
  TemporalImage current;
  current.width = 4;
  current.height = 1;
  current.rgba = {0.0f, 0, 0, 1, 0.33f, 0, 0, 1, 0.66f, 0, 0, 1, 1.0f, 0, 0, 1};
  TemporalImage history = solid_image(4, 1, 1.0f, 0.0f, 0.0f);
  MotionField motion = zero_motion(4, 1);
  std::vector<float> current_depth = {5.0f, 5.0f, 5.0f, 5.0f};
  std::vector<float> history_depth = {5.0f, 5.0f, 10.0f, 5.0f};  // pixel 2 disoccluded
  TemporalFrameContext frame = base_frame(4, 1);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &history;
  inputs.motion = &motion;
  inputs.current_depth = &current_depth;
  inputs.history_depth = &history_depth;
  inputs.frame = &frame;
  auto output = backend.execute(inputs);
  REQUIRE(output.ok());
  REQUIRE(output.value().rejected_pixels == 1);
  REQUIRE(output.value().accepted_pixels == 3);
  // Disoccluded pixel: current passes through untouched.
  REQUIRE(output.value().color.pixel(2, 0)[0] == Catch::Approx(0.66f));
  // Pixel 1: history 1.0 clamped to neighborhood hi 0.66,
  // blended at weight 0.9: 0.33 + (0.66-0.33)*0.9 = 0.627.
  REQUIRE(output.value().color.pixel(1, 0)[0] == Catch::Approx(0.627f).margin(1e-4f));
}

TEST_CASE("temporal: reconstruction reset and capability paths", "[m6][stage4]") {
  TemporalReconstructionBackend backend;
  TemporalImage current = solid_image(4, 4, 0.2f, 0.2f, 0.2f);
  TemporalImage history = solid_image(4, 4, 0.9f, 0.9f, 0.9f);
  MotionField motion = zero_motion(4, 4);
  std::vector<float> depth(16, 5.0f);
  TemporalFrameContext frame = base_frame(4, 4);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &history;
  inputs.motion = &motion;
  inputs.current_depth = &depth;
  inputs.history_depth = &depth;
  inputs.frame = &frame;

  inputs.reset_reason = HistoryResetReason::CameraCut;
  auto reset_output = backend.execute(inputs);
  REQUIRE(reset_output.ok());
  REQUIRE(!reset_output.value().history_used);
  REQUIRE(reset_output.value().color.rgba == current.rgba);

  inputs.reset_reason = HistoryResetReason::None;
  inputs.motion = nullptr;
  auto no_motion = backend.execute(inputs);
  REQUIRE(!no_motion.ok());
  REQUIRE(no_motion.error().code == wf::ErrorCode::Unavailable);

  inputs.motion = &motion;
  inputs.current_depth = nullptr;
  auto no_depth = backend.execute(inputs);
  REQUIRE(!no_depth.ok());
  REQUIRE(no_depth.error().code == wf::ErrorCode::Unavailable);

  inputs.current_depth = &depth;
  MotionField wrong_size = zero_motion(2, 2);
  inputs.motion = &wrong_size;
  auto mismatch = backend.execute(inputs);
  REQUIRE(!mismatch.ok());
  REQUIRE(mismatch.error().code == wf::ErrorCode::InvalidArgument);
}

TEST_CASE("temporal: deterministic replay records", "[m6][stage4]") {
  TemporalReconstructionBackend backend;
  TemporalImage current = solid_image(4, 4, 0.3f, 0.4f, 0.5f);
  TemporalImage history = solid_image(4, 4, 0.35f, 0.45f, 0.55f);
  MotionField motion = zero_motion(4, 4);
  std::vector<float> depth(16, 5.0f);
  TemporalFrameContext frame = base_frame(4, 4);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &history;
  inputs.motion = &motion;
  inputs.current_depth = &depth;
  inputs.history_depth = &depth;
  inputs.frame = &frame;
  auto first = backend.execute(inputs);
  auto second = backend.execute(inputs);
  REQUIRE(first.ok());
  REQUIRE(second.ok());
  REQUIRE(first.value().color.rgba == second.value().color.rgba);
  const auto record_a = wf::render::make_replay_record(backend.info(), inputs, first.value());
  const auto record_b = wf::render::make_replay_record(backend.info(), inputs, second.value());
  REQUIRE(record_a.input_hash == record_b.input_hash);
  REQUIRE(record_a.output_hash == record_b.output_hash);
  REQUIRE(record_a.backend == "weft-temporal-reconstruction-cpu");
  REQUIRE(record_a.history_used);
}

TEST_CASE("temporal: super resolution spatial and temporal legs", "[m6][stage4]") {
  SuperResolutionBackend backend;
  TemporalImage current;
  current.width = 2;
  current.height = 2;
  current.rgba = {0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1};
  TemporalFrameContext frame = base_frame(2, 2);
  frame.output_width = 4;
  frame.output_height = 4;
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.frame = &frame;
  auto upscaled = backend.execute(inputs);
  REQUIRE(upscaled.ok());
  REQUIRE(upscaled.value().color.width == 4);
  REQUIRE(upscaled.value().color.height == 4);
  REQUIRE(!upscaled.value().history_used);
  REQUIRE(upscaled.value().color.pixel(0, 1)[0] < upscaled.value().color.pixel(3, 1)[0]);
  REQUIRE(upscaled.value().color.pixel(1, 1)[0] < upscaled.value().color.pixel(2, 1)[0]);

  // Identity size: Catmull-Rom at texel centers is exact.
  frame.output_width = 2;
  frame.output_height = 2;
  auto identity = backend.execute(inputs);
  REQUIRE(identity.ok());
  for (std::size_t i = 0; i < current.rgba.size(); ++i) {
    REQUIRE(identity.value().color.rgba[i] == Catch::Approx(current.rgba[i]).margin(1e-6f));
  }

  // Temporal leg: output-res history 1.0, current 0.0,
  // zero motion -> blend at weight cap 0.85.
  TemporalImage dark = solid_image(2, 2, 0.0f, 0.0f, 0.0f);
  TemporalImage bright_history = solid_image(2, 2, 1.0f, 1.0f, 1.0f);
  MotionField motion = zero_motion(2, 2);
  inputs.current_color = &dark;
  inputs.history_color = &bright_history;
  inputs.motion = &motion;
  auto accumulated = backend.execute(inputs);
  REQUIRE(accumulated.ok());
  REQUIRE(accumulated.value().history_used);
  REQUIRE(accumulated.value().color.pixel(0, 0)[0] == Catch::Approx(0.85f).margin(1e-4f));
  inputs.reset_reason = HistoryResetReason::ResolutionChange;
  auto reset = backend.execute(inputs);
  REQUIRE(reset.ok());
  REQUIRE(!reset.value().history_used);
  REQUIRE(reset.value().color.pixel(0, 0)[0] == Catch::Approx(0.0f).margin(1e-6f));
}

TEST_CASE("temporal: frame generation midpoint and fallbacks", "[m6][stage4]") {
  FrameGenerationBackend backend;
  TemporalImage previous;
  previous.width = 8;
  previous.height = 1;
  TemporalImage current;
  current.width = 8;
  current.height = 1;
  previous.rgba.assign(32, 0.0f);
  current.rgba.assign(32, 0.0f);
  for (int x = 0; x < 8; ++x) {
    previous.rgba[x * 4] = x >= 4 ? 1.0f : 0.0f;
    previous.rgba[x * 4 + 3] = 1.0f;
    current.rgba[x * 4] = x >= 6 ? 1.0f : 0.0f;
    current.rgba[x * 4 + 3] = 1.0f;
  }
  MotionField motion;
  motion.width = 8;
  motion.height = 1;
  motion.pixels.assign(8, wf::render::MotionVector{-0.25f, 0.0f, true});
  motion.pixels[0].valid = false;  // fallback probe
  TemporalFrameContext frame = base_frame(8, 1);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &previous;
  inputs.motion = &motion;
  inputs.frame = &frame;
  auto midpoint = backend.execute(inputs);
  REQUIRE(midpoint.ok());
  REQUIRE(midpoint.value().temporal_position == Catch::Approx(0.5f));
  // Edge moved 4 -> 6; midpoint edge sits at 5.
  REQUIRE(midpoint.value().color.pixel(4, 0)[0] < 0.25f);
  REQUIRE(midpoint.value().color.pixel(5, 0)[0] > 0.75f);
  // Invalid motion falls back to the current frame.
  REQUIRE(midpoint.value().color.pixel(0, 0)[0] == Catch::Approx(current.pixel(0, 0)[0]));
  REQUIRE(midpoint.value().rejected_pixels >= 1);

  inputs.motion = nullptr;
  auto no_motion = backend.execute(inputs);
  REQUIRE(!no_motion.ok());
  REQUIRE(no_motion.error().code == wf::ErrorCode::Unavailable);
  inputs.motion = &motion;
  inputs.reset_reason = HistoryResetReason::CameraCut;
  auto cut = backend.execute(inputs);
  REQUIRE(!cut.ok());
  REQUIRE(cut.error().code == wf::ErrorCode::Unavailable);
}

TEST_CASE("temporal: ray reconstruction capability gate and denoise", "[m6][stage4]") {
  RayReconstructionBackend unavailable(false);
  REQUIRE(!unavailable.info().available);
  TemporalImage current = solid_image(4, 4, 0.5f, 0.5f, 0.5f);
  TemporalFrameContext frame = base_frame(4, 4);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.frame = &frame;
  auto refused = unavailable.execute(inputs);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == wf::ErrorCode::Unavailable);

  RayReconstructionBackend backend(true);
  REQUIRE(backend.info().available);
  TemporalImage noisy;
  noisy.width = 4;
  noisy.height = 4;
  noisy.rgba.assign(64, 1.0f);
  for (std::uint32_t y = 0; y < 4; ++y) {
    for (std::uint32_t x = 0; x < 4; ++x) {
      const float value = ((x + y) % 2 == 0) ? 0.0f : 1.0f;
      noisy.pixel(x, y)[0] = value;
      noisy.pixel(x, y)[1] = value;
      noisy.pixel(x, y)[2] = value;
    }
  }
  MotionField motion = zero_motion(4, 4);
  std::vector<float> depth(16, 5.0f);
  inputs.current_color = &noisy;
  inputs.motion = &motion;
  inputs.current_depth = &depth;
  inputs.reset_reason = HistoryResetReason::FirstFrame;
  auto denoised = backend.execute(inputs);
  REQUIRE(denoised.ok());
  REQUIRE(!denoised.value().history_used);
  const float center = denoised.value().color.pixel(1, 1)[0];
  REQUIRE(center > 0.05f);
  REQUIRE(center < 0.95f);
  auto variance = [](const TemporalImage& image) {
    double mean = 0.0;
    for (std::size_t i = 0; i < 16; ++i) mean += image.rgba[i * 4];
    mean /= 16.0;
    double var = 0.0;
    for (std::size_t i = 0; i < 16; ++i) {
      const double d = image.rgba[i * 4] - mean;
      var += d * d;
    }
    return var / 16.0;
  };
  REQUIRE(variance(denoised.value().color) < variance(noisy));
}

TEST_CASE("temporal: four interfaces are separate backends", "[m6][stage4]") {
  TemporalReconstructionBackend tr;
  SuperResolutionBackend sr;
  FrameGenerationBackend fg;
  RayReconstructionBackend rr(false);
  REQUIRE(tr.info().kind == wf::render::TemporalBackendKind::TemporalReconstruction);
  REQUIRE(sr.info().kind == wf::render::TemporalBackendKind::SuperResolution);
  REQUIRE(fg.info().kind == wf::render::TemporalBackendKind::FrameGeneration);
  REQUIRE(rr.info().kind == wf::render::TemporalBackendKind::RayReconstruction);
  REQUIRE(std::string(tr.info().name) != sr.info().name);
  REQUIRE(std::string(sr.info().name) != fg.info().name);
  REQUIRE(std::string(fg.info().name) != rr.info().name);
}

TEST_CASE("forward-plus motion: static probe", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  auto first = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(first.ok());
  REQUIRE(first.value().reset_reason == HistoryResetReason::FirstFrame);
  REQUIRE(first.value().motion.valid_count() == 0);
  auto second = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(second.ok());
  REQUIRE(second.value().reset_reason == HistoryResetReason::None);
  INFO(device.validation_first_error());
  REQUIRE(device.validation_error_count() == 0);
  const MotionField& field = second.value().motion;
  REQUIRE(field.valid_count() > 1000);
  REQUIRE(field.valid_count() < field.pixels.size());  // background stays invalid
  float worst = 0.0f;
  for (const auto& pixel : field.pixels) {
    if (!pixel.valid) continue;
    worst = std::max(worst, std::fabs(pixel.dx_uv));
    worst = std::max(worst, std::fabs(pixel.dy_uv));
  }
  REQUIRE(worst < 1e-3f);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus motion: translation and rotation probes", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  wf::Camera camera = scene.value().camera;
  REQUIRE(renderer.render_frame(device, scene.value(), camera, 160, 120).ok());

  // Pure translation: orbit target (and thus camera)
  // shifts +x; the scene moves left on screen, so
  // previous_uv - current_uv > 0.
  camera.target.x += 0.5f;
  auto translated = renderer.render_frame(device, scene.value(), camera, 160, 120);
  REQUIRE(translated.ok());
  const std::vector<float> dxs = valid_dx(translated.value().motion);
  REQUIRE(dxs.size() > 1000);
  const float median = median_of(dxs);
  REQUIRE(median > 0.002f);
  std::size_t positive = 0;
  for (float dx : dxs) {
    if (dx > 0.0f) ++positive;
  }
  REQUIRE(static_cast<double>(positive) / static_cast<double>(dxs.size()) > 0.9);

  // Rotation: pure yaw about the camera center (position
  // fixed, target recomputed so position() is unchanged);
  // the field is sign-consistent.
  const wf::Vec3 fixed_position = camera.position();
  camera.yaw += 0.05f;
  const wf::Vec3 new_offset = camera.position() - camera.target;
  camera.target = fixed_position - new_offset;
  REQUIRE((camera.position() - fixed_position).length() < 1e-4f);
  auto rotated = renderer.render_frame(device, scene.value(), camera, 160, 120);
  REQUIRE(rotated.ok());
  const std::vector<float> rdxs = valid_dx(rotated.value().motion);
  REQUIRE(rdxs.size() > 1000);
  const float rmedian = median_of(rdxs);
  REQUIRE(std::fabs(rmedian) > 0.001f);
  std::size_t same_sign = 0;
  for (float dx : rdxs) {
    if ((dx > 0.0f) == (rmedian > 0.0f)) ++same_sign;
  }
  REQUIRE(static_cast<double>(same_sign) / static_cast<double>(rdxs.size()) > 0.9);
  REQUIRE(device.validation_error_count() == 0);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus motion: object motion stands out", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  REQUIRE(renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120).ok());
  scene.value().nodes[1].transform.position.x += 0.6f;  // box node
  auto moved = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(moved.ok());
  const std::vector<float> dxs = valid_dx(moved.value().motion);
  REQUIRE(dxs.size() > 1000);
  const float median = median_of(dxs);
  REQUIRE(std::fabs(median) < 1e-3f);  // static background dominates the median
  std::size_t fast = 0;
  float worst = 0.0f;
  for (float dx : dxs) {
    if (std::fabs(dx) > 0.005f) ++fast;
    worst = std::max(worst, std::fabs(dx));
  }
  REQUIRE(fast >= 30);
  REQUIRE(worst > 0.01f);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus motion: resolution tier and cut resets", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  REQUIRE(renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120).ok());
  auto resized = renderer.render_frame(device, scene.value(), scene.value().camera, 128, 96);
  REQUIRE(resized.ok());
  REQUIRE(resized.value().reset_reason == HistoryResetReason::ResolutionChange);
  REQUIRE(resized.value().motion.valid_count() == 0);
  auto settled = renderer.render_frame(device, scene.value(), scene.value().camera, 128, 96);
  REQUIRE(settled.ok());
  REQUIRE(settled.value().reset_reason == HistoryResetReason::None);
  REQUIRE(settled.value().motion.valid_count() > 500);

  renderer.set_tier(wf::render::QualityTier::L2);
  auto tiered = renderer.render_frame(device, scene.value(), scene.value().camera, 128, 96);
  REQUIRE(tiered.ok());
  REQUIRE(tiered.value().reset_reason == HistoryResetReason::TierChange);
  REQUIRE(tiered.value().motion.valid_count() == 0);

  renderer.notify_camera_cut();
  auto cut = renderer.render_frame(device, scene.value(), scene.value().camera, 128, 96);
  REQUIRE(cut.ok());
  REQUIRE(cut.value().reset_reason == HistoryResetReason::CameraCut);
  REQUIRE(cut.value().motion.valid_count() == 0);
  REQUIRE(device.validation_error_count() == 0);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus motion: jitter delta and disabled path", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  renderer.set_jitter_enabled(true);
  auto first = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(first.ok());
  auto second = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(second.ok());
  // Static scene: motion equals the jitter delta
  // (previous_jitter - current_jitter) in UV units.
  const float expected_dx =
      second.value().temporal.previous_jitter_uv.x - second.value().temporal.jitter_uv.x;
  REQUIRE(std::fabs(expected_dx) > 1e-4f);
  const float median = median_of(valid_dx(second.value().motion));
  REQUIRE(median == Catch::Approx(expected_dx).margin(2e-4f));

  renderer.set_motion_enabled(false);
  auto disabled = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(disabled.ok());
  REQUIRE(!disabled.value().temporal.motion_vectors_available);
  REQUIRE(disabled.value().motion.pixels.empty());
  // Temporal backends refuse by name without motion.
  TemporalReconstructionBackend backend;
  TemporalImage current = solid_image(160, 120, 0.5f, 0.5f, 0.5f);
  std::vector<float> depth(160 * 120, 5.0f);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.current_depth = &depth;
  inputs.frame = &disabled.value().temporal;
  auto refused = backend.execute(inputs);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == wf::ErrorCode::Unavailable);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus motion: GPU field feeds reconstruction", "[m6][stage4][gpu]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  auto renderer = make_renderer(device);
  auto first = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(first.ok());
  auto second = renderer.render_frame(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(second.ok());

  auto to_temporal = [](const wf::RenderedImage& image) {
    TemporalImage out;
    out.width = image.width;
    out.height = image.height;
    out.rgba.resize(image.rgba.size());
    for (std::size_t i = 0; i < image.rgba.size(); ++i) {
      out.rgba[i] = static_cast<float>(image.rgba[i]) / 255.0f;
    }
    return out;
  };
  TemporalImage current = to_temporal(second.value().color);
  TemporalImage history = to_temporal(first.value().color);
  std::vector<float> depth(160 * 120, 5.0f);
  TemporalInputs inputs;
  inputs.current_color = &current;
  inputs.history_color = &history;
  inputs.motion = &second.value().motion;
  inputs.current_depth = &depth;
  inputs.history_depth = &depth;
  inputs.frame = &second.value().temporal;
  inputs.reset_reason = second.value().reset_reason;
  TemporalReconstructionBackend backend;
  auto output = backend.execute(inputs);
  REQUIRE(output.ok());
  REQUIRE(output.value().history_used);
  REQUIRE(output.value().accepted_pixels == second.value().motion.valid_count());
  // Identical static renders: reconstruction reproduces
  // the current frame up to bilinear resampling of the
  // (near-zero) motion offsets.
  float worst = 0.0f;
  for (std::size_t i = 0; i < current.rgba.size(); ++i) {
    worst = std::max(worst, std::fabs(output.value().color.rgba[i] - current.rgba[i]));
  }
  REQUIRE(worst <= 2.0f / 255.0f);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}
