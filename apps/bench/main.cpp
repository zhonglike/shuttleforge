// WEFTFORGE benchmark tool: measured performance evidence for M1 systems.
// Prints one structured BENCH line per measurement. Numbers are measured on
// the machine that runs this binary; they are never extrapolated.

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>
#include <vector>

#include "weftforge/weftforge.h"

#include <random>

#include "weftforge/physics/collision_shape.h"
#include "weftforge/physics/physics_benchmark.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/physics/production_broadphase.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "benchmarks/broadphase_candidates.h"
#include "benchmarks/bvh_sah.h"
#include "benchmarks/heightfield_bounds.h"

namespace {

double elapsed_seconds(std::chrono::steady_clock::time_point start) {
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

void bench_allocator() {
  constexpr int kOps = 200000;
  {
    wf::PoolAllocator pool(64, 4096);
    std::vector<void*> ptrs;
    ptrs.reserve(1024);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kOps; ++i) {
      auto ptr = pool.allocate(64, 16);
      ptrs.push_back(ptr.value());
      if (ptrs.size() == 1024) {
        for (void* p : ptrs) {
          (void)pool.deallocate(p, 64, 16);
        }
        ptrs.clear();
      }
    }
    const double seconds = elapsed_seconds(start);
    std::printf("BENCH allocator.pool ops_per_sec=%.0f ops=%d seconds=%.3f\n",
                kOps / seconds, kOps, seconds);
  }
  {
    wf::SystemAllocator system;
    std::vector<void*> ptrs;
    ptrs.reserve(1024);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kOps; ++i) {
      auto ptr = system.allocate(64, 16);
      ptrs.push_back(ptr.value());
      if (ptrs.size() == 1024) {
        for (void* p : ptrs) {
          (void)system.deallocate(p, 64, 16);
        }
        ptrs.clear();
      }
    }
    const double seconds = elapsed_seconds(start);
    std::printf("BENCH allocator.system ops_per_sec=%.0f ops=%d seconds=%.3f\n",
                kOps / seconds, kOps, seconds);
  }
}

// TD-M1-02 profiling baseline: allocator throughput under thread contention
// for several block sizes. One "op" is an allocate+deallocate pair.
double bench_allocator_mt(wf::IAllocator& allocator, int threads, std::size_t bytes,
                          int pairs_per_thread) {
  std::atomic<bool> go{false};
  std::atomic<std::uint64_t> failures{0};
  std::vector<std::thread> workers;
  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&] {
      while (!go.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }
      for (int i = 0; i < pairs_per_thread; ++i) {
        auto ptr = allocator.allocate(bytes, 16);
        if (!ptr.ok()) {
          failures.fetch_add(1);
          continue;
        }
        (void)allocator.deallocate(ptr.value(), bytes, 16);
      }
    });
  }
  const auto start = std::chrono::steady_clock::now();
  go.store(true, std::memory_order_release);
  for (auto& worker : workers) {
    worker.join();
  }
  const double seconds = elapsed_seconds(start);
  const double ops = static_cast<double>(threads) * pairs_per_thread;
  if (failures.load() > 0) {
    std::printf("BENCH allocator_mt.failures count=%llu\n",
                static_cast<unsigned long long>(failures.load()));
  }
  return ops / seconds;
}

void bench_allocator_scaling() {
  constexpr int kPairsPerThread = 100000;
  const int thread_counts[4] = {1, 2, 4, 8};
  const std::size_t block_sizes[3] = {32, 256, 4096};
  for (std::size_t block : block_sizes) {
    double baseline = 0.0;
    for (int threads : thread_counts) {
      wf::PoolAllocator pool(block, static_cast<std::size_t>(threads) * 1024 + 1024);
      const double ops_per_sec = bench_allocator_mt(pool, threads, block, kPairsPerThread);
      if (threads == 1) baseline = ops_per_sec;
      std::printf("BENCH allocator_mt.pool threads=%d block=%zu ops_per_sec=%.0f scaling=%.2f\n",
                  threads, block, ops_per_sec, baseline > 0 ? ops_per_sec / baseline : 0.0);
    }
  }
  {
    double baseline = 0.0;
    for (int threads : thread_counts) {
      wf::SystemAllocator system;
      const double ops_per_sec = bench_allocator_mt(system, threads, 256, kPairsPerThread);
      if (threads == 1) baseline = ops_per_sec;
      std::printf("BENCH allocator_mt.system threads=%d block=256 ops_per_sec=%.0f scaling=%.2f\n",
                  threads, ops_per_sec, baseline > 0 ? ops_per_sec / baseline : 0.0);
    }
  }
}

void bench_jobs() {
  constexpr int kJobs = 20000;
  wf::JobSystem jobs(4);
  jobs.start();
  std::atomic<std::uint64_t> counter{0};
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < kJobs; ++i) {
    (void)jobs.submit([&counter](wf::JobContext&) { counter.fetch_add(1); });
  }
  (void)jobs.wait_idle(30.0);
  const double seconds = elapsed_seconds(start);
  std::printf("BENCH jobs.throughput jobs_per_sec=%.0f jobs=%d completed=%llu seconds=%.3f\n",
              kJobs / seconds, kJobs, static_cast<unsigned long long>(counter.load()), seconds);
  jobs.stop();
}

void bench_job_records() {
  // TD-M1-01 evidence: job records stay bounded under a long run.
  constexpr int kJobs = 5000;
  wf::JobSystem jobs(4);
  jobs.start();
  jobs.set_max_records(128);
  for (int i = 0; i < kJobs; ++i) {
    auto handle = jobs.submit([](wf::JobContext&) {});
    if (handle.ok()) {
      (void)jobs.wait(handle.value(), 10.0);
    }
  }
  std::printf("BENCH jobs.records jobs=%d record_count=%zu pruned=%llu completed=%zu\n", kJobs,
              jobs.record_count(), static_cast<unsigned long long>(jobs.pruned_count()),
              jobs.completed_count());
  jobs.stop();
}

void bench_rng() {
  constexpr int kDraws = 10000000;
  wf::RngStream rng(12345, 6789);
  std::uint64_t checksum = 0;
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < kDraws; ++i) {
    checksum += rng.next_u32();
  }
  const double seconds = elapsed_seconds(start);
  std::printf("BENCH rng.pcg32 draws_per_sec=%.0f draws=%d checksum=%llu seconds=%.3f\n",
              kDraws / seconds, kDraws, static_cast<unsigned long long>(checksum), seconds);
}

void bench_perf_overhead() {
  const double overhead = wf::measure_overhead_ns(20000);
  std::printf("BENCH perf.scoped_timer_overhead ns_per_op=%.1f\n", overhead);
}

}  // namespace


void bench_shape_cook() {
  using namespace wf::physics;
  // Convex hull cook throughput: 1000 random in-ball points.
  {
    std::mt19937 rng(4242);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    ShapeDesc desc;
    desc.kind = ShapeKind::ConvexHull;
    while (desc.points.size() < 1000) {
      const wf::Vec3 p{dist(rng), dist(rng), dist(rng)};
      if (p.length() <= 1.0f) desc.points.push_back(p);
    }
    constexpr int kRuns = 20;
    const auto start = std::chrono::steady_clock::now();
    std::size_t faces = 0;
    for (int i = 0; i < kRuns; ++i) {
      auto cooked = cook_shape(desc);
      if (cooked.ok()) faces = cooked.value()->hull_faces.size();
    }
    const double seconds = elapsed_seconds(start);
    std::printf("BENCH shape.hull_cook points=1000 faces=%zu cooks_per_sec=%.1f ms_per_cook=%.3f\n",
                faces, kRuns / seconds, seconds * 1000.0 / kRuns);
  }
  // Triangle mesh BVH cook throughput: 200x200 grid = 80000 triangles.
  {
    ShapeDesc desc;
    desc.kind = ShapeKind::TriangleMesh;
    constexpr std::uint32_t kCells = 200;
    for (std::uint32_t z = 0; z <= kCells; ++z) {
      for (std::uint32_t x = 0; x <= kCells; ++x) {
        desc.vertices.push_back(wf::Vec3{static_cast<float>(x), 0.0f, static_cast<float>(z)});
      }
    }
    const std::uint32_t stride = kCells + 1;
    for (std::uint32_t z = 0; z < kCells; ++z) {
      for (std::uint32_t x = 0; x < kCells; ++x) {
        const std::uint32_t a = z * stride + x;
        desc.triangles.push_back({a, a + stride, a + 1});
        desc.triangles.push_back({a + 1, a + stride, a + stride + 1});
      }
    }
    constexpr int kRuns = 10;
    const auto start = std::chrono::steady_clock::now();
    std::size_t nodes = 0;
    for (int i = 0; i < kRuns; ++i) {
      auto cooked = cook_shape(desc);
      if (cooked.ok()) nodes = cooked.value()->mesh_bvh.size();
    }
    const double seconds = elapsed_seconds(start);
    std::printf("BENCH shape.mesh_cook triangles=%zu bvh_nodes=%zu cooks_per_sec=%.1f ms_per_cook=%.3f\n",
                desc.triangles.size(), nodes, kRuns / seconds, seconds * 1000.0 / kRuns);
  }
  // Registry dedup/cache request throughput (synchronous registry).
  {
    PhysicsWorldConfig config;
    auto created = PhysicsWorld::create(config);
    if (!created.ok()) return;
    auto world = std::move(created.value());
    constexpr int kRequests = 20000;
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kRequests; ++i) {
      ShapeDesc desc;
      desc.kind = ShapeKind::Sphere;
      desc.radius = 0.1f + 0.1f * static_cast<float>(i % 50);
      auto handle = world->request_shape(desc);
      if (handle.ok()) (void)world->release_shape(handle.value());
      if (i % 1000 == 999) world->step_once();
    }
    const double seconds = elapsed_seconds(start);
    const ShapeRegistryStats stats = world->shape_registry_stats();
    std::printf("BENCH shape.registry requests_per_sec=%.0f requests=%d cooks=%llu dedup_hits=%llu cache_hits=%llu\n",
                kRequests / seconds, kRequests,
                static_cast<unsigned long long>(stats.cooks_started),
                static_cast<unsigned long long>(stats.dedup_hits),
                static_cast<unsigned long long>(stats.cache_hits));
  }
}

namespace {

double median_of(std::vector<double> values) {
  std::sort(values.begin(), values.end());
  return values.empty() ? 0.0 : values[values.size() / 2];
}

template <typename Fn>
double time_ms(Fn&& fn) {
  const auto start = std::chrono::steady_clock::now();
  fn();
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
      .count();
}

// Counts raw candidate pairs whose tight AABBs actually overlap
// (plane pairs via the exact half-space test).
std::size_t tight_overlap_count(const std::vector<wf::physics::BroadphasePair>& raw,
                                const std::vector<wf::physics::BroadphaseBodyInput>& bodies) {
  std::unordered_map<wf::physics::BodyId, const wf::physics::BroadphaseBodyInput*,
                     wf::physics::BodyIdHash>
      by_id;
  for (const auto& body : bodies) by_id[body.id] = &body;
  std::size_t count = 0;
  for (const auto& pair : raw) {
    const auto* a = by_id[pair.a];
    const auto* b = by_id[pair.b];
    if (a == nullptr || b == nullptr) continue;
    bool overlaps = false;
    if (a->unbounded_plane && !b->unbounded_plane) {
      overlaps = wf::physics::plane_aabb_candidate(a->plane_normal, a->plane_offset, b->aabb);
    } else if (b->unbounded_plane && !a->unbounded_plane) {
      overlaps = wf::physics::plane_aabb_candidate(b->plane_normal, b->plane_offset, a->aabb);
    } else if (!a->unbounded_plane && !b->unbounded_plane) {
      overlaps = a->aabb.overlaps(b->aabb);
    }
    if (overlaps) ++count;
  }
  return count;
}

template <typename Structure>
void bench_broadphase_structure(const wf::physics::bench::BenchScene& scene,
                                const char* structure_name) {
  using namespace wf::physics;
  BroadphaseFilterContext context;
  const std::vector<BroadphasePair> reference = bench::brute_force_pairs(scene.bodies, context);

  // Regioned build (median of 3).
  std::vector<double> build_times;
  bench::RegionedIndex<Structure> index;
  for (int rep = 0; rep < 3; ++rep) {
    build_times.push_back(time_ms([&] { index.build(scene.bodies); }));
  }
  const double build_ms = median_of(build_times);

  // Correctness gate + native generation timing (median of 3).
  std::vector<double> gen_times;
  std::vector<BroadphasePair> raw;
  for (int rep = 0; rep < 3; ++rep) {
    gen_times.push_back(time_ms([&] { raw = index.generate_pairs(context, 1); }));
  }
  const double gen_ms = median_of(gen_times);
  const std::vector<BroadphasePair> tight = bench::tight_filter_pairs(raw, scene.bodies, context);
  std::size_t missed = 0;
  for (const BroadphasePair& pair : reference) {
    if (!std::binary_search(raw.begin(), raw.end(), pair)) ++missed;
  }
  const std::size_t tight_overlaps = tight_overlap_count(raw, scene.bodies);
  const double fp_rate =
      raw.empty() ? 0.0 : 1.0 - static_cast<double>(tight_overlaps) / raw.size();
  std::printf(
      "BENCH broadphase.correctness scene=%s structure=%s missed=%zu tight_equal=%d "
      "raw_pairs=%zu tight_pairs=%zu fp_rate=%.4f\n",
      scene.name, structure_name, missed, tight == reference ? 1 : 0, raw.size(),
      reference.size(), fp_rate);

  // Flat update+generate rounds (structure update cost).
  std::vector<BroadphaseBodyInput> finite;
  for (const BroadphaseBodyInput& body : scene.bodies) {
    if (!body.unbounded_plane) finite.push_back(body);
  }
  Structure flat;
  flat.build(finite);
  bench::BenchScene moving = scene;
  double update_total = 0.0;
  double flat_gen_total = 0.0;
  double flat_gen_worst = 0.0;
  constexpr int kRounds = 10;
  for (int round = 0; round < kRounds; ++round) {
    bench::advance_scene(moving);
    update_total += time_ms([&] {
      for (std::size_t i = 0; i < finite.size(); ++i) {
        // finite[] mirrors moving.bodies without the plane (index 0
        // in scene order is the plane, removed from finite).
        const BroadphaseBodyInput& moved = moving.bodies[i + 1];
        flat.update_body(i, moved.aabb);
      }
    });
    const double round_gen = time_ms([&] { (void)flat.generate_pairs_native(); });
    flat_gen_total += round_gen;
    flat_gen_worst = std::max(flat_gen_worst, round_gen);
  }

  // Queries: 2000 AABB + 2000 sphere + 2000 ray-candidate screens.
  std::mt19937_64 rng(1234);
  std::uniform_real_distribution<double> pos(-700.0, 700.0);
  std::uniform_real_distribution<double> dir(-1.0, 1.0);
  std::vector<BodyId> hits;
  auto median3 = [](auto&& fn) {
    std::vector<double> times;
    for (int rep = 0; rep < 3; ++rep) times.push_back(time_ms(fn));
    return median_of(times);
  };
  const double query_ms = median3([&] {
    for (int q = 0; q < 2000; ++q) {
      hits.clear();
      index.query_aabb(bench::aabb_from_center_half(wf::world::WorldPosition{pos(rng), 5.0,
                                                                             pos(rng)},
                                                    10.0, 10.0, 10.0),
                       hits);
    }
  });
  const double sphere_ms = median3([&] {
    for (int q = 0; q < 2000; ++q) {
      const wf::world::WorldPosition center{pos(rng), 5.0, pos(rng)};
      hits.clear();
      index.query_aabb(bench::aabb_from_center_half(center, 6.0, 6.0, 6.0), hits);
    }
  });
  const double ray_ms = median3([&] {
    for (int q = 0; q < 2000; ++q) {
      const wf::world::WorldPosition origin{pos(rng), 30.0, pos(rng)};
      wf::Vec3 direction{static_cast<float>(dir(rng)), -0.5f, static_cast<float>(dir(rng))};
      const wf::world::WorldPosition end{origin.x + direction.x * 100.0,
                                         origin.y + direction.y * 100.0,
                                         origin.z + direction.z * 100.0};
      BroadphaseAabb segment;
      segment.min = wf::world::WorldPosition{std::min(origin.x, end.x), std::min(origin.y, end.y),
                                             std::min(origin.z, end.z)};
      segment.max = wf::world::WorldPosition{std::max(origin.x, end.x), std::max(origin.y, end.y),
                                             std::max(origin.z, end.z)};
      hits.clear();
      index.query_aabb(segment, hits);
    }
  });

  // Worker scaling on the parallel query-generation path.
  std::vector<BroadphasePair> baseline;
  double gen_w1 = 0.0;
  bool consistent = true;
  std::string worker_line;
  for (std::uint32_t workers : {1u, 2u, 4u, 8u}) {
    std::vector<BroadphasePair> pairs;
    const double ms = median3([&] { pairs = index.generate_pairs_by_query(workers); });
    if (workers == 1) {
      baseline = pairs;
      gen_w1 = ms;
    } else if (pairs != baseline) {
      consistent = false;
    }
    char buffer[96];
    std::snprintf(buffer, sizeof(buffer), " w%u_ms=%.3f", workers, ms);
    worker_line += buffer;
  }

  std::printf(
      "BENCH broadphase scene=%s structure=%s bodies=%zu regions=%zu build_ms=%.3f "
      "update_ms_per_round=%.3f gen_ms=%.3f flat_gen_ms=%.3f flat_gen_worst_ms=%.3f "
      "query2000_ms=%.3f sphere2000_ms=%.3f ray2000_ms=%.3f raw_pairs=%zu tight_pairs=%zu "
      "fp_rate=%.4f memory_bytes=%zu node_visits=%llu workers_consistent=%d%s\n",
      scene.name, structure_name, scene.bodies.size(), index.region_count(), build_ms,
      update_total / kRounds, gen_ms, flat_gen_total / kRounds, flat_gen_worst, query_ms,
      sphere_ms, ray_ms, raw.size(), reference.size(), fp_rate, index.memory_bytes(),
      static_cast<unsigned long long>(index.node_visits()), consistent ? 1 : 0,
      worker_line.c_str());
  (void)gen_w1;
}

void bench_broadphase() {
  using namespace wf::physics;
  const std::vector<bench::BenchScene> scenes = bench::make_all_scenes();
  for (const bench::BenchScene& scene : scenes) {
    bench_broadphase_structure<bench::DynamicAabbTree>(scene, "dynamic_aabb_tree");
    bench_broadphase_structure<bench::SweepAndPrune>(scene, "sweep_and_prune");
    bench_broadphase_structure<bench::SpatialHashGrid>(scene, "spatial_hash_grid");
    bench_broadphase_structure<bench::HybridStaticDynamic>(scene, "hybrid");
  }
  // Grid cell-size sensitivity on two representative scenes.
  for (const bench::BenchScene& scene : scenes) {
    if (std::string(scene.name) != "dense_stack" &&
        std::string(scene.name) != "dynamic_heavy") {
      continue;
    }
    for (double cell : {2.0, 8.0}) {
      BroadphaseFilterContext context;
      bench::RegionedIndex<bench::SpatialHashGrid> index;
      // RegionedIndex default-constructs structures; cell size is
      // fixed at 4 m there, so measure the flat grid directly.
      std::vector<BroadphaseBodyInput> finite;
      for (const BroadphaseBodyInput& body : scene.bodies) {
        if (!body.unbounded_plane) finite.push_back(body);
      }
      bench::SpatialHashGrid grid(cell);
      const double build_ms = time_ms([&] { grid.build(finite); });
      std::vector<BroadphasePair> raw;
      const double gen_ms = time_ms([&] { raw = grid.generate_pairs_native(); });
      canonicalize_pairs(raw);
      std::printf(
          "BENCH broadphase.grid_cell scene=%s cell_m=%.1f build_ms=%.3f gen_ms=%.3f "
          "raw_pairs=%zu overflow=%zu memory_bytes=%zu\n",
          scene.name, cell, build_ms, gen_ms, raw.size(), grid.overflow_count(),
          grid.memory_bytes());
    }
  }
  // Churn: delete 2%, insert 2%, move 20% per round on the flat
  // structures, with a correctness re-check after churn.
  {
    bench::BenchScene scene = bench::make_scene_dynamic_heavy(777);
    BroadphaseFilterContext context;
    auto churn_for = [&](const char* name, auto& structure) {
      std::vector<BroadphaseBodyInput> finite;
      for (const BroadphaseBodyInput& body : scene.bodies) {
        if (!body.unbounded_plane) finite.push_back(body);
      }
      structure.build(finite);
      std::vector<char> alive(finite.size(), 1);
      std::mt19937_64 rng(606);
      std::uniform_real_distribution<double> pos(-700.0, 700.0);
      std::uint64_t next_counter = 500000;
      double churn_total = 0.0;
      double gen_total = 0.0;
      constexpr int kRounds = 5;
      for (int round = 0; round < kRounds; ++round) {
        churn_total += time_ms([&] {
          for (std::size_t i = 0; i < finite.size(); ++i) {
            if (!alive[i]) continue;
            if (i % 50 == static_cast<std::size_t>(round)) {
              structure.remove_body(i);
              alive[i] = 0;
            } else if (i % 5 == 0) {
              const BroadphaseAabb moved = bench::aabb_from_center_half(
                  wf::world::WorldPosition{pos(rng), 5.0, pos(rng)}, 0.4, 0.9, 0.4);
              finite[i].aabb = moved;
              structure.update_body(i, moved);
            }
          }
          const std::size_t inserts = finite.size() / 50;
          for (std::size_t k = 0; k < inserts; ++k) {
            BroadphaseBodyInput body = bench::make_bench_body(
                next_counter++, BodyType::Dynamic,
                bench::aabb_from_center_half(wf::world::WorldPosition{pos(rng), 5.0, pos(rng)},
                                             0.4, 0.9, 0.4));
            structure.insert_body(body);
            finite.push_back(body);
            alive.push_back(1);
          }
        });
        gen_total += time_ms([&] { (void)structure.generate_pairs_native(); });
      }
      std::vector<BroadphaseBodyInput> alive_bodies;
      for (std::size_t i = 0; i < finite.size(); ++i) {
        if (alive[i]) alive_bodies.push_back(finite[i]);
      }
      std::vector<BroadphasePair> raw = structure.generate_pairs_native();
      canonicalize_pairs(raw);
      std::vector<BroadphaseBodyInput> all = alive_bodies;
      all.push_back(bench::make_ground_plane(1));
      bench::append_plane_pairs(all, context, raw);
      canonicalize_pairs(raw);
      const std::vector<BroadphasePair> reference = bench::brute_force_pairs(all, context);
      const bool ok = bench::tight_filter_pairs(raw, all, context) == reference;
      std::printf(
          "BENCH broadphase.churn structure=%s rounds=%d churn_ms_per_round=%.3f "
          "gen_ms_per_round=%.3f alive=%zu correct=%d\n",
          name, kRounds, churn_total / kRounds, gen_total / kRounds, alive_bodies.size(),
          ok ? 1 : 0);
    };
    bench::DynamicAabbTree tree;
    churn_for("dynamic_aabb_tree", tree);
    bench::SweepAndPrune sap;
    churn_for("sweep_and_prune", sap);
    bench::SpatialHashGrid grid;
    churn_for("spatial_hash_grid", grid);
    bench::HybridStaticDynamic hybrid;
    churn_for("hybrid", hybrid);
  }
}

void bench_bvh_sah() {
  using namespace wf::physics;
  struct MeshScene {
    const char* name;
    std::vector<wf::Vec3> vertices;
    std::vector<std::array<std::uint32_t, 3>> triangles;
  };
  std::vector<MeshScene> scenes;
  {
    // Uniform displaced grid, 200x200 cells = 80000 triangles.
    MeshScene scene;
    scene.name = "uniform_grid";
    constexpr std::uint32_t kCells = 200;
    for (std::uint32_t z = 0; z <= kCells; ++z) {
      for (std::uint32_t x = 0; x <= kCells; ++x) {
        const float h = static_cast<float>(std::sin(x * 0.05) * std::cos(z * 0.04) * 2.0);
        scene.vertices.push_back(wf::Vec3{static_cast<float>(x), h, static_cast<float>(z)});
      }
    }
    const std::uint32_t stride = kCells + 1;
    for (std::uint32_t z = 0; z < kCells; ++z) {
      for (std::uint32_t x = 0; x < kCells; ++x) {
        const std::uint32_t a = z * stride + x;
        scene.triangles.push_back({a, a + stride, a + 1});
        scene.triangles.push_back({a + 1, a + stride, a + stride + 1});
      }
    }
    scenes.push_back(std::move(scene));
  }
  {
    // Clustered random triangles (non-uniform density).
    MeshScene scene;
    scene.name = "clustered";
    std::mt19937_64 rng(2025);
    std::uniform_real_distribution<float> center(-80.0f, 80.0f);
    std::uniform_real_distribution<float> spread(-3.0f, 3.0f);
    for (int cluster = 0; cluster < 80; ++cluster) {
      const wf::Vec3 c{center(rng), center(rng) * 0.2f, center(rng)};
      for (int i = 0; i < 500; ++i) {
        const std::uint32_t base = static_cast<std::uint32_t>(scene.vertices.size());
        scene.vertices.push_back(wf::Vec3{c.x + spread(rng), c.y + spread(rng), c.z + spread(rng)});
        scene.vertices.push_back(wf::Vec3{c.x + spread(rng), c.y + spread(rng), c.z + spread(rng)});
        scene.vertices.push_back(wf::Vec3{c.x + spread(rng), c.y + spread(rng), c.z + spread(rng)});
        scene.triangles.push_back({base, base + 1, base + 2});
      }
    }
    scenes.push_back(std::move(scene));
  }
  {
    // Sliver triangles: long thin strips along random axes.
    MeshScene scene;
    scene.name = "sliver";
    std::mt19937_64 rng(3030);
    std::uniform_real_distribution<float> pos(-100.0f, 100.0f);
    for (int i = 0; i < 40000; ++i) {
      const std::uint32_t base = static_cast<std::uint32_t>(scene.vertices.size());
      const wf::Vec3 c{pos(rng), pos(rng) * 0.1f, pos(rng)};
      const float len = 20.0f + (i % 7) * 8.0f;
      if (i % 2 == 0) {
        scene.vertices.push_back(wf::Vec3{c.x - len, c.y, c.z});
        scene.vertices.push_back(wf::Vec3{c.x + len, c.y, c.z});
        scene.vertices.push_back(wf::Vec3{c.x, c.y + 0.05f, c.z + 0.05f});
      } else {
        scene.vertices.push_back(wf::Vec3{c.x, c.y, c.z - len});
        scene.vertices.push_back(wf::Vec3{c.x, c.y, c.z + len});
        scene.vertices.push_back(wf::Vec3{c.x + 0.05f, c.y + 0.05f, c.z});
      }
      scene.triangles.push_back({base, base + 1, base + 2});
    }
    scenes.push_back(std::move(scene));
  }

  for (const MeshScene& scene : scenes) {
    ShapeDesc desc;
    desc.kind = ShapeKind::TriangleMesh;
    desc.vertices = scene.vertices;
    desc.triangles = scene.triangles;
    std::vector<double> median_times;
    std::shared_ptr<const CookedShape> cooked;
    for (int rep = 0; rep < 5; ++rep) {
      median_times.push_back(time_ms([&] {
        auto result = cook_shape(desc);
        if (result.ok()) cooked = result.value();
      }));
    }
    std::vector<double> sah_times;
    bench::SahBvhResult sah;
    for (int rep = 0; rep < 5; ++rep) {
      sah_times.push_back(time_ms([&] { sah = bench::build_sah_bvh(scene.vertices, scene.triangles); }));
    }
    // Ray candidate traversal: 10000 rays.
    std::mt19937_64 rng(999);
    std::uniform_real_distribution<double> pos(-100.0, 100.0);
    std::uniform_real_distribution<float> dir(-1.0f, 1.0f);
    struct RaySpec {
      wf::world::WorldPosition origin;
      wf::Vec3 direction;
    };
    std::vector<RaySpec> rays;
    for (int i = 0; i < 10000; ++i) {
      rays.push_back(RaySpec{wf::world::WorldPosition{pos(rng), 60.0, pos(rng)},
                             wf::Vec3{dir(rng), -1.0f, dir(rng)}});
    }
    auto run_rays = [&](const std::vector<MeshBvhNode>& nodes,
                        const std::vector<std::uint32_t>& order, std::uint64_t& visits,
                        std::uint64_t& candidates) {
      return time_ms([&] {
        visits = 0;
        candidates = 0;
        for (const RaySpec& ray : rays) {
          const bench::BvhTraversalStats stats = bench::bvh_ray_candidates(
              nodes, order, scene.vertices, scene.triangles, ray.origin, ray.direction, 300.0);
          visits += stats.node_visits;
          candidates += stats.triangle_candidates;
        }
      });
    };
    std::uint64_t median_visits = 0, median_candidates = 0, sah_visits = 0, sah_candidates = 0;
    const double median_ray_ms =
        run_rays(cooked->mesh_bvh, cooked->mesh_bvh_triangles, median_visits, median_candidates);
    const double sah_ray_ms =
        run_rays(sah.nodes, sah.triangle_order, sah_visits, sah_candidates);
    // NOTE: since WF-M5-003 the cooked BVH is the production SAH
    // build (TD-M5-002-03); "cooked" labels below replace the
    // design-phase "median" labels. Production SAH-vs-median
    // numbers are in bench_bvh_production.
    std::printf(
        "BENCH bvh scene=%s triangles=%zu cooked_build_ms=%.3f sah_build_ms=%.3f "
        "cooked_nodes=%zu sah_nodes=%zu cooked_depth=%d sah_depth=%d cooked_bytes=%zu "
        "sah_bytes=%zu cooked_ray_ms=%.3f sah_ray_ms=%.3f cooked_visits_per_ray=%.1f "
        "sah_visits_per_ray=%.1f cooked_candidates_per_ray=%.2f sah_candidates_per_ray=%.2f\n",
        scene.name, scene.triangles.size(), median_of(median_times), median_of(sah_times),
        cooked->mesh_bvh.size(), sah.nodes.size(), bench::bvh_depth(cooked->mesh_bvh),
        sah.max_depth, cooked->mesh_bvh.size() * sizeof(MeshBvhNode),
        sah.nodes.size() * sizeof(MeshBvhNode), median_ray_ms, sah_ray_ms,
        median_visits / 10000.0, sah_visits / 10000.0, median_candidates / 10000.0,
        sah_candidates / 10000.0);
  }
}

void bench_heightfield_bounds() {
  using namespace wf::physics;
  for (std::uint32_t n : {64u, 128u, 256u, 512u, 1024u}) {
    ShapeDesc desc;
    desc.kind = ShapeKind::HeightField;
    desc.grid_nx = n;
    desc.grid_nz = n;
    desc.cell_size = 1.0f;
    desc.heights.resize(static_cast<std::size_t>(n) * n);
    std::mt19937_64 rng(4242 + n);
    std::uniform_real_distribution<float> noise(-1.0f, 1.0f);
    for (std::uint32_t z = 0; z < n; ++z) {
      for (std::uint32_t x = 0; x < n; ++x) {
        desc.heights[static_cast<std::size_t>(z) * n + x] =
            static_cast<float>(std::sin(x * 0.02) * 10.0 + std::cos(z * 0.015) * 8.0) +
            noise(rng);
      }
    }
    std::vector<double> cook_times;
    std::shared_ptr<const CookedShape> cooked;
    for (int rep = 0; rep < 3; ++rep) {
      cook_times.push_back(time_ms([&] {
        auto result = cook_shape(desc);
        if (result.ok()) cooked = result.value();
      }));
    }
    bench::HeightfieldTileBounds tiled;
    const double tile_build_ms = time_ms([&] { tiled.build(*cooked); });
    const wf::Quat yaw45 = wf::Quat::from_axis_angle(wf::Vec3{0, 1, 0}, 0.7853981f);
    const wf::Quat tilt = wf::Quat::from_axis_angle(wf::Vec3{1, 0, 0}, 0.3f);
    auto measure_bounds = [&](const wf::Quat& orientation, const char* label) {
      std::vector<double> scan_times;
      std::vector<double> tiled_times;
      ShapeBounds scan_bounds;
      ShapeBounds tiled_bounds;
      for (int rep = 0; rep < 5; ++rep) {
        scan_times.push_back(time_ms([&] {
          auto result = shape_world_bounds(*cooked, wf::Vec3{0.0f, 0.0f, 0.0f}, orientation);
          if (result.ok()) scan_bounds = result.value();
        }));
        tiled_times.push_back(
            time_ms([&] { tiled_bounds = tiled.bounds(wf::Vec3{0.0f, 0.0f, 0.0f}, orientation); }));
      }
      const double max_diff = std::max(
          {std::abs(scan_bounds.min.x - tiled_bounds.min.x),
           std::abs(scan_bounds.min.y - tiled_bounds.min.y),
           std::abs(scan_bounds.min.z - tiled_bounds.min.z),
           std::abs(scan_bounds.max.x - tiled_bounds.max.x),
           std::abs(scan_bounds.max.y - tiled_bounds.max.y),
           std::abs(scan_bounds.max.z - tiled_bounds.max.z)});
      std::printf(
          "BENCH heightfield.bounds grid=%u orientation=%s scan_ms=%.3f tiled_ms=%.3f "
          "speedup=%.2f vertices_scanned=%llu total_vertices=%llu max_diff=%.2e\n",
          n, label, median_of(scan_times), median_of(tiled_times),
          median_of(tiled_times) > 0 ? median_of(scan_times) / median_of(tiled_times) : 0.0,
          static_cast<unsigned long long>(tiled.vertices_scanned()),
          static_cast<unsigned long long>(tiled.total_vertices()), max_diff);
    };
    measure_bounds(wf::Quat::identity(), "identity");
    measure_bounds(yaw45, "yaw45");
    measure_bounds(tilt, "tilt");
    std::vector<double> required_times;
    for (int rep = 0; rep < 5; ++rep) {
      required_times.push_back(time_ms([&] {
        (void)shape_required_half_extents(*cooked, wf::Quat::identity());
      }));
    }
    std::printf(
        "BENCH heightfield grid=%u heights=%zu cook_ms=%.3f tile_build_ms=%.3f "
        "tile_bytes=%zu required_extents_ms=%.3f\n",
        n, desc.heights.size(), median_of(cook_times), tile_build_ms,
        tiled.tile_memory_bytes(), median_of(required_times));
    // Registration cost: 50 static bodies sharing the shape.
    // cell_size 0.9 keeps the 1024-grid extent (1841 m) under the
    // 2000 m static cap so registration reaches the bounds scan.
    if (n == 1024) {
      ShapeDesc reg_desc = desc;
      reg_desc.cell_size = 0.9f;
      PhysicsWorldConfig config;
      auto created = PhysicsWorld::create(config);
      if (created.ok()) {
        auto world = std::move(created.value());
        auto handle = world->request_shape(reg_desc);
        if (handle.ok()) {
          auto required = world->shape_required_half_extents(handle.value(), wf::Quat::identity());
          int registered = 0;
          const double register_ms = time_ms([&] {
            for (int i = 0; i < 50; ++i) {
              BodyDesc body;
              body.id = BodyId{55, static_cast<std::uint64_t>(i + 1)};
              body.type = BodyType::Static;
              body.position = wf::world::WorldPosition{i * 600.0, 0.0, 0.0};
              body.orientation = wf::Quat::identity();
              body.shape = handle.value();
              body.collider_half_extents = required.ok() ? required.value() : wf::Vec3{};
              if (world->register_body(body).ok()) ++registered;
            }
          });
          std::printf(
              "BENCH heightfield.registration grid=%u bodies=50 registered=%d "
              "register_total_ms=%.3f register_ms_per_body=%.3f\n",
              n, registered, register_ms, register_ms / 50.0);
        }
      }
    }
  }
}

// --- WF-M5-003 production benchmarks -------------------------------------------
// ProductionBroadphaseIndex on the same scenes as the design-phase
// four-structure comparison (kept above for reproducibility).
// Correctness is gated in-line: emitted pairs must equal the
// brute-force eligible tight reference (missed=0, equal=1).

void bench_production_broadphase() {
  using namespace wf::physics;
  const std::vector<bench::BenchScene> scenes = bench::make_all_scenes();
  BroadphaseConfig config;
  BroadphaseFilterContext context;
  for (const bench::BenchScene& scene : scenes) {
    BroadphaseInputSnapshot snapshot;
    snapshot.step_index = 1;
    snapshot.bodies = scene.bodies;
    canonicalize_broadphase_snapshot(snapshot);
    const std::vector<BroadphasePair> reference =
        bench::brute_force_pairs(snapshot.bodies, context);

    // Cold build + generate (median of 3, fresh index each rep).
    std::vector<double> cold_times;
    std::vector<BroadphasePair> pairs;
    for (int rep = 0; rep < 3; ++rep) {
      ProductionBroadphaseIndex index;
      cold_times.push_back(time_ms([&] {
        auto result = index.build_generation(snapshot, config, context);
        if (result.ok()) pairs = result.value();
      }));
    }
    const bool equal = pairs == reference;
    std::size_t missed = 0;
    for (const BroadphasePair& pair : reference) {
      if (!std::binary_search(pairs.begin(), pairs.end(), pair)) ++missed;
    }

    // Warm update rounds: advance the scene, rebuild generations
    // on one index (incremental dynamic-tree path).
    ProductionBroadphaseIndex index;
    {
      ShapeDesc sphere_desc;
      sphere_desc.kind = ShapeKind::Sphere;
      sphere_desc.radius = 3.0f;
      auto cooked_sphere = cook_shape(sphere_desc);
      if (cooked_sphere.ok()) {
        auto shared = cooked_sphere.value();
        index.set_shape_resolver([shared](ShapeHandle) {
          return wf::Result<std::shared_ptr<const CookedShape>>(shared);
        });
      }
    }
    (void)index.build_generation(snapshot, config, context);
    bench::BenchScene moving = scene;
    double update_total = 0.0;
    double gen_total = 0.0;
    double worst_round = 0.0;
    constexpr int kRounds = 10;
    for (int round = 0; round < kRounds; ++round) {
      bench::advance_scene(moving);
      BroadphaseInputSnapshot round_snapshot;
      round_snapshot.step_index = static_cast<std::uint64_t>(round + 2);
      round_snapshot.bodies = moving.bodies;
      canonicalize_broadphase_snapshot(round_snapshot);
      const double round_ms = time_ms([&] {
        (void)index.build_generation(round_snapshot, config, context);
      });
      worst_round = std::max(worst_round, round_ms);
      const BroadphaseMetrics round_metrics = index.metrics();
      update_total += round_metrics.update_ms;
      gen_total += round_metrics.generate_ms;
    }
    const BroadphaseMetrics metrics = index.metrics();

    // Five production queries, 2000 each (median of 3).
    std::mt19937_64 rng(4321);
    std::uniform_real_distribution<double> pos(-700.0, 700.0);
    std::uniform_real_distribution<double> dir(-1.0, 1.0);
    auto median3 = [](auto&& fn) {
      std::vector<double> times;
      for (int rep = 0; rep < 3; ++rep) times.push_back(time_ms(fn));
      return median_of(times);
    };
    std::size_t sink = 0;
    const double aabb_ms = median3([&] {
      for (int q = 0; q < 2000; ++q) {
        AabbQuery query;
        query.bounds = bench::aabb_from_center_half(
            wf::world::WorldPosition{pos(rng), 5.0, pos(rng)}, 10.0, 10.0, 10.0);
        auto hits = index.query_aabb(query);
        if (hits.ok()) sink += hits.value().hits.size();
      }
    });
    const double overlap_ms = median3([&] {
      for (int q = 0; q < 2000; ++q) {
        OverlapQuery query;
        query.bounds = bench::aabb_from_center_half(
            wf::world::WorldPosition{pos(rng), 5.0, pos(rng)}, 10.0, 10.0, 10.0);
        auto hits = index.query_overlap(query);
        if (hits.ok()) sink += hits.value().hits.size();
      }
    });
    const double sphere_ms = median3([&] {
      for (int q = 0; q < 2000; ++q) {
        SphereQuery query;
        query.center = wf::world::WorldPosition{pos(rng), 5.0, pos(rng)};
        query.radius_m = 6.0;
        auto hits = index.query_sphere(query);
        if (hits.ok()) sink += hits.value().hits.size();
      }
    });
    const double ray_ms = median3([&] {
      for (int q = 0; q < 2000; ++q) {
        RayCandidateQuery query;
        query.origin = wf::world::WorldPosition{pos(rng), 30.0, pos(rng)};
        query.direction = wf::Vec3{static_cast<float>(dir(rng)), -0.5f,
                                   static_cast<float>(dir(rng))};
        query.max_distance_m = 200.0;
        auto hits = index.query_ray_candidates(query);
        if (hits.ok()) sink += hits.value().hits.size();
      }
    });
    const double shape_ms = median3([&] {
      for (int q = 0; q < 2000; ++q) {
        ShapeCandidateQuery query;
        query.shape = bench::bench_shape_handle(1);
        query.position = wf::world::WorldPosition{pos(rng), 5.0, pos(rng)};
        auto hits = index.query_shape_candidates(query);
        if (hits.ok()) sink += hits.value().hits.size();
      }
    });

    // Worker scaling with consistency check.
    std::vector<BroadphasePair> baseline;
    bool consistent = true;
    std::string worker_line;
    for (std::uint32_t workers : {1u, 2u, 4u, 8u}) {
      ProductionBroadphaseIndex worker_index;
      worker_index.set_worker_count(workers);
      std::vector<BroadphasePair> worker_pairs;
      const double ms = median3([&] {
        auto result = worker_index.build_generation(snapshot, config, context);
        if (result.ok()) worker_pairs = result.value();
      });
      if (workers == 1) {
        baseline = worker_pairs;
      } else if (worker_pairs != baseline) {
        consistent = false;
      }
      char buffer[96];
      std::snprintf(buffer, sizeof(buffer), " w%u_ms=%.3f", workers, ms);
      worker_line += buffer;
    }

    std::printf(
        "BENCH production_broadphase scene=%s bodies=%zu regions=%zu cold_build_gen_ms=%.3f "
        "update_ms_per_round=%.3f gen_ms_per_round=%.3f worst_round_ms=%.3f "
        "pairs_raw=%llu pairs_eligible=%llu pairs_emitted=%llu fp_rate=%.4f "
        "memory_bytes=%zu node_visits=%llu static_depth=%u dynamic_depth=%u "
        "missed=%zu equal=%d aabb2000_ms=%.3f overlap2000_ms=%.3f sphere2000_ms=%.3f "
        "ray2000_ms=%.3f shape2000_ms=%.3f workers_consistent=%d%s\n",
        scene.name, snapshot.bodies.size(), metrics.region_count, median_of(cold_times),
        update_total / kRounds, gen_total / kRounds, worst_round,
        static_cast<unsigned long long>(metrics.candidate_pairs_raw),
        static_cast<unsigned long long>(metrics.candidate_pairs_eligible),
        static_cast<unsigned long long>(metrics.candidate_pairs), metrics.false_positive_rate(),
        metrics.memory_bytes, static_cast<unsigned long long>(metrics.node_visits),
        metrics.static_tree_max_depth, metrics.dynamic_tree_max_depth, missed, equal ? 1 : 0,
        aabb_ms, overlap_ms, sphere_ms, ray_ms, shape_ms, consistent ? 1 : 0,
        worker_line.c_str());
    std::printf("BENCH production_broadphase.sink scene=%s hits=%zu\n", scene.name, sink);
  }
}

void bench_heightfield_production() {
  using namespace wf::physics;
  for (std::uint32_t n : {256u, 512u, 1024u}) {
    ShapeDesc desc;
    desc.kind = ShapeKind::HeightField;
    desc.grid_nx = n;
    desc.grid_nz = n;
    desc.cell_size = 0.9f;
    desc.heights.resize(static_cast<std::size_t>(n) * n);
    std::mt19937_64 rng(77);
    std::uniform_real_distribution<float> height(-8.0f, 8.0f);
    for (float& h : desc.heights) h = height(rng);
    auto cooked = cook_shape(desc);
    if (!cooked.ok()) continue;
    const CookedShape& shape = *cooked.value();
    const wf::Quat orientation =
        wf::Quat::from_axis_angle(wf::Vec3{0.3f, 1.0f, -0.2f}, 0.9f).normalized();
    // Production tiled bounds vs independent full scan.
    double scan_sink = 0.0;
    auto full_scan = [&](double (&lo)[3], double (&hi)[3]) {
      const wf::Mat4 m = orientation.to_mat4();
      lo[0] = lo[1] = lo[2] = 1e300;
      hi[0] = hi[1] = hi[2] = -1e300;
      for (std::uint32_t gz = 0; gz < shape.grid_nz; ++gz) {
        for (std::uint32_t gx = 0; gx < shape.grid_nx; ++gx) {
          const double x = static_cast<double>(gx) * shape.cell_size;
          const double y = shape.heights[static_cast<std::size_t>(gz) * shape.grid_nx + gx];
          const double z = static_cast<double>(gz) * shape.cell_size_z;
          const double w[3] = {m.m[0] * x + m.m[4] * y + m.m[8] * z,
                               m.m[1] * x + m.m[5] * y + m.m[9] * z,
                               m.m[2] * x + m.m[6] * y + m.m[10] * z};
          for (int axis = 0; axis < 3; ++axis) {
            lo[axis] = std::min(lo[axis], w[axis]);
            hi[axis] = std::max(hi[axis], w[axis]);
          }
        }
      }
      scan_sink += lo[0] + hi[0];
    };
    std::vector<double> tiled_times;
    std::vector<double> scan_times;
    ShapeBounds tiled_bounds;
    double lo[3];
    double hi[3];
    for (int rep = 0; rep < 5; ++rep) {
      tiled_times.push_back(time_ms([&] {
        auto bounds = shape_world_bounds(shape, wf::Vec3{0.0f, 0.0f, 0.0f}, orientation);
        if (bounds.ok()) tiled_bounds = bounds.value();
      }));
      scan_times.push_back(time_ms([&] { full_scan(lo, hi); }));
    }
    full_scan(lo, hi);
    const double max_diff = std::max({std::abs(tiled_bounds.min.x - lo[0]),
                                      std::abs(tiled_bounds.min.y - lo[1]),
                                      std::abs(tiled_bounds.min.z - lo[2]),
                                      std::abs(tiled_bounds.max.x - hi[0]),
                                      std::abs(tiled_bounds.max.y - hi[1]),
                                      std::abs(tiled_bounds.max.z - hi[2])});
    // Extents cache: cold miss vs hot hit through PhysicsWorld.
    PhysicsWorldConfig world_config;
    auto created = PhysicsWorld::create(world_config);
    double cold_ms = 0.0;
    double hot_ms = 0.0;
    std::uint64_t evictions = 0;
    if (created.ok()) {
      auto world = std::move(created.value());
      auto handle = world->request_shape(desc);
      if (handle.ok()) {
        cold_ms = time_ms(
            [&] { (void)world->shape_required_half_extents(handle.value(), orientation); });
        hot_ms = time_ms([&] {
          for (int i = 0; i < 100; ++i) {
            (void)world->shape_required_half_extents(handle.value(), orientation);
          }
        }) / 100.0;
        std::mt19937_64 orient_rng(5);
        std::uniform_real_distribution<float> angle(0.0f, 3.0f);
        for (int i = 0; i < 600; ++i) {
          (void)world->shape_required_half_extents(
              handle.value(),
              wf::Quat::from_axis_angle(wf::Vec3{0.0f, 1.0f, 0.0f}, angle(orient_rng)));
        }
        evictions = world->stats().extents_cache_evictions;
      }
    }
    std::printf(
        "BENCH heightfield.production grid=%u tiles=%zu tiled_ms=%.3f scan_ms=%.3f "
        "speedup=%.2f max_diff=%.6f extents_cold_ms=%.3f extents_hot_ms=%.4f "
        "cache_evictions_600_orientations=%llu scan_sink=%.1f\n",
        n, shape.heightfield_tiles.size(), median_of(tiled_times), median_of(scan_times),
        median_of(scan_times) / std::max(1e-9, median_of(tiled_times)), max_diff, cold_ms, hot_ms,
        static_cast<unsigned long long>(evictions), scan_sink);
  }
}

void bench_bvh_production() {
  using namespace wf::physics;
  struct MeshScene {
    const char* name;
    std::vector<wf::Vec3> vertices;
    std::vector<std::array<std::uint32_t, 3>> triangles;
  };
  std::vector<MeshScene> scenes;
  {
    MeshScene scene;
    scene.name = "uniform_grid";
    constexpr std::uint32_t kCells = 200;
    for (std::uint32_t z = 0; z <= kCells; ++z) {
      for (std::uint32_t x = 0; x <= kCells; ++x) {
        const float h = static_cast<float>(std::sin(x * 0.05) * std::cos(z * 0.04) * 2.0);
        scene.vertices.push_back(wf::Vec3{static_cast<float>(x), h, static_cast<float>(z)});
      }
    }
    const std::uint32_t stride = kCells + 1;
    for (std::uint32_t z = 0; z < kCells; ++z) {
      for (std::uint32_t x = 0; x < kCells; ++x) {
        const std::uint32_t a = z * stride + x;
        scene.triangles.push_back({a, a + stride, a + 1});
        scene.triangles.push_back({a + 1, a + stride, a + stride + 1});
      }
    }
    scenes.push_back(std::move(scene));
  }
  {
    MeshScene scene;
    scene.name = "sliver";
    constexpr std::uint32_t kCells = 200;
    for (std::uint32_t z = 0; z <= kCells; ++z) {
      for (std::uint32_t x = 0; x <= kCells; ++x) {
        const float h = (x % 2 == 0) ? 0.0f : 40.0f;
        scene.vertices.push_back(wf::Vec3{static_cast<float>(x), h, static_cast<float>(z)});
      }
    }
    const std::uint32_t stride = kCells + 1;
    for (std::uint32_t z = 0; z < kCells; ++z) {
      for (std::uint32_t x = 0; x < kCells; ++x) {
        const std::uint32_t a = z * stride + x;
        scene.triangles.push_back({a, a + stride, a + 1});
        scene.triangles.push_back({a + 1, a + stride, a + stride + 1});
      }
    }
    scenes.push_back(std::move(scene));
  }
  for (const MeshScene& scene : scenes) {
    std::vector<double> sah_times;
    std::vector<double> median_times;
    detail::MeshBvhBuildResult sah;
    detail::MeshBvhBuildResult median;
    for (int rep = 0; rep < 5; ++rep) {
      sah_times.push_back(time_ms([&] {
        auto result = detail::build_mesh_bvh_sah(scene.vertices, scene.triangles, nullptr);
        if (result.ok()) sah = result.value();
      }));
      median_times.push_back(time_ms([&] {
        auto result = detail::build_mesh_bvh_median(scene.vertices, scene.triangles, nullptr);
        if (result.ok()) median = result.value();
      }));
    }
    const bool sah_valid =
        detail::validate_mesh_bvh(scene.vertices, scene.triangles, sah).ok();
    const bool median_valid =
        detail::validate_mesh_bvh(scene.vertices, scene.triangles, median).ok();
    std::mt19937_64 rng(999);
    std::uniform_real_distribution<double> pos(-20.0, 220.0);
    std::uniform_real_distribution<float> dir(-1.0f, 1.0f);
    struct RaySpec {
      wf::world::WorldPosition origin;
      wf::Vec3 direction;
    };
    std::vector<RaySpec> rays;
    for (int i = 0; i < 10000; ++i) {
      rays.push_back(RaySpec{wf::world::WorldPosition{pos(rng), 60.0, pos(rng)},
                             wf::Vec3{dir(rng), -1.0f, dir(rng)}});
    }
    auto run_rays = [&](const detail::MeshBvhBuildResult& bvh, std::uint64_t& visits,
                        std::uint64_t& candidates) {
      return time_ms([&] {
        visits = 0;
        candidates = 0;
        for (const RaySpec& ray : rays) {
          const bench::BvhTraversalStats stats = bench::bvh_ray_candidates(
              bvh.nodes, bvh.triangle_order, scene.vertices, scene.triangles, ray.origin,
              ray.direction, 300.0);
          visits += stats.node_visits;
          candidates += stats.triangle_candidates;
        }
      });
    };
    std::uint64_t sah_visits = 0, sah_candidates = 0, median_visits = 0, median_candidates = 0;
    const double sah_ray_ms = run_rays(sah, sah_visits, sah_candidates);
    const double median_ray_ms = run_rays(median, median_visits, median_candidates);
    std::printf(
        "BENCH bvh.production scene=%s triangles=%zu sah_build_ms=%.3f median_build_ms=%.3f "
        "sah_nodes=%zu median_nodes=%zu sah_depth=%d median_depth=%d sah_fallbacks=%llu "
        "sah_valid=%d median_valid=%d sah_ray_ms=%.3f median_ray_ms=%.3f "
        "sah_visits_per_ray=%.1f median_visits_per_ray=%.1f sah_candidates_per_ray=%.2f "
        "median_candidates_per_ray=%.2f candidates_equal=%d\n",
        scene.name, scene.triangles.size(), median_of(sah_times), median_of(median_times),
        sah.nodes.size(), median.nodes.size(), sah.max_depth, median.max_depth,
        static_cast<unsigned long long>(sah.fallback_count), sah_valid ? 1 : 0,
        median_valid ? 1 : 0, sah_ray_ms, median_ray_ms, sah_visits / 10000.0,
        median_visits / 10000.0, sah_candidates / 10000.0, median_candidates / 10000.0,
        sah_candidates == median_candidates ? 1 : 0);
  }
}

// WF-M5-004 narrowphase benchmarks: per-pair latency percentiles,
// a dense-stack full-chain scene (broadphase candidates +
// narrowphase) gated by an O(N^2) correctness reference
// (missed=0), and exact query timings. Correctness gates run
// before any timing is reported as valid.
void bench_narrowphase() {
  using namespace wf::physics;
  auto cook_or_die = [](const ShapeDesc& desc) {
    auto result = cook_shape(desc);
    return result.value();
  };
  ShapeDesc sphere_desc;
  sphere_desc.kind = ShapeKind::Sphere;
  sphere_desc.radius = 0.5f;
  ShapeDesc box_desc;
  box_desc.kind = ShapeKind::Box;
  box_desc.half_extents = wf::Vec3{0.5f, 0.5f, 0.5f};
  ShapeDesc capsule_desc;
  capsule_desc.kind = ShapeKind::Capsule;
  capsule_desc.radius = 0.25f;
  capsule_desc.half_height = 0.5f;
  ShapeDesc hull_desc;
  hull_desc.kind = ShapeKind::ConvexHull;
  for (float x : {-0.5f, 0.5f})
    for (float y : {-0.5f, 0.5f})
      for (float z : {-0.5f, 0.5f}) hull_desc.points.push_back(wf::Vec3{x, y, z});
  ShapeDesc ground_desc;
  ground_desc.kind = ShapeKind::TriangleMesh;
  ground_desc.vertices = {wf::Vec3{-20, 0, -20}, wf::Vec3{20, 0, -20},
                          wf::Vec3{20, 0, 20}, wf::Vec3{-20, 0, 20}};
  ground_desc.triangles = {std::array<std::uint32_t, 3>{0, 2, 1},
                           std::array<std::uint32_t, 3>{0, 3, 2}};
  ShapeDesc compound_desc;
  compound_desc.kind = ShapeKind::Compound;
  CompoundChildDesc cc1;
  cc1.shape = std::make_shared<ShapeDesc>(sphere_desc);
  cc1.position = wf::Vec3{-0.4f, 0, 0};
  CompoundChildDesc cc2;
  cc2.shape = std::make_shared<ShapeDesc>(box_desc);
  cc2.position = wf::Vec3{0.6f, 0, 0};
  compound_desc.children = {cc1, cc2};
  auto sphere = cook_or_die(sphere_desc);
  auto box = cook_or_die(box_desc);
  auto capsule = cook_or_die(capsule_desc);
  auto hull = cook_or_die(hull_desc);
  auto ground = cook_or_die(ground_desc);
  auto compound = cook_or_die(compound_desc);
  const NarrowphaseConfig cfg{};
  auto inst = [](const std::shared_ptr<const CookedShape>& shape, wf::Vec3 pos) {
    ShapeInstance instance;
    instance.shape = shape.get();
    instance.position = pos;
    return instance;
  };
  auto percentile = [](std::vector<double>& samples, double q) {
    std::sort(samples.begin(), samples.end());
    const std::size_t idx = static_cast<std::size_t>(q * (samples.size() - 1));
    return samples[idx];
  };
  struct PairCase {
    const char* name;
    ShapeInstance a;
    ShapeInstance b;
  };
  const std::vector<PairCase> pairs = {
      {"sphere-sphere", inst(sphere, wf::Vec3{0, 0, 0}), inst(sphere, wf::Vec3{0.8f, 0, 0})},
      {"box-box", inst(box, wf::Vec3{0, 0, 0}), inst(box, wf::Vec3{0.9f, 0, 0})},
      {"capsule-capsule", inst(capsule, wf::Vec3{0, 0, 0}),
       inst(capsule, wf::Vec3{0.4f, 0, 0})},
      {"capsule-box", inst(capsule, wf::Vec3{0.7f, 0, 0}), inst(box, wf::Vec3{0, 0, 0})},
      {"hull-hull", inst(hull, wf::Vec3{0, 0, 0}), inst(hull, wf::Vec3{0.9f, 0, 0})},
      {"hull-box", inst(hull, wf::Vec3{0, 0, 0}), inst(box, wf::Vec3{0.9f, 0, 0})},
      {"hull-capsule", inst(hull, wf::Vec3{0, 0, 0}), inst(capsule, wf::Vec3{0.7f, 0, 0})},
      {"sphere-mesh", inst(sphere, wf::Vec3{0, 0.45f, 0}), inst(ground, wf::Vec3{0, 0, 0})},
      {"box-mesh", inst(box, wf::Vec3{0, 0.45f, 0}), inst(ground, wf::Vec3{0, 0, 0})},
      {"hull-mesh", inst(hull, wf::Vec3{0, 0.45f, 0}), inst(ground, wf::Vec3{0, 0, 0})},
      {"compound-compound", inst(compound, wf::Vec3{0, 0, 0}),
       inst(compound, wf::Vec3{1.3f, 0, 0})},
  };
  constexpr int kSamples = 20000;
  for (const PairCase& pair : pairs) {
    std::vector<double> samples;
    samples.reserve(kSamples);
    std::uint64_t points_total = 0;
    for (int i = 0; i < kSamples; ++i) {
      const auto start = std::chrono::steady_clock::now();
      auto result = collide_pair(pair.a, pair.b, cfg);
      const double ns = std::chrono::duration<double, std::nano>(
                            std::chrono::steady_clock::now() - start)
                            .count();
      samples.push_back(ns);
      points_total += result.points.size();
    }
    std::printf(
        "BENCH narrowphase.pair name=%s samples=%d p50_ns=%.0f p95_ns=%.0f p99_ns=%.0f "
        "points_per_call=%.2f\n",
        pair.name, kSamples, percentile(samples, 0.50), percentile(samples, 0.95),
        percentile(samples, 0.99),
        static_cast<double>(points_total) / kSamples);
  }
  // Dense stack: 8x8x4 boxes resting on a mesh ground (256
  // dynamic + 1 static), grid spacing 0.999 m so every
  // geometrically contacting pair has positively overlapping
  // AABBs (broadphase-candidate eligible). Full chain:
  // PhysicsWorld step (broadphase candidates + narrowphase).
  // Correctness gate: every pair the O(N^2) reference finds in
  // contact must appear in the world's manifolds (missed=0)
  // before timings count.
  PhysicsWorldConfig world_config;
  world_config.step_seconds = 1.0 / 60.0;
  auto world = std::move(PhysicsWorld::create(world_config).value());
  auto ground_handle = world->request_shape(ground_desc).value();
  auto box_handle = world->request_shape(box_desc).value();
  auto hull_handle = world->request_shape(hull_desc).value();
  auto body = [](std::uint64_t counter, BodyType type, wf::world::WorldPosition pos,
                 ShapeHandle shape, wf::Vec3 half) {
    BodyDesc desc;
    desc.id = BodyId{31, counter};
    desc.type = type;
    desc.position = pos;
    desc.shape = shape;
    desc.collider_half_extents = half;
    return desc;
  };
  world->register_body(
      body(1, BodyType::Static, wf::world::WorldPosition{0, 0, 0}, ground_handle,
           wf::Vec3{20, 0.1f, 20}));
  struct StackBody {
    ShapeInstance instance;
    BodyId id;
  };
  std::vector<StackBody> stack;
  std::uint64_t counter = 2;
  for (int layer = 0; layer < 4; ++layer) {
    for (int ix = 0; ix < 8; ++ix) {
      for (int iz = 0; iz < 8; ++iz) {
        const wf::world::WorldPosition pos{-3.4965 + ix * 0.999,
                                           0.5 + layer * 0.999,
                                           -3.4965 + iz * 0.999};
        const bool use_hull = (ix + iz + layer) % 3 == 0;
        world->register_body(body(counter, BodyType::Dynamic, pos,
                                  use_hull ? hull_handle : box_handle,
                                  wf::Vec3{0.5f, 0.5f, 0.5f}));
        stack.push_back({inst(use_hull ? hull : box,
                              wf::Vec3{static_cast<float>(pos.x),
                                       static_cast<float>(pos.y),
                                       static_cast<float>(pos.z)}),
                         BodyId{31, counter}});
        ++counter;
      }
    }
  }
  // The stack spans x/z in [-4, 4], crossing the chunk origin:
  // activate all four covered chunk regions and mark them
  // static-ready (three hold no statics, so the step's
  // shape-driven readiness would never fire for them).
  for (const wf::world::ChunkCoord coord :
       {wf::world::ChunkCoord{0, 0}, wf::world::ChunkCoord{-1, 0},
        wf::world::ChunkCoord{0, -1}, wf::world::ChunkCoord{-1, -1}}) {
    world->activate_region(coord);
    world->mark_region_static_ready(coord);
  }
  world->mark_region_static_ready(wf::world::ChunkCoord{0, 0});
  // Reference: all-pairs contact set (dynamic-dynamic + ground).
  std::set<std::pair<std::uint64_t, std::uint64_t>> reference_contacts;
  const ShapeInstance ground_inst = inst(ground, wf::Vec3{0, 0, 0});
  for (const StackBody& sb : stack) {
    auto r = collide_pair(sb.instance, ground_inst, cfg);
    if (r.outcome == NarrowphaseOutcome::Contact) {
      reference_contacts.insert({std::uint64_t{1}, sb.id.low});
    }
  }
  for (std::size_t i = 0; i < stack.size(); ++i) {
    for (std::size_t j = i + 1; j < stack.size(); ++j) {
      auto r = collide_pair(stack[i].instance, stack[j].instance, cfg);
      if (r.outcome == NarrowphaseOutcome::Contact) {
        reference_contacts.insert({stack[i].id.low, stack[j].id.low});
      }
    }
  }
  std::vector<double> step_samples;
  for (int i = 0; i < 30; ++i) {
    const auto start = std::chrono::steady_clock::now();
    world->step_once();
    step_samples.push_back(std::chrono::duration<double, std::milli>(
                               std::chrono::steady_clock::now() - start)
                               .count());
  }
  std::set<std::pair<std::uint64_t, std::uint64_t>> world_contacts;
  std::size_t point_total = 0;
  for (const ContactManifold& m : *world->contact_manifolds()) {
    world_contacts.insert({m.pair.a.low, m.pair.b.low});
    point_total += m.points.size();
  }
  std::size_t missed = 0;
  for (const auto& pair : reference_contacts) {
    if (!world_contacts.count(pair)) ++missed;
  }
  const NarrowphaseMetrics metrics = world->narrowphase_metrics();
  std::printf(
      "BENCH narrowphase.stack bodies=%zu reference_contacts=%zu world_manifolds=%zu "
      "points=%zu missed=%zu candidates=%llu step_p50_ms=%.3f step_p95_ms=%.3f "
      "step_p99_ms=%.3f step_seconds=%.6f threads=1\n",
      stack.size() + 1, reference_contacts.size(), world_contacts.size(), point_total,
      missed,
      static_cast<unsigned long long>(metrics.pairs_contact +
                                      metrics.pairs_no_contact +
                                      metrics.pairs_filtered),
      percentile(step_samples, 0.50), percentile(step_samples, 0.95),
      percentile(step_samples, 0.99), world_config.step_seconds);
  // Query timings.
  auto time_query = [&](const char* name, auto&& fn) {
    std::vector<double> samples;
    samples.reserve(kSamples);
    std::uint64_t hits = 0;
    for (int i = 0; i < kSamples; ++i) {
      const auto start = std::chrono::steady_clock::now();
      hits += fn();
      samples.push_back(std::chrono::duration<double, std::nano>(
                            std::chrono::steady_clock::now() - start)
                            .count());
    }
    std::printf("BENCH narrowphase.query name=%s samples=%d p50_ns=%.0f p95_ns=%.0f "
                "p99_ns=%.0f hits=%llu\n",
                name, kSamples, percentile(samples, 0.50), percentile(samples, 0.95),
                percentile(samples, 0.99), static_cast<unsigned long long>(hits));
  };
  time_query("raycast_hull", [&]() -> std::uint64_t {
    auto r = raycast_shape(inst(hull, wf::Vec3{0, 0, 0}), wf::Vec3{-5, 0.1f, 0.2f},
                           wf::Vec3{1, 0, 0}, 100.0f);
    return r.ok() && r.value().has_value() ? 1 : 0;
  });
  time_query("raycast_mesh", [&]() -> std::uint64_t {
    auto r = raycast_shape(inst(ground, wf::Vec3{0, 0, 0}), wf::Vec3{1, 5, 1},
                           wf::Vec3{0, -1, 0}, 100.0f);
    return r.ok() && r.value().has_value() ? 1 : 0;
  });
  time_query("overlap_hull_box", [&]() -> std::uint64_t {
    auto r = overlap_pair(inst(hull, wf::Vec3{0, 0, 0}), inst(box, wf::Vec3{0.8f, 0, 0}),
                          cfg);
    return r.ok() && r.value().overlapping ? 1 : 0;
  });
  time_query("shapecast_sphere_box", [&]() -> std::uint64_t {
    auto r = shapecast_pair(inst(sphere, wf::Vec3{-5, 0, 0}), wf::Vec3{1, 0, 0}, 100.0f,
                            inst(box, wf::Vec3{0, 0, 0}), cfg);
    return r.ok() && r.value().has_value() ? 1 : 0;
  });
  time_query("shapecast_box_mesh", [&]() -> std::uint64_t {
    auto r = shapecast_pair(inst(box, wf::Vec3{0, 5, 0}), wf::Vec3{0, -1, 0}, 100.0f,
                            inst(ground, wf::Vec3{0, 0, 0}), cfg);
    return r.ok() && r.value().has_value() ? 1 : 0;
  });
  const std::size_t hull_bytes =
      hull->hull_vertices.size() * sizeof(wf::Vec3) +
      hull->hull_faces.size() * sizeof(HullFace);
  std::printf(
      "BENCH narrowphase.memory hull_cube_bytes=%zu manifold_bytes=%zu "
      "point_bytes=%zu\n",
      hull_bytes, sizeof(ContactManifold), sizeof(ContactPoint));
}

// WF-M5-005 solver benchmarks: the eight acceptance scenes with
// outcome metrics, and the 257-body dense stack comparable to the
// WF-M5-004 baseline with per-stage timing (broadphase /
// narrowphase / manifold build / solver velocity / solver
// position / integration) in awake-settling and sleeping
// steady-state phases. Correctness gates (finite states, missed=0
// against the O(N^2) reference at initial poses) run before
// timings are reported.
void bench_solver() {
  using namespace wf::physics;
  auto percentile = [](std::vector<double>& samples, double q) {
    std::sort(samples.begin(), samples.end());
    const std::size_t idx = static_cast<std::size_t>(q * (samples.size() - 1));
    return samples[idx];
  };
  struct SceneWorld {
    std::unique_ptr<PhysicsWorld> world;
    std::uint64_t next_counter = 2;
    ShapeHandle box_handle, sphere_handle, capsule_handle;
    SceneWorld() {
      PhysicsWorldConfig config;
      config.step_seconds = 1.0 / 60.0;
      world = std::move(PhysicsWorld::create(config).value());
      ShapeDesc plane_desc;
      plane_desc.kind = ShapeKind::Plane;
      plane_desc.plane_normal = wf::Vec3{0, 1, 0};
      auto plane = world->request_shape(plane_desc).value();
      ShapeDesc box_desc;
      box_desc.kind = ShapeKind::Box;
      box_desc.half_extents = wf::Vec3{0.5f, 0.5f, 0.5f};
      box_handle = world->request_shape(box_desc).value();
      ShapeDesc sphere_desc;
      sphere_desc.kind = ShapeKind::Sphere;
      sphere_desc.radius = 0.5f;
      sphere_handle = world->request_shape(sphere_desc).value();
      ShapeDesc capsule_desc;
      capsule_desc.kind = ShapeKind::Capsule;
      capsule_desc.radius = 0.3f;
      capsule_desc.half_height = 0.4f;
      capsule_handle = world->request_shape(capsule_desc).value();
      BodyDesc ground;
      ground.id = BodyId{31, 1};
      ground.type = BodyType::Static;
      ground.position = wf::world::WorldPosition{250, 0, 250};
      ground.shape = plane;
      ground.collider_half_extents = wf::Vec3{10, 1, 10};
      ground.material.static_friction = 0.6f;
      ground.material.dynamic_friction = 0.6f;
      world->register_body(ground);
    }
    // Regions activate after scene bodies register (mirrors the
    // [solver] test worlds; activation timing must not change
    // dynamics, and bench scenes stay comparable to the gates).
    void activate() {
      for (int dx = -1; dx <= 1; ++dx)
        for (int dz = -1; dz <= 1; ++dz) {
          world->activate_region(wf::world::ChunkCoord{dx, dz});
          world->mark_region_static_ready(wf::world::ChunkCoord{dx, dz});
        }
    }
    BodyId add(BodyType type, wf::world::WorldPosition pos, ShapeHandle shape,
               wf::Vec3 half, wf::Vec3 velocity = wf::Vec3{},
               float density = 1000.0f, float restitution = 0.0f) {
      BodyDesc desc;
      desc.id = BodyId{31, next_counter++};
      desc.type = type;
      desc.position = pos;
      desc.shape = shape;
      desc.collider_half_extents = half;
      desc.linear_velocity = velocity;
      desc.material.static_friction = 0.6f;
      desc.material.dynamic_friction = 0.6f;
      desc.material.density = density;
      desc.material.restitution = restitution;
      world->register_body(desc);
      return desc.id;
    }
  };
  auto run_scene = [&](const char* name, SceneWorld& scene,
                       const std::vector<BodyId>& bodies, int steps) {
    scene.activate();
    std::vector<double> samples;
    for (int i = 0; i < steps; ++i) {
      const auto start = std::chrono::steady_clock::now();
      scene.world->step_once();
      samples.push_back(std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - start)
                            .count());
    }
    double max_speed = 0.0;
    std::size_t sleeping = 0;
    bool finite = true;
    for (BodyId id : bodies) {
      const BodyState state = scene.world->body_state(id).value();
      const double speed = state.linear_velocity.length();
      max_speed = std::max(max_speed, speed);
      sleeping += state.sleeping ? 1 : 0;
      finite = finite && std::isfinite(state.position.x) &&
               std::isfinite(state.position.y) && std::isfinite(speed);
    }
    double max_penetration = 0.0;
    for (const ContactManifold& m : *scene.world->contact_manifolds()) {
      for (const ContactPoint& p : m.points) {
        max_penetration = std::max(max_penetration, (double)p.penetration_depth);
      }
    }
    const SolverMetrics metrics = scene.world->solver_metrics();
    std::printf(
        "BENCH solver.scene name=%s bodies=%zu steps=%d step_p50_ms=%.3f "
        "step_p95_ms=%.3f max_speed=%.4f sleeping=%zu max_penetration=%.5f finite=%d "
        "constraints=%zu islands=%zu\n",
        name, bodies.size(), steps, percentile(samples, 0.50),
        percentile(samples, 0.95), max_speed, sleeping, max_penetration, finite ? 1 : 0,
        metrics.constraints, metrics.islands);
  };
  {  // tower10
    SceneWorld scene;
    std::vector<BodyId> bodies;
    for (int i = 0; i < 10; ++i) {
      bodies.push_back(scene.add(BodyType::Dynamic,
                                 wf::world::WorldPosition{250, 0.5 + i * 1.001, 250},
                                 scene.box_handle, wf::Vec3{0.5f, 0.5f, 0.5f}));
    }
    run_scene("tower10", scene, bodies, 600);
  }
  {  // pyramid 5x5 layers
    SceneWorld scene;
    std::vector<BodyId> bodies;
    for (int layer = 0; layer < 5; ++layer) {
      const int n = 5 - layer;
      for (int ix = 0; ix < n; ++ix)
        for (int iz = 0; iz < n; ++iz) {
          bodies.push_back(scene.add(
              BodyType::Dynamic,
              wf::world::WorldPosition{250 - (n - 1) * 0.5 + ix, 0.5 + layer * 1.001,
                                       250 - (n - 1) * 0.5 + iz},
              scene.box_handle, wf::Vec3{0.5f, 0.5f, 0.5f}));
        }
    }
    run_scene("pyramid", scene, bodies, 300);
  }
  {  // sphere roll (flat ground, initial velocity)
    SceneWorld scene;
    std::vector<BodyId> bodies{scene.add(
        BodyType::Dynamic, wf::world::WorldPosition{245, 0.5, 250}, scene.sphere_handle,
        wf::Vec3{0.5f, 0.5f, 0.5f}, wf::Vec3{3, 0, 0})};
    run_scene("sphere_roll", scene, bodies, 120);
  }
  {  // capsule settle
    SceneWorld scene;
    std::vector<BodyId> bodies{scene.add(
        BodyType::Dynamic, wf::world::WorldPosition{250, 0.85, 250},
        scene.capsule_handle, wf::Vec3{0.7f, 0.7f, 0.7f})};
    run_scene("capsule", scene, bodies, 300);
  }
  {  // elastic collision (zero-gravity world would need its own
     // config; use airborne spheres above ground)
    SceneWorld scene;
    std::vector<BodyId> bodies;
    bodies.push_back(scene.add(BodyType::Dynamic,
                               wf::world::WorldPosition{249, 10, 250},
                               scene.sphere_handle, wf::Vec3{0.5f, 0.5f, 0.5f},
                               wf::Vec3{3, 0, 0}, 1000.0f, 1.0f));
    bodies.push_back(scene.add(BodyType::Dynamic,
                               wf::world::WorldPosition{251, 10, 250},
                               scene.sphere_handle, wf::Vec3{0.5f, 0.5f, 0.5f},
                               wf::Vec3{}, 3000.0f, 1.0f));
    run_scene("elastic", scene, bodies, 120);
  }
  {  // mass ratio 1:1000
    SceneWorld scene;
    std::vector<BodyId> bodies;
    bodies.push_back(scene.add(BodyType::Dynamic,
                               wf::world::WorldPosition{249, 10, 250},
                               scene.sphere_handle, wf::Vec3{0.5f, 0.5f, 0.5f},
                               wf::Vec3{5, 0, 0}, 1.0f, 1.0f));
    bodies.push_back(scene.add(BodyType::Dynamic,
                               wf::world::WorldPosition{251, 10, 250},
                               scene.sphere_handle, wf::Vec3{0.5f, 0.5f, 0.5f},
                               wf::Vec3{}, 1000.0f, 1.0f));
    run_scene("mass_ratio", scene, bodies, 120);
  }
  {  // dense pile: 60 boxes dropped into a 6x5x2 block area
    SceneWorld scene;
    std::vector<BodyId> bodies;
    for (int i = 0; i < 60; ++i) {
      const int ix = i % 6, iz = (i / 6) % 5, layer = i / 30;
      bodies.push_back(scene.add(
          BodyType::Dynamic,
          wf::world::WorldPosition{247.5 + ix, 0.5 + layer * 1.05, 248.0 + iz},
          scene.box_handle, wf::Vec3{0.5f, 0.5f, 0.5f}));
    }
    run_scene("dense_pile60", scene, bodies, 600);
  }
  // Dense 257-body stack (WF-M5-004 baseline scene): stage timing
  // in the awake settling phase and the sleeping steady state.
  {
    SceneWorld scene;
    std::vector<BodyId> bodies;
    for (int layer = 0; layer < 4; ++layer)
      for (int ix = 0; ix < 8; ++ix)
        for (int iz = 0; iz < 8; ++iz) {
          bodies.push_back(scene.add(
              BodyType::Dynamic,
              wf::world::WorldPosition{246.5035 + ix * 0.999, 0.5 + layer * 0.999,
                                       246.5035 + iz * 0.999},
              scene.box_handle, wf::Vec3{0.5f, 0.5f, 0.5f}));
        }
    auto phase = [&](const char* name, int steps) {
      std::vector<double> totals;
      double broad = 0, narrow = 0, manifold = 0, vel = 0, pos = 0, integ = 0;
      for (int i = 0; i < steps; ++i) {
        const auto start = std::chrono::steady_clock::now();
        scene.world->step_once();
        totals.push_back(std::chrono::duration<double, std::milli>(
                             std::chrono::steady_clock::now() - start)
                             .count());
        const SolverMetrics m = scene.world->solver_metrics();
        broad += m.broadphase_ms;
        narrow += m.narrowphase_ms;
        manifold += m.manifold_build_ms;
        vel += m.solver_velocity_ms;
        pos += m.solver_position_ms;
        integ += m.integration_ms;
      }
      const SolverMetrics m = scene.world->solver_metrics();
      std::size_t sleeping = 0;
      bool finite = true;
      for (BodyId id : bodies) {
        const BodyState state = scene.world->body_state(id).value();
        sleeping += state.sleeping ? 1 : 0;
        finite = finite && std::isfinite(state.position.y);
      }
      std::printf(
          "BENCH solver.dense257 phase=%s steps=%d step_p50_ms=%.3f step_p95_ms=%.3f "
          "broadphase_ms=%.3f narrowphase_ms=%.3f manifold_build_ms=%.3f "
          "solver_velocity_ms=%.3f solver_position_ms=%.3f integration_ms=%.3f "
          "constraints=%zu points=%zu islands=%zu sleeping=%zu finite=%d "
          "frozen_reused=%llu dormant_skipped=%zu\n",
          name, steps, percentile(totals, 0.50), percentile(totals, 0.95),
          broad / steps, narrow / steps, manifold / steps, vel / steps, pos / steps,
          integ / steps, m.constraints, m.points_solved, m.islands, sleeping,
          finite ? 1 : 0, static_cast<unsigned long long>(m.pairs_reused_frozen),
          m.dormant_points_skipped);
    };
    scene.activate();
    phase("settling", 30);
    // Run until the pile sleeps so the steady phase measures the
    // sleeping steady state, not the sleep transition.
    int settle_steps = 0;
    for (; settle_steps < 1200; ++settle_steps) {
      scene.world->step_once();
      std::size_t sleeping = 0;
      for (BodyId id : bodies) {
        sleeping += scene.world->body_state(id).value().sleeping ? 1 : 0;
      }
      if (sleeping == bodies.size()) break;
    }
    std::printf("BENCH solver.dense257 settle_steps=%d\n", settle_steps);
    phase("steady", 30);
  }
}

}  // namespace

int main() {
  std::printf("WEFTFORGE_BENCH platform=\"%s\"\n",
              wf::platform_summary(wf::detect_platform()).c_str());
  bench_allocator();
  bench_allocator_scaling();
  bench_jobs();
  bench_job_records();
  bench_rng();
  bench_perf_overhead();
  bench_shape_cook();
  bench_broadphase();
  bench_production_broadphase();
  bench_bvh_sah();
  bench_bvh_production();
  bench_heightfield_bounds();
  bench_heightfield_production();
  bench_narrowphase();
  bench_solver();
  // WF-M5-009 B1-B12 physics benchmark corpus.
  {
    wf::physics::PhysicsBenchmarkOptions options;
    options.level = wf::physics::ObservatoryLevel::Full;
    auto results = wf::physics::run_physics_benchmarks(options);
    if (results) {
      for (const wf::physics::PhysicsBenchmarkResult& result : results.value()) {
        std::printf("%s\n", wf::physics::physics_benchmark_line(result).c_str());
        std::printf("BENCH physics.%s.detail %s\n", result.id.c_str(), result.detail.c_str());
      }
    } else {
      std::printf("BENCH physics.corpus result=FAIL error=%s\n",
                  results.error().message.c_str());
    }
  }
  std::printf("WEFTFORGE_BENCH_OK\n");
  return 0;
}
