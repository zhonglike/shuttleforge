#pragma once

// WEFTFORGE core: application lifecycle.
//
// Owns the engine's core services (platform, time, events, tasks, modules)
// and drives a deterministic init -> tick -> shutdown sequence with explicit
// error reporting at every step. The native editor and game runtimes in
// later milestones host their loops on this lifecycle.

#include <string>

#include "weftforge/core/config.h"
#include "weftforge/core/event_bus.h"
#include "weftforge/core/job_system.h"
#include "weftforge/core/module_registry.h"
#include "weftforge/core/platform.h"
#include "weftforge/core/result.h"
#include "weftforge/core/task_scheduler.h"
#include "weftforge/core/time.h"

namespace wf {

struct AppConfig {
  std::string app_name = "weftforge";
  std::string log_file;              // empty = console only
  std::string config_file;           // empty = built-in defaults
  std::string crash_report_path;     // empty = crash handler disabled
  std::size_t worker_threads = 0;    // 0 = hardware concurrency (clamped)
};

class Application {
 public:
  explicit Application(AppConfig config);

  Application(const Application&) = delete;
  Application& operator=(const Application&) = delete;

  Status initialize();
  Status run_ticks(int ticks);
  Status shutdown();

  void request_shutdown() { shutdown_requested_ = true; }
  bool shutdown_requested() const { return shutdown_requested_; }
  bool initialized() const { return initialized_; }
  std::uint64_t tick_count() const { return tick_count_; }

  const PlatformInfo& platform() const { return platform_; }
  const Config& config() const { return config_; }
  TimeSystem& time() { return time_; }
  EventBus& events() { return events_; }
  TaskScheduler& tasks() { return tasks_; }
  JobSystem& jobs() { return jobs_; }
  ModuleRegistry& modules() { return modules_; }

 private:
  AppConfig app_config_;
  PlatformInfo platform_;
  Config config_;
  TimeSystem time_;
  EventBus events_;
  TaskScheduler tasks_;
  JobSystem jobs_;
  ModuleRegistry modules_;
  bool initialized_ = false;
  bool shutdown_requested_ = false;
  std::uint64_t tick_count_ = 0;
};

}  // namespace wf
