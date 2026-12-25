#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/rhi/rhi.h"

namespace wf::runtime {

// Authored sRGB color for game UI drawing.
struct UiColor {
  float r = 1.0f;
  float g = 1.0f;
  float b = 1.0f;
  float a = 1.0f;
};

// Native game UI renderer over the RHI: solid quads, textured quads
// and bitmap-font text, composited in the UI layer only (never into
// the world render target). Shares the ui shader pair with the
// editor but has its own draw list and no editor/ImGui dependency,
// so Shipping game builds contain no editor UI code.
class UiRenderer {
 public:
  Status init(rhi::Device& device, rhi::Format color_format);
  void shutdown(rhi::Device& device);

  // Starts a UI frame for a target of the given size (pixel coords,
  // origin top-left, y down).
  void begin_frame(std::uint32_t width, std::uint32_t height);

  void rect(float x, float y, float w, float h, UiColor color);
  void textured_rect(float x, float y, float w, float h, rhi::ImageHandle image, float u0,
                     float v0, float u1, float v1, UiColor tint, bool nearest = false);
  // Draws text with the built-in bitmap font; scale 1 = 6x8 px cells.
  void text(float x, float y, const std::string& text, float scale, UiColor color);
  float text_width(const std::string& text, float scale) const;
  float line_height(float scale) const { return 8.0f * scale; }

  // Records the accumulated UI draws into `cmd`. The caller must
  // have begun rendering on the target image.
  Status flush(rhi::Device& device, rhi::CommandBuffer& cmd);

 private:
  struct Vertex {
    float x, y, u, v;
    float r, g, b, a;
  };
  struct Batch {
    rhi::ImageHandle image = rhi::kInvalidHandle;
    bool nearest = false;
    std::uint32_t index_offset = 0;
    std::uint32_t index_count = 0;
  };
  struct SlotBuffers {
    rhi::BufferHandle vertex_buffer = rhi::kInvalidHandle;
    rhi::BufferHandle index_buffer = rhi::kInvalidHandle;
    std::uint64_t vertex_capacity = 0;
    std::uint64_t index_capacity = 0;
  };

  void push_quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1,
                 UiColor color, rhi::ImageHandle image, bool nearest);
  Result<rhi::DescriptorSetHandle> descriptor_for(rhi::Device& device, rhi::ImageHandle image,
                                                  bool nearest);
  Status ensure_buffers(rhi::Device& device, SlotBuffers& slot, std::uint64_t vertex_bytes,
                        std::uint64_t index_bytes);

  rhi::Format color_format_ = rhi::Format::R8G8B8A8_UNORM;
  rhi::ShaderModuleHandle vertex_shader_ = rhi::kInvalidHandle;
  rhi::ShaderModuleHandle fragment_shader_ = rhi::kInvalidHandle;
  rhi::PipelineHandle pipeline_ = rhi::kInvalidHandle;
  rhi::SamplerHandle sampler_linear_ = rhi::kInvalidHandle;
  rhi::SamplerHandle sampler_nearest_ = rhi::kInvalidHandle;
  rhi::ImageHandle white_texture_ = rhi::kInvalidHandle;
  rhi::ImageHandle font_texture_ = rhi::kInvalidHandle;
  std::map<std::pair<rhi::ImageHandle, bool>, rhi::DescriptorSetHandle> descriptor_cache_;
  SlotBuffers slots_[2];
  int slot_index_ = 0;

  std::uint32_t frame_width_ = 0;
  std::uint32_t frame_height_ = 0;
  std::vector<Vertex> vertices_;
  std::vector<std::uint32_t> indices_;
  std::vector<Batch> batches_;
};

}  // namespace wf::runtime
