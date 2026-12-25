#pragma once

// WEFTFORGE framework: M7 text layout (WF-M7-003).
//
// Real layout workflow, renderer-agnostic: UTF-8 decode
// (invalid sequences are named rejections) -> grapheme
// clusters (base + combining marks + ZWJ sequences) ->
// font fallback resolution per cluster -> line breaking
// (space / hyphen / CJK opportunities, hard break for
// overlong words) -> alignment -> positioned glyph runs
// with caret hit-testing. Rich text spans carry a style id
// and scale through layout.
//
// Honest scope: this is shaping-lite. There is no
// OpenType GSUB/GPOS, no ligature substitution, no
// complex-script reordering beyond RTL run reversal
// (Hebrew/Arabic blocks), and glyph advances come from
// registered font metrics (vector font file parsing /
// rasterization is editor/asset-pipeline work, WF-M7-008
// /010). Clusters no registered face covers resolve to
// the .notdef path and are counted by name, never dropped
// silently. Direction is reported per run so the renderer
// and caret logic agree.

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

// One registered font face's metrics. Advances are in
// em fractions (advance_em); coverage is inclusive
// codepoint ranges. A face with empty coverage covers
// nothing (useful as an explicit .notdef-only face).
struct FontFaceMetrics {
  std::string name;
  double default_advance_em = 0.5;
  double space_advance_em = 0.25;
  double wide_advance_em = 1.0;   // CJK/fullwidth clusters
  double line_height_em = 1.2;
  std::vector<std::pair<std::uint32_t, std::uint32_t>> coverage;
  bool covers(std::uint32_t codepoint) const;
};

// Fallback chain: faces tried in registration order.
class FontFallbackChain {
 public:
  Status add_face(FontFaceMetrics face);  // duplicate name: named rejection
  std::size_t face_count() const { return faces_.size(); }
  // Index of first face covering cp, or -1 (.notdef).
  int resolve(std::uint32_t codepoint) const;
  const FontFaceMetrics& face(std::size_t index) const { return faces_[index]; }

 private:
  std::vector<FontFaceMetrics> faces_;
};

struct TextSpan {
  std::size_t begin = 0;  // byte offsets into the input text
  std::size_t end = 0;
  std::uint32_t style_id = 0;
  double scale = 1.0;  // relative to layout font size, > 0
};

enum class TextAlign : std::uint32_t { Left = 0, Center, Right };

struct TextLayoutOptions {
  double font_size_px = 16.0;
  double max_width_px = 0;  // 0 = no wrapping
  TextAlign align = TextAlign::Left;
};

struct PositionedCluster {
  std::size_t byte_offset = 0;   // into input text
  std::size_t byte_length = 0;
  std::uint32_t first_codepoint = 0;
  int face_index = -1;           // -1 = .notdef
  std::uint32_t style_id = 0;
  bool rtl = false;
  double x_px = 0;               // visual x within the line
  double advance_px = 0;
};

struct TextLine {
  std::vector<PositionedCluster> clusters;  // visual order
  double width_px = 0;
  double y_px = 0;  // baseline offset from block top
  bool has_rtl = false;
};

struct TextLayoutResult {
  std::vector<TextLine> lines;
  double width_px = 0;   // widest line
  double height_px = 0;  // lines * line height
  std::size_t cluster_count = 0;
  std::size_t notdef_count = 0;  // clusters no face covered
};

// Lays out UTF-8 text. Spans must be sorted, non-overlapping
// and inside the text (named rejections otherwise); text
// outside spans uses style 0 scale 1. Control characters
// other than '\n'/'\t' are named rejections.
Result<TextLayoutResult> layout_text(const std::string& text,
                                     const FontFallbackChain& fonts,
                                     const std::vector<TextSpan>& spans,
                                     const TextLayoutOptions& options);

// Caret support: x position (line-local px) before the
// cluster at logical index `cluster_index` within a line,
// and inverse hit test (nearest caret boundary to x).
// Both operate on the line's visual cluster order.
double caret_x_for_cluster(const TextLine& line, std::size_t cluster_index);
std::size_t caret_cluster_at_x(const TextLine& line, double x_px);

// Codepoint classification used by layout (exposed for
// tests and editor tooling).
bool is_combining_mark(std::uint32_t cp);
bool is_rtl_codepoint(std::uint32_t cp);
bool is_wide_codepoint(std::uint32_t cp);
Result<std::vector<std::uint32_t>> decode_utf8(const std::string& text);

}  // namespace wf::framework
