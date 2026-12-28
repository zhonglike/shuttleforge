#pragma once

// Shuttleforge editor, 109th cut B group
// (2026-12-27): theme wiring into EditorApp /
// UiContext. The 108th cut shipped the theme data
// layer (editor_theme108.h: dark / light /
// high_contrast token table, WCAG gates, ImGui
// style mapping, headless frames) but deliberately
// left it unwired because ui_context.cpp called
// ImGui::StyleColorsDark and its begin_frame reset
// the style on DPI change, which would have
// stomped any applied theme back to the default.
// This cut teaches that reset about themes and
// wires the rest:
//
//   1. UiContext owns the current theme (name +
//      switch count; the public header stays
//      ImGui-free). init() applies it, set_theme()
//      switches it live, and the DPI reset in
//      begin_frame() rebuilds the style from the
//      CURRENT theme scaled by the new DPI --
//      never from StyleColorsDark. An illegal
//      theme name is refused by name with the
//      state and the live style untouched.
//   2. EditorApp's View menu gains a Theme submenu
//      (Dark / Light / High Contrast, check mark on
//      the current theme) rendered by
//      render_theme_submenu() below, so the menu
//      the user clicks and the menu the headless
//      evidence frame clicks are the same code.
//      The status-bar error text and the UI clear
//      color also read theme tokens (error /
//      background) instead of hard-coded values.
//   3. Persistence: a third versioned sibling ini
//      next to the ninety-third cut's layout and
//      ImGui inis --
//      shuttleforge_editor_theme.v1.ini -- under the
//      same opt-in host config
//      (EditorApp::set_layout_ini_config). Startup
//      decision mirrors decide_ini_startup:
//      disabled / seed-default / load-existing /
//      refused-by-name. An illegal theme value (or
//      any malformed line) is a named refusal shown
//      in the status bar; the file is preserved
//      byte-identical and shutdown writes nothing
//      for it -- no silent fallback-and-overwrite.
//      Headless/scripted runs stay deterministic:
//      dark default, no file touched.
//   4. Headless whole-window evidence:
//      render_whole_window_evidence_frame109()
//      builds a full editor-chrome frame (main menu
//      bar with File/Edit/View>Theme, Hierarchy /
//      Viewport / Inspector / Content Browser
//      panels, status bar) through the real
//      UiContext, so tests can run one frame per
//      theme, assert draw commands / vertices /
//      token vertex colors, click View>Theme>Light
//      with injected events, change DPI, and check
//      the theme survives the style reset. This
//      harness mirrors the editor chrome; it is not
//      EditorApp::frame (that needs an rhi device
//      and is syntax-checked only in this cut).
//
// Honest limits: real window GUI is NOT_VERIFIED
// (no DISPLAY on the development VM), real mouse
// clicking / hover / focus is NOT_VERIFIED
// (injected events only), GPU texture upload is
// NOT_VERIFIED (dummy TexID, CPU draw data only).
// A3 is not authorised and is not done here; no
// AiPolicy is widened; no claim of surpassing UE
// is made. Including this header needs the
// vendored ImGui include path (cut-105 route);
// only .cpp files and tests include it, the
// EditorApp/UiContext public headers stay
// ImGui-free.
//
// MSVC C1054 note: flat structs and sequential
// calls only; initializer nesting depth stays far
// below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::theme109 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppWired = true;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Theme109:") + name + ":" + ctx;
}
}  // namespace detail

// ---- State helpers --------------------------------
// Reconstruct a ThemeState from the name + switch
// count UiContext/EditorApp store in their
// ImGui-free public headers. Illegal names refuse
// by name and leave *out untouched.
inline std::string make_state(const std::string& name,
                              std::uint64_t switch_count,
                              theme108::ThemeState* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "make_state");
  theme108::ThemeId id = theme108::ThemeId::Dark;
  const std::string error =
      theme108::parse_theme_id(name, &id);
  if (!error.empty()) return error;
  theme108::ThemeState candidate;
  candidate.current = id;
  candidate.switch_count = switch_count;
  candidate.window_open = false;
  *out = candidate;
  return "";
}

// Switch by persisted name ("dark" / "light" /
// "high_contrast"). Same-theme is a no-op that
// does not inflate the counter (108 semantics);
// an illegal name refuses by name with the state
// untouched -- never a silent default.
inline std::string switch_theme_by_name(
    theme108::ThemeState* state, const std::string& name) {
  if (state == nullptr)
    return detail::err("NullTarget",
                       "switch_theme_by_name");
  theme108::ThemeId id = theme108::ThemeId::Dark;
  const std::string error =
      theme108::parse_theme_id(name, &id);
  if (!error.empty()) return error;
  return theme108::set_theme(state, id);
}

// ---- View menu model ------------------------------
// One item per shipped theme, in menu order. The
// label is what the user reads; persisted_name is
// what the ini file and UiContext store.
struct ThemeMenuItem109 {
  theme108::ThemeId id = theme108::ThemeId::Dark;
  const char* label = "Dark";
  const char* persisted_name = "dark";
  bool checked = false;
};

inline std::vector<ThemeMenuItem109> theme_menu_items(
    const theme108::ThemeState& state) {
  std::vector<ThemeMenuItem109> items;
  const theme108::ThemeId ids[] = {
      theme108::ThemeId::Dark, theme108::ThemeId::Light,
      theme108::ThemeId::HighContrast};
  const char* labels[] = {"Dark", "Light",
                          "High Contrast"};
  for (int i = 0; i < 3; ++i) {
    ThemeMenuItem109 item;
    item.id = ids[i];
    item.label = labels[i];
    item.persisted_name = theme108::theme_id_name(ids[i]);
    item.checked = state.current == ids[i];
    items.push_back(item);
  }
  return items;
}

// Probe rects for the rendered submenu, filled by
// render_theme_submenu() when the caller passes a
// probe. Item order matches theme_menu_items().
// Rects are only valid for items actually
// submitted this frame (menu open); a closed menu
// leaves item_valid false, which is exactly how
// the evidence test knows it must click View
// first.
struct ThemeMenuProbe109 {
  std::size_t item_count = 0;
  bool submenu_open = false;
  bool submenu_valid = false;
  float submenu_x = 0.0f;
  float submenu_y = 0.0f;
  float submenu_width = 0.0f;
  float submenu_height = 0.0f;
  bool item_checked[3] = {false, false, false};
  bool item_valid[3] = {false, false, false};
  // The Theme submenu label itself, filled by
  // render_whole_window_evidence_frame (whose
  // submenu_* fields describe the View label).
  bool theme_submenu_open = false;
  bool theme_submenu_valid = false;
  float theme_submenu_x = 0.0f;
  float theme_submenu_y = 0.0f;
  float theme_submenu_width = 0.0f;
  float theme_submenu_height = 0.0f;
  float item_x[3] = {0.0f, 0.0f, 0.0f};
  float item_y[3] = {0.0f, 0.0f, 0.0f};
  float item_width[3] = {0.0f, 0.0f, 0.0f};
  float item_height[3] = {0.0f, 0.0f, 0.0f};
};

// Render the Theme submenu. Must be called inside
// an open menu (EditorApp calls it inside the View
// menu). Returns the persisted name the user
// clicked this frame, or "" when nothing was
// clicked. The caller owns applying the switch
// (EditorApp::set_theme / UiContext::set_theme),
// so a refused switch can be surfaced by name.
inline std::string render_theme_submenu(
    const theme108::ThemeState& state,
    ThemeMenuProbe109* probe) {
  const std::vector<ThemeMenuItem109> items =
      theme_menu_items(state);
  if (probe != nullptr) {
    probe->item_count = items.size();
    probe->submenu_open = false;
    probe->submenu_valid = false;
    for (std::size_t i = 0; i < items.size() && i < 3;
         ++i) {
      probe->item_checked[i] = items[i].checked;
      probe->item_valid[i] = false;
    }
  }
  std::string clicked;
  const bool open = ImGui::BeginMenu("Theme");
  if (probe != nullptr) {
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    probe->submenu_open = open;
    probe->submenu_valid = true;
    probe->submenu_x = min.x;
    probe->submenu_y = min.y;
    probe->submenu_width = max.x - min.x;
    probe->submenu_height = max.y - min.y;
  }
  if (open) {
    for (std::size_t i = 0; i < items.size(); ++i) {
      if (ImGui::MenuItem(items[i].label, nullptr,
                          items[i].checked)) {
        clicked = items[i].persisted_name;
      }
      if (probe != nullptr && i < 3) {
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        probe->item_valid[i] = true;
        probe->item_x[i] = min.x;
        probe->item_y[i] = min.y;
        probe->item_width[i] = max.x - min.x;
        probe->item_height[i] = max.y - min.y;
      }
    }
    ImGui::EndMenu();
  }
  return clicked;
}

// ---- Style application with DPI -------------------
// Build a fresh style from a theme, scaled by DPI.
// This is the reset UiContext::begin_frame runs on
// DPI change: colors and metrics come from the
// CURRENT theme (ScaleAllSizes scales sizes only,
// never colors), so a DPI change can no longer
// stomp the theme back to a hard-coded default.
// A refused apply leaves *out untouched.
inline std::string apply_theme_scaled(
    const theme108::Theme& theme, float dpi_scale,
    ImGuiStyle* out) {
  if (out == nullptr)
    return detail::err("NullTarget",
                       "apply_theme_scaled");
  if (!std::isfinite(dpi_scale) || dpi_scale < 0.25f ||
      dpi_scale > 8.0f) {
    return detail::err(
        "DpiRefused",
        "dpi=" + std::to_string(dpi_scale) +
            " supported=0.25..8");
  }
  ImGuiStyle style;
  const std::string error =
      theme108::apply_theme_to_style(theme, &style);
  if (!error.empty()) return error;
  style.ScaleAllSizes(dpi_scale);
  // ScaleAllSizes deliberately leaves border sizes
  // unscaled (hairlines stay hairlines), but the
  // theme border width is a logical-pixel metric --
  // high contrast's 2px border must stay
  // proportionally strong at high DPI, not shrink
  // relative to everything else. Scale it here.
  style.WindowBorderSize =
      theme.metrics.border_width * dpi_scale;
  style.ChildBorderSize =
      theme.metrics.border_width * dpi_scale;
  style.PopupBorderSize =
      theme.metrics.border_width * dpi_scale;
  style.FrameBorderSize =
      theme.metrics.border_width * dpi_scale;
  style.TabBorderSize =
      theme.metrics.border_width * dpi_scale;
  *out = style;
  return "";
}

// Current theme's token as an ImVec4, for the
// caller-pushed tokens with no ImGuiCol slot
// (text_secondary / selection_text / warning /
// error) and for token-driven chrome such as the
// status-bar error text.
inline std::string token_imvec4(
    const theme108::ThemeState& state,
    theme108::Token token, ImVec4* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "token_imvec4");
  theme108::Theme theme;
  std::string error =
      theme108::current_theme(state, &theme);
  if (!error.empty()) return error;
  const theme108::Color* color = theme.find(token);
  if (color == nullptr) {
    return detail::err(
        "MissingTokenRefused",
        "theme=" + theme.name + " token=" +
            theme108::token_name(token));
  }
  *out = theme108::to_imvec4(*color);
  return "";
}

// UI framebuffer clear color from the background
// token, so the gaps around panels match the
// theme instead of a hard-coded dark blue-gray.
inline std::string background_clear_color(
    const theme108::ThemeState& state, float out[4]) {
  if (out == nullptr)
    return detail::err("NullTarget",
                       "background_clear_color");
  ImVec4 color;
  const std::string error = token_imvec4(
      state, theme108::Token::Background, &color);
  if (!error.empty()) return error;
  out[0] = color.x;
  out[1] = color.y;
  out[2] = color.z;
  out[3] = color.w;
  return "";
}

// ---- Persistence: theme ini sibling ---------------
// Third versioned sibling under the same opt-in
// directory as the layout/ImGui inis. Format is
// strict and transactional, mirroring the 108
// state serialization with an editor-owned header:
//
//   shuttleforge-editor-theme v1
//   theme=light
//   switches=3
//   window_open=false
inline constexpr int kThemeIniVersion =
    dispatch93::kIniVersion;

inline std::string theme_ini_filename(int version) {
  return "shuttleforge_editor_theme.v" +
         std::to_string(version) + ".ini";
}

struct ThemeIniPath109 {
  std::string error;  // "" when usable
  std::string path;
  bool ok() const { return error.empty(); }
};

inline ThemeIniPath109 theme_ini_path(
    const std::string& directory,
    int version = kThemeIniVersion) {
  ThemeIniPath109 out;
  if (version != kThemeIniVersion) {
    out.error = detail::err(
        "ThemeIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kThemeIniVersion));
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
  out.path = prefix + theme_ini_filename(version);
  return out;
}

inline theme108::SerializeResult serialize_theme_ini(
    const theme108::ThemeState& state) {
  theme108::SerializeResult result;
  if (state.window_open) {
    result.error = detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
    return result;
  }
  if (!theme108::theme_id_valid(state.current)) {
    result.error = detail::err(
        "ThemeIdRefused",
        "value=" +
            std::to_string(static_cast<int>(state.current)));
    return result;
  }
  result.text = "shuttleforge-editor-theme v1\n";
  result.text += std::string("theme=") +
                 theme108::theme_id_name(state.current) +
                 "\n";
  result.text +=
      "switches=" + std::to_string(state.switch_count) +
      "\n";
  result.text += "window_open=false\n";
  return result;
}

// Strict transactional parse: exact header, exact
// key order, no extra/duplicate/unknown lines, no
// carriage returns, illegal theme value refused by
// name (with the supported list), switches a plain
// unsigned decimal. A refused parse leaves *out
// untouched.
inline std::string parse_theme_ini(
    const std::string& text, theme108::ThemeState* out) {
  const auto fail = [](std::size_t line,
                       const std::string& reason) {
    return detail::err(
        "ThemeIniInvalid",
        "line=" + std::to_string(line + 1) +
            " reason=" + reason);
  };
  if (out == nullptr) return fail(0, "null_target");
  if (text.find('\r') != std::string::npos)
    return fail(0, "carriage_return");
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
  if (lines.size() != 4) return fail(0, "line_count");
  if (lines[0] != "shuttleforge-editor-theme v1") {
    // A different version header is named as such,
    // not lumped into a generic parse failure.
    if (lines[0].compare(0, 27,
                         "shuttleforge-editor-theme v") ==
        0) {
      return detail::err(
          "ThemeIniVersionMismatch",
          "header=" + lines[0] +
              ":expected=shuttleforge-editor-theme v1");
    }
    return fail(0, "header");
  }
  const std::string theme_prefix = "theme=";
  if (lines[1].compare(0, theme_prefix.size(),
                       theme_prefix) != 0)
    return fail(1, "theme_key");
  const std::string theme_name =
      lines[1].substr(theme_prefix.size());
  theme108::ThemeState candidate;
  const std::string id_error =
      theme108::parse_theme_id(theme_name,
                               &candidate.current);
  if (!id_error.empty())
    return fail(1, "theme_value") + ":" + id_error;
  const std::string switches_prefix = "switches=";
  if (lines[2].compare(0, switches_prefix.size(),
                       switches_prefix) != 0)
    return fail(2, "switches_key");
  const std::string switches_text =
      lines[2].substr(switches_prefix.size());
  if (switches_text.empty() || switches_text.size() > 19)
    return fail(2, "switches_value");
  if (switches_text.size() > 1 && switches_text[0] == '0')
    return fail(2, "switches_leading_zero");
  std::uint64_t switches = 0;
  for (char c : switches_text) {
    if (c < '0' || c > '9')
      return fail(2, "switches_value");
    switches = switches * 10 +
               static_cast<std::uint64_t>(c - '0');
  }
  candidate.switch_count = switches;
  if (lines[3] != "window_open=false")
    return fail(3, "window_open");
  candidate.window_open = false;
  *out = candidate;
  return "";
}

enum class ThemeStartupDecision109 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no theme file yet
  LoadExisting,  // enabled, theme file parsed ok
  RefusedNamed,  // enabled, refused by name; preserved
};

inline const char* theme_startup_decision_name(
    ThemeStartupDecision109 decision) {
  switch (decision) {
    case ThemeStartupDecision109::Disabled:
      return "disabled";
    case ThemeStartupDecision109::SeedDefault:
      return "seed_default";
    case ThemeStartupDecision109::LoadExisting:
      return "load_existing";
    case ThemeStartupDecision109::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct ThemeStartup109 {
  ThemeStartupDecision109 decision =
      ThemeStartupDecision109::Disabled;
  // Named status line for the status bar / probe.
  std::string status;
  std::string path;
  // State to run with: the loaded state on
  // LoadExisting, the dark default otherwise. On
  // RefusedNamed the default is NOT silent -- the
  // status names the refusal, the file is
  // preserved, and prepare_theme_save refuses, so
  // the illegal value is never overwritten.
  theme108::ThemeState state;
  bool persistence_active() const {
    return decision ==
               ThemeStartupDecision109::SeedDefault ||
           decision ==
               ThemeStartupDecision109::LoadExisting;
  }
};

// Pure startup decision, mirroring
// dispatch93::decide_ini_startup. A read error on
// an existing file is the caller's to turn into a
// refusal (never seed over an unreadable file);
// EditorApp does that before calling this.
inline ThemeStartup109 decide_theme_startup(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text) {
  ThemeStartup109 out;
  if (!enabled) {
    out.decision = ThemeStartupDecision109::Disabled;
    out.status =
        "ThemeIniDisabled:host_not_enabled:theme=dark";
    return out;
  }
  const ThemeIniPath109 path = theme_ini_path(directory);
  if (!path.ok()) {
    out.decision = ThemeStartupDecision109::RefusedNamed;
    out.status = path.error +
                 ":theme_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = ThemeStartupDecision109::SeedDefault;
    out.status = "ThemeIniSeedDefault:path=" + path.path +
                 ":theme=dark";
    return out;
  }
  theme108::ThemeState parsed;
  const std::string error =
      parse_theme_ini(*existing_text, &parsed);
  if (!error.empty()) {
    out.decision = ThemeStartupDecision109::RefusedNamed;
    out.status = error +
                 ":theme_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = ThemeStartupDecision109::LoadExisting;
  out.state = parsed;
  out.status = "ThemeIniLoaded:path=" + path.path +
               ":theme=" +
               theme108::theme_id_name(parsed.current);
  return out;
}

struct ThemeSave109 {
  std::string error;  // "" when text may be written
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare the shutdown write. Disabled/refused
// startups never produce a write (the preserved
// file stays byte-identical). The serialized text
// is re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly what
// the next startup will accept.
inline ThemeSave109 prepare_theme_save(
    const ThemeStartup109& startup,
    const theme108::ThemeState& state) {
  ThemeSave109 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "ThemeIniSaveRefused",
        std::string("decision=") +
            theme_startup_decision_name(startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  const theme108::SerializeResult serialized =
      serialize_theme_ini(state);
  if (!serialized.ok()) {
    out.error = serialized.error;
    return out;
  }
  theme108::ThemeState round_trip;
  const std::string error =
      parse_theme_ini(serialized.text, &round_trip);
  if (!error.empty() || !(round_trip == state) ||
      serialize_theme_ini(round_trip).text !=
          serialized.text) {
    out.error = detail::err("ThemeIniSaveRefused",
                            "round_trip_failed:" + error);
    return out;
  }
  out.path = startup.path;
  out.text = serialized.text;
  return out;
}

// ---- Whole-window evidence frame ------------------
// Draw-data evidence collected from one rendered
// frame: command / vertex / index counts plus the
// sorted unique vertex colors, so tests can assert
// token colors actually reached the draw data.
struct DrawEvidence109 {
  int draw_cmds = 0;
  int total_vtx = 0;
  int total_idx = 0;
  std::vector<std::uint32_t> vertex_colors;
  bool has_vertex_color(std::uint32_t packed) const {
    return std::binary_search(vertex_colors.begin(),
                              vertex_colors.end(),
                              packed);
  }
};

inline DrawEvidence109 collect_draw_evidence(
    const ImDrawData* draw_data) {
  DrawEvidence109 out;
  if (draw_data == nullptr) return out;
  out.draw_cmds = draw_data->CmdListsCount;
  out.total_vtx = draw_data->TotalVtxCount;
  out.total_idx = draw_data->TotalIdxCount;
  for (int i = 0; i < draw_data->CmdListsCount; ++i) {
    const ImDrawList* list = draw_data->CmdLists[i];
    if (list == nullptr) continue;
    for (const ImDrawVert& vertex : list->VtxBuffer)
      out.vertex_colors.push_back(vertex.col);
  }
  std::sort(out.vertex_colors.begin(),
            out.vertex_colors.end());
  out.vertex_colors.erase(
      std::unique(out.vertex_colors.begin(),
                  out.vertex_colors.end()),
      out.vertex_colors.end());
  return out;
}

inline std::string describe_evidence(
    const char* label, const DrawEvidence109& evidence) {
  return std::string(label) +
         " cmds=" + std::to_string(evidence.draw_cmds) +
         " vtx=" + std::to_string(evidence.total_vtx) +
         " idx=" + std::to_string(evidence.total_idx) +
         " colors=" +
         std::to_string(evidence.vertex_colors.size());
}

// Build one whole-editor-window frame inside an
// already-begun ImGui frame (UiContext::begin_frame
// in the test): main menu bar (File / Edit / View
// with the real Theme submenu), Hierarchy /
// Viewport / Inspector / Content Browser panels
// and a status bar, exercising the token surface
// (text, secondary, disabled, button, checkbox,
// slider, selected selectable with selection_text
// pushed, tab bar, table header, progress bar,
// warning / error copy). Returns the persisted
// theme name clicked in the submenu this frame,
// or "". View-menu probe rects (the View label
// itself) go to *view_probe when non-null:
// submenu_valid/submenu_* then describe the View
// menu label, item_* the Theme submenu items.
//
// This mirrors the editor chrome for evidence; it
// is not EditorApp::frame. Real window / real
// click / GPU upload NOT_VERIFIED.
inline std::string render_whole_window_evidence_frame(
    const theme108::ThemeState& state,
    ThemeMenuProbe109* view_probe) {
  std::string clicked;
  theme108::Theme theme;
  const bool have_theme =
      theme108::current_theme(state, &theme).empty();
  const auto token_color = [&theme, have_theme](
                               theme108::Token token) {
    if (!have_theme) return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
    return theme108::to_imvec4(
        theme.color_or(token, theme108::gray(255)));
  };
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (view_probe != nullptr) {
    // Fresh validity every frame: stale rects from
    // a menu that has since closed must not read
    // as clickable.
    view_probe->theme_submenu_open = false;
    view_probe->theme_submenu_valid = false;
    view_probe->item_count = theme_menu_items(state).size();
    for (int i = 0; i < 3; ++i)
      view_probe->item_valid[i] = false;
  }

  if (ImGui::BeginMainMenuBar()) {
    if (ImGui::BeginMenu("File")) {
      ImGui::MenuItem("New Project");
      ImGui::MenuItem("Save Project", "Ctrl+S");
      ImGui::Separator();
      ImGui::MenuItem("Quit");
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit")) {
      ImGui::MenuItem("Undo", "Ctrl+Z");
      ImGui::MenuItem("Redo", "Ctrl+Y");
      ImGui::EndMenu();
    }
    const bool view_open = ImGui::BeginMenu("View");
    if (view_probe != nullptr) {
      const ImVec2 min = ImGui::GetItemRectMin();
      const ImVec2 max = ImGui::GetItemRectMax();
      view_probe->submenu_open = view_open;
      view_probe->submenu_valid = true;
      view_probe->submenu_x = min.x;
      view_probe->submenu_y = min.y;
      view_probe->submenu_width = max.x - min.x;
      view_probe->submenu_height = max.y - min.y;
    }
    if (view_open) {
      ImGui::MenuItem("History Panel");
      ImGui::MenuItem("AICL Panel", nullptr, true);
      ImGui::MenuItem("Viewport", nullptr, true);
      ImGui::Separator();
      ThemeMenuProbe109 theme_probe;
      clicked = render_theme_submenu(
          state, view_probe != nullptr ? &theme_probe
                                       : nullptr);
      if (view_probe != nullptr) {
        view_probe->item_count = theme_probe.item_count;
        view_probe->theme_submenu_open =
            theme_probe.submenu_open;
        view_probe->theme_submenu_valid =
            theme_probe.submenu_valid;
        view_probe->theme_submenu_x = theme_probe.submenu_x;
        view_probe->theme_submenu_y = theme_probe.submenu_y;
        view_probe->theme_submenu_width =
            theme_probe.submenu_width;
        view_probe->theme_submenu_height =
            theme_probe.submenu_height;
        for (int i = 0; i < 3; ++i) {
          view_probe->item_checked[i] =
              theme_probe.item_checked[i];
          view_probe->item_valid[i] =
              theme_probe.item_valid[i];
          view_probe->item_x[i] = theme_probe.item_x[i];
          view_probe->item_y[i] = theme_probe.item_y[i];
          view_probe->item_width[i] =
              theme_probe.item_width[i];
          view_probe->item_height[i] =
              theme_probe.item_height[i];
        }
      }
      ImGui::Separator();
      ImGui::MenuItem("Gizmo: Translate", "W", true);
      ImGui::MenuItem("Frame All", "F");
      ImGui::EndMenu();
    }
    ImGui::Separator();
    ImGui::Text("(no project)");
    ImGui::EndMainMenuBar();
  }

  const float menu_height = ImGui::GetFrameHeight();
  const float status_height = 24.0f;
  const float left_width = display.x * 0.22f;
  const float right_width = display.x * 0.26f;
  const float center_width =
      display.x - left_width - right_width;
  const float body_height =
      display.y - menu_height - status_height;
  const float bottom_height = body_height * 0.28f;
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(left_width, body_height), ImGuiCond_Always);
  if (ImGui::Begin("Hierarchy", nullptr, panel_flags)) {
    ImGui::Text("Scene");
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        token_color(theme108::Token::TextSecondary));
    ImGui::Text("3 objects");
    ImGui::PopStyleColor();
    const char* rows[] = {"Root", "Camera", "Light"};
    for (int i = 0; i < 3; ++i) {
      if (i == 1) {
        // Selected row: selection behind
        // selection_text, the documented caller duty
        // (white on black in high contrast).
        ImGui::PushStyleColor(
            ImGuiCol_Text,
            token_color(theme108::Token::SelectionText));
        ImGui::Selectable(rows[i], true);
        ImGui::PopStyleColor();
      } else {
        ImGui::Selectable(rows[i], false);
      }
    }
    ImGui::TextDisabled("Hidden object");
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width, menu_height), ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(center_width, body_height - bottom_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport", nullptr, panel_flags)) {
    ImGui::Text("Viewport 1280x720");
    if (ImGui::BeginTabBar("ViewportTabs")) {
      if (ImGui::BeginTabItem("Scene")) {
        ImGui::Text("Scene view");
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Game")) {
        ImGui::Text("Game view");
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }
    ImGui::ProgressBar(0.42f, ImVec2(-1.0f, 0.0f),
                       "42%");
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width,
             menu_height + body_height - bottom_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(center_width, bottom_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Content Browser", nullptr,
                   panel_flags)) {
    if (ImGui::BeginTable("Assets", 2,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Name");
      ImGui::TableSetupColumn("Kind");
      ImGui::TableHeadersRow();
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::Text("main.wfscene");
      ImGui::TableNextColumn();
      ImGui::Text("scene");
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::Text("helmet.glb");
      ImGui::TableNextColumn();
      ImGui::Text("mesh");
      ImGui::EndTable();
    }
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width + center_width, menu_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(right_width, body_height), ImGuiCond_Always);
  if (ImGui::Begin("Inspector", nullptr, panel_flags)) {
    ImGui::Text("Camera");
    static float position = 0.5f;
    ImGui::SliderFloat("Position X", &position, 0.0f,
                       1.0f);
    static bool visible = true;
    ImGui::Checkbox("Visible", &visible);
    ImGui::Button("Apply");
    ImGui::SameLine();
    ImGui::Button("Reset");
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        token_color(theme108::Token::Warning));
    ImGui::Text("Warning: unsaved changes");
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        token_color(theme108::Token::Error));
    ImGui::Text("Error: none");
    ImGui::PopStyleColor();
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x, status_height), ImGuiCond_Always);
  if (ImGui::Begin("StatusBar", nullptr,
                   panel_flags |
                       ImGuiWindowFlags_NoTitleBar |
                       ImGuiWindowFlags_NoScrollbar)) {
    ImGui::Text("Saved | Objects: 3 | Theme: %s",
                theme108::theme_id_name(state.current));
  }
  ImGui::End();

  return clicked;
}

}  // namespace wf::editor::theme109
