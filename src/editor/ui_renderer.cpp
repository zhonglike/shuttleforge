#include "weftforge/editor/ui_renderer.h"

#include <algorithm>
#include <cstring>

#include "imgui.h"
#include "weftforge/build_info.h"
#include "weftforge/render/color.h"
#include "weftforge/shaders_embedded.h"

namespace wf::editor {
namespace {

struct UiPushConstants {
  float scale[2];
  float translate[2];
  float srgb_to_linear;
  float pad;
};
static_assert(sizeof(UiPushConstants) == 24, "UI push constants must be 24 bytes");

bool is_bgra_format(rhi::Format format) {
  return format == rhi::Format::B8G8R8A8_UNORM || format == rhi::Format::B8G8R8A8_SRGB;
}

std::uint64_t grow_capacity(std::uint64_t current, std::uint64_t needed) {
  std::uint64_t capacity = current == 0 ? 65536 : current;
  while (capacity < needed) {
    capacity *= 2;
  }
  return capacity;
}

}  // namespace

Status UiRenderer::init(rhi::Device& device, rhi::Format color_format) {
  color_format_ = color_format;
  auto vertex_shader = device.create_shader_module(shaders::kShader_ui_vert.words,
                                                   shaders::kShader_ui_vert.word_count);
  if (!vertex_shader.ok()) {
    return vertex_shader.error();
  }
  vertex_shader_ = vertex_shader.value();
  auto fragment_shader = device.create_shader_module(shaders::kShader_ui_frag.words,
                                                     shaders::kShader_ui_frag.word_count);
  if (!fragment_shader.ok()) {
    return fragment_shader.error();
  }
  fragment_shader_ = fragment_shader.value();

  rhi::PipelineDesc desc;
  desc.vertex_shader = vertex_shader_;
  desc.fragment_shader = fragment_shader_;
  rhi::VertexBinding binding;
  binding.stride = sizeof(ImDrawVert);
  binding.attributes = {
      {0, rhi::Format::R32G32_SFLOAT, offsetof(ImDrawVert, pos)},
      {1, rhi::Format::R32G32_SFLOAT, offsetof(ImDrawVert, uv)},
      {2, rhi::Format::R8G8B8A8_UNORM, offsetof(ImDrawVert, col)},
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
  if (!pipeline.ok()) {
    return pipeline.error();
  }
  pipeline_ = pipeline.value();

  rhi::SamplerDesc sampler_desc;
  sampler_desc.mag_filter = rhi::Filter::Linear;
  sampler_desc.min_filter = rhi::Filter::Linear;
  sampler_desc.address_u = rhi::AddressMode::ClampToEdge;
  sampler_desc.address_v = rhi::AddressMode::ClampToEdge;
  auto sampler = device.create_sampler(sampler_desc);
  if (!sampler.ok()) {
    return sampler.error();
  }
  sampler_ = sampler.value();
  return ok_status();
}

void UiRenderer::shutdown(rhi::Device& device) {
  device.wait_idle();
  for (auto& [image, set] : descriptor_cache_) {
    device.destroy_descriptor_set(set);
  }
  descriptor_cache_.clear();
  for (SlotBuffers& slot : slots_) {
    device.destroy_buffer(slot.vertex_buffer);
    device.destroy_buffer(slot.index_buffer);
    slot = SlotBuffers{};
  }
  device.destroy_image(font_texture_);
  device.destroy_image(offscreen_target_);
  device.destroy_buffer(readback_buffer_);
  device.destroy_sampler(sampler_);
  device.destroy_pipeline(pipeline_);
  device.destroy_shader_module(vertex_shader_);
  device.destroy_shader_module(fragment_shader_);
  font_texture_ = rhi::kInvalidHandle;
  offscreen_target_ = rhi::kInvalidHandle;
  readback_buffer_ = rhi::kInvalidHandle;
  sampler_ = rhi::kInvalidHandle;
  pipeline_ = rhi::kInvalidHandle;
  vertex_shader_ = rhi::kInvalidHandle;
  fragment_shader_ = rhi::kInvalidHandle;
}

Result<rhi::ImageHandle> UiRenderer::upload_font_texture(rhi::Device& device,
                                                         const std::uint8_t* rgba,
                                                         std::uint32_t width, std::uint32_t height) {
  auto image = upload_image(device, rgba, width, height, rhi::Format::R8G8B8A8_UNORM);
  if (!image.ok()) {
    return image.error();
  }
  font_texture_ = image.value();
  return font_texture_;
}

Result<rhi::ImageHandle> UiRenderer::replace_font_texture(rhi::Device& device,
                                                          const std::uint8_t* rgba,
                                                          std::uint32_t width,
                                                          std::uint32_t height) {
  auto image = upload_image(device, rgba, width, height, rhi::Format::R8G8B8A8_UNORM);
  if (!image.ok()) {
    return image.error();
  }
  if (font_texture_ != rhi::kInvalidHandle) {
    forget_texture(device, font_texture_);
    device.destroy_image(font_texture_);
  }
  font_texture_ = image.value();
  return font_texture_;
}

Result<rhi::DescriptorSetHandle> UiRenderer::descriptor_for(rhi::Device& device,
                                                             rhi::ImageHandle image) {
  const auto it = descriptor_cache_.find(image);
  if (it != descriptor_cache_.end()) {
    return it->second;
  }
  auto set = device.create_descriptor_set(pipeline_);
  if (!set.ok()) {
    return set.error();
  }
  rhi::DescriptorWrite write;
  write.binding = 0;
  write.image = image;
  write.sampler = sampler_;
  if (Status status = device.update_descriptor_set(set.value(), {write}); !status.ok()) {
    device.destroy_descriptor_set(set.value());
    return status.error();
  }
  descriptor_cache_[image] = set.value();
  return set.value();
}

void UiRenderer::forget_texture(rhi::Device& device, rhi::ImageHandle image) {
  const auto it = descriptor_cache_.find(image);
  if (it != descriptor_cache_.end()) {
    device.destroy_descriptor_set(it->second);
    descriptor_cache_.erase(it);
  }
}

Status UiRenderer::ensure_buffers(rhi::Device& device, std::uint32_t slot,
                                  std::uint64_t vertex_bytes, std::uint64_t index_bytes) {
  SlotBuffers& buffers = slots_[slot];
  if (vertex_bytes > buffers.vertex_capacity) {
    const std::uint64_t capacity = grow_capacity(buffers.vertex_capacity, vertex_bytes);
    rhi::BufferDesc desc;
    desc.size = capacity;
    desc.usage = rhi::BufferUsage::Vertex;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) {
      return buffer.error();
    }
    device.destroy_buffer(buffers.vertex_buffer);
    buffers.vertex_buffer = buffer.value();
    buffers.vertex_capacity = capacity;
  }
  if (index_bytes > buffers.index_capacity) {
    const std::uint64_t capacity = grow_capacity(buffers.index_capacity, index_bytes);
    rhi::BufferDesc desc;
    desc.size = capacity;
    desc.usage = rhi::BufferUsage::Index;
    desc.host_visible = true;
    auto buffer = device.create_buffer(desc);
    if (!buffer.ok()) {
      return buffer.error();
    }
    device.destroy_buffer(buffers.index_buffer);
    buffers.index_buffer = buffer.value();
    buffers.index_capacity = capacity;
  }
  return ok_status();
}

Status UiRenderer::render(rhi::Device& device, rhi::CommandBuffer& cmd, ImDrawData* draw_data,
                          rhi::ImageHandle target, std::uint32_t width, std::uint32_t height,
                          std::uint32_t frame_slot, const float* clear_color) {
  if (draw_data == nullptr || frame_slot >= kFrameSlots) {
    return make_error(ErrorCode::InvalidArgument, "ui render: bad draw data or frame slot");
  }
  if (device.image_format(target) != color_format_) {
    return make_error(ErrorCode::InvalidArgument,
                      "ui render: target format does not match pipeline format");
  }
  std::uint64_t vertex_bytes = 0;
  std::uint64_t index_bytes = 0;
  for (int i = 0; i < draw_data->CmdListsCount; ++i) {
    const ImDrawList* list = draw_data->CmdLists[i];
    vertex_bytes += static_cast<std::uint64_t>(list->VtxBuffer.Size) * sizeof(ImDrawVert);
    index_bytes += static_cast<std::uint64_t>(list->IdxBuffer.Size) * sizeof(ImDrawIdx);
  }
  if (Status status = ensure_buffers(device, frame_slot, vertex_bytes, index_bytes); !status.ok()) {
    return status;
  }
  SlotBuffers& buffers = slots_[frame_slot];
  std::uint64_t vertex_offset = 0;
  std::uint64_t index_offset = 0;
  for (int i = 0; i < draw_data->CmdListsCount; ++i) {
    const ImDrawList* list = draw_data->CmdLists[i];
    const std::uint64_t vb = static_cast<std::uint64_t>(list->VtxBuffer.Size) * sizeof(ImDrawVert);
    const std::uint64_t ib = static_cast<std::uint64_t>(list->IdxBuffer.Size) * sizeof(ImDrawIdx);
    if (vb > 0) {
      if (Status s = device.write_buffer(buffers.vertex_buffer, vertex_offset,
                                         list->VtxBuffer.Data, vb);
          !s.ok()) {
        return s;
      }
    }
    if (ib > 0) {
      if (Status s =
              device.write_buffer(buffers.index_buffer, index_offset, list->IdxBuffer.Data, ib);
          !s.ok()) {
        return s;
      }
    }
    vertex_offset += vb;
    index_offset += ib;
  }

  const float unused_clear[4] = {0, 0, 0, 0};
  cmd.begin_rendering(target, rhi::kInvalidHandle, clear_color != nullptr ? clear_color : unused_clear,
                      1.0f, clear_color != nullptr, false);
  cmd.set_viewport(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
  cmd.bind_pipeline(pipeline_);
  UiPushConstants push{};
  push.scale[0] = 2.0f / draw_data->DisplaySize.x;
  push.scale[1] = 2.0f / draw_data->DisplaySize.y;
  push.translate[0] = -1.0f - draw_data->DisplayPos.x * push.scale[0];
  push.translate[1] = -1.0f - draw_data->DisplayPos.y * push.scale[1];
  push.srgb_to_linear = color::is_srgb_format(color_format_) ? 1.0f : 0.0f;
  push.pad = 0.0f;
  cmd.push_constants(&push, sizeof(push));

  vertex_offset = 0;
  index_offset = 0;
  for (int i = 0; i < draw_data->CmdListsCount; ++i) {
    const ImDrawList* list = draw_data->CmdLists[i];
    cmd.bind_vertex_buffer(buffers.vertex_buffer, 0, vertex_offset);
    cmd.bind_index_buffer(buffers.index_buffer, sizeof(ImDrawIdx) == 4);
    for (const ImDrawCmd& draw_cmd : list->CmdBuffer) {
      if (draw_cmd.UserCallback != nullptr) {
        continue;  // no custom callbacks are registered by the editor
      }
      const float clip_min_x = std::max(draw_cmd.ClipRect.x - draw_data->DisplayPos.x, 0.0f);
      const float clip_min_y = std::max(draw_cmd.ClipRect.y - draw_data->DisplayPos.y, 0.0f);
      const float clip_max_x =
          std::min(draw_cmd.ClipRect.z - draw_data->DisplayPos.x, draw_data->DisplaySize.x);
      const float clip_max_y =
          std::min(draw_cmd.ClipRect.w - draw_data->DisplayPos.y, draw_data->DisplaySize.y);
      if (clip_max_x <= clip_min_x || clip_max_y <= clip_min_y) {
        continue;
      }
      cmd.set_scissor(static_cast<std::int32_t>(clip_min_x), static_cast<std::int32_t>(clip_min_y),
                      static_cast<std::uint32_t>(clip_max_x - clip_min_x),
                      static_cast<std::uint32_t>(clip_max_y - clip_min_y));
      const auto texture = static_cast<rhi::ImageHandle>(draw_cmd.GetTexID());
      auto set = descriptor_for(device, texture);
      if (!set.ok()) {
        cmd.end_rendering();
        return set.error();
      }
      cmd.bind_descriptor_set(set.value());
      const std::uint32_t first_index =
          static_cast<std::uint32_t>(index_offset / sizeof(ImDrawIdx)) + draw_cmd.IdxOffset;
      cmd.draw_indexed(draw_cmd.ElemCount, first_index, static_cast<std::int32_t>(draw_cmd.VtxOffset));
    }
    vertex_offset += static_cast<std::uint64_t>(list->VtxBuffer.Size) * sizeof(ImDrawVert);
    index_offset += static_cast<std::uint64_t>(list->IdxBuffer.Size) * sizeof(ImDrawIdx);
  }
  cmd.end_rendering();
  return ok_status();
}

Result<RenderedImage> UiRenderer::render_offscreen(rhi::Device& device, ImDrawData* draw_data,
                                                   std::uint32_t width, std::uint32_t height,
                                                   const float clear_color[4]) {
  if (offscreen_target_ == rhi::kInvalidHandle || offscreen_width_ != width ||
      offscreen_height_ != height) {
    device.destroy_image(offscreen_target_);
    device.destroy_buffer(readback_buffer_);
    rhi::ImageDesc image_desc;
    image_desc.width = width;
    image_desc.height = height;
    image_desc.format = color_format_;
    image_desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::TransferSrc;
    auto image = device.create_image(image_desc);
    if (!image.ok()) {
      return image.error();
    }
    offscreen_target_ = image.value();
    rhi::BufferDesc buffer_desc;
    buffer_desc.size = static_cast<std::uint64_t>(width) * height * 4;
    buffer_desc.usage = rhi::BufferUsage::TransferDst;
    buffer_desc.host_visible = true;
    auto buffer = device.create_buffer(buffer_desc);
    if (!buffer.ok()) {
      return buffer.error();
    }
    readback_buffer_ = buffer.value();
    offscreen_width_ = width;
    offscreen_height_ = height;
  }
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) {
    return cmd.error();
  }
  cmd.value()->begin();
  cmd.value()->barrier_image(offscreen_target_, rhi::ImageLayout::Undefined,
                             rhi::ImageLayout::ColorAttachment);
  if (Status status = render(device, *cmd.value(), draw_data, offscreen_target_, width, height, 0,
                             clear_color);
      !status.ok()) {
    cmd.value()->end();
    return status.error();
  }
  cmd.value()->barrier_image(offscreen_target_, rhi::ImageLayout::ColorAttachment,
                             rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(offscreen_target_, readback_buffer_, width, height);
  cmd.value()->end();
  if (Status status = device.submit_and_wait(*cmd.value()); !status.ok()) {
    return status.error();
  }
  RenderedImage image;
  image.width = width;
  image.height = height;
  image.rgba.resize(static_cast<std::size_t>(width) * height * 4);
  if (Status status = device.read_buffer(readback_buffer_, 0, image.rgba.data(), image.rgba.size());
      !status.ok()) {
    return status.error();
  }
  if (is_bgra_format(color_format_)) {
    for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
      std::swap(image.rgba[i], image.rgba[i + 2]);
    }
  }
  return image;
}

}  // namespace wf::editor
