#include "weftforge/core/task_scheduler.h"

#include <algorithm>
#include <chrono>

namespace wf {

TaskScheduler::TaskScheduler(std::size_t worker_count) : requested_workers_(worker_count) {}

TaskScheduler::~TaskScheduler() { stop(); }

void TaskScheduler::start() {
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
    workers_.emplace_back(&TaskScheduler::worker_loop, this);
  }
}

void TaskScheduler::stop() {
  if (!running_.load()) {
    return;
  }
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_.store(true);
  }
  cv_.notify_all();
  for (auto& worker : workers_) {
    if (worker.joinable()) {
      worker.join();
    }
  }
  workers_.clear();
  running_.store(false);
}

std::size_t TaskScheduler::pending_count() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return queue_.size() + active_.load();
}

Status TaskScheduler::wait_idle(double timeout_seconds) {
  std::unique_lock<std::mutex> lock(mutex_);
  const bool idle = idle_cv_.wait_for(lock, std::chrono::duration<double>(timeout_seconds),
                                      [this]() { return queue_.empty() && active_.load() == 0; });
  if (!idle) {
    return make_error(ErrorCode::Timeout, "task scheduler did not become idle in time");
  }
  return ok_status();
}

void TaskScheduler::worker_loop() {
  while (true) {
    std::function<void()> task;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      cv_.wait(lock, [this]() { return stopping_.load() || !queue_.empty(); });
      if (stopping_.load() && queue_.empty()) {
        return;
      }
      if (queue_.empty()) {
        continue;
      }
      task = std::move(queue_.front());
      queue_.pop();
      active_.fetch_add(1);
    }
    task();
    {
      std::lock_guard<std::mutex> lock(mutex_);
      active_.fetch_sub(1);
      if (queue_.empty() && active_.load() == 0) {
        idle_cv_.notify_all();
      }
    }
  }
}

}  // namespace wf
