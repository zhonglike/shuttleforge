#pragma once

// Shuttleforge editor, 112th cut B group
// (2026-12-27): CJK glyphs merged into the real
// UiContext font atlas. Cuts 102-106 built the
// CJK data layer, the real cmap read, CFF
// rasterisation, a headless custom-rect atlas
// merge and the bilingual copy table; cut 111
// mounted the settings panel in EditorApp and
// named the remaining gap honestly: UiContext's
// atlas had no CJK glyphs, so zh copy in a real
// window would render missing glyphs, and the
// 111 evidence frame drew zh labels as manually
// placed glyph quads from a cjk105 subset atlas
// (64-glyph cap, cover-up rects over the menu
// and title text). This cut closes that gap:
//
//   1. app_codepoints112 collects every codepoint
//      the shipped zh copy uses, from the 112-
//      entry app i18n table (settings111: the
//      i18n106 111 entries plus panel.settings).
//      The merge set is every non-ASCII codepoint
//      (ASCII already lives in the embedded
//      default font; merging it again would
//      duplicate glyphs and is refused by name).
//   2. open_system_cjk_font112 walks the cut-102
//      system candidates for the host platform in
//      preference order and opens the first CJK
//      face the cut-104 CFF pipeline can read.
//      The font file is read-only, in place,
//      never copied, bundled or redistributed;
//      only rasterised alpha coverage enters the
//      atlas. A glyf-only face (Microsoft YaHei,
//      PingFang) is refused by name by the CFF
//      layer and the walk continues; if no
//      candidate opens, the refusal names every
//      attempt and UiContext keeps the default
//      font with the gap named in its status,
//      never a silent missing-glyph window.
//   3. merge_cjk_into_font112 registers one
//      custom rect per codepoint in the caller's
//      not-yet-built atlas (the same atlas
//      UiContext uploads to the GPU), builds it,
//      writes the cut-104 alpha into the packed
//      rects, then adds a real ImFont glyph per
//      codepoint (ImFont::AddGlyph -- the same
//      call ImFontAtlasBuildFinish makes for
//      AddCustomRectFontGlyph rects, done after
//      the build here because the glyph Y offset
//      needs the built font's baseline, read from
//      its space glyph) and rebuilds the lookup
//      table. After this, ImGui::Text / BeginMenu
//      with zh strings render through the normal
//      text path: FindGlyphNoFallback resolves
//      every merged codepoint, CalcTextSize uses
//      the real advances, and draw-data vertices
//      sample the CJK rects. Readback is verified
//      pixel-exact in Alpha8 and in the RGBA32
//      alpha channel the renderer uploads; the
//      whole atlas is FNV-1a hashed.
//   4. render_zh_whole_window112 draws the whole
//      editor window in zh inside an already-
//      begun frame on the merged atlas: zh menu
//      bar, all 66 zh panel titles, and the
//      settings panel open with localized layout
//      titles -- no cover-up quads, no subset.
//
// UiContext (ui_context.cpp) runs this merge on
// every atlas (re)build, init and DPI change
// alike, caching the parsed system font across
// rebuilds; EditorApp's existing font upload /
// dirty re-upload path therefore carries the CJK
// glyphs with no renderer change.
//
// Honest limits: no real window and no GPU
// texture upload are claimed (NOT_VERIFIED; the
// headless evidence CPU-rasterises the same
// draw data a GPU backend would draw, sampling
// the same RGBA atlas pixels EditorApp uploads).
// ImWchar is 16-bit in this build, so codepoints
// above U+FFFF are refused by name (the shipped
// zh copy is all BMP). No hinting, no shaping
// (cut-104 limits carry). Glyf-only system faces
// (Windows/macOS candidates) are not merged by
// this CFF route; cut 113 (editor_cjk113.h)
// routes those faces through the cut-103 glyf
// pipeline into this same merge core.
// A3 is not authorised and is not done here
// (a3_online_authorized=false); no AiPolicy is
// widened; no claim of surpassing UE is made.
// Including this header needs the vendored ImGui
// include path; only .cpp files and tests
// include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cjk102.h"
#include "weftforge/editor/editor_cjk104.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_settings111.h"

namespace wf::editor::cjk112 {

inline constexpr bool kCjkMergedIntoUiContextAtlas = true;
inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kHintingExecuted = false;
inline constexpr bool kShapingApplied = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

inline constexpr std::size_t kExpectedAppEntries = 112;
inline constexpr std::size_t kMaxMergeGlyphs = 1024;
inline constexpr int kMaxGlyphBitmapSide = 2048;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Cjk112:") + name + ":" + ctx;
}
inline std::string cp_name(std::uint32_t cp) {
  const char* hex = "0123456789ABCDEF";
  std::string digits;
  std::uint32_t v = cp;
  if (v == 0) digits = "0";
  while (v != 0) {
    digits += hex[v & 0x0f];
    v >>= 4;
  }
  std::reverse(digits.begin(), digits.end());
  while (digits.size() < 4) digits = "0" + digits;
  return "U+" + digits;
}
inline std::uint64_t fnv1a64(const std::uint8_t* data,
                             std::size_t n) {
  std::uint64_t h = 1469598103934665603ull;
  for (std::size_t i = 0; i < n; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;
  }
  return h;
}
}  // namespace detail

// ---- App copy codepoints --------------------------
// Every distinct codepoint in the zh column of
// the 112-entry app table. merge_codepoints is
// the non-ASCII subset the atlas must gain;
// ASCII is counted and left to the default font.
struct AppCodepoints112 {
  std::string error;
  std::size_t entries = 0;
  std::size_t total = 0;
  std::size_t ascii_count = 0;
  std::size_t cjk_count = 0;
  std::size_t other_count = 0;
  // One-hundred-fifteenth cut B group: authored
  // command-palette zh codepoints
  // (i18n106::authored_palette_zh_copy106) that
  // were not already in the table set. The merge
  // set is table non-ASCII plus these, so palette
  // setting/overlay copy renders real glyphs.
  std::size_t authored_extra_count = 0;
  std::vector<std::uint32_t> merge_codepoints;
  bool ok() const { return error.empty(); }
};

inline AppCodepoints112 app_codepoints112(
    const i18n106::Table& table) {
  AppCodepoints112 out;
  out.entries = table.entries.size();
  const i18n106::CodepointSet set =
      i18n106::collect_zh_codepoints(table);
  if (!set.ok()) {
    out.error = set.error;
    return out;
  }
  out.total = set.codepoints.size();
  out.ascii_count = set.ascii_count;
  out.cjk_count = set.cjk_count;
  out.other_count = set.other_count;
  for (std::uint32_t cp : set.codepoints)
    if (cp >= 0x80) out.merge_codepoints.push_back(cp);
  const std::size_t table_merge_count =
      out.merge_codepoints.size();
  // Authored zh copy outside the validated table:
  // command palette (115th cut), undo history
  // panel body (117th cut), recent files panel
  // body (118th cut), toast overlay labels /
  // event titles (120th cut), drag-drop import
  // hover / result labels (121st cut), autosave /
  // crash-recovery prompt labels (123rd cut) and
  // autosave settings section rows (124th cut).
  // All lists merge on top of the
  // table codepoints.
  std::vector<std::string> authored =
      i18n106::authored_palette_zh_copy106();
  for (const std::string& text :
       i18n106::authored_undohistory_zh_copy106())
    authored.push_back(text);
  for (const std::string& text :
       i18n106::authored_recent_zh_copy106())
    authored.push_back(text);
  for (const std::string& text :
       i18n106::authored_toast_zh_copy106())
    authored.push_back(text);
  for (const std::string& text :
       i18n106::authored_dragdrop_zh_copy106())
    authored.push_back(text);
  for (const std::string& text :
       i18n106::authored_autosave_zh_copy106())
    authored.push_back(text);
  // Autosave settings section rows (124th cut).
  for (const std::string& text :
       i18n106::authored_autosave_settings_zh_copy106())
    authored.push_back(text);
  // Multidoc tab bar + close confirmation
  // (125th cut).
  for (const std::string& text :
       i18n106::authored_multidoc_zh_copy106())
    authored.push_back(text);
  // Multi-slot recovery prompt queue + session
  // restore (126th cut).
  for (const std::string& text :
       i18n106::authored_session_zh_copy106())
    authored.push_back(text);
  for (const std::string& text : authored) {
    std::vector<std::uint32_t> cps;
    const std::string decode_error =
        i18n106::decode_utf8(text, &cps);
    if (!decode_error.empty()) {
      out.error = decode_error;
      out.merge_codepoints.clear();
      return out;
    }
    for (std::uint32_t cp : cps)
      if (cp >= 0x80) out.merge_codepoints.push_back(cp);
  }
  std::sort(out.merge_codepoints.begin(),
            out.merge_codepoints.end());
  out.merge_codepoints.erase(
      std::unique(out.merge_codepoints.begin(),
                  out.merge_codepoints.end()),
      out.merge_codepoints.end());
  out.authored_extra_count =
      out.merge_codepoints.size() - table_merge_count;
  if (out.merge_codepoints.empty()) {
    out.error = detail::err("MergeSetEmptyRefused",
                            "non_ascii=0");
    return out;
  }
  return out;
}

inline AppCodepoints112 app_codepoints112() {
  return app_codepoints112(
      settings111::app_i18n_table111());
}

// ---- System font, read-only in place --------------
struct SystemCjkFont112 {
  std::string error;  // "" when a face opened
  cjk104::CffFont font;
  std::string path;      // system path, read in place
  std::string attempts;  // named per-candidate results
  std::size_t tried = 0;
  bool ok() const { return error.empty() && font.ok(); }
};

// First CJK candidate the CFF pipeline can read
// wins. Candidates that are absent, unreadable
// or glyf-only are named in attempts, never
// silently skipped; total failure is one named
// refusal carrying every attempt.
inline SystemCjkFont112 open_system_cjk_font112() {
  SystemCjkFont112 out;
  const cjk102::FontPlatform platform =
      cjk102::current_platform();
  const std::vector<cjk102::FontCandidate> candidates =
      cjk102::system_font_candidates(platform);
  for (const cjk102::FontCandidate& candidate : candidates) {
    if (!candidate.expects_cjk) continue;
    ++out.tried;
    const cjk102::FontProbeResult probe =
        cjk102::probe_font_path_readonly(candidate.path);
    if (!probe.usable()) {
      out.attempts += candidate.path + "=absent;";
      continue;
    }
    cjk104::CffFont font =
        cjk104::open_system_cff_font_readonly(candidate.path);
    if (!font.ok()) {
      out.attempts += candidate.path + "=" + font.error + ";";
      continue;
    }
    out.attempts += candidate.path + "=opened;";
    out.path = candidate.path;
    out.font = std::move(font);
    return out;
  }
  out.error = detail::err(
      "NoSystemCjkFont",
      "platform=" +
          std::string(cjk102::font_platform_name(platform)) +
          " tried=" + std::to_string(out.tried) +
          " attempts=" + out.attempts +
          " font_copied=false font_bundled=false");
  return out;
}

// ---- Merge into a real ImFont ---------------------
struct MergeEntry112 {
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;
  int x = 0, y = 0, width = 0, height = 0;  // packed rect
  float uv_min_x = 0, uv_min_y = 0;
  float uv_max_x = 0, uv_max_y = 0;
  int bearing_x = 0, bearing_y = 0;
  float advance_px = 0;
  std::uint64_t nonzero_pixels = 0;
  std::uint64_t alpha_sum = 0;
};

struct MergeReport112 {
  std::string error;  // "" when merged and verified
  std::vector<MergeEntry112> entries;
  std::size_t requested = 0;
  int tex_width = 0, tex_height = 0;
  float pixel_size = 0;
  float baseline_px = 0;
  std::uint64_t atlas_hash = 0;
  std::uint64_t atlas_nonzero = 0;
  std::uint64_t readback_mismatches = 0;
  std::uint64_t rgba_mismatches = 0;
  bool ok() const {
    return error.empty() && !entries.empty() &&
           entries.size() == requested;
  }
  const MergeEntry112* find(std::uint32_t cp) const {
    for (const MergeEntry112& e : entries)
      if (e.codepoint == cp) return &e;
    return nullptr;
  }
};

// Merge codepoints into font, which must already
// be added to atlas with the atlas not yet built
// (TexReady false). Everything that can refuse
// is validated and rasterised BEFORE the atlas
// is mutated; after the build, failures are
// named and the caller rebuilds plain. px_size
// is the font's raster size (SizePixels), so CJK
// glyphs rasterise at the same em size as the
// default font they join.
namespace detail {
// Shared atlas-merge core (cut 113 feeds the glyf
// route through this same path): rasterize(cp, px)
// must return a cjk104::GlyphRaster; font_error is
// "" only when the caller's face is usable.
template <typename RasterFn>
inline MergeReport112 merge_into_font_core112(
    ImFontAtlas* atlas, ImFont* font,
    const std::vector<std::uint32_t>& codepoints,
    float px_size, const std::string& font_error,
    RasterFn&& rasterize) {
  MergeReport112 out;
  out.requested = codepoints.size();
  out.pixel_size = px_size;
  if (atlas == nullptr || font == nullptr) {
    out.error = detail::err("NullTarget",
                            "merge_cjk_into_font112");
    return out;
  }
  if (!font_error.empty()) {
    out.error = detail::err("FontNotUsable", font_error);
    return out;
  }
  if (atlas->TexReady) {
    out.error = detail::err(
        "AtlasAlreadyBuiltRefused",
        "custom rects must register before build");
    return out;
  }
  if (codepoints.empty() ||
      codepoints.size() > kMaxMergeGlyphs) {
    out.error = detail::err(
        "GlyphCountInvalid",
        "count=" + std::to_string(codepoints.size()));
    return out;
  }
  if (!(px_size >= cjk104::kMinPixelSize &&
        px_size <= cjk104::kMaxPixelSize)) {
    out.error = detail::err(
        "PixelSizeOutOfRange",
        "px=" + std::to_string(static_cast<int>(px_size)));
    return out;
  }
  std::vector<std::uint32_t> sorted = codepoints;
  std::sort(sorted.begin(), sorted.end());
  for (std::size_t i = 1; i < sorted.size(); ++i) {
    if (sorted[i] == sorted[i - 1]) {
      out.error = detail::err("DuplicateCodepoint",
                              detail::cp_name(sorted[i]));
      return out;
    }
  }
  for (std::uint32_t cp : sorted) {
    if (cp < 0x80) {
      out.error = detail::err(
          "AsciiCodepointRefused",
          detail::cp_name(cp) +
              " already in default font");
      return out;
    }
    if (cp > 0xFFFF) {
      out.error = detail::err(
          "CodepointAboveBmpRefused",
          detail::cp_name(cp) +
              " ImWchar is 16-bit in this build");
      return out;
    }
    for (int i = 0; i < font->Glyphs.Size; ++i) {
      if (font->Glyphs[i].Codepoint == cp) {
        out.error = detail::err("GlyphAlreadyPresent",
                                detail::cp_name(cp));
        return out;
      }
    }
  }
  // Rasterise everything before mutating the atlas.
  std::vector<cjk104::GlyphRaster> glyphs;
  glyphs.reserve(sorted.size());
  for (std::uint32_t cp : sorted) {
    cjk104::GlyphRaster g = rasterize(cp, px_size);
    if (!g.ok()) {  // unmapped / seac / bad size, by name
      out.error = g.error;
      return out;
    }
    if (g.empty() || g.nonzero_pixels == 0) {
      out.error = detail::err("EmptyGlyphBitmap",
                              detail::cp_name(cp));
      return out;
    }
    if (g.width > kMaxGlyphBitmapSide ||
        g.height > kMaxGlyphBitmapSide) {
      out.error = detail::err(
          "GlyphBitmapTooLarge",
          detail::cp_name(cp) + " size=" +
              std::to_string(g.width) + "x" +
              std::to_string(g.height));
      return out;
    }
    glyphs.push_back(std::move(g));
  }

  std::vector<int> rect_ids;
  rect_ids.reserve(glyphs.size());
  for (const cjk104::GlyphRaster& g : glyphs) {
    const int id =
        atlas->AddCustomRectRegular(g.width, g.height);
    if (id < 0) {
      out.error = detail::err("CustomRectRefused",
                              detail::cp_name(g.codepoint));
      return out;
    }
    rect_ids.push_back(id);
  }

  unsigned char* pixels = nullptr;
  int bpp = 0;
  atlas->GetTexDataAsAlpha8(&pixels, &out.tex_width,
                            &out.tex_height, &bpp);
  if (pixels == nullptr || bpp != 1 || out.tex_width <= 0 ||
      out.tex_height <= 0) {
    out.error = detail::err("AtlasBuildFailed",
                            "alpha8 pixels unavailable");
    return out;
  }

  // Baseline of the built default font: its space
  // glyph Y is the baseline offset from the line
  // top (glyph Y0/Y1 are line-top relative). Fall
  // back to Ascent if space is somehow absent.
  out.baseline_px = font->Ascent;
  if (const ImFontGlyph* space =
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(' '))) {
    out.baseline_px = space->Y0;
  }

  for (std::size_t i = 0; i < glyphs.size(); ++i) {
    const cjk104::GlyphRaster& g = glyphs[i];
    const ImFontAtlasCustomRect* rect =
        atlas->GetCustomRectByIndex(rect_ids[i]);
    if (rect == nullptr || !rect->IsPacked()) {
      out.error = detail::err("RectNotPacked",
                              detail::cp_name(g.codepoint));
      return out;
    }
    MergeEntry112 e;
    e.codepoint = g.codepoint;
    e.glyph_id = g.glyph_id;
    e.x = rect->X;
    e.y = rect->Y;
    e.width = rect->Width;
    e.height = rect->Height;
    e.bearing_x = g.bearing_x;
    e.bearing_y = g.bearing_y;
    e.advance_px = g.advance_px;
    e.nonzero_pixels = g.nonzero_pixels;
    e.alpha_sum = g.alpha_sum;
    if (e.width != g.width || e.height != g.height ||
        e.x < 0 || e.y < 0 ||
        e.x + e.width > out.tex_width ||
        e.y + e.height > out.tex_height) {
      out.error = detail::err(
          "RectOutOfBounds",
          detail::cp_name(g.codepoint) + " rect=" +
              std::to_string(e.x) + "," + std::to_string(e.y) +
              " " + std::to_string(e.width) + "x" +
              std::to_string(e.height) + " atlas=" +
              std::to_string(out.tex_width) + "x" +
              std::to_string(out.tex_height));
      return out;
    }
    ImVec2 uv_min, uv_max;
    atlas->CalcCustomRectUV(rect, &uv_min, &uv_max);
    e.uv_min_x = uv_min.x;
    e.uv_min_y = uv_min.y;
    e.uv_max_x = uv_max.x;
    e.uv_max_y = uv_max.y;
    for (int y = 0; y < g.height; ++y)
      for (int x = 0; x < g.width; ++x)
        pixels[static_cast<std::size_t>(e.y + y) *
                   static_cast<std::size_t>(out.tex_width) +
               static_cast<std::size_t>(e.x + x)] =
            g.alpha[static_cast<std::size_t>(y) *
                        static_cast<std::size_t>(g.width) +
                    static_cast<std::size_t>(x)];
    out.entries.push_back(e);
  }

  // Rects must not overlap each other.
  for (std::size_t i = 0; i < out.entries.size(); ++i)
    for (std::size_t j = i + 1; j < out.entries.size(); ++j) {
      const MergeEntry112& a = out.entries[i];
      const MergeEntry112& b = out.entries[j];
      const bool overlap =
          a.x < b.x + b.width && b.x < a.x + a.width &&
          a.y < b.y + b.height && b.y < a.y + a.height;
      if (overlap) {
        out.error = detail::err(
            "RectOverlap",
            detail::cp_name(a.codepoint) + " vs " +
                detail::cp_name(b.codepoint));
        return out;
      }
    }

  // Real font glyphs: same AddGlyph call the atlas
  // builder makes for custom-rect font glyphs,
  // with Y offset from the built baseline.
  for (const MergeEntry112& e : out.entries) {
    const float x0 = static_cast<float>(e.bearing_x);
    const float y0 = out.baseline_px -
                     static_cast<float>(e.bearing_y);
    font->AddGlyph(nullptr, static_cast<ImWchar>(e.codepoint),
                   x0, y0, x0 + static_cast<float>(e.width),
                   y0 + static_cast<float>(e.height),
                   e.uv_min_x, e.uv_min_y, e.uv_max_x,
                   e.uv_max_y, e.advance_px);
  }
  font->BuildLookupTable();

  // Every merged codepoint must now resolve
  // without fallback, visible, with its advance.
  for (const MergeEntry112& e : out.entries) {
    const ImFontGlyph* glyph = font->FindGlyphNoFallback(
        static_cast<ImWchar>(e.codepoint));
    if (glyph == nullptr || !glyph->Visible ||
        std::fabs(glyph->AdvanceX - e.advance_px) > 1e-4f ||
        std::fabs(glyph->U0 - e.uv_min_x) > 1e-6f ||
        std::fabs(glyph->V0 - e.uv_min_y) > 1e-6f ||
        std::fabs(glyph->U1 - e.uv_max_x) > 1e-6f ||
        std::fabs(glyph->V1 - e.uv_max_y) > 1e-6f) {
      out.error = detail::err("GlyphLookupFailed",
                              detail::cp_name(e.codepoint));
      return out;
    }
  }

  // Pixel-exact readback, Alpha8 then the RGBA32
  // alpha channel the renderer uploads.
  for (std::size_t i = 0; i < out.entries.size(); ++i) {
    const MergeEntry112& e = out.entries[i];
    const cjk104::GlyphRaster& g = glyphs[i];
    for (int y = 0; y < e.height; ++y)
      for (int x = 0; x < e.width; ++x) {
        const std::uint8_t got =
            pixels[static_cast<std::size_t>(e.y + y) *
                       static_cast<std::size_t>(out.tex_width) +
                   static_cast<std::size_t>(e.x + x)];
        const std::uint8_t want =
            g.alpha[static_cast<std::size_t>(y) *
                        static_cast<std::size_t>(g.width) +
                    static_cast<std::size_t>(x)];
        if (got != want) ++out.readback_mismatches;
      }
  }
  if (out.readback_mismatches != 0) {
    out.error = detail::err(
        "ReadbackMismatch",
        "mismatches=" +
            std::to_string(out.readback_mismatches));
    return out;
  }
  unsigned char* rgba = nullptr;
  int rgba_w = 0, rgba_h = 0, rgba_bpp = 0;
  atlas->GetTexDataAsRGBA32(&rgba, &rgba_w, &rgba_h, &rgba_bpp);
  if (rgba == nullptr || rgba_bpp != 4 ||
      rgba_w != out.tex_width || rgba_h != out.tex_height) {
    out.error = detail::err("AtlasBuildFailed",
                            "rgba32 pixels unavailable");
    return out;
  }
  for (std::size_t i = 0; i < out.entries.size(); ++i) {
    const MergeEntry112& e = out.entries[i];
    const cjk104::GlyphRaster& g = glyphs[i];
    for (int y = 0; y < e.height; ++y)
      for (int x = 0; x < e.width; ++x) {
        const std::size_t at =
            (static_cast<std::size_t>(e.y + y) *
                 static_cast<std::size_t>(out.tex_width) +
             static_cast<std::size_t>(e.x + x)) *
            4;
        const std::uint8_t want =
            g.alpha[static_cast<std::size_t>(y) *
                        static_cast<std::size_t>(g.width) +
                    static_cast<std::size_t>(x)];
        if (rgba[at + 3] != want) ++out.rgba_mismatches;
      }
  }
  if (out.rgba_mismatches != 0) {
    out.error = detail::err(
        "RgbaMismatch",
        "mismatches=" + std::to_string(out.rgba_mismatches));
    return out;
  }

  const std::size_t total =
      static_cast<std::size_t>(out.tex_width) *
      static_cast<std::size_t>(out.tex_height);
  out.atlas_hash = detail::fnv1a64(pixels, total);
  for (std::size_t i = 0; i < total; ++i)
    if (pixels[i] != 0) ++out.atlas_nonzero;
  return out;
}
}  // namespace detail

inline MergeReport112 merge_cjk_into_font112(
    ImFontAtlas* atlas, ImFont* font,
    const cjk104::CffFont& cjk_font,
    const std::vector<std::uint32_t>& codepoints,
    float px_size) {
  return detail::merge_into_font_core112(
      atlas, font, codepoints, px_size,
      cjk_font.ok() ? std::string()
                    : (cjk_font.error.empty()
                           ? std::string("cff_font_not_open")
                           : cjk_font.error),
      [&cjk_font](std::uint32_t cp, float px) {
        return cjk104::rasterize_codepoint(cjk_font, cp, px);
      });
}

inline std::string describe_merge112(
    const MergeReport112& report,
    const std::string& font_path) {
  if (!report.ok())
    return "Cjk112Merge error=" + report.error +
           " real_window=NOT_VERIFIED"
           " gpu_upload=NOT_VERIFIED font_copied=false";
  std::uint64_t ink = 0;
  for (const MergeEntry112& e : report.entries)
    ink += e.nonzero_pixels;
  return "Cjk112Merge glyphs=" +
         std::to_string(report.entries.size()) + "/" +
         std::to_string(report.requested) + " atlas=" +
         std::to_string(report.tex_width) + "x" +
         std::to_string(report.tex_height) +
         " px=" +
         std::to_string(static_cast<int>(report.pixel_size)) +
         " baseline_px=" +
         std::to_string(static_cast<int>(report.baseline_px)) +
         " cjk_ink=" + std::to_string(ink) + " hash=" +
         std::to_string(report.atlas_hash) + " font=" +
         font_path + " imgui=" IMGUI_VERSION
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED font_copied=false"
         " font_bundled=false a3_online_authorized=false";
}

// ---- Whole-window zh frame on the true atlas ------
// Menu bar (zh menus), left column with every zh
// panel title of the app registry, settings panel
// open on the right with localized layout titles.
// All zh text goes through the normal ImGui text
// path on the merged atlas; there are no cover-up
// quads. Caller begins the frame (UiContext) and
// applies the theme. Real window / click / GPU
// NOT_VERIFIED.
struct WholeWindowProbe112 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  settings110::SettingsPanelProbe110 settings;
  bool ok() const { return error.empty(); }
};

inline std::string render_zh_whole_window112(
    settings110::EditorSettings110* settings,
    const settings111::LocalizedCopy111& copy,
    WholeWindowProbe112* probe,
    const registry73::PanelRegistry& registry =
        settings111::app_registry111()) {
  WholeWindowProbe112 local;
  WholeWindowProbe112& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe112();
  if (settings == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_zh_whole_window112");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_zh_whole_window112");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(*settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry,
                                settings->visibility);
  out.view_menu_items = view_menu.item_count;

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  static const char* const kMenuKeys[] = {
      "menu.file", "menu.edit", "menu.view", "menu.play",
      "menu.window"};
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : kMenuKeys) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) ImGui::EndMenu();
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  const float left_width = 340.0f;
  const float body_height = display.y - menu_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels112", nullptr,
                   panel_flags)) {
    // Two columns so all 66 zh titles are inside
    // the window, not scrolled past the bottom.
    const float line_height =
        ImGui::GetTextLineHeightWithSpacing();
    const float top = ImGui::GetCursorPosY();
    const std::size_t half =
        (registry.panels.size() + 1) / 2;
    for (std::size_t i = 0; i < registry.panels.size();
         ++i) {
      const float col_x =
          i < half ? 8.0f : left_width * 0.52f;
      const std::size_t row = i < half ? i : i - half;
      ImGui::SetCursorPos(ImVec2(
          col_x, top + line_height * static_cast<float>(row)));
      ImGui::TextUnformatted(
          copy.panel_title(registry.panels[i].panel_id)
              .c_str());
      ++out.panel_titles;
    }
    ImGui::SetCursorPos(ImVec2(
        8.0f, top + line_height *
                      static_cast<float>(half + 1)));
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=0", out.view_menu_items);
    ImGui::Text("theme=%s language=%s dpi_milli=%d",
                theme108::theme_id_name(
                    settings->theme.current),
                i18n106::language_tag(
                    settings->language.current),
                settings->dpi_milli);
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(left_width, menu_height), ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  const std::map<std::string, std::string> panel_titles =
      copy.panel_titles();
  bool open = true;
  const std::string error =
      settings111::render_settings_window111(
          settings, &out.settings,
          copy.panel_title(settings111::kSettingsPanelId),
          &panel_titles, &open, registry);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::cjk112
