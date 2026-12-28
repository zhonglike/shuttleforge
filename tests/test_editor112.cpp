// 112th cut B group: CJK glyphs merged into the
// real UiContext font atlas (editor_cjk112.h).
// Covers:
//   - app i18n table 112 entries, every zh
//     codepoint collected, non-ASCII merge set,
//     full real-cmap coverage of the system face;
//   - system CJK font opened read-only in place
//     (path outside the repo, never copied);
//   - merge into a real ImFont: custom rects +
//     AddGlyph + lookup rebuild, pixel-exact
//     Alpha8/RGBA32 readback, hash determinism,
//     FindGlyphNoFallback + CalcTextSize advances
//     for every zh label, unmerged codepoint
//     stays unresolved (no silent fallback claim);
//   - named refusals: duplicate / ASCII / above-
//     BMP / empty / already-built atlas / null /
//     unmapped codepoint;
//   - UiContext itself: init merges, DPI rebuild
//     re-merges at the new size with the theme
//     kept, font_pixels RGBA carries CJK ink;
//   - headless zh whole-window frame on the true
//     UiContext atlas (zh menu bar, all 66 zh
//     panel titles, settings open with localized
//     layout titles, no cover-up quads), draw-data
//     vertices sampling CJK rects, CPU-rasterised
//     PNG evidence + atlas PNG, raster determinism.
// Real window GUI, real clicking, real key presses
// and GPU texture upload NOT_VERIFIED (headless,
// dummy TexID, CPU raster of the same draw data).
// A3 unauthorized (a3_online_authorized=false),
// AiPolicy not widened. Own main, single TU plus
// UiContext and vendored ImGui sources.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Werror tests/test_editor112.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance112-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/ui_context.h"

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

namespace c112 = wf::editor::cjk112;
namespace s111 = wf::editor::settings111;
namespace s110 = wf::editor::settings110;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

c112::SystemCjkFont112 g_font;
c112::AppCodepoints112 g_codepoints;

void test_codepoints_and_font() {
  check(c112::kCjkMergedIntoUiContextAtlas &&
            !c112::kRealWindowVerified &&
            !c112::kGpuUploadVerified &&
            !c112::kFontCopied && !c112::kFontBundled &&
            !c112::kA3Authorized &&
            !c112::kBeyondUeClaimed,
        "112 honesty flags");
  const i18n::Table table = s111::app_i18n_table111();
  check(table.entries.size() == c112::kExpectedAppEntries,
        "app i18n table 112 entries");
  g_codepoints = c112::app_codepoints112(table);
  check(g_codepoints.ok(), "app codepoints collected");
  check(g_codepoints.entries == 112 &&
            g_codepoints.total ==
                g_codepoints.ascii_count +
                    g_codepoints.cjk_count +
                    g_codepoints.other_count,
        "codepoint counts add up");
  // 115th cut: merge set is every non-ASCII table
  // codepoint plus the authored command-palette
  // zh codepoints not already in the table.
  check(g_codepoints.merge_codepoints.size() ==
            g_codepoints.cjk_count +
                g_codepoints.other_count +
                g_codepoints.authored_extra_count,
        "merge set is non-ascii table + authored palette");
  check(g_codepoints.authored_extra_count > 0,
        "authored palette zh codepoints merged");
  check(g_codepoints.merge_codepoints.size() > 64,
        "merge set beyond cjk105 subset cap");
  bool sorted_unique_bmp = true;
  for (std::size_t i = 0;
       i < g_codepoints.merge_codepoints.size(); ++i) {
    const std::uint32_t cp =
        g_codepoints.merge_codepoints[i];
    if (cp < 0x80 || cp > 0xFFFF) sorted_unique_bmp = false;
    if (i > 0 &&
        cp <= g_codepoints.merge_codepoints[i - 1])
      sorted_unique_bmp = false;
  }
  check(sorted_unique_bmp,
        "merge set sorted unique non-ascii bmp");
  std::printf(
      "EVIDENCE app_entries=%zu codepoints_total=%zu "
      "ascii=%zu cjk=%zu other=%zu merge=%zu\n",
      g_codepoints.entries, g_codepoints.total,
      g_codepoints.ascii_count, g_codepoints.cjk_count,
      g_codepoints.other_count,
      g_codepoints.merge_codepoints.size());

  g_font = c112::open_system_cjk_font112();
  // The cut-112 walk opens CFF faces only; Windows
  // CJK faces are glyf (YaHei/SimSun) and refuse by
  // name here -- the glyf route is cut 113, verified
  // separately in this suite's UiContext merge.
  // Linux hosts must still open a CFF face; other
  // hosts must refuse by name with attempts listed
  // (reverify7 editor112, win_yahei NOT_VERIFIED
  // for this CFF layer, never silently passed).
  const bool cff_gap_named =
      wf::editor::cjk102::current_platform() !=
          wf::editor::cjk102::FontPlatform::Linux &&
      contains(g_font.error, "NoSystemCjkFont") &&
      contains(g_font.error, "attempts=");
  check(g_font.ok() || cff_gap_named,
        "system cjk font opened or cff gap named");
  if (!g_font.ok()) {
    std::printf("font_error=%s\n", g_font.error.c_str());
    return;
  }
  check(g_font.path.find("weftforge") == std::string::npos &&
            g_font.path.size() > 2 &&
            (g_font.path[0] == '/' ||
             g_font.path[1] == ':'),
        "font path is system path outside repo");
  check(!g_font.font.meta.font_copied &&
            !g_font.font.meta.font_redistributed,
        "font not copied or redistributed");
  std::printf("EVIDENCE font_path=%s tried=%zu %s\n",
              g_font.path.c_str(), g_font.tried,
              wf::editor::cjk104::describe_font(g_font.font)
                  .c_str());

  const i18n::CoverageReport coverage =
      i18n::coverage_for_table(g_font.font.meta, table);
  check(coverage.full(), "real cmap full coverage 112 table");
  check(i18n::require_full_coverage(coverage).empty(),
        "require full coverage passes");
  std::printf("EVIDENCE %s\n",
              i18n::describe_coverage(coverage).c_str());
}

struct StandaloneAtlas {
  ImFontAtlas atlas;
  ImFont* font = nullptr;
  c112::MergeReport112 report;
};

bool build_standalone(StandaloneAtlas& out, float px) {
  ImFontConfig config;
  config.SizePixels = px;
  config.OversampleH = 2;
  config.OversampleV = 1;
  config.PixelSnapH = false;
  out.font = out.atlas.AddFontDefault(&config);
  if (out.font == nullptr) return false;
  out.report = c112::merge_cjk_into_font112(
      &out.atlas, out.font, g_font.font,
      g_codepoints.merge_codepoints, px);
  return out.report.ok();
}

void test_merge_into_font() {
  if (!g_font.ok()) return;
  StandaloneAtlas merged;
  check(build_standalone(merged, 26.0f),
        "merge into standalone font atlas");
  if (!merged.report.ok()) {
    std::printf("merge_error=%s\n",
                merged.report.error.c_str());
    return;
  }
  const c112::MergeReport112& report = merged.report;
  check(report.entries.size() ==
            g_codepoints.merge_codepoints.size() &&
            report.requested == report.entries.size(),
        "every merge codepoint merged");
  check(report.readback_mismatches == 0 &&
            report.rgba_mismatches == 0,
        "alpha8 and rgba32 readback pixel exact");
  check(report.atlas_hash != 0 && report.atlas_nonzero > 0,
        "atlas hash and ink nonzero");
  check(report.tex_width > 0 && report.tex_height > 0,
        "atlas dimensions positive");
  std::printf("EVIDENCE %s\n",
              c112::describe_merge112(report, g_font.path)
                  .c_str());

  // Every glyph resolves without fallback, visible,
  // with the raster advance; ASCII still resolves.
  bool all_resolve = true;
  for (const c112::MergeEntry112& e : report.entries) {
    const ImFontGlyph* glyph =
        merged.font->FindGlyphNoFallback(
            static_cast<ImWchar>(e.codepoint));
    if (glyph == nullptr || !glyph->Visible ||
        std::fabs(glyph->AdvanceX - e.advance_px) > 1e-4f)
      all_resolve = false;
  }
  check(all_resolve, "all cjk glyphs resolve no fallback");
  check(merged.font->FindGlyphNoFallback(
            static_cast<ImWchar>('A')) != nullptr,
        "ascii glyph still resolves");
  // A BMP codepoint outside the merge set must NOT
  // resolve: no silent fallback masquerading.
  std::uint32_t unmerged = 0;
  for (std::uint32_t cp = 0x4E00; cp <= 0x9FFF; ++cp) {
    if (!std::binary_search(
            g_codepoints.merge_codepoints.begin(),
            g_codepoints.merge_codepoints.end(), cp)) {
      unmerged = cp;
      break;
    }
  }
  check(unmerged != 0 &&
            merged.font->FindGlyphNoFallback(
                static_cast<ImWchar>(unmerged)) == nullptr,
        "unmerged codepoint unresolved by name");

  // CalcTextSize over every zh label equals the sum
  // of glyph advances (real text path metrics).
  const i18n::Table table = s111::app_i18n_table111();
  bool widths_ok = true;
  float widest = 0.0f;
  for (const i18n::Entry& entry : table.entries) {
    const ImVec2 size = merged.font->CalcTextSizeA(
        26.0f, 1.0e9f, 0.0f, entry.zh.c_str(), nullptr);
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(entry.zh, &cps).empty())
      widths_ok = false;
    float want = 0.0f;
    for (std::uint32_t cp : cps)
      want += merged.font->GetCharAdvance(
          static_cast<ImWchar>(cp));
    if (size.x <= 0.0f ||
        std::fabs(size.x - want) > 0.01f)
      widths_ok = false;
    widest = std::max(widest, size.x);
  }
  check(widths_ok, "zh label widths from real advances");
  std::printf("EVIDENCE zh_labels=%zu widest_px=%.1f\n",
              table.entries.size(), widest);

  // Determinism: a second identical merge hashes
  // byte-equal.
  StandaloneAtlas again;
  check(build_standalone(again, 26.0f),
        "second merge builds");
  check(again.report.atlas_hash == report.atlas_hash &&
            again.report.tex_width == report.tex_width &&
            again.report.tex_height == report.tex_height,
        "merge deterministic hash and size");
}

void test_refusals() {
  if (!g_font.ok()) return;
  const std::vector<std::uint32_t>& cps =
      g_codepoints.merge_codepoints;
  const auto fresh_font = [](ImFontAtlas& atlas) {
    ImFontConfig config;
    config.SizePixels = 26.0f;
    return atlas.AddFontDefault(&config);
  };
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    std::vector<std::uint32_t> dup = {cps[0], cps[0]};
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(&atlas, font,
                                     g_font.font, dup, 26.0f);
    check(!r.ok() && contains(r.error, "DuplicateCodepoint"),
          "duplicate refused by name");
    check(!atlas.TexReady, "refusal before atlas mutation");
  }
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    std::vector<std::uint32_t> ascii = {0x41};
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(&atlas, font,
                                     g_font.font, ascii, 26.0f);
    check(!r.ok() &&
              contains(r.error, "AsciiCodepointRefused"),
          "ascii refused by name");
  }
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    std::vector<std::uint32_t> above = {0x20000};
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(&atlas, font,
                                     g_font.font, above, 26.0f);
    check(!r.ok() &&
              contains(r.error, "CodepointAboveBmpRefused"),
          "above bmp refused by name");
  }
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(
            &atlas, font, g_font.font,
            std::vector<std::uint32_t>{}, 26.0f);
    check(!r.ok() && contains(r.error, "GlyphCountInvalid"),
          "empty merge refused by name");
  }
  {
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    unsigned char* pixels = nullptr;
    int w = 0, h = 0;
    atlas.GetTexDataAsAlpha8(&pixels, &w, &h);
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(&atlas, font,
                                     g_font.font, cps, 26.0f);
    check(!r.ok() &&
              contains(r.error, "AtlasAlreadyBuiltRefused"),
          "already built atlas refused by name");
  }
  {
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(nullptr, nullptr,
                                     g_font.font, cps, 26.0f);
    check(!r.ok() && contains(r.error, "NullTarget"),
          "null target refused by name");
  }
  {
    // A codepoint the real cmap does not map.
    std::uint32_t unmapped = 0;
    for (std::uint32_t cp = 0xE000; cp <= 0xF8FF; ++cp) {
      if (g_font.font.meta.glyph_id(cp) == 0) {
        unmapped = cp;
        break;
      }
    }
    check(unmapped != 0, "unmapped probe codepoint found");
    ImFontAtlas atlas;
    ImFont* font = fresh_font(atlas);
    std::vector<std::uint32_t> bad = {unmapped};
    const c112::MergeReport112 r =
        c112::merge_cjk_into_font112(&atlas, font,
                                     g_font.font, bad, 26.0f);
    check(!r.ok() && contains(r.error, "CodepointUnmapped"),
          "unmapped refused by name");
    check(!atlas.TexReady,
          "unmapped refusal before atlas mutation");
  }
}

void test_ui_context() {
  UiContext ui;
  check(ui.restore_theme("light", 0).empty(),
        "restore light theme before init");
  check(ui.init().ok(), "ui context init");
  check(ui.cjk_merged(), "ui context atlas cjk merged");
  check(ui.cjk_glyph_count() ==
            g_codepoints.merge_codepoints.size() &&
            ui.cjk_codepoint_total() ==
                g_codepoints.merge_codepoints.size(),
        "ui context cjk counts full merge set");
  // Status token superseded by cut 113 routing
  // (Cjk113Merge route=...); the merge itself is
  // still the cut-112 atlas core checked here.
  check(contains(ui.cjk_atlas_status(), "Cjk113Merge") &&
            contains(ui.cjk_atlas_status(),
                     "real_window=NOT_VERIFIED") &&
            contains(ui.cjk_atlas_status(),
                     "gpu_upload=NOT_VERIFIED") &&
            contains(ui.cjk_atlas_status(),
                     "font_copied=false"),
        "ui context cjk status honest");
  std::uint32_t width = 0, height = 0;
  const std::uint8_t* pixels = ui.font_pixels(width, height);
  check(pixels != nullptr && width > 0 && height > 0,
        "ui context font pixels present");
  // CJK ink inside the merged rects of the RGBA
  // pixels EditorApp uploads.
  std::uint64_t ink = 0;
  if (pixels != nullptr) {
    for (const wf::editor::CjkGlyphEntry& e :
         ui.cjk_glyph_entries()) {
      const int x0 = static_cast<int>(e.uv_min_x * width);
      const int y0 = static_cast<int>(e.uv_min_y * height);
      const int x1 = static_cast<int>(e.uv_max_x * width);
      const int y1 = static_cast<int>(e.uv_max_y * height);
      for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
          if (pixels[(static_cast<std::size_t>(y) * width +
                      static_cast<std::size_t>(x)) *
                         4 +
                     3] != 0)
            ++ink;
    }
  }
  check(ink > 10000, "cjk ink in uploaded rgba atlas");
  std::printf(
      "EVIDENCE ui_context atlas=%ux%u cjk_glyphs=%zu "
      "cjk_ink=%llu status=%s\n",
      width, height, ui.cjk_glyph_count(),
      static_cast<unsigned long long>(ink),
      ui.cjk_atlas_status().c_str());

  // DPI rebuild re-merges at the new size, marks
  // dirty for re-upload, keeps the light theme.
  const std::uint32_t width_before = width;
  ui.begin_frame({}, 1440, 900, 1.25f, 1.0f / 60.0f);
  check(ui.font_atlas_dirty(), "dpi rebuild marks dirty");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                g_codepoints.merge_codepoints.size(),
        "dpi rebuild re-merges full set");
  check(ui.theme_name() == "light",
        "dpi rebuild keeps light theme");
  const std::uint8_t* pixels2 =
      ui.font_pixels(width, height);
  check(pixels2 != nullptr && width >= width_before,
        "dpi rebuild atlas pixels present");
  ui.clear_font_atlas_dirty();
  ImGui::Render();
  std::printf(
      "EVIDENCE ui_context_dpi125 atlas=%ux%u "
      "cjk_glyphs=%zu theme=%s\n",
      width, height, ui.cjk_glyph_count(),
      ui.theme_name().c_str());
  ui.shutdown();
  check(!ui.initialized(), "ui context shutdown");
}

// ---- Whole-window zh evidence frame -----------------
bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height, int channels) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, channels, image.data(),
      width * channels);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 10000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}

// CPU rasterizer over draw data sampling the true
// atlas RGBA alpha channel (the 111th cut route,
// now on the UiContext atlas itself).
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height,
    std::size_t* cjk_uv_vertices,
    const std::vector<wf::editor::CjkGlyphEntry>& entries) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr || atlas_rgba == nullptr) return image;
  std::size_t cjk_vertices = 0;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawVert& v : list->VtxBuffer) {
      for (const wf::editor::CjkGlyphEntry& e : entries) {
        if (v.uv.x >= e.uv_min_x && v.uv.x <= e.uv_max_x &&
            v.uv.y >= e.uv_min_y && v.uv.y <= e.uv_max_y) {
          ++cjk_vertices;
          break;
        }
      }
    }
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      if (cmd.UserCallback != nullptr) continue;
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const float tex_alpha =
                static_cast<float>(
                    atlas_rgba[(static_cast<std::size_t>(ty) *
                                    static_cast<std::size_t>(
                                        atlas_w) +
                                static_cast<std::size_t>(tx)) *
                                   4 +
                               3]) /
                255.0f;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha = (src[3] / 255.0f) * tex_alpha;
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(src[ch] * alpha +
                                 dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  if (cjk_uv_vertices != nullptr)
    *cjk_uv_vertices = cjk_vertices;
  return image;
}

void test_whole_window_zh(const std::string& dir) {
  const int width = 1440;
  const int height = 900;
  const auto registry = s111::app_registry111();
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  check(s110::set_panel_visible110(&settings, "settings",
                                   true, registry)
            .empty(),
        "evidence settings panel open");
  check(s110::set_theme110(&settings, th::ThemeId::Light,
                           registry)
            .empty(),
        "evidence theme light");
  check(s110::set_language_by_tag110(&settings, "zh-CN",
                                     registry)
            .empty(),
        "evidence language zh-CN");
  check(s110::set_dpi_milli110(&settings, 1250, registry)
            .empty(),
        "evidence dpi 1250");
  const s111::LocalizedCopy111 copy =
      s111::build_localized_copy111(&settings.language);
  check(copy.ok() && copy.fallback_keys.empty(),
        "evidence zh copy no fallback");

  UiContext ui;
  check(ui.restore_theme("light", 0).empty(),
        "evidence restore light");
  check(ui.init().ok(), "evidence ui init");
  check(ui.cjk_merged(), "evidence atlas cjk merged");
  ui.set_font_texture_id(0xC112);

  c112::WholeWindowProbe112 probe;
  std::string error;
  const auto frame = [&]() {
    ui.begin_frame({}, static_cast<std::uint32_t>(width),
                   static_cast<std::uint32_t>(height),
                   settings.dpi_scale(), 1.0f / 60.0f);
    if (ui.font_atlas_dirty()) {
      ui.set_font_texture_id(0xC112);
      ui.clear_font_atlas_dirty();
    }
    error = c112::render_zh_whole_window112(
        &settings, copy, &probe, registry);
    ImGui::Render();
  };
  frame();  // warmup (DPI rebuild lands here)
  check(error.empty() && probe.ok(),
        "zh whole window warmup frame");
  frame();
  check(error.empty() && probe.ok(),
        "zh whole window frame renders");
  check(probe.menu_labels == 5 && probe.panel_titles == 66 &&
            probe.view_menu_items == 66,
        "zh menus and all 66 panel titles drawn");
  // Scoped update (124th cut): five sections
  // with the Autosave rows (was four at 112).
  check(probe.settings.sections == 5 &&
            probe.settings.panel_rows == 66 &&
            probe.settings.shortcut_rows == 29,
        "settings body open with 66 layout rows");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                g_codepoints.merge_codepoints.size(),
        "true atlas still full merge at dpi 1.25");

  std::uint32_t atlas_w = 0, atlas_h = 0;
  const std::uint8_t* atlas_rgba =
      ui.font_pixels(atlas_w, atlas_h);
  check(atlas_rgba != nullptr && atlas_w > 0 && atlas_h > 0,
        "true atlas pixels present");
  th::Theme light_theme;
  check(th::current_theme(settings.theme, &light_theme)
            .empty(),
        "evidence light theme resolved");
  const th::Color bg =
      light_theme.color_or(th::Token::Background, th::gray(0));
  std::size_t cjk_vertices = 0;
  const std::vector<std::uint8_t> image = rasterize(
      atlas_rgba, static_cast<int>(atlas_w),
      static_cast<int>(atlas_h), bg, width, height,
      &cjk_vertices, ui.cjk_glyph_entries());
  check(cjk_vertices > 1000,
        "draw vertices sample cjk glyph rects");
  std::size_t non_clear = 0;
  for (std::size_t i = 0; i + 3 < image.size(); i += 4)
    if (image[i] != bg.r || image[i + 1] != bg.g ||
        image[i + 2] != bg.b)
      ++non_clear;
  check(non_clear > 200000, "zh whole window raster non-empty");
  const ImDrawData* draw = ImGui::GetDrawData();
  std::printf(
      "EVIDENCE whole_window_zh light settings_open "
      "menu_labels=%d panel_titles=%d view_items=%zu "
      "panel_rows=%d cjk_uv_vertices=%zu vtx=%d "
      "non_clear=%zu atlas=%ux%u cjk_glyphs=%zu "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu_upload=NOT_VERIFIED\n",
      probe.menu_labels, probe.panel_titles,
      probe.view_menu_items, probe.settings.panel_rows,
      cjk_vertices, draw != nullptr ? draw->TotalVtxCount : 0,
      non_clear, atlas_w, atlas_h, ui.cjk_glyph_count());
  write_evidence_png(dir,
                     "cjk112_whole_window_zh_light.png", image,
                     width, height, 4);

  // Atlas evidence: alpha channel as grayscale,
  // inverted so glyphs read dark on white.
  if (atlas_rgba != nullptr) {
    std::vector<std::uint8_t> atlas_gray(
        static_cast<std::size_t>(atlas_w) * atlas_h);
    for (std::size_t i = 0; i < atlas_gray.size(); ++i)
      atlas_gray[i] =
          static_cast<std::uint8_t>(255 - atlas_rgba[i * 4 + 3]);
    write_evidence_png(dir, "cjk112_font_atlas.png",
                       atlas_gray, static_cast<int>(atlas_w),
                       static_cast<int>(atlas_h), 1);
  }

  // Raster determinism: same frame again, byte-equal.
  frame();
  check(error.empty(), "zh whole window repeat frame");
  const std::vector<std::uint8_t> again = rasterize(
      atlas_rgba, static_cast<int>(atlas_w),
      static_cast<int>(atlas_h), bg, width, height, nullptr,
      ui.cjk_glyph_entries());
  check(again == image, "zh whole window raster deterministic");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string evidence_dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance112-20261227";
  test_codepoints_and_font();
  test_merge_into_font();
  test_refusals();
  test_ui_context();
  test_whole_window_zh(evidence_dir);
  std::printf("editor112 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
