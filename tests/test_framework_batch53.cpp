// WF-M7 batch53 WF-M7-BATCH53-SNAPSHOT-COPY-ATTRIBUTION-001:
// copy sub-stage per-event stamps (reserve/lock-wait/ring/
// region/events), GPT 2026-12-16 06:47 B52 PARTIAL.
// Thresholds unchanged (5ms/1.01), history retained.
#include "catch_amalgamated.hpp"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <memory>
#include "weftforge/physics/physics_observatory.h"
using namespace wf::physics;
namespace {
std::unique_ptr<PhysicsObservatory> make_full_53() {
  auto p = std::make_unique<PhysicsObservatory>(ObservatoryLevel::Full);
  for (std::uint64_t step = 0; step < 900; ++step) {
    PhysicsStepRecord rec;
    rec.step_index = step;
    for (std::size_t s = 0; s < kPhysicsStageCount; ++s)
      rec.stage_ms[s] = 0.1 + 0.01 * static_cast<double>(s);
    rec.bodies_total = 257; rec.bodies_awake = 128;
    p->record_step(rec);
  }
  for (int i = 0; i < 256; ++i)
    p->record_anomaly(AnomalyKind::VelocityClamp,
        static_cast<std::uint64_t>(i), BodyId{1},
        wf::world::ChunkCoord{0, 0}, 0, 1);
  return p;
}
double loadavg1_53() {
  std::ifstream in("/proc/loadavg"); double v = -1; in >> v; return v;
}
}  // namespace
TEST_CASE("b53 copy sub-stage attribution stamps", "[framework][b53]") {
  auto obs = make_full_53();
  const MemoryReport memory{}; const ShapeCookObservability cook{};
  const RegionObservability regions{};
  double mx_res=0,mx_lock=0,mx_ring=0,mx_region=0,mx_events=0,mx_copy=0;
  double sum_res=0,sum_ring=0,sum_events=0; std::size_t n=0, stall=0;
  const auto deadline = std::chrono::steady_clock::now() +
      std::chrono::seconds(2);
  while (std::chrono::steady_clock::now() < deadline) {
    auto snap = obs->snapshot(memory, cook, regions, {});
    REQUIRE(snap.ok());
    const auto& v = snap.value();
    REQUIRE(v.copy_reserve_cpu_ms >= 0.0);
    REQUIRE(v.copy_lock_wait_wall_ms >= 0.0);
    REQUIRE(v.copy_ring_cpu_ms >= 0.0);
    REQUIRE(v.copy_region_cpu_ms >= 0.0);
    REQUIRE(v.copy_events_cpu_ms >= 0.0);
    // Sub-stamps are inside copy_cpu (stamp overhead slack).
    REQUIRE(v.copy_reserve_cpu_ms + v.copy_ring_cpu_ms +
            v.copy_region_cpu_ms + v.copy_events_cpu_ms <=
            v.snapshot_copy_cpu_ms + 0.05);
    mx_res=std::max(mx_res,v.copy_reserve_cpu_ms);
    mx_lock=std::max(mx_lock,v.copy_lock_wait_wall_ms);
    mx_ring=std::max(mx_ring,v.copy_ring_cpu_ms);
    mx_region=std::max(mx_region,v.copy_region_cpu_ms);
    mx_events=std::max(mx_events,v.copy_events_cpu_ms);
    mx_copy=std::max(mx_copy,v.snapshot_copy_cpu_ms);
    sum_res+=v.copy_reserve_cpu_ms; sum_ring+=v.copy_ring_cpu_ms;
    sum_events+=v.copy_events_cpu_ms;
    if (v.snapshot_copy_ms>=5.0 && v.snapshot_copy_cpu_ms>=5.0) ++stall;
    ++n;
  }
  std::printf("B53 copy_attribution n=%zu copy_cpu_max=%.5f "
      "reserve mean=%.5f max=%.5f lock_wait_wall_max=%.5f "
      "ring mean=%.5f max=%.5f region_max=%.5f "
      "events mean=%.5f max=%.5f stall_product=%zu "
      "loadavg1=%.2f bound=5.0\n", n, mx_copy,
      sum_res/double(n), mx_res, mx_lock, sum_ring/double(n),
      mx_ring, mx_region, sum_events/double(n), mx_events,
      stall, loadavg1_53());
  REQUIRE(n > 100);
  REQUIRE(mx_copy < 5.0);
}
