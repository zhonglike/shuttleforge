#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/render/renderer.h"

namespace wf {

struct DecodedImage {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> rgba;
};

// Decodes PNG/JPEG/etc. from memory or file via stb_image (adapter layer).
Result<DecodedImage> decode_image(const std::uint8_t* data, std::size_t size);
Result<DecodedImage> decode_image_file(const std::string& path);

// Writes an RGBA8 image as PNG via stb_image_write.
Status write_png(const std::string& path, const RenderedImage& image);
Status write_png(const std::string& path, const std::uint8_t* rgba, std::uint32_t width,
                 std::uint32_t height);

}  // namespace wf
