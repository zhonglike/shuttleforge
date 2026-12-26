#pragma once

// Shuttleforge editor step 10 (sixtieth cut,
// 2026-12-26): physics panel, data layer. Colliders
// (box/sphere/capsule/mesh dimensions, trigger flag,
// collision layer index + mask bits, friction and
// restitution) and rigid bodies (mass or kinematic,
// damping, gravity scale, CCD mode, sleep thresholds,
// frozen-axis constraint mask) are validated field by
// field; every illegal value is refused by name with
// the entry id and the offending field, never clamped
// silently. Panel mutations are transactional: a
// refused add/update/remove leaves the document
// untouched. Header-only; real-window panel rendering
// and physics simulation NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::physics60 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kPhysicsSimulationVerified = false;
inline constexpr std::size_t kMaxColliders = 4096;
inline constexpr std::size_t kMaxBodies = 4096;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr double kMaxDimension = 10000.0;  // metres
inline constexpr std::uint32_t kMaxLayers = 32;
inline constexpr double kMaxFriction = 2.0;
inline constexpr double kMaxRestitution = 1.0;
inline constexpr double kMaxMass = 1000000.0;  // kilograms
inline constexpr double kMaxDamping = 10.0;
inline constexpr double kMinGravityScale = -4.0;
inline constexpr double kMaxGravityScale = 4.0;
inline constexpr double kMaxSleepThreshold = 100.0;
// Frozen-axis constraint bits: position XYZ then
// rotation XYZ. Bits above this mask are refused.
inline constexpr std::uint32_t kConstraintFreezePosX = 1u << 0;
inline constexpr std::uint32_t kConstraintFreezePosY = 1u << 1;
inline constexpr std::uint32_t kConstraintFreezePosZ = 1u << 2;
inline constexpr std::uint32_t kConstraintFreezeRotX = 1u << 3;
inline constexpr std::uint32_t kConstraintFreezeRotY = 1u << 4;
inline constexpr std::uint32_t kConstraintFreezeRotZ = 1u << 5;
inline constexpr std::uint32_t kConstraintMaskAll = 0x3fu;

enum class ColliderKind { Box, Sphere, Capsule, Mesh };

inline const char* collider_kind_name(ColliderKind kind) {
  switch (kind) {
    case ColliderKind::Box: return "box";
    case ColliderKind::Sphere: return "sphere";
    case ColliderKind::Capsule: return "capsule";
    case ColliderKind::Mesh: return "mesh";
  }
  return "?";
}

struct Collider {
  std::string id;
  ColliderKind kind = ColliderKind::Box;
  // Box only: half extents in metres, each > 0.
  double half_extents[3] = {0.5, 0.5, 0.5};
  // Sphere + capsule: radius in metres, > 0.
  double radius = 0.5;
  // Capsule only: total height incl. caps, >= 2*radius.
  double height = 2.0;
  // Mesh only: collision mesh asset id.
  std::string mesh_asset_id;
  bool is_trigger = false;
  // Collision layer index 0..31; mask selects which
  // layers this collider interacts with (non-zero).
  std::uint32_t layer = 0;
  std::uint32_t collision_mask = 0xffffffffu;
  double static_friction = 0.5;
  double dynamic_friction = 0.5;
  double restitution = 0.0;  // bounciness, 0..1
  bool operator==(const Collider& o) const {
    return id == o.id && kind == o.kind &&
           half_extents[0] == o.half_extents[0] &&
           half_extents[1] == o.half_extents[1] &&
           half_extents[2] == o.half_extents[2] &&
           radius == o.radius && height == o.height &&
           mesh_asset_id == o.mesh_asset_id &&
           is_trigger == o.is_trigger && layer == o.layer &&
           collision_mask == o.collision_mask &&
           static_friction == o.static_friction &&
           dynamic_friction == o.dynamic_friction &&
           restitution == o.restitution;
  }
};

enum class CcdMode { None, Discrete, Speculative, Continuous };

inline const char* ccd_mode_name(CcdMode mode) {
  switch (mode) {
    case CcdMode::None: return "none";
    case CcdMode::Discrete: return "discrete";
    case CcdMode::Speculative: return "speculative";
    case CcdMode::Continuous: return "continuous";
  }
  return "?";
}

struct RigidBody {
  std::string id;
  // The collider this body drives; must exist in the
  // panel and be driven by at most one body.
  std::string collider_id;
  // Dynamic bodies need mass > 0. Kinematic bodies are
  // moved by animation/code, so mass may be zero (but
  // never negative or non-finite).
  double mass = 1.0;
  bool kinematic = false;
  double linear_damping = 0.0;
  double angular_damping = 0.05;
  double gravity_scale = 1.0;
  CcdMode ccd = CcdMode::Discrete;
  // Linear / angular speed below which the body may
  // sleep; zero disables sleeping on that channel.
  double sleep_threshold = 0.01;
  double angular_sleep_threshold = 0.01;
  std::uint32_t constraint_mask = 0;
  bool operator==(const RigidBody& o) const {
    return id == o.id && collider_id == o.collider_id &&
           mass == o.mass && kinematic == o.kinematic &&
           linear_damping == o.linear_damping &&
           angular_damping == o.angular_damping &&
           gravity_scale == o.gravity_scale && ccd == o.ccd &&
           sleep_threshold == o.sleep_threshold &&
           angular_sleep_threshold ==
               o.angular_sleep_threshold &&
           constraint_mask == o.constraint_mask;
  }
};

struct PhysicsPanel {
  std::vector<Collider> colliders;
  std::vector<RigidBody> bodies;
  const Collider* find_collider(const std::string& id) const {
    for (const Collider& collider : colliders)
      if (collider.id == id) return &collider;
    return nullptr;
  }
  const RigidBody* find_body(const std::string& id) const {
    for (const RigidBody& body : bodies)
      if (body.id == id) return &body;
    return nullptr;
  }
  bool operator==(const PhysicsPanel& o) const {
    return colliders == o.colliders && bodies == o.bodies;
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
inline std::string num(double v) {
  char buf[40];
  std::snprintf(buf, sizeof(buf), "%.6g", v);
  return buf;
}
inline std::string check_dimension(double value,
                                   const std::string& where,
                                   const char* field) {
  if (!std::isfinite(value))
    return "PhysicsDimensionNotFinite:" + where +
           ":field=" + field;
  if (value <= 0.0 || value > kMaxDimension)
    return "PhysicsDimensionOutOfRange:" + where +
           ":field=" + field + ":value=" + num(value) +
           ":range=(0.." + num(kMaxDimension) + "]";
  return "";
}
inline std::string check_range(double value, double lo,
                               double hi,
                               const std::string& where,
                               const char* error,
                               const char* field) {
  if (!std::isfinite(value))
    return std::string(error) + "NotFinite:" + where +
           ":field=" + field;
  if (value < lo || value > hi)
    return std::string(error) + "OutOfRange:" + where +
           ":field=" + field + ":value=" + num(value) +
           ":range=" + num(lo) + ".." + num(hi);
  return "";
}
}  // namespace detail

// Validate one collider. Only the dimension fields its
// kind uses are checked (a box's radius is inert panel
// state); layer/mask/material fields always are.
inline std::string validate_collider(const Collider& collider) {
  if (!detail::valid_id(collider.id))
    return "PhysicsColliderIdInvalid:id=" + collider.id;
  const std::string where = "id=" + collider.id;
  switch (collider.kind) {
    case ColliderKind::Box: {
      const char* axes[3] = {"half_extents.x", "half_extents.y",
                             "half_extents.z"};
      for (int i = 0; i < 3; ++i) {
        const std::string err = detail::check_dimension(
            collider.half_extents[i], where, axes[i]);
        if (!err.empty()) return err;
      }
      break;
    }
    case ColliderKind::Sphere: {
      const std::string err = detail::check_dimension(
          collider.radius, where, "radius");
      if (!err.empty()) return err;
      break;
    }
    case ColliderKind::Capsule: {
      std::string err = detail::check_dimension(
          collider.radius, where, "radius");
      if (!err.empty()) return err;
      err = detail::check_dimension(collider.height, where,
                                    "height");
      if (!err.empty()) return err;
      if (collider.height < 2.0 * collider.radius)
        return "PhysicsCapsuleHeightTooSmall:" + where +
               ":height=" + detail::num(collider.height) +
               ":diameter=" +
               detail::num(2.0 * collider.radius);
      break;
    }
    case ColliderKind::Mesh:
      if (!detail::valid_id(collider.mesh_asset_id))
        return "PhysicsMeshAssetInvalid:" + where +
               ":mesh_asset_id=" + collider.mesh_asset_id;
      break;
  }
  if (collider.layer >= kMaxLayers)
    return "PhysicsLayerOutOfRange:" + where + ":layer=" +
           std::to_string(collider.layer) + ":range=0.." +
           std::to_string(kMaxLayers - 1);
  if (collider.collision_mask == 0)
    return "PhysicsCollisionMaskEmpty:" + where;
  std::string err = detail::check_range(
      collider.static_friction, 0.0, kMaxFriction, where,
      "PhysicsFriction", "static_friction");
  if (!err.empty()) return err;
  err = detail::check_range(collider.dynamic_friction, 0.0,
                            kMaxFriction, where,
                            "PhysicsFriction",
                            "dynamic_friction");
  if (!err.empty()) return err;
  err = detail::check_range(collider.restitution, 0.0,
                            kMaxRestitution, where,
                            "PhysicsRestitution", "restitution");
  if (!err.empty()) return err;
  return "";
}

// Validate one rigid body in isolation (collider
// reference integrity is a panel-level check).
inline std::string validate_body(const RigidBody& body) {
  if (!detail::valid_id(body.id))
    return "PhysicsBodyIdInvalid:id=" + body.id;
  const std::string where = "id=" + body.id;
  if (!detail::valid_id(body.collider_id))
    return "PhysicsBodyColliderInvalid:" + where +
           ":collider_id=" + body.collider_id;
  if (!std::isfinite(body.mass))
    return "PhysicsMassNotFinite:" + where;
  if (body.mass < 0.0 || body.mass > kMaxMass ||
      (!body.kinematic && body.mass <= 0.0))
    return "PhysicsMassOutOfRange:" + where + ":mass=" +
           detail::num(body.mass) +
           (body.kinematic
                ? ":range=0.." + detail::num(kMaxMass)
                : ":range=(0.." + detail::num(kMaxMass) + "]");
  std::string err = detail::check_range(
      body.linear_damping, 0.0, kMaxDamping, where,
      "PhysicsDamping", "linear_damping");
  if (!err.empty()) return err;
  err = detail::check_range(body.angular_damping, 0.0,
                            kMaxDamping, where,
                            "PhysicsDamping",
                            "angular_damping");
  if (!err.empty()) return err;
  err = detail::check_range(body.gravity_scale,
                            kMinGravityScale,
                            kMaxGravityScale, where,
                            "PhysicsGravityScale",
                            "gravity_scale");
  if (!err.empty()) return err;
  err = detail::check_range(body.sleep_threshold, 0.0,
                            kMaxSleepThreshold, where,
                            "PhysicsSleepThreshold",
                            "sleep_threshold");
  if (!err.empty()) return err;
  err = detail::check_range(body.angular_sleep_threshold, 0.0,
                            kMaxSleepThreshold, where,
                            "PhysicsSleepThreshold",
                            "angular_sleep_threshold");
  if (!err.empty()) return err;
  if ((body.constraint_mask & ~kConstraintMaskAll) != 0)
    return "PhysicsConstraintMaskInvalid:" + where +
           ":constraint_mask=" +
           std::to_string(body.constraint_mask);
  return "";
}

// Whole-panel validation: every entry, duplicate ids,
// caps, body->collider references (existing, and each
// collider driven by at most one body).
inline std::string validate_panel(const PhysicsPanel& panel) {
  if (panel.colliders.size() > kMaxColliders)
    return "PhysicsColliderCountInvalid:count=" +
           std::to_string(panel.colliders.size()) + ":max=" +
           std::to_string(kMaxColliders);
  if (panel.bodies.size() > kMaxBodies)
    return "PhysicsBodyCountInvalid:count=" +
           std::to_string(panel.bodies.size()) + ":max=" +
           std::to_string(kMaxBodies);
  for (std::size_t i = 0; i < panel.colliders.size(); ++i) {
    const std::string err =
        validate_collider(panel.colliders[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.colliders.size();
         ++j)
      if (panel.colliders[j].id == panel.colliders[i].id)
        return "PhysicsColliderIdDuplicate:id=" +
               panel.colliders[i].id;
  }
  for (std::size_t i = 0; i < panel.bodies.size(); ++i) {
    const RigidBody& body = panel.bodies[i];
    const std::string err = validate_body(body);
    if (!err.empty()) return err;
    if (panel.find_collider(body.collider_id) == nullptr)
      return "PhysicsBodyColliderDangling:id=" + body.id +
             ":collider_id=" + body.collider_id;
    for (std::size_t j = i + 1; j < panel.bodies.size(); ++j) {
      if (panel.bodies[j].id == body.id)
        return "PhysicsBodyIdDuplicate:id=" + body.id;
      if (panel.bodies[j].collider_id == body.collider_id)
        return "PhysicsColliderDrivenTwice:collider_id=" +
               body.collider_id + ":bodies=" + body.id + "," +
               panel.bodies[j].id;
    }
  }
  return "";
}

// Transactional mutations: validate the would-be panel
// first; on refusal the document is left untouched.
inline std::string add_collider(PhysicsPanel* panel,
                                const Collider& collider) {
  PhysicsPanel next = *panel;
  next.colliders.push_back(collider);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_body(PhysicsPanel* panel,
                            const RigidBody& body) {
  PhysicsPanel next = *panel;
  next.bodies.push_back(body);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_collider(PhysicsPanel* panel,
                                   const Collider& collider) {
  PhysicsPanel next = *panel;
  bool found = false;
  for (Collider& entry : next.colliders)
    if (entry.id == collider.id) {
      entry = collider;
      found = true;
    }
  if (!found)
    return "PhysicsColliderUnknown:id=" + collider.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_body(PhysicsPanel* panel,
                               const RigidBody& body) {
  PhysicsPanel next = *panel;
  bool found = false;
  for (RigidBody& entry : next.bodies)
    if (entry.id == body.id) {
      entry = body;
      found = true;
    }
  if (!found) return "PhysicsBodyUnknown:id=" + body.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
// Removing a collider a body still drives is refused by
// name; remove the body first.
inline std::string remove_collider(PhysicsPanel* panel,
                                   const std::string& id) {
  if (panel->find_collider(id) == nullptr)
    return "PhysicsColliderUnknown:id=" + id;
  for (const RigidBody& body : panel->bodies)
    if (body.collider_id == id)
      return "PhysicsColliderInUse:id=" + id +
             ":driven_by=" + body.id;
  PhysicsPanel next = *panel;
  std::vector<Collider> kept;
  for (const Collider& collider : next.colliders)
    if (collider.id != id) kept.push_back(collider);
  next.colliders = kept;
  *panel = next;
  return "";
}
inline std::string remove_body(PhysicsPanel* panel,
                               const std::string& id) {
  if (panel->find_body(id) == nullptr)
    return "PhysicsBodyUnknown:id=" + id;
  PhysicsPanel next = *panel;
  std::vector<RigidBody> kept;
  for (const RigidBody& body : next.bodies)
    if (body.id != id) kept.push_back(body);
  next.bodies = kept;
  *panel = next;
  return "";
}

// Bit for a layer index; 0 for an out-of-range index.
inline std::uint32_t layer_bit(std::uint32_t layer) {
  if (layer >= kMaxLayers) return 0;
  return 1u << layer;
}

// Two colliders interact only when each one's mask
// includes the other's layer (symmetric, like most
// engines' layer matrices).
inline bool layers_collide(const Collider& a,
                           const Collider& b) {
  return (a.collision_mask & layer_bit(b.layer)) != 0 &&
         (b.collision_mask & layer_bit(a.layer)) != 0;
}

// Analytic volume estimate in cubic metres for the
// primitive kinds. Mesh volume needs the real mesh, so
// it (and any invalid dimension) yields -1.
inline double collider_volume(const Collider& collider) {
  if (!validate_collider(collider).empty()) return -1.0;
  constexpr double kPi = 3.14159265358979323846;
  switch (collider.kind) {
    case ColliderKind::Box:
      return 8.0 * collider.half_extents[0] *
             collider.half_extents[1] *
             collider.half_extents[2];
    case ColliderKind::Sphere:
      return 4.0 / 3.0 * kPi * collider.radius *
             collider.radius * collider.radius;
    case ColliderKind::Capsule: {
      const double cylinder_height =
          collider.height - 2.0 * collider.radius;
      return kPi * collider.radius * collider.radius *
                 cylinder_height +
             4.0 / 3.0 * kPi * collider.radius *
                 collider.radius * collider.radius;
    }
    case ColliderKind::Mesh:
      return -1.0;
  }
  return -1.0;
}

inline bool axis_frozen(const RigidBody& body,
                        std::uint32_t constraint_bit) {
  return (body.constraint_mask & constraint_bit) != 0;
}
inline std::uint32_t frozen_axis_count(const RigidBody& body) {
  std::uint32_t count = 0;
  for (std::uint32_t bit = 0; bit < 6; ++bit)
    if ((body.constraint_mask & (1u << bit)) != 0) ++count;
  return count;
}

inline std::string describe_panel(const PhysicsPanel& panel) {
  std::size_t triggers = 0;
  for (const Collider& collider : panel.colliders)
    if (collider.is_trigger) ++triggers;
  std::size_t kinematic = 0;
  for (const RigidBody& body : panel.bodies)
    if (body.kinematic) ++kinematic;
  return "PhysicsPanel colliders=" +
         std::to_string(panel.colliders.size()) +
         " triggers=" + std::to_string(triggers) +
         " bodies=" + std::to_string(panel.bodies.size()) +
         " kinematic=" + std::to_string(kinematic) +
         " real_window=NOT_VERIFIED"
         " physics_simulation=NOT_VERIFIED";
}

}  // namespace wf::editor::physics60
