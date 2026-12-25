#include "weftforge/framework/text_layout.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {

Status fail(const std::string& what) {
  return make_error(ErrorCode::ParseError, "text_layout: " + what);
}

bool in_ranges(std::uint32_t cp,
               const std::vector<std::pair<std::uint32_t, std::uint32_t>>& ranges) {
  for (const auto& r : ranges) {
    if (cp >= r.first && cp <= r.second) return true;
  }
  return false;
}

}  // namespace

bool FontFaceMetrics::covers(std::uint32_t codepoint) const {
  return in_ranges(codepoint, coverage);
}

Status FontFallbackChain::add_face(FontFaceMetrics face) {
  if (face.name.empty()) return fail("font face with empty name");
  for (const FontFaceMetrics& existing : faces_) {
    if (existing.name == face.name)
      return fail("duplicate font face '" + face.name + "'");
  }
  if (!(face.default_advance_em > 0) || !(face.line_height_em > 0))
    return fail("font face '" + face.name + "' has non-positive metrics");
  faces_.push_back(std::move(face));
  return ok_status();
}

int FontFallbackChain::resolve(std::uint32_t codepoint) const {
  for (std::size_t i = 0; i < faces_.size(); ++i) {
    if (faces_[i].covers(codepoint)) return static_cast<int>(i);
  }
  return -1;
}

bool is_combining_mark(std::uint32_t cp) {
  static const std::vector<std::pair<std::uint32_t, std::uint32_t>> kRanges = {
      {0x0300, 0x036F}, {0x0483, 0x0489}, {0x0591, 0x05BD}, {0x0610, 0x061A},
      {0x064B, 0x065F}, {0x0670, 0x0670}, {0x06D6, 0x06DC}, {0x0E31, 0x0E3A},
      {0x0E47, 0x0E4E}, {0x1AB0, 0x1AFF}, {0x1DC0, 0x1DFF}, {0x20D0, 0x20FF},
      {0xFE00, 0xFE0F}, {0xFE20, 0xFE2F}};
  return in_ranges(cp, kRanges);
}

bool is_rtl_codepoint(std::uint32_t cp) {
  static const std::vector<std::pair<std::uint32_t, std::uint32_t>> kRanges = {
      {0x0590, 0x05FF},  // Hebrew
      {0x0600, 0x06FF},  // Arabic
      {0x0750, 0x077F},  // Arabic Supplement
      {0x08A0, 0x08FF},  // Arabic Extended-A
      {0xFB1D, 0xFDFF},  // Hebrew/Arabic presentation forms
      {0xFE70, 0xFEFF}}; // Arabic presentation forms-B
  return in_ranges(cp, kRanges);
}

bool is_wide_codepoint(std::uint32_t cp) {
  static const std::vector<std::pair<std::uint32_t, std::uint32_t>> kRanges = {
      {0x1100, 0x115F}, {0x2E80, 0x303E}, {0x3041, 0x33FF}, {0x3400, 0x4DBF},
      {0x4E00, 0x9FFF}, {0xA000, 0xA4CF}, {0xAC00, 0xD7A3}, {0xF900, 0xFAFF},
      {0xFE30, 0xFE4F}, {0xFF00, 0xFF60}, {0xFFE0, 0xFFE6},
      {0x20000, 0x2FA1F}};
  return in_ranges(cp, kRanges);
}

Result<std::vector<std::uint32_t>> decode_utf8(const std::string& text) {
  std::vector<std::uint32_t> out;
  std::size_t i = 0;
  while (i < text.size()) {
    const auto byte = static_cast<unsigned char>(text[i]);
    std::uint32_t cp = 0;
    std::size_t length = 0;
    if (byte < 0x80) {
      cp = byte;
      length = 1;
    } else if ((byte & 0xE0) == 0xC0) {
      cp = byte & 0x1F;
      length = 2;
    } else if ((byte & 0xF0) == 0xE0) {
      cp = byte & 0x0F;
      length = 3;
    } else if ((byte & 0xF8) == 0xF0) {
      cp = byte & 0x07;
      length = 4;
    } else {
      return make_error(ErrorCode::ParseError, "text_layout: invalid UTF-8 lead byte at offset " +
              std::to_string(i));
    }
    if (i + length > text.size()) {
      return make_error(ErrorCode::ParseError, "text_layout: truncated UTF-8 sequence at offset " +
              std::to_string(i));
    }
    for (std::size_t k = 1; k < length; ++k) {
      const auto cont = static_cast<unsigned char>(text[i + k]);
      if ((cont & 0xC0) != 0x80) {
        return make_error(ErrorCode::ParseError, "text_layout: invalid UTF-8 continuation at offset " +
                std::to_string(i + k));
      }
      cp = (cp << 6) | (cont & 0x3F);
    }
    const std::uint32_t minimum =
        length == 2 ? 0x80 : length == 3 ? 0x800 : length == 4 ? 0x10000 : 0;
    if (cp < minimum || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
      return make_error(ErrorCode::ParseError, "text_layout: overlong/surrogate/out-of-range codepoint at offset " +
              std::to_string(i));
    }
    out.push_back(cp);
    i += length;
  }
  return out;
}

namespace {

struct LogicalCluster {
  PositionedCluster cluster;
  bool is_space = false;
  bool is_newline = false;
  bool break_after = false;  // wrap opportunity after this cluster
};

}  // namespace

Result<TextLayoutResult> layout_text(const std::string& text,
                                     const FontFallbackChain& fonts,
                                     const std::vector<TextSpan>& spans,
                                     const TextLayoutOptions& options) {
  auto fail_result = [](const std::string& what) {
    return make_error(ErrorCode::ParseError, "text_layout: " + what);
  };
  if (fonts.face_count() == 0) return fail_result("no font faces registered");
  if (!(options.font_size_px > 0)) return fail_result("font_size_px must be > 0");
  if (options.max_width_px < 0) return fail_result("max_width_px must be >= 0");
  std::size_t previous_end = 0;
  for (const TextSpan& span : spans) {
    if (span.begin >= span.end || span.end > text.size())
      return fail_result("span out of range");
    if (span.begin < previous_end)
      return fail_result("spans must be sorted and non-overlapping");
    if (!(span.scale > 0)) return fail_result("span scale must be > 0");
    previous_end = span.end;
  }

  auto decoded = decode_utf8(text);
  if (!decoded.ok())
return decoded.error();
  const std::vector<std::uint32_t>& cps = decoded.value();
  // Byte offset of each codepoint.
  std::vector<std::size_t> offsets;
  offsets.reserve(cps.size() + 1);
  std::size_t offset = 0;
  for (std::uint32_t cp : cps) {
    offsets.push_back(offset);
    offset += cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
  }
  offsets.push_back(text.size());

  auto span_at = [&](std::size_t byte_offset) -> const TextSpan* {
    for (const TextSpan& span : spans) {
      if (byte_offset >= span.begin && byte_offset < span.end) return &span;
    }
    return nullptr;
  };

  // Cluster formation: base + combining marks; ZWJ joins
  // the following base into the same cluster.
  std::vector<LogicalCluster> logical;
  for (std::size_t i = 0; i < cps.size();) {
    const std::uint32_t cp = cps[i];
    if (cp < 0x20 && cp != '\n' && cp != '\t')
      return fail_result("control character U+" + std::to_string(cp) +
                         " not allowed");
    std::size_t j = i + 1;
    while (j < cps.size()) {
      if (is_combining_mark(cps[j])) {
        ++j;
      } else if (cps[j] == 0x200D && j + 1 < cps.size()) {  // ZWJ join
        j += 2;
      } else {
        break;
      }
    }
    LogicalCluster entry;
    PositionedCluster& cluster = entry.cluster;
    cluster.byte_offset = offsets[i];
    cluster.byte_length = offsets[j] - offsets[i];
    cluster.first_codepoint = cp;
    cluster.rtl = is_rtl_codepoint(cp);
    entry.is_space = cp == ' ' || cp == '\t';
    entry.is_newline = cp == '\n';
    const TextSpan* span = span_at(cluster.byte_offset);
    const double scale = span ? span->scale : 1.0;
    cluster.style_id = span ? span->style_id : 0;
    cluster.face_index = entry.is_newline ? -1 : fonts.resolve(cp);
    const FontFaceMetrics& metrics =
        fonts.face(cluster.face_index >= 0
                       ? static_cast<std::size_t>(cluster.face_index)
                       : 0);
    double advance_em = metrics.default_advance_em;
    if (entry.is_space) advance_em = metrics.space_advance_em;
    if (is_wide_codepoint(cp)) advance_em = metrics.wide_advance_em;
    if (entry.is_newline) advance_em = 0;
    cluster.advance_px = advance_em * options.font_size_px * scale;
    // Wrap opportunities: after spaces, after hyphens, and
    // between wide (CJK) clusters.
    entry.break_after = entry.is_space || cp == '-' || is_wide_codepoint(cp);
    logical.push_back(entry);
    i = j;
  }

  // Line breaking (greedy). Trailing spaces at a break are
  // dropped from the line width but kept as clusters with
  // zero visual advance at line end is avoided by trimming.
  std::vector<std::vector<LogicalCluster>> raw_lines;
  std::vector<LogicalCluster> current;
  double current_width = 0;
  std::size_t last_break = 0;       // index in current after which to break
  double width_at_break = 0;
  auto flush_line = [&](std::vector<LogicalCluster> line) {
    while (!line.empty() && line.back().is_space) line.pop_back();
    raw_lines.push_back(std::move(line));
  };
  for (const LogicalCluster& entry : logical) {
    if (entry.is_newline) {
      flush_line(std::move(current));
      current.clear();
      current_width = 0;
      last_break = 0;
      continue;
    }
    const double advance = entry.cluster.advance_px;
    if (options.max_width_px > 0 && !current.empty() &&
        current_width + advance > options.max_width_px) {
      if (last_break > 0 && last_break < current.size()) {
        std::vector<LogicalCluster> head(current.begin(),
                                         current.begin() + last_break);
        std::vector<LogicalCluster> tail(current.begin() + last_break,
                                         current.end());
        flush_line(std::move(head));
        current = std::move(tail);
        current_width -= width_at_break;
        // Recompute break opportunity inside the tail.
        last_break = 0;
        double scan = 0;
        for (std::size_t k = 0; k < current.size(); ++k) {
          scan += current[k].cluster.advance_px;
          if (current[k].break_after) {
            last_break = k + 1;
            width_at_break = scan;
          }
        }
      } else {
        flush_line(std::move(current));
        current.clear();
        current_width = 0;
        last_break = 0;
      }
    }
    current.push_back(entry);
    current_width += advance;
    if (entry.break_after) {
      last_break = current.size();
      width_at_break = current_width;
    }
  }
  flush_line(std::move(current));

  const double line_height =
      fonts.face(0).line_height_em * options.font_size_px;
  TextLayoutResult result;
  double y = 0;
  for (std::vector<LogicalCluster>& raw : raw_lines) {
    TextLine line;
    double width = 0;
    for (const LogicalCluster& entry : raw) width += entry.cluster.advance_px;
    line.width_px = width;
    line.y_px = y;
    // Visual order: reverse each maximal RTL run.
    std::vector<PositionedCluster> visual;
    for (std::size_t i = 0; i < raw.size();) {
      if (!raw[i].cluster.rtl) {
        visual.push_back(raw[i].cluster);
        ++i;
      } else {
        std::size_t j = i;
        while (j < raw.size() && raw[j].cluster.rtl) ++j;
        line.has_rtl = true;
        for (std::size_t k = j; k-- > i;) visual.push_back(raw[k].cluster);
        i = j;
      }
    }
    double start_x = 0;
    if (options.max_width_px > 0) {
      if (options.align == TextAlign::Center)
        start_x = (options.max_width_px - width) * 0.5;
      if (options.align == TextAlign::Right)
        start_x = options.max_width_px - width;
      if (start_x < 0) start_x = 0;
    }
    double x = start_x;
    for (PositionedCluster& cluster : visual) {
      cluster.x_px = x;
      x += cluster.advance_px;
      if (cluster.face_index < 0) ++result.notdef_count;
    }
    result.cluster_count += visual.size();
    line.clusters = std::move(visual);
    result.width_px = std::max(result.width_px, width);
    result.lines.push_back(std::move(line));
    y += line_height;
  }
  result.height_px = y;
  return result;
}

double caret_x_for_cluster(const TextLine& line, std::size_t cluster_index) {
  if (line.clusters.empty()) return 0;
  if (cluster_index >= line.clusters.size()) {
    const PositionedCluster& last = line.clusters.back();
    return last.x_px + last.advance_px;
  }
  return line.clusters[cluster_index].x_px;
}

std::size_t caret_cluster_at_x(const TextLine& line, double x_px) {
  std::size_t best = 0;
  double best_distance = 1e300;
  for (std::size_t i = 0; i <= line.clusters.size(); ++i) {
    const double distance = std::abs(caret_x_for_cluster(line, i) - x_px);
    if (distance < best_distance) {
      best_distance = distance;
      best = i;
    }
  }
  return best;
}

}  // namespace wf::framework
