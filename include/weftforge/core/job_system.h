#pragma once

// WEFTFORGE core: job system (WF-M1-004).
//
// Dependency-aware multithreaded jobs with priorities, cooperative
// cancellation and bounded waits. Semantics are explicit and tested:
//  - A job runs only after all its dependencies succeed. If a dependency
//    fails or is cancelled, the dependent never runs and is marked Failed.
//  - Job exceptions are captured into the job result, never swallowed.
//  - submit() after stop() returns a ShutDown error (defined behavior).
//  - stop() cancels pending jobs, lets running jobs finish, then joins.
//  - Workers never block waiting on other jobs (dependency counters drive
//    readiness), so the system cannot deadlock through job waits.

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <unordered_set>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

enum class JobPriority { Low = 0, Normal = 1, High = 2 };

struct JobHandle {
  std::uint64_t id = 0;
  bool valid() const { return id != 0; }
  bool operator==(const JobHandle& other) const { return id == other.id; }
};

struct JobResult {
  bool succeeded = false;
  bool cancelled = false;
  std::string error_message;
};

class JobContext {
 public:
  explicit JobContext(std::atomic<bool>& cancel_flag) : cancel_flag_(cancel_flag) {}
  bool cancel_requested() const { return cancel_flag_.load(std::memory_order_relaxed); }

 private:
  std::atomic<bool>& cancel_flag_;
};

using JobFunction = std::function<void(JobContext&)>;

class JobSystem {
 public:
  explicit JobSystem(std::size_t worker_count = 0);
  ~JobSystem();

  JobSystem(const JobSystem&) = delete;
  JobSystem& operator=(const JobSystem&) = delete;

  void start();
  void stop();
  bool running() const { return running_.load(); }
  std::size_t worker_count() const { return workers_.size(); }

  Result<JobHandle> submit(JobFunction fn, JobPriority priority = JobPriority::Normal,
                           std::vector<JobHandle> dependencies = {});

  // Waits for a job to reach a terminal state. Returns Timeout error if the
  // bound elapses first; NotFound for unknown handles.
  Result<JobResult> wait(JobHandle handle, double timeout_seconds);

  // Pending jobs are cancelled without running; running jobs get their
  // cooperative cancel flag set. Returns false for unknown/terminal jobs.
  bool cancel(JobHandle handle);

  Status wait_idle(double timeout_seconds);
  std::size_t pending_count() const;
  std::size_t completed_count() const { return completed_.load(); }
  std::size_t failed_count() const { return failed_.load(); }

  // --- Job record lifecycle (TD-M1-01) -----------------------------------
  // A job record becomes recyclable when the job is terminal, an observer
  // has consumed it (wait() observed the terminal state, or release() was
  // called), and every dependent is terminal. prune_completed() erases
  // eligible records; wait() on a recycled handle returns NotFound with a
  // "job record recycled" message so stale handles are identifiable.
  bool release(JobHandle handle);
  std::size_t prune_completed();
  void set_max_records(std::size_t max_records);  // 0 = unbounded
  std::size_t record_count() const;
  std::size_t pruned_count() const { return pruned_total_.load(); }

 private:
  enum class JobState { Pending, Ready, Running, Done, Failed, Cancelled };

  struct Job {
    std::uint64_t id = 0;
    JobFunction fn;
    JobPriority priority = JobPriority::Normal;
    std::uint64_t sequence = 0;
    JobState state = JobState::Pending;
    std::size_t deps_remaining = 0;
    bool dep_failed = false;
    std::vector<std::uint64_t> dependents;
    JobResult result;
    std::atomic<bool> cancel_flag{false};
    bool waited = false;
    bool released = false;
  };

  struct ReadyItem {
    JobPriority priority;
    std::uint64_t sequence;
    std::uint64_t id;
    bool operator<(const ReadyItem& other) const {
      if (priority != other.priority) {
        return static_cast<int>(priority) < static_cast<int>(other.priority);
      }
      return sequence > other.sequence;  // FIFO within a priority
    }
  };

  void worker_loop();
  std::size_t pending_count_locked() const;
  bool record_eligible_locked(const Job& job) const;
  std::size_t prune_locked(std::size_t target_max);
  void finish_job_locked(Job& job, JobState terminal, JobResult result);
  void propagate_locked(Job& job);

  std::size_t requested_workers_;
  std::vector<std::thread> workers_;
  mutable std::mutex mutex_;
  std::condition_variable ready_cv_;
  std::condition_variable done_cv_;
  std::map<std::uint64_t, Job> jobs_;
  std::priority_queue<ReadyItem> ready_;
  std::uint64_t next_id_ = 1;
  std::uint64_t next_sequence_ = 1;
  std::atomic<bool> running_{false};
  std::atomic<bool> stopping_{false};
  std::atomic<std::size_t> active_{0};
  std::atomic<std::size_t> completed_{0};
  std::atomic<std::size_t> failed_{0};
  std::size_t max_records_ = 0;
  int finish_depth_ = 0;
  std::deque<std::uint64_t> pruned_recent_;
  std::unordered_set<std::uint64_t> pruned_set_;
  std::atomic<std::size_t> pruned_total_{0};
  static constexpr std::size_t kPrunedHistory = 4096;
};

}  // namespace wf
