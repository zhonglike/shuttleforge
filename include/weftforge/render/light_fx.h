#pragma once

// WEFTFORGE WEFT LIGHT FX foundation (M6 stage 5 /
// WF-M6-018, WF-WES-001). Four layers behind one interface:
// Light Source (shared environment state, read-only),
// Volumetric Interaction (height-fog single scattering),
// Screen-space Effects (HDR exposure + ACES, Bloom, flare),
// Animation (deterministic light tracks).
//
// This header is the CPU reference + settings contract. The
// GPU passes live in ForwardPlusRenderer and implement the
// same formulas; numeric gates compare the two (design
// docs/design/M6_STAGE5_LIGHTFX_DEBUGDRAW.md G1-G7).
//
// Honesty boundary: lavapipe evidence is functional only.
// GPU performance, real-GPU visual quality, froxel
// volumetrics (M8), HDR display output (TD-M2-03) and
// point-light shadows (stage-4 carry-over) stay NOT
// VERIFIED. Bloom adds only above-threshold energy; it
// never replaces real lighting. Environment state is owned
// by simulation/persistence: LIGHT FX reads it and never
// writes back (tier switches leave the world hash unchanged,
// test-asserted).

#include <cstdint>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/render/quality_tier.h"

namespace wf::render {

// ------------------------------------------------------------------
// Settings
// ------------------------------------------------------------------

enum class ExposureMode {
  Manual,     // fixed EV from settings
  Auto,       // log-average metering with temporal adaptation
  AutoLocked, // auto metering frozen at the locked EV (WCP lock)
};

struct BloomSettings {
  bool enabled = true;
  float threshold = 1.0f;    // HDR luminance threshold
  float soft_knee = 0.5f;    // knee width as fraction of threshold
  float intensity = 0.6f;
  std::uint32_t max_mips = 4;  // pyramid levels incl. half-res base
};

struct VolumetricSettings {
  bool enabled = true;
  float density = 0.02f;        // extinction sigma at base height (1/m)
  float height_falloff = 0.01f; // exponential falloff rate (1/m)
  float base_height = 0.0f;     // world y of base density
  float anisotropy_g = 0.3f;    // Henyey-Greenstein g in (-1, 1)
  float max_distance = 500.0f;  // march clamp (m)
  std::uint32_t steps = 24;
  Vec3 fog_color{0.6f, 0.65f, 0.7f};
  float sun_intensity = 1.0f;
};

struct FlareSettings {
  bool enabled = false;
  float intensity = 0.3f;
  std::uint32_t ghost_count = 4;
  float ghost_spacing = 0.35f;  // along light->center axis
  float glare_strength = 0.2f;
};

struct LightFxSettings {
  bool enabled = false;  // master switch (renderer integration)
  ExposureMode exposure_mode = ExposureMode::Manual;
  float exposure_ev = 0.0f;        // manual EV / locked EV
  float auto_ev_min = -4.0f;
  float auto_ev_max = 4.0f;
  float auto_key = 0.18f;          // metering key value
  float adaptation_rate = 2.0f;    // EV per second toward target
  BloomSettings bloom;
  VolumetricSettings volumetrics;
  FlareSettings flare;
};

// Per-tier resolved profile (design table). Monotone in mip
// count and march steps; L0 volumetrics degrade by name to
// fog-color only (march_steps == 0).
struct LightFxTierProfile {
  LightFxLevel level = LightFxLevel::BloomMedium;
  std::uint32_t bloom_mips = 3;
  std::uint32_t volumetric_steps = 16;
  bool flare_enabled = false;
  std::uint32_t flare_ghosts = 0;
  float supersample_factor = 1.0f;  // L4 offline 2x record
};

LightFxTierProfile light_fx_tier_profile(QualityTier tier);

// Applies a tier profile onto settings (mips/steps/flare);
// user threshold/intensity values are preserved.
LightFxSettings light_fx_apply_tier(LightFxSettings settings, QualityTier tier);

// ------------------------------------------------------------------
// Environment (shared world state, read-only consumption)
// ------------------------------------------------------------------

struct LightFxEnvironment {
  Vec3 sun_direction_to_light{0.0f, 1.0f, 0.0f};
  Vec3 sun_color{1.0f, 1.0f, 1.0f};
  float sun_intensity = 1.0f;
  float time_of_day_hours = 12.0f;
  float fog_density = 0.02f;
  Vec3 fog_color{0.6f, 0.65f, 0.7f};
};

// Derives volumetric sun/fog terms from the environment.
// Pure: the environment is never mutated.
VolumetricSettings light_fx_apply_environment(VolumetricSettings settings,
                                              const LightFxEnvironment& env);

// FNV-1a hash over the environment fields (world-state
// identity for tier-switch invariance tests).
std::uint64_t light_fx_environment_hash(const LightFxEnvironment& env);

// ------------------------------------------------------------------
// Exposure / tonemap (CPU reference)
// ------------------------------------------------------------------

// ACES filmic approximation (Krzysztof Narkowicz fit),
// identical coefficients to shaders/pbr_forward_plus.frag.
float aces_tonemap(float x);
Vec3 aces_tonemap(Vec3 color);

// Exposure scale 2^EV applied before tonemap.
Vec3 apply_exposure_tonemap(Vec3 hdr, float ev);

// Log-average luminance metering: EV = log2(key / L_avg)
// clamped to [ev_min, ev_max]. Empty/zero input returns
// ev_max (darkest-scene bound), never NaN.
float meter_exposure_ev(const std::vector<float>& luminances, float key, float ev_min,
                        float ev_max);

// Temporal adaptation state for Auto mode. Deterministic:
// update(ev_target, dt) moves current EV toward target at
// adaptation_rate EV/s, clamped so it never overshoots.
struct AutoExposureState {
  float current_ev = 0.0f;
  bool locked = false;
  float update(float target_ev, float dt_seconds, float rate_ev_per_second);
};

// ------------------------------------------------------------------
// Bloom (CPU reference)
// ------------------------------------------------------------------

struct HdrImage {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<Vec3> pixels;  // row-major, linear HDR
};

// Soft-knee threshold extract (luminance-based, hue
// preserving): scale = clamp((lum - t + knee) / (2*knee))
// smoothed; below t-knee -> 0, above t+knee -> full.
Vec3 bloom_threshold_extract(Vec3 color, float threshold, float soft_knee);

// Full CPU bloom: threshold extract at half resolution,
// box-downsample pyramid (max_mips levels), tent upsample
// accumulate, returns the bloom buffer at input resolution.
// Zero input yields exactly zero output.
HdrImage bloom_cpu(const HdrImage& hdr, const BloomSettings& settings);

// ------------------------------------------------------------------
// Volumetrics (CPU reference)
// ------------------------------------------------------------------

// Henyey-Greenstein phase function (normalized: integral
// over the sphere == 1).
float henyey_greenstein(float cos_theta, float g);

// Height-fog density at world height y:
// sigma(y) = density * exp(-height_falloff * (y - base)).
float fog_density_at(const VolumetricSettings& settings, float world_y);

// Single-scatter march along a ray: returns (inscatter,
// transmittance). Uniform-density rays match the analytic
// exp(-sigma*d) transmittance (gate G3).
struct VolumetricResult {
  Vec3 inscatter{0.0f, 0.0f, 0.0f};
  float transmittance = 1.0f;
};
VolumetricResult volumetric_march_cpu(const VolumetricSettings& settings, Vec3 ray_origin,
                                      Vec3 ray_direction, float ray_length,
                                      Vec3 sun_direction_to_light);

// ------------------------------------------------------------------
// Flare (CPU reference)
// ------------------------------------------------------------------

struct FlareGhost {
  Vec2 position{0.0f, 0.0f};  // screen UV
  float scale = 1.0f;
  float intensity = 0.0f;
};

// Ghosts lie on the light->screen-center axis at
// center + (center - light_uv) * spacing * i (i = 1..n),
// intensities fall off geometrically. occlusion in [0,1]
// scales all ghosts (1 = fully visible).
std::vector<FlareGhost> flare_ghosts_cpu(Vec2 light_uv, const FlareSettings& settings,
                                         float occlusion);

// ------------------------------------------------------------------
// Light animation (deterministic tracks)
// ------------------------------------------------------------------

struct LightKeyframe {
  float time = 0.0f;        // seconds
  float intensity = 1.0f;   // multiplier
  Vec3 color{1.0f, 1.0f, 1.0f};
};

struct LightAnimationTrack {
  std::vector<LightKeyframe> keyframes;  // sorted by time
  float duration = 0.0f;                 // loop length (0 = no loop)
  bool loop = false;
  // Seeded flicker: value noise quantized to flicker_hz,
  // amplitude in [0,1]; deterministic in (seed, time).
  std::uint32_t flicker_seed = 0;
  float flicker_amplitude = 0.0f;
  float flicker_hz = 12.0f;
};

struct LightAnimationSample {
  float intensity = 1.0f;
  Vec3 color{1.0f, 1.0f, 1.0f};
};

// Pure function of (track, time): linear keyframe
// interpolation, loop wrap, flicker multiply.
LightAnimationSample sample_light_animation(const LightAnimationTrack& track, float time);

// Seeded flicker value in [1-amplitude, 1+amplitude]... the
// multiplier is 1 + amplitude * (2*noise-1), noise in [0,1).
float light_flicker_multiplier(std::uint32_t seed, float time, float hz, float amplitude);

// ------------------------------------------------------------------
// Stats (named degradations, never silent)
// ------------------------------------------------------------------

struct LightFxStats {
  bool active = false;
  std::uint32_t bloom_mips_used = 0;
  bool bloom_unavailable = false;       // compute/storage absent
  bool volumetrics_unavailable = false; // sampled depth absent
  float exposure_ev_applied = 0.0f;
  std::uint32_t flare_ghosts_drawn = 0;
};

}  // namespace wf::render
