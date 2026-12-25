#pragma once

// WEFTFORGE physics: fixed-step driver binding PhysicsWorld to the
// M4 Simulation clock (WF-M5-001, ADR-0012 section 3).
//
// Physics time is the Simulation domain. Step-size ownership: the
// first driver to attach to a TimeSystem owns its simulation step;
// additional PhysicsWorlds may attach to the same clock only with
// the identical step size (mismatch is a named AlreadyExists
// rejection, never a silent override). All worlds on one clock are
// stepped by one shared callback. Runtime step changes go through
// request_step_change(), which stages the change on every world on
// the clock together; worlds apply it at their step boundary and
// the driver then syncs the TimeSystem step, so no world ever
// executes a step with a dt the clock did not account for.
//
// Time semantics (ADR review ruling 1): the Game clock's 12x rate
// drives calendar/day-night time only. Physics Simulation runs at
// 1x by default; physics speed changes only via the explicit
// Simulation rate (TimeSystem Simulation domain), which changes
// steps per real second, never the step size. Render interpolation
// alpha is read from the accumulator and is strictly read-only.

#include <cstddef>
#include <cstdint>

#include "weftforge/core/result.h"
#include "weftforge/physics/physics_world.h"
#include "weftforge/world/time_system.h"

namespace wf::physics {

class FixedStepDriver {
 public:
  explicit FixedStepDriver(PhysicsWorld& world) : world_(world) {}
  ~FixedStepDriver() { detach(); }

  FixedStepDriver(const FixedStepDriver&) = delete;
  FixedStepDriver& operator=(const FixedStepDriver&) = delete;

  // Binds to a TimeSystem. If another PhysicsWorld already owns this
  // clock's step with a different step size, fails with
  // AlreadyExists naming both step sizes. Re-attaching replaces the
  // previous binding. Fails with ShutDown if the world is shut down.
  Status attach(world::TimeSystem& time);
  void detach();
  bool attached() const { return time_ != nullptr; }
  // Worlds sharing this driver's clock (1 when solely attached,
  // 0 when detached).
  std::size_t worlds_on_clock() const;

  // Coordinated runtime step change (ADR-0012 section 3 safe-switch
  // flow): validates the range, then stages the change on every
  // world bound to the clock. Each world applies it at the end of
  // its next executed step; the driver syncs the TimeSystem step
  // before any further step runs. When detached, forwards to
  // PhysicsWorld::request_step_change.
  Status request_step_change(double new_step_seconds);

  // Steps executed through this driver since attach.
  std::uint64_t steps_executed() const { return steps_executed_; }
  // Interpolation alpha in [0, 1): accumulator / step. 0 when
  // detached.
  double interpolation_alpha() const;

 private:
  friend void dispatch_physics_clock_step(world::TimeSystem* time);
  void on_clock_step();

  PhysicsWorld& world_;
  world::TimeSystem* time_ = nullptr;
  std::uint64_t steps_executed_ = 0;
};

}  // namespace wf::physics
