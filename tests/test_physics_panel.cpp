// WF-M5-009 P2: Physics Observatory editor integration tests
// ([observatory]).
//
// Covers the P2 gates P2-01..P2-10 (world switching, world
// destruction, editor close, UI-refresh non-blocking, bounded
// events, Full/Off hash invariance with the panel attached,
// long-run memory stability, multi-instance panels,
// multi-worker race freedom, Shipping/Off defaults) plus debug
// frame correctness vs independent recomputation, region
// wait-explanation records, the anomaly browser, and the O4 /
// S21 retests with the panel live. Timings are measured and
// reported; gates are the O4 P50 bound and the S21 budget.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "alloc_probe.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/physics_panel.h"
#include "weftforge/physics/physics_debug.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_save.h"

using namespace wf::physics;
using namespace wf::editor;
using wf::ErrorCode;
using wf::JobSystem;
using wf::Quat;
using wf::Result;
using wf::Vec3;
namespace w = wf::world;
namespace fs = wf::fs;

namespace {

constexpr std::uint64_t kSalt = 0x095E12ull;
constexpr std::uint64_t kSeed = 20261209ull;

struct PanelWorld {
  PhysicsWorldConfig config;
  std::unique_ptr<JobSystem> jobs;
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;

  explicit PanelWorld(ObservatoryLevel level, std::uint32_t workers = 1) {
    config.observatory_level = level;
    config.terrain_body_id_salt = terrain_body_id_salt_for_world(kSalt);
    if (workers > 1) {
      jobs = std::make_unique<JobSystem>(workers);
      jobs->start();
      config.job_system = jobs.get();
      config.broadphase_workers = workers;
      config.narrowphase_workers = workers;
    }
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    world = std::move(created.value());
  }
  ~PanelWorld() {
    world.reset();
    if (jobs) jobs->stop();
  }

  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = world->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(world->wait_shape_ready(handle.value(), 30.0).ok());
    return handle.value();
  }
  ShapeHandle box(float h = 0.5f) {
    ShapeDesc desc;
    desc.kind = ShapeKind::Box;
    desc.half_extents = Vec3{h, h, h};
    return shape(desc);
  }
  ShapeHandle plane() {
    ShapeDesc desc;
    desc.kind = ShapeKind::Plane;
    desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
    return shape(desc);
  }
  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle handle, Vec3 half,
             Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{71, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = handle;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    REQUIRE(world->register_body(desc).ok());
    return desc.id;
  }
  void activate(w::ChunkCoord coord) {
    REQUIRE(world->activate_region(coord).ok());
    REQUIRE(world->mark_region_static_ready(coord).ok());
  }
  void steps(int n) {
    for (int i = 0; i < n; ++i) world->step_once();
  }
  void build_tower(int boxes = 10) {
    activate(w::ChunkCoord{0, 0});
    add(BodyType::Static, w::WorldPosition{250.0, 0.0, 250.0}, plane(),
        Vec3{300.0f, 1.0f, 300.0f});
    const ShapeHandle box_handle = box();
    for (int i = 0; i < boxes; ++i) {
      add(BodyType::Dynamic, w::WorldPosition{100.0, 0.5 + i * 1.0, 250.0}, box_handle,
          Vec3{0.5f, 0.5f, 0.5f});
    }
  }
};

std::string capture_hash(PhysicsWorld& world) {
  wf::Sha256Hasher hasher;
  for (w::ChunkCoord coord : world.active_regions()) {
    auto state = world.capture_chunk_state(coord);
    REQUIRE(state.ok());
    auto bytes = serialize_chunk_state(state.value(), 0, world.step_index());
    REQUIRE(bytes.ok());
    hasher.update(bytes.value().data(), bytes.value().size());
  }
  return hasher.finish().hex();
}

double reference_percentile(std::vector<double> values, double p) {
  if (values.empty()) return 0.0;
  std::sort(values.begin(), values.end());
  const double rank = std::ceil(p / 100.0 * static_cast<double>(values.size()));
  const std::size_t index =
      rank < 1.0 ? 0 : std::min(values.size() - 1, static_cast<std::size_t>(rank) - 1);
  return values[index];
}

double elapsed_ms(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
      .count();
}

// Independent world-AABB recomputation: rotate the 8 local
// corners and take min/max (deliberately not the production
// |R| * he formula).
void reference_world_aabb(const w::WorldPosition& position, const Quat& orientation,
                          const Vec3& half, w::WorldPosition& out_min,
                          w::WorldPosition& out_max) {
  bool first = true;
  for (int i = 0; i < 8; ++i) {
    const Vec3 corner{(i & 1) ? half.x : -half.x, (i & 2) ? half.y : -half.y,
                      (i & 4) ? half.z : -half.z};
    const Vec3 rotated = orientation.rotate(corner);
    const w::WorldPosition world{position.x + rotated.x, position.y + rotated.y,
                                 position.z + rotated.z};
    if (first) {
      out_min = world;
      out_max = world;
      first = false;
    } else {
      out_min.x = std::min(out_min.x, world.x);
      out_min.y = std::min(out_min.y, world.y);
      out_min.z = std::min(out_min.z, world.z);
      out_max.x = std::max(out_max.x, world.x);
      out_max.y = std::max(out_max.y, world.y);
      out_max.z = std::max(out_max.z, world.z);
    }
  }
}

}  // namespace

TEST_CASE("physics panel debug frame matches independent recomputation", "[observatory]") {
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(10);
  // One rotated body so the AABB check exercises orientation.
  const ShapeHandle box_handle = scene.box();
  BodyDesc rotated;
  rotated.id = BodyId{71, 900};
  rotated.type = BodyType::Dynamic;
  rotated.position = w::WorldPosition{150.0, 5.0, 250.0};
  rotated.orientation = Quat::from_axis_angle(Vec3{0.0f, 0.0f, 1.0f}, 0.6f).normalized();
  rotated.shape = box_handle;
  auto required = scene.world->shape_required_half_extents(box_handle, rotated.orientation);
  REQUIRE(required.ok());
  rotated.collider_half_extents = required.value();
  REQUIRE(scene.world->register_body(rotated).ok());
  scene.steps(120);

  const PhysicsDebugFrame frame = scene.world->debug_frame();
  REQUIRE(frame.step_index == scene.world->step_index());
  REQUIRE(frame.total_bodies == scene.world->body_count());
  REQUIRE(frame.bodies.size() == frame.total_bodies);
  REQUIRE(!frame.any_truncated());
  REQUIRE(physics_debug_frame_checksum(frame) == frame.checksum);

  // Contacts: independent sum over the published manifolds.
  std::size_t expected_points = 0;
  const auto manifolds = scene.world->contact_manifolds();
  REQUIRE(manifolds != nullptr);
  for (const ContactManifold& manifold : *manifolds) expected_points += manifold.points.size();
  REQUIRE(frame.total_contact_points == expected_points);
  REQUIRE(frame.contacts.size() == expected_points);
  REQUIRE(frame.total_contact_points > 0);
  for (const DebugContactPoint& point : frame.contacts) {
    const float length = std::sqrt(point.normal.x * point.normal.x +
                                   point.normal.y * point.normal.y +
                                   point.normal.z * point.normal.z);
    REQUIRE(length == Catch::Approx(1.0f).margin(1e-4));
    REQUIRE(point.body_a.valid());
    REQUIRE(point.body_b.valid());
  }

  // Bodies: AABBs vs corner-rotation reference; sleep/island
  // readouts vs body_state/body_island.
  for (const DebugBody& body : frame.bodies) {
    auto state = scene.world->body_state(body.id);
    REQUIRE(state.ok());
    w::WorldPosition ref_min, ref_max;
    reference_world_aabb(state.value().position, state.value().orientation,
                         state.value().collider_half_extents, ref_min, ref_max);
    REQUIRE(body.aabb_min.x == Catch::Approx(ref_min.x).margin(1e-5));
    REQUIRE(body.aabb_min.y == Catch::Approx(ref_min.y).margin(1e-5));
    REQUIRE(body.aabb_min.z == Catch::Approx(ref_min.z).margin(1e-5));
    REQUIRE(body.aabb_max.x == Catch::Approx(ref_max.x).margin(1e-5));
    REQUIRE(body.aabb_max.y == Catch::Approx(ref_max.y).margin(1e-5));
    REQUIRE(body.aabb_max.z == Catch::Approx(ref_max.z).margin(1e-5));
    REQUIRE(body.sleeping == state.value().sleeping);
    auto island = scene.world->body_island(body.id);
    REQUIRE(island.ok());
    if (island.value().has_value()) {
      REQUIRE(body.island_index ==
              static_cast<std::int32_t>(island.value()->island_index));
      REQUIRE(body.island_sleeping == island.value()->sleeping);
    } else {
      REQUIRE(body.island_index == -1);
    }
  }

  // Islands: bounds contain every member AABB; counts sum to
  // the number of islanded bodies.
  std::size_t islanded = 0;
  for (const DebugBody& body : frame.bodies) {
    if (body.island_index < 0) continue;
    ++islanded;
    const DebugIsland* owner = nullptr;
    for (const DebugIsland& island : frame.islands) {
      if (static_cast<std::int32_t>(island.island_index) == body.island_index) owner = &island;
    }
    REQUIRE(owner != nullptr);
    REQUIRE(body.aabb_min.x >= owner->aabb_min.x - 1e-9);
    REQUIRE(body.aabb_min.y >= owner->aabb_min.y - 1e-9);
    REQUIRE(body.aabb_min.z >= owner->aabb_min.z - 1e-9);
    REQUIRE(body.aabb_max.x <= owner->aabb_max.x + 1e-9);
    REQUIRE(body.aabb_max.y <= owner->aabb_max.y + 1e-9);
    REQUIRE(body.aabb_max.z <= owner->aabb_max.z + 1e-9);
  }
  std::size_t member_sum = 0;
  for (const DebugIsland& island : frame.islands) member_sum += island.member_count;
  REQUIRE(member_sum == islanded);
  REQUIRE(frame.total_islands == frame.islands.size());

  // Regions: bounds on the 500 m grid.
  REQUIRE(frame.total_regions == 1);
  REQUIRE(frame.regions[0].coord == w::ChunkCoord{0, 0});
  REQUIRE(frame.regions[0].size_m == w::kChunkSizeMeters);
  REQUIRE(frame.regions[0].origin.x == w::chunk_origin(w::ChunkCoord{0, 0}).x);
  REQUIRE(frame.regions[0].bodies_homed == frame.total_bodies);

  // Caps: named truncation with true totals.
  DebugFrameCaps caps;
  caps.max_bodies = 3;
  caps.max_contact_points = 2;
  caps.max_islands = 0;
  const PhysicsDebugFrame capped = scene.world->debug_frame(caps);
  REQUIRE(capped.bodies.size() == 3);
  REQUIRE(capped.bodies_truncated);
  REQUIRE(capped.total_bodies == frame.total_bodies);
  REQUIRE(capped.contacts.size() == 2);
  REQUIRE(capped.contacts_truncated);
  REQUIRE(capped.islands.empty());
  REQUIRE(capped.islands_truncated == (frame.total_islands > 0));
  REQUIRE(physics_debug_frame_checksum(capped) == capped.checksum);
}

TEST_CASE("physics panel P2-01 world switching never cross-contaminates", "[observatory]") {
  PanelWorld world_a(ObservatoryLevel::Full);
  world_a.build_tower(5);
  PanelWorld world_b(ObservatoryLevel::Full);
  world_b.build_tower(9);
  world_a.steps(60);
  world_b.steps(30);

  PhysicsPanelModel model;
  std::uint64_t previous_token = 0;
  for (int round = 0; round < 20; ++round) {
    PanelWorld& current = (round % 2 == 0) ? world_a : world_b;
    model.attach(current.world.get());
    REQUIRE(model.world_token() != previous_token);
    REQUIRE(model.publish_debug_frame());
    REQUIRE(model.refresh_now());
    const PhysicsSnapshot* snap = model.snapshot();
    REQUIRE(snap != nullptr);
    REQUIRE(snap->current.bodies_total == current.world->body_count());
    REQUIRE(snap->step_index == current.world->step_index());
    const auto frame = model.debug_frame();
    REQUIRE(frame != nullptr);
    REQUIRE(frame->total_bodies == current.world->body_count());
    REQUIRE(frame->step_index == current.world->step_index());
    REQUIRE(physics_debug_frame_checksum(*frame) == frame->checksum);
    // A stale producer holding the previous world's token is
    // rejected and counted.
    if (previous_token != 0) {
      auto stale = std::make_shared<const PhysicsDebugFrame>(current.world->debug_frame());
      const std::uint64_t rejected_before = model.buffer().stats().rejected_stale;
      REQUIRE(!model.buffer().publish(previous_token, stale));
      REQUIRE(model.buffer().stats().rejected_stale == rejected_before + 1);
      // The displayed frame is still the current world's.
      REQUIRE(model.debug_frame()->total_bodies == current.world->body_count());
    }
    previous_token = model.world_token();
    current.steps(3);
  }
}

TEST_CASE("physics panel P2-02 world destruction leaves no dangling reference",
          "[observatory]") {
  PhysicsPanelModel model;
  std::shared_ptr<const PhysicsDebugFrame> held_frame;
  {
    PanelWorld scene(ObservatoryLevel::Full);
    scene.build_tower(6);
    scene.steps(60);
    model.attach(scene.world.get());
    REQUIRE(model.publish_debug_frame());
    REQUIRE(model.refresh_now());
    held_frame = model.debug_frame();
    REQUIRE(held_frame != nullptr);
    // Host contract: detach before the world dies.
    model.detach();
  }  // world destroyed here
  REQUIRE(!model.attached());
  REQUIRE(model.snapshot() == nullptr);
  REQUIRE(model.debug_frame() == nullptr);
  REQUIRE(model.retained_bytes() == 0);
  REQUIRE(model.buffer().acquire() == nullptr);
  REQUIRE(!model.refresh_now());
  REQUIRE(!model.publish_debug_frame());
  // The frame acquired before destruction is value data: still
  // whole and readable after the world is gone.
  REQUIRE(held_frame->total_bodies == 7);
  REQUIRE(physics_debug_frame_checksum(*held_frame) == held_frame->checksum);
}

TEST_CASE("physics panel P2-04 high-rate UI refresh never blocks physics",
          "[observatory]") {
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(10);
  scene.steps(60);
  PhysicsPanelModel model;
  model.attach(scene.world.get());
  model.set_refresh_hz(1000.0);

  // Throttle: 10000 refresh_if_due calls inside one instant pull
  // at most once.
  REQUIRE(model.refresh_if_due(100.0));
  const std::uint64_t pulls = model.refresh_count();
  for (int i = 0; i < 10000; ++i) model.refresh_if_due(100.0);
  REQUIRE(model.refresh_count() == pulls);

  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> consumer_reads{0};
  std::atomic<std::uint64_t> checksum_failures{0};
  std::thread consumer([&] {
    double clock = 200.0;
    while (!stop.load(std::memory_order_relaxed)) {
      clock += 0.001;
      model.refresh_if_due(clock);
      std::uint64_t sequence = 0;
      auto frame = model.buffer().acquire(&sequence);
      if (frame != nullptr) {
        if (physics_debug_frame_checksum(*frame) != frame->checksum) {
          checksum_failures.fetch_add(1);
        }
        consumer_reads.fetch_add(1);
      }
      (void)model.query_anomalies(AnomalyFilter{});
    }
  });

  double max_publish_ms = 0.0;
  const auto started = std::chrono::steady_clock::now();
  for (int step = 0; step < 300; ++step) {
    scene.world->step_once();
    if (step % 5 == 0) {
      const auto publish_started = std::chrono::steady_clock::now();
      REQUIRE(model.publish_debug_frame());
      max_publish_ms = std::max(max_publish_ms, elapsed_ms(publish_started));
    }
  }
  const double producer_ms = elapsed_ms(started);
  stop.store(true);
  consumer.join();
  INFO("producer_ms=" << producer_ms << " max_publish_ms=" << max_publish_ms
       << " consumer_reads=" << consumer_reads.load());
  REQUIRE(checksum_failures.load() == 0);
  REQUIRE(consumer_reads.load() > 0);
  // Publish includes frame build (O(bodies)); the buffer swap
  // itself is sub-millisecond. The bound proves the UI storm
  // never stalls the producer beyond one frame build.
  REQUIRE(max_publish_ms < 50.0);
  // UI refresh never records steps: the ring holds exactly the
  // steps the physics thread ran.
  REQUIRE(scene.world->observatory().window_size() ==
          std::min<std::size_t>(360, kObservatoryRingCapacity));
  REQUIRE(scene.world->step_index() == 360);
}

TEST_CASE("physics panel P2-05 anomaly events are bounded with visible loss",
          "[observatory]") {
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(3);
  PhysicsObservatory& observatory = scene.world->observatory();
  const BodyId body{71, 42};
  for (std::uint64_t i = 0; i < 5000; ++i) {
    observatory.record_anomaly(AnomalyKind::VelocityClamp, i, body, w::ChunkCoord{0, 0},
                               static_cast<int>(PhysicsStage::VelocitySolve), 1);
  }
  const std::vector<AnomalyEvent> events = observatory.anomaly_events();
  REQUIRE(events.size() == kAnomalyEventRingCapacity);
  const AnomalySummary summary = observatory.anomaly_summary();
  REQUIRE(summary.events_emitted == 5000);
  REQUIRE(summary.events_dropped_overflow == 5000 - kAnomalyEventRingCapacity);
  REQUIRE(summary.counts[static_cast<std::size_t>(AnomalyKind::VelocityClamp)] == 5000);

  const AnomalyQueryResult all = query_anomaly_events(events, summary, AnomalyFilter{});
  REQUIRE(all.total_in_ring == kAnomalyEventRingCapacity);
  REQUIRE(all.lost_events == summary.events_dropped_overflow);
  REQUIRE(all.sequence_gap == 0);  // retained sequences are contiguous
  REQUIRE(all.first_sequence == summary.events_dropped_overflow + 1);
  REQUIRE(all.last_sequence == 5000);
  REQUIRE(all.total_matching == kAnomalyEventRingCapacity);

  // Filters: kind, step range, body, stage, cap.
  AnomalyFilter by_step;
  by_step.step_min = 4900;
  by_step.step_max = 4999;
  const AnomalyQueryResult stepped = query_anomaly_events(events, summary, by_step);
  REQUIRE(stepped.total_matching == 100);
  for (const AnomalyEvent& event : stepped.matches) {
    REQUIRE(event.step_index >= 4900);
    REQUIRE(event.step_index <= 4999);
  }
  AnomalyFilter by_body;
  by_body.body = BodyId{71, 999};
  REQUIRE(query_anomaly_events(events, summary, by_body).total_matching == 0);
  AnomalyFilter by_kind;
  by_kind.kind = AnomalyKind::CcdClamp;
  REQUIRE(query_anomaly_events(events, summary, by_kind).total_matching == 0);
  AnomalyFilter capped;
  capped.max_results = 10;
  const AnomalyQueryResult capped_result = query_anomaly_events(events, summary, capped);
  REQUIRE(capped_result.matches.size() == 10);
  REQUIRE(capped_result.total_matching == kAnomalyEventRingCapacity);
  REQUIRE(capped_result.truncated_by_cap);
}

TEST_CASE("physics panel P2-06 Full with panel matches Off hash", "[observatory]") {
  PanelWorld off(ObservatoryLevel::Off);
  off.build_tower(10);
  PanelWorld full(ObservatoryLevel::Full);
  full.build_tower(10);
  PhysicsPanelModel model;
  model.attach(full.world.get());
  for (int round = 0; round < 10; ++round) {
    off.steps(30);
    full.steps(30);
    REQUIRE(model.publish_debug_frame());
    REQUIRE(model.refresh_now());
    (void)model.query_anomalies(AnomalyFilter{});
    (void)full.world->debug_frame();
  }
  REQUIRE(capture_hash(*off.world) == capture_hash(*full.world));
  REQUIRE(model.refresh_count() == 10);
  REQUIRE(model.frame_build_count() == 10);
}

TEST_CASE("physics panel P2-07 long run has no continuous memory growth", "[observatory]") {
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(10);
  PhysicsPanelModel model;
  model.attach(scene.world.get());
  // Warm up past the ring capacity so every bounded structure
  // (ring, window vector, frame) is at its steady-state size
  // before measuring growth.
  scene.steps(700);
  REQUIRE(model.publish_debug_frame());
  REQUIRE(model.refresh_now());
  const std::uint64_t observatory_bytes = scene.world->observatory().memory_bytes();
  const std::uint64_t retained_warm = model.retained_bytes();
  const std::int64_t live_warm = allocprobe::g_live.load(std::memory_order_relaxed);
  for (int round = 0; round < 60; ++round) {
    scene.steps(50);
    REQUIRE(model.publish_debug_frame());
    REQUIRE(model.refresh_now());
  }
  REQUIRE(scene.world->step_index() == 3700);
  // Observatory storage is fixed-capacity: identical bytes after
  // 3000 more steps (ring full since step 600; no region waits
  // in this scene).
  REQUIRE(scene.world->observatory().memory_bytes() == observatory_bytes);
  REQUIRE(scene.world->observatory().window_size() == kObservatoryRingCapacity);
  REQUIRE(scene.world->observatory().ring_overwrites() == 3700 - kObservatoryRingCapacity);
  // Panel retained bytes: bounded by one snapshot + one frame +
  // fixed window; no growth trend.
  const std::uint64_t retained_after = model.retained_bytes();
  INFO("retained warm=" << retained_warm << " after=" << retained_after);
  REQUIRE(retained_after <= retained_warm + 64 * 1024);
  const std::int64_t live_after = allocprobe::g_live.load(std::memory_order_relaxed);
  INFO("live warm=" << live_warm << " after=" << live_after);
  REQUIRE(live_after <= live_warm + 256 * 1024);
}

TEST_CASE("physics panel P2-08 multiple panels share without double accounting",
          "[observatory]") {
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(6);
  scene.steps(90);

  // Subscription idempotence on one buffer.
  PhysicsDebugBuffer buffer;
  buffer.bind(5);
  auto first = buffer.subscribe(7);
  auto second = buffer.subscribe(7);
  REQUIRE(buffer.stats().subscribers == 1);
  auto third = buffer.subscribe(8);
  REQUIRE(buffer.stats().subscribers == 2);
  second.reset();
  REQUIRE(buffer.stats().subscribers == 1);  // id 7 still held by `first`
  first.reset();
  REQUIRE(buffer.stats().subscribers == 1);
  third.reset();
  REQUIRE(buffer.stats().subscribers == 0);

  // Two panel instances on one world: independent buffers, equal
  // snapshots, anomaly counts never doubled by consumption.
  PhysicsPanelModel panel_a;
  PhysicsPanelModel panel_b;
  panel_a.attach(scene.world.get());
  panel_b.attach(scene.world.get());
  REQUIRE(panel_a.publish_debug_frame());
  REQUIRE(panel_b.publish_debug_frame());
  REQUIRE(panel_a.refresh_now());
  REQUIRE(panel_b.refresh_now());
  REQUIRE(panel_a.snapshot()->step_index == panel_b.snapshot()->step_index);
  REQUIRE(panel_a.snapshot()->current.bodies_total ==
          panel_b.snapshot()->current.bodies_total);
  const AnomalySummary world_summary = scene.world->observatory().anomaly_summary();
  REQUIRE(panel_a.snapshot()->anomalies.events_emitted == world_summary.events_emitted);
  REQUIRE(panel_b.snapshot()->anomalies.events_emitted == world_summary.events_emitted);
  (void)panel_a.query_anomalies(AnomalyFilter{});
  (void)panel_b.query_anomalies(AnomalyFilter{});
  REQUIRE(scene.world->observatory().anomaly_summary().events_emitted ==
          world_summary.events_emitted);

  // Detaching one instance leaves the other fully functional.
  panel_a.detach();
  scene.steps(10);
  REQUIRE(panel_b.publish_debug_frame());
  REQUIRE(panel_b.refresh_now());
  REQUIRE(panel_b.snapshot()->step_index == scene.world->step_index());
  REQUIRE(!panel_a.refresh_now());
}

TEST_CASE("physics panel P2-09 multi-worker stepping with concurrent consumers is race-free",
          "[observatory]") {
  PanelWorld reference(ObservatoryLevel::Off, 1);
  reference.build_tower(10);
  reference.steps(240);

  PanelWorld scene(ObservatoryLevel::Full, 4);
  scene.build_tower(10);
  PhysicsPanelModel model;
  model.attach(scene.world.get());

  std::atomic<bool> stop{false};
  std::atomic<std::uint64_t> checksum_failures{0};
  std::atomic<std::uint64_t> torn_steps{0};
  const auto consumer_body = [&] {
    std::uint64_t last_step = 0;
    std::uint64_t iterations = 0;
    while (!stop.load(std::memory_order_relaxed)) {
      std::uint64_t sequence = 0;
      auto frame = model.buffer().acquire(&sequence);
      if (frame != nullptr) {
        if (physics_debug_frame_checksum(*frame) != frame->checksum) {
          checksum_failures.fetch_add(1);
        }
        if (frame->step_index < last_step) torn_steps.fetch_add(1);
        last_step = frame->step_index;
      }
      // Concurrent snapshot pulls against the stepping world:
      // the observatory mutex must keep every snapshot whole.
      if (++iterations % 16 == 0) {
        auto snapshot = scene.world->observatory_snapshot();
        if (snapshot.ok()) {
          const PhysicsSnapshot& snap = snapshot.value();
          if (snap.window_steps != snap.window_records.size()) torn_steps.fetch_add(1);
          if (snap.window_steps > 0 &&
              snap.window_records.back().step_index != snap.window_last_step) {
            torn_steps.fetch_add(1);
          }
          if (snap.stages[0].samples != snap.window_steps) torn_steps.fetch_add(1);
        }
      }
    }
  };
  std::thread consumer_a(consumer_body);
  std::thread consumer_b(consumer_body);
  for (int step = 0; step < 240; ++step) {
    scene.world->step_once();
    if (step % 4 == 0) REQUIRE(model.publish_debug_frame());
  }
  stop.store(true);
  consumer_a.join();
  consumer_b.join();
  REQUIRE(checksum_failures.load() == 0);
  REQUIRE(torn_steps.load() == 0);
  // Worker count + observation + concurrent consumption do not
  // change simulation results.
  REQUIRE(capture_hash(*scene.world) == capture_hash(*reference.world));
}

TEST_CASE("physics panel P2-10 shipping defaults and level selection", "[observatory]") {
#if defined(WF_SHIPPING)
  REQUIRE(kDefaultObservatoryLevel == ObservatoryLevel::Off);
#else
  REQUIRE(kDefaultObservatoryLevel == ObservatoryLevel::Counters);
#endif
  PhysicsWorldConfig config;
  REQUIRE(config.observatory_level == kDefaultObservatoryLevel);
  // Off performs zero observatory allocation and refuses
  // snapshots by name (P1 contract, re-asserted for P2-10).
  PanelWorld off(ObservatoryLevel::Off);
  REQUIRE(off.world->observatory().memory_bytes() == sizeof(PhysicsObservatory));
  auto snapshot = off.world->observatory_snapshot();
  REQUIRE(!snapshot.ok());
  REQUIRE(snapshot.error().code == ErrorCode::Unavailable);
  // The panel on an Off world reports the named error instead
  // of fabricating data.
  PhysicsPanelModel model;
  model.attach(off.world.get());
  REQUIRE(!model.refresh_now());
  REQUIRE(model.snapshot() == nullptr);
  REQUIRE(model.snapshot_error_count() == 1);
  REQUIRE(!model.last_error().empty());
}

TEST_CASE("physics panel region wait explanation covers demand deferral activation",
          "[observatory]") {
  JobSystem jobs(2);
  jobs.start();
  struct FlatSource final : w::IChunkContentSource {
    Result<w::ChunkContent> load(w::ChunkCoord coord) override {
      w::ChunkContent content;
      content.coord = coord;
      content.height_grid.assign(
          static_cast<std::size_t>(w::kHeightGridSize * w::kHeightGridSize), 0.0f);
      content.byte_size = 1024;
      return content;
    }
  } source;
  w::PartitionConfig pcfg;
  pcfg.max_loaded_chunks = 100000;
  pcfg.max_bytes = 1ull << 30;
  pcfg.hysteresis_m = 250.0;
  w::WorldPartition partition(jobs, source, pcfg);
  PanelWorld scene(ObservatoryLevel::Full);
  RegionBudgetConfig budget;
  budget.max_active_regions = 2;
  REQUIRE(scene.world->set_region_budget(budget).ok());
  w::LoadCenter center;
  center.id = 1;
  center.kind = w::LoadCenterKind::Player;
  center.position = w::WorldPosition{250.0, 0.0, 250.0};
  center.radius_m = 900.0;
  partition.set_load_centers({center});
  for (int i = 0; i < 90; ++i) {
    partition.update();
    REQUIRE(scene.world->sync_regions(partition).ok());
    scene.world->step_once();
  }
  auto snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  const std::vector<RegionWaitRecord>& waits = snapshot.value().region_waits;
  REQUIRE(!waits.empty());
  std::size_t deferred = 0;
  for (const RegionWaitRecord& record : waits) {
    if (record.outcome == RegionWaitOutcome::Deferred) {
      ++deferred;
      REQUIRE(record.deferral_count >= 1);
      REQUIRE(record.last_deferral_category ==
              static_cast<int>(RegionBudgetCategory::ActiveRegions));
      REQUIRE(record.last_deferral_limit == 2);
      REQUIRE(record.last_deferral_occupancy >= 2);
      REQUIRE(record.first_deferral_step >= record.demand_step);
      REQUIRE(record.wait_steps() == record.outcome_step - record.demand_step);
    }
  }
  REQUIRE(deferred > 0);

  REQUIRE(scene.world->set_region_budget(RegionBudgetConfig{}).ok());
  for (int i = 0; i < 90; ++i) {
    partition.update();
    REQUIRE(scene.world->sync_regions(partition).ok());
    scene.world->step_once();
  }
  snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  std::size_t activated_after_deferral = 0;
  for (const RegionWaitRecord& record : snapshot.value().region_waits) {
    if (record.outcome == RegionWaitOutcome::Active && record.deferral_count > 0) {
      ++activated_after_deferral;
      REQUIRE(record.created);
      REQUIRE(record.demand_step <= record.created_step);
      REQUIRE(record.created_step <= record.static_ready_step);
      REQUIRE(record.wait_steps() == record.static_ready_step - record.demand_step);
      REQUIRE(record.static_pending_steps() ==
              record.static_ready_step - record.created_step);
    }
  }
  REQUIRE(activated_after_deferral > 0);
  jobs.stop();
}

TEST_CASE("physics panel O4 retest with panel live stays within overhead bound",
          "[observatory]") {
  PanelWorld off(ObservatoryLevel::Off);
  PanelWorld full(ObservatoryLevel::Full);
  for (PanelWorld* scene : {&off, &full}) {
    scene->activate(w::ChunkCoord{0, 0});
    scene->add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, scene->plane(),
               Vec3{100.0f, 1.0f, 100.0f});
    const ShapeHandle box_handle = scene->box();
    int placed = 0;
    for (int layer = 0; layer < 3 && placed < 257; ++layer) {
      for (int gx = 0; gx < 10 && placed < 257; ++gx) {
        for (int gz = 0; gz < 10 && placed < 257; ++gz) {
          scene->add(BodyType::Dynamic,
                     w::WorldPosition{95.0 + gx * 1.05, 0.5 + layer * 1.05, 245.0 + gz * 1.05},
                     box_handle, Vec3{0.5f, 0.5f, 0.5f});
          ++placed;
        }
      }
    }
    scene->steps(60);
  }
  PhysicsPanelModel model;
  model.attach(full.world.get());
  REQUIRE(model.publish_debug_frame());
  REQUIRE(model.refresh_now());

  std::vector<double> off_ms;
  std::vector<double> full_ms;
  double frame_build_ms_total = 0.0;
  double snapshot_ms_total = 0.0;
  const auto timed_step = [](PhysicsWorld& world, std::vector<double>& out) {
    const auto started = std::chrono::steady_clock::now();
    world.step_once();
    out.push_back(elapsed_ms(started));
  };
  for (int i = 0; i < 600; ++i) {
    // Alternate pair order to cancel slow VM drift between the
    // two series.
    if (i % 2 == 0) {
      timed_step(*off.world, off_ms);
      timed_step(*full.world, full_ms);
    } else {
      timed_step(*full.world, full_ms);
      timed_step(*off.world, off_ms);
    }
    // Panel work happens strictly outside the timed step: frame
    // build + snapshot pull at a 10 Hz-equivalent cadence.
    if (i % 6 == 0) {
      const auto frame_started = std::chrono::steady_clock::now();
      REQUIRE(model.publish_debug_frame());
      frame_build_ms_total += elapsed_ms(frame_started);
      const auto snapshot_started = std::chrono::steady_clock::now();
      REQUIRE(model.refresh_now());
      snapshot_ms_total += elapsed_ms(snapshot_started);
    }
  }
  const double off_p50 = reference_percentile(off_ms, 50.0);
  const double full_p50 = reference_percentile(full_ms, 50.0);
  const double off_p95 = reference_percentile(off_ms, 95.0);
  const double full_p95 = reference_percentile(full_ms, 95.0);
  const double off_p99 = reference_percentile(off_ms, 99.0);
  const double full_p99 = reference_percentile(full_ms, 99.0);
  INFO("off p50=" << off_p50 << " p95=" << off_p95 << " p99=" << off_p99);
  INFO("full+panel p50=" << full_p50 << " p95=" << full_p95 << " p99=" << full_p99);
  INFO("p50 overhead ratio=" << (off_p50 > 0 ? full_p50 / off_p50 : 0));
  INFO("panel frame build avg ms=" << frame_build_ms_total / 100.0
       << " snapshot pull avg ms=" << snapshot_ms_total / 100.0);
  REQUIRE(full_p50 <= off_p50 * 1.01);
}

TEST_CASE("physics panel S21 re-run with panel attached stays within budget",
          "[observatory]") {
  constexpr std::int64_t kBudget = 500 * 640 + 128 * 1024;  // 451,072 B
  auto dir = fs::make_temp_directory("wf_panel_s21");
  REQUIRE(dir.ok());
  auto instance = w::WorldInstance::create("panel-s21", kSeed, kSalt);
  REQUIRE(instance != nullptr);
  PanelWorld scene(ObservatoryLevel::Full);
  const ShapeHandle box_handle = scene.box();
  constexpr int kChunks = 64;
  for (int c = 0; c < kChunks; ++c) {
    scene.activate(w::ChunkCoord{c, 0});
    for (int i = 0; i < 500; ++i) {
      scene.add(BodyType::Dynamic,
                w::WorldPosition{c * 500.0 + 10.0 + (i % 25) * 4.0, 0.5,
                                 10.0 + (i / 25) * 4.0},
                box_handle, Vec3{0.5f, 0.5f, 0.5f});
    }
  }
  scene.steps(2);
  PhysicsPanelModel model;
  model.attach(scene.world.get());
  REQUIRE(model.publish_debug_frame());
  REQUIRE(model.refresh_now());
  REQUIRE(model.retained_bytes() > 0);
  std::vector<w::ChunkCoord> coords;
  for (int c = 0; c < kChunks; ++c) coords.push_back(w::ChunkCoord{c, 0});
  std::int64_t peak = 0;
  {
    allocprobe::Window window;
    auto saved = save_world_and_physics(*instance, *scene.world, dir.value(), coords);
    peak = window.peak();
    REQUIRE(saved.ok());
    REQUIRE(saved.value().physics.bodies_saved == 64u * 500u);
  }
  INFO("64-chunk Full+panel save peak: " << peak << " budget: " << kBudget);
  REQUIRE(peak <= kBudget);
  // Panel still functional after the save; persistence tab data
  // observed the save.
  REQUIRE(model.refresh_now());
  REQUIRE(model.snapshot()->persistence.saves == 1);
}

TEST_CASE("physics panel P2-03 editor renders panel and close releases buffer",
          "[observatory][integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  std::unique_ptr<wf::rhi::Device> device = std::move(created.value());
  wf::WindowDesc window_desc;
  window_desc.width = 1280;
  window_desc.height = 720;
  auto win = wf::create_window(window_desc);
  REQUIRE(win.ok());
  std::unique_ptr<wf::Window> window = std::move(win.value());
  auto sc = device->create_swapchain(*window, 1280, 720);
  REQUIRE(sc.ok());
  const wf::rhi::SwapchainHandle swapchain = sc.value();

  EditorApp app;
  REQUIRE(app.init(*device, device->swapchain_format(swapchain)).ok());
  PanelWorld scene(ObservatoryLevel::Full);
  scene.build_tower(8);
  scene.steps(120);
  app.attach_physics_world(scene.world.get());
  REQUIRE(app.physics_panel().publish_debug_frame());
  app.set_physics_panel_visible(true);
  app.physics_panel().viz().viewport_overlay = true;

  const auto frame = [&] {
    window->poll_events();
    wf::InputState input;
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = window->drain_events();
    for (const wf::WindowEvent& event : events) input.apply(event);
    REQUIRE(app.frame(*device, events, input, 1280, 720, 1.0f, 1.0f / 60.0f).ok());
  };
  frame();
  frame();
  REQUIRE(app.probe().physics_visible);
  REQUIRE(app.probe().physics_window.valid);
  REQUIRE(app.physics_panel().has_snapshot());
  REQUIRE(app.physics_panel().snapshot()->current.bodies_total == 9);
  REQUIRE(app.probe().physics_overlay_lines > 0);

  // Every tab renders without error and the Debug View canvas
  // gets a real layout rect.
  const PhysicsPanelTab tabs[] = {PhysicsPanelTab::Overview, PhysicsPanelTab::Stages,
                                  PhysicsPanelTab::ContactsIslands, PhysicsPanelTab::History,
                                  PhysicsPanelTab::Memory, PhysicsPanelTab::Cook,
                                  PhysicsPanelTab::Regions, PhysicsPanelTab::Persistence,
                                  PhysicsPanelTab::Anomalies, PhysicsPanelTab::DebugView};
  for (PhysicsPanelTab tab : tabs) {
    app.physics_panel().set_tab(tab);
    frame();  // forced selection applies
    frame();  // selected tab content draws
    REQUIRE(app.probe().physics_window.valid);
    REQUIRE(app.physics_panel().tab() == tab);
    REQUIRE(!app.physics_panel().tab_force_pending());
  }
  INFO("debug frame present: " << (app.physics_panel().debug_frame() != nullptr));
  REQUIRE(app.physics_panel().debug_frame() != nullptr);
  REQUIRE(app.probe().physics_canvas.valid);
  auto image = app.screenshot(*device, 1920, 1080);
  REQUIRE(image.ok());
  REQUIRE(image.value().width == 1920);
  REQUIRE(image.value().height == 1080);

  // Editor close: shutdown detaches and releases everything.
  REQUIRE(app.physics_panel().retained_bytes() > 0);
  app.shutdown(*device);
  REQUIRE(!app.physics_panel().attached());
  REQUIRE(app.physics_panel().snapshot() == nullptr);
  REQUIRE(app.physics_panel().retained_bytes() == 0);
  REQUIRE(app.physics_panel().buffer().acquire() == nullptr);
  REQUIRE(!app.physics_panel_visible());
  device->destroy_swapchain(swapchain);
}
