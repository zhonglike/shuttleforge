#include "weftforge/core/allocator.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <thread>

namespace wf {

bool is_power_of_two(std::size_t value) { return value != 0 && (value & (value - 1)) == 0; }

std::size_t align_up(std::size_t value, std::size_t alignment) {
  return (value + alignment - 1) / alignment * alignment;
}

namespace {

Status check_alignment(std::size_t alignment) {
  if (!is_power_of_two(alignment)) {
    return make_error(ErrorCode::InvalidArgument, "alignment must be a power of two");
  }
  return ok_status();
}

}  // namespace

// --- SystemAllocator -------------------------------------------------------

Result<void*> SystemAllocator::allocate(std::size_t bytes, std::size_t alignment,
                                        const char* /*tag*/) {
  if (auto status = check_alignment(alignment); !status) {
    return status.error();
  }
  if (bytes == 0) {
    bytes = 1;
  }
  void* ptr = nullptr;
  if (alignment <= alignof(std::max_align_t)) {
    ptr = std::malloc(bytes);
  } else {
#if defined(_WIN32)
    ptr = _aligned_malloc(bytes, alignment);
#else
    ptr = std::aligned_alloc(alignment, align_up(bytes, alignment));
#endif
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (ptr == nullptr) {
    stats_.failed_allocs += 1;
    return make_error(ErrorCode::AllocationFailed,
                      "system allocation failed for " + std::to_string(bytes) + " bytes");
  }
  stats_.live_allocs += 1;
  stats_.live_bytes += bytes;
  stats_.total_allocs += 1;
  stats_.peak_bytes = std::max(stats_.peak_bytes, stats_.live_bytes);
  return ptr;
}

Status SystemAllocator::deallocate(void* ptr, std::size_t bytes, std::size_t alignment) {
  if (ptr == nullptr) {
    return ok_status();
  }
#if defined(_WIN32)
  if (alignment > alignof(std::max_align_t)) {
    _aligned_free(ptr);
  } else {
    std::free(ptr);
  }
#else
  (void)alignment;
  std::free(ptr);
#endif
  std::lock_guard<std::mutex> lock(mutex_);
  if (stats_.live_allocs > 0) {
    stats_.live_allocs -= 1;
  }
  stats_.live_bytes = bytes > stats_.live_bytes ? 0 : stats_.live_bytes - bytes;
  stats_.total_frees += 1;
  return ok_status();
}

AllocStats SystemAllocator::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return stats_;
}

// --- PoolAllocator ---------------------------------------------------------

namespace {

// Thread-local block caches (TD-M1-02): the allocate/free hot path
// pops/pushes cached block indices without touching a mutex; shards
// are only visited to refill (batch 16) or flush (above 32 cached).
// A pool must outlive the threads using it (same contract as live
// blocks); the destructor drops the destroying thread's cache entry.
struct PoolTlsCache {
  std::vector<std::size_t> blocks;
};
thread_local std::map<const PoolAllocator*, PoolTlsCache> g_pool_tls_caches;
constexpr std::size_t kTlsRefillBatch = 16;
constexpr std::size_t kTlsFlushThreshold = 32;

}  // namespace

PoolAllocator::PoolAllocator(std::size_t block_size, std::size_t block_count,
                             std::size_t alignment)
    : block_size_(block_size),
      block_count_(block_count),
      alignment_(is_power_of_two(alignment) ? alignment : alignof(std::max_align_t)),
      stride_(align_up(block_size + sizeof(std::uint64_t), alignment_)) {
  storage_.resize(stride_ * block_count_ + alignment_);
  base_ = reinterpret_cast<std::uint8_t*>(
      align_up(reinterpret_cast<std::uintptr_t>(storage_.data()), alignment_));
  used_ = std::make_unique<std::atomic<std::uint8_t>[]>(block_count_);
  for (std::size_t i = 0; i < block_count_; ++i) {
    used_[i].store(0, std::memory_order_relaxed);
  }
  shard_count_ = std::clamp<std::size_t>(block_count_, 1, kMaxShards);
  for (std::size_t i = block_count_; i-- > 0;) {
    shards_[i % shard_count_].free_list.push_back(i);
  }
}

PoolAllocator::~PoolAllocator() { g_pool_tls_caches.erase(this); }

Result<void*> PoolAllocator::allocate(std::size_t bytes, std::size_t alignment,
                                      const char* /*tag*/) {
  if (auto status = check_alignment(alignment); !status) {
    return status.error();
  }
  if (bytes > block_size_) {
    failed_allocs_.fetch_add(1, std::memory_order_relaxed);
    return make_error(ErrorCode::AllocationFailed,
                      "pool block too small: requested " + std::to_string(bytes) + " > " +
                          std::to_string(block_size_));
  }
  if (alignment > alignment_) {
    failed_allocs_.fetch_add(1, std::memory_order_relaxed);
    return make_error(ErrorCode::AllocationFailed, "pool alignment insufficient");
  }
  PoolTlsCache& cache = g_pool_tls_caches[this];
  if (cache.blocks.empty()) {
    // Refill from this thread's shard (stealing from neighbors).
    thread_local std::size_t tls_shard = [] {
      static std::atomic<std::size_t> counter{0};
      return counter.fetch_add(1, std::memory_order_relaxed);
    }();
    const std::size_t start_shard = tls_shard % shard_count_;
    for (std::size_t attempt = 0; attempt < shard_count_ && cache.blocks.empty(); ++attempt) {
      Shard& shard = shards_[(start_shard + attempt) % shard_count_];
      std::lock_guard<std::mutex> lock(shard.mutex);
      while (!shard.free_list.empty() && cache.blocks.size() < kTlsRefillBatch) {
        cache.blocks.push_back(shard.free_list.back());
        shard.free_list.pop_back();
      }
    }
  }
  if (cache.blocks.empty()) {
    failed_allocs_.fetch_add(1, std::memory_order_relaxed);
    return make_error(ErrorCode::AllocationFailed, "pool exhausted");
  }
  const std::size_t index = cache.blocks.back();
  cache.blocks.pop_back();
  if (used_[index].exchange(1, std::memory_order_acq_rel) != 0) {
    failed_allocs_.fetch_add(1, std::memory_order_relaxed);
    return make_error(ErrorCode::Internal, "pool free-list corruption: block already in use");
  }
  std::uint8_t* block = base_ + index * stride_;
  std::memcpy(block + block_size_, &kCanary, sizeof(kCanary));
  total_allocs_.fetch_add(1, std::memory_order_relaxed);
  const std::uint64_t live =
      live_bytes_.fetch_add(block_size_, std::memory_order_relaxed) + block_size_;
  std::uint64_t peak = peak_bytes_.load(std::memory_order_relaxed);
  while (live > peak &&
         !peak_bytes_.compare_exchange_weak(peak, live, std::memory_order_relaxed)) {
  }
  return static_cast<void*>(block);
}

Status PoolAllocator::deallocate(void* ptr, std::size_t /*bytes*/, std::size_t /*alignment*/) {
  if (ptr == nullptr) {
    return ok_status();
  }
  const auto* base = base_;
  const auto* candidate = static_cast<const std::uint8_t*>(ptr);
  if (candidate < base || candidate >= base + stride_ * block_count_) {
    return make_error(ErrorCode::InvalidArgument, "pool free of foreign pointer");
  }
  const std::size_t offset = static_cast<std::size_t>(candidate - base);
  if (offset % stride_ != 0) {
    return make_error(ErrorCode::InvalidArgument, "pool free of misaligned pointer");
  }
  const std::size_t index = offset / stride_;
  if (used_[index].exchange(0, std::memory_order_acq_rel) == 0) {
    return make_error(ErrorCode::InvalidArgument, "pool double free detected");
  }
  std::uint64_t canary = 0;
  std::memcpy(&canary, candidate + block_size_, sizeof(canary));
  live_bytes_.fetch_sub(block_size_, std::memory_order_relaxed);
  total_frees_.fetch_add(1, std::memory_order_relaxed);
  if (canary != kCanary) {
    // Quarantine: do not return the corrupted block to any free list.
    return make_error(ErrorCode::Internal,
                      "pool canary corruption detected (buffer overflow); block quarantined");
  }
  PoolTlsCache& cache = g_pool_tls_caches[this];
  cache.blocks.push_back(index);
  if (cache.blocks.size() > kTlsFlushThreshold) {
    // Flush the oldest half back to their shards.
    const std::size_t flush_count = cache.blocks.size() / 2;
    std::array<std::vector<std::size_t>, kMaxShards> by_shard;
    for (std::size_t i = 0; i < flush_count; ++i) {
      by_shard[cache.blocks[i] % shard_count_].push_back(cache.blocks[i]);
    }
    cache.blocks.erase(cache.blocks.begin(),
                       cache.blocks.begin() + static_cast<std::ptrdiff_t>(flush_count));
    for (std::size_t s = 0; s < shard_count_; ++s) {
      if (by_shard[s].empty()) continue;
      std::lock_guard<std::mutex> lock(shards_[s].mutex);
      shards_[s].free_list.insert(shards_[s].free_list.end(), by_shard[s].begin(),
                                  by_shard[s].end());
    }
  }
  return ok_status();
}

AllocStats PoolAllocator::stats() const {
  AllocStats out;
  out.live_bytes = live_bytes_.load(std::memory_order_relaxed);
  out.live_allocs = block_size_ > 0 ? out.live_bytes / block_size_ : 0;
  out.peak_bytes = peak_bytes_.load(std::memory_order_relaxed);
  out.total_allocs = total_allocs_.load(std::memory_order_relaxed);
  out.total_frees = total_frees_.load(std::memory_order_relaxed);
  out.failed_allocs = failed_allocs_.load(std::memory_order_relaxed);
  return out;
}

std::size_t PoolAllocator::free_blocks() const {
  std::size_t total = 0;
  for (std::size_t i = 0; i < shard_count_; ++i) {
    std::lock_guard<std::mutex> lock(shards_[i].mutex);
    total += shards_[i].free_list.size();
  }
  // Include the calling thread's cached blocks (other threads'
  // caches are theirs; the count is exact for single-threaded use).
  auto it = g_pool_tls_caches.find(this);
  if (it != g_pool_tls_caches.end()) {
    total += it->second.blocks.size();
  }
  return total;
}

// --- ArenaAllocator --------------------------------------------------------

ArenaAllocator::ArenaAllocator(std::size_t capacity_bytes) : storage_(capacity_bytes) {}

Result<void*> ArenaAllocator::allocate(std::size_t bytes, std::size_t alignment,
                                       const char* /*tag*/) {
  if (auto status = check_alignment(alignment); !status) {
    return status.error();
  }
  std::lock_guard<std::mutex> lock(mutex_);
  // Align the absolute address, not just the offset: the storage base is
  // not guaranteed to satisfy large alignments.
  const std::uintptr_t base_addr = reinterpret_cast<std::uintptr_t>(storage_.data());
  const std::uintptr_t aligned_addr = align_up(base_addr + offset_, alignment);
  const std::size_t aligned_offset = static_cast<std::size_t>(aligned_addr - base_addr);
  if (aligned_offset + bytes > storage_.size() || aligned_offset + bytes < aligned_offset) {
    stats_.failed_allocs += 1;
    return make_error(ErrorCode::AllocationFailed, "arena exhausted");
  }
  void* ptr = storage_.data() + aligned_offset;
  offset_ = aligned_offset + bytes;
  stats_.live_allocs += 1;
  stats_.live_bytes = offset_;
  stats_.total_allocs += 1;
  stats_.peak_bytes = std::max(stats_.peak_bytes, stats_.live_bytes);
  return ptr;
}

Status ArenaAllocator::deallocate(void* /*ptr*/, std::size_t /*bytes*/,
                                  std::size_t /*alignment*/) {
  std::lock_guard<std::mutex> lock(mutex_);
  stats_.total_frees += 1;
  if (stats_.live_allocs > 0) {
    stats_.live_allocs -= 1;
  }
  return ok_status();
}

AllocStats ArenaAllocator::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return stats_;
}

void ArenaAllocator::reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  offset_ = 0;
  stats_.live_bytes = 0;
  stats_.live_allocs = 0;
}

std::size_t ArenaAllocator::used_bytes() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return offset_;
}

// --- TrackingAllocator -----------------------------------------------------

Result<void*> TrackingAllocator::allocate(std::size_t bytes, std::size_t alignment,
                                          const char* tag) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (budget_ != 0 && stats_.live_bytes + bytes > budget_) {
      stats_.failed_allocs += 1;
      return make_error(ErrorCode::AllocationFailed, "allocation budget exceeded");
    }
  }
  auto result = inner_.allocate(bytes, alignment, tag);
  std::lock_guard<std::mutex> lock(mutex_);
  if (!result) {
    stats_.failed_allocs += 1;
    return result.error();
  }
  live_[result.value()] = Record{bytes, tag == nullptr ? "" : tag};
  stats_.live_allocs += 1;
  stats_.live_bytes += bytes;
  stats_.total_allocs += 1;
  stats_.peak_bytes = std::max(stats_.peak_bytes, stats_.live_bytes);
  return result.value();
}

Status TrackingAllocator::deallocate(void* ptr, std::size_t bytes, std::size_t alignment) {
  if (ptr == nullptr) {
    return ok_status();
  }
  std::size_t recorded_bytes = bytes;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = live_.find(ptr);
    if (it == live_.end()) {
      return make_error(ErrorCode::InvalidArgument,
                        "tracking free of unknown pointer (double free?)");
    }
    recorded_bytes = it->second.bytes;
    live_.erase(it);
  }
  auto status = inner_.deallocate(ptr, recorded_bytes, alignment);
  std::lock_guard<std::mutex> lock(mutex_);
  stats_.live_allocs -= 1;
  stats_.live_bytes -= recorded_bytes;
  stats_.total_frees += 1;
  return status;
}

AllocStats TrackingAllocator::stats() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return stats_;
}

void TrackingAllocator::set_budget(std::size_t max_live_bytes) {
  std::lock_guard<std::mutex> lock(mutex_);
  budget_ = max_live_bytes;
}

std::vector<LeakInfo> TrackingAllocator::leak_report() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<LeakInfo> out;
  for (const auto& [ptr, record] : live_) {
    out.push_back(LeakInfo{ptr, record.bytes, record.tag});
  }
  return out;
}

bool TrackingAllocator::reconciles() const {
  std::lock_guard<std::mutex> lock(mutex_);
  if (stats_.total_allocs != stats_.total_frees + stats_.live_allocs) {
    return false;
  }
  std::uint64_t sum = 0;
  for (const auto& [ptr, record] : live_) {
    (void)ptr;
    sum += record.bytes;
  }
  return sum == stats_.live_bytes && live_.size() == stats_.live_allocs;
}

}  // namespace wf
