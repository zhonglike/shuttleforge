#pragma once

// Shuttleforge editor, 105th cut B group
// (2026-12-27): CJK raster really merged into a
// Dear ImGui font atlas, headless. Cut 103 had
// the merge as a data-layer plan (custom-rect /
// UV entries, 5 steps planned NOT RUN); cut 104
// produced real CJK alpha pixels from the system
// Noto Sans CJK SC face (read-only, in place,
// never copied or bundled) via the reused
// wf::font CFF Type2 interpreter. This cut does
// the merge for real against the vendored ImGui
// (third_party/imgui, docking 1.91.9b):
//
//   1. merge_cjk_into_atlas: each codepoint is
//      rasterised by cut 104, registered with
//      ImFontAtlas::AddCustomRectRegular next to
//      the embedded default font, the atlas is
//      built via GetTexDataAsAlpha8, and the
//      glyph alpha is written into the packed
//      custom-rect pixels. Readback is compared
//      pixel-exact against the source bitmap,
//      CalcCustomRectUV is checked against the
//      packed rect, rects are bounds- and
//      overlap-checked, and the RGBA32 view's
//      alpha channel is verified too. Duplicate
//      codepoints, unmapped codepoints, empty
//      (space) bitmaps and oversize bitmaps are
//      named refusals. The whole atlas alpha
//      buffer is FNV-1a hashed so determinism is
//      a checkable number, not a claim.
//   2. render_headless_frame: a real ImGui
//      context on that atlas, NewFrame, the CJK
//      text drawn into the background draw list
//      with AddImage per glyph (atlas UVs, real
//      advances, baseline aligned), Render, then
//      the resulting ImDrawData triangles are
//      software-rasterised (barycentric, nearest
//      atlas sampling, src-over blending) into a
//      grayscale canvas. That is the same vertex/
//      index/UV stream a GPU backend would draw;
//      only the final rasteriser is CPU here.
//
// Honest limits: no real window, no GPU texture
// upload, no backend renderer -- the atlas TexID
// is a dummy handle and pixels never leave CPU
// memory. real_window / gpu_upload NOT_VERIFIED.
// No hinting, no shaping (cut-104 limits carry).
// The system font stays read-only in place; only
// rasterised alpha coverage enters the atlas.
// Header-only; link the vendored ImGui sources.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cjk104.h"

namespace wf::editor::cjk105 {

inline constexpr bool kImGuiAtlasMerged = true;
inline constexpr bool kCustomRectApiUsed = true;
inline constexpr bool kDrawListSoftwareRasterised = true;
inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kHintingExecuted = false;
inline constexpr bool kShapingApplied = false;

inline constexpr std::size_t kMaxAtlasGlyphs = 64;
inline constexpr int kMaxGlyphBitmapSide = 2048;
inline constexpr std::size_t kMaxFrameGlyphs = 256;
inline constexpr int kMinCanvasSide = 16;
inline constexpr int kMaxCanvasSide = 4096;

namespace detail {
inline std::string err(const char* name, const std::string& ctx) {
  return std::string("Cjk105:") + name + ":" + ctx;
}
inline std::string cp_name(std::uint32_t cp) {
  return "cp=U+" + std::to_string(cp);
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

struct AtlasEntry {
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;
  int rect_index = -1;
  int x = 0, y = 0, width = 0, height = 0;  // packed rect
  float uv_min_x = 0, uv_min_y = 0;
  float uv_max_x = 0, uv_max_y = 0;
  int bearing_x = 0, bearing_y = 0;
  float advance_px = 0;
  std::uint64_t source_nonzero = 0;
  std::uint64_t source_alpha_sum = 0;
  std::uint64_t readback_mismatches = 0;  // Alpha8, pixel-exact
  std::uint64_t rgba_mismatches = 0;      // RGBA32 alpha channel
};

struct AtlasMerge {
  std::string error;  // "" when usable
  std::unique_ptr<ImFontAtlas> atlas;
  std::vector<AtlasEntry> entries;
  std::vector<cjk104::GlyphRaster> glyphs;  // source bitmaps
  int tex_width = 0, tex_height = 0;
  std::uint64_t atlas_hash = 0;      // FNV-1a of Alpha8 buffer
  std::uint64_t atlas_nonzero = 0;   // whole atlas, incl. font
  float pixel_size = 0;
  bool ok() const {
    return error.empty() && atlas != nullptr && tex_width > 0;
  }
  const AtlasEntry* find(std::uint32_t cp) const {
    for (const AtlasEntry& e : entries)
      if (e.codepoint == cp) return &e;
    return nullptr;
  }
};

// Rasterise + pack + write + verify. The atlas
// also carries ImGui's embedded default font, so
// the CJK rects provably coexist with a real
// font in one texture.
inline AtlasMerge merge_cjk_into_atlas(
    const cjk104::CffFont& font,
    const std::vector<std::uint32_t>& cps, float px_size) {
  AtlasMerge out;
  out.pixel_size = px_size;
  if (!font.ok()) {
    out.error = detail::err("FontNotUsable", font.error);
    return out;
  }
  if (cps.empty() || cps.size() > kMaxAtlasGlyphs) {
    out.error = detail::err(
        "GlyphCountInvalid",
        "count=" + std::to_string(cps.size()));
    return out;
  }
  for (std::size_t i = 0; i < cps.size(); ++i)
    for (std::size_t j = i + 1; j < cps.size(); ++j)
      if (cps[i] == cps[j]) {
        out.error = detail::err("DuplicateCodepoint",
                                detail::cp_name(cps[i]));
        return out;
      }
  for (std::uint32_t cp : cps) {
    cjk104::GlyphRaster g =
        cjk104::rasterize_codepoint(font, cp, px_size);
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
    out.glyphs.push_back(std::move(g));
  }

  out.atlas = std::make_unique<ImFontAtlas>();
  out.atlas->AddFontDefault();
  std::vector<int> rect_ids;
  for (const cjk104::GlyphRaster& g : out.glyphs) {
    const int id =
        out.atlas->AddCustomRectRegular(g.width, g.height);
    if (id < 0) {
      out.error = detail::err("CustomRectRefused",
                              detail::cp_name(g.codepoint));
      return out;
    }
    rect_ids.push_back(id);
  }

  unsigned char* pixels = nullptr;
  int bpp = 0;
  out.atlas->GetTexDataAsAlpha8(&pixels, &out.tex_width,
                                &out.tex_height, &bpp);
  if (pixels == nullptr || bpp != 1 || out.tex_width <= 0 ||
      out.tex_height <= 0) {
    out.error = detail::err("AtlasBuildFailed",
                            "alpha8 pixels unavailable");
    return out;
  }

  for (std::size_t i = 0; i < out.glyphs.size(); ++i) {
    const cjk104::GlyphRaster& g = out.glyphs[i];
    const ImFontAtlasCustomRect* rect =
        out.atlas->GetCustomRectByIndex(rect_ids[i]);
    if (rect == nullptr || !rect->IsPacked()) {
      out.error = detail::err("RectNotPacked",
                              detail::cp_name(g.codepoint));
      return out;
    }
    AtlasEntry e;
    e.codepoint = g.codepoint;
    e.glyph_id = g.glyph_id;
    e.rect_index = rect_ids[i];
    e.x = rect->X;
    e.y = rect->Y;
    e.width = rect->Width;
    e.height = rect->Height;
    e.bearing_x = g.bearing_x;
    e.bearing_y = g.bearing_y;
    e.advance_px = g.advance_px;
    e.source_nonzero = g.nonzero_pixels;
    e.source_alpha_sum = g.alpha_sum;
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
    out.atlas->CalcCustomRectUV(rect, &uv_min, &uv_max);
    e.uv_min_x = uv_min.x;
    e.uv_min_y = uv_min.y;
    e.uv_max_x = uv_max.x;
    e.uv_max_y = uv_max.y;
    const float want_min_x =
        static_cast<float>(e.x) / out.tex_width;
    const float want_min_y =
        static_cast<float>(e.y) / out.tex_height;
    const float want_max_x =
        static_cast<float>(e.x + e.width) / out.tex_width;
    const float want_max_y =
        static_cast<float>(e.y + e.height) / out.tex_height;
    if (std::fabs(e.uv_min_x - want_min_x) > 1e-6f ||
        std::fabs(e.uv_min_y - want_min_y) > 1e-6f ||
        std::fabs(e.uv_max_x - want_max_x) > 1e-6f ||
        std::fabs(e.uv_max_y - want_max_y) > 1e-6f) {
      out.error = detail::err("UvMismatch",
                              detail::cp_name(g.codepoint));
      return out;
    }
    // Write the glyph alpha into the packed rect.
    for (int y = 0; y < g.height; ++y)
      for (int x = 0; x < g.width; ++x)
        pixels[static_cast<std::size_t>(e.y + y) *
                   out.tex_width +
               (e.x + x)] =
            g.alpha[static_cast<std::size_t>(y) * g.width + x];
    out.entries.push_back(e);
  }

  // Rects must not overlap each other.
  for (std::size_t i = 0; i < out.entries.size(); ++i)
    for (std::size_t j = i + 1; j < out.entries.size(); ++j) {
      const AtlasEntry& a = out.entries[i];
      const AtlasEntry& b = out.entries[j];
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

  // Pixel-exact readback, Alpha8 then RGBA32 alpha.
  for (std::size_t i = 0; i < out.entries.size(); ++i) {
    AtlasEntry& e = out.entries[i];
    const cjk104::GlyphRaster& g = out.glyphs[i];
    for (int y = 0; y < e.height; ++y)
      for (int x = 0; x < e.width; ++x) {
        const std::uint8_t got =
            pixels[static_cast<std::size_t>(e.y + y) *
                       out.tex_width +
                   (e.x + x)];
        const std::uint8_t want =
            g.alpha[static_cast<std::size_t>(y) * g.width + x];
        if (got != want) ++e.readback_mismatches;
      }
    if (e.readback_mismatches != 0) {
      out.error = detail::err(
          "ReadbackMismatch",
          detail::cp_name(e.codepoint) + " mismatches=" +
              std::to_string(e.readback_mismatches));
      return out;
    }
  }
  unsigned char* rgba = nullptr;
  int rgba_w = 0, rgba_h = 0, rgba_bpp = 0;
  out.atlas->GetTexDataAsRGBA32(&rgba, &rgba_w, &rgba_h,
                                &rgba_bpp);
  if (rgba == nullptr || rgba_bpp != 4 ||
      rgba_w != out.tex_width || rgba_h != out.tex_height) {
    out.error = detail::err("AtlasBuildFailed",
                            "rgba32 pixels unavailable");
    return out;
  }
  for (std::size_t i = 0; i < out.entries.size(); ++i) {
    AtlasEntry& e = out.entries[i];
    const cjk104::GlyphRaster& g = out.glyphs[i];
    for (int y = 0; y < e.height; ++y)
      for (int x = 0; x < e.width; ++x) {
        const std::size_t at =
            (static_cast<std::size_t>(e.y + y) * out.tex_width +
             (e.x + x)) *
            4;
        const std::uint8_t want =
            g.alpha[static_cast<std::size_t>(y) * g.width + x];
        if (rgba[at + 3] != want) ++e.rgba_mismatches;
      }
    if (e.rgba_mismatches != 0) {
      out.error = detail::err(
          "RgbaMismatch",
          detail::cp_name(e.codepoint) + " mismatches=" +
              std::to_string(e.rgba_mismatches));
      return out;
    }
  }

  const std::size_t total =
      static_cast<std::size_t>(out.tex_width) * out.tex_height;
  out.atlas_hash = detail::fnv1a64(pixels, total);
  for (std::size_t i = 0; i < total; ++i)
    if (pixels[i] != 0) ++out.atlas_nonzero;
  return out;
}

inline std::string describe_merge(const AtlasMerge& m) {
  if (!m.ok())
    return "Cjk105Merge error=" + m.error;
  std::uint64_t ink = 0;
  for (const AtlasEntry& e : m.entries) ink += e.source_nonzero;
  return "Cjk105Merge glyphs=" +
         std::to_string(m.entries.size()) + " atlas=" +
         std::to_string(m.tex_width) + "x" +
         std::to_string(m.tex_height) +
         " atlas_nonzero=" + std::to_string(m.atlas_nonzero) +
         " cjk_ink=" + std::to_string(ink) + " hash=" +
         std::to_string(m.atlas_hash) +
         " imgui=" IMGUI_VERSION
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " font_copied=false";
}

inline std::string describe_entry(const AtlasEntry& e) {
  return "Cjk105Entry " + detail::cp_name(e.codepoint) +
         " gid=" + std::to_string(e.glyph_id) +
         " rect=" + std::to_string(e.rect_index) + " at=" +
         std::to_string(e.x) + "," + std::to_string(e.y) +
         " size=" + std::to_string(e.width) + "x" +
         std::to_string(e.height) + " uv=[" +
         std::to_string(e.uv_min_x) + "," +
         std::to_string(e.uv_min_y) + "]-[" +
         std::to_string(e.uv_max_x) + "," +
         std::to_string(e.uv_max_y) + "] nonzero=" +
         std::to_string(e.source_nonzero) +
         " readback_mismatches=" +
         std::to_string(e.readback_mismatches) +
         " rgba_mismatches=" +
         std::to_string(e.rgba_mismatches);
}

// Copy of the atlas Alpha8 buffer (evidence PNGs).
inline std::vector<std::uint8_t> atlas_alpha_copy(
    AtlasMerge& m) {
  std::vector<std::uint8_t> out;
  if (!m.ok()) return out;
  unsigned char* pixels = nullptr;
  int w = 0, h = 0, bpp = 0;
  m.atlas->GetTexDataAsAlpha8(&pixels, &w, &h, &bpp);
  if (pixels == nullptr || bpp != 1) return out;
  out.assign(pixels,
             pixels + static_cast<std::size_t>(w) * h);
  return out;
}

struct HeadlessFrame {
  std::string error;
  int width = 0, height = 0;
  std::vector<std::uint8_t> ink;  // 255 - gray, row-major
  std::uint64_t nonzero_pixels = 0;
  std::uint64_t alpha_sum = 0;
  int draw_cmds = 0;
  int total_vtx = 0;
  int total_idx = 0;
  int glyph_quads = 0;
  // Every vertex UV in the draw data, for UV
  // assertions against the atlas entries.
  std::vector<std::array<float, 2>> vertex_uvs;
  bool ok() const { return error.empty() && width > 0; }
};

// One real ImGui frame on the merged atlas, then
// CPU-rasterise its draw data. Text is laid out
// by real advance on one baseline; each glyph is
// an AddImage quad sampling its custom rect.
inline HeadlessFrame render_headless_frame(
    AtlasMerge& m, const std::vector<std::uint32_t>& cps,
    int canvas_width, int canvas_height, float origin_x,
    float baseline_y) {
  HeadlessFrame out;
  out.width = canvas_width;
  out.height = canvas_height;
  if (!m.ok()) {
    out.error = detail::err("AtlasNotUsable", m.error);
    return out;
  }
  if (cps.empty() || cps.size() > kMaxFrameGlyphs) {
    out.error = detail::err(
        "TextGlyphCountInvalid",
        "count=" + std::to_string(cps.size()));
    return out;
  }
  if (canvas_width < kMinCanvasSide ||
      canvas_width > kMaxCanvasSide ||
      canvas_height < kMinCanvasSide ||
      canvas_height > kMaxCanvasSide) {
    out.error = detail::err(
        "CanvasInvalid",
        "size=" + std::to_string(canvas_width) + "x" +
            std::to_string(canvas_height));
    return out;
  }
  std::vector<const AtlasEntry*> line;
  float pen = origin_x;
  for (std::uint32_t cp : cps) {
    const AtlasEntry* e = m.find(cp);
    if (e == nullptr) {
      out.error = detail::err("CodepointNotInAtlas",
                              detail::cp_name(cp));
      return out;
    }
    line.push_back(e);
    pen += e->advance_px;
  }
  if (origin_x < 0 || pen > canvas_width || baseline_y < 0 ||
      baseline_y > canvas_height) {
    out.error = detail::err(
        "TextExceedsCanvas",
        "pen_end=" + std::to_string(static_cast<int>(pen)) +
            " canvas=" + std::to_string(canvas_width) + "x" +
            std::to_string(canvas_height));
    return out;
  }
  if (ImGui::GetCurrentContext() != nullptr) {
    out.error = detail::err("ImGuiContextAlreadyActive",
                            "refusing to clobber caller context");
    return out;
  }

  // Dummy texture handle: pixels stay on CPU, no
  // GPU upload is claimed (NOT_VERIFIED).
  m.atlas->SetTexID(static_cast<ImTextureID>(0xC105));
  ImGuiContext* ctx = ImGui::CreateContext(m.atlas.get());
  ImGuiIO& io = ImGui::GetIO();
  io.DisplaySize = ImVec2(static_cast<float>(canvas_width),
                          static_cast<float>(canvas_height));
  io.DeltaTime = 1.0f / 60.0f;
  io.IniFilename = nullptr;
  ImGui::NewFrame();
  ImDrawList* dl = ImGui::GetBackgroundDrawList();
  dl->AddRectFilled(
      ImVec2(0, 0),
      ImVec2(static_cast<float>(canvas_width),
             static_cast<float>(canvas_height)),
      IM_COL32(255, 255, 255, 255));
  float x = origin_x;
  for (const AtlasEntry* e : line) {
    const ImVec2 p_min(x + e->bearing_x,
                       baseline_y - e->bearing_y);
    const ImVec2 p_max(p_min.x + e->width,
                       p_min.y + e->height);
    dl->AddImage(m.atlas->TexID, p_min, p_max,
                 ImVec2(e->uv_min_x, e->uv_min_y),
                 ImVec2(e->uv_max_x, e->uv_max_y),
                 IM_COL32(0, 0, 0, 255));
    x += e->advance_px;
  }
  out.glyph_quads = static_cast<int>(line.size());
  ImGui::Render();
  ImDrawData* dd = ImGui::GetDrawData();

  // Snapshot draw data before destroying context.
  struct Tri {
    ImDrawVert v[3];
    ImVec4 clip;
  };
  std::vector<Tri> tris;
  if (dd != nullptr) {
    out.total_vtx = dd->TotalVtxCount;
    out.total_idx = dd->TotalIdxCount;
    for (int li = 0; li < dd->CmdListsCount; ++li) {
      const ImDrawList* list = dd->CmdLists[li];
      for (const ImDrawVert& v : list->VtxBuffer)
        out.vertex_uvs.push_back({v.uv.x, v.uv.y});
      for (const ImDrawCmd& cmd : list->CmdBuffer) {
        ++out.draw_cmds;
        if (cmd.UserCallback != nullptr) continue;
        for (unsigned int i = 0; i + 2 < cmd.ElemCount;
             i += 3) {
          Tri t;
          t.clip = cmd.ClipRect;
          for (int k = 0; k < 3; ++k) {
            const unsigned int idx =
                list->IdxBuffer[static_cast<int>(cmd.IdxOffset) +
                                static_cast<int>(i) + k];
            t.v[k] = list->VtxBuffer[static_cast<int>(
                cmd.VtxOffset + idx)];
          }
          tris.push_back(t);
        }
      }
    }
  }
  ImGui::DestroyContext(ctx);
  if (tris.empty()) {
    out.error = detail::err("DrawDataEmpty",
                            "no triangles from Render");
    return out;
  }

  const std::vector<std::uint8_t> tex = atlas_alpha_copy(m);
  if (tex.size() != static_cast<std::size_t>(m.tex_width) *
                        m.tex_height) {
    out.error = detail::err("AtlasPixelsUnavailable",
                            "after frame");
    return out;
  }
  std::vector<float> gray(
      static_cast<std::size_t>(canvas_width) * canvas_height,
      255.0f);
  for (const Tri& t : tris) {
    const float min_x =
        std::min({t.v[0].pos.x, t.v[1].pos.x, t.v[2].pos.x});
    const float max_x =
        std::max({t.v[0].pos.x, t.v[1].pos.x, t.v[2].pos.x});
    const float min_y =
        std::min({t.v[0].pos.y, t.v[1].pos.y, t.v[2].pos.y});
    const float max_y =
        std::max({t.v[0].pos.y, t.v[1].pos.y, t.v[2].pos.y});
    const int x0 = std::max(
        0, static_cast<int>(std::floor(std::max(min_x, t.clip.x))));
    const int x1 = std::min(
        canvas_width - 1,
        static_cast<int>(std::ceil(std::min(max_x, t.clip.z))));
    const int y0 = std::max(
        0, static_cast<int>(std::floor(std::max(min_y, t.clip.y))));
    const int y1 = std::min(
        canvas_height - 1,
        static_cast<int>(std::ceil(std::min(max_y, t.clip.w))));
    const float denom =
        (t.v[1].pos.y - t.v[2].pos.y) *
            (t.v[0].pos.x - t.v[2].pos.x) +
        (t.v[2].pos.x - t.v[1].pos.x) *
            (t.v[0].pos.y - t.v[2].pos.y);
    if (std::fabs(denom) < 1e-9f) continue;
    for (int py = y0; py <= y1; ++py)
      for (int px = x0; px <= x1; ++px) {
        const float cx = px + 0.5f, cy = py + 0.5f;
        const float w0 =
            ((t.v[1].pos.y - t.v[2].pos.y) * (cx - t.v[2].pos.x) +
             (t.v[2].pos.x - t.v[1].pos.x) *
                 (cy - t.v[2].pos.y)) /
            denom;
        const float w1 =
            ((t.v[2].pos.y - t.v[0].pos.y) * (cx - t.v[2].pos.x) +
             (t.v[0].pos.x - t.v[2].pos.x) *
                 (cy - t.v[2].pos.y)) /
            denom;
        const float w2 = 1.0f - w0 - w1;
        if (w0 < 0 || w1 < 0 || w2 < 0) continue;
        const float u = w0 * t.v[0].uv.x + w1 * t.v[1].uv.x +
                        w2 * t.v[2].uv.x;
        const float v = w0 * t.v[0].uv.y + w1 * t.v[1].uv.y +
                        w2 * t.v[2].uv.y;
        const int tx = std::clamp(
            static_cast<int>(u * m.tex_width), 0,
            m.tex_width - 1);
        const int ty = std::clamp(
            static_cast<int>(v * m.tex_height), 0,
            m.tex_height - 1);
        const float tex_a =
            tex[static_cast<std::size_t>(ty) * m.tex_width + tx] /
            255.0f;
        float col_r = 0, col_a = 0;
        const float ws[3] = {w0, w1, w2};
        for (int k = 0; k < 3; ++k) {
          col_r += ws[k] * ((t.v[k].col >> IM_COL32_R_SHIFT) &
                            0xFF);
          col_a += ws[k] * ((t.v[k].col >> IM_COL32_A_SHIFT) &
                            0xFF);
        }
        const float sa = (col_a / 255.0f) * tex_a;
        float& dst = gray[static_cast<std::size_t>(py) *
                              canvas_width +
                          px];
        dst = col_r * sa + dst * (1.0f - sa);
      }
  }
  out.ink.assign(gray.size(), 0);
  for (std::size_t i = 0; i < gray.size(); ++i) {
    const float ink =
        std::clamp(255.0f - gray[i], 0.0f, 255.0f);
    out.ink[i] = static_cast<std::uint8_t>(std::lround(ink));
    if (out.ink[i] != 0) ++out.nonzero_pixels;
    out.alpha_sum += out.ink[i];
  }
  return out;
}

inline std::string describe_frame(const HeadlessFrame& f) {
  if (!f.ok()) return "Cjk105Frame error=" + f.error;
  return "Cjk105Frame canvas=" + std::to_string(f.width) +
         "x" + std::to_string(f.height) +
         " glyph_quads=" + std::to_string(f.glyph_quads) +
         " draw_cmds=" + std::to_string(f.draw_cmds) +
         " vtx=" + std::to_string(f.total_vtx) +
         " idx=" + std::to_string(f.total_idx) +
         " nonzero=" + std::to_string(f.nonzero_pixels) +
         " alpha_sum=" + std::to_string(f.alpha_sum) +
         " raster=cpu_draw_data"
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED";
}

}  // namespace wf::editor::cjk105
