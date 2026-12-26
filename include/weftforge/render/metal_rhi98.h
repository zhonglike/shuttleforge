#pragma once

// Shuttleforge ninety-eighth cut, B group (X4,
// 2026-12-26): native Metal RHI, first step. The
// dual-track decision in
// docs/design/METAL_COMPATIBILITY.md is: short term
// MoltenVK (X3 registered the dependency, a33143e;
// not downloaded, not linked), long term a native
// Metal backend under the RHI abstraction (design
// doc section 4, block B1 device/queue/present).
// This header is the pure, platform-independent
// data model that the APPLE-only Objective-C++
// skeleton (src/render/metal_rhi98.mm) consumes:
//
//   1. Device description + deterministic selection:
//      an observed-device record mirroring the
//      MTLDevice properties the skeleton reads
//      (name, registryID, location, lowPower,
//      headless, removable, hasUnifiedMemory,
//      recommendedMaxWorkingSetSize, maxBufferLength,
//      maxThreadsPerThreadgroup), validated by name,
//      and a scoring selection over candidates that
//      refuses by name instead of half-selecting.
//   2. Queue-family model: Metal has no Vulkan-style
//      queue families -- one MTLCommandQueue accepts
//      render, compute and blit encoders and presents
//      drawables. The model therefore describes
//      capability-bearing families for the RHI
//      abstraction, with one canonical unified Metal
//      family, and plans concrete queues
//      deterministically (labels, per-queue
//      maxCommandBufferCount for
//      MTLCommandQueueDescriptor).
//   3. Command-buffer state machine: Created ->
//      Recording -> Encoded -> Enqueued -> Committed
//      -> Scheduled -> Completed/Error -> Retired,
//      mirroring MTLCommandBufferStatus
//      (NotEnqueued/Enqueued/Committed/Scheduled/
//      Completed/Error) with the engine-side
//      recording phase made explicit. At most one
//      encoder is open at a time, presentDrawable is
//      modelled before commit only, a command buffer
//      is single-use (no reset/reuse, matching Metal:
//      a committed MTLCommandBuffer cannot be
//      re-encoded), and every illegal transition
//      refuses by name with the state and counters
//      unchanged -- never a half transition. A
//      per-queue submission model adds contiguous
//      sequence numbers and a completion watermark.
//   4. Generational resource handles: typed handles
//      (kind/index/generation, packable into 64 bits)
//      over a deterministic slot registry. Freed
//      slots are reused lowest-index-first with the
//      generation bumped, so a stale handle refuses
//      by name (stale generation / already freed /
//      wrong kind / unknown index) instead of
//      aliasing a live resource. Generation overflow
//      retires the slot permanently.
//
// This header includes no Metal, Cocoa or Vulkan
// header, so it stays self-contained on every
// platform. The only native entry point,
// probe_native_metal_device_queue(), is declared
// here and defined in src/render/metal_rhi98.mm
// under #if defined(__APPLE__); on other platforms
// the same symbol compiles to a named unavailable
// refusal. The skeleton creates a device, a queue
// and one uncommitted command buffer on Apple
// platforms; it does not encode, commit, present
// or draw anything.
//
// Caliber, in plain fields: kMetalDeviceCreatedOnMac,
// kRealMacRunVerified and kRealGpuVerified stay
// false. No MTLDevice has been created on a Mac by
// this code, no drawable has been presented, and
// real GPU is NOT_VERIFIED (the preparation VM has
// no Mac, no Xcode and no real GPU; llvmpipe
// software rendering is not a substitute). Mac
// compilation of the .mm skeleton is likewise
// NOT_VERIFIED until a real Mac build runs. A3
// stays unauthorized, AiPolicy not widened.
// carrier 0/4, template 0/7, READY NONE,
// formal_assets=0.

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace wf::render::metal98 {

inline constexpr bool kMetalDeviceCreatedOnMac = false;
inline constexpr bool kRealMacRunVerified = false;
inline constexpr bool kRealGpuVerified = false;

inline constexpr bool kPlatformIsApple =
#if defined(__APPLE__)
    true;
#else
    false;
#endif

// ---- Named refusals --------------------------------
enum class Refusal {
  None,
  // Device description / selection.
  EmptyDeviceName,
  DeviceNameTooLong,
  ZeroRegistryId,
  InvalidDeviceLocation,
  ZeroMaxBufferLength,
  ZeroMaxThreadsPerThreadgroup,
  NoDeviceCandidates,
  DuplicateRegistryId,
  NoDeviceMeetsRequirements,
  // Queue families / planning.
  NoQueueFamilies,
  DuplicateQueueFamilyIndex,
  QueueFamilyNoCapabilities,
  UnknownQueueCapabilityBits,
  ZeroQueueCount,
  QueueCountTooLarge,
  ZeroMaxCommandBuffers,
  MaxCommandBuffersTooLarge,
  QueueLabelTooLong,
  DuplicateQueueLabel,
  NoRenderQueueFamily,
  NoPresentQueueFamily,
  TooManyQueuesTotal,
  // Command buffer / submission ordering.
  ZeroCommandBufferId,
  InvalidEncoderKind,
  EncoderAlreadyOpen,
  NoEncoderOpen,
  EnqueueWithOpenEncoder,
  PresentWithOpenEncoder,
  PresentAfterCommit,
  ZeroDrawableId,
  DuplicateDrawablePresent,
  CommitWithOpenEncoder,
  CommitWithoutEncoding,
  ZeroErrorCode,
  RetireBeforeTerminal,
  CommandBufferNotReusable,
  IllegalCommandBufferTransition,
  ZeroSubmissionSequence,
  SubmissionSequenceGap,
  DuplicateSubmissionSequence,
  CompletionOfUnsubmittedSequence,
  DuplicateCompletionSequence,
  // Generational resource handles.
  InvalidResourceKind,
  InvalidHandle,
  UnknownHandleIndex,
  StaleHandleGeneration,
  HandleAlreadyFreed,
  WrongResourceKind,
  ZeroRegistryCapacity,
  RegistryCapacityExhausted,
  // Native bridge.
  NativeUnavailableNonApple,
  NativeMetalDeviceUnavailable,
  NativeMetalQueueCreationFailed,
  NativeMetalCommandBufferCreationFailed,
};

inline const char* refusal_name(Refusal r) {
  switch (r) {
    case Refusal::None: return "None";
    case Refusal::EmptyDeviceName:
      return "MetalRhiEmptyDeviceName";
    case Refusal::DeviceNameTooLong:
      return "MetalRhiDeviceNameTooLong";
    case Refusal::ZeroRegistryId:
      return "MetalRhiZeroRegistryId";
    case Refusal::InvalidDeviceLocation:
      return "MetalRhiInvalidDeviceLocation";
    case Refusal::ZeroMaxBufferLength:
      return "MetalRhiZeroMaxBufferLength";
    case Refusal::ZeroMaxThreadsPerThreadgroup:
      return "MetalRhiZeroMaxThreadsPerThreadgroup";
    case Refusal::NoDeviceCandidates:
      return "MetalRhiNoDeviceCandidates";
    case Refusal::DuplicateRegistryId:
      return "MetalRhiDuplicateRegistryId";
    case Refusal::NoDeviceMeetsRequirements:
      return "MetalRhiNoDeviceMeetsRequirements";
    case Refusal::NoQueueFamilies:
      return "MetalRhiNoQueueFamilies";
    case Refusal::DuplicateQueueFamilyIndex:
      return "MetalRhiDuplicateQueueFamilyIndex";
    case Refusal::QueueFamilyNoCapabilities:
      return "MetalRhiQueueFamilyNoCapabilities";
    case Refusal::UnknownQueueCapabilityBits:
      return "MetalRhiUnknownQueueCapabilityBits";
    case Refusal::ZeroQueueCount:
      return "MetalRhiZeroQueueCount";
    case Refusal::QueueCountTooLarge:
      return "MetalRhiQueueCountTooLarge";
    case Refusal::ZeroMaxCommandBuffers:
      return "MetalRhiZeroMaxCommandBuffers";
    case Refusal::MaxCommandBuffersTooLarge:
      return "MetalRhiMaxCommandBuffersTooLarge";
    case Refusal::QueueLabelTooLong:
      return "MetalRhiQueueLabelTooLong";
    case Refusal::DuplicateQueueLabel:
      return "MetalRhiDuplicateQueueLabel";
    case Refusal::NoRenderQueueFamily:
      return "MetalRhiNoRenderQueueFamily";
    case Refusal::NoPresentQueueFamily:
      return "MetalRhiNoPresentQueueFamily";
    case Refusal::TooManyQueuesTotal:
      return "MetalRhiTooManyQueuesTotal";
    case Refusal::ZeroCommandBufferId:
      return "MetalRhiZeroCommandBufferId";
    case Refusal::InvalidEncoderKind:
      return "MetalRhiInvalidEncoderKind";
    case Refusal::EncoderAlreadyOpen:
      return "MetalRhiEncoderAlreadyOpen";
    case Refusal::NoEncoderOpen:
      return "MetalRhiNoEncoderOpen";
    case Refusal::EnqueueWithOpenEncoder:
      return "MetalRhiEnqueueWithOpenEncoder";
    case Refusal::PresentWithOpenEncoder:
      return "MetalRhiPresentWithOpenEncoder";
    case Refusal::PresentAfterCommit:
      return "MetalRhiPresentAfterCommit";
    case Refusal::ZeroDrawableId:
      return "MetalRhiZeroDrawableId";
    case Refusal::DuplicateDrawablePresent:
      return "MetalRhiDuplicateDrawablePresent";
    case Refusal::CommitWithOpenEncoder:
      return "MetalRhiCommitWithOpenEncoder";
    case Refusal::CommitWithoutEncoding:
      return "MetalRhiCommitWithoutEncoding";
    case Refusal::ZeroErrorCode:
      return "MetalRhiZeroErrorCode";
    case Refusal::RetireBeforeTerminal:
      return "MetalRhiRetireBeforeTerminal";
    case Refusal::CommandBufferNotReusable:
      return "MetalRhiCommandBufferNotReusable";
    case Refusal::IllegalCommandBufferTransition:
      return "MetalRhiIllegalCommandBufferTransition";
    case Refusal::ZeroSubmissionSequence:
      return "MetalRhiZeroSubmissionSequence";
    case Refusal::SubmissionSequenceGap:
      return "MetalRhiSubmissionSequenceGap";
    case Refusal::DuplicateSubmissionSequence:
      return "MetalRhiDuplicateSubmissionSequence";
    case Refusal::CompletionOfUnsubmittedSequence:
      return "MetalRhiCompletionOfUnsubmittedSequence";
    case Refusal::DuplicateCompletionSequence:
      return "MetalRhiDuplicateCompletionSequence";
    case Refusal::InvalidResourceKind:
      return "MetalRhiInvalidResourceKind";
    case Refusal::InvalidHandle:
      return "MetalRhiInvalidHandle";
    case Refusal::UnknownHandleIndex:
      return "MetalRhiUnknownHandleIndex";
    case Refusal::StaleHandleGeneration:
      return "MetalRhiStaleHandleGeneration";
    case Refusal::HandleAlreadyFreed:
      return "MetalRhiHandleAlreadyFreed";
    case Refusal::WrongResourceKind:
      return "MetalRhiWrongResourceKind";
    case Refusal::ZeroRegistryCapacity:
      return "MetalRhiZeroRegistryCapacity";
    case Refusal::RegistryCapacityExhausted:
      return "MetalRhiRegistryCapacityExhausted";
    case Refusal::NativeUnavailableNonApple:
      return "MetalRhiNativeUnavailableNonApple";
    case Refusal::NativeMetalDeviceUnavailable:
      return "MetalRhiNativeMetalDeviceUnavailable";
    case Refusal::NativeMetalQueueCreationFailed:
      return "MetalRhiNativeMetalQueueCreationFailed";
    case Refusal::NativeMetalCommandBufferCreationFailed:
      return "MetalRhiNativeMetalCommandBufferCreationFailed";
  }
  return "MetalRhiUnknownRefusal";
}

struct Validation {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
};

inline Validation refused(Refusal refusal,
                          const std::string& detail) {
  Validation out;
  out.ok = false;
  out.refusal = refusal;
  out.message = std::string(refusal_name(refusal)) + ": " +
                detail;
  return out;
}

inline Validation accepted(const std::string& message) {
  Validation out;
  out.ok = true;
  out.refusal = Refusal::None;
  out.message = message;
  return out;
}

// ---- 1. Device description + selection -------------
// Mirrors MTLDeviceLocation (BuiltIn / Slot /
// External / Unspecified). The .mm skeleton maps the
// real enum onto these values; raw NSUInteger values
// are not transcribed here, so nothing in this
// header depends on SDK constants that have not
// been checked on a Mac.
enum class DeviceLocation {
  BuiltIn,
  Slot,
  External,
  Unspecified,
};

inline const char* device_location_name(DeviceLocation loc) {
  switch (loc) {
    case DeviceLocation::BuiltIn: return "built-in";
    case DeviceLocation::Slot: return "slot";
    case DeviceLocation::External: return "external";
    case DeviceLocation::Unspecified: return "unspecified";
  }
  return "unknown";
}

// An observed device, as read from an MTLDevice by
// the skeleton (or supplied by a test fixture).
// recommended_max_working_set_bytes may be 0 =
// unknown; every other numeric field must be
// positive for a real device.
struct DeviceDesc {
  std::string name;  // MTLDevice.name
  std::uint64_t registry_id = 0;  // MTLDevice.registryID
  DeviceLocation location = DeviceLocation::Unspecified;
  bool is_low_power = false;       // MTLDevice.isLowPower
  bool is_headless = false;        // MTLDevice.isHeadless
  bool is_removable = false;       // MTLDevice.isRemovable
  bool has_unified_memory = false;  // hasUnifiedMemory
  std::uint64_t recommended_max_working_set_bytes = 0;
  std::uint64_t max_buffer_length = 0;  // maxBufferLength
  // maxThreadsPerThreadgroup.width.
  std::uint32_t max_threads_per_threadgroup = 0;
};

inline constexpr std::size_t kMaxDeviceNameLength = 256;

inline Validation validate_device_desc(const DeviceDesc& desc) {
  bool name_has_visible = false;
  for (char c : desc.name) {
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
      name_has_visible = true;
      break;
    }
  }
  if (!name_has_visible) {
    return refused(Refusal::EmptyDeviceName,
                   "MTLDevice name is empty or whitespace");
  }
  if (desc.name.size() > kMaxDeviceNameLength) {
    return refused(Refusal::DeviceNameTooLong,
                   "MTLDevice name exceeds 256 bytes");
  }
  if (desc.registry_id == 0) {
    return refused(Refusal::ZeroRegistryId,
                   "MTLDevice registryID must be non-zero");
  }
  switch (desc.location) {
    case DeviceLocation::BuiltIn:
    case DeviceLocation::Slot:
    case DeviceLocation::External:
    case DeviceLocation::Unspecified:
      break;
    default:
      return refused(Refusal::InvalidDeviceLocation,
                     "device location is not a known "
                     "MTLDeviceLocation value");
  }
  if (desc.max_buffer_length == 0) {
    return refused(Refusal::ZeroMaxBufferLength,
                   "MTLDevice maxBufferLength must be > 0");
  }
  if (desc.max_threads_per_threadgroup == 0) {
    return refused(
        Refusal::ZeroMaxThreadsPerThreadgroup,
        "MTLDevice maxThreadsPerThreadgroup.width must "
        "be > 0");
  }
  return accepted("device description valid (data layer "
                  "only; no MTLDevice created, Mac run "
                  "NOT_VERIFIED)");
}

struct DevicePrefs {
  bool prefer_low_power = false;
  bool require_unified_memory = false;
  bool exclude_headless = true;
  bool exclude_removable = false;
  // 0 = no minimum. An unknown working set (0 in the
  // description) never satisfies a positive minimum.
  std::uint64_t min_working_set_bytes = 0;
  std::uint64_t min_max_buffer_length = 0;
};

// Deterministic score; higher wins. Ties break on
// registry_id, then name, in select_device().
inline std::int64_t device_score(const DeviceDesc& desc,
                                 const DevicePrefs& prefs) {
  std::int64_t score = 0;
  if (desc.has_unified_memory) score += 100;
  if (desc.is_low_power) {
    score += prefs.prefer_low_power ? 40 : -10;
  }
  if (desc.is_headless) score -= 200;
  if (desc.is_removable) score -= 10;
  switch (desc.location) {
    case DeviceLocation::BuiltIn: score += 5; break;
    case DeviceLocation::External: score -= 5; break;
    case DeviceLocation::Slot: break;
    case DeviceLocation::Unspecified: break;
  }
  const std::uint64_t gib = 1024ull * 1024ull * 1024ull;
  if (desc.recommended_max_working_set_bytes >= 8 * gib) {
    score += 30;
  } else if (desc.recommended_max_working_set_bytes >=
             4 * gib) {
    score += 20;
  } else if (desc.recommended_max_working_set_bytes >=
             gib) {
    score += 10;
  }
  return score;
}

inline bool device_meets_prefs(const DeviceDesc& desc,
                               const DevicePrefs& prefs) {
  if (prefs.require_unified_memory &&
      !desc.has_unified_memory) {
    return false;
  }
  if (prefs.exclude_headless && desc.is_headless) {
    return false;
  }
  if (prefs.exclude_removable && desc.is_removable) {
    return false;
  }
  if (desc.recommended_max_working_set_bytes <
      prefs.min_working_set_bytes) {
    return false;
  }
  if (desc.max_buffer_length < prefs.min_max_buffer_length) {
    return false;
  }
  return true;
}

struct DeviceSelection {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  std::size_t index = 0;  // into the candidate list
  DeviceDesc desc{};
  std::int64_t score = 0;
  std::size_t considered = 0;
  std::size_t rejected_by_prefs = 0;
};

// Every candidate is validated first: one invalid
// description or a duplicated registryID refuses the
// whole selection by name, so a caller never acts on
// a half-checked device list.
inline DeviceSelection select_device(
    const std::vector<DeviceDesc>& candidates,
    const DevicePrefs& prefs) {
  DeviceSelection out;
  out.considered = candidates.size();
  if (candidates.empty()) {
    out.refusal = Refusal::NoDeviceCandidates;
    out.message =
        "MetalRhiNoDeviceCandidates: no MTLDevice "
        "candidates were enumerated";
    return out;
  }
  for (const DeviceDesc& desc : candidates) {
    const Validation v = validate_device_desc(desc);
    if (!v.ok) {
      out.refusal = v.refusal;
      out.message = v.message;
      return out;
    }
  }
  for (std::size_t i = 0; i < candidates.size(); ++i) {
    for (std::size_t j = i + 1; j < candidates.size();
         ++j) {
      if (candidates[i].registry_id ==
          candidates[j].registry_id) {
        out.refusal = Refusal::DuplicateRegistryId;
        out.message =
            "MetalRhiDuplicateRegistryId: two candidates "
            "share one MTLDevice registryID";
        return out;
      }
    }
  }
  bool found = false;
  for (std::size_t i = 0; i < candidates.size(); ++i) {
    const DeviceDesc& desc = candidates[i];
    if (!device_meets_prefs(desc, prefs)) {
      ++out.rejected_by_prefs;
      continue;
    }
    const std::int64_t score = device_score(desc, prefs);
    bool better = !found || score > out.score;
    if (found && score == out.score) {
      better =
          desc.registry_id < out.desc.registry_id ||
          (desc.registry_id == out.desc.registry_id &&
           desc.name < out.desc.name);
    }
    if (better) {
      found = true;
      out.index = i;
      out.desc = desc;
      out.score = score;
    }
  }
  if (!found) {
    out.refusal = Refusal::NoDeviceMeetsRequirements;
    out.message =
        "MetalRhiNoDeviceMeetsRequirements: every "
        "candidate was rejected by the device "
        "preferences; no fallback device is chosen";
    return out;
  }
  out.ok = true;
  out.message =
      "device selected by deterministic score (data "
      "layer only; no MTLDevice created, Mac run "
      "NOT_VERIFIED)";
  return out;
}

// ---- 2. Queue families + queue plan ----------------
// Capability bits for the RHI abstraction. On Metal
// every MTLCommandQueue carries all four: render,
// compute and blit encoders plus presentDrawable.
inline constexpr std::uint32_t kQueueCapRender = 1u << 0;
inline constexpr std::uint32_t kQueueCapCompute = 1u << 1;
inline constexpr std::uint32_t kQueueCapBlit = 1u << 2;
inline constexpr std::uint32_t kQueueCapPresent = 1u << 3;
inline constexpr std::uint32_t kQueueCapAll =
    kQueueCapRender | kQueueCapCompute | kQueueCapBlit |
    kQueueCapPresent;

// Engine policy caps, named as such (not Metal
// limits): MTLCommandQueueDescriptor's
// maxCommandBufferCount defaults to 64 in Metal;
// the engine accepts 1..1024.
inline constexpr std::uint32_t kDefaultMaxCommandBuffers = 64;
inline constexpr std::uint32_t kMaxCommandBuffersCap = 1024;
inline constexpr std::uint32_t kMaxQueuesPerFamily = 16;
inline constexpr std::uint32_t kMaxQueuesTotal = 32;
inline constexpr std::size_t kMaxQueueLabelLength = 128;

struct QueueFamilyDesc {
  std::uint32_t family_index = 0;
  std::uint32_t capabilities = 0;
  std::uint32_t queue_count = 1;
  // MTLCommandQueueDescriptor.maxCommandBufferCount.
  std::uint32_t max_command_buffers =
      kDefaultMaxCommandBuffers;
  // MTLCommandQueue.label base; empty = generated.
  std::string label;
};

// The one real Metal family: unified, all
// capabilities, family index 0.
inline QueueFamilyDesc canonical_metal_queue_family(
    std::uint32_t queue_count = 1) {
  QueueFamilyDesc desc;
  desc.family_index = 0;
  desc.capabilities = kQueueCapAll;
  desc.queue_count = queue_count;
  desc.max_command_buffers = kDefaultMaxCommandBuffers;
  desc.label = "wf-metal-unified";
  return desc;
}

inline Validation validate_queue_family(
    const QueueFamilyDesc& desc) {
  if (desc.capabilities == 0) {
    return refused(Refusal::QueueFamilyNoCapabilities,
                   "queue family declares no capabilities");
  }
  if ((desc.capabilities & ~kQueueCapAll) != 0) {
    return refused(Refusal::UnknownQueueCapabilityBits,
                   "queue family declares capability bits "
                   "outside render/compute/blit/present");
  }
  if (desc.queue_count == 0) {
    return refused(Refusal::ZeroQueueCount,
                   "queue family must plan at least one "
                   "MTLCommandQueue");
  }
  if (desc.queue_count > kMaxQueuesPerFamily) {
    return refused(Refusal::QueueCountTooLarge,
                   "queue count exceeds the engine policy "
                   "cap of 16 queues per family");
  }
  if (desc.max_command_buffers == 0) {
    return refused(Refusal::ZeroMaxCommandBuffers,
                   "maxCommandBufferCount must be > 0");
  }
  if (desc.max_command_buffers > kMaxCommandBuffersCap) {
    return refused(Refusal::MaxCommandBuffersTooLarge,
                   "maxCommandBufferCount exceeds the "
                   "engine policy cap of 1024");
  }
  if (desc.label.size() > kMaxQueueLabelLength) {
    return refused(Refusal::QueueLabelTooLong,
                   "queue label exceeds 128 bytes");
  }
  return accepted("queue family valid (data layer only; "
                  "no MTLCommandQueue created, Mac run "
                  "NOT_VERIFIED)");
}

struct PlannedQueue {
  std::uint32_t family_index = 0;
  std::uint32_t queue_index = 0;  // within the family
  std::uint32_t capabilities = 0;
  std::uint32_t max_command_buffers = 0;
  std::string label;
};

struct QueuePlan {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  std::vector<PlannedQueue> queues;
};

// Deterministic: families are planned in input
// order, queues in index order, generated labels
// are wf-metal-queue-f<family>-q<index>. Any
// invalid family, duplicated family index or
// duplicated label refuses the whole plan; the
// returned plan is empty on refusal, never partial.
inline QueuePlan plan_queues(
    const std::vector<QueueFamilyDesc>& families) {
  QueuePlan out;
  if (families.empty()) {
    out.refusal = Refusal::NoQueueFamilies;
    out.message =
        "MetalRhiNoQueueFamilies: no queue families "
        "were described";
    return out;
  }
  for (const QueueFamilyDesc& desc : families) {
    const Validation v = validate_queue_family(desc);
    if (!v.ok) {
      out.refusal = v.refusal;
      out.message = v.message;
      return out;
    }
  }
  for (std::size_t i = 0; i < families.size(); ++i) {
    for (std::size_t j = i + 1; j < families.size(); ++j) {
      if (families[i].family_index ==
          families[j].family_index) {
        out.refusal = Refusal::DuplicateQueueFamilyIndex;
        out.message =
            "MetalRhiDuplicateQueueFamilyIndex: two "
            "families share one family index";
        return out;
      }
    }
  }
  bool has_render = false;
  bool has_present = false;
  std::uint32_t total = 0;
  for (const QueueFamilyDesc& desc : families) {
    has_render = has_render ||
                 (desc.capabilities & kQueueCapRender) != 0;
    has_present = has_present ||
                  (desc.capabilities & kQueueCapPresent) != 0;
    total += desc.queue_count;
  }
  if (!has_render) {
    out.refusal = Refusal::NoRenderQueueFamily;
    out.message =
        "MetalRhiNoRenderQueueFamily: no family can "
        "encode render work";
    return out;
  }
  if (!has_present) {
    out.refusal = Refusal::NoPresentQueueFamily;
    out.message =
        "MetalRhiNoPresentQueueFamily: no family can "
        "present a drawable";
    return out;
  }
  if (total > kMaxQueuesTotal) {
    out.refusal = Refusal::TooManyQueuesTotal;
    out.message =
        "MetalRhiTooManyQueuesTotal: plan exceeds the "
        "engine policy cap of 32 queues";
    return out;
  }
  std::vector<PlannedQueue> planned;
  for (const QueueFamilyDesc& desc : families) {
    for (std::uint32_t q = 0; q < desc.queue_count; ++q) {
      PlannedQueue entry;
      entry.family_index = desc.family_index;
      entry.queue_index = q;
      entry.capabilities = desc.capabilities;
      entry.max_command_buffers = desc.max_command_buffers;
      if (!desc.label.empty()) {
        entry.label = desc.queue_count == 1
                          ? desc.label
                          : desc.label + "-" +
                                std::to_string(q);
      } else {
        entry.label = "wf-metal-queue-f" +
                      std::to_string(desc.family_index) +
                      "-q" + std::to_string(q);
      }
      planned.push_back(entry);
    }
  }
  for (std::size_t i = 0; i < planned.size(); ++i) {
    for (std::size_t j = i + 1; j < planned.size(); ++j) {
      if (planned[i].label == planned[j].label) {
        out.refusal = Refusal::DuplicateQueueLabel;
        out.message =
            "MetalRhiDuplicateQueueLabel: two planned "
            "queues share one label";
        return out;  // queues stays empty: no partial plan
      }
    }
  }
  out.ok = true;
  out.queues = planned;
  out.message =
      "queue plan valid (data layer only; no "
      "MTLCommandQueue created, Mac run NOT_VERIFIED)";
  return out;
}

// ---- 3. Command-buffer state machine ---------------
enum class CommandBufferState {
  Created,    // MTLCommandBufferStatusNotEnqueued
  Recording,  // an encoder is open (engine phase)
  Encoded,    // >= 1 encoder closed, not yet enqueued
  Enqueued,   // MTLCommandBufferStatusEnqueued
  Committed,  // MTLCommandBufferStatusCommitted
  Scheduled,  // MTLCommandBufferStatusScheduled
  Completed,  // MTLCommandBufferStatusCompleted
  Error,      // MTLCommandBufferStatusError
  Retired,    // engine-side: released after terminal
};

inline const char* command_buffer_state_name(
    CommandBufferState state) {
  switch (state) {
    case CommandBufferState::Created: return "Created";
    case CommandBufferState::Recording: return "Recording";
    case CommandBufferState::Encoded: return "Encoded";
    case CommandBufferState::Enqueued: return "Enqueued";
    case CommandBufferState::Committed: return "Committed";
    case CommandBufferState::Scheduled: return "Scheduled";
    case CommandBufferState::Completed: return "Completed";
    case CommandBufferState::Error: return "Error";
    case CommandBufferState::Retired: return "Retired";
  }
  return "Unknown";
}

inline bool command_buffer_state_is_terminal(
    CommandBufferState state) {
  return state == CommandBufferState::Completed ||
         state == CommandBufferState::Error;
}

enum class EncoderKind { None, Render, Compute, Blit };

inline const char* encoder_kind_name(EncoderKind kind) {
  switch (kind) {
    case EncoderKind::None: return "None";
    case EncoderKind::Render: return "Render";
    case EncoderKind::Compute: return "Compute";
    case EncoderKind::Blit: return "Blit";
  }
  return "Unknown";
}

struct TransitionResult {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  CommandBufferState state_before =
      CommandBufferState::Created;
  CommandBufferState state_after =
      CommandBufferState::Created;
};

// Single-use command buffer model. Every method
// either performs the whole transition or refuses
// by name leaving state and counters untouched.
class CommandBufferModel {
 public:
  explicit CommandBufferModel(std::uint64_t id) : id_(id) {}

  std::uint64_t id() const { return id_; }
  CommandBufferState state() const { return state_; }
  EncoderKind open_encoder_kind() const {
    return open_encoder_;
  }
  std::uint32_t encoder_count() const {
    return encoder_count_;
  }
  std::uint32_t present_count() const {
    return present_count_;
  }
  std::uint32_t commit_count() const { return commit_count_; }
  std::int64_t error_code() const { return error_code_; }

  TransitionResult open_encoder(EncoderKind kind) {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (kind == EncoderKind::None) {
      return refuse(Refusal::InvalidEncoderKind,
                    "encoder kind None cannot be opened");
    }
    if (state_ == CommandBufferState::Recording) {
      return refuse(Refusal::EncoderAlreadyOpen,
                    std::string("a ") +
                        encoder_kind_name(open_encoder_) +
                        " encoder is already open; end it "
                        "before opening another");
    }
    if (state_ != CommandBufferState::Created &&
        state_ != CommandBufferState::Encoded) {
      return illegal("open_encoder");
    }
    open_encoder_ = kind;
    return advance(CommandBufferState::Recording,
                   "encoder opened");
  }

  TransitionResult close_encoder() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (state_ != CommandBufferState::Recording) {
      return refuse(Refusal::NoEncoderOpen,
                    "no encoder is open to end");
    }
    open_encoder_ = EncoderKind::None;
    ++encoder_count_;
    return advance(CommandBufferState::Encoded,
                   "encoder ended");
  }

  TransitionResult enqueue() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (state_ == CommandBufferState::Recording) {
      return refuse(Refusal::EnqueueWithOpenEncoder,
                    "end the open encoder before enqueue");
    }
    if (state_ != CommandBufferState::Created &&
        state_ != CommandBufferState::Encoded) {
      return illegal("enqueue");
    }
    return advance(CommandBufferState::Enqueued,
                   "command buffer enqueued");
  }

  // presentDrawable: modelled before commit only,
  // once per drawable.
  TransitionResult present_drawable(
      std::uint64_t drawable_id) {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (drawable_id == 0) {
      return refuse(Refusal::ZeroDrawableId,
                    "drawable id must be non-zero");
    }
    if (state_ == CommandBufferState::Recording) {
      return refuse(Refusal::PresentWithOpenEncoder,
                    "end the open encoder before "
                    "presentDrawable");
    }
    if (state_ == CommandBufferState::Committed ||
        state_ == CommandBufferState::Scheduled ||
        command_buffer_state_is_terminal(state_) ||
        state_ == CommandBufferState::Retired) {
      return refuse(Refusal::PresentAfterCommit,
                    "presentDrawable must be recorded "
                    "before commit");
    }
    if (state_ != CommandBufferState::Encoded &&
        state_ != CommandBufferState::Enqueued) {
      return illegal("present_drawable");
    }
    if (presented_.count(drawable_id) != 0) {
      return refuse(Refusal::DuplicateDrawablePresent,
                    "this drawable was already presented "
                    "by this command buffer");
    }
    presented_.insert(drawable_id);
    ++present_count_;
    return advance(state_, "drawable present recorded");
  }

  TransitionResult commit() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (state_ == CommandBufferState::Recording) {
      return refuse(Refusal::CommitWithOpenEncoder,
                    "end the open encoder before commit");
    }
    if (state_ == CommandBufferState::Created) {
      return refuse(Refusal::CommitWithoutEncoding,
                    "engine policy: an empty command "
                    "buffer is not committed");
    }
    if (state_ != CommandBufferState::Encoded &&
        state_ != CommandBufferState::Enqueued) {
      return illegal("commit");
    }
    ++commit_count_;
    return advance(CommandBufferState::Committed,
                   "command buffer committed");
  }

  TransitionResult mark_scheduled() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (state_ != CommandBufferState::Committed) {
      return illegal("mark_scheduled");
    }
    return advance(CommandBufferState::Scheduled,
                   "command buffer scheduled");
  }

  // Completed may be observed straight from Committed
  // (the Scheduled status is not guaranteed to be
  // observed), so both sources are legal.
  TransitionResult mark_completed() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (state_ != CommandBufferState::Committed &&
        state_ != CommandBufferState::Scheduled) {
      return illegal("mark_completed");
    }
    return advance(CommandBufferState::Completed,
                   "command buffer completed");
  }

  TransitionResult mark_error(std::int64_t code) {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (code == 0) {
      return refuse(Refusal::ZeroErrorCode,
                    "an errored command buffer must carry "
                    "a non-zero error code");
    }
    if (state_ != CommandBufferState::Committed &&
        state_ != CommandBufferState::Scheduled) {
      return illegal("mark_error");
    }
    error_code_ = code;
    return advance(CommandBufferState::Error,
                   "command buffer errored");
  }

  TransitionResult retire() {
    if (id_ == 0) return refuse(Refusal::None, "");
    if (!command_buffer_state_is_terminal(state_)) {
      return refuse(Refusal::RetireBeforeTerminal,
                    "only a Completed or Error command "
                    "buffer can be retired");
    }
    return advance(CommandBufferState::Retired,
                   "command buffer retired");
  }

  // Metal command buffers are single-use: there is
  // no reset. Always refused by name, in any state.
  TransitionResult reset_for_reuse() {
    return refuse(Refusal::CommandBufferNotReusable,
                  "MTLCommandBuffer is single-use; take a "
                  "new command buffer from the queue");
  }

 private:
  TransitionResult advance(CommandBufferState next,
                           const std::string& what) {
    TransitionResult out;
    out.state_before = state_;
    if (id_ == 0) {
      out.refusal = Refusal::ZeroCommandBufferId;
      out.message =
          "MetalRhiZeroCommandBufferId: command buffer "
          "id must be non-zero";
      out.state_after = state_;
      return out;
    }
    state_ = next;
    out.ok = true;
    out.state_after = state_;
    out.message = what + " (data layer only; Mac run "
                         "NOT_VERIFIED)";
    return out;
  }

  TransitionResult refuse(Refusal refusal,
                          const std::string& detail) {
    TransitionResult out;
    out.state_before = state_;
    out.state_after = state_;  // unchanged: no half step
    if (id_ == 0) {
      out.refusal = Refusal::ZeroCommandBufferId;
      out.message =
          "MetalRhiZeroCommandBufferId: command buffer "
          "id must be non-zero";
      return out;
    }
    out.refusal = refusal;
    out.message =
        std::string(refusal_name(refusal)) + ": " + detail;
    return out;
  }

  TransitionResult illegal(const char* event) {
    return refuse(
        Refusal::IllegalCommandBufferTransition,
        std::string(event) + " is not legal from state " +
            command_buffer_state_name(state_));
  }

  std::uint64_t id_ = 0;
  CommandBufferState state_ = CommandBufferState::Created;
  EncoderKind open_encoder_ = EncoderKind::None;
  std::uint32_t encoder_count_ = 0;
  std::uint32_t present_count_ = 0;
  std::uint32_t commit_count_ = 0;
  std::int64_t error_code_ = 0;
  std::set<std::uint64_t> presented_;
};

// Per-queue submission ordering: sequence numbers
// are contiguous from 1; completions may arrive out
// of order but the watermark only advances over a
// contiguous completed prefix.
class QueueSubmissionModel {
 public:
  QueueSubmissionModel(std::uint32_t family_index,
                       std::uint32_t queue_index)
      : family_index_(family_index),
        queue_index_(queue_index) {}

  std::uint32_t family_index() const { return family_index_; }
  std::uint32_t queue_index() const { return queue_index_; }
  std::uint64_t next_sequence() const {
    return next_sequence_;
  }
  std::uint64_t completed_watermark() const {
    return watermark_;
  }
  std::uint64_t in_flight() const {
    return submitted_.size() - completed_.size();
  }

  Validation submit(std::uint64_t sequence) {
    if (sequence == 0) {
      return refused(Refusal::ZeroSubmissionSequence,
                     "submission sequence numbers start "
                     "at 1");
    }
    if (submitted_.count(sequence) != 0) {
      return refused(Refusal::DuplicateSubmissionSequence,
                     "this sequence was already submitted "
                     "on this queue");
    }
    if (sequence != next_sequence_) {
      return refused(Refusal::SubmissionSequenceGap,
                     "submission sequence must be the next "
                     "contiguous value for this queue");
    }
    submitted_.insert(sequence);
    ++next_sequence_;
    return accepted("submission recorded (data layer "
                    "only; Mac run NOT_VERIFIED)");
  }

  Validation mark_completed(std::uint64_t sequence) {
    if (submitted_.count(sequence) == 0) {
      return refused(
          Refusal::CompletionOfUnsubmittedSequence,
          "completion reported for a sequence that was "
          "never submitted on this queue");
    }
    if (completed_.count(sequence) != 0) {
      return refused(Refusal::DuplicateCompletionSequence,
                     "this sequence already completed");
    }
    completed_.insert(sequence);
    while (completed_.count(watermark_ + 1) != 0) {
      ++watermark_;
    }
    return accepted("completion recorded (data layer "
                    "only; Mac run NOT_VERIFIED)");
  }

 private:
  std::uint32_t family_index_ = 0;
  std::uint32_t queue_index_ = 0;
  std::uint64_t next_sequence_ = 1;
  std::uint64_t watermark_ = 0;
  std::set<std::uint64_t> submitted_;
  std::set<std::uint64_t> completed_;
};

// ---- 4. Generational resource handles --------------
enum class ResourceKind : std::uint32_t {
  Invalid = 0,
  Buffer,
  Texture,
  Sampler,
  RenderPipeline,
  ComputePipeline,
  CommandQueue,
  CommandBuffer,
  Heap,
  Event,
  Fence,
};

inline const char* resource_kind_name(ResourceKind kind) {
  switch (kind) {
    case ResourceKind::Invalid: return "Invalid";
    case ResourceKind::Buffer: return "Buffer";
    case ResourceKind::Texture: return "Texture";
    case ResourceKind::Sampler: return "Sampler";
    case ResourceKind::RenderPipeline:
      return "RenderPipeline";
    case ResourceKind::ComputePipeline:
      return "ComputePipeline";
    case ResourceKind::CommandQueue: return "CommandQueue";
    case ResourceKind::CommandBuffer:
      return "CommandBuffer";
    case ResourceKind::Heap: return "Heap";
    case ResourceKind::Event: return "Event";
    case ResourceKind::Fence: return "Fence";
  }
  return "Unknown";
}

inline bool resource_kind_valid(ResourceKind kind) {
  const std::uint32_t raw = static_cast<std::uint32_t>(kind);
  return raw >= 1 &&
         raw <= static_cast<std::uint32_t>(ResourceKind::Fence);
}

// Packed layout: kind in bits 56..63, generation in
// bits 32..55 (24 bits), slot index in bits 0..31.
// Generation 0 is never issued, so a zeroed handle
// is always invalid.
inline constexpr std::uint32_t kMaxHandleGeneration =
    0xFFFFFFu;

struct ResourceHandle {
  ResourceKind kind = ResourceKind::Invalid;
  std::uint32_t index = 0;
  std::uint32_t generation = 0;

  bool valid() const {
    return resource_kind_valid(kind) && generation != 0 &&
           generation <= kMaxHandleGeneration;
  }

  std::uint64_t pack() const {
    if (!valid()) return 0;
    return (static_cast<std::uint64_t>(
                static_cast<std::uint32_t>(kind))
            << 56) |
           (static_cast<std::uint64_t>(generation) << 32) |
           static_cast<std::uint64_t>(index);
  }

  static ResourceHandle unpack(std::uint64_t packed) {
    ResourceHandle out;
    out.kind = static_cast<ResourceKind>(
        static_cast<std::uint32_t>(packed >> 56));
    out.generation =
        static_cast<std::uint32_t>((packed >> 32) &
                                   kMaxHandleGeneration);
    out.index = static_cast<std::uint32_t>(packed);
    if (!out.valid()) return ResourceHandle{};
    return out;
  }

  bool operator==(const ResourceHandle& other) const {
    return kind == other.kind && index == other.index &&
           generation == other.generation;
  }
  bool operator!=(const ResourceHandle& other) const {
    return !(*this == other);
  }
};

struct HandleResult {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  ResourceHandle handle{};
};

// Deterministic slot registry. Allocation reuses
// the lowest-index freed slot (generation already
// bumped at free time) before growing; growth stops
// at the capacity given at construction. Failed
// operations leave the registry unchanged.
class ResourceRegistry {
 public:
  explicit ResourceRegistry(std::uint32_t capacity)
      : capacity_(capacity) {}

  std::uint32_t capacity() const { return capacity_; }
  std::size_t slot_count() const { return slots_.size(); }
  std::size_t alive_count() const {
    std::size_t n = 0;
    for (const Slot& slot : slots_) {
      if (slot.alive) ++n;
    }
    return n;
  }
  std::size_t retired_count() const {
    std::size_t n = 0;
    for (const Slot& slot : slots_) {
      if (slot.retired) ++n;
    }
    return n;
  }

  HandleResult allocate(ResourceKind kind) {
    HandleResult out;
    if (!resource_kind_valid(kind)) {
      out.refusal = Refusal::InvalidResourceKind;
      out.message =
          "MetalRhiInvalidResourceKind: cannot allocate "
          "a handle of kind Invalid or an unknown kind";
      return out;
    }
    if (capacity_ == 0) {
      out.refusal = Refusal::ZeroRegistryCapacity;
      out.message =
          "MetalRhiZeroRegistryCapacity: registry was "
          "created with zero capacity";
      return out;
    }
    for (std::size_t i = 0; i < slots_.size(); ++i) {
      Slot& slot = slots_[i];
      if (!slot.alive && !slot.retired) {
        slot.alive = true;
        slot.kind = kind;
        out.ok = true;
        out.handle = ResourceHandle{
            kind, static_cast<std::uint32_t>(i),
            slot.generation};
        out.message =
            "handle allocated from a reused slot (data "
            "layer only; Mac run NOT_VERIFIED)";
        return out;
      }
    }
    if (slots_.size() >= capacity_) {
      out.refusal = Refusal::RegistryCapacityExhausted;
      out.message =
          "MetalRhiRegistryCapacityExhausted: no free "
          "slot and capacity reached; nothing allocated";
      return out;
    }
    Slot slot;
    slot.alive = true;
    slot.kind = kind;
    slot.generation = 1;
    slots_.push_back(slot);
    out.ok = true;
    out.handle = ResourceHandle{
        kind,
        static_cast<std::uint32_t>(slots_.size() - 1), 1};
    out.message =
        "handle allocated (data layer only; Mac run "
        "NOT_VERIFIED)";
    return out;
  }

  Validation validate(ResourceHandle handle) const {
    return validate_as(handle, handle.kind);
  }

  Validation validate_as(ResourceHandle handle,
                         ResourceKind expected) const {
    if (!handle.valid()) {
      return refused(Refusal::InvalidHandle,
                     "handle kind is invalid or its "
                     "generation is zero/out of range");
    }
    if (handle.index >= slots_.size()) {
      return refused(Refusal::UnknownHandleIndex,
                     "handle slot index was never "
                     "allocated in this registry");
    }
    const Slot& slot = slots_[handle.index];
    if (handle.generation != slot.generation) {
      if (!slot.alive && !slot.retired &&
          handle.generation + 1 == slot.generation) {
        return refused(Refusal::HandleAlreadyFreed,
                       "this handle was already freed");
      }
      return refused(Refusal::StaleHandleGeneration,
                     "handle generation does not match "
                     "the slot's current generation; the "
                     "resource it named is gone");
    }
    if (!slot.alive) {
      return refused(Refusal::HandleAlreadyFreed,
                     "this handle was already freed");
    }
    if (slot.kind != expected ||
        handle.kind != expected) {
      return refused(Refusal::WrongResourceKind,
                     std::string("handle names a ") +
                         resource_kind_name(slot.kind) +
                         ", not a " +
                         resource_kind_name(expected));
    }
    return accepted("handle valid (data layer only; Mac "
                    "run NOT_VERIFIED)");
  }

  Validation free(ResourceHandle handle) {
    const Validation v = validate(handle);
    if (!v.ok) return v;  // unchanged on refusal
    Slot& slot = slots_[handle.index];
    slot.alive = false;
    if (slot.generation >= kMaxHandleGeneration) {
      // No generation left to bump to: retire the
      // slot forever rather than wrap onto a
      // generation some stale handle may still hold.
      slot.retired = true;
    } else {
      ++slot.generation;
    }
    return accepted("handle freed (data layer only; Mac "
                    "run NOT_VERIFIED)");
  }

 private:
  struct Slot {
    ResourceKind kind = ResourceKind::Invalid;
    std::uint32_t generation = 1;
    bool alive = false;
    bool retired = false;
  };

  std::uint32_t capacity_ = 0;
  std::vector<Slot> slots_;
};

// ---- Native bridge (defined in metal_rhi98.mm) -----
// On APPLE the skeleton reads the system default
// MTLDevice into a DeviceDesc, validates it with
// the model above, creates one MTLCommandQueue from
// the validated family description and takes one
// MTLCommandBuffer from it. It does not encode,
// commit, present or draw. On non-Apple platforms
// the same symbol returns the named
// MetalRhiNativeUnavailableNonApple refusal; an
// invalid queue description refuses first, on every
// platform, so callers see description errors
// before platform errors.
struct NativeMetalProbe {
  bool ok = false;
  Refusal refusal = Refusal::None;
  std::string message;
  bool compiled_with_apple = false;
  bool device_created = false;
  bool queue_created = false;
  bool command_buffer_created = false;
  // Always false in this step: the skeleton never
  // commits. Kept as an explicit field so no caller
  // can mistake the probe for a submitted frame.
  bool command_buffer_committed = false;
  DeviceDesc device{};
  bool has_command_buffer_status = false;
  // Raw MTLCommandBufferStatus value as read on
  // Apple; meaningless elsewhere and never
  // transcribed into a claim here.
  std::uint32_t command_buffer_status = 0;
};

NativeMetalProbe probe_native_metal_device_queue(
    const QueueFamilyDesc& queue_family);

}  // namespace wf::render::metal98
