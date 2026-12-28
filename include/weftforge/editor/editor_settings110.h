#pragma once

// Shuttleforge editor, 110th cut B group
// (2026-12-27): unified editor settings panel
// data layer + persistence. One settings model
// gathers the five things the editor already had
// as separate systems, reusing their types and
// validators instead of inventing a parallel
// truth source:
//
//   1. Theme: theme108::ThemeState (dark / light /
//      high_contrast, switch counter), switched
//      through theme108::set_theme /
//      parse_theme_id, applied through
//      theme109::apply_theme_scaled. The theme is
//      already wired into EditorApp / UiContext
//      (109th cut); this layer is the panel-side
//      model that will feed that wiring.
//   2. Language: i18n106::I18nState (en / zh-CN,
//      switch + fallback counters), switched
//      through i18n106::set_language /
//      parse_language_tag.
//   3. DPI scale: integer milli-scale (1000 =
//      1.0) so serialization is exact; the legal
//      range 0.25..8 is the same bound
//      theme109::apply_theme_scaled and
//      UiContext::begin_frame already enforce.
//   4. Shortcut bindings: the full
//      shortcuts73::ShortcutTable (29 default
//      bindings), viewed sorted, rebound through
//      shortcuts73::normalize_chord and validated
//      by shortcuts73::validate_table, whose
//      conflict rule (same chord + colliding
//      contexts, global collides with everything)
//      is the conflict check -- a conflicting
//      rebind is refused by name and the table is
//      left untouched.
//   5. Layout visibility: window75::
//      PanelVisibility over the registry73
//      65-panel registry, toggled through
//      window75::set_visible and presented
//      through window75::build_view_menu.
//
// Every setter and the multi-field patch are
// transactional: a candidate copy is validated
// whole (validate_settings110 reuses each
// subsystem validator) and only then move-
// assigned; an illegal value is refused by name
// with the live settings byte-identical. A
// revision counter increments once per actual
// change (same-value sets are no-ops).
//
// Serialization embeds each subsystem's own
// strict text form in a named block and parses
// by delegating back to that subsystem's parser,
// so the settings file can never drift from the
// formats theme108 / i18n106 / shortcuts73 /
// window75 already accept. Persistence mirrors
// the theme ini (109th cut) and layout ini (93rd
// cut) opt-in pattern: a fourth versioned
// sibling shuttleforge_editor_settings.v1.ini
// under the same host config directory,
// startup decision disabled / seed-default /
// load-existing / refused-by-name, a malformed
// file is preserved byte-identical, and shutdown
// writes only for a clean seed/load startup
// (prepare_settings_save110 re-parses its own
// output before it may be written).
//
// One-hundred-twenty-fourth cut B group: the
// autosave123 configuration (enabled switch,
// interval 5..3600 whole seconds, payload cap
// 1 KiB..64 MiB) joins this model as its sixth
// field group, closing the 123rd cut's named
// session-only gap. The bounds mirror
// autosave123::validate_config123 exactly (the
// bridge header editor_autosave_settings124.h
// static-asserts the lockstep and applies the
// model to the live scheduler transactionally);
// this header cannot include editor_autosave123.h
// (autosave123 -> toast120 -> recent118 ->
// settings110 would cycle), so the config shape
// is mirrored here the way the DPI bound mirrors
// theme109. Serialization appends a fifth block
// (begin autosave) after visibility; a pre-124
// v1 file without that block still loads with
// autosave defaults (legacy tail), and the next
// clean shutdown writes the block -- a malformed
// autosave block is refused by name and the file
// preserved byte-identical, same four startup
// states. The panel gains an Autosave section
// (bilingual en/zh rows; zh copy in
// autosave_copy110 below, listed in
// i18n106::authored_autosave_settings_zh_copy106
// and merged into the CJK atlas by
// editor_cjk112.h). Behaviour, not a panel:
// registry stays 68.
//
// render_settings_panel110() is the real panel
// code (Appearance / Display / Shortcuts /
// Layout sections) used by the headless evidence
// frame; render_settings_frame110() runs it in a
// display-less ImGui context with the current
// theme applied at the settings DPI.
//
// Honest gaps at this cut (not done here, not
// claimed; the one-hundred-eleventh cut wires
// them in editor_settings111.h + EditorApp): the
// panel is not yet mounted in EditorApp (no menu
// entry / dock window), the language choice is
// not yet applied to EditorApp copy (i18n106 is
// still unwired there), a rebound shortcut table
// is not yet handed to the dispatch93 path
// (EditorApp still dispatches
// shortcuts73::default_table), the DPI value is
// not yet fed to UiContext::begin_frame (host
// DPI remains the source), and panel visibility
// changes are not yet applied to EditorApp's
// dock layout. The 111th cut also threads an
// explicit panel registry through the setters /
// patch / serialization / panel below (default:
// the historical 65-panel registry73 default, so
// this layer's own behaviour is unchanged; the
// app passes its 66-panel registry so the
// settings panel's own visibility validates). Real
// window GUI is NOT_VERIFIED, real mouse
// clicking is NOT_VERIFIED (injected events
// only), GPU texture upload is NOT_VERIFIED
// (dummy TexID, CPU draw data only). The
// headless frame uses the default font, so the
// language row is labelled in ASCII; CJK atlas
// merging for panel copy is the 102-106 route,
// not redone here. A3 is not authorised and is
// not done here (a3_online_authorized=false);
// no AiPolicy is widened; no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_theme109.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::settings110 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = false;
inline constexpr bool kLanguageWiredInApp = false;
inline constexpr bool kRebindDispatched = false;
inline constexpr bool kDpiFedToUiContext = false;
inline constexpr bool kVisibilityAppliedToDock = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

// DPI bounds shared with theme109 / UiContext.
inline constexpr int kDpiMilliMin = 250;
inline constexpr int kDpiMilliMax = 8000;
inline constexpr int kDpiMilliDefault = 1000;

// Autosave bounds mirrored from autosave123
// (124th cut; lockstep static-asserted in
// editor_autosave_settings124.h). Interval is
// whole seconds so serialization is exact, the
// dpi_milli pattern.
inline constexpr int kAutosaveIntervalMinSeconds110 = 5;
inline constexpr int kAutosaveIntervalMaxSeconds110 = 3600;
inline constexpr int kAutosaveIntervalDefaultSeconds110 = 120;
inline constexpr std::uint64_t
    kAutosavePayloadMinBytes110 = 1024;
inline constexpr std::uint64_t
    kAutosavePayloadMaxBytes110 = 64ull * 1024ull * 1024ull;
inline constexpr std::uint64_t
    kAutosavePayloadDefaultBytes110 = 8ull * 1024ull * 1024ull;

// The autosave123 configuration as settings
// state (124th cut). Field-for-field the
// autosave123::Config123 shape with the interval
// in whole seconds.
struct AutosaveSettings110 {
  bool enabled = true;
  int interval_seconds =
      kAutosaveIntervalDefaultSeconds110;
  std::uint64_t max_payload_bytes =
      kAutosavePayloadDefaultBytes110;
  bool operator==(const AutosaveSettings110& other) const {
    return enabled == other.enabled &&
           interval_seconds == other.interval_seconds &&
           max_payload_bytes == other.max_payload_bytes;
  }
};

// Named bound refusals; "" when usable. Names
// mirror autosave123::validate_config123.
inline std::string validate_autosave110(
    const AutosaveSettings110& autosave);

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Settings110:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Model ----------------------------------------
// Each field is the owning subsystem's own state
// type; this struct only gathers them plus the
// DPI milli-scale and a change revision.
struct EditorSettings110 {
  theme108::ThemeState theme;
  i18n106::I18nState language;
  int dpi_milli = kDpiMilliDefault;
  shortcuts73::ShortcutTable shortcuts;
  window75::PanelVisibility visibility;
  AutosaveSettings110 autosave;
  std::uint64_t revision = 0;
  bool window_open = false;  // report only
  bool operator==(const EditorSettings110& other) const {
    // Shortcut order is not semantic: the
    // shortcuts73 text form is sorted, so a parsed
    // table comes back in sorted order while the
    // default table is in insertion order. Compare
    // the canonical sorted form.
    return theme == other.theme &&
           language == other.language &&
           dpi_milli == other.dpi_milli &&
           shortcuts.dispatched == other.shortcuts.dispatched &&
           shortcuts73::sorted_shortcuts(shortcuts) ==
               shortcuts73::sorted_shortcuts(other.shortcuts) &&
           visibility == other.visibility &&
           autosave == other.autosave &&
           revision == other.revision &&
           window_open == other.window_open;
  }
  float dpi_scale() const {
    return static_cast<float>(dpi_milli) / 1000.0f;
  }
};

inline EditorSettings110 default_settings110() {
  EditorSettings110 settings;
  settings.shortcuts = shortcuts73::default_table();
  settings.visibility = window75::default_visibility();
  return settings;
}

inline std::string validate_autosave110(
    const AutosaveSettings110& autosave) {
  if (autosave.interval_seconds <
      kAutosaveIntervalMinSeconds110)
    return detail::err(
        "AutosaveIntervalBelowMinRefused",
        "field=autosave_interval_seconds value=" +
            std::to_string(autosave.interval_seconds) +
            " supported=" +
            std::to_string(kAutosaveIntervalMinSeconds110) +
            ".." +
            std::to_string(kAutosaveIntervalMaxSeconds110));
  if (autosave.interval_seconds >
      kAutosaveIntervalMaxSeconds110)
    return detail::err(
        "AutosaveIntervalAboveMaxRefused",
        "field=autosave_interval_seconds value=" +
            std::to_string(autosave.interval_seconds) +
            " supported=" +
            std::to_string(kAutosaveIntervalMinSeconds110) +
            ".." +
            std::to_string(kAutosaveIntervalMaxSeconds110));
  if (autosave.max_payload_bytes <
      kAutosavePayloadMinBytes110)
    return detail::err(
        "AutosavePayloadCapBelowMinRefused",
        "field=autosave_max_payload_bytes value=" +
            std::to_string(autosave.max_payload_bytes) +
            " supported=" +
            std::to_string(kAutosavePayloadMinBytes110) +
            ".." +
            std::to_string(kAutosavePayloadMaxBytes110));
  if (autosave.max_payload_bytes >
      kAutosavePayloadMaxBytes110)
    return detail::err(
        "AutosavePayloadCapAboveMaxRefused",
        "field=autosave_max_payload_bytes value=" +
            std::to_string(autosave.max_payload_bytes) +
            " supported=" +
            std::to_string(kAutosavePayloadMinBytes110) +
            ".." +
            std::to_string(kAutosavePayloadMaxBytes110));
  return "";
}

// Whole-model validation reusing each subsystem
// validator. The registry is the panel-id truth
// source for visibility (registry73 default).
inline std::string validate_settings110(
    const EditorSettings110& settings,
    const registry73::PanelRegistry& registry) {
  if (settings.window_open)
    return detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
  if (!theme108::theme_id_valid(settings.theme.current))
    return detail::err(
        "ThemeIdRefused",
        "field=theme value=" +
            std::to_string(
                static_cast<int>(settings.theme.current)));
  if (settings.theme.window_open)
    return detail::err("WindowOpenRefused",
                       "field=theme window_open=true");
  if (settings.language.current != i18n106::Language::En &&
      settings.language.current !=
          i18n106::Language::ZhCn)
    return detail::err(
        "LanguageValueRefused",
        "field=language value=" +
            std::to_string(
                static_cast<int>(settings.language.current)));
  if (settings.language.window_open)
    return detail::err("WindowOpenRefused",
                       "field=language window_open=true");
  if (settings.dpi_milli < kDpiMilliMin ||
      settings.dpi_milli > kDpiMilliMax)
    return detail::err(
        "DpiRefused",
        "field=dpi_milli value=" +
            std::to_string(settings.dpi_milli) +
            " supported=" + std::to_string(kDpiMilliMin) +
            ".." + std::to_string(kDpiMilliMax));
  const std::string shortcut_error =
      shortcuts73::validate_table(settings.shortcuts);
  if (!shortcut_error.empty())
    return detail::err("ShortcutsRefused", shortcut_error);
  const std::string visibility_error =
      window75::validate_visibility(registry,
                                    settings.visibility);
  if (!visibility_error.empty())
    return detail::err("VisibilityRefused",
                       visibility_error);
  const std::string autosave_error =
      validate_autosave110(settings.autosave);
  if (!autosave_error.empty()) return autosave_error;
  return "";
}

inline std::string validate_settings110(
    const EditorSettings110& settings) {
  return validate_settings110(
      settings, registry73::default_registry());
}

namespace detail {
// Transactional commit: validate the candidate
// whole, no-op when nothing actually changed,
// otherwise bump the revision once and
// move-assign. On any refusal *settings is
// untouched.
inline std::string commit(
    EditorSettings110* settings,
    EditorSettings110 candidate,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  const std::string error =
      validate_settings110(candidate, registry);
  if (!error.empty()) return error;
  candidate.revision = settings->revision;
  if (candidate == *settings) return "";
  if (settings->revision ==
      static_cast<std::uint64_t>(-1))
    return err("RevisionOverflowRefused",
               "revision=max change_refused");
  candidate.revision = settings->revision + 1;
  *settings = std::move(candidate);
  return "";
}
inline std::string null_target(const char* what) {
  return err("NullTarget", what);
}
}  // namespace detail

// ---- Field setters (transactional) ----------------
inline std::string set_theme110(
    EditorSettings110* settings, theme108::ThemeId id,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_theme110");
  EditorSettings110 candidate = *settings;
  const std::string error =
      theme108::set_theme(&candidate.theme, id);
  if (!error.empty())
    return detail::err("ThemeRefused", error);
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string set_theme_by_name110(
    EditorSettings110* settings, const std::string& name,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_theme_by_name110");
  theme108::ThemeId id = theme108::ThemeId::Dark;
  const std::string error =
      theme108::parse_theme_id(name, &id);
  if (!error.empty())
    return detail::err("ThemeRefused", error);
  return set_theme110(settings, id, registry);
}

inline std::string set_language110(
    EditorSettings110* settings, i18n106::Language language,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_language110");
  EditorSettings110 candidate = *settings;
  const std::string error =
      i18n106::set_language(&candidate.language, language);
  if (!error.empty())
    return detail::err("LanguageRefused", error);
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string set_language_by_tag110(
    EditorSettings110* settings, const std::string& tag,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_language_by_tag110");
  i18n106::Language language = i18n106::Language::En;
  const std::string error =
      i18n106::parse_language_tag(tag, &language);
  if (!error.empty())
    return detail::err("LanguageRefused", error);
  return set_language110(settings, language, registry);
}

inline std::string set_dpi_milli110(
    EditorSettings110* settings, int dpi_milli,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_dpi_milli110");
  EditorSettings110 candidate = *settings;
  candidate.dpi_milli = dpi_milli;
  return detail::commit(settings, std::move(candidate),
                        registry);
}

// Float entry point for sliders: the value must
// be finite, inside the shared 0.25..8 bound,
// and land on a whole milli step after rounding
// (within float noise), so what the panel shows
// is exactly what persistence stores.
inline std::string set_dpi_scale110(
    EditorSettings110* settings, float dpi_scale,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_dpi_scale110");
  if (!std::isfinite(dpi_scale) || dpi_scale < 0.25f ||
      dpi_scale > 8.0f)
    return detail::err(
        "DpiRefused",
        "field=dpi_scale value=" +
            std::to_string(dpi_scale) +
            " supported=0.25..8");
  const long milli =
      std::lround(static_cast<double>(dpi_scale) * 1000.0);
  return set_dpi_milli110(settings,
                          static_cast<int>(milli), registry);
}

// ---- Shortcut viewing / conflict check / rebind ---
struct ShortcutConflict110 {
  std::string chord;
  std::string action_a;
  std::string context_a;
  std::string action_b;
  std::string context_b;
};

// Every conflicting pair in a table under the
// shortcuts73 rule (same chord, colliding
// contexts). A validated settings table has
// none; this exists so the panel and the rebind
// dry-run can name conflicts before committing.
inline std::vector<ShortcutConflict110> find_conflicts110(
    const shortcuts73::ShortcutTable& table) {
  std::vector<ShortcutConflict110> out;
  const std::size_t count = table.shortcuts.size();
  for (std::size_t i = 0; i < count; ++i) {
    for (std::size_t j = i + 1; j < count; ++j) {
      const shortcuts73::ShortcutEntry& a =
          table.shortcuts[i];
      const shortcuts73::ShortcutEntry& b =
          table.shortcuts[j];
      if (a.chord != b.chord) continue;
      if (!shortcuts73::contexts_collide(a.context,
                                         b.context))
        continue;
      ShortcutConflict110 conflict;
      conflict.chord = a.chord;
      conflict.action_a = a.action_id;
      conflict.context_a =
          shortcuts73::context_name(a.context);
      conflict.action_b = b.action_id;
      conflict.context_b =
          shortcuts73::context_name(b.context);
      out.push_back(conflict);
    }
  }
  return out;
}

struct ShortcutRow110 {
  std::string action_id;
  std::string label;
  std::string chord;
  std::string context;
  std::string panel_id;
};

// Panel view rows in shortcuts73 sorted order.
inline std::vector<ShortcutRow110> shortcut_rows110(
    const EditorSettings110& settings) {
  std::vector<ShortcutRow110> rows;
  for (const shortcuts73::ShortcutEntry& entry :
       shortcuts73::sorted_shortcuts(settings.shortcuts)) {
    ShortcutRow110 row;
    row.action_id = entry.action_id;
    row.label = entry.label;
    row.chord = entry.chord;
    row.context = shortcuts73::context_name(entry.context);
    row.panel_id = entry.panel_id;
    rows.push_back(row);
  }
  return rows;
}

struct RebindCheck110 {
  std::string error;  // "" when the rebind may commit
  std::string action_id;
  std::string normalized_chord;
  std::vector<ShortcutConflict110> conflicts;
  bool ok() const { return error.empty(); }
};

// Dry-run one rebind without mutating anything:
// unknown action, un-normalizable / reserved
// chord, and conflicts are all named here.
inline RebindCheck110 check_rebind110(
    const EditorSettings110& settings,
    const std::string& action_id,
    const std::string& raw_chord) {
  RebindCheck110 out;
  out.action_id = action_id;
  const shortcuts73::ChordResult normalized =
      shortcuts73::normalize_chord(raw_chord);
  if (!normalized.ok()) {
    out.error = detail::err("ShortcutRebindRefused",
                            normalized.error +
                                ":action=" + action_id);
    return out;
  }
  out.normalized_chord = normalized.chord;
  shortcuts73::ShortcutTable candidate = settings.shortcuts;
  bool found = false;
  for (shortcuts73::ShortcutEntry& entry :
       candidate.shortcuts) {
    if (entry.action_id == action_id) {
      entry.chord = normalized.chord;
      found = true;
    }
  }
  if (!found) {
    out.error = detail::err(
        "ShortcutActionUnknownRefused",
        "action=" + action_id +
            " known_actions=" +
            std::to_string(settings.shortcuts.shortcuts.size()));
    return out;
  }
  out.conflicts = find_conflicts110(candidate);
  if (!out.conflicts.empty()) {
    const ShortcutConflict110& first = out.conflicts.front();
    out.error = detail::err(
        "ShortcutConflictRefused",
        "chord=" + first.chord +
            " contexts=" + first.context_a + "," +
            first.context_b +
            " actions=" + first.action_a + "," +
            first.action_b +
            " conflicts=" +
            std::to_string(out.conflicts.size()));
    return out;
  }
  const std::string table_error =
      shortcuts73::validate_table(candidate);
  if (!table_error.empty())
    out.error =
        detail::err("ShortcutRebindRefused", table_error);
  return out;
}

inline std::string rebind_shortcut110(
    EditorSettings110* settings,
    const std::string& action_id,
    const std::string& raw_chord,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("rebind_shortcut110");
  const RebindCheck110 check =
      check_rebind110(*settings, action_id, raw_chord);
  if (!check.ok()) return check.error;
  EditorSettings110 candidate = *settings;
  for (shortcuts73::ShortcutEntry& entry :
       candidate.shortcuts.shortcuts) {
    if (entry.action_id == action_id)
      entry.chord = check.normalized_chord;
  }
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string reset_shortcuts110(
    EditorSettings110* settings,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("reset_shortcuts110");
  EditorSettings110 candidate = *settings;
  candidate.shortcuts = shortcuts73::default_table();
  return detail::commit(settings, std::move(candidate),
                        registry);
}

// ---- Layout visibility ----------------------------
inline std::string set_panel_visible110(
    EditorSettings110* settings,
    const std::string& panel_id, bool visible,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_panel_visible110");
  EditorSettings110 candidate = *settings;
  const std::string error = window75::set_visible(
      registry, &candidate.visibility, panel_id, visible);
  if (!error.empty())
    return detail::err("VisibilityRefused", error);
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string toggle_panel_visible110(
    EditorSettings110* settings,
    const std::string& panel_id,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("toggle_panel_visible110");
  return set_panel_visible110(
      settings, panel_id,
      !window75::is_visible(settings->visibility, panel_id),
      registry);
}

// ---- Autosave config (124th cut) ------------------
inline std::string set_autosave110(
    EditorSettings110* settings,
    const AutosaveSettings110& autosave,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_autosave110");
  EditorSettings110 candidate = *settings;
  candidate.autosave = autosave;
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string set_autosave_enabled110(
    EditorSettings110* settings, bool enabled,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_autosave_enabled110");
  AutosaveSettings110 autosave = settings->autosave;
  autosave.enabled = enabled;
  return set_autosave110(settings, autosave, registry);
}

inline std::string set_autosave_interval110(
    EditorSettings110* settings, int interval_seconds,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("set_autosave_interval110");
  AutosaveSettings110 autosave = settings->autosave;
  autosave.interval_seconds = interval_seconds;
  return set_autosave110(settings, autosave, registry);
}

inline std::string set_autosave_payload_cap110(
    EditorSettings110* settings,
    std::uint64_t max_payload_bytes,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target(
        "set_autosave_payload_cap110");
  AutosaveSettings110 autosave = settings->autosave;
  autosave.max_payload_bytes = max_payload_bytes;
  return set_autosave110(settings, autosave, registry);
}

// ---- Multi-field patch (all-or-nothing) -----------
struct ShortcutRebind110 {
  std::string action_id;
  std::string chord;
};

struct PanelVisibilityChange110 {
  std::string panel_id;
  bool visible = false;
};

struct SettingsPatch110 {
  std::optional<theme108::ThemeId> theme;
  std::optional<i18n106::Language> language;
  std::optional<int> dpi_milli;
  std::vector<ShortcutRebind110> shortcut_rebinds;
  std::vector<PanelVisibilityChange110> panel_visibility;
  std::optional<AutosaveSettings110> autosave;
  bool empty() const {
    return !theme.has_value() && !language.has_value() &&
           !dpi_milli.has_value() &&
           shortcut_rebinds.empty() &&
           panel_visibility.empty() &&
           !autosave.has_value();
  }
};

// Apply every field of the patch to one candidate
// and commit once: any refusal (illegal theme /
// language / DPI, unknown action or panel,
// conflicting chord) leaves the live settings
// completely untouched, including fields that
// would have succeeded on their own.
inline std::string apply_patch110(
    EditorSettings110* settings,
    const SettingsPatch110& patch,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  if (settings == nullptr)
    return detail::null_target("apply_patch110");
  if (patch.empty()) return "";
  EditorSettings110 candidate = *settings;
  if (patch.theme.has_value()) {
    const std::string error =
        theme108::set_theme(&candidate.theme, *patch.theme);
    if (!error.empty())
      return detail::err("PatchRefused",
                         "field=theme " + error);
  }
  if (patch.language.has_value()) {
    const std::string error = i18n106::set_language(
        &candidate.language, *patch.language);
    if (!error.empty())
      return detail::err("PatchRefused",
                         "field=language " + error);
  }
  if (patch.dpi_milli.has_value()) {
    if (*patch.dpi_milli < kDpiMilliMin ||
        *patch.dpi_milli > kDpiMilliMax)
      return detail::err(
          "PatchRefused",
          "field=dpi_milli value=" +
              std::to_string(*patch.dpi_milli) +
              " supported=" + std::to_string(kDpiMilliMin) +
              ".." + std::to_string(kDpiMilliMax));
    candidate.dpi_milli = *patch.dpi_milli;
  }
  for (const ShortcutRebind110& rebind :
       patch.shortcut_rebinds) {
    // Check against the candidate so two rebinds
    // in one patch also conflict-check each other.
    EditorSettings110 probe = candidate;
    const std::string error = rebind_shortcut110(
        &probe, rebind.action_id, rebind.chord, registry);
    if (!error.empty())
      return detail::err("PatchRefused",
                         "field=shortcut_rebind " + error);
    candidate.shortcuts = probe.shortcuts;
  }
  for (const PanelVisibilityChange110& change :
       patch.panel_visibility) {
    const std::string error = window75::set_visible(
        registry, &candidate.visibility, change.panel_id,
        change.visible);
    if (!error.empty())
      return detail::err("PatchRefused",
                         "field=panel_visibility " + error);
  }
  if (patch.autosave.has_value()) {
    const std::string error =
        validate_autosave110(*patch.autosave);
    if (!error.empty())
      return detail::err("PatchRefused",
                         "field=autosave " + error);
    candidate.autosave = *patch.autosave;
  }
  return detail::commit(settings, std::move(candidate),
                        registry);
}

inline std::string describe_settings110(
    const EditorSettings110& settings) {
  return std::string("EditorSettings110 theme=") +
         theme108::theme_id_name(settings.theme.current) +
         " language=" +
         i18n106::language_tag(settings.language.current) +
         " dpi_milli=" + std::to_string(settings.dpi_milli) +
         " shortcuts=" +
         std::to_string(settings.shortcuts.shortcuts.size()) +
         " visible_panels=" +
         std::to_string(settings.visibility.visible_ids.size()) +
         " autosave_enabled=" +
         std::string(settings.autosave.enabled ? "true"
                                               : "false") +
         " autosave_interval_s=" +
         std::to_string(settings.autosave.interval_seconds) +
         " autosave_payload_cap=" +
         std::to_string(settings.autosave.max_payload_bytes) +
         " revision=" + std::to_string(settings.revision) +
         " window_open=false"
         " real_window=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Serialization --------------------------------
// One strict text form serves as both the
// serialization and the ini file body (the
// theme109 pattern). Each subsystem block is
// that subsystem's own serialized text, parsed
// back by its own parser.
struct SerializeResult110 {
  std::string error;
  std::string text;
  bool ok() const { return error.empty(); }
};

inline SerializeResult110 serialize_settings110(
    const EditorSettings110& settings,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  SerializeResult110 result;
  result.error = validate_settings110(settings, registry);
  if (!result.error.empty()) return result;
  const theme108::SerializeResult theme =
      theme108::serialize_state(settings.theme);
  if (!theme.ok()) {
    result.error = detail::err("SerializeRefused",
                               "block=theme " + theme.error);
    return result;
  }
  const i18n106::SerializeResult language =
      i18n106::serialize_state(settings.language);
  if (!language.ok()) {
    result.error = detail::err(
        "SerializeRefused", "block=language " + language.error);
    return result;
  }
  const shortcuts73::SerializeResult shortcuts =
      shortcuts73::serialize_table(settings.shortcuts);
  if (!shortcuts.ok()) {
    result.error = detail::err(
        "SerializeRefused",
        "block=shortcuts " + shortcuts.error);
    return result;
  }
  const window75::SerializeResult visibility =
      window75::serialize_visibility(registry,
                                     settings.visibility);
  if (!visibility.ok()) {
    result.error = detail::err(
        "SerializeRefused",
        "block=visibility " + visibility.error);
    return result;
  }
  std::string& out = result.text;
  out += "shuttleforge-editor-settings v1\n";
  out += "dpi_milli=" + std::to_string(settings.dpi_milli) +
         "\n";
  out += "revision=" + std::to_string(settings.revision) +
         "\n";
  out += "window_open=false\n";
  out += "begin theme\n";
  out += theme.text;
  out += "end theme\n";
  out += "begin language\n";
  out += language.text;
  out += "end language\n";
  out += "begin shortcuts\n";
  out += shortcuts.text;
  out += "end shortcuts\n";
  out += "begin visibility\n";
  out += visibility.text;
  out += "end visibility\n";
  // Fifth block (124th cut): the autosave config.
  // Written always; the parser also accepts its
  // absence as the pre-124 legacy tail.
  out += "begin autosave\n";
  out += std::string("enabled=") +
         (settings.autosave.enabled ? "true" : "false") +
         "\n";
  out += "interval_seconds=" +
         std::to_string(settings.autosave.interval_seconds) +
         "\n";
  out += "max_payload_bytes=" +
         std::to_string(settings.autosave.max_payload_bytes) +
         "\n";
  out += "end autosave\n";
  return result;
}

namespace detail {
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

// Plain unsigned decimal, no sign, no leading
// zero unless the value itself is zero.
inline bool parse_u64_strict(const std::string& text,
                             std::uint64_t* value) {
  if (text.empty() || text.size() > 19) return false;
  if (text.size() > 1 && text[0] == '0') return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 +
             static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}

inline bool field_u64(const std::string& line,
                      const char* key, std::uint64_t* value) {
  const std::string prefix = std::string(key) + "=";
  if (line.compare(0, prefix.size(), prefix) != 0)
    return false;
  return parse_u64_strict(line.substr(prefix.size()), value);
}
}  // namespace detail

// Strict transactional parse: exact header, exact
// field/block order, no carriage returns, no
// blank or trailing lines, every block delegated
// to its subsystem parser, whole candidate
// re-validated before it may replace *out.
inline std::string parse_settings110(
    const std::string& text, EditorSettings110* out,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  const auto fail = [](std::size_t line,
                       const std::string& reason) {
    return detail::err(
        "SettingsIniInvalid",
        "line=" + std::to_string(line + 1) +
            " reason=" + reason);
  };
  if (out == nullptr) return fail(0, "null_target");
  if (text.find('\r') != std::string::npos)
    return fail(0, "carriage_return");
  if (text.empty() || text.back() != '\n')
    return fail(0, "missing_final_newline");
  const std::vector<std::string> lines =
      detail::split_lines(text);
  for (std::size_t i = 0; i < lines.size(); ++i)
    if (lines[i].empty()) return fail(i, "blank_line");
  if (lines.size() < 4) return fail(0, "line_count");
  if (lines[0] != "shuttleforge-editor-settings v1") {
    if (lines[0].compare(
            0, 30, "shuttleforge-editor-settings v") == 0)
      return detail::err(
          "SettingsIniVersionMismatch",
          "header=" + lines[0] +
              ":expected=shuttleforge-editor-settings v1");
    return fail(0, "header");
  }
  EditorSettings110 candidate;
  std::uint64_t dpi_milli = 0;
  if (!detail::field_u64(lines[1], "dpi_milli", &dpi_milli))
    return fail(1, "dpi_milli");
  if (dpi_milli < static_cast<std::uint64_t>(kDpiMilliMin) ||
      dpi_milli > static_cast<std::uint64_t>(kDpiMilliMax))
    return fail(1, "dpi_milli_range value=" +
                       std::to_string(dpi_milli));
  candidate.dpi_milli = static_cast<int>(dpi_milli);
  if (!detail::field_u64(lines[2], "revision",
                         &candidate.revision))
    return fail(2, "revision");
  if (lines[3] != "window_open=false")
    return fail(3, "window_open");
  candidate.window_open = false;
  // Four blocks in fixed order, then the optional
  // autosave block (124th cut). Its absence is
  // the pre-124 legacy tail: the file ends after
  // visibility and autosave defaults stand. A
  // present-but-malformed autosave block refuses
  // by name like every other block.
  const char* block_names[5] = {"theme", "language",
                                "shortcuts", "visibility",
                                "autosave"};
  std::string block_text[5];
  bool block_present[5] = {false, false, false, false,
                           false};
  std::size_t cursor = 4;
  for (int block = 0; block < 5; ++block) {
    if (block == 4 && cursor == lines.size()) break;
    const std::string begin =
        std::string("begin ") + block_names[block];
    const std::string end =
        std::string("end ") + block_names[block];
    if (cursor >= lines.size() || lines[cursor] != begin)
      return fail(cursor, "block_begin " + begin);
    ++cursor;
    bool closed = false;
    while (cursor < lines.size()) {
      if (lines[cursor] == end) {
        closed = true;
        ++cursor;
        break;
      }
      block_text[block] += lines[cursor];
      block_text[block] += "\n";
      ++cursor;
    }
    if (!closed) return fail(cursor, "block_end " + end);
    if (block_text[block].empty())
      return fail(cursor, "block_empty " +
                              std::string(block_names[block]));
    block_present[block] = true;
  }
  if (cursor != lines.size())
    return fail(cursor, "trailing_lines");
  std::string error = theme108::deserialize_state(
      block_text[0], &candidate.theme);
  if (!error.empty())
    return fail(4, "block_theme") + ":" + error;
  error = i18n106::deserialize_state(block_text[1],
                                     &candidate.language);
  if (!error.empty())
    return fail(4, "block_language") + ":" + error;
  error = shortcuts73::deserialize_table(
      block_text[2], &candidate.shortcuts);
  if (!error.empty())
    return fail(4, "block_shortcuts") + ":" + error;
  error = window75::deserialize_visibility(
      registry, block_text[3], &candidate.visibility);
  if (!error.empty())
    return fail(4, "block_visibility") + ":" + error;
  if (block_present[4]) {
    const std::vector<std::string> autosave_lines =
        detail::split_lines(block_text[4]);
    if (autosave_lines.size() != 3)
      return fail(4, "block_autosave line_count=" +
                         std::to_string(
                             autosave_lines.size()));
    if (autosave_lines[0] == "enabled=true") {
      candidate.autosave.enabled = true;
    } else if (autosave_lines[0] == "enabled=false") {
      candidate.autosave.enabled = false;
    } else {
      return fail(4, "block_autosave enabled");
    }
    std::uint64_t interval_seconds = 0;
    if (!detail::field_u64(autosave_lines[1],
                           "interval_seconds",
                           &interval_seconds))
      return fail(4, "block_autosave interval_seconds");
    if (interval_seconds >
        static_cast<std::uint64_t>(
            kAutosaveIntervalMaxSeconds110))
      return fail(4, "block_autosave "
                     "interval_seconds_range value=" +
                         std::to_string(interval_seconds));
    candidate.autosave.interval_seconds =
        static_cast<int>(interval_seconds);
    if (!detail::field_u64(
            autosave_lines[2], "max_payload_bytes",
            &candidate.autosave.max_payload_bytes))
      return fail(4, "block_autosave max_payload_bytes");
    const std::string autosave_error =
        validate_autosave110(candidate.autosave);
    if (!autosave_error.empty())
      return fail(4, "block_autosave") + ":" +
             autosave_error;
  }
  error = validate_settings110(candidate, registry);
  if (!error.empty())
    return fail(0, "validation") + ":" + error;
  *out = std::move(candidate);
  return "";
}

// ---- Persistence: settings ini sibling ------------
// Fourth versioned sibling under the same opt-in
// directory as the layout / ImGui / theme inis,
// same version gate (dispatch93::kIniVersion).
inline constexpr int kSettingsIniVersion =
    dispatch93::kIniVersion;

inline std::string settings_ini_filename110(int version) {
  return "shuttleforge_editor_settings.v" +
         std::to_string(version) + ".ini";
}

struct SettingsIniPath110 {
  std::string error;  // "" when usable
  std::string path;
  bool ok() const { return error.empty(); }
};

inline SettingsIniPath110 settings_ini_path110(
    const std::string& directory,
    int version = kSettingsIniVersion) {
  SettingsIniPath110 out;
  if (version != kSettingsIniVersion) {
    out.error = detail::err(
        "SettingsIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kSettingsIniVersion));
    return out;
  }
  const std::string folded_directory =
      dispatch93::fold_ini_directory(directory);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("DirectoryRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + settings_ini_filename110(version);
  return out;
}

enum class SettingsStartupDecision110 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no settings file yet
  LoadExisting,  // enabled, settings file parsed ok
  RefusedNamed,  // enabled, refused; file preserved
};

inline const char* settings_startup_decision_name110(
    SettingsStartupDecision110 decision) {
  switch (decision) {
    case SettingsStartupDecision110::Disabled:
      return "disabled";
    case SettingsStartupDecision110::SeedDefault:
      return "seed_default";
    case SettingsStartupDecision110::LoadExisting:
      return "load_existing";
    case SettingsStartupDecision110::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct SettingsStartup110 {
  SettingsStartupDecision110 decision =
      SettingsStartupDecision110::Disabled;
  std::string status;
  std::string path;
  // Settings to run with: loaded on LoadExisting,
  // defaults otherwise. On RefusedNamed the
  // default is not silent -- the status names the
  // refusal, the file is preserved, and
  // prepare_settings_save110 refuses, so the
  // malformed file is never overwritten.
  EditorSettings110 settings = default_settings110();
  bool persistence_active() const {
    return decision ==
               SettingsStartupDecision110::SeedDefault ||
           decision ==
               SettingsStartupDecision110::LoadExisting;
  }
};

// Pure startup decision mirroring
// theme109::decide_theme_startup. A read error on
// an existing file is the caller's to turn into a
// refusal (never seed over an unreadable file).
inline SettingsStartup110 decide_settings_startup110(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  SettingsStartup110 out;
  if (!enabled) {
    out.decision = SettingsStartupDecision110::Disabled;
    out.status =
        "SettingsIniDisabled:host_not_enabled"
        ":settings=default";
    return out;
  }
  const SettingsIniPath110 path =
      settings_ini_path110(directory);
  if (!path.ok()) {
    out.decision = SettingsStartupDecision110::RefusedNamed;
    out.status = path.error +
                 ":settings_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = SettingsStartupDecision110::SeedDefault;
    out.status =
        "SettingsIniSeedDefault:path=" + path.path;
    return out;
  }
  EditorSettings110 parsed;
  const std::string error =
      parse_settings110(*existing_text, &parsed, registry);
  if (!error.empty()) {
    out.decision = SettingsStartupDecision110::RefusedNamed;
    out.status = error +
                 ":settings_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = SettingsStartupDecision110::LoadExisting;
  out.settings = std::move(parsed);
  out.status = "SettingsIniLoaded:path=" + path.path +
               ":" + describe_settings110(out.settings);
  return out;
}

struct SettingsSave110 {
  std::string error;  // "" when text may be written
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare the shutdown write. Disabled/refused
// startups never produce a write (the preserved
// file stays byte-identical). The serialized
// text is re-parsed and re-serialized before it
// may be written, so what lands on disk is
// exactly what the next startup will accept.
inline SettingsSave110 prepare_settings_save110(
    const SettingsStartup110& startup,
    const EditorSettings110& settings,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  SettingsSave110 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "SettingsIniSaveRefused",
        std::string("decision=") +
            settings_startup_decision_name110(
                startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  const SerializeResult110 serialized =
      serialize_settings110(settings, registry);
  if (!serialized.ok()) {
    out.error = serialized.error;
    return out;
  }
  EditorSettings110 round_trip;
  const std::string error = parse_settings110(
      serialized.text, &round_trip, registry);
  if (!error.empty() || !(round_trip == settings) ||
      serialize_settings110(round_trip, registry).text !=
          serialized.text) {
    out.error = detail::err("SettingsIniSaveRefused",
                            "round_trip_failed:" + error);
    return out;
  }
  out.path = startup.path;
  out.text = serialized.text;
  return out;
}

// ---- Autosave section copy (124th cut) ------------
// Bilingual rows for the panel's Autosave
// section; the rest of the panel body stays
// English (the 111th cut's named limit). The zh
// strings are listed in
// i18n106::authored_autosave_settings_zh_copy106
// and merged into the CJK atlas by
// editor_cjk112.h; test_editor124 asserts
// drawn-zh coverage. Enabled / interval wording
// matches autosave123::copy123.
struct AutosaveCopy110 {
  std::string section = "Autosave";
  std::string enabled = "Autosave enabled";
  std::string interval = "Autosave interval (s)";
  std::string payload = "Autosave payload cap (KiB)";
};

inline AutosaveCopy110 autosave_copy110(
    i18n106::Language language) {
  AutosaveCopy110 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.section = "自动保存";
  copy.enabled = "启用自动保存";
  copy.interval = "自动保存间隔（秒）";
  copy.payload = "自动保存上限（KiB）";
  return copy;
}

inline std::vector<std::string>
drawn_zh_autosave_copy110() {
  const AutosaveCopy110 copy =
      autosave_copy110(i18n106::Language::ZhCn);
  return {copy.section, copy.enabled, copy.interval,
          copy.payload};
}

// ---- Settings panel (ImGui) -----------------------
// Probe filled by render_settings_panel110 so
// headless evidence can assert what was drawn
// and where the clickable rows are. Rects are
// in display pixels of the current frame.
struct SettingsPanelProbe110 {
  std::string error;
  int sections = 0;
  int theme_items = 0;
  int language_items = 0;
  int shortcut_rows = 0;
  int shortcut_conflicts = 0;
  int panel_rows = 0;
  int visible_panels = 0;
  bool changed = false;
  std::string last_error;
  float theme_light_x0 = 0.0f;
  float theme_light_y0 = 0.0f;
  float theme_light_x1 = 0.0f;
  float theme_light_y1 = 0.0f;
  float language_zh_x0 = 0.0f;
  float language_zh_y0 = 0.0f;
  float language_zh_x1 = 0.0f;
  float language_zh_y1 = 0.0f;
  // Autosave section (124th cut).
  std::string autosave_title;
  bool autosave_enabled = false;
  int autosave_interval_seconds = 0;
  std::uint64_t autosave_payload_cap_bytes = 0;
  float autosave_enabled_x0 = 0.0f;
  float autosave_enabled_y0 = 0.0f;
  float autosave_enabled_x1 = 0.0f;
  float autosave_enabled_y1 = 0.0f;
  float autosave_interval_x0 = 0.0f;
  float autosave_interval_y0 = 0.0f;
  float autosave_interval_x1 = 0.0f;
  float autosave_interval_y1 = 0.0f;
  float autosave_payload_x0 = 0.0f;
  float autosave_payload_y0 = 0.0f;
  float autosave_payload_x1 = 0.0f;
  float autosave_payload_y1 = 0.0f;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline void store_rect(const ImVec2& min, const ImVec2& max,
                       float* x0, float* y0, float* x1,
                       float* y1) {
  *x0 = min.x;
  *y0 = min.y;
  *x1 = max.x;
  *y1 = max.y;
}
}  // namespace detail

// Draw the settings panel body inside an
// already-begun ImGui window (the 111th cut
// mounts this in EditorApp's dock; the full-
// window wrapper below is the 110th cut's
// headless evidence form) and apply user edits
// through the transactional setters above; a
// refused edit is shown in the panel and in
// probe->last_error, never silently dropped. An
// invalid settings model is refused by name
// before anything is drawn or mutated.
// panel_titles, when given, localizes the layout
// rows by panel id (111th cut); ids missing from
// the map keep their registry title.
// Real window / real click / GPU NOT_VERIFIED.
inline std::string render_settings_body110(
    EditorSettings110* settings,
    SettingsPanelProbe110* probe,
    const registry73::PanelRegistry& registry =
        registry73::default_registry(),
    const std::map<std::string, std::string>* panel_titles =
        nullptr) {
  SettingsPanelProbe110 local;
  SettingsPanelProbe110& out = probe != nullptr ? *probe : local;
  out = SettingsPanelProbe110();
  if (settings == nullptr) {
    out.error = detail::null_target("render_settings_panel110");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_settings_panel110");
    return out.error;
  }
  const std::string valid =
      validate_settings110(*settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const std::uint64_t revision_before = settings->revision;
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::TextUnformatted("Editor Settings");
  ImGui::SameLine();
  ImGui::TextDisabled("revision %llu",
                      static_cast<unsigned long long>(
                          settings->revision));

  // Appearance: theme + language.
  ImGui::SeparatorText("Appearance");
  ++out.sections;
  ImGui::TextUnformatted("Theme");
  const theme108::ThemeId theme_ids[3] = {
      theme108::ThemeId::Dark, theme108::ThemeId::Light,
      theme108::ThemeId::HighContrast};
  const char* theme_labels[3] = {"Dark", "Light",
                                 "High Contrast"};
  for (int i = 0; i < 3; ++i) {
    if (i > 0) ImGui::SameLine();
    const bool active = settings->theme.current == theme_ids[i];
    if (ImGui::RadioButton(theme_labels[i], active)) {
      const std::string error =
          set_theme110(settings, theme_ids[i], registry);
      if (!error.empty()) out.last_error = error;
    }
    if (theme_ids[i] == theme108::ThemeId::Light)
      detail::store_rect(ImGui::GetItemRectMin(),
                         ImGui::GetItemRectMax(),
                         &out.theme_light_x0,
                         &out.theme_light_y0,
                         &out.theme_light_x1,
                         &out.theme_light_y1);
    ++out.theme_items;
  }
  ImGui::TextUnformatted("Language");
  const i18n106::Language languages[2] = {
      i18n106::Language::En, i18n106::Language::ZhCn};
  // ASCII labels: the headless default font has no
  // CJK glyphs (see header comment).
  const char* language_labels[2] = {"English (en)",
                                    "Chinese (zh-CN)"};
  for (int i = 0; i < 2; ++i) {
    if (i > 0) ImGui::SameLine();
    const bool active =
        settings->language.current == languages[i];
    if (ImGui::RadioButton(language_labels[i], active)) {
      const std::string error =
          set_language110(settings, languages[i], registry);
      if (!error.empty()) out.last_error = error;
    }
    if (languages[i] == i18n106::Language::ZhCn)
      detail::store_rect(ImGui::GetItemRectMin(),
                         ImGui::GetItemRectMax(),
                         &out.language_zh_x0,
                         &out.language_zh_y0,
                         &out.language_zh_x1,
                         &out.language_zh_y1);
    ++out.language_items;
  }

  // Display: DPI scale.
  ImGui::SeparatorText("Display");
  ++out.sections;
  float dpi = settings->dpi_scale();
  if (ImGui::SliderFloat("DPI scale", &dpi, 0.25f, 8.0f,
                         "%.3f")) {
    const std::string error = set_dpi_scale110(settings, dpi, registry);
    if (!error.empty()) out.last_error = error;
  }
  ImGui::Text("dpi_milli=%d theme=%s language=%s",
              settings->dpi_milli,
              theme108::theme_id_name(settings->theme.current),
              i18n106::language_tag(
                  settings->language.current));

  // Autosave (124th cut): enabled / interval /
  // payload cap rows over the settings model,
  // bilingual by the settings language. Edits go
  // through the transactional setters; a refused
  // value is named in last_error, never dropped.
  {
    const AutosaveCopy110 copy =
        autosave_copy110(settings->language.current);
    ImGui::SeparatorText(copy.section.c_str());
    ++out.sections;
    out.autosave_title = copy.section;
    bool enabled = settings->autosave.enabled;
    const std::string enabled_label =
        copy.enabled + "###settings110_autosave_enabled";
    if (ImGui::Checkbox(enabled_label.c_str(), &enabled)) {
      const std::string error =
          set_autosave_enabled110(settings, enabled,
                                  registry);
      if (!error.empty()) out.last_error = error;
    }
    detail::store_rect(ImGui::GetItemRectMin(),
                       ImGui::GetItemRectMax(),
                       &out.autosave_enabled_x0,
                       &out.autosave_enabled_y0,
                       &out.autosave_enabled_x1,
                       &out.autosave_enabled_y1);
    int interval = settings->autosave.interval_seconds;
    const std::string interval_label =
        copy.interval + "###settings110_autosave_interval";
    if (ImGui::SliderInt(
            interval_label.c_str(), &interval,
            kAutosaveIntervalMinSeconds110,
            kAutosaveIntervalMaxSeconds110, "%d")) {
      const std::string error =
          set_autosave_interval110(settings, interval,
                                   registry);
      if (!error.empty()) out.last_error = error;
    }
    detail::store_rect(ImGui::GetItemRectMin(),
                       ImGui::GetItemRectMax(),
                       &out.autosave_interval_x0,
                       &out.autosave_interval_y0,
                       &out.autosave_interval_x1,
                       &out.autosave_interval_y1);
    // Payload cap as a KiB slider (1..65536 KiB =
    // 1 KiB..64 MiB exactly): the model/ini/API
    // keep exact bytes; the row commits whole KiB.
    int payload_kib = static_cast<int>(
        settings->autosave.max_payload_bytes / 1024ull);
    const std::string payload_label =
        copy.payload + "###settings110_autosave_payload";
    if (ImGui::SliderInt(payload_label.c_str(),
                         &payload_kib, 1, 64 * 1024,
                         "%d")) {
      const std::string error =
          set_autosave_payload_cap110(
              settings,
              static_cast<std::uint64_t>(payload_kib) *
                  1024ull,
              registry);
      if (!error.empty()) out.last_error = error;
    }
    detail::store_rect(ImGui::GetItemRectMin(),
                       ImGui::GetItemRectMax(),
                       &out.autosave_payload_x0,
                       &out.autosave_payload_y0,
                       &out.autosave_payload_x1,
                       &out.autosave_payload_y1);
    out.autosave_enabled = settings->autosave.enabled;
    out.autosave_interval_seconds =
        settings->autosave.interval_seconds;
    out.autosave_payload_cap_bytes =
        settings->autosave.max_payload_bytes;
  }

  // Shortcuts: binding table + conflict status.
  ImGui::SeparatorText("Shortcuts");
  ++out.sections;
  const std::vector<ShortcutConflict110> conflicts =
      find_conflicts110(settings->shortcuts);
  out.shortcut_conflicts =
      static_cast<int>(conflicts.size());
  if (conflicts.empty()) {
    ImGui::TextDisabled("conflicts: none (%d bindings)",
                        static_cast<int>(
                            settings->shortcuts.shortcuts.size()));
  } else {
    ImGui::Text("conflicts: %d first=%s %s/%s",
                out.shortcut_conflicts,
                conflicts.front().chord.c_str(),
                conflicts.front().action_a.c_str(),
                conflicts.front().action_b.c_str());
  }
  if (ImGui::Button("Reset shortcuts to defaults")) {
    const std::string error = reset_shortcuts110(settings, registry);
    if (!error.empty()) out.last_error = error;
  }
  const float table_height = display.y * 0.34f;
  if (ImGui::BeginTable("settings110_shortcuts", 4,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_ScrollY,
                        ImVec2(0.0f, table_height))) {
    ImGui::TableSetupColumn("Action");
    ImGui::TableSetupColumn("Chord");
    ImGui::TableSetupColumn("Context");
    ImGui::TableSetupColumn("Panel");
    ImGui::TableHeadersRow();
    for (const ShortcutRow110& row :
         shortcut_rows110(*settings)) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.label.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.chord.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.context.c_str());
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(row.panel_id.c_str());
      ++out.shortcut_rows;
    }
    ImGui::EndTable();
  }

  // Layout: per-panel visibility checkboxes grouped
  // by registry category (window75 view menu model).
  ImGui::SeparatorText("Layout");
  ++out.sections;
  const window75::ViewMenu menu =
      window75::build_view_menu(registry,
                                settings->visibility);
  if (!menu.ok()) {
    out.last_error = menu.error;
  } else {
    ImGui::TextDisabled("visible panels: %d of %d",
                        static_cast<int>(menu.visible_count),
                        static_cast<int>(menu.item_count));
    const float child_height = display.y * 0.30f;
    ImGui::BeginChild("settings110_layout",
                      ImVec2(0.0f, child_height), true);
    for (const window75::ViewMenuCategory& category :
         menu.categories) {
      ImGui::TextUnformatted(category.display_name.c_str());
      for (const window75::ViewMenuItem& item :
           category.items) {
        bool visible = item.visible;
        std::string title = item.title;
        if (panel_titles != nullptr) {
          const auto found = panel_titles->find(item.panel_id);
          if (found != panel_titles->end())
            title = found->second;
        }
        const std::string label =
            title + "###settings110_" + item.panel_id;
        if (ImGui::Checkbox(label.c_str(), &visible)) {
          const std::string error = set_panel_visible110(
              settings, item.panel_id, visible, registry);
          if (!error.empty()) out.last_error = error;
        }
        ++out.panel_rows;
        if (item.visible) ++out.visible_panels;
      }
    }
    ImGui::EndChild();
  }
  if (!out.last_error.empty())
    ImGui::TextWrapped("refused: %s", out.last_error.c_str());
  out.changed = settings->revision != revision_before;
  return "";
}

// Full-window form (110th cut headless evidence):
// the body in a display-sized window. EditorApp
// mounts render_settings_body110 in its dock
// instead (111th cut). Real window / real click
// / GPU NOT_VERIFIED.
inline std::string render_settings_panel110(
    EditorSettings110* settings,
    SettingsPanelProbe110* probe,
    const registry73::PanelRegistry& registry =
        registry73::default_registry(),
    const std::map<std::string, std::string>* panel_titles =
        nullptr) {
  if (settings == nullptr)
    return detail::null_target("render_settings_panel110");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_settings_panel110");
  const std::string valid =
      validate_settings110(*settings, registry);
  if (!valid.empty()) {
    if (probe != nullptr) {
      *probe = SettingsPanelProbe110();
      probe->error = valid;
    }
    return valid;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
  ImGui::SetNextWindowSize(display);
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoCollapse;
  ImGui::Begin("Settings###settings110", nullptr, flags);
  const std::string error = render_settings_body110(
      settings, probe, registry, panel_titles);
  ImGui::End();
  return error;
}

// ---- Headless evidence frame ----------------------
struct SettingsFrame110 {
  std::string error;
  int width = 0;
  int height = 0;
  SettingsPanelProbe110 probe;
  theme109::DrawEvidence109 evidence;
  bool ok() const {
    return error.empty() && evidence.total_vtx > 0;
  }
};

// One display-less ImGui frame of the settings
// panel: default font atlas (dummy TexID, no GPU
// upload), current theme applied scaled by the
// settings DPI, panel drawn from a copy so the
// caller's settings are never mutated by
// evidence rendering. Draw data is read back and
// summarized; nothing is presented anywhere.
// Real window / real click / GPU NOT_VERIFIED.
inline SettingsFrame110 render_settings_frame110(
    const EditorSettings110& settings, int width,
    int height,
    const registry73::PanelRegistry& registry =
        registry73::default_registry()) {
  SettingsFrame110 out;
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
      validate_settings110(settings, registry);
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
    out.error = detail::err("ContextRefused",
                            "render_settings_frame110");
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
    EditorSettings110 copy = settings;
    ImGui::NewFrame();
    error = render_settings_panel110(&copy, &out.probe,
                                     registry);
    ImGui::Render();
    out.evidence =
        theme109::collect_draw_evidence(ImGui::GetDrawData());
  }
  ImGui::DestroyContext(context);
  out.error = error;
  return out;
}

inline std::string describe_frame110(
    const SettingsFrame110& frame) {
  return std::string("SettingsFrame110 ") +
         std::to_string(frame.width) + "x" +
         std::to_string(frame.height) + " sections=" +
         std::to_string(frame.probe.sections) +
         " theme_items=" +
         std::to_string(frame.probe.theme_items) +
         " language_items=" +
         std::to_string(frame.probe.language_items) +
         " shortcut_rows=" +
         std::to_string(frame.probe.shortcut_rows) +
         " conflicts=" +
         std::to_string(frame.probe.shortcut_conflicts) +
         " panel_rows=" +
         std::to_string(frame.probe.panel_rows) +
         " visible_panels=" +
         std::to_string(frame.probe.visible_panels) + " " +
         theme109::describe_evidence("draw", frame.evidence) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

}  // namespace wf::editor::settings110
