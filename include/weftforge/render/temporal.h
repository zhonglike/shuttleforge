#pragma once

// WEFTFORGE temporal interfaces (WF-M6-015, M6 stage 4;
// design docs/design/M6_STAGE4_TEMPORAL.md, basis
// docs/design/M6_REALITY_DESIGN_DRAFT.md s.6).
//
// Four SEPARATE vendor-neutral temporal interfaces --
// TemporalReconstruction, SuperResolution, FrameGeneration,
// RayReconstruction -- never merged into one ambiguous
// "upscaler" entry (GPT stage-4 admission). Each ships a
// deterministic CPU reference backend in this stage; GPU
// backends replace them behind the same interface later.
// CPU reference output is a correctness oracle, not a
// performance claim: GPU performance, RT formal capability,
// Windows behavior and multi-frame motion correctness stay
// NOT VERIFIED until real-hardware evidence exists.
//
// Motion-vector definition (stage-4 contract):
//   For the surface point visible at current-frame pixel
//   center with UV c, the motion vector m satisfies
//   previous_uv = c + m, where previous_uv is the same
//   surface point's UV in the previous frame (both frames
//   include their own sub-pixel jitter). UV origin is the
//   top-left texel corner, u right, v down; pixel (x,y)
//   center UV = ((x+0.5)/w, (y+0.5)/h). NDC->UV uses the
//   Vulkan convention (NDC y down): uv = ndc*0.5 + 0.5.
//   Invalid motion (point behind the previous camera,
//   surface not covered this frame, or no previous frame)
//   is stored as the sentinel (kMotionInvalid,
//   kMotionInvalid) with valid=false; consumers must treat
//   invalid motion as "no history", never as zero motion.
//
// History invalidation (common contract): history is
// dropped -- and the reset reason recorded -- on first
// frame, camera cut, render-resolution change, quality
// tier change, projection change, missing history, or a
// missing required capability. A backend that receives a
// non-None reset reason must not sample history.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/math.h"
#include "weftforge/core/result.h"
#include "weftforge/render/quality_tier.h"

namespace wf::render {

// Sentinel for invalid motion components. Finite (never
// NaN) so fields hash and compare deterministically.
inline constexpr float kMotionInvalid = 1.0e30f;

struct MotionVector {
  float dx_uv = kMotionInvalid;  // previous_uv.x - current_uv.x
  float dy_uv = kMotionInvalid;  // previous_uv.y - current_uv.y
  bool valid = false;
};

struct MotionField {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<MotionVector> pixels;  // row-major, width*height

  const MotionVector& at(std::uint32_t x, std::uint32_t y) const {
    return pixels[static_cast<std::size_t>(y) * width + x];
  }
  std::size_t valid_count() const {
    std::size_t count = 0;
    for (const MotionVector& m : pixels) {
      if (m.valid) ++count;
    }
    return count;
  }
};

// Projects a world point to UV with the stage-4
// convention. Returns false when the point is on or
// behind the camera plane (clip w <= 0) or non-finite.
bool project_world_to_uv(const Mat4& view_proj, const Vec3& world, float& out_u, float& out_v);

// CPU reference motion computation from per-pixel surface
// points: world_positions[i] is the surface point visible
// at pixel i this frame, previous_world_positions[i] is
// the same surface point's world position last frame
// (object motion), covered[i] marks pixels with a surface.
// view_proj/previous_view_proj are the UNJITTERED
// matrices; jitter_uv/previous_jitter_uv are the frames'
// jitter offsets in UV units, added to the projected UVs
// so the resulting motion reprojects between the jittered
// frames actually rendered.
struct MotionProbeInput {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<Vec3> world_positions;
  std::vector<Vec3> previous_world_positions;
  std::vector<char> covered;
  Mat4 view_proj = Mat4::identity();
  Mat4 previous_view_proj = Mat4::identity();
  Vec2 jitter_uv{0.0f, 0.0f};
  Vec2 previous_jitter_uv{0.0f, 0.0f};
};

Result<MotionField> compute_motion_field_cpu(const MotionProbeInput& input);

// ---------------------------------------------------------------------------
// History state and invalidation
// ---------------------------------------------------------------------------

enum class HistoryResetReason {
  None = 0,
  FirstFrame,
  CameraCut,
  ResolutionChange,
  TierChange,
  ProjectionChange,
  HistoryMissing,
  CapabilityMissing,
};

const char* history_reset_reason_name(HistoryResetReason reason);

struct TemporalFrameContext {
  std::uint32_t render_width = 0;
  std::uint32_t render_height = 0;
  std::uint32_t output_width = 0;
  std::uint32_t output_height = 0;
  QualityTier tier = QualityTier::L1;
  Mat4 view_proj = Mat4::identity();            // unjittered, current frame
  Mat4 previous_view_proj = Mat4::identity();   // unjittered, previous frame
  Mat4 projection = Mat4::identity();           // current frame projection
  Vec2 jitter_uv{0.0f, 0.0f};
  Vec2 previous_jitter_uv{0.0f, 0.0f};
  std::uint64_t frame_index = 0;
  bool camera_cut = false;               // caller-declared cut this frame
  bool motion_vectors_available = true;  // motion production ran this frame
  bool depth_available = true;
  bool color_history_available = true;   // a previous color buffer exists
};

// Tracks what the retained history was produced with and
// decides, per frame, whether it may be sampled.
class TemporalHistoryState {
 public:
  // Reset decision for `frame`. Pure: does not mutate.
  HistoryResetReason evaluate(const TemporalFrameContext& frame) const;
  // Records `frame` as the producer of the retained
  // history (call after a frame completes).
  void commit(const TemporalFrameContext& frame);
  // Drops history unconditionally (next evaluate reports
  // HistoryMissing unless a stronger reason applies).
  void invalidate() { has_history_ = false; }
  bool has_history() const { return has_history_; }

 private:
  bool has_history_ = false;
  std::uint32_t render_width_ = 0;
  std::uint32_t render_height_ = 0;
  QualityTier tier_ = QualityTier::L1;
  Mat4 projection_ = Mat4::identity();
};

// ---------------------------------------------------------------------------
// Temporal images and backend inputs/outputs
// ---------------------------------------------------------------------------

// Linear HDR RGBA float image (row-major). UI is never
// part of a temporal input: interfaces consume scene
// color only (design s.6.2).
struct TemporalImage {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<float> rgba;  // width*height*4

  float* pixel(std::uint32_t x, std::uint32_t y) {
    return &rgba[(static_cast<std::size_t>(y) * width + x) * 4];
  }
  const float* pixel(std::uint32_t x, std::uint32_t y) const {
    return &rgba[(static_cast<std::size_t>(y) * width + x) * 4];
  }
};

struct TemporalInputs {
  const TemporalImage* current_color = nullptr;   // required by all backends
  const TemporalImage* history_color = nullptr;   // previous output/history
  const MotionField* motion = nullptr;            // render-resolution motion
  const std::vector<float>* current_depth = nullptr;   // linear view depth (m)
  const std::vector<float>* history_depth = nullptr;   // linear view depth (m)
  const TemporalFrameContext* frame = nullptr;         // required by all backends
  HistoryResetReason reset_reason = HistoryResetReason::None;
};

struct TemporalOutput {
  TemporalImage color;
  bool history_used = false;
  std::uint32_t accepted_pixels = 0;  // history accepted (reprojection passed)
  std::uint32_t rejected_pixels = 0;  // history rejected (disocclusion/invalid)
  // Produced by FrameGeneration only: the interpolated
  // frame sits at this temporal position between history
  // (0.0) and current (1.0).
  float temporal_position = 1.0f;
};

enum class TemporalBackendKind {
  TemporalReconstruction,
  SuperResolution,
  FrameGeneration,
  RayReconstruction,
};

struct TemporalBackendInfo {
  TemporalBackendKind kind = TemporalBackendKind::TemporalReconstruction;
  const char* name = "";
  bool available = false;
  // Named reason when available == false (capability
  // missing is reported, never silently substituted).
  const char* unavailable_reason = "";
};

// Deterministic replay record: identical inputs must
// produce identical records (hashes over the exact input
// and output bytes). Recorded per execute() call so a
// frame sequence can be replayed and diffed.
struct TemporalReplayRecord {
  std::string backend;
  std::uint64_t frame_index = 0;
  HistoryResetReason reset_reason = HistoryResetReason::None;
  std::uint32_t output_width = 0;
  std::uint32_t output_height = 0;
  bool history_used = false;
  std::uint32_t accepted_pixels = 0;
  std::uint32_t rejected_pixels = 0;
  std::array<std::uint8_t, 32> input_hash{};
  std::array<std::uint8_t, 32> output_hash{};
};

TemporalReplayRecord make_replay_record(const TemporalBackendInfo& info,
                                        const TemporalInputs& inputs,
                                        const TemporalOutput& output);

class ITemporalBackend {
 public:
  virtual ~ITemporalBackend() = default;
  virtual TemporalBackendInfo info() const = 0;
  // Failure contract (all backends): missing required
  // input or missing capability -> ErrorCode::Unavailable
  // with a named message; inconsistent dimensions ->
  // ErrorCode::InvalidArgument. A backend never falls
  // back to a different interface's behavior.
  virtual Result<TemporalOutput> execute(const TemporalInputs& inputs) = 0;
};

// Temporal reconstruction (TAA-class): reprojects history
// by motion, rejects disoccluded pixels by depth
// disagreement, clamps history to the current 3x3
// neighborhood, blends with a capped history weight.
// Inputs: current_color, motion, current_depth,
// history_color + history_depth (when history is used).
// Invalidated by: any non-None reset reason (output =
// current, history_used=false).
class TemporalReconstructionBackend final : public ITemporalBackend {
 public:
  struct Params {
    float history_weight_cap = 0.9f;      // max blend weight for history
    float depth_reject_relative = 0.05f;  // |dh-dc| > rel*dc + abs -> reject
    float depth_reject_absolute = 0.02f;  // meters
  };
  TemporalReconstructionBackend() = default;
  explicit TemporalReconstructionBackend(Params params) : params_(params) {}
  TemporalBackendInfo info() const override;
  Result<TemporalOutput> execute(const TemporalInputs& inputs) override;

 private:
  Params params_;
};

// Super resolution: render-resolution current_color is
// reconstructed to output resolution (frame context
// output size) with a Catmull-Rom kernel; when history
// (output resolution) is usable it is motion-reprojected
// and accumulated. Inputs: current_color (render res),
// frame (output size); motion + history_color optional
// for the temporal part. Missing motion degrades to
// spatial-only reconstruction (recorded: history_used
// stays false), never to a silent identity copy at the
// wrong resolution.
class SuperResolutionBackend final : public ITemporalBackend {
 public:
  struct Params {
    float history_weight_cap = 0.85f;
    float sharpen = 0.0f;  // 0 = off; unsharp amount on the spatial result
  };
  SuperResolutionBackend() = default;
  explicit SuperResolutionBackend(Params params) : params_(params) {}
  TemporalBackendInfo info() const override;
  Result<TemporalOutput> execute(const TemporalInputs& inputs) override;

 private:
  Params params_;
};

// Frame generation: interpolates the midpoint frame
// (temporal_position 0.5) between history_color (previous
// presented frame) and current_color using motion.
// Inputs: current_color, history_color, motion (all
// required; missing motion -> Unavailable, never a
// duplicated frame presented as generated). Disoccluded
// pixels fall back to the current frame sample. UI is
// excluded by contract (scene color only).
class FrameGenerationBackend final : public ITemporalBackend {
 public:
  TemporalBackendInfo info() const override;
  Result<TemporalOutput> execute(const TemporalInputs& inputs) override;
};

// Ray reconstruction: temporal accumulation + depth-guided
// bilateral filtering for noisy ray-traced inputs.
// Requires the RT path: constructed with rt_available
// false (the current engine state: RT is probe-only),
// info() reports unavailable and execute() returns
// Unavailable. It must never present rasterized input as
// ray-reconstructed output.
class RayReconstructionBackend final : public ITemporalBackend {
 public:
  struct Params {
    float history_weight_cap = 0.9f;
    float depth_sigma = 0.05f;  // bilateral depth range sigma (relative)
  };
  explicit RayReconstructionBackend(bool rt_available) : rt_available_(rt_available) {}
  RayReconstructionBackend(bool rt_available, Params params)
      : rt_available_(rt_available), params_(params) {}
  TemporalBackendInfo info() const override;
  Result<TemporalOutput> execute(const TemporalInputs& inputs) override;

 private:
  bool rt_available_ = false;
  Params params_;
};

}  // namespace wf::render
