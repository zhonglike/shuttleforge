// Chinese HUD integration evidence renderer (2026-12-25).
// UI layout (ui_layout_widgets) + real font advances
// (make_font_text_measurer) + draw-list Text commands consumed as
// real CFF/TrueType glyphs (ui_glyph_raster). Example only, NOT
// formal game UI. System fonts are read read-only; no font file is
// bundled, copied, or redistributed by this tool.
// Usage: ui_hud_chinese_demo <out.png> [cjk.ttc] [latin.ttf]
#include <cmath>
#include <cstdio>
#include <fstream>
#include <vector>

#include "weftforge/framework/ui_glyph_raster.h"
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
}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    std::fprintf(stderr, "usage: ui_hud_chinese_demo <out.png> [cjk] [latin]\n");
    return 2;
  }
  const char* cjk_path = argc > 2 ? argv[2]
                                  : "/usr/share/fonts/opentype/noto/"
                                    "NotoSansCJK-Regular.ttc";
  const char* latin_path = argc > 3 ? argv[3]
                                    : "/usr/share/fonts/truetype/dejavu/"
                                      "DejaVuSans.ttf";
  // TTC index 2 is the SC face in NotoSansCJK-Regular.ttc.
  auto cjk_bytes = read_file(cjk_path);
  auto cjk_res = wf::font::FontParser::parse(cjk_bytes, 2);
  if (!cjk_res.ok()) cjk_res = wf::font::FontParser::parse(cjk_bytes, 0);
  if (!cjk_res.ok()) {
    std::fprintf(stderr, "cjk font parse failed: %s %s\n",
                 wf::font::font_error_name(cjk_res.error),
                 cjk_res.detail.c_str());
    return 1;
  }
  auto latin_res = wf::font::FontParser::parse(read_file(latin_path));
  const wf::font::Font& cjk = *cjk_res.font;
  const wf::font::Font* latin = latin_res.ok() ? &*latin_res.font : nullptr;
  std::printf("cjk: %s upem=%d cff=%d cid=%d asc=%d desc=%d\n",
              cjk.family_name().c_str(), cjk.units_per_em(), cjk.is_cff(),
              cjk.is_cid_keyed(), cjk.ascender_units(),
              cjk.descender_units());
  if (latin)
    std::printf("latin fallback: %s upem=%d\n", latin->family_name().c_str(),
                latin->units_per_em());

  using namespace wf::ui;
  const int kW = 960, kH = 540;
  TextMeasurer metrics = make_font_text_measurer(cjk, latin);
  wf::l10n::AccessibilitySettings a11y;
  Node hud = build_chinese_hud_example(kW, kH, a11y);
  LayoutMap layout;
  layout_tree(hud, {0, 0, static_cast<float>(kW), static_cast<float>(kH)},
              metrics, layout);
  std::vector<DrawCmd> cmds;
  generate_draw_list(hud, layout, metrics, a11y, cmds);

  // Dusk gradient backdrop (evidence scene, not a game frame):
  // deep blue-grey sky to dark green ground with a horizon band.
  RgbImage img;
  img.width = kW;
  img.height = kH;
  img.rgb.assign(static_cast<std::size_t>(kW) * kH * 3, 0);
  for (int y = 0; y < kH; ++y) {
    float t = static_cast<float>(y) / kH;
    float r, g, b;
    if (t < 0.62f) {  // sky
      float s = t / 0.62f;
      r = 0.10f + 0.20f * s;
      g = 0.16f + 0.16f * s;
      b = 0.26f + 0.08f * s;
    } else {  // ground
      float s = (t - 0.62f) / 0.38f;
      r = 0.16f - 0.06f * s;
      g = 0.22f - 0.08f * s;
      b = 0.15f - 0.05f * s;
    }
    for (int x = 0; x < kW; ++x) {
      std::size_t i = (static_cast<std::size_t>(y) * kW + x) * 3;
      img.rgb[i] = static_cast<std::uint8_t>(r * 255);
      img.rgb[i + 1] = static_cast<std::uint8_t>(g * 255);
      img.rgb[i + 2] = static_cast<std::uint8_t>(b * 255);
    }
  }
  GlyphConsumeStats stats;
  rasterize_draw_list_glyphs_into(cmds, img, cjk, latin, &stats);
  std::printf(
      "hud cmds=%zu text=%d glyphs=%d empty=%d missing=%d ink=%ld "
      "fnv=%016llx\n",
      cmds.size(), stats.text_cmds, stats.glyphs_drawn, stats.glyphs_empty,
      stats.glyphs_missing, stats.ink_pixels,
      static_cast<unsigned long long>(img.fnv1a()));

  wf::render::SoftImage soft;
  soft.width = img.width;
  soft.height = img.height;
  soft.rgb = img.rgb;
  std::vector<std::uint8_t> png = wf::render::soft_encode_png(soft);
  std::ofstream out(argv[1], std::ios::binary);
  if (!out) return 1;
  out.write(reinterpret_cast<const char*>(png.data()),
            static_cast<std::streamsize>(png.size()));
  std::printf("png=%zu bytes -> %s\n", png.size(), argv[1]);
  return out ? 0 : 1;
}
