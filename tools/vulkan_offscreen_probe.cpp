// Shuttleforge Vulkan offscreen probe (2026-12-25).
//
// Standalone (not in CMake, like the other *_demo tools):
//   g++ -std=c++20 -O1 -Wall -Wextra -I include
//       tools/vulkan_offscreen_probe.cpp -lvulkan
//       -o /tmp/vulkan_offscreen_probe
//   /tmp/vulkan_offscreen_probe [--out-ppm PATH]
//
// What it proves, and what it does not:
//   * The vertex/fragment/compute GLSL produced by the
//     shader codegen (shader_stages.h / shader_codegen.h)
//     compiles with glslangValidator, creates real Vulkan
//     pipelines, executes offscreen, and produces the
//     expected pixels / compute results on whatever device
//     this machine exposes.
//   * On this VM that device is llvmpipe (lavapipe), a CPU
//     SOFTWARE rasterizer. Results prove the API path and
//     shader interfaces work; they prove nothing about
//     real-GPU performance or image quality. Real GPU
//     remains NOT_VERIFIED until hardware evidence exists.
//   * Building one pipeline from the generated stages
//     exposed a descriptor conflict (vertex WfDrawUniforms
//     and fragment WfFrameUniforms both defaulted to set 0
//     binding 0). The probe places the fragment at set 2
//     via FragmentShaderOptions::descriptor_set and checks
//     validate_descriptor_compatibility before touching
//     Vulkan.

#include <vulkan/vulkan.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/shader_stages.h"

using namespace wf::render;

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool ok, const std::string& what) {
  ++g_checks;
  std::printf("[probe] %s %s\n", ok ? "ok  " : "FAIL",
              what.c_str());
  if (!ok) ++g_failures;
}

bool vk_ok(VkResult r, const char* what) {
  if (r != VK_SUCCESS)
    std::printf("[probe] Vulkan error %d at %s\n",
                static_cast<int>(r), what);
  return r == VK_SUCCESS;
}

std::uint64_t fnv1a(const std::uint8_t* data, std::size_t n) {
  std::uint64_t h = 1469598103934665603ull;
  for (std::size_t i = 0; i < n; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;
  }
  return h;
}

bool write_text(const std::string& path, const std::string& s) {
  std::FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const bool ok = std::fwrite(s.data(), 1, s.size(), f) ==
                  s.size();
  std::fclose(f);
  return ok;
}

bool read_binary(const std::string& path,
                 std::vector<std::uint8_t>& out) {
  std::FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  std::uint8_t buf[8192];
  std::size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
    out.insert(out.end(), buf, buf + n);
  std::fclose(f);
  return true;
}

// Compile GLSL with the system glslangValidator and validate
// the SPIR-V. Returns false (named on stdout) when the tools
// are missing or compilation fails.
bool compile_glsl(const std::string& dir, const char* file,
                  const std::string& glsl,
                  std::vector<std::uint8_t>& spirv) {
  const std::string src = dir + "/" + file;
  const std::string dst = src + ".spv";
  if (!write_text(src, glsl)) {
    std::printf("[probe] cannot write %s\n", src.c_str());
    return false;
  }
  std::string cmd = "glslangValidator -V " + src + " -o " +
                    dst + " 2>&1";
  std::FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) {
    std::printf("[probe] glslangValidator unavailable\n");
    return false;
  }
  std::string log;
  char buf[512];
  while (std::fgets(buf, sizeof(buf), pipe)) log += buf;
  const int rc = pclose(pipe);
  if (rc != 0) {
    std::printf("[probe] glslang failed for %s:\n%s\n", file,
                log.c_str());
    return false;
  }
  cmd = "spirv-val " + dst + " 2>&1";
  pipe = popen(cmd.c_str(), "r");
  log.clear();
  if (pipe) {
    while (std::fgets(buf, sizeof(buf), pipe)) log += buf;
    if (pclose(pipe) != 0) {
      std::printf("[probe] spirv-val failed for %s:\n%s\n",
                  file, log.c_str());
      return false;
    }
  }
  return read_binary(dst, spirv) && spirv.size() % 4 == 0;
}

const char* device_class(const VkPhysicalDeviceProperties& p) {
  const std::string name = p.deviceName;
  if (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ||
      name.find("llvmpipe") != std::string::npos ||
      name.find("lavapipe") != std::string::npos ||
      name.find("SwiftShader") != std::string::npos)
    return "SOFTWARE";
  switch (p.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
      return "DISCRETE";
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
      return "INTEGRATED";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
      return "VIRTUAL";
    default:
      return "OTHER";
  }
}

int class_rank(const char* cls) {
  if (std::strcmp(cls, "DISCRETE") == 0) return 4;
  if (std::strcmp(cls, "INTEGRATED") == 0) return 3;
  if (std::strcmp(cls, "VIRTUAL") == 0) return 2;
  if (std::strcmp(cls, "SOFTWARE") == 0) return 1;
  return 0;
}

struct Buffer {
  VkBuffer handle = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkDeviceSize size = 0;
};

struct Image {
  VkImage handle = VK_NULL_HANDLE;
  VkDeviceMemory memory = VK_NULL_HANDLE;
  VkImageView view = VK_NULL_HANDLE;
};

struct Probe {
  VkInstance instance = VK_NULL_HANDLE;
  VkPhysicalDevice physical = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  VkQueue queue = VK_NULL_HANDLE;
  std::uint32_t queue_family = 0;
  VkPhysicalDeviceMemoryProperties mem_props{};

  std::uint32_t find_memory(std::uint32_t type_bits,
                            VkMemoryPropertyFlags want) const {
    for (std::uint32_t i = 0; i < mem_props.memoryTypeCount;
         ++i)
      if ((type_bits & (1u << i)) &&
          (mem_props.memoryTypes[i].propertyFlags & want) ==
              want)
        return i;
    return UINT32_MAX;
  }

  bool make_buffer(VkDeviceSize size, VkBufferUsageFlags usage,
                   VkMemoryPropertyFlags props, Buffer& out) {
    VkBufferCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size = size;
    ci.usage = usage;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (!vk_ok(vkCreateBuffer(device, &ci, nullptr,
                              &out.handle),
               "vkCreateBuffer"))
      return false;
    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device, out.handle, &req);
    const std::uint32_t type =
        find_memory(req.memoryTypeBits, props);
    if (type == UINT32_MAX) return false;
    VkMemoryAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = type;
    if (!vk_ok(vkAllocateMemory(device, &ai, nullptr,
                                &out.memory),
               "vkAllocateMemory(buffer)"))
      return false;
    out.size = size;
    return vk_ok(vkBindBufferMemory(device, out.handle,
                                    out.memory, 0),
                 "vkBindBufferMemory");
  }

  bool upload(const Buffer& buf, const void* data,
              std::size_t bytes) {
    void* mapped = nullptr;
    if (!vk_ok(vkMapMemory(device, buf.memory, 0, buf.size, 0,
                           &mapped),
               "vkMapMemory"))
      return false;
    std::memcpy(mapped, data, bytes);
    vkUnmapMemory(device, buf.memory);
    return true;
  }

  bool make_image(std::uint32_t w, std::uint32_t h,
                  VkFormat format, VkImageUsageFlags usage,
                  VkImageAspectFlags aspect, Image& out) {
    VkImageCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = format;
    ci.extent = {w, h, 1};
    ci.mipLevels = 1;
    ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.tiling = VK_IMAGE_TILING_OPTIMAL;
    ci.usage = usage;
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (!vk_ok(vkCreateImage(device, &ci, nullptr, &out.handle),
               "vkCreateImage"))
      return false;
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(device, out.handle, &req);
    const std::uint32_t type = find_memory(
        req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (type == UINT32_MAX) return false;
    VkMemoryAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize = req.size;
    ai.memoryTypeIndex = type;
    if (!vk_ok(vkAllocateMemory(device, &ai, nullptr,
                                &out.memory),
               "vkAllocateMemory(image)"))
      return false;
    if (!vk_ok(vkBindImageMemory(device, out.handle, out.memory,
                                 0),
               "vkBindImageMemory"))
      return false;
    VkImageViewCreateInfo vi{};
    vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vi.image = out.handle;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = format;
    vi.subresourceRange = {aspect, 0, 1, 0, 1};
    return vk_ok(
        vkCreateImageView(device, &vi, nullptr, &out.view),
        "vkCreateImageView");
  }

  void destroy_buffer(Buffer& b) {
    if (b.handle) vkDestroyBuffer(device, b.handle, nullptr);
    if (b.memory) vkFreeMemory(device, b.memory, nullptr);
    b = {};
  }
  void destroy_image(Image& im) {
    if (im.view) vkDestroyImageView(device, im.view, nullptr);
    if (im.handle) vkDestroyImage(device, im.handle, nullptr);
    if (im.memory) vkFreeMemory(device, im.memory, nullptr);
    im = {};
  }
};

VkShaderModule make_module(VkDevice device,
                           const std::vector<std::uint8_t>& spv) {
  VkShaderModuleCreateInfo ci{};
  ci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
  ci.codeSize = spv.size();
  ci.pCode = reinterpret_cast<const std::uint32_t*>(spv.data());
  VkShaderModule module = VK_NULL_HANDLE;
  vk_ok(vkCreateShaderModule(device, &ci, nullptr, &module),
        "vkCreateShaderModule");
  return module;
}

bool submit_and_wait(VkDevice device, VkQueue queue,
                     VkCommandBuffer cmd) {
  VkFenceCreateInfo fi{};
  fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  VkFence fence = VK_NULL_HANDLE;
  if (!vk_ok(vkCreateFence(device, &fi, nullptr, &fence),
             "vkCreateFence"))
    return false;
  VkSubmitInfo si{};
  si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  si.commandBufferCount = 1;
  si.pCommandBuffers = &cmd;
  bool ok = vk_ok(vkQueueSubmit(queue, 1, &si, fence),
                  "vkQueueSubmit");
  if (ok)
    ok = vk_ok(vkWaitForFences(device, 1, &fence, VK_TRUE,
                               30ull * 1000 * 1000 * 1000),
               "vkWaitForFences");
  vkDestroyFence(device, fence, nullptr);
  return ok;
}

void image_barrier(VkCommandBuffer cmd, VkImage image,
                   VkImageAspectFlags aspect,
                   VkImageLayout from, VkImageLayout to,
                   VkAccessFlags src_access,
                   VkAccessFlags dst_access,
                   VkPipelineStageFlags src_stage,
                   VkPipelineStageFlags dst_stage) {
  VkImageMemoryBarrier b{};
  b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  b.oldLayout = from;
  b.newLayout = to;
  b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = image;
  b.subresourceRange = {aspect, 0, 1, 0, 1};
  b.srcAccessMask = src_access;
  b.dstAccessMask = dst_access;
  vkCmdPipelineBarrier(cmd, src_stage, dst_stage, 0, 0, nullptr,
                       0, nullptr, 1, &b);
}

struct Mat4 {
  float m[16];
};
Mat4 identity() {
  Mat4 r{};
  r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
  return r;
}

}  // namespace

int main(int argc, char** argv) {
  std::string out_ppm;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--out-ppm") == 0 && i + 1 < argc)
      out_ppm = argv[++i];
  }

  // ---- Generate shaders with the codegen under test ----
  VertexShaderOptions vo;
  vo.tangent = true;
  vo.skinning = true;
  vo.skinning_source = SkinningSource::StorageBuffer;
  vo.descriptor_set = 0;  // draw set 0, palette SSBO set 1
  const VertexCodegenResult vert = generate_vertex_shader(vo);
  FragmentShaderOptions fo;
  fo.descriptor_set = 2;  // frame/shadow/albedo set 2
  const FragmentCodegenResult frag = generate_fragment_shader(
      build_example_material_graph(), fo);
  ComputeShaderOptions co;
  co.kind = ComputeKernelKind::ParticleIntegrate;
  const ComputeCodegenResult comp = generate_compute_shader(co);
  check(vert.error == StageCodegenError::Ok &&
            frag.error == ShaderIfaceError::Ok &&
            comp.error == StageCodegenError::Ok,
        "codegen vertex/fragment/compute ok");
  std::vector<DescriptorBindingDecl> frag_bindings =
      opaque_fragment_bindings(2);
  frag_bindings.push_back({"u_tex_albedo", 2, 2});
  check(validate_descriptor_compatibility(vert.bindings,
                                          frag_bindings)
            .empty(),
        "cross-stage descriptor compatibility (frag set 2)");
  check(validate_descriptor_compatibility(
            vert.bindings, opaque_fragment_bindings(0))
                .size() == 1,
        "default set 0 placement conflicts as documented");

  char dir_template[] = "/tmp/wf_vk_probe_XXXXXX";
  const char* dir_c = mkdtemp(dir_template);
  if (!dir_c) {
    std::printf("[probe] mkdtemp failed\n");
    return 2;
  }
  const std::string dir = dir_c;
  std::vector<std::uint8_t> vert_spv, frag_spv, comp_spv;
  const bool compiled =
      compile_glsl(dir, "probe.vert", vert.glsl, vert_spv) &&
      compile_glsl(dir, "probe.frag", frag.glsl, frag_spv) &&
      compile_glsl(dir, "probe.comp", comp.glsl, comp_spv);
  check(compiled,
        "glslangValidator -V + spirv-val on generated stages");
  if (!compiled) return 1;
  std::printf("[probe] SPIR-V bytes vert=%zu frag=%zu comp=%zu\n",
              vert_spv.size(), frag_spv.size(), comp_spv.size());

  // ---- Instance and device enumeration ----
  Probe probe;
  VkApplicationInfo app{};
  app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app.pApplicationName = "shuttleforge-vulkan-offscreen-probe";
  app.apiVersion = VK_API_VERSION_1_1;
  VkInstanceCreateInfo ici{};
  ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ici.pApplicationInfo = &app;
  if (!vk_ok(vkCreateInstance(&ici, nullptr, &probe.instance),
             "vkCreateInstance")) {
    std::printf("[probe] no Vulkan loader/ICD available\n");
    return 2;
  }
  std::uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(probe.instance, &device_count,
                             nullptr);
  std::vector<VkPhysicalDevice> devices(device_count);
  if (device_count)
    vkEnumeratePhysicalDevices(probe.instance, &device_count,
                               devices.data());
  std::printf("[probe] physical devices: %u\n", device_count);
  int best_rank = -1;
  for (VkPhysicalDevice dev : devices) {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(dev, &props);
    std::uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qcount,
                                             nullptr);
    std::vector<VkQueueFamilyProperties> queues(qcount);
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qcount,
                                             queues.data());
    VkPhysicalDeviceMemoryProperties mem{};
    vkGetPhysicalDeviceMemoryProperties(dev, &mem);
    std::printf(
        "[probe] device '%s' class=%s api=%u.%u.%u "
        "driverVersion=%u vendor=0x%04x device=0x%04x "
        "queueFamilies=%u memoryHeaps=%u\n",
        props.deviceName, device_class(props),
        VK_API_VERSION_MAJOR(props.apiVersion),
        VK_API_VERSION_MINOR(props.apiVersion),
        VK_API_VERSION_PATCH(props.apiVersion),
        props.driverVersion, props.vendorID, props.deviceID,
        qcount, mem.memoryHeapCount);
    for (std::uint32_t i = 0; i < mem.memoryHeapCount; ++i)
      std::printf("[probe]   heap %u size=%.1f MiB flags=0x%x\n",
                  i,
                  static_cast<double>(mem.memoryHeaps[i].size) /
                      (1024.0 * 1024.0),
                  mem.memoryHeaps[i].flags);
    std::uint32_t family = UINT32_MAX;
    for (std::uint32_t i = 0; i < qcount; ++i)
      if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
          (queues[i].queueFlags & VK_QUEUE_COMPUTE_BIT))
        family = i;
    const int rank = class_rank(device_class(props));
    if (family != UINT32_MAX && rank > best_rank) {
      best_rank = rank;
      probe.physical = dev;
      probe.queue_family = family;
    }
  }
  check(probe.physical != VK_NULL_HANDLE,
        "graphics+compute queue family found");
  if (!probe.physical) return 1;
  {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(probe.physical, &props);
    std::printf("[probe] selected '%s' class=%s\n",
                props.deviceName, device_class(props));
    if (std::strcmp(device_class(props), "SOFTWARE") == 0)
      std::printf(
          "[probe] NOTE: SOFTWARE device -- API path proof "
          "only, real GPU NOT_VERIFIED\n");
  }
  vkGetPhysicalDeviceMemoryProperties(probe.physical,
                                      &probe.mem_props);
  const float priority = 1.0f;
  VkDeviceQueueCreateInfo qci{};
  qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  qci.queueFamilyIndex = probe.queue_family;
  qci.queueCount = 1;
  qci.pQueuePriorities = &priority;
  VkDeviceCreateInfo dci{};
  dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dci.queueCreateInfoCount = 1;
  dci.pQueueCreateInfos = &qci;
  if (!vk_ok(vkCreateDevice(probe.physical, &dci, nullptr,
                            &probe.device),
             "vkCreateDevice"))
    return 1;
  vkGetDeviceQueue(probe.device, probe.queue_family, 0,
                   &probe.queue);
  VkDevice dev = probe.device;

  VkCommandPool pool = VK_NULL_HANDLE;
  {
    VkCommandPoolCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    ci.queueFamilyIndex = probe.queue_family;
    ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    vk_ok(vkCreateCommandPool(dev, &ci, nullptr, &pool),
          "vkCreateCommandPool");
  }
  auto alloc_cmd = [&]() {
    VkCommandBufferAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(dev, &ai, &cmd);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
  };

  const VkMemoryPropertyFlags host_flags =
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  // ---- Buffers: draw UBO, palette SSBO, frame UBO, vertices
  Buffer draw_ubo, palette, frame_ubo, vertex_buf;
  {
    struct DrawUniforms {
      Mat4 model, view_proj, normal_matrix, shadow_view_proj;
    } draw{identity(), identity(), identity(), identity()};
    probe.make_buffer(sizeof(draw),
                      VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                      host_flags, draw_ubo);
    probe.upload(draw_ubo, &draw, sizeof(draw));
    Mat4 bone = identity();
    probe.make_buffer(sizeof(bone),
                      VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                      host_flags, palette);
    probe.upload(palette, &bone, sizeof(bone));
    struct FrameUniforms {  // std140 layout
      float camera_pos[4];
      float sun_dir[4];
      float sun_color[4];
      Mat4 shadow_view_proj;
    } frame{{0, 0, 5, 0}, {0, 0, 1, 0}, {1, 1, 1, 0},
            identity()};
    probe.make_buffer(sizeof(frame),
                      VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                      host_flags, frame_ubo);
    probe.upload(frame_ubo, &frame, sizeof(frame));
  }
  struct Vertex {
    float pos[3];
    float normal[3];
    float uv[2];
    float tangent[4];
    std::int32_t joints[4];
    float weights[4];
  };
  const Vertex tri[3] = {
      {{-0.6f, -0.6f, 0.5f}, {0, 0, 1}, {0, 0}, {1, 0, 0, 1},
       {0, 0, 0, 0}, {1, 0, 0, 0}},
      {{0.6f, -0.6f, 0.5f}, {0, 0, 1}, {1, 0}, {1, 0, 0, 1},
       {0, 0, 0, 0}, {1, 0, 0, 0}},
      {{0.0f, 0.7f, 0.5f}, {0, 0, 1}, {0.5f, 1}, {1, 0, 0, 1},
       {0, 0, 0, 0}, {1, 0, 0, 0}},
  };
  probe.make_buffer(sizeof(tri),
                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_flags,
                    vertex_buf);
  probe.upload(vertex_buf, tri, sizeof(tri));

  // ---- 1x1 textures: shadow (1.0) and albedo (white) ----
  Image shadow_tex, albedo_tex;
  probe.make_image(1, 1, VK_FORMAT_R32_SFLOAT,
                   VK_IMAGE_USAGE_SAMPLED_BIT |
                       VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                   VK_IMAGE_ASPECT_COLOR_BIT, shadow_tex);
  probe.make_image(1, 1, VK_FORMAT_R8G8B8A8_UNORM,
                   VK_IMAGE_USAGE_SAMPLED_BIT |
                       VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                   VK_IMAGE_ASPECT_COLOR_BIT, albedo_tex);
  Buffer staging;
  probe.make_buffer(64, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                    host_flags, staging);
  {
    std::uint8_t bytes[64] = {};
    const float one = 1.0f;
    std::memcpy(bytes, &one, 4);
    bytes[16] = bytes[17] = bytes[18] = bytes[19] = 255;
    probe.upload(staging, bytes, sizeof(bytes));
    VkCommandBuffer cmd = alloc_cmd();
    for (Image* im : {&shadow_tex, &albedo_tex})
      image_barrier(cmd, im->handle, VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                    VK_ACCESS_TRANSFER_WRITE_BIT,
                    VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                    VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0,
                               1};
    region.imageExtent = {1, 1, 1};
    region.bufferOffset = 0;
    vkCmdCopyBufferToImage(cmd, staging.handle, shadow_tex.handle,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1, &region);
    region.bufferOffset = 16;
    vkCmdCopyBufferToImage(cmd, staging.handle, albedo_tex.handle,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           1, &region);
    for (Image* im : {&shadow_tex, &albedo_tex})
      image_barrier(cmd, im->handle, VK_IMAGE_ASPECT_COLOR_BIT,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_ACCESS_TRANSFER_WRITE_BIT,
                    VK_ACCESS_SHADER_READ_BIT,
                    VK_PIPELINE_STAGE_TRANSFER_BIT,
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    vkEndCommandBuffer(cmd);
    check(submit_and_wait(dev, probe.queue, cmd),
          "texture upload submit");
    vkFreeCommandBuffers(dev, pool, 1, &cmd);
  }
  VkSampler sampler = VK_NULL_HANDLE;
  {
    VkSamplerCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    ci.magFilter = VK_FILTER_LINEAR;
    ci.minFilter = VK_FILTER_LINEAR;
    ci.addressModeU = ci.addressModeV = ci.addressModeW =
        VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    vk_ok(vkCreateSampler(dev, &ci, nullptr, &sampler),
          "vkCreateSampler");
  }

  // ---- Offscreen color + depth, render pass, framebuffer --
  constexpr std::uint32_t kW = 256, kH = 256;
  Image color_img, depth_img;
  probe.make_image(kW, kH, VK_FORMAT_R8G8B8A8_UNORM,
                   VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                       VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                   VK_IMAGE_ASPECT_COLOR_BIT, color_img);
  probe.make_image(kW, kH, VK_FORMAT_D32_SFLOAT,
                   VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
                       VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                   VK_IMAGE_ASPECT_DEPTH_BIT, depth_img);

  VkRenderPass render_pass = VK_NULL_HANDLE;
  {
    VkAttachmentDescription atts[2]{};
    atts[0].format = VK_FORMAT_R8G8B8A8_UNORM;
    atts[0].samples = VK_SAMPLE_COUNT_1_BIT;
    atts[0].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    atts[0].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[0].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[0].finalLayout =
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    atts[1].format = VK_FORMAT_D32_SFLOAT;
    atts[1].samples = VK_SAMPLE_COUNT_1_BIT;
    atts[1].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    atts[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    atts[1].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    atts[1].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    atts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    atts[1].finalLayout =
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    VkAttachmentReference color_ref{
        0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkAttachmentReference depth_ref{
        1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sub{};
    sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    sub.colorAttachmentCount = 1;
    sub.pColorAttachments = &color_ref;
    sub.pDepthStencilAttachment = &depth_ref;
    VkSubpassDependency dep{};
    dep.srcSubpass = VK_SUBPASS_EXTERNAL;
    dep.dstSubpass = 0;
    dep.srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask = dep.srcStageMask;
    dep.dstAccessMask =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    ci.attachmentCount = 2;
    ci.pAttachments = atts;
    ci.subpassCount = 1;
    ci.pSubpasses = &sub;
    ci.dependencyCount = 1;
    ci.pDependencies = &dep;
    vk_ok(vkCreateRenderPass(dev, &ci, nullptr, &render_pass),
          "vkCreateRenderPass");
  }
  VkFramebuffer framebuffer = VK_NULL_HANDLE;
  {
    VkImageView views[2] = {color_img.view, depth_img.view};
    VkFramebufferCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    ci.renderPass = render_pass;
    ci.attachmentCount = 2;
    ci.pAttachments = views;
    ci.width = kW;
    ci.height = kH;
    ci.layers = 1;
    vk_ok(vkCreateFramebuffer(dev, &ci, nullptr, &framebuffer),
          "vkCreateFramebuffer");
  }

  // ---- Descriptor set layouts / pool / sets ----
  auto make_layout = [&](std::vector<VkDescriptorSetLayoutBinding>
                             bindings) {
    VkDescriptorSetLayoutCreateInfo ci{};
    ci.sType =
        VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    ci.bindingCount =
        static_cast<std::uint32_t>(bindings.size());
    ci.pBindings = bindings.data();
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    vk_ok(vkCreateDescriptorSetLayout(dev, &ci, nullptr,
                                      &layout),
          "vkCreateDescriptorSetLayout");
    return layout;
  };
  VkDescriptorSetLayout layout0 = make_layout(
      {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
        VK_SHADER_STAGE_VERTEX_BIT, nullptr}});
  VkDescriptorSetLayout layout1 = make_layout(
      {{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
        VK_SHADER_STAGE_VERTEX_BIT, nullptr}});
  VkDescriptorSetLayout layout2 = make_layout(
      {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
        VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
       {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1,
        VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
       {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1,
        VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
  VkDescriptorSetLayout layout_comp = make_layout(
      {{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
        VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
       {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1,
        VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});

  VkDescriptorPool desc_pool = VK_NULL_HANDLE;
  {
    VkDescriptorPoolSize sizes[] = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 3},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2}};
    VkDescriptorPoolCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    ci.maxSets = 4;
    ci.poolSizeCount = 3;
    ci.pPoolSizes = sizes;
    vk_ok(vkCreateDescriptorPool(dev, &ci, nullptr, &desc_pool),
          "vkCreateDescriptorPool");
  }
  auto alloc_set = [&](VkDescriptorSetLayout layout) {
    VkDescriptorSetAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool = desc_pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &layout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    vk_ok(vkAllocateDescriptorSets(dev, &ai, &set),
          "vkAllocateDescriptorSets");
    return set;
  };
  VkDescriptorSet set0 = alloc_set(layout0);
  VkDescriptorSet set1 = alloc_set(layout1);
  VkDescriptorSet set2 = alloc_set(layout2);
  auto write_buffer = [&](VkDescriptorSet set,
                          std::uint32_t binding,
                          VkDescriptorType type,
                          const Buffer& buf) {
    VkDescriptorBufferInfo info{buf.handle, 0, buf.size};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorCount = 1;
    w.descriptorType = type;
    w.pBufferInfo = &info;
    vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
  };
  write_buffer(set0, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
               draw_ubo);
  write_buffer(set1, 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
               palette);
  write_buffer(set2, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
               frame_ubo);
  for (int i = 0; i < 2; ++i) {
    VkDescriptorImageInfo info{
        sampler, i == 0 ? shadow_tex.view : albedo_tex.view,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set2;
    w.dstBinding = static_cast<std::uint32_t>(1 + i);
    w.descriptorCount = 1;
    w.descriptorType =
        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w.pImageInfo = &info;
    vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
  }

  // ---- Graphics pipeline from generated SPIR-V ----
  VkShaderModule vert_mod = make_module(dev, vert_spv);
  VkShaderModule frag_mod = make_module(dev, frag_spv);
  VkPipelineLayout pipe_layout = VK_NULL_HANDLE;
  {
    VkDescriptorSetLayout layouts[3] = {layout0, layout1,
                                        layout2};
    VkPipelineLayoutCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount = 3;
    ci.pSetLayouts = layouts;
    vk_ok(vkCreatePipelineLayout(dev, &ci, nullptr,
                                 &pipe_layout),
          "vkCreatePipelineLayout");
  }
  VkPipeline pipeline = VK_NULL_HANDLE;
  {
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert_mod;
    stages[0].pName = "main";
    stages[1].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag_mod;
    stages[1].pName = "main";
    VkVertexInputBindingDescription binding{
        0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    VkVertexInputAttributeDescription attrs[6] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, 24},
        {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 32},
        {4, 0, VK_FORMAT_R32G32B32A32_SINT, 48},
        {5, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 64}};
    VkPipelineVertexInputStateCreateInfo vin{};
    vin.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vin.vertexBindingDescriptionCount = 1;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 6;
    vin.pVertexAttributeDescriptions = attrs;
    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport viewport{0, 0, static_cast<float>(kW),
                        static_cast<float>(kH), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {kW, kH}};
    VkPipelineViewportStateCreateInfo vp{};
    vp.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.pViewports = &viewport;
    vp.scissorCount = 1;
    vp.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineColorBlendAttachmentState blend_att{};
    blend_att.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blend_att;
    VkGraphicsPipelineCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    ci.stageCount = 2;
    ci.pStages = stages;
    ci.pVertexInputState = &vin;
    ci.pInputAssemblyState = &ia;
    ci.pViewportState = &vp;
    ci.pRasterizationState = &rs;
    ci.pMultisampleState = &ms;
    ci.pDepthStencilState = &ds;
    ci.pColorBlendState = &blend;
    ci.layout = pipe_layout;
    ci.renderPass = render_pass;
    ci.subpass = 0;
    check(vk_ok(vkCreateGraphicsPipelines(
                    dev, VK_NULL_HANDLE, 1, &ci, nullptr,
                    &pipeline),
                "vkCreateGraphicsPipelines"),
          "graphics pipeline created from generated SPIR-V");
  }

  // ---- Draw + readback ----
  Buffer color_read, depth_read;
  probe.make_buffer(kW * kH * 4,
                    VK_BUFFER_USAGE_TRANSFER_DST_BIT, host_flags,
                    color_read);
  probe.make_buffer(kW * kH * 4,
                    VK_BUFFER_USAGE_TRANSFER_DST_BIT, host_flags,
                    depth_read);
  {
    VkCommandBuffer cmd = alloc_cmd();
    VkClearValue clears[2]{};
    clears[0].color = {{0.05f, 0.05f, 0.2f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo rp{};
    rp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass = render_pass;
    rp.framebuffer = framebuffer;
    rp.renderArea = {{0, 0}, {kW, kH}};
    rp.clearValueCount = 2;
    rp.pClearValues = clears;
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      pipeline);
    VkDescriptorSet sets[3] = {set0, set1, set2};
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipe_layout, 0, 3, sets, 0, nullptr);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertex_buf.handle,
                           &offset);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(cmd);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0,
                               1};
    region.imageExtent = {kW, kH, 1};
    vkCmdCopyImageToBuffer(
        cmd, color_img.handle,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, color_read.handle,
        1, &region);
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    vkCmdCopyImageToBuffer(
        cmd, depth_img.handle,
        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, depth_read.handle,
        1, &region);
    vkEndCommandBuffer(cmd);
    check(submit_and_wait(dev, probe.queue, cmd),
          "offscreen draw submit");
    vkFreeCommandBuffers(dev, pool, 1, &cmd);
  }
  std::vector<std::uint8_t> pixels(kW * kH * 4);
  std::vector<float> depths(kW * kH);
  {
    void* mapped = nullptr;
    vkMapMemory(dev, color_read.memory, 0, color_read.size, 0,
                &mapped);
    std::memcpy(pixels.data(), mapped, pixels.size());
    vkUnmapMemory(dev, color_read.memory);
    vkMapMemory(dev, depth_read.memory, 0, depth_read.size, 0,
                &mapped);
    std::memcpy(depths.data(), mapped, depths.size() * 4);
    vkUnmapMemory(dev, depth_read.memory);
  }
  auto px = [&](std::uint32_t x, std::uint32_t y) {
    return &pixels[(y * kW + x) * 4];
  };
  const std::uint8_t* center = px(kW / 2, kH / 2);
  const std::uint8_t* corner = px(2, 2);
  std::printf(
      "[probe] center pixel RGBA=%u,%u,%u,%u depth=%.4f\n",
      center[0], center[1], center[2], center[3],
      depths[(kH / 2) * kW + kW / 2]);
  std::printf("[probe] corner pixel RGBA=%u,%u,%u,%u depth=%.4f\n",
              corner[0], corner[1], corner[2], corner[3],
              depths[2 * kW + 2]);
  // Expected center: albedo white * (0.9,0.85,0.8), ndl=1,
  // shadow=1, +8% ambient, no fresnel head-on:
  // (0.972, 0.918, 0.864) -> ~(248, 234, 220).
  check(center[0] > 220 && center[1] > 200 && center[2] > 180 &&
            center[0] > center[1] && center[1] > center[2],
        "center pixel matches material lighting expectation");
  check(std::abs(static_cast<int>(corner[0]) - 13) <= 2 &&
            std::abs(static_cast<int>(corner[2]) - 51) <= 2,
        "corner pixel is clear color");
  const float center_depth = depths[(kH / 2) * kW + kW / 2];
  check(center_depth > 0.45f && center_depth < 0.55f,
        "center depth ~0.5 (triangle plane)");
  check(depths[2 * kW + 2] > 0.99f, "corner depth is clear 1.0");
  std::size_t lit = 0;
  for (std::size_t i = 0; i < kW * kH; ++i)
    if (depths[i] < 0.99f) ++lit;
  std::printf("[probe] triangle coverage %zu/%u pixels, "
              "pixel FNV-1a=%016llx\n",
              lit, kW * kH,
              static_cast<unsigned long long>(
                  fnv1a(pixels.data(), pixels.size())));
  check(lit > 4000 && lit < 30000,
        "triangle coverage in expected range");
  if (!out_ppm.empty()) {
    std::FILE* f = std::fopen(out_ppm.c_str(), "wb");
    if (f) {
      std::fprintf(f, "P6\n%u %u\n255\n", kW, kH);
      for (std::size_t i = 0; i < kW * kH; ++i)
        std::fwrite(&pixels[i * 4], 1, 3, f);
      std::fclose(f);
      std::printf("[probe] wrote %s\n", out_ppm.c_str());
    }
  }

  // ---- Compute: particle integrate vs CPU reference ----
  constexpr std::uint32_t kParticles = 128;
  struct Particle {
    float pos_life[4];
    float vel_size[4];
  };
  std::vector<Particle> particles(kParticles);
  for (std::uint32_t i = 0; i < kParticles; ++i) {
    particles[i] = {{static_cast<float>(i) * 0.01f,
                     0.5f + static_cast<float>(i % 7) * 0.1f,
                     0.0f, 0.9f},
                    {0.1f, 0.2f, 0.0f, 1.0f}};
  }
  // One particle below ground and one about to expire, to hit
  // the bounce and respawn branches.
  particles[3].pos_life[1] = -0.5f;
  particles[3].vel_size[1] = -1.0f;
  particles[5].pos_life[3] = 0.001f;
  const std::vector<Particle> before = particles;
  Buffer particle_buf, particle_ubo;
  probe.make_buffer(sizeof(Particle) * kParticles,
                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                    host_flags, particle_buf);
  probe.upload(particle_buf, particles.data(),
               sizeof(Particle) * kParticles);
  struct ParticleUniforms {  // std140
    float dt, drag, ground_y, pad;
    float gravity[4];
  } puni{0.016f, 0.1f, 0.0f, 0.0f, {0, -9.8f, 0, 0}};
  probe.make_buffer(sizeof(puni),
                    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                    host_flags, particle_ubo);
  probe.upload(particle_ubo, &puni, sizeof(puni));
  VkDescriptorSet set_comp = alloc_set(layout_comp);
  write_buffer(set_comp, 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
               particle_buf);
  write_buffer(set_comp, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
               particle_ubo);
  VkShaderModule comp_mod = make_module(dev, comp_spv);
  VkPipelineLayout comp_layout = VK_NULL_HANDLE;
  {
    VkPipelineLayoutCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount = 1;
    ci.pSetLayouts = &layout_comp;
    vk_ok(vkCreatePipelineLayout(dev, &ci, nullptr,
                                 &comp_layout),
          "vkCreatePipelineLayout(compute)");
  }
  VkPipeline comp_pipeline = VK_NULL_HANDLE;
  {
    VkComputePipelineCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    ci.stage.sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    ci.stage.module = comp_mod;
    ci.stage.pName = "main";
    ci.layout = comp_layout;
    check(vk_ok(vkCreateComputePipelines(
                    dev, VK_NULL_HANDLE, 1, &ci, nullptr,
                    &comp_pipeline),
                "vkCreateComputePipelines"),
          "compute pipeline created from generated SPIR-V");
  }
  {
    VkCommandBuffer cmd = alloc_cmd();
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE,
                      comp_pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE,
                            comp_layout, 0, 1, &set_comp, 0,
                            nullptr);
    vkCmdDispatch(cmd, kParticles / 64, 1, 1);
    vkEndCommandBuffer(cmd);
    check(submit_and_wait(dev, probe.queue, cmd),
          "compute dispatch submit");
    vkFreeCommandBuffers(dev, pool, 1, &cmd);
  }
  {
    void* mapped = nullptr;
    vkMapMemory(dev, particle_buf.memory, 0, particle_buf.size,
                0, &mapped);
    std::memcpy(particles.data(), mapped,
                sizeof(Particle) * kParticles);
    vkUnmapMemory(dev, particle_buf.memory);
  }
  float max_err = 0.0f;
  for (std::uint32_t i = 0; i < kParticles; ++i) {
    Particle ref = before[i];
    ref.vel_size[0] += puni.gravity[0] * puni.dt;
    ref.vel_size[1] += puni.gravity[1] * puni.dt;
    ref.vel_size[2] += puni.gravity[2] * puni.dt;
    const float damp = std::max(0.0f, 1.0f - puni.drag * puni.dt);
    ref.vel_size[0] *= damp;
    ref.vel_size[1] *= damp;
    ref.vel_size[2] *= damp;
    ref.pos_life[0] += ref.vel_size[0] * puni.dt;
    ref.pos_life[1] += ref.vel_size[1] * puni.dt;
    ref.pos_life[2] += ref.vel_size[2] * puni.dt;
    if (ref.pos_life[1] < puni.ground_y) {
      ref.pos_life[1] = puni.ground_y;
      ref.vel_size[1] = std::abs(ref.vel_size[1]) * 0.4f;
    }
    ref.pos_life[3] -= puni.dt * 0.25f;
    if (ref.pos_life[3] <= 0.0f) {
      ref.pos_life[3] = 1.0f;
      ref.pos_life[1] = puni.ground_y + 1.0f;
      ref.vel_size[0] = 0.0f;
      ref.vel_size[1] = 1.0f;
      ref.vel_size[2] = 0.0f;
    }
    const float* got = particles[i].pos_life;
    const float* want = ref.pos_life;
    const float* got_v = particles[i].vel_size;
    const float* want_v = ref.vel_size;
    for (int k = 0; k < 4; ++k) {
      max_err = std::max(max_err, std::abs(got[k] - want[k]));
      max_err =
          std::max(max_err, std::abs(got_v[k] - want_v[k]));
    }
  }
  std::printf("[probe] particle max abs err vs CPU ref: %.3g\n",
              static_cast<double>(max_err));
  check(max_err < 1e-5f,
        "compute particle results match CPU reference");
  check(particles[3].pos_life[1] == 0.0f &&
            particles[3].vel_size[1] > 0.0f,
        "ground bounce branch executed");
  check(particles[5].pos_life[3] == 1.0f,
        "respawn branch executed");

  // ---- Cleanup ----
  vkDeviceWaitIdle(dev);
  vkDestroyPipeline(dev, comp_pipeline, nullptr);
  vkDestroyPipelineLayout(dev, comp_layout, nullptr);
  vkDestroyShaderModule(dev, comp_mod, nullptr);
  vkDestroyPipeline(dev, pipeline, nullptr);
  vkDestroyPipelineLayout(dev, pipe_layout, nullptr);
  vkDestroyShaderModule(dev, vert_mod, nullptr);
  vkDestroyShaderModule(dev, frag_mod, nullptr);
  vkDestroyDescriptorPool(dev, desc_pool, nullptr);
  for (VkDescriptorSetLayout l :
       {layout0, layout1, layout2, layout_comp})
    vkDestroyDescriptorSetLayout(dev, l, nullptr);
  vkDestroyFramebuffer(dev, framebuffer, nullptr);
  vkDestroyRenderPass(dev, render_pass, nullptr);
  vkDestroySampler(dev, sampler, nullptr);
  probe.destroy_image(color_img);
  probe.destroy_image(depth_img);
  probe.destroy_image(shadow_tex);
  probe.destroy_image(albedo_tex);
  for (Buffer* b : {&draw_ubo, &palette, &frame_ubo, &vertex_buf,
                    &staging, &color_read, &depth_read,
                    &particle_buf, &particle_ubo})
    probe.destroy_buffer(*b);
  vkDestroyCommandPool(dev, pool, nullptr);
  vkDestroyDevice(dev, nullptr);
  vkDestroyInstance(probe.instance, nullptr);

  std::printf("[probe] RESULT %s (%d checks, %d failures)\n",
              g_failures == 0 ? "PASS" : "FAIL", g_checks,
              g_failures);
  return g_failures == 0 ? 0 : 1;
}
