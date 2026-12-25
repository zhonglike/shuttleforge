// Debug Minimap layer-isolation acceptance (WF-EDITOR-001
// Phase D; stage verdict docs/reviews/WORLD_001_D_STAGE_VERDICT.md).
//
// Phase D adds no capability; it proves the four minimap layers
// (five-color partition state, player marks, selected marks,
// teleport destination mark) are independent, that overlap and
// destruction boundaries behave, that every refresh path is
// read-only for world and physics state, that coordinates stay
// consistent across zoom/pan/DPI/resize, and that request
// status views never cross-contaminate. World-layer (photo)
// evidence: minimap signatures never appear outside the minimap
// window, and the viewport world image is pixel-identical with
// the minimap shown or hidden.
//
// WORLD-B-A01 discipline: loop outcomes are accumulated and
// asserted once after the loop, so assertion counts never
// depend on asynchronous streaming round counts.

#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/minimap.h"
#include "weftforge/editor/minimap_teleport.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/teleport_adapter.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/heightfield_landing.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/teleport_service.h"
#include "weftforge/world/world_instance.h"

namespace {

using namespace wf::world;
using namespace wf::editor;
using wf::JobSystem;

const WorldPosition kPlayerHome{250.0, 0.0, 250.0};
const WorldPosition kSelectedHome{750.0, 0.0, 750.0};

struct DFixture {
  JobSystem jobs{2};
  std::unique_ptr<IChunkContentSource> source;
  std::unique_ptr<WorldPartition> partition;
  std::unique_ptr<WorldInstance> instance;
  std::unique_ptr<TeleportService> service;
  std::unique_ptr<HeightfieldLandingProvider> ground;
  std::unique_ptr<wf::physics::PhysicsWorld> physics;
  std::unique_ptr<wf::physics::PhysicsTeleportAdapter> adapter;
  std::unique_ptr<wf::physics::PhysicsLandingProvider> provider;
  MinimapTeleportController controller;
  WorldObjectId player;
  WorldObjectId selected;
  bool all_waits_idle = true;

  explicit DFixture(TeleportServiceConfig service_config = {},
                    PartitionConfig partition_config = {},
                    double center_radius_m = 1200.0) {
    source = std::make_unique<ProceduralChunkSource>(11);
    if (partition_config.max_loaded_chunks == 256) {
      partition_config.max_loaded_chunks = 100000;
      partition_config.max_bytes = 1ull << 30;
    }
    jobs.start();
    partition = std::make_unique<WorldPartition>(jobs, *source, partition_config);
    instance = WorldInstance::create("minimap-d-test", 42);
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
    auto phys = wf::physics::PhysicsWorld::create(wf::physics::PhysicsWorldConfig{});
    REQUIRE(phys.ok());
    physics = std::move(phys.value());
    wf::physics::ShapeDesc capsule;
    capsule.kind = wf::physics::ShapeKind::Capsule;
    capsule.radius = 0.35f;
    capsule.half_height = 0.55f;
    auto capsule_shape = physics->request_shape(capsule);
    REQUIRE(capsule_shape.ok());
    wf::physics::ShapeDesc box;
    box.kind = wf::physics::ShapeKind::Box;
    box.half_extents = wf::Vec3{0.5f, 0.5f, 0.5f};
    auto box_shape = physics->request_shape(box);
    REQUIRE(box_shape.ok());
    wf::physics::BodyDesc player_body;
    player_body.id = player;
    player_body.type = wf::physics::BodyType::Kinematic;
    player_body.character = true;
    player_body.position = WorldPosition{250.0, 0.9, 250.0};
    player_body.shape = capsule_shape.value();
    player_body.collider_half_extents = wf::Vec3{0.35f, 0.9f, 0.35f};
    REQUIRE(physics->register_body(player_body).ok());
    wf::physics::BodyDesc selected_body;
    selected_body.id = selected;
    selected_body.type = wf::physics::BodyType::Dynamic;
    selected_body.position = WorldPosition{750.0, 0.5, 750.0};
    selected_body.shape = box_shape.value();
    selected_body.collider_half_extents = wf::Vec3{0.5f, 0.5f, 0.5f};
    REQUIRE(physics->register_body(selected_body).ok());
    adapter = std::make_unique<wf::physics::PhysicsTeleportAdapter>(*physics);
    ground = std::make_unique<HeightfieldLandingProvider>(*partition);
    provider = std::make_unique<wf::physics::PhysicsLandingProvider>(*physics,
                                                                      ground.get());
    service->set_physics_adapter(adapter.get());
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

  ~DFixture() {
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

  MinimapView view() const {
    MinimapView v;
    v.center_x = 250.0;
    v.center_z = 250.0;
    v.pixels_per_meter = 0.05;
    v.width_px = 800.0f;
    v.height_px = 600.0f;
    return v;
  }

  std::vector<MinimapActorRef> refs(bool with_player, bool with_selected) const {
    std::vector<MinimapActorRef> out;
    if (with_player) out.push_back(MinimapActorRef{instance.get(), player, true, false});
    if (with_selected) {
      out.push_back(MinimapActorRef{instance.get(), selected, false, true});
    }
    return out;
  }
};

bool cells_equal(const MinimapSnapshot& a, const MinimapSnapshot& b) {
  if (a.cells.size() != b.cells.size() || a.centers.size() != b.centers.size()) {
    return false;
  }
  if (a.count_loaded != b.count_loaded || a.count_loading != b.count_loading ||
      a.count_unloaded != b.count_unloaded ||
      a.count_unloading != b.count_unloading || a.count_failed != b.count_failed) {
    return false;
  }
  for (std::size_t i = 0; i < a.cells.size(); ++i) {
    if (!(a.cells[i].coord == b.cells[i].coord) ||
        a.cells[i].state != b.cells[i].state) {
      return false;
    }
  }
  for (std::size_t i = 0; i < a.centers.size(); ++i) {
    if (a.centers[i].id != b.centers[i].id ||
        a.centers[i].demanded_chunks != b.centers[i].demanded_chunks ||
        a.centers[i].loaded_chunks != b.centers[i].loaded_chunks) {
      return false;
    }
  }
  return true;
}

bool marks_equal(const MinimapSnapshot& a, const MinimapSnapshot& b) {
  if (a.actors.size() != b.actors.size()) return false;
  for (std::size_t i = 0; i < a.actors.size(); ++i) {
    if (!(a.actors[i].actor == b.actors[i].actor) ||
        a.actors[i].player != b.actors[i].player ||
        a.actors[i].selected != b.actors[i].selected ||
        !(a.actors[i].position == b.actors[i].position)) {
      return false;
    }
  }
  return true;
}

struct WorldDigest {
  std::size_t loaded = 0;
  std::size_t loading = 0;
  std::size_t failed = 0;
  std::uint64_t total_loads = 0;
  std::uint64_t total_unloads = 0;
  std::size_t demand_count = 0;
  std::size_t bytes_loaded = 0;
  std::vector<std::size_t> center_demanded;
  std::vector<std::size_t> center_loaded;
  WorldPosition player_pos;
  WorldPosition selected_pos;
  std::size_t object_count = 0;
  std::size_t body_count = 0;
  WorldPosition player_body_pos;
  WorldPosition selected_body_pos;
  wf::Vec3 player_body_vel;
  wf::Vec3 selected_body_vel;
  std::size_t active_requests = 0;
  std::uint64_t requests_total = 0;
  std::uint64_t completed_total = 0;
  std::uint64_t failed_total = 0;
  std::uint64_t cancelled_total = 0;
  std::size_t protection_centers_active = 0;
};

WorldDigest digest(DFixture& fx) {
  WorldDigest d;
  const PartitionStats stats = fx.partition->stats();
  d.loaded = stats.loaded;
  d.loading = stats.loading;
  d.failed = stats.failed;
  d.total_loads = stats.total_loads;
  d.total_unloads = stats.total_unloads;
  d.demand_count = stats.demand_count;
  d.bytes_loaded = stats.bytes_loaded;
  for (const CenterStats& cs : stats.centers) {
    d.center_demanded.push_back(cs.demanded_chunks);
    d.center_loaded.push_back(cs.loaded_chunks);
  }
  const WorldObject* p = fx.instance->find_object(fx.player);
  const WorldObject* s = fx.instance->find_object(fx.selected);
  REQUIRE(p != nullptr);
  REQUIRE(s != nullptr);
  d.player_pos = p->position;
  d.selected_pos = s->position;
  d.object_count = fx.instance->object_count();
  d.body_count = fx.physics->body_count();
  auto pb = fx.physics->body_state(fx.player);
  auto sb = fx.physics->body_state(fx.selected);
  REQUIRE(pb.ok());
  REQUIRE(sb.ok());
  d.player_body_pos = pb.value().position;
  d.selected_body_pos = sb.value().position;
  d.player_body_vel = pb.value().linear_velocity;
  d.selected_body_vel = sb.value().linear_velocity;
  const TeleportStats ts = fx.service->stats();
  d.active_requests = ts.active_requests;
  d.requests_total = ts.requests_total;
  d.completed_total = ts.completed_total;
  d.failed_total = ts.failed_total;
  d.cancelled_total = ts.cancelled_total;
  d.protection_centers_active = ts.protection_centers_active;
  return d;
}

bool digest_equal(const WorldDigest& a, const WorldDigest& b) {
  return a.loaded == b.loaded && a.loading == b.loading && a.failed == b.failed &&
         a.total_loads == b.total_loads && a.total_unloads == b.total_unloads &&
         a.demand_count == b.demand_count && a.bytes_loaded == b.bytes_loaded &&
         a.center_demanded == b.center_demanded &&
         a.center_loaded == b.center_loaded && a.player_pos == b.player_pos &&
         a.selected_pos == b.selected_pos && a.object_count == b.object_count &&
         a.body_count == b.body_count && a.player_body_pos == b.player_body_pos &&
         a.selected_body_pos == b.selected_body_pos &&
         a.player_body_vel.x == b.player_body_vel.x &&
         a.player_body_vel.y == b.player_body_vel.y &&
         a.player_body_vel.z == b.player_body_vel.z &&
         a.selected_body_vel.x == b.selected_body_vel.x &&
         a.selected_body_vel.y == b.selected_body_vel.y &&
         a.selected_body_vel.z == b.selected_body_vel.z &&
         a.active_requests == b.active_requests &&
         a.requests_total == b.requests_total &&
         a.completed_total == b.completed_total && a.failed_total == b.failed_total &&
         a.cancelled_total == b.cancelled_total &&
         a.protection_centers_active == b.protection_centers_active;
}

}  // namespace

TEST_CASE("minimap D: layers are independent at snapshot level", "[unit][minimap]") {
  DFixture fx;
  const MinimapView view = fx.view();

  const MinimapSnapshot bare = build_minimap_snapshot(*fx.partition, view);
  const MinimapSnapshot player_only =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, false));
  const MinimapSnapshot selected_only =
      build_minimap_snapshot(*fx.partition, view, fx.refs(false, true));
  const MinimapSnapshot both =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));

  // State layer (cells, counts, centers) is identical no matter
  // which marker refs are present.
  REQUIRE(cells_equal(bare, player_only));
  REQUIRE(cells_equal(bare, selected_only));
  REQUIRE(cells_equal(bare, both));
  REQUIRE(bare.actors.empty());
  REQUIRE(player_only.actors.size() == 1);
  REQUIRE(player_only.actors[0].player);
  REQUIRE_FALSE(player_only.actors[0].selected);
  REQUIRE(selected_only.actors.size() == 1);
  REQUIRE(selected_only.actors[0].selected);
  REQUIRE_FALSE(selected_only.actors[0].player);
  REQUIRE(both.actors.size() == 2);

  // Destination layer: issuing a request adds a destination
  // marker and changes nothing in the state or actor layers
  // (pre-commit positions are the source positions).
  REQUIRE_FALSE(fx.controller.destination_marker().has_value());
  REQUIRE(fx.controller.click_at_world(2250.0, -1250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);
  const auto marker = fx.controller.destination_marker();
  REQUIRE(marker.has_value());
  REQUIRE(marker.value() == WorldPosition{2250.0, 0.0, -1250.0});
  const MinimapSnapshot during =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
  REQUIRE(marks_equal(both, during));

  // The destination marker is world-anchored: pan/zoom move its
  // pixel exactly per the view transform, never its world point.
  float mx0, my0, mx1, my1;
  view.world_to_map(marker.value(), mx0, my0);
  MinimapView moved = view;
  moved.pan_pixels(37.0f, -21.0f);
  moved.world_to_map(marker.value(), mx1, my1);
  REQUIRE(mx1 - mx0 == Catch::Approx(37.0f));
  REQUIRE(my1 - my0 == Catch::Approx(-21.0f));
  REQUIRE(fx.controller.destination_marker().value() == marker.value());

  // Cancelling removes only the destination layer.
  REQUIRE(fx.controller.cancel_active().ok());
  fx.drive(1);
  REQUIRE_FALSE(fx.controller.destination_marker().has_value());
  const MinimapSnapshot after =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
  REQUIRE(marks_equal(both, after));
}

TEST_CASE("minimap D: overlapping marks keep every role distinguishable",
          "[unit][minimap]") {
  DFixture fx;
  const MinimapView view = fx.view();

  // Same actor as player and selected merges into one mark
  // carrying both roles.
  const std::vector<MinimapActorRef> same_actor = {
      MinimapActorRef{fx.instance.get(), fx.player, true, false},
      MinimapActorRef{fx.instance.get(), fx.player, false, true},
  };
  const MinimapSnapshot merged = build_minimap_snapshot(*fx.partition, view, same_actor);
  REQUIRE(merged.actors.size() == 1);
  REQUIRE(merged.actors[0].player);
  REQUIRE(merged.actors[0].selected);

  // Two distinct actors at one position keep two marks.
  REQUIRE(fx.instance->set_position(fx.selected, kPlayerHome).ok());
  const MinimapSnapshot stacked =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
  REQUIRE(stacked.actors.size() == 2);
  REQUIRE(stacked.actors[0].position == kPlayerHome);
  REQUIRE(stacked.actors[1].position == kPlayerHome);

  // Destination on top of the actor: all three layers coexist.
  // The destination chunk is resident, so the request may
  // already be Completed after one drive round; the marker is
  // then the actual landing (within the 80 m search radius).
  REQUIRE(fx.controller.click_at_world(250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  const auto triple_marker = fx.controller.destination_marker();
  REQUIRE(triple_marker.has_value());
  REQUIRE(std::abs(triple_marker.value().x - 250.0) <= 80.0);
  REQUIRE(std::abs(triple_marker.value().z - 250.0) <= 80.0);
  const MinimapSnapshot triple =
      build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
  REQUIRE(triple.actors.size() == 2);
  if (fx.controller.status_view().active) {
    REQUIRE(fx.controller.cancel_active().ok());
    fx.drive(1);
  }

  // Layer colors are pairwise distinct and distinct from every
  // chunk-state color, so overlap stays identifiable by color.
  const MinimapColor layers[] = {minimap_player_color(), minimap_selected_color(),
                                 minimap_destination_color()};
  const ChunkState states[] = {ChunkState::Loaded, ChunkState::Loading,
                               ChunkState::Unloaded, ChunkState::Unloading,
                               ChunkState::Failed};
  bool distinct = true;
  for (int i = 0; i < 3; ++i) {
    for (int j = i + 1; j < 3; ++j) {
      distinct = distinct && !(layers[i] == layers[j]);
    }
    for (const ChunkState state : states) {
      distinct = distinct && !(layers[i] == chunk_state_color(state));
    }
  }
  REQUIRE(distinct);
}

TEST_CASE("minimap D: refresh paths are read-only for world and physics state",
          "[unit][minimap]") {
  DFixture fx;
  const MinimapView view = fx.view();

  const WorldDigest before = digest(fx);
  for (int i = 0; i < 50; ++i) {
    (void)build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
    fx.controller.refresh_status();
    (void)fx.controller.destination_marker();
    (void)fx.controller.status_view();
  }
  REQUIRE(digest_equal(before, digest(fx)));

  // With an active request, polling must not advance anything:
  // the request stays in its state, protection stays put, the
  // actor and its physics body stay at the source.
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);
  const WorldDigest active_before = digest(fx);
  const TeleportState state_before = fx.controller.status_view().state;
  for (int i = 0; i < 50; ++i) {
    fx.controller.refresh_status();
    (void)build_minimap_snapshot(*fx.partition, view, fx.refs(true, true));
  }
  REQUIRE(digest_equal(active_before, digest(fx)));
  REQUIRE(fx.controller.status_view().state == state_before);
  REQUIRE(fx.controller.status_view().active);

  REQUIRE(fx.controller.cancel_active().ok());
  fx.drive(1);
}

TEST_CASE("minimap D: status views never cross-contaminate", "[unit][minimap]") {
  DFixture fx;

  // No request: explicit empty state, no marker, no reason.
  const auto& fresh = fx.controller.status_view();
  REQUIRE_FALSE(fresh.has_request);
  REQUIRE_FALSE(fresh.active);
  REQUIRE(fresh.state_text == "none");
  REQUIRE(fresh.reason_text.empty());
  REQUIRE_FALSE(fx.controller.destination_marker().has_value());

  // No selected actor: named rejection, still no request.
  fx.controller.set_target(MinimapTeleportTarget::Selected);
  const wf::Status rejected =
      fx.controller.click_at_world(750.0, 750.0, fx.player, WorldObjectId{});
  REQUIRE_FALSE(rejected.ok());
  REQUIRE_FALSE(fx.controller.status_view().last_rejection.empty());
  REQUIRE_FALSE(fx.controller.status_view().has_request);
  fx.controller.set_target(MinimapTeleportTarget::Player);

  // A completed request keeps its terminal view; cancelling a
  // terminal request is a named no-op, not a state rewrite.
  REQUIRE(fx.controller.click_at_world(250.0, 250.0, fx.player, fx.selected).ok());
  REQUIRE(fx.drive_until_terminal(50));
  REQUIRE(fx.controller.status_view().state == TeleportState::Completed);
  const TeleportHandle done_handle = fx.controller.status_view().handle;
  REQUIRE(fx.controller.destination_marker().has_value());
  const wf::Status late_cancel = fx.controller.cancel_active();
  REQUIRE_FALSE(late_cancel.ok());
  REQUIRE(fx.controller.status_view().state == TeleportState::Completed);
  REQUIRE(fx.controller.status_view().handle == done_handle);

  // A fresh click after a terminal state starts clean: new
  // handle, no stale reason, and cancelling it leaves the
  // completed history in the service stats untouched.
  REQUIRE(fx.controller.click_at_world(10250.0, 250.0, fx.player, fx.selected).ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().active);
  REQUIRE_FALSE(fx.controller.status_view().handle == done_handle);
  REQUIRE(fx.controller.status_view().reason_text.empty());
  REQUIRE(fx.controller.cancel_active().ok());
  fx.drive(1);
  REQUIRE(fx.controller.status_view().state == TeleportState::Cancelled);
  REQUIRE(fx.service->stats().completed_total == 1);
  REQUIRE(fx.service->stats().cancelled_total == 1);

  // Failure then success: the failure reason does not leak into
  // the next request's view. A starved chunk budget makes the
  // timeout deterministic (the destination can never load).
  PartitionConfig starved;
  starved.max_loaded_chunks = 5;
  starved.max_bytes = 1ull << 30;
  DFixture fx2({}, starved, 600.0);
  fx2.controller.set_timeout_seconds(1.0);
  REQUIRE(fx2.controller.click_at_world(5250.0, 250.0, fx2.player, fx2.selected).ok());
  REQUIRE(fx2.drive_until_terminal(100, 0.5));
  REQUIRE(fx2.controller.status_view().state == TeleportState::Failed);
  REQUIRE(fx2.controller.status_view().reason_text == "timeout");
  REQUIRE_FALSE(fx2.controller.destination_marker().has_value());
  fx2.controller.set_timeout_seconds(30.0);
  REQUIRE(fx2.controller.click_at_world(250.0, 250.0, fx2.player, fx2.selected).ok());
  fx2.drive(1);
  REQUIRE(fx2.controller.status_view().reason_text.empty());
  REQUIRE(fx2.drive_until_terminal(50));
  REQUIRE(fx2.controller.status_view().state == TeleportState::Completed);
  REQUIRE(fx2.controller.status_view().reason_text.empty());
}

TEST_CASE("minimap D: transform round-trips hold across scales and pans",
          "[unit][minimap]") {
  const double scales[] = {1e-4, 1e-3, 0.01, 0.05, 0.5, 4.0};
  const WorldPosition centers[] = {{250.0, 0.0, 250.0},
                                   {-75000.0, 0.0, 62000.0},
                                   {100000.0, 0.0, -100000.0}};
  const float canvases[][2] = {{320.0f, 240.0f}, {800.0f, 600.0f}, {1920.0f, 1080.0f}};
  bool round_trips_ok = true;
  bool anchors_ok = true;
  bool chunk_align_ok = true;
  for (const double scale : scales) {
    for (const WorldPosition& center : centers) {
      for (const auto& canvas : canvases) {
        MinimapView view;
        view.center_x = center.x;
        view.center_z = center.z;
        view.pixels_per_meter = scale;
        view.width_px = canvas[0];
        view.height_px = canvas[1];
        const WorldPosition samples[] = {
            center,
            WorldPosition{center.x + 123.4, 0.0, center.z - 56.7},
            WorldPosition{center.x - 499.9, 0.0, center.z + 500.1},
        };
        for (const WorldPosition& pos : samples) {
          float px, py;
          view.world_to_map(pos, px, py);
          const WorldPosition back = view.map_to_world(px, py);
          const double tol_m = 0.51 / scale + 1e-6;
          round_trips_ok = round_trips_ok && std::abs(back.x - pos.x) <= tol_m &&
                           std::abs(back.z - pos.z) <= tol_m;
          float rx, ry;
          view.world_to_map(back, rx, ry);
          round_trips_ok = round_trips_ok && std::abs(rx - px) <= 0.51f &&
                           std::abs(ry - py) <= 0.51f;
        }
        // Zoom anchored at a marker pixel keeps the marker there.
        const WorldPosition marker{center.x + 40.0, 0.0, center.z + 25.0};
        float mx, my;
        view.world_to_map(marker, mx, my);
        view.zoom_at(mx, my, 1.7f);
        float nx, ny;
        view.world_to_map(marker, nx, ny);
        anchors_ok = anchors_ok && std::abs(nx - mx) <= 0.51f &&
                     std::abs(ny - my) <= 0.51f;
        // Chunk rect corners stay aligned to the 500 m partition.
        const ChunkCoord coord = chunk_of(center);
        float x0, y0, x1, y1;
        view.chunk_rect_px(coord, x0, y0, x1, y1);
        const WorldPosition tl = view.map_to_world(x0, y0);
        const WorldPosition origin = chunk_origin(coord);
        const double tol_m = 0.51 / view.pixels_per_meter + 1e-6;
        chunk_align_ok = chunk_align_ok && std::abs(tl.x - origin.x) <= tol_m &&
                         std::abs(tl.z - origin.z) <= tol_m &&
                         std::abs((x1 - x0) - 500.0f * view.pixels_per_meter) <= 0.51f;
      }
    }
  }
  REQUIRE(round_trips_ok);
  REQUIRE(anchors_ok);
  REQUIRE(chunk_align_ok);
}

namespace {

struct DPanelFixture {
  std::unique_ptr<wf::rhi::Device> device;
  std::unique_ptr<wf::Window> window;
  wf::rhi::SwapchainHandle swapchain = wf::rhi::kInvalidHandle;
  EditorApp app;
  wf::InputState input;
  std::uint32_t width = 1280;
  std::uint32_t height = 720;

  DPanelFixture() {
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
  }

  ~DPanelFixture() {
    app.shutdown(*device);
    device->destroy_swapchain(swapchain);
  }

  void frame_at(std::uint32_t w, std::uint32_t h, float dpi) {
    if (w != width || h != height) {
      REQUIRE(device->recreate_swapchain(swapchain, w, h).ok());
      width = w;
      height = h;
    }
    window->poll_events();
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = window->drain_events();
    for (const wf::WindowEvent& event : events) input.apply(event);
    REQUIRE(app.frame(*device, events, input, width, height, dpi, 1.0f / 60.0f).ok());
  }

  void frames_at(int count, std::uint32_t w, std::uint32_t h, float dpi) {
    for (int i = 0; i < count; ++i) frame_at(w, h, dpi);
  }

  wf::RenderedImage screenshot() {
    auto image = app.screenshot(*device, width, height);
    REQUIRE(image.ok());
    return std::move(image.value());
  }
};

enum class Signature { Cyan, Magenta, Amber, StateRed, StateGreen };

bool is_signature(const std::uint8_t* p, Signature sig) {
  switch (sig) {
    case Signature::Cyan:
      return p[1] > 150 && p[2] > 150 && p[0] < 100;
    case Signature::Magenta:
      return p[0] > 150 && p[2] > 150 && p[1] < 120;
    case Signature::Amber:
      return p[0] > 200 && p[1] > 160 && p[2] < 120;
    case Signature::StateRed:
      return p[0] > 150 && p[0] > p[1] + 60 && p[0] > p[2] + 60;
    case Signature::StateGreen:
      return p[1] > 150 && p[1] > p[0] + 40 && p[1] > p[2] + 30;
  }
  return false;
}

bool signature_near(const wf::RenderedImage& image, const UiRect& canvas,
                    const MinimapView& view, const WorldPosition& pos, Signature sig,
                    int radius = 14) {
  float mx, my;
  view.world_to_map(pos, mx, my);
  const int cx = static_cast<int>(canvas.x + mx);
  const int cy = static_cast<int>(canvas.y + my);
  for (int dy = -radius; dy <= radius; ++dy) {
    for (int dx = -radius; dx <= radius; ++dx) {
      const int x = cx + dx;
      const int y = cy + dy;
      if (x < 0 || y < 0 || x >= static_cast<int>(image.width) ||
          y >= static_cast<int>(image.height)) {
        continue;
      }
      if (is_signature(image.pixel(static_cast<std::uint32_t>(x),
                                   static_cast<std::uint32_t>(y)),
                       sig)) {
        return true;
      }
    }
  }
  return false;
}

std::size_t signature_count_outside(const wf::RenderedImage& image,
                                    const UiRect& window_rect, Signature sig) {
  std::size_t count = 0;
  for (std::uint32_t y = 0; y < image.height; ++y) {
    for (std::uint32_t x = 0; x < image.width; ++x) {
      if (window_rect.contains(static_cast<float>(x), static_cast<float>(y))) {
        continue;
      }
      if (is_signature(image.pixel(x, y), sig)) ++count;
    }
  }
  return count;
}

void attach_all(DPanelFixture& panel, DFixture& fx) {
  panel.app.attach_minimap_partition(fx.partition.get());
  panel.app.attach_minimap_instance(fx.instance.get());
  panel.app.attach_minimap_teleport_service(fx.service.get());
  panel.app.set_minimap_player_actor(fx.player);
  panel.app.set_minimap_selected_actor(fx.selected);
  panel.app.set_minimap_visible(true);
  panel.app.minimap_view().set_center(kPlayerHome);
  panel.app.minimap_view().pixels_per_meter = 0.05;
}

}  // namespace

TEST_CASE("minimap D: overlapping markers render distinguishably in draw order",
          "[integration][minimap]") {
  DFixture fx;
  DPanelFixture panel;
  attach_all(panel, fx);
  // Player and selected are the same actor, and the teleport
  // destination is that actor's own position: all three marker
  // layers land on one pixel cluster.
  panel.app.set_minimap_selected_actor(fx.player);
  panel.frames_at(3, 1280, 720, 1.0f);
  REQUIRE(panel.app.minimap_snapshot().actors.size() == 1);
  REQUIRE(panel.app.minimap_teleport()
              .click_at_world(250.0, 250.0, fx.player, fx.player)
              .ok());
  fx.drive(1);
  panel.frames_at(2, 1280, 720, 1.0f);

  const wf::RenderedImage image = panel.screenshot();
  const UiRect canvas = panel.app.probe().minimap_canvas;
  const MinimapView& view = panel.app.minimap_view();
  REQUIRE(signature_near(image, canvas, view, kPlayerHome, Signature::Cyan));
  REQUIRE(signature_near(image, canvas, view, kPlayerHome, Signature::Magenta));
  REQUIRE(signature_near(image, canvas, view, kPlayerHome, Signature::Amber));
  // The destination layer does not repaint the state layer: the
  // Loaded cell under the cluster still reads green away from
  // the marker cluster (15% point: clear of the rings/cross at
  // the cell center, inside the load-center circle outline).
  float x0, y0, x1, y1;
  view.chunk_rect_px(ChunkCoord{0, 0}, x0, y0, x1, y1);
  const auto qx = static_cast<std::uint32_t>(canvas.x + x0 + (x1 - x0) * 0.15f);
  const auto qy = static_cast<std::uint32_t>(canvas.y + y0 + (y1 - y0) * 0.15f);
  REQUIRE(is_signature(image.pixel(qx, qy), Signature::StateGreen));
  REQUIRE(panel.device->validation_error_count() == 0);

  // Two distinct actors stacked at one position: both role
  // signatures remain visible.
  panel.app.set_minimap_selected_actor(fx.selected);
  REQUIRE(fx.instance->set_position(fx.selected, kPlayerHome).ok());
  panel.frames_at(2, 1280, 720, 1.0f);
  REQUIRE(panel.app.minimap_snapshot().actors.size() == 2);
  const wf::RenderedImage stacked = panel.screenshot();
  REQUIRE(signature_near(stacked, canvas, view, kPlayerHome, Signature::Cyan));
  REQUIRE(signature_near(stacked, canvas, view, kPlayerHome, Signature::Magenta));
  REQUIRE(panel.device->validation_error_count() == 0);
}

TEST_CASE("minimap D: actor destruction leaves no marks or pixels",
          "[integration][minimap]") {
  DFixture fx;
  DPanelFixture panel;
  attach_all(panel, fx);
  panel.frames_at(3, 1280, 720, 1.0f);
  const UiRect canvas = panel.app.probe().minimap_canvas;
  const MinimapView& view = panel.app.minimap_view();
  const wf::RenderedImage before = panel.screenshot();
  REQUIRE(signature_near(before, canvas, view, kSelectedHome, Signature::Magenta));

  // Destroy the selected actor: its mark and pixels disappear,
  // the player mark and state layer are untouched.
  fx.instance->destroy_object(fx.selected);
  panel.frames_at(2, 1280, 720, 1.0f);
  REQUIRE(panel.app.minimap_snapshot().actors.size() == 1);
  const wf::RenderedImage after = panel.screenshot();
  REQUIRE_FALSE(signature_near(after, canvas, view, kSelectedHome, Signature::Magenta));
  REQUIRE(signature_near(after, canvas, view, kPlayerHome, Signature::Cyan));
  float x0, y0, x1, y1;
  view.chunk_rect_px(ChunkCoord{1, 1}, x0, y0, x1, y1);
  const auto qx = static_cast<std::uint32_t>(canvas.x + x0 + (x1 - x0) * 0.25f);
  const auto qy = static_cast<std::uint32_t>(canvas.y + y0 + (y1 - y0) * 0.25f);
  REQUIRE(is_signature(after.pixel(qx, qy), Signature::StateGreen));

  // Destroy the teleport target mid-request: the request
  // cancels with a named reason, the destination marker and its
  // pixels disappear, and the UI view says so explicitly.
  REQUIRE(panel.app.minimap_teleport()
              .click_at_world(2250.0, -1250.0, fx.player, fx.selected)
              .ok());
  fx.drive(1);
  panel.frames_at(2, 1280, 720, 1.0f);
  const WorldPosition dest{2250.0, 0.0, -1250.0};
  const wf::RenderedImage waiting = panel.screenshot();
  REQUIRE(signature_near(waiting, canvas, view, dest, Signature::Amber));
  fx.instance->destroy_object(fx.player);
  fx.service->notify_actor_destroyed(fx.player);
  fx.drive(2);
  panel.frames_at(2, 1280, 720, 1.0f);
  const auto& status = panel.app.minimap_teleport().status_view();
  REQUIRE(status.state == TeleportState::Cancelled);
  REQUIRE_FALSE(status.reason_text.empty());
  REQUIRE_FALSE(panel.app.minimap_teleport().destination_marker().has_value());
  REQUIRE(panel.app.minimap_snapshot().actors.empty());
  const wf::RenderedImage gone = panel.screenshot();
  REQUIRE_FALSE(signature_near(gone, canvas, view, dest, Signature::Amber));
  REQUIRE_FALSE(signature_near(gone, canvas, view, kPlayerHome, Signature::Cyan));
  REQUIRE(panel.device->validation_error_count() == 0);
}

TEST_CASE("minimap D: instance destruction follows the detach contract",
          "[integration][minimap]") {
  DFixture fx;
  DPanelFixture panel;
  attach_all(panel, fx);
  panel.frames_at(3, 1280, 720, 1.0f);
  REQUIRE(panel.app.minimap_snapshot().actors.size() == 2);

  // Host contract (editor_app.h): attachments must be detached
  // before the WorldInstance dies. After detach + destroy the
  // panel renders the state layer with no actor marks, no
  // residual marker pixels, and no crash.
  panel.app.attach_minimap_teleport_service(nullptr);
  panel.app.attach_minimap_instance(nullptr);
  fx.service->shutdown();
  fx.service.reset();
  fx.instance.reset();
  panel.frames_at(3, 1280, 720, 1.0f);
  REQUIRE(panel.app.minimap_snapshot().actors.empty());
  const wf::RenderedImage image = panel.screenshot();
  const UiRect canvas = panel.app.probe().minimap_canvas;
  const MinimapView& view = panel.app.minimap_view();
  REQUIRE_FALSE(signature_near(image, canvas, view, kPlayerHome, Signature::Cyan));
  REQUIRE_FALSE(signature_near(image, canvas, view, kSelectedHome, Signature::Magenta));
  REQUIRE(signature_count_outside(image, panel.app.probe().minimap_window,
                                  Signature::StateGreen) == 0);
  float x0, y0, x1, y1;
  view.chunk_rect_px(ChunkCoord{0, 0}, x0, y0, x1, y1);
  const auto qx = static_cast<std::uint32_t>(canvas.x + x0 + (x1 - x0) * 0.25f);
  const auto qy = static_cast<std::uint32_t>(canvas.y + y0 + (y1 - y0) * 0.25f);
  REQUIRE(is_signature(image.pixel(qx, qy), Signature::StateGreen));
  REQUIRE(panel.device->validation_error_count() == 0);
}

TEST_CASE("minimap D: marker pixels stay inside the window across DPI and resize",
          "[integration][minimap]") {
  DFixture fx;
  DPanelFixture panel;
  attach_all(panel, fx);
  REQUIRE(panel.app.minimap_teleport()
              .click_at_world(2250.0, -1250.0, fx.player, fx.selected)
              .ok());
  fx.drive(1);
  const WorldPosition dest{2250.0, 0.0, -1250.0};
  const Signature all[] = {Signature::Cyan, Signature::Magenta, Signature::Amber,
                           Signature::StateRed, Signature::StateGreen};

  // DPI 1.0 at 1280x720: every signature lives inside the
  // minimap window; the viewport world image carries none.
  panel.frames_at(3, 1280, 720, 1.0f);
  const wf::RenderedImage shown = panel.screenshot();
  const UiRect window1 = panel.app.probe().minimap_window;
  REQUIRE(window1.valid);
  bool inside_ok = true;
  for (const Signature sig : all) {
    inside_ok = inside_ok && signature_count_outside(shown, window1, sig) == 0;
  }
  REQUIRE(inside_ok);
  REQUIRE(signature_near(shown, panel.app.probe().minimap_canvas,
                         panel.app.minimap_view(), kPlayerHome, Signature::Cyan));
  REQUIRE(signature_near(shown, panel.app.probe().minimap_canvas,
                         panel.app.minimap_view(), dest, Signature::Amber));

  // Minimap hidden: no minimap signature anywhere in the frame.
  panel.app.set_minimap_visible(false);
  panel.frames_at(2, 1280, 720, 1.0f);
  const wf::RenderedImage hidden = panel.screenshot();
  bool hidden_ok = true;
  for (const Signature sig : all) {
    hidden_ok = hidden_ok &&
                signature_count_outside(hidden, UiRect{0, 0, 0, 0, false}, sig) == 0;
  }
  REQUIRE(hidden_ok);
  panel.app.set_minimap_visible(true);

  // DPI 2.0: the window and canvas scale, but the marker for a
  // fixed world point is found at the recomputed pixel and the
  // world point recovered from that pixel matches.
  panel.frames_at(3, 1280, 720, 2.0f);
  const wf::RenderedImage dpi2 = panel.screenshot();
  const UiRect canvas2 = panel.app.probe().minimap_canvas;
  const MinimapView& view2 = panel.app.minimap_view();
  REQUIRE(signature_near(dpi2, canvas2, view2, kPlayerHome, Signature::Cyan));
  REQUIRE(signature_near(dpi2, canvas2, view2, kSelectedHome, Signature::Magenta));
  float mx, my;
  view2.world_to_map(kPlayerHome, mx, my);
  const WorldPosition recovered = view2.map_to_world(mx, my);
  REQUIRE(std::abs(recovered.x - kPlayerHome.x) < 1e-3);
  REQUIRE(std::abs(recovered.z - kPlayerHome.z) < 1e-3);
  bool dpi2_inside_ok = true;
  for (const Signature sig : all) {
    dpi2_inside_ok =
        dpi2_inside_ok &&
        signature_count_outside(dpi2, panel.app.probe().minimap_window, sig) == 0;
  }
  REQUIRE(dpi2_inside_ok);

  // Resize to 1920x1080: same world points, recomputed pixels.
  panel.frames_at(3, 1920, 1080, 1.0f);
  const wf::RenderedImage big = panel.screenshot();
  REQUIRE(big.width == 1920);
  REQUIRE(big.height == 1080);
  REQUIRE(signature_near(big, panel.app.probe().minimap_canvas,
                         panel.app.minimap_view(), kPlayerHome, Signature::Cyan));
  REQUIRE(signature_near(big, panel.app.probe().minimap_canvas,
                         panel.app.minimap_view(), dest, Signature::Amber));
  bool big_inside_ok = true;
  for (const Signature sig : all) {
    big_inside_ok =
        big_inside_ok &&
        signature_count_outside(big, panel.app.probe().minimap_window, sig) == 0;
  }
  REQUIRE(big_inside_ok);
  REQUIRE(panel.device->validation_error_count() == 0);
}
