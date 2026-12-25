#pragma once

// WEFTFORGE physics: rigid-body solver public surface (WF-M5-005;
// design: docs/design/M5_005_SOLVER_DESIGN.md).
//
// The solver itself is internal to PhysicsWorld's step pipeline
// (force integration -> velocity solve -> position integration ->
// position solve -> collide). This header defines the public
// contracts hosts and tests consume: teleport step-boundary commit
// requests with explicit velocity policies, per-step solver
// metrics with stage timing, and island observability.

#include <cstddef>
#include <cstdint>
#include <optional>

#include "weftforge/core/math.h"
#include "weftforge/physics/physics_types.h"

namespace wf::physics {

// Explicit post-teleport velocity semantics for physics commits
// (never implicit). Mapping to the world-layer policies
// (world::VelocityPolicyKind): PreserveWorldVelocity -> Preserve,
// ClearVelocity -> Reset, SetVelocity -> Set. Transform is the
// physics-level addition: velocities rotate by the orientation
// delta R_new * R_old^-1 so body-frame motion is preserved across
// a reorienting teleport.
enum class TeleportVelocityPolicy {
  Preserve,   // keep world-frame linear/angular velocity
  Reset,      // zero linear and angular velocity
  Set,        // apply the request's set velocities
  Transform,  // rotate velocities by the orientation delta
};

const char* to_string(TeleportVelocityPolicy policy);

// A staged physics teleport commit. queue_teleport_commit()
// validates and stages; the commit applies atomically at the next
// step boundary (position + orientation + resolved velocity, wake,
// contact invalidation, BodyTeleported audit event). A body
// destroyed before the boundary drops the commit with zero partial
// writes (counted in SolverMetrics::teleport_commits_dropped).
struct TeleportCommitRequest {
  BodyId body = kInvalidBodyId;
  world::WorldPosition position;
  Quat orientation{};
  TeleportVelocityPolicy velocity_policy = TeleportVelocityPolicy::Reset;
  Vec3 set_velocity{};          // Set only (linear, m/s)
  Vec3 set_angular_velocity{};  // Set only (rad/s)
};

// Per-step solver observability. Stage timings are wall-clock
// measurements for bottleneck localization only; they never feed
// back into simulation decisions (determinism preserved).
struct SolverMetrics {
  std::uint64_t step_index = 0;
  // Stage timing (ms) for the last executed step.
  double broadphase_ms = 0.0;
  double narrowphase_ms = 0.0;
  double manifold_build_ms = 0.0;   // constraint construction
  double solver_velocity_ms = 0.0;
  double solver_position_ms = 0.0;
  double integration_ms = 0.0;      // force + position integration
  double step_total_ms = 0.0;
  // Last-step counts.
  std::uint32_t substeps_used = 1;
  // Iterations actually executed (WF-M5-009): the velocity solve
  // exits on its correction tolerance, so used <= configured.
  // Reported as the maximum over the step's substeps. The
  // position solve runs its full configured count whenever
  // constraints exist (no early exit), so used == configured
  // then, and 0 with no constraints.
  std::uint32_t velocity_iterations_used = 0;
  std::uint32_t position_iterations_used = 0;
  std::size_t islands = 0;
  std::size_t largest_island = 0;
  std::size_t sleeping_islands = 0;
  // Island size histogram: [1], [2..4], [5..16], [17..64], [65+].
  std::size_t island_histogram[5] = {};
  std::size_t bodies_awake = 0;
  std::size_t bodies_sleeping = 0;
  std::size_t constraints = 0;
  std::size_t points_solved = 0;
  std::size_t dormant_points_skipped = 0;  // dormant-pair build skips
  std::size_t duplicate_points_skipped = 0;  // duplicate feature points
  std::uint64_t warm_start_hits = 0;
  std::uint64_t warm_start_misses = 0;
  std::uint64_t pairs_reused_frozen = 0;
  // Cumulative counters.
  std::uint64_t velocity_clamps = 0;
  std::uint64_t ccd_substep_clamps = 0;
  std::uint64_t wakes = 0;
  std::uint64_t sleeps = 0;
  std::uint64_t surface_fallbacks = 0;
  std::uint64_t surface_invalid_samples = 0;
  std::uint64_t surface_stale_samples = 0;
  std::uint64_t surface_revision_wakes = 0;
  // Bodies woken because a region unload removed their support
  // (WF-M5-007 P2, design section 6.3).
  std::uint64_t unload_support_wakes = 0;
  std::uint64_t teleport_commits_applied = 0;
  std::uint64_t teleport_commits_dropped = 0;
  std::uint64_t impulses_applied = 0;
};

// Island membership observability for one body. Islands are
// dynamic-body connected components over contact constraints;
// static/kinematic bodies anchor constraints but are not members.
struct IslandInfo {
  std::uint32_t island_index = 0;  // deterministic: sorted by min BodyId
  std::size_t member_count = 0;
  bool sleeping = false;
};

}  // namespace wf::physics
