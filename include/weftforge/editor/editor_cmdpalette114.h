#pragma once

// Shuttleforge editor, 114th cut B group
// (2026-12-27): editor command palette data
// layer + headless render. The shortcut master
// table has carried a "command_palette" action
// since the 73rd cut (Ctrl+Shift+P, global), but
// its dispatch93 backend only opens the actions
// panel -- "no palette overlay backend" -- and
// EditorApp says the same. This layer is that
// backend's data half:
//
//   1. Command source aggregation. One catalog
//      gathers three sources, reusing each
//      subsystem's own truth instead of a
//      parallel list: actions (the shortcuts73
//      table as rebound in settings110, merged
//      with the actions54 menu descriptors --
//      menu path, enable condition -- where the
//      ids meet; actions54-only menu actions are
//      included too), panels (the registry73
//      app registry, 66 panels with the settings
//      panel, open/focus = set visible), and
//      settings switches (theme dark/light/high
//      contrast, language en/zh-CN, DPI presets,
//      shortcut reset). Titles carry en + zh:
//      panel and menu-item zh come from the
//      i18n106 app table, setting zh is authored
//      here. The palette's own command_palette
//      action is excluded by name (a palette
//      cannot open itself from inside).
//   2. Fuzzy search: codepoint subsequence
//      matching (UTF-8 decoded, ASCII folded)
//      over en title, zh title, id, keywords and
//      detail, integer scoring (consecutive /
//      word-start / substring / prefix bonuses,
//      gap and length penalties), deterministic
//      sort (score, kind, title, id). Chinese
//      copy is searchable as-is. An empty (or
//      whitespace-only) query is named handling,
//      not a refusal: the whole catalog in
//      catalog order, score 0, empty_query=true.
//      Invalid UTF-8 and over-long queries are
//      refused by name.
//   3. Keyboard state machine: open / close /
//      toggle, query edit resets selection to
//      the first hit, Up/Down move with
//      wrap-around (named: kWrapAround=true,
//      moving past either end wraps to the
//      other), Enter executes the selection,
//      Escape closes and clears. Chord check:
//      Ctrl+Shift+P is already registered to
//      command_palette in the master table, so
//      it is the primary toggle and needs no
//      table change; Ctrl+P is unbound in the
//      default table and is accepted as an alias
//      by the state machine but is NOT
//      registered in the master table here --
//      registering it needs a dispatch93
//      coverage entry plus EditorApp key polling
//      (the mounting step, not this cut). If a
//      rebind gave either chord to another
//      action, the check names the holder and
//      toggling through that chord is refused.
//   4. Execution dispatch to the existing
//      backends: actions with dispatch93
//      coverage go through the ShortcutHost93
//      seam (EditorApp in the app, a recording
//      fake in tests; the native-ImGui
//      select-all-text action is refused by
//      name -- it needs a focused text field),
//      actions54-only menu actions go through
//      ActionRegistry::execute with its enable
//      conditions, panels go through
//      settings110::set_panel_visible110 and
//      settings through the settings110 setters,
//      all transactional: an illegal command is
//      refused by name with settings, selection
//      and open state untouched. A refused
//      Enter keeps the palette open with the
//      refusal named; a successful Enter closes.
//   5. Headless ImGui render: search box plus
//      result rows with the selection
//      highlighted, drawn by the same body code
//      a mounted overlay would use, in a
//      display-less context with the current
//      theme (render_palette_frame114), or
//      inside a caller frame on the UiContext
//      CJK atlas for zh evidence.
//
// Honest gaps at this cut (not done here, not
// claimed): the palette is not mounted in
// EditorApp (Ctrl+Shift+P still opens the
// actions panel there; no overlay window, no
// real key polling, Ctrl+P not registered in
// the master table), real window / real click
// / real key press / GPU upload are
// NOT_VERIFIED (injected state only), and the
// setting zh titles authored here contain
// codepoints outside the i18n106 app table, so
// they are not in the UiContext CJK atlas yet
// (searchable in the data layer; zh evidence
// renders i18n106 copy). A3 is not authorised
// and is not done here
// (a3_online_authorized=false); no AiPolicy is
// widened; no claim of surpassing UE is made.
// Including this header needs the vendored
// ImGui include path; only .cpp files and tests
// include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_actions54.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_theme109.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::cmdpalette114 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealKeyPressVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = false;
inline constexpr bool kCtrlPRegisteredInTable = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

// Named navigation rule: Up/Down wrap around.
inline constexpr bool kWrapAround = true;
inline constexpr std::size_t kMaxQueryCodepoints = 64;
inline constexpr std::size_t kMaxCommands = 512;
inline constexpr const char* kPrimaryChord = "Ctrl+Shift+P";
inline constexpr const char* kAliasChord = "Ctrl+P";
inline constexpr const char* kSelfActionId = "command_palette";
// 115th cut: Ctrl+P alias action registered in
// the app table; excluded from the catalog too.
inline constexpr const char* kAliasActionId =
    "command_palette_alias";

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("CmdPalette114:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Catalog --------------------------------------
enum class CommandKind { Action, Panel, Setting };

inline const char* command_kind_name(CommandKind kind) {
  switch (kind) {
    case CommandKind::Action: return "action";
    case CommandKind::Panel: return "panel";
    case CommandKind::Setting: return "setting";
  }
  return "unknown";
}

enum class SettingOp {
  None,
  Theme,
  Language,
  DpiMilli,
  ResetShortcuts
};

struct Command114 {
  // Unique: "action:<id>" / "panel:<id>" /
  // "setting:<op>:<value>".
  std::string command_id;
  CommandKind kind = CommandKind::Action;
  // Action id / panel id / setting op name.
  std::string target_id;
  std::string title_en;
  std::string title_zh;  // "" = no zh copy (en shown)
  // Chord + context / category + visibility /
  // current value marker source, for display.
  std::string detail;
  std::string keywords;
  SettingOp setting_op = SettingOp::None;
  // Theme name / language tag / dpi milli text.
  std::string setting_value;
  bool operator==(const Command114& other) const {
    return command_id == other.command_id &&
           kind == other.kind &&
           target_id == other.target_id &&
           title_en == other.title_en &&
           title_zh == other.title_zh &&
           detail == other.detail &&
           keywords == other.keywords &&
           setting_op == other.setting_op &&
           setting_value == other.setting_value;
  }
};

struct Catalog114 {
  std::string error;
  std::vector<Command114> commands;
  std::size_t action_count = 0;
  std::size_t panel_count = 0;
  std::size_t setting_count = 0;
  // command_palette itself, excluded by name.
  std::size_t excluded_self = 0;
  bool ok() const { return error.empty(); }
  const Command114* find(const std::string& command_id) const {
    for (const Command114& command : commands)
      if (command.command_id == command_id) return &command;
    return nullptr;
  }
};

namespace detail {
inline std::string zh_of(const i18n106::Table& table,
                         const std::string& key) {
  const i18n106::Entry* entry = table.find(key);
  return entry == nullptr ? std::string() : entry->zh;
}
inline bool command_less(const Command114& a,
                         const Command114& b) {
  if (a.kind != b.kind)
    return static_cast<int>(a.kind) <
           static_cast<int>(b.kind);
  return a.command_id < b.command_id;
}
}  // namespace detail

// Aggregate the three command sources. The
// registry is the panel truth (app registry,
// 66), settings carries the rebound shortcut
// table and current visibility/values, the i18n
// table carries zh titles. Any invalid input is
// refused by name with an empty catalog.
inline Catalog114 build_catalog114(
    const registry73::PanelRegistry& registry,
    const settings110::EditorSettings110& settings,
    const i18n106::Table& table) {
  Catalog114 out;
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = detail::err("SettingsRefused", valid);
    return out;
  }
  const std::string table_error =
      i18n106::validate_table(table);
  if (!table_error.empty()) {
    out.error = detail::err("I18nTableRefused", table_error);
    return out;
  }
  std::vector<Command114> commands;

  // Actions: shortcuts73 rows (as rebound) merged
  // with actions54 descriptors, then actions54-
  // only menu actions.
  const std::vector<actions54::ActionDesc> descs =
      actions54::builtin_action_descs();
  for (const shortcuts73::ShortcutEntry& entry :
       shortcuts73::sorted_shortcuts(settings.shortcuts)) {
    if (entry.action_id == kSelfActionId ||
        entry.action_id == kAliasActionId) {
      ++out.excluded_self;
      continue;
    }
    Command114 command;
    command.command_id = "action:" + entry.action_id;
    command.kind = CommandKind::Action;
    command.target_id = entry.action_id;
    command.title_en = entry.label;
    command.title_zh =
        detail::zh_of(table, "menu_item." + entry.action_id);
    command.detail = entry.chord + " " +
                     shortcuts73::context_name(entry.context);
    command.keywords = entry.action_id + " " + entry.panel_id;
    for (const actions54::ActionDesc& desc : descs) {
      if (desc.id != entry.action_id) continue;
      command.title_en = desc.label;
      command.detail =
          entry.chord + " " + desc.menu_path;
      command.keywords += " " + desc.menu_path;
    }
    commands.push_back(std::move(command));
  }
  for (const actions54::ActionDesc& desc : descs) {
    bool in_table = false;
    for (const shortcuts73::ShortcutEntry& entry :
         settings.shortcuts.shortcuts)
      if (entry.action_id == desc.id) in_table = true;
    if (in_table) continue;
    Command114 command;
    command.command_id = "action:" + desc.id;
    command.kind = CommandKind::Action;
    command.target_id = desc.id;
    command.title_en = desc.label;
    command.title_zh =
        detail::zh_of(table, "menu_item." + desc.id);
    command.detail = desc.shortcut.empty()
                         ? desc.menu_path
                         : desc.shortcut + " " + desc.menu_path;
    command.keywords = desc.id + " " + desc.menu_path;
    commands.push_back(std::move(command));
  }

  // Panels: open/focus = set visible.
  for (const registry73::PanelEntry& entry :
       registry73::sorted_panels(registry)) {
    Command114 command;
    command.command_id = "panel:" + entry.panel_id;
    command.kind = CommandKind::Panel;
    command.target_id = entry.panel_id;
    command.title_en = "Open panel: " + entry.title;
    const std::string zh =
        detail::zh_of(table, "panel." + entry.panel_id);
    command.title_zh = zh.empty() ? std::string()
                                  : "打开面板：" + zh;
    command.detail =
        std::string(registry73::panel_category_name(
            entry.category)) +
        (window75::is_visible(settings.visibility,
                              entry.panel_id)
             ? " visible"
             : " hidden");
    command.keywords = entry.panel_id + " " + entry.title +
                       " " + entry.keywords;
    commands.push_back(std::move(command));
  }

  // Settings switches.
  const theme108::ThemeId theme_ids[3] = {
      theme108::ThemeId::Dark, theme108::ThemeId::Light,
      theme108::ThemeId::HighContrast};
  const char* theme_en[3] = {"Theme: Dark", "Theme: Light",
                             "Theme: High Contrast"};
  const char* theme_zh[3] = {"主题：深色", "主题：浅色",
                             "主题：高对比度"};
  for (int i = 0; i < 3; ++i) {
    Command114 command;
    command.setting_op = SettingOp::Theme;
    command.setting_value = theme108::theme_id_name(theme_ids[i]);
    command.command_id = "setting:theme:" + command.setting_value;
    command.kind = CommandKind::Setting;
    command.target_id = "theme";
    command.title_en = theme_en[i];
    command.title_zh = theme_zh[i];
    command.detail =
        settings.theme.current == theme_ids[i] ? "current" : "";
    command.keywords = "theme appearance color";
    commands.push_back(std::move(command));
  }
  const i18n106::Language languages[2] = {
      i18n106::Language::En, i18n106::Language::ZhCn};
  const char* language_en[2] = {"Language: English (en)",
                                "Language: Chinese (zh-CN)"};
  const char* language_zh[2] = {"语言：英文 (en)",
                                "语言：中文 (zh-CN)"};
  for (int i = 0; i < 2; ++i) {
    Command114 command;
    command.setting_op = SettingOp::Language;
    command.setting_value =
        i18n106::language_tag(languages[i]);
    command.command_id =
        "setting:language:" + command.setting_value;
    command.kind = CommandKind::Setting;
    command.target_id = "language";
    command.title_en = language_en[i];
    command.title_zh = language_zh[i];
    command.detail =
        settings.language.current == languages[i] ? "current"
                                                  : "";
    command.keywords = "language locale i18n";
    commands.push_back(std::move(command));
  }
  const int dpi_presets[5] = {750, 1000, 1250, 1500, 2000};
  for (int i = 0; i < 5; ++i) {
    const int milli = dpi_presets[i];
    const std::string percent =
        std::to_string(milli / 10) + "%";
    Command114 command;
    command.setting_op = SettingOp::DpiMilli;
    command.setting_value = std::to_string(milli);
    command.command_id =
        "setting:dpi_milli:" + command.setting_value;
    command.kind = CommandKind::Setting;
    command.target_id = "dpi_milli";
    command.title_en = "DPI scale: " + percent;
    command.title_zh = "DPI 缩放：" + percent;
    command.detail =
        settings.dpi_milli == milli ? "current" : "";
    command.keywords = "dpi scale display zoom";
    commands.push_back(std::move(command));
  }
  {
    Command114 command;
    command.setting_op = SettingOp::ResetShortcuts;
    command.command_id = "setting:reset_shortcuts";
    command.kind = CommandKind::Setting;
    command.target_id = "reset_shortcuts";
    command.title_en = "Reset shortcuts to defaults";
    command.title_zh = "重置快捷键";
    command.keywords = "shortcut keybinding reset defaults";
    commands.push_back(std::move(command));
  }

  std::sort(commands.begin(), commands.end(),
            detail::command_less);
  if (commands.size() > kMaxCommands) {
    out.error = detail::err(
        "CatalogTooLargeRefused",
        "commands=" + std::to_string(commands.size()) +
            " max=" + std::to_string(kMaxCommands));
    return out;
  }
  for (std::size_t i = 0; i < commands.size(); ++i) {
    if (commands[i].title_en.empty()) {
      out.error = detail::err("CommandTitleEmptyRefused",
                              "id=" + commands[i].command_id);
      return out;
    }
    if (i > 0 && commands[i - 1].command_id ==
                     commands[i].command_id) {
      out.error = detail::err("CommandDuplicateRefused",
                              "id=" + commands[i].command_id);
      return out;
    }
    switch (commands[i].kind) {
      case CommandKind::Action: ++out.action_count; break;
      case CommandKind::Panel: ++out.panel_count; break;
      case CommandKind::Setting: ++out.setting_count; break;
    }
  }
  out.commands = std::move(commands);
  return out;
}

// App-default catalog: 66-panel registry, app
// settings defaults, app i18n table.
inline Catalog114 default_catalog114() {
  return build_catalog114(settings111::app_registry111(),
                          settings111::default_app_settings111(),
                          settings111::app_i18n_table111());
}

// ---- Fuzzy search ---------------------------------
namespace detail {
// Strict UTF-8 decode; "" or a named refusal.
inline std::string decode_utf8_114(
    const std::string& text,
    std::vector<std::uint32_t>* out) {
  out->clear();
  std::size_t i = 0;
  while (i < text.size()) {
    const unsigned char lead =
        static_cast<unsigned char>(text[i]);
    std::uint32_t cp = 0;
    std::size_t length = 0;
    if (lead < 0x80) {
      cp = lead;
      length = 1;
    } else if ((lead & 0xE0) == 0xC0) {
      cp = lead & 0x1F;
      length = 2;
    } else if ((lead & 0xF0) == 0xE0) {
      cp = lead & 0x0F;
      length = 3;
    } else if ((lead & 0xF8) == 0xF0) {
      cp = lead & 0x07;
      length = 4;
    } else {
      return err("QueryUtf8Refused",
                 "byte=" + std::to_string(i));
    }
    if (i + length > text.size())
      return err("QueryUtf8Refused",
                 "truncated_at=" + std::to_string(i));
    for (std::size_t k = 1; k < length; ++k) {
      const unsigned char next =
          static_cast<unsigned char>(text[i + k]);
      if ((next & 0xC0) != 0x80)
        return err("QueryUtf8Refused",
                   "byte=" + std::to_string(i + k));
      cp = (cp << 6) | (next & 0x3F);
    }
    const bool overlong =
        (length == 2 && cp < 0x80) ||
        (length == 3 && cp < 0x800) ||
        (length == 4 && cp < 0x10000);
    if (overlong || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF))
      return err("QueryUtf8Refused",
                 "codepoint=" + std::to_string(cp));
    if (cp >= 'A' && cp <= 'Z') cp += 'a' - 'A';
    out->push_back(cp);
    i += length;
  }
  return "";
}

inline bool word_boundary(std::uint32_t prev) {
  return prev == ' ' || prev == '_' || prev == '-' ||
         prev == '/' || prev == ':' || prev == '.';
}

// Subsequence score of query in one field, or
// -1 when the query is not a subsequence.
// Greedy earliest match; bonuses for consecutive
// runs, word starts, exact substring and prefix.
inline int field_score(const std::vector<std::uint32_t>& query,
                       const std::string& field) {
  if (field.empty()) return -1;
  std::vector<std::uint32_t> text;
  if (!decode_utf8_114(field, &text).empty()) return -1;
  std::size_t at = 0;
  int score = 0;
  std::size_t first = text.size();
  std::size_t last = 0;
  std::size_t previous = text.size();
  for (std::size_t q = 0; q < query.size(); ++q) {
    bool found = false;
    while (at < text.size()) {
      if (text[at] == query[q]) {
        found = true;
        break;
      }
      ++at;
    }
    if (!found) return -1;
    if (q == 0) first = at;
    last = at;
    score += 10;
    if (q > 0 && at == previous + 1) score += 15;
    if (at == 0 || word_boundary(text[at - 1])) score += 20;
    previous = at;
    ++at;
  }
  // Consecutive-run bonus from the matched span.
  const std::size_t span = last - first + 1;
  if (span == query.size()) score += 50;  // substring
  if (first == 0) score += 30;            // prefix
  score -= static_cast<int>(span - query.size());  // gaps
  score -= static_cast<int>(text.size() - query.size());
  return score < 1 ? 1 : score;  // matched, never negative
}
}  // namespace detail

struct ScoredCommand114 {
  std::string command_id;
  int score = 0;
};

struct SearchResult114 {
  std::string error;
  std::vector<ScoredCommand114> hits;
  std::size_t total_matches = 0;
  bool empty_query = false;
  bool ok() const { return error.empty(); }
};

// Fuzzy search over the catalog. Empty or
// whitespace-only query: whole catalog in
// catalog order, score 0, empty_query=true
// (named handling). limit 0 = no limit.
inline SearchResult114 search114(const Catalog114& catalog,
                                 const std::string& query,
                                 std::size_t limit = 0) {
  SearchResult114 out;
  if (!catalog.ok()) {
    out.error = detail::err("CatalogRefused", catalog.error);
    return out;
  }
  std::vector<std::uint32_t> cps;
  const std::string decode_error =
      detail::decode_utf8_114(query, &cps);
  if (!decode_error.empty()) {
    out.error = decode_error;
    return out;
  }
  std::vector<std::uint32_t> trimmed;
  for (std::uint32_t cp : cps)
    if (cp != ' ' && cp != '\t') trimmed.push_back(cp);
  if (trimmed.empty()) {
    out.empty_query = true;
    out.total_matches = catalog.commands.size();
    for (const Command114& command : catalog.commands) {
      if (limit > 0 && out.hits.size() >= limit) break;
      ScoredCommand114 hit;
      hit.command_id = command.command_id;
      hit.score = 0;
      out.hits.push_back(std::move(hit));
    }
    return out;
  }
  if (trimmed.size() > kMaxQueryCodepoints) {
    out.error = detail::err(
        "QueryTooLongRefused",
        "codepoints=" + std::to_string(trimmed.size()) +
            " max=" + std::to_string(kMaxQueryCodepoints));
    return out;
  }
  struct Ranked {
    ScoredCommand114 hit;
    CommandKind kind = CommandKind::Action;
    std::string title_en;
  };
  std::vector<Ranked> ranked;
  for (const Command114& command : catalog.commands) {
    int best = -1;
    best = std::max(best,
                    detail::field_score(trimmed,
                                        command.title_en));
    best = std::max(best,
                    detail::field_score(trimmed,
                                        command.title_zh));
    best = std::max(
        best, detail::field_score(trimmed, command.command_id));
    best = std::max(
        best, detail::field_score(trimmed, command.keywords));
    best = std::max(
        best, detail::field_score(trimmed, command.detail));
    if (best < 0) continue;
    Ranked entry;
    entry.hit.command_id = command.command_id;
    entry.hit.score = best;
    entry.kind = command.kind;
    entry.title_en = command.title_en;
    ranked.push_back(std::move(entry));
  }
  std::sort(ranked.begin(), ranked.end(),
            [](const Ranked& a, const Ranked& b) {
              if (a.hit.score != b.hit.score)
                return a.hit.score > b.hit.score;
              if (a.kind != b.kind)
                return static_cast<int>(a.kind) <
                       static_cast<int>(b.kind);
              if (a.title_en != b.title_en)
                return a.title_en < b.title_en;
              return a.hit.command_id < b.hit.command_id;
            });
  out.total_matches = ranked.size();
  for (Ranked& entry : ranked) {
    if (limit > 0 && out.hits.size() >= limit) break;
    out.hits.push_back(std::move(entry.hit));
  }
  return out;
}

// ---- Chord conflict check -------------------------
struct ChordCheck114 {
  std::string error;
  std::string primary_chord = kPrimaryChord;
  std::string primary_holder;  // action id or ""
  bool primary_is_palette = false;
  std::string alias_chord = kAliasChord;
  std::string alias_holder;
  bool alias_free = false;
  // 115th cut: Ctrl+P already registered to the
  // palette alias in the app table.
  bool alias_is_palette = false;
  // Dry-run: registering Ctrl+P for the palette
  // on a copy of the table would succeed.
  bool alias_registrable = false;
  std::string alias_register_error;
  bool ok() const { return error.empty(); }
};

inline ChordCheck114 check_chords114(
    const shortcuts73::ShortcutTable& table) {
  ChordCheck114 out;
  const std::string valid = shortcuts73::validate_table(table);
  if (!valid.empty()) {
    out.error = detail::err("ShortcutTableRefused", valid);
    return out;
  }
  const shortcuts73::LookupResult primary =
      shortcuts73::lookup_shortcut(
          table, kPrimaryChord,
          shortcuts73::ShortcutContext::Global);
  if (primary.found) out.primary_holder = primary.entry.action_id;
  out.primary_is_palette =
      out.primary_holder == kSelfActionId;
  const shortcuts73::LookupResult alias =
      shortcuts73::lookup_shortcut(
          table, kAliasChord,
          shortcuts73::ShortcutContext::Global);
  if (alias.found) out.alias_holder = alias.entry.action_id;
  out.alias_free = !alias.found;
  out.alias_is_palette = out.alias_holder == kAliasActionId;
  if (out.alias_is_palette) {
    // Already registered (115th cut app table):
    // registrable in the sense the toggle works.
    out.alias_registrable = true;
    return out;
  }
  shortcuts73::ShortcutTable copy = table;
  shortcuts73::ShortcutEntry entry;
  entry.action_id = "command_palette_alias";
  entry.label = "Command palette (Ctrl+P alias)";
  entry.chord = kAliasChord;
  entry.context = shortcuts73::ShortcutContext::Global;
  entry.panel_id = "actions";
  out.alias_register_error =
      shortcuts73::register_shortcut(&copy, entry);
  out.alias_registrable = out.alias_register_error.empty();
  return out;
}

// ---- Execution dispatch ---------------------------
struct Backends114 {
  // dispatch93 host seam (EditorApp / fake).
  dispatch93::ShortcutHost93* host = nullptr;
  // actions54 registry for menu-only actions.
  const actions54::ActionRegistry* actions = nullptr;
  actions54::ActionContext action_context;
  // Settings model for panel/setting commands.
  settings110::EditorSettings110* settings = nullptr;
  // Registry the settings validate against.
  registry73::PanelRegistry registry =
      settings111::app_registry111();
};

struct ExecuteResult114 {
  std::string error;
  std::string command_id;
  CommandKind kind = CommandKind::Action;
  std::string outcome;  // executed / already_visible / ...
  std::uint64_t revision_before = 0;
  std::uint64_t revision_after = 0;
  bool ok() const { return error.empty(); }
};

inline ExecuteResult114 execute114(const Catalog114& catalog,
                                   const std::string& command_id,
                                   Backends114* backends) {
  ExecuteResult114 out;
  out.command_id = command_id;
  if (backends == nullptr) {
    out.error = detail::err("NullTarget", "execute114");
    return out;
  }
  if (!catalog.ok()) {
    out.error = detail::err("CatalogRefused", catalog.error);
    return out;
  }
  const Command114* command = catalog.find(command_id);
  if (command == nullptr) {
    out.error =
        detail::err("CommandUnknownRefused", "id=" + command_id);
    return out;
  }
  out.kind = command->kind;
  if (backends->settings != nullptr)
    out.revision_before = backends->settings->revision;
  out.revision_after = out.revision_before;

  if (command->kind == CommandKind::Action) {
    const dispatch93::CoverageEntry93* coverage =
        dispatch93::coverage_for(command->target_id);
    if (coverage != nullptr) {
      if (coverage->backend ==
          dispatch93::DispatchBackend::NativeImGui) {
        out.error = detail::err(
            "NativeImGuiRefused",
            "action=" + command->target_id +
                " reason=needs_focused_text_field");
        return out;
      }
      if (coverage->backend ==
          dispatch93::DispatchBackend::NoBackendRefused) {
        out.error = detail::err(
            "NoBackendRefused",
            "action=" + command->target_id);
        return out;
      }
      if (backends->host == nullptr) {
        out.error = detail::err(
            "HostNullRefused", "action=" + command->target_id);
        return out;
      }
      const dispatch93::DispatchResult93 hosted =
          backends->host->execute_shortcut_action(
              command->target_id);
      if (!hosted.executed()) {
        out.error = detail::err(
            "HostRefused",
            "action=" + command->target_id + " " +
                hosted.message);
        return out;
      }
      out.outcome = "executed";
      return out;
    }
    if (backends->actions != nullptr &&
        backends->actions->find(command->target_id) != nullptr) {
      const std::string error = backends->actions->execute(
          command->target_id, backends->action_context);
      if (!error.empty()) {
        out.error = detail::err(
            "ActionRefused",
            "action=" + command->target_id + " " + error);
        return out;
      }
      out.outcome = "executed";
      return out;
    }
    out.error = detail::err(
        "NoBackendRefused",
        "action=" + command->target_id +
            " reason=no_dispatch93_coverage_no_actions54");
    return out;
  }

  if (backends->settings == nullptr) {
    out.error = detail::err("SettingsNullRefused",
                            "id=" + command_id);
    return out;
  }
  settings110::EditorSettings110* settings = backends->settings;
  std::string error;
  if (command->kind == CommandKind::Panel) {
    const bool was_visible = window75::is_visible(
        settings->visibility, command->target_id);
    error = settings110::set_panel_visible110(
        settings, command->target_id, true, backends->registry);
    if (!error.empty()) {
      out.error = detail::err(
          "PanelRefused",
          "panel=" + command->target_id + " " + error);
      return out;
    }
    out.outcome = was_visible ? "already_visible" : "opened";
  } else {
    switch (command->setting_op) {
      case SettingOp::Theme:
        error = settings110::set_theme_by_name110(
            settings, command->setting_value,
            backends->registry);
        break;
      case SettingOp::Language:
        error = settings110::set_language_by_tag110(
            settings, command->setting_value,
            backends->registry);
        break;
      case SettingOp::DpiMilli: {
        int milli = 0;
        bool parsed = !command->setting_value.empty();
        for (char c : command->setting_value) {
          if (c < '0' || c > '9') parsed = false;
          if (parsed) milli = milli * 10 + (c - '0');
        }
        if (!parsed) {
          out.error = detail::err(
              "SettingValueRefused",
              "id=" + command_id +
                  " value=" + command->setting_value);
          return out;
        }
        error = settings110::set_dpi_milli110(
            settings, milli, backends->registry);
        break;
      }
      case SettingOp::ResetShortcuts:
        error = settings110::reset_shortcuts110(
            settings, backends->registry);
        break;
      case SettingOp::None:
        out.error = detail::err("SettingOpRefused",
                                "id=" + command_id);
        return out;
    }
    if (!error.empty()) {
      out.error = detail::err("SettingRefused",
                              "id=" + command_id + " " + error);
      return out;
    }
    out.outcome = "applied";
  }
  out.revision_after = settings->revision;
  return out;
}

// ---- Keyboard state machine -----------------------
enum class PaletteKey114 {
  Up,
  Down,
  Enter,
  Escape,
  TogglePrimary,  // Ctrl+Shift+P
  ToggleAlias,    // Ctrl+P
  Other
};

struct PaletteState114 {
  bool open = false;
  std::string query;
  std::vector<ScoredCommand114> hits;
  std::size_t total_matches = 0;
  bool empty_query = true;
  int selected = -1;  // index into hits, -1 = none
  std::uint64_t executed_count = 0;
  std::uint64_t refused_count = 0;
  std::string last_error;
  std::string last_executed;
  bool window_open = false;  // report only
};

struct KeyResult114 {
  std::string error;
  std::string action;  // opened/closed/moved/executed/...
  ExecuteResult114 executed;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline std::string refresh_hits114(PaletteState114* state,
                                   const Catalog114& catalog) {
  const SearchResult114 search = search114(catalog, state->query);
  if (!search.ok()) return search.error;
  state->hits = search.hits;
  state->total_matches = search.total_matches;
  state->empty_query = search.empty_query;
  state->selected = state->hits.empty() ? -1 : 0;
  return "";
}
}  // namespace detail

inline std::string open114(PaletteState114* state,
                           const Catalog114& catalog) {
  if (state == nullptr)
    return detail::err("NullTarget", "open114");
  if (!catalog.ok())
    return detail::err("CatalogRefused", catalog.error);
  PaletteState114 candidate = *state;
  candidate.open = true;
  candidate.query.clear();
  candidate.last_error.clear();
  const std::string error =
      detail::refresh_hits114(&candidate, catalog);
  if (!error.empty()) return error;
  *state = std::move(candidate);
  return "";
}

inline std::string close114(PaletteState114* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "close114");
  state->open = false;
  state->query.clear();
  state->hits.clear();
  state->total_matches = 0;
  state->empty_query = true;
  state->selected = -1;
  return "";
}

// Query edit: refused queries (invalid UTF-8 /
// too long) leave the state untouched.
inline std::string set_query114(PaletteState114* state,
                                const Catalog114& catalog,
                                const std::string& query) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_query114");
  if (!state->open)
    return detail::err("PaletteClosedRefused", "set_query114");
  PaletteState114 candidate = *state;
  candidate.query = query;
  const std::string error =
      detail::refresh_hits114(&candidate, catalog);
  if (!error.empty()) return error;
  candidate.last_error.clear();
  *state = std::move(candidate);
  return "";
}

// Move selection by delta with wrap-around
// (kWrapAround). No hits: named refusal,
// selection stays -1.
inline std::string move114(PaletteState114* state, int delta) {
  if (state == nullptr)
    return detail::err("NullTarget", "move114");
  if (!state->open)
    return detail::err("PaletteClosedRefused", "move114");
  if (state->hits.empty())
    return detail::err("NoSelectionRefused",
                       "reason=no_hits wrap=true");
  const int count = static_cast<int>(state->hits.size());
  int next = (state->selected + delta) % count;
  if (next < 0) next += count;
  state->selected = next;
  return "";
}

// One key through the state machine. Toggle
// chords consult the chord check: a chord held
// by another action refuses by name and the
// open state does not change. Enter executes
// through execute114; refusal keeps the palette
// open (selection unchanged), success closes.
inline KeyResult114 key114(PaletteState114* state,
                           const Catalog114& catalog,
                           const ChordCheck114& chords,
                           PaletteKey114 key,
                           Backends114* backends) {
  KeyResult114 out;
  if (state == nullptr) {
    out.error = detail::err("NullTarget", "key114");
    return out;
  }
  switch (key) {
    case PaletteKey114::TogglePrimary:
    case PaletteKey114::ToggleAlias: {
      const bool primary = key == PaletteKey114::TogglePrimary;
      if (!chords.ok()) {
        out.error = chords.error;
        return out;
      }
      const std::string holder =
          primary ? chords.primary_holder : chords.alias_holder;
      const bool ours =
          primary ? chords.primary_is_palette
                  : (chords.alias_free ||
                     chords.alias_is_palette);
      if (!ours) {
        out.error = detail::err(
            "ChordHeldRefused",
            std::string("chord=") +
                (primary ? kPrimaryChord : kAliasChord) +
                " held_by=" +
                (holder.empty() ? std::string("none") : holder));
        ++state->refused_count;
        state->last_error = out.error;
        return out;
      }
      if (state->open) {
        out.error = close114(state);
        out.action = "closed";
      } else {
        out.error = open114(state, catalog);
        out.action = "opened";
      }
      return out;
    }
    case PaletteKey114::Escape:
      if (!state->open) {
        out.action = "ignored_closed";
        return out;
      }
      out.error = close114(state);
      out.action = "closed";
      return out;
    case PaletteKey114::Up:
    case PaletteKey114::Down: {
      out.error =
          move114(state, key == PaletteKey114::Down ? 1 : -1);
      if (!out.error.empty()) {
        ++state->refused_count;
        state->last_error = out.error;
        return out;
      }
      out.action = "moved";
      return out;
    }
    case PaletteKey114::Enter: {
      if (!state->open) {
        out.error =
            detail::err("PaletteClosedRefused", "enter");
        return out;
      }
      if (state->selected < 0 ||
          state->selected >=
              static_cast<int>(state->hits.size())) {
        out.error = detail::err("NoSelectionRefused",
                                "reason=enter_without_hits");
        ++state->refused_count;
        state->last_error = out.error;
        return out;
      }
      const std::string command_id =
          state->hits[static_cast<std::size_t>(state->selected)]
              .command_id;
      out.executed = execute114(catalog, command_id, backends);
      if (!out.executed.ok()) {
        out.error = out.executed.error;
        ++state->refused_count;
        state->last_error = out.error;
        out.action = "refused_open";
        return out;
      }
      ++state->executed_count;
      state->last_executed = command_id;
      state->last_error.clear();
      close114(state);
      out.action = "executed_closed";
      return out;
    }
    case PaletteKey114::Other:
      out.action = "ignored";
      return out;
  }
  out.action = "ignored";
  return out;
}

inline std::string describe114(const Catalog114& catalog,
                               const PaletteState114& state) {
  return "CmdPalette114 commands=" +
         std::to_string(catalog.commands.size()) +
         " actions=" + std::to_string(catalog.action_count) +
         " panels=" + std::to_string(catalog.panel_count) +
         " settings=" + std::to_string(catalog.setting_count) +
         " excluded_self=" +
         std::to_string(catalog.excluded_self) +
         " open=" + (state.open ? "true" : "false") +
         " hits=" + std::to_string(state.hits.size()) +
         " selected=" + std::to_string(state.selected) +
         " wrap=true primary=" + kPrimaryChord +
         " alias=" + kAliasChord +
         " alias_registered=false"
         " mounted=false"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " real_key=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

// ---- Headless ImGui render ------------------------
struct PaletteProbe114 {
  std::string error;
  int rows_drawn = 0;
  int highlighted_rows = 0;
  int selected_row = -1;
  float search_x0 = 0.0f;
  float search_y0 = 0.0f;
  float search_x1 = 0.0f;
  float search_y1 = 0.0f;
  float selected_x0 = 0.0f;
  float selected_y0 = 0.0f;
  float selected_x1 = 0.0f;
  float selected_y1 = 0.0f;
  bool ok() const { return error.empty(); }
};

// Draw the palette body inside an already-begun
// ImGui window: search box (query text; typing
// is the state machine's set_query114, not
// claimed from real keys), result rows with the
// selection highlighted, kind tag + detail per
// row, footer hints. A row click only moves the
// selection; execution stays on Enter. Titles
// render in the settings language (zh when
// zh-CN and zh copy exists, en otherwise).
// Real window / click / key / GPU NOT_VERIFIED.
inline std::string render_palette_body114(
    PaletteState114* state, const Catalog114& catalog,
    const settings110::EditorSettings110& settings,
    PaletteProbe114* probe, int max_rows = 14) {
  PaletteProbe114 local;
  PaletteProbe114& out = probe != nullptr ? *probe : local;
  out = PaletteProbe114();
  if (state == nullptr) {
    out.error = detail::err("NullTarget", "render_palette_body114");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_palette_body114");
    return out.error;
  }
  if (!catalog.ok()) {
    out.error = detail::err("CatalogRefused", catalog.error);
    return out.error;
  }
  if (max_rows < 1 || max_rows > 64) {
    out.error = detail::err(
        "MaxRowsRefused",
        "max_rows=" + std::to_string(max_rows));
    return out.error;
  }
  const bool zh =
      settings.language.current == i18n106::Language::ZhCn;
  // 115th cut: overlay chrome follows the settings
  // language; zh copy is the authored palette copy
  // whose codepoints the UiContext atlas merges
  // (i18n106::authored_palette_zh_copy106).
  ImGui::TextUnformatted(zh ? "命令面板" : "Command Palette");
  ImGui::SameLine();
  ImGui::TextDisabled("%s / %s  %s=%d", kPrimaryChord,
                      kAliasChord, zh ? "结果" : "hits",
                      static_cast<int>(state->total_matches));
  char buffer[256];
  std::snprintf(buffer, sizeof(buffer), "%s",
                state->query.c_str());
  ImGui::SetNextItemWidth(-1.0f);
  ImGui::InputTextWithHint(
      "##cmdpalette114_query",
      zh ? "输入命令搜索" : "Type a command...", buffer,
      sizeof(buffer));
  out.search_x0 = ImGui::GetItemRectMin().x;
  out.search_y0 = ImGui::GetItemRectMin().y;
  out.search_x1 = ImGui::GetItemRectMax().x;
  out.search_y1 = ImGui::GetItemRectMax().y;
  ImGui::Separator();
  const int rows = std::min(
      max_rows, static_cast<int>(state->hits.size()));
  // Keep the selection inside the drawn window.
  int first = 0;
  if (state->selected >= rows)
    first = state->selected - rows + 1;
  for (int i = 0; i < rows; ++i) {
    const int index = first + i;
    const ScoredCommand114& hit =
        state->hits[static_cast<std::size_t>(index)];
    const Command114* command = catalog.find(hit.command_id);
    if (command == nullptr) continue;
    const std::string title =
        (zh && !command->title_zh.empty()) ? command->title_zh
                                           : command->title_en;
    const char* kind_tag = command_kind_name(command->kind);
    if (zh) {
      kind_tag = command->kind == CommandKind::Action
                     ? "动作"
                     : command->kind == CommandKind::Panel
                           ? "面板"
                           : "设置";
    }
    const std::string label =
        std::string("[") + kind_tag + "] " + title +
        "###cmdpalette114_" + std::to_string(index);
    const bool selected = index == state->selected;
    if (ImGui::Selectable(label.c_str(), selected) &&
        state->open)
      state->selected = index;
    if (selected) {
      ++out.highlighted_rows;
      out.selected_row = index;
      out.selected_x0 = ImGui::GetItemRectMin().x;
      out.selected_y0 = ImGui::GetItemRectMin().y;
      out.selected_x1 = ImGui::GetItemRectMax().x;
      out.selected_y1 = ImGui::GetItemRectMax().y;
    }
    if (!command->detail.empty()) {
      ImGui::SameLine();
      const char* detail = command->detail.c_str();
      if (zh && command->detail == "current")
        detail = "当前";
      ImGui::TextDisabled("%s", detail);
    }
    ++out.rows_drawn;
  }
  if (state->hits.empty())
    ImGui::TextDisabled(zh ? "无匹配命令"
                           : "no matching command");
  ImGui::Separator();
  ImGui::TextDisabled(
      zh ? "上下移动（循环）  回车运行  Esc 关闭"
         : "Up/Down move (wrap)  Enter run  Esc close");
  if (!state->last_error.empty())
    ImGui::TextWrapped("%s %s", zh ? "已拒绝：" : "refused:",
                       state->last_error.c_str());
  return "";
}

struct PaletteFrame114 {
  std::string error;
  int width = 0;
  int height = 0;
  PaletteProbe114 probe;
  theme109::DrawEvidence109 evidence;
  bool ok() const {
    return error.empty() && evidence.total_vtx > 0;
  }
};

// One display-less ImGui frame of the palette:
// default font atlas (dummy TexID, no GPU
// upload), current theme at the settings DPI,
// state/catalog/settings copied so evidence
// rendering never mutates the caller. The zh
// evidence route draws render_palette_body114
// inside a UiContext frame instead (CJK atlas).
// Real window / click / key / GPU NOT_VERIFIED.
inline PaletteFrame114 render_palette_frame114(
    const PaletteState114& state, const Catalog114& catalog,
    const settings110::EditorSettings110& settings, int width,
    int height,
    const registry73::PanelRegistry& registry =
        settings111::app_registry111()) {
  PaletteFrame114 out;
  out.width = width;
  out.height = height;
  if (width < 320 || width > 4096 || height < 240 ||
      height > 4096) {
    out.error = detail::err(
        "FrameSizeRefused",
        "width=" + std::to_string(width) +
            " height=" + std::to_string(height) +
            " supported=320..4096x240..4096");
    return out;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out;
  }
  theme108::Theme theme;
  std::string error =
      theme108::current_theme(settings.theme, &theme);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  ImGuiContext* context = ImGui::CreateContext();
  if (context == nullptr) {
    out.error =
        detail::err("ContextRefused", "render_palette_frame114");
    return out;
  }
  ImGui::SetCurrentContext(context);
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(width),
                          static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  unsigned char* pixels = nullptr;
  int atlas_w = 0;
  int atlas_h = 0;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &atlas_w, &atlas_h);
  io.Fonts->SetTexID(static_cast<ImTextureID>(1));
  error = theme109::apply_theme_scaled(
      theme, settings.dpi_scale(), &ImGui::GetStyle());
  if (error.empty()) {
    PaletteState114 copy = state;
    ImGui::NewFrame();
    const float panel_w = static_cast<float>(width) * 0.62f;
    const float panel_h = static_cast<float>(height) * 0.72f;
    ImGui::SetNextWindowPos(ImVec2(
        (static_cast<float>(width) - panel_w) * 0.5f,
        static_cast<float>(height) * 0.10f));
    ImGui::SetNextWindowSize(ImVec2(panel_w, panel_h));
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoTitleBar;
    ImGui::Begin("CommandPalette###cmdpalette114", nullptr,
                 flags);
    error = render_palette_body114(&copy, catalog, settings,
                                   &out.probe);
    ImGui::End();
    ImGui::Render();
    out.evidence =
        theme109::collect_draw_evidence(ImGui::GetDrawData());
  }
  ImGui::DestroyContext(context);
  out.error = error;
  return out;
}

inline std::string describe_frame114(
    const PaletteFrame114& frame) {
  return std::string("PaletteFrame114 ") +
         std::to_string(frame.width) + "x" +
         std::to_string(frame.height) +
         " rows=" + std::to_string(frame.probe.rows_drawn) +
         " highlighted=" +
         std::to_string(frame.probe.highlighted_rows) +
         " selected=" +
         std::to_string(frame.probe.selected_row) + " " +
         theme109::describe_evidence("draw", frame.evidence) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " real_key=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

}  // namespace wf::editor::cmdpalette114
