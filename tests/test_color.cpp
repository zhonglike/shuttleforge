// Color management specification consistency tests (docs/COLOR_MANAGEMENT.md,
// TD-M2-03): transfer functions, texture format table, output encode rules,
// and an end-to-end single-encode pixel verification on UNORM and SRGB
// targets.
#include <cmath>
#include <cstdint>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/render/color.h"
#include "weftforge/render/renderer.h"
#include "weftforge/scene/scene.h"
#include "weftforge/rhi/rhi.h"

namespace {

std::uint8_t to_byte(float v) { return static_cast<std::uint8_t>(std::lround(v * 255.0f)); }

}  // namespace

TEST_CASE("sRGB transfer functions are exact and invertible", "[color]") {
  // Known IEC 61966-2-1 values.
  CHECK(std::abs(wf::color::linear_to_srgb(0.0f) - 0.0f) < 1e-6f);
  CHECK(std::abs(wf::color::linear_to_srgb(1.0f) - 1.0f) < 1e-6f);
  CHECK(std::abs(wf::color::linear_to_srgb(0.5f) - 0.73536f) < 1e-4f);
  CHECK(std::abs(wf::color::linear_to_srgb(0.18f) - 0.46136f) < 1e-4f);
  CHECK(std::abs(wf::color::srgb_to_linear(0.5f) - 0.21404f) < 1e-4f);
  CHECK(std::abs(wf::color::srgb_to_linear(1.0f) - 1.0f) < 1e-6f);
  for (int i = 0; i <= 100; ++i) {
    const float x = static_cast<float>(i) / 100.0f;
    CHECK(std::abs(wf::color::srgb_to_linear(wf::color::linear_to_srgb(x)) - x) < 1e-4f);
    CHECK(std::abs(wf::color::linear_to_srgb(wf::color::srgb_to_linear(x)) - x) < 1e-4f);
  }
  // Out-of-range inputs clamp instead of producing NaN.
  CHECK(wf::color::linear_to_srgb(-1.0f) == 0.0f);
  CHECK(wf::color::srgb_to_linear(2.0f) == 1.0f);
}

TEST_CASE("texture format table follows the color specification", "[color]") {
  using wf::color::TextureSlot;
  CHECK(wf::color::texture_format_for_slot(TextureSlot::BaseColor) ==
        wf::rhi::Format::R8G8B8A8_SRGB);
  CHECK(wf::color::texture_format_for_slot(TextureSlot::Emissive) ==
        wf::rhi::Format::R8G8B8A8_SRGB);
  CHECK(wf::color::texture_format_for_slot(TextureSlot::MetallicRoughness) ==
        wf::rhi::Format::R8G8B8A8_UNORM);
  CHECK(wf::color::texture_format_for_slot(TextureSlot::Normal) ==
        wf::rhi::Format::R8G8B8A8_UNORM);
  CHECK(wf::color::texture_format_for_slot(TextureSlot::Occlusion) ==
        wf::rhi::Format::R8G8B8A8_UNORM);
  CHECK(wf::color::texture_format_for_slot(TextureSlot::Data) ==
        wf::rhi::Format::R8G8B8A8_UNORM);
  // Color slots must be SRGB-classified; data slots must not be.
  CHECK(wf::color::is_srgb_format(wf::color::texture_format_for_slot(TextureSlot::BaseColor)));
  CHECK(!wf::color::is_srgb_format(wf::color::texture_format_for_slot(TextureSlot::Normal)));
}

TEST_CASE("output encode rule: exactly one encode per target class", "[color]") {
  // 8-bit UNORM targets need shader-side encoding.
  CHECK(wf::color::target_needs_srgb_encode(wf::rhi::Format::R8G8B8A8_UNORM));
  CHECK(wf::color::target_needs_srgb_encode(wf::rhi::Format::B8G8R8A8_UNORM));
  // SRGB targets encode in hardware.
  CHECK(!wf::color::target_needs_srgb_encode(wf::rhi::Format::R8G8B8A8_SRGB));
  CHECK(!wf::color::target_needs_srgb_encode(wf::rhi::Format::B8G8R8A8_SRGB));
  // Float (HDR) targets stay linear; depth is never encoded.
  CHECK(!wf::color::target_needs_srgb_encode(wf::rhi::Format::R32G32B32A32_SFLOAT));
  CHECK(!wf::color::target_needs_srgb_encode(wf::rhi::Format::D32_SFLOAT));
}

TEST_CASE("clear color is encoded exactly once on UNORM and SRGB targets", "[color][integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device_result = wf::rhi::Device::create(desc);
  REQUIRE(device_result.ok());
  auto device = std::move(device_result.value());
  wf::Scene scene;
  wf::Camera camera;
  // Renderer::render_offscreen clears with this linear color.
  const float clear[3] = {0.08f, 0.09f, 0.11f};
  const std::uint8_t expected[3] = {to_byte(wf::color::linear_to_srgb(clear[0])),
                                    to_byte(wf::color::linear_to_srgb(clear[1])),
                                    to_byte(wf::color::linear_to_srgb(clear[2]))};

  for (const wf::rhi::Format format :
       {wf::rhi::Format::R8G8B8A8_UNORM, wf::rhi::Format::R8G8B8A8_SRGB}) {
    wf::Renderer renderer;
    REQUIRE(renderer.init(*device, format).ok());
    auto rendered = renderer.render_offscreen(*device, scene, camera, 64, 64);
    REQUIRE(rendered.ok());
    const auto& rgba = rendered.value().rgba;
    REQUIRE(rgba.size() == 64u * 64u * 4u);
    // Corner pixel is pure clear color (empty scene).
    for (int channel = 0; channel < 3; ++channel) {
      const int actual = rgba[static_cast<std::size_t>(channel)];
      CHECK(std::abs(actual - static_cast<int>(expected[channel])) <= 2);
    }
    CHECK(rgba[3] == 255);
    renderer.shutdown(*device);
  }
  CHECK(device->validation_error_count() == 0);
}
