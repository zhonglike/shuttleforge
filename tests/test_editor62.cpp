// Sixty-second cut B group: editor step 12 data layers --
// UI editor data (canvas scale modes, anchor min/max +
// pivot + offset validation, widget tree add/update/
// move/remove with cycle and depth refusal, framework
// UiAnchorLayout adaptation, deterministic resolve,
// wf::ui::Node tree export), localization panel data
// (locale/key shape, placeholder defect + mismatch
// detection via wf::l10n, plural-form completeness,
// missing/extra report, coverage, deterministic export
// manifest + digest with incomplete gate, runtime
// StringTable fill), AI assistant panel data (offline
// zh/en keyword intent parsing into an unexecuted
// confirmation plan, ambiguity named as clarification,
// A3 online permanently refused AiOnlineDenied).
// Own main, single TU, header-only. Real-window GUI /
// real UI runtime / real locale presentation / real
// scene execution NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor62.cpp -o /tmp/t62editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_ai_assist62.h"
#include "weftforge/editor/editor_localization62.h"
#include "weftforge/editor/editor_ui62.h"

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
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- UI ------------------------------------------------------------
namespace ui = wf::editor::ui62;

ui::Widget widget(const std::string& id,
                  const std::string& parent,
                  ui::WidgetKind kind) {
  ui::Widget entry;
  entry.id = id;
  entry.parent_id = parent;
  entry.kind = kind;
  return entry;
}
ui::UiPanel sample_ui_panel() {
  ui::UiPanel panel;
  ui::Widget hud = widget("hud", "", ui::WidgetKind::Box);
  hud.anchor_max_x = 1.0f;
  hud.anchor_max_y = 1.0f;
  hud.offset_max_x = 0.0f;
  hud.offset_max_y = 0.0f;
  (void)ui::add_widget(&panel, hud);
  ui::Widget title = widget("title", "hud", ui::WidgetKind::Text);
  title.text = "开始游戏";
  title.anchor_min_x = 0.5f;
  title.anchor_max_x = 0.5f;
  title.offset_min_x = -100.0f;
  title.offset_max_x = 100.0f;
  title.offset_min_y = 20.0f;
  title.offset_max_y = 60.0f;
  (void)ui::add_widget(&panel, title);
  ui::Widget start =
      widget("start-btn", "hud", ui::WidgetKind::Button);
  start.text = "Start";
  start.anchor_min_x = 0.5f;
  start.anchor_max_x = 0.5f;
  start.anchor_min_y = 1.0f;
  start.anchor_max_y = 1.0f;
  start.offset_min_x = -80.0f;
  start.offset_max_x = 80.0f;
  start.offset_min_y = -100.0f;
  start.offset_max_y = -40.0f;
  (void)ui::add_widget(&panel, start);
  return panel;
}

void test_canvas_validation() {
  ui::Canvas canvas;
  check(ui::validate_canvas(canvas).empty(), "canvas default ok");
  canvas.design_w = 0.0f;
  check(contains(ui::validate_canvas(canvas),
                 "UiCanvasDesignWidthInvalid"),
        "canvas zero width named");
  canvas = ui::Canvas{};
  canvas.design_h = kNan;
  check(contains(ui::validate_canvas(canvas),
                 "UiCanvasDesignHeightInvalid"),
        "canvas nan height named");
  canvas = ui::Canvas{};
  canvas.reference_w = 99999.0f;
  check(contains(ui::validate_canvas(canvas),
                 "UiCanvasReferenceWidthInvalid"),
        "canvas reference too large named");
  canvas = ui::Canvas{};
  canvas.match = 1.5f;
  check(contains(ui::validate_canvas(canvas),
                 "UiCanvasMatchOutOfRange"),
        "canvas match range named");
  canvas = ui::Canvas{};
  canvas.id = "bad id!";
  check(contains(ui::validate_canvas(canvas),
                 "UiCanvasIdInvalid"),
        "canvas id named");
  check(std::string(ui::scale_mode_name(
            ui::ScaleMode::ScaleWithSize)) == "scale-with-size",
        "scale mode name");
}

void test_widget_validation() {
  ui::Widget entry = widget("w1", "", ui::WidgetKind::Box);
  check(ui::validate_widget(entry).empty(), "widget default ok");
  entry.anchor_min_x = -0.1f;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetFractionOutOfRange") &&
            contains(ui::validate_widget(entry), "anchor_min_x"),
        "anchor below range named with field");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.pivot_y = 1.2f;
  check(contains(ui::validate_widget(entry), "pivot_y"),
        "pivot above range named");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.anchor_min_x = 0.8f;
  entry.anchor_max_x = 0.2f;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetAnchorInvertedX"),
        "anchor inverted x named");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.anchor_min_y = 0.9f;
  entry.anchor_max_y = 0.1f;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetAnchorInvertedY"),
        "anchor inverted y named");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.offset_max_x = kInf;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetOffsetOutOfRange"),
        "offset inf named");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.min_w = -5.0f;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetMinWidthInvalid"),
        "min width named");
  entry = widget("w1", "w1", ui::WidgetKind::Box);
  check(contains(ui::validate_widget(entry),
                 "UiWidgetParentSelf"),
        "parent self named");
  entry = widget("w1", "", ui::WidgetKind::Box);
  entry.text = "hello";
  check(contains(ui::validate_widget(entry),
                 "UiWidgetTextOnNonTextKind"),
        "text on box named");
  entry = widget("w1", "", ui::WidgetKind::Text);
  entry.font_size = 2.0f;
  check(contains(ui::validate_widget(entry),
                 "UiWidgetFontSizeOutOfRange"),
        "font size named");
  entry = widget("w1", "", ui::WidgetKind::Image);
  check(contains(ui::validate_widget(entry),
                 "UiWidgetImageIdInvalid"),
        "image without id named");
  entry.image_id = "icon.start";
  check(ui::validate_widget(entry).empty(), "image with id ok");
  entry = widget("w1", "", ui::WidgetKind::Button);
  entry.image_id = "icon.start";
  check(contains(ui::validate_widget(entry),
                 "UiWidgetImageOnNonImageKind"),
        "image id on button named");
  check(ui::to_node_kind(ui::WidgetKind::FlexColumn) ==
            wf::ui::NodeKind::FlexColumn,
        "kind maps to runtime NodeKind");
  check(ui::kind_is_container(ui::WidgetKind::Scroll) &&
            !ui::kind_is_container(ui::WidgetKind::Button),
        "container kinds");
}

void test_ui_panel_transactions() {
  ui::UiPanel panel = sample_ui_panel();
  check(ui::validate_panel(panel).empty(), "sample panel valid");
  check(panel.widgets.size() == 3, "sample widget count");
  const ui::UiPanel before = panel;
  check(contains(ui::add_widget(
                     &panel,
                     widget("title", "hud", ui::WidgetKind::Text)),
                 "UiWidgetIdDuplicate"),
        "duplicate id named");
  check(panel == before, "refused add leaves panel untouched");
  check(contains(ui::add_widget(&panel, widget("orphan", "nope",
                                               ui::WidgetKind::Box)),
                 "UiWidgetParentUnknown"),
        "unknown parent named");
  check(contains(ui::add_widget(
                     &panel,
                     widget("kid", "title", ui::WidgetKind::Box)),
                 "UiWidgetParentNotContainer"),
        "child under leaf named");
  check(panel == before, "refused adds leave panel untouched");
  ui::Widget renamed = *panel.find_widget("title");
  renamed.text = "继续游戏";
  check(ui::update_widget(&panel, renamed).empty(),
        "update text ok");
  check(panel.find_widget("title")->text == "继续游戏",
        "update applied");
  ui::Widget reparent = *panel.find_widget("title");
  reparent.parent_id = "";
  check(contains(ui::update_widget(&panel, reparent),
                 "UiWidgetUpdateReparent"),
        "update reparent named");
  check(contains(ui::update_widget(
                     &panel, widget("ghost", "", ui::WidgetKind::Box)),
                 "UiWidgetUnknown"),
        "update unknown named");
  check(contains(ui::remove_widget(&panel, "hud"),
                 "UiWidgetHasChildren"),
        "remove with children named");
  check(contains(ui::remove_widget(&panel, "ghost"),
                 "UiWidgetUnknown"),
        "remove unknown named");
  check(ui::remove_widget(&panel, "start-btn").empty(),
        "remove leaf ok");
  std::size_t removed = 0;
  check(ui::remove_subtree(&panel, "hud", &removed).empty() &&
            removed == 2 && panel.widgets.empty(),
        "remove subtree cascades with count");
}

void test_ui_move_and_depth() {
  ui::UiPanel panel;
  (void)ui::add_widget(&panel, widget("a", "", ui::WidgetKind::Box));
  (void)ui::add_widget(&panel, widget("b", "a", ui::WidgetKind::Box));
  (void)ui::add_widget(&panel, widget("c", "b", ui::WidgetKind::Box));
  (void)ui::add_widget(&panel, widget("d", "", ui::WidgetKind::Box));
  const ui::UiPanel before = panel;
  check(contains(ui::move_widget(&panel, "a", "c", 0),
                 "UiWidgetMoveCycle"),
        "move under descendant cycle named");
  check(contains(ui::move_widget(&panel, "a", "a", 0),
                 "UiWidgetMoveCycle"),
        "move under self cycle named");
  check(panel == before, "refused moves leave panel untouched");
  check(contains(ui::move_widget(&panel, "d", "", 5),
                 "UiWidgetMoveIndexOutOfRange"),
        "move index named");
  check(contains(ui::move_widget(&panel, "ghost", "", 0),
                 "UiWidgetUnknown"),
        "move unknown named");
  check(ui::move_widget(&panel, "d", "", 0).empty(),
        "move to front ok");
  check(panel.children_of("").front()->id == "d",
        "sibling order applied");
  check(ui::move_widget(&panel, "c", "d", 0).empty(),
        "reparent ok");
  check(panel.find_widget("c")->parent_id == "d",
        "reparent applied");
  check(ui::max_depth(panel) == 2, "max depth after moves");
  // Depth cap: chain of containers to the limit, one
  // more level refused by name.
  ui::UiPanel deep;
  std::string parent;
  bool chain_ok = true;
  for (std::size_t i = 0; i < ui::kMaxDepth; ++i) {
    const std::string id = "n" + std::to_string(i);
    chain_ok = chain_ok &&
               ui::add_widget(&deep,
                              widget(id, parent,
                                     ui::WidgetKind::Box))
                   .empty();
    parent = id;
  }
  check(chain_ok, "depth at cap accepted");
  check(contains(ui::add_widget(&deep,
                                widget("too-deep", parent,
                                       ui::WidgetKind::Box)),
                 "UiWidgetDepthExceeded"),
        "depth beyond cap named");
  // Hand-built cycle (bypassing transactions) is
  // caught by whole-panel validation.
  ui::UiPanel cyclic;
  cyclic.widgets.push_back(widget("x", "y", ui::WidgetKind::Box));
  cyclic.widgets.push_back(widget("y", "x", ui::WidgetKind::Box));
  check(contains(ui::validate_panel(cyclic),
                 "UiWidgetDepthExceeded"),
        "hand-built cycle named");
}

void test_ui_resolve_and_export() {
  ui::UiPanel panel = sample_ui_panel();
  const ui::ResolveAllResult resolved =
      ui::resolve_all(panel, 1920.0f, 1080.0f);
  check(resolved.ok(), "resolve sample ok");
  check(near(resolved.ui_scale, 1.0), "scale 1 at reference");
  const wf::framework::UiRect* hud = resolved.find("hud");
  check(hud != nullptr && near(hud->w, 1920) && near(hud->h, 1080),
        "hud stretches to canvas");
  const wf::framework::UiRect* title = resolved.find("title");
  check(title != nullptr && near(title->x, 860) &&
            near(title->w, 200) && near(title->y, 20),
        "title anchored center-top");
  const wf::framework::UiRect* start = resolved.find("start-btn");
  check(start != nullptr && near(start->y, 980) &&
            near(start->h, 60),
        "start anchored bottom");
  check(resolved.rects.size() == 3 &&
            resolved.rects[0].first == "hud",
        "resolve pre-order parent first");
  // Framework adaptation is an exact field copy.
  const wf::framework::UiAnchorLayout anchor =
      ui::to_framework_anchor(*panel.find_widget("title"));
  check(near(anchor.anchor_min_x, 0.5) &&
            near(anchor.offset_min_x, -100) &&
            near(anchor.offset_max_y, 60),
        "framework anchor copy exact");
  const auto pivot = ui::pivot_point(*panel.find_widget("title"),
                                     *title);
  check(near(pivot.first, 960) && near(pivot.second, 40),
        "pivot point center");
  // Half-size viewport with match=0.5 scales offsets.
  const ui::ResolveAllResult half =
      ui::resolve_all(panel, 960.0f, 540.0f);
  check(half.ok() && near(half.ui_scale, 0.5),
        "scale-with-size halves");
  check(near(half.find("title")->w, 100), "scaled title width");
  // ConstantPixel ignores viewport size for offsets.
  ui::Canvas constant = panel.canvas;
  constant.scale_mode = ui::ScaleMode::ConstantPixel;
  check(ui::set_canvas(&panel, constant).empty(),
        "set canvas ok");
  const ui::ResolveAllResult unscaled =
      ui::resolve_all(panel, 960.0f, 540.0f);
  check(near(unscaled.ui_scale, 1.0) &&
            near(unscaled.find("title")->w, 200),
        "constant pixel keeps offsets");
  check(contains(ui::resolve_all(panel, 0.0f, 540.0f).error,
                 "UiResolveViewportInvalid"),
        "bad viewport named");
  // Negative resolved size refused, not floored.
  ui::Widget bad = widget("bad", "", ui::WidgetKind::Box);
  bad.offset_min_x = 200.0f;
  bad.offset_max_x = 100.0f;
  check(contains(ui::resolve_widget(
                     bad, wf::framework::UiRect{0, 0, 800, 600},
                     1.0f)
                     .error,
                 "UiResolvedSizeNegative"),
        "negative resolved size named");
  check(contains(ui::resolve_widget(
                     bad, wf::framework::UiRect{0, 0, 800, 600},
                     0.0f)
                     .error,
                 "UiResolveScaleInvalid"),
        "zero scale named");
  // min_w floors a non-negative raw size.
  ui::Widget floored = widget("f", "", ui::WidgetKind::Box);
  floored.offset_max_x = 10.0f;
  floored.min_w = 48.0f;
  const ui::ResolveResult floored_rect = ui::resolve_widget(
      floored, wf::framework::UiRect{0, 0, 800, 600}, 1.0f);
  check(floored_rect.ok() && near(floored_rect.rect.w, 48),
        "min width floors size");
  // Runtime node tree export.
  const ui::NodeExportResult exported =
      ui::export_node_tree(sample_ui_panel(), 1920.0f, 1080.0f);
  check(exported.ok(), "node export ok");
  check(exported.root.id == "canvas" &&
            exported.root.children.size() == 1 &&
            exported.root.children[0].children.size() == 2,
        "node tree shape");
  check(exported.root.children[0].children[1].kind ==
                wf::ui::NodeKind::Button &&
            exported.root.children[0].children[1].text == "Start",
        "node kind and text carried");
  check(near(exported.root.children[0].children[0].style.width,
             200),
        "node resolved width carried");
  check(contains(ui::describe_panel(sample_ui_panel()),
                 "NOT_VERIFIED") &&
            contains(ui::describe_panel(sample_ui_panel()),
                     "widgets=3"),
        "ui describe carries NOT_VERIFIED");
  check(!ui::kRealWindowVerified &&
            !ui::kRealUiRuntimeVerified,
        "ui verified flags false");
}

// ---- localization ----------------------------------------------------
namespace loc = wf::editor::l10n62;

loc::LocEntry plain(const std::string& locale,
                    const std::string& key,
                    const std::string& text) {
  loc::LocEntry entry;
  entry.locale = locale;
  entry.key = key;
  entry.text = text;
  return entry;
}
loc::LocPanel sample_loc_panel() {
  loc::LocPanel panel;
  panel.locales = {"en", "zh-CN"};
  (void)loc::add_entry(&panel, plain("en", "menu.start", "Start"));
  (void)loc::add_entry(&panel, plain("zh-CN", "menu.start", "开始"));
  (void)loc::add_entry(
      &panel, plain("en", "hud.score", "Score {0} / {1}"));
  (void)loc::add_entry(
      &panel, plain("zh-CN", "hud.score", "分数 {0} / {1}"));
  loc::LocEntry en_items;
  en_items.locale = "en";
  en_items.key = "inventory.items";
  en_items.is_plural = true;
  en_items.forms = {{"one", "{0} item"}, {"other", "{0} items"}};
  (void)loc::add_entry(&panel, en_items);
  loc::LocEntry zh_items;
  zh_items.locale = "zh-CN";
  zh_items.key = "inventory.items";
  zh_items.is_plural = true;
  zh_items.forms = {{"other", "{0} 件物品"}};
  (void)loc::add_entry(&panel, zh_items);
  return panel;
}

void test_loc_validation() {
  check(loc::validate_entry(plain("en", "menu.start", "Start"))
            .empty(),
        "plain entry ok");
  check(contains(loc::validate_entry(
                     plain("EN", "menu.start", "Start")),
                 "LocLocaleInvalid"),
        "uppercase language named");
  check(contains(loc::validate_entry(
                     plain("zh-cn", "menu.start", "开始")),
                 "LocLocaleInvalid"),
        "lowercase region named");
  check(loc::validate_entry(plain("zh-CN", "menu.start", "开始"))
            .empty(),
        "zh-CN ok");
  check(contains(loc::validate_entry(
                     plain("en", "Menu.Start", "Start")),
                 "LocKeyInvalid"),
        "uppercase key named");
  check(contains(loc::validate_entry(
                     plain("en", "menu..start", "Start")),
                 "LocKeyInvalid"),
        "empty key segment named");
  check(contains(loc::validate_entry(plain("en", "menu.start", "")),
                 "LocTextEmpty"),
        "empty text named");
  check(contains(loc::validate_entry(
                     plain("en", "hud.score", "Score {0")),
                 "LocPlaceholderInvalid"),
        "unbalanced brace named");
  check(contains(loc::validate_entry(
                     plain("en", "hud.score", "Score {x}")),
                 "malformed_placeholder"),
        "non-numeric placeholder named");
  check(contains(loc::validate_entry(
                     plain("en", "hud.score", "Score {1}")),
                 "placeholder_not_contiguous"),
        "non-contiguous placeholder named");
  check(contains(loc::validate_entry(
                     plain("en", "hud.score", "Score }")),
                 "unbalanced_close_brace"),
        "stray close brace named");
  loc::LocEntry plural;
  plural.locale = "en";
  plural.key = "inventory.items";
  plural.is_plural = true;
  plural.forms = {{"one", "{0} item"}};
  check(contains(loc::validate_entry(plural),
                 "LocPluralOtherMissing"),
        "plural other missing named");
  plural.forms = {{"other", "{0} items"}};
  check(contains(loc::validate_entry(plural),
                 "LocPluralCategoryMissing"),
        "en plural one missing named");
  plural.forms = {{"one", "{0} item"},
                  {"other", "{0} items"},
                  {"few", "{0} items"}};
  check(contains(loc::validate_entry(plural),
                 "LocPluralCategoryUnreachable"),
        "en plural few unreachable named");
  plural.forms = {{"one", "{0} item"},
                  {"other", "{0} items"},
                  {"bogus", "{0} items"}};
  check(contains(loc::validate_entry(plural),
                 "LocPluralCategoryInvalid"),
        "plural bogus category named");
  plural.locale = "zh-CN";
  plural.forms = {{"one", "{0} 件"}, {"other", "{0} 件"}};
  check(contains(loc::validate_entry(plural),
                 "LocPluralCategoryUnreachable"),
        "zh plural one unreachable named");
  plural.forms = {{"other", "{0} 件"}};
  check(loc::validate_entry(plural).empty(), "zh plural ok");
  loc::LocEntry mixed = plain("en", "menu.start", "Start");
  mixed.forms = {{"other", "Start"}};
  check(contains(loc::validate_entry(mixed),
                 "LocFormsOnPlainEntry"),
        "forms on plain named");
}

void test_loc_panel_transactions() {
  loc::LocPanel panel = sample_loc_panel();
  check(loc::validate_panel(panel).empty(), "sample loc valid");
  const loc::LocPanel before = panel;
  check(contains(loc::add_entry(
                     &panel, plain("en", "menu.start", "Go")),
                 "LocEntryDuplicate"),
        "duplicate entry named");
  check(panel == before, "refused add leaves panel untouched");
  check(contains(loc::add_entry(
                     &panel, plain("fr", "menu.start", "Commencer")),
                 "LocEntryLocaleNotListed"),
        "unlisted locale entry named");
  check(contains(loc::add_locale(&panel, "en"),
                 "LocLocaleDuplicate"),
        "duplicate locale named");
  check(loc::add_locale(&panel, "ja").empty(), "add locale ok");
  check(contains(loc::remove_locale(&panel, "en"),
                 "LocLocaleIsReference"),
        "remove reference named");
  check(contains(loc::remove_locale(&panel, "zh-CN"),
                 "LocLocaleHasEntries"),
        "remove locale with entries named");
  check(loc::remove_locale(&panel, "ja").empty(),
        "remove empty locale ok");
  check(contains(loc::remove_locale(&panel, "ja"),
                 "LocLocaleUnknown"),
        "remove unknown locale named");
  check(contains(loc::update_entry(
                     &panel, plain("en", "menu.quit", "Quit")),
                 "LocEntryUnknown"),
        "update unknown named");
  check(loc::update_entry(&panel, plain("en", "menu.start", "Play"))
            .empty(),
        "update entry ok");
  check(panel.find_entry("en", "menu.start")->text == "Play",
        "update applied");
  check(contains(loc::remove_entry(&panel, "en", "menu.quit"),
                 "LocEntryUnknown"),
        "remove unknown entry named");
  // Plural/plain disagreement with the reference.
  loc::LocPanel mismatch;
  mismatch.locales = {"en", "zh-CN"};
  (void)loc::add_entry(&mismatch, plain("en", "a.b", "Hi"));
  loc::LocEntry zh_plural;
  zh_plural.locale = "zh-CN";
  zh_plural.key = "a.b";
  zh_plural.is_plural = true;
  zh_plural.forms = {{"other", "你好"}};
  check(contains(loc::add_entry(&mismatch, zh_plural),
                 "LocPluralKindMismatch"),
        "plural kind mismatch named");
  check(contains(loc::set_reference_locale(&panel, "fr"),
                 "LocLocaleUnknown"),
        "set reference unknown named");
}

void test_loc_report_and_export() {
  loc::LocPanel panel = sample_loc_panel();
  const loc::LocReport complete = loc::report(panel);
  check(complete.ok() && complete.complete(),
        "sample report complete");
  check(complete.reference_keys == 3, "reference key count");
  const std::vector<loc::LocaleCoverage> rows =
      loc::coverage(panel);
  check(rows.size() == 2 && rows[0].locale == "en" &&
            rows[1].coverage_basis_points == 10000,
        "coverage full sorted");
  const loc::ExportResult exported =
      loc::export_manifest(panel, false);
  check(exported.ok() && exported.digest.size() == 16,
        "export manifest with digest");
  check(contains(exported.text, "locale zh-CN translated=3/3"),
        "manifest coverage line");
  check(contains(exported.text,
                 "entry en inventory.items#one"),
        "manifest plural line");
  // Insertion order does not change the digest.
  loc::LocPanel shuffled;
  shuffled.locales = {"zh-CN", "en"};
  std::vector<loc::LocEntry> entries = panel.entries;
  for (auto it = entries.rbegin(); it != entries.rend(); ++it)
    (void)loc::add_entry(&shuffled, *it);
  check(loc::export_manifest(shuffled, false).digest ==
            exported.digest,
        "digest insertion-order independent");
  // Missing translation + placeholder mismatch + extra.
  (void)loc::remove_entry(&panel, "zh-CN", "menu.start");
  (void)loc::update_entry(
      &panel, plain("zh-CN", "hud.score", "分数 {0}"));
  (void)loc::add_entry(&panel, plain("zh-CN", "extra.only", "多余"));
  const loc::LocReport broken = loc::report(panel);
  check(broken.missing.size() == 1 &&
            broken.missing[0].key == "menu.start",
        "missing translation reported");
  check(broken.placeholder_mismatches.size() == 1 &&
            broken.placeholder_mismatches[0].expected.size() == 2 &&
            broken.placeholder_mismatches[0].actual.size() == 1,
        "placeholder mismatch reported with sets");
  check(broken.extra.size() == 1 &&
            broken.extra[0].key == "extra.only",
        "extra key reported");
  check(!broken.complete(), "broken report not complete");
  check(contains(loc::export_manifest(panel, false).error,
                 "LocExportIncomplete"),
        "incomplete export refused by name");
  const loc::ExportResult partial =
      loc::export_manifest(panel, true);
  check(partial.ok() && partial.missing == 1 &&
            contains(partial.text, "incomplete_allowed=true"),
        "incomplete export allowed explicitly and labeled");
  check(loc::coverage(panel)[1].coverage_basis_points == 6666,
        "coverage basis points floor");
  // Empty reference refused.
  loc::LocPanel empty;
  empty.locales = {"en"};
  check(contains(loc::export_manifest(empty, true).error,
                 "LocExportNoReferenceKeys"),
        "empty reference export named");
  check(contains(loc::describe_panel(sample_loc_panel()),
                 "NOT_VERIFIED"),
        "loc describe carries NOT_VERIFIED");
  check(!loc::kRealWindowVerified &&
            !loc::kRealLocalePresentationVerified,
        "loc verified flags false");
}

void test_loc_string_table_adapter() {
  loc::LocPanel panel = sample_loc_panel();
  loc::StringTableResult built = loc::to_string_table(panel);
  check(built.ok(), "string table fill ok");
  check(built.table.get("zh-CN", "menu.start") == "开始",
        "runtime lookup zh");
  check(built.table.get("fr", "menu.start") == "Start",
        "runtime fallback to en");
  check(built.table.get_plural("en", "inventory.items", 1) ==
            "{0} item",
        "runtime plural one");
  check(built.table.get_plural("en", "inventory.items", 5) ==
            "{0} items",
        "runtime plural other");
  check(built.table.get_plural("zh-CN", "inventory.items", 1) ==
            "{0} 件物品",
        "runtime plural zh other");
  check(wf::l10n::plural_category("en", 1) == "one" &&
            wf::l10n::plural_category("zh-CN", 1) == "other",
        "runtime plural category reused");
  loc::LocPanel invalid;
  invalid.locales = {"zh-CN"};
  check(contains(loc::to_string_table(invalid).error,
                 "LocReferenceLocaleNotListed"),
        "invalid panel table fill named");
}

// ---- AI assist ---------------------------------------------------------
namespace ai = wf::editor::ai62;

std::vector<ai::SceneObjectRef> catalog() {
  return {{"obj-1", "箱子", "cube"},
          {"obj-2", "主灯", "light"},
          {"obj-3", "大树", "tree"}};
}

void test_ai_create_parse() {
  const ai::IntentPlan plan =
      ai::parse_intent("创建一个立方体", catalog());
  check(plan.ok() && plan.intents.size() == 1, "create zh ok");
  check(plan.intents[0].kind == ai::IntentKind::Create &&
            plan.intents[0].object_type == "cube" &&
            plan.intents[0].count == 1,
        "create cube intent");
  check(plan.requires_confirmation && !plan.executed &&
            !plan.a3_online_authorized,
        "plan awaiting confirmation unexecuted");
  const ai::IntentPlan counted =
      ai::parse_intent("创建三个球体", catalog());
  check(counted.ok() && counted.intents[0].count == 3 &&
            counted.intents[0].object_type == "sphere",
        "create count zh numeral");
  const ai::IntentPlan english =
      ai::parse_intent("create a light at (1, 2, 3)", catalog());
  check(english.ok() &&
            english.intents[0].object_type == "light" &&
            english.intents[0].has_position &&
            near(english.intents[0].position[1], 2),
        "create en with position");
  const ai::IntentPlan named =
      ai::parse_intent("新建一棵树，叫「老槐树」", catalog());
  // The comma does not split clauses; name is quoted.
  check(named.ok() && named.intents[0].object_type == "tree" &&
            named.intents[0].new_name == "老槐树",
        "create named quoted");
  const ai::IntentPlan no_type =
      ai::parse_intent("创建一个东西", catalog());
  check(no_type.needs_clarification &&
            contains(no_type.clarification_code,
                     "AiIntentMissingObjectType") &&
            no_type.intents.empty(),
        "create without type clarification");
  const ai::IntentPlan two_types =
      ai::parse_intent("创建一个立方体和一个球", catalog());
  check(two_types.needs_clarification &&
            contains(two_types.clarification_code,
                     "AiIntentAmbiguousObjectType"),
        "create two types clarification");
  const ai::IntentPlan huge =
      ai::parse_intent("创建5000个立方体", catalog());
  check(huge.needs_clarification &&
            contains(huge.clarification_code,
                     "AiIntentCountOutOfRange"),
        "create count cap clarification");
}

void test_ai_edit_parse() {
  const ai::IntentPlan move =
      ai::parse_intent("把箱子向左移动3米", catalog());
  check(move.ok() && move.intents[0].kind == ai::IntentKind::Move &&
            move.intents[0].target_id == "obj-1" &&
            move.intents[0].direction == ai::Direction::Left &&
            near(move.intents[0].number_value, 3),
        "move zh direction distance target");
  const ai::IntentPlan move_dest =
      ai::parse_intent("把主灯移到原点", catalog());
  check(move_dest.ok() && move_dest.intents[0].has_position &&
            near(move_dest.intents[0].position[0], 0),
        "move to origin");
  const ai::IntentPlan move_no_distance =
      ai::parse_intent("把箱子向右移", catalog());
  check(move_no_distance.needs_clarification &&
            contains(move_no_distance.clarification_code,
                     "AiIntentMissingDistance"),
        "move without distance clarification");
  const ai::IntentPlan move_no_direction =
      ai::parse_intent("移动箱子", catalog());
  check(move_no_direction.needs_clarification &&
            contains(move_no_direction.clarification_code,
                     "AiIntentMissingDirection"),
        "move without direction clarification");
  const ai::IntentPlan remove =
      ai::parse_intent("删除大树", catalog());
  check(remove.ok() &&
            remove.intents[0].kind == ai::IntentKind::Delete &&
            remove.intents[0].target_id == "obj-3",
        "delete by catalog name");
  const ai::IntentPlan remove_type =
      ai::parse_intent("delete the light", catalog());
  check(remove_type.ok() &&
            remove_type.intents[0].object_type == "light",
        "delete by type en");
  const ai::IntentPlan select =
      ai::parse_intent("选中主灯", catalog());
  check(select.ok() &&
            select.intents[0].kind == ai::IntentKind::Select,
        "select ok");
  const ai::IntentPlan color =
      ai::parse_intent("把箱子的颜色改成红色", catalog());
  check(color.ok() &&
            color.intents[0].kind == ai::IntentKind::SetProperty &&
            color.intents[0].property == "color" &&
            color.intents[0].value_text == "red",
        "set color zh");
  const ai::IntentPlan scale =
      ai::parse_intent("把大树的大小设置为2.5", catalog());
  check(scale.ok() && scale.intents[0].property == "scale" &&
            near(scale.intents[0].number_value, 2.5),
        "set scale numeric");
  const ai::IntentPlan hide =
      ai::parse_intent("把主灯隐藏", catalog());
  // 隐藏 alone carries no set verb: unknown verb, not
  // a guess.
  check(hide.needs_clarification &&
            contains(hide.clarification_code,
                     "AiIntentUnknownVerb"),
        "bare hide not guessed");
  const ai::IntentPlan hide_set =
      ai::parse_intent("把主灯的可见设置为隐藏", catalog());
  check(hide_set.ok() && hide_set.intents[0].property == "visible" &&
            hide_set.intents[0].value_text == "false",
        "set visible false");
  const ai::IntentPlan no_value =
      ai::parse_intent("把箱子的颜色改成", catalog());
  check(no_value.needs_clarification &&
            contains(no_value.clarification_code,
                     "AiIntentMissingValue"),
        "set color without value clarification");
  const ai::IntentPlan rename =
      ai::parse_intent("把箱子重命名为「宝箱」", catalog());
  check(rename.ok() &&
            rename.intents[0].kind == ai::IntentKind::Rename &&
            rename.intents[0].target_id == "obj-1" &&
            rename.intents[0].new_name == "宝箱",
        "rename quoted new name");
  const ai::IntentPlan rename_no_name =
      ai::parse_intent("重命名箱子", catalog());
  check(rename_no_name.needs_clarification &&
            contains(rename_no_name.clarification_code,
                     "AiIntentMissingNewName"),
        "rename without name clarification");
  const ai::IntentPlan no_target =
      ai::parse_intent("删除它", catalog());
  check(no_target.needs_clarification &&
            contains(no_target.clarification_code,
                     "AiIntentMissingTarget"),
        "delete without target clarification");
}

void test_ai_ambiguity_and_clauses() {
  const ai::IntentPlan unknown =
      ai::parse_intent("今天天气不错", catalog());
  check(unknown.needs_clarification &&
            contains(unknown.clarification_code,
                     "AiIntentUnknownVerb") &&
            !unknown.clarification_question.empty(),
        "unknown verb clarification with question");
  const ai::IntentPlan two_verbs =
      ai::parse_intent("删除箱子并创建一个球", catalog());
  check(two_verbs.needs_clarification &&
            contains(two_verbs.clarification_code,
                     "AiIntentAmbiguousVerb"),
        "two verbs one clause clarification");
  const ai::IntentPlan sequence = ai::parse_intent(
      "创建一个立方体。然后把箱子向左移动2米", catalog());
  check(sequence.ok() && sequence.intents.size() == 2,
        "two clauses two intents");
  const ai::IntentPlan partial = ai::parse_intent(
      "创建一个立方体。然后随便弄一下", catalog());
  check(partial.needs_clarification && partial.intents.empty(),
        "bad clause holds whole plan, no partial");
  std::vector<ai::SceneObjectRef> dup_names = catalog();
  dup_names.push_back({"obj-9", "箱子", "cube"});
  const ai::IntentPlan ambiguous =
      ai::parse_intent("删除箱子", dup_names);
  check(ambiguous.needs_clarification &&
            contains(ambiguous.clarification_code,
                     "AiIntentAmbiguousTarget") &&
            contains(ambiguous.clarification_code, "obj-9"),
        "duplicate name ambiguous with ids");
  const ai::IntentPlan empty = ai::parse_intent("  ", catalog());
  check(empty.needs_clarification &&
            contains(empty.clarification_code, "AiIntentEmptyInput"),
        "empty input clarification");
  const ai::IntentPlan too_long =
      ai::parse_intent(std::string(3000, 'a'), catalog());
  check(contains(too_long.error, "AiAssistInputTooLong"),
        "input too long named");
  std::vector<ai::SceneObjectRef> dup_ids = catalog();
  dup_ids.push_back({"obj-1", "另一个", "sphere"});
  check(contains(ai::parse_intent("创建一个球", dup_ids).error,
                 "AiAssistCatalogIdDuplicate"),
        "catalog duplicate id named");
  // Determinism: same input, same plan and steps.
  const ai::IntentPlan a =
      ai::parse_intent("把箱子向左移动3米", catalog());
  const ai::IntentPlan b =
      ai::parse_intent("把箱子向左移动3米", catalog());
  check(a.intents == b.intents &&
            ai::plan_steps(a) == ai::plan_steps(b),
        "parse deterministic");
  check(ai::plan_steps(a).size() == 1 &&
            contains(ai::plan_steps(a)[0], "move") &&
            contains(ai::plan_steps(a)[0], "target=obj-1"),
        "plan steps describe intent");
}

void test_ai_online_denied_and_confirmation() {
  check(!ai::kA3OnlineAuthorized, "A3 online unauthorized const");
  check(contains(ai::request_online_assist(), "AiOnlineDenied") &&
            contains(ai::request_online_assist(),
                     "a3_online_authorized=false"),
        "explicit online request denied by name");
  ai::AiAssistConfig claimed;
  claimed.a3_online_authorized = true;
  check(contains(ai::parse_intent("创建一个球", catalog(), claimed)
                     .error,
                 "AiOnlineDenied"),
        "config claiming A3 denied by name");
  ai::AiAssistConfig online;
  online.online_requested = true;
  check(contains(ai::parse_intent("创建一个球", catalog(), online)
                     .error,
                 "AiOnlineDenied"),
        "config online requested denied by name");
  check(contains(
            ai::parse_intent("联网搜索一下怎么做", catalog()).error,
            "AiOnlineDenied"),
        "online request in text zh denied");
  check(contains(ai::parse_intent("search online for a tree",
                                  catalog())
                     .error,
                 "AiOnlineDenied"),
        "online request in text en denied");
  const ai::IntentPlan plan =
      ai::parse_intent("创建一个球", catalog());
  const ai::ConfirmationResult unconfirmed =
      ai::confirm_plan(plan, false);
  check(contains(unconfirmed.error, "AiAssistPlanNotConfirmed") &&
            !unconfirmed.confirmed,
        "unconfirmed plan named");
  const ai::ConfirmationResult confirmed =
      ai::confirm_plan(plan, true);
  check(confirmed.ok() && confirmed.confirmed &&
            !confirmed.executed,
        "confirmation recorded, not executed");
  const ai::IntentPlan unclear =
      ai::parse_intent("随便弄", catalog());
  check(contains(ai::confirm_plan(unclear, true).error,
                 "AiAssistPlanNeedsClarification"),
        "clarification plan cannot confirm");
  check(contains(ai::execute_plan(plan),
                 "AiAssistExecutionRefused"),
        "execution refused in data layer");
  check(contains(ai::describe_plan(plan), "NOT_VERIFIED") &&
            contains(ai::describe_plan(plan),
                     "a3_online_authorized=false") &&
            contains(ai::describe_plan(plan), "executed=false"),
        "ai describe carries caliber");
  check(!ai::kRealWindowVerified, "ai window flag false");
}

}  // namespace

int main() {
  test_canvas_validation();
  test_widget_validation();
  test_ui_panel_transactions();
  test_ui_move_and_depth();
  test_ui_resolve_and_export();
  test_loc_validation();
  test_loc_panel_transactions();
  test_loc_report_and_export();
  test_loc_string_table_adapter();
  test_ai_create_parse();
  test_ai_edit_parse();
  test_ai_ambiguity_and_clauses();
  test_ai_online_denied_and_confirmation();
  std::printf("editor62 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
