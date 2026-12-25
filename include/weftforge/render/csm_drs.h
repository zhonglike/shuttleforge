#pragma once

// Shuttleforge P1 render scalability, CPU reference layer
// (2026-12-25, UE5 capability gap list P1 clean-room route:
// cascaded shadow maps + dynamic resolution + quality
// presets, generic published algorithms only).
//
// Scope honesty: this header computes cascade splits,
// light-space matrices with texel snapping, a dynamic
// resolution controller and quality preset selection on
// the CPU. It does NOT render shadows, does not touch the
// RHI, and proves nothing about real-GPU frame cost or
// image quality: real GPU NOT_VERIFIED. The existing
// Forward+ pass still uses a single shadow map; wiring
// these cascades into the shader/RHI is a later step.
// Presets map onto the existing QualityTier L0-L4 axis
// (render/quality_tier.h); they do not replace it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weftforge/core/math.h"

namespace wf::render {

// ---- Cascade split scheme -------------------------------------------
// Practical split scheme: blend of logarithmic and uniform
// distribution (lambda=0 uniform, lambda=1 logarithmic).
// Returns count+1 boundaries, boundaries[0]=near,
// boundaries[count]=far, strictly increasing for valid
// input; empty vector on invalid input (named by caller).
inline std::vector<float> cascade_splits(float near_plane, float far_plane,
                                         std::uint32_t count, float lambda) {
  if (!(near_plane > 0.0f) || !(far_plane > near_plane) || count == 0 ||
      !(lambda >= 0.0f && lambda <= 1.0f)) {
    return {};
  }
  std::vector<float> out;
  out.reserve(count + 1);
  out.push_back(near_plane);
  for (std::uint32_t i = 1; i < count; ++i) {
    const float f = static_cast<float>(i) / static_cast<float>(count);
    const float uniform = near_plane + (far_plane - near_plane) * f;
    const float logarithmic = near_plane * std::pow(far_plane / near_plane, f);
    out.push_back(uniform + (logarithmic - uniform) * lambda);
  }
  out.push_back(far_plane);
  return out;
}

struct CascadeFit {
  bool valid = false;
  float split_near = 0.0f;
  float split_far = 0.0f;
  Vec3 sphere_center{};       // frustum-slice bounding sphere
  float sphere_radius = 0.0f;
  Vec3 snapped_center{};      // texel-snapped in light space
  float texel_world_size = 0.0f;
  float ortho_extent = 0.0f;  // half extent of ortho box
  float depth_near = 0.0f;
  float depth_far = 0.0f;
  // Column-major light view-projection. Light space:
  // x=right, y=up, depth along light travel direction;
  // NDC x/y in [-1,1], z in [0,1] (Vulkan convention).
  Mat4 light_view_proj = Mat4::identity();
};

inline Vec3 transform_point(const Mat4& m, const Vec3& p) {
  const float x = m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12];
  const float y = m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13];
  const float z = m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14];
  const float w = m.m[3] * p.x + m.m[7] * p.y + m.m[11] * p.z + m.m[15];
  if (w == 0.0f) return {x, y, z};
  return {x / w, y / w, z / w};
}

namespace detail {
inline Mat4 mat_mul(const Mat4& a, const Mat4& b) {
  Mat4 r{};
  for (int c = 0; c < 4; ++c)
    for (int row = 0; row < 4; ++row) {
      float s = 0.0f;
      for (int k = 0; k < 4; ++k) s += a.m[k * 4 + row] * b.m[c * 4 + k];
      r.m[c * 4 + row] = s;
    }
  return r;
}
}  // namespace detail

// Fit one cascade to a camera frustum slice. Camera basis
// must be orthonormal (fwd/right/up); light_dir is the
// direction light travels (sun -> scene), need not be
// normalized. depth_pad extends the ortho depth range
// behind the slice so casters outside the slice still
// project into the map. Texel snapping quantizes the
// light-space center to whole shadow texels so the map
// does not swim under small camera motion.
inline CascadeFit fit_cascade(const Vec3& cam_pos, const Vec3& cam_fwd,
                              const Vec3& cam_right, const Vec3& cam_up,
                              float fov_y_rad, float aspect, float split_near,
                              float split_far, const Vec3& light_dir,
                              std::uint32_t shadow_resolution,
                              float depth_pad) {
  CascadeFit out;
  if (!(split_near > 0.0f) || !(split_far > split_near) ||
      !(fov_y_rad > 0.0f && fov_y_rad < 3.14159f) || !(aspect > 0.0f) ||
      shadow_resolution == 0 || depth_pad < 0.0f ||
      light_dir.length() <= 0.0f) {
    return out;
  }
  Vec3 corners[8];
  int n = 0;
  for (float d : {split_near, split_far}) {
    const float h = std::tan(fov_y_rad * 0.5f) * d;
    const float w = h * aspect;
    const Vec3 c = cam_pos + cam_fwd * d;
    for (float sx : {-1.0f, 1.0f})
      for (float sy : {-1.0f, 1.0f})
        corners[n++] = c + cam_right * (sx * w) + cam_up * (sy * h);
  }
  Vec3 center{};
  for (const Vec3& p : corners) center = center + p;
  center = center * (1.0f / 8.0f);
  float radius = 0.0f;
  for (const Vec3& p : corners)
    radius = std::max(radius, (p - center).length());

  const Vec3 fwd_l = light_dir.normalized();
  Vec3 up_hint{0.0f, 1.0f, 0.0f};
  if (std::abs(fwd_l.dot(up_hint)) > 0.99f) up_hint = {1.0f, 0.0f, 0.0f};
  const Vec3 right_l = up_hint.cross(fwd_l).normalized();
  const Vec3 up_l = fwd_l.cross(right_l).normalized();

  const float texel = (2.0f * radius) / static_cast<float>(shadow_resolution);
  const float cx = center.dot(right_l);
  const float cy = center.dot(up_l);
  const float cz = center.dot(fwd_l);
  const float sx = std::floor(cx / texel) * texel;
  const float sy = std::floor(cy / texel) * texel;
  const Vec3 snapped = right_l * sx + up_l * sy + fwd_l * cz;

  const float depth_extent = radius + depth_pad;
  const Vec3 eye = snapped - fwd_l * depth_extent;

  // View: rows right_l / up_l / -fwd_l (column-major store).
  Mat4 view = Mat4::identity();
  view.m[0] = right_l.x; view.m[4] = right_l.y; view.m[8] = right_l.z;
  view.m[12] = -right_l.dot(eye);
  view.m[1] = up_l.x; view.m[5] = up_l.y; view.m[9] = up_l.z;
  view.m[13] = -up_l.dot(eye);
  view.m[2] = -fwd_l.x; view.m[6] = -fwd_l.y; view.m[10] = -fwd_l.z;
  view.m[14] = fwd_l.dot(eye);
  view.m[3] = view.m[7] = view.m[11] = 0.0f;
  view.m[15] = 1.0f;
  // Ortho Vulkan z in [0,1]: view z is negative forward,
  // depth distance d = -view_z in [0, 2*depth_extent].
  Mat4 ortho = Mat4::identity();
  ortho.m[0] = 1.0f / radius;
  ortho.m[5] = 1.0f / radius;
  ortho.m[10] = -1.0f / (2.0f * depth_extent);
  ortho.m[14] = 0.0f;

  out.valid = true;
  out.split_near = split_near;
  out.split_far = split_far;
  out.sphere_center = center;
  out.sphere_radius = radius;
  out.snapped_center = snapped;
  out.texel_world_size = texel;
  out.ortho_extent = radius;
  out.depth_near = 0.0f;
  out.depth_far = 2.0f * depth_extent;
  out.light_view_proj = detail::mat_mul(ortho, view);
  return out;
}

struct CascadeSelection {
  std::uint32_t index = 0;
  float blend_to_next = 0.0f;  // 0 = pure index, 1 = pure next
};

// Pick cascade for a view distance; within blend_fraction
// of the cascade's far edge, cross-fade to the next.
inline CascadeSelection cascade_for_distance(
    float distance, const std::vector<float>& splits, float blend_fraction) {
  CascadeSelection sel;
  if (splits.size() < 2) return sel;
  const std::uint32_t count = static_cast<std::uint32_t>(splits.size() - 1);
  for (std::uint32_t i = 0; i < count; ++i) {
    if (distance <= splits[i + 1] || i == count - 1) {
      sel.index = i;
      if (i + 1 < count && blend_fraction > 0.0f) {
        const float span = splits[i + 1] - splits[i];
        const float blend_start = splits[i + 1] - span * blend_fraction;
        if (distance > blend_start && span > 0.0f) {
          sel.blend_to_next =
              std::clamp((distance - blend_start) / (span * blend_fraction),
                         0.0f, 1.0f);
        }
      }
      return sel;
    }
  }
  return sel;
}

// ---- Dynamic resolution controller ----------------------------------
// Deterministic: same frame-time sequence -> same scale
// sequence. EMA smoothing, hysteresis band around target,
// per-frame step cap, hard scale limits. Scale is the
// internal/output resolution ratio (area scales ~scale^2;
// the controller works in linear scale).
struct DrsConfig {
  float target_frame_ms = 33.3f;
  float min_scale = 0.5f;
  float max_scale = 1.0f;
  float initial_scale = 1.0f;
  float hysteresis = 0.08f;    // +-8% dead band
  float ema_alpha = 0.1f;
  float max_step = 0.02f;      // max |scale change| per frame
  float gain = 0.5f;           // proportional response factor
};

class DynamicResolutionController {
 public:
  explicit DynamicResolutionController(DrsConfig cfg = {}) : cfg_(cfg) {
    scale_ = std::clamp(cfg_.initial_scale, cfg_.min_scale, cfg_.max_scale);
    ema_ms_ = cfg_.target_frame_ms;
  }
  // Feed one measured frame time; returns current scale.
  // Non-finite / non-positive samples are ignored by name
  // of contract (scale unchanged, sample not counted).
  float update(float frame_ms) {
    if (!(frame_ms > 0.0f) || !std::isfinite(frame_ms)) return scale_;
    ++samples_;
    ema_ms_ += (frame_ms - ema_ms_) * cfg_.ema_alpha;
    const float hi = cfg_.target_frame_ms * (1.0f + cfg_.hysteresis);
    const float lo = cfg_.target_frame_ms * (1.0f - cfg_.hysteresis);
    float delta = 0.0f;
    if (ema_ms_ > hi) {
      // Over budget: shrink. Frame cost ~ scale^2, so the
      // ideal scale factor is sqrt(target/ema).
      const float ideal =
          scale_ * std::sqrt(cfg_.target_frame_ms / ema_ms_);
      delta = (ideal - scale_) * cfg_.gain;
    } else if (ema_ms_ < lo) {
      const float ideal =
          scale_ * std::sqrt(cfg_.target_frame_ms / ema_ms_);
      delta = (ideal - scale_) * cfg_.gain;
    }
    delta = std::clamp(delta, -cfg_.max_step, cfg_.max_step);
    const float next =
        std::clamp(scale_ + delta, cfg_.min_scale, cfg_.max_scale);
    if (next != scale_) ++adjustments_;
    scale_ = next;
    return scale_;
  }
  float scale() const { return scale_; }
  float ema_ms() const { return ema_ms_; }
  std::uint64_t samples() const { return samples_; }
  std::uint64_t adjustments() const { return adjustments_; }
  void reset() {
    scale_ = std::clamp(cfg_.initial_scale, cfg_.min_scale, cfg_.max_scale);
    ema_ms_ = cfg_.target_frame_ms;
    samples_ = 0;
    adjustments_ = 0;
  }

 private:
  DrsConfig cfg_;
  float scale_ = 1.0f;
  float ema_ms_ = 33.3f;
  std::uint64_t samples_ = 0;
  std::uint64_t adjustments_ = 0;
};

// ---- Quality presets -------------------------------------------------
// Low/medium/high presentation presets mapping onto the
// existing QualityTier axis (L1/L2/L3). Values are design
// budgets, not measured performance (NOT_VERIFIED on
// hardware until real-GPU runs exist).
struct RenderQualityPreset {
  const char* name = "";
  std::uint32_t quality_tier = 1;  // QualityTier L0-L4 value
  std::uint32_t shadow_cascades = 2;
  std::uint32_t shadow_resolution = 1024;
  float cascade_lambda = 0.75f;
  float cascade_blend_fraction = 0.1f;
  float shadow_far_m = 120.0f;
  float drs_min_scale = 0.6f;
  float drs_max_scale = 1.0f;
  float target_fps = 30.0f;
  bool temporal_upscale = true;
};

inline const RenderQualityPreset& quality_preset_low() {
  static const RenderQualityPreset p{"low", 1, 2, 1024, 0.75f, 0.10f,
                                     80.0f, 0.5f, 0.85f, 30.0f, true};
  return p;
}
inline const RenderQualityPreset& quality_preset_medium() {
  static const RenderQualityPreset p{"medium", 2, 3, 2048, 0.8f, 0.1f,
                                     160.0f, 0.6f, 1.0f, 30.0f, true};
  return p;
}
inline const RenderQualityPreset& quality_preset_high() {
  static const RenderQualityPreset p{"high", 3, 4, 2048, 0.85f, 0.08f,
                                     300.0f, 0.75f, 1.0f, 60.0f, true};
  return p;
}

// Auto-select from a measured full-scale frame time.
// Headroom rule: comfortably under target -> high, under
// target -> medium, over target -> low. Invalid sample
// -> low (never guess upward). This is selection logic
// only; the measurement itself must come from real runs.
inline const RenderQualityPreset& auto_select_preset(
    float measured_frame_ms_at_full_scale, float target_frame_ms) {
  if (!(measured_frame_ms_at_full_scale > 0.0f) ||
      !(target_frame_ms > 0.0f) ||
      !std::isfinite(measured_frame_ms_at_full_scale)) {
    return quality_preset_low();
  }
  const float ratio = measured_frame_ms_at_full_scale / target_frame_ms;
  if (ratio <= 0.55f) return quality_preset_high();
  if (ratio <= 1.0f) return quality_preset_medium();
  return quality_preset_low();
}

inline DrsConfig drs_config_for_preset(const RenderQualityPreset& p) {
  DrsConfig c;
  c.target_frame_ms = 1000.0f / p.target_fps;
  c.min_scale = p.drs_min_scale;
  c.max_scale = p.drs_max_scale;
  c.initial_scale = p.drs_max_scale;
  return c;
}

}  // namespace wf::render
