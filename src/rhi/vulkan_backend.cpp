// Vulkan backend for the WEFTFORGE RHI. All Vulkan types are confined to
// this file; upper layers see only rhi/rhi.h (ADR-0002).

#if defined(_WIN32)
#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif
#if defined(__APPLE__)
#ifndef VK_USE_PLATFORM_METAL_EXT
#define VK_USE_PLATFORM_METAL_EXT
#endif
#endif
#include <vulkan/vulkan.h>
#if defined(_WIN32)
#include <vulkan/vulkan_win32.h>
#endif
#if defined(__APPLE__)
// Ninety-second cut B group: VK_EXT_metal_surface
// types for the Cocoa swapchain branch. The create
// function itself is loaded via vkGetInstanceProcAddr
// (same pattern as the debug-utils messenger), never
// direct-linked. Mac compilation/run NOT_VERIFIED.
#include <vulkan/vulkan_metal.h>
#endif
#if defined(WF_HAVE_X11)
#include <X11/Xlib.h>
#include <vulkan/vulkan_xlib.h>
// X11 headers export macros that collide with engine enum names.
#undef None
#undef Success
#undef True
#undef False
#undef Bool
#undef Status
#undef Always
#undef CurrentTime
#undef KeyPress
#undef KeyRelease
#undef ButtonPress
#undef ButtonRelease
#undef MotionNotify
#endif

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/log.h"
#include "weftforge/render/cocoa_rhi92.h"
#include "weftforge/rhi/rhi.h"

namespace wf::rhi {

#if defined(_WIN32)
namespace {

// Hidden Win32 surface host state (WIN-R6-DEFECT-001). Some
// drivers (SwiftShader) maintain their surface extent from a
// WM_SIZE hook cache instead of querying the client rect when
// reporting surface capabilities; a same-size SetWindowPos does
// not re-send WM_SIZE, so the cache can stay at a driver
// default (1280x720) while the window is really 320x240. The
// host therefore records WM_SIZE itself, drives the size sync
// explicitly, verifies client rect + caps, and fails loudly
// instead of building a wrong-size swapchain.
struct HiddenHostState {
  std::uint32_t wm_size_width = 0;
  std::uint32_t wm_size_height = 0;
  std::uint32_t wm_size_count = 0;
  bool shown = false;
};

LRESULT CALLBACK hidden_host_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
  if (msg == WM_SIZE) {
    auto* state = reinterpret_cast<HiddenHostState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (state != nullptr) {
      state->wm_size_width = static_cast<std::uint32_t>(LOWORD(lparam));
      state->wm_size_height = static_cast<std::uint32_t>(HIWORD(lparam));
      ++state->wm_size_count;
    }
  }
  return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void pump_messages() {
  MSG msg{};
  for (int i = 0; i < 64 && PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE); ++i) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
}

bool client_rect_matches(HWND hwnd, std::uint32_t width, std::uint32_t height,
                         std::uint32_t* client_w, std::uint32_t* client_h) {
  RECT rect{};
  if (!GetClientRect(hwnd, &rect)) return false;
  *client_w = static_cast<std::uint32_t>(rect.right - rect.left);
  *client_h = static_cast<std::uint32_t>(rect.bottom - rect.top);
  return *client_w == width && *client_h == height;
}

// Drives the hidden host to the requested size: SetWindowPos,
// pump, verify client rect; on mismatch, one size perturbation
// (forces a fresh WM_SIZE for hook-caching drivers), then
// verify again. Returns false when the client rect still does
// not match (caller then tries the show fallback / fails loud).
bool sync_hidden_host_size(HWND hwnd, HiddenHostState* state, std::uint32_t width,
                           std::uint32_t height, std::uint32_t* client_w,
                           std::uint32_t* client_h) {
  const int x = state->shown ? -32000 : 0;
  const int y = state->shown ? -32000 : 0;
  if (!SetWindowPos(hwnd, nullptr, x, y, static_cast<int>(width), static_cast<int>(height),
                    SWP_NOZORDER | SWP_NOACTIVATE)) {
    return false;
  }
  pump_messages();
  if (client_rect_matches(hwnd, width, height, client_w, client_h) &&
      state->wm_size_width == width && state->wm_size_height == height) {
    return true;
  }
  // Perturbation: move to a neighbouring size and back so a
  // WM_SIZE-hooked driver cache observes a real size change.
  SetWindowPos(hwnd, nullptr, x, y, static_cast<int>(width) + 16, static_cast<int>(height) + 16,
               SWP_NOZORDER | SWP_NOACTIVATE);
  pump_messages();
  SetWindowPos(hwnd, nullptr, x, y, static_cast<int>(width), static_cast<int>(height),
               SWP_NOZORDER | SWP_NOACTIVATE);
  pump_messages();
  return client_rect_matches(hwnd, width, height, client_w, client_h);
}

}  // namespace
#endif  // _WIN32

ErrorCode classify_vk_result(std::int32_t vk_result) {
  switch (static_cast<VkResult>(vk_result)) {
    case VK_SUCCESS:
      return ErrorCode::Ok;
    case VK_ERROR_OUT_OF_HOST_MEMORY:
    case VK_ERROR_OUT_OF_DEVICE_MEMORY:
    case VK_ERROR_OUT_OF_POOL_MEMORY:
      return ErrorCode::AllocationFailed;
    case VK_ERROR_DEVICE_LOST:
    case VK_ERROR_INITIALIZATION_FAILED:
    case VK_ERROR_EXTENSION_NOT_PRESENT:
    case VK_ERROR_FEATURE_NOT_PRESENT:
    case VK_ERROR_LAYER_NOT_PRESENT:
    case VK_ERROR_INCOMPATIBLE_DRIVER:
    case VK_ERROR_SURFACE_LOST_KHR:
      return ErrorCode::Unavailable;
    case VK_ERROR_OUT_OF_DATE_KHR:
      // Stale swapchain: recoverable by rebuild; surfaced as
      // Unavailable so callers rebuild instead of treating it
      // as an internal defect.
      return ErrorCode::Unavailable;
    default:
      return ErrorCode::Internal;
  }
}

IsolationGateDecision evaluate_isolation_gate(VulkanIsolationMode mode,
                                              std::uint32_t candidate_count) {
  switch (mode) {
    case VulkanIsolationMode::Isolated:
      if (candidate_count == 1) {
        return {true, "ISOLATION_ACTIVE", "single_candidate"};
      }
      return {false, "ISOLATION_VALIDATION_FAILED",
              candidate_count == 0 ? "no_candidates" : "candidate_count_mismatch"};
    case VulkanIsolationMode::DefaultExplicit:
      return {true, "DEFAULT_MODE_EXPLICITLY_SELECTED", "explicit_default"};
    case VulkanIsolationMode::Unspecified:
      return {true, "ISOLATION_NOT_ACTIVE", "mode_unspecified"};
  }
  return {false, "ISOLATION_VALIDATION_FAILED", "invalid_mode"};
}

namespace {

// B118: resolve isolation mode. WF_VULKAN_ISOLATION_MODE
// (isolated|default) overrides desc; any other non-empty
// value is invalid and fails closed before vkCreateInstance
// (hence before vkCreateDevice). Returns false on invalid.
bool resolve_isolation_mode(const DeviceDesc& desc, VulkanIsolationMode* mode,
                            std::string* invalid_value) {
  std::string env;
#if defined(_MSC_VER)
  char* buf = nullptr;
  std::size_t len = 0;
  if (_dupenv_s(&buf, &len, "WF_VULKAN_ISOLATION_MODE") == 0 && buf != nullptr) {
    env = buf;
    std::free(buf);
  }
#else
  const char* raw = std::getenv("WF_VULKAN_ISOLATION_MODE");
  if (raw != nullptr) env = raw;
#endif
  if (env.empty()) {
    *mode = desc.isolation_mode;
    return true;
  }
  if (env == "isolated") {
    *mode = VulkanIsolationMode::Isolated;
    return true;
  }
  if (env == "default") {
    *mode = VulkanIsolationMode::DefaultExplicit;
    return true;
  }
  *invalid_value = env;
  return false;
}

const char* vk_result_name(VkResult result) {
  switch (result) {
    case VK_SUCCESS: return "VK_SUCCESS";
    case VK_NOT_READY: return "VK_NOT_READY";
    case VK_TIMEOUT: return "VK_TIMEOUT";
    case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
    case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
    case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
    case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
    case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
    case VK_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
    case VK_ERROR_SURFACE_LOST_KHR: return "VK_ERROR_SURFACE_LOST_KHR";
    case VK_ERROR_OUT_OF_DATE_KHR: return "VK_ERROR_OUT_OF_DATE_KHR";
    case VK_ERROR_MEMORY_MAP_FAILED: return "VK_ERROR_MEMORY_MAP_FAILED";
    case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
    case VK_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
    case VK_ERROR_TOO_MANY_OBJECTS: return "VK_ERROR_TOO_MANY_OBJECTS";
    case VK_ERROR_FORMAT_NOT_SUPPORTED: return "VK_ERROR_FORMAT_NOT_SUPPORTED";
    case VK_ERROR_FRAGMENTED_POOL: return "VK_ERROR_FRAGMENTED_POOL";
    case VK_ERROR_OUT_OF_POOL_MEMORY: return "VK_ERROR_OUT_OF_POOL_MEMORY";
    case VK_SUBOPTIMAL_KHR: return "VK_SUBOPTIMAL_KHR";
    default: return "VK_ERROR_UNKNOWN";
  }
}

Error vk_error(const char* what, VkResult result) {
  return make_error(classify_vk_result(static_cast<std::int32_t>(result)),
                    std::string(what) + " failed: " + vk_result_name(result));
}

VkFormat to_vk_format(Format format) {
  switch (format) {
    case Format::R8_UNORM: return VK_FORMAT_R8_UNORM;
    case Format::R8G8_UNORM: return VK_FORMAT_R8G8_UNORM;
    case Format::R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
    case Format::R8G8B8A8_SRGB: return VK_FORMAT_R8G8B8A8_SRGB;
    case Format::B8G8R8A8_UNORM: return VK_FORMAT_B8G8R8A8_UNORM;
    case Format::B8G8R8A8_SRGB: return VK_FORMAT_B8G8R8A8_SRGB;
    case Format::R32_SFLOAT: return VK_FORMAT_R32_SFLOAT;
    case Format::R32G32_SFLOAT: return VK_FORMAT_R32G32_SFLOAT;
    case Format::R32G32B32_SFLOAT: return VK_FORMAT_R32G32B32_SFLOAT;
    case Format::R32G32B32A32_SFLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case Format::R16G16B16A16_SFLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
    case Format::D32_SFLOAT: return VK_FORMAT_D32_SFLOAT;
    default: return VK_FORMAT_UNDEFINED;
  }
}

Format from_vk_format(VkFormat format) {
  switch (format) {
    case VK_FORMAT_R8G8B8A8_UNORM: return Format::R8G8B8A8_UNORM;
    case VK_FORMAT_R8G8B8A8_SRGB: return Format::R8G8B8A8_SRGB;
    case VK_FORMAT_B8G8R8A8_UNORM: return Format::B8G8R8A8_UNORM;
    case VK_FORMAT_B8G8R8A8_SRGB: return Format::B8G8R8A8_SRGB;
    case VK_FORMAT_D32_SFLOAT: return Format::D32_SFLOAT;
    default: return Format::Undefined;
  }
}

bool is_depth_format(Format format) { return format == Format::D32_SFLOAT; }

VkBufferUsageFlags to_vk_buffer_usage(BufferUsage usage) {
  VkBufferUsageFlags flags = 0;
  const auto bits = static_cast<std::uint32_t>(usage);
  if (bits & static_cast<std::uint32_t>(BufferUsage::Vertex)) flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::Index)) flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::Uniform)) flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::Storage)) flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::TransferSrc)) flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::TransferDst)) flags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  if (bits & static_cast<std::uint32_t>(BufferUsage::Indirect)) flags |= VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
  return flags;
}

VkImageUsageFlags to_vk_image_usage(ImageUsage usage) {
  VkImageUsageFlags flags = 0;
  const auto bits = static_cast<std::uint32_t>(usage);
  if (bits & static_cast<std::uint32_t>(ImageUsage::ColorAttachment)) flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  if (bits & static_cast<std::uint32_t>(ImageUsage::DepthAttachment)) flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  if (bits & static_cast<std::uint32_t>(ImageUsage::Sampled)) flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
  if (bits & static_cast<std::uint32_t>(ImageUsage::TransferSrc)) flags |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  if (bits & static_cast<std::uint32_t>(ImageUsage::TransferDst)) flags |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  if (bits & static_cast<std::uint32_t>(ImageUsage::Storage)) flags |= VK_IMAGE_USAGE_STORAGE_BIT;
  return flags;
}

struct LayoutInfo {
  VkImageLayout layout;
  VkPipelineStageFlags stage;
  VkAccessFlags access;
};

LayoutInfo layout_info(ImageLayout layout, bool is_depth) {
  switch (layout) {
    case ImageLayout::ColorAttachment:
      return {VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
              VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT};
    case ImageLayout::DepthAttachment:
      return {VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
              VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
              VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT};
    case ImageLayout::ShaderReadOnly:
      // Fragment + compute: stage-5 bloom samples images in
      // compute after this barrier (WF-M6-018).
      return {VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
              VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
              VK_ACCESS_SHADER_READ_BIT};
    case ImageLayout::TransferSrc:
      return {VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT,
              VK_ACCESS_TRANSFER_READ_BIT};
    case ImageLayout::TransferDst:
      return {VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_TRANSFER_BIT,
              VK_ACCESS_TRANSFER_WRITE_BIT};
    case ImageLayout::PresentSrc:
      return {VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0};
    case ImageLayout::General:
      return {VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
              VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT};
    case ImageLayout::Undefined:
    default:
      (void)is_depth;
      return {VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0};
  }
}

VkShaderStageFlags to_vk_stages(std::uint32_t stages) {
  VkShaderStageFlags flags = 0;
  if (stages & kStageVertex) flags |= VK_SHADER_STAGE_VERTEX_BIT;
  if (stages & kStageFragment) flags |= VK_SHADER_STAGE_FRAGMENT_BIT;
  if (stages & kStageCompute) flags |= VK_SHADER_STAGE_COMPUTE_BIT;
  return flags;
}

VkDescriptorType to_vk_descriptor_type(DescriptorType type) {
  switch (type) {
    case DescriptorType::UniformBuffer: return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    case DescriptorType::CombinedImageSampler: return VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    case DescriptorType::StorageBuffer: return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    case DescriptorType::StorageImage: return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
  }
  return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
}

// GPU suballocator (WF-M3-003, closes TD-M2-02). Resources suballocate
// from large VkDeviceMemory blocks pooled per (memory type, resource
// class); separate buffer/image pools keep bufferImageGranularity rules
// trivially satisfied. Large resources take dedicated blocks. Free ranges
// are best-fit allocated and coalesced on free; at most one empty block
// per pool is cached.
struct GpuAllocation {
  std::uint64_t block_id = 0;  // 0 = none
  VkDeviceSize offset = 0;
  VkDeviceSize size = 0;  // memory requirements size
  bool dedicated = false;
};

struct GpuBlock {
  std::uint64_t id = 0;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  std::uint32_t memory_type = 0;
  VkDeviceSize size = 0;
  bool dedicated = false;
  bool host_coherent = false;
  void* mapped = nullptr;  // persistent mapping for host-visible blocks
  // Free [offset, size) ranges, sorted by offset, coalesced.
  std::vector<std::pair<VkDeviceSize, VkDeviceSize>> free_ranges;

  bool fully_free() const {
    return free_ranges.size() == 1 && free_ranges[0].first == 0 && free_ranges[0].second == size;
  }
};

struct BufferEntry {
  VkBuffer buffer = VK_NULL_HANDLE;
  GpuAllocation allocation;
  VkDeviceSize size = 0;
  VkDeviceSize allocation_size = 0;
  bool host_visible = false;
};

struct ImageEntry {
  VkImage image = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
  GpuAllocation allocation;
  VkDeviceSize allocation_size = 0;
  Format format = Format::Undefined;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  bool swapchain_owned = false;
};

struct PipelineEntry {
  VkPipeline pipeline = VK_NULL_HANDLE;
  VkPipelineLayout layout = VK_NULL_HANDLE;
  VkDescriptorSetLayout set_layout = VK_NULL_HANDLE;
  std::uint32_t push_constant_size = 0;
  VkShaderStageFlags push_constant_stages = 0;
  bool compute = false;  // M6 P0: compute pipeline bind point
};

struct SwapchainEntry {
  VkSurfaceKHR surface = VK_NULL_HANDLE;
  void* native_window_handle = nullptr;
  bool headless_surface = false;
  // VK_EXT_metal_surface over a Cocoa CAMetalLayer
  // (ninety-second cut B group, APPLE only). The
  // layer stays owned by the Window; extent is
  // drawable pixels, so the logical-size divergence
  // warning in build_swapchain does not apply.
  bool metal_surface = false;
  VkSwapchainKHR swapchain = VK_NULL_HANDLE;
  VkFormat format = VK_FORMAT_UNDEFINED;
  VkExtent2D extent{};
  std::vector<ImageHandle> images;
  std::uint32_t current_image_index = 0;
  bool frame_active = false;
};

class VulkanDevice;

class VulkanCommandBuffer final : public CommandBuffer {
 public:
  VulkanCommandBuffer(VulkanDevice* device, VkCommandBuffer cmd) : device_(device), cmd_(cmd) {}

  VkCommandBuffer handle() const { return cmd_; }
  void bind_pipeline_entry(const PipelineEntry* entry) { current_pipeline_ = entry; }

  void begin() override;
  void end() override;
  void begin_rendering(ImageHandle color, ImageHandle depth, const float clear_color[4],
                       float clear_depth, bool clear_color_enabled, bool clear_depth_enabled) override;
  void end_rendering() override;
  void set_viewport(float x, float y, float width, float height) override;
  void set_scissor(std::int32_t x, std::int32_t y, std::uint32_t width, std::uint32_t height) override;
  void bind_pipeline(PipelineHandle pipeline) override;
  void bind_descriptor_set(DescriptorSetHandle set) override;
  void push_constants(const void* data, std::uint32_t size) override;
  void bind_vertex_buffer(BufferHandle buffer, std::uint32_t binding, std::uint64_t offset) override;
  void bind_index_buffer(BufferHandle buffer, bool index32) override;
  void draw(std::uint32_t vertex_count, std::uint32_t first_vertex) override;
  void draw_indexed(std::uint32_t index_count, std::uint32_t first_index,
                    std::int32_t vertex_offset) override;
  void bind_compute_pipeline(PipelineHandle pipeline) override;
  void dispatch(std::uint32_t groups_x, std::uint32_t groups_y,
                std::uint32_t groups_z) override;
  void draw_indirect(BufferHandle buffer, std::uint64_t offset, std::uint32_t draw_count,
                     std::uint32_t stride) override;
  void draw_indexed_indirect(BufferHandle buffer, std::uint64_t offset,
                             std::uint32_t draw_count, std::uint32_t stride) override;
  void barrier_image(ImageHandle image, ImageLayout from, ImageLayout to) override;
  void barrier_buffer(BufferHandle buffer, BufferAccess from, BufferAccess to) override;
  void copy_image_to_buffer(ImageHandle image, BufferHandle buffer, std::uint32_t width,
                            std::uint32_t height) override;
  void copy_buffer_to_image(BufferHandle buffer, ImageHandle image, std::uint32_t width,
                            std::uint32_t height) override;
  void copy_buffer_to_image_mip(BufferHandle buffer, std::uint64_t buffer_offset, ImageHandle image,
                                std::uint32_t mip_level, std::uint32_t width,
                                std::uint32_t height) override;
  void copy_buffer(BufferHandle src, BufferHandle dst, std::uint64_t size) override;

 private:
  VulkanDevice* device_;
  VkCommandBuffer cmd_;
  const PipelineEntry* current_pipeline_ = nullptr;
  VkPipelineBindPoint current_bind_point_ = VK_PIPELINE_BIND_POINT_GRAPHICS;
};

class VulkanDevice final : public Device {
 public:
  ~VulkanDevice() override { shutdown(); }

  static Result<std::unique_ptr<VulkanDevice>> create(const DeviceDesc& desc);

  const DeviceInfo& info() const override { return info_; }
  const DeviceCapabilities& capabilities() const override { return capabilities_; }
  bool validation_enabled() const override { return validation_enabled_; }
  std::uint32_t validation_error_count() const override { return validation_errors_; }
  std::string validation_first_error() const override { return validation_first_error_; }

  Result<SwapchainHandle> create_swapchain(Window& window, std::uint32_t width,
                                           std::uint32_t height) override;
  Format swapchain_format(SwapchainHandle swapchain) const override;
  void swapchain_extent(SwapchainHandle swapchain, std::uint32_t* width,
                        std::uint32_t* height) const override;
  Result<PresentResult> recreate_swapchain(SwapchainHandle swapchain, std::uint32_t width,
                                           std::uint32_t height) override;
  void destroy_swapchain(SwapchainHandle swapchain) override;

  Result<FrameContext> begin_frame(SwapchainHandle swapchain) override;
  Result<PresentResult> end_frame(SwapchainHandle swapchain) override;

  Result<BufferHandle> create_buffer(const BufferDesc& desc, const void* initial_data) override;
  Status write_buffer(BufferHandle buffer, std::uint64_t offset, const void* data,
                      std::uint64_t size) override;
  Status read_buffer(BufferHandle buffer, std::uint64_t offset, void* out,
                     std::uint64_t size) override;
  void destroy_buffer(BufferHandle buffer) override;

  Result<ImageHandle> create_image(const ImageDesc& desc) override;
  void destroy_image(ImageHandle image) override;
  Format image_format(ImageHandle image) const override;

  Result<SamplerHandle> create_sampler(const SamplerDesc& desc) override;
  void destroy_sampler(SamplerHandle sampler) override;

  Result<ShaderModuleHandle> create_shader_module(const std::uint32_t* spirv,
                                                  std::size_t word_count) override;
  void destroy_shader_module(ShaderModuleHandle shader) override;

  Result<PipelineHandle> create_pipeline(const PipelineDesc& desc) override;
  void destroy_pipeline(PipelineHandle pipeline) override;
  Result<PipelineHandle> create_compute_pipeline(const ComputePipelineDesc& desc) override;
  void destroy_compute_pipeline(PipelineHandle pipeline) override { destroy_pipeline(pipeline); }

  Result<DescriptorSetHandle> create_descriptor_set(PipelineHandle pipeline) override;
  Status update_descriptor_set(DescriptorSetHandle set,
                               const std::vector<DescriptorWrite>& writes) override;
  void destroy_descriptor_set(DescriptorSetHandle set) override;

  Result<std::unique_ptr<CommandBuffer>> create_command_buffer() override;
  Status submit_and_wait(CommandBuffer& command_buffer) override;
  void wait_idle() override;

  std::uint64_t live_allocation_count() const override { return alloc_count_; }
  std::uint64_t live_allocation_bytes() const override { return alloc_bytes_; }

  GpuMemoryStats gpu_memory_stats() const override;
  void set_gpu_memory_budget(std::uint64_t bytes) override { gpu_budget_bytes_ = bytes; }
  void set_dedicated_allocation_threshold(std::uint64_t bytes) override {
    dedicated_threshold_ = bytes;
  }

  // Accessors for VulkanCommandBuffer.
  const BufferEntry* buffer_entry(BufferHandle handle) const {
    const auto it = buffers_.find(handle);
    return it == buffers_.end() ? nullptr : &it->second;
  }
  const ImageEntry* image_entry(ImageHandle handle) const {
    const auto it = images_.find(handle);
    return it == images_.end() ? nullptr : &it->second;
  }
  const PipelineEntry* pipeline_entry(PipelineHandle handle) const {
    const auto it = pipelines_.find(handle);
    return it == pipelines_.end() ? nullptr : &it->second;
  }
  VkDescriptorSet descriptor_set(DescriptorSetHandle handle) const {
    const auto it = descriptor_sets_.find(handle);
    return it == descriptor_sets_.end() ? VK_NULL_HANDLE : it->second;
  }

 private:
  VulkanDevice() = default;

  void shutdown();
  Result<std::uint32_t> find_memory_type(std::uint32_t type_bits, VkMemoryPropertyFlags props) const;

  // Suballocator. resource_class: 0 = buffer (linear), 1 = image (optimal).
  Result<GpuAllocation> gpu_allocate(const VkMemoryRequirements& requirements,
                                     std::uint32_t memory_type, int resource_class);
  void gpu_free(const GpuAllocation& allocation);
  GpuBlock* find_block(std::uint64_t block_id);
  Result<GpuBlock*> create_block(std::uint32_t memory_type, VkDeviceSize size, bool dedicated);
  void release_block(GpuBlock& block);
  std::uint64_t total_block_bytes() const;
  Status flush_block_range(const GpuBlock& block, VkDeviceSize offset, VkDeviceSize size,
                           bool invalidate);
  Status build_swapchain(SwapchainEntry& entry, std::uint32_t width, std::uint32_t height);
  void destroy_swapchain_images(SwapchainEntry& entry);

  VkInstance instance_ = VK_NULL_HANDLE;
  bool headless_surface_supported_ = false;
  // Extension names actually enabled at instance /
  // device creation. The Cocoa branch probes these
  // through the metal91 decision layer: an extension
  // that was merely enumerated but not enabled cannot
  // be used (ninety-second cut B group).
  std::vector<std::string> enabled_instance_extensions_;
  std::vector<std::string> enabled_device_extensions_;
  VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
  VkPhysicalDevice physical_device_ = VK_NULL_HANDLE;
  VkDevice device_ = VK_NULL_HANDLE;
  VkQueue queue_ = VK_NULL_HANDLE;
  std::uint32_t queue_family_ = 0;
  VkCommandPool transfer_pool_ = VK_NULL_HANDLE;
  VkCommandPool frame_pool_ = VK_NULL_HANDLE;
  VkDescriptorPool descriptor_pool_ = VK_NULL_HANDLE;
  VkPhysicalDeviceMemoryProperties memory_props_{};
  float max_anisotropy_ = 1.0f;
  bool anisotropy_supported_ = false;

  DeviceInfo info_{};
  DeviceCapabilities capabilities_{};
  bool validation_enabled_ = false;
  std::uint32_t validation_errors_ = 0;
  std::string validation_first_error_;

  struct FrameSlot {
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkSemaphore image_available = VK_NULL_HANDLE;
    VkSemaphore render_finished = VK_NULL_HANDLE;
    VkFence in_flight = VK_NULL_HANDLE;
    std::unique_ptr<VulkanCommandBuffer> wrapper;
  };
  static constexpr std::uint32_t kFramesInFlight = 2;
  FrameSlot frames_[kFramesInFlight];
  std::uint32_t frame_index_ = 0;

  std::uint64_t next_handle_ = 1;
  std::map<BufferHandle, BufferEntry> buffers_;
  std::map<ImageHandle, ImageEntry> images_;
  std::map<SamplerHandle, VkSampler> samplers_;
  std::map<ShaderModuleHandle, VkShaderModule> shaders_;
  std::map<PipelineHandle, PipelineEntry> pipelines_;
  std::map<DescriptorSetHandle, VkDescriptorSet> descriptor_sets_;
  std::map<SwapchainHandle, SwapchainEntry> swapchains_;
  std::uint64_t alloc_count_ = 0;
  std::uint64_t alloc_bytes_ = 0;

  // Suballocator state (WF-M3-003).
  std::map<std::pair<std::uint32_t, int>, std::vector<GpuBlock>> gpu_pools_;
  std::uint64_t next_block_id_ = 1;
  std::uint64_t suballocation_count_ = 0;
  std::uint64_t dedicated_count_ = 0;
  std::uint64_t dedicated_bytes_ = 0;
  std::uint64_t gpu_budget_bytes_ = 0;                 // 0 = unlimited
  std::uint64_t dedicated_threshold_ = 16ull << 20;    // 16 MiB
  static constexpr VkDeviceSize kBlockSize = 32ull << 20;  // 32 MiB
  VkDeviceSize non_coherent_atom_size_ = 1;

  friend VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT,
                                                       VkDebugUtilsMessageTypeFlagsEXT,
                                                       const VkDebugUtilsMessengerCallbackDataEXT*,
                                                       void*);
};

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                              VkDebugUtilsMessageTypeFlagsEXT,
                                              const VkDebugUtilsMessengerCallbackDataEXT* data,
                                              void* user_data) {
  auto* self = static_cast<VulkanDevice*>(user_data);
  if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
    self->validation_errors_ += 1;
    if (data != nullptr && data->pMessage != nullptr) {
      if (self->validation_first_error_.empty()) {
        self->validation_first_error_ = data->pMessage;
      }
      WF_LOG_ERROR("rhi", std::string("vulkan validation: ") + data->pMessage);
    }
  }
  return VK_FALSE;
}

// ---------------------------------------------------------------------------
// Command buffer
// ---------------------------------------------------------------------------

void VulkanCommandBuffer::begin() {
  vkResetCommandBuffer(cmd_, 0);
  VkCommandBufferBeginInfo info{};
  info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  vkBeginCommandBuffer(cmd_, &info);
  current_pipeline_ = nullptr;
}

void VulkanCommandBuffer::end() { vkEndCommandBuffer(cmd_); }

void VulkanCommandBuffer::begin_rendering(ImageHandle color, ImageHandle depth,
                                          const float clear_color[4], float clear_depth,
                                          bool clear_color_enabled, bool clear_depth_enabled) {
  const ImageEntry* color_entry = device_->image_entry(color);
  const ImageEntry* depth_entry = depth != kInvalidHandle ? device_->image_entry(depth) : nullptr;
  VkRenderingAttachmentInfo color_attachment{};
  color_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  color_attachment.imageView = color_entry != nullptr ? color_entry->view : VK_NULL_HANDLE;
  color_attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  color_attachment.loadOp = clear_color_enabled ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
  color_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  color_attachment.clearValue.color = {{clear_color[0], clear_color[1], clear_color[2], clear_color[3]}};

  VkRenderingAttachmentInfo depth_attachment{};
  depth_attachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
  if (depth_entry != nullptr) {
    depth_attachment.imageView = depth_entry->view;
    depth_attachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth_attachment.loadOp = clear_depth_enabled ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD;
    depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    depth_attachment.clearValue.depthStencil = {clear_depth, 0};
  }

  VkRenderingInfo info{};
  info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
  const std::uint32_t width = color_entry != nullptr ? color_entry->width
                              : depth_entry != nullptr ? depth_entry->width
                                                       : 0;
  const std::uint32_t height = color_entry != nullptr ? color_entry->height
                               : depth_entry != nullptr ? depth_entry->height
                                                        : 0;
  info.renderArea = {{0, 0}, {width, height}};
  info.layerCount = 1;
  info.colorAttachmentCount = color_entry != nullptr ? 1 : 0;
  info.pColorAttachments = color_entry != nullptr ? &color_attachment : nullptr;
  info.pDepthAttachment = depth_entry != nullptr ? &depth_attachment : nullptr;
  vkCmdBeginRendering(cmd_, &info);
}

void VulkanCommandBuffer::end_rendering() { vkCmdEndRendering(cmd_); }

void VulkanCommandBuffer::set_viewport(float x, float y, float width, float height) {
  VkViewport viewport{x, y, width, height, 0.0f, 1.0f};
  vkCmdSetViewport(cmd_, 0, 1, &viewport);
}

void VulkanCommandBuffer::set_scissor(std::int32_t x, std::int32_t y, std::uint32_t width,
                                      std::uint32_t height) {
  VkRect2D scissor{{x, y}, {width, height}};
  vkCmdSetScissor(cmd_, 0, 1, &scissor);
}

void VulkanCommandBuffer::bind_pipeline(PipelineHandle pipeline) {
  const PipelineEntry* entry = device_->pipeline_entry(pipeline);
  if (entry == nullptr) {
    return;
  }
  vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, entry->pipeline);
  current_pipeline_ = entry;
  current_bind_point_ = VK_PIPELINE_BIND_POINT_GRAPHICS;
}

void VulkanCommandBuffer::bind_compute_pipeline(PipelineHandle pipeline) {
  const PipelineEntry* entry = device_->pipeline_entry(pipeline);
  if (entry == nullptr || !entry->compute) {
    return;
  }
  vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_COMPUTE, entry->pipeline);
  current_pipeline_ = entry;
  current_bind_point_ = VK_PIPELINE_BIND_POINT_COMPUTE;
}

void VulkanCommandBuffer::dispatch(std::uint32_t groups_x, std::uint32_t groups_y,
                                   std::uint32_t groups_z) {
  vkCmdDispatch(cmd_, groups_x, groups_y, groups_z);
}

void VulkanCommandBuffer::draw_indirect(BufferHandle buffer, std::uint64_t offset,
                                        std::uint32_t draw_count, std::uint32_t stride) {
  const BufferEntry* entry = device_->buffer_entry(buffer);
  if (entry == nullptr) {
    return;
  }
  vkCmdDrawIndirect(cmd_, entry->buffer, offset, draw_count, stride);
}

void VulkanCommandBuffer::draw_indexed_indirect(BufferHandle buffer, std::uint64_t offset,
                                                std::uint32_t draw_count,
                                                std::uint32_t stride) {
  const BufferEntry* entry = device_->buffer_entry(buffer);
  if (entry == nullptr) {
    return;
  }
  vkCmdDrawIndexedIndirect(cmd_, entry->buffer, offset, draw_count, stride);
}

void VulkanCommandBuffer::bind_descriptor_set(DescriptorSetHandle set) {
  if (current_pipeline_ == nullptr) {
    return;
  }
  const VkDescriptorSet vk_set = device_->descriptor_set(set);
  vkCmdBindDescriptorSets(cmd_, current_bind_point_, current_pipeline_->layout, 0, 1, &vk_set, 0,
                          nullptr);
}

void VulkanCommandBuffer::push_constants(const void* data, std::uint32_t size) {
  if (current_pipeline_ == nullptr || current_pipeline_->push_constant_size == 0) {
    return;
  }
  const std::uint32_t clamped = size <= current_pipeline_->push_constant_size
                                    ? size
                                    : current_pipeline_->push_constant_size;
  vkCmdPushConstants(cmd_, current_pipeline_->layout, current_pipeline_->push_constant_stages, 0,
                     clamped, data);
}

void VulkanCommandBuffer::bind_vertex_buffer(BufferHandle buffer, std::uint32_t binding,
                                             std::uint64_t offset) {
  const BufferEntry* entry = device_->buffer_entry(buffer);
  if (entry == nullptr) {
    return;
  }
  const VkDeviceSize vk_offset = offset;
  vkCmdBindVertexBuffers(cmd_, binding, 1, &entry->buffer, &vk_offset);
}

void VulkanCommandBuffer::bind_index_buffer(BufferHandle buffer, bool index32) {
  const BufferEntry* entry = device_->buffer_entry(buffer);
  if (entry == nullptr) {
    return;
  }
  vkCmdBindIndexBuffer(cmd_, entry->buffer, 0, index32 ? VK_INDEX_TYPE_UINT32 : VK_INDEX_TYPE_UINT16);
}

void VulkanCommandBuffer::draw(std::uint32_t vertex_count, std::uint32_t first_vertex) {
  vkCmdDraw(cmd_, vertex_count, 1, first_vertex, 0);
}

void VulkanCommandBuffer::draw_indexed(std::uint32_t index_count, std::uint32_t first_index,
                                       std::int32_t vertex_offset) {
  vkCmdDrawIndexed(cmd_, index_count, 1, first_index, vertex_offset, 0);
}

void VulkanCommandBuffer::barrier_image(ImageHandle image, ImageLayout from, ImageLayout to) {
  const ImageEntry* entry = device_->image_entry(image);
  if (entry == nullptr) {
    return;
  }
  const bool depth = is_depth_format(entry->format);
  const LayoutInfo src = layout_info(from, depth);
  const LayoutInfo dst = layout_info(to, depth);
  VkImageMemoryBarrier barrier{};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  barrier.srcAccessMask = src.access;
  barrier.dstAccessMask = dst.access;
  barrier.oldLayout = src.layout;
  barrier.newLayout = dst.layout;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.image = entry->image;
  barrier.subresourceRange.aspectMask = depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = 1;
  vkCmdPipelineBarrier(cmd_, src.stage, dst.stage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

namespace {

struct BufferAccessInfo {
  VkPipelineStageFlags stage;
  VkAccessFlags access;
};

// M6 stage 3 (WF-M6-012): BufferAccess -> stage/access masks.
// Read states use SHADER_READ (or the stage-specific read
// bit); write states use SHADER_WRITE / TRANSFER_WRITE.
// VertexRead covers vertex-input and uniform reads in the
// vertex stage (UNIFORM_READ included so uniform buffers can
// be barriered for vertex consumption).
BufferAccessInfo buffer_access_info(BufferAccess access) {
  switch (access) {
    case BufferAccess::ComputeWrite:
      return {VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT};
    case BufferAccess::ComputeRead:
      return {VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT};
    case BufferAccess::FragmentRead:
      return {VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT};
    case BufferAccess::VertexRead:
      return {VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
              VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT |
                  VK_ACCESS_UNIFORM_READ_BIT};
    case BufferAccess::TransferWrite:
      return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT};
    case BufferAccess::TransferRead:
      return {VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT};
    case BufferAccess::IndirectRead:
      return {VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT, VK_ACCESS_INDIRECT_COMMAND_READ_BIT};
    case BufferAccess::None:
    default:
      return {VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, 0};
  }
}

}  // namespace

void VulkanCommandBuffer::barrier_buffer(BufferHandle buffer, BufferAccess from,
                                         BufferAccess to) {
  const BufferEntry* entry = device_->buffer_entry(buffer);
  if (entry == nullptr) {
    return;
  }
  const BufferAccessInfo src = buffer_access_info(from);
  const BufferAccessInfo dst = buffer_access_info(to);
  VkBufferMemoryBarrier barrier{};
  barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
  barrier.srcAccessMask = src.access;
  barrier.dstAccessMask = dst.access;
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.buffer = entry->buffer;
  barrier.offset = 0;
  barrier.size = VK_WHOLE_SIZE;
  vkCmdPipelineBarrier(cmd_, src.stage, dst.stage, 0, 0, nullptr, 1, &barrier, 0, nullptr);
}

void VulkanCommandBuffer::copy_image_to_buffer(ImageHandle image, BufferHandle buffer,
                                               std::uint32_t width, std::uint32_t height) {
  const ImageEntry* image_entry = device_->image_entry(image);
  const BufferEntry* buffer_entry = device_->buffer_entry(buffer);
  if (image_entry == nullptr || buffer_entry == nullptr) {
    return;
  }
  VkBufferImageCopy region{};
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.layerCount = 1;
  region.imageExtent = {width, height, 1};
  vkCmdCopyImageToBuffer(cmd_, image_entry->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         buffer_entry->buffer, 1, &region);
}

void VulkanCommandBuffer::copy_buffer_to_image(BufferHandle buffer, ImageHandle image,
                                               std::uint32_t width, std::uint32_t height) {
  const ImageEntry* image_entry = device_->image_entry(image);
  const BufferEntry* buffer_entry = device_->buffer_entry(buffer);
  if (image_entry == nullptr || buffer_entry == nullptr) {
    return;
  }
  VkBufferImageCopy region{};
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.layerCount = 1;
  region.imageExtent = {width, height, 1};
  vkCmdCopyBufferToImage(cmd_, buffer_entry->buffer, image_entry->image,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}

void VulkanCommandBuffer::copy_buffer_to_image_mip(BufferHandle buffer, std::uint64_t buffer_offset,
                                                   ImageHandle image, std::uint32_t mip_level,
                                                   std::uint32_t width, std::uint32_t height) {
  const ImageEntry* image_entry = device_->image_entry(image);
  const BufferEntry* buffer_entry = device_->buffer_entry(buffer);
  if (image_entry == nullptr || buffer_entry == nullptr) {
    return;
  }
  VkBufferImageCopy region{};
  region.bufferOffset = buffer_offset;
  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.mipLevel = mip_level;
  region.imageSubresource.layerCount = 1;
  region.imageExtent = {width, height, 1};
  vkCmdCopyBufferToImage(cmd_, buffer_entry->buffer, image_entry->image,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
}

void VulkanCommandBuffer::copy_buffer(BufferHandle src, BufferHandle dst, std::uint64_t size) {
  const BufferEntry* src_entry = device_->buffer_entry(src);
  const BufferEntry* dst_entry = device_->buffer_entry(dst);
  if (src_entry == nullptr || dst_entry == nullptr) {
    return;
  }
  VkBufferCopy region{0, 0, size};
  vkCmdCopyBuffer(cmd_, src_entry->buffer, dst_entry->buffer, 1, &region);
}

// ---------------------------------------------------------------------------
// Device creation
// ---------------------------------------------------------------------------

Result<std::unique_ptr<VulkanDevice>> VulkanDevice::create(const DeviceDesc& desc) {
  auto device = std::unique_ptr<VulkanDevice>(new VulkanDevice());
  VulkanIsolationMode isolation_mode = VulkanIsolationMode::Unspecified;
  std::string invalid_mode;
  if (!resolve_isolation_mode(desc, &isolation_mode, &invalid_mode)) {
    WF_LOG_ERROR("rhi", "vulkan isolation gate: state=ISOLATION_VALIDATION_FAILED "
                        "reason=invalid_mode value=" +
                            invalid_mode +
                            " candidates=unknown vkdevice_create_attempts=0");
    return make_error(ErrorCode::InvalidArgument,
                      "state=ISOLATION_VALIDATION_FAILED reason=invalid_mode value=" +
                          invalid_mode + " vkdevice_create_attempts=0");
  }

  std::uint32_t instance_version = VK_API_VERSION_1_0;
  vkEnumerateInstanceVersion(&instance_version);
  if (instance_version < VK_API_VERSION_1_3) {
    return make_error(ErrorCode::Unavailable, "Vulkan 1.3 instance required for dynamic rendering");
  }

  std::uint32_t inst_ext_count = 0;
  vkEnumerateInstanceExtensionProperties(nullptr, &inst_ext_count, nullptr);
  std::vector<VkExtensionProperties> inst_ext_props(inst_ext_count);
  vkEnumerateInstanceExtensionProperties(nullptr, &inst_ext_count, inst_ext_props.data());
  auto has_inst_ext = [&inst_ext_props](const char* name) {
    for (const auto& p : inst_ext_props) {
      if (std::strcmp(p.extensionName, name) == 0) return true;
    }
    return false;
  };
  std::vector<const char*> extensions = {VK_KHR_SURFACE_EXTENSION_NAME};
  device->headless_surface_supported_ = has_inst_ext(VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME);
  if (device->headless_surface_supported_) {
    extensions.push_back(VK_EXT_HEADLESS_SURFACE_EXTENSION_NAME);
  }
#if defined(_WIN32)
  if (has_inst_ext(VK_KHR_WIN32_SURFACE_EXTENSION_NAME)) {
    extensions.push_back(VK_KHR_WIN32_SURFACE_EXTENSION_NAME);
  }
#endif
#if defined(WF_HAVE_X11)
  extensions.push_back(VK_KHR_XLIB_SURFACE_EXTENSION_NAME);
#endif
#if defined(__APPLE__)
  // Ninety-second cut B group: enable
  // VK_EXT_metal_surface when the driver (MoltenVK)
  // enumerates it, so the Cocoa swapchain branch can
  // create a surface over the CAMetalLayer. Absence
  // does not fail device creation (headless/offscreen
  // still works); the Cocoa branch refuses by name
  // through the metal91 probe instead. Portability
  // enumeration is required for the loader to expose
  // MoltenVK at all. Mac run NOT_VERIFIED.
  if (has_inst_ext(VK_EXT_METAL_SURFACE_EXTENSION_NAME)) {
    extensions.push_back(VK_EXT_METAL_SURFACE_EXTENSION_NAME);
  }
  const bool portability_enumeration =
      has_inst_ext(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
  if (portability_enumeration) {
    extensions.push_back(
        VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
  }
#endif
  std::vector<const char*> layers;
  if (desc.enable_validation) {
    std::uint32_t layer_count = 0;
    vkEnumerateInstanceLayerProperties(&layer_count, nullptr);
    std::vector<VkLayerProperties> available(layer_count);
    vkEnumerateInstanceLayerProperties(&layer_count, available.data());
    for (const auto& layer : available) {
      if (std::strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation") == 0) {
        layers.push_back("VK_LAYER_KHRONOS_validation");
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        device->validation_enabled_ = true;
        break;
      }
    }
    if (!device->validation_enabled_) {
      WF_LOG_WARN("rhi", "validation layer requested but not present");
    }
  }

  VkApplicationInfo app_info{};
  app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName = desc.application_name.c_str();
  app_info.applicationVersion = VK_MAKE_VERSION(0, 3, 0);
  app_info.pEngineName = "WEFTFORGE";
  app_info.engineVersion = VK_MAKE_VERSION(0, 3, 0);
  app_info.apiVersion = VK_API_VERSION_1_3;

  for (const char* extension : extensions) {
    device->enabled_instance_extensions_.emplace_back(extension);
  }
  VkInstanceCreateInfo instance_info{};
  instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
#if defined(__APPLE__)
  if (portability_enumeration) {
    instance_info.flags |=
        VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
  }
#endif
  instance_info.pApplicationInfo = &app_info;
  instance_info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
  instance_info.ppEnabledExtensionNames = extensions.data();
  instance_info.enabledLayerCount = static_cast<std::uint32_t>(layers.size());
  instance_info.ppEnabledLayerNames = layers.empty() ? nullptr : layers.data();

  VkResult result = vkCreateInstance(&instance_info, nullptr, &device->instance_);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateInstance", result);
  }

  if (device->validation_enabled_) {
    const auto create_messenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(device->instance_, "vkCreateDebugUtilsMessengerEXT"));
    if (create_messenger != nullptr) {
      VkDebugUtilsMessengerCreateInfoEXT messenger_info{};
      messenger_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
      messenger_info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                       VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
      messenger_info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                   VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
      messenger_info.pfnUserCallback = debug_callback;
      messenger_info.pUserData = device.get();
      create_messenger(device->instance_, &messenger_info, nullptr, &device->messenger_);
    }
  }

  std::uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(device->instance_, &device_count, nullptr);
  std::vector<VkPhysicalDevice> physical_devices(device_count);
  if (device_count > 0) {
    vkEnumeratePhysicalDevices(device->instance_, &device_count, physical_devices.data());
  }

  // B118 unified pre-vkCreateDevice isolation gate: sole
  // vkCreateDevice call site is below in this function, so
  // every entry (editor/game/viewer/world_viewer/tests)
  // passes here. Isolated + candidates != 1 rejects with
  // zero vkCreateDevice attempts; explicit default is the
  // only multi-candidate opt-out.
  device->info_.candidate_count = device_count;
  {
    const IsolationGateDecision gate = evaluate_isolation_gate(isolation_mode, device_count);
    device->info_.isolation_state = gate.state;
    WF_LOG_INFO("rhi", "vulkan isolation gate: state=" + gate.state + " reason=" + gate.reason +
                           " candidates=" + std::to_string(device_count) +
                           " vkdevice_create_attempts=0");
    if (!gate.allowed) {
      return make_error(ErrorCode::Unavailable,
                        "state=" + gate.state + " reason=" + gate.reason +
                            " candidates=" + std::to_string(device_count) +
                            " expected=1 vkdevice_create_attempts=0");
    }
  }
  if (device_count == 0) {
    return make_error(ErrorCode::Unavailable,
                      "no Vulkan physical devices found vkdevice_create_attempts=0");
  }

  // Device selection is deterministic (WIN-R6-DEFECT-001 P2):
  // score by type, ties broken by device name then driver name
  // (lexicographic), so multiple CPU ICDs on one node cannot
  // silently flip the chosen driver between runs. The
  // WF_PREFER_DEVICE environment variable (substring of the
  // device name, case-insensitive) overrides the choice for
  // test coverage; unset in production. Every candidate is
  // logged.
  std::string prefer;
#if defined(_MSC_VER)
  {
    char* prefer_buf = nullptr;
    std::size_t prefer_len = 0;
    if (_dupenv_s(&prefer_buf, &prefer_len, "WF_PREFER_DEVICE") == 0 && prefer_buf != nullptr) {
      prefer = prefer_buf;
      std::free(prefer_buf);
    }
  }
#else
  {
    const char* prefer_env = std::getenv("WF_PREFER_DEVICE");
    if (prefer_env != nullptr) prefer = prefer_env;
  }
#endif
  int best_score = -1;
  std::string best_key;
  for (VkPhysicalDevice candidate : physical_devices) {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(candidate, &props);
    VkPhysicalDeviceDriverProperties cand_driver{};
    cand_driver.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
    VkPhysicalDeviceProperties2 cand_props2{};
    cand_props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    cand_props2.pNext = &cand_driver;
    vkGetPhysicalDeviceProperties2(candidate, &cand_props2);
    int score = 0;
    switch (props.deviceType) {
      case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: score = 4; break;
      case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: score = 3; break;
      case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: score = 2; break;
      case VK_PHYSICAL_DEVICE_TYPE_CPU: score = 1; break;
      default: score = 0; break;
    }
    WF_LOG_INFO("rhi", "vulkan candidate: name=" + std::string(props.deviceName) +
                           " type=" + std::to_string(static_cast<int>(props.deviceType)) +
                           " api=" + std::to_string(VK_API_VERSION_MAJOR(props.apiVersion)) + "." +
                           std::to_string(VK_API_VERSION_MINOR(props.apiVersion)) + "." +
                           std::to_string(VK_API_VERSION_PATCH(props.apiVersion)) +
                           " driver=" + std::string(cand_driver.driverName) +
                           " score=" + std::to_string(score));
    if (props.apiVersion < VK_API_VERSION_1_3) {
      continue;
    }
    if (!prefer.empty()) {
      std::string name_lower = props.deviceName;
      std::string prefer_lower = prefer;
      for (char& c : name_lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      for (char& c : prefer_lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      if (name_lower.find(prefer_lower) != std::string::npos) {
        score += 100;
      }
    }
    const std::string key = std::string(props.deviceName) + "|" + cand_driver.driverName;
    if (score > best_score || (score == best_score && (best_key.empty() || key < best_key))) {
      best_score = score;
      best_key = key;
      device->physical_device_ = candidate;
      device->info_.name = props.deviceName;
      device->info_.api_version = props.apiVersion;
      device->info_.software_device = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU;
      device->info_.type = props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU
                               ? DeviceType::DiscreteGpu
                           : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU
                               ? DeviceType::IntegratedGpu
                           : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU
                               ? DeviceType::VirtualGpu
                           : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? DeviceType::Cpu
                                                                              : DeviceType::Other;
      device->max_anisotropy_ = props.limits.maxSamplerAnisotropy;
    }
  }
  if (device->physical_device_ == VK_NULL_HANDLE) {
    return make_error(ErrorCode::Unavailable, "no Vulkan 1.3 physical device found");
  }

  // Driver name (best effort via properties2).
  {
    VkPhysicalDeviceDriverProperties driver_props{};
    driver_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;
    VkPhysicalDeviceProperties2 props2{};
    props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props2.pNext = &driver_props;
    vkGetPhysicalDeviceProperties2(device->physical_device_, &props2);
    device->info_.driver_name = driver_props.driverName;
  }
  {
    std::uint32_t ext_count = 0;
    vkEnumerateDeviceExtensionProperties(device->physical_device_, nullptr, &ext_count, nullptr);
    std::vector<VkExtensionProperties> exts(ext_count);
    vkEnumerateDeviceExtensionProperties(device->physical_device_, nullptr, &ext_count, exts.data());
    for (const auto& ext : exts) {
      device->info_.extensions.emplace_back(ext.extensionName);
    }
  }

  std::uint32_t queue_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device->physical_device_, &queue_count, nullptr);
  std::vector<VkQueueFamilyProperties> queues(queue_count);
  vkGetPhysicalDeviceQueueFamilyProperties(device->physical_device_, &queue_count, queues.data());
  bool found_queue = false;
  for (std::uint32_t i = 0; i < queue_count; ++i) {
    if (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      device->queue_family_ = i;
      found_queue = true;
      break;
    }
  }
  if (!found_queue) {
    return make_error(ErrorCode::Unavailable, "no graphics queue family");
  }
  device->info_.graphics_queue_family = device->queue_family_;

  VkPhysicalDeviceFeatures features{};
  vkGetPhysicalDeviceFeatures(device->physical_device_, &features);
  device->anisotropy_supported_ = features.samplerAnisotropy == VK_TRUE;

  // M6 P0 capability probe. Compute/indirect/storage are core
  // Vulkan 1.0-1.3 surface; RT bits are extension-presence
  // probes only (no RT path is implemented).
  {
    DeviceCapabilities& caps = device->capabilities_;
    caps.compute = true;  // graphics queue family implies compute
    caps.storage_buffer = true;
    caps.indirect_draw = true;
    caps.multi_draw_indirect = features.multiDrawIndirect == VK_TRUE;
    VkFormatProperties format_props{};
    vkGetPhysicalDeviceFormatProperties(device->physical_device_,
                                        VK_FORMAT_R8G8B8A8_UNORM, &format_props);
    caps.storage_image =
        (format_props.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) != 0;
    for (const std::string& ext : device->info_.extensions) {
      if (ext == VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME) caps.ray_tracing = true;
      if (ext == VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME) {
        caps.acceleration_structure = true;
      }
    }
    VkPhysicalDeviceSubgroupProperties subgroup_props{};
    subgroup_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;
    VkPhysicalDeviceProperties2 props2{};
    props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props2.pNext = &subgroup_props;
    vkGetPhysicalDeviceProperties2(device->physical_device_, &props2);
    caps.subgroup_size = subgroup_props.subgroupSize;
    const VkPhysicalDeviceLimits& limits = props2.properties.limits;
    caps.max_compute_workgroup_invocations = limits.maxComputeWorkGroupInvocations;
    for (int i = 0; i < 3; ++i) {
      caps.max_compute_workgroup_size[i] = limits.maxComputeWorkGroupSize[i];
      caps.max_compute_workgroup_count[i] = limits.maxComputeWorkGroupCount[i];
    }
  }

  VkPhysicalDeviceVulkan13Features features13{};
  features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
  features13.dynamicRendering = VK_TRUE;

  VkPhysicalDeviceFeatures2 features2{};
  features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
  features2.pNext = &features13;
  features2.features.samplerAnisotropy = device->anisotropy_supported_ ? VK_TRUE : VK_FALSE;

  const float priority = 1.0f;
  VkDeviceQueueCreateInfo queue_info{};
  queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_info.queueFamilyIndex = device->queue_family_;
  queue_info.queueCount = 1;
  queue_info.pQueuePriorities = &priority;

  std::vector<const char*> device_extensions = {
      VK_KHR_SWAPCHAIN_EXTENSION_NAME};
#if defined(__APPLE__)
  // VK_KHR_portability_subset must be enabled when
  // the physical device exposes it (MoltenVK);
  // omitting it is a validation error on Mac. The
  // name macro lives in vulkan_beta.h, so the literal
  // extension name is used here.
  for (const std::string& ext : device->info_.extensions) {
    if (ext == "VK_KHR_portability_subset") {
      device_extensions.push_back("VK_KHR_portability_subset");
      break;
    }
  }
#endif
  for (const char* extension : device_extensions) {
    device->enabled_device_extensions_.emplace_back(extension);
  }
  VkDeviceCreateInfo device_info{};
  device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  device_info.pNext = &features2;
  device_info.queueCreateInfoCount = 1;
  device_info.pQueueCreateInfos = &queue_info;
  device_info.enabledExtensionCount =
      static_cast<std::uint32_t>(device_extensions.size());
  device_info.ppEnabledExtensionNames = device_extensions.data();

  device->info_.vkdevice_create_attempts += 1;
  result = vkCreateDevice(device->physical_device_, &device_info, nullptr, &device->device_);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateDevice", result);
  }
  vkGetDeviceQueue(device->device_, device->queue_family_, 0, &device->queue_);
  vkGetPhysicalDeviceMemoryProperties(device->physical_device_, &device->memory_props_);
  {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device->physical_device_, &props);
    device->non_coherent_atom_size_ = props.limits.nonCoherentAtomSize;
    if (device->non_coherent_atom_size_ == 0) {
      device->non_coherent_atom_size_ = 1;
    }
  }

  VkCommandPoolCreateInfo pool_info{};
  pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  pool_info.queueFamilyIndex = device->queue_family_;
  pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  result = vkCreateCommandPool(device->device_, &pool_info, nullptr, &device->transfer_pool_);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateCommandPool(transfer)", result);
  }
  result = vkCreateCommandPool(device->device_, &pool_info, nullptr, &device->frame_pool_);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateCommandPool(frame)", result);
  }

  VkDescriptorPoolSize pool_sizes[4]{};
  pool_sizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  pool_sizes[0].descriptorCount = 1024;
  pool_sizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  pool_sizes[1].descriptorCount = 1024;
  pool_sizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  pool_sizes[2].descriptorCount = 1024;
  pool_sizes[3].type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
  pool_sizes[3].descriptorCount = 1024;
  VkDescriptorPoolCreateInfo descriptor_pool_info{};
  descriptor_pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  descriptor_pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
  descriptor_pool_info.maxSets = 1024;
  descriptor_pool_info.poolSizeCount = 4;
  descriptor_pool_info.pPoolSizes = pool_sizes;
  result = vkCreateDescriptorPool(device->device_, &descriptor_pool_info, nullptr,
                                  &device->descriptor_pool_);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateDescriptorPool", result);
  }

  for (auto& frame : device->frames_) {
    VkCommandBufferAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.commandPool = device->frame_pool_;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandBufferCount = 1;
    result = vkAllocateCommandBuffers(device->device_, &alloc_info, &frame.cmd);
    if (result != VK_SUCCESS) {
      return vk_error("vkAllocateCommandBuffers(frame)", result);
    }
    VkSemaphoreCreateInfo semaphore_info{};
    semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    vkCreateSemaphore(device->device_, &semaphore_info, nullptr, &frame.image_available);
    vkCreateSemaphore(device->device_, &semaphore_info, nullptr, &frame.render_finished);
    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    vkCreateFence(device->device_, &fence_info, nullptr, &frame.in_flight);
    frame.wrapper = std::make_unique<VulkanCommandBuffer>(device.get(), frame.cmd);
  }

  WF_LOG_INFO("rhi", "Vulkan device ready: " + device->info_.name +
                         (device->info_.software_device ? " (software)" : ""));
  return device;
}

}  // namespace

Result<std::unique_ptr<Device>> Device::create(const DeviceDesc& desc) {
  auto result = VulkanDevice::create(desc);
  if (!result.ok()) {
    return result.error();
  }
  return std::unique_ptr<Device>(std::move(result.value()));
}

namespace {

void VulkanDevice::shutdown() {
  if (device_ == VK_NULL_HANDLE) {
    if (instance_ != VK_NULL_HANDLE) {
      vkDestroyInstance(instance_, nullptr);
      instance_ = VK_NULL_HANDLE;
    }
    return;
  }
  vkDeviceWaitIdle(device_);
  for (auto& [handle, entry] : swapchains_) {
    destroy_swapchain_images(entry);
    if (entry.swapchain != VK_NULL_HANDLE) {
      vkDestroySwapchainKHR(device_, entry.swapchain, nullptr);
    }
    if (entry.surface != VK_NULL_HANDLE) {
      vkDestroySurfaceKHR(instance_, entry.surface, nullptr);
    }
#if defined(_WIN32)
    if (entry.native_window_handle != nullptr) {
      delete reinterpret_cast<HiddenHostState*>(
          GetWindowLongPtrW(static_cast<HWND>(entry.native_window_handle), GWLP_USERDATA));
      DestroyWindow(static_cast<HWND>(entry.native_window_handle));
      entry.native_window_handle = nullptr;
    }
#endif
  }
  swapchains_.clear();
  for (auto& [handle, entry] : pipelines_) {
    vkDestroyPipeline(device_, entry.pipeline, nullptr);
    vkDestroyPipelineLayout(device_, entry.layout, nullptr);
    vkDestroyDescriptorSetLayout(device_, entry.set_layout, nullptr);
  }
  pipelines_.clear();
  for (auto& [handle, shader] : shaders_) {
    vkDestroyShaderModule(device_, shader, nullptr);
  }
  shaders_.clear();
  for (auto& [handle, sampler] : samplers_) {
    vkDestroySampler(device_, sampler, nullptr);
  }
  samplers_.clear();
  for (auto& [handle, entry] : images_) {
    if (entry.view != VK_NULL_HANDLE) {
      vkDestroyImageView(device_, entry.view, nullptr);
    }
    if (!entry.swapchain_owned) {
      vkDestroyImage(device_, entry.image, nullptr);
    }
  }
  images_.clear();
  for (auto& [handle, entry] : buffers_) {
    vkDestroyBuffer(device_, entry.buffer, nullptr);
  }
  buffers_.clear();
  for (auto& [key, blocks] : gpu_pools_) {
    for (GpuBlock& block : blocks) {
      release_block(block);
    }
  }
  gpu_pools_.clear();
  for (auto& frame : frames_) {
    frame.wrapper.reset();
    vkDestroySemaphore(device_, frame.image_available, nullptr);
    vkDestroySemaphore(device_, frame.render_finished, nullptr);
    vkDestroyFence(device_, frame.in_flight, nullptr);
  }
  vkDestroyDescriptorPool(device_, descriptor_pool_, nullptr);
  vkDestroyCommandPool(device_, transfer_pool_, nullptr);
  vkDestroyCommandPool(device_, frame_pool_, nullptr);
  vkDestroyDevice(device_, nullptr);
  device_ = VK_NULL_HANDLE;
  if (messenger_ != VK_NULL_HANDLE) {
    const auto destroy_messenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(instance_, "vkDestroyDebugUtilsMessengerEXT"));
    if (destroy_messenger != nullptr) {
      destroy_messenger(instance_, messenger_, nullptr);
    }
    messenger_ = VK_NULL_HANDLE;
  }
  vkDestroyInstance(instance_, nullptr);
  instance_ = VK_NULL_HANDLE;
}

Result<std::uint32_t> VulkanDevice::find_memory_type(std::uint32_t type_bits,
                                                     VkMemoryPropertyFlags props) const {
  for (std::uint32_t i = 0; i < memory_props_.memoryTypeCount; ++i) {
    if ((type_bits & (1u << i)) != 0 &&
        (memory_props_.memoryTypes[i].propertyFlags & props) == props) {
      return i;
    }
  }
  return make_error(ErrorCode::Unavailable, "no suitable Vulkan memory type");
}

// ---------------------------------------------------------------------------
// GPU suballocator (WF-M3-003)
// ---------------------------------------------------------------------------

namespace {

VkDeviceSize align_up(VkDeviceSize value, VkDeviceSize alignment) {
  if (alignment <= 1) {
    return value;
  }
  return (value + alignment - 1) & ~(alignment - 1);
}

}  // namespace

GpuBlock* VulkanDevice::find_block(std::uint64_t block_id) {
  for (auto& [key, blocks] : gpu_pools_) {
    for (GpuBlock& block : blocks) {
      if (block.id == block_id) {
        return &block;
      }
    }
  }
  return nullptr;
}

std::uint64_t VulkanDevice::total_block_bytes() const {
  std::uint64_t total = 0;
  for (const auto& [key, blocks] : gpu_pools_) {
    for (const GpuBlock& block : blocks) {
      total += block.size;
    }
  }
  return total;
}

void VulkanDevice::release_block(GpuBlock& block) {
  if (block.mapped != nullptr) {
    vkUnmapMemory(device_, block.memory);
    block.mapped = nullptr;
  }
  if (block.memory != VK_NULL_HANDLE) {
    vkFreeMemory(device_, block.memory, nullptr);
    block.memory = VK_NULL_HANDLE;
  }
}

Result<GpuBlock*> VulkanDevice::create_block(std::uint32_t memory_type, VkDeviceSize size,
                                             bool dedicated) {
  if (gpu_budget_bytes_ != 0 && total_block_bytes() + size > gpu_budget_bytes_) {
    return make_error(ErrorCode::AllocationFailed,
                      "GPU memory budget exceeded: budget=" + std::to_string(gpu_budget_bytes_) +
                          " in_use=" + std::to_string(total_block_bytes()) +
                          " requested=" + std::to_string(size));
  }
  VkMemoryAllocateInfo alloc_info{};
  alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  alloc_info.allocationSize = size;
  alloc_info.memoryTypeIndex = memory_type;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  const VkResult result = vkAllocateMemory(device_, &alloc_info, nullptr, &memory);
  if (result != VK_SUCCESS) {
    return vk_error("vkAllocateMemory(block)", result);
  }
  GpuBlock block;
  block.id = next_block_id_++;
  block.memory = memory;
  block.memory_type = memory_type;
  block.size = size;
  block.dedicated = dedicated;
  const VkMemoryPropertyFlags flags = memory_props_.memoryTypes[memory_type].propertyFlags;
  block.host_coherent = (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
  if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0) {
    void* mapped = nullptr;
    const VkResult map_result = vkMapMemory(device_, memory, 0, size, 0, &mapped);
    if (map_result != VK_SUCCESS) {
      vkFreeMemory(device_, memory, nullptr);
      return vk_error("vkMapMemory(block)", map_result);
    }
    block.mapped = mapped;
  }
  block.free_ranges.emplace_back(0, size);
  // Dedicated blocks live in their own pool slot (class -1) so pool
  // searches never suballocate from them. create_block is only used for
  // dedicated allocations; pool growth inlines its own block creation.
  auto& blocks = gpu_pools_[{memory_type, dedicated ? -1 : 0}];
  blocks.push_back(std::move(block));
  return &blocks.back();
}

Result<GpuAllocation> VulkanDevice::gpu_allocate(const VkMemoryRequirements& requirements,
                                                 std::uint32_t memory_type, int resource_class) {
  const VkDeviceSize size = requirements.size;
  const VkDeviceSize alignment = requirements.alignment == 0 ? 1 : requirements.alignment;
  const bool dedicated = size >= dedicated_threshold_ || size > kBlockSize;
  if (dedicated) {
    auto block = create_block(memory_type, size, true);
    if (!block.ok()) {
      return block.error();
    }
    block.value()->free_ranges.clear();
    dedicated_count_ += 1;
    dedicated_bytes_ += size;
    return GpuAllocation{block.value()->id, 0, size, true};
  }

  auto& blocks = gpu_pools_[{memory_type, resource_class}];
  // Best-fit across existing blocks.
  GpuBlock* best_block = nullptr;
  std::size_t best_range = 0;
  VkDeviceSize best_offset = 0;
  VkDeviceSize best_leftover = ~static_cast<VkDeviceSize>(0);
  for (GpuBlock& block : blocks) {
    for (std::size_t i = 0; i < block.free_ranges.size(); ++i) {
      const auto [range_offset, range_size] = block.free_ranges[i];
      const VkDeviceSize aligned = align_up(range_offset, alignment);
      if (aligned + size > range_offset + range_size) {
        continue;
      }
      const VkDeviceSize leftover = (range_offset + range_size) - (aligned + size) +
                                    (aligned - range_offset);
      if (leftover < best_leftover) {
        best_leftover = leftover;
        best_block = &block;
        best_range = i;
        best_offset = aligned;
      }
    }
  }
  if (best_block == nullptr) {
    // No fit: grow the pool. Block size covers the request with alignment.
    const VkDeviceSize block_size = std::max(kBlockSize, align_up(size, alignment));
    if (gpu_budget_bytes_ != 0 && total_block_bytes() + block_size > gpu_budget_bytes_) {
      return make_error(ErrorCode::AllocationFailed,
                        "GPU memory budget exceeded: budget=" + std::to_string(gpu_budget_bytes_) +
                            " in_use=" + std::to_string(total_block_bytes()) +
                            " requested_block=" + std::to_string(block_size));
    }
    VkMemoryAllocateInfo alloc_info{};
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = block_size;
    alloc_info.memoryTypeIndex = memory_type;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    const VkResult result = vkAllocateMemory(device_, &alloc_info, nullptr, &memory);
    if (result != VK_SUCCESS) {
      return vk_error("vkAllocateMemory(block)", result);
    }
    GpuBlock block;
    block.id = next_block_id_++;
    block.memory = memory;
    block.memory_type = memory_type;
    block.size = block_size;
    const VkMemoryPropertyFlags flags = memory_props_.memoryTypes[memory_type].propertyFlags;
    block.host_coherent = (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    if ((flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0) {
      void* mapped = nullptr;
      const VkResult map_result = vkMapMemory(device_, memory, 0, block_size, 0, &mapped);
      if (map_result != VK_SUCCESS) {
        vkFreeMemory(device_, memory, nullptr);
        return vk_error("vkMapMemory(block)", map_result);
      }
      block.mapped = mapped;
    }
    block.free_ranges.emplace_back(0, block_size);
    blocks.push_back(std::move(block));
    best_block = &blocks.back();
    best_range = 0;
    best_offset = align_up(0, alignment);
  }

  // Carve [best_offset, best_offset+size) out of the chosen free range.
  const auto [range_offset, range_size] = best_block->free_ranges[best_range];
  const VkDeviceSize range_end = range_offset + range_size;
  best_block->free_ranges.erase(best_block->free_ranges.begin() +
                                static_cast<std::ptrdiff_t>(best_range));
  std::size_t insert_at = best_range;
  if (best_offset > range_offset) {
    best_block->free_ranges.insert(best_block->free_ranges.begin() +
                                       static_cast<std::ptrdiff_t>(insert_at),
                                   {range_offset, best_offset - range_offset});
    ++insert_at;
  }
  if (best_offset + size < range_end) {
    best_block->free_ranges.insert(best_block->free_ranges.begin() +
                                       static_cast<std::ptrdiff_t>(insert_at),
                                   {best_offset + size, range_end - (best_offset + size)});
  }
  suballocation_count_ += 1;
  return GpuAllocation{best_block->id, best_offset, size, false};
}

void VulkanDevice::gpu_free(const GpuAllocation& allocation) {
  if (allocation.block_id == 0) {
    return;
  }
  if (allocation.dedicated) {
    for (auto& [key, blocks] : gpu_pools_) {
      for (std::size_t i = 0; i < blocks.size(); ++i) {
        if (blocks[i].id == allocation.block_id) {
          release_block(blocks[i]);
          blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(i));
          dedicated_count_ -= 1;
          dedicated_bytes_ -= allocation.size;
          return;
        }
      }
    }
    return;
  }
  for (auto& [key, blocks] : gpu_pools_) {
    for (std::size_t b = 0; b < blocks.size(); ++b) {
      GpuBlock& block = blocks[b];
      if (block.id != allocation.block_id) {
        continue;
      }
      // Insert the freed range and coalesce with neighbours.
      VkDeviceSize start = allocation.offset;
      VkDeviceSize end = allocation.offset + allocation.size;
      std::vector<std::pair<VkDeviceSize, VkDeviceSize>> merged;
      bool inserted = false;
      for (const auto& range : block.free_ranges) {
        const VkDeviceSize range_end = range.first + range.second;
        if (range_end < start) {
          merged.push_back(range);
        } else if (end < range.first) {
          if (!inserted) {
            merged.emplace_back(start, end - start);
            inserted = true;
          }
          merged.push_back(range);
        } else {
          start = std::min(start, range.first);
          end = std::max(end, range_end);
        }
      }
      if (!inserted) {
        merged.emplace_back(start, end - start);
      }
      block.free_ranges = std::move(merged);
      suballocation_count_ -= 1;
      // Release fully-free blocks beyond one cached empty block per pool.
      if (block.fully_free()) {
        std::size_t empty_blocks = 0;
        for (const GpuBlock& other : blocks) {
          if (other.fully_free()) {
            ++empty_blocks;
          }
        }
        if (empty_blocks > 1) {
          release_block(block);
          blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(b));
        }
      }
      return;
    }
  }
}

Status VulkanDevice::flush_block_range(const GpuBlock& block, VkDeviceSize offset,
                                       VkDeviceSize size, bool invalidate) {
  if (block.host_coherent) {
    return ok_status();
  }
  const VkDeviceSize atom = non_coherent_atom_size_;
  const VkDeviceSize aligned_offset = offset & ~(atom - 1);
  VkDeviceSize aligned_size = align_up(offset + size, atom) - aligned_offset;
  if (aligned_offset + aligned_size > block.size) {
    aligned_size = VK_WHOLE_SIZE;
  }
  VkMappedMemoryRange range{};
  range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
  range.memory = block.memory;
  range.offset = aligned_offset;
  range.size = aligned_size;
  const VkResult result = invalidate ? vkInvalidateMappedMemoryRanges(device_, 1, &range)
                                     : vkFlushMappedMemoryRanges(device_, 1, &range);
  if (result != VK_SUCCESS) {
    return vk_error(invalidate ? "vkInvalidateMappedMemoryRanges" : "vkFlushMappedMemoryRanges",
                    result);
  }
  return ok_status();
}

GpuMemoryStats VulkanDevice::gpu_memory_stats() const {
  GpuMemoryStats stats;
  stats.allocated_bytes = alloc_bytes_;
  stats.suballocation_count = suballocation_count_;
  stats.dedicated_allocation_count = dedicated_count_;
  stats.dedicated_bytes = dedicated_bytes_;
  stats.budget_bytes = gpu_budget_bytes_;
  for (const auto& [key, blocks] : gpu_pools_) {
    for (const GpuBlock& block : blocks) {
      stats.block_count += 1;
      stats.block_bytes += block.size;
      for (const auto& range : block.free_ranges) {
        stats.free_bytes += range.second;
        stats.largest_free_range = std::max(stats.largest_free_range, range.second);
      }
    }
  }
  if (stats.free_bytes > 0) {
    stats.fragmentation_ratio =
        1.0 - static_cast<double>(stats.largest_free_range) / static_cast<double>(stats.free_bytes);
  }
  return stats;
}

// ---------------------------------------------------------------------------
// Swapchain
// ---------------------------------------------------------------------------

void VulkanDevice::destroy_swapchain_images(SwapchainEntry& entry) {
  for (ImageHandle handle : entry.images) {
    const auto it = images_.find(handle);
    if (it != images_.end()) {
      if (it->second.view != VK_NULL_HANDLE) {
        vkDestroyImageView(device_, it->second.view, nullptr);
      }
      images_.erase(it);
    }
  }
  entry.images.clear();
}


Status VulkanDevice::build_swapchain(SwapchainEntry& entry, std::uint32_t width,
                                     std::uint32_t height) {
#if defined(_WIN32)
  // The hidden surface window defines the Win32 surface extent; keep it
  // in sync so recreate_swapchain honors the requested size.
  // WIN-R6-DEFECT-001: sync explicitly and verify; a caps extent
  // that still disagrees after sync fails loudly below instead
  // of silently building a wrong-size swapchain.
  HWND hidden_hwnd = static_cast<HWND>(entry.native_window_handle);
  HiddenHostState* host_state = nullptr;
  std::uint32_t client_w = 0;
  std::uint32_t client_h = 0;
  if (hidden_hwnd != nullptr) {
    host_state = reinterpret_cast<HiddenHostState*>(GetWindowLongPtrW(hidden_hwnd, GWLP_USERDATA));
    if (host_state != nullptr) {
      sync_hidden_host_size(hidden_hwnd, host_state, width, height, &client_w, &client_h);
    }
  }
#endif
  VkSurfaceCapabilitiesKHR caps{};
  VkResult result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device_, entry.surface, &caps);
  if (result != VK_SUCCESS) {
    return vk_error("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", result);
  }
  std::uint32_t format_count = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device_, entry.surface, &format_count, nullptr);
  std::vector<VkSurfaceFormatKHR> formats(format_count);
  vkGetPhysicalDeviceSurfaceFormatsKHR(physical_device_, entry.surface, &format_count, formats.data());
  VkSurfaceFormatKHR chosen = formats.empty() ? VkSurfaceFormatKHR{VK_FORMAT_B8G8R8A8_SRGB,
                                                                    VK_COLOR_SPACE_SRGB_NONLINEAR_KHR}
                                              : formats[0];
  for (const auto& format : formats) {
    if ((format.format == VK_FORMAT_B8G8R8A8_SRGB || format.format == VK_FORMAT_R8G8B8A8_SRGB) &&
        format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      chosen = format;
      break;
    }
  }
  VkBool32 present_supported = VK_FALSE;
  vkGetPhysicalDeviceSurfaceSupportKHR(physical_device_, queue_family_, entry.surface,
                                       &present_supported);
  if (present_supported != VK_TRUE) {
    return make_error(ErrorCode::Unavailable, "graphics queue cannot present to this surface");
  }

  VkExtent2D extent{width, height};
  if (caps.currentExtent.width != 0xFFFFFFFFu) {
    extent = caps.currentExtent;
  } else {
    extent.width = extent.width < caps.minImageExtent.width ? caps.minImageExtent.width : extent.width;
    extent.width = extent.width > caps.maxImageExtent.width ? caps.maxImageExtent.width : extent.width;
    extent.height = extent.height < caps.minImageExtent.height ? caps.minImageExtent.height : extent.height;
    extent.height = extent.height > caps.maxImageExtent.height ? caps.maxImageExtent.height : extent.height;
  }
#if defined(_WIN32)
  if (hidden_hwnd != nullptr && host_state != nullptr &&
      (extent.width != width || extent.height != height)) {
    // Caps still disagree with the requested size after the
    // sync sequence. One fallback remains: some drivers only
    // report the true extent for a window that has been shown.
    // Show offscreen without activation, re-sync, re-query caps
    // once; the host stays offscreen thereafter.
    if (!host_state->shown) {
      SetWindowPos(hidden_hwnd, nullptr, -32000, -32000, static_cast<int>(width),
                   static_cast<int>(height), SWP_NOZORDER | SWP_NOACTIVATE);
      ShowWindow(hidden_hwnd, SW_SHOWNA);
      host_state->shown = true;
      pump_messages();
      sync_hidden_host_size(hidden_hwnd, host_state, width, height, &client_w, &client_h);
      VkSurfaceCapabilitiesKHR retry_caps{};
      if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device_, entry.surface,
                                                    &retry_caps) == VK_SUCCESS) {
        caps = retry_caps;
        if (caps.currentExtent.width != 0xFFFFFFFFu) {
          extent = caps.currentExtent;
        } else {
          extent = VkExtent2D{width, height};
          extent.width = extent.width < caps.minImageExtent.width ? caps.minImageExtent.width : extent.width;
          extent.width = extent.width > caps.maxImageExtent.width ? caps.maxImageExtent.width : extent.width;
          extent.height = extent.height < caps.minImageExtent.height ? caps.minImageExtent.height : extent.height;
          extent.height = extent.height > caps.maxImageExtent.height ? caps.maxImageExtent.height : extent.height;
        }
      }
    }
    if (extent.width != width || extent.height != height) {
      // Fail loudly: building at the caps extent would silently
      // break the requested-size contract (WIN-R6-DEFECT-001).
      return make_error(
          ErrorCode::Unavailable,
          "hidden surface extent mismatch: requested " + std::to_string(width) + "x" +
              std::to_string(height) + ", client " + std::to_string(client_w) + "x" +
              std::to_string(client_h) + ", caps current " +
              std::to_string(caps.currentExtent.width) + "x" +
              std::to_string(caps.currentExtent.height) + " min " +
              std::to_string(caps.minImageExtent.width) + "x" +
              std::to_string(caps.minImageExtent.height) + " max " +
              std::to_string(caps.maxImageExtent.width) + "x" +
              std::to_string(caps.maxImageExtent.height) + ", device " + info_.name);
    }
  }
#endif
  if (entry.headless_surface && (extent.width != width || extent.height != height)) {
    // Headless surfaces are application-sized; a fixed caps
    // extent that disagrees with the request must not silently
    // produce a wrong-size swapchain (WIN-R6-DEFECT-001).
    return make_error(ErrorCode::Unavailable,
                      "headless surface extent mismatch: requested " + std::to_string(width) +
                          "x" + std::to_string(height) + ", caps current " +
                          std::to_string(caps.currentExtent.width) + "x" +
                          std::to_string(caps.currentExtent.height) + " min " +
                          std::to_string(caps.minImageExtent.width) + "x" +
                          std::to_string(caps.minImageExtent.height) + " max " +
                          std::to_string(caps.maxImageExtent.width) + "x" +
                          std::to_string(caps.maxImageExtent.height) + ", device " + info_.name);
  }
  if (extent.width == 0 || extent.height == 0) {
    // Minimized/zero-extent surfaces must not reach
    // vkCreateSwapchainKHR; recoverable by recreate after the
    // window is restored (same semantics as OUT_OF_DATE).
    return make_error(ErrorCode::Unavailable,
                      "surface extent is zero (window minimized?); recreate after restore");
  }
  if (!entry.headless_surface && !entry.metal_surface &&
      entry.native_window_handle == nullptr &&
      (extent.width != width || extent.height != height)) {
    // Real-window surface: caps.currentExtent is the window
    // client size and wins (stage-6 contract: swapchain ==
    // client size). A caller passing a stale size gets a
    // named diagnostic instead of silent divergence;
    // swapchain_extent() exposes the built size.
    WF_LOG_WARN("rhi", "swapchain extent " + std::to_string(extent.width) + "x" +
                           std::to_string(extent.height) + " differs from requested " +
                           std::to_string(width) + "x" + std::to_string(height) +
                           "; built at window client size");
  }
  std::uint32_t image_count = caps.minImageCount + 1;
  if (caps.maxImageCount > 0 && image_count > caps.maxImageCount) {
    image_count = caps.maxImageCount;
  }

  VkSwapchainCreateInfoKHR info{};
  info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  info.surface = entry.surface;
  info.minImageCount = image_count;
  info.imageFormat = chosen.format;
  info.imageColorSpace = chosen.colorSpace;
  info.imageExtent = extent;
  info.imageArrayLayers = 1;
  info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  info.preTransform = caps.currentTransform;
  info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  info.clipped = VK_TRUE;
  info.oldSwapchain = entry.swapchain;

  VkSwapchainKHR new_swapchain = VK_NULL_HANDLE;
  result = vkCreateSwapchainKHR(device_, &info, nullptr, &new_swapchain);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateSwapchainKHR", result);
  }
  if (entry.swapchain != VK_NULL_HANDLE) {
    vkDestroySwapchainKHR(device_, entry.swapchain, nullptr);
  }
  entry.swapchain = new_swapchain;
  entry.format = chosen.format;
  entry.extent = extent;

  destroy_swapchain_images(entry);
  std::uint32_t count = 0;
  vkGetSwapchainImagesKHR(device_, entry.swapchain, &count, nullptr);
  std::vector<VkImage> vk_images(count);
  vkGetSwapchainImagesKHR(device_, entry.swapchain, &count, vk_images.data());
  for (VkImage vk_image : vk_images) {
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = vk_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = chosen.format;
    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.layerCount = 1;
    VkImageView view = VK_NULL_HANDLE;
    result = vkCreateImageView(device_, &view_info, nullptr, &view);
    if (result != VK_SUCCESS) {
      return vk_error("vkCreateImageView(swapchain)", result);
    }
    ImageEntry image_entry;
    image_entry.image = vk_image;
    image_entry.view = view;
    image_entry.format = from_vk_format(chosen.format);
    image_entry.width = extent.width;
    image_entry.height = extent.height;
    image_entry.swapchain_owned = true;
    const ImageHandle handle = next_handle_++;
    images_[handle] = image_entry;
    entry.images.push_back(handle);
  }
  return ok_status();
}

Result<SwapchainHandle> VulkanDevice::create_swapchain(Window& window, std::uint32_t width,
                                                       std::uint32_t height) {
  SwapchainEntry entry;
  VkResult result = VK_SUCCESS;
  // Size handed to build_swapchain. The Cocoa branch
  // overrides this with the drawable-pixel size the
  // metal91 validation derives (logical * scale);
  // every other backend keeps the requested size.
  std::uint32_t build_width = width;
  std::uint32_t build_height = height;
  if (window.backend() != WindowBackend::Headless && !window.visible()) {
    // Stage-6 contract (W6-G5): an invisible real window
    // must not report swapchain init success.
    return make_error(ErrorCode::Unavailable,
                      "window not visible; swapchain creation refused");
  }
  if (window.backend() == WindowBackend::Headless) {
    bool use_win32_host = !headless_surface_supported_;
    if (headless_surface_supported_) {
      VkHeadlessSurfaceCreateInfoEXT info{};
      info.sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT;
      result = vkCreateHeadlessSurfaceEXT(instance_, &info, nullptr, &entry.surface);
      if (result == VK_SUCCESS) {
        entry.headless_surface = true;
#if defined(_WIN32)
        // A headless surface is application-sized by contract
        // (caps.currentExtent == 0xFFFFFFFF). Some drivers
        // (SwiftShader) instead report a fixed default extent
        // (1280x720), which cannot honor requested sizes;
        // fall back to the Win32 hidden host, whose size the
        // engine controls (WIN-R6-DEFECT-001).
        VkSurfaceCapabilitiesKHR probe{};
        if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_device_, entry.surface,
                                                      &probe) == VK_SUCCESS &&
            probe.currentExtent.width != 0xFFFFFFFFu) {
          vkDestroySurfaceKHR(instance_, entry.surface, nullptr);
          entry.surface = VK_NULL_HANDLE;
          entry.headless_surface = false;
          use_win32_host = true;
          result = VK_SUCCESS;
        }
#endif
      }
    }
    if (use_win32_host) {
#if defined(_WIN32)
      // Windows software drivers (Mesa lavapipe) expose Win32 surfaces
      // but not VK_EXT_headless_surface; use a hidden window as the
      // surface host for headless rendering.
      HINSTANCE hinstance = GetModuleHandleW(nullptr);
      WNDCLASSEXW wc{};
      wc.cbSize = sizeof(wc);
      wc.lpfnWndProc = hidden_host_wndproc;
      wc.hInstance = hinstance;
      wc.lpszClassName = L"WEFTFORGE_HIDDEN_SURFACE";
      if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return make_error(ErrorCode::Unavailable, "hidden Win32 surface class registration failed");
      }
      HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"WEFTFORGE", WS_POPUP, 0, 0,
                                  static_cast<int>(width), static_cast<int>(height), nullptr,
                                  nullptr, hinstance, nullptr);
      if (hwnd == nullptr) {
        return make_error(ErrorCode::Unavailable, "hidden Win32 surface window creation failed");
      }
      auto* host_state = new HiddenHostState();
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(host_state));
      entry.native_window_handle = hwnd;
      VkWin32SurfaceCreateInfoKHR info{};
      info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
      info.hinstance = hinstance;
      info.hwnd = hwnd;
      result = vkCreateWin32SurfaceKHR(instance_, &info, nullptr, &entry.surface);
#else
      return make_error(ErrorCode::Unavailable, "VK_EXT_headless_surface not supported by driver");
#endif
    }
  } else if (window.backend() == WindowBackend::Win32) {
#if defined(_WIN32)
    // Real Win32 window surface (WF-M6-021). The window is
    // owned by the Window object; the RHI never destroys it
    // (native_window_handle stays null so the hidden-host
    // cleanup paths do not fire).
    if (window.native_window() == nullptr) {
      return make_error(ErrorCode::Unavailable, "Win32 window handle is null");
    }
    VkWin32SurfaceCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    info.hinstance = static_cast<HINSTANCE>(window.native_display());
    info.hwnd = static_cast<HWND>(window.native_window());
    result = vkCreateWin32SurfaceKHR(instance_, &info, nullptr, &entry.surface);
#else
    return make_error(ErrorCode::Unavailable, "Win32 surface support not compiled in");
#endif
  } else if (window.backend() == WindowBackend::Cocoa) {
    // Ninety-second cut B group: Cocoa swapchain over
    // VK_EXT_metal_surface, decided by the cocoa92 /
    // metal91 decision layer (extension probe over the
    // enabled extension lists, create-parameter
    // validation). Off APPLE the decision refuses by
    // the pre-existing name CocoaMetalSurfaceNotWired;
    // on APPLE a missing extension or an invalid
    // layer/size/scale refuses by its metal91 name,
    // never a fallback to another surface type. The
    // CAMetalLayer stays owned by the Window
    // (native_window_handle stays null, like the real
    // Win32 window). Mac real-machine run and real
    // GPU NOT_VERIFIED: no Mac in the preparation VM,
    // llvmpipe is not a substitute.
    //
    // Swapchain-choice conflict, stated plainly: the
    // shared build_swapchain below re-chooses format
    // (sRGB BGRA8/RGBA8 first, else formats[0]), FIFO
    // present, extent, image count, color-attachment +
    // transfer-src usage, preTransform =
    // caps.currentTransform and opaque composite
    // alpha without checking supportedCompositeAlpha.
    // metal91 choose_swapchain prefers BGRA8 UNORM and
    // requires identity transform / opaque alpha /
    // color-attachment usage by name. That choice is
    // deliberately not used as a gate here: unifying
    // it would change every backend's swapchain
    // choice, and gating on it could refuse Mac paths
    // build_swapchain would accept. Surface creation
    // is decision-layer wired; swapchain choice
    // unification is a later, separately verified
    // step.
#if defined(__APPLE__)
    const render::cocoa92::Decision decision =
        render::cocoa92::decide_cocoa_rhi(
            true,
            render::cocoa92::make_probe(
                enabled_instance_extensions_,
                enabled_device_extensions_),
            render::cocoa92::make_create_params(
                window.native_window(), window.width(),
                window.height(),
                static_cast<double>(window.dpi_scale())));
    if (!decision.proceed()) {
      return make_error(ErrorCode::Unavailable, decision.message);
    }
    const auto create_metal_surface =
        reinterpret_cast<PFN_vkCreateMetalSurfaceEXT>(
            vkGetInstanceProcAddr(instance_,
                                  "vkCreateMetalSurfaceEXT"));
    if (create_metal_surface == nullptr) {
      return make_error(
          ErrorCode::Unavailable,
          std::string(
              render::cocoa92::kRefusalCreateFunctionMissing) +
              ": vkGetInstanceProcAddr returned null for "
              "vkCreateMetalSurfaceEXT although "
              "VK_EXT_metal_surface was enabled; refusing "
              "instead of falling back, Mac run "
              "NOT_VERIFIED");
    }
    VkMetalSurfaceCreateInfoEXT info{};
    info.sType =
        VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT;
    info.pLayer =
        static_cast<const CAMetalLayer*>(window.native_window());
    result = create_metal_surface(instance_, &info, nullptr,
                                  &entry.surface);
    if (result != VK_SUCCESS) {
      return vk_error("vkCreateMetalSurfaceEXT", result);
    }
    entry.metal_surface = true;
    build_width = decision.drawable_width;
    build_height = decision.drawable_height;
#else
    const render::cocoa92::Decision decision =
        render::cocoa92::decide_cocoa_rhi(
            false, render::metal91::ExtensionProbe{},
            render::metal91::CreateParams{});
    return make_error(ErrorCode::Unavailable, decision.message);
#endif
  } else {
#if defined(WF_HAVE_X11)
    VkXlibSurfaceCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
    info.dpy = static_cast<Display*>(window.native_display());
    info.window = static_cast<::Window>(reinterpret_cast<std::uintptr_t>(window.native_window()));
    result = vkCreateXlibSurfaceKHR(instance_, &info, nullptr, &entry.surface);
#else
    return make_error(ErrorCode::Unavailable, "X11 surface support not compiled in");
#endif
  }
  if (result != VK_SUCCESS) {
#if defined(_WIN32)
    if (entry.native_window_handle != nullptr) {
      delete reinterpret_cast<HiddenHostState*>(
          GetWindowLongPtrW(static_cast<HWND>(entry.native_window_handle), GWLP_USERDATA));
      DestroyWindow(static_cast<HWND>(entry.native_window_handle));
    }
#endif
    return vk_error("create surface", result);
  }
  const Status built = build_swapchain(entry, build_width, build_height);
  if (!built.ok()) {
    vkDestroySurfaceKHR(instance_, entry.surface, nullptr);
#if defined(_WIN32)
    if (entry.native_window_handle != nullptr) {
      delete reinterpret_cast<HiddenHostState*>(
          GetWindowLongPtrW(static_cast<HWND>(entry.native_window_handle), GWLP_USERDATA));
      DestroyWindow(static_cast<HWND>(entry.native_window_handle));
    }
#endif
    return built.error();
  }
  const SwapchainHandle handle = next_handle_++;
  swapchains_[handle] = std::move(entry);
  return handle;
}

Format VulkanDevice::swapchain_format(SwapchainHandle swapchain) const {
  const auto it = swapchains_.find(swapchain);
  return it == swapchains_.end() ? Format::Undefined : from_vk_format(it->second.format);
}

void VulkanDevice::swapchain_extent(SwapchainHandle swapchain, std::uint32_t* width,
                                    std::uint32_t* height) const {
  const auto it = swapchains_.find(swapchain);
  if (it == swapchains_.end()) {
    *width = 0;
    *height = 0;
    return;
  }
  *width = it->second.extent.width;
  *height = it->second.extent.height;
}

Result<PresentResult> VulkanDevice::recreate_swapchain(SwapchainHandle swapchain, std::uint32_t width,
                                                       std::uint32_t height) {
  const auto it = swapchains_.find(swapchain);
  if (it == swapchains_.end()) {
    return make_error(ErrorCode::NotFound, "unknown swapchain handle");
  }
  vkDeviceWaitIdle(device_);
  const Status built = build_swapchain(it->second, width, height);
  if (!built.ok()) {
    return built.error();
  }
  return PresentResult::Ok;
}

void VulkanDevice::destroy_swapchain(SwapchainHandle swapchain) {
  const auto it = swapchains_.find(swapchain);
  if (it == swapchains_.end()) {
    return;
  }
  vkDeviceWaitIdle(device_);
  destroy_swapchain_images(it->second);
  vkDestroySwapchainKHR(device_, it->second.swapchain, nullptr);
  vkDestroySurfaceKHR(instance_, it->second.surface, nullptr);
#if defined(_WIN32)
  if (it->second.native_window_handle != nullptr) {
    delete reinterpret_cast<HiddenHostState*>(
        GetWindowLongPtrW(static_cast<HWND>(it->second.native_window_handle), GWLP_USERDATA));
    DestroyWindow(static_cast<HWND>(it->second.native_window_handle));
  }
#endif
  swapchains_.erase(it);
}

Result<FrameContext> VulkanDevice::begin_frame(SwapchainHandle swapchain) {
  const auto it = swapchains_.find(swapchain);
  if (it == swapchains_.end()) {
    return make_error(ErrorCode::NotFound, "unknown swapchain handle");
  }
  SwapchainEntry& entry = it->second;
  FrameSlot& frame = frames_[frame_index_];
  vkWaitForFences(device_, 1, &frame.in_flight, VK_TRUE, UINT64_MAX);
  std::uint32_t image_index = 0;
  const VkResult result = vkAcquireNextImageKHR(device_, entry.swapchain, UINT64_MAX,
                                                frame.image_available, VK_NULL_HANDLE, &image_index);
  if (result == VK_ERROR_OUT_OF_DATE_KHR) {
    return make_error(ErrorCode::Unavailable, "swapchain out of date; recreate required");
  }
  if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
    return vk_error("vkAcquireNextImageKHR", result);
  }
  vkResetFences(device_, 1, &frame.in_flight);
  entry.current_image_index = image_index;
  entry.frame_active = true;
  frame.wrapper->begin();
  FrameContext context;
  context.command_buffer = frame.wrapper.get();
  context.image = entry.images[image_index];
  context.image_index = image_index;
  context.width = entry.extent.width;
  context.height = entry.extent.height;
  return context;
}

Result<PresentResult> VulkanDevice::end_frame(SwapchainHandle swapchain) {
  const auto it = swapchains_.find(swapchain);
  if (it == swapchains_.end()) {
    return make_error(ErrorCode::NotFound, "unknown swapchain handle");
  }
  SwapchainEntry& entry = it->second;
  FrameSlot& frame = frames_[frame_index_];
  frame.wrapper->end();

  VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo submit{};
  submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit.waitSemaphoreCount = 1;
  submit.pWaitSemaphores = &frame.image_available;
  submit.pWaitDstStageMask = &wait_stage;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &frame.cmd;
  submit.signalSemaphoreCount = 1;
  submit.pSignalSemaphores = &frame.render_finished;
  VkResult result = vkQueueSubmit(queue_, 1, &submit, frame.in_flight);
  if (result != VK_SUCCESS) {
    return vk_error("vkQueueSubmit(frame)", result);
  }

  VkPresentInfoKHR present{};
  present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  present.waitSemaphoreCount = 1;
  present.pWaitSemaphores = &frame.render_finished;
  present.swapchainCount = 1;
  present.pSwapchains = &entry.swapchain;
  present.pImageIndices = &entry.current_image_index;
  result = vkQueuePresentKHR(queue_, &present);
  entry.frame_active = false;
  frame_index_ = (frame_index_ + 1) % kFramesInFlight;
  if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
    return PresentResult::RecreateNeeded;
  }
  if (result != VK_SUCCESS) {
    return vk_error("vkQueuePresentKHR", result);
  }
  return PresentResult::Ok;
}

// ---------------------------------------------------------------------------
// Buffers and images
// ---------------------------------------------------------------------------

Result<BufferHandle> VulkanDevice::create_buffer(const BufferDesc& desc, const void* initial_data) {
  if (desc.size == 0) {
    return make_error(ErrorCode::InvalidArgument, "buffer size must be non-zero");
  }
  VkBufferCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  info.size = desc.size;
  info.usage = to_vk_buffer_usage(desc.usage);
  if (!desc.host_visible) {
    info.usage |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  }
  info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  VkBuffer buffer = VK_NULL_HANDLE;
  VkResult result = vkCreateBuffer(device_, &info, nullptr, &buffer);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateBuffer", result);
  }
  VkMemoryRequirements requirements{};
  vkGetBufferMemoryRequirements(device_, buffer, &requirements);
  const VkMemoryPropertyFlags props =
      desc.host_visible ? (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                        : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  auto type = find_memory_type(requirements.memoryTypeBits, props);
  if (!type.ok()) {
    vkDestroyBuffer(device_, buffer, nullptr);
    return type.error();
  }
  auto allocation = gpu_allocate(requirements, type.value(), 0);
  if (!allocation.ok()) {
    vkDestroyBuffer(device_, buffer, nullptr);
    return allocation.error();
  }
  const GpuBlock* block = find_block(allocation.value().block_id);
  vkBindBufferMemory(device_, buffer, block->memory, allocation.value().offset);

  BufferEntry entry;
  entry.buffer = buffer;
  entry.allocation = allocation.value();
  entry.size = desc.size;
  entry.allocation_size = requirements.size;
  entry.host_visible = desc.host_visible;
  const BufferHandle handle = next_handle_++;
  buffers_[handle] = entry;
  alloc_count_ += 1;
  alloc_bytes_ += requirements.size;

  if (initial_data != nullptr) {
    if (desc.host_visible) {
      const Status written = write_buffer(handle, 0, initial_data, desc.size);
      if (!written.ok()) {
        destroy_buffer(handle);
        return written.error();
      }
    } else {
      BufferDesc staging_desc;
      staging_desc.size = desc.size;
      staging_desc.usage = BufferUsage::TransferSrc;
      staging_desc.host_visible = true;
      auto staging = create_buffer(staging_desc, initial_data);
      if (!staging.ok()) {
        destroy_buffer(handle);
        return staging.error();
      }
      auto cmd = create_command_buffer();
      if (!cmd.ok()) {
        destroy_buffer(staging.value());
        destroy_buffer(handle);
        return cmd.error();
      }
      cmd.value()->begin();
      cmd.value()->copy_buffer(staging.value(), handle, desc.size);
      cmd.value()->end();
      const Status submitted = submit_and_wait(*cmd.value());
      destroy_buffer(staging.value());
      if (!submitted.ok()) {
        destroy_buffer(handle);
        return submitted.error();
      }
    }
  }
  return handle;
}

Status VulkanDevice::write_buffer(BufferHandle buffer, std::uint64_t offset, const void* data,
                                  std::uint64_t size) {
  const auto it = buffers_.find(buffer);
  if (it == buffers_.end()) {
    return make_error(ErrorCode::NotFound, "unknown buffer handle");
  }
  if (!it->second.host_visible) {
    return make_error(ErrorCode::InvalidArgument, "buffer is not host-visible");
  }
  if (offset + size > it->second.size) {
    return make_error(ErrorCode::OutOfRange, "buffer write exceeds size");
  }
  const GpuBlock* block = find_block(it->second.allocation.block_id);
  if (block == nullptr || block->mapped == nullptr) {
    return make_error(ErrorCode::Internal, "host-visible buffer block is not mapped");
  }
  auto* destination = static_cast<std::uint8_t*>(block->mapped) + it->second.allocation.offset +
                      offset;
  std::memcpy(destination, data, static_cast<std::size_t>(size));
  return flush_block_range(*block, it->second.allocation.offset + offset, size, false);
}

Status VulkanDevice::read_buffer(BufferHandle buffer, std::uint64_t offset, void* out,
                                 std::uint64_t size) {
  const auto it = buffers_.find(buffer);
  if (it == buffers_.end()) {
    return make_error(ErrorCode::NotFound, "unknown buffer handle");
  }
  if (!it->second.host_visible) {
    return make_error(ErrorCode::InvalidArgument, "buffer is not host-visible");
  }
  if (offset + size > it->second.size) {
    return make_error(ErrorCode::OutOfRange, "buffer read exceeds size");
  }
  const GpuBlock* block = find_block(it->second.allocation.block_id);
  if (block == nullptr || block->mapped == nullptr) {
    return make_error(ErrorCode::Internal, "host-visible buffer block is not mapped");
  }
  if (Status flushed = flush_block_range(*block, it->second.allocation.offset + offset, size, true);
      !flushed.ok()) {
    return flushed;
  }
  const auto* source = static_cast<const std::uint8_t*>(block->mapped) +
                       it->second.allocation.offset + offset;
  std::memcpy(out, source, static_cast<std::size_t>(size));
  return ok_status();
}

void VulkanDevice::destroy_buffer(BufferHandle buffer) {
  const auto it = buffers_.find(buffer);
  if (it == buffers_.end()) {
    return;
  }
  const VkDeviceSize allocation_size = it->second.allocation_size;
  const GpuAllocation allocation = it->second.allocation;
  vkDestroyBuffer(device_, it->second.buffer, nullptr);
  gpu_free(allocation);
  alloc_count_ -= 1;
  alloc_bytes_ -= allocation_size;
  buffers_.erase(it);
}

Result<ImageHandle> VulkanDevice::create_image(const ImageDesc& desc) {
  if (desc.width == 0 || desc.height == 0) {
    return make_error(ErrorCode::InvalidArgument, "image size must be non-zero");
  }
  VkImageCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  info.imageType = VK_IMAGE_TYPE_2D;
  info.format = to_vk_format(desc.format);
  info.extent = {desc.width, desc.height, 1};
  info.mipLevels = desc.mip_levels;
  info.arrayLayers = 1;
  info.samples = VK_SAMPLE_COUNT_1_BIT;
  info.tiling = VK_IMAGE_TILING_OPTIMAL;
  info.usage = to_vk_image_usage(desc.usage);
  info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VkImage image = VK_NULL_HANDLE;
  VkResult result = vkCreateImage(device_, &info, nullptr, &image);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateImage", result);
  }
  VkMemoryRequirements requirements{};
  vkGetImageMemoryRequirements(device_, image, &requirements);
  auto type = find_memory_type(requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  if (!type.ok()) {
    vkDestroyImage(device_, image, nullptr);
    return type.error();
  }
  auto allocation = gpu_allocate(requirements, type.value(), 1);
  if (!allocation.ok()) {
    vkDestroyImage(device_, image, nullptr);
    return allocation.error();
  }
  const GpuBlock* block = find_block(allocation.value().block_id);
  vkBindImageMemory(device_, image, block->memory, allocation.value().offset);

  VkImageViewCreateInfo view_info{};
  view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  view_info.image = image;
  view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
  view_info.format = info.format;
  view_info.subresourceRange.aspectMask =
      is_depth_format(desc.format) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
  view_info.subresourceRange.levelCount = desc.mip_levels;
  view_info.subresourceRange.layerCount = 1;
  VkImageView view = VK_NULL_HANDLE;
  result = vkCreateImageView(device_, &view_info, nullptr, &view);
  if (result != VK_SUCCESS) {
    vkDestroyImage(device_, image, nullptr);
    gpu_free(allocation.value());
    return vk_error("vkCreateImageView", result);
  }

  ImageEntry entry;
  entry.image = image;
  entry.view = view;
  entry.allocation = allocation.value();
  entry.allocation_size = requirements.size;
  entry.format = desc.format;
  entry.width = desc.width;
  entry.height = desc.height;
  const ImageHandle handle = next_handle_++;
  images_[handle] = entry;
  alloc_count_ += 1;
  alloc_bytes_ += requirements.size;
  return handle;
}

void VulkanDevice::destroy_image(ImageHandle image) {
  const auto it = images_.find(image);
  if (it == images_.end() || it->second.swapchain_owned) {
    return;
  }
  const VkDeviceSize allocation_size = it->second.allocation_size;
  const GpuAllocation allocation = it->second.allocation;
  vkDestroyImageView(device_, it->second.view, nullptr);
  vkDestroyImage(device_, it->second.image, nullptr);
  gpu_free(allocation);
  alloc_count_ -= 1;
  alloc_bytes_ -= allocation_size;
  images_.erase(it);
}

Format VulkanDevice::image_format(ImageHandle image) const {
  const auto it = images_.find(image);
  return it == images_.end() ? Format::Undefined : it->second.format;
}

Result<SamplerHandle> VulkanDevice::create_sampler(const SamplerDesc& desc) {
  VkSamplerCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  info.magFilter = desc.mag_filter == Filter::Linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
  info.minFilter = desc.min_filter == Filter::Linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
  info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  const auto address = [](AddressMode mode) {
    switch (mode) {
      case AddressMode::ClampToEdge: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
      case AddressMode::MirroredRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
      default: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }
  };
  info.addressModeU = address(desc.address_u);
  info.addressModeV = address(desc.address_v);
  info.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  info.anisotropyEnable = (desc.anisotropy && anisotropy_supported_) ? VK_TRUE : VK_FALSE;
  info.maxAnisotropy = info.anisotropyEnable ? max_anisotropy_ : 1.0f;
  info.minLod = 0.0f;
  info.maxLod = VK_LOD_CLAMP_NONE;
  VkSampler sampler = VK_NULL_HANDLE;
  const VkResult result = vkCreateSampler(device_, &info, nullptr, &sampler);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateSampler", result);
  }
  const SamplerHandle handle = next_handle_++;
  samplers_[handle] = sampler;
  return handle;
}

void VulkanDevice::destroy_sampler(SamplerHandle sampler) {
  const auto it = samplers_.find(sampler);
  if (it == samplers_.end()) {
    return;
  }
  vkDestroySampler(device_, it->second, nullptr);
  samplers_.erase(it);
}

Result<ShaderModuleHandle> VulkanDevice::create_shader_module(const std::uint32_t* spirv,
                                                              std::size_t word_count) {
  if (spirv == nullptr || word_count == 0) {
    return make_error(ErrorCode::InvalidArgument, "empty SPIR-V module");
  }
  // Validate the SPIR-V header before handing bytes to the driver: a bogus
  // bound field can make driver parsers allocate unbounded memory.
  constexpr std::uint32_t kSpirvMagic = 0x07230203u;
  if (word_count < 5 || spirv[0] != kSpirvMagic) {
    return make_error(ErrorCode::ParseError, "invalid SPIR-V header magic");
  }
  const std::uint32_t bound = spirv[3];
  if (bound == 0 || bound > 1000000u) {
    return make_error(ErrorCode::ParseError, "invalid SPIR-V id bound");
  }
  // Structural scan: every instruction must fit inside the module, and a
  // usable shader module needs an entry point and a memory model. This
  // keeps truncated modules away from driver compilers.
  bool has_entry_point = false;
  bool has_memory_model = false;
  std::size_t offset = 5;
  while (offset < word_count) {
    const std::uint32_t instruction = spirv[offset];
    const std::uint32_t instruction_words = instruction >> 16;
    const std::uint32_t opcode = instruction & 0xFFFFu;
    if (instruction_words == 0 || offset + instruction_words > word_count) {
      return make_error(ErrorCode::ParseError, "truncated SPIR-V instruction");
    }
    if (opcode == 15) has_entry_point = true;   // OpEntryPoint
    if (opcode == 14) has_memory_model = true;  // OpMemoryModel
    offset += instruction_words;
  }
  if (offset != word_count || !has_entry_point || !has_memory_model) {
    return make_error(ErrorCode::ParseError, "SPIR-V module lacks entry point or memory model");
  }
  VkShaderModuleCreateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  info.codeSize = word_count * sizeof(std::uint32_t);
  info.pCode = spirv;
  VkShaderModule shader = VK_NULL_HANDLE;
  const VkResult result = vkCreateShaderModule(device_, &info, nullptr, &shader);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateShaderModule", result);
  }
  const ShaderModuleHandle handle = next_handle_++;
  shaders_[handle] = shader;
  return handle;
}

void VulkanDevice::destroy_shader_module(ShaderModuleHandle shader) {
  const auto it = shaders_.find(shader);
  if (it == shaders_.end()) {
    return;
  }
  vkDestroyShaderModule(device_, it->second, nullptr);
  shaders_.erase(it);
}

Result<PipelineHandle> VulkanDevice::create_pipeline(const PipelineDesc& desc) {
  const auto vs_it = shaders_.find(desc.vertex_shader);
  const auto fs_it = shaders_.find(desc.fragment_shader);
  if (vs_it == shaders_.end() || fs_it == shaders_.end()) {
    return make_error(ErrorCode::NotFound, "shader module handle not found");
  }

  std::vector<VkDescriptorSetLayoutBinding> bindings;
  for (const auto& binding : desc.descriptors) {
    VkDescriptorSetLayoutBinding vk_binding{};
    vk_binding.binding = binding.binding;
    vk_binding.descriptorType = to_vk_descriptor_type(binding.type);
    vk_binding.descriptorCount = 1;
    vk_binding.stageFlags = to_vk_stages(binding.stages);
    bindings.push_back(vk_binding);
  }
  VkDescriptorSetLayoutCreateInfo set_layout_info{};
  set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  set_layout_info.bindingCount = static_cast<std::uint32_t>(bindings.size());
  set_layout_info.pBindings = bindings.empty() ? nullptr : bindings.data();
  VkDescriptorSetLayout set_layout = VK_NULL_HANDLE;
  VkResult result = vkCreateDescriptorSetLayout(device_, &set_layout_info, nullptr, &set_layout);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateDescriptorSetLayout", result);
  }

  VkPushConstantRange push_range{};
  push_range.stageFlags = to_vk_stages(desc.push_constant_stages);
  push_range.offset = 0;
  push_range.size = desc.push_constant_size;

  VkPipelineLayoutCreateInfo layout_info{};
  layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  layout_info.setLayoutCount = 1;
  layout_info.pSetLayouts = &set_layout;
  layout_info.pushConstantRangeCount = desc.push_constant_size > 0 ? 1 : 0;
  layout_info.pPushConstantRanges = desc.push_constant_size > 0 ? &push_range : nullptr;
  VkPipelineLayout layout = VK_NULL_HANDLE;
  result = vkCreatePipelineLayout(device_, &layout_info, nullptr, &layout);
  if (result != VK_SUCCESS) {
    vkDestroyDescriptorSetLayout(device_, set_layout, nullptr);
    return vk_error("vkCreatePipelineLayout", result);
  }

  VkPipelineShaderStageCreateInfo stages[2]{};
  stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
  stages[0].module = vs_it->second;
  stages[0].pName = "main";
  stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
  stages[1].module = fs_it->second;
  stages[1].pName = "main";

  std::vector<VkVertexInputBindingDescription> vk_bindings;
  std::vector<VkVertexInputAttributeDescription> vk_attributes;
  for (std::uint32_t b = 0; b < desc.vertex_bindings.size(); ++b) {
    VkVertexInputBindingDescription binding{};
    binding.binding = b;
    binding.stride = desc.vertex_bindings[b].stride;
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    vk_bindings.push_back(binding);
    for (const auto& attribute : desc.vertex_bindings[b].attributes) {
      VkVertexInputAttributeDescription vk_attribute{};
      vk_attribute.location = attribute.location;
      vk_attribute.binding = b;
      vk_attribute.format = to_vk_format(attribute.format);
      vk_attribute.offset = attribute.offset;
      vk_attributes.push_back(vk_attribute);
    }
  }
  VkPipelineVertexInputStateCreateInfo vertex_input{};
  vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  vertex_input.vertexBindingDescriptionCount = static_cast<std::uint32_t>(vk_bindings.size());
  vertex_input.pVertexBindingDescriptions = vk_bindings.empty() ? nullptr : vk_bindings.data();
  vertex_input.vertexAttributeDescriptionCount = static_cast<std::uint32_t>(vk_attributes.size());
  vertex_input.pVertexAttributeDescriptions = vk_attributes.empty() ? nullptr : vk_attributes.data();

  VkPipelineInputAssemblyStateCreateInfo input_assembly{};
  input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
  input_assembly.topology = desc.topology == PrimitiveTopology::LineList
                                ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST
                                : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

  VkPipelineViewportStateCreateInfo viewport_state{};
  viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
  viewport_state.viewportCount = 1;
  viewport_state.scissorCount = 1;

  VkPipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
  rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
  rasterizer.cullMode = desc.cull_mode == CullMode::Back    ? VK_CULL_MODE_BACK_BIT
                        : desc.cull_mode == CullMode::Front ? VK_CULL_MODE_FRONT_BIT
                                                            : VK_CULL_MODE_NONE;
  rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
  rasterizer.lineWidth = 1.0f;

  VkPipelineMultisampleStateCreateInfo multisample{};
  multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
  multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

  VkPipelineDepthStencilStateCreateInfo depth_stencil{};
  depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
  depth_stencil.depthTestEnable = desc.depth_test ? VK_TRUE : VK_FALSE;
  depth_stencil.depthWriteEnable = desc.depth_write ? VK_TRUE : VK_FALSE;
  depth_stencil.depthCompareOp = desc.depth_compare == CompareOp::LessOrEqual ? VK_COMPARE_OP_LESS_OR_EQUAL
                                 : desc.depth_compare == CompareOp::Greater   ? VK_COMPARE_OP_GREATER
                                 : desc.depth_compare == CompareOp::Always    ? VK_COMPARE_OP_ALWAYS
                                                                              : VK_COMPARE_OP_LESS;

  VkPipelineColorBlendAttachmentState blend_attachment{};
  blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                    VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
  blend_attachment.blendEnable = desc.alpha_blend ? VK_TRUE : VK_FALSE;
  if (desc.alpha_blend) {
    blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
    blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;
  }
  VkPipelineColorBlendStateCreateInfo blend_state{};
  blend_state.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
  blend_state.attachmentCount = desc.color_format == Format::Undefined ? 0 : 1;
  blend_state.pAttachments = desc.color_format == Format::Undefined ? nullptr : &blend_attachment;

  VkDynamicState dynamic_states[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dynamic_state{};
  dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
  dynamic_state.dynamicStateCount = 2;
  dynamic_state.pDynamicStates = dynamic_states;

  VkFormat color_format = to_vk_format(desc.color_format);
  VkFormat depth_format = to_vk_format(desc.depth_format);
  VkPipelineRenderingCreateInfo rendering_info{};
  rendering_info.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
  rendering_info.colorAttachmentCount = desc.color_format == Format::Undefined ? 0 : 1;
  rendering_info.pColorAttachmentFormats =
      desc.color_format == Format::Undefined ? nullptr : &color_format;
  rendering_info.depthAttachmentFormat = depth_format;

  VkGraphicsPipelineCreateInfo pipeline_info{};
  pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
  pipeline_info.pNext = &rendering_info;
  pipeline_info.stageCount = 2;
  pipeline_info.pStages = stages;
  pipeline_info.pVertexInputState = &vertex_input;
  pipeline_info.pInputAssemblyState = &input_assembly;
  pipeline_info.pViewportState = &viewport_state;
  pipeline_info.pRasterizationState = &rasterizer;
  pipeline_info.pMultisampleState = &multisample;
  pipeline_info.pDepthStencilState = &depth_stencil;
  pipeline_info.pColorBlendState = &blend_state;
  pipeline_info.pDynamicState = &dynamic_state;
  pipeline_info.layout = layout;

  VkPipeline pipeline = VK_NULL_HANDLE;
  result = vkCreateGraphicsPipelines(device_, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &pipeline);
  if (result != VK_SUCCESS) {
    vkDestroyPipelineLayout(device_, layout, nullptr);
    vkDestroyDescriptorSetLayout(device_, set_layout, nullptr);
    return vk_error("vkCreateGraphicsPipelines", result);
  }

  PipelineEntry entry;
  entry.pipeline = pipeline;
  entry.layout = layout;
  entry.set_layout = set_layout;
  entry.push_constant_size = desc.push_constant_size;
  entry.push_constant_stages = push_range.stageFlags;
  const PipelineHandle handle = next_handle_++;
  pipelines_[handle] = entry;
  return handle;
}

void VulkanDevice::destroy_pipeline(PipelineHandle pipeline) {
  const auto it = pipelines_.find(pipeline);
  if (it == pipelines_.end()) {
    return;
  }
  vkDestroyPipeline(device_, it->second.pipeline, nullptr);
  vkDestroyPipelineLayout(device_, it->second.layout, nullptr);
  vkDestroyDescriptorSetLayout(device_, it->second.set_layout, nullptr);
  pipelines_.erase(it);
}

Result<PipelineHandle> VulkanDevice::create_compute_pipeline(
    const ComputePipelineDesc& desc) {
  if (!capabilities_.compute) {
    return make_error(ErrorCode::Unavailable, "compute pipelines unavailable on this device");
  }
  const auto shader_it = shaders_.find(desc.compute_shader);
  if (shader_it == shaders_.end()) {
    return make_error(ErrorCode::NotFound, "compute shader module handle not found");
  }
  std::vector<VkDescriptorSetLayoutBinding> bindings;
  for (const auto& binding : desc.descriptors) {
    VkDescriptorSetLayoutBinding vk_binding{};
    vk_binding.binding = binding.binding;
    vk_binding.descriptorType = to_vk_descriptor_type(binding.type);
    vk_binding.descriptorCount = 1;
    vk_binding.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    bindings.push_back(vk_binding);
  }
  VkDescriptorSetLayoutCreateInfo set_layout_info{};
  set_layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  set_layout_info.bindingCount = static_cast<std::uint32_t>(bindings.size());
  set_layout_info.pBindings = bindings.empty() ? nullptr : bindings.data();
  VkDescriptorSetLayout set_layout = VK_NULL_HANDLE;
  VkResult result = vkCreateDescriptorSetLayout(device_, &set_layout_info, nullptr, &set_layout);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateDescriptorSetLayout(compute)", result);
  }
  VkPushConstantRange push_range{};
  push_range.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
  push_range.offset = 0;
  push_range.size = desc.push_constant_size;
  VkPipelineLayoutCreateInfo layout_info{};
  layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
  layout_info.setLayoutCount = 1;
  layout_info.pSetLayouts = &set_layout;
  layout_info.pushConstantRangeCount = desc.push_constant_size > 0 ? 1 : 0;
  layout_info.pPushConstantRanges = desc.push_constant_size > 0 ? &push_range : nullptr;
  VkPipelineLayout layout = VK_NULL_HANDLE;
  result = vkCreatePipelineLayout(device_, &layout_info, nullptr, &layout);
  if (result != VK_SUCCESS) {
    vkDestroyDescriptorSetLayout(device_, set_layout, nullptr);
    return vk_error("vkCreatePipelineLayout(compute)", result);
  }
  VkComputePipelineCreateInfo pipeline_info{};
  pipeline_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
  pipeline_info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  pipeline_info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
  pipeline_info.stage.module = shader_it->second;
  pipeline_info.stage.pName = "main";
  pipeline_info.layout = layout;
  VkPipeline pipeline = VK_NULL_HANDLE;
  result = vkCreateComputePipelines(device_, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &pipeline);
  if (result != VK_SUCCESS) {
    vkDestroyPipelineLayout(device_, layout, nullptr);
    vkDestroyDescriptorSetLayout(device_, set_layout, nullptr);
    return vk_error("vkCreateComputePipelines", result);
  }
  PipelineEntry entry;
  entry.pipeline = pipeline;
  entry.layout = layout;
  entry.set_layout = set_layout;
  entry.push_constant_size = desc.push_constant_size;
  entry.push_constant_stages = VK_SHADER_STAGE_COMPUTE_BIT;
  entry.compute = true;
  const PipelineHandle handle = next_handle_++;
  pipelines_[handle] = entry;
  return handle;
}

Result<DescriptorSetHandle> VulkanDevice::create_descriptor_set(PipelineHandle pipeline) {
  const auto it = pipelines_.find(pipeline);
  if (it == pipelines_.end()) {
    return make_error(ErrorCode::NotFound, "unknown pipeline handle");
  }
  VkDescriptorSetAllocateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  info.descriptorPool = descriptor_pool_;
  info.descriptorSetCount = 1;
  info.pSetLayouts = &it->second.set_layout;
  VkDescriptorSet set = VK_NULL_HANDLE;
  const VkResult result = vkAllocateDescriptorSets(device_, &info, &set);
  if (result != VK_SUCCESS) {
    return vk_error("vkAllocateDescriptorSets", result);
  }
  const DescriptorSetHandle handle = next_handle_++;
  descriptor_sets_[handle] = set;
  return handle;
}

Status VulkanDevice::update_descriptor_set(DescriptorSetHandle set,
                                           const std::vector<DescriptorWrite>& writes) {
  const auto it = descriptor_sets_.find(set);
  if (it == descriptor_sets_.end()) {
    return make_error(ErrorCode::NotFound, "unknown descriptor set handle");
  }
  std::vector<VkWriteDescriptorSet> vk_writes;
  std::vector<VkDescriptorBufferInfo> buffer_infos;
  std::vector<VkDescriptorImageInfo> image_infos;
  buffer_infos.reserve(writes.size());
  image_infos.reserve(writes.size());
  for (const auto& write : writes) {
    VkWriteDescriptorSet vk_write{};
    vk_write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    vk_write.dstSet = it->second;
    vk_write.dstBinding = write.binding;
    vk_write.descriptorCount = 1;
    if (write.buffer != kInvalidHandle) {
      const auto buffer_it = buffers_.find(write.buffer);
      if (buffer_it == buffers_.end()) {
        return make_error(ErrorCode::NotFound, "unknown buffer in descriptor write");
      }
      VkDescriptorBufferInfo buffer_info{};
      buffer_info.buffer = buffer_it->second.buffer;
      buffer_info.offset = write.offset;
      buffer_info.range = write.size == 0 ? VK_WHOLE_SIZE : write.size;
      buffer_infos.push_back(buffer_info);
      vk_write.descriptorType =
          write.type == DescriptorType::StorageBuffer
              ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
              : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
      vk_write.pBufferInfo = &buffer_infos.back();
    } else if (write.image != kInvalidHandle) {
      const auto image_it = images_.find(write.image);
      if (image_it == images_.end()) {
        return make_error(ErrorCode::NotFound, "unknown image in descriptor write");
      }
      VkDescriptorImageInfo image_info{};
      image_info.imageView = image_it->second.view;
      if (write.type == DescriptorType::StorageImage) {
        image_info.sampler = VK_NULL_HANDLE;
        image_info.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        vk_write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
      } else {
        const auto sampler_it = samplers_.find(write.sampler);
        if (sampler_it == samplers_.end()) {
          return make_error(ErrorCode::NotFound, "unknown sampler in descriptor write");
        }
        image_info.sampler = sampler_it->second;
        image_info.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        vk_write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      }
      image_infos.push_back(image_info);
      vk_write.pImageInfo = &image_infos.back();
    } else {
      return make_error(ErrorCode::InvalidArgument, "descriptor write has no resource");
    }
    vk_writes.push_back(vk_write);
  }
  // Fix up pointers: vector growth may have moved elements.
  std::size_t buffer_index = 0;
  std::size_t image_index = 0;
  for (std::size_t i = 0; i < writes.size(); ++i) {
    if (writes[i].buffer != kInvalidHandle) {
      vk_writes[i].pBufferInfo = &buffer_infos[buffer_index++];
    } else {
      vk_writes[i].pImageInfo = &image_infos[image_index++];
    }
  }
  vkUpdateDescriptorSets(device_, static_cast<std::uint32_t>(vk_writes.size()), vk_writes.data(), 0,
                         nullptr);
  return ok_status();
}

void VulkanDevice::destroy_descriptor_set(DescriptorSetHandle set) {
  const auto it = descriptor_sets_.find(set);
  if (it == descriptor_sets_.end()) {
    return;
  }
  vkFreeDescriptorSets(device_, descriptor_pool_, 1, &it->second);
  descriptor_sets_.erase(it);
}

Result<std::unique_ptr<CommandBuffer>> VulkanDevice::create_command_buffer() {
  VkCommandBufferAllocateInfo info{};
  info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  info.commandPool = transfer_pool_;
  info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  info.commandBufferCount = 1;
  VkCommandBuffer cmd = VK_NULL_HANDLE;
  const VkResult result = vkAllocateCommandBuffers(device_, &info, &cmd);
  if (result != VK_SUCCESS) {
    return vk_error("vkAllocateCommandBuffers(transfer)", result);
  }
  return std::unique_ptr<CommandBuffer>(std::make_unique<VulkanCommandBuffer>(this, cmd));
}

Status VulkanDevice::submit_and_wait(CommandBuffer& command_buffer) {
  auto* vk_cmd = static_cast<VulkanCommandBuffer*>(&command_buffer);
  VkFenceCreateInfo fence_info{};
  fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  VkFence fence = VK_NULL_HANDLE;
  VkResult result = vkCreateFence(device_, &fence_info, nullptr, &fence);
  if (result != VK_SUCCESS) {
    return vk_error("vkCreateFence(submit_and_wait)", result);
  }
  VkCommandBuffer handle = vk_cmd->handle();
  VkSubmitInfo submit{};
  submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit.commandBufferCount = 1;
  submit.pCommandBuffers = &handle;
  result = vkQueueSubmit(queue_, 1, &submit, fence);
  if (result == VK_SUCCESS) {
    result = vkWaitForFences(device_, 1, &fence, VK_TRUE, UINT64_MAX);
  }
  vkDestroyFence(device_, fence, nullptr);
  if (result != VK_SUCCESS) {
    return vk_error("submit_and_wait", result);
  }
  return ok_status();
}

void VulkanDevice::wait_idle() {
  if (device_ != VK_NULL_HANDLE) {
    vkDeviceWaitIdle(device_);
  }
}

}  // namespace
}  // namespace wf::rhi
