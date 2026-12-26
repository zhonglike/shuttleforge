#pragma once

// Shuttleforge editor step 19 (sixty-ninth cut,
// 2026-12-26): font / text panel, data layer.
// Font family (with a distinct fallback family),
// size, weight, italic, line height and letter /
// word spacing are authored with range checks and
// cross-field contradictions refused by name (a
// non-variable font with a weight that is not a
// multiple of 100, fallback equal to the primary
// family, shrink-to-fit floor at or above the
// authored size, justified text with wrapping off,
// ellipsis overflow with no line cap, hyphenation
// without word wrap). Glyph coverage is authored
// data: required codepoint ranges versus covered
// ranges, both sorted and non-overlapping, surrogate
// codepoints refused, and every uncovered required
// span named -- the CJK Unified Ideographs gap is
// named as such (TextCjkCoverageGap), never hidden
// behind a silent fallback claim. With
// require_full_coverage set, any gap refuses the
// panel by name. Text layout parameters (alignment,
// wrapping, overflow strategy, line cap) are
// validated the same way. Edits are transactional:
// a refused edit leaves the panel untouched.
// Serialisation is deterministic (fixed field order,
// exact float round-trip) and deserialise is strict
// and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here loads a font file,
// shapes a glyph or draws text; render_text is
// refused by name. Coverage ranges are authored
// claims about a font, not a probe of one (the
// system-font probe plan is editor_cjk_font53.h).
// Header-only; real-window panel rendering, real
// font loading and real text rendering NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::text69 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealFontVerified = false;
inline constexpr bool kRealTextRenderVerified = false;
inline constexpr std::size_t kMaxRanges = 256;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr std::size_t kMaxFamilyLength = 128;
inline constexpr float kMinFontSizePx = 6.0f;
inline constexpr float kMaxFontSizePx = 256.0f;
inline constexpr int kMinWeight = 100;
inline constexpr int kMaxWeight = 900;
inline constexpr float kMinLineHeightRatio = 0.8f;
inline constexpr float kMaxLineHeightRatio = 3.0f;
inline constexpr float kMinLetterSpacingEm = -0.2f;
inline constexpr float kMaxLetterSpacingEm = 1.0f;
inline constexpr float kMinWordSpacingEm = -0.5f;
inline constexpr float kMaxWordSpacingEm = 2.0f;
inline constexpr int kMaxLinesCap = 10000;
inline constexpr std::uint32_t kMaxCodepoint = 0x10FFFFu;
inline constexpr std::uint32_t kSurrogateFirst = 0xD800u;
inline constexpr std::uint32_t kSurrogateLast = 0xDFFFu;
// CJK Unified Ideographs block, named in gap reports.
inline constexpr std::uint32_t kCjkFirst = 0x4E00u;
inline constexpr std::uint32_t kCjkLast = 0x9FFFu;

enum class TextAlign { Left, Center, Right, Justify };
enum class VerticalAlign { Top, Middle, Bottom };
enum class WrapMode { None, Word, Character, WordBreak };
enum class OverflowMode { Clip, Ellipsis, Scroll, ShrinkToFit };

inline const char* text_align_name(TextAlign align) {
  switch (align) {
    case TextAlign::Left: return "left";
    case TextAlign::Center: return "center";
    case TextAlign::Right: return "right";
    case TextAlign::Justify: return "justify";
  }
  return "unknown";
}
inline const char* vertical_align_name(VerticalAlign align) {
  switch (align) {
    case VerticalAlign::Top: return "top";
    case VerticalAlign::Middle: return "middle";
    case VerticalAlign::Bottom: return "bottom";
  }
  return "unknown";
}
inline const char* wrap_mode_name(WrapMode mode) {
  switch (mode) {
    case WrapMode::None: return "none";
    case WrapMode::Word: return "word";
    case WrapMode::Character: return "character";
    case WrapMode::WordBreak: return "word_break";
  }
  return "unknown";
}
inline const char* overflow_mode_name(OverflowMode mode) {
  switch (mode) {
    case OverflowMode::Clip: return "clip";
    case OverflowMode::Ellipsis: return "ellipsis";
    case OverflowMode::Scroll: return "scroll";
    case OverflowMode::ShrinkToFit: return "shrink_to_fit";
  }
  return "unknown";
}

struct FontSettings {
  std::string family = "MiSans";
  // Empty means no fallback authored; a non-empty
  // fallback must differ from the primary family.
  std::string fallback_family;
  float size_px = 16.0f;
  // 100..900; a multiple of 100 unless variable_font.
  int weight = 400;
  bool variable_font = false;
  bool italic = false;
  float line_height_ratio = 1.25f;
  float letter_spacing_em = 0.0f;
  float word_spacing_em = 0.0f;
  bool operator==(const FontSettings& o) const {
    return family == o.family &&
           fallback_family == o.fallback_family &&
           size_px == o.size_px && weight == o.weight &&
           variable_font == o.variable_font &&
           italic == o.italic &&
           line_height_ratio == o.line_height_ratio &&
           letter_spacing_em == o.letter_spacing_em &&
           word_spacing_em == o.word_spacing_em;
  }
};

struct LayoutSettings {
  TextAlign align = TextAlign::Left;
  VerticalAlign vertical_align = VerticalAlign::Top;
  WrapMode wrap = WrapMode::Word;
  OverflowMode overflow = OverflowMode::Clip;
  // 0 means no line cap authored.
  int max_lines = 0;
  bool hyphenation = false;
  // Floor for OverflowMode::ShrinkToFit; must stay
  // below the authored font size when shrinking.
  float min_size_px = 10.0f;
  // When true, any required-range coverage gap
  // refuses the whole panel by name.
  bool require_full_coverage = false;
  bool operator==(const LayoutSettings& o) const {
    return align == o.align &&
           vertical_align == o.vertical_align &&
           wrap == o.wrap && overflow == o.overflow &&
           max_lines == o.max_lines &&
           hyphenation == o.hyphenation &&
           min_size_px == o.min_size_px &&
           require_full_coverage == o.require_full_coverage;
  }
};

// One authored codepoint range, required or covered.
struct GlyphRange {
  std::string id;
  std::uint32_t first_codepoint = 0x20;
  std::uint32_t last_codepoint = 0x7E;
  std::uint64_t span() const {
    return static_cast<std::uint64_t>(last_codepoint) -
           first_codepoint + 1;
  }
  bool operator==(const GlyphRange& o) const {
    return id == o.id &&
           first_codepoint == o.first_codepoint &&
           last_codepoint == o.last_codepoint;
  }
};

struct TextPanel {
  FontSettings font;
  LayoutSettings layout;
  // Both lists sorted by first_codepoint and
  // non-overlapping (validated, never auto-sorted).
  std::vector<GlyphRange> required_ranges;
  std::vector<GlyphRange> coverage_ranges;
  // Plain caliber: authoring data only, never
  // applied to rendered text by this layer.
  bool applied = false;
  const GlyphRange* find_required(const std::string& id) const {
    for (const GlyphRange& entry : required_ranges)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const GlyphRange* find_coverage(const std::string& id) const {
    for (const GlyphRange& entry : coverage_ranges)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const TextPanel& o) const {
    return font == o.font && layout == o.layout &&
           required_ranges == o.required_ranges &&
           coverage_ranges == o.coverage_ranges &&
           applied == o.applied;
  }
};

// Default panel: Basic Latin required and covered,
// CJK Unified Ideographs required but NOT covered,
// so the default report names the CJK gap in plain
// sight instead of claiming Chinese text works.
inline TextPanel default_panel() {
  TextPanel panel;
  GlyphRange latin;
  latin.id = "basic_latin";
  latin.first_codepoint = 0x20;
  latin.last_codepoint = 0x7E;
  GlyphRange cjk;
  cjk.id = "cjk_unified";
  cjk.first_codepoint = kCjkFirst;
  cjk.last_codepoint = kCjkLast;
  panel.required_ranges.push_back(latin);
  panel.required_ranges.push_back(cjk);
  panel.coverage_ranges.push_back(latin);
  return panel;
}

inline float line_height_px(const FontSettings& font) {
  return font.size_px * font.line_height_ratio;
}
inline bool is_bold(const FontSettings& font) {
  return font.weight >= 700;
}

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool valid_family(const std::string& family) {
  if (family.empty() || family.size() > kMaxFamilyLength)
    return false;
  for (unsigned char c : family)
    if (c < 0x20 || c == 0x7F) return false;
  return family.front() != ' ' && family.back() != ' ';
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string hex_cp(std::uint32_t cp) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "U+%04X", cp);
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi) {
  const bool bad = !std::isfinite(value) || value < lo ||
                   value > hi;
  if (!bad) return "";
  return std::string("TextFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) +
         ".." + fmt(hi);
}
}  // namespace detail

inline std::string validate_font(const FontSettings& font) {
  if (!detail::valid_family(font.family))
    return "TextFontFamilyInvalid:family=" + font.family;
  if (!font.fallback_family.empty() &&
      !detail::valid_family(font.fallback_family))
    return "TextFontFallbackFamilyInvalid:fallback_family=" +
           font.fallback_family;
  if (!font.fallback_family.empty() &&
      font.fallback_family == font.family)
    return "TextFontFallbackSameAsPrimary:family=" +
           font.family;
  std::string err;
  if (!(err = detail::range_error("font", "size_px",
                                  font.size_px, kMinFontSizePx,
                                  kMaxFontSizePx))
           .empty())
    return err;
  if (font.weight < kMinWeight || font.weight > kMaxWeight)
    return "TextFieldOutOfRange:font:weight=" +
           std::to_string(font.weight) + ":range=" +
           std::to_string(kMinWeight) + ".." +
           std::to_string(kMaxWeight);
  if (!font.variable_font && font.weight % 100 != 0)
    return "TextFontWeightNotStaticStep:weight=" +
           std::to_string(font.weight) +
           ":variable_font=false:expected=multiple_of_100";
  if (!(err = detail::range_error("font", "line_height_ratio",
                                  font.line_height_ratio,
                                  kMinLineHeightRatio,
                                  kMaxLineHeightRatio))
           .empty())
    return err;
  if (!(err = detail::range_error("font", "letter_spacing_em",
                                  font.letter_spacing_em,
                                  kMinLetterSpacingEm,
                                  kMaxLetterSpacingEm))
           .empty())
    return err;
  if (!(err = detail::range_error("font", "word_spacing_em",
                                  font.word_spacing_em,
                                  kMinWordSpacingEm,
                                  kMaxWordSpacingEm))
           .empty())
    return err;
  return "";
}

inline std::string validate_layout(const FontSettings& font,
                                   const LayoutSettings& layout) {
  if (layout.max_lines < 0 || layout.max_lines > kMaxLinesCap)
    return "TextFieldOutOfRange:layout:max_lines=" +
           std::to_string(layout.max_lines) + ":range=0.." +
           std::to_string(kMaxLinesCap);
  std::string err;
  if (!(err = detail::range_error("layout", "min_size_px",
                                  layout.min_size_px,
                                  kMinFontSizePx, kMaxFontSizePx))
           .empty())
    return err;
  if (layout.align == TextAlign::Justify &&
      layout.wrap == WrapMode::None)
    return "TextJustifyWithoutWrap:align=justify:wrap=none";
  if (layout.overflow == OverflowMode::Ellipsis &&
      layout.max_lines == 0)
    return "TextEllipsisWithoutLineCap:overflow=ellipsis"
           ":max_lines=0:expected>=1";
  if (layout.overflow == OverflowMode::ShrinkToFit &&
      layout.min_size_px >= font.size_px)
    return "TextShrinkFloorNotBelowSize:overflow=shrink_to_fit"
           ":min_size_px=" + detail::fmt(layout.min_size_px) +
           ":size_px=" + detail::fmt(font.size_px);
  if (layout.hyphenation && layout.wrap != WrapMode::Word)
    return "TextHyphenationWithoutWordWrap:hyphenation=true"
           ":wrap=" +
           std::string(wrap_mode_name(layout.wrap)) +
           ":expected=word";
  return "";
}

inline std::string validate_ranges(
    const std::vector<GlyphRange>& ranges, const char* which) {
  if (ranges.size() > kMaxRanges)
    return std::string("TextRangeCountInvalid:") + which +
           ":count=" + std::to_string(ranges.size()) +
           ":max=" + std::to_string(kMaxRanges);
  for (std::size_t i = 0; i < ranges.size(); ++i) {
    const GlyphRange& range = ranges[i];
    if (!detail::valid_id(range.id))
      return std::string("TextRangeIdInvalid:") + which +
             ":id=" + range.id;
    if (range.first_codepoint > range.last_codepoint ||
        range.last_codepoint > kMaxCodepoint)
      return std::string("TextRangeCodepointsInvalid:") + which +
             ":id=" + range.id + ":first=" +
             detail::hex_cp(range.first_codepoint) + ":last=" +
             detail::hex_cp(range.last_codepoint);
    if (range.first_codepoint <= kSurrogateLast &&
        range.last_codepoint >= kSurrogateFirst)
      return std::string("TextRangeIncludesSurrogates:") +
             which + ":id=" + range.id + ":first=" +
             detail::hex_cp(range.first_codepoint) + ":last=" +
             detail::hex_cp(range.last_codepoint) +
             ":surrogates=U+D800..U+DFFF";
    for (std::size_t j = i + 1; j < ranges.size(); ++j)
      if (ranges[j].id == range.id)
        return std::string("TextRangeIdDuplicate:") + which +
               ":id=" + range.id;
    if (i + 1 < ranges.size()) {
      const GlyphRange& next = ranges[i + 1];
      if (next.first_codepoint <= range.last_codepoint)
        return std::string("TextRangesNotSortedNonOverlapping:") +
               which + ":id=" + range.id + ":next_id=" +
               next.id + ":last=" +
               detail::hex_cp(range.last_codepoint) +
               ":next_first=" +
               detail::hex_cp(next.first_codepoint);
    }
  }
  return "";
}

struct CoverageGap {
  std::string required_id;
  std::uint32_t first_codepoint = 0;
  std::uint32_t last_codepoint = 0;
  bool cjk = false;
  std::string name() const {
    return std::string(cjk ? "TextCjkCoverageGap"
                           : "TextCoverageGap") +
           ":required_id=" + required_id + ":missing=" +
           detail::hex_cp(first_codepoint) + ".." +
           detail::hex_cp(last_codepoint);
  }
};

// Every span of a required range that no coverage
// range covers, in required order. Pure data math;
// coverage ranges are authored claims, not a probe.
inline std::vector<CoverageGap> coverage_gaps(
    const TextPanel& panel) {
  std::vector<CoverageGap> gaps;
  for (const GlyphRange& required : panel.required_ranges) {
    std::uint64_t cursor = required.first_codepoint;
    const std::uint64_t end =
        static_cast<std::uint64_t>(required.last_codepoint) + 1;
    for (const GlyphRange& covered : panel.coverage_ranges) {
      const std::uint64_t cov_first = covered.first_codepoint;
      const std::uint64_t cov_end =
          static_cast<std::uint64_t>(covered.last_codepoint) + 1;
      if (cov_end <= cursor) continue;
      if (cov_first >= end) break;
      if (cov_first > cursor) {
        CoverageGap gap;
        gap.required_id = required.id;
        gap.first_codepoint = static_cast<std::uint32_t>(cursor);
        gap.last_codepoint =
            static_cast<std::uint32_t>(cov_first - 1);
        gap.cjk = gap.first_codepoint <= kCjkLast &&
                  gap.last_codepoint >= kCjkFirst;
        gaps.push_back(gap);
      }
      if (cov_end > cursor) cursor = cov_end;
      if (cursor >= end) break;
    }
    if (cursor < end) {
      CoverageGap gap;
      gap.required_id = required.id;
      gap.first_codepoint = static_cast<std::uint32_t>(cursor);
      gap.last_codepoint = required.last_codepoint;
      gap.cjk = gap.first_codepoint <= kCjkLast &&
                gap.last_codepoint >= kCjkFirst;
      gaps.push_back(gap);
    }
  }
  return gaps;
}

// Share of required codepoints covered, 0..100.
// 100 when nothing is required.
inline float coverage_percent(const TextPanel& panel) {
  std::uint64_t required_total = 0;
  for (const GlyphRange& required : panel.required_ranges)
    required_total += required.span();
  if (required_total == 0) return 100.0f;
  std::uint64_t missing = 0;
  for (const CoverageGap& gap : coverage_gaps(panel))
    missing += static_cast<std::uint64_t>(gap.last_codepoint) -
               gap.first_codepoint + 1;
  return 100.0f *
         static_cast<float>(required_total - missing) /
         static_cast<float>(required_total);
}

inline std::string validate_panel(const TextPanel& panel) {
  if (panel.applied)
    return "TextAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err = validate_font(panel.font);
  if (!err.empty()) return err;
  err = validate_layout(panel.font, panel.layout);
  if (!err.empty()) return err;
  err = validate_ranges(panel.required_ranges, "required");
  if (!err.empty()) return err;
  err = validate_ranges(panel.coverage_ranges, "coverage");
  if (!err.empty()) return err;
  if (panel.layout.require_full_coverage) {
    const std::vector<CoverageGap> gaps = coverage_gaps(panel);
    if (!gaps.empty())
      return "TextFullCoverageRequired:" + gaps.front().name() +
             ":gap_count=" + std::to_string(gaps.size());
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_font(TextPanel* panel,
                            const FontSettings& font) {
  TextPanel next = *panel;
  next.font = font;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_layout(TextPanel* panel,
                              const LayoutSettings& layout) {
  TextPanel next = *panel;
  next.layout = layout;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_required_range(TextPanel* panel,
                                      const GlyphRange& range) {
  TextPanel next = *panel;
  next.required_ranges.push_back(range);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_coverage_range(TextPanel* panel,
                                      const GlyphRange& range) {
  TextPanel next = *panel;
  next.coverage_ranges.push_back(range);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_required_range(TextPanel* panel,
                                         const std::string& id) {
  if (panel->find_required(id) == nullptr)
    return "TextRequiredRangeUnknown:id=" + id;
  TextPanel next = *panel;
  std::vector<GlyphRange> kept;
  for (const GlyphRange& entry : next.required_ranges)
    if (entry.id != id) kept.push_back(entry);
  next.required_ranges = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_coverage_range(TextPanel* panel,
                                         const std::string& id) {
  if (panel->find_coverage(id) == nullptr)
    return "TextCoverageRangeUnknown:id=" + id;
  TextPanel next = *panel;
  std::vector<GlyphRange> kept;
  for (const GlyphRange& entry : next.coverage_ranges)
    if (entry.id != id) kept.push_back(entry);
  next.coverage_ranges = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct TextReport {
  std::string error;
  std::string family;
  float size_px = 0.0f;
  float line_height_px = 0.0f;
  bool bold = false;
  std::size_t required_count = 0;
  std::size_t coverage_count = 0;
  std::vector<CoverageGap> gaps;
  bool cjk_gap = false;
  float coverage_percent = 0.0f;
  // Report only: nothing is applied or rendered.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline TextReport report_text(const TextPanel& panel) {
  TextReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.family = panel.font.family;
  report.size_px = panel.font.size_px;
  report.line_height_px = line_height_px(panel.font);
  report.bold = is_bold(panel.font);
  report.required_count = panel.required_ranges.size();
  report.coverage_count = panel.coverage_ranges.size();
  report.gaps = coverage_gaps(panel);
  for (const CoverageGap& gap : report.gaps)
    if (gap.cjk) report.cjk_gap = true;
  report.coverage_percent = coverage_percent(panel);
  return report;
}

// Rendering text with a real font is outside the
// data layer and is refused by name, gap or not.
inline std::string render_text(const TextPanel& panel,
                               const std::string& sample) {
  const std::vector<CoverageGap> gaps = coverage_gaps(panel);
  return "TextRenderRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":family=" + panel.font.family +
         ":sample_bytes=" + std::to_string(sample.size()) +
         ":coverage_gaps=" + std::to_string(gaps.size()) +
         (gaps.empty() ? std::string()
                       : ":first_gap=" + gaps.front().name()) +
         ":real_text_render=NOT_VERIFIED";
}

inline std::string describe_panel(const TextPanel& panel) {
  const TextReport report = report_text(panel);
  return "TextPanel family=" + panel.font.family +
         " size_px=" + detail::fmt(panel.font.size_px) +
         " weight=" + std::to_string(panel.font.weight) +
         " align=" + text_align_name(panel.layout.align) +
         " wrap=" + wrap_mode_name(panel.layout.wrap) +
         " overflow=" +
         overflow_mode_name(panel.layout.overflow) +
         " coverage_percent=" +
         detail::fmt(report.coverage_percent) +
         " cjk_gap=" + (report.cjk_gap ? "true" : "false") +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_font=NOT_VERIFIED"
         " real_text_render=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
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
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool align_from(const std::string& name, TextAlign* out) {
  if (name == "left") *out = TextAlign::Left;
  else if (name == "center") *out = TextAlign::Center;
  else if (name == "right") *out = TextAlign::Right;
  else if (name == "justify") *out = TextAlign::Justify;
  else return false;
  return true;
}
inline bool vertical_from(const std::string& name,
                          VerticalAlign* out) {
  if (name == "top") *out = VerticalAlign::Top;
  else if (name == "middle") *out = VerticalAlign::Middle;
  else if (name == "bottom") *out = VerticalAlign::Bottom;
  else return false;
  return true;
}
inline bool wrap_from(const std::string& name, WrapMode* out) {
  if (name == "none") *out = WrapMode::None;
  else if (name == "word") *out = WrapMode::Word;
  else if (name == "character") *out = WrapMode::Character;
  else if (name == "word_break") *out = WrapMode::WordBreak;
  else return false;
  return true;
}
inline bool overflow_from(const std::string& name,
                          OverflowMode* out) {
  if (name == "clip") *out = OverflowMode::Clip;
  else if (name == "ellipsis") *out = OverflowMode::Ellipsis;
  else if (name == "scroll") *out = OverflowMode::Scroll;
  else if (name == "shrink_to_fit")
    *out = OverflowMode::ShrinkToFit;
  else return false;
  return true;
}
inline std::string range_line(const char* tag,
                              const GlyphRange& range) {
  return std::string(tag) + " id=" + escape(range.id) +
         " first_codepoint=" +
         std::to_string(range.first_codepoint) +
         " last_codepoint=" +
         std::to_string(range.last_codepoint) + "\n";
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const TextPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  const FontSettings& font = panel.font;
  const LayoutSettings& layout = panel.layout;
  out += "text69-panel v1\n";
  out += "applied=false\n";
  out += "font family=" + detail::escape(font.family) +
         " fallback_family=" +
         detail::escape(font.fallback_family) +
         " size_px=" + detail::fmt_f32(font.size_px) +
         " weight=" + std::to_string(font.weight) +
         " variable_font=" +
         std::string(detail::bool_text(font.variable_font)) +
         " italic=" + std::string(detail::bool_text(font.italic)) +
         " line_height_ratio=" +
         detail::fmt_f32(font.line_height_ratio) +
         " letter_spacing_em=" +
         detail::fmt_f32(font.letter_spacing_em) +
         " word_spacing_em=" +
         detail::fmt_f32(font.word_spacing_em) + "\n";
  out += "layout align=" +
         std::string(text_align_name(layout.align)) +
         " vertical_align=" +
         vertical_align_name(layout.vertical_align) +
         " wrap=" + wrap_mode_name(layout.wrap) +
         " overflow=" + overflow_mode_name(layout.overflow) +
         " max_lines=" + std::to_string(layout.max_lines) +
         " hyphenation=" +
         std::string(detail::bool_text(layout.hyphenation)) +
         " min_size_px=" + detail::fmt_f32(layout.min_size_px) +
         " require_full_coverage=" +
         std::string(
             detail::bool_text(layout.require_full_coverage)) +
         "\n";
  out += "required_ranges=" +
         std::to_string(panel.required_ranges.size()) + "\n";
  for (const GlyphRange& range : panel.required_ranges)
    out += detail::range_line("required_range", range);
  out += "coverage_ranges=" +
         std::to_string(panel.coverage_ranges.size()) + "\n";
  for (const GlyphRange& range : panel.coverage_ranges)
    out += detail::range_line("coverage_range", range);
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     TextPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("TextDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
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
  if (lines.size() < 2 || lines[0] != "text69-panel v1")
    return "TextDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "TextDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  TextPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  std::int64_t i64 = 0;
  const auto str_field = [&fields, &value](std::size_t index,
                                           const char* key,
                                           std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  const auto float_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             float* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_f32(value, out);
  };
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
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
  if (!next_fields("font", 9, &fields) ||
      !str_field(1, "family", &next.font.family) ||
      !str_field(2, "fallback_family",
                 &next.font.fallback_family) ||
      !float_field(3, "size_px", &next.font.size_px) ||
      !int_field(4, "weight", &next.font.weight) ||
      !bool_field(5, "variable_font", &next.font.variable_font) ||
      !bool_field(6, "italic", &next.font.italic) ||
      !float_field(7, "line_height_ratio",
                   &next.font.line_height_ratio) ||
      !float_field(8, "letter_spacing_em",
                   &next.font.letter_spacing_em) ||
      !float_field(9, "word_spacing_em",
                   &next.font.word_spacing_em))
    return fail("font_line");
  if (!next_fields("layout", 8, &fields) ||
      !detail::field_value(fields, 1, "align", &value) ||
      !detail::align_from(value, &next.layout.align) ||
      !detail::field_value(fields, 2, "vertical_align",
                           &value) ||
      !detail::vertical_from(value,
                             &next.layout.vertical_align) ||
      !detail::field_value(fields, 3, "wrap", &value) ||
      !detail::wrap_from(value, &next.layout.wrap) ||
      !detail::field_value(fields, 4, "overflow", &value) ||
      !detail::overflow_from(value, &next.layout.overflow) ||
      !int_field(5, "max_lines", &next.layout.max_lines) ||
      !bool_field(6, "hyphenation", &next.layout.hyphenation) ||
      !float_field(7, "min_size_px", &next.layout.min_size_px) ||
      !bool_field(8, "require_full_coverage",
                  &next.layout.require_full_coverage))
    return fail("layout_line");
  const auto parse_ranges =
      [&next_fields, &count_line, &fields, &value, &count](
          const char* count_key, const char* tag,
          std::vector<GlyphRange>* ranges) {
        if (!count_line(count_key, kMaxRanges, &count))
          return false;
        for (std::uint64_t i = 0; i < count; ++i) {
          GlyphRange range;
          std::uint64_t first = 0;
          std::uint64_t last = 0;
          if (!next_fields(tag, 3, &fields) ||
              !detail::field_value(fields, 1, "id", &value) ||
              !detail::unescape(value, &range.id) ||
              !detail::field_value(fields, 2, "first_codepoint",
                                   &value) ||
              !detail::parse_u64(value, &first) ||
              first > 0xFFFFFFFFull ||
              !detail::field_value(fields, 3, "last_codepoint",
                                   &value) ||
              !detail::parse_u64(value, &last) ||
              last > 0xFFFFFFFFull)
            return false;
          range.first_codepoint =
              static_cast<std::uint32_t>(first);
          range.last_codepoint = static_cast<std::uint32_t>(last);
          ranges->push_back(range);
        }
        return true;
      };
  if (!parse_ranges("required_ranges", "required_range",
                    &next.required_ranges))
    return fail("required_ranges");
  if (!parse_ranges("coverage_ranges", "coverage_range",
                    &next.coverage_ranges))
    return fail("coverage_ranges");
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::text69
