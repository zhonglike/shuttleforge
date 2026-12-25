// WEFTFORGE Win32 acceptance program (WF-M6-021, stage 6
// WIN-NODE-005). Scripted real-window lifecycle + Forward+ /
// LIGHT FX rendering on the Win32 backend, with named gate
// lines (W6-G1..G8) for evidence collection on the Windows
// node. Windows-only; other platforms print a named refusal.
//
// Usage: weftforge_win32_acceptance [--width N] [--height N]
//        [--hold-seconds N] [--out-dir DIR]
// During the hold phase the program prints
// READY_FOR_SCREENSHOT with the window rectangle so an
// external capture (tools/win32_capture.ps1) can record the
// visible window pixels (A6 evidence).

#include <cstdio>
#include <cstring>
#include <string>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "weftforge/assets/image_io.h"
#include "weftforge/platform/window.h"
#include "weftforge/render/debug_draw.h"
#include "weftforge/render/forward_plus.h"
#include "weftforge/render/light_fx.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace {

#if defined(_WIN32)
struct Args {
  std::uint32_t width = 1280;
  std::uint32_t height = 720;
  int hold_seconds = 20;
  std::string out_dir = ".";
};

Args parse_args(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
    if (arg == "--width") args.width = static_cast<std::uint32_t>(std::stoul(next()));
    else if (arg == "--height") args.height = static_cast<std::uint32_t>(std::stoul(next()));
    else if (arg == "--hold-seconds") args.hold_seconds = std::stoi(next());
    else if (arg == "--out-dir") args.out_dir = next();
  }
  return args;
}

int g_failures = 0;

void gate(const char* id, bool ok, const std::string& detail) {
  std::printf("%s %s %s\n", ok ? "GATE_PASS" : "GATE_FAIL", id, detail.c_str());
  std::fflush(stdout);
  if (!ok) ++g_failures;
}

#endif  // _WIN32

}  // namespace

int main(int argc, char** argv) {
#if !defined(_WIN32)
  (void)argc;
  (void)argv;
  std::printf("ACCEPTANCE_REFUSED Win32 acceptance requires Windows\n");
  return 2;
#else
  const Args args = parse_args(argc, argv);

  DWORD session_id = 0;
  ProcessIdToSessionId(GetCurrentProcessId(), &session_id);
  std::printf("SESSION id=%lu interactive=%s\n", static_cast<unsigned long>(session_id),
              session_id != 0 ? "yes" : "no(session0)");

  wf::rhi::DeviceDesc device_desc;
  device_desc.enable_validation = true;
  device_desc.application_name = "WEFTFORGE Win32 Acceptance";
  auto device = wf::rhi::Device::create(device_desc);
  if (!device.ok()) {
    std::printf("ACCEPTANCE_FAIL device: %s\n", device.error().message.c_str());
    return 1;
  }
  std::printf("DEVICE name=%s driver=%s validation=%s\n", device.value()->info().name.c_str(),
              device.value()->info().driver_name.c_str(),
              device.value()->validation_enabled() ? "on" : "off");

  wf::WindowDesc window_desc;
  window_desc.backend = wf::WindowBackend::Win32;
  window_desc.title = "WEFTFORGE Win32 Acceptance";
  window_desc.width = args.width;
  window_desc.height = args.height;
  auto window = wf::create_window(window_desc);
  if (!window.ok()) {
    std::printf("ACCEPTANCE_FAIL window: %s\n", window.error().message.c_str());
    return 1;
  }
  auto& win = *window.value();
  std::uint32_t display_w = 0;
  std::uint32_t display_h = 0;
  win.display_size(&display_w, &display_h);
  gate("W6-G1", win.visible() && win.width() == args.width && win.height() == args.height &&
                    win.dpi_scale() > 0.0f && display_w > 0,
       "visible=" + std::to_string(win.visible() ? 1 : 0) + " client=" +
           std::to_string(win.width()) + "x" + std::to_string(win.height()) +
           " dpi_scale=" + std::to_string(win.dpi_scale()) + " display=" +
           std::to_string(display_w) + "x" + std::to_string(display_h));

  auto swapchain = device.value()->create_swapchain(win, win.width(), win.height());
  if (!swapchain.ok()) {
    std::printf("ACCEPTANCE_FAIL swapchain: %s\n", swapchain.error().message.c_str());
    return 1;
  }
  std::uint32_t extent_w = 0;
  std::uint32_t extent_h = 0;
  device.value()->swapchain_extent(swapchain.value(), &extent_w, &extent_h);
  gate("W6-G2-extent", extent_w == win.width() && extent_h == win.height(),
       "swapchain=" + std::to_string(extent_w) + "x" + std::to_string(extent_h) +
           " client=" + std::to_string(win.width()) + "x" + std::to_string(win.height()));

  auto scene = wf::make_test_scene(*device.value());
  if (!scene.ok()) {
    std::printf("ACCEPTANCE_FAIL scene: %s\n", scene.error().message.c_str());
    return 1;
  }
  wf::render::ForwardPlusRenderer renderer;
  const auto grid = wf::render::forward_plus_budget(wf::render::QualityTier::L1).grid;
  if (auto status = renderer.init(*device.value(),
                                  device.value()->swapchain_format(swapchain.value()), grid);
      !status.ok()) {
    std::printf("ACCEPTANCE_FAIL renderer init: %s\n", status.error().message.c_str());
    return 1;
  }
  wf::render::LightFxSettings fx;
  fx.enabled = true;
  fx.bloom.threshold = 0.7f;
  fx.bloom.intensity = 0.8f;
  fx.volumetrics.density = 0.015f;
  fx.volumetrics.height_falloff = 0.02f;
  fx.flare.enabled = true;
  renderer.set_light_fx(fx);
  wf::render::LightFxEnvironment env;
  env.sun_direction_to_light = scene.value().directional_light.direction_to_light;
  env.fog_density = 0.015f;
  renderer.set_light_fx_environment(env);

  wf::render::DebugDrawList debug;
  debug.begin_frame(0.0);
  debug.box({0, 0.75f, 0}, {1.0f, 1.0f, 1.0f}, {0, 1, 1, 1},
            wf::render::DebugCategory::Physics);
  debug.sphere({2.5f, 1.0f, 0}, 0.8f, {1, 1, 0, 1}, 32, wf::render::DebugCategory::World);
  debug.arrow({-3, 0.2f, 0}, {-1, 1.5f, 0}, {1, 0, 0, 1},
              wf::render::DebugCategory::Gameplay);
  const wf::Camera& camera = scene.value().camera;
  const wf::Vec3 forward = (camera.target - camera.position()).normalized();
  const wf::Vec3 right = forward.cross({0, 1, 0}).normalized();
  const wf::Vec3 up = right.cross(forward).normalized();
  debug.text({-2.5f, 2.2f, 0}, 0.35f, "WEFT WIN32", {1, 1, 1, 1}, right, up,
             wf::render::DebugCategory::LightFx, wf::render::DebugDepthMode::Overlay);
  renderer.set_debug_draw(&debug);

  std::uint32_t frame_slot = 0;
  auto render_present = [&]() -> bool {
    auto frame = device.value()->begin_frame(swapchain.value());
    if (!frame.ok()) {
      std::printf("begin_frame failed: %s\n", frame.error().message.c_str());
      return false;
    }
    const float clear_color[4] = {0.08f, 0.09f, 0.11f, 1.0f};
    auto status = renderer.render(*device.value(), *frame.value().command_buffer, scene.value(),
                                  scene.value().camera, frame.value().image, frame.value().width,
                                  frame.value().height, frame_slot++ % 2, clear_color);
    if (!status.ok()) {
      std::printf("render failed: %s\n", status.error().message.c_str());
      return false;
    }
    frame.value().command_buffer->barrier_image(frame.value().image,
                                                wf::rhi::ImageLayout::ColorAttachment,
                                                wf::rhi::ImageLayout::PresentSrc);
    auto present = device.value()->end_frame(swapchain.value());
    if (!present.ok()) {
      std::printf("present failed: %s\n", present.error().message.c_str());
      return false;
    }
    if (present.value() == wf::rhi::PresentResult::RecreateNeeded) {
      auto recreated =
          device.value()->recreate_swapchain(swapchain.value(), win.width(), win.height());
      if (!recreated.ok()) {
        std::printf("recreate failed: %s\n", recreated.error().message.c_str());
        return false;
      }
    }
    return true;
  };

  // L0-L4 tier sweep on the Win32 swapchain (W6-G7).
  bool tiers_ok = true;
  for (int tier_index = 0; tier_index <= 4; ++tier_index) {
    renderer.set_tier(static_cast<wf::render::QualityTier>(tier_index));
    renderer.set_light_fx(wf::render::light_fx_apply_tier(
        fx, static_cast<wf::render::QualityTier>(tier_index)));
    if (!render_present()) tiers_ok = false;
    std::printf("TIER L%d presented\n", tier_index);
  }
  renderer.set_tier(wf::render::QualityTier::L1);
  renderer.set_light_fx(fx);
  gate("W6-G7-tiers", tiers_ok && device.value()->validation_error_count() == 0,
       "L0-L4 presented, validation_errors=" +
           std::to_string(device.value()->validation_error_count()));

  // Offscreen readback PNG (pixel evidence).
  auto offscreen =
      renderer.render_offscreen(*device.value(), scene.value(), scene.value().camera, 1280, 720);
  bool png_ok = false;
  if (offscreen.ok()) {
    const std::string png_path = args.out_dir + "/win32_acceptance_offscreen.png";
    png_ok = wf::write_png(png_path, offscreen.value()).ok();
    std::printf("OFFSCREEN_PNG %s ok=%d\n", png_path.c_str(), png_ok ? 1 : 0);
  }
  gate("W6-G7-png", png_ok, "offscreen readback PNG written");

  // Resize (W6-G2).
  bool resize_ok = win.set_size(1024, 700);
  for (int i = 0; i < 200 && win.width() != 1024; ++i) {
    win.poll_events();
    win.drain_events();
    Sleep(5);
  }
  resize_ok = resize_ok && win.width() == 1024 && win.height() == 700;
  if (resize_ok) {
    auto recreated = device.value()->recreate_swapchain(swapchain.value(), 1024, 700);
    resize_ok = recreated.ok();
    if (resize_ok) {
      device.value()->swapchain_extent(swapchain.value(), &extent_w, &extent_h);
      resize_ok = extent_w == 1024 && extent_h == 700 && render_present();
    }
  }
  gate("W6-G2", resize_ok, "resize to 1024x700, swapchain==client, presented");

  // Minimize / restore (W6-G3).
  bool minimize_ok = win.set_minimized(true);
  for (int i = 0; i < 200 && !win.minimized(); ++i) {
    win.poll_events();
    win.drain_events();
    Sleep(5);
  }
  minimize_ok = minimize_ok && win.minimized() && !win.visible();
  auto minimized_recreate =
      device.value()->recreate_swapchain(swapchain.value(), win.width(), win.height());
  std::printf("MINIMIZED_RECREATE ok=%d err=%s\n", minimized_recreate.ok() ? 1 : 0,
              minimized_recreate ? "" : minimized_recreate.error().message.c_str());
  bool restore_ok = win.set_minimized(false);
  for (int i = 0; i < 200 && win.minimized(); ++i) {
    win.poll_events();
    win.drain_events();
    Sleep(5);
  }
  restore_ok = restore_ok && !win.minimized() && win.visible();
  if (restore_ok) {
    auto recreated =
        device.value()->recreate_swapchain(swapchain.value(), win.width(), win.height());
    restore_ok = recreated.ok() && render_present();
  }
  gate("W6-G3", minimize_ok && restore_ok,
       "minimize named state, restore recreates and presents");

  // Hold phase for external screenshot capture (W6-G8/A6).
  RECT window_rect{};
  GetWindowRect(static_cast<HWND>(win.native_window()), &window_rect);
  std::printf("READY_FOR_SCREENSHOT rect=%ld,%ld,%ld,%ld hold_seconds=%d\n",
              static_cast<long>(window_rect.left), static_cast<long>(window_rect.top),
              static_cast<long>(window_rect.right), static_cast<long>(window_rect.bottom),
              args.hold_seconds);
  std::fflush(stdout);
  const DWORD hold_start = GetTickCount();
  while (static_cast<int>(GetTickCount() - hold_start) < args.hold_seconds * 1000) {
    win.poll_events();
    win.drain_events();
    if (!win.minimized() && win.visible()) {
      render_present();
    }
    Sleep(16);
  }
  std::printf("HOLD_DONE\n");

  // Close + recreate (W6-G4).
  bool close_ok = win.request_close();
  bool saw_close = false;
  for (int i = 0; i < 200 && !saw_close; ++i) {
    win.poll_events();
    for (const auto& event : win.drain_events()) {
      if (event.type == wf::WindowEventType::CloseRequested) saw_close = true;
    }
    Sleep(5);
  }
  close_ok = close_ok && saw_close && win.close_requested();
  device.value()->wait_idle();
  device.value()->destroy_swapchain(swapchain.value());
  window.value().reset();
  auto recreated_window = wf::create_window(window_desc);
  bool recreate_ok = recreated_window.ok() && recreated_window.value()->visible();
  if (recreate_ok) {
    auto recreated_swapchain = device.value()->create_swapchain(
        *recreated_window.value(), recreated_window.value()->width(),
        recreated_window.value()->height());
    recreate_ok = recreated_swapchain.ok();
    if (recreate_ok) {
      device.value()->wait_idle();
      device.value()->destroy_swapchain(recreated_swapchain.value());
    }
  }
  gate("W6-G4", close_ok && recreate_ok, "close event, destroy, recreate window+swapchain");

  renderer.set_debug_draw(nullptr);
  renderer.shutdown(*device.value());
  scene.value().release_gpu(*device.value());
  device.value()->wait_idle();
  gate("W6-G7-validation", device.value()->validation_error_count() == 0,
       "validation_errors=" + std::to_string(device.value()->validation_error_count()) +
           " first=" + device.value()->validation_first_error());

  std::printf(g_failures == 0 ? "ACCEPTANCE_PASS\n" : "ACCEPTANCE_FAIL failures=%d\n",
              g_failures);
  return g_failures == 0 ? 0 : 1;
#endif
}
