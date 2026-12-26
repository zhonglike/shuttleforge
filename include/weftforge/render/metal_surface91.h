#pragma once

// Shuttleforge ninety-first cut, B group
// (2026-12-26): VK_EXT_metal_surface wiring data
// layer. The ninetieth cut wired WindowBackend::Cocoa
// into create_window / apps/editor --cocoa and left
// the RHI refusing a Cocoa swapchain by name
// (CocoaMetalSurfaceNotWired) because no
// VK_EXT_metal_surface surface is created over the
// CAMetalLayer yet. This header is the pure,
// platform-independent decision layer that the
// future APPLE-only creation code will consume:
//
//   1. Extension probe model: VK_KHR_surface and
//      VK_EXT_metal_surface must be present in the
//      instance extension list and VK_KHR_swapchain
//      in the device extension list; each absence
//      refuses by name, never a silent fallback to
//      another surface type.
//   2. Create-parameter validation for
//      VkMetalSurfaceCreateInfoEXT: the CAMetalLayer
//      pointer (pLayer) must be non-null, the logical
//      size must be > 0, contentsScale must be finite
//      and in (0, 4], and a caller-supplied drawable
//      size must agree with logical*scale (within
//      one pixel of rounding); every violation
//      refuses by name.
//   3. Swapchain choice: surface format preference
//      VK_FORMAT_B8G8R8A8_UNORM (the CAMetalLayer
//      BGRA8Unorm drawable format) first, then the
//      sRGB BGRA8, then RGBA8 UNORM/SRGB, always
//      paired with VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
//      only driver-reported pairs are chosen (the
//      single VK_FORMAT_UNDEFINED entry means "any",
//      per VK_KHR_surface). Present mode FIFO is
//      required by name (VK_KHR_swapchain mandates
//      FIFO support); MAILBOX is chosen only when
//      requested and reported. Extent is clamped to
//      the capability min/max (a defined
//      currentExtent wins), image count is clamped
//      to [minImageCount, maxImageCount] with
//      maxImageCount == 0 meaning no upper limit.
//      Color-attachment usage, identity transform
//      and opaque composite alpha must be supported
//      or the plan refuses by name.
//
// Constant values are transcribed from the Vulkan
// specification / Khronos Vulkan-Headers
// (vulkan_core.h, vulkan_metal.h) and cross-checked
// against the system Vulkan headers at authoring
// time; the test TU static_asserts them against the
// real headers when available. This header itself
// includes no Vulkan or Cocoa header, so it stays
// self-contained on every platform.
//
// Caliber, in plain fields: kMetalSurfaceCreatedOnMac
// and kRealMacRunVerified stay false. No surface has
// been created on a Mac, no CAMetalLayer drawable
// has been presented, and real GPU is NOT_VERIFIED
// (the preparation VM has no Mac and no real GPU;
// llvmpipe software rendering is not a substitute).
// The RHI keeps refusing Cocoa swapchains with
// CocoaMetalSurfaceNotWired until the APPLE-only
// vkCreateMetalSurfaceEXT call lands and a real Mac
// run passes. A3 stays unauthorized, AiPolicy not
// widened. carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace wf::render::metal91 {

inline constexpr bool kMetalSurfaceCreatedOnMac = false;
inline constexpr bool kRealMacRunVerified = false;
inline constexpr bool kRealGpuVerified = false;

// ---- Vulkan constants (spec / Vulkan-Headers) -----
// Extension names: VK_KHR_SURFACE_EXTENSION_NAME,
// VK_EXT_METAL_SURFACE_EXTENSION_NAME,
// VK_KHR_SWAPCHAIN_EXTENSION_NAME.
inline constexpr const char* kKhrSurfaceExtension =
    "VK_KHR_surface";
inline constexpr const char* kExtMetalSurfaceExtension =
    "VK_EXT_metal_surface";
inline constexpr const char* kKhrSwapchainExtension =
    "VK_KHR_swapchain";
// VK_EXT_METAL_SURFACE_SPEC_VERSION.
inline constexpr std::uint32_t kExtMetalSurfaceSpecVersion = 1;
// VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT.
inline constexpr std::int32_t kMetalSurfaceCreateInfoSType =
    1000217000;
// VkFormat values.
inline constexpr std::int32_t kFormatUndefined = 0;
inline constexpr std::int32_t kFormatR8G8B8A8Unorm = 37;
inline constexpr std::int32_t kFormatR8G8B8A8Srgb = 43;
inline constexpr std::int32_t kFormatB8G8R8A8Unorm = 44;
inline constexpr std::int32_t kFormatB8G8R8A8Srgb = 50;
// VkColorSpaceKHR values.
inline constexpr std::int32_t kColorSpaceSrgbNonlinear = 0;
// VkPresentModeKHR values.
inline constexpr std::int32_t kPresentModeImmediate = 0;
inline constexpr std::int32_t kPresentModeMailbox = 1;
inline constexpr std::int32_t kPresentModeFifo = 2;
inline constexpr std::int32_t kPresentModeFifoRelaxed = 3;
// VkSurfaceTransformFlagBitsKHR /
// VkCompositeAlphaFlagBitsKHR / VkImageUsageFlagBits.
inline constexpr std::uint32_t kTransformIdentityBit = 0x1;
inline constexpr std::uint32_t kCompositeAlphaOpaqueBit = 0x1;
inline constexpr std::uint32_t kImageUsageColorAttachmentBit =
    0x10;
// VkSurfaceCapabilitiesKHR.currentExtent sentinel for
// "extent is determined by the swapchain extent".
inline constexpr std::uint32_t kExtentUndefined = 0xFFFFFFFFu;

// ---- Named refusals --------------------------------
enum class Refusal {
  None,
  EmptyExtensionName,
  MissingKhrSurface,
  MissingExtMetalSurface,
  MissingKhrSwapchain,
  NullMetalLayer,
  ZeroLogicalWidth,
  ZeroLogicalHeight,
  InvalidContentsScale,
  DrawableSizeMismatch,
  DrawableSizeOverflow,
  EmptySurfaceFormatList,
  NoSupportedSurfaceFormat,
  InvalidFormatColorSpacePair,
  MissingFifoPresentMode,
  ZeroDesiredExtent,
  InvalidExtentCaps,
  InvalidImageCountCaps,
  MissingColorAttachmentUsage,
  UnsupportedSurfaceTransform,
  UnsupportedCompositeAlpha,
};

inline const char* refusal_name(Refusal r) {
  switch (r) {
    case Refusal::None: return "None";
    case Refusal::EmptyExtensionName:
      return "MetalSurfaceEmptyExtensionName";
    case Refusal::MissingKhrSurface:
      return "MetalSurfaceMissingKhrSurface";
    case Refusal::MissingExtMetalSurface:
      return "MetalSurfaceMissingExtMetalSurface";
    case Refusal::MissingKhrSwapchain:
      return "MetalSurfaceMissingKhrSwapchain";
    case Refusal::NullMetalLayer:
      return "MetalSurfaceNullMetalLayer";
    case Refusal::ZeroLogicalWidth:
      return "MetalSurfaceZeroLogicalWidth";
    case Refusal::ZeroLogicalHeight:
      return "MetalSurfaceZeroLogicalHeight";
    case Refusal::InvalidContentsScale:
      return "MetalSurfaceInvalidContentsScale";
    case Refusal::DrawableSizeMismatch:
      return "MetalSurfaceDrawableSizeMismatch";
    case Refusal::DrawableSizeOverflow:
      return "MetalSurfaceDrawableSizeOverflow";
    case Refusal::EmptySurfaceFormatList:
      return "MetalSurfaceEmptySurfaceFormatList";
    case Refusal::NoSupportedSurfaceFormat:
      return "MetalSurfaceNoSupportedSurfaceFormat";
    case Refusal::InvalidFormatColorSpacePair:
      return "MetalSurfaceInvalidFormatColorSpacePair";
    case Refusal::MissingFifoPresentMode:
      return "MetalSurfaceMissingFifoPresentMode";
    case Refusal::ZeroDesiredExtent:
      return "MetalSurfaceZeroDesiredExtent";
    case Refusal::InvalidExtentCaps:
      return "MetalSurfaceInvalidExtentCaps";
    case Refusal::InvalidImageCountCaps:
      return "MetalSurfaceInvalidImageCountCaps";
    case Refusal::MissingColorAttachmentUsage:
      return "MetalSurfaceMissingColorAttachmentUsage";
    case Refusal::UnsupportedSurfaceTransform:
      return "MetalSurfaceUnsupportedSurfaceTransform";
    case Refusal::UnsupportedCompositeAlpha:
      return "MetalSurfaceUnsupportedCompositeAlpha";
  }
  return "MetalSurfaceUnknownRefusal";
}

// ---- 1. Extension probe ----------------------------
struct ExtensionProbe {
  std::vector<std::string> instance_extensions;
  std::vector<std::string> device_extensions;
};

struct ProbeResult {
  bool ok = false;
  bool has_khr_surface = false;
  bool has_ext_metal_surface = false;
  bool has_khr_swapchain = false;
  Refusal refusal = Refusal::None;
  std::string message;
};

inline bool list_contains(
    const std::vector<std::string>& list, const char* name) {
  for (const std::string& entry : list) {
    if (entry == name) return true;
  }
  return false;
}

inline ProbeResult evaluate_extension_probe(
    const ExtensionProbe& probe) {
  ProbeResult result;
  for (const std::string& entry : probe.instance_extensions) {
    if (entry.empty()) {
      result.refusal = Refusal::EmptyExtensionName;
      result.message =
          "MetalSurfaceEmptyExtensionName: instance "
          "extension list contains an empty name";
      return result;
    }
  }
  for (const std::string& entry : probe.device_extensions) {
    if (entry.empty()) {
      result.refusal = Refusal::EmptyExtensionName;
      result.message =
          "MetalSurfaceEmptyExtensionName: device "
          "extension list contains an empty name";
      return result;
    }
  }
  result.has_khr_surface = list_contains(
      probe.instance_extensions, kKhrSurfaceExtension);
  result.has_ext_metal_surface = list_contains(
      probe.instance_extensions, kExtMetalSurfaceExtension);
  result.has_khr_swapchain = list_contains(
      probe.device_extensions, kKhrSwapchainExtension);
  if (!result.has_khr_surface) {
    result.refusal = Refusal::MissingKhrSurface;
    result.message =
        "MetalSurfaceMissingKhrSurface: VK_KHR_surface "
        "not in instance extensions; no surface can be "
        "created";
    return result;
  }
  if (!result.has_ext_metal_surface) {
    result.refusal = Refusal::MissingExtMetalSurface;
    result.message =
        "MetalSurfaceMissingExtMetalSurface: "
        "VK_EXT_metal_surface not in instance "
        "extensions; refusing to fall back to another "
        "surface type over the CAMetalLayer";
    return result;
  }
  if (!result.has_khr_swapchain) {
    result.refusal = Refusal::MissingKhrSwapchain;
    result.message =
        "MetalSurfaceMissingKhrSwapchain: "
        "VK_KHR_swapchain not in device extensions; "
        "surface without swapchain is not wired";
    return result;
  }
  result.ok = true;
  result.message =
      "VK_KHR_surface + VK_EXT_metal_surface + "
      "VK_KHR_swapchain present (probe model only; no "
      "surface created, Mac run NOT_VERIFIED)";
  return result;
}

inline std::vector<std::string>
required_instance_extensions() {
  return {kKhrSurfaceExtension, kExtMetalSurfaceExtension};
}
inline std::vector<std::string> required_device_extensions() {
  return {kKhrSwapchainExtension};
}

// ---- 2. Create-parameter validation ----------------
struct CreateParams {
  // CAMetalLayer* (VkMetalSurfaceCreateInfoEXT.pLayer).
  // Opaque here; ownership stays with the Cocoa window.
  const void* metal_layer = nullptr;
  std::uint32_t logical_width = 0;   // points
  std::uint32_t logical_height = 0;  // points
  double contents_scale = 1.0;       // CAMetalLayer.contentsScale
  // Drawable size in pixels; 0 means "derive from
  // logical size * contents_scale".
  std::uint32_t drawable_width = 0;
  std::uint32_t drawable_height = 0;
};

struct CreateValidation {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  std::uint32_t drawable_width = 0;
  std::uint32_t drawable_height = 0;
  // Fields the APPLE-only code will copy into
  // VkMetalSurfaceCreateInfoEXT verbatim.
  std::int32_t s_type = kMetalSurfaceCreateInfoSType;
  std::uint32_t flags = 0;  // no flags defined by the extension
};

inline CreateValidation validate_create_params(
    const CreateParams& params) {
  CreateValidation result;
  if (params.metal_layer == nullptr) {
    result.refusal = Refusal::NullMetalLayer;
    result.message =
        "MetalSurfaceNullMetalLayer: CAMetalLayer "
        "pointer (pLayer) is null";
    return result;
  }
  if (params.logical_width == 0) {
    result.refusal = Refusal::ZeroLogicalWidth;
    result.message =
        "MetalSurfaceZeroLogicalWidth: logical width "
        "must be > 0 points";
    return result;
  }
  if (params.logical_height == 0) {
    result.refusal = Refusal::ZeroLogicalHeight;
    result.message =
        "MetalSurfaceZeroLogicalHeight: logical height "
        "must be > 0 points";
    return result;
  }
  if (!std::isfinite(params.contents_scale) ||
      params.contents_scale <= 0.0 ||
      params.contents_scale > 4.0) {
    result.refusal = Refusal::InvalidContentsScale;
    result.message =
        "MetalSurfaceInvalidContentsScale: "
        "contentsScale must be finite and in (0, 4]";
    return result;
  }
  const double derived_w =
      static_cast<double>(params.logical_width) *
      params.contents_scale;
  const double derived_h =
      static_cast<double>(params.logical_height) *
      params.contents_scale;
  if (derived_w > 4294967295.0 || derived_h > 4294967295.0) {
    result.refusal = Refusal::DrawableSizeOverflow;
    result.message =
        "MetalSurfaceDrawableSizeOverflow: logical "
        "size * contentsScale exceeds uint32 drawable "
        "extent";
    return result;
  }
  const std::uint32_t expect_w = static_cast<std::uint32_t>(
      std::llround(derived_w));
  const std::uint32_t expect_h = static_cast<std::uint32_t>(
      std::llround(derived_h));
  if (expect_w == 0 || expect_h == 0) {
    result.refusal = Refusal::DrawableSizeMismatch;
    result.message =
        "MetalSurfaceDrawableSizeMismatch: derived "
        "drawable size rounds to zero pixels";
    return result;
  }
  auto agrees = [](std::uint32_t supplied,
                   std::uint32_t expected) {
    if (supplied == 0) return true;  // derive
    const std::uint32_t diff = supplied > expected
                                   ? supplied - expected
                                   : expected - supplied;
    return diff <= 1;  // rounding tolerance, one pixel
  };
  if (!agrees(params.drawable_width, expect_w) ||
      !agrees(params.drawable_height, expect_h)) {
    result.refusal = Refusal::DrawableSizeMismatch;
    result.message =
        "MetalSurfaceDrawableSizeMismatch: supplied "
        "drawable size disagrees with logical size * "
        "contentsScale by more than one pixel";
    return result;
  }
  result.ok = true;
  result.drawable_width = params.drawable_width != 0
                              ? params.drawable_width
                              : expect_w;
  result.drawable_height = params.drawable_height != 0
                               ? params.drawable_height
                               : expect_h;
  result.message =
      "create parameters valid (data layer only; "
      "vkCreateMetalSurfaceEXT not called, Mac run "
      "NOT_VERIFIED)";
  return result;
}

// ---- 3. Swapchain choice ---------------------------
struct SurfaceFormat {
  std::int32_t format = kFormatUndefined;
  std::int32_t color_space = kColorSpaceSrgbNonlinear;
};

struct SurfaceCaps {
  std::uint32_t min_image_count = 0;
  std::uint32_t max_image_count = 0;  // 0 = no limit
  std::uint32_t current_extent_width = kExtentUndefined;
  std::uint32_t current_extent_height = kExtentUndefined;
  std::uint32_t min_extent_width = 1;
  std::uint32_t min_extent_height = 1;
  std::uint32_t max_extent_width = 0;
  std::uint32_t max_extent_height = 0;
  std::uint32_t supported_transforms = 0;
  std::uint32_t supported_composite_alpha = 0;
  std::uint32_t supported_usage_flags = 0;
};

struct SwapchainPrefs {
  std::uint32_t desired_width = 0;   // drawable pixels
  std::uint32_t desired_height = 0;
  std::uint32_t desired_image_count = 0;  // 0 = min + 1
  bool prefer_mailbox = false;
};

struct SwapchainChoice {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  SurfaceFormat surface_format{};
  std::int32_t present_mode = kPresentModeFifo;
  std::uint32_t extent_width = 0;
  std::uint32_t extent_height = 0;
  bool extent_clamped = false;
  bool extent_from_current = false;
  std::uint32_t image_count = 0;
  bool image_count_clamped = false;
  std::uint32_t image_usage = kImageUsageColorAttachmentBit;
  std::uint32_t pre_transform = kTransformIdentityBit;
  std::uint32_t composite_alpha = kCompositeAlphaOpaqueBit;
};

// A format/colorspace pair this layer is willing to
// present through a CAMetalLayer: the four 8-bit
// RGBA/BGRA UNORM/SRGB formats with the sRGB
// nonlinear colorspace (UNORM + sRGB-nonlinear is
// the pairing MoltenVK reports for BGRA8Unorm
// drawables; the engine does its own sRGB encode).
inline bool format_pair_supported(const SurfaceFormat& pair) {
  if (pair.color_space != kColorSpaceSrgbNonlinear) {
    return false;
  }
  return pair.format == kFormatB8G8R8A8Unorm ||
         pair.format == kFormatB8G8R8A8Srgb ||
         pair.format == kFormatR8G8B8A8Unorm ||
         pair.format == kFormatR8G8B8A8Srgb;
}

inline SwapchainChoice choose_swapchain(
    const std::vector<SurfaceFormat>& formats,
    const std::vector<std::int32_t>& present_modes,
    const SurfaceCaps& caps, const SwapchainPrefs& prefs) {
  SwapchainChoice result;
  auto refuse = [&result](Refusal refusal,
                          const std::string& message) {
    result.ok = false;
    result.refusal = refusal;
    result.message = message;
    result.extent_width = 0;
    result.extent_height = 0;
    result.image_count = 0;
    return result;
  };
  if (formats.empty()) {
    return refuse(
        Refusal::EmptySurfaceFormatList,
        "MetalSurfaceEmptySurfaceFormatList: driver "
        "reported no surface formats");
  }
  // Preference order, BGRA8Unorm first (CAMetalLayer
  // drawable format), all with sRGB nonlinear.
  const SurfaceFormat preference[] = {
      {kFormatB8G8R8A8Unorm, kColorSpaceSrgbNonlinear},
      {kFormatB8G8R8A8Srgb, kColorSpaceSrgbNonlinear},
      {kFormatR8G8B8A8Unorm, kColorSpaceSrgbNonlinear},
      {kFormatR8G8B8A8Srgb, kColorSpaceSrgbNonlinear},
  };
  bool any_format = formats.size() == 1 &&
                    formats[0].format == kFormatUndefined;
  bool found = false;
  if (any_format) {
    result.surface_format = preference[0];
    found = true;
  } else {
    for (const SurfaceFormat& want : preference) {
      for (const SurfaceFormat& have : formats) {
        if (have.format == want.format &&
            have.color_space == want.color_space) {
          result.surface_format = want;
          found = true;
          break;
        }
      }
      if (found) break;
    }
  }
  if (!found) {
    // Distinguish "reported pairs exist but none is a
    // legal CAMetalLayer pairing" for the message.
    bool any_legal_pair = false;
    for (const SurfaceFormat& have : formats) {
      if (format_pair_supported(have)) any_legal_pair = true;
    }
    if (!any_legal_pair) {
      return refuse(
          Refusal::InvalidFormatColorSpacePair,
          "MetalSurfaceInvalidFormatColorSpacePair: no "
          "reported format/colorspace pair is a "
          "supported BGRA8/RGBA8 UNORM/SRGB + "
          "VK_COLOR_SPACE_SRGB_NONLINEAR_KHR pairing");
    }
    return refuse(
        Refusal::NoSupportedSurfaceFormat,
        "MetalSurfaceNoSupportedSurfaceFormat: "
        "preferred formats not reported by the driver");
  }
  bool has_fifo = false;
  bool has_mailbox = false;
  for (std::int32_t mode : present_modes) {
    if (mode == kPresentModeFifo) has_fifo = true;
    if (mode == kPresentModeMailbox) has_mailbox = true;
  }
  if (!has_fifo) {
    return refuse(
        Refusal::MissingFifoPresentMode,
        "MetalSurfaceMissingFifoPresentMode: "
        "VK_PRESENT_MODE_FIFO_KHR not reported "
        "(VK_KHR_swapchain mandates FIFO support)");
  }
  result.present_mode =
      (prefs.prefer_mailbox && has_mailbox)
          ? kPresentModeMailbox
          : kPresentModeFifo;
  if (prefs.desired_width == 0 || prefs.desired_height == 0) {
    return refuse(
        Refusal::ZeroDesiredExtent,
        "MetalSurfaceZeroDesiredExtent: desired "
        "swapchain extent must be > 0 in both axes");
  }
  if (caps.min_extent_width == 0 ||
      caps.min_extent_height == 0 ||
      caps.max_extent_width < caps.min_extent_width ||
      caps.max_extent_height < caps.min_extent_height) {
    return refuse(
        Refusal::InvalidExtentCaps,
        "MetalSurfaceInvalidExtentCaps: capability "
        "extent range is empty or inverted");
  }
  const bool current_defined =
      caps.current_extent_width != kExtentUndefined &&
      caps.current_extent_height != kExtentUndefined;
  if (current_defined) {
    if (caps.current_extent_width == 0 ||
        caps.current_extent_height == 0) {
      return refuse(
          Refusal::InvalidExtentCaps,
          "MetalSurfaceInvalidExtentCaps: defined "
          "currentExtent is zero in an axis");
    }
    result.extent_width = caps.current_extent_width;
    result.extent_height = caps.current_extent_height;
    result.extent_from_current = true;
    result.extent_clamped =
        result.extent_width != prefs.desired_width ||
        result.extent_height != prefs.desired_height;
  } else {
    auto clamp_axis = [](std::uint32_t value,
                         std::uint32_t lo, std::uint32_t hi) {
      if (value < lo) return lo;
      if (value > hi) return hi;
      return value;
    };
    result.extent_width = clamp_axis(
        prefs.desired_width, caps.min_extent_width,
        caps.max_extent_width);
    result.extent_height = clamp_axis(
        prefs.desired_height, caps.min_extent_height,
        caps.max_extent_height);
    result.extent_clamped =
        result.extent_width != prefs.desired_width ||
        result.extent_height != prefs.desired_height;
  }
  if (caps.min_image_count == 0 ||
      (caps.max_image_count != 0 &&
       caps.max_image_count < caps.min_image_count)) {
    return refuse(
        Refusal::InvalidImageCountCaps,
        "MetalSurfaceInvalidImageCountCaps: "
        "minImageCount is zero or maxImageCount is "
        "below it");
  }
  std::uint32_t wanted = prefs.desired_image_count != 0
                             ? prefs.desired_image_count
                             : caps.min_image_count + 1;
  std::uint32_t count = wanted;
  if (count < caps.min_image_count) {
    count = caps.min_image_count;
  }
  if (caps.max_image_count != 0 &&
      count > caps.max_image_count) {
    count = caps.max_image_count;
  }
  result.image_count = count;
  result.image_count_clamped = count != wanted;
  if ((caps.supported_usage_flags &
       kImageUsageColorAttachmentBit) == 0) {
    return refuse(
        Refusal::MissingColorAttachmentUsage,
        "MetalSurfaceMissingColorAttachmentUsage: "
        "VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT not in "
        "supportedUsageFlags");
  }
  if ((caps.supported_transforms & kTransformIdentityBit) ==
      0) {
    return refuse(
        Refusal::UnsupportedSurfaceTransform,
        "MetalSurfaceUnsupportedSurfaceTransform: "
        "VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR not "
        "supported");
  }
  if ((caps.supported_composite_alpha &
       kCompositeAlphaOpaqueBit) == 0) {
    return refuse(
        Refusal::UnsupportedCompositeAlpha,
        "MetalSurfaceUnsupportedCompositeAlpha: "
        "VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR not "
        "supported");
  }
  result.ok = true;
  result.message =
      "swapchain choice valid (data layer only; no "
      "swapchain created, Mac run NOT_VERIFIED)";
  return result;
}

// ---- Whole plan ------------------------------------
struct SurfacePlan {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  ProbeResult probe;
  CreateValidation create;
  SwapchainChoice swapchain;
};

// Sequential: probe -> create params -> swapchain.
// Any refusal leaves ok=false and no half-built plan
// is presented as usable.
inline SurfacePlan plan_metal_surface(
    const ExtensionProbe& probe, const CreateParams& params,
    const std::vector<SurfaceFormat>& formats,
    const std::vector<std::int32_t>& present_modes,
    const SurfaceCaps& caps, const SwapchainPrefs& prefs) {
  SurfacePlan plan;
  plan.probe = evaluate_extension_probe(probe);
  if (!plan.probe.ok) {
    plan.refusal = plan.probe.refusal;
    plan.message = plan.probe.message;
    return plan;
  }
  plan.create = validate_create_params(params);
  if (!plan.create.ok) {
    plan.refusal = plan.create.refusal;
    plan.message = plan.create.message;
    return plan;
  }
  SwapchainPrefs effective = prefs;
  if (effective.desired_width == 0) {
    effective.desired_width = plan.create.drawable_width;
  }
  if (effective.desired_height == 0) {
    effective.desired_height = plan.create.drawable_height;
  }
  plan.swapchain =
      choose_swapchain(formats, present_modes, caps, effective);
  if (!plan.swapchain.ok) {
    plan.refusal = plan.swapchain.refusal;
    plan.message = plan.swapchain.message;
    return plan;
  }
  plan.ok = true;
  plan.message =
      "metal surface plan valid (data layer only; "
      "vkCreateMetalSurfaceEXT not called, no surface "
      "created on a Mac, real GPU NOT_VERIFIED)";
  return plan;
}

}  // namespace wf::render::metal91
