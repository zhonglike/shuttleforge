#pragma once

// Shuttleforge editor step 22 (seventy-second cut,
// 2026-12-26): ADNL character panel, data layer.
// Perception / action / memory entries (label,
// timestamp, category, confidence) are authored as
// visualisation data with category filtering, a
// time window and hard entry caps. Entry content
// itself is never stored here: a label and a byte
// count are all the panel may carry.
//
// Red lines, enforced by name: checkpoints and
// memory never go public. Exporting either to a
// public or research scope is always refused by
// name, memory entries may only ever be visible to
// the private agent scope, and personalised
// training on the individual is always refused.
// Provenance separates Mock data from a real brain
// and cannot be relabelled after the fact, so mock
// entries can never masquerade as a real brain.
//
// Caliber, in plain fields: connected=false
// everywhere. Nothing here connects to a real
// brain, reads a checkpoint or trains anything;
// connect_to_brain, export_data and
// request_personalized_training are refused by
// name. Header-only; real-window panel rendering
// and any real-brain connection NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::adnl72 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealBrainConnectionVerified = false;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxEntries = 512;
inline constexpr std::size_t kMaxEntriesPerCategory = 256;
inline constexpr std::int64_t kMaxTimestampMs = 4102444800000ll;
inline constexpr std::int64_t kMaxPayloadBytes = 1073741824ll;

// Where the entries claim to come from. Mock is
// authored stand-in data; RealBrain would be a
// native individual; ImportedOrgan is an imported
// base model acting as an organ, never the brain
// itself. The three are never interchangeable.
enum class Provenance { Mock, RealBrain, ImportedOrgan };

inline const char* provenance_name(Provenance provenance) {
  switch (provenance) {
    case Provenance::Mock: return "mock";
    case Provenance::RealBrain: return "real_brain";
    case Provenance::ImportedOrgan: return "imported_organ";
  }
  return "unknown";
}

enum class EntryCategory { Perception, Action, Memory };

inline const char* entry_category_name(EntryCategory category) {
  switch (category) {
    case EntryCategory::Perception: return "perception";
    case EntryCategory::Action: return "action";
    case EntryCategory::Memory: return "memory";
  }
  return "unknown";
}

// Who may look at an entry. Memory is pinned to
// PrivateAgent by validation; the wider scopes
// exist so a refusal can name exactly what was
// asked for.
enum class ViewerScope {
  PrivateAgent,
  LocalOperator,
  Research,
  Public
};

inline const char* viewer_scope_name(ViewerScope scope) {
  switch (scope) {
    case ViewerScope::PrivateAgent: return "private_agent";
    case ViewerScope::LocalOperator: return "local_operator";
    case ViewerScope::Research: return "research";
    case ViewerScope::Public: return "public";
  }
  return "unknown";
}

inline bool scope_is_public_or_research(ViewerScope scope) {
  return scope == ViewerScope::Research ||
         scope == ViewerScope::Public;
}

// What an export request asks to carry out. The
// checkpoint and memory kinds are the red-line
// payloads; summaries are aggregate counts only.
enum class ExportPayload {
  PerceptionSummary,
  ActionSummary,
  Memory,
  Checkpoint
};

inline const char* export_payload_name(ExportPayload payload) {
  switch (payload) {
    case ExportPayload::PerceptionSummary:
      return "perception_summary";
    case ExportPayload::ActionSummary: return "action_summary";
    case ExportPayload::Memory: return "memory";
    case ExportPayload::Checkpoint: return "checkpoint";
  }
  return "unknown";
}

inline bool payload_is_red_line(ExportPayload payload) {
  return payload == ExportPayload::Memory ||
         payload == ExportPayload::Checkpoint;
}

// One visualisation entry. label is an id-shaped
// tag, never free content; payload_bytes records
// how large the underlying item is without holding
// any of it. content_included must stay false.
struct PanelEntry {
  std::string entry_id;
  EntryCategory category = EntryCategory::Perception;
  std::int64_t timestamp_ms = 0;
  std::string label;
  float confidence = 0.5f;
  std::int64_t payload_bytes = 0;
  ViewerScope visibility = ViewerScope::PrivateAgent;
  Provenance provenance = Provenance::Mock;
  bool content_included = false;
  bool operator==(const PanelEntry& o) const {
    return entry_id == o.entry_id && category == o.category &&
           timestamp_ms == o.timestamp_ms && label == o.label &&
           confidence == o.confidence &&
           payload_bytes == o.payload_bytes &&
           visibility == o.visibility &&
           provenance == o.provenance &&
           content_included == o.content_included;
  }
};

// Category filter plus time window and a visible
// cap. until_ms is only read when has_until is
// set, so an open-ended window cannot be confused
// with a window ending at zero.
struct EntryFilter {
  bool show_perception = true;
  bool show_action = true;
  bool show_memory = true;
  std::int64_t since_ms = 0;
  bool has_until = false;
  std::int64_t until_ms = 0;
  std::size_t max_visible = 128;
  bool operator==(const EntryFilter& o) const {
    return show_perception == o.show_perception &&
           show_action == o.show_action &&
           show_memory == o.show_memory &&
           since_ms == o.since_ms && has_until == o.has_until &&
           until_ms == o.until_ms && max_visible == o.max_visible;
  }
};

struct AdnlPanel {
  std::string agent_id = "agent_main";
  Provenance provenance = Provenance::Mock;
  // Sorted by (timestamp_ms, entry_id).
  std::vector<PanelEntry> entries;
  EntryFilter filter;
  std::size_t max_entries_per_category = 256;
  // Plain caliber and red lines, as fields: this
  // layer never connects, and checkpoint / memory
  // are never public and never training material.
  bool connected = false;
  bool checkpoint_public = false;
  bool memory_public = false;
  bool personalized_training = false;
  const PanelEntry* find_entry(const std::string& entry_id) const {
    for (const PanelEntry& entry : entries)
      if (entry.entry_id == entry_id) return &entry;
    return nullptr;
  }
  std::size_t count_category(EntryCategory category) const {
    std::size_t count = 0;
    for (const PanelEntry& entry : entries)
      if (entry.category == category) ++count;
    return count;
  }
  bool operator==(const AdnlPanel& o) const {
    return agent_id == o.agent_id && provenance == o.provenance &&
           entries == o.entries && filter == o.filter &&
           max_entries_per_category ==
               o.max_entries_per_category &&
           connected == o.connected &&
           checkpoint_public == o.checkpoint_public &&
           memory_public == o.memory_public &&
           personalized_training == o.personalized_training;
  }
};

inline AdnlPanel default_panel() {
  AdnlPanel panel;
  const auto entry = [&panel](const char* id,
                              EntryCategory category,
                              std::int64_t at, const char* label,
                              float confidence,
                              std::int64_t bytes) {
    PanelEntry item;
    item.entry_id = id;
    item.category = category;
    item.timestamp_ms = at;
    item.label = label;
    item.confidence = confidence;
    item.payload_bytes = bytes;
    item.visibility = ViewerScope::PrivateAgent;
    item.provenance = Provenance::Mock;
    panel.entries.push_back(item);
  };
  entry("e001", EntryCategory::Perception, 1000,
        "room_light_change", 0.9f, 128);
  entry("e002", EntryCategory::Action, 2000, "look_toward_door",
        0.75f, 64);
  entry("e003", EntryCategory::Memory, 3000,
        "episode_consolidated", 0.6f, 4096);
  entry("e004", EntryCategory::Perception, 4000,
        "voice_heard_nearby", 0.8f, 256);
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
inline bool entry_before(const PanelEntry& a, const PanelEntry& b) {
  if (a.timestamp_ms != b.timestamp_ms)
    return a.timestamp_ms < b.timestamp_ms;
  return a.entry_id < b.entry_id;
}
}  // namespace detail

inline std::string validate_filter(const EntryFilter& filter) {
  if (!filter.show_perception && !filter.show_action &&
      !filter.show_memory)
    return "AdnlFilterShowsNothing:show_perception=false"
           ":show_action=false:show_memory=false";
  if (filter.since_ms < 0 || filter.since_ms > kMaxTimestampMs)
    return "AdnlFilterSinceOutOfRange:since_ms=" +
           std::to_string(filter.since_ms) + ":range=0.." +
           std::to_string(kMaxTimestampMs);
  if (filter.has_until &&
      (filter.until_ms < filter.since_ms ||
       filter.until_ms > kMaxTimestampMs))
    return "AdnlFilterWindowInverted:since_ms=" +
           std::to_string(filter.since_ms) +
           ":until_ms=" + std::to_string(filter.until_ms);
  if (!filter.has_until && filter.until_ms != 0)
    return "AdnlFilterUntilWithoutWindow:until_ms=" +
           std::to_string(filter.until_ms) + ":expected=0";
  if (filter.max_visible < 1 || filter.max_visible > kMaxEntries)
    return "AdnlFilterMaxVisibleOutOfRange:max_visible=" +
           std::to_string(filter.max_visible) + ":range=1.." +
           std::to_string(kMaxEntries);
  return "";
}

inline std::string validate_entry(const AdnlPanel& panel,
                                  const PanelEntry& entry) {
  if (!detail::valid_id(entry.entry_id))
    return "AdnlEntryIdInvalid";
  const std::string where = "entry_id=" + entry.entry_id;
  if (!detail::valid_id(entry.label))
    return "AdnlEntryLabelInvalid:" + where;
  if (entry.timestamp_ms < 0 ||
      entry.timestamp_ms > kMaxTimestampMs)
    return "AdnlEntryTimestampOutOfRange:" + where +
           ":timestamp_ms=" + std::to_string(entry.timestamp_ms) +
           ":range=0.." + std::to_string(kMaxTimestampMs);
  if (!std::isfinite(entry.confidence) ||
      entry.confidence < 0.0f || entry.confidence > 1.0f)
    return "AdnlEntryConfidenceOutOfRange:" + where +
           ":confidence=" + detail::fmt(entry.confidence) +
           ":range=0..1";
  if (entry.payload_bytes < 0 ||
      entry.payload_bytes > kMaxPayloadBytes)
    return "AdnlEntryPayloadBytesOutOfRange:" + where +
           ":payload_bytes=" +
           std::to_string(entry.payload_bytes) + ":range=0.." +
           std::to_string(kMaxPayloadBytes);
  if (entry.content_included)
    return "AdnlEntryContentRefused:" + where +
           ":content_included=true:stored=false";
  // Memory visibility is pinned: no scope wider
  // than the private agent may ever hold it.
  if (entry.category == EntryCategory::Memory &&
      entry.visibility != ViewerScope::PrivateAgent)
    return "AdnlMemoryVisibilityRefused:" + where +
           ":visibility=" + viewer_scope_name(entry.visibility) +
           ":expected=private_agent:stored=false";
  if (scope_is_public_or_research(entry.visibility))
    return "AdnlEntryPublicVisibilityRefused:" + where +
           ":category=" + entry_category_name(entry.category) +
           ":visibility=" + viewer_scope_name(entry.visibility) +
           ":stored=false";
  // An entry may not claim a provenance the panel
  // does not have: mock data stays labelled mock.
  if (entry.provenance != panel.provenance)
    return "AdnlEntryProvenanceMismatch:" + where +
           ":entry_provenance=" +
           provenance_name(entry.provenance) +
           ":panel_provenance=" + provenance_name(panel.provenance);
  return "";
}

inline std::string validate_panel(const AdnlPanel& panel) {
  if (panel.connected)
    return "AdnlConnectedInDataLayer:connected=true"
           ":expected=false";
  if (panel.checkpoint_public)
    return "AdnlCheckpointPublicRefused:checkpoint_public=true"
           ":expected=false";
  if (panel.memory_public)
    return "AdnlMemoryPublicRefused:memory_public=true"
           ":expected=false";
  if (panel.personalized_training)
    return "AdnlPersonalizedTrainingRefused"
           ":personalized_training=true:expected=false";
  if (!detail::valid_id(panel.agent_id))
    return "AdnlAgentIdInvalid";
  if (panel.max_entries_per_category < 1 ||
      panel.max_entries_per_category > kMaxEntriesPerCategory)
    return "AdnlMaxPerCategoryOutOfRange:max_entries_per_category=" +
           std::to_string(panel.max_entries_per_category) +
           ":range=1.." + std::to_string(kMaxEntriesPerCategory);
  std::string err = validate_filter(panel.filter);
  if (!err.empty()) return err;
  if (panel.entries.size() > kMaxEntries)
    return "AdnlEntryCountOverLimit:count=" +
           std::to_string(panel.entries.size()) +
           ":max=" + std::to_string(kMaxEntries);
  for (std::size_t i = 0; i < panel.entries.size(); ++i) {
    err = validate_entry(panel, panel.entries[i]);
    if (!err.empty()) return err;
    if (i > 0 && !detail::entry_before(panel.entries[i - 1],
                                       panel.entries[i]))
      return "AdnlEntriesNotSortedUnique:entry_id=" +
             panel.entries[i].entry_id;
    for (std::size_t j = 0; j < i; ++j)
      if (panel.entries[j].entry_id == panel.entries[i].entry_id)
        return "AdnlEntryIdDuplicate:entry_id=" +
               panel.entries[i].entry_id;
  }
  const EntryCategory categories[] = {EntryCategory::Perception,
                                      EntryCategory::Action,
                                      EntryCategory::Memory};
  for (EntryCategory category : categories) {
    const std::size_t count = panel.count_category(category);
    if (count > panel.max_entries_per_category)
      return "AdnlCategoryCountOverLimit:category=" +
             std::string(entry_category_name(category)) +
             ":count=" + std::to_string(count) +
             ":max=" +
             std::to_string(panel.max_entries_per_category);
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_entry(AdnlPanel* panel,
                             const PanelEntry& entry) {
  if (panel->find_entry(entry.entry_id) != nullptr)
    return "AdnlEntryIdDuplicate:entry_id=" + entry.entry_id;
  AdnlPanel next = *panel;
  std::size_t at = 0;
  while (at < next.entries.size() &&
         detail::entry_before(next.entries[at], entry))
    ++at;
  next.entries.insert(next.entries.begin() +
                          static_cast<std::ptrdiff_t>(at),
                      entry);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_entry(AdnlPanel* panel,
                                const std::string& entry_id) {
  if (panel->find_entry(entry_id) == nullptr)
    return "AdnlEntryNotFound:entry_id=" + entry_id;
  AdnlPanel next = *panel;
  std::vector<PanelEntry> kept;
  for (const PanelEntry& entry : next.entries)
    if (entry.entry_id != entry_id) kept.push_back(entry);
  next.entries = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_filter(AdnlPanel* panel,
                              const EntryFilter& filter) {
  AdnlPanel next = *panel;
  next.filter = filter;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_max_per_category(AdnlPanel* panel,
                                        std::size_t cap) {
  AdnlPanel next = *panel;
  next.max_entries_per_category = cap;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Provenance is authored once. Relabelling mock
// data as a real brain (or the reverse) is refused
// by name; a panel with a different provenance is
// a different panel, authored from scratch.
inline std::string set_provenance(AdnlPanel* panel,
                                  Provenance provenance) {
  if (provenance == panel->provenance) return "";
  return "AdnlProvenanceRelabelRefused:from=" +
         std::string(provenance_name(panel->provenance)) +
         ":to=" + provenance_name(provenance) +
         ":entries=" + std::to_string(panel->entries.size()) +
         ":connected=false";
}

struct QueryResult {
  std::string error;
  std::vector<PanelEntry> entries;
  // Memory entries withheld because the viewer is
  // not the private agent; counted, never shown.
  std::size_t memory_redacted = 0;
  std::size_t matched_before_cap = 0;
  bool connected = false;
  bool ok() const { return error.empty(); }
};

// Filtered view for one viewer scope. Asking a
// public or research viewer to show memory is
// refused by name rather than silently emptied;
// a local operator simply never receives memory
// entries and sees the redacted count instead.
inline QueryResult query_entries(const AdnlPanel& panel,
                                 ViewerScope viewer) {
  QueryResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  if (panel.filter.show_memory &&
      scope_is_public_or_research(viewer)) {
    result.error = "AdnlMemoryQueryRefused:viewer=" +
                   std::string(viewer_scope_name(viewer)) +
                   ":show_memory=true:memory_public=false";
    return result;
  }
  for (const PanelEntry& entry : panel.entries) {
    const bool shown =
        (entry.category == EntryCategory::Perception &&
         panel.filter.show_perception) ||
        (entry.category == EntryCategory::Action &&
         panel.filter.show_action) ||
        (entry.category == EntryCategory::Memory &&
         panel.filter.show_memory);
    if (!shown) continue;
    if (entry.timestamp_ms < panel.filter.since_ms) continue;
    if (panel.filter.has_until &&
        entry.timestamp_ms > panel.filter.until_ms)
      continue;
    if (entry.category == EntryCategory::Memory &&
        viewer != ViewerScope::PrivateAgent) {
      ++result.memory_redacted;
      continue;
    }
    ++result.matched_before_cap;
    if (result.entries.size() < panel.filter.max_visible)
      result.entries.push_back(entry);
  }
  return result;
}

struct AdnlReport {
  std::string error;
  std::string agent_id;
  Provenance provenance = Provenance::Mock;
  std::size_t entry_count = 0;
  std::size_t perception_count = 0;
  std::size_t action_count = 0;
  std::size_t memory_count = 0;
  std::int64_t earliest_ms = 0;
  std::int64_t latest_ms = 0;
  // Report only: nothing is connected or exported.
  bool connected = false;
  bool checkpoint_public = false;
  bool memory_public = false;
  bool ok() const { return error.empty(); }
};

inline AdnlReport report_panel(const AdnlPanel& panel) {
  AdnlReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.agent_id = panel.agent_id;
  report.provenance = panel.provenance;
  report.entry_count = panel.entries.size();
  report.perception_count =
      panel.count_category(EntryCategory::Perception);
  report.action_count = panel.count_category(EntryCategory::Action);
  report.memory_count = panel.count_category(EntryCategory::Memory);
  if (!panel.entries.empty()) {
    report.earliest_ms = panel.entries.front().timestamp_ms;
    report.latest_ms = panel.entries.back().timestamp_ms;
  }
  return report;
}

// Connecting, exporting and personalised training
// are outside the data layer. Checkpoint / memory
// export to public or research scope is refused
// under its own red-line name whatever the panel
// state; every other export is refused as plain
// data-layer caliber, exported=false either way.
inline std::string connect_to_brain(const AdnlPanel& panel) {
  return "AdnlConnectRefused:agent_id=" + panel.agent_id +
         ":provenance=" + provenance_name(panel.provenance) +
         ":connected=false"
         ":real_brain_connection=NOT_VERIFIED";
}
inline std::string export_data(const AdnlPanel& panel,
                               ExportPayload payload,
                               ViewerScope scope) {
  if (payload_is_red_line(payload) &&
      scope_is_public_or_research(scope))
    return "AdnlCheckpointMemoryNeverPublic:payload=" +
           std::string(export_payload_name(payload)) +
           ":scope=" + viewer_scope_name(scope) +
           ":checkpoint_public=false:memory_public=false"
           ":exported=false";
  return "AdnlExportRefused:agent_id=" + panel.agent_id +
         ":payload=" + export_payload_name(payload) +
         ":scope=" + viewer_scope_name(scope) +
         ":connected=false:exported=false";
}
inline std::string request_personalized_training(
    const AdnlPanel& panel) {
  return "AdnlPersonalizedTrainingRefused:agent_id=" +
         panel.agent_id +
         ":provenance=" + provenance_name(panel.provenance) +
         ":personalized_training=false:connected=false"
         ":trained=false";
}

inline std::string describe_panel(const AdnlPanel& panel) {
  const AdnlReport report = report_panel(panel);
  return "AdnlPanel agent_id=" + panel.agent_id +
         " provenance=" + provenance_name(panel.provenance) +
         " entries=" + std::to_string(report.entry_count) +
         " perception=" + std::to_string(report.perception_count) +
         " action=" + std::to_string(report.action_count) +
         " memory=" + std::to_string(report.memory_count) +
         " connected=false checkpoint_public=false"
         " memory_public=false personalized_training=false"
         " real_window=NOT_VERIFIED"
         " real_brain_connection=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, floats with
// %.9g so a float round-trips exactly. Same panel
// always serializes to the same bytes; deserialize
// is strict about structure and transactional on
// the target panel. The red-line caliber lines are
// part of the format: a file claiming connected,
// checkpoint_public, memory_public or
// personalized_training is refused before parsing.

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
inline bool provenance_from(const std::string& name,
                            Provenance* out) {
  if (name == "mock") *out = Provenance::Mock;
  else if (name == "real_brain") *out = Provenance::RealBrain;
  else if (name == "imported_organ")
    *out = Provenance::ImportedOrgan;
  else return false;
  return true;
}
inline bool category_from(const std::string& name,
                          EntryCategory* out) {
  if (name == "perception") *out = EntryCategory::Perception;
  else if (name == "action") *out = EntryCategory::Action;
  else if (name == "memory") *out = EntryCategory::Memory;
  else return false;
  return true;
}
inline bool scope_from(const std::string& name, ViewerScope* out) {
  if (name == "private_agent") *out = ViewerScope::PrivateAgent;
  else if (name == "local_operator")
    *out = ViewerScope::LocalOperator;
  else if (name == "research") *out = ViewerScope::Research;
  else if (name == "public") *out = ViewerScope::Public;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool connected = false;
  bool exported = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const AdnlPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "adnl72-panel v1\n";
  out += "connected=false\n";
  out += "checkpoint_public=false\n";
  out += "memory_public=false\n";
  out += "personalized_training=false\n";
  out += "agent agent_id=" + detail::escape(panel.agent_id) +
         " provenance=" + provenance_name(panel.provenance) +
         " max_entries_per_category=" +
         std::to_string(panel.max_entries_per_category) + "\n";
  out += "filter show_perception=" +
         std::string(detail::bool_text(panel.filter.show_perception)) +
         " show_action=" +
         detail::bool_text(panel.filter.show_action) +
         " show_memory=" +
         detail::bool_text(panel.filter.show_memory) +
         " since_ms=" + std::to_string(panel.filter.since_ms) +
         " has_until=" + detail::bool_text(panel.filter.has_until) +
         " until_ms=" + std::to_string(panel.filter.until_ms) +
         " max_visible=" +
         std::to_string(panel.filter.max_visible) + "\n";
  out += "entries count=" + std::to_string(panel.entries.size()) +
         "\n";
  for (const PanelEntry& entry : panel.entries)
    out += "entry entry_id=" + detail::escape(entry.entry_id) +
           " category=" + entry_category_name(entry.category) +
           " timestamp_ms=" + std::to_string(entry.timestamp_ms) +
           " label=" + detail::escape(entry.label) +
           " confidence=" + detail::fmt_f32(entry.confidence) +
           " payload_bytes=" +
           std::to_string(entry.payload_bytes) +
           " visibility=" + viewer_scope_name(entry.visibility) +
           " provenance=" + provenance_name(entry.provenance) +
           " content_included=" +
           detail::bool_text(entry.content_included) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     AdnlPanel* panel) {
  const std::vector<std::string> lines = detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("AdnlDeserializeInvalid:line=") +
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
  if (lines.size() < 5 || lines[0] != "adnl72-panel v1")
    return "AdnlDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "connected=false")
    return "AdnlDeserializeInvalid:line=2:reason="
           "connected_not_false";
  if (lines[2] != "checkpoint_public=false")
    return "AdnlDeserializeInvalid:line=3:reason="
           "checkpoint_public_not_false";
  if (lines[3] != "memory_public=false")
    return "AdnlDeserializeInvalid:line=4:reason="
           "memory_public_not_false";
  if (lines[4] != "personalized_training=false")
    return "AdnlDeserializeInvalid:line=5:reason="
           "personalized_training_not_false";
  cursor = 5;
  AdnlPanel next;
  next.entries.clear();
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  std::uint64_t u64 = 0;
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto i64_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             std::int64_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64))
      return false;
    *out = i64;
    return true;
  };
  const auto size_field = [&fields, &value, &u64](
                              std::size_t index, const char* key,
                              std::size_t* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_u64(value, &u64) || u64 > 100000)
      return false;
    *out = static_cast<std::size_t>(u64);
    return true;
  };
  if (!next_fields("agent", 3, &fields) ||
      !detail::field_value(fields, 1, "agent_id", &value) ||
      !detail::unescape(value, &next.agent_id) ||
      !detail::field_value(fields, 2, "provenance", &value) ||
      !detail::provenance_from(value, &next.provenance) ||
      !size_field(3, "max_entries_per_category",
                  &next.max_entries_per_category))
    return fail("agent_line");
  if (!next_fields("filter", 7, &fields) ||
      !bool_field(1, "show_perception",
                  &next.filter.show_perception) ||
      !bool_field(2, "show_action", &next.filter.show_action) ||
      !bool_field(3, "show_memory", &next.filter.show_memory) ||
      !i64_field(4, "since_ms", &next.filter.since_ms) ||
      !bool_field(5, "has_until", &next.filter.has_until) ||
      !i64_field(6, "until_ms", &next.filter.until_ms) ||
      !size_field(7, "max_visible", &next.filter.max_visible))
    return fail("filter_line");
  std::size_t entry_count = 0;
  if (!next_fields("entries", 1, &fields) ||
      !size_field(1, "count", &entry_count))
    return fail("entries_line");
  for (std::size_t i = 0; i < entry_count; ++i) {
    PanelEntry entry;
    if (!next_fields("entry", 9, &fields) ||
        !detail::field_value(fields, 1, "entry_id", &value) ||
        !detail::unescape(value, &entry.entry_id) ||
        !detail::field_value(fields, 2, "category", &value) ||
        !detail::category_from(value, &entry.category) ||
        !i64_field(3, "timestamp_ms", &entry.timestamp_ms) ||
        !detail::field_value(fields, 4, "label", &value) ||
        !detail::unescape(value, &entry.label) ||
        !detail::field_value(fields, 5, "confidence", &value) ||
        !detail::parse_f32(value, &entry.confidence) ||
        !i64_field(6, "payload_bytes", &entry.payload_bytes) ||
        !detail::field_value(fields, 7, "visibility", &value) ||
        !detail::scope_from(value, &entry.visibility) ||
        !detail::field_value(fields, 8, "provenance", &value) ||
        !detail::provenance_from(value, &entry.provenance) ||
        !bool_field(9, "content_included",
                    &entry.content_included))
      return fail("entry_line");
    next.entries.push_back(entry);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::adnl72
