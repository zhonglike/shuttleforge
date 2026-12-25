// Font raster evidence renderer (2026-12-25).
// Reads system fonts read-only (paths overridable via argv),
// renders mixed CJK/Latin lines + a size ladder + SDF glyphs to
// a PNG using wf::font coverage rasterization. No font file is
// bundled, copied, or redistributed by this tool.
// Usage: font_raster_demo [out.png] [cjk.ttc] [latin.ttf]
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/font_raster.h"
#include "weftforge/framework/text_layout.h"
#include "weftforge/render/software_render.h"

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

struct Canvas {
  int w, h;
  std::vector<std::uint8_t> rgb;
  Canvas(int w_, int h_, std::uint8_t r, std::uint8_t g, std::uint8_t b)
      : w(w_), h(h_), rgb(static_cast<std::size_t>(w_) * h_ * 3) {
    for (std::size_t i = 0; i + 2 < rgb.size(); i += 3) {
      rgb[i] = r; rgb[i + 1] = g; rgb[i + 2] = b;
    }
  }
  void blend(int x, int y, std::uint8_t cov, std::uint8_t r, std::uint8_t g,
             std::uint8_t b) {
    if (x < 0 || y < 0 || x >= w || y >= h || cov == 0) return;
    std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
    float t = cov / 255.0f;
    rgb[i] = static_cast<std::uint8_t>(rgb[i] * (1 - t) + r * t);
    rgb[i + 1] = static_cast<std::uint8_t>(rgb[i + 1] * (1 - t) + g * t);
    rgb[i + 2] = static_cast<std::uint8_t>(rgb[i + 2] * (1 - t) + b * t);
  }
};

// Draw one line; returns pen advance in px. Missing glyphs fall
// back to the secondary font when provided.
float draw_line(Canvas& cv, const wf::font::Font& primary,
                const wf::font::Font* fallback, const std::string& text,
                float x, float baseline_y, float px, std::uint8_t r,
                std::uint8_t g, std::uint8_t b) {
  auto decoded = wf::framework::decode_utf8(text);
  if (!decoded.ok()) return 0;
  float pen = x;
  std::uint16_t prev_gid = 0;
  const wf::font::Font* prev_font = nullptr;
  for (std::uint32_t cp : decoded.value()) {
    const wf::font::Font* font = &primary;
    std::uint16_t gid = primary.glyph_id(cp);
    if (gid == 0 && fallback && fallback->glyph_id(cp) != 0) {
      font = fallback;
      gid = fallback->glyph_id(cp);
    }
    if (prev_font == font && prev_gid != 0)
      pen += font->kerning_units(prev_gid, gid) * px / font->units_per_em();
    wf::font::GlyphBitmap bmp = wf::font::rasterize_glyph(*font, gid, px, 4);
    int origin_x = static_cast<int>(std::lround(pen)) + bmp.bearing_x;
    int origin_y = static_cast<int>(std::lround(baseline_y)) - bmp.bearing_y;
    for (int row = 0; row < bmp.height; ++row)
      for (int col = 0; col < bmp.width; ++col)
        cv.blend(origin_x + col, origin_y + row,
                 bmp.coverage[static_cast<std::size_t>(row) * bmp.width + col],
                 r, g, b);
    pen += bmp.advance_px;
    prev_gid = gid;
    prev_font = font;
  }
  return pen - x;
}
}  // namespace

int main(int argc, char** argv) {
  const char* out_path = argc > 1 ? argv[1] : "font_raster_evidence.png";
  const char* cjk_path = argc > 2
                             ? argv[2]
                             : "/usr/share/fonts/opentype/noto/"
                               "NotoSansCJK-Regular.ttc";
  const char* latin_path = argc > 3
                               ? argv[3]
                               : "/usr/share/fonts/truetype/dejavu/"
                                 "DejaVuSans.ttf";
  // TTC index 2 is the SC face in NotoSansCJK-Regular.ttc;
  // fall back to any face that parses (family printed below).
  auto cjk_bytes = read_file(cjk_path);
  auto cjk_res = wf::font::FontParser::parse(cjk_bytes, 2);
  if (!cjk_res.ok())
    cjk_res = wf::font::FontParser::parse(cjk_bytes, 0);
  auto latin_res = wf::font::FontParser::parse(read_file(latin_path));
  if (!latin_res.ok()) {
    std::fprintf(stderr, "latin font parse failed: %s %s\n",
                 wf::font::font_error_name(latin_res.error),
                 latin_res.detail.c_str());
    return 1;
  }
  const wf::font::Font& latin = *latin_res.font;
  const wf::font::Font* cjk = cjk_res.ok() ? &*cjk_res.font : nullptr;
  std::printf("latin: %s upem=%d glyphs=%d kerning=%s\n",
              latin.family_name().c_str(), latin.units_per_em(),
              latin.num_glyphs(), latin.kerning_source());
  if (cjk)
    std::printf(
        "cjk: %s upem=%d glyphs=%d kerning=%s cff=%d cid=%d "
        "ros=%s/%s+%d charsetfmt=%d fds=%zu\n",
        cjk->family_name().c_str(), cjk->units_per_em(),
        cjk->num_glyphs(), cjk->kerning_source(), cjk->is_cff(),
        cjk->is_cid_keyed(), cjk->cff_registry().c_str(),
        cjk->cff_ordering().c_str(), cjk->cff_supplement(),
        cjk->cff_charset_format(), cjk->cff_font_dict_count());
  else
    std::printf("cjk: unavailable (%s), Latin only\n",
                wf::font::font_error_name(cjk_res.error));

  Canvas cv(1100, 680, 18, 20, 26);
  const wf::font::Font& main_font = cjk ? *cjk : latin;
  const wf::font::Font* fb = cjk ? &latin : nullptr;
  float y = 84;
  if (cjk) {
    draw_line(cv, main_font, fb, "Shuttleforge 引擎字体 AaBbGg 0123456789", 40,
              y, 44, 240, 242, 245);
    y += 58;
    draw_line(cv, main_font, fb, "无忧无虑的自然生活 · 盐碱滩末班车 · 钻石沙滩",
              40, y, 34, 150, 200, 255);
    y += 40;
    draw_line(cv, main_font, fb,
              "CFF/Type2 CID 中文轮廓 · hintmask 只解析不执行", 40, y, 22,
              170, 220, 180);
  } else {
    // No parseable CJK font on this system: English evidence
    // only, no fake .notdef boxes passed off as Chinese.
    draw_line(cv, latin, nullptr, "Shuttleforge font raster AaBbGg 0123456789",
              40, y, 44, 240, 242, 245);
    y += 58;
    draw_line(cv, latin, nullptr,
              "CJK unavailable: no parseable CJK font on this system",
              40, y, 26, 150, 200, 255);
  }
  y += 52;
  draw_line(cv, latin, cjk, "DejaVu coverage raster: AV Wa gy Qj fi (no shaping)",
            40, y, 28, 255, 210, 140);
  // Size ladder.
  const float sizes[] = {12, 16, 20, 28, 40, 56};
  for (float px : sizes) {
    y += px + 14;
    draw_line(cv, main_font, fb, cjk ? "永 Ag 123" : "Ag Qgy 123", 40, y, px,
              220, 225, 230);
    char label[32];
    std::snprintf(label, sizeof(label), "%dpx", static_cast<int>(px));
    draw_line(cv, latin, nullptr, label, 420, y, 16, 120, 130, 145);
  }
  // SDF glyphs shown raw (grayscale distance ramp).
  y += 92;
  draw_line(cv, latin, nullptr, "SDF:", 40, y - 18, 18, 120, 130, 145);
  float sx = 110;
  const std::uint32_t sdf_cps[] = {'A', 'g', cjk ? 0x6C38u : std::uint32_t('Q')};
  for (std::uint32_t cp : sdf_cps) {  // A g 永/Q
    const wf::font::Font* font = &main_font;
    std::uint16_t gid = main_font.glyph_id(cp);
    if (gid == 0) { font = &latin; gid = latin.glyph_id(cp); }
    wf::font::GlyphBitmap sdf = wf::font::sdf_glyph(*font, gid, 56.0f, 8);
    for (int row = 0; row < sdf.height; ++row)
      for (int col = 0; col < sdf.width; ++col) {
        std::uint8_t v =
            sdf.coverage[static_cast<std::size_t>(row) * sdf.width + col];
        cv.blend(static_cast<int>(sx) + col,
                 static_cast<int>(y) - sdf.bearing_y + row, 255, v, v, v);
      }
    sx += sdf.width + 28;
  }

  wf::render::SoftImage img;
  img.width = cv.w;
  img.height = cv.h;
  img.rgb = cv.rgb;
  auto png = wf::render::soft_encode_png(img);
  std::FILE* f = std::fopen(out_path, "wb");
  if (!f) {
    std::fprintf(stderr, "cannot write %s\n", out_path);
    return 1;
  }
  std::fwrite(png.data(), 1, png.size(), f);
  std::fclose(f);
  std::printf("wrote %s (%zu bytes, %dx%d)\n", out_path, png.size(), cv.w,
              cv.h);
  return 0;
}
