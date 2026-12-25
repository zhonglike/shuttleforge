#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/assets/image_io.h"

namespace wf {

Result<DecodedImage> decode_image(const std::uint8_t* data, std::size_t size) {
  if (data == nullptr || size == 0) {
    return make_error(ErrorCode::InvalidArgument, "empty image data");
  }
  int width = 0;
  int height = 0;
  int channels = 0;
  stbi_uc* pixels = stbi_load_from_memory(data, static_cast<int>(size), &width, &height, &channels, 4);
  if (pixels == nullptr) {
    return make_error(ErrorCode::ParseError,
                      std::string("image decode failed: ") + stbi_failure_reason());
  }
  DecodedImage image;
  image.width = static_cast<std::uint32_t>(width);
  image.height = static_cast<std::uint32_t>(height);
  image.rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
  stbi_image_free(pixels);
  return image;
}

Result<DecodedImage> decode_image_file(const std::string& path) {
  int width = 0;
  int height = 0;
  int channels = 0;
  stbi_uc* pixels = stbi_load(path.c_str(), &width, &height, &channels, 4);
  if (pixels == nullptr) {
    return make_error(ErrorCode::ParseError,
                      "image decode failed for " + path + ": " + stbi_failure_reason());
  }
  DecodedImage image;
  image.width = static_cast<std::uint32_t>(width);
  image.height = static_cast<std::uint32_t>(height);
  image.rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * height * 4);
  stbi_image_free(pixels);
  return image;
}

Status write_png(const std::string& path, const std::uint8_t* rgba, std::uint32_t width,
                 std::uint32_t height) {
  const int stride = static_cast<int>(width * 4);
  const int ok = stbi_write_png(path.c_str(), static_cast<int>(width), static_cast<int>(height), 4,
                                rgba, stride);
  if (ok == 0) {
    return make_error(ErrorCode::IoError, "failed to write PNG: " + path);
  }
  return ok_status();
}

Status write_png(const std::string& path, const RenderedImage& image) {
  return write_png(path, image.rgba.data(), image.width, image.height);
}

}  // namespace wf
