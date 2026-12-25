// WEFTFORGE color management helpers (see docs/COLOR_MANAGEMENT.md).
// The single implementation of the engine's format/encoding rules; every
// texture-format choice and shader-encode decision goes through here so the
// code cannot silently diverge from the specification.
#pragma once

#include <algorithm>
#include <cmath>

#include "weftforge/rhi/rhi.h"

namespace wf::color {

// --- transfer functions (exact IEC 61966-2-1 piecewise sRGB) ----------------

inline float srgb_to_linear(float c) {
  c = std::clamp(c, 0.0f, 1.0f);
  return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

inline float linear_to_srgb(float c) {
  c = std::clamp(c, 0.0f, 1.0f);
  return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
}

// --- format classification ----------------------------------------------------

inline bool is_srgb_format(rhi::Format format) {
  switch (format) {
    case rhi::Format::R8G8B8A8_SRGB:
    case rhi::Format::B8G8R8A8_SRGB:
      return true;
    default:
      return false;
  }
}

// An 8-bit display-referred target needs shader-side sRGB encoding exactly
// when the hardware will not encode on write (UNORM attachments). SRGB
// attachments encode in hardware; float (HDR) targets stay linear and are
// encoded later by the display transform, never per-material.
inline bool target_needs_srgb_encode(rhi::Format format) {
  return format == rhi::Format::R8G8B8A8_UNORM || format == rhi::Format::B8G8R8A8_UNORM;
}

// Color-carrying texture slots are sampled through *_SRGB formats (hardware
// decodes to linear); data slots (normals, metallic/roughness, occlusion,
// masks) are linear data and must use *_UNORM.
enum class TextureSlot { BaseColor, Emissive, MetallicRoughness, Normal, Occlusion, Data };

inline rhi::Format texture_format_for_slot(TextureSlot slot) {
  switch (slot) {
    case TextureSlot::BaseColor:
    case TextureSlot::Emissive:
      return rhi::Format::R8G8B8A8_SRGB;
    case TextureSlot::MetallicRoughness:
    case TextureSlot::Normal:
    case TextureSlot::Occlusion:
    case TextureSlot::Data:
      return rhi::Format::R8G8B8A8_UNORM;
  }
  return rhi::Format::R8G8B8A8_UNORM;
}

}  // namespace wf::color
