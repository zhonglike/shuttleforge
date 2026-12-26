// 108th cut B group: editor theme system.
// Dark / light / high-contrast themes as a named
// RGBA token table (42 tokens, gray scale except
// semantic warning/error), WCAG contrast gates,
// named refusals (unknown / duplicate / missing
// token, non-opaque, chromatic, metric range,
// contrast), strict serialization round-trips,
// full ImGuiCol slot mapping, and headless real
// ImGui frames per theme (live style colors equal
// tokens, draw data non-empty, background / text /
// border / button / check-mark vertex colors
// present, theme switch changes style and vertex
// colors between frames). Real window GUI,
// real clicking and GPU upload NOT_VERIFIED. (The
// 109th cut wired the layer into EditorApp /
// UiContext; see test_editor109.cpp.)
// Own main.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Werror tests/test_editor108.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/editor/editor_theme108.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps) {
  return std::fabs(a - b) <= eps;
}
bool vec4_eq(const ImVec4& a, const ImVec4& b) {
  return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

namespace th = wf::editor::theme108;

th::Theme mutated(th::Theme theme, th::Token token,
                  th::Color color) {
  for (th::TokenValue& value : theme.tokens)
    if (value.token == token) value.color = color;
  return theme;
}
}  // namespace

int main() {
  // Honest-limit flags.
  check(!th::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!th::kRealClickVerified, "real click NOT_VERIFIED");
  check(!th::kGpuUploadVerified, "gpu upload NOT_VERIFIED");
  // 109th cut B group wired the layer into
  // EditorApp / UiContext (editor_theme109.h).
  check(th::kEditorAppWired, "editor app wired in 109");
  check(!th::kA3Authorized, "A3 not authorised");
  check(!th::kBeyondUeClaimed, "no beyond-UE claim");
  check(std::string(IMGUI_VERSION) == "1.91.9b",
        "vendored imgui 1.91.9b");

  // Token table shape.
  check(th::kTokenCount == 42, "42 tokens");
  for (std::size_t i = 0; i < th::kTokenCount; ++i) {
    const th::Token token = static_cast<th::Token>(i);
    th::Token parsed = th::Token::Background;
    check(th::token_from_name(th::token_name(token), &parsed) &&
              parsed == token,
          "token name round-trips");
  }
  check(!th::token_from_name("bogus_token", nullptr),
        "unknown token name rejected");
  check(!th::token_from_name("", nullptr),
        "empty token name rejected");
  check(th::token_may_be_chromatic(th::Token::Warning) &&
            th::token_may_be_chromatic(th::Token::Error) &&
            !th::token_may_be_chromatic(th::Token::Accent) &&
            !th::token_may_be_chromatic(th::Token::Text),
        "only warning/error may be chromatic");

  // WCAG formula against known values.
  check(near(th::relative_luminance(th::gray(255)), 1.0, 1e-9),
        "white luminance 1");
  check(near(th::relative_luminance(th::gray(0)), 0.0, 1e-12),
        "black luminance 0");
  check(near(th::contrast_ratio(th::gray(0), th::gray(255)),
             21.0, 1e-9),
        "black/white contrast 21");
  check(near(th::contrast_ratio(th::gray(128), th::gray(128)),
             1.0, 1e-12),
        "same color contrast 1");
  // #767676 on white is the textbook 4.54 AA gray;
  // #777777 is 4.48, just under AA.
  check(near(th::contrast_ratio(th::gray(118), th::gray(255)),
             4.54, 0.01),
        "#767676 on white ~4.54");
  check(near(th::contrast_ratio(th::gray(119), th::gray(255)),
             4.48, 0.01),
        "#777777 on white ~4.48");
  check(near(th::contrast_ratio(th::gray(10), th::gray(242)),
             th::contrast_ratio(th::gray(242), th::gray(10)),
             1e-12),
        "contrast ratio symmetric");

  // Shipped themes validate and meet the gates.
  const std::vector<th::Theme> themes = th::shipped_themes();
  check(themes.size() == 3, "three shipped themes");
  const char* want_names[] = {"dark", "light", "high_contrast"};
  for (std::size_t i = 0; i < themes.size(); ++i) {
    const th::Theme& theme = themes[i];
    check(theme.name == want_names[i], "theme name order");
    check(theme.tokens.size() == th::kTokenCount,
          "theme has every token");
    const std::string error = th::validate_theme(theme);
    if (!error.empty())
      std::printf("theme %s error=%s\n", theme.name.c_str(),
                  error.c_str());
    check(error.empty(), "shipped theme validates");
    const th::ContrastReport report =
        th::contrast_report(theme);
    check(report.ok(), "contrast report ok");
    std::printf("%s\n", th::describe_contrast(report).c_str());
    check(report.text_on_background >= 7.0,
          "text/bg AAA gate");
    check(report.text_on_panel >= 7.0, "text/panel AAA gate");
    check(report.secondary_on_background >= 4.5,
          "secondary/bg AA gate");
    check(report.disabled_on_background >= 3.0,
          "disabled/bg floor");
    check(report.accent_on_background >= 4.5,
          "accent/bg AA gate");
    check(report.selection_text_on_selection >= 4.5,
          "selection text AA gate");
    check(report.warning_on_background >= 4.5,
          "warning/bg AA gate");
    check(report.error_on_background >= 4.5,
          "error/bg AA gate");
    check(report.border_strong_on_background >= 2.0,
          "strong border visible");
    // Gray scale discipline: only warning/error chromatic.
    for (const th::TokenValue& value : theme.tokens) {
      if (th::token_may_be_chromatic(value.token)) {
        check(!value.color.is_gray(),
              "semantic token is chromatic");
      } else {
        check(value.color.is_gray(),
              "non-semantic token is gray scale");
      }
      check(value.color.a == 255, "token opaque");
    }
  }
  // Aesthetic anchors per theme.
  const th::Theme dark = th::dark_theme();
  const th::Theme light = th::light_theme();
  const th::Theme hc = th::high_contrast_theme();
  check(dark.color_or(th::Token::Background, th::gray(255))
                .r <= 16,
        "dark background near black");
  check(dark.color_or(th::Token::Text, th::gray(0)).r >= 240,
        "dark text near white");
  check(light.color_or(th::Token::Background, th::gray(0)) ==
            th::gray(255),
        "light background white");
  check(light.color_or(th::Token::Text, th::gray(255)).r <= 16,
        "light text near black");
  check(hc.color_or(th::Token::Background, th::gray(255)) ==
            th::gray(0),
        "high contrast background pure black");
  check(hc.color_or(th::Token::Text, th::gray(0)) ==
            th::gray(255),
        "high contrast text pure white");
  check(hc.color_or(th::Token::Border, th::gray(0)) ==
            th::gray(255),
        "high contrast border pure white");
  check(hc.metrics.border_width == 2.0f,
        "high contrast strong 2px border");
  check(hc.metrics.window_rounding == 0.0f,
        "high contrast square corners");
  check(near(th::contrast_report(hc).text_on_background, 21.0,
             1e-9),
        "high contrast text/bg exactly 21");

  // Named refusals: theme shape and values.
  {
    th::Theme bad = dark;
    bad.tokens.pop_back();
    check(contains(th::validate_theme(bad), "TokenCountRefused"),
          "missing token count refused by name");
  }
  {
    th::Theme bad = dark;
    bad.tokens[0].token = bad.tokens[1].token;
    check(contains(th::validate_theme(bad),
                   "DuplicateTokenRefused"),
          "duplicate token refused by name");
  }
  {
    th::Theme bad = dark;
    bad.tokens[0].token = static_cast<th::Token>(999);
    check(contains(th::validate_theme(bad),
                   "UnknownTokenRefused"),
          "unknown token value refused by name");
  }
  {
    const th::Theme bad = mutated(
        dark, th::Token::Text, th::Color{242, 242, 242, 128});
    check(contains(th::validate_theme(bad),
                   "NonOpaqueTokenRefused"),
          "non-opaque token refused by name");
  }
  {
    const th::Theme bad =
        mutated(dark, th::Token::Accent, th::rgb(0, 128, 255));
    check(contains(th::validate_theme(bad),
                   "ChromaticTokenRefused"),
          "chromatic accent refused by name");
  }
  {
    const th::Theme bad =
        mutated(dark, th::Token::Text, th::gray(20));
    const std::string error = th::validate_theme(bad);
    check(contains(error, "ContrastGateRefused") &&
              contains(error, "fg=text"),
          "low contrast text refused by name");
  }
  {
    const th::Theme bad =
        mutated(light, th::Token::Warning, th::rgb(255, 255, 0));
    check(contains(th::validate_theme(bad),
                   "ContrastGateRefused"),
          "yellow warning on white refused by contrast gate");
  }
  {
    th::Theme bad = dark;
    bad.name = "light";
    check(contains(th::validate_theme(bad),
                   "ThemeNameMismatchRefused"),
          "name/id mismatch refused by name");
  }
  {
    th::Theme bad = dark;
    bad.id = static_cast<th::ThemeId>(77);
    check(contains(th::validate_theme(bad), "ThemeIdRefused"),
          "bad theme id refused by name");
  }
  {
    th::Theme bad = dark;
    bad.metrics.border_width = 9.0f;
    check(contains(th::validate_theme(bad),
                   "MetricOutOfRangeRefused"),
          "metric out of range refused by name");
  }
  {
    th::Theme bad = dark;
    bad.window_open = true;
    check(contains(th::validate_theme(bad),
                   "WindowOpenRefused"),
          "window_open claim refused by name");
  }

  // Theme lookup / switch state.
  {
    th::Theme out;
    check(th::theme_by_id(th::ThemeId::Light, &out).empty() &&
              out == light,
          "theme_by_id light");
    check(contains(th::theme_by_id(
                       static_cast<th::ThemeId>(9), &out),
                   "ThemeIdRefused"),
          "theme_by_id bad id refused");
    check(contains(th::theme_by_id(th::ThemeId::Dark, nullptr),
                   "NullTarget"),
          "theme_by_id null refused");
    th::ThemeId id = th::ThemeId::Dark;
    check(th::parse_theme_id("high_contrast", &id).empty() &&
              id == th::ThemeId::HighContrast,
          "parse high_contrast");
    check(contains(th::parse_theme_id("solarized", &id),
                   "ThemeNameRefused"),
          "unknown theme name refused by name");
  }
  {
    th::ThemeState state;
    check(state.current == th::ThemeId::Dark &&
              state.switch_count == 0,
          "default theme dark");
    check(th::set_theme(&state, th::ThemeId::Dark).empty() &&
              state.switch_count == 0,
          "same-theme switch is a no-op");
    check(th::set_theme(&state, th::ThemeId::Light).empty() &&
              state.current == th::ThemeId::Light &&
              state.switch_count == 1,
          "switch to light counted");
    check(th::set_theme(&state, th::ThemeId::HighContrast)
                  .empty() &&
              state.switch_count == 2,
          "switch to high contrast counted");
    const th::ThemeState before = state;
    check(contains(th::set_theme(
                       &state, static_cast<th::ThemeId>(42)),
                   "ThemeIdRefused") &&
              state == before,
          "bad switch refused, state untouched");
    th::Theme current;
    check(th::current_theme(state, &current).empty() &&
              current == hc,
          "current_theme resolves high contrast");
  }

  // Serialization round-trips (theme + state) and
  // strict-parser refusals, transactional target.
  for (const th::Theme& theme : themes) {
    const th::SerializeResult text = th::serialize_theme(theme);
    check(text.ok(), "serialize theme ok");
    th::Theme back;
    check(th::deserialize_theme(text.text, &back).empty(),
          "deserialize theme ok");
    check(back == theme, "theme round-trip exact");
    const th::SerializeResult again =
        th::serialize_theme(back);
    check(again.ok() && again.text == text.text,
          "theme serialization deterministic");
  }
  {
    // A custom-but-valid theme also round-trips.
    th::Theme custom = mutated(dark, th::Token::Panel,
                               th::gray(24));
    custom.metrics.border_width = 1.5f;
    check(th::validate_theme(custom).empty(),
          "custom theme still valid");
    const th::SerializeResult text =
        th::serialize_theme(custom);
    th::Theme back;
    check(text.ok() &&
              th::deserialize_theme(text.text, &back).empty() &&
              back == custom,
          "custom theme round-trip exact");
  }
  {
    const std::string good =
        th::serialize_theme(dark).text;
    th::Theme target = light;
    std::string bad = good;
    const std::size_t at = bad.find("name=background");
    check(at != std::string::npos, "serialized token present");
    bad.replace(at, std::string("name=background").size(),
                "name=bogus_token");
    check(contains(th::deserialize_theme(bad, &target),
                   "UnknownTokenRefused") &&
              target == light,
          "unknown serialized token refused, target untouched");
    bad = good;
    const std::size_t color_at = bad.find("color=#");
    bad.replace(color_at, std::string("color=#0A0A0AFF").size(),
                "color=#ZZZZZZFF");
    check(contains(th::deserialize_theme(bad, &target),
                   "IllegalColorRefused") &&
              target == light,
          "illegal serialized color refused, target untouched");
    bad = good;
    const std::size_t panel_at = bad.find("name=panel ");
    bad.replace(panel_at, std::string("name=panel").size(),
                "name=background");
    check(contains(th::deserialize_theme(bad, &target),
                   "DuplicateTokenRefused") &&
              target == light,
          "duplicate serialized token refused, target untouched");
    check(contains(th::deserialize_theme(good + "extra\n",
                                         &target),
                   "trailing_lines") &&
              target == light,
          "trailing lines refused, target untouched");
    check(contains(th::deserialize_theme("nope\n", &target),
                   "header") &&
              target == light,
          "bad header refused, target untouched");
    check(contains(th::deserialize_theme(good, nullptr),
                   "null_target"),
          "null deserialize target refused");
  }
  {
    th::ThemeState state;
    state.current = th::ThemeId::HighContrast;
    state.switch_count = 7;
    const th::SerializeResult text = th::serialize_state(state);
    th::ThemeState back;
    check(text.ok() &&
              th::deserialize_state(text.text, &back).empty() &&
              back == state,
          "state round-trip exact");
    th::ThemeState target;
    check(contains(th::deserialize_state(
                       "theme108-state v1\ntheme=neon\n"
                       "switches=0\nwindow_open=false\n",
                       &target),
                   "ThemeNameRefused"),
          "unknown serialized theme refused by name");
  }

  // ImGui slot mapping coverage.
  check(th::validate_mapping().empty(), "mapping validates");
  check(th::kSlotMappingCount ==
            static_cast<std::size_t>(ImGuiCol_COUNT),
        "one mapping per ImGuiCol slot");
  std::printf("imgui_col_count=%d mappings=%zu\n",
              ImGuiCol_COUNT, th::kSlotMappingCount);
  for (int slot = 0; slot < ImGuiCol_COUNT; ++slot) {
    ImVec4 expected;
    check(th::expected_slot_color(dark, slot, &expected)
              .empty(),
          "every slot has an expected color");
  }
  {
    ImVec4 expected;
    check(contains(th::expected_slot_color(dark, 9999, &expected),
                   "SlotUnmappedRefused"),
          "unmapped slot refused by name");
    // Tokens without a slot are exactly the four
    // documented caller-pushed ones, and no mapping
    // secretly uses them.
    check(sizeof(th::kTokensWithoutSlot) /
                  sizeof(th::kTokensWithoutSlot[0]) ==
              4,
          "four tokens without an ImGui slot");
    for (const th::SlotMapping& mapping : th::kSlotMappings)
      for (th::Token token : th::kTokensWithoutSlot)
        check(mapping.token != token,
              "slotless token not in mapping");
    // Every other token is used by at least one slot.
    for (std::size_t i = 0; i < th::kTokenCount; ++i) {
      const th::Token token = static_cast<th::Token>(i);
      bool slotless = false;
      for (th::Token t : th::kTokensWithoutSlot)
        if (t == token) slotless = true;
      if (slotless) continue;
      bool used = false;
      for (const th::SlotMapping& mapping : th::kSlotMappings)
        if (mapping.token == token) used = true;
      check(used, "token used by at least one slot");
    }
  }

  // Apply to a standalone style (no context needed)
  // and refusal leaves it untouched.
  {
    ImGuiStyle style;
    ImGui::StyleColorsDark(&style);
    const ImVec4 before = style.Colors[ImGuiCol_WindowBg];
    th::Theme bad = mutated(dark, th::Token::Text,
                            th::gray(20));
    check(contains(th::apply_theme_to_style(bad, &style),
                   "ContrastGateRefused") &&
              vec4_eq(style.Colors[ImGuiCol_WindowBg], before),
          "refused apply leaves style untouched");
    check(contains(th::apply_theme_to_style(dark, nullptr),
                   "NullTarget"),
          "null style refused");
    check(th::apply_theme_to_style(light, &style).empty(),
          "apply light to style ok");
    for (int slot = 0; slot < ImGuiCol_COUNT; ++slot) {
      ImVec4 expected;
      th::expected_slot_color(light, slot, &expected);
      check(vec4_eq(style.Colors[slot], expected),
            "style slot equals token color");
    }
    check(style.WindowBorderSize == 1.0f &&
              style.FrameBorderSize == 1.0f &&
              style.WindowRounding == 4.0f &&
              style.ScrollbarSize == 14.0f,
          "light metrics applied to style");
    check(th::apply_theme_to_style(hc, &style).empty() &&
              style.WindowBorderSize == 2.0f &&
              style.WindowRounding == 0.0f &&
              style.ScrollbarSize == 16.0f,
          "high contrast metrics applied to style");
  }
  check(contains(th::apply_theme_current(dark),
                 "NoImGuiContextRefused"),
        "apply without context refused by name");

  // Headless real frames per theme.
  std::vector<th::ThemeFrame> frames;
  for (const th::Theme& theme : themes) {
    th::ThemeFrame frame =
        th::render_theme_frame(theme, 800, 600);
    if (!frame.ok())
      std::printf("frame %s error=%s\n", theme.name.c_str(),
                  frame.error.c_str());
    check(frame.ok(), "headless frame ok");
    std::printf("%s\n", th::describe_frame(frame).c_str());
    check(frame.draw_cmds > 0, "draw commands non-empty");
    check(frame.total_vtx > 0 && frame.total_idx > 0,
          "vertices/indices non-empty");
    check(frame.total_idx % 3 == 0, "indices are triangles");
    check(!frame.vertex_colors.empty(),
          "vertex colors present");
    // Live style equaled the tokens at apply time.
    for (int slot = 0; slot < ImGuiCol_COUNT; ++slot) {
      ImVec4 expected;
      th::expected_slot_color(theme, slot, &expected);
      check(vec4_eq(
                frame.style_colors[static_cast<std::size_t>(
                    slot)],
                expected),
            "frame style slot equals token");
    }
    check(frame.window_border_size ==
              theme.metrics.border_width,
          "frame border size from metrics");
    check(frame.window_rounding ==
              theme.metrics.window_rounding,
          "frame rounding from metrics");
    check(frame.scrollbar_size == theme.metrics.scrollbar_size,
          "frame scrollbar size from metrics");
    // Key token colors really reached the draw data.
    const auto has = [&frame, &theme](th::Token token) {
      return frame.has_vertex_color(th::pack_imu32(
          theme.color_or(token, th::gray(0))));
    };
    check(has(th::Token::Background),
          "background vertex color in draw data");
    check(has(th::Token::Text),
          "text vertex color in draw data");
    check(has(th::Token::Border),
          "border vertex color in draw data");
    check(has(th::Token::Button),
          "button vertex color in draw data");
    check(has(th::Token::CheckMark),
          "check-mark vertex color in draw data");
    check(has(th::Token::Selection),
          "selection vertex color in draw data");
    check(has(th::Token::Warning),
          "warning vertex color in draw data");
    check(has(th::Token::Error),
          "error vertex color in draw data");
    frames.push_back(std::move(frame));
  }
  // Switching theme between frames changes both the
  // style and the vertex color set.
  check(frames.size() == 3, "three frames rendered");
  if (frames.size() == 3) {
    check(!vec4_eq(frames[0].style_colors[ImGuiCol_WindowBg],
                   frames[1].style_colors[ImGuiCol_WindowBg]),
          "dark->light window bg changes");
    check(!vec4_eq(frames[1].style_colors[ImGuiCol_Text],
                   frames[2].style_colors[ImGuiCol_Text]),
          "light->high-contrast text changes");
    check(frames[0].vertex_colors != frames[1].vertex_colors,
          "dark/light vertex color sets differ");
    check(frames[1].vertex_colors != frames[2].vertex_colors,
          "light/high-contrast vertex color sets differ");
    check(frames[0].window_border_size == 1.0f &&
              frames[2].window_border_size == 2.0f,
          "border width switches with theme");
    // Re-rendering the same theme is deterministic.
    const th::ThemeFrame again =
        th::render_theme_frame(dark, 800, 600);
    check(again.ok() &&
              again.vertex_colors == frames[0].vertex_colors &&
              again.total_vtx == frames[0].total_vtx,
          "same theme frame deterministic");
  }
  {
    const th::ThemeFrame bad =
        th::render_theme_frame(dark, 100, 100);
    check(contains(bad.error, "FrameSizeRefused"),
          "tiny frame refused by name");
    th::Theme invalid = mutated(dark, th::Token::Text,
                                th::gray(20));
    const th::ThemeFrame refused =
        th::render_theme_frame(invalid, 800, 600);
    check(contains(refused.error, "ContrastGateRefused"),
          "invalid theme frame refused by name");
  }

  std::printf("editor108 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
