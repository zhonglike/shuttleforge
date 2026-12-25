#pragma once

// Shuttleforge core: frame profiler + telemetry / crash-report
// data layer (2026-12-25, clean-room).
//
// Complements, does not replace:
//  - core/perf.h      (histograms / counters / ScopedTimer)
//  - core/diagnostics.h (signal crash handler, redact_sensitive)
//  - core/log.h       (Logger recent_lines ring)
// This layer adds what those lack: per-frame nested zone trees
// with budgets, frame-time ring + spike capture, a trace-JSON
// text export, structured telemetry events with privacy
// filtering, a crash-bundle data format with breadcrumbs, a
// local-only upload-queue state machine (NO network code; the
// transport result is fed in by the caller), and a hysteresis
// quality-tier advisor fed by frame-time percentiles.
//
// Privacy rules are structural, not advisory:
//  - field keys that look like credentials (token / password /
//    secret / api_key / credential / authorization / cookie /
//    session) are rejected by name, never silently dropped;
//  - home-directory paths in values are redacted
//    (/home/<user>/, <local-path> C:\Users\<user>\);
//  - nothing here collects real user data or uploads anything.
//
// Time is injected (microseconds) so tests are deterministic;
// the RAII zone can also run on a steady_clock-backed profiler.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace wf::diag {

// ---- shared helpers -------------------------------------------------

inline std::string json_escape(const std::string& s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (static_cast<unsigned char>(c) < 0x20) {
          const char* hex = "0123456789abcdef";
          out += "\\u00";
          out += hex[(c >> 4) & 0xf];
          out += hex[c & 0xf];
        } else {
          out += c;
        }
    }
  }
  return out;
}

inline std::string to_lower(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return s;
}

// True when a field key looks like it carries a credential.
inline bool is_sensitive_key(const std::string& key) {
  const std::string k = to_lower(key);
  static const char* markers[] = {"token",     "password", "passwd",
                                  "secret",    "api_key",  "apikey",
                                  "credential", "authorization",
                                  "cookie",    "session",  "private_key"};
  for (const char* m : markers)
    if (k.find(m) != std::string::npos) return true;
  return false;
}

// Redact the username component of home-directory paths:
// /home/<user>/..., <local-path> C:\Users\<user>\...
// (any drive letter, either slash). Everything else is kept.
inline std::string redact_home_paths(const std::string& text) {
  std::string out = text;
  auto redact_after = [&out](const std::string& prefix, char sep) {
    std::size_t pos = 0;
    while ((pos = out.find(prefix, pos)) != std::string::npos) {
      std::size_t begin = pos + prefix.size();
      std::size_t end = out.find(sep, begin);
      if (end == std::string::npos) end = out.size();
      if (end > begin) {
        out.replace(begin, end - begin, "<redacted>");
        pos = begin + 10;
      } else {
        pos = begin;
      }
    }
  };
  redact_after("/home/", '/');
  redact_after("/Users/", '/');
  redact_after("\\Users\\", '\\');
  redact_after("/Users\\", '\\');
  return out;
}

inline double percentile_sorted(const std::vector<double>& sorted,
                                double q) {
  if (sorted.empty()) return 0.0;
  if (sorted.size() == 1) return sorted[0];
  double rank = q * static_cast<double>(sorted.size() - 1);
  std::size_t lo = static_cast<std::size_t>(std::floor(rank));
  std::size_t hi = std::min(lo + 1, sorted.size() - 1);
  double frac = rank - static_cast<double>(lo);
  return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

// ---- frame profiler -------------------------------------------------

struct ZoneRecord {
  std::string name;
  std::uint32_t depth = 0;
  double start_offset_us = 0.0;  // relative to frame start
  double duration_us = 0.0;
};

struct FrameSummary {
  std::uint64_t index = 0;
  double frame_ms = 0.0;
  std::map<std::string, double> zone_total_ms;   // summed per name
  std::map<std::string, std::uint64_t> counters; // e.g. draw_calls
  std::map<std::string, double> gauges;          // e.g. vram_mb
  std::vector<std::string> over_budget_zones;
};

struct ZoneStats {
  std::string name;
  std::uint64_t frames_present = 0;
  double min_ms = 0.0, avg_ms = 0.0, p95_ms = 0.0, max_ms = 0.0;
  double budget_ms = -1.0;  // <0: no budget set
  bool over_budget = false; // p95 exceeds budget
};

struct SpikeCapture {
  std::uint64_t spike_frame = 0;
  double spike_ms = 0.0;
  std::vector<FrameSummary> window;  // before + spike + after
};

enum class ProfilerError {
  None,
  FrameAlreadyOpen,
  NoOpenFrame,
  ZoneStackEmpty,     // end_scope without begin_scope
  ZonesStillOpen,     // end_frame with open zones
  InvalidConfig,
  InvalidName,
};

class FrameProfiler {
 public:
  struct Config {
    std::size_t frame_ring_capacity = 240;
    double spike_threshold_ms = 50.0;
    std::size_t spike_context_frames = 5;  // before and after
    std::size_t spike_capture_capacity = 8;
    bool valid() const {
      return frame_ring_capacity > 0 && spike_threshold_ms > 0.0 &&
             std::isfinite(spike_threshold_ms) &&
             spike_capture_capacity > 0;
    }
  };

  FrameProfiler() : cfg_(Config{}) {}
  explicit FrameProfiler(Config cfg) : cfg_(cfg) {}

  // Manual clock for deterministic tests / replay. When never
  // set, zones use steady_clock via now_us().
  void set_manual_time_us(double t) { manual_us_ = t; manual_ = true; }
  void advance_manual_us(double dt) { manual_us_ += dt; }
  double now_us() const {
    if (manual_) return manual_us_;
    return std::chrono::duration<double, std::micro>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
  }

  ProfilerError begin_frame() {
    if (!cfg_.valid()) return ProfilerError::InvalidConfig;
    if (frame_open_) return ProfilerError::FrameAlreadyOpen;
    frame_open_ = true;
    frame_start_us_ = now_us();
    zones_.clear();
    stack_.clear();
    counters_.clear();
    gauges_.clear();
    return ProfilerError::None;
  }

  ProfilerError begin_scope(const std::string& name) {
    if (!frame_open_) return ProfilerError::NoOpenFrame;
    if (name.empty()) return ProfilerError::InvalidName;
    OpenZone z;
    z.name = name;
    z.depth = static_cast<std::uint32_t>(stack_.size());
    z.start_us = now_us();
    stack_.push_back(std::move(z));
    return ProfilerError::None;
  }

  ProfilerError end_scope() {
    if (!frame_open_) return ProfilerError::NoOpenFrame;
    if (stack_.empty()) return ProfilerError::ZoneStackEmpty;
    OpenZone z = std::move(stack_.back());
    stack_.pop_back();
    ZoneRecord r;
    r.name = z.name;
    r.depth = z.depth;
    r.start_offset_us = z.start_us - frame_start_us_;
    r.duration_us = std::max(0.0, now_us() - z.start_us);
    zones_.push_back(std::move(r));
    return ProfilerError::None;
  }

  // Per-frame counters (draw_calls, triangles, instances, ...)
  // and gauges (vram_mb, resident_cells, ...). Reset each frame.
  void add_counter(const std::string& name, std::uint64_t delta) {
    counters_[name] += delta;
  }
  void set_gauge(const std::string& name, double value) {
    gauges_[name] = value;
  }
  void set_budget_ms(const std::string& zone, double budget_ms) {
    budgets_[zone] = budget_ms;
  }

  // Close the frame. frame_ms < 0 means "measure from clock".
  ProfilerError end_frame(double frame_ms = -1.0) {
    if (!frame_open_) return ProfilerError::NoOpenFrame;
    if (!stack_.empty()) return ProfilerError::ZonesStillOpen;
    frame_open_ = false;
    FrameSummary s;
    s.index = next_index_++;
    s.frame_ms = frame_ms >= 0.0
                     ? frame_ms
                     : std::max(0.0, (now_us() - frame_start_us_) / 1000.0);
    for (const ZoneRecord& z : zones_)
      s.zone_total_ms[z.name] += z.duration_us / 1000.0;
    s.counters = counters_;
    s.gauges = gauges_;
    for (const auto& [name, total] : s.zone_total_ms) {
      auto it = budgets_.find(name);
      if (it != budgets_.end() && total > it->second)
        s.over_budget_zones.push_back(name);
    }
    last_zones_ = zones_;
    last_frame_start_us_ = frame_start_us_;
    ring_.push_back(s);
    while (ring_.size() > cfg_.frame_ring_capacity)
      ring_.erase(ring_.begin());
    update_spikes(s);
    return ProfilerError::None;
  }

  const std::vector<FrameSummary>& frames() const { return ring_; }
  const std::vector<ZoneRecord>& last_frame_zones() const {
    return last_zones_;
  }
  const std::vector<SpikeCapture>& spikes() const { return spikes_; }

  // Frame-time percentiles over the retained ring (ms).
  double frame_percentile_ms(double q) const {
    std::vector<double> v;
    v.reserve(ring_.size());
    for (const FrameSummary& f : ring_) v.push_back(f.frame_ms);
    std::sort(v.begin(), v.end());
    return percentile_sorted(v, q);
  }

  // Per-zone-name stats over retained frames (frames where the
  // zone was absent do not count as zero).
  std::vector<ZoneStats> zone_stats() const {
    std::map<std::string, std::vector<double>> by_name;
    for (const FrameSummary& f : ring_)
      for (const auto& [name, total] : f.zone_total_ms)
        by_name[name].push_back(total);
    std::vector<ZoneStats> out;
    for (auto& [name, samples] : by_name) {
      std::sort(samples.begin(), samples.end());
      ZoneStats st;
      st.name = name;
      st.frames_present = samples.size();
      st.min_ms = samples.front();
      st.max_ms = samples.back();
      double sum = 0.0;
      for (double x : samples) sum += x;
      st.avg_ms = sum / static_cast<double>(samples.size());
      st.p95_ms = percentile_sorted(samples, 0.95);
      auto it = budgets_.find(name);
      if (it != budgets_.end()) {
        st.budget_ms = it->second;
        st.over_budget = st.p95_ms > it->second;
      }
      out.push_back(std::move(st));
    }
    return out;
  }

  // Trace-JSON text export of the last completed frame's zones,
  // Chrome-trace-event *style* (ph:"X" complete events). This is
  // our own writer; compatibility with any specific viewer is
  // NOT_VERIFIED.
  std::string export_trace_json() const {
    std::string out = "{\"traceEvents\":[";
    bool first = true;
    for (const ZoneRecord& z : last_zones_) {
      if (!first) out += ",";
      first = false;
      out += "{\"name\":\"" + json_escape(z.name) +
             "\",\"cat\":\"zone\",\"ph\":\"X\",\"ts\":" +
             std::to_string(static_cast<long long>(z.start_offset_us)) +
             ",\"dur\":" +
             std::to_string(static_cast<long long>(z.duration_us)) +
             ",\"pid\":1,\"tid\":1,\"args\":{\"depth\":" +
             std::to_string(z.depth) + "}}";
    }
    out += "],\"displayTimeUnit\":\"ms\"}";
    return out;
  }

 private:
  struct OpenZone {
    std::string name;
    std::uint32_t depth = 0;
    double start_us = 0.0;
  };

  void update_spikes(const FrameSummary& s) {
    if (pending_spike_) {
      pending_spike_->window.push_back(s);
      if (--pending_after_ == 0) {
        spikes_.push_back(std::move(*pending_spike_));
        pending_spike_.reset();
        while (spikes_.size() > cfg_.spike_capture_capacity)
          spikes_.erase(spikes_.begin());
      }
      return;  // one capture at a time; spikes inside are data
    }
    if (s.frame_ms > cfg_.spike_threshold_ms) {
      SpikeCapture cap;
      cap.spike_frame = s.index;
      cap.spike_ms = s.frame_ms;
      std::size_t ctx = cfg_.spike_context_frames;
      std::size_t avail = ring_.size() - 1;  // frames before spike
      std::size_t take = std::min(ctx, avail);
      for (std::size_t i = ring_.size() - 1 - take; i < ring_.size();
           ++i)
        cap.window.push_back(ring_[i]);
      if (ctx == 0) {
        spikes_.push_back(std::move(cap));
        while (spikes_.size() > cfg_.spike_capture_capacity)
          spikes_.erase(spikes_.begin());
      } else {
        pending_spike_ = std::move(cap);
        pending_after_ = ctx;
      }
    }
  }

  Config cfg_;
  bool manual_ = false;
  double manual_us_ = 0.0;
  bool frame_open_ = false;
  double frame_start_us_ = 0.0;
  double last_frame_start_us_ = 0.0;
  std::uint64_t next_index_ = 0;
  std::vector<OpenZone> stack_;
  std::vector<ZoneRecord> zones_;
  std::vector<ZoneRecord> last_zones_;
  std::map<std::string, std::uint64_t> counters_;
  std::map<std::string, double> gauges_;
  std::map<std::string, double> budgets_;
  std::vector<FrameSummary> ring_;
  std::vector<SpikeCapture> spikes_;
  std::optional<SpikeCapture> pending_spike_;
  std::size_t pending_after_ = 0;
};

// RAII zone. Errors are swallowed by design (profiling must
// never break the frame); use begin/end_scope directly when
// the error matters.
class ScopedZone {
 public:
  ScopedZone(FrameProfiler& profiler, const std::string& name)
      : profiler_(profiler) {
    active_ = profiler_.begin_scope(name) == ProfilerError::None;
  }
  ~ScopedZone() {
    if (active_) profiler_.end_scope();
  }
  ScopedZone(const ScopedZone&) = delete;
  ScopedZone& operator=(const ScopedZone&) = delete;

 private:
  FrameProfiler& profiler_;
  bool active_ = false;
};

// Local measured cost of an empty RAII zone pair (ns, average).
// A measurement on this machine only; never extrapolated.
inline double measure_empty_zone_overhead_ns(int iterations = 20000) {
  if (iterations <= 0) return 0.0;
  FrameProfiler p;
  p.begin_frame();
  auto t0 = std::chrono::steady_clock::now();
  for (int i = 0; i < iterations; ++i) {
    ScopedZone z(p, "empty");
  }
  auto t1 = std::chrono::steady_clock::now();
  p.end_frame(0.0);
  return std::chrono::duration<double, std::nano>(t1 - t0).count() /
         static_cast<double>(iterations);
}

// ---- telemetry event ------------------------------------------------

enum class TelemetryError {
  None,
  SensitiveField,   // credential-looking key: rejected by name
  InvalidField,     // empty key / non-finite number
  MissingRequired,  // version / platform / event name empty
};

struct TelemetryEvent {
  std::string event_name;
  std::string engine_version;
  std::string platform;               // e.g. "linux-x86_64"
  std::uint32_t quality_tier = 0;     // QualityTier L0-L4 value
  double frame_p50_ms = -1.0;         // <0: not measured
  double frame_p95_ms = -1.0;
  double frame_p99_ms = -1.0;
  std::int64_t memory_available_bytes = -1;  // <0: unknown
  std::map<std::string, std::string> fields;  // sorted, deterministic

  TelemetryError validate(std::string* bad_key = nullptr) const {
    if (event_name.empty() || engine_version.empty() ||
        platform.empty())
      return TelemetryError::MissingRequired;
    for (double v : {frame_p50_ms, frame_p95_ms, frame_p99_ms})
      if (!std::isfinite(v)) return TelemetryError::InvalidField;
    for (const auto& [k, v] : fields) {
      if (k.empty()) return TelemetryError::InvalidField;
      if (is_sensitive_key(k)) {
        if (bad_key) *bad_key = k;
        return TelemetryError::SensitiveField;
      }
      (void)v;
    }
    return TelemetryError::None;
  }

  // Deterministic JSON; values home-path-redacted. Call
  // validate() first: serialization assumes it passed.
  std::string to_json() const {
    std::string out = "{\"event\":\"" + json_escape(event_name) +
                      "\",\"engine_version\":\"" +
                      json_escape(engine_version) +
                      "\",\"platform\":\"" + json_escape(platform) +
                      "\",\"quality_tier\":" +
                      std::to_string(quality_tier);
    auto num = [&out](const char* key, double v) {
      if (v >= 0.0) {
        out += ",\"";
        out += key;
        out += "\":";
        out += std::to_string(v);
      }
    };
    num("frame_p50_ms", frame_p50_ms);
    num("frame_p95_ms", frame_p95_ms);
    num("frame_p99_ms", frame_p99_ms);
    if (memory_available_bytes >= 0)
      out += ",\"memory_available_bytes\":" +
             std::to_string(memory_available_bytes);
    out += ",\"fields\":{";
    bool first = true;
    for (const auto& [k, v] : fields) {
      if (!first) out += ",";
      first = false;
      out += "\"" + json_escape(k) + "\":\"" +
             json_escape(redact_home_paths(v)) + "\"";
    }
    out += "}}";
    return out;
  }
};

// Fill frame percentiles + memory from a profiler / caller
// reading. Memory is caller-supplied (platform layer owns the
// actual /proc or OS query); -1 stays "unknown".
inline TelemetryEvent make_frame_telemetry(
    const std::string& event_name, const std::string& version,
    const std::string& platform, std::uint32_t quality_tier,
    const FrameProfiler& profiler,
    std::int64_t memory_available_bytes) {
  TelemetryEvent e;
  e.event_name = event_name;
  e.engine_version = version;
  e.platform = platform;
  e.quality_tier = quality_tier;
  if (!profiler.frames().empty()) {
    e.frame_p50_ms = profiler.frame_percentile_ms(0.50);
    e.frame_p95_ms = profiler.frame_percentile_ms(0.95);
    e.frame_p99_ms = profiler.frame_percentile_ms(0.99);
  }
  e.memory_available_bytes = memory_available_bytes;
  return e;
}

// ---- crash bundle ---------------------------------------------------

class BreadcrumbRing {
 public:
  explicit BreadcrumbRing(std::size_t capacity = 64)
      : capacity_(capacity == 0 ? 1 : capacity) {}
  void add(std::string crumb) {
    items_.push_back(redact_home_paths(crumb));
    while (items_.size() > capacity_) items_.erase(items_.begin());
  }
  const std::vector<std::string>& items() const { return items_; }

 private:
  std::size_t capacity_;
  std::vector<std::string> items_;
};

struct CrashBundle {
  std::string signal_name;       // e.g. "SIGSEGV", or "" 
  std::string exception_desc;    // e.g. what() text, or ""
  std::vector<std::string> breadcrumbs;
  std::vector<std::string> log_tail;  // caller passes Logger tail
  std::map<std::string, std::string> system_fields;
  TelemetryEvent telemetry;

  TelemetryError validate(std::string* bad_key = nullptr) const {
    if (signal_name.empty() && exception_desc.empty())
      return TelemetryError::MissingRequired;
    for (const auto& [k, v] : system_fields) {
      if (k.empty()) return TelemetryError::InvalidField;
      if (is_sensitive_key(k)) {
        if (bad_key) *bad_key = k;
        return TelemetryError::SensitiveField;
      }
      (void)v;
    }
    return telemetry.validate(bad_key);
  }

  // Local on-disk text format: header line + JSON body +
  // FNV-1a checksum line. Integrity check only, not a
  // signature; tampering is detectable, not prevented.
  std::string serialize() const {
    std::string body = "{\"signal\":\"" +
                       json_escape(signal_name) +
                       "\",\"exception\":\"" +
                       json_escape(redact_home_paths(exception_desc)) +
                       "\",\"breadcrumbs\":[";
    bool first = true;
    for (const std::string& b : breadcrumbs) {
      if (!first) body += ",";
      first = false;
      body += "\"" + json_escape(redact_home_paths(b)) + "\"";
    }
    body += "],\"log_tail\":[";
    first = true;
    for (const std::string& l : log_tail) {
      if (!first) body += ",";
      first = false;
      body += "\"" + json_escape(redact_home_paths(l)) + "\"";
    }
    body += "],\"system\":{";
    first = true;
    for (const auto& [k, v] : system_fields) {
      if (!first) body += ",";
      first = false;
      body += "\"" + json_escape(k) + "\":\"" +
              json_escape(redact_home_paths(v)) + "\"";
    }
    body += "},\"telemetry\":" + telemetry.to_json() + "}";
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : body) {
      h ^= c;
      h *= 1099511628211ull;
    }
    return "WFCRASH1\n" + body + "\nfnv1a64:" + std::to_string(h) +
           "\n";
  }
};

// Verify a serialized bundle's header + checksum (not parse).
inline bool verify_crash_bundle_text(const std::string& text) {
  const std::string header = "WFCRASH1\n";
  if (text.rfind(header, 0) != 0) return false;
  std::size_t mark = text.rfind("\nfnv1a64:");
  if (mark == std::string::npos || mark < header.size()) return false;
  std::string body = text.substr(header.size(), mark - header.size());
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : body) {
    h ^= c;
    h *= 1099511628211ull;
  }
  std::string tail = text.substr(mark + 9);
  if (!tail.empty() && tail.back() == '\n') tail.pop_back();
  return tail == std::to_string(h);
}

// ---- local upload queue (no network) --------------------------------

enum class UploadState {
  Queued,
  Uploading,
  RetryWait,
  Done,
  FailedPermanent,
};

enum class UploadError {
  None,
  UnknownId,
  DuplicateId,
  IllegalTransition,
  InvalidConfig,
};

struct UploadItem {
  std::string id;
  std::uint64_t bytes = 0;
  UploadState state = UploadState::Queued;
  std::uint32_t attempts = 0;
  double next_attempt_at_s = 0.0;
};

// Deterministic retry queue. The caller performs any real
// transport (none exists in this layer) and reports the
// outcome via mark_success / mark_failure. Backoff: base *
// 2^attempt capped, plus deterministic jitter from id+attempt
// so fleets do not retry in lockstep and tests reproduce.
class UploadQueue {
 public:
  struct Config {
    double base_backoff_s = 30.0;
    double max_backoff_s = 3600.0;
    std::uint32_t max_attempts = 5;
    bool valid() const {
      return base_backoff_s > 0.0 && max_backoff_s >= base_backoff_s &&
             max_attempts > 0 && std::isfinite(base_backoff_s) &&
             std::isfinite(max_backoff_s);
    }
  };

  UploadQueue() : cfg_(Config{}) {}
  explicit UploadQueue(Config cfg) : cfg_(cfg) {}

  UploadError enqueue(const std::string& id, std::uint64_t bytes,
                      double now_s) {
    if (!cfg_.valid() || id.empty()) return UploadError::InvalidConfig;
    if (find_mut(id)) return UploadError::DuplicateId;
    UploadItem it;
    it.id = id;
    it.bytes = bytes;
    it.next_attempt_at_s = now_s;
    items_.push_back(std::move(it));
    return UploadError::None;
  }

  // Ids due to start an attempt at now_s (Queued, or RetryWait
  // whose backoff elapsed). Does not change state.
  std::vector<std::string> due(double now_s) const {
    std::vector<std::string> out;
    for (const UploadItem& it : items_)
      if ((it.state == UploadState::Queued ||
           it.state == UploadState::RetryWait) &&
          now_s >= it.next_attempt_at_s)
        out.push_back(it.id);
    return out;
  }

  UploadError begin_attempt(const std::string& id, double now_s) {
    UploadItem* it = find_mut(id);
    if (!it) return UploadError::UnknownId;
    if ((it->state != UploadState::Queued &&
         it->state != UploadState::RetryWait) ||
        now_s < it->next_attempt_at_s)
      return UploadError::IllegalTransition;
    it->state = UploadState::Uploading;
    ++it->attempts;
    return UploadError::None;
  }

  UploadError mark_success(const std::string& id) {
    UploadItem* it = find_mut(id);
    if (!it) return UploadError::UnknownId;
    if (it->state != UploadState::Uploading)
      return UploadError::IllegalTransition;
    it->state = UploadState::Done;
    return UploadError::None;
  }

  UploadError mark_failure(const std::string& id, double now_s) {
    UploadItem* it = find_mut(id);
    if (!it) return UploadError::UnknownId;
    if (it->state != UploadState::Uploading)
      return UploadError::IllegalTransition;
    if (it->attempts >= cfg_.max_attempts) {
      it->state = UploadState::FailedPermanent;
    } else {
      it->state = UploadState::RetryWait;
      it->next_attempt_at_s = now_s + backoff_s(*it);
    }
    return UploadError::None;
  }

  const UploadItem* find(const std::string& id) const {
    for (const UploadItem& it : items_)
      if (it.id == id) return &it;
    return nullptr;
  }
  const std::vector<UploadItem>& items() const { return items_; }

  double backoff_s(const UploadItem& it) const {
    double exp = cfg_.base_backoff_s;
    for (std::uint32_t i = 1; i < it.attempts; ++i) exp *= 2.0;
    exp = std::min(exp, cfg_.max_backoff_s);
    // Deterministic jitter in [0, 25% of exp).
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : it.id) {
      h ^= c;
      h *= 1099511628211ull;
    }
    h ^= it.attempts + 0x9e3779b97f4a7c15ull;
    h *= 1099511628211ull;
    double frac = static_cast<double>(h % 10000) / 10000.0;
    return exp + exp * 0.25 * frac;
  }

 private:
  UploadItem* find_mut(const std::string& id) {
    for (UploadItem& it : items_)
      if (it.id == id) return &it;
    return nullptr;
  }
  Config cfg_;
  std::vector<UploadItem> items_;
};

// ---- quality-tier advisor -------------------------------------------
//
// Maps frame-time p95 to a QualityTier value (1=low, 2=medium,
// 3=high, matching render/csm_drs.h presets) with hysteresis
// and a minimum dwell so the tier cannot flap frame to frame.
// Downgrade fast-ish (p95 over target by >10%), upgrade only
// with large headroom (p95 under 55% of target). Invalid
// samples hold the current tier and say so; this layer never
// guesses upward from bad data.
struct QualityAdvice {
  std::uint32_t tier = 2;
  bool changed = false;
  bool invalid_sample = false;
};

class QualityAdvisor {
 public:
  struct Config {
    std::uint32_t initial_tier = 2;
    std::uint32_t min_tier = 1;
    std::uint32_t max_tier = 3;
    std::uint64_t min_dwell_evals = 120;  // evals between changes
    double downgrade_ratio = 1.10;
    double upgrade_ratio = 0.55;
    bool valid() const {
      return min_tier >= 1 && max_tier >= min_tier &&
             initial_tier >= min_tier && initial_tier <= max_tier &&
             downgrade_ratio > 1.0 && upgrade_ratio > 0.0 &&
             upgrade_ratio < 1.0;
    }
  };

  QualityAdvisor() : cfg_(Config{}), tier_(cfg_.initial_tier) {}
  explicit QualityAdvisor(Config cfg)
      : cfg_(cfg), tier_(cfg.initial_tier) {}

  QualityAdvice evaluate(double frame_p95_ms, double target_ms) {
    QualityAdvice a;
    a.tier = tier_;
    ++evals_since_change_;
    if (!cfg_.valid() || !(frame_p95_ms > 0.0) ||
        !(target_ms > 0.0) || !std::isfinite(frame_p95_ms) ||
        !std::isfinite(target_ms)) {
      a.invalid_sample = true;
      return a;
    }
    if (evals_since_change_ < cfg_.min_dwell_evals) return a;
    const double ratio = frame_p95_ms / target_ms;
    if (ratio > cfg_.downgrade_ratio && tier_ > cfg_.min_tier) {
      --tier_;
      a.changed = true;
    } else if (ratio < cfg_.upgrade_ratio && tier_ < cfg_.max_tier) {
      ++tier_;
      a.changed = true;
    }
    if (a.changed) evals_since_change_ = 0;
    a.tier = tier_;
    return a;
  }

  std::uint32_t tier() const { return tier_; }

 private:
  Config cfg_;
  std::uint32_t tier_;
  std::uint64_t evals_since_change_ = ~0ull / 2;  // first change allowed
};

}  // namespace wf::diag
