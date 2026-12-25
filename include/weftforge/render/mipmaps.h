// CPU mip chain generation (ADR-0010). Box-filter downsampling; SRGB
// formats are averaged in linear space per docs/COLOR_MANAGEMENT.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weftforge/render/color.h"
#include "weftforge/rhi/rhi.h"

namespace wf {

struct MipLevel {
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  std::vector<std::uint8_t> rgba;  // tightly packed RGBA8
};

inline std::uint32_t mip_level_count(std::uint32_t width, std::uint32_t height) {
  const std::uint32_t largest = std::max(width, height);
  std::uint32_t levels = 1;
  std::uint32_t size = largest;
  while (size > 1) {
    size /= 2;
    levels += 1;
  }
  return levels;
}

inline std::vector<MipLevel> generate_mip_chain(const std::uint8_t* rgba, std::uint32_t width,
                                                std::uint32_t height, rhi::Format format) {
  std::vector<MipLevel> chain;
  if (rgba == nullptr || width == 0 || height == 0) {
    return chain;
  }
  const bool srgb = color::is_srgb_format(format);
  MipLevel base;
  base.width = width;
  base.height = height;
  base.rgba.assign(rgba, rgba + static_cast<std::size_t>(width) * height * 4);
  chain.push_back(std::move(base));
  while (chain.back().width > 1 || chain.back().height > 1) {
    const MipLevel& src = chain.back();
    MipLevel dst;
    dst.width = std::max(1u, src.width / 2);
    dst.height = std::max(1u, src.height / 2);
    dst.rgba.resize(static_cast<std::size_t>(dst.width) * dst.height * 4);
    for (std::uint32_t y = 0; y < dst.height; ++y) {
      for (std::uint32_t x = 0; x < dst.width; ++x) {
        float sum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        for (std::uint32_t dy = 0; dy < 2; ++dy) {
          for (std::uint32_t dx = 0; dx < 2; ++dx) {
            const std::uint32_t sx = std::min(x * 2 + dx, src.width - 1);
            const std::uint32_t sy = std::min(y * 2 + dy, src.height - 1);
            const std::uint8_t* texel = &src.rgba[(static_cast<std::size_t>(sy) * src.width + sx) * 4];
            for (int c = 0; c < 4; ++c) {
              float value = static_cast<float>(texel[c]) / 255.0f;
              if (srgb && c < 3) {
                value = color::srgb_to_linear(value);
              }
              sum[c] += value;
            }
          }
        }
        std::uint8_t* out = &dst.rgba[(static_cast<std::size_t>(y) * dst.width + x) * 4];
        for (int c = 0; c < 4; ++c) {
          float value = sum[c] * 0.25f;
          if (srgb && c < 3) {
            value = color::linear_to_srgb(value);
          }
          out[c] = static_cast<std::uint8_t>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
        }
      }
    }
    chain.push_back(std::move(dst));
  }
  return chain;
}

// Normal-map mip chain (TD-M2-01A): texels are decoded to tangent-
// space vectors, averaged as vectors, and renormalized to unit
// length before re-encoding. Plain RGB averaging shrinks vectors
// toward zero, which flattens distant normal detail and destabilizes
// specular highlights; renormalization preserves direction. A
// near-zero average (opposing normals) falls back to the flat
// normal (0,0,1). Alpha is averaged plainly.
inline std::vector<MipLevel> generate_normal_mip_chain(const std::uint8_t* rgba,
                                                       std::uint32_t width, std::uint32_t height) {
  std::vector<MipLevel> chain;
  if (rgba == nullptr || width == 0 || height == 0) {
    return chain;
  }
  MipLevel base;
  base.width = width;
  base.height = height;
  base.rgba.assign(rgba, rgba + static_cast<std::size_t>(width) * height * 4);
  chain.push_back(std::move(base));
  while (chain.back().width > 1 || chain.back().height > 1) {
    const MipLevel& src = chain.back();
    MipLevel dst;
    dst.width = std::max(1u, src.width / 2);
    dst.height = std::max(1u, src.height / 2);
    dst.rgba.resize(static_cast<std::size_t>(dst.width) * dst.height * 4);
    for (std::uint32_t y = 0; y < dst.height; ++y) {
      for (std::uint32_t x = 0; x < dst.width; ++x) {
        float sum[3] = {0.0f, 0.0f, 0.0f};
        float alpha_sum = 0.0f;
        for (std::uint32_t dy = 0; dy < 2; ++dy) {
          for (std::uint32_t dx = 0; dx < 2; ++dx) {
            const std::uint32_t sx = std::min(x * 2 + dx, src.width - 1);
            const std::uint32_t sy = std::min(y * 2 + dy, src.height - 1);
            const std::uint8_t* texel = &src.rgba[(static_cast<std::size_t>(sy) * src.width + sx) * 4];
            for (int c = 0; c < 3; ++c) {
              sum[c] += static_cast<float>(texel[c]) / 255.0f * 2.0f - 1.0f;
            }
            alpha_sum += static_cast<float>(texel[3]) / 255.0f;
          }
        }
        float nx = sum[0] * 0.25f;
        float ny = sum[1] * 0.25f;
        float nz = sum[2] * 0.25f;
        const float length = std::sqrt(nx * nx + ny * ny + nz * nz);
        // 0.01 sits above RGB8 quantization noise (~0.007): averages
        // shorter than that carry no reliable direction.
        if (length < 0.01f) {
          nx = 0.0f;
          ny = 0.0f;
          nz = 1.0f;
        } else {
          nx /= length;
          ny /= length;
          nz /= length;
        }
        std::uint8_t* out = &dst.rgba[(static_cast<std::size_t>(y) * dst.width + x) * 4];
        out[0] = static_cast<std::uint8_t>(std::lround((nx * 0.5f + 0.5f) * 255.0f));
        out[1] = static_cast<std::uint8_t>(std::lround((ny * 0.5f + 0.5f) * 255.0f));
        out[2] = static_cast<std::uint8_t>(std::lround((nz * 0.5f + 0.5f) * 255.0f));
        out[3] = static_cast<std::uint8_t>(std::lround(alpha_sum * 0.25f * 255.0f));
      }
    }
    chain.push_back(std::move(dst));
  }
  return chain;
}

}  // namespace wf
