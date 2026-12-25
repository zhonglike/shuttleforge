#include "weftforge/core/job_system.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace wf {

JobSystem::JobSystem(std::size_t worker_count) : requested_workers_(worker_count) {}

JobSystem::~JobSystem() { stop(); }

void JobSystem::start() {
  if (running_.load()) {
    return;
  }
  std::size_t count = requested_workers_;
  if (count == 0) {
    count = std::thread::hardware_concurrency();
  }
  count = std::clamp<std::size_t>(count, 1, 8);
  stopping_.store(false);
  running_.store(true);
  workers_.reserve(count);
  for (std::size_t i = 0; i < count; ++i) {
    workers_.emplace_back(&JobSystem::worker_loop, this);
  }
}

void JobSystem::stop() {
  if (!running_.load()) {
    return;
  }
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_.store(true);
    // Cancel everything that has not started; running jobs finish normally.
    for (auto& [id, job] : jobs_) {
      (void)id;
      if (job.state == JobState::Pending || job.state == JobState::Ready) {
        job.state = JobState::Cancelled;
        job.result = JobResult{false, true, "cancelled by shutdown"};
      }
    }
    done_cv_.notify_all();
  }
  ready_cv_.notify_all();
  for (auto& worker : workers_) {
    if (worker.joinable()) {
      worker.join();
    }
  }
  workers_.clear();
  running_.store(false);
}

Result<JobHandle> JobSystem::submit(JobFunction fn, JobPriority priority,
                                    std::vector<JobHandle> dependencies) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!running_.load() || stopping_.load()) {
    return make_error(ErrorCode::ShutDown, "job system is shut down; submit rejected");
  }
  if (!fn) {
    return make_error(ErrorCode::InvalidArgument, "job function must not be empty");
  }
  const std::uint64_t id = next_id_++;
  Job& job = jobs_[id];
  job.id = id;
  job.fn = std::move(fn);
  job.priority = priority;
  job.sequence = next_sequence_++;
  job.state = JobState::Pending;
  job.deps_remaining = 0;
  job.dep_failed = false;

  for (const JobHandle dep : dependencies) {
    const auto it = jobs_.find(dep.id);
    if (it == jobs_.end()) {
      jobs_.erase(id);
      return make_error(ErrorCode::NotFound, "unknown dependency job id");
    }
    Job& dep_job = it->second;
    if (dep_job.state == JobState::Done) {
      continue;
    }
    if (dep_job.state == JobState::Failed || dep_job.state == JobState::Cancelled) {
      job.dep_failed = true;
      continue;
    }
    job.deps_remaining += 1;
    dep_job.dependents.push_back(id);
  }

  if (job.dep_failed) {
    job.state = JobState::Failed;
    job.result = JobResult{false, false, "dependency did not succeed"};
    failed_.fetch_add(1);
    done_cv_.notify_all();
  } else if (job.deps_remaining == 0) {
    job.state = JobState::Ready;
    ready_.push(ReadyItem{job.priority, job.sequence, job.id});
    ready_cv_.notify_one();
  }
  return JobHandle{id};
}

Result<JobResult> JobSystem::wait(JobHandle handle, double timeout_seconds) {
  std::unique_lock<std::mutex> lock(mutex_);
  const auto it = jobs_.find(handle.id);
  if (it == jobs_.end()) {
    if (pruned_set_.find(handle.id) != pruned_set_.end()) {
      return make_error(ErrorCode::NotFound, "job record recycled");
    }
    return make_error(ErrorCode::NotFound, "unknown job id");
  }
  const bool finished = done_cv_.wait_for(
      lock, std::chrono::duration<double>(timeout_seconds), [this, handle]() {
        const auto found = jobs_.find(handle.id);
        if (found == jobs_.end()) {
          return true;
        }
        const JobState state = found->second.state;
        return state == JobState::Done || state == JobState::Failed ||
               state == JobState::Cancelled;
      });
  if (!finished) {
    return make_error(ErrorCode::Timeout, "job did not finish in time");
  }
  Job& job = jobs_.at(handle.id);
  job.waited = true;
  return job.result;
}

bool JobSystem::release(JobHandle handle) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = jobs_.find(handle.id);
  if (it == jobs_.end()) {
    return false;
  }
  it->second.released = true;
  return true;
}

bool JobSystem::record_eligible_locked(const Job& job) const {
  if (job.state != JobState::Done && job.state != JobState::Failed &&
      job.state != JobState::Cancelled) {
    return false;
  }
  if (!job.waited && !job.released) {
    return false;
  }
  for (const std::uint64_t dependent_id : job.dependents) {
    const auto it = jobs_.find(dependent_id);
    if (it == jobs_.end()) {
      continue;  // already recycled => was terminal
    }
    const JobState state = it->second.state;
    if (state != JobState::Done && state != JobState::Failed &&
        state != JobState::Cancelled) {
      return false;
    }
  }
  return true;
}

std::size_t JobSystem::prune_locked(std::size_t target_max) {
  std::size_t pruned = 0;
  for (auto it = jobs_.begin(); it != jobs_.end();) {
    if (target_max != 0 && jobs_.size() <= target_max) {
      break;
    }
    if (record_eligible_locked(it->second)) {
      const std::uint64_t id = it->first;
      it = jobs_.erase(it);
      pruned_recent_.push_back(id);
      pruned_set_.insert(id);
      if (pruned_recent_.size() > kPrunedHistory) {
        pruned_set_.erase(pruned_recent_.front());
        pruned_recent_.pop_front();
      }
      pruned_total_.fetch_add(1);
      pruned += 1;
    } else {
      ++it;
    }
  }
  return pruned;
}

std::size_t JobSystem::prune_completed() {
  std::lock_guard<std::mutex> lock(mutex_);
  return prune_locked(0);
}

void JobSystem::set_max_records(std::size_t max_records) {
  std::lock_guard<std::mutex> lock(mutex_);
  max_records_ = max_records;
  if (max_records_ != 0) {
    prune_locked(max_records_);
  }
}

std::size_t JobSystem::record_count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return jobs_.size();
}

bool JobSystem::cancel(JobHandle handle) {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto it = jobs_.find(handle.id);
  if (it == jobs_.end()) {
    return false;
  }
  Job& job = it->second;
  if (job.state == JobState::Running) {
    job.cancel_flag.store(true);
    return true;
  }
  if (job.state == JobState::Pending || job.state == JobState::Ready) {
    finish_job_locked(job, JobState::Cancelled, JobResult{false, true, "cancelled"});
    done_cv_.notify_all();
    return true;
  }
  return false;
}

Status JobSystem::wait_idle(double timeout_seconds) {
  std::unique_lock<std::mutex> lock(mutex_);
  const bool idle = done_cv_.wait_for(lock, std::chrono::duration<double>(timeout_seconds),
                                      [this]() { return pending_count_locked() == 0; });
  if (!idle) {
    return make_error(ErrorCode::Timeout, "job system did not become idle in time");
  }
  return ok_status();
}

std::size_t JobSystem::pending_count_locked() const {
  std::size_t count = 0;
  for (const auto& [id, job] : jobs_) {
    (void)id;
    if (job.state == JobState::Pending || job.state == JobState::Ready ||
        job.state == JobState::Running) {
      count += 1;
    }
  }
  return count;
}

std::size_t JobSystem::pending_count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return pending_count_locked();
}

void JobSystem::finish_job_locked(Job& job, JobState terminal, JobResult result) {
  job.state = terminal;
  job.result = std::move(result);
  if (terminal == JobState::Done) {
    completed_.fetch_add(1);
  } else if (terminal == JobState::Failed) {
    failed_.fetch_add(1);
  }
  finish_depth_ += 1;
  propagate_locked(job);
  finish_depth_ -= 1;
  // Prune only at the outermost finish: pruning inside propagation could
  // erase a job whose dependents are still being walked.
  if (finish_depth_ == 0 && max_records_ != 0 && jobs_.size() > max_records_) {
    prune_locked(max_records_);
  }
}

void JobSystem::propagate_locked(Job& job) {
  const bool succeeded = job.state == JobState::Done;
  const std::vector<std::uint64_t> dependents = job.dependents;  // copy: recursion-safe
  for (const std::uint64_t dependent_id : dependents) {
    const auto it = jobs_.find(dependent_id);
    if (it == jobs_.end()) {
      continue;
    }
    Job& dependent = it->second;
    if (dependent.state != JobState::Pending) {
      continue;
    }
    if (!succeeded) {
      dependent.dep_failed = true;
    }
    if (dependent.deps_remaining > 0) {
      dependent.deps_remaining -= 1;
    }
    if (dependent.deps_remaining == 0) {
      if (dependent.dep_failed) {
        finish_job_locked(dependent, JobState::Failed,
                          JobResult{false, false, "dependency did not succeed"});
      } else {
        dependent.state = JobState::Ready;
        ready_.push(ReadyItem{dependent.priority, dependent.sequence, dependent.id});
        ready_cv_.notify_one();
      }
    }
  }
}

void JobSystem::worker_loop() {
  while (true) {
    JobFunction fn;
    std::uint64_t job_id = 0;
    std::atomic<bool>* cancel_flag = nullptr;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      ready_cv_.wait(lock, [this]() { return stopping_.load() || !ready_.empty(); });
      // Skip cancelled entries lazily.
      while (!ready_.empty()) {
        const ReadyItem item = ready_.top();
        ready_.pop();
        const auto it = jobs_.find(item.id);
        if (it != jobs_.end() && it->second.state == JobState::Ready) {
          it->second.state = JobState::Running;
          fn = it->second.fn;
          job_id = item.id;
          cancel_flag = &it->second.cancel_flag;  // std::map nodes are stable
          break;
        }
      }
      if (job_id == 0) {
        if (stopping_.load()) {
          return;
        }
        continue;
      }
      active_.fetch_add(1);
    }

    JobResult result{true, false, ""};
    JobState terminal = JobState::Done;
    try {
      JobContext context(*cancel_flag);
      fn(context);
      // The cancel flag is advisory: jobs that honor it exit early and
      // succeed; jobs report failure by throwing.
    } catch (const std::exception& ex) {
      terminal = JobState::Failed;
      result = JobResult{false, false, ex.what()};
    } catch (...) {
      terminal = JobState::Failed;
      result = JobResult{false, false, "unknown exception in job"};
    }

    {
      std::lock_guard<std::mutex> lock(mutex_);
      active_.fetch_sub(1);
      Job& job = jobs_.at(job_id);
      finish_job_locked(job, terminal, result);
      done_cv_.notify_all();
    }
  }
}

}  // namespace wf
