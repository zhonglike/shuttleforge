// WEFTFORGE physics: narrowphase Phase B — convex (GJK/EPA),
// triangle-mesh / heightfield traversal, compound decomposition,
// exact overlap & shape-cast queries (WF-M5-004, design doc
// section 16).
//
// Algorithms are implemented from primary references, no
// third-party source:
// - GJK distance: Gilbert, Johnson & Keerthi, "A fast procedure
//   for computing the distance between complex objects in
//   three-dimensional space", IEEE J. Robotics & Automation 1988.
//   Closest-feature enumeration on the simplex follows the
//   witness-tracking formulation in van den Bergen, "Collision
//   Detection in Interactive 3D Environments" (2003), ch. 4.
// - EPA penetration: van den Bergen (2003) ch. 4; polytope
//   expansion with horizon reconstruction.
// - Contact manifold generation by reference-face clipping:
//   Catto, "Modeling and Solving Constraints", GDC 2009; Ericson,
//   "Real-Time Collision Detection" (2005) ch. 5-6.
// - Triangle closest points / segment-triangle: Ericson ch. 5.
// - Conservative advancement for shape casts: Mirtich,
//   "V-Clip" lineage; formulation after van den Bergen ch. 5.
//
// Contract (design doc sections 2-3, 8): normal A -> B; depth is
// the true geometric value; algorithm failure is a named outcome,
// never NoContact; surface shapes (mesh/heightfield triangles)
// use signed-plane surface semantics for rounded partners, the
// same convention as sphere-plane in Phase A.

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
#include <unordered_map>
#include <utility>

#include "narrowphase_internal.h"

namespace wf::physics {

namespace detail_np {

std::string validate_instance(const ShapeInstance& inst) {
  if (inst.shape == nullptr) return "null cooked shape";
  if (!finite_vec(inst.position) || !finite_quat(inst.orientation))
    return "non-finite transform";
  const float len = std::sqrt(inst.orientation.x * inst.orientation.x +
                              inst.orientation.y * inst.orientation.y +
                              inst.orientation.z * inst.orientation.z +
                              inst.orientation.w * inst.orientation.w);
  if (len <= 0.0f) return "zero-length orientation quaternion";
  return {};
}

}  // namespace detail_np

namespace {

using namespace detail_np;

constexpr float kEps = 1e-7f;

// ---------------------------------------------------------------------------
// Hull topology (edges / adjacency), built per top-level call and
// cached by shape pointer within the call. Cooked hulls store
// vertices + triangular faces only; edges are derived
// deterministically (sorted unique vertex pairs).
// ---------------------------------------------------------------------------

// HullTopology is declared in narrowphase_internal.h.

Result<std::shared_ptr<const HullTopology>> build_topology(
    const CookedShape& hull) {
  auto topo = std::make_shared<HullTopology>();
  const std::size_t vcount = hull.hull_vertices.size();
  const std::size_t fcount = hull.hull_faces.size();
  topo->vertex_count = static_cast<std::uint32_t>(vcount);
  topo->vertex_faces.assign(vcount, {});
  topo->face_edges.assign(fcount, {0, 0, 0});
  std::unordered_map<std::uint64_t, std::uint32_t> edge_index;
  auto edge_of = [&](std::uint32_t a, std::uint32_t b) {
    const std::uint32_t lo = std::min(a, b), hi = std::max(a, b);
    const std::uint64_t key =
        (static_cast<std::uint64_t>(lo) << 32) | hi;
    auto it = edge_index.find(key);
    if (it != edge_index.end()) return it->second;
    const std::uint32_t idx = static_cast<std::uint32_t>(topo->edges.size());
    edge_index.emplace(key, idx);
    topo->edges.push_back({lo, hi});
    return idx;
  };
  for (std::size_t f = 0; f < fcount; ++f) {
    const HullFace& face = hull.hull_faces[f];
    for (int k = 0; k < 3; ++k) {
      const std::uint32_t v = face.vertices[static_cast<std::size_t>(k)];
      if (v >= vcount) {
        return make_error(ErrorCode::Internal,
                          "hull face references out-of-range vertex");
      }
      topo->vertex_faces[v].push_back(static_cast<std::uint32_t>(f));
      topo->face_edges[f][static_cast<std::size_t>(k)] =
          edge_of(face.vertices[static_cast<std::size_t>(k)],
                  face.vertices[static_cast<std::size_t>((k + 1) % 3)]);
    }
    if (!finite_vec(face.normal) ||
        std::fabs(face.normal.length() - 1.0f) > 1e-3f ||
        !std::isfinite(face.offset)) {
      return make_error(ErrorCode::Internal,
                        "hull face has invalid plane data");
    }
  }
  for (const Vec3& v : hull.hull_vertices) {
    if (!finite_vec(v)) {
      return make_error(ErrorCode::Internal, "hull vertex is non-finite");
    }
  }
  topo->edge_faces.assign(topo->edges.size(), {});
  for (std::size_t f = 0; f < fcount; ++f) {
    for (int k = 0; k < 3; ++k) {
      topo->edge_faces[topo->face_edges[f][static_cast<std::size_t>(k)]]
          .push_back(static_cast<std::uint32_t>(f));
    }
  }
  return std::shared_ptr<const HullTopology>(std::move(topo));
}

// Triangulation diagonals are not geometric edges: when both
// faces adjacent to edge `e` are coplanar (1 - dot <= eps),
// witnesses on the edge belong to the merged face. Returns the
// lower adjacent face index, or -1 for a true edge.
std::int32_t coplanar_diagonal_face(const HullTopology& topo,
                                    const CookedShape& hull, std::uint32_t e,
                                    float eps) {
  if (e >= topo.edge_faces.size()) return -1;
  const std::vector<std::uint32_t>& faces = topo.edge_faces[e];
  if (faces.size() != 2) return -1;
  const Vec3& n0 = hull.hull_faces[faces[0]].normal;
  const Vec3& n1 = hull.hull_faces[faces[1]].normal;
  if (1.0f - n0.dot(n1) > eps) return -1;
  return static_cast<std::int32_t>(std::min(faces[0], faces[1]));
}

// Content fingerprint for topology cache keys: FNV-1a over the
// exact inputs build_topology consumes (vertices, face indices,
// face planes). Two hulls with the same fingerprint have the
// same topology by construction.
std::uint64_t hull_fingerprint(const CookedShape& hull) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xffu;
      h *= 1099511628211ull;
    }
  };
  auto mixf = [&mix](float f) {
    std::uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    mix(bits);
  };
  mix(hull.hull_vertices.size());
  mix(hull.hull_faces.size());
  for (const Vec3& v : hull.hull_vertices) {
    mixf(v.x);
    mixf(v.y);
    mixf(v.z);
  }
  for (const HullFace& f : hull.hull_faces) {
    mix(f.vertices[0]);
    mix(f.vertices[1]);
    mix(f.vertices[2]);
    mixf(f.normal.x);
    mixf(f.normal.y);
    mixf(f.normal.z);
    mixf(f.offset);
  }
  return h;
}

}  // namespace

namespace detail_np {

Result<std::shared_ptr<const HullTopology>> TopologyCache::get(
    const CookedShape& hull) {
  const TopoKey key{hull_fingerprint(hull),
                    static_cast<std::uint32_t>(hull.hull_vertices.size()),
                    static_cast<std::uint32_t>(hull.hull_faces.size())};
  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = entries_.find(key);
    if (it != entries_.end()) return it->second;
  }
  auto built = build_topology(hull);
  if (!built) return built.error();
  std::lock_guard<std::mutex> lock(mutex_);
  auto [it, inserted] = entries_.emplace(key, built.value());
  return it->second;
}

void TopologyCache::clear_surface_cache() {
  std::lock_guard<std::mutex> lock(mutex_);
  surface_errors_.clear();
}

std::string TopologyCache::surface_error(const CookedShape& shape) {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = surface_errors_.find(&shape);
    if (it != surface_errors_.end()) return it->second;
  }
  std::string error;
  if (shape.kind == ShapeKind::TriangleMesh) {
    if (shape.mesh_triangles.empty()) {
      error = "triangle mesh has no triangles";
    } else {
      for (const Vec3& v : shape.mesh_vertices) {
        if (!finite_vec(v)) {
          error = "mesh vertex is non-finite";
          break;
        }
      }
      if (error.empty()) {
        for (const auto& tri : shape.mesh_triangles) {
          for (int k = 0; k < 3; ++k) {
            if (tri[static_cast<std::size_t>(k)] >= shape.mesh_vertices.size()) {
              error = "mesh triangle index out of range";
              break;
            }
          }
          if (!error.empty()) break;
        }
      }
      if (error.empty()) {
        for (const MeshBvhNode& node : shape.mesh_bvh) {
          if (node.count > 0) {
            if (node.first + node.count > shape.mesh_bvh_triangles.size()) {
              error = "mesh BVH leaf range out of bounds";
              break;
            }
          } else if (node.left >= shape.mesh_bvh.size() ||
                     node.right >= shape.mesh_bvh.size()) {
            error = "mesh BVH child index out of range";
            break;
          }
        }
      }
      if (error.empty()) {
        for (std::uint32_t t : shape.mesh_bvh_triangles) {
          if (t >= shape.mesh_triangles.size()) {
            error = "mesh BVH triangle index out of range";
            break;
          }
        }
      }
    }
  } else if (shape.kind == ShapeKind::HeightField) {
    if (shape.grid_nx < 2 || shape.grid_nz < 2) {
      error = "heightfield grid smaller than 2x2";
    } else if (!std::isfinite(shape.cell_size) || shape.cell_size <= 0.0f ||
               !std::isfinite(shape.cell_size_z) || shape.cell_size_z <= 0.0f) {
      error = "heightfield cell size invalid";
    } else if (shape.heights.size() !=
               static_cast<std::size_t>(shape.grid_nx) * shape.grid_nz) {
      error = "heightfield heights size mismatch";
    } else {
      for (float h : shape.heights) {
        if (!std::isfinite(h)) {
          error = "heightfield height is non-finite";
          break;
        }
      }
    }
  }
  std::lock_guard<std::mutex> lock(mutex_);
  surface_errors_.emplace(&shape, error);
  return error;
}

}  // namespace detail_np

namespace {

using namespace detail_np;

// ---------------------------------------------------------------------------
// Convex view: a convex core (vertices in frame space) plus an
// optional sphere radius expansion (Sphere: 1 vertex; Capsule: 2
// segment endpoints). Box and Triangle are presented as vertex
// sets with face data for manifold generation.
// ---------------------------------------------------------------------------

enum class ConvexKind { Hull, Box, Triangle, Capsule, Sphere };

struct ConvexView {
  ConvexKind kind = ConvexKind::Hull;
  const ShapeInstance* inst = nullptr;
  std::vector<Vec3> vertices;  // frame-space core vertices
  float radius = 0.0f;
  // Face data for Hull/Box/Triangle (frame space). For Box the 12
  // triangles of the triangulated box; for Triangle one face.
  struct Face {
    std::array<std::uint32_t, 3> v{};
    Vec3 normal{};   // frame-space outward unit normal
    float offset = 0.0f;  // normal.p == offset on the face plane
  };
  std::vector<Face> faces;
  std::shared_ptr<const HullTopology> topology;  // Hull only
  Vec3 center{};  // frame-space reference center (inst position)
  std::uint32_t aux_index = 0;  // Triangle kind: triangle index
};

struct SupportPoint {
  Vec3 point{};
  std::uint32_t vertex = 0;
};

// Support point of the core (radius not included). Ties resolve
// to the smallest vertex index (deterministic).
SupportPoint support_core(const ConvexView& view, const Vec3& dir) {
  SupportPoint best;
  float best_dot = -kInf;
  for (std::size_t i = 0; i < view.vertices.size(); ++i) {
    const float d = view.vertices[i].dot(dir);
    if (d > best_dot) {
      best_dot = d;
      best.point = view.vertices[i];
      best.vertex = static_cast<std::uint32_t>(i);
    }
  }
  return best;
}

// Feature classification of a witness on a view, from the simplex
// vertices carrying nonzero barycentric weight (1 -> vertex,
// 2 -> edge, 3 -> face). Returns the single-shape feature index.
std::uint32_t classify_witness_feature(const ConvexView& view,
                                       const std::vector<std::uint32_t>& verts,
                                       const Vec3& witness_frame,
                                       const NarrowphaseConfig& cfg) {
  switch (view.kind) {
    case ConvexKind::Sphere:
      return 0;
    case ConvexKind::Capsule: {
      // verts holds endpoint indices (0/1) with weight.
      if (verts.size() == 1) {
        return verts[0] == 0 ? kCapsuleFeatureCapNegY : kCapsuleFeatureCapPosY;
      }
      // Segment interior witness: derive the parameter.
      const Vec3 a = view.vertices[0];
      const Vec3 b = view.vertices[1];
      Vec3 closest;
      const float t = closest_point_segment(witness_frame, a, b, closest);
      return capsule_feature(t, cfg.feature_endpoint_epsilon);
    }
    case ConvexKind::Box: {
      const Vec3 local = to_shape_local(*view.inst, witness_frame);
      return classify_box_feature(local, view.inst->shape->half_extents);
    }
    case ConvexKind::Triangle: {
      if (verts.size() == 1) return 4 + verts[0];  // vertex sub-feature
      if (verts.size() == 2) {
        // Edge opposite the remaining vertex.
        std::uint32_t missing = 3 - verts[0] - verts[1];
        return 1 + missing;
      }
      return 0;  // face interior
    }
    case ConvexKind::Hull: {
      if (!view.topology) {
        // Degenerate segment view (zero-area triangle fallback):
        // features are plain vertex indices.
        return verts.empty() ? 0 : verts[0];
      }
      const HullTopology& topo = *view.topology;
      if (verts.size() == 1) return topo.vertex_feature(verts[0]);
      if (verts.size() == 2) {
        const std::uint32_t lo = std::min(verts[0], verts[1]);
        const std::uint32_t hi = std::max(verts[0], verts[1]);
        for (std::size_t e = 0; e < topo.edges.size(); ++e) {
          if (topo.edges[e][0] == lo && topo.edges[e][1] == hi) {
            const std::int32_t diag = coplanar_diagonal_face(
                topo, *view.inst->shape, static_cast<std::uint32_t>(e),
                static_cast<float>(cfg.face_coplanar_epsilon));
            if (diag >= 0) return topo.face_feature(static_cast<std::uint32_t>(diag));
            return topo.edge_feature(static_cast<std::uint32_t>(e));
          }
        }
        // Witness edge is not a hull edge (diagonal of a face
        // pair): fall back to the face containing both vertices.
        for (std::uint32_t f : topo.vertex_faces[verts[0]]) {
          const HullFace& face = view.inst->shape->hull_faces[f];
          if (face.vertices[0] == verts[1] || face.vertices[1] == verts[1] ||
              face.vertices[2] == verts[1])
            return topo.face_feature(f);
        }
        return topo.vertex_feature(verts[0]);
      }
      // Face: the hull face containing all witness vertices.
      for (std::uint32_t f : topo.vertex_faces[verts[0]]) {
        const HullFace& face = view.inst->shape->hull_faces[f];
        bool all = true;
        for (std::uint32_t v : verts) {
          if (face.vertices[0] != v && face.vertices[1] != v &&
              face.vertices[2] != v)
            all = false;
        }
        if (all) return topo.face_feature(f);
      }
      return topo.vertex_feature(verts[0]);
    }
  }
  return 0;
}

// Mesh/heightfield triangle feature space: tri * 7 + sub, where
// sub 0 = face, 1..3 = edge opposite vertex (sub-1), 4..6 =
// vertex (sub-4). Triangle views carry tri_index in `center`
// bookkeeping via this helper at call sites.
std::uint32_t triangle_feature(std::uint32_t tri_index, std::uint32_t sub) {
  return tri_index * 7u + sub;
}

// ---------------------------------------------------------------------------
// GJK distance with witness tracking.
// ---------------------------------------------------------------------------

struct SimplexPoint {
  Vec3 mink{};    // support_a - support_b
  Vec3 point_a{};
  Vec3 point_b{};
  std::uint32_t vertex_a = 0;
  std::uint32_t vertex_b = 0;
};

SimplexPoint minkowski_support(const ConvexView& a, const ConvexView& b,
                               const Vec3& dir) {
  const SupportPoint sa = support_core(a, dir);
  const SupportPoint sb = support_core(b, -dir);
  SimplexPoint sp;
  sp.point_a = sa.point;
  sp.point_b = sb.point;
  sp.vertex_a = sa.vertex;
  sp.vertex_b = sb.vertex;
  sp.mink = sa.point - sb.point;
  return sp;
}

// Closest point on segment [p,q] to origin; returns barycentric
// weights (wp, wq).
Vec3 closest_segment_origin(const Vec3& p, const Vec3& q, float& wp, float& wq) {
  const Vec3 d = q - p;
  const float len2 = d.dot(d);
  float t = 0.0f;
  if (len2 > 0.0f) t = std::clamp(-p.dot(d) / len2, 0.0f, 1.0f);
  wp = 1.0f - t;
  wq = t;
  return p + d * t;
}

// Closest point on triangle to origin (Ericson 5.1.5 adapted to
// the origin). Returns barycentric weights; `inside` reports
// whether the closest point is the triangle interior projection
// (all weights > 0 and origin projects inside).
Vec3 closest_triangle_origin(const Vec3& a, const Vec3& b, const Vec3& c,
                             float& wa, float& wb, float& wc, bool& inside) {
  const Vec3 ab = b - a, ac = c - a, ap = -a;
  const float d1 = ab.dot(ap), d2 = ac.dot(ap);
  inside = false;
  if (d1 <= 0.0f && d2 <= 0.0f) {
    wa = 1.0f; wb = 0.0f; wc = 0.0f;
    return a;
  }
  const Vec3 bp = -b;
  const float d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0.0f && d4 <= d3) {
    wa = 0.0f; wb = 1.0f; wc = 0.0f;
    return b;
  }
  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
    const float v = d1 / (d1 - d3);
    wa = 1.0f - v; wb = v; wc = 0.0f;
    return a + ab * v;
  }
  const Vec3 cp = -c;
  const float d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0.0f && d5 <= d6) {
    wa = 0.0f; wb = 0.0f; wc = 1.0f;
    return c;
  }
  const float vb = d5 * d2 - d1 * d6;
  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
    const float w = d2 / (d2 - d6);
    wa = 1.0f - w; wb = 0.0f; wc = w;
    return a + ac * w;
  }
  const float va = d3 * d6 - d5 * d4;
  if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
    const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    wa = 0.0f; wb = 1.0f - w; wc = w;
    return b + (c - b) * w;
  }
  const float inv = 1.0f / (va + vb + vc);
  const float v = vb * inv;
  const float w = vc * inv;
  wa = 1.0f - v - w;
  wb = v;
  wc = w;
  inside = true;
  return a + ab * v + ac * w;
}

struct SimplexClosest {
  Vec3 point{};                       // closest point to origin
  std::vector<std::size_t> feature;   // simplex indices of the feature
  std::vector<float> weights;         // barycentric weights, aligned
  bool contains_origin = false;       // tetrahedron interior case
};

// Closest point to the origin on the convex hull of <= 4 simplex
// points, by feature enumeration (deterministic: smallest
// distance wins, ties keep the earliest enumerated feature in
// point < segment < triangle order).
SimplexClosest simplex_closest(const std::vector<SimplexPoint>& simplex) {
  SimplexClosest best;
  float best_dist2 = kInf;
  const std::size_t n = simplex.size();
  auto consider = [&](const Vec3& point, std::vector<std::size_t> feature,
                      std::vector<float> weights) {
    const float d2 = point.dot(point);
    if (d2 < best_dist2) {
      best_dist2 = d2;
      best.point = point;
      best.feature = std::move(feature);
      best.weights = std::move(weights);
    }
  };
  for (std::size_t i = 0; i < n; ++i) {
    consider(simplex[i].mink, {i}, {1.0f});
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      float wi = 0.0f, wj = 0.0f;
      const Vec3 p = closest_segment_origin(simplex[i].mink, simplex[j].mink, wi, wj);
      consider(p, {i, j}, {wi, wj});
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      for (std::size_t k = j + 1; k < n; ++k) {
        float wi = 0.0f, wj = 0.0f, wk = 0.0f;
        bool inside = false;
        const Vec3 p = closest_triangle_origin(simplex[i].mink, simplex[j].mink,
                                               simplex[k].mink, wi, wj, wk, inside);
        consider(p, {i, j, k}, {wi, wj, wk});
      }
    }
  }
  if (n == 4) {
    // Origin inside the tetrahedron? Barycentric coordinates via
    // signed volumes: robust for degenerate (near-coplanar)
    // simplexes where face-plane tests with near-zero normals
    // would falsely report containment.
    const Vec3& p0 = simplex[0].mink;
    const Vec3& p1 = simplex[1].mink;
    const Vec3& p2 = simplex[2].mink;
    const Vec3& p3 = simplex[3].mink;
    auto volume6 = [](const Vec3& a, const Vec3& b, const Vec3& c,
                      const Vec3& d) {
      return (b - a).dot((c - a).cross(d - a));
    };
    const float total = volume6(p0, p1, p2, p3);
    const float scale = std::max({p0.length(), p1.length(), p2.length(),
                                  p3.length(), 1.0f});
    if (std::fabs(total) > 1e-9f * scale * scale * scale) {
      const Vec3 origin{};
      const float w0 = volume6(origin, p1, p2, p3) / total;
      const float w1 = volume6(p0, origin, p2, p3) / total;
      const float w2 = volume6(p0, p1, origin, p3) / total;
      const float w3 = volume6(p0, p1, p2, origin) / total;
      constexpr float kBaryTol = -1e-6f;
      if (w0 >= kBaryTol && w1 >= kBaryTol && w2 >= kBaryTol &&
          w3 >= kBaryTol) {
        best.point = Vec3{};
        best.feature = {0, 1, 2, 3};
        best.weights = {w0, w1, w2, w3};
        best.contains_origin = true;
      }
    }
  }
  return best;
}

struct GjkResult {
  bool ok = false;
  bool overlapping = false;  // cores intersect or touch (distance 0)
  float distance = 0.0f;     // core distance when separated
  Vec3 witness_a{};
  Vec3 witness_b{};
  Vec3 normal{};  // A -> B (valid when separated with distance > 0)
  std::vector<SimplexPoint> simplex;
  std::vector<std::size_t> feature;  // witness feature simplex indices
  std::vector<float> weights;
};

GjkResult gjk_distance(const ConvexView& a, const ConvexView& b,
                       const NarrowphaseConfig& cfg) {
  GjkResult result;
  Vec3 dir = b.center - a.center;
  if (dir.dot(dir) <= 0.0f) dir = Vec3{1.0f, 0.0f, 0.0f};
  std::vector<SimplexPoint> simplex;
  simplex.push_back(minkowski_support(a, b, dir));
  float prev_dist = kInf;
  for (std::uint32_t iter = 0; iter < cfg.gjk_max_iterations; ++iter) {
    const SimplexClosest closest = simplex_closest(simplex);
    const float dist = closest.point.length();
    auto finish = [&](bool overlapping) {
      result.ok = true;
      result.overlapping = overlapping;
      result.distance = overlapping ? 0.0f : dist;
      result.simplex = simplex;
      result.feature = closest.feature;
      result.weights = closest.weights;
      result.witness_a = Vec3{};
      result.witness_b = Vec3{};
      for (std::size_t i = 0; i < closest.feature.size(); ++i) {
        const SimplexPoint& sp = simplex[closest.feature[i]];
        result.witness_a = result.witness_a + sp.point_a * closest.weights[i];
        result.witness_b = result.witness_b + sp.point_b * closest.weights[i];
      }
      if (!overlapping && dist > 0.0f) {
        // witness_b - witness_a == -closest.point in exact
        // arithmetic; computing it from the witnesses suffers
        // catastrophic cancellation when frame coordinates are
        // large (e.g. 40 m ground triangles) and dist is tiny.
        // The Minkowski-space closest point is exact.
        result.normal = closest.point * (-1.0f / dist);
      }
      return result;
    };
    if (closest.contains_origin) return finish(true);
    if (dist <= kEps) return finish(true);
    // Search direction: from closest point toward the origin.
    dir = -closest.point;
    const SimplexPoint sp = minkowski_support(a, b, dir);
    // Progress test: the new support point must reach strictly
    // closer to the origin along the search direction.
    const float progress = dir.dot(sp.mink - closest.point);
    bool duplicate = false;
    for (const SimplexPoint& existing : simplex) {
      if (existing.vertex_a == sp.vertex_a && existing.vertex_b == sp.vertex_b) {
        duplicate = true;
        break;
      }
    }
    if (duplicate || progress <= kEps * std::max(1.0f, dist) ||
        dist >= prev_dist) {
      return finish(false);
    }
    prev_dist = dist;
    // Reduce the simplex to the closest feature, then append.
    std::vector<SimplexPoint> reduced;
    for (std::size_t idx : closest.feature) reduced.push_back(simplex[idx]);
    reduced.push_back(sp);
    simplex = std::move(reduced);
  }
  result.ok = false;
  return result;
}

// ---------------------------------------------------------------------------
// EPA penetration. The polytope lives in Minkowski space
// C = A (-) B; the closest boundary point p gives the MTV:
// translating A by +p separates the cores, so the A -> B normal
// is -p / |p| and the depth is |p|.
// ---------------------------------------------------------------------------

struct EpaResult {
  bool ok = false;
  float depth = 0.0f;
  Vec3 normal{};  // A -> B
  Vec3 witness_a{};
  Vec3 witness_b{};
  // Witness feature vertices (core vertex indices with nonzero
  // barycentric weight on the final EPA face).
  std::vector<std::uint32_t> feature_a;
  std::vector<std::uint32_t> feature_b;
};

struct EpaFace {
  std::array<std::size_t, 3> v{};
  Vec3 normal{};   // outward from polytope interior
  float distance = 0.0f;  // normal . vertex (origin inside => > 0)
};

bool epa_face_setup(const std::vector<SimplexPoint>& points, EpaFace& face,
                    const Vec3& interior_ref) {
  const Vec3& p0 = points[face.v[0]].mink;
  const Vec3& p1 = points[face.v[1]].mink;
  const Vec3& p2 = points[face.v[2]].mink;
  Vec3 nrm = (p1 - p0).cross(p2 - p0);
  const float len = nrm.length();
  if (len <= 0.0f || !std::isfinite(len)) return false;
  nrm = nrm * (1.0f / len);
  if (nrm.dot(interior_ref - p0) > 0.0f) {
    nrm = -nrm;
    std::swap(face.v[1], face.v[2]);
  }
  face.normal = nrm;
  face.distance = nrm.dot(p0);
  return true;
}

EpaResult epa_penetration(const ConvexView& a, const ConvexView& b,
                          const GjkResult& gjk, const NarrowphaseConfig& cfg) {
  EpaResult result;
  // Build a tetrahedron around the origin from the GJK simplex.
  std::vector<SimplexPoint> points = gjk.simplex;
  auto add_support = [&](const Vec3& dir) {
    const SimplexPoint sp = minkowski_support(a, b, dir);
    for (const SimplexPoint& existing : points) {
      if (existing.vertex_a == sp.vertex_a && existing.vertex_b == sp.vertex_b)
        return false;
    }
    points.push_back(sp);
    return true;
  };
  // Grow to 4 points with deterministic perpendicular supports.
  while (points.size() < 4) {
    Vec3 dir;
    if (points.size() == 1) {
      dir = any_perpendicular(points[0].mink.dot(points[0].mink) > 0.0f
                                  ? points[0].mink
                                  : Vec3{1.0f, 0.0f, 0.0f});
    } else if (points.size() == 2) {
      dir = any_perpendicular(points[1].mink - points[0].mink);
    } else {
      dir = (points[1].mink - points[0].mink)
                .cross(points[2].mink - points[0].mink);
      if (dir.dot(dir) <= 0.0f) dir = any_perpendicular(points[1].mink - points[0].mink);
    }
    if (!add_support(dir) && !add_support(-dir)) break;
  }
  if (points.size() < 4) return result;
  points.resize(4);
  // Interior reference: tetrahedron centroid.
  Vec3 centroid{};
  for (const SimplexPoint& p : points) centroid = centroid + p.mink;
  centroid = centroid * 0.25f;
  std::vector<EpaFace> faces;
  const std::array<std::array<std::size_t, 3>, 4> tet_faces = {{
      {0, 1, 2}, {0, 3, 1}, {0, 2, 3}, {1, 3, 2}}};
  for (const auto& tf : tet_faces) {
    EpaFace face;
    face.v = tf;
    if (!epa_face_setup(points, face, centroid)) return result;
    faces.push_back(face);
  }
  // The origin must be inside (all face distances > 0 with
  // outward normals pointing away from the centroid... distance
  // is measured from the origin: origin inside iff every face
  // has distance > 0). A zero/negative distance means the cores
  // only touch: depth 0 with the closest face's normal.
  std::size_t closest_face = 0;
  for (std::size_t i = 1; i < faces.size(); ++i) {
    if (faces[i].distance < faces[closest_face].distance) closest_face = i;
  }
  auto finish_from_face = [&](const EpaFace& face, float depth) {
    result.ok = true;
    result.depth = std::max(0.0f, depth);
    // Witnesses: closest point on the face triangle to origin.
    const SimplexPoint& s0 = points[face.v[0]];
    const SimplexPoint& s1 = points[face.v[1]];
    const SimplexPoint& s2 = points[face.v[2]];
    float w0 = 0.0f, w1 = 0.0f, w2 = 0.0f;
    bool inside = false;
    const Vec3 p = closest_triangle_origin(s0.mink, s1.mink, s2.mink, w0, w1, w2,
                                           inside);
    result.witness_a = s0.point_a * w0 + s1.point_a * w1 + s2.point_a * w2;
    result.witness_b = s0.point_b * w0 + s1.point_b * w1 + s2.point_b * w2;
    // Closest boundary point p = witness_a - witness_b lies along
    // +face.normal at distance `depth`. Translating A by -p
    // separates the cores; by the A -> B convention (moving A
    // along -normal increases separation) normal = +face.normal.
    result.normal = face.normal;
    const float weights[3] = {w0, w1, w2};
    const SimplexPoint* simplex_points[3] = {&s0, &s1, &s2};
    for (int i = 0; i < 3; ++i) {
      if (weights[i] > 1e-6f) {
        result.feature_a.push_back(simplex_points[i]->vertex_a);
        result.feature_b.push_back(simplex_points[i]->vertex_b);
      }
    }
    (void)p;
    return result;
  };
  // No early "touching" exit here: when the GJK simplex is a
  // segment/face through the origin (face-face contact), the
  // initial tetrahedron has faces with distance ~0 while the
  // cores truly overlap. The main loop's support check decides:
  // a closest face that cannot expand is a genuine touch
  // (depth = its distance ~ 0); otherwise horizon expansion
  // repairs the polytope.
  (void)closest_face;
  for (std::uint32_t iter = 0; iter < cfg.epa_max_iterations; ++iter) {
    std::size_t closest = 0;
    for (std::size_t i = 1; i < faces.size(); ++i) {
      if (faces[i].distance < faces[closest].distance) closest = i;
    }
    const EpaFace face = faces[closest];
    const SimplexPoint sp = minkowski_support(a, b, face.normal);
    const float support_distance = face.normal.dot(sp.mink);
    // Termination: the support point already belongs to the
    // polytope (the closest face is a true boundary face), or
    // the expansion gap is within float tolerance. Without the
    // duplicate check, float noise in face distances can make
    // EPA re-add the same vertex forever.
    bool duplicate = false;
    for (const SimplexPoint& existing : points) {
      if (existing.vertex_a == sp.vertex_a &&
          existing.vertex_b == sp.vertex_b) {
        duplicate = true;
        break;
      }
    }
    if (duplicate ||
        support_distance - face.distance <=
            1e-6f * std::max(1.0f, face.distance)) {
      return finish_from_face(face, face.distance);
    }
    // Horizon reconstruction: remove faces visible from sp,
    // stitch the boundary loop to sp.
    const std::size_t new_index = points.size();
    points.push_back(sp);
    struct Edge {
      std::size_t u, v;
    };
    std::vector<Edge> horizon;
    std::vector<EpaFace> kept;
    for (const EpaFace& f : faces) {
      const float visibility =
          f.normal.dot(sp.mink - points[f.v[0]].mink);
      if (visibility > 0.0f) {
        for (int e = 0; e < 3; ++e) {
          const std::size_t u = f.v[static_cast<std::size_t>(e)];
          const std::size_t v = f.v[static_cast<std::size_t>((e + 1) % 3)];
          bool cancelled = false;
          for (std::size_t h = 0; h < horizon.size(); ++h) {
            if (horizon[h].u == v && horizon[h].v == u) {
              horizon.erase(horizon.begin() + static_cast<std::ptrdiff_t>(h));
              cancelled = true;
              break;
            }
          }
          if (!cancelled) horizon.push_back({u, v});
        }
      } else {
        kept.push_back(f);
      }
    }
    if (horizon.empty()) return result;
    faces = std::move(kept);
    for (const Edge& edge : horizon) {
      EpaFace nf;
      nf.v = {edge.u, edge.v, new_index};
      if (!epa_face_setup(points, nf, centroid)) return result;
      faces.push_back(nf);
    }
  }
  return result;
}

// ---------------------------------------------------------------------------
// Convex view builders.
// ---------------------------------------------------------------------------

Result<ConvexView> make_hull_view(const ShapeInstance& inst,
                                  TopologyCache& cache) {
  ConvexView view;
  view.kind = ConvexKind::Hull;
  view.inst = &inst;
  view.center = inst.position;
  auto topo = cache.get(*inst.shape);
  if (!topo) return topo.error();
  view.topology = topo.value();
  view.vertices.reserve(inst.shape->hull_vertices.size());
  for (const Vec3& v : inst.shape->hull_vertices) {
    view.vertices.push_back(to_frame(inst, v));
  }
  view.faces.reserve(inst.shape->hull_faces.size());
  for (const HullFace& face : inst.shape->hull_faces) {
    ConvexView::Face f;
    f.v = face.vertices;
    f.normal = inst.orientation.rotate(face.normal).normalized();
    f.offset = f.normal.dot(view.vertices[f.v[0]]);
    view.faces.push_back(f);
  }
  return view;
}

ConvexView make_box_view(const ShapeInstance& inst) {
  ConvexView view;
  view.kind = ConvexKind::Box;
  view.inst = &inst;
  view.center = inst.position;
  const Vec3 half = inst.shape->half_extents;
  for (std::uint32_t i = 0; i < 8; ++i) {
    view.vertices.push_back(to_frame(inst, box_vertex_local(i, half)));
  }
  // Triangulated box faces, wound outward (vertex bits x=1,y=2,z=4).
  static constexpr std::array<std::array<std::uint32_t, 3>, 12> kTris = {{
      {1, 3, 7}, {1, 7, 5},  // +X
      {0, 4, 6}, {0, 6, 2},  // -X
      {2, 6, 7}, {2, 7, 3},  // +Y
      {0, 1, 5}, {0, 5, 4},  // -Y
      {4, 5, 7}, {4, 7, 6},  // +Z
      {0, 2, 3}, {0, 3, 1},  // -Z
  }};
  for (const auto& tri : kTris) {
    ConvexView::Face f;
    f.v = tri;
    const Vec3& p0 = view.vertices[tri[0]];
    const Vec3& p1 = view.vertices[tri[1]];
    const Vec3& p2 = view.vertices[tri[2]];
    f.normal = (p1 - p0).cross(p2 - p0).normalized();
    f.offset = f.normal.dot(p0);
    view.faces.push_back(f);
  }
  return view;
}

ConvexView make_capsule_view(const ShapeInstance& inst) {
  ConvexView view;
  view.kind = ConvexKind::Capsule;
  view.inst = &inst;
  view.center = inst.position;
  view.radius = inst.shape->radius;
  Vec3 a, b;
  capsule_segment(inst, a, b);
  view.vertices = {a, b};
  return view;
}

ConvexView make_sphere_view(const ShapeInstance& inst) {
  ConvexView view;
  view.kind = ConvexKind::Sphere;
  view.inst = &inst;
  view.center = inst.position;
  view.radius = inst.shape->radius;
  view.vertices = {inst.position};
  return view;
}

ConvexView make_triangle_view(const ShapeInstance& owner_inst, const Vec3& v0,
                              const Vec3& v1, const Vec3& v2,
                              std::uint32_t tri_index) {
  ConvexView view;
  view.kind = ConvexKind::Triangle;
  view.inst = &owner_inst;
  view.vertices = {v0, v1, v2};
  view.center = (v0 + v1 + v2) * (1.0f / 3.0f);
  view.aux_index = tri_index;
  ConvexView::Face f;
  f.v = {0, 1, 2};
  f.normal = (v1 - v0).cross(v2 - v0).normalized();
  f.offset = f.normal.dot(v0);
  view.faces.push_back(f);
  return view;
}

Result<ConvexView> make_convex_view(const ShapeInstance& inst,
                                    TopologyCache& cache) {
  switch (inst.shape->kind) {
    case ShapeKind::ConvexHull: return make_hull_view(inst, cache);
    case ShapeKind::Box: return make_box_view(inst);
    case ShapeKind::Capsule: return make_capsule_view(inst);
    case ShapeKind::Sphere: return make_sphere_view(inst);
    default:
      return make_error(ErrorCode::Internal,
                        std::string("no convex view for shape kind ") +
                            to_string(inst.shape->kind));
  }
}

// Feature index of a face of a view (single-shape space).
std::uint32_t view_face_feature(const ConvexView& view, std::size_t face_index) {
  switch (view.kind) {
    case ConvexKind::Hull:
      return view.topology->face_feature(static_cast<std::uint32_t>(face_index));
    case ConvexKind::Box: {
      const ConvexView::Face& f = view.faces[face_index];
      const Vec3 local_n = rotate_inv(view.inst->orientation, f.normal);
      int axis = 0;
      float best = -1.0f;
      for (int i = 0; i < 3; ++i) {
        if (std::fabs(comp(local_n, i)) > best) {
          best = std::fabs(comp(local_n, i));
          axis = i;
        }
      }
      return box_face_feature(axis, comp(local_n, axis) > 0.0f);
    }
    case ConvexKind::Triangle:
      return triangle_feature(view.aux_index, 0);
    default:
      return 0;
  }
}

// Feature index of a vertex of a view.
std::uint32_t view_vertex_feature(const ConvexView& view, std::uint32_t vertex) {
  switch (view.kind) {
    case ConvexKind::Hull:
      return view.topology ? view.topology->vertex_feature(vertex) : vertex;
    case ConvexKind::Box: return vertex;  // box vertex bits coincide
    case ConvexKind::Triangle: return triangle_feature(view.aux_index, 4 + vertex);
    case ConvexKind::Capsule:
      return vertex == 0 ? kCapsuleFeatureCapNegY : kCapsuleFeatureCapPosY;
    case ConvexKind::Sphere: return 0;
  }
  return 0;
}

// Feature index of an edge (view vertex pair) of a view.
std::uint32_t view_edge_feature(const ConvexView& view, std::uint32_t v0,
                                std::uint32_t v1) {
  switch (view.kind) {
    case ConvexKind::Hull: {
      if (!view.topology) return v0;
      const HullTopology& topo = *view.topology;
      const std::uint32_t lo = std::min(v0, v1), hi = std::max(v0, v1);
      for (std::size_t e = 0; e < topo.edges.size(); ++e) {
        if (topo.edges[e][0] == lo && topo.edges[e][1] == hi) {
          // Triangulation diagonals report as their merged face
          // (fixed coplanarity epsilon matches the config
          // default; feature tagging only).
          const std::int32_t diag = coplanar_diagonal_face(
              topo, *view.inst->shape, static_cast<std::uint32_t>(e), 1e-4f);
          if (diag >= 0) return topo.face_feature(static_cast<std::uint32_t>(diag));
          return topo.edge_feature(static_cast<std::uint32_t>(e));
        }
      }
      return topo.vertex_feature(v0);
    }
    case ConvexKind::Box: return box_edge_feature_between(v0, v1);
    case ConvexKind::Triangle: {
      const std::uint32_t missing = 3 - v0 - v1;
      return triangle_feature(view.aux_index, 1 + missing);
    }
    default: return view_vertex_feature(view, v0);
  }
}

// Closest point on a view face triangle to p, with feature
// classification from barycentric coordinates.
struct FaceClosest {
  Vec3 point{};
  std::uint32_t feature = 0;
  float dist2 = kInf;
};

FaceClosest closest_point_face(const ConvexView& view, std::size_t face_index,
                               const Vec3& p) {
  const ConvexView::Face& f = view.faces[face_index];
  const Vec3& a = view.vertices[f.v[0]];
  const Vec3& b = view.vertices[f.v[1]];
  const Vec3& c = view.vertices[f.v[2]];
  // Closest point on triangle (Ericson 5.1.5), tracking the
  // witness feature through barycentric weights.
  const Vec3 ab = b - a, ac = c - a, ap = p - a;
  const float d1 = ab.dot(ap), d2 = ac.dot(ap);
  FaceClosest out;
  auto finish = [&](const Vec3& point, std::uint32_t feature) {
    out.point = point;
    out.feature = feature;
    const Vec3 d = point - p;
    out.dist2 = d.dot(d);
    return out;
  };
  if (d1 <= 0.0f && d2 <= 0.0f) return finish(a, view_vertex_feature(view, f.v[0]));
  const Vec3 bp = p - b;
  const float d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0.0f && d4 <= d3) return finish(b, view_vertex_feature(view, f.v[1]));
  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
    const float v = d1 / (d1 - d3);
    return finish(a + ab * v, view_edge_feature(view, f.v[0], f.v[1]));
  }
  const Vec3 cp = p - c;
  const float d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0.0f && d5 <= d6) return finish(c, view_vertex_feature(view, f.v[2]));
  const float vb = d5 * d2 - d1 * d6;
  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
    const float w = d2 / (d2 - d6);
    return finish(a + ac * w, view_edge_feature(view, f.v[0], f.v[2]));
  }
  const float va = d3 * d6 - d5 * d4;
  if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
    const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return finish(b + (c - b) * w, view_edge_feature(view, f.v[1], f.v[2]));
  }
  const float inv = 1.0f / (va + vb + vc);
  const float v = vb * inv, w = vc * inv;
  return finish(a + ab * v + ac * w, view_face_feature(view, face_index));
}

// Support face of a view in direction `dir`: the face containing
// the support vertex with maximal normal alignment. Returns face
// index and alignment (dot(face.normal, dir)); alignment is -inf
// when the view has no faces.
std::size_t support_face(const ConvexView& view, const Vec3& dir,
                         float& alignment) {
  alignment = -kInf;
  std::size_t best = 0;
  if (view.faces.empty()) return best;
  const SupportPoint sp = support_core(view, dir);
  for (std::size_t i = 0; i < view.faces.size(); ++i) {
    const ConvexView::Face& f = view.faces[i];
    if (f.v[0] != sp.vertex && f.v[1] != sp.vertex && f.v[2] != sp.vertex)
      continue;
    const float align = f.normal.dot(dir);
    if (align > alignment) {
      alignment = align;
      best = i;
    }
  }
  if (alignment == -kInf) {
    // Support vertex not on any face (degenerate view): take the
    // most aligned face overall.
    for (std::size_t i = 0; i < view.faces.size(); ++i) {
      const float align = view.faces[i].normal.dot(dir);
      if (align > alignment) {
        alignment = align;
        best = i;
      }
    }
  }
  return best;
}

// Faces coplanar with `face_index` (including itself), gathered
// so a triangulated planar region (e.g. a box side) produces a
// full contact patch instead of one triangle's worth.
std::vector<std::size_t> gather_coplanar_faces(const ConvexView& view,
                                               std::size_t face_index,
                                               const NarrowphaseConfig& cfg) {
  std::vector<std::size_t> out;
  const ConvexView::Face& ref = view.faces[face_index];
  const float cos_bound = 1.0f - static_cast<float>(cfg.face_coplanar_epsilon);
  const float offset_tol = static_cast<float>(cfg.contact_threshold_m);
  for (std::size_t i = 0; i < view.faces.size(); ++i) {
    const ConvexView::Face& f = view.faces[i];
    if (f.normal.dot(ref.normal) >= cos_bound &&
        std::fabs(f.offset - ref.offset) <= offset_tol)
      out.push_back(i);
  }
  if (out.empty()) out.push_back(face_index);
  return out;
}

// ---------------------------------------------------------------------------
// Reference-face clipping (Catto). Polygon vertices carry
// provenance so contact features stay stable: original incident
// vertices keep their vertex feature; clip intersections on an
// incident edge take that edge's feature.
// ---------------------------------------------------------------------------

struct ClipVertex {
  Vec3 pos{};
  std::uint32_t feature = 0;
  int src_vertex = -1;  // incident-triangle vertex index, -1 = intersection
};

std::vector<ClipVertex> clip_polygon_side_plane(
    const std::vector<ClipVertex>& polygon, const Vec3& plane_point,
    const Vec3& inward_normal, const ConvexView& inc_view,
    const ConvexView::Face& inc_face) {
  std::vector<ClipVertex> out;
  if (polygon.empty()) return out;
  auto side = [&](const Vec3& p) { return (p - plane_point).dot(inward_normal); };
  for (std::size_t i = 0; i < polygon.size(); ++i) {
    const ClipVertex& cur = polygon[i];
    const ClipVertex& prev = polygon[(i + polygon.size() - 1) % polygon.size()];
    const float d_cur = side(cur.pos);
    const float d_prev = side(prev.pos);
    const bool cur_in = d_cur >= 0.0f;
    const bool prev_in = d_prev >= 0.0f;
    auto intersection = [&]() {
      const float t = d_prev / (d_prev - d_cur);
      ClipVertex v;
      v.pos = prev.pos + (cur.pos - prev.pos) * t;
      v.src_vertex = -1;
      if (prev.src_vertex >= 0 && cur.src_vertex >= 0) {
        v.feature = view_edge_feature(
            inc_view, inc_face.v[static_cast<std::size_t>(prev.src_vertex)],
            inc_face.v[static_cast<std::size_t>(cur.src_vertex)]);
      } else {
        v.feature = prev.feature;
      }
      return v;
    };
    if (cur_in) {
      if (!prev_in) out.push_back(intersection());
      out.push_back(cur);
    } else if (prev_in) {
      out.push_back(intersection());
    }
  }
  return out;
}

// Clips the incident triangle against the reference triangle's
// three side planes; returns surviving polygon vertices (on the
// incident face).
std::vector<ClipVertex> clip_incident_triangle(const ConvexView& inc_view,
                                               std::size_t inc_face_index,
                                               const ConvexView& ref_view,
                                               std::size_t ref_face_index) {
  const ConvexView::Face& inc = inc_view.faces[inc_face_index];
  const ConvexView::Face& ref = ref_view.faces[ref_face_index];
  std::vector<ClipVertex> polygon;
  for (int k = 0; k < 3; ++k) {
    ClipVertex v;
    v.pos = inc_view.vertices[inc.v[static_cast<std::size_t>(k)]];
    v.feature = view_vertex_feature(inc_view, inc.v[static_cast<std::size_t>(k)]);
    v.src_vertex = k;
    polygon.push_back(v);
  }
  for (int e = 0; e < 3 && !polygon.empty(); ++e) {
    const Vec3& p0 = ref_view.vertices[ref.v[static_cast<std::size_t>(e)]];
    const Vec3& p1 = ref_view.vertices[ref.v[static_cast<std::size_t>((e + 1) % 3)]];
    const Vec3 edge = p1 - p0;
    Vec3 inward = ref.normal.cross(edge);
    const float len = inward.length();
    if (len <= 0.0f) continue;
    inward = inward * (1.0f / len);
    polygon = clip_polygon_side_plane(polygon, p0, inward, inc_view, inc);
  }
  return polygon;
}

// Builds contact points for one (reference, incident) face pair
// in both clip directions. `ref_is_a` orients features/anchors.
void add_clipped_points(const ConvexView& ref_view, std::size_t ref_face,
                        const ConvexView& inc_view, std::size_t inc_face,
                        bool ref_is_a, const Vec3& normal,
                        const NarrowphaseConfig& cfg, RawPair& out) {
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const ShapeInstance& inst_a = ref_is_a ? *ref_view.inst : *inc_view.inst;
  const ShapeInstance& inst_b = ref_is_a ? *inc_view.inst : *ref_view.inst;
  auto emit = [&](const Vec3& point_ref, std::uint32_t feature_ref,
                  const Vec3& point_inc, std::uint32_t feature_inc) {
    const Vec3 pa = ref_is_a ? point_ref : point_inc;
    const Vec3 pb = ref_is_a ? point_inc : point_ref;
    const float sep = (pb - pa).dot(normal);
    if (sep > threshold) return;
    const Vec3 pos = (pa + pb) * 0.5f;
    const std::uint32_t fa = ref_is_a ? feature_ref : feature_inc;
    const std::uint32_t fb = ref_is_a ? feature_inc : feature_ref;
    out.points.push_back(make_point(pos, normal, sep, to_shape_local(inst_a, pa),
                                    to_shape_local(inst_b, pb), fa, fb,
                                    inst_a.sub_shape, inst_b.sub_shape));
  };
  // Reference-side feature is the reference face itself (Phase A
  // clipping semantics): clipped points lie on the reference
  // face plane. Incident-side features keep clip provenance.
  // Counterpart points are plane projections (not clamped to
  // one triangle of a coplanar group), so per-point separation
  // along the normal stays exact.
  const std::uint32_t ref_feature = view_face_feature(ref_view, ref_face);
  const ConvexView::Face& rf = ref_view.faces[ref_face];
  const ConvexView::Face& inf = inc_view.faces[inc_face];
  auto project_on_plane = [](const ConvexView::Face& f, const Vec3& p) {
    return p - f.normal * (f.normal.dot(p) - f.offset);
  };
  // Incident clipped by reference side planes.
  for (const ClipVertex& v :
       clip_incident_triangle(inc_view, inc_face, ref_view, ref_face)) {
    emit(project_on_plane(rf, v.pos), ref_feature, v.pos, v.feature);
  }
  // Reference clipped by incident side planes.
  for (const ClipVertex& v :
       clip_incident_triangle(ref_view, ref_face, inc_view, inc_face)) {
    const FaceClosest cp = closest_point_face(inc_view, inc_face, v.pos);
    emit(v.pos, ref_feature, project_on_plane(inf, v.pos), cp.feature);
  }
}

// ---------------------------------------------------------------------------
// Convex-convex pair (Hull/Box/Triangle/Capsule cores via GJK/EPA).
// ---------------------------------------------------------------------------

// Closest points between two segments (Ericson 5.1.9).
void closest_segment_segment(const Vec3& p1, const Vec3& q1, const Vec3& p2,
                             const Vec3& q2, Vec3& c1, Vec3& c2) {
  const Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
  const float a = d1.dot(d1), e = d2.dot(d2), f = d2.dot(r);
  float s = 0.0f, t = 0.0f;
  if (a <= kEps && e <= kEps) {
    c1 = p1;
    c2 = p2;
    return;
  }
  if (a <= kEps) {
    t = std::clamp(f / e, 0.0f, 1.0f);
  } else {
    const float c = d1.dot(r);
    if (e <= kEps) {
      s = std::clamp(-c / a, 0.0f, 1.0f);
    } else {
      const float b = d1.dot(d2), denom = a * e - b * b;
      s = denom > kEps ? std::clamp((b * f - c * e) / denom, 0.0f, 1.0f) : 0.0f;
      t = (b * s + f) / e;
      if (t < 0.0f) {
        t = 0.0f;
        s = std::clamp(-c / a, 0.0f, 1.0f);
      } else if (t > 1.0f) {
        t = 1.0f;
        s = std::clamp((b - c) / a, 0.0f, 1.0f);
      }
    }
  }
  c1 = p1 + d1 * s;
  c2 = p2 + d2 * t;
}

// Convex (Box/Hull) vs surface triangle via SAT. EPA on a flat
// triangle view is degenerate: the Minkowski difference is a
// plate whose far face can win the EPA face selection, yielding
// a flipped normal and a depth equal to the shape's full extent
// along the triangle normal (observed at heightfield chunk
// seams, where a resting box was pushed through the terrain).
// SAT over face normals + edge-edge axes is complete for convex
// polyhedra and gives the exact MTV for a plate. Separation
// reporting for the separated case still uses GJK distance, so
// proximity semantics are unchanged. Normal is S -> T.
RawPair convex_triangle_sat(const ConvexView& S, const ConvexView& T,
                            const NarrowphaseConfig& cfg) {
  RawPair r;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const Vec3& t0 = T.vertices[0];
  const Vec3& t1 = T.vertices[1];
  const Vec3& t2 = T.vertices[2];
  const Vec3 nt = T.faces[0].normal;

  // Real edges of S (never face diagonals).
  std::vector<std::pair<std::uint32_t, std::uint32_t>> s_edges;
  if (S.topology) {
    for (const auto& e : S.topology->edges) s_edges.push_back({e[0], e[1]});
  } else if (S.kind == ConvexKind::Box) {
    for (std::uint32_t i = 0; i < 8; ++i)
      for (std::uint32_t j = i + 1; j < 8; ++j)
        if (std::popcount(i ^ j) == 1) s_edges.push_back({i, j});
  } else {
    for (const auto& f : S.faces)
      for (int e = 0; e < 3; ++e) {
        std::uint32_t a = f.v[static_cast<std::size_t>(e)];
        std::uint32_t b = f.v[static_cast<std::size_t>((e + 1) % 3)];
        if (a > b) std::swap(a, b);
        if (std::find(s_edges.begin(), s_edges.end(),
                      std::make_pair(a, b)) == s_edges.end())
          s_edges.push_back({a, b});
      }
  }
  const std::array<std::pair<std::uint32_t, std::uint32_t>, 3> t_edges = {
      std::make_pair(0u, 1u), std::make_pair(1u, 2u), std::make_pair(2u, 0u)};

  // SAT axes: triangle normal, S face normals, edge-edge crosses.
  // Face axes are tracked separately: an edge-edge axis wins the
  // MTV only when it beats every face axis by a clear margin.
  // Near-ties resolve to the face axis so face contacts keep a
  // face normal (a tilted edge-edge normal on a resting face
  // contact injects sideways positional correction every step
  // and the island never sleeps).
  std::vector<Vec3> face_axes;
  face_axes.push_back(nt);
  for (const auto& f : S.faces) {
    bool dup = false;
    for (const Vec3& ax : face_axes)
      if (std::fabs(ax.dot(f.normal)) > 1.0f - 1e-6f) dup = true;
    if (!dup) face_axes.push_back(f.normal);
  }
  std::vector<Vec3> edge_axes;
  for (const auto& se : s_edges) {
    const Vec3 ds = S.vertices[se.second] - S.vertices[se.first];
    for (const auto& te : t_edges) {
      const Vec3 dt = T.vertices[te.second] - T.vertices[te.first];
      const Vec3 cross = ds.cross(dt);
      const float len = cross.length();
      if (len > 1e-6f) edge_axes.push_back(cross * (1.0f / len));
    }
  }

  auto axis_overlap = [&](const Vec3& axis) {
    float smin = kInf, smax = -kInf, tmin = kInf, tmax = -kInf;
    for (const Vec3& v : S.vertices) {
      const float d = v.dot(axis);
      smin = std::min(smin, d);
      smax = std::max(smax, d);
    }
    for (const Vec3& v : T.vertices) {
      const float d = v.dot(axis);
      tmin = std::min(tmin, d);
      tmax = std::max(tmax, d);
    }
    return std::min(smax, tmax) - std::max(smin, tmin);
  };
  float face_min = kInf;
  Vec3 face_axis = nt;
  float max_gap = -kInf;
  Vec3 gap_axis = nt;
  for (const Vec3& axis : face_axes) {
    const float overlap = axis_overlap(axis);
    if (overlap < face_min) {
      face_min = overlap;
      face_axis = axis;
    }
    if (-overlap > max_gap) {
      max_gap = -overlap;
      gap_axis = axis;
    }
  }
  float edge_min = kInf;
  Vec3 edge_axis = nt;
  for (const Vec3& axis : edge_axes) {
    const float overlap = axis_overlap(axis);
    if (overlap < edge_min) {
      edge_min = overlap;
      edge_axis = axis;
    }
    if (-overlap > max_gap) {
      max_gap = -overlap;
      gap_axis = axis;
    }
  }
  const bool edge_wins = edge_min < face_min - 1e-5f;
  const float min_overlap = edge_wins ? edge_min : face_min;
  const Vec3 mtv_axis = edge_wins ? edge_axis : face_axis;
  const float nt_overlap = axis_overlap(nt);
  const Vec3 delta = T.center - S.center;
  auto orient = [&](const Vec3& ax) {
    return ax.dot(delta) < 0.0f ? ax * -1.0f : ax;
  };
  const float side_sign = (S.center - t0).dot(nt) >= 0.0f ? 1.0f : -1.0f;
  const Vec3 n_face = orient(nt);
  const std::uint32_t tri_face_feature = view_face_feature(T, 0);

  // Face-contact discipline: when the contact region lies on the
  // triangle face (S face clipped against the triangle, an S
  // vertex projecting inside the footprint, or an S edge crossing
  // the footprint), the contact normal is the surface normal and
  // depth/separation are measured along it. The per-triangle MTV
  // at a triangle corner is a diagonal edge-edge axis whose
  // overlap can undercut the face depth by millimetres; using it
  // injects a spurious horizontal impulse into a body resting or
  // sliding on a flat surface (observed: a box crossing a
  // heightfield diagonal yawed 117 degrees). Edge-edge MTV is
  // reserved for genuine edge contacts outside the footprint.
  struct Candidate {
    Vec3 pa, pb;
    float sep;
    std::uint32_t fa, fb;
  };
  std::vector<Candidate> candidates;
  auto add_point = [&](const Vec3& pa, const Vec3& pb, float sep,
                       std::uint32_t fa, std::uint32_t fb) {
    const Vec3 pos = (pa + pb) * 0.5f;
    for (const Candidate& c : candidates) {
      const Vec3 d = (c.pa + c.pb) * 0.5f - pos;
      if (d.dot(d) < 1e-12f) return;
    }
    candidates.push_back(Candidate{pa, pb, sep, fa, fb});
  };

  bool face_contact = false;
  {
    float align = -kInf;
    const std::size_t sf = support_face(S, n_face, align);
    if (align >= 0.9f) {
      RawPair clipped;
      for (std::size_t f : gather_coplanar_faces(S, sf, cfg)) {
        add_clipped_points(T, 0, S, f, /*ref_is_a=*/false, n_face, cfg, clipped);
      }
      if (!clipped.points.empty()) face_contact = true;
      for (const LocalContactPoint& p : clipped.points) {
        add_point(to_frame(*S.inst, p.anchor_a),
                  to_frame(*T.inst, p.anchor_b), p.separation,
                  feature_id_a(p.feature_id), feature_id_b(p.feature_id));
      }
    }
  }
  // S vertices projecting inside the footprint near the plane.
  std::vector<std::pair<std::uint32_t, FaceClosest>> inside_vertices;
  for (std::uint32_t i = 0; i < S.vertices.size(); ++i) {
    const Vec3& v = S.vertices[i];
    const float plane_dist = (v - t0).dot(nt) * side_sign;
    if (plane_dist > threshold) continue;
    const FaceClosest closest = closest_point_face(T, 0, v);
    if (closest.feature == tri_face_feature) {
      face_contact = true;
      inside_vertices.push_back({i, closest});
    } else {
      // Projection within threshold of the footprint edge: the
      // vertex is over the surface union beside this triangle
      // (internal diagonal of a coplanar pair). Treat as a face
      // contact clamped to the edge instead of an edge-edge
      // contact against the internal edge, whose diagonal normal
      // would inject a spurious horizontal impulse into a body
      // resting on the surface.
      const float horiz2 = closest.dist2 - plane_dist * plane_dist;
      if (horiz2 <= threshold * threshold) {
        face_contact = true;
        inside_vertices.push_back({i, closest});
      }
    }
  }
  // S edge segments crossing the footprint near the plane:
  // clip each segment against the triangle prism (Cyrus-Beck),
  // then keep the sub-range within threshold of the plane.
  struct SegHit {
    Vec3 pa;
    std::uint32_t fa;
  };
  std::vector<SegHit> seg_hits;
  for (const auto& se : s_edges) {
    const Vec3& p0 = S.vertices[se.first];
    const Vec3& p1 = S.vertices[se.second];
    const Vec3 d = p1 - p0;
    float t_lo = 0.0f, t_hi = 1.0f;
    bool ok = true;
    for (int e = 0; e < 3 && ok; ++e) {
      const Vec3& ta = T.vertices[static_cast<std::size_t>(e)];
      const Vec3& tb = T.vertices[static_cast<std::size_t>((e + 1) % 3)];
      const Vec3& tc = T.vertices[static_cast<std::size_t>((e + 2) % 3)];
      Vec3 s = (tb - ta).cross(nt);
      if (s.dot(tc - ta) < 0.0f) s = s * -1.0f;
      // Expand the prism by the contact threshold so segments
      // passing within threshold of an internal edge take the
      // face treatment above.
      const float v0 = s.dot(p0 - ta) + threshold * s.length();
      const float vd = s.dot(d);
      if (std::fabs(vd) <= kEps) {
        if (v0 < 0.0f) ok = false;
        continue;
      }
      const float t = -v0 / vd;
      if (vd > 0.0f) {
        t_lo = std::max(t_lo, t);
      } else {
        t_hi = std::min(t_hi, t);
      }
      if (t_lo > t_hi) ok = false;
    }
    if (!ok) continue;
    const float pd0 = (p0 + d * t_lo - t0).dot(nt) * side_sign;
    const float pd1 = (p0 + d * t_hi - t0).dot(nt) * side_sign;
    if (std::min(pd0, pd1) > threshold) continue;
    // Sub-range where plane distance <= threshold.
    float u_lo = t_lo, u_hi = t_hi;
    const float pd_full0 = (p0 - t0).dot(nt) * side_sign;
    const float pd_rate = d.dot(nt) * side_sign;
    if (std::fabs(pd_rate) > kEps) {
      const float t_thr = (threshold - pd_full0) / pd_rate;
      if (pd_rate > 0.0f) {
        u_hi = std::min(u_hi, t_thr);
      } else {
        u_lo = std::max(u_lo, t_thr);
      }
    }
    if (u_lo > u_hi) continue;
    face_contact = true;
    const std::uint32_t fa = view_edge_feature(S, se.first, se.second);
    seg_hits.push_back(SegHit{p0 + d * u_lo, fa});
    if (u_hi > u_lo) seg_hits.push_back(SegHit{p0 + d * u_hi, fa});
  }

  Vec3 n{};
  float depth = 0.0f;
  bool penetrating = false;
  if (face_contact) {
    n = n_face;
    penetrating = nt_overlap >= 0.0f;
    if (penetrating) {
      // Plate depth along the surface normal: the triangle's
      // projection is a single plane value, so axis_overlap(nt)
      // is 0 whenever the plane cuts S. The translation that
      // separates S on its center side is the deepest S vertex
      // penetration past the plane.
      float min_pd = kInf;
      for (const Vec3& v : S.vertices) {
        min_pd = std::min(min_pd, (v - t0).dot(nt) * side_sign);
      }
      depth = -min_pd;
      r.separation = -depth;
    } else {
      r.separation = -nt_overlap;
      if (r.separation > threshold) return r;
    }
    r.normal = n;
    r.outcome = NarrowphaseOutcome::Contact;
    for (const auto& [i, closest] : inside_vertices) {
      add_point(S.vertices[i], closest.point,
                (closest.point - S.vertices[i]).dot(n),
                view_vertex_feature(S, i), closest.feature);
    }
    for (const SegHit& hit : seg_hits) {
      const FaceClosest clamped = closest_point_face(T, 0, hit.pa);
      add_point(hit.pa, clamped.point, (clamped.point - hit.pa).dot(n),
                hit.fa, clamped.feature);
    }
  } else {
    candidates.clear();
    penetrating = min_overlap >= 0.0f;
    if (!penetrating) {
      const GjkResult gjk = gjk_distance(S, T, cfg);
      if (!gjk.ok) {
        return fail(NarrowphaseOutcome::NarrowphaseFailed,
                    "GJK distance did not converge within iteration cap");
      }
      if (!gjk.overlapping) {
        r.separation = gjk.distance - (S.radius + T.radius);
        if (r.separation > threshold) return r;
        n = gjk.normal;
      } else {
        // SAT separates but GJK reports touching (numeric edge):
        // trust SAT; the gap axis is the contact normal.
        r.separation = max_gap;
        if (r.separation > threshold) return r;
        n = orient(gap_axis);
      }
    } else {
      n = orient(mtv_axis);
      depth = min_overlap;
      r.separation = -depth;
    }
    r.normal = n;
    r.outcome = NarrowphaseOutcome::Contact;
  }

  if (!face_contact) {
    // S vertices vs triangle (edge-contact path only; the face
    // path added its inside-footprint vertices above).
    for (std::uint32_t i = 0; i < S.vertices.size(); ++i) {
      const Vec3& v = S.vertices[i];
      const FaceClosest closest = closest_point_face(T, 0, v);
      if (penetrating) {
        const float plane_dist = (v - t0).dot(nt) * side_sign;
        if (plane_dist <= threshold && closest.feature == tri_face_feature) {
          add_point(v, closest.point, (closest.point - v).dot(n),
                    view_vertex_feature(S, i), closest.feature);
        }
      } else if (closest.dist2 <= threshold * threshold) {
        float sep = (closest.point - v).dot(n);
        if (sep < 0.0f) sep = std::sqrt(closest.dist2);
        add_point(v, closest.point, sep, view_vertex_feature(S, i),
                  closest.feature);
      }
    }
  }
  // Triangle vertices vs S.
  for (std::uint32_t i = 0; i < 3; ++i) {
    const Vec3& tv = T.vertices[i];
    if (penetrating) {
      bool inside = true;
      for (const auto& f : S.faces) {
        if (tv.dot(f.normal) > f.offset + 1e-6f) {
          inside = false;
          break;
        }
      }
      if (inside) {
        const SupportPoint sp = support_core(S, n);
        const Vec3 pa = tv + n * (sp.point.dot(n) - tv.dot(n));
        float align = 0.0f;
        const std::size_t sf = support_face(S, n, align);
        add_point(pa, tv, (tv - pa).dot(n), view_face_feature(S, sf),
                  view_vertex_feature(T, i));
      }
    } else {
      FaceClosest best;
      for (std::size_t f = 0; f < S.faces.size(); ++f) {
        const FaceClosest c = closest_point_face(S, f, tv);
        if (c.dist2 < best.dist2) best = c;
      }
      if (best.dist2 <= threshold * threshold) {
        float sep = (tv - best.point).dot(n);
        if (sep < 0.0f) sep = std::sqrt(best.dist2);
        add_point(best.point, tv, sep, best.feature,
                  view_vertex_feature(T, i));
      }
    }
  }
  // Edge-edge (genuine edge contacts only; face contacts take
  // their patch from clipping/vertex/segment points above).
  for (const auto& se : s_edges) {
    if (face_contact) break;
    for (const auto& te : t_edges) {
      Vec3 pa, pb;
      closest_segment_segment(S.vertices[se.first], S.vertices[se.second],
                              T.vertices[te.first], T.vertices[te.second], pa,
                              pb);
      const Vec3 diff = pb - pa;
      const float dist = diff.length();
      if (dist > threshold) continue;
      float sep = diff.dot(n);
      if (!penetrating && sep < 0.0f) sep = dist;
      add_point(pa, pb, sep, view_edge_feature(S, se.first, se.second),
                view_edge_feature(T, te.first, te.second));
    }
  }
  if (candidates.empty()) {
    // Fallback witness: S support vertex along n vs triangle.
    const SupportPoint sp = support_core(S, n);
    const FaceClosest closest = closest_point_face(T, 0, sp.point);
    add_point(sp.point, closest.point, r.separation,
              view_vertex_feature(S, sp.vertex), closest.feature);
  }
  if (penetrating) {
    // Deepest point attains -depth (EPA witness convention);
    // relative shallowness between points is preserved.
    float min_sep = kInf;
    for (const Candidate& c : candidates) min_sep = std::min(min_sep, c.sep);
    const float shift = -depth - min_sep;
    if (shift > 0.0f) {
      for (Candidate& c : candidates) c.sep += shift;
    } else if (min_sep < -depth) {
      r.separation = min_sep;
    }
  }
  for (const Candidate& c : candidates) {
    r.points.push_back(make_point((c.pa + c.pb) * 0.5f, n, c.sep,
                                  to_shape_local(*S.inst, c.pa),
                                  to_shape_local(*T.inst, c.pb), c.fa, c.fb,
                                  S.inst->sub_shape, T.inst->sub_shape));
  }
  (void)t1;
  (void)t2;
  return r;
}

RawPair convex_convex(const ConvexView& A, const ConvexView& B,
                      const NarrowphaseConfig& cfg) {
  // Surface triangles take the SAT path: EPA on a flat view is
  // degenerate (see convex_triangle_sat).
  if (B.kind == ConvexKind::Triangle && A.kind != ConvexKind::Triangle)
    return convex_triangle_sat(A, B, cfg);
  if (A.kind == ConvexKind::Triangle && B.kind != ConvexKind::Triangle)
    return flipped(convex_triangle_sat(B, A, cfg));
  RawPair r;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const GjkResult gjk = gjk_distance(A, B, cfg);
  if (!gjk.ok) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed,
                "GJK distance did not converge within iteration cap");
  }
  const float radius_sum = A.radius + B.radius;
  Vec3 normal{};
  Vec3 witness_a{};
  Vec3 witness_b{};
  std::vector<std::uint32_t> feature_verts_a;
  std::vector<std::uint32_t> feature_verts_b;
  if (!gjk.overlapping) {
    r.separation = gjk.distance - radius_sum;
    if (r.separation > threshold) return r;
    normal = gjk.normal;
    witness_a = gjk.witness_a;
    witness_b = gjk.witness_b;
    for (std::size_t i = 0; i < gjk.feature.size(); ++i) {
      if (gjk.weights[i] > 1e-6f) {
        feature_verts_a.push_back(gjk.simplex[gjk.feature[i]].vertex_a);
        feature_verts_b.push_back(gjk.simplex[gjk.feature[i]].vertex_b);
      }
    }
  } else {
    const EpaResult epa = epa_penetration(A, B, gjk, cfg);
    if (!epa.ok) {
      return fail(NarrowphaseOutcome::NarrowphaseFailed,
                  "EPA penetration did not converge within iteration cap");
    }
    r.separation = -(epa.depth + radius_sum);
    normal = epa.normal;
    witness_a = epa.witness_a;
    witness_b = epa.witness_b;
    feature_verts_a = epa.feature_a;
    feature_verts_b = epa.feature_b;
  }
  r.normal = normal;
  r.outcome = NarrowphaseOutcome::Contact;

  const Vec3 surf_a = witness_a + normal * A.radius;
  const Vec3 surf_b = witness_b - normal * B.radius;
  auto witness_point = [&]() {
    const std::uint32_t fa =
        classify_witness_feature(A, feature_verts_a, witness_a, cfg);
    const std::uint32_t fb =
        classify_witness_feature(B, feature_verts_b, witness_b, cfg);
    r.points.push_back(make_point((surf_a + surf_b) * 0.5f, normal, r.separation,
                                  to_shape_local(*A.inst, surf_a),
                                  to_shape_local(*B.inst, surf_b), fa, fb,
                                  A.inst->sub_shape, B.inst->sub_shape));
  };

  const bool a_faces = !A.faces.empty();
  const bool b_faces = !B.faces.empty();
  if (a_faces && b_faces) {
    float align_a = -kInf, align_b = -kInf;
    const std::size_t face_a = support_face(A, normal, align_a);
    const std::size_t face_b = support_face(B, -normal, align_b);
    // Face treatment only when some face genuinely faces the
    // contact (edge-edge / vertex-vertex contacts keep the
    // single witness point; clipping would fabricate area).
    if (std::max(align_a, align_b) >= 0.9f) {
      const bool ref_is_a = align_a >= align_b;
      const ConvexView& ref_view = ref_is_a ? A : B;
      const ConvexView& inc_view = ref_is_a ? B : A;
      const std::size_t ref_face = ref_is_a ? face_a : face_b;
      const std::size_t inc_face = ref_is_a ? face_b : face_a;
      const std::vector<std::size_t> ref_faces =
          gather_coplanar_faces(ref_view, ref_face, cfg);
      const std::vector<std::size_t> inc_faces =
          gather_coplanar_faces(inc_view, inc_face, cfg);
      for (std::size_t rf : ref_faces) {
        for (std::size_t inf : inc_faces) {
          add_clipped_points(ref_view, rf, inc_view, inf, ref_is_a, normal, cfg,
                             r);
        }
      }
      // Always include the GJK/EPA witness: clipped points'
      // separations along the normal attain -depth only when
      // the normal equals the reference face normal; the
      // witness pair attains it by construction.
      witness_point();
      return r;
    }
    witness_point();
    return r;
  }
  if (a_faces != b_faces) {
    // One rounded side (capsule): face treatment on the faced
    // side with segment witnesses (two points when the segment
    // lies along the face, one otherwise).
    const ConvexView& faced = a_faces ? A : B;
    const ConvexView& rounded = a_faces ? B : A;
    const bool faced_is_a = a_faces;
    const Vec3 to_rounded = faced_is_a ? normal : -normal;
    float align = -kInf;
    const std::size_t face = support_face(faced, to_rounded, align);
    if (align >= 0.9f && rounded.kind == ConvexKind::Capsule) {
      const std::vector<std::size_t> faces =
          gather_coplanar_faces(faced, face, cfg);
      const Vec3 seg_a = rounded.vertices[0];
      const Vec3 seg_b = rounded.vertices[1];
      const Vec3 seg_dir = seg_b - seg_a;
      const float seg_len = seg_dir.length();
      // Segment interval over the gathered faces: clip the
      // segment against each face's side-plane prism.
      bool emitted = false;
      for (std::size_t f : faces) {
        const ConvexView::Face& tri = faced.faces[f];
        float t0 = 0.0f, t1 = 1.0f;
        bool ok = seg_len > 0.0f;
        for (int e = 0; ok && e < 3; ++e) {
          const Vec3& p0 = faced.vertices[tri.v[static_cast<std::size_t>(e)]];
          const Vec3& p1 =
              faced.vertices[tri.v[static_cast<std::size_t>((e + 1) % 3)]];
          Vec3 inward = tri.normal.cross(p1 - p0);
          const float len = inward.length();
          if (len <= 0.0f) continue;
          inward = inward * (1.0f / len);
          const float d0 = (seg_a - p0).dot(inward);
          const float dd = seg_dir.dot(inward);
          if (std::fabs(dd) <= kEps) {
            if (d0 < 0.0f) ok = false;
            continue;
          }
          const float t = -d0 / dd;
          if (dd > 0.0f) t0 = std::max(t0, t);
          else t1 = std::min(t1, t);
        }
        if (!ok || t1 < t0) continue;
        for (float t : {t0, t1}) {
          const Vec3 seg_point = seg_a + seg_dir * t;
          const FaceClosest cp = closest_point_face(faced, f, seg_point);
          const float sep = (seg_point - cp.point).dot(to_rounded) - rounded.radius;
          if (sep > threshold) continue;
          const Vec3 rounded_surf = seg_point - to_rounded * rounded.radius;
          const Vec3 pa = faced_is_a ? cp.point : rounded_surf;
          const Vec3 pb = faced_is_a ? rounded_surf : cp.point;
          const std::uint32_t f_faced = cp.feature;
          const std::uint32_t f_rounded =
              capsule_feature(t, cfg.feature_endpoint_epsilon);
          r.points.push_back(make_point(
              (pa + pb) * 0.5f, normal, sep, to_shape_local(*A.inst, pa),
              to_shape_local(*B.inst, pb), faced_is_a ? f_faced : f_rounded,
              faced_is_a ? f_rounded : f_faced, A.inst->sub_shape,
              B.inst->sub_shape));
          emitted = true;
        }
      }
      if (emitted) {
        witness_point();  // attain -depth exactly (see above)
        return r;
      }
    }
    witness_point();
    return r;
  }
  witness_point();
  return r;
}

// ---------------------------------------------------------------------------
// Analytic hull pairs.
// ---------------------------------------------------------------------------

RawPair hull_plane(const ShapeInstance& hull, const ShapeInstance& plane,
                   const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 n;
  float off = 0.0f;
  plane_world(plane, n, off);
  float min_d = kInf;
  for (const Vec3& lv : hull.shape->hull_vertices) {
    const float d = n.dot(to_frame(hull, lv)) - off;
    min_d = std::min(min_d, d);
  }
  r.separation = min_d;
  if (min_d > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = -n;  // hull -> plane
  r.outcome = NarrowphaseOutcome::Contact;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  for (std::size_t i = 0; i < hull.shape->hull_vertices.size(); ++i) {
    const Vec3 v = to_frame(hull, hull.shape->hull_vertices[i]);
    const float d = n.dot(v) - off;
    if (d > threshold) continue;
    const Vec3 proj = v - n * d;
    const Vec3 pos = (v + proj) * 0.5f;
    r.points.push_back(make_point(pos, r.normal, d, hull.shape->hull_vertices[i],
                                  to_shape_local(plane, proj),
                                  static_cast<std::uint32_t>(i), 0, hull.sub_shape,
                                  plane.sub_shape));
  }
  if (r.points.empty()) {
    return fail(NarrowphaseOutcome::ContactGenerationFailed,
                "hull-plane produced no points within threshold");
  }
  return r;
}

RawPair sphere_hull(const ShapeInstance& sphere, const ShapeInstance& hull,
                    const NarrowphaseConfig& cfg, TopologyCache& cache) {
  RawPair r;
  auto view_result = make_hull_view(hull, cache);
  if (!view_result) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed,
                view_result.error().message);
  }
  const ConvexView& view = view_result.value();
  const Vec3 c = sphere.position;
  const float radius = sphere.shape->radius;
  // Inside test via face planes.
  float min_face_dist = kInf;
  std::size_t min_face = 0;
  bool inside = true;
  for (std::size_t f = 0; f < view.faces.size(); ++f) {
    const float d = view.faces[f].offset - view.faces[f].normal.dot(c);
    if (d < min_face_dist) {
      min_face_dist = d;
      min_face = f;
    }
    if (d < -kEps) inside = false;
  }
  if (inside) {
    const float depth = min_face_dist + radius;
    r.separation = -depth;
    const Vec3 fn = view.faces[min_face].normal;
    r.normal = -fn;  // sphere -> hull
    r.outcome = NarrowphaseOutcome::Contact;
    const Vec3 surf = c + fn * radius;
    const Vec3 proj = c + fn * min_face_dist;
    r.points.push_back(make_point((surf + proj) * 0.5f, r.normal, r.separation,
                                  to_shape_local(sphere, surf),
                                  to_shape_local(hull, proj), 0,
                                  view_face_feature(view, min_face),
                                  sphere.sub_shape, hull.sub_shape));
    return r;
  }
  FaceClosest best;
  std::size_t best_face = 0;
  for (std::size_t f = 0; f < view.faces.size(); ++f) {
    const FaceClosest cp = closest_point_face(view, f, c);
    if (cp.dist2 < best.dist2) {
      best = cp;
      best_face = f;
    }
  }
  const float dist = std::sqrt(best.dist2);
  r.separation = dist - radius;
  if (r.separation > static_cast<float>(cfg.contact_threshold_m)) return r;
  Vec3 normal;
  if (dist > kEps) {
    normal = (best.point - c) * (1.0f / dist);  // sphere -> hull
  } else {
    normal = -view.faces[best_face].normal;
  }
  r.normal = normal;
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 surf = c + normal * radius;
  r.points.push_back(make_point((surf + best.point) * 0.5f, normal, r.separation,
                                to_shape_local(sphere, surf),
                                to_shape_local(hull, best.point), 0, best.feature,
                                sphere.sub_shape, hull.sub_shape));
  return r;
}

// ---------------------------------------------------------------------------
// Triangle machinery (mesh / heightfield surface pairs).
// ---------------------------------------------------------------------------

struct FrameTri {
  Vec3 v[3];
  Vec3 normal{};  // winding normal (front side)
  float offset = 0.0f;
  std::uint32_t index = 0;
  bool degenerate = false;
};

FrameTri make_frame_tri(const Vec3& v0, const Vec3& v1, const Vec3& v2,
                        std::uint32_t index) {
  FrameTri tri;
  tri.v[0] = v0;
  tri.v[1] = v1;
  tri.v[2] = v2;
  tri.index = index;
  const Vec3 n = (v1 - v0).cross(v2 - v0);
  const float len = n.length();
  if (len <= 0.0f || !std::isfinite(len)) {
    tri.degenerate = true;
    tri.normal = Vec3{0.0f, 1.0f, 0.0f};
    tri.offset = v0.y;
    return tri;
  }
  tri.normal = n * (1.0f / len);
  tri.offset = tri.normal.dot(v0);
  return tri;
}

// Closest point on a frame triangle; sub-feature: 0 face,
// 1..3 edge opposite vertex (sub-1), 4..6 vertex (sub-4).
struct TriClosest {
  Vec3 point{};
  std::uint32_t sub = 0;
  float dist2 = kInf;
  float bary[3] = {0.0f, 0.0f, 0.0f};
};

TriClosest closest_point_tri(const FrameTri& tri, const Vec3& p) {
  const Vec3& a = tri.v[0];
  const Vec3& b = tri.v[1];
  const Vec3& c = tri.v[2];
  const Vec3 ab = b - a, ac = c - a, ap = p - a;
  const float d1 = ab.dot(ap), d2 = ac.dot(ap);
  TriClosest out;
  auto finish = [&](const Vec3& point, std::uint32_t sub, float wa, float wb,
                    float wc) {
    out.point = point;
    out.sub = sub;
    out.bary[0] = wa;
    out.bary[1] = wb;
    out.bary[2] = wc;
    const Vec3 d = point - p;
    out.dist2 = d.dot(d);
    return out;
  };
  if (d1 <= 0.0f && d2 <= 0.0f) return finish(a, 4, 1.0f, 0.0f, 0.0f);
  const Vec3 bp = p - b;
  const float d3 = ab.dot(bp), d4 = ac.dot(bp);
  if (d3 >= 0.0f && d4 <= d3) return finish(b, 5, 0.0f, 1.0f, 0.0f);
  const float vc = d1 * d4 - d3 * d2;
  if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
    const float v = d1 / (d1 - d3);
    return finish(a + ab * v, 3, 1.0f - v, v, 0.0f);  // edge opp vertex 2
  }
  const Vec3 cp = p - c;
  const float d5 = ab.dot(cp), d6 = ac.dot(cp);
  if (d6 >= 0.0f && d5 <= d6) return finish(c, 6, 0.0f, 0.0f, 1.0f);
  const float vb = d5 * d2 - d1 * d6;
  if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
    const float w = d2 / (d2 - d6);
    return finish(a + ac * w, 2, 1.0f - w, 0.0f, w);  // edge opp vertex 1
  }
  const float va = d3 * d6 - d5 * d4;
  if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
    const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return finish(b + (c - b) * w, 1, 0.0f, 1.0f - w, w);  // edge opp vertex 0
  }
  const float inv = 1.0f / (va + vb + vc);
  const float v = vb * inv, w = vc * inv;
  return finish(a + ab * v + ac * w, 0, 1.0f - v - w, v, w);
}

// Segment vs triangle closest points by feature enumeration.
struct SegTriClosest {
  float dist = kInf;
  Vec3 seg_point{};
  Vec3 tri_point{};
  float seg_t = 0.0f;
  std::uint32_t tri_sub = 0;
};

SegTriClosest segment_triangle_closest(const Vec3& a, const Vec3& b,
                                       const FrameTri& tri) {
  SegTriClosest best;
  auto consider = [&](float dist2, const Vec3& sp, const Vec3& tp, float t,
                      std::uint32_t sub) {
    const float d = std::sqrt(std::max(0.0f, dist2));
    if (d < best.dist) {
      best.dist = d;
      best.seg_point = sp;
      best.tri_point = tp;
      best.seg_t = t;
      best.tri_sub = sub;
    }
  };
  // Segment-plane intersection inside the triangle.
  const float da = tri.normal.dot(a) - tri.offset;
  const float db = tri.normal.dot(b) - tri.offset;
  if ((da <= 0.0f && db >= 0.0f) || (da >= 0.0f && db <= 0.0f)) {
    const float denom = da - db;
    if (std::fabs(denom) > 0.0f) {
      const float t = da / denom;
      const Vec3 hit = a + (b - a) * t;
      const TriClosest tc = closest_point_tri(tri, hit);
      if (tc.dist2 <= kEps * kEps) consider(0.0f, hit, hit, t, tc.sub);
    }
  }
  for (float t : {0.0f, 1.0f}) {
    const Vec3 p = t == 0.0f ? a : b;
    const TriClosest tc = closest_point_tri(tri, p);
    consider(tc.dist2, p, tc.point, t, tc.sub);
  }
  for (int i = 0; i < 3; ++i) {
    Vec3 closest;
    const float t = closest_point_segment(tri.v[i], a, b, closest);
    const Vec3 d = closest - tri.v[i];
    consider(d.dot(d), closest, tri.v[i], t, 4u + static_cast<std::uint32_t>(i));
  }
  for (int e = 0; e < 3; ++e) {
    float s = 0.0f, t = 0.0f;
    Vec3 c1, c2;
    const float d2 = segment_segment_closest(
        a, b, tri.v[e], tri.v[(e + 1) % 3], s, t, c1, c2);
    const std::uint32_t missing = static_cast<std::uint32_t>((e + 2) % 3);
    consider(d2, c1, c2, s, 1u + missing);
  }
  return best;
}

// Sphere vs triangle with signed-plane surface semantics: the
// triangle front side is its winding normal; a center behind the
// plane inside the prism is pushed back to the front (depth =
// radius - signed distance), matching sphere-plane semantics.
RawPair sphere_triangle(const ShapeInstance& sphere, const FrameTri& tri,
                        const ShapeInstance& owner,
                        const NarrowphaseConfig& cfg) {
  RawPair r;
  const float radius = sphere.shape->radius;
  const Vec3 c = sphere.position;
  const TriClosest tc = closest_point_tri(tri, c);
  const float dist = std::sqrt(tc.dist2);
  const float signed_dist = tri.normal.dot(c) - tri.offset;
  const bool interior = tc.sub == 0;
  float sep;
  Vec3 normal;
  if (interior) {
    sep = signed_dist - radius;
    normal = -tri.normal;  // sphere -> triangle
  } else {
    sep = dist - radius;
    normal = dist > kEps ? (tc.point - c) * (1.0f / dist) : -tri.normal;
  }
  r.separation = sep;
  if (sep > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = normal;
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 surf = c + normal * radius;
  r.points.push_back(make_point((surf + tc.point) * 0.5f, normal, sep,
                                to_shape_local(sphere, surf),
                                to_shape_local(owner, tc.point), 0,
                                triangle_feature(tri.index, tc.sub),
                                sphere.sub_shape, owner.sub_shape));
  return r;
}

// Capsule vs triangle: prism-interval witnesses when the segment
// passes over the triangle (signed surface semantics), closest
// features otherwise.
RawPair capsule_triangle(const ShapeInstance& capsule, const FrameTri& tri,
                         const ShapeInstance& owner,
                         const NarrowphaseConfig& cfg) {
  RawPair r;
  const float radius = capsule.shape->radius;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  Vec3 a, b;
  capsule_segment(capsule, a, b);
  const Vec3 seg_dir = b - a;
  // Clip the segment against the triangle prism (side planes
  // through edges, normals perpendicular to the triangle plane).
  float t0 = 0.0f, t1 = 1.0f;
  bool prism_ok = true;
  for (int e = 0; e < 3 && prism_ok; ++e) {
    const Vec3& p0 = tri.v[e];
    const Vec3& p1 = tri.v[(e + 1) % 3];
    Vec3 inward = tri.normal.cross(p1 - p0);
    const float len = inward.length();
    if (len <= 0.0f) continue;
    inward = inward * (1.0f / len);
    const float d0 = (a - p0).dot(inward);
    const float dd = seg_dir.dot(inward);
    if (std::fabs(dd) <= kEps) {
      if (d0 < 0.0f) prism_ok = false;
      continue;
    }
    const float t = -d0 / dd;
    if (dd > 0.0f) t0 = std::max(t0, t);
    else t1 = std::min(t1, t);
  }
  if (prism_ok && t1 >= t0) {
    const float sd0 = tri.normal.dot(a + seg_dir * t0) - tri.offset;
    const float sd1 = tri.normal.dot(a + seg_dir * t1) - tri.offset;
    const float sd_min = std::min(sd0, sd1);
    r.separation = sd_min - radius;
    if (r.separation > threshold) return r;
    r.normal = -tri.normal;  // capsule -> triangle
    r.outcome = NarrowphaseOutcome::Contact;
    // Two witnesses at the interval ends when the segment lies
    // along the face (both ends within the contact band of the
    // deepest); otherwise the deepest end only. The relative
    // band in post-processing makes the final call; emit both
    // ends whose separation is within threshold.
    for (float t : {t0, t1}) {
      const Vec3 seg_point = a + seg_dir * t;
      const float sd = tri.normal.dot(seg_point) - tri.offset;
      const float sep = sd - radius;
      if (sep > threshold) continue;
      const Vec3 tri_point = seg_point - tri.normal * sd;
      const TriClosest tc = closest_point_tri(tri, tri_point);
      const Vec3 surf = seg_point - tri.normal * radius;
      r.points.push_back(make_point(
          (surf + tc.point) * 0.5f, r.normal, sep, to_shape_local(capsule, surf),
          to_shape_local(owner, tc.point),
          capsule_feature(t, cfg.feature_endpoint_epsilon),
          triangle_feature(tri.index, tc.sub), capsule.sub_shape,
          owner.sub_shape));
    }
    if (r.points.empty()) {
      return fail(NarrowphaseOutcome::ContactGenerationFailed,
                  "capsule-triangle prism interval produced no points");
    }
    return r;
  }
  const SegTriClosest st = segment_triangle_closest(a, b, tri);
  r.separation = st.dist - radius;
  if (r.separation > threshold) return r;
  Vec3 normal;
  if (st.dist > kEps) {
    normal = (st.tri_point - st.seg_point) * (1.0f / st.dist);
  } else {
    normal = -tri.normal;
  }
  r.normal = normal;
  r.outcome = NarrowphaseOutcome::Contact;
  const Vec3 surf = st.seg_point + normal * radius;
  r.points.push_back(make_point(
      (surf + st.tri_point) * 0.5f, normal, r.separation,
      to_shape_local(capsule, surf), to_shape_local(owner, st.tri_point),
      capsule_feature(st.seg_t, cfg.feature_endpoint_epsilon),
      triangle_feature(tri.index, st.tri_sub), capsule.sub_shape,
      owner.sub_shape));
  return r;
}

// Triangle vs plane (normal = triangle -> plane).
RawPair triangle_plane(const FrameTri& tri, const ShapeInstance& owner,
                       const ShapeInstance& plane, const NarrowphaseConfig& cfg) {
  RawPair r;
  Vec3 n;
  float off = 0.0f;
  plane_world(plane, n, off);
  float min_d = kInf;
  for (int i = 0; i < 3; ++i) min_d = std::min(min_d, n.dot(tri.v[i]) - off);
  r.separation = min_d;
  if (min_d > static_cast<float>(cfg.contact_threshold_m)) return r;
  r.normal = -n;  // triangle -> plane
  r.outcome = NarrowphaseOutcome::Contact;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  for (int i = 0; i < 3; ++i) {
    const float d = n.dot(tri.v[i]) - off;
    if (d > threshold) continue;
    const Vec3 proj = tri.v[i] - n * d;
    r.points.push_back(make_point(
        (tri.v[i] + proj) * 0.5f, r.normal, d, to_shape_local(owner, tri.v[i]),
        to_shape_local(plane, proj),
        triangle_feature(tri.index, 4u + static_cast<std::uint32_t>(i)), 0,
        owner.sub_shape, plane.sub_shape));
  }
  return r;
}

// Triangle vs triangle via SAT (2 face normals + 9 edge axes).
RawPair triangle_triangle(const FrameTri& ta, const ShapeInstance& owner_a,
                          const FrameTri& tb, const ShapeInstance& owner_b,
                          const NarrowphaseConfig& cfg) {
  RawPair r;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const Vec3 ca = (ta.v[0] + ta.v[1] + ta.v[2]) * (1.0f / 3.0f);
  const Vec3 cb = (tb.v[0] + tb.v[1] + tb.v[2]) * (1.0f / 3.0f);
  const Vec3 d = cb - ca;
  float min_overlap = kInf;
  float max_gap = -kInf;
  Vec3 best_axis = ta.normal;
  auto test_axis = [&](const Vec3& raw) {
    const float len = raw.length();
    if (len <= static_cast<float>(cfg.sat_axis_epsilon)) return;
    const Vec3 axis = raw * (1.0f / len);
    float min_a = kInf, max_a = -kInf, min_b = kInf, max_b = -kInf;
    for (int i = 0; i < 3; ++i) {
      min_a = std::min(min_a, axis.dot(ta.v[i]));
      max_a = std::max(max_a, axis.dot(ta.v[i]));
      min_b = std::min(min_b, axis.dot(tb.v[i]));
      max_b = std::max(max_b, axis.dot(tb.v[i]));
    }
    // Push-out depth along this axis (distance to move B out of
    // A's interval on the nearer side). The interval-overlap
    // length would read 0 whenever one projection contains the
    // other -- generic for zero-thickness triangles.
    const float push = std::min(max_a - min_b, max_b - min_a);
    if (push < 0.0f) {
      max_gap = std::max(max_gap, -push);
    } else if (push < min_overlap) {
      min_overlap = push;
      best_axis = axis;
    }
  };
  test_axis(ta.normal);
  test_axis(tb.normal);
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      test_axis((ta.v[(i + 1) % 3] - ta.v[i])
                    .cross(tb.v[(j + 1) % 3] - tb.v[j]));
    }
  }
  if (max_gap > 0.0f) {
    r.separation = max_gap;
    if (max_gap > threshold) return r;
    // Proximity: closest-feature points.
    r.normal = d.dot(d) > 0.0f ? d.normalized() : ta.normal;
    r.outcome = NarrowphaseOutcome::Contact;
    auto add_closest = [&](const Vec3& pa, std::uint32_t fa, const Vec3& pb,
                           std::uint32_t fb) {
      const Vec3 delta = pb - pa;
      const float dist = delta.length();
      if (dist > threshold) return;
      const Vec3 n = dist > kEps ? delta * (1.0f / dist) : r.normal;
      r.points.push_back(make_point((pa + pb) * 0.5f, n, dist,
                                    to_shape_local(owner_a, pa),
                                    to_shape_local(owner_b, pb), fa, fb,
                                    owner_a.sub_shape, owner_b.sub_shape));
    };
    for (int i = 0; i < 3; ++i) {
      const TriClosest tc = closest_point_tri(tb, ta.v[i]);
      add_closest(ta.v[i], triangle_feature(ta.index, 4u + i), tc.point,
                  triangle_feature(tb.index, tc.sub));
      const TriClosest tc2 = closest_point_tri(ta, tb.v[i]);
      add_closest(tc2.point, triangle_feature(ta.index, tc2.sub), tb.v[i],
                  triangle_feature(tb.index, 4u + i));
    }
    for (int i = 0; i < 3; ++i) {
      for (int j = 0; j < 3; ++j) {
        float s = 0.0f, t = 0.0f;
        Vec3 c1, c2;
        segment_segment_closest(ta.v[i], ta.v[(i + 1) % 3], tb.v[j],
                                tb.v[(j + 1) % 3], s, t, c1, c2);
        add_closest(c1, triangle_feature(ta.index, 1u + (i + 2) % 3), c2,
                    triangle_feature(tb.index, 1u + (j + 2) % 3));
      }
    }
    if (r.points.empty()) {
      // SAT says proximity but no feature pair is within the
      // threshold: report the SAT gap honestly as NoContact.
      r.outcome = NarrowphaseOutcome::NoContact;
      r.separation = max_gap;
    }
    return r;
  }
  // Penetrating: depth = minimum SAT push-out.
  const float depth = std::max(0.0f, min_overlap);
  Vec3 n = best_axis;
  if (n.dot(d) < 0.0f) n = -n;
  r.separation = -depth;
  r.normal = n;
  r.outcome = NarrowphaseOutcome::Contact;
  auto add_point = [&](const Vec3& pa, std::uint32_t fa, const Vec3& pb,
                       std::uint32_t fb) {
    // Per-point separation along the manifold normal, clamped
    // to [-depth, threshold] so the manifold separation equals
    // the SAT depth (Phase A convention).
    const float sep = std::clamp((pb - pa).dot(n), -depth, threshold);
    r.points.push_back(make_point((pa + pb) * 0.5f, n, sep,
                                  to_shape_local(owner_a, pa),
                                  to_shape_local(owner_b, pb), fa, fb,
                                  owner_a.sub_shape, owner_b.sub_shape));
  };
  // Vertices on the solid side of the other triangle's plane
  // (signed distance <= threshold) whose plane projection lies
  // inside the other triangle: witnesses of the interpenetration.
  for (int i = 0; i < 3; ++i) {
    const float sa = tb.normal.dot(ta.v[i]) - tb.offset;
    if (sa <= threshold) {
      const TriClosest tc = closest_point_tri(tb, ta.v[i]);
      if (std::fabs(tc.dist2 - sa * sa) <= 1e-6f * (1.0f + sa * sa)) {
        add_point(ta.v[i], triangle_feature(ta.index, 4u + i), tc.point,
                  triangle_feature(tb.index, tc.sub));
      }
    }
    const float sb = ta.normal.dot(tb.v[i]) - ta.offset;
    if (sb <= threshold) {
      const TriClosest tc2 = closest_point_tri(ta, tb.v[i]);
      if (std::fabs(tc2.dist2 - sb * sb) <= 1e-6f * (1.0f + sb * sb)) {
        add_point(tc2.point, triangle_feature(ta.index, tc2.sub), tb.v[i],
                  triangle_feature(tb.index, 4u + i));
      }
    }
  }
  // Edge-plane crossings (intersection rim points).
  auto edge_crossings = [&](const FrameTri& from, const ShapeInstance& owner_from,
                            const FrameTri& to, const ShapeInstance& owner_to,
                            bool from_is_a) {
    for (int e = 0; e < 3; ++e) {
      const Vec3& p0 = from.v[e];
      const Vec3& p1 = from.v[(e + 1) % 3];
      const float d0 = to.normal.dot(p0) - to.offset;
      const float d1 = to.normal.dot(p1) - to.offset;
      if ((d0 < 0.0f && d1 < 0.0f) || (d0 > 0.0f && d1 > 0.0f)) continue;
      if (std::fabs(d0 - d1) <= 0.0f) continue;
      const float t = d0 / (d0 - d1);
      const Vec3 hit = p0 + (p1 - p0) * t;
      const TriClosest tc = closest_point_tri(to, hit);
      if (tc.dist2 > kEps * kEps) continue;
      const std::uint32_t f_from =
          triangle_feature(from.index, 1u + (e + 2) % 3);
      const std::uint32_t f_to = triangle_feature(to.index, tc.sub);
      // Crossing points lie on both surfaces; they witness the
      // interpenetration at the full SAT depth.
      if (from_is_a) {
        r.points.push_back(make_point(hit, n, -depth,
                                      to_shape_local(owner_a, hit),
                                      to_shape_local(owner_b, hit), f_from,
                                      f_to, owner_a.sub_shape,
                                      owner_b.sub_shape));
      } else {
        r.points.push_back(make_point(hit, n, -depth,
                                      to_shape_local(owner_a, hit),
                                      to_shape_local(owner_b, hit), f_to,
                                      f_from, owner_a.sub_shape,
                                      owner_b.sub_shape));
      }
      (void)owner_from;
      (void)owner_to;
    }
  };
  edge_crossings(ta, owner_a, tb, owner_b, true);
  edge_crossings(tb, owner_b, ta, owner_a, false);
  if (r.points.empty()) {
    return fail(NarrowphaseOutcome::ContactGenerationFailed,
                "triangle-triangle SAT reports penetration but no witness "
                "points were generated");
  }
  return r;
}

// ---------------------------------------------------------------------------
// Surface drivers: shape vs mesh / heightfield triangle sets.
// Results accumulate in (shape -> surface) orientation; the
// dispatcher flips when the surface is pair A.
// ---------------------------------------------------------------------------

struct SurfaceAccum {
  std::vector<LocalContactPoint> points;
  float min_separation = kInf;
  bool any_contact = false;
  std::size_t pairs_tested = 0;
  bool capacity_exceeded = false;
  std::optional<RawPair> hard_failure;

  // Returns false when accumulation must stop (hard failure or
  // capacity exceeded).
  bool add(RawPair&& tri_result, const NarrowphaseConfig& /*cfg*/) {
    if (tri_result.outcome == NarrowphaseOutcome::Contact) {
      any_contact = true;
      min_separation = std::min(min_separation, tri_result.separation);
      for (LocalContactPoint& p : tri_result.points) {
        points.push_back(std::move(p));
      }
      return true;
    }
    if (tri_result.outcome == NarrowphaseOutcome::NoContact) {
      min_separation = std::min(min_separation, tri_result.separation);
      return true;
    }
    hard_failure = std::move(tri_result);
    return false;
  }

  bool count_pair(const NarrowphaseConfig& cfg) {
    ++pairs_tested;
    if (pairs_tested > cfg.max_triangle_pairs) {
      capacity_exceeded = true;
      return false;
    }
    return true;
  }

  RawPair finish(float fallback_separation) const {
    if (hard_failure.has_value()) return hard_failure.value();
    if (capacity_exceeded) {
      return fail(NarrowphaseOutcome::CapacityExceeded,
                  "triangle pair count " + std::to_string(pairs_tested) +
                      " exceeds max_triangle_pairs");
    }
    RawPair r;
    r.separation =
        min_separation == kInf ? fallback_separation : min_separation;
    if (!any_contact) return r;
    r.outcome = NarrowphaseOutcome::Contact;
    r.points = points;
    // Manifold normal = deepest point's normal (post-processing
    // in collide_pair recomputes it from the reduced set).
    const LocalContactPoint* deepest = &r.points.front();
    for (const LocalContactPoint& p : r.points) {
      if (p.separation < deepest->separation) deepest = &p;
    }
    r.normal = deepest->normal;
    return r;
  }
};

// One triangle vs a non-surface shape (normal = shape -> surface).
RawPair shape_vs_triangle(const ShapeInstance& shape, const FrameTri& tri,
                          const ShapeInstance& owner,
                          const NarrowphaseConfig& cfg, TopologyCache& cache) {
  if (tri.degenerate) {
    // Zero-area triangle: no surface. Treat the longest edge as
    // a segment core so proximity to the sliver is still judged
    // geometrically instead of silently skipped.
    int longest = 0;
    float best_len2 = -1.0f;
    for (int e = 0; e < 3; ++e) {
      const Vec3 d = tri.v[(e + 1) % 3] - tri.v[e];
      if (d.dot(d) > best_len2) {
        best_len2 = d.dot(d);
        longest = e;
      }
    }
    ConvexView seg;
    seg.kind = ConvexKind::Hull;  // topology-less segment view
    seg.inst = &owner;
    seg.vertices = {tri.v[longest], tri.v[(longest + 1) % 3]};
    seg.center = (seg.vertices[0] + seg.vertices[1]) * 0.5f;
    auto view = make_convex_view(shape, cache);
    if (!view) {
      return fail(NarrowphaseOutcome::NarrowphaseFailed, view.error().message);
    }
    RawPair r = convex_convex(view.value(), seg, cfg);
    // Remap segment features into the triangle feature space.
    for (LocalContactPoint& p : r.points) {
      p.feature_id = make_feature_id(
          feature_id_a(p.feature_id),
          triangle_feature(tri.index, 1u + static_cast<std::uint32_t>((longest + 2) % 3)));
    }
    return r;
  }
  switch (shape.shape->kind) {
    case ShapeKind::Sphere: return sphere_triangle(shape, tri, owner, cfg);
    case ShapeKind::Capsule: return capsule_triangle(shape, tri, owner, cfg);
    case ShapeKind::Plane: return flipped(triangle_plane(tri, owner, shape, cfg));
    case ShapeKind::Box:
    case ShapeKind::ConvexHull: {
      auto view = make_convex_view(shape, cache);
      if (!view) {
        return fail(NarrowphaseOutcome::NarrowphaseFailed, view.error().message);
      }
      const ConvexView tri_view =
          make_triangle_view(owner, tri.v[0], tri.v[1], tri.v[2], tri.index);
      return convex_convex(view.value(), tri_view, cfg);
    }
    default:
      return fail(NarrowphaseOutcome::NarrowphaseFailed,
                  std::string("shape_vs_triangle: unexpected kind ") +
                      to_string(shape.shape->kind));
  }
}

// Frame-space AABB of an instance (Plane: unbounded -> nullopt).
std::optional<std::pair<Vec3, Vec3>> frame_aabb(const ShapeInstance& inst) {
  auto bounds = shape_world_bounds(*inst.shape, inst.position, inst.orientation);
  if (!bounds) return std::nullopt;
  return std::pair{bounds.value().min, bounds.value().max};
}

float aabb_gap(const std::pair<Vec3, Vec3>& a, const std::pair<Vec3, Vec3>& b) {
  float gap2 = 0.0f;
  for (int i = 0; i < 3; ++i) {
    const float d = std::max({comp(a.first, i) - comp(b.second, i),
                              comp(b.first, i) - comp(a.second, i), 0.0f});
    gap2 += d * d;
  }
  return std::sqrt(gap2);
}

// Transforms a frame AABB into an instance's local frame AABB
// (conservative corner transform).
std::pair<Vec3, Vec3> aabb_to_local(const ShapeInstance& inst,
                                    const std::pair<Vec3, Vec3>& frame_box) {
  Vec3 mn{kInf, kInf, kInf}, mx{-kInf, -kInf, -kInf};
  for (int i = 0; i < 8; ++i) {
    const Vec3 corner{(i & 1) ? frame_box.second.x : frame_box.first.x,
                      (i & 2) ? frame_box.second.y : frame_box.first.y,
                      (i & 4) ? frame_box.second.z : frame_box.first.z};
    const Vec3 local = to_shape_local(inst, corner);
    mn = Vec3{std::min(mn.x, local.x), std::min(mn.y, local.y),
              std::min(mn.z, local.z)};
    mx = Vec3{std::max(mx.x, local.x), std::max(mx.y, local.y),
              std::max(mx.z, local.z)};
  }
  return {mn, mx};
}

bool aabb_overlaps(const Vec3& amin, const Vec3& amax, const Vec3& bmin,
                   const Vec3& bmax) {
  return amin.x <= bmax.x && amax.x >= bmin.x && amin.y <= bmax.y &&
         amax.y >= bmin.y && amin.z <= bmax.z && amax.z >= bmin.z;
}

FrameTri mesh_frame_tri(const ShapeInstance& mesh, std::uint32_t tri_index) {
  const auto& tri = mesh.shape->mesh_triangles[tri_index];
  return make_frame_tri(to_frame(mesh, mesh.shape->mesh_vertices[tri[0]]),
                        to_frame(mesh, mesh.shape->mesh_vertices[tri[1]]),
                        to_frame(mesh, mesh.shape->mesh_vertices[tri[2]]),
                        tri_index);
}

// BVH traversal collecting triangle indices overlapping a local
// AABB. Returns false on capacity overflow (counted in accum).
bool mesh_collect_triangles(const ShapeInstance& mesh,
                            const std::pair<Vec3, Vec3>& local_box,
                            const NarrowphaseConfig& cfg, SurfaceAccum& accum,
                            std::vector<std::uint32_t>& out_tris) {
  const CookedShape& shape = *mesh.shape;
  if (shape.mesh_bvh.empty()) {
    // Hand-built shape without a BVH: linear fallback (never a
    // silent empty candidate set).
    for (std::uint32_t i = 0; i < shape.mesh_triangles.size(); ++i) {
      if (!accum.count_pair(cfg)) return false;
      out_tris.push_back(i);
    }
    return true;
  }
  std::vector<std::uint32_t> stack{0};
  while (!stack.empty()) {
    const std::uint32_t node_index = stack.back();
    stack.pop_back();
    const MeshBvhNode& node = shape.mesh_bvh[node_index];
    if (!aabb_overlaps(node.min, node.max, local_box.first, local_box.second))
      continue;
    if (node.count > 0) {
      for (std::uint32_t i = 0; i < node.count; ++i) {
        if (!accum.count_pair(cfg)) return false;
        out_tris.push_back(shape.mesh_bvh_triangles[node.first + i]);
      }
    } else {
      stack.push_back(node.left);
      stack.push_back(node.right);
    }
  }
  std::sort(out_tris.begin(), out_tris.end());
  return true;
}

RawPair shape_vs_mesh(const ShapeInstance& shape, const ShapeInstance& mesh,
                      const NarrowphaseConfig& cfg, TopologyCache& cache) {
  if (std::string err = cache.surface_error(*mesh.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  SurfaceAccum accum;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  std::vector<std::uint32_t> tris;
  float fallback_sep = kInf;
  if (shape.shape->kind == ShapeKind::Plane) {
    // Unbounded query: traverse with plane-distance pruning on
    // node AABBs transformed to frame space.
    Vec3 n;
    float off = 0.0f;
    plane_world(shape, n, off);
    const CookedShape& ms = *mesh.shape;
    if (!ms.mesh_bvh.empty()) {
      std::vector<std::uint32_t> stack{0};
      while (!stack.empty()) {
        const std::uint32_t node_index = stack.back();
        stack.pop_back();
        const MeshBvhNode& node = ms.mesh_bvh[node_index];
        float min_d = kInf;
        for (int i = 0; i < 8; ++i) {
          const Vec3 corner{(i & 1) ? node.max.x : node.min.x,
                            (i & 2) ? node.max.y : node.min.y,
                            (i & 4) ? node.max.z : node.min.z};
          min_d = std::min(min_d, n.dot(to_frame(mesh, corner)) - off);
        }
        if (min_d > threshold) {
          accum.min_separation = std::min(accum.min_separation, min_d);
          continue;
        }
        if (node.count > 0) {
          for (std::uint32_t i = 0; i < node.count; ++i) {
            if (!accum.count_pair(cfg)) break;
            tris.push_back(ms.mesh_bvh_triangles[node.first + i]);
          }
          if (accum.capacity_exceeded) break;
        } else {
          stack.push_back(node.left);
          stack.push_back(node.right);
        }
      }
      std::sort(tris.begin(), tris.end());
    }
  } else {
    const auto shape_box = frame_aabb(shape);
    const auto mesh_box = frame_aabb(mesh);
    if (!shape_box || !mesh_box) {
      return fail(NarrowphaseOutcome::NarrowphaseFailed,
                  "shape_vs_mesh: unbounded shape bounds");
    }
    fallback_sep = aabb_gap(*shape_box, *mesh_box);
    std::pair<Vec3, Vec3> expanded = *shape_box;
    expanded.first = expanded.first - Vec3{threshold, threshold, threshold};
    expanded.second = expanded.second + Vec3{threshold, threshold, threshold};
    const auto local_box = aabb_to_local(mesh, expanded);
    if (!mesh_collect_triangles(mesh, local_box, cfg, accum, tris)) {
      return accum.finish(fallback_sep);
    }
  }
  for (std::uint32_t tri_index : tris) {
    const FrameTri tri = mesh_frame_tri(mesh, tri_index);
    if (!accum.add(shape_vs_triangle(shape, tri, mesh, cfg, cache), cfg)) break;
  }
  return accum.finish(fallback_sep);
}

// Heightfield cell triangles in frame space. Grid local coords:
// x = gx * cell_size, z = gz * cell_size_z, y = heights[gz*nx+gx].
FrameTri heightfield_frame_tri(const ShapeInstance& hf, std::uint32_t cx,
                               std::uint32_t cz, int half) {
  const CookedShape& s = *hf.shape;
  auto vertex = [&](std::uint32_t gx, std::uint32_t gz) {
    return Vec3{static_cast<float>(gx) * s.cell_size,
                s.heights[gz * s.grid_nx + gx],
                static_cast<float>(gz) * s.cell_size_z};
  };
  const Vec3 v00 = vertex(cx, cz);
  const Vec3 v10 = vertex(cx + 1, cz);
  const Vec3 v01 = vertex(cx, cz + 1);
  const Vec3 v11 = vertex(cx + 1, cz + 1);
  const std::uint32_t tri_index =
      (cz * (s.grid_nx - 1) + cx) * 2u + static_cast<std::uint32_t>(half);
  // Winding chosen for +Y geometric normal on flat ground.
  if (half == 0) {
    return make_frame_tri(to_frame(hf, v00), to_frame(hf, v01), to_frame(hf, v10),
                          tri_index);
  }
  return make_frame_tri(to_frame(hf, v10), to_frame(hf, v01), to_frame(hf, v11),
                        tri_index);
}

// Cell index range overlapped by a local AABB (clamped to grid).
bool heightfield_cell_range(const CookedShape& s,
                            const std::pair<Vec3, Vec3>& local_box,
                            std::uint32_t& cx0, std::uint32_t& cx1,
                            std::uint32_t& cz0, std::uint32_t& cz1) {
  if (s.grid_nx < 2 || s.grid_nz < 2) return false;
  const float max_x = static_cast<float>(s.grid_nx - 1) * s.cell_size;
  const float max_z = static_cast<float>(s.grid_nz - 1) * s.cell_size_z;
  if (local_box.second.x < 0.0f || local_box.first.x > max_x ||
      local_box.second.z < 0.0f || local_box.first.z > max_z)
    return false;
  auto clamp_cell = [](float v, float cell, std::uint32_t cells) {
    const int idx = static_cast<int>(std::floor(v / cell));
    return static_cast<std::uint32_t>(
        std::clamp(idx, 0, static_cast<int>(cells) - 1));
  };
  cx0 = clamp_cell(local_box.first.x, s.cell_size, s.grid_nx - 1);
  cx1 = clamp_cell(local_box.second.x, s.cell_size, s.grid_nx - 1);
  cz0 = clamp_cell(local_box.first.z, s.cell_size_z, s.grid_nz - 1);
  cz1 = clamp_cell(local_box.second.z, s.cell_size_z, s.grid_nz - 1);
  return true;
}

RawPair shape_vs_heightfield(const ShapeInstance& shape,
                             const ShapeInstance& hf,
                             const NarrowphaseConfig& cfg,
                             TopologyCache& cache) {
  if (std::string err = cache.surface_error(*hf.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  SurfaceAccum accum;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  float fallback_sep = kInf;
  std::pair<Vec3, Vec3> local_box;
  if (shape.shape->kind == ShapeKind::Plane) {
    // Whole grid, pruned per tile by plane distance.
    const CookedShape& s = *hf.shape;
    local_box = {Vec3{-kInf, -kInf, -kInf}, Vec3{kInf, kInf, kInf}};
    Vec3 n;
    float off = 0.0f;
    plane_world(shape, n, off);
    for (const HeightfieldTile& tile : s.heightfield_tiles) {
      float min_d = kInf;
      for (int i = 0; i < 8; ++i) {
        const Vec3 corner{(i & 1) ? tile.local_max.x : tile.local_min.x,
                          (i & 2) ? tile.local_max.y : tile.local_min.y,
                          (i & 4) ? tile.local_max.z : tile.local_min.z};
        min_d = std::min(min_d, n.dot(to_frame(hf, corner)) - off);
      }
      if (min_d > threshold) {
        accum.min_separation = std::min(accum.min_separation, min_d);
        continue;
      }
      const std::uint32_t cx1 = std::min(tile.gx1, s.grid_nx - 1);
      const std::uint32_t cz1 = std::min(tile.gz1, s.grid_nz - 1);
      for (std::uint32_t cz = tile.gz0; cz < cz1; ++cz) {
        for (std::uint32_t cx = tile.gx0; cx < cx1; ++cx) {
          for (int half = 0; half < 2; ++half) {
            if (!accum.count_pair(cfg)) return accum.finish(fallback_sep);
            const FrameTri tri = heightfield_frame_tri(hf, cx, cz, half);
            if (!accum.add(shape_vs_triangle(shape, tri, hf, cfg, cache), cfg))
              return accum.finish(fallback_sep);
          }
        }
      }
    }
    return accum.finish(fallback_sep);
  }
  const auto shape_box = frame_aabb(shape);
  const auto hf_box = frame_aabb(hf);
  if (!shape_box || !hf_box) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed,
                "shape_vs_heightfield: unbounded shape bounds");
  }
  fallback_sep = aabb_gap(*shape_box, *hf_box);
  std::pair<Vec3, Vec3> expanded = *shape_box;
  expanded.first = expanded.first - Vec3{threshold, threshold, threshold};
  expanded.second = expanded.second + Vec3{threshold, threshold, threshold};
  local_box = aabb_to_local(hf, expanded);
  std::uint32_t cx0 = 0, cx1 = 0, cz0 = 0, cz1 = 0;
  if (!heightfield_cell_range(*hf.shape, local_box, cx0, cx1, cz0, cz1)) {
    return accum.finish(fallback_sep);
  }
  for (std::uint32_t cz = cz0; cz <= cz1; ++cz) {
    for (std::uint32_t cx = cx0; cx <= cx1; ++cx) {
      for (int half = 0; half < 2; ++half) {
        if (!accum.count_pair(cfg)) return accum.finish(fallback_sep);
        const FrameTri tri = heightfield_frame_tri(hf, cx, cz, half);
        if (!accum.add(shape_vs_triangle(shape, tri, hf, cfg, cache), cfg))
          return accum.finish(fallback_sep);
      }
    }
  }
  return accum.finish(fallback_sep);
}

RawPair mesh_vs_mesh(const ShapeInstance& a, const ShapeInstance& b,
                     const NarrowphaseConfig& cfg, TopologyCache& cache) {
  if (std::string err = cache.surface_error(*a.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  if (std::string err = cache.surface_error(*b.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  SurfaceAccum accum;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const auto box_a = frame_aabb(a);
  const auto box_b = frame_aabb(b);
  float fallback_sep = kInf;
  if (box_a && box_b) fallback_sep = aabb_gap(*box_a, *box_b);
  const CookedShape& sa = *a.shape;
  const CookedShape& sb = *b.shape;
  if (sa.mesh_bvh.empty() || sb.mesh_bvh.empty()) {
    // Hand-built shape without a BVH: linear pair fallback.
    for (std::uint32_t ta = 0; ta < sa.mesh_triangles.size(); ++ta) {
      for (std::uint32_t tb = 0; tb < sb.mesh_triangles.size(); ++tb) {
        if (!accum.count_pair(cfg)) return accum.finish(fallback_sep);
        const FrameTri tri_a = mesh_frame_tri(a, ta);
        const FrameTri tri_b = mesh_frame_tri(b, tb);
        if (tri_a.degenerate || tri_b.degenerate) continue;
        if (!accum.add(triangle_triangle(tri_a, a, tri_b, b, cfg), cfg))
          return accum.finish(fallback_sep);
      }
    }
    return accum.finish(fallback_sep);
  }
  auto frame_node_box = [&threshold](const ShapeInstance& inst,
                                     const MeshBvhNode& node) {
    Vec3 mn{kInf, kInf, kInf}, mx{-kInf, -kInf, -kInf};
    for (int i = 0; i < 8; ++i) {
      const Vec3 corner{(i & 1) ? node.max.x : node.min.x,
                        (i & 2) ? node.max.y : node.min.y,
                        (i & 4) ? node.max.z : node.min.z};
      const Vec3 f = to_frame(inst, corner);
      mn = Vec3{std::min(mn.x, f.x), std::min(mn.y, f.y), std::min(mn.z, f.z)};
      mx = Vec3{std::max(mx.x, f.x), std::max(mx.y, f.y), std::max(mx.z, f.z)};
    }
    mn = mn - Vec3{threshold, threshold, threshold};
    mx = mx + Vec3{threshold, threshold, threshold};
    return std::pair{mn, mx};
  };
  std::vector<std::pair<std::uint32_t, std::uint32_t>> stack{{0, 0}};
  std::vector<std::pair<std::uint32_t, std::uint32_t>> tri_pairs;
  while (!stack.empty()) {
    const auto [na, nb] = stack.back();
    stack.pop_back();
    const MeshBvhNode& node_a = sa.mesh_bvh[na];
    const MeshBvhNode& node_b = sb.mesh_bvh[nb];
    const auto fa = frame_node_box(a, node_a);
    const auto fb = frame_node_box(b, node_b);
    if (!aabb_overlaps(fa.first, fa.second, fb.first, fb.second)) continue;
    const bool leaf_a = node_a.count > 0;
    const bool leaf_b = node_b.count > 0;
    if (leaf_a && leaf_b) {
      for (std::uint32_t i = 0; i < node_a.count; ++i) {
        for (std::uint32_t j = 0; j < node_b.count; ++j) {
          if (!accum.count_pair(cfg)) return accum.finish(fallback_sep);
          tri_pairs.push_back({sa.mesh_bvh_triangles[node_a.first + i],
                               sb.mesh_bvh_triangles[node_b.first + j]});
        }
      }
    } else if (!leaf_a && (leaf_b || (node_a.max - node_a.min).dot(
                                         node_a.max - node_a.min) >=
                                     (node_b.max - node_b.min)
                                         .dot(node_b.max - node_b.min))) {
      stack.push_back({node_a.left, nb});
      stack.push_back({node_a.right, nb});
    } else {
      stack.push_back({na, node_b.left});
      stack.push_back({na, node_b.right});
    }
  }
  std::sort(tri_pairs.begin(), tri_pairs.end());
  for (const auto& [ta, tb] : tri_pairs) {
    const FrameTri tri_a = mesh_frame_tri(a, ta);
    const FrameTri tri_b = mesh_frame_tri(b, tb);
    if (tri_a.degenerate || tri_b.degenerate) continue;
    if (!accum.add(triangle_triangle(tri_a, a, tri_b, b, cfg), cfg)) break;
  }
  return accum.finish(fallback_sep);
}

RawPair mesh_vs_heightfield(const ShapeInstance& mesh, const ShapeInstance& hf,
                            const NarrowphaseConfig& cfg, TopologyCache& cache) {
  if (std::string err = cache.surface_error(*mesh.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  if (std::string err = cache.surface_error(*hf.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  // Normal orientation: mesh -> heightfield.
  SurfaceAccum accum;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const auto mesh_box = frame_aabb(mesh);
  const auto hf_box = frame_aabb(hf);
  float fallback_sep = kInf;
  if (mesh_box && hf_box) fallback_sep = aabb_gap(*mesh_box, *hf_box);
  if (!mesh_box) return accum.finish(fallback_sep);
  std::pair<Vec3, Vec3> expanded = *mesh_box;
  expanded.first = expanded.first - Vec3{threshold, threshold, threshold};
  expanded.second = expanded.second + Vec3{threshold, threshold, threshold};
  const auto local_box = aabb_to_local(hf, expanded);
  std::uint32_t cx0 = 0, cx1 = 0, cz0 = 0, cz1 = 0;
  if (!heightfield_cell_range(*hf.shape, local_box, cx0, cx1, cz0, cz1))
    return accum.finish(fallback_sep);
  for (std::uint32_t cz = cz0; cz <= cz1; ++cz) {
    for (std::uint32_t cx = cx0; cx <= cx1; ++cx) {
      for (int half = 0; half < 2; ++half) {
        const FrameTri hf_tri = heightfield_frame_tri(hf, cx, cz, half);
        if (hf_tri.degenerate) continue;
        // Candidate mesh triangles for this heightfield triangle.
        Vec3 mn = hf_tri.v[0], mx = hf_tri.v[0];
        for (int i = 1; i < 3; ++i) {
          mn = Vec3{std::min(mn.x, hf_tri.v[i].x), std::min(mn.y, hf_tri.v[i].y),
                    std::min(mn.z, hf_tri.v[i].z)};
          mx = Vec3{std::max(mx.x, hf_tri.v[i].x), std::max(mx.y, hf_tri.v[i].y),
                    std::max(mx.z, hf_tri.v[i].z)};
        }
        mn = mn - Vec3{threshold, threshold, threshold};
        mx = mx + Vec3{threshold, threshold, threshold};
        const auto tri_local = aabb_to_local(mesh, {mn, mx});
        std::vector<std::uint32_t> tris;
        if (!mesh_collect_triangles(mesh, tri_local, cfg, accum, tris))
          return accum.finish(fallback_sep);
        for (std::uint32_t tri_index : tris) {
          const FrameTri mesh_tri = mesh_frame_tri(mesh, tri_index);
          if (mesh_tri.degenerate) continue;
          if (!accum.add(triangle_triangle(mesh_tri, mesh, hf_tri, hf, cfg), cfg))
            return accum.finish(fallback_sep);
        }
      }
    }
  }
  return accum.finish(fallback_sep);
}

RawPair heightfield_vs_heightfield(const ShapeInstance& a,
                                   const ShapeInstance& b,
                                   const NarrowphaseConfig& cfg,
                                   TopologyCache& cache) {
  if (std::string err = cache.surface_error(*a.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  if (std::string err = cache.surface_error(*b.shape); !err.empty())
    return fail(NarrowphaseOutcome::NarrowphaseFailed, err);
  SurfaceAccum accum;
  const float threshold = static_cast<float>(cfg.contact_threshold_m);
  const auto box_a = frame_aabb(a);
  const auto box_b = frame_aabb(b);
  float fallback_sep = kInf;
  if (box_a && box_b) fallback_sep = aabb_gap(*box_a, *box_b);
  if (!box_b) return accum.finish(fallback_sep);
  std::pair<Vec3, Vec3> expanded = *box_b;
  expanded.first = expanded.first - Vec3{threshold, threshold, threshold};
  expanded.second = expanded.second + Vec3{threshold, threshold, threshold};
  const auto local_box = aabb_to_local(a, expanded);
  std::uint32_t cx0 = 0, cx1 = 0, cz0 = 0, cz1 = 0;
  if (!heightfield_cell_range(*a.shape, local_box, cx0, cx1, cz0, cz1))
    return accum.finish(fallback_sep);
  for (std::uint32_t cz = cz0; cz <= cz1; ++cz) {
    for (std::uint32_t cx = cx0; cx <= cx1; ++cx) {
      for (int half = 0; half < 2; ++half) {
        const FrameTri tri_a = heightfield_frame_tri(a, cx, cz, half);
        if (tri_a.degenerate) continue;
        Vec3 mn = tri_a.v[0], mx = tri_a.v[0];
        for (int i = 1; i < 3; ++i) {
          mn = Vec3{std::min(mn.x, tri_a.v[i].x), std::min(mn.y, tri_a.v[i].y),
                    std::min(mn.z, tri_a.v[i].z)};
          mx = Vec3{std::max(mx.x, tri_a.v[i].x), std::max(mx.y, tri_a.v[i].y),
                    std::max(mx.z, tri_a.v[i].z)};
        }
        mn = mn - Vec3{threshold, threshold, threshold};
        mx = mx + Vec3{threshold, threshold, threshold};
        const auto tri_local = aabb_to_local(b, {mn, mx});
        std::uint32_t bx0 = 0, bx1 = 0, bz0 = 0, bz1 = 0;
        if (!heightfield_cell_range(*b.shape, tri_local, bx0, bx1, bz0, bz1))
          continue;
        for (std::uint32_t bz = bz0; bz <= bz1; ++bz) {
          for (std::uint32_t bx = bx0; bx <= bx1; ++bx) {
            for (int bhalf = 0; bhalf < 2; ++bhalf) {
              if (!accum.count_pair(cfg)) return accum.finish(fallback_sep);
              const FrameTri tri_b = heightfield_frame_tri(b, bx, bz, bhalf);
              if (tri_b.degenerate) continue;
              if (!accum.add(triangle_triangle(tri_a, a, tri_b, b, cfg), cfg))
                return accum.finish(fallback_sep);
            }
          }
        }
      }
    }
  }
  return accum.finish(fallback_sep);
}

// ---------------------------------------------------------------------------
// Compound decomposition.
// ---------------------------------------------------------------------------

RawPair collide_any(const ShapeInstance& a, const ShapeInstance& b,
                    const NarrowphaseConfig& cfg, TopologyCache& cache);

Result<std::vector<ShapeInstance>> expand_compound(const ShapeInstance& inst) {
  std::vector<ShapeInstance> children;
  if (inst.shape->kind != ShapeKind::Compound) {
    children.push_back(inst);
    return children;
  }
  if (inst.shape->children.empty()) {
    return make_error(ErrorCode::Internal,
                      "compound shape has no children (identity unverifiable)");
  }
  children.reserve(inst.shape->children.size());
  for (std::size_t i = 0; i < inst.shape->children.size(); ++i) {
    const CookedCompoundChild& child = inst.shape->children[i];
    if (!child.shape) {
      return make_error(ErrorCode::Internal,
                        "compound child " + std::to_string(i) +
                            " has null cooked shape (identity unverifiable)");
    }
    if (child.shape->kind == ShapeKind::Compound) {
      return make_error(ErrorCode::Internal,
                        "compound child " + std::to_string(i) +
                            " is a nested compound (identity unverifiable)");
    }
    if (!finite_vec(child.position) || !finite_quat(child.orientation)) {
      return make_error(ErrorCode::Internal,
                        "compound child " + std::to_string(i) +
                            " has non-finite transform");
    }
    ShapeInstance child_inst;
    child_inst.shape = child.shape.get();
    child_inst.position =
        inst.position + inst.orientation.rotate(child.position);
    child_inst.orientation = (inst.orientation * child.orientation).normalized();
    // sub_shape encoding: child index + 1 (0 = not a compound
    // child, preserving the Phase A default).
    child_inst.sub_shape = static_cast<std::uint32_t>(i) + 1;
    children.push_back(child_inst);
  }
  return children;
}

RawPair compound_pair(const ShapeInstance& a, const ShapeInstance& b,
                      const NarrowphaseConfig& cfg, TopologyCache& cache) {
  auto children_a = expand_compound(a);
  if (!children_a) {
    return fail(NarrowphaseOutcome::InvalidInput, children_a.error().message);
  }
  auto children_b = expand_compound(b);
  if (!children_b) {
    return fail(NarrowphaseOutcome::InvalidInput, children_b.error().message);
  }
  RawPair out;
  out.separation = kInf;
  for (const ShapeInstance& ca : children_a.value()) {
    for (const ShapeInstance& cb : children_b.value()) {
      RawPair r = collide_any(ca, cb, cfg, cache);
      if (r.outcome != NarrowphaseOutcome::Contact &&
          r.outcome != NarrowphaseOutcome::NoContact) {
        return fail(r.outcome, "compound child pair (" +
                                   std::to_string(ca.sub_shape) + "," +
                                   std::to_string(cb.sub_shape) +
                                   "): " + r.message);
      }
      out.separation = std::min(out.separation, r.separation);
      if (r.outcome == NarrowphaseOutcome::Contact) {
        for (LocalContactPoint& p : r.points) out.points.push_back(std::move(p));
      }
    }
  }
  if (out.points.empty()) return out;  // NoContact
  out.outcome = NarrowphaseOutcome::Contact;
  const LocalContactPoint* deepest = &out.points.front();
  for (const LocalContactPoint& p : out.points) {
    if (p.separation < deepest->separation) deepest = &p;
  }
  out.normal = deepest->normal;
  return out;
}

bool is_core_kind_local(ShapeKind kind) {
  return kind == ShapeKind::Sphere || kind == ShapeKind::Box ||
         kind == ShapeKind::Capsule || kind == ShapeKind::Plane;
}

RawPair collide_any(const ShapeInstance& a, const ShapeInstance& b,
                    const NarrowphaseConfig& cfg, TopologyCache& cache) {
  if (is_core_kind_local(a.shape->kind) && is_core_kind_local(b.shape->kind)) {
    return collide_core_pair(a, b, cfg);
  }
  const ShapeKind ka = a.shape->kind;
  const ShapeKind kb = b.shape->kind;
  using K = ShapeKind;
  if (ka == K::Compound || kb == K::Compound) {
    return compound_pair(a, b, cfg, cache);
  }
  if (ka == K::TriangleMesh && kb == K::TriangleMesh) {
    return mesh_vs_mesh(a, b, cfg, cache);
  }
  if (ka == K::HeightField && kb == K::HeightField) {
    return heightfield_vs_heightfield(a, b, cfg, cache);
  }
  if (ka == K::TriangleMesh && kb == K::HeightField) {
    return mesh_vs_heightfield(a, b, cfg, cache);
  }
  if (ka == K::HeightField && kb == K::TriangleMesh) {
    return flipped(mesh_vs_heightfield(b, a, cfg, cache));
  }
  if (kb == K::TriangleMesh) return shape_vs_mesh(a, b, cfg, cache);
  if (ka == K::TriangleMesh) return flipped(shape_vs_mesh(b, a, cfg, cache));
  if (kb == K::HeightField) return shape_vs_heightfield(a, b, cfg, cache);
  if (ka == K::HeightField) {
    return flipped(shape_vs_heightfield(b, a, cfg, cache));
  }
  // Hull with core kinds or hull-hull.
  if (ka == K::ConvexHull && kb == K::Plane) return hull_plane(a, b, cfg);
  if (ka == K::Plane && kb == K::ConvexHull) return flipped(hull_plane(b, a, cfg));
  if (ka == K::Sphere && kb == K::ConvexHull) return sphere_hull(a, b, cfg, cache);
  if (ka == K::ConvexHull && kb == K::Sphere) {
    return flipped(sphere_hull(b, a, cfg, cache));
  }
  auto view_a = make_convex_view(a, cache);
  if (!view_a) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed, view_a.error().message);
  }
  auto view_b = make_convex_view(b, cache);
  if (!view_b) {
    return fail(NarrowphaseOutcome::NarrowphaseFailed, view_b.error().message);
  }
  return convex_convex(view_a.value(), view_b.value(), cfg);
}

}  // namespace

namespace detail_np {

RawPair collide_extended_pair(const ShapeInstance& a, const ShapeInstance& b,
                              const NarrowphaseConfig& cfg) {
  TopologyCache cache;
  return collide_any(a, b, cfg, cache);
}

RawPair collide_extended_pair(const ShapeInstance& a, const ShapeInstance& b,
                              const NarrowphaseConfig& cfg,
                              TopologyCache& cache) {
  return collide_any(a, b, cfg, cache);
}

}  // namespace detail_np

namespace {

using namespace detail_np;

// Möller-Trumbore ray-triangle, double-sided. Returns t along
// the (unit) direction and barycentric weights.
bool ray_triangle(const Vec3& origin, const Vec3& dir, const Vec3& v0,
                  const Vec3& v1, const Vec3& v2, float& t, float& u, float& v) {
  const Vec3 e1 = v1 - v0;
  const Vec3 e2 = v2 - v0;
  const Vec3 pvec = dir.cross(e2);
  const float det = e1.dot(pvec);
  // Front faces only: surface raycasts report hits on the
  // exterior (front) side, matching the signed contact
  // semantics. det > 0 iff dir . normal < 0 for CCW winding.
  if (det <= 1e-12f) return false;
  const float inv_det = 1.0f / det;
  const Vec3 tvec = origin - v0;
  u = tvec.dot(pvec) * inv_det;
  if (u < 0.0f || u > 1.0f) return false;
  const Vec3 qvec = tvec.cross(e1);
  v = dir.dot(qvec) * inv_det;
  if (v < 0.0f || u + v > 1.0f) return false;
  t = e2.dot(qvec) * inv_det;
  return t >= 0.0f;
}

std::uint32_t tri_hit_sub(float u, float v) {
  const float w = 1.0f - u - v;
  const float eps = 1e-6f;
  const int zeros = (u <= eps ? 1 : 0) + (v <= eps ? 1 : 0) + (w <= eps ? 1 : 0);
  if (zeros >= 2) {
    if (u > eps) return 4;  // vertex 0 (w,v ~ 0 -> weight on v0)
    if (v > eps) return 5;
    return 6;
  }
  if (zeros == 1) {
    if (w <= eps) return 3;  // edge opp vertex 2
    if (v <= eps) return 2;  // edge opp vertex 1
    return 1;                // edge opp vertex 0
  }
  return 0;
}

Result<std::optional<LocalRayHit>> raycast_hull(const ShapeInstance& inst,
                                                const Vec3& origin,
                                                const Vec3& dir,
                                                float max_distance) {
  TopologyCache cache;
  auto view_result = make_hull_view(inst, cache);
  if (!view_result) return view_result.error();
  const ConvexView& view = view_result.value();
  float t_enter = 0.0f;
  float t_exit = kInf;
  std::size_t enter_face = 0, exit_face = 0;
  bool have_enter = false;
  for (std::size_t f = 0; f < view.faces.size(); ++f) {
    const ConvexView::Face& face = view.faces[f];
    const float denom = face.normal.dot(dir);
    const float dist0 = face.offset - face.normal.dot(origin);
    if (std::fabs(denom) <= 1e-12f) {
      if (dist0 < 0.0f) return std::optional<LocalRayHit>{};
      continue;
    }
    const float t = dist0 / denom;
    if (denom < 0.0f) {
      if (t > t_enter) {
        t_enter = t;
        enter_face = f;
        have_enter = true;
      }
    } else {
      if (t < t_exit) {
        t_exit = t;
        exit_face = f;
      }
    }
  }
  if (t_enter > t_exit || t_exit < 0.0f) return std::optional<LocalRayHit>{};
  LocalRayHit hit;
  std::size_t hit_face = 0;
  if (t_enter < 0.0f || !have_enter) {
    hit.started_inside = true;
    hit.distance = t_exit;
    hit_face = exit_face;
  } else {
    hit.distance = t_enter;
    hit_face = enter_face;
  }
  if (hit.distance > max_distance) return std::optional<LocalRayHit>{};
  hit.point = origin + dir * hit.distance;
  hit.normal = view.faces[hit_face].normal;
  hit.feature_id = closest_point_face(view, hit_face, hit.point).feature;
  return std::optional<LocalRayHit>{hit};
}

bool ray_aabb(const Vec3& origin, const Vec3& dir, const Vec3& mn,
              const Vec3& mx, float max_distance, float& t_enter) {
  float t0 = 0.0f, t1 = max_distance;
  for (int i = 0; i < 3; ++i) {
    const float o = comp(origin, i), d = comp(dir, i);
    if (std::fabs(d) <= 1e-12f) {
      if (o < comp(mn, i) || o > comp(mx, i)) return false;
      continue;
    }
    float ta = (comp(mn, i) - o) / d;
    float tb = (comp(mx, i) - o) / d;
    if (ta > tb) std::swap(ta, tb);
    t0 = std::max(t0, ta);
    t1 = std::min(t1, tb);
    if (t0 > t1) return false;
  }
  t_enter = t0;
  return true;
}

Result<std::optional<LocalRayHit>> raycast_mesh(const ShapeInstance& inst,
                                                const Vec3& origin,
                                                const Vec3& dir,
                                                float max_distance) {
  TopologyCache cache;
  if (std::string err = cache.surface_error(*inst.shape); !err.empty())
    return make_error(ErrorCode::Internal, err);
  const CookedShape& shape = *inst.shape;
  const Vec3 local_origin = to_shape_local(inst, origin);
  const Vec3 local_dir = rotate_inv(inst.orientation, dir);
  float best_t = max_distance;
  std::optional<LocalRayHit> best;
  auto test_triangle = [&](std::uint32_t tri_index) {
    const auto& tri = shape.mesh_triangles[tri_index];
    float t = 0.0f, u = 0.0f, v = 0.0f;
    if (!ray_triangle(local_origin, local_dir, shape.mesh_vertices[tri[0]],
                      shape.mesh_vertices[tri[1]], shape.mesh_vertices[tri[2]],
                      t, u, v))
      return;
    if (t > best_t) return;
    if (best.has_value() && t == best_t &&
        triangle_feature(tri_index, tri_hit_sub(u, v)) >= best->feature_id)
      return;
    const FrameTri ftri = mesh_frame_tri(inst, tri_index);
    LocalRayHit hit;
    hit.distance = t;
    hit.point = origin + dir * t;
    hit.normal = ftri.normal;
    if (hit.normal.dot(dir) > 0.0f) hit.normal = -hit.normal;
    hit.feature_id = triangle_feature(tri_index, tri_hit_sub(u, v));
    best = hit;
    best_t = t;
  };
  if (shape.mesh_bvh.empty()) {
    // Hand-built shape without a BVH: linear fallback.
    for (std::uint32_t i = 0; i < shape.mesh_triangles.size(); ++i)
      test_triangle(i);
    return best;
  }
  std::vector<std::uint32_t> stack{0};
  while (!stack.empty()) {
    const std::uint32_t node_index = stack.back();
    stack.pop_back();
    const MeshBvhNode& node = shape.mesh_bvh[node_index];
    float t_enter = 0.0f;
    if (!ray_aabb(local_origin, local_dir, node.min, node.max, best_t, t_enter))
      continue;
    if (node.count > 0) {
      for (std::uint32_t i = 0; i < node.count; ++i) {
        test_triangle(shape.mesh_bvh_triangles[node.first + i]);
      }
    } else {
      stack.push_back(node.left);
      stack.push_back(node.right);
    }
  }
  return best;
}

Result<std::optional<LocalRayHit>> raycast_heightfield(const ShapeInstance& inst,
                                                       const Vec3& origin,
                                                       const Vec3& dir,
                                                       float max_distance) {
  TopologyCache cache;
  if (std::string err = cache.surface_error(*inst.shape); !err.empty())
    return make_error(ErrorCode::Internal, err);
  const CookedShape& s = *inst.shape;
  if (s.grid_nx < 2 || s.grid_nz < 2) return std::optional<LocalRayHit>{};
  const Vec3 lo = to_shape_local(inst, origin);
  const Vec3 ld = rotate_inv(inst.orientation, dir);
  const float max_x = static_cast<float>(s.grid_nx - 1) * s.cell_size;
  const float max_z = static_cast<float>(s.grid_nz - 1) * s.cell_size_z;
  // Vertical ray: single cell.
  std::optional<LocalRayHit> best;
  float best_t = max_distance;
  auto test_cell = [&](std::uint32_t cx, std::uint32_t cz) {
    for (int half = 0; half < 2; ++half) {
      const FrameTri tri = heightfield_frame_tri(inst, cx, cz, half);
      float t = 0.0f, u = 0.0f, v = 0.0f;
      if (!ray_triangle(origin, dir, tri.v[0], tri.v[1], tri.v[2], t, u, v))
        continue;
      if (t > best_t) continue;
      LocalRayHit hit;
      hit.distance = t;
      hit.point = origin + dir * t;
      hit.normal = tri.normal;
      if (hit.normal.dot(dir) > 0.0f) hit.normal = -hit.normal;
      hit.feature_id = triangle_feature(tri.index, tri_hit_sub(u, v));
      best = hit;
      best_t = t;
    }
  };
  if (std::fabs(ld.x) <= 1e-12f && std::fabs(ld.z) <= 1e-12f) {
    if (lo.x < 0.0f || lo.x > max_x || lo.z < 0.0f || lo.z > max_z)
      return std::optional<LocalRayHit>{};
    const std::uint32_t cx = static_cast<std::uint32_t>(std::clamp(
        static_cast<int>(std::floor(lo.x / s.cell_size)), 0,
        static_cast<int>(s.grid_nx) - 2));
    const std::uint32_t cz = static_cast<std::uint32_t>(std::clamp(
        static_cast<int>(std::floor(lo.z / s.cell_size_z)), 0,
        static_cast<int>(s.grid_nz) - 2));
    test_cell(cx, cz);
    return best;
  }
  // Grid AABB entry (XZ slab + generous Y from height range).
  float min_h = kInf, max_h = -kInf;
  for (float h : s.heights) {
    min_h = std::min(min_h, h);
    max_h = std::max(max_h, h);
  }
  float t_entry = 0.0f;
  if (!ray_aabb(lo, ld, Vec3{0.0f, min_h, 0.0f}, Vec3{max_x, max_h, max_z},
                max_distance, t_entry))
    return std::optional<LocalRayHit>{};
  // 2D DDA over XZ cells (Amanatides-Woo).
  const Vec3 start = lo + ld * t_entry;
  int cx = std::clamp(static_cast<int>(std::floor(start.x / s.cell_size)), 0,
                      static_cast<int>(s.grid_nx) - 2);
  int cz = std::clamp(static_cast<int>(std::floor(start.z / s.cell_size_z)), 0,
                      static_cast<int>(s.grid_nz) - 2);
  const int step_x = ld.x > 0.0f ? 1 : -1;
  const int step_z = ld.z > 0.0f ? 1 : -1;
  auto boundary_t = [&](float pos, float d, float cell, int cell_index,
                        int step) {
    if (std::fabs(d) <= 1e-12f) return kInf;
    const float boundary =
        step > 0 ? static_cast<float>(cell_index + 1) * cell
                 : static_cast<float>(cell_index) * cell;
    return (boundary - pos) / d;
  };
  float t_max_x = boundary_t(lo.x, ld.x, s.cell_size, cx, step_x);
  float t_max_z = boundary_t(lo.z, ld.z, s.cell_size_z, cz, step_z);
  const float t_delta_x =
      std::fabs(ld.x) > 1e-12f ? s.cell_size / std::fabs(ld.x) : kInf;
  const float t_delta_z =
      std::fabs(ld.z) > 1e-12f ? s.cell_size_z / std::fabs(ld.z) : kInf;
  float t_cell = t_entry;
  while (cx >= 0 && cz >= 0 && cx < static_cast<int>(s.grid_nx) - 1 &&
         cz < static_cast<int>(s.grid_nz) - 1 && t_cell <= best_t) {
    test_cell(static_cast<std::uint32_t>(cx), static_cast<std::uint32_t>(cz));
    if (t_max_x < t_max_z) {
      t_cell = t_max_x;
      t_max_x += t_delta_x;
      cx += step_x;
    } else {
      t_cell = t_max_z;
      t_max_z += t_delta_z;
      cz += step_z;
    }
  }
  return best;
}

}  // namespace

namespace detail_np {

Result<std::optional<LocalRayHit>> raycast_extended_shape(
    const ShapeInstance& instance, const Vec3& origin, const Vec3& dir,
    float max_distance) {
  switch (instance.shape->kind) {
    case ShapeKind::ConvexHull:
      return raycast_hull(instance, origin, dir, max_distance);
    case ShapeKind::TriangleMesh:
      return raycast_mesh(instance, origin, dir, max_distance);
    case ShapeKind::HeightField:
      return raycast_heightfield(instance, origin, dir, max_distance);
    case ShapeKind::Compound: {
      auto children = expand_compound(instance);
      if (!children) return children.error();
      std::optional<LocalRayHit> best;
      for (const ShapeInstance& child : children.value()) {
        auto hit = raycast_shape(child, origin, dir, max_distance);
        if (!hit) return hit.error();
        if (!hit.value().has_value()) continue;
        LocalRayHit candidate = hit.value().value();
        candidate.sub_shape = child.sub_shape;
        if (!best.has_value() || candidate.distance < best->distance) {
          best = candidate;
        }
      }
      return best;
    }
    default:
      return make_error(ErrorCode::Internal,
                        "raycast_extended_shape: unexpected kind");
  }
}

}  // namespace detail_np

// ---------------------------------------------------------------------------
// Exact overlap & shape-cast (public, Phase B).
// ---------------------------------------------------------------------------

namespace {

Error outcome_to_error(NarrowphaseOutcome outcome, const std::string& message) {
  switch (outcome) {
    case NarrowphaseOutcome::InvalidInput:
      return make_error(ErrorCode::InvalidArgument, message);
    case NarrowphaseOutcome::CapacityExceeded:
      return make_error(ErrorCode::CapacityExceeded, message);
    case NarrowphaseOutcome::AllocationFailed:
      return make_error(ErrorCode::AllocationFailed, message);
    default:
      return make_error(ErrorCode::Internal, message);
  }
}

}  // namespace

Result<OverlapInfo> overlap_pair(const ShapeInstance& a, const ShapeInstance& b,
                                 const NarrowphaseConfig& config) {
  try {
    NarrowphaseConfig cfg = config;
    cfg.contact_threshold_m = 0.0;
    const PairCollisionResult result = collide_pair(a, b, cfg);
    if (result.outcome == NarrowphaseOutcome::Contact) {
      OverlapInfo info;
      info.overlapping = true;
      info.separation = result.separation;
      info.normal = result.normal;
      return info;
    }
    if (result.outcome == NarrowphaseOutcome::NoContact) {
      OverlapInfo info;
      info.overlapping = false;
      info.separation = result.separation;
      info.normal = result.normal;
      return info;
    }
    return outcome_to_error(result.outcome, result.message);
  } catch (const std::bad_alloc&) {
    return make_error(ErrorCode::AllocationFailed,
                      "allocation failure in overlap query");
  }
}

namespace detail {

Result<ConvexSeparation> convex_signed_separation(
    const ShapeInstance& a, const ShapeInstance& b,
    const NarrowphaseConfig& config) {
  if (std::string err = validate_instance(a); !err.empty())
    return make_error(ErrorCode::InvalidArgument, err);
  if (std::string err = validate_instance(b); !err.empty())
    return make_error(ErrorCode::InvalidArgument, err);
  TopologyCache cache;
  auto view_a = make_convex_view(a, cache);
  if (!view_a) return view_a.error();
  auto view_b = make_convex_view(b, cache);
  if (!view_b) return view_b.error();
  const GjkResult gjk = gjk_distance(view_a.value(), view_b.value(), config);
  if (!gjk.ok) {
    return make_error(ErrorCode::Internal, "GJK did not converge");
  }
  const float radius_sum = view_a.value().radius + view_b.value().radius;
  ConvexSeparation out;
  if (!gjk.overlapping) {
    out.separation = gjk.distance - radius_sum;
    out.normal = gjk.normal;
    return out;
  }
  const EpaResult epa =
      epa_penetration(view_a.value(), view_b.value(), gjk, config);
  if (!epa.ok) {
    return make_error(ErrorCode::Internal, "EPA did not converge");
  }
  out.separation = -(epa.depth + radius_sum);
  out.normal = epa.normal;
  return out;
}

}  // namespace detail

namespace {

// GJK conservative advancement for one convex cast shape against
// one convex target (triangle views included). `cast_base` holds
// the cast view at t = 0; vertices translate by dir * t.
Result<std::optional<ShapeCastHit>> shapecast_convex(
    const ConvexView& cast_base, const Vec3& dir, float max_distance,
    const ConvexView& target, const NarrowphaseConfig& cfg) {
  constexpr int kMaxAdvances = 128;
  const float eps = static_cast<float>(cfg.shapecast_epsilon_m);
  ConvexView cast = cast_base;
  float t = 0.0f;
  Vec3 last_normal{};
  bool have_last_normal = false;
  for (int advance = 0; advance < kMaxAdvances; ++advance) {
    for (std::size_t i = 0; i < cast.vertices.size(); ++i) {
      cast.vertices[i] = cast_base.vertices[i] + dir * t;
    }
    cast.center = cast_base.center + dir * t;
    const GjkResult gjk = gjk_distance(cast, target, cfg);
    if (!gjk.ok) {
      return make_error(ErrorCode::Internal,
                        "shapecast: GJK did not converge");
    }
    if (gjk.overlapping) {
      const EpaResult epa = epa_penetration(cast, target, gjk, cfg);
      if (!epa.ok) {
        if (t > 0.0f && have_last_normal) {
          // Conservative advancement overshot by less than the
          // cast epsilon (flat targets can starve EPA): the hit
          // at t with the previous witness normal is within
          // tolerance of the true impact.
          ShapeCastHit hit;
          hit.distance = t;
          hit.normal = -last_normal;
          hit.point = gjk.witness_b;
          hit.feature_id = classify_witness_feature(
              target, std::vector<std::uint32_t>{}, gjk.witness_b, cfg);
          return std::optional<ShapeCastHit>{hit};
        }
        return make_error(ErrorCode::Internal,
                          "shapecast: EPA did not converge");
      }
      ShapeCastHit hit;
      hit.distance = t;
      hit.started_overlapping = t == 0.0f;
      hit.normal = -epa.normal;  // target normal against cast dir
      const Vec3 surf_cast = epa.witness_a + epa.normal * cast.radius;
      const Vec3 surf_target = epa.witness_b - epa.normal * target.radius;
      hit.point = (surf_cast + surf_target) * 0.5f;
      hit.feature_id = classify_witness_feature(target, epa.feature_b,
                                                 epa.witness_b, cfg);
      return std::optional<ShapeCastHit>{hit};
    }
    const float gap = gjk.distance - cast.radius - target.radius;
    if (gap <= eps) {
      ShapeCastHit hit;
      hit.distance = t;
      hit.normal = -gjk.normal;
      const Vec3 surf_cast = gjk.witness_a + gjk.normal * cast.radius;
      const Vec3 surf_target = gjk.witness_b - gjk.normal * target.radius;
      hit.point = (surf_cast + surf_target) * 0.5f;
      std::vector<std::uint32_t> verts_b;
      for (std::size_t i = 0; i < gjk.feature.size(); ++i) {
        if (gjk.weights[i] > 1e-6f)
          verts_b.push_back(gjk.simplex[gjk.feature[i]].vertex_b);
      }
      hit.feature_id =
          classify_witness_feature(target, verts_b, gjk.witness_b, cfg);
      return std::optional<ShapeCastHit>{hit};
    }
    const float closing = dir.dot(gjk.normal);
    if (closing <= 0.0f) return std::optional<ShapeCastHit>{};
    last_normal = gjk.normal;
    have_last_normal = true;
    t += gap / closing;
    if (t > max_distance) return std::optional<ShapeCastHit>{};
  }
  return make_error(ErrorCode::Internal,
                    "shapecast: conservative advancement did not converge");
}

// Casts one convex cast instance against one target instance of
// any kind (compound targets decompose; mesh/heightfield go
// through candidate triangles with a t=0 overlap pre-check).
Result<std::optional<ShapeCastHit>> shapecast_against(
    const ShapeInstance& cast_inst, const Vec3& dir, float max_distance,
    const ShapeInstance& target, const NarrowphaseConfig& cfg,
    TopologyCache& cache) {
  if (target.shape->kind == ShapeKind::Compound) {
    auto children = expand_compound(target);
    if (!children) return children.error();
    std::optional<ShapeCastHit> best;
    for (const ShapeInstance& child : children.value()) {
      auto hit = shapecast_against(cast_inst, dir, max_distance, child, cfg, cache);
      if (!hit) return hit.error();
      if (!hit.value().has_value()) continue;
      ShapeCastHit candidate = hit.value().value();
      candidate.sub_shape = child.sub_shape;
      if (!best.has_value() || candidate.distance < best->distance) {
        best = candidate;
      }
    }
    return best;
  }
  if (target.shape->kind == ShapeKind::Plane) {
    Vec3 n;
    float off = 0.0f;
    plane_world(target, n, off);
    auto view = make_convex_view(cast_inst, cache);
    if (!view) return view.error();
    const SupportPoint sp = support_core(view.value(), -n);
    const float gap = n.dot(sp.point) - off - view.value().radius;
    ShapeCastHit hit;
    hit.normal = n;
    hit.feature_id = 0;
    if (gap <= 0.0f) {
      hit.distance = 0.0f;
      hit.started_overlapping = true;
      hit.point = sp.point - n * gap;
      return std::optional<ShapeCastHit>{hit};
    }
    const float closing = -dir.dot(n);
    if (closing <= 0.0f) return std::optional<ShapeCastHit>{};
    const float t = gap / closing;
    if (t > max_distance) return std::optional<ShapeCastHit>{};
    hit.distance = t;
    hit.point = sp.point + dir * t - n * view.value().radius;
    return std::optional<ShapeCastHit>{hit};
  }
  if (target.shape->kind == ShapeKind::TriangleMesh ||
      target.shape->kind == ShapeKind::HeightField) {
    // t = 0 overlap pre-check with surface semantics.
    const PairCollisionResult at_start = collide_pair(cast_inst, target, cfg);
    if (at_start.outcome == NarrowphaseOutcome::Contact &&
        at_start.separation <= 0.0f) {
      ShapeCastHit hit;
      hit.distance = 0.0f;
      hit.started_overlapping = true;
      hit.normal = -at_start.normal;
      const LocalContactPoint& deepest = at_start.points.front();
      hit.point = deepest.position;
      hit.feature_id = feature_id_b(deepest.feature_id);
      hit.sub_shape = deepest.sub_shape_b;
      return std::optional<ShapeCastHit>{hit};
    }
    if (at_start.outcome != NarrowphaseOutcome::Contact &&
        at_start.outcome != NarrowphaseOutcome::NoContact) {
      return outcome_to_error(at_start.outcome, at_start.message);
    }
    auto cast_view = make_convex_view(cast_inst, cache);
    if (!cast_view) return cast_view.error();
    // Swept AABB candidate triangles.
    const auto start_box = frame_aabb(cast_inst);
    if (!start_box) {
      return make_error(ErrorCode::Internal, "shapecast: unbounded cast shape");
    }
    const Vec3 end_offset = dir * max_distance;
    std::pair<Vec3, Vec3> swept = *start_box;
    swept.first = Vec3{std::min(swept.first.x, swept.first.x + end_offset.x),
                       std::min(swept.first.y, swept.first.y + end_offset.y),
                       std::min(swept.first.z, swept.first.z + end_offset.z)};
    swept.second = Vec3{std::max(swept.second.x, swept.second.x + end_offset.x),
                        std::max(swept.second.y, swept.second.y + end_offset.y),
                        std::max(swept.second.z, swept.second.z + end_offset.z)};
    const float eps = static_cast<float>(cfg.shapecast_epsilon_m);
    swept.first = swept.first - Vec3{eps, eps, eps};
    swept.second = swept.second + Vec3{eps, eps, eps};
    std::vector<FrameTri> candidates;
    SurfaceAccum accum;
    if (target.shape->kind == ShapeKind::TriangleMesh) {
      const auto local_box = aabb_to_local(target, swept);
      std::vector<std::uint32_t> tris;
      if (!mesh_collect_triangles(target, local_box, cfg, accum, tris)) {
        return make_error(ErrorCode::CapacityExceeded,
                          "shapecast: triangle candidate count exceeds "
                          "max_triangle_pairs");
      }
      for (std::uint32_t tri_index : tris) {
        candidates.push_back(mesh_frame_tri(target, tri_index));
      }
    } else {
      const auto local_box = aabb_to_local(target, swept);
      std::uint32_t cx0 = 0, cx1 = 0, cz0 = 0, cz1 = 0;
      if (heightfield_cell_range(*target.shape, local_box, cx0, cx1, cz0, cz1)) {
        for (std::uint32_t cz = cz0; cz <= cz1; ++cz) {
          for (std::uint32_t cx = cx0; cx <= cx1; ++cx) {
            for (int half = 0; half < 2; ++half) {
              if (!accum.count_pair(cfg)) {
                return make_error(ErrorCode::CapacityExceeded,
                                  "shapecast: triangle candidate count "
                                  "exceeds max_triangle_pairs");
              }
              candidates.push_back(heightfield_frame_tri(target, cx, cz, half));
            }
          }
        }
      }
    }
    std::optional<ShapeCastHit> best;
    for (const FrameTri& tri : candidates) {
      if (tri.degenerate) continue;
      const ConvexView tri_view =
          make_triangle_view(target, tri.v[0], tri.v[1], tri.v[2], tri.index);
      auto hit = shapecast_convex(cast_view.value(), dir, max_distance, tri_view,
                                  cfg);
      if (!hit) return hit.error();
      if (!hit.value().has_value()) continue;
      ShapeCastHit candidate = hit.value().value();
      candidate.feature_id = triangle_feature(
          tri.index,
          candidate.feature_id < 7 ? candidate.feature_id : 0);
      if (!best.has_value() || candidate.distance < best->distance ||
          (candidate.distance == best->distance &&
           candidate.feature_id < best->feature_id)) {
        best = candidate;
      }
    }
    return best;
  }
  // Convex target.
  auto cast_view = make_convex_view(cast_inst, cache);
  if (!cast_view) return cast_view.error();
  auto target_view = make_convex_view(target, cache);
  if (!target_view) return target_view.error();
  return shapecast_convex(cast_view.value(), dir, max_distance,
                          target_view.value(), cfg);
}

}  // namespace

Result<std::optional<ShapeCastHit>> shapecast_pair(
    const ShapeInstance& cast_shape, const Vec3& direction, float max_distance,
    const ShapeInstance& target, const NarrowphaseConfig& config) {
  try {
    if (Status status = validate_narrowphase_config(config); !status) {
      return status.error();
    }
    if (std::string err = validate_instance(cast_shape); !err.empty()) {
      return make_error(ErrorCode::InvalidArgument, "cast shape: " + err);
    }
    if (std::string err = validate_instance(target); !err.empty()) {
      return make_error(ErrorCode::InvalidArgument, "target: " + err);
    }
    if (!finite_vec(direction) || direction.dot(direction) <= 0.0f ||
        !std::isfinite(max_distance) || max_distance < 0.0f) {
      return make_error(ErrorCode::InvalidArgument,
                        "shapecast: invalid direction/range");
    }
    const ShapeKind cast_kind = cast_shape.shape->kind;
    if (cast_kind == ShapeKind::TriangleMesh ||
        cast_kind == ShapeKind::HeightField || cast_kind == ShapeKind::Plane) {
      return make_error(ErrorCode::InvalidArgument,
                        std::string("shapecast: surface shapes are not cast "
                                    "volumes: ") +
                            to_string(cast_kind));
    }
    ShapeInstance cast_inst = cast_shape;
    cast_inst.orientation = cast_inst.orientation.normalized();
    ShapeInstance target_inst = target;
    target_inst.orientation = target_inst.orientation.normalized();
    // Pair-relative frame (WF-M5-007 P3, TD-M5-007-01): run the
    // cast with the cast shape at the frame origin so float
    // quantization does not scale with the caller's frame offset.
    // Distance/normal are translation-invariant; the hit point is
    // translated back below.
    const double off_x = static_cast<double>(cast_inst.position.x);
    const double off_y = static_cast<double>(cast_inst.position.y);
    const double off_z = static_cast<double>(cast_inst.position.z);
    cast_inst.position = Vec3{};
    target_inst.position = Vec3{
        static_cast<float>(static_cast<double>(target_inst.position.x) - off_x),
        static_cast<float>(static_cast<double>(target_inst.position.y) - off_y),
        static_cast<float>(static_cast<double>(target_inst.position.z) - off_z)};
    auto restore_hit = [&](std::optional<ShapeCastHit> hit)
        -> Result<std::optional<ShapeCastHit>> {
      if (hit.has_value()) {
        hit->point = Vec3{
            static_cast<float>(static_cast<double>(hit->point.x) + off_x),
            static_cast<float>(static_cast<double>(hit->point.y) + off_y),
            static_cast<float>(static_cast<double>(hit->point.z) + off_z)};
      }
      return hit;
    };
    const Vec3 dir = direction.normalized();
    TopologyCache cache;
    if (cast_kind == ShapeKind::Compound) {
      auto children = expand_compound(cast_inst);
      if (!children) return children.error();
      std::optional<ShapeCastHit> best;
      for (const ShapeInstance& child : children.value()) {
        auto hit =
            shapecast_against(child, dir, max_distance, target_inst, config, cache);
        if (!hit) return hit.error();
        if (!hit.value().has_value()) continue;
        ShapeCastHit candidate = hit.value().value();
        candidate.cast_sub_shape = child.sub_shape;
        if (!best.has_value() || candidate.distance < best->distance) {
          best = candidate;
        }
      }
      return restore_hit(best);
    }
    auto hit = shapecast_against(cast_inst, dir, max_distance, target_inst,
                                 config, cache);
    if (!hit) return hit.error();
    return restore_hit(hit.value());
  } catch (const std::bad_alloc&) {
    return make_error(ErrorCode::AllocationFailed,
                      "allocation failure in shape cast");
  }
}

}  // namespace wf::physics
