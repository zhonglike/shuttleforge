// Font parsing + CPU raster reference tests (2026-12-25).
// Real system fonts are read-only test inputs when present
// (DejaVu Sans TTF glyf, Noto Sans CJK TTC CFF/Type2 CID);
// no font file is bundled or redistributed. A synthetic CFF
// font builder covers non-CID/CID structures, charset and
// encoding formats, FDSelect formats, Type2 operators, and
// named rejections. No hinting execution / color fonts /
// shaping; GPU text NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/font_raster.h"
#include "weftforge/framework/ui_layout_widgets.h"

using namespace wf::font;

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
std::optional<Font> load_first(std::initializer_list<const char*> paths) {
  for (const char* p : paths) {
    auto bytes = read_file(p);
    if (bytes.empty()) continue;
    auto res = FontParser::parse(std::move(bytes));
    if (res.ok()) return std::move(res.font);
  }
  return std::nullopt;
}
long coverage_sum(const GlyphBitmap& b) {
  long s = 0;
  for (auto v : b.coverage) s += v;
  return s;
}
bool rects_overlap(const AtlasRect& a, const AtlasRect& b) {
  if (a.w <= 0 || b.w <= 0) return false;
  return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h &&
         b.y < a.y + a.h;
}
}  // namespace

TEST_CASE("font named rejections on synthetic bad files", "[font][parse]") {
  auto empty = FontParser::parse({});
  CHECK(empty.error == FontError::Truncated);
  std::vector<std::uint8_t> otto(64, 0);
  std::memcpy(otto.data(), "OTTO", 4);
  // OTTO with zero tables: first required table is named.
  auto otto_res = FontParser::parse(otto);
  CHECK(otto_res.error == FontError::MissingTable);
  CHECK(otto_res.detail == "head");
  std::vector<std::uint8_t> junk(64, 0xAB);
  CHECK(FontParser::parse(junk).error == FontError::BadSfntVersion);
  // Valid sfnt header, zero tables -> first required table named.
  std::vector<std::uint8_t> bare(12, 0);
  bare[1] = 1;  // 0x00010000
  auto bare_res = FontParser::parse(bare);
  CHECK(bare_res.error == FontError::MissingTable);
  CHECK(bare_res.detail == "head");
  // TTC with out-of-range index.
  std::vector<std::uint8_t> ttc(16, 0);
  std::memcpy(ttc.data(), "ttcf", 4);
  ttc[11] = 1;  // numFonts = 1
  CHECK(FontParser::parse(ttc, 5).error ==
        FontError::TtcIndexOutOfRange);
}

TEST_CASE("font parse + cmap + metrics on system TTF", "[font][parse]") {
  auto font = load_first({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/liberation/"
                          "LiberationSans-Regular.ttf",
                          "/usr/share/fonts/truetype/noto/"
                          "NotoSans-Regular.ttf"});
  if (!font) {
    WARN("no system TTF present; real-font checks skipped");
    return;
  }
  CHECK(font->units_per_em() >= 1000);
  CHECK(font->num_glyphs() > 100);
  CHECK(!font->family_name().empty());
  INFO("family=" << font->family_name() << " upem=" << font->units_per_em()
                 << " glyphs=" << font->num_glyphs()
                 << " kerning=" << font->kerning_source());
  std::uint16_t a = font->glyph_id('A');
  CHECK(a != 0);
  CHECK(font->glyph_id('a') != 0);
  CHECK(font->glyph_id('a') != a);
  CHECK(font->glyph_id(0x10FFFE) == 0);  // unmapped -> .notdef
  CHECK(font->advance_units(a) > 0);
  // Proportional advances: i narrower than m, space has advance.
  CHECK(font->advance_px('i', 100) < font->advance_px('m', 100));
  CHECK(font->advance_px(' ', 100) > 0);
  CHECK(font->advance_px('A', 0) == 0);
  // Kerning never widens AV in these fonts (0 when no kern table).
  CHECK(font->kerning_units(font->glyph_id('A'), font->glyph_id('V')) <= 0);
  // Truncated copy of a real font must not parse as Ok.
  auto bytes = read_file("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
  if (bytes.size() > 4096) {
    bytes.resize(bytes.size() / 3);
    CHECK(FontParser::parse(std::move(bytes)).error != FontError::Ok);
  }
}

TEST_CASE("font outlines: simple, counter, composite, empty",
          "[font][outline]") {
  auto font = load_first({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/liberation/"
                          "LiberationSans-Regular.ttf"});
  if (!font) {
    WARN("no system TTF present; outline checks skipped");
    return;
  }
  Outline oa;
  REQUIRE(font->outline(font->glyph_id('A'), oa) == FontError::Ok);
  CHECK(oa.contours.size() >= 2);  // outer + counter hole
  std::size_t pts = 0;
  for (auto& c : oa.contours) pts += c.points.size();
  CHECK(pts >= 10);
  float cap = oa.y_max - oa.y_min;
  CHECK(cap > 0.5f * font->units_per_em());
  CHECK(cap < 1.0f * font->units_per_em());
  CHECK(oa.y_min > -0.05f * font->units_per_em());  // sits on baseline

  Outline oe, oacute;
  REQUIRE(font->outline(font->glyph_id('e'), oe) == FontError::Ok);
  // U+00E9 e-acute: composite in DejaVu/Liberation.
  REQUIRE(font->outline(font->glyph_id(0x00E9), oacute) == FontError::Ok);
  CHECK(!oacute.empty());
  CHECK(oacute.y_max > oe.y_max);  // accent rises above x-height

  Outline ospace;
  REQUIRE(font->outline(font->glyph_id(' '), ospace) == FontError::Ok);
  CHECK(ospace.empty());
  Outline obad;
  CHECK(font->outline(static_cast<std::uint16_t>(font->num_glyphs()),
                      obad) == FontError::GlyphOutOfRange);
}

TEST_CASE("font CJK CFF/Type2 via TTC index + cmap format 12",
          "[font][cjk][cff]") {
  auto bytes =
      read_file("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
  if (bytes.empty()) {
    WARN("Noto CJK TTC not present; CJK checks skipped");
    return;
  }
  // TTC index 2 is the SC face in NotoSansCJK-Regular.ttc.
  auto res = FontParser::parse(bytes, 2);
  REQUIRE(res.ok());
  const Font& font = *res.font;
  INFO("family=" << font.family_name() << " upem=" << font.units_per_em()
                 << " ros=" << font.cff_registry() << "/"
                 << font.cff_ordering() << "+" << font.cff_supplement());
  CHECK(font.is_cff());
  CHECK(font.is_cid_keyed());
  CHECK(font.cff_registry() == "Adobe");
  CHECK(font.cff_ordering() == "Identity");
  CHECK(font.cff_charset_format() == 2);
  CHECK(font.cff_font_dict_count() >= 2);
  CHECK(font.units_per_em() == 1000);
  std::uint16_t zhong = font.glyph_id(0x4E2D);  // 中
  std::uint16_t wen = font.glyph_id(0x6587);    // 文 (whole-glyph subr)
  std::uint16_t yin = font.glyph_id(0x5F15);    // 引 (hintmask)
  std::uint16_t yong = font.glyph_id(0x6C38);   // 永
  CHECK(zhong != 0);
  CHECK(wen != 0);
  CHECK(yin != 0);
  CHECK(yong != 0);
  CHECK(zhong != wen);
  // Identity charset: CID equals glyph id in this font.
  CHECK(font.glyph_charset_id(zhong).value_or(0) == zhong);
  CHECK(font.glyph_name(zhong).empty());  // CID: no glyph names
  // Full-width advance and charstring width both 1em.
  CHECK(font.advance_px(0x4E2D, 100.0f) > 90.0f);
  CHECK(font.advance_px(0x4E2D, 100.0f) < 110.0f);
  for (std::uint16_t gid : {zhong, wen, yin, yong}) {
    Outline o;
    float width = 0;
    REQUIRE(font.outline(gid, o, &width) == FontError::Ok);
    CHECK(o.contours.size() >= 2);
    CHECK(std::fabs(width - font.advance_units(gid)) < 1.0f);
    // Contours are closed polylines inside the em box.
    CHECK(o.x_min > -100.0f);
    CHECK(o.x_max < 1100.0f);
    CHECK(o.y_min > -200.0f);
    CHECK(o.y_max < 1000.0f);
    for (const auto& c : o.contours) CHECK(c.points.size() >= 3);
  }
  // Bounds cross-checked against fontTools BoundsPen
  // (2026-12-25): 中 [96,-79,902,840], 永 [34,-78,965,838].
  Outline oz;
  REQUIRE(font.outline(zhong, oz) == FontError::Ok);
  CHECK(std::fabs(oz.x_min - 96) < 2);
  CHECK(std::fabs(oz.y_min + 79) < 2);
  CHECK(std::fabs(oz.x_max - 902) < 2);
  CHECK(std::fabs(oz.y_max - 840) < 2);
  GlyphBitmap bmp = rasterize_glyph(font, zhong, 64.0f);
  CHECK(bmp.width > 40);
  CHECK(bmp.height > 40);
  CHECK(coverage_sum(bmp) > 64L * 64 * 40);  // substantial ink
  // Space: empty outline, charstring width equals advance.
  Outline ospace;
  float space_width = 0;
  REQUIRE(font.outline(font.glyph_id(' '), ospace, &space_width) ==
          FontError::Ok);
  CHECK(ospace.empty());
  CHECK(std::fabs(space_width - font.advance_units(font.glyph_id(' '))) <
        1.0f);
  // Sampled glyphs across the whole font interpret cleanly.
  int sampled = 0;
  for (int gid = 0; gid < font.num_glyphs(); gid += 997) {
    Outline o;
    CHECK(font.outline(static_cast<std::uint16_t>(gid), o) ==
          FontError::Ok);
    ++sampled;
  }
  CHECK(sampled > 60);
  // Real CJK advances drive the UI measurer: two full-width
  // chars at 32px measure 64px, wrapping splits per character.
  wf::ui::TextMeasurer real;
  real.advance = [&font](std::uint32_t cp, float fs) {
    return font.advance_px(cp, fs);
  };
  auto w = wf::ui::measure_text("中文", real, 32.0f);
  REQUIRE(w.has_value());
  CHECK(std::fabs(*w - 64.0f) < 0.5f);
  auto lines = wf::ui::wrap_text("无忧无虑的自然生活", real, 32.0f, 100.0f);
  REQUIRE(lines.has_value());
  CHECK(lines->size() >= 3);
}

TEST_CASE("font coverage raster + SDF signs", "[font][raster]") {
  auto font = load_first({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/liberation/"
                          "LiberationSans-Regular.ttf"});
  if (!font) {
    WARN("no system TTF present; raster checks skipped");
    return;
  }
  GlyphBitmap a = rasterize_glyph(*font, font->glyph_id('A'), 48.0f);
  CHECK(a.width > 20);
  CHECK(a.height > 30);
  CHECK(a.bearing_y > 30);
  CHECK(a.advance_px > a.width * 0.7f);
  long ink = coverage_sum(a);
  // Ink area magnitude: between 15% and 85% of bbox at full coverage.
  long bbox_full = static_cast<long>(a.width) * a.height * 255;
  CHECK(ink > bbox_full * 15 / 100);
  CHECK(ink < bbox_full * 85 / 100);
  // Determinism.
  GlyphBitmap a2 = rasterize_glyph(*font, font->glyph_id('A'), 48.0f);
  bool deterministic = a.coverage == a2.coverage;
  CHECK(deterministic);
  // Space: empty bitmap, positive advance.
  GlyphBitmap sp = rasterize_glyph(*font, font->glyph_id(' '), 48.0f);
  CHECK(sp.empty());
  CHECK(sp.advance_px > 0);
  // 'o' counter: center pixel mostly empty, ring inked.
  GlyphBitmap o = rasterize_glyph(*font, font->glyph_id('o'), 64.0f);
  REQUIRE(!o.empty());
  int cx = o.width / 2, cy = o.height / 2;
  CHECK(o.coverage[static_cast<std::size_t>(cy) * o.width + cx] < 64);
  CHECK(coverage_sum(o) > 0);

  GlyphBitmap sdf = sdf_glyph(*font, font->glyph_id('A'), 48.0f, 6);
  REQUIRE(!sdf.empty());
  CHECK(sdf.width == a.width + 12);
  int mx = 0, mn = 255;
  for (auto v : sdf.coverage) {
    mx = std::max(mx, static_cast<int>(v));
    mn = std::min(mn, static_cast<int>(v));
  }
  // 'A' stroke half-width at 48px is ~2.5px, spread 6: peak
  // ~= (0.5 + 2.5/12) * 255 ~= 181. Sign/magnitude, not saturation.
  CHECK(mx > 160);
  CHECK(mn < 65);    // far outside (corners)
  CHECK(sdf.coverage[0] < 128);  // top-left corner outside
  // Full block U+2588 (when mapped) saturates deep inside.
  if (font->glyph_id(0x2588) != 0) {
    GlyphBitmap block = sdf_glyph(*font, font->glyph_id(0x2588), 48.0f, 6);
    int bmx = 0;
    for (auto v : block.coverage) bmx = std::max(bmx, static_cast<int>(v));
    CHECK(bmx > 240);
  }
}

TEST_CASE("font atlas packing non-overlap + skyline", "[font][atlas]") {
  // Synthetic skyline: mixed sizes never overlap, padding respected.
  std::vector<std::pair<int, int>> sizes = {
      {30, 40}, {10, 10}, {50, 20}, {12, 60}, {25, 25}, {8, 8}, {40, 15}};
  PackResult pack = pack_skyline(sizes, 128, 2);
  REQUIRE(pack.ok);
  for (std::size_t i = 0; i < sizes.size(); ++i) {
    CHECK(pack.rects[i].x >= 2);
    CHECK(pack.rects[i].x + pack.rects[i].w <= 126);
    for (std::size_t j = i + 1; j < sizes.size(); ++j) {
      AtlasRect padded_i{pack.rects[i].x - 2, pack.rects[i].y - 2,
                         pack.rects[i].w + 4, pack.rects[i].h + 4};
      CHECK(!rects_overlap(padded_i, pack.rects[j]));
    }
  }
  PackResult too_wide = pack_skyline({{500, 10}}, 128, 1);
  CHECK(!too_wide.ok);

  auto font = load_first({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/liberation/"
                          "LiberationSans-Regular.ttf"});
  if (!font) {
    WARN("no system TTF present; atlas glyph checks skipped");
    return;
  }
  std::vector<std::uint32_t> cps;
  for (std::uint32_t cp = 32; cp < 127; ++cp) cps.push_back(cp);
  cps.push_back(0x10FFFE);  // missing -> .notdef flagged
  GlyphAtlas atlas = build_atlas(*font, cps, 32.0f, 256, 1);
  CHECK(atlas.height > 0);
  CHECK(atlas.entries.size() == cps.size());
  CHECK(atlas.entries[0x10FFFE].missing);
  CHECK(!atlas.entries['A'].missing);
  long ink = 0;
  for (auto v : atlas.pixels) ink += v;
  CHECK(ink > 0);
  std::vector<AtlasRect> rects;
  for (auto& [cp, e] : atlas.entries)
    if (e.rect.w > 0) rects.push_back(e.rect);
  for (std::size_t i = 0; i < rects.size(); ++i)
    for (std::size_t j = i + 1; j < rects.size(); ++j)
      CHECK(!rects_overlap(rects[i], rects[j]));
  // SDF atlas variant.
  GlyphAtlas sdf_atlas = build_atlas(*font, {'A', 'B', 'g'}, 32.0f, 256, 2, 4);
  CHECK(sdf_atlas.sdf);
  CHECK(sdf_atlas.entries['A'].rect.w > 20);
}

TEST_CASE("font real advances drive UI text measurer", "[font][ui]") {
  auto font = load_first({"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                          "/usr/share/fonts/truetype/liberation/"
                          "LiberationSans-Regular.ttf"});
  if (!font) {
    WARN("no system TTF present; UI measurer checks skipped");
    return;
  }
  // Adapter: real font advances replace the named fake metrics.
  wf::ui::TextMeasurer real;
  real.advance = [&font](std::uint32_t cp, float fs) {
    return font->advance_px(cp, fs);
  };
  real.line_height_factor =
      static_cast<float>(font->ascender_units() - font->descender_units() +
                         font->line_gap_units()) /
      font->units_per_em();
  auto w = wf::ui::measure_text("Wii Shuttleforge", real, 32.0f);
  REQUIRE(w.has_value());
  float manual = 0;
  for (char ch : std::string("Wii Shuttleforge"))
    manual += font->advance_px(static_cast<std::uint32_t>(ch), 32.0f);
  CHECK(std::fabs(*w - manual) < 0.01f);
  // Real metrics differ from fake: 'W' much wider than 'i'.
  auto ww = wf::ui::measure_text("W", real, 32.0f);
  auto wi = wf::ui::measure_text("i", real, 32.0f);
  REQUIRE(ww.has_value());
  REQUIRE(wi.has_value());
  CHECK(*ww > *wi * 2.0f);
  // Wrap with real metrics produces multiple lines under a cap.
  auto lines = wf::ui::wrap_text("Shuttleforge native engine font raster",
                                 real, 24.0f, 160.0f);
  REQUIRE(lines.has_value());
  CHECK(lines->size() >= 2);
  for (auto& line : *lines) CHECK(line.width <= 160.0f + 24.0f);
}

// ------------------------------------------------ synthetic CFF
// Minimal CFF v1 font builder: 9 glyphs exercising width /
// stems / hintmask / subrs / flex / arithmetic / seac / bad
// charstrings, in non-CID and CID-keyed variants. Checksums
// are zero (the parser does not verify them).
namespace {
struct BB {
  std::vector<std::uint8_t> d;
  void u8(int v) { d.push_back(static_cast<std::uint8_t>(v)); }
  void u16(int v) { u8(v >> 8); u8(v); }
  void i16(int v) { u16(v & 0xFFFF); }
  void u32(std::uint32_t v) {
    u8(static_cast<int>(v >> 24));
    u8(static_cast<int>(v >> 16));
    u8(static_cast<int>(v >> 8));
    u8(static_cast<int>(v));
  }
  void tag(const char* t) { for (int i = 0; i < 4; ++i) u8(t[i]); }
  void raw(const std::vector<std::uint8_t>& v) {
    d.insert(d.end(), v.begin(), v.end());
  }
  void str(const std::string& s) {
    d.insert(d.end(), s.begin(), s.end());
  }
};
std::vector<std::uint8_t> cff_index(
    const std::vector<std::vector<std::uint8_t>>& entries) {
  BB b;
  b.u16(static_cast<int>(entries.size()));
  if (entries.empty()) return b.d;
  std::size_t total = 1;
  for (auto& e : entries) total += e.size();
  int off_size = total <= 255 ? 1 : (total <= 65535 ? 2 : 3);
  b.u8(off_size);
  std::size_t off = 1;
  auto put_off = [&](std::size_t v) {
    for (int i = off_size - 1; i >= 0; --i)
      b.u8(static_cast<int>(v >> (8 * i)));
  };
  put_off(off);
  for (auto& e : entries) {
    off += e.size();
    put_off(off);
  }
  for (auto& e : entries) b.raw(e);
  return b.d;
}
void dict_int(BB& b, int v) {
  b.u8(29);
  b.u32(static_cast<std::uint32_t>(v));
}
void dict_op(BB& b, int code) {
  if (code >= 1200) {
    b.u8(12);
    b.u8(code - 1200);
  } else {
    b.u8(code);
  }
}
std::vector<std::uint8_t> dict_entry(std::initializer_list<int> operands,
                                     int op) {
  BB b;
  for (int v : operands) dict_int(b, v);
  dict_op(b, op);
  return b.d;
}
std::vector<std::uint8_t> dict_real(const char* text) {
  BB b;
  b.u8(30);
  std::vector<int> nibbles;
  for (const char* p = text; *p; ++p) {
    if (*p >= '0' && *p <= '9') nibbles.push_back(*p - '0');
    else if (*p == '.') nibbles.push_back(0xA);
    else if (*p == '-') nibbles.push_back(0xE);
    else if (*p == 'E') nibbles.push_back(0xB);
  }
  nibbles.push_back(0xF);
  if (nibbles.size() % 2) nibbles.push_back(0xF);
  for (std::size_t i = 0; i < nibbles.size(); i += 2)
    b.u8((nibbles[i] << 4) | nibbles[i + 1]);
  return b.d;
}
void cs_num(BB& b, int v) {
  if (v >= -107 && v <= 107) {
    b.u8(v + 139);
  } else if (v >= 108 && v <= 1131) {
    int t = v - 108;
    b.u8(247 + t / 256);
    b.u8(t % 256);
  } else if (v >= -1131 && v <= -108) {
    int t = -v - 108;
    b.u8(251 + t / 256);
    b.u8(t % 256);
  } else {
    b.u8(28);
    b.i16(v);
  }
}
void cs_nums(BB& b, std::initializer_list<int> vs) {
  for (int v : vs) cs_num(b, v);
}
void cs_esc(BB& b, int op) {
  b.u8(12);
  b.u8(op);
}

std::vector<std::vector<std::uint8_t>> synth_charstrings() {
  std::vector<std::vector<std::uint8_t>> glyphs(9);
  {  // 0 .notdef box
    BB b;
    cs_nums(b, {0, 0});
    b.u8(21);
    cs_nums(b, {500, 0, 0, 700, -500, 0});
    b.u8(5);
    b.u8(14);
    glyphs[0] = b.d;
  }
  {  // 1 width + hstemhm + vstem operands + hintmask + rect
    BB b;
    cs_nums(b, {400, 0, 100, 200, 100});
    b.u8(18);              // hstemhm, 400 is width operand
    cs_nums(b, {50, 80});  // vstem operands before hintmask
    b.u8(19);              // hintmask, 3 hints -> 1 mask byte
    b.u8(0xE0);
    cs_nums(b, {100, 0});
    b.u8(21);
    cs_nums(b, {300, 0, 0, 300, -300, 0});
    b.u8(5);
    b.u8(14);
    glyphs[1] = b.d;
  }
  {  // 2 global + local subr path
    BB b;
    cs_num(b, -107);
    b.u8(29);  // callgsubr 0
    cs_num(b, -107);
    b.u8(10);  // callsubr 0
    b.u8(14);
    glyphs[2] = b.d;
  }
  {  // 3 arithmetic/stack ops, put/get, rect, hflex1, flex1
    BB b;
    cs_nums(b, {999, 1, 2, 2});
    cs_esc(b, 22);  // ifelse -> 999
    cs_esc(b, 18);  // drop
    cs_num(b, 16);
    cs_esc(b, 26);  // sqrt
    cs_esc(b, 18);
    cs_num(b, -5);
    cs_esc(b, 9);  // abs
    cs_esc(b, 18);
    cs_num(b, 5);
    cs_esc(b, 14);  // neg
    cs_esc(b, 18);
    cs_nums(b, {10, 4});
    cs_esc(b, 11);  // sub
    cs_esc(b, 18);
    cs_nums(b, {3, 4});
    cs_esc(b, 24);  // mul
    cs_esc(b, 18);
    cs_nums(b, {10, 4});
    cs_esc(b, 12);  // div
    cs_esc(b, 18);
    cs_nums(b, {1, 0});
    cs_esc(b, 3);  // and
    cs_esc(b, 18);
    cs_nums(b, {1, 0});
    cs_esc(b, 4);  // or
    cs_esc(b, 18);
    cs_num(b, 0);
    cs_esc(b, 5);  // not
    cs_esc(b, 18);
    cs_nums(b, {2, 2});
    cs_esc(b, 15);  // eq
    cs_esc(b, 18);
    cs_num(b, 7);
    cs_esc(b, 27);  // dup
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_nums(b, {1, 2});
    cs_esc(b, 28);  // exch
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_nums(b, {10, 20, 1});
    cs_esc(b, 29);  // index -> 10
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_nums(b, {1, 2, 3, 3, 1});
    cs_esc(b, 30);  // roll
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_esc(b, 18);
    cs_esc(b, 23);  // random (deterministic)
    cs_esc(b, 18);
    cs_nums(b, {30, 0});
    cs_esc(b, 20);  // put transient[0] = 30
    cs_num(b, 0);
    cs_esc(b, 21);  // get -> 30
    cs_num(b, 70);
    cs_esc(b, 10);  // add -> 100
    cs_num(b, 0);
    b.u8(21);  // rmoveto (100, 0)
    cs_nums(b, {100, 0, 0, 100, -100, 0});
    b.u8(5);
    cs_nums(b, {-100, 50});
    b.u8(21);  // rmoveto to (0, 150)
    cs_nums(b, {20, 10, 20, 10, 20, 20, 20, -10, 20});
    cs_esc(b, 36);  // hflex1, ends (120, 150)
    cs_nums(b, {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 20});
    cs_esc(b, 37);  // flex1, ends (120, 220)
    b.u8(14);
    glyphs[3] = b.d;
  }
  {  // 4 seac endchar -> named rejection
    BB b;
    cs_nums(b, {0, 0, 65, 66});
    b.u8(14);
    glyphs[4] = b.d;
  }
  {  // 5 line without moveto
    BB b;
    cs_nums(b, {10, 10});
    b.u8(5);
    b.u8(14);
    glyphs[5] = b.d;
  }
  {  // 6 callsubr index out of range
    BB b;
    cs_num(b, 9999);
    b.u8(10);
    b.u8(14);
    glyphs[6] = b.d;
  }
  {  // 7 hintmask mask byte truncated
    BB b;
    cs_nums(b, {0, 100});
    b.u8(1);   // hstem
    b.u8(19);  // hintmask, mask byte missing
    glyphs[7] = b.d;
  }
  {  // 8 width-only endchar, empty outline
    BB b;
    cs_num(b, 300);
    b.u8(14);
    glyphs[8] = b.d;
  }
  return glyphs;
}
std::vector<std::uint8_t> synth_global_subr() {
  BB b;
  cs_nums(b, {0, 0});
  b.u8(21);  // rmoveto
  cs_nums(b, {100, 50, 50, 100});
  b.u8(31);  // hvcurveto -> (150, 150)
  cs_nums(b, {-100, 50, 0, -50});
  b.u8(26);  // vvcurveto -> (200, 0)
  b.u8(11);  // return
  return b.d;
}
std::vector<std::uint8_t> synth_local_subr() {
  BB b;
  cs_nums(b, {50, 50, 20, 50, 50, 50, 50});
  cs_esc(b, 34);  // hflex -> (500, 0)
  cs_nums(b, {0, 50, 50, 50, 50, 0, -100, 0});
  b.u8(24);  // rcurveline -> (500, 100)
  cs_nums(b, {-20, -50, 0, -50, -50});
  b.u8(27);  // hhcurveto -> (400, 30)
  cs_nums(b, {-30, 0, 0, -100});
  b.u8(30);  // vhcurveto -> (300, 0)
  cs_nums(b, {-100, 0, -50, 50, -50, 50, -50, 0});
  b.u8(25);  // rlinecurve -> (50, 100)
  cs_nums(b, {-50, -100});
  b.u8(5);   // rlineto -> (0, 0)
  b.u8(11);  // return
  return b.d;
}
std::vector<std::uint8_t> synth_private(int default_w, int nominal_w,
                                        bool has_subrs) {
  BB b;
  b.raw(dict_entry({default_w}, 20));
  b.raw(dict_entry({nominal_w}, 21));
  if (has_subrs) b.raw(dict_entry({18}, 19));  // Subrs after this DICT
  return b.d;
}
std::vector<std::uint8_t> synth_charset(int format, bool cid) {
  BB b;
  b.u8(format);
  if (format == 0) {
    if (cid) {
      for (int v = 100; v <= 107; ++v) b.u16(v);
    } else {
      for (int v : {391, 392, 10, 11, 12, 13, 14, 15}) b.u16(v);
    }
  } else if (cid) {
    b.u16(100);
    if (format == 1) b.u8(7); else b.u16(7);
  } else {
    b.u16(391);
    if (format == 1) b.u8(1); else b.u16(1);
    b.u16(10);
    if (format == 1) b.u8(5); else b.u16(5);
  }
  return b.d;
}
std::vector<std::uint8_t> synth_encoding(int format) {
  BB b;
  if (format == 0) {
    b.u8(0);
    b.u8(3);
    b.u8(65);
    b.u8(66);
    b.u8(67);
  } else {
    b.u8(1);
    b.u8(1);
    b.u8(65);
    b.u8(2);
  }
  return b.d;
}
std::vector<std::uint8_t> synth_fdselect(int format) {
  BB b;
  if (format == 0) {
    b.u8(0);
    for (int gid = 0; gid < 9; ++gid) b.u8(gid < 4 ? 0 : 1);
  } else {
    b.u8(3);
    b.u16(2);
    b.u16(0);
    b.u8(0);
    b.u16(4);
    b.u8(1);
    b.u16(9);  // sentinel
  }
  return b.d;
}

struct SynthFont {
  std::vector<std::uint8_t> bytes;
  std::size_t cff_off = 0, charset_off = 0, charstrings_off = 0;
};

SynthFont build_synth_cff(int charset_format, int encoding_format,
                          bool cid, int fdselect_format = 3) {
  auto glyphs = synth_charstrings();
  auto charstrings_idx = cff_index(glyphs);
  auto gsubr_idx = cff_index({synth_global_subr()});
  auto local_idx = cff_index({synth_local_subr()});
  auto charset = synth_charset(charset_format, cid);
  auto encoding = synth_encoding(encoding_format);
  auto private0 = synth_private(600, 100, true);
  auto private1 = synth_private(700, 200, false);
  std::vector<std::string> string_list =
      cid ? std::vector<std::string>{"AdobeTest", "IdentityTest",
                                     "AlphaGlyph", "BetaGlyph"}
          : std::vector<std::string>{"AlphaGlyph", "BetaGlyph"};
  std::vector<std::vector<std::uint8_t>> string_entries;
  for (auto& s : string_list)
    string_entries.emplace_back(s.begin(), s.end());
  auto name_idx = cff_index({std::vector<std::uint8_t>{'S', 'y', 'n', 't',
                                                       'h', 'C', 'F', 'F'}});
  auto string_idx = cff_index(string_entries);
  auto fdselect = synth_fdselect(fdselect_format);

  auto make_top = [&](int charset_o, int encoding_o, int charstrings_o,
                      int private_o, int fdarray_o, int fdselect_o) {
    BB b;
    b.raw(dict_entry({2}, 1206));  // CharstringType 2
    BB fm;
    fm.raw(dict_real("0.001"));
    fm.raw(dict_real("0"));
    fm.raw(dict_real("0"));
    fm.raw(dict_real("0.001"));
    fm.raw(dict_real("0"));
    fm.raw(dict_real("0"));
    dict_op(fm, 1207);  // FontMatrix
    b.raw(fm.d);
    b.raw(dict_entry({charset_o}, 15));
    b.raw(dict_entry({encoding_o}, 16));
    b.raw(dict_entry({charstrings_o}, 17));
    if (cid) {
      b.raw(dict_entry({391, 392, 0}, 1230));  // ROS
      b.raw(dict_entry({fdarray_o}, 1236));
      b.raw(dict_entry({fdselect_o}, 1237));
    } else {
      b.raw(dict_entry({static_cast<int>(private0.size()), private_o},
                       18));
    }
    return b.d;
  };
  auto make_fd = [&](int private_size, int private_o, int name_sid) {
    BB b;
    b.raw(dict_entry({private_size, private_o}, 18));
    b.raw(dict_entry({name_sid}, 1238));  // FontName
    return b.d;
  };
  // Layout with fixed-size DICT operands: measure, then fill.
  auto top_measure = make_top(0, 0, 0, 0, 0, 0);
  auto top_idx_measure = cff_index({top_measure});
  auto fd_measure = make_fd(0, 0, 0);
  auto fdarray_measure = cff_index({fd_measure, fd_measure});
  std::size_t pos = 4;
  pos += name_idx.size();
  pos += top_idx_measure.size();
  pos += string_idx.size();
  pos += gsubr_idx.size();
  std::size_t charset_o = pos;
  pos += charset.size();
  std::size_t encoding_o = pos;
  pos += encoding.size();
  std::size_t charstrings_o = pos;
  pos += charstrings_idx.size();
  std::size_t tail = pos;
  std::size_t fdarray_o = tail;
  std::size_t fdselect_o = tail + fdarray_measure.size();
  std::size_t private0_o =
      cid ? fdselect_o + fdselect.size() : tail;
  std::size_t private1_o = private0_o + private0.size() + local_idx.size();

  BB cff;
  cff.u8(1);
  cff.u8(0);
  cff.u8(4);
  cff.u8(2);
  cff.raw(name_idx);
  cff.raw(cff_index({make_top(static_cast<int>(charset_o),
                               static_cast<int>(encoding_o),
                               static_cast<int>(charstrings_o),
                               static_cast<int>(private0_o),
                               static_cast<int>(fdarray_o),
                               static_cast<int>(fdselect_o))}));
  cff.raw(string_idx);
  cff.raw(gsubr_idx);
  cff.raw(charset);
  cff.raw(encoding);
  cff.raw(charstrings_idx);
  if (cid) {
    cff.raw(cff_index({make_fd(static_cast<int>(private0.size()),
                                static_cast<int>(private0_o), 393),
                       make_fd(static_cast<int>(private1.size()),
                               static_cast<int>(private1_o), 394)}));
    cff.raw(fdselect);
  }
  cff.raw(private0);
  cff.raw(local_idx);
  if (cid) cff.raw(private1);

  // sfnt wrapper: head/maxp/hhea/hmtx/cmap/CFF
  BB head;
  for (int i = 0; i < 54; ++i) head.u8(0);
  head.d[12] = 0x5F;
  head.d[13] = 0x0F;
  head.d[14] = 0x3C;
  head.d[15] = 0xF5;
  head.d[18] = 1000 >> 8;
  head.d[19] = 1000 & 0xFF;
  BB maxp;
  maxp.u32(0x00005000);
  maxp.u16(9);
  BB hhea;
  for (int i = 0; i < 36; ++i) hhea.u8(0);
  hhea.d[4] = 800 >> 8;
  hhea.d[5] = 800 & 0xFF;
  hhea.d[6] = static_cast<std::uint8_t>((-200) >> 8);
  hhea.d[7] = static_cast<std::uint8_t>(-200);
  hhea.d[35] = 9;
  BB hmtx;
  for (int i = 0; i < 9; ++i) {
    hmtx.u16(600);
    hmtx.i16(0);
  }
  BB cmap;
  cmap.u16(0);
  cmap.u16(1);
  cmap.u16(3);
  cmap.u16(10);
  cmap.u32(12);
  // format 4: A-B -> 1-2, U+4E2D -> 3, 0xFFFF -> 0
  cmap.u16(4);
  cmap.u16(40);
  cmap.u16(0);
  cmap.u16(6);
  cmap.u16(4);
  cmap.u16(1);
  cmap.u16(2);
  for (int v : {66, 0x4E2D, 0xFFFF}) cmap.u16(v);
  cmap.u16(0);
  for (int v : {65, 0x4E2D, 0xFFFF}) cmap.u16(v);
  cmap.i16(-64);
  cmap.i16(3 - 0x4E2D);
  cmap.i16(1);
  for (int i = 0; i < 3; ++i) cmap.u16(0);

  std::vector<std::pair<const char*, std::vector<std::uint8_t>>> tables = {
      {"head", head.d}, {"maxp", maxp.d}, {"hhea", hhea.d},
      {"hmtx", hmtx.d}, {"cmap", cmap.d}, {"CFF ", cff.d}};
  BB font;
  font.tag("OTTO");
  font.u16(static_cast<int>(tables.size()));
  font.u16(0);
  font.u16(0);
  font.u16(0);
  std::size_t table_data = 12 + tables.size() * 16;
  std::vector<std::size_t> offsets;
  std::size_t cursor = table_data;
  for (auto& [tag, data] : tables) {
    cursor = (cursor + 3) & ~std::size_t(3);
    offsets.push_back(cursor);
    cursor += data.size();
  }
  SynthFont out;
  for (std::size_t i = 0; i < tables.size(); ++i) {
    font.tag(tables[i].first);
    font.u32(0);
    font.u32(static_cast<std::uint32_t>(offsets[i]));
    font.u32(static_cast<std::uint32_t>(tables[i].second.size()));
    if (std::string(tables[i].first) == "CFF ") out.cff_off = offsets[i];
  }
  for (std::size_t i = 0; i < tables.size(); ++i) {
    while (font.d.size() < offsets[i]) font.u8(0);
    font.raw(tables[i].second);
  }
  out.bytes = font.d;
  out.charset_off = out.cff_off + charset_o;
  out.charstrings_off = out.cff_off + charstrings_o;
  return out;
}
}  // namespace

TEST_CASE("synthetic CFF non-CID charset/encoding formats",
          "[font][cff][synth]") {
  for (int charset_format : {0, 1, 2}) {
    auto synth = build_synth_cff(charset_format, charset_format % 2,
                                 false);
    auto res = FontParser::parse(synth.bytes);
    INFO("charset format " << charset_format << " error "
                           << font_error_name(res.error) << " "
                           << res.detail);
    REQUIRE(res.ok());
    const Font& font = *res.font;
    CHECK(font.is_cff());
    CHECK(!font.is_cid_keyed());
    CHECK(font.cff_font_name() == "SynthCFF");
    CHECK(font.cff_charset_format() == charset_format);
    CHECK(font.cff_encoding_kind() == 2);
    CHECK(font.cff_font_dict_count() == 1);
    CHECK(font.glyph_id('A') == 1);
    CHECK(font.glyph_id(0x4E2D) == 3);
    CHECK(font.cff_encoding_glyph(65).value_or(0) == 1);
    CHECK(font.cff_encoding_glyph(67).value_or(0) == 3);
    CHECK(!font.cff_encoding_glyph(68).has_value());
    CHECK(font.glyph_charset_id(1).value_or(0) == 391);
    CHECK(font.glyph_name(1) == "AlphaGlyph");
    CHECK(font.glyph_name(2) == "BetaGlyph");
    CHECK(font.glyph_name(3).empty());  // standard SID, not tabled

    Outline o1;
    float w1 = 0;
    REQUIRE(font.outline(1, o1, &w1) == FontError::Ok);
    CHECK(std::fabs(w1 - 500.0f) < 0.01f);  // nominal 100 + 400
    CHECK(o1.contours.size() == 1);
    CHECK(std::fabs(o1.x_min - 100) < 0.01f);
    CHECK(std::fabs(o1.x_max - 400) < 0.01f);
    CHECK(std::fabs(o1.y_min - 0) < 0.01f);
    CHECK(std::fabs(o1.y_max - 300) < 0.01f);

    Outline o2;
    float w2 = 0;
    REQUIRE(font.outline(2, o2, &w2) == FontError::Ok);
    CHECK(std::fabs(w2 - 600.0f) < 0.01f);  // default width
    CHECK(o2.contours.size() == 1);
    CHECK(o2.x_min > -1.0f);
    CHECK(o2.x_max > 550.0f);
    CHECK(o2.y_max > 90.0f);
    CHECK(o2.y_min > -1.0f);

    Outline o3;
    REQUIRE(font.outline(3, o3) == FontError::Ok);
    CHECK(o3.contours.size() == 2);
    CHECK(std::fabs(o3.x_min - 0) < 1.0f);
    CHECK(std::fabs(o3.x_max - 200) < 1.0f);
    CHECK(o3.y_max > 200.0f);

    Outline obad;
    CHECK(font.outline(4, obad) == FontError::SeacUnsupported);
    CHECK(font.outline(5, obad) == FontError::BadCharstring);
    CHECK(font.outline(6, obad) == FontError::BadCharstring);
    CHECK(font.outline(7, obad) == FontError::BadCharstring);
    Outline o8;
    float w8 = 0;
    REQUIRE(font.outline(8, o8, &w8) == FontError::Ok);
    CHECK(o8.empty());
    CHECK(std::fabs(w8 - 400.0f) < 0.01f);  // nominal 100 + 300
    // Raster + SDF + atlas reuse the CFF outline path.
    GlyphBitmap bmp = rasterize_glyph(font, 1, 64.0f);
    CHECK(bmp.width > 10);
    CHECK(coverage_sum(bmp) > 0);
    GlyphAtlas atlas = build_atlas(font, {'A', 'B'}, 32.0f, 128, 1);
    CHECK(atlas.entries['A'].rect.w > 0);
    CHECK(!atlas.entries['A'].missing);
  }
}

TEST_CASE("synthetic CFF CID-keyed FDArray/FDSelect formats",
          "[font][cff][synth]") {
  for (int fdselect_format : {0, 3}) {
    auto synth = build_synth_cff(2, 1, true, fdselect_format);
    auto res = FontParser::parse(synth.bytes);
    INFO("fdselect format " << fdselect_format << " error "
                            << font_error_name(res.error) << " "
                            << res.detail);
    REQUIRE(res.ok());
    const Font& font = *res.font;
    CHECK(font.is_cff());
    CHECK(font.is_cid_keyed());
    CHECK(font.cff_registry() == "AdobeTest");
    CHECK(font.cff_ordering() == "IdentityTest");
    CHECK(font.cff_supplement() == 0);
    CHECK(font.cff_font_dict_count() == 2);
    CHECK(font.glyph_charset_id(1).value_or(0) == 100);  // CID
    CHECK(font.glyph_charset_id(8).value_or(0) == 107);
    CHECK(font.glyph_name(1).empty());
    Outline o1;
    float w1 = 0;
    REQUIRE(font.outline(1, o1, &w1) == FontError::Ok);
    CHECK(std::fabs(w1 - 500.0f) < 0.01f);  // FD0 nominal 100 + 400
    Outline o2;
    REQUIRE(font.outline(2, o2) == FontError::Ok);  // FD0 local subr
    CHECK(o2.x_max > 550.0f);
    Outline o8;
    float w8 = 0;
    REQUIRE(font.outline(8, o8, &w8) == FontError::Ok);
    CHECK(o8.empty());
    CHECK(std::fabs(w8 - 500.0f) < 0.01f);  // FD1 nominal 200 + 300
    Outline obad;
    CHECK(font.outline(4, obad) == FontError::SeacUnsupported);
  }
}

TEST_CASE("synthetic CFF named rejections on mutated bytes",
          "[font][cff][synth]") {
  auto synth = build_synth_cff(0, 0, false);
  REQUIRE(FontParser::parse(synth.bytes).ok());
  {
    auto bytes = synth.bytes;
    bytes[synth.cff_off] = 2;  // CFF major version 2
    auto res = FontParser::parse(bytes);
    CHECK(res.error == FontError::CffUnsupported);
    CHECK(res.detail == "CFF2");
  }
  {
    auto bytes = synth.bytes;
    bytes[synth.cff_off] = 9;
    CHECK(FontParser::parse(bytes).error == FontError::BadCffData);
  }
  {
    auto bytes = synth.bytes;
    bytes[synth.charset_off] = 9;  // charset format
    CHECK(FontParser::parse(bytes).error == FontError::BadCffData);
  }
  {
    auto bytes = synth.bytes;
    bytes[synth.charstrings_off + 1] = 7;  // CharStrings count 9 -> 7
    auto res = FontParser::parse(bytes);
    CHECK(res.error == FontError::BadCffData);
  }
  {
    // Rename CFF table to CFF2 in the directory.
    auto bytes = synth.bytes;
    bool renamed = false;
    for (std::size_t i = 12; i + 4 <= bytes.size() && i < 12 + 6 * 16;
         i += 16) {
      if (std::memcmp(bytes.data() + i, "CFF ", 4) == 0) {
        std::memcpy(bytes.data() + i, "CFF2", 4);
        renamed = true;
      }
    }
    REQUIRE(renamed);
    CHECK(FontParser::parse(bytes).error == FontError::CffUnsupported);
  }
  {
    auto bytes = synth.bytes;
    bytes.resize(bytes.size() / 2);
    CHECK(FontParser::parse(bytes).error != FontError::Ok);
  }
}
