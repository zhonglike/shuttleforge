#pragma once

// Shuttleforge editor, 113th cut B group
// (2026-12-27): glyf outlines into the UiContext
// font atlas -- the Windows YaHei / macOS
// PingFang route. Cut 112 merged every non-ASCII
// zh codepoint into the real UiContext atlas, but
// only through the cut-104 CFF pipeline; a
// glyf-only system face (Microsoft YaHei, SimSun,
// PingFang, Hiragino -- the Windows/macOS
// candidates of cut 102) was refused by name and
// zh copy there stayed missing-glyph. This cut
// closes that route:
//
//   1. probe_outline_kind113 reads the selected
//      face's table directory (cut-103 parse) and
//      classifies it glyf / CFF / both / neither.
//      The probe decides the route, never the
//      platform or the file name;
//      expected_outline_hint113 is only an
//      authored expectation for reporting.
//   2. RoutedFont113 opens a system face
//      read-only in place (cut-103 path policy:
//      absolute system paths, personal directories
//      refused, never copied/bundled/redistributed)
//      and routes it: glyf faces rasterise through
//      the cut-103 pipeline (simple + composite
//      glyphs, quadratic Bezier flattening, 4x4
//      supersampled nonzero-winding alpha; point-
//      matching composites and malformed/truncated
//      glyph data are named refusals there), CFF
//      faces through cut 104 unchanged. A face
//      with both tables takes the glyf route and
//      says so; a face with neither is refused by
//      name. rasterize_routed113 returns the same
//      cjk104::GlyphRaster shape on both routes.
//   3. merge_routed_into_font113 feeds either
//      route into the SAME atlas merge core cut
//      112 uses (custom rects, AddGlyph, lookup
//      rebuild, Alpha8/RGBA32 pixel-exact
//      readback), so a glyf face merges exactly
//      like the CFF face did. UiContext now opens
//      through open_system_cjk_font113, so the
//      Windows/macOS candidates merge on those
//      hosts instead of being refused.
//   4. glyph_outline_info113 reports per-glyph
//      simple/composite/empty from the glyf
//      header (bounds-checked), so evidence can
//      prove both outline kinds really merged.
//
// Honest limits: this host has no CJK glyf face
// (fc-list: CJK is Noto Sans CJK TTC, CFF; glyf
// faces are DejaVu/Liberation, no CJK coverage;
// no WenQuanYi). The glyf route is therefore
// verified here as a pipeline on DejaVu outlines
// (simple + composite, merged into a real ImFont
// atlas, drawn through the ImGui text path) and
// the UiContext zh merge is verified on the CFF
// route this host actually takes. CJK pixels
// from a glyf face, and real Windows YaHei /
// macOS PingFang zh rendering, are NOT_VERIFIED
// until run on those hosts -- named, not
// masqueraded. No real window, no click, no GPU
// upload claimed. ImWchar is 16-bit: codepoints
// above U+FFFF are refused by name at merge. No
// hinting, no shaping (cut-103/104 limits carry).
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

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_cjk102.h"
#include "weftforge/editor/editor_cjk103.h"
#include "weftforge/editor/editor_cjk104.h"
#include "weftforge/editor/editor_cjk112.h"

namespace wf::editor::cjk113 {

inline constexpr bool kGlyfRouteIntoUiContextAtlas = true;
inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kWinYaHeiZhVerified = false;
inline constexpr bool kMacPingFangZhVerified = false;
inline constexpr bool kCjkGlyfPixelsVerifiedOnThisHost =
    false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kHintingExecuted = false;
inline constexpr bool kShapingApplied = false;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Cjk113:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Outline-kind probe ---------------------------
enum class OutlineKind113 {
  Unknown,      // face not parsed
  Glyf,         // glyf only: cut-103 route
  Cff,          // CFF only: cut-104 route
  GlyfAndCff,   // both tables: glyf route, named
  Neither,      // no outline table: refused
};

inline const char* outline_kind_name113(OutlineKind113 kind) {
  switch (kind) {
    case OutlineKind113::Glyf: return "glyf";
    case OutlineKind113::Cff: return "cff";
    case OutlineKind113::GlyfAndCff: return "glyf_and_cff";
    case OutlineKind113::Neither: return "neither";
    case OutlineKind113::Unknown: return "unknown";
  }
  return "unknown";
}

// The route a kind takes: "glyf", "cff" or "none".
inline const char* route_name113(OutlineKind113 kind) {
  switch (kind) {
    case OutlineKind113::Glyf:
    case OutlineKind113::GlyfAndCff:
      return "glyf";
    case OutlineKind113::Cff:
      return "cff";
    case OutlineKind113::Neither:
    case OutlineKind113::Unknown:
      return "none";
  }
  return "none";
}

inline OutlineKind113 probe_outline_kind113(
    const cjk103::ParsedFont& meta) {
  if (!meta.ok()) return OutlineKind113::Unknown;
  if (meta.has_glyf && meta.has_cff)
    return OutlineKind113::GlyfAndCff;
  if (meta.has_glyf) return OutlineKind113::Glyf;
  if (meta.has_cff) return OutlineKind113::Cff;
  return OutlineKind113::Neither;
}

// Authored expectation for a cut-102 candidate,
// for reporting only. The probe above decides;
// a face that disagrees with its hint still
// routes by its real tables.
inline OutlineKind113 expected_outline_hint113(
    const cjk102::FontCandidate& candidate) {
  const std::string& family = candidate.family;
  const auto has = [&family](const char* needle) {
    return family.find(needle) != std::string::npos;
  };
  if (has("Noto") && has("CJK")) return OutlineKind113::Cff;
  if (has("YaHei") || has("SimSun") || has("SimHei") ||
      has("DengXian") || has("PingFang") ||
      has("Hiragino") || has("Arial Unicode") ||
      has("WenQuanYi") || has("UMing") || has("DejaVu"))
    return OutlineKind113::Glyf;
  return OutlineKind113::Unknown;
}

// ---- Routed system font ---------------------------
struct RoutedFont113 {
  std::string error;  // "" when a face opened
  OutlineKind113 kind = OutlineKind113::Unknown;
  std::string path;      // system path, read in place
  std::string attempts;  // named per-candidate results
  std::size_t tried = 0;
  // Exactly one side is populated: meta on the
  // glyf route, cff (with its own meta) on the
  // CFF route. Bytes live in memory only.
  cjk103::ParsedFont meta;
  cjk104::CffFont cff;

  bool ok() const {
    if (!error.empty()) return false;
    if (kind == OutlineKind113::Glyf ||
        kind == OutlineKind113::GlyfAndCff)
      return meta.ok();
    if (kind == OutlineKind113::Cff) return cff.ok();
    return false;
  }
  const cjk103::ParsedFont& meta_ref() const {
    return kind == OutlineKind113::Cff ? cff.meta : meta;
  }
  const char* route() const { return route_name113(kind); }
};

// Route already-parsed cut-103 metadata. On the
// CFF route the same in-memory bytes go through
// cut 104 (which re-checks face identity); the
// file is never re-opened or copied.
inline RoutedFont113 route_parsed_font113(
    cjk103::ParsedFont meta, const std::string& path) {
  RoutedFont113 out;
  out.path = path;
  if (!meta.ok()) {
    out.error = meta.error;
    out.meta = std::move(meta);
    return out;
  }
  out.kind = probe_outline_kind113(meta);
  if (out.kind == OutlineKind113::Neither) {
    out.error = detail::err(
        "NoOutlineTableRefused",
        "family=" + meta.family +
            " glyf=false cff=false path=" + path);
    out.meta = std::move(meta);
    return out;
  }
  if (out.kind == OutlineKind113::Cff) {
    out.cff = cjk104::parse_cff_font_bytes(meta.data, path);
    if (!out.cff.ok()) out.error = out.cff.error;
    return out;
  }
  out.meta = std::move(meta);
  return out;
}

// Parse + route bytes already in memory (tests
// craft malformed/truncated variants this way;
// real use goes through the read-only openers).
inline RoutedFont113 parse_routed_font_bytes113(
    std::vector<std::uint8_t> bytes, std::string label) {
  cjk103::ParsedFont meta =
      cjk103::parse_font_bytes(std::move(bytes), label);
  return route_parsed_font113(std::move(meta), label);
}

// Open one system face read-only, in place, and
// route it by its real outline tables.
inline RoutedFont113 open_routed_font_readonly113(
    const std::string& path) {
  cjk103::ParsedFont meta =
      cjk103::open_system_font_readonly(path);
  return route_parsed_font113(std::move(meta), path);
}

// Walk a candidate list in preference order; the
// first CJK candidate that opens on either route
// wins. Absent / malformed / outline-less
// candidates are named in attempts, never
// silently skipped; total failure is one named
// refusal carrying every attempt.
inline RoutedFont113 open_from_candidates113(
    const std::vector<cjk102::FontCandidate>& candidates,
    cjk102::FontPlatform platform) {
  RoutedFont113 out;
  for (const cjk102::FontCandidate& candidate : candidates) {
    if (!candidate.expects_cjk) continue;
    ++out.tried;
    const cjk102::FontProbeResult probe =
        cjk102::probe_font_path_readonly(candidate.path);
    if (!probe.usable()) {
      out.attempts += candidate.path + "=absent;";
      continue;
    }
    RoutedFont113 routed =
        open_routed_font_readonly113(candidate.path);
    if (!routed.ok()) {
      out.attempts +=
          candidate.path + "=" + routed.error + ";";
      continue;
    }
    out.attempts += candidate.path + "=opened_route_" +
                    routed.route() + ";";
    routed.attempts = out.attempts;
    routed.tried = out.tried;
    return routed;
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

// Host-platform walk: Linux Noto CJK (CFF route),
// Windows YaHei/SimSun and macOS PingFang/
// Hiragino (glyf route) -- whichever the probe
// finds, the merge below is the same.
inline RoutedFont113 open_system_cjk_font113(
    cjk102::FontPlatform platform =
        cjk102::current_platform()) {
  return open_from_candidates113(
      cjk102::system_font_candidates(platform), platform);
}

inline std::string describe_routed_font113(
    const RoutedFont113& font) {
  if (!font.ok())
    return "Cjk113Font error=" + font.error +
           " font_copied=false font_bundled=false";
  const cjk103::ParsedFont& meta = font.meta_ref();
  return "Cjk113Font family=" + meta.family +
         " kind=" + outline_kind_name113(font.kind) +
         " route=" + font.route() + " face=" +
         std::to_string(meta.face_index) + "/" +
         std::to_string(meta.face_count) +
         " selection=" + meta.face_selection +
         " cmap_format=" + std::to_string(meta.cmap_format) +
         " units_per_em=" + std::to_string(meta.units_per_em) +
         " num_glyphs=" + std::to_string(meta.num_glyphs) +
         " path=" + font.path +
         " font_copied=false font_bundled=false"
         " real_window=NOT_VERIFIED";
}

// ---- Per-glyph outline info (glyf header) ---------
struct GlyphOutlineInfo113 {
  std::string error;  // "" when read
  std::uint32_t codepoint = 0;
  std::uint32_t glyph_id = 0;
  OutlineKind113 kind = OutlineKind113::Unknown;
  // Glyf numberOfContours: >0 simple, <0 composite,
  // 0 empty (no outline data). -999 when the CFF
  // route does not expose a contour count here.
  int contour_count = 0;
  bool is_simple = false;
  bool is_composite = false;
  bool is_empty = false;
  bool ok() const { return error.empty(); }
};

inline GlyphOutlineInfo113 glyph_outline_info113(
    const RoutedFont113& font, std::uint32_t cp) {
  GlyphOutlineInfo113 out;
  out.codepoint = cp;
  out.kind = font.kind;
  if (!font.ok()) {
    out.error = detail::err("FontNotUsable", font.error);
    return out;
  }
  const cjk103::ParsedFont& meta = font.meta_ref();
  out.glyph_id = meta.glyph_id(cp);
  if (out.glyph_id == 0) {
    out.error = detail::err(
        "CodepointUnmapped",
        cjk102::hex_cp(cp) + ":family=" + meta.family);
    return out;
  }
  if (font.kind == OutlineKind113::Cff) {
    out.contour_count = -999;
    return out;
  }
  const cjk103::detail::TableDir* loca =
      cjk103::detail::find_table(meta.tables, "loca");
  const cjk103::detail::TableDir* glyf =
      cjk103::detail::find_table(meta.tables, "glyf");
  const cjk103::detail::TableDir* head =
      cjk103::detail::find_table(meta.tables, "head");
  if (loca == nullptr || glyf == nullptr ||
      head == nullptr || head->length < 54) {
    out.error = detail::err("NoGlyfTables",
                            "loca/glyf/head_required");
    return out;
  }
  cjk103::detail::Reader r{&meta.data};
  const std::int16_t loca_format =
      r.i16(head->offset + 50);
  const auto loca_at =
      [&r, loca, loca_format](std::uint32_t glyph,
                              std::uint32_t* value) {
        if (loca_format == 0) {
          if (2ull * glyph + 2 > loca->length) return false;
          *value = 2u * r.u16(loca->offset + 2ull * glyph);
          return true;
        }
        if (loca_format == 1) {
          if (4ull * glyph + 4 > loca->length) return false;
          *value = r.u32(loca->offset + 4ull * glyph);
          return true;
        }
        return false;
      };
  std::uint32_t begin = 0;
  std::uint32_t end = 0;
  if (!loca_at(out.glyph_id, &begin) ||
      !loca_at(out.glyph_id + 1, &end) || end < begin ||
      end > glyf->length) {
    out.error = detail::err(
        "LocaOutOfBounds",
        "glyph=" + std::to_string(out.glyph_id));
    return out;
  }
  if (end == begin) {
    out.is_empty = true;
    out.contour_count = 0;
    return out;
  }
  if (end - begin < 10) {
    out.error = detail::err(
        "GlyphTruncated",
        "glyph=" + std::to_string(out.glyph_id) +
            ":bytes=" + std::to_string(end - begin));
    return out;
  }
  out.contour_count =
      r.i16(glyf->offset + static_cast<std::size_t>(begin));
  out.is_simple = out.contour_count > 0;
  out.is_composite = out.contour_count < 0;
  out.is_empty = out.contour_count == 0;
  return out;
}

// ---- Rasterise on either route --------------------
// Same GlyphRaster shape as cut 104. Unmapped
// codepoints, malformed/truncated glyph data and
// unsupported composites are named refusals from
// the route that owns the face, never an empty
// bitmap passed off as success.
inline cjk104::GlyphRaster rasterize_routed113(
    const RoutedFont113& font, std::uint32_t cp,
    float px_size) {
  cjk104::GlyphRaster out;
  out.codepoint = cp;
  if (!font.ok()) {
    out.error = detail::err("FontNotUsable", font.error);
    return out;
  }
  if (cp == 0 || cp > 0x10FFFF ||
      (cp >= 0xD800 && cp <= 0xDFFF)) {
    out.error = detail::err("InvalidCodepoint",
                            cjk102::hex_cp(cp));
    return out;
  }
  if (font.kind == OutlineKind113::Cff)
    return cjk104::rasterize_codepoint(font.cff, cp,
                                       px_size);
  const cjk103::GlyphBitmap bmp =
      cjk103::rasterize_glyph(font.meta, cp, px_size);
  out.glyph_id = bmp.glyph_id;
  if (!bmp.ok()) {
    out.error = bmp.error;
    return out;
  }
  const int advance = font.meta.advance_units(bmp.glyph_id);
  if (advance < 0) {
    out.error = detail::err(
        "AdvanceMissing",
        cjk102::hex_cp(cp) + ":glyph=" +
            std::to_string(bmp.glyph_id));
    return out;
  }
  out.advance_units = advance;
  out.width = bmp.width;
  out.height = bmp.height;
  out.bearing_x = bmp.bitmap_left;
  out.bearing_y = bmp.bitmap_top;
  out.advance_px = static_cast<float>(bmp.advance_px);
  out.alpha = bmp.alpha;
  out.nonzero_pixels = bmp.ink_pixels;
  out.alpha_sum = bmp.alpha_sum;
  for (std::uint8_t a : out.alpha)
    if (a == 255) ++out.full_pixels;
  return out;
}

// ---- Merge into a real ImFont (112 core) ----------
// Identical merge path to cut 112; only the
// raster source differs by route. All cut-112
// named refusals carry (duplicate / ASCII /
// above-BMP / empty / already-built / null /
// unmapped), validated before atlas mutation.
inline cjk112::MergeReport112 merge_routed_into_font113(
    ImFontAtlas* atlas, ImFont* font,
    const RoutedFont113& routed,
    const std::vector<std::uint32_t>& codepoints,
    float px_size) {
  return cjk112::detail::merge_into_font_core112(
      atlas, font, codepoints, px_size,
      routed.ok() ? std::string()
                  : (routed.error.empty()
                         ? std::string("routed_font_not_open")
                         : routed.error),
      [&routed](std::uint32_t cp, float px) {
        return rasterize_routed113(routed, cp, px);
      });
}

inline std::string describe_merge113(
    const cjk112::MergeReport112& report,
    const RoutedFont113& font) {
  if (!report.ok())
    return "Cjk113Merge error=" + report.error +
           " route=" + font.route() +
           " real_window=NOT_VERIFIED"
           " gpu_upload=NOT_VERIFIED font_copied=false";
  std::uint64_t ink = 0;
  for (const cjk112::MergeEntry112& e : report.entries)
    ink += e.nonzero_pixels;
  return "Cjk113Merge route=" + std::string(font.route()) +
         " kind=" + outline_kind_name113(font.kind) +
         " glyphs=" + std::to_string(report.entries.size()) +
         "/" + std::to_string(report.requested) +
         " atlas=" + std::to_string(report.tex_width) + "x" +
         std::to_string(report.tex_height) + " px=" +
         std::to_string(static_cast<int>(report.pixel_size)) +
         " baseline_px=" +
         std::to_string(static_cast<int>(report.baseline_px)) +
         " ink=" + std::to_string(ink) + " hash=" +
         std::to_string(report.atlas_hash) +
         " font=" + font.path + " imgui=" IMGUI_VERSION
         " merge_path=cjk112_atlas_core"
         " real_window=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED font_copied=false"
         " font_bundled=false a3_online_authorized=false";
}

}  // namespace wf::editor::cjk113
