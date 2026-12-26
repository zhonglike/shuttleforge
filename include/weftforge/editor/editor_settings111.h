#pragma once

// Shuttleforge editor, 111th cut B group
// (2026-12-27): settings panel mounted in
// EditorApp + the four application ends wired.
// The 110th cut shipped the unified settings
// model (editor_settings110.h) with the panel
// headless-verified but unmounted, and named
// four unwired ends. This header is the wiring
// layer EditorApp and the headless evidence
// share, so the menu/panel the app shows and
// the frame the test renders are the same code:
//
//   1. Registry 65 -> 66. The historical
//      registry73 default stays the 65 panels of
//      cuts 51-72 (its assertions, and the
//      panels76-86 / whole87 batch records over
//      it, remain true as scoped); the app
//      registry below registers the settings
//      panel (cut 111, Interface) on top of it
//      through registry73::register_panel, so
//      EditorApp's registry, View menu, docking
//      seed and visibility state all count 66.
//      The panel is hidden by default (the
//      window75 default visible set is unchanged)
//      and renders for real through
//      settings110::render_settings_body110, so
//      labelled stubs stay 0 of 66.
//   2. Language applied to copy. The app i18n
//      table is i18n106's 111 entries plus
//      panel.settings (112 entries, 66 panel
//      titles), validated 1:1 against the app
//      registry by i18n106::validate_against_
//      sources. build_localized_copy111 resolves
//      every menu / menu-item / category / panel
//      title through i18n106::resolve; a zh
//      fallback is explicit (fallback_keys named,
//      the state counter incremented), never
//      silent. EditorApp's menu bar, View panel
//      items and settings window title read this
//      copy. Named limits: docked window titles
//      of the other panels stay their stable
//      English window75 titles (the docking seed
//      matches by title), the Theme submenu and
//      the settings panel's internal section
//      labels are not in the i18n106 table and
//      stay English, and UiContext's font atlas
//      still has no CJK glyphs, so zh copy in a
//      real window renders missing glyphs until
//      the CJK atlas route (102-106) is wired
//      into UiContext -- the headless evidence
//      frame below draws zh labels from a
//      cjk105 merged atlas subset instead, the
//      same route as the 106th cut's frame.
//   3. Shortcut rebinds dispatched. EditorApp
//      dispatches settings.shortcuts through
//      dispatch93 (the dispatch path over the
//      shortcuts73 master table; actions54 is
//      the menu-action registry whose labels the
//      i18n table covers). Rebinds go through
//      settings110::check_rebind110 (conflict /
//      reserved chord / unknown action refused
//      by name, table untouched) plus a
//      dispatchable-main-key gate: a chord whose
//      main key EditorApp never polls
//      (dispatch93::kDispatchMainKeys) is refused
//      by name instead of silently never firing.
//   4. DPI applied to UiContext. The settings
//      DPI is a user UI scale over the host DPI:
//      effective = host * settings scale, fed to
//      UiContext::begin_frame, whose reset
//      rebuilds the style from the CURRENT theme
//      (109th cut), so a DPI change never resets
//      the theme. An out-of-range product is
//      refused by name with state untouched.
//   5. Visibility applied to the dock.
//      settings.visibility is EditorApp's
//      window75 visibility state (one state, two
//      views kept in sync transactionally), so
//      layout checkboxes in the settings panel,
//      View menu toggles and panel close buttons
//      all show/hide the same docked windows.
//
// Every application is transactional: validate
// the candidate whole, then move-assign; an
// illegal value is refused by name with the live
// state untouched.
//
// Honest gaps: real window GUI NOT_VERIFIED, real
// mouse clicking NOT_VERIFIED (injected events
// only), GPU texture upload NOT_VERIFIED (dummy
// TexID, CPU draw data), real key presses
// NOT_VERIFIED, CJK glyphs in the real-window
// font atlas NOT_VERIFIED (see above), no chord-
// capture widget in the panel yet (rebind is a
// programmatic API), settings panel internal
// copy unlocalized. A3 is not authorised and is
// not done here (a3_online_authorized=false); no
// AiPolicy is widened; no claim of surpassing UE
// is made. Including this header needs the
// vendored ImGui include path; only .cpp files
// and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_panels86.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_settings110.h"
#include "weftforge/editor/editor_shortcuts73.h"
#include "weftforge/editor/editor_window75.h"

namespace wf::editor::settings111 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kLanguageWiredInApp = true;
inline constexpr bool kRebindDispatched = true;
inline constexpr bool kDpiFedToUiContext = true;
inline constexpr bool kVisibilityAppliedToDock = true;
inline constexpr bool kCjkAtlasInUiContext = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr const char* kSettingsPanelId = "settings";
inline constexpr const char* kSettingsPanelTitle =
    "Editor Settings";
inline constexpr std::size_t kHistoricalPanelCount = 65;
inline constexpr std::size_t kAppPanelCount = 66;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Settings111:") + name + ":" + ctx;
}
}  // namespace detail

// ---- App registry (66 panels) ---------------------
inline registry73::PanelEntry settings_panel_entry111() {
  registry73::PanelEntry entry;
  entry.panel_id = kSettingsPanelId;
  entry.title = kSettingsPanelTitle;
  entry.category = registry73::PanelCategory::Interface;
  entry.introduced_cut = 111;
  entry.header_file = "editor_settings111.h";
  entry.keywords =
      "settings preferences theme language dpi shortcuts";
  return entry;
}

// The registry EditorApp runs: the historical
// 65-panel registry73 default plus the settings
// panel, registered through the transactional
// register_panel (a duplicate id/header would
// refuse by name; construction here is
// deterministic and validated by the tests).
inline registry73::PanelRegistry app_registry111() {
  registry73::PanelRegistry registry =
      registry73::default_registry();
  const std::string error = registry73::register_panel(
      &registry, settings_panel_entry111());
  if (!error.empty()) {
    // Deterministic construction cannot refuse;
    // keep the historical registry rather than a
    // half-registered one if it ever does. The
    // count assertions in the tests name this.
    return registry73::default_registry();
  }
  return registry;
}

inline bool is_settings_panel111(const std::string& panel_id) {
  return panel_id == kSettingsPanelId;
}

// True when the panel has a real window: the
// panels76-86 batches plus window75's five
// (panels86::is_rendered_any, 65 panels) plus
// the settings panel rendered by this layer.
// Over the 66-panel app registry that is every
// panel, so labelled stubs stay 0.
inline bool is_rendered111(const std::string& panel_id) {
  return panels86::is_rendered_any(panel_id) ||
         is_settings_panel111(panel_id);
}

inline std::size_t stub_remaining111(
    const registry73::PanelRegistry& registry) {
  std::size_t stubs = 0;
  for (const registry73::PanelEntry& entry : registry.panels)
    if (!is_rendered111(entry.panel_id)) ++stubs;
  return stubs;
}

// Default settings over the app registry: the
// 110th cut's defaults (visibility = the five
// implemented windows; the settings panel starts
// hidden, like every non-implemented panel).
inline settings110::EditorSettings110
default_app_settings111() {
  return settings110::default_settings110();
}

// ---- App i18n table + localized copy --------------
inline i18n106::Table app_i18n_table111() {
  i18n106::Table table = i18n106::default_table();
  i18n106::Entry entry;
  entry.key = "panel.settings";
  entry.kind = i18n106::EntryKind::Panel;
  entry.en = kSettingsPanelTitle;
  entry.zh = "编辑器设置";
  table.entries.push_back(std::move(entry));
  return table;
}

// Every menu / menu-item / category / panel
// title resolved in the state's language.
// fallback_keys names every key that fell back
// to English in zh-CN (explicit, counted in the
// state); with the shipped table it is empty.
struct LocalizedCopy111 {
  std::string error;
  i18n106::Language language = i18n106::Language::En;
  std::map<std::string, std::string> labels;
  std::vector<std::string> fallback_keys;
  bool ok() const { return error.empty(); }
  std::string label(const std::string& key) const {
    const auto found = labels.find(key);
    return found == labels.end() ? std::string() : found->second;
  }
  std::string panel_title(const std::string& panel_id) const {
    return label("panel." + panel_id);
  }
  std::map<std::string, std::string> panel_titles() const {
    std::map<std::string, std::string> titles;
    for (const auto& pair : labels) {
      if (pair.first.compare(0, 6, "panel.") == 0)
        titles[pair.first.substr(6)] = pair.second;
    }
    return titles;
  }
};

inline LocalizedCopy111 build_localized_copy111(
    const i18n106::Table& table, i18n106::I18nState* state) {
  LocalizedCopy111 out;
  if (state == nullptr) {
    out.error = detail::err("NullTarget",
                            "build_localized_copy111");
    return out;
  }
  out.language = state->current;
  for (const i18n106::Entry& entry : table.entries) {
    const i18n106::ResolveResult resolved =
        i18n106::resolve(table, state, entry.key);
    if (!resolved.ok()) {
      out.error = detail::err("CopyResolveRefused",
                              resolved.error);
      out.labels.clear();
      return out;
    }
    out.labels[entry.key] = resolved.text;
    if (resolved.fallback)
      out.fallback_keys.push_back(entry.key);
  }
  return out;
}

inline LocalizedCopy111 build_localized_copy111(
    i18n106::I18nState* state) {
  return build_localized_copy111(app_i18n_table111(), state);
}

// ---- Shortcut rebind + dispatch -------------------
inline std::string chord_for_action111(
    const settings110::EditorSettings110& settings,
    const std::string& action_id) {
  for (const shortcuts73::ShortcutEntry& entry :
       settings.shortcuts.shortcuts)
    if (entry.action_id == action_id) return entry.chord;
  return "";
}

// Main keys EditorApp polls for a pressed edge
// (dispatch93::kDispatchMainKeys through
// main_key_name). A rebound chord outside this
// set could never fire in the real frame loop.
inline bool main_key_dispatchable111(
    const std::string& main_key) {
  for (KeyCode key : dispatch93::kDispatchMainKeys)
    if (main_key == dispatch93::main_key_name(key))
      return true;
  return false;
}

inline std::string chord_main_key111(const std::string& chord) {
  const std::size_t plus = chord.rfind('+');
  return plus == std::string::npos ? chord
                                   : chord.substr(plus + 1);
}

// Whole-table dispatchability: every bound chord
// must be pollable, or the refusal names the
// action and chord.
inline std::string validate_dispatchable111(
    const shortcuts73::ShortcutTable& table) {
  for (const shortcuts73::ShortcutEntry& entry :
       table.shortcuts) {
    const std::string main_key =
        chord_main_key111(entry.chord);
    if (!main_key_dispatchable111(main_key))
      return detail::err(
          "ShortcutMainKeyNotPolledRefused",
          "action=" + entry.action_id +
              " chord=" + entry.chord +
              " main_key=" + main_key);
  }
  return "";
}

// Transactional rebind for the app: the 110th
// cut's conflict / reserved / unknown checks,
// then the dispatchable gate, then commit
// against the app registry. Any refusal leaves
// the settings untouched.
inline std::string rebind_shortcut111(
    settings110::EditorSettings110* settings,
    const std::string& action_id,
    const std::string& raw_chord,
    const registry73::PanelRegistry& registry =
        app_registry111()) {
  if (settings == nullptr)
    return detail::err("NullTarget", "rebind_shortcut111");
  const settings110::RebindCheck110 check =
      settings110::check_rebind110(*settings, action_id,
                                   raw_chord);
  if (!check.ok()) return check.error;
  const std::string main_key =
      chord_main_key111(check.normalized_chord);
  if (!main_key_dispatchable111(main_key))
    return detail::err(
        "ShortcutMainKeyNotPolledRefused",
        "action=" + action_id +
            " chord=" + check.normalized_chord +
            " main_key=" + main_key);
  return settings110::rebind_shortcut110(
      settings, action_id, raw_chord, registry);
}

// Dispatch one key event against the (possibly
// rebound) settings table. Coverage is validated
// first so a table that drifted from the
// dispatch93 backends refuses by name instead of
// half-dispatching.
inline dispatch93::DispatchResult93 dispatch_rebound111(
    const settings110::EditorSettings110& settings,
    const dispatch93::KeyEvent93& event,
    dispatch93::ShortcutContext context,
    dispatch93::ShortcutHost93* host) {
  const dispatch93::CoverageReport93 coverage =
      dispatch93::validate_coverage93(settings.shortcuts);
  if (!coverage.ok()) {
    dispatch93::DispatchResult93 result;
    result.outcome = dispatch93::DispatchOutcome::ConflictRefused;
    result.context = context;
    result.chord = event.chord();
    result.message = coverage.error;
    return result;
  }
  return dispatch93::dispatch_shortcut93(
      settings.shortcuts, event, context, host);
}

// ---- DPI application ------------------------------
// Effective DPI fed to UiContext::begin_frame:
// host DPI scaled by the settings user scale.
// Both the host value and the product must stay
// inside the shared 0.25..8 bound; anything else
// is refused by name and *out is untouched.
inline std::string effective_dpi111(
    float host_dpi,
    const settings110::EditorSettings110& settings,
    float* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "effective_dpi111");
  if (!std::isfinite(host_dpi) || host_dpi < 0.25f ||
      host_dpi > 8.0f)
    return detail::err("HostDpiRefused",
                       "host_dpi=" +
                           std::to_string(host_dpi) +
                           " supported=0.25..8");
  const float effective = host_dpi * settings.dpi_scale();
  if (!std::isfinite(effective) || effective < 0.25f ||
      effective > 8.0f)
    return detail::err(
        "EffectiveDpiRefused",
        "host_dpi=" + std::to_string(host_dpi) +
            " dpi_milli=" +
            std::to_string(settings.dpi_milli) +
            " effective=" + std::to_string(effective) +
            " supported=0.25..8");
  *out = effective;
  return "";
}

// ---- Visibility application -----------------------
// Push the settings visibility into EditorApp's
// window75 state. Validated whole first; a
// refusal leaves *out untouched.
inline std::string apply_visibility111(
    const settings110::EditorSettings110& settings,
    window75::PanelVisibility* out,
    const registry73::PanelRegistry& registry =
        app_registry111()) {
  if (out == nullptr)
    return detail::err("NullTarget", "apply_visibility111");
  const std::string error =
      settings110::validate_settings110(settings, registry);
  if (!error.empty()) return error;
  window75::PanelVisibility candidate = settings.visibility;
  *out = std::move(candidate);
  return "";
}

inline std::string describe111(
    const settings110::EditorSettings110& settings,
    const registry73::PanelRegistry& registry =
        app_registry111()) {
  return std::string("Settings111 panels=") +
         std::to_string(registry.panels.size()) +
         " implemented=" +
         std::to_string(registry.panels.size() -
                        stub_remaining111(registry)) +
         " stubs=" +
         std::to_string(stub_remaining111(registry)) +
         " settings_visible=" +
         (window75::is_visible(settings.visibility,
                               kSettingsPanelId)
              ? "true"
              : "false") +
         " " + settings110::describe_settings110(settings) +
         " mounted=true language_wired=true"
         " rebind_dispatched=true dpi_fed=true"
         " visibility_applied=true"
         " cjk_atlas_in_ui_context=false"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Settings panel window (docked form) ----------
// The window EditorApp submits when the settings
// panel is visible: localized title over the
// stable ###settings id (dock seed matches the
// id), body from the 110th cut. *open is the
// window close button; the caller folds a close
// back into the visibility state.
inline std::string render_settings_window111(
    settings110::EditorSettings110* settings,
    settings110::SettingsPanelProbe110* probe,
    const std::string& localized_title,
    const std::map<std::string, std::string>* panel_titles,
    bool* open,
    const registry73::PanelRegistry& registry =
        app_registry111()) {
  if (settings == nullptr)
    return detail::err("NullTarget",
                       "render_settings_window111");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_settings_window111");
  const std::string valid =
      settings110::validate_settings110(*settings, registry);
  if (!valid.empty()) {
    if (probe != nullptr) {
      *probe = settings110::SettingsPanelProbe110();
      probe->error = valid;
    }
    return valid;
  }
  const std::string title =
      (localized_title.empty() ? std::string(kSettingsPanelTitle)
                               : localized_title) +
      "###settings";
  std::string error;
  if (ImGui::Begin(title.c_str(), open,
                   ImGuiWindowFlags_NoCollapse)) {
    error = settings110::render_settings_body110(
        settings, probe, registry, panel_titles);
  } else if (probe != nullptr) {
    // Collapsed/docked-away tab: body not drawn
    // this frame, probe says so with zero counts.
    *probe = settings110::SettingsPanelProbe110();
  }
  ImGui::End();
  return error;
}

// ---- Whole-window evidence frame ------------------
// Panel titles drawn in the evidence frame's
// left column (the implemented windows plus a
// few registry panels), in draw order.
inline constexpr const char* kEvidencePanelIds[] = {
    "outliner_drag", "details_extract", "viewport_panel",
    "content_thumb", "script_vm",       "material_graph",
    "lighting",      "localization"};
inline constexpr const char* kEvidenceMenuKeys[] = {
    "menu.file", "menu.edit", "menu.view"};

// Unique CJK codepoints the evidence frame draws
// for this copy (menus + left panel titles +
// settings title), for the cjk105 merged atlas.
// Empty in English. The set stays inside the
// cjk105 64-glyph cap; the test asserts it.
inline std::vector<std::uint32_t> evidence_codepoints111(
    const LocalizedCopy111& copy) {
  std::vector<std::uint32_t> cps;
  const auto collect = [&cps](const std::string& text) {
    std::vector<std::uint32_t> decoded;
    if (!i18n106::decode_utf8(text, &decoded).empty()) return;
    for (std::uint32_t cp : decoded)
      if (i18n106::is_cjk_codepoint(cp)) cps.push_back(cp);
  };
  for (const char* key : kEvidenceMenuKeys)
    collect(copy.label(key));
  for (const char* id : kEvidencePanelIds)
    collect(copy.panel_title(id));
  collect(copy.panel_title(kSettingsPanelId));
  std::sort(cps.begin(), cps.end());
  cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
  return cps;
}

struct WholeWindowProbe111 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  int cjk_glyph_quads = 0;
  std::size_t view_menu_items = 0;
  settings110::SettingsPanelProbe110 settings;
  bool ok() const { return error.empty(); }
};

namespace detail {
// Draw one localized label at (x, baseline): CJK
// glyph quads from the merged atlas when the
// label has CJK and a merge is given (the 106th
// cut route), plain ImGui text otherwise.
// Returns the advance width used.
inline float draw_label111(ImDrawList* draw_list,
                           const std::string& text, float x,
                           float baseline, ImU32 color,
                           const cjk105::AtlasMerge* merge,
                           int* glyph_quads) {
  std::vector<std::uint32_t> cps;
  bool has_cjk = false;
  if (i18n106::decode_utf8(text, &cps).empty())
    for (std::uint32_t cp : cps)
      if (i18n106::is_cjk_codepoint(cp)) has_cjk = true;
  if (!has_cjk || merge == nullptr || !merge->ok()) {
    const ImVec2 size = ImGui::CalcTextSize(text.c_str());
    draw_list->AddText(ImVec2(x, baseline - size.y), color,
                       text.c_str());
    return size.x;
  }
  float cursor = x;
  for (std::uint32_t cp : cps) {
    if (!i18n106::is_cjk_codepoint(cp)) {
      // ASCII inside a CJK label (e.g. AICL):
      // one default-font char at the cursor.
      char buffer[2] = {static_cast<char>(cp), '\0'};
      const ImVec2 size = ImGui::CalcTextSize(buffer);
      draw_list->AddText(ImVec2(cursor, baseline - size.y),
                         color, buffer);
      cursor += size.x;
      continue;
    }
    const cjk105::AtlasEntry* entry = merge->find(cp);
    if (entry == nullptr) continue;
    const ImVec2 p_min(cursor + entry->bearing_x,
                       baseline - entry->bearing_y);
    const ImVec2 p_max(p_min.x + entry->width,
                       p_min.y + entry->height);
    draw_list->AddImage(
        merge->atlas->TexID, p_min, p_max,
        ImVec2(entry->uv_min_x, entry->uv_min_y),
        ImVec2(entry->uv_max_x, entry->uv_max_y), color);
    cursor += entry->advance_px;
    if (glyph_quads != nullptr) ++*glyph_quads;
  }
  return cursor - x;
}
}  // namespace detail

// One whole-editor-window frame inside an
// already-begun ImGui frame: localized menu bar
// (File / Edit / View + Panels count), left
// column of localized panel titles, and the
// settings panel open on the right with its
// real body (theme/language radios, DPI slider,
// shortcut table, layout checkboxes over all 66
// panels; layout rows keep English titles in
// the evidence frame because all 66 zh titles
// exceed the cjk105 glyph cap -- EditorApp
// passes the localized title map instead). This mirrors the editor chrome for
// evidence; it is not EditorApp::frame (which
// needs an RHI device). The caller applies the
// theme style and, for zh, creates the context
// on a cjk105 merged atlas and passes the merge
// so CJK labels draw as glyph quads. Real
// window / real click / GPU NOT_VERIFIED.
inline std::string render_whole_window111(
    settings110::EditorSettings110* settings,
    const LocalizedCopy111& copy,
    const cjk105::AtlasMerge* merge,
    WholeWindowProbe111* probe,
    const registry73::PanelRegistry& registry =
        app_registry111()) {
  WholeWindowProbe111 local;
  WholeWindowProbe111& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe111();
  if (settings == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window111");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window111");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(*settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry,
                                settings->visibility);
  out.view_menu_items = view_menu.item_count;

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const ImU32 text_color =
      ImGui::GetColorU32(ImGuiCol_Text);
  // Menu bar: real menus with localized labels.
  // In zh the default font has no CJK glyphs, so
  // the label text is covered with glyph quads
  // from the merged atlas (foreground list).
  struct LabelRect {
    std::string text;
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
  };
  std::vector<LabelRect> menu_rects;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : kEvidenceMenuKeys) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      LabelRect rect;
      rect.text = label;
      rect.x = ImGui::GetItemRectMin().x;
      rect.y = ImGui::GetItemRectMin().y;
      rect.width = ImGui::GetItemRectMax().x - rect.x;
      rect.height = ImGui::GetItemRectMax().y - rect.y;
      menu_rects.push_back(rect);
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 300.0f;
  const float body_height = display.y - menu_height;

  // Left column: localized panel titles.
  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels111", nullptr,
                   panel_flags)) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    float y = ImGui::GetCursorScreenPos().y + 16.0f;
    const float x = ImGui::GetCursorScreenPos().x + 4.0f;
    for (const char* id : kEvidencePanelIds) {
      detail::draw_label111(draw_list, copy.panel_title(id), x,
                            y, text_color, merge,
                            &out.cjk_glyph_quads);
      ++out.panel_titles;
      y += 24.0f;
    }
    ImGui::Dummy(ImVec2(left_width - 16.0f,
                        24.0f * out.panel_titles));
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=0", out.view_menu_items);
    ImGui::Text("theme=%s language=%s dpi_milli=%d",
                theme108::theme_id_name(
                    settings->theme.current),
                i18n106::language_tag(
                    settings->language.current),
                settings->dpi_milli);
  }
  ImGui::End();

  // Settings panel open on the right.
  ImGui::SetNextWindowPos(
      ImVec2(left_width, menu_height), ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  bool open = true;
  const std::string error = render_settings_window111(
      settings, &out.settings,
      copy.panel_title(kSettingsPanelId), nullptr, &open,
      registry);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }

  // Cover the zh menu labels + settings title
  // with glyph quads (the text underneath has no
  // CJK glyphs in the default font).
  if (merge != nullptr && merge->ok() &&
      copy.language == i18n106::Language::ZhCn) {
    ImDrawList* foreground = ImGui::GetForegroundDrawList();
    const ImU32 menu_bg =
        ImGui::GetColorU32(ImGuiCol_MenuBarBg);
    for (const LabelRect& rect : menu_rects) {
      foreground->AddRectFilled(
          ImVec2(rect.x, rect.y),
          ImVec2(rect.x + rect.width, rect.y + rect.height),
          menu_bg);
      detail::draw_label111(
          foreground, rect.text, rect.x + 4.0f,
          rect.y + rect.height - 3.0f, text_color, merge,
          &out.cjk_glyph_quads);
    }
    const ImU32 title_bg =
        ImGui::GetColorU32(ImGuiCol_TitleBgActive);
    foreground->AddRectFilled(
        ImVec2(left_width + 4.0f, menu_height + 2.0f),
        ImVec2(left_width + 170.0f,
               menu_height + menu_height - 2.0f),
        title_bg);
    detail::draw_label111(
        foreground, copy.panel_title(kSettingsPanelId),
        left_width + 10.0f, menu_height + menu_height - 5.0f,
        text_color, merge, &out.cjk_glyph_quads);
  }
  return "";
}

}  // namespace wf::editor::settings111
