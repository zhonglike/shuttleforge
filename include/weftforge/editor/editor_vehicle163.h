#pragma once

// Shuttleforge editor, 163rd cut B group
// (2026-12-27): vehicle definition upgrade
// (power / seat data layer), mounted as a
// section of the existing Vehicle panel
// (panels79 draw_vehicle over vehicle64, below
// the vehicle64 rows / selected-vehicle sliders
// / wheel plot), not a new panel: the Vehicle
// panel already authors vehicle64 vehicles, so
// the upgraded definitions live beside them.
// Registry stays 68, the editor i18n table stays
// 114 entries and the CJK atlas merge stays 359
// (English section copy, ripple zero asserted in
// tests). editor_app.cpp unchanged.
//
// What this adds over vehicle64 (which authors
// flat vehicle rows with float fields and
// structural refusals only, no seats at all):
//   - vehicle definitions: id / name / category
//     (wheeled, tracked, boat or aircraft, the
//     vehicle64 types) and powertrain (petrol,
//     diesel, electric or hybrid), with authored
//     power parameters in stated legal domains,
//     all integer milli-units -- power in milli
//     kW [100, 100000000], torque in milli Nm
//     [100, 1000000000], top speed in milli km/h
//     [1000, 1200000], acceleration in milli
//     m/s^2 [100, 20000], mass in milli kg
//     [10000, 500000000], fuel consumption in
//     milli L/100km [0, 200000], energy
//     consumption in milli kWh/100km [0, 200000],
//     fuel capacity in milli L [0, 100000000]
//     and battery capacity in milli kWh
//     [0, 10000000]. A parameter outside its
//     legal domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The category and powertrain must
//     also agree with the numbers that define
//     them (top speed at most the category cap
//     wheeled 500 / tracked 120 / boat 200 /
//     aircraft 1200 km/h, acceleration at most
//     wheeled 15 / tracked 5 / boat 3 / aircraft
//     10 m/s^2, petrol and diesel burn fuel and
//     carry no battery, electric burns no fuel
//     and carries no tank, hybrid does both),
//     else CategoryConflict; power-to-mass
//     above the vehicle64 authoring cap of
//     1500 kW/t is PowerToMassOverLimit;
//   - a seat table per vehicle: seat id, role
//     (driver -- pilot / helmsman on aircraft /
//     boats -- passenger, gunner, commander or
//     loader), occupant capacity in [1, 64] and
//     named entry and exit points (authored
//     identifiers such as left_front_door). Only
//     passenger seats may hold more than one
//     occupant (SeatConflict); exactly one
//     driver seat is required (NoDriverSeat /
//     MultipleDriverSeats); duplicate seat ids,
//     invalid seat capacity and missing entry /
//     exit points are named diagnostics;
//   - pure-function data layer: power-to-mass,
//     fuel / electric / total range from the
//     authored capacity and consumption, seat
//     and occupant totals and driver count,
//     withheld by name under a diagnostic that
//     makes the figure untrustworthy, never
//     guessed. An empty name does not withhold
//     a figure;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     paradigm), 13 kinds: duplicate vehicle
//     id, empty vehicle name, parameter out of
//     range, category conflict, power-to-mass
//     over limit, duplicate seat id, seat
//     capacity invalid, seat conflict, missing
//     entry point, missing exit point, no
//     driver seat, multiple driver seats and
//     authored capacity exceeded (vehicle rows,
//     seats per vehicle, occupants per vehicle).
//     Each is named and can be healed one at a
//     time, strictly reducing the count, until
//     summary ok; placeholder heals are
//     disclosed in the healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize163). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; category, powertrain and every
//     power parameter are authored atomically,
//     and a seat's role, capacity and entry /
//     exit points are authored atomically, so no
//     intermediate diagnostic is created;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime vehicle simulation
// NOT_DONE (nothing here simulates driving,
// physics, steering, fuel burn or occupants
// entering a seat, spawns a vehicle or touches
// a game world; definitions are authored data
// and pure functions only, and vehicle64
// simulated stays false), persistence NOT_DONE
// (serialize163 is canonical in-memory text,
// not a saved format), real window / real
// click / GPU NOT_VERIFIED. A3 unauthorized, no
// AiPolicy widened, no claim of surpassing UE.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::vehicle163 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInVehiclePanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeVehicleDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredVehicleOnly = true;
inline constexpr std::size_t kAppPanelCount163 = 68;
inline constexpr std::size_t kI18nEntryCount163 = 114;
inline constexpr std::size_t kCjkMergeCount163 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxVehicles163 = 256;
inline constexpr std::size_t kMaxSeatsPerVehicle163 = 64;
inline constexpr std::size_t kMaxIdLength163 = 64;
inline constexpr std::size_t kMaxSeatIdLength163 = 48;
inline constexpr std::size_t kMaxPointLength163 = 64;
inline constexpr std::size_t kMaxNameLength163 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinPowerMilliKw163 = 100;
inline constexpr std::int64_t kMaxPowerMilliKw163 =
    100000000;
inline constexpr std::int64_t kMinTorqueMilliNm163 = 100;
inline constexpr std::int64_t kMaxTorqueMilliNm163 =
    1000000000;
inline constexpr std::int64_t kMinTopSpeedMilliKmh163 = 1000;
inline constexpr std::int64_t kMaxTopSpeedMilliKmh163 =
    1200000;
inline constexpr std::int64_t kMinAccelMilliMps2163 = 100;
inline constexpr std::int64_t kMaxAccelMilliMps2163 = 20000;
inline constexpr std::int64_t kMinMassMilliKg163 = 10000;
inline constexpr std::int64_t kMaxMassMilliKg163 =
    500000000;
inline constexpr std::int64_t kMaxConsumptionMilli163 =
    200000;
inline constexpr std::int64_t kMaxFuelCapacityMilliL163 =
    100000000;
inline constexpr std::int64_t kMaxBatteryMilliKwh163 =
    10000000;
inline constexpr std::int64_t kMaxSeatCapacity163 = 64;
// vehicle64 authoring cap, milli kW per tonne.
inline constexpr std::int64_t
    kMaxPowerToMassMilliKwPerTonne163 = 1500000;

enum class Category163 {
  Wheeled,
  Tracked,
  Boat,
  Aircraft,
};

inline const char* category_name163(Category163 category) {
  switch (category) {
    case Category163::Wheeled: return "wheeled";
    case Category163::Tracked: return "tracked";
    case Category163::Boat: return "boat";
    case Category163::Aircraft: return "aircraft";
  }
  return "wheeled";
}

// Per-category top-speed cap, milli km/h (the
// vehicle64 caps).
inline std::int64_t top_speed_cap_milli_kmh163(
    Category163 category) {
  switch (category) {
    case Category163::Wheeled: return 500000;
    case Category163::Tracked: return 120000;
    case Category163::Boat: return 200000;
    case Category163::Aircraft: return 1200000;
  }
  return 500000;
}

// Per-category acceleration cap, milli m/s^2.
inline std::int64_t accel_cap_milli_mps2163(
    Category163 category) {
  switch (category) {
    case Category163::Wheeled: return 15000;
    case Category163::Tracked: return 5000;
    case Category163::Boat: return 3000;
    case Category163::Aircraft: return 10000;
  }
  return 15000;
}

enum class Powertrain163 {
  Petrol,
  Diesel,
  Electric,
  Hybrid,
};

inline const char* powertrain_name163(
    Powertrain163 powertrain) {
  switch (powertrain) {
    case Powertrain163::Petrol: return "petrol";
    case Powertrain163::Diesel: return "diesel";
    case Powertrain163::Electric: return "electric";
    case Powertrain163::Hybrid: return "hybrid";
  }
  return "petrol";
}

enum class SeatRole163 {
  Driver,
  Passenger,
  Gunner,
  Commander,
  Loader,
};

inline const char* seat_role_name163(SeatRole163 role) {
  switch (role) {
    case SeatRole163::Driver: return "driver";
    case SeatRole163::Passenger: return "passenger";
    case SeatRole163::Gunner: return "gunner";
    case SeatRole163::Commander: return "commander";
    case SeatRole163::Loader: return "loader";
  }
  return "passenger";
}

// Only passenger seats may hold more than one
// occupant; every crew role is one person.
inline bool seat_role_single163(SeatRole163 role) {
  return role != SeatRole163::Passenger;
}

enum class DiagnosticKind163 {
  DuplicateVehicleId,
  EmptyVehicleName,
  ParameterOutOfRange,
  CategoryConflict,
  PowerToMassOverLimit,
  DuplicateSeatId,
  SeatCapacityInvalid,
  SeatConflict,
  MissingEntryPoint,
  MissingExitPoint,
  NoDriverSeat,
  MultipleDriverSeats,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name163(
    DiagnosticKind163 kind) {
  switch (kind) {
    case DiagnosticKind163::DuplicateVehicleId:
      return "DuplicateVehicleId";
    case DiagnosticKind163::EmptyVehicleName:
      return "EmptyVehicleName";
    case DiagnosticKind163::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind163::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind163::PowerToMassOverLimit:
      return "PowerToMassOverLimit";
    case DiagnosticKind163::DuplicateSeatId:
      return "DuplicateSeatId";
    case DiagnosticKind163::SeatCapacityInvalid:
      return "SeatCapacityInvalid";
    case DiagnosticKind163::SeatConflict:
      return "SeatConflict";
    case DiagnosticKind163::MissingEntryPoint:
      return "MissingEntryPoint";
    case DiagnosticKind163::MissingExitPoint:
      return "MissingExitPoint";
    case DiagnosticKind163::NoDriverSeat:
      return "NoDriverSeat";
    case DiagnosticKind163::MultipleDriverSeats:
      return "MultipleDriverSeats";
    case DiagnosticKind163::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err163(const char* name,
                          const std::string& detail) {
  return std::string("Vehicle163") + name + ":" + detail;
}
inline bool valid_id163(const std::string& id,
                        std::size_t max_length) {
  if (id.empty() || id.size() > max_length) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool blank163(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free163(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp163(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Seat163 {
  std::string id;
  SeatRole163 role = SeatRole163::Passenger;
  std::int64_t capacity = 1;  // occupants, [1, 64]
  std::string entry_point;    // named, e.g. left_door
  std::string exit_point;     // named, e.g. left_door
  bool operator==(const Seat163& o) const {
    return id == o.id && role == o.role &&
           capacity == o.capacity &&
           entry_point == o.entry_point &&
           exit_point == o.exit_point;
  }
};

struct Vehicle163 {
  std::string id;
  std::string name;
  Category163 category = Category163::Wheeled;
  Powertrain163 powertrain = Powertrain163::Petrol;
  std::int64_t power_milli_kw = 110000;
  std::int64_t torque_milli_nm = 200000;
  std::int64_t top_speed_milli_kmh = 180000;
  std::int64_t accel_milli_mps2 = 3500;
  std::int64_t mass_milli_kg = 1200000;
  std::int64_t fuel_consumption_milli_l_per_100km = 6500;
  std::int64_t energy_consumption_milli_kwh_per_100km = 0;
  std::int64_t fuel_capacity_milli_l = 50000;
  std::int64_t battery_capacity_milli_kwh = 0;
  std::vector<Seat163> seats;
  const Seat163* find_seat(const std::string& seat_id) const {
    for (const Seat163& seat : seats)
      if (seat.id == seat_id) return &seat;
    return nullptr;
  }
  bool operator==(const Vehicle163& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           powertrain == o.powertrain &&
           power_milli_kw == o.power_milli_kw &&
           torque_milli_nm == o.torque_milli_nm &&
           top_speed_milli_kmh == o.top_speed_milli_kmh &&
           accel_milli_mps2 == o.accel_milli_mps2 &&
           mass_milli_kg == o.mass_milli_kg &&
           fuel_consumption_milli_l_per_100km ==
               o.fuel_consumption_milli_l_per_100km &&
           energy_consumption_milli_kwh_per_100km ==
               o.energy_consumption_milli_kwh_per_100km &&
           fuel_capacity_milli_l == o.fuel_capacity_milli_l &&
           battery_capacity_milli_kwh ==
               o.battery_capacity_milli_kwh &&
           seats == o.seats;
  }
};

struct State163 {
  std::size_t capacity = 64;  // authored vehicle rows
  // Authored seat bound per vehicle.
  std::size_t max_seats_per_vehicle = 16;
  // Authored occupant bound per vehicle.
  std::int64_t max_occupants_per_vehicle = 64;
  std::vector<Vehicle163> vehicles;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateVehicleId diagnostic, never used.
  const Vehicle163* find_vehicle(const std::string& id) const {
    for (const Vehicle163& vehicle : vehicles)
      if (vehicle.id == id) return &vehicle;
    return nullptr;
  }
  bool operator==(const State163& o) const {
    return capacity == o.capacity &&
           max_seats_per_vehicle == o.max_seats_per_vehicle &&
           max_occupants_per_vehicle ==
               o.max_occupants_per_vehicle &&
           vehicles == o.vehicles &&
           authored_only == o.authored_only;
  }
};

inline State163 make_default_state163() { return State163(); }

inline Seat163 make_seat163(const std::string& id,
                            SeatRole163 role,
                            std::int64_t capacity,
                            const std::string& entry_point,
                            const std::string& exit_point) {
  Seat163 seat;
  seat.id = id;
  seat.role = role;
  seat.capacity = capacity;
  seat.entry_point = entry_point;
  seat.exit_point = exit_point;
  return seat;
}

inline Vehicle163 make_vehicle163(
    const std::string& id, const std::string& name,
    Category163 category, Powertrain163 powertrain,
    std::int64_t power_milli_kw,
    std::int64_t torque_milli_nm,
    std::int64_t top_speed_milli_kmh,
    std::int64_t accel_milli_mps2,
    std::int64_t mass_milli_kg,
    std::int64_t fuel_consumption_milli_l_per_100km,
    std::int64_t energy_consumption_milli_kwh_per_100km,
    std::int64_t fuel_capacity_milli_l,
    std::int64_t battery_capacity_milli_kwh) {
  Vehicle163 vehicle;
  vehicle.id = id;
  vehicle.name = name;
  vehicle.category = category;
  vehicle.powertrain = powertrain;
  vehicle.power_milli_kw = power_milli_kw;
  vehicle.torque_milli_nm = torque_milli_nm;
  vehicle.top_speed_milli_kmh = top_speed_milli_kmh;
  vehicle.accel_milli_mps2 = accel_milli_mps2;
  vehicle.mass_milli_kg = mass_milli_kg;
  vehicle.fuel_consumption_milli_l_per_100km =
      fuel_consumption_milli_l_per_100km;
  vehicle.energy_consumption_milli_kwh_per_100km =
      energy_consumption_milli_kwh_per_100km;
  vehicle.fuel_capacity_milli_l = fuel_capacity_milli_l;
  vehicle.battery_capacity_milli_kwh =
      battery_capacity_milli_kwh;
  return vehicle;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// seats are first rows per seat id; duplicate
// seat rows never contribute. Range is capacity
// over consumption per 100 km, in milli km, and
// is zero when that energy source is not
// authored (zero capacity or consumption).
inline std::vector<const Seat163*> distinct_seats163(
    const Vehicle163& vehicle) {
  std::vector<const Seat163*> out;
  std::set<std::string> seen;
  for (const Seat163& seat : vehicle.seats)
    if (seen.insert(seat.id).second) out.push_back(&seat);
  return out;
}

inline std::int64_t occupant_capacity163(
    const Vehicle163& vehicle) {
  std::int64_t total = 0;
  for (const Seat163* seat : distinct_seats163(vehicle))
    total += seat->capacity;
  return total;
}

inline std::size_t driver_seat_count163(
    const Vehicle163& vehicle) {
  std::size_t count = 0;
  for (const Seat163* seat : distinct_seats163(vehicle))
    if (seat->role == SeatRole163::Driver) ++count;
  return count;
}

// Milli kW per tonne; zero when mass is not
// positive (the mass parameter itself is then
// the diagnostic, not a ratio).
inline std::int64_t power_to_mass_milli163(
    const Vehicle163& vehicle) {
  if (vehicle.mass_milli_kg <= 0) return 0;
  return vehicle.power_milli_kw * 1000000 /
         vehicle.mass_milli_kg;
}

inline std::int64_t fuel_range_milli_km163(
    const Vehicle163& vehicle) {
  if (vehicle.fuel_capacity_milli_l <= 0 ||
      vehicle.fuel_consumption_milli_l_per_100km <= 0)
    return 0;
  return vehicle.fuel_capacity_milli_l * 100000 /
         vehicle.fuel_consumption_milli_l_per_100km;
}

inline std::int64_t electric_range_milli_km163(
    const Vehicle163& vehicle) {
  if (vehicle.battery_capacity_milli_kwh <= 0 ||
      vehicle.energy_consumption_milli_kwh_per_100km <= 0)
    return 0;
  return vehicle.battery_capacity_milli_kwh * 100000 /
         vehicle.energy_consumption_milli_kwh_per_100km;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state163(const State163& state) {
  if (!state.authored_only)
    return detail::err163("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxVehicles163)
    return detail::err163(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_seats_per_vehicle < 1 ||
      state.max_seats_per_vehicle > kMaxSeatsPerVehicle163)
    return detail::err163(
        "MaxSeatsInvalid",
        "max_seats_per_vehicle=" +
            std::to_string(state.max_seats_per_vehicle));
  if (state.max_occupants_per_vehicle < 1 ||
      state.max_occupants_per_vehicle > 512)
    return detail::err163(
        "MaxOccupantsInvalid",
        "max_occupants_per_vehicle=" +
            std::to_string(state.max_occupants_per_vehicle));
  if (state.vehicles.size() > kMaxVehicles163)
    return detail::err163(
        "VehicleCountOverCap",
        "count=" + std::to_string(state.vehicles.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -2000000000LL && value <= 2000000000LL;
  };
  for (const Vehicle163& vehicle : state.vehicles) {
    if (!detail::valid_id163(vehicle.id, kMaxIdLength163))
      return detail::err163("VehicleIdInvalid",
                            "id=" + vehicle.id);
    if (vehicle.name.size() > kMaxNameLength163 ||
        !detail::control_free163(vehicle.name))
      return detail::err163("VehicleNameInvalid",
                            "id=" + vehicle.id);
    if (!wide(vehicle.power_milli_kw) ||
        !wide(vehicle.torque_milli_nm) ||
        !wide(vehicle.top_speed_milli_kmh) ||
        !wide(vehicle.accel_milli_mps2) ||
        !wide(vehicle.mass_milli_kg) ||
        !wide(vehicle.fuel_consumption_milli_l_per_100km) ||
        !wide(vehicle.energy_consumption_milli_kwh_per_100km) ||
        !wide(vehicle.fuel_capacity_milli_l) ||
        !wide(vehicle.battery_capacity_milli_kwh))
      return detail::err163("VehicleParameterInvalid",
                            "id=" + vehicle.id);
    if (vehicle.seats.size() > kMaxSeatsPerVehicle163)
      return detail::err163(
          "SeatCountOverCap",
          "id=" + vehicle.id + ":count=" +
              std::to_string(vehicle.seats.size()));
    for (const Seat163& seat : vehicle.seats) {
      if (!detail::valid_id163(seat.id, kMaxSeatIdLength163))
        return detail::err163(
            "SeatIdInvalid",
            "vehicle=" + vehicle.id + ":seat=" + seat.id);
      if (seat.capacity < -100000 || seat.capacity > 100000)
        return detail::err163(
            "SeatCapacityInvalid",
            "vehicle=" + vehicle.id + ":seat=" + seat.id);
      // A blank entry / exit point is a diagnostic;
      // a named one must be a valid identifier.
      if (!detail::blank163(seat.entry_point) &&
          !detail::valid_id163(seat.entry_point,
                               kMaxPointLength163))
        return detail::err163(
            "SeatEntryPointInvalid",
            "vehicle=" + vehicle.id + ":seat=" + seat.id +
                ":entry_point=" + seat.entry_point);
      if (!detail::blank163(seat.exit_point) &&
          !detail::valid_id163(seat.exit_point,
                               kMaxPointLength163))
        return detail::err163(
            "SeatExitPointInvalid",
            "vehicle=" + vehicle.id + ":seat=" + seat.id +
                ":exit_point=" + seat.exit_point);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic163 {
  DiagnosticKind163 kind =
      DiagnosticKind163::ParameterOutOfRange;
  std::string entity;     // vehicle / seat / vehicles
  std::string subject;    // vehicle id (or vehicles)
  std::string reference;  // defect field / seat:field
  std::size_t index = 0;       // vehicle row
  std::size_t sub_index = 0;   // seat row, when relevant
  std::string detail;          // full named line
};

namespace detail {
inline Diagnostic163 make_diagnostic163(
    DiagnosticKind163 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic163 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err163(diagnostic_kind_name163(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain163 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain163> vehicle_domains163(
    const Vehicle163& vehicle) {
  std::vector<ParamDomain163> domains;
  domains.push_back({"power_milli_kw", vehicle.power_milli_kw,
                     kMinPowerMilliKw163,
                     kMaxPowerMilliKw163});
  domains.push_back({"torque_milli_nm",
                     vehicle.torque_milli_nm,
                     kMinTorqueMilliNm163,
                     kMaxTorqueMilliNm163});
  domains.push_back({"top_speed_milli_kmh",
                     vehicle.top_speed_milli_kmh,
                     kMinTopSpeedMilliKmh163,
                     kMaxTopSpeedMilliKmh163});
  domains.push_back({"accel_milli_mps2",
                     vehicle.accel_milli_mps2,
                     kMinAccelMilliMps2163,
                     kMaxAccelMilliMps2163});
  domains.push_back({"mass_milli_kg", vehicle.mass_milli_kg,
                     kMinMassMilliKg163, kMaxMassMilliKg163});
  domains.push_back(
      {"fuel_consumption_milli_l_per_100km",
       vehicle.fuel_consumption_milli_l_per_100km, 0,
       kMaxConsumptionMilli163});
  domains.push_back(
      {"energy_consumption_milli_kwh_per_100km",
       vehicle.energy_consumption_milli_kwh_per_100km, 0,
       kMaxConsumptionMilli163});
  domains.push_back({"fuel_capacity_milli_l",
                     vehicle.fuel_capacity_milli_l, 0,
                     kMaxFuelCapacityMilliL163});
  domains.push_back({"battery_capacity_milli_kwh",
                     vehicle.battery_capacity_milli_kwh, 0,
                     kMaxBatteryMilliKwh163});
  return domains;
}
// First category / powertrain rule the vehicle
// breaks, as field + expectation; empty when it
// agrees. Heal fixes every broken rule at once.
inline std::string category_conflict163(
    const Vehicle163& vehicle, std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  const std::int64_t speed_cap =
      top_speed_cap_milli_kmh163(vehicle.category);
  if (vehicle.top_speed_milli_kmh > speed_cap)
    return conflict(
        "top_speed_milli_kmh",
        "top_speed_milli_kmh=" +
            std::to_string(vehicle.top_speed_milli_kmh) +
            ":category_cap=" + std::to_string(speed_cap));
  const std::int64_t accel_cap =
      accel_cap_milli_mps2163(vehicle.category);
  if (vehicle.accel_milli_mps2 > accel_cap)
    return conflict(
        "accel_milli_mps2",
        "accel_milli_mps2=" +
            std::to_string(vehicle.accel_milli_mps2) +
            ":category_cap=" + std::to_string(accel_cap));
  const bool burns_fuel =
      vehicle.powertrain != Powertrain163::Electric;
  const bool uses_battery =
      vehicle.powertrain == Powertrain163::Electric ||
      vehicle.powertrain == Powertrain163::Hybrid;
  if (burns_fuel &&
      vehicle.fuel_consumption_milli_l_per_100km <= 0)
    return conflict(
        "fuel_consumption_milli_l_per_100km",
        "fuel_consumption_milli_l_per_100km=" +
            std::to_string(
                vehicle.fuel_consumption_milli_l_per_100km) +
            ":expected=>0");
  if (!burns_fuel &&
      vehicle.fuel_consumption_milli_l_per_100km != 0)
    return conflict(
        "fuel_consumption_milli_l_per_100km",
        "fuel_consumption_milli_l_per_100km=" +
            std::to_string(
                vehicle.fuel_consumption_milli_l_per_100km) +
            ":expected=0:electric_burns_no_fuel");
  if (uses_battery &&
      vehicle.energy_consumption_milli_kwh_per_100km <= 0)
    return conflict(
        "energy_consumption_milli_kwh_per_100km",
        "energy_consumption_milli_kwh_per_100km=" +
            std::to_string(
                vehicle
                    .energy_consumption_milli_kwh_per_100km) +
            ":expected=>0");
  if (!uses_battery &&
      vehicle.energy_consumption_milli_kwh_per_100km != 0)
    return conflict(
        "energy_consumption_milli_kwh_per_100km",
        "energy_consumption_milli_kwh_per_100km=" +
            std::to_string(
                vehicle
                    .energy_consumption_milli_kwh_per_100km) +
            ":expected=0:no_battery");
  if (burns_fuel && vehicle.fuel_capacity_milli_l <= 0)
    return conflict(
        "fuel_capacity_milli_l",
        "fuel_capacity_milli_l=" +
            std::to_string(vehicle.fuel_capacity_milli_l) +
            ":expected=>0");
  if (!burns_fuel && vehicle.fuel_capacity_milli_l != 0)
    return conflict(
        "fuel_capacity_milli_l",
        "fuel_capacity_milli_l=" +
            std::to_string(vehicle.fuel_capacity_milli_l) +
            ":expected=0:electric_has_no_tank");
  if (uses_battery &&
      vehicle.battery_capacity_milli_kwh <= 0)
    return conflict(
        "battery_capacity_milli_kwh",
        "battery_capacity_milli_kwh=" +
            std::to_string(vehicle.battery_capacity_milli_kwh) +
            ":expected=>0");
  if (!uses_battery &&
      vehicle.battery_capacity_milli_kwh != 0)
    return conflict(
        "battery_capacity_milli_kwh",
        "battery_capacity_milli_kwh=" +
            std::to_string(vehicle.battery_capacity_milli_kwh) +
            ":expected=0:no_battery");
  field->clear();
  return "";
}
}  // namespace detail

inline std::vector<Diagnostic163> diagnostics163(
    const State163& state) {
  std::vector<Diagnostic163> out;
  if (state.vehicles.size() > state.capacity) {
    out.push_back(detail::make_diagnostic163(
        DiagnosticKind163::CapacityExceeded, "vehicles",
        "vehicles", "capacity", state.vehicles.size(), 0,
        "vehicles=" + std::to_string(state.vehicles.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_vehicles;
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const Vehicle163& vehicle = state.vehicles[i];
    if (!seen_vehicles.insert(vehicle.id).second) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::DuplicateVehicleId, "vehicle",
          vehicle.id, "id", i, 0,
          "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank163(vehicle.name)) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::EmptyVehicleName, "vehicle",
          vehicle.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain163& domain :
         detail::vehicle_domains163(vehicle)) {
      if (domain.value >= domain.lo &&
          domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::ParameterOutOfRange, "vehicle",
          vehicle.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict163(vehicle, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::CategoryConflict, "vehicle",
          vehicle.id, conflict_field, i, 0,
          std::string("category=") +
              category_name163(vehicle.category) +
              ":powertrain=" +
              powertrain_name163(vehicle.powertrain) + ":" +
              conflict));
    }
    const std::int64_t ratio = power_to_mass_milli163(vehicle);
    if (ratio > kMaxPowerToMassMilliKwPerTonne163) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::PowerToMassOverLimit, "vehicle",
          vehicle.id, "power_milli_kw", i, 0,
          "power_to_mass_milli_kw_per_tonne=" +
              std::to_string(ratio) + ":max=" +
              std::to_string(
                  kMaxPowerToMassMilliKwPerTonne163)));
    }
    std::set<std::string> seen_seats;
    for (std::size_t s = 0; s < vehicle.seats.size(); ++s) {
      const Seat163& seat = vehicle.seats[s];
      if (!seen_seats.insert(seat.id).second) {
        out.push_back(detail::make_diagnostic163(
            DiagnosticKind163::DuplicateSeatId, "seat",
            vehicle.id, seat.id + ":id", i, s,
            "seat=" + seat.id + ":row=" + std::to_string(s)));
        continue;  // duplicate seats not re-diagnosed
      }
      if (seat.capacity < 1 ||
          seat.capacity > kMaxSeatCapacity163) {
        out.push_back(detail::make_diagnostic163(
            DiagnosticKind163::SeatCapacityInvalid, "seat",
            vehicle.id, seat.id + ":capacity", i, s,
            "seat=" + seat.id + ":capacity=" +
                std::to_string(seat.capacity) + ":range=1.." +
                std::to_string(kMaxSeatCapacity163)));
      } else if (seat_role_single163(seat.role) &&
                 seat.capacity != 1) {
        out.push_back(detail::make_diagnostic163(
            DiagnosticKind163::SeatConflict, "seat",
            vehicle.id, seat.id + ":capacity", i, s,
            "seat=" + seat.id + ":role=" +
                seat_role_name163(seat.role) + ":capacity=" +
                std::to_string(seat.capacity) +
                ":expected=1:only_passenger_seats_hold_more"));
      }
      if (detail::blank163(seat.entry_point)) {
        out.push_back(detail::make_diagnostic163(
            DiagnosticKind163::MissingEntryPoint, "seat",
            vehicle.id, seat.id + ":entry_point", i, s,
            "seat=" + seat.id + ":entry_point=empty"));
      }
      if (detail::blank163(seat.exit_point)) {
        out.push_back(detail::make_diagnostic163(
            DiagnosticKind163::MissingExitPoint, "seat",
            vehicle.id, seat.id + ":exit_point", i, s,
            "seat=" + seat.id + ":exit_point=empty"));
      }
    }
    const std::size_t drivers = driver_seat_count163(vehicle);
    if (drivers == 0) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::NoDriverSeat, "vehicle",
          vehicle.id, "driver_seat", i, 0,
          "driver_seats=0:expected=1:seats=" +
              std::to_string(vehicle.seats.size())));
    } else if (drivers > 1) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::MultipleDriverSeats, "vehicle",
          vehicle.id, "driver_seat", i, 0,
          "driver_seats=" + std::to_string(drivers) +
              ":expected=1"));
    }
    if (vehicle.seats.size() > state.max_seats_per_vehicle) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::CapacityExceeded, "vehicle",
          vehicle.id, "seats", i, vehicle.seats.size(),
          "seats=" + std::to_string(vehicle.seats.size()) +
              ":max_seats_per_vehicle=" +
              std::to_string(state.max_seats_per_vehicle)));
    }
    const std::int64_t occupants =
        occupant_capacity163(vehicle);
    if (occupants > state.max_occupants_per_vehicle) {
      out.push_back(detail::make_diagnostic163(
          DiagnosticKind163::CapacityExceeded, "vehicle",
          vehicle.id, "occupants", i, 0,
          "occupants=" + std::to_string(occupants) +
              ":max_occupants_per_vehicle=" +
              std::to_string(state.max_occupants_per_vehicle)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count163(
    const State163& state) {
  return diagnostics163(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, power-to-mass over
// limit, any seat defect, driver-seat count,
// authored seat / occupant bound); it is never
// guessed. An empty name does not withhold.
namespace detail {
inline std::string withheld_reason163(
    const State163& state, const std::string& vehicle_id) {
  std::size_t rows = 0;
  for (const Vehicle163& row : state.vehicles)
    if (row.id == vehicle_id) ++rows;
  if (rows > 1) return "DuplicateVehicleId";
  for (const Diagnostic163& diagnostic :
       diagnostics163(state)) {
    if (diagnostic.subject != vehicle_id) continue;
    if (diagnostic.kind ==
        DiagnosticKind163::EmptyVehicleName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind163::DuplicateVehicleId)
      continue;
    return diagnostic_kind_name163(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct VehicleEvaluation163 {
  std::string vehicle_id;
  bool known = false;
  bool withheld = true;
  Category163 category = Category163::Wheeled;
  Powertrain163 powertrain = Powertrain163::Petrol;
  std::int64_t power_to_mass_milli_kw_per_tonne = 0;
  std::int64_t fuel_range_milli_km = 0;
  std::int64_t electric_range_milli_km = 0;
  std::int64_t total_range_milli_km = 0;
  std::size_t seat_count = 0;        // distinct seats
  std::int64_t occupant_capacity = 0;
  std::size_t driver_seats = 0;
  std::string status;  // ok / named withheld reason
};

inline VehicleEvaluation163 evaluate_vehicle163(
    const State163& state, const std::string& vehicle_id) {
  VehicleEvaluation163 evaluation;
  evaluation.vehicle_id = vehicle_id;
  const Vehicle163* vehicle = state.find_vehicle(vehicle_id);
  if (vehicle == nullptr) {
    evaluation.status = detail::err163(
        "EvaluationWithheld",
        "vehicle=" + vehicle_id + ":reason=UnknownVehicle");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = vehicle->category;
  evaluation.powertrain = vehicle->powertrain;
  evaluation.power_to_mass_milli_kw_per_tonne =
      power_to_mass_milli163(*vehicle);
  evaluation.fuel_range_milli_km =
      fuel_range_milli_km163(*vehicle);
  evaluation.electric_range_milli_km =
      electric_range_milli_km163(*vehicle);
  evaluation.total_range_milli_km =
      evaluation.fuel_range_milli_km +
      evaluation.electric_range_milli_km;
  evaluation.seat_count = distinct_seats163(*vehicle).size();
  evaluation.occupant_capacity =
      occupant_capacity163(*vehicle);
  evaluation.driver_seats = driver_seat_count163(*vehicle);
  const std::string reason =
      detail::withheld_reason163(state, vehicle_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err163(
        "EvaluationWithheld",
        "vehicle=" + vehicle_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct VehicleRow163 {
  std::string vehicle_id;
  std::string name;
  std::string category;
  std::string powertrain;
  std::int64_t power_milli_kw = 0;
  std::int64_t top_speed_milli_kmh = 0;
  std::int64_t mass_milli_kg = 0;
  std::int64_t power_to_mass_milli_kw_per_tonne = 0;
  std::int64_t total_range_milli_km = 0;
  std::size_t seat_count = 0;
  std::int64_t occupant_capacity = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<VehicleRow163> vehicle_rows163(
    const State163& state) {
  const std::vector<Diagnostic163> diagnostics =
      diagnostics163(state);
  std::vector<VehicleRow163> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const Vehicle163& vehicle = state.vehicles[i];
    VehicleRow163 row;
    row.vehicle_id = vehicle.id;
    row.name = vehicle.name;
    row.category = category_name163(vehicle.category);
    row.powertrain = powertrain_name163(vehicle.powertrain);
    row.power_milli_kw = vehicle.power_milli_kw;
    row.top_speed_milli_kmh = vehicle.top_speed_milli_kmh;
    row.mass_milli_kg = vehicle.mass_milli_kg;
    row.power_to_mass_milli_kw_per_tonne =
        power_to_mass_milli163(vehicle);
    row.total_range_milli_km =
        fuel_range_milli_km163(vehicle) +
        electric_range_milli_km163(vehicle);
    row.seat_count = distinct_seats163(vehicle).size();
    row.occupant_capacity = occupant_capacity163(vehicle);
    row.status = "ok";
    for (const Diagnostic163& diagnostic : diagnostics) {
      if (diagnostic.subject == vehicle.id &&
          diagnostic.index == i &&
          diagnostic.entity != "vehicles") {
        row.status =
            diagnostic_kind_name163(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(vehicle.id).second && row.status == "ok")
      row.status = "DuplicateVehicleId";
    rows.push_back(row);
  }
  return rows;
}

struct SeatRow163 {
  std::string vehicle_id;
  std::string seat_id;
  std::string role;
  std::int64_t capacity = 0;
  std::string entry_point;
  std::string exit_point;
  std::string status;
};

inline std::vector<SeatRow163> seat_rows163(
    const State163& state) {
  const std::vector<Diagnostic163> diagnostics =
      diagnostics163(state);
  std::vector<SeatRow163> rows;
  std::set<std::string> seen_vehicles;
  for (std::size_t i = 0; i < state.vehicles.size(); ++i) {
    const Vehicle163& vehicle = state.vehicles[i];
    const bool duplicate_vehicle =
        !seen_vehicles.insert(vehicle.id).second;
    for (std::size_t s = 0; s < vehicle.seats.size(); ++s) {
      const Seat163& seat = vehicle.seats[s];
      SeatRow163 row;
      row.vehicle_id = vehicle.id;
      row.seat_id = seat.id;
      row.role = seat_role_name163(seat.role);
      row.capacity = seat.capacity;
      row.entry_point = seat.entry_point;
      row.exit_point = seat.exit_point;
      row.status = duplicate_vehicle ? "DuplicateVehicleId"
                                     : "ok";
      if (!duplicate_vehicle) {
        for (const Diagnostic163& diagnostic : diagnostics) {
          if (diagnostic.entity == "seat" &&
              diagnostic.subject == vehicle.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name163(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary163 {
  std::size_t vehicle_count = 0;
  std::size_t distinct_vehicle_count = 0;
  std::size_t seat_count = 0;  // distinct vehicles/seats
  std::int64_t occupant_capacity = 0;
  // Known contributions of distinct vehicles (a
  // withheld vehicle still contributes its
  // authored numbers here, as in weather162; the
  // per-vehicle evaluation is what withholds).
  std::int64_t total_power_milli_kw = 0;
  std::int64_t mean_top_speed_milli_kmh = 0;
  std::size_t withheld_vehicle_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t vehicle_diag_count = 0;
  std::size_t seat_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary163 summary163(const State163& state) {
  Summary163 summary;
  summary.vehicle_count = state.vehicles.size();
  std::int64_t speed_sum = 0;
  std::set<std::string> seen;
  for (const Vehicle163& vehicle : state.vehicles) {
    if (!seen.insert(vehicle.id).second) continue;
    ++summary.distinct_vehicle_count;
    summary.seat_count += distinct_seats163(vehicle).size();
    summary.occupant_capacity +=
        occupant_capacity163(vehicle);
    summary.total_power_milli_kw += vehicle.power_milli_kw;
    speed_sum += vehicle.top_speed_milli_kmh;
    if (evaluate_vehicle163(state, vehicle.id).withheld)
      ++summary.withheld_vehicle_count;
  }
  if (summary.distinct_vehicle_count > 0)
    summary.mean_top_speed_milli_kmh =
        speed_sum / static_cast<std::int64_t>(
                        summary.distinct_vehicle_count);
  const std::vector<Diagnostic163> diagnostics =
      diagnostics163(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic163& diagnostic : diagnostics) {
    if (diagnostic.kind ==
        DiagnosticKind163::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "seat")
      ++summary.seat_diag_count;
    else
      ++summary.vehicle_diag_count;
  }
  summary.status =
      diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Ten vehicle rows / nine distinct, 25 distinct
// seats, 50 occupants, exactly six diagnostics:
// broken_truck authors zero power
// (ParameterOutOfRange); driverless_buggy has
// only a passenger bench (NoDriverSeat);
// confused_ev is electric yet burns fuel
// (CategoryConflict); crowded_bus authors five
// seats over the authored four-seat bound
// (CapacityExceeded); armored_car gives its
// driver seat capacity two (SeatConflict); a
// duplicate city_car row stands last
// (DuplicateVehicleId). city_car, electric_van,
// tracked_apc and patrol_boat are clean. Known
// total power 1590000 milli kW and mean top
// speed 123333 milli km/h over the nine
// distinct vehicles; six evaluations are
// withheld by name. Healing clamps the power to
// the legal minimum, adds a placeholder driver
// seat, zeroes the electric fuel consumption,
// raises the authored seat bound, sets the
// driver capacity to one and drops the
// duplicate row (all disclosed): summary ok,
// nine vehicles, 26 seats, 50 occupants, total
// power 1590100 milli kW.
inline State163 make_demo_state163() {
  State163 state;
  state.capacity = 64;
  state.max_seats_per_vehicle = 4;
  state.max_occupants_per_vehicle = 16;

  Vehicle163 car = make_vehicle163(
      "city_car", "City car", Category163::Wheeled,
      Powertrain163::Petrol, 110000, 200000, 180000, 3500,
      1200000, 6500, 0, 50000, 0);
  car.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "left_front_door",
      "left_front_door"));
  car.seats.push_back(make_seat163(
      "front_passenger", SeatRole163::Passenger, 1,
      "right_front_door", "right_front_door"));
  car.seats.push_back(make_seat163(
      "rear_bench", SeatRole163::Passenger, 3,
      "left_rear_door", "right_rear_door"));

  Vehicle163 van = make_vehicle163(
      "electric_van", "Electric van", Category163::Wheeled,
      Powertrain163::Electric, 150000, 300000, 160000, 4000,
      2000000, 0, 18000, 0, 60000);
  van.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "left_front_door",
      "left_front_door"));
  van.seats.push_back(make_seat163(
      "cab_bench", SeatRole163::Passenger, 2,
      "right_front_door", "right_front_door"));

  Vehicle163 apc = make_vehicle163(
      "tracked_apc", "Tracked APC", Category163::Tracked,
      Powertrain163::Diesel, 400000, 1500000, 70000, 2000,
      18000000, 45000, 0, 600000, 0);
  apc.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "driver_hatch",
      "driver_hatch"));
  apc.seats.push_back(make_seat163(
      "commander", SeatRole163::Commander, 1,
      "commander_hatch", "commander_hatch"));
  apc.seats.push_back(make_seat163(
      "gunner", SeatRole163::Gunner, 1, "turret_hatch",
      "turret_hatch"));
  apc.seats.push_back(make_seat163(
      "troop_bench", SeatRole163::Passenger, 6, "rear_ramp",
      "rear_ramp"));

  Vehicle163 boat = make_vehicle163(
      "patrol_boat", "Patrol boat", Category163::Boat,
      Powertrain163::Diesel, 300000, 900000, 60000, 1500,
      5000000, 60000, 0, 400000, 0);
  boat.seats.push_back(make_seat163(
      "helm", SeatRole163::Driver, 1, "port_ladder",
      "port_ladder"));
  boat.seats.push_back(make_seat163(
      "gunner", SeatRole163::Gunner, 1, "deck_hatch",
      "deck_hatch"));
  boat.seats.push_back(make_seat163(
      "cabin_bench", SeatRole163::Passenger, 4,
      "cabin_door", "cabin_door"));

  Vehicle163 truck = make_vehicle163(
      "broken_truck", "Broken truck", Category163::Wheeled,
      Powertrain163::Diesel, 0, 800000, 120000, 2500,
      8000000, 25000, 0, 200000, 0);
  truck.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "left_front_door",
      "left_front_door"));
  truck.seats.push_back(make_seat163(
      "mate", SeatRole163::Passenger, 1, "right_front_door",
      "right_front_door"));

  Vehicle163 buggy = make_vehicle163(
      "driverless_buggy", "Driverless buggy",
      Category163::Wheeled, Powertrain163::Petrol, 60000,
      120000, 100000, 3000, 800000, 8000, 0, 30000, 0);
  buggy.seats.push_back(make_seat163(
      "bench", SeatRole163::Passenger, 2, "open_side",
      "open_side"));

  Vehicle163 confused = make_vehicle163(
      "confused_ev", "Confused EV", Category163::Wheeled,
      Powertrain163::Electric, 120000, 250000, 170000, 4500,
      1600000, 5000, 16000, 0, 50000);
  confused.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "left_front_door",
      "left_front_door"));
  confused.seats.push_back(make_seat163(
      "rear_bench", SeatRole163::Passenger, 3,
      "left_rear_door", "right_rear_door"));

  Vehicle163 bus = make_vehicle163(
      "crowded_bus", "Crowded bus", Category163::Wheeled,
      Powertrain163::Diesel, 200000, 800000, 110000, 1800,
      12000000, 30000, 0, 300000, 0);
  bus.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 1, "driver_door",
      "driver_door"));
  bus.seats.push_back(make_seat163(
      "front_row", SeatRole163::Passenger, 1, "front_door",
      "front_door"));
  bus.seats.push_back(make_seat163(
      "bench_a", SeatRole163::Passenger, 4, "front_door",
      "rear_door"));
  bus.seats.push_back(make_seat163(
      "bench_b", SeatRole163::Passenger, 4, "front_door",
      "rear_door"));
  bus.seats.push_back(make_seat163(
      "rear_bench", SeatRole163::Passenger, 4, "rear_door",
      "rear_door"));

  Vehicle163 armored = make_vehicle163(
      "armored_car", "Armored car", Category163::Wheeled,
      Powertrain163::Diesel, 250000, 900000, 140000, 2800,
      6000000, 20000, 0, 150000, 0);
  armored.seats.push_back(make_seat163(
      "driver", SeatRole163::Driver, 2, "driver_hatch",
      "driver_hatch"));
  armored.seats.push_back(make_seat163(
      "gunner", SeatRole163::Gunner, 1, "turret_hatch",
      "turret_hatch"));
  armored.seats.push_back(make_seat163(
      "rear_bench", SeatRole163::Passenger, 2, "rear_door",
      "rear_door"));

  state.vehicles.push_back(car);
  state.vehicles.push_back(van);
  state.vehicles.push_back(apc);
  state.vehicles.push_back(boat);
  state.vehicles.push_back(truck);
  state.vehicles.push_back(buggy);
  state.vehicles.push_back(confused);
  state.vehicles.push_back(bus);
  state.vehicles.push_back(armored);
  state.vehicles.push_back(car);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte163(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text163(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte =
        static_cast<unsigned char>(c);
    if (safe_byte163(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text163(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte163(static_cast<unsigned char>(c)))
        return false;
      decoded += c;
      ++i;
      continue;
    }
    if (i + 2 >= encoded.size()) return false;
    const auto hex_value = [](char h) -> int {
      if (h >= '0' && h <= '9') return h - '0';
      if (h >= 'A' && h <= 'F') return h - 'A' + 10;
      return -1;  // lowercase escape: non-canonical
    };
    const int hi = hex_value(encoded[i + 1]);
    const int lo = hex_value(encoded[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const unsigned char byte =
        static_cast<unsigned char>(hi * 16 + lo);
    if (safe_byte163(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines163(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields163(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= line.size()) {
    const std::size_t space = line.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value163(
    const std::vector<std::string>& fields, std::size_t at,
    const char* key, std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return true;
}
// Canonical unsigned decimal: no sign, no leading
// zeros, bounded digits.
inline bool parse_u64_163(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(c - '0');
  }
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_i64_163(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_163(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag163(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
inline std::string malformed163(const std::string& where) {
  return err163("Malformed", where);
}
inline bool category_from163(const std::string& name,
                             Category163* out) {
  if (name == "wheeled") {
    *out = Category163::Wheeled;
    return true;
  }
  if (name == "tracked") {
    *out = Category163::Tracked;
    return true;
  }
  if (name == "boat") {
    *out = Category163::Boat;
    return true;
  }
  if (name == "aircraft") {
    *out = Category163::Aircraft;
    return true;
  }
  return false;
}
inline bool powertrain_from163(const std::string& name,
                               Powertrain163* out) {
  if (name == "petrol") {
    *out = Powertrain163::Petrol;
    return true;
  }
  if (name == "diesel") {
    *out = Powertrain163::Diesel;
    return true;
  }
  if (name == "electric") {
    *out = Powertrain163::Electric;
    return true;
  }
  if (name == "hybrid") {
    *out = Powertrain163::Hybrid;
    return true;
  }
  return false;
}
inline bool seat_role_from163(const std::string& name,
                              SeatRole163* out) {
  if (name == "driver") {
    *out = SeatRole163::Driver;
    return true;
  }
  if (name == "passenger") {
    *out = SeatRole163::Passenger;
    return true;
  }
  if (name == "gunner") {
    *out = SeatRole163::Gunner;
    return true;
  }
  if (name == "commander") {
    *out = SeatRole163::Commander;
    return true;
  }
  if (name == "loader") {
    *out = SeatRole163::Loader;
    return true;
  }
  return false;
}
inline bool parse_count_line163(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed163(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_163(line.substr(prefix.size()), &parsed)) {
    *error =
        malformed163(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed163(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize163(const State163& state) {
  std::string out = "weftforge-vehicle163 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_seats_per_vehicle=" +
         std::to_string(state.max_seats_per_vehicle);
  out += " max_occupants_per_vehicle=" +
         std::to_string(state.max_occupants_per_vehicle);
  out += "\n";
  out += "vehicles count=" +
         std::to_string(state.vehicles.size()) + "\n";
  for (const Vehicle163& vehicle : state.vehicles) {
    out += "vehicle id=" + vehicle.id;
    out += " name=" + detail::encode_text163(vehicle.name);
    out += " category=";
    out += category_name163(vehicle.category);
    out += " powertrain=";
    out += powertrain_name163(vehicle.powertrain);
    out += " power_milli_kw=" +
           std::to_string(vehicle.power_milli_kw);
    out += " torque_milli_nm=" +
           std::to_string(vehicle.torque_milli_nm);
    out += " top_speed_milli_kmh=" +
           std::to_string(vehicle.top_speed_milli_kmh);
    out += " accel_milli_mps2=" +
           std::to_string(vehicle.accel_milli_mps2);
    out += " mass_milli_kg=" +
           std::to_string(vehicle.mass_milli_kg);
    out += " fuel_consumption_milli_l_per_100km=" +
           std::to_string(
               vehicle.fuel_consumption_milli_l_per_100km);
    out += " energy_consumption_milli_kwh_per_100km=" +
           std::to_string(
               vehicle.energy_consumption_milli_kwh_per_100km);
    out += " fuel_capacity_milli_l=" +
           std::to_string(vehicle.fuel_capacity_milli_l);
    out += " battery_capacity_milli_kwh=" +
           std::to_string(vehicle.battery_capacity_milli_kwh);
    out += " seats=" + std::to_string(vehicle.seats.size());
    out += "\n";
    for (const Seat163& seat : vehicle.seats) {
      out += "seat id=" + seat.id;
      out += " role=";
      out += seat_role_name163(seat.role);
      out += " capacity=" + std::to_string(seat.capacity);
      out += " entry_point=" +
             detail::encode_text163(seat.entry_point);
      out += " exit_point=" +
             detail::encode_text163(seat.exit_point);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// seat defects) round-trip as diagnostics.
inline std::string deserialize163(const std::string& text,
                                  State163* target) {
  if (target == nullptr)
    return detail::err163("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines163(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-vehicle163 1")
    return detail::malformed163("header");
  State163 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields163(next());
    std::string authored;
    std::string capacity;
    std::string max_seats;
    std::string max_occupants;
    if (fields.size() != 5 || fields[0] != "settings" ||
        !detail::field_value163(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value163(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value163(fields, 3,
                                "max_seats_per_vehicle",
                                &max_seats) ||
        !detail::field_value163(fields, 4,
                                "max_occupants_per_vehicle",
                                &max_occupants))
      return detail::malformed163("settings");
    bool authored_only = false;
    if (!detail::parse_flag163(authored, &authored_only))
      return detail::malformed163("settings_authored_only");
    if (!authored_only)
      return detail::err163("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_163(capacity, &parsed) ||
        parsed > kMaxVehicles163)
      return detail::malformed163("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_163(max_seats, &parsed) ||
        parsed > kMaxSeatsPerVehicle163)
      return detail::malformed163("settings_max_seats");
    candidate.max_seats_per_vehicle =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_163(
            max_occupants,
            &candidate.max_occupants_per_vehicle))
      return detail::malformed163("settings_max_occupants");
  }
  std::size_t vehicle_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line163(next(), "vehicles",
                                     kMaxVehicles163,
                                     &vehicle_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < vehicle_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields163(next());
    if (fields.size() != 15 || fields[0] != "vehicle")
      return detail::malformed163("vehicle_shape");
    Vehicle163 vehicle;
    std::string value;
    if (!detail::field_value163(fields, 1, "id", &vehicle.id))
      return detail::malformed163("vehicle_id_field");
    if (!detail::field_value163(fields, 2, "name", &value) ||
        !detail::decode_text163(value, &vehicle.name))
      return detail::malformed163("vehicle_name_escape");
    if (!detail::field_value163(fields, 3, "category",
                                &value) ||
        !detail::category_from163(value, &vehicle.category))
      return detail::malformed163("vehicle_category");
    if (!detail::field_value163(fields, 4, "powertrain",
                                &value) ||
        !detail::powertrain_from163(value,
                                    &vehicle.powertrain))
      return detail::malformed163("vehicle_powertrain");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value163(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_163(value, out);
    };
    if (!number(5, "power_milli_kw", &vehicle.power_milli_kw))
      return detail::malformed163("vehicle_power");
    if (!number(6, "torque_milli_nm",
                &vehicle.torque_milli_nm))
      return detail::malformed163("vehicle_torque");
    if (!number(7, "top_speed_milli_kmh",
                &vehicle.top_speed_milli_kmh))
      return detail::malformed163("vehicle_top_speed");
    if (!number(8, "accel_milli_mps2",
                &vehicle.accel_milli_mps2))
      return detail::malformed163("vehicle_accel");
    if (!number(9, "mass_milli_kg", &vehicle.mass_milli_kg))
      return detail::malformed163("vehicle_mass");
    if (!number(10, "fuel_consumption_milli_l_per_100km",
                &vehicle.fuel_consumption_milli_l_per_100km))
      return detail::malformed163("vehicle_fuel_consumption");
    if (!number(11, "energy_consumption_milli_kwh_per_100km",
                &vehicle
                     .energy_consumption_milli_kwh_per_100km))
      return detail::malformed163("vehicle_energy_consumption");
    if (!number(12, "fuel_capacity_milli_l",
                &vehicle.fuel_capacity_milli_l))
      return detail::malformed163("vehicle_fuel_capacity");
    if (!number(13, "battery_capacity_milli_kwh",
                &vehicle.battery_capacity_milli_kwh))
      return detail::malformed163("vehicle_battery_capacity");
    std::uint64_t seat_count = 0;
    if (!detail::field_value163(fields, 14, "seats", &value) ||
        !detail::parse_u64_163(value, &seat_count) ||
        seat_count > kMaxSeatsPerVehicle163)
      return detail::malformed163("vehicle_seats_count");
    for (std::uint64_t s = 0; s < seat_count; ++s) {
      const std::vector<std::string> seat_fields =
          detail::split_fields163(next());
      if (seat_fields.size() != 6 || seat_fields[0] != "seat")
        return detail::malformed163("seat_shape");
      Seat163 seat;
      if (!detail::field_value163(seat_fields, 1, "id",
                                  &seat.id))
        return detail::malformed163("seat_id_field");
      if (!detail::field_value163(seat_fields, 2, "role",
                                  &value) ||
          !detail::seat_role_from163(value, &seat.role))
        return detail::malformed163("seat_role");
      if (!detail::field_value163(seat_fields, 3, "capacity",
                                  &value) ||
          !detail::parse_i64_163(value, &seat.capacity))
        return detail::malformed163("seat_capacity");
      if (!detail::field_value163(seat_fields, 4,
                                  "entry_point", &value) ||
          !detail::decode_text163(value, &seat.entry_point))
        return detail::malformed163("seat_entry_point_escape");
      if (!detail::field_value163(seat_fields, 5,
                                  "exit_point", &value) ||
          !detail::decode_text163(value, &seat.exit_point))
        return detail::malformed163("seat_exit_point_escape");
      vehicle.seats.push_back(seat);
    }
    candidate.vehicles.push_back(vehicle);
  }
  if (next() != "end")
    return detail::malformed163("missing_end");
  if (at != lines.size())
    return detail::malformed163("trailing");
  const std::string error = validate_state163(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity163(
    const Diagnostic163& diagnostic) {
  return std::string(
             diagnostic_kind_name163(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit163(State163* state,
                             State163 candidate) {
  const std::string error = validate_state163(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic163& diagnostic :
       diagnostics163(*state))
    ++before[diagnostic_identity163(diagnostic)];
  for (const Diagnostic163& diagnostic :
       diagnostics163(candidate)) {
    const std::string identity =
        diagnostic_identity163(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err163("EditCreatesDiagnostic",
                    diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Vehicle163* mutable_vehicle163(State163* state,
                                      const std::string& id) {
  for (Vehicle163& vehicle : state->vehicles)
    if (vehicle.id == id) return &vehicle;
  return nullptr;
}
inline Seat163* mutable_seat163(Vehicle163* vehicle,
                                const std::string& seat_id) {
  for (Seat163& seat : vehicle->seats)
    if (seat.id == seat_id) return &seat;
  return nullptr;
}
inline std::string vehicle_unknown163(const std::string& id) {
  return err163("VehicleUnknown", "vehicle=" + id);
}
inline std::string seat_unknown163(const std::string& id,
                                   const std::string& seat_id) {
  return err163("SeatUnknown",
                "vehicle=" + id + ":seat=" + seat_id);
}
}  // namespace detail

inline std::string add_vehicle163(
    State163* state, const Vehicle163& vehicle) {
  if (state == nullptr)
    return detail::err163("NullTarget", "add_vehicle");
  State163 candidate = *state;
  candidate.vehicles.push_back(vehicle);
  return detail::commit163(state, std::move(candidate));
}

inline std::string remove_vehicle163(State163* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err163("NullTarget", "remove_vehicle");
  if (state->find_vehicle(id) == nullptr)
    return detail::vehicle_unknown163(id);
  State163 candidate = *state;
  candidate.vehicles.erase(
      std::remove_if(candidate.vehicles.begin(),
                     candidate.vehicles.end(),
                     [&id](const Vehicle163& vehicle) {
                       return vehicle.id == id;
                     }),
      candidate.vehicles.end());
  return detail::commit163(state, std::move(candidate));
}

inline std::string rename_vehicle_id163(
    State163* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err163("NullTarget", "rename_vehicle_id");
  if (state->find_vehicle(id) == nullptr)
    return detail::vehicle_unknown163(id);
  State163 candidate = *state;
  for (Vehicle163& vehicle : candidate.vehicles)
    if (vehicle.id == id) vehicle.id = new_id;
  return detail::commit163(state, std::move(candidate));
}

inline std::string set_vehicle_name163(
    State163* state, const std::string& id,
    const std::string& name) {
  if (state == nullptr)
    return detail::err163("NullTarget", "set_vehicle_name");
  if (state->find_vehicle(id) == nullptr)
    return detail::vehicle_unknown163(id);
  State163 candidate = *state;
  detail::mutable_vehicle163(&candidate, id)->name = name;
  return detail::commit163(state, std::move(candidate));
}

// Author category, powertrain and every power
// parameter in one transaction, so moving
// between categories / powertrains never creates
// an intermediate diagnostic.
inline std::string set_vehicle_params163(
    State163* state, const std::string& id,
    Category163 category, Powertrain163 powertrain,
    std::int64_t power_milli_kw,
    std::int64_t torque_milli_nm,
    std::int64_t top_speed_milli_kmh,
    std::int64_t accel_milli_mps2,
    std::int64_t mass_milli_kg,
    std::int64_t fuel_consumption_milli_l_per_100km,
    std::int64_t energy_consumption_milli_kwh_per_100km,
    std::int64_t fuel_capacity_milli_l,
    std::int64_t battery_capacity_milli_kwh) {
  if (state == nullptr)
    return detail::err163("NullTarget", "set_vehicle_params");
  if (state->find_vehicle(id) == nullptr)
    return detail::vehicle_unknown163(id);
  State163 candidate = *state;
  Vehicle163* vehicle =
      detail::mutable_vehicle163(&candidate, id);
  vehicle->category = category;
  vehicle->powertrain = powertrain;
  vehicle->power_milli_kw = power_milli_kw;
  vehicle->torque_milli_nm = torque_milli_nm;
  vehicle->top_speed_milli_kmh = top_speed_milli_kmh;
  vehicle->accel_milli_mps2 = accel_milli_mps2;
  vehicle->mass_milli_kg = mass_milli_kg;
  vehicle->fuel_consumption_milli_l_per_100km =
      fuel_consumption_milli_l_per_100km;
  vehicle->energy_consumption_milli_kwh_per_100km =
      energy_consumption_milli_kwh_per_100km;
  vehicle->fuel_capacity_milli_l = fuel_capacity_milli_l;
  vehicle->battery_capacity_milli_kwh =
      battery_capacity_milli_kwh;
  return detail::commit163(state, std::move(candidate));
}

inline std::string add_seat163(State163* state,
                               const std::string& id,
                               const Seat163& seat) {
  if (state == nullptr)
    return detail::err163("NullTarget", "add_seat");
  if (state->find_vehicle(id) == nullptr)
    return detail::vehicle_unknown163(id);
  State163 candidate = *state;
  detail::mutable_vehicle163(&candidate, id)
      ->seats.push_back(seat);
  return detail::commit163(state, std::move(candidate));
}

inline std::string remove_seat163(State163* state,
                                  const std::string& id,
                                  const std::string& seat_id) {
  if (state == nullptr)
    return detail::err163("NullTarget", "remove_seat");
  const Vehicle163* vehicle = state->find_vehicle(id);
  if (vehicle == nullptr)
    return detail::vehicle_unknown163(id);
  if (vehicle->find_seat(seat_id) == nullptr)
    return detail::seat_unknown163(id, seat_id);
  State163 candidate = *state;
  Vehicle163* target =
      detail::mutable_vehicle163(&candidate, id);
  target->seats.erase(
      std::remove_if(target->seats.begin(),
                     target->seats.end(),
                     [&seat_id](const Seat163& seat) {
                       return seat.id == seat_id;
                     }),
      target->seats.end());
  return detail::commit163(state, std::move(candidate));
}

inline std::string rename_seat_id163(
    State163* state, const std::string& id,
    const std::string& seat_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err163("NullTarget", "rename_seat_id");
  const Vehicle163* vehicle = state->find_vehicle(id);
  if (vehicle == nullptr)
    return detail::vehicle_unknown163(id);
  if (vehicle->find_seat(seat_id) == nullptr)
    return detail::seat_unknown163(id, seat_id);
  State163 candidate = *state;
  Vehicle163* target =
      detail::mutable_vehicle163(&candidate, id);
  for (Seat163& seat : target->seats)
    if (seat.id == seat_id) seat.id = new_id;
  return detail::commit163(state, std::move(candidate));
}

// Author one seat whole, so role, capacity and
// entry / exit points move together with no
// intermediate diagnostic.
inline std::string set_seat163(State163* state,
                               const std::string& id,
                               const Seat163& seat) {
  if (state == nullptr)
    return detail::err163("NullTarget", "set_seat");
  const Vehicle163* vehicle = state->find_vehicle(id);
  if (vehicle == nullptr)
    return detail::vehicle_unknown163(id);
  if (vehicle->find_seat(seat.id) == nullptr)
    return detail::seat_unknown163(id, seat.id);
  State163 candidate = *state;
  Vehicle163* target =
      detail::mutable_vehicle163(&candidate, id);
  *detail::mutable_seat163(target, seat.id) = seat;
  return detail::commit163(state, std::move(candidate));
}

inline std::string swap_seats163(State163* state,
                                 const std::string& id,
                                 std::size_t first,
                                 std::size_t second) {
  if (state == nullptr)
    return detail::err163("NullTarget", "swap_seats");
  const Vehicle163* vehicle = state->find_vehicle(id);
  if (vehicle == nullptr)
    return detail::vehicle_unknown163(id);
  if (first >= vehicle->seats.size() ||
      second >= vehicle->seats.size())
    return detail::err163(
        "SeatUnknown",
        "vehicle=" + id + ":seat=" + std::to_string(first) +
            ":seat=" + std::to_string(second));
  State163 candidate = *state;
  Vehicle163* target =
      detail::mutable_vehicle163(&candidate, id);
  std::swap(target->seats[first], target->seats[second]);
  return detail::commit163(state, std::move(candidate));
}

inline std::string set_capacity163(State163* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err163("NullTarget", "set_capacity");
  State163 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit163(state, std::move(candidate));
}

inline std::string set_limits163(
    State163* state, std::size_t capacity,
    std::size_t max_seats_per_vehicle,
    std::int64_t max_occupants_per_vehicle) {
  if (state == nullptr)
    return detail::err163("NullTarget", "set_limits");
  State163 candidate = *state;
  candidate.capacity = capacity;
  candidate.max_seats_per_vehicle = max_seats_per_vehicle;
  candidate.max_occupants_per_vehicle =
      max_occupants_per_vehicle;
  return detail::commit163(state, std::move(candidate));
}

inline std::string load_demo163(State163* state) {
  if (state == nullptr)
    return detail::err163("NullTarget", "load_demo");
  State163 candidate = make_demo_state163();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear163(State163* state) {
  if (state == nullptr)
    return detail::err163("NullTarget", "clear");
  State163 candidate;
  candidate.capacity = state->capacity;
  candidate.max_seats_per_vehicle =
      state->max_seats_per_vehicle;
  candidate.max_occupants_per_vehicle =
      state->max_occupants_per_vehicle;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic; the candidate must
// strictly reduce the diagnostic count or it is
// refused byte-identical. Placeholder names,
// clamped parameters, category / powertrain
// fixes, placeholder driver seats, demoted
// extra drivers, named entry / exit points and
// raised limits are authored and disclosed
// through the healed line: an out-of-range
// parameter is clamped to its legal bound
// (disclosed, never silent).
namespace detail {
inline std::int64_t* vehicle_field163(
    Vehicle163* vehicle, const std::string& field) {
  if (field == "power_milli_kw")
    return &vehicle->power_milli_kw;
  if (field == "torque_milli_nm")
    return &vehicle->torque_milli_nm;
  if (field == "top_speed_milli_kmh")
    return &vehicle->top_speed_milli_kmh;
  if (field == "accel_milli_mps2")
    return &vehicle->accel_milli_mps2;
  if (field == "mass_milli_kg")
    return &vehicle->mass_milli_kg;
  if (field == "fuel_consumption_milli_l_per_100km")
    return &vehicle->fuel_consumption_milli_l_per_100km;
  if (field == "energy_consumption_milli_kwh_per_100km")
    return &vehicle->energy_consumption_milli_kwh_per_100km;
  if (field == "fuel_capacity_milli_l")
    return &vehicle->fuel_capacity_milli_l;
  if (field == "battery_capacity_milli_kwh")
    return &vehicle->battery_capacity_milli_kwh;
  return nullptr;
}
}  // namespace detail

inline std::string heal_first163(State163* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err163("NullTarget", "heal_first");
  const std::vector<Diagnostic163> diagnostics =
      diagnostics163(*state);
  if (diagnostics.empty())
    return detail::err163("NoDiagnostic", "heal_first");
  const Diagnostic163 first = diagnostics.front();
  State163 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind163::CapacityExceeded: {
      if (first.subject == "vehicles") {
        candidate.capacity = candidate.vehicles.size();
        action = "raised authored vehicle capacity to " +
                 std::to_string(candidate.capacity);
      } else if (first.index < candidate.vehicles.size() &&
                 first.reference == "seats") {
        candidate.max_seats_per_vehicle =
            candidate.vehicles[first.index].seats.size();
        action = "raised authored max seats per vehicle to " +
                 std::to_string(
                     candidate.max_seats_per_vehicle);
      } else if (first.index < candidate.vehicles.size()) {
        candidate.max_occupants_per_vehicle =
            occupant_capacity163(
                candidate.vehicles[first.index]);
        action =
            "raised authored max occupants per vehicle to " +
            std::to_string(
                candidate.max_occupants_per_vehicle);
      }
      if (!action.empty()) action += " (disclosed)";
      break;
    }
    case DiagnosticKind163::DuplicateVehicleId: {
      if (first.index >= candidate.vehicles.size()) break;
      candidate.vehicles.erase(
          candidate.vehicles.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      action = "dropped duplicate vehicle row " +
               first.subject +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind163::EmptyVehicleName: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      vehicle.name = vehicle.id;
      action = "authored placeholder vehicle name " +
               vehicle.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind163::ParameterOutOfRange: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      std::int64_t* field =
          detail::vehicle_field163(&vehicle, first.reference);
      if (field == nullptr) break;
      const bool ratio_before =
          power_to_mass_milli163(vehicle) >
          kMaxPowerToMassMilliKwPerTonne163;
      for (const detail::ParamDomain163& domain :
           detail::vehicle_domains163(vehicle)) {
        if (first.reference != domain.field) continue;
        action = "clamped " + first.reference + " from " +
                 std::to_string(*field) + " to legal bound " +
                 std::to_string(detail::clamp163(
                     *field, domain.lo, domain.hi)) +
                 " in " + vehicle.id + " (disclosed clamp)";
        *field = detail::clamp163(*field, domain.lo, domain.hi);
      }
      // Clamping mass up from zero can surface a
      // power-to-mass defect that was not there;
      // author the power down in the same heal so
      // no new diagnostic replaces the healed one.
      if (!ratio_before &&
          power_to_mass_milli163(vehicle) >
              kMaxPowerToMassMilliKwPerTonne163) {
        vehicle.power_milli_kw =
            vehicle.mass_milli_kg * 3 / 2;
        action +=
            " and authored power_milli_kw " +
            std::to_string(vehicle.power_milli_kw) +
            " at the power-to-mass cap (disclosed "
            "placeholder)";
      }
      break;
    }
    case DiagnosticKind163::CategoryConflict: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      // Author placeholders for every category /
      // powertrain rule the vehicle breaks, in one
      // heal, so fixing the first named rule never
      // surfaces the second as a replacement.
      std::string fixes;
      const auto fix = [&fixes](const char* field,
                                std::int64_t* target,
                                std::int64_t placeholder) {
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(field) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      const std::int64_t speed_cap =
          top_speed_cap_milli_kmh163(vehicle.category);
      if (vehicle.top_speed_milli_kmh > speed_cap)
        fix("top_speed_milli_kmh",
            &vehicle.top_speed_milli_kmh, speed_cap);
      const std::int64_t accel_cap =
          accel_cap_milli_mps2163(vehicle.category);
      if (vehicle.accel_milli_mps2 > accel_cap)
        fix("accel_milli_mps2", &vehicle.accel_milli_mps2,
            accel_cap);
      const bool burns_fuel =
          vehicle.powertrain != Powertrain163::Electric;
      const bool uses_battery =
          vehicle.powertrain == Powertrain163::Electric ||
          vehicle.powertrain == Powertrain163::Hybrid;
      if (burns_fuel &&
          vehicle.fuel_consumption_milli_l_per_100km <= 0)
        fix("fuel_consumption_milli_l_per_100km",
            &vehicle.fuel_consumption_milli_l_per_100km, 5000);
      if (!burns_fuel &&
          vehicle.fuel_consumption_milli_l_per_100km != 0)
        fix("fuel_consumption_milli_l_per_100km",
            &vehicle.fuel_consumption_milli_l_per_100km, 0);
      if (uses_battery &&
          vehicle.energy_consumption_milli_kwh_per_100km <= 0)
        fix("energy_consumption_milli_kwh_per_100km",
            &vehicle.energy_consumption_milli_kwh_per_100km,
            15000);
      if (!uses_battery &&
          vehicle.energy_consumption_milli_kwh_per_100km != 0)
        fix("energy_consumption_milli_kwh_per_100km",
            &vehicle.energy_consumption_milli_kwh_per_100km, 0);
      if (burns_fuel && vehicle.fuel_capacity_milli_l <= 0)
        fix("fuel_capacity_milli_l",
            &vehicle.fuel_capacity_milli_l, 50000);
      if (!burns_fuel && vehicle.fuel_capacity_milli_l != 0)
        fix("fuel_capacity_milli_l",
            &vehicle.fuel_capacity_milli_l, 0);
      if (uses_battery &&
          vehicle.battery_capacity_milli_kwh <= 0)
        fix("battery_capacity_milli_kwh",
            &vehicle.battery_capacity_milli_kwh, 40000);
      if (!uses_battery &&
          vehicle.battery_capacity_milli_kwh != 0)
        fix("battery_capacity_milli_kwh",
            &vehicle.battery_capacity_milli_kwh, 0);
      if (fixes.empty()) break;
      action = "authored placeholder " + fixes + " for " +
               std::string(category_name163(vehicle.category)) +
               "/" +
               powertrain_name163(vehicle.powertrain) +
               " vehicle " + vehicle.id +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind163::PowerToMassOverLimit: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      const std::int64_t placeholder =
          vehicle.mass_milli_kg * 3 / 2;
      action = "authored placeholder power_milli_kw " +
               std::to_string(placeholder) + " for " +
               vehicle.id + " (was " +
               std::to_string(vehicle.power_milli_kw) +
               ", at the 1500 kW/t cap, disclosed "
               "placeholder)";
      vehicle.power_milli_kw = placeholder;
      break;
    }
    case DiagnosticKind163::DuplicateSeatId: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      if (first.sub_index >= vehicle.seats.size()) break;
      const std::string seat_id =
          vehicle.seats[first.sub_index].id;
      vehicle.seats.erase(
          vehicle.seats.begin() +
          static_cast<std::ptrdiff_t>(first.sub_index));
      action = "dropped duplicate seat row " + seat_id +
               " in " + vehicle.id +
               " (first row kept, disclosed removal)";
      break;
    }
    case DiagnosticKind163::SeatCapacityInvalid:
    case DiagnosticKind163::SeatConflict: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      if (first.sub_index >= vehicle.seats.size()) break;
      Seat163& seat = vehicle.seats[first.sub_index];
      // Crew roles heal straight to one occupant so
      // clamping never surfaces a seat conflict.
      const std::int64_t placeholder =
          seat_role_single163(seat.role)
              ? 1
              : detail::clamp163(seat.capacity, 1,
                                 kMaxSeatCapacity163);
      action = "authored placeholder capacity " +
               std::to_string(placeholder) + " for seat " +
               seat.id + " in " + vehicle.id + " (was " +
               std::to_string(seat.capacity) +
               ", disclosed placeholder)";
      seat.capacity = placeholder;
      break;
    }
    case DiagnosticKind163::MissingEntryPoint:
    case DiagnosticKind163::MissingExitPoint: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      if (first.sub_index >= vehicle.seats.size()) break;
      Seat163& seat = vehicle.seats[first.sub_index];
      const bool entry =
          first.kind == DiagnosticKind163::MissingEntryPoint;
      std::string& point =
          entry ? seat.entry_point : seat.exit_point;
      point = seat.id + (entry ? "_entry" : "_exit");
      action = std::string("authored placeholder ") +
               (entry ? "entry_point " : "exit_point ") +
               point + " for seat " + seat.id + " in " +
               vehicle.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind163::NoDriverSeat: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      std::string seat_id = "driver";
      for (int n = 2; vehicle.find_seat(seat_id) != nullptr;
           ++n)
        seat_id = "driver_" + std::to_string(n);
      vehicle.seats.push_back(make_seat163(
          seat_id, SeatRole163::Driver, 1, "driver_door",
          "driver_door"));
      action = "added placeholder driver seat " + seat_id +
               " to " + vehicle.id +
               " (disclosed placeholder)";
      // Raising authored bounds in the same heal
      // keeps the placeholder seat from surfacing
      // a capacity diagnostic in its place.
      if (vehicle.seats.size() >
          candidate.max_seats_per_vehicle) {
        candidate.max_seats_per_vehicle = vehicle.seats.size();
        action +=
            " and raised authored max seats per vehicle "
            "to " +
            std::to_string(candidate.max_seats_per_vehicle) +
            " (disclosed)";
      }
      if (occupant_capacity163(vehicle) >
          candidate.max_occupants_per_vehicle) {
        candidate.max_occupants_per_vehicle =
            occupant_capacity163(vehicle);
        action +=
            " and raised authored max occupants per "
            "vehicle to " +
            std::to_string(
                candidate.max_occupants_per_vehicle) +
            " (disclosed)";
      }
      break;
    }
    case DiagnosticKind163::MultipleDriverSeats: {
      if (first.index >= candidate.vehicles.size()) break;
      Vehicle163& vehicle = candidate.vehicles[first.index];
      std::string demoted;
      bool kept_driver = false;
      std::set<std::string> seen;
      for (Seat163& seat : vehicle.seats) {
        if (!seen.insert(seat.id).second) continue;
        if (seat.role != SeatRole163::Driver) continue;
        if (!kept_driver) {
          kept_driver = true;
          continue;
        }
        seat.role = SeatRole163::Passenger;
        if (!demoted.empty()) demoted += ", ";
        demoted += seat.id;
      }
      if (demoted.empty()) break;
      action = "demoted extra driver seat(s) " + demoted +
               " to passenger in " + vehicle.id +
               " (first driver kept, disclosed "
               "placeholder)";
      break;
    }
  }
  if (action.empty())
    return detail::err163("HealRefused", first.detail);
  const std::string error = validate_state163(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count163(candidate) >= diagnostics.size())
    return detail::err163(
        "HealNotReducing",
        first.detail + ":before=" +
            std::to_string(diagnostics.size()) + ":after=" +
            std::to_string(diagnostic_count163(candidate)));
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(
                  diagnostic_kind_name163(first.kind)) +
              ": " + action;
  return "";
}

// ---- Honest-gap claims -----------------------------
inline std::string claim_runtime_vehicle163() {
  return detail::err163(
      "RuntimeVehicleNotDone",
      "authored_data_only:no_driving_or_physics_simulated:"
      "no_fuel_burned:no_occupant_seated:no_world_touched");
}
inline std::string claim_persistence163() {
  return detail::err163(
      "PersistenceNotDone",
      "serialize163=canonical_in_memory_text:not_a_saved_"
      "format");
}
inline std::string claim_real_window163() {
  return detail::err163(
      "RealWindowNotVerified",
      "headless_imgui_only:real_click=NOT_VERIFIED:gpu="
      "NOT_VERIFIED");
}

inline std::string describe163(const State163& state) {
  const Summary163 summary = summary163(state);
  std::string out = "vehicle163";
  out += " vehicles=" + std::to_string(summary.vehicle_count);
  out += " distinct_vehicles=" +
         std::to_string(summary.distinct_vehicle_count);
  out += " seats=" + std::to_string(summary.seat_count);
  out += " occupants=" +
         std::to_string(summary.occupant_capacity);
  out += " total_power_milli_kw=" +
         std::to_string(summary.total_power_milli_kw);
  out += " mean_top_speed_milli_kmh=" +
         std::to_string(summary.mean_top_speed_milli_kmh);
  out += " withheld_vehicles=" +
         std::to_string(summary.withheld_vehicle_count);
  out += " diagnostics=" +
         std::to_string(summary.diagnostic_count);
  out += " summary=" + summary.status;
  out += " capacity=" + std::to_string(state.capacity);
  out += " authored_only=";
  out += state.authored_only ? "true" : "false";
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " runtime_vehicle=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
struct Probe163 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t vehicle_count = 0;
  std::size_t seat_count = 0;
  std::int64_t occupant_capacity = 0;
  std::int64_t total_power_milli_kw = 0;
  std::int64_t mean_top_speed_milli_kmh = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  Summary163 summary;
  std::vector<VehicleRow163> vehicle_rows;
  std::vector<SeatRow163> seat_rows;
  std::vector<Diagnostic163> diagnostics;
};

struct SectionResult163 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t vehicle_rows_shown = 0;
  std::size_t seat_rows_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t power_bars_shown = 0;
  std::size_t seat_strips_shown = 0;
};

namespace detail {
inline void apply_edit163(State163* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline void status_text163(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "%s", status.c_str());
  } else {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", status.c_str());
    ImGui::PopStyleColor();
  }
}
inline std::string unique_vehicle_id163(
    const State163& state, const std::string& stem) {
  for (int n = 1;; ++n) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%s_%02d", stem.c_str(),
                  n);
    if (state.find_vehicle(buf) == nullptr) return buf;
  }
}
}  // namespace detail

inline SectionResult163 render_section163(
    State163* state, Probe163* probe = nullptr) {
  SectionResult163 result;
  Probe163 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe163();
  if (state == nullptr) {
    result.error =
        detail::err163("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Vehicle definitions / power & seats (163)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Vehicle definitions / power & seats (163)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Vehicle below vehicle64; "
      "authored_only, runtime vehicle NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##163"))
    detail::apply_edit163(
        state, load_demo163(state),
        "loaded authored demo (10 vehicle rows, 9 distinct, "
        "25 seats, 50 occupants, 6 named diagnostics; "
        "authored data only, nothing is simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##163"))
    detail::apply_edit163(
        state, clear163(state),
        "cleared to no vehicle definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##163")) {
    std::string healed;
    const std::string error = heal_first163(state, &healed);
    detail::apply_edit163(
        state, error,
        "healed " + healed +
            " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Vehicle##163")) {
    const std::string id =
        detail::unique_vehicle_id163(*state, "vehicle");
    Vehicle163 vehicle = make_vehicle163(
        id, id, Category163::Wheeled, Powertrain163::Petrol,
        110000, 200000, 180000, 3500, 1200000, 6500, 0,
        50000, 0);
    vehicle.seats.push_back(make_seat163(
        "driver", SeatRole163::Driver, 1, "left_front_door",
        "left_front_door"));
    vehicle.seats.push_back(make_seat163(
        "rear_bench", SeatRole163::Passenger, 3,
        "left_rear_door", "right_rear_door"));
    detail::apply_edit163(
        state, add_vehicle163(state, vehicle),
        "added wheeled petrol vehicle " + id +
            " (driver + rear bench seats)");
  }

  const std::vector<VehicleRow163> vehicle_rows =
      vehicle_rows163(*state);
  const std::vector<SeatRow163> seat_rows =
      seat_rows163(*state);
  const std::vector<Diagnostic163> diagnostics =
      diagnostics163(*state);
  const Summary163 summary = summary163(*state);
  probe->vehicle_rows = vehicle_rows;
  probe->seat_rows = seat_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->vehicle_count = summary.vehicle_count;
  probe->seat_count = summary.seat_count;
  probe->occupant_capacity = summary.occupant_capacity;
  probe->total_power_milli_kw = summary.total_power_milli_kw;
  probe->mean_top_speed_milli_kmh =
      summary.mean_top_speed_milli_kmh;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu vehicle definitions (%zu distinct, known total "
      "power %lld milli kW, mean top speed %lld milli "
      "km/h, %zu withheld), %zu seats, %lld occupants, "
      "capacity %zu, %zu diagnostics (%zu vehicle, %zu "
      "seat, %zu capacity), summary %s",
      summary.vehicle_count, summary.distinct_vehicle_count,
      static_cast<long long>(summary.total_power_milli_kw),
      static_cast<long long>(
          summary.mean_top_speed_milli_kmh),
      summary.withheld_vehicle_count, summary.seat_count,
      static_cast<long long>(summary.occupant_capacity),
      state->capacity, summary.diagnostic_count,
      summary.vehicle_diag_count, summary.seat_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Power bars: power-to-mass per authored vehicle
  // row scaled to the 1500 kW/t cap, range as a
  // marker scaled to 2000 km. Withheld rows are
  // grey and named, never shown as a value.
  if (!state->vehicles.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->vehicles.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##vehicle163_power", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "vehicle (category/powertrain, power, "
                    "top speed)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "power-to-mass milli kW/t (marker: "
                    "range)");
      const ImU32 category_colors[4] = {
          IM_COL32(80, 140, 240, 255),
          IM_COL32(120, 170, 90, 255),
          IM_COL32(70, 190, 200, 255),
          IM_COL32(250, 210, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->vehicles.size();
           ++i) {
        const Vehicle163& vehicle = state->vehicles[i];
        const bool duplicate = !seen.insert(vehicle.id).second;
        const VehicleEvaluation163 evaluation =
            evaluate_vehicle163(*state, vehicle.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s/%s, power %lld, top %lld)",
            vehicle.id.c_str(),
            category_name163(vehicle.category),
            powertrain_name163(vehicle.powertrain),
            static_cast<long long>(vehicle.power_milli_kw),
            static_cast<long long>(
                vehicle.top_speed_milli_kmh));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w,
                             y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(
                  evaluation
                      .power_to_mass_milli_kw_per_tonne) /
              static_cast<float>(
                  kMaxPowerToMassMilliKwPerTonne163);
          const int color_index =
              static_cast<int>(vehicle.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              category_colors[color_index]);
          const float range_fraction = std::min(
              1.0f,
              static_cast<float>(
                  evaluation.total_range_milli_km) /
                  2000000.0f);
          const float range_x = bar_x + bar_w * range_fraction;
          draw->AddLine(ImVec2(range_x, bar_min.y),
                        ImVec2(range_x, bar_max.y),
                        IM_COL32(120, 200, 240, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateVehicleId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else {
          note_text =
              std::to_string(
                  evaluation
                      .power_to_mass_milli_kw_per_tonne) +
              " milli kW/t, range " +
              std::to_string(evaluation.total_range_milli_km) +
              " milli km, " +
              std::to_string(evaluation.occupant_capacity) +
              " occupants";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.power_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Power bars: authored rows only; withheld "
        "vehicles are grey and named, nothing is "
        "simulated.");
  }

  // Seat strips: one block per distinct seat,
  // width by occupant capacity, coloured by role.
  // Withheld vehicles are grey and named.
  if (!state->vehicles.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->vehicles.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##vehicle163_seats", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f, ImGui::GetContentRegionAvail().x - label_w -
                     500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "vehicle (seats, occupants, drivers)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "seat blocks by role, width = occupant "
                    "capacity");
      const ImU32 role_colors[5] = {
          IM_COL32(250, 210, 90, 255),
          IM_COL32(80, 140, 240, 255),
          IM_COL32(220, 90, 90, 255),
          IM_COL32(160, 90, 220, 255),
          IM_COL32(120, 200, 190, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->vehicles.size();
           ++i) {
        const Vehicle163& vehicle = state->vehicles[i];
        const bool duplicate = !seen.insert(vehicle.id).second;
        const VehicleEvaluation163 evaluation =
            evaluate_vehicle163(*state, vehicle.id);
        const float y =
            origin.y + 26.0f +
            strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu seats, %lld occupants, %zu drivers)",
            vehicle.id.c_str(), evaluation.seat_count,
            static_cast<long long>(
                evaluation.occupant_capacity),
            evaluation.driver_seats);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w,
                              y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.occupant_capacity > 0) {
          float cursor = plot_x;
          for (const Seat163* seat :
               distinct_seats163(vehicle)) {
            const float block_w =
                plot_w * static_cast<float>(seat->capacity) /
                static_cast<float>(
                    evaluation.occupant_capacity);
            const int color_index =
                static_cast<int>(seat->role);
            draw->AddRectFilled(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                role_colors[color_index]);
            draw->AddRect(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(
                  ImVec2(cursor + 3.0f, y + 7.0f),
                  IM_COL32(20, 22, 28, 255), seat->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0,
                      1.0f);
        std::string note_text;
        if (duplicate) {
          note_text = "withheld: DuplicateVehicleId";
        } else if (evaluation.withheld) {
          const std::size_t reason_at =
              evaluation.status.rfind(":reason=");
          note_text =
              "withheld: " +
              (reason_at == std::string::npos
                   ? evaluation.status
                   : evaluation.status.substr(reason_at + 8));
        } else {
          note_text =
              std::to_string(evaluation.seat_count) +
              " seats, " +
              std::to_string(evaluation.occupant_capacity) +
              " occupants, 1 driver";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s",
                      note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.seat_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Seat strips: authored seats only (driver "
        "yellow, passenger blue, gunner red, "
        "commander purple, loader teal); withheld "
        "vehicles are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic163& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!vehicle_rows.empty() &&
      ImGui::BeginTable("##vehicle163_vehicles_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Vehicle", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Category / powertrain",
        ImGuiTableColumnFlags_WidthFixed, 190.0f);
    ImGui::TableSetupColumn(
        "Power", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Top speed", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Range", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Seats / occupants", ImGuiTableColumnFlags_WidthFixed,
        170.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const VehicleRow163& row : vehicle_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.vehicle_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%s / %s", row.category.c_str(),
                  row.powertrain.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli kW",
                  static_cast<long long>(row.power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli km/h",
          static_cast<long long>(row.top_speed_milli_kmh));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld milli km",
          static_cast<long long>(row.total_range_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu seats, %lld occupants", row.seat_count,
                  static_cast<long long>(
                      row.occupant_capacity));
      ImGui::TableSetColumnIndex(6);
      detail::status_text163(row.status);
      ++result.vehicle_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!seat_rows.empty() &&
      ImGui::BeginTable("##vehicle163_seats_table", 6,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn(
        "Vehicle", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Seat", ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Role", ImGuiTableColumnFlags_WidthFixed, 120.0f);
    ImGui::TableSetupColumn(
        "Capacity", ImGuiTableColumnFlags_WidthFixed, 110.0f);
    ImGui::TableSetupColumn(
        "Entry / exit", ImGuiTableColumnFlags_WidthFixed,
        320.0f);
    ImGui::TableSetupColumn(
        "Status", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SeatRow163& row : seat_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.vehicle_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.seat_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextUnformatted(row.role.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%lld",
                  static_cast<long long>(row.capacity));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%s / %s", row.entry_point.c_str(),
                  row.exit_point.c_str());
      ImGui::TableSetColumnIndex(5);
      detail::status_text163(row.status);
      ++result.seat_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImGui::GetStyleColorVec4(
                              ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe163(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::vehicle163
