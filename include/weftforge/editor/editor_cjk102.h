#pragma once

// Shuttleforge editor, 102nd cut B group
// (2026-12-27): CJK glyphs into the atlas, data
// layer. Background: the 65 editor panels render
// headless with ProggyClean 13px AA (cut 52), but
// no CJK glyphs are vendored -- editor_text69.h
// names that gap (Basic Latin covered, CJK
// Unified Ideographs missing) and
// editor_cjk_font53.h sketched the no-distribution
// answer (probe a system font read-only, never
// copy / bundle / redistribute it). This header
// builds the two data-layer pieces that come
// before any rasterisation:
//
//   1. System-font probe. A candidate table per
//      platform (Linux Noto Sans CJK / DejaVu,
//      Windows Microsoft YaHei / SimSun, macOS
//      PingFang / Hiragino) is probed read-only
//      for existence / regular-file / size /
//      permission-bit readability only. The font
//      file is never opened, copied, bundled or
//      redistributed, and no path points into a
//      personal directory. DejaVu is listed as a
//      Latin fallback and explicitly marked
//      expects_cjk=false, so a host with only
//      DejaVu gets a named refusal instead of a
//      false Chinese-support claim. Presence of
//      a font file is NOT glyph coverage: the
//      probe reads no cmap, so coverage below is
//      authored data the caller supplies.
//
//   2. Atlas packing. A requested codepoint set
//      (a built-in common-hanzi + kana + sampled
//      hangul subset, or caller ranges / text)
//      is shelf-packed into atlas pages under
//      validated page / margin / padding / font
//      size parameters. Packing is deterministic
//      and input-order independent (requests are
//      deduplicated and sorted before packing;
//      placements and the missing list come out
//      sorted by codepoint). Every requested
//      codepoint is accounted for exactly once:
//      placed, or named in the missing list with
//      a reason (no authored glyph coverage,
//      glyph larger than a page, page budget
//      exhausted) -- missing glyphs are never
//      silently dropped. Coverage statistics
//      report requested / covered / missing in
//      total and per script. Serialisation is
//      deterministic, checksummed, and strict on
//      the way back in: deserialise re-packs from
//      the serialised inputs and refuses any
//      placement that does not reproduce, so a
//      tampered atlas is rejected even with a
//      recomputed checksum.
//
// Caliber, in plain fields: real_window=false,
// real_gpu=false, glyph_rasterized=false,
// font_bundled / font_copied / font_redistributed
// =false. Packing rectangles is not rasterising
// glyphs: no font file is opened, no glyph pixel
// is produced, nothing is uploaded to a GPU
// texture and no ImGui atlas is touched.
// rasterize_atlas() is refused by name. Atlas
// pixel rasterisation and real-window CJK text
// rendering are NOT_VERIFIED. Header-only, no
// ImGui or platform headers.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace wf::editor::cjk102 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr bool kGlyphRasterized = false;
inline constexpr bool kAtlasPixelsRasterized = false;
inline constexpr bool kFontBundled = false;
inline constexpr bool kFontCopied = false;
inline constexpr bool kFontRedistributed = false;

inline constexpr std::uint32_t kMaxCodepoint = 0x10FFFFu;
inline constexpr std::uint32_t kSurrogateFirst = 0xD800u;
inline constexpr std::uint32_t kSurrogateLast = 0xDFFFu;
inline constexpr std::size_t kMaxRequests = 65536;
inline constexpr std::size_t kMaxCoverageRanges = 1024;
inline constexpr int kMinPageSize = 64;
inline constexpr int kMaxPageSize = 4096;
inline constexpr int kMaxMargin = 64;
inline constexpr int kMaxPadding = 16;
inline constexpr float kMinFontSizePx = 6.0f;
inline constexpr float kMaxFontSizePx = 128.0f;
inline constexpr int kMaxPagesCap = 64;
inline constexpr int kMaxGlyphSize = 4096;

inline bool valid_codepoint(std::uint32_t cp) {
  return cp >= 1 && cp <= kMaxCodepoint &&
         !(cp >= kSurrogateFirst && cp <= kSurrogateLast);
}

inline std::string hex_cp(std::uint32_t cp) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "U+%04X", cp);
  return buf;
}

// Script bucket for coverage statistics. Fixed set,
// fixed report order; anything else is "other".
inline const char* script_name(std::uint32_t cp) {
  if (cp >= 0x20 && cp <= 0x7E) return "basic_latin";
  if (cp >= 0x3000 && cp <= 0x303F) return "cjk_punctuation";
  if (cp >= 0x3040 && cp <= 0x309F) return "hiragana";
  if (cp >= 0x30A0 && cp <= 0x30FF) return "katakana";
  if ((cp >= 0x3400 && cp <= 0x4DBF) ||
      (cp >= 0x4E00 && cp <= 0x9FFF) ||
      (cp >= 0x20000 && cp <= 0x2FA1F))
    return "cjk_unified";
  if (cp >= 0xAC00 && cp <= 0xD7AF) return "hangul";
  if (cp >= 0xFF00 && cp <= 0xFFEF) return "fullwidth";
  return "other";
}

// Full-width scripts take a 1em cell by default;
// everything else a 0.6em cell. Authored default
// metrics only -- no font is measured.
inline bool is_wide_codepoint(std::uint32_t cp) {
  const std::string script = script_name(cp);
  return script != "basic_latin" && script != "other";
}

// ---- 1. System-font probe (read-only) --------------

enum class FontPlatform { Linux, Windows, MacOS, Unknown };
inline const char* font_platform_name(FontPlatform platform) {
  switch (platform) {
    case FontPlatform::Linux: return "linux";
    case FontPlatform::Windows: return "windows";
    case FontPlatform::MacOS: return "macos";
    case FontPlatform::Unknown: return "unknown";
  }
  return "unknown";
}

// Compile-time host guess; no platform headers.
inline FontPlatform current_platform() {
#if defined(_WIN32)
  return FontPlatform::Windows;
#elif defined(__APPLE__)
  return FontPlatform::MacOS;
#elif defined(__linux__)
  return FontPlatform::Linux;
#else
  return FontPlatform::Unknown;
#endif
}

struct FontCandidate {
  std::string path;    // absolute system path, read-only
  std::string family;  // expected family, for reporting
  FontPlatform platform = FontPlatform::Linux;
  // Authored expectation about the family's script
  // coverage, NOT a probe result: the probe never
  // reads a cmap. DejaVu is a Latin fallback only.
  bool expects_cjk = true;
};

// Well-known system locations in preference order.
// No personal directories, ever. Presence is
// decided by the probe, never assumed from the
// path being well-known.
inline std::vector<FontCandidate> system_font_candidates(
    FontPlatform platform) {
  switch (platform) {
    case FontPlatform::Linux:
      return {
          {"/usr/share/fonts/opentype/noto/"
           "NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform, true},
          {"/usr/share/fonts/truetype/noto/"
           "NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform, true},
          {"/usr/share/fonts/noto-cjk/"
           "NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform, true},
          {"/usr/share/fonts/opentype/noto/"
           "NotoSerifCJK-Regular.ttc",
           "Noto Serif CJK", platform, true},
          {"/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
           "WenQuanYi Micro Hei", platform, true},
          {"/usr/share/fonts/truetype/arphic/uming.ttc",
           "AR PL UMing", platform, true},
          {"/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
           "DejaVu Sans", platform, false},
          {"/usr/share/fonts/truetype/dejavu/"
           "DejaVuSansMono.ttf",
           "DejaVu Sans Mono", platform, false},
      };
    case FontPlatform::Windows:
      return {
          {"C:\\Windows\\Fonts\\msyh.ttc", "Microsoft YaHei",
           platform, true},
          {"C:\\Windows\\Fonts\\msyhbd.ttc",
           "Microsoft YaHei Bold", platform, true},
          {"C:\\Windows\\Fonts\\simsun.ttc", "SimSun",
           platform, true},
          {"C:\\Windows\\Fonts\\simhei.ttf", "SimHei",
           platform, true},
          {"C:\\Windows\\Fonts\\Deng.ttf", "DengXian",
           platform, true},
      };
    case FontPlatform::MacOS:
      return {
          {"/System/Library/Fonts/PingFang.ttc", "PingFang SC",
           platform, true},
          {"/System/Library/Fonts/Hiragino Sans GB.ttc",
           "Hiragino Sans GB", platform, true},
          {"/Library/Fonts/Arial Unicode.ttf", "Arial Unicode",
           platform, true},
      };
    case FontPlatform::Unknown:
      return {};
  }
  return {};
}

// Observed facts only. readable is the permission-
// bit observation (any read bit set); the file is
// never opened, so this is not a glyph probe.
struct FontProbeResult {
  std::string path;
  bool exists = false;
  bool is_regular_file = false;
  bool readable = false;
  std::uint64_t size_bytes = 0;
  bool usable() const {
    return exists && is_regular_file && readable &&
           size_bytes > 0;
  }
};
using FontProbeFn =
    std::function<FontProbeResult(const std::string&)>;

// Real probe: stat only. Opens nothing, copies
// nothing, reads no font bytes.
inline FontProbeResult probe_font_path_readonly(
    const std::string& path) {
  FontProbeResult result;
  result.path = path;
  std::error_code ec;
  const std::filesystem::path p(path);
  result.exists = std::filesystem::exists(p, ec);
  if (!result.exists) return result;
  result.is_regular_file =
      std::filesystem::is_regular_file(p, ec);
  if (!result.is_regular_file) return result;
  result.size_bytes = std::filesystem::file_size(p, ec);
  const std::filesystem::perms perms =
      std::filesystem::status(p, ec).permissions();
  const std::filesystem::perms read_bits =
      std::filesystem::perms::owner_read |
      std::filesystem::perms::group_read |
      std::filesystem::perms::others_read;
  result.readable = (perms & read_bits) !=
                    std::filesystem::perms::none;
  return result;
}

struct FontSelection {
  std::string error;  // "" when a CJK candidate was picked
  FontCandidate selected;
  FontProbeResult probe;
  std::size_t tried = 0;
  std::size_t usable_cjk = 0;
  std::size_t usable_non_cjk = 0;
  // Plain caliber: used in place or not at all.
  bool bundled = false;
  bool copied = false;
  bool redistributed = false;
  bool glyph_coverage_probed = false;
  bool ok() const { return error.empty(); }
};

// First usable CJK-expecting candidate wins. A
// usable Latin-only font (DejaVu) never satisfies
// a CJK request: that case and the nothing-found
// case are distinct named refusals.
inline FontSelection select_system_cjk_font(
    FontPlatform platform,
    const FontProbeFn& probe = probe_font_path_readonly) {
  FontSelection out;
  const std::vector<FontCandidate> candidates =
      system_font_candidates(platform);
  bool picked = false;
  for (const FontCandidate& candidate : candidates) {
    ++out.tried;
    const FontProbeResult result = probe(candidate.path);
    if (!result.usable()) continue;
    if (!candidate.expects_cjk) {
      ++out.usable_non_cjk;
      continue;
    }
    ++out.usable_cjk;
    if (!picked) {
      picked = true;
      out.selected = candidate;
      out.probe = result;
    }
  }
  if (picked) return out;
  if (out.usable_non_cjk > 0) {
    out.error =
        "Cjk102OnlyNonCjkFont:platform=" +
        std::string(font_platform_name(platform)) +
        ":tried=" + std::to_string(out.tried) +
        ":usable_non_cjk=" +
        std::to_string(out.usable_non_cjk) +
        ":latin_fallback_does_not_cover_cjk"
        ":bundled=false:redistributed=false";
    return out;
  }
  out.error = "Cjk102FontMissing:platform=" +
              std::string(font_platform_name(platform)) +
              ":tried=" + std::to_string(out.tried) +
              ":no_system_cjk_font_found"
              ":bundled=false:redistributed=false";
  return out;
}

inline std::string describe_selection(
    const FontSelection& selection) {
  if (!selection.ok())
    return "Cjk102FontSelection error=" + selection.error +
           " glyph_coverage_probed=false"
           " glyph_rasterized=false"
           " real_window=NOT_VERIFIED";
  return "Cjk102FontSelection family=" +
         selection.selected.family +
         " path=" + selection.selected.path +
         " size_bytes=" +
         std::to_string(selection.probe.size_bytes) +
         " tried=" + std::to_string(selection.tried) +
         " bundled=false copied=false redistributed=false"
         " glyph_coverage_probed=false"
         " glyph_rasterized=false"
         " real_window=NOT_VERIFIED";
}

// ---- Requested codepoint sets ----------------------

struct CodepointRange {
  std::uint32_t first = 0;
  std::uint32_t last = 0;  // inclusive
  bool contains(std::uint32_t cp) const {
    return cp >= first && cp <= last;
  }
  bool operator==(const CodepointRange& o) const {
    return first == o.first && last == o.last;
  }
};

// Strict UTF-8 decode; invalid sequences are a
// named refusal with byte offset, never replaced.
inline std::string decode_utf8_strict(
    const std::string& text,
    std::vector<std::uint32_t>* out) {
  std::vector<std::uint32_t> result;
  std::size_t i = 0;
  const auto bad = [](std::size_t at) {
    return "Cjk102Utf8Invalid:offset=" + std::to_string(at);
  };
  while (i < text.size()) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (c < 0x80) {
      result.push_back(c);
      ++i;
      continue;
    }
    int extra = 0;
    std::uint32_t cp = 0;
    std::uint32_t min_cp = 0;
    if ((c & 0xE0) == 0xC0) {
      extra = 1; cp = c & 0x1F; min_cp = 0x80;
    } else if ((c & 0xF0) == 0xE0) {
      extra = 2; cp = c & 0x0F; min_cp = 0x800;
    } else if ((c & 0xF8) == 0xF0) {
      extra = 3; cp = c & 0x07; min_cp = 0x10000;
    } else {
      return bad(i);
    }
    if (i + static_cast<std::size_t>(extra) >= text.size())
      return bad(i);
    for (int k = 1; k <= extra; ++k) {
      const auto cc =
          static_cast<unsigned char>(text[i + k]);
      if ((cc & 0xC0) != 0x80) return bad(i + k);
      cp = (cp << 6) | (cc & 0x3F);
    }
    if (cp < min_cp || !valid_codepoint(cp)) return bad(i);
    result.push_back(cp);
    i += static_cast<std::size_t>(extra) + 1;
  }
  *out = result;
  return "";
}

// Common-hanzi subset: high-frequency characters
// plus editor-UI vocabulary. Authored subset, not
// a claim of full CJK coverage.
inline std::vector<std::uint32_t> common_hanzi_codepoints() {
  static const std::u8string kHanzi =
      u8"的一是了不在有个人这上中大为来我到出要以时和地们可下得过天去能对小多然于心学么之都好看起发当没成只如事把还用第样道想作种开美总从无情己面最女但现前些所同日手又行意动方期它头经长儿回位分爱老因很给名法间斯知世什两次使身者被高已亲其进此话常与活正感"
      u8"文件编辑视图窗口场景对象属性保存打开新建删除复制粘贴撤销重做设置帮助项目资源控制台检查器层级变换位置旋转缩放材质纹理模型动画物理音频渲染相机光源字体图集字形覆盖缺失";
  std::vector<std::uint32_t> out;
  const std::string bytes(
      reinterpret_cast<const char*>(kHanzi.data()),
      kHanzi.size());
  decode_utf8_strict(bytes, &out);  // authored, valid
  std::sort(out.begin(), out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

// Default requested set: common hanzi, full
// hiragana / katakana, CJK punctuation, fullwidth
// forms, and a deterministic hangul sample (every
// 97th syllable plus both ends) -- sampling, not
// the full 11172-syllable block. Sorted, unique.
inline std::vector<std::uint32_t> default_requested_codepoints() {
  std::vector<std::uint32_t> out = common_hanzi_codepoints();
  const auto add_range = [&out](std::uint32_t first,
                                std::uint32_t last,
                                std::uint32_t step) {
    for (std::uint32_t cp = first; cp <= last; cp += step)
      out.push_back(cp);
    if ((last - first) % step != 0) out.push_back(last);
  };
  add_range(0x3000, 0x303F, 1);   // CJK punctuation
  add_range(0x3041, 0x3096, 1);   // hiragana
  add_range(0x30A1, 0x30FA, 1);   // katakana
  add_range(0xAC00, 0xD7A3, 97);  // hangul sample
  add_range(0xFF01, 0xFF5E, 1);   // fullwidth forms
  std::sort(out.begin(), out.end());
  out.erase(std::unique(out.begin(), out.end()), out.end());
  return out;
}

// Authored expectation for a full CJK system font
// (aligned with editor_cjk_font53.h required
// ranges). NOT probed from any font file: passing
// this to the packer is a claim the caller makes,
// and the plan records it as such.
inline std::vector<CodepointRange>
authored_expected_cjk_coverage() {
  return {{0x0020, 0x00FF}, {0x3000, 0x303F},
          {0x3040, 0x30FF}, {0x3400, 0x4DBF},
          {0x4E00, 0x9FFF}, {0xAC00, 0xD7AF},
          {0xFF00, 0xFFEF}};
}

// What the embedded ProggyClean default covers:
// Basic Latin only. Packing the default CJK set
// against this names every CJK glyph missing --
// the current editor gap, in data.
inline std::vector<CodepointRange> basic_latin_coverage() {
  return {{0x0020, 0x007E}};
}

// Expand caller ranges into a codepoint list under
// a hard cap; exceeding it is a named refusal,
// never a silent truncation.
inline std::string expand_ranges(
    const std::vector<CodepointRange>& ranges,
    std::size_t cap, std::vector<std::uint32_t>* out) {
  std::uint64_t total = 0;
  for (const CodepointRange& range : ranges) {
    if (range.first <= range.last &&
        range.first <= kSurrogateLast &&
        range.last >= kSurrogateFirst)
      return "Cjk102RangeIncludesSurrogates:first=" +
             hex_cp(range.first) +
             ":last=" + hex_cp(range.last);
    if (!valid_codepoint(range.first) ||
        !valid_codepoint(range.last) ||
        range.first > range.last)
      return "Cjk102RangeInvalid:first=" +
             hex_cp(range.first) +
             ":last=" + hex_cp(range.last);
    total += static_cast<std::uint64_t>(range.last) -
             range.first + 1;
    if (total > cap)
      return "Cjk102RangeExpansionTooLarge:total>" +
             std::to_string(cap) +
             ":cap=" + std::to_string(cap);
  }
  std::vector<std::uint32_t> result;
  result.reserve(static_cast<std::size_t>(total));
  for (const CodepointRange& range : ranges)
    for (std::uint32_t cp = range.first; cp <= range.last;
         ++cp)
      result.push_back(cp);
  *out = result;
  return "";
}

// ---- 2. Atlas shelf packing (data only) ------------

struct AtlasParams {
  int page_width = 1024;
  int page_height = 1024;
  int margin = 2;    // empty border on every page
  int padding = 1;   // gap between glyph boxes
  // 13 logical px at 2x raster (cut 52/53 caliber).
  float font_size_px = 26.0f;
  int max_pages = 16;
  bool operator==(const AtlasParams& o) const {
    return page_width == o.page_width &&
           page_height == o.page_height &&
           margin == o.margin && padding == o.padding &&
           font_size_px == o.font_size_px &&
           max_pages == o.max_pages;
  }
};

inline bool is_power_of_two(int value) {
  return value > 0 && (value & (value - 1)) == 0;
}

// Every parameter refusal is named with the field,
// the value and the accepted range.
inline std::string validate_params(const AtlasParams& params) {
  const auto page_error = [](const char* name, int value) {
    return std::string("Cjk102PageSizeInvalid:") + name +
           "=" + std::to_string(value) + ":range=" +
           std::to_string(kMinPageSize) + ".." +
           std::to_string(kMaxPageSize) +
           ":power_of_two=true";
  };
  if (params.page_width < kMinPageSize ||
      params.page_width > kMaxPageSize ||
      !is_power_of_two(params.page_width))
    return page_error("page_width", params.page_width);
  if (params.page_height < kMinPageSize ||
      params.page_height > kMaxPageSize ||
      !is_power_of_two(params.page_height))
    return page_error("page_height", params.page_height);
  if (params.margin < 0 || params.margin > kMaxMargin)
    return "Cjk102MarginInvalid:margin=" +
           std::to_string(params.margin) + ":range=0.." +
           std::to_string(kMaxMargin);
  if (2 * params.margin >= params.page_width ||
      2 * params.margin >= params.page_height)
    return "Cjk102MarginConsumesPage:margin=" +
           std::to_string(params.margin) + ":page=" +
           std::to_string(params.page_width) + "x" +
           std::to_string(params.page_height);
  if (params.padding < 0 || params.padding > kMaxPadding)
    return "Cjk102PaddingInvalid:padding=" +
           std::to_string(params.padding) + ":range=0.." +
           std::to_string(kMaxPadding);
  if (!std::isfinite(params.font_size_px) ||
      params.font_size_px < kMinFontSizePx ||
      params.font_size_px > kMaxFontSizePx)
    return "Cjk102FontSizeInvalid:font_size_px=" +
           std::to_string(params.font_size_px) + ":range=" +
           std::to_string(kMinFontSizePx) + ".." +
           std::to_string(kMaxFontSizePx);
  if (params.max_pages < 1 || params.max_pages > kMaxPagesCap)
    return "Cjk102MaxPagesInvalid:max_pages=" +
           std::to_string(params.max_pages) + ":range=1.." +
           std::to_string(kMaxPagesCap);
  return "";
}

struct GlyphRequest {
  std::uint32_t codepoint = 0;
  // 0x0 means "derive from font_size_px"; exactly
  // one of width/height zero is refused by name.
  int width = 0;
  int height = 0;
  bool operator==(const GlyphRequest& o) const {
    return codepoint == o.codepoint && width == o.width &&
           height == o.height;
  }
};

inline GlyphRequest derived_metrics(std::uint32_t cp,
                                    float font_size_px) {
  GlyphRequest request;
  request.codepoint = cp;
  const float advance =
      is_wide_codepoint(cp) ? 1.0f : 0.6f;
  request.width = std::max(
      1, static_cast<int>(std::ceil(font_size_px * advance)));
  request.height =
      std::max(1, static_cast<int>(std::ceil(font_size_px)));
  return request;
}

inline std::vector<GlyphRequest> requests_for_codepoints(
    const std::vector<std::uint32_t>& codepoints) {
  std::vector<GlyphRequest> out;
  out.reserve(codepoints.size());
  for (std::uint32_t cp : codepoints) {
    GlyphRequest request;
    request.codepoint = cp;
    out.push_back(request);
  }
  return out;
}

enum class MissingReason {
  NoGlyphCoverage,
  GlyphTooLargeForPage,
  PageBudgetExhausted,
};
inline const char* missing_reason_name(MissingReason reason) {
  switch (reason) {
    case MissingReason::NoGlyphCoverage:
      return "no_glyph_coverage";
    case MissingReason::GlyphTooLargeForPage:
      return "glyph_too_large_for_page";
    case MissingReason::PageBudgetExhausted:
      return "page_budget_exhausted";
  }
  return "unknown";
}
inline bool missing_reason_from(const std::string& name,
                                MissingReason* out) {
  if (name == "no_glyph_coverage")
    *out = MissingReason::NoGlyphCoverage;
  else if (name == "glyph_too_large_for_page")
    *out = MissingReason::GlyphTooLargeForPage;
  else if (name == "page_budget_exhausted")
    *out = MissingReason::PageBudgetExhausted;
  else
    return false;
  return true;
}

struct Placement {
  std::uint32_t codepoint = 0;
  int page = 0;
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;
  bool operator==(const Placement& o) const {
    return codepoint == o.codepoint && page == o.page &&
           x == o.x && y == o.y && width == o.width &&
           height == o.height;
  }
};

struct MissingGlyph {
  std::uint32_t codepoint = 0;
  MissingReason reason = MissingReason::NoGlyphCoverage;
  std::string name() const {
    return "Cjk102MissingGlyph:" + hex_cp(codepoint) +
           ":script=" + script_name(codepoint) +
           ":reason=" + missing_reason_name(reason);
  }
  bool operator==(const MissingGlyph& o) const {
    return codepoint == o.codepoint && reason == o.reason;
  }
};

struct AtlasPlan {
  std::string error;  // "" when packing ran
  AtlasParams params;
  // Normalised inputs: requests deduplicated with
  // explicit metrics, sorted by codepoint; coverage
  // ranges merged and sorted. Serialised so a plan
  // can be re-derived and tampering detected.
  std::vector<GlyphRequest> requests;
  std::vector<CodepointRange> coverage_ranges;
  std::vector<Placement> placements;   // sorted by cp
  std::vector<MissingGlyph> missing;   // sorted by cp
  std::size_t requested_total = 0;     // incl. duplicates
  std::size_t duplicates_removed = 0;
  int page_count = 0;
  // Plain caliber: rectangles only, no pixels.
  bool glyph_rasterized = false;
  bool real_window = false;
  bool real_gpu = false;
  bool ok() const { return error.empty(); }
  std::size_t requested_unique() const {
    return requests.size();
  }
  std::size_t covered() const { return placements.size(); }
  double coverage_percent() const {
    if (requests.empty()) return 100.0;
    return 100.0 * static_cast<double>(placements.size()) /
           static_cast<double>(requests.size());
  }
  // Placed glyph area over total page area.
  double occupancy_percent() const {
    if (page_count <= 0) return 0.0;
    std::uint64_t used = 0;
    for (const Placement& p : placements)
      used += static_cast<std::uint64_t>(p.width) *
              static_cast<std::uint64_t>(p.height);
    const double total =
        static_cast<double>(page_count) * params.page_width *
        params.page_height;
    return 100.0 * static_cast<double>(used) / total;
  }
  const Placement* find_placement(std::uint32_t cp) const {
    for (const Placement& p : placements)
      if (p.codepoint == cp) return &p;
    return nullptr;
  }
  bool operator==(const AtlasPlan& o) const {
    return error == o.error && params == o.params &&
           requests == o.requests &&
           coverage_ranges == o.coverage_ranges &&
           placements == o.placements &&
           missing == o.missing &&
           requested_total == o.requested_total &&
           duplicates_removed == o.duplicates_removed &&
           page_count == o.page_count &&
           glyph_rasterized == o.glyph_rasterized &&
           real_window == o.real_window &&
           real_gpu == o.real_gpu;
  }
};

namespace detail {
// Sort + merge overlapping/adjacent ranges; input
// order never matters. Returns "" or a named error.
inline std::string normalise_coverage(
    const std::vector<CodepointRange>& input,
    std::vector<CodepointRange>* out) {
  if (input.size() > kMaxCoverageRanges)
    return "Cjk102CoverageRangeCountInvalid:count=" +
           std::to_string(input.size()) + ":max=" +
           std::to_string(kMaxCoverageRanges);
  for (const CodepointRange& range : input) {
    if (range.first <= range.last &&
        range.first <= kSurrogateLast &&
        range.last >= kSurrogateFirst)
      return "Cjk102CoverageIncludesSurrogates:first=" +
             hex_cp(range.first) +
             ":last=" + hex_cp(range.last);
    if (!valid_codepoint(range.first) ||
        !valid_codepoint(range.last) ||
        range.first > range.last)
      return "Cjk102CoverageRangeInvalid:first=" +
             hex_cp(range.first) +
             ":last=" + hex_cp(range.last);
  }
  std::vector<CodepointRange> sorted = input;
  std::sort(sorted.begin(), sorted.end(),
            [](const CodepointRange& a,
               const CodepointRange& b) {
              return a.first != b.first ? a.first < b.first
                                        : a.last < b.last;
            });
  std::vector<CodepointRange> merged;
  for (const CodepointRange& range : sorted) {
    if (!merged.empty() &&
        static_cast<std::uint64_t>(range.first) <=
            static_cast<std::uint64_t>(merged.back().last) + 1) {
      merged.back().last =
          std::max(merged.back().last, range.last);
    } else {
      merged.push_back(range);
    }
  }
  *out = merged;
  return "";
}

inline bool covered_by(
    std::uint32_t cp,
    const std::vector<CodepointRange>& merged) {
  for (const CodepointRange& range : merged) {
    if (cp < range.first) return false;
    if (range.contains(cp)) return true;
  }
  return false;
}
}  // namespace detail

// Shelf-pack the requested glyphs. Deterministic:
// requests are normalised (metrics derived,
// deduplicated, sorted by codepoint) and packed
// tallest-first with codepoint tie-breaks, so any
// input permutation of the same multiset yields a
// byte-identical plan. Coverage ranges are the
// caller's authored claim; an empty list means
// nothing is covered and every glyph is named
// missing -- presence of a font file alone never
// packs a glyph.
inline AtlasPlan pack_atlas(
    const std::vector<GlyphRequest>& input,
    const AtlasParams& params,
    const std::vector<CodepointRange>& coverage) {
  AtlasPlan plan;
  plan.params = params;
  plan.requested_total = input.size();
  plan.error = validate_params(params);
  if (!plan.error.empty()) return plan;
  if (input.size() > kMaxRequests) {
    plan.error = "Cjk102RequestCountInvalid:count=" +
                 std::to_string(input.size()) + ":max=" +
                 std::to_string(kMaxRequests);
    return plan;
  }
  plan.error =
      detail::normalise_coverage(coverage,
                                 &plan.coverage_ranges);
  if (!plan.error.empty()) return plan;

  // Normalise requests: validate, derive metrics,
  // sort by codepoint, deduplicate. The same
  // codepoint with conflicting explicit metrics is
  // a named refusal, not a coin flip.
  std::vector<GlyphRequest> normalised;
  normalised.reserve(input.size());
  for (const GlyphRequest& request : input) {
    if (!valid_codepoint(request.codepoint)) {
      plan.error = "Cjk102CodepointInvalid:" +
                   hex_cp(request.codepoint);
      return plan;
    }
    if ((request.width == 0) != (request.height == 0)) {
      plan.error = "Cjk102GlyphMetricsPartial:" +
                   hex_cp(request.codepoint) + ":width=" +
                   std::to_string(request.width) +
                   ":height=" + std::to_string(request.height);
      return plan;
    }
    if (request.width < 0 || request.height < 0 ||
        request.width > kMaxGlyphSize ||
        request.height > kMaxGlyphSize) {
      plan.error = "Cjk102GlyphSizeInvalid:" +
                   hex_cp(request.codepoint) + ":width=" +
                   std::to_string(request.width) +
                   ":height=" + std::to_string(request.height) +
                   ":max=" + std::to_string(kMaxGlyphSize);
      return plan;
    }
    normalised.push_back(
        request.width == 0
            ? derived_metrics(request.codepoint,
                              params.font_size_px)
            : request);
  }
  std::sort(normalised.begin(), normalised.end(),
            [](const GlyphRequest& a, const GlyphRequest& b) {
              if (a.codepoint != b.codepoint)
                return a.codepoint < b.codepoint;
              if (a.width != b.width) return a.width < b.width;
              return a.height < b.height;
            });
  for (const GlyphRequest& request : normalised) {
    if (!plan.requests.empty() &&
        plan.requests.back().codepoint == request.codepoint) {
      if (!(plan.requests.back() == request)) {
        plan.error =
            "Cjk102GlyphMetricsConflict:" +
            hex_cp(request.codepoint) + ":first=" +
            std::to_string(plan.requests.back().width) + "x" +
            std::to_string(plan.requests.back().height) +
            ":second=" + std::to_string(request.width) + "x" +
            std::to_string(request.height);
        return plan;
      }
      ++plan.duplicates_removed;
      continue;
    }
    plan.requests.push_back(request);
  }

  // Pack order: tallest, then widest, then lowest
  // codepoint. Shelf state is one open shelf on
  // the current page.
  std::vector<GlyphRequest> order = plan.requests;
  std::sort(order.begin(), order.end(),
            [](const GlyphRequest& a, const GlyphRequest& b) {
              if (a.height != b.height)
                return a.height > b.height;
              if (a.width != b.width) return a.width > b.width;
              return a.codepoint < b.codepoint;
            });
  const int usable_right = params.page_width - params.margin;
  const int usable_bottom =
      params.page_height - params.margin;
  const int usable_width = params.page_width - 2 * params.margin;
  const int usable_height =
      params.page_height - 2 * params.margin;
  int page = -1;
  int shelf_y = params.margin;
  int shelf_height = 0;
  int cursor_x = params.margin;
  for (const GlyphRequest& request : order) {
    const auto miss = [&plan, &request](MissingReason reason) {
      MissingGlyph missing;
      missing.codepoint = request.codepoint;
      missing.reason = reason;
      plan.missing.push_back(missing);
    };
    if (!detail::covered_by(request.codepoint,
                            plan.coverage_ranges)) {
      miss(MissingReason::NoGlyphCoverage);
      continue;
    }
    if (request.width > usable_width ||
        request.height > usable_height) {
      miss(MissingReason::GlyphTooLargeForPage);
      continue;
    }
    const bool fits_shelf =
        page >= 0 && request.height <= shelf_height &&
        cursor_x + request.width <= usable_right;
    if (!fits_shelf) {
      // New shelf on this page, else a new page,
      // else the page budget names it missing.
      const int next_shelf_y =
          page < 0 ? params.margin
                   : shelf_y + shelf_height + params.padding;
      if (page >= 0 &&
          next_shelf_y + request.height <= usable_bottom) {
        shelf_y = next_shelf_y;
        shelf_height = request.height;
        cursor_x = params.margin;
      } else if (page + 1 < params.max_pages) {
        ++page;
        shelf_y = params.margin;
        shelf_height = request.height;
        cursor_x = params.margin;
      } else {
        miss(MissingReason::PageBudgetExhausted);
        continue;
      }
    }
    Placement placement;
    placement.codepoint = request.codepoint;
    placement.page = page;
    placement.x = cursor_x;
    placement.y = shelf_y;
    placement.width = request.width;
    placement.height = request.height;
    plan.placements.push_back(placement);
    cursor_x += request.width + params.padding;
  }
  plan.page_count = page + 1;
  const auto by_codepoint = [](const auto& a, const auto& b) {
    return a.codepoint < b.codepoint;
  };
  std::sort(plan.placements.begin(), plan.placements.end(),
            by_codepoint);
  std::sort(plan.missing.begin(), plan.missing.end(),
            by_codepoint);
  return plan;
}

// Structural validation of a plan, independent of
// how it was produced: accounting, bounds,
// non-overlap, sort order, caliber flags.
inline std::string validate_plan(const AtlasPlan& plan) {
  if (!plan.error.empty()) return plan.error;
  if (plan.glyph_rasterized || plan.real_window ||
      plan.real_gpu)
    return "Cjk102CaliberFlagSet:glyph_rasterized=" +
           std::string(plan.glyph_rasterized ? "true"
                                             : "false") +
           ":real_window=" +
           (plan.real_window ? "true" : "false") +
           ":real_gpu=" + (plan.real_gpu ? "true" : "false") +
           ":expected=all_false";
  std::string err = validate_params(plan.params);
  if (!err.empty()) return err;
  if (plan.requested_total !=
      plan.requests.size() + plan.duplicates_removed)
    return "Cjk102AccountingInvalid:requested_total=" +
           std::to_string(plan.requested_total) +
           ":unique=" + std::to_string(plan.requests.size()) +
           ":duplicates_removed=" +
           std::to_string(plan.duplicates_removed);
  if (plan.placements.size() + plan.missing.size() !=
      plan.requests.size())
    return "Cjk102CoverageAccountingInvalid:placed=" +
           std::to_string(plan.placements.size()) +
           ":missing=" + std::to_string(plan.missing.size()) +
           ":unique=" + std::to_string(plan.requests.size());
  for (std::size_t i = 1; i < plan.requests.size(); ++i)
    if (plan.requests[i].codepoint <=
        plan.requests[i - 1].codepoint)
      return "Cjk102RequestsNotSortedUnique:at=" +
             hex_cp(plan.requests[i].codepoint);
  for (std::size_t i = 1; i < plan.placements.size(); ++i)
    if (plan.placements[i].codepoint <=
        plan.placements[i - 1].codepoint)
      return "Cjk102PlacementsNotSortedUnique:at=" +
             hex_cp(plan.placements[i].codepoint);
  for (std::size_t i = 1; i < plan.missing.size(); ++i)
    if (plan.missing[i].codepoint <=
        plan.missing[i - 1].codepoint)
      return "Cjk102MissingNotSortedUnique:at=" +
             hex_cp(plan.missing[i].codepoint);
  // Every request accounted for exactly once.
  std::size_t p = 0;
  std::size_t m = 0;
  for (const GlyphRequest& request : plan.requests) {
    const bool placed =
        p < plan.placements.size() &&
        plan.placements[p].codepoint == request.codepoint;
    const bool missed =
        m < plan.missing.size() &&
        plan.missing[m].codepoint == request.codepoint;
    if (placed == missed)
      return "Cjk102GlyphAccountedTwiceOrNever:" +
             hex_cp(request.codepoint);
    if (placed) {
      const Placement& placement = plan.placements[p++];
      if (placement.width != request.width ||
          placement.height != request.height)
        return "Cjk102PlacementSizeMismatch:" +
               hex_cp(request.codepoint);
    } else {
      ++m;
    }
  }
  int max_page = -1;
  for (const Placement& placement : plan.placements) {
    if (placement.page < 0 ||
        placement.page >= plan.params.max_pages)
      return "Cjk102PlacementPageInvalid:" +
             hex_cp(placement.codepoint) + ":page=" +
             std::to_string(placement.page);
    if (placement.x < plan.params.margin ||
        placement.y < plan.params.margin ||
        placement.x + placement.width >
            plan.params.page_width - plan.params.margin ||
        placement.y + placement.height >
            plan.params.page_height - plan.params.margin)
      return "Cjk102PlacementOutOfPage:" +
             hex_cp(placement.codepoint);
    max_page = std::max(max_page, placement.page);
  }
  if (plan.page_count != max_page + 1)
    return "Cjk102PageCountInvalid:page_count=" +
           std::to_string(plan.page_count) + ":max_page=" +
           std::to_string(max_page);
  // Overlap sweep in (page, y, x) order: only
  // placements whose y-range can still intersect
  // the current one are compared.
  std::vector<Placement> sweep = plan.placements;
  std::sort(sweep.begin(), sweep.end(),
            [](const Placement& a, const Placement& b) {
              if (a.page != b.page) return a.page < b.page;
              if (a.y != b.y) return a.y < b.y;
              return a.x < b.x;
            });
  for (std::size_t i = 0; i < sweep.size(); ++i) {
    const Placement& a = sweep[i];
    for (std::size_t j = i + 1; j < sweep.size(); ++j) {
      const Placement& b = sweep[j];
      if (b.page != a.page || b.y >= a.y + a.height) break;
      const bool overlap =
          a.x < b.x + b.width && b.x < a.x + a.width &&
          b.y < a.y + a.height;
      if (overlap)
        return "Cjk102PlacementsOverlap:" +
               hex_cp(a.codepoint) + ":" +
               hex_cp(b.codepoint);
    }
  }
  return "";
}

struct ScriptCoverage {
  std::string script;
  std::size_t requested = 0;
  std::size_t covered = 0;
  std::size_t missing = 0;
  double percent() const {
    if (requested == 0) return 100.0;
    return 100.0 * static_cast<double>(covered) /
           static_cast<double>(requested);
  }
};

// Per-script coverage in fixed report order; only
// scripts actually requested appear.
inline std::vector<ScriptCoverage> coverage_by_script(
    const AtlasPlan& plan) {
  static const char* kOrder[] = {
      "basic_latin", "cjk_punctuation", "hiragana",
      "katakana",    "cjk_unified",     "hangul",
      "fullwidth",   "other",
  };
  std::vector<ScriptCoverage> out;
  for (const char* script : kOrder) {
    ScriptCoverage entry;
    entry.script = script;
    for (const GlyphRequest& request : plan.requests)
      if (script == std::string(script_name(request.codepoint)))
        ++entry.requested;
    if (entry.requested == 0) continue;
    for (const Placement& placement : plan.placements)
      if (script ==
          std::string(script_name(placement.codepoint)))
        ++entry.covered;
    entry.missing = entry.requested - entry.covered;
    out.push_back(entry);
  }
  return out;
}

inline std::string describe_plan(const AtlasPlan& plan) {
  if (!plan.ok())
    return "Cjk102AtlasPlan error=" + plan.error +
           " glyph_rasterized=false"
           " real_window=NOT_VERIFIED"
           " real_gpu=NOT_VERIFIED";
  char percent[32];
  std::snprintf(percent, sizeof(percent), "%.2f",
                plan.coverage_percent());
  char occupancy[32];
  std::snprintf(occupancy, sizeof(occupancy), "%.2f",
                plan.occupancy_percent());
  std::string out =
      "Cjk102AtlasPlan requested_unique=" +
      std::to_string(plan.requested_unique()) +
      " covered=" + std::to_string(plan.covered()) +
      " missing=" + std::to_string(plan.missing.size()) +
      " coverage_percent=" + percent +
      " pages=" + std::to_string(plan.page_count) +
      " page=" + std::to_string(plan.params.page_width) +
      "x" + std::to_string(plan.params.page_height) +
      " occupancy_percent=" + occupancy;
  if (!plan.missing.empty())
    out += " first_missing=" + plan.missing.front().name();
  out +=
      " glyph_rasterized=false"
      " atlas_pixels=NOT_VERIFIED"
      " real_window=NOT_VERIFIED"
      " real_gpu=NOT_VERIFIED";
  return out;
}

// Rasterising glyph pixels from a real font into
// the packed rectangles is outside this data layer
// and is refused by name, plan or no plan.
inline std::string rasterize_atlas(const AtlasPlan& plan) {
  return "Cjk102RasterizeRefused:covered=" +
         std::to_string(plan.covered()) +
         ":pages=" + std::to_string(plan.page_count) +
         ":glyph_rasterized=false"
         ":atlas_pixels=NOT_VERIFIED"
         ":real_window=NOT_VERIFIED";
}

// ---- Deterministic serialisation -------------------
// Fixed field order, FNV-1a checksum over every
// preceding byte. Deserialise is strict and
// transactional, verifies the checksum, validates
// the plan structurally, then re-packs from the
// serialised inputs and refuses any placement or
// missing entry that does not reproduce exactly.

namespace detail {
inline std::uint64_t fnv1a(const std::string& text) {
  std::uint64_t hash = 1469598103934665603ull;
  for (unsigned char c : text) {
    hash ^= c;
    hash *= 1099511628211ull;
  }
  return hash;
}
inline std::string hex_u64(std::uint64_t value) {
  char buf[17];
  std::snprintf(buf, sizeof(buf), "%016llx",
                static_cast<unsigned long long>(value));
  return buf;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool glyph_rasterized = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_plan(const AtlasPlan& plan) {
  SerializeResult result;
  result.error = validate_plan(plan);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  const AtlasParams& params = plan.params;
  out += "cjk102-atlas v1\n";
  out +=
      "flags real_window=0 real_gpu=0 glyph_rasterized=0 "
      "font_bundled=0 font_copied=0 font_redistributed=0\n";
  out += "params page_width=" +
         std::to_string(params.page_width) +
         " page_height=" + std::to_string(params.page_height) +
         " margin=" + std::to_string(params.margin) +
         " padding=" + std::to_string(params.padding) +
         " font_size_px=" + detail::fmt_f32(params.font_size_px) +
         " max_pages=" + std::to_string(params.max_pages) + "\n";
  out += "stats requested_total=" +
         std::to_string(plan.requested_total) +
         " requested_unique=" +
         std::to_string(plan.requested_unique()) +
         " duplicates_removed=" +
         std::to_string(plan.duplicates_removed) +
         " covered=" + std::to_string(plan.covered()) +
         " missing=" + std::to_string(plan.missing.size()) +
         " pages=" + std::to_string(plan.page_count) + "\n";
  out += "coverage_ranges=" +
         std::to_string(plan.coverage_ranges.size()) + "\n";
  for (const CodepointRange& range : plan.coverage_ranges)
    out += "coverage_range first=" + std::to_string(range.first) +
           " last=" + std::to_string(range.last) + "\n";
  out += "requests=" + std::to_string(plan.requests.size()) +
         "\n";
  for (const GlyphRequest& request : plan.requests)
    out += "request cp=" + std::to_string(request.codepoint) +
           " width=" + std::to_string(request.width) +
           " height=" + std::to_string(request.height) + "\n";
  out += "placements=" +
         std::to_string(plan.placements.size()) + "\n";
  for (const Placement& placement : plan.placements)
    out += "placement cp=" +
           std::to_string(placement.codepoint) +
           " page=" + std::to_string(placement.page) +
           " x=" + std::to_string(placement.x) +
           " y=" + std::to_string(placement.y) +
           " width=" + std::to_string(placement.width) +
           " height=" + std::to_string(placement.height) + "\n";
  out += "missing=" + std::to_string(plan.missing.size()) +
         "\n";
  for (const MissingGlyph& missing : plan.missing)
    out += "missing_glyph cp=" +
           std::to_string(missing.codepoint) +
           " reason=" + missing_reason_name(missing.reason) +
           "\n";
  out += "checksum=" + detail::hex_u64(detail::fnv1a(out)) +
         "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target plan is left untouched.
inline std::string deserialize_plan(const std::string& text,
                                    AtlasPlan* plan) {
  const auto fail = [](std::size_t line, const char* reason) {
    return std::string("Cjk102DeserializeInvalid:line=") +
           std::to_string(line) + ":reason=" + reason;
  };
  // Checksum first: it covers every byte before the
  // checksum line, so any tampering lands here.
  const std::string marker = "\nchecksum=";
  const std::size_t marker_at = text.rfind(marker);
  if (marker_at == std::string::npos)
    return fail(0, "checksum_missing");
  const std::string payload = text.substr(0, marker_at + 1);
  std::string checksum_line =
      text.substr(marker_at + marker.size());
  if (!checksum_line.empty() && checksum_line.back() == '\n')
    checksum_line.pop_back();
  if (checksum_line != detail::hex_u64(detail::fnv1a(payload)))
    return "Cjk102DeserializeChecksumMismatch:"
           "tampered_or_corrupt";
  const std::vector<std::string> lines =
      detail::split_lines(payload);
  std::size_t cursor = 0;
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) ||
        i64 < -2147483648ll || i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  const auto u64_field = [&fields, &value](
                             std::size_t index, const char* key,
                             std::uint64_t* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_u64(value, out);
  };
  if (lines.size() < 4 || lines[0] != "cjk102-atlas v1")
    return fail(1, "header");
  cursor = 1;
  if (!next_fields("flags", 6, &fields) ||
      fields[1] != "real_window=0" ||
      fields[2] != "real_gpu=0" ||
      fields[3] != "glyph_rasterized=0" ||
      fields[4] != "font_bundled=0" ||
      fields[5] != "font_copied=0" ||
      fields[6] != "font_redistributed=0")
    return fail(2, "caliber_flags");
  AtlasPlan next;
  std::string font_size_text;
  if (!next_fields("params", 6, &fields) ||
      !int_field(1, "page_width", &next.params.page_width) ||
      !int_field(2, "page_height", &next.params.page_height) ||
      !int_field(3, "margin", &next.params.margin) ||
      !int_field(4, "padding", &next.params.padding) ||
      !detail::field_value(fields, 5, "font_size_px",
                           &font_size_text) ||
      !int_field(6, "max_pages", &next.params.max_pages))
    return fail(3, "params_line");
  {
    // font_size_px is the only float; parse strictly.
    char* end = nullptr;
    const float parsed =
        std::strtof(font_size_text.c_str(), &end);
    if (end == font_size_text.c_str() || *end != '\0' ||
        !std::isfinite(parsed))
      return fail(3, "font_size_px");
    next.params.font_size_px = parsed;
  }
  std::uint64_t stat_total = 0;
  std::uint64_t stat_unique = 0;
  std::uint64_t stat_duplicates = 0;
  std::uint64_t stat_covered = 0;
  std::uint64_t stat_missing = 0;
  int stat_pages = 0;
  if (!next_fields("stats", 6, &fields) ||
      !u64_field(1, "requested_total", &stat_total) ||
      !u64_field(2, "requested_unique", &stat_unique) ||
      !u64_field(3, "duplicates_removed", &stat_duplicates) ||
      !u64_field(4, "covered", &stat_covered) ||
      !u64_field(5, "missing", &stat_missing) ||
      !int_field(6, "pages", &stat_pages))
    return fail(4, "stats_line");
  next.requested_total = static_cast<std::size_t>(stat_total);
  next.duplicates_removed =
      static_cast<std::size_t>(stat_duplicates);
  next.page_count = stat_pages;
  std::uint64_t count = 0;
  if (!count_line("coverage_ranges", kMaxCoverageRanges,
                  &count))
    return fail(cursor + 1, "coverage_ranges");
  for (std::uint64_t i = 0; i < count; ++i) {
    std::uint64_t first = 0;
    std::uint64_t last = 0;
    if (!next_fields("coverage_range", 2, &fields) ||
        !u64_field(1, "first", &first) ||
        !u64_field(2, "last", &last) || first > 0xFFFFFFFFull ||
        last > 0xFFFFFFFFull)
      return fail(cursor + 1, "coverage_range");
    next.coverage_ranges.push_back(
        {static_cast<std::uint32_t>(first),
         static_cast<std::uint32_t>(last)});
  }
  if (!count_line("requests", kMaxRequests, &count))
    return fail(cursor + 1, "requests");
  for (std::uint64_t i = 0; i < count; ++i) {
    std::uint64_t cp = 0;
    GlyphRequest request;
    if (!next_fields("request", 3, &fields) ||
        !u64_field(1, "cp", &cp) || cp > 0xFFFFFFFFull ||
        !int_field(2, "width", &request.width) ||
        !int_field(3, "height", &request.height))
      return fail(cursor + 1, "request");
    request.codepoint = static_cast<std::uint32_t>(cp);
    next.requests.push_back(request);
  }
  if (!count_line("placements", kMaxRequests, &count))
    return fail(cursor + 1, "placements");
  for (std::uint64_t i = 0; i < count; ++i) {
    std::uint64_t cp = 0;
    Placement placement;
    if (!next_fields("placement", 6, &fields) ||
        !u64_field(1, "cp", &cp) || cp > 0xFFFFFFFFull ||
        !int_field(2, "page", &placement.page) ||
        !int_field(3, "x", &placement.x) ||
        !int_field(4, "y", &placement.y) ||
        !int_field(5, "width", &placement.width) ||
        !int_field(6, "height", &placement.height))
      return fail(cursor + 1, "placement");
    placement.codepoint = static_cast<std::uint32_t>(cp);
    next.placements.push_back(placement);
  }
  if (!count_line("missing", kMaxRequests, &count))
    return fail(cursor + 1, "missing");
  for (std::uint64_t i = 0; i < count; ++i) {
    std::uint64_t cp = 0;
    MissingGlyph missing;
    if (!next_fields("missing_glyph", 2, &fields) ||
        !u64_field(1, "cp", &cp) || cp > 0xFFFFFFFFull ||
        !detail::field_value(fields, 2, "reason", &value) ||
        !missing_reason_from(value, &missing.reason))
      return fail(cursor + 1, "missing_glyph");
    missing.codepoint = static_cast<std::uint32_t>(cp);
    next.missing.push_back(missing);
  }
  if (cursor != lines.size())
    return fail(cursor + 1, "trailing_lines");
  if (stat_unique != next.requests.size() ||
      stat_covered != next.placements.size() ||
      stat_missing != next.missing.size())
    return fail(4, "stats_mismatch");
  const std::string err = validate_plan(next);
  if (!err.empty())
    return "Cjk102DeserializeInvalid:reason=" + err;
  // Re-derive: placements and missing must be
  // exactly what the packer produces from the
  // serialised inputs. This refuses tampering even
  // when the checksum was recomputed to match.
  const AtlasPlan repacked =
      pack_atlas(next.requests, next.params,
                 next.coverage_ranges);
  if (!repacked.ok() ||
      !(repacked.placements == next.placements) ||
      !(repacked.missing == next.missing) ||
      repacked.page_count != next.page_count ||
      !(repacked.coverage_ranges == next.coverage_ranges))
    return "Cjk102DeserializeRepackMismatch:"
           "placements_do_not_reproduce";
  *plan = next;
  return "";
}

}  // namespace wf::editor::cjk102
