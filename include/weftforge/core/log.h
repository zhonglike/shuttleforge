#pragma once

// WEFTFORGE core: auditable logging.
//
// Log lines are timestamped (UTC, millisecond precision), leveled and
// categorized so engine runs can be audited after the fact. The logger is
// thread-safe and supports console and file sinks.

#include <deque>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

enum class LogLevel { Trace, Debug, Info, Warn, Error, Fatal };

const char* to_string(LogLevel level);

// ISO-8601 UTC timestamp with millisecond precision, e.g. 2026-12-08T03:20:00.123Z
std::string format_timestamp_utc();

class Logger {
 public:
  static Logger& instance();

  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;

  void set_level(LogLevel level);
  LogLevel level() const;

  void set_console_enabled(bool enabled);
  bool console_enabled() const;

  // Opens (truncates) the log file. Returns an error if it cannot be opened.
  Status add_file_sink(const std::string& path);
  void close_file_sink();

  void log(LogLevel level, const std::string& category, const std::string& message);
  void flush();

  // Most recent formatted log lines (oldest first), for crash correlation.
  std::vector<std::string> recent_lines(std::size_t max_lines) const;

 private:
  Logger() = default;

  mutable std::mutex mutex_;
  LogLevel level_ = LogLevel::Info;
  bool console_enabled_ = true;
  std::ofstream file_;
  std::deque<std::string> recent_;
  static constexpr std::size_t kRecentCapacity = 100;
};

}  // namespace wf

#define WF_LOG_TRACE(category, message) \
  ::wf::Logger::instance().log(::wf::LogLevel::Trace, (category), (message))
#define WF_LOG_DEBUG(category, message) \
  ::wf::Logger::instance().log(::wf::LogLevel::Debug, (category), (message))
#define WF_LOG_INFO(category, message) \
  ::wf::Logger::instance().log(::wf::LogLevel::Info, (category), (message))
#define WF_LOG_WARN(category, message) \
  ::wf::Logger::instance().log(::wf::LogLevel::Warn, (category), (message))
#define WF_LOG_ERROR(category, message) \
  ::wf::Logger::instance().log(::wf::LogLevel::Error, (category), (message))
