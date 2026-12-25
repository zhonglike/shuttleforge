// WEFTFORGE physics: shape registry + async cook pipeline
// (WF-M5-002). See shape_registry.h for the ownership contract.

#include "weftforge/physics/shape_registry.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <mutex>
#include <unordered_map>

#include "weftforge/core/job_system.h"

namespace wf::physics {

std::size_t cook_scale_bucket(std::uint64_t scale_measure) {
  if (scale_measure < 16) return 0;
  if (scale_measure < 256) return 1;
  if (scale_measure < 4096) return 2;
  if (scale_measure < 65536) return 3;
  return 4;
}

std::uint64_t shape_scale_measure(const ShapeDesc& desc) {
  switch (desc.kind) {
    case ShapeKind::ConvexHull:
      return desc.points.size();
    case ShapeKind::TriangleMesh:
      return desc.triangles.size();
    case ShapeKind::HeightField:
      return static_cast<std::uint64_t>(desc.grid_nx) * desc.grid_nz;
    case ShapeKind::Compound:
      return desc.children.size();
    default:
      return 1;
  }
}

const char* to_string(ShapeState state) {
  switch (state) {
    case ShapeState::Pending: return "Pending";
    case ShapeState::Cooking: return "Cooking";
    case ShapeState::Ready: return "Ready";
    case ShapeState::Failed: return "Failed";
    case ShapeState::Cancelled: return "Cancelled";
  }
  return "Unknown";
}

struct ShapeRegistry::Impl {
  struct Entry {
    ShapeHandle handle = kInvalidShapeHandle;
    ShapeDesc source;
    ShapeState state = ShapeState::Pending;
    std::shared_ptr<const CookedShape> cooked;
    Error error;
    std::size_t refcount = 0;
    bool pending_free = false;
    std::atomic<bool> cancel_flag{false};
    JobHandle job{};
    bool job_active = false;    // submitted, not yet finalized
    bool job_released = false;  // JobSystem record released
    // WF-M5-009 cook observability timestamps (reporting only).
    std::chrono::steady_clock::time_point queued_at{};
    std::chrono::steady_clock::time_point cook_started_at{};
    std::chrono::steady_clock::time_point cook_ended_at{};
    std::chrono::steady_clock::time_point cancel_requested_at{};
    bool cook_started = false;
    bool cook_ended = false;
    bool cancel_requested = false;
    bool is_recook = false;
    std::size_t source_bytes = 0;  // canonical source byte count
  };

  struct Cached {
    ShapeDesc source;
    std::shared_ptr<const CookedShape> cooked;
    std::size_t source_bytes = 0;
    // Bytes charged against the cache byte budget: retained
    // source + cooked geometry + BVH by standalone accounting
    // (shared compound children charged per entry, so the
    // budget is conservative; TD-M5-002-01 policy).
    std::size_t bytes = 0;
  };

  explicit Impl(ShapeRegistryConfig cfg) : config(cfg), cook_version(cfg.cook_version) {}

  ShapeRegistryConfig config;
  mutable std::mutex mutex;
  bool shutdown = false;
  std::uint32_t cook_version;
  std::unordered_map<ShapeHandle, std::shared_ptr<Entry>, ShapeHandleHash> entries;
  std::unordered_map<ShapeHandle, Cached, ShapeHandleHash> cache;
  std::deque<ShapeHandle> cache_order;
  std::vector<ShapeEvent> events;

  std::uint64_t requests = 0;
  std::uint64_t dedup_hits = 0;
  std::uint64_t cache_hits = 0;
  std::uint64_t cooks_started = 0;
  std::uint64_t cooks_succeeded = 0;
  std::uint64_t cooks_failed = 0;
  std::uint64_t cooks_cancelled = 0;
  std::uint64_t entries_freed = 0;
  // TD-M5-002-01 cache byte-budget accounting (WF-M5-009 P3).
  std::size_t cache_bytes_total = 0;
  std::uint64_t cache_evictions = 0;
  std::uint64_t cache_bytes_reclaimed = 0;
  // Accounting scratch (buckets retained across calls so the
  // step-end observatory publish stays allocation-free after
  // warmup; guarded by mutex like all Impl state).
  std::unordered_set<const CookedShape*> accounting_visited;
  std::unordered_set<const CookedShape*> accounting_cache_visited;
  // Bumped on every entry/cache mutation so callers can
  // cache ShapeMemoryAccounting between changes.
  std::uint64_t accounting_generation = 1;
  // WF-M5-009 cook observability accumulators.
  CookKindStats cook_by_kind[8];
  std::size_t cooking_peak = 0;
  // TD-04I: most recent hull cook statistics (guarded by mutex).
  detail::HullCookStats last_hull_stats;
  // WF-M6-016 runtime perf gate (guarded by mutex): trips
  // on consecutive slow permitted cooks; while tripped,
  // hull cooks auto-fallback to serial.
  detail::HullPerfGateMonitor hull_perf_gate;

  Status require_running() const {
    if (shutdown) return make_error(ErrorCode::ShutDown, "shape registry is shut down");
    return ok_status();
  }

  std::shared_ptr<Entry> find_entry(ShapeHandle handle) const {
    auto it = entries.find(handle);
    return it == entries.end() ? nullptr : it->second;
  }

  // Standalone charged bytes for one cache entry.
  static std::size_t cached_entry_bytes(std::size_t source_bytes,
                                        const std::shared_ptr<const CookedShape>& cooked) {
    std::size_t bytes = source_bytes;
    if (cooked) {
      std::size_t geometry = 0;
      std::size_t bvh = 0;
      std::unordered_set<const CookedShape*> visited;
      cooked->accounted_bytes(geometry, bvh, &visited);
      bytes += geometry + bvh;
    }
    return bytes;
  }

  // Removes one cache entry (promotion passes count_eviction=
  // false: the bytes move to a live entry, nothing is lost).
  void erase_cache_locked(std::unordered_map<ShapeHandle, Cached, ShapeHandleHash>::iterator it,
                          bool count_eviction) {
    cache_bytes_total -= it->second.bytes;
    if (count_eviction) {
      ++cache_evictions;
      cache_bytes_reclaimed += it->second.bytes;
    }
    cache.erase(it);
    ++accounting_generation;
  }

  // Evicts oldest-first until both cache bounds hold. A single
  // entry larger than the byte budget evicts itself: oversize
  // shapes are simply not retained.
  void enforce_cache_bounds_locked() {
    while (!cache_order.empty() &&
           (cache.size() > config.cache_capacity ||
            (config.cache_byte_budget > 0 && cache_bytes_total > config.cache_byte_budget))) {
      const ShapeHandle evict = cache_order.front();
      cache_order.pop_front();
      auto it = cache.find(evict);
      if (it != cache.end()) erase_cache_locked(it, true);
    }
  }

  // Terminal transition for a cook. Guarded by job_active so the
  // job function and the polling path cannot finalize twice.
  void finalize_locked(const std::shared_ptr<Entry>& entry, ShapeState state,
                       std::shared_ptr<const CookedShape> cooked, Error error) {
    if (!entry->job_active && entry->state != ShapeState::Cooking &&
        entry->state != ShapeState::Pending) {
      return;
    }
    // WF-M5-009: accumulate cook timing/latency samples at the
    // single terminal transition (exactly once per cook).
    {
      const auto now = std::chrono::steady_clock::now();
      const auto ms_between = [](std::chrono::steady_clock::time_point a,
                                 std::chrono::steady_clock::time_point b) {
        return std::chrono::duration<double, std::milli>(b - a).count();
      };
      CookKindStats& kind_stats = cook_by_kind[static_cast<std::size_t>(entry->source.kind)];
      if (entry->is_recook) ++kind_stats.recooks;
      if (entry->cook_started) {
        kind_stats.total_queue_ms += ms_between(entry->queued_at, entry->cook_started_at);
        ++kind_stats.queue_samples;
      }
      if (entry->cook_started && entry->cook_ended) {
        const double cook_ms = ms_between(entry->cook_started_at, entry->cook_ended_at);
        kind_stats.total_cook_ms += cook_ms;
        kind_stats.max_cook_ms = std::max(kind_stats.max_cook_ms, cook_ms);
        CookKindBucketStats& bucket =
            kind_stats.buckets[cook_scale_bucket(shape_scale_measure(entry->source))];
        ++bucket.cooks;
        bucket.total_cook_ms += cook_ms;
        bucket.max_cook_ms = std::max(bucket.max_cook_ms, cook_ms);
        kind_stats.total_finalize_ms += ms_between(entry->cook_ended_at, now);
        ++kind_stats.finalize_samples;
      }
      if (state == ShapeState::Cancelled && entry->cancel_requested) {
        kind_stats.total_cancel_latency_ms += ms_between(entry->cancel_requested_at, now);
        ++kind_stats.cancel_samples;
        if (!entry->cook_ended) {
          // Cancelled before the cook ran: finalize latency is
          // measured from the cancel request.
          kind_stats.total_finalize_ms += ms_between(entry->cancel_requested_at, now);
          ++kind_stats.finalize_samples;
        }
      }
      if (state == ShapeState::Ready) {
        ++kind_stats.cooks;
      } else if (state == ShapeState::Failed) {
        ++kind_stats.cooks_failed;
      } else {
        ++kind_stats.cooks_cancelled;
      }
    }
    entry->job_active = false;
    entry->state = state;
    entry->cooked = std::move(cooked);
    ++accounting_generation;
    entry->error = std::move(error);
    ShapeEvent event;
    event.handle = entry->handle;
    if (state == ShapeState::Ready) {
      event.kind = ShapeEvent::Kind::Ready;
      ++cooks_succeeded;
    } else if (state == ShapeState::Failed) {
      event.kind = ShapeEvent::Kind::Failed;
      event.error = entry->error;
      ++cooks_failed;
    } else {
      event.kind = ShapeEvent::Kind::Cancelled;
      ++cooks_cancelled;
    }
    events.push_back(std::move(event));
  }

  // Detects jobs that reached a terminal state without running
  // (cancelled while pending) and finalizes their entries; releases
  // JobSystem records of finalized jobs.
  void poll_jobs_locked() {
    if (config.job_system == nullptr) return;
    for (auto& [handle, entry] : entries) {
      (void)handle;
      if (!entry->job.valid() || entry->job_released) continue;
      if (entry->job_active) {
        auto result = config.job_system->wait(entry->job, 0.0);
        if (!result) {
          if (result.error().code == ErrorCode::Timeout) continue;
          // NotFound (record recycled): the job function finalized
          // the entry before the record could be recycled.
          entry->job_active = false;
          entry->job_released = true;
          continue;
        }
        if (result.value().cancelled) {
          finalize_locked(entry, ShapeState::Cancelled, nullptr, Error{});
        } else if (!result.value().succeeded && entry->job_active) {
          // Job function threw or was failed by the system without
          // publishing (defensive; cook_shape itself returns errors).
          finalize_locked(entry, ShapeState::Failed, nullptr,
                          make_error(ErrorCode::Internal,
                                     "shape cook job failed: " +
                                         result.value().error_message));
        }
      }
      if (!entry->job_active && !entry->job_released) {
        config.job_system->release(entry->job);
        entry->job_released = true;
      }
    }
  }

  // Runs the cook for an entry and publishes the outcome. Used by
  // the async job function and by the synchronous request path.
  void run_cook(const std::shared_ptr<Entry>& entry) {
    {
      std::lock_guard<std::mutex> lock(mutex);
      if (entry->cancel_flag.load(std::memory_order_relaxed)) {
        finalize_locked(entry, ShapeState::Cancelled, nullptr, Error{});
        return;
      }
      entry->state = ShapeState::Cooking;
      entry->cook_started = true;
      entry->cook_started_at = std::chrono::steady_clock::now();
      std::size_t cooking = 0;
      for (const auto& [handle, other] : entries) {
        (void)handle;
        if (other->state == ShapeState::Cooking) ++cooking;
      }
      cooking_peak = std::max(cooking_peak, cooking);
    }
    ShapeCookOptions cook_options;
    detail::HullCookStats hull_stats;
    if (config.hull_internal_parallel) {
      cook_options.hull_internal_parallel = true;
      cook_options.hull_min_points = config.hull_min_points;
      cook_options.job_system = config.job_system;
      cook_options.hull_stats = &hull_stats;
      cook_options.hull_perf_gate = &hull_perf_gate;
      // floor(workers / active_cooks))); the cook thread
      // work-helps, so sub-build jobs never block the pool.
      std::uint32_t degree = 1;
      if (config.job_system != nullptr) {
        std::size_t active = 1;
        {
          std::lock_guard<std::mutex> lock(mutex);
          active = 0;
          for (const auto& [handle, other] : entries) {
            (void)handle;
            if (other->state == ShapeState::Cooking) ++active;
          }
          active = std::max<std::size_t>(active, 1);
        }
        const std::size_t workers = config.job_system->worker_count();
        degree = static_cast<std::uint32_t>(
            std::max<std::size_t>(1, workers / active));
      }
      cook_options.hull_degree = degree;
    } else {
      cook_options.hull_stats = &hull_stats;
    }
    auto result = cook_shape(entry->source, &entry->cancel_flag, cook_options);
    std::lock_guard<std::mutex> lock(mutex);
    if (entry->source.kind == ShapeKind::ConvexHull) {
      last_hull_stats = hull_stats;
    }
    entry->cook_ended = true;
    entry->cook_ended_at = std::chrono::steady_clock::now();
    if (entry->cancel_flag.load(std::memory_order_relaxed)) {
      finalize_locked(entry, ShapeState::Cancelled, nullptr, Error{});
    } else if (result) {
      finalize_locked(entry, ShapeState::Ready, result.value(), Error{});
    } else {
      finalize_locked(entry, ShapeState::Failed, nullptr, result.error());
    }
  }

  // Submits (async) or runs (sync) the cook for a fresh Pending
  // entry. Caller holds the lock; the sync path drops it around
  // the cook via run_cook's own locking pattern.
  void start_cook_locked(const std::shared_ptr<Entry>& entry, bool recook = false) {
    ++cooks_started;
    entry->queued_at = std::chrono::steady_clock::now();
    entry->cook_started = false;
    entry->cook_ended = false;
    entry->cancel_requested = false;
    entry->is_recook = recook;
    entry->state = ShapeState::Pending;
    entry->error = Error{};
    entry->cooked.reset();
    entry->cancel_flag.store(false, std::memory_order_relaxed);
    entry->job = JobHandle{};
    entry->job_released = false;
    if (config.job_system == nullptr) {
      entry->job_active = true;  // finalized by run_cook below
      return;                    // caller runs run_cook after unlocking
    }
    auto self = shared_from_this_weak();
    auto submitted = config.job_system->submit(
        [self, entry](JobContext& ctx) {
          (void)ctx;  // cancellation flows through entry->cancel_flag
          if (auto impl = self.lock()) impl->run_cook(entry);
        },
        JobPriority::Normal);
    if (!submitted) {
      entry->job_active = true;
      finalize_locked(entry, ShapeState::Failed, nullptr, submitted.error());
      return;
    }
    entry->job = submitted.value();
    entry->job_active = true;
  }

  // Impl is always owned through shared_ptr by ShapeRegistry; jobs
  // capture a weak_ptr so a late job cannot resurrect a dead core.
  std::weak_ptr<Impl> weak_self;
  std::weak_ptr<Impl> shared_from_this_weak() { return weak_self; }
};

ShapeRegistry::ShapeRegistry(ShapeRegistryConfig config)
    : impl_(std::make_shared<Impl>(config)) {
  impl_->weak_self = impl_;
  if (impl_->cook_version == 0) impl_->cook_version = kCollisionCookVersion;
}

ShapeRegistry::~ShapeRegistry() { shutdown(); }

void ShapeRegistry::shutdown() {
  std::vector<JobHandle> jobs;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (impl_->shutdown) return;
    impl_->shutdown = true;
    for (auto& [handle, entry] : impl_->entries) {
      (void)handle;
      if (entry->job_active) {
        entry->cancel_flag.store(true, std::memory_order_relaxed);
        if (entry->job.valid()) jobs.push_back(entry->job);
      }
    }
  }
  if (impl_->config.job_system != nullptr) {
    for (JobHandle job : jobs) impl_->config.job_system->cancel(job);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    for (JobHandle job : jobs) {
      const double remaining =
          std::chrono::duration<double>(deadline - std::chrono::steady_clock::now()).count();
      if (remaining <= 0.0) break;
      (void)impl_->config.job_system->wait(job, remaining);
    }
  }
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
}

bool ShapeRegistry::is_shutdown() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return impl_->shutdown;
}

std::uint32_t ShapeRegistry::cook_version() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return impl_->cook_version;
}

Result<ShapeHandle> ShapeRegistry::request_shape(const ShapeDesc& desc) {
  if (Status status = validate_shape_desc(desc); !status) return status.error();
  const std::array<std::uint8_t, 32> hash = shape_content_hash(desc);
  std::shared_ptr<Impl::Entry> sync_entry;
  ShapeHandle handle;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (Status status = impl_->require_running(); !status) return status.error();
    ++impl_->requests;
    handle = ShapeHandle{hash, impl_->cook_version};
    if (auto existing = impl_->find_entry(handle)) {
      existing->refcount += 1;
      existing->pending_free = false;
      ++impl_->dedup_hits;
      return handle;
    }
    auto cache_it = impl_->cache.find(handle);
    if (cache_it != impl_->cache.end()) {
      auto entry = std::make_shared<Impl::Entry>();
      entry->handle = handle;
      entry->source = cache_it->second.source;
      entry->source_bytes = cache_it->second.source_bytes;
      entry->cooked = cache_it->second.cooked;
      entry->state = ShapeState::Ready;
      entry->refcount = 1;
      impl_->entries.emplace(handle, entry);
      ++impl_->accounting_generation;
      impl_->erase_cache_locked(cache_it, false);  // promotion, not eviction
      impl_->cache_order.erase(
          std::remove(impl_->cache_order.begin(), impl_->cache_order.end(), handle),
          impl_->cache_order.end());
      ++impl_->cache_hits;
      return handle;
    }
    auto entry = std::make_shared<Impl::Entry>();
    entry->handle = handle;
    entry->source = desc;
    entry->source_bytes = canonical_shape_bytes(desc).size();
    entry->refcount = 1;
    impl_->entries.emplace(handle, entry);
    ++impl_->accounting_generation;
    impl_->start_cook_locked(entry);
    if (impl_->config.job_system == nullptr && entry->job_active) {
      sync_entry = entry;  // cook inline after unlocking
    }
  }
  if (sync_entry) impl_->run_cook(sync_entry);
  return handle;
}

Status ShapeRegistry::acquire_shape(ShapeHandle handle) {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (Status status = impl_->require_running(); !status) return status;
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  if (handle.version != impl_->cook_version) {
    return make_error(ErrorCode::ParseError,
                      "shape cook version " + std::to_string(handle.version) +
                          " is stale (current " + std::to_string(impl_->cook_version) +
                          "); recook required");
  }
  entry->refcount += 1;
  entry->pending_free = false;
  return ok_status();
}

Status ShapeRegistry::release_shape(ShapeHandle handle) {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (Status status = impl_->require_running(); !status) return status;
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  if (entry->refcount == 0) {
    return make_error(ErrorCode::InvalidArgument, "shape refcount underflow");
  }
  entry->refcount -= 1;
  if (entry->refcount == 0) entry->pending_free = true;
  return ok_status();
}

bool ShapeRegistry::shape_registered(ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return impl_->find_entry(handle) != nullptr;
}

Result<std::size_t> ShapeRegistry::shape_refcount(ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  return entry->refcount;
}

Result<ShapeState> ShapeRegistry::shape_state(ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  return entry->state;
}

Result<std::optional<Error>> ShapeRegistry::shape_error(ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  if (entry->state != ShapeState::Failed) return std::optional<Error>{};
  return std::optional<Error>{entry->error};
}

Result<std::vector<std::uint8_t>> ShapeRegistry::canonical_bytes(
    ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (impl_->shutdown)
    return make_error(ErrorCode::ShutDown, "shape registry is shut down");
  if (auto entry = impl_->find_entry(handle)) return canonical_shape_bytes(entry->source);
  auto cache_it = impl_->cache.find(handle);
  if (cache_it != impl_->cache.end())
    return canonical_shape_bytes(cache_it->second.source);
  return make_error(ErrorCode::NotFound, "shape handle is not registered");
}

Result<std::shared_ptr<const CookedShape>> ShapeRegistry::cooked_shape(
    ShapeHandle handle) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  switch (entry->state) {
    case ShapeState::Ready:
      return entry->cooked;
    case ShapeState::Failed:
      return entry->error;
    case ShapeState::Cancelled:
      return make_error(ErrorCode::Unavailable,
                        "shape cook was cancelled; retry_cook to cook again");
    case ShapeState::Pending:
    case ShapeState::Cooking:
      return make_error(ErrorCode::Unavailable,
                        std::string("shape cook not finished (state ") +
                            to_string(entry->state) + ")");
  }
  return make_error(ErrorCode::Internal, "unknown shape state");
}

Status ShapeRegistry::cancel_cook(ShapeHandle handle) {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (Status status = impl_->require_running(); !status) return status;
  auto entry = impl_->find_entry(handle);
  if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
  if (entry->state != ShapeState::Pending && entry->state != ShapeState::Cooking) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("shape cook is not running (state ") +
                          to_string(entry->state) + ")");
  }
  if (!entry->cancel_requested) {
    entry->cancel_requested = true;
    entry->cancel_requested_at = std::chrono::steady_clock::now();
  }
  entry->cancel_flag.store(true, std::memory_order_relaxed);
  if (impl_->config.job_system != nullptr && entry->job.valid()) {
    impl_->config.job_system->cancel(entry->job);
  }
  impl_->poll_jobs_locked();
  return ok_status();
}

Status ShapeRegistry::retry_cook(ShapeHandle handle) {
  std::shared_ptr<Impl::Entry> sync_entry;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (Status status = impl_->require_running(); !status) return status;
    auto entry = impl_->find_entry(handle);
    if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
    impl_->poll_jobs_locked();
    if (entry->state != ShapeState::Failed && entry->state != ShapeState::Cancelled) {
      return make_error(ErrorCode::InvalidArgument,
                        std::string("shape cook is not retryable in state ") +
                            to_string(entry->state));
    }
    if (handle.version != impl_->cook_version) {
      return make_error(ErrorCode::ParseError,
                        "shape cook version " + std::to_string(handle.version) +
                            " is stale (current " + std::to_string(impl_->cook_version) +
                            "); recook required");
    }
    impl_->start_cook_locked(entry, true);  // retry recooks the retained source
    if (impl_->config.job_system == nullptr && entry->job_active) sync_entry = entry;
  }
  if (sync_entry) impl_->run_cook(sync_entry);
  return ok_status();
}

Result<ShapeState> ShapeRegistry::wait_ready(ShapeHandle handle, double timeout_seconds) {
  const auto deadline =
      std::chrono::steady_clock::now() +
      std::chrono::duration_cast<std::chrono::steady_clock::duration>(
          std::chrono::duration<double>(std::max(timeout_seconds, 0.0)));
  while (true) {
    JobHandle job{};
    {
      std::lock_guard<std::mutex> lock(impl_->mutex);
      impl_->poll_jobs_locked();
      auto entry = impl_->find_entry(handle);
      if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
      if (entry->state == ShapeState::Ready || entry->state == ShapeState::Failed ||
          entry->state == ShapeState::Cancelled) {
        return entry->state;
      }
      job = entry->job;
    }
    const double remaining =
        std::chrono::duration<double>(deadline - std::chrono::steady_clock::now()).count();
    if (remaining <= 0.0) {
      return make_error(ErrorCode::Timeout, "shape cook did not finish within the bound");
    }
    if (impl_->config.job_system != nullptr && job.valid()) {
      (void)impl_->config.job_system->wait(job, remaining);
    } else {
      // Synchronous registry: cooks finish inside request/retry, so
      // a non-terminal state here means shutdown raced us; re-check.
      std::lock_guard<std::mutex> lock(impl_->mutex);
      auto entry = impl_->find_entry(handle);
      if (!entry) return make_error(ErrorCode::NotFound, "shape handle is not registered");
      return entry->state;
    }
  }
}

Status ShapeRegistry::set_cook_version(std::uint32_t version) {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (Status status = impl_->require_running(); !status) return status;
  if (version == 0) return make_error(ErrorCode::InvalidArgument, "cook version must be > 0");
  if (version == impl_->cook_version) return ok_status();
  impl_->cook_version = version;
  // Old-version cache entries are reclaimed (counted as
  // evictions: their bytes are released, live entries keep
  // their geometry and sources for recook).
  while (!impl_->cache.empty()) {
    impl_->erase_cache_locked(impl_->cache.begin(), true);
  }
  impl_->cache_order.clear();
  return ok_status();
}

Result<ShapeHandle> ShapeRegistry::recook_shape(ShapeHandle old_handle) {
  ShapeDesc source;
  {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (Status status = impl_->require_running(); !status) return status.error();
    if (auto entry = impl_->find_entry(old_handle)) {
      source = entry->source;
    } else {
      auto cache_it = impl_->cache.find(old_handle);
      if (cache_it == impl_->cache.end()) {
        return make_error(ErrorCode::ParseError,
                          "shape source data absent; cannot recook stale handle");
      }
      source = cache_it->second.source;
    }
  }
  auto requested = request_shape(source);
  if (requested) {
    // Attribute the cook to the recook path exactly once: if it
    // already finalized (synchronous cook), count directly;
    // otherwise flag the entry so finalize counts it.
    std::lock_guard<std::mutex> lock(impl_->mutex);
    if (auto entry = impl_->find_entry(requested.value())) {
      if (entry->state == ShapeState::Ready || entry->state == ShapeState::Failed ||
          entry->state == ShapeState::Cancelled) {
        ++impl_->cook_by_kind[static_cast<std::size_t>(entry->source.kind)].recooks;
      } else {
        entry->is_recook = true;
      }
    }
  }
  return requested;
}

void ShapeRegistry::step_boundary() {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (impl_->shutdown) return;
  impl_->poll_jobs_locked();
  std::vector<ShapeHandle> to_free;
  for (auto& [handle, entry] : impl_->entries) {
    if (entry->refcount != 0 || !entry->pending_free) continue;
    if (entry->job_active) {
      // Nobody wants this shape anymore; stop the cook and free at
      // a later boundary once the job finalizes.
      if (!entry->cancel_requested) {
        entry->cancel_requested = true;
        entry->cancel_requested_at = std::chrono::steady_clock::now();
      }
      entry->cancel_flag.store(true, std::memory_order_relaxed);
      if (impl_->config.job_system != nullptr && entry->job.valid()) {
        impl_->config.job_system->cancel(entry->job);
      }
      continue;
    }
    to_free.push_back(handle);
  }
  for (ShapeHandle handle : to_free) {
    auto it = impl_->entries.find(handle);
    if (it == impl_->entries.end()) continue;
    if (it->second->state == ShapeState::Ready && impl_->config.cache_capacity > 0 &&
        handle.version == impl_->cook_version) {
      Impl::Cached cached;
      cached.source = it->second->source;
      cached.cooked = it->second->cooked;
      cached.source_bytes = it->second->source_bytes;
      cached.bytes =
          Impl::cached_entry_bytes(cached.source_bytes, cached.cooked);
      if (auto stale = impl_->cache.find(handle); stale != impl_->cache.end()) {
        impl_->erase_cache_locked(stale, true);
        impl_->cache_order.erase(
            std::remove(impl_->cache_order.begin(), impl_->cache_order.end(), handle),
            impl_->cache_order.end());
      }
      impl_->cache[handle] = std::move(cached);
      ++impl_->accounting_generation;
      impl_->cache_bytes_total += impl_->cache[handle].bytes;
      impl_->cache_order.push_back(handle);
      impl_->enforce_cache_bounds_locked();
    }
    impl_->entries.erase(it);
    ++impl_->accounting_generation;
    ++impl_->entries_freed;
  }
}

std::vector<ShapeEvent> ShapeRegistry::drain_events() {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
  std::vector<ShapeEvent> drained = std::move(impl_->events);
  impl_->events.clear();
  std::stable_sort(drained.begin(), drained.end(),
                   [](const ShapeEvent& a, const ShapeEvent& b) { return a.handle < b.handle; });
  return drained;
}

std::size_t ShapeRegistry::clear_cache() {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  const std::size_t reclaimed = impl_->cache_bytes_total;
  while (!impl_->cache.empty()) {
    impl_->erase_cache_locked(impl_->cache.begin(), true);
  }
  impl_->cache_order.clear();
  return reclaimed;
}

ShapeRegistryStats ShapeRegistry::stats() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
  ShapeRegistryStats stats;
  stats.entries = impl_->entries.size();
  for (const auto& [handle, entry] : impl_->entries) {
    (void)handle;
    switch (entry->state) {
      case ShapeState::Ready:
        ++stats.entries_ready;
        if (entry->cooked) stats.cooked_bytes += entry->cooked->estimated_bytes();
        break;
      case ShapeState::Pending:
      case ShapeState::Cooking:
        ++stats.entries_cooking;
        break;
      case ShapeState::Failed:
        ++stats.entries_failed;
        break;
      case ShapeState::Cancelled:
        ++stats.entries_cancelled;
        break;
    }
  }
  stats.cache_entries = impl_->cache.size();
  stats.cache_capacity = impl_->config.cache_capacity;
  stats.cache_bytes = impl_->cache_bytes_total;
  stats.cache_byte_budget = impl_->config.cache_byte_budget;
  stats.cache_evictions = impl_->cache_evictions;
  stats.cache_bytes_reclaimed = impl_->cache_bytes_reclaimed;
  for (const auto& [handle, cached] : impl_->cache) {
    (void)handle;
    if (cached.cooked) stats.cooked_bytes += cached.cooked->estimated_bytes();
  }
  stats.requests = impl_->requests;
  stats.dedup_hits = impl_->dedup_hits;
  stats.cache_hits = impl_->cache_hits;
  stats.cooks_started = impl_->cooks_started;
  stats.cooks_succeeded = impl_->cooks_succeeded;
  stats.cooks_failed = impl_->cooks_failed;
  stats.cooks_cancelled = impl_->cooks_cancelled;
  stats.entries_freed = impl_->entries_freed;
  return stats;
}

detail::HullCookStats ShapeRegistry::last_hull_cook_stats() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return impl_->last_hull_stats;
}

detail::HullPerfGateSnapshot ShapeRegistry::hull_perf_gate_snapshot() const {
  return impl_->hull_perf_gate.snapshot();
}

void ShapeRegistry::reset_hull_perf_gate() { impl_->hull_perf_gate.reset(); }

ShapeCookObservability ShapeRegistry::cook_observability() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  impl_->poll_jobs_locked();
  ShapeCookObservability out;
  for (std::size_t i = 0; i < 8; ++i) {
    out.by_kind[i] = impl_->cook_by_kind[i];
    out.total_cooks += impl_->cook_by_kind[i].cooks + impl_->cook_by_kind[i].cooks_failed +
                       impl_->cook_by_kind[i].cooks_cancelled;
    out.total_cook_ms += impl_->cook_by_kind[i].total_cook_ms;
  }
  for (const auto& [handle, entry] : impl_->entries) {
    (void)handle;
    if (entry->state == ShapeState::Cooking) ++out.cooking_now;
  }
  out.cooking_peak = impl_->cooking_peak;
  return out;
}

ShapeMemoryAccounting ShapeRegistry::memory_accounting() const {
  ShapeMemoryAccounting out;
  memory_accounting_into(out);
  return out;
}

std::uint64_t ShapeRegistry::accounting_generation() const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  return impl_->accounting_generation;
}

void ShapeRegistry::memory_accounting_into(ShapeMemoryAccounting& out) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  out = ShapeMemoryAccounting{};
  out.entries = impl_->entries.size();
  out.cache_entries = impl_->cache.size();
  std::unordered_set<const CookedShape*>& visited = impl_->accounting_visited;
  visited.clear();
  for (const auto& [handle, entry] : impl_->entries) {
    (void)handle;
    out.source_bytes_in_use += entry->source_bytes;
    if (entry->cooked) {
      std::size_t geometry = 0;
      std::size_t bvh = 0;
      entry->cooked->accounted_bytes(geometry, bvh, &visited);
      out.cooked_bytes_in_use += geometry;
      out.bvh_bytes_in_use += bvh;
    }
  }
  out.cooked_shapes_in_use = visited.size();
  std::unordered_set<const CookedShape*>& cache_visited =
      impl_->accounting_cache_visited;
  cache_visited.clear();
  for (const auto& [handle, cached] : impl_->cache) {
    (void)handle;
    out.source_bytes_evictable += cached.source_bytes;
    if (cached.cooked) {
      std::size_t geometry = 0;
      std::size_t bvh = 0;
      // A cached shape still referenced by a live entry (shared
      // compound child) is in-use, not evictable: the shared
      // visited set makes its bytes count once, as in-use.
      cached.cooked->accounted_bytes(geometry, bvh, &visited);
      out.cache_bytes_evictable += geometry + bvh;
      cache_visited.insert(cached.cooked.get());
    }
  }
  out.cooked_shapes_cached = cache_visited.size();
  out.cache_byte_budget = impl_->config.cache_byte_budget;
  out.cache_bytes_charged = impl_->cache_bytes_total;
  out.cache_evictions = impl_->cache_evictions;
  out.cache_bytes_reclaimed = impl_->cache_bytes_reclaimed;
}

}  // namespace wf::physics
