#pragma once
// A11 vehicle skeleton (PROPOSAL PROPOSED, not formal milestone):
// VehicleCore identity/occupancy/input-routing + Land/Water/Air
// deterministic arcade steps + camera modes + versioned save.
// Land dynamics reuse racing Vehicle; water = static sine surface
// buoyancy points (NOT_VERIFIED vs M8 ocean); air = arcade lift.
#include <cstdint>
#include <string>
#include <vector>
#include "weftforge/core/result.h"
#include "weftforge/framework/racing.h"
namespace wf::framework {
enum class VehicleMedium : std::uint8_t { Land = 0, Water = 1, Air = 2 };
enum class VehicleCameraMode : std::uint8_t { Chase = 0, Cockpit = 1, FreePhoto = 2 };
struct VehicleCoreState {
  std::uint64_t id = 0; VehicleMedium medium = VehicleMedium::Land;
  double x = 0, y = 0, z = 0, heading_rad = 0, vx = 0, vy = 0, vz = 0;
  double damage = 0;  // [0,1]
  std::uint64_t occupant = 0;  // 0 = empty
  bool paused = false;
};
struct VehicleInputExt { DriverInput base; double pitch = 0, lift = 0; Status validate() const; };
class VehicleCore {
 public:
  explicit VehicleCore(VehicleCoreState s) : s_(s) {}
  const VehicleCoreState& state() const { return s_; }
  Status enter(std::uint64_t actor, double distance_m);
  Status exit_vehicle(std::uint64_t actor);
  void set_paused(bool p) { s_.paused = p; }
  // Fixed-step; paused or empty occupant => no motion (input routed nowhere).
  Status step(const VehicleInputExt& in, double dt, double ground_y = 0.0,
              double water_y = 0.0, double time_s = 0.0);
  // Camera anchor (chase behind/above, cockpit at vehicle, free = chase far).
  void camera_anchor(VehicleCameraMode m, double& cx, double& cy, double& cz) const;
  std::vector<std::uint8_t> serialize_save() const;  // WFVH v1 CRC32
  Status load_save(const std::vector<std::uint8_t>& bytes);  // named reject, state untouched on failure
 private:
  VehicleCoreState s_; Vehicle land_{VehicleTuning{}};  // racing dynamics
};
}  // namespace wf::framework
