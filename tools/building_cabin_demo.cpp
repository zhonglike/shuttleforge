// Building cabin demo (2026-12-25): builds the reference
// cabin through the building data layer, prints stability,
// and renders a simplified isometric box image. Boxes are
// piece AABBs with flat colors -- NOT formal art assets,
// NOT the GPU renderer. Evidence for the data layer only.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "weftforge/framework/building.h"
#include "weftforge/render/software_render.h"

using namespace wf::build;
namespace gp = wf::gameplay;
namespace ph = wf::physics;

namespace {

struct Rgb {
  std::uint8_t r, g, b;
};

Rgb shade(Rgb c, float f) {
  auto s = [f](std::uint8_t v) {
    return static_cast<std::uint8_t>(
        std::clamp(static_cast<float>(v) * f, 0.0f, 255.0f));
  };
  return {s(c.r), s(c.g), s(c.b)};
}

Rgb kind_color(PieceKind k) {
  switch (k) {
    case PieceKind::Foundation: return {128, 118, 104};
    case PieceKind::Wall: return {176, 132, 84};
    case PieceKind::Floor: return {160, 118, 76};
    case PieceKind::Roof: return {120, 74, 52};
    case PieceKind::DoorFrame: return {150, 108, 66};
    case PieceKind::WindowFrame: return {150, 108, 66};
    case PieceKind::Stairs: return {164, 124, 80};
    case PieceKind::Pillar: return {140, 102, 62};
    case PieceKind::Beam: return {140, 102, 62};
  }
  return {200, 200, 200};
}

struct Pt {
  float x, y;
  float depth;  // larger = nearer camera
};

// Isometric projection, camera from (+x, -z) elevated:
// door (south) and window (east) faces are visible.
Pt project(wf::Vec3 p) {
  constexpr float kScale = 70.0f;
  // +x axis down-right, -z (south) axis down-left, +y up.
  // View ray direction is (1,1,-1); depth = dot(p, ray).
  return {480.0f + (p.x + p.z) * 0.8660254f * kScale,
          360.0f + (p.x - p.z) * 0.5f * kScale -
              p.y * kScale,
          p.x + p.y - p.z};
}

std::vector<float> g_depth;

void fill_triangle(wf::render::SoftImage& img, Pt a, Pt b,
                   Pt c, Rgb color) {
  const float min_x = std::min({a.x, b.x, c.x});
  const float max_x = std::max({a.x, b.x, c.x});
  const float min_y = std::min({a.y, b.y, c.y});
  const float max_y = std::max({a.y, b.y, c.y});
  const float denom =
      (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
  if (std::fabs(denom) < 1e-6f) return;
  const int x0 = std::max(0, static_cast<int>(min_x));
  const int x1 =
      std::min(img.width - 1, static_cast<int>(max_x) + 1);
  const int y0 = std::max(0, static_cast<int>(min_y));
  const int y1 =
      std::min(img.height - 1, static_cast<int>(max_y) + 1);
  for (int y = y0; y <= y1; ++y)
    for (int x = x0; x <= x1; ++x) {
      const float px = static_cast<float>(x) + 0.5f;
      const float py = static_cast<float>(y) + 0.5f;
      const float w0 =
          ((b.y - c.y) * (px - c.x) +
           (c.x - b.x) * (py - c.y)) /
          denom;
      const float w1 =
          ((c.y - a.y) * (px - c.x) +
           (a.x - c.x) * (py - c.y)) /
          denom;
      const float w2 = 1.0f - w0 - w1;
      if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
      const float depth =
          w0 * a.depth + w1 * b.depth + w2 * c.depth;
      const std::size_t di =
          static_cast<std::size_t>(y) * img.width + x;
      if (depth <= g_depth[di]) continue;
      g_depth[di] = depth;
      std::size_t i =
          (static_cast<std::size_t>(y) * img.width + x) * 3;
      img.rgb[i] = color.r;
      img.rgb[i + 1] = color.g;
      img.rgb[i + 2] = color.b;
    }
}

void fill_quad(wf::render::SoftImage& img,
               const std::array<Pt, 4>& q, Rgb color) {
  fill_triangle(img, q[0], q[1], q[2], color);
  fill_triangle(img, q[0], q[2], q[3], color);
}

wf::Vec3 rotate_yaw(wf::Vec3 v, float yaw_deg) {
  const float r = yaw_deg * 3.14159265358979323846f / 180.0f;
  const float c = std::cos(r);
  const float s = std::sin(r);
  return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}

}  // namespace

int main(int argc, char** argv) {
  const std::string out_path =
      argc > 1 ? argv[1]
               : "docs/reports/building-20261225/"
                 "cabin_isometric.png";
  PieceRegistry reg;
  if (define_default_catalog(reg) != BuildError::None)
    return 1;
  gp::ItemRegistry items;
  for (const char* id : {"wood_plank", "nail", "stone"}) {
    gp::ItemDef d;
    d.id = id;
    d.name_key = std::string("item.") + id;
    d.max_stack = 999;
    items.define(d);
  }
  gp::Inventory inv(items, gp::InventoryConfig{});
  inv.add("wood_plank", 200);
  inv.add("nail", 200);
  inv.add("stone", 200);
  const std::int32_t n = 33;
  ph::HeightfieldGrid terrain(
      wf::Vec3{-16.0f, 0.0f, -16.0f}, 1.0f, n, n,
      std::vector<float>(static_cast<std::size_t>(n * n),
                         0.0f));
  Building b(reg, BuildingConfig{});
  auto place = [&](const char* def, float x, float y, float z,
                   float yaw = 0.0f) {
    PlacementRequest r;
    r.def_id = def;
    r.position = {x, y, z};
    r.yaw_deg = yaw;
    r.mode = PlacementMode::Free;
    PlaceResult res = b.place(r, &inv, &terrain);
    if (res.error != BuildError::None) {
      std::printf("place %s failed: %s\n", def,
                  build_error_name(res.error));
      std::exit(1);
    }
    return res.piece_id;
  };
  for (float sx : {-1.0f, 1.0f})
    for (float sz : {-1.0f, 1.0f})
      place("foundation_wood", sx, 0.25f, sz);
  place("door_frame_wood", -1.0f, 1.75f, -1.9f);
  place("wall_wood", 1.0f, 1.75f, -1.9f);
  place("wall_wood", -1.0f, 1.75f, 1.9f);
  place("wall_wood", 1.0f, 1.75f, 1.9f);
  place("wall_wood", -1.9f, 1.75f, -1.0f, 90.0f);
  place("wall_wood", -1.9f, 1.75f, 1.0f, 90.0f);
  place("window_frame_wood", 1.9f, 1.75f, -1.0f, 90.0f);
  place("wall_wood", 1.9f, 1.75f, 1.0f, 90.0f);
  place("roof_wood", -1.0f, 3.075f, 0.0f);
  place("roof_wood", 1.0f, 3.075f, 0.0f);
  place("stairs_wood", -1.0f, 0.25f, -3.0f);

  StabilityReport stab = b.stability();
  std::printf(
      "cabin pieces=%zu standing=%zu stability=%.3f "
      "weakest piece %u->%u load=%.0fN capacity=%.0fN "
      "ratio=%.3f\n",
      stab.total, stab.standing, stab.score, stab.weakest_a,
      stab.weakest_b, static_cast<double>(stab.weakest_load_n),
      static_cast<double>(stab.weakest_capacity_n),
      stab.weakest_ratio);
  std::printf(
      "materials spent: wood_plank=%lld nail=%lld stone=%lld\n",
      static_cast<long long>(200 - inv.count_of("wood_plank")),
      static_cast<long long>(200 - inv.count_of("nail")),
      static_cast<long long>(200 - inv.count_of("stone")));

  wf::render::SoftImage img;
  img.width = 960;
  img.height = 720;
  img.rgb.assign(static_cast<std::size_t>(img.width) *
                     img.height * 3,
                 0);
  g_depth.assign(static_cast<std::size_t>(img.width) *
                     img.height,
                 -1e30f);
  // Sky gradient + ground plane.
  for (int y = 0; y < img.height; ++y) {
    const float t = static_cast<float>(y) / img.height;
    Rgb sky{static_cast<std::uint8_t>(168 - 40 * t),
            static_cast<std::uint8_t>(196 - 30 * t),
            static_cast<std::uint8_t>(222 - 20 * t)};
    for (int x = 0; x < img.width; ++x) {
      std::size_t i =
          (static_cast<std::size_t>(y) * img.width + x) * 3;
      img.rgb[i] = sky.r;
      img.rgb[i + 1] = sky.g;
      img.rgb[i + 2] = sky.b;
    }
  }
  fill_quad(img,
            {project({-5.5f, 0, -5.5f}), project({5.5f, 0, -5.5f}),
             project({5.5f, 0, 5.5f}), project({-5.5f, 0, 5.5f})},
            {116, 142, 92});

  // Per-face painter sort far -> near for camera at
  // (+x, -z) elevated, with back-face culling by world
  // normal. Approximate (no depth buffer), scene-specific.
  struct Face {
    std::array<Pt, 4> quad;
    Rgb color;
    float depth;
  };
  std::vector<Face> faces;
  const wf::Vec3 to_camera{0.5774f, 0.5774f, -0.5774f};
  for (const auto& [_, piece] : b.pieces()) {
    if (!piece.standing) continue;
    const PieceDef* def = reg.find(piece.def_id);
    const wf::Vec3 h{def->size.x * 0.5f, def->size.y * 0.5f,
                     def->size.z * 0.5f};
    auto world = [&](float sx, float sy, float sz) {
      return piece.position +
             rotate_yaw({sx * h.x, sy * h.y, sz * h.z},
                        piece.yaw_deg);
    };
    struct FaceDef {
      wf::Vec3 normal;
      std::array<std::array<float, 3>, 4> corners;
      float shade_f;
    };
    const FaceDef defs[6] = {
        {{0, 1, 0},
         {{{-1, 1, -1}, {1, 1, -1}, {1, 1, 1}, {-1, 1, 1}}},
         1.12f},
        {{1, 0, 0},
         {{{1, -1, -1}, {1, -1, 1}, {1, 1, 1}, {1, 1, -1}}},
         0.82f},
        {{-1, 0, 0},
         {{{-1, -1, 1}, {-1, -1, -1}, {-1, 1, -1},
           {-1, 1, 1}}},
         0.82f},
        {{0, 0, -1},
         {{{-1, -1, -1}, {1, -1, -1}, {1, 1, -1},
           {-1, 1, -1}}},
         0.94f},
        {{0, 0, 1},
         {{{1, -1, 1}, {-1, -1, 1}, {-1, 1, 1}, {1, 1, 1}}},
         0.94f},
        {{0, -1, 0},
         {{{-1, -1, 1}, {1, -1, 1}, {1, -1, -1},
           {-1, -1, -1}}},
         0.6f},
    };
    const Rgb base = kind_color(def->kind);
    for (const auto& fd : defs) {
      const wf::Vec3 n =
          rotate_yaw(fd.normal, piece.yaw_deg);
      if (n.dot(to_camera) <= 0.01f) continue;
      Face face;
      face.color = shade(base, fd.shade_f);
      wf::Vec3 centroid{};
      for (int i = 0; i < 4; ++i) {
        const wf::Vec3 w = world(fd.corners[i][0],
                                 fd.corners[i][1],
                                 fd.corners[i][2]);
        face.quad[i] = project(w);
        centroid = centroid + w * 0.25f;
      }
      face.depth =
          (centroid.x - centroid.z) + centroid.y * 0.35f;
      faces.push_back(face);
    }
    // Door opening on local -z face (south, exterior);
    // window glass on local +z face (east exterior after
    // the piece's 90-degree yaw).
    if (def->kind == PieceKind::DoorFrame ||
        def->kind == PieceKind::WindowFrame) {
      const bool door = def->kind == PieceKind::DoorFrame;
      const float zoff = door ? -h.z - 0.01f : h.z + 0.01f;
      const float fx = door ? 0.35f : 0.45f;
      const float fy0 = door ? -1.0f : -0.1f;
      const float fy1 = door ? 0.55f : 0.6f;
      Face face;
      face.color = door ? Rgb{52, 38, 26} : Rgb{140, 186, 210};
      const float xs[4] = {-fx, fx, fx, -fx};
      const float ys[4] = {fy0, fy0, fy1, fy1};
      wf::Vec3 centroid{};
      for (int i = 0; i < 4; ++i) {
        const wf::Vec3 w =
            piece.position +
            rotate_yaw({xs[i] * h.x, ys[i] * h.y, zoff},
                       piece.yaw_deg);
        face.quad[i] = project(w);
        centroid = centroid + w * 0.25f;
      }
      face.depth =
          (centroid.x - centroid.z) + centroid.y * 0.35f;
      for (auto& pt : face.quad) pt.depth += 0.02f;
      faces.push_back(face);
    }
  }
  std::sort(faces.begin(), faces.end(),
            [](const Face& a, const Face& c) {
              return a.depth < c.depth;
            });
  for (const auto& face : faces)
    fill_quad(img, face.quad, face.color);

  std::filesystem::path path(out_path);
  if (path.has_parent_path())
    std::filesystem::create_directories(path.parent_path());
  const auto png = wf::render::soft_encode_png(img);
  std::ofstream os(path, std::ios::binary);
  os.write(reinterpret_cast<const char*>(png.data()),
           static_cast<std::streamsize>(png.size()));
  std::printf("wrote %s (%zu bytes) fnv=%016llx\n",
              out_path.c_str(), png.size(),
              static_cast<unsigned long long>(img.fnv1a()));
  return os ? 0 : 1;
}
