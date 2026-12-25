// Main-menu composite integration tests (2026-12-25): salt-flat
// software-render background (simplified geometry, CPU reference,
// NOT formal assets / NOT GPU output) + menu scrim + UI layout
// with real font advances + glyph consumption. Example menu is
// NOT formal menu art and NOT a finished game menu. System fonts
// read read-only; no font bundled.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "weftforge/framework/ui_glyph_raster.h"
#include "weftforge/render/software_render.h"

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

long diff_in(const RgbImage& a, const RgbImage& b, UiRect r) {
  long n = 0;
  int x0 = std::max(0, static_cast<int>(r.x));
  int y0 = std::max(0, static_cast<int>(r.y));
  int x1 = std::min(a.width, static_cast<int>(r.x + r.w));
  int y1 = std::min(a.height, static_cast<int>(r.y + r.h));
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x) {
      std::size_t i = (static_cast<std::size_t>(y) * a.width + x) * 3;
      if (a.rgb[i] != b.rgb[i] || a.rgb[i + 1] != b.rgb[i + 1] ||
          a.rgb[i + 2] != b.rgb[i + 2])
        ++n;
    }
  return n;
}

struct MenuLayout {
  Node menu;
  LayoutMap layout;
  std::vector<DrawCmd> cmds;
};

MenuLayout build_menu(const Fonts& fonts, int w, int h) {
  TextMeasurer metrics = make_font_text_measurer(fonts.cjk, &fonts.latin);
  wf::l10n::AccessibilitySettings a11y;
  MenuLayout out;
  out.menu = build_main_menu_example(static_cast<float>(w),
                                     static_cast<float>(h), 0.62f);
  layout_tree(out.menu,
              {0, 0, static_cast<float>(w), static_cast<float>(h)}, metrics,
              out.layout);
  generate_draw_list(out.menu, out.layout, metrics, a11y, out.cmds);
  return out;
}
}  // namespace

TEST_CASE("menu scrim darkens edges, center untouched, deterministic",
          "[ui][menu]") {
  RgbImage img;
  img.width = 128;
  img.height = 72;
  img.rgb.assign(128 * 72 * 3, 200);
  RgbImage a = img, b = img;
  apply_menu_scrim(a);
  apply_menu_scrim(b);
  CHECK(a.rgb == b.rgb);
  auto px = [&](const RgbImage& im, int x, int y) {
    return im.rgb[(static_cast<std::size_t>(y) * im.width + x) * 3];
  };
  CHECK(px(a, 64, 36) == 200);          // center: no vignette/gradient
  CHECK(px(a, 0, 0) < 120);             // corner strongly darkened
  CHECK(px(a, 0, 36) < px(a, 32, 36));  // monotonic toward edge
  CHECK(px(a, 32, 36) <= px(a, 64, 36));
  CHECK(px(a, 64, 71) < px(a, 64, 36));  // bottom gradient
  CHECK(px(a, 64, 0) < px(a, 64, 36));   // top gradient
  // Degenerate image is a no-op, not a crash.
  RgbImage empty;
  apply_menu_scrim(empty);
  CHECK(empty.rgb.empty());
}

TEST_CASE("main menu layout: boxes in viewport, no overlaps, body wraps",
          "[ui][menu]") {
  Fonts fonts = load_fonts();
  if (!fonts.ok) SKIP("system CJK/Latin fonts unavailable");
  const int kW = 1280, kH = 720;
  MenuLayout ml = build_menu(fonts, kW, kH);
  const char* ids[] = {"menu_title_block", "menu_announce_card",
                       "menu_announce_body", "menu_announce_foot",
                       "menu_click_hint",  "menu_version",
                       "menu_loading",     "menu_loading_fill"};
  for (const char* id : ids) {
    auto it = ml.layout.find(id);
    REQUIRE(it != ml.layout.end());
    const UiRect& r = it->second.border;
    CHECK(r.x >= 0);
    CHECK(r.y >= 0);
    CHECK(r.x + r.w <= kW + 0.5f);
    CHECK(r.y + r.h <= kH + 0.5f);
    CHECK(r.w > 0);
    CHECK(r.h > 0);
  }
  // Key blocks pairwise disjoint (announcement body vs footer is
  // the regression this batch caught: fixed-width text measured
  // at viewport width under-reported its height).
  const char* blocks[] = {"menu_title_block", "menu_announce_card",
                          "menu_click_hint", "menu_version",
                          "menu_loading"};
  for (int i = 0; i < 5; ++i)
    for (int j = i + 1; j < 5; ++j)
      CHECK_FALSE(overlaps(ml.layout[blocks[i]].border,
                           ml.layout[blocks[j]].border));
  const UiRect& body = ml.layout["menu_announce_body"].border;
  const UiRect& foot = ml.layout["menu_announce_foot"].border;
  CHECK(foot.y >= body.y + body.h - 0.5f);
  // Body really wrapped: height covers at least 6 lines at 16px.
  CHECK(body.h >= 6 * 16);
  // Progress fill is 62% of the bar width.
  const UiRect& bar = ml.layout["menu_loading_bar"].border;
  const UiRect& fill = ml.layout["menu_loading_fill"].border;
  CHECK(std::fabs(fill.w / bar.w - 0.62f) < 0.01f);
  // Key texts present as draw commands; announcement body is
  // emitted as multiple wrapped lines.
  int body_lines = 0;
  bool has_title = false, has_click = false, has_pct = false;
  for (const DrawCmd& c : ml.cmds) {
    if (c.kind != DrawKind::Text) continue;
    if (c.text == "无忧无虑的自然生活") has_title = true;
    if (c.text == "点击进入游戏") has_click = true;
    if (c.text == "62%") has_pct = true;
    if (c.rect.x >= body.x - 0.5f && c.rect.y >= body.y - 0.5f &&
        c.rect.y < body.y + body.h && c.font_size == 16)
      ++body_lines;
  }
  CHECK(has_title);
  CHECK(has_click);
  CHECK(has_pct);
  CHECK(body_lines >= 6);
}

TEST_CASE("main menu composite over software-render background",
          "[ui][menu]") {
  Fonts fonts = load_fonts();
  if (!fonts.ok) SKIP("system CJK/Latin fonts unavailable");
  const int kW = 1280, kH = 720;
  std::vector<wf::render::SoftTriangle> tris;
  std::vector<wf::render::SoftMaterial> mats;
  REQUIRE(wf::render::build_saltflat_reference_scene(tris, mats));
  MenuLayout ml = build_menu(fonts, kW, kH);

  auto composite = [&]() {
    wf::render::SoftCamera cam;
    wf::render::SoftImage bg = wf::render::render_software(
        tris, mats, cam, wf::render::soft_environment_at(18.7f), kW, kH);
    RgbImage img;
    img.width = kW;
    img.height = kH;
    img.rgb = bg.rgb;
    apply_menu_scrim(img);
    RgbImage scrimmed = img;
    GlyphConsumeStats stats;
    rasterize_draw_list_glyphs_into(ml.cmds, img, fonts.cjk, &fonts.latin,
                                    &stats);
    return std::tuple<RgbImage, RgbImage, GlyphConsumeStats>(
        std::move(img), std::move(scrimmed), stats);
  };
  auto [img1, bg1, stats1] = composite();
  auto [img2, bg2, stats2] = composite();
  // Deterministic double run, byte-identical (bool compare avoids
  // Catch2 expanding whole byte vectors on failure).
  CHECK(img1.fnv1a() == img2.fnv1a());
  CHECK(img1.rgb.size() == img2.rgb.size());
  CHECK(std::memcmp(img1.rgb.data(), img2.rgb.data(), img1.rgb.size()) ==
        0);
  CHECK(stats1.glyphs_missing == 0);
  CHECK(stats1.glyphs_drawn > 150);
  CHECK(stats1.ink_pixels > 10000);
  // UI actually changed pixels in each key region vs scrimmed bg.
  CHECK(diff_in(img1, bg1, ml.layout["menu_title_block"].border) > 2000);
  CHECK(diff_in(img1, bg1, ml.layout["menu_announce_card"].border) >
        5000);
  CHECK(diff_in(img1, bg1, ml.layout["menu_click_hint"].border) > 300);
  CHECK(diff_in(img1, bg1, ml.layout["menu_loading"].border) > 1000);
  CHECK(diff_in(img1, bg1, ml.layout["menu_version"].border) > 100);
}
