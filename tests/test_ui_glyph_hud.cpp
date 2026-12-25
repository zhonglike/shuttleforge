// Chinese HUD integration tests (2026-12-25): UI layout + real
// font advances + draw-list Text commands consumed as real glyphs.
// System fonts read read-only (Noto Sans CJK SC TTC index 2 primary,
// DejaVu Sans fallback); no font bundled. Example HUD is not formal
// game UI; CPU consumer only, real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/framework/ui_glyph_raster.h"

using namespace wf::ui;

namespace {
std::vector<std::uint8_t> read_file(const char* path) {
  std::FILE* f = std::fopen(path, "rb");
  if (!f) return {};
  std::vector<std::uint8_t> data;
  std::uint8_t buf[65536];
  std::size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0)
    data.insert(data.end(), buf, buf + n);
  std::fclose(f);
  return data;
}

struct Fonts {
  wf::font::Font cjk;
  wf::font::Font latin;
  bool ok = false;
};

Fonts load_fonts() {
  Fonts out;
  auto cjk_bytes =
      read_file("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
  auto cjk_res = wf::font::FontParser::parse(cjk_bytes, 2);
  if (!cjk_res.ok()) cjk_res = wf::font::FontParser::parse(cjk_bytes, 0);
  auto latin_res = wf::font::FontParser::parse(
      read_file("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"));
  if (!cjk_res.ok() || !latin_res.ok()) return out;
  out.cjk = *cjk_res.font;
  out.latin = *latin_res.font;
  out.ok = true;
  return out;
}

bool overlaps(const UiRect& a, const UiRect& b) {
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
         b.y < a.y + a.h;
}

// Count pixels in a rect differing from a solid background color.
long ink_in(const RgbImage& img, UiRect r, std::uint8_t br, std::uint8_t bg,
            std::uint8_t bb) {
  long n = 0;
  int x0 = std::max(0, static_cast<int>(r.x));
  int y0 = std::max(0, static_cast<int>(r.y));
  int x1 = std::min(img.width, static_cast<int>(r.x + r.w));
  int y1 = std::min(img.height, static_cast<int>(r.y + r.h));
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x) {
      std::size_t i = (static_cast<std::size_t>(y) * img.width + x) * 3;
      if (img.rgb[i] != br || img.rgb[i + 1] != bg || img.rgb[i + 2] != bb)
        ++n;
    }
  return n;
}
}  // namespace

TEST_CASE("font measurer uses real advances", "[ui][glyph][hud]") {
  Fonts fonts = load_fonts();
  if (!fonts.ok) SKIP("system CJK/Latin fonts unavailable");
  TextMeasurer m = make_font_text_measurer(fonts.cjk, &fonts.latin);
  // CJK glyph advance is a full em in Noto Sans CJK.
  float zhong = m.advance(0x4E2D, 32);  // 中
  CHECK(std::fabs(zhong - 32.0f) < 1.0f);
  // Latin proportional: i narrower than W (real advances, not fake).
  CHECK(m.advance('i', 32) < m.advance('W', 32));
  CHECK(m.advance(' ', 32) > 0);
  auto mixed = measure_text("中文 Aa 123", m, 20);
  REQUIRE(mixed.has_value());
  CHECK(*mixed > 40);  // two full-width glyphs alone are 40px
  // Subtitle fits one line at HUD width with real metrics.
  auto lines = wrap_text("前方有河，慢点走。The river is calm tonight.", m,
                         19, 540 - 32, TextAlignX::Center);
  REQUIRE(lines.has_value());
  CHECK(lines->size() == 1);
  CHECK(m.line_height_factor >= 1.15f);
  CHECK(m.line_height_factor <= 1.5f);
}

TEST_CASE("text commands consume as glyphs, background untouched",
          "[ui][glyph][hud]") {
  Fonts fonts = load_fonts();
  if (!fonts.ok) SKIP("system CJK/Latin fonts unavailable");
  DrawCmd cmd;
  cmd.kind = DrawKind::Text;
  cmd.rect = {20, 20, 300, 40};
  cmd.color = {1, 1, 1, 1};
  cmd.text = "中文 Aa";
  cmd.font_size = 32;
  GlyphConsumeStats stats;
  RgbImage img = rasterize_draw_list_glyphs({cmd}, 360, 100,
                                            {0.1f, 0.1f, 0.1f, 1}, fonts.cjk,
                                            &fonts.latin, &stats);
  CHECK(stats.text_cmds == 1);
  CHECK(stats.glyphs_drawn == 4);   // 中 文 A a
  CHECK(stats.glyphs_empty == 1);   // space
  CHECK(stats.glyphs_missing == 0);
  CHECK(stats.ink_pixels > 200);
  // Ink inside the text rect, none outside it (with 2px slack for
  // bearings): background elsewhere byte-identical to the fill.
  std::uint8_t bg = static_cast<std::uint8_t>(0.1f * 255);
  CHECK(ink_in(img, {18, 18, 304, 44}, bg, bg, bg) > 200);
  CHECK(ink_in(img, {0, 0, 360, 16}, bg, bg, bg) == 0);
  CHECK(ink_in(img, {0, 66, 360, 34}, bg, bg, bg) == 0);
  CHECK(ink_in(img, {330, 0, 30, 100}, bg, bg, bg) == 0);

  // Unmapped codepoint: counted missing, .notdef still drawn.
  DrawCmd bad = cmd;
  bad.text = "\xEE\x80\x80";  // U+E000 private use
  GlyphConsumeStats bad_stats;
  RgbImage bad_img = rasterize_draw_list_glyphs(
      {bad}, 360, 100, {0.1f, 0.1f, 0.1f, 1}, fonts.cjk, &fonts.latin,
      &bad_stats);
  CHECK(bad_stats.glyphs_missing == 1);
  CHECK(bad_stats.ink_pixels > 0);
  (void)bad_img;

  // Clip stack bounds glyph ink.
  DrawCmd clip;
  clip.kind = DrawKind::ClipPush;
  clip.rect = {20, 20, 40, 40};  // only first glyph partially
  DrawCmd pop;
  pop.kind = DrawKind::ClipPop;
  RgbImage clipped = rasterize_draw_list_glyphs(
      {clip, cmd, pop}, 360, 100, {0.1f, 0.1f, 0.1f, 1}, fonts.cjk,
      &fonts.latin, nullptr);
  CHECK(ink_in(clipped, {64, 0, 296, 100}, bg, bg, bg) == 0);
  CHECK(ink_in(clipped, {20, 20, 40, 40}, bg, bg, bg) > 0);
}

TEST_CASE("chinese HUD layout + glyph render integration",
          "[ui][glyph][hud]") {
  Fonts fonts = load_fonts();
  if (!fonts.ok) SKIP("system CJK/Latin fonts unavailable");
  const int kW = 960, kH = 540;
  TextMeasurer metrics = make_font_text_measurer(fonts.cjk, &fonts.latin);
  wf::l10n::AccessibilitySettings a11y;
  Node hud = build_chinese_hud_example(kW, kH, a11y);
  LayoutMap layout;
  layout_tree(hud, {0, 0, static_cast<float>(kW), static_cast<float>(kH)},
              metrics, layout);
  std::vector<DrawCmd> cmds;
  generate_draw_list(hud, layout, metrics, a11y, cmds);

  // Expected texts present as measured lines (single-line each).
  auto has_text = [&](const std::string& t) {
    for (const DrawCmd& c : cmds)
      if (c.kind == DrawKind::Text && c.text == t) return true;
    return false;
  };
  CHECK(has_text("无忧无虑的自然生活"));
  CHECK(has_text("第 3 天  18:42"));
  CHECK(has_text("体力 Stamina 65/100"));
  CHECK(has_text("钓竿"));
  CHECK(has_text("猎刀"));
  CHECK(has_text("前方有河，慢点走。The river is calm tonight."));
  CHECK(has_text("音乐音量 Music 70%"));
  CHECK(has_text("风声音量 Wind 40%"));
  CHECK(has_text("ESC 菜单 · Tab 背包"));

  // Key blocks do not overlap each other.
  auto rect_of = [&](const char* id) { return layout.at(id).border; };
  CHECK(!overlaps(rect_of("stamina_block"), rect_of("hotbar_zh")));
  CHECK(!overlaps(rect_of("subtitle_zh"), rect_of("hotbar_zh")));
  CHECK(!overlaps(rect_of("day_clock"), rect_of("settings_panel")));
  CHECK(!overlaps(rect_of("title_block"), rect_of("settings_panel")));
  CHECK(!overlaps(rect_of("hotbar_zh"), rect_of("key_hint")));
  // Everything inside the viewport.
  for (const auto& [id, box] : layout) {
    CHECK(box.border.x >= -0.5f);
    CHECK(box.border.y >= -0.5f);
    CHECK(box.border.x + box.border.w <= kW + 0.5f);
    CHECK(box.border.y + box.border.h <= kH + 0.5f);
  }

  // Glyph render: deterministic double run, no missing glyphs,
  // real ink in title / hotbar label / subtitle regions.
  GlyphConsumeStats s1, s2;
  RgbImage a = rasterize_draw_list_glyphs(cmds, kW, kH,
                                          {0.12f, 0.16f, 0.2f, 1}, fonts.cjk,
                                          &fonts.latin, &s1);
  RgbImage b = rasterize_draw_list_glyphs(cmds, kW, kH,
                                          {0.12f, 0.16f, 0.2f, 1}, fonts.cjk,
                                          &fonts.latin, &s2);
  CHECK(a.fnv1a() == b.fnv1a());
  // Bool compare: Catch2 -s expansion of raw byte vectors aborts
  // (known issue noted in FONT_RASTER report).
  bool identical = a.rgb.size() == b.rgb.size() &&
                   std::memcmp(a.rgb.data(), b.rgb.data(), a.rgb.size()) == 0;
  CHECK(identical);
  CHECK(s1.glyphs_missing == 0);
  CHECK(s1.glyphs_drawn > 120);
  CHECK(s1.ink_pixels > 8000);
  std::uint8_t br = static_cast<std::uint8_t>(0.12f * 255);
  std::uint8_t bgc = static_cast<std::uint8_t>(0.16f * 255);
  std::uint8_t bb = static_cast<std::uint8_t>(0.2f * 255);
  CHECK(ink_in(a, rect_of("title"), br, bgc, bb) > 1000);
  CHECK(ink_in(a, rect_of("slot_zh_1"), br, bgc, bb) > 100);
  CHECK(ink_in(a, rect_of("subtitle_zh"), br, bgc, bb) > 500);
  CHECK(ink_in(a, rect_of("settings_panel"), br, bgc, bb) > 500);
  // Empty sky area stays background.
  CHECK(ink_in(a, {330, 90, 320, 200}, br, bgc, bb) == 0);
}
