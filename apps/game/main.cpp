// WEFTFORGE game runtime entry point (WF-M4-008): title screen,
// multi-center world streaming with FAR HORIZON, standard ESC menu
// on the game UI path, layered world/UI rendering, save/load.
// Headless scripted mode drives the same code paths for acceptance.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/assets/image_io.h"
#include "weftforge/build_info.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/platform/window.h"
#include "weftforge/render/far_horizon.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/runtime/game_ui.h"
#include "weftforge/runtime/layered_presenter.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_instance.h"
#include "weftforge/world/world_save.h"

using namespace wf::world;
using namespace wf::runtime;

namespace {

struct Args {
  std::uint32_t width = 960;
  std::uint32_t height = 540;
  std::uint64_t seed = 20261208;
  double radius = 4000.0;
  int frames = 30;
  std::string script_path;
  std::string out_dir = "game_out";
  std::string settings_path = "game_out/settings.json";
  std::string save_dir = "game_out/save1";
  bool x11 = false;
  bool win32 = false;
};

Args parse_args(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (arg == "--width") args.width = static_cast<std::uint32_t>(std::stoul(next()));
    else if (arg == "--height") args.height = static_cast<std::uint32_t>(std::stoul(next()));
    else if (arg == "--seed") args.seed = std::stoull(next());
    else if (arg == "--radius") args.radius = std::stod(next());
    else if (arg == "--frames") args.frames = std::stoi(next());
    else if (arg == "--script") args.script_path = next();
    else if (arg == "--out") args.out_dir = next();
    else if (arg == "--settings") args.settings_path = next();
    else if (arg == "--save-dir") args.save_dir = next();
    else if (arg == "--x11") args.x11 = true;
    else if (arg == "--win32") args.win32 = true;
  }
  return args;
}

wf::KeyCode parse_key(const std::string& name) {
  for (int i = 0; i < 64; ++i) {
    const auto key = static_cast<wf::KeyCode>(i);
    if (key_name(key) == name) return key;
  }
  return wf::KeyCode::Unknown;
}

struct Game {
  Args args;
  std::unique_ptr<wf::rhi::Device> device;
  std::unique_ptr<wf::Window> window;
  wf::rhi::SwapchainHandle swapchain = wf::rhi::kInvalidHandle;
  LayeredPresenter presenter;
  wf::JobSystem jobs{4};
  ProceduralChunkSource source{20261208};
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  wf::far_horizon::FarHorizonSystem far_horizon;
  GameUi ui;
  InputMapper mapper;
  LinuxJoystickSource gamepad;
  wf::InputState input;

  WorldPosition player{250.0, 0.0, 250.0};
  WorldPosition player_velocity{0.0, 0.0, 0.0};
  float cam_yaw = 0.6f;
  float cam_pitch = 0.42f;
  float cam_distance = 260.0f;
  std::set<ChunkCoord> spawned_chunks;
  std::set<ChunkCoord> resident_prev;
  int frames_presented = 0;
  bool running = true;

  wf::Camera make_camera() {
    instance->floating_origin().set_focus(player);
    const double cx = player.x + std::sin(cam_yaw) * std::cos(cam_pitch) * cam_distance;
    const double cy = 30.0 + std::sin(cam_pitch) * cam_distance;
    const double cz = player.z + std::cos(cam_yaw) * std::cos(cam_pitch) * cam_distance;
    const wf::Vec3 cam = instance->floating_origin().to_render(WorldPosition{cx, cy, cz});
    const wf::Vec3 target = instance->floating_origin().to_render(
        WorldPosition{player.x, 25.0, player.z});
    const wf::Vec3 offset = cam - target;
    wf::Camera camera;
    camera.target = target;
    camera.distance = std::max(offset.length(), 1.0f);
    camera.pitch = std::asin(std::clamp(offset.y / camera.distance, -1.0f, 1.0f));
    camera.yaw = std::atan2(offset.x, offset.z);
    camera.fov_y = 0.7853981f;
    camera.near_plane = 1.0f;
    camera.far_plane = 40000.0f;
    return camera;
  }

  void spawn_new_chunks() {
    const std::vector<ChunkCoord> resident = partition->loaded_chunks();
    const std::set<ChunkCoord> resident_set(resident.begin(), resident.end());
    for (const ChunkCoord& coord : resident) {
      if (resident_prev.count(coord) != 0 || spawned_chunks.count(coord) != 0) continue;
      auto content = partition->chunk_content(coord);
      if (!content) continue;
      for (const GeneratedObject& object : content->objects) {
        auto id = instance->create_object(object.position);
        if (id.ok()) {
          (void)instance->set_state(id.value(), "kind", object.kind);
        }
      }
      spawned_chunks.insert(coord);
    }
    resident_prev = resident_set;
  }

  void update_world(double real_dt) {
    instance->time().advance(real_dt);
    // Player movement on the bound keys while playing (not paused).
    player_velocity = {0.0, 0.0, 0.0};
    if (ui.screen() == Screen::Playing && !ui.world_paused()) {
      const GameSettings& settings = ui.settings();
      const double speed = 60.0;  // m/s
      const double forward_x = -std::sin(cam_yaw);
      const double forward_z = -std::cos(cam_yaw);
      const double right_x = -forward_z;
      const double right_z = forward_x;
      double move_x = 0.0;
      double move_z = 0.0;
      if (input.key_down(settings.bindings[0])) { move_x += forward_x; move_z += forward_z; }
      if (input.key_down(settings.bindings[1])) { move_x -= forward_x; move_z -= forward_z; }
      if (input.key_down(settings.bindings[2])) { move_x -= right_x; move_z -= right_z; }
      if (input.key_down(settings.bindings[3])) { move_x += right_x; move_z += right_z; }
      const double len = std::sqrt(move_x * move_x + move_z * move_z);
      if (len > 0.0) {
        player_velocity = {move_x / len * speed, 0.0, move_z / len * speed};
        player.x += player_velocity.x * real_dt;
        player.z += player_velocity.z * real_dt;
      }
      if (input.mouse_left) {
        cam_yaw -= input.mouse_dx * 0.005f;
        cam_pitch = std::clamp(cam_pitch + input.mouse_dy * 0.005f, 0.05f, 1.4f);
      }
      cam_distance = std::clamp(cam_distance - input.wheel * 20.0f, 40.0f, 1500.0f);
    }
    if (ui.screen() == Screen::Title) {
      cam_yaw += static_cast<float>(real_dt) * 0.05f;  // attract orbit
    }

    LoadCenter player_center;
    player_center.id = 1;
    player_center.kind = LoadCenterKind::Player;
    player_center.position = player;
    player_center.velocity = player_velocity;
    player_center.prediction_seconds = 5.0;
    player_center.radius_m = args.radius;
    player_center.priority = 90;
    LoadCenter teammate;
    teammate.id = 2;
    teammate.kind = LoadCenterKind::Teammate;
    teammate.position = WorldPosition{250.0, 0.0, 2250.0};
    teammate.radius_m = args.radius * 0.6;
    teammate.priority = 60;
    partition->set_load_centers({player_center, teammate});
    partition->update();
    partition->poll_completions();
    spawn_new_chunks();
  }

  wf::Status render_frame() {
    const wf::Camera camera = make_camera();
    wf::Scene& scene = far_horizon.sync(*device, *partition, instance->floating_origin(), camera,
                                        args.width, args.height);
    auto frame = device->begin_frame(swapchain);
    if (!frame.ok()) {
      if (frame.error().code == wf::ErrorCode::Unavailable) {
        auto recreated = device->recreate_swapchain(swapchain, window->width(), window->height());
        if (!recreated.ok()) return recreated.error();
        frame = device->begin_frame(swapchain);
        if (!frame.ok()) return frame.error();
      } else {
        return frame.error();
      }
    }
    auto status = presenter.render_swapchain(
        *device, *frame.value().command_buffer, scene, camera, frame.value().image,
        frame.value().width, frame.value().height,
        [&](UiRenderer& ui_renderer) {
          ui.draw(ui_renderer, static_cast<float>(args.width), static_cast<float>(args.height));
        });
    if (!status.ok()) return status;
    auto present = device->end_frame(swapchain);
    if (!present.ok()) return present.error();
    if (present.value() == wf::rhi::PresentResult::RecreateNeeded) {
      auto recreated = device->recreate_swapchain(swapchain, window->width(), window->height());
      if (!recreated.ok()) return recreated.error();
    }
    ++frames_presented;
    return wf::ok_status();
  }

  wf::Status screenshot(const std::string& name) {
    const wf::Camera camera = make_camera();
    wf::Scene& scene = far_horizon.sync(*device, *partition, instance->floating_origin(), camera,
                                        args.width, args.height);
    auto image = presenter.render_offscreen(
        *device, scene, camera, args.width, args.height, [&](UiRenderer& ui_renderer) {
          ui.draw(ui_renderer, static_cast<float>(args.width), static_cast<float>(args.height));
        });
    if (!image.ok()) return image.error();
    auto status = wf::write_png(args.out_dir + "/" + name + ".png", image.value());
    if (!status.ok()) return status;
    auto world_only = presenter.capture_world_only(*device);
    if (!world_only.ok()) return world_only.error();
    status = wf::write_png(args.out_dir + "/" + name + "_world.png", world_only.value());
    if (!status.ok()) return status;
    std::printf("screenshot=%s\n", name.c_str());
    return wf::ok_status();
  }

  wf::Status run_frame(const UiInputFrame& ui_input, double real_dt) {
    ui.update(ui_input, instance->time(), static_cast<float>(args.width),
              static_cast<float>(args.height));
    if (ui.quit_requested()) running = false;
    update_world(real_dt);
    return render_frame();
  }

  wf::Status run_script(const std::string& path) {
    auto text = wf::fs::read_text_file(path);
    if (!text.ok()) return text.error();
    std::istringstream stream(text.value());
    std::string line;
    float mouse_x = 0.0f;
    float mouse_y = 0.0f;
    while (std::getline(stream, line) && running) {
      std::istringstream tokens(line);
      std::string command;
      if (!(tokens >> command) || command[0] == '#') continue;
      UiInputFrame frame_input;
      frame_input.mouse_active = true;
      frame_input.mouse_x = mouse_x;
      frame_input.mouse_y = mouse_y;
      if (command == "frames") {
        int count = 1;
        tokens >> count;
        for (int i = 0; i < count && running; ++i) {
          auto status = run_frame(frame_input, 1.0 / 60.0);
          if (!status.ok()) return status;
        }
      } else if (command == "start" || command == "confirm") {
        frame_input.confirm = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "esc") {
        frame_input.pause_toggle = true;
        frame_input.cancel = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "up") {
        frame_input.up = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "down") {
        frame_input.down = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "left") {
        frame_input.left = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "right") {
        frame_input.right = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "cancel") {
        frame_input.cancel = true;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "key") {
        std::string name;
        tokens >> name;
        ui.update_key(parse_key(name));
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "mouse") {
        tokens >> mouse_x >> mouse_y;
        frame_input.mouse_x = mouse_x;
        frame_input.mouse_y = mouse_y;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "click") {
        frame_input.mouse_click = true;
        frame_input.confirm = false;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "move") {
        double dx = 0.0;
        double dz = 0.0;
        tokens >> dx >> dz;
        player.x += dx;
        player.z += dz;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "screenshot") {
        std::string name;
        tokens >> name;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
        status = screenshot(name);
        if (!status.ok()) return status;
      } else if (command == "save") {
        frame_input.confirm = false;
        auto status = run_frame(frame_input, 1.0 / 60.0);
        if (!status.ok()) return status;
      } else if (command == "quit") {
        running = false;
      } else {
        return wf::make_error(wf::ErrorCode::ParseError, "unknown script command: " + command);
      }
    }
    return wf::ok_status();
  }
};

}  // namespace

int main(int argc, char** argv) {
  Game game;
  game.args = parse_args(argc, argv);
  const Args& args = game.args;
  std::printf("WEFTFORGE_GAME version=%s revision=%s seed=%llu shipping=%d\n",
              wf::build_info::kVersion, wf::build_info::kGitRevision,
              static_cast<unsigned long long>(args.seed),
#ifdef WF_SHIPPING
              1
#else
              0
#endif
  );

  wf::WindowDesc window_desc;
  window_desc.title = "WEFTFORGE";
  window_desc.width = args.width;
  window_desc.height = args.height;
  window_desc.backend = args.win32 ? wf::WindowBackend::Win32
                          : args.x11 ? wf::WindowBackend::X11
                                     : wf::WindowBackend::Headless;
  auto window = wf::create_window(window_desc);
  if (!window.ok()) {
    std::printf("GAME_FAIL window: %s\n", window.error().message.c_str());
    return 1;
  }
  game.window = std::move(window.value());

  wf::rhi::DeviceDesc device_desc;
  device_desc.isolation_mode = wf::rhi::VulkanIsolationMode::Isolated;  // B118 gate
  device_desc.enable_validation = true;
  auto device = wf::rhi::Device::create(device_desc);
  if (!device.ok()) {
    std::printf("GAME_FAIL device: %s\n", device.error().message.c_str());
    return 1;
  }
  game.device = std::move(device.value());
  auto swapchain = game.device->create_swapchain(*game.window, args.width, args.height);
  if (!swapchain.ok()) {
    std::printf("GAME_FAIL swapchain: %s\n", swapchain.error().message.c_str());
    return 1;
  }
  game.swapchain = swapchain.value();
  const wf::rhi::Format format = game.device->swapchain_format(game.swapchain);
  auto status = game.presenter.init(*game.device, format);
  if (!status.ok()) {
    std::printf("GAME_FAIL presenter: %s\n", status.error().message.c_str());
    return 1;
  }

  game.source = ProceduralChunkSource(args.seed);
  game.jobs.start();
  PartitionConfig config;
  config.max_loaded_chunks = 2048;
  config.max_bytes = 512u << 20;
  game.partition = std::make_unique<WorldPartition>(game.jobs, game.source, config);
  game.instance = WorldInstance::create("weftforge-world", args.seed);
  game.partition->set_dirty_hooks(
      [&game](ChunkCoord coord) { return game.instance->chunk_dirty(coord); },
      [&game](ChunkCoord coord) -> wf::Status {
        auto saved = save_chunk(*game.instance, game.args.save_dir, coord);
        if (!saved.ok()) return saved.error();
        game.instance->clear_dirty(coord);
        return wf::ok_status();
      });

  wf::fs::ensure_directory(args.out_dir);
  std::string settings_warning;
  game.ui.set_settings(load_settings(args.settings_path, &settings_warning));
  if (!settings_warning.empty()) {
    std::printf("settings_warning=%s\n", settings_warning.c_str());
  }
  game.ui.set_settings_path(args.settings_path);
  game.ui.set_pause_policy(PausePolicy::SinglePlayerPause);
  GameUiCallbacks callbacks;
  callbacks.on_save = [&game]() -> wf::Status {
    auto saved = save_world(*game.instance, game.args.save_dir, game.partition->loaded_chunks());
    if (!saved.ok()) return saved.error();
    for (const ChunkCoord& coord : game.partition->loaded_chunks()) {
      game.instance->clear_dirty(coord);
    }
    return wf::ok_status();
  };
  callbacks.on_load = [&game]() -> wf::Status {
    auto loaded = load_world(game.args.save_dir);
    if (!loaded.ok()) return loaded.error();
    game.instance = std::move(loaded.value());
    game.spawned_chunks.clear();
    auto manifest = read_chunk_manifest(game.args.save_dir);
    if (manifest.ok()) {
      for (const ChunkManifestEntry& entry : manifest.value()) {
        game.spawned_chunks.insert(entry.coord);
      }
    }
    game.resident_prev.clear();
    return wf::ok_status();
  };
  callbacks.on_quit = [&game]() { game.running = false; };
  game.ui.set_callbacks(std::move(callbacks));

  // Initial streaming settle so the title screen shows the world.
  game.update_world(1.0 / 60.0);
  if (!game.jobs.wait_idle(30.0)) {
    std::printf("GAME_FAIL initial streaming\n");
    return 1;
  }
  game.partition->poll_completions();
  game.spawn_new_chunks();

  if (!args.script_path.empty()) {
    status = game.run_script(args.script_path);
    if (!status.ok()) {
      std::printf("GAME_FAIL script: %s\n", status.error().message.c_str());
      return 1;
    }
  } else {
    for (int i = 0; i < args.frames && game.running; ++i) {
      game.window->poll_events();
      game.input.begin_frame();
      for (const wf::WindowEvent& event : game.window->drain_events()) {
        game.input.apply(event);
        if (event.type == wf::WindowEventType::KeyPressed) game.ui.update_key(event.key);
        if (event.type == wf::WindowEventType::CloseRequested) game.running = false;
      }
      GamepadState pad;
      game.gamepad.poll(pad);
      UiInputFrame frame_input = game.mapper.map(game.input, pad);
      status = game.run_frame(frame_input, 1.0 / 60.0);
      if (!status.ok()) {
        std::printf("GAME_FAIL frame: %s\n", status.error().message.c_str());
        return 1;
      }
    }
    status = game.screenshot("game_title");
    if (!status.ok()) {
      std::printf("GAME_FAIL screenshot: %s\n", status.error().message.c_str());
      return 1;
    }
  }

  const PartitionStats stats = game.partition->stats();
  std::printf(
      "GAME_OK frames=%d screen=%d objects=%zu chunks_loaded=%zu loads=%llu unloads=%llu "
      "game_seconds=%.2f validation_errors=%llu\n",
      game.frames_presented, static_cast<int>(game.ui.screen()), game.instance->object_count(),
      stats.loaded, static_cast<unsigned long long>(stats.total_loads),
      static_cast<unsigned long long>(stats.total_unloads),
      game.instance->time().game_seconds(),
      static_cast<unsigned long long>(game.device->validation_error_count()));
  if (game.device->validation_error_count() > 0) {
    std::printf("validation_first_error=%s\n", game.device->validation_first_error().c_str());
  }

  game.presenter.shutdown(*game.device);
  game.far_horizon.shutdown(*game.device);
  game.device->destroy_swapchain(game.swapchain);
  game.jobs.stop();
  return game.device->validation_error_count() == 0 ? 0 : 2;
}
