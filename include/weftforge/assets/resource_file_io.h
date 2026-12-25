#pragma once

// Shuttleforge resource file IO + worker loading (2026-12-25,
// clean-room). Fills the first remaining gap named by the daily
// consolidation: real file IO and worker threads for the runtime
// resource manager (assets/resource_manager.h).
//
// Pieces:
//  - SandboxedFileSource: resource id == relative path under a root
//    directory. Absolute paths, ".." traversal, backslash/drive
//    tricks and symlink escapes are named refusals. Reads are
//    size-capped before and during the read. stat() exposes
//    size+mtime for hot-reload polling. read()/stat() are const and
//    thread-safe; loader() captures root/cap by value.
//    Honest limit: symlink containment is checked on the
//    weakly-canonical path at resolve time; a hostile local actor
//    swapping links between resolve and open (TOCTOU) is out of
//    scope -- this is an asset sandbox, not a security boundary
//    against local attackers.
//  - ResourceLoadPool: 1-2 worker threads executing loader tasks,
//    FIFO queue, cancel-before-start, exception -> named failure
//    outcome, clean join shutdown (pending cancelled or drained).
//  - AsyncResourceDriver: binds ResourceManager + pool + LoaderFn.
//    dispatch() hands runnable jobs to workers, collect() returns
//    completions to the manager, finalize() (manager, budgeted)
//    publishes on the frame thread. update() = collect -> finalize
//    -> dispatch, so dependencies unblock frame by frame. The
//    synchronous pump_loads() path stays available and unchanged
//    (deterministic mode); do not mix pump and dispatch for the
//    same jobs -- a job is either queued, dispatched, or done.
//  - HotReloadPoller: manual poll(now_ms) with injected clock --
//    NO watcher thread is started or impersonated. mtime+size
//    change detection with a debounce window (continuous changes
//    merge; firing happens once the file is stable). Firing calls
//    ResourceManager::notify_changed(), so reload failure keeps
//    the old version per existing semantics.
//  - Provenance gate lives in ResourceManager
//    (set_require_provenance, default off); register_file_resource
//    is the convenience registration carrying source/license.
//
// LoaderFn used with the driver runs on worker threads and must be
// thread-safe. SandboxedFileSource::loader() is. Typed decoding,
// RHI upload, archive/pack files and OS file watching are NOT here.

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "weftforge/assets/resource_manager.h"

namespace wf::assets {

enum class FileSourceError : std::uint32_t {
  None = 0,
  RootMissing,           // sandbox root absent / not a directory
  InvalidPath,           // empty, NUL, backslash, root itself
  AbsolutePathRejected,  // "/..." or "X:..." resource id
  PathTraversalRejected, // any ".." component
  SymlinkEscapeRejected, // resolved path leaves the sandbox root
  NotFound,
  PermissionDenied,
  IsDirectory,
  TooLarge,  // over the configured byte cap
  IoError,
};

inline const char* file_source_error_name(FileSourceError e) {
  switch (e) {
    case FileSourceError::None: return "None";
    case FileSourceError::RootMissing: return "RootMissing";
    case FileSourceError::InvalidPath: return "InvalidPath";
    case FileSourceError::AbsolutePathRejected:
      return "AbsolutePathRejected";
    case FileSourceError::PathTraversalRejected:
      return "PathTraversalRejected";
    case FileSourceError::SymlinkEscapeRejected:
      return "SymlinkEscapeRejected";
    case FileSourceError::NotFound: return "NotFound";
    case FileSourceError::PermissionDenied: return "PermissionDenied";
    case FileSourceError::IsDirectory: return "IsDirectory";
    case FileSourceError::TooLarge: return "TooLarge";
    case FileSourceError::IoError: return "IoError";
  }
  return "UnknownErrorCode";
}

inline FileSourceError file_source_error_from_errno(int err) {
  switch (err) {
    case ENOENT:
    case ENOTDIR:
      return FileSourceError::NotFound;
    case EACCES:
    case EPERM:
      return FileSourceError::PermissionDenied;
    case EISDIR:
      return FileSourceError::IsDirectory;
    case EFBIG:
      return FileSourceError::TooLarge;
    default:
      return FileSourceError::IoError;
  }
}

struct FileStat {
  FileSourceError error = FileSourceError::None;
  std::string detail;
  bool exists = false;
  std::uint64_t size = 0;
  std::int64_t mtime_ns = 0;  // filesystem clock; compare-only value
  bool ok() const { return error == FileSourceError::None; }
  bool same_as(const FileStat& o) const {
    return exists == o.exists && size == o.size &&
           mtime_ns == o.mtime_ns;
  }
};

struct FileReadResult {
  FileSourceError error = FileSourceError::None;
  std::string detail;
  std::vector<std::uint8_t> bytes;
  std::int64_t mtime_ns = 0;
  bool ok() const { return error == FileSourceError::None; }
};

struct ResolveResult {
  FileSourceError error = FileSourceError::None;
  std::string detail;
  std::filesystem::path path;
  bool ok() const { return error == FileSourceError::None; }
};

class SandboxedFileSource {
 public:
  static constexpr std::size_t kDefaultMaxBytes = 256u * 1024u * 1024u;

  explicit SandboxedFileSource(std::filesystem::path root,
                               std::size_t max_bytes = kDefaultMaxBytes)
      : max_bytes_(max_bytes) {
    std::error_code ec;
    std::filesystem::path canonical =
        std::filesystem::canonical(root, ec);
    if (ec || !std::filesystem::is_directory(canonical, ec)) {
      root_error_ = FileSourceError::RootMissing;
      root_detail_ = root.string();
      return;
    }
    root_ = std::move(canonical);
  }

  bool valid() const { return root_error_ == FileSourceError::None; }
  FileSourceError root_error() const { return root_error_; }
  const std::filesystem::path& root() const { return root_; }
  std::size_t max_bytes() const { return max_bytes_; }

  ResolveResult resolve(const std::string& relative_id) const {
    ResolveResult out;
    if (!valid()) {
      out.error = root_error_;
      out.detail = root_detail_;
      return out;
    }
    if (relative_id.empty() ||
        relative_id.find('\0') != std::string::npos ||
        relative_id.find('\\') != std::string::npos) {
      out.error = FileSourceError::InvalidPath;
      out.detail = relative_id;
      return out;
    }
    const bool drive_absolute =
        relative_id.size() >= 2 &&
        ((relative_id[0] >= 'A' && relative_id[0] <= 'Z') ||
         (relative_id[0] >= 'a' && relative_id[0] <= 'z')) &&
        relative_id[1] == ':';
    if (relative_id.front() == '/' || drive_absolute) {
      out.error = FileSourceError::AbsolutePathRejected;
      out.detail = relative_id;
      return out;
    }
    std::filesystem::path joined;
    std::size_t components = 0;
    std::size_t pos = 0;
    while (pos <= relative_id.size()) {
      const std::size_t slash = relative_id.find('/', pos);
      const std::string part = relative_id.substr(
          pos, slash == std::string::npos ? std::string::npos
                                          : slash - pos);
      if (part == "..") {
        out.error = FileSourceError::PathTraversalRejected;
        out.detail = relative_id;
        return out;
      }
      if (!part.empty() && part != ".") {
        joined /= part;
        ++components;
      }
      if (slash == std::string::npos) break;
      pos = slash + 1;
    }
    if (components == 0) {
      out.error = FileSourceError::InvalidPath;
      out.detail = relative_id;
      return out;
    }
    std::error_code ec;
    std::filesystem::path resolved =
        std::filesystem::weakly_canonical(root_ / joined, ec);
    if (ec) {
      out.error = FileSourceError::IoError;
      out.detail = relative_id + ": " + ec.message();
      return out;
    }
    // Component-wise containment: a symlink (at any existing level)
    // pointing outside the root resolves outside and is refused.
    auto root_it = root_.begin();
    auto res_it = resolved.begin();
    for (; root_it != root_.end(); ++root_it, ++res_it) {
      if (res_it == resolved.end() || *res_it != *root_it) {
        out.error = FileSourceError::SymlinkEscapeRejected;
        out.detail = relative_id;
        return out;
      }
    }
    out.path = std::move(resolved);
    return out;
  }

  FileStat stat(const std::string& relative_id) const {
    FileStat out;
    ResolveResult resolved = resolve(relative_id);
    if (!resolved.ok()) {
      out.error = resolved.error;
      out.detail = resolved.detail;
      return out;
    }
    std::error_code ec;
    const auto status = std::filesystem::status(resolved.path, ec);
    if (ec || !std::filesystem::exists(status)) {
      out.error = ec ? file_source_error_from_errno(ec.value())
                     : FileSourceError::NotFound;
      if (out.error == FileSourceError::IoError && !ec) {
        out.error = FileSourceError::NotFound;
      }
      out.detail = relative_id;
      return out;
    }
    out.exists = true;
    if (std::filesystem::is_directory(status)) {
      out.error = FileSourceError::IsDirectory;
      out.detail = relative_id;
      return out;
    }
    out.size = std::filesystem::file_size(resolved.path, ec);
    if (ec) {
      out.error = file_source_error_from_errno(ec.value());
      out.detail = relative_id + ": " + ec.message();
      return out;
    }
    const auto mtime = std::filesystem::last_write_time(resolved.path, ec);
    if (!ec) {
      out.mtime_ns = static_cast<std::int64_t>(
          std::chrono::duration_cast<std::chrono::nanoseconds>(
              mtime.time_since_epoch())
              .count());
    }
    return out;
  }

  FileReadResult read(const std::string& relative_id) const {
    FileReadResult out;
    const FileStat st = stat(relative_id);
    if (!st.ok()) {
      out.error = st.error;
      out.detail = st.detail;
      return out;
    }
    if (st.size > max_bytes_) {
      out.error = FileSourceError::TooLarge;
      out.detail = relative_id + ": " + std::to_string(st.size) + " > " +
                   std::to_string(max_bytes_);
      return out;
    }
    ResolveResult resolved = resolve(relative_id);
    if (!resolved.ok()) {
      out.error = resolved.error;
      out.detail = resolved.detail;
      return out;
    }
    std::ifstream in(resolved.path, std::ios::binary);
    if (!in) {
      out.error = file_source_error_from_errno(errno);
      out.detail = relative_id;
      return out;
    }
    out.bytes.reserve(static_cast<std::size_t>(st.size));
    char buffer[64 * 1024];
    while (in) {
      in.read(buffer, sizeof(buffer));
      const std::streamsize got = in.gcount();
      if (got <= 0) break;
      if (out.bytes.size() + static_cast<std::size_t>(got) >
          max_bytes_) {
        // Grew past the cap between stat and read.
        out.error = FileSourceError::TooLarge;
        out.detail = relative_id + ": grew past cap during read";
        out.bytes.clear();
        return out;
      }
      out.bytes.insert(out.bytes.end(), buffer, buffer + got);
    }
    if (in.bad()) {
      out.error = FileSourceError::IoError;
      out.detail = relative_id;
      out.bytes.clear();
      return out;
    }
    out.mtime_ns = st.mtime_ns;
    return out;
  }

  // LoaderFn for ResourceManager: id is the relative path, version
  // is informational (bytes are whatever the file holds now).
  // Captures root/cap by value; safe to call from worker threads
  // and after this source object dies.
  LoaderFn loader() const {
    const std::filesystem::path root = root_;
    const std::size_t cap = max_bytes_;
    const FileSourceError root_error = root_error_;
    const std::string root_detail = root_detail_;
    return [root, cap, root_error, root_detail](
               const std::string& id, std::uint32_t) {
      if (root_error != FileSourceError::None) {
        return LoadOutcome::failure(
            std::string(file_source_error_name(root_error)) + ":" +
            root_detail);
      }
      SandboxedFileSource source(root, cap);
      FileReadResult result = source.read(id);
      if (!result.ok()) {
        return LoadOutcome::failure(
            std::string(file_source_error_name(result.error)) + ":" +
            result.detail);
      }
      return LoadOutcome::success(std::move(result.bytes));
    };
  }

 private:
  std::filesystem::path root_;
  std::size_t max_bytes_;
  FileSourceError root_error_ = FileSourceError::None;
  std::string root_detail_;
};

// Convenience registration carrying provenance for the license gate.
inline ResourceStatus register_file_resource(
    ResourceManager& manager, const std::string& relative_id,
    std::string source, std::string license,
    std::vector<std::string> dependencies = {}, bool pinned = false) {
  ResourceManager::RegisterOptions options;
  options.dependencies = std::move(dependencies);
  options.pinned = pinned;
  options.source = std::move(source);
  options.license = std::move(license);
  return manager.register_resource(relative_id, std::move(options));
}

// ------------------------------------------------------------------
// Worker pool: executes loader tasks off the frame thread.
// ------------------------------------------------------------------

struct PoolTaskResult {
  std::uint64_t token = 0;
  std::string id;
  bool cancelled = false;  // cancelled before start; fn never ran
  LoadOutcome outcome;
};

enum class PoolCancelResult : std::uint32_t {
  Cancelled,       // was queued; result will report cancelled
  AlreadyRunning,  // a worker owns it; outcome will still arrive
  UnknownOrDone,   // no such queued/running token
};

struct PoolStats {
  std::uint64_t submitted = 0;
  std::uint64_t completed = 0;
  std::uint64_t failed = 0;
  std::uint64_t cancelled = 0;
  std::uint64_t exceptions = 0;
};

class ResourceLoadPool {
 public:
  using TaskFn = std::function<LoadOutcome()>;

  // 1-2 workers by design (IO-bound asset reads; more threads buy
  // little and cost frame CPU). Other counts are named refusals.
  static ResourceResult<std::unique_ptr<ResourceLoadPool>> create(
      std::size_t workers) {
    if (workers < 1 || workers > 2) {
      return ResourceResult<std::unique_ptr<ResourceLoadPool>>::failure(
          ResourceError::InvalidConfig,
          "worker count must be 1..2, got " + std::to_string(workers));
    }
    auto pool = std::unique_ptr<ResourceLoadPool>(new ResourceLoadPool());
    for (std::size_t i = 0; i < workers; ++i) {
      pool->threads_.emplace_back([pool = pool.get()] { pool->run(); });
    }
    return ResourceResult<std::unique_ptr<ResourceLoadPool>>::success(
        std::move(pool));
  }

  ~ResourceLoadPool() { shutdown(true); }
  ResourceLoadPool(const ResourceLoadPool&) = delete;
  ResourceLoadPool& operator=(const ResourceLoadPool&) = delete;

  // Returns a token, or 0 when shutting down (task not accepted).
  std::uint64_t submit(std::string id, TaskFn fn) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (stopping_) return 0;
    const std::uint64_t token = next_token_++;
    queue_.push_back(Task{token, std::move(id), std::move(fn)});
    ++stats_.submitted;
    cv_.notify_one();
    return token;
  }

  PoolCancelResult cancel(std::uint64_t token) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto it = queue_.begin(); it != queue_.end(); ++it) {
      if (it->token != token) continue;
      PoolTaskResult result;
      result.token = token;
      result.id = it->id;
      result.cancelled = true;
      result.outcome = LoadOutcome::failure("cancelled_before_start:" +
                                            it->id);
      queue_.erase(it);
      ++stats_.cancelled;
      results_.push_back(std::move(result));
      result_cv_.notify_all();
      return PoolCancelResult::Cancelled;
    }
    if (running_.count(token) != 0) {
      return PoolCancelResult::AlreadyRunning;
    }
    return PoolCancelResult::UnknownOrDone;
  }

  std::vector<PoolTaskResult> poll_results(std::size_t max_results) {
    std::vector<PoolTaskResult> out;
    std::lock_guard<std::mutex> lock(mutex_);
    while (out.size() < max_results && !results_.empty()) {
      out.push_back(std::move(results_.front()));
      results_.pop_front();
    }
    return out;
  }

  // Wait until at least one result is available or timeout passes.
  // Returns true when a result is ready to poll.
  bool wait_for_result(std::int64_t timeout_ms) {
    std::unique_lock<std::mutex> lock(mutex_);
    return result_cv_.wait_for(
        lock, std::chrono::milliseconds(timeout_ms),
        [this] { return !results_.empty(); });
  }

  std::size_t queued() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.size();
  }
  std::size_t running() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return running_.size();
  }
  PoolStats stats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return stats_;
  }

  // Stop accepting work and join workers. cancel_pending=true
  // cancels queued tasks (results report cancelled); false drains
  // the queue first. Results stay pollable after shutdown.
  // Idempotent; safe from the destructor.
  void shutdown(bool cancel_pending = true) {
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (stopping_) {
        // Still need to join below if a previous shutdown raced;
        // threads_ emptiness is the joined marker.
        if (threads_.empty()) return;
      } else {
        stopping_ = true;
        if (cancel_pending) {
          while (!queue_.empty()) {
            PoolTaskResult result;
            result.token = queue_.front().token;
            result.id = queue_.front().id;
            result.cancelled = true;
            result.outcome = LoadOutcome::failure(
                "cancelled_before_start:" + result.id);
            queue_.pop_front();
            ++stats_.cancelled;
            results_.push_back(std::move(result));
          }
        }
      }
    }
    cv_.notify_all();
    result_cv_.notify_all();
    for (std::thread& t : threads_) {
      if (t.joinable()) t.join();
    }
    threads_.clear();
  }

 private:
  ResourceLoadPool() = default;

  struct Task {
    std::uint64_t token;
    std::string id;
    TaskFn fn;
  };

  void run() {
    for (;;) {
      Task task;
      {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return stopping_ || !queue_.empty(); });
        if (queue_.empty()) {
          if (stopping_) return;
          continue;
        }
        task = std::move(queue_.front());
        queue_.pop_front();
        running_[task.token] = true;
      }
      PoolTaskResult result;
      result.token = task.token;
      result.id = task.id;
      bool threw = false;
      try {
        result.outcome = task.fn();
      } catch (...) {
        threw = true;
        result.outcome =
            LoadOutcome::failure("worker_exception:" + task.id);
      }
      {
        std::lock_guard<std::mutex> lock(mutex_);
        running_.erase(task.token);
        if (threw) ++stats_.exceptions;
        if (result.outcome.ok) {
          ++stats_.completed;
        } else {
          ++stats_.failed;
        }
        results_.push_back(std::move(result));
      }
      result_cv_.notify_all();
    }
  }

  mutable std::mutex mutex_;
  std::condition_variable cv_;
  std::condition_variable result_cv_;
  std::deque<Task> queue_;
  std::deque<PoolTaskResult> results_;
  std::unordered_map<std::uint64_t, bool> running_;
  std::vector<std::thread> threads_;
  PoolStats stats_;
  std::uint64_t next_token_ = 1;
  bool stopping_ = false;
};

// ------------------------------------------------------------------
// Driver: ResourceManager <-> pool binding (frame thread only).
// ------------------------------------------------------------------

enum class DriverCancelResult : std::uint32_t {
  CancelledQueued,   // cancelled in manager queue or pool queue
  AlreadyRunning,    // worker owns it; outcome will still finalize
  NotCancellable,    // nothing queued/dispatched for this id
  UnknownResource,
};

class AsyncResourceDriver {
 public:
  // Loader runs on worker threads; it must be thread-safe.
  AsyncResourceDriver(ResourceManager& manager, LoaderFn loader,
                      std::size_t workers = 2)
      : manager_(manager), loader_(std::move(loader)) {
    auto created = ResourceLoadPool::create(workers);
    if (created.ok()) {
      pool_ = std::move(*created.value);
    } else {
      error_ = created.error;
      error_detail_ = created.detail;
    }
  }
  ~AsyncResourceDriver() { shutdown(); }
  AsyncResourceDriver(const AsyncResourceDriver&) = delete;
  AsyncResourceDriver& operator=(const AsyncResourceDriver&) = delete;

  bool valid() const { return pool_ != nullptr; }
  ResourceError error() const { return error_; }
  const std::string& error_detail() const { return error_detail_; }

  // Hand up to max_jobs runnable manager jobs to workers.
  std::size_t dispatch(std::size_t max_jobs) {
    if (!valid()) return 0;
    std::vector<ResourceManager::DispatchedJob> jobs =
        manager_.take_runnable_jobs(max_jobs);
    std::size_t submitted = 0;
    for (auto& job : jobs) {
      LoaderFn loader = loader_;
      const std::string id = job.id;
      const std::uint32_t version = job.version;
      const std::uint64_t token = pool_->submit(
          id, [loader, id, version]() { return loader(id, version); });
      if (token == 0) {
        // Pool shutting down: return the job as cancelled so the
        // entry does not stick in Loading forever.
        manager_.complete_dispatched(
            job, LoadOutcome::failure("cancelled_before_start:" + id),
            ResourceError::LoadCancelled);
        continue;
      }
      by_token_[token] = job;
      token_by_id_[id] = token;
      ++submitted;
    }
    return submitted;
  }

  // Return finished worker outcomes to the manager (they publish
  // via manager.finalize budget, not here).
  std::size_t collect(std::size_t max_results) {
    if (!valid()) return 0;
    std::vector<PoolTaskResult> results = pool_->poll_results(max_results);
    std::size_t returned = 0;
    for (auto& result : results) {
      auto it = by_token_.find(result.token);
      if (it == by_token_.end()) continue;  // not ours / already taken
      ResourceManager::DispatchedJob job = it->second;
      by_token_.erase(it);
      token_by_id_.erase(job.id);
      manager_.complete_dispatched(
          job, std::move(result.outcome),
          result.cancelled ? ResourceError::LoadCancelled
                           : ResourceError::LoadFailed);
      ++returned;
    }
    return returned;
  }

  bool wait_for_result(std::int64_t timeout_ms) {
    return valid() && pool_->wait_for_result(timeout_ms);
  }

  struct FrameStats {
    std::size_t collected = 0;
    std::size_t finalized = 0;
    std::size_t dispatched = 0;
  };

  // One frame of async loading: collect worker outcomes, publish
  // under the finalize budget, dispatch newly-runnable jobs
  // (dependencies finalized Ready unblock their dependents).
  FrameStats update(std::size_t dispatch_max, std::size_t finalize_count,
                    std::size_t finalize_bytes =
                        std::numeric_limits<std::size_t>::max()) {
    FrameStats stats;
    stats.collected = collect(std::numeric_limits<std::size_t>::max());
    stats.finalized = manager_.finalize(finalize_count, finalize_bytes);
    stats.dispatched = dispatch(dispatch_max);
    return stats;
  }

  DriverCancelResult cancel(const std::string& id) {
    if (!manager_.is_registered(id)) {
      return DriverCancelResult::UnknownResource;
    }
    // Not yet dispatched: manager-side cancellation.
    if (manager_.cancel_queued(id).ok()) {
      return DriverCancelResult::CancelledQueued;
    }
    auto it = token_by_id_.find(id);
    if (it == token_by_id_.end() || !valid()) {
      return DriverCancelResult::NotCancellable;
    }
    switch (pool_->cancel(it->second)) {
      case PoolCancelResult::Cancelled:
        return DriverCancelResult::CancelledQueued;
      case PoolCancelResult::AlreadyRunning:
        return DriverCancelResult::AlreadyRunning;
      case PoolCancelResult::UnknownOrDone:
        return DriverCancelResult::NotCancellable;
    }
    return DriverCancelResult::NotCancellable;
  }

  std::size_t inflight() const { return by_token_.size(); }
  PoolStats pool_stats() const {
    return valid() ? pool_->stats() : PoolStats{};
  }

  // Cancel pending pool work, join workers, and return every
  // outstanding outcome to the manager so no entry sticks in
  // Loading. Caller still finalizes. Idempotent.
  void shutdown() {
    if (!valid() || shutdown_done_) return;
    shutdown_done_ = true;
    pool_->shutdown(true);
    collect(std::numeric_limits<std::size_t>::max());
  }

 private:
  ResourceManager& manager_;
  LoaderFn loader_;
  std::unique_ptr<ResourceLoadPool> pool_;
  ResourceError error_ = ResourceError::None;
  std::string error_detail_;
  std::unordered_map<std::uint64_t, ResourceManager::DispatchedJob>
      by_token_;
  std::unordered_map<std::string, std::uint64_t> token_by_id_;
  bool shutdown_done_ = false;
};

// ------------------------------------------------------------------
// Hot-reload polling (manual, injected clock, debounce).
// ------------------------------------------------------------------

class HotReloadPoller {
 public:
  HotReloadPoller(ResourceManager& manager,
                  const SandboxedFileSource& source,
                  std::int64_t debounce_ms = 100)
      : manager_(manager), source_(source), debounce_ms_(debounce_ms) {}

  // Baseline = current file state; later changes fire.
  ResourceStatus watch(const std::string& id) {
    if (watches_.count(id) != 0) {
      return ResourceStatus::failure(ResourceError::InvalidConfig,
                                     "already watching: " + id);
    }
    Watch watch;
    watch.baseline = source_.stat(id);
    watches_[id] = watch;
    return ResourceStatus::success();
  }
  bool unwatch(const std::string& id) {
    return watches_.erase(id) != 0;
  }
  std::size_t watched() const { return watches_.size(); }

  struct PollResult {
    std::vector<std::string> fired;  // notify_changed issued
    // (id, error) for stat/notify failures; baseline still advances
    // so a persistent error does not refire every poll.
    std::vector<std::pair<std::string, std::string>> errors;
  };

  // Change = exists/size/mtime differs from baseline. A change
  // must stay stable for debounce_ms before firing; further
  // changes reset the window (continuous writes merge into one
  // reload), reverting to baseline cancels the pending fire.
  // Deleted files fire too: the reload fails named and the old
  // version stays current per manager semantics.
  PollResult poll(std::int64_t now_ms) {
    PollResult result;
    for (auto& [id, watch] : watches_) {
      FileStat current = source_.stat(id);
      const bool stat_failed =
          !current.ok() && current.error != FileSourceError::NotFound &&
          current.error != FileSourceError::IsDirectory;
      if (stat_failed) {
        result.errors.push_back(
            {id, std::string(file_source_error_name(current.error)) +
                     ":" + current.detail});
        watch.pending.reset();
        continue;
      }
      if (current.same_as(watch.baseline)) {
        watch.pending.reset();
        continue;
      }
      if (!watch.pending.has_value() ||
          !current.same_as(*watch.pending)) {
        watch.pending = current;
        watch.pending_since_ms = now_ms;
        continue;
      }
      if (now_ms - watch.pending_since_ms < debounce_ms_) continue;
      watch.baseline = current;
      watch.pending.reset();
      ResourceStatus notified = manager_.notify_changed(id);
      if (notified.ok()) {
        result.fired.push_back(id);
      } else {
        result.errors.push_back(
            {id, std::string(resource_error_name(notified.error)) + ":" +
                     notified.detail});
      }
    }
    std::sort(result.fired.begin(), result.fired.end());
    return result;
  }

 private:
  struct Watch {
    FileStat baseline;
    std::optional<FileStat> pending;
    std::int64_t pending_since_ms = 0;
  };
  ResourceManager& manager_;
  const SandboxedFileSource& source_;
  std::int64_t debounce_ms_;
  std::unordered_map<std::string, Watch> watches_;
};

}  // namespace wf::assets
