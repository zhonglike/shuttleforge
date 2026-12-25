#include "weftforge/core/lifecycle.h"

#include "weftforge/build_info.h"
#include "weftforge/core/diagnostics.h"
#include "weftforge/core/log.h"

namespace wf {

Application::Application(AppConfig config)
    : app_config_(std::move(config)),
      tasks_(app_config_.worker_threads),
      jobs_(app_config_.worker_threads) {}

Status Application::initialize() {
  if (initialized_) {
    return make_error(ErrorCode::AlreadyExists, "application already initialized");
  }

  platform_ = detect_platform();

  if (!app_config_.log_file.empty()) {
    if (auto status = Logger::instance().add_file_sink(app_config_.log_file); !status) {
      return status;
    }
  }

  WF_LOG_INFO("core", app_config_.app_name + " " + build_info::kVersion + " (" +
                          build_info::kGitRevision + ") starting");
  WF_LOG_INFO("core", "platform: " + platform_summary(platform_));

  if (!app_config_.config_file.empty()) {
    auto loaded = Config::load_from_file(app_config_.config_file);
    if (!loaded) {
      return loaded.error();
    }
    config_ = std::move(loaded.value());
    WF_LOG_INFO("core", "config loaded: " + app_config_.config_file + " (" +
                            std::to_string(config_.size()) + " keys)");
  }

  const double game_rate = config_.get_double("time.game_rate", kDefaultGameRate);
  time_.game().set_rate(game_rate);
  WF_LOG_INFO("core", "game time rate: " + std::to_string(game_rate) + "x");

  tasks_.start();
  WF_LOG_INFO("core", "task scheduler started with " + std::to_string(tasks_.worker_count()) +
                          " workers");
  jobs_.start();
  WF_LOG_INFO("core", "job system started with " + std::to_string(jobs_.worker_count()) +
                          " workers");

  if (!app_config_.crash_report_path.empty()) {
    if (auto status = install_crash_handler(app_config_.crash_report_path); !status) {
      WF_LOG_WARN("core", "crash handler not installed: " + status.error().message);
    } else {
      WF_LOG_INFO("core", "crash handler installed: " + app_config_.crash_report_path);
    }
  }

  if (auto status = modules_.initialize_all(); !status) {
    jobs_.stop();
    tasks_.stop();
    return status;
  }
  WF_LOG_INFO("core", "modules initialized: " + std::to_string(modules_.module_count()));

  events_.publish("app.initialized", app_config_.app_name);
  initialized_ = true;
  return ok_status();
}

Status Application::run_ticks(int ticks) {
  if (!initialized_) {
    return make_error(ErrorCode::NotInitialized, "application not initialized");
  }
  if (ticks < 0) {
    return make_error(ErrorCode::InvalidArgument, "tick count must not be negative");
  }
  for (int i = 0; i < ticks; ++i) {
    if (shutdown_requested_) {
      break;
    }
    time_.tick();
    ++tick_count_;
    events_.publish("app.tick", std::to_string(tick_count_));
  }
  return ok_status();
}

Status Application::shutdown() {
  if (!initialized_) {
    return ok_status();
  }
  events_.publish("app.shutting_down", app_config_.app_name);
  modules_.shutdown_all();
  if (auto status = jobs_.wait_idle(5.0); !status) {
    WF_LOG_WARN("core", "job system did not drain within timeout; forcing stop");
  }
  jobs_.stop();
  if (auto status = tasks_.wait_idle(5.0); !status) {
    WF_LOG_WARN("core", "task scheduler did not drain within timeout; forcing stop");
  }
  tasks_.stop();
  uninstall_crash_handler();
  WF_LOG_INFO("core", "shutdown complete after " + std::to_string(tick_count_) + " ticks, game time " +
                          std::to_string(time_.game().game_seconds()) + "s");
  Logger::instance().flush();
  Logger::instance().close_file_sink();
  initialized_ = false;
  return ok_status();
}

}  // namespace wf
