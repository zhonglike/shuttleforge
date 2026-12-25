#include <cmath>

#include "catch_amalgamated.hpp"
#include "weftforge/assets/gltf_loader.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"

namespace {

double coverage_ratio(const wf::RenderedImage& image) {
  const std::uint8_t* clear = image.pixel(1, 1);
  std::size_t covered = 0;
  const std::size_t total = static_cast<std::size_t>(image.width) * image.height;
  for (std::size_t i = 0; i < total; ++i) {
    const std::uint8_t* p = &image.rgba[i * 4];
    const int diff = std::abs(static_cast<int>(p[0]) - clear[0]) +
                     std::abs(static_cast<int>(p[1]) - clear[1]) +
                     std::abs(static_cast<int>(p[2]) - clear[2]);
    if (diff > 24) {
      covered += 1;
    }
  }
  return static_cast<double>(covered) / static_cast<double>(total);
}

double mean_difference(const wf::RenderedImage& a, const wf::RenderedImage& b) {
  double sum = 0.0;
  for (std::size_t i = 0; i < a.rgba.size(); ++i) {
    sum += std::abs(static_cast<int>(a.rgba[i]) - static_cast<int>(b.rgba[i]));
  }
  return sum / static_cast<double>(a.rgba.size());
}

std::string helmet_path() {
  return std::string(WF_SOURCE_DIR) + "/assets/models/DamagedHelmet.glb";
}

}  // namespace

TEST_CASE("glTF loader imports the DamagedHelmet model", "[integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device = wf::rhi::Device::create(desc);
  REQUIRE(device.ok());

  auto loaded = wf::load_gltf(*device.value(), helmet_path());
  REQUIRE(loaded.ok());
  const auto& report = loaded.value().report;
  INFO("meshes=" << report.mesh_count << " triangles=" << report.triangle_count
                 << " textures=" << report.texture_count);
  REQUIRE(report.mesh_count >= 1);
  REQUIRE(report.triangle_count > 1000);
  REQUIRE(report.vertex_count > 1000);
  REQUIRE(report.texture_count >= 3);
  REQUIRE(report.material_count >= 1);
  REQUIRE(report.node_count >= 1);
  REQUIRE(!loaded.value().scene.meshes.empty());
  REQUIRE(loaded.value().scene.meshes[0].index_count > 0);
  REQUIRE(!loaded.value().scene.collect_draws().empty());
  REQUIRE(device.value()->validation_error_count() == 0);
  loaded.value().scene.release_gpu(*device.value());
}

TEST_CASE("glTF model renders with PBR coverage and orbit response", "[integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device = wf::rhi::Device::create(desc);
  REQUIRE(device.ok());
  wf::Renderer renderer;
  REQUIRE(renderer.init(*device.value(), wf::rhi::Format::R8G8B8A8_SRGB).ok());

  auto loaded = wf::load_gltf(*device.value(), helmet_path());
  REQUIRE(loaded.ok());
  wf::Scene& scene = loaded.value().scene;
  auto first = renderer.render_offscreen(*device.value(), scene, scene.camera, 320, 240);
  REQUIRE(first.ok());
  const double coverage = coverage_ratio(first.value());
  INFO("helmet coverage=" << coverage);
  REQUIRE(coverage > 0.08);
  REQUIRE(coverage < 0.95);

  wf::Camera orbited = scene.camera;
  orbited.yaw += 1.5f;
  auto second = renderer.render_offscreen(*device.value(), scene, orbited, 320, 240);
  REQUIRE(second.ok());
  REQUIRE(mean_difference(first.value(), second.value()) > 2.0);
  REQUIRE(device.value()->validation_error_count() == 0);

  scene.release_gpu(*device.value());
  renderer.shutdown(*device.value());
}

TEST_CASE("glTF loader reports missing and corrupt files", "[fault]") {
  wf::rhi::DeviceDesc desc;
  auto device = wf::rhi::Device::create(desc);
  REQUIRE(device.ok());

  auto missing = wf::load_gltf(*device.value(), "/nonexistent/model.glb");
  REQUIRE(!missing.ok());

  auto dir = wf::fs::make_temp_directory("wf_gltf_fault");
  REQUIRE(dir.ok());
  const std::string corrupt_path = dir.value() + "/corrupt.glb";
  REQUIRE(wf::fs::write_text_file_atomic(corrupt_path, "this is not a gltf file").ok());
  auto corrupt = wf::load_gltf(*device.value(), corrupt_path);
  REQUIRE(!corrupt.ok());
  REQUIRE(corrupt.error().code == wf::ErrorCode::ParseError);
}
