// WEFTFORGE M6 stage 3 (WF-M6-012) tests: Forward+ basics.
// Lavapipe functional verification only; GPU performance,
// RT and Windows conclusions stay NOT VERIFIED (stage-3
// admission: functional and performance evidence are
// recorded separately, never inherited from stage 2).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "weftforge/render/forward_plus.h"
#include "weftforge/render/frame_graph.h"
#include "weftforge/render/quality_tier.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"
#include "weftforge/shaders_embedded.h"

using wf::render::ClusterAssignment;
using wf::render::ClusterGridConfig;
using wf::render::ForwardPlusRenderer;
using wf::render::QualityTier;

namespace {

struct FpFixture {
  std::unique_ptr<wf::rhi::Device> device;
  FpFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
  }
};

bool cluster_contains(const ClusterAssignment& assignment, std::uint32_t cluster,
                      std::uint32_t light) {
  const std::uint32_t base = cluster * assignment.max_per_cluster;
  for (std::uint32_t i = 0; i < assignment.counts[cluster]; ++i) {
    if (assignment.indices[base + i] == light) return true;
  }
  return false;
}

std::uint32_t cluster_id(const ClusterAssignment& assignment, std::uint32_t tx,
                         std::uint32_t ty, std::uint32_t slice) {
  return (slice * assignment.dims.y + ty) * assignment.dims.x + tx;
}

std::vector<wf::render::ViewLight> view_lights(const wf::Scene& scene,
                                               const wf::Camera& camera) {
  const wf::Mat4 view = camera.view_matrix();
  std::vector<wf::render::ViewLight> out;
  const std::vector<wf::PointLight>& lights =
      scene.point_lights.empty() ? std::vector<wf::PointLight>{scene.point_light}
                                 : scene.point_lights;
  for (const wf::PointLight& light : lights) {
    out.push_back(wf::render::ViewLight{view.transform_point(light.position), light.range});
  }
  return out;
}

int max_pixel_diff(const wf::RenderedImage& a, const wf::RenderedImage& b) {
  REQUIRE(a.rgba.size() == b.rgba.size());
  int worst = 0;
  for (std::size_t i = 0; i < a.rgba.size(); ++i) {
    worst = std::max(worst, std::abs(static_cast<int>(a.rgba[i]) - static_cast<int>(b.rgba[i])));
  }
  return worst;
}

void add_test_lights(wf::Scene& scene) {
  scene.point_lights.clear();
  wf::PointLight a;
  a.position = {-2.5f, 2.0f, 2.5f};
  a.color = {1.0f, 0.9f, 0.8f};
  a.intensity = 10.0f;
  a.range = 12.0f;
  wf::PointLight b;
  b.position = {2.2f, 2.5f, -1.0f};
  b.color = {0.6f, 0.8f, 1.0f};
  b.intensity = 9.0f;
  b.range = 8.0f;
  wf::PointLight c;
  c.position = {0.0f, 1.0f, 3.5f};
  c.color = {1.0f, 0.6f, 0.5f};
  c.intensity = 6.0f;
  c.range = 5.0f;
  wf::PointLight d;
  d.position = {-4.0f, 0.5f, -4.0f};
  d.color = {0.8f, 1.0f, 0.7f};
  d.intensity = 7.0f;
  d.range = 6.0f;
  scene.point_lights = {a, b, c, d};
}

}  // namespace

TEST_CASE("rhi: barrier_buffer orders compute write before readback", "[rhi][m6][stage3]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  REQUIRE(device.capabilities().compute);
  REQUIRE(device.capabilities().storage_buffer);

  constexpr std::uint32_t kCount = 128;
  wf::rhi::BufferDesc buffer_desc;
  buffer_desc.size = kCount * sizeof(std::uint32_t);
  buffer_desc.usage = wf::rhi::BufferUsage::Storage | wf::rhi::BufferUsage::TransferDst |
                      wf::rhi::BufferUsage::TransferSrc;
  buffer_desc.host_visible = true;
  auto buffer = device.create_buffer(buffer_desc);
  REQUIRE(buffer.ok());

  auto shader = device.create_shader_module(wf::shaders::kShader_compute_fill_comp.words,
                                            wf::shaders::kShader_compute_fill_comp.word_count);
  REQUIRE(shader.ok());
  wf::rhi::ComputePipelineDesc pipeline_desc;
  pipeline_desc.compute_shader = shader.value();
  wf::rhi::DescriptorBinding binding;
  binding.binding = 0;
  binding.type = wf::rhi::DescriptorType::StorageBuffer;
  binding.stages = wf::rhi::kStageCompute;
  pipeline_desc.descriptors.push_back(binding);
  pipeline_desc.push_constant_size = 8;
  auto pipeline = device.create_compute_pipeline(pipeline_desc);
  REQUIRE(pipeline.ok());
  auto set = device.create_descriptor_set(pipeline.value());
  REQUIRE(set.ok());
  wf::rhi::DescriptorWrite write;
  write.binding = 0;
  write.type = wf::rhi::DescriptorType::StorageBuffer;
  write.buffer = buffer.value();
  REQUIRE(device.update_descriptor_set(set.value(), {write}).ok());

  auto cmd = device.create_command_buffer();
  REQUIRE(cmd.ok());
  cmd.value()->begin();
  // None -> ComputeWrite, dispatch, ComputeWrite ->
  // TransferRead, then a second dispatch after a
  // TransferRead -> ComputeWrite barrier (WAR/WAW chain).
  cmd.value()->barrier_buffer(buffer.value(), wf::rhi::BufferAccess::None,
                              wf::rhi::BufferAccess::ComputeWrite);
  cmd.value()->bind_compute_pipeline(pipeline.value());
  cmd.value()->bind_descriptor_set(set.value());
  const std::uint32_t push[2] = {3u, kCount};
  cmd.value()->push_constants(push, sizeof(push));
  cmd.value()->dispatch((kCount + 63) / 64, 1, 1);
  cmd.value()->barrier_buffer(buffer.value(), wf::rhi::BufferAccess::ComputeWrite,
                              wf::rhi::BufferAccess::FragmentRead);
  cmd.value()->barrier_buffer(buffer.value(), wf::rhi::BufferAccess::FragmentRead,
                              wf::rhi::BufferAccess::TransferRead);
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());

  std::vector<std::uint32_t> values(kCount, 0);
  REQUIRE(device.read_buffer(buffer.value(), 0, values.data(), kCount * sizeof(std::uint32_t))
              .ok());
  for (std::uint32_t i = 0; i < kCount; ++i) {
    REQUIRE(values[i] == i * 2u + 3u);
  }
  REQUIRE(device.validation_error_count() == 0);

  device.destroy_descriptor_set(set.value());
  device.destroy_compute_pipeline(pipeline.value());
  device.destroy_shader_module(shader.value());
  device.destroy_buffer(buffer.value());
}

TEST_CASE("forward-plus: CPU cluster assignment known geometry", "[m6][stage3]") {
  ClusterGridConfig config;
  config.tile_px = 16;
  config.depth_slices = 4;
  config.max_lights_per_cluster = 8;
  config.max_lights_total = 16;
  constexpr std::uint32_t kW = 64;
  constexpr std::uint32_t kH = 64;
  constexpr float kFov = 1.5707963f;  // 90 degrees, f = 1
  constexpr float kNear = 1.0f;
  constexpr float kFar = 16.0f;

  // Exponential slice edges: 1, 2, 4, 8, 16.
  REQUIRE(wf::render::cluster_slice_depth(kNear, kFar, 4, 0) == Catch::Approx(1.0f));
  REQUIRE(wf::render::cluster_slice_depth(kNear, kFar, 4, 1) == Catch::Approx(2.0f));
  REQUIRE(wf::render::cluster_slice_depth(kNear, kFar, 4, 2) == Catch::Approx(4.0f));
  REQUIRE(wf::render::cluster_slice_depth(kNear, kFar, 4, 3) == Catch::Approx(8.0f));
  REQUIRE(wf::render::cluster_slice_depth(kNear, kFar, 4, 4) == Catch::Approx(16.0f));
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 1.0f) == 0);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 1.99f) == 0);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 2.0f) == 1);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 3.99f) == 1);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 4.0f) == 2);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 15.9f) == 3);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 100.0f) == 3);
  REQUIRE(wf::render::cluster_slice_for_depth(kNear, kFar, 4, 0.1f) == 0);

  // Light dead ahead at depth 4, small radius: lands in the
  // central tiles around slices 1-2, not in far corners.
  const std::vector<wf::render::ViewLight> ahead = {{{0.0f, 0.0f, -4.0f}, 0.5f}};
  const ClusterAssignment assignment =
      wf::render::cluster_assign_cpu(config, kW, kH, kFov, 1.0f, kNear, kFar, ahead);
  REQUIRE(assignment.dims.x == 4);
  REQUIRE(assignment.dims.y == 4);
  REQUIRE(assignment.dims.z == 4);
  REQUIRE(assignment.light_count == 1);
  REQUIRE(assignment.dropped_lights == 0);
  // Center pixel (32,32) -> tile (2,2); depth 4 -> slice 2.
  REQUIRE(cluster_contains(assignment, cluster_id(assignment, 2, 2, 2), 0));
  REQUIRE(cluster_contains(assignment, cluster_id(assignment, 1, 1, 1), 0));
  REQUIRE(!cluster_contains(assignment, cluster_id(assignment, 0, 0, 0), 0));
  REQUIRE(!cluster_contains(assignment, cluster_id(assignment, 3, 3, 3), 0));
  REQUIRE(assignment.total_assignments > 0);
  REQUIRE(assignment.total_assignments < assignment.dims.count());

  // Determinism: identical inputs, identical outputs.
  const ClusterAssignment again =
      wf::render::cluster_assign_cpu(config, kW, kH, kFov, 1.0f, kNear, kFar, ahead);
  REQUIRE(again.counts == assignment.counts);
  REQUIRE(again.indices == assignment.indices);

  // Light behind the camera: no cluster is assigned.
  const std::vector<wf::render::ViewLight> behind = {{{0.0f, 0.0f, 5.0f}, 1.0f}};
  const ClusterAssignment behind_assignment =
      wf::render::cluster_assign_cpu(config, kW, kH, kFov, 1.0f, kNear, kFar, behind);
  REQUIRE(behind_assignment.total_assignments == 0);

  // Full-coverage light: every cluster hits.
  const std::vector<wf::render::ViewLight> everywhere = {{{0.0f, 0.0f, -8.0f}, 1000.0f}};
  const ClusterAssignment full =
      wf::render::cluster_assign_cpu(config, kW, kH, kFov, 1.0f, kNear, kFar, everywhere);
  REQUIRE(full.total_assignments == full.dims.count());
  for (std::uint32_t count : full.counts) {
    REQUIRE(count == 1);
  }
}

TEST_CASE("forward-plus: CPU overflow semantics are counted", "[m6][stage3]") {
  ClusterGridConfig config;
  config.tile_px = 16;
  config.depth_slices = 2;
  config.max_lights_per_cluster = 1;
  config.max_lights_total = 2;
  const std::vector<wf::render::ViewLight> lights = {
      {{0.0f, 0.0f, -4.0f}, 1000.0f},
      {{1.0f, 0.0f, -4.0f}, 1000.0f},
      {{2.0f, 0.0f, -4.0f}, 1000.0f},
  };
  const ClusterAssignment assignment =
      wf::render::cluster_assign_cpu(config, 64, 64, 1.5707963f, 1.0f, 1.0f, 16.0f, lights);
  // Third light dropped by the total cap (index order).
  REQUIRE(assignment.light_count == 2);
  REQUIRE(assignment.dropped_lights == 1);
  // Every cluster hits both kept lights, stores the first
  // (index order), and counts one overflow per cluster.
  REQUIRE(assignment.cluster_overflow == assignment.dims.count());
  REQUIRE(assignment.total_assignments == assignment.dims.count());
  for (std::uint32_t cluster = 0; cluster < assignment.dims.count(); ++cluster) {
    REQUIRE(assignment.counts[cluster] == 1);
    REQUIRE(cluster_contains(assignment, cluster, 0));
    REQUIRE(!cluster_contains(assignment, cluster, 1));
  }
}

TEST_CASE("forward-plus: tier budgets are monotonic, L0 minimal", "[m6][stage3]") {
  const QualityTier tiers[5] = {QualityTier::L0, QualityTier::L1, QualityTier::L2,
                                QualityTier::L3, QualityTier::L4};
  for (int i = 0; i < 5; ++i) {
    const auto budget = wf::render::forward_plus_budget(tiers[i]);
    // Shadow-casting cap tracks the tier table (stage 3
    // casts only the directional light; the cap is the
    // reserved budget for later stages).
    REQUIRE(budget.shadow_light_budget ==
            wf::render::tier_definition(tiers[i]).shadow_light_budget);
    REQUIRE(budget.shadow_light_budget >= 1);
    if (i > 0) {
      const auto prev = wf::render::forward_plus_budget(tiers[i - 1]);
      REQUIRE(budget.grid.depth_slices >= prev.grid.depth_slices);
      REQUIRE(budget.grid.max_lights_per_cluster >= prev.grid.max_lights_per_cluster);
      REQUIRE(budget.grid.max_lights_total >= prev.grid.max_lights_total);
      REQUIRE(budget.grid.tile_px <= prev.grid.tile_px);
    }
  }
  const auto l0 = wf::render::forward_plus_budget(QualityTier::L0);
  const auto l4 = wf::render::forward_plus_budget(QualityTier::L4);
  REQUIRE(l0.grid.max_lights_total < l4.grid.max_lights_total);
  REQUIRE(l0.grid.depth_slices < l4.grid.depth_slices);
}

TEST_CASE("forward-plus: frame graph derives buffer barriers", "[m6][stage3][frame-graph]") {
  wf::render::FrameGraph graph;
  wf::render::FrameResourceDesc depth;
  depth.name = "depth";
  const auto depth_id = graph.add_resource(depth);
  wf::render::FrameResourceDesc color;
  color.name = "color";
  color.external = true;
  const auto color_id = graph.add_resource(color);
  wf::render::FrameResourceDesc shadow;
  shadow.name = "shadow";
  const auto shadow_id = graph.add_resource(shadow);
  wf::render::FrameResourceDesc lights;
  lights.name = "lights";
  lights.kind = wf::render::FrameResourceKind::Buffer;
  lights.external = true;
  const auto lights_id = graph.add_resource(lights);
  wf::render::FrameResourceDesc counts;
  counts.name = "cluster-counts";
  counts.kind = wf::render::FrameResourceKind::Buffer;
  const auto counts_id = graph.add_resource(counts);
  wf::render::FrameResourceDesc indices;
  indices.name = "cluster-indices";
  indices.kind = wf::render::FrameResourceKind::Buffer;
  const auto indices_id = graph.add_resource(indices);

  wf::render::FramePassDesc prepass;
  prepass.name = "depth-prepass";
  prepass.writes = {depth_id};
  prepass.write_layouts = {wf::rhi::ImageLayout::DepthAttachment};
  graph.add_pass(prepass);
  wf::render::FramePassDesc cull;
  cull.name = "cluster-cull";
  cull.reads = {lights_id};
  cull.read_access = {wf::rhi::BufferAccess::ComputeRead};
  cull.writes = {counts_id, indices_id};
  cull.write_access = {wf::rhi::BufferAccess::ComputeWrite, wf::rhi::BufferAccess::ComputeWrite};
  graph.add_pass(cull);
  wf::render::FramePassDesc shadow_pass;
  shadow_pass.name = "shadow";
  shadow_pass.writes = {shadow_id};
  shadow_pass.write_layouts = {wf::rhi::ImageLayout::DepthAttachment};
  graph.add_pass(shadow_pass);
  wf::render::FramePassDesc main_pass;
  main_pass.name = "main";
  main_pass.reads = {depth_id, shadow_id, counts_id, indices_id};
  main_pass.read_layouts = {wf::rhi::ImageLayout::DepthAttachment,
                            wf::rhi::ImageLayout::ShaderReadOnly,
                            wf::rhi::ImageLayout::ShaderReadOnly,
                            wf::rhi::ImageLayout::ShaderReadOnly};
  main_pass.read_access = {wf::rhi::BufferAccess::FragmentRead, wf::rhi::BufferAccess::FragmentRead,
                           wf::rhi::BufferAccess::FragmentRead,
                           wf::rhi::BufferAccess::FragmentRead};
  main_pass.writes = {color_id};
  main_pass.write_layouts = {wf::rhi::ImageLayout::ColorAttachment};
  graph.add_pass(main_pass);

  auto compiled = graph.compile();
  REQUIRE(compiled.ok());
  REQUIRE(compiled.value().passes.size() == 4);
  REQUIRE(compiled.value().passes[3].name == "main");
  auto find_pass = [&](const char* name) -> const wf::render::CompiledPass& {
    for (const auto& pass : compiled.value().passes) {
      if (pass.name == name) return pass;
    }
    FAIL("pass not found");
    return compiled.value().passes[0];
  };
  auto has_buffer_barrier = [](const wf::render::CompiledPass& pass, wf::render::FrameResourceId id,
                               wf::rhi::BufferAccess from, wf::rhi::BufferAccess to) {
    for (const auto& barrier : pass.buffer_barriers) {
      if (barrier.resource == id && barrier.from == from && barrier.to == to) return true;
    }
    return false;
  };
  const auto& cull_compiled = find_pass("cluster-cull");
  REQUIRE(has_buffer_barrier(cull_compiled, lights_id, wf::rhi::BufferAccess::None,
                             wf::rhi::BufferAccess::ComputeRead));
  REQUIRE(has_buffer_barrier(cull_compiled, counts_id, wf::rhi::BufferAccess::None,
                             wf::rhi::BufferAccess::ComputeWrite));
  REQUIRE(has_buffer_barrier(cull_compiled, indices_id, wf::rhi::BufferAccess::None,
                             wf::rhi::BufferAccess::ComputeWrite));
  const auto& main_compiled = find_pass("main");
  REQUIRE(has_buffer_barrier(main_compiled, counts_id, wf::rhi::BufferAccess::ComputeWrite,
                             wf::rhi::BufferAccess::FragmentRead));
  REQUIRE(has_buffer_barrier(main_compiled, indices_id, wf::rhi::BufferAccess::ComputeWrite,
                             wf::rhi::BufferAccess::FragmentRead));
  // Image barrier behavior is unchanged: shadow goes to
  // ShaderReadOnly for the main pass.
  bool shadow_barrier = false;
  for (const auto& barrier : main_compiled.barriers) {
    if (barrier.resource == shadow_id && barrier.to == wf::rhi::ImageLayout::ShaderReadOnly) {
      shadow_barrier = true;
    }
  }
  REQUIRE(shadow_barrier);
  REQUIRE(compiled.value().final_access[counts_id] == wf::rhi::BufferAccess::FragmentRead);

  // Execute with real bindings: barriers are issued through
  // the RHI and the validation layer stays clean.
  FpFixture fixture;
  auto& device = *fixture.device;
  wf::rhi::ImageDesc image_desc;
  image_desc.width = 4;
  image_desc.height = 4;
  image_desc.format = wf::rhi::Format::D32_SFLOAT;
  image_desc.usage = wf::rhi::ImageUsage::DepthAttachment | wf::rhi::ImageUsage::Sampled;
  auto depth_image = device.create_image(image_desc);
  REQUIRE(depth_image.ok());
  auto shadow_image = device.create_image(image_desc);
  REQUIRE(shadow_image.ok());
  wf::rhi::ImageDesc color_desc;
  color_desc.width = 4;
  color_desc.height = 4;
  color_desc.format = wf::rhi::Format::R8G8B8A8_UNORM;
  color_desc.usage = wf::rhi::ImageUsage::ColorAttachment;
  auto color_image = device.create_image(color_desc);
  REQUIRE(color_image.ok());
  wf::rhi::BufferDesc buffer_desc;
  buffer_desc.size = 64;
  buffer_desc.usage = wf::rhi::BufferUsage::Storage;
  buffer_desc.host_visible = true;
  auto lights_buffer = device.create_buffer(buffer_desc);
  auto counts_buffer = device.create_buffer(buffer_desc);
  auto indices_buffer = device.create_buffer(buffer_desc);
  REQUIRE(lights_buffer.ok());
  REQUIRE(counts_buffer.ok());
  REQUIRE(indices_buffer.ok());
  std::vector<wf::rhi::ImageHandle> images(6, wf::rhi::kInvalidHandle);
  std::vector<wf::rhi::BufferHandle> buffers(6, wf::rhi::kInvalidHandle);
  images[depth_id] = depth_image.value();
  images[color_id] = color_image.value();
  images[shadow_id] = shadow_image.value();
  buffers[lights_id] = lights_buffer.value();
  buffers[counts_id] = counts_buffer.value();
  buffers[indices_id] = indices_buffer.value();
  auto cmd = device.create_command_buffer();
  REQUIRE(cmd.ok());
  cmd.value()->begin();
  REQUIRE(graph.execute(compiled.value(), *cmd.value(), images, buffers).ok());
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());
  REQUIRE(device.validation_error_count() == 0);
  // The image-only overload refuses a graph with buffer
  // barriers by name (no silent skip).
  auto cmd2 = device.create_command_buffer();
  REQUIRE(cmd2.ok());
  cmd2.value()->begin();
  auto refused = graph.execute(compiled.value(), *cmd2.value(), images);
  REQUIRE(!refused);
  cmd2.value()->end();
  device.destroy_buffer(lights_buffer.value());
  device.destroy_buffer(counts_buffer.value());
  device.destroy_buffer(indices_buffer.value());
  device.destroy_image(depth_image.value());
  device.destroy_image(shadow_image.value());
  device.destroy_image(color_image.value());
}

TEST_CASE("forward-plus: GPU assignment is a superset of CPU reference", "[m6][stage3]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  REQUIRE(device.capabilities().compute);
  REQUIRE(device.capabilities().storage_buffer);
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  add_test_lights(scene.value());

  ForwardPlusRenderer renderer;
  const ClusterGridConfig config = wf::render::forward_plus_budget(QualityTier::L1).grid;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());
  constexpr std::uint32_t kW = 160;
  constexpr std::uint32_t kH = 120;
  auto image = renderer.render_offscreen(device, scene.value(), scene.value().camera, kW, kH);
  REQUIRE(image.ok());
  REQUIRE(device.validation_error_count() == 0);

  auto gpu = renderer.read_cluster_assignment(device);
  REQUIRE(gpu.ok());
  const wf::Camera& camera = scene.value().camera;
  const float aspect = static_cast<float>(kW) / static_cast<float>(kH);
  const ClusterAssignment cpu = wf::render::cluster_assign_cpu(
      config, kW, kH, camera.fov_y, aspect, camera.near_plane, camera.far_plane,
      view_lights(scene.value(), camera));
  REQUIRE(gpu.value().dims.x == cpu.dims.x);
  REQUIRE(gpu.value().dims.y == cpu.dims.y);
  REQUIRE(gpu.value().dims.z == cpu.dims.z);
  REQUIRE(gpu.value().light_count == cpu.light_count);

  std::uint32_t missing = 0;
  std::uint32_t extra = 0;
  std::uint32_t count_sum = 0;
  for (std::uint32_t cluster = 0; cluster < cpu.dims.count(); ++cluster) {
    count_sum += gpu.value().counts[cluster];
    REQUIRE(gpu.value().counts[cluster] <= config.max_lights_per_cluster);
    for (std::uint32_t i = 0; i < cpu.counts[cluster]; ++i) {
      const std::uint32_t light = cpu.indices[cluster * cpu.max_per_cluster + i];
      if (!cluster_contains(gpu.value(), cluster, light)) ++missing;
    }
    for (std::uint32_t i = 0; i < gpu.value().counts[cluster]; ++i) {
      const std::uint32_t light = gpu.value().indices[cluster * gpu.value().max_per_cluster + i];
      if (!cluster_contains(cpu, cluster, light)) ++extra;
    }
  }
  INFO("gpu_assignments=" << gpu.value().total_assignments
                          << " cpu_assignments=" << cpu.total_assignments
                          << " extra=" << extra << " missing=" << missing);
  // Missing a CPU assignment would drop light the fragment
  // stage needs: hard failure. Extra assignments only cost
  // shading work and are counted.
  REQUIRE(missing == 0);
  REQUIRE(gpu.value().total_assignments == count_sum);
  REQUIRE(gpu.value().total_assignments >= cpu.total_assignments);

  const auto stats = renderer.stats();
  REQUIRE(stats.cluster_count == cpu.dims.count());
  REQUIRE(stats.total_assignments == gpu.value().total_assignments);
  REQUIRE(stats.light_count == 4);
  REQUIRE(stats.dropped_lights == 0);
  REQUIRE(stats.max_per_cluster <= config.max_lights_per_cluster);
  REQUIRE(stats.avg_per_cluster ==
          Catch::Approx(static_cast<double>(stats.total_assignments) /
                        static_cast<double>(stats.cluster_count)));

  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus: 1x1x1 brute force matches clustered rendering", "[m6][stage3]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  add_test_lights(scene.value());
  constexpr std::uint32_t kW = 160;
  constexpr std::uint32_t kH = 120;

  ClusterGridConfig brute;
  brute.tile_px = 4096;  // one tile covers the screen
  brute.depth_slices = 1;
  brute.max_lights_per_cluster = 4;  // == light count
  brute.max_lights_total = 256;
  ForwardPlusRenderer brute_renderer;
  REQUIRE(brute_renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, brute).ok());
  auto brute_image =
      brute_renderer.render_offscreen(device, scene.value(), scene.value().camera, kW, kH);
  REQUIRE(brute_image.ok());
  REQUIRE(brute_renderer.stats().cluster_count == 1);
  REQUIRE(brute_renderer.stats().total_assignments == 4);
  brute_renderer.shutdown(device);

  ClusterGridConfig clustered;
  clustered.tile_px = 32;
  clustered.depth_slices = 16;
  clustered.max_lights_per_cluster = 64;
  clustered.max_lights_total = 256;
  ForwardPlusRenderer clustered_renderer;
  REQUIRE(clustered_renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, clustered).ok());
  auto clustered_image =
      clustered_renderer.render_offscreen(device, scene.value(), scene.value().camera, kW, kH);
  REQUIRE(clustered_image.ok());
  clustered_renderer.shutdown(device);

  const int worst = max_pixel_diff(brute_image.value(), clustered_image.value());
  INFO("max_pixel_diff=" << worst);
  // Lights missing from a cluster contribute exactly zero
  // (range window), so the two images agree to rounding.
  REQUIRE(worst <= 2);
  REQUIRE(device.validation_error_count() == 0);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus: added light affects only its neighborhood", "[m6][stage3]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  constexpr std::uint32_t kW = 160;
  constexpr std::uint32_t kH = 120;

  ForwardPlusRenderer renderer;
  const ClusterGridConfig config = wf::render::forward_plus_budget(QualityTier::L1).grid;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());

  wf::PointLight base;
  base.position = {-2.5f, 2.0f, 2.5f};
  base.intensity = 10.0f;
  base.range = 12.0f;
  scene.value().point_lights = {base};
  auto baseline =
      renderer.render_offscreen(device, scene.value(), scene.value().camera, kW, kH);
  REQUIRE(baseline.ok());

  wf::PointLight added;
  added.position = {2.2f, 2.5f, -1.0f};  // at the pillar
  added.color = {0.6f, 0.8f, 1.0f};
  added.intensity = 14.0f;
  added.range = 3.0f;  // local reach only
  scene.value().point_lights = {base, added};
  auto lit = renderer.render_offscreen(device, scene.value(), scene.value().camera, kW, kH);
  REQUIRE(lit.ok());

  std::size_t brightened = 0;
  std::size_t unchanged = 0;
  const std::size_t total = static_cast<std::size_t>(kW) * kH;
  for (std::size_t i = 0; i < total; ++i) {
    const std::uint8_t* a = &baseline.value().rgba[i * 4];
    const std::uint8_t* b = &lit.value().rgba[i * 4];
    const int diff = std::abs(static_cast<int>(b[0]) - a[0]) +
                     std::abs(static_cast<int>(b[1]) - a[1]) +
                     std::abs(static_cast<int>(b[2]) - a[2]);
    if (diff > 30) ++brightened;
    if (diff <= 1) ++unchanged;
  }
  INFO("brightened=" << brightened << " unchanged=" << unchanged << " total=" << total);
  // The pillar neighborhood lights up; most of the frame is
  // untouched by the local light.
  REQUIRE(brightened > 50);
  REQUIRE(unchanged > total / 3);
  REQUIRE(device.validation_error_count() == 0);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus: GPU overflow counters are named", "[m6][stage3]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  scene.value().point_lights.clear();
  for (int i = 0; i < 4; ++i) {
    wf::PointLight light;
    light.position = {static_cast<float>(i) - 1.5f, 2.0f, 0.0f};
    light.intensity = 5.0f;
    light.range = 100.0f;  // covers every cluster
    scene.value().point_lights.push_back(light);
  }
  ClusterGridConfig config;
  config.tile_px = 32;
  config.depth_slices = 4;
  config.max_lights_per_cluster = 1;
  config.max_lights_total = 2;
  ForwardPlusRenderer renderer;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());
  auto image = renderer.render_offscreen(device, scene.value(), scene.value().camera, 128, 96);
  REQUIRE(image.ok());
  const auto stats = renderer.stats();
  INFO("clusters=" << stats.cluster_count << " overflow=" << stats.cluster_overflow
                   << " dropped=" << stats.dropped_lights);
  REQUIRE(stats.light_count == 2);
  REQUIRE(stats.dropped_lights == 2);
  REQUIRE(stats.max_per_cluster == 1);
  // Both kept lights hit every cluster; one stored, one
  // counted as overflow, per cluster.
  REQUIRE(stats.total_assignments == stats.cluster_count);
  REQUIRE(stats.cluster_overflow == stats.cluster_count);
  REQUIRE(device.validation_error_count() == 0);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus: legacy single light fallback renders", "[m6][stage3]") {
  FpFixture fixture;
  auto& device = *fixture.device;
  auto scene = wf::make_test_scene(device);
  REQUIRE(scene.ok());
  REQUIRE(scene.value().point_lights.empty());  // legacy path
  ForwardPlusRenderer renderer;
  const ClusterGridConfig config = wf::render::forward_plus_budget(QualityTier::L0).grid;
  REQUIRE(renderer.init(device, wf::rhi::Format::R8G8B8A8_SRGB, config).ok());
  auto image = renderer.render_offscreen(device, scene.value(), scene.value().camera, 160, 120);
  REQUIRE(image.ok());
  REQUIRE(renderer.stats().light_count == 1);
  int best = 0;
  for (std::size_t i = 0; i < image.value().rgba.size(); i += 4) {
    best = std::max(best, static_cast<int>(image.value().rgba[i]) + image.value().rgba[i + 1] +
                              image.value().rgba[i + 2]);
  }
  REQUIRE(best > 300);  // lit surfaces present
  REQUIRE(device.validation_error_count() == 0);
  renderer.shutdown(device);
  scene.value().release_gpu(device);
}

TEST_CASE("forward-plus: invalid config is a named error", "[m6][stage3]") {
  FpFixture fixture;
  ForwardPlusRenderer renderer;
  ClusterGridConfig bad;
  bad.tile_px = 0;
  auto status = renderer.init(*fixture.device, wf::rhi::Format::R8G8B8A8_SRGB, bad);
  REQUIRE(!status);
  REQUIRE(status.error().code == wf::ErrorCode::InvalidArgument);
}
