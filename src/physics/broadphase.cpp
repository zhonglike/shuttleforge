// WEFTFORGE physics: broadphase/query pure contract functions
// (WF-M5-003). Pair canonicalization, centralized filtering,
// shared-registration ownership, snapshot validation, and bounds
// predicates. These functions are the shared semantics the
// production index (production_broadphase.cpp) honors, pinned by
// tests/test_physics_broadphase_design.cpp and
// tests/test_physics_broadphase_production.cpp.

#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/spatial_query.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace wf::physics {

namespace {

bool finite_position(const world::WorldPosition& p) {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

bool finite_vec3(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

Status invalid(const char* message) {
  return make_error(ErrorCode::InvalidArgument, message);
}

}  // namespace

// --- BroadphaseAabb --------------------------------------------------------

bool BroadphaseAabb::valid() const {
  return finite_position(min) && finite_position(max) && min.x <= max.x && min.y <= max.y &&
         min.z <= max.z;
}

bool BroadphaseAabb::overlaps(const BroadphaseAabb& other) const {
  return min.x <= other.max.x && other.min.x <= max.x && min.y <= other.max.y &&
         other.min.y <= max.y && min.z <= other.max.z && other.min.z <= max.z;
}

BroadphaseAabb BroadphaseAabb::expanded(double margin_m) const {
  BroadphaseAabb out;
  out.min = world::WorldPosition{min.x - margin_m, min.y - margin_m, min.z - margin_m};
  out.max = world::WorldPosition{max.x + margin_m, max.y + margin_m, max.z + margin_m};
  return out;
}

BroadphaseAabb BroadphaseAabb::united(const BroadphaseAabb& other) const {
  BroadphaseAabb out;
  out.min = world::WorldPosition{std::min(min.x, other.min.x), std::min(min.y, other.min.y),
                                 std::min(min.z, other.min.z)};
  out.max = world::WorldPosition{std::max(max.x, other.max.x), std::max(max.y, other.max.y),
                                 std::max(max.z, other.max.z)};
  return out;
}

world::WorldPosition BroadphaseAabb::center() const {
  return world::WorldPosition{(min.x + max.x) * 0.5, (min.y + max.y) * 0.5,
                              (min.z + max.z) * 0.5};
}

Vec3 BroadphaseAabb::half_extents() const {
  return Vec3{static_cast<float>((max.x - min.x) * 0.5),
              static_cast<float>((max.y - min.y) * 0.5),
              static_cast<float>((max.z - min.z) * 0.5)};
}

double BroadphaseAabb::surface_area() const {
  const double dx = max.x - min.x;
  const double dy = max.y - min.y;
  const double dz = max.z - min.z;
  if (!(dx >= 0.0) || !(dy >= 0.0) || !(dz >= 0.0)) return 0.0;
  return 2.0 * (dx * dy + dy * dz + dz * dx);
}

bool BroadphaseAabb::contains(const BroadphaseAabb& other) const {
  return min.x <= other.min.x && min.y <= other.min.y && min.z <= other.min.z &&
         max.x >= other.max.x && max.y >= other.max.y && max.z >= other.max.z;
}

// --- Pairs -----------------------------------------------------------------

std::optional<BroadphasePair> make_broadphase_pair(BodyId a, BodyId b) {
  if (!a.valid() || !b.valid() || a == b) return std::nullopt;
  if (b < a) std::swap(a, b);
  return BroadphasePair{a, b};
}

std::size_t canonicalize_pairs(std::vector<BroadphasePair>& pairs) {
  const std::size_t before = pairs.size();
  std::vector<BroadphasePair> normalized;
  normalized.reserve(pairs.size());
  for (const BroadphasePair& pair : pairs) {
    if (auto canonical = make_broadphase_pair(pair.a, pair.b)) {
      normalized.push_back(canonical.value());
    }
  }
  std::sort(normalized.begin(), normalized.end());
  normalized.erase(std::unique(normalized.begin(), normalized.end()), normalized.end());
  pairs = std::move(normalized);
  return before - pairs.size();
}

// --- Filtering -------------------------------------------------------------

std::uint32_t collision_class_bit(BodyType type) {
  switch (type) {
    case BodyType::Static: return kCollisionClassStatic;
    case BodyType::Dynamic: return kCollisionClassDynamic;
    case BodyType::Kinematic: return kCollisionClassKinematic;
  }
  return 0;
}

const char* to_string(BroadphaseExclusion reason) {
  switch (reason) {
    case BroadphaseExclusion::None: return "none";
    case BroadphaseExclusion::InvalidBodyId: return "invalid-body-id";
    case BroadphaseExclusion::NoShape: return "no-shape";
    case BroadphaseExclusion::ShapeNotReady: return "shape-not-ready";
    case BroadphaseExclusion::RegionInactive: return "region-inactive";
    case BroadphaseExclusion::InvalidAabb: return "invalid-aabb";
    case BroadphaseExclusion::FilteredByClass: return "filtered-by-class";
    case BroadphaseExclusion::FilteredByLayerMask: return "filtered-by-layer-mask";
    case BroadphaseExclusion::SelfPair: return "self-pair";
    case BroadphaseExclusion::StaticStaticPair: return "static-static-pair";
    case BroadphaseExclusion::NonDynamicPair: return "non-dynamic-pair";
    case BroadphaseExclusion::ForbiddenPair: return "forbidden-pair";
  }
  return "unknown";
}

BroadphaseFilterContext make_broadphase_filter_context(
    std::uint32_t class_mask, std::vector<BroadphasePair> forbidden_pairs) {
  canonicalize_pairs(forbidden_pairs);
  return BroadphaseFilterContext{class_mask, std::move(forbidden_pairs)};
}

BroadphaseExclusion broadphase_body_exclusion(const BroadphaseBodyInput& body,
                                              const BroadphaseFilterContext& context) {
  if (!body.id.valid()) return BroadphaseExclusion::InvalidBodyId;
  if (!body.shape.valid()) return BroadphaseExclusion::NoShape;
  if (!body.shape_ready) return BroadphaseExclusion::ShapeNotReady;
  if (!body.region_active) return BroadphaseExclusion::RegionInactive;
  if (body.unbounded_plane) {
    if (!finite_vec3(body.plane_normal) || body.plane_normal.length() <= 0.0f ||
        !std::isfinite(body.plane_offset)) {
      return BroadphaseExclusion::InvalidAabb;
    }
  } else if (!body.aabb.valid()) {
    return BroadphaseExclusion::InvalidAabb;
  }
  if ((collision_class_bit(body.type) & context.class_mask) == 0) {
    return BroadphaseExclusion::FilteredByClass;
  }
  return BroadphaseExclusion::None;
}

BroadphaseExclusion broadphase_pair_exclusion(const BroadphaseBodyInput& a,
                                              const BroadphaseBodyInput& b,
                                              const BroadphaseFilterContext& context) {
  if (a.id.valid() && a.id == b.id) return BroadphaseExclusion::SelfPair;
  if (BroadphaseExclusion reason = broadphase_body_exclusion(a, context);
      reason != BroadphaseExclusion::None) {
    return reason;
  }
  if (BroadphaseExclusion reason = broadphase_body_exclusion(b, context);
      reason != BroadphaseExclusion::None) {
    return reason;
  }
  // Solver pairs need at least one Dynamic body. Static-static can
  // never produce solver work; kinematic bodies interact with
  // static/kinematic bodies through sweeps/queries (ADR-0012
  // section 9), so kinematic-static and kinematic-kinematic pairs
  // are excluded here but remain queryable. Dynamic-Kinematic
  // pairs are NOT excluded: a character pushing a dynamic body
  // must generate a solver candidate (design-review ruling 1).
  const bool a_dynamic = a.type == BodyType::Dynamic;
  const bool b_dynamic = b.type == BodyType::Dynamic;
  if (!a_dynamic && !b_dynamic) {
    if (a.type == BodyType::Static && b.type == BodyType::Static) {
      return BroadphaseExclusion::StaticStaticPair;
    }
    return BroadphaseExclusion::NonDynamicPair;
  }
  if ((a.filter.layer & b.filter.mask) == 0 || (b.filter.layer & a.filter.mask) == 0) {
    return BroadphaseExclusion::FilteredByLayerMask;
  }
  if (auto pair = make_broadphase_pair(a.id, b.id)) {
    if (std::binary_search(context.forbidden_pairs.begin(), context.forbidden_pairs.end(),
                           pair.value())) {
      return BroadphaseExclusion::ForbiddenPair;
    }
  }
  return BroadphaseExclusion::None;
}

BroadphaseExclusion spatial_query_body_exclusion(const BroadphaseBodyInput& body,
                                                 const SpatialQueryFilter& filter) {
  BroadphaseFilterContext context;
  context.class_mask = filter.class_mask;
  if (BroadphaseExclusion reason = broadphase_body_exclusion(body, context);
      reason != BroadphaseExclusion::None) {
    return reason;
  }
  if (filter.exclude_body.valid() && body.id == filter.exclude_body) {
    return BroadphaseExclusion::SelfPair;
  }
  if (!filter.include_sleeping && body.sleeping) {
    return BroadphaseExclusion::FilteredByClass;
  }
  if ((body.filter.layer & filter.filter.mask) == 0 ||
      (filter.filter.layer & body.filter.mask) == 0) {
    return BroadphaseExclusion::FilteredByLayerMask;
  }
  return BroadphaseExclusion::None;
}

bool plane_aabb_candidate(const Vec3& plane_normal, double plane_offset,
                          const BroadphaseAabb& aabb) {
  if (!aabb.valid() || !finite_vec3(plane_normal) || !std::isfinite(plane_offset)) {
    return false;
  }
  const Vec3 n = plane_normal.normalized();
  if (n.length() <= 0.0f) return false;
  // Minimum of n.p over the AABB (pick the corner opposite n per axis).
  const double min_signed =
      (n.x >= 0.0f ? static_cast<double>(n.x) * aabb.min.x
                   : static_cast<double>(n.x) * aabb.max.x) +
      (n.y >= 0.0f ? static_cast<double>(n.y) * aabb.min.y
                   : static_cast<double>(n.y) * aabb.max.y) +
      (n.z >= 0.0f ? static_cast<double>(n.z) * aabb.min.z
                   : static_cast<double>(n.z) * aabb.max.z);
  return min_signed <= plane_offset;
}

namespace {

// Two half-space solids {n1.p <= o1} and {n2.p <= o2} (unit
// normals) are disjoint only when the normals are parallel and
// opposite and the offsets sum negative; every other pair of
// half-spaces intersects.
bool plane_plane_candidate(const BroadphaseBodyInput& a, const BroadphaseBodyInput& b) {
  const Vec3 n1 = a.plane_normal.normalized();
  const Vec3 n2 = b.plane_normal.normalized();
  if (n1.length() <= 0.0f || n2.length() <= 0.0f) return false;
  const double dot = static_cast<double>(n1.x) * n2.x + static_cast<double>(n1.y) * n2.y +
                     static_cast<double>(n1.z) * n2.z;
  if (dot < -1.0 + 1e-6) {
    return a.plane_offset + b.plane_offset >= 0.0;
  }
  return true;
}

}  // namespace

bool broadphase_tight_pair_candidate(const BroadphaseBodyInput& a,
                                     const BroadphaseBodyInput& b) {
  if (a.unbounded_plane && b.unbounded_plane) return plane_plane_candidate(a, b);
  if (a.unbounded_plane) return plane_aabb_candidate(a.plane_normal, a.plane_offset, b.aabb);
  if (b.unbounded_plane) return plane_aabb_candidate(b.plane_normal, b.plane_offset, a.aabb);
  return a.aabb.overlaps(b.aabb);
}

world::ChunkCoord shared_pair_owner_region(const BroadphaseBodyInput& a,
                                           const BroadphaseBodyInput& b) {
  const BroadphaseBodyInput& smaller = a.id < b.id ? a : b;
  const BroadphaseBodyInput& other = a.id < b.id ? b : a;
  if (std::binary_search(other.registered_regions.begin(), other.registered_regions.end(),
                         smaller.home_region)) {
    return smaller.home_region;
  }
  for (world::ChunkCoord region : smaller.registered_regions) {
    if (std::binary_search(other.registered_regions.begin(), other.registered_regions.end(),
                           region)) {
      return region;
    }
  }
  return smaller.home_region;  // no shared region: inputs do not overlap
}

// --- Snapshot --------------------------------------------------------------

std::size_t canonicalize_broadphase_snapshot(BroadphaseInputSnapshot& snapshot) {
  for (BroadphaseBodyInput& body : snapshot.bodies) {
    std::sort(body.registered_regions.begin(), body.registered_regions.end());
    body.registered_regions.erase(
        std::unique(body.registered_regions.begin(), body.registered_regions.end()),
        body.registered_regions.end());
  }
  std::sort(snapshot.bodies.begin(), snapshot.bodies.end(),
            [](const BroadphaseBodyInput& a, const BroadphaseBodyInput& b) {
              return a.id < b.id;
            });
  const std::size_t before = snapshot.bodies.size();
  snapshot.bodies.erase(
      std::unique(snapshot.bodies.begin(), snapshot.bodies.end(),
                  [](const BroadphaseBodyInput& a, const BroadphaseBodyInput& b) {
                    return a.id == b.id;
                  }),
      snapshot.bodies.end());
  return before - snapshot.bodies.size();
}

Status validate_broadphase_snapshot(const BroadphaseInputSnapshot& snapshot) {
  for (std::size_t i = 0; i < snapshot.bodies.size(); ++i) {
    const BroadphaseBodyInput& body = snapshot.bodies[i];
    if (!body.id.valid()) {
      return invalid("broadphase snapshot contains an invalid BodyId");
    }
    if (i > 0 && !(snapshot.bodies[i - 1].id < body.id)) {
      return invalid("broadphase snapshot bodies are not sorted by unique BodyId");
    }
    if (!body.unbounded_plane && !body.aabb.valid()) {
      return invalid("broadphase snapshot body has an invalid AABB");
    }
    if (body.unbounded_plane &&
        (!finite_vec3(body.plane_normal) || body.plane_normal.length() <= 0.0f ||
         !std::isfinite(body.plane_offset))) {
      return invalid("broadphase snapshot plane body has an invalid plane");
    }
    bool home_present = false;
    for (std::size_t r = 0; r < body.registered_regions.size(); ++r) {
      if (body.registered_regions[r] == body.home_region) home_present = true;
      if (r > 0 && !(body.registered_regions[r - 1] < body.registered_regions[r])) {
        return invalid("broadphase snapshot registered regions are not sorted/unique");
      }
    }
    if (!home_present) {
      return invalid("broadphase snapshot body is not registered in its home region");
    }
    if (!std::isfinite(body.fatten_margin_m)) {
      return invalid("broadphase snapshot body fatten margin must be finite");
    }
  }
  return ok_status();
}

Status validate_broadphase_config(const BroadphaseConfig& config) {
  if (!std::isfinite(config.border_margin_m) || config.border_margin_m < 0.0) {
    return invalid("broadphase border margin must be finite and non-negative");
  }
  if (!std::isfinite(config.fatten_margin_m) || config.fatten_margin_m < 0.0) {
    return invalid("broadphase fatten margin must be finite and non-negative");
  }
  if (!std::isfinite(config.grid_cell_size_m) || config.grid_cell_size_m <= 0.0) {
    return invalid("broadphase grid cell size must be finite and positive");
  }
  if (!std::isfinite(config.dynamic_fatten_velocity_scale) ||
      config.dynamic_fatten_velocity_scale < 0.0) {
    return invalid("broadphase dynamic fatten velocity scale must be finite and non-negative");
  }
  if (!std::isfinite(config.dynamic_fatten_max_margin_m) ||
      config.dynamic_fatten_max_margin_m < 0.0) {
    return invalid("broadphase dynamic fatten max margin must be finite and non-negative");
  }
  return ok_status();
}

// --- Query validation and predicates ----------------------------------------

namespace {

Status validate_query_filter(const SpatialQueryFilter& filter) {
  if ((filter.class_mask & ~kCollisionClassAll) != 0) {
    return invalid("spatial query class mask has unknown bits");
  }
  return ok_status();
}

}  // namespace

Status validate_aabb_query(const AabbQuery& query) {
  if (!query.bounds.valid()) return invalid("aabb query bounds are invalid");
  return validate_query_filter(query.filter);
}

Status validate_overlap_query(const OverlapQuery& query) {
  if (!query.bounds.valid()) return invalid("overlap query bounds are invalid");
  return validate_query_filter(query.filter);
}

Status validate_sphere_query(const SphereQuery& query) {
  if (!finite_position(query.center)) return invalid("sphere query center must be finite");
  if (!std::isfinite(query.radius_m) || query.radius_m < 0.0) {
    return invalid("sphere query radius must be finite and non-negative");
  }
  return validate_query_filter(query.filter);
}

Status validate_ray_candidate_query(const RayCandidateQuery& query) {
  if (!finite_position(query.origin)) return invalid("ray query origin must be finite");
  if (!finite_vec3(query.direction) || query.direction.length() <= 0.0f) {
    return invalid("ray query direction must be finite and non-zero");
  }
  if (!std::isfinite(query.max_distance_m) || query.max_distance_m < 0.0) {
    return invalid("ray query max distance must be finite and non-negative");
  }
  return validate_query_filter(query.filter);
}

Status validate_shape_candidate_query(const ShapeCandidateQuery& query) {
  if (!query.shape.valid()) return invalid("shape query handle is invalid");
  if (!finite_position(query.position)) return invalid("shape query position must be finite");
  if (!finite_vec3(Vec3{query.orientation.x, query.orientation.y, query.orientation.z}) ||
      !std::isfinite(query.orientation.w)) {
    return invalid("shape query orientation must be finite");
  }
  return validate_query_filter(query.filter);
}

bool aabb_sphere_intersects(const BroadphaseAabb& aabb, const world::WorldPosition& center,
                            double radius_m) {
  if (!aabb.valid() || !finite_position(center) || !std::isfinite(radius_m) || radius_m < 0.0) {
    return false;
  }
  const double cx = std::clamp(center.x, aabb.min.x, aabb.max.x);
  const double cy = std::clamp(center.y, aabb.min.y, aabb.max.y);
  const double cz = std::clamp(center.z, aabb.min.z, aabb.max.z);
  const double dx = center.x - cx;
  const double dy = center.y - cy;
  const double dz = center.z - cz;
  return dx * dx + dy * dy + dz * dz <= radius_m * radius_m;
}

std::optional<double> ray_aabb_entry_distance(const world::WorldPosition& origin,
                                              const Vec3& direction, double max_distance_m,
                                              const BroadphaseAabb& aabb) {
  if (!aabb.valid() || !finite_position(origin) || !finite_vec3(direction) ||
      !std::isfinite(max_distance_m) || max_distance_m < 0.0) {
    return std::nullopt;
  }
  const Vec3 d = direction.normalized();
  if (d.length() <= 0.0f) return std::nullopt;
  const double o[3] = {origin.x, origin.y, origin.z};
  const double dir[3] = {d.x, d.y, d.z};
  const double lo[3] = {aabb.min.x, aabb.min.y, aabb.min.z};
  const double hi[3] = {aabb.max.x, aabb.max.y, aabb.max.z};
  double t_min = 0.0;
  double t_max = max_distance_m;
  for (int axis = 0; axis < 3; ++axis) {
    if (dir[axis] == 0.0) {
      if (o[axis] < lo[axis] || o[axis] > hi[axis]) return std::nullopt;
      continue;
    }
    double t1 = (lo[axis] - o[axis]) / dir[axis];
    double t2 = (hi[axis] - o[axis]) / dir[axis];
    if (t1 > t2) std::swap(t1, t2);
    t_min = std::max(t_min, t1);
    t_max = std::min(t_max, t2);
    if (t_min > t_max) return std::nullopt;
  }
  return t_min;
}

Result<BroadphaseAabb> shape_candidate_bounds(const CookedShape& shape,
                                              const world::WorldPosition& position,
                                              const Quat& orientation) {
  if (!finite_position(position)) {
    return make_error(ErrorCode::InvalidArgument, "shape query position must be finite");
  }
  auto bounds = shape_world_bounds(shape, Vec3{0.0f, 0.0f, 0.0f}, orientation);
  if (!bounds) return bounds.error();
  BroadphaseAabb out;
  out.min = world::WorldPosition{position.x + bounds.value().min.x,
                                 position.y + bounds.value().min.y,
                                 position.z + bounds.value().min.z};
  out.max = world::WorldPosition{position.x + bounds.value().max.x,
                                 position.y + bounds.value().max.y,
                                 position.z + bounds.value().max.z};
  if (!out.valid()) {
    return make_error(ErrorCode::Internal, "shape candidate bounds are invalid");
  }
  // Local bounds are float-rounded; expand by a containment
  // epsilon so the screening AABB never under-covers the shape.
  const double extent = std::max({out.max.x - out.min.x, out.max.y - out.min.y,
                                  out.max.z - out.min.z});
  return out.expanded(1e-6 + 1e-6 * extent);
}

bool canonicalize_query_hits(std::vector<SpatialQueryHit>& hits, SpatialQueryKind kind,
                             std::size_t max_results) {
  std::sort(hits.begin(), hits.end(), [](const SpatialQueryHit& a, const SpatialQueryHit& b) {
    if (a.body != b.body) return a.body < b.body;
    return a.sort_key < b.sort_key;
  });
  hits.erase(std::unique(hits.begin(), hits.end(),
                         [](const SpatialQueryHit& a, const SpatialQueryHit& b) {
                           return a.body == b.body;
                         }),
             hits.end());
  if (kind == SpatialQueryKind::RayCandidates) {
    std::sort(hits.begin(), hits.end(), [](const SpatialQueryHit& a, const SpatialQueryHit& b) {
      if (a.sort_key != b.sort_key) return a.sort_key < b.sort_key;
      return a.body < b.body;
    });
  }
  bool truncated = false;
  if (max_results > 0 && hits.size() > max_results) {
    hits.resize(max_results);
    truncated = true;
  }
  return truncated;
}

}  // namespace wf::physics
