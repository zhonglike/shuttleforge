#pragma once

#include <cstdint>
#include <functional>

#include "weftforge/core/result.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/runtime/ui_renderer.h"

namespace wf::runtime {

// Layered rendering: the world renders into its own target; the UI
// layer composites over it in a separate pass. The world target can
// be captured alone (no UI pixels), which is the structural basis
// for WEFT PHOTO MODE (M9): photos read the world layer, never the
// composited frame.
class LayeredPresenter {
 public:
  using UiDrawFn = std::function<void(UiRenderer&)>;

  Status init(rhi::Device& device, rhi::Format color_format);
  void shutdown(rhi::Device& device);

  // Renders world + UI into a swapchain image and leaves it in
  // PresentSrc layout for device->present.
  Status render_swapchain(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                          const Camera& camera, rhi::ImageHandle swapchain_image,
                          std::uint32_t width, std::uint32_t height, const UiDrawFn& ui_draw);

  // Renders world + UI offscreen and returns the composited frame.
  Result<RenderedImage> render_offscreen(rhi::Device& device, Scene& scene, const Camera& camera,
                                         std::uint32_t width, std::uint32_t height,
                                         const UiDrawFn& ui_draw);

  // Returns the world layer alone from the most recent frame: no UI
  // pixels can appear here by construction.
  Result<RenderedImage> capture_world_only(rhi::Device& device);

  UiRenderer& ui() { return ui_; }
  rhi::ImageHandle world_image() const { return world_image_; }

 private:
  Status ensure_targets(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Status render_world(rhi::Device& device, rhi::CommandBuffer& cmd, Scene& scene,
                      const Camera& camera, std::uint32_t width, std::uint32_t height);
  Status composite(rhi::Device& device, rhi::CommandBuffer& cmd, rhi::ImageHandle final_image,
                   std::uint32_t width, std::uint32_t height, const UiDrawFn& ui_draw);
  Result<RenderedImage> readback(rhi::Device& device, rhi::ImageHandle image,
                                 rhi::ImageLayout current_layout, rhi::ImageLayout restore_layout,
                                 std::uint32_t width, std::uint32_t height);

  rhi::Format color_format_ = rhi::Format::R8G8B8A8_UNORM;
  Renderer renderer_;
  UiRenderer ui_;
  rhi::ImageHandle world_image_ = rhi::kInvalidHandle;
  rhi::ImageHandle final_image_ = rhi::kInvalidHandle;
  rhi::BufferHandle readback_buffer_ = rhi::kInvalidHandle;
  std::uint32_t target_width_ = 0;
  std::uint32_t target_height_ = 0;
  std::uint32_t frame_slot_ = 0;
  bool world_rendered_ = false;
};

}  // namespace wf::runtime
