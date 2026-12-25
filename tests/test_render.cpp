#include <cmath>

#include "catch_amalgamated.hpp"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace {

struct RenderFixture {
  std::unique_ptr<wf::rhi::Device> device;
  wf::Renderer renderer;
  RenderFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    REQUIRE(renderer.init(*device, wf::rhi::Format::R8G8B8A8_SRGB).ok());
  }
  ~RenderFixture() { renderer.shutdown(*device); }
};

// Fraction of pixels that differ from the corner (clear) color.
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
  REQUIRE(a.rgba.size() == b.rgba.size());
  double sum = 0.0;
  for (std::size_t i = 0; i < a.rgba.size(); ++i) {
    sum += std::abs(static_cast<int>(a.rgba[i]) - static_cast<int>(b.rgba[i]));
  }
  return sum / static_cast<double>(a.rgba.size());
}

int max_brightness(const wf::RenderedImage& image) {
  int best = 0;
  for (std::size_t i = 0; i < image.rgba.size(); i += 4) {
    best = std::max(best, static_cast<int>(image.rgba[i]) + image.rgba[i + 1] + image.rgba[i + 2]);
  }
  return best;
}

}  // namespace

TEST_CASE("renderer draws the test scene with real coverage", "[integration]") {
  RenderFixture fixture;
  auto scene = wf::make_test_scene(*fixture.device);
  REQUIRE(scene.ok());
  auto image = fixture.renderer.render_offscreen(*fixture.device, scene.value(), scene.value().camera,
                                                 320, 240);
  REQUIRE(image.ok());
  const double coverage = coverage_ratio(image.value());
  INFO("coverage=" << coverage);
  REQUIRE(coverage > 0.05);
  REQUIRE(coverage < 0.98);
  // Lit surfaces must be bright: catches inverted culling / broken lighting.
  REQUIRE(max_brightness(image.value()) > 300);
  REQUIRE(fixture.device->validation_error_count() == 0);
  scene.value().release_gpu(*fixture.device);
}

TEST_CASE("camera orbit changes the rendered image", "[integration]") {
  RenderFixture fixture;
  auto scene = wf::make_test_scene(*fixture.device);
  REQUIRE(scene.ok());
  auto first = fixture.renderer.render_offscreen(*fixture.device, scene.value(), scene.value().camera,
                                                 320, 240);
  REQUIRE(first.ok());
  wf::Camera orbited = scene.value().camera;
  orbited.yaw += 1.2f;
  orbited.pitch += 0.2f;
  auto second = fixture.renderer.render_offscreen(*fixture.device, scene.value(), orbited, 320, 240);
  REQUIRE(second.ok());
  REQUIRE(mean_difference(first.value(), second.value()) > 2.0);
  scene.value().release_gpu(*fixture.device);
}

TEST_CASE("PBR metallic factor reaches the pipeline", "[integration]") {
  RenderFixture fixture;
  auto scene = wf::make_test_scene(*fixture.device);
  REQUIRE(scene.ok());
  auto dielectric = fixture.renderer.render_offscreen(*fixture.device, scene.value(),
                                                      scene.value().camera, 320, 240);
  REQUIRE(dielectric.ok());
  scene.value().materials[1].metallic_factor = 1.0f;
  scene.value().materials[1].roughness_factor = 0.15f;
  auto metallic = fixture.renderer.render_offscreen(*fixture.device, scene.value(),
                                                    scene.value().camera, 320, 240);
  REQUIRE(metallic.ok());
  REQUIRE(mean_difference(dielectric.value(), metallic.value()) > 0.5);
  scene.value().release_gpu(*fixture.device);
}

TEST_CASE("directional light direction moves shadows", "[integration]") {
  RenderFixture fixture;
  auto scene = wf::make_test_scene(*fixture.device);
  REQUIRE(scene.ok());
  auto first = fixture.renderer.render_offscreen(*fixture.device, scene.value(), scene.value().camera,
                                                 320, 240);
  REQUIRE(first.ok());
  scene.value().directional_light.direction_to_light = wf::Vec3{-0.5f, 0.8f, -0.3f}.normalized();
  auto second = fixture.renderer.render_offscreen(*fixture.device, scene.value(), scene.value().camera,
                                                  320, 240);
  REQUIRE(second.ok());
  REQUIRE(mean_difference(first.value(), second.value()) > 1.0);
  REQUIRE(fixture.device->validation_error_count() == 0);
  scene.value().release_gpu(*fixture.device);
}

TEST_CASE("scene graph transforms compose through hierarchy", "[unit]") {
  wf::Scene scene;
  wf::Node parent;
  parent.name = "parent";
  parent.transform.position = {10, 0, 0};
  parent.children = {1};
  wf::Node child;
  child.name = "child";
  child.transform.position = {0, 5, 0};
  child.parent = 0;
  scene.nodes = {parent, child};
  scene.roots = {0};
  scene.compute_world_matrices();
  const wf::Vec3 child_world = scene.nodes[1].world_matrix.transform_point({0, 0, 0});
  REQUIRE(std::abs(child_world.x - 10.0f) < 1e-4f);
  REQUIRE(std::abs(child_world.y - 5.0f) < 1e-4f);
  REQUIRE(scene.collect_draws().empty());  // no meshes attached
}

TEST_CASE("camera input update orbits and zooms", "[unit]") {
  wf::Camera camera;
  camera.target = {0, 0, 0};
  camera.distance = 5.0f;
  const wf::Vec3 before = camera.position();
  wf::InputState input;
  input.mouse_left = true;
  input.mouse_dx = 40.0f;
  input.wheel = 2.0f;
  camera.update_from_input(input, 1.0f / 60.0f);
  const wf::Vec3 after = camera.position();
  REQUIRE((after - before).length() > 0.1f);
  REQUIRE(camera.distance < 5.0f);
}
