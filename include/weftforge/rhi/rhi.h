#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/platform/window.h"

// Render Hardware Interface. Upper layers (renderer, scene, editor) use only
// these types; no Vulkan types appear in this header (ADR-0002 constraint).
namespace wf::rhi {

// Classifies a VkResult value (passed as its integer value so
// this header stays Vulkan-free) into the engine error
// taxonomy (WF-M5-009 P3-06): memory exhaustion maps to
// AllocationFailed; device loss, initialization failure, and
// absent extensions/features/drivers map to Unavailable
// (the capability is not there to use); everything else is
// Internal. VK_SUCCESS maps to Ok. Device-creation failures
// therefore surface with a named, actionable category instead
// of a blanket Internal.
ErrorCode classify_vk_result(std::int32_t vk_result);

enum class Format {
  Undefined,
  R8_UNORM,
  R8G8_UNORM,
  R8G8B8A8_UNORM,
  R8G8B8A8_SRGB,
  B8G8R8A8_UNORM,
  B8G8R8A8_SRGB,
  R32_SFLOAT,
  R32G32_SFLOAT,
  R32G32B32_SFLOAT,
  R32G32B32A32_SFLOAT,
  R16G16B16A16_SFLOAT,  // M6 stage 5: HDR intermediate (LIGHT FX)
  D32_SFLOAT,
};

enum class BufferUsage : std::uint32_t {
  Vertex = 1u << 0,
  Index = 1u << 1,
  Uniform = 1u << 2,
  Storage = 1u << 3,
  TransferSrc = 1u << 4,
  TransferDst = 1u << 5,
  Indirect = 1u << 6,  // M6 P0: indirect draw arguments
};
inline BufferUsage operator|(BufferUsage a, BufferUsage b) {
  return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}

enum class ImageUsage : std::uint32_t {
  ColorAttachment = 1u << 0,
  DepthAttachment = 1u << 1,
  Sampled = 1u << 2,
  TransferSrc = 1u << 3,
  TransferDst = 1u << 4,
  Storage = 1u << 5,  // M6 P0: storage image (compute read/write)
};
inline ImageUsage operator|(ImageUsage a, ImageUsage b) {
  return static_cast<ImageUsage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}

enum class ImageLayout {
  Undefined,
  ColorAttachment,
  DepthAttachment,
  ShaderReadOnly,
  TransferSrc,
  TransferDst,
  PresentSrc,
  General,  // M6 P0: storage-image access
};

// M6 stage 3 (WF-M6-012): buffer access states for
// barrier_buffer. Each state names the pipeline stage and
// access mask the buffer is used with; a barrier makes
// writes from the `from` state visible to the `to` state
// (and orders execution). None = no prior access (top of
// pipe, no access mask).
enum class BufferAccess {
  None,
  ComputeWrite,
  ComputeRead,
  FragmentRead,
  VertexRead,
  TransferWrite,
  TransferRead,
  IndirectRead,
};

enum class Filter { Nearest, Linear };
enum class AddressMode { Repeat, ClampToEdge, MirroredRepeat };
enum class CullMode { None, Back, Front };
enum class PrimitiveTopology { TriangleList, LineList };  // M6 stage 5 (debug draw)
enum class CompareOp { Less, LessOrEqual, Greater, Always };
enum class DescriptorType {
  UniformBuffer,
  CombinedImageSampler,
  StorageBuffer,  // M6 P0
  StorageImage,   // M6 P0
};
enum class DeviceType { DiscreteGpu, IntegratedGpu, VirtualGpu, Cpu, Other };

constexpr std::uint32_t kStageVertex = 1u;
constexpr std::uint32_t kStageFragment = 2u;
constexpr std::uint32_t kStageCompute = 4u;  // M6 P0

using BufferHandle = std::uint64_t;
using ImageHandle = std::uint64_t;
using SamplerHandle = std::uint64_t;
using ShaderModuleHandle = std::uint64_t;
using PipelineHandle = std::uint64_t;
using DescriptorSetHandle = std::uint64_t;
using SwapchainHandle = std::uint64_t;
constexpr std::uint64_t kInvalidHandle = 0;

// B118: process-scoped Vulkan isolation gate (GPT B117
// PARTIAL). Isolated requires exactly one enumerated
// physical-device candidate before vkCreateDevice;
// DefaultExplicit is the only multi-candidate opt-out and
// must be selected explicitly (desc or
// WF_VULKAN_ISOLATION_MODE=default). Unspecified keeps
// library/test compatibility and is logged
// ISOLATION_NOT_ACTIVE, never claimed as isolation.
// Formal entry points set Isolated, so direct runs cannot
// silently bypass the gate into dual-source enumeration.
enum class VulkanIsolationMode { Unspecified, Isolated, DefaultExplicit };

struct IsolationGateDecision {
  bool allowed = false;
  std::string state;
  std::string reason;
};

// Pure gate decision over the actually enumerated candidate
// count (never hard-coded). Invalid/unknown mode values are
// resolved by the backend before this call and fail closed.
IsolationGateDecision evaluate_isolation_gate(VulkanIsolationMode mode,
                                              std::uint32_t candidate_count);

struct DeviceInfo {
  std::string name;
  DeviceType type = DeviceType::Other;
  std::uint32_t api_version = 0;
  std::string driver_name;
  bool software_device = false;  // true for lavapipe/CPU devices
  std::uint32_t graphics_queue_family = 0;
  std::vector<std::string> extensions;
  // B118 gate observability (trailing fields).
  std::uint32_t candidate_count = 0;
  std::uint32_t vkdevice_create_attempts = 0;
  std::string isolation_state;
};

// M6 P0 capability surface (design M6_REALITY_DESIGN_DRAFT
// P0: compute, storage image, indirect draw, RT capability
// probe bits — probe and degradation semantics only, no RT
// path). A capability reported false must degrade by name at
// the call site (Unavailable), never silently substitute.
struct DeviceCapabilities {
  bool compute = false;             // compute pipelines + dispatch
  bool storage_image = false;       // storage-image descriptors
  bool storage_buffer = false;      // storage-buffer descriptors
  bool indirect_draw = false;       // draw_indirect / draw_indexed_indirect
  bool multi_draw_indirect = false; // draw_count > 1 in one call
  bool ray_tracing = false;         // probe only (extension presence)
  bool acceleration_structure = false;  // probe only
  std::uint32_t max_compute_workgroup_invocations = 0;
  std::uint32_t max_compute_workgroup_size[3] = {0, 0, 0};
  std::uint32_t max_compute_workgroup_count[3] = {0, 0, 0};
  std::uint32_t subgroup_size = 0;
};

struct BufferDesc {
  std::uint64_t size = 0;
  BufferUsage usage = BufferUsage::Vertex;
  bool host_visible = false;
};

struct ImageDesc {
  std::uint32_t width = 1;
  std::uint32_t height = 1;
  Format format = Format::R8G8B8A8_SRGB;
  ImageUsage usage = ImageUsage::ColorAttachment;
  std::uint32_t mip_levels = 1;
};

struct SamplerDesc {
  Filter mag_filter = Filter::Linear;
  Filter min_filter = Filter::Linear;
  AddressMode address_u = AddressMode::Repeat;
  AddressMode address_v = AddressMode::Repeat;
  bool anisotropy = false;
};

struct VertexAttribute {
  std::uint32_t location = 0;
  Format format = Format::R32G32B32_SFLOAT;
  std::uint32_t offset = 0;
};

struct VertexBinding {
  std::uint32_t stride = 0;
  std::vector<VertexAttribute> attributes;
};

struct DescriptorBinding {
  std::uint32_t binding = 0;
  DescriptorType type = DescriptorType::UniformBuffer;
  std::uint32_t stages = kStageVertex | kStageFragment;
};

struct PipelineDesc {
  ShaderModuleHandle vertex_shader = kInvalidHandle;
  ShaderModuleHandle fragment_shader = kInvalidHandle;
  PrimitiveTopology topology = PrimitiveTopology::TriangleList;  // M6 stage 5
  std::vector<VertexBinding> vertex_bindings;
  std::vector<DescriptorBinding> descriptors;  // single set (set 0)
  Format color_format = Format::R8G8B8A8_SRGB;
  Format depth_format = Format::D32_SFLOAT;
  bool depth_test = true;
  bool depth_write = true;
  CompareOp depth_compare = CompareOp::Less;
  CullMode cull_mode = CullMode::Back;
  bool alpha_blend = false;
  std::uint32_t push_constant_size = 0;
  std::uint32_t push_constant_stages = kStageVertex;
};

// M6 P0 compute pipeline description.
struct ComputePipelineDesc {
  ShaderModuleHandle compute_shader = kInvalidHandle;
  std::vector<DescriptorBinding> descriptors;  // single set (set 0)
  std::uint32_t push_constant_size = 0;
};

struct DescriptorWrite {
  std::uint32_t binding = 0;
  BufferHandle buffer = kInvalidHandle;
  std::uint64_t offset = 0;
  std::uint64_t size = 0;  // 0 = whole buffer
  ImageHandle image = kInvalidHandle;
  SamplerHandle sampler = kInvalidHandle;
  // M6 P0: explicit descriptor type (trailing field so
  // positional aggregate initialization is unchanged).
  // Defaults preserve the pre-M6 inference (buffer ->
  // UniformBuffer, image -> CombinedImageSampler);
  // StorageBuffer/StorageImage must be named explicitly.
  DescriptorType type = DescriptorType::UniformBuffer;
};

class CommandBuffer {
 public:
  virtual ~CommandBuffer() = default;
  virtual void begin() = 0;
  virtual void end() = 0;
  virtual void begin_rendering(ImageHandle color, ImageHandle depth, const float clear_color[4],
                               float clear_depth, bool clear_color_enabled = true,
                               bool clear_depth_enabled = true) = 0;
  virtual void end_rendering() = 0;
  virtual void set_viewport(float x, float y, float width, float height) = 0;
  virtual void set_scissor(std::int32_t x, std::int32_t y, std::uint32_t width,
                           std::uint32_t height) = 0;
  virtual void bind_pipeline(PipelineHandle pipeline) = 0;
  virtual void bind_descriptor_set(DescriptorSetHandle set) = 0;
  virtual void push_constants(const void* data, std::uint32_t size) = 0;
  virtual void bind_vertex_buffer(BufferHandle buffer, std::uint32_t binding = 0,
                                  std::uint64_t offset = 0) = 0;
  virtual void bind_index_buffer(BufferHandle buffer, bool index32) = 0;
  virtual void draw(std::uint32_t vertex_count, std::uint32_t first_vertex = 0) = 0;
  virtual void draw_indexed(std::uint32_t index_count, std::uint32_t first_index = 0,
                            std::int32_t vertex_offset = 0) = 0;
  // M6 P0: compute + indirect draw. Buffer layouts match the
  // Vulkan indirect command structs (DrawIndirectCommand /
  // DrawIndexedIndirectCommand, tightly packed uint32 fields).
  virtual void bind_compute_pipeline(PipelineHandle pipeline) = 0;
  virtual void dispatch(std::uint32_t groups_x, std::uint32_t groups_y,
                        std::uint32_t groups_z) = 0;
  virtual void draw_indirect(BufferHandle buffer, std::uint64_t offset,
                             std::uint32_t draw_count, std::uint32_t stride) = 0;
  virtual void draw_indexed_indirect(BufferHandle buffer, std::uint64_t offset,
                                     std::uint32_t draw_count,
                                     std::uint32_t stride) = 0;
  virtual void barrier_image(ImageHandle image, ImageLayout from, ImageLayout to) = 0;
  // M6 stage 3: buffer memory barrier over the whole buffer.
  // `from` is the access the buffer was last used with, `to`
  // the access it will be used with next; the backend maps
  // both to stage/access masks (VkBufferMemoryBarrier).
  virtual void barrier_buffer(BufferHandle buffer, BufferAccess from, BufferAccess to) = 0;
  virtual void copy_image_to_buffer(ImageHandle image, BufferHandle buffer, std::uint32_t width,
                                    std::uint32_t height) = 0;
  virtual void copy_buffer_to_image(BufferHandle buffer, ImageHandle image, std::uint32_t width,
                                    std::uint32_t height) = 0;
  // Copies one mip level from `buffer` at `buffer_offset` into `image`.
  virtual void copy_buffer_to_image_mip(BufferHandle buffer, std::uint64_t buffer_offset,
                                        ImageHandle image, std::uint32_t mip_level,
                                        std::uint32_t width, std::uint32_t height) = 0;
  virtual void copy_buffer(BufferHandle src, BufferHandle dst, std::uint64_t size) = 0;
};

// GPU memory accounting (WF-M3-003 suballocator). allocated_bytes counts
// bytes handed to live resources; block_bytes counts VkDeviceMemory blocks
// held by the allocator (suballocation pools + dedicated allocations).
struct GpuMemoryStats {
  std::uint64_t block_count = 0;
  std::uint64_t block_bytes = 0;
  std::uint64_t allocated_bytes = 0;
  std::uint64_t free_bytes = 0;
  std::uint64_t largest_free_range = 0;
  std::uint64_t suballocation_count = 0;
  std::uint64_t dedicated_allocation_count = 0;
  std::uint64_t dedicated_bytes = 0;
  std::uint64_t budget_bytes = 0;  // 0 = unlimited
  double fragmentation_ratio = 0.0;  // 1 - largest_free/free; 0 when free == 0
};

enum class PresentResult { Ok, RecreateNeeded };

struct FrameContext {
  CommandBuffer* command_buffer = nullptr;
  ImageHandle image = kInvalidHandle;
  std::uint32_t image_index = 0;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
};

struct DeviceDesc {
  bool enable_validation = false;
  std::string application_name = "WEFTFORGE";
  // Trailing field: formal entries set Isolated.
  // WF_VULKAN_ISOLATION_MODE=isolated|default overrides;
  // any other value fails closed before vkCreateDevice.
  VulkanIsolationMode isolation_mode = VulkanIsolationMode::Unspecified;
};

class Device {
 public:
  virtual ~Device() = default;

  static Result<std::unique_ptr<Device>> create(const DeviceDesc& desc);

  virtual const DeviceInfo& info() const = 0;
  virtual const DeviceCapabilities& capabilities() const = 0;
  virtual bool validation_enabled() const = 0;
  virtual std::uint32_t validation_error_count() const = 0;
  virtual std::string validation_first_error() const = 0;

  virtual Result<SwapchainHandle> create_swapchain(Window& window, std::uint32_t width,
                                                   std::uint32_t height) = 0;
  virtual Format swapchain_format(SwapchainHandle swapchain) const = 0;
  // Current swapchain extent in pixels (0x0 for unknown
  // handles). For real-window surfaces this must equal the
  // window client size (stage-6 contract W6-G2).
  virtual void swapchain_extent(SwapchainHandle swapchain, std::uint32_t* width,
                                std::uint32_t* height) const = 0;
  virtual Result<PresentResult> recreate_swapchain(SwapchainHandle swapchain, std::uint32_t width,
                                                   std::uint32_t height) = 0;
  virtual void destroy_swapchain(SwapchainHandle swapchain) = 0;

  virtual Result<FrameContext> begin_frame(SwapchainHandle swapchain) = 0;
  virtual Result<PresentResult> end_frame(SwapchainHandle swapchain) = 0;

  virtual Result<BufferHandle> create_buffer(const BufferDesc& desc,
                                             const void* initial_data = nullptr) = 0;
  virtual Status write_buffer(BufferHandle buffer, std::uint64_t offset, const void* data,
                              std::uint64_t size) = 0;
  virtual Status read_buffer(BufferHandle buffer, std::uint64_t offset, void* out,
                             std::uint64_t size) = 0;
  virtual void destroy_buffer(BufferHandle buffer) = 0;

  virtual Result<ImageHandle> create_image(const ImageDesc& desc) = 0;
  virtual void destroy_image(ImageHandle image) = 0;
  virtual Format image_format(ImageHandle image) const = 0;

  virtual Result<SamplerHandle> create_sampler(const SamplerDesc& desc) = 0;
  virtual void destroy_sampler(SamplerHandle sampler) = 0;

  virtual Result<ShaderModuleHandle> create_shader_module(const std::uint32_t* spirv,
                                                          std::size_t word_count) = 0;
  virtual void destroy_shader_module(ShaderModuleHandle shader) = 0;

  virtual Result<PipelineHandle> create_pipeline(const PipelineDesc& desc) = 0;
  virtual void destroy_pipeline(PipelineHandle pipeline) = 0;

  // M6 P0 compute pipelines. Handles share the PipelineHandle
  // space; create_descriptor_set accepts either kind. Returns
  // Unavailable when capabilities().compute is false.
  virtual Result<PipelineHandle> create_compute_pipeline(
      const ComputePipelineDesc& desc) = 0;
  virtual void destroy_compute_pipeline(PipelineHandle pipeline) = 0;

  virtual Result<DescriptorSetHandle> create_descriptor_set(PipelineHandle pipeline) = 0;
  virtual Status update_descriptor_set(DescriptorSetHandle set,
                                       const std::vector<DescriptorWrite>& writes) = 0;
  virtual void destroy_descriptor_set(DescriptorSetHandle set) = 0;

  virtual Result<std::unique_ptr<CommandBuffer>> create_command_buffer() = 0;
  virtual Status submit_and_wait(CommandBuffer& command_buffer) = 0;
  virtual void wait_idle() = 0;

  virtual std::uint64_t live_allocation_count() const = 0;
  virtual std::uint64_t live_allocation_bytes() const = 0;

  // GPU suballocator (WF-M3-003): statistics, budget and dedicated
  // threshold. Budget 0 means unlimited; allocations that would exceed a
  // non-zero budget fail with AllocationFailed before touching the driver.
  virtual GpuMemoryStats gpu_memory_stats() const = 0;
  virtual void set_gpu_memory_budget(std::uint64_t bytes) = 0;
  virtual void set_dedicated_allocation_threshold(std::uint64_t bytes) = 0;
};

}  // namespace wf::rhi
