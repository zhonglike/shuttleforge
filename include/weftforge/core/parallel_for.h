#pragma once

// Shuttleforge deterministic parallel-for / parallel-reduce
// (2026-12-25, clean-room).
//
// Complements the existing JobSystem (dependency jobs, priorities,
// cooperative cancellation) and TaskScheduler (future pool):
// neither offers data-parallel chunking with a determinism
// guarantee. Here the chunking depends ONLY on (n, chunk_size),
// never on the thread count, and reduce partials combine in
// chunk order -- so results, including floating-point sums, are
// bitwise identical for inline (threads=1) and any worker count.
// That is the property gameplay/physics code needs for replay.
//
// Semantics:
//  - Cancellation is cooperative: checked before each chunk and
//    handed to the chunk function for inner checks. Cancelled
//    chunks never start; already-running chunks finish or bail
//    out themselves via the token.
//  - Exceptions are captured per chunk, never escape, never kill
//    the workers; the reported error is the lowest chunk index
//    that threw (deterministic), remaining chunks still run
//    unless cancelled.
//  - Profiler hook: zone_hook(name, true/false) fires on the
//    CALLING thread around the whole operation (safe to bind to
//    wf::diag::FrameProfiler begin_scope/end_scope, which is
//    single-threaded), and per-chunk wall times are returned in
//    chunk_ms for the caller to feed its profiler. The hook is
//    never called from worker threads.
//  - threads=0 means hardware_concurrency clamped to [1, 8].
//
// Honest scope: spawns fresh threads per call (no persistent
// pool -- use JobSystem for long-lived job graphs), no work
// stealing beyond an atomic chunk counter, real game frame
// scheduling NOT_VERIFIED.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace wf::parallel {

class CancelToken {
 public:
  void cancel() { flag_.store(true, std::memory_order_relaxed); }
  bool requested() const { return flag_.load(std::memory_order_relaxed); }
  void reset() { flag_.store(false, std::memory_order_relaxed); }

 private:
  std::atomic<bool> flag_{false};
};

struct Options {
  unsigned threads = 1;          // 1 = inline deterministic; 0 = auto
  std::size_t chunk_size = 1024; // fixed: defines the chunking
  const CancelToken* token = nullptr;
  const char* zone_name = "parallel_for";
  std::function<void(const char* name, bool begin)> zone_hook;
};

struct Result {
  std::size_t chunks_total = 0;
  std::size_t chunks_completed = 0;
  bool cancelled = false;
  std::string error;        // empty when no chunk threw
  long long error_chunk = -1;
  std::vector<double> chunk_ms;  // per chunk, -1 if never ran
  bool ok() const { return error.empty() && !cancelled; }
};

namespace detail {

inline unsigned resolve_threads(unsigned requested, std::size_t chunks) {
  unsigned t = requested;
  if (t == 0) {
    t = std::thread::hardware_concurrency();
    if (t == 0) t = 1;
    if (t > 8) t = 8;
  }
  if (t > chunks) t = static_cast<unsigned>(chunks);
  return t == 0 ? 1 : t;
}

// Runs body(chunk_index, begin, end) over fixed chunks.
// Returns per-chunk exception messages (empty = success) plus
// bookkeeping in `result`.
inline void run_chunks(
    std::size_t n, const Options& opts,
    const std::function<void(std::size_t, std::size_t, std::size_t)>& body,
    Result& result) {
  const std::size_t chunk_size = opts.chunk_size == 0 ? 1 : opts.chunk_size;
  const std::size_t chunks = n == 0 ? 0 : (n + chunk_size - 1) / chunk_size;
  result.chunks_total = chunks;
  result.chunk_ms.assign(chunks, -1.0);
  if (chunks == 0) return;

  std::vector<std::string> errors(chunks);
  std::vector<char> completed(chunks, 0);
  std::atomic<std::size_t> next{0};
  std::atomic<bool> saw_cancel{false};

  auto worker = [&]() {
    for (;;) {
      if (opts.token && opts.token->requested()) {
        saw_cancel.store(true, std::memory_order_relaxed);
        return;
      }
      const std::size_t c = next.fetch_add(1, std::memory_order_relaxed);
      if (c >= chunks) return;
      const std::size_t begin = c * chunk_size;
      const std::size_t end = std::min(n, begin + chunk_size);
      const auto t0 = std::chrono::steady_clock::now();
      try {
        body(c, begin, end);
        completed[c] = 1;
      } catch (const std::exception& e) {
        errors[c] = e.what();
      } catch (...) {
        errors[c] = "unknown exception";
      }
      result.chunk_ms[c] =
          std::chrono::duration<double, std::milli>(
              std::chrono::steady_clock::now() - t0)
              .count();
    }
  };

  const unsigned threads = resolve_threads(opts.threads, chunks);
  if (threads <= 1) {
    worker();
  } else {
    std::vector<std::thread> pool;
    pool.reserve(threads - 1);
    for (unsigned i = 1; i < threads; ++i) pool.emplace_back(worker);
    worker();
    for (auto& t : pool) t.join();
  }

  result.cancelled = saw_cancel.load(std::memory_order_relaxed) ||
                     (opts.token && opts.token->requested() &&
                      next.load(std::memory_order_relaxed) < chunks);
  for (std::size_t c = 0; c < chunks; ++c) {
    if (completed[c]) ++result.chunks_completed;
    if (result.error_chunk < 0 && !errors[c].empty()) {
      result.error_chunk = static_cast<long long>(c);
      result.error = errors[c];
    }
  }
}

struct ZoneGuard {
  const Options& opts;
  explicit ZoneGuard(const Options& o) : opts(o) {
    if (opts.zone_hook) opts.zone_hook(opts.zone_name, true);
  }
  ~ZoneGuard() {
    if (opts.zone_hook) opts.zone_hook(opts.zone_name, false);
  }
};

}  // namespace detail

// fn(begin, end, token) runs once per chunk; ranges partition
// [0, n) in chunk_size pieces (last may be short).
inline Result parallel_for(
    std::size_t n,
    const std::function<void(std::size_t, std::size_t, const CancelToken&)>& fn,
    const Options& opts = Options{}) {
  Result result;
  detail::ZoneGuard zone(opts);
  static const CancelToken kNeverCancelled;
  const CancelToken& token = opts.token ? *opts.token : kNeverCancelled;
  detail::run_chunks(
      n, opts,
      [&](std::size_t, std::size_t begin, std::size_t end) {
        fn(begin, end, token);
      },
      result);
  return result;
}

template <typename T>
struct ReduceResult {
  bool ok = false;  // false on cancel/error; value is then identity
  T value{};
  Result info;
};

// map(begin, end) -> partial per chunk; partials combine in
// chunk order starting from identity. Bitwise identical for any
// thread count (including inline) because chunk boundaries and
// combine order are fixed.
template <typename T>
ReduceResult<T> parallel_reduce(
    std::size_t n, T identity,
    const std::function<T(std::size_t, std::size_t)>& map,
    const std::function<T(const T&, const T&)>& combine,
    const Options& opts = Options{}) {
  ReduceResult<T> out;
  out.value = identity;
  detail::ZoneGuard zone(opts);
  const std::size_t chunk_size = opts.chunk_size == 0 ? 1 : opts.chunk_size;
  const std::size_t chunks = n == 0 ? 0 : (n + chunk_size - 1) / chunk_size;
  std::vector<T> partials(chunks, identity);
  detail::run_chunks(
      n, opts,
      [&](std::size_t c, std::size_t begin, std::size_t end) {
        partials[c] = map(begin, end);
      },
      out.info);
  if (!out.info.ok()) return out;
  T acc = identity;
  for (std::size_t c = 0; c < chunks; ++c) acc = combine(acc, partials[c]);
  out.value = acc;
  out.ok = true;
  return out;
}

}  // namespace wf::parallel
