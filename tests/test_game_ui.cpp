#include <cmath>
#include <filesystem>

#ifdef _WIN32
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/render/mipmaps.h"
#include "weftforge/runtime/game_ui.h"
#include "weftforge/runtime/layered_presenter.h"
#include "weftforge/scene/scene.h"

using namespace wf::runtime;
using wf::world::ClockDomain;
using wf::world::TimeSystem;

namespace {

std::filesystem::path temp_dir(const std::string& name) {
  // Per-process directory (WORLD-B-A01 test isolation).
  auto dir = std::filesystem::temp_directory_path() /
             ("wf_game_ui_" + name + "_" +
              std::to_string(static_cast<long long>(::getpid())));
  std::error_code ec;
  std::filesystem::remove_all(dir, ec);
  std::filesystem::create_directories(dir);
  return dir;
}

UiInputFrame input_down() {
  UiInputFrame input;
  input.down = true;
  return input;
}
UiInputFrame input_up() {
  UiInputFrame input;
  input.up = true;
  return input;
}
UiInputFrame input_confirm() {
  UiInputFrame input;
  input.confirm = true;
  return input;
}
UiInputFrame input_esc() {
  UiInputFrame input;
  input.pause_toggle = true;
  input.cancel = true;
  return input;
}
UiInputFrame input_right() {
  UiInputFrame input;
  input.right = true;
  return input;
}

GameUi make_ui(const std::filesystem::path& settings_path) {
  GameUi ui;
  ui.set_settings_path(settings_path.string());
  return ui;
}

void start_game(GameUi& ui, TimeSystem& time) {
  ui.update(input_confirm(), time, 800, 600);
  REQUIRE(ui.screen() == Screen::Playing);
}

std::size_t count_accent_pixels(const wf::RenderedImage& image) {
  // UI accent (0.25, 0.75, 1.0) -> approx (64, 191, 255).
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < image.rgba.size(); i += 4) {
    const int r = image.rgba[i];
    const int g = image.rgba[i + 1];
    const int b = image.rgba[i + 2];
    if (std::abs(r - 64) < 24 && std::abs(g - 191) < 24 && std::abs(b - 255) < 24) {
      ++count;
    }
  }
  return count;
}

}  // namespace

TEST_CASE("settings persist and reload exactly", "[unit][game_ui]") {
  const auto dir = temp_dir("settings");
  const auto path = (dir / "settings.json").string();
  GameSettings settings;
  settings.game_speed = 60.0;
  settings.master_volume = 35;
  settings.subtitles = false;
  settings.ui_scale = 1.25;
  settings.resolution_scale = 0.75;
  settings.vsync = false;
  settings.bindings[0] = wf::KeyCode::E;
  REQUIRE(save_settings(settings, path).ok());

  std::string warning;
  const GameSettings loaded = load_settings(path, &warning);
  REQUIRE(warning.empty());
  REQUIRE(loaded.game_speed == 60.0);
  REQUIRE(loaded.master_volume == 35);
  REQUIRE(loaded.subtitles == false);
  REQUIRE(loaded.ui_scale == 1.25);
  REQUIRE(loaded.resolution_scale == 0.75);
  REQUIRE(loaded.vsync == false);
  REQUIRE(loaded.bindings[0] == wf::KeyCode::E);
  std::filesystem::remove_all(dir);
}

TEST_CASE("corrupt settings fall back to defaults with a named warning", "[unit][game_ui]") {
  const auto dir = temp_dir("corrupt");
  const auto path = (dir / "settings.json").string();
  REQUIRE(wf::fs::write_text_file_atomic(path, "{not json").ok());
  std::string warning;
  const GameSettings loaded = load_settings(path, &warning);
  REQUIRE(!warning.empty());
  REQUIRE(loaded.game_speed == 12.0);
  REQUIRE(loaded.master_volume == 80);

  std::string missing_warning;
  const GameSettings missing = load_settings((dir / "nope.json").string(), &missing_warning);
  REQUIRE(missing_warning.empty());
  REQUIRE(missing.game_speed == 12.0);
  std::filesystem::remove_all(dir);
}

TEST_CASE("ESC menu pauses game clocks but not audio or network", "[unit][game_ui]") {
  const auto dir = temp_dir("pause");
  GameUi ui = make_ui(dir / "settings.json");
  TimeSystem time;
  start_game(ui, time);
  REQUIRE(time.game_rate() == Catch::Approx(12.0));

  ui.update(input_esc(), time, 800, 600);
  REQUIRE(ui.screen() == Screen::Pause);
  REQUIRE(ui.world_paused());
  REQUIRE(time.paused(ClockDomain::Game));
  REQUIRE(time.paused(ClockDomain::Simulation));
  REQUIRE(time.paused(ClockDomain::Animation));
  REQUIRE(time.paused(ClockDomain::Cinematic));
  REQUIRE(!time.paused(ClockDomain::Audio));
  REQUIRE(!time.paused(ClockDomain::Network));
  REQUIRE(!time.paused(ClockDomain::Real));

  const double game_before = time.game_seconds();
  const double real_before = time.seconds(ClockDomain::Real);
  time.advance(2.0);
  REQUIRE(time.game_seconds() == Catch::Approx(game_before));
  REQUIRE(time.seconds(ClockDomain::Real) > real_before);

  ui.update(input_confirm(), time, 800, 600);  // Continue
  REQUIRE(ui.screen() == Screen::Playing);
  REQUIRE(!time.paused(ClockDomain::Game));
  time.advance(1.0);
  REQUIRE(time.game_seconds() > game_before);
  std::filesystem::remove_all(dir);
}

TEST_CASE("online pause policy never pauses world clocks", "[unit][game_ui]") {
  const auto dir = temp_dir("online");
  GameUi ui = make_ui(dir / "settings.json");
  ui.set_pause_policy(PausePolicy::OnlineNoPause);
  TimeSystem time;
  start_game(ui, time);
  ui.update(input_esc(), time, 800, 600);
  REQUIRE(ui.screen() == Screen::Pause);
  REQUIRE(!ui.world_paused());
  REQUIRE(!time.paused(ClockDomain::Game));
  const double before = time.game_seconds();
  time.advance(1.0);
  REQUIRE(time.game_seconds() > before);
  std::filesystem::remove_all(dir);
}

TEST_CASE("menu navigation wraps and settings apply + persist", "[unit][game_ui]") {
  const auto dir = temp_dir("nav");
  const auto path = dir / "settings.json";
  GameUi ui = make_ui(path);
  TimeSystem time;
  ui.update(input_up(), time, 800, 600);  // wraps to Quit
  REQUIRE(ui.selection() == 2);
  ui.update(input_down(), time, 800, 600);  // wraps to Start
  REQUIRE(ui.selection() == 0);
  start_game(ui, time);
  ui.update(input_esc(), time, 800, 600);
  ui.update(input_down(), time, 800, 600);
  ui.update(input_down(), time, 800, 600);
  ui.update(input_down(), time, 800, 600);  // Settings
  REQUIRE(ui.selection() == 3);
  ui.update(input_confirm(), time, 800, 600);
  REQUIRE(ui.screen() == Screen::Settings);
  ui.update(input_right(), time, 800, 600);  // speed 12 -> 60
  REQUIRE(ui.settings().game_speed == 60.0);
  time.advance(1.0);  // ramp completes
  REQUIRE(time.target_rate(ClockDomain::Game) == Catch::Approx(60.0));
  UiInputFrame cancel;
  cancel.cancel = true;
  ui.update(cancel, time, 800, 600);  // back to Pause, persists
  REQUIRE(ui.screen() == Screen::Pause);
  const GameSettings loaded = load_settings(path.string());
  REQUIRE(loaded.game_speed == 60.0);
  std::filesystem::remove_all(dir);
}

TEST_CASE("save and load callbacks report named outcomes", "[unit][game_ui]") {
  const auto dir = temp_dir("callbacks");
  GameUi ui = make_ui(dir / "settings.json");
  bool saved = false;
  GameUiCallbacks callbacks;
  callbacks.on_save = [&]() {
    saved = true;
    return wf::ok_status();
  };
  callbacks.on_load = []() {
    return wf::make_error(wf::ErrorCode::NotFound, "no save in slot 1");
  };
  ui.set_callbacks(callbacks);
  TimeSystem time;
  start_game(ui, time);
  ui.update(input_esc(), time, 800, 600);
  ui.update(input_down(), time, 800, 600);  // Save Game
  ui.update(input_confirm(), time, 800, 600);
  REQUIRE(saved);
  REQUIRE(ui.message() == "Game saved.");
  ui.update(input_down(), time, 800, 600);  // Load Game
  ui.update(input_confirm(), time, 800, 600);
  REQUIRE(ui.message().find("Load failed") != std::string::npos);
  REQUIRE(ui.message().find("no save in slot 1") != std::string::npos);
  std::filesystem::remove_all(dir);
}

TEST_CASE("mouse hover and click activate menu items", "[unit][game_ui]") {
  const auto dir = temp_dir("mouse");
  GameUi ui = make_ui(dir / "settings.json");
  bool saved = false;
  GameUiCallbacks callbacks;
  callbacks.on_save = [&]() {
    saved = true;
    return wf::ok_status();
  };
  ui.set_callbacks(callbacks);
  TimeSystem time;
  start_game(ui, time);
  ui.update(input_esc(), time, 800, 600);
  const UiLayout layout = ui.compute_layout(800, 600);
  REQUIRE(layout.items.size() == 6);
  const MenuItemRect& save_rect = layout.items[1];
  UiInputFrame hover;
  hover.mouse_active = true;
  hover.mouse_x = save_rect.x + save_rect.w * 0.5f;
  hover.mouse_y = save_rect.y + save_rect.h * 0.5f;
  ui.update(hover, time, 800, 600);
  REQUIRE(ui.selection() == 1);
  UiInputFrame click = hover;
  click.mouse_click = true;
  ui.update(click, time, 800, 600);
  REQUIRE(saved);
  std::filesystem::remove_all(dir);
}

TEST_CASE("gamepad input maps with edge detection", "[unit][game_ui]") {
  InputMapper mapper;
  wf::InputState state;
  InjectedGamepadSource source;
  GamepadState pad;
  pad.connected = true;
  pad.buttons[0] = true;  // A
  source.set_state(pad);
  GamepadState polled;
  REQUIRE(source.poll(polled));
  UiInputFrame first = mapper.map(state, polled);
  REQUIRE(first.confirm);
  UiInputFrame second = mapper.map(state, polled);
  REQUIRE(!second.confirm);  // held button does not repeat

  pad.buttons[0] = false;
  pad.buttons[13] = true;  // dpad down
  source.set_state(pad);
  REQUIRE(source.poll(polled));
  UiInputFrame down = mapper.map(state, polled);
  REQUIRE(down.down);
}

TEST_CASE("controls rebinding captures keys and persists", "[unit][game_ui]") {
  const auto dir = temp_dir("rebind");
  const auto path = dir / "settings.json";
  GameUi ui = make_ui(path);
  TimeSystem time;
  start_game(ui, time);
  ui.update(input_esc(), time, 800, 600);
  for (int i = 0; i < 4; ++i) ui.update(input_down(), time, 800, 600);  // Controls
  ui.update(input_confirm(), time, 800, 600);
  REQUIRE(ui.screen() == Screen::Controls);
  ui.update(input_confirm(), time, 800, 600);  // capture Move Forward
  REQUIRE(ui.capturing_key());
  ui.update_key(wf::KeyCode::E);
  REQUIRE(!ui.capturing_key());
  REQUIRE(ui.settings().bindings[0] == wf::KeyCode::E);
  const GameSettings loaded = load_settings(path.string());
  REQUIRE(loaded.bindings[0] == wf::KeyCode::E);

  ui.update(input_confirm(), time, 800, 600);  // capture again
  REQUIRE(ui.capturing_key());
  ui.update_key(wf::KeyCode::Escape);  // cancel capture
  REQUIRE(!ui.capturing_key());
  REQUIRE(ui.settings().bindings[0] == wf::KeyCode::E);
  std::filesystem::remove_all(dir);
}

TEST_CASE("layered rendering keeps UI pixels out of the world capture", "[integration][game_ui]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto device = std::move(created.value());
  auto scene = wf::make_test_scene(*device);
  REQUIRE(scene.ok());

  LayeredPresenter presenter;
  REQUIRE(presenter.init(*device, wf::rhi::Format::R8G8B8A8_UNORM).ok());

  const auto dir = temp_dir("layered");
  GameUi ui = make_ui(dir / "settings.json");
  TimeSystem time;
  start_game(ui, time);
  ui.update(input_esc(), time, 640, 360);  // pause menu visible
  REQUIRE(ui.screen() == Screen::Pause);

  wf::Camera camera;
  camera.target = {0.0f, 0.5f, 0.0f};
  camera.distance = 8.0f;
  camera.pitch = 0.35f;
  camera.yaw = 0.6f;
  camera.far_plane = 200.0f;
  auto composite = presenter.render_offscreen(*device, scene.value(), camera, 640, 360,
                                              [&](UiRenderer& renderer) {
                                                ui.draw(renderer, 640, 360);
                                              });
  REQUIRE(composite.ok());
  auto world_only = presenter.capture_world_only(*device);
  REQUIRE(world_only.ok());

  const std::size_t composite_accent = count_accent_pixels(composite.value());
  const std::size_t world_accent = count_accent_pixels(world_only.value());
  INFO("composite accent=" << composite_accent << " world accent=" << world_accent);
  REQUIRE(composite_accent > 100);
  REQUIRE(world_accent == 0);
  REQUIRE(device->validation_error_count() == 0);
  presenter.shutdown(*device);
  std::filesystem::remove_all(dir);
}

TEST_CASE("normal mip chain renormalizes vectors", "[unit][game_ui]") {
  // 2x2 normals: (1,0,0) and (0,1,0) encoded; naive average has
  // length ~0.707, renormalized must be ~1.
  const std::uint8_t normals[16] = {255, 127, 127, 255, 127, 255, 127, 255,
                                    255, 127, 127, 255, 127, 255, 127, 255};
  const auto chain = wf::generate_normal_mip_chain(normals, 2, 2);
  REQUIRE(chain.size() == 2);
  REQUIRE(chain[1].width == 1);
  const std::uint8_t* texel = chain[1].rgba.data();
  const float nx = static_cast<float>(texel[0]) / 255.0f * 2.0f - 1.0f;
  const float ny = static_cast<float>(texel[1]) / 255.0f * 2.0f - 1.0f;
  const float nz = static_cast<float>(texel[2]) / 255.0f * 2.0f - 1.0f;
  const float length = std::sqrt(nx * nx + ny * ny + nz * nz);
  REQUIRE(length > 0.95f);
  REQUIRE(nx > 0.6f);
  REQUIRE(ny > 0.6f);

  // Opposing normals cancel: falls back to flat (0,0,1).
  const std::uint8_t opposing[16] = {255, 127, 127, 255, 0, 127, 127, 255,
                                     255, 127, 127, 255, 0, 127, 127, 255};
  const auto flat_chain = wf::generate_normal_mip_chain(opposing, 2, 2);
  REQUIRE(flat_chain.size() == 2);
  const std::uint8_t* flat = flat_chain[1].rgba.data();
  REQUIRE(flat[2] > 250);
  REQUIRE(std::abs(static_cast<int>(flat[0]) - 127) < 3);
  REQUIRE(std::abs(static_cast<int>(flat[1]) - 127) < 3);
}
