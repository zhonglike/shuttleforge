#pragma once

// Shuttleforge editor, 108th cut B group
// (2026-12-27): editor theme system, data layer
// plus Dear ImGui style mapping plus headless
// frame evidence.
//
// Three shipped themes, black-and-white minimal
// aesthetic throughout:
//   dark          near-black background, white
//                 text, gray scale surfaces;
//   light         white background, black text,
//                 gray scale surfaces;
//   high_contrast pure black surfaces, pure
//                 white text and strong (2px)
//                 white borders, square corners.
// The accent is restrained and monochrome (white
// on dark / black on light / white on high
// contrast); the only chromatic tokens in any
// theme are the semantic warning and error
// colors, and validation refuses a chromatic
// value on any other token by name.
//
// What this cut proves, headless (no display):
//   1. A named token table (42 tokens: background,
//      panel, border, text, secondary text,
//      accent, selection, warning, error, ...)
//      with RGBA values per theme, plus border
//      width / rounding / scrollbar metrics.
//   2. Validation with named refusals: unknown
//      token, duplicate token, missing token,
//      illegal value (non-opaque token, chromatic
//      non-semantic token, metric out of range),
//      theme id/name mismatch, and WCAG 2.x
//      contrast gates (relative luminance and
//      contrast ratio by the WCAG formula) for
//      text / secondary / disabled / accent /
//      selection-text / warning / error against
//      the surfaces they sit on, plus border
//      visibility floors.
//   3. Strict serialization round-trip for a theme
//      and for the theme-switch state; the parser
//      is transactional (a refused parse leaves
//      the target untouched) and names unknown /
//      duplicate / missing tokens and bad values.
//   4. ImGui style mapping: every ImGuiCol slot
//      (ImGuiCol_COUNT of them, vendored docking
//      1.91.9b in third_party/imgui) is mapped to
//      exactly one token (with an alpha override
//      only where ImGui expects translucency:
//      shadows, dimming, docking preview, text
//      selection). Four tokens have no dedicated
//      ImGui slot and are listed as such:
//      text_secondary, selection_text, warning,
//      error (callers
//      push them as ImGuiCol_Text explicitly; in
//      particular a selected row in high contrast
//      is white selection behind black
//      selection_text, which the caller must push
//      because ImGui draws header text with
//      ImGuiCol_Text).
//   5. Headless real frames: an ImGui context with
//      no display runs NewFrame/Render per theme
//      (window, text, disabled text, button,
//      checkbox, slider, selectable, progress
//      bar); after applying a theme the live
//      ImGuiStyle colors are asserted equal to the
//      token values, draw commands and vertices
//      are non-empty, the background / text /
//      border / button / check-mark vertex colors
//      are present in the draw data, and switching
//      theme between frames changes the style and
//      the vertex color set.
//
// Wiring: the 109th cut B group wired this layer
// into EditorApp / UiContext (editor_theme109.h):
// UiContext owns the current theme, its DPI reset
// rebuilds from that theme instead of
// ImGui::StyleColorsDark, the View menu switches
// themes, and the choice persists in a versioned
// ini sibling. Honest limits: real
// window GUI is NOT_VERIFIED (no DISPLAY), real
// mouse clicking / hover / focus interaction is
// NOT_VERIFIED, and no GPU upload is claimed
// (dummy TexID, CPU draw data only). A3 is not
// authorised and is not done here; no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path and
// sources at link time (cut-105 route).
//
// MSVC C1054 note: themes are built by sequential
// add() calls and the mapping table is a flat
// array of small structs; initializer nesting
// depth stays far below 15.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::theme108 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppWired = true;  // 109th cut
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

// ---- Tokens --------------------------------------
enum class Token {
  Background,
  Panel,
  PanelAlt,
  Border,
  BorderStrong,
  Text,
  TextSecondary,
  TextDisabled,
  Accent,
  AccentHover,
  AccentActive,
  Selection,
  SelectionText,
  Frame,
  FrameHover,
  FrameActive,
  TitleBar,
  TitleBarActive,
  MenuBar,
  Button,
  ButtonHover,
  ButtonActive,
  Header,
  HeaderHover,
  HeaderActive,
  ScrollbarBg,
  ScrollbarGrab,
  CheckMark,
  SliderGrab,
  SliderGrabActive,
  Tab,
  TabSelected,
  Warning,
  Error,
  Link,
  PlotLines,
  TableHeader,
  TableRow,
  TableRowAlt,
  DragDropTarget,
  NavCursor,
  TextSelectedBg,
  Count
};

inline constexpr std::size_t kTokenCount =
    static_cast<std::size_t>(Token::Count);
static_assert(kTokenCount == 42, "token count drift");

inline const char* token_name(Token token) {
  switch (token) {
    case Token::Background: return "background";
    case Token::Panel: return "panel";
    case Token::PanelAlt: return "panel_alt";
    case Token::Border: return "border";
    case Token::BorderStrong: return "border_strong";
    case Token::Text: return "text";
    case Token::TextSecondary: return "text_secondary";
    case Token::TextDisabled: return "text_disabled";
    case Token::Accent: return "accent";
    case Token::AccentHover: return "accent_hover";
    case Token::AccentActive: return "accent_active";
    case Token::Selection: return "selection";
    case Token::SelectionText: return "selection_text";
    case Token::Frame: return "frame";
    case Token::FrameHover: return "frame_hover";
    case Token::FrameActive: return "frame_active";
    case Token::TitleBar: return "title_bar";
    case Token::TitleBarActive: return "title_bar_active";
    case Token::MenuBar: return "menu_bar";
    case Token::Button: return "button";
    case Token::ButtonHover: return "button_hover";
    case Token::ButtonActive: return "button_active";
    case Token::Header: return "header";
    case Token::HeaderHover: return "header_hover";
    case Token::HeaderActive: return "header_active";
    case Token::ScrollbarBg: return "scrollbar_bg";
    case Token::ScrollbarGrab: return "scrollbar_grab";
    case Token::CheckMark: return "check_mark";
    case Token::SliderGrab: return "slider_grab";
    case Token::SliderGrabActive: return "slider_grab_active";
    case Token::Tab: return "tab";
    case Token::TabSelected: return "tab_selected";
    case Token::Warning: return "warning";
    case Token::Error: return "error";
    case Token::Link: return "link";
    case Token::PlotLines: return "plot_lines";
    case Token::TableHeader: return "table_header";
    case Token::TableRow: return "table_row";
    case Token::TableRowAlt: return "table_row_alt";
    case Token::DragDropTarget: return "drag_drop_target";
    case Token::NavCursor: return "nav_cursor";
    case Token::TextSelectedBg: return "text_selected_bg";
    case Token::Count: return "count";
  }
  return "unknown";
}

inline bool token_from_name(const std::string& name,
                            Token* out) {
  for (std::size_t i = 0; i < kTokenCount; ++i) {
    const Token token = static_cast<Token>(i);
    if (name == token_name(token)) {
      if (out != nullptr) *out = token;
      return true;
    }
  }
  return false;
}

// Only the semantic tokens may be chromatic;
// everything else is gray scale by design.
inline bool token_may_be_chromatic(Token token) {
  return token == Token::Warning || token == Token::Error;
}

struct Color {
  std::uint8_t r = 0;
  std::uint8_t g = 0;
  std::uint8_t b = 0;
  std::uint8_t a = 255;
  bool operator==(const Color& other) const {
    return r == other.r && g == other.g && b == other.b &&
           a == other.a;
  }
  bool is_gray() const { return r == g && g == b; }
};

inline Color gray(std::uint8_t v) { return Color{v, v, v, 255}; }
inline Color rgb(std::uint8_t r, std::uint8_t g,
                 std::uint8_t b) {
  return Color{r, g, b, 255};
}

inline ImVec4 to_imvec4(Color color, float alpha_scale = 1.0f) {
  const float alpha =
      (static_cast<float>(color.a) / 255.0f) * alpha_scale;
  return ImVec4(static_cast<float>(color.r) / 255.0f,
                static_cast<float>(color.g) / 255.0f,
                static_cast<float>(color.b) / 255.0f, alpha);
}

inline std::uint32_t pack_imu32(Color color) {
  return IM_COL32(color.r, color.g, color.b, color.a);
}

// ---- WCAG contrast -------------------------------
// WCAG 2.x relative luminance: linearize each
// sRGB channel (c/12.92 below 0.04045, else
// ((c+0.055)/1.055)^2.4), then
// L = 0.2126 R + 0.7152 G + 0.0722 B. Contrast
// ratio = (L_light + 0.05) / (L_dark + 0.05).
inline double linear_channel(std::uint8_t value) {
  const double c = static_cast<double>(value) / 255.0;
  if (c <= 0.04045) return c / 12.92;
  return std::pow((c + 0.055) / 1.055, 2.4);
}

inline double relative_luminance(Color color) {
  return 0.2126 * linear_channel(color.r) +
         0.7152 * linear_channel(color.g) +
         0.0722 * linear_channel(color.b);
}

inline double contrast_ratio(Color a, Color b) {
  const double la = relative_luminance(a);
  const double lb = relative_luminance(b);
  const double light = std::max(la, lb);
  const double dark = std::min(la, lb);
  return (light + 0.05) / (dark + 0.05);
}

// ---- Theme ---------------------------------------
enum class ThemeId { Dark, Light, HighContrast };

inline const char* theme_id_name(ThemeId id) {
  switch (id) {
    case ThemeId::Dark: return "dark";
    case ThemeId::Light: return "light";
    case ThemeId::HighContrast: return "high_contrast";
  }
  return "unknown";
}

inline bool theme_id_valid(ThemeId id) {
  return id == ThemeId::Dark || id == ThemeId::Light ||
         id == ThemeId::HighContrast;
}

struct TokenValue {
  Token token = Token::Background;
  Color color;
  bool operator==(const TokenValue& other) const {
    return token == other.token && color == other.color;
  }
};

struct Metrics {
  float border_width = 1.0f;
  float window_rounding = 4.0f;
  float frame_rounding = 3.0f;
  float tab_rounding = 3.0f;
  float grab_rounding = 3.0f;
  float scrollbar_size = 14.0f;
  bool operator==(const Metrics& other) const {
    return border_width == other.border_width &&
           window_rounding == other.window_rounding &&
           frame_rounding == other.frame_rounding &&
           tab_rounding == other.tab_rounding &&
           grab_rounding == other.grab_rounding &&
           scrollbar_size == other.scrollbar_size;
  }
};

struct Theme {
  ThemeId id = ThemeId::Dark;
  std::string name = "dark";
  std::vector<TokenValue> tokens;
  Metrics metrics;
  bool window_open = false;  // report only
  bool operator==(const Theme& other) const {
    return id == other.id && name == other.name &&
           tokens == other.tokens &&
           metrics == other.metrics &&
           window_open == other.window_open;
  }
  const Color* find(Token token) const {
    for (const TokenValue& value : tokens)
      if (value.token == token) return &value.color;
    return nullptr;
  }
  Color color_or(Token token, Color fallback) const {
    const Color* found = find(token);
    return found != nullptr ? *found : fallback;
  }
};

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Theme108:") + name + ":" + ctx;
}
inline void add(Theme* theme, Token token, Color color) {
  TokenValue value;
  value.token = token;
  value.color = color;
  theme->tokens.push_back(value);
}
inline std::string ratio_text(double ratio) {
  const long scaled = std::lround(ratio * 100.0);
  std::string out = std::to_string(scaled / 100) + ".";
  const long frac = scaled % 100;
  if (frac < 10) out += "0";
  out += std::to_string(frac);
  return out;
}
}  // namespace detail

// The three shipped themes. Built by sequential
// add() calls (flat, no deep aggregate nesting).
inline Theme dark_theme() {
  Theme theme;
  theme.id = ThemeId::Dark;
  theme.name = "dark";
  detail::add(&theme, Token::Background, gray(10));
  detail::add(&theme, Token::Panel, gray(20));
  detail::add(&theme, Token::PanelAlt, gray(28));
  detail::add(&theme, Token::Border, gray(46));
  detail::add(&theme, Token::BorderStrong, gray(74));
  detail::add(&theme, Token::Text, gray(242));
  detail::add(&theme, Token::TextSecondary, gray(184));
  detail::add(&theme, Token::TextDisabled, gray(122));
  detail::add(&theme, Token::Accent, gray(255));
  detail::add(&theme, Token::AccentHover, gray(230));
  detail::add(&theme, Token::AccentActive, gray(204));
  detail::add(&theme, Token::Selection, gray(58));
  detail::add(&theme, Token::SelectionText, gray(242));
  detail::add(&theme, Token::Frame, gray(26));
  detail::add(&theme, Token::FrameHover, gray(36));
  detail::add(&theme, Token::FrameActive, gray(46));
  detail::add(&theme, Token::TitleBar, gray(16));
  detail::add(&theme, Token::TitleBarActive, gray(28));
  detail::add(&theme, Token::MenuBar, gray(16));
  detail::add(&theme, Token::Button, gray(34));
  detail::add(&theme, Token::ButtonHover, gray(46));
  detail::add(&theme, Token::ButtonActive, gray(58));
  detail::add(&theme, Token::Header, gray(38));
  detail::add(&theme, Token::HeaderHover, gray(48));
  detail::add(&theme, Token::HeaderActive, gray(58));
  detail::add(&theme, Token::ScrollbarBg, gray(10));
  detail::add(&theme, Token::ScrollbarGrab, gray(58));
  detail::add(&theme, Token::CheckMark, gray(255));
  detail::add(&theme, Token::SliderGrab, gray(217));
  detail::add(&theme, Token::SliderGrabActive, gray(255));
  detail::add(&theme, Token::Tab, gray(22));
  detail::add(&theme, Token::TabSelected, gray(38));
  detail::add(&theme, Token::Warning, rgb(232, 179, 61));
  detail::add(&theme, Token::Error, rgb(242, 109, 109));
  detail::add(&theme, Token::Link, gray(255));
  detail::add(&theme, Token::PlotLines, gray(217));
  detail::add(&theme, Token::TableHeader, gray(28));
  detail::add(&theme, Token::TableRow, gray(16));
  detail::add(&theme, Token::TableRowAlt, gray(22));
  detail::add(&theme, Token::DragDropTarget, gray(255));
  detail::add(&theme, Token::NavCursor, gray(255));
  detail::add(&theme, Token::TextSelectedBg, gray(64));
  theme.metrics.border_width = 1.0f;
  theme.metrics.window_rounding = 4.0f;
  theme.metrics.frame_rounding = 3.0f;
  theme.metrics.tab_rounding = 3.0f;
  theme.metrics.grab_rounding = 3.0f;
  theme.metrics.scrollbar_size = 14.0f;
  return theme;
}

inline Theme light_theme() {
  Theme theme;
  theme.id = ThemeId::Light;
  theme.name = "light";
  detail::add(&theme, Token::Background, gray(255));
  detail::add(&theme, Token::Panel, gray(245));
  detail::add(&theme, Token::PanelAlt, gray(235));
  detail::add(&theme, Token::Border, gray(217));
  detail::add(&theme, Token::BorderStrong, gray(118));
  detail::add(&theme, Token::Text, gray(10));
  detail::add(&theme, Token::TextSecondary, gray(77));
  detail::add(&theme, Token::TextDisabled, gray(138));
  detail::add(&theme, Token::Accent, gray(0));
  detail::add(&theme, Token::AccentHover, gray(38));
  detail::add(&theme, Token::AccentActive, gray(64));
  detail::add(&theme, Token::Selection, gray(224));
  detail::add(&theme, Token::SelectionText, gray(10));
  detail::add(&theme, Token::Frame, gray(240));
  detail::add(&theme, Token::FrameHover, gray(230));
  detail::add(&theme, Token::FrameActive, gray(217));
  detail::add(&theme, Token::TitleBar, gray(240));
  detail::add(&theme, Token::TitleBarActive, gray(224));
  detail::add(&theme, Token::MenuBar, gray(245));
  detail::add(&theme, Token::Button, gray(235));
  detail::add(&theme, Token::ButtonHover, gray(222));
  detail::add(&theme, Token::ButtonActive, gray(204));
  detail::add(&theme, Token::Header, gray(230));
  detail::add(&theme, Token::HeaderHover, gray(219));
  detail::add(&theme, Token::HeaderActive, gray(204));
  detail::add(&theme, Token::ScrollbarBg, gray(245));
  detail::add(&theme, Token::ScrollbarGrab, gray(191));
  detail::add(&theme, Token::CheckMark, gray(0));
  detail::add(&theme, Token::SliderGrab, gray(38));
  detail::add(&theme, Token::SliderGrabActive, gray(0));
  detail::add(&theme, Token::Tab, gray(237));
  detail::add(&theme, Token::TabSelected, gray(255));
  detail::add(&theme, Token::Warning, rgb(122, 77, 0));
  detail::add(&theme, Token::Error, rgb(176, 0, 32));
  detail::add(&theme, Token::Link, gray(0));
  detail::add(&theme, Token::PlotLines, gray(38));
  detail::add(&theme, Token::TableHeader, gray(235));
  detail::add(&theme, Token::TableRow, gray(255));
  detail::add(&theme, Token::TableRowAlt, gray(245));
  detail::add(&theme, Token::DragDropTarget, gray(0));
  detail::add(&theme, Token::NavCursor, gray(0));
  detail::add(&theme, Token::TextSelectedBg, gray(217));
  theme.metrics.border_width = 1.0f;
  theme.metrics.window_rounding = 4.0f;
  theme.metrics.frame_rounding = 3.0f;
  theme.metrics.tab_rounding = 3.0f;
  theme.metrics.grab_rounding = 3.0f;
  theme.metrics.scrollbar_size = 14.0f;
  return theme;
}

inline Theme high_contrast_theme() {
  Theme theme;
  theme.id = ThemeId::HighContrast;
  theme.name = "high_contrast";
  detail::add(&theme, Token::Background, gray(0));
  detail::add(&theme, Token::Panel, gray(0));
  detail::add(&theme, Token::PanelAlt, gray(0));
  detail::add(&theme, Token::Border, gray(255));
  detail::add(&theme, Token::BorderStrong, gray(255));
  detail::add(&theme, Token::Text, gray(255));
  detail::add(&theme, Token::TextSecondary, gray(255));
  detail::add(&theme, Token::TextDisabled, gray(191));
  detail::add(&theme, Token::Accent, gray(255));
  detail::add(&theme, Token::AccentHover, gray(255));
  detail::add(&theme, Token::AccentActive, gray(255));
  detail::add(&theme, Token::Selection, gray(255));
  detail::add(&theme, Token::SelectionText, gray(0));
  detail::add(&theme, Token::Frame, gray(0));
  detail::add(&theme, Token::FrameHover, gray(0));
  detail::add(&theme, Token::FrameActive, gray(0));
  detail::add(&theme, Token::TitleBar, gray(0));
  detail::add(&theme, Token::TitleBarActive, gray(0));
  detail::add(&theme, Token::MenuBar, gray(0));
  detail::add(&theme, Token::Button, gray(0));
  detail::add(&theme, Token::ButtonHover, gray(0));
  detail::add(&theme, Token::ButtonActive, gray(0));
  detail::add(&theme, Token::Header, gray(0));
  detail::add(&theme, Token::HeaderHover, gray(0));
  detail::add(&theme, Token::HeaderActive, gray(0));
  detail::add(&theme, Token::ScrollbarBg, gray(0));
  detail::add(&theme, Token::ScrollbarGrab, gray(255));
  detail::add(&theme, Token::CheckMark, gray(255));
  detail::add(&theme, Token::SliderGrab, gray(255));
  detail::add(&theme, Token::SliderGrabActive, gray(255));
  detail::add(&theme, Token::Tab, gray(0));
  detail::add(&theme, Token::TabSelected, gray(0));
  detail::add(&theme, Token::Warning, rgb(255, 255, 0));
  detail::add(&theme, Token::Error, rgb(255, 128, 128));
  detail::add(&theme, Token::Link, gray(255));
  detail::add(&theme, Token::PlotLines, gray(255));
  detail::add(&theme, Token::TableHeader, gray(0));
  detail::add(&theme, Token::TableRow, gray(0));
  detail::add(&theme, Token::TableRowAlt, gray(0));
  detail::add(&theme, Token::DragDropTarget, gray(255));
  detail::add(&theme, Token::NavCursor, gray(255));
  detail::add(&theme, Token::TextSelectedBg, gray(255));
  theme.metrics.border_width = 2.0f;
  theme.metrics.window_rounding = 0.0f;
  theme.metrics.frame_rounding = 0.0f;
  theme.metrics.tab_rounding = 0.0f;
  theme.metrics.grab_rounding = 0.0f;
  theme.metrics.scrollbar_size = 16.0f;
  return theme;
}

inline std::vector<Theme> shipped_themes() {
  std::vector<Theme> themes;
  themes.push_back(dark_theme());
  themes.push_back(light_theme());
  themes.push_back(high_contrast_theme());
  return themes;
}

inline std::string theme_by_id(ThemeId id, Theme* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "theme_by_id");
  switch (id) {
    case ThemeId::Dark: *out = dark_theme(); return "";
    case ThemeId::Light: *out = light_theme(); return "";
    case ThemeId::HighContrast:
      *out = high_contrast_theme();
      return "";
  }
  return detail::err(
      "ThemeIdRefused",
      "value=" + std::to_string(static_cast<int>(id)));
}

inline std::string parse_theme_id(const std::string& name,
                                  ThemeId* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_theme_id");
  const ThemeId ids[] = {ThemeId::Dark, ThemeId::Light,
                         ThemeId::HighContrast};
  for (ThemeId id : ids)
    if (name == theme_id_name(id)) {
      *out = id;
      return "";
    }
  return detail::err("ThemeNameRefused",
                     "name=" + name +
                         " supported=dark,light,high_contrast");
}

// ---- Validation ----------------------------------
// Contrast gates (WCAG ratios). Text is held to
// AAA (7.0) on background and panel; secondary
// text, accent, selection text, warning and error
// to AA (4.5); disabled text to the large-text /
// UI floor (3.0); borders only need to be visible
// (border 1.2, border_strong 2.0) because they are
// decoration next to a strong border or a surface
// step, except high contrast where both are 21.
struct ContrastGate {
  Token foreground;
  Token background;
  double minimum;
};
inline constexpr ContrastGate kContrastGates[] = {
    {Token::Text, Token::Background, 7.0},
    {Token::Text, Token::Panel, 7.0},
    {Token::Text, Token::Button, 4.5},
    {Token::Text, Token::Header, 4.5},
    {Token::TextSecondary, Token::Background, 4.5},
    {Token::TextSecondary, Token::Panel, 4.5},
    {Token::TextDisabled, Token::Background, 3.0},
    {Token::Accent, Token::Background, 4.5},
    {Token::SelectionText, Token::Selection, 4.5},
    {Token::Warning, Token::Background, 4.5},
    {Token::Error, Token::Background, 4.5},
    {Token::Link, Token::Background, 4.5},
    {Token::Border, Token::Background, 1.2},
    {Token::BorderStrong, Token::Background, 2.0},
};

inline std::string validate_metrics(const Metrics& metrics) {
  const auto range = [](const char* name, float value,
                        float low, float high) -> std::string {
    if (!std::isfinite(value) || value < low || value > high)
      return detail::err(
          "MetricOutOfRangeRefused",
          std::string("metric=") + name +
              " value=" + std::to_string(value));
    return "";
  };
  std::string error = range("border_width",
                            metrics.border_width, 0.0f, 4.0f);
  if (!error.empty()) return error;
  error = range("window_rounding", metrics.window_rounding,
                0.0f, 16.0f);
  if (!error.empty()) return error;
  error = range("frame_rounding", metrics.frame_rounding,
                0.0f, 16.0f);
  if (!error.empty()) return error;
  error = range("tab_rounding", metrics.tab_rounding, 0.0f,
                16.0f);
  if (!error.empty()) return error;
  error = range("grab_rounding", metrics.grab_rounding, 0.0f,
                16.0f);
  if (!error.empty()) return error;
  return range("scrollbar_size", metrics.scrollbar_size, 8.0f,
               32.0f);
}

inline std::string validate_theme(const Theme& theme) {
  if (theme.window_open)
    return detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
  if (!theme_id_valid(theme.id))
    return detail::err(
        "ThemeIdRefused",
        "value=" + std::to_string(static_cast<int>(theme.id)));
  if (theme.name != theme_id_name(theme.id))
    return detail::err("ThemeNameMismatchRefused",
                       "name=" + theme.name + " id=" +
                           theme_id_name(theme.id));
  if (theme.tokens.size() != kTokenCount)
    return detail::err(
        "TokenCountRefused",
        "theme=" + theme.name + " tokens=" +
            std::to_string(theme.tokens.size()) +
            " expected=" + std::to_string(kTokenCount));
  for (const TokenValue& value : theme.tokens) {
    const std::size_t index =
        static_cast<std::size_t>(value.token);
    if (index >= kTokenCount)
      return detail::err(
          "UnknownTokenRefused",
          "theme=" + theme.name + " token_value=" +
              std::to_string(static_cast<int>(value.token)));
    if (value.color.a != 255)
      return detail::err(
          "NonOpaqueTokenRefused",
          "theme=" + theme.name +
              " token=" + token_name(value.token) +
              " alpha=" + std::to_string(value.color.a));
    if (!token_may_be_chromatic(value.token) &&
        !value.color.is_gray())
      return detail::err(
          "ChromaticTokenRefused",
          "theme=" + theme.name +
              " token=" + token_name(value.token) +
              " only=warning,error");
  }
  for (std::size_t i = 0; i < theme.tokens.size(); ++i)
    for (std::size_t j = i + 1; j < theme.tokens.size(); ++j)
      if (theme.tokens[i].token == theme.tokens[j].token)
        return detail::err(
            "DuplicateTokenRefused",
            "theme=" + theme.name +
                " token=" + token_name(theme.tokens[i].token));
  for (std::size_t i = 0; i < kTokenCount; ++i) {
    const Token token = static_cast<Token>(i);
    if (theme.find(token) == nullptr)
      return detail::err("MissingTokenRefused",
                         "theme=" + theme.name +
                             " token=" + token_name(token));
  }
  std::string error = validate_metrics(theme.metrics);
  if (!error.empty()) return error;
  for (const ContrastGate& gate : kContrastGates) {
    const Color fg = theme.color_or(gate.foreground, gray(0));
    const Color bg = theme.color_or(gate.background, gray(0));
    const double ratio = contrast_ratio(fg, bg);
    if (ratio < gate.minimum)
      return detail::err(
          "ContrastGateRefused",
          "theme=" + theme.name + " fg=" +
              token_name(gate.foreground) +
              " bg=" + token_name(gate.background) +
              " ratio=" + detail::ratio_text(ratio) +
              " minimum=" + detail::ratio_text(gate.minimum));
  }
  return "";
}

struct ContrastReport {
  std::string error;
  std::string theme_name;
  double text_on_background = 0.0;
  double text_on_panel = 0.0;
  double secondary_on_background = 0.0;
  double disabled_on_background = 0.0;
  double accent_on_background = 0.0;
  double selection_text_on_selection = 0.0;
  double warning_on_background = 0.0;
  double error_on_background = 0.0;
  double border_on_background = 0.0;
  double border_strong_on_background = 0.0;
  bool ok() const { return error.empty(); }
};

inline ContrastReport contrast_report(const Theme& theme) {
  ContrastReport report;
  report.theme_name = theme.name;
  report.error = validate_theme(theme);
  if (!report.error.empty()) return report;
  const auto ratio = [&theme](Token fg, Token bg) {
    return contrast_ratio(theme.color_or(fg, gray(0)),
                          theme.color_or(bg, gray(0)));
  };
  report.text_on_background =
      ratio(Token::Text, Token::Background);
  report.text_on_panel = ratio(Token::Text, Token::Panel);
  report.secondary_on_background =
      ratio(Token::TextSecondary, Token::Background);
  report.disabled_on_background =
      ratio(Token::TextDisabled, Token::Background);
  report.accent_on_background =
      ratio(Token::Accent, Token::Background);
  report.selection_text_on_selection =
      ratio(Token::SelectionText, Token::Selection);
  report.warning_on_background =
      ratio(Token::Warning, Token::Background);
  report.error_on_background =
      ratio(Token::Error, Token::Background);
  report.border_on_background =
      ratio(Token::Border, Token::Background);
  report.border_strong_on_background =
      ratio(Token::BorderStrong, Token::Background);
  return report;
}

inline std::string describe_contrast(
    const ContrastReport& report) {
  if (!report.ok())
    return "Theme108Contrast error=" + report.error;
  return "Theme108Contrast theme=" + report.theme_name +
         " text/bg=" +
         detail::ratio_text(report.text_on_background) +
         " text/panel=" +
         detail::ratio_text(report.text_on_panel) +
         " secondary/bg=" +
         detail::ratio_text(report.secondary_on_background) +
         " disabled/bg=" +
         detail::ratio_text(report.disabled_on_background) +
         " accent/bg=" +
         detail::ratio_text(report.accent_on_background) +
         " selection_text/selection=" +
         detail::ratio_text(
             report.selection_text_on_selection) +
         " warning/bg=" +
         detail::ratio_text(report.warning_on_background) +
         " error/bg=" +
         detail::ratio_text(report.error_on_background) +
         " border/bg=" +
         detail::ratio_text(report.border_on_background) +
         " border_strong/bg=" +
         detail::ratio_text(
             report.border_strong_on_background);
}

// ---- Theme switch state --------------------------
struct ThemeState {
  ThemeId current = ThemeId::Dark;
  std::uint64_t switch_count = 0;
  bool window_open = false;  // report only
  bool operator==(const ThemeState& other) const {
    return current == other.current &&
           switch_count == other.switch_count &&
           window_open == other.window_open;
  }
};

// Switching to the already-current theme is a
// no-op and does not inflate the counter; an
// out-of-range id is refused by name and leaves
// the state untouched.
inline std::string set_theme(ThemeState* state, ThemeId id) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_theme");
  if (!theme_id_valid(id))
    return detail::err(
        "ThemeIdRefused",
        "value=" + std::to_string(static_cast<int>(id)));
  if (state->window_open)
    return detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
  if (state->current == id) return "";
  state->current = id;
  ++state->switch_count;
  return "";
}

inline std::string current_theme(const ThemeState& state,
                                 Theme* out) {
  return theme_by_id(state.current, out);
}

// ---- Serialization -------------------------------
// Deterministic line format, strict parser,
// transactional target. Colors are #RRGGBBAA,
// metrics are fixed two-decimal values.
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
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline std::string hex_color(Color color) {
  const char* hex = "0123456789ABCDEF";
  const std::uint8_t channels[] = {color.r, color.g, color.b,
                                   color.a};
  std::string out = "#";
  for (std::uint8_t channel : channels) {
    out += hex[channel >> 4];
    out += hex[channel & 0x0f];
  }
  return out;
}
inline bool parse_hex_color(const std::string& text,
                            Color* out) {
  if (text.size() != 9 || text[0] != '#') return false;
  const auto digit = [](char c) -> int {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
  };
  std::uint8_t channels[4] = {0, 0, 0, 0};
  for (int i = 0; i < 4; ++i) {
    const int hi = digit(text[1 + i * 2]);
    const int lo = digit(text[2 + i * 2]);
    if (hi < 0 || lo < 0) return false;
    channels[i] =
        static_cast<std::uint8_t>(hi * 16 + lo);
  }
  *out = Color{channels[0], channels[1], channels[2],
               channels[3]};
  return true;
}
inline std::string fixed2(float value) {
  const long scaled = std::lround(
      static_cast<double>(value) * 100.0);
  std::string out = std::to_string(scaled / 100) + ".";
  const long frac = scaled % 100;
  if (frac < 10) out += "0";
  out += std::to_string(frac);
  return out;
}
inline bool parse_fixed2(const std::string& text,
                         float* out) {
  const std::size_t dot = text.find('.');
  if (dot == std::string::npos) return false;
  std::uint64_t whole = 0;
  std::uint64_t frac = 0;
  if (!parse_u64(text.substr(0, dot), &whole)) return false;
  const std::string frac_text = text.substr(dot + 1);
  if (frac_text.size() != 2 ||
      !parse_u64(frac_text, &frac))
    return false;
  *out = static_cast<float>(whole) +
         static_cast<float>(frac) / 100.0f;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_theme(const Theme& theme) {
  SerializeResult result;
  result.error = validate_theme(theme);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "theme108-theme v1\n";
  out += "name=" + theme.name + "\n";
  out += "window_open=false\n";
  out += "metrics border_width=" +
         detail::fixed2(theme.metrics.border_width) +
         " window_rounding=" +
         detail::fixed2(theme.metrics.window_rounding) +
         " frame_rounding=" +
         detail::fixed2(theme.metrics.frame_rounding) +
         " tab_rounding=" +
         detail::fixed2(theme.metrics.tab_rounding) +
         " grab_rounding=" +
         detail::fixed2(theme.metrics.grab_rounding) +
         " scrollbar_size=" +
         detail::fixed2(theme.metrics.scrollbar_size) + "\n";
  out += "count=" + std::to_string(theme.tokens.size()) + "\n";
  for (const TokenValue& value : theme.tokens) {
    out += "token name=";
    out += token_name(value.token);
    out += " color=" + detail::hex_color(value.color);
    out += "\n";
  }
  return result;
}

inline std::string deserialize_theme(const std::string& text,
                                     Theme* theme) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return detail::err("ThemeDeserializeInvalid",
                       "line=" + std::to_string(cursor + 1) +
                           " reason=" + reason);
  };
  if (theme == nullptr) return fail("null_target");
  if (lines.size() < 5 || lines[0] != "theme108-theme v1")
    return fail("header");
  Theme candidate;
  cursor = 1;
  std::string raw;
  if (!detail::field_value(detail::split_fields(lines[1]), 0,
                           "name", &raw))
    return fail("name");
  const std::string id_error =
      parse_theme_id(raw, &candidate.id);
  if (!id_error.empty())
    return fail("theme_name") + ":" + id_error;
  candidate.name = raw;
  cursor = 2;
  if (lines[2] != "window_open=false")
    return fail("window_open");
  cursor = 3;
  {
    const std::vector<std::string> fields =
        detail::split_fields(lines[3]);
    if (fields.size() != 7 || fields[0] != "metrics")
      return fail("metrics_fields");
    std::string v;
    const auto metric = [&fields, &v](std::size_t index,
                                      const char* key,
                                      float* target) {
      return detail::field_value(fields, index, key, &v) &&
             detail::parse_fixed2(v, target);
    };
    if (!metric(1, "border_width",
                &candidate.metrics.border_width) ||
        !metric(2, "window_rounding",
                &candidate.metrics.window_rounding) ||
        !metric(3, "frame_rounding",
                &candidate.metrics.frame_rounding) ||
        !metric(4, "tab_rounding",
                &candidate.metrics.tab_rounding) ||
        !metric(5, "grab_rounding",
                &candidate.metrics.grab_rounding) ||
        !metric(6, "scrollbar_size",
                &candidate.metrics.scrollbar_size))
      return fail("metrics_values");
  }
  cursor = 4;
  std::uint64_t count = 0;
  if (!detail::field_value(detail::split_fields(lines[4]), 0,
                           "count", &raw) ||
      !detail::parse_u64(raw, &count) || count < 1 ||
      count > kTokenCount)
    return fail("count");
  if (lines.size() != 5 + static_cast<std::size_t>(count))
    return fail(lines.size() >
                        5 + static_cast<std::size_t>(count)
                    ? "trailing_lines"
                    : "truncated");
  for (std::uint64_t i = 0; i < count; ++i) {
    cursor = 5 + static_cast<std::size_t>(i);
    const std::vector<std::string> fields =
        detail::split_fields(lines[cursor]);
    if (fields.size() != 3 || fields[0] != "token")
      return fail("token_fields");
    std::string name;
    std::string hex;
    if (!detail::field_value(fields, 1, "name", &name) ||
        !detail::field_value(fields, 2, "color", &hex))
      return fail("token_values");
    TokenValue value;
    if (!token_from_name(name, &value.token))
      return detail::err("UnknownTokenRefused",
                         "line=" +
                             std::to_string(cursor + 1) +
                             " token=" + name);
    if (!detail::parse_hex_color(hex, &value.color))
      return detail::err("IllegalColorRefused",
                         "line=" +
                             std::to_string(cursor + 1) +
                             " token=" + name +
                             " color=" + hex);
    candidate.tokens.push_back(value);
  }
  const std::string error = validate_theme(candidate);
  if (!error.empty()) return fail("validation") + ":" + error;
  *theme = std::move(candidate);
  return "";
}

inline SerializeResult serialize_state(const ThemeState& state) {
  SerializeResult result;
  if (state.window_open) {
    result.error = detail::err(
        "WindowOpenRefused",
        "window_open=true real_window=NOT_VERIFIED");
    return result;
  }
  if (!theme_id_valid(state.current)) {
    result.error = detail::err(
        "ThemeIdRefused",
        "value=" +
            std::to_string(static_cast<int>(state.current)));
    return result;
  }
  result.text = "theme108-state v1\n";
  result.text +=
      std::string("theme=") + theme_id_name(state.current) +
      "\n";
  result.text +=
      "switches=" + std::to_string(state.switch_count) + "\n";
  result.text += "window_open=false\n";
  return result;
}

inline std::string deserialize_state(const std::string& text,
                                     ThemeState* state) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  const auto fail = [](std::size_t line, const char* reason) {
    return detail::err("StateDeserializeInvalid",
                       "line=" + std::to_string(line + 1) +
                           " reason=" + reason);
  };
  if (state == nullptr) return fail(0, "null_target");
  if (lines.size() != 4) return fail(0, "line_count");
  if (lines[0] != "theme108-state v1") return fail(0, "header");
  std::string raw;
  if (!detail::field_value(detail::split_fields(lines[1]), 0,
                           "theme", &raw))
    return fail(1, "theme");
  ThemeState candidate;
  const std::string id_error =
      parse_theme_id(raw, &candidate.current);
  if (!id_error.empty())
    return fail(1, "theme_name") + ":" + id_error;
  if (!detail::field_value(detail::split_fields(lines[2]), 0,
                           "switches", &raw) ||
      !detail::parse_u64(raw, &candidate.switch_count))
    return fail(2, "switches");
  if (lines[3] != "window_open=false")
    return fail(3, "window_open");
  *state = candidate;
  return "";
}

// ---- ImGui style mapping -------------------------
// One entry per ImGuiCol slot. alpha < 1 only
// where ImGui expects translucency (shadow, dim
// overlays, docking preview, text selection,
// resize grip, dimmed tabs).
struct SlotMapping {
  ImGuiCol slot;
  Token token;
  float alpha;
};

inline constexpr SlotMapping kSlotMappings[] = {
    {ImGuiCol_Text, Token::Text, 1.0f},
    {ImGuiCol_TextDisabled, Token::TextDisabled, 1.0f},
    {ImGuiCol_WindowBg, Token::Background, 1.0f},
    {ImGuiCol_ChildBg, Token::Panel, 1.0f},
    {ImGuiCol_PopupBg, Token::PanelAlt, 1.0f},
    {ImGuiCol_Border, Token::Border, 1.0f},
    {ImGuiCol_BorderShadow, Token::BorderStrong, 0.30f},
    {ImGuiCol_FrameBg, Token::Frame, 1.0f},
    {ImGuiCol_FrameBgHovered, Token::FrameHover, 1.0f},
    {ImGuiCol_FrameBgActive, Token::FrameActive, 1.0f},
    {ImGuiCol_TitleBg, Token::TitleBar, 1.0f},
    {ImGuiCol_TitleBgActive, Token::TitleBarActive, 1.0f},
    {ImGuiCol_TitleBgCollapsed, Token::TitleBar, 1.0f},
    {ImGuiCol_MenuBarBg, Token::MenuBar, 1.0f},
    {ImGuiCol_ScrollbarBg, Token::ScrollbarBg, 1.0f},
    {ImGuiCol_ScrollbarGrab, Token::ScrollbarGrab, 1.0f},
    {ImGuiCol_ScrollbarGrabHovered, Token::BorderStrong, 1.0f},
    {ImGuiCol_ScrollbarGrabActive, Token::Accent, 1.0f},
    {ImGuiCol_CheckMark, Token::CheckMark, 1.0f},
    {ImGuiCol_SliderGrab, Token::SliderGrab, 1.0f},
    {ImGuiCol_SliderGrabActive, Token::SliderGrabActive, 1.0f},
    {ImGuiCol_Button, Token::Button, 1.0f},
    {ImGuiCol_ButtonHovered, Token::ButtonHover, 1.0f},
    {ImGuiCol_ButtonActive, Token::ButtonActive, 1.0f},
    {ImGuiCol_Header, Token::Header, 1.0f},
    {ImGuiCol_HeaderHovered, Token::HeaderHover, 1.0f},
    {ImGuiCol_HeaderActive, Token::HeaderActive, 1.0f},
    {ImGuiCol_Separator, Token::Border, 1.0f},
    {ImGuiCol_SeparatorHovered, Token::BorderStrong, 1.0f},
    {ImGuiCol_SeparatorActive, Token::AccentActive, 1.0f},
    {ImGuiCol_ResizeGrip, Token::BorderStrong, 0.50f},
    {ImGuiCol_ResizeGripHovered, Token::BorderStrong, 0.80f},
    {ImGuiCol_ResizeGripActive, Token::AccentActive, 1.0f},
    {ImGuiCol_TabHovered, Token::HeaderHover, 1.0f},
    {ImGuiCol_Tab, Token::Tab, 1.0f},
    {ImGuiCol_TabSelected, Token::TabSelected, 1.0f},
    {ImGuiCol_TabSelectedOverline, Token::Accent, 1.0f},
    {ImGuiCol_TabDimmed, Token::Tab, 0.80f},
    {ImGuiCol_TabDimmedSelected, Token::TabSelected, 0.90f},
    {ImGuiCol_TabDimmedSelectedOverline, Token::BorderStrong,
     1.0f},
    {ImGuiCol_DockingPreview, Token::Selection, 0.50f},
    {ImGuiCol_DockingEmptyBg, Token::Background, 1.0f},
    {ImGuiCol_PlotLines, Token::PlotLines, 1.0f},
    {ImGuiCol_PlotLinesHovered, Token::AccentHover, 1.0f},
    {ImGuiCol_PlotHistogram, Token::PlotLines, 1.0f},
    {ImGuiCol_PlotHistogramHovered, Token::AccentHover, 1.0f},
    {ImGuiCol_TableHeaderBg, Token::TableHeader, 1.0f},
    {ImGuiCol_TableBorderStrong, Token::BorderStrong, 1.0f},
    {ImGuiCol_TableBorderLight, Token::Border, 1.0f},
    {ImGuiCol_TableRowBg, Token::TableRow, 1.0f},
    {ImGuiCol_TableRowBgAlt, Token::TableRowAlt, 1.0f},
    {ImGuiCol_TextLink, Token::Link, 1.0f},
    {ImGuiCol_TextSelectedBg, Token::TextSelectedBg, 0.40f},
    {ImGuiCol_DragDropTarget, Token::DragDropTarget, 1.0f},
    {ImGuiCol_NavCursor, Token::NavCursor, 1.0f},
    {ImGuiCol_NavWindowingHighlight, Token::AccentHover, 0.80f},
    {ImGuiCol_NavWindowingDimBg, Token::Background, 0.35f},
    {ImGuiCol_ModalWindowDimBg, Token::BorderStrong, 0.55f},
};

inline constexpr std::size_t kSlotMappingCount =
    sizeof(kSlotMappings) / sizeof(kSlotMappings[0]);

// Tokens with no dedicated ImGuiCol slot: callers
// push them as ImGuiCol_Text explicitly.
inline constexpr Token kTokensWithoutSlot[] = {
    Token::TextSecondary, Token::SelectionText,
    Token::Warning, Token::Error};

inline std::string validate_mapping() {
  // if constexpr: both sides are compile-time constants
  // (MSVC C4127 under /WX otherwise).
  if constexpr (kSlotMappingCount !=
      static_cast<std::size_t>(ImGuiCol_COUNT))
    return detail::err(
        "SlotMappingCountRefused",
        "mappings=" + std::to_string(kSlotMappingCount) +
            " imgui_col_count=" +
            std::to_string(ImGuiCol_COUNT));
  for (const SlotMapping& mapping : kSlotMappings) {
    if (mapping.slot < 0 || mapping.slot >= ImGuiCol_COUNT)
      return detail::err(
          "SlotOutOfRangeRefused",
          "slot=" + std::to_string(mapping.slot));
    if (static_cast<std::size_t>(mapping.token) >= kTokenCount)
      return detail::err(
          "SlotTokenUnknownRefused",
          "slot=" + std::to_string(mapping.slot));
    if (!std::isfinite(mapping.alpha) || mapping.alpha <= 0.0f ||
        mapping.alpha > 1.0f)
      return detail::err(
          "SlotAlphaRefused",
          "slot=" + std::to_string(mapping.slot));
  }
  for (int slot = 0; slot < ImGuiCol_COUNT; ++slot) {
    int seen = 0;
    for (const SlotMapping& mapping : kSlotMappings)
      if (mapping.slot == slot) ++seen;
    if (seen != 1)
      return detail::err(
          "SlotCoverageRefused",
          "slot=" + std::to_string(slot) +
              " seen=" + std::to_string(seen));
  }
  return "";
}

// Expected style color for one slot under a theme
// (token color with the mapping alpha override).
inline std::string expected_slot_color(const Theme& theme,
                                       ImGuiCol slot,
                                       ImVec4* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "expected_slot_color");
  for (const SlotMapping& mapping : kSlotMappings) {
    if (mapping.slot != slot) continue;
    const Color* color = theme.find(mapping.token);
    if (color == nullptr)
      return detail::err("MissingTokenRefused",
                         "theme=" + theme.name + " token=" +
                             token_name(mapping.token));
    *out = to_imvec4(*color, mapping.alpha);
    return "";
  }
  return detail::err("SlotUnmappedRefused",
                     "slot=" + std::to_string(slot));
}

// Write a theme into an ImGuiStyle. Validates the
// theme and the mapping first, so a refused apply
// leaves the style untouched.
inline std::string apply_theme_to_style(const Theme& theme,
                                        ImGuiStyle* style) {
  if (style == nullptr)
    return detail::err("NullTarget", "apply_theme_to_style");
  std::string error = validate_theme(theme);
  if (!error.empty()) return error;
  error = validate_mapping();
  if (!error.empty()) return error;
  for (const SlotMapping& mapping : kSlotMappings) {
    const Color color =
        theme.color_or(mapping.token, gray(0));
    style->Colors[mapping.slot] =
        to_imvec4(color, mapping.alpha);
  }
  style->WindowBorderSize = theme.metrics.border_width;
  style->ChildBorderSize = theme.metrics.border_width;
  style->PopupBorderSize = theme.metrics.border_width;
  style->FrameBorderSize = theme.metrics.border_width;
  style->TabBorderSize = theme.metrics.border_width;
  style->WindowRounding = theme.metrics.window_rounding;
  style->ChildRounding = theme.metrics.window_rounding;
  style->PopupRounding = theme.metrics.window_rounding;
  style->FrameRounding = theme.metrics.frame_rounding;
  style->TabRounding = theme.metrics.tab_rounding;
  style->GrabRounding = theme.metrics.grab_rounding;
  style->ScrollbarRounding = theme.metrics.grab_rounding;
  style->ScrollbarSize = theme.metrics.scrollbar_size;
  return "";
}

// Apply to the current context's style. Refused
// by name when no ImGui context exists. (The
// 109th cut wiring applies through
// theme109::apply_theme_scaled so DPI scaling is
// part of the same reset.)
inline std::string apply_theme_current(const Theme& theme) {
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "apply_theme_current theme=" +
                           theme.name);
  return apply_theme_to_style(theme, &ImGui::GetStyle());
}

// ---- Headless frame evidence ---------------------
struct ThemeFrame {
  std::string error;
  std::string theme_name;
  int width = 0;
  int height = 0;
  int draw_cmds = 0;
  int total_vtx = 0;
  int total_idx = 0;
  // Live style colors after applying the theme,
  // snapshotted before the context is destroyed.
  std::array<ImVec4, ImGuiCol_COUNT> style_colors{};
  float window_border_size = 0.0f;
  float window_rounding = 0.0f;
  float scrollbar_size = 0.0f;
  // Sorted unique vertex colors in the draw data.
  std::vector<std::uint32_t> vertex_colors;
  bool ok() const { return error.empty() && total_vtx > 0; }
  bool has_vertex_color(std::uint32_t packed) const {
    return std::binary_search(vertex_colors.begin(),
                              vertex_colors.end(), packed);
  }
};

// One real ImGui frame with no display: default
// font atlas (dummy TexID, no GPU upload), theme
// applied to the live style, a window with text,
// disabled text, a button, a checked checkbox, a
// slider, a selected selectable (selection_text
// pushed as ImGuiCol_Text, the documented caller
// duty) and a progress bar. Draw data is read
// back from ImGui::GetDrawData; nothing is
// presented anywhere. Real window / real click /
// GPU upload NOT_VERIFIED.
inline ThemeFrame render_theme_frame(const Theme& theme,
                                     int width, int height) {
  ThemeFrame out;
  out.theme_name = theme.name;
  out.width = width;
  out.height = height;
  std::string error = validate_theme(theme);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  if (width < 320 || width > 4096 || height < 240 ||
      height > 4096) {
    out.error = detail::err(
        "FrameSizeRefused",
        "width=" + std::to_string(width) +
            " height=" + std::to_string(height));
    return out;
  }
  if (ImGui::GetCurrentContext() != nullptr) {
    out.error = detail::err(
        "ContextAlreadyActiveRefused",
        "render_theme_frame owns its context");
    return out;
  }
  ImGuiContext* context = ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(static_cast<float>(width),
                          static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.Fonts->AddFontDefault();
  unsigned char* pixels = nullptr;
  int tex_width = 0;
  int tex_height = 0;
  io.Fonts->GetTexDataAsAlpha8(&pixels, &tex_width,
                               &tex_height);
  if (pixels == nullptr || tex_width <= 0 || tex_height <= 0) {
    out.error =
        detail::err("FontAtlasRefused", "default font atlas");
    ImGui::DestroyContext(context);
    return out;
  }
  io.Fonts->SetTexID(static_cast<ImTextureID>(0x108));
  error = apply_theme_current(theme);
  if (!error.empty()) {
    out.error = error;
    ImGui::DestroyContext(context);
    return out;
  }
  const ImGuiStyle& style = ImGui::GetStyle();
  for (int slot = 0; slot < ImGuiCol_COUNT; ++slot)
    out.style_colors[static_cast<std::size_t>(slot)] =
        style.Colors[slot];
  out.window_border_size = style.WindowBorderSize;
  out.window_rounding = style.WindowRounding;
  out.scrollbar_size = style.ScrollbarSize;

  bool checked = true;
  float slider = 0.5f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  ImGui::Begin("Theme108", nullptr,
               ImGuiWindowFlags_MenuBar);
  if (ImGui::BeginMenuBar()) {
    ImGui::TextUnformatted("File");
    ImGui::TextUnformatted("Edit");
    ImGui::EndMenuBar();
  }
  ImGui::TextUnformatted("Shuttleforge editor theme");
  ImGui::TextColored(
      to_imvec4(theme.color_or(Token::TextSecondary,
                               gray(0))),
      "secondary copy");
  ImGui::TextDisabled("disabled copy");
  ImGui::Button("Apply theme");
  ImGui::Checkbox("Checked option", &checked);
  ImGui::SliderFloat("Amount", &slider, 0.0f, 1.0f);
  const Color selection_text =
      theme.color_or(Token::SelectionText, gray(0));
  ImGui::PushStyleColor(ImGuiCol_Text,
                        to_imvec4(selection_text));
  ImGui::PushStyleColor(
      ImGuiCol_Header,
      to_imvec4(theme.color_or(Token::Selection, gray(0))));
  ImGui::Selectable("Selected row", true);
  ImGui::PopStyleColor(2);
  ImGui::ProgressBar(0.5f, ImVec2(-1.0f, 0.0f), "50%");
  ImGui::Separator();
  ImGui::TextColored(
      to_imvec4(theme.color_or(Token::Warning, gray(0))),
      "warning copy");
  ImGui::TextColored(
      to_imvec4(theme.color_or(Token::Error, gray(0))),
      "error copy");
  ImGui::End();
  ImGui::Render();
  ImDrawData* draw_data = ImGui::GetDrawData();
  if (draw_data == nullptr) {
    out.error = detail::err("DrawDataRefused", "null draw data");
    ImGui::DestroyContext(context);
    return out;
  }
  out.draw_cmds = draw_data->CmdListsCount;
  out.total_vtx = draw_data->TotalVtxCount;
  out.total_idx = draw_data->TotalIdxCount;
  for (int list_index = 0; list_index < draw_data->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw_data->CmdLists[list_index];
    for (const ImDrawVert& vertex : list->VtxBuffer)
      out.vertex_colors.push_back(vertex.col);
  }
  ImGui::DestroyContext(context);
  std::sort(out.vertex_colors.begin(), out.vertex_colors.end());
  out.vertex_colors.erase(
      std::unique(out.vertex_colors.begin(),
                  out.vertex_colors.end()),
      out.vertex_colors.end());
  if (out.draw_cmds <= 0 || out.total_vtx <= 0 ||
      out.total_idx <= 0)
    out.error = detail::err(
        "EmptyDrawDataRefused",
        "theme=" + theme.name +
            " cmds=" + std::to_string(out.draw_cmds) +
            " vtx=" + std::to_string(out.total_vtx));
  return out;
}

inline std::string describe_frame(const ThemeFrame& frame) {
  if (!frame.ok())
    return "Theme108Frame error=" + frame.error;
  return "Theme108Frame theme=" + frame.theme_name +
         " size=" + std::to_string(frame.width) + "x" +
         std::to_string(frame.height) +
         " cmds=" + std::to_string(frame.draw_cmds) +
         " vtx=" + std::to_string(frame.total_vtx) +
         " idx=" + std::to_string(frame.total_idx) +
         " vertex_colors=" +
         std::to_string(frame.vertex_colors.size()) +
         " border=" + detail::fixed2(frame.window_border_size) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " editor_app_wired=" +
         (kEditorAppWired ? "true" : "false");
}

}  // namespace wf::editor::theme108
