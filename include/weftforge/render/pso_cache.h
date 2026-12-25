#pragma once
// V1 software-first (PROPOSED, wishlist §8.1 PSO Cache, NOT approved
// scope, self-approval 2026-12-19): pipeline key hashing, on-disk
// cache blob format validation, async-compile queue state machine.
// No VkPipelineCache / Vulkan calls here; real GPU NOT_VERIFIED.
#include <cstdint>
#include <string>
#include <vector>
#include "weftforge/core/result.h"
namespace wf::render {
// FNV-1a 64 over shader hashes + fixed-function state words.
// Deterministic across runs/platforms (integer only).
inline std::uint64_t pso_key(const std::vector<std::uint64_t>& words) {
  std::uint64_t h = 14695981039346656037ull;
  for (std::uint64_t w : words)
    for (int i = 0; i < 8; ++i) {
      h ^= (w >> (i * 8)) & 0xFFu; h *= 1099511628211ull;
    }
  return h;
}
// Cache blob: "WFPC" v1, driver_uuid[16], payload_len u32 LE, payload,
// crc32(payload) u32 LE. Driver mismatch / corruption = named reject,
// caller recompiles; never silently reuse a foreign-driver cache.
std::vector<std::uint8_t> pso_cache_pack(const std::uint8_t driver_uuid[16],
                                         const std::vector<std::uint8_t>& payload);
Result<std::vector<std::uint8_t>> pso_cache_unpack(
    const std::vector<std::uint8_t>& blob, const std::uint8_t driver_uuid[16]);

enum class PsoState : std::uint8_t { Queued = 0, Compiling = 1, Ready = 2, Failed = 3 };
// Bounded async compile queue model: submit dedups by key, worker
// side transitions Queued->Compiling->Ready/Failed exactly once.
class PsoCompileQueue {
 public:
  explicit PsoCompileQueue(std::size_t capacity = 256) : cap_(capacity) {}
  // Returns false if key already tracked (dedup), error if full.
  Result<bool> submit(std::uint64_t key);
  Status begin(std::uint64_t key);
  Status finish(std::uint64_t key, bool ok);
  PsoState state(std::uint64_t key) const;  // Failed if untracked? see cpp
  bool tracked(std::uint64_t key) const;
  std::size_t size() const { return entries_.size(); }
 private:
  struct Entry { std::uint64_t key; PsoState st; };
  std::size_t cap_; std::vector<Entry> entries_;
  Entry* find(std::uint64_t key);
  const Entry* find(std::uint64_t key) const;
};
}  // namespace wf::render
