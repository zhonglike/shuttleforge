#include "weftforge/runtime/layered_presenter.h"

#include <algorithm>

namespace wf::runtime {
namespace {

bool is_bgra_format(rhi::Format format) {
  return format == rhi::Format::B8G8R8A8_UNORM || format == rhi::Format::B8G8R8A8_SRGB;
}

}  // namespace

Status LayeredPresenter::init(rhi::Device& device, rhi::Format color_format) {
  color_format_ = color_format;
  auto status = renderer_.init(device, color_format);
  if (!status.ok()) return status;
  return ui_.init(device, color_format);
}

void LayeredPresenter::shutdown(rhi::Device& device) {
  device.wait_idle();
  device.destroy_image(world_image_);
  device.destroy_image(final_image_);
  device.destroy_buffer(readback_buffer_);
  world_image_ = final_image_ = rhi::kInvalidHandle;
  readback_buffer_ = rhi::kInvalidHandle;
  target_width_ = target_height_ = 0;
  world_rendered_ = false;
  ui_.shutdown(device);
  renderer_.shutdown(device);
}

Status LayeredPresenter::ensure_targets(rhi::Device& device, std::uint32_t width,
                                        std::uint32_t height) {
  if (world_image_ != rhi::kInvalidHandle && width == target_width_ && height == target_height_) {
    return ok_status();
  }
  device.wait_idle();
  device.destroy_image(world_image_);
  device.destroy_image(final_image_);
  device.destroy_buffer(readback_buffer_);
  world_image_ = final_image_ = rhi::kInvalidHandle;
  readback_buffer_ = rhi::kInvalidHandle;
  world_rendered_ = false;

  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = color_format_;
  desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::Sampled |
               rhi::ImageUsage::TransferSrc;
  auto world = device.create_image(desc);
  if (!world.ok()) return world.error();
  world_image_ = world.value();
  auto final_image = device.create_image(desc);
  if (!final_image.ok()) return final_image.error();
  final_image_ = final_image.value();

  rhi::BufferDesc buffer_desc;
  buffer_desc.size = static_cast<std::uint64_t>(width) * height * 4;
  buffer_desc.usage = rhi::BufferUsage::TransferDst;
  buffer_desc.host_visible = true;
  auto buffer = device.create_buffer(buffer_desc);
  if (!buffer.ok()) return buffer.error();
  readback_buffer_ = buffer.value();
  target_width_ = width;
  target_height_ = height;
  return ok_status();
}

Status LayeredPresenter::render_world(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                                      const Camera& camera, std::uint32_t width,
                                      std::uint32_t height) {
  cmd.barrier_image(world_image_, world_rendered_ ? rhi::ImageLayout::ShaderReadOnly
                                                  : rhi::ImageLayout::Undefined,
                    rhi::ImageLayout::ColorAttachment);
  const float clear_color[4] = {0.45f, 0.62f, 0.85f, 1.0f};
  auto status = renderer_.render(device, cmd, scene, camera, world_image_, width, height,
                                 frame_slot_, clear_color);
  if (!status.ok()) return status;
  frame_slot_ = (frame_slot_ + 1) % Renderer::kFrameSlots;
  cmd.barrier_image(world_image_, rhi::ImageLayout::ColorAttachment,
                    rhi::ImageLayout::ShaderReadOnly);
  world_rendered_ = true;
  return ok_status();
}

Status LayeredPresenter::composite(rhi::Device& device, rhi::CommandBuffer& cmd,
                                   rhi::ImageHandle final_image, std::uint32_t width,
                                   std::uint32_t height, const UiDrawFn& ui_draw) {
  const float clear_color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
  cmd.begin_rendering(final_image, rhi::kInvalidHandle, clear_color, 1.0f);
  ui_.begin_frame(width, height);
  ui_.textured_rect(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height),
                    world_image_, 0.0f, 0.0f, 1.0f, 1.0f, {1.0f, 1.0f, 1.0f, 1.0f});
  if (ui_draw) ui_draw(ui_);
  auto status = ui_.flush(device, cmd);
  cmd.end_rendering();
  return status;
}

Status LayeredPresenter::render_swapchain(rhi::Device& device, rhi::CommandBuffer& cmd,
                                          Scene& scene, const Camera& camera,
                                          rhi::ImageHandle swapchain_image, std::uint32_t width,
                                          std::uint32_t height, const UiDrawFn& ui_draw) {
  auto status = ensure_targets(device, width, height);
  if (!status.ok()) return status;
  status = render_world(device, cmd, scene, camera, width, height);
  if (!status.ok()) return status;
  cmd.barrier_image(swapchain_image, rhi::ImageLayout::Undefined,
                    rhi::ImageLayout::ColorAttachment);
  status = composite(device, cmd, swapchain_image, width, height, ui_draw);
  if (!status.ok()) return status;
  cmd.barrier_image(swapchain_image, rhi::ImageLayout::ColorAttachment,
                    rhi::ImageLayout::PresentSrc);
  return ok_status();
}

Result<RenderedImage> LayeredPresenter::render_offscreen(rhi::Device& device, Scene& scene,
                                                         const Camera& camera, std::uint32_t width,
                                                         std::uint32_t height,
                                                         const UiDrawFn& ui_draw) {
  auto status = ensure_targets(device, width, height);
  if (!status.ok()) return status.error();
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) return cmd.error();
  cmd.value()->begin();
  status = render_world(device, *cmd.value(), scene, camera, width, height);
  if (!status.ok()) return status.error();
  cmd.value()->barrier_image(final_image_, rhi::ImageLayout::Undefined,
                             rhi::ImageLayout::ColorAttachment);
  status = composite(device, *cmd.value(), final_image_, width, height, ui_draw);
  if (!status.ok()) return status.error();
  cmd.value()->end();
  status = device.submit_and_wait(*cmd.value());
  if (!status.ok()) return status.error();
  return readback(device, final_image_, rhi::ImageLayout::ColorAttachment,
                  rhi::ImageLayout::ColorAttachment, width, height);
}

Result<RenderedImage> LayeredPresenter::capture_world_only(rhi::Device& device) {
  if (!world_rendered_) {
    return make_error(ErrorCode::NotInitialized, "capture_world_only before any world render");
  }
  return readback(device, world_image_, rhi::ImageLayout::ShaderReadOnly,
                  rhi::ImageLayout::ShaderReadOnly, target_width_, target_height_);
}

Result<RenderedImage> LayeredPresenter::readback(rhi::Device& device, rhi::ImageHandle image,
                                                 rhi::ImageLayout current_layout,
                                                 rhi::ImageLayout restore_layout,
                                                 std::uint32_t width, std::uint32_t height) {
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) return cmd.error();
  cmd.value()->begin();
  cmd.value()->barrier_image(image, current_layout, rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(image, readback_buffer_, width, height);
  cmd.value()->barrier_image(image, rhi::ImageLayout::TransferSrc, restore_layout);
  cmd.value()->end();
  auto status = device.submit_and_wait(*cmd.value());
  if (!status.ok()) return status.error();
  RenderedImage out;
  out.width = width;
  out.height = height;
  out.rgba.resize(static_cast<std::size_t>(width) * height * 4);
  status = device.read_buffer(readback_buffer_, 0, out.rgba.data(), out.rgba.size());
  if (!status.ok()) return status.error();
  if (is_bgra_format(color_format_)) {
    for (std::size_t i = 0; i + 3 < out.rgba.size(); i += 4) {
      std::swap(out.rgba[i], out.rgba[i + 2]);
    }
  }
  return out;
}

}  // namespace wf::runtime
