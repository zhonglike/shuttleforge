#pragma once

// WEFTFORGE editor UI: ImDrawData renderer over the engine RHI.
//
// One pipeline (textured, alpha-blended, scissored), per-frame-slot
// dynamic vertex/index buffers, and a descriptor-set cache keyed by
// texture image (font atlas, viewport image, thumbnails). Colors are
// authored in sRGB; when the target is an SRGB format the shader decodes
// to linear so hardware encoding round-trips (docs/COLOR_MANAGEMENT.md).

#include <cstdint>
#include <map>

#include "weftforge/core/result.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"

struct ImDrawData;

namespace wf::editor {

class UiRenderer {
 public:
  static constexpr std::uint32_t kFrameSlots = 2;

  Status init(rhi::Device& device, rhi::Format color_format);
  void shutdown(rhi::Device& device);

  // Uploads the ImGui font atlas and returns its image handle (to pass
  // to UiContext::set_font_texture_id).
  Result<rhi::ImageHandle> upload_font_texture(rhi::Device& device, const std::uint8_t* rgba,
                                               std::uint32_t width, std::uint32_t height);
  // Re-upload after a font atlas rebuild (DPI change): destroys
  // the previous font texture and its descriptor cache entry.
  Result<rhi::ImageHandle> replace_font_texture(rhi::Device& device, const std::uint8_t* rgba,
                                                std::uint32_t width, std::uint32_t height);

  // Renders draw data into `target` (must match the init format). When
  // clear_color is non-null the target is cleared first; otherwise UI is
  // composited over existing contents.
  Status render(rhi::Device& device, rhi::CommandBuffer& cmd, ImDrawData* draw_data,
                rhi::ImageHandle target, std::uint32_t width, std::uint32_t height,
                std::uint32_t frame_slot, const float* clear_color);

  // Renders draw data to an offscreen image and reads it back (screenshots
  // and pixel tests). Uses the init format; BGRA targets are swizzled.
  Result<RenderedImage> render_offscreen(rhi::Device& device, ImDrawData* draw_data,
                                         std::uint32_t width, std::uint32_t height,
                                         const float clear_color[4]);

  // Drops cached descriptor sets for a texture about to be destroyed.
  void forget_texture(rhi::Device& device, rhi::ImageHandle image);

 private:
  struct SlotBuffers {
    rhi::BufferHandle vertex_buffer = rhi::kInvalidHandle;
    rhi::BufferHandle index_buffer = rhi::kInvalidHandle;
    std::uint64_t vertex_capacity = 0;
    std::uint64_t index_capacity = 0;
  };

  Result<rhi::DescriptorSetHandle> descriptor_for(rhi::Device& device, rhi::ImageHandle image);
  Status ensure_buffers(rhi::Device& device, std::uint32_t slot, std::uint64_t vertex_bytes,
                        std::uint64_t index_bytes);

  rhi::Format color_format_ = rhi::Format::R8G8B8A8_UNORM;
  rhi::ShaderModuleHandle vertex_shader_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle fragment_shader_ = rhi::kInvalidHandle;
  rhi::PipelineHandle pipeline_ = rhi::kInvalidHandle;
  rhi::SamplerHandle sampler_ = rhi::kInvalidHandle;
  rhi::ImageHandle font_texture_ = rhi::kInvalidHandle;
  SlotBuffers slots_[kFrameSlots];
  std::map<rhi::ImageHandle, rhi::DescriptorSetHandle> descriptor_cache_;
  rhi::ImageHandle offscreen_target_ = rhi::kInvalidHandle;
  rhi::BufferHandle readback_buffer_ = rhi::kInvalidHandle;
  std::uint32_t offscreen_width_ = 0;
  std::uint32_t offscreen_height_ = 0;
};

}  // namespace wf::editor
