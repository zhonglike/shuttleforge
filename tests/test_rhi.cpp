#include <cmath>
#include <cstring>
#include <utility>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "catch_amalgamated.hpp"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/shaders_embedded.h"

namespace {

struct RhiFixture {
  std::unique_ptr<wf::rhi::Device> device;
  RhiFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
  }
};

struct TriangleVertex {
  float position[3];
  float color[3];
};

struct TriangleResult {
  std::vector<std::uint8_t> rgba;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
};

// Renders one NDC triangle offscreen through the raw RHI and reads pixels.
TriangleResult render_triangle(wf::rhi::Device& device, const TriangleVertex vertices[3],
                               wf::rhi::CullMode cull_mode) {
  constexpr std::uint32_t kWidth = 64;
  constexpr std::uint32_t kHeight = 64;

  auto vs = device.create_shader_module(wf::shaders::kShader_triangle_vert.words,
                                        wf::shaders::kShader_triangle_vert.word_count);
  REQUIRE(vs.ok());
  auto fs = device.create_shader_module(wf::shaders::kShader_triangle_frag.words,
                                        wf::shaders::kShader_triangle_frag.word_count);
  REQUIRE(fs.ok());

  wf::rhi::PipelineDesc pipeline_desc;
  pipeline_desc.vertex_shader = vs.value();
  pipeline_desc.fragment_shader = fs.value();
  pipeline_desc.vertex_bindings = {{24,
                                    {{0, wf::rhi::Format::R32G32B32_SFLOAT, 0},
                                     {1, wf::rhi::Format::R32G32B32_SFLOAT, 12}}}};
  pipeline_desc.color_format = wf::rhi::Format::R8G8B8A8_SRGB;
  pipeline_desc.depth_format = wf::rhi::Format::Undefined;
  pipeline_desc.depth_test = false;
  pipeline_desc.depth_write = false;
  pipeline_desc.cull_mode = cull_mode;
  auto pipeline = device.create_pipeline(pipeline_desc);
  REQUIRE(pipeline.ok());

  wf::rhi::BufferDesc vertex_desc;
  vertex_desc.size = sizeof(TriangleVertex) * 3;
  vertex_desc.usage = wf::rhi::BufferUsage::Vertex;
  auto vertex_buffer = device.create_buffer(vertex_desc, vertices);
  REQUIRE(vertex_buffer.ok());

  wf::rhi::ImageDesc image_desc;
  image_desc.width = kWidth;
  image_desc.height = kHeight;
  image_desc.format = wf::rhi::Format::R8G8B8A8_SRGB;
  image_desc.usage = wf::rhi::ImageUsage::ColorAttachment | wf::rhi::ImageUsage::TransferSrc;
  auto image = device.create_image(image_desc);
  REQUIRE(image.ok());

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
  cmd.value()->barrier_image(image.value(), wf::rhi::ImageLayout::Undefined,
                             wf::rhi::ImageLayout::ColorAttachment);
  cmd.value()->begin_rendering(image.value(), wf::rhi::kInvalidHandle, clear, 1.0f, true, false);
  cmd.value()->set_viewport(0, 0, static_cast<float>(kWidth), static_cast<float>(kHeight));
  cmd.value()->set_scissor(0, 0, kWidth, kHeight);
  cmd.value()->bind_pipeline(pipeline.value());
  cmd.value()->bind_vertex_buffer(vertex_buffer.value());
  cmd.value()->draw(3);
  cmd.value()->end_rendering();
  cmd.value()->barrier_image(image.value(), wf::rhi::ImageLayout::ColorAttachment,
                             wf::rhi::ImageLayout::TransferSrc);
  cmd.value()->copy_image_to_buffer(image.value(), readback.value(), kWidth, kHeight);
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());

  TriangleResult result;
  result.width = kWidth;
  result.height = kHeight;
  result.rgba.resize(kWidth * kHeight * 4);
  REQUIRE(device.read_buffer(readback.value(), 0, result.rgba.data(), result.rgba.size()).ok());

  device.destroy_buffer(readback.value());
  device.destroy_image(image.value());
  device.destroy_buffer(vertex_buffer.value());
  device.destroy_pipeline(pipeline.value());
  device.destroy_shader_module(vs.value());
  device.destroy_shader_module(fs.value());
  return result;
}

const std::uint8_t* pixel_at(const TriangleResult& image, std::uint32_t x, std::uint32_t y) {
  return &image.rgba[(static_cast<std::size_t>(y) * image.width + x) * 4];
}

}  // namespace

TEST_CASE("RHI VkResult classification is named and stable", "[unit]") {
  // WF-M5-009 P3-06: device-creation and runtime VkResult
  // failures surface with actionable categories. Values are
  // the VkResult enumerators (vulkan_core.h).
  using wf::ErrorCode;
  REQUIRE(wf::rhi::classify_vk_result(0) == ErrorCode::Ok);                    // VK_SUCCESS
  REQUIRE(wf::rhi::classify_vk_result(-1) == ErrorCode::AllocationFailed);     // OUT_OF_HOST_MEMORY
  REQUIRE(wf::rhi::classify_vk_result(-2) == ErrorCode::AllocationFailed);     // OUT_OF_DEVICE_MEMORY
  REQUIRE(wf::rhi::classify_vk_result(-1000069000) == ErrorCode::AllocationFailed);  // OUT_OF_POOL_MEMORY
  REQUIRE(wf::rhi::classify_vk_result(-4) == ErrorCode::Unavailable);          // DEVICE_LOST
  REQUIRE(wf::rhi::classify_vk_result(-3) == ErrorCode::Unavailable);          // INITIALIZATION_FAILED
  REQUIRE(wf::rhi::classify_vk_result(-7) == ErrorCode::Unavailable);          // EXTENSION_NOT_PRESENT
  REQUIRE(wf::rhi::classify_vk_result(-8) == ErrorCode::Unavailable);          // FEATURE_NOT_PRESENT
  REQUIRE(wf::rhi::classify_vk_result(-6) == ErrorCode::Unavailable);          // LAYER_NOT_PRESENT
  REQUIRE(wf::rhi::classify_vk_result(-9) == ErrorCode::Unavailable);          // INCOMPATIBLE_DRIVER
  REQUIRE(wf::rhi::classify_vk_result(-1000000000) == ErrorCode::Unavailable); // SURFACE_LOST_KHR
  REQUIRE(wf::rhi::classify_vk_result(-1000001004) == ErrorCode::Unavailable); // OUT_OF_DATE_KHR
  REQUIRE(wf::rhi::classify_vk_result(-13) == ErrorCode::Internal);            // UNKNOWN
  REQUIRE(wf::rhi::classify_vk_result(-10) == ErrorCode::Internal);            // TOO_MANY_OBJECTS
  REQUIRE(wf::rhi::classify_vk_result(-11) == ErrorCode::Internal);            // FORMAT_NOT_SUPPORTED
  REQUIRE(wf::rhi::classify_vk_result(-12345) == ErrorCode::Internal);         // unlisted
}

TEST_CASE("RHI device creation repeats cleanly", "[unit]") {
  // Clean-environment repeat validation (WF-M5-009 P3-06):
  // repeated create/destroy cycles succeed with validation
  // enabled and report zero validation errors each time.
  for (int cycle = 0; cycle < 5; ++cycle) {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    REQUIRE(created.value()->validation_error_count() == 0);
    REQUIRE_FALSE(created.value()->info().name.empty());
  }
}

TEST_CASE("RHI device reports capabilities", "[unit]") {
  RhiFixture fixture;
  const auto& info = fixture.device->info();
  REQUIRE(!info.name.empty());
  REQUIRE(info.api_version >= (1u << 22 | 3u << 12));  // >= 1.3 encoded
  INFO("device=" << info.name << " software=" << info.software_device
                 << " validation=" << fixture.device->validation_enabled());
  REQUIRE(!info.extensions.empty());
}

TEST_CASE("RHI buffer write and read round-trip", "[unit]") {
  RhiFixture fixture;
  wf::rhi::BufferDesc desc;
  desc.size = 64;
  desc.usage = wf::rhi::BufferUsage::Uniform;
  desc.host_visible = true;
  auto buffer = fixture.device->create_buffer(desc);
  REQUIRE(buffer.ok());
  const std::uint32_t values[4] = {10, 20, 30, 40};
  REQUIRE(fixture.device->write_buffer(buffer.value(), 8, values, sizeof(values)).ok());
  std::uint32_t out[4] = {};
  REQUIRE(fixture.device->read_buffer(buffer.value(), 8, out, sizeof(out)).ok());
  REQUIRE(std::memcmp(values, out, sizeof(values)) == 0);
  REQUIRE(!fixture.device->write_buffer(buffer.value(), 60, values, sizeof(values)).ok());
  fixture.device->destroy_buffer(buffer.value());
  REQUIRE(!fixture.device->read_buffer(buffer.value(), 0, out, sizeof(out)).ok());
}

TEST_CASE("RHI renders a real triangle with interpolated color", "[unit]") {
  RhiFixture fixture;
  // NDC: y down in Vulkan framebuffer space; vertices ordered CCW in
  // framebuffer space (top, bottom-right, bottom-left is CW on screen with
  // y down... use cull None here; winding is pinned by the next test).
  const TriangleVertex vertices[3] = {
      {{-0.6f, -0.6f, 0.0f}, {1.0f, 0.0f, 0.0f}},
      {{0.6f, -0.6f, 0.0f}, {0.0f, 1.0f, 0.0f}},
      {{0.0f, 0.6f, 0.0f}, {0.0f, 0.0f, 1.0f}},
  };
  const TriangleResult image = render_triangle(*fixture.device, vertices, wf::rhi::CullMode::None);
  const std::uint8_t* corner = pixel_at(image, 2, 2);
  REQUIRE(corner[0] == 0);
  REQUIRE(corner[1] == 0);
  REQUIRE(corner[2] == 0);
  const std::uint8_t* center = pixel_at(image, 32, 28);
  INFO("center=" << static_cast<int>(center[0]) << "," << static_cast<int>(center[1]) << ","
                 << static_cast<int>(center[2]));
  REQUIRE(center[0] > 20);
  REQUIRE(center[1] > 20);
  REQUIRE(center[2] > 20);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("RHI backface culling respects CCW front face", "[unit]") {
  RhiFixture fixture;
  // Framebuffer-space CCW (Vulkan y-down): (left-top, right-top, center-bottom)
  // appears clockwise in y-up math but CCW after the y-flip projection
  // convention used by the engine. With raw NDC input (no projection), the
  // framebuffer winding of (-0.6,-0.6),(0.6,-0.6),(0,0.6) is clockwise in
  // y-down space, so CullMode::Back must cull it and the reversed order
  // must survive. This pins the convention the PBR pipeline relies on.
  const TriangleVertex cw[3] = {
      {{-0.6f, -0.6f, 0.0f}, {1.0f, 1.0f, 1.0f}},
      {{0.6f, -0.6f, 0.0f}, {1.0f, 1.0f, 1.0f}},
      {{0.0f, 0.6f, 0.0f}, {1.0f, 1.0f, 1.0f}},
  };
  const TriangleVertex ccw[3] = {cw[0], cw[2], cw[1]};
  const TriangleResult culled = render_triangle(*fixture.device, cw, wf::rhi::CullMode::Back);
  const std::uint8_t* culled_center = pixel_at(culled, 32, 28);
  REQUIRE(culled_center[0] == 0);
  const TriangleResult visible = render_triangle(*fixture.device, ccw, wf::rhi::CullMode::Back);
  const std::uint8_t* visible_center = pixel_at(visible, 32, 28);
  REQUIRE(visible_center[0] > 200);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("RHI swapchain presents frames and rebuilds on resize", "[integration]") {
  // WIN-R6-DEFECT-001 acceptance (A1/A2/A4): the requested size
  // must be honored exactly at creation and across a continuous
  // resize sequence, on every driver. Expectations are the
  // requested sizes; a driver/host extent-sync failure must
  // surface as a named error, never a silent wrong-size frame.
  RhiFixture fixture;
  INFO("device: " << fixture.device->info().name << " driver: " << fixture.device->info().driver_name);
  wf::WindowDesc window_desc;
  window_desc.width = 320;
  window_desc.height = 240;
  auto window = wf::create_window(window_desc);
  REQUIRE(window.ok());
  auto swapchain = fixture.device->create_swapchain(*window.value(), 320, 240);
  REQUIRE(swapchain.ok());
  const wf::rhi::Format initial_format = fixture.device->swapchain_format(swapchain.value());
  REQUIRE(initial_format != wf::rhi::Format::Undefined);

  const float clear[4] = {0.2f, 0.3f, 0.4f, 1.0f};
  auto present_frames = [&](std::uint32_t expect_w, std::uint32_t expect_h, int frames) {
    for (int frame_index = 0; frame_index < frames; ++frame_index) {
      auto frame = fixture.device->begin_frame(swapchain.value());
      REQUIRE(frame.ok());
      REQUIRE(frame.value().width == expect_w);
      REQUIRE(frame.value().height == expect_h);
      frame.value().command_buffer->barrier_image(frame.value().image, wf::rhi::ImageLayout::Undefined,
                                                  wf::rhi::ImageLayout::ColorAttachment);
      frame.value().command_buffer->begin_rendering(frame.value().image, wf::rhi::kInvalidHandle,
                                                    clear, 1.0f, true, false);
      frame.value().command_buffer->end_rendering();
      frame.value().command_buffer->barrier_image(frame.value().image,
                                                  wf::rhi::ImageLayout::ColorAttachment,
                                                  wf::rhi::ImageLayout::PresentSrc);
      auto present = fixture.device->end_frame(swapchain.value());
      REQUIRE(present.ok());
    }
  };

  present_frames(320, 240, 3);

  // Continuous resize matrix: shrink, grow, non-standard odd
  // size, default size, back to the initial size.
  const std::pair<std::uint32_t, std::uint32_t> sizes[] = {
      {160, 120}, {800, 600}, {321, 241}, {1280, 720}, {320, 240}};
  for (const auto& [w, h] : sizes) {
    REQUIRE(window.value()->set_size(w, h));
    auto recreated = fixture.device->recreate_swapchain(swapchain.value(), w, h);
    REQUIRE(recreated.ok());
    REQUIRE(fixture.device->swapchain_format(swapchain.value()) == initial_format);
    present_frames(w, h, 2);
  }
  fixture.device->wait_idle();
  REQUIRE(fixture.device->validation_error_count() == 0);
  fixture.device->destroy_swapchain(swapchain.value());
}

TEST_CASE("RHI swapchain minimize and restore lifecycle (A5)", "[integration]") {
  // DEFECT-001 residual A5 (WF-M6-BATCH2-REVIEW-001): minimize
  // must surface as a named, recoverable state — never a crash
  // or a silent wrong-size frame — and restore must return to
  // exact-size presentation. A6 (visible Win32 window) remains
  // WIN-NODE-005 scope; this case covers the RHI lifecycle on
  // the headless window state machine + platform surface path.
  RhiFixture fixture;
  INFO("device: " << fixture.device->info().name << " driver: " << fixture.device->info().driver_name);
  wf::WindowDesc window_desc;
  window_desc.width = 320;
  window_desc.height = 240;
  auto window = wf::create_window(window_desc);
  REQUIRE(window.ok());
  auto swapchain = fixture.device->create_swapchain(*window.value(), 320, 240);
  REQUIRE(swapchain.ok());

  const float clear[4] = {0.1f, 0.2f, 0.3f, 1.0f};
  auto present_one = [&]() {
    auto frame = fixture.device->begin_frame(swapchain.value());
    REQUIRE(frame.ok());
    REQUIRE(frame.value().width == 320);
    REQUIRE(frame.value().height == 240);
    frame.value().command_buffer->barrier_image(frame.value().image, wf::rhi::ImageLayout::Undefined,
                                                wf::rhi::ImageLayout::ColorAttachment);
    frame.value().command_buffer->begin_rendering(frame.value().image, wf::rhi::kInvalidHandle,
                                                  clear, 1.0f, true, false);
    frame.value().command_buffer->end_rendering();
    frame.value().command_buffer->barrier_image(frame.value().image,
                                                wf::rhi::ImageLayout::ColorAttachment,
                                                wf::rhi::ImageLayout::PresentSrc);
    REQUIRE(fixture.device->end_frame(swapchain.value()).ok());
  };
  present_one();

  // Minimize: state machine reports minimized; a zero-extent
  // recreate attempt must fail by name (or be refused), and the
  // swapchain must remain usable after restore.
  REQUIRE(window.value()->set_minimized(true));
  REQUIRE(window.value()->minimized());
  auto zero_recreate = fixture.device->recreate_swapchain(swapchain.value(), 0, 0);
  INFO("zero-extent recreate ok=" << zero_recreate.ok()
       << " err=" << (zero_recreate ? "" : zero_recreate.error().message));
  if (!zero_recreate) {
    // Named refusal is the required semantics.
    REQUIRE(!zero_recreate.error().message.empty());
  }

  // Restore: recreate at the exact size and present again.
  REQUIRE(window.value()->set_minimized(false));
  REQUIRE(!window.value()->minimized());
  REQUIRE(window.value()->set_size(320, 240));
  auto restored = fixture.device->recreate_swapchain(swapchain.value(), 320, 240);
  REQUIRE(restored.ok());
  present_one();
  present_one();

  // Second minimize/restore cycle at a different size.
  REQUIRE(window.value()->set_size(640, 480));
  REQUIRE(fixture.device->recreate_swapchain(swapchain.value(), 640, 480).ok());
  REQUIRE(window.value()->set_minimized(true));
  REQUIRE(window.value()->set_minimized(false));
  REQUIRE(fixture.device->recreate_swapchain(swapchain.value(), 640, 480).ok());
  auto frame = fixture.device->begin_frame(swapchain.value());
  REQUIRE(frame.ok());
  REQUIRE(frame.value().width == 640);
  REQUIRE(frame.value().height == 480);
  frame.value().command_buffer->barrier_image(frame.value().image, wf::rhi::ImageLayout::Undefined,
                                              wf::rhi::ImageLayout::ColorAttachment);
  frame.value().command_buffer->begin_rendering(frame.value().image, wf::rhi::kInvalidHandle,
                                                clear, 1.0f, true, false);
  frame.value().command_buffer->end_rendering();
  frame.value().command_buffer->barrier_image(frame.value().image,
                                              wf::rhi::ImageLayout::ColorAttachment,
                                              wf::rhi::ImageLayout::PresentSrc);
  REQUIRE(fixture.device->end_frame(swapchain.value()).ok());

  fixture.device->wait_idle();
  REQUIRE(fixture.device->validation_error_count() == 0);
  fixture.device->destroy_swapchain(swapchain.value());
}

#if defined(_WIN32)
TEST_CASE("RHI Win32 swapchain: extent==client, resize/minimize/restore, hidden refused",
          "[integration][m6][stage6][win32]") {
  // W6-G2/G3/G5 RHI arm on the real Win32 backend:
  // swapchain extent equals the window client size at
  // creation and after resize; minimize surfaces a named
  // recoverable state; restore returns to exact-size
  // presentation; a hidden window's swapchain creation is
  // refused by name (never init success while invisible).
  RhiFixture fixture;
  INFO("device: " << fixture.device->info().name
                  << " driver: " << fixture.device->info().driver_name);
  wf::WindowDesc window_desc;
  window_desc.backend = wf::WindowBackend::Win32;
  window_desc.title = "WEFTFORGE stage6 RHI test";
  window_desc.width = 800;
  window_desc.height = 600;
  auto window = wf::create_window(window_desc);
  REQUIRE(window.ok());
  REQUIRE(window.value()->visible());
  auto swapchain = fixture.device->create_swapchain(*window.value(), 800, 600);
  REQUIRE(swapchain.ok());

  auto require_extent = [&](std::uint32_t expect_w, std::uint32_t expect_h) {
    std::uint32_t extent_w = 0;
    std::uint32_t extent_h = 0;
    fixture.device->swapchain_extent(swapchain.value(), &extent_w, &extent_h);
    REQUIRE(extent_w == expect_w);
    REQUIRE(extent_h == expect_h);
    REQUIRE(extent_w == window.value()->width());
    REQUIRE(extent_h == window.value()->height());
  };
  require_extent(800, 600);

  const float clear[4] = {0.15f, 0.25f, 0.35f, 1.0f};
  auto present_one = [&](std::uint32_t expect_w, std::uint32_t expect_h) {
    auto frame = fixture.device->begin_frame(swapchain.value());
    REQUIRE(frame.ok());
    REQUIRE(frame.value().width == expect_w);
    REQUIRE(frame.value().height == expect_h);
    frame.value().command_buffer->barrier_image(frame.value().image,
                                                wf::rhi::ImageLayout::Undefined,
                                                wf::rhi::ImageLayout::ColorAttachment);
    frame.value().command_buffer->begin_rendering(frame.value().image,
                                                  wf::rhi::kInvalidHandle, clear, 1.0f,
                                                  true, false);
    frame.value().command_buffer->end_rendering();
    frame.value().command_buffer->barrier_image(frame.value().image,
                                                wf::rhi::ImageLayout::ColorAttachment,
                                                wf::rhi::ImageLayout::PresentSrc);
    auto present = fixture.device->end_frame(swapchain.value());
    REQUIRE(present.ok());
    return present.value();
  };
  REQUIRE(present_one(800, 600) == wf::rhi::PresentResult::Ok);

  // Resize through the real window: WM_SIZE updates the
  // client size; recreate binds the swapchain to it.
  REQUIRE(window.value()->set_size(1024, 700));
  for (int i = 0; i < 200 && window.value()->width() != 1024; ++i) {
    window.value()->poll_events();
    window.value()->drain_events();
    Sleep(5);
  }
  REQUIRE(window.value()->width() == 1024);
  REQUIRE(window.value()->height() == 700);
  auto resized = fixture.device->recreate_swapchain(swapchain.value(), 1024, 700);
  REQUIRE(resized.ok());
  require_extent(1024, 700);
  REQUIRE(present_one(1024, 700) == wf::rhi::PresentResult::Ok);

  // Minimize: recreate attempt while minimized must be a
  // named, recoverable state (zero-extent guard), never a
  // crash or silent wrong-size frame.
  REQUIRE(window.value()->set_minimized(true));
  for (int i = 0; i < 200 && !window.value()->minimized(); ++i) {
    window.value()->poll_events();
    window.value()->drain_events();
    Sleep(5);
  }
  REQUIRE(window.value()->minimized());
  REQUIRE(!window.value()->visible());
  auto minimized_recreate =
      fixture.device->recreate_swapchain(swapchain.value(), 1024, 700);
  INFO("minimized recreate ok=" << minimized_recreate.ok() << " err="
       << (minimized_recreate ? "" : minimized_recreate.error().message));
  if (!minimized_recreate) {
    REQUIRE(!minimized_recreate.error().message.empty());
  }

  // Restore: recreate at the restore size and present.
  REQUIRE(window.value()->set_minimized(false));
  for (int i = 0; i < 200 && window.value()->minimized(); ++i) {
    window.value()->poll_events();
    window.value()->drain_events();
    Sleep(5);
  }
  REQUIRE(!window.value()->minimized());
  REQUIRE(window.value()->visible());
  auto restored = fixture.device->recreate_swapchain(
      swapchain.value(), window.value()->width(), window.value()->height());
  REQUIRE(restored.ok());
  require_extent(window.value()->width(), window.value()->height());
  REQUIRE(present_one(window.value()->width(), window.value()->height()) ==
          wf::rhi::PresentResult::Ok);

  fixture.device->wait_idle();
  REQUIRE(fixture.device->validation_error_count() == 0);
  fixture.device->destroy_swapchain(swapchain.value());

  // Hidden window: swapchain creation refused by name.
  wf::WindowDesc hidden_desc;
  hidden_desc.backend = wf::WindowBackend::Win32;
  hidden_desc.width = 640;
  hidden_desc.height = 480;
  hidden_desc.initially_visible = false;
  auto hidden = wf::create_window(hidden_desc);
  REQUIRE(hidden.ok());
  REQUIRE(!hidden.value()->visible());
  auto refused = fixture.device->create_swapchain(*hidden.value(), 640, 480);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == wf::ErrorCode::Unavailable);
  // After showing, creation succeeds at the client size.
  REQUIRE(hidden.value()->set_visible(true));
  auto shown_swapchain = fixture.device->create_swapchain(*hidden.value(), 640, 480);
  REQUIRE(shown_swapchain.ok());
  std::uint32_t extent_w = 0;
  std::uint32_t extent_h = 0;
  fixture.device->swapchain_extent(shown_swapchain.value(), &extent_w, &extent_h);
  REQUIRE(extent_w == 640);
  REQUIRE(extent_h == 480);
  fixture.device->wait_idle();
  REQUIRE(fixture.device->validation_error_count() == 0);
  fixture.device->destroy_swapchain(shown_swapchain.value());
}
#endif

TEST_CASE("RHI rejects invalid shader and pipeline inputs", "[fault]") {
  RhiFixture fixture;
  REQUIRE(!fixture.device->create_shader_module(nullptr, 0).ok());
  const std::uint32_t garbage[4] = {0xDEADBEEF, 0x12345678, 0x9ABCDEF0, 0x0BADF00D};
  auto garbage_module = fixture.device->create_shader_module(garbage, 4);
  REQUIRE(!garbage_module.ok());
  REQUIRE(garbage_module.error().code == wf::ErrorCode::ParseError);
  // Valid magic but an absurd id bound must also be rejected before the
  // driver parser can allocate based on it.
  const std::uint32_t huge_bound[5] = {0x07230203u, 0x00010000u, 0u, 0xFFFFFFFFu, 0u};
  auto huge_module = fixture.device->create_shader_module(huge_bound, 5);
  REQUIRE(!huge_module.ok());
  REQUIRE(huge_module.error().code == wf::ErrorCode::ParseError);
  // A truncated real module is rejected structurally (no entry point).
  auto truncated = fixture.device->create_shader_module(wf::shaders::kShader_triangle_vert.words, 6);
  REQUIRE(!truncated.ok());
  REQUIRE(truncated.error().code == wf::ErrorCode::ParseError);
  wf::rhi::PipelineDesc desc;
  desc.vertex_shader = 999999;
  desc.fragment_shader = 999998;
  auto pipeline = fixture.device->create_pipeline(desc);
  REQUIRE(!pipeline.ok());
  REQUIRE(pipeline.error().code == wf::ErrorCode::NotFound);
}

TEST_CASE("RHI resource lifetime returns allocations to baseline", "[integration]") {
  RhiFixture fixture;
  const std::uint64_t baseline = fixture.device->live_allocation_count();
  for (int i = 0; i < 50; ++i) {
    wf::rhi::BufferDesc buffer_desc;
    buffer_desc.size = 256;
    buffer_desc.usage = wf::rhi::BufferUsage::Vertex;
    auto buffer = fixture.device->create_buffer(buffer_desc);
    REQUIRE(buffer.ok());
    wf::rhi::ImageDesc image_desc;
    image_desc.width = 16;
    image_desc.height = 16;
    image_desc.usage = wf::rhi::ImageUsage::Sampled | wf::rhi::ImageUsage::TransferDst;
    auto image = fixture.device->create_image(image_desc);
    REQUIRE(image.ok());
    fixture.device->destroy_buffer(buffer.value());
    fixture.device->destroy_image(image.value());
  }
  REQUIRE(fixture.device->live_allocation_count() == baseline);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("B118 isolation gate decision matrix", "[unit][b118]") {
  using wf::rhi::evaluate_isolation_gate;
  using wf::rhi::VulkanIsolationMode;
  const auto iso1 = evaluate_isolation_gate(VulkanIsolationMode::Isolated, 1);
  REQUIRE(iso1.allowed);
  REQUIRE(iso1.state == "ISOLATION_ACTIVE");
  const auto iso2 = evaluate_isolation_gate(VulkanIsolationMode::Isolated, 2);
  REQUIRE_FALSE(iso2.allowed);
  REQUIRE(iso2.state == "ISOLATION_VALIDATION_FAILED");
  REQUIRE(iso2.reason == "candidate_count_mismatch");
  const auto iso0 = evaluate_isolation_gate(VulkanIsolationMode::Isolated, 0);
  REQUIRE_FALSE(iso0.allowed);
  REQUIRE(iso0.reason == "no_candidates");
  const auto def2 = evaluate_isolation_gate(VulkanIsolationMode::DefaultExplicit, 2);
  REQUIRE(def2.allowed);
  REQUIRE(def2.state == "DEFAULT_MODE_EXPLICITLY_SELECTED");
  const auto uns2 = evaluate_isolation_gate(VulkanIsolationMode::Unspecified, 2);
  REQUIRE(uns2.allowed);
  REQUIRE(uns2.state == "ISOLATION_NOT_ACTIVE");
}

TEST_CASE("B118 isolated device creation is gated before vkCreateDevice", "[unit][b118]") {
  // Environment-adaptive: on a dual-candidate host isolated
  // creation must fail with zero vkCreateDevice attempts;
  // on a single-candidate host it must succeed as ACTIVE.
  // Either way the gate state must match the real count.
  wf::rhi::DeviceDesc desc;
  desc.isolation_mode = wf::rhi::VulkanIsolationMode::Isolated;
  auto created = wf::rhi::Device::create(desc);
  if (created.ok()) {
    REQUIRE(created.value()->info().candidate_count == 1);
    REQUIRE(created.value()->info().isolation_state == "ISOLATION_ACTIVE");
    REQUIRE(created.value()->info().vkdevice_create_attempts == 1);
  } else {
    REQUIRE(created.error().message.find("ISOLATION_VALIDATION_FAILED") !=
            std::string::npos);
    REQUIRE(created.error().message.find("vkdevice_create_attempts=0") !=
            std::string::npos);
  }
  wf::rhi::DeviceDesc def_desc;
  def_desc.isolation_mode = wf::rhi::VulkanIsolationMode::DefaultExplicit;
  auto def_created = wf::rhi::Device::create(def_desc);
  REQUIRE(def_created.ok());
  REQUIRE(def_created.value()->info().candidate_count >= 1);
  REQUIRE(def_created.value()->info().isolation_state ==
          "DEFAULT_MODE_EXPLICITLY_SELECTED");
  REQUIRE(def_created.value()->info().vkdevice_create_attempts == 1);
}
