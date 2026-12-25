#pragma once

// Shared counting-allocator probe interface for tests. The
// global operator new/delete overrides and the counters live in
// test_physics_persistence_p3.cpp (exactly one TU may define
// them); other test files include this header to open measured
// windows. Counting covers C++ requested bytes (32-byte header
// accounting); allocator-internal overhead is excluded, the
// disclosed S21 scope.

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace allocprobe {

// Portable environment-flag check (MSVC deprecates getenv).
inline bool env_flag(const char* name) {
#if defined(_MSC_VER)
  char* buf = nullptr;
  std::size_t len = 0;
  const bool set = _dupenv_s(&buf, &len, name) == 0 && buf != nullptr;
  std::free(buf);
  return set;
#else
  return std::getenv(name) != nullptr;
#endif
}

extern std::atomic<bool> g_enabled;
extern std::atomic<std::int64_t> g_live;
extern std::atomic<std::int64_t> g_baseline;
extern std::atomic<std::int64_t> g_peak_delta;
extern std::atomic<std::int64_t> g_alloc_count;
extern std::atomic<std::int64_t> g_alloc_count_baseline;

inline void window_begin() {
  g_baseline.store(g_live.load(std::memory_order_relaxed), std::memory_order_relaxed);
  g_alloc_count_baseline.store(g_alloc_count.load(std::memory_order_relaxed),
                               std::memory_order_relaxed);
  g_peak_delta.store(0, std::memory_order_relaxed);
  g_enabled.store(true, std::memory_order_relaxed);
}

inline void window_end() { g_enabled.store(false, std::memory_order_relaxed); }

inline std::int64_t peak_delta() {
  return g_peak_delta.load(std::memory_order_relaxed);
}

inline std::int64_t alloc_count_delta() {
  return g_alloc_count.load(std::memory_order_relaxed) -
         g_alloc_count_baseline.load(std::memory_order_relaxed);
}

// Size-bucket histogram (DEFECT-002 S21 attribution instrument).
// Enabled by the WF_ALLOC_HISTOGRAM environment variable; when
// disabled, note_alloc/note_free pay one relaxed atomic load.
// Buckets track live requested bytes and live counts; the
// bucket state at the moment the window peak is set is
// snapshotted so Linux/Windows runs can be diffed per bucket
// (requested-size differences only; allocator granularity is
// outside the disclosed S21 scope).
inline constexpr int kBucketCount = 42;
extern std::atomic<std::int64_t> g_bucket_live_bytes[kBucketCount];
extern std::atomic<std::int64_t> g_bucket_live_count[kBucketCount];
extern std::atomic<std::int64_t> g_bucket_alloc_count[kBucketCount];
extern std::atomic<std::int64_t> g_peak_bucket_bytes[kBucketCount];
extern std::atomic<std::int64_t> g_peak_bucket_count[kBucketCount];
extern std::atomic<bool> g_histogram_enabled;

inline int bucket_index(std::size_t size) {
  if (size <= 256) return static_cast<int>((size + 15) / 16);
  static constexpr std::size_t kEdges[] = {320,   384,   512,   768,    1024,  1536,  2048,
                                           3072,  4096,  6144,  8192,   12288, 16384, 24576,
                                           32768, 49152, 65536, 98304,  131072, 196608, 262144,
                                           393216, 524288, 1048576};
  for (int i = 0; i < 24; ++i) {
    if (size <= kEdges[i]) return 17 + i;
  }
  return 41;
}

inline std::size_t bucket_upper(int index) {
  if (index <= 16) return static_cast<std::size_t>(index) * 16;
  static constexpr std::size_t kEdges[] = {320,   384,   512,   768,    1024,  1536,  2048,
                                           3072,  4096,  6144,  8192,   12288, 16384, 24576,
                                           32768, 49152, 65536, 98304,  131072, 196608, 262144,
                                           393216, 524288, 1048576};
  if (index <= 40) return kEdges[index - 17];
  return 0;  // >1MiB
}

inline void histogram_reset() {
  for (int i = 0; i < kBucketCount; ++i) {
    g_bucket_live_bytes[i].store(0, std::memory_order_relaxed);
    g_bucket_live_count[i].store(0, std::memory_order_relaxed);
    g_bucket_alloc_count[i].store(0, std::memory_order_relaxed);
    g_peak_bucket_bytes[i].store(0, std::memory_order_relaxed);
    g_peak_bucket_count[i].store(0, std::memory_order_relaxed);
  }
}

// Prints the peak-moment bucket table (machine-readable lines
// "ALLOC_BUCKET upper=<n> peak_bytes=<n> peak_count=<n>
// alloc_count=<n>") for cross-platform attribution diffing.
inline void histogram_dump(const char* label) {
  std::fprintf(stderr, "ALLOC_HISTOGRAM_BEGIN label=%s peak_delta=%lld\n", label,
               static_cast<long long>(peak_delta()));
  for (int i = 0; i < kBucketCount; ++i) {
    const std::int64_t bytes = g_peak_bucket_bytes[i].load(std::memory_order_relaxed);
    const std::int64_t count = g_peak_bucket_count[i].load(std::memory_order_relaxed);
    const std::int64_t allocs = g_bucket_alloc_count[i].load(std::memory_order_relaxed);
    if (bytes == 0 && count == 0 && allocs == 0) continue;
    std::fprintf(stderr, "ALLOC_BUCKET upper=%zu peak_bytes=%lld peak_count=%lld alloc_count=%lld\n",
                 bucket_upper(i), static_cast<long long>(bytes), static_cast<long long>(count),
                 static_cast<long long>(allocs));
  }
  std::fprintf(stderr, "ALLOC_HISTOGRAM_END label=%s\n", label);
}

struct Window {
  Window() { window_begin(); }
  ~Window() { window_end(); }
  std::int64_t peak() const { return peak_delta(); }
  std::int64_t alloc_count() const { return alloc_count_delta(); }
  std::int64_t live_delta() const {
    return g_live.load(std::memory_order_relaxed) - g_baseline.load(std::memory_order_relaxed);
  }
};

}  // namespace allocprobe
