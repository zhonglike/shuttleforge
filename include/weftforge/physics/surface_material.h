#pragma once

// WEFTFORGE physics: generic surface material / surface state
// interface (WF-M5-005, WES verdict section 8.1; design:
// docs/design/M5_005_SOLVER_DESIGN.md section 4).
//
// One unified interface serves ground, stone, wood, ice, and snow:
// the solver consumes friction (static/dynamic), restitution,
// deformable-layer depth, compaction, support strength,
// deformation response, and optional surface velocity from
// provider samples at contact points. Snow is not a special solver
// path: snow friction, sinkage, and sliding enter the formal
// constraint solve through these attributes, and snow deformation
// storage / cross-chunk lifecycle stay with WF-WES-003 / WORLD
// (005 only consumes state and reports contact load back).
//
// Resolution order per contact point and side: SurfaceStateProvider
// (dynamic state) -> SurfaceMaterialProvider (static material) ->
// the body's PhysicsMaterial mapped to a Generic sample. A missing
// provider is a counted fallback, never an error. An illegal or
// stale sample is rejected, counted, and resolution falls through;
// illegal data never reaches the solver. Render/PBR materials are
// never read here (ADR-0012 section 12 separation stands).

#include <cstdint>
#include <optional>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_types.h"

namespace wf::physics {

enum class SurfaceType {
  Generic,
  Ground,
  Stone,
  Wood,
  Ice,
  Snow,
  Custom,
};

const char* to_string(SurfaceType type);

// One surface sample at a contact point. Field ranges are enforced
// by validate_surface_material(); samples outside them are illegal
// and rejected by the solver's resolution path.
struct SurfaceMaterial {
  SurfaceType type = SurfaceType::Generic;
  float friction_static = 0.5f;    // >= friction_dynamic, >= 0
  float friction_dynamic = 0.5f;   // >= 0
  float restitution = 0.0f;        // [0, 1]
  float surface_depth_m = 0.0f;    // deformable layer depth, >= 0
  float compaction = 1.0f;         // [0, 1]; 1 = fully compacted
  float support_strength = 1.0f;   // [0, 1] normalized bearing strength
  float deformation_response = 0.0f;  // [0, 1] sinkage responsiveness
  Vec3 surface_velocity{};         // world m/s of the surface itself
  bool has_surface_velocity = false;
  std::uint64_t revision = 0;      // provider data revision
  // Staleness bound: the sample is stale once the world's step
  // index exceeds this. UINT64_MAX = never stale.
  std::uint64_t valid_until_step = ~std::uint64_t{0};
};

// Named validation for one sample (finite fields, ranges above).
// Staleness is step-dependent and checked by the resolution path,
// not here.
Status validate_surface_material(const SurfaceMaterial& sample);

// Maps a body's PhysicsMaterial to the Generic fallback sample
// (hard surface: depth 0, compaction 1, support 1, no surface
// velocity). Scenes without providers behave exactly as
// material-only physics.
SurfaceMaterial surface_from_physics_material(const PhysicsMaterial& material);

// Validates a PhysicsMaterial for solver consumption (finite,
// frictions >= 0, static >= dynamic, restitution in [0, 1],
// density > 0). Enforced at body registration (WF-M5-005).
Status validate_physics_material(const PhysicsMaterial& material);

// Static material identity: which material a body's surface is at
// a point. Implementations must be deterministic for identical
// (body, point, normal, step) inputs within a step.
class SurfaceMaterialProvider {
 public:
  virtual ~SurfaceMaterialProvider() = default;
  virtual std::optional<SurfaceMaterial> material_at(
      BodyId body, const world::WorldPosition& point, const Vec3& normal) = 0;
};

// Dynamic surface state: depth / compaction / support / surface
// velocity as they evolve (snow compaction, moving surfaces).
// `report_contact_load` is the solver's feedback channel: once per
// solved contact point per step it reports the accumulated normal
// impulse so the provider can compact/deform its state. The
// default implementation ignores load.
class SurfaceStateProvider {
 public:
  virtual ~SurfaceStateProvider() = default;
  virtual std::optional<SurfaceMaterial> state_at(
      BodyId body, const world::WorldPosition& point, const Vec3& normal) = 0;
  virtual void report_contact_load(BodyId /*body*/,
                                   const world::WorldPosition& /*point*/,
                                   double /*normal_impulse_ns*/,
                                   double /*dt_seconds*/) {}
};

}  // namespace wf::physics
