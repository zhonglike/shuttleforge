// WEFTFORGE physics: exact teleport landing validation
// (WF-WORLD-001 Phase E-004). See landing_validation.h for the
// contract: exact WF-M5-004 geometry decides penetration and
// support; broadphase candidates only screen; PhysicsValidated
// requires penetration-freedom + footprint support + complete
// region coverage + a fresh (shape revision, generation, step,
// candidate pose) snapshot.

#include "weftforge/physics/landing_validation.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

#include "weftforge/physics/narrowphase.h"
#include "weftforge/physics/physics_region.h"
#include "weftforge/physics/teleport_adapter.h"

namespace wf::physics {
namespace {

constexpr double kPi = 3.14159265358979323846;

// Guarded allocation points for the E4-G7 fault-injection seam.
// Every heap growth in the validation path ticks the guard; an
// armed guard throws std::bad_alloc, which validate_landing
// catches and maps to the AllocationFailed outcome — the same
// path a real allocation failure takes.
struct AllocGuard {
  const LandingFaultInjection& fault;
  std::uint64_t successful = 0;
  void tick() {
    if (fault.enabled && successful >= fault.fail_allocation_after) {
      throw std::bad_alloc();
    }
    ++successful;
  }
};

bool finite_position(const world::WorldPosition& p) {
  return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

bool finite_quat(const Quat& q) {
  return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
         std::isfinite(q.w);
}

LandingValidationOutcome map_error(ErrorCode code) {
  switch (code) {
    case ErrorCode::AllocationFailed:
      return LandingValidationOutcome::AllocationFailed;
    case ErrorCode::CapacityExceeded:
      return LandingValidationOutcome::CapacityExceeded;
    case ErrorCode::NotFound:
    case ErrorCode::ParseError:
    case ErrorCode::Unavailable:
      return LandingValidationOutcome::GeometryMissing;
    default:
      return LandingValidationOutcome::QueryFailed;
  }
}

Vec3 rotate(const Quat& q, const Vec3& v) {
  const Vec3 u{q.x, q.y, q.z};
  const Vec3 t = u.cross(v) * 2.0f;
  return v + t * q.w + u.cross(t);
}

// Exact support extent of a cooked shape along world Y under
// `orientation`: returns (min_y, max_y) of the placed shape
// relative to its origin. Exact for Sphere/Box/Capsule/
// ConvexHull/Compound (support functions / vertex scan);
// AABB-corner fallback for surface kinds (conservative).
std::pair<double, double> shape_y_extents(const CookedShape& shape,
                                          const Quat& orientation) {
  const Quat q = orientation.normalized();
  switch (shape.kind) {
    case ShapeKind::Sphere:
      return {-static_cast<double>(shape.radius),
              static_cast<double>(shape.radius)};
    case ShapeKind::Box: {
      const Vec3 r0 = rotate(q, Vec3{1, 0, 0});
      const Vec3 r1 = rotate(q, Vec3{0, 1, 0});
      const Vec3 r2 = rotate(q, Vec3{0, 0, 1});
      const double e = std::abs(r0.y) * shape.half_extents.x +
                       std::abs(r1.y) * shape.half_extents.y +
                       std::abs(r2.y) * shape.half_extents.z;
      return {-e, e};
    }
    case ShapeKind::Capsule: {
      const Vec3 axis = rotate(q, Vec3{0, 1, 0});
      const double e = std::abs(axis.y) * shape.half_height + shape.radius;
      return {-e, e};
    }
    case ShapeKind::ConvexHull: {
      double lo = std::numeric_limits<double>::max();
      double hi = std::numeric_limits<double>::lowest();
      for (const Vec3& v : shape.hull_vertices) {
        const double y = rotate(q, v).y;
        lo = std::min(lo, y);
        hi = std::max(hi, y);
      }
      if (shape.hull_vertices.empty()) return {0.0, 0.0};
      return {lo, hi};
    }
    case ShapeKind::Compound: {
      double lo = std::numeric_limits<double>::max();
      double hi = std::numeric_limits<double>::lowest();
      for (const CookedCompoundChild& child : shape.children) {
        // Child orientation composes inside the compound frame;
        // compose quaternions via rotation of the child frame.
        const Vec3 child_origin = rotate(q, child.position);
        // Child Y extent under (q * child.orientation): evaluate
        // the child's support along the world-Y direction pulled
        // back into compound space.
        const Quat inv = Quat{-q.x, -q.y, -q.z, q.w};
        const Vec3 down_in_compound = rotate(inv, Vec3{0, -1, 0});
        const Vec3 up_in_compound = rotate(inv, Vec3{0, 1, 0});
        auto support = [&](const Vec3& dir_compound) {
          const Vec3 dir_child =
              rotate(Quat{-child.orientation.x, -child.orientation.y,
                          -child.orientation.z, child.orientation.w},
                     dir_compound);
          // Support of the child along dir_child, by kind.
          const CookedShape& c = *child.shape;
          switch (c.kind) {
            case ShapeKind::Sphere:
              return static_cast<double>(c.radius);
            case ShapeKind::Box:
              return static_cast<double>(std::abs(dir_child.x) * c.half_extents.x +
                                         std::abs(dir_child.y) * c.half_extents.y +
                                         std::abs(dir_child.z) * c.half_extents.z);
            case ShapeKind::Capsule:
              return static_cast<double>(std::abs(dir_child.y) * c.half_height + c.radius);
            case ShapeKind::ConvexHull: {
              double best = std::numeric_limits<double>::lowest();
              for (const Vec3& v : c.hull_vertices) {
                best = std::max(best, static_cast<double>(v.dot(dir_child)));
              }
              return c.hull_vertices.empty() ? 0.0 : best;
            }
            default: {
              // Surface child: AABB corner support (conservative).
              double best = std::numeric_limits<double>::lowest();
              for (int i = 0; i < 8; ++i) {
                const Vec3 corner{(i & 1) ? c.bounds.max.x : c.bounds.min.x,
                                  (i & 2) ? c.bounds.max.y : c.bounds.min.y,
                                  (i & 4) ? c.bounds.max.z : c.bounds.min.z};
                best = std::max(best, static_cast<double>(corner.dot(dir_child)));
              }
              return best;
            }
          }
        };
        lo = std::min(lo, child_origin.y - support(down_in_compound));
        hi = std::max(hi, child_origin.y + support(up_in_compound));
      }
      if (shape.children.empty()) return {0.0, 0.0};
      return {lo, hi};
    }
    default: {
      // Plane/TriangleMesh/HeightField: AABB corners (the shape
      // bounds are tight for cooked surfaces).
      double lo = std::numeric_limits<double>::max();
      double hi = std::numeric_limits<double>::lowest();
      for (int i = 0; i < 8; ++i) {
        const Vec3 corner{(i & 1) ? shape.bounds.max.x : shape.bounds.min.x,
                          (i & 2) ? shape.bounds.max.y : shape.bounds.min.y,
                          (i & 4) ? shape.bounds.max.z : shape.bounds.min.z};
        const double y = rotate(q, corner).y;
        lo = std::min(lo, y);
        hi = std::max(hi, y);
      }
      return {lo, hi};
    }
  }
}

}  // namespace

const char* to_string(LandingValidationOutcome outcome) {
  switch (outcome) {
    case LandingValidationOutcome::Validated:
      return "validated";
    case LandingValidationOutcome::ClearNoSupport:
      return "clear_no_support";
    case LandingValidationOutcome::Blocked:
      return "blocked";
    case LandingValidationOutcome::Unsupported:
      return "unsupported";
    case LandingValidationOutcome::NoShape:
      return "no_shape";
    case LandingValidationOutcome::RegionInactive:
      return "region_inactive";
    case LandingValidationOutcome::GeometryMissing:
      return "geometry_missing";
    case LandingValidationOutcome::QueryFailed:
      return "query_failed";
    case LandingValidationOutcome::CapacityExceeded:
      return "capacity_exceeded";
    case LandingValidationOutcome::AllocationFailed:
      return "allocation_failed";
  }
  return "query_failed";
}

bool landing_validation_is_hard_failure(LandingValidationOutcome outcome) {
  return outcome == LandingValidationOutcome::Blocked ||
         outcome == LandingValidationOutcome::GeometryMissing ||
         outcome == LandingValidationOutcome::QueryFailed ||
         outcome == LandingValidationOutcome::CapacityExceeded ||
         outcome == LandingValidationOutcome::AllocationFailed;
}

Status validate_landing_validation_config(const LandingValidationConfig& config) {
  if (!std::isfinite(config.min_support_up_dot) ||
      config.min_support_up_dot < 0.0 || config.min_support_up_dot > 1.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: min_support_up_dot outside [0,1]");
  }
  if (!std::isfinite(config.support_gap_tolerance_m) ||
      config.support_gap_tolerance_m < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: support_gap_tolerance_m invalid");
  }
  if (!std::isfinite(config.max_support_slope_tan) ||
      config.max_support_slope_tan < 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: max_support_slope_tan invalid");
  }
  if (config.max_candidates == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: max_candidates must be >= 1");
  }
  if (!std::isfinite(config.search_step_m) || config.search_step_m <= 0.0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: search_step_m must be > 0");
  }
  if (config.max_search_candidates == 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "landing config: max_search_candidates must be >= 1");
  }
  return ok_status();
}

LandingValidationResult validate_landing(PhysicsWorld& world, BodyId body,
                                         const world::WorldPosition& landing,
                                         const Quat& orientation,
                                         const LandingValidationConfig& config,
                                         const LandingFaultInjection& fault) {
  LandingValidationResult result;
  result.body = body;
  result.landing = landing;
  result.orientation = orientation;
  result.step_index = world.step_index();
  result.support_threshold_up_dot = config.min_support_up_dot;

  auto fail = [&](LandingValidationOutcome outcome, ErrorCode code,
                  std::string detail) {
    result.outcome = outcome;
    result.error_code = code;
    result.detail = std::move(detail);
    return result;
  };

  if (Status status = validate_landing_validation_config(config); !status) {
    return fail(LandingValidationOutcome::QueryFailed, status.error().code,
                "invalid landing validation config: " + status.error().message);
  }
  if (!body.valid()) {
    return fail(LandingValidationOutcome::QueryFailed,
                ErrorCode::InvalidArgument,
                "landing validation requested for an invalid BodyId");
  }
  if (!finite_position(landing) || !finite_quat(orientation)) {
    return fail(LandingValidationOutcome::QueryFailed,
                ErrorCode::InvalidArgument,
                "landing pose is not finite");
  }

  AllocGuard guard{fault};
  try {
    auto state = world.body_state(body);
    if (!state) {
      return fail(map_error(state.error().code), state.error().code,
                  "no physics body for actor: " + state.error().message);
    }
    result.shape = state.value().shape;
    if (!state.value().shape.valid()) {
      result.generation = world.broadphase_generation().generation;
      auto region = world.region_state(world::chunk_of(landing));
      // Collidable semantics (WF-M5-007 P3): Quiescent is Active
      // for every query/grant purpose; only scheduling differs.
      result.destination_region_active =
          region && (region.value() == RegionState::Active ||
                     region.value() == RegionState::Quiescent);
      return fail(LandingValidationOutcome::NoShape, ErrorCode::Ok,
                  "actor body has no collision shape: exact landing "
                  "validation impossible (declared bounds are not geometry)");
    }

    // Generation-bound screening (Phase D): candidates + the
    // generation actually read + hard-failure classification.
    PhysicsScreeningResult screening =
        screen_teleport_destination(world, body, landing, orientation);
    result.generation = screening.generation;
    // Grant-eligible coverage requires both: the destination
    // region is Active now AND the published generation was
    // built while it was active. A region reactivated after
    // the last publish has restored bodies the generation
    // cannot see; judging against it would miss them.
    result.destination_region_active =
        screening.destination_region_active &&
        world.generation_covers_region(world::chunk_of(landing));
    switch (screening.outcome) {
      case PhysicsScreeningOutcome::GeometryMissing:
        return fail(LandingValidationOutcome::GeometryMissing,
                    screening.error_code, screening.detail);
      case PhysicsScreeningOutcome::QueryFailed:
        return fail(LandingValidationOutcome::QueryFailed,
                    screening.error_code, screening.detail);
      case PhysicsScreeningOutcome::CapacityExceeded:
        return fail(LandingValidationOutcome::CapacityExceeded,
                    screening.error_code, screening.detail);
      case PhysicsScreeningOutcome::AllocationFailed:
        return fail(LandingValidationOutcome::AllocationFailed,
                    screening.error_code, screening.detail);
      case PhysicsScreeningOutcome::ClearAtBoundsLevel:
      case PhysicsScreeningOutcome::CandidatesPresent:
        break;
    }
    if (result.generation == 0) {
      return fail(LandingValidationOutcome::RegionInactive, ErrorCode::Ok,
                  "no published broadphase generation yet (world not "
                  "stepped): index coverage unproven");
    }
    auto actor_cooked = world.cooked_shape(state.value().shape);
    if (!actor_cooked) {
      return fail(map_error(actor_cooked.error().code),
                  actor_cooked.error().code,
                  "actor shape geometry unavailable: " +
                      actor_cooked.error().message);
    }

    const NarrowphaseConfig& np_config = world.narrowphase_config();
    const double penetration_tolerance = np_config.contact_threshold_m;
    const Quat actor_orientation = orientation.normalized();

    // Shape-true footprint + exact Y extents (support analysis).
    auto half_extents =
        world.shape_required_half_extents(state.value().shape, actor_orientation);
    const bool bounded = half_extents.ok();
    double footprint_radius = 0.0;
    double bottom_offset = 0.0;  // origin -> shape bottom distance
    double top_offset = 0.0;
    if (bounded) {
      footprint_radius = std::max(static_cast<double>(half_extents.value().x),
                                  static_cast<double>(half_extents.value().z));
      const auto y_extents = shape_y_extents(*actor_cooked.value(), actor_orientation);
      bottom_offset = -y_extents.first;
      top_offset = y_extents.second;
    }
    result.footprint_radius_m = footprint_radius;

    // Exact-check candidate set: screening candidates (AABB
    // overlap — every penetrating body is among them) union
    // near bodies that AABB candidacy alone misses (a support
    // plane 5 cm below the shape bottom is not an AABB
    // candidate). Near discovery uses one asymmetric
    // expanded-AABB query: the resting-gap band horizontally
    // and upward, plus a 2 m probe range downward so support
    // bodies below (including planes, whose candidacy tests
    // the expanded AABB against the half-space) join the
    // exact-check set. Both queries read the same published
    // generation; exact judgment per candidate follows.
    std::vector<BodyId> candidate_ids = screening.candidates;
    if (bounded) {
      const double expansion =
          config.support_gap_tolerance_m + penetration_tolerance;
      const double down_probe = expansion + 2.0;
      OverlapQuery expanded;
      expanded.bounds.min = world::WorldPosition{
          landing.x - half_extents.value().x - expansion,
          landing.y - half_extents.value().y - down_probe,
          landing.z - half_extents.value().z - expansion};
      expanded.bounds.max = world::WorldPosition{
          landing.x + half_extents.value().x + expansion,
          landing.y + half_extents.value().y + expansion,
          landing.z + half_extents.value().z + expansion};
      expanded.filter.exclude_body = body;
      auto near = world.query_overlap(expanded);
      if (!near) {
        return fail(map_error(near.error().code), near.error().code,
                    "near-candidate query failed: " + near.error().message);
      }
      if (near.value().generation != result.generation) {
        return fail(LandingValidationOutcome::QueryFailed, ErrorCode::Internal,
                    "near-candidate query read a different generation");
      }
      for (const SpatialQueryHit& hit : near.value().hits) {
        candidate_ids.push_back(hit.body);
      }
      std::sort(candidate_ids.begin(), candidate_ids.end());
      candidate_ids.erase(
          std::unique(candidate_ids.begin(), candidate_ids.end()),
          candidate_ids.end());
    }
    {
      // E-006: bodies whose shape geometry is unavailable
      // (stale cook revision / not cooked) are excluded from
      // the generation index, so neither query above can
      // surface them. Merge them from the generation's own
      // input snapshot so the per-candidate judgment below
      // names them GeometryMissing instead of treating a
      // stale occupant/support as absent geometry.
      const double expansion =
          config.support_gap_tolerance_m + penetration_tolerance;
      BroadphaseAabb merge_bounds;
      if (bounded) {
        merge_bounds.min = world::WorldPosition{
            landing.x - half_extents.value().x - expansion,
            landing.y - half_extents.value().y - expansion - 2.0,
            landing.z - half_extents.value().z - expansion};
        merge_bounds.max = world::WorldPosition{
            landing.x + half_extents.value().x + expansion,
            landing.y + half_extents.value().y + expansion,
            landing.z + half_extents.value().z + expansion};
      } else {
        merge_bounds.min = world::WorldPosition{landing.x - expansion,
                                                landing.y - expansion - 2.0,
                                                landing.z - expansion};
        merge_bounds.max = world::WorldPosition{landing.x + expansion,
                                                landing.y + expansion,
                                                landing.z + expansion};
      }
      for (BodyId id : world.generation_unavailable_shape_bodies(
               merge_bounds, world::chunk_of(landing), body)) {
        candidate_ids.push_back(id);
      }
      std::sort(candidate_ids.begin(), candidate_ids.end());
      candidate_ids.erase(
          std::unique(candidate_ids.begin(), candidate_ids.end()),
          candidate_ids.end());
    }
    if (candidate_ids.size() > config.max_candidates) {
      return fail(LandingValidationOutcome::CapacityExceeded,
                  ErrorCode::CapacityExceeded,
                  "exact-check candidate cap exceeded: " +
                      std::to_string(candidate_ids.size()) +
                      " candidates > cap " +
                      std::to_string(config.max_candidates));
    }

    // Exact per-candidate judgment in pair-relative frames
    // (WF-M5-007 P3, TD-M5-007-01): each candidate pair is judged
    // around its double-precision midpoint so float quantization
    // does not scale with the destination's region offset.
    ShapeInstance actor_inst;
    actor_inst.shape = actor_cooked.value().get();
    actor_inst.orientation = actor_orientation;

    guard.tick();
    result.candidates.reserve(candidate_ids.size());
    double min_separation = std::numeric_limits<double>::infinity();
    bool any_penetrating = false;
    bool support_contact = false;
    double best_support_gap = std::numeric_limits<double>::infinity();
    double best_support_up_dot = 0.0;

    for (const BodyId candidate_id : candidate_ids) {
      LandingCandidateRecord record;
      record.body = candidate_id;
      auto cand_state = world.body_state(candidate_id);
      if (!cand_state) {
        // The published generation still lists a body the
        // registry has since removed (removals apply at step
        // boundaries). A removed body cannot penetrate or
        // support; skip it, mirroring WF-M5-004 exact-query
        // semantics. The actor's own disappearance is handled
        // above as GeometryMissing.
        continue;
      }
      record.shape = cand_state.value().shape;
      record.position = cand_state.value().position;
      record.orientation = cand_state.value().orientation;
      if (!cand_state.value().shape.valid()) {
        // No geometry: nothing to penetrate. Recorded honestly;
        // the body cannot block or support the landing.
        record.separation = std::numeric_limits<double>::infinity();
        guard.tick();
        result.candidates.push_back(record);
        continue;
      }
      if (cand_state.value().shape.version != world.shape_cook_version()) {
        return fail(LandingValidationOutcome::GeometryMissing,
                    ErrorCode::ParseError,
                    "candidate body shape revision is stale: exact "
                    "judgment impossible");
      }
      auto cand_cooked = world.cooked_shape(cand_state.value().shape);
      if (!cand_cooked) {
        return fail(map_error(cand_cooked.error().code),
                    cand_cooked.error().code,
                    "candidate shape geometry unavailable: " +
                        cand_cooked.error().message);
      }
      const world::WorldPosition origin{
          (landing.x + cand_state.value().position.x) * 0.5,
          (landing.y + cand_state.value().position.y) * 0.5,
          (landing.z + cand_state.value().position.z) * 0.5};
      actor_inst.position = to_region_local(landing, origin);
      ShapeInstance cand_inst;
      cand_inst.shape = cand_cooked.value().get();
      cand_inst.position = to_region_local(cand_state.value().position, origin);
      cand_inst.orientation = cand_state.value().orientation.normalized();

      auto overlap = overlap_pair(actor_inst, cand_inst, np_config);
      if (!overlap) {
        return fail(map_error(overlap.error().code), overlap.error().code,
                    "exact overlap judgment failed: " + overlap.error().message);
      }
      record.separation = overlap.value().separation;
      record.penetrating = overlap.value().separation < -penetration_tolerance;
      any_penetrating = any_penetrating || record.penetrating;
      if (overlap.value().separation < min_separation) {
        min_separation = overlap.value().separation;
        result.deepest_body = candidate_id;
      }

      // Support contact + compound identity from exact contact
      // points when the pair is within the resting-gap band.
      // (OverlapInfo normals are only meaningful for Contact
      // outcomes; near-but-separated pairs report a zero
      // normal, so support direction comes from contact points
      // generated with the gap band as the contact threshold.)
      if (overlap.value().separation <= config.support_gap_tolerance_m) {
        NarrowphaseConfig support_config = np_config;
        support_config.contact_threshold_m = config.support_gap_tolerance_m;
        PairCollisionResult contact =
            collide_pair(actor_inst, cand_inst, support_config);
        if (contact.outcome == NarrowphaseOutcome::Contact) {
          for (const LocalContactPoint& point : contact.points) {
            if (point.sub_shape_b != 0 && record.sub_shape == 0) {
              record.sub_shape = point.sub_shape_b;
            }
            if (result.deepest_body == candidate_id &&
                point.sub_shape_b != 0) {
              result.deepest_sub_shape = point.sub_shape_b;
            }
            const double point_up_dot =
                -static_cast<double>(point.normal.y);
            if (!record.penetrating &&
                point_up_dot >= config.min_support_up_dot) {
              record.support_contact = true;
              support_contact = true;
              best_support_gap =
                  std::min(best_support_gap, record.separation);
              best_support_up_dot =
                  std::max(best_support_up_dot, point_up_dot);
            }
          }
        } else if (narrowphase_outcome_is_hard_failure(contact.outcome)) {
          const ErrorCode code =
              contact.outcome == NarrowphaseOutcome::AllocationFailed
                  ? ErrorCode::AllocationFailed
                  : contact.outcome == NarrowphaseOutcome::CapacityExceeded
                        ? ErrorCode::CapacityExceeded
                        : ErrorCode::Internal;
          return fail(map_error(code), code,
                      "exact contact generation failed: " + contact.message);
        }
      }
      guard.tick();
      result.candidates.push_back(record);
    }
    result.candidate_count = result.candidates.size();
    result.min_separation =
        std::isfinite(min_separation) ? min_separation : 0.0;
    result.physics_support_contact = support_contact;

    if (any_penetrating) {
      return fail(LandingValidationOutcome::Blocked, ErrorCode::Ok,
                  "exact penetration: deepest separation " +
                      std::to_string(result.min_separation) +
                      " m against body " +
                      std::to_string(result.deepest_body.low) +
                      " (tolerance " + std::to_string(penetration_tolerance) +
                      " m, generation " + std::to_string(result.generation) +
                      ")");
    }
    if (!result.destination_region_active) {
      return fail(LandingValidationOutcome::RegionInactive, ErrorCode::Ok,
                  "destination region not Active: physics index coverage "
                  "partial, exact verdict cannot be granted (no "
                  "penetration against known candidates)");
    }
    if (!bounded) {
      return fail(LandingValidationOutcome::ClearNoSupport, ErrorCode::Ok,
                  "no penetration, but actor shape is unbounded: "
                  "footprint support cannot be proven");
    }

    // Footprint support coverage: exact downward raycasts at the
    // footprint center and 8 ring samples. A sample is supported
    // when a support-quality surface exists at/below the shape
    // bottom within the slope allowance of the center ground.
    const double bottom_y = landing.y - bottom_offset;
    const double probe_y = landing.y + top_offset + 0.5;
    struct Sample {
      double x;
      double z;
      double dist;
    };
    std::vector<Sample> samples;
    guard.tick();
    samples.push_back(Sample{landing.x, landing.z, 0.0});
    if (footprint_radius > 0.0) {
      const double ring = 0.8 * footprint_radius;
      for (int i = 0; i < 8; ++i) {
        const double angle = kPi * static_cast<double>(i) / 4.0;
        samples.push_back(Sample{landing.x + ring * std::cos(angle),
                                 landing.z + ring * std::sin(angle), ring});
      }
    }
    bool ground_present = false;
    auto support_hit_height = [&](double sx, double sz,
                                  double& height_out) -> Result<bool> {
      RayQuery query;
      query.origin = world::WorldPosition{sx, probe_y, sz};
      query.direction = Vec3{0.0f, -1.0f, 0.0f};
      query.max_distance_m = 0.0;  // unbounded: distinguish void from far ground
      query.max_results = 0;
      auto ray = world.raycast_exact(query);
      if (!ray) return ray.error();
      for (const RayHit& hit : ray.value().hits) {
        if (hit.body == body) continue;  // never support on self
        // Support surfaces sit at/below the actor origin: uphill
        // ground may rise above the shape's lowest point (the
        // bottom point is the downhill contact), while ceilings
        // and bridge tops that clear the actor sit above the
        // origin. Geometry in the footprint column below the
        // origin either supports or penetrates — penetration is
        // judged exactly per candidate, so it cannot hide here.
        if (hit.point.y > landing.y + penetration_tolerance) {
          continue;
        }
        // Any geometry below the origin counts as ground
        // presence (steep slopes and walls included): it
        // distinguishes Unsupported from ClearNoSupport.
        ground_present = true;
        if (static_cast<double>(hit.normal.y) < config.min_support_up_dot) {
          continue;  // wall/underside/steep: not support-quality
        }
        height_out = hit.point.y;
        return true;
      }
      return false;
    };

    double center_height = 0.0;
    auto center_hit = support_hit_height(landing.x, landing.z, center_height);
    if (!center_hit) {
      return fail(map_error(center_hit.error().code), center_hit.error().code,
                  "support raycast failed: " + center_hit.error().message);
    }
    const double reference_height = center_hit.value() ? center_height : bottom_y;
    std::size_t samples_hit = 0;
    bool any_sample_hit = false;
    for (const Sample& sample : samples) {
      double height = 0.0;
      auto hit = support_hit_height(sample.x, sample.z, height);
      if (!hit) {
        return fail(map_error(hit.error().code), hit.error().code,
                    "support raycast failed: " + hit.error().message);
      }
      if (hit.value()) any_sample_hit = true;
      const double allowance = sample.dist * config.max_support_slope_tan +
                               config.support_gap_tolerance_m;
      if (hit.value() && height >= reference_height - allowance) {
        ++samples_hit;
      }
    }
    result.support_samples_hit = samples_hit;
    result.support_samples_total = samples.size();
    result.footprint_covered = samples_hit == samples.size();

    // Resting determination: exact contact separation when a
    // support contact exists, else the center raycast gap.
    double support_gap = std::numeric_limits<double>::infinity();
    if (support_contact) {
      support_gap = best_support_gap;
    } else if (center_hit.value()) {
      support_gap = bottom_y - center_height;
    }
    result.support_gap_m = std::isfinite(support_gap) ? support_gap : 0.0;
    result.support_up_dot = best_support_up_dot;
    const bool resting =
        std::isfinite(support_gap) && support_gap <= config.support_gap_tolerance_m;
    result.support_proven = resting && result.footprint_covered;

    const std::string base =
        "generation " + std::to_string(result.generation) + ", " +
        std::to_string(result.candidate_count) + " candidates exact-checked";
    if (result.support_proven) {
      return fail(LandingValidationOutcome::Validated, ErrorCode::Ok,
                  "physics_validated: no penetration (min separation " +
                      std::to_string(result.min_separation) +
                      " m), footprint support proven (gap " +
                      std::to_string(result.support_gap_m) + " m, samples " +
                      std::to_string(samples_hit) + "/" +
                      std::to_string(samples.size()) + "), " + base);
    }
    if (center_hit.value() || support_contact || any_sample_hit ||
        ground_present) {
      return fail(LandingValidationOutcome::Unsupported, ErrorCode::Ok,
                  "ground present but support inadequate: gap " +
                      std::to_string(result.support_gap_m) + " m, samples " +
                      std::to_string(samples_hit) + "/" +
                      std::to_string(samples.size()) + " covered, " + base);
    }
    return fail(LandingValidationOutcome::ClearNoSupport, ErrorCode::Ok,
                "no penetration and no physics ground beneath footprint, " +
                    base);
  } catch (const std::bad_alloc&) {
    return fail(LandingValidationOutcome::AllocationFailed,
                ErrorCode::AllocationFailed,
                "allocation failure in landing validation path");
  }
}

bool landing_validation_current(PhysicsWorld& world,
                                const LandingValidationResult& result) {
  switch (result.outcome) {
    case LandingValidationOutcome::Validated:
    case LandingValidationOutcome::ClearNoSupport:
    case LandingValidationOutcome::Blocked:
    case LandingValidationOutcome::Unsupported:
    case LandingValidationOutcome::RegionInactive:
      break;
    default:
      return false;  // hard failures / NoShape carry no trustable verdict
  }
  if (result.generation == 0) return false;
  auto state = world.body_state(result.body);
  if (!state) return false;
  if (state.value().shape != result.shape) return false;
  if (result.shape.valid() &&
      result.shape.version != world.shape_cook_version()) {
    return false;
  }
  if (Status status = world.broadphase_status(); !status) return false;
  if (world.broadphase_generation().generation != result.generation) {
    return false;
  }
  if (world.step_index() != result.step_index) return false;
  auto region = world.region_state(world::chunk_of(result.landing));
  const bool region_active =
      region && (region.value() == RegionState::Active ||
                 region.value() == RegionState::Quiescent) &&
      world.generation_covers_region(world::chunk_of(result.landing));
  if (region_active != result.destination_region_active) return false;
  for (const LandingCandidateRecord& record : result.candidates) {
    auto cand = world.body_state(record.body);
    if (!cand) return false;
    if (cand.value().shape != record.shape) return false;
    if (!(cand.value().position == record.position)) return false;
    const Quat& a = cand.value().orientation;
    const Quat& b = record.orientation;
    if (a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w) return false;
  }
  return true;
}

std::optional<double> physics_resting_y(PhysicsWorld& world, BodyId body,
                                        double x, double probe_y, double z,
                                        const Quat& orientation,
                                        std::string* why) {
  auto set_why = [&](std::string text) {
    if (why != nullptr) *why = std::move(text);
  };
  auto state = world.body_state(body);
  if (!state) {
    set_why("no physics body for actor: " + state.error().message);
    return std::nullopt;
  }
  if (!state.value().shape.valid()) {
    set_why("actor body has no collision shape");
    return std::nullopt;
  }
  ShapeCastQuery query;
  query.shape = state.value().shape;
  query.position = world::WorldPosition{x, probe_y, z};
  query.orientation = orientation;
  query.direction = Vec3{0.0f, -1.0f, 0.0f};
  query.max_distance_m = 0.0;  // unbounded drop
  query.max_results = 0;
  auto cast = world.shapecast_exact(query);
  if (!cast) {
    // Cast hard failure (e.g. degenerate started-overlap pair):
    // fall back to a center raycast resting estimate. The
    // caller re-validates the resulting pose exactly, so an
    // approximate resting Y can only cost a search candidate,
    // never grant an unsafe landing.
    RayQuery ray;
    ray.origin = world::WorldPosition{x, probe_y, z};
    ray.direction = Vec3{0.0f, -1.0f, 0.0f};
    ray.max_distance_m = 0.0;
    ray.max_results = 0;
    auto ray_result = world.raycast_exact(ray);
    if (ray_result) {
      auto cooked = world.cooked_shape(state.value().shape);
      if (cooked) {
        const auto y_extents = shape_y_extents(*cooked.value(), orientation);
        for (const RayHit& hit : ray_result.value().hits) {
          if (hit.body == body) continue;
          return hit.point.y - y_extents.first;
        }
      }
    }
    set_why("shape cast failed: " + cast.error().message);
    return std::nullopt;
  }
  for (const ShapeCastWorldHit& hit : cast.value().hits) {
    if (hit.body == body) continue;
    if (hit.started_overlapping) {
      set_why("probe starts overlapping geometry");
      return std::nullopt;
    }
    return probe_y - hit.distance;
  }
  set_why("no physics geometry below probe");
  return std::nullopt;
}

}  // namespace wf::physics
