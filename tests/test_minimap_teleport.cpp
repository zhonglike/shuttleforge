// WF-EDITOR-001 Phase C tests: Debug Minimap click-to-teleport.
//
// Contract under test (stage verdict WORLD_001_C_STAGE_VERDICT):
// clicks issue formal TeleportService requests only; status is
// polled truth (issued != succeeded); failures carry reasons;
// GroundOnly is never presented as safe/PhysicsValidated;
// repeat clicks cancel-then-resend; the panel draws the
// destination marker inside the minimap window. Source-level
// enforcement lives in the minimap_readonly_audit CTest.
//
// WORLD-B-A01 discipline: loop outcomes are accumulated and
// asserted once after the loop, so assertion counts never
// depend on asynchronous streaming round counts.

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/job_system.h"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/minimap_teleport.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/heightfield_landing.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport_service.h"
#include "weftforge/world/world_instance.h"

namespace {

using namespace wf::world;
using wf::JobSystem;
using wf::editor::MinimapTeleportController;
using wf::editor::MinimapTeleportTarget;

const WorldPosition kPlayerHome{250.0, 0.0, 250.0};
const WorldPosition kSelectedHome{750.0, 0.0, 750.0};

struct ControllerFixture {
  JobSystem jobs{2};
  std::unique_ptr<IChunkContentSource> source;
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<TeleportService> service;
  std::unique_ptr<HeightfieldLandingProvider> provider;
  MinimapTeleportController controller;
  WorldObjectId player;
  WorldObjectId selected;
  bool all_waits_idle = true;

  explicit ControllerFixture(TeleportServiceConfig service_config = {},
                             PartitionConfig partition_config = {},
                             double center_radius_m = 1200.0) {
    source = std::make_unique<ProceduralChunkSource>(11);
    if (partition_config.max_loaded_chunks == 256) {
      partition_config.max_loaded_chunks = 100000;
      partition_config.max_bytes = 1ull << 30;
    }
    jobs.start();
    partition = std::make_unique<WorldPartition>(jobs, *source, partition_config);
    instance = WorldInstance::create("minimap-teleport-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto p = instance->create_object(kPlayerHome);
    REQUIRE(p.ok());
    player = p.value();
    auto s = instance->create_object(kSelectedHome);
    REQUIRE(s.ok());
    selected = s.value();
    auto svc = TeleportService::create(*instance, *partition, service_config);
    REQUIRE(svc.ok());
    service = std::move(svc.value());
    provider = std::make_unique<HeightfieldLandingProvider>(*partition);
    service->set_landing_provider(provider.get());
    REQUIRE(service->bind_actor_center(player, 1).ok());
    LoadCenter center;
    center.id = 1;
    center.kind = LoadCenterKind::Player;
    center.position = kPlayerHome;
    center.radius_m = center_radius_m;
    center.priority = 50;
    partition->upsert_load_center(center);
    controller.attach_service(service.get());
    controller.attach_instance(instance.get());
    settle();
    REQUIRE(partition->state(chunk_of(kPlayerHome)) == ChunkState::Loaded);
  }

  ~ControllerFixture() {
    if (service != nullptr) service->shutdown();
  }

  void settle() {
    bool settled = false;
    for (int round = 0; round < 60; ++round) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        settled = true;
        break;
      }
    }
    REQUIRE(all_waits_idle);
    REQUIRE(settled);
  }

  void drive(int rounds, double sim_dt = 0.1) {
    for (int i = 0; i < rounds; ++i) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      partition->update();
      instance->time().advance(sim_dt);
      service->update();
    }
    controller.refresh_status();
  }

  bool drive_until_terminal(int max_rounds, double sim_dt = 0.1) {
    bool terminal = false;
    for (int i = 0; i < max_rounds; ++i) {
      drive(1, sim_dt);
      if (controller.status_view().has_request &&
          !controller.status_view().active) {
        terminal = true;
        break;
      }
    }
    REQUIRE(all_waits_idle);
    return terminal;
  }

  WorldPosition actor_pos(WorldObjectId id) {
    const WorldObject* object = instance->find_object(id);
    REQUIRE(object != nullptr);
    return object->position;
  }
};

bool near_xz(const WorldPosition& pos, double x, double z, double tol) {
  return std::abs(pos.x - x) <= tol && std::abs(pos.z - z) <= tol;
}

}  // namespace

TEST_CASE("minimap teleport: state and reason names are distinct and honest",
          "[unit][minimap][teleport]") {
  using wf::editor::teleport_reason_name;
  using wf::editor::teleport_state_name;
  std::vector<std::string> states;
  for (TeleportState state : {TeleportState::Requested,
                              TeleportState::PreparingDestination,
                              TeleportState::WaitingForStreaming,
                              TeleportState::QueuedForCommit,
                              TeleportState::Completed, TeleportState::Failed,
                              TeleportState::Cancelled}) {
    states.push_back(teleport_state_name(state));
  }
  bool distinct = true;
  for (std::size_t i = 0; i < states.size(); ++i) {
    for (std::size_t j = i + 1; j < states.size(); ++j) {
      distinct = distinct && states[i] != states[j];
    }
  }
  CHECK(distinct);
  CHECK(std::string(teleport_state_name(TeleportState::WaitingForStreaming)) ==
        "waiting_for_streaming");
  CHECK(std::string(teleport_reason_name(
            TeleportFailReason::ProtectionCapacityExceeded)) ==
        "protection_capacity_exceeded");
  // Grade text comes from the service vocabulary and never
  // claims safety for GroundOnly.
  CHECK(std::string(to_string(LandingGrade::GroundOnly)) == "ground_only");
}

TEST_CASE("minimap teleport: click issues a formal request and completes",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(1750.0, 250.0, fx.player, fx.selected).ok());
  const auto& view = fx.controller.status_view();
  CHECK(view.has_request);
  CHECK(view.active);
  CHECK(view.state_text != "completed");  // issued != succeeded
  auto status = fx.service->poll(view.handle);
  REQUIRE(status.ok());
  CHECK(status.value().destination.x == 1750.0);
  CHECK(status.value().destination.z == 250.0);
  CHECK(status.value().actor == fx.player);

  REQUIRE(fx.drive_until_terminal(200));
  CHECK(view.state_text == "completed");
  CHECK(view.grade_text == "ground_only");
  CHECK(view.grade_text != "physics_validated");
  CHECK(view.grade_text.find("safe") == std::string::npos);
  CHECK(near_xz(fx.actor_pos(fx.player), 1750.0, 250.0, 80.0));
  // Marker now reports the landing, not the click point.
  auto marker = fx.controller.destination_marker();
  REQUIRE(marker.has_value());
  CHECK(marker.value().x == view.landing.x);
  CHECK(marker.value().z == view.landing.z);
}

TEST_CASE("minimap teleport: unloaded destination waits with source demanded",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  const auto& view = fx.controller.status_view();
  REQUIRE(view.active);
  CHECK(view.state_text == "waiting_for_streaming");
  CHECK(view.pending_chunks > 0);
  // Source chunk stays demanded while waiting (protection).
  CHECK(fx.partition->state(ChunkCoord{0, 0}) == ChunkState::Loaded);
  CHECK(near_xz(fx.actor_pos(fx.player), 250.0, 250.0, 1e-9));
  REQUIRE(fx.drive_until_terminal(400));
  CHECK(view.state_text == "completed");
  CHECK(near_xz(fx.actor_pos(fx.player), 10250.0, 250.0, 80.0));
}

TEST_CASE("minimap teleport: repeat click cancels then resends",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  const TeleportHandle first = fx.controller.status_view().handle;
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);

  REQUIRE(fx.controller.click_at_world(1750.0, 250.0, fx.player, fx.selected).ok());
  const auto& view = fx.controller.status_view();
  CHECK(view.handle.id != first.id);
  CHECK(view.last_action.find("cancelled") != std::string::npos);
  auto first_status = fx.service->poll(first);
  REQUIRE(first_status.ok());
  CHECK(first_status.value().state == TeleportState::Cancelled);
  // Only the new request's protection is held (protection
  // centers materialize at the service update boundary).
  fx.drive(1);
  CHECK(fx.service->stats().protection_centers_active == 1);

  REQUIRE(fx.drive_until_terminal(200));
  CHECK(view.state_text == "completed");
  CHECK(near_xz(fx.actor_pos(fx.player), 1750.0, 250.0, 80.0));
}

TEST_CASE("minimap teleport: cancel path releases everything",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.cancel_active().ok());
  const auto& view = fx.controller.status_view();
  CHECK(view.state_text == "cancelled");
  CHECK(view.reason_text == "cancelled_by_caller");
  CHECK(fx.service->stats().protection_centers_active == 0);
  CHECK(near_xz(fx.actor_pos(fx.player), 250.0, 250.0, 1e-9));
  // Second cancel is a named rejection, not a silent no-op.
  CHECK(!fx.controller.cancel_active().ok());
  CHECK(!view.last_rejection.empty());
}

TEST_CASE("minimap teleport: capacity exhaustion fails with reason shown",
          "[unit][minimap][teleport]") {
  TeleportServiceConfig config;
  config.max_protection_centers_global = 1;
  config.max_protection_centers_per_instance = 1;
  // Tiny chunk budget: the player's destination can never load,
  // so its request keeps holding the single protection slot.
  PartitionConfig pcfg;
  pcfg.max_loaded_chunks = 5;
  pcfg.max_bytes = 1ull << 30;
  ControllerFixture fx(config, pcfg, 600.0);
  // Player teleport occupies the single protection slot.
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);
  REQUIRE(fx.service->stats().protection_centers_active == 1);
  const TeleportHandle player_handle = fx.controller.status_view().handle;
  // A second actor's click cannot be admitted: named failure.
  fx.controller.set_target(MinimapTeleportTarget::Selected);
  REQUIRE(fx.controller.click_at_world(20250.0, 250.0, fx.player, fx.selected).ok());
  REQUIRE(fx.drive_until_terminal(50));
  const auto& view = fx.controller.status_view();
  CHECK(view.state_text == "failed");
  CHECK(view.reason_text == "protection_capacity_exceeded");
  CHECK(near_xz(fx.actor_pos(fx.selected), 750.0, 750.0, 1e-9));
  // The player's request is untouched by the rejection.
  auto player_status = fx.service->poll(player_handle);
  REQUIRE(player_status.ok());
  CHECK(!is_terminal(player_status.value().state));
  REQUIRE(fx.service->cancel(player_handle).ok());
  fx.drive(1);
  CHECK(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("minimap teleport: timeout fails with reason shown",
          "[unit][minimap][teleport]") {
  PartitionConfig pcfg;
  pcfg.max_loaded_chunks = 5;  // home center (600 m) already fills this
  pcfg.max_bytes = 1ull << 30;
  ControllerFixture fx({}, pcfg, 600.0);
  fx.controller.set_timeout_seconds(1.0);
  REQUIRE(fx.controller.click_at_world(5250.0, 250.0, fx.player, fx.selected).ok());
  REQUIRE(fx.drive_until_terminal(100, 0.5));
  const auto& view = fx.controller.status_view();
  CHECK(view.state_text == "failed");
  CHECK(view.reason_text == "timeout");
  CHECK(near_xz(fx.actor_pos(fx.player), 250.0, 250.0, 1e-9));
  CHECK(fx.service->stats().protection_centers_active == 0);
}

TEST_CASE("minimap teleport: actor destroyed while waiting cancels",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);
  REQUIRE(fx.instance->destroy_object(fx.player).ok());
  REQUIRE(fx.drive_until_terminal(50));
  const auto& view = fx.controller.status_view();
  CHECK(view.state_text == "cancelled");
  CHECK(view.reason_text == "actor_destroyed");
  CHECK(fx.service->stats().protection_centers_active == 0);
  // Clicking again names the missing actor instead of crashing.
  CHECK(!fx.controller.click_at_world(1750.0, 250.0, fx.player, fx.selected).ok());
  CHECK(!view.last_rejection.empty());
}

TEST_CASE("minimap teleport: service shutdown surfaces a named failure",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  fx.service->shutdown();
  fx.controller.refresh_status();
  const auto& view = fx.controller.status_view();
  CHECK(view.state_text == "cancelled");
  CHECK(near_xz(fx.actor_pos(fx.player), 250.0, 250.0, 1e-9));
  // New clicks after shutdown are rejected by name.
  CHECK(!fx.controller.click_at_world(1750.0, 250.0, fx.player, fx.selected).ok());
  CHECK(!view.last_rejection.empty());
}

TEST_CASE("minimap teleport: selected target and pixel click chain",
          "[unit][minimap][teleport]") {
  ControllerFixture fx;
  fx.controller.set_target(MinimapTeleportTarget::Selected);
  wf::editor::MinimapView map_view;
  map_view.width_px = 400.0f;
  map_view.height_px = 400.0f;
  map_view.set_center(kPlayerHome);
  map_view.pixels_per_meter = 0.05;
  float px, py;
  map_view.world_to_map(WorldPosition{1750.0, 0.0, 250.0}, px, py);
  REQUIRE(fx.controller.click_at_map_pixel(map_view, px, py, fx.player, fx.selected)
              .ok());
  const auto& view = fx.controller.status_view();
  CHECK(view.actor == fx.selected);
  CHECK(std::abs(view.destination.x - 1750.0) < 1.0);
  CHECK(std::abs(view.destination.z - 250.0) < 1.0);
  REQUIRE(fx.drive_until_terminal(200));
  CHECK(view.state_text == "completed");
  CHECK(near_xz(fx.actor_pos(fx.selected), 1750.0, 250.0, 80.0));
  CHECK(near_xz(fx.actor_pos(fx.player), 250.0, 250.0, 1e-9));
}

TEST_CASE("minimap teleport: no service attached rejects by name",
          "[unit][minimap][teleport]") {
  MinimapTeleportController controller;
  auto status = controller.click_at_world(0.0, 0.0, WorldObjectId{1, 1},
                                          WorldObjectId{});
  CHECK(!status.ok());
  CHECK(status.error().code == wf::ErrorCode::Unavailable);
  CHECK(!controller.status_view().last_rejection.empty());
  CHECK(!controller.destination_marker().has_value());
  // Destination marker color is distinct from state/marker colors.
  const auto dest = wf::editor::minimap_destination_color();
  auto distinct = [&](wf::editor::MinimapColor other) {
    return std::abs(dest.r - other.r) > 0.05f || std::abs(dest.g - other.g) > 0.05f ||
           std::abs(dest.b - other.b) > 0.05f;
  };
  CHECK(distinct(wf::editor::chunk_state_color(ChunkState::Loaded)));
  CHECK(distinct(wf::editor::minimap_player_color()));
  CHECK(distinct(wf::editor::minimap_selected_color()));
}

// --- Panel-level: real injected click + marker pixels -----------------

namespace {

struct PanelFixture {
  std::unique_ptr<wf::rhi::Device> device;
  std::unique_ptr<wf::Window> window;
  wf::rhi::SwapchainHandle swapchain = wf::rhi::kInvalidHandle;
  wf::editor::EditorApp app;
  wf::InputState input;
  std::uint32_t width = 1280;
  std::uint32_t height = 720;

  JobSystem jobs{2};
  std::unique_ptr<IChunkContentSource> source;
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<TeleportService> service;
  std::unique_ptr<HeightfieldLandingProvider> provider;
  WorldObjectId player;
  WorldObjectId selected;
  bool all_waits_idle = true;

  PanelFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    wf::WindowDesc window_desc;
    window_desc.width = width;
    window_desc.height = height;
    auto win = wf::create_window(window_desc);
    REQUIRE(win.ok());
    window = std::move(win.value());
    auto sc = device->create_swapchain(*window, width, height);
    REQUIRE(sc.ok());
    swapchain = sc.value();
    REQUIRE(app.init(*device, device->swapchain_format(swapchain)).ok());

    source = std::make_unique<ProceduralChunkSource>(11);
    jobs.start();
    PartitionConfig config;
    config.max_loaded_chunks = 100000;
    config.max_bytes = 1ull << 30;
    partition = std::make_unique<WorldPartition>(jobs, *source, config);
    instance = WorldInstance::create("panel-teleport-test", 42);
    instance->time().set_max_simulation_steps(1000000);
    auto p = instance->create_object(kPlayerHome);
    REQUIRE(p.ok());
    player = p.value();
    auto s = instance->create_object(kSelectedHome);
    REQUIRE(s.ok());
    selected = s.value();
    auto svc = TeleportService::create(*instance, *partition);
    REQUIRE(svc.ok());
    service = std::move(svc.value());
    provider = std::make_unique<HeightfieldLandingProvider>(*partition);
    service->set_landing_provider(provider.get());
    REQUIRE(service->bind_actor_center(player, 1).ok());
    LoadCenter center;
    center.id = 1;
    center.kind = LoadCenterKind::Player;
    center.position = kPlayerHome;
    center.radius_m = 1200.0;
    center.priority = 50;
    partition->upsert_load_center(center);

    app.attach_minimap_partition(partition.get());
    app.attach_minimap_instance(instance.get());
    app.attach_minimap_teleport_service(service.get());
    app.set_minimap_player_actor(player);
    app.set_minimap_selected_actor(selected);
    app.set_minimap_visible(true);
    app.minimap_view().set_center(kPlayerHome);
    app.minimap_view().pixels_per_meter = 0.05;
    settle();
  }

  ~PanelFixture() {
    if (service != nullptr) service->shutdown();
    app.shutdown(*device);
    device->destroy_swapchain(swapchain);
  }

  void settle() {
    bool settled = false;
    for (int round = 0; round < 60; ++round) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      if (partition->stats().loading == 0) {
        settled = true;
        break;
      }
    }
    REQUIRE(all_waits_idle);
    REQUIRE(settled);
  }

  void frame() {
    window->poll_events();
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = window->drain_events();
    for (const wf::WindowEvent& event : events) input.apply(event);
    REQUIRE(app.frame(*device, events, input, width, height, 1.0f, 1.0f / 60.0f)
                .ok());
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i) frame();
  }

  void drive(int rounds) {
    for (int i = 0; i < rounds; ++i) {
      partition->update();
      all_waits_idle = jobs.wait_idle(30.0) && all_waits_idle;
      partition->poll_completions();
      partition->update();
      instance->time().advance(0.1);
      service->update();
    }
    app.minimap_teleport().refresh_status();
  }

  wf::RenderedImage screenshot() {
    auto image = app.screenshot(*device, width, height);
    REQUIRE(image.ok());
    return std::move(image.value());
  }

  void inject(wf::WindowEvent event) { REQUIRE(window->inject_event(event)); }

  void click_at_pixel(float x, float y) {
    wf::WindowEvent move;
    move.type = wf::WindowEventType::MouseMoved;
    move.mouse_x = x;
    move.mouse_y = y;
    inject(move);
    frame();
    wf::WindowEvent press;
    press.type = wf::WindowEventType::MouseButtonPressed;
    press.button = wf::MouseButton::Left;
    press.mouse_x = x;
    press.mouse_y = y;
    inject(press);
    frame();
    wf::WindowEvent release;
    release.type = wf::WindowEventType::MouseButtonReleased;
    release.button = wf::MouseButton::Left;
    release.mouse_x = x;
    release.mouse_y = y;
    inject(release);
    frame();
  }
};

bool pixel_matches(const wf::RenderedImage& image, float px, float py,
                   const wf::editor::MinimapColor& color, int tolerance = 40) {
  const auto x = static_cast<std::uint32_t>(px);
  const auto y = static_cast<std::uint32_t>(py);
  if (x >= image.width || y >= image.height) return false;
  const std::uint8_t* p = image.pixel(x, y);
  auto channel = [&](float c, std::uint8_t v) {
    return std::abs(static_cast<int>(v) - static_cast<int>(c * 255.0f)) <= tolerance;
  };
  return channel(color.r, p[0]) && channel(color.g, p[1]) && channel(color.b, p[2]);
}

}  // namespace

TEST_CASE("minimap panel: injected click issues teleport, marker drawn",
          "[integration][minimap][teleport]") {
  PanelFixture fx;
  fx.frames(3);
  const auto& probe = fx.app.probe();
  REQUIRE(probe.minimap_visible);
  REQUIRE(probe.minimap_canvas.valid);
  REQUIRE(probe.minimap_canvas.width > 50.0f);

  // Click the canvas pixel for world (1750, 250).
  float rel_x, rel_y;
  fx.app.minimap_view().world_to_map(WorldPosition{1750.0, 0.0, 250.0}, rel_x,
                                     rel_y);
  const float click_x = probe.minimap_canvas.x + rel_x;
  const float click_y = probe.minimap_canvas.y + rel_y;
  REQUIRE(click_x < probe.minimap_canvas.x + probe.minimap_canvas.width);
  REQUIRE(click_y < probe.minimap_canvas.y + probe.minimap_canvas.height);
  fx.click_at_pixel(click_x, click_y);

  const auto& view = fx.app.minimap_teleport().status_view();
  REQUIRE(view.has_request);
  CHECK(std::abs(view.destination.x - 1750.0) < 40.0);
  CHECK(std::abs(view.destination.z - 250.0) < 40.0);
  CHECK(view.active);

  // Marker pixels appear inside the canvas near the destination.
  fx.frames(2);
  const wf::RenderedImage image = fx.screenshot();
  const auto dest_color = wf::editor::minimap_destination_color();
  bool marker_found = false;
  for (int dy = -14; dy <= 14 && !marker_found; ++dy) {
    for (int dx = -14; dx <= 14; ++dx) {
      if (pixel_matches(image, click_x + static_cast<float>(dx),
                        click_y + static_cast<float>(dy), dest_color)) {
        marker_found = true;
        break;
      }
    }
  }
  CHECK(marker_found);
  CHECK(fx.device->validation_error_count() == 0);

  // Drive to completion through the real service; the actor
  // lands near the destination.
  bool terminal = false;
  for (int i = 0; i < 200; ++i) {
    fx.drive(1);
    if (!view.active) {
      terminal = true;
      break;
    }
  }
  REQUIRE(fx.all_waits_idle);
  REQUIRE(terminal);
  CHECK(view.state_text == "completed");
  CHECK(view.grade_text == "ground_only");
  const WorldObject* object = fx.instance->find_object(fx.player);
  REQUIRE(object != nullptr);
  CHECK(near_xz(object->position, 1750.0, 250.0, 80.0));
}
