// 104th cut B group: CFF Type2 charstring
// raster, real CJK pixels out. Reuses the
// wf::font Type2 interpreter + nonzero-winding
// raster (framework/font_raster.h) bridged to
// the cut-103 editor font reader (SC face
// selection, read-only system font). System
// Noto Sans CJK TTC glyphs (yong/yin/qing/hai)
// rasterise to alpha bitmaps with ink stats;
// strip evidence PNG written headlessly.
// Named refusals: glyf face, unmapped cp, bad
// pixel size, relative/personal font path,
// truncated bytes. Real window / GPU upload
// NOT_VERIFIED. Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Werror tests/test_editor104.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cjk104.h"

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
bool file_exists(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return in.good();
}
std::vector<std::uint8_t> read_all(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  return std::vector<std::uint8_t>(
      std::istreambuf_iterator<char>(in),
      std::istreambuf_iterator<char>());
}

namespace cjk = wf::editor::cjk104;

constexpr const char* kNoto =
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
constexpr const char* kDejaVu =
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
constexpr std::uint32_t kYong = 0x6C38;   // yong
constexpr std::uint32_t kYin = 0x5F15;    // yin
constexpr std::uint32_t kQing = 0x64CE;   // qing
constexpr std::uint32_t kHai = 0x6D77;    // hai
constexpr std::uint32_t kZhong = 0x4E2D;  // zhong
}  // namespace

int main() {
  check(cjk::kCffRasterPipeline, "cff pipeline flag");
  check(cjk::kType2InterpreterReused, "type2 reused flag");
  check(!cjk::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!cjk::kRealGpuVerified, "real gpu NOT_VERIFIED");
  check(!cjk::kFontCopied && !cjk::kFontBundled,
        "font never copied/bundled");
  check(!cjk::kHintingExecuted, "hinting not executed");
  check(!cjk::kSeacSupported, "seac named rejection, not faked");

  // Named path refusals (cut-103 policy reused).
  check(contains(cjk::open_system_cff_font_readonly("relative.ttc")
                     .error,
                 "FontPathNotAbsolute"),
        "relative font path refused by name");
  check(contains(
            cjk::open_system_cff_font_readonly("/home/x/font.ttc")
                .error,
            "FontPathPersonalDirectoryRefused"),
        "personal font path refused by name");
  check(contains(cjk::parse_cff_font_bytes({1, 2, 3}, "tiny").error,
                 "Truncated"),
        "truncated bytes refused by name");

  // Glyf face: named refusal on the CFF path.
  if (file_exists(kDejaVu)) {
    auto glyf = cjk::open_system_cff_font_readonly(kDejaVu);
    check(contains(glyf.error, "FontNotCff"),
          "glyf face refused by name on cff path");
  } else {
    std::printf("SKIP DejaVu not present\n");
  }

  if (!file_exists(kNoto)) {
    std::printf("SKIP Noto Sans CJK not present; checks=%d fail=%d\n",
                g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
  }

  cjk::CffFont font = cjk::open_system_cff_font_readonly(kNoto);
  check(font.ok(), "noto cff font opens read-only");
  if (!font.ok()) {
    std::printf("error=%s checks=%d fail=%d\n", font.error.c_str(),
                g_checks, g_fail);
    return 1;
  }
  const std::string desc = cjk::describe_font(font);
  std::printf("%s\n", desc.c_str());
  check(contains(desc, "cid=true"), "noto is CID-keyed CFF");
  check(contains(desc, "real_window=NOT_VERIFIED"),
        "describe keeps NOT_VERIFIED");
  check(font.meta.has_cff && !font.meta.has_glyf,
        "meta: cff, no glyf");
  check(font.font->units_per_em() == 1000, "upem 1000");
  check(font.font->cff_registry() == "Adobe", "ROS registry Adobe");
  check(font.font->cff_font_dict_count() >= 2, "FDArray present");

  // Real CJK glyphs: outline + alpha ink.
  const std::uint32_t cps[] = {kYong, kYin, kQing, kHai, kZhong};
  std::vector<cjk::GlyphRaster> glyphs;
  for (std::uint32_t cp : cps) {
    cjk::GlyphRaster g = cjk::rasterize_codepoint(font, cp, 96.0f);
    std::printf("%s\n", cjk::describe_glyph(g).c_str());
    check(g.ok(), "cjk glyph rasterises");
    check(g.glyph_id != 0, "glyph id nonzero");
    check(g.contour_count >= 1, "type2 contours present");
    check(g.point_count >= 12, "flattened points present");
    check(g.advance_units == 1000, "full-width advance 1em");
    check(std::fabs(g.charstring_width_units - 1000.0f) < 1.0f,
          "charstring width 1em");
    check(g.width >= 60 && g.width <= 110, "bitmap width sane");
    check(g.height >= 60 && g.height <= 110, "bitmap height sane");
    check(g.nonzero_pixels > 800, "substantial ink pixels");
    check(g.full_pixels > 400, "solid interior pixels");
    check(g.alpha_sum > g.nonzero_pixels * 128,
          "mean ink coverage > half");
    check(g.x_min > -100.0f && g.x_max < 1100.0f &&
              g.y_min > -200.0f && g.y_max < 1000.0f,
          "outline inside em box");
    glyphs.push_back(std::move(g));
  }
  // Distinct glyphs, distinct ink.
  check(glyphs[0].glyph_id != glyphs[3].glyph_id,
        "yong != hai glyph id");
  check(glyphs[0].alpha != glyphs[3].alpha,
        "yong bitmap != hai bitmap");
  check(glyphs[1].alpha != glyphs[2].alpha,
        "yin bitmap != qing bitmap");
  // Deterministic: same glyph, same pixels.
  cjk::GlyphRaster again =
      cjk::rasterize_codepoint(font, kYong, 96.0f);
  check(again.alpha == glyphs[0].alpha, "raster deterministic");
  // Smaller size still real ink, fewer pixels.
  cjk::GlyphRaster small =
      cjk::rasterize_codepoint(font, kYong, 24.0f);
  check(small.ok() && small.nonzero_pixels > 50 &&
            small.nonzero_pixels < glyphs[0].nonzero_pixels,
        "24px glyph ink scales down");
  // Space: empty outline, advance kept.
  cjk::GlyphRaster space =
      cjk::rasterize_codepoint(font, 0x20, 96.0f);
  check(space.ok() && space.empty() && space.nonzero_pixels == 0,
        "space empty, no ink faked");
  check(space.advance_units > 0, "space advance present");

  // Named refusals.
  check(contains(cjk::rasterize_codepoint(font, 0x10FFFF, 96.0f)
                     .error,
                 "CodepointUnmapped"),
        "unmapped cp refused by name");
  check(contains(cjk::rasterize_codepoint(font, kYong, 2.0f).error,
                 "PixelSizeOutOfRange"),
        "tiny px refused by name");
  check(contains(cjk::rasterize_codepoint(font, kYong, 999.0f).error,
                 "PixelSizeOutOfRange"),
        "huge px refused by name");
  cjk::CffFont bad;
  bad.error = "Cjk104:FontNotCff:test";
  check(contains(cjk::rasterize_codepoint(bad, kYong, 96.0f).error,
                 "FontNotUsable"),
        "unusable font refused by name");

  // Strip: yong yin qing hai at 96px by real advance.
  cjk::Strip strip = cjk::render_strip(
      font, {kYong, kYin, kQing, kHai}, 96.0f);
  check(strip.ok(), "strip renders");
  check(strip.width == 4 * 96, "strip width = 4 advances");
  check(strip.height >= 80 && strip.height <= 130,
        "strip height sane");
  check(strip.nonzero_pixels > 4000, "strip ink substantial");
  std::uint64_t glyph_ink = 0;
  for (const auto& g : strip.glyphs) glyph_ink += g.nonzero_pixels;
  check(strip.nonzero_pixels <= glyph_ink &&
            strip.nonzero_pixels > glyph_ink / 2,
        "strip ink matches glyph ink (no overlap loss)");
  check(contains(cjk::render_strip(font, {}, 96.0f).error,
                 "StripGlyphCountInvalid"),
        "empty strip refused by name");
  check(contains(
            cjk::render_strip(font, {kYong, 0x10FFFF}, 96.0f).error,
            "CodepointUnmapped"),
        "strip unmapped cp refused by name");

  // PNG encoder: signature, IHDR dims, size.
  std::vector<std::uint8_t> png =
      cjk::encode_gray_png(strip.width, strip.height, strip.alpha);
  check(png.size() > 100, "png encoded");
  check(png.size() < 200000, "png small volume");
  const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  bool sig_ok = png.size() >= 8;
  for (int i = 0; i < 8 && sig_ok; ++i) sig_ok = png[i] == sig[i];
  check(sig_ok, "png signature");
  auto be32 = [&png](std::size_t at) {
    return (static_cast<std::uint32_t>(png[at]) << 24) |
           (static_cast<std::uint32_t>(png[at + 1]) << 16) |
           (static_cast<std::uint32_t>(png[at + 2]) << 8) |
           png[at + 3];
  };
  check(png.size() > 24 && be32(16) ==
                                static_cast<std::uint32_t>(
                                    strip.width) &&
            be32(20) == static_cast<std::uint32_t>(strip.height),
        "png IHDR dimensions match strip");
  check(cjk::encode_gray_png(4, 4, {1, 2, 3}).empty(),
        "png bad canvas refused");
  check(contains(cjk::write_alpha_png("/nonexistent-dir-104/x.png",
                                      strip.width, strip.height,
                                      strip.alpha),
                 "PngOpenFailed"),
        "png bad path refused by name");

  // Evidence PNG under docs/reports (104 dir).
  const std::string dir = "docs/reports/m8-m11-advance104-20261227";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  const std::string path = dir + "/cjk104_yong-yinqing-hai_96px.png";
  const std::string werr = cjk::write_alpha_png(
      path, strip.width, strip.height, strip.alpha);
  check(werr.empty(), "evidence png written");
  std::vector<std::uint8_t> on_disk = read_all(path);
  check(on_disk.size() > 100 && on_disk.size() < 200000,
        "evidence png on disk, small");
  bool disk_sig = on_disk.size() >= 8;
  for (int i = 0; i < 8 && disk_sig; ++i)
    disk_sig = on_disk[i] == sig[i];
  check(disk_sig, "evidence png signature on disk");
  std::printf(
      "EVIDENCE png=%s bytes=%zu strip=%dx%d nonzero=%llu "
      "alpha_sum=%llu baseline=%d\n",
      path.c_str(), on_disk.size(), strip.width, strip.height,
      static_cast<unsigned long long>(strip.nonzero_pixels),
      static_cast<unsigned long long>(strip.alpha_sum),
      strip.baseline_y);

  std::printf("editor104 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
