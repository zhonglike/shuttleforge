#pragma once

#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace wf {

struct RenderedImage {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> rgba;  // row-major, top row first

  const std::uint8_t* pixel(std::uint32_t x, std::uint32_t y) const {
    return &rgba[(static_cast<std::size_t>(y) * width + x) * 4];
  }
};

// Forward PBR renderer: shadow pass + main pass over the RHI.
// Two frame slots keep uniform/descriptor state safe with frames in flight.
class Renderer {
 public:
  static constexpr std::uint32_t kFrameSlots = 2;
  static constexpr std::uint32_t kShadowMapSize = 1024;

  Status init(rhi::Device& device, rhi::Format color_format);
  void shutdown(rhi::Device& device);

  // Renders the scene into `color_image` (caller barriers it to
  // ColorAttachment before and to PresentSrc/TransferSrc after, or use
  // render_offscreen). Depth is managed internally per size.
  Status render(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene, const Camera& camera,
                rhi::ImageHandle color_image, std::uint32_t width, std::uint32_t height,
                std::uint32_t frame_slot, const float clear_color[4]);

  Result<RenderedImage> render_offscreen(rhi::Device& device, Scene& scene, const Camera& camera,
                                         std::uint32_t width, std::uint32_t height);

  rhi::PipelineHandle pbr_pipeline() const { return pbr_pipeline_; }
  rhi::ImageHandle shadow_map() const { return shadow_map_; }

 private:
  Status prepare_material(rhi::Device& device, Material& material, std::uint32_t frame_slot);
  Status ensure_depth(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Status ensure_offscreen(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Status upload_texture(rhi::Device& device, const std::uint8_t pixel[4], rhi::Format format,
                        rhi::ImageHandle& out);

  rhi::Format color_format_ = rhi::Format::R8G8B8A8_SRGB;
  rhi::ShaderModuleHandle pbr_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle pbr_fs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle shadow_vs_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle shadow_fs_ = rhi::kInvalidHandle;
  rhi::PipelineHandle pbr_pipeline_ = rhi::kInvalidHandle;
  rhi::PipelineHandle shadow_pipeline_ = rhi::kInvalidHandle;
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
  rhi::BufferHandle frame_uniforms_[kFrameSlots] = {rhi::kInvalidHandle, rhi::kInvalidHandle};
  rhi::DescriptorSetHandle shadow_sets_[kFrameSlots] = {rhi::kInvalidHandle, rhi::kInvalidHandle};
  rhi::ImageHandle white_texture_ = rhi::kInvalidHandle;
  rhi::ImageHandle flat_normal_texture_ = rhi::kInvalidHandle;
  rhi::ImageHandle black_texture_ = rhi::kInvalidHandle;
  bool shadow_layout_ready_ = false;
};

// Uploads RGBA8 pixels into a sampled RHI image (staging copy + barriers).
// With generate_mips (default), a full CPU mip chain is built and uploaded
// (ADR-0010); 1x1 images naturally get a single level. Normal maps
// (normal_map=true) use vector-averaged, renormalized mips (TD-M2-01A).
Result<rhi::ImageHandle> upload_image(rhi::Device& device, const std::uint8_t* rgba,
                                      std::uint32_t width, std::uint32_t height,
                                      rhi::Format format, bool generate_mips = true,
                                      bool normal_map = false);

}  // namespace wf
