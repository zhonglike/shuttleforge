// WEFTFORGE viewer: loads a glTF model (or the built-in test scene), renders
// frames through the native Vulkan swapchain path with scripted orbit input,
// and writes PNG screenshots. Headless by default (VK_EXT_headless_surface);
// --x11 uses a real X11 window when a display is available.

#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/assets/gltf_loader.h"
#include "weftforge/assets/image_io.h"
#include "weftforge/build_info.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"
#include "weftforge/platform/window.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace {

struct Args {
  std::string model;
  std::string out_dir = "viewer_out";
  int frames = 12;
  std::uint32_t width = 960;
  std::uint32_t height = 540;
  bool use_x11 = false;
  bool use_win32 = false;
  bool validation = true;
};

Args parse_args(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* fallback) { return i + 1 < argc ? argv[++i] : fallback; };
    if (arg == "--model") args.model = next("");
    else if (arg == "--out") args.out_dir = next("viewer_out");
    else if (arg == "--frames") args.frames = std::stoi(next("12"));
    else if (arg == "--width") args.width = static_cast<std::uint32_t>(std::stoi(next("960")));
    else if (arg == "--height") args.height = static_cast<std::uint32_t>(std::stoi(next("540")));
    else if (arg == "--x11") args.use_x11 = true;
    else if (arg == "--win32") args.use_win32 = true;
    else if (arg == "--no-validation") args.validation = false;
  }
  return args;
}

}  // namespace

int main(int argc, char** argv) {
  const Args args = parse_args(argc, argv);
  wf::Logger::instance().set_level(wf::LogLevel::Info);
  std::printf("WEFTFORGE_VIEWER version=%s revision=%s\n", wf::build_info::kVersion,
              wf::build_info::kGitRevision);

  wf::rhi::DeviceDesc device_desc;
  device_desc.isolation_mode = wf::rhi::VulkanIsolationMode::Isolated;  // B118 gate
  device_desc.enable_validation = args.validation;
  auto device = wf::rhi::Device::create(device_desc);
  if (!device.ok()) {
    std::printf("VIEWER_FAIL device: %s\n", device.error().message.c_str());
    return 1;
  }
  std::printf("device=%s software=%d validation=%d\n", device.value()->info().name.c_str(),
              device.value()->info().software_device ? 1 : 0,
              device.value()->validation_enabled() ? 1 : 0);

  wf::WindowDesc window_desc;
  window_desc.title = "WEFTFORGE Viewer";
  window_desc.width = args.width;
  window_desc.height = args.height;
  window_desc.backend = args.use_win32 ? wf::WindowBackend::Win32
                          : args.use_x11 ? wf::WindowBackend::X11
                                         : wf::WindowBackend::Headless;
  auto window = wf::create_window(window_desc);
  if (!window.ok()) {
    std::printf("VIEWER_FAIL window: %s\n", window.error().message.c_str());
    return 1;
  }

  auto swapchain = device.value()->create_swapchain(*window.value(), args.width, args.height);
  if (!swapchain.ok()) {
    std::printf("VIEWER_FAIL swapchain: %s\n", swapchain.error().message.c_str());
    return 1;
  }
  const wf::rhi::Format swapchain_format = device.value()->swapchain_format(swapchain.value());

  wf::Renderer renderer;
  const wf::Status renderer_status = renderer.init(*device.value(), swapchain_format);
  if (!renderer_status.ok()) {
    std::printf("VIEWER_FAIL renderer: %s\n", renderer_status.error().message.c_str());
    return 1;
  }

  wf::Scene scene;
  if (!args.model.empty()) {
    auto loaded = wf::load_gltf(*device.value(), args.model);
    if (!loaded.ok()) {
      std::printf("VIEWER_FAIL gltf: %s\n", loaded.error().message.c_str());
      return 1;
    }
    std::printf("gltf meshes=%u primitives=%u vertices=%u triangles=%u textures=%u materials=%u "
                "nodes=%u\n",
                loaded.value().report.mesh_count, loaded.value().report.primitive_count,
                loaded.value().report.vertex_count, loaded.value().report.triangle_count,
                loaded.value().report.texture_count, loaded.value().report.material_count,
                loaded.value().report.node_count);
    for (const std::string& feature : loaded.value().report.unsupported_features) {
      std::printf("gltf unsupported: %s\n", feature.c_str());
    }
    scene = std::move(loaded.value().scene);
  } else {
    auto test_scene = wf::make_test_scene(*device.value());
    if (!test_scene.ok()) {
      std::printf("VIEWER_FAIL test scene: %s\n", test_scene.error().message.c_str());
      return 1;
    }
    scene = std::move(test_scene.value());
  }

  wf::fs::ensure_directory(args.out_dir);

  wf::InputState input;
  double total_frame_ms = 0.0;
  int presented = 0;
  for (int frame_index = 0; frame_index < args.frames; ++frame_index) {
    const auto frame_start = std::chrono::steady_clock::now();
    // Scripted orbit input: press left button and drag, exercising the real
    // window -> InputState -> camera path.
    if (window.value()->backend() == wf::WindowBackend::Headless) {
      wf::WindowEvent press;
      press.type = wf::WindowEventType::MouseButtonPressed;
      press.button = wf::MouseButton::Left;
      window.value()->inject_event(press);
      wf::WindowEvent move;
      move.type = wf::WindowEventType::MouseMoved;
      move.mouse_x = static_cast<float>(frame_index * 14);
      move.mouse_y = static_cast<float>(frame_index * 3);
      window.value()->inject_event(move);
    }
    window.value()->poll_events();
    input.begin_frame();
    for (const wf::WindowEvent& event : window.value()->drain_events()) {
      input.apply(event);
    }
    scene.camera.update_from_input(input, 1.0f / 60.0f);

    auto frame = device.value()->begin_frame(swapchain.value());
    if (!frame.ok()) {
      if (frame.error().code == wf::ErrorCode::Unavailable) {
        auto recreated = device.value()->recreate_swapchain(swapchain.value(), window.value()->width(), window.value()->height());
        if (!recreated.ok()) {
          std::printf("VIEWER_FAIL recreate: %s\n", recreated.error().message.c_str());
          return 1;
        }
        frame = device.value()->begin_frame(swapchain.value());
        if (!frame.ok()) {
          std::printf("VIEWER_FAIL begin_frame after recreate: %s\n", frame.error().message.c_str());
          return 1;
        }
      } else {
        std::printf("VIEWER_FAIL begin_frame: %s\n", frame.error().message.c_str());
        return 1;
      }
    }

    const float clear_color[4] = {0.08f, 0.09f, 0.11f, 1.0f};
    const wf::Status render_status = renderer.render(
        *device.value(), *frame.value().command_buffer, scene, scene.camera, frame.value().image,
        frame.value().width, frame.value().height,
        static_cast<std::uint32_t>(frame_index) % wf::Renderer::kFrameSlots, clear_color);
    if (!render_status.ok()) {
      std::printf("VIEWER_FAIL render: %s\n", render_status.error().message.c_str());
      return 1;
    }
    frame.value().command_buffer->barrier_image(frame.value().image,
                                                wf::rhi::ImageLayout::ColorAttachment,
                                                wf::rhi::ImageLayout::PresentSrc);
    auto present = device.value()->end_frame(swapchain.value());
    if (!present.ok()) {
      std::printf("VIEWER_FAIL present: %s\n", present.error().message.c_str());
      return 1;
    }
    if (present.value() == wf::rhi::PresentResult::RecreateNeeded) {
      auto recreated = device.value()->recreate_swapchain(swapchain.value(), window.value()->width(), window.value()->height());
      if (!recreated.ok()) {
        std::printf("VIEWER_FAIL recreate after present: %s\n", recreated.error().message.c_str());
        return 1;
      }
    }
    presented += 1;
    total_frame_ms += std::chrono::duration<double, std::milli>(
                          std::chrono::steady_clock::now() - frame_start)
                          .count();

    if (frame_index == 0 || frame_index == args.frames - 1) {
      auto image = renderer.render_offscreen(*device.value(), scene, scene.camera, args.width,
                                             args.height);
      if (!image.ok()) {
        std::printf("VIEWER_FAIL offscreen: %s\n", image.error().message.c_str());
        return 1;
      }
      char path[512];
      std::snprintf(path, sizeof(path), "%s/frame_%03d.png", args.out_dir.c_str(), frame_index);
      const wf::Status written = wf::write_png(path, image.value());
      if (!written.ok()) {
        std::printf("VIEWER_FAIL png: %s\n", written.error().message.c_str());
        return 1;
      }
      std::printf("screenshot=%s\n", path);
    }
  }

  device.value()->wait_idle();
  const std::uint32_t validation_errors = device.value()->validation_error_count();
  std::printf("frames_presented=%d avg_frame_ms=%.2f validation_errors=%u allocations=%llu\n",
              presented, presented > 0 ? total_frame_ms / presented : 0.0, validation_errors,
              static_cast<unsigned long long>(device.value()->live_allocation_count()));
  if (validation_errors > 0) {
    std::printf("first_validation_error=%s\n", device.value()->validation_first_error().c_str());
  }

  scene.release_gpu(*device.value());
  renderer.shutdown(*device.value());
  device.value()->destroy_swapchain(swapchain.value());
  std::printf("WEFTFORGE_VIEWER_OK\n");
  return validation_errors == 0 ? 0 : 2;
}
