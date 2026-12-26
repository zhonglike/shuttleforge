#pragma once

// Shuttleforge ninety-second cut, B group
// (2026-12-26): RHI Cocoa swapchain wiring decision
// layer. The ninety-first cut landed the pure
// VK_EXT_metal_surface data layer
// (metal_surface91.h); this header is the thin,
// platform-independent decision the Vulkan RHI
// (src/rhi/vulkan_backend.cpp) consumes in its
// WindowBackend::Cocoa branch:
//
//   - Off APPLE the branch keeps refusing by the
//     pre-existing name CocoaMetalSurfaceNotWired
//     (window.h kCocoaMetalSurfaceNotWired; existing
//     tests pin that string), with
//     CocoaMetalSurfaceRequiresApple spelled out in
//     the message. No silent fallback to another
//     surface type, and the refusal wins over any
//     probe/parameter problem: off APPLE there is no
//     CAMetalLayer to validate against.
//   - On APPLE the enabled instance/device extension
//     lists (enumerated and enabled at device
//     creation) go through the metal91 extension
//     probe: VK_KHR_surface + VK_EXT_metal_surface +
//     VK_KHR_swapchain must all be present, each
//     absence refusing by its metal91 name, never a
//     fallback.
//   - The create parameters (CAMetalLayer pointer
//     from Window::native_window(), logical size
//     from width()/height(), contentsScale from
//     dpi_scale()) go through metal91 validation:
//     null layer, zero logical size and non-finite /
//     out-of-range scale each refuse by name.
//   - Only then may the APPLE-only code load
//     vkCreateMetalSurfaceEXT via
//     vkGetInstanceProcAddr and call it; a missing
//     function pointer refuses by name
//     (CocoaMetalSurfaceCreateFunctionMissing) and a
//     failing call surfaces through vk_error.
//
// Swapchain format/present/extent choice is NOT
// gated here: the shared build_swapchain re-chooses
// with its own long-standing preference (sRGB BGRA8/
// RGBA8 first, FIFO hard-coded, color-attachment +
// transfer-src usage, preTransform =
// caps.currentTransform, opaque composite alpha
// unchecked), which conflicts with metal91
// choose_swapchain (BGRA8 UNORM first, identity
// transform and opaque alpha required by name).
// Unifying the two would change every backend's
// swapchain choice, so this cut wires surface
// creation to the decision layer and leaves the
// conflict explicit in vulkan_backend.cpp instead of
// refusing Mac paths build_swapchain would accept.
//
// Caliber, in plain fields: no surface has been
// created on a Mac, Mac real-machine run is
// NOT_VERIFIED (the preparation VM has no Mac;
// llvmpipe software rendering is not a substitute),
// and real GPU is NOT_VERIFIED. A3 stays
// unauthorized. carrier 0/4, template 0/7,
// READY NONE, formal_assets=0.

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/metal_surface91.h"

namespace wf::render::cocoa92 {

inline constexpr bool kCocoaSurfaceCreatedOnMac = false;
inline constexpr bool kRealMacRunVerified = false;
inline constexpr bool kRealGpuVerified = false;

// Kept identical to window.h
// kCocoaMetalSurfaceNotWired so the non-APPLE RHI
// refusal keeps its pre-existing name; the test TU
// cross-checks the two strings.
inline constexpr const char* kRefusalNonApple =
    "CocoaMetalSurfaceNotWired";
inline constexpr const char* kRefusalRequiresApple =
    "CocoaMetalSurfaceRequiresApple";
inline constexpr const char* kRefusalCreateFunctionMissing =
    "CocoaMetalSurfaceCreateFunctionMissing";

enum class Route { Refused, CreateMetalSurface };

struct Decision {
  Route route = Route::Refused;
  // Empty only when route == CreateMetalSurface.
  std::string refusal_name;
  std::string message;
  metal91::ProbeResult probe;
  metal91::CreateValidation create;
  // Drawable pixels derived by metal91 validation
  // (logical size * contentsScale); 0 when refused.
  std::uint32_t drawable_width = 0;
  std::uint32_t drawable_height = 0;

  bool proceed() const {
    return route == Route::CreateMetalSurface;
  }
};

// Enabled (not merely enumerated) extension names:
// vkCreateMetalSurfaceEXT is only valid when
// VK_EXT_metal_surface was enabled at instance
// creation, so the RHI records what it enabled and
// probes that list.
inline metal91::ExtensionProbe make_probe(
    std::vector<std::string> enabled_instance_extensions,
    std::vector<std::string> enabled_device_extensions) {
  metal91::ExtensionProbe probe;
  probe.instance_extensions =
      std::move(enabled_instance_extensions);
  probe.device_extensions =
      std::move(enabled_device_extensions);
  return probe;
}

// Drawable size is derived (0 = derive) from the
// logical size and contentsScale; the Cocoa window
// owns the CAMetalLayer and its drawableSize.
inline metal91::CreateParams make_create_params(
    const void* metal_layer, std::uint32_t logical_width,
    std::uint32_t logical_height, double contents_scale) {
  metal91::CreateParams params;
  params.metal_layer = metal_layer;
  params.logical_width = logical_width;
  params.logical_height = logical_height;
  params.contents_scale = contents_scale;
  params.drawable_width = 0;
  params.drawable_height = 0;
  return params;
}

inline Decision decide_cocoa_rhi(
    bool platform_apple,
    const metal91::ExtensionProbe& probe_input,
    const metal91::CreateParams& params) {
  Decision decision;
  if (!platform_apple) {
    decision.refusal_name = kRefusalNonApple;
    decision.message =
        std::string(kRefusalNonApple) + " (" +
        kRefusalRequiresApple +
        "): VK_EXT_metal_surface over CAMetalLayer is "
        "APPLE-only; this build is not APPLE, refusing "
        "instead of falling back to another surface "
        "type; Mac run NOT_VERIFIED, real GPU "
        "NOT_VERIFIED";
    return decision;
  }
  decision.probe =
      metal91::evaluate_extension_probe(probe_input);
  if (!decision.probe.ok) {
    decision.refusal_name =
        metal91::refusal_name(decision.probe.refusal);
    decision.message = decision.probe.message;
    return decision;
  }
  decision.create = metal91::validate_create_params(params);
  if (!decision.create.ok) {
    decision.refusal_name =
        metal91::refusal_name(decision.create.refusal);
    decision.message = decision.create.message;
    return decision;
  }
  decision.route = Route::CreateMetalSurface;
  decision.drawable_width = decision.create.drawable_width;
  decision.drawable_height = decision.create.drawable_height;
  decision.message =
      "proceed to vkCreateMetalSurfaceEXT over "
      "CAMetalLayer (APPLE only; surface not yet "
      "created, Mac run NOT_VERIFIED, real GPU "
      "NOT_VERIFIED)";
  return decision;
}

}  // namespace wf::render::cocoa92
