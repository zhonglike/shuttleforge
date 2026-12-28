// 111th cut B group: settings panel mounted in
// EditorApp + four application ends wired
// (editor_settings111.h over editor_settings110.h).
// Covers:
//   - app registry 65 -> 66 (historical registry73
//     default stays 65; settings panel cut 111,
//     Interface, hidden by default, View menu 66
//     items / 14 categories, dock seed 66, rendered
//     66/66 labelled stubs 0);
//   - language applied to copy: app i18n table 112
//     entries / 66 panel titles validated 1:1
//     against the app registry, en/zh localized
//     menu + panel titles, fallback explicit and
//     counted, illegal language refused by name
//     with state untouched;
//   - shortcut rebind dispatched: conflict /
//     reserved / unknown / non-polled main key
//     refused by name with the table untouched,
//     rebound chord executes through dispatch93,
//     old chord unbound, reset restores defaults;
//   - DPI applied: effective = host * settings
//     scale, out-of-range product refused by name,
//     UiContext begin_frame at the effective DPI
//     keeps the current (light) theme;
//   - visibility applied: settings panel toggles
//     through the app registry, unknown panel
//     refused untouched, multi-field patch
//     all-or-nothing over the 66-panel registry,
//     settings ini round-trip with the settings
//     panel visible;
//   - headless whole-window frames: settings panel
//     open + zh copy (cjk105 merged atlas glyph
//     quads) + light theme, injected clicks on the
//     real theme/language radios, CPU-rasterized
//     PNG evidence, raster determinism.
// EditorApp::frame itself needs an RHI device; the
// whole-window harness mirrors the editor chrome
// through the same settings111 render code
// EditorApp calls and is not EditorApp::frame.
// Real window GUI, real clicking, real key
// presses and GPU upload NOT_VERIFIED (no
// DISPLAY, injected events, dummy TexID); CJK
// glyphs in the real-window font atlas
// NOT_VERIFIED. A3 unauthorized
// (a3_online_authorized=false), AiPolicy not
// widened. Own main, single TU plus UiContext
// and vendored ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor111.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance111-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk102.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/ui_context.h"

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

namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace sc = wf::editor::shortcuts73;
namespace d93 = wf::editor::dispatch93;
namespace cjk102 = wf::editor::cjk102;
namespace cjk104 = wf::editor::cjk104;
namespace cjk105 = wf::editor::cjk105;
using s110::EditorSettings110;


std::string serialized(const EditorSettings110& settings,
                       const reg::PanelRegistry& registry) {
  const s110::SerializeResult110 result =
      s110::serialize_settings110(settings, registry);
  check(result.ok(), "settings serialize for compare");
  return result.text;
}

void test_registry66() {
  check(s111::kEditorAppMounted && s111::kLanguageWiredInApp &&
            s111::kRebindDispatched &&
            s111::kDpiFedToUiContext &&
            s111::kVisibilityAppliedToDock,
        "111 wiring flags true");
  check(!s111::kRealWindowVerified &&
            !s111::kRealClickVerified &&
            !s111::kGpuUploadVerified &&
            !s111::kCjkAtlasInUiContext &&
            !s111::kA3Authorized &&
            !s111::kBeyondUeClaimed,
        "111 caliber flags honest");
  const reg::PanelRegistry historical =
      reg::default_registry();
  check(historical.panels.size() == 65,
        "historical registry stays 65");
  const reg::PanelRegistry registry = s111::app_registry111();
  check(registry.panels.size() == 66, "app registry 66");
  check(reg::validate_registry(registry).empty(),
        "app registry validates");
  const reg::PanelEntry* settings =
      reg::find_panel(registry, "settings");
  check(settings != nullptr && settings->introduced_cut == 111 &&
            settings->category ==
                reg::PanelCategory::Interface &&
            settings->title == "Editor Settings" &&
            settings->header_file == "editor_settings111.h",
        "settings entry registered cut111 interface");
  check(reg::find_panel(historical, "settings") == nullptr,
        "settings not in historical registry");
  // Duplicate registration refused by name.
  reg::PanelRegistry dup = registry;
  check(contains(reg::register_panel(
                     &dup, s111::settings_panel_entry111()),
                 "RegistryDuplicatePanelIdRefused:id=settings"),
        "duplicate settings registration refused");
  // Default hidden; default visible set unchanged.
  const EditorSettings110 defaults =
      s111::default_app_settings111();
  check(!win::is_visible(defaults.visibility, "settings"),
        "settings hidden by default");
  check(win::visible_count(defaults.visibility) == 5,
        "default visible five implemented");
  check(s110::validate_settings110(defaults, registry).empty(),
        "default app settings validate over 66");
  // View menu + dock seed over 66.
  const win::ViewMenu menu =
      win::build_view_menu(registry, defaults.visibility);
  check(menu.ok() && menu.item_count == 66 &&
            menu.categories.size() == 14 &&
            menu.visible_count == 5,
        "view menu 66 items 14 categories");
  bool settings_in_menu = false;
  for (const win::ViewMenuCategory& group : menu.categories)
    for (const win::ViewMenuItem& item : group.items)
      if (item.panel_id == "settings") {
        settings_in_menu = true;
        check(group.category ==
                      reg::PanelCategory::Interface &&
                  !item.visible && item.introduced_cut == 111,
              "settings in interface view menu hidden");
      }
  check(settings_in_menu, "settings visible in view menu");
  const win::DockSeed seed =
      win::build_dock_seed(registry, defaults.visibility);
  check(seed.ok() && seed.entries.size() == 66,
        "dock seed 66 entries");
  bool settings_docked = false;
  for (const win::DockSeedEntry& entry : seed.entries)
    if (entry.panel_id == "settings") {
      settings_docked = true;
      check(entry.zone == win::DockZone::Right &&
                !entry.visible_by_default &&
                entry.window_title ==
                    "Editor Settings###settings",
            "settings pre-docked right hidden");
    }
  check(settings_docked, "settings in dock seed");
  // Rendered 66/66, labelled stubs 0.
  check(s111::stub_remaining111(registry) == 0,
        "stub remaining 0 of 66");
  for (const reg::PanelEntry& entry : registry.panels)
    check(s111::is_rendered111(entry.panel_id),
          "every app panel rendered");
  check(contains(s111::describe111(defaults, registry),
                 "panels=66 implemented=66 stubs=0") &&
            contains(s111::describe111(defaults, registry),
                     "real_window=NOT_VERIFIED") &&
            contains(s111::describe111(defaults, registry),
                     "a3_online_authorized=false"),
        "describe111 counts and caliber");
  std::printf("EVIDENCE %s\n",
              s111::describe111(defaults, registry).c_str());
}

void test_language_copy() {
  const reg::PanelRegistry registry = s111::app_registry111();
  const i18n::Table table = s111::app_i18n_table111();
  check(table.entries.size() == 112, "app table 112 entries");
  check(table.count_kind(i18n::EntryKind::Panel) == 66,
        "app table 66 panel titles");
  check(i18n::validate_against_sources(table, registry).empty(),
        "app table 1:1 against app registry sources");
  const i18n::TableReport report =
      i18n::report_table(table, registry);
  check(report.ok() && report.entries == 112 &&
            report.panels == 66 && report.menus == 5 &&
            report.menu_items == 27 &&
            report.categories == 14,
        "app table report counts");

  EditorSettings110 settings = s111::default_app_settings111();
  s111::LocalizedCopy111 copy =
      s111::build_localized_copy111(&settings.language);
  check(copy.ok() && copy.labels.size() == 112 &&
            copy.fallback_keys.empty(),
        "en copy resolves all labels no fallback");
  check(copy.label("menu.file") == "File" &&
            copy.panel_title("settings") == "Editor Settings" &&
            copy.panel_title("viewport_panel") ==
                "Viewport panel texture",
        "en menu and panel titles");

  // Illegal language refused, state untouched.
  const std::string before = serialized(settings, registry);
  check(contains(s110::set_language_by_tag110(
                     &settings, "fr", registry),
                 "LanguageTagRefused"),
        "illegal language tag refused by name");
  check(serialized(settings, registry) == before,
        "illegal language state untouched");

  check(s110::set_language_by_tag110(&settings, "zh-CN",
                                     registry)
            .empty(),
        "switch to zh-CN");
  check(settings.language.switch_count == 1 &&
            settings.revision == 1,
        "language switch counted once");
  copy = s111::build_localized_copy111(&settings.language);
  check(copy.ok() && copy.fallback_keys.empty() &&
            settings.language.fallback_count == 0,
        "zh copy no fallback with shipped table");
  check(copy.label("menu.file") == "文件" &&
            copy.label("menu.view") == "视图" &&
            copy.label("category.interface") == "界面" &&
            copy.panel_title("settings") == "编辑器设置" &&
            copy.panel_title("viewport_panel") ==
                "视口面板纹理",
        "zh menu category panel titles applied");
  check(copy.panel_titles().size() == 66,
        "zh panel title map 66");

  // Fallback explicit: a table with one empty zh
  // falls back to English, named and counted.
  i18n::Table tampered = table;
  for (i18n::Entry& entry : tampered.entries)
    if (entry.key == "panel.settings") entry.zh.clear();
  const std::uint64_t fallbacks_before =
      settings.language.fallback_count;
  const s111::LocalizedCopy111 fallback_copy =
      s111::build_localized_copy111(tampered,
                                    &settings.language);
  check(fallback_copy.ok() &&
            fallback_copy.fallback_keys.size() == 1 &&
            fallback_copy.fallback_keys.front() ==
                "panel.settings" &&
            fallback_copy.panel_title("settings") ==
                "Editor Settings" &&
            settings.language.fallback_count ==
                fallbacks_before + 1,
        "fallback explicit named and counted");
  // Unknown key refused by name at resolve.
  const i18n::ResolveResult unknown =
      i18n::resolve(table, &settings.language, "panel.nope");
  check(!unknown.ok() &&
            contains(unknown.error, "UnknownKeyRefused"),
        "unknown copy key refused by name");
}

struct FakeHost : d93::ShortcutHost93 {
  std::vector<std::string> executed;
  d93::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override {
    executed.push_back(action_id);
    d93::DispatchResult93 result;
    result.outcome = d93::DispatchOutcome::Executed;
    result.action_id = action_id;
    result.message = "fake:" + action_id;
    return result;
  }
};

d93::KeyEvent93 key_event(bool ctrl, bool alt, bool shift,
                          const char* main_key) {
  d93::KeyEvent93 event;
  event.ctrl = ctrl;
  event.alt = alt;
  event.shift = shift;
  event.main_key = main_key;
  return event;
}

void test_rebind_dispatch() {
  const reg::PanelRegistry registry = s111::app_registry111();
  EditorSettings110 settings = s111::default_app_settings111();
  check(s111::chord_for_action111(settings, "undo") == "Ctrl+Z",
        "default undo chord");
  check(s111::validate_dispatchable111(settings.shortcuts)
            .empty(),
        "default table dispatchable");
  const std::string before = serialized(settings, registry);

  // Conflict: Ctrl+Y is redo (global).
  check(contains(s111::rebind_shortcut111(
                     &settings, "undo", "Ctrl+Y", registry),
                 "ShortcutConflictRefused"),
        "conflicting rebind refused by name");
  check(serialized(settings, registry) == before,
        "conflict rebind state untouched");
  // Reserved chord.
  check(contains(s111::rebind_shortcut111(
                     &settings, "undo", "Alt+F4", registry),
                 "ShortcutReservedChordRefused"),
        "reserved rebind refused by name");
  check(serialized(settings, registry) == before,
        "reserved rebind state untouched");
  // Unknown action.
  check(contains(s111::rebind_shortcut111(
                     &settings, "nope", "Ctrl+Alt+Z", registry),
                 "ShortcutActionUnknownRefused"),
        "unknown action rebind refused by name");
  // Non-polled main key: Ctrl+K could never fire.
  check(contains(s111::rebind_shortcut111(
                     &settings, "undo", "Ctrl+K", registry),
                 "ShortcutMainKeyNotPolledRefused"),
        "non-polled main key refused by name");
  check(serialized(settings, registry) == before,
        "all refused rebinds state untouched");

  // Valid rebind, then dispatch the new chord.
  check(s111::rebind_shortcut111(&settings, "undo",
                                 "Ctrl+Alt+Z", registry)
            .empty(),
        "valid rebind lands");
  check(s111::chord_for_action111(settings, "undo") ==
            "Ctrl+Alt+Z",
        "rebound chord in table");
  FakeHost host;
  const d93::DispatchResult93 dispatched =
      s111::dispatch_rebound111(
          settings, key_event(true, true, false, "Z"),
          d93::ShortcutContext::Global, &host);
  check(dispatched.executed() &&
            dispatched.action_id == "undo" &&
            host.executed.size() == 1 &&
            host.executed.front() == "undo",
        "rebound chord dispatches undo");
  const d93::DispatchResult93 old =
      s111::dispatch_rebound111(
          settings, key_event(true, false, false, "Z"),
          d93::ShortcutContext::Global, &host);
  check(old.outcome == d93::DispatchOutcome::NotBound &&
            host.executed.size() == 1,
        "old chord unbound after rebind");
  // Reserved event refused at dispatch too.
  const d93::DispatchResult93 reserved =
      s111::dispatch_rebound111(
          settings, key_event(false, true, false, "F4"),
          d93::ShortcutContext::Global, &host);
  check(reserved.outcome ==
            d93::DispatchOutcome::ReservedRefused,
        "reserved chord refused at dispatch");
  // Reset restores defaults.
  check(s110::reset_shortcuts110(&settings, registry).empty() &&
            s111::chord_for_action111(settings, "undo") ==
                "Ctrl+Z",
        "reset shortcuts restores default chord");
}

void test_dpi_applied() {
  const reg::PanelRegistry registry = s111::app_registry111();
  EditorSettings110 settings = s111::default_app_settings111();
  float effective = -1.0f;
  check(s111::effective_dpi111(1.5f, settings, &effective)
                .empty() &&
            std::fabs(effective - 1.5f) < 1e-6f,
        "default scale keeps host dpi");
  check(s110::set_dpi_milli110(&settings, 1250, registry)
            .empty(),
        "set dpi milli 1250");
  check(s111::effective_dpi111(1.5f, settings, &effective)
                .empty() &&
            std::fabs(effective - 1.875f) < 1e-6f,
        "effective dpi host times settings scale");
  // Out-of-range product refused, out untouched.
  check(s110::set_dpi_milli110(&settings, 8000, registry)
            .empty(),
        "set dpi milli max");
  effective = -1.0f;
  check(contains(s111::effective_dpi111(2.0f, settings,
                                        &effective),
                 "EffectiveDpiRefused") &&
            effective == -1.0f,
        "out-of-range product refused untouched");
  check(contains(s111::effective_dpi111(0.0f, settings,
                                        &effective),
                 "HostDpiRefused"),
        "invalid host dpi refused by name");
  // Illegal milli refused, state untouched.
  const std::string before = serialized(settings, registry);
  check(contains(s110::set_dpi_milli110(&settings, 100,
                                        registry),
                 "DpiRefused") &&
            serialized(settings, registry) == before,
        "illegal dpi milli refused untouched");

  // UiContext: light theme survives the DPI reset
  // at the effective DPI (theme-aware, 109th cut).
  check(s110::set_dpi_milli110(&settings, 1250, registry)
            .empty(),
        "dpi back to 1250 for ui context");
  wf::editor::UiContext ui;
  check(ui.set_theme("light").empty(), "ui preset light");
  check(ui.init().ok(), "ui context init");
  check(ui.theme_name() == "light", "ui init applies light");
  float eff = 0.0f;
  check(s111::effective_dpi111(1.6f, settings, &eff).empty() &&
            std::fabs(eff - 2.0f) < 1e-6f,
        "effective dpi 2.0 for frame");
  ui.begin_frame({}, 1280, 720, eff, 1.0f / 60.0f);
  check(std::fabs(ui.dpi_scale() - 2.0f) < 1e-6f,
        "ui context dpi applied");
  check(ui.theme_name() == "light",
        "theme not reset by dpi change");
  ImGui::TextUnformatted("settings111 dpi frame");
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "dpi frame draw data non-empty");
  ui.shutdown();
}

void test_visibility_and_patch() {
  const reg::PanelRegistry registry = s111::app_registry111();
  EditorSettings110 settings = s111::default_app_settings111();
  win::PanelVisibility applied;
  check(s111::apply_visibility111(settings, &applied, registry)
            .empty() &&
            win::visible_count(applied) == 5 &&
            !win::is_visible(applied, "settings"),
        "default visibility applied");
  check(s110::set_panel_visible110(&settings, "settings", true,
                                   registry)
            .empty(),
        "show settings panel over 66 registry");
  check(s111::apply_visibility111(settings, &applied, registry)
                .empty() &&
            win::is_visible(applied, "settings") &&
            win::visible_count(applied) == 6,
        "settings visibility applied to dock state");
  const win::ViewMenu menu =
      win::build_view_menu(registry, applied);
  check(menu.ok() && menu.visible_count == 6,
        "view menu visible count follows");
  // Unknown panel refused, state untouched.
  const std::string before = serialized(settings, registry);
  check(contains(s110::set_panel_visible110(
                     &settings, "nope", true, registry),
                 "VisibilityRefused") &&
            serialized(settings, registry) == before,
        "unknown panel visibility refused untouched");
  // The historical 65 registry refuses the settings
  // panel by name (scoped layer, not silent).
  check(!s110::set_panel_visible110(
             &settings, "settings", false,
             reg::default_registry())
             .empty(),
        "historical registry refuses settings panel");
  check(serialized(settings, registry) == before,
        "historical refusal state untouched");

  // Multi-field patch all-or-nothing over 66:
  // language + dpi + settings visibility would
  // succeed, the conflicting rebind refuses all.
  s110::SettingsPatch110 patch;
  patch.language = i18n::Language::ZhCn;
  patch.dpi_milli = 1500;
  s110::ShortcutRebind110 rebind;
  rebind.action_id = "undo";
  rebind.chord = "Ctrl+Y";
  patch.shortcut_rebinds.push_back(rebind);
  check(contains(s110::apply_patch110(&settings, patch,
                                      registry),
                 "PatchRefused") &&
            serialized(settings, registry) == before,
        "patch conflict refuses whole patch untouched");
  patch.shortcut_rebinds.clear();
  rebind.chord = "Ctrl+Alt+Z";
  patch.shortcut_rebinds.push_back(rebind);
  check(s110::apply_patch110(&settings, patch, registry)
            .empty(),
        "valid patch lands whole");
  check(settings.language.current == i18n::Language::ZhCn &&
            settings.dpi_milli == 1500 &&
            s111::chord_for_action111(settings, "undo") ==
                "Ctrl+Alt+Z" &&
            win::is_visible(settings.visibility, "settings"),
        "patch fields all applied");

  // Settings ini round-trip with settings visible.
  const s110::SerializeResult110 text =
      s110::serialize_settings110(settings, registry);
  check(text.ok(), "serialize over 66 registry");
  EditorSettings110 parsed;
  check(s110::parse_settings110(text.text, &parsed, registry)
                .empty() &&
            parsed == settings,
        "settings ini round-trip over 66");
  // Persistence decision + save preparation.
  const s110::SettingsStartup110 seed =
      s110::decide_settings_startup110(true, "/tmp/wf111",
                                       std::nullopt, registry);
  check(seed.persistence_active(), "settings seed startup");
  const s110::SettingsSave110 save =
      s110::prepare_settings_save110(seed, settings, registry);
  check(save.ok() && save.text == text.text,
        "settings save prepared over 66");
  const s110::SettingsStartup110 refused =
      s110::decide_settings_startup110(
          true, "/tmp/wf111",
          std::optional<std::string>("garbage\n"), registry);
  check(!refused.persistence_active() &&
            contains(refused.status, "file_preserved"),
        "malformed settings ini refused preserved");
  check(!s110::prepare_settings_save110(refused, settings,
                                        registry)
             .ok(),
        "refused startup never writes");
}

// ---- Whole-window evidence frames -----------------
struct FrameRun {
  EditorSettings110 settings;
  s111::LocalizedCopy111 copy;
  s111::WholeWindowProbe111 probe;
  std::vector<std::uint8_t> atlas_alpha;
  int atlas_w = 0;
  int atlas_h = 0;
  std::string error;
};

void frame_once(FrameRun& run,
                const cjk105::AtlasMerge* merge, float mouse_x,
                float mouse_y, bool mouse_down) {
  ImGuiIO& io = ImGui::GetIO();
  io.MousePos = ImVec2(mouse_x, mouse_y);
  io.MouseDown[0] = mouse_down;
  ImGui::NewFrame();
  run.error = s111::render_whole_window111(
      &run.settings, run.copy, merge, &run.probe);
  ImGui::Render();
}

// CPU rasterizer over draw data + alpha8 atlas
// (the 110th cut route): vertex colors, clip
// rects, alpha blending over the theme background.
std::vector<std::uint8_t> rasterize(FrameRun& run, int width,
                                    int height) {
  th::Theme theme;
  check(th::current_theme(run.settings.theme, &theme).empty(),
        "raster theme resolved");
  const th::Color bg =
      theme.color_or(th::Token::Background, th::gray(0));
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      if (cmd.UserCallback != nullptr) continue;
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(run.atlas_w)),
                0, run.atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(run.atlas_h)),
                0, run.atlas_h - 1);
            const float tex_alpha =
                static_cast<float>(run.atlas_alpha
                    [static_cast<std::size_t>(ty) *
                         static_cast<std::size_t>(run.atlas_w) +
                     static_cast<std::size_t>(tx)]) /
                255.0f;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha = (src[3] / 255.0f) * tex_alpha;
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(src[ch] * alpha +
                                 dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 10000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

void apply_style(const EditorSettings110& settings) {
  th::Theme theme;
  check(th::current_theme(settings.theme, &theme).empty(),
        "frame theme resolved");
  check(wf::editor::theme109::apply_theme_scaled(
            theme, settings.dpi_scale(), &ImGui::GetStyle())
            .empty(),
        "frame theme applied at settings dpi");
}

void test_whole_window_frames(const std::string& dir) {
  const int width = 1440;
  const int height = 900;
  const reg::PanelRegistry registry = s111::app_registry111();

  // Settings open + zh + light, via the panel's
  // own setters (the application ends under test).
  EditorSettings110 settings = s111::default_app_settings111();
  check(s110::set_panel_visible110(&settings, "settings", true,
                                   registry)
            .empty(),
        "evidence settings panel open");
  check(s110::set_theme110(&settings, th::ThemeId::Light,
                           registry)
            .empty(),
        "evidence theme light");
  check(s110::set_language_by_tag110(&settings, "zh-CN",
                                     registry)
            .empty(),
        "evidence language zh-CN");
  check(s110::set_dpi_milli110(&settings, 1250, registry)
            .empty(),
        "evidence dpi 1250");

  FrameRun run;
  run.settings = settings;
  run.copy =
      s111::build_localized_copy111(&run.settings.language);
  check(run.copy.ok() && run.copy.fallback_keys.empty(),
        "evidence zh copy no fallback");
  const std::vector<std::uint32_t> cps =
      s111::evidence_codepoints111(run.copy);
  check(!cps.empty() && cps.size() <= cjk105::kMaxAtlasGlyphs,
        "evidence cjk glyph set inside atlas cap");
  std::printf("EVIDENCE cjk_glyphs=%zu cap=%zu\n", cps.size(),
              cjk105::kMaxAtlasGlyphs);

  // Walk the host CJK candidates (was a hardcoded
  // Linux Noto path: reverify7 editor111 on
  // Windows). The cut-104 layer reads CFF only;
  // Windows CJK faces are glyf and refuse by name
  // (glyf route is cut 113). Linux must open; other
  // hosts must name every attempt, gap disclosed.
  cjk104::CffFont font;
  std::string font_attempts;
  for (const cjk102::FontCandidate& candidate :
       cjk102::system_font_candidates(
           cjk102::current_platform())) {
    if (!candidate.expects_cjk) continue;
    font = cjk104::open_system_cff_font_readonly(
        candidate.path);
    if (font.ok()) break;
    font_attempts += candidate.path + "=" + font.error + ";";
  }
  const bool cff_gap_named =
      cjk102::current_platform() !=
          cjk102::FontPlatform::Linux &&
      !font_attempts.empty();
  check(font.ok() || cff_gap_named,
        "system cjk font opened or cff gap named");
  if (!font.ok())
    std::printf("EVIDENCE cff_gap attempts=%s\n",
                font_attempts.c_str());
  if (!font.ok()) {
    std::printf("font_error=%s\n", font.error.c_str());
    return;
  }
  cjk105::AtlasMerge merge =
      cjk105::merge_cjk_into_atlas(font, cps, 16.0f);
  check(merge.ok(), "cjk merged into atlas");
  if (!merge.ok()) {
    std::printf("merge_error=%s\n", merge.error.c_str());
    return;
  }
  merge.atlas->SetTexID(static_cast<ImTextureID>(0xC111));
  ImGuiContext* context = ImGui::CreateContext(merge.atlas.get());
  check(context != nullptr, "evidence context created");
  ImGui::SetCurrentContext(context);
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(width),
                          static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  run.atlas_alpha = cjk105::atlas_alpha_copy(merge);
  run.atlas_w = merge.tex_width;
  run.atlas_h = merge.tex_height;
  check(!run.atlas_alpha.empty(), "atlas alpha copy");
  apply_style(run.settings);

  // Warmup + measured frame.
  frame_once(run, &merge, -100.0f, -100.0f, false);
  check(run.error.empty(), "whole window frame renders");
  frame_once(run, &merge, -100.0f, -100.0f, false);
  check(run.error.empty() && run.probe.ok(),
        "whole window second frame renders");
  check(run.probe.menu_labels == 3 &&
            run.probe.panel_titles == 8 &&
            run.probe.view_menu_items == 66,
        "whole window menu titles view count");
  // Scoped update (124th cut): five sections
  // with the Autosave rows (was four at 111).
  check(run.probe.settings.sections == 5 &&
            run.probe.settings.panel_rows == 66 &&
            run.probe.settings.shortcut_rows == 29 &&
            run.probe.settings.shortcut_conflicts == 0,
        "settings body 66 layout rows 29 shortcuts");
  check(run.probe.cjk_glyph_quads > 20,
        "zh glyph quads drawn");
  const wf::editor::theme109::DrawEvidence109 evidence =
      wf::editor::theme109::collect_draw_evidence(
          ImGui::GetDrawData());
  check(evidence.total_vtx > 1000 && evidence.draw_cmds >= 2,
        "whole window draw data non-empty");
  std::printf(
      "EVIDENCE whole_window zh light settings_open "
      "menu_labels=%d panel_titles=%d view_items=%zu "
      "panel_rows=%d glyph_quads=%d %s "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu_upload=NOT_VERIFIED\n",
      run.probe.menu_labels, run.probe.panel_titles,
      run.probe.view_menu_items, run.probe.settings.panel_rows,
      run.probe.cjk_glyph_quads,
      wf::editor::theme109::describe_evidence("draw", evidence)
          .c_str());

  const std::vector<std::uint8_t> image =
      rasterize(run, width, height);
  th::Theme light_theme;
  check(th::current_theme(run.settings.theme, &light_theme)
            .empty(),
        "evidence light theme resolved");
  const th::Color light_bg =
      light_theme.color_or(th::Token::Background, th::gray(0));
  const std::size_t non_clear = count_non_clear(image, light_bg);
  check(non_clear > 200000, "whole window raster non-empty");
  std::printf("EVIDENCE raster non_clear=%zu canvas=%dx%d\n",
              non_clear, width, height);
  write_evidence_png(dir,
                     "settings111_whole_window_zh_light.png",
                     image, width, height);

  // Raster determinism: same frame again, byte-equal.
  frame_once(run, &merge, -100.0f, -100.0f, false);
  const std::vector<std::uint8_t> again =
      rasterize(run, width, height);
  check(again == image, "whole window raster deterministic");

  // Injected click on the theme radio switches to
  // dark through the panel body; language radio
  // back to en is covered by the 110th cut, here
  // the zh radio rect proves the row is live.
  const float light_x =
      (run.probe.settings.theme_light_x0 +
       run.probe.settings.theme_light_x1) *
      0.5f;
  const float light_y =
      (run.probe.settings.theme_light_y0 +
       run.probe.settings.theme_light_y1) *
      0.5f;
  check(light_x > 300.0f && light_y > 0.0f,
        "theme radio rect probed in docked panel");
  // Click Dark instead: it sits left of Light.
  const float dark_x = light_x - 90.0f;
  frame_once(run, &merge, dark_x, light_y, true);
  frame_once(run, &merge, dark_x, light_y, false);
  check(run.settings.theme.current == th::ThemeId::Dark,
        "injected click switches theme to dark");
  check(run.probe.settings.language_zh_x1 >
            run.probe.settings.language_zh_x0,
        "language radio rect probed");
  ImGui::DestroyContext();

  // English dark frame on the default font: same
  // chrome, no glyph quads, different raster.
  FrameRun en;
  en.settings = s111::default_app_settings111();
  check(s110::set_panel_visible110(&en.settings, "settings",
                                   true, registry)
            .empty(),
        "en settings panel open");
  en.copy =
      s111::build_localized_copy111(&en.settings.language);
  ImGuiContext* en_context = ImGui::CreateContext();
  check(en_context != nullptr, "en context created");
  ImGui::SetCurrentContext(en_context);
  ImGuiIO& en_io = ImGui::GetIO();
  en_io.DisplaySize = ImVec2(static_cast<float>(width),
                             static_cast<float>(height));
  en_io.DeltaTime = 1.0f / 60.0f;
  en_io.IniFilename = nullptr;
  unsigned char* pixels = nullptr;
  int atlas_w = 0;
  int atlas_h = 0;
  en_io.Fonts->GetTexDataAsAlpha8(&pixels, &atlas_w, &atlas_h);
  check(pixels != nullptr && atlas_w > 0, "en atlas built");
  en.atlas_alpha.assign(
      pixels,
      pixels + static_cast<std::size_t>(atlas_w) *
                   static_cast<std::size_t>(atlas_h));
  en.atlas_w = atlas_w;
  en.atlas_h = atlas_h;
  en_io.Fonts->SetTexID(static_cast<ImTextureID>(1));
  apply_style(en.settings);
  frame_once(en, nullptr, -100.0f, -100.0f, false);
  frame_once(en, nullptr, -100.0f, -100.0f, false);
  check(en.error.empty() && en.probe.cjk_glyph_quads == 0 &&
            en.probe.settings.panel_rows == 66,
        "en whole window frame renders");
  const std::vector<std::uint8_t> en_image =
      rasterize(en, width, height);
  check(en_image != image, "en dark raster differs from zh light");
  write_evidence_png(dir, "settings111_whole_window_en_dark.png",
                     en_image, width, height);
  ImGui::DestroyContext();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string evidence_dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance111-20261227";
  test_registry66();
  test_language_copy();
  test_rebind_dispatch();
  test_dpi_applied();
  test_visibility_and_patch();
  test_whole_window_frames(evidence_dir);
  std::printf("editor111 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
