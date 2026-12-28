// 109th cut B group: theme wiring into
// EditorApp / UiContext.
// Covers editor_theme109.h plus the real
// UiContext (src/editor/ui_context.cpp linked
// in):
//   - View > Theme menu model (Dark / Light /
//     High Contrast, check mark, persisted names)
//     and switch-by-name refusals;
//   - theme ini persistence: versioned sibling
//     path, strict transactional parse (illegal
//     theme value and every malformed line refused
//     by name, target untouched), startup decision
//     disabled / seed / load / refused, save
//     preparation refused for disabled/refused
//     startups, and a real temp-file round-trip
//     where a refused file stays byte-identical;
//   - DPI-scaled style application (colors are the
//     theme tokens at any DPI, metrics scale, bad
//     DPI refused with the style untouched);
//   - UiContext wiring: restored theme applied at
//     init, live set_theme, illegal name refused
//     with state and style untouched, and the DPI
//     reset in begin_frame rebuilding from the
//     CURRENT theme -- light / high-contrast
//     survive DPI changes instead of resetting to
//     a hard-coded dark default;
//   - headless whole-window frames per theme
//     through the real UiContext (menu bar with
//     View > Theme, Hierarchy / Viewport /
//     Inspector / Content Browser panels, status
//     bar): draw commands / vertices / indices
//     non-empty, live style colors equal the
//     tokens for all 58 ImGuiCol slots, token
//     vertex colors present in the draw data,
//     switching changes the vertex color set,
//     same-theme re-render deterministic;
//   - injected-event click-through of the real
//     menu code: click View, hover Theme, click
//     Light, apply like EditorApp does, re-open
//     and read the moved check mark.
// EditorApp::frame itself needs an rhi device and
// is syntax-checked only in this cut
// (editor_app.cpp -fsyntax-only -Werror); the
// whole-window harness mirrors the editor chrome
// and is not EditorApp::frame. Real window GUI,
// real clicking and GPU upload NOT_VERIFIED (no
// DISPLAY, injected events, dummy TexID). A3
// unauthorized, AiPolicy not widened. Own main,
// single TU plus ui_context.cpp.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -O0 -Wall -Wextra -Werror
//   tests/test_editor109.cpp src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_theme109.h"
#include "weftforge/editor/ui_context.h"
#include "weftforge/platform/window.h"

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
bool near(float a, float b, float eps) {
  return std::fabs(a - b) <= eps;
}
bool vec4_eq(const ImVec4& a, const ImVec4& b) {
  return a.x == b.x && a.y == b.y && a.z == b.z &&
         a.w == b.w;
}

namespace th = wf::editor::theme108;
namespace t109 = wf::editor::theme109;
using wf::editor::UiContext;

th::ThemeState state_of(const char* name,
                        std::uint64_t switches = 0) {
  th::ThemeState state;
  const std::string error =
      t109::make_state(name, switches, &state);
  check(error.empty(), "make_state ok");
  return state;
}

th::Theme theme_of(const char* name) {
  th::Theme theme;
  const std::string error =
      th::current_theme(state_of(name), &theme);
  check(error.empty(), "current_theme ok");
  return theme;
}

// All 58 live style slots equal the theme tokens
// (with the mapping alpha overrides).
void check_style_matches_theme(const ImGuiStyle& style,
                               const th::Theme& theme,
                               const char* what) {
  for (int slot = 0; slot < ImGuiCol_COUNT; ++slot) {
    ImVec4 expected;
    const std::string error = th::expected_slot_color(
        theme, static_cast<ImGuiCol>(slot), &expected);
    check(error.empty() &&
              vec4_eq(style.Colors[slot], expected),
          what);
  }
}

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}
bool write_file(const std::filesystem::path& path,
                const std::string& text) {
  std::ofstream out(path, std::ios::binary |
                              std::ios::trunc);
  out << text;
  return out.good();
}

wf::WindowEvent mouse_event(wf::WindowEventType type,
                            float x, float y) {
  wf::WindowEvent event;
  event.type = type;
  event.mouse_x = x;
  event.mouse_y = y;
  event.button = wf::MouseButton::Left;
  return event;
}

// One whole-window frame through the real
// UiContext; returns the clicked theme name and
// fills evidence/probe when asked.
std::string whole_window_frame(
    UiContext& ui, float dpi,
    const std::vector<wf::WindowEvent>& events,
    t109::DrawEvidence109* evidence,
    t109::ThemeMenuProbe109* probe) {
  ui.begin_frame(events, 1280, 720, dpi, 1.0f / 60.0f);
  const th::ThemeState state =
      state_of(ui.theme_name().c_str(),
               ui.theme_switch_count());
  const std::string clicked =
      t109::render_whole_window_evidence_frame(state,
                                               probe);
  ImDrawData* draw_data = ui.end_frame();
  if (evidence != nullptr)
    *evidence = t109::collect_draw_evidence(draw_data);
  return clicked;
}

void test_menu_model_and_switch() {
  const char* names[] = {"dark", "light",
                         "high_contrast"};
  const char* labels[] = {"Dark", "Light",
                          "High Contrast"};
  for (int current = 0; current < 3; ++current) {
    const th::ThemeState state = state_of(names[current]);
    const std::vector<t109::ThemeMenuItem109> items =
        t109::theme_menu_items(state);
    check(items.size() == 3, "menu has three items");
    for (int i = 0; i < 3; ++i) {
      check(std::string(items[i].label) == labels[i],
            "menu label");
      check(std::string(items[i].persisted_name) ==
                names[i],
            "menu persisted name");
      check(items[i].checked == (i == current),
            "menu check mark on current only");
    }
  }

  th::ThemeState state = state_of("dark");
  check(t109::switch_theme_by_name(&state, "light")
            .empty() &&
            state.current == th::ThemeId::Light &&
            state.switch_count == 1,
        "switch dark->light counts");
  check(t109::switch_theme_by_name(&state, "light")
            .empty() &&
            state.switch_count == 1,
        "same-theme switch is a no-op");
  const th::ThemeState before = state;
  const std::string error =
      t109::switch_theme_by_name(&state, "blue");
  check(contains(error, "ThemeNameRefused") &&
            contains(error, "name=blue") &&
            contains(error,
                     "supported=dark,light,high_contrast"),
        "illegal theme refused by name");
  check(state == before,
        "illegal switch leaves state untouched");
  check(contains(t109::switch_theme_by_name(&state, ""),
                 "ThemeNameRefused"),
        "empty theme refused by name");
  check(contains(
            t109::switch_theme_by_name(&state, "Dark"),
            "ThemeNameRefused"),
        "case-sensitive theme refused by name");
  check(contains(t109::switch_theme_by_name(nullptr,
                                             "light"),
                 "NullTarget"),
        "null state refused by name");
  check(state == before, "refusals never move state");

  th::ThemeState made = state_of("high_contrast", 7);
  check(made.current == th::ThemeId::HighContrast &&
            made.switch_count == 7 && !made.window_open,
        "make_state carries counter");
  const th::ThemeState made_before = made;
  check(contains(t109::make_state("sepia", 0, &made),
                 "ThemeNameRefused") &&
            made == made_before,
        "make_state illegal name untouched");
}

void test_persistence_pure() {
  check(t109::theme_ini_filename(1) ==
            "shuttleforge_editor_theme.v1.ini",
        "versioned theme filename");
  check(t109::kThemeIniVersion ==
            wf::editor::dispatch93::kIniVersion,
        "theme ini version matches layout ini");
  t109::ThemeIniPath109 path = t109::theme_ini_path("");
  check(path.ok() &&
            path.path == "shuttleforge_editor_theme.v1.ini",
        "cwd theme path");
  path = t109::theme_ini_path("work/dir/");
  check(path.ok() &&
            path.path ==
                "work/dir/shuttleforge_editor_theme.v1.ini",
        "directory theme path, slash normalised");
  check(contains(t109::theme_ini_path("../escape").error,
                 "DirectoryRefused"),
        "dotdot directory refused by name");
  // Native Windows separators fold to canonical
  // form (reverify7: the Windows temp dir was
  // refused outright); backslash dotdot refuses.
  path = t109::theme_ini_path("a\\b");
  check(path.ok() &&
            path.path ==
                "a/b/shuttleforge_editor_theme.v1.ini",
        "native separator dir folded canonical");
  check(contains(t109::theme_ini_path("..\\escape").error,
                 "DirectoryRefused"),
        "backslash dotdot refused by name");
  check(contains(t109::theme_ini_path("file.ini").error,
                 "DirectoryRefused"),
        "looks-like-file directory refused by name");
  check(contains(t109::theme_ini_path("work", 2).error,
                 "ThemeIniVersionMismatch"),
        "version mismatch refused by name");

  const char* names[] = {"dark", "light",
                         "high_contrast"};
  for (const char* name : names) {
    const th::ThemeState state = state_of(name, 3);
    const th::SerializeResult serialized =
        t109::serialize_theme_ini(state);
    check(serialized.ok(), "serialize theme ini ok");
    const std::string expected =
        std::string("shuttleforge-editor-theme v1\n"
                    "theme=") +
        name + "\nswitches=3\nwindow_open=false\n";
    check(serialized.text == expected,
          "serialize theme ini exact text");
    th::ThemeState parsed;
    check(t109::parse_theme_ini(serialized.text, &parsed)
                  .empty() &&
              parsed == state,
          "theme ini round-trips exactly");
  }
  // No trailing newline is still exact.
  th::ThemeState parsed;
  check(t109::parse_theme_ini(
            "shuttleforge-editor-theme v1\ntheme=light\n"
            "switches=0\nwindow_open=false",
            &parsed)
                .empty() &&
            parsed.current == th::ThemeId::Light,
        "parse without trailing newline");

  const th::ThemeState sentinel =
      state_of("high_contrast", 9);
  const auto refused = [&sentinel](const std::string& text,
                                   const char* needle,
                                   const char* what) {
    th::ThemeState target = sentinel;
    const std::string error =
        t109::parse_theme_ini(text, &target);
    check(contains(error, needle), what);
    check(target == sentinel,
          "refused parse leaves target untouched");
  };
  refused("shuttleforge-editor-theme v1\ntheme=blue\n"
          "switches=0\nwindow_open=false\n",
          "ThemeNameRefused",
          "illegal persisted theme refused by name");
  refused("shuttleforge-editor-theme v1\ntheme=\n"
          "switches=0\nwindow_open=false\n",
          "ThemeNameRefused", "empty theme refused");
  refused("shuttleforge-editor-theme v1\nTheme=light\n"
          "switches=0\nwindow_open=false\n",
          "theme_key", "wrong-case key refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=-1\nwindow_open=false\n",
          "switches_value", "negative switches refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=1.5\nwindow_open=false\n",
          "switches_value", "fractional switches refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=007\nwindow_open=false\n",
          "switches_leading_zero",
          "leading-zero switches refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=\nwindow_open=false\n",
          "switches_value", "empty switches refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=0\nwindow_open=true\n",
          "window_open", "window_open=true refused");
  refused("shuttleforge-editor-theme v2\ntheme=light\n"
          "switches=0\nwindow_open=false\n",
          "ThemeIniVersionMismatch",
          "v2 header refused by name");
  refused("garbage\ntheme=light\nswitches=0\n"
          "window_open=false\n",
          "header", "garbage header refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "switches=0\nwindow_open=false\nextra=1\n",
          "line_count", "extra line refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "theme=dark\nswitches=0\nwindow_open=false\n",
          "line_count", "duplicate theme line refused");
  refused("shuttleforge-editor-theme v1\ntheme=light\n"
          "window_open=false\n",
          "line_count", "missing line refused");
  refused("shuttleforge-editor-theme v1\r\ntheme=light\r\n"
          "switches=0\r\nwindow_open=false\r\n",
          "carriage_return", "CRLF refused");
  refused("", "line_count", "empty file refused");

  th::ThemeState bad;
  bad.current = static_cast<th::ThemeId>(9);
  check(contains(t109::serialize_theme_ini(bad).error,
                 "ThemeIdRefused"),
        "serialize bad id refused by name");
  th::ThemeState open = state_of("dark");
  open.window_open = true;
  check(contains(t109::serialize_theme_ini(open).error,
                 "WindowOpenRefused"),
        "serialize window_open refused by name");
}

void test_startup_and_save_decisions() {
  using Decision = t109::ThemeStartupDecision109;
  t109::ThemeStartup109 startup =
      t109::decide_theme_startup(false, "work",
                                 std::nullopt);
  check(startup.decision == Decision::Disabled &&
            !startup.persistence_active() &&
            startup.state.current == th::ThemeId::Dark &&
            contains(startup.status, "ThemeIniDisabled"),
        "disabled startup: dark, no persistence");
  check(contains(
            t109::prepare_theme_save(startup,
                                     startup.state)
                .error,
            "ThemeIniSaveRefused"),
        "disabled startup save refused by name");

  startup = t109::decide_theme_startup(true, "work",
                                       std::nullopt);
  check(startup.decision == Decision::SeedDefault &&
            startup.persistence_active() &&
            startup.path ==
                "work/shuttleforge_editor_theme.v1.ini" &&
            contains(startup.status, "ThemeIniSeedDefault"),
        "seed startup");
  t109::ThemeSave109 save = t109::prepare_theme_save(
      startup, state_of("light", 2));
  check(save.ok() && save.path == startup.path &&
            contains(save.text, "theme=light\n") &&
            contains(save.text, "switches=2\n"),
        "seed save prepares round-tripped text");

  const std::string existing =
      t109::serialize_theme_ini(
          state_of("high_contrast", 5))
          .text;
  startup =
      t109::decide_theme_startup(true, "work", existing);
  check(startup.decision == Decision::LoadExisting &&
            startup.persistence_active() &&
            startup.state.current ==
                th::ThemeId::HighContrast &&
            startup.state.switch_count == 5 &&
            contains(startup.status, "ThemeIniLoaded") &&
            contains(startup.status,
                     "theme=high_contrast"),
        "load startup restores theme and counter");

  const std::string illegal =
      "shuttleforge-editor-theme v1\ntheme=blue\n"
      "switches=0\nwindow_open=false\n";
  startup =
      t109::decide_theme_startup(true, "work", illegal);
  check(startup.decision == Decision::RefusedNamed &&
            !startup.persistence_active() &&
            startup.state.current == th::ThemeId::Dark &&
            contains(startup.status, "ThemeNameRefused") &&
            contains(startup.status, "file_preserved"),
        "illegal value: named refusal, dark default");
  save = t109::prepare_theme_save(startup,
                                  state_of("light", 1));
  check(!save.ok() &&
            contains(save.error, "ThemeIniSaveRefused") &&
            contains(save.error, "no_silent_overwrite") &&
            save.text.empty(),
        "refused startup never produces a write");

  startup = t109::decide_theme_startup(true, "../escape",
                                       std::nullopt);
  check(startup.decision == Decision::RefusedNamed &&
            contains(startup.status, "DirectoryRefused") &&
            contains(startup.status, "file_preserved"),
        "bad directory: named refusal");
}

void test_persistence_file_round_trip() {
  namespace fs = std::filesystem;
  const fs::path dir = fs::temp_directory_path() /
                       "wf_editor109_theme_test";
  std::error_code ec;
  fs::remove_all(dir, ec);
  check(fs::create_directories(dir, ec),
        "temp dir created");
  const std::string dir_text = dir.string();

  // Seed -> write -> re-read -> load -> switch ->
  // save -> re-read -> load: the full ini
  // round-trip EditorApp init/shutdown performs.
  t109::ThemeStartup109 startup =
      t109::decide_theme_startup(true, dir_text,
                                 std::nullopt);
  check(startup.decision ==
            t109::ThemeStartupDecision109::SeedDefault,
        "file round-trip seed");
  th::ThemeState state = startup.state;
  check(t109::switch_theme_by_name(&state, "light")
            .empty(),
        "file round-trip switch to light");
  t109::ThemeSave109 save =
      t109::prepare_theme_save(startup, state);
  check(save.ok() && write_file(save.path, save.text),
        "theme ini written");
  check(read_file(save.path) == save.text,
        "theme ini bytes on disk exact");

  startup = t109::decide_theme_startup(
      true, dir_text, read_file(save.path));
  check(startup.decision ==
                t109::ThemeStartupDecision109::
                    LoadExisting &&
            startup.state.current == th::ThemeId::Light &&
            startup.state.switch_count == 1,
        "theme ini reloaded light/1");
  state = startup.state;
  check(t109::switch_theme_by_name(&state,
                                   "high_contrast")
            .empty(),
        "file round-trip switch to high contrast");
  save = t109::prepare_theme_save(startup, state);
  check(save.ok() && write_file(save.path, save.text),
        "theme ini rewritten");
  startup = t109::decide_theme_startup(
      true, dir_text, read_file(save.path));
  check(startup.state.current ==
                th::ThemeId::HighContrast &&
            startup.state.switch_count == 2,
        "theme ini reloaded high_contrast/2");

  // Illegal value on disk: refusal, and the
  // shutdown path (write only when save.ok())
  // leaves the file byte-identical.
  const std::string illegal =
      "shuttleforge-editor-theme v1\ntheme=blue\n"
      "switches=0\nwindow_open=false\n";
  const std::string theme_path = save.path;
  check(write_file(theme_path, illegal),
        "illegal theme ini planted");
  startup = t109::decide_theme_startup(
      true, dir_text, read_file(theme_path));
  check(startup.decision ==
            t109::ThemeStartupDecision109::RefusedNamed,
        "illegal file refused at startup");
  save = t109::prepare_theme_save(startup,
                                  state_of("dark", 0));
  if (save.ok()) write_file(save.path, save.text);
  check(read_file(theme_path) == illegal,
        "refused file preserved byte-identical");

  fs::remove_all(dir, ec);
  check(!fs::exists(dir), "temp dir cleaned");
}

void test_scaled_apply_and_tokens() {
  const char* names[] = {"dark", "light",
                         "high_contrast"};
  for (const char* name : names) {
    const th::Theme theme = theme_of(name);
    ImGuiStyle style;
    check(t109::apply_theme_scaled(theme, 1.0f, &style)
              .empty(),
          "scaled apply dpi1 ok");
    check_style_matches_theme(style, theme,
                              "dpi1 colors are tokens");
    check(near(style.WindowBorderSize,
               theme.metrics.border_width, 1e-6f) &&
              near(style.WindowRounding,
                   theme.metrics.window_rounding, 1e-6f) &&
              near(style.ScrollbarSize,
                   theme.metrics.scrollbar_size, 1e-6f),
          "dpi1 metrics are theme metrics");
    ImGuiStyle scaled;
    check(t109::apply_theme_scaled(theme, 2.0f, &scaled)
              .empty(),
          "scaled apply dpi2 ok");
    check_style_matches_theme(
        scaled, theme, "dpi2 colors still tokens");
    check(near(scaled.WindowBorderSize,
               theme.metrics.border_width * 2.0f, 1e-6f) &&
              near(scaled.ScrollbarSize,
                   theme.metrics.scrollbar_size * 2.0f,
                   1e-6f),
          "dpi2 metrics doubled");
  }

  const th::Theme light = theme_of("light");
  const float bad_dpis[] = {
      0.0f, -1.0f, 100.0f,
      std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity()};
  for (float dpi : bad_dpis) {
    ImGuiStyle style;
    style.Colors[ImGuiCol_Text] =
        ImVec4(0.25f, 0.5f, 0.75f, 1.0f);
    const std::string error =
        t109::apply_theme_scaled(light, dpi, &style);
    check(contains(error, "DpiRefused"),
          "bad dpi refused by name");
    check(vec4_eq(style.Colors[ImGuiCol_Text],
                  ImVec4(0.25f, 0.5f, 0.75f, 1.0f)),
          "bad dpi leaves style untouched");
  }
  check(contains(
            t109::apply_theme_scaled(light, 1.0f, nullptr),
            "NullTarget"),
        "null style refused by name");

  for (const char* name : names) {
    const th::ThemeState state = state_of(name);
    const th::Theme theme = theme_of(name);
    ImVec4 error_color;
    check(t109::token_imvec4(state, th::Token::Error,
                             &error_color)
                  .empty() &&
              vec4_eq(error_color,
                      th::to_imvec4(*theme.find(
                          th::Token::Error))),
          "error token imvec4");
    float clear[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    const th::Color background =
        *theme.find(th::Token::Background);
    check(t109::background_clear_color(state, clear)
                  .empty() &&
              near(clear[0], background.r / 255.0f,
                   1e-6f) &&
              near(clear[1], background.g / 255.0f,
                   1e-6f) &&
              near(clear[2], background.b / 255.0f,
                   1e-6f) &&
              near(clear[3], 1.0f, 1e-6f),
          "clear color is background token");
  }
  th::ThemeState bad;
  bad.current = static_cast<th::ThemeId>(9);
  ImVec4 out;
  check(!t109::token_imvec4(bad, th::Token::Error, &out)
             .empty(),
        "bad state token refused");
}

void test_ui_context_wiring() {
  UiContext ui;
  check(ui.theme_name() == "dark" &&
            ui.theme_switch_count() == 0,
        "ui defaults to dark");
  // Restored before init (EditorApp init order):
  // init must apply the restored theme, not dark.
  check(ui.restore_theme("light", 5).empty(),
        "restore before init ok");
  check(ui.init().ok(), "ui init ok");
  check(ui.theme_name() == "light" &&
            ui.theme_switch_count() == 5,
        "restored theme and counter held");
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "init applied restored light");

  // Whole-window frame per theme.
  const char* names[] = {"dark", "light",
                         "high_contrast"};
  t109::DrawEvidence109 evidence[3];
  for (int i = 0; i < 3; ++i) {
    check(ui.set_theme(names[i]).empty(),
          "set_theme per theme ok");
    // Warmup frame (window state settles), then
    // the measured frame.
    whole_window_frame(ui, 1.0f, {}, nullptr, nullptr);
    t109::ThemeMenuProbe109 probe;
    const std::string clicked = whole_window_frame(
        ui, 1.0f, {}, &evidence[i], &probe);
    check(clicked.empty(), "no click without events");
    check(probe.item_count == 3,
          "theme menu model count in probe");
    check(probe.submenu_valid && probe.submenu_width > 0,
          "view menu label rect recorded");
    check(!probe.item_valid[0] && !probe.item_valid[1] &&
              !probe.item_valid[2],
          "theme items not submitted while menu closed");
    std::printf("%s\n",
                t109::describe_evidence(names[i],
                                        evidence[i])
                    .c_str());
    check(evidence[i].draw_cmds >= 5,
          "whole window draw lists non-empty");
    check(evidence[i].total_vtx > 1000,
          "whole window vertices non-empty");
    check(evidence[i].total_idx > evidence[i].total_vtx,
          "whole window indices non-empty");
    const th::Theme theme = theme_of(names[i]);
    check_style_matches_theme(ImGui::GetStyle(), theme,
                              "frame style colors tokens");
    const th::Token wanted[] = {
        th::Token::Background, th::Token::MenuBar,
        th::Token::Text,       th::Token::TextSecondary,
        th::Token::TextDisabled, th::Token::Button,
        th::Token::CheckMark,  th::Token::Header,
        th::Token::SelectionText, th::Token::Warning,
        th::Token::Error,      th::Token::Border,
        th::Token::Frame,      th::Token::SliderGrab,
        th::Token::TableHeader};
    for (th::Token token : wanted) {
      const th::Color* color = theme.find(token);
      check(color != nullptr &&
                evidence[i].has_vertex_color(
                    th::pack_imu32(*color)),
            "token vertex color present in draw data");
    }
  }
  check(evidence[0].vertex_colors !=
            evidence[1].vertex_colors,
        "dark->light changes vertex color set");
  check(evidence[1].vertex_colors !=
            evidence[2].vertex_colors,
        "light->high_contrast changes vertex colors");
  check(ui.theme_switch_count() == 5 + 3,
        "three real switches counted");

  // Same-theme re-render deterministic.
  t109::DrawEvidence109 again;
  whole_window_frame(ui, 1.0f, {}, &again, nullptr);
  check(again.total_vtx == evidence[2].total_vtx &&
            again.total_idx == evidence[2].total_idx &&
            again.vertex_colors ==
                evidence[2].vertex_colors,
        "same-theme whole-window frame deterministic");

  // Illegal switch mid-run: named refusal, state
  // and live style untouched.
  const std::uint64_t count_before =
      ui.theme_switch_count();
  const ImVec4 text_before =
      ImGui::GetStyle().Colors[ImGuiCol_Text];
  const std::string error = ui.set_theme("blue");
  check(contains(error, "ThemeNameRefused"),
        "ui illegal theme refused by name");
  check(ui.theme_name() == "high_contrast" &&
            ui.theme_switch_count() == count_before &&
            vec4_eq(ImGui::GetStyle().Colors[ImGuiCol_Text],
                    text_before),
        "ui illegal switch untouched");
  check(ui.set_theme("high_contrast").empty() &&
            ui.theme_switch_count() == count_before,
        "ui same-theme switch no-op");

  ui.shutdown();
  check(!ui.initialized(), "ui shutdown");
}

void test_dpi_reset_keeps_theme() {
  UiContext ui;
  check(ui.restore_theme("light", 0).empty(),
        "dpi test restore light");
  check(ui.init().ok(), "dpi test init");
  t109::DrawEvidence109 evidence;
  whole_window_frame(ui, 1.0f, {}, &evidence, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "light at dpi1");
  check(near(ImGui::GetStyle().WindowBorderSize, 1.0f,
             1e-6f),
        "light border 1 at dpi1");

  // The core 109 requirement: DPI change resets
  // the style from the CURRENT theme. Pre-109
  // this rebuilt from StyleColorsDark.
  whole_window_frame(ui, 2.0f, {}, &evidence, nullptr);
  check(ui.theme_name() == "light",
        "theme name survives dpi change");
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "light colors survive dpi reset");
  check(near(ImGui::GetStyle().WindowBorderSize, 2.0f,
             1e-6f) &&
            near(ImGui::GetStyle().ScrollbarSize, 28.0f,
                 1e-6f),
        "light metrics scaled at dpi2");
  check(ui.font_atlas_dirty(),
        "dpi change marks font atlas dirty");
  check(evidence.total_vtx > 0 && evidence.draw_cmds > 0,
        "whole window frame at dpi2 non-empty");
  ui.clear_font_atlas_dirty();

  whole_window_frame(ui, 1.0f, {}, nullptr, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "light colors back at dpi1");
  check(near(ImGui::GetStyle().WindowBorderSize, 1.0f,
             1e-6f),
        "light border back to 1 at dpi1");
  ui.clear_font_atlas_dirty();

  // High contrast at fractional DPI: 2px border
  // scales to 3, square corners stay square.
  check(ui.set_theme("high_contrast").empty(),
        "switch to high contrast");
  whole_window_frame(ui, 1.5f, {}, nullptr, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("high_contrast"),
                            "high contrast survives dpi reset");
  check(near(ImGui::GetStyle().WindowBorderSize, 3.0f,
             1e-6f) &&
            near(ImGui::GetStyle().WindowRounding, 0.0f,
                 1e-6f) &&
            near(ImGui::GetStyle().ScrollbarSize, 24.0f,
                 1e-6f),
        "high contrast metrics scaled at dpi1.5");
  ui.clear_font_atlas_dirty();

  // Invalid DPI keeps scale, theme and style.
  const float dpi_before = ui.dpi_scale();
  const ImVec4 text_before =
      ImGui::GetStyle().Colors[ImGuiCol_Text];
  whole_window_frame(
      ui, std::numeric_limits<float>::quiet_NaN(), {},
      nullptr, nullptr);
  check(ui.dpi_scale() == dpi_before &&
            ui.theme_name() == "high_contrast" &&
            vec4_eq(ImGui::GetStyle().Colors[ImGuiCol_Text],
                    text_before),
        "invalid dpi keeps theme and style");
  whole_window_frame(ui, 0.0f, {}, nullptr, nullptr);
  check(ui.dpi_scale() == dpi_before,
        "zero dpi keeps previous scale");

  // Shutdown / re-init keeps the theme (EditorApp
  // restores from the ini on top of this).
  ui.shutdown();
  check(ui.init().ok(), "ui re-init ok");
  check(ui.theme_name() == "high_contrast",
        "theme held across shutdown/init");
  whole_window_frame(ui, 1.5f, {}, nullptr, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("high_contrast"),
                            "re-init applied held theme");
  ui.shutdown();
}

void test_menu_click_through() {
  UiContext ui;
  check(ui.init().ok(), "click test init (dark)");
  t109::ThemeMenuProbe109 probe;
  whole_window_frame(ui, 1.0f, {}, nullptr, &probe);
  whole_window_frame(ui, 1.0f, {}, nullptr, &probe);
  check(probe.submenu_valid, "view label rect known");
  const float view_x =
      probe.submenu_x + probe.submenu_width * 0.5f;
  const float view_y =
      probe.submenu_y + probe.submenu_height * 0.5f;

  const auto click_at = [&ui](float x, float y,
                              t109::ThemeMenuProbe109* p) {
    // Hover one frame first, like a real pointer:
    // ImGui menu items register hover before the
    // press lands.
    whole_window_frame(
        ui, 1.0f,
        {mouse_event(wf::WindowEventType::MouseMoved, x,
                     y)},
        nullptr, p);
    std::string clicked = whole_window_frame(
        ui, 1.0f,
        {mouse_event(wf::WindowEventType::MouseMoved, x,
                     y),
         mouse_event(
             wf::WindowEventType::MouseButtonPressed, x,
             y)},
        nullptr, p);
    const std::string released = whole_window_frame(
        ui, 1.0f,
        {mouse_event(wf::WindowEventType::MouseMoved, x,
                     y),
         mouse_event(
             wf::WindowEventType::MouseButtonReleased, x,
             y)},
        nullptr, p);
    if (clicked.empty()) clicked = released;
    return clicked;
  };
  const auto hover_until_theme_items = [&ui, &probe]() {
    for (int frame = 0; frame < 60; ++frame) {
      // Item rects need a frame to reach full menu
      // width after the submenu first opens.
      if (probe.item_valid[1] &&
          probe.item_width[1] > 40.0f)
        return true;
      if (!probe.theme_submenu_valid) return false;
      const float x = probe.theme_submenu_x +
                      probe.theme_submenu_width * 0.5f;
      const float y = probe.theme_submenu_y +
                      probe.theme_submenu_height * 0.5f;
      whole_window_frame(
          ui, 1.0f,
          {mouse_event(wf::WindowEventType::MouseMoved,
                       x + (frame % 2 ? 1.0f : -1.0f), y)},
          nullptr, &probe);
    }
    return probe.item_valid[1] &&
           probe.item_width[1] > 40.0f;
  };

  // Click View: the Theme submenu label appears.
  click_at(view_x, view_y, &probe);
  check(probe.theme_submenu_valid,
        "view menu open shows theme submenu");
  check(hover_until_theme_items(),
        "hover opens theme submenu items");
  check(probe.item_count == 3, "theme submenu 3 items");
  check(probe.item_checked[0] && !probe.item_checked[1] &&
            !probe.item_checked[2],
        "check mark on dark before click");
  const float light_x =
      probe.item_x[1] + probe.item_width[1] * 0.5f;
  const float light_y =
      probe.item_y[1] + probe.item_height[1] * 0.5f;

  // Click Light, apply exactly like EditorApp's
  // menu handler does.
  const std::string clicked =
      click_at(light_x, light_y, &probe);
  check(clicked == "light",
        "menu click returns light");
  check(ui.set_theme(clicked).empty(),
        "clicked theme applies");
  check(ui.theme_name() == "light" &&
            ui.theme_switch_count() == 1,
        "click switched theme and counted");
  t109::DrawEvidence109 evidence;
  whole_window_frame(ui, 1.0f, {}, &evidence, &probe);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "style is light after menu click");
  const th::Theme light = theme_of("light");
  check(evidence.has_vertex_color(th::pack_imu32(
            *light.find(th::Token::Background))),
        "light background in draw data after click");

  // Re-open View > Theme: check mark moved.
  click_at(view_x, view_y, &probe);
  check(hover_until_theme_items(),
        "theme submenu reopens");
  check(!probe.item_checked[0] && probe.item_checked[1] &&
            !probe.item_checked[2],
        "check mark moved to light");

  ui.shutdown();
}

void test_startup_restore_integration() {
  // Load decision -> restore -> frame -> switch ->
  // save preparation -> parse: the EditorApp
  // init/shutdown theme path without the device.
  const std::string existing =
      t109::serialize_theme_ini(state_of("light", 5))
          .text;
  const t109::ThemeStartup109 startup =
      t109::decide_theme_startup(true, "work", existing);
  UiContext ui;
  check(ui.restore_theme(
            th::theme_id_name(startup.state.current),
            startup.state.switch_count)
            .empty(),
        "startup state restored into ui");
  check(ui.init().ok(), "integration init");
  whole_window_frame(ui, 1.0f, {}, nullptr, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("light"),
                            "loaded light rendered");
  check(ui.set_theme("high_contrast").empty(),
        "integration switch");
  const t109::ThemeSave109 save = t109::prepare_theme_save(
      startup,
      state_of(ui.theme_name().c_str(),
               ui.theme_switch_count()));
  check(save.ok() && contains(save.text,
                              "theme=high_contrast\n") &&
            contains(save.text, "switches=6\n"),
        "shutdown save carries switch and counter");
  ui.shutdown();

  // Refused startup: EditorApp restores the dark
  // default state the decision carries, and the
  // refusal is in the status, not silent.
  const t109::ThemeStartup109 refused =
      t109::decide_theme_startup(
          true, "work",
          "shuttleforge-editor-theme v1\ntheme=blue\n"
          "switches=0\nwindow_open=false\n");
  UiContext ui2;
  check(ui2.restore_theme(
             th::theme_id_name(refused.state.current),
             refused.state.switch_count)
            .empty(),
        "refused startup restores dark default");
  check(ui2.init().ok(), "refused integration init");
  whole_window_frame(ui2, 1.0f, {}, nullptr, nullptr);
  check_style_matches_theme(ImGui::GetStyle(),
                            theme_of("dark"),
                            "refused startup renders dark");
  check(contains(refused.status, "ThemeNameRefused"),
        "refusal named in status");
  ui2.shutdown();
}
}  // namespace

int main() {
  check(!t109::kRealWindowVerified,
        "real window NOT_VERIFIED");
  check(!t109::kRealClickVerified,
        "real click NOT_VERIFIED");
  check(!t109::kGpuUploadVerified,
        "gpu upload NOT_VERIFIED");
  check(t109::kEditorAppWired, "editor app wired");
  check(th::kEditorAppWired, "108 layer wired flag");
  check(!t109::kA3Authorized, "A3 not authorised");
  check(!t109::kBeyondUeClaimed, "no beyond-UE claim");
  check(std::string(IMGUI_VERSION) == "1.91.9b",
        "vendored imgui 1.91.9b");

  test_menu_model_and_switch();
  test_persistence_pure();
  test_startup_and_save_decisions();
  test_persistence_file_round_trip();
  test_scaled_apply_and_tokens();
  test_ui_context_wiring();
  test_dpi_reset_keeps_theme();
  test_menu_click_through();
  test_startup_restore_integration();

  std::printf("editor109 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
