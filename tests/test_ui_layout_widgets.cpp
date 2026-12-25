// Native UI layout + widget data layer tests (2026-12-25).
// Software layer only: fake text metrics (named fake, no real font),
// no glyph rasterization, no platform input/IME wiring, no editor
// GUI; real-device look/feel NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/framework/ui_layout_widgets.h"

using namespace wf::ui;

namespace {
bool near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) < eps; }
}  // namespace

TEST_CASE("ui box model, anchor placement, design scale", "[ui][layout]") {
  BoxStyle s;
  s.padding = Edges::xy(10, 5);
  s.border = 2;
  UiRect c = content_rect({100, 50, 200, 80}, s);
  CHECK(near(c.x, 112));
  CHECK(near(c.y, 57));
  CHECK(near(c.w, 176));
  CHECK(near(c.h, 66));
  auto bb = border_box_for_content(176, 66, s);
  CHECK(near(bb.first, 200));
  CHECK(near(bb.second, 80));
  // min wins over inverted max
  BoxStyle inv;
  inv.min_w = 50;
  inv.max_w = 20;
  CHECK(near(clamp_box_size(10, 10, inv).first, 50));
  CHECK(near(clamp_box_size(100, 10, inv).first, 50));

  UiRect parent{0, 0, 800, 600};
  UiRect bc = place_anchored(parent, 200, 50, AnchorPoint::BottomCenter, 0, -20);
  CHECK(near(bc.x, 300));
  CHECK(near(bc.y, 530));
  UiRect tr = place_anchored(parent, 160, 160, AnchorPoint::TopRight, -20, 20);
  CHECK(near(tr.x, 620));
  CHECK(near(tr.y, 20));
  UiRect ctr = place_anchored(parent, 100, 100, AnchorPoint::Center);
  CHECK(near(ctr.x, 350));
  CHECK(near(ctr.y, 250));
  // safe-area insets shrink the parent first
  Edges safe{0, 0, 0, 34};
  UiRect bs = place_anchored(parent, 200, 50, AnchorPoint::BottomCenter, 0, 0,
                             safe);
  CHECK(near(bs.y, 600 - 34 - 50));
  CHECK(near(design_scale(1920, 1080, 1280, 720), 1.5f));
  CHECK(near(design_scale(800, 600, 1280, 720), 0.625f));
  CHECK(near(design_scale(0, 600, 1280, 720), 1.0f));

  OverflowInfo o = overflow_info(500, 300, 400, 300);
  CHECK(o.overflow_x);
  CHECK(!o.overflow_y);
  CHECK(near(o.max_scroll_x, 100));
}

TEST_CASE("ui flex grow shrink justify wrap column", "[ui][layout]") {
  FlexStyle row;
  std::vector<FlexItem> items(3);
  for (auto& it : items) { it.basis = 50; it.intrinsic_cross = 20; it.grow = 1; }
  FlexResult r = layout_flex({0, 0, 300, 100}, row, items);
  for (int i = 0; i < 3; ++i) {
    CHECK(near(r.rects[i].w, 100));
    CHECK(near(r.rects[i].x, 100.0f * i));
    CHECK(near(r.rects[i].h, 100));  // stretch cross, single line
  }
  row.gap = 10;
  r = layout_flex({0, 0, 300, 100}, row, items);
  CHECK(near(r.rects[0].w, 280.0f / 3));
  CHECK(near(r.rects[2].x + r.rects[2].w, 300));

  // shrink proportional, min clamp leaves reported overflow
  FlexStyle plain;
  std::vector<FlexItem> two(2);
  two[0].basis = two[1].basis = 80;
  two[0].intrinsic_cross = two[1].intrinsic_cross = 10;
  r = layout_flex({0, 0, 100, 50}, plain, two);
  CHECK(near(r.rects[0].w, 50));  // 160 -> 100: cut 30 each
  CHECK(near(r.rects[1].w, 50));
  CHECK(!r.overflow_main);
  two[0].min_main = 60;
  r = layout_flex({0, 0, 100, 50}, plain, two);
  CHECK(near(r.rects[0].w, 60));
  CHECK(near(r.rects[1].w, 50));
  CHECK(r.overflow_main);

  // space-between distribution
  FlexStyle sb;
  sb.justify = Justify::SpaceBetween;
  sb.align = AlignCross::Start;
  std::vector<FlexItem> three(3);
  for (auto& it : three) { it.basis = 50; it.intrinsic_cross = 20; }
  r = layout_flex({0, 0, 300, 100}, sb, three);
  CHECK(near(r.rects[0].x, 0));
  CHECK(near(r.rects[1].x, 125));
  CHECK(near(r.rects[2].x, 250));
  CHECK(near(r.rects[0].h, 20));

  // wrap into two lines
  FlexStyle wrap;
  wrap.wrap = true;
  wrap.align = AlignCross::Start;
  std::vector<FlexItem> four(4);
  for (auto& it : four) { it.basis = 50; it.intrinsic_cross = 20; it.shrink = 0; }
  r = layout_flex({0, 0, 120, 100}, wrap, four);
  CHECK(r.line_count == 2);
  CHECK(near(r.rects[2].x, 0));
  CHECK(near(r.rects[2].y, 20));
  CHECK(near(r.rects[3].x, 50));
  CHECK(near(r.content_cross, 40));

  // column direction + cross centering + margins
  FlexStyle col;
  col.direction = FlexDirection::Column;
  col.align = AlignCross::Center;
  col.gap = 5;
  std::vector<FlexItem> col_items(2);
  col_items[0].basis = 30; col_items[0].intrinsic_cross = 40;
  col_items[1].basis = 30; col_items[1].intrinsic_cross = 80;
  col_items[1].margin.left = 10;
  r = layout_flex({0, 0, 200, 100}, col, col_items);
  CHECK(near(r.rects[0].y, 0));
  CHECK(near(r.rects[1].y, 35));
  CHECK(near(r.rects[0].x, 80));        // (200-40)/2
  CHECK(near(r.rects[1].x, 55 + 10));   // (200-90)/2 + margin
}

TEST_CASE("ui grid tracks span auto-place errors", "[ui][layout]") {
  std::vector<GridTrack> cols = {GridTrack::px(100), GridTrack::fr(1),
                                 GridTrack::fr(2)};
  std::vector<GridTrack> rows = {GridTrack::px(50), GridTrack::fr(1)};
  std::vector<GridItem> items(2);
  items[0].row = 0; items[0].col = 0;
  items[1].row = 1; items[1].col = 1; items[1].col_span = 2;
  GridResult g = layout_grid({0, 0, 400, 200}, cols, rows, 0, items);
  CHECK(g.error.empty());
  CHECK(near(g.col_widths[0], 100));
  CHECK(near(g.col_widths[1], 100));
  CHECK(near(g.col_widths[2], 200));
  CHECK(near(g.row_heights[1], 150));
  CHECK(near(g.rects[1].x, 100));
  CHECK(near(g.rects[1].y, 50));
  CHECK(near(g.rects[1].w, 300));  // span 1fr+2fr

  // auto track from intrinsic, gap accounting
  std::vector<GridTrack> cols2 = {GridTrack::auto_track(), GridTrack::fr(1)};
  std::vector<GridTrack> rows2 = {GridTrack::fr(1)};
  std::vector<GridItem> items2(2);
  items2[0].intrinsic_w = 70; items2[0].intrinsic_h = 10;
  items2[0].stretch_w = false;
  GridResult g2 = layout_grid({0, 0, 210, 40}, cols2, rows2, 10, items2);
  CHECK(g2.error.empty());
  CHECK(near(g2.col_widths[0], 70));
  CHECK(near(g2.col_widths[1], 130));  // 210-70-10 gap
  CHECK(near(g2.rects[1].x, 80));      // auto-placed second cell

  // named errors, never silent clamp
  std::vector<GridItem> bad(1);
  bad[0].row = 5; bad[0].col = 0;
  CHECK(layout_grid({0, 0, 100, 100}, cols, rows, 0, bad).error ==
        "grid_placement_out_of_range_or_occupied");
  std::vector<GridItem> clash(2);
  clash[0].row = clash[1].row = 0;
  clash[0].col = clash[1].col = 0;
  CHECK(!layout_grid({0, 0, 400, 200}, cols, rows, 0, clash).error.empty());
  std::vector<GridItem> many(7);  // 3x2 grid holds 6
  CHECK(layout_grid({0, 0, 400, 200}, cols, rows, 0, many).error ==
        "grid_no_free_cell");
}

TEST_CASE("ui text measure wrap cjk punctuation ellipsis", "[ui][text]") {
  TextMeasurer mono = make_fake_monospace_metrics();
  CHECK(near(measure_text("hello", mono, 10).value_or(-1), 30));
  CHECK(near(measure_text("你好", mono, 10).value_or(-1), 20));
  CHECK(!measure_text("\xff\xfe", mono, 10).has_value());

  auto lines = wrap_text("hello world foo", mono, 10, 40);
  REQUIRE(lines.has_value());
  REQUIRE(lines->size() == 3);
  CHECK((*lines)[0].text == "hello");
  CHECK((*lines)[1].text == "world");
  CHECK((*lines)[2].text == "foo");

  // CJK breaks between characters
  lines = wrap_text("你好世界你好", mono, 10, 35);
  REQUIRE(lines.has_value());
  REQUIRE(lines->size() == 2);
  CHECK((*lines)[0].text == "你好世");
  CHECK((*lines)[1].text == "界你好");

  // closing punctuation never starts a line (hangs)
  lines = wrap_text("你好。", mono, 10, 25);
  REQUIRE(lines.has_value());
  REQUIRE(lines->size() == 1);
  CHECK((*lines)[0].text == "你好。");
  // opening punctuation never ends a line
  lines = wrap_text("你（好）", mono, 10, 25);
  REQUIRE(lines.has_value());
  REQUIRE(lines->size() == 2);
  CHECK((*lines)[0].text == "你");
  CHECK((*lines)[1].text == "（好）");

  // hard break overlong word; newline forces break; alignment offset
  lines = wrap_text("abcdefghij", mono, 10, 25);
  REQUIRE(lines.has_value());
  CHECK(lines->size() == 3);
  lines = wrap_text("ab\ncd", mono, 10, 100, TextAlignX::Center);
  REQUIRE(lines.has_value());
  REQUIRE(lines->size() == 2);
  CHECK(near((*lines)[0].x_offset, (100 - 12) / 2));
  CHECK(!wrap_text("\xff", mono, 10, 100).has_value());

  // ellipsis truncation
  auto t = truncate_ellipsis("hello world", mono, 10, 40);
  REQUIRE(t.has_value());
  CHECK(*t == "hello…");
  CHECK(measure_text(*t, mono, 10).value_or(999) <= 40);
  CHECK(truncate_ellipsis("hi", mono, 10, 40).value_or("") == "hi");
  CHECK(truncate_ellipsis("hello", mono, 10, 3).value_or("x").empty());
}

TEST_CASE("ui widget state machines", "[ui][widgets]") {
  ButtonState b;
  b.pointer_enter();
  b.pointer_down();
  CHECK(b.visual() == ButtonVisual::Pressed);
  CHECK(b.pointer_up());            // click
  b.pointer_down();
  b.pointer_exit();
  CHECK(!b.pointer_up());           // release outside: no click
  b.set_enabled(false);
  b.pointer_enter();
  b.pointer_down();
  CHECK(b.visual() == ButtonVisual::Disabled);
  CHECK(!b.pointer_up());
  b.set_enabled(true);
  b.focused = true;
  b.key_down();
  CHECK(b.key_up());
  CHECK(!b.key_up());               // no double fire

  SliderState s;
  s.min_value = 0; s.max_value = 100; s.step = 5;
  UiRect track{0, 0, 200, 20};
  CHECK(s.pointer_at(103, track, true));
  CHECK(near(s.value, 50));         // 51.5 snapped to step 5
  s.pointer_up();
  CHECK(!s.pointer_at(200, track, false));  // not dragging
  CHECK(s.adjust_steps(2));
  CHECK(near(s.value, 60));
  s.set_value(1000);
  CHECK(near(s.value, 100));
  CHECK(near(s.normalized(), 1));

  ToggleState tg;
  CHECK(tg.activate());
  CHECK(tg.on);
  tg.enabled = false;
  CHECK(!tg.activate());
  CHECK(tg.on);

  TextInputState in;
  CHECK(in.insert("你好a"));
  CHECK(in.cursor == in.value.size());
  CHECK(in.backspace());            // removes 'a'
  CHECK(in.value == "你好");
  CHECK(in.backspace());            // removes whole codepoint 好
  CHECK(in.value == "你");
  in.select_all();
  CHECK(in.insert("xy"));           // replaces selection
  CHECK(in.value == "xy");
  in.move_left(false);
  CHECK(in.ime_set_composition("拼"));
  CHECK(in.value == "xy");          // preedit not in value
  CHECK(in.display_text() == "x拼y");
  CHECK(in.ime_commit());
  CHECK(in.value == "x拼y");
  CHECK(in.ime_set_composition("z"));
  in.ime_cancel();
  CHECK(in.value == "x拼y");
  CHECK(!in.insert("\xff"));        // invalid UTF-8 named rejection
  TextInputState capped;
  capped.max_codepoints = 2;
  CHECK(capped.insert("ab"));
  CHECK(!capped.insert("c"));
  CHECK(capped.value == "ab");

  ScrollState sc;
  sc.viewport_h = 100;
  sc.content_h = 350;
  CHECK(near(sc.max_offset(), 250));
  sc.wheel(300);
  CHECK(near(sc.offset, 250));
  CHECK(sc.overscroll > 0);         // rubber band beyond edge
  for (int i = 0; i < 240; ++i) sc.update(1.0f / 60);
  CHECK(near(sc.overscroll, 0, 0.05f));  // springs back
  sc.scroll_to(0);
  sc.fling(600);
  float prev = sc.offset;
  for (int i = 0; i < 600 && sc.velocity != 0; ++i) {
    sc.update(1.0f / 60);
    CHECK(sc.offset >= prev - 0.001f);
    prev = sc.offset;
  }
  CHECK(sc.offset > 50);            // inertia travelled
  CHECK(sc.offset <= 250);
}

TEST_CASE("ui focus navigation spatial nearest (existing navigator)",
          "[ui][widgets]") {
  wf::framework::UiFocusNavigator nav;
  CHECK(nav.add_item({"a", {0, 0, 50, 50}, true}).ok());
  CHECK(nav.add_item({"b", {100, 0, 50, 50}, true}).ok());
  CHECK(nav.add_item({"c", {0, 100, 50, 50}, true}).ok());
  CHECK(nav.add_item({"d", {100, 100, 50, 50}, false}).ok());  // disabled
  CHECK(!nav.add_item({"a", {0, 0, 10, 10}, true}).ok());      // duplicate
  CHECK(nav.set_focus("a").ok());
  CHECK(nav.move(wf::framework::UiNavDirection::Right) == "b");
  // Down from b: d is disabled, navigator picks nearest enabled in
  // that direction (diagonal c), never the disabled item.
  CHECK(nav.move(wf::framework::UiNavDirection::Down) == "c");
  CHECK(nav.move(wf::framework::UiNavDirection::Up) == "a");
  CHECK(nav.move(wf::framework::UiNavDirection::Down) == "c");
  CHECK(nav.move(wf::framework::UiNavDirection::Next) == "a");  // wraps, skips d
  CHECK(nav.move(wf::framework::UiNavDirection::Previous) == "c");
}

TEST_CASE("ui hud layout draw list semantic snapshot raster", "[ui][hud]") {
  TextMeasurer mono = make_fake_monospace_metrics();
  wf::l10n::AccessibilitySettings a11y;
  a11y.subtitle_scale = 1.25f;
  a11y.subtitle_bg_opacity = 0.6f;
  Node hud = build_hud_example(1280, 720, 0.65f, 4, "前方有河，慢点走。",
                               a11y);
  LayoutMap layout;
  layout_tree(hud, {0, 0, 1280, 720}, mono, layout);
  // hotbar: 9*48 + 8*6 = 480 wide, centered, bottom offset 20
  CHECK(near(layout["hotbar"].border.x, 400));
  CHECK(near(layout["hotbar"].border.y, 720 - 20 - 48));
  CHECK(near(layout["slot_4"].border.x, 400 + 4 * 54));
  CHECK(near(layout["health_fill"].border.w, 260 * 0.65f));
  CHECK(near(layout["minimap"].border.x, 1280 - 20 - 160));
  CHECK(near(layout["minimap"].border.y, 20));
  CHECK(layout["subtitle"].border.w <= 760);

  std::vector<DrawCmd> cmds;
  generate_draw_list(hud, layout, mono, a11y, cmds);
  CHECK(cmds.size() > 15);
  std::string snap1 = serialize_draw_list(cmds);
  std::vector<DrawCmd> cmds2;
  generate_draw_list(hud, layout, mono, a11y, cmds2);
  CHECK(serialize_draw_list(cmds2) == snap1);  // deterministic snapshot
  bool saw_subtitle_text = false, saw_image = false;
  for (const DrawCmd& c : cmds) {
    if (c.kind == DrawKind::Text && c.text.find("前方") != std::string::npos) {
      saw_subtitle_text = true;
      CHECK(near(c.font_size, 25));  // 20 * subtitle_scale 1.25
    }
    if (c.kind == DrawKind::Image) saw_image = true;
  }
  CHECK(saw_subtitle_text);
  CHECK(saw_image);

  SemanticNode sem = build_semantic_tree(hud, layout);
  CHECK(sem.role == "group");
  bool saw_slot_label = false;
  for (const SemanticNode& child : sem.children)
    for (const SemanticNode& gc : child.children)
      if (gc.label == "hotbar slot 5") saw_slot_label = true;
  CHECK(saw_slot_label);

  // raster evidence: deterministic, health fill pixel is greenish,
  // selected slot border pixel is accent-colored
  RgbImage img = rasterize_draw_list(cmds, 1280, 720, {0.1f, 0.12f, 0.16f, 1});
  RgbImage img2 = rasterize_draw_list(cmds, 1280, 720, {0.1f, 0.12f, 0.16f, 1});
  CHECK(img.fnv1a() == img2.fnv1a());
  auto pixel = [&](int x, int y) {
    std::size_t i = (static_cast<std::size_t>(y) * img.width + x) * 3;
    return std::vector<int>{img.rgb[i], img.rgb[i + 1], img.rgb[i + 2]};
  };
  auto health_px = pixel(30, 720 - 24 - 9);
  CHECK(health_px[1] > health_px[0]);  // green channel dominant
  UiRect slot4 = layout["slot_4"].border;
  auto border_px = pixel(static_cast<int>(slot4.x) + 1,
                         static_cast<int>(slot4.y) + 24);
  CHECK(border_px[0] > 180);           // accent border drawn

  // a11y flash cap
  wf::l10n::AccessibilitySettings calm;
  calm.reduce_flashing = true;
  calm.flash_intensity_cap = 0.35f;
  CHECK(near(flash_alpha(1.0f, calm), 0.35f));
  CHECK(near(flash_alpha(1.0f, a11y), 1.0f));
}

TEST_CASE("ui tree flex grid scroll draw clip focus ring", "[ui][tree]") {
  TextMeasurer mono = make_fake_monospace_metrics();
  wf::l10n::AccessibilitySettings a11y;

  Node root;
  root.id = "root";
  root.kind = NodeKind::FlexColumn;
  root.gap = 8;
  root.style.padding = Edges::all(10);
  Node title;
  title.id = "title";
  title.kind = NodeKind::Text;
  title.text = "设置 Settings";
  title.font_size = 20;
  Node volume;
  volume.id = "volume";
  volume.kind = NodeKind::Slider;
  volume.slider.min_value = 0;
  volume.slider.max_value = 100;
  volume.slider.value = 75;
  volume.slider.focused = true;
  volume.a11y_label = "音量";
  Node mute;
  mute.id = "mute";
  mute.kind = NodeKind::Toggle;
  mute.toggle.on = true;
  root.children = {title, volume, mute};
  LayoutMap layout;
  layout_tree(root, {0, 0, 400, 300}, mono, layout);
  CHECK(near(layout["title"].border.x, 10));
  CHECK(layout["volume"].border.y > layout["title"].border.y);
  CHECK(near(layout["volume"].border.w, 380));  // stretch cross

  std::vector<DrawCmd> cmds;
  generate_draw_list(root, layout, mono, a11y, cmds);
  bool saw_focus_ring = false;
  for (const DrawCmd& c : cmds)
    if (c.border_width == 2 && c.rect.w > layout["volume"].border.w)
      saw_focus_ring = true;
  CHECK(saw_focus_ring);
  cmds.clear();
  generate_draw_list(root, layout, mono, a11y, cmds, false);
  saw_focus_ring = false;
  for (const DrawCmd& c : cmds)
    if (c.border_width == 2) saw_focus_ring = true;
  CHECK(!saw_focus_ring);

  SemanticNode sem = build_semantic_tree(root, layout);
  REQUIRE(sem.children.size() == 3);
  CHECK(sem.children[1].role == "slider");
  CHECK(sem.children[1].label == "音量");
  CHECK(sem.children[1].value_text == "75%");
  CHECK(sem.children[1].focused);
  CHECK(sem.children[2].role == "switch");
  CHECK(sem.children[2].value_text == "on");

  // scroll container: overflow reported, clip commands emitted
  Node scroller;
  scroller.id = "scroller";
  scroller.kind = NodeKind::Scroll;
  scroller.gap = 4;
  for (int i = 0; i < 10; ++i) {
    Node row;
    row.id = "row_" + std::to_string(i);
    row.kind = NodeKind::Text;
    row.text = "条目";
    row.style.height = 30;
    scroller.children.push_back(row);
  }
  LayoutMap sl;
  layout_tree(scroller, {0, 0, 200, 100}, mono, sl);
  CHECK(sl["scroller"].overflow.overflow_y);
  CHECK(near(sl["scroller"].overflow.max_scroll_y, 10 * 34 - 4 - 100));
  std::vector<DrawCmd> scmds;
  generate_draw_list(scroller, sl, mono, a11y, scmds);
  int clips = 0, pops = 0;
  for (const DrawCmd& c : scmds) {
    if (c.kind == DrawKind::ClipPush) ++clips;
    if (c.kind == DrawKind::ClipPop) ++pops;
  }
  CHECK(clips == 1);
  CHECK(pops == 1);
}
