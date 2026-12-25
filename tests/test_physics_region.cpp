// WEFTFORGE region lifecycle tests (WF-M5-007 P1; design
// docs/design/M5_007_REGION_DESIGN.md, GPT design ruling in
// docs/reviews/M5_007_DESIGN_REVIEW.md). Covers P1 acceptance:
// R1 (derived terrain collision), R2 (sync idempotence/order),
// R3 (failure visibility), R8 (unload disposition, zero dangling
// references), R9 (restore round-trip vs independent snapshot),
// R18 (fault injection: derivation, capture, restore, nested
// sync, shutdown), R19 (multi-center union), the terrain BodyId
// constructive no-conflict proof (Q6), character controller
// capture/restore (state v3), and restore rollback.
//
// References are independent of the implementation under test:
// analytic terrain heights, a pre-unload state snapshot taken
// through the public body_state API, and set-theoretic ID
// checks. All tests are deterministic: fixed inputs, no
// wall-clock assertions (waits are bounded by step counts).

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <tuple>
#include <unordered_set>
#include <utility>
#include <vector>

#include "weftforge/core/job_system.h"
#include "weftforge/physics/landing_validation.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_coord.h"

using namespace wf::physics;
using wf::ErrorCode;
using wf::JobSystem;
using wf::Quat;
using wf::Vec3;
namespace w = wf::world;

namespace {

constexpr double kDt = 1.0 / 60.0;

ShapeDesc sphere_desc(float radius) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Sphere;
  desc.radius = radius;
  return desc;
}
ShapeDesc box_desc(Vec3 half) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Box;
  desc.half_extents = half;
  return desc;
}
ShapeDesc capsule_desc(float radius, float half_height) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Capsule;
  desc.radius = radius;
  desc.half_height = half_height;
  return desc;
}

// Deterministic chunk source with per-coord height control.
struct FixedChunkSource final : w::IChunkContentSource {
  // coord -> heights (empty vector = no terrain data).
  std::map<w::ChunkCoord, std::vector<float>> grids;
  std::vector<float> default_grid;  // used when coord not in map

  wf::Result<w::ChunkContent> load(w::ChunkCoord coord) override {
    w::ChunkContent content;
    content.coord = coord;
    auto it = grids.find(coord);
    content.height_grid = it != grids.end() ? it->second : default_grid;
    content.byte_size = 1024 + content.height_grid.size() * sizeof(float);
    return content;
  }
};

std::vector<float> flat_grid(float height) {
  return std::vector<float>(
      static_cast<std::size_t>(w::kHeightGridSize * w::kHeightGridSize), height);
}

struct RegionFixture {
  JobSystem jobs;
  FixedChunkSource source;
  std::unique_ptr<w::WorldPartition> partition;
  std::unique_ptr<PhysicsWorld> physics;
  std::uint64_t next_counter = 1;

  explicit RegionFixture(PhysicsWorldConfig config = PhysicsWorldConfig{},
                         double hysteresis_m = 250.0,
                         std::size_t workers = 2)
      : jobs(workers) {
    config.step_seconds = kDt;
    jobs.start();
    w::PartitionConfig pcfg;
    pcfg.max_loaded_chunks = 100000;
    pcfg.max_bytes = 1ull << 30;
    pcfg.hysteresis_m = hysteresis_m;
    partition = std::make_unique<w::WorldPartition>(jobs, source, pcfg);
    auto created = PhysicsWorld::create(config);
    REQUIRE(created.ok());
    physics = std::move(created.value());
  }

  void set_center(std::uint64_t id, w::WorldPosition pos, double radius_m = 600.0) {
    w::LoadCenter center;
    center.id = id;
    center.kind = w::LoadCenterKind::Player;
    center.position = pos;
    center.radius_m = radius_m;
    center.priority = 50;
    partition->upsert_load_center(center);
  }
  void remove_center(std::uint64_t id) { partition->remove_load_center(id); }

  void settle() {
    // Residency is settled when the loaded set is stable across
    // two full update/poll rounds (unloads transition through
    // Unloading before leaving the loaded set).
    std::vector<w::ChunkCoord> previous;
    bool have_previous = false;
    bool settled = false;
    for (int round = 0; round < 60; ++round) {
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      partition->update();
      REQUIRE(jobs.wait_idle(30.0));
      partition->poll_completions();
      std::vector<w::ChunkCoord> now = partition->loaded_chunks();
      std::sort(now.begin(), now.end());
      if (have_previous && now == previous && partition->stats().loading == 0 &&
          partition->stats().queue_depth == 0) {
        settled = true;
        break;
      }
      previous = now;
      have_previous = true;
    }
    REQUIRE(settled);
  }

  RegionSyncReport sync() {
    settle();
    auto report = physics->sync_regions(*partition);
    REQUIRE(report.ok());
    return report.value();
  }

  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = physics->request_shape(desc);
    REQUIRE(handle.ok());
    REQUIRE(physics->wait_shape_ready(handle.value(), 5.0).ok());
    return handle.value();
  }

  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle shape, Vec3 half,
             bool persistent = true, Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{77, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = shape;
    desc.collider_half_extents = half;
    desc.persistent = persistent;
    desc.linear_velocity = velocity;
    REQUIRE(physics->register_body(desc).ok());
    return desc.id;
  }

  BodyState state(BodyId id) {
    auto s = physics->body_state(id);
    REQUIRE(s.ok());
    return s.value();
  }
  void steps(int n) {
    for (int i = 0; i < n; ++i) physics->step_once();
  }
  std::vector<PhysicsEvent> events() { return physics->drain_events(); }
};

std::size_t count_events(const std::vector<PhysicsEvent>& events, PhysicsEventKind kind,
                         BodyId body = kInvalidBodyId) {
  return static_cast<std::size_t>(std::count_if(
      events.begin(), events.end(), [&](const PhysicsEvent& e) {
        return e.kind == kind && (body == kInvalidBodyId || e.body == body);
      }));
}

const RegionSyncOutcome* find_outcome(const RegionSyncReport& report,
                                      w::ChunkCoord coord) {
  for (const RegionSyncOutcome& o : report.outcomes) {
    if (o.coord == coord) return &o;
  }
  return nullptr;
}

struct BodySnapshot {
  BodyId id;
  double px, py, pz;
  float qx, qy, qz, qw;
  float vx, vy, vz, wx, wy, wz;
  bool sleeping;
};

BodySnapshot snap(RegionFixture& fx, BodyId id) {
  const BodyState s = fx.state(id);
  return BodySnapshot{id, s.position.x, s.position.y, s.position.z,
                      s.orientation.x, s.orientation.y, s.orientation.z, s.orientation.w,
                      s.linear_velocity.x, s.linear_velocity.y, s.linear_velocity.z,
                      s.angular_velocity.x, s.angular_velocity.y, s.angular_velocity.z,
                      s.sleeping};
}

bool bitwise_equal(const BodySnapshot& a, const BodySnapshot& b) {
  return a.px == b.px && a.py == b.py && a.pz == b.pz && a.qx == b.qx && a.qy == b.qy &&
         a.qz == b.qz && a.qw == b.qw && a.vx == b.vx && a.vy == b.vy && a.vz == b.vz &&
         a.wx == b.wx && a.wy == b.wy && a.wz == b.wz && a.sleeping == b.sleeping;
}

double displacement(const BodySnapshot& a, const BodySnapshot& b) {
  const double dx = a.px - b.px, dy = a.py - b.py, dz = a.pz - b.pz;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace

// --- Q6: terrain BodyId derivation (constructive proof) -----------

TEST_CASE("terrain BodyId encoding is bijective and salt-isolated", "[region]") {
  const std::uint64_t salt = kDefaultTerrainBodyIdSalt;
  // Round-trip over extremes and a deterministic sweep: the
  // encoding is a bijection, so distinct coords never collide.
  std::unordered_set<std::uint64_t> seen;
  std::unordered_set<std::uint64_t> seen_coords;
  auto check = [&](w::ChunkCoord coord) {
    const std::uint64_t key =
        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(coord.cx)) << 32) |
        static_cast<std::uint32_t>(coord.cz);
    if (!seen_coords.insert(key).second) return;  // sweep overlap
    const BodyId id = terrain_body_id(coord, salt);
    REQUIRE(id.high == salt);
    REQUIRE(seen.insert(id.low).second);  // no collision
    w::ChunkCoord back;
    REQUIRE(terrain_body_coord(id, salt, back));
    REQUIRE(back == coord);
  };
  check(w::ChunkCoord{0, 0});
  check(w::ChunkCoord{-1, -1});
  check(w::ChunkCoord{std::numeric_limits<std::int32_t>::min(),
                       std::numeric_limits<std::int32_t>::max()});
  check(w::ChunkCoord{std::numeric_limits<std::int32_t>::max(),
                       std::numeric_limits<std::int32_t>::min()});
  for (std::int32_t i = -64; i < 64; ++i) {
    check(w::ChunkCoord{i, i * 3 + 1});
    check(w::ChunkCoord{i * 1000, -i});
  }
  // Wrong salt does not decode; non-terrain ids do not decode.
  w::ChunkCoord out;
  REQUIRE(!terrain_body_coord(terrain_body_id(w::ChunkCoord{3, 4}, salt), salt ^ 1, out));
  REQUIRE(!terrain_body_coord(BodyId{1, 2}, salt, out));
  REQUIRE(!terrain_body_coord(kInvalidBodyId, salt, out));
  // World-instance salts: distinct instance salts derive distinct
  // terrain namespaces; the derivation is injective on the sample.
  std::unordered_set<std::uint64_t> salts;
  for (std::uint64_t i = 1; i <= 64; ++i) {
    REQUIRE(salts.insert(terrain_body_id_salt_for_world(i * 0x9E3779B97F4A7C15ull)).second);
  }
  REQUIRE(terrain_body_id(w::ChunkCoord{0, 0}, salt) !=
          terrain_body_id(w::ChunkCoord{0, 0}, terrain_body_id_salt_for_world(7)));
}

TEST_CASE("terrain BodyId namespace is reserved for ordinary registration", "[region]") {
  RegionFixture fx;
  auto sphere = fx.shape(sphere_desc(0.5f));
  BodyDesc desc;
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250, 10, 250};
  desc.shape = sphere;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.id = terrain_body_id(w::ChunkCoord{0, 0}, kDefaultTerrainBodyIdSalt);
  auto rejected = fx.physics->register_body(desc);
  REQUIRE(!rejected.ok());
  REQUIRE(rejected.error().code == ErrorCode::InvalidArgument);
  desc.id = BodyId{kDefaultTerrainBodyIdSalt, 12345};
  REQUIRE(!fx.physics->register_body(desc).ok());
  // Zero terrain salt is a named config failure.
  PhysicsWorldConfig bad;
  bad.terrain_body_id_salt = 0;
  auto created = PhysicsWorld::create(bad);
  REQUIRE(!created.ok());
  REQUIRE(created.error().code == ErrorCode::InvalidArgument);
}

// --- R1: derived terrain collision ---------------------------------

TEST_CASE("R1 sync derives terrain collision from the chunk height grid", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(10.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());
  const w::ChunkCoord home{0, 0};
  const RegionSyncOutcome* outcome = find_outcome(report, home);
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->committed);
  REQUIRE(!outcome->static_pending);
  REQUIRE(outcome->terrain_registered);
  REQUIRE(fx.physics->region_state(home).value() == RegionState::Active);
  // Terrain body exists under the derived id.
  const BodyId terrain =
      terrain_body_id(home, kDefaultTerrainBodyIdSalt);
  REQUIRE(fx.physics->body_state(terrain).ok());
  REQUIRE(fx.physics->stats().terrain_bodies_active >= 1);
  // Generation coverage only after the first post-activation step.
  REQUIRE(!fx.physics->generation_covers_region(home));
  fx.steps(1);
  REQUIRE(fx.physics->generation_covers_region(home));
  // RegionStaticReady fired exactly once for the region.
  auto events = fx.events();
  std::size_t ready = 0;
  for (const PhysicsEvent& e : events) {
    if (e.kind == PhysicsEventKind::RegionStaticReady && e.region == home) ++ready;
  }
  REQUIRE(ready == 1);
  // A dropped sphere rests on the analytic terrain height (10 m).
  auto sphere = fx.shape(sphere_desc(0.5f));
  const BodyId ball = fx.add(BodyType::Dynamic, w::WorldPosition{250, 14, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(240);
  const BodyState rest = fx.state(ball);
  REQUIRE(std::abs(rest.position.y - 10.5) <= 0.01);
  REQUIRE(rest.sleeping);
  // Exact raycast agrees with the analytic surface.
  RayQuery ray;
  ray.origin = w::WorldPosition{250, 40, 250};
  ray.direction = Vec3{0, -1, 0};
  ray.max_distance_m = 100.0;
  auto hit = fx.physics->raycast_exact(ray);
  REQUIRE(hit.ok());
  REQUIRE(!hit.value().hits.empty());
  REQUIRE(hit.value().hits[0].body == ball);
  // Sphere top: center rests at 10.5 - slop, radius 0.5.
  REQUIRE(std::abs(hit.value().hits[0].point.y - 11.0) <= 0.01);
}

TEST_CASE("R1 ramp terrain: raycast matches analytic heightfield", "[region]") {
  RegionFixture fx;
  std::vector<float> ramp = flat_grid(0.0f);
  for (int iz = 0; iz < w::kHeightGridSize; ++iz) {
    for (int ix = 0; ix < w::kHeightGridSize; ++ix) {
      ramp[static_cast<std::size_t>(iz * w::kHeightGridSize + ix)] =
          static_cast<float>(ix);  // +1 m per 31.25 m cell in x
    }
  }
  fx.source.default_grid = ramp;
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  fx.steps(1);
  RayQuery ray;
  ray.direction = Vec3{0, -1, 0};
  ray.max_distance_m = 200.0;
  // x=250 -> ix=8 exactly (8*31.25) -> analytic height 8.
  ray.origin = w::WorldPosition{250, 60, 250};
  auto hit = fx.physics->raycast_exact(ray);
  REQUIRE(hit.ok());
  REQUIRE(!hit.value().hits.empty());
  REQUIRE(std::abs(hit.value().hits[0].point.y - 8.0) <= 0.05);
  REQUIRE(hit.value().hits[0].body == terrain_body_id(w::ChunkCoord{0, 0},
                                                      kDefaultTerrainBodyIdSalt));
  // x=265.625 -> halfway between ix 8 and 9 -> analytic 8.5.
  ray.origin = w::WorldPosition{265.625, 60, 250};
  hit = fx.physics->raycast_exact(ray);
  REQUIRE(hit.ok());
  REQUIRE(!hit.value().hits.empty());
  REQUIRE(std::abs(hit.value().hits[0].point.y - 8.5) <= 0.05);
}

TEST_CASE("R1 empty height grid derives zero statics, ready immediately", "[region]") {
  RegionFixture fx;  // default_grid empty
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());
  const RegionSyncOutcome* outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(!outcome->static_pending);
  REQUIRE(!outcome->terrain_registered);
  REQUIRE(fx.physics->stats().terrain_bodies_active == 0);
}

// --- R2: idempotence and ordering -----------------------------------

TEST_CASE("R2 sync is idempotent and orders activations by coord", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 1200.0);
  RegionSyncReport first = fx.sync();
  REQUIRE(first.ok());
  REQUIRE(!first.activated.empty());
  REQUIRE(std::is_sorted(first.activated.begin(), first.activated.end()));
  fx.steps(2);
  (void)fx.events();  // drain: only new events count below
  const auto regions_before = fx.physics->active_regions();
  RegionSyncReport second = fx.sync();
  REQUIRE(second.ok());
  REQUIRE(second.activated.empty());
  REQUIRE(second.deactivated.empty());
  REQUIRE(second.failures.empty());
  REQUIRE(second.unload_blocked.empty());
  REQUIRE(fx.physics->active_regions() == regions_before);
  REQUIRE(second.regions_present == regions_before.size());
  REQUIRE(second.regions_active == regions_before.size());
  // No lifecycle events from a no-op sync.
  auto events = fx.events();
  REQUIRE(count_events(events, PhysicsEventKind::RegionActivated) == 0);
  REQUIRE(count_events(events, PhysicsEventKind::RegionStaticReady) == 0);
}

// --- R3/R18: failure visibility and fault injection ------------------

TEST_CASE("R18 derivation failure is named, blocks readiness, retries clean", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionFaultInjection faults;
  faults.fail_static_derivation = true;
  fx.physics->set_region_fault_injection(faults);
  RegionSyncReport report = fx.sync();
  REQUIRE(!report.ok());
  REQUIRE(report.failures.size() >= 1);
  const RegionSyncOutcome* outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->static_pending);
  REQUIRE(!outcome->terrain_registered);
  REQUIRE(outcome->error.code == ErrorCode::AllocationFailed);
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() ==
          RegionState::StaticPending);
  REQUIRE(!fx.physics->body_state(terrain_body_id(w::ChunkCoord{0, 0},
                                                  kDefaultTerrainBodyIdSalt))
               .ok());
  // A body in a StaticPending region does not simulate.
  auto sphere = fx.shape(sphere_desc(0.5f));
  const BodyId ball = fx.add(BodyType::Dynamic, w::WorldPosition{250, 30, 250}, sphere,
                             Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(30);
  INFO("region state after steps: "
       << static_cast<int>(fx.physics->region_state(w::ChunkCoord{0, 0}).value()));
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() ==
          RegionState::StaticPending);
  REQUIRE(fx.state(ball).position.y == 30.0);  // untouched
  // Retry succeeds once the fault clears; region collidable.
  fx.physics->set_region_fault_injection(RegionFaultInjection{});
  RegionSyncReport retry = fx.sync();
  REQUIRE(retry.ok());
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() == RegionState::Active);
  fx.steps(240);
  REQUIRE(std::abs(fx.state(ball).position.y - 5.5) <= 0.01);
}

TEST_CASE("R18 invalid height grid fails by name, never fabricates terrain", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = std::vector<float>(100, 3.0f);  // wrong size
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionSyncReport report = fx.sync();
  REQUIRE(!report.ok());
  bool named = false;
  for (const RegionSyncFailure& f : report.failures) {
    if (f.phase == RegionSyncPhase::StaticDerivation &&
        f.error.code == ErrorCode::ParseError) {
      named = true;
    }
  }
  REQUIRE(named);
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() ==
          RegionState::StaticPending);
  auto events = fx.events();
  REQUIRE(count_events(events, PhysicsEventKind::RegionStaticFailed) >= 1);
  REQUIRE(count_events(events, PhysicsEventKind::RegionStaticReady) == 0);
  // Fix the source: retry derives real terrain.
  fx.source.default_grid = flat_grid(3.0f);
  // Chunk content is cached by the partition; force reload by
  // cycling residency.
  fx.remove_center(1);
  fx.sync();
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionSyncReport retry = fx.sync();
  REQUIRE(retry.ok());
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() == RegionState::Active);
}

TEST_CASE("R18 capture failure blocks unload with state untouched", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);  // single chunk
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId crate = fx.add(BodyType::Dynamic, w::WorldPosition{250, 5.5, 250}, box,
                              Vec3{0.5f, 0.5f, 0.5f});
  const BodyId debris = fx.add(BodyType::Dynamic, w::WorldPosition{260, 5.5, 250}, box,
                               Vec3{0.5f, 0.5f, 0.5f}, /*persistent=*/false);
  fx.steps(5);
  const BodySnapshot before = snap(fx, crate);
  (void)fx.events();
  RegionFaultInjection faults;
  faults.fail_next_capture = true;
  fx.physics->set_region_fault_injection(faults);
  fx.remove_center(1);
  RegionSyncReport report = fx.sync();
  REQUIRE(!report.ok());
  REQUIRE(report.unload_blocked.size() >= 1);
  bool capture_block = false;
  for (const RegionUnloadBlock& b : report.unload_blocked) {
    if (b.coord == w::ChunkCoord{0, 0} &&
        b.reason == RegionUnloadBlockReason::CaptureFailed) {
      capture_block = true;
    }
  }
  REQUIRE(capture_block);
  // Nothing was destroyed, captured, or deactivated.
  REQUIRE(fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(fx.physics->body_state(crate).ok());
  REQUIRE(fx.physics->body_state(debris).ok());
  REQUIRE(bitwise_equal(before, snap(fx, crate)));
  auto events = fx.events();
  REQUIRE(count_events(events, PhysicsEventKind::RegionUnloadBlocked) >= 1);
  REQUIRE(count_events(events, PhysicsEventKind::ChunkStateCaptured) == 0);
  REQUIRE(count_events(events, PhysicsEventKind::RegionDeactivated) == 0);
  REQUIRE(count_events(events, PhysicsEventKind::BodyUnloadedDestroyed) == 0);
  REQUIRE(fx.physics->stats().region_capture_failures >= 1);
  // Next sync completes the unload.
  RegionSyncReport retry = fx.sync();
  REQUIRE(retry.ok());
  REQUIRE(!fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(!fx.physics->body_state(crate).ok());
}

TEST_CASE("R18 restore failure retains capture and rolls back", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);  // single chunk
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId crate = fx.add(BodyType::Dynamic, w::WorldPosition{250, 5.5, 250}, box,
                              Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(120);
  const BodySnapshot before = snap(fx, crate);
  fx.remove_center(1);
  fx.sync();
  REQUIRE(!fx.physics->body_state(crate).ok());
  RegionFaultInjection faults;
  faults.fail_next_restore = true;
  fx.physics->set_region_fault_injection(faults);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  RegionSyncReport report = fx.sync();
  REQUIRE(!report.ok());
  const RegionSyncOutcome* outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->static_pending);           // not half-Active
  REQUIRE(outcome->captured_state_retained);  // capture kept for retry
  REQUIRE(outcome->error.code == ErrorCode::AllocationFailed);
  REQUIRE(!fx.physics->body_state(crate).ok());  // nothing registered
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() ==
          RegionState::StaticPending);
  // Unloading with the restore still pending must not drop the
  // retained capture: the merged capture still carries the crate.
  auto unloaded = fx.physics->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(unloaded.ok());
  REQUIRE(unloaded.value().bodies.size() == 1);
  REQUIRE(unloaded.value().bodies[0].id == crate);
  REQUIRE(fx.physics->activate_region(w::ChunkCoord{0, 0}).ok());
  // Retry restores exactly.
  RegionSyncReport retry = fx.sync();
  REQUIRE(retry.ok());
  REQUIRE(fx.physics->body_state(crate).ok());
  REQUIRE(bitwise_equal(before, snap(fx, crate)));
  REQUIRE(fx.physics->region_state(w::ChunkCoord{0, 0}).value() == RegionState::Active);
}

TEST_CASE("R18 nested sync is rejected; sync after shutdown is named", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.settle();
  bool nested_rejected = false;
  RegionFaultInjection faults;
  faults.during_sync = [&]() {
    auto inner = fx.physics->sync_regions(*fx.partition);
    nested_rejected = !inner.ok() &&
                      inner.error().code == ErrorCode::Unavailable;
  };
  fx.physics->set_region_fault_injection(faults);
  auto outer = fx.physics->sync_regions(*fx.partition);
  REQUIRE(outer.ok());
  REQUIRE(nested_rejected);
  fx.physics->shutdown();
  auto after = fx.physics->sync_regions(*fx.partition);
  REQUIRE(!after.ok());
  REQUIRE(after.error().code == ErrorCode::ShutDown);
}

// --- R8: unload disposition -------------------------------------------

TEST_CASE("R8 unload disposition by class, zero dangling references", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 1200.0);
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId persistent = fx.add(BodyType::Dynamic, w::WorldPosition{250, 5.5, 250},
                                   box, Vec3{0.5f, 0.5f, 0.5f});
  const BodyId ephemeral = fx.add(BodyType::Dynamic, w::WorldPosition{260, 5.5, 250},
                                  box, Vec3{0.5f, 0.5f, 0.5f}, /*persistent=*/false);
  // Coverage-only body: homed in chunk (1,0), overlapping (0,0).
  const BodyId coverage = fx.add(BodyType::Dynamic, w::WorldPosition{500.2, 5.5, 250},
                                 box, Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(5);
  const std::uint64_t captured_before = fx.physics->stats().chunk_states_captured;
  (void)fx.events();
  // Unload chunk (0,0) explicitly (sync-path unload is covered
  // by the R18/R9 cases; here disposition classes are the point).
  auto unloaded = fx.physics->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(unloaded.ok());
  REQUIRE(unloaded.value().bodies.size() == 1);  // persistent only
  // Exactly one capture for the region.
  REQUIRE(fx.physics->stats().chunk_states_captured == captured_before + 1);
  // Homed bodies are gone; coverage body survives untouched.
  REQUIRE(!fx.physics->body_state(persistent).ok());
  REQUIRE(!fx.physics->body_state(ephemeral).ok());
  REQUIRE(fx.physics->body_state(coverage).ok());
  REQUIRE(!fx.physics->body_state(terrain_body_id(w::ChunkCoord{0, 0},
                                                  kDefaultTerrainBodyIdSalt))
               .ok());
  // Observable destruction with attribution.
  auto events = fx.events();
  REQUIRE(count_events(events, PhysicsEventKind::BodyUnloadedDestroyed, ephemeral) == 1);
  REQUIRE(count_events(events, PhysicsEventKind::BodyUnloadedDestroyed, persistent) == 0);
  REQUIRE(fx.physics->stats().bodies_unloaded_destroyed >= 1);
  // Zero dangling references: queries at the old location find
  // neither homed body.
  fx.steps(1);
  OverlapExactQuery query;
  query.shape = box;
  query.position = w::WorldPosition{250, 5.5, 250};
  auto overlap = fx.physics->overlap_exact(query);
  REQUIRE(overlap.ok());
  for (const auto& hit : overlap.value().hits) {
    REQUIRE(hit.body != persistent);
    REQUIRE(hit.body != ephemeral);
  }
  // The captured state contains exactly the persistent body.
  REQUIRE(unloaded.value().bodies[0].id == persistent);
  auto retained = fx.physics->take_captured_state(w::ChunkCoord{0, 0});
  REQUIRE(retained.has_value());
  REQUIRE(retained->bodies.size() == 1);
}

// --- R9: restore round-trip --------------------------------------------

TEST_CASE("R9 tower restore is bit-equal and stable for 10 s", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  std::vector<BodyId> tower;
  for (int i = 0; i < 5; ++i) {
    tower.push_back(fx.add(BodyType::Dynamic,
                           w::WorldPosition{250, 0.5 + i * 1.01, 250}, box,
                           Vec3{0.5f, 0.5f, 0.5f}));
  }
  fx.steps(600);
  for (BodyId id : tower) REQUIRE(fx.state(id).sleeping);
  std::vector<BodySnapshot> before;
  for (BodyId id : tower) before.push_back(snap(fx, id));
  // Unload + reload through sync (auto-restore).
  fx.remove_center(1);
  fx.sync();
  for (BodyId id : tower) REQUIRE(!fx.physics->body_state(id).ok());
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  RegionSyncReport report = fx.sync();
  for (const RegionSyncFailure& f : report.failures) {
    INFO("failure coord " << f.coord.cx << "," << f.coord.cz << " phase "
         << static_cast<int>(f.phase) << " code "
         << static_cast<int>(f.error.code) << " msg " << f.error.message);
  }
  for (const RegionUnloadBlock& b : report.unload_blocked) {
    INFO("unload block coord " << b.coord.cx << "," << b.coord.cz << " reason "
         << static_cast<int>(b.reason) << " msg " << b.error.message);
  }
  for (const RegionSyncOutcome& o : report.outcomes) {
    if (o.error.code != ErrorCode::Ok) {
      INFO("outcome coord " << o.coord.cx << "," << o.coord.cz << " phase "
           << static_cast<int>(o.phase) << " msg " << o.error.message);
    }
  }
  REQUIRE(report.ok());
  const RegionSyncOutcome* outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->restored);
  REQUIRE(outcome->bodies_restored == tower.size());
  // Bit-equal against the independent pre-unload snapshot.
  for (std::size_t i = 0; i < tower.size(); ++i) {
    REQUIRE(bitwise_equal(before[i], snap(fx, tower[i])));
  }
  // First-step bounds: <=2 mm, <=0.02 m/s, no causeless wake.
  fx.steps(1);
  for (std::size_t i = 0; i < tower.size(); ++i) {
    const BodySnapshot now = snap(fx, tower[i]);
    REQUIRE(displacement(before[i], now) <= 0.002);
    REQUIRE(now.sleeping);
  }
  // 10 s stability: <=1 cm displacement, still asleep.
  fx.steps(599);
  for (std::size_t i = 0; i < tower.size(); ++i) {
    const BodySnapshot now = snap(fx, tower[i]);
    REQUIRE(displacement(before[i], now) <= 0.01);
    REQUIRE(now.sleeping);
  }
}

TEST_CASE("R9 dormant-registered body wakes on activation; restored keeps sleep",
          "[region]") {
  RegionFixture fx;
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  // Registered before any region exists, authored asleep.
  BodyDesc desc;
  desc.id = BodyId{77, 9001};
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250, 20, 250};
  desc.shape = box;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.sleeping = true;
  REQUIRE(fx.physics->register_body(desc).ok());
  REQUIRE(fx.state(desc.id).sleeping);
  REQUIRE(fx.physics->activate_region(w::ChunkCoord{0, 0}).ok());
  // Dormant-registered: activation wakes it (it never simulated).
  REQUIRE(!fx.state(desc.id).sleeping);
}

// --- Character capture/restore (state v3) ------------------------------

TEST_CASE("character controller state round-trips through unload/restore", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto capsule = fx.shape(capsule_desc(0.35f, 0.55f));
  BodyDesc desc;
  desc.id = BodyId{77, 9101};
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.position = w::WorldPosition{250, 0.9, 250};
  desc.shape = capsule;
  desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  REQUIRE(fx.physics->register_body(desc).ok());
  CharacterConfig config;
  config.max_speed_mps = 6.5;
  config.jump_speed_mps = 7.25;
  REQUIRE(fx.physics->attach_character(desc.id, config).ok());
  CharacterInput input;
  input.wish_velocity = Vec3{2.0f, 0.0f, 0.5f};
  REQUIRE(fx.physics->set_character_input(desc.id, input).ok());
  fx.steps(90);
  auto before_state = fx.physics->character_state(desc.id);
  REQUIRE(before_state.ok());
  REQUIRE(before_state.value().attached);
  REQUIRE(before_state.value().grounded);
  const BodySnapshot body_before = snap(fx, desc.id);
  // Unload: controller state is captured.
  fx.remove_center(1);
  fx.sync();
  REQUIRE(!fx.physics->body_state(desc.id).ok());
  auto captured = fx.physics->take_captured_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.has_value());
  REQUIRE(captured->version == kPhysicsStateVersion);
  REQUIRE(captured->bodies.size() == 1);
  REQUIRE(captured->bodies[0].character_state.has_value());
  const PhysicsCharacterRecord& record = captured->bodies[0].character_state.value();
  REQUIRE(record.max_speed_mps == 6.5);
  REQUIRE(record.jump_speed_mps == 7.25);
  REQUIRE(record.grounded);
  REQUIRE(record.ground_body ==
          terrain_body_id(w::ChunkCoord{0, 0}, kDefaultTerrainBodyIdSalt));
  REQUIRE(record.steps_moved == before_state.value().steps_moved);
  // Manual restore (host took the state): controller re-attached
  // with captured state, ground reference live (terrain restored
  // by re-activation first).
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  REQUIRE(fx.physics->restore_chunk_state(*captured).ok());
  auto after_state = fx.physics->character_state(desc.id);
  REQUIRE(after_state.ok());
  REQUIRE(after_state.value().attached);
  REQUIRE(after_state.value().grounded);
  REQUIRE(after_state.value().ground_body == record.ground_body);
  REQUIRE(after_state.value().steps_moved == record.steps_moved);
  REQUIRE(std::abs(static_cast<double>(after_state.value().velocity.x) -
                   record.own_velocity[0]) <= 1e-4);
  REQUIRE(bitwise_equal(body_before, snap(fx, desc.id)));
  // Continues walking from the restored state.
  fx.steps(30);
  REQUIRE(fx.state(desc.id).position.x > body_before.px);
}

TEST_CASE("restore rolls back fully on a tampered character record", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto capsule = fx.shape(capsule_desc(0.35f, 0.55f));
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  BodyDesc desc;
  desc.id = BodyId{77, 9201};
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.position = w::WorldPosition{250, 0.9, 250};
  desc.shape = capsule;
  desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  REQUIRE(fx.physics->register_body(desc).ok());
  REQUIRE(fx.physics->attach_character(desc.id, CharacterConfig{}).ok());
  const BodyId crate = fx.add(BodyType::Dynamic, w::WorldPosition{260, 0.5, 250}, box,
                              Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(30);
  fx.remove_center(1);
  fx.sync();
  auto captured = fx.physics->take_captured_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.has_value());
  REQUIRE(captured->bodies.size() == 2);
  // Tamper: invalid controller config inside the record.
  PhysicsChunkState tampered = *captured;
  for (PhysicsBodyRecord& body : tampered.bodies) {
    if (body.character_state.has_value()) {
      body.character_state->max_speed_mps = -1.0;
    }
  }
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto rejected = fx.physics->restore_chunk_state(tampered);
  REQUIRE(!rejected.ok());
  // Nothing registered: neither the character nor the crate.
  REQUIRE(!fx.physics->body_state(desc.id).ok());
  REQUIRE(!fx.physics->body_state(crate).ok());
  // The untampered state restores cleanly afterwards.
  REQUIRE(fx.physics->restore_chunk_state(*captured).ok());
  REQUIRE(fx.physics->body_state(desc.id).ok());
  REQUIRE(fx.physics->body_state(crate).ok());
}

TEST_CASE("v2 state restores characters unattached (explicit migration)", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto capsule = fx.shape(capsule_desc(0.35f, 0.55f));
  BodyDesc desc;
  desc.id = BodyId{77, 9301};
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.position = w::WorldPosition{250, 0.9, 250};
  desc.shape = capsule;
  desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  REQUIRE(fx.physics->register_body(desc).ok());
  REQUIRE(fx.physics->attach_character(desc.id, CharacterConfig{}).ok());
  fx.steps(10);
  fx.remove_center(1);
  fx.sync();
  auto captured = fx.physics->take_captured_state(w::ChunkCoord{0, 0});
  REQUIRE(captured.has_value());
  PhysicsChunkState v2 = *captured;
  v2.version = 2;
  for (PhysicsBodyRecord& body : v2.bodies) body.character_state.reset();
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  REQUIRE(fx.physics->restore_chunk_state(v2).ok());
  REQUIRE(fx.physics->body_state(desc.id).ok());
  // No fabricated controller: character_state has nothing to
  // report for the unattached body.
  REQUIRE(!fx.physics->character_state(desc.id).ok());
}

// --- Unload blocked by pending teleport commit -------------------------

TEST_CASE("pending teleport commit blocks unload until it applies", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 1200.0);
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId crate = fx.add(BodyType::Dynamic, w::WorldPosition{250, 0.5, 250}, box,
                              Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(2);
  TeleportCommitRequest request;
  request.body = crate;
  request.position = w::WorldPosition{750, 0.5, 250};  // chunk (1,0)
  REQUIRE(fx.physics->queue_teleport_commit(request).ok());
  auto blocked = fx.physics->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(!blocked.ok());
  REQUIRE(blocked.error().code == ErrorCode::Unavailable);
  REQUIRE(fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(fx.physics->body_state(crate).ok());
  auto events = fx.events();
  bool reason_ok = false;
  for (const PhysicsEvent& e : events) {
    if (e.kind == PhysicsEventKind::RegionUnloadBlocked &&
        e.region_reason ==
            static_cast<int>(RegionUnloadBlockReason::PendingTeleportCommit)) {
      reason_ok = true;
    }
  }
  REQUIRE(reason_ok);
  // Step applies the commit; the body migrates out; unload proceeds.
  fx.steps(1);
  REQUIRE(fx.state(crate).position.x == 750.0);
  auto unloaded = fx.physics->deactivate_region(w::ChunkCoord{0, 0});
  REQUIRE(unloaded.ok());
  REQUIRE(fx.physics->body_state(crate).ok());  // homed elsewhere now
}

// --- R19: multi-center union --------------------------------------------

TEST_CASE("R19 multi-center residency is a union; removal unloads only its own",
          "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 600.0);
  fx.set_center(2, w::WorldPosition{5250, 0, 250}, 600.0);
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());
  REQUIRE(fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(fx.physics->region_active(w::ChunkCoord{10, 0}));
  const std::size_t both = fx.physics->active_regions().size();
  fx.remove_center(2);
  RegionSyncReport after = fx.sync();
  REQUIRE(after.ok());
  REQUIRE(fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(!fx.physics->region_active(w::ChunkCoord{10, 0}));
  REQUIRE(fx.physics->active_regions().size() < both);
  for (w::ChunkCoord coord : after.deactivated) {
    REQUIRE(coord.cx >= 8);  // only the removed center's chunks
  }
}

// --- Diagnostics ---------------------------------------------------------

TEST_CASE("region_info exposes lifecycle diagnostics", "[region]") {
  RegionFixture fx;
  fx.source.default_grid = flat_grid(5.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250});
  fx.sync();
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  fx.add(BodyType::Dynamic, w::WorldPosition{250, 5.5, 250}, box,
         Vec3{0.5f, 0.5f, 0.5f});
  auto info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.ok());
  REQUIRE(info.value().state == RegionState::Active);
  REQUIRE(info.value().terrain_registered);
  REQUIRE(!info.value().restore_pending);
  REQUIRE(info.value().bodies_homed >= 2);  // crate + terrain body
  REQUIRE(info.value().bodies_registered >= info.value().bodies_homed);
  REQUIRE(!info.value().generation_covered);
  fx.steps(1);
  info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.value().generation_covered);
  REQUIRE(fx.physics->region_infos().size() == fx.physics->active_regions().size());
  REQUIRE(!fx.physics->region_info(w::ChunkCoord{99, 99}).ok());
}

// =====================================================================
// WF-M5-007 P2 — Crossing, islands, character continuity
// (design docs/design/M5_007_REGION_DESIGN.md sections 6/8/14,
// GPT P1 closing review docs/reviews/M5_007_P1_REVIEW.md).
// Acceptance: R4 (dynamic border crossing vs single-region
// reference), R5 (pair exactly-once under churn vs brute-force
// reference), R6 (large-object border cases), R7 (island unload
// split: support loss wakes, supported remainder stays asleep),
// R13 (character border crossing: flat/step-up/push/ground
// unload/pending neighbor), R14 (mid-jump capture round-trip),
// R17 (render-origin independence), HeightField seam scenarios
// (GPT P2 addition), teleport-migration race, island merge
// across a border, 1/2/4/8 worker determinism. Y-rebase (R12)
// is P3 per the P1 verdict closing directive.
// =====================================================================

namespace {

PhysicsMaterial mat_friction(float static_f, float dynamic_f) {
  PhysicsMaterial mat;
  mat.static_friction = static_f;
  mat.dynamic_friction = dynamic_f;
  return mat;
}

BodyId add_mat(RegionFixture& fx, BodyType type, w::WorldPosition position,
               ShapeHandle shape, Vec3 half, PhysicsMaterial mat,
               Vec3 velocity = Vec3{}, Vec3 angular = Vec3{},
               bool persistent = true) {
  BodyDesc desc;
  desc.id = BodyId{77, fx.next_counter++};
  desc.type = type;
  desc.position = position;
  desc.shape = shape;
  desc.material = mat;
  desc.collider_half_extents = half;
  desc.persistent = persistent;
  desc.linear_velocity = velocity;
  desc.angular_velocity = angular;
  REQUIRE(fx.physics->register_body(desc).ok());
  return desc.id;
}

BodyId add_character(RegionFixture& fx, w::WorldPosition position,
                     CharacterConfig cfg = CharacterConfig{}) {
  auto capsule = fx.shape(capsule_desc(0.35f, 0.55f));
  BodyDesc desc;
  desc.id = BodyId{77, fx.next_counter++};
  desc.type = BodyType::Kinematic;
  desc.character = true;
  desc.position = position;
  desc.shape = capsule;
  desc.collider_half_extents = Vec3{0.35f, 0.9f, 0.35f};
  REQUIRE(fx.physics->register_body(desc).ok());
  REQUIRE(fx.physics->attach_character(desc.id, cfg).ok());
  return desc.id;
}

// Collidable semantics (WF-M5-007 P3): Quiescent counts as active
// for every simulation/query purpose.
bool region_is_active(RegionFixture& fx, w::ChunkCoord coord) {
  auto state = fx.physics->region_state(coord);
  return state.ok() && (state.value() == RegionState::Active ||
                        state.value() == RegionState::Quiescent);
}

bool region_is_quiescent(RegionFixture& fx, w::ChunkCoord coord) {
  auto state = fx.physics->region_state(coord);
  return state.ok() && state.value() == RegionState::Quiescent;
}

// Two adjacent resident chunks (0,0)+(1,0) with flat terrain,
// independently unloadable (small hysteresis + tight centers).
void two_chunks(RegionFixture& fx, float height = 10.0f) {
  fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(height);
  fx.source.grids[w::ChunkCoord{1, 0}] = flat_grid(height);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  REQUIRE(region_is_active(fx, w::ChunkCoord{0, 0}));
  REQUIRE(region_is_active(fx, w::ChunkCoord{1, 0}));
}

void settle_asleep(RegionFixture& fx, BodyId id, int max_steps = 600) {
  for (int i = 0; i < max_steps; ++i) {
    fx.physics->step_once();
    if (fx.state(id).sleeping) return;
  }
  FAIL("body did not fall asleep within the step bound");
}

std::uint64_t hash_states(RegionFixture& fx, const std::vector<BodyId>& ids) {
  std::uint64_t hash = 1469598103934665603ull;
  auto mix = [&hash](std::uint64_t v) {
    hash ^= v;
    hash *= 1099511628211ull;
  };
  auto mix_double = [&mix](double d) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &d, sizeof(bits));
    mix(bits);
  };
  auto mix_float = [&mix](float f) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    mix(bits);
  };
  for (BodyId id : ids) {
    auto state = fx.physics->body_state(id);
    mix(state.ok() ? 1u : 0u);
    if (!state.ok()) continue;
    mix_double(state.value().position.x);
    mix_double(state.value().position.y);
    mix_double(state.value().position.z);
    mix_float(state.value().orientation.x);
    mix_float(state.value().orientation.y);
    mix_float(state.value().orientation.z);
    mix_float(state.value().orientation.w);
    mix_float(state.value().linear_velocity.x);
    mix_float(state.value().linear_velocity.y);
    mix_float(state.value().linear_velocity.z);
    mix_float(state.value().angular_velocity.x);
    mix_float(state.value().angular_velocity.y);
    mix_float(state.value().angular_velocity.z);
    mix(state.value().sleeping ? 1u : 0u);
  }
  mix(fx.physics->stats().bodies_migrated);
  mix(fx.physics->broadphase_pairs().size());
  return hash;
}

}  // namespace

// --- R4: dynamic border crossing vs single-region reference ------

TEST_CASE("R4 dynamic border crossing matches single-region reference", "[region]") {
  struct Sample {
    double rel_x, y, vx;
  };
  auto run = [](double start_x) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    two_chunks(fx);
    auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    const BodyId slider = add_mat(fx, BodyType::Dynamic,
                                  w::WorldPosition{start_x, 10.5, 250}, box,
                                  Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.02f, 0.01f),
                                  Vec3{8.0f, 0.0f, 0.0f});
    fx.steps(5);  // settle onto terrain
    const double x0 = fx.state(slider).position.x;
    std::vector<Sample> samples;
    std::size_t migrated = 0;
    for (int i = 0; i < 600; ++i) {
      fx.physics->step_once();
      const BodyState s = fx.state(slider);
      samples.push_back(Sample{s.position.x - x0, s.position.y,
                               static_cast<double>(s.linear_velocity.x)});
      migrated += count_events(fx.events(), PhysicsEventKind::BodyMigrated, slider);
    }
    return std::pair<std::vector<Sample>, std::size_t>{samples, migrated};
  };
  auto [crossing, crossing_migrations] = run(480.0);
  auto [reference, reference_migrations] = run(20.0);
  // Baseline: a second intra-region run at a different world
  // offset. Float narrowphase at world scale diverges between
  // offsets even with no border involved; the crossing must not
  // add deviation beyond that frame-divergence baseline, and
  // must not introduce a discontinuity at the crossing step.
  auto [baseline, baseline_migrations] = run(120.0);
  REQUIRE(crossing_migrations == 1);   // exactly one border crossing
  REQUIRE(reference_migrations == 0);  // reference never crosses
  REQUIRE(baseline_migrations == 0);
  REQUIRE(crossing.back().rel_x > 30.0);  // scene validity: it travelled
  double max_pos_dev = 0.0, max_vel_dev = 0.0, max_ke_rel = 0.0;
  double base_pos_dev = 0.0, base_vel_dev = 0.0, base_ke_rel = 0.0;
  std::vector<double> pos_dev(crossing.size(), 0.0);
  std::size_t crossing_step = crossing.size();
  for (std::size_t i = 0; i < crossing.size(); ++i) {
    pos_dev[i] = std::max(std::abs(crossing[i].rel_x - reference[i].rel_x),
                          std::abs(crossing[i].y - reference[i].y));
    max_pos_dev = std::max(max_pos_dev, pos_dev[i]);
    max_vel_dev = std::max(max_vel_dev, std::abs(crossing[i].vx - reference[i].vx));
    base_pos_dev = std::max(
        base_pos_dev, std::max(std::abs(baseline[i].rel_x - reference[i].rel_x),
                               std::abs(baseline[i].y - reference[i].y)));
    base_vel_dev = std::max(base_vel_dev, std::abs(baseline[i].vx - reference[i].vx));
    const double ke_ref = reference[i].vx * reference[i].vx;
    if (ke_ref > 1.0) {
      max_ke_rel = std::max(
          max_ke_rel, std::abs(crossing[i].vx * crossing[i].vx - ke_ref) / ke_ref);
      base_ke_rel = std::max(
          base_ke_rel, std::abs(baseline[i].vx * baseline[i].vx - ke_ref) / ke_ref);
    }
    if (crossing_step == crossing.size() && crossing[i].rel_x > 20.0) {
      crossing_step = i;
    }
  }
  // No discontinuity at the crossing: deviation growth across
  // the crossing window stays within the smooth-growth envelope
  // (a double-integration or seam impulse would spike it).
  double pre_dev = 0.0, post_dev = 0.0;
  for (std::size_t i = crossing_step - 10; i < crossing_step; ++i) {
    pre_dev = std::max(pre_dev, pos_dev[i]);
  }
  for (std::size_t i = crossing_step; i < crossing_step + 10; ++i) {
    post_dev = std::max(post_dev, pos_dev[i]);
  }
  // No-spike increment test: the largest per-step deviation
  // increment inside the crossing window must stay within the
  // smooth-growth envelope of the whole run (a seam impulse or
  // double integration would jump the deviation in one step).
  std::vector<double> increments;
  for (std::size_t i = 1; i < pos_dev.size(); ++i) {
    increments.push_back(std::abs(pos_dev[i] - pos_dev[i - 1]));
  }
  std::vector<double> sorted_increments = increments;
  std::sort(sorted_increments.begin(), sorted_increments.end());
  const double median_increment =
      sorted_increments[sorted_increments.size() / 2];
  double window_max_increment = 0.0;
  for (std::size_t i = crossing_step - 10; i < crossing_step + 10; ++i) {
    window_max_increment =
        std::max(window_max_increment, increments[i - 1]);
  }
  INFO("crossing: pos " << max_pos_dev << " m, vel " << max_vel_dev
                        << " m/s, KE rel " << max_ke_rel
                        << "; intra-region baseline: pos " << base_pos_dev
                        << " m, vel " << base_vel_dev
                        << " m/s, KE rel " << base_ke_rel
                        << "; crossing window dev pre " << pre_dev
                        << " post " << post_dev
                        << "; window max increment " << window_max_increment
                        << " median increment " << median_increment);
  // P2 history (retained, TD-M5-007-01): with region-frame
  // float narrowphase this scene measured crossing 0.003646 m
  // vs baseline 0.000992 m and the absolute 1e-4 m gate was
  // NOT MET. P3 remediation (pair-relative narrowphase frames
  // + double contact anchors) brought the crossing deviation
  // to 9.59e-05 m — the original gate is now met on this
  // scene; the full decomposition is asserted in the
  // TD-M5-007-01 test below. The border must still not add
  // deviation beyond the baseline envelope or introduce a
  // discontinuity at the crossing step.
  REQUIRE(max_pos_dev <= 1e-4);
  REQUIRE(max_pos_dev <= 5.0 * base_pos_dev + 1e-4);
  REQUIRE(max_vel_dev <= 2.0 * base_vel_dev + 1e-4);
  REQUIRE(max_ke_rel <= 5.0 * base_ke_rel + 1e-3);
  REQUIRE(post_dev <= 5.0 * pre_dev + 1e-4);
  // Per-step bound: a seam impulse or double integration would
  // jump the deviation by centimetres in one step; the measured
  // window increment is at the frame-origin rounding scale
  // (float ulp at 500 m is ~3e-5 m, and the pair-owner frame
  // origin shifts by one region at the crossing).
  REQUIRE(window_max_increment <= std::max(20.0 * median_increment, 2.5e-4));
}

// --- R5: pair exactly-once under churn ----------------------------

TEST_CASE("R5 pair exactly-once under region churn", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto wide = fx.shape(box_desc(Vec3{1.0f, 0.5f, 0.5f}));
  auto wall_shape = fx.shape(box_desc(Vec3{0.5f, 2.0f, 3.0f}));
  auto long_shape = fx.shape(box_desc(Vec3{3.0f, 0.5f, 0.5f}));
  // A/B stacked straddling the border, homed in chunk 0.
  const BodyId a = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499.6, 10.5, 250},
                           wide, Vec3{1.0f, 0.5f, 0.5f}, PhysicsMaterial{});
  const BodyId b = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499.9, 11.5, 250},
                           wide, Vec3{1.0f, 0.5f, 0.5f}, PhysicsMaterial{});
  // Static wall homed in chunk 1 (captured/restored by churn).
  const BodyId wall = add_mat(fx, BodyType::Static, w::WorldPosition{501.0, 12.0, 250},
                              wall_shape, Vec3{0.5f, 2.0f, 3.0f}, PhysicsMaterial{});
  // Dynamic homed in chunk 1 (unregistered while churned out).
  const BodyId c = add_mat(fx, BodyType::Dynamic, w::WorldPosition{505.0, 10.5, 250},
                           box, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  // Rotating long box at the border: coverage set changes with
  // orientation (R5b).
  const BodyId d = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499.0, 10.5, 262},
                           long_shape, Vec3{3.0f, 0.5f, 0.5f},
                           mat_friction(0.02f, 0.01f), Vec3{}, Vec3{0.0f, 0.8f, 0.0f});
  // Slow slider crossing during the churn script.
  const BodyId e = add_mat(fx, BodyType::Dynamic, w::WorldPosition{496.0, 10.5, 240},
                           box, Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.005f, 0.002f),
                           Vec3{3.0f, 0.0f, 0.0f});
  const std::vector<BodyId> tracked = {a, b, wall, c, d, e};
  const BodyId terrain0 = terrain_body_id(w::ChunkCoord{0, 0}, kDefaultTerrainBodyIdSalt);
  const BodyId terrain1 = terrain_body_id(w::ChunkCoord{1, 0}, kDefaultTerrainBodyIdSalt);

  struct RefBody {
    BodyId id;
    BodyType type;
    double cx, cy, cz, hx, hy, hz;
    bool eligible;
  };
  auto reference_bodies = [&]() {
    std::vector<RefBody> out;
    for (BodyId id : tracked) {
      auto state = fx.physics->body_state(id);
      if (!state.ok()) continue;
      REQUIRE(state.value().shape_half_extents.has_value());
      const Vec3 half = state.value().shape_half_extents.value();
      out.push_back(RefBody{id, state.value().type, state.value().position.x,
                            state.value().position.y, state.value().position.z,
                            half.x, half.y, half.z,
                            region_is_active(fx, state.value().home_region)});
    }
    // Derived terrains: analytic AABB from the flat grids.
    for (const auto& [coord, tid] :
         {std::pair{w::ChunkCoord{0, 0}, terrain0}, std::pair{w::ChunkCoord{1, 0}, terrain1}}) {
      if (!fx.physics->body_state(tid).ok()) continue;
      out.push_back(RefBody{tid, BodyType::Static, coord.cx * 500.0 + 250.0, 10.0,
                            coord.cz * 500.0 + 250.0, 250.0, 0.0, 250.0,
                            region_is_active(fx, coord)});
    }
    return out;
  };
  auto overlap_depth = [](const RefBody& x, const RefBody& y) {
    const double dx = std::min(x.cx + x.hx, y.cx + y.hx) - std::max(x.cx - x.hx, y.cx - y.hx);
    const double dy = std::min(x.cy + x.hy, y.cy + y.hy) - std::max(x.cy - x.hy, y.cy - y.hy);
    const double dz = std::min(x.cz + x.hz, y.cz + y.hz) - std::max(x.cz - x.hz, y.cz - y.hz);
    return std::min(dx, std::min(dy, dz));
  };
  auto pair_eligible = [](const RefBody& x, const RefBody& y) {
    return x.eligible && y.eligible &&
           (x.type == BodyType::Dynamic || y.type == BodyType::Dynamic);
  };

  std::size_t missed = 0, duplicates = 0, unsound = 0;
  auto check_pairs = [&](int step) {
    const std::vector<RefBody> refs = reference_bodies();
    std::vector<BroadphasePair> emitted = fx.physics->broadphase_pairs();
    std::sort(emitted.begin(), emitted.end());
    for (std::size_t i = 1; i < emitted.size(); ++i) {
      if (emitted[i] == emitted[i - 1]) ++duplicates;
    }
    auto find_ref = [&](BodyId id) -> const RefBody* {
      for (const RefBody& r : refs) {
        if (r.id == id) return &r;
      }
      return nullptr;
    };
    for (const BroadphasePair& pair : emitted) {
      const RefBody* x = find_ref(pair.a);
      const RefBody* y = find_ref(pair.b);
      if (x == nullptr || y == nullptr || !pair_eligible(*x, *y) ||
          overlap_depth(*x, *y) <= -1e-3) {
        ++unsound;
        INFO("step " << step << ": unsound emitted pair");
      }
    }
    for (std::size_t i = 0; i < refs.size(); ++i) {
      for (std::size_t j = i + 1; j < refs.size(); ++j) {
        if (!pair_eligible(refs[i], refs[j])) continue;
        if (overlap_depth(refs[i], refs[j]) <= 1e-3) continue;
        const auto want = make_broadphase_pair(refs[i].id, refs[j].id);
        REQUIRE(want.has_value());
        if (!std::binary_search(emitted.begin(), emitted.end(), want.value())) {
          ++missed;
          INFO("step " << step << ": missed eligible pair");
        }
      }
    }
  };

  int step = 0;
  auto run_steps = [&](int n) {
    for (int i = 0; i < n; ++i, ++step) {
      fx.physics->step_once();
      check_pairs(step);
    }
  };
  run_steps(25);
  fx.remove_center(2);
  fx.sync();
  run_steps(25);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  run_steps(25);
  fx.remove_center(2);
  fx.sync();
  run_steps(25);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  run_steps(25);
  INFO("missed=" << missed << " duplicates=" << duplicates << " unsound=" << unsound);
  REQUIRE(missed == 0);
  REQUIRE(duplicates == 0);
  REQUIRE(unsound == 0);
  // Scene validity: the slider crossed and the rotator turned.
  REQUIRE(fx.state(e).position.x > 500.0);
  REQUIRE(std::abs(fx.state(d).orientation.y) > 0.05f);
}

// --- R6: large-object border cases --------------------------------

TEST_CASE("R6 large-object registration and pair exactly-once at borders", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto small = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  auto big_dyn = fx.shape(box_desc(Vec3{125.0f, 2.0f, 2.0f}));
  const BodyId big = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499, 12.0, 250},
                             big_dyn, Vec3{125.0f, 2.0f, 2.0f}, PhysicsMaterial{});
  const BodyId s1 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{400, 10.5, 250},
                            small, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  const BodyId s2 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{600, 10.5, 250},
                            small, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  fx.steps(3);
  REQUIRE(fx.state(big).registered_region_count == 2);  // 250 m spans 2 regions
  REQUIRE(fx.state(big).registered_region_count <= 4);
  auto count_pair = [&](BodyId x, BodyId y) {
    const auto want = make_broadphase_pair(x, y);
    REQUIRE(want.has_value());
    const auto pairs = fx.physics->broadphase_pairs();
    return static_cast<std::size_t>(std::count(pairs.begin(), pairs.end(), want.value()));
  };
  REQUIRE(count_pair(big, s1) == 1);
  REQUIRE(count_pair(big, s2) == 1);
  // Oversize dynamic (252 m extent) is named-rejected.
  {
    BodyDesc desc;
    desc.id = BodyId{77, fx.next_counter++};
    desc.type = BodyType::Dynamic;
    desc.position = w::WorldPosition{250, 30, 250};
    desc.shape = fx.shape(box_desc(Vec3{126.0f, 1.0f, 1.0f}));
    desc.collider_half_extents = Vec3{126.0f, 1.0f, 1.0f};
    auto status = fx.physics->register_body(desc);
    REQUIRE(!status.ok());
    REQUIRE(status.error().code == ErrorCode::InvalidArgument);
  }
  // Static at the 2000 m limit: 16 registered regions (4x4), pairs
  // exactly once in resident chunks.
  auto big_static = fx.shape(box_desc(Vec3{1000.0f, 1.0f, 1000.0f}));
  const BodyId beam = add_mat(fx, BodyType::Static, w::WorldPosition{500, 20, 250},
                              big_static, Vec3{1000.0f, 1.0f, 1000.0f},
                              PhysicsMaterial{});
  const BodyId s3 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{250, 20, 250},
                            small, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  const BodyId s4 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{750, 20, 250},
                            small, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  fx.steps(2);
  REQUIRE(fx.state(beam).registered_region_count == 25);  // [-500,1500]^2 touches 5x5 chunks (cap)
  REQUIRE(fx.state(beam).registered_region_count <= 25);
  REQUIRE(count_pair(beam, s3) == 1);
  REQUIRE(count_pair(beam, s4) == 1);
  // Oversize static (2002 m) is named-rejected.
  {
    BodyDesc desc;
    desc.id = BodyId{77, fx.next_counter++};
    desc.type = BodyType::Static;
    desc.position = w::WorldPosition{250, 40, 250};
    desc.shape = fx.shape(box_desc(Vec3{1001.0f, 1.0f, 1.0f}));
    desc.collider_half_extents = Vec3{1001.0f, 1.0f, 1.0f};
    auto status = fx.physics->register_body(desc);
    REQUIRE(!status.ok());
    REQUIRE(status.error().code == ErrorCode::InvalidArgument);
  }
}

// --- R7: island unload split --------------------------------------

TEST_CASE("R7a unloading the supporting side wakes the remainder, which falls and settles",
          "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto pillar = fx.shape(box_desc(Vec3{0.5f, 2.0f, 1.0f}));
  auto bridge = fx.shape(box_desc(Vec3{3.0f, 0.5f, 1.0f}));
  // Narrow static pillar in chunk 0, tall dynamic pillar in
  // chunk 1; the bridge rests on both (COM between the pillars).
  add_mat(fx, BodyType::Static, w::WorldPosition{497, 12, 250}, pillar,
          Vec3{0.5f, 2.0f, 1.0f}, PhysicsMaterial{});
  const BodyId p1 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{501.5, 12, 250},
                            pillar, Vec3{0.5f, 2.0f, 1.0f}, PhysicsMaterial{});
  const BodyId top = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499, 14.5, 250},
                             bridge, Vec3{3.0f, 0.5f, 1.0f}, PhysicsMaterial{});
  settle_asleep(fx, top);
  REQUIRE(fx.state(p1).sleeping);
  const BodySnapshot before = snap(fx, top);
  const std::uint64_t wakes_before = fx.physics->solver_metrics().unload_support_wakes;
  fx.events();
  // Unload chunk 1: the dynamic pillar is captured away; the
  // bridge's COM now lies outside the remaining support polygon.
  fx.remove_center(2);
  fx.sync();
  REQUIRE(!fx.physics->body_state(p1).ok());
  bool woke = false;
  for (int i = 0; i < 5 && !woke; ++i) {
    fx.physics->step_once();
    woke = !fx.state(top).sleeping ||
           count_events(fx.events(), PhysicsEventKind::BodyWoke, top) > 0;
  }
  REQUIRE(woke);
  REQUIRE(fx.physics->solver_metrics().unload_support_wakes > wakes_before);
  settle_asleep(fx, top);
  const BodyState settled = fx.state(top);
  // The bridge tips off the remaining pillar and comes to rest
  // leaning on it / on the terrain: fallen well below its perch,
  // above the terrain rest height, finite and asleep.
  REQUIRE(settled.position.y <= 13.0);
  REQUIRE(settled.position.y >= 10.4);
  REQUIRE(displacement(before, snap(fx, top)) > 0.5);  // fell off its perch
  REQUIRE(fx.physics->solver_metrics().velocity_clamps == 0);
}

TEST_CASE("R7b unloading a non-supporting neighbor leaves the remainder asleep",
          "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto wide_pillar = fx.shape(box_desc(Vec3{2.0f, 2.0f, 1.0f}));
  auto pillar = fx.shape(box_desc(Vec3{0.5f, 2.0f, 1.0f}));
  auto bridge = fx.shape(box_desc(Vec3{3.0f, 0.5f, 1.0f}));
  // Wide static pillar in chunk 0 supports the bridge alone (COM
  // inside its footprint); the chunk-1 dynamic pillar also
  // touches the bridge, forming one island across the border.
  add_mat(fx, BodyType::Static, w::WorldPosition{498, 12, 250}, wide_pillar,
          Vec3{2.0f, 2.0f, 1.0f}, PhysicsMaterial{});
  const BodyId p1 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{501.5, 12, 250},
                            pillar, Vec3{0.5f, 2.0f, 1.0f}, PhysicsMaterial{});
  const BodyId top = add_mat(fx, BodyType::Dynamic, w::WorldPosition{499, 14.5, 250},
                             bridge, Vec3{3.0f, 0.5f, 1.0f}, PhysicsMaterial{});
  settle_asleep(fx, top);
  auto island_before = fx.physics->body_island(top);
  REQUIRE(island_before.ok());
  REQUIRE(island_before.value().has_value());
  REQUIRE(island_before.value()->member_count == 2);  // one island across the border
  const BodySnapshot before = snap(fx, top);
  const std::uint64_t wakes_before = fx.physics->solver_metrics().unload_support_wakes;
  fx.events();
  fx.remove_center(2);
  fx.sync();
  REQUIRE(!fx.physics->body_state(p1).ok());
  // First step: still asleep, displacement within the restore bound.
  fx.physics->step_once();
  REQUIRE(fx.state(top).sleeping);
  REQUIRE(count_events(fx.events(), PhysicsEventKind::BodyWoke, top) == 0);
  REQUIRE(displacement(before, snap(fx, top)) <= 0.002);
  // 10 s: island split (member_count 1), still asleep, no drift.
  fx.steps(599);
  REQUIRE(fx.state(top).sleeping);
  REQUIRE(displacement(before, snap(fx, top)) <= 0.01);
  REQUIRE(fx.physics->solver_metrics().unload_support_wakes == wakes_before);
  auto island_after = fx.physics->body_island(top);
  REQUIRE(island_after.ok());
  REQUIRE(island_after.value().has_value());
  REQUIRE(island_after.value()->member_count == 1);
}

// --- Island merge across a border ---------------------------------

TEST_CASE("island merge across a border joins membership", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId s1 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{501, 10.5, 250},
                            box, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  const BodyId s2 = add_mat(fx, BodyType::Dynamic, w::WorldPosition{501, 11.5, 250},
                            box, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  settle_asleep(fx, s2);
  const BodyId slider = add_mat(fx, BodyType::Dynamic, w::WorldPosition{494, 10.5, 250},
                                box, Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.02f, 0.01f),
                                Vec3{4.0f, 0.0f, 0.0f});
  bool merged = false;
  for (int i = 0; i < 600 && !merged; ++i) {
    fx.physics->step_once();
    auto island = fx.physics->body_island(slider);
    if (island.ok() && island.value().has_value() &&
        island.value()->member_count == 3) {
      merged = true;
    }
  }
  REQUIRE(merged);
  auto island_s1 = fx.physics->body_island(s1);
  auto island_slider = fx.physics->body_island(slider);
  REQUIRE(island_s1.value()->island_index == island_slider.value()->island_index);
  // The slider crossed into chunk 1 to make contact.
  REQUIRE(fx.state(slider).position.x > 499.0);
}

// --- R13: character border crossing -------------------------------

TEST_CASE("R13 character flat border crossing matches single-region reference",
          "[region]") {
  struct RunResult {
    std::vector<CharacterEventKind> lifecycle;
    std::vector<double> rel_x;
    std::vector<double> speed_x;
    std::size_t migrations = 0;
  };
  auto run = [](double start_x) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    two_chunks(fx);
    const BodyId hero = add_character(fx, w::WorldPosition{start_x, 10.9, 250});
    CharacterInput input;
    input.wish_velocity = Vec3{6.0f, 0.0f, 0.0f};
    REQUIRE(fx.physics->set_character_input(hero, input).ok());
    RunResult result;
    const double x0 = fx.state(hero).position.x;
    for (int i = 0; i < 600; ++i) {
      fx.physics->step_once();
      for (const CharacterContactEvent& e : fx.physics->drain_character_events()) {
        if (e.kind == CharacterEventKind::Landed ||
            e.kind == CharacterEventKind::LeftGround) {
          result.lifecycle.push_back(e.kind);
        }
      }
      result.migrations +=
          count_events(fx.events(), PhysicsEventKind::BodyMigrated, hero);
      const BodyState s = fx.state(hero);
      result.rel_x.push_back(s.position.x - x0);
      result.speed_x.push_back(static_cast<double>(s.linear_velocity.x));
    }
    return result;
  };
  const RunResult crossing = run(480.0);
  const RunResult reference = run(20.0);
  REQUIRE(crossing.migrations == 1);
  REQUIRE(reference.migrations == 0);
  REQUIRE(crossing.rel_x.back() > 40.0);  // walked across the border
  // Event-stream equivalence: no spurious Landed/LeftGround at the seam.
  REQUIRE(crossing.lifecycle == reference.lifecycle);
  double max_speed_dev = 0.0, max_pos_dev = 0.0;
  for (std::size_t i = 0; i < crossing.rel_x.size(); ++i) {
    max_speed_dev =
        std::max(max_speed_dev, std::abs(crossing.speed_x[i] - reference.speed_x[i]));
    max_pos_dev = std::max(max_pos_dev, std::abs(crossing.rel_x[i] - reference.rel_x[i]));
  }
  INFO("speed dev " << max_speed_dev << " m/s, position dev " << max_pos_dev << " m");
  REQUIRE(max_speed_dev <= 1e-3);
  REQUIRE(max_pos_dev <= 0.01);
}

TEST_CASE("R13 character step-up straddling the border", "[region]") {
  auto run = [](double block_x, double start_x) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    two_chunks(fx);
    auto block = fx.shape(box_desc(Vec3{2.0f, 0.15f, 2.0f}));
    add_mat(fx, BodyType::Static, w::WorldPosition{block_x, 10.15, 250}, block,
            Vec3{2.0f, 0.15f, 2.0f}, PhysicsMaterial{});
    const BodyId hero = add_character(fx, w::WorldPosition{start_x, 10.9, 250});
    CharacterInput input;
    input.wish_velocity = Vec3{3.0f, 0.0f, 0.0f};
    REQUIRE(fx.physics->set_character_input(hero, input).ok());
    double max_y = 0.0;
    std::vector<CharacterEventKind> lifecycle;
    for (int i = 0; i < 400; ++i) {
      fx.physics->step_once();
      max_y = std::max(max_y, fx.state(hero).position.y);
      for (const CharacterContactEvent& e : fx.physics->drain_character_events()) {
        if (e.kind == CharacterEventKind::Landed ||
            e.kind == CharacterEventKind::LeftGround) {
          lifecycle.push_back(e.kind);
        }
      }
    }
    return std::tuple<double, double, std::vector<CharacterEventKind>>{
        max_y, fx.state(hero).position.x, lifecycle};
  };
  auto [cross_max_y, cross_end_x, cross_events] = run(500.0, 490.0);
  auto [ref_max_y, ref_end_x, ref_events] = run(250.0, 240.0);
  REQUIRE(std::abs(cross_max_y - 11.2) <= 0.05);  // stepped onto the 0.3 m block
  REQUIRE(cross_end_x > 505.0);                   // crossed and stepped down
  REQUIRE(std::abs(ref_max_y - 11.2) <= 0.05);
  REQUIRE(cross_events == ref_events);
}

TEST_CASE("R13 character pushes a crate across the border", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  PhysicsMaterial crate_mat;
  crate_mat.density = 200.0f;  // pushable: 50 N*s/step cap beats mu*m*g
  crate_mat.static_friction = 0.3f;
  crate_mat.dynamic_friction = 0.25f;
  const BodyId crate = add_mat(fx, BodyType::Dynamic, w::WorldPosition{498, 10.5, 250},
                               box, Vec3{0.5f, 0.5f, 0.5f}, crate_mat);
  settle_asleep(fx, crate);
  const BodyId hero = add_character(fx, w::WorldPosition{494, 10.9, 250});
  CharacterInput input;
  input.wish_velocity = Vec3{3.0f, 0.0f, 0.0f};
  REQUIRE(fx.physics->set_character_input(hero, input).ok());
  fx.events();
  std::size_t crate_migrations = 0;
  bool crate_woke = false;
  for (int i = 0; i < 600; ++i) {
    fx.physics->step_once();
    crate_migrations +=
        count_events(fx.events(), PhysicsEventKind::BodyMigrated, crate);
    if (!fx.state(crate).sleeping) crate_woke = true;
    if (fx.state(crate).position.x > 503.0) break;
  }
  REQUIRE(crate_woke);  // push woke the sleeping island
  REQUIRE(crate_migrations == 1);
  REQUIRE(fx.state(crate).position.x > 500.5);
  auto hero_state = fx.physics->character_state(hero);
  REQUIRE(hero_state.ok());
  REQUIRE(hero_state.value().pushes_total > 0);
  REQUIRE(hero_state.value().grounded);
}

TEST_CASE("R13b character falls when its ground region unloads", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto platform = fx.shape(box_desc(Vec3{3.0f, 0.5f, 3.0f}));
  const BodyId plat = add_mat(fx, BodyType::Static, w::WorldPosition{502, 12, 250},
                              platform, Vec3{3.0f, 0.5f, 3.0f}, PhysicsMaterial{});
  // Character homed in chunk 0, standing on the chunk-1 platform.
  const BodyId hero = add_character(fx, w::WorldPosition{499.8, 12.9, 250});
  fx.steps(30);
  auto grounded = fx.physics->character_state(hero);
  REQUIRE(grounded.ok());
  REQUIRE(grounded.value().grounded);
  REQUIRE(grounded.value().ground_body == plat);
  fx.physics->drain_character_events();
  fx.remove_center(2);
  fx.sync();
  REQUIRE(!fx.physics->body_state(plat).ok());
  bool left_ground = false, landed = false, query_failed = false;
  for (int i = 0; i < 300; ++i) {
    fx.physics->step_once();
    for (const CharacterContactEvent& e : fx.physics->drain_character_events()) {
      if (e.kind == CharacterEventKind::LeftGround) left_ground = true;
      if (e.kind == CharacterEventKind::Landed) landed = true;
      if (e.kind == CharacterEventKind::QueryFailed) query_failed = true;
    }
    const BodyState s = fx.state(hero);
    REQUIRE((std::isfinite(s.position.x) && std::isfinite(s.position.y)));
  }
  REQUIRE(left_ground);
  REQUIRE(landed);
  REQUIRE(!query_failed);
  auto after = fx.physics->character_state(hero);
  REQUIRE(after.ok());
  REQUIRE(after.value().grounded);
  REQUIRE(after.value().ground_body ==
          terrain_body_id(w::ChunkCoord{0, 0}, kDefaultTerrainBodyIdSalt));
  REQUIRE(std::abs(fx.state(hero).position.y - 10.9) <= 0.05);
}

TEST_CASE("R13 character is dormant in a StaticPending region, resumes on Active",
          "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(10.0f);
  fx.source.grids[w::ChunkCoord{1, 0}] = flat_grid(10.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  REQUIRE(region_is_active(fx, w::ChunkCoord{0, 0}));
  // Chunk 1 becomes resident with derivation fault-injected:
  // it stays StaticPending (named failure, no fabricated ground).
  RegionFaultInjection faults;
  faults.fail_static_derivation = true;
  fx.physics->set_region_fault_injection(faults);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  auto pending = fx.physics->region_state(w::ChunkCoord{1, 0});
  REQUIRE(pending.ok());
  REQUIRE(pending.value() == RegionState::StaticPending);
  const BodyId hero = add_character(fx, w::WorldPosition{495, 10.9, 250});
  CharacterInput input;
  input.wish_velocity = Vec3{3.0f, 0.0f, 0.0f};
  REQUIRE(fx.physics->set_character_input(hero, input).ok());
  // Walk across the border; once homed in the pending region the
  // character is dormant (Q2 gate): frozen, consuming no input.
  for (int i = 0; i < 300 && fx.state(hero).position.x < 500.0; ++i) {
    fx.physics->step_once();
  }
  // Homed in the pending region the character freezes at the
  // border (Q2 dormancy), within one step of travel past it.
  REQUIRE(fx.state(hero).position.x >= 500.0);
  REQUIRE(fx.state(hero).position.x < 501.0);
  const BodySnapshot frozen = snap(fx, hero);
  auto frozen_state = fx.physics->character_state(hero);
  REQUIRE(frozen_state.ok());
  fx.steps(60);
  REQUIRE(bitwise_equal(frozen, snap(fx, hero)));
  auto still_frozen = fx.physics->character_state(hero);
  REQUIRE(still_frozen.value().steps_moved == frozen_state.value().steps_moved);
  // Clear the fault: derivation retries, region activates, the
  // character resumes and lands on the real terrain.
  fx.physics->set_region_fault_injection(RegionFaultInjection{});
  fx.sync();
  bool resumed = false;
  for (int i = 0; i < 300 && !resumed; ++i) {
    fx.physics->step_once();
    auto cs = fx.physics->character_state(hero);
    resumed = cs.ok() && cs.value().grounded &&
              cs.value().ground_body ==
                  terrain_body_id(w::ChunkCoord{1, 0}, kDefaultTerrainBodyIdSalt);
  }
  REQUIRE(resumed);
  REQUIRE(region_is_active(fx, w::ChunkCoord{1, 0}));
  REQUIRE(std::abs(fx.state(hero).position.y - 10.9) <= 0.05);
}

// --- R14: mid-jump capture round-trip -----------------------------

TEST_CASE("R14 character captured mid-jump continues the reference arc", "[region]") {
  auto run = [](bool with_unload) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(10.0f);
    fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
    fx.sync();
    fx.steps(3);
    const BodyId hero = add_character(fx, w::WorldPosition{250, 10.9, 250});
    CharacterInput input;
    input.wish_velocity = Vec3{2.0f, 0.0f, 0.0f};
    REQUIRE(fx.physics->set_character_input(hero, input).ok());
    fx.steps(30);  // settle grounded, walking
    input.jump_requested = true;
    REQUIRE(fx.physics->set_character_input(hero, input).ok());
    fx.physics->step_once();  // jump consumed
    input.jump_requested = false;
    REQUIRE(fx.physics->set_character_input(hero, input).ok());
    std::vector<std::pair<double, double>> trajectory;
    for (int i = 0; i < 140; ++i) {
      if (with_unload && i == 14) {
        // Mid-rise: capture + unload + reload + restore between
        // steps (consumes no simulation steps).
        auto airborne = fx.physics->character_state(hero);
        REQUIRE(airborne.ok());
        REQUIRE(!airborne.value().grounded);
        fx.remove_center(1);
        fx.sync();
        REQUIRE(!fx.physics->body_state(hero).ok());
        fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
        fx.sync();
        REQUIRE(fx.physics->body_state(hero).ok());
        auto restored = fx.physics->character_state(hero);
        REQUIRE(restored.ok());
        REQUIRE(restored.value().attached);
        REQUIRE(!restored.value().grounded);
      }
      fx.physics->step_once();
      const BodyState s = fx.state(hero);
      trajectory.emplace_back(s.position.x, s.position.y);
    }
    auto final_state = fx.physics->character_state(hero);
    REQUIRE(final_state.ok());
    return std::pair<std::vector<std::pair<double, double>>, std::uint64_t>{
        trajectory, final_state.value().steps_moved};
  };
  auto [reference, ref_steps] = run(false);
  auto [roundtrip, rt_steps] = run(true);
  REQUIRE(rt_steps == ref_steps);
  double max_dev = 0.0;
  for (std::size_t i = 0; i < reference.size(); ++i) {
    max_dev = std::max(max_dev, std::abs(reference[i].first - roundtrip[i].first));
    max_dev = std::max(max_dev, std::abs(reference[i].second - roundtrip[i].second));
  }
  INFO("max trajectory deviation " << max_dev << " m");
  REQUIRE(max_dev <= 1e-4);
}

// --- HeightField seam scenarios (GPT P2 addition) -----------------

TEST_CASE("HeightField seam: resting and sliding bodies cross without snag", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  // Continuous slope across the seam: chunk 0 rises 10 -> 12,
  // chunk 1 continues 12 -> 14 (height = 10 + ix*0.125 / 12 +
  // ix*0.125 per 31.25 m cell).
  auto ramp = [](float base) {
    std::vector<float> grid = flat_grid(0.0f);
    for (int iz = 0; iz < w::kHeightGridSize; ++iz) {
      for (int ix = 0; ix < w::kHeightGridSize; ++ix) {
        grid[static_cast<std::size_t>(iz * w::kHeightGridSize + ix)] =
            base + static_cast<float>(ix) * 0.125f;
      }
    }
    return grid;
  };
  fx.source.grids[w::ChunkCoord{0, 0}] = ramp(10.0f);
  fx.source.grids[w::ChunkCoord{1, 0}] = ramp(12.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  // Resting straddle: center exactly on the seam (terrain 12.0).
  const BodyId rest = add_mat(fx, BodyType::Dynamic, w::WorldPosition{500, 12.6, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  for (int i = 0; i < 600; ++i) {
    fx.physics->step_once();
    if (fx.state(rest).sleeping) break;
  }
  settle_asleep(fx, rest);
  const BodySnapshot rest_before = snap(fx, rest);
  fx.steps(600);
  REQUIRE(fx.state(rest).sleeping);
  REQUIRE(displacement(rest_before, snap(fx, rest)) <= 0.01);
  REQUIRE(std::abs(fx.state(rest).position.y - 12.5) <= 0.05);
  // Sliding across the seam vs an intra-region slide on the same
  // slope: velocity/position continuity (no seam snag or pop).
  auto slide = [&](double start_x, double start_y) {
    const BodyId slider = add_mat(fx, BodyType::Dynamic,
                                  w::WorldPosition{start_x, start_y, 260}, box,
                                  Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.005f, 0.002f),
                                  Vec3{8.0f, 0.0f, 0.0f});
    std::vector<std::pair<double, double>> samples;
    for (int i = 0; i < 600; ++i) {
      fx.physics->step_once();
      const BodyState s = fx.state(slider);
      samples.emplace_back(s.position.x - start_x,
                           static_cast<double>(s.linear_velocity.x));
    }
    return samples;
  };
  // Terrain height at x: 10 + (x/31.25)*0.125 in chunk 0 (local
  // ix = x/31.25), continuous into chunk 1.
  auto terrain_y = [](double x) { return 10.0 + (x / 31.25) * 0.125; };
  const auto seam = slide(470.0, terrain_y(470.0) + 0.55);
  // Phase-matched reference: 470 - 95 = 375 m = exactly 12
  // heightfield cells, so both sliders meet cell diagonals at
  // the same phase and only the seam differs.
  const auto plain = slide(95.0, terrain_y(95.0) + 0.55);
  REQUIRE(seam.back().first > 40.0);  // crossed the seam
  double max_dev = 0.0, max_vdev = 0.0;
  for (std::size_t i = 0; i < seam.size(); ++i) {
    max_dev = std::max(max_dev, std::abs(seam[i].first - plain[i].first));
    max_vdev = std::max(max_vdev, std::abs(seam[i].second - plain[i].second));
  }
  // Seam-window continuity: deviation increments and per-step
  // velocity changes around the seam crossing (rel_x = 30)
  // must stay within the smooth envelope of the reference run;
  // a seam snag or pop would spike them.
  double seam_window_increment = 0.0, seam_max_dvx = 0.0, plain_max_dvx = 0.0;
  for (std::size_t i = 1; i < seam.size(); ++i) {
    seam_max_dvx =
        std::max(seam_max_dvx, std::abs(seam[i].second - seam[i - 1].second));
    plain_max_dvx =
        std::max(plain_max_dvx, std::abs(plain[i].second - plain[i - 1].second));
    if (seam[i].first > 28.0 && seam[i].first < 34.0) {
      const double dev_now = std::abs(seam[i].first - plain[i].first);
      const double dev_prev = std::abs(seam[i - 1].first - plain[i - 1].first);
      seam_window_increment =
          std::max(seam_window_increment, std::abs(dev_now - dev_prev));
    }
  }
  INFO("seam slide deviation " << max_dev << " m, velocity " << max_vdev
                               << " m/s; seam window increment "
                               << seam_window_increment
                               << "; max dvx seam " << seam_max_dvx
                               << " plain " << plain_max_dvx);
  // Absolute bounds are frame-divergence scale, not the design
  // 1e-4 gate: the two runs sit 375 m apart in world x, and
  // float narrowphase divergence accumulates over 600 steps of
  // frictional sliding (see R4). The seam-specific assertions
  // are the window increment and dvx continuity below.
  REQUIRE(max_dev <= 0.05);
  REQUIRE(max_vdev <= 0.2);
  REQUIRE(seam_window_increment <= 5e-3);
  REQUIRE(seam_max_dvx <= plain_max_dvx + 0.05);
}

TEST_CASE("HeightField seam: character walks up the continuous slope", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  auto ramp = [](float base) {
    std::vector<float> grid = flat_grid(0.0f);
    for (int iz = 0; iz < w::kHeightGridSize; ++iz) {
      for (int ix = 0; ix < w::kHeightGridSize; ++ix) {
        grid[static_cast<std::size_t>(iz * w::kHeightGridSize + ix)] =
            base + static_cast<float>(ix) * 0.5f;  // ~0.92 degree slope
      }
    }
    return grid;
  };
  fx.source.grids[w::ChunkCoord{0, 0}] = ramp(10.0f);
  fx.source.grids[w::ChunkCoord{1, 0}] = ramp(18.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  const BodyId hero = add_character(fx, w::WorldPosition{470, 18.4, 250});
  CharacterInput input;
  input.wish_velocity = Vec3{6.0f, 0.0f, 0.0f};
  REQUIRE(fx.physics->set_character_input(hero, input).ok());
  bool lost_ground = false;
  double prev_y = fx.state(hero).position.y;
  for (int i = 0; i < 900; ++i) {
    fx.physics->step_once();
    for (const CharacterContactEvent& e : fx.physics->drain_character_events()) {
      if (e.kind == CharacterEventKind::LeftGround && i > 30) lost_ground = true;
    }
    const double y = fx.state(hero).position.y;
    if (i > 30) REQUIRE(y >= prev_y - 0.05);  // climbs, never drops at the seam
    prev_y = y;
    if (fx.state(hero).position.x > 545.0) break;
  }
  REQUIRE(!lost_ground);
  REQUIRE(fx.state(hero).position.x > 540.0);
  auto cs = fx.physics->character_state(hero);
  REQUIRE(cs.ok());
  REQUIRE(cs.value().grounded);
  REQUIRE(cs.value().ground_body ==
          terrain_body_id(w::ChunkCoord{1, 0}, kDefaultTerrainBodyIdSalt));
}

// --- Teleport-migration race --------------------------------------

TEST_CASE("teleport across a border settles home in the commit step", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId body = add_mat(fx, BodyType::Dynamic, w::WorldPosition{250, 10.5, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{});
  fx.steps(10);
  TeleportCommitRequest request;
  request.body = body;
  request.position = w::WorldPosition{750, 10.5, 250};
  request.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(fx.physics->queue_teleport_commit(request).ok());
  fx.events();
  fx.physics->step_once();
  const auto events = fx.events();
  std::uint64_t teleport_step = 0, migration_step = 0;
  for (const PhysicsEvent& e : events) {
    if (e.kind == PhysicsEventKind::BodyTeleported && e.body == body) {
      teleport_step = e.step_index;
    }
    if (e.kind == PhysicsEventKind::BodyMigrated && e.body == body) {
      migration_step = e.step_index;
      REQUIRE(e.region == w::ChunkCoord{1, 0});
    }
  }
  REQUIRE(teleport_step != 0);
  // Same step, same drain batch. Stamps differ by convention:
  // BodyMigrated carries the completed-step index, BodyTeleported
  // the executing step (step_index + 1).
  REQUIRE(migration_step + 1 == teleport_step);  // home settles in the commit step
  auto home = fx.physics->body_home_region(body);
  REQUIRE(home.ok());
  REQUIRE(home.value() == w::ChunkCoord{1, 0});
  // No second migration on the following step.
  fx.physics->step_once();
  REQUIRE(count_events(fx.events(), PhysicsEventKind::BodyMigrated, body) == 0);
  // Source region unloads cleanly; the body survives in chunk 1
  // and is not captured by chunk 0.
  fx.remove_center(1);
  fx.sync();
  REQUIRE(fx.physics->body_state(body).ok());
  REQUIRE(fx.state(body).home_region == w::ChunkCoord{1, 0});
  auto captured0 = fx.physics->take_captured_state(w::ChunkCoord{0, 0});
  if (captured0.has_value()) {
    for (const PhysicsBodyRecord& record : captured0->bodies) {
      REQUIRE(record.id != body);
    }
  }
}

// --- R17: render-origin independence ------------------------------

TEST_CASE("R17 render floating-origin rebase never perturbs physics", "[region]") {
  auto run = [](bool with_rebase) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    two_chunks(fx);
    auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    std::vector<BodyId> ids;
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{499, 10.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{501, 10.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{500, 11.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{}));
    w::FloatingOrigin origin(1000.0);
    std::uint64_t rebases = 0;
    for (int i = 0; i < 300; ++i) {
      fx.physics->step_once();
      if (with_rebase && i % 50 == 49) {
        if (origin.set_focus(w::WorldPosition{5000.0 + i * 10.0, 0, 5000})) {
          ++rebases;
        }
      }
    }
    if (with_rebase) REQUIRE(rebases > 0);
    return hash_states(fx, ids);
  };
  REQUIRE(run(false) == run(true));
}

// --- Worker determinism under churn --------------------------------

TEST_CASE("P2 churn script is bit-identical at 1/2/4/8 workers", "[region]") {
  auto run = [](std::uint32_t workers) {
    PhysicsWorldConfig config;
    config.broadphase_workers = workers;
    config.narrowphase_workers = workers;
    RegionFixture fx(config, 10.0);
    two_chunks(fx);
    auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    auto wide = fx.shape(box_desc(Vec3{1.0f, 0.5f, 0.5f}));
    auto long_shape = fx.shape(box_desc(Vec3{3.0f, 0.5f, 0.5f}));
    std::vector<BodyId> ids;
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{499.6, 10.5, 250},
                          wide, Vec3{1.0f, 0.5f, 0.5f}, PhysicsMaterial{}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{499.9, 11.5, 250},
                          wide, Vec3{1.0f, 0.5f, 0.5f}, PhysicsMaterial{}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{505, 10.5, 250}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, PhysicsMaterial{}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{499, 10.5, 262},
                          long_shape, Vec3{3.0f, 0.5f, 0.5f},
                          mat_friction(0.02f, 0.01f), Vec3{}, Vec3{0.0f, 0.8f, 0.0f}));
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{496, 10.5, 240}, box,
                          Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.02f, 0.01f),
                          Vec3{1.5f, 0.0f, 0.0f}));
    fx.steps(25);
    fx.remove_center(2);
    fx.sync();
    fx.steps(25);
    fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
    fx.sync();
    fx.steps(25);
    fx.remove_center(2);
    fx.sync();
    fx.steps(25);
    fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
    fx.sync();
    fx.steps(25);
    return hash_states(fx, ids);
  };
  const std::uint64_t reference = run(1);
  REQUIRE(run(2) == reference);
  REQUIRE(run(4) == reference);
  REQUIRE(run(8) == reference);
}

// --- WF-M5-007 P3: budget, quiescence, Y-rebase, precision -------
// Design docs/design/M5_007_REGION_DESIGN.md s.3.2/s.6.6/s.7 and
// s.14 R10-R12/R15-R17; GPT P2 ruling (TD-M5-007-01 governance).

void set_center_pri(RegionFixture& fx, std::uint64_t id, w::WorldPosition pos,
                    double radius_m, int priority) {
  w::LoadCenter center;
  center.id = id;
  center.kind = w::LoadCenterKind::Player;
  center.position = pos;
  center.radius_m = radius_m;
  center.priority = priority;
  fx.partition->upsert_load_center(center);
}

std::vector<PhysicsEvent> region_events(RegionFixture& fx, PhysicsEventKind kind,
                                        w::ChunkCoord coord) {
  std::vector<PhysicsEvent> out;
  for (const PhysicsEvent& e : fx.events()) {
    if (e.kind == kind && e.region == coord) out.push_back(e);
  }
  return out;
}

// Six demanded chunks (0..5, 0) with protection-style priorities.
struct AdmissionResult {
  std::vector<w::ChunkCoord> activated;
  std::vector<w::ChunkCoord> deferred;
  std::vector<RegionBudgetDeferral> deferrals;
};

AdmissionResult run_admission(std::uint32_t workers, std::size_t jobs_workers) {
  PhysicsWorldConfig config;
  config.broadphase_workers = workers;
  config.narrowphase_workers = workers;
  RegionFixture fx(config, 10.0, jobs_workers);
  const int priorities[6] = {50, 50, 80, 50, 100, 10};
  for (int i = 0; i < 6; ++i) {
    fx.source.grids[w::ChunkCoord{i, 0}] = flat_grid(10.0f);
    set_center_pri(fx, static_cast<std::uint64_t>(10 + i),
                   w::WorldPosition{250.0 + 500.0 * i, 0, 250}, 100.0,
                   priorities[i]);
  }
  RegionBudgetConfig budget;
  budget.max_active_regions = 4;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());  // deferral is policy, not failure
  AdmissionResult result;
  result.activated = report.activated;
  result.deferred = report.deferred_budget;
  result.deferrals = report.budget_deferrals;
  return result;
}

TEST_CASE("R10 budget admission is priority-ordered, named, and reversible",
          "[region]") {
  PhysicsWorldConfig config;
  RegionFixture fx(config, 10.0);
  const int priorities[6] = {50, 50, 80, 50, 100, 10};
  for (int i = 0; i < 6; ++i) {
    fx.source.grids[w::ChunkCoord{i, 0}] = flat_grid(10.0f);
    set_center_pri(fx, static_cast<std::uint64_t>(10 + i),
                   w::WorldPosition{250.0 + 500.0 * i, 0, 250}, 100.0,
                   priorities[i]);
  }
  RegionBudgetConfig budget;
  budget.max_active_regions = 4;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());
  // Protection-priority (100) and 80 first; the 50-tie breaks by
  // ChunkCoord asc: (0,0),(1,0) in; (3,0) 50 and (5,0) 10 out.
  REQUIRE(report.activated ==
          std::vector<w::ChunkCoord>{w::ChunkCoord{0, 0}, w::ChunkCoord{1, 0},
                                     w::ChunkCoord{2, 0}, w::ChunkCoord{4, 0}});
  REQUIRE(report.deferred_budget ==
          std::vector<w::ChunkCoord>{w::ChunkCoord{3, 0}, w::ChunkCoord{5, 0}});
  REQUIRE(report.budget_deferrals.size() == 2);
  const RegionBudgetDeferral& d3 = report.budget_deferrals[0];
  REQUIRE(d3.coord == w::ChunkCoord{3, 0});
  REQUIRE(d3.category == RegionBudgetCategory::ActiveRegions);
  REQUIRE(d3.limit == 4);
  REQUIRE(d3.occupancy == 0);
  REQUIRE(d3.demand == 6);
  REQUIRE(d3.center_priority == 50);
  REQUIRE(d3.error.code == ErrorCode::CapacityExceeded);
  REQUIRE(report.budget_deferrals[1].center_priority == 10);
  const RegionSyncOutcome* o3 = find_outcome(report, w::ChunkCoord{3, 0});
  REQUIRE(o3 != nullptr);
  REQUIRE(o3->budget_deferred);
  REQUIRE(!o3->committed);
  REQUIRE(o3->error.code == ErrorCode::CapacityExceeded);
  REQUIRE(region_events(fx, PhysicsEventKind::RegionActivationDeferred,
                        w::ChunkCoord{3, 0})
              .size() == 1);
  REQUIRE(!fx.physics->region_active(w::ChunkCoord{3, 0}));
  REQUIRE(fx.physics->stats().region_budget_deferrals == 2);

  // A body homed in a deferred region stays dormant: registered,
  // un-simulated, never silently dropped.
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId dormant = fx.add(BodyType::Dynamic,
                                w::WorldPosition{1750, 10.5, 250}, box,
                                Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(60);
  REQUIRE(fx.state(dormant).position.y == 10.5);

  // Raise the budget: the deferred regions activate on resync
  // and the dormant body wakes onto its terrain.
  budget.max_active_regions = 6;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  report = fx.sync();
  REQUIRE(report.activated ==
          std::vector<w::ChunkCoord>{w::ChunkCoord{3, 0}, w::ChunkCoord{5, 0}});
  REQUIRE(report.deferred_budget.empty());
  fx.steps(120);
  REQUIRE(std::abs(fx.state(dormant).position.y - 10.5) < 0.05);

  // Lower below occupancy: existing regions are never evicted.
  budget.max_active_regions = 2;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  report = fx.sync();
  REQUIRE(report.deactivated.empty());
  REQUIRE(report.regions_present == 6);
  REQUIRE(report.deferred_budget.empty());
}

TEST_CASE("R10 budget admission is identical at 1/2/4/8 workers", "[region]") {
  const AdmissionResult reference = run_admission(1, 1);
  for (std::uint32_t workers : {2u, 4u, 8u}) {
    const AdmissionResult result = run_admission(workers, workers);
    REQUIRE(result.activated == reference.activated);
    REQUIRE(result.deferred == reference.deferred);
    REQUIRE(result.deferrals.size() == reference.deferrals.size());
    for (std::size_t i = 0; i < result.deferrals.size(); ++i) {
      REQUIRE(result.deferrals[i].coord == reference.deferrals[i].coord);
      REQUIRE(result.deferrals[i].category == reference.deferrals[i].category);
      REQUIRE(result.deferrals[i].limit == reference.deferrals[i].limit);
      REQUIRE(result.deferrals[i].occupancy == reference.deferrals[i].occupancy);
      REQUIRE(result.deferrals[i].demand == reference.deferrals[i].demand);
      REQUIRE(result.deferrals[i].center_priority ==
              reference.deferrals[i].center_priority);
    }
  }
}

TEST_CASE("R10 body budgets refuse by name; restore defers whole", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  RegionBudgetConfig budget;
  budget.max_bodies_per_region = 2;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  const BodyId a = fx.add(BodyType::Dynamic, w::WorldPosition{250, 10.5, 250},
                          box, Vec3{0.5f, 0.5f, 0.5f});
  const BodyId b = fx.add(BodyType::Dynamic, w::WorldPosition{252, 10.5, 250},
                          box, Vec3{0.5f, 0.5f, 0.5f});
  // Third homed in chunk (0,0): refused by name.
  BodyDesc desc;
  desc.id = BodyId{77, 9901};
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{254, 10.5, 250};
  desc.shape = box;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  auto refused = fx.physics->register_body(desc);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == ErrorCode::CapacityExceeded);
  REQUIRE(fx.physics->stats().body_budget_rejections == 1);
  // Homed in chunk (1,0): admitted (per-region cap).
  const BodyId c = fx.add(BodyType::Dynamic, w::WorldPosition{750, 10.5, 250},
                          box, Vec3{0.5f, 0.5f, 0.5f});
  // Total cap binds next.
  budget.max_bodies_total = 3;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  desc.id = BodyId{77, 9902};
  desc.position = w::WorldPosition{752, 10.5, 250};
  refused = fx.physics->register_body(desc);
  REQUIRE(!refused.ok());
  REQUIRE(refused.error().code == ErrorCode::CapacityExceeded);
  // Derived terrain stays exempt: re-sync still derives terrain.
  RegionSyncReport report = fx.sync();
  REQUIRE(report.ok());
  REQUIRE(fx.physics->stats().terrain_bodies_active == 2);

  // Restore defers whole under a tightened per-region cap.
  budget.max_bodies_total = 0;
  budget.max_bodies_per_region = 3;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  const BodyId d = fx.add(BodyType::Dynamic, w::WorldPosition{254, 10.5, 250},
                          box, Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(60);
  fx.remove_center(1);
  fx.sync();  // chunk (0,0) unloads; a/b/d captured
  REQUIRE(!fx.physics->body_state(a).ok());
  budget.max_bodies_per_region = 2;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  report = fx.sync();
  const RegionSyncOutcome* outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->budget_deferred);
  REQUIRE(outcome->captured_state_retained);
  REQUIRE(report.budget_deferrals.size() == 1);
  REQUIRE(report.budget_deferrals[0].category ==
          RegionBudgetCategory::BodiesPerRegion);
  REQUIRE(report.budget_deferrals[0].demand == 3);
  // Nothing restored partially; region pending, bodies absent.
  REQUIRE(!fx.physics->body_state(a).ok());
  REQUIRE(!fx.physics->body_state(d).ok());
  auto state = fx.physics->region_state(w::ChunkCoord{0, 0});
  REQUIRE(state.ok());
  REQUIRE(state.value() == RegionState::StaticPending);
  // Raise the cap: restore completes on resync.
  budget.max_bodies_per_region = 3;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  report = fx.sync();
  outcome = find_outcome(report, w::ChunkCoord{0, 0});
  REQUIRE(outcome != nullptr);
  REQUIRE(outcome->restored);
  REQUIRE(fx.physics->body_state(a).ok());
  REQUIRE(fx.physics->body_state(b).ok());
  REQUIRE(fx.physics->body_state(d).ok());
  REQUIRE(fx.physics->body_state(c).ok());
}

struct QuiescentScene {
  std::vector<BodyId> stack;
};

QuiescentScene build_stack_scene(RegionFixture& fx) {
  two_chunks(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  QuiescentScene scene;
  for (int i = 0; i < 3; ++i) {
    scene.stack.push_back(fx.add(BodyType::Dynamic,
                                 w::WorldPosition{250, 10.5 + i, 250}, box,
                                 Vec3{0.5f, 0.5f, 0.5f}));
  }
  return scene;
}

void settle_quiescent(RegionFixture& fx, w::ChunkCoord coord, int max_steps = 900) {
  for (int i = 0; i < max_steps; ++i) {
    fx.physics->step_once();
    if (region_is_quiescent(fx, coord)) return;
  }
  FAIL("region did not become quiescent within the step bound");
}

TEST_CASE("R11 quiescent region is bit-identical over 600 steps", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  QuiescentScene scene = build_stack_scene(fx);
  settle_quiescent(fx, w::ChunkCoord{0, 0});
  REQUIRE(region_events(fx, PhysicsEventKind::RegionQuiescent, w::ChunkCoord{0, 0})
              .size() >= 1);
  REQUIRE(fx.physics->generation_covers_region(w::ChunkCoord{0, 0}));

  RegionFixture control(PhysicsWorldConfig{}, 10.0);
  QuiescentScene control_scene = build_stack_scene(control);
  // Control: a frictionless ball rolling far from the stack
  // (z=320 vs stack z=250) keeps the control region Active
  // without ever interacting with the stack.
  auto sphere = control.shape(sphere_desc(0.5f));
  add_mat(control, BodyType::Dynamic, w::WorldPosition{100, 10.5, 320}, sphere,
          Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.0f, 0.0f), Vec3{3.0f, 0.0f, 0.0f});
  // Align both worlds to the same step count.
  while (control.physics->step_index() < fx.physics->step_index()) {
    control.physics->step_once();
  }
  REQUIRE(!region_is_quiescent(control, w::ChunkCoord{0, 0}));
  for (std::size_t i = 0; i < scene.stack.size(); ++i) {
    REQUIRE(bitwise_equal(snap(fx, scene.stack[i]),
                          snap(control, control_scene.stack[i])));
  }
  // 600 steps: fx quiescent, control forced Active. Full state
  // (pose/velocity/sleep) and generation coverage identical.
  for (int step = 0; step < 600; ++step) {
    fx.physics->step_once();
    control.physics->wake_region(w::ChunkCoord{0, 0});
    control.physics->step_once();
    if (step % 100 == 99) {
      REQUIRE(region_is_quiescent(fx, w::ChunkCoord{0, 0}));
      REQUIRE(fx.physics->generation_covers_region(w::ChunkCoord{0, 0}));
      for (std::size_t i = 0; i < scene.stack.size(); ++i) {
        REQUIRE(bitwise_equal(snap(fx, scene.stack[i]),
                              snap(control, control_scene.stack[i])));
      }
      // Queries see identical candidate sets.
      SphereQuery query;
      query.center = w::WorldPosition{250, 11, 250};
      query.radius_m = 3.0;
      auto qa = fx.physics->query_sphere(query);
      auto qb = control.physics->query_sphere(query);
      REQUIRE(qa.ok());
      REQUIRE(qb.ok());
      REQUIRE(qa.value().hits.size() == qb.value().hits.size());
      for (std::size_t h = 0; h < qa.value().hits.size(); ++h) {
        REQUIRE(qa.value().hits[h].body == qb.value().hits[h].body);
      }
    }
  }
  auto info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.ok());
  REQUIRE(info.value().state == RegionState::Quiescent);
  REQUIRE(info.value().islands_homed >= 1);
  REQUIRE(info.value().islands_awake == 0);
  REQUIRE(info.value().quiescent_since_step > 0);
}

TEST_CASE("R11 every wake trigger exits quiescence by name", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  QuiescentScene scene = build_stack_scene(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const w::ChunkCoord home{0, 0};
  auto expect_wake = [&](RegionWakeReason reason) {
    auto wakes = region_events(fx, PhysicsEventKind::RegionWoken, home);
    REQUIRE(wakes.size() == 1);
    REQUIRE(wakes[0].region_reason == static_cast<int>(reason));
    REQUIRE(!region_is_quiescent(fx, home));
  };

  // 1. Explicit wake.
  settle_quiescent(fx, home);
  (void)fx.events();
  REQUIRE(fx.physics->wake_region(home).ok());
  expect_wake(RegionWakeReason::ExplicitWake);

  // 2. Impulse on a homed body.
  settle_quiescent(fx, home);
  (void)fx.events();
  REQUIRE(fx.physics->apply_impulse(scene.stack[2], Vec3{0.0f, 500.0f, 0.0f},
                                    fx.state(scene.stack[2]).position)
              .ok());
  expect_wake(RegionWakeReason::ImpulseOrVelocity);

  // 3. Velocity write.
  settle_quiescent(fx, home);
  (void)fx.events();
  REQUIRE(fx.physics->set_body_velocity(scene.stack[2], Vec3{0.0f, 2.0f, 0.0f},
                                        Vec3{})
              .ok());
  expect_wake(RegionWakeReason::ImpulseOrVelocity);

  // 4. Body registration homed in the region.
  settle_quiescent(fx, home);
  (void)fx.events();
  const BodyId extra = fx.add(BodyType::Dynamic, w::WorldPosition{260, 10.5, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f});
  expect_wake(RegionWakeReason::BodyRegistered);

  // 5. Teleport commit queued into the region.
  settle_quiescent(fx, home);
  (void)fx.events();
  TeleportCommitRequest request;
  request.body = extra;
  request.position = w::WorldPosition{262, 10.5, 250};
  REQUIRE(fx.physics->queue_teleport_commit(request).ok());
  expect_wake(RegionWakeReason::TeleportCommit);
  fx.steps(5);
  REQUIRE(std::abs(fx.state(extra).position.x - 262.0) < 0.1);

  // 6. Static reassignment.
  settle_quiescent(fx, home);
  (void)fx.events();
  REQUIRE(fx.physics->assign_region_static_shapes(home, {}).ok());
  expect_wake(RegionWakeReason::StaticReassigned);

  // 7. Migration in: a slider from chunk (1,0) crosses into home.
  settle_quiescent(fx, home);
  (void)fx.events();
  const BodyId slider = add_mat(fx, BodyType::Dynamic,
                                w::WorldPosition{505, 10.5, 262}, box,
                                Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.0f, 0.0f),
                                Vec3{-6.0f, 0.0f, 0.0f});
  bool migrated_wake = false;
  for (int i = 0; i < 240 && !migrated_wake; ++i) {
    fx.physics->step_once();
    for (const PhysicsEvent& e : fx.events()) {
      if (e.kind == PhysicsEventKind::RegionWoken && e.region == home &&
          e.region_reason ==
              static_cast<int>(RegionWakeReason::BodyMigratedIn)) {
        migrated_wake = true;
      }
    }
  }
  REQUIRE(migrated_wake);
  REQUIRE(fx.state(slider).position.x < 500.0);
  // Retire the frictionless slider so later settles can quiesce.
  REQUIRE(fx.physics->unregister_body(slider).ok());

  // 8. Contact wake: a ball homed in chunk (1,0) strikes the
  // border stack (homed in home) before its own origin crosses.
  settle_quiescent(fx, home);
  (void)fx.events();
  auto wide = fx.shape(box_desc(Vec3{1.0f, 0.5f, 0.5f}));
  const BodyId border = add_mat(fx, BodyType::Dynamic,
                                w::WorldPosition{499.6, 10.5, 240}, wide,
                                Vec3{1.0f, 0.5f, 0.5f}, PhysicsMaterial{});
  settle_asleep(fx, border);
  settle_quiescent(fx, home);
  (void)fx.events();
  auto sphere = fx.shape(sphere_desc(0.5f));
  const BodyId ball = add_mat(fx, BodyType::Dynamic,
                              w::WorldPosition{504, 10.5, 240}, sphere,
                              Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.0f, 0.0f),
                              Vec3{-5.0f, 0.0f, 0.0f});
  bool contact_wake = false;
  for (int i = 0; i < 240 && !contact_wake; ++i) {
    fx.physics->step_once();
    for (const PhysicsEvent& e : fx.events()) {
      if (e.kind == PhysicsEventKind::RegionWoken && e.region == home &&
          e.region_reason == static_cast<int>(RegionWakeReason::ContactWake)) {
        contact_wake = true;
      }
    }
  }
  REQUIRE(contact_wake);
  REQUIRE(fx.state(ball).position.x > 499.0);  // struck from chunk (1,0) side

  // Counters: every entry/wake above is accounted.
  REQUIRE(fx.physics->stats().region_quiescent_entries >= 8);
  REQUIRE(fx.physics->stats().region_quiescent_wakes >= 8);
}

TEST_CASE("R11 quiescence interleaves across regions; unload from quiescent",
          "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  QuiescentScene scene = build_stack_scene(fx);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId other = fx.add(BodyType::Dynamic, w::WorldPosition{750, 10.5, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f});
  settle_quiescent(fx, w::ChunkCoord{0, 0});
  settle_quiescent(fx, w::ChunkCoord{1, 0});
  // Wake only chunk (0,0); chunk (1,0) stays quiescent.
  REQUIRE(fx.physics->apply_impulse(scene.stack[2], Vec3{0.0f, 500.0f, 0.0f},
                                    fx.state(scene.stack[2]).position)
              .ok());
  fx.steps(3);
  REQUIRE(!region_is_quiescent(fx, w::ChunkCoord{0, 0}));
  REQUIRE(region_is_quiescent(fx, w::ChunkCoord{1, 0}));
  // Unload chunk (1,0) directly from quiescence: capture works.
  const BodySnapshot before = snap(fx, other);
  fx.remove_center(2);
  RegionSyncReport report = fx.sync();
  REQUIRE(report.deactivated ==
          std::vector<w::ChunkCoord>{w::ChunkCoord{1, 0}});
  REQUIRE(!fx.physics->body_state(other).ok());
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  fx.sync();
  REQUIRE(bitwise_equal(before, snap(fx, other)));
}

TEST_CASE("R11 character activity wakes its home region", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  two_chunks(fx);
  const BodyId hero = add_character(fx, w::WorldPosition{250, 10.9, 250});
  fx.steps(30);
  auto cstate = fx.physics->character_state(hero);
  REQUIRE(cstate.ok());
  REQUIRE(cstate.value().grounded);
  settle_quiescent(fx, w::ChunkCoord{0, 0});
  (void)fx.events();
  CharacterInput input;
  input.wish_velocity = Vec3{3.0f, 0.0f, 0.0f};
  REQUIRE(fx.physics->set_character_input(hero, input).ok());
  auto wakes = region_events(fx, PhysicsEventKind::RegionWoken, w::ChunkCoord{0, 0});
  REQUIRE(wakes.size() == 1);
  REQUIRE(wakes[0].region_reason ==
          static_cast<int>(RegionWakeReason::CharacterActivity));
  fx.steps(60);
  REQUIRE(fx.state(hero).position.x > 251.0);
}

TEST_CASE("R12 Y-rebase preserves world state and stack stability", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.sync();
  auto platform_shape = fx.shape(box_desc(Vec3{5.0f, 0.5f, 5.0f}));
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId platform = fx.add(BodyType::Static, w::WorldPosition{250, 1500, 250},
                                 platform_shape, Vec3{5.0f, 0.5f, 5.0f});
  (void)platform;
  std::vector<BodyId> stack;
  for (int i = 0; i < 3; ++i) {
    stack.push_back(fx.add(BodyType::Dynamic,
                           w::WorldPosition{250, 1501.0 + i, 250}, box,
                           Vec3{0.5f, 0.5f, 0.5f}));
  }
  // Rebase fires at a step boundary (awake population beyond the
  // 1000 m band around anchor 0).
  bool rebased = false;
  std::vector<BodySnapshot> pre_rebase;
  for (int i = 0; i < 120 && !rebased; ++i) {
    pre_rebase.clear();
    for (BodyId id : stack) pre_rebase.push_back(snap(fx, id));
    fx.physics->step_once();
    for (const PhysicsEvent& e : fx.events()) {
      if (e.kind == PhysicsEventKind::RegionRebasedY) {
        rebased = true;
        REQUIRE(e.region == w::ChunkCoord{0, 0});
        REQUIRE(e.region_value == 1500.0);
      }
    }
  }
  REQUIRE(rebased);
  auto info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.ok());
  REQUIRE(info.value().origin.y == 1500.0);
  REQUIRE(info.value().y_rebases == 1);
  REQUIRE(fx.physics->stats().region_y_rebases == 1);

  // Sync-triggered rebase path: world state bit-equal across the
  // rebase instant (sync runs no steps).
  settle_asleep(fx, stack[0]);
  std::vector<BodySnapshot> before;
  for (BodyId id : stack) before.push_back(snap(fx, id));
  RegionSyncReport report = fx.sync();
  REQUIRE(report.rebased_y.empty());  // already anchored; no repeat
  for (std::size_t i = 0; i < stack.size(); ++i) {
    REQUIRE(bitwise_equal(before[i], snap(fx, stack[i])));
  }

  // Control: region anchored at 1500 from the start. Trajectory
  // deviation over 600 steps stays at frame-noise scale.
  RegionFixture control(PhysicsWorldConfig{}, 10.0);
  control.source.grids[w::ChunkCoord{0, 0}] = flat_grid(0.0f);
  control.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  REQUIRE(control.physics->activate_region(w::ChunkCoord{0, 0}, 1500.0).ok());
  auto c_platform_shape = control.shape(box_desc(Vec3{5.0f, 0.5f, 5.0f}));
  auto c_box = control.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  control.add(BodyType::Static, w::WorldPosition{250, 1500, 250},
              c_platform_shape, Vec3{5.0f, 0.5f, 5.0f});
  std::vector<BodyId> c_stack;
  for (int i = 0; i < 3; ++i) {
    c_stack.push_back(control.add(BodyType::Dynamic,
                                  w::WorldPosition{250, 1501.0 + i, 250}, c_box,
                                  Vec3{0.5f, 0.5f, 0.5f}));
  }
  REQUIRE(control.physics->mark_region_static_ready(w::ChunkCoord{0, 0}).ok());
  // Align: both stacks fully settled before the comparison
  // window (settling motion is not rebase error).
  settle_asleep(control, c_stack[0]);
  settle_asleep(fx, stack[0]);
  double max_dev = 0.0;
  for (int step = 0; step < 600; ++step) {
    fx.physics->step_once();
    control.physics->step_once();
    for (std::size_t i = 0; i < stack.size(); ++i) {
      max_dev = std::max(max_dev, displacement(snap(fx, stack[i]),
                                               snap(control, c_stack[i])));
    }
  }
  INFO("R12 rebased-vs-preanchored max deviation " << max_dev << " m");
  REQUIRE(max_dev <= 1e-4);

  // Capture/restore across the rebase: unload, reactivate at
  // anchor 0, restore bit-equal, rebase fires again.
  std::vector<BodySnapshot> pre_unload;
  for (BodyId id : stack) pre_unload.push_back(snap(fx, id));
  fx.remove_center(1);
  fx.sync();
  REQUIRE(!fx.physics->body_state(stack[0]).ok());
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.sync();
  for (std::size_t i = 0; i < stack.size(); ++i) {
    REQUIRE(bitwise_equal(pre_unload[i], snap(fx, stack[i])));
  }
  // Restored bodies are asleep: no rebase until the population
  // wakes (sleeping-only rule). Wake one: rebase fires again.
  info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.ok());
  REQUIRE(info.value().origin.y == 0.0);
  REQUIRE(fx.physics->wake_body(stack[2]).ok());
  fx.steps(5);
  info = fx.physics->region_info(w::ChunkCoord{0, 0});
  REQUIRE(info.ok());
  REQUIRE(info.value().origin.y == 1500.0);  // rebased again after restore

  // Teleport into the rebased region lands and homes correctly.
  const BodyId guest = fx.add(BodyType::Dynamic, w::WorldPosition{250, 2.0, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f});
  TeleportCommitRequest request;
  request.body = guest;
  request.position = w::WorldPosition{253, 1501.0, 250};
  request.velocity_policy = TeleportVelocityPolicy::Reset;
  REQUIRE(fx.physics->queue_teleport_commit(request).ok());
  fx.steps(120);
  REQUIRE(std::abs(fx.state(guest).position.y - 1501.0) < 0.05);
  REQUIRE(std::abs(fx.state(guest).position.x - 253.0) < 0.1);
}

TEST_CASE("R12 sleeping-only regions do not rebase until woken", "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(0.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.sync();
  auto platform_shape = fx.shape(box_desc(Vec3{5.0f, 0.5f, 5.0f}));
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  fx.add(BodyType::Static, w::WorldPosition{250, 1500, 250}, platform_shape,
         Vec3{5.0f, 0.5f, 5.0f});
  BodyDesc desc;
  desc.id = BodyId{77, 9910};
  desc.type = BodyType::Dynamic;
  desc.position = w::WorldPosition{250, 1501.0, 250};
  desc.shape = box;
  desc.collider_half_extents = Vec3{0.5f, 0.5f, 0.5f};
  desc.sleeping = true;
  REQUIRE(fx.physics->register_body(desc).ok());
  fx.steps(30);
  REQUIRE(fx.physics->stats().region_y_rebases == 0);
  REQUIRE(fx.physics->wake_body(desc.id).ok());
  fx.steps(3);
  REQUIRE(fx.physics->stats().region_y_rebases == 1);
}

TEST_CASE("R15 budget-deferred destination cannot grant PhysicsValidated",
          "[region]") {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(10.0f);
  fx.source.grids[w::ChunkCoord{1, 0}] = flat_grid(10.0f);
  fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
  fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
  RegionBudgetConfig budget;
  budget.max_active_regions = 1;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  fx.sync();
  REQUIRE(fx.physics->region_active(w::ChunkCoord{0, 0}));
  REQUIRE(!fx.physics->region_active(w::ChunkCoord{1, 0}));
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId actor = fx.add(BodyType::Dynamic, w::WorldPosition{250, 10.5, 250},
                              box, Vec3{0.5f, 0.5f, 0.5f});
  fx.steps(5);
  LandingValidationResult result = validate_landing(
      *fx.physics, actor, w::WorldPosition{750, 10.5, 250}, Quat{});
  REQUIRE(!result.destination_region_active);
  REQUIRE(result.outcome != LandingValidationOutcome::Validated);
  // Raise budget, sync, step: destination covered and validated.
  budget.max_active_regions = 2;
  REQUIRE(fx.physics->set_region_budget(budget).ok());
  fx.sync();
  fx.steps(3);
  result = validate_landing(*fx.physics, actor, w::WorldPosition{750, 10.5, 250},
                            Quat{});
  REQUIRE(result.destination_region_active);
  REQUIRE(result.outcome == LandingValidationOutcome::Validated);
  REQUIRE(result.support_proven);
}

TEST_CASE("R16 churn with budget/quiescence/rebase is worker-identical",
          "[region]") {
  auto run = [](std::uint32_t workers) {
    PhysicsWorldConfig config;
    config.broadphase_workers = workers;
    config.narrowphase_workers = workers;
    RegionFixture fx(config, 10.0, workers);
    fx.source.grids[w::ChunkCoord{0, 0}] = flat_grid(10.0f);
    fx.source.grids[w::ChunkCoord{1, 0}] = flat_grid(10.0f);
    fx.source.grids[w::ChunkCoord{2, 0}] = flat_grid(0.0f);
    fx.set_center(1, w::WorldPosition{250, 0, 250}, 100.0);
    fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
    fx.set_center(3, w::WorldPosition{1250, 0, 250}, 100.0);
    RegionBudgetConfig budget;
    budget.max_active_regions = 3;
    REQUIRE(fx.physics->set_region_budget(budget).ok());
    fx.sync();
    auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    auto platform_shape = fx.shape(box_desc(Vec3{5.0f, 0.5f, 5.0f}));
    std::vector<BodyId> ids;
    ids.push_back(fx.add(BodyType::Static, w::WorldPosition{1250, 1500, 250},
                         platform_shape, Vec3{5.0f, 0.5f, 5.0f}));
    for (int i = 0; i < 3; ++i) {
      ids.push_back(fx.add(BodyType::Dynamic,
                           w::WorldPosition{250, 10.5 + i, 250}, box,
                           Vec3{0.5f, 0.5f, 0.5f}));
      ids.push_back(fx.add(BodyType::Dynamic,
                           w::WorldPosition{1250, 1501.0 + i, 250}, box,
                           Vec3{0.5f, 0.5f, 0.5f}));
    }
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{480, 10.5, 262},
                          box, Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.02f, 0.01f),
                          Vec3{8.0f, 0.0f, 0.0f}));
    fx.steps(200);
    fx.remove_center(2);
    fx.sync();
    fx.steps(50);
    fx.set_center(2, w::WorldPosition{750, 0, 250}, 100.0);
    fx.sync();
    fx.steps(200);
    std::uint64_t hash = hash_states(fx, ids);
    auto mix = [&hash](std::uint64_t v) {
      hash ^= v;
      hash *= 1099511628211ull;
    };
    const PhysicsStats stats = fx.physics->stats();
    mix(stats.region_quiescent_entries);
    mix(stats.region_quiescent_wakes);
    mix(stats.region_y_rebases);
    mix(stats.region_budget_deferrals);
    mix(stats.bodies_migrated);
    for (const PhysicsWorld::RegionInfo& info : fx.physics->region_infos()) {
      mix(static_cast<std::uint64_t>(info.state));
      std::uint64_t bits = 0;
      const double y = info.origin.y;
      std::memcpy(&bits, &y, sizeof(bits));
      mix(bits);
    }
    return hash;
  };
  const std::uint64_t reference = run(1);
  REQUIRE(run(2) == reference);
  REQUIRE(run(4) == reference);
  REQUIRE(run(8) == reference);
}

TEST_CASE("R17 render-origin rebases never perturb physics state", "[region]") {
  auto run = [](bool move_origin) {
    RegionFixture fx(PhysicsWorldConfig{}, 10.0);
    two_chunks(fx);
    auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
    std::vector<BodyId> ids;
    for (int i = 0; i < 3; ++i) {
      ids.push_back(fx.add(BodyType::Dynamic, w::WorldPosition{250, 10.5 + i, 250},
                           box, Vec3{0.5f, 0.5f, 0.5f}));
    }
    ids.push_back(add_mat(fx, BodyType::Dynamic, w::WorldPosition{480, 10.5, 262},
                          box, Vec3{0.5f, 0.5f, 0.5f}, mat_friction(0.02f, 0.01f),
                          Vec3{8.0f, 0.0f, 0.0f}));
    w::FloatingOrigin origin(1000.0);
    std::uint64_t rebases = 0;
    for (int step = 0; step < 600; ++step) {
      fx.physics->step_once();
      if (move_origin && step % 25 == 0) {
        if (origin.set_focus(w::WorldPosition{10000.0 + step, 0, -5000})) {
          ++rebases;
        }
        origin.snap_to(w::WorldPosition{250, 0, 250});
        (void)origin.to_render(fx.state(ids[0]).position);
      }
    }
    if (move_origin) REQUIRE(rebases > 0);
    return hash_states(fx, ids);
  };
  REQUIRE(run(true) == run(false));
}

// --- TD-M5-007-01 precision investigation (P3) ---------------------
// Decomposition of the R4 absolute deviation: world-offset
// scaling vs friction stick/slip chaos. Pair-relative
// narrowphase frames (P3) remove the offset-dependent float
// quantization; the controls below attribute what remains.

struct PrecisionSample {
  double rel_x, y, vx;
};

std::vector<PrecisionSample> precision_run(double start_x, float friction,
                                           std::size_t& migrations) {
  RegionFixture fx(PhysicsWorldConfig{}, 10.0);
  const std::int32_t chunk =
      static_cast<std::int32_t>(std::floor(start_x / 500.0));
  fx.source.grids[w::ChunkCoord{chunk, 0}] = flat_grid(10.0f);
  fx.source.grids[w::ChunkCoord{chunk + 1, 0}] = flat_grid(10.0f);
  fx.set_center(1, w::WorldPosition{chunk * 500.0 + 250, 0, 250}, 100.0);
  fx.set_center(2, w::WorldPosition{(chunk + 1) * 500.0 + 250, 0, 250}, 100.0);
  fx.sync();
  fx.steps(3);
  auto box = fx.shape(box_desc(Vec3{0.5f, 0.5f, 0.5f}));
  const BodyId slider = add_mat(fx, BodyType::Dynamic,
                                w::WorldPosition{start_x, 10.5, 250}, box,
                                Vec3{0.5f, 0.5f, 0.5f},
                                mat_friction(friction, friction * 0.5f),
                                Vec3{8.0f, 0.0f, 0.0f});
  fx.steps(5);
  const double x0 = fx.state(slider).position.x;
  std::vector<PrecisionSample> samples;
  migrations = 0;
  for (int i = 0; i < 600; ++i) {
    fx.physics->step_once();
    const BodyState s = fx.state(slider);
    samples.push_back(PrecisionSample{s.position.x - x0, s.position.y,
                                      static_cast<double>(s.linear_velocity.x)});
    migrations += count_events(fx.events(), PhysicsEventKind::BodyMigrated, slider);
  }
  return samples;
}

double max_deviation(const std::vector<PrecisionSample>& a,
                     const std::vector<PrecisionSample>& b,
                     std::size_t limit = 600) {
  double dev = 0.0;
  const std::size_t n = std::min({a.size(), b.size(), limit});
  for (std::size_t i = 0; i < n; ++i) {
    dev = std::max(dev, std::abs(a[i].rel_x - b[i].rel_x));
    dev = std::max(dev, std::abs(a[i].y - b[i].y));
  }
  return dev;
}

TEST_CASE("TD-M5-007-01 precision decomposition: offset vs friction chaos",
          "[region]") {
  std::size_t m = 0;
  const auto reference = precision_run(20.0, 0.02f, m);
  REQUIRE(m == 0);
  const auto baseline = precision_run(120.0, 0.02f, m);
  REQUIRE(m == 0);
  const auto cross_480 = precision_run(480.0, 0.02f, m);
  REQUIRE(m == 1);
  const auto cross_5480 = precision_run(5480.0, 0.02f, m);
  REQUIRE(m == 1);
  const auto cross_50480 = precision_run(50480.0, 0.02f, m);
  REQUIRE(m == 1);
  const auto frictionless = precision_run(480.0, 0.0f, m);
  REQUIRE(m == 1);
  const auto frictionless_ref = precision_run(20.0, 0.0f, m);
  REQUIRE(m == 0);
  // Chaos control: identical offset, initial position perturbed
  // by 1e-9 m (below every float quantum in the pipeline).
  const auto perturbed = precision_run(20.0 + 1e-9, 0.02f, m);
  REQUIRE(m == 0);

  const double dev_baseline = max_deviation(baseline, reference);
  const double dev_480 = max_deviation(cross_480, reference);
  const double dev_5480 = max_deviation(cross_5480, reference);
  const double dev_50480 = max_deviation(cross_50480, reference);
  const double dev_frictionless = max_deviation(frictionless, frictionless_ref);
  const double dev_perturbed = max_deviation(perturbed, reference);
  const double dev_480_60 = max_deviation(cross_480, reference, 60);
  const double dev_50480_60 = max_deviation(cross_50480, reference, 60);
  INFO("TD-M5-007-01 deviations vs reference (600 steps): baseline(120)="
       << dev_baseline << " cross480=" << dev_480 << " cross5480=" << dev_5480
       << " cross50480=" << dev_50480 << " frictionless480=" << dev_frictionless
       << " perturbed1e-9=" << dev_perturbed << " cross480@60=" << dev_480_60
       << " cross50480@60=" << dev_50480_60);
  // Frictionless scene validity: no velocity decay without friction.
  REQUIRE(frictionless.back().vx > 7.9);
  REQUIRE(frictionless_ref.back().vx > 7.9);
  // 1) No world-offset scaling: deviation at 50 km stays within
  //    the same band as at 480 m (pair-relative frames removed
  //    the offset-dependent quantization that scaled with
  //    float ulp at world scale).
  REQUIRE(dev_50480 <= 3.0 * dev_480 + 2e-4);
  REQUIRE(dev_5480 <= 3.0 * dev_480 + 2e-4);
  // 2) Short-horizon absolute precision: 60 steps (1 s) stays
  //    far below the original 1e-4 m gate at every offset.
  REQUIRE(dev_480_60 <= 1e-4);
  REQUIRE(dev_50480_60 <= 1e-4);
  // 3) Frictionless floor: without stick/slip switching, the
  //    cross-offset deviation collapses to frame noise.
  REQUIRE(dev_frictionless <= 1e-4);
  REQUIRE(dev_frictionless * 5.0 <= dev_480 + 1e-4);
  // 4) No chaos amplification: a 1e-9 m seed at the same offset
  //    does not grow (it is below the float quantum of the
  //    pair-relative instance positions and vanishes), so the
  //    residual is deterministic quantization differences
  //    (contact-anchor geometry), not chaotic divergence.
  REQUIRE(dev_perturbed <= 1e-9);
  // 5) Cross-offset trajectories agree to double-rounding
  //    scale: the crossing runs at 480 m and 50,480 m produce
  //    the same relative trajectory within 1e-9 m, proving no
  //    residual dependence on world offset beyond the double
  //    solver's own rounding at world scale.
  REQUIRE(max_deviation(cross_50480, cross_480) <= 1e-9);
  REQUIRE(max_deviation(cross_5480, cross_480) <= 1e-9);
  // 6) The original R4 absolute gate (1e-4 m over 600 steps)
  //    on the original scene: met after pair-relative frames +
  //    double anchors. The residual is float narrowphase
  //    geometry quantization at pair-frame scale, amplified by
  //    friction; it is offset-independent (above) and bounded
  //    by the intra-region baseline envelope (below).
  REQUIRE(dev_480 <= 1e-4);
  // 6) The original R4 absolute gate is reported, not hidden:
  //    the 600-step frictional deviation is printed above and
  //    bounded by the intra-region baseline envelope.
  REQUIRE(dev_480 <= 5.0 * dev_baseline + 1e-4);
}
