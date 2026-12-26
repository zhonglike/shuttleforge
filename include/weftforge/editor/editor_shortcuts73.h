#pragma once

// Shuttleforge editor step 23 (seventy-third cut,
// 2026-12-26): editor shortcut master table, data
// layer. Every editor action's key chord and the
// context it fires in (global, viewport, outliner,
// details, content browser, node graph, sequencer,
// text edit) are authored as one table. Chords are
// normalised to a canonical modifier order
// (Ctrl, Alt, Shift, Super) plus one main key;
// unknown tokens, duplicate modifiers and reserved
// operating-system chords are refused by name.
//
// Conflict rule, enforced by name: the same chord
// in the same context -- or in any context when
// one side is global -- bound to two different
// actions is a conflict and registration is refused
// transactionally. The same chord in two different
// non-global contexts is allowed (Ctrl+A selects
// actors in the viewport and text in a text field).
//
// Caliber, in plain fields: dispatched=false
// everywhere. Nothing here listens for real keys;
// dispatch_shortcut is refused by name and
// real-window key handling is NOT_VERIFIED.
// Header-only.

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace wf::editor::shortcuts73 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr std::size_t kMaxShortcuts = 256;
inline constexpr std::size_t kMaxLabelLength = 96;

enum class ShortcutContext {
  Global,
  Viewport,
  Outliner,
  Details,
  ContentBrowser,
  NodeGraph,
  Sequencer,
  TextEdit
};

inline const char* context_name(ShortcutContext context) {
  switch (context) {
    case ShortcutContext::Global: return "global";
    case ShortcutContext::Viewport: return "viewport";
    case ShortcutContext::Outliner: return "outliner";
    case ShortcutContext::Details: return "details";
    case ShortcutContext::ContentBrowser:
      return "content_browser";
    case ShortcutContext::NodeGraph: return "node_graph";
    case ShortcutContext::Sequencer: return "sequencer";
    case ShortcutContext::TextEdit: return "text_edit";
  }
  return "unknown";
}

inline constexpr ShortcutContext kAllContexts[] = {
    ShortcutContext::Global,   ShortcutContext::Viewport,
    ShortcutContext::Outliner, ShortcutContext::Details,
    ShortcutContext::ContentBrowser,
    ShortcutContext::NodeGraph, ShortcutContext::Sequencer,
    ShortcutContext::TextEdit};

struct ShortcutEntry {
  std::string action_id;
  std::string label;
  // Canonical chord, e.g. "Ctrl+Shift+S", "W", "F2".
  std::string chord;
  ShortcutContext context = ShortcutContext::Global;
  // Registry panel id this action belongs to
  // (editor_registry73.h), or "shell" for global.
  std::string panel_id;
  bool operator==(const ShortcutEntry& other) const {
    return action_id == other.action_id && label == other.label &&
           chord == other.chord && context == other.context &&
           panel_id == other.panel_id;
  }
};

struct ShortcutTable {
  std::vector<ShortcutEntry> shortcuts;
  // Report only: no key is ever dispatched.
  bool dispatched = false;
  bool operator==(const ShortcutTable& other) const {
    return shortcuts == other.shortcuts &&
           dispatched == other.dispatched;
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

namespace detail {
inline std::vector<std::string> split_chord(
    const std::string& chord) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (start <= chord.size()) {
    const std::size_t end = chord.find('+', start);
    if (end == std::string::npos) {
      parts.push_back(chord.substr(start));
      break;
    }
    parts.push_back(chord.substr(start, end - start));
    start = end + 1;
  }
  return parts;
}
inline bool main_key_ok(const std::string& key) {
  if (key.size() == 1) {
    const char c = key[0];
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
  }
  if (key.size() >= 2 && key[0] == 'F') {
    int number = 0;
    return parse_int(key.substr(1), &number) && number >= 1 &&
           number <= 12 &&
           key == "F" + std::to_string(number);
  }
  const char* named[] = {"Delete", "Escape", "Space", "Tab",
                         "Enter",  "Up",     "Down",  "Left",
                         "Right",  "Home",   "End",   "PageUp",
                         "PageDown", "Backspace"};
  for (const char* name : named)
    if (key == name) return true;
  return false;
}
}  // namespace detail

struct ChordResult {
  std::string error;
  std::string chord;
  bool ok() const { return error.empty(); }
};

// Normalise any modifier order / letter case to the
// canonical chord, or refuse by name. Reserved OS
// chords are refused here so they can never enter
// the table through any path.
inline ChordResult normalize_chord(const std::string& raw) {
  ChordResult result;
  if (raw.empty()) {
    result.error = "ShortcutChordEmptyRefused:chord=";
    return result;
  }
  const std::vector<std::string> parts =
      detail::split_chord(raw);
  bool ctrl = false, alt = false, shift = false, super = false;
  std::string main_key;
  for (std::size_t i = 0; i < parts.size(); ++i) {
    const std::string token = detail::lower(parts[i]);
    const bool last = i + 1 == parts.size();
    bool* modifier = nullptr;
    if (token == "ctrl" || token == "control")
      modifier = &ctrl;
    else if (token == "alt")
      modifier = &alt;
    else if (token == "shift")
      modifier = &shift;
    else if (token == "super" || token == "win" ||
             token == "cmd")
      modifier = &super;
    if (modifier != nullptr) {
      if (last) {
        result.error =
            "ShortcutChordNoMainKeyRefused:chord=" + raw;
        return result;
      }
      if (*modifier) {
        result.error =
            "ShortcutChordDuplicateModifierRefused:chord=" + raw +
            ":modifier=" + token;
        return result;
      }
      *modifier = true;
      continue;
    }
    if (!last) {
      result.error = "ShortcutChordUnknownTokenRefused:chord=" +
                     raw + ":token=" + parts[i];
      return result;
    }
    // Main key: single letters/digits upper-case,
    // named keys in canonical capitalisation.
    if (parts[i].size() == 1) {
      char c = parts[i][0];
      if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
      main_key = std::string(1, c);
    } else {
      const char* named[] = {"Delete", "Escape", "Space", "Tab",
                             "Enter",  "Up",     "Down",  "Left",
                             "Right",  "Home",   "End",   "PageUp",
                             "PageDown", "Backspace"};
      for (const char* name : named)
        if (token == detail::lower(name)) main_key = name;
      if (main_key.empty() && token.size() >= 2 &&
          token[0] == 'f') {
        int number = 0;
        if (detail::parse_int(token.substr(1), &number) &&
            number >= 1 && number <= 12)
          main_key = "F" + std::to_string(number);
      }
    }
    if (!detail::main_key_ok(main_key)) {
      result.error = "ShortcutChordUnknownKeyRefused:chord=" +
                     raw + ":key=" + parts[i];
      return result;
    }
  }
  std::string chord;
  if (ctrl) chord += "Ctrl+";
  if (alt) chord += "Alt+";
  if (shift) chord += "Shift+";
  if (super) chord += "Super+";
  chord += main_key;
  const char* reserved[] = {"Alt+F4", "Ctrl+Alt+Delete",
                            "Super+L", "Ctrl+Shift+Escape"};
  for (const char* name : reserved)
    if (chord == name) {
      result.error =
          "ShortcutReservedChordRefused:chord=" + chord;
      return result;
    }
  result.chord = chord;
  return result;
}

inline bool contexts_collide(ShortcutContext a,
                             ShortcutContext b) {
  return a == b || a == ShortcutContext::Global ||
         b == ShortcutContext::Global;
}

inline std::string validate_entry(const ShortcutEntry& entry) {
  if (!detail::valid_id(entry.action_id))
    return "ShortcutActionIdInvalid:id=" + entry.action_id;
  if (entry.label.empty() ||
      entry.label.size() > kMaxLabelLength)
    return "ShortcutLabelInvalid:id=" + entry.action_id;
  if (!detail::valid_id(entry.panel_id))
    return "ShortcutPanelIdInvalid:id=" + entry.action_id +
           ":panel=" + entry.panel_id;
  const ChordResult normalized = normalize_chord(entry.chord);
  if (!normalized.ok())
    return normalized.error + ":action=" + entry.action_id;
  if (normalized.chord != entry.chord)
    return "ShortcutChordNotCanonicalRefused:id=" +
           entry.action_id + ":chord=" + entry.chord +
           ":canonical=" + normalized.chord;
  return "";
}

inline std::string validate_table(const ShortcutTable& table) {
  if (table.dispatched)
    return "ShortcutDispatchedRefused:dispatched=true"
           ":real_window=NOT_VERIFIED";
  if (table.shortcuts.empty())
    return "ShortcutTableEmptyRefused:shortcuts=0";
  if (table.shortcuts.size() > kMaxShortcuts)
    return "ShortcutTableTooLarge:shortcuts=" +
           std::to_string(table.shortcuts.size()) +
           ":max=" + std::to_string(kMaxShortcuts);
  for (const ShortcutEntry& entry : table.shortcuts) {
    const std::string error = validate_entry(entry);
    if (!error.empty()) return error;
  }
  for (std::size_t i = 0; i < table.shortcuts.size(); ++i) {
    for (std::size_t j = i + 1; j < table.shortcuts.size();
         ++j) {
      const ShortcutEntry& a = table.shortcuts[i];
      const ShortcutEntry& b = table.shortcuts[j];
      if (a.action_id == b.action_id)
        return "ShortcutDuplicateActionIdRefused:id=" +
               a.action_id;
      if (a.chord == b.chord &&
          contexts_collide(a.context, b.context))
        return "ShortcutConflictRefused:chord=" + a.chord +
               ":contexts=" + context_name(a.context) + "," +
               context_name(b.context) +
               ":actions=" + a.action_id + "," + b.action_id;
    }
  }
  return "";
}

// Deterministic order: context name, chord, action.
inline std::vector<ShortcutEntry> sorted_shortcuts(
    const ShortcutTable& table) {
  std::vector<ShortcutEntry> out = table.shortcuts;
  std::sort(out.begin(), out.end(),
            [](const ShortcutEntry& a, const ShortcutEntry& b) {
              const std::string ca = context_name(a.context);
              const std::string cb = context_name(b.context);
              if (ca != cb) return ca < cb;
              if (a.chord != b.chord) return a.chord < b.chord;
              return a.action_id < b.action_id;
            });
  return out;
}

struct QueryResult {
  std::string error;
  std::vector<ShortcutEntry> shortcuts;
  bool dispatched = false;
  bool ok() const { return error.empty(); }
};

inline QueryResult filter_by_context(const ShortcutTable& table,
                                     ShortcutContext context) {
  QueryResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  for (const ShortcutEntry& entry : sorted_shortcuts(table))
    if (entry.context == context) result.shortcuts.push_back(entry);
  return result;
}

inline QueryResult filter_by_panel(const ShortcutTable& table,
                                   const std::string& panel_id) {
  QueryResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  for (const ShortcutEntry& entry : sorted_shortcuts(table))
    if (entry.panel_id == panel_id)
      result.shortcuts.push_back(entry);
  return result;
}

struct LookupResult {
  std::string error;
  ShortcutEntry entry;
  bool found = false;
  bool dispatched = false;
  bool ok() const { return error.empty(); }
};

// Resolve a chord pressed in a context: an exact
// context binding wins over a global one. The chord
// is normalised first, so "shift+ctrl+s" resolves.
inline LookupResult lookup_shortcut(const ShortcutTable& table,
                                    const std::string& raw_chord,
                                    ShortcutContext context) {
  LookupResult result;
  const ChordResult normalized = normalize_chord(raw_chord);
  if (!normalized.ok()) {
    result.error = normalized.error;
    return result;
  }
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  const ShortcutEntry* global_match = nullptr;
  for (const ShortcutEntry& entry : table.shortcuts) {
    if (entry.chord != normalized.chord) continue;
    if (entry.context == context) {
      result.entry = entry;
      result.found = true;
      return result;
    }
    if (entry.context == ShortcutContext::Global)
      global_match = &entry;
  }
  if (global_match != nullptr) {
    result.entry = *global_match;
    result.found = true;
  }
  return result;
}

// Transactional: on any refusal (duplicate action,
// chord conflict, reserved chord) the table is
// left untouched. The chord is stored canonical.
inline std::string register_shortcut(ShortcutTable* table,
                                     ShortcutEntry entry) {
  if (table == nullptr)
    return "ShortcutNullRefused:register_shortcut";
  const ChordResult normalized = normalize_chord(entry.chord);
  if (!normalized.ok()) return normalized.error;
  entry.chord = normalized.chord;
  ShortcutTable candidate = *table;
  candidate.shortcuts.push_back(entry);
  const std::string error = validate_table(candidate);
  if (!error.empty()) return error;
  *table = candidate;
  return "";
}

inline ShortcutTable default_table() {
  ShortcutTable table;
  const auto add = [&table](const char* action, const char* label,
                            const char* chord,
                            ShortcutContext context,
                            const char* panel) {
    ShortcutEntry entry;
    entry.action_id = action;
    entry.label = label;
    entry.chord = chord;
    entry.context = context;
    entry.panel_id = panel;
    table.shortcuts.push_back(entry);
  };
  using X = ShortcutContext;
  add("save_scene", "Save scene", "Ctrl+S", X::Global, "shell");
  add("save_scene_as", "Save scene as", "Ctrl+Shift+S",
      X::Global, "shell");
  add("open_scene", "Open scene", "Ctrl+O", X::Global, "shell");
  add("new_scene", "New scene", "Ctrl+N", X::Global, "shell");
  add("undo", "Undo", "Ctrl+Z", X::Global, "shell");
  add("redo", "Redo", "Ctrl+Y", X::Global, "shell");
  add("redo_alt", "Redo alternate", "Ctrl+Shift+Z", X::Global,
      "shell");
  add("play_in_editor", "Play in editor", "Alt+P", X::Global,
      "shell");
  add("stop_play", "Stop play", "Escape", X::Global, "shell");
  add("command_palette", "Command palette", "Ctrl+Shift+P",
      X::Global, "actions");
  add("toggle_console", "Toggle console log", "Ctrl+Alt+L",
      X::Global, "console_log");
  add("gizmo_move", "Gizmo move", "W", X::Viewport,
      "viewport_scene");
  add("gizmo_rotate", "Gizmo rotate", "E", X::Viewport,
      "viewport_scene");
  add("gizmo_scale", "Gizmo scale", "R", X::Viewport,
      "viewport_scene");
  add("focus_selection", "Focus selection", "F", X::Viewport,
      "viewport_camera");
  add("delete_actor", "Delete actor", "Delete", X::Viewport,
      "outliner_drag");
  add("duplicate_actor", "Duplicate actor", "Ctrl+D",
      X::Viewport, "outliner_drag");
  add("select_all_actors", "Select all actors", "Ctrl+A",
      X::Viewport, "selection_details");
  add("rename_actor", "Rename actor", "F2", X::Outliner,
      "outliner_drag");
  add("delete_outliner", "Delete from outliner", "Delete",
      X::Outliner, "outliner_drag");
  add("search_content", "Search content", "Ctrl+F",
      X::ContentBrowser, "content_import");
  add("import_content", "Import content", "Ctrl+I",
      X::ContentBrowser, "content_import");
  add("add_node", "Add node", "Tab", X::NodeGraph, "node_graph");
  add("compile_graph", "Compile graph", "F7", X::NodeGraph,
      "node_graph");
  add("sequencer_play", "Sequencer play pause", "Space",
      X::Sequencer, "sequencer");
  add("sequencer_keyframe", "Add keyframe", "Enter",
      X::Sequencer, "sequencer");
  add("select_all_text", "Select all text", "Ctrl+A", X::TextEdit,
      "text_font");
  add("find_in_text", "Find in text", "Ctrl+F", X::TextEdit,
      "text_font");
  add("reset_details", "Reset details field", "Ctrl+R",
      X::Details, "details_writeback");
  return table;
}

struct ShortcutReport {
  std::string error;
  std::size_t shortcut_count = 0;
  std::size_t context_count = 0;
  std::size_t global_count = 0;
  bool dispatched = false;
  bool ok() const { return error.empty(); }
};

inline ShortcutReport report_table(const ShortcutTable& table) {
  ShortcutReport report;
  report.error = validate_table(table);
  if (!report.error.empty()) return report;
  report.shortcut_count = table.shortcuts.size();
  for (ShortcutContext context : kAllContexts)
    if (!filter_by_context(table, context).shortcuts.empty())
      ++report.context_count;
  report.global_count =
      filter_by_context(table, ShortcutContext::Global)
          .shortcuts.size();
  return report;
}

// Dispatching a real key press is outside the data
// layer and is refused by name.
inline std::string dispatch_shortcut(
    const ShortcutTable& table, const std::string& raw_chord,
    ShortcutContext context) {
  const LookupResult lookup =
      lookup_shortcut(table, raw_chord, context);
  return "ShortcutDispatchRefused:chord=" + raw_chord +
         ":context=" + context_name(context) +
         ":action=" +
         (lookup.found ? lookup.entry.action_id
                       : std::string("none")) +
         ":dispatched=false"
         ":real_window=NOT_VERIFIED";
}

inline std::string describe_table(const ShortcutTable& table) {
  const ShortcutReport report = report_table(table);
  return "ShortcutTable shortcuts=" +
         std::to_string(report.shortcut_count) +
         " contexts=" + std::to_string(report.context_count) +
         " global=" + std::to_string(report.global_count) +
         " dispatched=false"
         " real_window=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, entries in sorted order, fields in
// fixed order. Same table always serializes to the
// same bytes; deserialize is strict about structure
// (conflicts included) and transactional.

namespace detail {
inline bool context_from(const std::string& name,
                         ShortcutContext* out) {
  for (ShortcutContext context : kAllContexts)
    if (name == context_name(context)) {
      *out = context;
      return true;
    }
  return false;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool dispatched = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_table(const ShortcutTable& table) {
  SerializeResult result;
  result.error = validate_table(table);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "shortcuts73-table v1\n";
  out += "dispatched=false\n";
  out += "count=" + std::to_string(table.shortcuts.size()) + "\n";
  for (const ShortcutEntry& entry : sorted_shortcuts(table)) {
    out += "shortcut action=" + detail::escape(entry.action_id) +
           " label=" + detail::escape(entry.label) +
           " chord=" + detail::escape(entry.chord) +
           " context=" + context_name(entry.context) +
           " panel=" + detail::escape(entry.panel_id) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target table is left untouched.
inline std::string deserialize_table(const std::string& text,
                                     ShortcutTable* table) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("ShortcutDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  if (table == nullptr) return fail("null_target");
  if (lines.size() < 3 || lines[0] != "shortcuts73-table v1")
    return fail("header");
  cursor = 1;
  if (lines[1] != "dispatched=false") return fail("dispatched");
  cursor = 2;
  std::string count_text;
  if (!detail::field_value(detail::split_fields(lines[2]), 0,
                           "count", &count_text))
    return fail("count");
  int count = 0;
  if (!detail::parse_int(count_text, &count) || count < 1 ||
      count > static_cast<int>(kMaxShortcuts))
    return fail("count_range");
  if (lines.size() != 3 + static_cast<std::size_t>(count))
    return fail(lines.size() > 3 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  ShortcutTable candidate;
  for (int i = 0; i < count; ++i) {
    cursor = 3 + static_cast<std::size_t>(i);
    const std::vector<std::string> fields =
        detail::split_fields(lines[cursor]);
    if (fields.size() != 6 || fields[0] != "shortcut")
      return fail("shortcut_fields");
    std::string raw[5];
    const char* keys[5] = {"action", "label", "chord", "context",
                           "panel"};
    for (int k = 0; k < 5; ++k)
      if (!detail::field_value(fields, k + 1, keys[k], &raw[k]))
        return fail(keys[k]);
    ShortcutEntry entry;
    if (!detail::unescape(raw[0], &entry.action_id) ||
        !detail::unescape(raw[1], &entry.label) ||
        !detail::unescape(raw[2], &entry.chord) ||
        !detail::context_from(raw[3], &entry.context) ||
        !detail::unescape(raw[4], &entry.panel_id))
      return fail("shortcut_values");
    candidate.shortcuts.push_back(entry);
  }
  const std::string error = validate_table(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *table = candidate;
  return "";
}

}  // namespace wf::editor::shortcuts73
