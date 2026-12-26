// WEFTFORGE editor: native editor application (ADR-0007/0008).
//
// Headless by default: a scripted run drives the real window -> input ->
// EditorApp -> swapchain present path and can capture PNG screenshots.
// --x11 uses a real X11 window when a display is available (runtime
// NOT VERIFIED in the headless development environment).
// --cocoa (ninetieth cut B group) uses the real Cocoa NSWindow +
// CAMetalLayer backend on macOS/APPLE only; on other platforms it is
// refused by name (CocoaBackendRequiresApple) before any device or
// window work, never a silent headless fallback. Mac compilation,
// real window/clicks, CAMetalLayer drawable present and real GPU are
// NOT_VERIFIED; the acceptance gap MacCocoaWindowBackendMissing
// stays open until a real Mac run passes. --help prints usage.

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/assets/image_io.h"
#include "weftforge/build_info.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/log.h"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/editor_cocoa_wiring90.h"
#include "weftforge/editor/script_runner.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"

namespace {

struct Args {
  std::string project;
  std::string new_project;
  std::string project_name = "Untitled Project";
  std::string script;
  std::string screenshot;
  std::string work_dir = ".";
  std::string source_dir = ".";
  int frames = 6;
  std::uint32_t width = 1280;
  std::uint32_t height = 720;
  bool use_x11 = false;
  bool use_win32 = false;
  bool use_cocoa = false;
  bool help = false;
  bool validation = true;
  float dpi_override = 0.0f;  // >0 overrides window dpi_scale (scripted DPI evidence)
};

Args parse_args(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* fallback) { return i + 1 < argc ? argv[++i] : fallback; };
    if (arg == "--project") args.project = next("");
    else if (arg == "--new-project") args.new_project = next("");
    else if (arg == "--project-name") args.project_name = next("Untitled Project");
    else if (arg == "--script") args.script = next("");
    else if (arg == "--screenshot") args.screenshot = next("");
    else if (arg == "--work-dir") args.work_dir = next(".");
    else if (arg == "--source-dir") args.source_dir = next(".");
    else if (arg == "--frames") args.frames = std::stoi(next("6"));
    else if (arg == "--width") args.width = static_cast<std::uint32_t>(std::stoi(next("1280")));
    else if (arg == "--height") args.height = static_cast<std::uint32_t>(std::stoi(next("720")));
    else if (arg == "--x11") args.use_x11 = true;
    else if (arg == "--win32") args.use_win32 = true;
    else if (arg == "--cocoa") args.use_cocoa = true;
    else if (arg == "--help" || arg == "-h") args.help = true;
    else if (arg == "--dpi") args.dpi_override = std::stof(next("0"));
    else if (arg == "--no-validation") args.validation = false;
  }
  return args;
}

struct PumpContext {
  wf::rhi::Device* device;
  wf::Window* window;
  wf::rhi::SwapchainHandle swapchain;
  wf::editor::EditorApp* app;
  std::uint32_t width;
  std::uint32_t height;
  float dpi_override = 0.0f;
  int presented = 0;
  double total_ms = 0.0;
  bool failed = false;
};

bool pump_frames(PumpContext& ctx, int frames) {
  wf::InputState input;
  for (int i = 0; i < frames && !ctx.failed; ++i) {
    const auto start = std::chrono::steady_clock::now();
    ctx.window->poll_events();
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = ctx.window->drain_events();
    for (const wf::WindowEvent& event : events) {
      input.apply(event);
    }
    const float dpi = ctx.dpi_override > 0.0f ? ctx.dpi_override : ctx.window->dpi_scale();
    if (wf::Status status = ctx.app->frame(*ctx.device, events, input, ctx.width, ctx.height,
                                           dpi, 1.0f / 60.0f);
        !status.ok()) {
      std::printf("EDITOR_FAIL frame: %s\n", status.error().message.c_str());
      ctx.failed = true;
      break;
    }
    auto frame = ctx.device->begin_frame(ctx.swapchain);
    if (!frame.ok()) {
      if (frame.error().code == wf::ErrorCode::Unavailable) {
        auto recreated = ctx.device->recreate_swapchain(ctx.swapchain, ctx.width, ctx.height);
        if (!recreated.ok()) {
          std::printf("EDITOR_FAIL recreate: %s\n", recreated.error().message.c_str());
          ctx.failed = true;
          break;
        }
        frame = ctx.device->begin_frame(ctx.swapchain);
      }
      if (!frame.ok()) {
        std::printf("EDITOR_FAIL begin_frame: %s\n", frame.error().message.c_str());
        ctx.failed = true;
        break;
      }
    }
    wf::rhi::CommandBuffer& cmd = *frame.value().command_buffer;
    cmd.barrier_image(frame.value().image, wf::rhi::ImageLayout::Undefined,
                      wf::rhi::ImageLayout::ColorAttachment);
    if (wf::Status status = ctx.app->render_ui(*ctx.device, cmd, frame.value().image,
                                               frame.value().width, frame.value().height,
                                               static_cast<std::uint32_t>(ctx.presented) % 2);
        !status.ok()) {
      std::printf("EDITOR_FAIL render_ui: %s\n", status.error().message.c_str());
      ctx.failed = true;
      break;
    }
    cmd.barrier_image(frame.value().image, wf::rhi::ImageLayout::ColorAttachment,
                      wf::rhi::ImageLayout::PresentSrc);
    auto present = ctx.device->end_frame(ctx.swapchain);
    if (!present.ok()) {
      std::printf("EDITOR_FAIL present: %s\n", present.error().message.c_str());
      ctx.failed = true;
      break;
    }
    if (present.value() == wf::rhi::PresentResult::RecreateNeeded) {
      auto recreated = ctx.device->recreate_swapchain(ctx.swapchain, ctx.width, ctx.height);
      if (!recreated.ok()) {
        std::printf("EDITOR_FAIL recreate after present: %s\n",
                    recreated.error().message.c_str());
        ctx.failed = true;
        break;
      }
    }
    ctx.presented += 1;
    ctx.total_ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                        .count();
    if (ctx.app->quit_requested() || ctx.window->close_requested()) {
      break;
    }
  }
  return !ctx.failed;
}

void pump_callback(void* context, int frames) {
  pump_frames(*static_cast<PumpContext*>(context), frames);
}

}  // namespace

int main(int argc, char** argv) {
  Args args = parse_args(argc, argv);
  // Backend flags + --help come from the testable
  // cocoa90 data layer (single source of truth).
  const std::vector<std::string> argv_strings(argv + 1, argv + argc);
  const wf::editor::cocoa90::EditorBackendArgs backend_args =
      wf::editor::cocoa90::parse_editor_backend_args(argv_strings);
  args.use_win32 = backend_args.flags.win32;
  args.use_x11 = backend_args.flags.x11;
  args.use_cocoa = backend_args.flags.cocoa;
  args.help = backend_args.help;
  if (args.help) {
    std::printf("%s", wf::editor::cocoa90::editor_usage_text());
    return 0;
  }
  // Backend selection before any device/window work:
  // --cocoa off APPLE (or combined with --win32/--x11)
  // is a named refusal here, never a silent fallback.
  const wf::WindowBackendSelection backend_selection =
      wf::editor::cocoa90::select_editor_backend(backend_args.flags);
  if (!backend_selection.error.empty()) {
    std::printf("EDITOR_FAIL backend: %s\n", backend_selection.error.c_str());
    return 1;
  }
#if defined(__APPLE__)
  if (backend_selection.backend == wf::WindowBackend::Cocoa) {
    // Register the cocoa_window.mm bridge factory with
    // the platform create_window (ADR-0007: platform
    // code never links editor code directly).
    const std::string register_error =
        wf::editor::cocoa90::register_cocoa_window_bridge();
    if (!register_error.empty()) {
      std::printf("EDITOR_FAIL backend: %s\n", register_error.c_str());
      return 1;
    }
  }
#endif
  wf::Logger::instance().set_level(wf::LogLevel::Info);
  std::printf("WEFTFORGE_EDITOR version=%s revision=%s\n", wf::build_info::kVersion,
              wf::build_info::kGitRevision);

  wf::rhi::DeviceDesc device_desc;
  device_desc.isolation_mode = wf::rhi::VulkanIsolationMode::Isolated;  // B118 gate
  device_desc.enable_validation = args.validation;
  auto device = wf::rhi::Device::create(device_desc);
  if (!device.ok()) {
    std::printf("EDITOR_FAIL device: %s\n", device.error().message.c_str());
    return 1;
  }
  wf::WindowDesc window_desc;
  window_desc.title = "WEFTFORGE Editor";
  window_desc.width = args.width;
  window_desc.height = args.height;
  window_desc.backend = backend_selection.backend;
  auto window = wf::create_window(window_desc);
  if (!window.ok()) {
    std::printf("EDITOR_FAIL window: %s\n", window.error().message.c_str());
    return 1;
  }
  auto swapchain = device.value()->create_swapchain(*window.value(), args.width, args.height);
  if (!swapchain.ok()) {
    std::printf("EDITOR_FAIL swapchain: %s\n", swapchain.error().message.c_str());
    return 1;
  }
  const wf::rhi::Format format = device.value()->swapchain_format(swapchain.value());

  wf::editor::EditorApp app;
  // ini layout persistence (ninety-third cut B group):
  // only the real-window backends enable it (versioned
  // layout + ImGui ini siblings under the work dir,
  // version mismatch refused by name, files preserved);
  // the headless/scripted path stays deterministic with
  // io.IniFilename=nullptr. Real-window GUI is
  // NOT_VERIFIED in the headless development VM.
  if (args.use_x11 || args.use_win32 || args.use_cocoa) {
    app.set_layout_ini_config(true, args.work_dir);
  }
  if (wf::Status status = app.init(*device.value(), format); !status.ok()) {
    std::printf("EDITOR_FAIL init: %s\n", status.error().message.c_str());
    return 1;
  }
  if (!args.new_project.empty()) {
    if (wf::Status status = app.new_project(args.new_project, args.project_name); !status.ok()) {
      std::printf("EDITOR_FAIL new_project: %s\n", status.error().message.c_str());
      return 1;
    }
  } else if (!args.project.empty()) {
    if (wf::Status status = app.open_project(args.project); !status.ok()) {
      std::printf("EDITOR_FAIL open_project: %s\n", status.error().message.c_str());
      return 1;
    }
  }

  PumpContext pump{device.value().get(), window.value().get(), swapchain.value(), &app,
                   args.width, args.height, args.dpi_override, 0, 0.0, false};
  // The runner stays alive through the screenshot below: script
  // state (e.g. the minimap demo world) must still be attached
  // when the capture frame renders.
  std::optional<wf::editor::EditorScriptRunner> runner;
  if (!args.script.empty()) {
    auto script_text = wf::fs::read_text_file(args.script);
    if (!script_text.ok()) {
      std::printf("EDITOR_FAIL script read: %s\n", script_text.error().message.c_str());
      return 1;
    }
    runner.emplace(app, *device.value(), args.work_dir, args.source_dir);
    runner->set_frame_pump(&pump_callback, &pump);
    if (!pump_frames(pump, 2)) {
      return 1;
    }
    if (wf::Status status = runner->execute_script(script_text.value()); !status.ok()) {
      std::printf("EDITOR_FAIL script: %s\n", status.error().message.c_str());
      return 1;
    }
    std::printf("script_assertions=%d\n", runner->assertions_passed());
  }
  if (!pump_frames(pump, args.frames)) {
    return 1;
  }
  if (!args.screenshot.empty()) {
    auto image = app.screenshot(*device.value(), args.width, args.height);
    if (!image.ok()) {
      std::printf("EDITOR_FAIL screenshot: %s\n", image.error().message.c_str());
      return 1;
    }
    if (wf::Status status = wf::write_png(args.screenshot, image.value()); !status.ok()) {
      std::printf("EDITOR_FAIL screenshot write: %s\n", status.error().message.c_str());
      return 1;
    }
    std::printf("screenshot=%s\n", args.screenshot.c_str());
  }

  device.value()->wait_idle();
  const std::uint32_t validation_errors = device.value()->validation_error_count();
  std::printf("frames_presented=%d avg_frame_ms=%.2f validation_errors=%u objects=%zu dirty=%d\n",
              pump.presented, pump.presented > 0 ? pump.total_ms / pump.presented : 0.0,
              validation_errors, app.document().object_count(), app.dirty() ? 1 : 0);
  if (validation_errors > 0) {
    std::printf("first_validation_error=%s\n", device.value()->validation_first_error().c_str());
  }
  if (args.use_x11 || args.use_win32 || args.use_cocoa) {
    std::printf("layout_ini=%s\n", app.layout_ini_status().c_str());
  }
  app.shutdown(*device.value());
  device.value()->destroy_swapchain(swapchain.value());
  if (validation_errors > 0) {
    return 2;
  }
  std::printf("WEFTFORGE_EDITOR_OK\n");
  return 0;
}
