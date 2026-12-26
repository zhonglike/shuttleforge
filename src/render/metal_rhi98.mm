// Shuttleforge ninety-eighth cut, B group (X4,
// 2026-12-26): native Metal RHI skeleton, first
// step (design doc docs/design/
// METAL_COMPATIBILITY.md section 4, block B1
// device/queue). The pure data model lives in
// include/weftforge/render/metal_rhi98.h; this TU
// defines its one native entry point,
// probe_native_metal_device_queue().
//
// APPLE branch: reads the system default MTLDevice
// into a DeviceDesc, validates it with the data
// model, creates one MTLCommandQueue from the
// validated queue-family description
// (MTLCommandQueueDescriptor.maxCommandBufferCount
// + label) and takes one MTLCommandBuffer from it,
// reporting its status. It does not encode, commit,
// present or draw anything: no drawable, no frame,
// no claim of a rendered pixel. Objects are held
// only for the duration of the probe under ARC
// (CMake registers this TU APPLE-only with
// -fobjc-arc, linking Foundation + Metal, mirroring
// src/editor/cocoa_window.mm).
//
// Non-Apple branch: the same symbol compiles as
// plain C++ and returns the named
// MetalRhiNativeUnavailableNonApple refusal. It is
// never a silent stub that pretends a device
// exists, and an invalid queue description refuses
// first on every platform.
//
// Caliber: the preparation VM has no Mac and no
// Xcode, so compilation of the APPLE branch and
// every real-device behaviour here are
// NOT_VERIFIED, statically checked only
// (tools/metal-rhi98/verify_metal_rhi98.py). Mac
// real-machine run NOT_VERIFIED, real GPU
// NOT_VERIFIED. Nothing in this file claims a
// device was created on a Mac, a drawable was
// presented, or a frame was submitted. A3 stays
// unauthorized, AiPolicy not widened. carrier 0/4,
// template 0/7, READY NONE, formal_assets=0.

#if defined(__APPLE__)
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#endif

#include "weftforge/render/metal_rhi98.h"

namespace wf::render::metal98 {

#if defined(__APPLE__)

namespace {

DeviceLocation map_location(MTLDeviceLocation location) {
  switch (location) {
    case MTLDeviceLocationBuiltIn:
      return DeviceLocation::BuiltIn;
    case MTLDeviceLocationSlot:
      return DeviceLocation::Slot;
    case MTLDeviceLocationExternal:
      return DeviceLocation::External;
    case MTLDeviceLocationUnspecified:
      return DeviceLocation::Unspecified;
  }
  return DeviceLocation::Unspecified;
}

NativeMetalProbe probe_refused(Refusal refusal,
                               const std::string& detail) {
  NativeMetalProbe out;
  out.compiled_with_apple = true;
  out.refusal = refusal;
  out.message =
      std::string(refusal_name(refusal)) + ": " + detail;
  return out;
}

}  // namespace

NativeMetalProbe probe_native_metal_device_queue(
    const QueueFamilyDesc& queue_family) {
  const Validation family = validate_queue_family(queue_family);
  if (!family.ok) {
    return probe_refused(family.refusal, family.message);
  }

  @autoreleasepool {
    id<MTLDevice> device = MTLCreateSystemDefaultDevice();
    if (device == nil) {
      return probe_refused(
          Refusal::NativeMetalDeviceUnavailable,
          "MTLCreateSystemDefaultDevice returned nil; "
          "no Metal device on this machine");
    }

    NativeMetalProbe out;
    out.compiled_with_apple = true;
    out.device_created = true;
    out.device.name =
        device.name != nil ? [device.name UTF8String] : "";
    out.device.registry_id =
        static_cast<std::uint64_t>(device.registryID);
    out.device.location = map_location(device.location);
    out.device.is_low_power = device.isLowPower == YES;
    out.device.is_headless = device.isHeadless == YES;
    out.device.is_removable = device.isRemovable == YES;
    out.device.has_unified_memory =
        device.hasUnifiedMemory == YES;
    out.device.recommended_max_working_set_bytes =
        static_cast<std::uint64_t>(
            device.recommendedMaxWorkingSetSize);
    out.device.max_buffer_length =
        static_cast<std::uint64_t>(device.maxBufferLength);
    out.device.max_threads_per_threadgroup =
        static_cast<std::uint32_t>(
            device.maxThreadsPerThreadgroup.width);

    const Validation desc = validate_device_desc(out.device);
    if (!desc.ok) {
      out.refusal = desc.refusal;
      out.message = desc.message;
      return out;
    }

    MTLCommandQueueDescriptor* descriptor =
        [[MTLCommandQueueDescriptor alloc] init];
    descriptor.maxCommandBufferCount =
        queue_family.max_command_buffers;
    if (!queue_family.label.empty()) {
      descriptor.label = [NSString
          stringWithUTF8String:queue_family.label.c_str()];
    }
    id<MTLCommandQueue> queue =
        [device newCommandQueueWithDescriptor:descriptor];
    if (queue == nil) {
      out.refusal = Refusal::NativeMetalQueueCreationFailed;
      out.message =
          "MetalRhiNativeMetalQueueCreationFailed: "
          "newCommandQueueWithDescriptor returned nil";
      return out;
    }
    out.queue_created = true;

    id<MTLCommandBuffer> command_buffer =
        [queue commandBuffer];
    if (command_buffer == nil) {
      out.refusal =
          Refusal::NativeMetalCommandBufferCreationFailed;
      out.message =
          "MetalRhiNativeMetalCommandBufferCreationFailed"
          ": commandBuffer returned nil";
      return out;
    }
    out.command_buffer_created = true;
    out.has_command_buffer_status = true;
    out.command_buffer_status =
        static_cast<std::uint32_t>(command_buffer.status);
    // Deliberately no encoding, no commit, no
    // presentDrawable in this step: the command
    // buffer is released uncommitted with the pool.
    out.command_buffer_committed = false;
    out.ok = true;
    out.message =
        "MTLDevice + MTLCommandQueue + uncommitted "
        "MTLCommandBuffer created (skeleton probe "
        "only; nothing encoded, committed or "
        "presented; Mac run NOT_VERIFIED until a real "
        "Mac build executes this)";
    return out;
  }
}

#else  // !defined(__APPLE__)

NativeMetalProbe probe_native_metal_device_queue(
    const QueueFamilyDesc& queue_family) {
  NativeMetalProbe out;
  out.compiled_with_apple = false;
  const Validation family = validate_queue_family(queue_family);
  if (!family.ok) {
    out.refusal = family.refusal;
    out.message = family.message;
    return out;
  }
  out.refusal = Refusal::NativeUnavailableNonApple;
  out.message =
      "MetalRhiNativeUnavailableNonApple: native Metal "
      "RHI requires an Apple platform; no MTLDevice "
      "exists here and none is simulated (Mac run "
      "NOT_VERIFIED, real GPU NOT_VERIFIED)";
  return out;
}

#endif  // defined(__APPLE__)

}  // namespace wf::render::metal98
