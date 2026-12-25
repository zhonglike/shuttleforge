// Shuttleforge Vulkan generated-terrain offscreen render
// (2026-12-25).
//
// Standalone (not in CMake, like the other *_demo tools):
//   g++ -std=c++20 -O1 -Wall -Wextra -I include
//       tools/vulkan_terrain_render.cpp -lvulkan
//       -o /tmp/vulkan_terrain_render
//   /tmp/vulkan_terrain_render --outdir DIR
//
// Renders the default-seed terrain_gen world (disclosed
// overrides mountain_height_m=300, latitude=49, same as
// the CPU evidence) as a 96x96 indexed mesh with
// material-weight vertex attributes through generated
// terrain/sky/water GLSL (terrain_vulkan.h), compiled at
// runtime with glslangValidator + spirv-val and reconciled
// against self-written SPIR-V reflection, at 640x360
// offscreen with depth. The same camera/config is rendered
// by the CPU software renderer for a pixel-difference /
// horizon comparison.
//
// What it does NOT prove: on this VM the only Vulkan
// device is llvmpipe (lavapipe), a CPU SOFTWARE rasterizer.
// Timings are lavapipe wall time on this VM and must not
// be extrapolated to real GPUs. Real GPU NOT_VERIFIED;
// carrier 0/4, template 0/7, READY NONE unchanged.
// Declared frame differences vs the CPU reference: no
// shadow map (visibility=1), no vegetation cones / river
// ribbons, water is a blended plane (no shoreline foam;
// seabed skirt quad mirrors the CPU scene),
// no SSAA, per-vertex weight interpolation (CPU blends
// per-triangle centroid into a quantized palette).

#include <vulkan/vulkan.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/render/terrain_vulkan.h"

using namespace wf;
using namespace wf::render;

namespace {

int g_checks = 0;
int g_failures = 0;
void check(bool ok, const std::string& what) {
  ++g_checks;
  std::printf("[vk-terrain] %s %s\n", ok ? "ok  " : "FAIL",
              what.c_str());
  if (!ok) ++g_failures;
}
bool vk_ok(VkResult r, const char* what) {
  if (r != VK_SUCCESS)
    std::printf("[vk-terrain] Vulkan error %d at %s\n",
                static_cast<int>(r), what);
  return r == VK_SUCCESS;
}
double ms_since(std::chrono::steady_clock::time_point t0) {
  return std::chrono::duration<double, std::milli>(
             std::chrono::steady_clock::now() - t0)
      .count();
}
bool write_text(const std::string& path, const std::string& s) {
  std::FILE* f = std::fopen(path.c_str(), "wb");
  if (!f) return false;
  const bool ok = std::fwrite(s.data(), 1, s.size(), f) == s.size();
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
bool compile_glsl(const std::string& dir, const char* file,
                  const std::string& glsl,
                  std::vector<std::uint8_t>& spirv) {
  const std::string src = dir + "/" + file;
  const std::string dst = src + ".spv";
  if (!write_text(src, glsl)) return false;
  for (const std::string& cmd :
       {"glslangValidator -V " + src + " -o " + dst + " 2>&1",
        "spirv-val " + dst + " 2>&1"}) {
    std::FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return false;
    std::string log;
    char buf[512];
    while (std::fgets(buf, sizeof(buf), pipe)) log += buf;
    if (pclose(pipe) != 0) {
      std::printf("[vk-terrain] tool failed: %s\n%s\n",
                  cmd.c_str(), log.c_str());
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
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "DISCRETE";
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
      return "INTEGRATED";
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "VIRTUAL";
    default: return "OTHER";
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
struct Ctx {
  VkInstance instance = VK_NULL_HANDLE;
  VkPhysicalDevice physical = VK_NULL_HANDLE;
  VkDevice device = VK_NULL_HANDLE;
  VkQueue queue = VK_NULL_HANDLE;
  std::uint32_t queue_family = 0;
  VkPhysicalDeviceMemoryProperties mem_props{};
  std::uint32_t find_memory(std::uint32_t type_bits,
                            VkMemoryPropertyFlags want) const {
    for (std::uint32_t i = 0; i < mem_props.memoryTypeCount; ++i)
      if ((type_bits & (1u << i)) &&
          (mem_props.memoryTypes[i].propertyFlags & want) == want)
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
    if (!vk_ok(vkCreateBuffer(device, &ci, nullptr, &out.handle),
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
    if (!vk_ok(vkAllocateMemory(device, &ai, nullptr, &out.memory),
               "vkAllocateMemory(buffer)"))
      return false;
    out.size = size;
    return vk_ok(
        vkBindBufferMemory(device, out.handle, out.memory, 0),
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
  bool readback(const Buffer& buf, void* data, std::size_t bytes) {
    void* mapped = nullptr;
    if (!vk_ok(vkMapMemory(device, buf.memory, 0, buf.size, 0,
                           &mapped),
               "vkMapMemory(readback)"))
      return false;
    std::memcpy(data, mapped, bytes);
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
    if (!vk_ok(vkAllocateMemory(device, &ai, nullptr, &out.memory),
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
                               60ull * 1000 * 1000 * 1000),
               "vkWaitForFences");
  vkDestroyFence(device, fence, nullptr);
  return ok;
}
// Median first-covered row per column (horizon proxy).
double horizon_median_row(const std::vector<float>& depth, int w,
                          int h, float covered_below) {
  std::vector<int> rows;
  for (int x = 0; x < w; ++x)
    for (int y = 0; y < h; ++y)
      if (depth[static_cast<std::size_t>(y) * w + x] <
          covered_below) {
        rows.push_back(y);
        break;
      }
  if (rows.empty()) return -1.0;
  std::sort(rows.begin(), rows.end());
  return rows[rows.size() / 2];
}
// Highest covered pixel row (peak silhouette). Median
// horizon rows are NOT comparable across the two frames:
// the CPU scene includes a seabed skirt quad and a water
// post pass that both write depth out to the sea horizon,
// while the Vulkan water plane writes no depth and there
// is no skirt. The peak row is geometry both frames share.
int peak_row(const std::vector<float>& depth, int w, int h,
             float covered_below) {
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      if (depth[static_cast<std::size_t>(y) * w + x] <
          covered_below)
        return y;
  return -1;
}
}  // namespace

int main(int argc, char** argv) {
  std::string outdir = ".";
  for (int i = 1; i < argc; ++i)
    if (std::strcmp(argv[i], "--outdir") == 0 && i + 1 < argc)
      outdir = argv[++i];
  constexpr int kW = 640, kH = 360, kVerts = 96;
  const float aspect = static_cast<float>(kW) / kH;

  // ---- World, mesh, CPU comparison frame ----
  const auto t_gen = std::chrono::steady_clock::now();
  auto world = world::generate_terrain(terrain_render_world_config());
  const double gen_ms = ms_since(t_gen);
  check(world.has_value(), "terrain generation (default seed, "
                           "mountain_height_m=300, latitude=49)");
  if (!world) return 1;
  TerrainRenderConfig cfg;
  cfg.verts_per_axis = kVerts;  // match Vulkan mesh resolution
  const auto t_mesh = std::chrono::steady_clock::now();
  TerrainVkMesh mesh;
  const bool mesh_ok = build_terrain_vulkan_mesh(*world, kVerts, mesh);
  const double mesh_ms = ms_since(t_mesh);
  check(mesh_ok && mesh.vertices.size() == 96u * 96u &&
            mesh.indices.size() == 95u * 95u * 6u,
        "indexed mesh 96x96 verts, 54150 indices");
  const auto t_cpu = std::chrono::steady_clock::now();
  TerrainRenderStats cpu_stats;
  const SoftImage cpu_img = render_terrain_software(
      *world, cfg, kW, kH, false, &cpu_stats);
  const double cpu_ms = ms_since(t_cpu);
  check(cpu_img.width == kW && cpu_img.height == kH,
        "CPU comparison frame same camera 640x360 (no SSAA)");
  // Land-only CPU frame for the horizon metric: the full
  // CPU frame's water post pass writes depth out to the
  // sea horizon, while the Vulkan water plane does not
  // write depth, so land horizons need matching geometry
  // (no water/veg/river) on the CPU side.
  TerrainRenderConfig land_cfg = cfg;
  land_cfg.water = false;
  land_cfg.vegetation_cap = 0;
  land_cfg.river_overlay = false;
  const SoftImage cpu_land_img =
      render_terrain_software(*world, land_cfg, kW, kH, false,
                              nullptr);

  // ---- Generate + compile + reflect shaders ----
  const TerrainVkShaders shaders = generate_terrain_vulkan_shaders();
  check(validate_descriptor_compatibility(
            shaders.terrain_vert.bindings,
            shaders.terrain_frag.bindings)
            .empty(),
        "cross-stage descriptor compatibility (draw set0, "
        "frame set1)");
  char dir_template[] = "/tmp/wf_vk_terrain_XXXXXX";
  const char* dir_c = mkdtemp(dir_template);
  if (!dir_c) return 2;
  const std::string dir = dir_c;
  struct StageJob {
    const char* file;
    const TerrainVkStage* stage;
    std::vector<std::uint8_t> spv;
  };
  std::vector<StageJob> jobs = {
      {"terrain.vert", &shaders.terrain_vert, {}},
      {"terrain.frag", &shaders.terrain_frag, {}},
      {"sky.vert", &shaders.sky_vert, {}},
      {"sky.frag", &shaders.sky_frag, {}},
      {"water.vert", &shaders.water_vert, {}},
      {"water.frag", &shaders.water_frag, {}},
  };
  const auto t_compile = std::chrono::steady_clock::now();
  bool compiled = true;
  for (StageJob& job : jobs) {
    compiled &= compile_glsl(dir, job.file, job.stage->glsl,
                             job.spv);
    // Keep generated GLSL as evidence next to the PNG.
    write_text(outdir + "/" + job.file, job.stage->glsl);
  }
  const double compile_ms = ms_since(t_compile);
  check(compiled,
        "glslangValidator -V + spirv-val on 6 generated stages");
  if (!compiled) return 1;
  std::size_t total_spv = 0;
  bool reflected = true;
  for (const StageJob& job : jobs) {
    total_spv += job.spv.size();
    const SpirvReflection refl = parse_spirv_bytes(job.spv);
    const auto issues = reconcile_spirv(
        refl, job.stage->bindings, job.stage->locations);
    if (!issues.empty()) {
      reflected = false;
      for (const LinkIssue& issue : issues)
        std::printf("[vk-terrain] reflection %s %s %s (%s)\n",
                    job.file, issue.code.c_str(),
                    issue.name.c_str(), issue.detail.c_str());
    }
    std::printf("[vk-terrain] stage %s spirv=%zuB entry=%s "
                "issues=%zu\n",
                job.file, job.spv.size(), refl.entry_point.c_str(),
                issues.size());
  }
  check(reflected, "SPIR-V reflection reconcile issues=0 (6 stages)");

  // ---- Vulkan device ----
  Ctx ctx;
  VkApplicationInfo app{};
  app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app.pApplicationName = "shuttleforge-vulkan-terrain-render";
  app.apiVersion = VK_API_VERSION_1_1;
  VkInstanceCreateInfo ici{};
  ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  ici.pApplicationInfo = &app;
  if (!vk_ok(vkCreateInstance(&ici, nullptr, &ctx.instance),
             "vkCreateInstance"))
    return 2;
  std::uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(ctx.instance, &device_count, nullptr);
  std::vector<VkPhysicalDevice> devices(device_count);
  if (device_count)
    vkEnumeratePhysicalDevices(ctx.instance, &device_count,
                               devices.data());
  int best_rank = -1;
  std::string selected_name, selected_class;
  for (VkPhysicalDevice dev : devices) {
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(dev, &props);
    std::uint32_t qcount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qcount, nullptr);
    std::vector<VkQueueFamilyProperties> queues(qcount);
    vkGetPhysicalDeviceQueueFamilyProperties(dev, &qcount,
                                             queues.data());
    std::uint32_t family = UINT32_MAX;
    for (std::uint32_t i = 0; i < qcount; ++i)
      if ((queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
          (queues[i].queueFlags & VK_QUEUE_COMPUTE_BIT))
        family = i;
    std::printf("[vk-terrain] device '%s' class=%s api=%u.%u.%u\n",
                props.deviceName, device_class(props),
                VK_API_VERSION_MAJOR(props.apiVersion),
                VK_API_VERSION_MINOR(props.apiVersion),
                VK_API_VERSION_PATCH(props.apiVersion));
    const int rank = class_rank(device_class(props));
    if (family != UINT32_MAX && rank > best_rank) {
      best_rank = rank;
      ctx.physical = dev;
      ctx.queue_family = family;
      selected_name = props.deviceName;
      selected_class = device_class(props);
    }
  }
  check(ctx.physical != VK_NULL_HANDLE,
        "graphics+compute queue family found");
  if (!ctx.physical) return 1;
  std::printf("[vk-terrain] selected '%s' class=%s\n",
              selected_name.c_str(), selected_class.c_str());
  if (selected_class == "SOFTWARE")
    std::printf("[vk-terrain] NOTE: SOFTWARE device (lavapipe/"
                "llvmpipe) -- API path proof only, timings are "
                "this VM's CPU wall time, real GPU "
                "NOT_VERIFIED\n");
  vkGetPhysicalDeviceMemoryProperties(ctx.physical, &ctx.mem_props);
  const float priority = 1.0f;
  VkDeviceQueueCreateInfo qci{};
  qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  qci.queueFamilyIndex = ctx.queue_family;
  qci.queueCount = 1;
  qci.pQueuePriorities = &priority;
  VkDeviceCreateInfo dci{};
  dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  dci.queueCreateInfoCount = 1;
  dci.pQueueCreateInfos = &qci;
  if (!vk_ok(vkCreateDevice(ctx.physical, &dci, nullptr,
                            &ctx.device),
             "vkCreateDevice"))
    return 1;
  vkGetDeviceQueue(ctx.device, ctx.queue_family, 0, &ctx.queue);
  const VkDevice dev = ctx.device;
  const auto t_setup = std::chrono::steady_clock::now();

  VkCommandPool pool = VK_NULL_HANDLE;
  {
    VkCommandPoolCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    ci.queueFamilyIndex = ctx.queue_family;
    ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    vk_ok(vkCreateCommandPool(dev, &ci, nullptr, &pool),
          "vkCreateCommandPool");
  }
  const VkMemoryPropertyFlags host_flags =
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
      VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

  // ---- Buffers ----
  const SoftEnvironment env = terrain_render_environment(cfg);
  Buffer draw_ubo, frame_ubo, vertex_buf, index_buf, skirt_vbuf,
      water_vbuf,
      water_ibuf, color_read, depth_read;
  {
    TerrainVkDrawUniforms draw{};
    const TerrainVkMat4 vp =
        make_terrain_view_proj(cfg.camera, aspect, 5.0f, 8000.0f);
    std::memcpy(draw.view_proj, vp.m, sizeof(draw.view_proj));
    ctx.make_buffer(sizeof(draw), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                    host_flags, draw_ubo);
    ctx.upload(draw_ubo, &draw, sizeof(draw));
    const TerrainVkFrameUniforms frame = make_terrain_frame_uniforms(
        cfg.camera, env, aspect, world->config.sea_level_m);
    ctx.make_buffer(sizeof(frame),
                    VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, host_flags,
                    frame_ubo);
    ctx.upload(frame_ubo, &frame, sizeof(frame));
    ctx.make_buffer(mesh.vertices.size() * sizeof(TerrainVkVertex),
                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_flags,
                    vertex_buf);
    ctx.upload(vertex_buf, mesh.vertices.data(),
               mesh.vertices.size() * sizeof(TerrainVkVertex));
    ctx.make_buffer(mesh.indices.size() * sizeof(std::uint32_t),
                    VK_BUFFER_USAGE_INDEX_BUFFER_BIT, host_flags,
                    index_buf);
    ctx.upload(index_buf, mesh.indices.data(),
               mesh.indices.size() * sizeof(std::uint32_t));
    // Seabed skirt quad at sea-16 m, mirroring the CPU
    // scene, so the square region edge does not draw a
    // straight cut against the sky under the water plane.
    {
      const float sea0 = world->config.sea_level_m;
      const float e0 = 12000.0f;
      TerrainVkVertex skirt[4]{};
      const float corners[4][2] = {{-e0, -e0}, {e0, -e0},
                                   {-e0, e0}, {e0, e0}};
      for (int i = 0; i < 4; ++i) {
        skirt[i].pos[0] = corners[i][0];
        skirt[i].pos[1] = sea0 - 16.0f;
        skirt[i].pos[2] = corners[i][1];
        skirt[i].normal[1] = 1.0f;
        skirt[i].mat0[3] = 1.0f;       // sand
        skirt[i].mat1[1] = -16.0f;     // elev -> teal depth tint
        skirt[i].tint[0] = 0.55f;      // ocean biome tint
        skirt[i].tint[1] = 0.75f;
        skirt[i].tint[2] = 0.80f;
        skirt[i].tint[3] = 1.0f;
      }
      ctx.make_buffer(sizeof(skirt),
                      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_flags,
                      skirt_vbuf);
      ctx.upload(skirt_vbuf, skirt, sizeof(skirt));
    }
    const float sea = world->config.sea_level_m;
    const float e = 60000.0f;  // edge pushed past frame/horizon
    const float water_verts[4][3] = {{-e, sea, -e},
                                     {e, sea, -e},
                                     {-e, sea, e},
                                     {e, sea, e}};
    const std::uint32_t water_idx[6] = {0, 2, 1, 1, 2, 3};
    ctx.make_buffer(sizeof(water_verts),
                    VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, host_flags,
                    water_vbuf);
    ctx.upload(water_vbuf, water_verts, sizeof(water_verts));
    ctx.make_buffer(sizeof(water_idx),
                    VK_BUFFER_USAGE_INDEX_BUFFER_BIT, host_flags,
                    water_ibuf);
    ctx.upload(water_ibuf, water_idx, sizeof(water_idx));
    ctx.make_buffer(kW * kH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                    host_flags, color_read);
    ctx.make_buffer(kW * kH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                    host_flags, depth_read);
  }

  // ---- Offscreen targets + render pass ----
  Image color_img, depth_img;
  ctx.make_image(kW, kH, VK_FORMAT_R8G8B8A8_UNORM,
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                     VK_IMAGE_USAGE_TRANSFER_SRC_BIT,
                 VK_IMAGE_ASPECT_COLOR_BIT, color_img);
  ctx.make_image(kW, kH, VK_FORMAT_D32_SFLOAT,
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
    atts[0].finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    atts[1] = atts[0];
    atts[1].format = VK_FORMAT_D32_SFLOAT;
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
    dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                       VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dep.dstStageMask = dep.srcStageMask;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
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

  // ---- Descriptors: set0 draw UBO (vertex), set1 frame UBO
  // (fragment), shared by all three pipelines ----
  auto make_layout = [&](VkShaderStageFlags stage) {
    VkDescriptorSetLayoutBinding binding{
        0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, stage, nullptr};
    VkDescriptorSetLayoutCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    ci.bindingCount = 1;
    ci.pBindings = &binding;
    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    vk_ok(vkCreateDescriptorSetLayout(dev, &ci, nullptr, &layout),
          "vkCreateDescriptorSetLayout");
    return layout;
  };
  VkDescriptorSetLayout layout0 =
      make_layout(VK_SHADER_STAGE_VERTEX_BIT);
  VkDescriptorSetLayout layout1 =
      make_layout(VK_SHADER_STAGE_FRAGMENT_BIT);
  VkDescriptorPool desc_pool = VK_NULL_HANDLE;
  {
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2};
    VkDescriptorPoolCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    ci.maxSets = 2;
    ci.poolSizeCount = 1;
    ci.pPoolSizes = &size;
    vk_ok(vkCreateDescriptorPool(dev, &ci, nullptr, &desc_pool),
          "vkCreateDescriptorPool");
  }
  auto alloc_set = [&](VkDescriptorSetLayout layout,
                       const Buffer& buf) {
    VkDescriptorSetAllocateInfo ai{};
    ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool = desc_pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts = &layout;
    VkDescriptorSet set = VK_NULL_HANDLE;
    vk_ok(vkAllocateDescriptorSets(dev, &ai, &set),
          "vkAllocateDescriptorSets");
    VkDescriptorBufferInfo info{buf.handle, 0, buf.size};
    VkWriteDescriptorSet w{};
    w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet = set;
    w.dstBinding = 0;
    w.descriptorCount = 1;
    w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    w.pBufferInfo = &info;
    vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
    return set;
  };
  VkDescriptorSet set0 = alloc_set(layout0, draw_ubo);
  VkDescriptorSet set1 = alloc_set(layout1, frame_ubo);
  VkPipelineLayout pipe_layout = VK_NULL_HANDLE;
  {
    VkDescriptorSetLayout layouts[2] = {layout0, layout1};
    VkPipelineLayoutCreateInfo ci{};
    ci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount = 2;
    ci.pSetLayouts = layouts;
    vk_ok(vkCreatePipelineLayout(dev, &ci, nullptr, &pipe_layout),
          "vkCreatePipelineLayout");
  }

  // ---- Pipelines ----
  std::vector<VkShaderModule> modules;
  for (const StageJob& job : jobs)
    modules.push_back(make_module(dev, job.spv));
  auto make_pipeline = [&](VkShaderModule vert, VkShaderModule frag,
                           const VkPipelineVertexInputStateCreateInfo&
                               vin,
                           VkBool32 depth_test, VkBool32 depth_write,
                           VkCompareOp depth_op, bool blend,
                           const char* name) {
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";
    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport viewport{0, 0, static_cast<float>(kW),
                        static_cast<float>(kH), 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {kW, kH}};
    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.pViewports = &viewport;
    vp.scissorCount = 1;
    vp.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo rs{};
    rs.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;  // declared simplification
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = depth_test;
    ds.depthWriteEnable = depth_write;
    ds.depthCompareOp = depth_op;
    VkPipelineColorBlendAttachmentState blend_att{};
    blend_att.blendEnable = blend ? VK_TRUE : VK_FALSE;
    blend_att.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blend_att.dstColorBlendFactor =
        VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blend_att.colorBlendOp = VK_BLEND_OP_ADD;
    blend_att.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blend_att.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    blend_att.alphaBlendOp = VK_BLEND_OP_ADD;
    blend_att.colorWriteMask = VK_COLOR_COMPONENT_R_BIT |
                               VK_COLOR_COMPONENT_G_BIT |
                               VK_COLOR_COMPONENT_B_BIT |
                               VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend_state{};
    blend_state.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend_state.attachmentCount = 1;
    blend_state.pAttachments = &blend_att;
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
    ci.pColorBlendState = &blend_state;
    ci.layout = pipe_layout;
    ci.renderPass = render_pass;
    ci.subpass = 0;
    VkPipeline pipeline = VK_NULL_HANDLE;
    check(vk_ok(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1,
                                          &ci, nullptr, &pipeline),
                name),
          std::string("pipeline created: ") + name);
    return pipeline;
  };
  VkVertexInputBindingDescription terrain_binding{
      0, sizeof(TerrainVkVertex), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription terrain_attrs[6] = {
      {0, 0, VK_FORMAT_R32G32B32_SFLOAT,
       static_cast<std::uint32_t>(offsetof(TerrainVkVertex, pos))},
      {1, 0, VK_FORMAT_R32G32B32_SFLOAT,
       static_cast<std::uint32_t>(
           offsetof(TerrainVkVertex, normal))},
      {2, 0, VK_FORMAT_R32G32_SFLOAT,
       static_cast<std::uint32_t>(offsetof(TerrainVkVertex, uv))},
      {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
       static_cast<std::uint32_t>(offsetof(TerrainVkVertex, mat0))},
      {4, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
       static_cast<std::uint32_t>(offsetof(TerrainVkVertex, mat1))},
      {5, 0, VK_FORMAT_R32G32B32A32_SFLOAT,
       static_cast<std::uint32_t>(offsetof(TerrainVkVertex, tint))}};
  VkPipelineVertexInputStateCreateInfo terrain_vin{};
  terrain_vin.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  terrain_vin.vertexBindingDescriptionCount = 1;
  terrain_vin.pVertexBindingDescriptions = &terrain_binding;
  terrain_vin.vertexAttributeDescriptionCount = 6;
  terrain_vin.pVertexAttributeDescriptions = terrain_attrs;
  VkPipelineVertexInputStateCreateInfo empty_vin{};
  empty_vin.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  VkVertexInputBindingDescription water_binding{
      0, 12, VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription water_attr{
      0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0};
  VkPipelineVertexInputStateCreateInfo water_vin{};
  water_vin.sType =
      VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
  water_vin.vertexBindingDescriptionCount = 1;
  water_vin.pVertexBindingDescriptions = &water_binding;
  water_vin.vertexAttributeDescriptionCount = 1;
  water_vin.pVertexAttributeDescriptions = &water_attr;

  VkPipeline terrain_pipe = make_pipeline(
      modules[0], modules[1], terrain_vin, VK_TRUE, VK_TRUE,
      VK_COMPARE_OP_LESS, false, "terrain");
  VkPipeline sky_pipe = make_pipeline(
      modules[2], modules[3], empty_vin, VK_TRUE, VK_FALSE,
      VK_COMPARE_OP_LESS_OR_EQUAL, false, "sky");
  VkPipeline water_pipe = make_pipeline(
      modules[4], modules[5], water_vin, VK_TRUE, VK_FALSE,
      VK_COMPARE_OP_LESS, true, "water");
  const double setup_ms = ms_since(t_setup);

  // ---- Draw twice, read back both ----
  auto render_once = [&](std::vector<std::uint8_t>& pixels,
                         std::vector<float>& depths) {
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
    VkClearValue clears[2]{};
    clears[0].color = {{0.35f, 0.45f, 0.60f, 1.0f}};
    clears[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo rp{};
    rp.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass = render_pass;
    rp.framebuffer = framebuffer;
    rp.renderArea = {{0, 0}, {kW, kH}};
    rp.clearValueCount = 2;
    rp.pClearValues = clears;
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);
    VkDescriptorSet sets[2] = {set0, set1};
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            pipe_layout, 0, 2, sets, 0, nullptr);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      sky_pipe);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      terrain_pipe);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertex_buf.handle, &offset);
    vkCmdBindIndexBuffer(cmd, index_buf.handle, 0,
                         VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(
        cmd, static_cast<std::uint32_t>(mesh.indices.size()), 1, 0,
        0, 0);
    // Seabed skirt (same terrain pipeline; water index
    // buffer winding reused).
    vkCmdBindVertexBuffers(cmd, 0, 1, &skirt_vbuf.handle, &offset);
    vkCmdBindIndexBuffer(cmd, water_ibuf.handle, 0,
                         VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, 6, 1, 0, 0, 0);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      water_pipe);
    vkCmdBindVertexBuffers(cmd, 0, 1, &water_vbuf.handle, &offset);
    vkCmdBindIndexBuffer(cmd, water_ibuf.handle, 0,
                         VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, 6, 1, 0, 0, 0);
    vkCmdEndRenderPass(cmd);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent = {kW, kH, 1};
    vkCmdCopyImageToBuffer(cmd, color_img.handle,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           color_read.handle, 1, &region);
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    vkCmdCopyImageToBuffer(cmd, depth_img.handle,
                           VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                           depth_read.handle, 1, &region);
    vkEndCommandBuffer(cmd);
    const bool ok = submit_and_wait(dev, ctx.queue, cmd);
    vkFreeCommandBuffers(dev, pool, 1, &cmd);
    pixels.assign(kW * kH * 4, 0);
    depths.assign(kW * kH, 1.0f);
    ctx.readback(color_read, pixels.data(), pixels.size());
    ctx.readback(depth_read, depths.data(), depths.size() * 4);
    return ok;
  };
  std::vector<std::uint8_t> pixels1, pixels2;
  std::vector<float> depths1, depths2;
  const auto t_draw1 = std::chrono::steady_clock::now();
  const bool draw1 = render_once(pixels1, depths1);
  const double draw1_ms = ms_since(t_draw1);
  const auto t_draw2 = std::chrono::steady_clock::now();
  const bool draw2 = render_once(pixels2, depths2);
  const double draw2_ms = ms_since(t_draw2);
  check(draw1 && draw2, "offscreen draw+readback submit x2");
  check(pixels1 == pixels2 && depths1 == depths2,
        "double-run pixels+depth byte-identical");

  // ---- Stats + CPU comparison ----
  SoftImage vk_img;
  vk_img.width = kW;
  vk_img.height = kH;
  vk_img.rgb.assign(kW * kH * 3, 0);
  vk_img.depth = depths1;
  std::size_t covered = 0;
  for (int i = 0; i < kW * kH; ++i) {
    vk_img.rgb[i * 3] = pixels1[i * 4];
    vk_img.rgb[i * 3 + 1] = pixels1[i * 4 + 1];
    vk_img.rgb[i * 3 + 2] = pixels1[i * 4 + 2];
    if (depths1[i] < 0.999f) ++covered;
  }
  const double coverage =
      static_cast<double>(covered) / (kW * kH);
  const SoftImageDiff diff = soft_image_diff(vk_img, cpu_img);
  const double vk_horizon =
      horizon_median_row(depths1, kW, kH, 0.999f);
  const double cpu_horizon = horizon_median_row(
      cpu_land_img.depth, kW, kH, 1e30f);  // finite = covered
  const double cpu_full_horizon = horizon_median_row(
      cpu_img.depth, kW, kH, 1e30f);  // incl. water post depth
  std::printf(
      "[vk-terrain] coverage=%.3f horizon_row vk=%.0f cpu=%.0f "
      "mean_abs_diff=%.2f max_abs=%d changed=%llu/%llu "
      "cpu_full_horizon=%.0f (water post writes depth; "
      "Vulkan water does not)\n",
      coverage, vk_horizon, cpu_horizon, diff.mean_abs_channel,
      diff.max_abs_channel,
      static_cast<unsigned long long>(diff.changed_pixels),
      static_cast<unsigned long long>(diff.pixels),
      cpu_full_horizon);
  std::printf(
      "[vk-terrain] cpu frame: terrain_tris=%llu river_tris=%llu "
      "veg=%llu water_coverage=%.3f (veg/river/shadow/SSAA "
      "absent in Vulkan frame -- declared)\n",
      static_cast<unsigned long long>(cpu_stats.terrain_triangles),
      static_cast<unsigned long long>(cpu_stats.river_triangles),
      static_cast<unsigned long long>(
          cpu_stats.vegetation_instances),
      static_cast<double>(cpu_stats.water_coverage));
  check(coverage > 0.25 && coverage < 0.98,
        "terrain+water depth coverage in expected range");
  check(diff.same_size && diff.mean_abs_channel < 80.0,
        "mean abs diff vs CPU frame bounded (shading approx "
        "differences declared)");
  const int vk_peak = peak_row(depths1, kW, kH, 0.999f);
  // 2000 m view-depth cap excludes the CPU seabed skirt
  // beyond the region (peak itself is ~1.7 km away).
  const int cpu_peak =
      peak_row(cpu_land_img.depth, kW, kH, 2000.0f);
  std::printf("[vk-terrain] peak_row vk=%d cpu_land=%d "
              "(median horizon: CPU water post writes depth, "
              "Vulkan water plane does not; skirt both)\n",
              vk_peak, cpu_peak);
  check(vk_peak > 0 && cpu_peak > 0 &&
            std::abs(vk_peak - cpu_peak) <= 3,
        "peak silhouette row agrees with CPU land frame "
        "within 3 rows");
  const std::string png_path =
      outdir + "/terrain_vulkan_render.png";
  const std::vector<std::uint8_t> png = soft_encode_png(vk_img);
  {
    std::FILE* f = std::fopen(png_path.c_str(), "wb");
    check(f != nullptr, "open PNG evidence path");
    if (f) {
      std::fwrite(png.data(), 1, png.size(), f);
      std::fclose(f);
    }
  }
  std::printf(
      "[vk-terrain] SUMMARY device='%s' class=%s size=%dx%d "
      "verts=%zu indices=%zu tris=%zu spirv_total=%zuB "
      "gen_ms=%.1f mesh_ms=%.1f cpu_render_ms=%.1f "
      "shader_compile_ms=%.1f vk_setup_ms=%.1f "
      "draw1_ms=%.1f draw2_ms=%.1f coverage=%.3f "
      "mean_abs_diff=%.2f horizon_vk=%.0f horizon_cpu=%.0f "
      "fnv=%016llx png=%s png_bytes=%zu\n",
      selected_name.c_str(), selected_class.c_str(), kW, kH,
      mesh.vertices.size(), mesh.indices.size(),
      mesh.indices.size() / 3, total_spv, gen_ms, mesh_ms, cpu_ms,
      compile_ms, setup_ms, draw1_ms, draw2_ms, coverage,
      diff.mean_abs_channel, vk_horizon, cpu_horizon,
      static_cast<unsigned long long>(vk_img.fnv1a()),
      png_path.c_str(), png.size());
  if (selected_class == "SOFTWARE")
    std::printf("[vk-terrain] NOTE: draw timings are lavapipe "
                "SOFTWARE wall time on this VM -- do not "
                "extrapolate to real GPU; real GPU "
                "NOT_VERIFIED\n");

  // ---- Cleanup ----
  vkDeviceWaitIdle(dev);
  for (VkPipeline p : {terrain_pipe, sky_pipe, water_pipe})
    vkDestroyPipeline(dev, p, nullptr);
  vkDestroyPipelineLayout(dev, pipe_layout, nullptr);
  for (VkShaderModule m : modules) vkDestroyShaderModule(dev, m, nullptr);
  vkDestroyDescriptorPool(dev, desc_pool, nullptr);
  vkDestroyDescriptorSetLayout(dev, layout0, nullptr);
  vkDestroyDescriptorSetLayout(dev, layout1, nullptr);
  vkDestroyFramebuffer(dev, framebuffer, nullptr);
  vkDestroyRenderPass(dev, render_pass, nullptr);
  ctx.destroy_image(color_img);
  ctx.destroy_image(depth_img);
  for (Buffer* b : {&draw_ubo, &frame_ubo, &vertex_buf, &index_buf,
                    &skirt_vbuf,
                    &water_vbuf, &water_ibuf, &color_read,
                    &depth_read})
    ctx.destroy_buffer(*b);
  vkDestroyCommandPool(dev, pool, nullptr);
  vkDestroyDevice(dev, nullptr);
  vkDestroyInstance(ctx.instance, nullptr);

  std::printf("[vk-terrain] RESULT %s (%d checks, %d failures)\n",
              g_failures == 0 ? "PASS" : "FAIL", g_checks,
              g_failures);
  return g_failures == 0 ? 0 : 1;
}
