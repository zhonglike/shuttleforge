// 117th cut B group: undo history panel
// registered as the 67th app-registry panel and
// mounted in EditorApp
// (editor_undohistory117.h over the 116 data
// layer). Covers:
//   - registration ripple: historical registry73
//     default stays 65, settings111 app registry
//     stays 66 as scoped, app registry 67 with
//     undo_history (Tools, cut 117), View menu
//     67 items / 14 categories, dock seed 67
//     entries, settings visibility 67 (hidden by
//     default, layout rows 67), i18n app table
//     113 entries / 67 panel titles validating
//     1:1, localized en/zh titles, rendered
//     67/67 stubs 0;
//   - command palette source: catalog 112
//     commands / 67 panels, panel:undo_history
//     open/focus executes to visibility, zh
//     title searchable, 115 mount opens over the
//     67 registry + 113 table;
//   - CJK atlas: every drawn zh codepoint
//     (title + authored body copy) is in the
//     cjk112 merge set and resolves in the live
//     UiContext atlas without fallback;
//   - live timeline adapter: real Commands over
//     a real EditorDocument (create / rename /
//     transaction delete), jump-to, branch
//     retention, save point superseded -- the
//     same adapter EditorApp::execute routes
//     through; empty history is an honest empty
//     state, nothing authored into it;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (menu bar,
//     panel titles, undo history panel open with
//     redo rows + retained branch), injected row
//     click jumps to the tip.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the chrome around the real
// panel body (editor_app.cpp is syntax-checked
// separately); retained branches not
// re-appliable or persisted. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, editor
// document/commands and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor117.cpp
//   src/editor/ui_context.cpp
//   src/editor/document.cpp
//   src/editor/commands.cpp src/editor/id.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance117-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_cmdpalette115.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_undohistory117.h"
#include "weftforge/editor/editor_window75.h"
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

namespace uh = wf::editor::undohistory116;
namespace uh117 = wf::editor::undohistory117;
namespace reg = wf::editor::registry73;
namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace win = wf::editor::window75;
namespace i18n = wf::editor::i18n106;
namespace cp114 = wf::editor::cmdpalette114;
namespace cp115 = wf::editor::cmdpalette115;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

void test_registration_ripple() {
  // Historical scopes stay true as scoped.
  check(reg::default_registry().panels.size() == 65,
        "registry73 default stays 65");
  check(s111::app_registry111().panels.size() == 66 &&
            s111::kAppPanelCount == 66,
        "settings111 app registry stays 66 scoped");
  check(reg::find_panel(s111::app_registry111(),
                        "undo_history") == nullptr,
        "undo_history absent from 111 registry scoped");
  // 118th cut: the gate moved to 118 for the
  // recent files panel; this cut's scoped 67
  // assertions below are unchanged.
  check(reg::kLastCut >= 117, "kLastCut gate at least 117");

  const reg::PanelRegistry registry =
      uh117::app_registry117();
  check(registry.panels.size() == 67 &&
            uh117::kAppPanelCount == 67 &&
            uh117::kRegisteredAsPanel &&
            uh117::kEditorAppMounted,
        "app registry 67 registered mounted");
  const reg::PanelEntry* entry =
      reg::find_panel(registry, "undo_history");
  check(entry != nullptr && entry->title == "Undo History" &&
            entry->category == reg::PanelCategory::Tools &&
            entry->introduced_cut == 117 &&
            entry->header_file ==
                "editor_undohistory117.h",
        "undo_history entry fields");
  check(reg::validate_registry(registry).empty(),
        "67 registry validates");
  // Duplicate registration refused by name.
  reg::PanelRegistry dup = registry;
  check(contains(reg::register_panel(
                     &dup, uh117::undo_history_panel_entry117()),
                 "RegistryDuplicatePanelIdRefused") &&
            dup.panels.size() == 67,
        "duplicate undo_history refused transactional");

  const s110::EditorSettings110 defaults =
      s111::default_app_settings111();
  check(s110::validate_settings110(defaults, registry)
            .empty(),
        "settings validate over 67");
  check(!win::is_visible(defaults.visibility,
                         "undo_history") &&
            win::visible_count(defaults.visibility) == 5,
        "undo_history hidden by default visible 5");
  const win::ViewMenu menu =
      win::build_view_menu(registry, defaults.visibility);
  check(menu.ok() && menu.item_count == 67 &&
            menu.categories.size() == 14,
        "view menu 67 items 14 categories");
  bool in_tools = false;
  for (const win::ViewMenuCategory& group : menu.categories)
    for (const win::ViewMenuItem& item : group.items)
      if (item.panel_id == "undo_history")
        in_tools = group.category == reg::PanelCategory::Tools &&
                   !item.visible &&
                   item.window_title ==
                       "Undo History###undo_history";
  check(in_tools, "view menu undo_history in tools hidden");
  const win::DockSeed seed =
      win::build_dock_seed(registry, defaults.visibility);
  check(seed.ok() && seed.entries.size() == 67 &&
            seed.visible_by_default == 5,
        "dock seed 67 entries visible 5");
  bool seeded = false;
  for (const win::DockSeedEntry& seed_entry : seed.entries)
    if (seed_entry.panel_id == "undo_history")
      seeded = seed_entry.zone == win::DockZone::BottomRight &&
               seed_entry.window_title ==
                   "Undo History###undo_history" &&
               !seed_entry.visible_by_default;
  check(seeded, "dock seed undo_history bottom_right");

  // Settings visibility over 67: toggle on/off.
  s110::EditorSettings110 settings = defaults;
  check(s110::set_panel_visible110(&settings, "undo_history",
                                   true, registry)
                .empty() &&
            win::is_visible(settings.visibility,
                            "undo_history"),
        "settings visibility undo_history on");
  check(s110::set_panel_visible110(&settings, "undo_history",
                                   false, registry)
                .empty() &&
            !win::is_visible(settings.visibility,
                             "undo_history"),
        "settings visibility undo_history off");

  // i18n: 113 entries, 67 panel titles, 1:1.
  const i18n::Table table = uh117::app_i18n_table117();
  check(table.entries.size() == 113 &&
            table.count_kind(i18n::EntryKind::Panel) == 67,
        "i18n 113 entries 67 panel titles");
  const i18n::TableReport report =
      i18n::report_table(table, registry);
  check(report.ok() && report.entries == 113 &&
            report.panels == 67 && report.menus == 5 &&
            report.categories == 14,
        "i18n validates 1:1 over 67");
  i18n::I18nState en_state;
  const s111::LocalizedCopy111 en_copy =
      s111::build_localized_copy111(table, &en_state);
  check(en_copy.ok() &&
            en_copy.panel_title("undo_history") ==
                "Undo History" &&
            en_copy.panel_titles().size() == 67 &&
            en_copy.fallback_keys.empty(),
        "en copy undo title 67 titles no fallback");
  i18n::I18nState zh_state;
  zh_state.current = i18n::Language::ZhCn;
  const s111::LocalizedCopy111 zh_copy =
      s111::build_localized_copy111(table, &zh_state);
  check(zh_copy.ok() &&
            zh_copy.panel_title("undo_history") ==
                "撤销历史" &&
            zh_copy.panel_title("settings") == "编辑器设置" &&
            zh_copy.fallback_keys.empty(),
        "zh copy undo title no fallback");

  // Rendered 67/67, stubs 0; 111 rendered set does
  // not claim the new panel (scoped).
  check(uh117::stub_remaining117(registry) == 0 &&
            uh117::is_rendered117("undo_history") &&
            !s111::is_rendered111("undo_history"),
        "stubs 0 of 67 rendered");
  int rendered = 0;
  for (const reg::PanelEntry& panel : registry.panels)
    if (uh117::is_rendered117(panel.panel_id)) ++rendered;
  check(rendered == 67, "rendered 67 of 67");
  std::printf(
      "EVIDENCE registry panels=%zu view=%zu dock=%zu "
      "i18n_entries=%zu i18n_panels=%zu rendered=%d "
      "stubs=%zu\n",
      registry.panels.size(), menu.item_count,
      seed.entries.size(), table.entries.size(),
      table.count_kind(i18n::EntryKind::Panel), rendered,
      uh117::stub_remaining117(registry));
}

void test_catalog() {
  const cp114::Catalog114 catalog =
      uh117::default_catalog117();
  check(catalog.ok() && catalog.panel_count == 67 &&
            catalog.commands.size() == 112,
        "catalog 112 commands 67 panels");
  const cp114::Command114* command =
      catalog.find("panel:undo_history");
  check(command != nullptr &&
            command->kind == cp114::CommandKind::Panel &&
            command->title_en == "Open panel: Undo History" &&
            command->title_zh == "打开面板：撤销历史" &&
            command->detail == "tools hidden",
        "panel:undo_history command en zh detail");
  // Historical catalog stays 111/66 as scoped.
  const cp114::Catalog114 historical =
      cp114::default_catalog114();
  check(historical.ok() && historical.panel_count == 66 &&
            historical.commands.size() == 111 &&
            historical.find("panel:undo_history") == nullptr,
        "114 catalog stays 111/66 scoped");

  // Execute open/focus through the 114 backend.
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  cp114::Backends114 backends;
  backends.settings = &settings;
  backends.registry = uh117::app_registry117();
  const cp114::ExecuteResult114 opened =
      cp114::execute114(catalog, "panel:undo_history",
                        &backends);
  check(opened.ok() && opened.outcome == "opened" &&
            win::is_visible(settings.visibility,
                            "undo_history"),
        "palette execute opens undo_history");
  const cp114::ExecuteResult114 again =
      cp114::execute114(catalog, "panel:undo_history",
                        &backends);
  check(again.ok() && again.outcome == "already_visible",
        "palette execute already visible named");

  // 115 mount over the 67 registry + 113 table:
  // zh query finds the panel command.
  s110::EditorSettings110 zh_settings =
      s111::default_app_settings111();
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              uh117::app_registry117())
            .empty(),
        "zh settings over 67");
  cp115::Mount115 mount;
  check(cp115::open_mount115(&mount, zh_settings,
                             uh117::app_registry117(),
                             uh117::app_i18n_table117())
            .empty() &&
            mount.catalog.panel_count == 67,
        "mount opens catalog 67 panels");
  check(cp115::route_text115(&mount, "撤销历史").ok() &&
            !mount.state.hits.empty() &&
            mount.state.hits[0].command_id ==
                "panel:undo_history",
        "zh query hits undo_history first");
  std::printf(
      "EVIDENCE catalog commands=%zu panels=%zu "
      "zh_hit=%s\n",
      catalog.commands.size(), catalog.panel_count,
      mount.state.hits.empty()
          ? "<none>"
          : mount.state.hits[0].command_id.c_str());
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(uh117::app_i18n_table117());
  check(codepoints.ok() && codepoints.entries == 113,
        "atlas codepoints over 113 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text : uh117::drawn_zh_copy117()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn zh codepoint in merge set");
  bool authored_covered = true;
  for (const std::string& text :
       i18n::authored_undohistory_zh_copy106()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      authored_covered = false;
    for (std::uint32_t cp : cps)
      if (cp >= 0x80 && !in_merge(cp))
        authored_covered = false;
  }
  check(authored_covered,
        "authored undohistory copy in merge set");
  // The UiContext merge source (default 112 set)
  // carries the same glyphs: title chars were
  // already in the table set, body chars arrive
  // through the authored list.
  const c112::AppCodepoints112 ui_set =
      c112::app_codepoints112();
  check(ui_set.ok() &&
            ui_set.merge_codepoints.size() ==
                codepoints.merge_codepoints.size(),
        "ui merge set same size as 117 set");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);

  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                ui_set.merge_codepoints.size(),
        "ui atlas full merge incl undohistory copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  check(font != nullptr, "ui font present");
  bool glyphs = font != nullptr;
  const char* probe =
      "撤销历史未保存的修改初始状态保存点已被分支取代"
      "保留的分支个条不可跳转状态暂无编辑已保存";
  std::vector<std::uint32_t> cps;
  check(i18n::decode_utf8(probe, &cps).empty(),
        "glyph probe decodes");
  for (std::uint32_t cp : cps)
    if (font != nullptr &&
        font->FindGlyphNoFallback(
            static_cast<ImWchar>(cp)) == nullptr)
      glyphs = false;
  check(glyphs, "undohistory zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}

void test_timeline_adapter() {
  using namespace wf::editor;
  // Honest empty state: nothing authored in.
  uh::History116 empty(uh117::kAppHistoryCapacity);
  const uh::View116 empty_view = empty.view();
  check(empty_view.rows.empty() &&
            empty_view.branch_rows.empty() &&
            empty_view.cursor == 0 && !empty_view.dirty &&
            !empty_view.can_undo && !empty_view.can_redo,
        "empty timeline honest empty state");

  EditorDocument document = EditorDocument::create("Scene");
  uh::History116 history(uh117::kAppHistoryCapacity);
  auto create = std::make_unique<CreateObjectCommand>(
      "Cube", kInvalidObjectId);
  CreateObjectCommand* create_raw = create.get();
  check(uh::execute_command116(&history, std::move(create),
                               &document)
            .ok(),
        "adapter create executes");
  const ObjectId cube = create_raw->created_id();
  check(cube.valid() && document.find(cube) != nullptr &&
            history.cursor() == 1 && history.dirty(),
        "create landed cursor dirty");
  check(uh::execute_command116(
            &history,
            std::make_unique<RenameObjectCommand>(cube, "Box"),
            &document)
            .ok() &&
            document.find(cube)->name == "Box",
        "adapter rename executes");
  history.mark_saved();
  check(!history.dirty() &&
            history.view().rows[1].is_save_point,
        "save point at rename clean");
  // Transaction delete as one entry (the
  // EditorApp delete-selection grouping).
  auto transaction =
      std::make_unique<TransactionCommand>("Delete selection");
  transaction->add(std::make_unique<DeleteObjectCommand>(cube));
  check(uh::execute_command116(&history,
                               std::move(transaction),
                               &document)
            .ok() &&
            document.find(cube) == nullptr &&
            history.total() == 3,
        "transaction delete one entry");
  // Jump back over the delete + rename.
  check(history.jump_to(1).ok() &&
            document.find(cube) != nullptr &&
            document.find(cube)->name == "Cube" &&
            history.dirty(),
        "jump back reverts delete rename");
  // New edit branches: redo suffix retained,
  // save point (at 2) superseded.
  const uh::Result116 branched = uh::execute_command116(
      &history,
      std::make_unique<RenameObjectCommand>(cube, "Crate"),
      &document);
  check(branched.ok() && branched.branch_created &&
            branched.retained_count == 2 &&
            history.branch_count() == 1 &&
            history.retained_count() == 2 &&
            history.save_superseded() && history.dirty(),
        "branch retained save superseded");
  const uh::View116 view = history.view();
  check(view.branch_rows.size() == 2 &&
            view.branch_rows[0].label == "Rename object" &&
            view.branch_rows[1].label == "Delete selection" &&
            view.branch_rows[0].jump_target == -1,
        "branch rows marked not jumpable");
  check(contains(history.jump_to_entry(view.branch_rows[0].seq)
                     .error,
                 "BranchEntryNotJumpableRefused") &&
            document.find(cube)->name == "Crate",
        "branch jump refused document untouched");
  check(contains(history.jump_to(99).error,
                 "JumpTargetOutOfRangeRefused") &&
            history.cursor() == 2,
        "illegal jump refused cursor untouched");
  check(history.jump_to(0).ok() &&
            document.find(cube) == nullptr &&
            history.jump_to(2).ok() &&
            document.find(cube)->name == "Crate",
        "jump initial and back re-applies");
  // Long command label truncates with disclosure,
  // the edit itself still lands.
  const std::string long_name(120, 'x');
  check(uh::execute_command116(
            &history,
            std::make_unique<CreateObjectCommand>(
                long_name, kInvalidObjectId),
            &document)
            .ok() &&
            history.view().rows.back().label.size() == 96 &&
            contains(history.view().rows.back().detail,
                     "label_truncated_from=127"),
        "long label truncated disclosed edit lands");
  std::printf("EVIDENCE %s\n",
              uh117::describe117(history).c_str());
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113 route).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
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
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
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
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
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
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  using namespace wf::editor;
  // Real timeline fixture: create / rename /
  // delete-transaction, save, jump back, branch.
  EditorDocument document = EditorDocument::create("Scene");
  uh::History116 history(uh117::kAppHistoryCapacity);
  auto create = std::make_unique<CreateObjectCommand>(
      "Cube", kInvalidObjectId);
  CreateObjectCommand* create_raw = create.get();
  check(uh::execute_command116(&history, std::move(create),
                               &document)
            .ok(),
        "frame create");
  const ObjectId cube = create_raw->created_id();
  check(uh::execute_command116(
            &history,
            std::make_unique<RenameObjectCommand>(cube, "Box"),
            &document)
            .ok(),
        "frame rename");
  history.mark_saved();
  check(history.jump_to(1).ok(), "frame jump to fork");
  check(uh::execute_command116(
            &history,
            std::make_unique<RenameObjectCommand>(cube,
                                                  "Crate"),
            &document)
            .branch_created,
        "frame branch created");
  check(uh::execute_command116(
            &history,
            std::make_unique<SetVisibilityCommand>(cube, true,
                                                   false),
            &document)
            .ok() &&
            history.jump_to(2).ok(),
        "frame tip then mid redo row present");

  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
  };
  const auto render_whole =
      [&](const s110::EditorSettings110& settings,
          uh117::WholeWindowProbe117* probe) {
        i18n::I18nState state = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                uh117::app_i18n_table117(), &state);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            uh117::render_whole_window117(&history, settings,
                                          copy, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };

  // Settings layout rows over 67 (separate frame,
  // not captured).
  {
    s110::EditorSettings110 settings =
        s111::default_app_settings111();
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    s110::SettingsPanelProbe110 settings_probe;
    bool open = true;
    const std::string error =
        s111::render_settings_window111(
            &settings, &settings_probe, "Editor Settings",
            nullptr, &open, uh117::app_registry117());
    check(error.empty() &&
              settings_probe.panel_rows == 67,
          "settings layout rows 67");
    (void)ui.end_frame();
  }

  // EN whole window, undo history open mid-timeline.
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  check(s110::set_panel_visible110(
            &en_settings, "undo_history", true,
            uh117::app_registry117())
            .empty(),
        "en settings undo visible");
  uh117::WholeWindowProbe117 en_probe;
  check(render_whole(en_settings, &en_probe).empty(),
        "en whole window renders");
  check(en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 7 &&
            en_probe.view_menu_items == 67 &&
            en_probe.dock_seed_entries == 67 &&
            en_probe.history.rows_drawn == 3 &&
            en_probe.history.applied_rows == 2 &&
            en_probe.history.redo_rows == 1 &&
            en_probe.history.branch_rows_drawn == 1 &&
            en_probe.history.current_rows == 1,
        "en probe menu titles rows branch");
  capture("undohistory117_en_whole.png");

  // Injected click on the tip row (jump 3).
  const uh::RowRect116 tip = en_probe.history.row_rects.back();
  check(tip.jump_target == 3, "tip row jump target 3");
  const float cx = (tip.x0 + tip.x1) * 0.5f;
  const float cy = (tip.y0 + tip.y1) * 0.5f;
  for (int step = 0; step < 3; ++step) {
    std::vector<wf::WindowEvent> events;
    wf::WindowEvent move;
    move.type = wf::WindowEventType::MouseMoved;
    move.mouse_x = cx;
    move.mouse_y = cy;
    events.push_back(move);
    if (step == 1) {
      wf::WindowEvent press;
      press.type = wf::WindowEventType::MouseButtonPressed;
      press.button = wf::MouseButton::Left;
      press.mouse_x = cx;
      press.mouse_y = cy;
      events.push_back(press);
    }
    if (step == 2) {
      wf::WindowEvent release;
      release.type = wf::WindowEventType::MouseButtonReleased;
      release.button = wf::MouseButton::Left;
      release.mouse_x = cx;
      release.mouse_y = cy;
      events.push_back(release);
    }
    ui.begin_frame(events, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height), 1.0f,
                   1.0f / 60.0f);
    i18n::I18nState state = en_settings.language;
    const s111::LocalizedCopy111 copy =
        s111::build_localized_copy111(
            uh117::app_i18n_table117(), &state);
    uh117::WholeWindowProbe117 click_probe;
    (void)uh117::render_whole_window117(
        &history, en_settings, copy, &click_probe);
    (void)ui.end_frame();
  }
  check(history.cursor() == 3 &&
            document.find(cube) != nullptr &&
            document.find(cube)->hidden,
        "injected row click jumps to tip document applied");
  std::printf("EVIDENCE click jump_target=3 cursor=%zu "
              "status=%s\n",
              history.cursor(), history.last_status().c_str());

  // ZH whole window at the tip, zh title + body.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              uh117::app_registry117())
            .empty(),
        "zh settings");
  uh117::WholeWindowProbe117 zh_probe;
  check(render_whole(zh_settings, &zh_probe).empty(),
        "zh whole window renders");
  check(zh_probe.view_menu_items == 67 &&
            zh_probe.history.rows_drawn == 3 &&
            zh_probe.history.applied_rows == 3 &&
            zh_probe.history.redo_rows == 0 &&
            zh_probe.history.branch_rows_drawn == 1,
        "zh probe rows branch");
  capture("undohistory117_zh_whole.png");
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance117-20261227";
  test_registration_ripple();
  test_catalog();
  test_atlas();
  test_timeline_adapter();
  test_frames(dir);
  std::printf("editor117 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
