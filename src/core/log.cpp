#include "weftforge/core/log.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <iostream>

namespace wf {

const char* to_string(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    case LogLevel::Fatal: return "FATAL";
  }
  return "INFO";
}

std::string format_timestamp_utc() {
  const auto now = std::chrono::system_clock::now();
  const auto millis =
      std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
  const std::time_t seconds = std::chrono::system_clock::to_time_t(now);

  std::tm tm_utc{};
#if defined(_WIN32)
  gmtime_s(&tm_utc, &seconds);
#else
  gmtime_r(&seconds, &tm_utc);
#endif

  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
                tm_utc.tm_year + 1900, tm_utc.tm_mon + 1, tm_utc.tm_mday, tm_utc.tm_hour,
                tm_utc.tm_min, tm_utc.tm_sec, static_cast<int>(millis.count()));
  return std::string(buffer);
}

Logger& Logger::instance() {
  static Logger logger;
  return logger;
}

void Logger::set_level(LogLevel level) {
  std::lock_guard<std::mutex> lock(mutex_);
  level_ = level;
}

LogLevel Logger::level() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return level_;
}

void Logger::set_console_enabled(bool enabled) {
  std::lock_guard<std::mutex> lock(mutex_);
  console_enabled_ = enabled;
}

bool Logger::console_enabled() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return console_enabled_;
}

Status Logger::add_file_sink(const std::string& path) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (file_.is_open()) {
    file_.close();
  }
  file_.open(path, std::ios::out | std::ios::trunc);
  if (!file_.is_open()) {
    return make_error(ErrorCode::IoError, "cannot open log file: " + path);
  }
  return ok_status();
}

void Logger::close_file_sink() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (file_.is_open()) {
    file_.flush();
    file_.close();
  }
}

void Logger::log(LogLevel level, const std::string& category, const std::string& message) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (static_cast<int>(level) < static_cast<int>(level_)) {
    return;
  }
  const std::string line = format_timestamp_utc() + " [" + to_string(level) + "] [" + category +
                           "] " + message;
  recent_.push_back(line);
  while (recent_.size() > kRecentCapacity) {
    recent_.pop_front();
  }
  if (console_enabled_) {
    std::cout << line << '\n';
  }
  if (file_.is_open()) {
    file_ << line << '\n';
  }
}

std::vector<std::string> Logger::recent_lines(std::size_t max_lines) const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<std::string> out;
  const std::size_t start = recent_.size() > max_lines ? recent_.size() - max_lines : 0;
  for (std::size_t i = start; i < recent_.size(); ++i) {
    out.push_back(recent_[i]);
  }
  return out;
}

void Logger::flush() {
  std::lock_guard<std::mutex> lock(mutex_);
  std::cout.flush();
  if (file_.is_open()) {
    file_.flush();
  }
}

}  // namespace wf
