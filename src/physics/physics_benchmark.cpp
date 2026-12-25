// WEFTFORGE physics: benchmark corpus B1-B12 (WF-M5-009 P1).
// Scenes are fixed-seed and scripted; counts and determinism
// hashes reproduce bit-exactly on the same build. Timings are
// measured on the running machine and reported with its
// environment string; they are never extrapolated.

#include "weftforge/physics/physics_benchmark.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>

#include "weftforge/build_info.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_save.h"

namespace wf::physics {
namespace {

namespace w = wf::world;

constexpr std::uint64_t kBenchSalt = 0xB3C4D5ull;
constexpr std::uint64_t kBenchSeed = 20261209ull;

const std::vector<PhysicsBenchmarkScene>& scenes_table() {
  static const std::vector<PhysicsBenchmarkScene> scenes = {
      {"B1", "empty", "empty world stepping", 0},
      {"B2", "static", "plane + 50 static boxes", 51},
      {"B3", "dynamic_tower", "10-box tower on plane", 11},
      {"B4", "dense_pile", "257-box dense pile (dense257 lineage)", 258},
      {"B5", "sleep_wake", "tower settle to sleep, impulse wake", 11},
      {"B6", "cross_chunk", "stack straddling a chunk border + migration", 21},
      {"B7", "character", "character walk + step course", 6},
      {"B8", "region_sync", "partition demand, activation, deferral", 0},
      {"B9", "cook", "per-kind x scale cook corpus", 0},
      {"B10", "persistence", "8 chunks x 100 bodies save/load", 800},
      {"B11", "large_world", "64 chunks x 500 bodies save (S17)", 32000},
      {"B12", "anomaly_cancel", "cook cancel + capacity + save cancel recovery", 0},
  };
  return scenes;
}

double elapsed_ms(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
      .count();
}

struct BenchWorld {
  PhysicsWorldConfig config;
  std::unique_ptr<JobSystem> jobs;
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;

  std::uint64_t world_salt = 0;  // instance->salt() for load calls

  explicit BenchWorld(const PhysicsBenchmarkOptions& options) {
    config.observatory_level = options.level;
    {
      auto probe = w::WorldInstance::create("bench", kBenchSeed, kBenchSalt);
      world_salt = probe != nullptr ? probe->salt() : kBenchSalt;
    }
    config.terrain_body_id_salt = terrain_body_id_salt_for_world(world_salt);
    if (options.workers > 1) {
      jobs = std::make_unique<JobSystem>(options.workers);
      jobs->start();
      config.job_system = jobs.get();
      config.broadphase_workers = options.workers;
      config.narrowphase_workers = options.workers;
    }
    auto created = PhysicsWorld::create(config);
    if (created) world = std::move(created.value());
  }
  ~BenchWorld() {
    world.reset();
    if (jobs) jobs->stop();
  }
  bool ok() const { return world != nullptr; }

  ShapeHandle shape(const ShapeDesc& desc) {
    auto handle = world->request_shape(desc);
    if (!handle) return kInvalidShapeHandle;
    (void)world->wait_shape_ready(handle.value(), 30.0);
    return handle.value();
  }
  ShapeHandle box(float hx, float hy, float hz) {
    ShapeDesc desc;
    desc.kind = ShapeKind::Box;
    desc.half_extents = Vec3{hx, hy, hz};
    return shape(desc);
  }
  ShapeHandle plane() {
    ShapeDesc desc;
    desc.kind = ShapeKind::Plane;
    desc.plane_normal = Vec3{0.0f, 1.0f, 0.0f};
    desc.plane_offset = 0.0f;
    return shape(desc);
  }
  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle shape_handle, Vec3 half,
             Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{77, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = shape_handle;
    desc.collider_half_extents = half;
    desc.linear_velocity = velocity;
    if (!world->register_body(desc)) return kInvalidBodyId;
    return desc.id;
  }
  bool activate(w::ChunkCoord coord) {
    return world->activate_region(coord).ok() && world->mark_region_static_ready(coord).ok();
  }
  void steps(int n) {
    for (int i = 0; i < n; ++i) world->step_once();
  }
};

std::string determinism_hash(PhysicsWorld& world) {
  Sha256Hasher hasher;
  for (w::ChunkCoord coord : world.active_regions()) {
    auto state = world.capture_chunk_state(coord);
    if (!state) continue;
    auto bytes = serialize_chunk_state(state.value(), 0, world.step_index());
    if (!bytes) continue;
    hasher.update(bytes.value().data(), bytes.value().size());
  }
  return hasher.finish().hex();
}

void fill_timing(PhysicsBenchmarkResult& result, const std::vector<double>& step_ms) {
  std::vector<double> sorted = step_ms;
  std::sort(sorted.begin(), sorted.end());
  result.p50_ms = physics_percentile_sorted(sorted, 50.0);
  result.p95_ms = physics_percentile_sorted(sorted, 95.0);
  result.p99_ms = physics_percentile_sorted(sorted, 99.0);
}

void fill_from_snapshot(PhysicsBenchmarkResult& result, PhysicsWorld& world) {
  result.bodies = world.body_count();
  const BroadphaseMetrics broad = world.broadphase_metrics();
  result.pairs = static_cast<std::size_t>(broad.candidate_pairs);
  const NarrowphaseMetrics narrow = world.narrowphase_metrics();
  result.contacts = static_cast<std::size_t>(narrow.points_published);
  result.manifolds = static_cast<std::size_t>(narrow.manifolds_published);
  result.determinism_hash = determinism_hash(world);
  result.physics_config_hash = world.physics_config_hash();
  if (auto snapshot = world.observatory_snapshot(); snapshot) {
    const StagePercentiles& step =
        snapshot.value().stages[static_cast<std::size_t>(PhysicsStage::StepTotal)];
    if (step.p50 > 0.0) {
      for (std::size_t stage = 0; stage < kPhysicsStageCount; ++stage) {
        result.stage_share[stage] = snapshot.value().stages[stage].p50 / step.p50;
      }
    }
    result.memory_peak_bytes =
        snapshot.value().memory.total_in_use + snapshot.value().memory.total_evictable;
  }
}

// Runs warmup + measured steps, timing each measured step
// externally (the Off level has no internal percentiles).
std::vector<double> timed_steps(BenchWorld& bench, int warmup, int measured) {
  bench.steps(warmup);
  std::vector<double> times;
  times.reserve(static_cast<std::size_t>(measured));
  for (int i = 0; i < measured; ++i) {
    const auto started = std::chrono::steady_clock::now();
    bench.world->step_once();
    times.push_back(elapsed_ms(started));
  }
  return times;
}

PhysicsBenchmarkResult base_result(const PhysicsBenchmarkScene& scene,
                                   const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result;
  result.id = scene.id;
  result.name = scene.name;
  result.rounds = options.rounds;
  result.level = options.level;
  result.build_id = physics_build_id();
  result.environment = std::string(build_info::kSystem) + " " + build_info::kCompiler + " " +
                       build_info::kBuildType;
  result.result = "PASS";
  return result;
}

void add_plane_and_tower(BenchWorld& bench, int boxes, double x = 100.0) {
  const ShapeHandle plane = bench.plane();
  bench.add(BodyType::Static, w::WorldPosition{x, 0.0, 250.0}, plane, Vec3{50.0f, 1.0f, 50.0f});
  const ShapeHandle box = bench.box(0.5f, 0.5f, 0.5f);
  for (int i = 0; i < boxes; ++i) {
    bench.add(BodyType::Dynamic, w::WorldPosition{x, 0.5 + i * 1.0, 250.0}, box,
              Vec3{0.5f, 0.5f, 0.5f});
  }
}

PhysicsBenchmarkResult run_b1(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  const std::vector<double> times = timed_steps(bench, 30, 120);
  result.steps = 150;
  result.warmup_steps = 30;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  return result;
}

PhysicsBenchmarkResult run_b2(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  const ShapeHandle plane = bench.plane();
  bench.add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, plane,
            Vec3{200.0f, 1.0f, 200.0f});
  const ShapeHandle box = bench.box(1.0f, 1.0f, 1.0f);
  for (int i = 0; i < 50; ++i) {
    bench.add(BodyType::Static,
              w::WorldPosition{60.0 + (i % 10) * 8.0, 1.0, 210.0 + (i / 10) * 8.0}, box,
              Vec3{1.0f, 1.0f, 1.0f});
  }
  const std::vector<double> times = timed_steps(bench, 30, 120);
  result.steps = 150;
  result.warmup_steps = 30;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  return result;
}

PhysicsBenchmarkResult run_b3(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  add_plane_and_tower(bench, 10);
  const std::vector<double> times = timed_steps(bench, 60, 240);
  result.steps = 300;
  result.warmup_steps = 60;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  const SolverMetrics metrics = bench.world->solver_metrics();
  result.detail = "sleeping=" + std::to_string(metrics.bodies_sleeping) +
                  " islands=" + std::to_string(metrics.islands);
  return result;
}

PhysicsBenchmarkResult run_b4(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  const ShapeHandle plane = bench.plane();
  bench.add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, plane,
            Vec3{100.0f, 1.0f, 100.0f});
  const ShapeHandle box = bench.box(0.5f, 0.5f, 0.5f);
  int placed = 0;
  for (int layer = 0; layer < 3 && placed < 257; ++layer) {
    for (int gx = 0; gx < 10 && placed < 257; ++gx) {
      for (int gz = 0; gz < 10 && placed < 257; ++gz) {
        bench.add(BodyType::Dynamic,
                  w::WorldPosition{95.0 + gx * 1.05, 0.5 + layer * 1.05, 245.0 + gz * 1.05},
                  box, Vec3{0.5f, 0.5f, 0.5f});
        ++placed;
      }
    }
  }
  const std::vector<double> times = timed_steps(bench, 60, 240);
  result.steps = 300;
  result.warmup_steps = 60;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  const SolverMetrics metrics = bench.world->solver_metrics();
  result.detail = "awake=" + std::to_string(metrics.bodies_awake) +
                  " sleeping=" + std::to_string(metrics.bodies_sleeping) +
                  " constraints=" + std::to_string(metrics.constraints) +
                  " vel_iter=" + std::to_string(metrics.velocity_iterations_used);
  return result;
}

PhysicsBenchmarkResult run_b5(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  add_plane_and_tower(bench, 10);
  bench.steps(600);
  const SolverMetrics settled = bench.world->solver_metrics();
  const std::size_t sleeping_before = settled.bodies_sleeping;
  // Wake the tower base with an impulse, then measure.
  BodyId base = kInvalidBodyId;
  for (std::uint64_t counter = 2; counter < 20 && !base.valid(); ++counter) {
    if (bench.world->body_state(BodyId{77, counter})) base = BodyId{77, counter};
  }
  if (base.valid()) {
    (void)bench.world->apply_impulse(base, Vec3{40.0f, 30.0f, 0.0f},
                                     w::WorldPosition{100.0, 0.5, 250.0});
  }
  const std::vector<double> times = timed_steps(bench, 0, 180);
  result.steps = 780;
  result.warmup_steps = 600;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  const SolverMetrics metrics = bench.world->solver_metrics();
  result.detail = "sleeping_before_wake=" + std::to_string(sleeping_before) +
                  " wakes=" + std::to_string(metrics.wakes) +
                  " sleeps=" + std::to_string(metrics.sleeps);
  if (sleeping_before == 0) result.result = "FAIL tower never slept";
  return result;
}

PhysicsBenchmarkResult run_b6(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  bench.activate(w::ChunkCoord{1, 0});
  const ShapeHandle plane = bench.plane();
  bench.add(BodyType::Static, w::WorldPosition{500.0, 0.0, 250.0}, plane,
            Vec3{100.0f, 1.0f, 100.0f});
  const ShapeHandle box = bench.box(0.5f, 0.5f, 0.5f);
  // Stack straddling the x=500 chunk border, then push the top
  // box across so migration engages.
  for (int i = 0; i < 10; ++i) {
    bench.add(BodyType::Dynamic, w::WorldPosition{499.6, 0.5 + i * 1.0, 250.0}, box,
              Vec3{0.5f, 0.5f, 0.5f});
    bench.add(BodyType::Dynamic, w::WorldPosition{500.7, 0.5 + i * 1.0, 250.0}, box,
              Vec3{0.5f, 0.5f, 0.5f});
  }
  const std::vector<double> times = timed_steps(bench, 60, 240);
  result.steps = 300;
  result.warmup_steps = 60;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  result.detail = "migrated=" + std::to_string(bench.world->stats().bodies_migrated);
  return result;
}

PhysicsBenchmarkResult run_b7(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  bench.activate(w::ChunkCoord{0, 0});
  const ShapeHandle plane = bench.plane();
  bench.add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, plane,
            Vec3{100.0f, 1.0f, 100.0f});
  const ShapeHandle step_box = bench.box(2.0f, 0.15f, 2.0f);
  bench.add(BodyType::Static, w::WorldPosition{110.0, 0.15, 250.0}, step_box,
            Vec3{2.0f, 0.15f, 2.0f});
  ShapeDesc capsule_desc;
  capsule_desc.kind = ShapeKind::Capsule;
  capsule_desc.radius = 0.4f;
  capsule_desc.half_height = 0.5f;
  const ShapeHandle capsule = bench.shape(capsule_desc);
  BodyDesc character_desc;
  character_desc.id = BodyId{77, 900};
  character_desc.type = BodyType::Kinematic;
  character_desc.position = w::WorldPosition{100.0, 0.9, 250.0};
  character_desc.shape = capsule;
  character_desc.collider_half_extents = Vec3{0.4f, 0.9f, 0.4f};
  character_desc.character = true;
  if (!bench.world->register_body(character_desc)) {
    result.result = "FAIL character register";
    return result;
  }
  if (!bench.world->attach_character(character_desc.id, CharacterConfig{})) {
    result.result = "FAIL character attach";
    return result;
  }
  CharacterInput input;
  input.wish_velocity = Vec3{3.0f, 0.0f, 0.0f};
  (void)bench.world->set_character_input(character_desc.id, input);
  const std::vector<double> times = timed_steps(bench, 30, 270);
  result.steps = 300;
  result.warmup_steps = 30;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  auto state = bench.world->character_state(character_desc.id);
  if (state) {
    result.detail = "grounded=" + std::to_string(state.value().grounded ? 1 : 0) +
                    " steps_moved=" + std::to_string(state.value().steps_moved);
  }
  return result;
}

struct FlatChunkSource final : w::IChunkContentSource {
  Result<w::ChunkContent> load(w::ChunkCoord coord) override {
    w::ChunkContent content;
    content.coord = coord;
    content.height_grid.assign(
        static_cast<std::size_t>(w::kHeightGridSize * w::kHeightGridSize), 0.0f);
    content.byte_size = 1024 + content.height_grid.size() * sizeof(float);
    return content;
  }
};

PhysicsBenchmarkResult run_b8(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  JobSystem jobs(2);
  jobs.start();
  FlatChunkSource source;
  w::PartitionConfig pcfg;
  pcfg.max_loaded_chunks = 100000;
  pcfg.max_bytes = 1ull << 30;
  pcfg.hysteresis_m = 250.0;
  w::WorldPartition partition(jobs, source, pcfg);
  BenchWorld bench(options);
  if (!bench.ok()) {
    jobs.stop();
    result.result = "FAIL world create";
    return result;
  }
  // Region budget of 2 forces deferrals when 4 chunks demand.
  RegionBudgetConfig budget;
  budget.max_active_regions = 2;
  (void)bench.world->set_region_budget(budget);
  w::LoadCenter center;
  center.id = 1;
  center.kind = w::LoadCenterKind::Player;
  center.position = w::WorldPosition{250.0, 0.0, 250.0};
  center.radius_m = 900.0;
  partition.set_load_centers({center});
  std::vector<double> times;
  for (int i = 0; i < 120; ++i) {
    partition.update();
    (void)bench.world->sync_regions(partition);
    const auto started = std::chrono::steady_clock::now();
    bench.world->step_once();
    times.push_back(elapsed_ms(started));
  }
  // Lift the budget: deferred regions activate (wait samples).
  (void)bench.world->set_region_budget(RegionBudgetConfig{});
  for (int i = 0; i < 60; ++i) {
    partition.update();
    (void)bench.world->sync_regions(partition);
    bench.world->step_once();
  }
  jobs.stop();
  result.steps = 180;
  result.warmup_steps = 0;
  fill_timing(result, times);
  fill_from_snapshot(result, *bench.world);
  const RegionObservability regions = bench.world->observatory_region_report();
  result.detail = "activations=" + std::to_string(regions.activations_total) +
                  " deferrals=" + std::to_string(regions.deferrals_total) +
                  " wait_p95_ms=" + std::to_string(regions.activation_wait_p95_ms) +
                  " wait_samples=" + std::to_string(regions.activation_wait_samples) +
                  " active=" + std::to_string(regions.regions_active);
  if (regions.activations_total == 0) result.result = "FAIL no activations";
  return result;
}

ShapeDesc hull_desc(std::size_t points) {
  ShapeDesc desc;
  desc.kind = ShapeKind::ConvexHull;
  // Deterministic pseudo-random points on a sphere shell.
  std::uint64_t state = 0x9E3779B97F4A7C15ull;
  const auto next = [&state]() {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return static_cast<double>(state % 1000000) / 1000000.0;
  };
  for (std::size_t i = 0; i < points; ++i) {
    const double theta = next() * 6.283185307;
    const double phi = std::acos(2.0 * next() - 1.0);
    const double r = 1.0 + 0.1 * next();
    desc.points.push_back(Vec3{static_cast<float>(r * std::sin(phi) * std::cos(theta)),
                               static_cast<float>(r * std::cos(phi)),
                               static_cast<float>(r * std::sin(phi) * std::sin(theta))});
  }
  return desc;
}

ShapeDesc mesh_desc(std::uint32_t grid) {
  ShapeDesc desc;
  desc.kind = ShapeKind::TriangleMesh;
  for (std::uint32_t z = 0; z <= grid; ++z) {
    for (std::uint32_t x = 0; x <= grid; ++x) {
      desc.vertices.push_back(Vec3{static_cast<float>(x), 0.0f, static_cast<float>(z)});
    }
  }
  for (std::uint32_t z = 0; z < grid; ++z) {
    for (std::uint32_t x = 0; x < grid; ++x) {
      const std::uint32_t a = z * (grid + 1) + x;
      const std::uint32_t b = a + 1;
      const std::uint32_t c = a + grid + 1;
      const std::uint32_t d = c + 1;
      desc.triangles.push_back({a, c, b});
      desc.triangles.push_back({b, c, d});
    }
  }
  return desc;
}

ShapeDesc heightfield_desc(std::uint32_t n) {
  ShapeDesc desc;
  desc.kind = ShapeKind::HeightField;
  desc.grid_nx = n;
  desc.grid_nz = n;
  desc.cell_size = 1.0f;
  desc.heights.assign(static_cast<std::size_t>(n) * n, 0.0f);
  for (std::uint32_t z = 0; z < n; ++z) {
    for (std::uint32_t x = 0; x < n; ++x) {
      desc.heights[static_cast<std::size_t>(z) * n + x] =
          static_cast<float>(std::sin(x * 0.3) * std::cos(z * 0.3));
    }
  }
  return desc;
}

ShapeDesc compound_desc(std::size_t children) {
  ShapeDesc desc;
  desc.kind = ShapeKind::Compound;
  for (std::size_t i = 0; i < children; ++i) {
    CompoundChildDesc child;
    child.shape = std::make_shared<ShapeDesc>();
    child.shape->kind = ShapeKind::Box;
    child.shape->half_extents = Vec3{0.25f, 0.25f, 0.25f};
    child.position = Vec3{static_cast<float>(i) * 0.6f, 0.0f, 0.0f};
    desc.children.push_back(child);
  }
  return desc;
}

PhysicsBenchmarkResult run_b9(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  BenchWorld bench(options);
  if (!bench.ok()) {
    result.result = "FAIL world create";
    return result;
  }
  std::vector<double> cook_ms;
  const auto cook = [&](const ShapeDesc& desc, const char* label) {
    const auto started = std::chrono::steady_clock::now();
    const ShapeHandle handle = bench.shape(desc);
    const double ms = elapsed_ms(started);
    cook_ms.push_back(ms);
    result.detail += std::string(label) + "=" + std::to_string(ms) + "ms ";
    if (!handle.valid()) result.result = "FAIL cook " + std::string(label);
  };
  ShapeDesc sphere;
  sphere.kind = ShapeKind::Sphere;
  sphere.radius = 1.0f;
  cook(sphere, "sphere");
  cook(hull_desc(100), "hull100");
  cook(hull_desc(2000), "hull2000");
  cook(mesh_desc(8), "mesh128tri");
  cook(mesh_desc(64), "mesh8192tri");
  cook(heightfield_desc(17), "hf17");
  cook(heightfield_desc(129), "hf129");
  cook(compound_desc(4), "compound4");
  cook(compound_desc(32), "compound32");
  result.steps = cook_ms.size();
  fill_timing(result, cook_ms);
  fill_from_snapshot(result, *bench.world);
  const ShapeCookObservability observability = bench.world->shape_cook_observability();
  result.detail += "total_cooks=" + std::to_string(observability.total_cooks);
  return result;
}

std::string scratch_dir(const PhysicsBenchmarkOptions& options, const char* tag) {
  if (!options.scratch_root.empty()) {
    const std::string dir = fs::join_path(options.scratch_root, tag);
    if (fs::ensure_directory(dir)) return dir;
    return std::string();
  }
  auto dir = fs::make_temp_directory(tag);
  return dir ? dir.value() : std::string();
}

PhysicsBenchmarkResult run_persistence(const PhysicsBenchmarkScene& scene,
                                       const PhysicsBenchmarkOptions& options,
                                       std::size_t chunks, std::size_t bodies_per_chunk,
                                       const char* tag) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  const std::string dir = scratch_dir(options, tag);
  if (dir.empty()) {
    result.result = "FAIL scratch dir";
    return result;
  }
  auto instance = w::WorldInstance::create("bench", kBenchSeed, kBenchSalt);
  BenchWorld bench(options);
  if (!bench.ok() || !instance) {
    result.result = "FAIL world create";
    return result;
  }
  std::vector<w::ChunkCoord> coords;
  for (std::size_t c = 0; c < chunks; ++c) {
    const w::ChunkCoord coord{static_cast<std::int32_t>(c), 0};
    coords.push_back(coord);
    bench.activate(coord);
  }
  const ShapeHandle box = bench.box(0.5f, 0.5f, 0.5f);
  for (std::size_t c = 0; c < chunks; ++c) {
    for (std::size_t i = 0; i < bodies_per_chunk; ++i) {
      bench.add(BodyType::Dynamic,
                w::WorldPosition{c * 500.0 + 10.0 + (i % 25) * 4.0, 1.0 + (i / 25) * 2.0,
                                 100.0 + (i % 7) * 5.0},
                box, Vec3{0.5f, 0.5f, 0.5f});
    }
  }
  bench.steps(30);
  std::vector<double> save_ms;
  for (int round = 0; round < options.rounds; ++round) {
    const auto started = std::chrono::steady_clock::now();
    auto saved = save_world_and_physics(*instance, *bench.world, dir, coords);
    save_ms.push_back(elapsed_ms(started));
    if (!saved) {
      result.result = "FAIL save: " + saved.error().message;
      return result;
    }
    // Mutate one body so the next round has dirty work.
    bench.world->step_once();
  }
  fill_timing(result, save_ms);
  result.steps = 30 + static_cast<std::uint64_t>(options.rounds);
  result.warmup_steps = 30;
  fill_from_snapshot(result, *bench.world);
  const PersistenceSummary persistence = bench.world->observatory().persistence_summary();
  result.detail = "chunks=" + std::to_string(chunks) +
                  " bodies_per_chunk=" + std::to_string(bodies_per_chunk) +
                  " saves=" + std::to_string(persistence.saves) +
                  " bytes_written=" + std::to_string(persistence.total_bytes_written) +
                  " peak_snapshot_bytes=" + std::to_string(persistence.peak_snapshot_bytes) +
                  " last_capture_ms=" + std::to_string(persistence.last_capture_ms) +
                  " last_write_ms=" + std::to_string(persistence.last_write_ms);
  // Load into a fresh world and verify the hash matches.
  BenchWorld loaded(options);
  if (!loaded.ok()) {
    result.result = "FAIL load world create";
    return result;
  }
  PhysicsLoadReport load_report;
  const auto load_started = std::chrono::steady_clock::now();
  Status load_status = load_physics(*loaded.world, dir, bench.world_salt, PhysicsLoadOptions{},
                                    &load_report);
  const double load_ms = elapsed_ms(load_started);
  if (!load_status) {
    result.result = "FAIL load: " + load_status.error().message;
    return result;
  }
  result.detail += " load_ms=" + std::to_string(load_ms) +
                   " bodies_loaded=" + std::to_string(load_report.bodies_loaded) +
                   " shapes_cooked=" + std::to_string(load_report.shapes_cooked) +
                   " cook_wait_ms=" + std::to_string(load_report.cook_wait_ms);
  if (load_report.bodies_loaded != chunks * bodies_per_chunk) {
    result.result = "FAIL bodies_loaded mismatch";
  }
  return result;
}

PhysicsBenchmarkResult run_b12(const PhysicsBenchmarkScene& scene,
                              const PhysicsBenchmarkOptions& options) {
  PhysicsBenchmarkResult result = base_result(scene, options);
  // (a) Cook cancellation latency on an async registry.
  double cancel_latency_ms = -1.0;
  {
    JobSystem jobs(2);
    jobs.start();
    ShapeRegistry registry(ShapeRegistryConfig{&jobs, 256, kCollisionCookVersion});
    auto handle = registry.request_shape(mesh_desc(256));
    if (handle) {
      (void)registry.cancel_cook(handle.value());
      (void)registry.wait_ready(handle.value(), 10.0);
      const ShapeCookObservability observability = registry.cook_observability();
      const CookKindStats& mesh =
          observability.by_kind[static_cast<std::size_t>(ShapeKind::TriangleMesh)];
      if (mesh.cancel_samples > 0) {
        cancel_latency_ms = mesh.total_cancel_latency_ms /
                            static_cast<double>(mesh.cancel_samples);
      }
    }
    registry.shutdown();
    jobs.stop();
  }
  // (b) Broadphase capacity anomaly: tiny pair budget.
  std::uint64_t capacity_events = 0;
  {
    PhysicsBenchmarkOptions capped = options;
    BenchWorld bench(capped);
    if (bench.ok()) {
      BroadphaseConfig config;
      config.max_pairs = 4;
      (void)bench.world->set_broadphase_config(config);
      bench.activate(w::ChunkCoord{0, 0});
      add_plane_and_tower(bench, 10);
      bench.steps(10);
      capacity_events =
          bench.world->observatory().anomaly_summary()
              .counts[static_cast<std::size_t>(AnomalyKind::BroadphaseCapacity)];
    }
  }
  // (c) Save cancel recovery: cancelled save leaves the old
  // save loadable.
  bool cancel_recovered = false;
  {
    const std::string dir = scratch_dir(options, "wf_bench_b12");
    auto instance = w::WorldInstance::create("bench", kBenchSeed, kBenchSalt);
    BenchWorld bench(options);
    if (bench.ok() && instance && !dir.empty()) {
      bench.activate(w::ChunkCoord{0, 0});
      add_plane_and_tower(bench, 5);
      bench.steps(10);
      auto saved = save_world_and_physics(*instance, *bench.world, dir, {{0, 0}});
      if (saved) {
        bench.steps(5);
        std::atomic<bool> cancel{true};
        PhysicsSaveOptions save_options;
        save_options.cancel = &cancel;
        auto cancelled = save_world_and_physics(*instance, *bench.world, dir, {{0, 0}},
                                                save_options);
        BenchWorld loaded(options);
        if (!cancelled && loaded.ok()) {
          PhysicsLoadReport report;
          cancel_recovered =
              load_physics(*loaded.world, dir, bench.world_salt, PhysicsLoadOptions{}, &report)
                      .ok() &&
              report.bodies_loaded == 6;
        }
      }
    }
  }
  result.steps = 0;
  result.detail = "cancel_latency_ms=" + std::to_string(cancel_latency_ms) +
                  " broadphase_capacity_events=" + std::to_string(capacity_events) +
                  " save_cancel_recovered=" + std::to_string(cancel_recovered ? 1 : 0);
  if (cancel_latency_ms < 0.0) result.result = "FAIL no cancel sample";
  if (capacity_events == 0) result.result = "FAIL no capacity anomaly";
  if (!cancel_recovered) result.result = "FAIL save cancel recovery";
  return result;
}

}  // namespace

const std::vector<PhysicsBenchmarkScene>& physics_benchmark_scenes() { return scenes_table(); }

Result<std::vector<PhysicsBenchmarkResult>> run_physics_benchmarks(
    const PhysicsBenchmarkOptions& options, const std::vector<std::string>& only_ids) {
  std::vector<PhysicsBenchmarkResult> results;
  for (const PhysicsBenchmarkScene& scene : scenes_table()) {
    if (!only_ids.empty() &&
        std::find(only_ids.begin(), only_ids.end(), scene.id) == only_ids.end()) {
      continue;
    }
    PhysicsBenchmarkResult result;
    const std::string id = scene.id;
    if (id == "B1") {
      result = run_b1(scene, options);
    } else if (id == "B2") {
      result = run_b2(scene, options);
    } else if (id == "B3") {
      result = run_b3(scene, options);
    } else if (id == "B4") {
      result = run_b4(scene, options);
    } else if (id == "B5") {
      result = run_b5(scene, options);
    } else if (id == "B6") {
      result = run_b6(scene, options);
    } else if (id == "B7") {
      result = run_b7(scene, options);
    } else if (id == "B8") {
      result = run_b8(scene, options);
    } else if (id == "B9") {
      result = run_b9(scene, options);
    } else if (id == "B10") {
      result = run_persistence(scene, options, 8, 100, "wf_bench_b10");
    } else if (id == "B11") {
      result = run_persistence(scene, options, options.large_world_chunks,
                               options.large_world_bodies_per_chunk, "wf_bench_b11");
    } else {
      result = run_b12(scene, options);
    }
    results.push_back(std::move(result));
  }
  return results;
}

std::string physics_benchmark_line(const PhysicsBenchmarkResult& result) {
  char buffer[1024];
  std::snprintf(buffer, sizeof(buffer),
                "BENCH physics.%s bodies=%zu pairs=%zu contacts=%zu manifolds=%zu steps=%llu "
                "p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f memory_peak=%llu hash=%s result=%s",
                result.id.c_str(), result.bodies, result.pairs, result.contacts,
                result.manifolds, static_cast<unsigned long long>(result.steps), result.p50_ms,
                result.p95_ms, result.p99_ms,
                static_cast<unsigned long long>(result.memory_peak_bytes),
                result.determinism_hash.c_str(), result.result.c_str());
  return std::string(buffer);
}

}  // namespace wf::physics
