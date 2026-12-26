// Eighty-seventh cut B group: editor step 34
// whole-window integration evidence
// (editor_whole87) over the finished 65-panel
// registry (implemented 65/65, stubs 0):
//   1. Default-layout (UE arrangement) core panel
//      combination -- menu bar, toolbar, Viewport
//      centre, Outliner + Details right column,
//      Content Browser + AICL + Console bottom
//      row, status bar -- drawn as one full headless
//      ImGui frame through the same draw functions
//      EditorApp dispatches to, software-rasterized
//      from ImDrawData and checked with window75
//      frame analysis (non-clear pixels, mid-gray
//      AA text pixels, vertex/draw-command counts,
//      shown-vs-visible). With an output directory
//      argument the frame is also written as PNG +
//      metrics.txt evidence there; without one it
//      is verified in memory only.
//   2. Shortcut dispatch wiring: all 29 shortcuts73
//      entries bound into the actions54 registry and
//      dispatched by chord+context to their
//      callbacks; reserved OS chords (Alt+F4,
//      Ctrl+Alt+Delete, Super+L, Ctrl+Shift+Escape),
//      chord conflicts, unknown chords, disabled and
//      unbound actions refused by name with the
//      dispatch count untouched. dispatched means
//      data-layer callback only, never an OS hotkey.
//   3. Panel visibility persistence over all 65
//      panels: serialize/parse round-trip equality
//      (default set identical to window75, all, none,
//      core, patterned), bad input refused by name
//      transactionally (no half-applied state).
// Honest caliber: the VM has no DISPLAY, real-window
// GUI rendering NOT_VERIFIED; the PNG is a headless
// software raster, not a real-machine screenshot.
// Real GPU NOT_VERIFIED, A3 unauthorized, AiPolicy
// not widened. Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -Ithird_party/stb -O0 -Wall -Wextra -Wpedantic
//   tests/test_editor87.cpp third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf87/t87editor
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_whole87.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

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

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace whole = wf::editor::whole87;
namespace shortcuts = wf::editor::shortcuts73;
namespace actions = wf::editor::actions54;
namespace shell = wf::editor::shell;

void test_registry_and_layout(
    const reg::PanelRegistry& registry) {
  check(!whole::kRealWindowVerified,
        "whole87 caliber flag false");
  check(!whole::kA3OnlineAuthorized &&
            !whole::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(whole::kImplementedTotal == 65 &&
            whole::kStubRemaining == 0,
        "implemented 65/65 stubs 0");
  check(whole::validate_registry87(registry).empty(),
        "65-panel registry in place, each claimed once");
  check(whole::kCorePanelCount == 6, "core combination six");
  for (const whole::CorePanel& panel : whole::kCorePanels) {
    check(reg::find_panel(registry, panel.panel_id) != nullptr,
          "core panel exists in registry");
    check(wf::editor::panels86::is_rendered_any(panel.panel_id),
          "core panel rendered for real");
  }
  const win::PanelVisibility core = whole::core_visibility();
  check(win::visible_count(core) == 6 &&
            win::validate_visibility(registry, core).empty(),
        "core visibility canonical six");
  const std::string description =
      whole::describe_whole87(registry, core);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=65") &&
            contains(description, "stubs=0") &&
            contains(description, "core=6") &&
            contains(description, "visible=6") &&
            contains(description, "shortcuts=29") &&
            contains(description, "window_open=false") &&
            contains(description, "os_global_hotkey=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");

  const whole::WholeLayout layout =
      whole::solve_whole_layout(1600.0f, 900.0f);
  check(layout.ok(), "UE whole layout solves at 1600x900");
  check(layout.menu.y == 0.0f &&
            layout.toolbar.y >= layout.menu.bottom() - 0.5f,
        "menu above toolbar");
  check(layout.viewport.x < layout.outliner.x &&
            layout.outliner.x == layout.details.x &&
            layout.details.y >= layout.outliner.bottom() - 0.5f,
        "viewport centre, Outliner over Details right");
  check(layout.content.y >= layout.viewport.bottom() - 0.5f &&
            layout.content.x < layout.aicl.x &&
            layout.aicl.x < layout.console.x &&
            layout.console.right() <= 1600.5f,
        "Content Browser + AICL + Console bottom row");
  check(layout.status.bottom() <= 900.5f &&
            layout.status.y >= layout.content.bottom() - 0.5f,
        "status bar below bottom row");
  check(layout.viewport.area() > layout.outliner.area() &&
            layout.viewport.area() > layout.content.area(),
        "viewport is the largest panel");
  check(!whole::solve_whole_layout(320.0f, 200.0f).ok(),
        "too-small window refused by name");
}

struct FrameOutcome {
  whole::WholeWindowResult result;
  whole::RasterResult raster;
  win::FrameCheck frame_check;
};

FrameOutcome render_whole_frame(whole::WholeWindowState* state,
                                const unsigned char* atlas,
                                int atlas_w, int atlas_h) {
  FrameOutcome outcome;
  // Two frames: the second is the evidence frame
  // (window state settled), both must show the same
  // panels.
  for (int frame = 0; frame < 2; ++frame) {
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    outcome.result = whole::draw_whole_window(state);
    ImGui::Render();
    if (frame == 0) {
      check(outcome.result.ok() &&
                outcome.result.shown_ids.size() == 6,
            "warmup frame shows core six");
    }
  }
  outcome.raster = whole::rasterize_draw_data(
      ImGui::GetDrawData(), atlas, atlas_w, atlas_h, 1600, 900);
  if (outcome.raster.ok()) {
    outcome.frame_check = win::analyze_rgba(
        outcome.raster.rgba.data(), 1600, 900, 1600 * 4);
  }
  return outcome;
}

void test_whole_window_frame(
    const reg::PanelRegistry& registry,
    const unsigned char* atlas, int atlas_w, int atlas_h,
    const char* out_dir) {
  whole::WholeWindowState state;
  state.registry = registry;
  // Authored viewport wiring (labelled authored,
  // software_vulkan_llvmpipe only) so the centre
  // viewport draws descriptor rows; every other
  // document starts empty with its named empty
  // state. Console lines are authored by this
  // harness, as EditorApp authors its attach line.
  state.viewport_scene.wiring.scene_name = "main";
  std::snprintf(state.viewport_scene.scene_input,
                sizeof(state.viewport_scene.scene_input), "%s",
                "main");
  state.viewport_scene.wiring.scene_object_count = 42;
  state.viewport_scene.wiring.has_camera = true;
  state.viewport_scene.wiring.has_light = true;
  state.viewport_scene.wiring.viewport_rect.w = 1216.0f;
  state.viewport_scene.wiring.viewport_rect.h = 604.0f;
  state.viewport_scene.wiring.dpi = 1.0f;
  check(wf::editor::panels86::accept_next_frame(
            &state.viewport_scene)
            .empty(),
        "authored viewport frame accepted");
  (void)state.console_log.push(
      wf::LogLevel::Info, "editor",
      "whole-window evidence frame (headless)");
  (void)state.console_log.push(
      wf::LogLevel::Warn, "editor",
      "real window NOT_VERIFIED: no DISPLAY");
  state.action_context.has_document = true;
  state.action_context.document_dirty = true;

  const FrameOutcome outcome =
      render_whole_frame(&state, atlas, atlas_w, atlas_h);
  const whole::WholeWindowResult& result = outcome.result;
  check(result.ok(), "whole-window frame draws");
  check(result.menu_categories == 14 && result.menu_items == 65,
        "View menu model 14 categories 65 items");
  check(result.toolbar_buttons >= 5,
        "toolbar buttons from actions54 builtins");
  check(result.shown_ids.size() == 6,
        "shown core six panels");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, state.visibility, result.shown_ids);
  check(shown.ok() && shown.expected_visible == 6 &&
            shown.shown == 6,
        "shown-vs-visible exact for core combination");
  check(result.viewport_wiring_valid &&
            !result.real_gpu_presented &&
            result.viewport_rows > 0,
        "viewport wiring rows, real GPU not presented");
  check(result.console_rows == 2, "authored console rows drawn");
  check(!result.window_open, "window_open stays false");

  const whole::RasterResult& raster = outcome.raster;
  check(raster.ok() && raster.width == 1600 &&
            raster.height == 900,
        "software raster 1600x900");
  check(raster.vertices > 1000 && raster.indices > 1000 &&
            raster.draw_commands > 10 && raster.draw_lists > 0,
        "real vertex/index/draw-command counts");
  const win::FrameCheck& frame = outcome.frame_check;
  check(frame.ok() && frame.total_pixels == 1600u * 900u,
        "frame analysis over full raster");
  check(frame.non_clear_pixels > frame.total_pixels / 2,
        "panels cover most of the frame (non-clear)");
  check(frame.mid_gray_aa_pixels > 500,
        "mid-gray AA text pixels present");
  std::printf(
      "whole87 frame 1600x900 vertices=%zu indices=%zu "
      "draw_commands=%zu draw_lists=%zu non_clear=%zu "
      "mid_gray_aa=%zu bright=%zu dark=%zu shown=%zu/%zu\n",
      raster.vertices, raster.indices, raster.draw_commands,
      raster.draw_lists, frame.non_clear_pixels,
      frame.mid_gray_aa_pixels, frame.bright_pixels,
      frame.dark_pixels, shown.shown, shown.expected_visible);

  if (out_dir != nullptr) {
    const std::string png_path =
        std::string(out_dir) + "/editor_whole_window.png";
    const int written = stbi_write_png(
        png_path.c_str(), 1600, 900, 4, raster.rgba.data(),
        1600 * 4);
    check(written != 0, "PNG evidence written");
    const std::string metrics_path =
        std::string(out_dir) + "/metrics.txt";
    std::FILE* metrics = std::fopen(metrics_path.c_str(), "w");
    check(metrics != nullptr, "metrics file opened");
    if (metrics != nullptr) {
      std::fprintf(
          metrics,
          "editor whole-window headless evidence\n"
          "route=headless ImGui frame, CPU software raster "
          "of ImDrawData (vertex colour x font-atlas alpha, "
          "per-command clip, alpha blend over clear "
          "26/28/33)\n"
          "real_window=NOT_VERIFIED (no DISPLAY; not a "
          "real-machine screenshot)\n"
          "real_gpu=NOT_VERIFIED "
          "(software_vulkan_llvmpipe label only)\n"
          "width=1600\nheight=900\n"
          "vertices=%zu\nindices=%zu\ndraw_commands=%zu\n"
          "draw_lists=%zu\ntotal_pixels=%zu\n"
          "non_clear_pixels=%zu\nmid_gray_aa_pixels=%zu\n"
          "bright_pixels=%zu\ndark_pixels=%zu\n"
          "registry_panels=65\nimplemented=65\nstubs=0\n"
          "menu_categories=%zu\nmenu_items=%zu\n"
          "toolbar_buttons=%zu\n"
          "shown=%zu\nvisible=%zu\n"
          "core_panels=viewport_scene,selection_details,"
          "details_writeback,content_import,script_vm,"
          "console_log\n"
          "layout=UE arrangement (menu/toolbar top, "
          "Viewport centre, Outliner+Details right, "
          "Content Browser+AICL+Console bottom, status "
          "bar)\n"
          "authored=viewport wiring scene 'main' 42 objects "
          "+ 2 console lines by the test harness; other "
          "documents empty named states\n"
          "carrier=0/4 template=0/7 READY NONE formal=0\n"
          "a3_online_authorized=false\n",
          raster.vertices, raster.indices,
          raster.draw_commands, raster.draw_lists,
          frame.total_pixels, frame.non_clear_pixels,
          frame.mid_gray_aa_pixels, frame.bright_pixels,
          frame.dark_pixels, result.menu_categories,
          result.menu_items, result.toolbar_buttons,
          shown.shown, shown.expected_visible);
      std::fclose(metrics);
    }
    std::printf("whole87 evidence png=%s metrics=%s\n",
                png_path.c_str(), metrics_path.c_str());
  }

  // Hidden core panel: shown drops, shown-vs-visible
  // still exact.
  whole::WholeWindowState hidden = state;
  check(win::set_visible(registry, &hidden.visibility,
                         "console_log", false)
            .empty(),
        "hide console");
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  const whole::WholeWindowResult hidden_result =
      whole::draw_whole_window(&hidden);
  ImGui::Render();
  check(hidden_result.ok() &&
            hidden_result.shown_ids.size() == 5 &&
            win::check_shown_panels(registry, hidden.visibility,
                                    hidden_result.shown_ids)
                .ok(),
        "hidden console: shown 5/5 exact");

  // Visible non-core panel refused by name before
  // drawing (shown-vs-visible could not hold).
  whole::WholeWindowState non_core = state;
  check(win::set_visible(registry, &non_core.visibility,
                         "profiler", true)
            .empty(),
        "open non-core panel in state");
  ImGui::NewFrame();
  const whole::WholeWindowResult refused =
      whole::draw_whole_window(&non_core);
  ImGui::Render();
  check(contains(refused.error, "Whole87NonCorePanelRefused") &&
            contains(refused.error, "profiler") &&
            refused.shown_ids.empty(),
        "non-core visible panel refused by name, none drawn");
  check(contains(whole::draw_whole_window(nullptr).error,
                 "Whole87NullRefused"),
        "null state refused by name");
  check(!whole::rasterize_draw_data(nullptr, atlas, atlas_w,
                                    atlas_h, 1600, 900)
             .ok(),
        "null draw data refused by name");
}

void test_shortcut_dispatch() {
  whole::ShortcutDispatch dispatch;
  check(whole::default_shortcut_dispatch(&dispatch).empty(),
        "29-entry table wires into actions54 registry");
  check(dispatch.table.shortcuts.size() == 29 &&
            dispatch.actions.size() == 29,
        "29 shortcuts, 29 registered actions");
  check(!dispatch.os_global_hotkey &&
            !dispatch.real_key_listening &&
            dispatch.dispatched_count == 0,
        "caliber: no OS hotkey, no real key listening");
  // Same chord in two non-global contexts coexists
  // (Ctrl+A viewport vs text edit) and resolves by
  // context.
  std::vector<std::string> fired;
  for (const shortcuts::ShortcutEntry& entry :
       dispatch.table.shortcuts) {
    const std::string action_id = entry.action_id;
    check(whole::bind_shortcut_action(
              &dispatch, action_id,
              [&fired, action_id](
                  const actions::ActionContext&) {
                fired.push_back(action_id);
                return std::string();
              })
              .empty(),
          "bind shortcut callback");
  }
  check(contains(whole::bind_shortcut_action(
                     &dispatch, "not_an_action",
                     [](const actions::ActionContext&) {
                       return std::string();
                     }),
                 "ActionUnknown"),
        "binding unknown action refused by name");

  actions::ActionContext permissive;
  permissive.has_document = true;
  permissive.has_selection = true;
  permissive.selection_locked = false;
  permissive.document_dirty = true;
  permissive.play = shell::PlayMode::Edit;
  for (const shortcuts::ShortcutEntry& entry :
       dispatch.table.shortcuts) {
    const whole::DispatchResult result =
        whole::dispatch_shortcut87(&dispatch, entry.chord,
                                   entry.context, permissive);
    check(result.ok() && result.dispatched &&
              result.action_id == entry.action_id &&
              !result.os_global_hotkey &&
              !result.real_key_listening,
          "each of 29 chords dispatches to its callback");
  }
  check(dispatch.dispatched_count == 29 && fired.size() == 29,
        "all 29 dispatched exactly once");
  // Context resolution + chord normalisation.
  const whole::DispatchResult select_actors =
      whole::dispatch_shortcut87(
          &dispatch, "ctrl+a", shortcuts::ShortcutContext::Viewport,
          permissive);
  check(select_actors.dispatched &&
            select_actors.action_id == "select_all_actors" &&
            select_actors.chord == "Ctrl+A",
        "Ctrl+A in viewport selects actors");
  const whole::DispatchResult select_text =
      whole::dispatch_shortcut87(
          &dispatch, "Ctrl+A",
          shortcuts::ShortcutContext::TextEdit, permissive);
  check(select_text.dispatched &&
            select_text.action_id == "select_all_text",
        "Ctrl+A in text edit selects text");
  const whole::DispatchResult global_fallback =
      whole::dispatch_shortcut87(
          &dispatch, "shift+ctrl+s",
          shortcuts::ShortcutContext::Viewport, permissive);
  check(global_fallback.dispatched &&
            global_fallback.action_id == "save_scene_as",
        "global chord resolves from any context, normalised");

  // Reserved OS chords refused by name, count frozen.
  const std::size_t before = dispatch.dispatched_count;
  const char* reserved[] = {"Alt+F4", "Ctrl+Alt+Delete",
                            "Super+L", "Ctrl+Shift+Escape",
                            "alt+f4", "win+l"};
  for (const char* chord : reserved) {
    const whole::DispatchResult result =
        whole::dispatch_shortcut87(
            &dispatch, chord, shortcuts::ShortcutContext::Global,
            permissive);
    check(contains(result.error,
                   "ShortcutReservedChordRefused") &&
              !result.dispatched,
          "reserved chord refused by name");
  }
  check(dispatch.dispatched_count == before,
        "reserved chords dispatch nothing");
  // Unknown chord refused by name.
  const whole::DispatchResult unknown =
      whole::dispatch_shortcut87(
          &dispatch, "Ctrl+Alt+Q",
          shortcuts::ShortcutContext::Global, permissive);
  check(contains(unknown.error, "Whole87ShortcutUnboundRefused") &&
            !unknown.dispatched &&
            dispatch.dispatched_count == before,
        "unknown chord refused by name, count frozen");
  // Disabled action: save with a clean document.
  actions::ActionContext clean = permissive;
  clean.document_dirty = false;
  const whole::DispatchResult disabled =
      whole::dispatch_shortcut87(
          &dispatch, "Ctrl+S", shortcuts::ShortcutContext::Global,
          clean);
  check(contains(disabled.error, "ActionDisabled") &&
            !disabled.dispatched &&
            dispatch.dispatched_count == before,
        "disabled action refused, callback not run");
  // Unbound action: fresh dispatch, nothing bound.
  whole::ShortcutDispatch unbound;
  check(whole::default_shortcut_dispatch(&unbound).empty(),
        "fresh dispatch builds");
  const whole::DispatchResult unbound_result =
      whole::dispatch_shortcut87(
          &unbound, "Ctrl+S", shortcuts::ShortcutContext::Global,
          permissive);
  check(contains(unbound_result.error, "ActionUnbound") &&
            !unbound_result.dispatched &&
            unbound.dispatched_count == 0,
        "unbound action refused by name");
  // Callback error propagates, not counted dispatched.
  check(whole::bind_shortcut_action(
            &unbound, "save_scene",
            [](const actions::ActionContext&) {
              return std::string("SaveRefused:test");
            })
            .empty(),
        "bind failing callback");
  const whole::DispatchResult callback_error =
      whole::dispatch_shortcut87(
          &unbound, "Ctrl+S", shortcuts::ShortcutContext::Global,
          permissive);
  check(callback_error.error == "SaveRefused:test" &&
            !callback_error.dispatched &&
            unbound.dispatched_count == 0,
        "callback error propagates, not dispatched");

  // Conflict registration refused transactionally:
  // Ctrl+S global already held by save_scene.
  shortcuts::ShortcutTable table = shortcuts::default_table();
  shortcuts::ShortcutEntry conflict;
  conflict.action_id = "save_again";
  conflict.label = "Save again";
  conflict.chord = "Ctrl+S";
  conflict.context = shortcuts::ShortcutContext::Global;
  conflict.panel_id = "shell";
  check(contains(shortcuts::register_shortcut(&table, conflict),
                 "ShortcutConflictRefused") &&
            table.shortcuts.size() == 29,
        "conflicting chord refused, table untouched");
  shortcuts::ShortcutEntry reserved_entry = conflict;
  reserved_entry.action_id = "close_window";
  reserved_entry.chord = "Alt+F4";
  check(contains(
            shortcuts::register_shortcut(&table, reserved_entry),
            "ShortcutReservedChordRefused") &&
            table.shortcuts.size() == 29,
        "reserved chord cannot enter the table");
  // A conflicting table cannot wire into dispatch,
  // and the target stays untouched.
  shortcuts::ShortcutTable bad_table =
      shortcuts::default_table();
  bad_table.shortcuts.push_back(conflict);
  whole::ShortcutDispatch sentinel;
  check(whole::default_shortcut_dispatch(&sentinel).empty(),
        "sentinel dispatch builds");
  check(contains(whole::build_shortcut_dispatch(bad_table,
                                                &sentinel),
                 "ShortcutConflictRefused") &&
            sentinel.actions.size() == 29 &&
            sentinel.table.shortcuts.size() == 29,
        "conflicting table refused, dispatch untouched");
}

void round_trip(const reg::PanelRegistry& registry,
                const win::PanelVisibility& visibility,
                const char* what) {
  const whole::VisibilitySerializeResult serialized =
      whole::serialize_panel_visibility(registry, visibility);
  check(serialized.ok(), what);
  win::PanelVisibility parsed;
  parsed.visible_ids = {"sentinel_not_a_panel"};
  check(whole::parse_panel_visibility(registry, serialized.text,
                                      &parsed)
            .empty(),
        what);
  check(parsed == visibility, what);
  const whole::VisibilitySerializeResult again =
      whole::serialize_panel_visibility(registry, parsed);
  check(again.ok() && again.text == serialized.text, what);
}

void test_visibility_persistence(
    const reg::PanelRegistry& registry) {
  const win::PanelVisibility defaults =
      win::default_visibility();
  check(defaults.visible_ids == win::default_visible_ids(),
        "default visible set is window75 set");
  round_trip(registry, defaults,
             "default visibility round-trips over 65 panels");
  // Default set consistency through the format.
  const whole::VisibilitySerializeResult serialized =
      whole::serialize_panel_visibility(registry, defaults);
  check(contains(serialized.text, "count=65") &&
            contains(serialized.text, "window_open=false"),
        "serialized form names all 65 panels");
  std::size_t visible_lines = 0;
  for (std::size_t at = serialized.text.find("visible=1");
       at != std::string::npos;
       at = serialized.text.find("visible=1", at + 1))
    ++visible_lines;
  check(visible_lines == defaults.visible_ids.size(),
        "exactly the default set marked visible");
  win::PanelVisibility parsed_default;
  check(whole::parse_panel_visibility(registry, serialized.text,
                                      &parsed_default)
                .empty() &&
            parsed_default.visible_ids ==
                win::default_visible_ids(),
        "parsed default equals window75 default visible ids");

  win::PanelVisibility all;
  for (const reg::PanelEntry& entry : registry.panels)
    all.visible_ids.push_back(entry.panel_id);
  std::sort(all.visible_ids.begin(), all.visible_ids.end());
  round_trip(registry, all, "all-visible round-trips");
  round_trip(registry, win::PanelVisibility{},
             "none-visible round-trips");
  round_trip(registry, whole::core_visibility(),
             "core combination round-trips");
  win::PanelVisibility patterned;
  const std::vector<reg::PanelEntry> sorted =
      reg::sorted_panels(registry);
  for (std::size_t i = 0; i < sorted.size(); i += 3)
    patterned.visible_ids.push_back(sorted[i].panel_id);
  std::sort(patterned.visible_ids.begin(),
            patterned.visible_ids.end());
  round_trip(registry, patterned, "patterned set round-trips");

  // Bad input: named refusal, target untouched (no
  // half-applied visibility).
  const win::PanelVisibility sentinel = whole::core_visibility();
  const auto expect_refused = [&](const std::string& text,
                                  const char* needle,
                                  const char* what) {
    win::PanelVisibility target = sentinel;
    const std::string error =
        whole::parse_panel_visibility(registry, text, &target);
    check(contains(error, "Whole87VisibilityParseInvalid") &&
              contains(error, needle) && target == sentinel,
          what);
  };
  expect_refused("", "header", "empty input refused");
  expect_refused("whole87-panel-visibility v2\n", "header",
                 "wrong version refused");
  std::string bad = serialized.text;
  bad.replace(bad.find("window_open=false"),
              std::strlen("window_open=false"),
              "window_open=true");
  expect_refused(bad, "window_open", "window_open=true refused");
  bad = serialized.text;
  bad.replace(bad.find("count=65"), std::strlen("count=65"),
              "count=64");
  expect_refused(bad, "count", "wrong count refused");
  bad = serialized.text.substr(
      0, serialized.text.rfind("panel id="));
  expect_refused(bad, "truncated", "truncated refused");
  expect_refused(serialized.text + "panel id=profiler "
                                   "visible=1\n",
                 "trailing_lines", "trailing line refused");
  bad = serialized.text;
  bad.replace(bad.find("panel id="), std::strlen("panel id="),
              "panel id=not_a_panel_");
  expect_refused(bad, "unknown_panel", "unknown panel refused");
  bad = serialized.text;
  const std::size_t first_line = bad.find("panel id=");
  const std::size_t second_line =
      bad.find("panel id=", first_line + 1);
  const std::size_t second_end = bad.find('\n', second_line);
  bad.replace(second_line, second_end - second_line,
              bad.substr(first_line,
                         bad.find('\n', first_line) - first_line));
  expect_refused(bad, "duplicate_panel",
                 "duplicate panel refused");
  bad = serialized.text;
  bad.replace(bad.find("visible="), std::strlen("visible=0"),
              "visible=2");
  expect_refused(bad, "visible_value", "visible=2 refused");
  check(contains(whole::parse_panel_visibility(
                     registry, serialized.text, nullptr),
                 "null_target"),
        "null target refused by name");
}

}  // namespace

int main(int argc, char** argv) {
  const reg::PanelRegistry registry =
      reg::default_registry();
  test_registry_and_layout(registry);
  test_shortcut_dispatch();
  test_visibility_persistence(registry);

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(1600.0f, 900.0f);
  unsigned char* atlas = nullptr;
  int atlas_w = 0;
  int atlas_h = 0;
  io.Fonts->GetTexDataAsRGBA32(&atlas, &atlas_w, &atlas_h);
  check(atlas != nullptr && atlas_w > 0 && atlas_h > 0,
        "headless font atlas built");
  test_whole_window_frame(registry, atlas, atlas_w, atlas_h,
                          argc > 1 ? argv[1] : nullptr);
  ImGui::DestroyContext();
  std::printf("editor87 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
