#pragma once

// WEFTFORGE core: task scheduler (thread pool).
//
// All waits carry an explicit timeout: wait_idle() reports Timeout instead
// of blocking forever, so a stuck task is diagnosable rather than a silent
// hang. Worker count defaults to hardware concurrency clamped to [1, 8].

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

class TaskScheduler {
 public:
  explicit TaskScheduler(std::size_t worker_count = 0);
  ~TaskScheduler();

  TaskScheduler(const TaskScheduler&) = delete;
  TaskScheduler& operator=(const TaskScheduler&) = delete;

  void start();
  void stop();
  bool running() const { return running_.load(); }
  std::size_t worker_count() const { return workers_.size(); }
  std::size_t pending_count() const;

  // Submits a task. If the scheduler is stopped (or stopping), the returned
  // future is immediately ready with a std::runtime_error exception:
  // submit-after-stop is defined behavior, never a hang (WF-M1-004).
  template <typename F>
  auto submit(F&& fn) -> std::future<decltype(fn())> {
    using ReturnType = decltype(fn());
    std::lock_guard<std::mutex> lock(mutex_);
    if (!running_.load() || stopping_.load()) {
      std::promise<ReturnType> promise;
      promise.set_exception(
          std::make_exception_ptr(std::runtime_error("task scheduler is shut down")));
      return promise.get_future();
    }
    auto task = std::make_shared<std::packaged_task<ReturnType()>>(std::forward<F>(fn));
    std::future<ReturnType> future = task->get_future();
    queue_.emplace([task]() { (*task)(); });
    cv_.notify_one();
    return future;
  }

  bool accepts_tasks() const { return running_.load() && !stopping_.load(); }

  // Blocks until the queue is empty and no task is executing, or the timeout
  // elapses (ErrorCode::Timeout). Never waits without a bound.
  Status wait_idle(double timeout_seconds);

 private:
  void worker_loop();

  std::size_t requested_workers_;
  std::vector<std::thread> workers_;
  std::queue<std::function<void()>> queue_;
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  std::condition_variable idle_cv_;
  std::atomic<bool> running_{false};
  std::atomic<bool> stopping_{false};
  std::atomic<std::size_t> active_{0};
};

}  // namespace wf
