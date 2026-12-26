#pragma once

// Shuttleforge editor step 23 (seventy-third cut,
// 2026-12-26): UE benchmark gap table, data layer.
// This updates the gap list in
// docs/design/EDITOR_GUI_SPEC.md (fifty-first cut)
// with what cuts 53-72 actually landed: for each
// benchmark capability it records the UE4/UE5/
// Unity 6 reference, our status (data layer ready /
// partial / missing / not verified), a gap level
// and the header that evidences a ready data layer.
//
// Goal, not claim: exceeding UE4/UE5/Unity 6 in
// editor completeness is the owner's long-term
// goal. It is written here as a goal and enforced
// as one -- claims_superior and claims_parity must
// stay false, validation refuses either by name,
// and a ready data layer still carries at least a
// medium gap because no real window wiring is
// verified. publish_claim is refused by name.
// Real-window GUI NOT_VERIFIED. Header-only.

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace wf::editor::uegap73 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr std::size_t kMaxEntries = 128;
inline constexpr std::size_t kMaxTextLength = 160;
inline constexpr const char* kGoalStatement =
    "goal: exceed UE4/UE5/Unity6 editor completeness "
    "long-term; not a current claim";

enum class OurStatus {
  DataLayerReady,
  Partial,
  Missing,
  NotVerified
};

inline const char* our_status_name(OurStatus status) {
  switch (status) {
    case OurStatus::DataLayerReady: return "data_layer_ready";
    case OurStatus::Partial: return "partial";
    case OurStatus::Missing: return "missing";
    case OurStatus::NotVerified: return "not_verified";
  }
  return "unknown";
}

enum class GapLevel { Small, Medium, Large, Blocking };

inline const char* gap_level_name(GapLevel gap) {
  switch (gap) {
    case GapLevel::Small: return "small";
    case GapLevel::Medium: return "medium";
    case GapLevel::Large: return "large";
    case GapLevel::Blocking: return "blocking";
  }
  return "unknown";
}

inline int gap_rank(GapLevel gap) {
  switch (gap) {
    case GapLevel::Small: return 1;
    case GapLevel::Medium: return 2;
    case GapLevel::Large: return 3;
    case GapLevel::Blocking: return 4;
  }
  return 0;
}

struct GapEntry {
  std::string entry_id;
  std::string capability;
  // What UE4/UE5/Unity 6 ship for this capability.
  std::string ue_reference;
  OurStatus our_status = OurStatus::Missing;
  GapLevel gap = GapLevel::Large;
  // Header evidencing a ready/partial data layer;
  // must be empty when the capability is missing.
  std::string evidence_header;
  std::string note;
  bool operator==(const GapEntry& other) const {
    return entry_id == other.entry_id &&
           capability == other.capability &&
           ue_reference == other.ue_reference &&
           our_status == other.our_status && gap == other.gap &&
           evidence_header == other.evidence_header &&
           note == other.note;
  }
};

struct GapTable {
  std::vector<GapEntry> entries;
  // Goal-not-claim caliber: both must stay false.
  bool claims_superior = false;
  bool claims_parity = false;
  bool operator==(const GapTable& other) const {
    return entries == other.entries &&
           claims_superior == other.claims_superior &&
           claims_parity == other.claims_parity;
  }
};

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
inline bool unescape(const std::string& value,
                     std::string* out) {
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
inline bool parse_int(const std::string& text, int* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t i = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    i = 1;
    if (text.size() == 1) return false;
  }
  long long result = 0;
  for (; i < text.size(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    result = result * 10 + (text[i] - '0');
    if (result > 2000000000ll) return false;
  }
  *value = static_cast<int>(negative ? -result : result);
  return true;
}
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > 64) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '_';
    if (!ok) return false;
  }
  return id.front() >= 'a' && id.front() <= 'z';
}
inline std::string lower(const std::string& text) {
  std::string out = text;
  for (char& c : out)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  return out;
}
}  // namespace detail

inline bool text_ok(const std::string& text) {
  return !text.empty() && text.size() <= kMaxTextLength;
}

inline std::string validate_entry(const GapEntry& entry) {
  if (!detail::valid_id(entry.entry_id))
    return "UeGapEntryIdInvalid:id=" + entry.entry_id;
  if (!text_ok(entry.capability) || !text_ok(entry.ue_reference) ||
      !text_ok(entry.note))
    return "UeGapEntryTextInvalid:id=" + entry.entry_id;
  const bool has_evidence = !entry.evidence_header.empty();
  if (has_evidence &&
      (entry.evidence_header.compare(0, 7, "editor_") != 0 ||
       entry.evidence_header.size() <= 9 ||
       entry.evidence_header.compare(
           entry.evidence_header.size() - 2, 2, ".h") != 0 ||
       entry.evidence_header.find('/') != std::string::npos))
    return "UeGapEvidenceHeaderInvalid:id=" + entry.entry_id +
           ":header=" + entry.evidence_header;
  // Status, evidence and gap must agree; nothing may
  // be dressed up as closer than it is.
  switch (entry.our_status) {
    case OurStatus::DataLayerReady:
      if (!has_evidence)
        return "UeGapReadyWithoutEvidenceRefused:id=" +
               entry.entry_id;
      // A data layer is not a wired real window, so
      // the gap stays at least medium.
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Medium))
        return "UeGapReadyGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::Partial:
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Medium))
        return "UeGapPartialGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::Missing:
      if (has_evidence)
        return "UeGapMissingWithEvidenceRefused:id=" +
               entry.entry_id + ":header=" + entry.evidence_header;
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Large))
        return "UeGapMissingGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::NotVerified:
      if (entry.gap == GapLevel::Small)
        return "UeGapNotVerifiedGapTooSmallRefused:id=" +
               entry.entry_id;
      break;
  }
  return "";
}

inline std::string validate_table(const GapTable& table) {
  if (table.claims_superior)
    return "UeGapClaimRefused:claims_superior=true"
           ":goal_not_claim=true";
  if (table.claims_parity)
    return "UeGapClaimRefused:claims_parity=true"
           ":goal_not_claim=true";
  if (table.entries.empty())
    return "UeGapTableEmptyRefused:entries=0";
  if (table.entries.size() > kMaxEntries)
    return "UeGapTableTooLarge:entries=" +
           std::to_string(table.entries.size()) +
           ":max=" + std::to_string(kMaxEntries);
  for (const GapEntry& entry : table.entries) {
    const std::string error = validate_entry(entry);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < table.entries.size(); ++i)
    for (std::size_t j = i + 1; j < table.entries.size(); ++j)
      if (table.entries[i].entry_id == table.entries[j].entry_id)
        return "UeGapDuplicateEntryIdRefused:id=" +
               table.entries[i].entry_id;
  return "";
}

// Deterministic order: worst gap first, then id.
inline std::vector<GapEntry> sorted_entries(
    const GapTable& table) {
  std::vector<GapEntry> out = table.entries;
  std::sort(out.begin(), out.end(),
            [](const GapEntry& a, const GapEntry& b) {
              if (gap_rank(a.gap) != gap_rank(b.gap))
                return gap_rank(a.gap) > gap_rank(b.gap);
              return a.entry_id < b.entry_id;
            });
  return out;
}

struct QueryResult {
  std::string error;
  std::vector<GapEntry> entries;
  bool claims_superior = false;
  bool claims_parity = false;
  bool ok() const { return error.empty(); }
};

inline QueryResult filter_by_status(const GapTable& table,
                                    OurStatus status) {
  QueryResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  for (const GapEntry& entry : sorted_entries(table))
    if (entry.our_status == status) result.entries.push_back(entry);
  return result;
}

inline QueryResult filter_by_gap(const GapTable& table,
                                 GapLevel gap) {
  QueryResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  for (const GapEntry& entry : sorted_entries(table))
    if (entry.gap == gap) result.entries.push_back(entry);
  return result;
}

inline QueryResult worst_gaps(const GapTable& table,
                              std::size_t limit) {
  QueryResult result;
  if (limit == 0) {
    result.error = "UeGapWorstLimitRefused:limit=0";
    return result;
  }
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  const std::vector<GapEntry> sorted = sorted_entries(table);
  const std::size_t take =
      limit < sorted.size() ? limit : sorted.size();
  result.entries.assign(sorted.begin(), sorted.begin() + take);
  return result;
}

inline const GapEntry* find_entry(const GapTable& table,
                                  const std::string& entry_id) {
  for (const GapEntry& entry : table.entries)
    if (entry.entry_id == entry_id) return &entry;
  return nullptr;
}

// Transactional: on any refusal the table is left
// untouched. Duplicate ids are refused by name.
inline std::string add_entry(GapTable* table,
                             const GapEntry& entry) {
  if (table == nullptr) return "UeGapNullRefused:add_entry";
  GapTable candidate = *table;
  candidate.entries.push_back(entry);
  const std::string error = validate_table(candidate);
  if (!error.empty()) return error;
  *table = candidate;
  return "";
}

// The fifty-first-cut gap list, updated with the
// data layers cuts 53-72 landed. "Data layer
// ready" never means wired into a real window.
inline GapTable default_table() {
  GapTable table;
  const auto add = [&table](const char* id, const char* capability,
                            const char* ue, OurStatus status,
                            GapLevel gap, const char* evidence,
                            const char* note) {
    GapEntry entry;
    entry.entry_id = id;
    entry.capability = capability;
    entry.ue_reference = ue;
    entry.our_status = status;
    entry.gap = gap;
    entry.evidence_header = evidence;
    entry.note = note;
    table.entries.push_back(entry);
  };
  using S = OurStatus;
  using G = GapLevel;
  add("docking", "Drag docking tab merge multi-window",
      "UE dockable tabs and floating windows", S::Partial,
      G::Large, "editor_layout_persist53.h",
      "layout model and ini persistence only; ImGui main "
      "branch has no DockSpace drag docking");
  add("multi_viewport", "Multi viewport quad split",
      "UE perspective plus orthographic quad view",
      S::DataLayerReady, G::Medium, "editor_multi_viewport58.h",
      "slot layout data ready; real multi-view rendering "
      "not verified");
  add("play_in_editor", "Play In Editor and Simulate",
      "UE PIE and Simulate in viewport", S::Partial, G::Large,
      "editor_shell.h",
      "play-mode state machine model only; runtime wiring "
      "not done");
  add("blueprint_graph", "Blueprint node graph editor",
      "UE Blueprint, Unity Visual Scripting",
      S::DataLayerReady, G::Large, "editor_node_graph56.h",
      "typed-pin graph data ready; no graph canvas in a "
      "real window, AICL text script is primary");
  add("material_graph", "Material node editor",
      "UE material editor, Unity Shader Graph",
      S::DataLayerReady, G::Medium, "editor_material_graph56.h",
      "graph editing data ready; live preview not verified");
  add("sequencer", "Sequencer animation editing",
      "UE Sequencer, Unity Timeline", S::DataLayerReady,
      G::Medium, "editor_sequencer_panel56.h",
      "multi-track data ready over engine sequencer; GUI "
      "not verified");
  add("particle_editor", "Particle editor",
      "UE Niagara, Unity VFX Graph", S::DataLayerReady,
      G::Large, "editor_particle_panel57.h",
      "emitter parameter data ready; no live particle "
      "preview verified");
  add("terrain_brush", "Terrain and foliage brushes",
      "UE landscape and foliage paint", S::DataLayerReady,
      G::Medium, "editor_terrain_brush57.h",
      "height grid and layer weight brush data ready; "
      "viewport painting not verified");
  add("content_browser", "Content browser thumbnails import",
      "UE content browser drag import thumbnails",
      S::Partial, G::Medium, "editor_content_import55.h",
      "import queue and thumbnail placeholder data; real "
      "thumbnail rendering and drag import missing");
  add("details_multiselect", "Details custom multi-select",
      "UE details mixed values multi-select", S::Partial,
      G::Medium, "editor_selection_details54.h",
      "single selection field rows; mixed-value multi "
      "edit not done");
  add("outliner_columns", "Outliner columns filters folders",
      "UE outliner columns and actor folders", S::Partial,
      G::Medium, "editor_outliner_drag55.h",
      "tree filter and drag reorder data; columns and "
      "folder actors not done");
  add("source_control", "Source control integration",
      "UE source control in editor", S::DataLayerReady,
      G::Medium, "editor_vcs61.h",
      "working tree status data ready; no real VCS "
      "operations wired");
  add("plugin_system", "Plugin system",
      "UE plugins, Unity packages", S::DataLayerReady,
      G::Medium, "editor_plugin58.h",
      "manifest validation data ready; loading real "
      "plugins not verified");
  add("plugin_marketplace", "Plugin marketplace",
      "UE Fab marketplace, Unity Asset Store", S::Missing,
      G::Large, "", "no marketplace, no storefront at all");
  add("profiler_gui", "Performance profiler GUI",
      "UE Insights, Unity Profiler", S::DataLayerReady,
      G::Medium, "editor_profiler61.h",
      "frame sample data ready; live capture GUI not "
      "verified");
  add("localization", "Localization tooling",
      "UE localization dashboard", S::DataLayerReady, G::Medium,
      "editor_localization62.h",
      "locale and string entry data ready; gathering "
      "pipeline not wired");
  add("accessibility", "Editor accessibility",
      "UE and Unity accessibility settings",
      S::DataLayerReady, G::Medium, "editor_accessibility69.h",
      "colour vision and contrast data ready; applied "
      "in a real window not verified");
  add("animation_blueprint", "Animation blueprint",
      "UE anim blueprint state machines", S::DataLayerReady,
      G::Medium, "editor_anim_blueprint57.h",
      "state machine blend data ready; graph canvas not "
      "verified");
  add("behaviour_tree", "Behaviour tree editor",
      "UE behaviour trees and blackboards",
      S::DataLayerReady, G::Medium, "editor_behaviortree72.h",
      "tree and blackboard data ready; execution "
      "NOT_VERIFIED");
  add("navmesh", "Navmesh editing",
      "UE navigation mesh volumes", S::DataLayerReady,
      G::Medium, "editor_navmesh63.h",
      "bake parameter data ready; real bake not verified");
  add("adnl_panel", "Native AI individual panel",
      "no direct UE or Unity counterpart", S::DataLayerReady,
      G::Medium, "editor_adnl72.h",
      "perception action memory panel data; absence of a "
      "counterpart is not a superiority claim");
  add("real_window", "Real window verification",
      "shipping editors run in real windows",
      S::NotVerified, G::Blocking, "",
      "headless VM; real-window GUI NOT_VERIFIED");
  add("screenshot_text", "Screenshot text rendering",
      "crisp editor text rendering", S::NotVerified, G::Large,
      "editor_cjk_font53.h",
      "old binary screenshot text was blocky; CJK font "
      "gap plan data only, re-verification pending");
  add("real_gpu", "Real GPU rendering",
      "hardware accelerated editor viewport", S::NotVerified,
      G::Blocking, "",
      "llvmpipe software rendering only; real GPU "
      "NOT_VERIFIED");
  return table;
}

struct GapReport {
  std::string error;
  std::size_t entry_count = 0;
  std::size_t data_layer_ready_count = 0;
  std::size_t partial_count = 0;
  std::size_t missing_count = 0;
  std::size_t not_verified_count = 0;
  std::size_t blocking_count = 0;
  bool claims_superior = false;
  bool claims_parity = false;
  bool ok() const { return error.empty(); }
};

inline GapReport report_table(const GapTable& table) {
  GapReport report;
  report.error = validate_table(table);
  if (!report.error.empty()) return report;
  report.entry_count = table.entries.size();
  for (const GapEntry& entry : table.entries) {
    switch (entry.our_status) {
      case OurStatus::DataLayerReady:
        ++report.data_layer_ready_count;
        break;
      case OurStatus::Partial: ++report.partial_count; break;
      case OurStatus::Missing: ++report.missing_count; break;
      case OurStatus::NotVerified:
        ++report.not_verified_count;
        break;
    }
    if (entry.gap == GapLevel::Blocking) ++report.blocking_count;
  }
  return report;
}

// Publishing a superiority or parity claim is
// refused by name: the benchmark is a goal.
inline std::string publish_claim(const GapTable& table,
                                 const std::string& claim) {
  return "UeGapPublishClaimRefused:claim=" + claim +
         ":entries=" + std::to_string(table.entries.size()) +
         ":claims_superior=false:claims_parity=false"
         ":goal_not_claim=true"
         ":real_window=NOT_VERIFIED";
}

inline std::string describe_table(const GapTable& table) {
  const GapReport report = report_table(table);
  return "UeGapTable entries=" +
         std::to_string(report.entry_count) +
         " data_layer_ready=" +
         std::to_string(report.data_layer_ready_count) +
         " partial=" + std::to_string(report.partial_count) +
         " missing=" + std::to_string(report.missing_count) +
         " not_verified=" +
         std::to_string(report.not_verified_count) +
         " blocking=" + std::to_string(report.blocking_count) +
         " claims_superior=false claims_parity=false"
         " goal_not_claim=true"
         " real_window=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, entries in sorted order, fields in
// fixed order. Same table always serializes to the
// same bytes; deserialize is strict about structure
// and transactional on the target.

namespace detail {
inline bool status_from(const std::string& name, OurStatus* out) {
  const OurStatus all[] = {OurStatus::DataLayerReady,
                           OurStatus::Partial, OurStatus::Missing,
                           OurStatus::NotVerified};
  for (OurStatus status : all)
    if (name == our_status_name(status)) {
      *out = status;
      return true;
    }
  return false;
}
inline bool gap_from(const std::string& name, GapLevel* out) {
  const GapLevel all[] = {GapLevel::Small, GapLevel::Medium,
                          GapLevel::Large, GapLevel::Blocking};
  for (GapLevel gap : all)
    if (name == gap_level_name(gap)) {
      *out = gap;
      return true;
    }
  return false;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool claims_superior = false;
  bool claims_parity = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_table(const GapTable& table) {
  SerializeResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "uegap73-table v1\n";
  out += "claims_superior=false\n";
  out += "claims_parity=false\n";
  out += "count=" + std::to_string(table.entries.size()) + "\n";
  for (const GapEntry& entry : sorted_entries(table)) {
    out += "entry id=" + detail::escape(entry.entry_id) +
           " capability=" + detail::escape(entry.capability) +
           " ue=" + detail::escape(entry.ue_reference) +
           " status=" + our_status_name(entry.our_status) +
           " gap=" + gap_level_name(entry.gap) +
           " evidence=" + detail::escape(entry.evidence_header) +
           " note=" + detail::escape(entry.note) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target table is left untouched.
inline std::string deserialize_table(const std::string& text,
                                     GapTable* table) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("UeGapDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  if (table == nullptr) return fail("null_target");
  if (lines.size() < 4 || lines[0] != "uegap73-table v1")
    return fail("header");
  cursor = 1;
  if (lines[1] != "claims_superior=false")
    return fail("claims_superior");
  cursor = 2;
  if (lines[2] != "claims_parity=false")
    return fail("claims_parity");
  cursor = 3;
  std::string count_text;
  if (!detail::field_value(detail::split_fields(lines[3]), 0,
                           "count", &count_text))
    return fail("count");
  int count = 0;
  if (!detail::parse_int(count_text, &count) || count < 1 ||
      count > static_cast<int>(kMaxEntries))
    return fail("count_range");
  if (lines.size() != 4 + static_cast<std::size_t>(count))
    return fail(lines.size() > 4 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  GapTable candidate;
  for (int i = 0; i < count; ++i) {
    cursor = 4 + static_cast<std::size_t>(i);
    const std::vector<std::string> fields =
        detail::split_fields(lines[cursor]);
    if (fields.size() != 8 || fields[0] != "entry")
      return fail("entry_fields");
    std::string raw[7];
    const char* keys[7] = {"id",  "capability", "ue", "status",
                           "gap", "evidence",   "note"};
    for (int k = 0; k < 7; ++k)
      if (!detail::field_value(fields, k + 1, keys[k], &raw[k]))
        return fail(keys[k]);
    GapEntry entry;
    if (!detail::unescape(raw[0], &entry.entry_id) ||
        !detail::unescape(raw[1], &entry.capability) ||
        !detail::unescape(raw[2], &entry.ue_reference) ||
        !detail::status_from(raw[3], &entry.our_status) ||
        !detail::gap_from(raw[4], &entry.gap) ||
        !detail::unescape(raw[5], &entry.evidence_header) ||
        !detail::unescape(raw[6], &entry.note))
      return fail("entry_values");
    candidate.entries.push_back(entry);
  }
  const std::string error = validate_table(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *table = candidate;
  return "";
}

}  // namespace wf::editor::uegap73
