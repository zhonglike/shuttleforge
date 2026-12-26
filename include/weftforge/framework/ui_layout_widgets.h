#pragma once

// Shuttleforge native UI layout + widget data layer (2026-12-25).
// Clean-room, header-only, renderer-agnostic. NOT a web UI: no DOM,
// no CSS, no browser concepts; layout is plain deterministic math
// over rectangles, widgets are explicit state machines, output is a
// draw-command list for the RHI / software renderer to consume.
//
// Complements (does not duplicate) existing layers:
//  - ui_foundation.h: UiRect/UiColor, anchor-fraction layout,
//    UiFocusNavigator spatial focus, contrast/material model.
//  - text_layout.h: UTF-8 decode, grapheme clusters, font fallback
//    chain, shaping-lite line layout. This header adds an injected
//    advance-measurer interface, greedy wrap with CJK + punctuation
//    rules, and ellipsis truncation on top of plain codepoints.
//  - localization_accessibility.h: AccessibilitySettings consumed
//    here for subtitle scale/background, focus-ring visibility and
//    flash caps. Semantic tree export is data only; no screen
//    reader support is claimed (M7 caliber: reserved, not supported).
//
// Honest scope: no glyph rasterization (text draw commands carry
// measured runs; the software rasterizer below draws measured-width
// bars, explicitly not glyphs), no real font files (fake metrics in
// tests are named fake), no platform input/IME wiring, no editor
// GUI. Real-device look/feel NOT_VERIFIED.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/framework/localization_accessibility.h"
#include "weftforge/framework/text_layout.h"
#include "weftforge/framework/ui_foundation.h"

namespace wf::ui {

using framework::UiColor;
using framework::UiRect;

inline float clampf(float v, float lo, float hi) {
  return std::max(lo, std::min(hi, v));
}
inline bool finite_rect(const UiRect& r) {
  return std::isfinite(r.x) && std::isfinite(r.y) && std::isfinite(r.w) &&
         std::isfinite(r.h);
}

// ---------------------------------------------------------------- box model
struct Edges {
  float left = 0, top = 0, right = 0, bottom = 0;
  float horizontal() const { return left + right; }
  float vertical() const { return top + bottom; }
  static Edges all(float v) { return {v, v, v, v}; }
  static Edges xy(float x, float y) { return {x, y, x, y}; }
};

struct BoxStyle {
  Edges margin{};
  Edges padding{};
  float border = 0;  // uniform border width px
  float min_w = 0, min_h = 0;
  float max_w = 1e9f, max_h = 1e9f;
  // Preferred border-box size; negative = auto (intrinsic / stretch).
  float width = -1, height = -1;
  UiColor background{0, 0, 0, 0};
  UiColor border_color{0, 0, 0, 0};
  float corner_radius = 0;
};

// Clamp a border-box size to min/max (min wins over max if inverted,
// named in report/tests rather than silently producing NaN).
inline std::pair<float, float> clamp_box_size(float w, float h,
                                              const BoxStyle& s) {
  w = std::max(s.min_w, std::min(std::max(s.max_w, s.min_w), w));
  h = std::max(s.min_h, std::min(std::max(s.max_h, s.min_h), h));
  return {std::max(0.0f, w), std::max(0.0f, h)};
}

// Content rect inside a border box: border then padding insets.
inline UiRect content_rect(UiRect border_box, const BoxStyle& s) {
  float ix = s.border + s.padding.left;
  float iy = s.border + s.padding.top;
  float iw = border_box.w - 2 * s.border - s.padding.horizontal();
  float ih = border_box.h - 2 * s.border - s.padding.vertical();
  return {border_box.x + ix, border_box.y + iy, std::max(0.0f, iw),
          std::max(0.0f, ih)};
}

// Border-box size needed to hold a content size.
inline std::pair<float, float> border_box_for_content(float cw, float ch,
                                                      const BoxStyle& s) {
  return clamp_box_size(cw + 2 * s.border + s.padding.horizontal(),
                        ch + 2 * s.border + s.padding.vertical(), s);
}

struct OverflowInfo {
  bool overflow_x = false, overflow_y = false;
  float excess_x = 0, excess_y = 0;  // px beyond the viewport
  float max_scroll_x = 0, max_scroll_y = 0;
};
inline OverflowInfo overflow_info(float content_w, float content_h,
                                  float viewport_w, float viewport_h) {
  OverflowInfo o;
  o.excess_x = std::max(0.0f, content_w - viewport_w);
  o.excess_y = std::max(0.0f, content_h - viewport_h);
  o.overflow_x = o.excess_x > 0.001f;
  o.overflow_y = o.excess_y > 0.001f;
  o.max_scroll_x = o.excess_x;
  o.max_scroll_y = o.excess_y;
  return o;
}

// ------------------------------------------------------- anchored placement
// Nine-point anchor inside a parent (safe-area aware). Complements
// ui_foundation anchor-fraction layout with point+offset placement
// used by HUD elements.
enum class AnchorPoint { TopLeft, TopCenter, TopRight, MiddleLeft, Center,
                         MiddleRight, BottomLeft, BottomCenter, BottomRight };

inline std::pair<float, float> anchor_factors(AnchorPoint a) {
  switch (a) {
    case AnchorPoint::TopLeft: return {0.0f, 0.0f};
    case AnchorPoint::TopCenter: return {0.5f, 0.0f};
    case AnchorPoint::TopRight: return {1.0f, 0.0f};
    case AnchorPoint::MiddleLeft: return {0.0f, 0.5f};
    case AnchorPoint::Center: return {0.5f, 0.5f};
    case AnchorPoint::MiddleRight: return {1.0f, 0.5f};
    case AnchorPoint::BottomLeft: return {0.0f, 1.0f};
    case AnchorPoint::BottomCenter: return {0.5f, 1.0f};
    case AnchorPoint::BottomRight: return {1.0f, 1.0f};
  }
  return {0.0f, 0.0f};
}

// Place a w x h box so its anchor point coincides with the parent's
// anchor point plus offset (offset sign is screen-space: +x right,
// +y down, regardless of anchor). Safe-area insets shrink parent.
inline UiRect place_anchored(UiRect parent, float w, float h, AnchorPoint a,
                             float offset_x = 0, float offset_y = 0,
                             Edges safe_insets = {}) {
  UiRect p{parent.x + safe_insets.left, parent.y + safe_insets.top,
           std::max(0.0f, parent.w - safe_insets.horizontal()),
           std::max(0.0f, parent.h - safe_insets.vertical())};
  auto [fx, fy] = anchor_factors(a);
  return {p.x + fx * p.w - fx * w + offset_x,
          p.y + fy * p.h - fy * h + offset_y, w, h};
}

// Uniform scale fitting a design resolution into a viewport
// (letterbox-style min fit); invalid inputs return 1.
inline float design_scale(float viewport_w, float viewport_h, float design_w,
                          float design_h) {
  if (!(viewport_w > 0 && viewport_h > 0 && design_w > 0 && design_h > 0))
    return 1.0f;
  return std::min(viewport_w / design_w, viewport_h / design_h);
}

// ---------------------------------------------------------------- text
// Injected advance measurer: advance of one codepoint at font_size.
// Real font backends implement this; tests use named fake metrics.
struct TextMeasurer {
  std::function<float(std::uint32_t cp, float font_size)> advance;
  float line_height_factor = 1.25f;
};

// FAKE metrics for tests/tools only: every codepoint 0.6em, space
// 0.3em, wide (CJK/fullwidth) 1.0em. Not a real font.
inline TextMeasurer make_fake_monospace_metrics() {
  TextMeasurer m;
  m.advance = [](std::uint32_t cp, float fs) {
    if (cp == ' ') return 0.3f * fs;
    if (framework::is_wide_codepoint(cp)) return 1.0f * fs;
    return 0.6f * fs;
  };
  return m;
}
// FAKE proportional metrics: narrow i/l/., wide m/w, digits tabular.
inline TextMeasurer make_fake_proportional_metrics() {
  TextMeasurer m;
  m.advance = [](std::uint32_t cp, float fs) {
    if (cp == ' ') return 0.28f * fs;
    if (framework::is_wide_codepoint(cp)) return 1.0f * fs;
    if (cp == 'i' || cp == 'l' || cp == '.' || cp == ',' || cp == ':')
      return 0.28f * fs;
    if (cp == 'm' || cp == 'w' || cp == 'M' || cp == 'W') return 0.9f * fs;
    if (cp >= '0' && cp <= '9') return 0.55f * fs;
    return 0.52f * fs;
  };
  return m;
}

inline std::string encode_utf8_cp(std::uint32_t cp) {
  std::string s;
  if (cp < 0x80) {
    s += static_cast<char>(cp);
  } else if (cp < 0x800) {
    s += static_cast<char>(0xC0 | (cp >> 6));
    s += static_cast<char>(0x80 | (cp & 0x3F));
  } else if (cp < 0x10000) {
    s += static_cast<char>(0xE0 | (cp >> 12));
    s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    s += static_cast<char>(0x80 | (cp & 0x3F));
  } else {
    s += static_cast<char>(0xF0 | (cp >> 18));
    s += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
    s += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    s += static_cast<char>(0x80 | (cp & 0x3F));
  }
  return s;
}

// Measure a single line (no wrap). Invalid UTF-8: named failure
// (empty optional), never a silent zero.
inline std::optional<float> measure_text(const std::string& text,
                                         const TextMeasurer& m,
                                         float font_size) {
  auto cps = framework::decode_utf8(text);
  if (!cps.ok() || !m.advance || !(font_size > 0)) return std::nullopt;
  float w = 0;
  for (std::uint32_t cp : cps.value()) w += m.advance(cp, font_size);
  return w;
}

inline bool is_closing_punct(std::uint32_t cp) {
  // Must not start a line (避头): CJK + ASCII closers.
  switch (cp) {
    case 0x3002: case 0xFF0C: case 0x3001: case 0xFF1B: case 0xFF1A:
    case 0xFF1F: case 0xFF01: case 0xFF09: case 0x3011: case 0x300D:
    case 0x300F: case 0xFF3D: case 0xFF5D: case 0x2026:
    case '.': case ',': case ';': case ':': case '?': case '!':
    case ')': case ']': case '}': case '%':
      return true;
    default:
      return false;
  }
}
inline bool is_opening_punct(std::uint32_t cp) {
  // Must not end a line (避尾): openers pull the next cluster along.
  switch (cp) {
    case 0xFF08: case 0x3010: case 0x300C: case 0x300E: case 0xFF3B:
    case 0xFF5B: case '(': case '[': case '{':
      return true;
    default:
      return false;
  }
}

struct WrappedLine {
  std::string text;      // line content, trailing spaces trimmed
  float width = 0;       // measured px
  float x_offset = 0;    // alignment offset within max_width
};
enum class TextAlignX { Left, Center, Right };

// Greedy wrap. Break opportunities: after spaces, after hyphens,
// between wide (CJK) codepoints, and hard-break inside overlong
// words. Closing punctuation never starts a line (it hangs onto the
// previous line even if that slightly exceeds max_width); opening
// punctuation never ends a line. '\n' forces a break. max_width<=0
// means no wrap (still splits on '\n'). Invalid UTF-8 -> nullopt.
inline std::optional<std::vector<WrappedLine>> wrap_text(
    const std::string& text, const TextMeasurer& m, float font_size,
    float max_width, TextAlignX align = TextAlignX::Left) {
  auto decoded = framework::decode_utf8(text);
  if (!decoded.ok() || !m.advance || !(font_size > 0)) return std::nullopt;
  const std::vector<std::uint32_t>& cps = decoded.value();
  std::vector<WrappedLine> lines;
  auto finish = [&](std::vector<std::uint32_t> line_cps) {
    while (!line_cps.empty() && line_cps.back() == ' ') line_cps.pop_back();
    WrappedLine wl;
    for (std::uint32_t cp : line_cps) {
      wl.text += encode_utf8_cp(cp);
      wl.width += m.advance(cp, font_size);
    }
    if (max_width > 0) {
      if (align == TextAlignX::Center)
        wl.x_offset = std::max(0.0f, (max_width - wl.width) * 0.5f);
      else if (align == TextAlignX::Right)
        wl.x_offset = std::max(0.0f, max_width - wl.width);
    }
    lines.push_back(std::move(wl));
  };
  std::vector<std::uint32_t> cur;
  float cur_w = 0;
  // Last break opportunity inside cur: index to break before, and
  // width of cur[0..idx). -1 = none.
  int break_idx = -1;
  auto can_break_before = [](std::uint32_t prev, std::uint32_t next) {
    if (is_closing_punct(next) || is_opening_punct(prev)) return false;
    return prev == ' ' || prev == '-' ||
           framework::is_wide_codepoint(prev) ||
           framework::is_wide_codepoint(next);
  };
  auto note_opportunity = [&](std::uint32_t prev, std::uint32_t next) {
    if (can_break_before(prev, next))
      break_idx = static_cast<int>(cur.size());  // break before `next`
  };
  for (std::size_t i = 0; i < cps.size(); ++i) {
    std::uint32_t cp = cps[i];
    if (cp == '\n') {
      finish(cur);
      cur.clear(); cur_w = 0; break_idx = -1;
      continue;
    }
    float adv = m.advance(cp, font_size);
    bool fits = max_width <= 0 || cur.empty() || cur_w + adv <= max_width ||
                is_closing_punct(cp);  // closers hang, never start a line
    if (!fits) {
      if (!cur.empty() && can_break_before(cur.back(), cp)) {
        finish(cur);  // break right before this codepoint
        cur.clear(); cur_w = 0; break_idx = -1;
      } else if (break_idx > 0 && break_idx < static_cast<int>(cur.size())) {
        std::vector<std::uint32_t> head(cur.begin(), cur.begin() + break_idx);
        std::vector<std::uint32_t> tail(cur.begin() + break_idx, cur.end());
        while (!tail.empty() && tail.front() == ' ') tail.erase(tail.begin());
        finish(head);
        cur = tail;
        cur_w = 0;
        for (std::uint32_t t : cur) cur_w += m.advance(t, font_size);
        break_idx = -1;
        // Re-scan opportunities inside the tail.
        for (std::size_t k = 1; k < cur.size(); ++k) {
          std::vector<std::uint32_t> save = cur;
          cur.assign(save.begin(), save.begin() + k);
          note_opportunity(save[k - 1], save[k]);
          cur = save;
        }
        if (cur_w + adv > max_width && !cur.empty() &&
            !is_closing_punct(cp)) {
          finish(cur);
          cur.clear(); cur_w = 0; break_idx = -1;
        }
      } else {
        finish(cur);  // hard break (overlong word / no opportunity)
        cur.clear(); cur_w = 0; break_idx = -1;
      }
      if (cp == ' ' && cur.empty()) continue;  // skip leading space
    }
    if (!cur.empty()) note_opportunity(cur.back(), cp);
    cur.push_back(cp);
    cur_w += adv;
  }
  finish(cur);
  return lines;
}

// Truncate to fit max_width, appending U+2026 ellipsis when cut.
// Returns input unchanged when it already fits; empty when even the
// ellipsis does not fit. Invalid UTF-8 -> nullopt.
inline std::optional<std::string> truncate_ellipsis(const std::string& text,
                                                    const TextMeasurer& m,
                                                    float font_size,
                                                    float max_width) {
  auto full = measure_text(text, m, font_size);
  if (!full) return std::nullopt;
  if (*full <= max_width) return text;
  const std::uint32_t ell = 0x2026;
  float ell_w = m.advance(ell, font_size);
  if (ell_w > max_width) return std::string{};
  auto cps = framework::decode_utf8(text).value();
  std::string out;
  float w = 0;
  for (std::uint32_t cp : cps) {
    if (cp == '\n') break;
    float adv = m.advance(cp, font_size);
    if (w + adv + ell_w > max_width) break;
    out += encode_utf8_cp(cp);
    w += adv;
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  out += encode_utf8_cp(ell);
  return out;
}

// ---------------------------------------------------------------- flex
enum class FlexDirection { Row, Column };
enum class Justify { Start, Center, End, SpaceBetween, SpaceAround };
enum class AlignCross { Start, Center, End, Stretch };

struct FlexItem {
  float basis = -1;        // main size px; <0 = intrinsic_main
  float intrinsic_main = 0;
  float intrinsic_cross = 0;
  float cross = -1;        // cross size px; <0 = intrinsic / stretch
  float grow = 0, shrink = 1;
  float min_main = 0, max_main = 1e9f;
  float min_cross = 0, max_cross = 1e9f;
  Edges margin{};
};
struct FlexStyle {
  FlexDirection direction = FlexDirection::Row;
  Justify justify = Justify::Start;
  AlignCross align = AlignCross::Stretch;
  float gap = 0;           // between items and between wrap lines
  bool wrap = false;
};
struct FlexResult {
  std::vector<UiRect> rects;  // border boxes, item order
  float content_main = 0;     // total main extent incl. overflow
  float content_cross = 0;
  int line_count = 0;
  bool overflow_main = false;
};

// Deterministic flex layout inside `container` (already the content
// rect). Grow distributes free space proportionally; shrink removes
// proportionally to basis*shrink, clamped at min_main (single pass
// with clamp; leftover overflow is reported, not hidden). Wrap
// breaks lines greedily by basis+margins. Margins are outside the
// returned border boxes.
inline FlexResult layout_flex(UiRect container, const FlexStyle& style,
                              const std::vector<FlexItem>& items) {
  FlexResult res;
  res.rects.assign(items.size(), {});
  if (items.empty()) return res;
  const bool row = style.direction == FlexDirection::Row;
  const float avail_main = row ? container.w : container.h;
  const float avail_cross = row ? container.h : container.w;
  auto base_main = [&](const FlexItem& it) {
    float b = it.basis >= 0 ? it.basis : it.intrinsic_main;
    return clampf(b, it.min_main, std::max(it.max_main, it.min_main));
  };
  auto margin_main = [&](const FlexItem& it) {
    return row ? it.margin.horizontal() : it.margin.vertical();
  };
  auto margin_cross = [&](const FlexItem& it) {
    return row ? it.margin.vertical() : it.margin.horizontal();
  };
  // Split into lines.
  std::vector<std::vector<std::size_t>> lines;
  std::vector<std::size_t> line;
  float line_main = 0;
  for (std::size_t i = 0; i < items.size(); ++i) {
    float need = base_main(items[i]) + margin_main(items[i]) +
                 (line.empty() ? 0 : style.gap);
    if (style.wrap && !line.empty() && line_main + need > avail_main) {
      lines.push_back(line);
      line.clear();
      line_main = 0;
      need = base_main(items[i]) + margin_main(items[i]);
    }
    line.push_back(i);
    line_main += need;
  }
  if (!line.empty()) lines.push_back(line);
  res.line_count = static_cast<int>(lines.size());

  float cross_cursor = 0;
  for (std::size_t li = 0; li < lines.size(); ++li) {
    const auto& idxs = lines[li];
    std::vector<float> mains(idxs.size());
    float used = style.gap * static_cast<float>(idxs.size() - 1);
    float grow_sum = 0, shrink_weight = 0;
    for (std::size_t k = 0; k < idxs.size(); ++k) {
      mains[k] = base_main(items[idxs[k]]);
      used += mains[k] + margin_main(items[idxs[k]]);
      grow_sum += std::max(0.0f, items[idxs[k]].grow);
      shrink_weight += mains[k] * std::max(0.0f, items[idxs[k]].shrink);
    }
    float free_space = avail_main - used;
    if (free_space > 0 && grow_sum > 0) {
      for (std::size_t k = 0; k < idxs.size(); ++k) {
        float add = free_space * std::max(0.0f, items[idxs[k]].grow) / grow_sum;
        mains[k] = std::min(mains[k] + add,
                            std::max(items[idxs[k]].max_main,
                                     items[idxs[k]].min_main));
      }
    } else if (free_space < 0 && shrink_weight > 0) {
      for (std::size_t k = 0; k < idxs.size(); ++k) {
        float cut = -free_space * mains[k] *
                    std::max(0.0f, items[idxs[k]].shrink) / shrink_weight;
        mains[k] = std::max(items[idxs[k]].min_main, mains[k] - cut);
      }
    }
    float final_used = style.gap * static_cast<float>(idxs.size() - 1);
    for (std::size_t k = 0; k < idxs.size(); ++k)
      final_used += mains[k] + margin_main(items[idxs[k]]);
    res.content_main = std::max(res.content_main, final_used);
    if (final_used > avail_main + 0.001f) res.overflow_main = true;
    float leftover = std::max(0.0f, avail_main - final_used);
    float start = 0, extra_gap = 0;
    switch (style.justify) {
      case Justify::Start: break;
      case Justify::Center: start = leftover * 0.5f; break;
      case Justify::End: start = leftover; break;
      case Justify::SpaceBetween:
        if (idxs.size() > 1)
          extra_gap = leftover / static_cast<float>(idxs.size() - 1);
        break;
      case Justify::SpaceAround:
        extra_gap = leftover / static_cast<float>(idxs.size());
        start = extra_gap * 0.5f;
        break;
    }
    // Line cross size: max item cross+margins; single line may use
    // the full container cross when not wrapping.
    float line_cross = 0;
    for (std::size_t id : idxs) {
      const FlexItem& it = items[id];
      float c = it.cross >= 0 ? it.cross : it.intrinsic_cross;
      c = clampf(c, it.min_cross, std::max(it.max_cross, it.min_cross));
      line_cross = std::max(line_cross, c + margin_cross(it));
    }
    if (lines.size() == 1) line_cross = std::max(line_cross, avail_cross);
    float main_cursor = start;
    for (std::size_t k = 0; k < idxs.size(); ++k) {
      const FlexItem& it = items[idxs[k]];
      float m_start = row ? it.margin.left : it.margin.top;
      float c_start = row ? it.margin.top : it.margin.left;
      float cross_size;
      if (style.align == AlignCross::Stretch && it.cross < 0) {
        cross_size = line_cross - margin_cross(it);
      } else {
        cross_size = it.cross >= 0 ? it.cross : it.intrinsic_cross;
      }
      cross_size = clampf(cross_size, it.min_cross,
                          std::max(it.max_cross, it.min_cross));
      float cross_off = 0;
      float room = line_cross - margin_cross(it) - cross_size;
      if (style.align == AlignCross::Center) cross_off = room * 0.5f;
      else if (style.align == AlignCross::End) cross_off = room;
      float main_pos = main_cursor + m_start;
      float cross_pos = cross_cursor + c_start + std::max(0.0f, cross_off);
      UiRect r = row ? UiRect{container.x + main_pos, container.y + cross_pos,
                              mains[k], cross_size}
                     : UiRect{container.x + cross_pos, container.y + main_pos,
                              cross_size, mains[k]};
      res.rects[idxs[k]] = r;
      main_cursor += margin_main(it) + mains[k] + style.gap + extra_gap;
    }
    cross_cursor += line_cross + (li + 1 < lines.size() ? style.gap : 0);
  }
  res.content_cross = cross_cursor;
  return res;
}

// ---------------------------------------------------------------- grid
struct GridTrack {
  enum class Kind { Px, Fr, Auto } kind = Kind::Fr;
  float value = 1;  // px for Px, weight for Fr
  static GridTrack px(float v) { return {Kind::Px, v}; }
  static GridTrack fr(float v = 1) { return {Kind::Fr, v}; }
  static GridTrack auto_track() { return {Kind::Auto, 0}; }
};
struct GridItem {
  int row = -1, col = -1;  // -1 = auto-place row-major
  int row_span = 1, col_span = 1;
  float intrinsic_w = 0, intrinsic_h = 0;
  Edges margin{};
  bool stretch_w = true, stretch_h = true;
};
struct GridResult {
  std::vector<UiRect> rects;
  std::vector<float> col_widths, row_heights;
  bool overflow = false;
  std::string error;  // named, empty = ok
};

// Grid layout: Px tracks fixed, Auto tracks sized by largest
// span-1 intrinsic in the track, Fr tracks share the remainder
// (floor 0; overflow reported). Auto-placement is row-major into
// the first free cell fitting the span; explicit placement outside
// the track range is a named error, never silently clamped.
inline GridResult layout_grid(UiRect container,
                              const std::vector<GridTrack>& cols,
                              const std::vector<GridTrack>& rows, float gap,
                              const std::vector<GridItem>& items) {
  GridResult res;
  res.rects.assign(items.size(), {});
  const int nc = static_cast<int>(cols.size());
  const int nr = static_cast<int>(rows.size());
  if (nc == 0 || nr == 0) {
    res.error = "grid_no_tracks";
    return res;
  }
  std::vector<std::pair<int, int>> placed(items.size(), {-1, -1});
  std::vector<std::vector<bool>> occupied(nr, std::vector<bool>(nc, false));
  auto fits = [&](int r, int c, const GridItem& it) {
    if (r < 0 || c < 0 || r + it.row_span > nr || c + it.col_span > nc)
      return false;
    for (int rr = r; rr < r + it.row_span; ++rr)
      for (int cc = c; cc < c + it.col_span; ++cc)
        if (occupied[rr][cc]) return false;
    return true;
  };
  for (std::size_t i = 0; i < items.size(); ++i) {
    const GridItem& it = items[i];
    if (it.row_span < 1 || it.col_span < 1) {
      res.error = "grid_bad_span";
      return res;
    }
    if (it.row >= 0 || it.col >= 0) {
      if (!fits(it.row, it.col, it)) {
        res.error = "grid_placement_out_of_range_or_occupied";
        return res;
      }
      placed[i] = {it.row, it.col};
    } else {
      bool done = false;
      for (int r = 0; r < nr && !done; ++r)
        for (int c = 0; c < nc && !done; ++c)
          if (fits(r, c, it)) {
            placed[i] = {r, c};
            done = true;
          }
      if (!done) {
        res.error = "grid_no_free_cell";
        return res;
      }
    }
    for (int rr = placed[i].first; rr < placed[i].first + it.row_span; ++rr)
      for (int cc = placed[i].second; cc < placed[i].second + it.col_span; ++cc)
        occupied[rr][cc] = true;
  }
  auto solve_tracks = [&](const std::vector<GridTrack>& tracks, float avail,
                          bool is_col) {
    std::vector<float> sizes(tracks.size(), 0);
    float fixed = gap * static_cast<float>(tracks.size() - 1);
    float fr_sum = 0;
    for (std::size_t t = 0; t < tracks.size(); ++t) {
      if (tracks[t].kind == GridTrack::Kind::Px) {
        sizes[t] = std::max(0.0f, tracks[t].value);
        fixed += sizes[t];
      } else if (tracks[t].kind == GridTrack::Kind::Auto) {
        float best = 0;
        for (std::size_t i = 0; i < items.size(); ++i) {
          int at = is_col ? placed[i].second : placed[i].first;
          int span = is_col ? items[i].col_span : items[i].row_span;
          if (at == static_cast<int>(t) && span == 1) {
            float need = (is_col ? items[i].intrinsic_w : items[i].intrinsic_h) +
                         (is_col ? items[i].margin.horizontal()
                                 : items[i].margin.vertical());
            best = std::max(best, need);
          }
        }
        sizes[t] = best;
        fixed += best;
      } else {
        fr_sum += std::max(0.0f, tracks[t].value);
      }
    }
    float rest = avail - fixed;
    if (rest < 0) res.overflow = true;
    for (std::size_t t = 0; t < tracks.size(); ++t)
      if (tracks[t].kind == GridTrack::Kind::Fr && fr_sum > 0)
        sizes[t] = std::max(0.0f, rest) * std::max(0.0f, tracks[t].value) / fr_sum;
    return sizes;
  };
  res.col_widths = solve_tracks(cols, container.w, true);
  res.row_heights = solve_tracks(rows, container.h, false);
  std::vector<float> col_x(nc), row_y(nr);
  float acc = container.x;
  for (int c = 0; c < nc; ++c) { col_x[c] = acc; acc += res.col_widths[c] + gap; }
  acc = container.y;
  for (int r = 0; r < nr; ++r) { row_y[r] = acc; acc += res.row_heights[r] + gap; }
  for (std::size_t i = 0; i < items.size(); ++i) {
    const GridItem& it = items[i];
    int r = placed[i].first, c = placed[i].second;
    float cell_w = gap * static_cast<float>(it.col_span - 1);
    for (int cc = c; cc < c + it.col_span; ++cc) cell_w += res.col_widths[cc];
    float cell_h = gap * static_cast<float>(it.row_span - 1);
    for (int rr = r; rr < r + it.row_span; ++rr) cell_h += res.row_heights[rr];
    float w = it.stretch_w ? cell_w - it.margin.horizontal() : it.intrinsic_w;
    float h = it.stretch_h ? cell_h - it.margin.vertical() : it.intrinsic_h;
    res.rects[i] = {col_x[c] + it.margin.left, row_y[r] + it.margin.top,
                    std::max(0.0f, w), std::max(0.0f, h)};
  }
  return res;
}

// ---------------------------------------------------------------- widgets
// Explicit state machines. Platform input arrives as method calls;
// no platform wiring is claimed. Disabled widgets ignore activation
// and cancel in-flight press/drag.
enum class ButtonVisual { Normal, Hover, Pressed, Focused, Disabled };

struct ButtonState {
  bool enabled = true;
  bool hovered = false;
  bool pressed = false;   // pointer down inside, not yet released
  bool key_pressed = false;
  bool focused = false;
  void set_enabled(bool e) {
    enabled = e;
    if (!e) { pressed = false; key_pressed = false; hovered = false; }
  }
  void pointer_enter() { if (enabled) hovered = true; }
  void pointer_exit() { hovered = false; }
  void pointer_down() { if (enabled && hovered) pressed = true; }
  // Returns true exactly on click: release inside after press inside.
  bool pointer_up() {
    bool click = enabled && pressed && hovered;
    pressed = false;
    return click;
  }
  void key_down() { if (enabled && focused) key_pressed = true; }
  bool key_up() {
    bool click = enabled && focused && key_pressed;
    key_pressed = false;
    return click;
  }
  ButtonVisual visual() const {
    if (!enabled) return ButtonVisual::Disabled;
    if ((pressed && hovered) || key_pressed) return ButtonVisual::Pressed;
    if (hovered) return ButtonVisual::Hover;
    if (focused) return ButtonVisual::Focused;
    return ButtonVisual::Normal;
  }
};

struct SliderState {
  float min_value = 0, max_value = 1, step = 0;  // step<=0 continuous
  float value = 0;
  bool enabled = true;
  bool dragging = false;
  bool focused = false;
  float normalized() const {
    if (!(max_value > min_value)) return 0;
    return clampf((value - min_value) / (max_value - min_value), 0, 1);
  }
  void set_value(float v) {
    v = clampf(v, min_value, max_value);
    if (step > 0) {
      v = min_value + std::round((v - min_value) / step) * step;
      v = clampf(v, min_value, max_value);
    }
    value = v;
  }
  // Pointer x within track rect -> value. Returns value changed.
  bool pointer_at(float x, UiRect track, bool begin_drag) {
    if (!enabled || track.w <= 0) return false;
    if (begin_drag) dragging = true;
    if (!dragging) return false;
    float before = value;
    float t = clampf((x - track.x) / track.w, 0, 1);
    set_value(min_value + t * (max_value - min_value));
    return value != before;
  }
  void pointer_up() { dragging = false; }
  bool adjust_steps(int steps) {  // keyboard arrows
    if (!enabled) return false;
    float unit = step > 0 ? step : (max_value - min_value) * 0.05f;
    float before = value;
    set_value(value + unit * static_cast<float>(steps));
    return value != before;
  }
};

struct ToggleState {
  bool on = false;
  bool enabled = true;
  bool focused = false;
  bool activate() {  // click / key; returns changed
    if (!enabled) return false;
    on = !on;
    return true;
  }
};

// Text input data layer: UTF-8 value, codepoint-stepped cursor and
// selection, IME composition held separately until commit (platform
// IME wiring NOT_VERIFIED; this is the state model only).
struct TextInputState {
  std::string value;
  std::size_t cursor = 0;         // byte offset, always on boundary
  std::size_t anchor = 0;         // selection anchor byte offset
  std::string composition;        // IME preedit, not part of value
  bool enabled = true;
  bool focused = false;
  std::size_t max_codepoints = 0;  // 0 = unlimited

  std::vector<std::uint32_t> codepoints() const {
    auto r = framework::decode_utf8(value);
    return r.ok() ? r.value() : std::vector<std::uint32_t>{};
  }
  std::pair<std::size_t, std::size_t> selection() const {
    return {std::min(cursor, anchor), std::max(cursor, anchor)};
  }
  bool has_selection() const { return cursor != anchor; }
  std::string display_text() const {  // value with composition spliced
    return value.substr(0, cursor) + composition + value.substr(cursor);
  }
 private:
  static std::size_t prev_boundary(const std::string& s, std::size_t at) {
    if (at == 0) return 0;
    std::size_t i = at - 1;
    while (i > 0 && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) --i;
    return i;
  }
  static std::size_t next_boundary(const std::string& s, std::size_t at) {
    if (at >= s.size()) return s.size();
    std::size_t i = at + 1;
    while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80)
      ++i;
    return i;
  }
  bool erase_selection() {
    if (!has_selection()) return false;
    auto [a, b] = selection();
    value.erase(a, b - a);
    cursor = anchor = a;
    return true;
  }
 public:
  // Insert UTF-8 text replacing selection. Invalid UTF-8 or over
  // the codepoint cap: named rejection (false), value unchanged.
  bool insert(const std::string& text) {
    if (!enabled) return false;
    auto add = framework::decode_utf8(text);
    if (!add.ok()) return false;
    if (max_codepoints > 0) {
      std::size_t cur = codepoints().size();
      auto [a, b] = selection();
      std::size_t sel = framework::decode_utf8(value.substr(a, b - a))
                            .value().size();
      if (cur - sel + add.value().size() > max_codepoints) return false;
    }
    erase_selection();
    value.insert(cursor, text);
    cursor += text.size();
    anchor = cursor;
    return true;
  }
  bool backspace() {
    if (!enabled) return false;
    if (erase_selection()) return true;
    if (cursor == 0) return false;
    std::size_t prev = prev_boundary(value, cursor);
    value.erase(prev, cursor - prev);
    cursor = anchor = prev;
    return true;
  }
  bool delete_forward() {
    if (!enabled) return false;
    if (erase_selection()) return true;
    if (cursor >= value.size()) return false;
    value.erase(cursor, next_boundary(value, cursor) - cursor);
    anchor = cursor;
    return true;
  }
  void move_left(bool extend_selection) {
    cursor = prev_boundary(value, cursor);
    if (!extend_selection) anchor = cursor;
  }
  void move_right(bool extend_selection) {
    cursor = next_boundary(value, cursor);
    if (!extend_selection) anchor = cursor;
  }
  void move_home(bool extend_selection) {
    cursor = 0;
    if (!extend_selection) anchor = cursor;
  }
  void move_end(bool extend_selection) {
    cursor = value.size();
    if (!extend_selection) anchor = cursor;
  }
  void select_all() { anchor = 0; cursor = value.size(); }
  // IME: set preedit; commit inserts it through the normal path.
  bool ime_set_composition(const std::string& text) {
    if (!enabled || !framework::decode_utf8(text).ok()) return false;
    composition = text;
    return true;
  }
  bool ime_commit() {
    std::string text = composition;
    composition.clear();
    return text.empty() || insert(text);
  }
  void ime_cancel() { composition.clear(); }
};

// Scroll model: offset clamped to content, wheel + fling inertia
// with exponential friction, rubber-band overscroll that springs
// back. Deterministic fixed formulas; feel NOT_VERIFIED.
struct ScrollState {
  float viewport_h = 0, content_h = 0;
  float offset = 0;      // logical scroll offset (clamped range)
  float overscroll = 0;  // signed rubber-band displacement px
  float velocity = 0;    // px/s
  float friction = 4.0f;         // 1/s exponential decay
  float rubber_factor = 0.35f;   // overscroll resistance
  float spring_rate = 12.0f;     // 1/s overscroll return
  float max_offset() const { return std::max(0.0f, content_h - viewport_h); }
  float display_offset() const { return offset + overscroll; }
  void wheel(float delta_px) {
    velocity = 0;
    apply_delta(delta_px);
  }
  void fling(float velocity_px_s) { velocity = velocity_px_s; }
  void apply_delta(float delta_px) {
    float target = offset + delta_px;
    if (target < 0) {
      overscroll = target * rubber_factor;
      offset = 0;
    } else if (target > max_offset()) {
      overscroll = (target - max_offset()) * rubber_factor;
      offset = max_offset();
    } else {
      offset = target;
      overscroll = 0;
    }
  }
  void update(float dt) {
    if (!(dt > 0)) return;
    if (velocity != 0) {
      float before = offset;
      apply_delta(velocity * dt);
      if (overscroll != 0) velocity = 0;  // hit the edge
      else if (offset == before) velocity = 0;
      velocity *= std::exp(-friction * dt);
      if (std::fabs(velocity) < 1.0f) velocity = 0;
    }
    if (overscroll != 0 && velocity == 0) {
      overscroll *= std::exp(-spring_rate * dt);
      if (std::fabs(overscroll) < 0.01f) overscroll = 0;
    }
  }
  void scroll_to(float y) {
    offset = clampf(y, 0, max_offset());
    overscroll = 0;
    velocity = 0;
  }
};

// ---------------------------------------------------------------- node tree
enum class NodeKind { Box, FlexRow, FlexColumn, Grid, Text, Button, Slider,
                      Toggle, TextInput, Scroll, Image };

struct Node {
  std::string id;
  NodeKind kind = NodeKind::Box;
  BoxStyle style{};
  std::vector<Node> children;
  // Flex container params (kind FlexRow/FlexColumn).
  Justify justify = Justify::Start;
  AlignCross align = AlignCross::Stretch;
  float gap = 0;
  bool wrap = false;
  float flex_grow = 0, flex_shrink = 1;  // as a flex child
  // Grid container / item params.
  std::vector<GridTrack> grid_cols, grid_rows;
  int grid_row = -1, grid_col = -1, grid_row_span = 1, grid_col_span = 1;
  // Absolute placement inside a Box parent.
  bool use_anchor = false;
  AnchorPoint anchor = AnchorPoint::TopLeft;
  float anchor_offset_x = 0, anchor_offset_y = 0;
  Edges safe_insets{};
  // Text / label content.
  std::string text;
  float font_size = 16;
  TextAlignX text_align = TextAlignX::Left;
  UiColor text_color{1, 1, 1, 1};
  std::string image_id;
  std::string a11y_label;  // empty -> text -> id
  // Widget states (only the matching one is meaningful).
  ButtonState button{};
  SliderState slider{};
  ToggleState toggle{};
  TextInputState input{};
  ScrollState scroll{};
  bool focused() const {
    switch (kind) {
      case NodeKind::Button: return button.focused;
      case NodeKind::Slider: return slider.focused;
      case NodeKind::Toggle: return toggle.focused;
      case NodeKind::TextInput: return input.focused;
      default: return false;
    }
  }
  bool enabled() const {
    switch (kind) {
      case NodeKind::Button: return button.enabled;
      case NodeKind::Slider: return slider.enabled;
      case NodeKind::Toggle: return toggle.enabled;
      case NodeKind::TextInput: return input.enabled;
      default: return true;
    }
  }
};

struct LayoutBox {
  UiRect border{};
  UiRect content{};
  OverflowInfo overflow{};
};
using LayoutMap = std::map<std::string, LayoutBox>;

// Intrinsic border-box size. avail_w bounds text wrapping (<0 =
// unbounded). Container intrinsic sizes are approximations by
// design (flex sums, grid track sums with fr = largest intrinsic);
// final geometry always comes from layout_tree with a real rect.
inline std::pair<float, float> measure_node(const Node& n, float avail_w,
                                            const TextMeasurer& m) {
  float pad_w = 2 * n.style.border + n.style.padding.horizontal();
  float pad_h = 2 * n.style.border + n.style.padding.vertical();
  // A fixed style.width bounds text wrapping and child measure:
  // without this a 300px text inside a card measured at viewport
  // width reports too few lines / too little height, and the
  // final flex pass then shrinks it under its drawn lines.
  float bound_w = avail_w;
  if (n.style.width >= 0)
    bound_w = bound_w > 0 ? std::min(bound_w, n.style.width)
                          : n.style.width;
  float child_avail = bound_w > 0 ? std::max(0.0f, bound_w - pad_w) : -1;
  float cw = 0, ch = 0;
  switch (n.kind) {
    case NodeKind::Text:
    case NodeKind::Button:
    case NodeKind::TextInput: {
      std::string t = n.kind == NodeKind::TextInput ? n.input.display_text()
                                                    : n.text;
      float inner_avail = bound_w > 0 ? std::max(0.0f, bound_w - pad_w) : 0;
      auto lines = wrap_text(t, m, n.font_size, inner_avail);
      if (lines) {
        for (const auto& l : *lines) cw = std::max(cw, l.width);
        ch = static_cast<float>(lines->size()) * n.font_size *
             m.line_height_factor;
      }
      if (n.kind == NodeKind::TextInput) cw = std::max(cw, 120.0f);
      break;
    }
    case NodeKind::Slider: cw = 160; ch = 24; break;
    case NodeKind::Toggle: cw = 48; ch = 26; break;
    case NodeKind::Image: cw = 64; ch = 64; break;
    case NodeKind::FlexRow:
    case NodeKind::FlexColumn: {
      float main = 0, cross = 0;
      for (const Node& c : n.children) {
        auto s = measure_node(c, child_avail, m);
        float mw = (n.kind == NodeKind::FlexRow ? s.first : s.second) +
                   (n.kind == NodeKind::FlexRow ? c.style.margin.horizontal()
                                                : c.style.margin.vertical());
        float mc = (n.kind == NodeKind::FlexRow ? s.second : s.first) +
                   (n.kind == NodeKind::FlexRow ? c.style.margin.vertical()
                                                : c.style.margin.horizontal());
        main += mw;
        cross = std::max(cross, mc);
      }
      if (n.children.size() > 1)
        main += n.gap * static_cast<float>(n.children.size() - 1);
      if (n.kind == NodeKind::FlexRow) { cw = main; ch = cross; }
      else { cw = cross; ch = main; }
      break;
    }
    case NodeKind::Grid: {
      auto track_sum = [&](const std::vector<GridTrack>& tracks, bool is_col) {
        float sum = 0;
        for (const GridTrack& t : tracks) {
          if (t.kind == GridTrack::Kind::Px) sum += t.value;
          else {
            float best = 0;
            for (const Node& c : n.children) {
              auto s = measure_node(c, child_avail, m);
              best = std::max(best, is_col ? s.first : s.second);
            }
            sum += best;
          }
        }
        if (tracks.size() > 1)
          sum += n.gap * static_cast<float>(tracks.size() - 1);
        return sum;
      };
      cw = track_sum(n.grid_cols, true);
      ch = track_sum(n.grid_rows, false);
      break;
    }
    case NodeKind::Scroll:
    case NodeKind::Box: {
      for (const Node& c : n.children) {
        auto s = measure_node(c, child_avail, m);
        cw = std::max(cw, s.first + c.style.margin.horizontal());
        ch = std::max(ch, s.second + c.style.margin.vertical());
      }
      break;
    }
  }
  float w = n.style.width >= 0 ? n.style.width : cw + pad_w;
  float h = n.style.height >= 0 ? n.style.height : ch + pad_h;
  return clamp_box_size(w, h, n.style);
}

inline void layout_tree(const Node& n, UiRect rect, const TextMeasurer& m,
                        LayoutMap& out) {
  rect.w = std::max(0.0f, rect.w);
  rect.h = std::max(0.0f, rect.h);
  LayoutBox box;
  box.border = rect;
  box.content = content_rect(rect, n.style);
  out[n.id] = box;
  UiRect content = box.content;
  if (n.kind == NodeKind::FlexRow || n.kind == NodeKind::FlexColumn) {
    bool row = n.kind == NodeKind::FlexRow;
    std::vector<FlexItem> items;
    for (const Node& c : n.children) {
      auto s = measure_node(c, row ? -1 : content.w, m);
      FlexItem it;
      it.basis = row ? c.style.width : c.style.height;
      it.intrinsic_main = row ? s.first : s.second;
      it.intrinsic_cross = row ? s.second : s.first;
      it.cross = row ? c.style.height : c.style.width;
      it.grow = c.flex_grow;
      it.shrink = c.flex_shrink;
      it.min_main = row ? c.style.min_w : c.style.min_h;
      it.max_main = row ? c.style.max_w : c.style.max_h;
      it.min_cross = row ? c.style.min_h : c.style.min_w;
      it.max_cross = row ? c.style.max_h : c.style.max_w;
      it.margin = c.style.margin;
      items.push_back(it);
    }
    FlexStyle fs;
    fs.direction = row ? FlexDirection::Row : FlexDirection::Column;
    fs.justify = n.justify;
    fs.align = n.align;
    fs.gap = n.gap;
    fs.wrap = n.wrap;
    FlexResult fr = layout_flex(content, fs, items);
    out[n.id].overflow = overflow_info(
        row ? fr.content_main : fr.content_cross,
        row ? fr.content_cross : fr.content_main, content.w, content.h);
    for (std::size_t i = 0; i < n.children.size(); ++i)
      layout_tree(n.children[i], fr.rects[i], m, out);
    return;
  }
  if (n.kind == NodeKind::Grid) {
    std::vector<GridItem> items;
    for (const Node& c : n.children) {
      auto s = measure_node(c, -1, m);
      GridItem it;
      it.row = c.grid_row; it.col = c.grid_col;
      it.row_span = c.grid_row_span; it.col_span = c.grid_col_span;
      it.intrinsic_w = s.first; it.intrinsic_h = s.second;
      it.margin = c.style.margin;
      it.stretch_w = c.style.width < 0;
      it.stretch_h = c.style.height < 0;
      items.push_back(it);
    }
    GridResult gr = layout_grid(content, n.grid_cols, n.grid_rows, n.gap, items);
    if (gr.error.empty())
      for (std::size_t i = 0; i < n.children.size(); ++i)
        layout_tree(n.children[i], gr.rects[i], m, out);
    return;
  }
  if (n.kind == NodeKind::Scroll) {
    float y = content.y - n.scroll.display_offset();
    float total = 0;
    for (const Node& c : n.children) {
      auto s = measure_node(c, content.w, m);
      float h = c.style.height >= 0 ? c.style.height : s.second;
      layout_tree(c, {content.x + c.style.margin.left,
                      y + c.style.margin.top,
                      std::max(0.0f, content.w - c.style.margin.horizontal()),
                      h},
                  m, out);
      float adv = h + c.style.margin.vertical() + n.gap;
      y += adv;
      total += adv;
    }
    if (!n.children.empty()) total -= n.gap;
    out[n.id].overflow = overflow_info(content.w, total, content.w, content.h);
    return;
  }
  // Box / leaf: anchored children placed by anchor point, others
  // stacked from content top-left at intrinsic size.
  float stack_y = content.y;
  for (const Node& c : n.children) {
    auto s = measure_node(c, content.w, m);
    UiRect r;
    if (c.use_anchor) {
      r = place_anchored(content, s.first, s.second, c.anchor,
                         c.anchor_offset_x, c.anchor_offset_y, c.safe_insets);
    } else {
      r = {content.x + c.style.margin.left, stack_y + c.style.margin.top,
           s.first, s.second};
      stack_y += s.second + c.style.margin.vertical() + n.gap;
    }
    layout_tree(c, r, m, out);
  }
}

// ------------------------------------------------------------ draw commands
enum class DrawKind { Rect, RoundedRect, Text, Image, ClipPush, ClipPop };
struct DrawCmd {
  DrawKind kind = DrawKind::Rect;
  UiRect rect{};
  UiColor color{1, 1, 1, 1};
  float corner_radius = 0;
  float border_width = 0;  // >0: outline only
  std::string text;        // single measured line (Text kind)
  float font_size = 16;
  std::string image_id;
};

inline UiColor with_alpha(UiColor c, float a) { c.a = a; return c; }

inline void generate_draw_list(const Node& n, const LayoutMap& layout,
                               const TextMeasurer& m,
                               const l10n::AccessibilitySettings& a11y,
                               std::vector<DrawCmd>& out,
                               bool focus_visible = true) {
  (void)a11y;  // subtitle/flash values applied by builders/helpers
  auto it = layout.find(n.id);
  if (it == layout.end()) return;
  const LayoutBox& box = it->second;
  UiRect r = box.border;
  auto push_rect = [&](UiRect rr, UiColor c, float radius = 0,
                       float border_w = 0) {
    if (c.a <= 0 || rr.w <= 0 || rr.h <= 0) return;
    DrawCmd cmd;
    cmd.kind = radius > 0 ? DrawKind::RoundedRect : DrawKind::Rect;
    cmd.rect = rr;
    cmd.color = c;
    cmd.corner_radius = radius;
    cmd.border_width = border_w;
    out.push_back(std::move(cmd));
  };
  // Widget-specific surfaces first.
  switch (n.kind) {
    case NodeKind::Button: {
      UiColor base = n.style.background.a > 0
                         ? n.style.background
                         : UiColor{0.16f, 0.18f, 0.22f, 1};
      switch (n.button.visual()) {
        case ButtonVisual::Disabled: base = with_alpha(base, 0.4f); break;
        case ButtonVisual::Pressed:
          base = {base.r * 0.7f, base.g * 0.7f, base.b * 0.7f, base.a};
          break;
        case ButtonVisual::Hover:
        case ButtonVisual::Focused:
          base = {std::min(1.0f, base.r * 1.35f + 0.05f),
                  std::min(1.0f, base.g * 1.35f + 0.05f),
                  std::min(1.0f, base.b * 1.35f + 0.05f), base.a};
          break;
        case ButtonVisual::Normal: break;
      }
      push_rect(r, base, n.style.corner_radius);
      break;
    }
    case NodeKind::Slider: {
      float track_h = 6;
      UiRect track{r.x, r.center_y() - track_h * 0.5f, r.w, track_h};
      push_rect(track, {0.25f, 0.27f, 0.32f, 1}, 3);
      float t = n.slider.normalized();
      push_rect({track.x, track.y, track.w * t, track_h},
                {0.35f, 0.65f, 1.0f, n.slider.enabled ? 1.0f : 0.4f}, 3);
      float thumb = 18;
      push_rect({r.x + t * r.w - thumb * 0.5f, r.center_y() - thumb * 0.5f,
                 thumb, thumb},
                {0.92f, 0.94f, 0.97f, n.slider.enabled ? 1.0f : 0.4f}, 9);
      break;
    }
    case NodeKind::Toggle: {
      UiColor track = n.toggle.on ? UiColor{0.25f, 0.7f, 0.4f, 1}
                                  : UiColor{0.3f, 0.32f, 0.36f, 1};
      if (!n.toggle.enabled) track = with_alpha(track, 0.4f);
      push_rect(r, track, r.h * 0.5f);
      float knob = r.h - 6;
      float kx = n.toggle.on ? r.x + r.w - knob - 3 : r.x + 3;
      push_rect({kx, r.y + 3, knob, knob}, {0.95f, 0.96f, 0.98f, 1},
                knob * 0.5f);
      break;
    }
    case NodeKind::TextInput: {
      push_rect(r, n.style.background.a > 0 ? n.style.background
                                             : UiColor{0.1f, 0.11f, 0.13f, 1},
                n.style.corner_radius);
      break;
    }
    case NodeKind::Image: {
      DrawCmd cmd;
      cmd.kind = DrawKind::Image;
      cmd.rect = r;
      cmd.image_id = n.image_id;
      out.push_back(std::move(cmd));
      break;
    }
    default:
      push_rect(r, n.style.background, n.style.corner_radius);
      break;
  }
  if (n.style.border > 0 && n.style.border_color.a > 0)
    push_rect(r, n.style.border_color, n.style.corner_radius, n.style.border);
  // Text content (wrapped lines as separate measured commands).
  if (n.kind == NodeKind::Text || n.kind == NodeKind::Button ||
      n.kind == NodeKind::TextInput) {
    std::string t = n.kind == NodeKind::TextInput ? n.input.display_text()
                                                  : n.text;
    auto lines = wrap_text(t, m, n.font_size, box.content.w, n.text_align);
    if (lines) {
      float lh = n.font_size * m.line_height_factor;
      float total_h = lh * static_cast<float>(lines->size());
      float y = box.content.y +
                std::max(0.0f, (box.content.h - total_h) * 0.5f);
      for (const WrappedLine& line : *lines) {
        if (!line.text.empty()) {
          DrawCmd cmd;
          cmd.kind = DrawKind::Text;
          cmd.rect = {box.content.x + line.x_offset, y, line.width, lh};
          cmd.color = n.text_color;
          cmd.text = line.text;
          cmd.font_size = n.font_size;
          out.push_back(std::move(cmd));
        }
        y += lh;
      }
    }
    if (n.kind == NodeKind::TextInput && n.input.focused) {
      std::string before = n.input.value.substr(0, n.input.cursor);
      float cx = box.content.x +
                 measure_text(before, m, n.font_size).value_or(0);
      push_rect({cx, box.content.y + 2, 2,
                 std::max(0.0f, box.content.h - 4)},
                {0.9f, 0.92f, 0.95f, 1});
    }
  }
  // Children (scroll clips).
  if (n.kind == NodeKind::Scroll) {
    DrawCmd clip;
    clip.kind = DrawKind::ClipPush;
    clip.rect = box.content;
    out.push_back(clip);
    for (const Node& c : n.children) generate_draw_list(c, layout, m, a11y, out, focus_visible);
    DrawCmd pop;
    pop.kind = DrawKind::ClipPop;
    out.push_back(pop);
  } else {
    for (const Node& c : n.children) generate_draw_list(c, layout, m, a11y, out, focus_visible);
  }
  // Focus ring last, only when the a11y setting asks for it.
  if (n.focused() && focus_visible) {
    push_rect({r.x - 2, r.y - 2, r.w + 4, r.h + 4},
              {0.45f, 0.75f, 1.0f, 1}, n.style.corner_radius + 2, 2);
  }
}

// Deterministic text snapshot of a draw list (tests / diffing).
inline std::string serialize_draw_list(const std::vector<DrawCmd>& cmds) {
  std::string s;
  char buf[256];
  for (const DrawCmd& c : cmds) {
    const char* kind = c.kind == DrawKind::Rect      ? "rect"
                       : c.kind == DrawKind::RoundedRect ? "rrect"
                       : c.kind == DrawKind::Text    ? "text"
                       : c.kind == DrawKind::Image   ? "image"
                       : c.kind == DrawKind::ClipPush ? "clip+"
                                                      : "clip-";
    std::snprintf(buf, sizeof(buf),
                  "%s %.2f %.2f %.2f %.2f rgba(%.3f,%.3f,%.3f,%.3f) r=%.1f "
                  "bw=%.1f fs=%.1f",
                  kind, c.rect.x, c.rect.y, c.rect.w, c.rect.h, c.color.r,
                  c.color.g, c.color.b, c.color.a, c.corner_radius,
                  c.border_width, c.font_size);
    s += buf;
    if (!c.text.empty()) s += " \"" + c.text + "\"";
    if (!c.image_id.empty()) s += " img=" + c.image_id;
    s += "\n";
  }
  return s;
}

// ------------------------------------------------------------ semantic tree
// Data export for accessibility tooling. NOT screen-reader support:
// no platform accessibility API is wired (M7 caliber).
struct SemanticNode {
  std::string role;   // button/slider/switch/textbox/text/image/group/list
  std::string label;
  std::string value_text;
  UiRect rect{};
  bool enabled = true;
  bool focused = false;
  std::vector<SemanticNode> children;
};

inline SemanticNode build_semantic_tree(const Node& n,
                                        const LayoutMap& layout) {
  SemanticNode s;
  switch (n.kind) {
    case NodeKind::Button: s.role = "button"; break;
    case NodeKind::Slider: s.role = "slider"; break;
    case NodeKind::Toggle: s.role = "switch"; break;
    case NodeKind::TextInput: s.role = "textbox"; break;
    case NodeKind::Text: s.role = "text"; break;
    case NodeKind::Image: s.role = "image"; break;
    case NodeKind::Scroll: s.role = "list"; break;
    default: s.role = "group"; break;
  }
  s.label = !n.a11y_label.empty() ? n.a11y_label
            : !n.text.empty()     ? n.text
                                  : n.id;
  if (n.kind == NodeKind::Slider) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.0f%%", n.slider.normalized() * 100);
    s.value_text = buf;
  } else if (n.kind == NodeKind::Toggle) {
    s.value_text = n.toggle.on ? "on" : "off";
  } else if (n.kind == NodeKind::TextInput) {
    s.value_text = n.input.value;
  }
  auto it = layout.find(n.id);
  if (it != layout.end()) s.rect = it->second.border;
  s.enabled = n.enabled();
  s.focused = n.focused();
  for (const Node& c : n.children)
    s.children.push_back(build_semantic_tree(c, layout));
  return s;
}

// Flash alpha honoring reduce_flashing (a11y): capped intensity.
inline float flash_alpha(float requested,
                         const l10n::AccessibilitySettings& a11y) {
  float a = clampf(requested, 0, 1);
  if (a11y.reduce_flashing) a = std::min(a, a11y.flash_intensity_cap);
  return a;
}

// ------------------------------------------------------------ HUD example
// Data-layer example (not formal game UI): health bar bottom-left,
// 9-slot hotbar bottom-center, subtitle bar above it honoring a11y
// subtitle scale/background opacity, minimap placeholder top-right.
inline Node build_hud_example(float viewport_w, float viewport_h,
                              float health01, int selected_slot,
                              const std::string& subtitle,
                              const l10n::AccessibilitySettings& a11y,
                              Edges safe_insets = {}) {
  Node root;
  root.id = "hud_root";
  root.kind = NodeKind::Box;
  root.style.width = viewport_w;
  root.style.height = viewport_h;

  Node health_bg;
  health_bg.id = "health_bg";
  health_bg.kind = NodeKind::Box;
  health_bg.use_anchor = true;
  health_bg.anchor = AnchorPoint::BottomLeft;
  health_bg.anchor_offset_x = 24;
  health_bg.anchor_offset_y = -24;
  health_bg.safe_insets = safe_insets;
  health_bg.style.width = 260;
  health_bg.style.height = 18;
  health_bg.style.background = {0.05f, 0.06f, 0.07f, 0.75f};
  health_bg.style.corner_radius = 4;
  health_bg.a11y_label = "health";
  Node health_fill;
  health_fill.id = "health_fill";
  health_fill.kind = NodeKind::Box;
  health_fill.style.width = 260 * clampf(health01, 0, 1);
  health_fill.style.height = 18;
  health_fill.style.background = health01 > 0.3f
                                     ? UiColor{0.35f, 0.8f, 0.45f, 1}
                                     : UiColor{0.85f, 0.3f, 0.25f, 1};
  health_fill.style.corner_radius = 4;
  health_bg.children.push_back(health_fill);
  root.children.push_back(health_bg);

  Node hotbar;
  hotbar.id = "hotbar";
  hotbar.kind = NodeKind::FlexRow;
  hotbar.use_anchor = true;
  hotbar.anchor = AnchorPoint::BottomCenter;
  hotbar.anchor_offset_y = -20;
  hotbar.safe_insets = safe_insets;
  hotbar.gap = 6;
  hotbar.align = AlignCross::Center;
  for (int i = 0; i < 9; ++i) {
    Node slot;
    slot.id = "slot_" + std::to_string(i);
    slot.kind = NodeKind::Box;
    slot.style.width = 48;
    slot.style.height = 48;
    slot.style.background = {0.08f, 0.09f, 0.11f, 0.8f};
    slot.style.corner_radius = 6;
    slot.style.border = i == selected_slot ? 3.0f : 1.0f;
    slot.style.border_color = i == selected_slot
                                  ? UiColor{0.95f, 0.85f, 0.4f, 1}
                                  : UiColor{0.45f, 0.48f, 0.52f, 1};
    slot.a11y_label = "hotbar slot " + std::to_string(i + 1);
    hotbar.children.push_back(slot);
  }
  root.children.push_back(hotbar);

  if (!subtitle.empty() && a11y.subtitles) {
    Node sub;
    sub.id = "subtitle";
    sub.kind = NodeKind::Text;
    sub.use_anchor = true;
    sub.anchor = AnchorPoint::BottomCenter;
    sub.anchor_offset_y = -84;
    sub.safe_insets = safe_insets;
    sub.text = subtitle;
    sub.font_size = 20 * a11y.subtitle_scale;
    sub.text_align = TextAlignX::Center;
    sub.text_color = {1, 1, 1, 1};
    sub.style.width = std::min(760.0f, viewport_w * 0.8f);
    sub.style.padding = Edges::xy(14, 8);
    sub.style.background = {0, 0, 0, a11y.subtitle_bg_opacity};
    sub.style.corner_radius = 6;
    root.children.push_back(sub);
  }

  Node minimap;
  minimap.id = "minimap";
  minimap.kind = NodeKind::Image;
  minimap.use_anchor = true;
  minimap.anchor = AnchorPoint::TopRight;
  minimap.anchor_offset_x = -20;
  minimap.anchor_offset_y = 20;
  minimap.safe_insets = safe_insets;
  minimap.style.width = 160;
  minimap.style.height = 160;
  minimap.image_id = "minimap_placeholder";
  minimap.a11y_label = "minimap";
  root.children.push_back(minimap);
  return root;
}

// ------------------------------------------------- software raster evidence
// Minimal CPU rasterizer for draw commands (evidence/debug only).
// Text is drawn as measured-width bars, NOT glyphs; images as a
// checker placeholder. Rounded corners cut by circle test.
struct RgbImage {
  int width = 0, height = 0;
  std::vector<std::uint8_t> rgb;  // sRGB-ish bytes, row-major
  std::uint64_t fnv1a() const {
    std::uint64_t h = 1469598103934665603ull;
    for (std::uint8_t b : rgb) { h ^= b; h *= 1099511628211ull; }
    return h;
  }
};

inline RgbImage rasterize_draw_list(const std::vector<DrawCmd>& cmds, int w,
                                    int h, UiColor background) {
  RgbImage img;
  img.width = w;
  img.height = h;
  img.rgb.assign(static_cast<std::size_t>(w) * h * 3, 0);
  auto blend = [&](int x, int y, UiColor c) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    std::size_t i = (static_cast<std::size_t>(y) * w + x) * 3;
    float a = clampf(c.a, 0, 1);
    img.rgb[i] = static_cast<std::uint8_t>(
        img.rgb[i] * (1 - a) + clampf(c.r, 0, 1) * 255 * a);
    img.rgb[i + 1] = static_cast<std::uint8_t>(
        img.rgb[i + 1] * (1 - a) + clampf(c.g, 0, 1) * 255 * a);
    img.rgb[i + 2] = static_cast<std::uint8_t>(
        img.rgb[i + 2] * (1 - a) + clampf(c.b, 0, 1) * 255 * a);
  };
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) blend(x, y, with_alpha(background, 1));
  std::vector<UiRect> clips{{0, 0, static_cast<float>(w),
                             static_cast<float>(h)}};
  auto in_clip = [&](int x, int y) {
    const UiRect& c = clips.back();
    return x >= c.x && y >= c.y && x < c.x + c.w && y < c.y + c.h;
  };
  for (const DrawCmd& cmd : cmds) {
    if (cmd.kind == DrawKind::ClipPush) {
      UiRect prev = clips.back();
      float x0 = std::max(prev.x, cmd.rect.x), y0 = std::max(prev.y, cmd.rect.y);
      float x1 = std::min(prev.x + prev.w, cmd.rect.x + cmd.rect.w);
      float y1 = std::min(prev.y + prev.h, cmd.rect.y + cmd.rect.h);
      clips.push_back({x0, y0, std::max(0.0f, x1 - x0),
                       std::max(0.0f, y1 - y0)});
      continue;
    }
    if (cmd.kind == DrawKind::ClipPop) {
      if (clips.size() > 1) clips.pop_back();
      continue;
    }
    UiRect r = cmd.rect;
    if (cmd.kind == DrawKind::Text) {
      // Measured-width bar standing in for glyphs (not real text).
      float bh = cmd.font_size * 0.55f;
      r = {cmd.rect.x, cmd.rect.y + (cmd.rect.h - bh) * 0.5f, cmd.rect.w, bh};
    }
    int x0 = static_cast<int>(std::floor(r.x));
    int y0 = static_cast<int>(std::floor(r.y));
    int x1 = static_cast<int>(std::ceil(r.x + r.w));
    int y1 = static_cast<int>(std::ceil(r.y + r.h));
    float radius = cmd.kind == DrawKind::RoundedRect ? cmd.corner_radius : 0;
    for (int y = y0; y < y1; ++y) {
      for (int x = x0; x < x1; ++x) {
        if (!in_clip(x, y)) continue;
        float px = x + 0.5f, py = y + 0.5f;
        if (px < r.x || py < r.y || px >= r.x + r.w || py >= r.y + r.h)
          continue;
        if (radius > 0) {
          float cx = clampf(px, r.x + radius, r.x + r.w - radius);
          float cy = clampf(py, r.y + radius, r.y + r.h - radius);
          float dx = px - cx, dy = py - cy;
          if (dx * dx + dy * dy > radius * radius) continue;
        }
        if (cmd.border_width > 0) {
          float bw = cmd.border_width;
          bool inner = px >= r.x + bw && py >= r.y + bw &&
                       px < r.x + r.w - bw && py < r.y + r.h - bw;
          if (inner) continue;
        }
        UiColor c = cmd.color;
        if (cmd.kind == DrawKind::Image) {
          bool dark = ((x / 16) + (y / 16)) % 2 == 0;
          c = dark ? UiColor{0.16f, 0.22f, 0.3f, 1}
                   : UiColor{0.24f, 0.34f, 0.44f, 1};
        }
        blend(x, y, c);
      }
    }
  }
  return img;
}

}  // namespace wf::ui
