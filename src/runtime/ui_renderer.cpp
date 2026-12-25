#include "weftforge/runtime/ui_renderer.h"

#include <algorithm>
#include <cstring>

#include "weftforge/render/renderer.h"
#include "weftforge/runtime/ui_font.h"
#include "weftforge/shaders_embedded.h"

namespace wf::runtime {
namespace {

struct UiPushConstants {
  float scale[2];
  float translate[2];
  float srgb_to_linear;
  float pad;
};
static_assert(sizeof(UiPushConstants) == 24, "UI push constants must be 24 bytes");

bool is_srgb_format(rhi::Format format) {
  return format == rhi::Format::R8G8B8A8_SRGB || format == rhi::Format::B8G8R8A8_SRGB;
}

std::uint64_t grow_capacity(std::uint64_t current, std::uint64_t needed) {
  std::uint64_t capacity = current == 0 ? 65536 : current;
  while (capacity < needed) capacity *= 2;
  return capacity;
}

}  // namespace

Status UiRenderer::init(rhi::Device& device, rhi::Format color_format) {
  color_format_ = color_format;
  auto vertex_shader = device.create_shader_module(shaders::kShader_ui_vert.words,
                                                   shaders::kShader_ui_vert.word_count);
  if (!vertex_shader.ok()) return vertex_shader.error();
  vertex_shader_ = vertex_shader.value();
  auto fragment_shader = device.create_shader_module(shaders::kShader_ui_frag.words,
                                                     shaders::kShader_ui_frag.word_count);
  if (!fragment_shader.ok()) return fragment_shader.error();
  fragment_shader_ = fragment_shader.value();

  rhi::PipelineDesc desc;
  desc.vertex_shader = vertex_shader_;
  desc.fragment_shader = fragment_shader_;
  rhi::VertexBinding binding;
  binding.stride = sizeof(Vertex);
  binding.attributes = {
      {0, rhi::Format::R32G32_SFLOAT, offsetof(Vertex, x)},
      {1, rhi::Format::R32G32_SFLOAT, offsetof(Vertex, u)},
      {2, rhi::Format::R32G32B32A32_SFLOAT, offsetof(Vertex, r)},
  };
  desc.vertex_bindings = {binding};
  desc.descriptors = {{0, rhi::DescriptorType::CombinedImageSampler, rhi::kStageFragment}};
  desc.color_format = color_format;
  desc.depth_format = rhi::Format::Undefined;
  desc.depth_test = false;
  desc.depth_write = false;
  desc.cull_mode = rhi::CullMode::None;
  desc.alpha_blend = true;
  desc.push_constant_size = sizeof(UiPushConstants);
  desc.push_constant_stages = rhi::kStageVertex | rhi::kStageFragment;
  auto pipeline = device.create_pipeline(desc);
  if (!pipeline.ok()) return pipeline.error();
  pipeline_ = pipeline.value();

  for (auto* out : {&sampler_linear_, &sampler_nearest_}) {
    rhi::SamplerDesc sampler_desc;
    const bool nearest = out == &sampler_nearest_;
    sampler_desc.mag_filter = nearest ? rhi::Filter::Nearest : rhi::Filter::Linear;
    sampler_desc.min_filter = nearest ? rhi::Filter::Nearest : rhi::Filter::Linear;
    sampler_desc.address_u = rhi::AddressMode::ClampToEdge;
    sampler_desc.address_v = rhi::AddressMode::ClampToEdge;
    auto sampler = device.create_sampler(sampler_desc);
    if (!sampler.ok()) return sampler.error();
    *out = sampler.value();
  }

  const std::uint8_t white[4] = {255, 255, 255, 255};
  auto white_image = upload_image(device, white, 1, 1, rhi::Format::R8G8B8A8_UNORM, false);
  if (!white_image.ok()) return white_image.error();
  white_texture_ = white_image.value();

  const FontAtlas atlas = build_font_atlas();
  auto font_image =
      upload_image(device, atlas.rgba.data(), atlas.width, atlas.height,
                   rhi::Format::R8G8B8A8_UNORM, false);
  if (!font_image.ok()) return font_image.error();
  font_texture_ = font_image.value();
  return ok_status();
}

void UiRenderer::shutdown(rhi::Device& device) {
  device.wait_idle();
  for (auto& [key, set] : descriptor_cache_) {
    device.destroy_descriptor_set(set);
  }
  descriptor_cache_.clear();
  for (SlotBuffers& slot : slots_) {
    device.destroy_buffer(slot.vertex_buffer);
    device.destroy_buffer(slot.index_buffer);
    slot = SlotBuffers{};
  }
  device.destroy_image(font_texture_);
  device.destroy_image(white_texture_);
  device.destroy_sampler(sampler_linear_);
  device.destroy_sampler(sampler_nearest_);
  device.destroy_pipeline(pipeline_);
  device.destroy_shader_module(vertex_shader_);
  device.destroy_shader_module(fragment_shader_);
  font_texture_ = white_texture_ = rhi::kInvalidHandle;
  sampler_linear_ = sampler_nearest_ = rhi::kInvalidHandle;
  pipeline_ = rhi::kInvalidHandle;
  vertex_shader_ = fragment_shader_ = rhi::kInvalidHandle;
}

void UiRenderer::begin_frame(std::uint32_t width, std::uint32_t height) {
  frame_width_ = width;
  frame_height_ = height;
  vertices_.clear();
  indices_.clear();
  batches_.clear();
}

void UiRenderer::push_quad(float x, float y, float w, float h, float u0, float v0, float u1,
                           float v1, UiColor color, rhi::ImageHandle image, bool nearest) {
  const std::uint32_t base = static_cast<std::uint32_t>(vertices_.size());
  vertices_.push_back({x, y, u0, v0, color.r, color.g, color.b, color.a});
  vertices_.push_back({x + w, y, u1, v0, color.r, color.g, color.b, color.a});
  vertices_.push_back({x + w, y + h, u1, v1, color.r, color.g, color.b, color.a});
  vertices_.push_back({x, y + h, u0, v1, color.r, color.g, color.b, color.a});
  const std::uint32_t index_offset = static_cast<std::uint32_t>(indices_.size());
  indices_.insert(indices_.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
  if (!batches_.empty() && batches_.back().image == image && batches_.back().nearest == nearest &&
      batches_.back().index_offset + batches_.back().index_count == index_offset) {
    batches_.back().index_count += 6;
  } else {
    batches_.push_back({image, nearest, index_offset, 6});
  }
}

void UiRenderer::rect(float x, float y, float w, float h, UiColor color) {
  push_quad(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color, white_texture_, false);
}

void UiRenderer::textured_rect(float x, float y, float w, float h, rhi::ImageHandle image,
                               float u0, float v0, float u1, float v1, UiColor tint, bool nearest) {
  push_quad(x, y, w, h, u0, v0, u1, v1, tint, image, nearest);
}

float UiRenderer::text_width(const std::string& text, float scale) const {
  return static_cast<float>(text.size()) * static_cast<float>(kFontCellWidth) * scale;
}

void UiRenderer::text(float x, float y, const std::string& text, float scale, UiColor color) {
  const float cell_w = static_cast<float>(kFontCellWidth) * scale;
  const float cell_h = static_cast<float>(kFontCellHeight) * scale;
  float cursor = x;
  for (char c : text) {
    if (c != ' ') {
      const GlyphUv uv = glyph_uv(c);
      push_quad(cursor, y, cell_w, cell_h, uv.u0, uv.v0, uv.u1, uv.v1, color, font_texture_, true);
    }
    cursor += cell_w;
  }
}

Result<rhi::DescriptorSetHandle> UiRenderer::descriptor_for(rhi::Device& device,
                                                            rhi::ImageHandle image, bool nearest) {
  const auto key = std::make_pair(image, nearest);
  const auto it = descriptor_cache_.find(key);
  if (it != descriptor_cache_.end()) return it->second;
  auto set = device.create_descriptor_set(pipeline_);
  if (!set.ok()) return set.error();
  rhi::DescriptorWrite write;
  write.binding = 0;
  write.image = image;
  write.sampler = nearest ? sampler_nearest_ : sampler_linear_;
  auto status = device.update_descriptor_set(set.value(), {write});
  if (!status.ok()) return status.error();
  descriptor_cache_[key] = set.value();
  return set.value();
}

Status UiRenderer::ensure_buffers(rhi::Device& device, SlotBuffers& slot,
                                  std::uint64_t vertex_bytes, std::uint64_t index_bytes) {
  if (vertex_bytes > slot.vertex_capacity || index_bytes > slot.index_capacity) {
    device.wait_idle();  // growth is rare; never free in-flight buffers
  }
  if (vertex_bytes > slot.vertex_capacity) {
    device.destroy_buffer(slot.vertex_buffer);
    slot.vertex_capacity = grow_capacity(slot.vertex_capacity, vertex_bytes);
    rhi::BufferDesc desc;
    desc.size = slot.vertex_capacity;
    desc.usage = rhi::BufferUsage::Vertex | rhi::BufferUsage::TransferDst;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) return buffer.error();
    slot.vertex_buffer = buffer.value();
  }
  if (index_bytes > slot.index_capacity) {
    device.destroy_buffer(slot.index_buffer);
    slot.index_capacity = grow_capacity(slot.index_capacity, index_bytes);
    rhi::BufferDesc desc;
    desc.size = slot.index_capacity;
    desc.usage = rhi::BufferUsage::Index | rhi::BufferUsage::TransferDst;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) return buffer.error();
    slot.index_buffer = buffer.value();
  }
  return ok_status();
}

Status UiRenderer::flush(rhi::Device& device, rhi::CommandBuffer& cmd) {
  if (indices_.empty()) return ok_status();
  SlotBuffers& slot = slots_[slot_index_];
  slot_index_ = 1 - slot_index_;
  const std::uint64_t vertex_bytes = vertices_.size() * sizeof(Vertex);
  const std::uint64_t index_bytes = indices_.size() * sizeof(std::uint32_t);
  auto status = ensure_buffers(device, slot, vertex_bytes, index_bytes);
  if (!status.ok()) return status;
  status = device.write_buffer(slot.vertex_buffer, 0, vertices_.data(),
                               static_cast<std::size_t>(vertex_bytes));
  if (!status.ok()) return status;
  status = device.write_buffer(slot.index_buffer, 0, indices_.data(),
                               static_cast<std::size_t>(index_bytes));
  if (!status.ok()) return status;

  UiPushConstants push{};
  // Vulkan framebuffer convention (matches the editor UI path):
  // pixel (0,0) top-left maps to NDC (-1,-1).
  push.scale[0] = 2.0f / static_cast<float>(frame_width_);
  push.scale[1] = 2.0f / static_cast<float>(frame_height_);
  push.translate[0] = -1.0f;
  push.translate[1] = -1.0f;
  push.srgb_to_linear = is_srgb_format(color_format_) ? 1.0f : 0.0f;

  cmd.set_viewport(0.0f, 0.0f, static_cast<float>(frame_width_),
                   static_cast<float>(frame_height_));
  cmd.bind_pipeline(pipeline_);
  cmd.push_constants(&push, sizeof(push));
  cmd.bind_vertex_buffer(slot.vertex_buffer);
  cmd.bind_index_buffer(slot.index_buffer, true);
  for (const Batch& batch : batches_) {
    auto set = descriptor_for(device, batch.image, batch.nearest);
    if (!set.ok()) return set.error();
    cmd.bind_descriptor_set(set.value());
    cmd.draw_indexed(batch.index_count, batch.index_offset);
  }
  return ok_status();
}

}  // namespace wf::runtime
