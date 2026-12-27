#pragma once

// Shuttleforge editor step 33 (eighty-fifth cut B
// group, 2026-12-26): tenth batch of real ImGui
// rendering for registry panels that were data-layer
// stubs after the eighty-fourth cut. The seven panels
// are the first seven of the remaining stub set in
// registry sorted order (panels84::stub_panels84,
// category name then cut then id), each drawn from
// its existing data layer, never from invented rows:
//
//   cjk_font (CJK font gap plan) -- cjk53 system-font
//     candidates per platform (presence unprobed
//     until the user probes read-only), required
//     glyph-range rows against the embedded latin
//     coverage, missing-codepoint rows for sample
//     text, and the atlas merge plan validation.
//     bundled=false, redistributed=false, copied=
//     false, merged=false; copying/bundling a system
//     font and merging into the atlas are refused by
//     name, atlas merge NOT_VERIFIED.
//   localization (Localization) -- l10n62 LocPanel
//     starting empty (the reference locale is not
//     listed yet, named in the window): locale rows
//     with coverage bars, entry rows, missing/extra/
//     placeholder report rows and the export manifest
//     preview with digest. exported=false,
//     written=false, applied=false; writing the
//     manifest and applying a locale are refused by
//     name, real locale presentation NOT_VERIFIED.
//   build (Build packaging) -- build61 BuildPanel
//     starting empty: profile rows, bake-entry rows
//     with size bars, the bake manifest preview and
//     the ordered build-plan steps. built=false,
//     packaged=false, written=false; executing a
//     build/package is refused by name, real builds
//     NOT_VERIFIED.
//   network (Network session) -- network63
//     NetworkPanel at its defaults (offline, no
//     entries): session config editing, the session
//     state machine model, replication entry rows
//     and the bandwidth estimate with per-entry cost
//     bars. transport_attached=false,
//     socket_opened=false; opening a real transport
//     is refused by name by the data layer, real
//     networking NOT_VERIFIED.
//   scene_doc (Scene document) -- scenedoc59
//     SceneDocument starting unnamed and empty (the
//     name gap is named in the window): asset and
//     entity rows, transactional editing, the
//     save_to_text preview and its load_from_text
//     round-trip, migration steps for older
//     versions. written=false, loaded_from_file=
//     false, uploaded=false; scene file IO and GPU
//     upload are refused by name, file IO and real
//     GPU NOT_VERIFIED.
//   save (Save slots) -- save63 SavePanel starting
//     empty: slot rows with checksum/verify/load-
//     plan state and payload bars, recorded migration
//     steps, overwrite/delete confirmation gates.
//     written_to_disk=false, loaded=false; flushing
//     to disk is refused by name by the data layer
//     and loading into the game is refused by name,
//     real file IO NOT_VERIFIED.
//   plugin (Plugin manifests) -- plugin58
//     PluginCatalog starting empty: manifest rows,
//     permission rows against the deny policy,
//     dependency rows and the resolved load order.
//     The catalog has no iteration accessor, so
//     PluginDocument below keeps the authored id
//     index beside it and every edit goes through
//     add/remove on a candidate catalog (denied
//     permissions refused by name, document
//     untouched). loaded=false, executed=false;
//     loading/executing plugin code is refused by
//     name, dynamic load and sandbox NOT_VERIFIED.
//
// All seven were verified against the registry and
// the panels76..84 rendered sets before this batch:
// none was already implemented, so implemented
// panels are 53 + 7 = 60 of 65 and the remaining
// data-layer stubs are 5; stub_panels85 below is
// the stub set EditorApp still submits as labelled
// stubs. Window titles stay the window75 titles
// ("Title###panel_id") so the docking seed tab
// assignment still lands; the panel name above is
// the in-window heading. Documents start empty or
// at their data layer's own defaults and draw their
// named empty states; nothing is fabricated to fill
// a panel (Add/Author buttons author rows with
// data-layer defaults on user action only).
// Caliber: kRealWindowVerified stays false -- the
// VM has no DISPLAY, real-window GUI rendering is
// NOT_VERIFIED, and real clicks are not verified
// either. What is verified headless
// (tests/test_editor85.cpp) is that each draw
// function submits real ImGui vertices/draw
// commands for real data-layer rows in a headless
// ImGui context. A3 stays unauthorized; no
// AiPolicy is widened. Header-only; the vendored
// ImGui is the docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_build61.h"
#include "weftforge/editor/editor_cjk_font53.h"
#include "weftforge/editor/editor_i18ncheck150.h"
#include "weftforge/editor/editor_localization62.h"
#include "weftforge/editor/editor_network63.h"
#include "weftforge/editor/editor_panels84.h"
#include "weftforge/editor/editor_plugin58.h"
#include "weftforge/editor/editor_save63.h"
#include "weftforge/editor/editor_saveslot152.h"
#include "weftforge/editor/editor_scene_doc59.h"

namespace wf::editor::panels85 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels84's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels84::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels84::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

inline constexpr RenderedPanel kRenderedPanels[] = {
    {"cjk_font", "CJK font gap plan",
     "editor_cjk_font53.h"},
    {"localization", "Localization",
     "editor_localization62.h"},
    {"build", "Build packaging", "editor_build61.h"},
    {"network", "Network session",
     "editor_network63.h"},
    {"scene_doc", "Scene document",
     "editor_scene_doc59.h"},
    {"save", "Save slots", "editor_save63.h"},
    {"plugin", "Plugin manifests",
     "editor_plugin58.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: panels84 total
// plus the seven newly rendered stubs (none of the
// seven was already implemented; validate_rendered
// checks that against every earlier batch).
inline constexpr std::size_t kImplementedTotal =
    panels84::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered85(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch so far (window75, panels76..84 or this one).
inline bool is_rendered_any(const std::string& panel_id) {
  return panels84::is_rendered_any(panel_id) ||
         is_rendered85(panel_id);
}

// "" when every rendered id exists in the registry
// and none collides with an earlier batch's window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels84::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels85UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels84::is_rendered_any(panel.panel_id))
      return std::string("Panels85AlreadyImplemented:id=") +
             panel.panel_id;
  }
  return "";
}

// Data-layer stubs remaining after this batch:
// registry panels with no real window at all.
inline std::size_t stub_remaining_count(
    const reg::PanelRegistry& registry) {
  if (registry.panels.size() <= kImplementedTotal) return 0;
  return registry.panels.size() - kImplementedTotal;
}

// Visible panels EditorApp still submits as labelled
// data-layer stubs (panels84 stub set minus the seven
// rendered here), in registry sorted order.
inline std::vector<reg::PanelEntry> stub_panels85(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels84::stub_panels84(registry, visibility))
    if (!is_rendered85(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header as new windows,
// registry sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered85(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels85(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels85 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered85=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels85(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

inline bool slider_float(const char* label, float* value,
                         float lo, float hi,
                         const char* fmt) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderFloat(label, value, lo, hi, fmt);
}

inline bool slider_int(const char* label, int* value, int lo,
                       int hi) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderInt(label, value, lo, hi);
}

inline void error_line(const std::string& error) {
  if (!error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s",
                       error.c_str());
}

// First "<prefix>_<n>" id (n from *next) the exists
// predicate does not know; *next advances past it.
template <typename Exists>
std::string unique_id(const char* prefix, int* next,
                      Exists&& exists) {
  for (;;) {
    const std::string id =
        std::string(prefix) + "_" + std::to_string(*next);
    ++(*next);
    if (!exists(id)) return id;
  }
}

// Enum combo over a name table; returns true and
// writes *index when the user picks another entry.
inline bool combo_index(const char* label, int* index,
                        const char* const* names, int count) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::Combo(label, index, names, count);
}

inline float clamp01(float value) {
  return std::clamp(value, 0.0f, 1.0f);
}

inline bool text_input(const char* label, char* buffer,
                       std::size_t capacity) {
  ImGui::SetNextItemWidth(220.0f);
  return ImGui::InputText(
      label, buffer, capacity,
      ImGuiInputTextFlags_EnterReturnsTrue);
}

inline void copy_to_buffer(char* buffer, std::size_t capacity,
                           const std::string& value) {
  std::snprintf(buffer, capacity, "%s", value.c_str());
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

inline void bar(float fraction, const char* overlay) {
  ImGui::ProgressBar(clamp01(fraction), ImVec2(180.0f, 0.0f),
                     overlay);
}

}  // namespace detail

// ---- CJK font gap plan (cjk_font) ------------------
// View state only; candidates and required ranges
// come from cjk53. Presence is unprobed until the
// user probes (read-only stat through the data
// layer); provided coverage starts at the embedded
// latin range the data layer documents, so every
// CJK range shows as missing by name until a real
// font's coverage is supplied by a future cut.
struct CjkFontState {
  int platform_index = 0;  // linux / windows / macos
  bool probed = false;
  cjk53::CjkFontSelection selection;
  std::vector<cjk53::FontProbeResult> probes;
  float size_px = 26.0f;
  char sample[256] = {};
  std::string last_error;
};

struct CjkFontResult {
  DrawResult draw;  // rows = candidates + ranges
  std::size_t candidate_rows = 0;
  std::size_t range_rows = 0;
  std::size_t covered_ranges = 0;
  std::size_t missing_ranges = 0;
  std::size_t missing_codepoints = 0;
  bool probed = false;
  bool selected_found = false;
  bool bundled = false;        // never bundled here
  bool redistributed = false;  // never redistributed
  bool copied = false;         // never copied here
  bool merged = false;         // atlas merge not done
  std::string selection_error;
  std::string coverage_error;
  std::string merge_error;
  std::string sample_error;
};

inline cjk53::FontPlatform cjk_platform(
    const CjkFontState& state) {
  switch (state.platform_index) {
    case 1: return cjk53::FontPlatform::Windows;
    case 2: return cjk53::FontPlatform::MacOS;
    default: return cjk53::FontPlatform::Linux;
  }
}

// Coverage the embedded default font provides, per
// the data layer: latin_basic only. Nothing wider
// is claimed for it.
inline std::vector<cjk53::GlyphRange> cjk_provided_ranges() {
  return {cjk53::required_glyph_ranges().front()};
}

// Probe the platform candidates read-only through
// the injectable data-layer probe and record the
// selection (or its named CjkFontMissing refusal).
inline std::string probe_cjk_font(
    CjkFontState* state,
    const cjk53::FontProbeFn& probe =
        cjk53::probe_font_path_readonly) {
  if (state == nullptr)
    return "Panels85NullRefused:cjk_font_probe";
  const cjk53::FontPlatform platform = cjk_platform(*state);
  state->probes.clear();
  for (const cjk53::CjkFontCandidate& candidate :
       cjk53::system_cjk_candidates(platform))
    state->probes.push_back(probe(candidate.path));
  state->selection =
      cjk53::select_system_cjk_font(platform, probe);
  state->probed = true;
  return state->selection.error;
}

// Copying or bundling a system font is refused by
// name; system fonts are used in place only.
inline std::string refuse_bundle_cjk_font() {
  return "CjkFontRedistributionRefused:system fonts are "
         "used in place, never bundled or redistributed"
         ":bundled=false:redistributed=false:copied=false";
}

// Merging into the ImGui atlas lives in ui_context
// and is refused by name in this layer.
inline std::string refuse_merge_cjk_atlas(
    const CjkFontState& state) {
  return std::string("CjkFontAtlasMergeRefused:platform=") +
         cjk53::font_platform_name(cjk_platform(state)) +
         ":merged=false:atlas_merge=NOT_VERIFIED";
}

inline CjkFontResult draw_cjk_font_gap_plan(
    const char* window_title, CjkFontState* state) {
  CjkFontResult result;
  if (state == nullptr) {
    result.draw.error = "Panels85NullRefused:cjk_font";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("CJK font gap plan");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(system font in place only; bundled=false, "
        "redistributed=false, merged=false, atlas "
        "merge NOT_VERIFIED)");
    const char* platforms[3] = {"linux", "windows", "macos"};
    int platform_index = state->platform_index;
    if (detail::combo_index("Platform", &platform_index,
                            platforms, 3)) {
      state->platform_index = platform_index;
      state->probed = false;
      state->probes.clear();
      state->selection = cjk53::CjkFontSelection{};
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Probe System Fonts"))
      state->last_error = probe_cjk_font(state);
    result.probed = state->probed;
    result.selected_found =
        state->probed && state->selection.ok();
    result.selection_error =
        state->probed ? state->selection.error : "";

    ImGui::Separator();
    ImGui::TextUnformatted("System font candidates");
    if (!state->probed)
      ImGui::TextDisabled(
          "Not probed yet (well-known paths only; "
          "presence is observed by the probe, never "
          "assumed)");
    const std::vector<cjk53::CjkFontCandidate> candidates =
        cjk53::system_cjk_candidates(cjk_platform(*state));
    for (std::size_t i = 0; i < candidates.size(); ++i) {
      const cjk53::CjkFontCandidate& candidate = candidates[i];
      ImGui::PushID(static_cast<int>(i));
      char label[640];
      if (state->probed && i < state->probes.size()) {
        const cjk53::FontProbeResult& probe = state->probes[i];
        std::snprintf(
            label, sizeof(label), "%s [%s] exists=%s size=%llu",
            candidate.family.c_str(), candidate.path.c_str(),
            probe.exists ? "true" : "false",
            static_cast<unsigned long long>(probe.size_bytes));
      } else {
        std::snprintf(label, sizeof(label), "%s [%s] unprobed",
                      candidate.family.c_str(),
                      candidate.path.c_str());
      }
      const bool selected =
          result.selected_found &&
          state->selection.selected.path == candidate.path;
      ImGui::Selectable(label, selected);
      ++result.candidate_rows;
      ++result.draw.rows_shown;
      ImGui::PopID();
    }
    if (result.selected_found)
      ImGui::TextDisabled(
          "selected=%s tried=%lld redistributed=false",
          state->selection.selected.path.c_str(),
          static_cast<long long>(state->selection.tried));
    else if (state->probed)
      detail::error_line(state->selection.error);

    ImGui::Separator();
    ImGui::TextUnformatted("Required glyph ranges");
    const std::vector<cjk53::GlyphRange> provided =
        cjk_provided_ranges();
    const cjk53::CoverageReport coverage =
        cjk53::check_glyph_coverage(provided);
    result.coverage_error = coverage.error;
    result.covered_ranges = coverage.covered_names.size();
    result.missing_ranges = coverage.missing_names.size();
    for (const cjk53::GlyphRange& range :
         cjk53::required_glyph_ranges()) {
      const bool covered =
          cjk53::range_covered(range, provided);
      char label[256];
      std::snprintf(label, sizeof(label),
                    "%s U+%04X..U+%04X %s", range.name,
                    static_cast<unsigned>(range.lo),
                    static_cast<unsigned>(range.hi),
                    covered ? "covered" : "MISSING");
      ImGui::Selectable(label, covered);
      ++result.range_rows;
      ++result.draw.rows_shown;
    }
    detail::error_line(coverage.error);

    ImGui::Separator();
    ImGui::TextUnformatted("Sample text coverage");
    detail::text_input("Sample", state->sample,
                       sizeof(state->sample));
    std::string sample_error;
    const auto missing = cjk53::missing_codepoints(
        state->sample, provided, &sample_error);
    result.sample_error = sample_error;
    if (!missing.has_value()) {
      detail::error_line(sample_error);
    } else if (state->sample[0] == '\0') {
      ImGui::TextDisabled(
          "No sample text (type text to list the "
          "codepoints the embedded font cannot render)");
    } else {
      result.missing_codepoints = missing->size();
      for (char32_t cp : *missing) {
        ImGui::TextDisabled("missing U+%04X",
                            static_cast<unsigned>(cp));
        ++result.draw.rows_shown;
      }
      if (missing->empty())
        ImGui::TextDisabled(
            "sample fully covered by the embedded font");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Atlas merge plan (data only)");
    float size_px = state->size_px;
    if (detail::slider_float("Size px", &size_px, 8.0f,
                             64.0f, "%.0f"))
      state->size_px = size_px;
    cjk53::FontMergePlan plan;
    plan.size_px = state->size_px;
    if (result.selected_found)
      plan.cjk_font_path = state->selection.selected.path;
    plan.glyph_ranges = cjk53::required_glyph_ranges();
    result.merge_error =
        cjk53::validate_font_merge_plan(plan, provided);
    ImGui::TextDisabled(
        "base=%s cjk_path=%s merge_mode=true "
        "redistribute=false",
        plan.base_font.c_str(),
        plan.cjk_font_path.empty()
            ? "(none selected)"
            : plan.cjk_font_path.c_str());
    detail::error_line(result.merge_error);
    if (ImGui::SmallButton("Copy Font Into Project"))
      state->last_error = refuse_bundle_cjk_font();
    ImGui::SameLine();
    if (ImGui::SmallButton("Merge Into Atlas"))
      state->last_error = refuse_merge_cjk_atlas(*state);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(both refused by name in this layer)");
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

// ---- Localization (localization) -------------------
// The document starts empty: reference_locale is
// the data layer default "en" but no locale is
// listed yet, so validation names that gap until
// the user adds the reference locale. Entries are
// authored on user action only.
struct LocalizationState {
  char locale_input[32] = {};
  char key_input[128] = {};
  char text_input[512] = {};
  std::string selected_locale;  // empty = reference
  bool allow_incomplete = false;
  l10n62::ExportResult last_export;
  bool has_export = false;
  std::string last_error;
  // 150th cut: string-table check section state
  // (missing / placeholder diagnostics, coverage),
  // drawn below the l10n62 editor.
  i18ncheck150::State150 i18ncheck150 =
      i18ncheck150::make_default_state150();
};

struct LocalizationResult {
  DrawResult draw;  // rows = locales + entries + issues
  std::size_t locale_rows = 0;
  std::size_t entry_rows = 0;
  std::size_t coverage_rows = 0;
  std::size_t missing_rows = 0;
  std::size_t extra_rows = 0;
  std::size_t mismatch_rows = 0;
  std::size_t manifest_lines = 0;
  bool exported = false;  // manifest text is data only
  bool written = false;   // nothing is written here
  bool applied = false;   // no locale is applied here
  std::string validate_error;
  std::string export_error;
  std::string export_digest;
  // 150th cut: string-table check section probe,
  // filled by draw_localization (section of that
  // panel, registry stays 68).
  i18ncheck150::Probe150 i18ncheck150_probe;
};

// Author a locale through the transactional data
// API; refusals leave the document untouched.
inline std::string author_locale(l10n62::LocPanel* panel,
                                 const std::string& locale) {
  if (panel == nullptr)
    return "Panels85NullRefused:localization_locale";
  return l10n62::add_locale(panel, locale);
}

// Author a plain entry on user action only.
inline std::string author_loc_entry(
    l10n62::LocPanel* panel, const std::string& locale,
    const std::string& key, const std::string& text) {
  if (panel == nullptr)
    return "Panels85NullRefused:localization_entry";
  l10n62::LocEntry entry;
  entry.locale = locale;
  entry.key = key;
  entry.text = text;
  return l10n62::add_entry(panel, entry);
}

// Writing the manifest to a file is refused by
// name; the manifest text stays in memory.
inline std::string refuse_write_loc_manifest(
    const l10n62::LocPanel& panel) {
  return "LocManifestWriteRefused:locales=" +
         std::to_string(panel.locales.size()) +
         ":entries=" + std::to_string(panel.entries.size()) +
         ":written=false:file_io=NOT_VERIFIED";
}

// Applying a locale to the running editor is
// refused by name in this layer.
inline std::string refuse_apply_locale(
    const l10n62::LocPanel& panel) {
  return "LocApplyRefused:reference_locale=" +
         panel.reference_locale +
         ":applied=false"
         ":real_locale_presentation=NOT_VERIFIED";
}

inline LocalizationResult draw_localization(
    const char* window_title, LocalizationState* state,
    l10n62::LocPanel* panel) {
  LocalizationResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels85NullRefused:localization";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Localization");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(exported=false, written=false, "
        "applied=false, real locale presentation "
        "NOT_VERIFIED)");
    result.validate_error = l10n62::validate_panel(*panel);
    const l10n62::LocReport report = l10n62::report(*panel);
    const std::vector<l10n62::LocaleCoverage> coverage =
        l10n62::coverage(*panel);

    ImGui::Separator();
    ImGui::TextUnformatted("Locales");
    if (panel->locales.empty())
      ImGui::TextDisabled(
          "No locales yet (empty document; add the "
          "reference locale first, nothing is "
          "invented)");
    for (const std::string& locale : panel->locales) {
      ImGui::PushID(locale.c_str());
      char label[256];
      std::snprintf(label, sizeof(label), "%s%s",
                    locale.c_str(),
                    locale == panel->reference_locale
                        ? " (reference)"
                        : "");
      if (ImGui::Selectable(
              label, state->selected_locale == locale))
        state->selected_locale = locale;
      ++result.locale_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Set Reference"))
        state->last_error =
            l10n62::set_reference_locale(panel, locale);
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Locale"))
        state->last_error =
            l10n62::remove_locale(panel, locale);
      ImGui::PopID();
    }
    for (const l10n62::LocaleCoverage& row : coverage) {
      char overlay[128];
      std::snprintf(overlay, sizeof(overlay), "%s %zu/%zu",
                    row.locale.c_str(), row.translated,
                    row.reference_keys);
      detail::bar(static_cast<float>(
                      row.coverage_basis_points) /
                      10000.0f,
                  overlay);
      ++result.coverage_rows;
      ++result.draw.rows_shown;
    }
    const bool locale_submitted = detail::text_input(
        "Locale", state->locale_input,
        sizeof(state->locale_input));
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Locale") || locale_submitted)
      state->last_error =
          author_locale(panel, state->locale_input);

    ImGui::Separator();
    ImGui::TextUnformatted("Entries");
    if (panel->entries.empty())
      ImGui::TextDisabled(
          "No entries yet (no string table rows are "
          "invented)");
    for (const l10n62::LocEntry& entry : panel->entries) {
      const std::string id = entry.locale + "/" + entry.key;
      ImGui::PushID(id.c_str());
      char label[768];
      if (entry.is_plural) {
        std::snprintf(label, sizeof(label),
                      "%s %s plural forms=%zu",
                      entry.locale.c_str(), entry.key.c_str(),
                      entry.forms.size());
      } else {
        std::snprintf(label, sizeof(label), "%s %s = %s",
                      entry.locale.c_str(), entry.key.c_str(),
                      entry.text.c_str());
      }
      ImGui::Selectable(label, false);
      ++result.entry_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Entry"))
        state->last_error = l10n62::remove_entry(
            panel, entry.locale, entry.key);
      ImGui::PopID();
    }
    const std::string entry_locale =
        state->selected_locale.empty()
            ? panel->reference_locale
            : state->selected_locale;
    detail::text_input("Key", state->key_input,
                       sizeof(state->key_input));
    detail::text_input("Text", state->text_input,
                       sizeof(state->text_input));
    if (ImGui::SmallButton("Add Entry"))
      state->last_error = author_loc_entry(
          panel, entry_locale, state->key_input,
          state->text_input);
    ImGui::SameLine();
    ImGui::TextDisabled("(into locale %s)",
                        entry_locale.c_str());

    ImGui::Separator();
    ImGui::TextUnformatted("Report");
    detail::error_line(result.validate_error);
    for (const l10n62::KeyIssue& issue : report.missing) {
      ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
                         "missing %s %s",
                         issue.locale.c_str(),
                         issue.key.c_str());
      ++result.missing_rows;
      ++result.draw.rows_shown;
    }
    for (const l10n62::KeyIssue& issue : report.extra) {
      ImGui::TextDisabled("extra %s %s", issue.locale.c_str(),
                          issue.key.c_str());
      ++result.extra_rows;
      ++result.draw.rows_shown;
    }
    for (const l10n62::PlaceholderIssue& issue :
         report.placeholder_mismatches) {
      ImGui::TextColored(
          ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
          "placeholder mismatch %s %s%s",
          issue.locale.c_str(), issue.key.c_str(),
          issue.category.empty()
              ? ""
              : ("#" + issue.category).c_str());
      ++result.mismatch_rows;
      ++result.draw.rows_shown;
    }
    if (report.ok() && report.complete() &&
        report.reference_keys > 0)
      ImGui::TextDisabled("report complete: missing=0 "
                          "placeholder_mismatches=0");

    ImGui::Separator();
    ImGui::TextUnformatted("Export manifest (data only)");
    ImGui::Checkbox("Allow incomplete export",
                    &state->allow_incomplete);
    if (ImGui::SmallButton("Build Manifest")) {
      state->last_export = l10n62::export_manifest(
          *panel, state->allow_incomplete);
      state->has_export = true;
      state->last_error = state->last_export.error;
    }
    if (state->has_export) {
      result.export_error = state->last_export.error;
      result.export_digest = state->last_export.digest;
      if (state->last_export.ok()) {
        for (const std::string& line :
             detail::split_lines(state->last_export.text)) {
          ImGui::TextUnformatted(line.c_str());
          ++result.manifest_lines;
          ++result.draw.rows_shown;
        }
        ImGui::TextDisabled("digest=%s exported=false",
                            state->last_export.digest.c_str());
      } else {
        detail::error_line(state->last_export.error);
      }
    } else {
      ImGui::TextDisabled(
          "No manifest built yet (build is data only, "
          "nothing is written)");
    }
    if (ImGui::SmallButton("Write Manifest File"))
      state->last_error = refuse_write_loc_manifest(*panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Apply Locale"))
      state->last_error = refuse_apply_locale(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(both refused by name)");
    // 150th cut: string-table check section (missing
    // translation / placeholder inconsistency
    // diagnostics, coverage) inside this
    // Localization panel; not registered, registry
    // stays 68.
    const i18ncheck150::SectionResult150 check_section =
        i18ncheck150::render_section150(
            &state->i18ncheck150,
            &result.i18ncheck150_probe);
    if (!check_section.error.empty() &&
        state->last_error.empty())
      state->last_error = check_section.error;
    if (check_section.error.empty() &&
        state->last_error.compare(0, 12, "I18nCheck150") ==
            0)
      state->last_error.clear();
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        l10n62::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Build packaging (build) -----------------------
// The document starts empty and validates empty.
// Profiles and bake entries are authored on user
// action only with data-layer defaults; the
// manifest and plan are previews, nothing compiles,
// bakes, packages or writes here.
struct BuildState {
  std::string selected_profile;  // empty = none (id)
  std::string selected_bake;     // empty = none (id)
  int next_id = 1;
  char version_input[32] = {};
  bool version_loaded = false;
  std::string last_error;
};

struct BuildResult {
  DrawResult draw;  // rows = profiles + bakes + preview
  std::size_t profile_rows = 0;
  std::size_t bake_rows = 0;
  std::size_t enabled_bakes = 0;
  std::size_t manifest_lines = 0;
  std::size_t plan_steps = 0;
  bool built = false;     // nothing is built here
  bool packaged = false;  // nothing is packaged here
  bool written = false;   // nothing is written here
  std::string validate_error;
  std::string manifest_error;
  std::string manifest_digest;
  std::string plan_error;
};

// Author a profile on user action only; the product
// name starts as the profile id (a scaffold the user
// renames), target/config/version/output stay at
// the data layer's own defaults.
inline std::string author_build_profile(
    BuildState* state, build61::BuildPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels85NullRefused:build_profile";
  build61::BuildProfile profile;
  profile.id = detail::unique_id(
      "profile", &state->next_id, [&](const std::string& id) {
        return panel->find_profile(id) != nullptr;
      });
  profile.product_name = profile.id;
  const std::string error =
      build61::add_profile(panel, profile);
  if (error.empty()) state->selected_profile = profile.id;
  return error;
}

// Author a bake entry on user action only; paths
// are scaffolds under assets/ -> cooked/ that the
// user edits, estimated_bytes starts at 0 (unknown,
// never invented).
inline std::string author_bake_entry(
    BuildState* state, build61::BuildPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels85NullRefused:build_bake";
  build61::BakeEntry entry;
  entry.id = detail::unique_id(
      "bake", &state->next_id, [&](const std::string& id) {
        return panel->find_bake_entry(id) != nullptr;
      });
  entry.source_path = "assets/" + entry.id + ".src";
  entry.output_path = "cooked/" + entry.id + ".bin";
  const std::string error =
      build61::add_bake_entry(panel, entry);
  if (error.empty()) state->selected_bake = entry.id;
  return error;
}

// Executing a build or package is refused by name;
// this layer only plans.
inline std::string refuse_execute_build(
    const build61::BuildPanel& panel) {
  return "BuildExecutionRefused:active=" +
         (panel.active_profile_id.empty()
              ? std::string("none")
              : panel.active_profile_id) +
         ":built=false:packaged=false:written=false"
         ":real_build=NOT_VERIFIED";
}

inline BuildResult draw_build_packaging(
    const char* window_title, BuildState* state,
    build61::BuildPanel* panel) {
  BuildResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels85NullRefused:build";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Build packaging");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(plan only; built=false, packaged=false, "
        "written=false, real build NOT_VERIFIED)");
    result.validate_error = build61::validate_panel(*panel);
    result.enabled_bakes = build61::enabled_bake_count(*panel);

    ImGui::Separator();
    ImGui::TextUnformatted("Profiles");
    if (panel->profiles.empty())
      ImGui::TextDisabled(
          "No build profiles yet (empty document; no "
          "profile is invented)");
    for (const build61::BuildProfile& profile :
         panel->profiles) {
      ImGui::PushID(profile.id.c_str());
      char label[512];
      std::snprintf(
          label, sizeof(label), "%s %s %s %s v%s%s",
          profile.id.c_str(),
          build61::platform_target_name(profile.target),
          build61::build_config_name(profile.config),
          profile.product_name.c_str(),
          profile.version.c_str(),
          panel->active_profile_id == profile.id
              ? " (active)"
              : "");
      if (ImGui::Selectable(
              label, state->selected_profile == profile.id)) {
        state->selected_profile = profile.id;
        state->version_loaded = false;
      }
      ++result.profile_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Set Active"))
        state->last_error =
            build61::set_active_profile(panel, profile.id);
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Profile"))
        state->last_error =
            build61::remove_profile(panel, profile.id);
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Profile"))
      state->last_error = author_build_profile(state, panel);

    const build61::BuildProfile* selected =
        panel->find_profile(state->selected_profile);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected profile %s", selected->id.c_str());
      build61::BuildProfile edited = *selected;
      const char* targets[6] = {"windows-x64", "linux-x64",
                                "macos-arm64", "macos-x64",
                                "android-arm64", "ios-arm64"};
      int target_index = static_cast<int>(edited.target);
      bool changed = detail::combo_index(
          "Target", &target_index, targets, 6);
      if (changed)
        edited.target =
            static_cast<build61::PlatformTarget>(target_index);
      const char* configs[2] = {"debug", "release"};
      int config_index = static_cast<int>(edited.config);
      if (detail::combo_index("Config", &config_index,
                              configs, 2)) {
        edited.config =
            static_cast<build61::BuildConfig>(config_index);
        changed = true;
      }
      if (!state->version_loaded) {
        detail::copy_to_buffer(state->version_input,
                               sizeof(state->version_input),
                               edited.version);
        state->version_loaded = true;
      }
      if (detail::text_input("Version", state->version_input,
                             sizeof(state->version_input))) {
        edited.version = state->version_input;
        changed = true;
      }
      bool development = edited.development_build;
      if (ImGui::Checkbox("Development build", &development)) {
        edited.development_build = development;
        changed = true;
      }
      bool symbols = edited.include_debug_symbols;
      if (ImGui::Checkbox("Debug symbols", &symbols)) {
        edited.include_debug_symbols = symbols;
        changed = true;
      }
      bool strip = edited.strip_symbols;
      if (ImGui::Checkbox("Strip symbols", &strip)) {
        edited.strip_symbols = strip;
        changed = true;
      }
      ImGui::TextDisabled("output_dir=%s defines=%zu",
                          edited.output_dir.c_str(),
                          edited.defines.size());
      if (changed)
        state->last_error =
            build61::update_profile(panel, edited);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Bake entries");
    if (panel->bake_entries.empty())
      ImGui::TextDisabled(
          "No bake entries yet (no asset list is "
          "invented)");
    const std::uint64_t total_bytes =
        build61::total_estimated_bytes(*panel);
    for (const build61::BakeEntry& entry :
         panel->bake_entries) {
      ImGui::PushID(entry.id.c_str());
      char label[640];
      std::snprintf(label, sizeof(label),
                    "%s %s %s -> %s level=%u bytes=%llu%s",
                    entry.id.c_str(),
                    build61::bake_kind_name(entry.kind),
                    entry.source_path.c_str(),
                    entry.output_path.c_str(),
                    entry.compression_level,
                    static_cast<unsigned long long>(
                        entry.estimated_bytes),
                    entry.enabled ? "" : " (disabled)");
      if (ImGui::Selectable(
              label, state->selected_bake == entry.id))
        state->selected_bake = entry.id;
      ++result.bake_rows;
      ++result.draw.rows_shown;
      char overlay[128];
      std::snprintf(overlay, sizeof(overlay), "%s share",
                    entry.id.c_str());
      detail::bar(
          total_bytes == 0
              ? 0.0f
              : static_cast<float>(entry.estimated_bytes) /
                    static_cast<float>(total_bytes),
          overlay);
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Bake"))
        state->last_error =
            build61::remove_bake_entry(panel, entry.id);
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Bake Entry"))
      state->last_error = author_bake_entry(state, panel);

    const build61::BakeEntry* bake =
        panel->find_bake_entry(state->selected_bake);
    if (bake != nullptr) {
      build61::BakeEntry edited = *bake;
      bool changed = false;
      const char* kinds[8] = {"texture", "mesh",  "audio",
                              "shader",  "scene", "animation",
                              "font",    "raw"};
      int kind_index = static_cast<int>(edited.kind);
      if (detail::combo_index("Bake kind", &kind_index, kinds,
                              8)) {
        edited.kind =
            static_cast<build61::BakeKind>(kind_index);
        changed = true;
      }
      int level = static_cast<int>(edited.compression_level);
      if (detail::slider_int("Compression", &level, 0, 9)) {
        edited.compression_level =
            static_cast<std::uint32_t>(level);
        changed = true;
      }
      bool enabled = edited.enabled;
      if (ImGui::Checkbox("Bake enabled", &enabled)) {
        edited.enabled = enabled;
        changed = true;
      }
      if (changed)
        state->last_error =
            build61::update_bake_entry(panel, edited);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Bake manifest / build plan");
    const build61::ManifestResult manifest =
        build61::bake_manifest(*panel);
    result.manifest_error = manifest.error;
    result.manifest_digest = manifest.digest;
    if (manifest.ok()) {
      for (const std::string& line :
           detail::split_lines(manifest.text)) {
        ImGui::TextUnformatted(line.c_str());
        ++result.manifest_lines;
        ++result.draw.rows_shown;
      }
      ImGui::TextDisabled("digest=%s", manifest.digest.c_str());
    } else {
      detail::error_line(manifest.error);
    }
    const build61::BuildPlan plan = build61::build_plan(*panel);
    result.plan_error = plan.error;
    if (plan.ok()) {
      for (const std::string& step : plan.steps) {
        ImGui::TextDisabled("step %s", step.c_str());
        ++result.plan_steps;
        ++result.draw.rows_shown;
      }
    } else {
      detail::error_line(plan.error);
    }
    if (ImGui::SmallButton("Execute Build"))
      state->last_error = refuse_execute_build(*panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Package"))
      state->last_error = refuse_execute_build(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(both refused by name)");
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        build61::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Network session (network) ---------------------
// The panel starts at the data layer defaults
// (offline, default config, no replication
// entries). Session transitions move the editor
// model only; no socket is opened on any edge.
struct NetworkState {
  std::string selected_entity;    // empty = none
  std::string selected_property;  // empty = none
  int next_id = 1;
  char address_input[256] = {};
  bool address_loaded = false;
  std::string last_error;
};

struct NetworkResult {
  DrawResult draw;  // rows = entries + cost rows
  std::size_t entry_rows = 0;
  std::size_t cost_rows = 0;
  double total_bytes_per_sec = 0.0;
  bool over_budget = false;
  bool transport_attached = false;  // plain caliber
  bool socket_opened = false;       // no socket here
  std::string session_state;
  std::string validate_error;
  std::string bandwidth_error;
};

// Author a replication entry on user action only;
// kind/frequency/reliability stay at the data
// layer's own defaults.
inline std::string author_replication_entry(
    NetworkState* state, network63::NetworkPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels85NullRefused:network_entry";
  network63::ReplicationEntry entry;
  entry.property = "position";
  entry.entity_id = detail::unique_id(
      "entity", &state->next_id, [&](const std::string& id) {
        return panel->find_entry(id, entry.property) != nullptr;
      });
  const std::string error = network63::add_entry(panel, entry);
  if (error.empty()) {
    state->selected_entity = entry.entity_id;
    state->selected_property = entry.property;
  }
  return error;
}

inline NetworkResult draw_network_session(
    const char* window_title, NetworkState* state,
    network63::NetworkPanel* panel) {
  NetworkResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels85NullRefused:network";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Network session");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(authoring model only; transport_attached="
        "false, socket_opened=false, real networking "
        "NOT_VERIFIED)");
    result.session_state =
        network63::session_state_name(panel->state);
    result.transport_attached = panel->transport_attached;
    result.validate_error = network63::validate_panel(*panel);
    const network63::BandwidthReport bandwidth =
        network63::estimate_bandwidth(*panel);
    result.bandwidth_error = bandwidth.error;
    result.total_bytes_per_sec = bandwidth.total_bytes_per_sec;
    result.over_budget = bandwidth.over_budget;

    ImGui::Separator();
    ImGui::Text("Session state (model): %s",
                result.session_state.c_str());
    const network63::SessionState targets[4] = {
        network63::SessionState::Offline,
        network63::SessionState::Host,
        network63::SessionState::Connecting,
        network63::SessionState::Client};
    for (network63::SessionState target : targets) {
      ImGui::PushID(network63::session_state_name(target));
      char label[64];
      std::snprintf(label, sizeof(label), "Go %s",
                    network63::session_state_name(target));
      if (ImGui::SmallButton(label))
        state->last_error =
            network63::transition_session(panel, target);
      ImGui::PopID();
      ImGui::SameLine();
    }
    ImGui::TextDisabled(
        "(illegal edges refused by name; model only)");

    ImGui::Separator();
    ImGui::TextUnformatted("Session config");
    network63::SessionConfig config = panel->config;
    bool config_changed = false;
    int port = static_cast<int>(config.port);
    if (detail::slider_int("Port", &port, 1, 65535)) {
      config.port = static_cast<std::uint32_t>(port);
      config_changed = true;
    }
    int players = static_cast<int>(config.max_players);
    if (detail::slider_int(
            "Max players", &players, 1,
            static_cast<int>(network63::kMaxPlayers))) {
      config.max_players =
          static_cast<std::uint32_t>(players);
      config_changed = true;
    }
    int budget_kb = static_cast<int>(
        config.budget_bytes_per_sec / 1024);
    if (detail::slider_int("Budget KB/s", &budget_kb, 1,
                           4096)) {
      config.budget_bytes_per_sec =
          static_cast<std::uint64_t>(budget_kb) * 1024;
      config_changed = true;
    }
    if (!state->address_loaded) {
      detail::copy_to_buffer(state->address_input,
                             sizeof(state->address_input),
                             config.server_address);
      state->address_loaded = true;
    }
    if (detail::text_input("Server address",
                           state->address_input,
                           sizeof(state->address_input))) {
      config.server_address = state->address_input;
      config_changed = true;
    }
    if (config_changed)
      state->last_error = network63::set_config(panel, config);

    ImGui::Separator();
    ImGui::TextUnformatted("Replication entries");
    if (panel->entries.empty())
      ImGui::TextDisabled(
          "No replication entries yet (empty document; "
          "no replicated property is invented)");
    for (const network63::ReplicationEntry& entry :
         panel->entries) {
      const std::string id =
          entry.entity_id + "/" + entry.property;
      ImGui::PushID(id.c_str());
      char label[512];
      std::snprintf(label, sizeof(label),
                    "%s.%s %s %.1f Hz %s payload=%uB",
                    entry.entity_id.c_str(),
                    entry.property.c_str(),
                    network63::field_kind_name(entry.kind),
                    static_cast<double>(entry.frequency_hz),
                    network63::reliability_name(
                        entry.reliability),
                    network63::payload_bytes(entry.kind));
      if (ImGui::Selectable(
              label,
              state->selected_entity == entry.entity_id &&
                  state->selected_property == entry.property)) {
        state->selected_entity = entry.entity_id;
        state->selected_property = entry.property;
      }
      ++result.entry_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Entry"))
        state->last_error = network63::remove_entry(
            panel, entry.entity_id, entry.property);
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Replication Entry"))
      state->last_error =
          author_replication_entry(state, panel);

    const network63::ReplicationEntry* selected =
        panel->find_entry(state->selected_entity,
                          state->selected_property);
    if (selected != nullptr) {
      network63::ReplicationEntry edited = *selected;
      bool changed = false;
      const char* kinds[5] = {"f32", "i32", "bool", "vec3",
                              "quat"};
      int kind_index = static_cast<int>(edited.kind);
      if (detail::combo_index("Field kind", &kind_index, kinds,
                              5)) {
        edited.kind =
            static_cast<network63::FieldKind>(kind_index);
        changed = true;
      }
      const char* reliabilities[3] = {"unreliable", "snapshot",
                                      "reliable"};
      int reliability_index =
          static_cast<int>(edited.reliability);
      if (detail::combo_index("Reliability",
                              &reliability_index,
                              reliabilities, 3)) {
        edited.reliability =
            static_cast<network63::Reliability>(
                reliability_index);
        changed = true;
      }
      float frequency = edited.frequency_hz;
      if (detail::slider_float(
              "Frequency Hz", &frequency, 1.0f,
              network63::kMaxFrequencyHz, "%.0f")) {
        edited.frequency_hz = frequency;
        changed = true;
      }
      if (changed)
        state->last_error =
            network63::update_entry(panel, edited);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Bandwidth estimate");
    detail::error_line(bandwidth.error);
    for (const network63::EntryCost& cost : bandwidth.costs) {
      char overlay[256];
      std::snprintf(overlay, sizeof(overlay), "%s.%s %.0f B/s",
                    cost.entity_id.c_str(),
                    cost.property.c_str(),
                    cost.bytes_per_sec);
      detail::bar(
          bandwidth.budget_bytes_per_sec == 0
              ? 0.0f
              : static_cast<float>(cost.bytes_per_sec) /
                    static_cast<float>(
                        bandwidth.budget_bytes_per_sec),
          overlay);
      ++result.cost_rows;
      ++result.draw.rows_shown;
    }
    char total_overlay[160];
    std::snprintf(total_overlay, sizeof(total_overlay),
                  "total %.0f / %llu B/s%s",
                  bandwidth.total_bytes_per_sec,
                  static_cast<unsigned long long>(
                      bandwidth.budget_bytes_per_sec),
                  bandwidth.over_budget ? " OVER BUDGET" : "");
    detail::bar(
        bandwidth.budget_bytes_per_sec == 0
            ? 0.0f
            : static_cast<float>(
                  bandwidth.total_bytes_per_sec) /
                  static_cast<float>(
                      bandwidth.budget_bytes_per_sec),
        total_overlay);
    if (ImGui::SmallButton("Open Transport"))
      state->last_error = network63::open_transport(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name by the data layer)");
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", network63::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Scene document (scene_doc) --------------------
// The document starts unnamed and empty at the
// current schema version; the name gap is named by
// validation until the user names it. Assets and
// entities are authored on user action only and
// every edit is transactional through
// validate_document, so dangling references and
// parent cycles are refused by name with the
// document untouched.
struct SceneDocState {
  std::string selected_entity;  // empty = none (id)
  std::string selected_asset;   // empty = none (id)
  int next_id = 1;
  char name_input[256] = {};
  bool name_loaded = false;
  std::vector<std::string> migration_steps;
  std::string last_error;
};

struct SceneDocResult {
  DrawResult draw;  // rows = assets + entities + text
  std::size_t asset_rows = 0;
  std::size_t entity_rows = 0;
  std::size_t text_lines = 0;
  std::size_t migration_rows = 0;
  bool roundtrip_ok = false;
  bool written = false;           // no file written here
  bool loaded_from_file = false;  // no file read here
  bool uploaded = false;          // no GPU upload here
  std::string validate_error;
  std::string save_error;
  std::string load_error;
};

// Transactional candidate edit: validate the
// would-be document first; on refusal the document
// is left untouched.
template <typename Edit>
std::string scene_doc_edit(scenedoc59::SceneDocument* doc,
                           Edit&& edit) {
  if (doc == nullptr)
    return "Panels85NullRefused:scene_doc_edit";
  scenedoc59::SceneDocument next = *doc;
  edit(&next);
  const std::string error =
      scenedoc59::validate_document(next);
  if (!error.empty()) return error;
  *doc = next;
  return "";
}

inline std::string set_scene_doc_name(
    scenedoc59::SceneDocument* doc,
    const std::string& name) {
  return scene_doc_edit(
      doc, [&](scenedoc59::SceneDocument* next) {
        next->name = name;
      });
}

// Author an asset on user action only; kind stays
// at the data layer default and the path is a
// scaffold the user edits.
inline std::string author_scene_asset(
    SceneDocState* state, scenedoc59::SceneDocument* doc) {
  if (state == nullptr || doc == nullptr)
    return "Panels85NullRefused:scene_doc_asset";
  scenedoc59::AssetEntry asset;
  asset.id = detail::unique_id(
      "asset", &state->next_id, [&](const std::string& id) {
        return doc->find_asset(id) != nullptr;
      });
  asset.path = "assets/" + asset.id + ".bin";
  const std::string error = scene_doc_edit(
      doc, [&](scenedoc59::SceneDocument* next) {
        next->assets.push_back(asset);
      });
  if (error.empty()) state->selected_asset = asset.id;
  return error;
}

// Author an entity on user action only at the data
// layer defaults (root, default layer, visible,
// origin, no references).
inline std::string author_scene_entity(
    SceneDocState* state, scenedoc59::SceneDocument* doc) {
  if (state == nullptr || doc == nullptr)
    return "Panels85NullRefused:scene_doc_entity";
  scenedoc59::EntityEntry entity;
  entity.id = detail::unique_id(
      "entity", &state->next_id, [&](const std::string& id) {
        return doc->find_entity(id) != nullptr;
      });
  entity.name = entity.id;
  const std::string error = scene_doc_edit(
      doc, [&](scenedoc59::SceneDocument* next) {
        next->entities.push_back(entity);
      });
  if (error.empty()) state->selected_entity = entity.id;
  return error;
}

// Migrate an older document to the current version
// through the data layer, recording each step.
inline std::string migrate_scene_doc(
    SceneDocState* state, scenedoc59::SceneDocument* doc) {
  if (state == nullptr || doc == nullptr)
    return "Panels85NullRefused:scene_doc_migrate";
  state->migration_steps.clear();
  return scenedoc59::migrate_to_current(
      doc, &state->migration_steps);
}

// Scene file IO is refused by name in this layer;
// the text form stays in memory.
inline std::string refuse_scene_doc_file_io(
    const scenedoc59::SceneDocument& doc) {
  return "SceneDocFileIoRefused:name=" + doc.name +
         ":written=false:loaded_from_file=false"
         ":file_io=NOT_VERIFIED";
}

// Uploading the document to the GPU is refused by
// name in this layer.
inline std::string refuse_scene_doc_gpu_upload(
    const scenedoc59::SceneDocument& doc) {
  return "SceneDocGpuUploadRefused:entities=" +
         std::to_string(doc.entities.size()) +
         ":uploaded=false:real_gpu=NOT_VERIFIED";
}

inline SceneDocResult draw_scene_document(
    const char* window_title, SceneDocState* state,
    scenedoc59::SceneDocument* doc) {
  SceneDocResult result;
  if (state == nullptr || doc == nullptr) {
    result.draw.error = "Panels85NullRefused:scene_doc";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Scene document");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(written=false, loaded_from_file=false, "
        "uploaded=false, file IO and real GPU "
        "NOT_VERIFIED)");
    result.validate_error =
        scenedoc59::validate_document(*doc);
    ImGui::TextDisabled("version=%u current=%u name=%s",
                        doc->version,
                        scenedoc59::kCurrentVersion,
                        doc->name.empty()
                            ? "(unnamed)"
                            : doc->name.c_str());
    if (!state->name_loaded) {
      detail::copy_to_buffer(state->name_input,
                             sizeof(state->name_input),
                             doc->name);
      state->name_loaded = true;
    }
    if (detail::text_input("Document name",
                           state->name_input,
                           sizeof(state->name_input)))
      state->last_error =
          set_scene_doc_name(doc, state->name_input);
    if (doc->version < scenedoc59::kCurrentVersion) {
      ImGui::SameLine();
      if (ImGui::SmallButton("Migrate To Current"))
        state->last_error = migrate_scene_doc(state, doc);
    }
    for (const std::string& step : state->migration_steps) {
      ImGui::TextDisabled("migration %s", step.c_str());
      ++result.migration_rows;
      ++result.draw.rows_shown;
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Assets");
    if (doc->assets.empty())
      ImGui::TextDisabled(
          "No assets yet (empty document; no asset "
          "row is invented)");
    for (const scenedoc59::AssetEntry& asset : doc->assets) {
      ImGui::PushID(asset.id.c_str());
      char label[640];
      std::snprintf(label, sizeof(label), "%s %s %s",
                    asset.id.c_str(), asset.kind.c_str(),
                    asset.path.c_str());
      if (ImGui::Selectable(
              label, state->selected_asset == asset.id))
        state->selected_asset = asset.id;
      ++result.asset_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Asset")) {
        const std::string id = asset.id;
        state->last_error = scene_doc_edit(
            doc, [&](scenedoc59::SceneDocument* next) {
              next->assets.erase(
                  std::remove_if(
                      next->assets.begin(), next->assets.end(),
                      [&](const scenedoc59::AssetEntry& a) {
                        return a.id == id;
                      }),
                  next->assets.end());
            });
      }
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Asset"))
      state->last_error = author_scene_asset(state, doc);

    ImGui::Separator();
    ImGui::TextUnformatted("Entities");
    if (doc->entities.empty())
      ImGui::TextDisabled(
          "No entities yet (empty document; no entity "
          "row is invented)");
    for (const scenedoc59::EntityEntry& entity :
         doc->entities) {
      ImGui::PushID(entity.id.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label),
          "%s %s parent=%s layer=%s visible=%s "
          "pos=%.2f,%.2f,%.2f assets=%zu refs=%zu",
          entity.id.c_str(), entity.name.c_str(),
          entity.parent_id.empty()
              ? "(root)"
              : entity.parent_id.c_str(),
          entity.layer.c_str(),
          entity.visible ? "true" : "false",
          entity.position[0], entity.position[1],
          entity.position[2], entity.asset_refs.size(),
          entity.entity_refs.size());
      if (ImGui::Selectable(
              label, state->selected_entity == entity.id))
        state->selected_entity = entity.id;
      ++result.entity_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Entity")) {
        const std::string id = entity.id;
        state->last_error = scene_doc_edit(
            doc, [&](scenedoc59::SceneDocument* next) {
              next->entities.erase(
                  std::remove_if(
                      next->entities.begin(),
                      next->entities.end(),
                      [&](const scenedoc59::EntityEntry& e) {
                        return e.id == id;
                      }),
                  next->entities.end());
            });
      }
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Entity"))
      state->last_error = author_scene_entity(state, doc);

    const scenedoc59::EntityEntry* selected =
        doc->find_entity(state->selected_entity);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected entity %s", selected->id.c_str());
      scenedoc59::EntityEntry edited = *selected;
      bool changed = false;
      bool entity_visible = edited.visible;
      if (ImGui::Checkbox("Entity visible",
                          &entity_visible)) {
        edited.visible = entity_visible;
        changed = true;
      }
      const char* axes[3] = {"Position X", "Position Y",
                             "Position Z"};
      for (int axis = 0; axis < 3; ++axis) {
        float value =
            static_cast<float>(edited.position[axis]);
        if (detail::slider_float(axes[axis], &value, -50.0f,
                                 50.0f, "%.2f")) {
          edited.position[axis] = value;
          changed = true;
        }
      }
      if (changed) {
        const scenedoc59::EntityEntry replacement = edited;
        state->last_error = scene_doc_edit(
            doc, [&](scenedoc59::SceneDocument* next) {
              for (scenedoc59::EntityEntry& e : next->entities)
                if (e.id == replacement.id) e = replacement;
            });
      }
      if (!state->selected_asset.empty() &&
          doc->find_asset(state->selected_asset) != nullptr) {
        if (ImGui::SmallButton(
                "Reference Selected Asset")) {
          const std::string entity_id = selected->id;
          const std::string asset_id = state->selected_asset;
          state->last_error = scene_doc_edit(
              doc, [&](scenedoc59::SceneDocument* next) {
                for (scenedoc59::EntityEntry& e :
                     next->entities)
                  if (e.id == entity_id)
                    e.asset_refs.push_back(asset_id);
              });
        }
        ImGui::SameLine();
        ImGui::TextDisabled("(asset %s)",
                            state->selected_asset.c_str());
      }
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Serialized text (data only)");
    const scenedoc59::SaveResult saved =
        scenedoc59::save_to_text(*doc);
    result.save_error = saved.error;
    if (saved.ok()) {
      for (const std::string& line :
           detail::split_lines(saved.text)) {
        ImGui::TextUnformatted(line.c_str());
        ++result.text_lines;
        ++result.draw.rows_shown;
      }
      const scenedoc59::LoadResult loaded =
          scenedoc59::load_from_text(saved.text);
      result.load_error = loaded.error;
      result.roundtrip_ok =
          loaded.ok() && loaded.document == *doc;
      ImGui::TextDisabled(
          "roundtrip=%s from_version=%u migrations=%zu",
          result.roundtrip_ok ? "ok" : "MISMATCH",
          loaded.from_version, loaded.migrations.size());
      detail::error_line(loaded.error);
    } else {
      detail::error_line(saved.error);
    }
    if (ImGui::SmallButton("Write Scene File"))
      state->last_error = refuse_scene_doc_file_io(*doc);
    ImGui::SameLine();
    if (ImGui::SmallButton("Load Scene File"))
      state->last_error = refuse_scene_doc_file_io(*doc);
    ImGui::SameLine();
    if (ImGui::SmallButton("Upload To GPU"))
      state->last_error = refuse_scene_doc_gpu_upload(*doc);
    ImGui::SameLine();
    ImGui::TextDisabled("(all refused by name)");
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", scenedoc59::describe_document(*doc).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Save slots (save) -----------------------------
// The panel starts empty and validates empty.
// Slots are authored on user action only from the
// payload the user typed (empty payload refused by
// name); payloads stay in memory, timestamps start
// at 0 (unknown, never invented from a clock this
// layer does not read).
struct SaveState {
  std::string selected_slot;  // empty = none (id)
  int next_id = 1;
  char name_input[128] = {};
  char payload_input[512] = {};
  int migration_from = 1;
  bool confirm_overwrite = false;
  bool confirm_delete = false;
  std::string last_error;
  // 152nd cut: save-slot metadata / corruption
  // section state (slot table, injected clock,
  // checksum / size / version / metadata
  // diagnostics), drawn below the save63 editor.
  saveslot152::State152 saveslot152 =
      saveslot152::make_default_state152();
};

struct SaveResult {
  DrawResult draw;  // rows = slots + migration steps
  std::size_t slot_rows = 0;
  std::size_t occupied = 0;
  std::size_t migration_rows = 0;
  bool written_to_disk = false;  // plain caliber
  bool loaded = false;           // plan only, no load
  std::string validate_error;
  std::string selected_verify_error;
  std::string selected_load_error;
  // 152nd cut: save-slot metadata / corruption
  // section probe, filled by draw_save_slots
  // (section of that panel, registry stays 68).
  saveslot152::Probe152 saveslot152_probe;
};

// Author a slot on user action only through
// write_slot (checksum computed by the data layer,
// overwrite gate honoured).
inline std::string author_save_slot(SaveState* state,
                                    save63::SavePanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels85NullRefused:save_slot";
  save63::Slot slot;
  slot.id = detail::unique_id(
      "slot", &state->next_id, [&](const std::string& id) {
        return panel->find_slot(id) != nullptr;
      });
  slot.name = state->name_input[0] == '\0'
                  ? slot.id
                  : std::string(state->name_input);
  slot.payload = state->payload_input;
  const std::string error = save63::write_slot(
      panel, slot, state->confirm_overwrite);
  if (error.empty()) state->selected_slot = slot.id;
  return error;
}

// Loading a slot into the game is refused by name;
// plan_load above is data only.
inline std::string refuse_load_save_slot(
    const save63::SavePanel& panel,
    const std::string& slot_id) {
  return "SaveLoadExecutionRefused:id=" +
         (slot_id.empty() ? std::string("none") : slot_id) +
         ":slots=" + std::to_string(panel.slots.size()) +
         ":loaded=false:written_to_disk=false"
         ":real_file_io=NOT_VERIFIED";
}

inline SaveResult draw_save_slots(
    const char* window_title, SaveState* state,
    save63::SavePanel* panel) {
  SaveResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels85NullRefused:save";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Save slots");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(in-memory only; written_to_disk=false, "
        "loaded=false, real file IO NOT_VERIFIED)");
    result.validate_error = save63::validate_panel(*panel);
    result.occupied = save63::occupied_count(*panel);
    result.written_to_disk = panel->written_to_disk;

    ImGui::Separator();
    ImGui::TextUnformatted("Slots");
    if (panel->slots.empty())
      ImGui::TextDisabled(
          "No save slots yet (empty document; no slot "
          "or payload is invented)");
    for (const save63::Slot& slot : panel->slots) {
      ImGui::PushID(slot.id.c_str());
      const std::string verify =
          save63::verify_slot(*panel, slot.id);
      const save63::LoadPlan plan =
          save63::plan_load(*panel, slot.id);
      char label[640];
      std::snprintf(
          label, sizeof(label),
          "%s %s v%u ts=%lld payload=%zuB checksum=0x%08x "
          "verify=%s load_plan=%s",
          slot.id.c_str(), slot.name.c_str(), slot.version,
          static_cast<long long>(slot.timestamp_unix),
          slot.payload.size(), slot.checksum,
          verify.empty() ? "ok" : "MISMATCH",
          plan.ok() ? "ok" : "refused");
      if (ImGui::Selectable(
              label, state->selected_slot == slot.id))
        state->selected_slot = slot.id;
      ++result.slot_rows;
      ++result.draw.rows_shown;
      char overlay[128];
      std::snprintf(overlay, sizeof(overlay), "%s payload",
                    slot.id.c_str());
      detail::bar(static_cast<float>(slot.payload.size()) /
                      1024.0f,
                  overlay);
      ImGui::SameLine();
      if (ImGui::SmallButton("Delete Slot"))
        state->last_error = save63::delete_slot(
            panel, slot.id, state->confirm_delete);
      ImGui::PopID();
    }
    detail::text_input("Slot name", state->name_input,
                       sizeof(state->name_input));
    detail::text_input("Payload", state->payload_input,
                       sizeof(state->payload_input));
    ImGui::Checkbox("Confirm overwrite",
                    &state->confirm_overwrite);
    ImGui::SameLine();
    ImGui::Checkbox("Confirm delete", &state->confirm_delete);
    if (ImGui::SmallButton("Add Slot"))
      state->last_error = author_save_slot(state, panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(empty payload refused by name; timestamp "
        "starts at 0)");

    const save63::Slot* selected =
        panel->find_slot(state->selected_slot);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected slot %s", selected->id.c_str());
      result.selected_verify_error =
          save63::verify_slot(*panel, selected->id);
      const save63::LoadPlan plan =
          save63::plan_load(*panel, selected->id);
      result.selected_load_error = plan.error;
      if (plan.ok()) {
        ImGui::TextDisabled(
            "load plan: version %u -> %u migration "
            "steps=%zu",
            plan.migration.from_version,
            plan.migration.to_version,
            plan.migration.steps.size());
        for (std::uint32_t step : plan.migration.steps) {
          ImGui::TextDisabled("migrate %u -> %u", step,
                              step + 1);
          ++result.draw.rows_shown;
        }
      } else {
        detail::error_line(plan.error);
      }
      detail::error_line(result.selected_verify_error);
      if (ImGui::SmallButton("Overwrite Selected")) {
        save63::Slot slot = *selected;
        slot.payload = state->payload_input;
        state->last_error = save63::write_slot(
            panel, slot, state->confirm_overwrite);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Load Into Game"))
        state->last_error =
            refuse_load_save_slot(*panel, selected->id);
      ImGui::SameLine();
      ImGui::TextDisabled("(load refused by name)");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Migration steps recorded");
    if (panel->migration_from_versions.empty())
      ImGui::TextDisabled(
          "No migration steps recorded (older slots "
          "will name the missing step)");
    for (std::uint32_t from : panel->migration_from_versions) {
      ImGui::TextDisabled("step %u -> %u", from, from + 1);
      ++result.migration_rows;
      ++result.draw.rows_shown;
    }
    int from = state->migration_from;
    if (detail::slider_int(
            "From version", &from, 1,
            static_cast<int>(save63::kCurrentVersion)))
      state->migration_from = from;
    ImGui::SameLine();
    if (ImGui::SmallButton("Register Migration Step"))
      state->last_error = save63::register_migration_step(
          panel,
          static_cast<std::uint32_t>(state->migration_from));

    ImGui::Separator();
    if (ImGui::SmallButton("Flush To Disk"))
      state->last_error = save63::flush_to_disk(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name by the data layer)");
    // 152nd cut: save-slot metadata / corruption
    // section (slot table, injected clock, named
    // corruption diagnostics, quarantine heals)
    // inside this Save slots panel; not registered,
    // registry stays 68.
    const saveslot152::SectionResult152 metadata_section =
        saveslot152::render_section152(
            &state->saveslot152,
            &result.saveslot152_probe);
    if (!metadata_section.error.empty() &&
        state->last_error.empty())
      state->last_error = metadata_section.error;
    if (metadata_section.error.empty() &&
        state->last_error.compare(0, 11, "SaveSlot152") ==
            0)
      state->last_error.clear();
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        save63::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

// ---- Plugin manifests (plugin) ---------------------
// The catalog starts empty under the data layer's
// default deny policy (process_exec and
// filesystem_write denied). Manifests are authored
// on user action only; the authored id index beside
// the catalog is the iteration order, and edits run
// on a candidate catalog so a refused edit (denied
// permission, bad version, duplicate) leaves the
// document untouched. No plugin code is loaded or
// executed here.
struct PluginDocument {
  plugin58::PluginCatalog catalog;
  std::vector<std::string> ids;  // authored id index
};

struct PluginState {
  std::string selected_plugin;  // empty = none (id)
  int next_id = 1;
  char version_input[64] = {};
  bool version_loaded = false;
  char dependency_input[64] = {};
  char dependency_version_input[64] = "0.1.0";
  std::string last_error;
};

struct PluginResult {
  DrawResult draw;  // rows = plugins + perms + deps
  std::size_t plugin_rows = 0;
  std::size_t permission_rows = 0;
  std::size_t dependency_rows = 0;
  std::size_t load_order_rows = 0;
  bool loaded = false;    // no plugin code loaded here
  bool executed = false;  // no plugin code executed
  std::string load_order_error;
};

// "" when the id index and the catalog agree.
inline std::string plugin_document_error(
    const PluginDocument& document) {
  if (document.ids.size() != document.catalog.size())
    return "Panels85PluginIndexMismatch:ids=" +
           std::to_string(document.ids.size()) +
           ":catalog=" +
           std::to_string(document.catalog.size());
  for (const std::string& id : document.ids)
    if (document.catalog.find(id) == nullptr)
      return "Panels85PluginIndexDangling:id=" + id;
  return "";
}

// Add a manifest through the catalog (field
// validation + deny policy + duplicate refusal);
// the id index only grows on success.
inline std::string add_plugin_to_document(
    PluginDocument* document,
    const plugin58::Manifest& manifest) {
  if (document == nullptr)
    return "Panels85NullRefused:plugin_add";
  const std::string error = document->catalog.add(manifest);
  if (!error.empty()) return error;
  document->ids.push_back(manifest.id);
  return "";
}

// Remove a manifest; the load order will name any
// dependency this leaves missing.
inline std::string remove_plugin_from_document(
    PluginDocument* document, const std::string& id) {
  if (document == nullptr)
    return "Panels85NullRefused:plugin_remove";
  if (!document->catalog.remove(id))
    return "PluginUnknown:id=" + id;
  document->ids.erase(
      std::remove(document->ids.begin(), document->ids.end(),
                  id),
      document->ids.end());
  return "";
}

// Replace a manifest transactionally: edit a
// candidate catalog (remove + add under the same
// policy) and commit only when the data layer
// accepts, so denied permissions and bad fields
// leave the document untouched.
inline std::string update_plugin_in_document(
    PluginDocument* document,
    const plugin58::Manifest& manifest) {
  if (document == nullptr)
    return "Panels85NullRefused:plugin_update";
  if (document->catalog.find(manifest.id) == nullptr)
    return "PluginUnknown:id=" + manifest.id;
  PluginDocument next = *document;
  (void)next.catalog.remove(manifest.id);
  const std::string error = next.catalog.add(manifest);
  if (!error.empty()) return error;
  *document = next;
  return "";
}

// Author a manifest on user action only; version
// and entry path are scaffolds the user edits, the
// only permission requested is editor_ui.
inline std::string author_plugin(PluginState* state,
                                 PluginDocument* document) {
  if (state == nullptr || document == nullptr)
    return "Panels85NullRefused:plugin_author";
  plugin58::Manifest manifest;
  manifest.id = detail::unique_id(
      "plugin", &state->next_id, [&](const std::string& id) {
        return document->catalog.find(id) != nullptr;
      });
  manifest.name = manifest.id;
  manifest.version = "0.1.0";
  manifest.api_version = plugin58::kMinApiVersion;
  manifest.entry = manifest.id + "/main.lua";
  manifest.permissions = {plugin58::Permission::EditorUi};
  const std::string error =
      add_plugin_to_document(document, manifest);
  if (error.empty()) {
    state->selected_plugin = manifest.id;
    state->version_loaded = false;
  }
  return error;
}

// Loading or executing plugin code is refused by
// name in this layer.
inline std::string refuse_load_plugin(
    const PluginDocument& document,
    const std::string& plugin_id) {
  return "PluginLoadExecutionRefused:id=" +
         (plugin_id.empty() ? std::string("none")
                            : plugin_id) +
         ":plugins=" + std::to_string(document.ids.size()) +
         ":loaded=false:executed=false"
         ":dynamic_load=NOT_VERIFIED"
         ":sandbox=NOT_VERIFIED";
}

inline PluginResult draw_plugin_manifests(
    const char* window_title, PluginState* state,
    PluginDocument* document) {
  PluginResult result;
  if (state == nullptr || document == nullptr) {
    result.draw.error = "Panels85NullRefused:plugin";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Plugin manifests");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(manifests only; loaded=false, executed=false, "
        "dynamic load and sandbox NOT_VERIFIED)");
    detail::error_line(plugin_document_error(*document));

    ImGui::Separator();
    ImGui::TextUnformatted("Manifests");
    if (document->ids.empty())
      ImGui::TextDisabled(
          "No plugin manifests yet (empty catalog; no "
          "plugin is invented)");
    for (const std::string& id : document->ids) {
      const plugin58::Manifest* manifest =
          document->catalog.find(id);
      if (manifest == nullptr) continue;
      ImGui::PushID(id.c_str());
      char label[640];
      std::snprintf(label, sizeof(label),
                    "%s %s v%s api=%u entry=%s perms=%zu "
                    "deps=%zu",
                    manifest->id.c_str(),
                    manifest->name.c_str(),
                    manifest->version.c_str(),
                    manifest->api_version,
                    manifest->entry.c_str(),
                    manifest->permissions.size(),
                    manifest->dependencies.size());
      if (ImGui::Selectable(
              label, state->selected_plugin == id)) {
        state->selected_plugin = id;
        state->version_loaded = false;
      }
      ++result.plugin_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Plugin"))
        state->last_error =
            remove_plugin_from_document(document, id);
      ImGui::PopID();
    }
    if (ImGui::SmallButton("Add Plugin Manifest"))
      state->last_error = author_plugin(state, document);

    const plugin58::Manifest* selected =
        document->catalog.find(state->selected_plugin);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected plugin %s", selected->id.c_str());
      if (!state->version_loaded) {
        detail::copy_to_buffer(state->version_input,
                               sizeof(state->version_input),
                               selected->version);
        state->version_loaded = true;
      }
      if (detail::text_input("Version", state->version_input,
                             sizeof(state->version_input))) {
        plugin58::Manifest edited = *selected;
        edited.version = state->version_input;
        state->last_error =
            update_plugin_in_document(document, edited);
      }
      ImGui::TextUnformatted("Permissions (deny policy)");
      const plugin58::Permission all_permissions[10] = {
          plugin58::Permission::EditorUi,
          plugin58::Permission::SceneRead,
          plugin58::Permission::SceneWrite,
          plugin58::Permission::ProjectRead,
          plugin58::Permission::ProjectWrite,
          plugin58::Permission::FilesystemRead,
          plugin58::Permission::FilesystemWrite,
          plugin58::Permission::Network,
          plugin58::Permission::ProcessExec,
          plugin58::Permission::Clipboard};
      for (plugin58::Permission permission : all_permissions) {
        const bool requested =
            std::find(selected->permissions.begin(),
                      selected->permissions.end(), permission) !=
            selected->permissions.end();
        const bool allowed =
            document->catalog.policy().allows(permission);
        bool checked = requested;
        char label[160];
        std::snprintf(label, sizeof(label), "%s%s",
                      plugin58::permission_name(permission),
                      allowed ? "" : " (denied by policy)");
        if (ImGui::Checkbox(label, &checked)) {
          plugin58::Manifest edited = *selected;
          if (checked) {
            edited.permissions.push_back(permission);
          } else {
            edited.permissions.erase(
                std::remove(edited.permissions.begin(),
                            edited.permissions.end(), permission),
                edited.permissions.end());
          }
          state->last_error =
              update_plugin_in_document(document, edited);
        }
        ++result.permission_rows;
        ++result.draw.rows_shown;
      }
      ImGui::TextUnformatted("Dependencies");
      if (selected->dependencies.empty())
        ImGui::TextDisabled(
            "No dependencies (none are invented)");
      for (const plugin58::Dependency& dependency :
           selected->dependencies) {
        ImGui::TextDisabled("depends on %s >= %s",
                            dependency.plugin_id.c_str(),
                            dependency.min_version.c_str());
        ++result.dependency_rows;
        ++result.draw.rows_shown;
      }
      detail::text_input("Dependency id",
                         state->dependency_input,
                         sizeof(state->dependency_input));
      detail::text_input(
          "Dependency min version",
          state->dependency_version_input,
          sizeof(state->dependency_version_input));
      if (ImGui::SmallButton("Add Dependency")) {
        plugin58::Manifest edited = *selected;
        edited.dependencies.push_back(
            {state->dependency_input,
             state->dependency_version_input});
        state->last_error =
            update_plugin_in_document(document, edited);
      }
      if (ImGui::SmallButton("Load Plugin"))
        state->last_error =
            refuse_load_plugin(*document, selected->id);
      ImGui::SameLine();
      if (ImGui::SmallButton("Execute Plugin"))
        state->last_error =
            refuse_load_plugin(*document, selected->id);
      ImGui::SameLine();
      ImGui::TextDisabled("(both refused by name)");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Resolved load order");
    const plugin58::LoadOrderResult order =
        document->catalog.resolve_load_order();
    result.load_order_error = order.error;
    if (order.ok()) {
      if (order.order.empty())
        ImGui::TextDisabled(
            "Load order empty (no manifests to order)");
      for (std::size_t i = 0; i < order.order.size(); ++i) {
        ImGui::TextDisabled("%zu. %s", i + 1,
                            order.order[i].c_str());
        ++result.load_order_rows;
        ++result.draw.rows_shown;
      }
    } else {
      detail::error_line(order.error);
    }
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s",
        plugin58::describe_catalog(document->catalog).c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels85
