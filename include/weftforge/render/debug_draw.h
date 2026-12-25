#pragma once

// WEFTFORGE complex debug draw (M6 stage 5 / WF-M6-018).
//
// Immediate-mode world-space debug geometry: lines, wire
// boxes/spheres, crosses, arrows and camera-facing text
// labels, batched per (category, depth mode) with hard
// vertex caps and named overflow counters. Categories can
// be toggled; disabled categories produce zero vertices and
// zero GPU work. Primitives are per-frame by default;
// persistent primitives carry an expiry time and are
// removed deterministically.
//
// Shipping zero-cost: under WF_SHIPPING this header
// provides an inline no-op DebugDrawList with the same API
// and debug_draw.cpp is excluded from the graphics library
// (CMake). Proof: shipping build + symbol audit (no
// wf::render::DebugDraw symbols), gate G10 in
// docs/design/M6_STAGE5_LIGHTFX_DEBUGDRAW.md.

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "weftforge/core/math.h"

namespace wf::render {

enum class DebugCategory : std::uint32_t {
  Physics = 0,
  World,
  Render,
  LightFx,
  Gameplay,
  Custom0,
  Custom1,
  Custom2,
  Custom3,
  Count,
};
inline constexpr std::uint32_t kDebugCategoryCount =
    static_cast<std::uint32_t>(DebugCategory::Count);

enum class DebugDepthMode {
  DepthTested,  // LessOrEqual vs prepass depth, no depth write
  Overlay,      // always on top
};

struct DebugVertex {
  float position[3] = {0.0f, 0.0f, 0.0f};
  float color[4] = {1.0f, 1.0f, 1.0f, 1.0f};
};
static_assert(sizeof(DebugVertex) == 28, "DebugVertex layout");

struct DebugBatch {
  DebugCategory category = DebugCategory::Render;
  DebugDepthMode depth_mode = DebugDepthMode::DepthTested;
  std::vector<DebugVertex> line_vertices;  // LineList pairs
  std::vector<DebugVertex> tri_vertices;   // TriangleList (text quads)
  std::uint32_t dropped_primitives = 0;    // cap overflow (named)
  std::uint32_t dropped_vertices = 0;
};

struct DebugDrawStats {
  std::uint32_t batch_count = 0;
  std::uint32_t line_vertices = 0;
  std::uint32_t tri_vertices = 0;
  std::uint32_t dropped_primitives = 0;
  std::uint32_t dropped_vertices = 0;
  std::uint32_t persistent_primitives = 0;
};

#ifndef WF_SHIPPING

class DebugDrawList {
 public:
  static constexpr std::uint32_t kDefaultVertexCap = 65536;

  void set_category_enabled(DebugCategory category, bool enabled);
  bool category_enabled(DebugCategory category) const;
  void set_vertex_cap(std::uint32_t vertices_per_batch) {
    vertex_cap_ = vertices_per_batch;
  }
  std::uint32_t vertex_cap() const { return vertex_cap_; }

  // Starts a frame at time `now_seconds`: clears per-frame
  // primitives and removes expired persistent ones.
  void begin_frame(double now_seconds);
  double now() const { return now_; }

  // Per-frame primitives.
  void line(Vec3 a, Vec3 b, Vec4 color, DebugCategory category = DebugCategory::Render,
            DebugDepthMode depth = DebugDepthMode::DepthTested);
  void box(Vec3 center, Vec3 half_extents, Vec4 color,
           DebugCategory category = DebugCategory::Render,
           DebugDepthMode depth = DebugDepthMode::DepthTested);
  void box_transformed(const Mat4& transform, Vec3 half_extents, Vec4 color,
                       DebugCategory category = DebugCategory::Render,
                       DebugDepthMode depth = DebugDepthMode::DepthTested);
  // Wire sphere: 3 great circles, `segments` per circle
  // (clamped to [4, 128]); vertices = segments * 6.
  void sphere(Vec3 center, float radius, Vec4 color, std::uint32_t segments = 24,
              DebugCategory category = DebugCategory::Render,
              DebugDepthMode depth = DebugDepthMode::DepthTested);
  void cross(Vec3 center, float size, Vec4 color,
             DebugCategory category = DebugCategory::Render,
             DebugDepthMode depth = DebugDepthMode::DepthTested);
  void arrow(Vec3 from, Vec3 to, Vec4 color,
             DebugCategory category = DebugCategory::Render,
             DebugDepthMode depth = DebugDepthMode::DepthTested);
  // Camera-facing text: glyphs are 3x5 pixel-font quads in
  // the plane spanned by `right`/`up` (unit vectors),
  // anchored at the text's lower-left. Lowercase maps to
  // uppercase; unsupported glyphs render as '?'.
  void text(Vec3 anchor, float world_height, std::string_view text, Vec4 color, Vec3 right,
            Vec3 up, DebugCategory category = DebugCategory::Render,
            DebugDepthMode depth = DebugDepthMode::DepthTested);

  // Persistent primitives: live until now + duration.
  void persistent_line(Vec3 a, Vec3 b, Vec4 color, double duration_seconds,
                       DebugCategory category = DebugCategory::Render,
                       DebugDepthMode depth = DebugDepthMode::DepthTested);
  void persistent_box(Vec3 center, Vec3 half_extents, Vec4 color, double duration_seconds,
                      DebugCategory category = DebugCategory::Render,
                      DebugDepthMode depth = DebugDepthMode::DepthTested);

  // Builds render batches: applies category toggles and
  // per-batch vertex caps (whole primitives dropped and
  // counted on overflow). Empty batches are omitted.
  std::vector<DebugBatch> build_batches() const;
  DebugDrawStats stats() const;

  // 3x5 font helpers (exposed for tests): set-pixel count
  // of a string after uppercase mapping.
  static std::uint32_t text_pixel_count(std::string_view text);
  static float text_width(float world_height, std::string_view text);

 private:
  struct Primitive {
    DebugCategory category = DebugCategory::Render;
    DebugDepthMode depth = DebugDepthMode::DepthTested;
    std::vector<DebugVertex> lines;
    std::vector<DebugVertex> tris;
    double expiry = -1.0;  // <0 = per-frame
  };
  void add_primitive(Primitive primitive);
  static Primitive make_box(Vec3 center, Vec3 half_extents, Vec4 color,
                            DebugCategory category, DebugDepthMode depth);
  static Primitive make_box_transformed(const Mat4& transform, Vec3 half_extents,
                                        Vec4 color, DebugCategory category,
                                        DebugDepthMode depth);

  bool enabled_[kDebugCategoryCount] = {true, true, true, true, true,
                                        true, true, true, true};
  std::uint32_t vertex_cap_ = kDefaultVertexCap;
  double now_ = 0.0;
  std::vector<Primitive> frame_primitives_;
  std::vector<Primitive> persistent_primitives_;
};

#else  // WF_SHIPPING: inline no-op API, zero cost, no symbols.

class DebugDrawList {
 public:
  static constexpr std::uint32_t kDefaultVertexCap = 65536;
  void set_category_enabled(DebugCategory, bool) {}
  bool category_enabled(DebugCategory) const { return false; }
  void set_vertex_cap(std::uint32_t) {}
  std::uint32_t vertex_cap() const { return 0; }
  void begin_frame(double) {}
  double now() const { return 0.0; }
  void line(Vec3, Vec3, Vec4, DebugCategory = DebugCategory::Render,
            DebugDepthMode = DebugDepthMode::DepthTested) {}
  void box(Vec3, Vec3, Vec4, DebugCategory = DebugCategory::Render,
           DebugDepthMode = DebugDepthMode::DepthTested) {}
  void box_transformed(const Mat4&, Vec3, Vec4, DebugCategory = DebugCategory::Render,
                       DebugDepthMode = DebugDepthMode::DepthTested) {}
  void sphere(Vec3, float, Vec4, std::uint32_t = 24,
              DebugCategory = DebugCategory::Render,
              DebugDepthMode = DebugDepthMode::DepthTested) {}
  void cross(Vec3, float, Vec4, DebugCategory = DebugCategory::Render,
             DebugDepthMode = DebugDepthMode::DepthTested) {}
  void arrow(Vec3, Vec3, Vec4, DebugCategory = DebugCategory::Render,
             DebugDepthMode = DebugDepthMode::DepthTested) {}
  void text(Vec3, float, std::string_view, Vec4, Vec3, Vec3,
            DebugCategory = DebugCategory::Render,
            DebugDepthMode = DebugDepthMode::DepthTested) {}
  void persistent_line(Vec3, Vec3, Vec4, double, DebugCategory = DebugCategory::Render,
                       DebugDepthMode = DebugDepthMode::DepthTested) {}
  void persistent_box(Vec3, Vec3, Vec4, double, DebugCategory = DebugCategory::Render,
                      DebugDepthMode = DebugDepthMode::DepthTested) {}
  std::vector<DebugBatch> build_batches() const { return {}; }
  DebugDrawStats stats() const { return {}; }
  static std::uint32_t text_pixel_count(std::string_view) { return 0; }
  static float text_width(float, std::string_view) { return 0.0f; }
};

#endif

}  // namespace wf::render
