// 105th cut B group: CJK raster really merged
// into a Dear ImGui font atlas (vendored docking
// 1.91.9b), headless. Cut-104 alpha bitmaps from
// the system Noto Sans CJK SC face (read-only, in
// place, never copied/bundled) are packed via
// AddCustomRectRegular beside the embedded
// default font, written into the built Alpha8
// atlas, read back pixel-exact, UV-checked,
// overlap-checked, RGBA32-alpha-checked, and
// hash-checked for determinism across two builds.
// A real ImGui frame draws the Chinese line via
// AddImage atlas UVs; its ImDrawData triangles
// are CPU-rasterised into evidence PNGs (frame +
// atlas). Named refusals: duplicate / unmapped /
// empty-bitmap codepoints, glyph count, canvas,
// text not in atlas, text exceeding canvas. Real
// window / GPU upload NOT_VERIFIED. Own main.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Werror tests/test_editor105.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cjk105.h"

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
bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[i] != sig[i]) return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

namespace cjk = wf::editor::cjk105;
namespace cjk104 = wf::editor::cjk104;

constexpr const char* kNoto =
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
// yong yin qing hai zhong wen bian ji
const std::vector<std::uint32_t> kCps = {
    0x6C38, 0x5F15, 0x64CE, 0x6D77,
    0x4E2D, 0x6587, 0x7F16, 0x8F91};
constexpr float kPx = 64.0f;
}  // namespace

int main() {
  check(cjk::kImGuiAtlasMerged, "atlas merged flag");
  check(cjk::kCustomRectApiUsed, "custom rect api flag");
  check(cjk::kDrawListSoftwareRasterised,
        "draw list cpu raster flag");
  check(!cjk::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!cjk::kGpuUploadVerified, "gpu upload NOT_VERIFIED");
  check(!cjk::kFontCopied && !cjk::kFontBundled,
        "font never copied/bundled");
  check(std::string(IMGUI_VERSION) == "1.91.9b",
        "vendored imgui 1.91.9b");

  if (!file_exists(kNoto)) {
    std::printf("SKIP Noto Sans CJK not present; checks=%d "
                "fail=%d\n",
                g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
  }
  cjk104::CffFont font =
      cjk104::open_system_cff_font_readonly(kNoto);
  check(font.ok(), "noto cff font opens read-only");
  if (!font.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                font.error.c_str(), g_checks, g_fail);
    return 1;
  }

  // Named refusals before any atlas exists.
  check(contains(cjk::merge_cjk_into_atlas(font, {}, kPx).error,
                 "GlyphCountInvalid"),
        "empty glyph list refused by name");
  check(contains(
            cjk::merge_cjk_into_atlas(font, {0x6C38, 0x6C38}, kPx)
                .error,
            "DuplicateCodepoint"),
        "duplicate codepoint refused by name");
  check(contains(
            cjk::merge_cjk_into_atlas(font, {0x10FFFF}, kPx).error,
            "CodepointUnmapped"),
        "unmapped codepoint refused by name");
  check(contains(
            cjk::merge_cjk_into_atlas(font, {0x20}, kPx).error,
            "EmptyGlyphBitmap"),
        "space empty bitmap refused by name");
  cjk104::CffFont bad;
  bad.error = "Cjk104:FontNotCff:test";
  check(contains(cjk::merge_cjk_into_atlas(bad, kCps, kPx).error,
                 "FontNotUsable"),
        "unusable font refused by name");

  // The real merge: 8 CJK glyphs + default font.
  cjk::AtlasMerge merge =
      cjk::merge_cjk_into_atlas(font, kCps, kPx);
  check(merge.ok(), "cjk glyphs merge into imgui atlas");
  if (!merge.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                merge.error.c_str(), g_checks, g_fail);
    return 1;
  }
  std::printf("%s\n", cjk::describe_merge(merge).c_str());
  check(contains(cjk::describe_merge(merge),
                 "gpu_upload=NOT_VERIFIED"),
        "describe keeps NOT_VERIFIED");
  check(merge.entries.size() == kCps.size(), "8 atlas entries");
  check(merge.tex_width >= 256 && merge.tex_height >= 64,
        "atlas texture size sane");
  check(merge.atlas->Fonts.Size == 1,
        "default font coexists in atlas");
  check(merge.atlas->IsBuilt(), "atlas IsBuilt");

  std::uint64_t cjk_ink = 0;
  std::uint64_t cjk_alpha = 0;
  for (std::size_t i = 0; i < merge.entries.size(); ++i) {
    const cjk::AtlasEntry& e = merge.entries[i];
    std::printf("%s\n", cjk::describe_entry(e).c_str());
    check(e.codepoint == kCps[i], "entry codepoint order");
    check(e.glyph_id != 0, "entry glyph id nonzero");
    check(e.rect_index >= 0, "entry rect index valid");
    check(e.x >= 0 && e.y >= 0 &&
              e.x + e.width <= merge.tex_width &&
              e.y + e.height <= merge.tex_height,
          "entry rect inside atlas");
    check(e.width >= 40 && e.width <= 80 && e.height >= 40 &&
              e.height <= 80,
          "entry bitmap size sane at 64px");
    check(e.uv_min_x >= 0 && e.uv_min_y >= 0 &&
              e.uv_max_x <= 1 && e.uv_max_y <= 1 &&
              e.uv_max_x > e.uv_min_x &&
              e.uv_max_y > e.uv_min_y,
          "entry UV inside unit square");
    check(std::fabs((e.uv_max_x - e.uv_min_x) -
                    static_cast<float>(e.width) /
                        merge.tex_width) < 1e-6f &&
              std::fabs((e.uv_max_y - e.uv_min_y) -
                        static_cast<float>(e.height) /
                            merge.tex_height) < 1e-6f,
          "entry UV span matches rect size");
    check(e.source_nonzero > 300, "entry ink substantial");
    check(e.readback_mismatches == 0,
          "alpha8 readback pixel-exact vs source");
    check(e.rgba_mismatches == 0,
          "rgba32 alpha pixel-exact vs source");
    check(std::fabs(e.advance_px - kPx) < 0.01f,
          "full-width advance at 64px");
    cjk_ink += e.source_nonzero;
    cjk_alpha += e.source_alpha_sum;
  }
  // Independent overlap recomputation in the test.
  bool any_overlap = false;
  for (std::size_t i = 0; i < merge.entries.size(); ++i)
    for (std::size_t j = i + 1; j < merge.entries.size(); ++j) {
      const cjk::AtlasEntry& a = merge.entries[i];
      const cjk::AtlasEntry& b = merge.entries[j];
      if (a.x < b.x + b.width && b.x < a.x + a.width &&
          a.y < b.y + b.height && b.y < a.y + a.height)
        any_overlap = true;
    }
  check(!any_overlap, "custom rects pairwise non-overlapping");
  check(merge.atlas_nonzero > cjk_ink,
        "atlas ink exceeds cjk ink (default font present)");
  check(merge.find(0x6C38) != nullptr, "find yong in atlas");
  check(merge.find(0x9F8D) == nullptr, "find absent cp null");

  // Determinism: second identical build, same hash
  // and same packed positions.
  cjk::AtlasMerge again =
      cjk::merge_cjk_into_atlas(font, kCps, kPx);
  check(again.ok(), "second merge ok");
  check(again.atlas_hash == merge.atlas_hash &&
            merge.atlas_hash != 0,
        "atlas hash deterministic");
  check(again.tex_width == merge.tex_width &&
            again.tex_height == merge.tex_height,
        "atlas size deterministic");
  bool same_rects = again.entries.size() == merge.entries.size();
  for (std::size_t i = 0; same_rects && i < merge.entries.size();
       ++i)
    same_rects = again.entries[i].x == merge.entries[i].x &&
                 again.entries[i].y == merge.entries[i].y &&
                 again.entries[i].rect_index ==
                     merge.entries[i].rect_index;
  check(same_rects, "packed rects deterministic");

  // Headless frame refusals.
  check(contains(cjk::render_headless_frame(merge, {}, 544, 128,
                                            16, 96)
                     .error,
                 "TextGlyphCountInvalid"),
        "empty text refused by name");
  check(contains(cjk::render_headless_frame(merge, {0x9F8D}, 544,
                                            128, 16, 96)
                     .error,
                 "CodepointNotInAtlas"),
        "text cp not in atlas refused by name");
  check(contains(cjk::render_headless_frame(merge, kCps, 8, 128,
                                            16, 96)
                     .error,
                 "CanvasInvalid"),
        "tiny canvas refused by name");
  check(contains(cjk::render_headless_frame(merge, kCps, 200,
                                            128, 16, 96)
                     .error,
                 "TextExceedsCanvas"),
        "text wider than canvas refused by name");

  // Real frame: NewFrame + AddImage quads + Render
  // + CPU raster of the draw data.
  cjk::HeadlessFrame frame =
      cjk::render_headless_frame(merge, kCps, 544, 128, 16, 96);
  check(frame.ok(), "headless frame renders");
  if (!frame.ok()) {
    std::printf("error=%s checks=%d fail=%d\n",
                frame.error.c_str(), g_checks, g_fail);
    return 1;
  }
  std::printf("%s\n", cjk::describe_frame(frame).c_str());
  check(frame.glyph_quads == 8, "8 glyph quads drawn");
  check(frame.draw_cmds >= 1, "draw cmds present");
  check(frame.total_vtx >= 4 * 9,
        "vertices for bg + 8 glyph quads");
  check(frame.total_idx >= 6 * 9,
        "indices for bg + 8 glyph quads");
  check(frame.nonzero_pixels > 2000, "frame ink substantial");
  // 1:1 quads at integer origins: frame ink must
  // reproduce the source glyph ink (small tolerance
  // for edge sampling), proving UVs sample the
  // right rects.
  const double ink_ratio =
      static_cast<double>(frame.nonzero_pixels) /
      static_cast<double>(cjk_ink);
  check(ink_ratio > 0.95 && ink_ratio < 1.05,
        "frame ink matches source glyph ink");
  const double alpha_ratio =
      static_cast<double>(frame.alpha_sum) /
      static_cast<double>(cjk_alpha);
  check(alpha_ratio > 0.95 && alpha_ratio < 1.05,
        "frame alpha matches source glyph alpha");
  // Every entry's UV corners appear as vertices.
  for (const cjk::AtlasEntry& e : merge.entries) {
    bool has_min = false, has_max = false;
    for (const auto& uv : frame.vertex_uvs) {
      if (uv[0] == e.uv_min_x && uv[1] == e.uv_min_y)
        has_min = true;
      if (uv[0] == e.uv_max_x && uv[1] == e.uv_max_y)
        has_max = true;
    }
    check(has_min && has_max,
          "entry UV corners present in draw list");
  }
  // Second frame on same atlas: context lifecycle
  // clean, pixels identical.
  cjk::HeadlessFrame frame2 =
      cjk::render_headless_frame(merge, kCps, 544, 128, 16, 96);
  check(frame2.ok() && frame2.ink == frame.ink,
        "second frame identical pixels");

  // Evidence PNGs: rendered line + whole atlas.
  const std::string dir =
      "docs/reports/m8-m11-advance105-20261227";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  const std::string frame_path =
      dir + "/cjk105_frame_yong-yinqing-hai-zhongwen-bianji.png";
  check(cjk104::write_alpha_png(frame_path, frame.width,
                                frame.height, frame.ink)
            .empty(),
        "frame evidence png written");
  std::vector<std::uint8_t> frame_png = read_all(frame_path);
  check(png_sig_ok(frame_png), "frame png signature");
  check(png_be32(frame_png, 16) ==
                static_cast<std::uint32_t>(frame.width) &&
            png_be32(frame_png, 20) ==
                static_cast<std::uint32_t>(frame.height),
        "frame png IHDR dimensions");
  check(frame_png.size() > 1000 && frame_png.size() < 400000,
        "frame png size sane");

  std::vector<std::uint8_t> atlas_alpha =
      cjk::atlas_alpha_copy(merge);
  check(atlas_alpha.size() ==
            static_cast<std::size_t>(merge.tex_width) *
                merge.tex_height,
        "atlas alpha copy size");
  const std::string atlas_path = dir + "/cjk105_atlas_alpha8.png";
  check(cjk104::write_alpha_png(atlas_path, merge.tex_width,
                                merge.tex_height, atlas_alpha)
            .empty(),
        "atlas evidence png written");
  std::vector<std::uint8_t> atlas_png = read_all(atlas_path);
  check(png_sig_ok(atlas_png), "atlas png signature");
  check(png_be32(atlas_png, 16) ==
                static_cast<std::uint32_t>(merge.tex_width) &&
            png_be32(atlas_png, 20) ==
                static_cast<std::uint32_t>(merge.tex_height),
        "atlas png IHDR dimensions");
  std::printf(
      "EVIDENCE frame_png=%s bytes=%zu canvas=%dx%d nonzero=%llu "
      "alpha_sum=%llu | atlas_png=%s bytes=%zu atlas=%dx%d "
      "atlas_nonzero=%llu cjk_ink=%llu hash=%llu\n",
      frame_path.c_str(), frame_png.size(), frame.width,
      frame.height,
      static_cast<unsigned long long>(frame.nonzero_pixels),
      static_cast<unsigned long long>(frame.alpha_sum),
      atlas_path.c_str(), atlas_png.size(), merge.tex_width,
      merge.tex_height,
      static_cast<unsigned long long>(merge.atlas_nonzero),
      static_cast<unsigned long long>(cjk_ink),
      static_cast<unsigned long long>(merge.atlas_hash));

  std::printf("editor105 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
