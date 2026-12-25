#include <cstring>
#include <limits>
#include <thread>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/allocator.h"

TEST_CASE("system allocator allocates aligned memory and fails explicitly", "[unit][fault]") {
  wf::SystemAllocator allocator;
  auto ptr = allocator.allocate(128, 256);
  REQUIRE(ptr.ok());
  REQUIRE(reinterpret_cast<std::uintptr_t>(ptr.value()) % 256 == 0);
  std::memset(ptr.value(), 0x5A, 128);
  REQUIRE(allocator.deallocate(ptr.value(), 128, 256).ok());
  const auto stats = allocator.stats();
  REQUIRE(stats.total_allocs == 1);
  REQUIRE(stats.total_frees == 1);
  REQUIRE(stats.live_bytes == 0);

  auto huge = allocator.allocate(std::numeric_limits<std::size_t>::max() / 2, 16);
  REQUIRE_FALSE(huge.ok());
  REQUIRE(huge.error().code == wf::ErrorCode::AllocationFailed);

  auto bad_alignment = allocator.allocate(64, 3);
  REQUIRE_FALSE(bad_alignment.ok());
  REQUIRE(bad_alignment.error().code == wf::ErrorCode::InvalidArgument);
}

TEST_CASE("pool allocator lifecycle and exhaustion", "[unit]") {
  wf::PoolAllocator pool(64, 4, 64);
  std::vector<void*> ptrs;
  for (int i = 0; i < 4; ++i) {
    auto ptr = pool.allocate(64, 64);
    REQUIRE(ptr.ok());
    REQUIRE(reinterpret_cast<std::uintptr_t>(ptr.value()) % 64 == 0);
    std::memset(ptr.value(), i, 64);
    ptrs.push_back(ptr.value());
  }
  REQUIRE(pool.free_blocks() == 0);
  auto exhausted = pool.allocate(64, 64);
  REQUIRE_FALSE(exhausted.ok());
  REQUIRE(exhausted.error().code == wf::ErrorCode::AllocationFailed);

  auto oversize = pool.allocate(128, 16);
  REQUIRE_FALSE(oversize.ok());

  REQUIRE(pool.deallocate(ptrs[0], 64, 64).ok());
  REQUIRE(pool.free_blocks() == 1);
  auto reused = pool.allocate(32, 16);
  REQUIRE(reused.ok());
  REQUIRE(reused.value() == ptrs[0]);
}

TEST_CASE("pool allocator detects double free and foreign pointers", "[unit][fault]") {
  wf::PoolAllocator pool(32, 2);
  auto ptr = pool.allocate(32, 16);
  REQUIRE(ptr.ok());
  REQUIRE(pool.deallocate(ptr.value(), 32, 16).ok());
  auto double_free = pool.deallocate(ptr.value(), 32, 16);
  REQUIRE_FALSE(double_free.ok());
  REQUIRE(double_free.error().message.find("double free") != std::string::npos);

  int stack_value = 0;
  auto foreign = pool.deallocate(&stack_value, 32, 16);
  REQUIRE_FALSE(foreign.ok());
  REQUIRE(foreign.error().message.find("foreign") != std::string::npos);
}

TEST_CASE("pool allocator detects canary corruption and quarantines", "[unit][fault]") {
  wf::PoolAllocator pool(64, 2);
  auto ptr = pool.allocate(64, 16);
  REQUIRE(ptr.ok());
  auto* bytes = static_cast<std::uint8_t*>(ptr.value());
  bytes[64] ^= 0xFF;  // smash the canary: simulated buffer overflow
  const std::size_t free_before = pool.free_blocks();
  auto status = pool.deallocate(ptr.value(), 64, 16);
  REQUIRE_FALSE(status.ok());
  REQUIRE(status.error().message.find("canary") != std::string::npos);
  REQUIRE(pool.free_blocks() == free_before);  // quarantined, not recycled
}

TEST_CASE("arena allocator bumps, aligns, overflows and resets", "[unit][fault]") {
  wf::ArenaAllocator arena(1024);
  auto a = arena.allocate(100, 16);
  REQUIRE(a.ok());
  auto b = arena.allocate(100, 64);
  REQUIRE(b.ok());
  REQUIRE(reinterpret_cast<std::uintptr_t>(b.value()) % 64 == 0);
  REQUIRE(b.value() != a.value());
  REQUIRE(arena.used_bytes() > 200);

  auto overflow = arena.allocate(4096, 16);
  REQUIRE_FALSE(overflow.ok());
  REQUIRE(overflow.error().code == wf::ErrorCode::AllocationFailed);

  arena.reset();
  REQUIRE(arena.used_bytes() == 0);
  auto c = arena.allocate(100, 16);
  REQUIRE(c.ok());
  REQUIRE(c.value() == a.value());
}

TEST_CASE("tracking allocator enforces budget and reports leaks", "[unit][fault]") {
  wf::SystemAllocator system;
  wf::TrackingAllocator tracking(system);
  tracking.set_budget(200);
  auto a = tracking.allocate(150, 16, "mesh");
  REQUIRE(a.ok());
  auto over_budget = tracking.allocate(100, 16, "texture");
  REQUIRE_FALSE(over_budget.ok());
  REQUIRE(over_budget.error().code == wf::ErrorCode::AllocationFailed);

  tracking.set_budget(0);
  auto b = tracking.allocate(64, 16, "audio");
  REQUIRE(b.ok());
  const auto leaks = tracking.leak_report();
  REQUIRE(leaks.size() == 2);
  bool saw_mesh = false;
  for (const auto& leak : leaks) {
    if (leak.tag == "mesh") {
      saw_mesh = true;
      REQUIRE(leak.bytes == 150);
    }
  }
  REQUIRE(saw_mesh);
  REQUIRE(tracking.reconciles());

  REQUIRE(tracking.deallocate(a.value(), 150, 16).ok());
  auto double_free = tracking.deallocate(a.value(), 150, 16);
  REQUIRE_FALSE(double_free.ok());
  REQUIRE(tracking.deallocate(b.value(), 64, 16).ok());
  REQUIRE(tracking.leak_report().empty());
  REQUIRE(tracking.reconciles());
  const auto stats = tracking.stats();
  REQUIRE(stats.total_allocs == stats.total_frees);
  REQUIRE(stats.live_bytes == 0);
}

TEST_CASE("pool allocator survives multithreaded churn", "[stress]") {
  wf::PoolAllocator pool(64, 256);
  std::atomic<int> failures{0};
  std::vector<std::thread> threads;
  for (int t = 0; t < 4; ++t) {
    threads.emplace_back([&pool, &failures]() {
      for (int i = 0; i < 5000; ++i) {
        auto ptr = pool.allocate(64, 16);
        if (!ptr) {
          failures.fetch_add(1);
          continue;
        }
        std::memset(ptr.value(), 0x11, 64);
        if (!pool.deallocate(ptr.value(), 64, 16)) {
          failures.fetch_add(1);
        }
      }
    });
  }
  for (auto& thread : threads) {
    thread.join();
  }
  REQUIRE(failures.load() == 0);
  const auto stats = pool.stats();
  REQUIRE(stats.live_allocs == 0);
  REQUIRE(stats.total_allocs == 20000);
  REQUIRE(stats.total_frees == 20000);
}
