#pragma once

// WEFTFORGE core: memory tracking foundation.
//
// Tracks live allocations/bytes for engine-owned tracked allocations so
// leaks and budget overruns are measurable. Full allocator strategies
// (pools, arenas, GPU memory) arrive in later milestones on this accounting.

#include <cstddef>
#include <cstdint>
#include <mutex>

namespace wf {

struct MemoryStats {
  std::uint64_t live_allocations = 0;
  std::uint64_t live_bytes = 0;
  std::uint64_t total_allocations = 0;
  std::uint64_t peak_bytes = 0;
};

class MemoryTracker {
 public:
  static MemoryTracker& instance();

  void on_allocate(std::size_t bytes);
  void on_free(std::size_t bytes);
  MemoryStats stats() const;
  void reset_for_test();

 private:
  mutable std::mutex mutex_;
  MemoryStats stats_;
};

// Tracked raw allocation. Returns nullptr on failure. Pair with tracked_free
// using the same byte count.
void* tracked_malloc(std::size_t bytes);
void tracked_free(void* ptr, std::size_t bytes);

}  // namespace wf
