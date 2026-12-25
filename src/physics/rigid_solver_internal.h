#pragma once

// WEFTFORGE physics: rigid-body solver internals (WF-M5-005;
// design: docs/design/M5_005_SOLVER_DESIGN.md). Double-precision
// sequential-impulse solver operating on plain body-state arrays
// built by PhysicsWorld each (sub)step. Deterministic: constraint
// order is canonical pair order, islands solve in min-BodyId
// order, no wall-clock or hash-order input to any decision.

#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "weftforge/physics/broadphase.h"
#include "weftforge/physics/narrowphase.h"
#include "weftforge/physics/physics_types.h"
#include "weftforge/physics/solver_settings.h"

namespace wf::physics::detail {

struct Vec3d {
  double x = 0.0, y = 0.0, z = 0.0;
  Vec3d operator+(const Vec3d& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3d operator-(const Vec3d& o) const { return {x - o.x, y - o.y, z - o.z}; }
  Vec3d operator*(double s) const { return {x * s, y * s, z * s}; }
  Vec3d operator-() const { return {-x, -y, -z}; }
  Vec3d& operator+=(const Vec3d& o) { x += o.x; y += o.y; z += o.z; return *this; }
  Vec3d& operator-=(const Vec3d& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
  double dot(const Vec3d& o) const { return x * o.x + y * o.y + z * o.z; }
  Vec3d cross(const Vec3d& o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
  double length_sq() const { return dot(*this); }
  bool finite() const { return std::isfinite(x) && std::isfinite(y) && std::isfinite(z); }
};

inline Vec3d to_d(const Vec3& v) { return {v.x, v.y, v.z}; }

// Solver-facing contact anchors (WF-M5-007 P3): double anchors
// when the engine supplied them, float anchors otherwise. Every
// warm-cache key and constraint anchor must read through these
// so keys stay consistent across build/drop paths.
inline Vec3d anchor_a_of(const ContactPoint& p) {
  return p.anchors_double ? Vec3d{p.anchor_a_d[0], p.anchor_a_d[1], p.anchor_a_d[2]}
                          : to_d(p.anchor_a);
}
inline Vec3d anchor_b_of(const ContactPoint& p) {
  return p.anchors_double ? Vec3d{p.anchor_b_d[0], p.anchor_b_d[1], p.anchor_b_d[2]}
                          : to_d(p.anchor_b);
}
inline Vec3 to_f(const Vec3d& v) {
  return {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
}
inline Vec3d to_d(const world::WorldPosition& p) { return {p.x, p.y, p.z}; }

struct Quatd {
  double x = 0.0, y = 0.0, z = 0.0, w = 1.0;
  static Quatd from_f(const Quat& q) { return {q.x, q.y, q.z, q.w}; }
  Quat to_f() const {
    return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z),
            static_cast<float>(w)};
  }
  Quatd operator*(const Quatd& o) const {
    return {w * o.x + x * o.w + y * o.z - z * o.y,
            w * o.y - x * o.z + y * o.w + z * o.x,
            w * o.z + x * o.y - y * o.x + z * o.w,
            w * o.w - x * o.x - y * o.y - z * o.z};
  }
  Quatd conjugate() const { return {-x, -y, -z, w}; }
  Quatd normalized() const {
    const double len = std::sqrt(x * x + y * y + z * z + w * w);
    if (len <= 0.0) return Quatd{};
    const double inv = 1.0 / len;
    return {x * inv, y * inv, z * inv, w * inv};
  }
  Vec3d rotate(const Vec3d& v) const {
    const Vec3d qv{x, y, z};
    const Vec3d t = qv.cross(v) * 2.0;
    return v + t * w + qv.cross(t);
  }
  // q' = q + 0.5 * dt * (omega_quat * q), normalized (semi-implicit).
  Quatd integrate_angular(const Vec3d& omega, double dt) const {
    const Quatd wq{omega.x, omega.y, omega.z, 0.0};
    const Quatd dq = wq * (*this);
    Quatd out{x + 0.5 * dt * dq.x, y + 0.5 * dt * dq.y, z + 0.5 * dt * dq.z,
              w + 0.5 * dt * dq.w};
    return out.normalized();
  }
  static Quatd from_axis_angle(const Vec3d& axis, double angle) {
    const double len = axis.length();
    if (len <= 0.0 || angle == 0.0) return Quatd{};
    const double s = std::sin(angle * 0.5) / len;
    return Quatd{axis.x * s, axis.y * s, axis.z * s, std::cos(angle * 0.5)}.normalized();
  }
};

struct Mat3d {
  double m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  Vec3d mul(const Vec3d& v) const {
    return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
            m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
            m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
  }
  Mat3d transposed() const {
    Mat3d out;
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j) out.m[i][j] = m[j][i];
    return out;
  }
  Mat3d mul(const Mat3d& o) const {
    Mat3d out;
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j) {
        out.m[i][j] = m[i][0] * o.m[0][j] + m[i][1] * o.m[1][j] + m[i][2] * o.m[2][j];
      }
    return out;
  }
  static Mat3d from_quat(const Quatd& q) {
    const double xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    const double xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
    const double wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    Mat3d out;
    out.m[0][0] = 1 - 2 * (yy + zz); out.m[0][1] = 2 * (xy - wz); out.m[0][2] = 2 * (xz + wy);
    out.m[1][0] = 2 * (xy + wz); out.m[1][1] = 1 - 2 * (xx + zz); out.m[1][2] = 2 * (yz - wx);
    out.m[2][0] = 2 * (xz - wy); out.m[2][1] = 2 * (yz + wx); out.m[2][2] = 1 - 2 * (xx + yy);
    return out;
  }
  // Inverse of a symmetric positive-definite matrix (inertia).
  // Returns false when singular/non-finite.
  bool inverse_symmetric(Mat3d& out) const {
    const double a = m[0][0], b = m[0][1], c = m[0][2];
    const double d = m[1][1], e = m[1][2], f = m[2][2];
    const double A = d * f - e * e;
    const double B = c * e - b * f;
    const double C = b * e - c * d;
    const double det = a * A + b * B + c * C;
    if (!std::isfinite(det) || det <= 0.0) return false;
    const double inv = 1.0 / det;
    out.m[0][0] = A * inv; out.m[0][1] = B * inv; out.m[0][2] = C * inv;
    out.m[1][0] = B * inv; out.m[1][1] = (a * f - c * c) * inv;
    out.m[1][2] = (c * b - a * e) * inv;
    out.m[2][0] = C * inv; out.m[2][1] = out.m[1][2]; out.m[2][2] = (a * d - b * b) * inv;
    return true;
  }
};

// Per-body solver state for one (sub)step. PhysicsWorld builds
// these from BodyRecords, the solver mutates velocities/poses, and
// the world writes results back into the records.
struct SolverBody {
  BodyId id = kInvalidBodyId;
  BodyType type = BodyType::Dynamic;
  bool active = false;     // home region active (simulated)
  bool sleeping = false;   // dynamic sleep state (in/out)
  // WF-M5-006: an attached WEFT BODY character. The controller
  // owns its motion (swept collide-and-slide in the step query
  // phase); the solver must not integrate it. Its linear
  // velocity is the previous step's actual velocity, which is
  // what pushes dynamics through kinematic contacts.
  bool character = false;
  double mass = 0.0;       // kg (0 = infinite mass)
  double inv_mass = 0.0;
  Vec3d com{};             // world COM
  Quatd orientation{};
  Vec3d lin_vel{};         // COM velocity
  Vec3d ang_vel{};
  Vec3d com_local{};       // shape-local COM (origin -> COM)
  Mat3d inv_inertia_local{};  // zero for infinite-mass bodies
  double feature_size_m = 0.0;  // CCD feature size (0 = no CCD need)
  double sleep_timer = 0.0;     // island timer mirror (in/out)
  bool woke_this_step = false;
  bool slept_this_step = false;
  // WF-M5-007 P2 unload wake relevance (design section 6.3): set
  // when a RegionUnloaded invalidation removed a contact of this
  // body since the last evaluation. A sleeping body that is
  // wake-relevant and has no remaining supporting contact
  // (has_support, computed by PhysicsWorld from the published
  // manifolds) wakes with its island; a still-supported body
  // stays asleep (no causeless wake).
  bool unload_wake_relevant = false;
  bool has_support = false;

  bool is_dynamic() const { return type == BodyType::Dynamic; }
  bool awake_dynamic() const { return is_dynamic() && active && !sleeping; }
  // True when the body can move this substep: an awake dynamic, or
  // a kinematic body with scripted velocity. Sleeping dynamics,
  // statics, and kinematics at rest have zero point velocity.
  bool has_motion() const {
    if (awake_dynamic()) return true;
    return type == BodyType::Kinematic && active &&
           (lin_vel.length_sq() > 0.0 || ang_vel.length_sq() > 0.0);
  }
  // Effective inverse mass in constraints: sleeping dynamics act
  // as infinite-mass anchors until woken.
  double eff_inv_mass() const { return awake_dynamic() ? inv_mass : 0.0; }
  Mat3d world_inv_inertia() const {
    if (!awake_dynamic()) return Mat3d{};
    const Mat3d r = Mat3d::from_quat(orientation);
    return r.mul(inv_inertia_local).mul(r.transposed());
  }
  Vec3d origin() const { return com - orientation.rotate(com_local); }
  Vec3d point_velocity(const Vec3d& r) const {
    if (is_dynamic() && sleeping) return Vec3d{};
    return lin_vel + ang_vel.cross(r);
  }
};

// Resolved surface sample for one side of a contact point.
struct SurfaceSide {
  double mu_static = 0.5;
  double mu_dynamic = 0.5;
  double restitution = 0.0;
  double depth_m = 0.0;
  double compaction = 1.0;
  double support_strength = 1.0;
  double deformation_response = 0.0;
  Vec3d surface_velocity{};
  bool has_surface_velocity = false;
  std::uint64_t revision = 0;
  bool from_provider = false;
};

using SurfaceResolver = std::function<SurfaceSide(
    int body_index, const Vec3d& point, const Vec3d& normal)>;

struct ContactConstraint {
  int a = -1, b = -1;
  Vec3d normal{}, t1{}, t2{};
  Vec3d ra{}, rb{};                  // COM -> point at build
  Vec3d anchor_a{}, anchor_b{};      // shape-local anchors
  Vec3d point{};                     // world point at build
  // Separation tracking: sep_now = sep0 + ((pb-pb0)-(pa-pa0)) . n
  // where pa/pb are the current world anchors. Anchors are not
  // guaranteed surface points (plane anchors carry the contact
  // point in plane-local coordinates), so separation must be
  // tracked from the narrowphase value, never derived from raw
  // anchor distance.
  double sep0 = 0.0;
  Vec3d pa0{}, pb0{};                // world anchors at build
  double allowed_penetration = 0.0;  // slop + sinkage (set at build)
  double kn = 0.0;
  double kt11 = 0.0, kt12 = 0.0, kt22 = 0.0;  // 2x2 tangent mass
  double vn_target = 0.0;            // restitution/sink/speculative target
  double mu_static = 0.5, mu_dynamic = 0.5;
  double acc_n = 0.0, acc_t1 = 0.0, acc_t2 = 0.0;
  double acc_p = 0.0;                // accumulated position impulse
  SurfaceSide surf_a, surf_b;
  bool surface_revision_changed = false;  // vs previous substep
  std::uint64_t key = 0;  // warm-cache key (computed once at build)
  BroadphasePair pair;
  std::uint32_t sub_a = 0, sub_b = 0;
  std::uint64_t feature_id = 0;
};

// A contact point retained across substeps for manifold
// persistence: face contacts keep their corner points as
// speculative constraints while separation stays within the
// persistence margin, which keeps multi-point stacks stable
// when a corner rotates slightly above the narrowphase
// contact threshold.
struct PersistentPoint {
  std::uint64_t key = 0;  // warm-cache key (anchor-distinguished)
  BroadphasePair pair;
  std::uint32_t sub_a = 0, sub_b = 0;
  std::uint64_t feature_id = 0;
  Vec3d normal{};
  Vec3d anchor_a{}, anchor_b{};  // shape-local anchors
  double sep0 = 0.0;             // separation when last live
  Vec3d pa0{}, pb0{};            // world anchors when last live
  std::uint64_t revision_a = 0, revision_b = 0;  // surface revisions
};

struct CachedImpulse {
  double n = 0.0, t1 = 0.0, t2 = 0.0;
  std::uint64_t revision_a = 0, revision_b = 0;
  // Contact pair identity (WF-M5-008 P3): lets chunk capture
  // partition cache entries by the pair's first-body home
  // chunk for warm-start persistence.
  BodyId pair_a = kInvalidBodyId;
  BodyId pair_b = kInvalidBodyId;
};

struct SolverStepStats {
  std::uint32_t velocity_iterations_used = 0;
  std::uint32_t position_iterations_used = 0;
  std::uint64_t warm_hits = 0, warm_misses = 0;
  std::uint64_t velocity_clamps = 0;
  std::uint64_t wakes = 0, sleeps = 0;
  std::uint64_t surface_revision_wakes = 0;
  // Bodies woken by the WF-M5-007 P2 unload support-loss rule.
  std::uint64_t unload_support_wakes = 0;
  std::size_t constraints = 0;
  // Contact points on dormant pairs (neither body can move and no
  // wake-relevant surface change) whose full constraint build was
  // skipped; persistent points and island edges are retained.
  std::size_t dormant_points_skipped = 0;
  // Manifold points dropped because an earlier point this substep
  // already carried the same warm-cache key (duplicate feature).
  std::size_t duplicate_points_skipped = 0;
};

// Deterministic tangent basis for a unit normal.
void tangent_basis(const Vec3d& n, Vec3d& t1, Vec3d& t2);

// Builds constraints from published manifolds plus persisted
// speculative points (updated in place: live points refresh the
// store, stale points beyond the persistence margin drop).
// `index_of` maps BodyId -> solver body index (or -1).
// Warm-start impulses are applied to velocities here (after
// restitution targets are captured from pre-warm velocities).
std::vector<ContactConstraint> build_constraints(
    std::vector<SolverBody>& bodies,
    const std::vector<ContactManifold>& manifolds,
    const std::function<int(BodyId)>& index_of,
    const SurfaceResolver& resolve_surface,
    const SolverSettings& settings,
    std::vector<std::pair<std::uint64_t, CachedImpulse>>& warm_cache,
    std::vector<PersistentPoint>& persistent,
    double h, double gravity_abs, SolverStepStats& stats,
    std::vector<std::pair<int, int>>& dormant_edges,
    std::vector<std::uint64_t>& dormant_keys);

void apply_impulse(SolverBody& body, const Vec3d& impulse, const Vec3d& r);
Vec3d relative_point_velocity(const SolverBody& a, const SolverBody& b,
                              const ContactConstraint& c);

// Wake pass: wakes sleeping islands touched by approaching awake
// bodies or by surface revision changes. `island_of` maps body
// index -> island ordinal (dynamic bodies only, -1 otherwise).
// Returns the number of bodies woken.
std::size_t wake_pass(std::vector<SolverBody>& bodies,
                      const std::vector<ContactConstraint>& constraints,
                      const std::vector<int>& island_of,
                      const SolverSettings& settings, SolverStepStats& stats);

// Returns the number of velocity iterations actually executed
// (tolerance early-exit makes this <= settings.velocity_iterations).
std::uint32_t solve_velocity(std::vector<SolverBody>& bodies,
                             std::vector<ContactConstraint>& constraints,
                             const std::vector<int>& island_of,
                             const SolverSettings& settings);

// Recomputes effective masses after the wake pass (sleeping bodies
// that stayed asleep become infinite-mass anchors). Constraints
// whose normal effective mass collapses to zero are dropped.
void refresh_effective_masses(const std::vector<SolverBody>& bodies,
                              std::vector<ContactConstraint>& constraints);

// Split-impulse position correction. Real velocities untouched.
// Returns the iterations executed (full configured count when
// constraints exist; the loop has no early exit).
std::uint32_t solve_position(std::vector<SolverBody>& bodies,
                             std::vector<ContactConstraint>& constraints,
                             const SolverSettings& settings, double h, double gravity_abs);

void integrate_forces(std::vector<SolverBody>& bodies, double gravity_y, double h,
                      const SolverSettings& settings, SolverStepStats& stats);
void integrate_positions(std::vector<SolverBody>& bodies, double h);
void clamp_speeds(std::vector<SolverBody>& bodies, const SolverSettings& settings,
                  SolverStepStats& stats);

// Island construction over dynamic bodies joined by constraints.
// Returns island ordinal per body (-1 for non-dynamic/inactive)
// and fills `islands` with member index lists sorted by min BodyId.
std::vector<int> compute_islands(
    const std::vector<SolverBody>& bodies,
    const std::vector<ContactConstraint>& constraints,
    const std::vector<std::pair<int, int>>& dormant_edges,
    std::vector<std::vector<int>>& islands);

// Sleep update for one substep of length h. Returns bodies slept.
std::size_t update_sleep(std::vector<SolverBody>& bodies,
                         const std::vector<std::vector<int>>& islands,
                         const SolverSettings& settings, double h,
                         SolverStepStats& stats);

// Rebuilds the warm-start cache from solved constraints. Entries
// whose keys are in `retained_keys` (dormant points skipped this
// substep) carry over so a later wake still warm-starts.
void rebuild_warm_cache(
    const std::vector<ContactConstraint>& constraints,
    std::vector<std::pair<std::uint64_t, CachedImpulse>>& warm_cache,
    const std::vector<std::uint64_t>& retained_keys);

// Warm-cache identity of one contact point. Anchors (shape-local,
// quantized to 1 mm) distinguish duplicate feature points that
// clipping emits at distinct positions under one feature id.
std::uint64_t warm_cache_key(const BroadphasePair& pair, std::uint32_t sub_a,
                             std::uint32_t sub_b, std::uint64_t feature_id,
                             const Vec3d& anchor_a, const Vec3d& anchor_b);

// Persistence identity of a contact point (pair + sub-shapes +
// feature). Speculative-point retention dedups by this identity:
// one retained point per feature, however the clipped anchors
// drift between substeps.
std::uint64_t persistence_key(const BroadphasePair& pair, std::uint32_t sub_a,
                              std::uint32_t sub_b, std::uint64_t feature_id);

}  // namespace wf::physics::detail
