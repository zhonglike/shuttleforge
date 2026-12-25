#include "weftforge/core/memory.h"

#include <algorithm>
#include <cstdlib>

namespace wf {

MemoryTracker& MemoryTracker::instance() {
  static MemoryTracker tracker;
  return tracker;
}

void MemoryTracker::on_allocate(std::size_t bytes) {
  std::lock_guard<std::mutex> lock(mutex_);
  stats_.live_allocations += 1;
  stats_.live_bytes += bytes;
  stats_.total_allocations += 1;
  stats_.peak_bytes = std::max(stats_.peak_bytes, stats_.live_bytes);
}

void MemoryTracker::on_free(std::size_t bytes) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (stats_.live_allocations > 0) {
    stats_.live_allocations -= 1;
  }
  stats_.live_bytes = bytes > stats_.live_bytes ? 0 : stats_.live_bytes - bytes;
}

MemoryStats MemoryTracker::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return stats_;
}

void MemoryTracker::reset_for_test() {
  std::lock_guard<std::mutex> lock(mutex_);
  stats_ = MemoryStats{};
}

void* tracked_malloc(std::size_t bytes) {
  void* ptr = std::malloc(bytes == 0 ? 1 : bytes);
  if (ptr != nullptr) {
    MemoryTracker::instance().on_allocate(bytes);
  }
  return ptr;
}

void tracked_free(void* ptr, std::size_t bytes) {
  if (ptr == nullptr) {
    return;
  }
  MemoryTracker::instance().on_free(bytes);
  std::free(ptr);
}

}  // namespace wf
