#pragma once

// Shuttleforge editor step 8 (fifty-eighth cut,
// 2026-12-26): output log / console panel, data layer.
// Entries carry the engine's existing wf::LogLevel (core/
// log.h) and are kept in a bounded ring buffer with a
// dropped-entry count; the panel filters by minimum
// level and category, searches message text, and exports
// plain text. Sensitive keys are refused at the door:
// any category/message matching the same markers core
// diagnostics redacts (password / secret / token /
// api_key / credential / ...) is rejected by name and
// never stored, so exports cannot leak it. Header-only;
// real-window console rendering and live log streaming
// NOT_VERIFIED.

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/log.h"

namespace wf::editor::console58 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kLiveStreamingVerified = false;
inline constexpr std::size_t kMinCapacity = 16;
inline constexpr std::size_t kMaxCapacity = 100000;
inline constexpr std::size_t kDefaultCapacity = 2000;
inline constexpr std::size_t kMaxCategoryLength = 64;
inline constexpr std::size_t kMaxMessageLength = 4096;

inline const char* level_name(LogLevel level) {
  switch (level) {
    case LogLevel::Trace: return "TRACE";
    case LogLevel::Debug: return "DEBUG";
    case LogLevel::Info: return "INFO";
    case LogLevel::Warn: return "WARN";
    case LogLevel::Error: return "ERROR";
    case LogLevel::Fatal: return "FATAL";
  }
  return "?";
}

// Marker list mirrors wf::redact_sensitive in
// core/diagnostics.cpp; diagnostics redacts whole lines in
// crash reports, this panel refuses the entry outright.
inline const std::vector<const char*>& sensitive_markers() {
  static const std::vector<const char*> kMarkers = {
      "password",     "passwd",       "secret",
      "token",        "api_key",      "apikey",
      "credential",   "private_key",  "authorization",
      "bearer",       "cookie",       "session",
      "access_key",   "secret_key",   "client_secret",
      "refresh_token", "-----begin"};
  return kMarkers;
}

namespace detail {
inline std::string lowered(const std::string& s) {
  std::string out = s;
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) {
                   return static_cast<char>(std::tolower(c));
                 });
  return out;
}
}  // namespace detail

// First sensitive marker found in `text`
// (case-insensitive), or "" when clean. The marker name
// itself is safe to report; the matched text is not.
inline std::string sensitive_marker_in(const std::string& text) {
  const std::string low = detail::lowered(text);
  for (const char* marker : sensitive_markers())
    if (low.find(marker) != std::string::npos) return marker;
  return "";
}

struct LogEntry {
  std::uint64_t sequence = 0;   // monotonic, starts at 1
  std::int64_t timestamp_ms = 0;  // caller-supplied clock
  LogLevel level = LogLevel::Info;
  std::string category;
  std::string message;
};

struct PushResult {
  std::string error;
  std::uint64_t sequence = 0;  // 0 when refused
  bool ok() const { return error.empty(); }
};

struct ConsoleFilter {
  LogLevel min_level = LogLevel::Trace;
  std::string category;  // empty = all categories
  std::string search;    // empty = no text search;
                         // case-insensitive substring
};

class ConsoleLog {
 public:
  explicit ConsoleLog(std::size_t capacity = kDefaultCapacity)
      : capacity_(clamp_capacity(capacity)) {}

  // Re-size the ring. Capacity outside
  // [kMinCapacity, kMaxCapacity] is refused by name;
  // shrinking keeps the newest entries and counts the
  // trimmed ones as dropped.
  std::string set_capacity(std::size_t capacity) {
    if (capacity < kMinCapacity || capacity > kMaxCapacity)
      return "ConsoleLogCapacityInvalid:capacity=" +
             std::to_string(capacity) + ":allowed=" +
             std::to_string(kMinCapacity) + ".." +
             std::to_string(kMaxCapacity);
    capacity_ = capacity;
    trim();
    ++revision_;
    return "";
  }
  std::size_t capacity() const { return capacity_; }
  std::size_t size() const { return entries_.size(); }
  std::uint64_t dropped_count() const { return dropped_; }
  std::uint64_t rejected_count() const { return rejected_; }
  std::uint64_t revision() const { return revision_; }

  // Append one entry. Refusals (empty/overlong fields,
  // embedded newlines, sensitive markers) store nothing
  // and consume no sequence number; sensitive refusals
  // are counted in rejected_count.
  PushResult push(LogLevel level, std::string category,
                  std::string message,
                  std::int64_t timestamp_ms = 0) {
    PushResult out;
    if (category.empty() ||
        category.size() > kMaxCategoryLength) {
      out.error = "ConsoleLogCategoryInvalid:length=" +
                  std::to_string(category.size());
      return out;
    }
    if (message.empty() ||
        message.size() > kMaxMessageLength) {
      out.error = "ConsoleLogMessageInvalid:length=" +
                  std::to_string(message.size());
      return out;
    }
    if (category.find_first_of("\r\n") != std::string::npos ||
        message.find_first_of("\r\n") != std::string::npos) {
      out.error = "ConsoleLogNewlineRefused:category=" +
                  category;
      return out;
    }
    std::string marker = sensitive_marker_in(category);
    if (marker.empty()) marker = sensitive_marker_in(message);
    if (!marker.empty()) {
      ++rejected_;
      out.error = "ConsoleLogSensitiveKeyRejected:marker=" +
                  marker;
      return out;
    }
    LogEntry entry;
    entry.sequence = next_sequence_++;
    entry.timestamp_ms = timestamp_ms;
    entry.level = level;
    entry.category = std::move(category);
    entry.message = std::move(message);
    out.sequence = entry.sequence;
    entries_.push_back(std::move(entry));
    trim();
    ++revision_;
    return out;
  }

  // Oldest-first snapshot of the ring.
  const std::vector<LogEntry>& entries() const {
    return entries_;
  }

  bool matches(const LogEntry& entry,
               const ConsoleFilter& filter) const {
    if (static_cast<int>(entry.level) <
        static_cast<int>(filter.min_level))
      return false;
    if (!filter.category.empty() &&
        entry.category != filter.category)
      return false;
    if (!filter.search.empty()) {
      const std::string hay =
          detail::lowered(entry.category + " " + entry.message);
      if (hay.find(detail::lowered(filter.search)) ==
          std::string::npos)
        return false;
    }
    return true;
  }

  std::vector<LogEntry> query(
      const ConsoleFilter& filter) const {
    std::vector<LogEntry> out;
    for (const LogEntry& e : entries_)
      if (matches(e, filter)) out.push_back(e);
    return out;
  }

  std::size_t count_at_or_above(LogLevel level) const {
    std::size_t n = 0;
    for (const LogEntry& e : entries_)
      if (static_cast<int>(e.level) >= static_cast<int>(level))
        ++n;
    return n;
  }

  // Distinct categories in first-seen order.
  std::vector<std::string> categories() const {
    std::vector<std::string> out;
    for (const LogEntry& e : entries_)
      if (std::find(out.begin(), out.end(), e.category) ==
          out.end())
        out.push_back(e.category);
    return out;
  }

  void clear() {
    entries_.clear();
    ++revision_;
  }

  // Plain-text export of the filtered view, one entry per
  // line: "#<seq> [<LEVEL>] [<category>] <message>".
  // Entries were screened on push, so no sensitive marker
  // can appear here; the header states the filter and the
  // dropped/rejected counts for audit.
  std::string export_text(const ConsoleFilter& filter) const {
    const std::vector<LogEntry> rows = query(filter);
    std::string out = "# Shuttleforge console export entries=";
    out += std::to_string(rows.size());
    out += " min_level=";
    out += level_name(filter.min_level);
    out += " category=";
    out += filter.category.empty() ? "*" : filter.category;
    out += " dropped=" + std::to_string(dropped_);
    out += " rejected=" + std::to_string(rejected_);
    out += "\n";
    for (const LogEntry& e : rows) {
      out += "#" + std::to_string(e.sequence) + " [" +
             level_name(e.level) + "] [" + e.category +
             "] " + e.message + "\n";
    }
    return out;
  }

 private:
  static std::size_t clamp_capacity(std::size_t capacity) {
    if (capacity < kMinCapacity) return kMinCapacity;
    if (capacity > kMaxCapacity) return kMaxCapacity;
    return capacity;
  }
  void trim() {
    while (entries_.size() > capacity_) {
      entries_.erase(entries_.begin());
      ++dropped_;
    }
  }

  std::size_t capacity_;
  std::vector<LogEntry> entries_;
  std::uint64_t next_sequence_ = 1;
  std::uint64_t dropped_ = 0;
  std::uint64_t rejected_ = 0;
  std::uint64_t revision_ = 0;
};

inline std::string describe_log(const ConsoleLog& log) {
  return "ConsoleLog entries=" + std::to_string(log.size()) +
         " capacity=" + std::to_string(log.capacity()) +
         " dropped=" + std::to_string(log.dropped_count()) +
         " rejected=" + std::to_string(log.rejected_count()) +
         " revision=" + std::to_string(log.revision()) +
         " real_window=NOT_VERIFIED"
         " live_streaming=NOT_VERIFIED";
}

}  // namespace wf::editor::console58
