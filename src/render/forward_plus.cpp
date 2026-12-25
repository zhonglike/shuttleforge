// WEFTFORGE Forward+ basics (M6 stage 3 / WF-M6-012).
// See forward_plus.h for the contract and cluster math.

#include "weftforge/render/forward_plus.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>

#include "weftforge/render/color.h"
#include "weftforge/render/frame_graph.h"
#include "weftforge/shaders_embedded.h"

namespace wf::render {
namespace {

constexpr std::array<ForwardPlusBudget, kQualityTierCount> kBudgets = {{
    // L0 Survivor: minimum grid.
    {{64, 8, 16, 64}, 1},
    // L1 Low Baseline.
    {{32, 16, 32, 256}, 2},
    // L2 Balanced.
    {{32, 24, 48, 512}, 4},
    // L3 High.
    {{16, 32, 64, 1024}, 6},
    // L4 Ultra.
    {{16, 48, 96, 2048}, 8},
}};

struct FrameUniforms {
  Mat4 view_proj;
  Mat4 light_view_proj;
  Mat4 view;
  Vec4 camera_position;
  Vec4 dir_light_direction;
  Vec4 dir_light_color;
  Vec4 cluster_grid;
  Vec4 cluster_depth;
  Vec4 screen_size;
  // Stage 5 (WF-M6-018): x = 1 when rendering to the HDR
  // intermediate (in-shader tonemap/sRGB bypassed).
  Vec4 light_fx_params;
};
static_assert(sizeof(FrameUniforms) == 304, "FrameUniforms must match GLSL std140 layout");

// Legacy layout consumed by shadow.vert (shared with the
// legacy Renderer; point-light fields unused by the shadow
// pass but kept for layout identity).
struct ShadowFrameUniforms {
  Mat4 view_proj;
  Mat4 light_view_proj;
  Vec4 camera_position;
  Vec4 dir_light_direction;
  Vec4 dir_light_color;
  Vec4 point_light_position;
  Vec4 point_light_color;
};
static_assert(sizeof(ShadowFrameUniforms) == 208, "ShadowFrameUniforms layout");

struct MaterialUniforms {
  Vec4 base_color_factor;
  Vec4 emissive_factor;
  float metallic_factor;
  float roughness_factor;
  std::uint32_t flags;
  float pad;
};
static_assert(sizeof(MaterialUniforms) == 48, "MaterialUniforms layout");

struct PushConstants {
  Mat4 model;
  Mat4 normal_matrix;
};
static_assert(sizeof(PushConstants) == 128, "PushConstants must be 128 bytes");

struct CullPush {
  std::uint32_t grid[4];   // x, y, slices, light_count
  float proj[4];           // aspect/f, 1/f, near, far
  float screen[4];         // width, height, tile_px, max_per_cluster
};
static_assert(sizeof(CullPush) == 48, "CullPush layout");

struct GpuLight {
  Vec4 view_pos_range;
  Vec4 world_pos_range;
  Vec4 color_intensity;
};
static_assert(sizeof(GpuLight) == 48, "GpuLight must match GLSL std430 layout");

// Stage-4 motion-vector production (WF-M6-015).
struct MotionUniforms {
  Mat4 view_proj_jittered;
  Mat4 view_proj;
  Mat4 previous_view_proj;
  Vec4 jitter_uv;
  Vec4 previous_jitter_uv;
  Vec4 screen_size;
};
static_assert(sizeof(MotionUniforms) == 240, "MotionUniforms must match GLSL std140 layout");

struct PrevModelGpu {
  Mat4 model;
  Vec4 valid;  // x > 0.5: previous model exists
};
static_assert(sizeof(PrevModelGpu) == 80, "PrevModelGpu must match GLSL std430 layout");

struct MotionPush {
  Mat4 model;
  std::uint32_t node_index;
  std::uint32_t pad[3];
};
static_assert(sizeof(MotionPush) == 80, "MotionPush layout");

float halton(std::uint32_t index, std::uint32_t base) {
  float result = 0.0f;
  float fraction = 1.0f / static_cast<float>(base);
  while (index > 0) {
    result += fraction * static_cast<float>(index % base);
    index /= base;
    fraction /= static_cast<float>(base);
  }
  return result;
}

bool is_bgra_format(rhi::Format format) {
  return format == rhi::Format::B8G8R8A8_UNORM || format == rhi::Format::B8G8R8A8_SRGB;
}

// Same framing as the legacy Renderer's shadow pass.
Mat4 light_view_proj(const Scene& scene) {
  const Vec3 center{(scene.bounds_min.x + scene.bounds_max.x) * 0.5f,
                    (scene.bounds_min.y + scene.bounds_max.y) * 0.5f,
                    (scene.bounds_min.z + scene.bounds_max.z) * 0.5f};
  const float radius = std::max((scene.bounds_max - scene.bounds_min).length() * 0.5f, 0.5f);
  const Vec3 dir = scene.directional_light.direction_to_light.normalized();
  const Vec3 eye = center + dir * (radius * 2.5f);
  const Mat4 view = Mat4::look_at(eye, center, {0.0f, 1.0f, 0.0f});
  const Mat4 proj = Mat4::orthographic(-radius, radius, -radius, radius, 0.1f, radius * 6.0f);
  return proj * view;
}

const std::vector<rhi::VertexBinding>& vertex_bindings() {
  static const std::vector<rhi::VertexBinding> bindings = {
      {48,
       {{0, rhi::Format::R32G32B32_SFLOAT, 0},
        {1, rhi::Format::R32G32B32_SFLOAT, 12},
        {2, rhi::Format::R32G32_SFLOAT, 24},
        {3, rhi::Format::R32G32B32A32_SFLOAT, 32}}}};
  return bindings;
}

}  // namespace

ForwardPlusBudget forward_plus_budget(QualityTier tier) {
  ForwardPlusBudget budget = kBudgets[static_cast<std::size_t>(tier)];
  // The shadow-casting cap tracks the tier table by
  // construction (registered for later stages; stage 3
  // casts only the directional light).
  budget.shadow_light_budget = tier_definition(tier).shadow_light_budget;
  return budget;
}

ClusterGridDims cluster_grid_dims(const ClusterGridConfig& config, std::uint32_t width,
                                  std::uint32_t height) {
  const std::uint32_t tile = std::max(config.tile_px, 1u);
  ClusterGridDims dims;
  dims.x = std::max((width + tile - 1) / tile, 1u);
  dims.y = std::max((height + tile - 1) / tile, 1u);
  dims.z = std::max(config.depth_slices, 1u);
  return dims;
}

float cluster_slice_depth(float near_plane, float far_plane, std::uint32_t slices,
                          std::uint32_t s) {
  const float ratio = far_plane / near_plane;
  return near_plane * std::pow(ratio, static_cast<float>(s) / static_cast<float>(slices));
}

std::uint32_t cluster_slice_for_depth(float near_plane, float far_plane,
                                      std::uint32_t slices, float d) {
  const float clamped = std::max(d, near_plane);
  const float s = std::log(clamped / near_plane) / std::log(far_plane / near_plane) *
                  static_cast<float>(slices);
  const float floored = std::floor(s);
  if (floored <= 0.0f) return 0;
  if (floored >= static_cast<float>(slices)) return slices - 1;
  return static_cast<std::uint32_t>(floored);
}

ClusterAabb cluster_aabb(const ClusterGridConfig& config, std::uint32_t width,
                         std::uint32_t height, float fov_y, float aspect, float near_plane,
                         float far_plane, std::uint32_t tx, std::uint32_t ty,
                         std::uint32_t slice) {
  const float tile = static_cast<float>(std::max(config.tile_px, 1u));
  const float w = static_cast<float>(std::max(width, 1u));
  const float h = static_cast<float>(std::max(height, 1u));
  const std::uint32_t slices = std::max(config.depth_slices, 1u);
  const float d0 = cluster_slice_depth(near_plane, far_plane, slices, slice);
  const float d1 = cluster_slice_depth(near_plane, far_plane, slices, slice + 1);
  const float nx0 = -1.0f + 2.0f * (static_cast<float>(tx) * tile) / w;
  const float nx1 = -1.0f + 2.0f * std::min(static_cast<float>(tx + 1) * tile, w) / w;
  const float ny0 = -1.0f + 2.0f * (static_cast<float>(ty) * tile) / h;
  const float ny1 = -1.0f + 2.0f * std::min(static_cast<float>(ty + 1) * tile, h) / h;
  const float f = 1.0f / std::tan(fov_y * 0.5f);
  const float ax = aspect / f;
  const float ay = 1.0f / f;
  const float xs[4] = {nx0 * d0 * ax, nx1 * d0 * ax, nx0 * d1 * ax, nx1 * d1 * ax};
  const float ys[4] = {-ny0 * d0 * ay, -ny1 * d0 * ay, -ny0 * d1 * ay, -ny1 * d1 * ay};
  ClusterAabb aabb;
  aabb.min = {*std::min_element(xs, xs + 4), *std::min_element(ys, ys + 4), -d1};
  aabb.max = {*std::max_element(xs, xs + 4), *std::max_element(ys, ys + 4), -d0};
  return aabb;
}

bool sphere_intersects_aabb(const Vec3& center, float radius, const ClusterAabb& aabb) {
  const Vec3 closest{std::clamp(center.x, aabb.min.x, aabb.max.x),
                     std::clamp(center.y, aabb.min.y, aabb.max.y),
                     std::clamp(center.z, aabb.min.z, aabb.max.z)};
  const Vec3 delta = center - closest;
  return delta.dot(delta) <= radius * radius;
}

ClusterAssignment cluster_assign_cpu(const ClusterGridConfig& config, std::uint32_t width,
                                     std::uint32_t height, float fov_y, float aspect,
                                     float near_plane, float far_plane,
                                     const std::vector<ViewLight>& lights) {
  ClusterAssignment out;
  out.dims = cluster_grid_dims(config, width, height);
  out.max_per_cluster = config.max_lights_per_cluster;
  const std::uint32_t kept =
      std::min<std::uint32_t>(static_cast<std::uint32_t>(lights.size()),
                              config.max_lights_total);
  out.light_count = kept;
  out.dropped_lights = static_cast<std::uint32_t>(lights.size()) - kept;
  out.counts.assign(out.dims.count(), 0);
  out.indices.assign(static_cast<std::size_t>(out.dims.count()) * out.max_per_cluster, 0);
  for (std::uint32_t slice = 0; slice < out.dims.z; ++slice) {
    for (std::uint32_t ty = 0; ty < out.dims.y; ++ty) {
      for (std::uint32_t tx = 0; tx < out.dims.x; ++tx) {
        const std::uint32_t cluster = (slice * out.dims.y + ty) * out.dims.x + tx;
        const ClusterAabb aabb = cluster_aabb(config, width, height, fov_y, aspect,
                                              near_plane, far_plane, tx, ty, slice);
        std::uint32_t stored = 0;
        std::uint32_t hits = 0;
        for (std::uint32_t i = 0; i < kept; ++i) {
          if (sphere_intersects_aabb(lights[i].view_position, lights[i].range, aabb)) {
            ++hits;
            if (stored < out.max_per_cluster) {
              out.indices[static_cast<std::size_t>(cluster) * out.max_per_cluster + stored] = i;
              ++stored;
            }
          }
        }
        out.counts[cluster] = stored;
        out.total_assignments += stored;
        out.cluster_overflow += hits - stored;
      }
    }
  }
  return out;
}

// --- ForwardPlusRenderer ------------------------------------

Status ForwardPlusRenderer::init(rhi::Device& device, rhi::Format color_format,
                                 ClusterGridConfig config) {
  const rhi::DeviceCapabilities& caps = device.capabilities();
  if (!caps.compute || !caps.storage_buffer) {
    return make_error(ErrorCode::Unavailable,
                      "Forward+ requires compute and storage buffers (compute=" +
                          std::to_string(caps.compute ? 1 : 0) +
                          ", storage_buffer=" + std::to_string(caps.storage_buffer ? 1 : 0) +
                          "); no fallback path is substituted");
  }
  if (config.tile_px == 0 || config.depth_slices == 0 || config.max_lights_per_cluster == 0 ||
      config.max_lights_total == 0) {
    return make_error(ErrorCode::InvalidArgument, "Forward+ cluster config has a zero field");
  }
  config_ = config;
  color_format_ = color_format;

  auto make_shader = [&device](const shaders::ShaderBlob& blob) {
    return device.create_shader_module(blob.words, blob.word_count);
  };
  auto prepass_vs = make_shader(shaders::kShader_depth_prepass_vert);
  if (!prepass_vs.ok()) return prepass_vs.error();
  prepass_vs_ = prepass_vs.value();
  auto prepass_fs = make_shader(shaders::kShader_depth_prepass_frag);
  if (!prepass_fs.ok()) return prepass_fs.error();
  prepass_fs_ = prepass_fs.value();
  auto cull_cs = make_shader(shaders::kShader_cluster_cull_comp);
  if (!cull_cs.ok()) return cull_cs.error();
  cull_cs_ = cull_cs.value();
  auto pbr_vs = make_shader(shaders::kShader_pbr_forward_plus_vert);
  if (!pbr_vs.ok()) return pbr_vs.error();
  pbr_vs_ = pbr_vs.value();
  auto pbr_fs = make_shader(shaders::kShader_pbr_forward_plus_frag);
  if (!pbr_fs.ok()) return pbr_fs.error();
  pbr_fs_ = pbr_fs.value();
  auto shadow_vs = make_shader(shaders::kShader_shadow_vert);
  if (!shadow_vs.ok()) return shadow_vs.error();
  shadow_vs_ = shadow_vs.value();
  auto shadow_fs = make_shader(shaders::kShader_shadow_frag);
  if (!shadow_fs.ok()) return shadow_fs.error();
  shadow_fs_ = shadow_fs.value();
  auto motion_vs = make_shader(shaders::kShader_motion_vectors_vert);
  if (!motion_vs.ok()) return motion_vs.error();
  motion_vs_ = motion_vs.value();
  auto motion_fs = make_shader(shaders::kShader_motion_vectors_frag);
  if (!motion_fs.ok()) return motion_fs.error();
  motion_fs_ = motion_fs.value();

  // Depth prepass pipeline (depth only).
  rhi::PipelineDesc prepass_desc;
  prepass_desc.vertex_shader = prepass_vs_;
  prepass_desc.fragment_shader = prepass_fs_;
  prepass_desc.vertex_bindings = vertex_bindings();
  prepass_desc.descriptors = {
      {0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex | rhi::kStageFragment}};
  prepass_desc.color_format = rhi::Format::Undefined;
  prepass_desc.depth_format = rhi::Format::D32_SFLOAT;
  prepass_desc.depth_compare = rhi::CompareOp::Less;
  prepass_desc.cull_mode = rhi::CullMode::None;
  prepass_desc.push_constant_size = sizeof(PushConstants);
  prepass_desc.push_constant_stages = rhi::kStageVertex;
  auto prepass_pipeline = device.create_pipeline(prepass_desc);
  if (!prepass_pipeline.ok()) return prepass_pipeline.error();
  prepass_pipeline_ = prepass_pipeline.value();

  // Cluster cull compute pipeline.
  rhi::ComputePipelineDesc cull_desc;
  cull_desc.compute_shader = cull_cs_;
  cull_desc.descriptors = {
      {0, rhi::DescriptorType::StorageBuffer, rhi::kStageCompute},
      {1, rhi::DescriptorType::StorageBuffer, rhi::kStageCompute},
      {2, rhi::DescriptorType::StorageBuffer, rhi::kStageCompute},
      {3, rhi::DescriptorType::StorageBuffer, rhi::kStageCompute},
  };
  cull_desc.push_constant_size = sizeof(CullPush);
  auto cull_pipeline = device.create_compute_pipeline(cull_desc);
  if (!cull_pipeline.ok()) return cull_pipeline.error();
  cull_pipeline_ = cull_pipeline.value();

  // Main Forward+ PBR pipeline: depth test LessOrEqual
  // against the prepass depth, depth write off.
  rhi::PipelineDesc pbr_desc;
  pbr_desc.vertex_shader = pbr_vs_;
  pbr_desc.fragment_shader = pbr_fs_;
  pbr_desc.vertex_bindings = vertex_bindings();
  pbr_desc.descriptors = {
      {0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex | rhi::kStageFragment},
      {1, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {2, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {3, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {4, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {5, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {6, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
      {7, rhi::DescriptorType::UniformBuffer, rhi::kStageFragment},
      {8, rhi::DescriptorType::StorageBuffer, rhi::kStageFragment},
      {9, rhi::DescriptorType::StorageBuffer, rhi::kStageFragment},
      {10, rhi::DescriptorType::StorageBuffer, rhi::kStageFragment},
  };
  pbr_desc.color_format = color_format_;
  pbr_desc.depth_format = rhi::Format::D32_SFLOAT;
  pbr_desc.depth_test = true;
  pbr_desc.depth_write = false;
  pbr_desc.depth_compare = rhi::CompareOp::LessOrEqual;
  pbr_desc.push_constant_size = sizeof(PushConstants);
  pbr_desc.push_constant_stages = rhi::kStageVertex;
  auto pbr_pipeline = device.create_pipeline(pbr_desc);
  if (!pbr_pipeline.ok()) return pbr_pipeline.error();
  pbr_pipeline_ = pbr_pipeline.value();

  // Shadow pipeline (existing shadow shaders, directional
  // light only this stage).
  rhi::PipelineDesc shadow_desc;
  shadow_desc.vertex_shader = shadow_vs_;
  shadow_desc.fragment_shader = shadow_fs_;
  shadow_desc.vertex_bindings = vertex_bindings();
  shadow_desc.descriptors = {{0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex}};
  shadow_desc.color_format = rhi::Format::Undefined;
  shadow_desc.depth_format = rhi::Format::D32_SFLOAT;
  shadow_desc.depth_compare = rhi::CompareOp::Less;
  shadow_desc.cull_mode = rhi::CullMode::None;
  shadow_desc.push_constant_size = sizeof(PushConstants);
  shadow_desc.push_constant_stages = rhi::kStageVertex;
  auto shadow_pipeline = device.create_pipeline(shadow_desc);
  if (!shadow_pipeline.ok()) return shadow_pipeline.error();
  shadow_pipeline_ = shadow_pipeline.value();

  // Motion-vector pipeline (WF-M6-015): single RG32F color
  // target, depth test LessOrEqual against the prepass
  // depth, depth write off. Previous-frame models arrive
  // through a storage buffer keyed by scene node index.
  rhi::PipelineDesc motion_desc;
  motion_desc.vertex_shader = motion_vs_;
  motion_desc.fragment_shader = motion_fs_;
  motion_desc.vertex_bindings = vertex_bindings();
  motion_desc.descriptors = {
      {0, rhi::DescriptorType::UniformBuffer, rhi::kStageVertex | rhi::kStageFragment},
      {1, rhi::DescriptorType::StorageBuffer, rhi::kStageVertex},
  };
  motion_desc.color_format = rhi::Format::R32G32_SFLOAT;
  motion_desc.depth_format = rhi::Format::D32_SFLOAT;
  motion_desc.depth_test = true;
  motion_desc.depth_write = false;
  motion_desc.depth_compare = rhi::CompareOp::LessOrEqual;
  motion_desc.push_constant_size = sizeof(MotionPush);
  motion_desc.push_constant_stages = rhi::kStageVertex;
  auto motion_pipeline = device.create_pipeline(motion_desc);
  if (!motion_pipeline.ok()) return motion_pipeline.error();
  motion_pipeline_ = motion_pipeline.value();

  // Stage-5 LIGHT FX + debug draw pipelines (WF-M6-018).
  auto bloom_down_cs = make_shader(shaders::kShader_light_fx_bloom_down_comp);
  if (!bloom_down_cs.ok()) return bloom_down_cs.error();
  bloom_down_cs_ = bloom_down_cs.value();
  auto bloom_up_cs = make_shader(shaders::kShader_light_fx_bloom_up_comp);
  if (!bloom_up_cs.ok()) return bloom_up_cs.error();
  bloom_up_cs_ = bloom_up_cs.value();
  auto fullscreen_vs = make_shader(shaders::kShader_light_fx_fullscreen_vert);
  if (!fullscreen_vs.ok()) return fullscreen_vs.error();
  fullscreen_vs_ = fullscreen_vs.value();
  auto composite_fs = make_shader(shaders::kShader_light_fx_composite_frag);
  if (!composite_fs.ok()) return composite_fs.error();
  composite_fs_ = composite_fs.value();
  auto volumetric_fs = make_shader(shaders::kShader_light_fx_volumetric_frag);
  if (!volumetric_fs.ok()) return volumetric_fs.error();
  volumetric_fs_ = volumetric_fs.value();
#ifndef WF_SHIPPING
  auto debug_vs = make_shader(shaders::kShader_debug_draw_vert);
  if (!debug_vs.ok()) return debug_vs.error();
  debug_vs_ = debug_vs.value();
  auto debug_fs = make_shader(shaders::kShader_debug_draw_frag);
  if (!debug_fs.ok()) return debug_fs.error();
  debug_fs_ = debug_fs.value();
#endif

  // HDR variant of the main PBR pipeline: same shaders,
  // RGBA16F color target (tonemap bypassed by uniform).
  {
    rhi::PipelineDesc hdr_desc = pbr_desc;
    hdr_desc.color_format = rhi::Format::R16G16B16A16_SFLOAT;
    auto hdr_pipeline = device.create_pipeline(hdr_desc);
    if (!hdr_pipeline.ok()) return hdr_pipeline.error();
    pbr_hdr_pipeline_ = hdr_pipeline.value();
  }

  {
    rhi::ComputePipelineDesc down_desc;
    down_desc.compute_shader = bloom_down_cs_;
    down_desc.descriptors = {
        {0, rhi::DescriptorType::CombinedImageSampler, rhi::kStageCompute},
        {1, rhi::DescriptorType::StorageImage, rhi::kStageCompute},
    };
    down_desc.push_constant_size = 16;
    auto down_pipeline = device.create_compute_pipeline(down_desc);
    if (!down_pipeline.ok()) return down_pipeline.error();
    bloom_down_pipeline_ = down_pipeline.value();
    rhi::ComputePipelineDesc up_desc;
    up_desc.compute_shader = bloom_up_cs_;
    up_desc.descriptors = down_desc.descriptors;
    auto up_pipeline = device.create_compute_pipeline(up_desc);
    if (!up_pipeline.ok()) return up_pipeline.error();
    bloom_up_pipeline_ = up_pipeline.value();
  }

  {
    rhi::PipelineDesc composite_desc;
    composite_desc.vertex_shader = fullscreen_vs_;
    composite_desc.fragment_shader = composite_fs_;
    composite_desc.descriptors = {
        {0, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
        {1, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
        {2, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
    };
    composite_desc.color_format = color_format_;
    composite_desc.depth_format = rhi::Format::Undefined;
    composite_desc.depth_test = false;
    composite_desc.depth_write = false;
    composite_desc.cull_mode = rhi::CullMode::None;
    composite_desc.push_constant_size = 128;
    composite_desc.push_constant_stages = rhi::kStageFragment;
    auto composite_pipeline = device.create_pipeline(composite_desc);
    if (!composite_pipeline.ok()) return composite_pipeline.error();
    composite_pipeline_ = composite_pipeline.value();
  }

  {
    rhi::PipelineDesc vol_desc;
    vol_desc.vertex_shader = fullscreen_vs_;
    vol_desc.fragment_shader = volumetric_fs_;
    vol_desc.descriptors = {
        {0, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment},
        {1, rhi::DescriptorType::UniformBuffer, rhi::kStageFragment},
    };
    vol_desc.color_format = rhi::Format::R16G16B16A16_SFLOAT;
    vol_desc.depth_format = rhi::Format::Undefined;
    vol_desc.depth_test = false;
    vol_desc.depth_write = false;
    vol_desc.cull_mode = rhi::CullMode::None;
    auto vol_pipeline = device.create_pipeline(vol_desc);
    if (!vol_pipeline.ok()) return vol_pipeline.error();
    volumetric_pipeline_ = vol_pipeline.value();
  }

#ifndef WF_SHIPPING
  {
    auto make_debug_pipeline = [&](rhi::PrimitiveTopology topology, bool overlay) {
      rhi::PipelineDesc desc;
      desc.vertex_shader = debug_vs_;
      desc.fragment_shader = debug_fs_;
      desc.topology = topology;
      desc.vertex_bindings = {{sizeof(DebugVertex),
                               {{0, rhi::Format::R32G32B32_SFLOAT, 0},
                                {1, rhi::Format::R32G32B32A32_SFLOAT, 12}}}};
      desc.color_format = color_format_;
      desc.depth_format = rhi::Format::D32_SFLOAT;
      desc.depth_test = true;
      desc.depth_write = false;
      desc.depth_compare = overlay ? rhi::CompareOp::Always : rhi::CompareOp::LessOrEqual;
      desc.cull_mode = rhi::CullMode::None;
      desc.alpha_blend = true;
      desc.push_constant_size = sizeof(Mat4);
      desc.push_constant_stages = rhi::kStageVertex;
      return device.create_pipeline(desc);
    };
    auto line_pipeline = make_debug_pipeline(rhi::PrimitiveTopology::LineList, false);
    if (!line_pipeline.ok()) return line_pipeline.error();
    debug_line_pipeline_ = line_pipeline.value();
    auto line_overlay = make_debug_pipeline(rhi::PrimitiveTopology::LineList, true);
    if (!line_overlay.ok()) return line_overlay.error();
    debug_line_overlay_pipeline_ = line_overlay.value();
    auto tri_pipeline = make_debug_pipeline(rhi::PrimitiveTopology::TriangleList, false);
    if (!tri_pipeline.ok()) return tri_pipeline.error();
    debug_tri_pipeline_ = tri_pipeline.value();
    auto tri_overlay = make_debug_pipeline(rhi::PrimitiveTopology::TriangleList, true);
    if (!tri_overlay.ok()) return tri_overlay.error();
    debug_tri_overlay_pipeline_ = tri_overlay.value();
  }
#endif

  // Previous-model storage buffer (grown on demand).
  rhi::BufferDesc prev_desc;
  prev_desc.size = 64 * sizeof(PrevModelGpu);
  prev_desc.usage = rhi::BufferUsage::Storage;
  prev_desc.host_visible = true;
  auto prev_models = device.create_buffer(prev_desc);
  if (!prev_models.ok()) return prev_models.error();
  prev_models_ = prev_models.value();
  prev_models_capacity_ = 64;

  rhi::SamplerDesc sampler_desc;
  sampler_desc.anisotropy = true;
  auto sampler = device.create_sampler(sampler_desc);
  if (!sampler.ok()) return sampler.error();
  sampler_ = sampler.value();
  rhi::SamplerDesc shadow_sampler_desc;
  shadow_sampler_desc.address_u = rhi::AddressMode::ClampToEdge;
  shadow_sampler_desc.address_v = rhi::AddressMode::ClampToEdge;
  auto shadow_sampler = device.create_sampler(shadow_sampler_desc);
  if (!shadow_sampler.ok()) return shadow_sampler.error();
  shadow_sampler_ = shadow_sampler.value();

  rhi::ImageDesc shadow_map_desc;
  shadow_map_desc.width = kShadowMapSize;
  shadow_map_desc.height = kShadowMapSize;
  shadow_map_desc.format = rhi::Format::D32_SFLOAT;
  shadow_map_desc.usage = rhi::ImageUsage::DepthAttachment | rhi::ImageUsage::Sampled;
  auto shadow_map = device.create_image(shadow_map_desc);
  if (!shadow_map.ok()) return shadow_map.error();
  shadow_map_ = shadow_map.value();

  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    SlotState& state = slots_[slot];
    rhi::BufferDesc frame_desc;
    frame_desc.size = sizeof(FrameUniforms);
    frame_desc.usage = rhi::BufferUsage::Uniform;
    frame_desc.host_visible = true;
    auto frame_uniform = device.create_buffer(frame_desc);
    if (!frame_uniform.ok()) return frame_uniform.error();
    state.frame_uniform = frame_uniform.value();
    rhi::BufferDesc shadow_desc_buf;
    shadow_desc_buf.size = sizeof(ShadowFrameUniforms);
    shadow_desc_buf.usage = rhi::BufferUsage::Uniform;
    shadow_desc_buf.host_visible = true;
    auto shadow_uniform = device.create_buffer(shadow_desc_buf);
    if (!shadow_uniform.ok()) return shadow_uniform.error();
    state.shadow_uniform = shadow_uniform.value();
    rhi::BufferDesc lights_desc;
    lights_desc.size = static_cast<std::uint64_t>(config_.max_lights_total) * sizeof(GpuLight);
    lights_desc.usage = rhi::BufferUsage::Storage;
    lights_desc.host_visible = true;
    auto lights = device.create_buffer(lights_desc);
    if (!lights.ok()) return lights.error();
    state.lights = lights.value();

    auto prepass_set = device.create_descriptor_set(prepass_pipeline_);
    if (!prepass_set.ok()) return prepass_set.error();
    Status updated = device.update_descriptor_set(
        prepass_set.value(),
        {{0, state.frame_uniform, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle}});
    if (!updated.ok()) return updated.error();
    state.prepass_set = prepass_set.value();

    auto shadow_set = device.create_descriptor_set(shadow_pipeline_);
    if (!shadow_set.ok()) return shadow_set.error();
    updated = device.update_descriptor_set(
        shadow_set.value(),
        {{0, state.shadow_uniform, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle}});
    if (!updated.ok()) return updated.error();
    state.shadow_set = shadow_set.value();

    rhi::BufferDesc motion_desc_buf;
    motion_desc_buf.size = sizeof(MotionUniforms);
    motion_desc_buf.usage = rhi::BufferUsage::Uniform;
    motion_desc_buf.host_visible = true;
    auto motion_uniform = device.create_buffer(motion_desc_buf);
    if (!motion_uniform.ok()) return motion_uniform.error();
    state.motion_uniform = motion_uniform.value();
    auto motion_set = device.create_descriptor_set(motion_pipeline_);
    if (!motion_set.ok()) return motion_set.error();
    rhi::DescriptorWrite prev_write;
    prev_write.binding = 1;
    prev_write.buffer = prev_models_;
    prev_write.type = rhi::DescriptorType::StorageBuffer;
    updated = device.update_descriptor_set(
        motion_set.value(),
        {{0, state.motion_uniform, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle}, prev_write});
    if (!updated.ok()) return updated.error();
    state.motion_set = motion_set.value();

    rhi::BufferDesc vol_desc_buf;
    vol_desc_buf.size = 144;  // VolUniforms (mat4 + 5 vec4)
    vol_desc_buf.usage = rhi::BufferUsage::Uniform;
    vol_desc_buf.host_visible = true;
    auto vol_uniform = device.create_buffer(vol_desc_buf);
    if (!vol_uniform.ok()) return vol_uniform.error();
    vol_uniforms_[slot] = vol_uniform.value();
  }
  return ok_status();
}

void ForwardPlusRenderer::clear_material_states(rhi::Device& device) {
  for (auto& entry : materials_) {
    for (auto& set : entry.second.sets) {
      device.destroy_descriptor_set(set);
      set = rhi::kInvalidHandle;
    }
    device.destroy_buffer(entry.second.uniform_buffer);
  }
  materials_.clear();
}

void ForwardPlusRenderer::shutdown(rhi::Device& device) {
  device.wait_idle();
  clear_material_states(device);
  device.destroy_image(depth_image_);
  device.destroy_image(offscreen_color_);
  device.destroy_buffer(readback_buffer_);
  device.destroy_image(shadow_map_);
  for (SlotState& state : slots_) {
    device.destroy_descriptor_set(state.prepass_set);
    device.destroy_descriptor_set(state.shadow_set);
    device.destroy_descriptor_set(state.cull_set);
    device.destroy_descriptor_set(state.motion_set);
    device.destroy_buffer(state.frame_uniform);
    device.destroy_buffer(state.shadow_uniform);
    device.destroy_buffer(state.motion_uniform);
    device.destroy_buffer(state.lights);
    device.destroy_buffer(state.counts);
    device.destroy_buffer(state.indices);
    device.destroy_buffer(state.cull_stats);
    state = SlotState{};
  }
  device.destroy_pipeline(prepass_pipeline_);
  device.destroy_compute_pipeline(cull_pipeline_);
  device.destroy_pipeline(pbr_pipeline_);
  device.destroy_pipeline(shadow_pipeline_);
  device.destroy_pipeline(motion_pipeline_);
  destroy_light_fx(device);
  device.destroy_pipeline(pbr_hdr_pipeline_);
  device.destroy_compute_pipeline(bloom_down_pipeline_);
  device.destroy_compute_pipeline(bloom_up_pipeline_);
  device.destroy_pipeline(composite_pipeline_);
  device.destroy_pipeline(volumetric_pipeline_);
  device.destroy_pipeline(debug_line_pipeline_);
  device.destroy_pipeline(debug_line_overlay_pipeline_);
  device.destroy_pipeline(debug_tri_pipeline_);
  device.destroy_pipeline(debug_tri_overlay_pipeline_);
  device.destroy_buffer(debug_line_buffer_);
  device.destroy_buffer(debug_tri_buffer_);
  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    device.destroy_buffer(vol_uniforms_[slot]);
    vol_uniforms_[slot] = rhi::kInvalidHandle;
  }
  device.destroy_buffer(prev_models_);
  device.destroy_image(motion_image_);
  device.destroy_buffer(motion_readback_);
  device.destroy_sampler(sampler_);
  device.destroy_sampler(shadow_sampler_);
  device.destroy_shader_module(prepass_vs_);
  device.destroy_shader_module(prepass_fs_);
  device.destroy_shader_module(cull_cs_);
  device.destroy_shader_module(pbr_vs_);
  device.destroy_shader_module(pbr_fs_);
  device.destroy_shader_module(shadow_vs_);
  device.destroy_shader_module(shadow_fs_);
  device.destroy_shader_module(motion_vs_);
  device.destroy_shader_module(motion_fs_);
  device.destroy_shader_module(bloom_down_cs_);
  device.destroy_shader_module(bloom_up_cs_);
  device.destroy_shader_module(fullscreen_vs_);
  device.destroy_shader_module(composite_fs_);
  device.destroy_shader_module(volumetric_fs_);
  device.destroy_shader_module(debug_vs_);
  device.destroy_shader_module(debug_fs_);
  depth_image_ = offscreen_color_ = shadow_map_ = rhi::kInvalidHandle;
  motion_image_ = rhi::kInvalidHandle;
  motion_readback_ = prev_models_ = rhi::kInvalidHandle;
  prev_models_capacity_ = 0;
  motion_width_ = motion_height_ = 0;
  readback_buffer_ = rhi::kInvalidHandle;
  prepass_pipeline_ = cull_pipeline_ = pbr_pipeline_ = shadow_pipeline_ = rhi::kInvalidHandle;
  motion_pipeline_ = rhi::kInvalidHandle;
  has_previous_frame_ = false;
  frame_index_ = 0;
  previous_models_.clear();
  previous_model_valid_.clear();
  history_.invalidate();
  shadow_layout_ready_ = false;
}

Status ForwardPlusRenderer::ensure_depth(rhi::Device& device, std::uint32_t width,
                                         std::uint32_t height) {
  if (depth_image_ != rhi::kInvalidHandle && depth_width_ == width && depth_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(depth_image_);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = rhi::Format::D32_SFLOAT;
  // Sampled: stage-5 volumetrics reads prepass depth.
  desc.usage = rhi::ImageUsage::DepthAttachment | rhi::ImageUsage::Sampled;
  auto image = device.create_image(desc);
  if (!image.ok()) return image.error();
  depth_image_ = image.value();
  depth_width_ = width;
  depth_height_ = height;
  return ok_status();
}

void ForwardPlusRenderer::destroy_light_fx(rhi::Device& device) {
  device.destroy_image(hdr_image_);
  device.destroy_image(vol_image_);
  for (std::uint32_t i = 0; i < kMaxBloomMips; ++i) {
    device.destroy_image(bloom_images_[i]);
    bloom_images_[i] = rhi::kInvalidHandle;
    device.destroy_descriptor_set(bloom_down_sets_[i]);
    bloom_down_sets_[i] = rhi::kInvalidHandle;
    device.destroy_descriptor_set(bloom_up_sets_[i]);
    bloom_up_sets_[i] = rhi::kInvalidHandle;
  }
  device.destroy_descriptor_set(composite_set_);
  composite_set_ = rhi::kInvalidHandle;
  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    device.destroy_descriptor_set(vol_sets_[slot]);
    vol_sets_[slot] = rhi::kInvalidHandle;
  }
  device.destroy_buffer(hdr_readback_);
  hdr_readback_ = rhi::kInvalidHandle;
  hdr_image_ = vol_image_ = rhi::kInvalidHandle;
  light_fx_width_ = light_fx_height_ = light_fx_mips_ = 0;
}

Status ForwardPlusRenderer::ensure_light_fx(rhi::Device& device, std::uint32_t width,
                                            std::uint32_t height,
                                            std::uint32_t bloom_mips) {
  bloom_mips = std::min(bloom_mips, kMaxBloomMips);
  if (hdr_image_ != rhi::kInvalidHandle && light_fx_width_ == width &&
      light_fx_height_ == height && light_fx_mips_ == bloom_mips) {
    return ok_status();
  }
  device.wait_idle();
  destroy_light_fx(device);
  auto make_image = [&](std::uint32_t w, std::uint32_t h, rhi::ImageUsage usage) {
    rhi::ImageDesc desc;
    desc.width = w;
    desc.height = h;
    desc.format = rhi::Format::R16G16B16A16_SFLOAT;
    desc.usage = usage;
    return device.create_image(desc);
  };
  auto hdr = make_image(width, height,
                        rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::Sampled |
                            rhi::ImageUsage::TransferSrc);
  if (!hdr.ok()) return hdr.error();
  hdr_image_ = hdr.value();
  auto vol = make_image(width, height,
                        rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::Sampled);
  if (!vol.ok()) return vol.error();
  vol_image_ = vol.value();

  std::uint32_t mip_w = std::max(1u, width / 2);
  std::uint32_t mip_h = std::max(1u, height / 2);
  for (std::uint32_t i = 0; i < bloom_mips; ++i) {
    auto mip = make_image(mip_w, mip_h,
                          rhi::ImageUsage::Storage | rhi::ImageUsage::Sampled);
    if (!mip.ok()) return mip.error();
    bloom_images_[i] = mip.value();
    mip_w = std::max(1u, mip_w / 2);
    mip_h = std::max(1u, mip_h / 2);
  }

  auto sampled_write = [](std::uint32_t binding, rhi::ImageHandle image,
                          rhi::SamplerHandle sampler) {
    rhi::DescriptorWrite write;
    write.binding = binding;
    write.image = image;
    write.sampler = sampler;
    write.type = rhi::DescriptorType::CombinedImageSampler;
    return write;
  };
  auto storage_write = [](std::uint32_t binding, rhi::ImageHandle image) {
    rhi::DescriptorWrite write;
    write.binding = binding;
    write.image = image;
    write.type = rhi::DescriptorType::StorageImage;
    return write;
  };

  for (std::uint32_t i = 0; i < bloom_mips; ++i) {
    auto down_set = device.create_descriptor_set(bloom_down_pipeline_);
    if (!down_set.ok()) return down_set.error();
    const rhi::ImageHandle src = i == 0 ? hdr_image_ : bloom_images_[i - 1];
    Status updated = device.update_descriptor_set(
        down_set.value(), {sampled_write(0, src, sampler_), storage_write(1, bloom_images_[i])});
    if (!updated.ok()) return updated.error();
    bloom_down_sets_[i] = down_set.value();
    if (i + 1 < bloom_mips) {
      auto up_set = device.create_descriptor_set(bloom_up_pipeline_);
      if (!up_set.ok()) return up_set.error();
      updated = device.update_descriptor_set(
          up_set.value(), {sampled_write(0, bloom_images_[i + 1], sampler_),
                           storage_write(1, bloom_images_[i])});
      if (!updated.ok()) return updated.error();
      bloom_up_sets_[i] = up_set.value();
    }
  }

  auto composite_set = device.create_descriptor_set(composite_pipeline_);
  if (!composite_set.ok()) return composite_set.error();
  Status updated = device.update_descriptor_set(
      composite_set.value(),
      {sampled_write(0, hdr_image_, sampler_),
       sampled_write(1, bloom_mips > 0 ? bloom_images_[0] : hdr_image_, sampler_),
       sampled_write(2, vol_image_, sampler_)});
  if (!updated.ok()) return updated.error();
  composite_set_ = composite_set.value();

  for (std::uint32_t slot = 0; slot < kFrameSlots; ++slot) {
    auto vol_set = device.create_descriptor_set(volumetric_pipeline_);
    if (!vol_set.ok()) return vol_set.error();
    rhi::DescriptorWrite uniform_write;
    uniform_write.binding = 1;
    uniform_write.buffer = vol_uniforms_[slot];
    uniform_write.type = rhi::DescriptorType::UniformBuffer;
    updated = device.update_descriptor_set(
        vol_set.value(), {sampled_write(0, depth_image_, sampler_), uniform_write});
    if (!updated.ok()) return updated.error();
    vol_sets_[slot] = vol_set.value();
  }

  rhi::BufferDesc readback_desc;
  readback_desc.size = static_cast<std::uint64_t>(width) * height * 8;  // RGBA16F
  readback_desc.usage = rhi::BufferUsage::TransferDst;
  readback_desc.host_visible = true;
  auto readback = device.create_buffer(readback_desc);
  if (!readback.ok()) return readback.error();
  hdr_readback_ = readback.value();

  light_fx_width_ = width;
  light_fx_height_ = height;
  light_fx_mips_ = bloom_mips;
  return ok_status();
}

Status ForwardPlusRenderer::ensure_debug_buffers(rhi::Device& device,
                                                 std::uint64_t line_bytes,
                                                 std::uint64_t tri_bytes) {
  auto ensure = [&](rhi::BufferHandle& buffer, std::uint64_t& capacity,
                    std::uint64_t needed) -> Status {
    if (needed == 0 || (buffer != rhi::kInvalidHandle && capacity >= needed)) {
      return ok_status();
    }
    device.wait_idle();
    device.destroy_buffer(buffer);
    rhi::BufferDesc desc;
    desc.size = needed;
    desc.usage = rhi::BufferUsage::Vertex;
    desc.host_visible = true;
    auto created = device.create_buffer(desc);
    if (!created.ok()) return created.error();
    buffer = created.value();
    capacity = needed;
    return ok_status();
  };
  Status status = ensure(debug_line_buffer_, debug_line_capacity_, line_bytes);
  if (!status.ok()) return status;
  return ensure(debug_tri_buffer_, debug_tri_capacity_, tri_bytes);
}

Status ForwardPlusRenderer::ensure_motion(rhi::Device& device, std::uint32_t width,
                                          std::uint32_t height) {
  if (motion_image_ != rhi::kInvalidHandle && motion_width_ == width &&
      motion_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(motion_image_);
  device.destroy_buffer(motion_readback_);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = rhi::Format::R32G32_SFLOAT;
  desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::TransferSrc;
  auto image = device.create_image(desc);
  if (!image.ok()) return image.error();
  motion_image_ = image.value();
  rhi::BufferDesc buffer_desc;
  buffer_desc.size = static_cast<std::uint64_t>(width) * height * 2 * sizeof(float);
  buffer_desc.usage = rhi::BufferUsage::TransferDst;
  buffer_desc.host_visible = true;
  auto buffer = device.create_buffer(buffer_desc);
  if (!buffer.ok()) return buffer.error();
  motion_readback_ = buffer.value();
  motion_width_ = width;
  motion_height_ = height;
  return ok_status();
}

Status ForwardPlusRenderer::ensure_prev_models(rhi::Device& device, std::uint32_t node_count) {
  if (prev_models_capacity_ >= node_count && prev_models_ != rhi::kInvalidHandle) {
    return ok_status();
  }
  device.wait_idle();
  std::uint32_t capacity = std::max(prev_models_capacity_, 64u);
  while (capacity < node_count) capacity *= 2;
  device.destroy_buffer(prev_models_);
  rhi::BufferDesc desc;
  desc.size = static_cast<std::uint64_t>(capacity) * sizeof(PrevModelGpu);
  desc.usage = rhi::BufferUsage::Storage;
  desc.host_visible = true;
  auto buffer = device.create_buffer(desc);
  if (!buffer.ok()) return buffer.error();
  prev_models_ = buffer.value();
  prev_models_capacity_ = capacity;
  // Rebind every slot's motion set to the new buffer.
  for (SlotState& state : slots_) {
    if (state.motion_set == rhi::kInvalidHandle) continue;
    rhi::DescriptorWrite prev_write;
    prev_write.binding = 1;
    prev_write.buffer = prev_models_;
    prev_write.type = rhi::DescriptorType::StorageBuffer;
    Status updated = device.update_descriptor_set(state.motion_set, {prev_write});
    if (!updated.ok()) return updated;
  }
  return ok_status();
}

Status ForwardPlusRenderer::ensure_offscreen(rhi::Device& device, std::uint32_t width,
                                             std::uint32_t height) {
  if (offscreen_color_ != rhi::kInvalidHandle && offscreen_width_ == width &&
      offscreen_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(offscreen_color_);
  device.destroy_buffer(readback_buffer_);
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = color_format_;
  desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::TransferSrc;
  auto image = device.create_image(desc);
  if (!image.ok()) return image.error();
  offscreen_color_ = image.value();
  rhi::BufferDesc buffer_desc;
  buffer_desc.size = static_cast<std::uint64_t>(width) * height * 4;
  buffer_desc.usage = rhi::BufferUsage::TransferDst;
  buffer_desc.host_visible = true;
  auto buffer = device.create_buffer(buffer_desc);
  if (!buffer.ok()) return buffer.error();
  readback_buffer_ = buffer.value();
  offscreen_width_ = width;
  offscreen_height_ = height;
  return ok_status();
}

Status ForwardPlusRenderer::ensure_cluster_buffers(rhi::Device& device, std::uint32_t slot,
                                                   std::uint32_t cluster_count) {
  SlotState& state = slots_[slot];
  if (state.cluster_capacity >= cluster_count && state.counts != rhi::kInvalidHandle) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_descriptor_set(state.cull_set);
  state.cull_set = rhi::kInvalidHandle;
  device.destroy_buffer(state.counts);
  device.destroy_buffer(state.indices);
  device.destroy_buffer(state.cull_stats);
  // Material descriptor sets reference the old cluster
  // buffers; drop them so they rebuild against the new ones.
  clear_material_states(device);

  rhi::BufferDesc counts_desc;
  counts_desc.size = static_cast<std::uint64_t>(cluster_count) * sizeof(std::uint32_t);
  counts_desc.usage = rhi::BufferUsage::Storage;
  counts_desc.host_visible = true;
  auto counts = device.create_buffer(counts_desc);
  if (!counts.ok()) return counts.error();
  state.counts = counts.value();
  rhi::BufferDesc indices_desc;
  indices_desc.size = static_cast<std::uint64_t>(cluster_count) *
                      config_.max_lights_per_cluster * sizeof(std::uint32_t);
  indices_desc.usage = rhi::BufferUsage::Storage;
  indices_desc.host_visible = true;
  auto indices = device.create_buffer(indices_desc);
  if (!indices.ok()) return indices.error();
  state.indices = indices.value();
  rhi::BufferDesc stats_desc;
  stats_desc.size = 16;
  stats_desc.usage = rhi::BufferUsage::Storage;
  stats_desc.host_visible = true;
  auto stats = device.create_buffer(stats_desc);
  if (!stats.ok()) return stats.error();
  state.cull_stats = stats.value();
  state.cluster_capacity = cluster_count;

  auto set = device.create_descriptor_set(cull_pipeline_);
  if (!set.ok()) return set.error();
  auto storage_write = [](std::uint32_t binding, rhi::BufferHandle buffer) {
    rhi::DescriptorWrite write;
    write.binding = binding;
    write.type = rhi::DescriptorType::StorageBuffer;
    write.buffer = buffer;
    return write;
  };
  const Status updated = device.update_descriptor_set(
      set.value(), {storage_write(0, state.lights), storage_write(1, state.counts),
                    storage_write(2, state.indices), storage_write(3, state.cull_stats)});
  if (!updated.ok()) return updated.error();
  state.cull_set = set.value();
  return ok_status();
}

Status ForwardPlusRenderer::prepare_material(rhi::Device& device, Material& material,
                                             std::uint32_t slot) {
  MaterialState* state = nullptr;
  for (auto& entry : materials_) {
    if (entry.first == &material) {
      state = &entry.second;
      break;
    }
  }
  if (state == nullptr) {
    materials_.push_back({&material, MaterialState{}});
    state = &materials_.back().second;
    rhi::BufferDesc desc;
    desc.size = sizeof(MaterialUniforms);
    desc.usage = rhi::BufferUsage::Uniform;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) return buffer.error();
    state->uniform_buffer = buffer.value();
  }
  MaterialUniforms uniforms{};
  uniforms.base_color_factor = material.base_color_factor;
  uniforms.emissive_factor = {material.emissive_factor.x, material.emissive_factor.y,
                              material.emissive_factor.z, 0.0f};
  uniforms.metallic_factor = material.metallic_factor;
  uniforms.roughness_factor = material.roughness_factor;
  uniforms.flags = 0;
  if (material.base_color_texture != rhi::kInvalidHandle) uniforms.flags |= 1u;
  if (material.metallic_roughness_texture != rhi::kInvalidHandle) uniforms.flags |= 2u;
  if (material.normal_texture != rhi::kInvalidHandle) uniforms.flags |= 4u;
  if (material.emissive_texture != rhi::kInvalidHandle) uniforms.flags |= 8u;
  if (material.occlusion_texture != rhi::kInvalidHandle) uniforms.flags |= 16u;
  Status status = device.write_buffer(state->uniform_buffer, 0, &uniforms, sizeof(uniforms));
  if (!status.ok()) return status;

  const rhi::ImageHandle textures[5] = {material.base_color_texture,
                                        material.metallic_roughness_texture,
                                        material.normal_texture, material.emissive_texture,
                                        material.occlusion_texture};
  bool textures_match = true;
  for (int i = 0; i < 5; ++i) {
    if (state->textures[i] != textures[i]) textures_match = false;
  }
  if (state->sets[slot] != rhi::kInvalidHandle && textures_match) {
    return ok_status();
  }
  if (state->sets[slot] != rhi::kInvalidHandle) {
    device.destroy_descriptor_set(state->sets[slot]);
    state->sets[slot] = rhi::kInvalidHandle;
  }
  auto set = device.create_descriptor_set(pbr_pipeline_);
  if (!set.ok()) return set.error();
  const SlotState& slot_state = slots_[slot];
  std::vector<rhi::DescriptorWrite> writes;
  writes.push_back({0, slot_state.frame_uniform, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle});
  // Untextured materials still need valid sampled images;
  // reuse the scene's own textures when present, else bind
  // the shadow map as a harmless stand-in (flags gate use).
  auto pick = [&](rhi::ImageHandle texture) {
    return texture != rhi::kInvalidHandle ? texture : shadow_map_;
  };
  writes.push_back({1, rhi::kInvalidHandle, 0, 0, pick(textures[0]), sampler_});
  writes.push_back({2, rhi::kInvalidHandle, 0, 0, pick(textures[1]), sampler_});
  writes.push_back({3, rhi::kInvalidHandle, 0, 0, pick(textures[2]), sampler_});
  writes.push_back({4, rhi::kInvalidHandle, 0, 0, pick(textures[3]), sampler_});
  writes.push_back({5, rhi::kInvalidHandle, 0, 0, pick(textures[4]), sampler_});
  writes.push_back({6, rhi::kInvalidHandle, 0, 0, shadow_map_, shadow_sampler_});
  writes.push_back({7, state->uniform_buffer, 0, 0, rhi::kInvalidHandle, rhi::kInvalidHandle});
  auto storage_write = [](std::uint32_t binding, rhi::BufferHandle buffer) {
    rhi::DescriptorWrite write;
    write.binding = binding;
    write.type = rhi::DescriptorType::StorageBuffer;
    write.buffer = buffer;
    return write;
  };
  writes.push_back(storage_write(8, slot_state.lights));
  writes.push_back(storage_write(9, slot_state.counts));
  writes.push_back(storage_write(10, slot_state.indices));
  status = device.update_descriptor_set(set.value(), writes);
  if (!status.ok()) {
    device.destroy_descriptor_set(set.value());
    return status;
  }
  state->sets[slot] = set.value();
  for (int i = 0; i < 5; ++i) state->textures[i] = textures[i];
  return ok_status();
}

Status ForwardPlusRenderer::render(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                                   const Camera& camera, rhi::ImageHandle color_image,
                                   std::uint32_t width, std::uint32_t height,
                                   std::uint32_t frame_slot, const float clear_color[4]) {
  if (frame_slot >= kFrameSlots) {
    return make_error(ErrorCode::InvalidArgument, "frame slot out of range");
  }
  const rhi::Format target_format = device.image_format(color_image);
  if (target_format != color_format_) {
    return make_error(ErrorCode::InvalidArgument,
                      "render target format does not match renderer pipeline format");
  }
  const bool encode_srgb = color::target_needs_srgb_encode(target_format);
  Status status = ensure_depth(device, width, height);
  if (!status.ok()) return status;
  if (motion_enabled_) {
    status = ensure_motion(device, width, height);
    if (!status.ok()) return status;
    status = ensure_prev_models(device, static_cast<std::uint32_t>(scene.nodes.size()));
    if (!status.ok()) return status;
  }
  // Stage-5 LIGHT FX setup (WF-M6-018): resolve tier
  // profile + environment, named degradations on missing
  // capabilities, exposure resolution (auto meters from
  // the previous frame's HDR readback).
  const bool light_fx_active = light_fx_.enabled;
  LightFxSettings fx = light_fx_;
  bool bloom_active = false;
  bool vol_active = false;
  float applied_ev = fx.exposure_ev;
  if (light_fx_active) {
    fx = light_fx_apply_tier(fx, tier_);
    if (light_fx_env_set_) {
      fx.volumetrics = light_fx_apply_environment(fx.volumetrics, light_fx_env_);
    }
    const rhi::DeviceCapabilities& caps = device.capabilities();
    bloom_active = fx.bloom.enabled && fx.bloom.max_mips > 0 && caps.storage_image;
    vol_active = fx.volumetrics.enabled && fx.volumetrics.steps > 0;
    status = ensure_light_fx(device, width, height, bloom_active ? fx.bloom.max_mips : 0);
    if (!status.ok()) return status;
    switch (fx.exposure_mode) {
      case ExposureMode::Manual:
        applied_ev = fx.exposure_ev;
        break;
      case ExposureMode::AutoLocked:
        auto_exposure_.locked = true;
        auto_exposure_.current_ev = fx.exposure_ev;
        applied_ev = fx.exposure_ev;
        break;
      case ExposureMode::Auto:
        auto_exposure_.locked = false;
        if (metered_ev_valid_) {
          applied_ev = auto_exposure_.update(metered_ev_, frame_dt_, fx.adaptation_rate);
        } else {
          applied_ev = auto_exposure_.current_ev;
        }
        break;
    }
    light_fx_stats_.active = true;
    light_fx_stats_.bloom_mips_used = bloom_active ? light_fx_mips_ : 0;
    light_fx_stats_.bloom_unavailable = fx.bloom.enabled && !bloom_active;
    light_fx_stats_.volumetrics_unavailable = fx.volumetrics.enabled && !vol_active;
    light_fx_stats_.exposure_ev_applied = applied_ev;
  } else {
    light_fx_stats_ = LightFxStats{};
  }

  // Stage-5 debug draw batches (WF-M6-018): build + upload
  // before recording; category toggles/caps applied by
  // build_batches, overflow counted in stats.
  std::vector<DebugBatch> debug_batches;
  std::vector<std::uint32_t> debug_line_offsets;
  std::vector<std::uint32_t> debug_tri_offsets;
  if (debug_draw_ != nullptr) {
    debug_batches = debug_draw_->build_batches();
    std::uint64_t line_bytes = 0;
    std::uint64_t tri_bytes = 0;
    for (const DebugBatch& batch : debug_batches) {
      line_bytes += batch.line_vertices.size() * sizeof(DebugVertex);
      tri_bytes += batch.tri_vertices.size() * sizeof(DebugVertex);
    }
    status = ensure_debug_buffers(device, line_bytes, tri_bytes);
    if (!status.ok()) return status;
    std::uint64_t line_offset = 0;
    std::uint64_t tri_offset = 0;
    for (const DebugBatch& batch : debug_batches) {
      debug_line_offsets.push_back(static_cast<std::uint32_t>(line_offset));
      debug_tri_offsets.push_back(static_cast<std::uint32_t>(tri_offset));
      if (!batch.line_vertices.empty()) {
        status = device.write_buffer(
            debug_line_buffer_, line_offset, batch.line_vertices.data(),
            batch.line_vertices.size() * sizeof(DebugVertex));
        if (!status.ok()) return status;
        line_offset += batch.line_vertices.size() * sizeof(DebugVertex);
      }
      if (!batch.tri_vertices.empty()) {
        status = device.write_buffer(
            debug_tri_buffer_, tri_offset, batch.tri_vertices.data(),
            batch.tri_vertices.size() * sizeof(DebugVertex));
        if (!status.ok()) return status;
        tri_offset += batch.tri_vertices.size() * sizeof(DebugVertex);
      }
    }
    debug_draw_stats_ = debug_draw_->stats();
  }

  const ClusterGridDims dims = cluster_grid_dims(config_, width, height);
  status = ensure_cluster_buffers(device, frame_slot, dims.count());
  if (!status.ok()) return status;
  SlotState& state = slots_[frame_slot];
  last_slot_ = frame_slot;
  last_dims_ = dims;

  scene.compute_world_matrices();
  const std::vector<DrawItem> draws = scene.collect_draws();

  // Light list: point_lights when non-empty, else the
  // legacy single point light. Truncation is counted.
  std::vector<PointLight> scene_lights;
  if (!scene.point_lights.empty()) {
    scene_lights = scene.point_lights;
  } else {
    scene_lights.push_back(scene.point_light);
  }
  const std::uint32_t kept = std::min<std::uint32_t>(
      static_cast<std::uint32_t>(scene_lights.size()), config_.max_lights_total);
  last_light_count_ = kept;
  last_dropped_ = static_cast<std::uint32_t>(scene_lights.size()) - kept;

  const float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
  const Mat4 view = camera.view_matrix();
  std::vector<GpuLight> gpu_lights(kept);
  for (std::uint32_t i = 0; i < kept; ++i) {
    const PointLight& light = scene_lights[i];
    const Vec3 view_pos = view.transform_point(light.position);
    gpu_lights[i].view_pos_range = {view_pos.x, view_pos.y, view_pos.z, light.range};
    gpu_lights[i].world_pos_range = {light.position.x, light.position.y, light.position.z,
                                     light.range};
    gpu_lights[i].color_intensity = {light.color.x, light.color.y, light.color.z,
                                     light.intensity};
  }
  if (kept > 0) {
    status = device.write_buffer(state.lights, 0, gpu_lights.data(),
                                 kept * sizeof(GpuLight));
    if (!status.ok()) return status;
  }
  const std::uint32_t zero_stats[4] = {0, 0, 0, 0};
  status = device.write_buffer(state.cull_stats, 0, zero_stats, sizeof(zero_stats));
  if (!status.ok()) return status;

  FrameUniforms uniforms{};
  // Stage-4 temporal frame setup (WF-M6-015): unjittered
  // projection is the history identity; jitter (when
  // enabled) offsets the rendered projection and is
  // reported to the motion pass so reprojection lands on
  // the jittered frames actually rendered.
  const Mat4 projection = camera.projection_matrix(aspect);
  Vec2 jitter_uv{0.0f, 0.0f};
  Mat4 jittered_projection = projection;
  if (jitter_enabled_) {
    const std::uint32_t sequence = static_cast<std::uint32_t>(frame_index_ % 8) + 1;
    const float jitter_x_px = halton(sequence, 2) - 0.5f;
    const float jitter_y_px = halton(sequence, 3) - 0.5f;
    jittered_projection.m[8] -= 2.0f * jitter_x_px / static_cast<float>(width);
    jittered_projection.m[9] -= 2.0f * jitter_y_px / static_cast<float>(height);
    jitter_uv = {jitter_x_px / static_cast<float>(width),
                 jitter_y_px / static_cast<float>(height)};
  }
  const Mat4 view_proj = projection * view;
  const Mat4 view_proj_jittered = jittered_projection * view;

  TemporalFrameContext temporal{};
  temporal.render_width = width;
  temporal.render_height = height;
  temporal.output_width = width;
  temporal.output_height = height;
  temporal.tier = tier_;
  temporal.view_proj = view_proj;
  temporal.previous_view_proj = has_previous_frame_ ? previous_view_proj_ : view_proj;
  temporal.projection = projection;
  temporal.jitter_uv = jitter_uv;
  temporal.previous_jitter_uv = has_previous_frame_ ? previous_jitter_uv_ : jitter_uv;
  temporal.frame_index = frame_index_;
  temporal.camera_cut = pending_camera_cut_;
  temporal.motion_vectors_available = motion_enabled_;
  temporal.depth_available = true;
  temporal.color_history_available = has_previous_frame_;
  const HistoryResetReason reset_reason = history_.evaluate(temporal);
  last_temporal_ = temporal;
  last_reset_ = reset_reason;
  // Motion is produced only when a comparable previous
  // frame exists; on reset frames the motion target is
  // cleared to the invalid sentinel (no fabricated
  // history across a discontinuity).
  const bool produce_motion =
      motion_enabled_ && has_previous_frame_ && reset_reason == HistoryResetReason::None;
  if (motion_enabled_) {
    MotionUniforms motion_uniforms{};
    motion_uniforms.view_proj_jittered = view_proj_jittered;
    motion_uniforms.view_proj = view_proj;
    motion_uniforms.previous_view_proj = temporal.previous_view_proj;
    motion_uniforms.jitter_uv = {jitter_uv.x, jitter_uv.y, 0.0f, 0.0f};
    motion_uniforms.previous_jitter_uv = {temporal.previous_jitter_uv.x,
                                          temporal.previous_jitter_uv.y, 0.0f, 0.0f};
    motion_uniforms.screen_size = {static_cast<float>(width), static_cast<float>(height), 0.0f,
                                   0.0f};
    status = device.write_buffer(state.motion_uniform, 0, &motion_uniforms,
                                 sizeof(motion_uniforms));
    if (!status.ok()) return status;
    std::vector<PrevModelGpu> prev_gpu(prev_models_capacity_);
    for (std::uint32_t i = 0; i < prev_models_capacity_; ++i) {
      prev_gpu[i].model = Mat4::identity();
      prev_gpu[i].valid = {0.0f, 0.0f, 0.0f, 0.0f};
      if (i < previous_models_.size() && previous_model_valid_[i]) {
        prev_gpu[i].model = previous_models_[i];
        prev_gpu[i].valid = {1.0f, 0.0f, 0.0f, 0.0f};
      }
    }
    status = device.write_buffer(prev_models_, 0, prev_gpu.data(),
                                 prev_gpu.size() * sizeof(PrevModelGpu));
    if (!status.ok()) return status;
  }

  uniforms.view_proj = view_proj_jittered;
  uniforms.light_view_proj = light_view_proj(scene);
  uniforms.view = view;
  const Vec3 camera_pos = camera.position();
  uniforms.camera_position = {camera_pos.x, camera_pos.y, camera_pos.z, encode_srgb ? 1.0f : 0.0f};
  const Vec3 dir = scene.directional_light.direction_to_light.normalized();
  uniforms.dir_light_direction = {dir.x, dir.y, dir.z, 0.0f};
  uniforms.dir_light_color = {scene.directional_light.color.x, scene.directional_light.color.y,
                              scene.directional_light.color.z, 1.0f};
  uniforms.cluster_grid = {static_cast<float>(dims.x), static_cast<float>(dims.y),
                           static_cast<float>(dims.z), static_cast<float>(config_.tile_px)};
  uniforms.cluster_depth = {camera.near_plane, camera.far_plane,
                            1.0f / std::log(camera.far_plane / camera.near_plane),
                            static_cast<float>(config_.max_lights_per_cluster)};
  uniforms.screen_size = {static_cast<float>(width), static_cast<float>(height), 0.0f, 0.0f};
  uniforms.light_fx_params = {light_fx_active ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f};
  status = device.write_buffer(state.frame_uniform, 0, &uniforms, sizeof(uniforms));
  if (!status.ok()) return status;

  if (vol_active) {
    // VolUniforms layout mirrors light_fx_volumetric.frag:
    // mat4 inv_view_proj + 5 vec4 = 144 bytes.
    struct VolUniforms {
      Mat4 inv_view_proj;
      Vec4 camera_pos;
      Vec4 sun_dir;
      Vec4 fog;
      Vec4 march;
      Vec4 fog_color;
    };
    static_assert(sizeof(VolUniforms) == 144, "VolUniforms layout");
    VolUniforms vol_uniforms{};
    vol_uniforms.inv_view_proj = view_proj.inverse();
    vol_uniforms.camera_pos = {camera_pos.x, camera_pos.y, camera_pos.z, 0.0f};
    const Vec3 sun_dir = light_fx_env_set_ ? light_fx_env_.sun_direction_to_light : dir;
    vol_uniforms.sun_dir = {sun_dir.x, sun_dir.y, sun_dir.z, 0.0f};
    vol_uniforms.fog = {fx.volumetrics.density, fx.volumetrics.height_falloff,
                        fx.volumetrics.base_height, fx.volumetrics.anisotropy_g};
    vol_uniforms.march = {fx.volumetrics.max_distance,
                          static_cast<float>(fx.volumetrics.steps),
                          fx.volumetrics.sun_intensity, 0.0f};
    vol_uniforms.fog_color = {fx.volumetrics.fog_color.x, fx.volumetrics.fog_color.y,
                              fx.volumetrics.fog_color.z, 0.0f};
    status = device.write_buffer(vol_uniforms_[frame_slot], 0, &vol_uniforms,
                                 sizeof(vol_uniforms));
    if (!status.ok()) return status;
  }

  ShadowFrameUniforms shadow_uniforms{};
  shadow_uniforms.view_proj = uniforms.view_proj;
  shadow_uniforms.light_view_proj = uniforms.light_view_proj;
  shadow_uniforms.camera_position = uniforms.camera_position;
  shadow_uniforms.dir_light_direction = uniforms.dir_light_direction;
  shadow_uniforms.dir_light_color = uniforms.dir_light_color;
  shadow_uniforms.point_light_position = {scene.point_light.position.x,
                                          scene.point_light.position.y,
                                          scene.point_light.position.z, scene.point_light.range};
  shadow_uniforms.point_light_color = {scene.point_light.color.x, scene.point_light.color.y,
                                       scene.point_light.color.z, scene.point_light.intensity};
  status = device.write_buffer(state.shadow_uniform, 0, &shadow_uniforms, sizeof(shadow_uniforms));
  if (!status.ok()) return status;

  float effective_clear[4] = {clear_color[0], clear_color[1], clear_color[2], clear_color[3]};
  // HDR path: clear stays linear; composite encodes.
  if (encode_srgb && !light_fx_active) {
    effective_clear[0] = color::linear_to_srgb(effective_clear[0]);
    effective_clear[1] = color::linear_to_srgb(effective_clear[1]);
    effective_clear[2] = color::linear_to_srgb(effective_clear[2]);
  }

  auto draw_all = [&](rhi::CommandBuffer& c, bool with_materials) -> Status {
    Material default_material;
    for (const DrawItem& draw : draws) {
      if (with_materials) {
        Material* material = draw.material != nullptr
                                 ? const_cast<Material*>(draw.material)
                                 : &default_material;
        Status s = prepare_material(device, *material, frame_slot);
        if (!s.ok()) return s;
        // prepare_material may have rebuilt the cache vector;
        // re-fetch the set by pointer identity.
        rhi::DescriptorSetHandle set = rhi::kInvalidHandle;
        for (const auto& entry : materials_) {
          if (entry.first == material) set = entry.second.sets[frame_slot];
        }
        c.bind_descriptor_set(set);
      }
      PushConstants push;
      push.model = draw.model;
      push.normal_matrix = draw.model.normal_matrix();
      c.push_constants(&push, sizeof(push));
      c.bind_vertex_buffer(draw.mesh->vertex_buffer);
      c.bind_index_buffer(draw.mesh->index_buffer, draw.mesh->index32);
      c.draw_indexed(draw.mesh->index_count);
    }
    return ok_status();
  };

  // Frame graph: depth prepass -> cluster cull -> shadow ->
  // main. Buffer barriers (compute write -> fragment read)
  // are derived by compile(); image barriers likewise.
  FrameGraph graph;
  FrameResourceDesc depth_desc;
  depth_desc.name = "depth";
  const FrameResourceId depth_id = graph.add_resource(depth_desc);
  FrameResourceDesc color_desc;
  color_desc.name = "color";
  color_desc.external = true;
  const FrameResourceId color_id = graph.add_resource(color_desc);
  FrameResourceDesc shadow_desc;
  shadow_desc.name = "shadow";
  shadow_desc.initial_layout =
      shadow_layout_ready_ ? rhi::ImageLayout::ShaderReadOnly : rhi::ImageLayout::Undefined;
  const FrameResourceId shadow_id = graph.add_resource(shadow_desc);
  FrameResourceDesc lights_desc;
  lights_desc.name = "lights";
  lights_desc.kind = FrameResourceKind::Buffer;
  lights_desc.external = true;
  const FrameResourceId lights_id = graph.add_resource(lights_desc);
  FrameResourceDesc counts_desc;
  counts_desc.name = "cluster-counts";
  counts_desc.kind = FrameResourceKind::Buffer;
  const FrameResourceId counts_id = graph.add_resource(counts_desc);
  FrameResourceDesc indices_desc;
  indices_desc.name = "cluster-indices";
  indices_desc.kind = FrameResourceKind::Buffer;
  const FrameResourceId indices_id = graph.add_resource(indices_desc);
  FrameResourceDesc stats_desc;
  stats_desc.name = "cull-stats";
  stats_desc.kind = FrameResourceKind::Buffer;
  const FrameResourceId stats_id = graph.add_resource(stats_desc);
  FrameResourceId motion_id = 0;
  if (motion_enabled_) {
    FrameResourceDesc motion_desc;
    motion_desc.name = "motion-vectors";
    motion_id = graph.add_resource(motion_desc);
  }
  // Stage-5 LIGHT FX resources (WF-M6-018).
  FrameResourceId hdr_id = 0;
  FrameResourceId vol_id = 0;
  std::vector<FrameResourceId> bloom_ids;
  if (light_fx_active) {
    FrameResourceDesc hdr_desc;
    hdr_desc.name = "hdr";
    hdr_id = graph.add_resource(hdr_desc);
    FrameResourceDesc vol_desc;
    vol_desc.name = "volumetrics";
    vol_id = graph.add_resource(vol_desc);
    for (std::uint32_t i = 0; i < light_fx_mips_; ++i) {
      FrameResourceDesc bloom_desc;
      bloom_desc.name = "bloom-" + std::to_string(i);
      bloom_ids.push_back(graph.add_resource(bloom_desc));
    }
  }

  Status pass_status = ok_status();
  FramePassDesc prepass;
  prepass.name = "depth-prepass";
  prepass.writes = {depth_id};
  prepass.write_layouts = {rhi::ImageLayout::DepthAttachment};
  prepass.execute = [&](rhi::CommandBuffer& c) {
    const float unused_clear[4] = {0, 0, 0, 0};
    c.begin_rendering(rhi::kInvalidHandle, depth_image_, unused_clear, 1.0f, false, true);
    c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    c.set_scissor(0, 0, width, height);
    c.bind_pipeline(prepass_pipeline_);
    c.bind_descriptor_set(state.prepass_set);
    pass_status = draw_all(c, false);
    c.end_rendering();
  };
  graph.add_pass(prepass);

  // Motion-vector pass (WF-M6-015): after the depth
  // prepass so LessOrEqual keeps only visible surfaces.
  // On reset frames the target is cleared to the invalid
  // sentinel and no draws run.
  if (motion_enabled_) {
    FramePassDesc motion_pass;
    motion_pass.name = "motion-vectors";
    motion_pass.reads = {depth_id};
    motion_pass.read_layouts = {rhi::ImageLayout::DepthAttachment};
    motion_pass.writes = {motion_id};
    motion_pass.write_layouts = {rhi::ImageLayout::ColorAttachment};
    motion_pass.execute = [&](rhi::CommandBuffer& c) {
      const float invalid_clear[4] = {kMotionInvalid, kMotionInvalid, 0.0f, 0.0f};
      c.begin_rendering(motion_image_, depth_image_, invalid_clear, 1.0f, true, false);
      c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
      c.set_scissor(0, 0, width, height);
      if (produce_motion) {
        c.bind_pipeline(motion_pipeline_);
        c.bind_descriptor_set(state.motion_set);
        for (const DrawItem& draw : draws) {
          if (draw.node_index < 0) continue;
          MotionPush push{};
          push.model = draw.model;
          push.node_index = static_cast<std::uint32_t>(draw.node_index);
          c.push_constants(&push, sizeof(push));
          c.bind_vertex_buffer(draw.mesh->vertex_buffer);
          c.bind_index_buffer(draw.mesh->index_buffer, draw.mesh->index32);
          c.draw_indexed(draw.mesh->index_count);
        }
      }
      c.end_rendering();
    };
    graph.add_pass(motion_pass);
  }

  FramePassDesc cull;
  cull.name = "cluster-cull";
  cull.reads = {lights_id};
  cull.read_access = {rhi::BufferAccess::ComputeRead};
  cull.writes = {counts_id, indices_id, stats_id};
  cull.write_access = {rhi::BufferAccess::ComputeWrite, rhi::BufferAccess::ComputeWrite,
                       rhi::BufferAccess::ComputeWrite};
  cull.execute = [&](rhi::CommandBuffer& c) {
    const float f = 1.0f / std::tan(camera.fov_y * 0.5f);
    CullPush push{};
    push.grid[0] = dims.x;
    push.grid[1] = dims.y;
    push.grid[2] = dims.z;
    push.grid[3] = kept;
    push.proj[0] = aspect / f;
    push.proj[1] = 1.0f / f;
    push.proj[2] = camera.near_plane;
    push.proj[3] = camera.far_plane;
    push.screen[0] = static_cast<float>(width);
    push.screen[1] = static_cast<float>(height);
    push.screen[2] = static_cast<float>(config_.tile_px);
    push.screen[3] = static_cast<float>(config_.max_lights_per_cluster);
    c.bind_compute_pipeline(cull_pipeline_);
    c.bind_descriptor_set(state.cull_set);
    c.push_constants(&push, sizeof(push));
    c.dispatch((dims.count() + 63) / 64, 1, 1);
  };
  graph.add_pass(cull);

  FramePassDesc shadow;
  shadow.name = "shadow";
  shadow.writes = {shadow_id};
  shadow.write_layouts = {rhi::ImageLayout::DepthAttachment};
  shadow.execute = [&](rhi::CommandBuffer& c) {
    const float unused_clear[4] = {0, 0, 0, 0};
    c.begin_rendering(rhi::kInvalidHandle, shadow_map_, unused_clear, 1.0f, false, true);
    c.set_viewport(0.0f, 0.0f, static_cast<float>(kShadowMapSize),
                   static_cast<float>(kShadowMapSize));
    c.set_scissor(0, 0, kShadowMapSize, kShadowMapSize);
    c.bind_pipeline(shadow_pipeline_);
    c.bind_descriptor_set(state.shadow_set);
    pass_status = draw_all(c, false);
    c.end_rendering();
  };
  graph.add_pass(shadow);

  FramePassDesc main_pass;
  main_pass.name = "main";
  main_pass.reads = {depth_id, shadow_id, counts_id, indices_id};
  main_pass.read_layouts = {rhi::ImageLayout::DepthAttachment, rhi::ImageLayout::ShaderReadOnly,
                            rhi::ImageLayout::ShaderReadOnly, rhi::ImageLayout::ShaderReadOnly};
  main_pass.read_access = {rhi::BufferAccess::FragmentRead, rhi::BufferAccess::FragmentRead,
                           rhi::BufferAccess::FragmentRead, rhi::BufferAccess::FragmentRead};
  main_pass.writes = {light_fx_active ? hdr_id : color_id};
  main_pass.write_layouts = {rhi::ImageLayout::ColorAttachment};
  main_pass.execute = [&](rhi::CommandBuffer& c) {
    c.begin_rendering(light_fx_active ? hdr_image_ : color_image, depth_image_,
                      effective_clear, 1.0f, true, false);
    c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    c.set_scissor(0, 0, width, height);
    c.bind_pipeline(light_fx_active ? pbr_hdr_pipeline_ : pbr_pipeline_);
    pass_status = draw_all(c, true);
    c.end_rendering();
  };
  graph.add_pass(main_pass);

  if (light_fx_active) {
    // Volumetrics: march height fog against prepass depth.
    // When inactive the vol target is cleared to
    // (inscatter 0, transmittance 1) so composite is exact.
    FramePassDesc vol_pass;
    vol_pass.name = "volumetrics";
    vol_pass.reads = {depth_id};
    vol_pass.read_layouts = {rhi::ImageLayout::ShaderReadOnly};
    vol_pass.read_access = {rhi::BufferAccess::FragmentRead};
    vol_pass.writes = {vol_id};
    vol_pass.write_layouts = {rhi::ImageLayout::ColorAttachment};
    vol_pass.execute = [&](rhi::CommandBuffer& c) {
      const float vol_clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
      c.begin_rendering(vol_image_, rhi::kInvalidHandle, vol_clear, 1.0f, true, false);
      c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
      c.set_scissor(0, 0, width, height);
      if (vol_active) {
        c.bind_pipeline(volumetric_pipeline_);
        c.bind_descriptor_set(vol_sets_[frame_slot]);
        c.draw(3);
      }
      c.end_rendering();
    };
    graph.add_pass(vol_pass);

    // Bloom downsample chain (compute). First pass applies
    // the threshold extract.
    if (bloom_active) {
      for (std::uint32_t i = 0; i < light_fx_mips_; ++i) {
        FramePassDesc down;
        down.name = "bloom-down-" + std::to_string(i);
        down.reads = {i == 0 ? hdr_id : bloom_ids[i - 1]};
        down.read_layouts = {rhi::ImageLayout::ShaderReadOnly};
        down.read_access = {rhi::BufferAccess::ComputeRead};
        down.writes = {bloom_ids[i]};
        down.write_layouts = {rhi::ImageLayout::General};
        down.write_access = {rhi::BufferAccess::ComputeWrite};
        down.execute = [&, i](rhi::CommandBuffer& c) {
          std::uint32_t mip_w = std::max(1u, width / 2);
          std::uint32_t mip_h = std::max(1u, height / 2);
          for (std::uint32_t k = 0; k < i; ++k) {
            mip_w = std::max(1u, mip_w / 2);
            mip_h = std::max(1u, mip_h / 2);
          }
          const float push[4] = {fx.bloom.threshold, fx.bloom.soft_knee,
                                 i == 0 ? 1.0f : 0.0f, 0.0f};
          c.bind_compute_pipeline(bloom_down_pipeline_);
          c.bind_descriptor_set(bloom_down_sets_[i]);
          c.push_constants(push, sizeof(push));
          c.dispatch((mip_w + 7) / 8, (mip_h + 7) / 8, 1);
        };
        graph.add_pass(down);
      }
      // Bloom upsample accumulate (coarsest -> finest).
      for (std::uint32_t i = light_fx_mips_; i-- > 1;) {
        FramePassDesc up;
        up.name = "bloom-up-" + std::to_string(i - 1);
        up.reads = {bloom_ids[i], bloom_ids[i - 1]};
        up.read_layouts = {rhi::ImageLayout::ShaderReadOnly, rhi::ImageLayout::General};
        up.read_access = {rhi::BufferAccess::ComputeRead, rhi::BufferAccess::ComputeRead};
        up.writes = {bloom_ids[i - 1]};
        up.write_layouts = {rhi::ImageLayout::General};
        up.write_access = {rhi::BufferAccess::ComputeWrite};
        up.execute = [&, i](rhi::CommandBuffer& c) {
          std::uint32_t mip_w = std::max(1u, width / 2);
          std::uint32_t mip_h = std::max(1u, height / 2);
          for (std::uint32_t k = 0; k + 1 < i; ++k) {
            mip_w = std::max(1u, mip_w / 2);
            mip_h = std::max(1u, mip_h / 2);
          }
          // Read-modify-write hazard: the graph emits no
          // barrier for General->General, so order the
          // downsample write before this accumulate explicitly.
          c.barrier_image(bloom_images_[i - 1], rhi::ImageLayout::General,
                          rhi::ImageLayout::General);
          c.bind_compute_pipeline(bloom_up_pipeline_);
          c.bind_descriptor_set(bloom_up_sets_[i - 1]);
          c.dispatch((mip_w + 7) / 8, (mip_h + 7) / 8, 1);
        };
        graph.add_pass(up);
      }
    }

    // Composite: HDR + volumetrics + bloom + flare ->
    // exposure/ACES/sRGB to the output target.
    FramePassDesc composite;
    composite.name = "light-fx-composite";
    composite.reads = {hdr_id, vol_id};
    composite.read_layouts = {rhi::ImageLayout::ShaderReadOnly,
                              rhi::ImageLayout::ShaderReadOnly};
    composite.read_access = {rhi::BufferAccess::FragmentRead,
                             rhi::BufferAccess::FragmentRead};
    if (bloom_active) {
      composite.reads.push_back(bloom_ids[0]);
      composite.read_layouts.push_back(rhi::ImageLayout::ShaderReadOnly);
      composite.read_access.push_back(rhi::BufferAccess::FragmentRead);
    }
    composite.writes = {color_id};
    composite.write_layouts = {rhi::ImageLayout::ColorAttachment};
    composite.execute = [&](rhi::CommandBuffer& c) {
      // Flare ghosts from the CPU reference. Occlusion is
      // 1.0 when the sun projects in front of the camera
      // (no raycast this stage; documented NOT VERIFIED).
      struct CompositePush {
        Vec4 params;
        Vec4 sun_color;
        Vec4 ghosts[6];
      };
      CompositePush push{};
      const float bloom_weight =
          bloom_active ? fx.bloom.intensity / static_cast<float>(light_fx_mips_) : 0.0f;
      push.params = {1.1f * std::exp2(applied_ev), bloom_weight,
                     encode_srgb ? 1.0f : 0.0f, fx.flare.glare_strength};
      const Vec3 sun_dir = light_fx_env_set_ ? light_fx_env_.sun_direction_to_light : dir;
      const Vec3 sun_color = light_fx_env_set_ ? light_fx_env_.sun_color
                                               : scene.directional_light.color;
      std::uint32_t ghost_count = 0;
      if (fx.flare.enabled) {
        const Vec3 far_point = camera_pos + sun_dir * (camera.far_plane * 0.9f);
        const Vec4 clip = view_proj * Vec4{far_point.x, far_point.y, far_point.z, 1.0f};
        if (clip.w > 0.0f) {
          const Vec2 sun_uv{clip.x / clip.w * 0.5f + 0.5f,
                            clip.y / clip.w * 0.5f + 0.5f};
          const auto ghosts = flare_ghosts_cpu(sun_uv, fx.flare, 1.0f);
          for (const FlareGhost& ghost : ghosts) {
            if (ghost_count >= 6) break;
            push.ghosts[ghost_count] = {ghost.position.x, ghost.position.y, ghost.scale,
                                        ghost.intensity};
            ++ghost_count;
          }
        }
      }
      push.sun_color = {sun_color.x, sun_color.y, sun_color.z,
                        static_cast<float>(ghost_count)};
      light_fx_stats_.flare_ghosts_drawn = ghost_count;
      const float unused_clear[4] = {0, 0, 0, 0};
      c.begin_rendering(color_image, rhi::kInvalidHandle, unused_clear, 1.0f, false,
                        false);
      c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
      c.set_scissor(0, 0, width, height);
      c.bind_pipeline(composite_pipeline_);
      c.bind_descriptor_set(composite_set_);
      c.push_constants(&push, sizeof(push));
      c.draw(3);
      c.end_rendering();
    };
    graph.add_pass(composite);
  }

  // Debug draw pass (WF-M6-018): after main/composite,
  // display-referred; depth-tested batches test against
  // prepass depth, overlay batches use Always.
  if (debug_draw_ != nullptr && !debug_batches.empty()) {
    FramePassDesc debug_pass;
    debug_pass.name = "debug-draw";
    debug_pass.reads = {depth_id};
    debug_pass.read_layouts = {rhi::ImageLayout::DepthAttachment};
    debug_pass.read_access = {rhi::BufferAccess::FragmentRead};
    debug_pass.writes = {color_id};
    debug_pass.write_layouts = {rhi::ImageLayout::ColorAttachment};
    debug_pass.execute = [&](rhi::CommandBuffer& c) {
      const float unused_clear[4] = {0, 0, 0, 0};
      c.begin_rendering(color_image, depth_image_, unused_clear, 1.0f, false, false);
      c.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
      c.set_scissor(0, 0, width, height);
      for (std::size_t i = 0; i < debug_batches.size(); ++i) {
        const DebugBatch& batch = debug_batches[i];
        const bool overlay = batch.depth_mode == DebugDepthMode::Overlay;
        if (!batch.line_vertices.empty()) {
          c.bind_pipeline(overlay ? debug_line_overlay_pipeline_ : debug_line_pipeline_);
          c.push_constants(&view_proj, sizeof(view_proj));
          c.bind_vertex_buffer(debug_line_buffer_, 0, debug_line_offsets[i]);
          c.draw(static_cast<std::uint32_t>(batch.line_vertices.size()));
        }
        if (!batch.tri_vertices.empty()) {
          c.bind_pipeline(overlay ? debug_tri_overlay_pipeline_ : debug_tri_pipeline_);
          c.push_constants(&view_proj, sizeof(view_proj));
          c.bind_vertex_buffer(debug_tri_buffer_, 0, debug_tri_offsets[i]);
          c.draw(static_cast<std::uint32_t>(batch.tri_vertices.size()));
        }
      }
      c.end_rendering();
    };
    graph.add_pass(debug_pass);
  }

  auto compiled = graph.compile();
  if (!compiled.ok()) return compiled.error();
  const std::size_t resource_slots =
      7 + (motion_enabled_ ? 1 : 0) + (light_fx_active ? 2 + bloom_ids.size() : 0);
  std::vector<rhi::ImageHandle> images(resource_slots, rhi::kInvalidHandle);
  std::vector<rhi::BufferHandle> buffers(resource_slots, rhi::kInvalidHandle);
  images[depth_id] = depth_image_;
  images[color_id] = color_image;
  images[shadow_id] = shadow_map_;
  if (motion_enabled_) images[motion_id] = motion_image_;
  if (light_fx_active) {
    images[hdr_id] = hdr_image_;
    images[vol_id] = vol_image_;
    for (std::uint32_t i = 0; i < bloom_ids.size(); ++i) {
      images[bloom_ids[i]] = bloom_images_[i];
    }
  }
  buffers[lights_id] = state.lights;
  buffers[counts_id] = state.counts;
  buffers[indices_id] = state.indices;
  buffers[stats_id] = state.cull_stats;
  status = graph.execute(compiled.value(), cmd, images, buffers);
  if (!status.ok()) return status;
  shadow_layout_ready_ = true;
  // Advance temporal state: this frame becomes the
  // history producer for the next render() call.
  previous_models_.assign(scene.nodes.size(), Mat4::identity());
  previous_model_valid_.assign(scene.nodes.size(), 0);
  for (const DrawItem& draw : draws) {
    if (draw.node_index < 0 ||
        static_cast<std::size_t>(draw.node_index) >= previous_models_.size()) {
      continue;
    }
    previous_models_[static_cast<std::size_t>(draw.node_index)] = draw.model;
    previous_model_valid_[static_cast<std::size_t>(draw.node_index)] = 1;
  }
  previous_view_proj_ = view_proj;
  previous_jitter_uv_ = jitter_uv;
  has_previous_frame_ = true;
  pending_camera_cut_ = false;
  history_.commit(temporal);
  ++frame_index_;
  return pass_status;
}

Result<RenderedImage> ForwardPlusRenderer::render_offscreen(rhi::Device& device, Scene& scene,
                                                            const Camera& camera,
                                                            std::uint32_t width,
                                                            std::uint32_t height) {
  Status status = ensure_offscreen(device, width, height);
  if (!status.ok()) return status.error();
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) return cmd.error();
  const float clear_color[4] = {0.08f, 0.09f, 0.11f, 1.0f};
  cmd.value()->begin();
  status = render(device, *cmd.value(), scene, camera, offscreen_color_, width, height, 0,
                  clear_color);
  if (!status.ok()) return status.error();
  cmd.value()->barrier_image(offscreen_color_, rhi::ImageLayout::ColorAttachment,
                             rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(offscreen_color_, readback_buffer_, width, height);
  cmd.value()->end();
  status = device.submit_and_wait(*cmd.value());
  if (!status.ok()) return status.error();
  RenderedImage image;
  image.width = width;
  image.height = height;
  image.rgba.resize(static_cast<std::size_t>(width) * height * 4);
  status = device.read_buffer(readback_buffer_, 0, image.rgba.data(), image.rgba.size());
  if (!status.ok()) return status.error();
  if (is_bgra_format(color_format_)) {
    for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
      std::swap(image.rgba[i], image.rgba[i + 2]);
    }
  }
  // Refresh stats from the completed submission.
  auto assignment = read_cluster_assignment(device);
  if (!assignment.ok()) return assignment.error();
  return image;
}

Result<ForwardPlusRenderer::FrameOutputs> ForwardPlusRenderer::render_frame(
    rhi::Device& device, Scene& scene, const Camera& camera, std::uint32_t width,
    std::uint32_t height) {
  Status status = ensure_offscreen(device, width, height);
  if (!status.ok()) return status.error();
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) return cmd.error();
  const float clear_color[4] = {0.08f, 0.09f, 0.11f, 1.0f};
  cmd.value()->begin();
  status = render(device, *cmd.value(), scene, camera, offscreen_color_, width, height, 0,
                  clear_color);
  if (!status.ok()) return status.error();
  cmd.value()->barrier_image(offscreen_color_, rhi::ImageLayout::ColorAttachment,
                             rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(offscreen_color_, readback_buffer_, width, height);
  if (motion_enabled_) {
    cmd.value()->barrier_image(motion_image_, rhi::ImageLayout::ColorAttachment,
                               rhi::ImageLayout::TransferSrc);
    cmd.value()->copy_image_to_buffer(motion_image_, motion_readback_, width, height);
  }
  const bool meter_hdr = light_fx_.enabled &&
                         light_fx_.exposure_mode == ExposureMode::Auto &&
                         hdr_image_ != rhi::kInvalidHandle;
  if (meter_hdr) {
    cmd.value()->barrier_image(hdr_image_, rhi::ImageLayout::ShaderReadOnly,
                               rhi::ImageLayout::TransferSrc);
    cmd.value()->copy_image_to_buffer(hdr_image_, hdr_readback_, width, height);
  }
  cmd.value()->end();
  status = device.submit_and_wait(*cmd.value());
  if (!status.ok()) return status.error();

  FrameOutputs outputs;
  outputs.temporal = last_temporal_;
  outputs.reset_reason = last_reset_;
  outputs.color.width = width;
  outputs.color.height = height;
  outputs.color.rgba.resize(static_cast<std::size_t>(width) * height * 4);
  status = device.read_buffer(readback_buffer_, 0, outputs.color.rgba.data(),
                              outputs.color.rgba.size());
  if (!status.ok()) return status.error();
  if (is_bgra_format(color_format_)) {
    for (std::size_t i = 0; i + 3 < outputs.color.rgba.size(); i += 4) {
      std::swap(outputs.color.rgba[i], outputs.color.rgba[i + 2]);
    }
  }
  if (motion_enabled_) {
    std::vector<float> raw(static_cast<std::size_t>(width) * height * 2);
    status = device.read_buffer(motion_readback_, 0, raw.data(), raw.size() * sizeof(float));
    if (!status.ok()) return status.error();
    outputs.motion.width = width;
    outputs.motion.height = height;
    outputs.motion.pixels.resize(static_cast<std::size_t>(width) * height);
    for (std::size_t i = 0; i < outputs.motion.pixels.size(); ++i) {
      const float dx = raw[i * 2];
      const float dy = raw[i * 2 + 1];
      MotionVector& pixel = outputs.motion.pixels[i];
      if (std::isfinite(dx) && std::isfinite(dy) && std::fabs(dx) < 1.0e29f &&
          std::fabs(dy) < 1.0e29f) {
        pixel.dx_uv = dx;
        pixel.dy_uv = dy;
        pixel.valid = true;
      }
    }
  }
  if (meter_hdr) {
    // CPU metering from the HDR readback (stage-5 auto
    // exposure path; GPU histogram metering deferred).
    std::vector<std::uint16_t> halfs(static_cast<std::size_t>(width) * height * 4);
    status = device.read_buffer(hdr_readback_, 0, halfs.data(),
                                halfs.size() * sizeof(std::uint16_t));
    if (!status.ok()) return status.error();
    auto half_to_float = [](std::uint16_t h) {
      const std::uint32_t sign = (h >> 15) & 1u;
      const std::uint32_t exp = (h >> 10) & 0x1fu;
      const std::uint32_t frac = h & 0x3ffu;
      float value;
      if (exp == 0) {
        value = std::ldexp(static_cast<float>(frac) / 1024.0f, -14);
      } else if (exp == 31) {
        value = frac == 0 ? std::numeric_limits<float>::infinity()
                          : std::numeric_limits<float>::quiet_NaN();
      } else {
        value = std::ldexp(1.0f + static_cast<float>(frac) / 1024.0f,
                           static_cast<int>(exp) - 15);
      }
      return sign ? -value : value;
    };
    std::vector<float> luminances;
    luminances.reserve(static_cast<std::size_t>(width) * height / 16);
    for (std::size_t i = 0; i + 3 < halfs.size(); i += 4 * 16) {
      const float r = half_to_float(halfs[i]);
      const float g = half_to_float(halfs[i + 1]);
      const float b = half_to_float(halfs[i + 2]);
      luminances.push_back(0.2126f * r + 0.7152f * g + 0.0722f * b);
    }
    metered_ev_ = meter_exposure_ev(luminances, light_fx_.auto_key, light_fx_.auto_ev_min,
                                    light_fx_.auto_ev_max);
    metered_ev_valid_ = true;
  }
  auto assignment = read_cluster_assignment(device);
  if (!assignment.ok()) return assignment.error();
  return outputs;
}

Result<ClusterAssignment> ForwardPlusRenderer::read_cluster_assignment(rhi::Device& device) {
  SlotState& state = slots_[last_slot_];
  if (state.counts == rhi::kInvalidHandle) {
    return make_error(ErrorCode::InvalidArgument,
                      "read_cluster_assignment before any render");
  }
  ClusterAssignment out;
  out.dims = last_dims_;
  out.max_per_cluster = config_.max_lights_per_cluster;
  out.light_count = last_light_count_;
  out.dropped_lights = last_dropped_;
  out.counts.assign(out.dims.count(), 0);
  out.indices.assign(static_cast<std::size_t>(out.dims.count()) * out.max_per_cluster, 0);
  Status status = device.read_buffer(state.counts, 0, out.counts.data(),
                                     out.counts.size() * sizeof(std::uint32_t));
  if (!status.ok()) return status.error();
  status = device.read_buffer(state.indices, 0, out.indices.data(),
                              out.indices.size() * sizeof(std::uint32_t));
  if (!status.ok()) return status.error();
  std::uint32_t gpu_stats[4] = {0, 0, 0, 0};
  status = device.read_buffer(state.cull_stats, 0, gpu_stats, sizeof(gpu_stats));
  if (!status.ok()) return status.error();
  out.total_assignments = gpu_stats[0];
  out.cluster_overflow = gpu_stats[1];

  std::vector<bool> seen(out.light_count, false);
  std::uint32_t max_per = 0;
  for (std::uint32_t cluster = 0; cluster < out.dims.count(); ++cluster) {
    max_per = std::max(max_per, out.counts[cluster]);
    for (std::uint32_t i = 0; i < out.counts[cluster]; ++i) {
      const std::uint32_t light =
          out.indices[static_cast<std::size_t>(cluster) * out.max_per_cluster + i];
      if (light < out.light_count) seen[light] = true;
    }
  }
  std::uint32_t culled = 0;
  for (bool s : seen) {
    if (!s) ++culled;
  }
  stats_.cluster_count = out.dims.count();
  stats_.total_assignments = out.total_assignments;
  stats_.max_per_cluster = max_per;
  stats_.avg_per_cluster =
      out.dims.count() > 0
          ? static_cast<double>(out.total_assignments) / static_cast<double>(out.dims.count())
          : 0.0;
  stats_.cluster_overflow = out.cluster_overflow;
  stats_.dropped_lights = out.dropped_lights;
  stats_.light_count = out.light_count;
  stats_.culled_lights = culled;
  return out;
}

}  // namespace wf::render
