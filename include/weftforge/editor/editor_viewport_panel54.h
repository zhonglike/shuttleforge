#pragma once

// Shuttleforge editor step 4 (fifty-fourth cut, 2026-12-26):
// viewport software-Vulkan frame -> panel texture path,
// data layer. Step 3 (viewport53) validated the frame
// descriptor; this header carries the presented frame the
// rest of the way: offscreen frame (size/format/byte count/
// checksum) -> texture descriptor (opaque ImTextureID-like
// handle + generation) -> ImGui Image draw data (display
// rect, uv). A resize / scene switch / device loss bumps
// the generation and every older descriptor is refused by
// name as stale, never sampled. The only backend exercised
// on this VM is software Vulkan (llvmpipe), labelled as
// such; a real-GPU claim is a named refusal and real GPU
// stays NOT_VERIFIED. Real-window GUI NOT_VERIFIED.
// Header-only, no Vulkan/ImGui dependency.

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/editor/editor_shell.h"
#include "weftforge/editor/editor_viewport_scene53.h"

namespace wf::editor::viewport54 {

inline constexpr bool kRealGpuVerified = false;
inline constexpr bool kRealWindowVerified = false;

enum class PixelFormat { Rgba8Unorm, Bgra8Unorm, Rgba16Float };
inline const char* pixel_format_name(PixelFormat f) {
  switch (f) {
    case PixelFormat::Rgba8Unorm: return "RGBA8_UNORM";
    case PixelFormat::Bgra8Unorm: return "BGRA8_UNORM";
    case PixelFormat::Rgba16Float: return "RGBA16_FLOAT";
  }
  return "?";
}
inline std::uint32_t bytes_per_pixel(PixelFormat f) {
  return f == PixelFormat::Rgba16Float ? 8u : 4u;
}

// One offscreen frame as read back / handed to the panel.
// pixels may be empty when the frame stays GPU-resident in
// the real path; then byte_size + checksum still describe
// it and are validated for shape. When pixels are present
// their size and checksum must match exactly.
struct OffscreenFrame {
  std::uint64_t frame_index = 0;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  PixelFormat format = PixelFormat::Rgba8Unorm;
  std::uint64_t byte_size = 0;   // width*height*bpp
  std::uint64_t checksum = 0;    // FNV-1a of pixels
  bool has_checksum = false;
  std::vector<std::uint8_t> pixels;
  viewport53::ViewportBackend backend =
      viewport53::ViewportBackend::SoftwareVulkan;
  bool real_gpu_claimed = false;  // must stay false
  std::string scene_name;
};

inline std::uint64_t frame_checksum(
    const std::vector<std::uint8_t>& pixels) {
  std::uint64_t h = 1469598103934665603ull;
  for (std::uint8_t b : pixels) {
    h ^= b;
    h *= 1099511628211ull;
  }
  return h;
}

inline std::uint64_t expected_byte_size(std::uint32_t w,
                                        std::uint32_t h,
                                        PixelFormat f) {
  return static_cast<std::uint64_t>(w) * h * bytes_per_pixel(f);
}

// "" when the frame may become a panel texture, else named.
inline std::string validate_offscreen_frame(
    const OffscreenFrame& fr) {
  if (fr.real_gpu_claimed ||
      fr.backend == viewport53::ViewportBackend::RealGpu)
    return "ViewportPanelRealGpuNotVerified:frame=" +
           std::to_string(fr.frame_index) +
           ":backend=" +
           viewport53::viewport_backend_label(fr.backend) +
           ":real_gpu=NOT_VERIFIED"
           ":software_vulkan_llvmpipe_only";
  if (fr.width == 0 || fr.height == 0 ||
      fr.width > viewport53::kViewportMaxDimension ||
      fr.height > viewport53::kViewportMaxDimension)
    return "ViewportPanelBadDimensions:size=" +
           std::to_string(fr.width) + "x" +
           std::to_string(fr.height) + ":max=" +
           std::to_string(viewport53::kViewportMaxDimension);
  if (fr.scene_name.empty())
    return "ViewportPanelNoScene:frame=" +
           std::to_string(fr.frame_index);
  const std::uint64_t want =
      expected_byte_size(fr.width, fr.height, fr.format);
  if (fr.byte_size != want)
    return "ViewportPanelByteSizeMismatch:frame=" +
           std::to_string(fr.frame_index) + ":format=" +
           pixel_format_name(fr.format) + ":bytes=" +
           std::to_string(fr.byte_size) + ":expected=" +
           std::to_string(want);
  if (!fr.pixels.empty()) {
    if (fr.pixels.size() != want)
      return "ViewportPanelPixelCountMismatch:frame=" +
             std::to_string(fr.frame_index) + ":pixels=" +
             std::to_string(fr.pixels.size()) +
             ":expected=" + std::to_string(want);
    if (fr.has_checksum &&
        frame_checksum(fr.pixels) != fr.checksum)
      return "ViewportPanelChecksumMismatch:frame=" +
             std::to_string(fr.frame_index);
  }
  return "";
}

// Texture descriptor handed to ImGui::Image. handle is an
// opaque id (ImTextureID analogue); generation ties it to
// the panel texture epoch that created it.
struct TextureDescriptor {
  std::uint64_t handle = 0;  // 0 = null texture
  std::uint64_t generation = 0;
  std::uint64_t frame_index = 0;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  PixelFormat format = PixelFormat::Rgba8Unorm;
  std::string backend_label;  // software_vulkan_llvmpipe
  bool real_gpu_claimed = false;
  bool valid() const { return handle != 0; }
};

// ImGui Image draw data: descriptor + fitted display rect
// + uv (full texture; Vulkan y-down handled by uv flip
// flag recorded here, applied by the real backend).
struct PanelImageDraw {
  TextureDescriptor texture;
  shell::Rect display_rect;
  float uv0_x = 0.0f, uv0_y = 0.0f;
  float uv1_x = 1.0f, uv1_y = 1.0f;
  bool flip_y = true;  // Vulkan framebuffer origin
  std::string error;   // "" when drawable
  bool ok() const { return error.empty() && texture.valid(); }
};

// Owns the panel texture epoch. present() validates the
// frame (incl. monotonic index via viewport53 sequence
// rules on the frame index) and mints a descriptor in the
// current generation; invalidate() (resize/scene/device)
// bumps the generation so every prior descriptor is stale.
class ViewportPanelTexture {
 public:
  struct PresentResult {
    std::string error;
    TextureDescriptor texture;
    bool ok() const { return error.empty(); }
  };

  PresentResult present(const OffscreenFrame& fr) {
    PresentResult out;
    out.error = validate_offscreen_frame(fr);
    if (!out.error.empty()) return out;
    if (started_) {
      if (fr.frame_index == last_frame_)
        out.error = "ViewportPanelFrameDuplicate:frame=" +
                    std::to_string(fr.frame_index);
      else if (fr.frame_index < last_frame_)
        out.error = "ViewportPanelFrameRegression:frame=" +
                    std::to_string(fr.frame_index) +
                    ":last=" + std::to_string(last_frame_);
      else if (fr.frame_index > last_frame_ + 1)
        out.error = "ViewportPanelFrameGap:frame=" +
                    std::to_string(fr.frame_index) +
                    ":expected=" +
                    std::to_string(last_frame_ + 1);
      if (!out.error.empty()) return out;
    }
    // A size/format change without invalidate() would hand
    // ImGui a descriptor whose extent lies: refuse by name,
    // caller must invalidate("resize") first.
    if (has_texture_ &&
        (fr.width != width_ || fr.height != height_ ||
         fr.format != format_)) {
      out.error =
          "ViewportPanelExtentChangedWithoutInvalidate:size=" +
          std::to_string(width_) + "x" +
          std::to_string(height_) + "->" +
          std::to_string(fr.width) + "x" +
          std::to_string(fr.height) + ":format=" +
          pixel_format_name(format_) + "->" +
          pixel_format_name(fr.format);
      return out;
    }
    started_ = true;
    last_frame_ = fr.frame_index;
    has_texture_ = true;
    width_ = fr.width;
    height_ = fr.height;
    format_ = fr.format;
    ++presented_;
    TextureDescriptor d;
    d.handle = next_handle_++;
    d.generation = generation_;
    d.frame_index = fr.frame_index;
    d.width = fr.width;
    d.height = fr.height;
    d.format = fr.format;
    d.backend_label =
        viewport53::viewport_backend_label(fr.backend);
    d.real_gpu_claimed = false;
    current_ = d;
    out.texture = d;
    return out;
  }

  // Resize / scene switch / device loss: all descriptors
  // minted so far become stale. Frame sequence resets so
  // the next scene may restart at any index.
  std::uint64_t invalidate(const std::string& reason) {
    ++generation_;
    has_texture_ = false;
    started_ = false;
    current_ = TextureDescriptor{};
    last_invalidate_reason_ = reason;
    return generation_;
  }

  // "" when desc may be sampled by ImGui this frame.
  std::string validate_descriptor(
      const TextureDescriptor& d) const {
    if (!d.valid()) return "ViewportPanelNullTexture";
    if (d.real_gpu_claimed)
      return "ViewportPanelRealGpuNotVerified:handle=" +
             std::to_string(d.handle) +
             ":real_gpu=NOT_VERIFIED";
    if (d.generation != generation_)
      return "ViewportPanelStaleDescriptor:handle=" +
             std::to_string(d.handle) + ":generation=" +
             std::to_string(d.generation) + ":current=" +
             std::to_string(generation_) + ":reason=" +
             last_invalidate_reason_;
    if (d.width == 0 || d.height == 0)
      return "ViewportPanelBadDimensions:size=" +
             std::to_string(d.width) + "x" +
             std::to_string(d.height);
    return "";
  }

  // Fit the texture into the panel rect preserving aspect
  // (letterbox, centred). Stale/null descriptors and bad
  // rects are named refusals, never a stretched image.
  PanelImageDraw make_image_draw(const TextureDescriptor& d,
                                 shell::Rect panel) const {
    PanelImageDraw out;
    out.texture = d;
    out.error = validate_descriptor(d);
    if (!out.error.empty()) return out;
    if (!(panel.w > 0.0f) || !(panel.h > 0.0f) ||
        !std::isfinite(panel.w) || !std::isfinite(panel.h)) {
      out.error = "ViewportPanelBadPanelRect";
      return out;
    }
    const float scale =
        std::min(panel.w / static_cast<float>(d.width),
                 panel.h / static_cast<float>(d.height));
    const float w = static_cast<float>(d.width) * scale;
    const float h = static_cast<float>(d.height) * scale;
    out.display_rect = {panel.x + (panel.w - w) * 0.5f,
                        panel.y + (panel.h - h) * 0.5f, w, h};
    out.uv0_x = 0.0f;
    out.uv0_y = 0.0f;
    out.uv1_x = 1.0f;
    out.uv1_y = 1.0f;
    out.flip_y = true;
    return out;
  }

  std::uint64_t generation() const { return generation_; }
  std::uint64_t presented_count() const { return presented_; }
  const TextureDescriptor& current() const { return current_; }
  const std::string& last_invalidate_reason() const {
    return last_invalidate_reason_;
  }

 private:
  std::uint64_t generation_ = 1;
  std::uint64_t next_handle_ = 1;
  std::uint64_t last_frame_ = 0;
  std::uint64_t presented_ = 0;
  bool started_ = false;
  bool has_texture_ = false;
  std::uint32_t width_ = 0;
  std::uint32_t height_ = 0;
  PixelFormat format_ = PixelFormat::Rgba8Unorm;
  TextureDescriptor current_;
  std::string last_invalidate_reason_;
};

inline std::string describe_descriptor(
    const TextureDescriptor& d) {
  return "ViewportPanelTexture handle=" +
         std::to_string(d.handle) + " generation=" +
         std::to_string(d.generation) + " frame=" +
         std::to_string(d.frame_index) + " size=" +
         std::to_string(d.width) + "x" +
         std::to_string(d.height) + " format=" +
         pixel_format_name(d.format) + " backend=" +
         d.backend_label +
         " real_gpu=NOT_VERIFIED real_window=NOT_VERIFIED";
}

}  // namespace wf::editor::viewport54
