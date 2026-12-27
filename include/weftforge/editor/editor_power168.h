#pragma once

// Shuttleforge editor, 168th cut B group
// (2026-12-27): editor power / resource network
// upgrade (grid definitions, bus table with
// generation / load / storage dispatch, line
// table and connectivity diagnostics data
// layer), mounted as a section of the existing
// Building panel (panels79 draw_building over
// building65, below the building65 component
// rows / selected component editor / report /
// footprint map and the building164 definition
// section), not a new panel: buildings are the
// load side of a grid, so the power definitions
// live beside them. Registry stays 68, the
// editor i18n table stays 114 entries and the
// CJK atlas merge stays 359 (English section
// copy, ripple zero asserted in tests).
// editor_app.cpp unchanged.
//
// What this adds over building65 / building164
// (which author buildings, never the grid that
// feeds them; no bus graph, no line table, no
// generation / consumption balance and no
// storage figure exists in the editor):
//   - grid definitions: id / name / category
//     (transmission, distribution, microgrid,
//     residential, islanded, hvdc, commercial
//     or emergency) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- nominal voltage in milli
//     kV [100, 1000000], service area in milli
//     km^2 [1, 400000000000], frequency in milli
//     Hz [0, 100000], daily demand and authored
//     daily capacity in milli kWh
//     [0, 2000000000000], generation /
//     consumption / losses in milli kWh per day
//     [0, 2000000000000], renewable share in
//     milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The category must also agree with
//     the numbers that define it (each category
//     states a legal service-area / frequency /
//     renewable-share / nominal-voltage /
//     temperature window, see
//     category_range168: an hvdc grid authors
//     frequency exactly 0, a microgrid at least
//     ten percent renewable share, a
//     transmission grid at least 110 kV), else
//     CategoryConflict. Authored energy must
//     conserve exactly: generation equals
//     consumption plus losses, else
//     PowerImbalance; authored daily demand
//     over the authored daily capacity is
//     CapacityExceeded;
//   - a bus table per grid: bus id, name, kind
//     (junction / meter / transformer / switch
//     / substation / generator / load /
//     storage), authored coordinates x / y in
//     milli m [-20000000000, 20000000000], bus
//     voltage in milli kV [100, 1000000], power
//     capacity in milli kW [0, 1000000000],
//     signed dispatch in milli kW
//     [-1000000000, 1000000000] (positive =
//     generation or storage discharge, negative
//     = load or storage charge), stored energy
//     and energy capacity in milli kWh
//     [0, 1000000000000]. Duplicate bus ids are
//     named; a bus no line touches is
//     IsolatedBus; a meter with degree above
//     one or a junction with degree below two
//     is TopologyConflict. Dispatch must agree
//     with the bus kind (a generator never
//     authors negative dispatch, a load never
//     positive, junction / meter / transformer
//     / switch / substation author exactly
//     zero, storage may charge or discharge),
//     else TopologyConflict; dispatch beyond
//     the authored power capacity is
//     CapacityExceeded. Only a storage bus may
//     author stored energy or energy capacity,
//     stored energy over energy capacity is
//     CapacityExceeded, and a storage bus
//     dispatching with no energy capacity is
//     TopologyConflict;
//   - a line table per grid: line id, name,
//     kind (trunk / feeder / tie /
//     transformer_link / underground / spur),
//     conductor (copper / aluminum / acsr /
//     steel / dc_cable / busbar), from / to bus
//     references and milli parameters with
//     stated legal domains -- length in milli
//     km [1, 10000000], circuit count in milli
//     circuits [1000, 20000], conductor section
//     in milli mm^2 [1000, 200000], voltage
//     rating in milli kV [0, 1000000], loss
//     share in milli permille [0, 200000], load
//     and capacity in milli kW [0, 1000000000]
//     and authored loss in milli kW
//     [0, 1000000000]. A from / to naming no bus
//     in the grid is DanglingBus; duplicate line
//     ids and duplicate line signatures (same
//     unordered buses, kind, conductor and
//     parameters) are named; kind / conductor /
//     category contradictions (a feeder outside
//     a distribution / microgrid / residential
//     / commercial grid, a dc_cable conductor
//     outside an hvdc grid or a non-dc conductor
//     inside one, an islanded line rated over
//     30000 or an emergency line over 10000
//     milli kV, an hvdc loss share over 40000
//     milli permille, a fractional circuit
//     count, a self-loop, a voltage rating under
//     the grid nominal voltage, a
//     transformer_link touching no transformer
//     bus, an underground line touching no
//     switch or substation bus) are
//     TopologyConflict; authored loss that
//     disagrees with load times loss share
//     beyond ten percent plus 1000 milli kW is
//     LossConflict; a line load over its
//     authored capacity is CapacityExceeded; a
//     grid whose touched buses split into more
//     than one connected component is
//     DisconnectedComponent (one diagnostic per
//     grid);
//   - pure-function grid summary: bus and line
//     totals, component count, generator / load
//     / storage bus counts, total signed
//     dispatch, total stored energy and energy
//     capacity, storage charge in permille,
//     total line length, mean voltage rating,
//     total line load and capacity, energy
//     balance residual, demand ratio in
//     permille (daily demand over authored
//     daily capacity), distinct bus-kind /
//     line-kind / conductor counts and a
//     connectivity index in permille (line
//     richness plus bus-kind, line-kind and
//     conductor breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a power-flow
//     or dispatch simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 paradigm), 13 kinds:
//     duplicate grid id, empty grid name,
//     parameter out of range, category
//     conflict, duplicate bus id, duplicate
//     line, topology conflict, loss conflict,
//     power imbalance, dangling bus, isolated
//     bus, disconnected component and authored
//     capacity exceeded (grid rows, buses per
//     grid, lines per grid, total length per
//     grid, line load, daily demand, bus
//     dispatch, stored energy). Each is named
//     and can be healed one at a time, strictly
//     reducing the count, until summary ok;
//     placeholder heals are disclosed in the
//     healed line;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize168).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; category and
//     every grid parameter are authored
//     atomically, a bus kind and parameters are
//     authored atomically and a line kind,
//     conductor, buses and parameters are
//     authored atomically, so no intermediate
//     diagnostic is created. Renaming a bus
//     rewrites line bus references to it in the
//     same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings
//     / count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime power flow NOT_DONE
// (nothing here solves a load flow, computes
// voltages or touches a solver), dispatch /
// scheduling simulation NOT_DONE (no generator
// ramps, no storage charges or discharges over
// time, no load is served; definitions are
// authored data and pure functions only, and
// building65 built stays false), persistence
// NOT_DONE (serialize168 is canonical in-memory
// text, not a saved format), real window / real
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

namespace wf::editor::power168 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInBuildingPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimePowerFlowDone = false;
inline constexpr bool kDispatchSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredPowerOnly = true;
inline constexpr std::size_t kAppPanelCount168 = 68;
inline constexpr std::size_t kI18nEntryCount168 = 114;
inline constexpr std::size_t kCjkMergeCount168 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxGrids168 = 256;
inline constexpr std::size_t kMaxBusesPerGrid168 = 1024;
inline constexpr std::size_t kMaxLinesPerGrid168 = 2048;
inline constexpr std::size_t kMaxIdLength168 = 64;
inline constexpr std::size_t kMaxBusIdLength168 = 48;
inline constexpr std::size_t kMaxNameLength168 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinNominalVoltageMilliKv168 = 100;
inline constexpr std::int64_t kMaxNominalVoltageMilliKv168 =
    1000000;
inline constexpr std::int64_t kMaxServiceAreaMilliKm2_168 =
    400000000000LL;
inline constexpr std::int64_t kMaxFrequencyMilliHz168 = 100000;
inline constexpr std::int64_t kMaxDailyMilliKwh168 =
    2000000000000LL;
inline constexpr std::int64_t kMaxEnergyMilliKwhDay168 =
    2000000000000LL;
inline constexpr std::int64_t kMaxRenewableShareMilliPermille168 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC168 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC168 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM168 =
    20000000000LL;
inline constexpr std::int64_t kMaxBusPowerCapacityMilliKw168 =
    1000000000;
inline constexpr std::int64_t kMaxDispatchMilliKw168 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm168 = 10000000;
inline constexpr std::int64_t kMinCircuitCountMilli168 = 1000;
inline constexpr std::int64_t kMaxCircuitCountMilli168 = 20000;
inline constexpr std::int64_t kMinConductorSectionMilliMm2168 = 1000;
inline constexpr std::int64_t kMaxConductorSectionMilliMm2168 = 200000;
inline constexpr std::int64_t kMaxVoltageRatingMilliKv168 =
    1000000;
inline constexpr std::int64_t kMaxLossShareMilliPermille168 = 200000;
inline constexpr std::int64_t kMaxLineMilliKw168 =
    1000000000;
inline constexpr std::int64_t kMaxLossMilliKw168 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredEnergyMilliKwh168 = 1000000000000LL;
inline constexpr std::int64_t kMaxIslandedVoltageMilliKv168 = 30000;
inline constexpr std::int64_t kMaxEmergencyVoltageMilliKv168 =
    10000;
inline constexpr std::int64_t kMaxHvdcLossShareMilliPermille168 =
    40000;

enum class Category168 {
  Transmission,
  Distribution,
  Microgrid,
  Residential,
  Islanded,
  Hvdc,
  Commercial,
  Emergency,
};

inline const char* category_name168(Category168 category) {
  switch (category) {
    case Category168::Transmission: return "transmission";
    case Category168::Distribution: return "distribution";
    case Category168::Microgrid: return "microgrid";
    case Category168::Residential: return "residential";
    case Category168::Islanded: return "islanded";
    case Category168::Hvdc: return "hvdc";
    case Category168::Commercial: return "commercial";
    case Category168::Emergency: return "emergency";
  }
  return "transmission";
}

// Window that defines a category. A grid
// authored outside its window is a
// CategoryConflict; heal clamps every broken
// field back into the window (disclosed).
struct CategoryRange168 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t frequency_lo;
  std::int64_t frequency_hi;
  std::int64_t renewable_lo;
  std::int64_t renewable_hi;
  std::int64_t voltage_lo;
  std::int64_t voltage_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline CategoryRange168 category_range168(
    Category168 category) {
  switch (category) {
    case Category168::Transmission:
      return {100000, 500000000, 45000, 65000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case Category168::Distribution:
      return {10000, 100000000, 45000, 65000, 0, 1000000,
              1000, 110000, -10000, 50000};
    case Category168::Microgrid:
      return {1, 10000000, 40000, 70000, 100000, 1000000,
              100, 35000, -10000, 50000};
    case Category168::Residential:
      return {1, 1000000, 45000, 65000, 0, 1000000, 100,
              10000, -10000, 50000};
    case Category168::Islanded:
      return {1, 1000000, 40000, 70000, 0, 1000000, 100,
              30000, -10000, 50000};
    case Category168::Hvdc:
      return {10000, 500000000, 0, 0, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case Category168::Commercial:
      return {1, 10000000, 45000, 65000, 0, 1000000, 100,
              35000, -10000, 50000};
    case Category168::Emergency:
      return {1, 100000, 40000, 70000, 0, 500000, 100,
              10000, -10000, 50000};
  }
  return {10000, 100000000, 45000, 65000, 0, 1000000, 1000,
          110000, -10000, 50000};
}

enum class BusKind168 {
  Junction,
  Meter,
  Transformer,
  Switch,
  Substation,
  Generator,
  Load,
  Storage,
};

inline const char* bus_kind_name168(BusKind168 kind) {
  switch (kind) {
    case BusKind168::Junction: return "junction";
    case BusKind168::Meter: return "meter";
    case BusKind168::Transformer:
      return "transformer";
    case BusKind168::Switch: return "switch";
    case BusKind168::Substation: return "substation";
    case BusKind168::Generator: return "generator";
    case BusKind168::Load: return "load";
    case BusKind168::Storage: return "storage";
  }
  return "junction";
}

enum class LineKind168 {
  Trunk,
  Feeder,
  Tie,
  TransformerLink,
  Underground,
  Spur,
};

inline const char* line_kind_name168(LineKind168 kind) {
  switch (kind) {
    case LineKind168::Trunk: return "trunk";
    case LineKind168::Feeder: return "feeder";
    case LineKind168::Tie: return "tie";
    case LineKind168::TransformerLink:
      return "transformer_link";
    case LineKind168::Underground:
      return "underground";
    case LineKind168::Spur: return "spur";
  }
  return "trunk";
}

enum class Conductor168 {
  Copper,
  Aluminum,
  Acsr,
  Steel,
  DcCable,
  Busbar,
};

inline const char* conductor_name168(Conductor168 conductor) {
  switch (conductor) {
    case Conductor168::Copper: return "copper";
    case Conductor168::Aluminum: return "aluminum";
    case Conductor168::Acsr: return "acsr";
    case Conductor168::Steel: return "steel";
    case Conductor168::DcCable: return "dc_cable";
    case Conductor168::Busbar: return "busbar";
  }
  return "copper";
}

enum class DiagnosticKind168 {
  DuplicateGridId,
  EmptyGridName,
  ParameterOutOfRange,
  CategoryConflict,
  DuplicateBusId,
  DuplicateLine,
  TopologyConflict,
  LossConflict,
  PowerImbalance,
  DanglingBus,
  IsolatedBus,
  DisconnectedComponent,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name168(
    DiagnosticKind168 kind) {
  switch (kind) {
    case DiagnosticKind168::DuplicateGridId:
      return "DuplicateGridId";
    case DiagnosticKind168::EmptyGridName:
      return "EmptyGridName";
    case DiagnosticKind168::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind168::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind168::DuplicateBusId:
      return "DuplicateBusId";
    case DiagnosticKind168::DuplicateLine:
      return "DuplicateLine";
    case DiagnosticKind168::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind168::LossConflict:
      return "LossConflict";
    case DiagnosticKind168::PowerImbalance:
      return "PowerImbalance";
    case DiagnosticKind168::DanglingBus:
      return "DanglingBus";
    case DiagnosticKind168::IsolatedBus:
      return "IsolatedBus";
    case DiagnosticKind168::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind168::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err168(const char* name,
                          const std::string& detail) {
  return std::string("Power168") + name + ":" + detail;
}
inline bool valid_id168(const std::string& id,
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
inline bool blank168(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free168(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp168(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Bus168 {
  std::string id;
  std::string name;
  BusKind168 kind = BusKind168::Junction;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t voltage_milli_kv = 10000;
  std::int64_t power_capacity_milli_kw = 2000000;
  // Signed dispatch: positive generation or
  // storage discharge, negative load or storage
  // charge, zero for passive bus kinds.
  std::int64_t dispatch_milli_kw = 0;
  // Storage only: stored energy never above
  // energy capacity (CapacityExceeded).
  std::int64_t stored_energy_milli_kwh = 0;
  std::int64_t energy_capacity_milli_kwh = 0;
  bool operator==(const Bus168& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           voltage_milli_kv == o.voltage_milli_kv &&
           power_capacity_milli_kw ==
               o.power_capacity_milli_kw &&
           dispatch_milli_kw == o.dispatch_milli_kw &&
           stored_energy_milli_kwh ==
               o.stored_energy_milli_kwh &&
           energy_capacity_milli_kwh ==
               o.energy_capacity_milli_kwh;
  }
};

struct Line168 {
  std::string id;
  std::string name;
  LineKind168 kind = LineKind168::Trunk;
  Conductor168 conductor = Conductor168::Copper;
  std::string from_bus;
  std::string to_bus;
  std::int64_t length_milli_km = 10000;
  std::int64_t circuit_count_milli = 2000;
  std::int64_t conductor_section_milli_mm2 = 70000;
  std::int64_t voltage_rating_milli_kv = 35000;
  std::int64_t loss_share_milli_permille = 20000;
  std::int64_t load_milli_kw = 1000000;
  std::int64_t capacity_milli_kw = 2000000;
  std::int64_t loss_milli_kw = 20000;
  bool operator==(const Line168& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           conductor == o.conductor && from_bus == o.from_bus &&
           to_bus == o.to_bus &&
           length_milli_km == o.length_milli_km &&
           circuit_count_milli == o.circuit_count_milli &&
           conductor_section_milli_mm2 == o.conductor_section_milli_mm2 &&
           voltage_rating_milli_kv == o.voltage_rating_milli_kv &&
           loss_share_milli_permille == o.loss_share_milli_permille &&
           load_milli_kw == o.load_milli_kw &&
           capacity_milli_kw ==
               o.capacity_milli_kw &&
           loss_milli_kw == o.loss_milli_kw;
  }
};

struct Grid168 {
  std::string id;
  std::string name;
  Category168 category = Category168::Distribution;
  std::int64_t nominal_voltage_milli_kv = 10000;
  std::int64_t service_area_milli_km2 = 5000000;
  std::int64_t frequency_milli_hz = 50000;
  std::int64_t daily_demand_milli_kwh = 60000000;
  // Authored daily capacity, milli kWh per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_capacity_milli_kwh = 120000000;
  std::int64_t generation_milli_kwh_day = 70000000;
  std::int64_t consumption_milli_kwh_day = 60000000;
  std::int64_t losses_milli_kwh_day = 10000000;
  std::int64_t renewable_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Bus168> buses;
  std::vector<Line168> lines;
  const Bus168* find_bus(const std::string& bus_id) const {
    for (const Bus168& entry : buses)
      if (entry.id == bus_id) return &entry;
    return nullptr;
  }
  const Line168* find_line(
      const std::string& line_id) const {
    for (const Line168& entry : lines)
      if (entry.id == line_id) return &entry;
    return nullptr;
  }
  bool operator==(const Grid168& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           nominal_voltage_milli_kv == o.nominal_voltage_milli_kv &&
           service_area_milli_km2 == o.service_area_milli_km2 &&
           frequency_milli_hz == o.frequency_milli_hz &&
           daily_demand_milli_kwh ==
               o.daily_demand_milli_kwh &&
           daily_capacity_milli_kwh ==
               o.daily_capacity_milli_kwh &&
           generation_milli_kwh_day ==
               o.generation_milli_kwh_day &&
           consumption_milli_kwh_day ==
               o.consumption_milli_kwh_day &&
           losses_milli_kwh_day ==
               o.losses_milli_kwh_day &&
           renewable_share_milli_permille ==
               o.renewable_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           buses == o.buses && lines == o.lines;
  }
};

struct State168 {
  std::size_t capacity = 64;  // authored grid rows
  // Authored bus / line bounds per grid.
  std::size_t max_buses_per_grid = 128;
  std::size_t max_lines_per_grid = 256;
  // Authored total-length bound per grid, milli
  // km summed over distinct lines.
  std::int64_t max_total_length_per_grid = 100000000;
  std::vector<Grid168> grids;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateGridId diagnostic, never used.
  const Grid168* find_grid(const std::string& id) const {
    for (const Grid168& grid : grids)
      if (grid.id == id) return &grid;
    return nullptr;
  }
  bool operator==(const State168& o) const {
    return capacity == o.capacity &&
           max_buses_per_grid == o.max_buses_per_grid &&
           max_lines_per_grid ==
               o.max_lines_per_grid &&
           max_total_length_per_grid ==
               o.max_total_length_per_grid &&
           grids == o.grids &&
           authored_only == o.authored_only;
  }
};

inline State168 make_default_state168() { return State168(); }

inline Bus168 make_bus168(
    const std::string& id, const std::string& name,
    BusKind168 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t voltage_milli_kv,
    std::int64_t power_capacity_milli_kw,
    std::int64_t dispatch_milli_kw,
    std::int64_t stored_energy_milli_kwh = 0,
    std::int64_t energy_capacity_milli_kwh = 0) {
  Bus168 bus;
  bus.id = id;
  bus.name = name;
  bus.kind = kind;
  bus.x_milli_m = x_milli_m;
  bus.y_milli_m = y_milli_m;
  bus.voltage_milli_kv = voltage_milli_kv;
  bus.power_capacity_milli_kw = power_capacity_milli_kw;
  bus.dispatch_milli_kw = dispatch_milli_kw;
  bus.stored_energy_milli_kwh = stored_energy_milli_kwh;
  bus.energy_capacity_milli_kwh = energy_capacity_milli_kwh;
  return bus;
}

inline Line168 make_line168(
    const std::string& id, const std::string& name,
    LineKind168 kind, Conductor168 conductor,
    const std::string& from_bus, const std::string& to_bus,
    std::int64_t length_milli_km,
    std::int64_t circuit_count_milli, std::int64_t conductor_section_milli_mm2,
    std::int64_t voltage_rating_milli_kv,
    std::int64_t loss_share_milli_permille,
    std::int64_t load_milli_kw,
    std::int64_t capacity_milli_kw,
    std::int64_t loss_milli_kw) {
  Line168 line;
  line.id = id;
  line.name = name;
  line.kind = kind;
  line.conductor = conductor;
  line.from_bus = from_bus;
  line.to_bus = to_bus;
  line.length_milli_km = length_milli_km;
  line.circuit_count_milli = circuit_count_milli;
  line.conductor_section_milli_mm2 = conductor_section_milli_mm2;
  line.voltage_rating_milli_kv = voltage_rating_milli_kv;
  line.loss_share_milli_permille = loss_share_milli_permille;
  line.load_milli_kw = load_milli_kw;
  line.capacity_milli_kw = capacity_milli_kw;
  line.loss_milli_kw = loss_milli_kw;
  return line;
}

inline Grid168 make_grid168(
    const std::string& id, const std::string& name,
    Category168 category, std::int64_t nominal_voltage_milli_kv,
    std::int64_t service_area_milli_km2,
    std::int64_t frequency_milli_hz,
    std::int64_t daily_demand_milli_kwh,
    std::int64_t daily_capacity_milli_kwh,
    std::int64_t generation_milli_kwh_day,
    std::int64_t consumption_milli_kwh_day,
    std::int64_t losses_milli_kwh_day,
    std::int64_t renewable_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Grid168 grid;
  grid.id = id;
  grid.name = name;
  grid.category = category;
  grid.nominal_voltage_milli_kv = nominal_voltage_milli_kv;
  grid.service_area_milli_km2 = service_area_milli_km2;
  grid.frequency_milli_hz = frequency_milli_hz;
  grid.daily_demand_milli_kwh =
      daily_demand_milli_kwh;
  grid.daily_capacity_milli_kwh =
      daily_capacity_milli_kwh;
  grid.generation_milli_kwh_day = generation_milli_kwh_day;
  grid.consumption_milli_kwh_day = consumption_milli_kwh_day;
  grid.losses_milli_kwh_day =
      losses_milli_kwh_day;
  grid.renewable_share_milli_permille =
      renewable_share_milli_permille;
  grid.temperature_milli_c = temperature_milli_c;
  return grid;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// buses / lines are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Bus168*> distinct_buses168(
    const Grid168& grid) {
  std::vector<const Bus168*> out;
  std::set<std::string> seen;
  for (const Bus168& bus : grid.buses)
    if (seen.insert(bus.id).second) out.push_back(&bus);
  return out;
}

inline std::vector<const Line168*> distinct_lines168(
    const Grid168& grid) {
  std::vector<const Line168*> out;
  std::set<std::string> seen;
  for (const Line168& line : grid.lines)
    if (seen.insert(line.id).second) out.push_back(&line);
  return out;
}

// Degree of a bus over distinct lines whose
// buses both exist (a dangling line touches
// nothing). A self-loop counts twice.
inline std::size_t bus_degree168(const Grid168& grid,
                                  const std::string& bus_id) {
  std::set<std::string> bus_ids;
  for (const Bus168* bus : distinct_buses168(grid))
    bus_ids.insert(bus->id);
  std::size_t degree = 0;
  for (const Line168* line :
       distinct_lines168(grid)) {
    if (bus_ids.find(line->from_bus) == bus_ids.end() ||
        bus_ids.find(line->to_bus) == bus_ids.end())
      continue;
    if (line->from_bus == bus_id) ++degree;
    if (line->to_bus == bus_id) ++degree;
  }
  return degree;
}

// Connected components over touched buses (degree
// above zero); isolated buses are their own
// diagnostic and never inflate this count. Zero
// when no line touches a bus.
inline std::size_t component_count168(
    const Grid168& grid) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> bus_ids;
  for (const Bus168* bus : distinct_buses168(grid))
    bus_ids.insert(bus->id);
  for (const Line168* line :
       distinct_lines168(grid)) {
    if (bus_ids.find(line->from_bus) == bus_ids.end() ||
        bus_ids.find(line->to_bus) == bus_ids.end())
      continue;
    adjacency[line->from_bus].push_back(line->to_bus);
    adjacency[line->to_bus].push_back(line->from_bus);
  }
  std::set<std::string> visited;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!visited.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t bus_kind_count168(const Grid168& grid,
                                      BusKind168 kind) {
  std::size_t count = 0;
  for (const Bus168* bus : distinct_buses168(grid))
    if (bus->kind == kind) ++count;
  return count;
}

inline std::size_t line_kind_count168(
    const Grid168& grid, LineKind168 kind) {
  std::size_t count = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    if (line->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_bus_kind_count168(
    const Grid168& grid) {
  std::set<int> seen;
  for (const Bus168* bus : distinct_buses168(grid))
    seen.insert(static_cast<int>(bus->kind));
  return seen.size();
}

inline std::size_t distinct_line_kind_count168(
    const Grid168& grid) {
  std::set<int> seen;
  for (const Line168* line :
       distinct_lines168(grid))
    seen.insert(static_cast<int>(line->kind));
  return seen.size();
}

inline std::size_t distinct_conductor_count168(
    const Grid168& grid) {
  std::set<int> seen;
  for (const Line168* line :
       distinct_lines168(grid))
    seen.insert(static_cast<int>(line->conductor));
  return seen.size();
}

inline std::int64_t total_length168(
    const Grid168& grid) {
  std::int64_t total = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    total += line->length_milli_km;
  return total;
}

inline std::int64_t total_line_load168(
    const Grid168& grid) {
  std::int64_t total = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    total += line->load_milli_kw;
  return total;
}

inline std::int64_t total_line_capacity168(
    const Grid168& grid) {
  std::int64_t total = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    total += line->capacity_milli_kw;
  return total;
}

// Mean line voltage rating, milli kV; zero with
// no lines.
inline std::int64_t mean_voltage_rating168(
    const Grid168& grid) {
  const std::size_t count = distinct_lines168(grid).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    total += line->voltage_rating_milli_kv;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_circuit_count168(
    const Grid168& grid) {
  const std::size_t count = distinct_lines168(grid).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Line168* line :
       distinct_lines168(grid))
    total += line->circuit_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Generation minus consumption minus losses,
// milli kWh per day; zero is exact authored
// energy conservation.
inline std::int64_t energy_residual168(
    const Grid168& grid) {
  return grid.generation_milli_kwh_day -
         grid.consumption_milli_kwh_day -
         grid.losses_milli_kwh_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille168(
    const Grid168& grid) {
  if (grid.daily_capacity_milli_kwh <= 0) return 0;
  return grid.daily_demand_milli_kwh * 1000 /
         grid.daily_capacity_milli_kwh;
}

// Authored loss at the authored load and loss
// share, milli kW: load_milli_kw *
// loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored loss is returned so no loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_loss168(const Line168& line) {
  if (line.load_milli_kw < 0 ||
      line.load_milli_kw > kMaxLineMilliKw168 ||
      line.loss_share_milli_permille < 0 ||
      line.loss_share_milli_permille >
          kMaxLossShareMilliPermille168)
    return line.loss_milli_kw;
  return line.load_milli_kw *
         line.loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: line
// richness (20 per distinct line) plus
// bus-kind breadth (60 per distinct bus kind)
// plus line-kind breadth (60 per distinct
// line kind) plus conductor breadth (40 per
// distinct conductor), capped at 1000, divided by
// the connected-component count (a split grid
// is less connected). Authored arithmetic only,
// not a measured grid index.
inline std::int64_t connectivity_permille168(
    const Grid168& grid) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_lines168(grid).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_bus_kind_count168(grid)) *
          60 +
      static_cast<std::int64_t>(
          distinct_line_kind_count168(grid)) *
          60 +
      static_cast<std::int64_t>(
          distinct_conductor_count168(grid)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count168(grid);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille168(
    const Grid168& grid) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille168(grid) / 2);
  const std::int64_t score =
      connectivity_permille168(grid) - penalty;
  return score < 0 ? 0 : score;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state168(const State168& state) {
  if (!state.authored_only)
    return detail::err168("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxGrids168)
    return detail::err168(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_buses_per_grid < 1 ||
      state.max_buses_per_grid > kMaxBusesPerGrid168)
    return detail::err168(
        "MaxBusesInvalid",
        "max_buses_per_grid=" +
            std::to_string(state.max_buses_per_grid));
  if (state.max_lines_per_grid < 1 ||
      state.max_lines_per_grid >
          kMaxLinesPerGrid168)
    return detail::err168(
        "MaxLinesInvalid",
        "max_lines_per_grid=" +
            std::to_string(state.max_lines_per_grid));
  if (state.max_total_length_per_grid < 1 ||
      state.max_total_length_per_grid > 4000000000000LL)
    return detail::err168(
        "MaxTotalLengthInvalid",
        "max_total_length_per_grid=" +
            std::to_string(state.max_total_length_per_grid));
  if (state.grids.size() > kMaxGrids168)
    return detail::err168(
        "GridCountOverCap",
        "count=" + std::to_string(state.grids.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Grid168& grid : state.grids) {
    if (!detail::valid_id168(grid.id, kMaxIdLength168))
      return detail::err168("GridIdInvalid",
                            "id=" + grid.id);
    if (grid.name.size() > kMaxNameLength168 ||
        !detail::control_free168(grid.name))
      return detail::err168("GridNameInvalid",
                            "id=" + grid.id);
    if (!wide(grid.nominal_voltage_milli_kv) ||
        !wide(grid.service_area_milli_km2) ||
        !wide(grid.frequency_milli_hz) ||
        !wide(grid.daily_demand_milli_kwh) ||
        !wide(grid.daily_capacity_milli_kwh) ||
        !wide(grid.generation_milli_kwh_day) ||
        !wide(grid.consumption_milli_kwh_day) ||
        !wide(grid.losses_milli_kwh_day) ||
        !wide(grid.renewable_share_milli_permille) ||
        !wide(grid.temperature_milli_c))
      return detail::err168("GridParameterInvalid",
                            "id=" + grid.id);
    if (grid.buses.size() > kMaxBusesPerGrid168)
      return detail::err168(
          "BusCountOverCap",
          "id=" + grid.id +
              ":count=" + std::to_string(grid.buses.size()));
    for (const Bus168& bus : grid.buses) {
      if (!detail::valid_id168(bus.id, kMaxBusIdLength168))
        return detail::err168(
            "BusIdInvalid",
            "grid=" + grid.id + ":bus=" + bus.id);
      if (bus.name.size() > kMaxNameLength168 ||
          !detail::control_free168(bus.name))
        return detail::err168(
            "BusNameInvalid",
            "grid=" + grid.id + ":bus=" + bus.id);
      if (!wide(bus.x_milli_m) || !wide(bus.y_milli_m) ||
          !wide(bus.voltage_milli_kv) ||
          !wide(bus.power_capacity_milli_kw) ||
          !wide(bus.dispatch_milli_kw) ||
          !wide(bus.stored_energy_milli_kwh) ||
          !wide(bus.energy_capacity_milli_kwh))
        return detail::err168(
            "BusParameterInvalid",
            "grid=" + grid.id + ":bus=" + bus.id);
    }
    if (grid.lines.size() > kMaxLinesPerGrid168)
      return detail::err168(
          "LineCountOverCap",
          "id=" + grid.id + ":count=" +
              std::to_string(grid.lines.size()));
    for (const Line168& line : grid.lines) {
      if (!detail::valid_id168(line.id, kMaxBusIdLength168))
        return detail::err168(
            "LineIdInvalid",
            "grid=" + grid.id +
                ":line=" + line.id);
      if (line.name.size() > kMaxNameLength168 ||
          !detail::control_free168(line.name))
        return detail::err168(
            "LineNameInvalid",
            "grid=" + grid.id +
                ":line=" + line.id);
      if (!detail::valid_id168(line.from_bus,
                               kMaxBusIdLength168) ||
          !detail::valid_id168(line.to_bus,
                               kMaxBusIdLength168))
        return detail::err168(
            "LineBusInvalid",
            "grid=" + grid.id +
                ":line=" + line.id +
                ":from_bus=" + line.from_bus +
                ":to_bus=" + line.to_bus);
      if (!wide(line.length_milli_km) ||
          !wide(line.circuit_count_milli) ||
          !wide(line.conductor_section_milli_mm2) ||
          !wide(line.voltage_rating_milli_kv) ||
          !wide(line.loss_share_milli_permille) ||
          !wide(line.load_milli_kw) ||
          !wide(line.capacity_milli_kw) ||
          !wide(line.loss_milli_kw))
        return detail::err168(
            "LineParameterInvalid",
            "grid=" + grid.id +
                ":line=" + line.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic168 {
  DiagnosticKind168 kind =
      DiagnosticKind168::ParameterOutOfRange;
  std::string entity;     // grid / bus / line / grids
  std::string subject;    // grid id (or grids)
  std::string reference;  // defect field / bus:field
  std::size_t index = 0;      // grid row
  std::size_t sub_index = 0;  // bus / line row
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic168 make_diagnostic168(
    DiagnosticKind168 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic168 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err168(diagnostic_kind_name168(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain168 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain168> grid_domains168(
    const Grid168& grid) {
  std::vector<ParamDomain168> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain168 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("nominal_voltage_milli_kv", grid.nominal_voltage_milli_kv,
      kMinNominalVoltageMilliKv168, kMaxNominalVoltageMilliKv168);
  add("service_area_milli_km2", grid.service_area_milli_km2,
      1, kMaxServiceAreaMilliKm2_168);
  add("frequency_milli_hz", grid.frequency_milli_hz,
      0, kMaxFrequencyMilliHz168);
  add("daily_demand_milli_kwh",
      grid.daily_demand_milli_kwh, 0,
      kMaxDailyMilliKwh168);
  add("daily_capacity_milli_kwh",
      grid.daily_capacity_milli_kwh, 0,
      kMaxDailyMilliKwh168);
  add("generation_milli_kwh_day",
      grid.generation_milli_kwh_day, 0,
      kMaxEnergyMilliKwhDay168);
  add("consumption_milli_kwh_day",
      grid.consumption_milli_kwh_day, 0, kMaxEnergyMilliKwhDay168);
  add("losses_milli_kwh_day",
      grid.losses_milli_kwh_day, 0,
      kMaxEnergyMilliKwhDay168);
  add("renewable_share_milli_permille",
      grid.renewable_share_milli_permille, 0,
      kMaxRenewableShareMilliPermille168);
  add("temperature_milli_c", grid.temperature_milli_c,
      kMinTemperatureMilliC168, kMaxTemperatureMilliC168);
  return domains;
}
inline std::vector<ParamDomain168> bus_domains168(
    const Bus168& bus) {
  std::vector<ParamDomain168> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain168 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", bus.x_milli_m, -kMaxCoordinateMilliM168,
      kMaxCoordinateMilliM168);
  add("y_milli_m", bus.y_milli_m, -kMaxCoordinateMilliM168,
      kMaxCoordinateMilliM168);
  add("voltage_milli_kv", bus.voltage_milli_kv,
      kMinNominalVoltageMilliKv168,
      kMaxNominalVoltageMilliKv168);
  add("power_capacity_milli_kw", bus.power_capacity_milli_kw,
      0, kMaxBusPowerCapacityMilliKw168);
  add("dispatch_milli_kw", bus.dispatch_milli_kw,
      -kMaxDispatchMilliKw168, kMaxDispatchMilliKw168);
  add("stored_energy_milli_kwh", bus.stored_energy_milli_kwh,
      0, kMaxStoredEnergyMilliKwh168);
  add("energy_capacity_milli_kwh",
      bus.energy_capacity_milli_kwh, 0,
      kMaxStoredEnergyMilliKwh168);
  return domains;
}
inline std::vector<ParamDomain168> line_domains168(
    const Line168& line) {
  std::vector<ParamDomain168> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain168 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", line.length_milli_km, 1,
      kMaxLengthMilliKm168);
  add("circuit_count_milli", line.circuit_count_milli,
      kMinCircuitCountMilli168, kMaxCircuitCountMilli168);
  add("conductor_section_milli_mm2", line.conductor_section_milli_mm2, kMinConductorSectionMilliMm2168,
      kMaxConductorSectionMilliMm2168);
  add("voltage_rating_milli_kv", line.voltage_rating_milli_kv, 0,
      kMaxVoltageRatingMilliKv168);
  add("loss_share_milli_permille",
      line.loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille168);
  add("load_milli_kw", line.load_milli_kw, 0,
      kMaxLineMilliKw168);
  add("capacity_milli_kw",
      line.capacity_milli_kw, 0,
      kMaxLineMilliKw168);
  add("loss_milli_kw", line.loss_milli_kw, 0,
      kMaxLossMilliKw168);
  return domains;
}
// First category rule the grid breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string category_conflict168(
    const Grid168& grid, std::string* field) {
  const CategoryRange168 range =
      category_range168(grid.category);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":category_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("service_area_milli_km2",
                               grid.service_area_milli_km2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("frequency_milli_hz",
                   grid.frequency_milli_hz, range.frequency_lo,
                   range.frequency_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("renewable_share_milli_permille",
                   grid.renewable_share_milli_permille,
                   range.renewable_lo, range.renewable_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("nominal_voltage_milli_kv",
                   grid.nominal_voltage_milli_kv,
                   range.voltage_lo, range.voltage_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   grid.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a line in its
// grid; empty when it agrees. Heal fixes every
// broken rule of the line at once. End bus kinds
// are only judged when both buses exist (a
// dangling bus is its own diagnostic).
inline std::string line_conflict168(
    const Grid168& grid, const Line168& line,
    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (line.from_bus == line.to_bus)
    return conflict("to_bus",
                    "from_bus=" + line.from_bus +
                        ":to_bus=" + line.to_bus +
                        ":expected=distinct_buses");
  if (line.kind == LineKind168::Feeder &&
      grid.category != Category168::Distribution &&
      grid.category != Category168::Microgrid &&
      grid.category != Category168::Residential &&
      grid.category != Category168::Commercial)
    return conflict(
        "kind",
        std::string("kind=feeder:category=") +
            category_name168(grid.category) +
            ":expected=distribution_or_microgrid_or_"
            "residential_or_commercial");
  if (line.conductor == Conductor168::DcCable &&
      grid.category != Category168::Hvdc)
    return conflict(
        "conductor",
        std::string("conductor=dc_cable:category=") +
            category_name168(grid.category) +
            ":expected=hvdc");
  if (grid.category == Category168::Hvdc &&
      line.conductor != Conductor168::DcCable)
    return conflict(
        "conductor",
        std::string("conductor=") +
            conductor_name168(line.conductor) +
            ":category=hvdc:expected=dc_cable");
  if (grid.category == Category168::Islanded &&
      line.voltage_rating_milli_kv >
          kMaxIslandedVoltageMilliKv168)
    return conflict(
        "voltage_rating_milli_kv",
        "category=islanded:voltage_rating_milli_kv=" +
            std::to_string(line.voltage_rating_milli_kv) +
            ":expected<=" +
            std::to_string(kMaxIslandedVoltageMilliKv168));
  if (grid.category == Category168::Emergency &&
      line.voltage_rating_milli_kv >
          kMaxEmergencyVoltageMilliKv168)
    return conflict(
        "voltage_rating_milli_kv",
        "category=emergency:voltage_rating_milli_kv=" +
            std::to_string(line.voltage_rating_milli_kv) +
            ":expected<=" +
            std::to_string(kMaxEmergencyVoltageMilliKv168));
  if (grid.category == Category168::Hvdc &&
      line.loss_share_milli_permille >
          kMaxHvdcLossShareMilliPermille168)
    return conflict(
        "loss_share_milli_permille",
        "category=hvdc:loss_share_milli_permille=" +
            std::to_string(line.loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxHvdcLossShareMilliPermille168));
  if (line.voltage_rating_milli_kv >= 0 &&
      line.voltage_rating_milli_kv <
          grid.nominal_voltage_milli_kv &&
      grid.nominal_voltage_milli_kv >=
          kMinNominalVoltageMilliKv168 &&
      grid.nominal_voltage_milli_kv <=
          kMaxNominalVoltageMilliKv168)
    return conflict(
        "voltage_rating_milli_kv",
        "voltage_rating_milli_kv=" +
            std::to_string(line.voltage_rating_milli_kv) +
            ":nominal_voltage_milli_kv=" +
            std::to_string(grid.nominal_voltage_milli_kv) +
            ":expected=rating_at_least_nominal");
  if (line.circuit_count_milli % 1000 != 0)
    return conflict(
        "circuit_count_milli",
        "circuit_count_milli=" +
            std::to_string(line.circuit_count_milli) +
            ":expected=whole_circuits");
  const Bus168* from = grid.find_bus(line.from_bus);
  const Bus168* to = grid.find_bus(line.to_bus);
  if (from != nullptr && to != nullptr) {
    if (line.kind == LineKind168::TransformerLink &&
        from->kind != BusKind168::Transformer &&
        to->kind != BusKind168::Transformer)
      return conflict(
          "kind",
          "kind=transformer_link:from_kind=" +
              std::string(bus_kind_name168(from->kind)) +
              ":to_kind=" + bus_kind_name168(to->kind) +
              ":expected=transformer_bus_at_an_end");
    if (line.kind == LineKind168::Underground &&
        from->kind != BusKind168::Switch &&
        from->kind != BusKind168::Substation &&
        to->kind != BusKind168::Switch &&
        to->kind != BusKind168::Substation)
      return conflict(
          "kind",
          "kind=underground:from_kind=" +
              std::string(bus_kind_name168(from->kind)) +
              ":to_kind=" + bus_kind_name168(to->kind) +
              ":expected=switch_or_substation_bus_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored loss disagrees with load times
// loss share; empty when it agrees within ten
// percent plus 1000 milli kW.
inline std::string loss_conflict168(
    const Line168& line, std::string* field) {
  const std::int64_t expected =
      expected_loss168(line);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      line.loss_milli_kw > expected
          ? line.loss_milli_kw - expected
          : expected - line.loss_milli_kw;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "loss_milli_kw";
  return "loss_milli_kw=" +
         std::to_string(line.loss_milli_kw) +
         ":load_times_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string line_signature168(
    const Line168& line) {
  const std::string low = line.from_bus < line.to_bus
                              ? line.from_bus
                              : line.to_bus;
  const std::string high = line.from_bus < line.to_bus
                               ? line.to_bus
                               : line.from_bus;
  return low + "|" + high + "|" +
         line_kind_name168(line.kind) + "|" +
         conductor_name168(line.conductor) + "|" +
         std::to_string(line.length_milli_km) + "|" +
         std::to_string(line.circuit_count_milli) + "|" +
         std::to_string(line.conductor_section_milli_mm2) + "|" +
         std::to_string(line.voltage_rating_milli_kv) + "|" +
         std::to_string(line.loss_share_milli_permille) + "|" +
         std::to_string(line.load_milli_kw) + "|" +
         std::to_string(line.capacity_milli_kw) + "|" +
         std::to_string(line.loss_milli_kw);
}
}  // namespace detail

inline std::vector<Diagnostic168> diagnostics168(
    const State168& state) {
  std::vector<Diagnostic168> out;
  if (state.grids.size() > state.capacity) {
    out.push_back(detail::make_diagnostic168(
        DiagnosticKind168::CapacityExceeded, "grids",
        "grids", "capacity", state.grids.size(), 0,
        "grids=" + std::to_string(state.grids.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_grids;
  for (std::size_t i = 0; i < state.grids.size(); ++i) {
    const Grid168& grid = state.grids[i];
    if (!seen_grids.insert(grid.id).second) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::DuplicateGridId, "grid",
          grid.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank168(grid.name)) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::EmptyGridName, "grid",
          grid.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain168& domain :
         detail::grid_domains168(grid)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::ParameterOutOfRange, "grid",
          grid.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict168(grid, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::CategoryConflict, "grid",
          grid.id, conflict_field, i, 0,
          std::string("category=") +
              category_name168(grid.category) + ":" +
              conflict));
    }
    if (energy_residual168(grid) != 0) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::PowerImbalance, "grid",
          grid.id, "generation_milli_kwh_day", i, 0,
          "generation_milli_kwh_day=" +
              std::to_string(grid.generation_milli_kwh_day) +
              ":consumption_milli_kwh_day=" +
              std::to_string(grid.consumption_milli_kwh_day) +
              ":losses_milli_kwh_day=" +
              std::to_string(
                  grid.losses_milli_kwh_day) +
              ":residual=" +
              std::to_string(energy_residual168(grid)) +
              ":expected=generation_equals_consumption_plus_losses"));
    }
    if (grid.daily_demand_milli_kwh >
        grid.daily_capacity_milli_kwh) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::CapacityExceeded, "grid",
          grid.id, "daily_capacity_milli_kwh", i, 0,
          "daily_demand_milli_kwh=" +
              std::to_string(
                  grid.daily_demand_milli_kwh) +
              ":daily_capacity_milli_kwh=" +
              std::to_string(
                  grid.daily_capacity_milli_kwh)));
    }
    // Bus table.
    std::set<std::string> bus_ids;
    for (const Bus168& bus : grid.buses)
      bus_ids.insert(bus.id);
    std::set<std::string> seen_buses;
    for (std::size_t s = 0; s < grid.buses.size(); ++s) {
      const Bus168& bus = grid.buses[s];
      if (!seen_buses.insert(bus.id).second) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::DuplicateBusId, "bus",
            grid.id, bus.id + ":id", i, s,
            "bus=" + bus.id + ":row=" + std::to_string(s)));
        continue;  // duplicate buses not re-diagnosed
      }
      for (const detail::ParamDomain168& domain :
           detail::bus_domains168(bus)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::ParameterOutOfRange, "bus",
            grid.id, bus.id + ":" + domain.field, i, s,
            "bus=" + bus.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = bus_degree168(grid, bus.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::IsolatedBus, "bus", grid.id,
            bus.id + ":degree", i, s,
            "bus=" + bus.id + ":kind=" +
                bus_kind_name168(bus.kind) +
                ":degree=0:expected=line_touches_bus"));
      } else if (bus.kind == BusKind168::Meter &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "bus",
            grid.id, bus.id + ":kind", i, s,
            "bus=" + bus.id + ":kind=meter:degree=" +
                std::to_string(degree) +
                ":expected=meter_degree_one"));
      } else if (bus.kind == BusKind168::Junction &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "bus",
            grid.id, bus.id + ":kind", i, s,
            "bus=" + bus.id + ":kind=junction:degree=" +
                std::to_string(degree) +
                ":expected=junction_degree_at_least_two"));
      }
      // Dispatch sign must agree with the bus kind:
      // generator >= 0, load <= 0, passive kinds
      // exactly 0, storage either (charge negative,
      // discharge positive).
      const bool passive =
          bus.kind != BusKind168::Generator &&
          bus.kind != BusKind168::Load &&
          bus.kind != BusKind168::Storage;
      if ((bus.kind == BusKind168::Generator &&
           bus.dispatch_milli_kw < 0) ||
          (bus.kind == BusKind168::Load &&
           bus.dispatch_milli_kw > 0) ||
          (passive && bus.dispatch_milli_kw != 0)) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "bus",
            grid.id, bus.id + ":dispatch_milli_kw", i, s,
            "bus=" + bus.id + ":kind=" +
                bus_kind_name168(bus.kind) +
                ":dispatch_milli_kw=" +
                std::to_string(bus.dispatch_milli_kw) +
                ":expected=dispatch_sign_matches_kind"));
      }
      if (bus.dispatch_milli_kw >
              bus.power_capacity_milli_kw ||
          bus.dispatch_milli_kw <
              -bus.power_capacity_milli_kw) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::CapacityExceeded, "bus",
            grid.id, bus.id + ":power_capacity_milli_kw",
            i, s,
            "bus=" + bus.id + ":dispatch_milli_kw=" +
                std::to_string(bus.dispatch_milli_kw) +
                ":power_capacity_milli_kw=" +
                std::to_string(bus.power_capacity_milli_kw)));
      }
      if (bus.kind != BusKind168::Storage &&
          (bus.stored_energy_milli_kwh != 0 ||
           bus.energy_capacity_milli_kwh != 0)) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "bus",
            grid.id, bus.id + ":stored_energy_milli_kwh",
            i, s,
            "bus=" + bus.id + ":kind=" +
                bus_kind_name168(bus.kind) +
                ":stored_energy_milli_kwh=" +
                std::to_string(bus.stored_energy_milli_kwh) +
                ":energy_capacity_milli_kwh=" +
                std::to_string(
                    bus.energy_capacity_milli_kwh) +
                ":expected=storage_bus_only"));
      }
      if (bus.kind == BusKind168::Storage &&
          bus.dispatch_milli_kw != 0 &&
          bus.energy_capacity_milli_kwh == 0) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "bus",
            grid.id, bus.id + ":energy_capacity_milli_kwh",
            i, s,
            "bus=" + bus.id +
                ":kind=storage:dispatch_milli_kw=" +
                std::to_string(bus.dispatch_milli_kw) +
                ":energy_capacity_milli_kwh=0"
                ":expected=energy_capacity_for_dispatch"));
      }
      if (bus.stored_energy_milli_kwh >
          bus.energy_capacity_milli_kwh) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::CapacityExceeded, "bus",
            grid.id, bus.id + ":energy_capacity_milli_kwh",
            i, s,
            "bus=" + bus.id +
                ":stored_energy_milli_kwh=" +
                std::to_string(bus.stored_energy_milli_kwh) +
                ":energy_capacity_milli_kwh=" +
                std::to_string(
                    bus.energy_capacity_milli_kwh)));
      }
    }
    // Line table.
    std::set<std::string> seen_lines;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < grid.lines.size(); ++s) {
      const Line168& line = grid.lines[s];
      if (!seen_lines.insert(line.id).second) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::DuplicateLine, "line",
            grid.id, line.id + ":id", i, s,
            "line=" + line.id +
                ":row=" + std::to_string(s) +
                ":duplicate_line_id"));
        continue;  // duplicate lines not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::line_signature168(line))
               .second) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::DuplicateLine, "line",
            grid.id, line.id + ":signature", i, s,
            "line=" + line.id + ":from_bus=" +
                line.from_bus + ":to_bus=" +
                line.to_bus + ":duplicate_signature"));
      }
      for (const detail::ParamDomain168& domain :
           detail::line_domains168(line)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::ParameterOutOfRange, "line",
            grid.id, line.id + ":" + domain.field, i, s,
            "line=" + line.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string line_field;
      const std::string line_conflict =
          detail::line_conflict168(grid, line,
                                      &line_field);
      if (!line_conflict.empty()) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::TopologyConflict, "line",
            grid.id, line.id + ":" + line_field, i, s,
            "line=" + line.id + ":" + line_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::loss_conflict168(line,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::LossConflict, "line",
            grid.id, line.id + ":" + loss_field, i, s,
            "line=" + line.id + ":" + loss));
      }
      if (line.load_milli_kw >
          line.capacity_milli_kw) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::CapacityExceeded, "line",
            grid.id,
            line.id + ":capacity_milli_kw", i, s,
            "line=" + line.id +
                ":load_milli_kw=" +
                std::to_string(line.load_milli_kw) +
                ":capacity_milli_kw=" +
                std::to_string(
                    line.capacity_milli_kw)));
      }
      const bool from_missing =
          bus_ids.find(line.from_bus) == bus_ids.end();
      const bool to_missing =
          bus_ids.find(line.to_bus) == bus_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic168(
            DiagnosticKind168::DanglingBus, "line",
            grid.id,
            line.id + ":" +
                (from_missing ? "from_bus" : "to_bus"),
            i, s,
            "line=" + line.id +
                ":from_bus=" + line.from_bus +
                ":to_bus=" + line.to_bus +
                ":expected=bus_id_in_grid"));
      }
    }
    const std::size_t components = component_count168(grid);
    if (components > 1) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::DisconnectedComponent, "grid",
          grid.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (grid.buses.size() > state.max_buses_per_grid) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::CapacityExceeded, "grid",
          grid.id, "buses", i, grid.buses.size(),
          "buses=" + std::to_string(grid.buses.size()) +
              ":max_buses_per_grid=" +
              std::to_string(state.max_buses_per_grid)));
    }
    if (grid.lines.size() >
        state.max_lines_per_grid) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::CapacityExceeded, "grid",
          grid.id, "lines", i, grid.lines.size(),
          "lines=" +
              std::to_string(grid.lines.size()) +
              ":max_lines_per_grid=" +
              std::to_string(state.max_lines_per_grid)));
    }
    const std::int64_t total = total_length168(grid);
    if (total > state.max_total_length_per_grid) {
      out.push_back(detail::make_diagnostic168(
          DiagnosticKind168::CapacityExceeded, "grid",
          grid.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_grid=" +
              std::to_string(state.max_total_length_per_grid)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count168(const State168& state) {
  return diagnostics168(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, flow imbalance, any
// bus or line defect, dangling meter,
// isolated bus, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason168(
    const State168& state, const std::string& grid_id) {
  std::size_t rows = 0;
  for (const Grid168& row : state.grids)
    if (row.id == grid_id) ++rows;
  if (rows > 1) return "DuplicateGridId";
  for (const Diagnostic168& diagnostic :
       diagnostics168(state)) {
    if (diagnostic.subject != grid_id) continue;
    if (diagnostic.kind == DiagnosticKind168::EmptyGridName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind168::DuplicateGridId)
      continue;
    return diagnostic_kind_name168(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct GridEvaluation168 {
  std::string grid_id;
  bool known = false;
  bool withheld = true;
  Category168 category = Category168::Distribution;
  std::size_t bus_count = 0;     // distinct buses
  std::size_t line_count = 0;  // distinct lines
  std::size_t component_count = 0;
  std::size_t junction_count = 0;
  std::size_t generator_count = 0;
  std::size_t load_count = 0;
  std::size_t storage_count = 0;
  std::int64_t total_dispatch_milli_kw = 0;
  std::int64_t total_stored_energy_milli_kwh = 0;
  std::int64_t total_energy_capacity_milli_kwh = 0;
  std::int64_t storage_charge_permille = 0;
  std::size_t distinct_bus_kind_count = 0;
  std::size_t distinct_line_kind_count = 0;
  std::size_t distinct_conductor_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_line_load_milli_kw = 0;
  std::int64_t total_line_capacity_milli_kw = 0;
  std::int64_t mean_voltage_rating_milli_kv = 0;
  std::int64_t mean_circuit_count_milli = 0;
  std::int64_t energy_residual_milli_kwh_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline GridEvaluation168 evaluate_grid168(
    const State168& state, const std::string& grid_id) {
  GridEvaluation168 evaluation;
  evaluation.grid_id = grid_id;
  const Grid168* grid = state.find_grid(grid_id);
  if (grid == nullptr) {
    evaluation.status = detail::err168(
        "EvaluationWithheld",
        "grid=" + grid_id + ":reason=UnknownGrid");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = grid->category;
  evaluation.bus_count = distinct_buses168(*grid).size();
  evaluation.line_count =
      distinct_lines168(*grid).size();
  evaluation.component_count = component_count168(*grid);
  evaluation.junction_count =
      bus_kind_count168(*grid, BusKind168::Junction);
  evaluation.generator_count =
      bus_kind_count168(*grid, BusKind168::Generator);
  evaluation.load_count =
      bus_kind_count168(*grid, BusKind168::Load);
  evaluation.storage_count =
      bus_kind_count168(*grid, BusKind168::Storage);
  for (const Bus168* bus : distinct_buses168(*grid)) {
    evaluation.total_dispatch_milli_kw +=
        bus->dispatch_milli_kw;
    evaluation.total_stored_energy_milli_kwh +=
        bus->stored_energy_milli_kwh;
    evaluation.total_energy_capacity_milli_kwh +=
        bus->energy_capacity_milli_kwh;
  }
  if (evaluation.total_energy_capacity_milli_kwh > 0)
    evaluation.storage_charge_permille =
        evaluation.total_stored_energy_milli_kwh * 1000 /
        evaluation.total_energy_capacity_milli_kwh;
  evaluation.distinct_bus_kind_count =
      distinct_bus_kind_count168(*grid);
  evaluation.distinct_line_kind_count =
      distinct_line_kind_count168(*grid);
  evaluation.distinct_conductor_count =
      distinct_conductor_count168(*grid);
  evaluation.total_length_milli_km = total_length168(*grid);
  evaluation.total_line_load_milli_kw =
      total_line_load168(*grid);
  evaluation.total_line_capacity_milli_kw =
      total_line_capacity168(*grid);
  evaluation.mean_voltage_rating_milli_kv =
      mean_voltage_rating168(*grid);
  evaluation.mean_circuit_count_milli =
      mean_circuit_count168(*grid);
  evaluation.energy_residual_milli_kwh_day =
      energy_residual168(*grid);
  evaluation.demand_ratio_permille =
      demand_ratio_permille168(*grid);
  evaluation.connectivity_permille =
      connectivity_permille168(*grid);
  evaluation.health_permille = health_permille168(*grid);
  const std::string reason =
      detail::withheld_reason168(state, grid_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err168(
        "EvaluationWithheld",
        "grid=" + grid_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct GridRow168 {
  std::string grid_id;
  std::string name;
  std::string category;
  std::int64_t service_area_milli_km2 = 0;
  std::int64_t frequency_milli_hz = 0;
  std::int64_t daily_demand_milli_kwh = 0;
  std::size_t bus_count = 0;
  std::size_t line_count = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<GridRow168> grid_rows168(
    const State168& state) {
  const std::vector<Diagnostic168> diagnostics =
      diagnostics168(state);
  std::vector<GridRow168> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.grids.size(); ++i) {
    const Grid168& grid = state.grids[i];
    GridRow168 row;
    row.grid_id = grid.id;
    row.name = grid.name;
    row.category = category_name168(grid.category);
    row.service_area_milli_km2 = grid.service_area_milli_km2;
    row.frequency_milli_hz = grid.frequency_milli_hz;
    row.daily_demand_milli_kwh =
        grid.daily_demand_milli_kwh;
    row.bus_count = distinct_buses168(grid).size();
    row.line_count = distinct_lines168(grid).size();
    row.connectivity_permille =
        connectivity_permille168(grid);
    row.demand_ratio_permille =
        demand_ratio_permille168(grid);
    row.status = "ok";
    for (const Diagnostic168& diagnostic : diagnostics) {
      if (diagnostic.subject == grid.id &&
          diagnostic.index == i &&
          diagnostic.entity != "grids") {
        row.status = diagnostic_kind_name168(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(grid.id).second && row.status == "ok")
      row.status = "DuplicateGridId";
    rows.push_back(row);
  }
  return rows;
}

struct LineRow168 {
  std::string grid_id;
  std::string line_id;
  std::string kind;
  std::string conductor;
  std::string from_bus;
  std::string to_bus;
  std::int64_t length_milli_km = 0;
  std::int64_t voltage_rating_milli_kv = 0;
  std::int64_t load_milli_kw = 0;
  std::string status;
};

inline std::vector<LineRow168> line_rows168(
    const State168& state) {
  const std::vector<Diagnostic168> diagnostics =
      diagnostics168(state);
  std::vector<LineRow168> rows;
  std::set<std::string> seen_grids;
  for (std::size_t i = 0; i < state.grids.size(); ++i) {
    const Grid168& grid = state.grids[i];
    const bool duplicate_grid =
        !seen_grids.insert(grid.id).second;
    for (std::size_t s = 0; s < grid.lines.size(); ++s) {
      const Line168& line = grid.lines[s];
      LineRow168 row;
      row.grid_id = grid.id;
      row.line_id = line.id;
      row.kind = line_kind_name168(line.kind);
      row.conductor = conductor_name168(line.conductor);
      row.from_bus = line.from_bus;
      row.to_bus = line.to_bus;
      row.length_milli_km = line.length_milli_km;
      row.voltage_rating_milli_kv = line.voltage_rating_milli_kv;
      row.load_milli_kw = line.load_milli_kw;
      row.status = duplicate_grid ? "DuplicateGridId"
                                     : "ok";
      if (!duplicate_grid) {
        for (const Diagnostic168& diagnostic : diagnostics) {
          if (diagnostic.entity == "line" &&
              diagnostic.subject == grid.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name168(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary168 {
  std::size_t grid_count = 0;
  std::size_t distinct_grid_count = 0;
  std::size_t bus_count = 0;     // distinct grids/buses
  std::size_t line_count = 0;  // distinct lines
  // Known contributions of distinct grids (a
  // withheld grid still contributes its authored
  // numbers here, as in road167; the per-grid
  // evaluation is what withholds).
  std::int64_t total_daily_demand_milli_kwh = 0;
  std::int64_t mean_daily_demand_milli_kwh = 0;
  std::int64_t total_service_area_milli_km2 = 0;
  std::int64_t mean_service_area_milli_km2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_consumption_milli_kwh_day = 0;
  std::int64_t total_generation_milli_kwh_day = 0;
  std::int64_t total_losses_milli_kwh_day = 0;
  std::int64_t total_stored_energy_milli_kwh = 0;
  std::int64_t total_energy_capacity_milli_kwh = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t withheld_grid_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t grid_diag_count = 0;
  std::size_t bus_diag_count = 0;
  std::size_t line_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary168 summary168(const State168& state) {
  Summary168 summary;
  summary.grid_count = state.grids.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::set<std::string> seen;
  for (const Grid168& grid : state.grids) {
    if (!seen.insert(grid.id).second) continue;
    ++summary.distinct_grid_count;
    summary.bus_count += distinct_buses168(grid).size();
    summary.line_count +=
        distinct_lines168(grid).size();
    summary.total_daily_demand_milli_kwh +=
        grid.daily_demand_milli_kwh;
    summary.total_service_area_milli_km2 +=
        grid.service_area_milli_km2;
    summary.total_length_milli_km += total_length168(grid);
    summary.total_consumption_milli_kwh_day +=
        grid.consumption_milli_kwh_day;
    summary.total_generation_milli_kwh_day +=
        grid.generation_milli_kwh_day;
    summary.total_losses_milli_kwh_day +=
        grid.losses_milli_kwh_day;
    for (const Bus168* bus : distinct_buses168(grid)) {
      summary.total_stored_energy_milli_kwh +=
          bus->stored_energy_milli_kwh;
      summary.total_energy_capacity_milli_kwh +=
          bus->energy_capacity_milli_kwh;
    }
    temperature_sum += grid.temperature_milli_c;
    connectivity_sum += connectivity_permille168(grid);
    if (evaluate_grid168(state, grid.id).withheld)
      ++summary.withheld_grid_count;
  }
  if (summary.distinct_grid_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_grid_count);
    summary.mean_daily_demand_milli_kwh =
        summary.total_daily_demand_milli_kwh / distinct;
    summary.mean_service_area_milli_km2 =
        summary.total_service_area_milli_km2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  const std::vector<Diagnostic168> diagnostics =
      diagnostics168(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic168& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind168::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "line")
      ++summary.line_diag_count;
    else if (diagnostic.entity == "bus")
      ++summary.bus_diag_count;
    else
      ++summary.grid_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven grid rows / ten distinct, 60 distinct
// buses, 50 distinct lines, exactly six
// diagnostics: broken_line authors a zero length
// on its trunk line (ParameterOutOfRange);
// renewableless_microgrid authors a renewable
// share under the microgrid window
// (CategoryConflict); imbalanced_distribution
// authors generation above consumption plus
// losses (PowerImbalance); dangling_distribution
// authors a spur line into a bus that does not
// exist (DanglingBus); disconnected_distribution
// authors two touched components with no line
// between them (DisconnectedComponent); a
// duplicate north_transmission row stands last
// (DuplicateGridId). north_transmission,
// city_distribution, campus_microgrid,
// village_residential and dc_link are clean.
// Known total daily demand 380000000 milli kWh,
// mean daily demand 38000000, total service area
// 51050000 milli km^2, total line length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct grids; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the renewable share
// into the microgrid window, rebalances
// consumption to generation minus losses,
// repoints the dangling spur at the generator
// bus, authors a placeholder tie line between
// the two components and drops the duplicate row
// (all disclosed): summary ok, ten grids, 60
// buses, 51 lines, total length 219001 milli km,
// total consumption 390000000 milli kWh per day,
// mean connectivity 856 permille.
inline State168 make_demo_state168() {
  State168 state;
  state.capacity = 64;
  state.max_buses_per_grid = 128;
  state.max_lines_per_grid = 256;
  state.max_total_length_per_grid = 100000000;

  // Standard six-bus / five-line grid: generator,
  // substation, transformer, load, storage and
  // meter buses; trunk, transformer_link, feeder
  // (trunk outside feeder categories), tie and
  // spur lines. Total length 23000 milli km.
  const auto standard = [](const char* id, Category168 category,
                           std::int64_t nominal,
                           std::int64_t area,
                           std::int64_t frequency,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t generation,
                           std::int64_t consumption,
                           std::int64_t losses,
                           std::int64_t renewable,
                           std::int64_t temperature) {
    Grid168 grid = make_grid168(
        id, id, category, nominal, area, frequency, demand,
        capacity, generation, consumption, losses, renewable,
        temperature);
    const bool feeder_ok =
        category == Category168::Distribution ||
        category == Category168::Microgrid ||
        category == Category168::Residential ||
        category == Category168::Commercial;
    const bool hvdc = category == Category168::Hvdc;
    const std::int64_t share = hvdc ? 10000 : 20000;
    const std::int64_t loss = 1000000 * share / 1000000;
    const Conductor168 main_conductor =
        hvdc ? Conductor168::DcCable
             : (category == Category168::Transmission
                    ? Conductor168::Acsr
                    : Conductor168::Copper);
    const Conductor168 tie_conductor =
        hvdc ? Conductor168::DcCable : Conductor168::Acsr;
    grid.buses.push_back(make_bus168(
        "gen_bus", "Generator bus", BusKind168::Generator,
        -12000000, 0, nominal, 5000000, 4000000));
    grid.buses.push_back(make_bus168(
        "sub_bus", "Substation bus", BusKind168::Substation,
        -4000000, 0, nominal, 6000000, 0));
    grid.buses.push_back(make_bus168(
        "xfmr_bus", "Transformer bus",
        BusKind168::Transformer, 0, 0, nominal, 4000000, 0));
    grid.buses.push_back(make_bus168(
        "load_bus", "Load bus", BusKind168::Load, 6000000, 0,
        nominal, 3000000, -2500000));
    grid.buses.push_back(make_bus168(
        "store_bus", "Storage bus", BusKind168::Storage,
        -4000000, 6000000, nominal, 1000000, -500000, 2000000,
        4000000));
    grid.buses.push_back(make_bus168(
        "meter_bus", "Meter bus", BusKind168::Meter, 10000000,
        0, nominal, 1000000, 0));
    grid.lines.push_back(make_line168(
        "gen_trunk", "Generator trunk", LineKind168::Trunk,
        main_conductor, "gen_bus", "sub_bus", 12000, 2000,
        70000, nominal, share, 1000000, 2000000, loss));
    grid.lines.push_back(make_line168(
        "xfmr_link", "Transformer link",
        LineKind168::TransformerLink,
        hvdc ? Conductor168::DcCable : Conductor168::Aluminum,
        "sub_bus", "xfmr_bus", 2000, 2000, 70000, nominal,
        share, 1000000, 2000000, loss));
    grid.lines.push_back(make_line168(
        "load_feed", "Load feed",
        feeder_ok ? LineKind168::Feeder : LineKind168::Trunk,
        main_conductor, "xfmr_bus", "load_bus", 5000, 2000,
        70000, nominal, share, 1000000, 2000000, loss));
    grid.lines.push_back(make_line168(
        "store_tie", "Storage tie", LineKind168::Tie,
        tie_conductor, "sub_bus", "store_bus", 3000, 2000,
        70000, nominal, share, 1000000, 2000000, loss));
    grid.lines.push_back(make_line168(
        "meter_spur", "Meter spur", LineKind168::Spur,
        hvdc ? Conductor168::DcCable
             : (category == Category168::Transmission
                    ? Conductor168::Steel
                    : Conductor168::Copper),
        "load_bus", "meter_bus", 1000, 2000, 70000, nominal,
        share, 1000000, 2000000, loss));
    return grid;
  };

  Grid168 north = standard(
      "north_transmission", Category168::Transmission, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Grid168 city = standard(
      "city_distribution", Category168::Distribution, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Grid168 campus = standard(
      "campus_microgrid", Category168::Microgrid, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Grid168 village = standard(
      "village_residential", Category168::Residential, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Grid168 dc = standard(
      "dc_link", Category168::Hvdc, 500000, 10000000, 0,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Grid168 broken = standard(
      "broken_line", Category168::Distribution, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.lines[0].length_milli_km = 0;
  Grid168 renewableless = standard(
      "renewableless_microgrid", Category168::Microgrid, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Grid168 imbalanced = standard(
      "imbalanced_distribution", Category168::Distribution,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Grid168 dangling = standard(
      "dangling_distribution", Category168::Distribution,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.lines.push_back(make_line168(
      "ghost_spur", "Ghost spur", LineKind168::Spur,
      Conductor168::Copper, "sub_bus", "ghost_bus", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Grid168 split = standard(
      "disconnected_distribution", Category168::Distribution,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // lines: gen/sub/xfmr and load/store/meter (the
  // dangling grid carries the sixth line, so the
  // demo still totals fifty lines).
  split.lines.erase(split.lines.begin() + 2);
  split.lines[2].from_bus = "load_bus";
  split.lines[2].to_bus = "store_bus";
  split.lines[3].from_bus = "store_bus";
  split.lines[3].to_bus = "meter_bus";

  state.grids.push_back(north);
  state.grids.push_back(city);
  state.grids.push_back(campus);
  state.grids.push_back(village);
  state.grids.push_back(dc);
  state.grids.push_back(broken);
  state.grids.push_back(renewableless);
  state.grids.push_back(imbalanced);
  state.grids.push_back(dangling);
  state.grids.push_back(split);
  state.grids.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte168(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text168(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte168(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text168(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte168(static_cast<unsigned char>(c)))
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
    if (safe_byte168(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines168(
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
inline std::vector<std::string> split_fields168(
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
inline bool field_value168(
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
inline bool parse_u64_168(const std::string& text,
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
inline bool parse_i64_168(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_168(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag168(const std::string& text, bool* out) {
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
inline std::string malformed168(const std::string& where) {
  return err168("Malformed", where);
}
inline bool category_from168(const std::string& name,
                             Category168* out) {
  const Category168 all[] = {
      Category168::Transmission,   Category168::Distribution,
      Category168::Microgrid, Category168::Residential,
      Category168::Islanded,     Category168::Hvdc,
      Category168::Commercial,    Category168::Emergency};
  for (Category168 value : all)
    if (name == category_name168(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool bus_kind_from168(const std::string& name,
                              BusKind168* out) {
  const BusKind168 all[] = {
      BusKind168::Junction,    BusKind168::Meter,
      BusKind168::Transformer,      BusKind168::Switch,
      BusKind168::Substation, BusKind168::Generator,
      BusKind168::Load,      BusKind168::Storage};
  for (BusKind168 value : all)
    if (name == bus_kind_name168(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool line_kind_from168(const std::string& name,
                                 LineKind168* out) {
  const LineKind168 all[] = {
      LineKind168::Trunk, LineKind168::Feeder,
      LineKind168::Tie, LineKind168::TransformerLink,
      LineKind168::Underground,   LineKind168::Spur};
  for (LineKind168 value : all)
    if (name == line_kind_name168(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool conductor_from168(const std::string& name,
                            Conductor168* out) {
  const Conductor168 all[] = {
      Conductor168::Copper, Conductor168::Aluminum,
      Conductor168::Acsr,  Conductor168::Steel,
      Conductor168::DcCable,    Conductor168::Busbar};
  for (Conductor168 value : all)
    if (name == conductor_name168(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_line168(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed168(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_168(line.substr(prefix.size()), &parsed)) {
    *error = malformed168(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed168(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize168(const State168& state) {
  std::string out = "weftforge-power168 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_buses_per_grid=" +
         std::to_string(state.max_buses_per_grid);
  out += " max_lines_per_grid=" +
         std::to_string(state.max_lines_per_grid);
  out += " max_total_length_per_grid=" +
         std::to_string(state.max_total_length_per_grid);
  out += "\n";
  out += "grids count=" +
         std::to_string(state.grids.size()) + "\n";
  for (const Grid168& grid : state.grids) {
    out += "grid id=" + grid.id;
    out += " name=" + detail::encode_text168(grid.name);
    out += " category=";
    out += category_name168(grid.category);
    out += " nominal_voltage_milli_kv=" +
           std::to_string(grid.nominal_voltage_milli_kv);
    out += " service_area_milli_km2=" +
           std::to_string(grid.service_area_milli_km2);
    out += " frequency_milli_hz=" +
           std::to_string(grid.frequency_milli_hz);
    out += " daily_demand_milli_kwh=" +
           std::to_string(grid.daily_demand_milli_kwh);
    out += " daily_capacity_milli_kwh=" +
           std::to_string(
               grid.daily_capacity_milli_kwh);
    out += " generation_milli_kwh_day=" +
           std::to_string(grid.generation_milli_kwh_day);
    out += " consumption_milli_kwh_day=" +
           std::to_string(grid.consumption_milli_kwh_day);
    out += " losses_milli_kwh_day=" +
           std::to_string(grid.losses_milli_kwh_day);
    out += " renewable_share_milli_permille=" +
           std::to_string(grid.renewable_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(grid.temperature_milli_c);
    out += " buses=" + std::to_string(grid.buses.size());
    out += " lines=" +
           std::to_string(grid.lines.size());
    out += "\n";
    for (const Bus168& bus : grid.buses) {
      out += "bus id=" + bus.id;
      out += " name=" + detail::encode_text168(bus.name);
      out += " kind=";
      out += bus_kind_name168(bus.kind);
      out += " x_milli_m=" + std::to_string(bus.x_milli_m);
      out += " y_milli_m=" + std::to_string(bus.y_milli_m);
      out += " voltage_milli_kv=" +
             std::to_string(bus.voltage_milli_kv);
      out += " power_capacity_milli_kw=" +
             std::to_string(bus.power_capacity_milli_kw);
      out += " dispatch_milli_kw=" +
             std::to_string(bus.dispatch_milli_kw);
      out += " stored_energy_milli_kwh=" +
             std::to_string(bus.stored_energy_milli_kwh);
      out += " energy_capacity_milli_kwh=" +
             std::to_string(bus.energy_capacity_milli_kwh);
      out += "\n";
    }
    for (const Line168& line : grid.lines) {
      out += "line id=" + line.id;
      out += " name=" + detail::encode_text168(line.name);
      out += " kind=";
      out += line_kind_name168(line.kind);
      out += " conductor=";
      out += conductor_name168(line.conductor);
      out += " from_bus=" + line.from_bus;
      out += " to_bus=" + line.to_bus;
      out += " length_milli_km=" +
             std::to_string(line.length_milli_km);
      out += " circuit_count_milli=" +
             std::to_string(line.circuit_count_milli);
      out += " conductor_section_milli_mm2=" +
             std::to_string(line.conductor_section_milli_mm2);
      out += " voltage_rating_milli_kv=" +
             std::to_string(line.voltage_rating_milli_kv);
      out += " loss_share_milli_permille=" +
             std::to_string(line.loss_share_milli_permille);
      out += " load_milli_kw=" +
             std::to_string(line.load_milli_kw);
      out += " capacity_milli_kw=" +
             std::to_string(line.capacity_milli_kw);
      out += " loss_milli_kw=" +
             std::to_string(line.loss_milli_kw);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// bus / line defects) round-trip as
// diagnostics.
inline std::string deserialize168(const std::string& text,
                                  State168* target) {
  if (target == nullptr)
    return detail::err168("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines168(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-power168 1")
    return detail::malformed168("header");
  State168 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields168(next());
    std::string authored;
    std::string capacity;
    std::string max_buses;
    std::string max_lines;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value168(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value168(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value168(fields, 3,
                                "max_buses_per_grid",
                                &max_buses) ||
        !detail::field_value168(fields, 4,
                                "max_lines_per_grid",
                                &max_lines) ||
        !detail::field_value168(
            fields, 5, "max_total_length_per_grid",
            &max_length))
      return detail::malformed168("settings");
    bool authored_only = false;
    if (!detail::parse_flag168(authored, &authored_only))
      return detail::malformed168("settings_authored_only");
    if (!authored_only)
      return detail::err168("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_168(capacity, &parsed) ||
        parsed > kMaxGrids168)
      return detail::malformed168("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_168(max_buses, &parsed) ||
        parsed > kMaxBusesPerGrid168)
      return detail::malformed168("settings_max_buses");
    candidate.max_buses_per_grid =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_168(max_lines, &parsed) ||
        parsed > kMaxLinesPerGrid168)
      return detail::malformed168("settings_max_lines");
    candidate.max_lines_per_grid =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_168(
            max_length, &candidate.max_total_length_per_grid))
      return detail::malformed168("settings_max_length");
  }
  std::size_t grid_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line168(next(), "grids",
                                     kMaxGrids168,
                                     &grid_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < grid_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields168(next());
    if (fields.size() != 16 || fields[0] != "grid")
      return detail::malformed168("grid_shape");
    Grid168 grid;
    std::string value;
    if (!detail::field_value168(fields, 1, "id", &grid.id))
      return detail::malformed168("grid_id_field");
    if (!detail::field_value168(fields, 2, "name", &value) ||
        !detail::decode_text168(value, &grid.name))
      return detail::malformed168("grid_name_escape");
    if (!detail::field_value168(fields, 3, "category",
                                &value) ||
        !detail::category_from168(value, &grid.category))
      return detail::malformed168("grid_category");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value168(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_168(value, out);
    };
    if (!number(4, "nominal_voltage_milli_kv",
                &grid.nominal_voltage_milli_kv))
      return detail::malformed168("grid_nominal_voltage");
    if (!number(5, "service_area_milli_km2",
                &grid.service_area_milli_km2))
      return detail::malformed168("grid_service_area");
    if (!number(6, "frequency_milli_hz",
                &grid.frequency_milli_hz))
      return detail::malformed168("grid_frequency");
    if (!number(7, "daily_demand_milli_kwh",
                &grid.daily_demand_milli_kwh))
      return detail::malformed168("grid_daily_demand");
    if (!number(8, "daily_capacity_milli_kwh",
                &grid.daily_capacity_milli_kwh))
      return detail::malformed168("grid_daily_capacity");
    if (!number(9, "generation_milli_kwh_day",
                &grid.generation_milli_kwh_day))
      return detail::malformed168("grid_generation");
    if (!number(10, "consumption_milli_kwh_day",
                &grid.consumption_milli_kwh_day))
      return detail::malformed168("grid_consumption");
    if (!number(11, "losses_milli_kwh_day",
                &grid.losses_milli_kwh_day))
      return detail::malformed168("grid_losses");
    if (!number(12, "renewable_share_milli_permille",
                &grid.renewable_share_milli_permille))
      return detail::malformed168("grid_renewable_share");
    if (!number(13, "temperature_milli_c",
                &grid.temperature_milli_c))
      return detail::malformed168("grid_temperature");
    std::uint64_t bus_count = 0;
    if (!detail::field_value168(fields, 14, "buses", &value) ||
        !detail::parse_u64_168(value, &bus_count) ||
        bus_count > kMaxBusesPerGrid168)
      return detail::malformed168("grid_bus_count");
    std::uint64_t line_count = 0;
    if (!detail::field_value168(fields, 15, "lines",
                                &value) ||
        !detail::parse_u64_168(value, &line_count) ||
        line_count > kMaxLinesPerGrid168)
      return detail::malformed168("grid_line_count");
    for (std::uint64_t s = 0; s < bus_count; ++s) {
      const std::vector<std::string> bus_fields =
          detail::split_fields168(next());
      if (bus_fields.size() != 11 || bus_fields[0] != "bus")
        return detail::malformed168("bus_shape");
      Bus168 bus;
      if (!detail::field_value168(bus_fields, 1, "id",
                                  &bus.id))
        return detail::malformed168("bus_id_field");
      if (!detail::field_value168(bus_fields, 2, "name",
                                  &value) ||
          !detail::decode_text168(value, &bus.name))
        return detail::malformed168("bus_name_escape");
      if (!detail::field_value168(bus_fields, 3, "kind",
                                  &value) ||
          !detail::bus_kind_from168(value, &bus.kind))
        return detail::malformed168("bus_kind");
      const auto bus_number =
          [&bus_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value168(bus_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_168(value, out);
          };
      if (!bus_number(4, "x_milli_m", &bus.x_milli_m))
        return detail::malformed168("bus_x");
      if (!bus_number(5, "y_milli_m", &bus.y_milli_m))
        return detail::malformed168("bus_y");
      if (!bus_number(6, "voltage_milli_kv",
                       &bus.voltage_milli_kv))
        return detail::malformed168("bus_voltage");
      if (!bus_number(7, "power_capacity_milli_kw",
                       &bus.power_capacity_milli_kw))
        return detail::malformed168("bus_power_capacity");
      if (!bus_number(8, "dispatch_milli_kw",
                       &bus.dispatch_milli_kw))
        return detail::malformed168("bus_dispatch");
      if (!bus_number(9, "stored_energy_milli_kwh",
                       &bus.stored_energy_milli_kwh))
        return detail::malformed168("bus_stored_energy");
      if (!bus_number(10, "energy_capacity_milli_kwh",
                       &bus.energy_capacity_milli_kwh))
        return detail::malformed168("bus_energy_capacity");
      grid.buses.push_back(bus);
    }
    for (std::uint64_t s = 0; s < line_count; ++s) {
      const std::vector<std::string> line_fields =
          detail::split_fields168(next());
      if (line_fields.size() != 15 ||
          line_fields[0] != "line")
        return detail::malformed168("line_shape");
      Line168 line;
      if (!detail::field_value168(line_fields, 1, "id",
                                  &line.id))
        return detail::malformed168("line_id_field");
      if (!detail::field_value168(line_fields, 2, "name",
                                  &value) ||
          !detail::decode_text168(value, &line.name))
        return detail::malformed168("line_name_escape");
      if (!detail::field_value168(line_fields, 3, "kind",
                                  &value) ||
          !detail::line_kind_from168(value, &line.kind))
        return detail::malformed168("line_kind");
      if (!detail::field_value168(line_fields, 4, "conductor",
                                  &value) ||
          !detail::conductor_from168(value, &line.conductor))
        return detail::malformed168("line_conductor");
      if (!detail::field_value168(line_fields, 5,
                                  "from_bus",
                                  &line.from_bus))
        return detail::malformed168("line_from_bus_field");
      if (!detail::field_value168(line_fields, 6, "to_bus",
                                  &line.to_bus))
        return detail::malformed168("line_to_bus_field");
      const auto line_number =
          [&line_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value168(line_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_168(value, out);
          };
      if (!line_number(7, "length_milli_km",
                          &line.length_milli_km))
        return detail::malformed168("line_length");
      if (!line_number(8, "circuit_count_milli",
                          &line.circuit_count_milli))
        return detail::malformed168("line_circuit_count");
      if (!line_number(9, "conductor_section_milli_mm2",
                          &line.conductor_section_milli_mm2))
        return detail::malformed168("line_conductor_section");
      if (!line_number(10, "voltage_rating_milli_kv",
                          &line.voltage_rating_milli_kv))
        return detail::malformed168("line_voltage_rating");
      if (!line_number(11, "loss_share_milli_permille",
                          &line.loss_share_milli_permille))
        return detail::malformed168("line_loss_share");
      if (!line_number(12, "load_milli_kw",
                          &line.load_milli_kw))
        return detail::malformed168("line_load");
      if (!line_number(13, "capacity_milli_kw",
                          &line.capacity_milli_kw))
        return detail::malformed168("line_capacity");
      if (!line_number(14, "loss_milli_kw",
                          &line.loss_milli_kw))
        return detail::malformed168("line_loss");
      grid.lines.push_back(line);
    }
    candidate.grids.push_back(grid);
  }
  if (next() != "end") return detail::malformed168("missing_end");
  if (at != lines.size()) return detail::malformed168("trailing");
  const std::string error = validate_state168(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity168(
    const Diagnostic168& diagnostic) {
  return std::string(diagnostic_kind_name168(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit168(State168* state,
                             State168 candidate) {
  const std::string error = validate_state168(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic168& diagnostic : diagnostics168(*state))
    ++before[diagnostic_identity168(diagnostic)];
  for (const Diagnostic168& diagnostic :
       diagnostics168(candidate)) {
    const std::string identity =
        diagnostic_identity168(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err168("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Grid168* mutable_grid168(State168* state,
                                      const std::string& id) {
  for (Grid168& grid : state->grids)
    if (grid.id == id) return &grid;
  return nullptr;
}
inline Bus168* mutable_bus168(Grid168* grid,
                                const std::string& bus_id) {
  for (Bus168& bus : grid->buses)
    if (bus.id == bus_id) return &bus;
  return nullptr;
}
inline Line168* mutable_line168(
    Grid168* grid, const std::string& line_id) {
  for (Line168& line : grid->lines)
    if (line.id == line_id) return &line;
  return nullptr;
}
inline std::string grid_unknown168(const std::string& id) {
  return err168("GridUnknown", "grid=" + id);
}
inline std::string bus_unknown168(const std::string& id,
                                   const std::string& bus_id) {
  return err168("BusUnknown",
                "grid=" + id + ":bus=" + bus_id);
}
inline std::string line_unknown168(
    const std::string& id, const std::string& line_id) {
  return err168("LineUnknown",
                "grid=" + id + ":line=" + line_id);
}
}  // namespace detail

inline std::string add_grid168(State168* state,
                                  const Grid168& grid) {
  if (state == nullptr)
    return detail::err168("NullTarget", "add_grid");
  State168 candidate = *state;
  candidate.grids.push_back(grid);
  return detail::commit168(state, std::move(candidate));
}

inline std::string remove_grid168(State168* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "remove_grid");
  if (state->find_grid(id) == nullptr)
    return detail::grid_unknown168(id);
  State168 candidate = *state;
  candidate.grids.erase(
      std::remove_if(candidate.grids.begin(),
                     candidate.grids.end(),
                     [&id](const Grid168& grid) {
                       return grid.id == id;
                     }),
      candidate.grids.end());
  return detail::commit168(state, std::move(candidate));
}

inline std::string rename_grid_id168(
    State168* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "rename_grid_id");
  if (state->find_grid(id) == nullptr)
    return detail::grid_unknown168(id);
  State168 candidate = *state;
  detail::mutable_grid168(&candidate, id)->id = new_id;
  return detail::commit168(state, std::move(candidate));
}

inline std::string set_grid_name168(State168* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_grid_name");
  if (state->find_grid(id) == nullptr)
    return detail::grid_unknown168(id);
  State168 candidate = *state;
  detail::mutable_grid168(&candidate, id)->name = name;
  return detail::commit168(state, std::move(candidate));
}

// Category and every grid parameter atomically,
// so no intermediate CategoryConflict or
// PowerImbalance is created.
inline std::string set_grid_params168(
    State168* state, const std::string& id, Category168 category,
    std::int64_t nominal_voltage_milli_kv,
    std::int64_t service_area_milli_km2,
    std::int64_t frequency_milli_hz,
    std::int64_t daily_demand_milli_kwh,
    std::int64_t daily_capacity_milli_kwh,
    std::int64_t generation_milli_kwh_day,
    std::int64_t consumption_milli_kwh_day,
    std::int64_t losses_milli_kwh_day,
    std::int64_t renewable_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_grid_params");
  if (state->find_grid(id) == nullptr)
    return detail::grid_unknown168(id);
  State168 candidate = *state;
  Grid168* grid = detail::mutable_grid168(&candidate, id);
  grid->category = category;
  grid->nominal_voltage_milli_kv = nominal_voltage_milli_kv;
  grid->service_area_milli_km2 = service_area_milli_km2;
  grid->frequency_milli_hz = frequency_milli_hz;
  grid->daily_demand_milli_kwh =
      daily_demand_milli_kwh;
  grid->daily_capacity_milli_kwh =
      daily_capacity_milli_kwh;
  grid->generation_milli_kwh_day = generation_milli_kwh_day;
  grid->consumption_milli_kwh_day = consumption_milli_kwh_day;
  grid->losses_milli_kwh_day =
      losses_milli_kwh_day;
  grid->renewable_share_milli_permille =
      renewable_share_milli_permille;
  grid->temperature_milli_c = temperature_milli_c;
  return detail::commit168(state, std::move(candidate));
}

inline std::string add_bus168(State168* state,
                               const std::string& grid_id,
                               const Bus168& bus) {
  if (state == nullptr)
    return detail::err168("NullTarget", "add_bus");
  if (state->find_grid(grid_id) == nullptr)
    return detail::grid_unknown168(grid_id);
  State168 candidate = *state;
  detail::mutable_grid168(&candidate, grid_id)
      ->buses.push_back(bus);
  return detail::commit168(state, std::move(candidate));
}

inline std::string remove_bus168(State168* state,
                                  const std::string& grid_id,
                                  const std::string& bus_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "remove_bus");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_bus(bus_id) == nullptr)
    return detail::bus_unknown168(grid_id, bus_id);
  State168 candidate = *state;
  Grid168* target =
      detail::mutable_grid168(&candidate, grid_id);
  target->buses.erase(
      std::remove_if(target->buses.begin(), target->buses.end(),
                     [&bus_id](const Bus168& bus) {
                       return bus.id == bus_id;
                     }),
      target->buses.end());
  return detail::commit168(state, std::move(candidate));
}

// Renaming a bus rewrites line meter
// references to it in the same grid, in the
// same candidate.
inline std::string rename_bus_id168(
    State168* state, const std::string& grid_id,
    const std::string& bus_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "rename_bus_id");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_bus(bus_id) == nullptr)
    return detail::bus_unknown168(grid_id, bus_id);
  State168 candidate = *state;
  Grid168* target =
      detail::mutable_grid168(&candidate, grid_id);
  detail::mutable_bus168(target, bus_id)->id = new_id;
  for (Line168& line : target->lines) {
    if (line.from_bus == bus_id)
      line.from_bus = new_id;
    if (line.to_bus == bus_id) line.to_bus = new_id;
  }
  return detail::commit168(state, std::move(candidate));
}

// Kind and every bus parameter atomically.
inline std::string set_bus168(State168* state,
                               const std::string& grid_id,
                               const Bus168& bus) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_bus");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_bus(bus.id) == nullptr)
    return detail::bus_unknown168(grid_id, bus.id);
  State168 candidate = *state;
  *detail::mutable_bus168(
      detail::mutable_grid168(&candidate, grid_id),
      bus.id) = bus;
  return detail::commit168(state, std::move(candidate));
}

inline std::string add_line168(State168* state,
                                  const std::string& grid_id,
                                  const Line168& line) {
  if (state == nullptr)
    return detail::err168("NullTarget", "add_line");
  if (state->find_grid(grid_id) == nullptr)
    return detail::grid_unknown168(grid_id);
  State168 candidate = *state;
  detail::mutable_grid168(&candidate, grid_id)
      ->lines.push_back(line);
  return detail::commit168(state, std::move(candidate));
}

inline std::string remove_line168(
    State168* state, const std::string& grid_id,
    const std::string& line_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "remove_line");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_line(line_id) == nullptr)
    return detail::line_unknown168(grid_id, line_id);
  State168 candidate = *state;
  Grid168* target =
      detail::mutable_grid168(&candidate, grid_id);
  target->lines.erase(
      std::remove_if(target->lines.begin(),
                     target->lines.end(),
                     [&line_id](const Line168& line) {
                       return line.id == line_id;
                     }),
      target->lines.end());
  return detail::commit168(state, std::move(candidate));
}

inline std::string rename_line_id168(
    State168* state, const std::string& grid_id,
    const std::string& line_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "rename_line_id");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_line(line_id) == nullptr)
    return detail::line_unknown168(grid_id, line_id);
  State168 candidate = *state;
  detail::mutable_line168(
      detail::mutable_grid168(&candidate, grid_id),
      line_id)
      ->id = new_id;
  return detail::commit168(state, std::move(candidate));
}

// Kind, conductor, buses and every line
// parameter atomically, so no intermediate
// TopologyConflict or LossConflict is
// created.
inline std::string set_line168(State168* state,
                                  const std::string& grid_id,
                                  const Line168& line) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_line");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_line(line.id) == nullptr)
    return detail::line_unknown168(grid_id, line.id);
  State168 candidate = *state;
  *detail::mutable_line168(
      detail::mutable_grid168(&candidate, grid_id),
      line.id) = line;
  return detail::commit168(state, std::move(candidate));
}

inline std::string swap_line168(State168* state,
                                   const std::string& grid_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err168("NullTarget", "swap_line");
  const Grid168* grid = state->find_grid(grid_id);
  if (grid == nullptr)
    return detail::grid_unknown168(grid_id);
  if (grid->find_line(first_id) == nullptr)
    return detail::line_unknown168(grid_id, first_id);
  if (grid->find_line(second_id) == nullptr)
    return detail::line_unknown168(grid_id, second_id);
  State168 candidate = *state;
  Grid168* target =
      detail::mutable_grid168(&candidate, grid_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->lines.size(); ++s) {
    if (target->lines[s].id == first_id) first = s;
    if (target->lines[s].id == second_id) second = s;
  }
  std::swap(target->lines[first], target->lines[second]);
  return detail::commit168(state, std::move(candidate));
}

inline std::string set_capacity168(State168* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_capacity");
  State168 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit168(state, std::move(candidate));
}

inline std::string set_limits168(
    State168* state, std::size_t max_buses_per_grid,
    std::size_t max_lines_per_grid,
    std::int64_t max_total_length_per_grid) {
  if (state == nullptr)
    return detail::err168("NullTarget", "set_limits");
  State168 candidate = *state;
  candidate.max_buses_per_grid = max_buses_per_grid;
  candidate.max_lines_per_grid = max_lines_per_grid;
  candidate.max_total_length_per_grid =
      max_total_length_per_grid;
  return detail::commit168(state, std::move(candidate));
}

inline std::string load_demo168(State168* state) {
  if (state == nullptr)
    return detail::err168("NullTarget", "load_demo");
  State168 candidate = make_demo_state168();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear168(State168* state) {
  if (state == nullptr)
    return detail::err168("NullTarget", "clear");
  State168 candidate = *state;
  candidate.grids.clear();
  return detail::commit168(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// line. Fixes that would create a knock-on
// diagnostic (a category clamp unbalancing flow, a
// line clamp breaking loss time, a tie
// landing on an meter) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* grid_field168(
    Grid168* grid, const std::string& field) {
  if (field == "nominal_voltage_milli_kv")
    return &grid->nominal_voltage_milli_kv;
  if (field == "service_area_milli_km2")
    return &grid->service_area_milli_km2;
  if (field == "frequency_milli_hz")
    return &grid->frequency_milli_hz;
  if (field == "daily_demand_milli_kwh")
    return &grid->daily_demand_milli_kwh;
  if (field == "daily_capacity_milli_kwh")
    return &grid->daily_capacity_milli_kwh;
  if (field == "generation_milli_kwh_day")
    return &grid->generation_milli_kwh_day;
  if (field == "consumption_milli_kwh_day")
    return &grid->consumption_milli_kwh_day;
  if (field == "losses_milli_kwh_day")
    return &grid->losses_milli_kwh_day;
  if (field == "renewable_share_milli_permille")
    return &grid->renewable_share_milli_permille;
  if (field == "temperature_milli_c")
    return &grid->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* bus_field168(Bus168* bus,
                                   const std::string& field) {
  if (field == "x_milli_m") return &bus->x_milli_m;
  if (field == "y_milli_m") return &bus->y_milli_m;
  if (field == "voltage_milli_kv")
    return &bus->voltage_milli_kv;
  if (field == "power_capacity_milli_kw")
    return &bus->power_capacity_milli_kw;
  if (field == "dispatch_milli_kw")
    return &bus->dispatch_milli_kw;
  if (field == "stored_energy_milli_kwh")
    return &bus->stored_energy_milli_kwh;
  if (field == "energy_capacity_milli_kwh")
    return &bus->energy_capacity_milli_kwh;
  return nullptr;
}
inline std::int64_t* line_field168(
    Line168* line, const std::string& field) {
  if (field == "length_milli_km")
    return &line->length_milli_km;
  if (field == "circuit_count_milli")
    return &line->circuit_count_milli;
  if (field == "conductor_section_milli_mm2") return &line->conductor_section_milli_mm2;
  if (field == "voltage_rating_milli_kv")
    return &line->voltage_rating_milli_kv;
  if (field == "loss_share_milli_permille")
    return &line->loss_share_milli_permille;
  if (field == "load_milli_kw")
    return &line->load_milli_kw;
  if (field == "capacity_milli_kw")
    return &line->capacity_milli_kw;
  if (field == "loss_milli_kw")
    return &line->loss_milli_kw;
  return nullptr;
}
// Rebalance authored energy exactly: consumption
// takes generation minus losses; losses above
// generation are trimmed to generation with zero
// consumption.
inline void rebalance_energy168(Grid168* grid) {
  grid->generation_milli_kwh_day = clamp168(
      grid->generation_milli_kwh_day, 0,
      kMaxEnergyMilliKwhDay168);
  grid->losses_milli_kwh_day = clamp168(
      grid->losses_milli_kwh_day, 0,
      kMaxEnergyMilliKwhDay168);
  if (grid->losses_milli_kwh_day >
      grid->generation_milli_kwh_day)
    grid->losses_milli_kwh_day =
        grid->generation_milli_kwh_day;
  grid->consumption_milli_kwh_day =
      grid->generation_milli_kwh_day -
      grid->losses_milli_kwh_day;
}
// Clamp the category-window fields into the
// window, rebalance energy, raise daily capacity
// to the authored daily demand and raise line
// voltage ratings to a raised nominal voltage,
// so a grid heal creates no CategoryConflict,
// PowerImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_grid168(Grid168* grid) {
  const CategoryRange168 range =
      category_range168(grid->category);
  grid->service_area_milli_km2 = clamp168(
      grid->service_area_milli_km2, range.area_lo,
      range.area_hi);
  grid->frequency_milli_hz = clamp168(
      grid->frequency_milli_hz, range.frequency_lo,
      range.frequency_hi);
  grid->renewable_share_milli_permille = clamp168(
      grid->renewable_share_milli_permille, range.renewable_lo,
      range.renewable_hi);
  grid->nominal_voltage_milli_kv = clamp168(
      grid->nominal_voltage_milli_kv, range.voltage_lo,
      range.voltage_hi);
  grid->temperature_milli_c = clamp168(
      grid->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_energy168(grid);
  if (grid->daily_demand_milli_kwh >
      grid->daily_capacity_milli_kwh) {
    grid->daily_capacity_milli_kwh =
        std::min<std::int64_t>(
            kMaxDailyMilliKwh168,
            grid->daily_demand_milli_kwh);
    if (grid->daily_demand_milli_kwh >
        grid->daily_capacity_milli_kwh)
      grid->daily_demand_milli_kwh =
          grid->daily_capacity_milli_kwh;
  }
  for (Line168& line : grid->lines)
    if (line.voltage_rating_milli_kv >= 0 &&
        line.voltage_rating_milli_kv <
            grid->nominal_voltage_milli_kv)
      line.voltage_rating_milli_kv =
          grid->nominal_voltage_milli_kv;
}
// Settle a bus dispatch / storage state: clamp
// domains, dispatch sign matches the kind,
// dispatch within power capacity, storage energy
// only on a storage bus and never above energy
// capacity, so a bus heal creates no knock-on
// TopologyConflict or CapacityExceeded.
inline void settle_bus168(Bus168* bus) {
  bus->x_milli_m = clamp168(bus->x_milli_m,
                            -kMaxCoordinateMilliM168,
                            kMaxCoordinateMilliM168);
  bus->y_milli_m = clamp168(bus->y_milli_m,
                            -kMaxCoordinateMilliM168,
                            kMaxCoordinateMilliM168);
  bus->voltage_milli_kv = clamp168(
      bus->voltage_milli_kv, kMinNominalVoltageMilliKv168,
      kMaxNominalVoltageMilliKv168);
  bus->power_capacity_milli_kw = clamp168(
      bus->power_capacity_milli_kw, 0,
      kMaxBusPowerCapacityMilliKw168);
  bus->dispatch_milli_kw = clamp168(
      bus->dispatch_milli_kw, -kMaxDispatchMilliKw168,
      kMaxDispatchMilliKw168);
  bus->stored_energy_milli_kwh = clamp168(
      bus->stored_energy_milli_kwh, 0,
      kMaxStoredEnergyMilliKwh168);
  bus->energy_capacity_milli_kwh = clamp168(
      bus->energy_capacity_milli_kwh, 0,
      kMaxStoredEnergyMilliKwh168);
  if (bus->kind == BusKind168::Generator &&
      bus->dispatch_milli_kw < 0)
    bus->dispatch_milli_kw = 0;
  if (bus->kind == BusKind168::Load &&
      bus->dispatch_milli_kw > 0)
    bus->dispatch_milli_kw = 0;
  if (bus->kind != BusKind168::Generator &&
      bus->kind != BusKind168::Load &&
      bus->kind != BusKind168::Storage)
    bus->dispatch_milli_kw = 0;
  bus->dispatch_milli_kw = clamp168(
      bus->dispatch_milli_kw, -bus->power_capacity_milli_kw,
      bus->power_capacity_milli_kw);
  if (bus->kind != BusKind168::Storage) {
    bus->stored_energy_milli_kwh = 0;
    bus->energy_capacity_milli_kwh = 0;
  } else {
    if (bus->energy_capacity_milli_kwh <
        bus->stored_energy_milli_kwh)
      bus->energy_capacity_milli_kwh =
          bus->stored_energy_milli_kwh;
    if (bus->dispatch_milli_kw != 0 &&
        bus->energy_capacity_milli_kwh == 0)
      bus->energy_capacity_milli_kwh =
          bus->dispatch_milli_kw > 0
              ? bus->dispatch_milli_kw
              : -bus->dispatch_milli_kw;
  }
}
// First distinct bus that can take another
// line without a degree diagnostic (not an
// meter), excluding the given id; "" when none.
inline std::string anchor_bus168(const Grid168& grid,
                                  const std::string& exclude) {
  for (const Bus168* bus : distinct_buses168(grid))
    if (bus->id != exclude &&
        bus->kind != BusKind168::Meter)
      return bus->id;
  return "";
}
inline std::string unique_line_id168(
    const Grid168& grid, const std::string& base) {
  if (grid.find_line(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (grid.find_line(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_bus_id168(
    const Grid168& grid, const std::string& base) {
  if (grid.find_bus(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (grid.find_bus(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / conductor / category contradictions
// and settle loss on load times loss share, so a
// line heal creates no TopologyConflict,
// LossConflict or CapacityExceeded.
inline void settle_line168(Grid168* grid, Line168* line) {
  if (line->from_bus == line->to_bus) {
    std::string target = anchor_bus168(*grid, line->from_bus);
    if (target.empty()) {
      for (const Bus168* bus : distinct_buses168(*grid))
        if (bus->id != line->from_bus) {
          target = bus->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_bus_id168(*grid, "heal_meter");
      grid->buses.push_back(make_bus168(
          target, "Heal meter", BusKind168::Meter, 0, 0,
          grid->nominal_voltage_milli_kv, 1000000, 0));
    } else {
      Bus168* bus = mutable_bus168(grid, target);
      if (bus != nullptr && bus->kind == BusKind168::Meter &&
          bus_degree168(*grid, target) >= 1) {
        bus->kind = BusKind168::Junction;
        settle_bus168(bus);
      }
    }
    line->to_bus = target;
  }
  if (line->kind == LineKind168::Feeder &&
      grid->category != Category168::Distribution &&
      grid->category != Category168::Microgrid &&
      grid->category != Category168::Residential &&
      grid->category != Category168::Commercial)
    line->kind = LineKind168::Tie;
  if (line->conductor == Conductor168::DcCable &&
      grid->category != Category168::Hvdc)
    line->conductor = Conductor168::Copper;
  if (grid->category == Category168::Hvdc &&
      line->conductor != Conductor168::DcCable)
    line->conductor = Conductor168::DcCable;
  line->length_milli_km =
      clamp168(line->length_milli_km, 1, kMaxLengthMilliKm168);
  line->circuit_count_milli = clamp168(
      (line->circuit_count_milli + 500) / 1000 * 1000,
      kMinCircuitCountMilli168, kMaxCircuitCountMilli168);
  line->conductor_section_milli_mm2 = clamp168(
      line->conductor_section_milli_mm2,
      kMinConductorSectionMilliMm2168,
      kMaxConductorSectionMilliMm2168);
  line->voltage_rating_milli_kv = clamp168(
      line->voltage_rating_milli_kv, 0,
      kMaxVoltageRatingMilliKv168);
  std::int64_t rating_cap = kMaxVoltageRatingMilliKv168;
  if (grid->category == Category168::Islanded)
    rating_cap = kMaxIslandedVoltageMilliKv168;
  if (grid->category == Category168::Emergency)
    rating_cap = kMaxEmergencyVoltageMilliKv168;
  if (line->voltage_rating_milli_kv > rating_cap)
    line->voltage_rating_milli_kv = rating_cap;
  if (line->voltage_rating_milli_kv <
          grid->nominal_voltage_milli_kv &&
      grid->nominal_voltage_milli_kv <= rating_cap &&
      grid->nominal_voltage_milli_kv >=
          kMinNominalVoltageMilliKv168)
    line->voltage_rating_milli_kv =
        grid->nominal_voltage_milli_kv;
  line->loss_share_milli_permille = clamp168(
      line->loss_share_milli_permille, 0,
      kMaxLossShareMilliPermille168);
  if (grid->category == Category168::Hvdc &&
      line->loss_share_milli_permille >
          kMaxHvdcLossShareMilliPermille168)
    line->loss_share_milli_permille =
        kMaxHvdcLossShareMilliPermille168;
  line->load_milli_kw =
      clamp168(line->load_milli_kw, 0, kMaxLineMilliKw168);
  line->capacity_milli_kw =
      clamp168(line->capacity_milli_kw, 0, kMaxLineMilliKw168);
  if (line->load_milli_kw > line->capacity_milli_kw)
    line->capacity_milli_kw = line->load_milli_kw;
  const Bus168* from = grid->find_bus(line->from_bus);
  const Bus168* to = grid->find_bus(line->to_bus);
  if (from != nullptr && to != nullptr) {
    if (line->kind == LineKind168::TransformerLink &&
        from->kind != BusKind168::Transformer &&
        to->kind != BusKind168::Transformer)
      line->kind = LineKind168::Tie;
    if (line->kind == LineKind168::Underground &&
        from->kind != BusKind168::Switch &&
        from->kind != BusKind168::Substation &&
        to->kind != BusKind168::Switch &&
        to->kind != BusKind168::Substation)
      line->kind = LineKind168::Tie;
  }
  line->loss_milli_kw = clamp168(expected_loss168(*line), 0,
                                 kMaxLossMilliKw168);
}
// Placeholder tie line between two buses, authored
// clean for the grid category (kind, conductor,
// voltage rating at nominal, loss settled, load
// under capacity, signature new in the grid).
inline Line168 placeholder_tie_line168(
    const Grid168& grid, const std::string& from,
    const std::string& to) {
  Conductor168 conductor = Conductor168::Copper;
  std::int64_t circuits = 2000;
  if (grid.category == Category168::Hvdc)
    conductor = Conductor168::DcCable;
  if (grid.category == Category168::Islanded) {
    conductor = Conductor168::Steel;
    circuits = 1000;
  }
  if (grid.category == Category168::Emergency) {
    conductor = Conductor168::Busbar;
    circuits = 1000;
  }
  const std::int64_t rating = clamp168(
      grid.nominal_voltage_milli_kv,
      kMinNominalVoltageMilliKv168,
      kMaxVoltageRatingMilliKv168);
  const std::int64_t share =
      grid.category == Category168::Hvdc ? 10000 : 20000;
  Line168 line = make_line168(
      unique_line_id168(grid, "heal_tie"), "Heal tie",
      LineKind168::Tie, conductor, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Line168* existing : distinct_lines168(grid))
    signatures.insert(line_signature168(*existing));
  while (signatures.find(line_signature168(line)) !=
         signatures.end()) {
    line.length_milli_km += 1000;
  }
  return line;
}
// Component representative bus ids (first
// non-meter bus per component where one
// exists), in bus-table order.
inline std::vector<std::string> component_anchors168(
    const Grid168& grid) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> bus_ids;
  for (const Bus168* bus : distinct_buses168(grid))
    bus_ids.insert(bus->id);
  for (const Line168* line :
       distinct_lines168(grid)) {
    if (bus_ids.find(line->from_bus) == bus_ids.end() ||
        bus_ids.find(line->to_bus) == bus_ids.end())
      continue;
    adjacency[line->from_bus].push_back(line->to_bus);
    adjacency[line->to_bus].push_back(line->from_bus);
  }
  std::vector<std::string> anchors;
  std::set<std::string> visited;
  for (const Bus168* bus : distinct_buses168(grid)) {
    if (adjacency.find(bus->id) == adjacency.end()) continue;
    if (!visited.insert(bus->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(bus->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Bus168* member_bus = grid.find_bus(member);
      if (member_bus != nullptr &&
          member_bus->kind != BusKind168::Meter) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first168(State168* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err168("NullTarget", "heal_first");
  const std::vector<Diagnostic168> diagnostics =
      diagnostics168(*state);
  if (diagnostics.empty())
    return detail::err168("NoDiagnostic", "heal_first");
  const Diagnostic168 first = diagnostics.front();
  State168 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind168::CapacityExceeded: {
      if (first.entity == "grids") {
        candidate.capacity = std::min<std::size_t>(
            kMaxGrids168, candidate.grids.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "line") {
        Grid168& grid = candidate.grids[first.index];
        Line168& line =
            grid.lines[first.sub_index];
        const std::int64_t was =
            line.capacity_milli_kw;
        detail::settle_line168(&grid, &line);
        action = "raised placeholder "
                 "capacity_milli_kw to " +
                 std::to_string(
                     line.capacity_milli_kw) +
                 " for line " + line.id + " in " +
                 grid.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "bus") {
        Grid168& grid = candidate.grids[first.index];
        Bus168& bus = grid.buses[first.sub_index];
        const std::int64_t was_dispatch =
            bus.dispatch_milli_kw;
        const std::int64_t was_stored =
            bus.stored_energy_milli_kwh;
        detail::settle_bus168(&bus);
        action = "settled placeholder dispatch_milli_kw " +
                 std::to_string(bus.dispatch_milli_kw) +
                 " and stored_energy_milli_kwh " +
                 std::to_string(bus.stored_energy_milli_kwh) +
                 " within authored capacity for bus " +
                 bus.id + " in " + grid.id + " (was dispatch " +
                 std::to_string(was_dispatch) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "buses") {
        candidate.max_buses_per_grid =
            std::min<std::size_t>(
                kMaxBusesPerGrid168,
                candidate.grids[first.index].buses.size());
        action = "raised authored max_buses_per_grid to " +
                 std::to_string(
                     candidate.max_buses_per_grid) +
                 " (disclosed placeholder)";
      } else if (first.reference == "lines") {
        candidate.max_lines_per_grid =
            std::min<std::size_t>(
                kMaxLinesPerGrid168,
                candidate.grids[first.index]
                    .lines.size());
        action = "raised authored max_lines_per_grid "
                 "to " +
                 std::to_string(
                     candidate.max_lines_per_grid) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length168(candidate.grids[first.index]);
        candidate.max_total_length_per_grid =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_grid to " +
            std::to_string(
                candidate.max_total_length_per_grid) +
            " (disclosed placeholder)";
      } else {
        Grid168& grid = candidate.grids[first.index];
        const std::int64_t was =
            grid.daily_capacity_milli_kwh;
        detail::settle_grid168(&grid);
        action = "raised placeholder "
                 "daily_capacity_milli_kwh to " +
                 std::to_string(
                     grid.daily_capacity_milli_kwh) +
                 " for " + grid.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind168::DuplicateGridId: {
      action = "dropped duplicate grid row " + first.subject +
               " (disclosed placeholder)";
      candidate.grids.erase(
          candidate.grids.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind168::EmptyGridName: {
      Grid168& grid = candidate.grids[first.index];
      grid.name = "Unnamed power grid";
      action = "authored placeholder grid name for " +
               grid.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind168::ParameterOutOfRange: {
      Grid168& grid = candidate.grids[first.index];
      if (first.entity == "grid") {
        for (const detail::ParamDomain168& domain :
             detail::grid_domains168(grid)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::grid_field168(&grid, domain.field);
          const std::int64_t placeholder = detail::clamp168(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   grid.id + " (was " +
                   std::to_string(domain.value) +
                   ", category window, energy balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_grid168(&grid);
      } else if (first.entity == "bus") {
        Bus168& bus = grid.buses[first.sub_index];
        const std::string field =
            first.reference.substr(bus.id.size() + 1);
        for (const detail::ParamDomain168& domain :
             detail::bus_domains168(bus)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::bus_field168(&bus, domain.field);
          const std::int64_t placeholder = detail::clamp168(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for bus " +
                   bus.id + " in " + grid.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_bus168(&bus);
      } else {
        Line168& line =
            grid.lines[first.sub_index];
        const std::string field =
            first.reference.substr(line.id.size() + 1);
        for (const detail::ParamDomain168& domain :
             detail::line_domains168(line)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::line_field168(&line, domain.field);
          const std::int64_t placeholder = detail::clamp168(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for line " + line.id + " in " +
                   grid.id + " (was " +
                   std::to_string(domain.value) +
                   ", loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_line168(&grid, &line);
      }
      break;
    }
    case DiagnosticKind168::CategoryConflict: {
      Grid168& grid = candidate.grids[first.index];
      const CategoryRange168 range =
          category_range168(grid.category);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp168(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("service_area_milli_km2",
          &grid.service_area_milli_km2, range.area_lo,
          range.area_hi);
      fix("frequency_milli_hz",
          &grid.frequency_milli_hz, range.frequency_lo,
          range.frequency_hi);
      fix("renewable_share_milli_permille",
          &grid.renewable_share_milli_permille, range.renewable_lo,
          range.renewable_hi);
      fix("nominal_voltage_milli_kv",
          &grid.nominal_voltage_milli_kv, range.voltage_lo,
          range.voltage_hi);
      fix("temperature_milli_c", &grid.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_grid168(&grid);
      action = "authored placeholder " + fixes + " for " +
               grid.id + " category " +
               category_name168(grid.category) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind168::DuplicateBusId: {
      Grid168& grid = candidate.grids[first.index];
      action = "dropped duplicate bus row " +
               grid.buses[first.sub_index].id + " in " +
               grid.id + " (disclosed placeholder)";
      grid.buses.erase(grid.buses.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind168::DuplicateLine: {
      Grid168& grid = candidate.grids[first.index];
      Line168& line = grid.lines[first.sub_index];
      if (first.reference == line.id + ":id") {
        action = "dropped duplicate line row " + line.id +
                 " in " + grid.id +
                 " (disclosed placeholder)";
        grid.lines.erase(grid.lines.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // grid, loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < grid.lines.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::line_signature168(
                grid.lines[s]));
        const std::int64_t was = line.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm168; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Line168 probe = line;
          if (up <= kMaxLengthMilliKm168) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::line_signature168(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::line_signature168(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        line.length_milli_km = placeholder;
        detail::settle_line168(&grid, &line);
        action = "authored placeholder length_milli_km " +
                 std::to_string(line.length_milli_km) +
                 " for line " + line.id + " in " +
                 grid.id + " (was " + std::to_string(was) +
                 ", loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind168::TopologyConflict:
    case DiagnosticKind168::LossConflict: {
      Grid168& grid = candidate.grids[first.index];
      if (first.entity == "bus") {
        Bus168& bus = grid.buses[first.sub_index];
        if (first.reference == bus.id + ":kind") {
          const BusKind168 was = bus.kind;
          bus.kind = was == BusKind168::Meter
                          ? BusKind168::Junction
                          : BusKind168::Meter;
          detail::settle_bus168(&bus);
          action = "authored placeholder kind " +
                   std::string(bus_kind_name168(bus.kind)) +
                   " for bus " + bus.id + " in " + grid.id +
                   " (was " + bus_kind_name168(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_dispatch =
              bus.dispatch_milli_kw;
          detail::settle_bus168(&bus);
          action = "settled placeholder dispatch/storage "
                   "for bus " +
                   bus.id + " in " + grid.id +
                   " (dispatch_milli_kw " +
                   std::to_string(bus.dispatch_milli_kw) +
                   " was " + std::to_string(was_dispatch) +
                   ", stored_energy_milli_kwh " +
                   std::to_string(
                       bus.stored_energy_milli_kwh) +
                   ", energy_capacity_milli_kwh " +
                   std::to_string(
                       bus.energy_capacity_milli_kwh) +
                   ", disclosed placeholder)";
        }
      } else {
        Line168& line =
            grid.lines[first.sub_index];
        detail::settle_line168(&grid, &line);
        action = "authored placeholder kind/conductor/"
                 "rating/loss-share/circuit/loss settlement "
                 "for line " +
                 line.id + " in " + grid.id + " (kind " +
                 line_kind_name168(line.kind) +
                 ", conductor " +
                 conductor_name168(line.conductor) +
                 ", loss_milli_kw " +
                 std::to_string(line.loss_milli_kw) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind168::PowerImbalance: {
      Grid168& grid = candidate.grids[first.index];
      const std::int64_t was_consumption =
          grid.consumption_milli_kwh_day;
      detail::rebalance_energy168(&grid);
      action = "rebalanced placeholder "
               "consumption_milli_kwh_day to " +
               std::to_string(grid.consumption_milli_kwh_day) +
               " for " + grid.id + " (was " +
               std::to_string(was_consumption) +
               ", generation equals consumption plus losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind168::DanglingBus: {
      Grid168& grid = candidate.grids[first.index];
      Line168& line = grid.lines[first.sub_index];
      const std::string was_from = line.from_bus;
      const std::string was_to = line.to_bus;
      const auto repoint = [&grid](std::string* meter,
                                      const std::string& other) {
        if (grid.find_bus(*meter) != nullptr) return;
        std::string target =
            detail::anchor_bus168(grid, other);
        if (target.empty() || target == *meter) {
          // Author the missing bus as a placeholder
          // meter (degree one once attached).
          grid.buses.push_back(make_bus168(
              *meter, *meter, BusKind168::Meter, 0, 0,
              grid.nominal_voltage_milli_kv, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&line.from_bus, line.to_bus);
      repoint(&line.to_bus, line.from_bus);
      detail::settle_line168(&grid, &line);
      action = "repointed placeholder buses of line " +
               line.id + " in " + grid.id + " from " +
               was_from + "->" + was_to + " to " +
               line.from_bus + "->" + line.to_bus +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind168::IsolatedBus: {
      Grid168& grid = candidate.grids[first.index];
      Bus168& bus = grid.buses[first.sub_index];
      std::string target =
          detail::anchor_bus168(grid, bus.id);
      if (target.empty()) {
        for (const Bus168* other : distinct_buses168(grid))
          if (other->id != bus.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_bus_id168(grid,
                                           "heal_meter");
        grid.buses.push_back(make_bus168(
            target, "Heal meter", BusKind168::Meter, 0,
            0, grid.nominal_voltage_milli_kv, 1000000, 0));
      }
      const Line168 tie =
          detail::placeholder_tie_line168(grid, bus.id,
                                           target);
      grid.lines.push_back(tie);
      std::string rekind;
      if (bus.kind == BusKind168::Junction) {
        bus.kind = BusKind168::Meter;
        detail::settle_bus168(&bus);
        rekind = ", bus rekinded junction to meter";
      }
      Bus168* target_bus =
          detail::mutable_bus168(&grid, target);
      if (target_bus != nullptr &&
          target_bus->kind == BusKind168::Meter &&
          bus_degree168(grid, target) > 1) {
        target_bus->kind = BusKind168::Junction;
        detail::settle_bus168(target_bus);
        rekind += ", target rekinded meter to junction";
      }
      action = "authored placeholder tie line " +
               tie.id + " from isolated bus " + bus.id +
               " to " + target + " in " + grid.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind168::DisconnectedComponent: {
      Grid168& grid = candidate.grids[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors168(grid);
      const Line168 tie =
          detail::placeholder_tie_line168(grid, anchors[0],
                                           anchors[1]);
      grid.lines.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Bus168* anchor =
            detail::mutable_bus168(&grid, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == BusKind168::Meter &&
            bus_degree168(grid, anchors[a]) > 1) {
          anchor->kind = BusKind168::Junction;
          detail::settle_bus168(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded meter to junction";
        }
      }
      action = "authored placeholder tie line " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               grid.id + rekind +
               " (disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state168(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count168(candidate) >= diagnostics.size())
    return detail::err168(
        "HealNotReducing",
        std::string(diagnostic_kind_name168(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name168(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_power_flow168() {
  return detail::err168(
      "RuntimePowerFlowRefused",
      "authored_only=true:runtime_power_flow=NOT_DONE");
}
inline std::string claim_dispatch_simulation168() {
  return detail::err168(
      "DispatchSimulationRefused",
      "authored_only=true:dispatch_simulation=NOT_DONE");
}
inline std::string claim_persistence168() {
  return detail::err168("PersistenceRefused",
                        "serialize168=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window168() {
  return detail::err168("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe168(const State168& state) {
  const Summary168 summary = summary168(state);
  return "Power168 grids=" +
         std::to_string(summary.grid_count) + " distinct=" +
         std::to_string(summary.distinct_grid_count) +
         " buses=" + std::to_string(summary.bus_count) +
         " lines=" + std::to_string(summary.line_count) +
         " total_daily_demand_milli_kwh=" +
         std::to_string(
             summary.total_daily_demand_milli_kwh) +
         " mean_daily_demand_milli_kwh=" +
         std::to_string(
             summary.mean_daily_demand_milli_kwh) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_power_flow=NOT_DONE "
         "dispatch_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Building panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe168 {
  bool drawn = false;
  std::string title;
  std::vector<GridRow168> grid_rows;
  std::vector<LineRow168> line_rows;
  std::vector<Diagnostic168> diagnostics;
  Summary168 summary;
  std::size_t grid_count = 0;
  std::size_t bus_count = 0;
  std::size_t line_count = 0;
  std::int64_t total_daily_demand_milli_kwh = 0;
  std::int64_t mean_daily_demand_milli_kwh = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult168 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t line_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t grid_rows_shown = 0;
  std::size_t line_rows_shown = 0;
};

namespace detail {
inline void apply_edit168(State168* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text168(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_grid_id168(
    const State168& state, const std::string& base) {
  if (state.find_grid(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_grid(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note168(
    const GridEvaluation168& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateGridId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult168 render_section168(
    State168* state, Probe168* probe = nullptr) {
  SectionResult168 result;
  Probe168 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe168();
  if (state == nullptr) {
    result.error = detail::err168("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Power grids / buses & lines (168)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Power grids / buses & lines (168)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Building below building65/"
      "building164; authored_only, runtime power "
      "flow NOT_DONE, dispatch simulation NOT_DONE, "
      "real window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##168"))
    detail::apply_edit168(
        state, load_demo168(state),
        "loaded authored demo (11 grid rows, 10 "
        "distinct, 60 buses, 50 lines, 6 named "
        "diagnostics; authored data only, nothing is "
        "dispatched or simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##168"))
    detail::apply_edit168(state, clear168(state),
                          "cleared to no power-grid "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##168")) {
    std::string healed;
    const std::string error = heal_first168(state, &healed);
    detail::apply_edit168(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Distribution##168")) {
    const std::string id =
        detail::unique_grid_id168(*state, "distribution");
    Grid168 grid = make_grid168(
        id, id, Category168::Distribution, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    grid.buses.push_back(make_bus168(
        "gen_bus", "Generator bus", BusKind168::Generator,
        -12000000, 0, 10000, 5000000, 4000000));
    grid.buses.push_back(make_bus168(
        "sub_bus", "Substation bus", BusKind168::Substation,
        0, 0, 10000, 6000000, 0));
    grid.buses.push_back(make_bus168(
        "load_bus", "Load bus", BusKind168::Load, 10000000, 0,
        10000, 3000000, -2500000));
    grid.buses.push_back(make_bus168(
        "store_bus", "Storage bus", BusKind168::Storage, 0,
        6000000, 10000, 1000000, -500000, 2000000, 4000000));
    grid.lines.push_back(make_line168(
        "gen_trunk", "Generator trunk", LineKind168::Trunk,
        Conductor168::Copper, "gen_bus", "sub_bus", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    grid.lines.push_back(make_line168(
        "load_feed", "Load feed", LineKind168::Feeder,
        Conductor168::Copper, "sub_bus", "load_bus", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    grid.lines.push_back(make_line168(
        "store_tie", "Storage tie", LineKind168::Tie,
        Conductor168::Acsr, "sub_bus", "store_bus", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit168(
        state, add_grid168(state, grid),
        "added distribution grid " + id +
            " (generator/substation/load/storage buses, "
            "trunk/feeder/tie lines)");
  }

  const std::vector<GridRow168> grid_rows =
      grid_rows168(*state);
  const std::vector<LineRow168> line_rows =
      line_rows168(*state);
  const std::vector<Diagnostic168> diagnostics =
      diagnostics168(*state);
  const Summary168 summary = summary168(*state);
  probe->grid_rows = grid_rows;
  probe->line_rows = line_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->grid_count = summary.grid_count;
  probe->bus_count = summary.bus_count;
  probe->line_count = summary.line_count;
  probe->total_daily_demand_milli_kwh =
      summary.total_daily_demand_milli_kwh;
  probe->mean_daily_demand_milli_kwh =
      summary.mean_daily_demand_milli_kwh;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu power-grid definitions (%zu distinct, known "
      "total daily demand %lld milli kWh, mean daily "
      "demand %lld, total service area %lld milli km2, "
      "total length %lld milli km, mean temperature %lld "
      "milli C, mean connectivity %lld permille, %zu "
      "withheld), %zu buses, %zu lines, capacity %zu, "
      "%zu diagnostics (%zu grid, %zu bus, %zu "
      "line, %zu capacity), summary %s",
      summary.grid_count, summary.distinct_grid_count,
      static_cast<long long>(
          summary.total_daily_demand_milli_kwh),
      static_cast<long long>(
          summary.mean_daily_demand_milli_kwh),
      static_cast<long long>(summary.total_service_area_milli_km2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_grid_count, summary.bus_count,
      summary.line_count, state->capacity,
      summary.diagnostic_count, summary.grid_diag_count,
      summary.bus_diag_count, summary.line_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored grid row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->grids.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->grids.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##power168_connectivity", ImVec2(0.0f, canvas_h),
            true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float bar_x = origin.x + label_w;
      const float bar_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "grid (category, service area, "
                    "frequency)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 category_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->grids.size(); ++i) {
        const Grid168& grid = state->grids[i];
        const bool duplicate = !seen.insert(grid.id).second;
        const GridEvaluation168 evaluation =
            evaluate_grid168(*state, grid.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, freq %lld)",
            grid.id.c_str(),
            category_name168(grid.category),
            static_cast<long long>(
                grid.service_area_milli_km2),
            static_cast<long long>(
                grid.frequency_milli_hz));
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 bar_min(bar_x, y + 4.0f);
        const ImVec2 bar_max(bar_x + bar_w, y + strip_h - 6.0f);
        draw->AddRectFilled(bar_min, bar_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld) {
          const float fraction =
              static_cast<float>(evaluation.connectivity_permille) /
              1000.0f;
          const int color_index =
              static_cast<int>(grid.category);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              category_colors[color_index]);
          const float ratio_fraction = std::min(
              1.0f, static_cast<float>(
                        evaluation.demand_ratio_permille) /
                        1000.0f);
          const float ratio_x = bar_x + bar_w * ratio_fraction;
          draw->AddLine(ImVec2(ratio_x, bar_min.y),
                        ImVec2(ratio_x, bar_max.y),
                        IM_COL32(250, 210, 90, 255), 2.0f);
        }
        draw->AddRect(bar_min, bar_max, IM_COL32(20, 22, 28, 255),
                      0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note168(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.line_count) +
              " lines, " +
              std::to_string(evaluation.component_count) +
              " component";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(bar_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.connectivity_bars_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Connectivity bars: authored rows only; withheld "
        "grids are grey and named, nothing is dispatched.");
  }

  // Line strips: one block per distinct line,
  // width by length, coloured by kind. Withheld
  // grids are grey and named.
  if (!state->grids.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->grids.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##power168_lines", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float plot_x = origin.x + label_w;
      const float plot_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "grid (buses, lines, components)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "line blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->grids.size(); ++i) {
        const Grid168& grid = state->grids[i];
        const bool duplicate = !seen.insert(grid.id).second;
        const GridEvaluation168 evaluation =
            evaluate_grid168(*state, grid.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu buses, %zu lines, %zu components)",
            grid.id.c_str(), evaluation.bus_count,
            evaluation.line_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w, y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = plot_x;
          for (const Line168* line :
               distinct_lines168(grid)) {
            const float block_w =
                plot_w *
                static_cast<float>(line->length_milli_km) /
                static_cast<float>(
                    evaluation.total_length_milli_km);
            const int color_index =
                static_cast<int>(line->kind);
            draw->AddRectFilled(
                ImVec2(cursor, plot_min.y),
                ImVec2(cursor + block_w, plot_max.y),
                kind_colors[color_index]);
            draw->AddRect(ImVec2(cursor, plot_min.y),
                          ImVec2(cursor + block_w, plot_max.y),
                          IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(ImVec2(cursor + 3.0f, y + 7.0f),
                            IM_COL32(20, 22, 28, 255),
                            line->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note168(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.line_count) +
                      " lines, total length " +
                      std::to_string(
                          evaluation.total_length_milli_km) +
                      " milli km";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.line_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Line strips: authored lines only (trunk "
        "orange, feeder yellow, tie blue, "
        "transformer_link grey, underground purple, "
        "spur red); withheld grids are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic168& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!grid_rows.empty() &&
      ImGui::BeginTable("##power168_grids_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Grid",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Category",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / frequency",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Buses / lines",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const GridRow168& row : grid_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.grid_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli km2, %lld milli Hz",
                  static_cast<long long>(
                      row.service_area_milli_km2),
                  static_cast<long long>(
                      row.frequency_milli_hz));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli kWh",
          static_cast<long long>(
              row.daily_demand_milli_kwh));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.bus_count, row.line_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text168(row.status);
      ++result.grid_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!line_rows.empty() &&
      ImGui::BeginTable("##power168_lines_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Grid",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Line",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / conductor",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Rating / load",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LineRow168& row : line_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.grid_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.line_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.conductor.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_bus.c_str(),
                  row.to_bus.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli kV / %lld milli kW",
          static_cast<long long>(row.voltage_rating_milli_kv),
          static_cast<long long>(row.load_milli_kw));
      ImGui::TableSetColumnIndex(6);
      detail::status_text168(row.status);
      ++result.line_rows_shown;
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
    ImGui::PushStyleColor(
        ImGuiCol_Text,
        ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", state->last_status.c_str());
    ImGui::PopStyleColor();
  }
  probe->footer = describe168(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::power168
