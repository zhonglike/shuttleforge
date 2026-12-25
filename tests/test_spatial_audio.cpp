// Spatial audio deepening tests (2026-12-25): attenuation
// models, direction/pan, Doppler, cone, procedural HRTF
// approximation, occlusion mapping + smoothing, Sabine
// RT60, early reflections, Schroeder reverb tail measure,
// spatial voice processor channel-energy direction.
// Offline only; real audio device NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <vector>

#include "weftforge/framework/spatial_audio.h"

using namespace wf;
using namespace wf::framework;

namespace {
bool near(float a, float b, float eps = 1e-4f) { return std::abs(a - b) <= eps; }
double energy(const std::vector<float>& interleaved, int channel,
              std::size_t begin_frame = 0, std::size_t end_frame = SIZE_MAX) {
  double acc = 0;
  const std::size_t frames = interleaved.size() / 2;
  end_frame = std::min(end_frame, frames);
  for (std::size_t f = begin_frame; f < end_frame; ++f) {
    const double s = interleaved[f * 2 + channel];
    acc += s * s;
  }
  return acc;
}
std::vector<float> sine_mono(std::size_t frames, float freq, float sr = 48000) {
  std::vector<float> out(frames);
  for (std::size_t i = 0; i < frames; ++i)
    out[i] = 0.5f * std::sin(2.0f * kPiF * freq * float(i) / sr);
  return out;
}
SpatialRenderParams params_at(float x, float z, bool hrtf = true) {
  SpatialRenderParams p;
  p.listener.position = {0, 0, 0};
  p.listener.forward = {0, 0, -1};
  p.listener.up = {0, 1, 0};
  p.source.position = {x, 0, z};
  p.use_hrtf = hrtf;
  return p;
}
}  // namespace

TEST_CASE("attenuation models analytic values and rejects", "[spatialaudio]") {
  AttenuationParams p;
  p.min_distance_m = 1.0f;
  p.max_distance_m = 50.0f;
  REQUIRE(validate_attenuation(p).ok());
  p.model = AttenuationModel::InverseDistance;
  REQUIRE(near(attenuation_gain(p, 0.5f), 1.0f));
  REQUIRE(near(attenuation_gain(p, 2.0f), 0.5f));
  REQUIRE(near(attenuation_gain(p, 10.0f), 0.1f));
  REQUIRE(attenuation_gain(p, 50.0f) == 0.0f);
  p.model = AttenuationModel::InverseSquare;
  REQUIRE(near(attenuation_gain(p, 2.0f), 0.25f));
  REQUIRE(near(attenuation_gain(p, 10.0f), 0.01f));
  p.model = AttenuationModel::Linear;
  REQUIRE(near(attenuation_gain(p, 25.5f), 0.5f));  // midpoint of 1..50
  REQUIRE(near(attenuation_gain(p, 1.0f), 1.0f));
  p.model = AttenuationModel::Logarithmic;
  // ln(50/d)/ln(50) = 0.5 at d = sqrt(50).
  REQUIRE(near(attenuation_gain(p, std::sqrt(50.0f)), 0.5f, 1e-3f));
  // Monotonic decrease for every model.
  for (auto model : {AttenuationModel::InverseDistance,
                     AttenuationModel::InverseSquare, AttenuationModel::Linear,
                     AttenuationModel::Logarithmic}) {
    p.model = model;
    float prev = 2.0f;
    for (float d = 1.0f; d < 50.0f; d *= 1.5f) {
      const float g = attenuation_gain(p, d);
      REQUIRE(g < prev);
      REQUIRE(g >= 0.0f);
      prev = g;
    }
  }
  AttenuationParams bad;
  bad.min_distance_m = 0.0f;
  REQUIRE(!validate_attenuation(bad).ok());
  bad.min_distance_m = 5.0f;
  bad.max_distance_m = 5.0f;
  REQUIRE(!validate_attenuation(bad).ok());
  bad.max_distance_m = 50.0f;
  bad.rolloff = -1.0f;
  REQUIRE(!validate_attenuation(bad).ok());
}

TEST_CASE("direction azimuth elevation pan endpoints", "[spatialaudio]") {
  ListenerPose listener;
  listener.position = {0, 0, 0};
  listener.forward = {0, 0, -1};
  listener.up = {0, 1, 0};
  auto front = spatial_direction(listener, {0, 0, -5});
  REQUIRE(front.ok());
  REQUIRE(near(front.value().azimuth_rad, 0.0f));
  REQUIRE(near(front.value().pan, 0.0f));
  REQUIRE(near(front.value().distance_m, 5.0f));
  auto right = spatial_direction(listener, {5, 0, 0});
  REQUIRE(near(right.value().azimuth_rad, kPiF * 0.5f, 1e-5f));
  REQUIRE(near(right.value().pan, 1.0f));
  auto left = spatial_direction(listener, {-5, 0, 0});
  REQUIRE(near(left.value().pan, -1.0f));
  auto behind = spatial_direction(listener, {0, 0, 5});
  REQUIRE(near(std::abs(behind.value().azimuth_rad), kPiF, 1e-5f));
  REQUIRE(near(behind.value().pan, 0.0f, 1e-5f));
  auto above = spatial_direction(listener, {0, 5, 0});
  REQUIRE(near(above.value().elevation_rad, kPiF * 0.5f, 1e-5f));
  // Equal-power endpoints and center.
  float l = 0, r = 0;
  equal_power_pan_gains(-1.0f, &l, &r);
  REQUIRE(near(l, 1.0f));
  REQUIRE(near(r, 0.0f));
  equal_power_pan_gains(1.0f, &l, &r);
  REQUIRE(near(l, 0.0f));
  REQUIRE(near(r, 1.0f));
  equal_power_pan_gains(0.0f, &l, &r);
  REQUIRE(near(l * l + r * r, 1.0f));  // constant power
  // Degenerate listener basis named-rejected.
  ListenerPose bad = listener;
  bad.up = {0, 0, -1};
  REQUIRE(!spatial_direction(bad, {0, 0, -5}).ok());
}

TEST_CASE("doppler ratio analytic and resample", "[spatialaudio]") {
  ListenerPose listener;
  listener.position = {0, 0, 0};
  SourcePose source;
  source.position = {0, 0, -100};
  auto still = doppler_ratio(listener, source);
  REQUIRE(still.ok());
  REQUIRE(near(still.value(), 1.0f));
  source.velocity = {0, 0, 34.3f};  // toward listener at c/10
  auto approaching = doppler_ratio(listener, source);
  REQUIRE(near(approaching.value(), 343.0f / (343.0f - 34.3f), 1e-4f));
  source.velocity = {0, 0, -34.3f};  // receding
  auto receding = doppler_ratio(listener, source);
  REQUIRE(near(receding.value(), 343.0f / (343.0f + 34.3f), 1e-4f));
  // Tangential motion: no shift.
  source.velocity = {50.0f, 0, 0};
  REQUIRE(near(doppler_ratio(listener, source).value(), 1.0f));
  // Listener moving toward source.
  source.velocity = {0, 0, 0};
  listener.velocity = {0, 0, -34.3f};
  REQUIRE(near(doppler_ratio(listener, source).value(),
               (343.0f + 34.3f) / 343.0f, 1e-4f));
  // Supersonic radial approach named-rejected.
  listener.velocity = {0, 0, 0};
  source.velocity = {0, 0, 400.0f};
  REQUIRE(!doppler_ratio(listener, source).ok());
  // Resample: ratio 2 halves length, ratio 0.5 doubles.
  auto in = sine_mono(4800, 480.0f);
  auto up = doppler_resample_mono(in, 2.0f);
  REQUIRE(up.ok());
  REQUIRE(up.value().size() == 2400);
  auto down = doppler_resample_mono(in, 0.5f);
  REQUIRE(down.value().size() == 9600);
  REQUIRE(!doppler_resample_mono(in, 0.0f).ok());
}

TEST_CASE("cone directivity inner outer smoothstep", "[spatialaudio]") {
  SourcePose source;
  source.position = {0, 0, 0};
  source.forward = {0, 0, -1};
  ConeParams cone;
  cone.inner_angle_deg = 60.0f;
  cone.outer_angle_deg = 120.0f;
  cone.outer_gain = 0.1f;
  REQUIRE(near(cone_gain(source, {0, 0, -5}, cone).value(), 1.0f));
  REQUIRE(near(cone_gain(source, {0, 0, 5}, cone).value(), 0.1f));
  // 45 degrees off-axis is mid-transition (half-angles 30/60):
  // smoothstep(0.5)=0.5 -> gain 0.55.
  const float s = 5.0f * 0.70710678f;
  REQUIRE(near(cone_gain(source, {s, 0, -s}, cone).value(), 0.55f, 1e-3f));
  ConeParams omni;  // default 360: full gain everywhere
  REQUIRE(near(cone_gain(source, {0, 0, 5}, omni).value(), 1.0f));
  ConeParams bad;
  bad.inner_angle_deg = 200.0f;
  bad.outer_angle_deg = 100.0f;
  REQUIRE(!cone_gain(source, {0, 0, -5}, bad).ok());
}

TEST_CASE("hrtf approximation itd ild shadow table", "[spatialaudio]") {
  auto front = hrtf_approx_coeffs(0.0f, 0.0f);
  REQUIRE(near(front.delay_s_left, 0.0f));
  REQUIRE(near(front.delay_s_right, 0.0f));
  REQUIRE(near(front.gain_left, front.gain_right));
  REQUIRE(near(front.lowpass_hz_left, front.lowpass_hz_right));
  auto right = hrtf_approx_coeffs(kPiF * 0.5f, 0.0f);
  // Woodworth max ITD ~ (0.0875/343)*(pi/2+1) = 0.656 ms.
  REQUIRE(right.delay_s_left > 0.00055f);
  REQUIRE(right.delay_s_left < 0.00075f);
  REQUIRE(right.delay_s_right == 0.0f);
  REQUIRE(right.gain_right > right.gain_left);
  REQUIRE(right.lowpass_hz_left < right.lowpass_hz_right * 0.5f);
  auto left = hrtf_approx_coeffs(-kPiF * 0.5f, 0.0f);
  REQUIRE(near(left.delay_s_right, right.delay_s_left, 1e-6f));
  REQUIRE(near(left.gain_left, right.gain_right, 1e-6f));
  // Behind: ITD folds back toward zero, gains slightly lower.
  auto behind = hrtf_approx_coeffs(kPiF, 0.0f);
  REQUIRE(near(behind.delay_s_left, 0.0f, 1e-6f));
  REQUIRE(behind.gain_left < front.gain_left);
  auto table = generate_hrtf_table(24);
  REQUIRE(table.size() == 24);
  REQUIRE(near(table[0].azimuth_deg, -180.0f));
  REQUIRE(near(table[12].azimuth_deg, 0.0f));
  REQUIRE(generate_hrtf_table(0).empty());
}

TEST_CASE("occlusion mapping and parameter smoothing", "[spatialaudio]") {
  OcclusionInput clear{0.0f, 0.0f};
  REQUIRE(near(occlusion_gain(clear), 1.0f));
  REQUIRE(near(occlusion_cutoff_hz(clear), 18000.0f, 1.0f));
  OcclusionInput blocked{1.0f, 0.0f};
  REQUIRE(near(occlusion_gain(blocked), 0.15f));
  REQUIRE(near(occlusion_cutoff_hz(blocked), 400.0f, 1.0f));
  OcclusionInput glass{1.0f, 1.0f};  // fully covered but transparent
  REQUIRE(near(occlusion_gain(glass), 1.0f));
  REQUIRE(near(occlusion_cutoff_hz(glass), 18000.0f, 1.0f));
  OcclusionInput half{0.5f, 0.0f};
  // Log-domain midpoint: sqrt(18000*400) = 2683 Hz.
  REQUIRE(near(occlusion_cutoff_hz(half), std::sqrt(18000.0f * 400.0f), 2.0f));
  REQUIRE(!validate_occlusion(OcclusionInput{1.5f, 0.0f}).ok());
  REQUIRE(!validate_occlusion(OcclusionInput{0.0f, -0.1f}).ok());
  // Smoother: first sample snaps, then exponential approach
  // without overshoot (click-free ramp).
  ParameterSmoother smoother{0.0f, 0.03f, false};
  REQUIRE(near(smoother.process(1.0f, 0.001f), 1.0f));
  smoother.reset(0.0f);
  float prev = 0.0f;
  for (int i = 0; i < 200; ++i) {
    const float v = smoother.process(1.0f, 0.001f);
    REQUIRE(v >= prev);
    REQUIRE(v <= 1.0f);
    prev = v;
  }
  REQUIRE(prev > 0.99f);  // 200 ms >> tau 30 ms
}

TEST_CASE("sabine rt60 early reflections presets node bridge",
          "[spatialaudio]") {
  RoomParams room;
  room.dims_m = {5, 3, 4};  // V=60, S=2*(20+12+15)=94
  room.absorption.fill(0.2f);
  auto rt60 = rt60_sabine_s(room);
  REQUIRE(rt60.ok());
  REQUIRE(near(rt60.value(), 0.161f * 60.0f / (94.0f * 0.2f), 1e-3f));
  // More absorption -> shorter RT60.
  RoomParams damped = room;
  damped.absorption.fill(0.8f);
  REQUIRE(rt60_sabine_s(damped).value() < rt60.value() * 0.3f);
  RoomParams bad = room;
  bad.absorption[0] = 0.0f;
  REQUIRE(!rt60_sabine_s(bad).ok());
  bad = room;
  bad.dims_m.x = -1.0f;
  REQUIRE(!rt60_sabine_s(bad).ok());

  auto taps = early_reflections(room, {2.5f, 1.5f, 2.0f}, {2.5f, 1.5f, 3.0f});
  REQUIRE(taps.ok());
  REQUIRE(taps.value().size() == 6);
  for (std::size_t i = 1; i < taps.value().size(); ++i)
    REQUIRE(taps.value()[i].delay_s >= taps.value()[i - 1].delay_s);
  // Nearest wall is +z (listener 1 m from it, image 2 m
  // behind listener plane): delay = 3/343? Image z=6,
  // listener z=3 -> dist 3 m... floor image y=-1.5,
  // dy=3, dz=1 -> dist sqrt(10)=3.16. So +z tap first.
  REQUIRE(taps.value().front().wall == 5);
  REQUIRE(near(taps.value().front().delay_s, 3.0f / 343.0f, 1e-5f));
  REQUIRE(!early_reflections(room, {99, 1, 1}, {2, 1, 2}).ok());

  // Presets sane and ordered: cave longest, cabin shortest.
  REQUIRE(reverb_preset(ReverbPreset::Cave).rt60_s >
          reverb_preset(ReverbPreset::Forest).rt60_s);
  REQUIRE(reverb_preset(ReverbPreset::Cabin).rt60_s <
          reverb_preset(ReverbPreset::Seaside).rt60_s);
  for (auto preset : {ReverbPreset::Forest, ReverbPreset::Cave,
                      ReverbPreset::Cabin, ReverbPreset::Seaside})
    REQUIRE(validate_reverb(reverb_preset(preset)).ok());
  // Node-graph bridge: feedback decays 60 dB in RT60.
  auto node = make_reverb_delay_node("verb", "src",
                                     reverb_preset(ReverbPreset::Cave));
  REQUIRE(node.ok());
  REQUIRE(node.value().type == AudioNodeType::Delay);
  const float repeats = 3.8f / node.value().delay_s;
  REQUIRE(near(std::pow(node.value().feedback, repeats), 0.001f, 1e-4f));
  REQUIRE(node.value().feedback < 1.0f);
}

TEST_CASE("reverb processor tail rt60 measure and determinism",
          "[spatialaudio]") {
  const std::uint32_t sr = 48000;
  // Short burst then silence; measure decay of wet tail.
  auto render_tail = [&](ReverbPreset preset) {
    ReverbProcessor reverb;
    ReverbParams params = reverb_preset(preset);
    params.dry = 0.0f;
    params.wet = 1.0f;
    REQUIRE(reverb.configure(sr, params).ok());
    const std::size_t frames = sr * 4;
    std::vector<float> in(frames, 0.0f);
    // 50 ms noise burst (deterministic LCG) to excite combs.
    std::uint32_t state = 12345;
    for (std::size_t i = 0; i < sr / 20; ++i) {
      state = state * 1664525u + 1013904223u;
      in[i] = float(int32_t(state >> 9) & 0x7FFFFF) / 4194304.0f - 1.0f;
    }
    std::vector<float> out(frames * 2, 0.0f);
    REQUIRE(reverb.process(in.data(), frames, out.data()).ok());
    std::vector<float> mono(frames);
    for (std::size_t i = 0; i < frames; ++i)
      mono[i] = 0.5f * (out[i * 2] + out[i * 2 + 1]);
    return mono;
  };
  auto cave = render_tail(ReverbPreset::Cave);
  const float cave_rt60 = estimate_rt60_schroeder_s(cave, sr);
  REQUIRE(cave_rt60 > 1.5f);   // preset 3.8 s, Schroeder fit ballpark
  REQUIRE(cave_rt60 < 8.0f);
  auto cabin = render_tail(ReverbPreset::Cabin);
  const float cabin_rt60 = estimate_rt60_schroeder_s(cabin, sr);
  REQUIRE(cabin_rt60 > 0.1f);
  REQUIRE(cabin_rt60 < cave_rt60 * 0.5f);
  // Deterministic double run, byte-identical.
  auto cave2 = render_tail(ReverbPreset::Cave);
  REQUIRE(cave == cave2);
  // Silence in -> silence out; unconfigured named-rejected.
  ReverbProcessor fresh;
  std::vector<float> zeros(128, 0.0f), out(256, 0.0f);
  REQUIRE(!fresh.process(zeros.data(), 128, out.data()).ok());
  // Estimator rejects silence.
  REQUIRE(estimate_rt60_schroeder_s(std::vector<float>(sr, 0.0f), sr) < 0.0f);
}

TEST_CASE("spatial processor channel energy follows azimuth occlusion",
          "[spatialaudio]") {
  const std::uint32_t sr = 48000;
  const std::size_t frames = sr / 2;  // 0.5 s per position
  auto in = sine_mono(frames, 440.0f);
  auto render_at = [&](float x, float z, OcclusionInput occ, bool hrtf) {
    SpatialVoiceProcessor proc(sr);
    auto p = params_at(x, z, hrtf);
    p.occlusion = occ;
    std::vector<float> out(frames * 2, 0.0f);
    REQUIRE(proc.process(in.data(), frames, p, out.data()).ok());
    return out;
  };
  // Right side: right energy dominates (skip 50 ms settle).
  auto right = render_at(3.0f, 0.0f, {}, true);
  const std::size_t settle = sr / 20;
  REQUIRE(energy(right, 1, settle) > energy(right, 0, settle) * 1.5);
  auto left = render_at(-3.0f, 0.0f, {}, true);
  REQUIRE(energy(left, 0, settle) > energy(left, 1, settle) * 1.5);
  auto front = render_at(0.0f, -3.0f, {}, true);
  const double fl = energy(front, 0, settle), fr = energy(front, 1, settle);
  REQUIRE(fl > 0.0);
  REQUIRE(std::abs(fl - fr) / std::max(fl, fr) < 0.05);
  // Farther is quieter (inverse distance 3 m -> 12 m = 1/4
  // amplitude = 1/16 energy, ballpark with HRTF filters).
  auto far = render_at(0.0f, -12.0f, {}, true);
  REQUIRE(energy(far, 0, settle) < fl * 0.2);
  // Fully occluded front: much quieter and darker. High-
  // freq source makes the 400 Hz cutoff bite hard.
  auto in_hf = sine_mono(frames, 6000.0f);
  SpatialVoiceProcessor proc_clear(sr), proc_blocked(sr);
  std::vector<float> out_clear(frames * 2, 0.0f), out_blocked(frames * 2, 0.0f);
  REQUIRE(proc_clear.process(in_hf.data(), frames, params_at(0, -3), out_clear.data()).ok());
  auto blocked_params = params_at(0, -3);
  blocked_params.occlusion = {1.0f, 0.0f};
  REQUIRE(proc_blocked.process(in_hf.data(), frames, blocked_params, out_blocked.data()).ok());
  REQUIRE(energy(out_blocked, 0, settle) < energy(out_clear, 0, settle) * 0.05);
  // Plain-pan fallback: hard right silences left.
  auto pan_right = render_at(3.0f, 0.0f, {}, false);
  REQUIRE(energy(pan_right, 0, settle) < energy(pan_right, 1, settle) * 0.01);
  // Frame gains composition + rejects.
  auto gains = spatial_frame_gains(params_at(0, -2));
  REQUIRE(gains.ok());
  REQUIRE(near(gains.value().attenuation, 0.5f));
  REQUIRE(near(gains.value().doppler, 1.0f));
  auto bad = params_at(0, -2);
  bad.occlusion.fraction = 2.0f;
  REQUIRE(!spatial_frame_gains(bad).ok());
  // Deterministic double run.
  auto right2 = render_at(3.0f, 0.0f, {}, true);
  REQUIRE(right == right2);
}
