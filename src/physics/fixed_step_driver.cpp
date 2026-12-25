// WEFTFORGE physics: fixed-step driver with Simulation-clock step
// ownership (WF-M5-001 ADR revision, ADR-0012 section 3).
//
// One TimeSystem has one simulation step. The binding registry
// below makes ownership explicit: the first attached world sets the
// step; later worlds must match it exactly or attach fails with a
// named error. A single shared callback steps every bound world in
// attach order, then syncs the clock step if a coordinated step
// change took effect at the worlds' step boundaries.

#include "weftforge/physics/fixed_step_driver.h"

#include <algorithm>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace wf::physics {
namespace {

struct ClockBinding {
  double step_seconds = 0.0;
  std::vector<FixedStepDriver*> drivers;  // attach order
};

std::mutex& binding_mutex() {
  static std::mutex mutex;
  return mutex;
}

std::map<world::TimeSystem*, ClockBinding>& bindings() {
  static std::map<world::TimeSystem*, ClockBinding> registry;
  return registry;
}

}  // namespace

void dispatch_physics_clock_step(world::TimeSystem* time) {
  std::vector<FixedStepDriver*> drivers;
  {
    std::lock_guard<std::mutex> lock(binding_mutex());
    auto it = bindings().find(time);
    if (it == bindings().end()) return;
    drivers = it->second.drivers;  // copy: stepping may detach
  }
  for (FixedStepDriver* driver : drivers) {
    driver->on_clock_step();
  }
  // Coordinated step change: worlds applied pending changes at the
  // end of their steps. If every bound world now agrees on a step
  // different from the clock's, sync the clock before the next step
  // is accounted. Worlds only diverge if a change bypassed the
  // driver, which request_step_change's coordination guard prevents.
  std::lock_guard<std::mutex> lock(binding_mutex());
  auto it = bindings().find(time);
  if (it == bindings().end() || it->second.drivers.empty()) return;
  const double agreed = it->second.drivers.front()->world_.step_seconds();
  for (FixedStepDriver* driver : it->second.drivers) {
    if (driver->world_.step_seconds() != agreed) return;  // not yet unanimous
  }
  if (agreed != it->second.step_seconds) {
    it->second.step_seconds = agreed;
    time->set_simulation_step(agreed);
  }
}

Status FixedStepDriver::attach(world::TimeSystem& time) {
  if (world_.is_shutdown()) {
    return make_error(ErrorCode::ShutDown, "physics world is shut down");
  }
  detach();
  {
    std::lock_guard<std::mutex> lock(binding_mutex());
    auto it = bindings().find(&time);
    if (it != bindings().end() && !it->second.drivers.empty()) {
      if (it->second.step_seconds != world_.step_seconds()) {
        return make_error(
            ErrorCode::AlreadyExists,
            "Simulation clock step is owned by another PhysicsWorld at " +
                std::to_string(it->second.step_seconds) +
                " s; this world requires " + std::to_string(world_.step_seconds()) +
                " s. Worlds sharing a Simulation clock must agree on the step "
                "size (ADR-0012 section 3)");
      }
      it->second.drivers.push_back(this);
    } else {
      ClockBinding binding;
      binding.step_seconds = world_.step_seconds();
      binding.drivers.push_back(this);
      bindings()[&time] = std::move(binding);
      time.set_simulation_step(world_.step_seconds());
      time.set_simulation_step_callback(
          [&time](std::uint64_t, double) { dispatch_physics_clock_step(&time); });
    }
  }
  time_ = &time;
  steps_executed_ = 0;
  world_.set_step_coordinated(true);
  return ok_status();
}

void FixedStepDriver::detach() {
  if (time_ == nullptr) return;
  {
    std::lock_guard<std::mutex> lock(binding_mutex());
    auto it = bindings().find(time_);
    if (it != bindings().end()) {
      auto& drivers = it->second.drivers;
      drivers.erase(std::remove(drivers.begin(), drivers.end(), this), drivers.end());
      if (drivers.empty()) {
        time_->set_simulation_step_callback(nullptr);
        bindings().erase(it);
      }
    }
  }
  time_ = nullptr;
  world_.set_step_coordinated(false);
}

std::size_t FixedStepDriver::worlds_on_clock() const {
  if (time_ == nullptr) return 0;
  std::lock_guard<std::mutex> lock(binding_mutex());
  auto it = bindings().find(time_);
  return it == bindings().end() ? 0 : it->second.drivers.size();
}

Status FixedStepDriver::request_step_change(double new_step_seconds) {
  if (world_.is_shutdown()) {
    return make_error(ErrorCode::ShutDown, "physics world is shut down");
  }
  if (time_ == nullptr) {
    return world_.request_step_change(new_step_seconds);
  }
  // Validate once up front so staging on every world cannot fail
  // partway (all-or-nothing coordination).
  if (Status status = PhysicsWorld::validate_step_seconds(new_step_seconds); !status) {
    return status;
  }
  std::lock_guard<std::mutex> lock(binding_mutex());
  auto it = bindings().find(time_);
  if (it == bindings().end()) {
    return make_error(ErrorCode::NotInitialized, "clock binding is missing");
  }
  for (FixedStepDriver* driver : it->second.drivers) {
    if (Status status = driver->world_.stage_step_change(new_step_seconds); !status) {
      return status;
    }
  }
  return ok_status();
}

void FixedStepDriver::on_clock_step() {
  if (time_ == nullptr) return;
  world_.step_once();
  ++steps_executed_;
  // The callback runs after the accumulator decrement, so this reads
  // the post-step remainder: the alpha renderers use until the next
  // step. After a coordinated step change the world's step_seconds
  // already reflects the new dt; the accumulator (in seconds) is
  // preserved, so alpha recomputes against the new step.
  world_.set_interpolation_alpha(interpolation_alpha());
}

double FixedStepDriver::interpolation_alpha() const {
  if (time_ == nullptr) return 0.0;
  const double step = world_.step_seconds();
  if (step <= 0.0) return 0.0;
  const double alpha = time_->simulation_accumulator() / step;
  if (!(alpha >= 0.0)) return 0.0;
  return alpha >= 1.0 ? 0.999999 : alpha;
}

}  // namespace wf::physics
