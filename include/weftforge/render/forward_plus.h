#pragma once

// WEFTFORGE Forward+ basics (M6 stage 3 / WF-M6-012).
//
// Clustered forward lighting over the stage-1 frame graph:
// depth prepass -> compute cluster culling -> directional
// shadow pass -> main PBR pass (LessOrEqual against the
// prepass depth, depth write off) whose fragment stage
// iterates only the lights assigned to its cluster.
//
// Cluster math (CPU reference and GPU shaders implement the
// identical formulas; see docs/design/M6_STAGE3_FORWARD_PLUS.md):
//  - view space: x right, y up, camera looks down -z;
//    view depth d = -view_z > 0 in front of the camera.
//  - the screen is split into tiles of tile_px pixels;
//    tile (tx, ty) covers NDC x/y ranges derived from pixel
//    extents (NDC y points down, matching gl_FragCoord).
//  - depth is split into exponential slices:
//    d(s) = near * pow(far/near, s/slices); the slice of a
//    depth d is floor(log(d/near)/log(far/near) * slices),
//    clamped to [0, slices-1].
//  - a cluster AABB is the view-space box of its tile
//    frustum between the slice depths; a light joins the
//    cluster when its view-space sphere (center = light
//    position, radius = light range) intersects the AABB.
//
// Overflow is named, never silent: lights beyond
// max_lights_total are dropped in index order and counted
// (dropped_lights); cluster assignments beyond
// max_lights_per_cluster are truncated in index order and
// counted (cluster_overflow). Capability absence
// (compute/storage_buffer) makes init() return Unavailable;
// there is no silent fallback to the legacy path.
//
// Evidence boundary: lavapipe runs are functional
// verification only. GPU performance, RT and Windows
// conclusions stay NOT VERIFIED until independent evidence
// exists (stage-3 admission rule).

#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/render/debug_draw.h"
#include "weftforge/render/light_fx.h"
#include "weftforge/render/quality_tier.h"
#include "weftforge/render/renderer.h"
#include "weftforge/render/temporal.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace wf::render {

struct ClusterGridConfig {
  std::uint32_t tile_px = 32;
  std::uint32_t depth_slices = 16;
  std::uint32_t max_lights_per_cluster = 32;
  std::uint32_t max_lights_total = 256;
};

// Per-tier Forward+ budget. shadow_light_budget mirrors
// TierDefinition::shadow_light_budget semantics: the cap on
// shadow-casting lights. Stage 3 keeps exactly one
// shadow-casting light (the directional light, single
// shadow map); point lights do not cast shadows yet. The
// budget is registered here as the reserved cap for later
// stages and is test-asserted to track the tier table.
struct ForwardPlusBudget {
  ClusterGridConfig grid;
  std::uint32_t shadow_light_budget = 1;
};

// Budget table: L0 is the minimum; slices, per-cluster and
// total light caps are non-decreasing across tiers and
// tile_px is non-increasing (finer tiles cost more).
ForwardPlusBudget forward_plus_budget(QualityTier tier);

struct ClusterGridDims {
  std::uint32_t x = 1;
  std::uint32_t y = 1;
  std::uint32_t z = 1;
  std::uint32_t count() const { return x * y * z; }
};

ClusterGridDims cluster_grid_dims(const ClusterGridConfig& config, std::uint32_t width,
                                  std::uint32_t height);

// Exponential depth slice boundary: depth of slice edge s.
float cluster_slice_depth(float near_plane, float far_plane, std::uint32_t slices,
                          std::uint32_t s);
// Slice index containing view depth d (clamped).
std::uint32_t cluster_slice_for_depth(float near_plane, float far_plane,
                                      std::uint32_t slices, float d);

struct ViewLight {
  Vec3 view_position{0.0f, 0.0f, 0.0f};
  float range = 1.0f;
};

// View-space AABB of one cluster.
struct ClusterAabb {
  Vec3 min{0.0f, 0.0f, 0.0f};
  Vec3 max{0.0f, 0.0f, 0.0f};
};

ClusterAabb cluster_aabb(const ClusterGridConfig& config, std::uint32_t width,
                         std::uint32_t height, float fov_y, float aspect, float near_plane,
                         float far_plane, std::uint32_t tx, std::uint32_t ty,
                         std::uint32_t slice);

bool sphere_intersects_aabb(const Vec3& center, float radius, const ClusterAabb& aabb);

struct ClusterAssignment {
  ClusterGridDims dims;
  std::vector<std::uint32_t> counts;   // stored lights per cluster
  std::vector<std::uint32_t> indices;  // dims.count() * max_per_cluster
  std::uint32_t max_per_cluster = 0;
  std::uint32_t total_assignments = 0;  // stored assignments
  std::uint32_t cluster_overflow = 0;   // hits truncated by per-cluster cap
  std::uint32_t dropped_lights = 0;     // lights beyond max_lights_total
  std::uint32_t light_count = 0;        // lights kept (<= max_lights_total)
};

// CPU reference assignment. Pure and deterministic: lights
// are tested and appended in index order; truncation and
// drops follow the named overflow semantics above.
ClusterAssignment cluster_assign_cpu(const ClusterGridConfig& config, std::uint32_t width,
                                     std::uint32_t height, float fov_y, float aspect,
                                     float near_plane, float far_plane,
                                     const std::vector<ViewLight>& lights);

struct ForwardPlusStats {
  std::uint32_t cluster_count = 0;
  std::uint32_t total_assignments = 0;
  std::uint32_t max_per_cluster = 0;
  double avg_per_cluster = 0.0;
  std::uint32_t cluster_overflow = 0;
  std::uint32_t dropped_lights = 0;
  std::uint32_t light_count = 0;    // kept lights
  std::uint32_t culled_lights = 0;  // kept lights in zero clusters
};

class ForwardPlusRenderer {
 public:
  static constexpr std::uint32_t kFrameSlots = 2;
  static constexpr std::uint32_t kShadowMapSize = 1024;

  // Returns Unavailable when the device lacks compute or
  // storage-buffer support (named degradation, no fallback).
  Status init(rhi::Device& device, rhi::Format color_format, ClusterGridConfig config);
  void shutdown(rhi::Device& device);

  ClusterGridConfig config() const { return config_; }
  ForwardPlusStats stats() const { return stats_; }

  // Stage-4 temporal state (WF-M6-015). The renderer
  // produces per-frame motion vectors (motion pass after
  // the depth prepass) and tracks history validity via
  // TemporalHistoryState. Temporal state advances on each
  // render() call; callers must submit frames in order.
  // set_tier changes the history tier identity (next
  // frame reports TierChange); the cluster grid stays the
  // init() config. notify_camera_cut marks the next frame
  // as a cut. Jitter (Halton 2/3, 8-frame sequence) is
  // off by default; when on, color renders jittered and
  // motion reprojects between jittered frames.
  // set_motion_enabled(false) removes the motion pass:
  // frames report motion_vectors_available=false and
  // temporal backends answer Unavailable by name.
  void set_tier(QualityTier tier) { tier_ = tier; }
  QualityTier tier() const { return tier_; }
  void notify_camera_cut() { pending_camera_cut_ = true; }
  void set_jitter_enabled(bool enabled) { jitter_enabled_ = enabled; }
  void set_motion_enabled(bool enabled) { motion_enabled_ = enabled; }
  HistoryResetReason last_reset_reason() const { return last_reset_; }
  const TemporalFrameContext& last_temporal_context() const { return last_temporal_; }

  // Stage-5 LIGHT FX (WF-M6-018). When settings.enabled,
  // the main pass renders to an RGBA16F HDR intermediate
  // (in-shader tonemap bypassed) and volumetrics/bloom/
  // composite passes produce the output. When disabled the
  // stage-4 path is bit-identical. Degradations are named
  // in light_fx_stats() (bloom/volumetrics unavailable),
  // never silent. Auto exposure meters on the CPU from the
  // previous frame's HDR readback (render_frame path);
  // GPU histogram metering is deferred and NOT VERIFIED.
  void set_light_fx(LightFxSettings settings) { light_fx_ = settings; }
  const LightFxSettings& light_fx() const { return light_fx_; }
  LightFxStats light_fx_stats() const { return light_fx_stats_; }
  // Shared environment state (read-only consumption; sun +
  // fog terms derive volumetrics each frame).
  void set_light_fx_environment(LightFxEnvironment env) {
    light_fx_env_ = env;
    light_fx_env_set_ = true;
  }
  void set_frame_dt(float dt_seconds) { frame_dt_ = dt_seconds; }

  // Stage-5 debug draw (WF-M6-018): batches from the list
  // render after the main/composite pass, depth-tested
  // against prepass depth or overlay per batch. The list
  // is owned by the caller; nullptr disables. In Shipping
  // builds DebugDrawList is a no-op and this costs nothing.
  void set_debug_draw(DebugDrawList* list) { debug_draw_ = list; }
  DebugDrawStats debug_draw_stats() const { return debug_draw_stats_; }

  struct FrameOutputs {
    RenderedImage color;
    MotionField motion;  // empty when motion is disabled
    TemporalFrameContext temporal;
    HistoryResetReason reset_reason = HistoryResetReason::FirstFrame;
  };

  // render_offscreen + motion readback + temporal context.
  Result<FrameOutputs> render_frame(rhi::Device& device, Scene& scene, const Camera& camera,
                                    std::uint32_t width, std::uint32_t height);

  Status render(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                const Camera& camera, rhi::ImageHandle color_image, std::uint32_t width,
                std::uint32_t height, std::uint32_t frame_slot, const float clear_color[4]);

  Result<RenderedImage> render_offscreen(rhi::Device& device, Scene& scene,
                                         const Camera& camera, std::uint32_t width,
                                         std::uint32_t height);

  // Reads back the cluster assignment of the most recent
  // render. Valid after that render's submission completed
  // (render_offscreen submits and waits). Refreshes stats().
  Result<ClusterAssignment> read_cluster_assignment(rhi::Device& device);

 private:
  struct SlotState {
    rhi::BufferHandle frame_uniform = rhi::kInvalidHandle;
    rhi::BufferHandle shadow_uniform = rhi::kInvalidHandle;
    rhi::BufferHandle lights = rhi::kInvalidHandle;
    rhi::BufferHandle counts = rhi::kInvalidHandle;
    rhi::BufferHandle indices = rhi::kInvalidHandle;
    rhi::BufferHandle cull_stats = rhi::kInvalidHandle;
    rhi::DescriptorSetHandle prepass_set = rhi::kInvalidHandle;
    rhi::DescriptorSetHandle shadow_set = rhi::kInvalidHandle;
    rhi::DescriptorSetHandle cull_set = rhi::kInvalidHandle;
    rhi::BufferHandle motion_uniform = rhi::kInvalidHandle;
    rhi::DescriptorSetHandle motion_set = rhi::kInvalidHandle;
    std::uint32_t cluster_capacity = 0;  // clusters the buffers hold
  };

  struct MaterialState {
    rhi::BufferHandle uniform_buffer = rhi::kInvalidHandle;
    rhi::DescriptorSetHandle sets[kFrameSlots] = {rhi::kInvalidHandle, rhi::kInvalidHandle};
    rhi::ImageHandle textures[5] = {rhi::kInvalidHandle, rhi::kInvalidHandle,
                                    rhi::kInvalidHandle, rhi::kInvalidHandle,
                                    rhi::kInvalidHandle};
  };

  Status ensure_depth(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Status ensure_motion(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  // Stage-5 LIGHT FX resources (HDR/vol/bloom images +
  // descriptor sets), (re)created on size/mip-count change.
  Status ensure_light_fx(rhi::Device& device, std::uint32_t width, std::uint32_t height,
                         std::uint32_t bloom_mips);
  Status ensure_debug_buffers(rhi::Device& device, std::uint64_t line_bytes,
                              std::uint64_t tri_bytes);
  void destroy_light_fx(rhi::Device& device);
  Status ensure_prev_models(rhi::Device& device, std::uint32_t node_count);
  Status ensure_offscreen(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Status ensure_cluster_buffers(rhi::Device& device, std::uint32_t slot,
                                std::uint32_t cluster_count);
  Status prepare_material(rhi::Device& device, Material& material, std::uint32_t slot);
  void clear_material_states(rhi::Device& device);

  ClusterGridConfig config_;
  rhi::Format color_format_ = rhi::Format::R8G8B8A8_SRGB;
  rhi::ShaderModuleHandle prepass_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle prepass_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle cull_cs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle pbr_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle pbr_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle shadow_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle shadow_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle motion_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle motion_fs_ = rhi::kInvalidHandle;
  // Stage-5 LIGHT FX + debug draw state.
  rhi::ShaderModuleHandle bloom_down_cs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle bloom_up_cs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle fullscreen_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle composite_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle volumetric_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle debug_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle debug_fs_ = rhi::kInvalidHandle;
  rhi::PipelineHandle pbr_hdr_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle bloom_down_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle bloom_up_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle composite_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle volumetric_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle debug_line_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle debug_line_overlay_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle debug_tri_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle debug_tri_overlay_pipeline_ = rhi::kInvalidHandle;
  static constexpr std::uint32_t kMaxBloomMips = 6;
  rhi::ImageHandle hdr_image_ = rhi::kInvalidHandle;
  rhi::ImageHandle vol_image_ = rhi::kInvalidHandle;
  rhi::ImageHandle bloom_images_[kMaxBloomMips] = {};
  rhi::DescriptorSetHandle bloom_down_sets_[kMaxBloomMips] = {};
  rhi::DescriptorSetHandle bloom_up_sets_[kMaxBloomMips] = {};
  rhi::DescriptorSetHandle composite_set_ = rhi::kInvalidHandle;
  rhi::DescriptorSetHandle vol_sets_[kFrameSlots] = {};
  rhi::BufferHandle vol_uniforms_[kFrameSlots] = {};
  rhi::BufferHandle hdr_readback_ = rhi::kInvalidHandle;
  std::uint32_t light_fx_width_ = 0;
  std::uint32_t light_fx_height_ = 0;
  std::uint32_t light_fx_mips_ = 0;
  LightFxSettings light_fx_{};
  LightFxEnvironment light_fx_env_{};
  bool light_fx_env_set_ = false;
  LightFxStats light_fx_stats_{};
  AutoExposureState auto_exposure_{};
  float frame_dt_ = 1.0f / 60.0f;
  float metered_ev_ = 0.0f;
  bool metered_ev_valid_ = false;
  DebugDrawList* debug_draw_ = nullptr;
  DebugDrawStats debug_draw_stats_{};
  rhi::BufferHandle debug_line_buffer_ = rhi::kInvalidHandle;
  rhi::BufferHandle debug_tri_buffer_ = rhi::kInvalidHandle;
  std::uint64_t debug_line_capacity_ = 0;
  std::uint64_t debug_tri_capacity_ = 0;
  rhi::PipelineHandle prepass_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle cull_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle pbr_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle shadow_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle motion_pipeline_ = rhi::kInvalidHandle;
  rhi::BufferHandle prev_models_ = rhi::kInvalidHandle;
  std::uint32_t prev_models_capacity_ = 0;
  rhi::ImageHandle motion_image_ = rhi::kInvalidHandle;
  rhi::BufferHandle motion_readback_ = rhi::kInvalidHandle;
  std::uint32_t motion_width_ = 0;
  std::uint32_t motion_height_ = 0;
  // Stage-4 temporal tracking (WF-M6-015).
  QualityTier tier_ = QualityTier::L1;
  bool jitter_enabled_ = false;
  bool motion_enabled_ = true;
  bool pending_camera_cut_ = false;
  bool has_previous_frame_ = false;
  std::uint64_t frame_index_ = 0;
  Mat4 previous_view_proj_ = Mat4::identity();
  Vec2 previous_jitter_uv_{0.0f, 0.0f};
  std::vector<Mat4> previous_models_;
  std::vector<char> previous_model_valid_;
  TemporalHistoryState history_;
  TemporalFrameContext last_temporal_{};
  HistoryResetReason last_reset_ = HistoryResetReason::FirstFrame;
  rhi::SamplerHandle sampler_ = rhi::kInvalidHandle;
  rhi::SamplerHandle shadow_sampler_ = rhi::kInvalidHandle;
  rhi::ImageHandle shadow_map_ = rhi::kInvalidHandle;
  rhi::ImageHandle depth_image_ = rhi::kInvalidHandle;
  std::uint32_t depth_width_ = 0;
  std::uint32_t depth_height_ = 0;
  rhi::ImageHandle offscreen_color_ = rhi::kInvalidHandle;
  rhi::BufferHandle readback_buffer_ = rhi::kInvalidHandle;
  std::uint32_t offscreen_width_ = 0;
  std::uint32_t offscreen_height_ = 0;
  SlotState slots_[kFrameSlots];
  std::vector<std::pair<const Material*, MaterialState>> materials_;
  bool shadow_layout_ready_ = false;
  std::uint32_t last_slot_ = 0;
  ClusterGridDims last_dims_;
  std::uint32_t last_light_count_ = 0;
  std::uint32_t last_dropped_ = 0;
  ForwardPlusStats stats_;
};

}  // namespace wf::render
