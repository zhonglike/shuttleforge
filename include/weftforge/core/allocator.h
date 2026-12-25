#pragma once

// WEFTFORGE core: memory allocators (WF-M1-003).
//
// Measurable, trackable allocation with explicit failure handling:
//  - SystemAllocator: aligned OS allocation.
//  - PoolAllocator: fixed-size blocks with double-free, foreign-pointer and
//    canary-corruption detection; thread-safe.
//  - ArenaAllocator: bump allocation with reset; overflow is an error.
//  - TrackingAllocator: decorator adding leak accounting and byte budgets.
// Allocation failure always returns an AllocationFailed error; it never
// crashes and never silently returns a usable-looking pointer.

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

struct AllocStats {
  std::uint64_t live_allocs = 0;
  std::uint64_t live_bytes = 0;
  std::uint64_t total_allocs = 0;
  std::uint64_t total_frees = 0;
  std::uint64_t peak_bytes = 0;
  std::uint64_t failed_allocs = 0;
};

class IAllocator {
 public:
  virtual ~IAllocator() = default;
  virtual Result<void*> allocate(std::size_t bytes, std::size_t alignment,
                                 const char* tag = nullptr) = 0;
  virtual Status deallocate(void* ptr, std::size_t bytes, std::size_t alignment) = 0;
  virtual AllocStats stats() const = 0;
  virtual std::string name() const = 0;
};

bool is_power_of_two(std::size_t value);
std::size_t align_up(std::size_t value, std::size_t alignment);

class SystemAllocator : public IAllocator {
 public:
  Result<void*> allocate(std::size_t bytes, std::size_t alignment,
                         const char* tag = nullptr) override;
  Status deallocate(void* ptr, std::size_t bytes, std::size_t alignment) override;
  AllocStats stats() const override;
  std::string name() const override { return "system"; }

 private:
  mutable std::mutex mutex_;
  AllocStats stats_;
};

class PoolAllocator : public IAllocator {
 public:
  PoolAllocator(std::size_t block_size, std::size_t block_count,
                std::size_t alignment = (alignof(std::max_align_t) > 16 ? alignof(std::max_align_t) : 16));
  ~PoolAllocator() override;

  Result<void*> allocate(std::size_t bytes, std::size_t alignment,
                         const char* tag = nullptr) override;
  Status deallocate(void* ptr, std::size_t bytes, std::size_t alignment) override;
  AllocStats stats() const override;
  std::string name() const override { return "pool"; }

  std::size_t block_size() const { return block_size_; }
  std::size_t block_count() const { return block_count_; }
  std::size_t free_blocks() const;

 private:
  static constexpr std::uint64_t kCanary = 0x57464F5243414E41ull;  // "WFORCANA"
  // TD-M1-02 (M4 re-review): free lists are sharded so concurrent
  // allocate/deallocate pairs rarely contend on one mutex. Block i
  // belongs to shard i % shard_count_; allocation starts at a
  // thread-hashed shard and steals from neighbors when empty.
  // Validation semantics (double-free, foreign pointer, canary
  // quarantine) are unchanged.
  static constexpr std::size_t kMaxShards = 8;
  struct Shard {
    mutable std::mutex mutex;
    std::vector<std::size_t> free_list;
  };

  std::size_t block_size_;
  std::size_t block_count_;
  std::size_t alignment_;
  std::size_t stride_;
  std::vector<std::uint8_t> storage_;
  std::uint8_t* base_ = nullptr;  // storage start aligned to alignment_
  // Per-block used flags are atomic: the thread-local cache fast path
  // flips them without a lock, and the atomic exchange is what makes
  // double-free detection race-safe.
  std::unique_ptr<std::atomic<std::uint8_t>[]> used_;
  std::array<Shard, kMaxShards> shards_;
  std::size_t shard_count_ = 1;
  std::atomic<std::uint64_t> live_bytes_{0};
  std::atomic<std::uint64_t> peak_bytes_{0};
  std::atomic<std::uint64_t> total_allocs_{0};
  std::atomic<std::uint64_t> total_frees_{0};
  std::atomic<std::uint64_t> failed_allocs_{0};
};

class ArenaAllocator : public IAllocator {
 public:
  explicit ArenaAllocator(std::size_t capacity_bytes);

  Result<void*> allocate(std::size_t bytes, std::size_t alignment,
                         const char* tag = nullptr) override;
  // Arena frees are no-ops by design; memory is reclaimed by reset().
  Status deallocate(void* ptr, std::size_t bytes, std::size_t alignment) override;
  AllocStats stats() const override;
  std::string name() const override { return "arena"; }

  void reset();
  std::size_t used_bytes() const;
  std::size_t capacity_bytes() const { return storage_.size(); }

 private:
  std::vector<std::uint8_t> storage_;
  std::size_t offset_ = 0;
  mutable std::mutex mutex_;
  AllocStats stats_;
};

struct LeakInfo {
  void* ptr = nullptr;
  std::size_t bytes = 0;
  std::string tag;
};

class TrackingAllocator : public IAllocator {
 public:
  explicit TrackingAllocator(IAllocator& inner) : inner_(inner) {}

  Result<void*> allocate(std::size_t bytes, std::size_t alignment,
                         const char* tag = nullptr) override;
  Status deallocate(void* ptr, std::size_t bytes, std::size_t alignment) override;
  AllocStats stats() const override;
  std::string name() const override { return "tracking(" + inner_.name() + ")"; }

  // 0 = unlimited. Allocations that would exceed the budget fail explicitly.
  void set_budget(std::size_t max_live_bytes);
  std::vector<LeakInfo> leak_report() const;
  // True when total_allocs == total_frees + live_allocs and byte accounting
  // reconciles with the inner allocator's live bytes where comparable.
  bool reconciles() const;

 private:
  struct Record {
    std::size_t bytes = 0;
    std::string tag;
  };

  IAllocator& inner_;
  mutable std::mutex mutex_;
  std::map<void*, Record> live_;
  AllocStats stats_;
  std::size_t budget_ = 0;
};

}  // namespace wf
