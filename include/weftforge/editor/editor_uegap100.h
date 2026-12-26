#pragma once

// Shuttleforge editor hundredth cut B group
// (2026-12-26): UE4/UE5/Unity 6 benchmark gap
// table, re-evaluation of editor_uegap73.h (the
// seventy-third-cut table, kept unchanged as the
// historical record). What changed since: the 65
// registry panels are all really rendered headless
// (editor_panels76-86, implemented 65/65, stubs 0),
// the core panel combination draws as one whole
// headless frame with a DockSpace seed
// (editor_whole87.h over editor_window75.h), all
// 29 shortcut chords dispatch to a backend
// (editor_actions94.h, executed 29, no-backend 0),
// and the Mac X1-X5 script layer exists
// (tools/mac-xcode/, docs/design/
// MAC_XCODE_METAL_PLAN.md) with every Mac
// real-machine step still NOT_VERIFIED.
//
// Goal, not claim: exceeding UE4/UE5/Unity 6 in
// editor completeness is the owner's long-term
// goal. claims_superior and claims_parity must
// stay false, validation refuses either by name,
// publish_claim is refused by name, and a
// rendered-headless entry still carries at least
// a medium gap because no real window, real GPU
// or Mac real-machine run is verified. Entries
// carry an explicit priority (1 = fix first);
// the deterministic order is worst gap first,
// then priority, then id. Header-only.

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace wf::editor::uegap100 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr bool kMacRealMachineVerified = false;
inline constexpr bool kA3OnlineAuthorized = false;
inline constexpr std::size_t kPanelsImplemented = 65;
inline constexpr std::size_t kPanelsTotal = 65;
inline constexpr std::size_t kPanelStubsRemaining = 0;
inline constexpr std::size_t kShortcutsExecuted = 29;
inline constexpr std::size_t kShortcutsTotal = 29;
inline constexpr std::size_t kShortcutNoBackend = 0;
inline constexpr std::size_t kFormalAssets = 0;
inline constexpr std::size_t kCarrierDone = 0;
inline constexpr std::size_t kCarrierTotal = 4;
inline constexpr std::size_t kTemplateDone = 0;
inline constexpr std::size_t kTemplateTotal = 7;
inline constexpr std::size_t kMaxEntries = 128;
inline constexpr std::size_t kMaxTextLength = 160;
inline constexpr const char* kGoalStatement =
    "goal: exceed UE4/UE5/Unity6 editor completeness "
    "long-term; not a current claim";

enum class OurStatus {
  RenderedHeadless,
  Partial,
  Missing,
  NotVerified
};

inline const char* our_status_name(OurStatus status) {
  switch (status) {
    case OurStatus::RenderedHeadless: return "rendered_headless";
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
  // editor_*.h header, or a tools/mac-xcode/ or
  // docs/design/ path for script-layer evidence.
  std::string evidence_header;
  std::string note;
  // 1 = highest priority gap; unique per table.
  int priority = 0;
  bool operator==(const GapEntry& other) const {
    return entry_id == other.entry_id &&
           capability == other.capability &&
           ue_reference == other.ue_reference &&
           our_status == other.our_status && gap == other.gap &&
           evidence_header == other.evidence_header &&
           note == other.note && priority == other.priority;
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

inline bool evidence_ok(const std::string& evidence) {
  if (evidence.empty() || evidence.size() > kMaxTextLength)
    return false;
  if (evidence.find("..") != std::string::npos ||
      evidence.find('\\') != std::string::npos ||
      evidence.front() == '/')
    return false;
  for (char c : evidence) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.' || c == '/';
    if (!ok) return false;
  }
  const auto ends = [&evidence](const char* suffix) {
    const std::size_t n = std::string(suffix).size();
    return evidence.size() > n &&
           evidence.compare(evidence.size() - n, n, suffix) == 0;
  };
  if (evidence.compare(0, 7, "editor_") == 0)
    return evidence.find('/') == std::string::npos && ends(".h");
  if (evidence.compare(0, 16, "tools/mac-xcode/") == 0)
    return ends(".sh") || ends(".py") || ends(".md");
  if (evidence.compare(0, 12, "docs/design/") == 0)
    return ends(".md");
  return false;
}

inline std::string validate_entry(const GapEntry& entry) {
  if (!detail::valid_id(entry.entry_id))
    return "UeGap100EntryIdInvalid:id=" + entry.entry_id;
  if (!text_ok(entry.capability) || !text_ok(entry.ue_reference) ||
      !text_ok(entry.note))
    return "UeGap100EntryTextInvalid:id=" + entry.entry_id;
  const bool has_evidence = !entry.evidence_header.empty();
  if (has_evidence && !evidence_ok(entry.evidence_header))
    return "UeGap100EvidenceHeaderInvalid:id=" + entry.entry_id +
           ":header=" + entry.evidence_header;
  if (entry.priority < 1 ||
      entry.priority > static_cast<int>(kMaxEntries))
    return "UeGap100PriorityInvalid:id=" + entry.entry_id +
           ":priority=" + std::to_string(entry.priority);
  // Status, evidence and gap must agree; nothing may
  // be dressed up as closer than it is.
  switch (entry.our_status) {
    case OurStatus::RenderedHeadless:
      if (!has_evidence)
        return "UeGap100ReadyWithoutEvidenceRefused:id=" +
               entry.entry_id;
      // Headless rendering is not a verified real
      // window, so the gap stays at least medium.
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Medium))
        return "UeGap100ReadyGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::Partial:
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Medium))
        return "UeGap100PartialGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::Missing:
      if (has_evidence)
        return "UeGap100MissingWithEvidenceRefused:id=" +
               entry.entry_id + ":header=" + entry.evidence_header;
      if (gap_rank(entry.gap) < gap_rank(GapLevel::Large))
        return "UeGap100MissingGapTooSmallRefused:id=" +
               entry.entry_id + ":gap=" + gap_level_name(entry.gap);
      break;
    case OurStatus::NotVerified:
      if (entry.gap == GapLevel::Small)
        return "UeGap100NotVerifiedGapTooSmallRefused:id=" +
               entry.entry_id;
      break;
  }
  return "";
}

inline std::string validate_table(const GapTable& table) {
  if (table.claims_superior)
    return "UeGap100ClaimRefused:claims_superior=true"
           ":goal_not_claim=true";
  if (table.claims_parity)
    return "UeGap100ClaimRefused:claims_parity=true"
           ":goal_not_claim=true";
  if (table.entries.empty())
    return "UeGap100TableEmptyRefused:entries=0";
  if (table.entries.size() > kMaxEntries)
    return "UeGap100TableTooLarge:entries=" +
           std::to_string(table.entries.size()) +
           ":max=" + std::to_string(kMaxEntries);
  for (const GapEntry& entry : table.entries) {
    const std::string error = validate_entry(entry);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < table.entries.size(); ++i) {
    for (std::size_t j = i + 1; j < table.entries.size(); ++j) {
      if (table.entries[i].entry_id == table.entries[j].entry_id)
        return "UeGap100DuplicateEntryIdRefused:id=" +
               table.entries[i].entry_id;
      if (table.entries[i].priority == table.entries[j].priority)
        return "UeGap100DuplicatePriorityRefused:priority=" +
               std::to_string(table.entries[i].priority);
    }
  }
  return "";
}

// Deterministic order: worst gap first, then
// explicit priority, then id.
inline std::vector<GapEntry> sorted_entries(
    const GapTable& table) {
  std::vector<GapEntry> out = table.entries;
  std::sort(out.begin(), out.end(),
            [](const GapEntry& a, const GapEntry& b) {
              if (gap_rank(a.gap) != gap_rank(b.gap))
                return gap_rank(a.gap) > gap_rank(b.gap);
              if (a.priority != b.priority)
                return a.priority < b.priority;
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
    result.error = "UeGap100WorstLimitRefused:limit=0";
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
  if (table == nullptr) return "UeGap100NullRefused:add_entry";
  GapTable candidate = *table;
  candidate.entries.push_back(entry);
  const std::string error = validate_table(candidate);
  if (!error.empty()) return error;
  *table = candidate;
  return "";
}

// Hundredth-cut re-evaluation: the uegap73 list
// updated with panels76-86 real headless
// rendering, whole87, actions94 and the Mac
// X1-X5 script layer. "Rendered headless"
// never means verified in a real window.
inline GapTable default_table() {
  GapTable table;
  const auto add = [&table](
      const char* id, const char* capability,
      const char* ue, OurStatus status, GapLevel gap,
      const char* evidence, const char* note,
      int priority) {
    GapEntry entry;
    entry.entry_id = id;
    entry.capability = capability;
    entry.ue_reference = ue;
    entry.our_status = status;
    entry.gap = gap;
    entry.evidence_header = evidence;
    entry.note = note;
    entry.priority = priority;
    table.entries.push_back(entry);
  };
  using S = OurStatus;
  using G = GapLevel;
  add("real_window", "Real window verification on real machines",
      "shipping editors run in real windows", S::NotVerified,
      G::Blocking, "",
      "headless VM only; Windows/Mac real-window GUI NOT_VERIFIED", 1);
  add("real_gpu", "Real GPU rendering",
      "hardware accelerated editor viewport", S::NotVerified,
      G::Blocking, "",
      "llvmpipe software rendering only; real GPU NOT_VERIFIED", 2);
  add("formal_assets", "Formal asset set and icon",
      "UE and Unity ship formal starter content", S::Missing,
      G::Blocking, "",
      "formal=0; placeholder icon and assets only, no formal set", 3);
  add("mac_metal_backend", "Mac MoltenVK and native Metal backend",
      "Unity Metal editor on macOS", S::Partial,
      G::Large, "tools/mac-xcode/moltenvk/check_moltenvk.sh",
      "X3 MoltenVK check plus X4 Metal RHI skeleton; Mac GPU frame NOT_VERIFIED", 4);
  add("mac_xcode_toolchain", "Mac Xcode project debug and packaging",
      "Unity and UE macOS build debug package", S::Partial,
      G::Large, "tools/mac-xcode/gen_xcode_project.sh",
      "X1 project gen X2 lldb X5 .app package script layer static-checked; Mac run NOT_VERIFIED", 5);
  add("play_in_editor", "Play In Editor and Simulate",
      "UE PIE and Simulate in viewport", S::Partial,
      G::Large, "editor_actions94.h",
      "play state machine plus dispatch backend; no PIE runtime simulation, NOT_VERIFIED", 6);
  add("blueprint_graph", "Blueprint node graph editor",
      "UE Blueprint, Unity Visual Scripting", S::RenderedHeadless,
      G::Large, "editor_panels77.h",
      "graph canvas rendered headless; no compile debug or real-window interaction, AICL text primary", 7);
  add("particle_editor", "Particle editor",
      "UE Niagara, Unity VFX Graph", S::RenderedHeadless,
      G::Large, "editor_panels77.h",
      "emitter panel rendered headless; no live particle preview verified", 8);
  add("plugin_marketplace", "Plugin marketplace",
      "UE Fab marketplace, Unity Asset Store", S::Missing,
      G::Large, "",
      "no marketplace, no storefront at all", 9);
  add("docking", "Drag docking tab merge multi-window",
      "UE dockable tabs and floating windows", S::RenderedHeadless,
      G::Medium, "editor_whole87.h",
      "DockSpace seed plus whole headless frame; real drag and floating windows NOT_VERIFIED", 10);
  add("whole_window_frame", "Whole-window panel combination frame",
      "UE default editor layout in one window", S::RenderedHeadless,
      G::Medium, "editor_whole87.h",
      "65/65 panels implemented stubs 0, core combination one headless frame; real window NOT_VERIFIED", 11);
  add("keyboard_shortcuts", "Keyboard shortcuts full coverage",
      "UE and Unity editor shortcut sets", S::RenderedHeadless,
      G::Medium, "editor_actions94.h",
      "29/29 chords dispatch executed headless, no-backend 0; real key presses NOT_VERIFIED", 12);
  add("multi_viewport", "Multi viewport quad split",
      "UE perspective plus orthographic quad view", S::RenderedHeadless,
      G::Medium, "editor_panels86.h",
      "multi-viewport panel rendered headless; real multi-view rendering not verified", 13);
  add("material_graph", "Material node editor",
      "UE material editor, Unity Shader Graph", S::RenderedHeadless,
      G::Medium, "editor_panels77.h",
      "material canvas rendered headless; live preview not verified", 14);
  add("sequencer", "Sequencer animation editing",
      "UE Sequencer, Unity Timeline", S::RenderedHeadless,
      G::Medium, "editor_panels76.h",
      "sequencer panel rendered headless over engine data; real-window GUI not verified", 15);
  add("terrain_brush", "Terrain and foliage brushes",
      "UE landscape and foliage paint", S::RenderedHeadless,
      G::Medium, "editor_panels77.h",
      "brush panel rendered headless; viewport painting not verified", 16);
  add("content_browser", "Content browser thumbnails import",
      "UE content browser drag import thumbnails", S::Partial,
      G::Medium, "editor_panels76.h",
      "browser rendered headless; real thumbnails and drag import missing", 17);
  add("details_multiselect", "Details custom multi-select",
      "UE details mixed values multi-select", S::Partial,
      G::Medium, "editor_panels76.h",
      "details rendered headless single selection; mixed-value multi edit not done", 18);
  add("outliner_columns", "Outliner columns filters folders",
      "UE outliner columns and actor folders", S::Partial,
      G::Medium, "editor_panels76.h",
      "outliner rendered headless with filter; columns and folder actors not done", 19);
  add("screenshot_text", "Screenshot and CJK text rendering",
      "crisp editor text rendering", S::Partial,
      G::Medium, "editor_window75.h",
      "headless antialiased text pixels checked; real-window CJK crispness NOT_VERIFIED", 20);
  add("source_control", "Source control integration",
      "UE source control in editor", S::RenderedHeadless,
      G::Medium, "editor_panels86.h",
      "version-control panel rendered headless; no real VCS operations wired", 21);
  add("plugin_system", "Plugin system",
      "UE plugins, Unity packages", S::RenderedHeadless,
      G::Medium, "editor_panels85.h",
      "plugin manifests panel rendered headless; loading real plugins not verified", 22);
  add("profiler_gui", "Performance profiler GUI",
      "UE Insights, Unity Profiler", S::RenderedHeadless,
      G::Medium, "editor_panels86.h",
      "profiler panel rendered headless; live capture GUI not verified", 23);
  add("localization", "Localization tooling",
      "UE localization dashboard", S::RenderedHeadless,
      G::Medium, "editor_panels85.h",
      "localization panel rendered headless; gathering pipeline not wired", 24);
  add("accessibility", "Editor accessibility",
      "UE and Unity accessibility settings", S::RenderedHeadless,
      G::Medium, "editor_panels82.h",
      "accessibility panel rendered headless; applied in a real window not verified", 25);
  add("animation_blueprint", "Animation blueprint",
      "UE anim blueprint state machines", S::RenderedHeadless,
      G::Medium, "editor_panels77.h",
      "anim blueprint canvas rendered headless; real-window editing not verified", 26);
  add("behaviour_tree", "Behaviour tree editor",
      "UE behaviour trees and blackboards", S::RenderedHeadless,
      G::Medium, "editor_panels83.h",
      "behaviour tree panel rendered headless; execution NOT_VERIFIED", 27);
  add("navmesh", "Navmesh editing",
      "UE navigation mesh volumes", S::RenderedHeadless,
      G::Medium, "editor_panels84.h",
      "navmesh bake panel rendered headless; real bake not verified", 28);
  add("adnl_panel", "Native AI individual panel",
      "no direct UE or Unity counterpart", S::RenderedHeadless,
      G::Medium, "editor_panels83.h",
      "ADNL panel rendered headless, A3 unauthorized; no counterpart is not a superiority claim", 29);
  return table;
}

struct GapReport {
  std::string error;
  std::size_t entry_count = 0;
  std::size_t rendered_headless_count = 0;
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
      case OurStatus::RenderedHeadless:
        ++report.rendered_headless_count;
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
  return "UeGap100PublishClaimRefused:claim=" + claim +
         ":entries=" + std::to_string(table.entries.size()) +
         ":claims_superior=false:claims_parity=false"
         ":goal_not_claim=true"
         ":real_window=NOT_VERIFIED:real_gpu=NOT_VERIFIED";
}

inline std::string describe_table(const GapTable& table) {
  const GapReport report = report_table(table);
  return "UeGap100Table entries=" +
         std::to_string(report.entry_count) +
         " rendered_headless=" +
         std::to_string(report.rendered_headless_count) +
         " partial=" + std::to_string(report.partial_count) +
         " missing=" + std::to_string(report.missing_count) +
         " not_verified=" +
         std::to_string(report.not_verified_count) +
         " blocking=" + std::to_string(report.blocking_count) +
         " claims_superior=false claims_parity=false"
         " goal_not_claim=true"
         " panels=65/65 stubs=0 shortcuts=29/29"
         " no_backend=0 carrier=0/4 template=0/7"
         " READY=NONE formal=0"
         " real_window=NOT_VERIFIED"
         " real_gpu=NOT_VERIFIED"
         " mac_real_machine=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Deterministic serialization -------------------
// Line format, entries in sorted order, fields in
// fixed order. Same table always serializes to the
// same bytes; deserialize is strict about structure
// and transactional on the target.

namespace detail {
inline bool status_from(const std::string& name, OurStatus* out) {
  const OurStatus all[] = {OurStatus::RenderedHeadless,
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
  out += "uegap100-table v1\n";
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
           " note=" + detail::escape(entry.note) +
           " priority=" + std::to_string(entry.priority) + "\n";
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
    return std::string("UeGap100DeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  if (table == nullptr) return fail("null_target");
  if (lines.size() < 4 || lines[0] != "uegap100-table v1")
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
    if (fields.size() != 9 || fields[0] != "entry")
      return fail("entry_fields");
    std::string raw[8];
    const char* keys[8] = {"id",       "capability", "ue",
                           "status",   "gap",        "evidence",
                           "note",     "priority"};
    for (int k = 0; k < 8; ++k)
      if (!detail::field_value(fields, k + 1, keys[k], &raw[k]))
        return fail(keys[k]);
    GapEntry entry;
    if (!detail::unescape(raw[0], &entry.entry_id) ||
        !detail::unescape(raw[1], &entry.capability) ||
        !detail::unescape(raw[2], &entry.ue_reference) ||
        !detail::status_from(raw[3], &entry.our_status) ||
        !detail::gap_from(raw[4], &entry.gap) ||
        !detail::unescape(raw[5], &entry.evidence_header) ||
        !detail::unescape(raw[6], &entry.note) ||
        !detail::parse_int(raw[7], &entry.priority))
      return fail("entry_values");
    candidate.entries.push_back(entry);
  }
  const std::string error = validate_table(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *table = candidate;
  return "";
}

}  // namespace wf::editor::uegap100
