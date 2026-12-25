#pragma once

// WEFTFORGE framework: M7 2D physics (P5; Q8 adjudicated
// WF-M7-BATCH1-REVIEW-001: planar constraint + independent
// benchmark).
//
// Boundary, stated plainly: the WF-M5-005 3D solver is
// internal to PhysicsWorld's step pipeline
// (rigid_solver.h) and framework links core only, so this
// module is the planar specialization of the same scheme
// (fixed step, sequential-impulse velocity solve with
// friction, split-impulse position correction, Z locked
// by construction: bodies live in the XY plane, one
// rotational DOF). Literal PhysicsWorld embedding is
// flagged for adjudication in the batch-6 report; 3D
// tests are not used as 2D evidence.
//
// Deterministic: same inputs -> bit-identical state (no
// wall clock; caller supplies fixed dt; iteration order is
// body-index order).

#include <cstddef>
#include <cstdint>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

enum class Shape2DKind : std::uint32_t { Circle = 0, Box = 1 };

struct Body2DDesc {
  Shape2DKind shape = Shape2DKind::Circle;
  double radius = 0.5;        // circle, > 0
  double half_x = 0.5;        // box half extents, > 0
  double half_y = 0.5;
  double x = 0.0, y = 0.0;    // position, m (y up)
  double angle = 0.0;         // rad
  double vx = 0.0, vy = 0.0;
  double angular_velocity = 0.0;
  double density = 1.0;       // kg/m^2, dynamic only
  double friction = 0.5;      // >= 0
  double restitution = 0.0;   // [0,1]
  bool is_static = false;
  Status validate() const;
};

struct Body2DState {
  double x = 0, y = 0, angle = 0;
  double vx = 0, vy = 0, angular_velocity = 0;
  bool sleeping = false;
};

struct Physics2DConfig {
  double gravity_y = -9.81;
  int velocity_iterations = 10;
  int position_iterations = 4;
  double sleep_speed = 0.05;    // m/s below -> sleep candidate
  int sleep_steps = 30;         // consecutive slow steps to sleep
  Status validate() const;
};

struct Physics2DStats {
  std::uint64_t steps = 0;
  std::size_t contacts_last_step = 0;
  std::size_t sleeping_bodies = 0;
};

class Physics2DWorld {
 public:
  explicit Physics2DWorld(Physics2DConfig config = {}) : config_(config) {}
  // Returns body index. Invalid desc: named rejection.
  Result<std::size_t> add_body(const Body2DDesc& desc);
  std::size_t body_count() const { return bodies_.size(); }
  Result<Body2DState> body_state(std::size_t index) const;
  Status set_velocity(std::size_t index, double vx, double vy);
  // Restore a full body state (save/load carriers).
  // Non-finite fields: named rejection, body untouched.
  Status set_body_state(std::size_t index, const Body2DState& state);
  Status apply_impulse(std::size_t index, double jx, double jy);
  // One fixed step; dt in (0, 0.1].
  Status step(double dt);
  const Physics2DStats& stats() const { return stats_; }
  // FNV-1a over bit patterns of all body states (for
  // determinism double-run comparison).
  std::uint64_t state_hash() const;

 private:
  struct Body {
    Body2DDesc desc;
    Body2DState state;
    double inv_mass = 0.0;
    double inv_inertia = 0.0;
    int slow_steps = 0;
  };
  struct Contact {
    std::size_t a = 0, b = 0;
    double nx = 0, ny = 0;      // normal a -> b
    double penetration = 0;
    double px = 0, py = 0;      // contact point
    double normal_impulse = 0;  // accumulated (warm within step)
    double tangent_impulse = 0;
  };
  void build_contacts(std::vector<Contact>& out) const;
  Physics2DConfig config_;
  std::vector<Body> bodies_;
  Physics2DStats stats_;
};

}  // namespace wf::framework
