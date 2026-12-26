#pragma once

// Shuttleforge editor step 3 (fifty-third cut, 2026-12-26):
// CJK font gap plan, data layer. Step 2 rasterized the
// embedded ProggyClean default at 2x and named the gap:
// no CJK glyphs vendored, Chinese UI text not claimed.
// This header is the no-distribution answer: probe
// well-known SYSTEM font paths read-only (never copy,
// bundle or redistribute a system font), pick the first
// present candidate, and check glyph coverage over the
// required Unicode ranges before any merge into the
// atlas. Missing font / missing coverage are named
// refusals, never a silent fallback claim. Header-only;
// the probe predicate is injectable so tests need no
// real font files. Atlas merge itself (ImGui
// AddFontFromFileTTF + glyph ranges) stays in ui_context
// and is NOT_VERIFIED until exercised on a host that
// actually has a CJK system font.

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace wf::editor::cjk53 {

// Hard policy: system fonts are used in place only.
inline constexpr bool kCjkFontBundled = false;
inline constexpr bool kCjkFontRedistributed = false;
inline constexpr bool kCjkFontCopiedIntoProject = false;

enum class FontPlatform { Linux, Windows, MacOS };
inline const char* font_platform_name(FontPlatform p) {
  switch (p) {
    case FontPlatform::Linux: return "linux";
    case FontPlatform::Windows: return "windows";
    case FontPlatform::MacOS: return "macos";
  }
  return "?";
}

struct CjkFontCandidate {
  std::string path;       // absolute system path, read-only
  std::string family;     // expected family, for reporting
  FontPlatform platform = FontPlatform::Linux;
};

// Well-known system locations, in preference order. Data
// only: presence is decided by the probe, not assumed.
inline std::vector<CjkFontCandidate> system_cjk_candidates(
    FontPlatform platform) {
  switch (platform) {
    case FontPlatform::Linux:
      return {
          {"/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform},
          {"/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform},
          {"/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
           "Noto Sans CJK", platform},
          {"/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
           "WenQuanYi Micro Hei", platform},
          {"/usr/share/fonts/truetype/arphic/uming.ttc",
           "AR PL UMing", platform},
      };
    case FontPlatform::Windows:
      return {
          {"C:\\Windows\\Fonts\\msyh.ttc", "Microsoft YaHei",
           platform},
          {"C:\\Windows\\Fonts\\msyhbd.ttc",
           "Microsoft YaHei Bold", platform},
          {"C:\\Windows\\Fonts\\simsun.ttc", "SimSun", platform},
          {"C:\\Windows\\Fonts\\simhei.ttf", "SimHei", platform},
      };
    case FontPlatform::MacOS:
      return {
          {"/System/Library/Fonts/PingFang.ttc", "PingFang SC",
           platform},
          {"/System/Library/Fonts/Hiragino Sans GB.ttc",
           "Hiragino Sans GB", platform},
          {"/Library/Fonts/Arial Unicode.ttf", "Arial Unicode",
           platform},
      };
  }
  return {};
}

// Read-only probe result. exists/readable are observed,
// never inferred from the path being well-known.
struct FontProbeResult {
  std::string path;
  bool exists = false;
  bool is_regular_file = false;
  std::uint64_t size_bytes = 0;
  bool usable() const {
    return exists && is_regular_file && size_bytes > 0;
  }
};
using FontProbeFn =
    std::function<FontProbeResult(const std::string&)>;

// Real probe: stat only, opens nothing, copies nothing.
inline FontProbeResult probe_font_path_readonly(
    const std::string& path) {
  FontProbeResult r;
  r.path = path;
  std::error_code ec;
  const std::filesystem::path p(path);
  r.exists = std::filesystem::exists(p, ec);
  r.is_regular_file = std::filesystem::is_regular_file(p, ec);
  if (r.is_regular_file)
    r.size_bytes = std::filesystem::file_size(p, ec);
  return r;
}

struct CjkFontSelection {
  std::string error;  // "" when a candidate was selected
  CjkFontCandidate selected;
  FontProbeResult probe;
  std::int64_t tried = 0;
  bool redistributed = false;  // asserted false
  bool ok() const { return error.empty(); }
};

// First usable candidate wins. None usable is the named
// CjkFontMissing refusal (tried count + platform), so the
// UI can say exactly that instead of rendering tofu and
// claiming Chinese support.
inline CjkFontSelection select_system_cjk_font(
    FontPlatform platform,
    const FontProbeFn& probe = probe_font_path_readonly) {
  CjkFontSelection out;
  const std::vector<CjkFontCandidate> candidates =
      system_cjk_candidates(platform);
  for (const CjkFontCandidate& c : candidates) {
    ++out.tried;
    FontProbeResult r = probe(c.path);
    if (r.usable()) {
      out.selected = c;
      out.probe = r;
      return out;
    }
  }
  out.error = "CjkFontMissing:platform=" +
              std::string(font_platform_name(platform)) +
              ":tried=" + std::to_string(out.tried) +
              ":no_system_cjk_font_found"
              ":bundled=false:redistributed=false";
  return out;
}

// ---- glyph coverage --------------------------------------
struct GlyphRange {
  char32_t lo = 0;
  char32_t hi = 0;  // inclusive
  const char* name = "";
  bool contains(char32_t cp) const { return cp >= lo && cp <= hi; }
};

// Ranges the editor UI needs before Chinese text may be
// claimed. ASCII is covered by the embedded default and
// listed so the merge plan is complete.
inline const std::vector<GlyphRange>& required_glyph_ranges() {
  static const std::vector<GlyphRange> kRanges = {
      {0x0020, 0x00FF, "latin_basic"},
      {0x3000, 0x303F, "cjk_punctuation"},
      {0x3040, 0x309F, "hiragana"},
      {0x30A0, 0x30FF, "katakana"},
      {0x3400, 0x4DBF, "cjk_ext_a"},
      {0x4E00, 0x9FFF, "cjk_unified"},
      {0xAC00, 0xD7AF, "hangul_syllables"},
      {0xFF00, 0xFFEF, "fullwidth_forms"},
  };
  return kRanges;
}

inline bool range_covered(
    const GlyphRange& want,
    const std::vector<GlyphRange>& provided) {
  // Union coverage: walk provided ranges in lo order.
  std::vector<GlyphRange> sorted = provided;
  std::sort(sorted.begin(), sorted.end(),
            [](const GlyphRange& a, const GlyphRange& b) {
              return a.lo < b.lo;
            });
  char32_t next = want.lo;
  for (const GlyphRange& r : sorted) {
    if (r.hi < next) continue;
    if (r.lo > next) return false;  // gap
    if (r.hi >= want.hi) return true;
    next = r.hi + 1;
  }
  return false;
}

struct CoverageReport {
  std::string error;  // "" when fully covered
  std::vector<std::string> covered_names;
  std::vector<std::string> missing_names;
  bool ok() const { return error.empty(); }
};

inline CoverageReport check_glyph_coverage(
    const std::vector<GlyphRange>& provided) {
  CoverageReport out;
  for (const GlyphRange& want : required_glyph_ranges()) {
    if (range_covered(want, provided))
      out.covered_names.push_back(want.name);
    else
      out.missing_names.push_back(want.name);
  }
  if (!out.missing_names.empty()) {
    out.error = "CjkGlyphCoverageMissing:ranges=";
    for (std::size_t i = 0; i < out.missing_names.size(); ++i)
      out.error += (i ? "," : "") + out.missing_names[i];
  }
  return out;
}

inline bool codepoint_covered(
    char32_t cp, const std::vector<GlyphRange>& provided) {
  for (const GlyphRange& r : provided)
    if (r.contains(cp)) return true;
  return false;
}

// Decode UTF-8 strictly; invalid sequences are a named
// refusal with byte offset, never silently replaced.
inline std::optional<std::vector<char32_t>> decode_utf8_strict(
    const std::string& text, std::string* error = nullptr) {
  std::vector<char32_t> out;
  std::size_t i = 0;
  auto bad = [&](std::size_t at) -> std::optional<
                                     std::vector<char32_t>> {
    if (error != nullptr)
      *error = "Utf8Invalid:offset=" + std::to_string(at);
    return std::nullopt;
  };
  while (i < text.size()) {
    const auto c = static_cast<unsigned char>(text[i]);
    if (c < 0x80) {
      out.push_back(c);
      ++i;
      continue;
    }
    int extra = 0;
    char32_t cp = 0;
    char32_t min_cp = 0;
    if ((c & 0xE0) == 0xC0) { extra = 1; cp = c & 0x1F; min_cp = 0x80; }
    else if ((c & 0xF0) == 0xE0) { extra = 2; cp = c & 0x0F; min_cp = 0x800; }
    else if ((c & 0xF8) == 0xF0) { extra = 3; cp = c & 0x07; min_cp = 0x10000; }
    else return bad(i);
    if (i + static_cast<std::size_t>(extra) >= text.size())
      return bad(i);
    for (int k = 1; k <= extra; ++k) {
      const auto cc =
          static_cast<unsigned char>(text[i + k]);
      if ((cc & 0xC0) != 0x80) return bad(i + k);
      cp = (cp << 6) | (cc & 0x3F);
    }
    if (cp < min_cp || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF))
      return bad(i);
    out.push_back(cp);
    i += static_cast<std::size_t>(extra) + 1;
  }
  return out;
}

// Codepoints in `text` the provided ranges cannot render,
// deduplicated in first-seen order.
inline std::optional<std::vector<char32_t>> missing_codepoints(
    const std::string& text,
    const std::vector<GlyphRange>& provided,
    std::string* error = nullptr) {
  const auto cps = decode_utf8_strict(text, error);
  if (!cps) return std::nullopt;
  std::vector<char32_t> missing;
  for (char32_t cp : *cps) {
    if (codepoint_covered(cp, provided)) continue;
    bool seen = false;
    for (char32_t m : missing) seen = seen || m == cp;
    if (!seen) missing.push_back(cp);
  }
  return missing;
}

// ---- atlas merge plan (data only) ------------------------
struct FontMergePlan {
  std::string base_font = "ProggyClean-embedded";
  std::string cjk_font_path;      // system path, in place
  float size_px = 26.0f;          // 13 logical x 2 raster
  bool merge_mode = true;         // ImGui MergeMode
  bool redistribute = false;      // must stay false
  std::vector<GlyphRange> glyph_ranges;
};

inline std::string validate_font_merge_plan(
    const FontMergePlan& plan,
    const std::vector<GlyphRange>& provided_coverage) {
  if (plan.redistribute)
    return "CjkFontRedistributionRefused:system fonts are "
           "used in place, never bundled or redistributed";
  if (plan.cjk_font_path.empty())
    return "CjkFontMergeNoPath";
  if (!plan.merge_mode)
    return "CjkFontMergeModeRequired:base font must be kept";
  if (!(plan.size_px > 0.0f) || plan.size_px > 256.0f)
    return "CjkFontMergeBadSize:size_px=" +
           std::to_string(plan.size_px);
  const CoverageReport cov = check_glyph_coverage(provided_coverage);
  if (!cov.ok()) return cov.error;
  return "";
}

}  // namespace wf::editor::cjk53
