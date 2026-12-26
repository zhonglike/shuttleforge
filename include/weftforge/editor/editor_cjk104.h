#pragma once

// Shuttleforge editor, 104th cut B group
// (2026-12-27): CFF Type2 charstring raster --
// real CJK pixels out. Cut 103 read the system
// Noto Sans CJK cmap for real but refused its
// CFF outlines by name (its own pipeline is
// glyf-only). The Type2 interpreter already
// exists in framework/font_raster.h (wf::font,
// 2026-12-25): CFF v1 INDEX/DICT, charset
// 0/1/2, CID ROS/FDArray/FDSelect 0/3, local/
// global subrs, and a Type2 charstring
// interpreter covering hstem/vstem/hstemhm/
// vstemhm, hintmask/cntrmask (parsed, never
// hinted), rmoveto/hmoveto/vmoveto, rlineto/
// hlineto/vlineto, rrcurveto/hhcurveto/
// hvcurveto/vhcurveto/vvcurveto, rcurveline/
// rlinecurve, hflex/flex/hflex1/flex1,
// callsubr/callgsubr/return/endchar and the
// arithmetic/logic escapes (and/or/not/abs/
// add/sub/div/mul/neg/eq/drop/put/get/ifelse/
// random/sqrt/dup/exch/index/roll). Deprecated
// seac and unknown/reserved operators are
// named rejections there (SeacUnsupported /
// BadCharstring), never silent. Its raster is
// scanline nonzero-winding supersampled
// coverage. This header REUSES that pipeline
// (no second interpreter) and bridges it to
// the cut-103 editor layer:
//
//   1. open_system_cff_font_readonly: cut-103
//      opens the system font read-only in place
//      (absolute system paths only, personal
//      directories refused, SC TTC face selected
//      by name) and wf::font parses THE SAME
//      face index from the same in-memory bytes.
//      Face identity is cross-checked (upem,
//      num_glyphs, per-codepoint glyph id and
//      advance agree between the two readers);
//      a mismatch is a named refusal. A glyf
//      face is refused by name (FontNotCff) --
//      this layer is the CFF path, cut 103
//      remains the glyf path. The font file is
//      never copied, bundled, redistributed or
//      written into the repo.
//   2. rasterize_codepoint: cmap -> glyph id
//      (both readers must agree), Type2 outline
//      with named error propagation (seac /
//      bad charstring surface by name, not as
//      an empty bitmap), then nonzero-winding
//      alpha coverage with ink statistics.
//   3. render_strip: several codepoints laid
//      out by real hmtx advance into one alpha
//      canvas (baseline-aligned), plus a small
//      dependency-free grayscale PNG encoder
//      (stored zlib blocks) so evidence images
//      can be written headlessly.
//
// Honest limits: no hinting execution, no CFF2,
// no seac composites (named rejection), no
// shaping (GSUB/GPOS not applied), no ImGui
// atlas upload, no window. real_window / GPU
// NOT_VERIFIED. Header-only.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_cjk103.h"
#include "weftforge/framework/font_raster.h"

namespace wf::editor::cjk104 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kImGuiAtlasTouched = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontRedistributed = false;
// True via reuse of wf::font (font_raster.h);
// cut 103's own glyf pipeline is unchanged.
inline constexpr bool kCffRasterPipeline = true;
inline constexpr bool kType2InterpreterReused = true;
inline constexpr bool kHintingExecuted = false;
inline constexpr bool kSeacSupported = false;  // named rejection

inline constexpr float kMinPixelSize = 6.0f;
inline constexpr float kMaxPixelSize = 256.0f;
inline constexpr std::size_t kMaxStripGlyphs = 64;

namespace detail {
inline std::string err(const char* name, const std::string& ctx) {
  return std::string("Cjk104:") + name + ":" + ctx;
}
}  // namespace detail

struct CffFont {
  std::string error;  // "" when usable
  cjk103::ParsedFont meta;              // cut-103 reader (face/cmap)
  std::optional<font::Font> font;       // wf::font, same face
  bool ok() const { return error.empty() && font.has_value(); }
};

// Parse bytes already in memory: cut-103 selects
// the face, wf::font parses that same face, and
// the two readers must agree on identity.
inline CffFont parse_cff_font_bytes(std::vector<std::uint8_t> bytes,
                                    std::string label) {
  CffFont out;
  out.meta = cjk103::parse_font_bytes(bytes, label);
  if (!out.meta.ok()) {
    out.error = out.meta.error;
    return out;
  }
  if (!out.meta.has_cff) {
    out.error = detail::err(
        "FontNotCff",
        "family=" + out.meta.family +
            " glyf=" + (out.meta.has_glyf ? "true" : "false") +
            ":use_cut103_glyf_pipeline");
    return out;
  }
  font::ParseResult res =
      font::FontParser::parse(std::move(bytes), out.meta.face_index);
  if (!res.ok()) {
    out.error = detail::err(
        font::font_error_name(res.error),
        res.detail.empty() ? "face=" +
                                 std::to_string(out.meta.face_index)
                           : res.detail);
    return out;
  }
  if (!res.font->is_cff()) {
    out.error = detail::err("FontNotCff",
                            "family=" + out.meta.family);
    return out;
  }
  if (res.font->units_per_em() != out.meta.units_per_em ||
      res.font->num_glyphs() != out.meta.num_glyphs) {
    out.error = detail::err(
        "FaceMismatch",
        "upem103=" + std::to_string(out.meta.units_per_em) +
            " upem_font=" +
            std::to_string(res.font->units_per_em()) +
            " glyphs103=" + std::to_string(out.meta.num_glyphs) +
            " glyphs_font=" +
            std::to_string(res.font->num_glyphs()));
    return out;
  }
  out.font = std::move(res.font);
  return out;
}

// Open a system CFF font read-only, in place.
// Path policy is cut 103's (absolute system
// paths only); bytes live in memory only.
inline CffFont open_system_cff_font_readonly(const std::string& path) {
  cjk103::ParsedFont meta = cjk103::open_system_font_readonly(path);
  if (!meta.ok()) {
    CffFont out;
    out.error = meta.error;
    out.meta = std::move(meta);
    return out;
  }
  // Reuse the exact bytes cut 103 read; the file
  // itself is opened once, read-only, in place.
  return parse_cff_font_bytes(meta.data, path);
}

inline std::string describe_font(const CffFont& f) {
  if (!f.ok())
    return "Cjk104Font error=" + f.error +
           " font_copied=false font_redistributed=false";
  const font::Font& font = *f.font;
  return "Cjk104Font family=" + f.meta.family +
         " face=" + std::to_string(f.meta.face_index) + "/" +
         std::to_string(f.meta.face_count) +
         " selection=" + f.meta.face_selection +
         " cff_font_name=" + font.cff_font_name() +
         " cid=" + (font.is_cid_keyed() ? "true" : "false") +
         " ros=" + font.cff_registry() + "/" +
         font.cff_ordering() + "+" +
         std::to_string(font.cff_supplement()) +
         " charset_format=" +
         std::to_string(font.cff_charset_format()) +
         " font_dicts=" +
         std::to_string(font.cff_font_dict_count()) +
         " units_per_em=" + std::to_string(font.units_per_em()) +
         " num_glyphs=" + std::to_string(font.num_glyphs()) +
         " cmap_format=" + std::to_string(f.meta.cmap_format) +
         " type2_interpreter=reused_wf_font"
         " hinting_executed=false"
         " font_copied=false font_redistributed=false"
         " real_window=NOT_VERIFIED gpu=NOT_VERIFIED";
}

struct GlyphRaster {
  std::string error;  // "" on success (empty glyph is success)
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;
  int advance_units = 0;
  float charstring_width_units = 0;
  std::size_t contour_count = 0;
  std::size_t point_count = 0;
  float x_min = 0, y_min = 0, x_max = 0, y_max = 0;  // font units
  int width = 0, height = 0;
  int bearing_x = 0, bearing_y = 0;
  float advance_px = 0;
  std::vector<std::uint8_t> alpha;  // row-major, top row first
  std::uint64_t nonzero_pixels = 0;
  std::uint64_t full_pixels = 0;  // alpha == 255
  std::uint64_t alpha_sum = 0;
  bool ok() const { return error.empty(); }
  bool empty() const { return width <= 0 || height <= 0; }
};

// cmap -> Type2 outline -> nonzero-winding alpha.
// Unmapped codepoints and unsupported charstrings
// (seac, unknown operators) are named refusals.
inline GlyphRaster rasterize_codepoint(const CffFont& f,
                                       std::uint32_t cp,
                                       float px_size,
                                       int supersample = 4) {
  GlyphRaster out;
  out.codepoint = cp;
  if (!f.ok()) {
    out.error = detail::err("FontNotUsable", f.error);
    return out;
  }
  if (!(px_size >= kMinPixelSize && px_size <= kMaxPixelSize)) {
    out.error = detail::err(
        "PixelSizeOutOfRange",
        "px=" + std::to_string(static_cast<int>(px_size)));
    return out;
  }
  const font::Font& font = *f.font;
  const std::uint32_t gid103 = f.meta.glyph_id(cp);
  const std::uint16_t gid = font.glyph_id(cp);
  if (gid == 0) {
    out.error = detail::err(
        "CodepointUnmapped",
        "cp=U+" + std::to_string(cp));
    return out;
  }
  if (gid103 != gid) {
    out.error = detail::err(
        "GlyphIdMismatch",
        "cp=U+" + std::to_string(cp) +
            " gid103=" + std::to_string(gid103) +
            " gid_font=" + std::to_string(gid));
    return out;
  }
  out.glyph_id = gid;
  out.advance_units = font.advance_units(gid);
  if (f.meta.advance_units(gid) != out.advance_units) {
    out.error = detail::err(
        "AdvanceMismatch",
        "cp=U+" + std::to_string(cp) +
            " advance103=" +
            std::to_string(f.meta.advance_units(gid)) +
            " advance_font=" + std::to_string(out.advance_units));
    return out;
  }
  font::Outline outline;
  float width = 0;
  const font::FontError e = font.outline(gid, outline, &width);
  if (e != font::FontError::Ok) {
    out.error = detail::err(font::font_error_name(e),
                            "cp=U+" + std::to_string(cp) +
                                " gid=" + std::to_string(gid));
    return out;
  }
  out.charstring_width_units = width;
  out.contour_count = outline.contours.size();
  for (const auto& c : outline.contours)
    out.point_count += c.points.size();
  out.x_min = outline.x_min;
  out.y_min = outline.y_min;
  out.x_max = outline.x_max;
  out.y_max = outline.y_max;
  font::GlyphBitmap bmp =
      font::rasterize_glyph(font, gid, px_size, supersample);
  out.width = bmp.width;
  out.height = bmp.height;
  out.bearing_x = bmp.bearing_x;
  out.bearing_y = bmp.bearing_y;
  out.advance_px = bmp.advance_px;
  out.alpha = std::move(bmp.coverage);
  for (std::uint8_t a : out.alpha) {
    if (a != 0) ++out.nonzero_pixels;
    if (a == 255) ++out.full_pixels;
    out.alpha_sum += a;
  }
  return out;
}

inline std::string describe_glyph(const GlyphRaster& g) {
  if (!g.ok())
    return "Cjk104Glyph error=" + g.error;
  return "Cjk104Glyph cp=U+" + std::to_string(g.codepoint) +
         " gid=" + std::to_string(g.glyph_id) +
         " advance_units=" + std::to_string(g.advance_units) +
         " charstring_width=" +
         std::to_string(static_cast<int>(g.charstring_width_units)) +
         " contours=" + std::to_string(g.contour_count) +
         " points=" + std::to_string(g.point_count) +
         " bitmap=" + std::to_string(g.width) + "x" +
         std::to_string(g.height) +
         " nonzero=" + std::to_string(g.nonzero_pixels) +
         " full=" + std::to_string(g.full_pixels) +
         " alpha_sum=" + std::to_string(g.alpha_sum);
}

struct Strip {
  std::string error;
  int width = 0, height = 0;
  int baseline_y = 0;  // row of the baseline from top
  std::vector<std::uint8_t> alpha;  // row-major, top first
  std::vector<GlyphRaster> glyphs;
  std::uint64_t nonzero_pixels = 0;
  std::uint64_t alpha_sum = 0;
  bool ok() const { return error.empty(); }
};

// Lay glyphs out by real advance on one baseline.
// Canvas height spans the tallest ascent/descent
// actually present; ink is max-composited.
inline Strip render_strip(const CffFont& f,
                          const std::vector<std::uint32_t>& cps,
                          float px_size, int supersample = 4) {
  Strip out;
  if (cps.empty() || cps.size() > kMaxStripGlyphs) {
    out.error = detail::err(
        "StripGlyphCountInvalid",
        "count=" + std::to_string(cps.size()));
    return out;
  }
  float pen = 0;
  int ascent = 0, descent = 0;
  std::vector<float> pens;
  for (std::uint32_t cp : cps) {
    GlyphRaster g = rasterize_codepoint(f, cp, px_size, supersample);
    if (!g.ok()) {
      out.error = g.error;
      return out;
    }
    pens.push_back(pen);
    pen += g.advance_px;
    ascent = std::max(ascent, g.bearing_y);
    descent = std::max(descent, g.height - g.bearing_y);
    out.glyphs.push_back(std::move(g));
  }
  out.width = static_cast<int>(std::ceil(pen));
  out.height = ascent + descent;
  out.baseline_y = ascent;
  if (out.width <= 0 || out.height <= 0) {
    out.error = detail::err("StripEmpty", "no ink extents");
    return out;
  }
  out.alpha.assign(
      static_cast<std::size_t>(out.width) * out.height, 0);
  for (std::size_t i = 0; i < out.glyphs.size(); ++i) {
    const GlyphRaster& g = out.glyphs[i];
    const int ox = static_cast<int>(std::lround(pens[i])) +
                   g.bearing_x;
    const int oy = out.baseline_y - g.bearing_y;
    for (int y = 0; y < g.height; ++y) {
      const int cy = oy + y;
      if (cy < 0 || cy >= out.height) continue;
      for (int x = 0; x < g.width; ++x) {
        const int cx = ox + x;
        if (cx < 0 || cx >= out.width) continue;
        std::uint8_t& dst = out.alpha[static_cast<std::size_t>(cy) *
                                          out.width +
                                      cx];
        dst = std::max(
            dst, g.alpha[static_cast<std::size_t>(y) * g.width + x]);
      }
    }
  }
  for (std::uint8_t a : out.alpha) {
    if (a != 0) ++out.nonzero_pixels;
    out.alpha_sum += a;
  }
  return out;
}

// ------------------------------------------------------ PNG out
// Minimal 8-bit grayscale PNG: stored (uncom-
// pressed) zlib blocks, filter 0 rows. Evidence
// images stay small because the canvases are
// small; no compression library is pulled in.
namespace detail {
inline std::uint32_t crc32(const std::uint8_t* data, std::size_t n) {
  std::uint32_t crc = 0xFFFFFFFFu;
  for (std::size_t i = 0; i < n; ++i) {
    crc ^= data[i];
    for (int k = 0; k < 8; ++k)
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
  }
  return crc ^ 0xFFFFFFFFu;
}
inline void put_be32(std::vector<std::uint8_t>* b, std::uint32_t v) {
  b->push_back(static_cast<std::uint8_t>(v >> 24));
  b->push_back(static_cast<std::uint8_t>(v >> 16));
  b->push_back(static_cast<std::uint8_t>(v >> 8));
  b->push_back(static_cast<std::uint8_t>(v));
}
inline void put_chunk(std::vector<std::uint8_t>* b, const char* type,
                      const std::vector<std::uint8_t>& payload) {
  put_be32(b, static_cast<std::uint32_t>(payload.size()));
  const std::size_t crc_begin = b->size();
  for (int i = 0; i < 4; ++i)
    b->push_back(static_cast<std::uint8_t>(type[i]));
  b->insert(b->end(), payload.begin(), payload.end());
  put_be32(b, crc32(b->data() + crc_begin,
                    4 + payload.size()));
}
}  // namespace detail

inline std::vector<std::uint8_t> encode_gray_png(
    int width, int height, const std::vector<std::uint8_t>& gray) {
  std::vector<std::uint8_t> out;
  if (width <= 0 || height <= 0 ||
      gray.size() !=
          static_cast<std::size_t>(width) * height)
    return out;
  const std::uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  out.insert(out.end(), sig, sig + 8);
  std::vector<std::uint8_t> ihdr;
  detail::put_be32(&ihdr, static_cast<std::uint32_t>(width));
  detail::put_be32(&ihdr, static_cast<std::uint32_t>(height));
  ihdr.push_back(8);  // bit depth
  ihdr.push_back(0);  // color type: grayscale
  ihdr.push_back(0);  // compression
  ihdr.push_back(0);  // filter
  ihdr.push_back(0);  // interlace
  detail::put_chunk(&out, "IHDR", ihdr);
  // Raw scanlines with filter byte 0.
  std::vector<std::uint8_t> raw;
  raw.reserve(static_cast<std::size_t>(height) * (width + 1));
  for (int y = 0; y < height; ++y) {
    raw.push_back(0);
    const std::uint8_t* row =
        gray.data() + static_cast<std::size_t>(y) * width;
    raw.insert(raw.end(), row, row + width);
  }
  // zlib stream of stored blocks (<=65535 each).
  std::vector<std::uint8_t> idat;
  idat.push_back(0x78);
  idat.push_back(0x01);
  std::size_t pos = 0;
  while (pos < raw.size()) {
    const std::size_t block =
        std::min<std::size_t>(raw.size() - pos, 65535);
    const bool last = pos + block == raw.size();
    idat.push_back(last ? 1 : 0);
    idat.push_back(static_cast<std::uint8_t>(block));
    idat.push_back(static_cast<std::uint8_t>(block >> 8));
    const std::uint16_t nblock =
        static_cast<std::uint16_t>(~static_cast<std::uint16_t>(block));
    idat.push_back(static_cast<std::uint8_t>(nblock));
    idat.push_back(static_cast<std::uint8_t>(nblock >> 8));
    idat.insert(idat.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos),
                raw.begin() +
                    static_cast<std::ptrdiff_t>(pos + block));
    pos += block;
  }
  std::uint32_t a = 1, b = 0;  // Adler-32
  for (std::uint8_t v : raw) {
    a = (a + v) % 65521;
    b = (b + a) % 65521;
  }
  detail::put_be32(&idat, (b << 16) | a);
  detail::put_chunk(&out, "IDAT", idat);
  detail::put_chunk(&out, "IEND", {});
  return out;
}

// Alpha canvas -> black-on-white grayscale PNG
// file. Returns "" on success, named error else.
inline std::string write_alpha_png(const std::string& path,
                                   int width, int height,
                                   const std::vector<std::uint8_t>& alpha) {
  if (alpha.size() != static_cast<std::size_t>(width) * height ||
      width <= 0 || height <= 0)
    return detail::err("PngCanvasInvalid",
                       "size=" + std::to_string(width) + "x" +
                           std::to_string(height));
  std::vector<std::uint8_t> gray(alpha.size());
  for (std::size_t i = 0; i < alpha.size(); ++i)
    gray[i] = static_cast<std::uint8_t>(255 - alpha[i]);
  const std::vector<std::uint8_t> png =
      encode_gray_png(width, height, gray);
  if (png.empty())
    return detail::err("PngEncodeFailed", path);
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) return detail::err("PngOpenFailed", path);
  out.write(reinterpret_cast<const char*>(png.data()),
            static_cast<std::streamsize>(png.size()));
  if (!out) return detail::err("PngWriteFailed", path);
  return "";
}

}  // namespace wf::editor::cjk104
