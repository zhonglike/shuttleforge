#pragma once

// Shuttleforge runtime resource manager (2026-12-25, clean-room).
//
// Complements, does not replace:
//  - assets/asset_foundation.h  AssetRegistry (provenance / license /
//    cook order -- build-time identity of an asset),
//  - core/resource_handle.h     generational Handle<T> (slot reuse),
//  - core/job_system.h          general job graph (not wired here).
// This layer is the *runtime* side: who holds a resource, when its
// bytes arrive, when they may leave, and what happens when the source
// changes under a live resource (hot reload).
//
// Model, honestly scoped:
//  - Payload is an opaque byte blob. Typed decoding (mesh/texture/
//    audio) belongs to the import parsers / RHI upload path, not here.
//  - "Async" is a deterministic two-phase simulation: acquire() queues
//    load jobs, pump_loads() executes the injected loader (in-memory
//    source in tests), finalize() publishes completions on the calling
//    ("main") thread under a count/byte budget so a frame never eats
//    an unbounded finalize spike. There are NO worker threads and NO
//    real file IO in this header; a file-backed LoaderFn and JobSystem
//    dispatch are integration work, NOT_VERIFIED here.
//  - A parent load only runs after its dependencies are Ready
//    (finalized). Per frame the intended cadence is pump_loads() then
//    finalize(); pumping alone will stall parents behind unfinalized
//    dependencies by design, it is not a deadlock bug.
//  - Hot reload never mutates bytes under a live handle. A successful
//    reload publishes a NEW generation; old handles keep reading the
//    old payload until released, new acquires get the new version.
//    Dependents keep the old generation alive through their internal
//    dependency reference until they unload or are rebuilt against
//    the new generation -- they are notified, never silently swapped.
//    A failed reload keeps the old version current and reports a
//    named error. File watching is NOT done here: the caller injects
//    change events via notify_changed().
//  - Pointers from get() are invalidated by any later manager call
//    that finalizes, unloads, evicts or reloads. Copy what you keep.
//  - Single-threaded. All calls from one thread (the frame thread).
//    Worker-thread loading (2026-12-25 file-IO batch) goes through
//    take_runnable_jobs()/complete_dispatched(): the manager hands
//    runnable jobs out, an external pool (assets/resource_file_io.h)
//    executes the loader off-thread, and completions come back via
//    complete_dispatched() + finalize() on the frame thread. The
//    synchronous pump_loads() path is unchanged and remains the
//    deterministic mode. Optional provenance gate: with
//    set_require_provenance(true), resources registered without
//    source/license fail loads as ProvenanceMissing (default off,
//    existing behavior unchanged).

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace wf::assets {

enum class ResourceState : std::uint32_t {
  Unloaded = 0,   // registered, no bytes resident
  Loading = 1,    // queued, loading, or complete awaiting finalize
  Ready = 2,      // bytes resident and readable via get()
  Failed = 3,     // last load failed; acquire() retries
  Unloading = 4,  // zero-ref, queued for delayed unload; acquire cancels
};

enum class LoadPriority : std::uint32_t {
  Low = 0,
  Normal = 1,
  High = 2,
  Critical = 3,
};

enum class ResourceError : std::uint32_t {
  None = 0,
  UnknownResource,     // id never registered
  DuplicateResource,   // register() with an existing id
  UnknownDependency,   // dependency id never registered
  DependencyCycle,     // dependency graph has a cycle (path in detail)
  DependencyFailed,    // a dependency failed; loader not even called
  LoadFailed,          // loader reported failure (detail = loader error)
  NoLoaderConfigured,  // pump with no LoaderFn set
  StaleHandle,         // generation mismatch / slot already unloaded
  DoubleRelease,       // release() with refcount already zero
  NotReady,            // get() while Loading/Unloaded
  Unloading,           // get() while queued for delayed unload
  WeakExpired,         // weak lock after unload / generation moved on
  InvalidConfig,       // bad budget / pressure level / empty id
  ReloadNotReady,      // notify_changed on a Failed resource
  LoadCancelled,       // queued load/reload cancelled before start
  ProvenanceMissing,   // provenance gate on, source/license missing
  NotCancellable,      // no queued job, or already dispatched/running
};

inline const char* resource_error_name(ResourceError e) {
  switch (e) {
    case ResourceError::None: return "None";
    case ResourceError::UnknownResource: return "UnknownResource";
    case ResourceError::DuplicateResource: return "DuplicateResource";
    case ResourceError::UnknownDependency: return "UnknownDependency";
    case ResourceError::DependencyCycle: return "DependencyCycle";
    case ResourceError::DependencyFailed: return "DependencyFailed";
    case ResourceError::LoadFailed: return "LoadFailed";
    case ResourceError::NoLoaderConfigured: return "NoLoaderConfigured";
    case ResourceError::StaleHandle: return "StaleHandle";
    case ResourceError::DoubleRelease: return "DoubleRelease";
    case ResourceError::NotReady: return "NotReady";
    case ResourceError::Unloading: return "Unloading";
    case ResourceError::WeakExpired: return "WeakExpired";
    case ResourceError::InvalidConfig: return "InvalidConfig";
    case ResourceError::ReloadNotReady: return "ReloadNotReady";
    case ResourceError::LoadCancelled: return "LoadCancelled";
    case ResourceError::ProvenanceMissing: return "ProvenanceMissing";
    case ResourceError::NotCancellable: return "NotCancellable";
  }
  return "UnknownErrorCode";
}

struct ResourceHandle {
  std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
  std::uint32_t generation = 0;
  bool valid() const {
    return index != std::numeric_limits<std::uint32_t>::max();
  }
  bool operator==(const ResourceHandle& o) const {
    return index == o.index && generation == o.generation;
  }
  bool operator!=(const ResourceHandle& o) const { return !(*this == o); }
};

struct WeakResourceHandle {
  std::uint32_t index = std::numeric_limits<std::uint32_t>::max();
  std::uint32_t generation = 0;
  std::string id;
  bool valid() const {
    return index != std::numeric_limits<std::uint32_t>::max();
  }
};

template <typename T>
struct ResourceResult {
  ResourceError error = ResourceError::None;
  std::string detail;
  std::optional<T> value;
  bool ok() const { return error == ResourceError::None && value.has_value(); }
  static ResourceResult success(T v) {
    ResourceResult r;
    r.value = std::move(v);
    return r;
  }
  static ResourceResult failure(ResourceError e, std::string d = {}) {
    ResourceResult r;
    r.error = e;
    r.detail = std::move(d);
    return r;
  }
};

struct ResourceStatus {
  ResourceError error = ResourceError::None;
  std::string detail;
  bool ok() const { return error == ResourceError::None; }
  static ResourceStatus success() { return {}; }
  static ResourceStatus failure(ResourceError e, std::string d = {}) {
    ResourceStatus s;
    s.error = e;
    s.detail = std::move(d);
    return s;
  }
};

struct LoadOutcome {
  bool ok = false;
  std::vector<std::uint8_t> bytes;
  std::string error;
  static LoadOutcome success(std::vector<std::uint8_t> b) {
    LoadOutcome o;
    o.ok = true;
    o.bytes = std::move(b);
    return o;
  }
  static LoadOutcome failure(std::string e) {
    LoadOutcome o;
    o.ok = false;
    o.error = std::move(e);
    return o;
  }
};

// Injected byte source. (id, version) -> outcome. Tests use an
// in-memory map; a real file/archive source is integration work.
using LoaderFn =
    std::function<LoadOutcome(const std::string& id, std::uint32_t version)>;

struct ResourceCallbacks {
  // Zero-ref cache entry chosen for eviction (bytes about to leave).
  std::function<void(const std::string& id, std::size_t bytes)> on_evict;
  // Hot reload published a new version.
  std::function<void(const std::string& id, std::uint32_t old_version,
                     std::uint32_t new_version)>
      on_reloaded;
  // Hot reload failed; old version remains current.
  std::function<void(const std::string& id, const std::string& error)>
      on_reload_failed;
  // A Ready/Loading dependent of a reloaded resource. Notification
  // only: dependents are NOT auto-reloaded (their bytes may embed
  // the dependency; rebuilding them is the caller's decision).
  std::function<void(const std::string& dependent_id,
                     const std::string& changed_id,
                     std::uint32_t new_version)>
      on_dependent_notified;
};

struct ResourceStats {
  std::uint64_t cache_hits = 0;     // acquire found Ready bytes
  std::uint64_t cache_misses = 0;   // acquire started a load
  std::uint64_t load_joins = 0;     // acquire joined an in-flight load
  std::uint64_t loads_completed = 0;
  std::uint64_t loads_failed = 0;
  std::uint64_t reloads_completed = 0;
  std::uint64_t reloads_failed = 0;
  std::uint64_t evictions = 0;
  std::uint64_t unloads = 0;
  std::uint64_t bytes_loaded = 0;
  std::uint64_t bytes_evicted = 0;
};

class ResourceManager {
 public:
  struct RegisterOptions {
    std::vector<std::string> dependencies;
    bool pinned = false;  // pinned zero-ref bytes are never evicted
    // Provenance for the optional license gate (see
    // set_require_provenance). Empty = unknown rights.
    std::string source;
    std::string license;
  };

  struct Provenance {
    std::string source;
    std::string license;
  };

  // A runnable job handed out for off-thread execution. Feed the
  // outcome back through complete_dispatched() exactly once.
  struct DispatchedJob {
    std::uint32_t index = 0;
    std::string id;
    std::uint32_t version = 0;  // version the loader should produce
    bool reload = false;
  };

  void set_loader(LoaderFn loader) { loader_ = std::move(loader); }

  // Optional license gate (default OFF): when on, a load/reload of a
  // resource registered without source or license completes as
  // ProvenanceMissing and the loader is never called. Applies to
  // both the synchronous pump and dispatched worker jobs.
  void set_require_provenance(bool require) {
    require_provenance_ = require;
  }
  bool require_provenance() const { return require_provenance_; }
  std::optional<Provenance> provenance_of(const std::string& id) const {
    auto it = current_.find(id);
    if (it == current_.end()) return std::nullopt;
    const Entry& e = entries_[it->second];
    return Provenance{e.source, e.license};
  }
  void set_callbacks(ResourceCallbacks cb) { callbacks_ = std::move(cb); }

  // Byte budget for zero-ref Ready bytes kept in cache. Referenced or
  // pinned bytes never count against eviction (they cannot leave),
  // so resident memory can exceed the budget; over_budget_bytes()
  // reports only the evictable excess that could not be shed because
  // everything left is pinned.
  ResourceStatus set_cache_budget(std::size_t bytes) {
    cache_budget_ = bytes;
    trim_cache();
    return ResourceStatus::success();
  }
  std::size_t cache_budget() const { return cache_budget_; }
  std::size_t effective_cache_budget() const {
    static constexpr std::size_t kPct[4] = {100, 75, 50, 25};
    return cache_budget_ * kPct[pressure_] / 100;
  }
  // 0 = none, 1 = moderate, 2 = high, 3 = critical. Higher pressure
  // shrinks the effective cache budget and trims immediately.
  ResourceStatus set_memory_pressure(std::uint32_t level) {
    if (level > 3) {
      return ResourceStatus::failure(ResourceError::InvalidConfig,
                                     "pressure level must be 0..3");
    }
    pressure_ = level;
    trim_cache();
    return ResourceStatus::success();
  }
  std::uint32_t memory_pressure() const { return pressure_; }

  ResourceStatus register_resource(const std::string& id) {
    return register_resource(id, RegisterOptions{});
  }
  ResourceStatus register_resource(const std::string& id,
                                   RegisterOptions options) {
    if (id.empty()) {
      return ResourceStatus::failure(ResourceError::InvalidConfig,
                                     "empty resource id");
    }
    if (current_.count(id) != 0) {
      return ResourceStatus::failure(ResourceError::DuplicateResource, id);
    }
    Entry e;
    e.id = id;
    e.deps = std::move(options.dependencies);
    e.pinned = options.pinned;
    e.source = std::move(options.source);
    e.license = std::move(options.license);
    const auto index = static_cast<std::uint32_t>(entries_.size());
    entries_.push_back(std::move(e));
    current_[id] = index;
    return ResourceStatus::success();
  }

  bool is_registered(const std::string& id) const {
    return current_.count(id) != 0;
  }

  // Take a strong reference. Ready bytes = cache hit; in-flight load
  // = join; otherwise queue this resource and, first, its dependency
  // closure (dependencies inherit at least the parent's priority).
  // The whole closure is validated before anything is queued, so a
  // cycle/unknown dependency leaves no partial load behind.
  ResourceResult<ResourceHandle> acquire(
      const std::string& id, LoadPriority priority = LoadPriority::Normal) {
    auto it = current_.find(id);
    if (it == current_.end()) {
      return ResourceResult<ResourceHandle>::failure(
          ResourceError::UnknownResource, id);
    }
    Entry& entry = entries_[it->second];
    if (entry.state == ResourceState::Ready) {
      ++stats_.cache_hits;
      ++entry.refcount;
      touch(entry);
      return ResourceResult<ResourceHandle>::success(handle_of(it->second));
    }
    if (entry.state == ResourceState::Unloading) {
      // Cancel the delayed unload: bytes never left.
      entry.state = ResourceState::Ready;
      ++stats_.cache_hits;
      ++entry.refcount;
      touch(entry);
      return ResourceResult<ResourceHandle>::success(handle_of(it->second));
    }
    if (entry.state == ResourceState::Loading) {
      ++stats_.load_joins;
      ++entry.refcount;
      boost_queued(it->second, priority);
      return ResourceResult<ResourceHandle>::success(handle_of(it->second));
    }
    // Unloaded or Failed (retry): validate closure, then cascade.
    std::vector<std::string> closure;
    ResourceStatus valid = validate_closure(id, &closure);
    if (!valid.ok()) {
      return ResourceResult<ResourceHandle>::failure(valid.error,
                                                     valid.detail);
    }
    ++stats_.cache_misses;
    start_load_cascade(id, priority);
    Entry& started = entries_[current_[id]];
    ++started.refcount;
    return ResourceResult<ResourceHandle>::success(handle_of(current_[id]));
  }

  ResourceStatus release(ResourceHandle handle) {
    Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceStatus::failure(ResourceError::StaleHandle);
    }
    if (entry->refcount == 0) {
      return ResourceStatus::failure(ResourceError::DoubleRelease, entry->id);
    }
    --entry->refcount;
    if (entry->refcount == 0) {
      touch(*entry);
      if (entry->superseded) {
        queue_unload(handle.index);
      } else {
        trim_cache();
      }
    }
    return ResourceStatus::success();
  }

  ResourceResult<WeakResourceHandle> make_weak(ResourceHandle handle) const {
    const Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceResult<WeakResourceHandle>::failure(
          ResourceError::StaleHandle);
    }
    WeakResourceHandle w;
    w.index = handle.index;
    w.generation = handle.generation;
    w.id = entry->id;
    return ResourceResult<WeakResourceHandle>::success(std::move(w));
  }

  // Promote a weak handle to a strong reference. Expired (unloaded,
  // evicted, or superseded-and-freed) is a named result, never a
  // dangling pointer. Locking a superseded-but-still-resident entry
  // succeeds and yields the OLD version, matching strong handles.
  ResourceResult<ResourceHandle> lock_weak(const WeakResourceHandle& weak) {
    if (!weak.valid() || weak.index >= entries_.size() ||
        entries_[weak.index].generation != weak.generation ||
        entries_[weak.index].state == ResourceState::Unloaded ||
        entries_[weak.index].state == ResourceState::Unloading) {
      return ResourceResult<ResourceHandle>::failure(
          ResourceError::WeakExpired, weak.id);
    }
    Entry& entry = entries_[weak.index];
    ++entry.refcount;
    if (entry.state == ResourceState::Ready) touch(entry);
    return ResourceResult<ResourceHandle>::success(
        ResourceHandle{weak.index, weak.generation});
  }

  // Readable bytes for a Ready handle. See header note on pointer
  // invalidation.
  ResourceResult<const std::vector<std::uint8_t>*> get(
      ResourceHandle handle) const {
    const Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceResult<const std::vector<std::uint8_t>*>::failure(
          ResourceError::StaleHandle);
    }
    switch (entry->state) {
      case ResourceState::Ready:
        return ResourceResult<const std::vector<std::uint8_t>*>::success(
            &entry->payload);
      case ResourceState::Unloading:
        return ResourceResult<const std::vector<std::uint8_t>*>::failure(
            ResourceError::Unloading, entry->id);
      case ResourceState::Failed:
        return ResourceResult<const std::vector<std::uint8_t>*>::failure(
            entry->failure_error, entry->failure_detail);
      default:
        return ResourceResult<const std::vector<std::uint8_t>*>::failure(
            ResourceError::NotReady, entry->id);
    }
  }

  ResourceResult<ResourceState> state_of(ResourceHandle handle) const {
    const Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceResult<ResourceState>::failure(
          ResourceError::StaleHandle);
    }
    return ResourceResult<ResourceState>::success(entry->state);
  }
  std::optional<ResourceState> state_of_id(const std::string& id) const {
    auto it = current_.find(id);
    if (it == current_.end()) return std::nullopt;
    return entries_[it->second].state;
  }
  ResourceResult<std::uint32_t> version_of(ResourceHandle handle) const {
    const Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceResult<std::uint32_t>::failure(
          ResourceError::StaleHandle);
    }
    return ResourceResult<std::uint32_t>::success(entry->version);
  }
  ResourceResult<std::uint32_t> refcount_of(ResourceHandle handle) const {
    const Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceResult<std::uint32_t>::failure(
          ResourceError::StaleHandle);
    }
    return ResourceResult<std::uint32_t>::success(entry->refcount);
  }
  // Current-generation handle for an id without taking a reference
  // (inspection / pinning / notify paths). Does not keep bytes alive.
  std::optional<ResourceHandle> current_handle(const std::string& id) const {
    auto it = current_.find(id);
    if (it == current_.end()) return std::nullopt;
    return handle_of(it->second);
  }

  ResourceStatus set_pinned(ResourceHandle handle, bool pinned) {
    Entry* entry = find(handle);
    if (entry == nullptr) {
      return ResourceStatus::failure(ResourceError::StaleHandle);
    }
    entry->pinned = pinned;
    if (!pinned) trim_cache();
    return ResourceStatus::success();
  }

  // Execute up to max_jobs queued loads whose dependencies are Ready
  // (or Failed, which completes the parent as DependencyFailed
  // without calling the loader). Highest priority first, FIFO within
  // a priority: completion order is fully deterministic for a given
  // acquire sequence. Returns jobs executed.
  std::size_t pump_loads(std::size_t max_jobs) {
    std::size_t executed = 0;
    while (executed < max_jobs) {
      int best = -1;
      for (std::size_t i = 0; i < jobs_.size(); ++i) {
        if (!job_runnable(jobs_[i])) continue;
        if (best < 0 ||
            static_cast<std::uint32_t>(jobs_[i].priority) >
                static_cast<std::uint32_t>(jobs_[best].priority) ||
            (jobs_[i].priority == jobs_[best].priority &&
             jobs_[i].seq < jobs_[best].seq)) {
          best = static_cast<int>(i);
        }
      }
      if (best < 0) break;
      Job job = jobs_[best];
      jobs_.erase(jobs_.begin() + best);
      execute_job(job);
      ++executed;
    }
    return executed;
  }

  // Hand out up to max_jobs runnable jobs for off-thread execution
  // (same priority/FIFO selection as pump_loads). Jobs that fail
  // preflight (dependency failed, provenance gate) complete
  // immediately into the finalize queue and count against max_jobs;
  // they are not handed out. Each handed-out job must be returned
  // exactly once via complete_dispatched().
  std::vector<DispatchedJob> take_runnable_jobs(std::size_t max_jobs) {
    std::vector<DispatchedJob> out;
    std::size_t taken = 0;
    while (taken < max_jobs) {
      int best = -1;
      for (std::size_t i = 0; i < jobs_.size(); ++i) {
        if (!job_runnable(jobs_[i])) continue;
        if (best < 0 ||
            static_cast<std::uint32_t>(jobs_[i].priority) >
                static_cast<std::uint32_t>(jobs_[best].priority) ||
            (jobs_[i].priority == jobs_[best].priority &&
             jobs_[i].seq < jobs_[best].seq)) {
          best = static_cast<int>(i);
        }
      }
      if (best < 0) break;
      Job job = jobs_[best];
      jobs_.erase(jobs_.begin() + best);
      ++taken;
      if (auto failure = preflight_failure(job)) {
        completions_.push_back(std::move(*failure));
        continue;
      }
      Entry& entry = entries_[job.index];
      entry.dispatched = true;
      entry.dispatched_reload = job.kind == JobKind::Reload;
      DispatchedJob dispatched;
      dispatched.index = job.index;
      dispatched.id = entry.id;
      dispatched.version =
          job.kind == JobKind::Reload ? entry.version + 1 : entry.version;
      dispatched.reload = job.kind == JobKind::Reload;
      out.push_back(std::move(dispatched));
    }
    return out;
  }

  // Return a dispatched job's outcome. Publishes through the same
  // finalize() budget as synchronous completions. A job that was
  // never dispatched, already returned, or mismatched is a named
  // refusal, never a silent double-apply.
  ResourceStatus complete_dispatched(
      const DispatchedJob& job, LoadOutcome outcome,
      ResourceError failure_error = ResourceError::LoadFailed) {
    if (job.index >= entries_.size()) {
      return ResourceStatus::failure(ResourceError::StaleHandle, job.id);
    }
    Entry& entry = entries_[job.index];
    if (!entry.dispatched || entry.id != job.id ||
        entry.dispatched_reload != job.reload) {
      return ResourceStatus::failure(ResourceError::InvalidConfig,
                                     "job not dispatched: " + job.id);
    }
    entry.dispatched = false;
    Completion completion;
    completion.index = job.index;
    completion.kind = job.reload ? JobKind::Reload : JobKind::Load;
    completion.outcome = std::move(outcome);
    if (!completion.outcome.ok) {
      completion.failure_error = failure_error;
      completion.failure_detail = completion.outcome.error;
    }
    completions_.push_back(std::move(completion));
    return ResourceStatus::success();
  }

  // Cancel a queued (not yet dispatched/started) load or reload.
  // The cancellation completes through finalize() as LoadCancelled:
  // a cancelled load lands Failed (acquire retries), a cancelled
  // reload keeps the old version current. Already-dispatched jobs
  // are NotCancellable here; the worker driver may still cancel
  // them in its own queue before they start.
  ResourceStatus cancel_queued(const std::string& id) {
    auto it = current_.find(id);
    if (it == current_.end()) {
      return ResourceStatus::failure(ResourceError::UnknownResource, id);
    }
    for (std::size_t i = 0; i < jobs_.size(); ++i) {
      if (jobs_[i].index != it->second) continue;
      Job job = jobs_[i];
      jobs_.erase(jobs_.begin() + i);
      Completion completion;
      completion.index = job.index;
      completion.kind = job.kind;
      completion.outcome =
          LoadOutcome::failure("cancelled_before_start:" + id);
      completion.failure_error = ResourceError::LoadCancelled;
      completion.failure_detail = completion.outcome.error;
      completions_.push_back(std::move(completion));
      return ResourceStatus::success();
    }
    if (entries_[it->second].dispatched) {
      return ResourceStatus::failure(
          ResourceError::NotCancellable,
          id + ": already dispatched to worker");
    }
    return ResourceStatus::failure(ResourceError::NotCancellable,
                                   id + ": no queued job");
  }

  std::size_t inflight_jobs() const {
    std::size_t n = 0;
    for (const Entry& e : entries_) {
      if (e.dispatched) ++n;
    }
    return n;
  }

  // Publish up to max_count completions (and at most max_bytes of
  // newly-Ready payload; a single completion larger than the byte
  // budget still publishes if it is first, so progress is guaranteed
  // and the spike is one resource, named in stats). Returns count.
  std::size_t finalize(
      std::size_t max_count,
      std::size_t max_bytes = std::numeric_limits<std::size_t>::max()) {
    std::size_t done = 0;
    std::size_t bytes = 0;
    while (done < max_count && !completions_.empty()) {
      const Completion& front = completions_.front();
      const std::size_t cost =
          front.outcome.ok ? front.outcome.bytes.size() : 0;
      if (done > 0 && bytes + cost > max_bytes) break;
      Completion completion = completions_.front();
      completions_.erase(completions_.begin());
      bytes += cost;
      apply_completion(std::move(completion));
      ++done;
    }
    if (done > 0) trim_cache();
    return done;
  }

  // Free queued zero-ref entries (evicted / superseded). Referenced
  // or pinned entries found in the queue are cancelled back to Ready
  // (acquire() normally cancels earlier; this is the belt to that
  // braces). Returns entries actually freed.
  std::size_t process_unloads(std::size_t max_count) {
    std::size_t freed = 0;
    while (freed < max_count && !unload_queue_.empty()) {
      const std::uint32_t index = unload_queue_.front();
      unload_queue_.erase(unload_queue_.begin());
      Entry& entry = entries_[index];
      if (entry.state != ResourceState::Unloading) continue;
      if (entry.refcount > 0 || (entry.pinned && !entry.superseded)) {
        entry.state = ResourceState::Ready;
        continue;
      }
      free_entry(index);
      ++freed;
    }
    return freed;
  }

  // Inject a source-change event (file watcher lives outside).
  // Ready: queue a reload job. Loading: reload right after the load
  // finalizes. Unloaded: next load simply reads new bytes, version
  // bumps now so version_of() never lies about staleness. Failed:
  // named refusal, acquire() retry reads the new source anyway.
  ResourceStatus notify_changed(const std::string& id) {
    auto it = current_.find(id);
    if (it == current_.end()) {
      return ResourceStatus::failure(ResourceError::UnknownResource, id);
    }
    Entry& entry = entries_[it->second];
    switch (entry.state) {
      case ResourceState::Ready:
      case ResourceState::Unloading:
        if (!reload_queued(it->second)) {
          jobs_.push_back(Job{it->second, LoadPriority::High, next_seq_++,
                              JobKind::Reload});
        }
        return ResourceStatus::success();
      case ResourceState::Loading:
        entry.reload_after_load = true;
        return ResourceStatus::success();
      case ResourceState::Unloaded:
        ++entry.version;
        return ResourceStatus::success();
      case ResourceState::Failed:
        return ResourceStatus::failure(ResourceError::ReloadNotReady, id);
    }
    return ResourceStatus::success();
  }

  std::size_t queued_jobs() const { return jobs_.size(); }
  std::size_t pending_finalize() const { return completions_.size(); }
  std::size_t pending_unloads() const { return unload_queue_.size(); }
  const ResourceStats& stats() const { return stats_; }

  // Zero-ref Ready/Unloading payload bytes currently cached.
  std::size_t cache_bytes() const {
    std::size_t total = 0;
    for (const Entry& e : entries_) {
      if (e.refcount == 0 &&
          (e.state == ResourceState::Ready ||
           e.state == ResourceState::Unloading)) {
        total += e.payload.size();
      }
    }
    return total;
  }
  // Evictable excess that remains only because it is pinned.
  std::size_t over_budget_bytes() const {
    const std::size_t budget = effective_cache_budget();
    std::size_t pinned_zero_ref = 0;
    for (const Entry& e : entries_) {
      if (e.refcount == 0 && e.pinned && !e.superseded &&
          e.state == ResourceState::Ready) {
        pinned_zero_ref += e.payload.size();
      }
    }
    return pinned_zero_ref > budget ? pinned_zero_ref - budget : 0;
  }

 private:
  enum class JobKind { Load, Reload };
  struct Job {
    std::uint32_t index;
    LoadPriority priority;
    std::uint64_t seq;
    JobKind kind;
  };
  struct Completion {
    std::uint32_t index;
    JobKind kind;
    LoadOutcome outcome;
    ResourceError failure_error = ResourceError::LoadFailed;
    std::string failure_detail;
  };
  struct Entry {
    std::string id;
    std::uint32_t generation = 1;
    std::uint32_t version = 1;
    ResourceState state = ResourceState::Unloaded;
    std::vector<std::uint8_t> payload;
    std::vector<std::string> deps;
    std::vector<ResourceHandle> dep_handles;  // internal refs held
    std::uint32_t refcount = 0;
    bool pinned = false;
    bool superseded = false;        // replaced by a hot-reload generation
    bool reload_after_load = false;
    bool dispatched = false;        // handed to a worker, not returned
    bool dispatched_reload = false;
    std::string source;
    std::string license;
    ResourceError failure_error = ResourceError::LoadFailed;
    std::string failure_detail;
    std::uint64_t last_used = 0;
  };

  ResourceHandle handle_of(std::uint32_t index) const {
    return ResourceHandle{index, entries_[index].generation};
  }
  Entry* find(ResourceHandle handle) {
    if (!handle.valid() || handle.index >= entries_.size() ||
        entries_[handle.index].generation != handle.generation) {
      return nullptr;
    }
    return &entries_[handle.index];
  }
  const Entry* find(ResourceHandle handle) const {
    if (!handle.valid() || handle.index >= entries_.size() ||
        entries_[handle.index].generation != handle.generation) {
      return nullptr;
    }
    return &entries_[handle.index];
  }
  void touch(Entry& entry) { entry.last_used = ++tick_; }

  ResourceStatus validate_closure(const std::string& id,
                                  std::vector<std::string>* order) const {
    std::vector<std::string> stack;
    std::unordered_map<std::string, int> mark;  // 1=in stack, 2=done
    std::function<ResourceStatus(const std::string&)> visit =
        [&](const std::string& cur) -> ResourceStatus {
      auto it = current_.find(cur);
      if (it == current_.end()) {
        return ResourceStatus::failure(ResourceError::UnknownDependency, cur);
      }
      if (mark[cur] == 2) return ResourceStatus::success();
      if (mark[cur] == 1) {
        std::string path;
        bool in_cycle = false;
        for (const std::string& s : stack) {
          if (s == cur) in_cycle = true;
          if (in_cycle) path += (path.empty() ? "" : " -> ") + s;
        }
        path += " -> " + cur;
        return ResourceStatus::failure(ResourceError::DependencyCycle, path);
      }
      mark[cur] = 1;
      stack.push_back(cur);
      for (const std::string& dep : entries_[it->second].deps) {
        ResourceStatus r = visit(dep);
        if (!r.ok()) return r;
      }
      stack.pop_back();
      mark[cur] = 2;
      order->push_back(cur);  // dependencies before dependents
      return ResourceStatus::success();
    };
    return visit(id);
  }

  // Queue loads for the closure (deps first). Caller validated it.
  // Internal dependency references are taken here and released when
  // the dependent unloads or fails, so dependencies cannot be
  // evicted out from under a live dependent.
  void start_load_cascade(const std::string& id, LoadPriority priority) {
    std::vector<std::string> order;
    validate_closure(id, &order);
    for (const std::string& cur : order) {
      const std::uint32_t index = current_[cur];
      Entry& entry = entries_[index];
      if (entry.state == ResourceState::Ready) {
        touch(entry);
        continue;
      }
      if (entry.state == ResourceState::Unloading) {
        entry.state = ResourceState::Ready;
        touch(entry);
        continue;
      }
      if (entry.state == ResourceState::Loading) {
        boost_queued(index, priority);
        continue;
      }
      // Unloaded / Failed: (re)queue.
      entry.state = ResourceState::Loading;
      entry.failure_detail.clear();
      entry.dep_handles.clear();
      for (const std::string& dep : entry.deps) {
        const std::uint32_t dep_index = current_[dep];
        ++entries_[dep_index].refcount;  // internal reference
        entry.dep_handles.push_back(handle_of(dep_index));
      }
      jobs_.push_back(Job{index, priority, next_seq_++, JobKind::Load});
    }
  }

  void boost_queued(std::uint32_t index, LoadPriority priority) {
    for (Job& job : jobs_) {
      if (job.index == index && job.kind == JobKind::Load &&
          static_cast<std::uint32_t>(priority) >
              static_cast<std::uint32_t>(job.priority)) {
        job.priority = priority;
      }
    }
  }
  bool reload_queued(std::uint32_t index) const {
    if (entries_[index].dispatched && entries_[index].dispatched_reload) {
      return true;
    }
    for (const Job& job : jobs_) {
      if (job.index == index && job.kind == JobKind::Reload) return true;
    }
    for (const Completion& c : completions_) {
      if (c.index == index && c.kind == JobKind::Reload) return true;
    }
    return false;
  }

  bool job_runnable(const Job& job) const {
    if (job.kind == JobKind::Reload) return true;
    const Entry& entry = entries_[job.index];
    for (ResourceHandle dep : entry.dep_handles) {
      const Entry* d = find(dep);
      if (d == nullptr) return true;  // freed dep: fail in execute
      if (d->state == ResourceState::Loading ||
          d->state == ResourceState::Unloaded) {
        return false;  // wait for dep to finalize Ready/Failed
      }
    }
    return true;
  }

  // Failures decidable before the loader runs: dependency failed,
  // provenance gate. Shared by pump_loads and take_runnable_jobs so
  // synchronous and worker paths refuse identically.
  std::optional<Completion> preflight_failure(const Job& job) {
    Entry& entry = entries_[job.index];
    Completion completion;
    completion.index = job.index;
    completion.kind = job.kind;
    if (job.kind == JobKind::Load) {
      for (ResourceHandle dep : entry.dep_handles) {
        const Entry* d = find(dep);
        if (d == nullptr || d->state == ResourceState::Failed ||
            d->state == ResourceState::Unloaded ||
            d->state == ResourceState::Unloading) {
          completion.outcome = LoadOutcome::failure(
              d == nullptr ? std::string("<freed>") : d->id);
          completion.failure_error = ResourceError::DependencyFailed;
          completion.failure_detail =
              d == nullptr ? std::string("<freed>") : d->id;
          return completion;
        }
      }
    }
    if (require_provenance_ && (entry.source.empty() ||
                                entry.license.empty())) {
      std::string missing;
      if (entry.source.empty()) missing += "source";
      if (entry.license.empty()) {
        missing += missing.empty() ? "license" : "+license";
      }
      completion.outcome = LoadOutcome::failure(
          "provenance_missing:" + entry.id + ":" + missing);
      completion.failure_error = ResourceError::ProvenanceMissing;
      completion.failure_detail = completion.outcome.error;
      return completion;
    }
    return std::nullopt;
  }

  void execute_job(const Job& job) {
    Entry& entry = entries_[job.index];
    if (auto failure = preflight_failure(job)) {
      completions_.push_back(std::move(*failure));
      return;
    }
    Completion completion;
    completion.index = job.index;
    completion.kind = job.kind;
    if (!loader_) {
      completion.outcome = LoadOutcome::failure("no loader configured");
      completion.failure_error = ResourceError::NoLoaderConfigured;
      completion.failure_detail = entry.id;
      completions_.push_back(std::move(completion));
      return;
    }
    const std::uint32_t want_version =
        job.kind == JobKind::Reload ? entry.version + 1 : entry.version;
    try {
      completion.outcome = loader_(entry.id, want_version);
    } catch (...) {
      completion.outcome = LoadOutcome::failure("loader_exception");
    }
    if (!completion.outcome.ok) {
      completion.failure_error = ResourceError::LoadFailed;
      completion.failure_detail = completion.outcome.error;
    }
    completions_.push_back(std::move(completion));
  }

  void apply_completion(Completion completion) {
    Entry& entry = entries_[completion.index];
    if (completion.kind == JobKind::Reload) {
      apply_reload(completion);
      return;
    }
    if (completion.outcome.ok) {
      entry.payload = std::move(completion.outcome.bytes);
      entry.state = ResourceState::Ready;
      touch(entry);
      ++stats_.loads_completed;
      stats_.bytes_loaded += entry.payload.size();
      if (entry.reload_after_load) {
        entry.reload_after_load = false;
        if (!reload_queued(completion.index)) {
          jobs_.push_back(Job{completion.index, LoadPriority::High,
                              next_seq_++, JobKind::Reload});
        }
      }
    } else {
      entry.state = ResourceState::Failed;
      entry.failure_error = completion.failure_error;
      entry.failure_detail = completion.failure_detail;
      ++stats_.loads_failed;
      release_dep_refs(completion.index);
    }
  }

  void apply_reload(Completion& completion) {
    Entry& old = entries_[completion.index];
    if (!completion.outcome.ok) {
      ++stats_.reloads_failed;
      if (callbacks_.on_reload_failed) {
        callbacks_.on_reload_failed(old.id, completion.failure_detail);
      }
      return;  // old version remains current and readable
    }
    const std::uint32_t old_version = old.version;
    Entry fresh;
    fresh.id = old.id;
    fresh.version = old_version + 1;
    fresh.state = ResourceState::Ready;
    fresh.payload = std::move(completion.outcome.bytes);
    fresh.deps = old.deps;
    fresh.dep_handles = old.dep_handles;
    fresh.pinned = old.pinned;
    fresh.source = old.source;
    fresh.license = old.license;
    // Internal dependency references transfer to the new generation;
    // the old entry must not release them again when it unloads.
    old.dep_handles.clear();
    const std::uint32_t fresh_index =
        static_cast<std::uint32_t>(entries_.size());
    entries_.push_back(std::move(fresh));
    touch(entries_[fresh_index]);
    current_[entries_[fresh_index].id] = fresh_index;
    Entry& old_ref = entries_[completion.index];
    old_ref.superseded = true;
    ++stats_.reloads_completed;
    stats_.bytes_loaded += entries_[fresh_index].payload.size();
    const std::string changed_id = old_ref.id;
    if (callbacks_.on_reloaded) {
      callbacks_.on_reloaded(changed_id, old_version, old_version + 1);
    }
    if (callbacks_.on_dependent_notified) {
      // Snapshot first: callbacks may call back into the manager.
      std::vector<std::string> dependents;
      for (const Entry& e : entries_) {
        if (e.superseded) continue;
        if (e.state != ResourceState::Ready &&
            e.state != ResourceState::Loading) {
          continue;
        }
        if (std::find(e.deps.begin(), e.deps.end(), changed_id) !=
            e.deps.end()) {
          dependents.push_back(e.id);
        }
      }
      for (const std::string& dep : dependents) {
        callbacks_.on_dependent_notified(dep, changed_id, old_version + 1);
      }
    }
    const Entry& settled = entries_[completion.index];
    if (settled.refcount == 0 && settled.state == ResourceState::Ready) {
      queue_unload(completion.index);
    }
  }

  void release_dep_refs(std::uint32_t index) {
    std::vector<ResourceHandle> held = entries_[index].dep_handles;
    entries_[index].dep_handles.clear();
    for (ResourceHandle dep : held) {
      Entry* d = find(dep);
      if (d != nullptr && d->refcount > 0) {
        --d->refcount;
        if (d->refcount == 0) {
          touch(*d);
          if (d->superseded) queue_unload(dep.index);
        }
      }
    }
  }

  void queue_unload(std::uint32_t index) {
    Entry& entry = entries_[index];
    if (entry.state == ResourceState::Unloading ||
        entry.state == ResourceState::Unloaded) {
      return;
    }
    entry.state = ResourceState::Unloading;
    unload_queue_.push_back(index);
  }

  void free_entry(std::uint32_t index) {
    Entry& entry = entries_[index];
    entry.payload.clear();
    entry.payload.shrink_to_fit();
    entry.state = ResourceState::Unloaded;
    ++entry.generation;  // outstanding weak/strong handles go stale
    ++stats_.unloads;
    release_dep_refs(index);
    trim_cache();
  }

  // Evict least-recently-used zero-ref unpinned Ready entries until
  // cached bytes fit the effective budget. Eviction only queues the
  // delayed unload; bytes leave in process_unloads(), and an acquire
  // before that cancels the unload as a cache hit.
  void trim_cache() {
    while (cache_bytes() > effective_cache_budget()) {
      int victim = -1;
      for (std::size_t i = 0; i < entries_.size(); ++i) {
        const Entry& e = entries_[i];
        if (e.refcount != 0 || e.pinned ||
            e.state != ResourceState::Ready) {
          continue;
        }
        if (victim < 0 ||
            e.last_used < entries_[victim].last_used) {
          victim = static_cast<int>(i);
        }
      }
      if (victim < 0) break;  // everything left is pinned/referenced
      Entry& e = entries_[victim];
      ++stats_.evictions;
      stats_.bytes_evicted += e.payload.size();
      if (callbacks_.on_evict) callbacks_.on_evict(e.id, e.payload.size());
      queue_unload(static_cast<std::uint32_t>(victim));
      // cache_bytes() still counts Unloading bytes; exclude queued
      // victims from further consideration by state, and stop when
      // only queued bytes remain over budget.
      std::size_t ready_zero_ref = 0;
      for (const Entry& x : entries_) {
        if (x.refcount == 0 && x.state == ResourceState::Ready) {
          ready_zero_ref += x.payload.size();
        }
      }
      if (ready_zero_ref <= effective_cache_budget()) break;
    }
  }

  std::vector<Entry> entries_;
  std::unordered_map<std::string, std::uint32_t> current_;
  std::vector<Job> jobs_;
  std::vector<Completion> completions_;
  std::vector<std::uint32_t> unload_queue_;
  LoaderFn loader_;
  ResourceCallbacks callbacks_;
  ResourceStats stats_;
  std::size_t cache_budget_ = 64u * 1024u * 1024u;
  bool require_provenance_ = false;
  std::uint32_t pressure_ = 0;
  std::uint64_t next_seq_ = 1;
  std::uint64_t tick_ = 0;
};

}  // namespace wf::assets
