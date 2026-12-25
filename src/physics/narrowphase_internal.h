// WEFTFORGE physics: narrowphase internal shared declarations
// (WF-M5-004). Not a public header: narrowphase.cpp (Phase A core
// pairs, engine, raycast dispatch) and narrowphase_convex.cpp
// (Phase B GJK/EPA, hull/mesh/heightfield/compound pairs, exact
// overlap/shape-cast) share these helpers so both files implement
// one contract (docs/design/M5_004_NARROWPHASE_DESIGN.md).

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "weftforge/physics/narrowphase.h"

namespace wf::physics::detail_np {

constexpr float kInf = std::numeric_limits<float>::infinity();

bool finite_vec(const Vec3& v);
bool finite_quat(const Quat& q);
Quat quat_conjugate(const Quat& q);
Vec3 rotate_inv(const Quat& q, const Vec3& v);
Vec3 to_shape_local(const ShapeInstance& inst, const Vec3& p);
Vec3 to_frame(const ShapeInstance& inst, const Vec3& local);
Vec3 any_perpendicular(const Vec3& dir);
float closest_point_segment(const Vec3& p, const Vec3& a, const Vec3& b,
                            Vec3& closest);
float segment_segment_closest(const Vec3& p1, const Vec3& q1, const Vec3& p2,
                              const Vec3& q2, float& s, float& t, Vec3& c1,
                              Vec3& c2);
std::uint32_t capsule_feature(float t, double endpoint_eps);
float comp(const Vec3& v, int axis);
void set_comp(Vec3& v, int axis, float value);
Vec3 axis_vec(int axis);
Vec3 box_vertex_local(std::uint32_t index, const Vec3& half);
std::uint32_t box_edge_feature(int axis, bool su, bool sv);
std::uint32_t box_edge_feature_between(std::uint32_t v0, std::uint32_t v1);
std::uint32_t box_face_feature(int axis, bool positive);
std::uint32_t classify_box_feature(const Vec3& local, const Vec3& half);
Vec3 closest_point_box_local(const Vec3& p, const Vec3& half, bool& inside,
                             int& exit_axis, float& exit_sign, float& exit_dist);
void capsule_segment(const ShapeInstance& inst, Vec3& a, Vec3& b);
void plane_world(const ShapeInstance& inst, Vec3& normal, float& offset);

// Raw pair result before post-processing; normal is A -> B.
struct RawPair {
  NarrowphaseOutcome outcome = NarrowphaseOutcome::NoContact;
  std::string message;
  Vec3 normal{};
  float separation = kInf;
  std::vector<LocalContactPoint> points;
};

RawPair fail(NarrowphaseOutcome outcome, std::string message);

LocalContactPoint make_point(const Vec3& pos, const Vec3& normal, float separation,
                             const Vec3& anchor_a, const Vec3& anchor_b,
                             std::uint32_t feature_a, std::uint32_t feature_b,
                             std::uint32_t sub_a, std::uint32_t sub_b);

// Flips a raw result computed as (B,A) into (A,B) semantics.
RawPair flipped(RawPair r);

// Phase A core pairs (Sphere/Box/Capsule/Plane), normal = A -> B.
RawPair collide_core_pair(const ShapeInstance& a, const ShapeInstance& b,
                          const NarrowphaseConfig& config);

// Hull topology (edges / adjacency) derived from a cooked hull's
// vertices + triangular faces. Pure function of that data.
struct HullTopology {
  std::vector<std::array<std::uint32_t, 2>> edges;
  std::vector<std::vector<std::uint32_t>> vertex_faces;
  std::vector<std::array<std::uint32_t, 3>> face_edges;
  // Faces adjacent to each edge (1 or 2 entries; 2 for closed
  // hulls). Used to recognize triangulation diagonals.
  std::vector<std::vector<std::uint32_t>> edge_faces;
  std::uint32_t vertex_count = 0;

  std::uint32_t vertex_feature(std::uint32_t v) const { return v; }
  std::uint32_t edge_feature(std::uint32_t e) const {
    return vertex_count + e;
  }
  std::uint32_t face_feature(std::uint32_t f) const {
    return vertex_count + static_cast<std::uint32_t>(edges.size()) + f;
  }
};

// Cache of derived hull topologies and surface-shape validation
// verdicts. Topology entries are keyed by a content fingerprint
// (vertex/face counts + FNV-1a over all vertex/face data), never
// by pointer, so a persistent cache (NarrowphaseEngine) cannot
// serve stale topology after a shape is freed and its address
// reused. Surface verdicts are pointer-keyed and therefore only
// valid while the shapes are alive: owners of a persistent cache
// must call clear_surface_cache() at each run boundary.
// Thread-safe: all access is mutex-guarded.
class TopologyCache {
 public:
  Result<std::shared_ptr<const HullTopology>> get(const CookedShape& hull);
  // Empty string = valid. Hand-built shapes with bad indices fail
  // by name instead of reading out of bounds.
  std::string surface_error(const CookedShape& shape);
  void clear_surface_cache();

 private:
  struct TopoKey {
    std::uint64_t hash = 0;
    std::uint32_t vertex_count = 0;
    std::uint32_t face_count = 0;
    bool operator==(const TopoKey& other) const {
      return hash == other.hash && vertex_count == other.vertex_count &&
             face_count == other.face_count;
    }
  };
  struct TopoKeyHash {
    std::size_t operator()(const TopoKey& key) const {
      return static_cast<std::size_t>(key.hash ^ (key.hash >> 32));
    }
  };
  std::mutex mutex_;
  std::unordered_map<TopoKey, std::shared_ptr<const HullTopology>, TopoKeyHash>
      entries_;
  std::unordered_map<const CookedShape*, std::string> surface_errors_;
};

// Phase B pairs: any pair involving ConvexHull / TriangleMesh /
// HeightField / Compound. Normal = A -> B in caller order.
RawPair collide_extended_pair(const ShapeInstance& a, const ShapeInstance& b,
                              const NarrowphaseConfig& config);
RawPair collide_extended_pair(const ShapeInstance& a, const ShapeInstance& b,
                              const NarrowphaseConfig& config,
                              TopologyCache& cache);

// Phase B raycasts (ConvexHull/TriangleMesh/HeightField/Compound).
// Direction is already normalized by the dispatcher.
Result<std::optional<LocalRayHit>> raycast_extended_shape(
    const ShapeInstance& instance, const Vec3& origin, const Vec3& dir,
    float max_distance);

// Validates one instance's transform/shape presence for the exact
// query entry points. Returns InvalidInput outcome text or empty.
std::string validate_instance(const ShapeInstance& inst);

}  // namespace wf::physics::detail_np
