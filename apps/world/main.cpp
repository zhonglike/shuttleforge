// WEFTFORGE world viewer: streams a procedural multi-chunk world
// through the multi-center partition, renders it with WEFT FAR
// HORIZON LOD/HLOD, and writes near/mid/far/transition screenshots
// plus per-tier resource statistics. --benchmark runs a deterministic
// scripted camera path and prints reproducible BENCH lines.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/assets/image_io.h"
#include "weftforge/build_info.h"
#include "weftforge/core/allocator.h"
#include "weftforge/core/filesystem.h"
#include "weftforge/render/far_horizon.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/world/observatory.h"
#include "weftforge/world/partition.h"
#include "weftforge/world/world_instance.h"

#include <atomic>
#include <thread>

namespace {

using namespace wf::world;

struct Args {
  std::uint64_t seed = 20261208;
  std::string out_dir = "world_out";
  std::uint32_t width = 960;
  std::uint32_t height = 540;
  double radius = 9000.0;
  bool benchmark = false;
  bool td_review = false;
};

Args parse_args(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    auto next = [&](const char* fallback) { return i + 1 < argc ? argv[++i] : fallback; };
    if (arg == "--seed") args.seed = std::stoull(next("20261208"));
    else if (arg == "--out") args.out_dir = next("world_out");
    else if (arg == "--width") args.width = static_cast<std::uint32_t>(std::stoi(next("960")));
    else if (arg == "--height") args.height = static_cast<std::uint32_t>(std::stoi(next("540")));
    else if (arg == "--radius") args.radius = std::stod(next("9000"));
    else if (arg == "--benchmark") args.benchmark = true;
    else if (arg == "--td-review") args.td_review = true;
  }
  return args;
}

bool settle(wf::JobSystem& jobs, WorldPartition& partition) {
  for (int round = 0; round < 80; ++round) {
    if (!jobs.wait_idle(30.0)) {
      return false;
    }
    partition.poll_completions();
    const PartitionStats stats = partition.stats();
    if (stats.loading == 0 && stats.queue_depth == 0) {
      return true;
    }
    partition.update();
  }
  return partition.stats().loading == 0;
}

wf::Camera make_camera(const FloatingOrigin& origin, const WorldPosition& camera_world,
                       const WorldPosition& target_world) {
  const wf::Vec3 cam = origin.to_render(camera_world);
  const wf::Vec3 target = origin.to_render(target_world);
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

// TD-M1-02 re-review harness: allocator contention under the world
// streaming workload. Pre-registered decision rule: optimize the pool
// only if (a) world allocation demand exceeds 25% of the contended
// pool ceiling, or (b) the contended pool is slower than the system
// allocator at world thread counts. Otherwise close with data.
double bench_allocator_mt(wf::IAllocator& allocator, int threads, std::size_t bytes,
                          int pairs_per_thread) {
  std::atomic<bool> go{false};
  std::vector<std::thread> workers;
  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&] {
      while (!go.load(std::memory_order_acquire)) {
        std::this_thread::yield();
      }
      for (int i = 0; i < pairs_per_thread; ++i) {
        auto ptr = allocator.allocate(bytes, 16);
        if (ptr.ok()) {
          (void)allocator.deallocate(ptr.value(), bytes, 16);
        }
      }
    });
  }
  const auto start = std::chrono::steady_clock::now();
  go.store(true, std::memory_order_release);
  for (auto& worker : workers) worker.join();
  const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start)
                             .count();
  return static_cast<double>(threads) * pairs_per_thread / seconds;
}

int run_td_review(std::uint64_t seed) {
  std::printf("TD_M1_02_REVIEW seed=%llu\n", static_cast<unsigned long long>(seed));
  // 1) Contended ceilings at world thread counts / block sizes.
  double pool_ceiling_4t = 0.0;
  double system_4t = 0.0;
  for (std::size_t block : {256u, 1024u, 4096u}) {
    for (int threads : {1, 4}) {
      wf::PoolAllocator pool(block, static_cast<std::size_t>(threads) * 4096 + 4096);
      const double pool_ops = bench_allocator_mt(pool, threads, block, 100000);
      wf::SystemAllocator system;
      const double system_ops = bench_allocator_mt(system, threads, block, 100000);
      std::printf("BENCH td.pool threads=%d block=%zu pairs_per_sec=%.0f\n", threads, block,
                  pool_ops);
      std::printf("BENCH td.system threads=%d block=%zu pairs_per_sec=%.0f\n", threads, block,
                  system_ops);
      if (threads == 4 && block == 256) {
        pool_ceiling_4t = pool_ops;
        system_4t = system_ops;
      }
    }
  }
  // 2) Real streaming workload: 4 moving centers, 40 steps.
  wf::JobSystem jobs(4);
  jobs.start();
  ProceduralChunkSource source(seed);
  PartitionConfig config;
  config.max_loaded_chunks = 2048;
  config.max_bytes = 512u << 20;
  WorldPartition partition(jobs, source, config);
  const auto start = std::chrono::steady_clock::now();
  for (int step = 0; step < 40; ++step) {
    std::vector<LoadCenter> centers;
    LoadCenter player;
    player.id = 1;
    player.position = WorldPosition{250.0 + step * 300.0, 0.0, 250.0};
    player.velocity = WorldPosition{60.0, 0.0, 0.0};
    player.prediction_seconds = 5.0;
    player.radius_m = 2500.0;
    player.priority = 90;
    centers.push_back(player);
    LoadCenter teammate;
    teammate.id = 2;
    teammate.position = WorldPosition{250.0, 0.0, 4250.0 + step * 100.0};
    teammate.radius_m = 2000.0;
    centers.push_back(teammate);
    LoadCenter vehicle;
    vehicle.id = 3;
    vehicle.position = WorldPosition{6250.0 - step * 150.0, 0.0, 6250.0};
    vehicle.velocity = WorldPosition{-30.0, 0.0, 0.0};
    vehicle.prediction_seconds = 5.0;
    vehicle.radius_m = 2000.0;
    vehicle.priority = 70;
    centers.push_back(vehicle);
    LoadCenter camera;
    camera.id = 4;
    camera.position = WorldPosition{250.0 + step * 300.0, 0.0, 2250.0};
    camera.radius_m = 3000.0;
    camera.priority = 30;
    centers.push_back(camera);
    partition.set_load_centers(centers);
    partition.update();
    (void)jobs.wait_idle(30.0);
    partition.poll_completions();
  }
  const double workload_seconds =
      std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
  const PartitionStats stats = partition.stats();
  const double loads_per_sec = static_cast<double>(stats.total_loads) / workload_seconds;
  // Allocation demand estimate per procedural chunk load: height
  // vector (1) + objects vector (1) + per object ~5 heap allocations
  // (kind string, 2 state strings, map nodes) at ~24 objects = ~120.
  constexpr double kAllocsPerLoad = 120.0;
  const double demand_pairs_per_sec = loads_per_sec * kAllocsPerLoad;
  const double demand_ratio = pool_ceiling_4t > 0 ? demand_pairs_per_sec / pool_ceiling_4t : 1.0;
  const bool pool_slower_than_system = pool_ceiling_4t < system_4t;
  std::printf(
      "BENCH td.workload seconds=%.3f loads=%llu unloads=%llu loads_per_sec=%.1f "
      "alloc_demand_pairs_per_sec=%.0f pool_ceiling_4t=%.0f system_4t=%.0f "
      "demand_ratio=%.4f pool_slower_than_system=%d load_wait_p95_ms=%.2f\n",
      workload_seconds, static_cast<unsigned long long>(stats.total_loads),
      static_cast<unsigned long long>(stats.total_unloads), loads_per_sec, demand_pairs_per_sec,
      pool_ceiling_4t, system_4t, demand_ratio, pool_slower_than_system ? 1 : 0,
      stats.load_wait_p95_ms);
  const bool optimize = demand_ratio > 0.25 || pool_slower_than_system;
  std::printf("TD_M1_02_DECISION %s (rule: optimize iff demand_ratio>0.25 or pool<system)\n",
              optimize ? "OPTIMIZE" : "CLOSE_WITH_DATA");
  jobs.stop();
  return 0;
}

void print_stats(const char* label, const wf::far_horizon::FarHorizonStats& stats,
                 const PartitionStats& partition_stats) {
  std::printf(
      "FARHORIZON %s resident=%zu visible=%zu L0=%zu L1=%zu L2=%zu L3=%zu "
      "triangles=%llu tri_L0=%llu tri_L1=%llu tri_L2=%llu tri_L3=%llu draws=%llu "
      "culled_frustum=%zu culled_occlusion=%zu culled_horizon=%zu culled_distance=%zu "
      "gpu_bytes=%llu build_ms=%.2f loads=%llu load_wait_p95_ms=%.2f\n",
      label, stats.resident_chunks, stats.visible_chunks, stats.tier_chunks[0],
      stats.tier_chunks[1], stats.tier_chunks[2], stats.tier_chunks[3],
      static_cast<unsigned long long>(stats.total_triangles),
      static_cast<unsigned long long>(stats.tier_triangles[0]),
      static_cast<unsigned long long>(stats.tier_triangles[1]),
      static_cast<unsigned long long>(stats.tier_triangles[2]),
      static_cast<unsigned long long>(stats.tier_triangles[3]),
      static_cast<unsigned long long>(stats.draw_calls), stats.culled_frustum,
      stats.culled_occlusion, stats.culled_horizon, stats.culled_distance,
      static_cast<unsigned long long>(stats.gpu_bytes), stats.cpu_build_ms_last_sync,
      static_cast<unsigned long long>(partition_stats.total_loads),
      partition_stats.load_wait_p95_ms);
}

}  // namespace

int main(int argc, char** argv) {
  const Args args = parse_args(argc, argv);
  if (args.td_review) {
    return run_td_review(args.seed);
  }
  std::printf("WEFTFORGE_WORLD_VIEWER version=%s revision=%s seed=%llu\n",
              wf::build_info::kVersion, wf::build_info::kGitRevision,
              static_cast<unsigned long long>(args.seed));

  wf::rhi::DeviceDesc device_desc;
  device_desc.isolation_mode = wf::rhi::VulkanIsolationMode::Isolated;  // B118 gate
  device_desc.enable_validation = true;
  auto device = wf::rhi::Device::create(device_desc);
  if (!device.ok()) {
    std::printf("WORLD_FAIL device: %s\n", device.error().message.c_str());
    return 1;
  }
  std::printf("device=%s software=%d\n", device.value()->info().name.c_str(),
              device.value()->info().software_device ? 1 : 0);

  wf::Renderer renderer;
  if (!renderer.init(*device.value(), wf::rhi::Format::R8G8B8A8_SRGB).ok()) {
    std::printf("WORLD_FAIL renderer init\n");
    return 1;
  }

  wf::JobSystem jobs(4);
  jobs.start();
  ProceduralChunkSource source(args.seed);
  PartitionConfig config;
  config.max_loaded_chunks = 2048;
  config.max_bytes = 512u << 20;
  WorldPartition partition(jobs, source, config);
  auto instance = WorldInstance::create("world-viewer", args.seed);

  WorldPosition player{250.0, 0.0, 250.0};
  LoadCenter center;
  center.id = 1;
  center.kind = LoadCenterKind::Player;
  center.position = player;
  center.radius_m = args.radius;
  center.priority = 80;
  partition.set_load_centers({center});
  partition.update();
  if (!settle(jobs, partition)) {
    std::printf("WORLD_FAIL streaming settle\n");
    return 1;
  }
  instance->floating_origin().snap_to(player);
  std::printf("streamed loaded=%zu loads=%llu bytes=%zu\n", partition.stats().loaded,
              static_cast<unsigned long long>(partition.stats().total_loads),
              partition.stats().bytes_loaded);

  wf::far_horizon::FarHorizonSystem far_horizon;
  wf::fs::ensure_directory(args.out_dir);

  const auto shoot = [&](const char* name, const WorldPosition& cam_world,
                         const WorldPosition& target_world) {
    const wf::Camera camera = make_camera(instance->floating_origin(), cam_world, target_world);
    wf::Scene& scene = far_horizon.sync(*device.value(), partition, instance->floating_origin(),
                                        camera, args.width, args.height);
    auto image = renderer.render_offscreen(*device.value(), scene, camera, args.width, args.height);
    if (!image.ok()) {
      std::printf("WORLD_FAIL render %s: %s\n", name, image.error().message.c_str());
      return false;
    }
    const std::string path = args.out_dir + "/" + name + ".png";
    if (!wf::write_png(path, image.value()).ok()) {
      std::printf("WORLD_FAIL png %s\n", path.c_str());
      return false;
    }
    print_stats(name, far_horizon.stats(), partition.stats());
    std::printf("screenshot=%s\n", path.c_str());
    return true;
  };

  bool ok = true;
  ok &= shoot("far_low", WorldPosition{750, 28, 250}, WorldPosition{3500, 30, 3000});
  ok &= shoot("far_near", WorldPosition{250, 120, 250}, WorldPosition{750, 20, 750});
  ok &= shoot("far_mid", WorldPosition{250, 350, 250}, WorldPosition{2500, 20, 2500});
  ok &= shoot("far_far", WorldPosition{250, 900, 250}, WorldPosition{6000, 0, 6000});
  // Transition sequence: camera advances across the L1/L2 boundary.
  for (int step = 0; step < 3; ++step) {
    const double x = 250.0 + step * 1000.0;
    char name[64];
    std::snprintf(name, sizeof(name), "far_transition_%d", step);
    ok &= shoot(name, WorldPosition{x, 200, 250}, WorldPosition{x + 1500, 50, 1750});
  }
  if (!ok) {
    return 1;
  }

  if (args.benchmark) {
    // Deterministic path: player advances +X at 250 m/step with
    // movement prediction; camera trails above/behind.
    std::vector<double> step_ms;
    for (int step = 0; step < 24; ++step) {
      const auto start = std::chrono::steady_clock::now();
      player.x = 250.0 + step * 250.0;
      LoadCenter moving = center;
      moving.position = player;
      moving.velocity = WorldPosition{50.0, 0.0, 0.0};
      moving.prediction_seconds = 5.0;
      partition.upsert_load_center(moving);
      partition.update();
      (void)jobs.wait_idle(30.0);
      partition.poll_completions();
      instance->floating_origin().set_focus(player);
      const wf::Camera camera = make_camera(instance->floating_origin(),
                                            WorldPosition{player.x - 400, 260, 250},
                                            WorldPosition{player.x + 1800, 20, 1250});
      wf::Scene& scene = far_horizon.sync(*device.value(), partition,
                                          instance->floating_origin(), camera, 320, 180);
      auto image = renderer.render_offscreen(*device.value(), scene, camera, 320, 180);
      if (!image.ok()) {
        std::printf("WORLD_FAIL benchmark render step %d\n", step);
        return 1;
      }
      step_ms.push_back(
          std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
              .count());
    }
    std::vector<double> sorted = step_ms;
    std::sort(sorted.begin(), sorted.end());
    double sum = 0.0;
    for (double value : sorted) sum += value;
    const auto& fh = far_horizon.stats();
    const PartitionStats ps = partition.stats();
    std::printf(
        "BENCH world.path steps=24 step_avg_ms=%.2f step_p95_ms=%.2f step_max_ms=%.2f "
        "loaded=%zu loads=%llu unloads=%llu triangles=%llu draws=%llu "
        "load_wait_avg_ms=%.2f load_wait_p95_ms=%.2f gpu_bytes=%llu\n",
        sum / static_cast<double>(sorted.size()),
        sorted[static_cast<std::size_t>(std::ceil(0.95 * sorted.size())) - 1], sorted.back(),
        ps.loaded, static_cast<unsigned long long>(ps.total_loads),
        static_cast<unsigned long long>(ps.total_unloads),
        static_cast<unsigned long long>(fh.total_triangles),
        static_cast<unsigned long long>(fh.draw_calls), ps.load_wait_avg_ms,
        ps.load_wait_p95_ms, static_cast<unsigned long long>(fh.gpu_bytes));
    // Observatory snapshot of the benchmark end state.
    Observatory observatory;
    GpuStatsView gpu_view;
    const auto gpu_stats = device.value()->gpu_memory_stats();
    gpu_view.allocated_bytes = gpu_stats.allocated_bytes;
    gpu_view.block_bytes = gpu_stats.block_bytes;
    gpu_view.budget_bytes = gpu_stats.budget_bytes;
    gpu_view.fragmentation_ratio = gpu_stats.fragmentation_ratio;
    gpu_view.live_allocations = device.value()->live_allocation_count();
    gpu_view.validation_errors = device.value()->validation_error_count();
    LodStatsView lod_view;
    for (int i = 0; i < 4; ++i) {
      lod_view.tier_chunks[i] = fh.tier_chunks[i];
      lod_view.tier_triangles[i] = fh.tier_triangles[i];
    }
    lod_view.total_triangles = fh.total_triangles;
    lod_view.draw_calls = fh.draw_calls;
    lod_view.culled_frustum = fh.culled_frustum;
    lod_view.culled_occlusion = fh.culled_occlusion;
    lod_view.culled_horizon = fh.culled_horizon;
    lod_view.culled_distance = fh.culled_distance;
    lod_view.cpu_build_ms = fh.cpu_build_ms_last_sync;
    lod_view.gpu_bytes = fh.gpu_bytes;
    FrameTiming frame;
    frame.total_ms = sum / static_cast<double>(sorted.size());
    const ObservatorySnapshot snapshot =
        observatory.sample(partition, jobs, *instance, frame, gpu_view, lod_view);
    std::printf("OBSERVATORY_JSON %s\n", Observatory::to_json(snapshot).c_str());
    std::printf("%s\n", Observatory::to_text(snapshot).c_str());
    const auto violations = Observatory::evaluate_budgets(snapshot, WorldBudgets{});
    std::printf("BUDGET_VIOLATIONS count=%zu\n", violations.size());
    for (const BudgetViolation& violation : violations) {
      std::printf("BUDGET_VIOLATION metric=%s value=%.2f budget=%.2f\n", violation.metric.c_str(),
                  violation.value, violation.budget);
    }
  }

  far_horizon.shutdown(*device.value());
  renderer.shutdown(*device.value());
  jobs.stop();
  const std::uint32_t validation_errors = device.value()->validation_error_count();
  std::printf("validation_errors=%u\n", validation_errors);
  std::printf("WEFTFORGE_WORLD_VIEWER_OK\n");
  return validation_errors == 0 ? 0 : 2;
}
