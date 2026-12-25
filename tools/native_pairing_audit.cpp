// B107 native alloc/free pairing audit (SYNTHETIC workload).
// Every allocation gets an event ID; every free must pair with exactly one
// prior alloc event (same pointer, same size, not already freed). Prints the
// full pairing table so counts are backed by per-event correspondence, not
// just equal totals. Synthetic only; not formal asset validation, and does
// not prove global no-leak (untracked categories listed at end).
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "weftforge/core/allocator.h"

struct Event {
  int id;
  void* ptr;
  size_t bytes;
  const char* category;
  int cycle;
  bool freed = false;
  int free_event_id = -1;
};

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
  std::vector<Event> events;
  std::map<void*, int> live_by_ptr;
  int next_id = 1;
  int pairing_errors = 0;

  auto do_alloc = [&](size_t bytes, const char* cat, int cycle) -> void* {
    auto r = trk.allocate(bytes, 16, cat);
    if (!r) return nullptr;
    std::memset(r.value(), 0xCD, bytes);
    Event e{next_id++, r.value(), bytes, cat, cycle, false, -1};
    live_by_ptr[r.value()] = e.id;
    events.push_back(e);
    return r.value();
  };
  auto do_free = [&](void* p, size_t bytes) {
    auto it = live_by_ptr.find(p);
    if (it == live_by_ptr.end()) { ++pairing_errors; return; }
    Event* ep = nullptr;
    for (auto& cand : events) if (cand.id == it->second) { ep = &cand; break; }
    if (!ep) { ++pairing_errors; return; }
    Event& e = *ep;
    if (e.freed || e.bytes != bytes) { ++pairing_errors; return; }
    e.freed = true;
    e.free_event_id = next_id++;
    live_by_ptr.erase(it);
    trk.deallocate(p, bytes, 16);
  };

  // 5 cycles x 10 x 200KB, same workload as B105/B106.
  for (int cycle = 0; cycle < 5; ++cycle) {
    std::vector<void*> ptrs;
    for (int i = 0; i < 10; ++i) {
      void* p = do_alloc(200000, "synthetic-asset", cycle);
      if (!p) { check(false, "allocate"); return 1; }
      ptrs.push_back(p);
    }
    for (void* p : ptrs) do_free(p, 200000);
  }
  int alloc_events = 0, paired = 0;
  for (const auto& e : events) {
    ++alloc_events;
    if (e.freed && e.free_event_id > e.id) ++paired;
    std::printf("pair alloc_id=%d free_id=%d cycle=%d bytes=%zu cat=%s\n",
                e.id, e.free_event_id, e.cycle, e.bytes, e.category);
  }
  std::printf("alloc_events=%d paired=%d pairing_errors=%d live=%zu\n",
              alloc_events, paired, pairing_errors, live_by_ptr.size());
  check(alloc_events == 50 && paired == 50, "50/50 events paired by ID");
  check(pairing_errors == 0 && live_by_ptr.empty(), "no pairing errors, live empty");
  check(trk.leak_report().empty() && trk.reconciles(), "tracking reconciles");

  // Double-free attempt must be caught by pairing registry (not forwarded).
  void* p = do_alloc(4096, "double-free-probe", 99);
  do_free(p, 4096);
  int before = pairing_errors;
  do_free(p, 4096);  // registry must reject; allocator never sees it
  check(pairing_errors == before + 1, "double-free caught by pairing registry");
  pairing_errors = before;  // expected probe error, accounted

  // Failure path: budget exceeded mid-load, partial allocs paired on cleanup.
  trk.set_budget(300000);
  std::vector<void*> partial;
  int fail_at = -1;
  for (int i = 0; i < 10; ++i) {
    void* q = do_alloc(200000, "partial-load", 100);
    if (!q) { fail_at = i; break; }
    partial.push_back(q);
  }
  std::printf("budget_fail_at=%d partial=%zu\n", fail_at, partial.size());
  check(fail_at == 1 && partial.size() == 1, "budget failure at 2nd alloc");
  for (void* q : partial) do_free(q, 200000);
  trk.set_budget(0);
  check(live_by_ptr.empty() && trk.stats().live_allocs == 0,
        "failure-path cleanup paired, live zero");

  long final_rss = rss_kb();
  std::printf("base_rss_kb=%ld final_rss_kb=%ld rss_delta_kb=%ld\n", base_rss,
              final_rss, final_rss - base_rss);
  std::printf("coverage tracked=TrackingAllocator heap allocs via engine API\n");
  std::printf("coverage NOT_VERIFIED=raw new/malloc outside allocator, file/OS handles, Vulkan/D3D resources, external-lib internal allocs, audio/platform resources, thread/async resources, GPU uploads, real-asset lifecycle\n");
  std::printf("NATIVE_PAIRING %s fails=%d (synthetic workload only)\n",
              fails == 0 ? "PASS" : "FAIL", fails);
  return fails == 0 ? 0 : 1;
}
