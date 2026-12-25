// WEFTFORGE M6 stage 1 (P0) tests: asset foundation public
// contracts, frame graph orchestration, RHI compute/storage/
// indirect capability surface on the available device
// (lavapipe functional verification; GPU performance remains
// NOT VERIFIED per the M6 honesty boundary).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cstring>
#include <vector>

#include "weftforge/assets/asset_foundation.h"
#include "weftforge/render/frame_graph.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/shaders_embedded.h"

using namespace wf::assets;
using wf::ErrorCode;

namespace {

AssetMetadata meta(const std::string& license = "MIT") {
  AssetMetadata m;
  m.source_path = "test/source.bin";
  m.license_id = license;
  m.budget_bytes = 100;
  return m;
}

std::vector<std::uint8_t> bytes_of(const std::string& s) {
  return std::vector<std::uint8_t>(s.begin(), s.end());
}

}  // namespace

TEST_CASE("assets: identity is content-addressed and kind-scoped", "[assets]") {
  const auto a = make_asset_id(AssetKind::Texture, "abc", 3, 1);
  const auto b = make_asset_id(AssetKind::Texture, "abc", 3, 1);
  const auto c = make_asset_id(AssetKind::Mesh, "abc", 3, 1);
  const auto d = make_asset_id(AssetKind::Texture, "abd", 3, 1);
  REQUIRE(a == b);
  REQUIRE(a != c);
  REQUIRE(a != d);
  REQUIRE(a.hex().size() == 64);
}

TEST_CASE("assets: validation gate names every rejection", "[assets]") {
  AssetRegistry registry;
  REQUIRE(registry.register_license("MIT", LicenseTerms{true, true, true}).ok());
  REQUIRE(registry.register_license("Proprietary", LicenseTerms{false, false, false}).ok());

  SECTION("unknown license rejected") {
    auto staged = registry.stage(AssetKind::Texture, "x", 1, 1, meta("Nope"));
    auto status = registry.validate_and_register(staged);
    REQUIRE(!status);
    REQUIRE(status.error().code == ErrorCode::InvalidArgument);
    REQUIRE(!registry.contains(staged.id));
  }
  SECTION("AI-generated without mark rejected") {
    AssetMetadata m = meta();
    m.generation = GenerationMethod::AiGenerated;
    m.ai_generated = false;
    auto staged = registry.stage(AssetKind::Texture, "x", 1, 1, m);
    REQUIRE(!registry.validate_and_register(staged));
  }
  SECTION("unresolved dependency rejected") {
    AssetMetadata m = meta();
    m.dependencies.push_back(make_asset_id(AssetKind::Texture, "missing", 7, 1));
    auto staged = registry.stage(AssetKind::Material, "x", 1, 1, m);
    REQUIRE(!registry.validate_and_register(staged));
  }
  SECTION("budget cap enforced") {
    registry.set_budget_cap(150);
    auto first = registry.stage(AssetKind::Texture, "a", 1, 1, meta());
    REQUIRE(registry.validate_and_register(first).ok());
    auto second = registry.stage(AssetKind::Texture, "b", 1, 1, meta());
    auto status = registry.validate_and_register(second);
    REQUIRE(!status);
    REQUIRE(status.error().code == ErrorCode::AllocationFailed);
    REQUIRE(registry.budget_used() == 100);
  }
  SECTION("idempotent re-registration, conflicting metadata rejected") {
    auto staged = registry.stage(AssetKind::Texture, "a", 1, 1, meta());
    REQUIRE(registry.validate_and_register(staged).ok());
    REQUIRE(registry.validate_and_register(staged).ok());
    AssetMetadata other = meta();
    other.source_path = "elsewhere";
    auto conflict = registry.stage(AssetKind::Texture, "a", 1, 1, other);
    REQUIRE(!registry.validate_and_register(conflict));
  }
}

TEST_CASE("assets: dependency order, recook set, commercial exclusions", "[assets]") {
  AssetRegistry registry;
  REQUIRE(registry.register_license("MIT", LicenseTerms{true, true, true}).ok());
  REQUIRE(registry.register_license("Proprietary", LicenseTerms{false, false, false}).ok());

  auto tex = registry.stage(AssetKind::Texture, "tex", 3, 1, meta());
  REQUIRE(registry.validate_and_register(tex).ok());
  AssetMetadata mat_meta = meta("Proprietary");
  mat_meta.dependencies.push_back(tex.id);
  auto mat = registry.stage(AssetKind::Material, "mat", 3, 1, mat_meta);
  REQUIRE(registry.validate_and_register(mat).ok());
  AssetMetadata mesh_meta = meta();
  mesh_meta.dependencies.push_back(mat.id);
  mesh_meta.ai_generated = true;
  mesh_meta.generation = GenerationMethod::AiGenerated;
  mesh_meta.commercial_isolation = true;
  auto mesh = registry.stage(AssetKind::Mesh, "mesh", 4, 1, mesh_meta);
  REQUIRE(registry.validate_and_register(mesh).ok());

  auto order = registry.cook_order();
  REQUIRE(order.ok());
  REQUIRE(order.value().size() == 3);
  REQUIRE(order.value()[0] == tex.id);
  REQUIRE(order.value()[1] == mat.id);
  REQUIRE(order.value()[2] == mesh.id);
  // Deterministic: repeated queries are identical.
  REQUIRE(registry.cook_order().value() == order.value());

  auto recook = registry.recook_set(tex.id);
  REQUIRE(recook.ok());
  REQUIRE(recook.value().size() == 3);
  REQUIRE(recook.value()[0] == tex.id);
  auto recook_leaf = registry.recook_set(mesh.id);
  REQUIRE(recook_leaf.value().size() == 1);

  // Proprietary material (no commercial use) + isolated mesh
  // are excluded; the MIT texture is not.
  const auto exclusions = registry.commercial_exclusions();
  REQUIRE(exclusions.size() == 2);
  REQUIRE(std::find(exclusions.begin(), exclusions.end(), mat.id) != exclusions.end());
  REQUIRE(std::find(exclusions.begin(), exclusions.end(), mesh.id) != exclusions.end());
}

TEST_CASE("assets: migration chain applies steps atomically", "[assets]") {
  MigrationChain chain;
  REQUIRE(chain.add_step(1, [](const std::vector<std::uint8_t>& in) {
            auto out = in;
            out.push_back(0x02);
            return wf::Result<std::vector<std::uint8_t>>(out);
          }).ok());
  REQUIRE(chain.add_step(2, [](const std::vector<std::uint8_t>& in) {
            auto out = in;
            out.push_back(0x03);
            return wf::Result<std::vector<std::uint8_t>>(out);
          }).ok());
  REQUIRE(!chain.add_step(1, [](const std::vector<std::uint8_t>& in) {
            return wf::Result<std::vector<std::uint8_t>>(in);
          }));
  auto migrated = chain.migrate(bytes_of("v"), 1, 3);
  REQUIRE(migrated.ok());
  REQUIRE(migrated.value() == std::vector<std::uint8_t>{'v', 0x02, 0x03});
  REQUIRE(chain.migrate(bytes_of("v"), 3, 3).value() == bytes_of("v"));
  auto missing = chain.migrate(bytes_of("v"), 3, 5);
  REQUIRE(!missing);
  REQUIRE(missing.error().code == ErrorCode::Unavailable);
  REQUIRE(!chain.migrate(bytes_of("v"), 3, 1));
}

TEST_CASE("frame-graph: deterministic order and barrier derivation", "[render][frame-graph]") {
  wf::render::FrameGraph graph;
  wf::render::FrameResourceDesc color;
  color.name = "color";
  color.external = true;
  const auto color_id = graph.add_resource(color);
  wf::render::FrameResourceDesc depth;
  depth.name = "depth";
  const auto depth_id = graph.add_resource(depth);
  wf::render::FrameResourceDesc light_data;
  light_data.name = "light-data";
  light_data.kind = wf::render::FrameResourceKind::Buffer;
  const auto light_id = graph.add_resource(light_data);

  std::vector<std::string> executed;
  wf::render::FramePassDesc lighting;
  lighting.name = "lighting";
  lighting.reads = {depth_id, light_id};
  lighting.writes = {color_id};
  lighting.write_layouts = {wf::rhi::ImageLayout::ColorAttachment};
  lighting.execute = [&](wf::rhi::CommandBuffer&) { executed.push_back("lighting"); };
  graph.add_pass(lighting);

  wf::render::FramePassDesc depth_pass;
  depth_pass.name = "depth";
  depth_pass.writes = {depth_id};
  depth_pass.write_layouts = {wf::rhi::ImageLayout::DepthAttachment};
  depth_pass.execute = [&](wf::rhi::CommandBuffer&) { executed.push_back("depth"); };
  graph.add_pass(depth_pass);

  wf::render::FramePassDesc light_pass;
  light_pass.name = "light-cull";
  light_pass.writes = {light_id};
  light_pass.execute = [&](wf::rhi::CommandBuffer&) { executed.push_back("light-cull"); };
  graph.add_pass(light_pass);

  auto compiled = graph.compile();
  REQUIRE(compiled.ok());
  REQUIRE(compiled.value().passes.size() == 3);
  // lighting depends on depth + light-cull, so it runs last
  // despite being declared first.
  REQUIRE(compiled.value().passes[2].name == "lighting");
  // depth pass barriers Undefined -> DepthAttachment; lighting
  // barriers depth DepthAttachment -> ShaderReadOnly and color
  // Undefined -> ColorAttachment.
  REQUIRE(compiled.value().passes[0].barriers.size() +
              compiled.value().passes[1].barriers.size() >=
          1);
  const auto& lighting_compiled = compiled.value().passes[2];
  REQUIRE(lighting_compiled.barriers.size() == 2);
  REQUIRE(compiled.value().final_layouts[color_id] ==
          wf::rhi::ImageLayout::ColorAttachment);
  REQUIRE(compiled.value().final_layouts[depth_id] ==
          wf::rhi::ImageLayout::ShaderReadOnly);
  // Compile is deterministic.
  auto again = graph.compile();
  REQUIRE(again.ok());
  for (std::size_t i = 0; i < 3; ++i) {
    REQUIRE(again.value().passes[i].name == compiled.value().passes[i].name);
    REQUIRE(again.value().passes[i].barriers.size() ==
            compiled.value().passes[i].barriers.size());
  }
}

TEST_CASE("frame-graph: cycles and undeclared access are named errors",
          "[render][frame-graph]") {
  wf::render::FrameGraph graph;
  wf::render::FrameResourceDesc a;
  a.name = "a";
  const auto a_id = graph.add_resource(a);
  wf::render::FrameResourceDesc b;
  b.name = "b";
  const auto b_id = graph.add_resource(b);
  wf::render::FramePassDesc p1;
  p1.name = "p1";
  p1.reads = {b_id};
  p1.writes = {a_id};
  graph.add_pass(p1);
  wf::render::FramePassDesc p2;
  p2.name = "p2";
  p2.reads = {a_id};
  p2.writes = {b_id};
  graph.add_pass(p2);
  auto compiled = graph.compile();
  REQUIRE(!compiled);
  REQUIRE(compiled.error().message.find("cycle") != std::string::npos);

  wf::render::FrameGraph orphan;
  wf::render::FrameResourceDesc c;
  c.name = "c";
  const auto c_id = orphan.add_resource(c);
  wf::render::FramePassDesc reader;
  reader.name = "reader";
  reader.reads = {c_id};
  orphan.add_pass(reader);
  REQUIRE(!orphan.compile());
}

TEST_CASE("rhi: M6 P0 capabilities and compute dispatch", "[rhi][m6]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  const wf::rhi::DeviceCapabilities& caps = device.capabilities();
  INFO("device=" << device.info().name << " software=" << device.info().software_device
                 << " compute=" << caps.compute << " storage_image=" << caps.storage_image
                 << " indirect=" << caps.indirect_draw
                 << " multi_indirect=" << caps.multi_draw_indirect
                 << " rt=" << caps.ray_tracing
                 << " subgroup=" << caps.subgroup_size);
  REQUIRE(caps.compute);
  REQUIRE(caps.storage_buffer);
  REQUIRE(caps.indirect_draw);
  REQUIRE(caps.max_compute_workgroup_invocations > 0);

  // Storage buffer filled by a compute dispatch, read back.
  constexpr std::uint32_t kCount = 256;
  wf::rhi::BufferDesc buffer_desc;
  buffer_desc.size = kCount * sizeof(std::uint32_t);
  buffer_desc.usage = wf::rhi::BufferUsage::Storage | wf::rhi::BufferUsage::TransferDst;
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
  cmd.value()->bind_compute_pipeline(pipeline.value());
  cmd.value()->bind_descriptor_set(set.value());
  const std::uint32_t push[2] = {7u, kCount};
  cmd.value()->push_constants(push, sizeof(push));
  cmd.value()->dispatch((kCount + 63) / 64, 1, 1);
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());

  std::vector<std::uint32_t> values(kCount, 0);
  REQUIRE(device.read_buffer(buffer.value(), 0, values.data(),
                             kCount * sizeof(std::uint32_t))
              .ok());
  for (std::uint32_t i = 0; i < kCount; ++i) {
    REQUIRE(values[i] == i * 2u + 7u);
  }
  REQUIRE(device.validation_error_count() == 0);

  device.destroy_descriptor_set(set.value());
  device.destroy_compute_pipeline(pipeline.value());
  device.destroy_shader_module(shader.value());
  device.destroy_buffer(buffer.value());
}

TEST_CASE("rhi: indirect draw renders through argument buffer", "[rhi][m6]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  REQUIRE(device.capabilities().indirect_draw);

  constexpr std::uint32_t kWidth = 32;
  constexpr std::uint32_t kHeight = 32;
  wf::rhi::ImageDesc color_desc;
  color_desc.width = kWidth;
  color_desc.height = kHeight;
  color_desc.format = wf::rhi::Format::R8G8B8A8_UNORM;
  color_desc.usage = wf::rhi::ImageUsage::ColorAttachment |
                     wf::rhi::ImageUsage::TransferSrc;
  auto color = device.create_image(color_desc);
  REQUIRE(color.ok());
  wf::rhi::ImageDesc depth_desc;
  depth_desc.width = kWidth;
  depth_desc.height = kHeight;
  depth_desc.format = wf::rhi::Format::D32_SFLOAT;
  depth_desc.usage = wf::rhi::ImageUsage::DepthAttachment;
  auto depth = device.create_image(depth_desc);
  REQUIRE(depth.ok());

  struct Vertex {
    float position[3];
    float color[3];
  };
  const Vertex vertices[3] = {
      {{-1.0f, -1.0f, 0.5f}, {1.0f, 0.0f, 0.0f}},
      {{3.0f, -1.0f, 0.5f}, {1.0f, 0.0f, 0.0f}},
      {{-1.0f, 3.0f, 0.5f}, {1.0f, 0.0f, 0.0f}},
  };
  wf::rhi::BufferDesc vertex_desc;
  vertex_desc.size = sizeof(vertices);
  vertex_desc.usage = wf::rhi::BufferUsage::Vertex;
  vertex_desc.host_visible = true;
  auto vertex_buffer = device.create_buffer(vertex_desc, vertices);
  REQUIRE(vertex_buffer.ok());

  // VkDrawIndirectCommand {vertexCount, instanceCount,
  // firstVertex, firstInstance}
  const std::uint32_t indirect_args[4] = {3u, 1u, 0u, 0u};
  wf::rhi::BufferDesc indirect_desc;
  indirect_desc.size = sizeof(indirect_args);
  indirect_desc.usage = wf::rhi::BufferUsage::Indirect;
  indirect_desc.host_visible = true;
  auto indirect_buffer = device.create_buffer(indirect_desc, indirect_args);
  REQUIRE(indirect_buffer.ok());

  auto vs = device.create_shader_module(wf::shaders::kShader_triangle_vert.words,
                                        wf::shaders::kShader_triangle_vert.word_count);
  auto fs = device.create_shader_module(wf::shaders::kShader_triangle_frag.words,
                                        wf::shaders::kShader_triangle_frag.word_count);
  REQUIRE(vs.ok());
  REQUIRE(fs.ok());
  wf::rhi::PipelineDesc pipeline_desc;
  pipeline_desc.vertex_shader = vs.value();
  pipeline_desc.fragment_shader = fs.value();
  wf::rhi::VertexBinding vertex_binding;
  vertex_binding.stride = sizeof(Vertex);
  vertex_binding.attributes = {
      {0, wf::rhi::Format::R32G32B32_SFLOAT, 0},
      {1, wf::rhi::Format::R32G32B32_SFLOAT, 12},
  };
  pipeline_desc.vertex_bindings.push_back(vertex_binding);
  pipeline_desc.color_format = wf::rhi::Format::R8G8B8A8_UNORM;
  pipeline_desc.cull_mode = wf::rhi::CullMode::None;
  auto pipeline = device.create_pipeline(pipeline_desc);
  REQUIRE(pipeline.ok());

  wf::rhi::BufferDesc readback_desc;
  readback_desc.size = kWidth * kHeight * 4;
  readback_desc.usage = wf::rhi::BufferUsage::TransferDst;
  readback_desc.host_visible = true;
  auto readback = device.create_buffer(readback_desc);
  REQUIRE(readback.ok());

  auto cmd = device.create_command_buffer();
  REQUIRE(cmd.ok());
  const float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
  cmd.value()->begin();
  cmd.value()->barrier_image(color.value(), wf::rhi::ImageLayout::Undefined,
                             wf::rhi::ImageLayout::ColorAttachment);
  cmd.value()->barrier_image(depth.value(), wf::rhi::ImageLayout::Undefined,
                             wf::rhi::ImageLayout::DepthAttachment);
  cmd.value()->begin_rendering(color.value(), depth.value(), clear, 1.0f);
  cmd.value()->set_viewport(0.0f, 0.0f, static_cast<float>(kWidth),
                            static_cast<float>(kHeight));
  cmd.value()->set_scissor(0, 0, kWidth, kHeight);
  cmd.value()->bind_pipeline(pipeline.value());
  cmd.value()->bind_vertex_buffer(vertex_buffer.value());
  cmd.value()->draw_indirect(indirect_buffer.value(), 0, 1, sizeof(indirect_args));
  cmd.value()->end_rendering();
  cmd.value()->barrier_image(color.value(), wf::rhi::ImageLayout::ColorAttachment,
                             wf::rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(color.value(), readback.value(), kWidth, kHeight);
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());

  std::vector<std::uint8_t> pixels(kWidth * kHeight * 4, 0);
  REQUIRE(device.read_buffer(readback.value(), 0, pixels.data(), pixels.size()).ok());
  const std::size_t center = (16 * kWidth + 16) * 4;
  REQUIRE(pixels[center] > 200);      // red channel lit
  REQUIRE(pixels[center + 1] < 60);   // green dark
  REQUIRE(device.validation_error_count() == 0);

  device.destroy_buffer(readback.value());
  device.destroy_pipeline(pipeline.value());
  device.destroy_shader_module(vs.value());
  device.destroy_shader_module(fs.value());
  device.destroy_buffer(indirect_buffer.value());
  device.destroy_buffer(vertex_buffer.value());
  device.destroy_image(depth.value());
  device.destroy_image(color.value());
}
