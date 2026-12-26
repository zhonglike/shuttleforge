#pragma once

// Shuttleforge editor step 16 (sixty-sixth cut,
// 2026-12-26): cloth / rope panel, data layer.
// Particles carry position, mass and a pinned flag;
// distance constraints join two distinct particles
// with a rest length that must agree with the
// authored particle distance (within a factor of
// two), stiffness and damping; anchors tether one
// pinned particle inside a radius; panel settings
// carry cloth-vs-rope kind, gravity, solver
// iterations / substeps, damping, thickness,
// friction, self-collision and wind (unit
// direction, speed, gustiness, turbulence). Every
// field is range-checked and cross-field
// contradictions are refused by name (a constraint
// to itself or a duplicate pair, coincident
// constraint endpoints, an anchor on an unpinned
// particle or a second anchor on one particle, a
// constrained cloth with nothing pinned or
// anchored, a rope particle with degree over two,
// gustiness with zero wind speed, self-collision
// thinner than the authoring floor, a non-unit
// wind direction). Edits are transactional: a
// refused edit leaves the panel untouched, and
// removing a particle still used by a constraint
// or an anchor is refused by name. Serialisation
// is deterministic (fixed field order, exact float
// round-trip) and deserialise is strict and
// transactional.
//
// Caliber, in plain fields: simulated=false
// everywhere. Nothing here steps a cloth or rope
// simulation, applies wind, or writes files;
// simulate is refused by name. Header-only;
// real-window panel rendering and real cloth
// simulation NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::cloth66 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClothSimulationVerified = false;
inline constexpr std::size_t kMaxParticles = 4096;
inline constexpr std::size_t kMaxConstraints = 16384;
inline constexpr std::size_t kMaxAnchors = 1024;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxPositionM = 1000.0f;
inline constexpr float kMaxMassKg = 10.0f;
inline constexpr float kMaxRestLengthM = 100.0f;
inline constexpr float kMaxAnchorRadiusM = 10.0f;
inline constexpr float kMaxWindSpeedMps = 60.0f;
inline constexpr float kMinSelfCollisionThicknessM = 0.001f;
inline constexpr float kWindDirectionTolerance = 1e-3f;

enum class ClothKind { Cloth, Rope };

inline const char* cloth_kind_name(ClothKind kind) {
  switch (kind) {
    case ClothKind::Cloth: return "cloth";
    case ClothKind::Rope: return "rope";
  }
  return "unknown";
}

struct Wind {
  // Unit direction the wind blows towards.
  float direction_x = 1.0f;
  float direction_y = 0.0f;
  float direction_z = 0.0f;
  float speed_mps = 3.0f;
  // Gust and turbulence fractions in [0, 1].
  float gustiness = 0.2f;
  float turbulence = 0.1f;
  bool operator==(const Wind& o) const {
    return direction_x == o.direction_x &&
           direction_y == o.direction_y &&
           direction_z == o.direction_z &&
           speed_mps == o.speed_mps &&
           gustiness == o.gustiness &&
           turbulence == o.turbulence;
  }
};

struct ClothSettings {
  ClothKind kind = ClothKind::Cloth;
  float gravity_mps2 = -9.81f;
  int iterations = 10;
  int substeps = 2;
  // Velocity damping fraction in [0, 1).
  float damping = 0.05f;
  float thickness_m = 0.01f;
  float friction = 0.5f;
  bool self_collision = false;
  Wind wind;
  bool operator==(const ClothSettings& o) const {
    return kind == o.kind && gravity_mps2 == o.gravity_mps2 &&
           iterations == o.iterations &&
           substeps == o.substeps && damping == o.damping &&
           thickness_m == o.thickness_m &&
           friction == o.friction &&
           self_collision == o.self_collision && wind == o.wind;
  }
};

struct Particle {
  std::string id;
  float x_m = 0.0f;
  float y_m = 1.0f;
  float z_m = 0.0f;
  float mass_kg = 0.1f;
  bool pinned = false;
  bool operator==(const Particle& o) const {
    return id == o.id && x_m == o.x_m && y_m == o.y_m &&
           z_m == o.z_m && mass_kg == o.mass_kg &&
           pinned == o.pinned;
  }
};

struct Constraint {
  std::string id;
  std::string a_id;
  std::string b_id;
  float rest_length_m = 0.25f;
  // Stiffness in (0, 1], damping in [0, 1].
  float stiffness = 0.9f;
  float damping = 0.1f;
  bool operator==(const Constraint& o) const {
    return id == o.id && a_id == o.a_id && b_id == o.b_id &&
           rest_length_m == o.rest_length_m &&
           stiffness == o.stiffness && damping == o.damping;
  }
};

struct Anchor {
  std::string id;
  std::string particle_id;
  // Tether centre; the particle must start within
  // radius_m of it and must be pinned.
  float x_m = 0.0f;
  float y_m = 1.0f;
  float z_m = 0.0f;
  float radius_m = 0.05f;
  float strength = 1.0f;
  bool operator==(const Anchor& o) const {
    return id == o.id && particle_id == o.particle_id &&
           x_m == o.x_m && y_m == o.y_m && z_m == o.z_m &&
           radius_m == o.radius_m && strength == o.strength;
  }
};

struct ClothPanel {
  ClothSettings settings;
  std::vector<Particle> particles;
  std::vector<Constraint> constraints;
  std::vector<Anchor> anchors;
  // Plain caliber: authoring data only, never
  // simulated by this layer.
  bool simulated = false;
  const Particle* find_particle(const std::string& id) const {
    for (const Particle& entry : particles)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Constraint* find_constraint(
      const std::string& id) const {
    for (const Constraint& entry : constraints)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Anchor* find_anchor(const std::string& id) const {
    for (const Anchor& entry : anchors)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const ClothPanel& o) const {
    return settings == o.settings && particles == o.particles &&
           constraints == o.constraints &&
           anchors == o.anchors && simulated == o.simulated;
  }
};

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi,
                               bool exclusive_lo = false,
                               bool exclusive_hi = false) {
  const bool bad =
      !std::isfinite(value) ||
      (exclusive_lo ? value <= lo : value < lo) ||
      (exclusive_hi ? value >= hi : value > hi);
  if (!bad) return std::string();
  return std::string("ClothFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) + ".." +
         fmt(hi) +
         (exclusive_lo ? ":exclusive_low=true" : "") +
         (exclusive_hi ? ":exclusive_high=true" : "");
}
}  // namespace detail

inline float wind_direction_length(const Wind& wind) {
  return std::sqrt(wind.direction_x * wind.direction_x +
                   wind.direction_y * wind.direction_y +
                   wind.direction_z * wind.direction_z);
}

inline std::string validate_wind(const Wind& wind) {
  const std::string where = "wind";
  std::string err;
  if (!(err = detail::range_error(where, "direction_x",
                                  wind.direction_x, -1.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "direction_y",
                                  wind.direction_y, -1.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "direction_z",
                                  wind.direction_z, -1.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "speed_mps",
                                  wind.speed_mps, 0.0f,
                                  kMaxWindSpeedMps))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "gustiness",
                                  wind.gustiness, 0.0f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "turbulence",
                                  wind.turbulence, 0.0f, 1.0f))
           .empty())
    return err;
  const float length = wind_direction_length(wind);
  if (std::fabs(length - 1.0f) > kWindDirectionTolerance)
    return "ClothWindDirectionNotUnit:wind:direction_length=" +
           detail::fmt(length) + ":expected=1:tolerance=" +
           detail::fmt(kWindDirectionTolerance);
  if (wind.speed_mps == 0.0f && wind.gustiness > 0.0f)
    return "ClothWindGustWithoutSpeed:wind:speed_mps=0"
           ":gustiness=" +
           detail::fmt(wind.gustiness);
  return "";
}

inline std::string validate_settings(
    const ClothSettings& settings) {
  const std::string where = "settings";
  std::string err;
  if (!(err = detail::range_error(where, "gravity_mps2",
                                  settings.gravity_mps2, -30.0f,
                                  0.0f))
           .empty())
    return err;
  if (settings.iterations < 1 || settings.iterations > 64)
    return "ClothFieldOutOfRange:settings:iterations=" +
           std::to_string(settings.iterations) + ":range=1..64";
  if (settings.substeps < 1 || settings.substeps > 16)
    return "ClothFieldOutOfRange:settings:substeps=" +
           std::to_string(settings.substeps) + ":range=1..16";
  if (!(err = detail::range_error(where, "damping",
                                  settings.damping, 0.0f, 1.0f,
                                  false, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "thickness_m",
                                  settings.thickness_m, 0.0f,
                                  0.1f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "friction",
                                  settings.friction, 0.0f, 1.0f))
           .empty())
    return err;
  if (settings.self_collision &&
      settings.thickness_m < kMinSelfCollisionThicknessM)
    return "ClothSelfCollisionThicknessTooThin:settings"
           ":self_collision=true:thickness_m=" +
           detail::fmt(settings.thickness_m) + ":min_m=" +
           detail::fmt(kMinSelfCollisionThicknessM);
  return validate_wind(settings.wind);
}

inline std::string validate_particle(const Particle& particle) {
  if (!detail::valid_id(particle.id))
    return "ClothParticleIdInvalid:id=" + particle.id;
  const std::string where = "id=" + particle.id;
  std::string err;
  if (!(err = detail::range_error(where, "x_m", particle.x_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "y_m", particle.y_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "z_m", particle.z_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "mass_kg",
                                  particle.mass_kg, 0.0f,
                                  kMaxMassKg, true))
           .empty())
    return err;
  return "";
}

// Single-constraint fields only; endpoints are
// resolved in validate_panel.
inline std::string validate_constraint(
    const Constraint& constraint) {
  if (!detail::valid_id(constraint.id))
    return "ClothConstraintIdInvalid:id=" + constraint.id;
  const std::string where = "constraint_id=" + constraint.id;
  if (!detail::valid_id(constraint.a_id))
    return "ClothConstraintEndpointIdInvalid:" + where +
           ":a_id=" + constraint.a_id;
  if (!detail::valid_id(constraint.b_id))
    return "ClothConstraintEndpointIdInvalid:" + where +
           ":b_id=" + constraint.b_id;
  if (constraint.a_id == constraint.b_id)
    return "ClothConstraintSelf:" + where +
           ":particle_id=" + constraint.a_id;
  std::string err;
  if (!(err = detail::range_error(where, "rest_length_m",
                                  constraint.rest_length_m, 0.0f,
                                  kMaxRestLengthM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "stiffness",
                                  constraint.stiffness, 0.0f,
                                  1.0f, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "damping",
                                  constraint.damping, 0.0f,
                                  1.0f))
           .empty())
    return err;
  return "";
}

// Single-anchor fields only; the particle is
// resolved in validate_panel.
inline std::string validate_anchor(const Anchor& anchor) {
  if (!detail::valid_id(anchor.id))
    return "ClothAnchorIdInvalid:id=" + anchor.id;
  const std::string where = "anchor_id=" + anchor.id;
  if (!detail::valid_id(anchor.particle_id))
    return "ClothAnchorParticleIdInvalid:" + where +
           ":particle_id=" + anchor.particle_id;
  std::string err;
  if (!(err = detail::range_error(where, "x_m", anchor.x_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "y_m", anchor.y_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "z_m", anchor.z_m,
                                  -kMaxPositionM, kMaxPositionM))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "radius_m",
                                  anchor.radius_m, 0.0f,
                                  kMaxAnchorRadiusM, true))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "strength",
                                  anchor.strength, 0.0f, 1.0f,
                                  true))
           .empty())
    return err;
  return "";
}

inline float particle_distance_m(const Particle& a,
                                 const Particle& b) {
  const float dx = a.x_m - b.x_m;
  const float dy = a.y_m - b.y_m;
  const float dz = a.z_m - b.z_m;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

inline std::size_t particle_degree(const ClothPanel& panel,
                                   const std::string& id) {
  std::size_t degree = 0;
  for (const Constraint& constraint : panel.constraints)
    if (constraint.a_id == id || constraint.b_id == id)
      ++degree;
  return degree;
}

// Whole-panel validation: settings, every particle,
// constraint and anchor, duplicate ids and pairs,
// dangling endpoints, rest-length agreement, the
// anchored-cloth rule and the rope degree rule.
inline std::string validate_panel(const ClothPanel& panel) {
  if (panel.simulated)
    return "ClothSimulatedInDataLayer:simulated=true"
           ":expected=false";
  if (panel.particles.size() > kMaxParticles)
    return "ClothParticleCountInvalid:count=" +
           std::to_string(panel.particles.size()) + ":max=" +
           std::to_string(kMaxParticles);
  if (panel.constraints.size() > kMaxConstraints)
    return "ClothConstraintCountInvalid:count=" +
           std::to_string(panel.constraints.size()) + ":max=" +
           std::to_string(kMaxConstraints);
  if (panel.anchors.size() > kMaxAnchors)
    return "ClothAnchorCountInvalid:count=" +
           std::to_string(panel.anchors.size()) + ":max=" +
           std::to_string(kMaxAnchors);
  const std::string settings_err =
      validate_settings(panel.settings);
  if (!settings_err.empty()) return settings_err;
  for (std::size_t i = 0; i < panel.particles.size(); ++i) {
    const std::string err =
        validate_particle(panel.particles[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.particles.size(); ++j)
      if (panel.particles[j].id == panel.particles[i].id)
        return "ClothParticleIdDuplicate:id=" +
               panel.particles[i].id;
  }
  for (std::size_t i = 0; i < panel.constraints.size(); ++i) {
    const Constraint& constraint = panel.constraints[i];
    const std::string err = validate_constraint(constraint);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.constraints.size();
         ++j) {
      const Constraint& other = panel.constraints[j];
      if (other.id == constraint.id)
        return "ClothConstraintIdDuplicate:id=" + constraint.id;
      const bool same_pair =
          (other.a_id == constraint.a_id &&
           other.b_id == constraint.b_id) ||
          (other.a_id == constraint.b_id &&
           other.b_id == constraint.a_id);
      if (same_pair)
        return "ClothConstraintDuplicatePair:constraint_id=" +
               constraint.id + ":other_constraint_id=" + other.id +
               ":a_id=" + constraint.a_id +
               ":b_id=" + constraint.b_id;
    }
    const std::string where = "constraint_id=" + constraint.id;
    const Particle* a = panel.find_particle(constraint.a_id);
    if (a == nullptr)
      return "ClothConstraintEndpointUnknown:" + where +
             ":a_id=" + constraint.a_id;
    const Particle* b = panel.find_particle(constraint.b_id);
    if (b == nullptr)
      return "ClothConstraintEndpointUnknown:" + where +
             ":b_id=" + constraint.b_id;
    const float distance = particle_distance_m(*a, *b);
    if (!(distance > 0.0f))
      return "ClothConstraintEndpointsCoincident:" + where +
             ":a_id=" + constraint.a_id +
             ":b_id=" + constraint.b_id + ":distance_m=0";
    if (constraint.rest_length_m < distance * 0.5f ||
        constraint.rest_length_m > distance * 2.0f)
      return "ClothConstraintRestLengthMismatch:" + where +
             ":rest_length_m=" +
             detail::fmt(constraint.rest_length_m) +
             ":authored_distance_m=" + detail::fmt(distance) +
             ":allowed_ratio=0.5..2";
  }
  for (std::size_t i = 0; i < panel.anchors.size(); ++i) {
    const Anchor& anchor = panel.anchors[i];
    const std::string err = validate_anchor(anchor);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.anchors.size(); ++j) {
      if (panel.anchors[j].id == anchor.id)
        return "ClothAnchorIdDuplicate:id=" + anchor.id;
      if (panel.anchors[j].particle_id == anchor.particle_id)
        return "ClothAnchorDuplicateParticle:anchor_id=" +
               anchor.id + ":other_anchor_id=" +
               panel.anchors[j].id +
               ":particle_id=" + anchor.particle_id;
    }
    const std::string where = "anchor_id=" + anchor.id;
    const Particle* particle =
        panel.find_particle(anchor.particle_id);
    if (particle == nullptr)
      return "ClothAnchorParticleUnknown:" + where +
             ":particle_id=" + anchor.particle_id;
    if (!particle->pinned)
      return "ClothAnchorParticleNotPinned:" + where +
             ":particle_id=" + anchor.particle_id +
             ":pinned=false:expected=true";
    const float dx = particle->x_m - anchor.x_m;
    const float dy = particle->y_m - anchor.y_m;
    const float dz = particle->z_m - anchor.z_m;
    const float distance =
        std::sqrt(dx * dx + dy * dy + dz * dz);
    if (distance > anchor.radius_m)
      return "ClothAnchorParticleOutsideRadius:" + where +
             ":particle_id=" + anchor.particle_id +
             ":distance_m=" + detail::fmt(distance) +
             ":radius_m=" + detail::fmt(anchor.radius_m);
  }
  if (!panel.constraints.empty()) {
    std::size_t pinned = 0;
    for (const Particle& particle : panel.particles)
      if (particle.pinned) ++pinned;
    if (pinned == 0 && panel.anchors.empty())
      return "ClothUnanchored:kind=" +
             std::string(cloth_kind_name(panel.settings.kind)) +
             ":constraints=" +
             std::to_string(panel.constraints.size()) +
             ":pinned=0:anchors=0"
             ":expected=at_least_one_pinned_or_anchor";
  }
  if (panel.settings.kind == ClothKind::Rope)
    for (const Particle& particle : panel.particles) {
      const std::size_t degree =
          particle_degree(panel, particle.id);
      if (degree > 2)
        return "ClothRopeBranching:id=" + particle.id +
               ":degree=" + std::to_string(degree) + ":max=2";
    }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_settings(ClothPanel* panel,
                                const ClothSettings& settings) {
  ClothPanel next = *panel;
  next.settings = settings;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_particle(ClothPanel* panel,
                                const Particle& particle) {
  ClothPanel next = *panel;
  next.particles.push_back(particle);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_particle(ClothPanel* panel,
                                   const Particle& particle) {
  ClothPanel next = *panel;
  bool found = false;
  for (Particle& entry : next.particles)
    if (entry.id == particle.id) {
      entry = particle;
      found = true;
    }
  if (!found) return "ClothParticleUnknown:id=" + particle.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_particle(ClothPanel* panel,
                                   const std::string& id) {
  if (panel->find_particle(id) == nullptr)
    return "ClothParticleUnknown:id=" + id;
  for (const Constraint& constraint : panel->constraints)
    if (constraint.a_id == id || constraint.b_id == id)
      return "ClothParticleInUseByConstraint:id=" + id +
             ":constraint_id=" + constraint.id;
  for (const Anchor& anchor : panel->anchors)
    if (anchor.particle_id == id)
      return "ClothParticleInUseByAnchor:id=" + id +
             ":anchor_id=" + anchor.id;
  ClothPanel next = *panel;
  std::vector<Particle> kept;
  for (const Particle& entry : next.particles)
    if (entry.id != id) kept.push_back(entry);
  next.particles = kept;
  *panel = next;
  return "";
}
inline std::string add_constraint(ClothPanel* panel,
                                  const Constraint& constraint) {
  ClothPanel next = *panel;
  next.constraints.push_back(constraint);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_constraint(
    ClothPanel* panel, const Constraint& constraint) {
  ClothPanel next = *panel;
  bool found = false;
  for (Constraint& entry : next.constraints)
    if (entry.id == constraint.id) {
      entry = constraint;
      found = true;
    }
  if (!found)
    return "ClothConstraintUnknown:id=" + constraint.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_constraint(ClothPanel* panel,
                                     const std::string& id) {
  if (panel->find_constraint(id) == nullptr)
    return "ClothConstraintUnknown:id=" + id;
  ClothPanel next = *panel;
  std::vector<Constraint> kept;
  for (const Constraint& entry : next.constraints)
    if (entry.id != id) kept.push_back(entry);
  next.constraints = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_anchor(ClothPanel* panel,
                              const Anchor& anchor) {
  ClothPanel next = *panel;
  next.anchors.push_back(anchor);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_anchor(ClothPanel* panel,
                                 const Anchor& anchor) {
  ClothPanel next = *panel;
  bool found = false;
  for (Anchor& entry : next.anchors)
    if (entry.id == anchor.id) {
      entry = anchor;
      found = true;
    }
  if (!found) return "ClothAnchorUnknown:id=" + anchor.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_anchor(ClothPanel* panel,
                                 const std::string& id) {
  if (panel->find_anchor(id) == nullptr)
    return "ClothAnchorUnknown:id=" + id;
  ClothPanel next = *panel;
  std::vector<Anchor> kept;
  for (const Anchor& entry : next.anchors)
    if (entry.id != id) kept.push_back(entry);
  next.anchors = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct ClothReport {
  std::string error;
  std::size_t particle_count = 0;
  std::size_t pinned_count = 0;
  std::size_t constraint_count = 0;
  std::size_t anchor_count = 0;
  double total_mass_kg = 0.0;
  double total_rest_length_m = 0.0;
  float average_stiffness = 0.0f;
  float wind_speed_mps = 0.0f;
  // Report only: no cloth is simulated.
  bool simulated = false;
  bool ok() const { return error.empty(); }
};

inline ClothReport report_cloth(const ClothPanel& panel) {
  ClothReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.particle_count = panel.particles.size();
  report.constraint_count = panel.constraints.size();
  report.anchor_count = panel.anchors.size();
  report.wind_speed_mps = panel.settings.wind.speed_mps;
  for (const Particle& particle : panel.particles) {
    if (particle.pinned) ++report.pinned_count;
    report.total_mass_kg +=
        static_cast<double>(particle.mass_kg);
  }
  double stiffness_sum = 0.0;
  for (const Constraint& constraint : panel.constraints) {
    report.total_rest_length_m +=
        static_cast<double>(constraint.rest_length_m);
    stiffness_sum += static_cast<double>(constraint.stiffness);
  }
  if (!panel.constraints.empty())
    report.average_stiffness = static_cast<float>(
        stiffness_sum /
        static_cast<double>(panel.constraints.size()));
  return report;
}

// Simulating cloth / rope is outside the data layer
// and is refused by name.
inline std::string simulate(const ClothPanel& panel) {
  return "ClothSimulateRefused:simulated=" +
         std::string(panel.simulated ? "true" : "false") +
         ":kind=" + cloth_kind_name(panel.settings.kind) +
         ":particles=" + std::to_string(panel.particles.size()) +
         ":constraints=" +
         std::to_string(panel.constraints.size()) +
         ":real_cloth_simulation=NOT_VERIFIED";
}

inline std::string describe_panel(const ClothPanel& panel) {
  std::size_t pinned = 0;
  for (const Particle& particle : panel.particles)
    if (particle.pinned) ++pinned;
  return "ClothPanel kind=" +
         std::string(cloth_kind_name(panel.settings.kind)) +
         " particles=" + std::to_string(panel.particles.size()) +
         " pinned=" + std::to_string(pinned) +
         " constraints=" +
         std::to_string(panel.constraints.size()) +
         " anchors=" + std::to_string(panel.anchors.size()) +
         " wind_speed_mps=" +
         detail::fmt(panel.settings.wind.speed_mps) +
         " simulated=false"
         " real_window=NOT_VERIFIED"
         " real_cloth_simulation=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() ||
      *end != '\0' || !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool cloth_kind_from(const std::string& name,
                            ClothKind* kind) {
  if (name == "cloth") *kind = ClothKind::Cloth;
  else if (name == "rope") *kind = ClothKind::Rope;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool simulated = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const ClothPanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  const ClothSettings& s = panel.settings;
  std::string& out = result.text;
  out += "cloth66-panel v1\n";
  out += "simulated=false\n";
  out += std::string("settings kind=") + cloth_kind_name(s.kind) +
         " gravity_mps2=" + detail::fmt_f32(s.gravity_mps2) +
         " iterations=" + std::to_string(s.iterations) +
         " substeps=" + std::to_string(s.substeps) +
         " damping=" + detail::fmt_f32(s.damping) +
         " thickness_m=" + detail::fmt_f32(s.thickness_m) +
         " friction=" + detail::fmt_f32(s.friction) +
         " self_collision=" + (s.self_collision ? "1" : "0") +
         "\n";
  out += "wind direction_x=" +
         detail::fmt_f32(s.wind.direction_x) +
         " direction_y=" + detail::fmt_f32(s.wind.direction_y) +
         " direction_z=" + detail::fmt_f32(s.wind.direction_z) +
         " speed_mps=" + detail::fmt_f32(s.wind.speed_mps) +
         " gustiness=" + detail::fmt_f32(s.wind.gustiness) +
         " turbulence=" + detail::fmt_f32(s.wind.turbulence) +
         "\n";
  out += "particles=" + std::to_string(panel.particles.size()) +
         "\n";
  for (const Particle& particle : panel.particles)
    out += "particle id=" + detail::escape(particle.id) +
           " x_m=" + detail::fmt_f32(particle.x_m) +
           " y_m=" + detail::fmt_f32(particle.y_m) +
           " z_m=" + detail::fmt_f32(particle.z_m) +
           " mass_kg=" + detail::fmt_f32(particle.mass_kg) +
           " pinned=" + (particle.pinned ? "1" : "0") + "\n";
  out += "constraints=" +
         std::to_string(panel.constraints.size()) + "\n";
  for (const Constraint& constraint : panel.constraints)
    out += "constraint id=" + detail::escape(constraint.id) +
           " a=" + detail::escape(constraint.a_id) +
           " b=" + detail::escape(constraint.b_id) +
           " rest_length_m=" +
           detail::fmt_f32(constraint.rest_length_m) +
           " stiffness=" + detail::fmt_f32(constraint.stiffness) +
           " damping=" + detail::fmt_f32(constraint.damping) +
           "\n";
  out += "anchors=" + std::to_string(panel.anchors.size()) + "\n";
  for (const Anchor& anchor : panel.anchors)
    out += "anchor id=" + detail::escape(anchor.id) +
           " particle=" + detail::escape(anchor.particle_id) +
           " x_m=" + detail::fmt_f32(anchor.x_m) +
           " y_m=" + detail::fmt_f32(anchor.y_m) +
           " z_m=" + detail::fmt_f32(anchor.z_m) +
           " radius_m=" + detail::fmt_f32(anchor.radius_m) +
           " strength=" + detail::fmt_f32(anchor.strength) + "\n";
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     ClothPanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("ClothDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  const auto count_line =
      [&lines, &cursor](const char* key, std::size_t cap,
                        std::uint64_t* count) {
        const std::string prefix = std::string(key) + "=";
        if (cursor >= lines.size() ||
            lines[cursor].compare(0, prefix.size(), prefix) !=
                0 ||
            !detail::parse_u64(
                lines[cursor].substr(prefix.size()), count) ||
            *count > cap)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "cloth66-panel v1")
    return "ClothDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "simulated=false")
    return "ClothDeserializeInvalid:line=2:reason="
           "simulated_not_false";
  cursor = 2;
  ClothPanel next;
  std::vector<std::string> fields;
  std::string value;
  std::uint64_t count = 0;
  {
    std::int64_t iterations = 0, substeps = 0;
    std::string self_collision;
    ClothSettings& s = next.settings;
    if (!next_fields("settings", 8, &fields) ||
        !detail::field_value(fields, 1, "kind", &value) ||
        !detail::cloth_kind_from(value, &s.kind) ||
        !detail::field_value(fields, 2, "gravity_mps2",
                             &value) ||
        !detail::parse_f32(value, &s.gravity_mps2) ||
        !detail::field_value(fields, 3, "iterations", &value) ||
        !detail::parse_i64(value, &iterations) ||
        iterations < -2147483648ll ||
        iterations > 2147483647ll ||
        !detail::field_value(fields, 4, "substeps", &value) ||
        !detail::parse_i64(value, &substeps) ||
        substeps < -2147483648ll || substeps > 2147483647ll ||
        !detail::field_value(fields, 5, "damping", &value) ||
        !detail::parse_f32(value, &s.damping) ||
        !detail::field_value(fields, 6, "thickness_m", &value) ||
        !detail::parse_f32(value, &s.thickness_m) ||
        !detail::field_value(fields, 7, "friction", &value) ||
        !detail::parse_f32(value, &s.friction) ||
        !detail::field_value(fields, 8, "self_collision",
                             &self_collision) ||
        (self_collision != "0" && self_collision != "1"))
      return fail("settings_line");
    s.iterations = static_cast<int>(iterations);
    s.substeps = static_cast<int>(substeps);
    s.self_collision = self_collision == "1";
  }
  {
    Wind& wind = next.settings.wind;
    if (!next_fields("wind", 6, &fields) ||
        !detail::field_value(fields, 1, "direction_x", &value) ||
        !detail::parse_f32(value, &wind.direction_x) ||
        !detail::field_value(fields, 2, "direction_y", &value) ||
        !detail::parse_f32(value, &wind.direction_y) ||
        !detail::field_value(fields, 3, "direction_z", &value) ||
        !detail::parse_f32(value, &wind.direction_z) ||
        !detail::field_value(fields, 4, "speed_mps", &value) ||
        !detail::parse_f32(value, &wind.speed_mps) ||
        !detail::field_value(fields, 5, "gustiness", &value) ||
        !detail::parse_f32(value, &wind.gustiness) ||
        !detail::field_value(fields, 6, "turbulence", &value) ||
        !detail::parse_f32(value, &wind.turbulence))
      return fail("wind_line");
  }
  if (!count_line("particles", kMaxParticles, &count))
    return fail("particles_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Particle particle;
    std::string pinned;
    if (!next_fields("particle", 6, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &particle.id) ||
        !detail::field_value(fields, 2, "x_m", &value) ||
        !detail::parse_f32(value, &particle.x_m) ||
        !detail::field_value(fields, 3, "y_m", &value) ||
        !detail::parse_f32(value, &particle.y_m) ||
        !detail::field_value(fields, 4, "z_m", &value) ||
        !detail::parse_f32(value, &particle.z_m) ||
        !detail::field_value(fields, 5, "mass_kg", &value) ||
        !detail::parse_f32(value, &particle.mass_kg) ||
        !detail::field_value(fields, 6, "pinned", &pinned) ||
        (pinned != "0" && pinned != "1"))
      return fail("particle_line");
    particle.pinned = pinned == "1";
    next.particles.push_back(particle);
  }
  if (!count_line("constraints", kMaxConstraints, &count))
    return fail("constraints_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Constraint constraint;
    if (!next_fields("constraint", 6, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &constraint.id) ||
        !detail::field_value(fields, 2, "a", &value) ||
        !detail::unescape(value, &constraint.a_id) ||
        !detail::field_value(fields, 3, "b", &value) ||
        !detail::unescape(value, &constraint.b_id) ||
        !detail::field_value(fields, 4, "rest_length_m",
                             &value) ||
        !detail::parse_f32(value, &constraint.rest_length_m) ||
        !detail::field_value(fields, 5, "stiffness", &value) ||
        !detail::parse_f32(value, &constraint.stiffness) ||
        !detail::field_value(fields, 6, "damping", &value) ||
        !detail::parse_f32(value, &constraint.damping))
      return fail("constraint_line");
    next.constraints.push_back(constraint);
  }
  if (!count_line("anchors", kMaxAnchors, &count))
    return fail("anchors_count");
  for (std::uint64_t i = 0; i < count; ++i) {
    Anchor anchor;
    if (!next_fields("anchor", 7, &fields) ||
        !detail::field_value(fields, 1, "id", &value) ||
        !detail::unescape(value, &anchor.id) ||
        !detail::field_value(fields, 2, "particle", &value) ||
        !detail::unescape(value, &anchor.particle_id) ||
        !detail::field_value(fields, 3, "x_m", &value) ||
        !detail::parse_f32(value, &anchor.x_m) ||
        !detail::field_value(fields, 4, "y_m", &value) ||
        !detail::parse_f32(value, &anchor.y_m) ||
        !detail::field_value(fields, 5, "z_m", &value) ||
        !detail::parse_f32(value, &anchor.z_m) ||
        !detail::field_value(fields, 6, "radius_m", &value) ||
        !detail::parse_f32(value, &anchor.radius_m) ||
        !detail::field_value(fields, 7, "strength", &value) ||
        !detail::parse_f32(value, &anchor.strength))
      return fail("anchor_line");
    next.anchors.push_back(anchor);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::cloth66
