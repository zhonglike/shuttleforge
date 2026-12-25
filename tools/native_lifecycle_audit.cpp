// B106 native resource lifecycle audit (SYNTHETIC workload, engine allocators).
// Audits TrackingAllocator/PoolAllocator/HandleAllocator accounting:
// alloc/free counts, live bytes, leak report, reconciliation, double-free and
// stale-handle detection, failure-path cleanup, RSS sampling. Synthetic only;
// does not count as formal asset validation.
#include <cstdio>
#include <cstring>
#include <vector>

#include "weftforge/core/allocator.h"
#include "weftforge/core/resource_handle.h"

static long rss_kb() {
  FILE* f = std::fopen("/proc/self/status", "r");
  if (!f) return -1;
  char line[256];
  long v = -1;
  while (std::fgets(line, sizeof line, f))
    if (std::sscanf(line, "VmRSS: %ld kB", &v) == 1) break;
  std::fclose(f);
  return v;
}

int main() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "OK  " : "FAIL", what);
    if (!ok) ++fails;
  };
  long base_rss = rss_kb();
  wf::SystemAllocator sys;
  wf::TrackingAllocator trk(sys);

  // 5 cycles x 10 assets x 200KB through tracking allocator.
  for (int cycle = 0; cycle < 5; ++cycle) {
    std::vector<void*> ptrs;
    for (int i = 0; i < 10; ++i) {
      auto r = trk.allocate(200000, 16, "synthetic-asset");
      if (!r) { check(false, "allocate"); return 1; }
      std::memset(r.value(), 0xAB, 200000);
      ptrs.push_back(r.value());
    }
    auto mid = trk.stats();
    std::printf("cycle=%d live_allocs=%llu live_bytes=%llu rss_kb=%ld\n", cycle,
                (unsigned long long)mid.live_allocs,
                (unsigned long long)mid.live_bytes, rss_kb());
    for (void* p : ptrs) trk.deallocate(p, 200000, 16);
    auto after = trk.stats();
    check(after.live_allocs == 0 && after.live_bytes == 0, "cycle live zero");
  }
  auto st = trk.stats();
  std::printf("total_allocs=%llu total_frees=%llu peak_bytes=%llu failed=%llu\n",
              (unsigned long long)st.total_allocs,
              (unsigned long long)st.total_frees,
              (unsigned long long)st.peak_bytes,
              (unsigned long long)st.failed_allocs);
  check(st.total_allocs == 50 && st.total_frees == 50, "50 alloc / 50 free");
  check(trk.leak_report().empty(), "leak_report empty");
  check(trk.reconciles(), "tracking reconciles");

  // Failure path: budget exceeded mid-load, partial allocations cleaned up.
  trk.set_budget(300000);
  std::vector<void*> partial;
  int fail_at = -1;
  for (int i = 0; i < 10; ++i) {
    auto r = trk.allocate(200000, 16, "partial-load");
    if (!r) { fail_at = i; break; }
    partial.push_back(r.value());
  }
  std::printf("budget_fail_at=%d partial_live=%zu\n", fail_at, partial.size());
  check(fail_at == 1 && partial.size() == 1, "budget failure named at 2nd alloc");
  for (void* p : partial) trk.deallocate(p, 200000, 16);
  trk.set_budget(0);
  check(trk.stats().live_allocs == 0 && trk.leak_report().empty(),
        "failure-path cleanup zero live");

  // Pool double-free / foreign pointer detection.
  wf::PoolAllocator pool(256, 64);
  auto a = pool.allocate(256, 16, "pool");
  check(static_cast<bool>(a), "pool allocate");
  check(pool.deallocate(a.value(), 256, 16).ok(), "pool free");
  auto dbl = pool.deallocate(a.value(), 256, 16);
  std::printf("pool_double_free_ok=%d\n", dbl.ok() ? 1 : 0);
  check(!dbl.ok(), "pool double-free rejected");
  int stack_var = 0;
  auto foreign = pool.deallocate(&stack_var, 256, 16);
  check(!foreign.ok(), "pool foreign pointer rejected");
  std::printf("pool free_blocks=%zu/64\n", pool.free_blocks());

  // Generational handles: stale handle after release + slot reuse.
  wf::HandleAllocator<int> handles;
  auto h1 = handles.create(42);
  check(handles.get(h1) && *handles.get(h1) == 42, "handle get");
  check(handles.release(h1), "handle release");
  check(handles.get(h1) == nullptr, "stale handle rejected");
  check(!handles.release(h1), "double release rejected");
  auto h2 = handles.create(7);
  check(h2.index == h1.index && h2.generation != h1.generation,
        "slot reused with new generation");
  check(handles.get(h1) == nullptr && handles.get(h2) &&
            *handles.get(h2) == 7,
        "old handle cannot alias new resource");
  handles.release(h2);
  check(handles.alive_count() == 0, "handles alive zero");

  long final_rss = rss_kb();
  std::printf("base_rss_kb=%ld final_rss_kb=%ld rss_delta_kb=%ld\n", base_rss,
              final_rss, final_rss - base_rss);
  std::printf("NATIVE_LIFECYCLE %s fails=%d (synthetic workload only)\n",
              fails == 0 ? "PASS" : "FAIL", fails);
  return fails == 0 ? 0 : 1;
}
