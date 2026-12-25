// WEFTFORGE complex debug draw implementation (WF-M6-018).
// Excluded from Shipping builds (CMake WF_SHIPPING); the
// header provides inline no-ops there.

#include "weftforge/render/debug_draw.h"

#include <algorithm>
#include <cmath>

namespace wf::render {
namespace {

DebugVertex make_vertex(Vec3 p, Vec4 c) {
  DebugVertex v;
  v.position[0] = p.x;
  v.position[1] = p.y;
  v.position[2] = p.z;
  v.color[0] = c.x;
  v.color[1] = c.y;
  v.color[2] = c.z;
  v.color[3] = c.w;
  return v;
}

void push_line(std::vector<DebugVertex>& out, Vec3 a, Vec3 b, Vec4 c) {
  out.push_back(make_vertex(a, c));
  out.push_back(make_vertex(b, c));
}

// 3x5 pixel font: 5 rows of 3 bits per glyph (bit 2 =
// left pixel, row 0 = top). Uppercase letters, digits and
// common punctuation; anything else maps to '?'.
struct GlyphDef {
  char ch;
  std::uint8_t rows[5];
};
constexpr GlyphDef kGlyphs[] = {
    {' ', {0, 0, 0, 0, 0}}, {'A', {2, 5, 7, 5, 5}}, {'B', {6, 5, 6, 5, 6}},
    {'C', {3, 4, 4, 4, 3}}, {'D', {6, 5, 5, 5, 6}}, {'E', {7, 4, 6, 4, 7}},
    {'F', {7, 4, 6, 4, 4}}, {'G', {3, 4, 5, 5, 3}}, {'H', {5, 5, 7, 5, 5}},
    {'I', {7, 2, 2, 2, 7}}, {'J', {1, 1, 1, 5, 2}}, {'K', {5, 6, 4, 6, 5}},
    {'L', {4, 4, 4, 4, 7}}, {'M', {5, 7, 7, 5, 5}}, {'N', {5, 7, 7, 7, 5}},
    {'O', {2, 5, 5, 5, 2}}, {'P', {6, 5, 6, 4, 4}}, {'Q', {2, 5, 5, 6, 3}},
    {'R', {6, 5, 6, 5, 5}}, {'S', {3, 4, 2, 1, 6}}, {'T', {7, 2, 2, 2, 2}},
    {'U', {5, 5, 5, 5, 7}}, {'V', {5, 5, 5, 5, 2}}, {'W', {5, 5, 5, 5, 2}},
    {'X', {5, 5, 2, 5, 5}}, {'Y', {5, 5, 2, 2, 2}}, {'Z', {7, 1, 2, 4, 7}},
    {'0', {7, 5, 5, 5, 7}}, {'1', {2, 6, 2, 2, 7}}, {'2', {6, 1, 2, 4, 7}},
    {'3', {6, 1, 2, 1, 6}}, {'4', {5, 5, 7, 1, 1}}, {'5', {7, 4, 6, 1, 6}},
    {'6', {3, 4, 6, 5, 2}}, {'7', {7, 1, 2, 2, 2}}, {'8', {2, 5, 2, 5, 2}},
    {'9', {2, 5, 3, 1, 6}}, {'.', {0, 0, 0, 0, 2}}, {',', {0, 0, 0, 2, 4}},
    {':', {0, 2, 0, 2, 0}}, {';', {0, 2, 0, 2, 4}}, {'!', {2, 2, 2, 0, 2}},
    {'?', {6, 1, 2, 0, 2}}, {'+', {0, 2, 7, 2, 0}}, {'-', {0, 0, 7, 0, 0}},
    {'*', {5, 2, 5, 0, 0}}, {'/', {1, 1, 2, 4, 4}}, {'(', {1, 2, 2, 2, 1}},
    {')', {4, 2, 2, 2, 4}}, {'[', {3, 2, 2, 2, 3}}, {']', {6, 2, 2, 2, 6}},
    {'<', {1, 2, 4, 2, 1}}, {'>', {4, 2, 1, 2, 4}}, {'=', {0, 7, 0, 7, 0}},
    {'_', {0, 0, 0, 0, 7}}, {'%', {5, 1, 2, 4, 5}}, {'#', {5, 7, 5, 7, 5}},
};

const GlyphDef& glyph_def(char c) {
  if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
  for (const GlyphDef& g : kGlyphs) {
    if (g.ch == c) return g;
  }
  for (const GlyphDef& g : kGlyphs) {
    if (g.ch == '?') return g;
  }
  return kGlyphs[0];
}

}  // namespace

void DebugDrawList::set_category_enabled(DebugCategory category, bool enabled) {
  enabled_[static_cast<std::uint32_t>(category)] = enabled;
}

bool DebugDrawList::category_enabled(DebugCategory category) const {
  return enabled_[static_cast<std::uint32_t>(category)];
}

void DebugDrawList::begin_frame(double now_seconds) {
  now_ = now_seconds;
  frame_primitives_.clear();
  persistent_primitives_.erase(
      std::remove_if(persistent_primitives_.begin(), persistent_primitives_.end(),
                     [now_seconds](const Primitive& p) { return p.expiry <= now_seconds; }),
      persistent_primitives_.end());
}

void DebugDrawList::add_primitive(Primitive primitive) {
  if (primitive.expiry < 0.0) {
    frame_primitives_.push_back(std::move(primitive));
  } else {
    persistent_primitives_.push_back(std::move(primitive));
  }
}

void DebugDrawList::line(Vec3 a, Vec3 b, Vec4 color, DebugCategory category,
                         DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  push_line(p.lines, a, b, color);
  add_primitive(std::move(p));
}

DebugDrawList::Primitive DebugDrawList::make_box(Vec3 center, Vec3 half_extents,
                                                 Vec4 color, DebugCategory category,
                                                 DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  Vec3 c[8];
  for (int i = 0; i < 8; ++i) {
    c[i] = {center.x + ((i & 1) ? half_extents.x : -half_extents.x),
            center.y + ((i & 2) ? half_extents.y : -half_extents.y),
            center.z + ((i & 4) ? half_extents.z : -half_extents.z)};
  }
  static constexpr int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
                                        {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  for (const auto& e : kEdges) push_line(p.lines, c[e[0]], c[e[1]], color);
  return p;
}

DebugDrawList::Primitive DebugDrawList::make_box_transformed(const Mat4& transform,
                                                             Vec3 half_extents,
                                                             Vec4 color,
                                                             DebugCategory category,
                                                             DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  Vec3 c[8];
  for (int i = 0; i < 8; ++i) {
    const Vec3 local{(i & 1) ? half_extents.x : -half_extents.x,
                     (i & 2) ? half_extents.y : -half_extents.y,
                     (i & 4) ? half_extents.z : -half_extents.z};
    c[i] = transform.transform_point(local);
  }
  static constexpr int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3},
                                        {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  for (const auto& e : kEdges) push_line(p.lines, c[e[0]], c[e[1]], color);
  return p;
}

void DebugDrawList::box(Vec3 center, Vec3 half_extents, Vec4 color,
                        DebugCategory category, DebugDepthMode depth) {
  add_primitive(make_box(center, half_extents, color, category, depth));
}

void DebugDrawList::box_transformed(const Mat4& transform, Vec3 half_extents, Vec4 color,
                                    DebugCategory category, DebugDepthMode depth) {
  add_primitive(make_box_transformed(transform, half_extents, color, category, depth));
}

void DebugDrawList::sphere(Vec3 center, float radius, Vec4 color, std::uint32_t segments,
                           DebugCategory category, DebugDepthMode depth) {
  segments = std::clamp(segments, 4u, 128u);
  Primitive p;
  p.category = category;
  p.depth = depth;
  constexpr float kTwoPi = 6.283185307179586f;
  for (int plane = 0; plane < 3; ++plane) {
    for (std::uint32_t i = 0; i < segments; ++i) {
      const float a0 = kTwoPi * static_cast<float>(i) / segments;
      const float a1 = kTwoPi * static_cast<float>(i + 1) / segments;
      auto point = [&](float a) {
        const float c = std::cos(a) * radius;
        const float s = std::sin(a) * radius;
        if (plane == 0) return Vec3{center.x + c, center.y + s, center.z};
        if (plane == 1) return Vec3{center.x + c, center.y, center.z + s};
        return Vec3{center.x, center.y + c, center.z + s};
      };
      push_line(p.lines, point(a0), point(a1), color);
    }
  }
  add_primitive(std::move(p));
}

void DebugDrawList::cross(Vec3 center, float size, Vec4 color, DebugCategory category,
                          DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  push_line(p.lines, center - Vec3{size, 0, 0}, center + Vec3{size, 0, 0}, color);
  push_line(p.lines, center - Vec3{0, size, 0}, center + Vec3{0, size, 0}, color);
  push_line(p.lines, center - Vec3{0, 0, size}, center + Vec3{0, 0, size}, color);
  add_primitive(std::move(p));
}

void DebugDrawList::arrow(Vec3 from, Vec3 to, Vec4 color, DebugCategory category,
                          DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  push_line(p.lines, from, to, color);
  const Vec3 dir = (to - from).normalized();
  const float head = std::min(0.25f, (to - from).length() * 0.25f);
  Vec3 side = dir.cross(Vec3{0, 1, 0});
  if (side.length() < 1e-6f) side = dir.cross(Vec3{1, 0, 0});
  side = side.normalized();
  const Vec3 back = to - dir * head;
  push_line(p.lines, to, back + side * head * 0.5f, color);
  push_line(p.lines, to, back - side * head * 0.5f, color);
  add_primitive(std::move(p));
}

std::uint32_t DebugDrawList::text_pixel_count(std::string_view text) {
  std::uint32_t count = 0;
  for (char c : text) {
    for (std::uint8_t row : glyph_def(c).rows) {
      count += (row & 1u) + ((row >> 1) & 1u) + ((row >> 2) & 1u);
    }
  }
  return count;
}

float DebugDrawList::text_width(float world_height, std::string_view text) {
  if (text.empty()) return 0.0f;
  const float pixel = world_height / 5.0f;
  return pixel * (4.0f * static_cast<float>(text.size()) - 1.0f);
}

void DebugDrawList::text(Vec3 anchor, float world_height, std::string_view text,
                         Vec4 color, Vec3 right, Vec3 up, DebugCategory category,
                         DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  const float pixel = world_height / 5.0f;
  const Vec3 r = right.normalized() * pixel;
  const Vec3 u = up.normalized() * pixel;
  float cursor = 0.0f;
  for (char ch : text) {
    const GlyphDef& glyph = glyph_def(ch);
    for (int row = 0; row < 5; ++row) {
      for (int col = 0; col < 3; ++col) {
        if (((glyph.rows[row] >> (2 - col)) & 1u) == 0) continue;
        const Vec3 base = anchor + r * (cursor + static_cast<float>(col)) +
                          u * static_cast<float>(4 - row);
        const Vec3 p00 = base;
        const Vec3 p10 = base + r;
        const Vec3 p01 = base + u;
        const Vec3 p11 = base + r + u;
        p.tris.push_back(make_vertex(p00, color));
        p.tris.push_back(make_vertex(p10, color));
        p.tris.push_back(make_vertex(p11, color));
        p.tris.push_back(make_vertex(p00, color));
        p.tris.push_back(make_vertex(p11, color));
        p.tris.push_back(make_vertex(p01, color));
      }
    }
    cursor += 4.0f;
  }
  add_primitive(std::move(p));
}

void DebugDrawList::persistent_line(Vec3 a, Vec3 b, Vec4 color, double duration_seconds,
                                    DebugCategory category, DebugDepthMode depth) {
  Primitive p;
  p.category = category;
  p.depth = depth;
  p.expiry = now_ + duration_seconds;
  push_line(p.lines, a, b, color);
  add_primitive(std::move(p));
}

void DebugDrawList::persistent_box(Vec3 center, Vec3 half_extents, Vec4 color,
                                   double duration_seconds, DebugCategory category,
                                   DebugDepthMode depth) {
  Primitive p = make_box(center, half_extents, color, category, depth);
  p.expiry = now_ + duration_seconds;
  add_primitive(std::move(p));
}

std::vector<DebugBatch> DebugDrawList::build_batches() const {
  std::vector<DebugBatch> batches;
  auto find_batch = [&](DebugCategory category, DebugDepthMode depth) -> DebugBatch& {
    for (DebugBatch& b : batches) {
      if (b.category == category && b.depth_mode == depth) return b;
    }
    batches.push_back(DebugBatch{});
    batches.back().category = category;
    batches.back().depth_mode = depth;
    return batches.back();
  };
  auto consume = [&](const Primitive& prim) {
    if (!enabled_[static_cast<std::uint32_t>(prim.category)]) return;
    DebugBatch& batch = find_batch(prim.category, prim.depth);
    const std::size_t line_room =
        batch.line_vertices.size() < vertex_cap_
            ? vertex_cap_ - batch.line_vertices.size()
            : 0;
    const std::size_t tri_room =
        batch.tri_vertices.size() < vertex_cap_ ? vertex_cap_ - batch.tri_vertices.size()
                                                : 0;
    if (prim.lines.size() > line_room || prim.tris.size() > tri_room) {
      ++batch.dropped_primitives;
      batch.dropped_vertices +=
          static_cast<std::uint32_t>(prim.lines.size() + prim.tris.size());
      return;
    }
    batch.line_vertices.insert(batch.line_vertices.end(), prim.lines.begin(),
                               prim.lines.end());
    batch.tri_vertices.insert(batch.tri_vertices.end(), prim.tris.begin(), prim.tris.end());
  };
  for (const Primitive& prim : frame_primitives_) consume(prim);
  for (const Primitive& prim : persistent_primitives_) consume(prim);
  batches.erase(std::remove_if(batches.begin(), batches.end(),
                               [](const DebugBatch& b) {
                                 return b.line_vertices.empty() && b.tri_vertices.empty() &&
                                        b.dropped_primitives == 0;
                               }),
                batches.end());
  return batches;
}

DebugDrawStats DebugDrawList::stats() const {
  DebugDrawStats stats;
  stats.persistent_primitives = static_cast<std::uint32_t>(persistent_primitives_.size());
  for (const DebugBatch& batch : build_batches()) {
    ++stats.batch_count;
    stats.line_vertices += static_cast<std::uint32_t>(batch.line_vertices.size());
    stats.tri_vertices += static_cast<std::uint32_t>(batch.tri_vertices.size());
    stats.dropped_primitives += batch.dropped_primitives;
    stats.dropped_vertices += batch.dropped_vertices;
  }
  return stats;
}

}  // namespace wf::render
