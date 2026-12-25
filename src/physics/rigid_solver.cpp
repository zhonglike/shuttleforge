// WEFTFORGE physics: rigid-body sequential-impulse solver
// (WF-M5-005; design: docs/design/M5_005_SOLVER_DESIGN.md).

#include "rigid_solver_internal.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>

#include "weftforge/physics/rigid_solver.h"
#include "weftforge/physics/surface_material.h"

namespace wf::physics {

const char* to_string(TeleportVelocityPolicy policy) {
  switch (policy) {
    case TeleportVelocityPolicy::Preserve: return "Preserve";
    case TeleportVelocityPolicy::Reset: return "Reset";
    case TeleportVelocityPolicy::Set: return "Set";
    case TeleportVelocityPolicy::Transform: return "Transform";
  }
  return "Unknown";
}

const char* to_string(SurfaceType type) {
  switch (type) {
    case SurfaceType::Generic: return "Generic";
    case SurfaceType::Ground: return "Ground";
    case SurfaceType::Stone: return "Stone";
    case SurfaceType::Wood: return "Wood";
    case SurfaceType::Ice: return "Ice";
    case SurfaceType::Snow: return "Snow";
    case SurfaceType::Custom: return "Custom";
  }
  return "Unknown";
}

Status validate_surface_material(const SurfaceMaterial& s) {
  auto invalid = [](const char* field, const char* rule) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("surface material ") + field + " " + rule);
  };
  if (!std::isfinite(s.friction_static) || s.friction_static < 0.0f) {
    return invalid("friction_static", "must be finite and >= 0");
  }
  if (!std::isfinite(s.friction_dynamic) || s.friction_dynamic < 0.0f) {
    return invalid("friction_dynamic", "must be finite and >= 0");
  }
  if (s.friction_static < s.friction_dynamic) {
    return invalid("friction_static", "must be >= friction_dynamic");
  }
  if (!std::isfinite(s.restitution) || s.restitution < 0.0f || s.restitution > 1.0f) {
    return invalid("restitution", "must be finite and within [0, 1]");
  }
  if (!std::isfinite(s.surface_depth_m) || s.surface_depth_m < 0.0f) {
    return invalid("surface_depth_m", "must be finite and >= 0");
  }
  if (!std::isfinite(s.compaction) || s.compaction < 0.0f || s.compaction > 1.0f) {
    return invalid("compaction", "must be finite and within [0, 1]");
  }
  if (!std::isfinite(s.support_strength) || s.support_strength < 0.0f ||
      s.support_strength > 1.0f) {
    return invalid("support_strength", "must be finite and within [0, 1]");
  }
  if (!std::isfinite(s.deformation_response) || s.deformation_response < 0.0f ||
      s.deformation_response > 1.0f) {
    return invalid("deformation_response", "must be finite and within [0, 1]");
  }
  if (s.has_surface_velocity &&
      (!std::isfinite(s.surface_velocity.x) || !std::isfinite(s.surface_velocity.y) ||
       !std::isfinite(s.surface_velocity.z))) {
    return invalid("surface_velocity", "must be finite");
  }
  return ok_status();
}

SurfaceMaterial surface_from_physics_material(const PhysicsMaterial& material) {
  SurfaceMaterial sample;
  sample.type = SurfaceType::Generic;
  sample.friction_static = material.static_friction;
  sample.friction_dynamic = material.dynamic_friction;
  sample.restitution = material.restitution;
  return sample;
}

Status validate_physics_material(const PhysicsMaterial& m) {
  auto invalid = [](const char* field, const char* rule) {
    return make_error(ErrorCode::InvalidArgument,
                      std::string("physics material ") + field + " " + rule);
  };
  if (!std::isfinite(m.static_friction) || m.static_friction < 0.0f) {
    return invalid("static_friction", "must be finite and >= 0");
  }
  if (!std::isfinite(m.dynamic_friction) || m.dynamic_friction < 0.0f) {
    return invalid("dynamic_friction", "must be finite and >= 0");
  }
  if (m.static_friction < m.dynamic_friction) {
    return invalid("static_friction", "must be >= dynamic_friction");
  }
  if (!std::isfinite(m.restitution) || m.restitution < 0.0f || m.restitution > 1.0f) {
    return invalid("restitution", "must be finite and within [0, 1]");
  }
  if (!std::isfinite(m.density) || m.density <= 0.0f) {
    return invalid("density", "must be finite and > 0");
  }
  return ok_status();
}

namespace detail {

void tangent_basis(const Vec3d& n, Vec3d& t1, Vec3d& t2) {
  // Largest-component axis selection: deterministic and stable.
  const double ax = std::abs(n.x), ay = std::abs(n.y), az = std::abs(n.z);
  Vec3d axis;
  if (ax <= ay && ax <= az) axis = {1, 0, 0};
  else if (ay <= az) axis = {0, 1, 0};
  else axis = {0, 0, 1};
  t1 = n.cross(axis);
  const double len = t1.length();
  t1 = len > 0.0 ? t1 * (1.0 / len) : Vec3d{1, 0, 0};
  t2 = n.cross(t1);
}

void apply_impulse(SolverBody& body, const Vec3d& impulse, const Vec3d& r) {
  const double inv_mass = body.eff_inv_mass();
  if (inv_mass <= 0.0) return;
  body.lin_vel += impulse * inv_mass;
  body.ang_vel += body.world_inv_inertia().mul(r.cross(impulse));
}

Vec3d relative_point_velocity(const SolverBody& a, const SolverBody& b,
                              const ContactConstraint& c) {
  Vec3d va = a.point_velocity(c.ra);
  Vec3d vb = b.point_velocity(c.rb);
  if (c.surf_a.has_surface_velocity) va += c.surf_a.surface_velocity;
  if (c.surf_b.has_surface_velocity) vb += c.surf_b.surface_velocity;
  return vb - va;
}

namespace {

// World inverse inertia cached per body per phase: orientations are
// fixed during the velocity solve and change only through position
// correction (which refreshes the entry it touches), so recomputing
// R * I^-1 * R^T per point per iteration is pure waste.
Mat3d potential_inv_inertia(const SolverBody& body) {
  if (!body.is_dynamic() || !body.active) return Mat3d{};
  const Mat3d r = Mat3d::from_quat(body.orientation);
  return r.mul(body.inv_inertia_local).mul(r.transposed());
}

Mat3d effective_inv_inertia(const SolverBody& body) {
  return body.awake_dynamic() ? potential_inv_inertia(body) : Mat3d{};
}

double effective_mass_cached(const SolverBody& a, const SolverBody& b,
                             const Mat3d& ia, const Mat3d& ib, const Vec3d& ra,
                             const Vec3d& rb, const Vec3d& dir) {
  double k = a.eff_inv_mass() + b.eff_inv_mass();
  if (a.awake_dynamic()) k += dir.dot(ia.mul(ra.cross(dir)).cross(ra));
  if (b.awake_dynamic()) k += dir.dot(ib.mul(rb.cross(dir)).cross(rb));
  return k;
}

double effective_mass_potential_cached(const SolverBody& a, const SolverBody& b,
                                       const Mat3d& ia, const Mat3d& ib,
                                       const Vec3d& ra, const Vec3d& rb,
                                       const Vec3d& dir) {
  const bool ca = a.is_dynamic() && a.active;
  const bool cb = b.is_dynamic() && b.active;
  double k = (ca ? a.inv_mass : 0.0) + (cb ? b.inv_mass : 0.0);
  if (ca) k += dir.dot(ia.mul(ra.cross(dir)).cross(ra));
  if (cb) k += dir.dot(ib.mul(rb.cross(dir)).cross(rb));
  return k;
}

// Cross term of the 2x2 tangent mass matrix:
// k12 = t1 . ((IA^-1 (rA x t2)) x rA) + t1 . ((IB^-1 (rB x t2)) x rB)
// (linear terms vanish: t1 . t2 = 0).
double tangent_cross_cached(const SolverBody& a, const SolverBody& b,
                            const Mat3d& ia, const Mat3d& ib, const Vec3d& ra,
                            const Vec3d& rb, const Vec3d& t1, const Vec3d& t2,
                            bool potential) {
  auto term = [&](const SolverBody& body, const Mat3d& inv_inertia, const Vec3d& r) {
    const bool counts =
        potential ? (body.is_dynamic() && body.active) : body.awake_dynamic();
    if (!counts) return 0.0;
    return t1.dot(inv_inertia.mul(r.cross(t2)).cross(r));
  };
  return term(a, ia, ra) + term(b, ib, rb);
}

void apply_impulse_cached(SolverBody& body, const Mat3d& inv_inertia,
                          const Vec3d& impulse, const Vec3d& r) {
  const double inv_mass = body.eff_inv_mass();
  if (inv_mass <= 0.0) return;
  body.lin_vel += impulse * inv_mass;
  body.ang_vel += inv_inertia.mul(r.cross(impulse));
}

const CachedImpulse* find_cached(
    const std::vector<std::pair<std::uint64_t, CachedImpulse>>& cache,
    std::uint64_t key) {
  // Cache is kept sorted by key (rebuild_warm_cache sorts).
  const auto it = std::lower_bound(
      cache.begin(), cache.end(), key,
      [](const std::pair<std::uint64_t, CachedImpulse>& e, std::uint64_t k) {
        return e.first < k;
      });
  if (it != cache.end() && it->first == key) return &it->second;
  return nullptr;
}

}  // namespace

std::uint64_t warm_cache_key(const BroadphasePair& pair, std::uint32_t sub_a,
                             std::uint32_t sub_b, std::uint64_t feature_id,
                             const Vec3d& anchor_a, const Vec3d& anchor_b) {
  // FNV-1a over the identifying fields (same family as manifold_id).
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xFFull;
      h *= 1099511628211ull;
    }
  };
  auto mix_anchor = [&mix](const Vec3d& a) {
    mix(static_cast<std::uint64_t>(std::llround(a.x * 1000.0)));
    mix(static_cast<std::uint64_t>(std::llround(a.y * 1000.0)));
    mix(static_cast<std::uint64_t>(std::llround(a.z * 1000.0)));
  };
  mix(pair.a.high); mix(pair.a.low); mix(pair.b.high); mix(pair.b.low);
  mix(sub_a); mix(sub_b); mix(feature_id);
  mix_anchor(anchor_a);
  mix_anchor(anchor_b);
  return h;
}

std::uint64_t persistence_key(const BroadphasePair& pair, std::uint32_t sub_a,
                              std::uint32_t sub_b, std::uint64_t feature_id) {
  std::uint64_t h = 1469598103934665603ull;
  auto mix = [&h](std::uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h ^= (v >> (i * 8)) & 0xFFull;
      h *= 1099511628211ull;
    }
  };
  mix(pair.a.high); mix(pair.a.low); mix(pair.b.high); mix(pair.b.low);
  mix(sub_a); mix(sub_b); mix(feature_id);
  return h;
}

namespace {

Vec3d anchor_world_of(const SolverBody& body, const Vec3d& anchor_local) {
  return body.origin() + body.orientation.rotate(anchor_local);
}

double sinkage_of_side(const SurfaceSide& side, double load_factor) {
  if (side.depth_m <= 0.0) return 0.0;
  const double sink = side.depth_m * side.deformation_response *
                      (1.0 - side.compaction) *
                      (1.0 - side.support_strength * load_factor);
  return std::clamp(sink, 0.0, side.depth_m);
}

// Fills one constraint from geometric inputs. Returns false when
// the point must be dropped (degenerate normal / zero effective
// mass). `sep` is the separation at build time.
bool fill_constraint(ContactConstraint& c, SolverBody& a, SolverBody& b,
                     const Mat3d& ia_potential, const Mat3d& ib_potential,
                     const Mat3d& ia_effective, const Mat3d& ib_effective,
                     const SurfaceResolver& resolve_surface,
                     const SolverSettings& settings,
                     const std::vector<std::pair<std::uint64_t, CachedImpulse>>& warm_cache,
                     double sep, double h, double gravity_abs,
                     SolverStepStats& stats) {
  const double nlen = c.normal.length();
  if (nlen <= 0.0 || !c.normal.finite()) return false;
  c.normal = c.normal * (1.0 / nlen);
  tangent_basis(c.normal, c.t1, c.t2);
  c.pa0 = anchor_world_of(a, c.anchor_a);
  c.pb0 = anchor_world_of(b, c.anchor_b);
  c.sep0 = sep;
  c.ra = c.point - a.com;
  c.rb = c.point - b.com;
  c.key = warm_cache_key(c.pair, c.sub_a, c.sub_b, c.feature_id, c.anchor_a,
                         c.anchor_b);
  c.kn = effective_mass_potential_cached(a, b, ia_potential, ib_potential, c.ra,
                                         c.rb, c.normal);
  c.kt11 = effective_mass_potential_cached(a, b, ia_potential, ib_potential,
                                           c.ra, c.rb, c.t1);
  c.kt22 = effective_mass_potential_cached(a, b, ia_potential, ib_potential,
                                           c.ra, c.rb, c.t2);
  c.kt12 = tangent_cross_cached(a, b, ia_potential, ib_potential, c.ra, c.rb,
                                c.t1, c.t2, true);
  if (c.kn <= 0.0 || c.kt11 <= 0.0 || c.kt22 <= 0.0) return false;
  c.surf_a = resolve_surface(c.a, c.point, c.normal);
  c.surf_b = resolve_surface(c.b, c.point, c.normal);
  c.mu_static = std::sqrt(c.surf_a.mu_static * c.surf_b.mu_static);
  c.mu_dynamic = std::sqrt(c.surf_a.mu_dynamic * c.surf_b.mu_dynamic);
  const double restitution = std::max(c.surf_a.restitution, c.surf_b.restitution);
  // Load-dependent sinkage allowance (design 4.3): load factor
  // from the warm-started normal impulse of the previous substep.
  double load_factor = 0.0;
  if (settings.enable_warm_starting) {
    if (const CachedImpulse* cached = find_cached(warm_cache, c.key)) {
      const double eff_mass = 1.0 / c.kn;
      if (gravity_abs > 0.0 && h > 0.0) {
        load_factor = std::clamp(cached->n / (eff_mass * gravity_abs * h), 0.0, 1.0);
      }
    }
  }
  c.allowed_penetration = settings.contact_slop_m + sinkage_of_side(c.surf_a, load_factor) +
                          sinkage_of_side(c.surf_b, load_factor);
  // Normal velocity target (pre-warm-start velocity; iterations
  // can never raise it):
  //  - separated point (speculative): may close at sep/h so it
  //    just touches this substep;
  //  - penetrating point: restitution target, but soft surfaces
  //    may keep sinking at a bounded rate until the sinkage
  //    allowance is consumed (snow support builds with depth).
  const double vn0 = relative_point_velocity(a, b, c).dot(c.normal);
  if (sep > 0.0) {
    c.vn_target = -sep / h;
  } else {
    c.vn_target = (vn0 < -settings.restitution_threshold_mps) ? -restitution * vn0 : 0.0;
    const double remaining = c.allowed_penetration + sep;  // sep <= 0
    if (remaining > 0.0 && c.vn_target <= 0.0) {
      // No restitution bounce: soft surface keeps sinking at a
      // bounded rate until the allowance is consumed.
      const double sink_rate = std::min(0.25, 0.2 * remaining / h);
      c.vn_target = -sink_rate;
    }
  }
  if (settings.enable_warm_starting) {
    if (const CachedImpulse* cached = find_cached(warm_cache, c.key)) {
      c.acc_n = cached->n;
      c.acc_t1 = cached->t1;
      c.acc_t2 = cached->t2;
      const Vec3d impulse = c.normal * c.acc_n + c.t1 * c.acc_t1 + c.t2 * c.acc_t2;
      apply_impulse_cached(a, ia_effective, -impulse, c.ra);
      apply_impulse_cached(b, ib_effective, impulse, c.rb);
      ++stats.warm_hits;
    } else {
      ++stats.warm_misses;
    }
  }
  return true;
}

}  // namespace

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
    std::vector<std::uint64_t>& dormant_keys) {
  constexpr double kPersistenceMarginM = 0.01;
  dormant_edges.clear();
  dormant_keys.clear();
  // Per-body world inverse inertia, computed once per build.
  std::vector<Mat3d> inv_inertia_potential(bodies.size());
  std::vector<Mat3d> inv_inertia_effective(bodies.size());
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    inv_inertia_potential[i] = potential_inv_inertia(bodies[i]);
    inv_inertia_effective[i] = effective_inv_inertia(bodies[i]);
  }
  std::vector<ContactConstraint> constraints;
  std::vector<PersistentPoint> next_persistent;
  std::vector<std::uint64_t> live_keys;
  // Warm-cache keys already built this substep. Manifolds can
  // carry duplicate feature points (clipping duplicates a vertex);
  // building both would double-apply warm impulses and make the
  // result depend on warm-cache tie-breaking, so the first point
  // per key wins (canonical manifold order).
  std::unordered_set<std::uint64_t> built_keys;
  // Previous substep's persistent points by key, for surface
  // revision change detection (material change wakes sleepers).
  std::vector<std::pair<std::uint64_t, const PersistentPoint*>> old_by_key;
  old_by_key.reserve(persistent.size());
  for (const PersistentPoint& pp : persistent) {
    old_by_key.push_back(
        {persistence_key(pp.pair, pp.sub_a, pp.sub_b, pp.feature_id), &pp});
  }
  std::sort(old_by_key.begin(), old_by_key.end(),
            [](const auto& x, const auto& y) { return x.first < y.first; });
  auto find_old = [&](std::uint64_t key) -> const PersistentPoint* {
    const auto it = std::lower_bound(
        old_by_key.begin(), old_by_key.end(), key,
        [](const std::pair<std::uint64_t, const PersistentPoint*>& e, std::uint64_t k) {
          return e.first < k;
        });
    return (it != old_by_key.end() && it->first == key) ? it->second : nullptr;
  };
  auto mark_revision_change = [&](ContactConstraint& c) {
    const PersistentPoint* old =
        find_old(persistence_key(c.pair, c.sub_a, c.sub_b, c.feature_id));
    if (old == nullptr) return;
    c.surface_revision_changed =
        (c.surf_a.from_provider && old->revision_a != c.surf_a.revision) ||
        (c.surf_b.from_provider && old->revision_b != c.surf_b.revision);
  };
  // Wake relevance for a dormant point (neither body can move):
  // mirrors wake_pass exactly -- surface revision change, approach
  // speed, tangential slip (surface velocity), optional impulse
  // threshold. Dormant bodies have zero point velocity, so the
  // relative velocity is the surface-velocity difference.
  auto dormant_wake_relevant = [&](const SolverBody& a, const SolverBody& b,
                                   const Mat3d& ia_pot, const Mat3d& ib_pot,
                                   const Vec3d& point, const Vec3d& normal,
                                   const SurfaceSide& sa, const SurfaceSide& sb,
                                   const PersistentPoint* old) {
    if (old != nullptr &&
        ((sa.from_provider && old->revision_a != sa.revision) ||
         (sb.from_provider && old->revision_b != sb.revision))) {
      return true;
    }
    Vec3d rel{};
    if (sb.has_surface_velocity) rel += sb.surface_velocity;
    if (sa.has_surface_velocity) rel -= sa.surface_velocity;
    const double vn = rel.dot(normal);
    const double slip = (rel - normal * vn).length();
    const double threshold = settings.sleep_linear_speed_mps;
    if (vn < -threshold || slip > threshold) return true;
    if (settings.wake_impulse_threshold_ns > 0.0f && vn < 0.0) {
      const double kn = effective_mass_potential_cached(
          a, b, ia_pot, ib_pot, point - a.com, point - b.com, normal);
      if (kn > 0.0 && -vn / kn > settings.wake_impulse_threshold_ns) return true;
    }
    return false;
  };
  for (const ContactManifold& manifold : manifolds) {
    const int ia = index_of(manifold.pair.a);
    const int ib = index_of(manifold.pair.b);
    if (ia < 0 || ib < 0) continue;
    SolverBody& a = bodies[static_cast<std::size_t>(ia)];
    SolverBody& b = bodies[static_cast<std::size_t>(ib)];
    if (!a.active || !b.active) continue;
    // Static-static and kinematic-kinematic pairs carry no dynamic
    // constraint (narrowphase already filters most; keep the solver
    // honest if a manifold slips through).
    if (!a.is_dynamic() && !b.is_dynamic()) continue;
    // Dormant pair: neither body can move this substep. Full
    // constraints would be inert (zero velocities, penetration at
    // slop equilibrium); only wake relevance matters. Sample the
    // surfaces, and either fall through to the full build (wake
    // relevant) or retain persistent points + island edges and
    // skip the constraint build.
    if (!a.has_motion() && !b.has_motion()) {
      struct DormantSample {
        const ContactPoint* point = nullptr;
        Vec3d normal{};
        SurfaceSide sa, sb;
        std::uint64_t key = 0;
        bool degenerate = false;
      };
      std::vector<DormantSample> samples;
      bool any_wake = false;
      for (const ContactPoint& point : manifold.points) {
        DormantSample sample;
        sample.point = &point;
        sample.key = warm_cache_key(manifold.pair, point.sub_shape_a,
                                    point.sub_shape_b, point.feature_id,
                                    anchor_a_of(point), anchor_b_of(point));
        sample.normal = to_d(point.normal);
        const double nlen = sample.normal.length();
        if (nlen <= 0.0 || !sample.normal.finite()) {
          sample.degenerate = true;
          samples.push_back(sample);
          continue;
        }
        sample.normal = sample.normal * (1.0 / nlen);
        const Vec3d wp = to_d(point.position);
        sample.sa = resolve_surface(ia, wp, sample.normal);
        sample.sb = resolve_surface(ib, wp, sample.normal);
        any_wake = any_wake ||
                   dormant_wake_relevant(
                       a, b, inv_inertia_potential[ia], inv_inertia_potential[ib],
                       wp, sample.normal, sample.sa, sample.sb,
                       find_old(persistence_key(manifold.pair, point.sub_shape_a,
                                                point.sub_shape_b,
                                                point.feature_id)));
        samples.push_back(sample);
      }
      if (!any_wake) {
        for (const DormantSample& sample : samples) {
          if (sample.degenerate) continue;
          const ContactPoint& point = *sample.point;
          live_keys.push_back(persistence_key(manifold.pair, point.sub_shape_a,
                                              point.sub_shape_b,
                                              point.feature_id));
          dormant_keys.push_back(sample.key);
          PersistentPoint pp;
          pp.key = sample.key;
          pp.pair = manifold.pair;
          pp.sub_a = point.sub_shape_a;
          pp.sub_b = point.sub_shape_b;
          pp.feature_id = point.feature_id;
          pp.normal = sample.normal;
          pp.anchor_a = anchor_a_of(point);
          pp.anchor_b = anchor_b_of(point);
          pp.sep0 = point.separation;
          pp.pa0 = anchor_world_of(a, pp.anchor_a);
          pp.pb0 = anchor_world_of(b, pp.anchor_b);
          pp.revision_a = sample.sa.revision;
          pp.revision_b = sample.sb.revision;
          next_persistent.push_back(pp);
          ++stats.dormant_points_skipped;
        }
        if (a.is_dynamic() && b.is_dynamic()) dormant_edges.push_back({ia, ib});
        continue;
      }
    }
    for (const ContactPoint& point : manifold.points) {
      const std::uint64_t point_key = warm_cache_key(
          manifold.pair, point.sub_shape_a, point.sub_shape_b, point.feature_id,
          anchor_a_of(point), anchor_b_of(point));
      if (!built_keys.insert(point_key).second) {
        ++stats.duplicate_points_skipped;
        continue;
      }
      ContactConstraint c;
      c.a = ia;
      c.b = ib;
      c.pair = manifold.pair;
      c.sub_a = point.sub_shape_a;
      c.sub_b = point.sub_shape_b;
      c.feature_id = point.feature_id;
      c.point = to_d(point.position);
      c.normal = to_d(point.normal);
      c.anchor_a = anchor_a_of(point);
      c.anchor_b = anchor_b_of(point);
      if (!fill_constraint(c, a, b, inv_inertia_potential[ia],
                           inv_inertia_potential[ib], inv_inertia_effective[ia],
                           inv_inertia_effective[ib], resolve_surface, settings,
                           warm_cache, point.separation, h, gravity_abs, stats)) {
        continue;
      }
      mark_revision_change(c);
      live_keys.push_back(
          persistence_key(c.pair, c.sub_a, c.sub_b, c.feature_id));
      PersistentPoint pp;
      pp.key = c.key;
      pp.pair = c.pair;
      pp.sub_a = c.sub_a;
      pp.sub_b = c.sub_b;
      pp.feature_id = c.feature_id;
      pp.normal = c.normal;
      pp.anchor_a = c.anchor_a;
      pp.anchor_b = c.anchor_b;
      pp.sep0 = c.sep0;
      pp.pa0 = c.pa0;
      pp.pb0 = c.pb0;
      pp.revision_a = c.surf_a.revision;
      pp.revision_b = c.surf_b.revision;
      next_persistent.push_back(pp);
      constraints.push_back(c);
    }
  }
  // Persisted speculative points: keep face-contact corners that
  // rotated above the narrowphase threshold this substep.
  std::sort(live_keys.begin(), live_keys.end());
  for (const PersistentPoint& pp : persistent) {
    const std::uint64_t key =
        persistence_key(pp.pair, pp.sub_a, pp.sub_b, pp.feature_id);
    if (std::binary_search(live_keys.begin(), live_keys.end(), key)) continue;
    const int ia = index_of(pp.pair.a);
    const int ib = index_of(pp.pair.b);
    if (ia < 0 || ib < 0) continue;
    SolverBody& a = bodies[static_cast<std::size_t>(ia)];
    SolverBody& b = bodies[static_cast<std::size_t>(ib)];
    if (!a.active || !b.active) continue;
    if (!a.is_dynamic() && !b.is_dynamic()) continue;
    const Vec3d pa = anchor_world_of(a, pp.anchor_a);
    const Vec3d pb = anchor_world_of(b, pp.anchor_b);
    const double sep = pp.sep0 + ((pb - pp.pb0) - (pa - pp.pa0)).dot(pp.normal);
    if (sep > kPersistenceMarginM || sep < -0.1) continue;
    if (!a.has_motion() && !b.has_motion()) {
      const Vec3d wp = (pa + pb) * 0.5;
      const SurfaceSide sa = resolve_surface(ia, wp, pp.normal);
      const SurfaceSide sb = resolve_surface(ib, wp, pp.normal);
      if (!dormant_wake_relevant(a, b, inv_inertia_potential[ia],
                                 inv_inertia_potential[ib], wp, pp.normal, sa,
                                 sb, &pp)) {
        PersistentPoint kept = pp;
        kept.revision_a = sa.revision;
        kept.revision_b = sb.revision;
        next_persistent.push_back(kept);
        dormant_keys.push_back(pp.key);
        if (a.is_dynamic() && b.is_dynamic()) dormant_edges.push_back({ia, ib});
        ++stats.dormant_points_skipped;
        continue;
      }
    }
    ContactConstraint c;
    c.a = ia;
    c.b = ib;
    c.pair = pp.pair;
    c.sub_a = pp.sub_a;
    c.sub_b = pp.sub_b;
    c.feature_id = pp.feature_id;
    c.normal = pp.normal;
    c.anchor_a = pp.anchor_a;
    c.anchor_b = pp.anchor_b;
    c.point = (pa + pb) * 0.5;
    if (!fill_constraint(c, a, b, inv_inertia_potential[ia],
                         inv_inertia_potential[ib], inv_inertia_effective[ia],
                         inv_inertia_effective[ib], resolve_surface, settings,
                         warm_cache, sep, h, gravity_abs, stats)) {
      continue;
    }
    mark_revision_change(c);
    PersistentPoint kept = pp;
    kept.key = c.key;
    kept.sep0 = c.sep0;
    kept.pa0 = c.pa0;
    kept.pb0 = c.pb0;
    kept.revision_a = c.surf_a.revision;
    kept.revision_b = c.surf_b.revision;
    next_persistent.push_back(kept);
    constraints.push_back(c);
  }
  persistent = std::move(next_persistent);
  stats.constraints = constraints.size();
  return constraints;
}

void rebuild_warm_cache(
    const std::vector<ContactConstraint>& constraints,
    std::vector<std::pair<std::uint64_t, CachedImpulse>>& warm_cache,
    const std::vector<std::uint64_t>& retained_keys) {
  std::vector<std::pair<std::uint64_t, CachedImpulse>> retained;
  if (!retained_keys.empty()) {
    std::vector<std::uint64_t> keys = retained_keys;
    std::sort(keys.begin(), keys.end());
    for (const auto& entry : warm_cache) {
      if (std::binary_search(keys.begin(), keys.end(), entry.first)) {
        retained.push_back(entry);
      }
    }
  }
  warm_cache.clear();
  warm_cache.reserve(constraints.size() + retained.size());
  for (const ContactConstraint& c : constraints) {
    CachedImpulse cached;
    cached.n = c.acc_n;
    cached.t1 = c.acc_t1;
    cached.t2 = c.acc_t2;
    cached.revision_a = c.surf_a.revision;
    cached.revision_b = c.surf_b.revision;
    cached.pair_a = c.pair.a;
    cached.pair_b = c.pair.b;
    warm_cache.push_back({c.key, cached});
  }
  warm_cache.insert(warm_cache.end(), retained.begin(), retained.end());
  // Plain sort, no dedup: manifolds can carry duplicate feature
  // keys, and find_cached's first-match choice among duplicates is
  // part of the validated solver behavior (deterministic for a
  // fixed input sequence under same-build determinism).
  std::sort(warm_cache.begin(), warm_cache.end(),
            [](const auto& x, const auto& y) { return x.first < y.first; });
}

std::vector<int> compute_islands(
    const std::vector<SolverBody>& bodies,
    const std::vector<ContactConstraint>& constraints,
    const std::vector<std::pair<int, int>>& dormant_edges,
    std::vector<std::vector<int>>& islands) {
  const int n = static_cast<int>(bodies.size());
  std::vector<int> parent(static_cast<std::size_t>(n), -1);
  for (int i = 0; i < n; ++i) {
    if (bodies[static_cast<std::size_t>(i)].is_dynamic() &&
        bodies[static_cast<std::size_t>(i)].active) {
      parent[static_cast<std::size_t>(i)] = i;
    }
  }
  std::function<int(int)> find = [&](int x) {
    int root = x;
    while (parent[static_cast<std::size_t>(root)] != root) {
      root = parent[static_cast<std::size_t>(root)];
    }
    while (parent[static_cast<std::size_t>(x)] != root) {
      const int next = parent[static_cast<std::size_t>(x)];
      parent[static_cast<std::size_t>(x)] = root;
      x = next;
    }
    return root;
  };
  for (const ContactConstraint& c : constraints) {
    if (parent[static_cast<std::size_t>(c.a)] < 0 ||
        parent[static_cast<std::size_t>(c.b)] < 0) {
      continue;  // only dynamic-dynamic edges merge islands
    }
    const int ra = find(c.a), rb = find(c.b);
    if (ra != rb) parent[static_cast<std::size_t>(std::max(ra, rb))] = std::min(ra, rb);
  }
  // Dormant dynamic-dynamic contacts keep island membership (and
  // therefore island-granular sleep/wake) without built constraints.
  for (const auto& edge : dormant_edges) {
    if (parent[static_cast<std::size_t>(edge.first)] < 0 ||
        parent[static_cast<std::size_t>(edge.second)] < 0) {
      continue;
    }
    const int ra = find(edge.first), rb = find(edge.second);
    if (ra != rb) parent[static_cast<std::size_t>(std::max(ra, rb))] = std::min(ra, rb);
  }
  islands.clear();
  std::vector<int> island_of(static_cast<std::size_t>(n), -1);
  std::unordered_map<int, int> root_to_island;
  for (int i = 0; i < n; ++i) {
    if (parent[static_cast<std::size_t>(i)] < 0) continue;
    const int root = find(i);
    auto [it, inserted] = root_to_island.emplace(root, static_cast<int>(islands.size()));
    if (inserted) islands.push_back({});
    island_of[static_cast<std::size_t>(i)] = it->second;
    islands[static_cast<std::size_t>(it->second)].push_back(i);
  }
  // Deterministic island order: by smallest BodyId in the island.
  std::vector<int> order(islands.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = static_cast<int>(i);
  std::sort(order.begin(), order.end(), [&](int x, int y) {
    return bodies[static_cast<std::size_t>(islands[static_cast<std::size_t>(x)].front())].id <
           bodies[static_cast<std::size_t>(islands[static_cast<std::size_t>(y)].front())].id;
  });
  std::vector<std::vector<int>> sorted;
  std::vector<int> remap(islands.size(), -1);
  for (std::size_t i = 0; i < order.size(); ++i) {
    remap[static_cast<std::size_t>(order[i])] = static_cast<int>(i);
    sorted.push_back(islands[static_cast<std::size_t>(order[i])]);
  }
  for (int& v : island_of) {
    if (v >= 0) v = remap[static_cast<std::size_t>(v)];
  }
  islands = std::move(sorted);
  return island_of;
}

namespace {

void wake_island(std::vector<SolverBody>& bodies, const std::vector<int>& island_of,
                 int body_index, SolverStepStats& stats) {
  const int island = island_of[static_cast<std::size_t>(body_index)];
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    if (island_of[i] != island) continue;
    SolverBody& body = bodies[i];
    if (body.is_dynamic() && body.sleeping) {
      body.sleeping = false;
      body.sleep_timer = 0.0;
      body.woke_this_step = true;
      ++stats.wakes;
    }
  }
}

}  // namespace

std::size_t wake_pass(std::vector<SolverBody>& bodies,
                      const std::vector<ContactConstraint>& constraints,
                      const std::vector<int>& island_of,
                      const SolverSettings& settings, SolverStepStats& stats) {
  if (!settings.enable_sleeping) return 0;
  std::size_t woken = 0;
  // WF-M5-007 P2 unload support-loss rule (design section 6.3):
  // a sleeping body whose contacts were invalidated by a region
  // unload wakes with its island unless a remaining contact
  // still supports it. Island granularity matters: a body
  // supported only by another body that itself lost support
  // wakes through the shared island, never floats. Evaluation
  // order is solver-body index order (BodyId order), so the
  // outcome is worker-count independent.
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    SolverBody& body = bodies[i];
    if (!body.is_dynamic() || !body.sleeping || !body.active) continue;
    if (!body.unload_wake_relevant || body.has_support) continue;
    if (island_of[i] < 0) continue;
    wake_island(bodies, island_of, static_cast<int>(i), stats);
    ++stats.unload_support_wakes;
    ++woken;
  }
  for (const ContactConstraint& c : constraints) {
    SolverBody& a = bodies[static_cast<std::size_t>(c.a)];
    SolverBody& b = bodies[static_cast<std::size_t>(c.b)];
    const bool a_sleep = a.is_dynamic() && a.sleeping;
    const bool b_sleep = b.is_dynamic() && b.sleeping;
    if (!a_sleep && !b_sleep) continue;
    // Surface revision change under a sleeping body wakes it
    // (material change is a wake event, verdict requirement 5).
    if (c.surface_revision_changed) {
      if (a_sleep) { wake_island(bodies, island_of, c.a, stats); ++woken; }
      if (b_sleep) { wake_island(bodies, island_of, c.b, stats); ++woken; }
      ++stats.surface_revision_wakes;
      continue;
    }
    if (a_sleep && b_sleep) continue;
    // Approach-speed wake: an awake body moving into the sleeping
    // body faster than the sleep speed wakes its island. Resting
    // contact (approach ~ gravity drip) never wakes. Tangential
    // slip above the threshold also wakes: a moving surface
    // (conveyor) or a sliding body must not drag a sleeper
    // silently.
    const Vec3d rel = relative_point_velocity(a, b, c);
    const double vn = rel.dot(c.normal);
    const double slip = (rel - c.normal * vn).length();
    const double threshold = settings.sleep_linear_speed_mps;
    bool wake = vn < -threshold || slip > threshold;
    if (!wake && settings.wake_impulse_threshold_ns > 0.0f) {
      // Impulse that stopping the approach would require.
      const double needed = -vn / c.kn;
      wake = needed > settings.wake_impulse_threshold_ns;
    }
    if (wake) {
      if (a_sleep) { wake_island(bodies, island_of, c.a, stats); ++woken; }
      if (b_sleep) { wake_island(bodies, island_of, c.b, stats); ++woken; }
    }
  }
  return woken;
}

void refresh_effective_masses(const std::vector<SolverBody>& bodies,
                              std::vector<ContactConstraint>& constraints) {
  std::vector<Mat3d> inv_inertia(bodies.size());
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    inv_inertia[i] = effective_inv_inertia(bodies[i]);
  }
  std::vector<ContactConstraint> kept;
  kept.reserve(constraints.size());
  for (ContactConstraint& c : constraints) {
    const SolverBody& a = bodies[static_cast<std::size_t>(c.a)];
    const SolverBody& b = bodies[static_cast<std::size_t>(c.b)];
    const Mat3d& ia = inv_inertia[static_cast<std::size_t>(c.a)];
    const Mat3d& ib = inv_inertia[static_cast<std::size_t>(c.b)];
    c.kn = effective_mass_cached(a, b, ia, ib, c.ra, c.rb, c.normal);
    c.kt11 = effective_mass_cached(a, b, ia, ib, c.ra, c.rb, c.t1);
    c.kt22 = effective_mass_cached(a, b, ia, ib, c.ra, c.rb, c.t2);
    c.kt12 = tangent_cross_cached(a, b, ia, ib, c.ra, c.rb, c.t1, c.t2, false);
    if (c.kn <= 0.0 || c.kt11 <= 0.0 || c.kt22 <= 0.0) continue;
    kept.push_back(c);
  }
  constraints = std::move(kept);
}

std::uint32_t solve_velocity(std::vector<SolverBody>& bodies,
                             std::vector<ContactConstraint>& constraints,
                             const std::vector<int>& island_of,
                             const SolverSettings& settings) {
  // Island order: constraints grouped by island ordinal (a sleeping
  // island with no awake member contributes only infinite-mass
  // anchors and needs no iterations).
  std::vector<std::size_t> order(constraints.size());
  for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) {
    const int ix = island_of[static_cast<std::size_t>(constraints[x].a)];
    const int iy = island_of[static_cast<std::size_t>(constraints[y].a)];
    const int kx = ix >= 0 ? ix : island_of[static_cast<std::size_t>(constraints[x].b)];
    const int ky = iy >= 0 ? iy : island_of[static_cast<std::size_t>(constraints[y].b)];
    return kx < ky;
  });
  // Iterate to a velocity-correction tolerance (deterministic:
  // the residual is a pure function of solver state). Small
  // islands converge in a few sweeps; deep piles keep iterating
  // to the cap. Fixed-count iteration over-converges small stacks
  // into a position-correction rocking cycle and under-converges
  // piles into creep; tolerance iteration avoids both.
  constexpr double kVelocityTolerance = 2e-5;  // m/s correction
  // Orientations are fixed during the velocity solve: cache the
  // world inverse inertia per body once.
  std::vector<Mat3d> inv_inertia(bodies.size());
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    inv_inertia[i] = effective_inv_inertia(bodies[i]);
  }
  std::uint32_t iterations_used = 0;
  for (std::uint32_t iter = 0; iter < settings.velocity_iterations; ++iter) {
    iterations_used = iter + 1;
    double max_correction = 0.0;
    for (std::size_t oi : order) {
      ContactConstraint& c = constraints[oi];
      SolverBody& a = bodies[static_cast<std::size_t>(c.a)];
      SolverBody& b = bodies[static_cast<std::size_t>(c.b)];
      if (!a.awake_dynamic() && !b.awake_dynamic()) continue;
      // Normal impulse with accumulated non-negative clamp.
      const double vn = relative_point_velocity(a, b, c).dot(c.normal);
      double lambda = -(vn - c.vn_target) / c.kn;
      const double new_acc_n = std::max(0.0, c.acc_n + lambda);
      lambda = new_acc_n - c.acc_n;
      c.acc_n = new_acc_n;
      max_correction = std::max(max_correction, std::abs(lambda) * c.kn);
      apply_impulse_cached(a, inv_inertia[static_cast<std::size_t>(c.a)],
                           c.normal * -lambda, c.ra);
      apply_impulse_cached(b, inv_inertia[static_cast<std::size_t>(c.b)],
                           c.normal * lambda, c.rb);
      // Friction: per-tangent diagonal solve zeroes relative
      // tangent velocity; static cone sticks, beyond it dynamic
      // clamp. (A full 2x2 block solve was tried and rejected: it
      // oscillates across the points of a face manifold and
      // destabilizes stacks; the diagonal form with iteration is
      // the stable standard choice.)
      const Vec3d vt = relative_point_velocity(a, b, c);
      const double vt1 = vt.dot(c.t1);
      const double vt2 = vt.dot(c.t2);
      double new_t1 = c.acc_t1 - vt1 / c.kt11;
      double new_t2 = c.acc_t2 - vt2 / c.kt22;
      const double mag = std::sqrt(new_t1 * new_t1 + new_t2 * new_t2);
      const double static_max = c.mu_static * c.acc_n;
      if (mag > static_max) {
        const double dynamic_max = c.mu_dynamic * c.acc_n;
        const double scale = mag > 0.0 ? dynamic_max / mag : 0.0;
        new_t1 *= scale;
        new_t2 *= scale;
      }
      const Vec3d impulse = c.t1 * (new_t1 - c.acc_t1) + c.t2 * (new_t2 - c.acc_t2);
      max_correction = std::max(
          max_correction,
          std::abs(new_t1 - c.acc_t1) * c.kt11 + std::abs(new_t2 - c.acc_t2) * c.kt22);
      c.acc_t1 = new_t1;
      c.acc_t2 = new_t2;
      apply_impulse_cached(a, inv_inertia[static_cast<std::size_t>(c.a)], -impulse,
                           c.ra);
      apply_impulse_cached(b, inv_inertia[static_cast<std::size_t>(c.b)], impulse,
                           c.rb);
    }
    if (max_correction < kVelocityTolerance) break;
  }
  return iterations_used;
}

namespace {

double sinkage_of(const SurfaceSide& side, double load_factor) {
  const double support = side.support_strength * load_factor;
  const double sink = side.depth_m * side.deformation_response *
                      (1.0 - side.compaction) * (1.0 - support);
  return std::clamp(sink, 0.0, side.depth_m);
}

Vec3d anchor_world(const SolverBody& body, const Vec3d& anchor_local) {
  return body.origin() + body.orientation.rotate(anchor_local);
}

}  // namespace

std::uint32_t solve_position(std::vector<SolverBody>& bodies,
                             std::vector<ContactConstraint>& constraints,
                             const SolverSettings& settings, double h, double gravity_abs) {
  // World inverse inertia cached per body; refreshed for a body
  // whenever position correction rotates it.
  std::vector<Mat3d> inv_inertia(bodies.size());
  for (std::size_t i = 0; i < bodies.size(); ++i) {
    inv_inertia[i] = effective_inv_inertia(bodies[i]);
  }
  for (std::uint32_t iter = 0; iter < settings.position_iterations; ++iter) {
    for (ContactConstraint& c : constraints) {
      SolverBody& a = bodies[static_cast<std::size_t>(c.a)];
      SolverBody& b = bodies[static_cast<std::size_t>(c.b)];
      if (!a.awake_dynamic() && !b.awake_dynamic()) continue;
      const Vec3d pa = anchor_world(a, c.anchor_a);
      const Vec3d pb = anchor_world(b, c.anchor_b);
      // Separation tracked from the narrowphase value (anchors are
      // not guaranteed surface points; see ContactConstraint).
      const double sep = c.sep0 + ((pb - c.pb0) - (pa - c.pa0)).dot(c.normal);
      // Load-dependent sinkage allowance (design 4.3), refined
      // with the solved normal impulse of this substep.
      const double inv_mass_sum = a.eff_inv_mass() + b.eff_inv_mass();
      double load_factor = 1.0;
      if (inv_mass_sum > 0.0 && gravity_abs > 0.0 && h > 0.0) {
        const double m_eff = 1.0 / inv_mass_sum;
        load_factor = std::clamp(c.acc_n / (m_eff * gravity_abs * h), 0.0, 1.0);
      }
      const double allowed = settings.contact_slop_m + sinkage_of(c.surf_a, load_factor) +
                             sinkage_of(c.surf_b, load_factor);
      const double penetration = -sep - allowed;
      if (penetration <= 0.0 && c.acc_p <= 0.0) continue;
      const Vec3d ra = pa - a.com;
      const Vec3d rb = pb - b.com;
      const double kn = effective_mass_cached(
          a, b, inv_inertia[static_cast<std::size_t>(c.a)],
          inv_inertia[static_cast<std::size_t>(c.b)], ra, rb, c.normal);
      if (kn <= 0.0) continue;
      // Pseudo-impulse: relative normal displacement over h is
      // lambda * kn * h; target beta * penetration of it.
      double lambda = settings.position_correction_beta * penetration / (kn * h);
      const double max_lambda = settings.max_position_correction_m / (kn * h);
      const double new_acc = std::clamp(c.acc_p + lambda, 0.0, max_lambda);
      lambda = new_acc - c.acc_p;
      c.acc_p = new_acc;
      if (lambda == 0.0) continue;
      // Split impulse: pseudo-velocity displacement only. Real
      // velocities are never touched by position correction.
      auto apply_position = [&](int index, SolverBody& body, const Vec3d& impulse,
                                const Vec3d& r) {
        const double inv_mass = body.eff_inv_mass();
        if (inv_mass <= 0.0) return;
        body.com += impulse * (inv_mass * h);
        const Vec3d d_omega =
            inv_inertia[static_cast<std::size_t>(index)].mul(r.cross(impulse));
        body.orientation = body.orientation.integrate_angular(d_omega, h);
        inv_inertia[static_cast<std::size_t>(index)] = effective_inv_inertia(body);
      };
      apply_position(c.a, a, c.normal * -lambda, ra);
      apply_position(c.b, b, c.normal * lambda, rb);
    }
  }
  return constraints.empty() ? 0u : settings.position_iterations;
}

void integrate_forces(std::vector<SolverBody>& bodies, double gravity_y, double h,
                      const SolverSettings& settings, SolverStepStats& stats) {
  const double lin_damp = 1.0 / (1.0 + settings.linear_damping * h);
  const double ang_damp = 1.0 / (1.0 + settings.angular_damping * h);
  for (SolverBody& body : bodies) {
    if (!body.awake_dynamic()) continue;
    body.lin_vel.y += gravity_y * h;
    body.lin_vel = body.lin_vel * lin_damp;
    body.ang_vel = body.ang_vel * ang_damp;
  }
  clamp_speeds(bodies, settings, stats);
}

void clamp_speeds(std::vector<SolverBody>& bodies, const SolverSettings& settings,
                  SolverStepStats& stats) {
  for (SolverBody& body : bodies) {
    if (!body.awake_dynamic()) continue;
    const double speed = body.lin_vel.length();
    if (speed > settings.max_linear_speed_mps && speed > 0.0) {
      body.lin_vel = body.lin_vel * (settings.max_linear_speed_mps / speed);
      ++stats.velocity_clamps;
    }
    const double ang = body.ang_vel.length();
    if (ang > settings.max_angular_speed_radps && ang > 0.0) {
      body.ang_vel = body.ang_vel * (settings.max_angular_speed_radps / ang);
      ++stats.velocity_clamps;
    }
  }
}

void integrate_positions(std::vector<SolverBody>& bodies, double h) {
  for (SolverBody& body : bodies) {
    if (!body.active) continue;
    if (body.is_dynamic() && body.sleeping) continue;
    if (body.type == BodyType::Static) continue;
    // WF-M5-006: attached characters move only through the
    // controller's swept displacement, never solver integration.
    if (body.character) continue;
    body.com += body.lin_vel * h;
    body.orientation = body.orientation.integrate_angular(body.ang_vel, h);
  }
}

std::size_t update_sleep(std::vector<SolverBody>& bodies,
                         const std::vector<std::vector<int>>& islands,
                         const SolverSettings& settings, double h,
                         SolverStepStats& stats) {
  if (!settings.enable_sleeping) return 0;
  std::size_t slept = 0;
  for (const std::vector<int>& island : islands) {
    bool all_sleepy = true;
    bool any_awake = false;
    for (int idx : island) {
      const SolverBody& body = bodies[static_cast<std::size_t>(idx)];
      if (!body.sleeping) any_awake = true;
      if (body.lin_vel.length() >= settings.sleep_linear_speed_mps ||
          body.ang_vel.length() >= settings.sleep_angular_speed_radps) {
        all_sleepy = false;
      }
    }
    if (!any_awake) continue;
    // Island timer: mirrored on every member for persistence.
    double timer = bodies[static_cast<std::size_t>(island.front())].sleep_timer;
    timer = all_sleepy ? timer + h : 0.0;
    for (int idx : island) bodies[static_cast<std::size_t>(idx)].sleep_timer = timer;
    if (all_sleepy && timer >= settings.sleep_delay_seconds) {
      for (int idx : island) {
        SolverBody& body = bodies[static_cast<std::size_t>(idx)];
        if (!body.sleeping) {
          body.sleeping = true;
          body.lin_vel = Vec3d{};
          body.ang_vel = Vec3d{};
          body.slept_this_step = true;
          ++stats.sleeps;
          ++slept;
        }
      }
    }
  }
  return slept;
}

}  // namespace detail
}  // namespace wf::physics
