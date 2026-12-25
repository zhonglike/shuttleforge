// Main-menu composite evidence renderer (2026-12-25).
// Salt-flat software-render background (simplified box geometry,
// NOT formal assets / NOT GPU output) + menu scrim (vignette +
// gradients) + UI layout (ui_layout_widgets) with real font
// advances + draw-list Text commands consumed as real glyphs
// (ui_glyph_raster). Example only, NOT formal menu art and NOT a
// finished game menu; "menu stage does not load the world" is
// game-side semantics, this tool only composites. System fonts
// are read read-only; no font file is bundled or redistributed.
// Usage: ui_main_menu_demo <out.png> [cjk.ttc] [latin.ttf]
#include <chrono>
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
    std::fprintf(stderr, "usage: ui_main_menu_demo <out.png> [cjk] [latin]\n");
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
  std::printf("cjk: %s upem=%d cff=%d cid=%d\n", cjk.family_name().c_str(),
              cjk.units_per_em(), cjk.is_cff(), cjk.is_cid_keyed());
  if (latin)
    std::printf("latin fallback: %s upem=%d\n", latin->family_name().c_str(),
                latin->units_per_em());

  const int kW = 1280, kH = 720;
  // Background: salt-flat reference scene, sunset hour, 2x2 SSAA.
  std::vector<wf::render::SoftTriangle> tris;
  std::vector<wf::render::SoftMaterial> mats;
  if (!wf::render::build_saltflat_reference_scene(tris, mats)) {
    std::fprintf(stderr, "saltflat scene build failed\n");
    return 1;
  }
  const auto t0 = std::chrono::steady_clock::now();
  wf::render::SoftCamera cam;  // composed reference view toward sunset
  wf::render::SoftImage bg = wf::render::render_software_aa(
      tris, mats, cam, wf::render::soft_environment_at(18.7f), kW, kH,
      1024, /*ssaa2x2=*/true);
  const auto t1 = std::chrono::steady_clock::now();
  std::printf("background tris=%zu ssaa_ms=%.0f bg_fnv=%016llx\n",
              tris.size(),
              std::chrono::duration<double, std::milli>(t1 - t0).count(),
              static_cast<unsigned long long>(bg.fnv1a()));

  using namespace wf::ui;
  RgbImage img;
  img.width = kW;
  img.height = kH;
  img.rgb = bg.rgb;
  apply_menu_scrim(img);

  TextMeasurer metrics = make_font_text_measurer(cjk, latin);
  wf::l10n::AccessibilitySettings a11y;
  Node menu = build_main_menu_example(kW, kH, 0.62f);
  LayoutMap layout;
  layout_tree(menu, {0, 0, static_cast<float>(kW), static_cast<float>(kH)},
              metrics, layout);
  std::vector<DrawCmd> cmds;
  generate_draw_list(menu, layout, metrics, a11y, cmds);
  GlyphConsumeStats stats;
  rasterize_draw_list_glyphs_into(cmds, img, cjk, latin, &stats);
  std::printf(
      "menu cmds=%zu text=%d glyphs=%d empty=%d missing=%d ink=%ld "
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
