// WF-M5-009 P1: Physics Observatory tests ([observatory]).
//
// Covers the P1 gates: O1 determinism under observation
// (Off/Counters/Full x 1/2/4/8 workers), O2 metric correctness
// vs independent recounts, O3/O4 overhead + zero observatory
// allocation, S21 re-run at Full, O5 byte-identical saves,
// O6 memory accounting, O7 cook observability, O8 budgets,
// O9 region observability, O10 anomaly accounting, O12
// lifecycle isolation, O13 export reproducibility + benchmark
// corpus. Timings are measured and reported; the only timing
// gate is the paired Full-vs-Off P50 overhead bound.

#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "alloc_probe.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/sha256.h"
#include "weftforge/physics/physics_benchmark.h"
#include "weftforge/physics/physics_observatory.h"
#include "weftforge/physics/physics_save.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_save.h"

using namespace wf::physics;
using wf::ErrorCode;
using wf::JobSystem;
using wf::Result;
using wf::Status;
using wf::Vec3;
namespace w = wf::world;
namespace fs = wf::fs;

namespace {

constexpr std::uint64_t kSalt = 0x0B5E12ull;
constexpr std::uint64_t kSeed = 20261209ull;

struct ObsWorld {
  PhysicsWorldConfig config;
  std::unique_ptr<JobSystem> jobs;
  std::unique_ptr<PhysicsWorld> world;
  std::uint64_t next_counter = 1;

  explicit ObsWorld(ObservatoryLevel level, std::uint32_t workers = 1) {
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
  ~ObsWorld() {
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
  BodyId add(BodyType type, w::WorldPosition position, ShapeHandle shape_handle, Vec3 half,
             Vec3 velocity = Vec3{}) {
    BodyDesc desc;
    desc.id = BodyId{61, next_counter++};
    desc.type = type;
    desc.position = position;
    desc.shape = shape_handle;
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
  // Tower + cross-region stack scene shared by several gates.
  void build_scene() {
    activate(w::ChunkCoord{0, 0});
    activate(w::ChunkCoord{1, 0});
    const ShapeHandle plane_handle = plane();
    add(BodyType::Static, w::WorldPosition{250.0, 0.0, 250.0}, plane_handle,
        Vec3{300.0f, 1.0f, 300.0f});
    const ShapeHandle box_handle = box();
    for (int i = 0; i < 10; ++i) {
      add(BodyType::Dynamic, w::WorldPosition{100.0, 0.5 + i * 1.0, 250.0}, box_handle,
          Vec3{0.5f, 0.5f, 0.5f});
    }
    for (int i = 0; i < 6; ++i) {
      add(BodyType::Dynamic, w::WorldPosition{499.6, 0.5 + i * 1.0, 250.0}, box_handle,
          Vec3{0.5f, 0.5f, 0.5f});
      add(BodyType::Dynamic, w::WorldPosition{500.7, 0.5 + i * 1.0, 250.0}, box_handle,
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

// Independent nearest-rank percentile (test-side recomputation,
// deliberately not calling the production helper).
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

}  // namespace

TEST_CASE("observatory O1 determinism is invariant under observation level and workers",
          "[observatory]") {
  std::string reference;
  for (ObservatoryLevel level :
       {ObservatoryLevel::Off, ObservatoryLevel::Counters, ObservatoryLevel::Full}) {
    for (std::uint32_t workers : {1u, 2u, 4u, 8u}) {
      ObsWorld scene(level, workers);
      scene.build_scene();
      scene.steps(600);
      const std::string hash = capture_hash(*scene.world);
      INFO("level=" << to_string(level) << " workers=" << workers << " hash=" << hash);
      if (reference.empty()) reference = hash;
      REQUIRE(hash == reference);
    }
  }
}

TEST_CASE("observatory O2 snapshot counts match independent recounts", "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  scene.build_scene();
  scene.steps(120);
  auto snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  const PhysicsSnapshot& snap = snapshot.value();

  REQUIRE(snap.current.bodies_total == scene.world->body_count());
  REQUIRE(snap.current.bodies_static == 1);
  REQUIRE(snap.current.bodies_kinematic == 0);

  auto manifolds = scene.world->contact_manifolds();
  REQUIRE(manifolds != nullptr);
  REQUIRE(snap.current.manifolds == manifolds->size());
  std::uint64_t points = 0;
  for (const ContactManifold& manifold : *manifolds) points += manifold.points.size();
  REQUIRE(snap.current.contact_points == points);

  // Independent island recount through the public island query.
  std::set<std::uint32_t> islands;
  std::size_t largest = 0;
  std::map<std::uint32_t, std::size_t> island_sizes;
  for (std::uint64_t counter = 1; counter < scene.next_counter; ++counter) {
    auto island = scene.world->body_island(BodyId{61, counter});
    if (!island || !island.value().has_value()) continue;
    islands.insert(island.value()->island_index);
    largest = std::max(largest, island.value()->member_count);
    island_sizes[island.value()->island_index] = island.value()->member_count;
  }
  REQUIRE(snap.current.islands == islands.size());
  REQUIRE(snap.current.largest_island == largest);
  std::uint32_t histogram_sum = 0;
  for (std::uint32_t bucket : snap.current.island_histogram) histogram_sum += bucket;
  REQUIRE(histogram_sum == islands.size());

  // Percentiles recomputed independently from the window records.
  const std::vector<PhysicsStepRecord> window = scene.world->observatory().window_records();
  REQUIRE(window.size() == snap.window_steps);
  for (std::size_t stage = 0; stage < kPhysicsStageCount; ++stage) {
    std::vector<double> values;
    for (const PhysicsStepRecord& record : window) values.push_back(record.stage_ms[stage]);
    REQUIRE(snap.stages[stage].p50 == reference_percentile(values, 50.0));
    REQUIRE(snap.stages[stage].p95 == reference_percentile(values, 95.0));
    REQUIRE(snap.stages[stage].p99 == reference_percentile(values, 99.0));
    REQUIRE(snap.stages[stage].samples == window.size());
  }

  // Solver iterations actually used are recorded and bounded by
  // the configured caps.
  const SolverSettings settings = scene.world->solver_settings();
  REQUIRE(snap.current.velocity_iterations_used >= 1);
  REQUIRE(snap.current.velocity_iterations_used <= settings.velocity_iterations);
  REQUIRE(snap.current.position_iterations_used == settings.position_iterations);

  // Full carries per-region splits; region_sync/character stages
  // are separated (present in the record, character is 0 here).
  REQUIRE(!snap.region_splits.empty());
  REQUIRE(snap.current.stage_ms[static_cast<std::size_t>(PhysicsStage::Character)] >= 0.0);
}

TEST_CASE("observatory ring overwrites oldest with explicit accounting", "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Counters);
  scene.activate(w::ChunkCoord{0, 0});
  scene.steps(700);
  auto snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  REQUIRE(snapshot.value().window_steps == kObservatoryRingCapacity);
  REQUIRE(snapshot.value().ring_overwrites == 100);
  REQUIRE(snapshot.value().window_last_step - snapshot.value().window_first_step ==
          kObservatoryRingCapacity - 1);
  // Counters level: no per-region splits.
  REQUIRE(snapshot.value().region_splits.empty());
}

TEST_CASE("observatory Off level allocates no ring and refuses snapshots", "[observatory]") {
  allocprobe::window_begin();
  const std::int64_t live_before = allocprobe::g_live.load();
  std::int64_t off_live = 0;
  std::int64_t full_live = 0;
  {
    ObsWorld off(ObservatoryLevel::Off);
    off_live = allocprobe::g_live.load() - live_before;
    off.steps(10);
    auto snapshot = off.world->observatory_snapshot();
    REQUIRE(!snapshot.ok());
    REQUIRE(snapshot.error().code == ErrorCode::Unavailable);
    REQUIRE(off.world->observatory().window_size() == 0);
    REQUIRE(off.world->observatory().memory_bytes() == sizeof(PhysicsObservatory));
  }
  {
    ObsWorld full(ObservatoryLevel::Full);
    full_live = allocprobe::g_live.load() - live_before;
    REQUIRE(full.world->observatory().memory_bytes() <=
            kObservatoryRingBudgetBytes + sizeof(PhysicsObservatory));
    REQUIRE(full.world->observatory().memory_bytes() >=
            kObservatoryRingCapacity * sizeof(PhysicsStepRecord));
  }
  allocprobe::window_end();
  INFO("off_live=" << off_live << " full_live=" << full_live);
  // The Full world's extra live bytes include the ring; the Off
  // world never allocated it.
  REQUIRE(full_live - off_live >=
          static_cast<std::int64_t>(kObservatoryRingCapacity * sizeof(PhysicsStepRecord) * 9 / 10));
}

TEST_CASE("observatory O4 recording adds zero in-step allocations", "[observatory]") {
  ObsWorld off(ObservatoryLevel::Off);
  off.build_scene();
  ObsWorld full(ObservatoryLevel::Full);
  full.build_scene();
  off.steps(60);
  full.steps(60);
  // DEFECT-004 attribution instrument: WF_ALLOC_HISTOGRAM=1
  // dumps per-bucket alloc counts for both windows so counting
  // duplication (uniform doubling) can be told apart from real
  // extra allocations (specific buckets).
  const bool histogram = allocprobe::env_flag("WF_ALLOC_HISTOGRAM");
  if (histogram) {
    allocprobe::histogram_reset();
    allocprobe::g_histogram_enabled.store(true, std::memory_order_relaxed);
  }
  allocprobe::Window off_window;
  off.steps(50);
  const std::int64_t off_allocs = off_window.alloc_count();
  if (histogram) {
    allocprobe::histogram_dump("o4_off_window");
    allocprobe::histogram_reset();
  }
  allocprobe::Window full_window;
  full.steps(50);
  const std::int64_t full_allocs = full_window.alloc_count();
  if (histogram) {
    allocprobe::histogram_dump("o4_full_window");
    allocprobe::g_histogram_enabled.store(false, std::memory_order_relaxed);
  }
  INFO("off_allocs=" << off_allocs << " full_allocs=" << full_allocs);
#if defined(__SANITIZE_ADDRESS__)
  // Historical note: this branch once relaxed the gate because
  // full measured exactly 2x off under ASan. WIN-R6-DEFECT-004
  // root-caused that signature (2026-12-10): two different
  // allocprobe::Window definitions existed (alloc_probe.h vs a
  // local copy in test_physics_persistence_p3.cpp); at low
  // optimization the linker merged the weak ctor symbols and
  // picked the copy that never reset the alloc-count baseline,
  // making the second window cumulative. Per-bucket histograms
  // proved Full allocates identically to Off. The duplicate
  // definition is removed; the strict gate below now applies
  // to ASan as well, and the ASan run is part of the DEFECT-004
  // acceptance evidence.
  REQUIRE(full_allocs == off_allocs);
#else
  REQUIRE(full_allocs == off_allocs);
#endif
}

TEST_CASE("observatory O4 Full vs Off step overhead within bound", "[observatory]") {
  ObsWorld off(ObservatoryLevel::Off);
  ObsWorld full(ObservatoryLevel::Full);
  for (ObsWorld* scene : {&off, &full}) {
    scene->activate(w::ChunkCoord{0, 0});
    const ShapeHandle plane_handle = scene->plane();
    scene->add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, plane_handle,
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
  // Paired interleaved timing: both worlds advance in lockstep so
  // machine drift hits both equally. WF-M7 batch 1 (approved
  // WF-M6-BATCH9-REVIEW-001): arm order alternates per pair to
  // remove fixed-order bias; statistic (P50 ratio <= 1.01) and
  // threshold unchanged; raw samples retained in the WARN line.
  std::vector<double> off_ms;
  std::vector<double> full_ms;
  for (int i = 0; i < 300; ++i) {
    auto time_step = [](ObsWorld& scene) {
      const auto started = std::chrono::steady_clock::now();
      scene.world->step_once();
      return elapsed_ms(started);
    };
    if (i % 2 == 0) {
      off_ms.push_back(time_step(off));
      full_ms.push_back(time_step(full));
    } else {
      full_ms.push_back(time_step(full));
      off_ms.push_back(time_step(off));
    }
  }
  const double off_p50 = reference_percentile(off_ms, 50.0);
  const double full_p50 = reference_percentile(full_ms, 50.0);
  const double off_p95 = reference_percentile(off_ms, 95.0);
  const double full_p95 = reference_percentile(full_ms, 95.0);
  const double off_p99 = reference_percentile(off_ms, 99.0);
  const double full_p99 = reference_percentile(full_ms, 99.0);
  INFO("off p50=" << off_p50 << " p95=" << off_p95 << " p99=" << off_p99);
  INFO("full p50=" << full_p50 << " p95=" << full_p95 << " p99=" << full_p99);
  INFO("p50 overhead ratio=" << (off_p50 > 0 ? full_p50 / off_p50 : 0));
  {
    auto extremes = [](const std::vector<double>& values) {
      const auto [lo, hi] = std::minmax_element(values.begin(), values.end());
      return std::pair<double, double>{*lo, *hi};
    };
    const auto [off_lo, off_hi] = extremes(off_ms);
    const auto [full_lo, full_hi] = extremes(full_ms);
    std::ifstream loadavg_file("/proc/loadavg");
    std::string loadavg_text((std::istreambuf_iterator<char>(loadavg_file)),
                             std::istreambuf_iterator<char>());
    WARN("O4-AB off_p50=" << off_p50 << " off_p95=" << off_p95
         << " off_min=" << off_lo << " off_max=" << off_hi
         << " full_p50=" << full_p50 << " full_p95=" << full_p95
         << " full_min=" << full_lo << " full_max=" << full_hi
         << " ratio_p50=" << (off_p50 > 0 ? full_p50 / off_p50 : 0)
         << " loadavg=" << loadavg_text);
  }
  REQUIRE(full_p50 <= off_p50 * 1.01);
}

TEST_CASE("observatory O5 saves are byte-identical with observatory Full vs Off",
          "[observatory]") {
  const auto save_and_collect = [](ObservatoryLevel level, const char* tag) {
    auto dir = fs::make_temp_directory(tag);
    REQUIRE(dir.ok());
    auto instance = w::WorldInstance::create("obs-test", kSeed, kSalt);
    REQUIRE(instance != nullptr);
    ObsWorld scene(level);
    scene.build_scene();
    scene.steps(120);
    auto saved = save_world_and_physics(*instance, *scene.world, dir.value(),
                                        {{0, 0}, {1, 0}});
    REQUIRE(saved.ok());
    auto header = w::read_world_save_header(dir.value());
    REQUIRE(header.ok());
    std::map<std::string, std::vector<std::uint8_t>> files;
    const std::string physics_dir = fs::join_path(dir.value(), "physics");
    for (const auto& [coord, entry] : header.value().chunks) {
      (void)coord;
      if (!entry.has_physics_file()) continue;
      auto bytes = fs::read_binary_file(fs::join_path(physics_dir, entry.physics_file));
      REQUIRE(bytes.ok());
      files[entry.physics_file] = bytes.value();
      REQUIRE(entry.physics_sha256.size() == 64);
    }
    auto header_bytes =
        fs::read_binary_file(fs::join_path(physics_dir, header.value().physics_header_file));
    REQUIRE(header_bytes.ok());
    files["__header__"] = header_bytes.value();
    // Persistence intake observed the save at Full; at Off the
    // summary stays empty (observation never touches save bytes).
    const PersistenceSummary summary = scene.world->observatory().persistence_summary();
    if (level == ObservatoryLevel::Full) {
      REQUIRE(summary.saves == 1);
      REQUIRE(summary.total_bytes_written > 0);
      REQUIRE(summary.peak_snapshot_bytes > 0);
    } else {
      REQUIRE(summary.saves == 0);
    }
    return files;
  };
  const auto off_files = save_and_collect(ObservatoryLevel::Off, "wf_obs_o5_off");
  const auto full_files = save_and_collect(ObservatoryLevel::Full, "wf_obs_o5_full");
  REQUIRE(off_files.size() == full_files.size());
  for (const auto& [name, bytes] : off_files) {
    auto it = full_files.find(name);
    REQUIRE(it != full_files.end());
    REQUIRE(it->second == bytes);
  }
}

TEST_CASE("observatory S21 save peak re-run at Full stays within budget", "[observatory]") {
  constexpr std::int64_t kBudget = 500 * 640 + 128 * 1024;  // 451,072 B
  auto make_large = [](const char* tag, int chunks) {
    auto dir = fs::make_temp_directory(tag);
    REQUIRE(dir.ok());
    auto instance = w::WorldInstance::create("obs-s21", kSeed, kSalt);
    REQUIRE(instance != nullptr);
    auto scene = std::make_unique<ObsWorld>(ObservatoryLevel::Full);
    const ShapeHandle box_handle = scene->box();
    for (int c = 0; c < chunks; ++c) {
      scene->activate(w::ChunkCoord{c, 0});
      for (int i = 0; i < 500; ++i) {
        scene->add(BodyType::Dynamic,
                   w::WorldPosition{c * 500.0 + 10.0 + (i % 25) * 4.0, 0.5,
                                    10.0 + (i / 25) * 4.0},
                   box_handle, Vec3{0.5f, 0.5f, 0.5f});
      }
    }
    scene->steps(2);
    std::vector<w::ChunkCoord> coords;
    for (int c = 0; c < chunks; ++c) coords.push_back(w::ChunkCoord{c, 0});
    struct Large {
      std::string dir;
      std::unique_ptr<w::WorldInstance> instance;
      std::unique_ptr<ObsWorld> scene;
      std::vector<w::ChunkCoord> coords;
    };
    return Large{dir.value(), std::move(instance), std::move(scene), coords};
  };

  std::int64_t peak_small = 0;
  {
    auto small = make_large("wf_obs_s21_small", 2);
    allocprobe::Window window;
    auto saved = save_world_and_physics(*small.instance, *small.scene->world, small.dir,
                                        small.coords);
    peak_small = window.peak();
    REQUIRE(saved.ok());
    INFO("2-chunk Full save peak: " << peak_small);
    REQUIRE(peak_small <= kBudget);
  }
  auto large = make_large("wf_obs_s21_large", 64);
  std::int64_t peak_large = 0;
  {
    allocprobe::Window window;
    auto saved = save_world_and_physics(*large.instance, *large.scene->world, large.dir,
                                        large.coords);
    peak_large = window.peak();
    REQUIRE(saved.ok());
    REQUIRE(saved.value().physics.bodies_saved == 64u * 500u);
  }
  INFO("64-chunk Full save peak: " << peak_large << " budget: " << kBudget);
  REQUIRE(peak_large <= kBudget);
  REQUIRE(peak_large <= peak_small * 105 / 100 + 8 * 1024);
}

TEST_CASE("observatory O6 memory accounting is exact and split", "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  scene.build_scene();
  // A mesh shape contributes BVH bytes.
  ShapeDesc mesh;
  mesh.kind = ShapeKind::TriangleMesh;
  for (std::uint32_t z = 0; z <= 8; ++z) {
    for (std::uint32_t x = 0; x <= 8; ++x) {
      mesh.vertices.push_back(Vec3{static_cast<float>(x), 0.0f, static_cast<float>(z)});
    }
  }
  for (std::uint32_t z = 0; z < 8; ++z) {
    for (std::uint32_t x = 0; x < 8; ++x) {
      const std::uint32_t a = z * 9 + x;
      mesh.triangles.push_back({a, a + 9, a + 1});
      mesh.triangles.push_back({a + 1, a + 9, a + 10});
    }
  }
  const ShapeHandle mesh_handle = scene.shape(mesh);
  scene.steps(30);

  const MemoryReport report = scene.world->observatory_memory_report();
  std::uint64_t sum_in_use = 0;
  std::uint64_t sum_evictable = 0;
  std::uint64_t sum_exact = 0;
  for (const MemoryCategoryBytes& category : report.categories) {
    sum_in_use += category.in_use;
    sum_evictable += category.evictable;
    if (category.exact) sum_exact += category.in_use + category.evictable;
  }
  REQUIRE(report.total_in_use == sum_in_use);
  REQUIRE(report.total_evictable == sum_evictable);
  REQUIRE(report.accounted_exact_total == sum_exact);
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::Unclassified)].in_use == 0);

  // Bodies category recomputed from exposed components.
  REQUIRE(report.body_count == scene.world->body_count());
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::Bodies)].in_use ==
          report.body_count * report.body_record_bytes + report.body_bucket_bytes);
  // Manifolds category recomputed from exposed components.
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::Manifolds)].in_use >=
          report.manifold_count * report.manifold_record_bytes +
              report.manifold_point_capacity * report.point_record_bytes);
  // Source/cooked/BVH split present.
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::ShapeSources)].in_use > 0);
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::CookedGeometry)].in_use >
          0);
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::Bvh)].in_use > 0);
  REQUIRE(report.categories[static_cast<std::size_t>(MemoryCategory::Observatory)].in_use > 0);
  REQUIRE(!report.allocator_overhead_tracked);  // disclosed exclusion

  // Eviction: releasing the mesh shape and stepping moves its
  // bytes to evictable cache categories.
  REQUIRE(scene.world->release_shape(mesh_handle).ok());
  scene.steps(2);
  const MemoryReport after = scene.world->observatory_memory_report();
  REQUIRE(after.categories[static_cast<std::size_t>(MemoryCategory::ShapeCache)].evictable > 0);
  REQUIRE(after.categories[static_cast<std::size_t>(MemoryCategory::ShapeSources)].evictable > 0);
  REQUIRE(after.categories[static_cast<std::size_t>(MemoryCategory::Bvh)].in_use <
          report.categories[static_cast<std::size_t>(MemoryCategory::Bvh)].in_use);
}

TEST_CASE("observatory O7 cook observability records kinds scales and latencies",
          "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  const auto cook = [&](const ShapeDesc& desc) { return scene.shape(desc); };
  ShapeDesc sphere;
  sphere.kind = ShapeKind::Sphere;
  sphere.radius = 1.0f;
  cook(sphere);
  ShapeDesc hull;
  hull.kind = ShapeKind::ConvexHull;
  for (int i = 0; i < 40; ++i) {
    const double theta = i * 0.6180339887 * 6.283185307;
    hull.points.push_back(Vec3{static_cast<float>(std::cos(theta)),
                               static_cast<float>(std::sin(theta * 2.0)),
                               static_cast<float>(std::sin(theta))});
  }
  cook(hull);
  ShapeDesc hf;
  hf.kind = ShapeKind::HeightField;
  hf.grid_nx = 33;
  hf.grid_nz = 33;
  hf.heights.assign(33u * 33u, 0.25f);
  cook(hf);
  ShapeDesc compound;
  compound.kind = ShapeKind::Compound;
  for (int i = 0; i < 4; ++i) {
    CompoundChildDesc child;
    child.shape = std::make_shared<ShapeDesc>();
    child.shape->kind = ShapeKind::Box;
    child.position = Vec3{static_cast<float>(i), 0.0f, 0.0f};
    compound.children.push_back(child);
  }
  cook(compound);

  const ShapeCookObservability observability = scene.world->shape_cook_observability();
  REQUIRE(observability.total_cooks >= 4);
  REQUIRE(observability.total_cook_ms > 0.0);
  const auto& sphere_stats =
      observability.by_kind[static_cast<std::size_t>(ShapeKind::Sphere)];
  REQUIRE(sphere_stats.cooks == 1);
  REQUIRE(sphere_stats.queue_samples == 1);
  REQUIRE(sphere_stats.finalize_samples == 1);
  const auto& hull_stats =
      observability.by_kind[static_cast<std::size_t>(ShapeKind::ConvexHull)];
  REQUIRE(hull_stats.cooks == 1);
  REQUIRE(hull_stats.buckets[cook_scale_bucket(40)].cooks == 1);
  const auto& hf_stats =
      observability.by_kind[static_cast<std::size_t>(ShapeKind::HeightField)];
  REQUIRE(hf_stats.buckets[cook_scale_bucket(33ull * 33ull)].cooks == 1);

  // Cancellation latency on an async registry.
  JobSystem jobs(2);
  jobs.start();
  ShapeRegistry registry(ShapeRegistryConfig{&jobs, 256, kCollisionCookVersion});
  ShapeDesc big_mesh;
  big_mesh.kind = ShapeKind::TriangleMesh;
  for (std::uint32_t z = 0; z <= 256; ++z) {
    for (std::uint32_t x = 0; x <= 256; ++x) {
      big_mesh.vertices.push_back(Vec3{static_cast<float>(x), 0.0f, static_cast<float>(z)});
    }
  }
  for (std::uint32_t z = 0; z < 256; ++z) {
    for (std::uint32_t x = 0; x < 256; ++x) {
      const std::uint32_t a = z * 257 + x;
      big_mesh.triangles.push_back({a, a + 257, a + 1});
      big_mesh.triangles.push_back({a + 1, a + 257, a + 258});
    }
  }
  auto handle = registry.request_shape(big_mesh);
  REQUIRE(handle.ok());
  REQUIRE(registry.cancel_cook(handle.value()).ok());
  auto state = registry.wait_ready(handle.value(), 10.0);
  REQUIRE(state.ok());
  const ShapeCookObservability cancelled = registry.cook_observability();
  const auto& mesh_stats =
      cancelled.by_kind[static_cast<std::size_t>(ShapeKind::TriangleMesh)];
  REQUIRE(mesh_stats.cooks_cancelled == 1);
  REQUIRE(mesh_stats.cancel_samples == 1);
  REQUIRE(mesh_stats.total_cancel_latency_ms >= 0.0);
  registry.shutdown();
  jobs.stop();
}

TEST_CASE("observatory O8 budget violations are named and exact", "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  scene.build_scene();
  scene.steps(60);
  auto snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());

  PhysicsBudgets generous;
  generous.step_p95_ms = 1e9;
  generous.max_false_positive_rate = 1.0;
  generous.max_activation_wait_p95_ms = 1e9;
  generous.max_cook_queue_mean_ms = 1e9;
  REQUIRE(physics_evaluate_budgets(snapshot.value(), generous).empty());

  PhysicsBudgets tight;
  tight.step_p95_ms = 0.0;
  tight.max_memory_bytes = 1;
  tight.max_false_positive_rate = -1.0;
  const std::vector<PhysicsBudgetViolation> violations =
      physics_evaluate_budgets(snapshot.value(), tight);
  std::set<std::string> metrics;
  for (const PhysicsBudgetViolation& violation : violations) metrics.insert(violation.metric);
  REQUIRE(metrics.count("step_p95_ms") == 1);
  REQUIRE(metrics.count("memory_bytes") == 1);
  REQUIRE(metrics.count("false_positive_rate") == 1);
}

TEST_CASE("observatory O9 region activation waits and deferrals are observed",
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
  ObsWorld scene(ObservatoryLevel::Full);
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
  RegionObservability regions = scene.world->observatory_region_report();
  REQUIRE(regions.deferrals_total > 0);
  REQUIRE(regions.regions_deferred_now > 0);
  const AnomalySummary anomalies = scene.world->observatory().anomaly_summary();
  REQUIRE(anomalies.counts[static_cast<std::size_t>(AnomalyKind::RegionBudgetDeferral)] > 0);

  REQUIRE(scene.world->set_region_budget(RegionBudgetConfig{}).ok());
  for (int i = 0; i < 90; ++i) {
    partition.update();
    REQUIRE(scene.world->sync_regions(partition).ok());
    scene.world->step_once();
  }
  regions = scene.world->observatory_region_report();
  REQUIRE(regions.activations_total > 0);
  REQUIRE(regions.activation_wait_samples > 0);
  REQUIRE(regions.activation_wait_p95_ms >= regions.activation_wait_mean_ms * 0.5);
  REQUIRE(regions.static_pending_samples > 0);
  jobs.stop();
}

TEST_CASE("observatory O10 anomalies count and emit events", "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  scene.activate(w::ChunkCoord{0, 0});
  const ShapeHandle plane_handle = scene.plane();
  scene.add(BodyType::Static, w::WorldPosition{100.0, 0.0, 250.0}, plane_handle,
            Vec3{100.0f, 1.0f, 100.0f});
  const ShapeHandle box_handle = scene.box();
  const BodyId fast = scene.add(BodyType::Dynamic, w::WorldPosition{100.0, 5.0, 250.0},
                                box_handle, Vec3{0.5f, 0.5f, 0.5f},
                                Vec3{500.0f, 0.0f, 0.0f});
  (void)fast;
  scene.steps(5);
  const AnomalySummary anomalies = scene.world->observatory().anomaly_summary();
  REQUIRE(anomalies.counts[static_cast<std::size_t>(AnomalyKind::VelocityClamp)] > 0);
  REQUIRE(anomalies.events_emitted > 0);
  const std::vector<AnomalyEvent> events = scene.world->observatory().anomaly_events();
  bool saw_clamp = false;
  for (const AnomalyEvent& event : events) {
    if (event.kind == AnomalyKind::VelocityClamp) {
      saw_clamp = true;
      REQUIRE(event.count > 0);
      REQUIRE(event.step_index >= 1);
    }
  }
  REQUIRE(saw_clamp);

  // Broadphase capacity anomaly with a tiny pair budget.
  ObsWorld capped(ObservatoryLevel::Full);
  BroadphaseConfig config;
  config.max_pairs = 4;
  REQUIRE(capped.world->set_broadphase_config(config).ok());
  capped.build_scene();
  capped.steps(10);
  const AnomalySummary capped_anomalies = capped.world->observatory().anomaly_summary();
  REQUIRE(capped_anomalies.counts[static_cast<std::size_t>(
              AnomalyKind::BroadphaseCapacity)] > 0);
}

TEST_CASE("observatory O12 lifecycle isolation across destroy recreate shutdown",
          "[observatory]") {
  {
    ObsWorld scene(ObservatoryLevel::Full);
    scene.build_scene();
    scene.steps(50);
    REQUIRE(scene.world->observatory().window_size() == 50);
    // Body churn does not corrupt aggregates.
    for (int i = 0; i < 20; ++i) {
      const BodyId id = scene.add(BodyType::Dynamic, w::WorldPosition{50.0 + i, 3.0, 250.0},
                                  scene.box(), Vec3{0.5f, 0.5f, 0.5f});
      REQUIRE(scene.world->unregister_body(id).ok());
    }
    scene.steps(5);
    auto snapshot = scene.world->observatory_snapshot();
    REQUIRE(snapshot.ok());
    REQUIRE(snapshot.value().current.bodies_total == scene.world->body_count());
    scene.world->shutdown();
    auto after_shutdown = scene.world->observatory_snapshot();
    REQUIRE(!after_shutdown.ok());
    REQUIRE(after_shutdown.error().code == ErrorCode::ShutDown);
  }
  // A recreated world starts observation from zero.
  ObsWorld fresh(ObservatoryLevel::Full);
  REQUIRE(fresh.world->observatory().window_size() == 0);
  const AnomalySummary anomalies = fresh.world->observatory().anomaly_summary();
  REQUIRE(anomalies.events_emitted == 0);
  auto snapshot = fresh.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  REQUIRE(snapshot.value().window_steps == 0);
}

TEST_CASE("observatory O13 diagnostic export is versioned and reproducible",
          "[observatory]") {
  ObsWorld scene(ObservatoryLevel::Full);
  scene.build_scene();
  scene.steps(90);
  auto snapshot = scene.world->observatory_snapshot();
  REQUIRE(snapshot.ok());
  const DiagnosticMetadata metadata = scene.world->observatory_metadata("B3");
  REQUIRE(metadata.schema_version == 1);
  REQUIRE(metadata.build_id.rfind("wf-0.6.0-", 0) == 0);
  REQUIRE(metadata.physics_config_hash.size() == 64);
  REQUIRE(metadata.benchmark_id == "B3");
  REQUIRE(metadata.step_end >= metadata.step_begin);

  const std::string json1 = physics_export_json(snapshot.value(), metadata);
  const std::string json2 = physics_export_json(snapshot.value(), metadata);
  REQUIRE(json1 == json2);
  REQUIRE(json1.find("\"schema_version\":1") != std::string::npos);
  REQUIRE(json1.find(metadata.physics_config_hash) != std::string::npos);
  REQUIRE(json1.find("\"step_total\"") != std::string::npos);
  REQUIRE(json1.find("\"allocator_overhead_tracked\":false") != std::string::npos);
  const std::string text = physics_export_text(snapshot.value(), metadata);
  REQUIRE(text.find("PHYSICS_OBSERVATORY") == 0);

  // Config hash changes with solver settings.
  SolverSettings changed = scene.world->solver_settings();
  changed.velocity_iterations = 32;
  REQUIRE(scene.world->set_solver_settings(changed).ok());
  scene.steps(1);
  REQUIRE(scene.world->physics_config_hash() != metadata.physics_config_hash);

  // World Observatory plain-view bridge.
  const w::PhysicsStatsView view = make_physics_stats_view(snapshot.value());
  REQUIRE(view.present);
  REQUIRE(view.bodies_total == snapshot.value().current.bodies_total);
  w::ObservatorySnapshot world_snapshot;
  world_snapshot.physics = view;
  const std::string world_json = w::Observatory::to_json(world_snapshot);
  REQUIRE(world_json.find("\"physics\"") != std::string::npos);
}

TEST_CASE("observatory persistence summary tracks saves loads and failures",
          "[observatory]") {
  auto dir = fs::make_temp_directory("wf_obs_persist");
  REQUIRE(dir.ok());
  auto instance = w::WorldInstance::create("obs-persist", kSeed, kSalt);
  REQUIRE(instance != nullptr);
  ObsWorld scene(ObservatoryLevel::Full);
  scene.build_scene();
  scene.steps(60);
  REQUIRE(save_world_and_physics(*instance, *scene.world, dir.value(), {{0, 0}, {1, 0}}).ok());
  PersistenceSummary summary = scene.world->observatory().persistence_summary();
  REQUIRE(summary.saves == 1);
  REQUIRE(summary.total_bytes_written > 0);
  REQUIRE(summary.total_descriptor_bytes > 0);
  REQUIRE(summary.last.dirty_chunks_at_start > 0);
  REQUIRE(summary.last.capture_ms >= 0.0);

  ObsWorld loaded(ObservatoryLevel::Full);
  PhysicsLoadReport report;
  REQUIRE(load_physics(*loaded.world, dir.value(), instance->salt(), PhysicsLoadOptions{},
                       &report)
              .ok());
  summary = loaded.world->observatory().persistence_summary();
  REQUIRE(summary.loads == 1);
  REQUIRE(summary.total_bytes_read > 0);
  REQUIRE(summary.total_shapes_cooked_on_load > 0);
  REQUIRE(summary.last.retained_chunks == report.chunks_loaded);

  ObsWorld failed(ObservatoryLevel::Full);
  PhysicsLoadReport failed_report;
  Status status = load_physics(*failed.world, dir.value() + "/missing", instance->salt(),
                               PhysicsLoadOptions{}, &failed_report);
  REQUIRE(!status.ok());
  summary = failed.world->observatory().persistence_summary();
  REQUIRE(summary.load_failures == 1);
  std::uint64_t error_total = 0;
  for (std::uint64_t count : summary.errors_by_code) error_total += count;
  REQUIRE(error_total == 1);
}

TEST_CASE("observatory benchmark corpus B1-B12 runs and reproduces", "[observatory]") {
  const std::vector<PhysicsBenchmarkScene>& scenes = physics_benchmark_scenes();
  REQUIRE(scenes.size() == 12);
  PhysicsBenchmarkOptions options;
  options.level = ObservatoryLevel::Full;
  options.large_world_chunks = 8;  // reduced B11 scale for test speed; scale recorded
  options.rounds = 2;
  auto results = run_physics_benchmarks(options);
  REQUIRE(results.ok());
  REQUIRE(results.value().size() == 12);
  for (const PhysicsBenchmarkResult& result : results.value()) {
    INFO(result.id << " " << result.result << " " << result.detail);
    REQUIRE(result.result == "PASS");
    REQUIRE(!result.build_id.empty());
    REQUIRE(!result.environment.empty());
    REQUIRE(result.p95_ms >= result.p50_ms);
    REQUIRE(result.p99_ms >= result.p95_ms);
    if (result.id != "B12") {
      REQUIRE(result.determinism_hash.size() == 64);
      REQUIRE(!result.physics_config_hash.empty());
    }
  }
  // Reproducibility: B3 counts and hash identical across runs.
  auto rerun = run_physics_benchmarks(options, {"B3"});
  REQUIRE(rerun.ok());
  REQUIRE(rerun.value().size() == 1);
  const PhysicsBenchmarkResult& b3 = results.value()[2];
  REQUIRE(rerun.value()[0].determinism_hash == b3.determinism_hash);
  REQUIRE(rerun.value()[0].bodies == b3.bodies);
  REQUIRE(rerun.value()[0].contacts == b3.contacts);
  REQUIRE(physics_benchmark_line(b3).find("BENCH physics.B3") == 0);
}
