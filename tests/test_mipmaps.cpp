// Mipmap generation and sampling tests (ADR-0010, TD-M2-01).
#include <cmath>
#include <cstdint>
#include <vector>

#include "catch_amalgamated.hpp"
#include "imgui.h"
#include "weftforge/editor/ui_context.h"
#include "weftforge/editor/ui_renderer.h"
#include "weftforge/render/color.h"
#include "weftforge/render/mipmaps.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"

namespace {

std::vector<std::uint8_t> solid(std::uint32_t w, std::uint32_t h, std::uint8_t r, std::uint8_t g,
                                std::uint8_t b, std::uint8_t a) {
  std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * h * 4);
  for (std::size_t i = 0; i < pixels.size(); i += 4) {
    pixels[i] = r;
    pixels[i + 1] = g;
    pixels[i + 2] = b;
    pixels[i + 3] = a;
  }
  return pixels;
}

}  // namespace

TEST_CASE("mip level counts and dimensions follow the halving rule", "[mipmaps]") {
  CHECK(wf::mip_level_count(1, 1) == 1);
  CHECK(wf::mip_level_count(64, 64) == 7);
  CHECK(wf::mip_level_count(100, 50) == 7);
  CHECK(wf::mip_level_count(256, 16) == 9);
  auto pixels = solid(100, 50, 10, 20, 30, 255);
  const auto chain = wf::generate_mip_chain(pixels.data(), 100, 50, wf::rhi::Format::R8G8B8A8_UNORM);
  REQUIRE(chain.size() == 7);
  const std::uint32_t expected[7][2] = {{100, 50}, {50, 25}, {25, 12}, {12, 6}, {6, 3}, {3, 1}, {1, 1}};
  for (std::size_t i = 0; i < chain.size(); ++i) {
    CHECK(chain[i].width == expected[i][0]);
    CHECK(chain[i].height == expected[i][1]);
    CHECK(chain[i].rgba.size() == static_cast<std::size_t>(expected[i][0]) * expected[i][1] * 4);
  }
}

TEST_CASE("box filter averages texels, in linear space for sRGB", "[mipmaps]") {
  // UNORM: plain average of {0, 100, 200, 255} = 138.75 -> 139.
  const std::uint8_t unorm_pixels[16] = {0, 0, 0, 0, 100, 100, 100, 100,
                                         200, 200, 200, 200, 255, 255, 255, 255};
  const auto unorm_chain =
      wf::generate_mip_chain(unorm_pixels, 2, 2, wf::rhi::Format::R8G8B8A8_UNORM);
  REQUIRE(unorm_chain.size() == 2);
  CHECK(unorm_chain[1].rgba[0] == 139);
  CHECK(unorm_chain[1].rgba[3] == 139);  // alpha averages the same way

  // SRGB: {0, 255, 255, 0} averages to linear 0.5 -> sRGB 188, not 128.
  const std::uint8_t srgb_pixels[16] = {0, 0, 0, 255, 255, 255, 255, 255,
                                        255, 255, 255, 255, 0, 0, 0, 255};
  const auto srgb_chain = wf::generate_mip_chain(srgb_pixels, 2, 2, wf::rhi::Format::R8G8B8A8_SRGB);
  REQUIRE(srgb_chain.size() == 2);
  const int expected = static_cast<int>(std::lround(wf::color::linear_to_srgb(0.5f) * 255.0f));
  CHECK(std::abs(static_cast<int>(srgb_chain[1].rgba[0]) - expected) <= 1);
  CHECK(srgb_chain[1].rgba[0] > 180);  // clearly not the naive 128

  // Constant textures stay constant through the whole chain.
  auto constant = solid(16, 16, 77, 88, 99, 200);
  const auto constant_chain =
      wf::generate_mip_chain(constant.data(), 16, 16, wf::rhi::Format::R8G8B8A8_SRGB);
  for (const auto& level : constant_chain) {
    CHECK(level.rgba[0] == 77);
    CHECK(level.rgba[1] == 88);
    CHECK(level.rgba[2] == 99);
    CHECK(level.rgba[3] == 200);
  }
}

TEST_CASE("minified sampling uses the mip chain average", "[mipmaps][integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device_result = wf::rhi::Device::create(desc);
  REQUIRE(device_result.ok());
  auto device = std::move(device_result.value());

  wf::editor::UiContext context;
  REQUIRE(context.init().ok());
  wf::editor::UiRenderer renderer;
  REQUIRE(renderer.init(*device, wf::rhi::Format::R8G8B8A8_UNORM).ok());
  std::uint32_t font_w = 0;
  std::uint32_t font_h = 0;
  const std::uint8_t* font_pixels = context.font_pixels(font_w, font_h);
  auto font = renderer.upload_font_texture(*device, font_pixels, font_w, font_h);
  REQUIRE(font.ok());
  context.set_font_texture_id(font.value());

  // 64x64: left 3/4 white, right 1/4 black. Global linear average 0.75.
  std::vector<std::uint8_t> pixels(64 * 64 * 4);
  for (std::uint32_t y = 0; y < 64; ++y) {
    for (std::uint32_t x = 0; x < 64; ++x) {
      const std::uint8_t v = x < 48 ? 255 : 0;
      std::uint8_t* texel = &pixels[(static_cast<std::size_t>(y) * 64 + x) * 4];
      texel[0] = texel[1] = texel[2] = v;
      texel[3] = 255;
    }
  }

  auto sample_center = [&](bool with_mips) {
    auto texture = wf::upload_image(*device, pixels.data(), 64, 64,
                                    wf::rhi::Format::R8G8B8A8_SRGB, with_mips);
    REQUIRE(texture.ok());
    context.begin_frame({}, 64, 64, 1.0f, 1.0f / 60.0f);
    // Draw the 64x64 texture into a single pixel via the background draw
    // list (no window chrome in the way).
    ImGui::GetBackgroundDrawList()->AddImage(static_cast<ImTextureID>(texture.value()),
                                             ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f));
    ImDrawData* draw_data = context.end_frame();
    const float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    auto rendered = renderer.render_offscreen(*device, draw_data, 64, 64, clear);
    REQUIRE(rendered.ok());
    const int value = rendered.value().rgba[0];
    renderer.forget_texture(*device, texture.value());
    device->destroy_image(texture.value());
    return value;
  };

  // Without mips the single pixel samples the white center texel.
  CHECK(sample_center(false) == 255);
  // With mips it samples the chain average: linear 0.75 stored into the
  // UNORM target = 191 (naive sRGB-space averaging would give ~133).
  const int mipmapped = sample_center(true);
  CHECK(std::abs(mipmapped - 191) <= 5);
  CHECK(device->validation_error_count() == 0);
  renderer.shutdown(*device);
  context.shutdown();
}
