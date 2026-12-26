#pragma once

// Shuttleforge editor step 21 (seventy-first cut,
// 2026-12-26): telemetry / crash panel, data layer.
// Event categories with sampling rate and retention,
// authored event schemas, a crash-report spec and a
// queue budget are validated with cross-field
// contradictions refused by name. Consent is opt-in
// and defaults off; crash reports need their own
// opt-in on top. Sensitive property keys (password /
// token / secret / key and friends) are refused by
// name at authoring time: the refusal names only the
// sensitive kind, never the submitted key or any
// value, and nothing is stored. Edits are
// transactional: a refused edit leaves the panel
// untouched. Serialisation is deterministic (fixed
// field order, sorted categories / events / property
// keys, exact float round-trip) and deserialise is
// strict and transactional.
//
// Caliber, in plain fields: collected=false and
// uploaded=false everywhere. Nothing here records an
// event, writes a crash dump or talks to a network;
// record_event, capture_crash and upload_reports are
// refused by name. Header-only; real-window panel
// rendering, real collection and real upload
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::telemetry71 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealCollectionVerified = false;
inline constexpr bool kRealUploadVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxEvents = 64;
inline constexpr std::size_t kMaxPropertyKeys = 16;
inline constexpr int kMinRetentionDays = 1;
inline constexpr int kMaxRetentionDays = 365;
inline constexpr int kMaxBreadcrumbs = 200;
inline constexpr int kMaxStackFrames = 512;

enum class EventCategory {
  Session,
  Gameplay,
  Performance,
  Editor,
  Error,
  Crash
};

inline const char* event_category_name(EventCategory category) {
  switch (category) {
    case EventCategory::Session: return "session";
    case EventCategory::Gameplay: return "gameplay";
    case EventCategory::Performance: return "performance";
    case EventCategory::Editor: return "editor";
    case EventCategory::Error: return "error";
    case EventCategory::Crash: return "crash";
  }
  return "unknown";
}

// Consent is opt-in and defaults off. Crash reports
// and the anonymous id each need the base opt-in
// first; neither can stand alone.
struct ConsentSettings {
  bool opt_in = false;
  bool crash_reports_opt_in = false;
  bool share_anonymous_id = false;
  bool operator==(const ConsentSettings& o) const {
    return opt_in == o.opt_in &&
           crash_reports_opt_in == o.crash_reports_opt_in &&
           share_anonymous_id == o.share_anonymous_id;
  }
};

struct CategoryRule {
  EventCategory category = EventCategory::Session;
  bool enabled = false;
  // Enabled: (0, 1]. Disabled: exactly 0, so a parked
  // category cannot quietly keep sampling.
  float sample_rate = 0.0f;
  int retention_days = 90;
  bool operator==(const CategoryRule& o) const {
    return category == o.category && enabled == o.enabled &&
           sample_rate == o.sample_rate &&
           retention_days == o.retention_days;
  }
};

// An authored event schema: which property keys an
// event may carry. Keys are sorted and unique, and
// sensitive keys are refused before they can be
// stored here at all.
struct EventSchema {
  std::string event_id;
  EventCategory category = EventCategory::Gameplay;
  std::vector<std::string> property_keys;
  bool operator==(const EventSchema& o) const {
    return event_id == o.event_id && category == o.category &&
           property_keys == o.property_keys;
  }
};

// What a crash report may contain. Screenshots are
// never allowed in this layer: they can carry
// anything on screen, so asking for one is refused
// by name rather than silently dropped.
struct CrashReportSpec {
  bool enabled = true;
  bool include_stack_trace = true;
  bool include_breadcrumbs = true;
  bool include_system_info = true;
  bool include_screenshots = false;
  int max_breadcrumbs = 50;
  int max_stack_frames = 128;
  bool operator==(const CrashReportSpec& o) const {
    return enabled == o.enabled &&
           include_stack_trace == o.include_stack_trace &&
           include_breadcrumbs == o.include_breadcrumbs &&
           include_system_info == o.include_system_info &&
           include_screenshots == o.include_screenshots &&
           max_breadcrumbs == o.max_breadcrumbs &&
           max_stack_frames == o.max_stack_frames;
  }
};

// A crash report as authored data, checked against
// the panel before anything could be captured.
struct CrashReportDraft {
  std::string crash_id;
  std::string build_version;
  std::string exception_kind;
  int stack_frames = 0;
  int breadcrumb_count = 0;
  bool has_screenshot = false;
  std::vector<std::string> property_keys;
  bool operator==(const CrashReportDraft& o) const {
    return crash_id == o.crash_id &&
           build_version == o.build_version &&
           exception_kind == o.exception_kind &&
           stack_frames == o.stack_frames &&
           breadcrumb_count == o.breadcrumb_count &&
           has_screenshot == o.has_screenshot &&
           property_keys == o.property_keys;
  }
};

struct QueueSettings {
  int max_events = 1000;
  int max_event_bytes = 4096;
  int flush_interval_sec = 60;
  bool operator==(const QueueSettings& o) const {
    return max_events == o.max_events &&
           max_event_bytes == o.max_event_bytes &&
           flush_interval_sec == o.flush_interval_sec;
  }
};

struct TelemetryPanel {
  ConsentSettings consent;
  // Sorted by category enum order, at most one rule
  // per category.
  std::vector<CategoryRule> categories;
  // Sorted by event_id.
  std::vector<EventSchema> events;
  CrashReportSpec crash;
  QueueSettings queue;
  // Plain caliber: authoring data only. This layer
  // never collects and never uploads.
  bool collected = false;
  bool uploaded = false;
  const CategoryRule* find_category(EventCategory category) const {
    for (const CategoryRule& rule : categories)
      if (rule.category == category) return &rule;
    return nullptr;
  }
  const EventSchema* find_event(const std::string& event_id) const {
    for (const EventSchema& event : events)
      if (event.event_id == event_id) return &event;
    return nullptr;
  }
  bool operator==(const TelemetryPanel& o) const {
    return consent == o.consent && categories == o.categories &&
           events == o.events && crash == o.crash &&
           queue == o.queue && collected == o.collected &&
           uploaded == o.uploaded;
  }
};

inline TelemetryPanel default_panel() {
  TelemetryPanel panel;
  const auto rule = [&panel](EventCategory category, bool enabled,
                             float sample_rate, int retention) {
    CategoryRule entry;
    entry.category = category;
    entry.enabled = enabled;
    entry.sample_rate = sample_rate;
    entry.retention_days = retention;
    panel.categories.push_back(entry);
  };
  rule(EventCategory::Session, true, 0.1f, 90);
  rule(EventCategory::Gameplay, true, 0.05f, 90);
  rule(EventCategory::Performance, true, 0.01f, 30);
  rule(EventCategory::Editor, false, 0.0f, 30);
  rule(EventCategory::Error, true, 1.0f, 180);
  rule(EventCategory::Crash, true, 1.0f, 180);
  EventSchema finished;
  finished.event_id = "level_finished";
  finished.category = EventCategory::Gameplay;
  finished.property_keys = {"duration_sec", "level_id", "won"};
  panel.events.push_back(finished);
  EventSchema started;
  started.event_id = "session_started";
  started.category = EventCategory::Session;
  started.property_keys = {"build_channel", "platform_kind"};
  panel.events.push_back(started);
  return panel;
}

namespace detail {
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  if (id[0] < 'a' || id[0] > 'z') return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return true;
}
inline std::string lowered(const std::string& text) {
  std::string out = text;
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return out;
}
}  // namespace detail

// Returns the sensitive kind a key carries, or ""
// when the key is clean. Matching is per underscore
// segment (plus a few whole-word substrings), so
// "keyboard_layout" stays clean while "api_key",
// "user_password_hash" and "auth_token" are refused.
// Callers must name only the returned kind, never
// echo the submitted key back.
inline std::string sensitive_key_kind(const std::string& key) {
  const std::string low = detail::lowered(key);
  static const char* const kSegments[] = {
      "password", "passwd", "pwd",    "token",  "secret",
      "key",      "auth",   "cookie", "session", "private",
      "credential", "credentials", "ssn", "pin"};
  std::size_t start = 0;
  while (start <= low.size()) {
    const std::size_t end = low.find('_', start);
    const std::string segment =
        low.substr(start, end == std::string::npos
                              ? std::string::npos
                              : end - start);
    for (const char* bad : kSegments)
      if (segment == bad) return bad;
    if (end == std::string::npos) break;
    start = end + 1;
  }
  static const char* const kSubstrings[] = {
      "password", "passwd", "secret", "token",
      "credential", "apikey", "privatekey"};
  for (const char* bad : kSubstrings)
    if (low.find(bad) != std::string::npos) return bad;
  return "";
}
inline bool is_sensitive_key(const std::string& key) {
  return !sensitive_key_kind(key).empty();
}

inline std::string validate_property_keys(
    const std::string& where,
    const std::vector<std::string>& keys) {
  if (keys.size() > kMaxPropertyKeys)
    return "TelemetryPropertyKeyCountOverLimit:where=" + where +
           ":count=" + std::to_string(keys.size()) +
           ":max=" + std::to_string(kMaxPropertyKeys);
  for (std::size_t i = 0; i < keys.size(); ++i) {
    if (!detail::valid_id(keys[i]))
      return "TelemetryPropertyKeyInvalid:where=" + where +
             ":index=" + std::to_string(i);
    const std::string kind = sensitive_key_kind(keys[i]);
    if (!kind.empty())
      return "TelemetrySensitiveKeyRefused:where=" + where +
             ":sensitive_kind=" + kind +
             ":stored=false:echoed=false";
    if (i > 0 && keys[i - 1] >= keys[i])
      return "TelemetryPropertyKeysNotSortedUnique:where=" + where +
             ":index=" + std::to_string(i);
  }
  return "";
}

inline std::string validate_consent(
    const ConsentSettings& consent) {
  if (consent.crash_reports_opt_in && !consent.opt_in)
    return "TelemetryCrashOptInWithoutOptIn:opt_in=false"
           ":crash_reports_opt_in=true";
  if (consent.share_anonymous_id && !consent.opt_in)
    return "TelemetryAnonymousIdWithoutOptIn:opt_in=false"
           ":share_anonymous_id=true";
  return "";
}

inline std::string validate_category_rule(
    const CategoryRule& rule) {
  const std::string where =
      std::string("category:") + event_category_name(rule.category);
  if (!std::isfinite(rule.sample_rate) ||
      rule.sample_rate < 0.0f || rule.sample_rate > 1.0f)
    return "TelemetrySampleRateOutOfRange:" + where +
           ":sample_rate=" + detail::fmt(rule.sample_rate) +
           ":range=0..1";
  if (rule.enabled && rule.sample_rate == 0.0f)
    return "TelemetryEnabledCategoryZeroSample:" + where +
           ":sample_rate=0";
  if (!rule.enabled && rule.sample_rate != 0.0f)
    return "TelemetryDisabledCategorySamples:" + where +
           ":sample_rate=" + detail::fmt(rule.sample_rate);
  // Crashes are rare and load-bearing: if the crash
  // category is on at all it samples everything, so
  // a crash is never silently thinned away.
  if (rule.category == EventCategory::Crash && rule.enabled &&
      rule.sample_rate != 1.0f)
    return "TelemetryCrashSampleRateNotFull:" + where +
           ":sample_rate=" + detail::fmt(rule.sample_rate) +
           ":expected=1";
  if (rule.retention_days < kMinRetentionDays ||
      rule.retention_days > kMaxRetentionDays)
    return "TelemetryRetentionOutOfRange:" + where +
           ":retention_days=" +
           std::to_string(rule.retention_days) + ":range=" +
           std::to_string(kMinRetentionDays) + ".." +
           std::to_string(kMaxRetentionDays);
  return "";
}

inline std::string validate_crash_spec(
    const CrashReportSpec& crash) {
  if (crash.include_screenshots)
    return "TelemetryCrashScreenshotsRefused"
           ":include_screenshots=true:stored=false";
  if (crash.max_breadcrumbs < 0 ||
      crash.max_breadcrumbs > kMaxBreadcrumbs)
    return "TelemetryFieldOutOfRange:crash:max_breadcrumbs=" +
           std::to_string(crash.max_breadcrumbs) + ":range=0.." +
           std::to_string(kMaxBreadcrumbs);
  if (crash.max_stack_frames < 1 ||
      crash.max_stack_frames > kMaxStackFrames)
    return "TelemetryFieldOutOfRange:crash:max_stack_frames=" +
           std::to_string(crash.max_stack_frames) + ":range=1.." +
           std::to_string(kMaxStackFrames);
  if (!crash.enabled &&
      (crash.include_stack_trace || crash.include_breadcrumbs ||
       crash.include_system_info))
    return "TelemetryCrashFieldsWhileDisabled:enabled=false";
  if (crash.enabled && !crash.include_stack_trace)
    return "TelemetryCrashWithoutStackTrace:enabled=true"
           ":include_stack_trace=false";
  if (!crash.include_breadcrumbs && crash.max_breadcrumbs != 0)
    return "TelemetryBreadcrumbsBudgetWithoutBreadcrumbs"
           ":include_breadcrumbs=false:max_breadcrumbs=" +
           std::to_string(crash.max_breadcrumbs);
  return "";
}

inline std::string validate_queue(const QueueSettings& queue) {
  if (queue.max_events < 1 || queue.max_events > 100000)
    return "TelemetryFieldOutOfRange:queue:max_events=" +
           std::to_string(queue.max_events) + ":range=1..100000";
  if (queue.max_event_bytes < 256 ||
      queue.max_event_bytes > 65536)
    return "TelemetryFieldOutOfRange:queue:max_event_bytes=" +
           std::to_string(queue.max_event_bytes) +
           ":range=256..65536";
  if (queue.flush_interval_sec < 5 ||
      queue.flush_interval_sec > 3600)
    return "TelemetryFieldOutOfRange:queue:flush_interval_sec=" +
           std::to_string(queue.flush_interval_sec) +
           ":range=5..3600";
  return "";
}

inline std::string validate_panel(const TelemetryPanel& panel) {
  if (panel.collected)
    return "TelemetryCollectedInDataLayer:collected=true"
           ":expected=false";
  if (panel.uploaded)
    return "TelemetryUploadedInDataLayer:uploaded=true"
           ":expected=false";
  std::string err = validate_consent(panel.consent);
  if (!err.empty()) return err;
  if (panel.categories.empty())
    return "TelemetryNoCategories:count=0";
  for (std::size_t i = 0; i < panel.categories.size(); ++i) {
    err = validate_category_rule(panel.categories[i]);
    if (!err.empty()) return err;
    if (i > 0 && static_cast<int>(panel.categories[i - 1].category) >=
                     static_cast<int>(panel.categories[i].category))
      return "TelemetryCategoriesNotSortedUnique:category=" +
             std::string(event_category_name(
                 panel.categories[i].category));
  }
  err = validate_crash_spec(panel.crash);
  if (!err.empty()) return err;
  const CategoryRule* crash_rule =
      panel.find_category(EventCategory::Crash);
  if (panel.crash.enabled &&
      (crash_rule == nullptr || !crash_rule->enabled))
    return "TelemetryCrashSpecWithoutCrashCategory"
           ":crash.enabled=true:category=crash";
  if (panel.consent.crash_reports_opt_in && !panel.crash.enabled)
    return "TelemetryCrashOptInWithoutCrashSpec"
           ":crash_reports_opt_in=true:crash.enabled=false";
  err = validate_queue(panel.queue);
  if (!err.empty()) return err;
  if (panel.events.size() > kMaxEvents)
    return "TelemetryEventCountOverLimit:count=" +
           std::to_string(panel.events.size()) +
           ":max=" + std::to_string(kMaxEvents);
  for (std::size_t i = 0; i < panel.events.size(); ++i) {
    const EventSchema& event = panel.events[i];
    if (!detail::valid_id(event.event_id))
      return "TelemetryEventIdInvalid:index=" + std::to_string(i);
    if (i > 0 && panel.events[i - 1].event_id >= event.event_id)
      return "TelemetryEventsNotSortedUnique:event_id=" +
             event.event_id;
    const CategoryRule* rule = panel.find_category(event.category);
    if (rule == nullptr)
      return "TelemetryEventCategoryMissing:event_id=" +
             event.event_id + ":category=" +
             event_category_name(event.category);
    if (!rule->enabled)
      return "TelemetryEventCategoryDisabled:event_id=" +
             event.event_id + ":category=" +
             event_category_name(event.category);
    err = validate_property_keys("event:" + event.event_id,
                                 event.property_keys);
    if (!err.empty()) return err;
  }
  return "";
}

// A crash draft is checked, never captured: consent
// gates first, then the spec budgets, then the same
// sensitive-key refusal as event schemas.
inline std::string validate_crash_report(
    const TelemetryPanel& panel, const CrashReportDraft& draft) {
  std::string err = validate_panel(panel);
  if (!err.empty()) return err;
  if (!panel.consent.opt_in || !panel.consent.crash_reports_opt_in)
    return "TelemetryCrashReportWithoutOptIn:opt_in=" +
           std::string(panel.consent.opt_in ? "true" : "false") +
           ":crash_reports_opt_in=" +
           std::string(panel.consent.crash_reports_opt_in ? "true"
                                                           : "false") +
           ":collected=false:uploaded=false";
  if (!detail::valid_id(draft.crash_id))
    return "TelemetryCrashIdInvalid";
  if (draft.build_version.empty() ||
      draft.build_version.size() > kMaxIdLength)
    return "TelemetryCrashBuildVersionInvalid:crash_id=" +
           draft.crash_id;
  if (!detail::valid_id(draft.exception_kind))
    return "TelemetryCrashExceptionKindInvalid:crash_id=" +
           draft.crash_id;
  if (draft.has_screenshot)
    return "TelemetryCrashScreenshotRefused:crash_id=" +
           draft.crash_id + ":stored=false";
  if (draft.stack_frames < 0 ||
      draft.stack_frames > panel.crash.max_stack_frames)
    return "TelemetryCrashStackFramesOverSpec:crash_id=" +
           draft.crash_id +
           ":stack_frames=" + std::to_string(draft.stack_frames) +
           ":max=" + std::to_string(panel.crash.max_stack_frames);
  if (draft.breadcrumb_count < 0 ||
      draft.breadcrumb_count > panel.crash.max_breadcrumbs)
    return "TelemetryCrashBreadcrumbsOverSpec:crash_id=" +
           draft.crash_id + ":breadcrumb_count=" +
           std::to_string(draft.breadcrumb_count) +
           ":max=" + std::to_string(panel.crash.max_breadcrumbs);
  return validate_property_keys("crash:" + draft.crash_id,
                                draft.property_keys);
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_consent(TelemetryPanel* panel,
                               const ConsentSettings& consent) {
  TelemetryPanel next = *panel;
  next.consent = consent;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_category(TelemetryPanel* panel,
                                const CategoryRule& rule) {
  TelemetryPanel next = *panel;
  bool replaced = false;
  for (CategoryRule& entry : next.categories)
    if (entry.category == rule.category) {
      entry = rule;
      replaced = true;
    }
  if (!replaced) {
    std::size_t at = 0;
    while (at < next.categories.size() &&
           static_cast<int>(next.categories[at].category) <
               static_cast<int>(rule.category))
      ++at;
    next.categories.insert(next.categories.begin() +
                               static_cast<std::ptrdiff_t>(at),
                           rule);
  }
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_event(TelemetryPanel* panel,
                             const EventSchema& event) {
  if (panel->find_event(event.event_id) != nullptr)
    return "TelemetryEventIdDuplicate:event_id=" + event.event_id;
  TelemetryPanel next = *panel;
  std::size_t at = 0;
  while (at < next.events.size() &&
         next.events[at].event_id < event.event_id)
    ++at;
  next.events.insert(next.events.begin() +
                         static_cast<std::ptrdiff_t>(at),
                     event);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_event(TelemetryPanel* panel,
                                const std::string& event_id) {
  if (panel->find_event(event_id) == nullptr)
    return "TelemetryEventNotFound:event_id=" + event_id;
  TelemetryPanel next = *panel;
  std::vector<EventSchema> kept;
  for (const EventSchema& event : next.events)
    if (event.event_id != event_id) kept.push_back(event);
  next.events = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_crash_spec(TelemetryPanel* panel,
                                  const CrashReportSpec& crash) {
  TelemetryPanel next = *panel;
  next.crash = crash;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_queue(TelemetryPanel* panel,
                             const QueueSettings& queue) {
  TelemetryPanel next = *panel;
  next.queue = queue;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct TelemetryReport {
  std::string error;
  bool opt_in = false;
  std::size_t category_count = 0;
  std::size_t enabled_category_count = 0;
  // Enabled categories only count as effective once
  // the user has actually opted in.
  std::size_t effective_category_count = 0;
  std::size_t event_count = 0;
  int max_retention_days = 0;
  bool crash_enabled = false;
  // Report only: nothing is collected or uploaded.
  bool collected = false;
  bool uploaded = false;
  bool ok() const { return error.empty(); }
};

inline TelemetryReport report_telemetry(
    const TelemetryPanel& panel) {
  TelemetryReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.opt_in = panel.consent.opt_in;
  report.category_count = panel.categories.size();
  for (const CategoryRule& rule : panel.categories) {
    if (rule.enabled) ++report.enabled_category_count;
    if (rule.retention_days > report.max_retention_days)
      report.max_retention_days = rule.retention_days;
  }
  report.effective_category_count =
      panel.consent.opt_in ? report.enabled_category_count : 0;
  report.event_count = panel.events.size();
  report.crash_enabled = panel.crash.enabled;
  return report;
}

// Recording, capturing and uploading are outside the
// data layer and are refused by name, opted in or
// not: consent here only authors the policy.
inline std::string record_event(const TelemetryPanel& panel,
                                const std::string& event_id) {
  return "TelemetryCollectionRefused:event_id=" + event_id +
         ":opt_in=" +
         std::string(panel.consent.opt_in ? "true" : "false") +
         ":collected=false:uploaded=false"
         ":real_collection=NOT_VERIFIED";
}
inline std::string capture_crash(const TelemetryPanel& panel,
                                 const CrashReportDraft& draft) {
  const std::string err = validate_crash_report(panel, draft);
  if (!err.empty()) return err;
  return "TelemetryCrashCaptureRefused:crash_id=" + draft.crash_id +
         ":collected=false:uploaded=false"
         ":real_collection=NOT_VERIFIED";
}
inline std::string upload_reports(const TelemetryPanel& panel) {
  return "TelemetryUploadRefused:opt_in=" +
         std::string(panel.consent.opt_in ? "true" : "false") +
         ":collected=false:uploaded=false"
         ":real_upload=NOT_VERIFIED";
}

inline std::string describe_panel(const TelemetryPanel& panel) {
  const TelemetryReport report = report_telemetry(panel);
  return "TelemetryPanel opt_in=" +
         std::string(panel.consent.opt_in ? "true" : "false") +
         " crash_opt_in=" +
         std::string(panel.consent.crash_reports_opt_in ? "true"
                                                         : "false") +
         " categories=" + std::to_string(report.category_count) +
         " enabled=" +
         std::to_string(report.enabled_category_count) +
         " effective=" +
         std::to_string(report.effective_category_count) +
         " events=" + std::to_string(report.event_count) +
         " max_retention_days=" +
         std::to_string(report.max_retention_days) +
         " collected=false uploaded=false"
         " real_window=NOT_VERIFIED"
         " real_collection=NOT_VERIFIED"
         " real_upload=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, floats with
// %.9g so a float round-trips exactly. Same panel
// always serializes to the same bytes; deserialize
// is strict about structure and transactional on
// the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value, std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline std::vector<std::string> split_csv(const std::string& text) {
  std::vector<std::string> parts;
  if (text == "~") return parts;
  std::size_t start = 0;
  while (start <= text.size()) {
    const std::size_t end = text.find(',', start);
    if (end == std::string::npos) {
      parts.push_back(text.substr(start));
      break;
    }
    parts.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}
inline std::string join_csv(const std::vector<std::string>& parts) {
  if (parts.empty()) return "~";
  std::string out;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    if (i > 0) out += ",";
    out += escape(parts[i]);
  }
  return out;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool category_from(const std::string& name,
                          EventCategory* out) {
  if (name == "session") *out = EventCategory::Session;
  else if (name == "gameplay") *out = EventCategory::Gameplay;
  else if (name == "performance")
    *out = EventCategory::Performance;
  else if (name == "editor") *out = EventCategory::Editor;
  else if (name == "error") *out = EventCategory::Error;
  else if (name == "crash") *out = EventCategory::Crash;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool collected = false;
  bool uploaded = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const TelemetryPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "telemetry71-panel v1\n";
  out += "collected=false\n";
  out += "uploaded=false\n";
  out += "consent opt_in=" +
         std::string(detail::bool_text(panel.consent.opt_in)) +
         " crash_reports_opt_in=" +
         std::string(
             detail::bool_text(panel.consent.crash_reports_opt_in)) +
         " share_anonymous_id=" +
         std::string(
             detail::bool_text(panel.consent.share_anonymous_id)) +
         "\n";
  out += "categories count=" +
         std::to_string(panel.categories.size()) + "\n";
  for (const CategoryRule& rule : panel.categories)
    out += "category name=" +
           std::string(event_category_name(rule.category)) +
           " enabled=" + detail::bool_text(rule.enabled) +
           " sample_rate=" + detail::fmt_f32(rule.sample_rate) +
           " retention_days=" + std::to_string(rule.retention_days) +
           "\n";
  out += "events count=" + std::to_string(panel.events.size()) +
         "\n";
  for (const EventSchema& event : panel.events)
    out += "event event_id=" + detail::escape(event.event_id) +
           " category=" + event_category_name(event.category) +
           " property_keys=" + detail::join_csv(event.property_keys) +
           "\n";
  out += "crash enabled=" +
         std::string(detail::bool_text(panel.crash.enabled)) +
         " include_stack_trace=" +
         detail::bool_text(panel.crash.include_stack_trace) +
         " include_breadcrumbs=" +
         detail::bool_text(panel.crash.include_breadcrumbs) +
         " include_system_info=" +
         detail::bool_text(panel.crash.include_system_info) +
         " include_screenshots=" +
         detail::bool_text(panel.crash.include_screenshots) +
         " max_breadcrumbs=" +
         std::to_string(panel.crash.max_breadcrumbs) +
         " max_stack_frames=" +
         std::to_string(panel.crash.max_stack_frames) + "\n";
  out += "queue max_events=" + std::to_string(panel.queue.max_events) +
         " max_event_bytes=" +
         std::to_string(panel.queue.max_event_bytes) +
         " flush_interval_sec=" +
         std::to_string(panel.queue.flush_interval_sec) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     TelemetryPanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("TelemetryDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag, std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 3 || lines[0] != "telemetry71-panel v1")
    return "TelemetryDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "collected=false")
    return "TelemetryDeserializeInvalid:line=2:reason="
           "collected_not_false";
  if (lines[2] != "uploaded=false")
    return "TelemetryDeserializeInvalid:line=3:reason="
           "uploaded_not_false";
  cursor = 3;
  TelemetryPanel next;
  next.categories.clear();
  next.events.clear();
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  std::uint64_t u64 = 0;
  const auto float_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             float* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_f32(value, out);
  };
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) || i64 < -2147483648ll ||
        i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  const auto count_field = [&fields, &value, &u64](
                               const char* key, std::size_t* out) {
    if (!detail::field_value(fields, 1, key, &value) ||
        !detail::parse_u64(value, &u64) || u64 > 100000)
      return false;
    *out = static_cast<std::size_t>(u64);
    return true;
  };
  if (!next_fields("consent", 3, &fields) ||
      !bool_field(1, "opt_in", &next.consent.opt_in) ||
      !bool_field(2, "crash_reports_opt_in",
                  &next.consent.crash_reports_opt_in) ||
      !bool_field(3, "share_anonymous_id",
                  &next.consent.share_anonymous_id))
    return fail("consent_line");
  std::size_t category_count = 0;
  if (!next_fields("categories", 1, &fields) ||
      !count_field("count", &category_count))
    return fail("categories_line");
  for (std::size_t i = 0; i < category_count; ++i) {
    CategoryRule rule;
    if (!next_fields("category", 4, &fields) ||
        !detail::field_value(fields, 1, "name", &value) ||
        !detail::category_from(value, &rule.category) ||
        !bool_field(2, "enabled", &rule.enabled) ||
        !float_field(3, "sample_rate", &rule.sample_rate) ||
        !int_field(4, "retention_days", &rule.retention_days))
      return fail("category_line");
    next.categories.push_back(rule);
  }
  std::size_t event_count = 0;
  if (!next_fields("events", 1, &fields) ||
      !count_field("count", &event_count))
    return fail("events_line");
  for (std::size_t i = 0; i < event_count; ++i) {
    EventSchema event;
    std::string keys_text;
    if (!next_fields("event", 3, &fields) ||
        !detail::field_value(fields, 1, "event_id", &value) ||
        !detail::unescape(value, &event.event_id) ||
        !detail::field_value(fields, 2, "category", &value) ||
        !detail::category_from(value, &event.category) ||
        !detail::field_value(fields, 3, "property_keys",
                             &keys_text))
      return fail("event_line");
    for (const std::string& part : detail::split_csv(keys_text)) {
      std::string key;
      if (!detail::unescape(part, &key)) return fail("event_line");
      event.property_keys.push_back(key);
    }
    next.events.push_back(event);
  }
  if (!next_fields("crash", 7, &fields) ||
      !bool_field(1, "enabled", &next.crash.enabled) ||
      !bool_field(2, "include_stack_trace",
                  &next.crash.include_stack_trace) ||
      !bool_field(3, "include_breadcrumbs",
                  &next.crash.include_breadcrumbs) ||
      !bool_field(4, "include_system_info",
                  &next.crash.include_system_info) ||
      !bool_field(5, "include_screenshots",
                  &next.crash.include_screenshots) ||
      !int_field(6, "max_breadcrumbs", &next.crash.max_breadcrumbs) ||
      !int_field(7, "max_stack_frames",
                 &next.crash.max_stack_frames))
    return fail("crash_line");
  if (!next_fields("queue", 3, &fields) ||
      !int_field(1, "max_events", &next.queue.max_events) ||
      !int_field(2, "max_event_bytes", &next.queue.max_event_bytes) ||
      !int_field(3, "flush_interval_sec",
                 &next.queue.flush_interval_sec))
    return fail("queue_line");
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::telemetry71
