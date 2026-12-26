#pragma once

// Shuttleforge editor step 14 (sixty-fourth cut,
// 2026-12-26): vehicle panel, data layer. Vehicles
// (wheeled / tracked / boat / aircraft) are authored
// with mass, engine power, torque, top speed,
// steering angle, wheel count and wheel positions,
// suspension parameters and fuel / battery energy;
// every field is range-checked and cross-field rules
// are refused by name (wheel count must match the
// vehicle type, authored wheel positions must match
// the wheel count and be left/right symmetric on
// wheeled vehicles, energy level may not exceed
// capacity, power-to-mass ratio above the cap is
// refused and always reported). Edits (add / update
// / remove) are transactional: a refused edit leaves
// the panel untouched.
//
// Caliber, in plain fields: simulated=false
// everywhere. Nothing here runs a physics simulation,
// spawns a vehicle, or writes files; simulate is
// refused by name and real physics simulation is
// NOT_VERIFIED. Header-only; real-window panel
// rendering also NOT_VERIFIED.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace wf::editor::vehicle64 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealPhysicsVerified = false;
inline constexpr std::size_t kMaxVehicles = 512;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr float kMaxMassKg = 500000.0f;
inline constexpr float kMaxEnginePowerKw = 100000.0f;
inline constexpr float kMaxTorqueNm = 1000000.0f;
inline constexpr float kMaxFuelCapacityL = 100000.0f;
inline constexpr float kMaxBatteryCapacityKwh = 10000.0f;
// Authoring cap on power-to-mass; above it the
// numbers are a typo (units slip), not a vehicle.
inline constexpr float kMaxPowerToMassKwPerTonne = 1500.0f;
// Report-only warning line, not a refusal.
inline constexpr float kWarnPowerToMassKwPerTonne = 500.0f;
inline constexpr float kMaxWheelOffsetM = 50.0f;

enum class VehicleType { Wheeled, Tracked, Boat, Aircraft };

inline const char* vehicle_type_name(VehicleType type) {
  switch (type) {
    case VehicleType::Wheeled: return "wheeled";
    case VehicleType::Tracked: return "tracked";
    case VehicleType::Boat: return "boat";
    case VehicleType::Aircraft: return "aircraft";
  }
  return "unknown";
}

// Per-type top-speed authoring caps, km/h.
inline float top_speed_cap_kmh(VehicleType type) {
  switch (type) {
    case VehicleType::Wheeled: return 500.0f;
    case VehicleType::Tracked: return 120.0f;
    case VehicleType::Boat: return 200.0f;
    case VehicleType::Aircraft: return 1200.0f;
  }
  return 0.0f;
}

struct WheelPosition {
  // Vehicle-local metres: lateral = sideways offset
  // from the centreline (negative = left), longitudinal
  // = forward offset from the origin.
  float lateral_m = 0.0f;
  float longitudinal_m = 0.0f;
  bool operator==(const WheelPosition& o) const {
    return lateral_m == o.lateral_m &&
           longitudinal_m == o.longitudinal_m;
  }
};

struct Suspension {
  float stiffness_n_per_m = 30000.0f;
  float damping_n_s_per_m = 3000.0f;
  float travel_m = 0.2f;
  float rest_length_m = 0.5f;
  bool operator==(const Suspension& o) const {
    return stiffness_n_per_m == o.stiffness_n_per_m &&
           damping_n_s_per_m == o.damping_n_s_per_m &&
           travel_m == o.travel_m &&
           rest_length_m == o.rest_length_m;
  }
};

struct Vehicle {
  std::string id;
  VehicleType type = VehicleType::Wheeled;
  float mass_kg = 1200.0f;
  float engine_power_kw = 110.0f;
  float torque_nm = 200.0f;
  float top_speed_kmh = 180.0f;
  // Wheeled: max front-wheel steer. Boat: rudder.
  // Aircraft: nose-wheel steer. Tracked: must be 0
  // (differential steering, no steer angle).
  float steering_angle_deg = 35.0f;
  // Wheeled: road wheels. Tracked: road wheels per
  // both tracks combined. Boat: 0. Aircraft: landing
  // gear wheels (0 = not authored / retracted).
  std::uint32_t wheel_count = 4;
  std::vector<WheelPosition> wheels;
  Suspension suspension;
  float fuel_capacity_l = 50.0f;
  float fuel_level_l = 25.0f;
  float battery_capacity_kwh = 0.0f;
  float battery_level_kwh = 0.0f;
  bool operator==(const Vehicle& o) const {
    return id == o.id && type == o.type &&
           mass_kg == o.mass_kg &&
           engine_power_kw == o.engine_power_kw &&
           torque_nm == o.torque_nm &&
           top_speed_kmh == o.top_speed_kmh &&
           steering_angle_deg == o.steering_angle_deg &&
           wheel_count == o.wheel_count && wheels == o.wheels &&
           suspension == o.suspension &&
           fuel_capacity_l == o.fuel_capacity_l &&
           fuel_level_l == o.fuel_level_l &&
           battery_capacity_kwh == o.battery_capacity_kwh &&
           battery_level_kwh == o.battery_level_kwh;
  }
};

struct VehiclePanel {
  std::vector<Vehicle> vehicles;
  // Plain caliber: authoring data only, no physics
  // simulation has run on any of it.
  bool simulated = false;
  const Vehicle* find_vehicle(const std::string& id) const {
    for (const Vehicle& vehicle : vehicles)
      if (vehicle.id == id) return &vehicle;
    return nullptr;
  }
  bool operator==(const VehiclePanel& o) const {
    return vehicles == o.vehicles && simulated == o.simulated;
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
}  // namespace detail

inline float power_to_mass_kw_per_tonne(const Vehicle& vehicle) {
  if (!(vehicle.mass_kg > 0.0f) ||
      !std::isfinite(vehicle.mass_kg) ||
      !std::isfinite(vehicle.engine_power_kw))
    return 0.0f;
  return vehicle.engine_power_kw / (vehicle.mass_kg / 1000.0f);
}

inline std::string validate_vehicle(const Vehicle& vehicle) {
  if (!detail::valid_id(vehicle.id))
    return "VehicleIdInvalid:id=" + vehicle.id;
  const std::string where = "id=" + vehicle.id;
  const auto range = [&where](const char* name, float value,
                              float lo, float hi,
                              bool exclusive_lo = false) {
    const bool bad =
        !std::isfinite(value) ||
        (exclusive_lo ? value <= lo : value < lo) || value > hi;
    if (!bad) return std::string();
    return std::string("VehicleFieldOutOfRange:") + where +
           ":" + name + "=" + detail::fmt(value) +
           ":range=" + detail::fmt(lo) + ".." +
           detail::fmt(hi) +
           (exclusive_lo ? ":exclusive_low=true" : "");
  };
  std::string err;
  if (!(err = range("mass_kg", vehicle.mass_kg, 0.0f,
                    kMaxMassKg, true))
           .empty())
    return err;
  if (!(err = range("engine_power_kw", vehicle.engine_power_kw,
                    0.0f, kMaxEnginePowerKw, true))
           .empty())
    return err;
  if (!(err = range("torque_nm", vehicle.torque_nm, 0.0f,
                    kMaxTorqueNm, true))
           .empty())
    return err;
  if (!(err = range("top_speed_kmh", vehicle.top_speed_kmh,
                    0.0f, top_speed_cap_kmh(vehicle.type), true))
           .empty())
    return err + ":type=" + vehicle_type_name(vehicle.type) +
           ":type_cap_kmh=" +
           detail::fmt(top_speed_cap_kmh(vehicle.type));
  const float ratio = power_to_mass_kw_per_tonne(vehicle);
  if (ratio > kMaxPowerToMassKwPerTonne)
    return "VehiclePowerToMassOverLimit:" + where +
           ":power_to_mass_kw_per_tonne=" + detail::fmt(ratio) +
           ":max=" + detail::fmt(kMaxPowerToMassKwPerTonne);
  // Steering limits per type.
  switch (vehicle.type) {
    case VehicleType::Tracked:
      if (vehicle.steering_angle_deg != 0.0f)
        return "VehicleSteeringNotApplicable:" + where +
               ":type=tracked:steering_angle_deg=" +
               detail::fmt(vehicle.steering_angle_deg) +
               ":expected=0:differential_steering=true";
      break;
    case VehicleType::Wheeled:
    case VehicleType::Boat:
    case VehicleType::Aircraft: {
      const float cap = vehicle.type == VehicleType::Wheeled
                            ? 60.0f
                            : vehicle.type == VehicleType::Boat
                                  ? 45.0f
                                  : 30.0f;
      if (!(err = range("steering_angle_deg",
                        vehicle.steering_angle_deg, 0.0f, cap,
                        true))
               .empty())
        return err + ":type=" +
               vehicle_type_name(vehicle.type);
      break;
    }
  }
  // Wheel count must match the type, and authored
  // wheel positions must match the count where the
  // type authors positions.
  const std::uint32_t count = vehicle.wheel_count;
  const auto count_err = [&where, &vehicle, count](
                             const char* expected) {
    return std::string("VehicleWheelCountMismatch:") + where +
           ":type=" + vehicle_type_name(vehicle.type) +
           ":wheel_count=" + std::to_string(count) +
           ":expected=" + expected;
  };
  switch (vehicle.type) {
    case VehicleType::Wheeled:
      if (count < 2 || count > 12 || count % 2 != 0)
        return count_err("even_2..12");
      break;
    case VehicleType::Tracked:
      if (count < 4 || count > 24 || count % 2 != 0)
        return count_err("even_4..24_road_wheels");
      if (!vehicle.wheels.empty())
        return "VehicleWheelPositionsNotApplicable:" + where +
               ":type=tracked:positions=" +
               std::to_string(vehicle.wheels.size()) +
               ":expected=0";
      break;
    case VehicleType::Boat:
      if (count != 0) return count_err("0");
      if (!vehicle.wheels.empty())
        return "VehicleWheelPositionsNotApplicable:" + where +
               ":type=boat:positions=" +
               std::to_string(vehicle.wheels.size()) +
               ":expected=0";
      break;
    case VehicleType::Aircraft:
      if (count != 0 && (count < 3 || count > 6))
        return count_err("0_or_3..6_gear_wheels");
      break;
  }
  if (vehicle.type == VehicleType::Wheeled ||
      (vehicle.type == VehicleType::Aircraft && count > 0)) {
    if (vehicle.wheels.size() != count)
      return "VehicleWheelPositionsMismatch:" + where +
             ":wheel_count=" + std::to_string(count) +
             ":positions=" +
             std::to_string(vehicle.wheels.size());
  }
  std::size_t left = 0, right = 0;
  for (std::size_t i = 0; i < vehicle.wheels.size(); ++i) {
    const WheelPosition& wheel = vehicle.wheels[i];
    if (!std::isfinite(wheel.lateral_m) ||
        !std::isfinite(wheel.longitudinal_m) ||
        std::fabs(wheel.lateral_m) > kMaxWheelOffsetM ||
        std::fabs(wheel.longitudinal_m) > kMaxWheelOffsetM)
      return "VehicleWheelPositionOutOfRange:" + where +
             ":wheel_index=" + std::to_string(i) +
             ":lateral_m=" + detail::fmt(wheel.lateral_m) +
             ":longitudinal_m=" +
             detail::fmt(wheel.longitudinal_m);
    if (vehicle.type == VehicleType::Wheeled) {
      if (wheel.lateral_m == 0.0f)
        return "VehicleWheelOnCentreline:" + where +
               ":wheel_index=" + std::to_string(i);
      if (wheel.lateral_m < 0.0f) ++left; else ++right;
    }
    for (std::size_t j = i + 1; j < vehicle.wheels.size(); ++j)
      if (vehicle.wheels[j] == wheel)
        return "VehicleWheelPositionDuplicate:" + where +
               ":wheel_index=" + std::to_string(i) +
               ":other_index=" + std::to_string(j);
  }
  if (vehicle.type == VehicleType::Wheeled && left != right)
    return "VehicleWheelsAsymmetric:" + where +
           ":left=" + std::to_string(left) +
           ":right=" + std::to_string(right);
  // Suspension: boats have none (all zero); other
  // types need positive, ordered parameters.
  const Suspension& s = vehicle.suspension;
  if (vehicle.type == VehicleType::Boat) {
    if (s.stiffness_n_per_m != 0.0f ||
        s.damping_n_s_per_m != 0.0f || s.travel_m != 0.0f ||
        s.rest_length_m != 0.0f)
      return "VehicleSuspensionNotApplicable:" + where +
             ":type=boat:expected=all_zero";
  } else {
    if (!(err = range("suspension.stiffness_n_per_m",
                      s.stiffness_n_per_m, 0.0f, 1000000.0f,
                      true))
             .empty())
      return err;
    if (!(err = range("suspension.damping_n_s_per_m",
                      s.damping_n_s_per_m, 0.0f, 100000.0f))
             .empty())
      return err;
    if (!(err = range("suspension.travel_m", s.travel_m, 0.0f,
                      2.0f, true))
             .empty())
      return err;
    if (!(err = range("suspension.rest_length_m",
                      s.rest_length_m, 0.0f, 3.0f, true))
             .empty())
      return err;
    if (s.travel_m >= s.rest_length_m)
      return "VehicleSuspensionTravelNotBelowRest:" + where +
             ":travel_m=" + detail::fmt(s.travel_m) +
             ":rest_length_m=" + detail::fmt(s.rest_length_m);
  }
  // Energy: at least one source, level within capacity.
  if (!(err = range("fuel_capacity_l", vehicle.fuel_capacity_l,
                    0.0f, kMaxFuelCapacityL))
           .empty())
    return err;
  if (!(err = range("fuel_level_l", vehicle.fuel_level_l, 0.0f,
                    kMaxFuelCapacityL))
           .empty())
    return err;
  if (!(err = range("battery_capacity_kwh",
                    vehicle.battery_capacity_kwh, 0.0f,
                    kMaxBatteryCapacityKwh))
           .empty())
    return err;
  if (!(err = range("battery_level_kwh",
                    vehicle.battery_level_kwh, 0.0f,
                    kMaxBatteryCapacityKwh))
           .empty())
    return err;
  if (vehicle.fuel_capacity_l == 0.0f &&
      vehicle.battery_capacity_kwh == 0.0f)
    return "VehicleNoEnergySource:" + where +
           ":fuel_capacity_l=0:battery_capacity_kwh=0";
  if (vehicle.fuel_level_l > vehicle.fuel_capacity_l)
    return "VehicleFuelLevelOverCapacity:" + where +
           ":fuel_level_l=" + detail::fmt(vehicle.fuel_level_l) +
           ":fuel_capacity_l=" +
           detail::fmt(vehicle.fuel_capacity_l);
  if (vehicle.battery_level_kwh > vehicle.battery_capacity_kwh)
    return "VehicleBatteryLevelOverCapacity:" + where +
           ":battery_level_kwh=" +
           detail::fmt(vehicle.battery_level_kwh) +
           ":battery_capacity_kwh=" +
           detail::fmt(vehicle.battery_capacity_kwh);
  return "";
}

inline std::string validate_panel(const VehiclePanel& panel) {
  if (panel.simulated)
    return "VehicleSimulatedInDataLayer:simulated=true:"
           "expected=false";
  if (panel.vehicles.size() > kMaxVehicles)
    return "VehicleCountInvalid:count=" +
           std::to_string(panel.vehicles.size()) + ":max=" +
           std::to_string(kMaxVehicles);
  for (std::size_t i = 0; i < panel.vehicles.size(); ++i) {
    const std::string err = validate_vehicle(panel.vehicles[i]);
    if (!err.empty()) return err;
    for (std::size_t j = i + 1; j < panel.vehicles.size(); ++j)
      if (panel.vehicles[j].id == panel.vehicles[i].id)
        return "VehicleIdDuplicate:id=" + panel.vehicles[i].id;
  }
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string add_vehicle(VehiclePanel* panel,
                               const Vehicle& vehicle) {
  VehiclePanel next = *panel;
  next.vehicles.push_back(vehicle);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string update_vehicle(VehiclePanel* panel,
                                  const Vehicle& vehicle) {
  VehiclePanel next = *panel;
  bool found = false;
  for (Vehicle& entry : next.vehicles)
    if (entry.id == vehicle.id) {
      entry = vehicle;
      found = true;
    }
  if (!found) return "VehicleUnknown:id=" + vehicle.id;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_vehicle(VehiclePanel* panel,
                                  const std::string& id) {
  if (panel->find_vehicle(id) == nullptr)
    return "VehicleUnknown:id=" + id;
  VehiclePanel next = *panel;
  std::vector<Vehicle> kept;
  for (const Vehicle& entry : next.vehicles)
    if (entry.id != id) kept.push_back(entry);
  next.vehicles = kept;
  *panel = next;
  return "";
}

struct VehicleReport {
  std::string error;
  float power_to_mass_kw_per_tonne = 0.0f;
  float power_to_mass_headroom_kw_per_tonne = 0.0f;
  bool over_ratio_limit = false;
  bool ratio_warning = false;
  float fuel_fraction = 0.0f;     // 0 when no fuel tank
  float battery_fraction = 0.0f;  // 0 when no battery
  // Plain caliber: numbers are arithmetic on authored
  // fields, not a physics simulation result.
  bool simulated = false;
  bool ok() const { return error.empty(); }
};

// Report for one vehicle: validation error if any,
// plus the power-to-mass ratio against its cap and
// warning line, and energy fill fractions.
inline VehicleReport report_vehicle(const Vehicle& vehicle) {
  VehicleReport report;
  report.error = validate_vehicle(vehicle);
  report.power_to_mass_kw_per_tonne =
      power_to_mass_kw_per_tonne(vehicle);
  report.power_to_mass_headroom_kw_per_tonne =
      kMaxPowerToMassKwPerTonne -
      report.power_to_mass_kw_per_tonne;
  report.over_ratio_limit =
      report.power_to_mass_kw_per_tonne >
      kMaxPowerToMassKwPerTonne;
  report.ratio_warning =
      report.power_to_mass_kw_per_tonne >
      kWarnPowerToMassKwPerTonne;
  if (vehicle.fuel_capacity_l > 0.0f &&
      std::isfinite(vehicle.fuel_level_l))
    report.fuel_fraction =
        vehicle.fuel_level_l / vehicle.fuel_capacity_l;
  if (vehicle.battery_capacity_kwh > 0.0f &&
      std::isfinite(vehicle.battery_level_kwh))
    report.battery_fraction =
        vehicle.battery_level_kwh / vehicle.battery_capacity_kwh;
  return report;
}

// Running physics is outside the data layer and is
// refused by name, valid panel or not.
inline std::string simulate(const VehiclePanel& panel) {
  return "VehicleSimulationRefused:simulated=" +
         std::string(panel.simulated ? "true" : "false") +
         ":vehicles=" + std::to_string(panel.vehicles.size()) +
         ":real_physics=NOT_VERIFIED";
}

inline std::string describe_panel(const VehiclePanel& panel) {
  std::size_t wheeled = 0, tracked = 0, boat = 0, aircraft = 0;
  for (const Vehicle& vehicle : panel.vehicles) {
    switch (vehicle.type) {
      case VehicleType::Wheeled: ++wheeled; break;
      case VehicleType::Tracked: ++tracked; break;
      case VehicleType::Boat: ++boat; break;
      case VehicleType::Aircraft: ++aircraft; break;
    }
  }
  return "VehiclePanel vehicles=" +
         std::to_string(panel.vehicles.size()) +
         " wheeled=" + std::to_string(wheeled) +
         " tracked=" + std::to_string(tracked) +
         " boat=" + std::to_string(boat) +
         " aircraft=" + std::to_string(aircraft) +
         " simulated=false"
         " real_window=NOT_VERIFIED"
         " real_physics=NOT_VERIFIED";
}

}  // namespace wf::editor::vehicle64
