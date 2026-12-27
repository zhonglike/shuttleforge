#pragma once

// Shuttleforge editor, 191st cut B group
// (2026-12-28): editor powerplant / energy station
// upgrade (powerplant facility network definitions, node table with
// authored generator-class definitions, route
// link table and connectivity diagnostics
// data layer), mounted as a section of the
// existing Ecology panel (panels79 draw_ecology
// over ecology65, below the ecology65 species
// rows / distribution zones / zone map, the
// encounter157 section, the ecology165 biome
// definition section, the agriculture170 farm
// section, the fisheries171 site section, the
// mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section and the tourism183 tourism section, the retail185 retail section, the food186 food section and the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section), not a new panel: powerplant facilities
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the powerplant facility definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a powerplant facility; no node table, no generator-class
// definition, no route link and no
// resource balance exists in the editor):
//   - facility definitions: id / name / kind
//     (thermal_plant, hydro_plant, nuclear_plant,
//     wind_farm, solar_farm, geothermal_plant, pumped_storage
//     or biomass_plant) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- catchment span in
//     milli km [100, 1000000], floor area
//     in milli m2 [1, 400000000000],
//     operational power in milli kW [0, 300000],
//     daily generation demand and authored daily service
//     capacity in milli units [0, 2000000000000],
//     resource inbound / resource outbound /
//     resource losses in milli units per day
//     [0, 2000000000000], availability share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The facility kind must also agree with
//     the numbers that define it (each kind
//     states a legal floor-area / operational_power
//     / availability-share / catchment-span /
//     temperature window, see
//     facility_kind_range191: a solar_farm
//     authors catchment span at least 10000 milli km
//     (10 km) and operational power at least
//     30000 milli kW, a nuclear_plant catchment span at
//     most 35000 milli km (35 km nuclear_plant
//     window) and at least ten percent availability
//     share, an biomass_plant ambient at most
//     5 deg C (cold-climate biomass_plant window), an thermal_plant catchment span at
//     least 110000 milli km (110 km)), else
//     FacilityKindConflict. Authored resource must
//     conserve exactly: resource inbound equals
//     resource outbound plus resource losses, else
//     ResourceImbalance; authored daily crew
//     demand over the authored daily service
//     capacity is CapacityExceeded;
//   - a node table per facility: node id, name,
//     kind (gatehouse / control_desk / plant_yard /
//     busbar_corridor / generation_line / fuel_dock /
//     grid_bank / generator_bank), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], service_readiness_share
//     in milli permille [100, 1000000], scheduling
//     capacity in milli units/day [0, 1000000000],
//     signed net resource flow in milli units/day
//     [-1000000000, 1000000000] (positive =
//     fuel_dock supply or generator_bank release,
//     negative = grid_bank draw or generator_bank
//     filling), online generators and generator capacity
//     in milli units [0, 1000000000000], and an
//     authored generator-class definition: generator_class (empty /
//     steam_turbine / gas_turbine / hydro_turbine / wind_turbine / pv_array
//     / reactor_unit / reserve_unit), generator stage in
//     milli stages [0, 5000] (1000 reserved, 2000
//     fitting out, 3000 online, 4000 releasing, 5000
//     vacated), scheduling need in milli
//     t/day [0, 20000], fuel need in milli
//     units/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a generator_bank authors a
//     non-empty generator class (with stage at least 1000
//     and positive service / fuel need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A generator_class
//     node whose service_readiness_share is below twenty
//     milli permille per milli units/day of service
//     need is CongestionRisk; online generators above
//     900 permille of generator capacity
//     (gas_turbine generator_class and geothermal_plant facilities
//     exempt) is GeneratorSaturationRisk; an inverted temperature
//     window, or facility ambient temperature
//     outside the generator-class window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a control_desk with degree
//     above one or a gatehouse with degree below
//     two is TopologyConflict. Net resource flow must
//     agree with the node kind (a fuel_dock
//     never authors negative net resource flow, a
//     grid_bank never positive, gatehouse /
//     control_desk / plant_yard / busbar_corridor /
//     generation_line author exactly zero, a
//     generator_bank may fill or release), else
//     TopologyConflict; net resource flow beyond the
//     authored scheduling capacity is
//     CapacityExceeded. Only a generator_bank may
//     author online generators or generator capacity,
//     online generators over generator capacity is
//     CapacityExceeded, and a generator_bank flowing
//     with no generator capacity is
//     TopologyConflict;
//   - a route link table per facility:
//     link id, name, kind (fuel_route /
//     crew_route / connector / visitor_route /
//     grid_route / access_route), channel_class
//     (fuel_tanker / crew_shuttle / plant_van /
//     mobile_access / control_console / remote_monitoring), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], leg count in
//     milli legs [1000, 20000], crew capacity
//     in milli persons [1000, 200000], service radius
//     in milli km [0, 1000000], scheduling-loss share
//     in milli permille [0, 200000], scheduling flow and
//     scheduling capacity in milli units/day
//     [0, 1000000000] and authored scheduling_loss in
//     milli units/day [0, 1000000000]. A from / to
//     naming no node in the facility is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, channel_class and
//     parameters) are named; kind / channel_class /
//     facility-kind contradictions (a crew_route
//     outside a hydro_plant / nuclear_plant / wind_farm
//     / pumped_storage facility, a control_console outside
//     an geothermal_plant / nuclear_plant / wind_farm facility
//     or a non-control_console channel_class inside an geothermal_plant,
//     a solar_farm link service over 30000 or a
//     biomass_plant link over 10000 milli km, a
//     geothermal_plant scheduling-loss share over 40000 milli
//     permille, a fractional leg count, a
//     self-loop, a service radius under the
//     catchment span, a visitor_route
//     touching no plant_yard node, a grid_route
//     touching no busbar_corridor or generation_line node)
//     are TopologyConflict; authored scheduling_loss
//     that disagrees with scheduling flow times scheduling-loss
//     share beyond ten percent plus 1000 milli
//     t/day is SchedulingLossConflict; a link resource flow
//     over its authored scheduling capacity is
//     CapacityExceeded; a facility whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per facility);
//   - pure-function facility summary: node and
//     link totals, component count,
//     fuel_dock / grid_bank / generator_bank node
//     counts, total signed net resource flow, total
//     online generators and generator capacity, occupancy
//     fill in permille, mean generator stage and
//     mean fuel need over generator-bank nodes, total
//     generator scheduling need, total link length,
//     mean service radius, total link resource flow
//     and scheduling capacity, resource balance residual,
//     demand ratio in permille (daily crew
//     demand over authored daily service
//     capacity), distinct node-kind /
//     link-kind / channel_class counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     channel_class breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not a powerplant / crew or
//     resource simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / ssegment158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate facility id, empty facility
//     name, parameter out of range, facility-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, scheduling_loss
//     conflict, resource imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (facility rows,
//     nodes per facility, links per facility, total
//     length per facility, link resource flow, daily
//     resource demand, node net resource flow,
//     online generators),
//     congestion risk, generator_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize191).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; facility kind and
//     every facility parameter are authored
//     atomically, a node kind, generator-class definition
//     and parameters are authored atomically and
//     a link kind, channel_class, nodes and
//     parameters are authored atomically, so no
//     intermediate diagnostic is created.
//     Renaming a node rewrites link node
//     references to it in the same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings
//     / count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime generation simulation
// NOT_DONE (nothing here moves a generator class, advances
// a generator stage or touches a solver),
// fuel simulation NOT_DONE (no generator resource
// moves over time, no online generators fill or
// releases, no service_readiness_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize191 is
// canonical in-memory text, not a saved format),
// real window / real click / GPU NOT_VERIFIED.
// A3 unauthorized, no AiPolicy widened, no claim
// of surpassing UE.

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

namespace wf::editor::powerplant191 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeGenerationSimulationDone = false;
inline constexpr bool kFuelSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredFacilityOnly = true;
inline constexpr std::size_t kAppPanelCount191 = 68;
inline constexpr std::size_t kI18nEntryCount191 = 114;
inline constexpr std::size_t kCjkMergeCount191 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFacilitys191 = 256;
inline constexpr std::size_t kMaxNodesPerFacility191 = 1024;
inline constexpr std::size_t kMaxLinksPerFacility191 = 2048;
inline constexpr std::size_t kMaxIdLength191 = 64;
inline constexpr std::size_t kMaxNodeIdLength191 = 48;
inline constexpr std::size_t kMaxNameLength191 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinServiceSpanMilliKm191 = 100;
inline constexpr std::int64_t kMaxServiceSpanMilliKm191 =
    1000000;
inline constexpr std::int64_t kMaxFloorAreaMilliM2191 =
    400000000000LL;
inline constexpr std::int64_t kMaxOperatingPowerMilliKw191 = 300000;
inline constexpr std::int64_t kMaxDailyGenerationMilliUnits191 =
    2000000000000LL;
inline constexpr std::int64_t kMaxGeneratorClassMilliUnitsDay191 =
    2000000000000LL;
inline constexpr std::int64_t kMaxAvailabilityShareMilliPermille191 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC191 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC191 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM191 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliUnitsDay191 =
    1000000000;
inline constexpr std::int64_t kMaxNetResourceFlowMilliUnitsDay191 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm191 = 10000000;
inline constexpr std::int64_t kMinLegCountMilli191 = 1000;
inline constexpr std::int64_t kMaxLegCountMilli191 = 20000;
inline constexpr std::int64_t kMinShiftCapacityMilliPersons191 = 1000;
inline constexpr std::int64_t kMaxShiftCapacityMilliPersons191 = 200000;
inline constexpr std::int64_t kMaxServiceRadiusMilliDm191 =
    1000000;
inline constexpr std::int64_t kMaxSchedulingLossShareMilliPermille191 = 200000;
inline constexpr std::int64_t kMaxLinkFlowMilliUnitsDay191 =
    1000000000;
inline constexpr std::int64_t kMaxSchedulingLossMilliUnitsDay191 = 1000000000;
inline constexpr std::int64_t
    kMaxOnlineGeneratorsMilliUnits191 = 1000000000000LL;
inline constexpr std::int64_t kMaxSolarFarmServiceRadiusMilliDm191 = 30000;
inline constexpr std::int64_t kMaxBiomassPlantServiceRadiusMilliDm191 =
    10000;
inline constexpr std::int64_t kMaxGeothermalPlantSchedulingLossShareMilliPermille191 =
    40000;
inline constexpr std::int64_t kMinServiceReadinessShareMilliPermille191 = 100;
inline constexpr std::int64_t kMaxServiceReadinessShareMilliPermille191 =
    1000000;
inline constexpr std::int64_t kMaxGeneratorStageMilli191 = 5000;
inline constexpr std::int64_t kMaxSchedulingNeedMilliUnitsDay191 = 20000;
inline constexpr std::int64_t kMaxFuelNeedMilliUnitsDay191 = 24000;
// Low-grade threshold: service readiness share (milli
// permille) below this factor times the generator_class
// scheduling need (milli units/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerSchedulingNeed191 = 20;
inline constexpr std::int64_t
    kGeneratorSaturationOccupancyPermille191 = 900;

enum class FacilityKind191 {
  ThermalPlant,
  HydroPlant,
  NuclearPlant,
  WindFarm,
  SolarFarm,
  GeothermalPlant,
  PumpedStorage,
  BiomassPlant,
};

inline const char* facility_kind_name191(FacilityKind191 facility_kind) {
  switch (facility_kind) {
    case FacilityKind191::ThermalPlant: return "thermal_plant";
    case FacilityKind191::HydroPlant: return "hydro_plant";
    case FacilityKind191::NuclearPlant: return "nuclear_plant";
    case FacilityKind191::WindFarm: return "wind_farm";
    case FacilityKind191::SolarFarm: return "solar_farm";
    case FacilityKind191::GeothermalPlant: return "geothermal_plant";
    case FacilityKind191::PumpedStorage: return "pumped_storage";
    case FacilityKind191::BiomassPlant: return "biomass_plant";
  }
  return "thermal_plant";
}

// Window that defines a facility_kind. A facility
// authored outside its window is a
// FacilityKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct FacilityKindRange191 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t operational_power_lo;
  std::int64_t operational_power_hi;
  std::int64_t availability_window_lo;
  std::int64_t availability_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline FacilityKindRange191 facility_kind_range191(
    FacilityKind191 facility_kind) {
  switch (facility_kind) {
    case FacilityKind191::ThermalPlant:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case FacilityKind191::HydroPlant:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case FacilityKind191::NuclearPlant:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case FacilityKind191::WindFarm:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case FacilityKind191::SolarFarm:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case FacilityKind191::GeothermalPlant:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case FacilityKind191::PumpedStorage:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case FacilityKind191::BiomassPlant:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind191 {
  Gatehouse,
  ControlDesk,
  PlantYard,
  BusbarCorridor,
  GenerationLine,
  FuelDock,
  GridBank,
  GeneratorBank,
};

inline const char* node_kind_name191(NodeKind191 kind) {
  switch (kind) {
    case NodeKind191::Gatehouse: return "gatehouse";
    case NodeKind191::ControlDesk: return "control_desk";
    case NodeKind191::PlantYard:
      return "plant_yard";
    case NodeKind191::BusbarCorridor: return "busbar_corridor";
    case NodeKind191::GenerationLine: return "generation_line";
    case NodeKind191::FuelDock: return "fuel_dock";
    case NodeKind191::GridBank: return "grid_bank";
    case NodeKind191::GeneratorBank: return "generator_bank";
  }
  return "gatehouse";
}

enum class LinkKind191 {
  FuelRoute,
  CrewRoute,
  Connector,
  VisitorRoute,
  GridRoute,
  AccessRoute,
};

inline const char* link_kind_name191(LinkKind191 kind) {
  switch (kind) {
    case LinkKind191::FuelRoute: return "fuel_route";
    case LinkKind191::CrewRoute: return "crew_route";
    case LinkKind191::Connector: return "connector";
    case LinkKind191::VisitorRoute:
      return "visitor_route";
    case LinkKind191::GridRoute:
      return "grid_route";
    case LinkKind191::AccessRoute: return "access_route";
  }
  return "fuel_route";
}

enum class ChannelClass191 {
  FuelTanker,
  CrewShuttle,
  PlantVan,
  MobileAccess,
  ControlConsole,
  RemoteMonitoring,
};

inline const char* channel_class_name191(ChannelClass191 channel_class) {
  switch (channel_class) {
    case ChannelClass191::FuelTanker: return "fuel_tanker";
    case ChannelClass191::CrewShuttle: return "crew_shuttle";
    case ChannelClass191::PlantVan: return "plant_van";
    case ChannelClass191::MobileAccess: return "mobile_access";
    case ChannelClass191::ControlConsole: return "control_console";
    case ChannelClass191::RemoteMonitoring: return "remote_monitoring";
  }
  return "fuel_tanker";
}

enum class GeneratorClass191 {
  Empty,
  SteamTurbine,
  GasTurbine,
  HydroTurbine,
  WindTurbine,
  PvArray,
  ReactorUnit,
  ReserveUnit,
};

inline const char* generator_class_name191(GeneratorClass191 generator_class) {
  switch (generator_class) {
    case GeneratorClass191::Empty: return "empty";
    case GeneratorClass191::SteamTurbine: return "steam_turbine";
    case GeneratorClass191::GasTurbine: return "gas_turbine";
    case GeneratorClass191::HydroTurbine: return "hydro_turbine";
    case GeneratorClass191::WindTurbine: return "wind_turbine";
    case GeneratorClass191::PvArray: return "pv_array";
    case GeneratorClass191::ReactorUnit: return "reactor_unit";
    case GeneratorClass191::ReserveUnit: return "reserve_unit";
  }
  return "empty";
}

enum class DiagnosticKind191 {
  DuplicateFacilityId,
  EmptyFacilityName,
  ParameterOutOfRange,
  FacilityKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  SchedulingLossConflict,
  ResourceImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  CongestionRisk,
  GeneratorSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name191(
    DiagnosticKind191 kind) {
  switch (kind) {
    case DiagnosticKind191::DuplicateFacilityId:
      return "DuplicateFacilityId";
    case DiagnosticKind191::EmptyFacilityName:
      return "EmptyFacilityName";
    case DiagnosticKind191::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind191::FacilityKindConflict:
      return "FacilityKindConflict";
    case DiagnosticKind191::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind191::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind191::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind191::SchedulingLossConflict:
      return "SchedulingLossConflict";
    case DiagnosticKind191::ResourceImbalance:
      return "ResourceImbalance";
    case DiagnosticKind191::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind191::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind191::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind191::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind191::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind191::GeneratorSaturationRisk:
      return "GeneratorSaturationRisk";
    case DiagnosticKind191::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err191(const char* name,
                          const std::string& detail) {
  return std::string("Powerplant191") + name + ":" + detail;
}
inline bool valid_id191(const std::string& id,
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
inline bool blank191(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free191(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp191(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node191 {
  std::string id;
  std::string name;
  NodeKind191 kind = NodeKind191::Gatehouse;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t service_readiness_share_milli_permille = 10000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  // Signed net resource flow: positive fuel_dock
  // response or generator_bank release, negative generator_class
  // uptake or generator_bank filling, zero for
  // passive node kinds.
  std::int64_t net_resource_flow_milli_units_day = 0;
  // GeneratorBank only: online generators never above
  // generator_bank capacity (CapacityExceeded).
  std::int64_t online_generators_milli_units = 0;
  std::int64_t generator_capacity_milli_units = 0;
  // Authored generator-class definition. Only a generator_bank
  // authors a non-empty generator class; every other node
  // authors empty with zero stage and needs.
  GeneratorClass191 generator_class = GeneratorClass191::Empty;
  std::int64_t generator_stage_milli = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t fuel_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node191& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           service_readiness_share_milli_permille == o.service_readiness_share_milli_permille &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           net_resource_flow_milli_units_day == o.net_resource_flow_milli_units_day &&
           online_generators_milli_units ==
               o.online_generators_milli_units &&
           generator_capacity_milli_units ==
               o.generator_capacity_milli_units &&
           generator_class == o.generator_class &&
           generator_stage_milli == o.generator_stage_milli &&
           scheduling_need_milli_units_day ==
               o.scheduling_need_milli_units_day &&
           fuel_need_milli_units_day ==
               o.fuel_need_milli_units_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link191 {
  std::string id;
  std::string name;
  LinkKind191 kind = LinkKind191::FuelRoute;
  ChannelClass191 channel_class = ChannelClass191::FuelTanker;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t leg_count_milli = 2000;
  std::int64_t shift_capacity_milli_persons = 70000;
  std::int64_t service_radius_milli_km = 35000;
  std::int64_t scheduling_loss_share_milli_permille = 20000;
  std::int64_t scheduling_flow_milli_units_day = 1000000;
  std::int64_t scheduling_capacity_milli_units_day = 2000000;
  std::int64_t scheduling_loss_milli_units_day = 20000;
  bool operator==(const Link191& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           channel_class == o.channel_class && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           leg_count_milli == o.leg_count_milli &&
           shift_capacity_milli_persons == o.shift_capacity_milli_persons &&
           service_radius_milli_km == o.service_radius_milli_km &&
           scheduling_loss_share_milli_permille == o.scheduling_loss_share_milli_permille &&
           scheduling_flow_milli_units_day == o.scheduling_flow_milli_units_day &&
           scheduling_capacity_milli_units_day ==
               o.scheduling_capacity_milli_units_day &&
           scheduling_loss_milli_units_day == o.scheduling_loss_milli_units_day;
  }
};

struct Facility191 {
  std::string id;
  std::string name;
  FacilityKind191 kind = FacilityKind191::HydroPlant;
  std::int64_t catchment_span_milli_km = 10000;
  std::int64_t floor_area_milli_m2 = 5000000;
  std::int64_t operational_power_milli_kw = 50000;
  std::int64_t daily_generation_demand_milli_units = 60000000;
  // Authored daily capacity, milli units per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_service_capacity_milli_units = 120000000;
  std::int64_t resource_inbound_milli_units_day = 70000000;
  std::int64_t resource_outbound_milli_units_day = 60000000;
  std::int64_t resource_losses_milli_units_day = 10000000;
  std::int64_t availability_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node191> nodes;
  std::vector<Link191> links;
  const Node191* find_node(const std::string& node_id) const {
    for (const Node191& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link191* find_link(
      const std::string& link_id) const {
    for (const Link191& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Facility191& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           catchment_span_milli_km == o.catchment_span_milli_km &&
           floor_area_milli_m2 == o.floor_area_milli_m2 &&
           operational_power_milli_kw == o.operational_power_milli_kw &&
           daily_generation_demand_milli_units ==
               o.daily_generation_demand_milli_units &&
           daily_service_capacity_milli_units ==
               o.daily_service_capacity_milli_units &&
           resource_inbound_milli_units_day ==
               o.resource_inbound_milli_units_day &&
           resource_outbound_milli_units_day ==
               o.resource_outbound_milli_units_day &&
           resource_losses_milli_units_day ==
               o.resource_losses_milli_units_day &&
           availability_share_milli_permille ==
               o.availability_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State191 {
  std::size_t capacity = 64;  // authored facility rows
  // Authored node / link bounds per facility.
  std::size_t max_nodes_per_facility = 128;
  std::size_t max_links_per_facility = 256;
  // Authored total-length bound per facility, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_facility = 100000000;
  std::vector<Facility191> facilities;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateFacilityId diagnostic, never used.
  const Facility191* find_facility(const std::string& id) const {
    for (const Facility191& facility : facilities)
      if (facility.id == id) return &facility;
    return nullptr;
  }
  bool operator==(const State191& o) const {
    return capacity == o.capacity &&
           max_nodes_per_facility == o.max_nodes_per_facility &&
           max_links_per_facility ==
               o.max_links_per_facility &&
           max_total_length_per_facility ==
               o.max_total_length_per_facility &&
           facilities == o.facilities &&
           authored_only == o.authored_only;
  }
};

inline State191 make_default_state191() { return State191(); }

inline Node191 make_node191(
    const std::string& id, const std::string& name,
    NodeKind191 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t service_readiness_share_milli_permille,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t net_resource_flow_milli_units_day,
    std::int64_t online_generators_milli_units = 0,
    std::int64_t generator_capacity_milli_units = 0) {
  Node191 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.service_readiness_share_milli_permille = service_readiness_share_milli_permille;
  node.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  node.net_resource_flow_milli_units_day = net_resource_flow_milli_units_day;
  node.online_generators_milli_units = online_generators_milli_units;
  node.generator_capacity_milli_units = generator_capacity_milli_units;
  if (kind == NodeKind191::GeneratorBank) {
    // WindFarm generator-class definition for a generator class
    // node; set_node191 authors it atomically
    // when a different generator class is wanted.
    node.generator_class = GeneratorClass191::SteamTurbine;
    node.generator_stage_milli = 3000;
    node.scheduling_need_milli_units_day = 5000;
    node.fuel_need_milli_units_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link191 make_link191(
    const std::string& id, const std::string& name,
    LinkKind191 kind, ChannelClass191 channel_class,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t leg_count_milli, std::int64_t shift_capacity_milli_persons,
    std::int64_t service_radius_milli_km,
    std::int64_t scheduling_loss_share_milli_permille,
    std::int64_t scheduling_flow_milli_units_day,
    std::int64_t scheduling_capacity_milli_units_day,
    std::int64_t scheduling_loss_milli_units_day) {
  Link191 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.channel_class = channel_class;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.leg_count_milli = leg_count_milli;
  link.shift_capacity_milli_persons = shift_capacity_milli_persons;
  link.service_radius_milli_km = service_radius_milli_km;
  link.scheduling_loss_share_milli_permille = scheduling_loss_share_milli_permille;
  link.scheduling_flow_milli_units_day = scheduling_flow_milli_units_day;
  link.scheduling_capacity_milli_units_day = scheduling_capacity_milli_units_day;
  link.scheduling_loss_milli_units_day = scheduling_loss_milli_units_day;
  return link;
}

inline Facility191 make_facility191(
    const std::string& id, const std::string& name,
    FacilityKind191 kind, std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_generation_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Facility191 facility;
  facility.id = id;
  facility.name = name;
  facility.kind = kind;
  facility.catchment_span_milli_km = catchment_span_milli_km;
  facility.floor_area_milli_m2 = floor_area_milli_m2;
  facility.operational_power_milli_kw = operational_power_milli_kw;
  facility.daily_generation_demand_milli_units =
      daily_generation_demand_milli_units;
  facility.daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility.resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility.resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility.resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility.availability_share_milli_permille =
      availability_share_milli_permille;
  facility.temperature_milli_c = temperature_milli_c;
  return facility;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node191*> distinct_nodes191(
    const Facility191& facility) {
  std::vector<const Node191*> out;
  std::set<std::string> seen;
  for (const Node191& node : facility.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link191*> distinct_links191(
    const Facility191& facility) {
  std::vector<const Link191*> out;
  std::set<std::string> seen;
  for (const Link191& link : facility.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree191(const Facility191& facility,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node191* node : distinct_nodes191(facility))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link191* link :
       distinct_links191(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    if (link->from_node == node_id) ++degree;
    if (link->to_node == node_id) ++degree;
  }
  return degree;
}

// Connected components over touched nodes (degree
// above zero); isolated nodes are their own
// diagnostic and never inflate this count. Zero
// when no link touches a node.
inline std::size_t component_count191(
    const Facility191& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node191* node : distinct_nodes191(facility))
    node_ids.insert(node->id);
  for (const Link191* link :
       distinct_links191(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::set<std::string> valid;
  std::size_t components = 0;
  for (const auto& entry : adjacency) {
    if (!valid.insert(entry.first).second) continue;
    ++components;
    std::vector<std::string> stack;
    stack.push_back(entry.first);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
  }
  return components;
}

inline std::size_t node_kind_count191(const Facility191& facility,
                                      NodeKind191 kind) {
  std::size_t count = 0;
  for (const Node191* node : distinct_nodes191(facility))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count191(
    const Facility191& facility, LinkKind191 kind) {
  std::size_t count = 0;
  for (const Link191* link :
       distinct_links191(facility))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count191(
    const Facility191& facility) {
  std::set<int> seen;
  for (const Node191* node : distinct_nodes191(facility))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count191(
    const Facility191& facility) {
  std::set<int> seen;
  for (const Link191* link :
       distinct_links191(facility))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_channel_class_count191(
    const Facility191& facility) {
  std::set<int> seen;
  for (const Link191* link :
       distinct_links191(facility))
    seen.insert(static_cast<int>(link->channel_class));
  return seen.size();
}

inline std::int64_t total_length191(
    const Facility191& facility) {
  std::int64_t total = 0;
  for (const Link191* link :
       distinct_links191(facility))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_scheduling_flow191(
    const Facility191& facility) {
  std::int64_t total = 0;
  for (const Link191* link :
       distinct_links191(facility))
    total += link->scheduling_flow_milli_units_day;
  return total;
}

inline std::int64_t total_link_scheduling_capacity191(
    const Facility191& facility) {
  std::int64_t total = 0;
  for (const Link191* link :
       distinct_links191(facility))
    total += link->scheduling_capacity_milli_units_day;
  return total;
}

// Mean link service radius, milli km; zero with
// no links.
inline std::int64_t mean_service_radius191(
    const Facility191& facility) {
  const std::size_t count = distinct_links191(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link191* link :
       distinct_links191(facility))
    total += link->service_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_leg_count191(
    const Facility191& facility) {
  const std::size_t count = distinct_links191(facility).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link191* link :
       distinct_links191(facility))
    total += link->leg_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// GeneratorClass inbound minus resource outbound minus resource losses
// losses,
// milli units per day; zero is exact authored
// resource conservation.
inline std::int64_t resource_residual191(
    const Facility191& facility) {
  return facility.resource_inbound_milli_units_day -
         facility.resource_outbound_milli_units_day -
         facility.resource_losses_milli_units_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille191(
    const Facility191& facility) {
  if (facility.daily_service_capacity_milli_units <= 0) return 0;
  return facility.daily_generation_demand_milli_units * 1000 /
         facility.daily_service_capacity_milli_units;
}

// Authored scheduling_loss at the authored gatehouse and scheduling_loss
// share, milli units/day: scheduling_flow_milli_units_day *
// scheduling_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored scheduling_loss is returned so no
// scheduling_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_scheduling_loss191(const Link191& link) {
  if (link.scheduling_flow_milli_units_day < 0 ||
      link.scheduling_flow_milli_units_day > kMaxLinkFlowMilliUnitsDay191 ||
      link.scheduling_loss_share_milli_permille < 0 ||
      link.scheduling_loss_share_milli_permille >
          kMaxSchedulingLossShareMilliPermille191)
    return link.scheduling_loss_milli_units_day;
  return link.scheduling_flow_milli_units_day *
         link.scheduling_loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus channel_class breadth (40 per
// distinct channel_class), capped at 1000, divided by
// the connected-component count (a split facility
// is less connected). Authored arithmetic only,
// not a measured facility index.
inline std::int64_t connectivity_permille191(
    const Facility191& facility) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links191(facility).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count191(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count191(facility)) *
          60 +
      static_cast<std::int64_t>(
          distinct_channel_class_count191(facility)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count191(facility);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille191(
    const Facility191& facility) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille191(facility) / 2);
  const std::int64_t score =
      connectivity_permille191(facility) - penalty;
  return score < 0 ? 0 : score;
}

// Mean generator stage over distinct generator-bank nodes,
// milli stages; zero with no generator-bank node.
inline std::int64_t mean_generator_stage191(
    const Facility191& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node191* node : distinct_nodes191(facility))
    if (node->kind == NodeKind191::GeneratorBank) {
      total += node->generator_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock scheduling need over distinct
// generator-bank nodes, milli units/day.
inline std::int64_t total_scheduling_need191(
    const Facility191& facility) {
  std::int64_t total = 0;
  for (const Node191* node : distinct_nodes191(facility))
    if (node->kind == NodeKind191::GeneratorBank)
      total += node->scheduling_need_milli_units_day;
  return total;
}

// Mean fuel need over distinct generator-bank nodes,
// milli units/day; zero with no generator-bank node.
inline std::int64_t mean_fuel_need191(
    const Facility191& facility) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node191* node : distinct_nodes191(facility))
    if (node->kind == NodeKind191::GeneratorBank) {
      total += node->fuel_need_milli_units_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state191(const State191& state) {
  if (!state.authored_only)
    return detail::err191("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxFacilitys191)
    return detail::err191(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_facility < 1 ||
      state.max_nodes_per_facility > kMaxNodesPerFacility191)
    return detail::err191(
        "MaxNodesInvalid",
        "max_nodes_per_facility=" +
            std::to_string(state.max_nodes_per_facility));
  if (state.max_links_per_facility < 1 ||
      state.max_links_per_facility >
          kMaxLinksPerFacility191)
    return detail::err191(
        "MaxLinksInvalid",
        "max_links_per_facility=" +
            std::to_string(state.max_links_per_facility));
  if (state.max_total_length_per_facility < 1 ||
      state.max_total_length_per_facility > 4000000000000LL)
    return detail::err191(
        "MaxTotalLengthInvalid",
        "max_total_length_per_facility=" +
            std::to_string(state.max_total_length_per_facility));
  if (state.facilities.size() > kMaxFacilitys191)
    return detail::err191(
        "FacilityCountOverCap",
        "count=" + std::to_string(state.facilities.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Facility191& facility : state.facilities) {
    if (!detail::valid_id191(facility.id, kMaxIdLength191))
      return detail::err191("FacilityIdInvalid",
                            "id=" + facility.id);
    if (facility.name.size() > kMaxNameLength191 ||
        !detail::control_free191(facility.name))
      return detail::err191("FacilityNameInvalid",
                            "id=" + facility.id);
    if (!wide(facility.catchment_span_milli_km) ||
        !wide(facility.floor_area_milli_m2) ||
        !wide(facility.operational_power_milli_kw) ||
        !wide(facility.daily_generation_demand_milli_units) ||
        !wide(facility.daily_service_capacity_milli_units) ||
        !wide(facility.resource_inbound_milli_units_day) ||
        !wide(facility.resource_outbound_milli_units_day) ||
        !wide(facility.resource_losses_milli_units_day) ||
        !wide(facility.availability_share_milli_permille) ||
        !wide(facility.temperature_milli_c))
      return detail::err191("FacilityParameterInvalid",
                            "id=" + facility.id);
    if (facility.nodes.size() > kMaxNodesPerFacility191)
      return detail::err191(
          "NodeCountOverCap",
          "id=" + facility.id +
              ":count=" + std::to_string(facility.nodes.size()));
    for (const Node191& node : facility.nodes) {
      if (!detail::valid_id191(node.id, kMaxNodeIdLength191))
        return detail::err191(
            "NodeIdInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength191 ||
          !detail::control_free191(node.name))
        return detail::err191(
            "NodeNameInvalid",
            "facility=" + facility.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.service_readiness_share_milli_permille) ||
          !wide(node.scheduling_capacity_milli_units_day) ||
          !wide(node.net_resource_flow_milli_units_day) ||
          !wide(node.online_generators_milli_units) ||
          !wide(node.generator_capacity_milli_units) ||
          !wide(node.generator_stage_milli) ||
          !wide(node.scheduling_need_milli_units_day) ||
          !wide(node.fuel_need_milli_units_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err191(
            "NodeParameterInvalid",
            "facility=" + facility.id + ":node=" + node.id);
    }
    if (facility.links.size() > kMaxLinksPerFacility191)
      return detail::err191(
          "LinkCountOverCap",
          "id=" + facility.id + ":count=" +
              std::to_string(facility.links.size()));
    for (const Link191& link : facility.links) {
      if (!detail::valid_id191(link.id, kMaxNodeIdLength191))
        return detail::err191(
            "LinkIdInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength191 ||
          !detail::control_free191(link.name))
        return detail::err191(
            "LinkNameInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
      if (!detail::valid_id191(link.from_node,
                               kMaxNodeIdLength191) ||
          !detail::valid_id191(link.to_node,
                               kMaxNodeIdLength191))
        return detail::err191(
            "LinkNodeInvalid",
            "facility=" + facility.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.leg_count_milli) ||
          !wide(link.shift_capacity_milli_persons) ||
          !wide(link.service_radius_milli_km) ||
          !wide(link.scheduling_loss_share_milli_permille) ||
          !wide(link.scheduling_flow_milli_units_day) ||
          !wide(link.scheduling_capacity_milli_units_day) ||
          !wide(link.scheduling_loss_milli_units_day))
        return detail::err191(
            "LinkParameterInvalid",
            "facility=" + facility.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic191 {
  DiagnosticKind191 kind =
      DiagnosticKind191::ParameterOutOfRange;
  std::string entity;     // facility / node / link / facilities
  std::string subject;    // facility id (or facilities)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // facility row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic191 make_diagnostic191(
    DiagnosticKind191 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic191 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err191(diagnostic_kind_name191(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain191 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain191> facility_domains191(
    const Facility191& facility) {
  std::vector<ParamDomain191> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain191 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("catchment_span_milli_km", facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm191, kMaxServiceSpanMilliKm191);
  add("floor_area_milli_m2", facility.floor_area_milli_m2,
      1, kMaxFloorAreaMilliM2191);
  add("operational_power_milli_kw", facility.operational_power_milli_kw,
      0, kMaxOperatingPowerMilliKw191);
  add("daily_generation_demand_milli_units",
      facility.daily_generation_demand_milli_units, 0,
      kMaxDailyGenerationMilliUnits191);
  add("daily_service_capacity_milli_units",
      facility.daily_service_capacity_milli_units, 0,
      kMaxDailyGenerationMilliUnits191);
  add("resource_inbound_milli_units_day",
      facility.resource_inbound_milli_units_day, 0,
      kMaxGeneratorClassMilliUnitsDay191);
  add("resource_outbound_milli_units_day",
      facility.resource_outbound_milli_units_day, 0, kMaxGeneratorClassMilliUnitsDay191);
  add("resource_losses_milli_units_day",
      facility.resource_losses_milli_units_day, 0,
      kMaxGeneratorClassMilliUnitsDay191);
  add("availability_share_milli_permille",
      facility.availability_share_milli_permille, 0,
      kMaxAvailabilityShareMilliPermille191);
  add("temperature_milli_c", facility.temperature_milli_c,
      kMinTemperatureMilliC191, kMaxTemperatureMilliC191);
  return domains;
}
inline std::vector<ParamDomain191> node_domains191(
    const Node191& node) {
  std::vector<ParamDomain191> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain191 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM191,
      kMaxCoordinateMilliM191);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM191,
      kMaxCoordinateMilliM191);
  add("service_readiness_share_milli_permille",
      node.service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille191,
      kMaxServiceReadinessShareMilliPermille191);
  add("scheduling_capacity_milli_units_day", node.scheduling_capacity_milli_units_day,
      0, kMaxNodeLineCapacityMilliUnitsDay191);
  add("net_resource_flow_milli_units_day", node.net_resource_flow_milli_units_day,
      -kMaxNetResourceFlowMilliUnitsDay191, kMaxNetResourceFlowMilliUnitsDay191);
  add("online_generators_milli_units", node.online_generators_milli_units,
      0, kMaxOnlineGeneratorsMilliUnits191);
  add("generator_capacity_milli_units",
      node.generator_capacity_milli_units, 0,
      kMaxOnlineGeneratorsMilliUnits191);
  add("generator_stage_milli", node.generator_stage_milli, 0,
      kMaxGeneratorStageMilli191);
  add("scheduling_need_milli_units_day",
      node.scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay191);
  add("fuel_need_milli_units_day",
      node.fuel_need_milli_units_day, 0,
      kMaxFuelNeedMilliUnitsDay191);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC191, kMaxTemperatureMilliC191);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC191, kMaxTemperatureMilliC191);
  return domains;
}
inline std::vector<ParamDomain191> link_domains191(
    const Link191& link) {
  std::vector<ParamDomain191> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain191 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm191);
  add("leg_count_milli", link.leg_count_milli,
      kMinLegCountMilli191, kMaxLegCountMilli191);
  add("shift_capacity_milli_persons", link.shift_capacity_milli_persons, kMinShiftCapacityMilliPersons191,
      kMaxShiftCapacityMilliPersons191);
  add("service_radius_milli_km", link.service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm191);
  add("scheduling_loss_share_milli_permille",
      link.scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille191);
  add("scheduling_flow_milli_units_day", link.scheduling_flow_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay191);
  add("scheduling_capacity_milli_units_day",
      link.scheduling_capacity_milli_units_day, 0,
      kMaxLinkFlowMilliUnitsDay191);
  add("scheduling_loss_milli_units_day", link.scheduling_loss_milli_units_day, 0,
      kMaxSchedulingLossMilliUnitsDay191);
  return domains;
}
// First facility_kind rule the facility breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string facility_kind_conflict191(
    const Facility191& facility, std::string* field) {
  const FacilityKindRange191 range =
      facility_kind_range191(facility.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":facility_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("floor_area_milli_m2",
                               facility.floor_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("operational_power_milli_kw",
                   facility.operational_power_milli_kw, range.operational_power_lo,
                   range.operational_power_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("availability_share_milli_permille",
                   facility.availability_share_milli_permille,
                   range.availability_window_lo, range.availability_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("catchment_span_milli_km",
                   facility.catchment_span_milli_km,
                   range.length_lo, range.length_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   facility.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// facility; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict191(
    const Facility191& facility, const Link191& link,
    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (link.from_node == link.to_node)
    return conflict("to_node",
                    "from_node=" + link.from_node +
                        ":to_node=" + link.to_node +
                        ":expected=distinct_nodes");
  if (link.kind == LinkKind191::CrewRoute &&
      facility.kind != FacilityKind191::HydroPlant &&
      facility.kind != FacilityKind191::NuclearPlant &&
      facility.kind != FacilityKind191::WindFarm &&
      facility.kind != FacilityKind191::PumpedStorage)
    return conflict(
        "kind",
        std::string("kind=crew_route:facility_kind=") +
            facility_kind_name191(facility.kind) +
            ":expected=hydro_plant_or_nuclear_plant_or_"
            "wind_farm_or_pumped_storage");
  if (link.channel_class == ChannelClass191::ControlConsole &&
      facility.kind != FacilityKind191::GeothermalPlant &&
      facility.kind != FacilityKind191::NuclearPlant &&
      facility.kind != FacilityKind191::WindFarm)
    return conflict(
        "channel_class",
        std::string("channel_class=control_console:facility_kind=") +
            facility_kind_name191(facility.kind) +
            ":expected=geothermal_plant_or_nuclear_plant_or_"
            "wind_farm");
  if (facility.kind == FacilityKind191::GeothermalPlant &&
      link.channel_class != ChannelClass191::ControlConsole)
    return conflict(
        "channel_class",
        std::string("channel_class=") +
            channel_class_name191(link.channel_class) +
            ":facility_kind=geothermal_plant:expected=control_console");
  if (facility.kind == FacilityKind191::SolarFarm &&
      link.service_radius_milli_km >
          kMaxSolarFarmServiceRadiusMilliDm191)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=solar_farm:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSolarFarmServiceRadiusMilliDm191));
  if (facility.kind == FacilityKind191::BiomassPlant &&
      link.service_radius_milli_km >
          kMaxBiomassPlantServiceRadiusMilliDm191)
    return conflict(
        "service_radius_milli_km",
        "facility_kind=biomass_plant:service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxBiomassPlantServiceRadiusMilliDm191));
  if (facility.kind == FacilityKind191::GeothermalPlant &&
      link.scheduling_loss_share_milli_permille >
          kMaxGeothermalPlantSchedulingLossShareMilliPermille191)
    return conflict(
        "scheduling_loss_share_milli_permille",
        "facility_kind=geothermal_plant:scheduling_loss_share_milli_permille=" +
            std::to_string(link.scheduling_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxGeothermalPlantSchedulingLossShareMilliPermille191));
  if (link.service_radius_milli_km >= 0 &&
      link.service_radius_milli_km <
          facility.catchment_span_milli_km &&
      facility.catchment_span_milli_km >=
          kMinServiceSpanMilliKm191 &&
      facility.catchment_span_milli_km <=
          kMaxServiceSpanMilliKm191)
    return conflict(
        "service_radius_milli_km",
        "service_radius_milli_km=" +
            std::to_string(link.service_radius_milli_km) +
            ":catchment_span_milli_km=" +
            std::to_string(facility.catchment_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.leg_count_milli % 1000 != 0)
    return conflict(
        "leg_count_milli",
        "leg_count_milli=" +
            std::to_string(link.leg_count_milli) +
            ":expected=whole_segments");
  const Node191* from = facility.find_node(link.from_node);
  const Node191* to = facility.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind191::VisitorRoute &&
        from->kind != NodeKind191::PlantYard &&
        to->kind != NodeKind191::PlantYard)
      return conflict(
          "kind",
          "kind=visitor_route:from_kind=" +
              std::string(node_kind_name191(from->kind)) +
              ":to_kind=" + node_kind_name191(to->kind) +
              ":expected=plant_yard_node_at_an_end");
    if (link.kind == LinkKind191::GridRoute &&
        from->kind != NodeKind191::BusbarCorridor &&
        from->kind != NodeKind191::GenerationLine &&
        to->kind != NodeKind191::BusbarCorridor &&
        to->kind != NodeKind191::GenerationLine)
      return conflict(
          "kind",
          "kind=grid_route:from_kind=" +
              std::string(node_kind_name191(from->kind)) +
              ":to_kind=" + node_kind_name191(to->kind) +
              ":expected=busbar_corridor_or_generation_line_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored scheduling_loss disagrees with gatehouse times
// scheduling-loss share; empty when it agrees within ten
// percent plus 1000 milli units/day.
inline std::string scheduling_loss_conflict191(
    const Link191& link, std::string* field) {
  const std::int64_t expected =
      expected_scheduling_loss191(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.scheduling_loss_milli_units_day > expected
          ? link.scheduling_loss_milli_units_day - expected
          : expected - link.scheduling_loss_milli_units_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "scheduling_loss_milli_units_day";
  return "scheduling_loss_milli_units_day=" +
         std::to_string(link.scheduling_loss_milli_units_day) +
         ":load_times_scheduling_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature191(
    const Link191& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name191(link.kind) + "|" +
         channel_class_name191(link.channel_class) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.leg_count_milli) + "|" +
         std::to_string(link.shift_capacity_milli_persons) + "|" +
         std::to_string(link.service_radius_milli_km) + "|" +
         std::to_string(link.scheduling_loss_share_milli_permille) + "|" +
         std::to_string(link.scheduling_flow_milli_units_day) + "|" +
         std::to_string(link.scheduling_capacity_milli_units_day) + "|" +
         std::to_string(link.scheduling_loss_milli_units_day);
}
}  // namespace detail

inline std::vector<Diagnostic191> diagnostics191(
    const State191& state) {
  std::vector<Diagnostic191> out;
  if (state.facilities.size() > state.capacity) {
    out.push_back(detail::make_diagnostic191(
        DiagnosticKind191::CapacityExceeded, "facilities",
        "facilities", "capacity", state.facilities.size(), 0,
        "facilities=" + std::to_string(state.facilities.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility191& facility = state.facilities[i];
    if (!seen_facilities.insert(facility.id).second) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::DuplicateFacilityId, "facility",
          facility.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank191(facility.name)) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::EmptyFacilityName, "facility",
          facility.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain191& domain :
         detail::facility_domains191(facility)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::ParameterOutOfRange, "facility",
          facility.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::facility_kind_conflict191(facility, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::FacilityKindConflict, "facility",
          facility.id, conflict_field, i, 0,
          std::string("facility_kind=") +
              facility_kind_name191(facility.kind) + ":" +
              conflict));
    }
    if (resource_residual191(facility) != 0) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::ResourceImbalance, "facility",
          facility.id, "resource_inbound_milli_units_day", i, 0,
          "resource_inbound_milli_units_day=" +
              std::to_string(facility.resource_inbound_milli_units_day) +
              ":resource_outbound_milli_units_day=" +
              std::to_string(facility.resource_outbound_milli_units_day) +
              ":resource_losses_milli_units_day=" +
              std::to_string(
                  facility.resource_losses_milli_units_day) +
              ":residual=" +
              std::to_string(resource_residual191(facility)) +
              ":expected=fuel_equals_resource_outbound_plus_losses"));
    }
    if (facility.daily_generation_demand_milli_units >
        facility.daily_service_capacity_milli_units) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::CapacityExceeded, "facility",
          facility.id, "daily_service_capacity_milli_units", i, 0,
          "daily_generation_demand_milli_units=" +
              std::to_string(
                  facility.daily_generation_demand_milli_units) +
              ":daily_service_capacity_milli_units=" +
              std::to_string(
                  facility.daily_service_capacity_milli_units)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node191& node : facility.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node191& node = facility.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::DuplicateNodeId, "node",
            facility.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain191& domain :
           detail::node_domains191(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::ParameterOutOfRange, "node",
            facility.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree191(facility, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::IsolatedNode, "node", facility.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name191(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind191::ControlDesk &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=control_desk:degree=" +
                std::to_string(degree) +
                ":expected=control_desk_degree_one"));
      } else if (node.kind == NodeKind191::Gatehouse &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=gatehouse:degree=" +
                std::to_string(degree) +
                ":expected=scheduling_degree_at_least_two"));
      }
      // Net resource flow sign must agree with the node kind:
      // fuel_dock >= 0, grid_bank <= 0, passive
      // exactly 0, generator_bank either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind191::FuelDock &&
          node.kind != NodeKind191::GridBank &&
          node.kind != NodeKind191::GeneratorBank;
      if ((node.kind == NodeKind191::FuelDock &&
           node.net_resource_flow_milli_units_day < 0) ||
          (node.kind == NodeKind191::GridBank &&
           node.net_resource_flow_milli_units_day > 0) ||
          (passive && node.net_resource_flow_milli_units_day != 0)) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":net_resource_flow_milli_units_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name191(node.kind) +
                ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_resource_flow_milli_units_day >
              node.scheduling_capacity_milli_units_day ||
          node.net_resource_flow_milli_units_day <
              -node.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::CapacityExceeded, "node",
            facility.id, node.id + ":scheduling_capacity_milli_units_day",
            i, s,
            "node=" + node.id + ":net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(node.scheduling_capacity_milli_units_day)));
      }
      if (node.kind != NodeKind191::GeneratorBank &&
          (node.online_generators_milli_units != 0 ||
           node.generator_capacity_milli_units != 0)) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":online_generators_milli_units",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name191(node.kind) +
                ":online_generators_milli_units=" +
                std::to_string(node.online_generators_milli_units) +
                ":generator_capacity_milli_units=" +
                std::to_string(
                    node.generator_capacity_milli_units) +
                ":expected=generator_bank_node_only"));
      }
      if (node.kind == NodeKind191::GeneratorBank &&
          node.net_resource_flow_milli_units_day != 0 &&
          node.generator_capacity_milli_units == 0) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":generator_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":kind=generator_bank:net_resource_flow_milli_units_day=" +
                std::to_string(node.net_resource_flow_milli_units_day) +
                ":generator_capacity_milli_units=0"
                ":expected=generator_capacity_for_net_flow"));
      }
      if (node.online_generators_milli_units >
          node.generator_capacity_milli_units) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::CapacityExceeded, "node",
            facility.id, node.id + ":generator_capacity_milli_units",
            i, s,
            "node=" + node.id +
                ":online_generators_milli_units=" +
                std::to_string(node.online_generators_milli_units) +
                ":generator_capacity_milli_units=" +
                std::to_string(
                    node.generator_capacity_milli_units)));
      }
      // GeneratorClass definition agreement, congestion,
      // generator_saturation and temperature window.
      const bool generator_bank =
          node.kind == NodeKind191::GeneratorBank;
      if ((generator_bank && node.generator_class == GeneratorClass191::Empty) ||
          (!generator_bank && node.generator_class != GeneratorClass191::Empty) ||
          (generator_bank &&
           (node.generator_stage_milli < 1000 ||
            node.scheduling_need_milli_units_day <= 0 ||
            node.fuel_need_milli_units_day <= 0)) ||
          (!generator_bank &&
           (node.generator_stage_milli != 0 ||
            node.scheduling_need_milli_units_day != 0 ||
            node.fuel_need_milli_units_day != 0))) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "node",
            facility.id, node.id + ":generator_class", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name191(node.kind) +
                ":generator_class=" + generator_class_name191(node.generator_class) +
                ":generator_stage_milli=" +
                std::to_string(node.generator_stage_milli) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":fuel_need_milli_units_day=" +
                std::to_string(
                    node.fuel_need_milli_units_day) +
                ":expected=generator_class_definition_matches_kind"));
      }
      if (generator_bank && node.generator_class != GeneratorClass191::Empty &&
          node.scheduling_need_milli_units_day > 0 &&
          node.service_readiness_share_milli_permille <
              node.scheduling_need_milli_units_day *
                  kCongestionPerSchedulingNeed191) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::CongestionRisk, "node", facility.id,
            node.id + ":service_readiness_share_milli_permille", i, s,
            "node=" + node.id +
                ":generator_class=" + generator_class_name191(node.generator_class) +
                ":service_readiness_share_milli_permille=" +
                std::to_string(
                    node.service_readiness_share_milli_permille) +
                ":scheduling_need_milli_units_day=" +
                std::to_string(
                    node.scheduling_need_milli_units_day) +
                ":expected=service_readiness_share_at_least_twenty_per_"
                "scheduling_need"));
      }
      // GeneratorSaturation: online generators above 900 permille
      // of generator capacity; gas_turbine generator_class and
      // geothermal_plant facilities are exempt.
      if (generator_bank && node.generator_class != GeneratorClass191::Empty &&
          node.generator_class != GeneratorClass191::GasTurbine &&
          facility.kind != FacilityKind191::GeothermalPlant &&
          node.generator_capacity_milli_units > 0 &&
          node.online_generators_milli_units * 1000 >
              kGeneratorSaturationOccupancyPermille191 *
                  node.generator_capacity_milli_units) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::GeneratorSaturationRisk, "node", facility.id,
            node.id + ":online_generators_milli_units", i, s,
            "node=" + node.id +
                ":generator_class=" + generator_class_name191(node.generator_class) +
                ":online_generators_milli_units=" +
                std::to_string(node.online_generators_milli_units) +
                ":generator_capacity_milli_units=" +
                std::to_string(
                    node.generator_capacity_milli_units) +
                ":expected=online_at_most_900_permille_of_"
                "generator_capacity_or_gas_turbine_or_"
                "geothermal_plant_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (generator_bank && node.generator_class != GeneratorClass191::Empty &&
           (facility.temperature_milli_c <
                node.temp_min_milli_c ||
            facility.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TemperatureConflict, "node",
            facility.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":generator_class=" + generator_class_name191(node.generator_class) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":facility_temperature_milli_c=" +
                std::to_string(facility.temperature_milli_c) +
                ":expected=ambient_inside_generator_class_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link191& link = facility.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::DuplicateLink, "link",
            facility.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature191(link))
               .second) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::DuplicateLink, "link",
            facility.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain191& domain :
           detail::link_domains191(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::ParameterOutOfRange, "link",
            facility.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict191(facility, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::TopologyConflict, "link",
            facility.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::scheduling_loss_conflict191(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::SchedulingLossConflict, "link",
            facility.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.scheduling_flow_milli_units_day >
          link.scheduling_capacity_milli_units_day) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::CapacityExceeded, "link",
            facility.id,
            link.id + ":scheduling_capacity_milli_units_day", i, s,
            "link=" + link.id +
                ":scheduling_flow_milli_units_day=" +
                std::to_string(link.scheduling_flow_milli_units_day) +
                ":scheduling_capacity_milli_units_day=" +
                std::to_string(
                    link.scheduling_capacity_milli_units_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic191(
            DiagnosticKind191::DanglingNode, "link",
            facility.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_facility"));
      }
    }
    const std::size_t components = component_count191(facility);
    if (components > 1) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::DisconnectedComponent, "facility",
          facility.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (facility.nodes.size() > state.max_nodes_per_facility) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::CapacityExceeded, "facility",
          facility.id, "nodes", i, facility.nodes.size(),
          "nodes=" + std::to_string(facility.nodes.size()) +
              ":max_nodes_per_facility=" +
              std::to_string(state.max_nodes_per_facility)));
    }
    if (facility.links.size() >
        state.max_links_per_facility) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::CapacityExceeded, "facility",
          facility.id, "links", i, facility.links.size(),
          "links=" +
              std::to_string(facility.links.size()) +
              ":max_links_per_facility=" +
              std::to_string(state.max_links_per_facility)));
    }
    const std::int64_t total = total_length191(facility);
    if (total > state.max_total_length_per_facility) {
      out.push_back(detail::make_diagnostic191(
          DiagnosticKind191::CapacityExceeded, "facility",
          facility.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_facility=" +
              std::to_string(state.max_total_length_per_facility)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count191(const State191& state) {
  return diagnostics191(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, facility_kind conflict, gatehouse imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason191(
    const State191& state, const std::string& facility_id) {
  std::size_t rows = 0;
  for (const Facility191& row : state.facilities)
    if (row.id == facility_id) ++rows;
  if (rows > 1) return "DuplicateFacilityId";
  for (const Diagnostic191& diagnostic :
       diagnostics191(state)) {
    if (diagnostic.subject != facility_id) continue;
    if (diagnostic.kind == DiagnosticKind191::EmptyFacilityName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind191::DuplicateFacilityId)
      continue;
    return diagnostic_kind_name191(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct FacilityEvaluation191 {
  std::string facility_id;
  bool known = false;
  bool withheld = true;
  FacilityKind191 kind = FacilityKind191::HydroPlant;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t scheduling_count = 0;
  std::size_t fuel_dock_count = 0;
  std::size_t grid_bank_count = 0;
  std::size_t generator_bank_count = 0;
  std::int64_t total_net_resource_flow_milli_units_day = 0;
  std::int64_t total_online_generators_milli_units = 0;
  std::int64_t total_generator_capacity_milli_units = 0;
  std::int64_t case_fill_permille = 0;
  std::int64_t mean_generator_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::int64_t mean_fuel_need_milli_units_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_channel_class_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_scheduling_flow_milli_units_day = 0;
  std::int64_t total_link_scheduling_capacity_milli_units_day = 0;
  std::int64_t mean_service_radius_milli_km = 0;
  std::int64_t mean_leg_count_milli = 0;
  std::int64_t resource_residual_milli_units_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline FacilityEvaluation191 evaluate_facility191(
    const State191& state, const std::string& facility_id) {
  FacilityEvaluation191 evaluation;
  evaluation.facility_id = facility_id;
  const Facility191* facility = state.find_facility(facility_id);
  if (facility == nullptr) {
    evaluation.status = detail::err191(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=UnknownFacility");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = facility->kind;
  evaluation.node_count = distinct_nodes191(*facility).size();
  evaluation.link_count =
      distinct_links191(*facility).size();
  evaluation.component_count = component_count191(*facility);
  evaluation.scheduling_count =
      node_kind_count191(*facility, NodeKind191::Gatehouse);
  evaluation.fuel_dock_count =
      node_kind_count191(*facility, NodeKind191::FuelDock);
  evaluation.grid_bank_count =
      node_kind_count191(*facility, NodeKind191::GridBank);
  evaluation.generator_bank_count =
      node_kind_count191(*facility, NodeKind191::GeneratorBank);
  for (const Node191* node : distinct_nodes191(*facility)) {
    evaluation.total_net_resource_flow_milli_units_day +=
        node->net_resource_flow_milli_units_day;
    evaluation.total_online_generators_milli_units +=
        node->online_generators_milli_units;
    evaluation.total_generator_capacity_milli_units +=
        node->generator_capacity_milli_units;
  }
  if (evaluation.total_generator_capacity_milli_units > 0)
    evaluation.case_fill_permille =
        evaluation.total_online_generators_milli_units * 1000 /
        evaluation.total_generator_capacity_milli_units;
  evaluation.mean_generator_stage_milli =
      mean_generator_stage191(*facility);
  evaluation.total_scheduling_need_milli_units_day =
      total_scheduling_need191(*facility);
  evaluation.mean_fuel_need_milli_units_day =
      mean_fuel_need191(*facility);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count191(*facility);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count191(*facility);
  evaluation.distinct_channel_class_count =
      distinct_channel_class_count191(*facility);
  evaluation.total_length_milli_km = total_length191(*facility);
  evaluation.total_link_scheduling_flow_milli_units_day =
      total_link_scheduling_flow191(*facility);
  evaluation.total_link_scheduling_capacity_milli_units_day =
      total_link_scheduling_capacity191(*facility);
  evaluation.mean_service_radius_milli_km =
      mean_service_radius191(*facility);
  evaluation.mean_leg_count_milli =
      mean_leg_count191(*facility);
  evaluation.resource_residual_milli_units_day =
      resource_residual191(*facility);
  evaluation.demand_ratio_permille =
      demand_ratio_permille191(*facility);
  evaluation.connectivity_permille =
      connectivity_permille191(*facility);
  evaluation.health_permille = health_permille191(*facility);
  const std::string reason =
      detail::withheld_reason191(state, facility_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err191(
        "EvaluationWithheld",
        "facility=" + facility_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct FacilityRow191 {
  std::string facility_id;
  std::string name;
  std::string kind;
  std::int64_t floor_area_milli_m2 = 0;
  std::int64_t operational_power_milli_kw = 0;
  std::int64_t daily_generation_demand_milli_units = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t grid_bank_count = 0;
  std::int64_t mean_generator_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<FacilityRow191> facility_rows191(
    const State191& state) {
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(state);
  std::vector<FacilityRow191> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility191& facility = state.facilities[i];
    FacilityRow191 row;
    row.facility_id = facility.id;
    row.name = facility.name;
    row.kind = facility_kind_name191(facility.kind);
    row.floor_area_milli_m2 = facility.floor_area_milli_m2;
    row.operational_power_milli_kw = facility.operational_power_milli_kw;
    row.daily_generation_demand_milli_units =
        facility.daily_generation_demand_milli_units;
    row.node_count = distinct_nodes191(facility).size();
    row.link_count = distinct_links191(facility).size();
    row.grid_bank_count =
        node_kind_count191(facility, NodeKind191::GridBank);
    row.mean_generator_stage_milli =
        mean_generator_stage191(facility);
    row.connectivity_permille =
        connectivity_permille191(facility);
    row.demand_ratio_permille =
        demand_ratio_permille191(facility);
    row.status = "ok";
    for (const Diagnostic191& diagnostic : diagnostics) {
      if (diagnostic.subject == facility.id &&
          diagnostic.index == i &&
          diagnostic.entity != "facilities") {
        row.status = diagnostic_kind_name191(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(facility.id).second && row.status == "ok")
      row.status = "DuplicateFacilityId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow191 {
  std::string facility_id;
  std::string link_id;
  std::string kind;
  std::string channel_class;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t service_radius_milli_km = 0;
  std::int64_t scheduling_flow_milli_units_day = 0;
  std::string status;
};

inline std::vector<LinkRow191> link_rows191(
    const State191& state) {
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(state);
  std::vector<LinkRow191> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility191& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.links.size(); ++s) {
      const Link191& link = facility.links[s];
      LinkRow191 row;
      row.facility_id = facility.id;
      row.link_id = link.id;
      row.kind = link_kind_name191(link.kind);
      row.channel_class = channel_class_name191(link.channel_class);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.service_radius_milli_km = link.service_radius_milli_km;
      row.scheduling_flow_milli_units_day = link.scheduling_flow_milli_units_day;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic191& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name191(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow191 {
  std::string facility_id;
  std::string node_id;
  std::string kind;
  std::string generator_class;
  std::int64_t generator_stage_milli = 0;
  std::int64_t service_readiness_share_milli_permille = 0;
  std::int64_t scheduling_need_milli_units_day = 0;
  std::int64_t fuel_need_milli_units_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow191> node_rows191(
    const State191& state) {
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(state);
  std::vector<NodeRow191> rows;
  std::set<std::string> seen_facilities;
  for (std::size_t i = 0; i < state.facilities.size(); ++i) {
    const Facility191& facility = state.facilities[i];
    const bool duplicate_facility =
        !seen_facilities.insert(facility.id).second;
    for (std::size_t s = 0; s < facility.nodes.size(); ++s) {
      const Node191& node = facility.nodes[s];
      NodeRow191 row;
      row.facility_id = facility.id;
      row.node_id = node.id;
      row.kind = node_kind_name191(node.kind);
      row.generator_class = generator_class_name191(node.generator_class);
      row.generator_stage_milli = node.generator_stage_milli;
      row.service_readiness_share_milli_permille =
          node.service_readiness_share_milli_permille;
      row.scheduling_need_milli_units_day =
          node.scheduling_need_milli_units_day;
      row.fuel_need_milli_units_day =
          node.fuel_need_milli_units_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_facility ? "DuplicateFacilityId"
                                     : "ok";
      if (!duplicate_facility) {
        for (const Diagnostic191& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == facility.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name191(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary191 {
  std::size_t facility_count = 0;
  std::size_t distinct_facility_count = 0;
  std::size_t node_count = 0;     // distinct facilities/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct facilities (a
  // withheld facility still contributes its authored
  // numbers here, as in road167; the per-facility
  // evaluation is what withholds).
  std::int64_t total_daily_generation_demand_milli_units = 0;
  std::int64_t mean_daily_generation_demand_milli_units = 0;
  std::int64_t total_floor_area_milli_m2 = 0;
  std::int64_t mean_floor_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_resource_outbound_milli_units_day = 0;
  std::int64_t total_resource_inbound_milli_units_day = 0;
  std::int64_t total_resource_losses_milli_units_day = 0;
  std::int64_t total_online_generators_milli_units = 0;
  std::int64_t total_generator_capacity_milli_units = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t grid_bank_count = 0;
  std::size_t generator_bank_count = 0;
  std::int64_t mean_generator_stage_milli = 0;
  std::int64_t total_scheduling_need_milli_units_day = 0;
  std::size_t withheld_facility_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t facility_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary191 summary191(const State191& state) {
  Summary191 summary;
  summary.facility_count = state.facilities.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t generator_stage_sum = 0;
  std::set<std::string> seen;
  for (const Facility191& facility : state.facilities) {
    if (!seen.insert(facility.id).second) continue;
    ++summary.distinct_facility_count;
    summary.node_count += distinct_nodes191(facility).size();
    summary.link_count +=
        distinct_links191(facility).size();
    summary.total_daily_generation_demand_milli_units +=
        facility.daily_generation_demand_milli_units;
    summary.total_floor_area_milli_m2 +=
        facility.floor_area_milli_m2;
    summary.total_length_milli_km += total_length191(facility);
    summary.total_resource_outbound_milli_units_day +=
        facility.resource_outbound_milli_units_day;
    summary.total_resource_inbound_milli_units_day +=
        facility.resource_inbound_milli_units_day;
    summary.total_resource_losses_milli_units_day +=
        facility.resource_losses_milli_units_day;
    for (const Node191* node : distinct_nodes191(facility)) {
      summary.total_online_generators_milli_units +=
          node->online_generators_milli_units;
      summary.total_generator_capacity_milli_units +=
          node->generator_capacity_milli_units;
    }
    temperature_sum += facility.temperature_milli_c;
    connectivity_sum += connectivity_permille191(facility);
    summary.grid_bank_count +=
        node_kind_count191(facility, NodeKind191::GridBank);
    summary.generator_bank_count +=
        node_kind_count191(facility, NodeKind191::GeneratorBank);
    summary.total_scheduling_need_milli_units_day +=
        total_scheduling_need191(facility);
    for (const Node191* node : distinct_nodes191(facility))
      if (node->kind == NodeKind191::GeneratorBank)
        generator_stage_sum += node->generator_stage_milli;
    if (evaluate_facility191(state, facility.id).withheld)
      ++summary.withheld_facility_count;
  }
  if (summary.distinct_facility_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_facility_count);
    summary.mean_daily_generation_demand_milli_units =
        summary.total_daily_generation_demand_milli_units / distinct;
    summary.mean_floor_area_milli_m2 =
        summary.total_floor_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.generator_bank_count > 0)
    summary.mean_generator_stage_milli =
        generator_stage_sum /
        static_cast<std::int64_t>(summary.generator_bank_count);
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic191& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind191::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.facility_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven facility rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_main authors a zero length
// on its fuel_route link (ParameterOutOfRange);
// windowless_nuclear_plant authors a availability
// share under the nuclear_plant window
// (FacilityKindConflict); imbalanced_hydro_plant
// authors resource inbound above resource outbound
// plus resource losses (ResourceImbalance);
// dangling_hydro_plant authors a access_route link
// into a node that does not
// exist (DanglingNode); disconnected_hydro_plant
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_thermal_plant row stands last
// (DuplicateFacilityId). north_thermal_plant,
// coastal_hydro_plant, harbor_nuclear_plant,
// river_wind_farm and geothermal_plant_site are clean.
// Known total daily generation demand 380000000
// milli units, mean daily generation demand 38000000,
// total floor area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct facilities; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the availability share
// into the nuclear_plant window, rebalances
// resource outbound to resource inbound minus resource losses
// losses, repoints the dangling access_route at
// the fuel_dock node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten facilities, 60 nodes, 51 links,
// total length 219001 milli km, total
// resource outbound 390000000 milli units per day,
// mean connectivity 856 permille.
inline State191 make_demo_state191() {
  State191 state;
  state.capacity = 64;
  state.max_nodes_per_facility = 128;
  state.max_links_per_facility = 256;
  state.max_total_length_per_facility = 100000000;

  // Standard six-node / five-link facility:
  // fuel_dock, generation_line, plant_yard,
  // grid_bank, generator_bank (steam_turbine generator_class,
  // online generator stage),
  // generator_bank and control_desk nodes; fuel_route,
  // visitor_route, crew_route (fuel_route outside
  // crew_route facility kinds), connector and
  // access_route links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, FacilityKind191 kind,
                           std::int64_t catchment_span,
                           std::int64_t area,
                           std::int64_t operational_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t resource_outbound,
                           std::int64_t resource_losses,
                           std::int64_t availability_window,
                           std::int64_t temperature) {
    Facility191 facility = make_facility191(
        id, id, kind, catchment_span, area, operational_power, demand,
        capacity, inbound, resource_outbound, resource_losses, availability_window,
        temperature);
    const bool crew_route_ok =
        kind == FacilityKind191::HydroPlant ||
        kind == FacilityKind191::NuclearPlant ||
        kind == FacilityKind191::WindFarm ||
        kind == FacilityKind191::PumpedStorage;
    const bool geothermal_plant = kind == FacilityKind191::GeothermalPlant;
    const std::int64_t share = geothermal_plant ? 10000 : 20000;
    const std::int64_t scheduling_loss = 1000000 * share / 1000000;
    const ChannelClass191 main_channel_class =
        geothermal_plant ? ChannelClass191::ControlConsole
             : (kind == FacilityKind191::ThermalPlant
                    ? ChannelClass191::PlantVan
                    : ChannelClass191::FuelTanker);
    const ChannelClass191 connector_channel_class =
        geothermal_plant ? ChannelClass191::ControlConsole : ChannelClass191::PlantVan;
    facility.nodes.push_back(make_node191(
        "fuel_dock_node", "FuelDock", NodeKind191::FuelDock,
        -12000000, 0, catchment_span, 5000000, 4000000));
    facility.nodes.push_back(make_node191(
        "generation_line_node", "GenerationLine", NodeKind191::GenerationLine,
        -4000000, 0, catchment_span, 6000000, 0));
    facility.nodes.push_back(make_node191(
        "plant_yard_node", "PlantYard",
        NodeKind191::PlantYard, 0, 0, catchment_span, 4000000, 0));
    facility.nodes.push_back(make_node191(
        "grid_bank", "GridBank", NodeKind191::GridBank, 6000000, 0,
        catchment_span, 3000000, -2500000));
    facility.nodes.push_back(make_node191(
        "generator_bank_node", "GeneratorBank", NodeKind191::GeneratorBank,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    facility.nodes.push_back(make_node191(
        "control_desk_node", "ControlDesk", NodeKind191::ControlDesk, 10000000,
        0, catchment_span, 1000000, 0));
    facility.links.push_back(make_link191(
        "inbound_fuel", "Inbound fuel route", LinkKind191::FuelRoute,
        main_channel_class, "fuel_dock_node", "generation_line_node", 12000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link191(
        "visitor_route", "Access link",
        LinkKind191::VisitorRoute,
        geothermal_plant ? ChannelClass191::ControlConsole : ChannelClass191::CrewShuttle,
        "generation_line_node", "plant_yard_node", 2000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link191(
        "grid_bank_feed", "GridBank feed",
        crew_route_ok ? LinkKind191::CrewRoute : LinkKind191::FuelRoute,
        main_channel_class, "plant_yard_node", "grid_bank", 5000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link191(
        "generator_bank_tie", "GeneratorBank connector", LinkKind191::Connector,
        connector_channel_class, "generation_line_node", "generator_bank_node", 3000, 2000,
        70000, catchment_span, share, 1000000, 2000000, scheduling_loss));
    facility.links.push_back(make_link191(
        "control_desk_access_route", "ControlDesk access_route link", LinkKind191::AccessRoute,
        geothermal_plant ? ChannelClass191::ControlConsole
             : (kind == FacilityKind191::ThermalPlant
                    ? ChannelClass191::MobileAccess
                    : ChannelClass191::FuelTanker),
        "grid_bank", "control_desk_node", 1000, 2000, 70000, catchment_span,
        share, 1000000, 2000000, scheduling_loss));
    return facility;
  };

  Facility191 north = standard(
      "north_thermal_plant", FacilityKind191::ThermalPlant, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Facility191 city = standard(
      "coastal_hydro_plant", FacilityKind191::HydroPlant, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Facility191 harbor = standard(
      "harbor_nuclear_plant", FacilityKind191::NuclearPlant, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Facility191 river = standard(
      "river_wind_farm", FacilityKind191::WindFarm, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Facility191 geothermal_plant_site = standard(
      "geothermal_plant_site", FacilityKind191::GeothermalPlant, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Facility191 broken = standard(
      "broken_main", FacilityKind191::HydroPlant, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Facility191 windowless = standard(
      "windowless_nuclear_plant", FacilityKind191::NuclearPlant, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Facility191 imbalanced = standard(
      "imbalanced_hydro_plant", FacilityKind191::HydroPlant,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Facility191 dangling = standard(
      "dangling_hydro_plant", FacilityKind191::HydroPlant,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link191(
      "ghost_access_route", "Ghost access_route link", LinkKind191::AccessRoute,
      ChannelClass191::FuelTanker, "generation_line_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Facility191 split = standard(
      "disconnected_hydro_plant", FacilityKind191::HydroPlant,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: fuel_dock/generation_line/plant_yard and
  // grid_bank/generator_bank/control_desk (the
  // dangling facility carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "grid_bank";
  split.links[2].to_node = "generator_bank_node";
  split.links[3].from_node = "generator_bank_node";
  split.links[3].to_node = "control_desk_node";

  state.facilities.push_back(north);
  state.facilities.push_back(city);
  state.facilities.push_back(harbor);
  state.facilities.push_back(river);
  state.facilities.push_back(geothermal_plant_site);
  state.facilities.push_back(broken);
  state.facilities.push_back(windowless);
  state.facilities.push_back(imbalanced);
  state.facilities.push_back(dangling);
  state.facilities.push_back(split);
  state.facilities.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte191(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text191(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte191(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text191(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte191(static_cast<unsigned char>(c)))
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
    if (safe_byte191(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines191(
    const std::string& text) {
  std::vector<std::string> links;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      links.push_back(text.substr(begin));
      break;
    }
    links.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return links;
}
inline std::vector<std::string> split_fields191(
    const std::string& link) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin <= link.size()) {
    const std::size_t space = link.find(' ', begin);
    if (space == std::string::npos) {
      fields.push_back(link.substr(begin));
      break;
    }
    fields.push_back(link.substr(begin, space - begin));
    begin = space + 1;
  }
  return fields;
}
inline bool field_value191(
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
inline bool parse_u64_191(const std::string& text,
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
inline bool parse_i64_191(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_191(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag191(const std::string& text, bool* out) {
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
inline std::string malformed191(const std::string& where) {
  return err191("Malformed", where);
}
inline bool facility_kind_from191(const std::string& name,
                             FacilityKind191* out) {
  const FacilityKind191 all[] = {
      FacilityKind191::ThermalPlant,   FacilityKind191::HydroPlant,
      FacilityKind191::NuclearPlant, FacilityKind191::WindFarm,
      FacilityKind191::SolarFarm,     FacilityKind191::GeothermalPlant,
      FacilityKind191::PumpedStorage,    FacilityKind191::BiomassPlant};
  for (FacilityKind191 value : all)
    if (name == facility_kind_name191(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from191(const std::string& name,
                              NodeKind191* out) {
  const NodeKind191 all[] = {
      NodeKind191::Gatehouse,    NodeKind191::ControlDesk,
      NodeKind191::PlantYard,      NodeKind191::BusbarCorridor,
      NodeKind191::GenerationLine, NodeKind191::FuelDock,
      NodeKind191::GridBank,      NodeKind191::GeneratorBank};
  for (NodeKind191 value : all)
    if (name == node_kind_name191(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from191(const std::string& name,
                                 LinkKind191* out) {
  const LinkKind191 all[] = {
      LinkKind191::FuelRoute, LinkKind191::CrewRoute,
      LinkKind191::Connector, LinkKind191::VisitorRoute,
      LinkKind191::GridRoute,   LinkKind191::AccessRoute};
  for (LinkKind191 value : all)
    if (name == link_kind_name191(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool channel_class_from191(const std::string& name,
                            ChannelClass191* out) {
  const ChannelClass191 all[] = {
      ChannelClass191::FuelTanker, ChannelClass191::CrewShuttle,
      ChannelClass191::PlantVan,  ChannelClass191::MobileAccess,
      ChannelClass191::ControlConsole,    ChannelClass191::RemoteMonitoring};
  for (ChannelClass191 value : all)
    if (name == channel_class_name191(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool generator_class_from191(const std::string& name,
                         GeneratorClass191* out) {
  const GeneratorClass191 all[] = {
      GeneratorClass191::Empty,   GeneratorClass191::SteamTurbine,
      GeneratorClass191::GasTurbine,     GeneratorClass191::HydroTurbine,
      GeneratorClass191::WindTurbine,  GeneratorClass191::PvArray,
      GeneratorClass191::ReactorUnit, GeneratorClass191::ReserveUnit};
  for (GeneratorClass191 value : all)
    if (name == generator_class_name191(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link191(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed191(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_191(link.substr(prefix.size()), &parsed)) {
    *error = malformed191(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed191(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize191(const State191& state) {
  std::string out = "weftforge-powerplant191 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_facility=" +
         std::to_string(state.max_nodes_per_facility);
  out += " max_links_per_facility=" +
         std::to_string(state.max_links_per_facility);
  out += " max_total_length_per_facility=" +
         std::to_string(state.max_total_length_per_facility);
  out += "\n";
  out += "facilities count=" +
         std::to_string(state.facilities.size()) + "\n";
  for (const Facility191& facility : state.facilities) {
    out += "facility id=" + facility.id;
    out += " name=" + detail::encode_text191(facility.name);
    out += " facility_kind=";
    out += facility_kind_name191(facility.kind);
    out += " catchment_span_milli_km=" +
           std::to_string(facility.catchment_span_milli_km);
    out += " floor_area_milli_m2=" +
           std::to_string(facility.floor_area_milli_m2);
    out += " operational_power_milli_kw=" +
           std::to_string(facility.operational_power_milli_kw);
    out += " daily_generation_demand_milli_units=" +
           std::to_string(facility.daily_generation_demand_milli_units);
    out += " daily_service_capacity_milli_units=" +
           std::to_string(
               facility.daily_service_capacity_milli_units);
    out += " resource_inbound_milli_units_day=" +
           std::to_string(facility.resource_inbound_milli_units_day);
    out += " resource_outbound_milli_units_day=" +
           std::to_string(facility.resource_outbound_milli_units_day);
    out += " resource_losses_milli_units_day=" +
           std::to_string(facility.resource_losses_milli_units_day);
    out += " availability_share_milli_permille=" +
           std::to_string(facility.availability_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(facility.temperature_milli_c);
    out += " nodes=" + std::to_string(facility.nodes.size());
    out += " links=" +
           std::to_string(facility.links.size());
    out += "\n";
    for (const Node191& node : facility.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text191(node.name);
      out += " kind=";
      out += node_kind_name191(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " service_readiness_share_milli_permille=" +
             std::to_string(node.service_readiness_share_milli_permille);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(node.scheduling_capacity_milli_units_day);
      out += " net_resource_flow_milli_units_day=" +
             std::to_string(node.net_resource_flow_milli_units_day);
      out += " online_generators_milli_units=" +
             std::to_string(node.online_generators_milli_units);
      out += " generator_capacity_milli_units=" +
             std::to_string(node.generator_capacity_milli_units);
      out += " generator_class=";
      out += generator_class_name191(node.generator_class);
      out += " generator_stage_milli=" +
             std::to_string(node.generator_stage_milli);
      out += " scheduling_need_milli_units_day=" +
             std::to_string(node.scheduling_need_milli_units_day);
      out += " fuel_need_milli_units_day=" +
             std::to_string(
                 node.fuel_need_milli_units_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link191& link : facility.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text191(link.name);
      out += " kind=";
      out += link_kind_name191(link.kind);
      out += " channel_class=";
      out += channel_class_name191(link.channel_class);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " leg_count_milli=" +
             std::to_string(link.leg_count_milli);
      out += " shift_capacity_milli_persons=" +
             std::to_string(link.shift_capacity_milli_persons);
      out += " service_radius_milli_km=" +
             std::to_string(link.service_radius_milli_km);
      out += " scheduling_loss_share_milli_permille=" +
             std::to_string(link.scheduling_loss_share_milli_permille);
      out += " scheduling_flow_milli_units_day=" +
             std::to_string(link.scheduling_flow_milli_units_day);
      out += " scheduling_capacity_milli_units_day=" +
             std::to_string(link.scheduling_capacity_milli_units_day);
      out += " scheduling_loss_milli_units_day=" +
             std::to_string(link.scheduling_loss_milli_units_day);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// node / link defects) round-trip as
// diagnostics.
inline std::string deserialize191(const std::string& text,
                                  State191* target) {
  if (target == nullptr)
    return detail::err191("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines191(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-powerplant191 1")
    return detail::malformed191("header");
  State191 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields191(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value191(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value191(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value191(fields, 3,
                                "max_nodes_per_facility",
                                &max_nodes) ||
        !detail::field_value191(fields, 4,
                                "max_links_per_facility",
                                &max_links) ||
        !detail::field_value191(
            fields, 5, "max_total_length_per_facility",
            &max_length))
      return detail::malformed191("settings");
    bool authored_only = false;
    if (!detail::parse_flag191(authored, &authored_only))
      return detail::malformed191("settings_authored_only");
    if (!authored_only)
      return detail::err191("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_191(capacity, &parsed) ||
        parsed > kMaxFacilitys191)
      return detail::malformed191("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_191(max_nodes, &parsed) ||
        parsed > kMaxNodesPerFacility191)
      return detail::malformed191("settings_max_nodes");
    candidate.max_nodes_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_191(max_links, &parsed) ||
        parsed > kMaxLinksPerFacility191)
      return detail::malformed191("settings_max_links");
    candidate.max_links_per_facility =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_191(
            max_length, &candidate.max_total_length_per_facility))
      return detail::malformed191("settings_max_length");
  }
  std::size_t facility_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link191(next(), "facilities",
                                     kMaxFacilitys191,
                                     &facility_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < facility_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields191(next());
    if (fields.size() != 16 || fields[0] != "facility")
      return detail::malformed191("facility_shape");
    Facility191 facility;
    std::string value;
    if (!detail::field_value191(fields, 1, "id", &facility.id))
      return detail::malformed191("facility_id_field");
    if (!detail::field_value191(fields, 2, "name", &value) ||
        !detail::decode_text191(value, &facility.name))
      return detail::malformed191("facility_name_escape");
    if (!detail::field_value191(fields, 3, "facility_kind",
                                &value) ||
        !detail::facility_kind_from191(value, &facility.kind))
      return detail::malformed191("facility_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value191(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_191(value, out);
    };
    if (!number(4, "catchment_span_milli_km",
                &facility.catchment_span_milli_km))
      return detail::malformed191("facility_catchment_span");
    if (!number(5, "floor_area_milli_m2",
                &facility.floor_area_milli_m2))
      return detail::malformed191("facility_floor_area");
    if (!number(6, "operational_power_milli_kw",
                &facility.operational_power_milli_kw))
      return detail::malformed191("facility_annual_operational_power");
    if (!number(7, "daily_generation_demand_milli_units",
                &facility.daily_generation_demand_milli_units))
      return detail::malformed191("facility_daily_generation_demand");
    if (!number(8, "daily_service_capacity_milli_units",
                &facility.daily_service_capacity_milli_units))
      return detail::malformed191("facility_daily_service_capacity");
    if (!number(9, "resource_inbound_milli_units_day",
                &facility.resource_inbound_milli_units_day))
      return detail::malformed191("facility_resource_inbound");
    if (!number(10, "resource_outbound_milli_units_day",
                &facility.resource_outbound_milli_units_day))
      return detail::malformed191("facility_resource_outbound");
    if (!number(11, "resource_losses_milli_units_day",
                &facility.resource_losses_milli_units_day))
      return detail::malformed191("facility_resource_losses");
    if (!number(12, "availability_share_milli_permille",
                &facility.availability_share_milli_permille))
      return detail::malformed191("facility_availability_share");
    if (!number(13, "temperature_milli_c",
                &facility.temperature_milli_c))
      return detail::malformed191("facility_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value191(fields, 14, "nodes", &value) ||
        !detail::parse_u64_191(value, &node_count) ||
        node_count > kMaxNodesPerFacility191)
      return detail::malformed191("facility_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value191(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_191(value, &link_count) ||
        link_count > kMaxLinksPerFacility191)
      return detail::malformed191("facility_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields191(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed191("node_shape");
      Node191 node;
      if (!detail::field_value191(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed191("node_id_field");
      if (!detail::field_value191(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text191(value, &node.name))
        return detail::malformed191("node_name_escape");
      if (!detail::field_value191(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from191(value, &node.kind))
        return detail::malformed191("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value191(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_191(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed191("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed191("node_y");
      if (!node_number(6, "service_readiness_share_milli_permille",
                       &node.service_readiness_share_milli_permille))
        return detail::malformed191("node_service_readiness_share");
      if (!node_number(7, "scheduling_capacity_milli_units_day",
                       &node.scheduling_capacity_milli_units_day))
        return detail::malformed191("node_scheduling_capacity");
      if (!node_number(8, "net_resource_flow_milli_units_day",
                       &node.net_resource_flow_milli_units_day))
        return detail::malformed191("node_net_flow");
      if (!node_number(9, "online_generators_milli_units",
                       &node.online_generators_milli_units))
        return detail::malformed191("node_online_generators");
      if (!node_number(10, "generator_capacity_milli_units",
                       &node.generator_capacity_milli_units))
        return detail::malformed191("node_generator_capacity");
      if (!detail::field_value191(node_fields, 11, "generator_class",
                                  &value) ||
          !detail::generator_class_from191(value, &node.generator_class))
        return detail::malformed191("node_generator_class");
      if (!node_number(12, "generator_stage_milli",
                       &node.generator_stage_milli))
        return detail::malformed191("node_generator_stage");
      if (!node_number(13, "scheduling_need_milli_units_day",
                       &node.scheduling_need_milli_units_day))
        return detail::malformed191("node_scheduling_need");
      if (!node_number(14, "fuel_need_milli_units_day",
                       &node.fuel_need_milli_units_day))
        return detail::malformed191("node_fuel_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed191("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed191("node_temp_max");
      facility.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields191(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed191("link_shape");
      Link191 link;
      if (!detail::field_value191(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed191("link_id_field");
      if (!detail::field_value191(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text191(value, &link.name))
        return detail::malformed191("link_name_escape");
      if (!detail::field_value191(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from191(value, &link.kind))
        return detail::malformed191("link_kind");
      if (!detail::field_value191(link_fields, 4, "channel_class",
                                  &value) ||
          !detail::channel_class_from191(value, &link.channel_class))
        return detail::malformed191("link_channel_class");
      if (!detail::field_value191(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed191("link_from_node_field");
      if (!detail::field_value191(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed191("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value191(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_191(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed191("link_length");
      if (!link_number(8, "leg_count_milli",
                          &link.leg_count_milli))
        return detail::malformed191("link_leg_count");
      if (!link_number(9, "shift_capacity_milli_persons",
                          &link.shift_capacity_milli_persons))
        return detail::malformed191("link_section");
      if (!link_number(10, "service_radius_milli_km",
                          &link.service_radius_milli_km))
        return detail::malformed191("link_pressure_rating");
      if (!link_number(11, "scheduling_loss_share_milli_permille",
                          &link.scheduling_loss_share_milli_permille))
        return detail::malformed191("link_scheduling_loss_share");
      if (!link_number(12, "scheduling_flow_milli_units_day",
                          &link.scheduling_flow_milli_units_day))
        return detail::malformed191("link_flow");
      if (!link_number(13, "scheduling_capacity_milli_units_day",
                          &link.scheduling_capacity_milli_units_day))
        return detail::malformed191("link_scheduling_capacity");
      if (!link_number(14, "scheduling_loss_milli_units_day",
                          &link.scheduling_loss_milli_units_day))
        return detail::malformed191("link_scheduling_loss");
      facility.links.push_back(link);
    }
    candidate.facilities.push_back(facility);
  }
  if (next() != "end") return detail::malformed191("missing_end");
  if (at != links.size()) return detail::malformed191("trailing");
  const std::string error = validate_state191(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity191(
    const Diagnostic191& diagnostic) {
  return std::string(diagnostic_kind_name191(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit191(State191* state,
                             State191 candidate) {
  const std::string error = validate_state191(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic191& diagnostic : diagnostics191(*state))
    ++before[diagnostic_identity191(diagnostic)];
  for (const Diagnostic191& diagnostic :
       diagnostics191(candidate)) {
    const std::string identity =
        diagnostic_identity191(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err191("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Facility191* mutable_facility191(State191* state,
                                      const std::string& id) {
  for (Facility191& facility : state->facilities)
    if (facility.id == id) return &facility;
  return nullptr;
}
inline Node191* mutable_node191(Facility191* facility,
                                const std::string& node_id) {
  for (Node191& node : facility->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link191* mutable_link191(
    Facility191* facility, const std::string& link_id) {
  for (Link191& link : facility->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string facility_unknown191(const std::string& id) {
  return err191("FacilityUnknown", "facility=" + id);
}
inline std::string node_unknown191(const std::string& id,
                                   const std::string& node_id) {
  return err191("NodeUnknown",
                "facility=" + id + ":node=" + node_id);
}
inline std::string link_unknown191(
    const std::string& id, const std::string& link_id) {
  return err191("LinkUnknown",
                "facility=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_facility191(State191* state,
                                  const Facility191& facility) {
  if (state == nullptr)
    return detail::err191("NullTarget", "add_facility");
  State191 candidate = *state;
  candidate.facilities.push_back(facility);
  return detail::commit191(state, std::move(candidate));
}

inline std::string remove_facility191(State191* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "remove_facility");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown191(id);
  State191 candidate = *state;
  candidate.facilities.erase(
      std::remove_if(candidate.facilities.begin(),
                     candidate.facilities.end(),
                     [&id](const Facility191& facility) {
                       return facility.id == id;
                     }),
      candidate.facilities.end());
  return detail::commit191(state, std::move(candidate));
}

inline std::string rename_facility_id191(
    State191* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "rename_facility_id");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown191(id);
  State191 candidate = *state;
  detail::mutable_facility191(&candidate, id)->id = new_id;
  return detail::commit191(state, std::move(candidate));
}

inline std::string set_facility_name191(State191* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_facility_name");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown191(id);
  State191 candidate = *state;
  detail::mutable_facility191(&candidate, id)->name = name;
  return detail::commit191(state, std::move(candidate));
}

// Facility kind and every facility parameter atomically,
// so no intermediate FacilityKindConflict or
// ResourceImbalance is created.
inline std::string set_facility_params191(
    State191* state, const std::string& id, FacilityKind191 kind,
    std::int64_t catchment_span_milli_km,
    std::int64_t floor_area_milli_m2,
    std::int64_t operational_power_milli_kw,
    std::int64_t daily_generation_demand_milli_units,
    std::int64_t daily_service_capacity_milli_units,
    std::int64_t resource_inbound_milli_units_day,
    std::int64_t resource_outbound_milli_units_day,
    std::int64_t resource_losses_milli_units_day,
    std::int64_t availability_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_facility_params");
  if (state->find_facility(id) == nullptr)
    return detail::facility_unknown191(id);
  State191 candidate = *state;
  Facility191* facility = detail::mutable_facility191(&candidate, id);
  facility->kind = kind;
  facility->catchment_span_milli_km = catchment_span_milli_km;
  facility->floor_area_milli_m2 = floor_area_milli_m2;
  facility->operational_power_milli_kw = operational_power_milli_kw;
  facility->daily_generation_demand_milli_units =
      daily_generation_demand_milli_units;
  facility->daily_service_capacity_milli_units =
      daily_service_capacity_milli_units;
  facility->resource_inbound_milli_units_day = resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day = resource_outbound_milli_units_day;
  facility->resource_losses_milli_units_day =
      resource_losses_milli_units_day;
  facility->availability_share_milli_permille =
      availability_share_milli_permille;
  facility->temperature_milli_c = temperature_milli_c;
  return detail::commit191(state, std::move(candidate));
}

inline std::string add_node191(State191* state,
                               const std::string& facility_id,
                               const Node191& node) {
  if (state == nullptr)
    return detail::err191("NullTarget", "add_node");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown191(facility_id);
  State191 candidate = *state;
  detail::mutable_facility191(&candidate, facility_id)
      ->nodes.push_back(node);
  return detail::commit191(state, std::move(candidate));
}

inline std::string remove_node191(State191* state,
                                  const std::string& facility_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "remove_node");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown191(facility_id, node_id);
  State191 candidate = *state;
  Facility191* target =
      detail::mutable_facility191(&candidate, facility_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node191& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit191(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same facility, in the
// same candidate.
inline std::string rename_node_id191(
    State191* state, const std::string& facility_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "rename_node_id");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_node(node_id) == nullptr)
    return detail::node_unknown191(facility_id, node_id);
  State191 candidate = *state;
  Facility191* target =
      detail::mutable_facility191(&candidate, facility_id);
  detail::mutable_node191(target, node_id)->id = new_id;
  for (Link191& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit191(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node191(State191* state,
                               const std::string& facility_id,
                               const Node191& node) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_node");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_node(node.id) == nullptr)
    return detail::node_unknown191(facility_id, node.id);
  State191 candidate = *state;
  *detail::mutable_node191(
      detail::mutable_facility191(&candidate, facility_id),
      node.id) = node;
  return detail::commit191(state, std::move(candidate));
}

inline std::string add_link191(State191* state,
                                  const std::string& facility_id,
                                  const Link191& link) {
  if (state == nullptr)
    return detail::err191("NullTarget", "add_link");
  if (state->find_facility(facility_id) == nullptr)
    return detail::facility_unknown191(facility_id);
  State191 candidate = *state;
  detail::mutable_facility191(&candidate, facility_id)
      ->links.push_back(link);
  return detail::commit191(state, std::move(candidate));
}

inline std::string remove_link191(
    State191* state, const std::string& facility_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "remove_link");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown191(facility_id, link_id);
  State191 candidate = *state;
  Facility191* target =
      detail::mutable_facility191(&candidate, facility_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link191& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit191(state, std::move(candidate));
}

inline std::string rename_link_id191(
    State191* state, const std::string& facility_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "rename_link_id");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_link(link_id) == nullptr)
    return detail::link_unknown191(facility_id, link_id);
  State191 candidate = *state;
  detail::mutable_link191(
      detail::mutable_facility191(&candidate, facility_id),
      link_id)
      ->id = new_id;
  return detail::commit191(state, std::move(candidate));
}

// Kind, channel_class, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or SchedulingLossConflict is
// created.
inline std::string set_link191(State191* state,
                                  const std::string& facility_id,
                                  const Link191& link) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_link");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_link(link.id) == nullptr)
    return detail::link_unknown191(facility_id, link.id);
  State191 candidate = *state;
  *detail::mutable_link191(
      detail::mutable_facility191(&candidate, facility_id),
      link.id) = link;
  return detail::commit191(state, std::move(candidate));
}

inline std::string swap_link191(State191* state,
                                   const std::string& facility_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err191("NullTarget", "swap_link");
  const Facility191* facility = state->find_facility(facility_id);
  if (facility == nullptr)
    return detail::facility_unknown191(facility_id);
  if (facility->find_link(first_id) == nullptr)
    return detail::link_unknown191(facility_id, first_id);
  if (facility->find_link(second_id) == nullptr)
    return detail::link_unknown191(facility_id, second_id);
  State191 candidate = *state;
  Facility191* target =
      detail::mutable_facility191(&candidate, facility_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit191(state, std::move(candidate));
}

inline std::string set_capacity191(State191* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_capacity");
  State191 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit191(state, std::move(candidate));
}

inline std::string set_limits191(
    State191* state, std::size_t max_nodes_per_facility,
    std::size_t max_links_per_facility,
    std::int64_t max_total_length_per_facility) {
  if (state == nullptr)
    return detail::err191("NullTarget", "set_limits");
  State191 candidate = *state;
  candidate.max_nodes_per_facility = max_nodes_per_facility;
  candidate.max_links_per_facility = max_links_per_facility;
  candidate.max_total_length_per_facility =
      max_total_length_per_facility;
  return detail::commit191(state, std::move(candidate));
}

inline std::string load_demo191(State191* state) {
  if (state == nullptr)
    return detail::err191("NullTarget", "load_demo");
  State191 candidate = make_demo_state191();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear191(State191* state) {
  if (state == nullptr)
    return detail::err191("NullTarget", "clear");
  State191 candidate = *state;
  candidate.facilities.clear();
  return detail::commit191(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a facility_kind clamp unbalancing gatehouse, a
// link clamp breaking loss time, a connector
// landing on a control_desk) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* facility_field191(
    Facility191* facility, const std::string& field) {
  if (field == "catchment_span_milli_km")
    return &facility->catchment_span_milli_km;
  if (field == "floor_area_milli_m2")
    return &facility->floor_area_milli_m2;
  if (field == "operational_power_milli_kw")
    return &facility->operational_power_milli_kw;
  if (field == "daily_generation_demand_milli_units")
    return &facility->daily_generation_demand_milli_units;
  if (field == "daily_service_capacity_milli_units")
    return &facility->daily_service_capacity_milli_units;
  if (field == "resource_inbound_milli_units_day")
    return &facility->resource_inbound_milli_units_day;
  if (field == "resource_outbound_milli_units_day")
    return &facility->resource_outbound_milli_units_day;
  if (field == "resource_losses_milli_units_day")
    return &facility->resource_losses_milli_units_day;
  if (field == "availability_share_milli_permille")
    return &facility->availability_share_milli_permille;
  if (field == "temperature_milli_c")
    return &facility->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field191(Node191* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "service_readiness_share_milli_permille")
    return &node->service_readiness_share_milli_permille;
  if (field == "scheduling_capacity_milli_units_day")
    return &node->scheduling_capacity_milli_units_day;
  if (field == "net_resource_flow_milli_units_day")
    return &node->net_resource_flow_milli_units_day;
  if (field == "online_generators_milli_units")
    return &node->online_generators_milli_units;
  if (field == "generator_capacity_milli_units")
    return &node->generator_capacity_milli_units;
  if (field == "generator_stage_milli")
    return &node->generator_stage_milli;
  if (field == "scheduling_need_milli_units_day")
    return &node->scheduling_need_milli_units_day;
  if (field == "fuel_need_milli_units_day")
    return &node->fuel_need_milli_units_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field191(
    Link191* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "leg_count_milli")
    return &link->leg_count_milli;
  if (field == "shift_capacity_milli_persons") return &link->shift_capacity_milli_persons;
  if (field == "service_radius_milli_km")
    return &link->service_radius_milli_km;
  if (field == "scheduling_loss_share_milli_permille")
    return &link->scheduling_loss_share_milli_permille;
  if (field == "scheduling_flow_milli_units_day")
    return &link->scheduling_flow_milli_units_day;
  if (field == "scheduling_capacity_milli_units_day")
    return &link->scheduling_capacity_milli_units_day;
  if (field == "scheduling_loss_milli_units_day")
    return &link->scheduling_loss_milli_units_day;
  return nullptr;
}
// Rebalance authored generator_class exactly: resource outbound
// use takes resource inbound minus resource losses;
// resource losses above resource inbound are trimmed to
// resource inbound with zero resource outbound.
inline void rebalance_generator_class191(Facility191* facility) {
  facility->resource_inbound_milli_units_day = clamp191(
      facility->resource_inbound_milli_units_day, 0,
      kMaxGeneratorClassMilliUnitsDay191);
  facility->resource_losses_milli_units_day = clamp191(
      facility->resource_losses_milli_units_day, 0,
      kMaxGeneratorClassMilliUnitsDay191);
  if (facility->resource_losses_milli_units_day >
      facility->resource_inbound_milli_units_day)
    facility->resource_losses_milli_units_day =
        facility->resource_inbound_milli_units_day;
  facility->resource_outbound_milli_units_day =
      facility->resource_inbound_milli_units_day -
      facility->resource_losses_milli_units_day;
}
// Clamp the facility_kind-window fields into the
// window, rebalance generator_class, raise daily capacity
// to the authored daily demand and raise link
// service radiuss to a raised facility
// length,
// so a facility heal creates no FacilityKindConflict,
// ResourceImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_facility191(Facility191* facility) {
  const FacilityKindRange191 range =
      facility_kind_range191(facility->kind);
  facility->floor_area_milli_m2 = clamp191(
      facility->floor_area_milli_m2, range.area_lo,
      range.area_hi);
  facility->operational_power_milli_kw = clamp191(
      facility->operational_power_milli_kw, range.operational_power_lo,
      range.operational_power_hi);
  facility->availability_share_milli_permille = clamp191(
      facility->availability_share_milli_permille, range.availability_window_lo,
      range.availability_window_hi);
  facility->catchment_span_milli_km = clamp191(
      facility->catchment_span_milli_km, range.length_lo,
      range.length_hi);
  facility->temperature_milli_c = clamp191(
      facility->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_generator_class191(facility);
  if (facility->daily_generation_demand_milli_units >
      facility->daily_service_capacity_milli_units) {
    facility->daily_service_capacity_milli_units =
        std::min<std::int64_t>(
            kMaxDailyGenerationMilliUnits191,
            facility->daily_generation_demand_milli_units);
    if (facility->daily_generation_demand_milli_units >
        facility->daily_service_capacity_milli_units)
      facility->daily_generation_demand_milli_units =
          facility->daily_service_capacity_milli_units;
  }
  for (Link191& link : facility->links)
    if (link.service_radius_milli_km >= 0 &&
        link.service_radius_milli_km <
            facility->catchment_span_milli_km)
      link.service_radius_milli_km =
          facility->catchment_span_milli_km;
  // Widen generator_class temperature windows to the
  // settled ambient temperature so a facility heal
  // creates no TemperatureConflict.
  for (Node191& node : facility->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind191::GeneratorBank &&
        node.generator_class != GeneratorClass191::Empty) {
      if (facility->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = facility->temperature_milli_c;
      if (facility->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = facility->temperature_milli_c;
    }
  }
}
// Settle a node net resource flow / generator_bank / generator_class
// state: clamp domains, net resource flow sign matches
// the kind, net resource flow within scheduling capacity,
// online generators only on a generator_bank node and
// never above generator_bank capacity, generator-class definition
// matches the kind, service_readiness_share settled out
// of congestion and generator_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, GeneratorSaturationRisk or
// TemperatureConflict.
inline void settle_node191(
    Node191* node,
    FacilityKind191 facility_kind =
        FacilityKind191::HydroPlant) {
  node->x_milli_m = clamp191(node->x_milli_m,
                            -kMaxCoordinateMilliM191,
                            kMaxCoordinateMilliM191);
  node->y_milli_m = clamp191(node->y_milli_m,
                            -kMaxCoordinateMilliM191,
                            kMaxCoordinateMilliM191);
  node->service_readiness_share_milli_permille = clamp191(
      node->service_readiness_share_milli_permille,
      kMinServiceReadinessShareMilliPermille191,
      kMaxServiceReadinessShareMilliPermille191);
  node->scheduling_capacity_milli_units_day = clamp191(
      node->scheduling_capacity_milli_units_day, 0,
      kMaxNodeLineCapacityMilliUnitsDay191);
  node->net_resource_flow_milli_units_day = clamp191(
      node->net_resource_flow_milli_units_day, -kMaxNetResourceFlowMilliUnitsDay191,
      kMaxNetResourceFlowMilliUnitsDay191);
  node->online_generators_milli_units = clamp191(
      node->online_generators_milli_units, 0,
      kMaxOnlineGeneratorsMilliUnits191);
  node->generator_capacity_milli_units = clamp191(
      node->generator_capacity_milli_units, 0,
      kMaxOnlineGeneratorsMilliUnits191);
  if (node->kind == NodeKind191::FuelDock &&
      node->net_resource_flow_milli_units_day < 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind == NodeKind191::GridBank &&
      node->net_resource_flow_milli_units_day > 0)
    node->net_resource_flow_milli_units_day = 0;
  if (node->kind != NodeKind191::FuelDock &&
      node->kind != NodeKind191::GridBank &&
      node->kind != NodeKind191::GeneratorBank)
    node->net_resource_flow_milli_units_day = 0;
  node->net_resource_flow_milli_units_day = clamp191(
      node->net_resource_flow_milli_units_day, -node->scheduling_capacity_milli_units_day,
      node->scheduling_capacity_milli_units_day);
  if (node->kind != NodeKind191::GeneratorBank) {
    node->online_generators_milli_units = 0;
    node->generator_capacity_milli_units = 0;
  } else {
    if (node->generator_capacity_milli_units <
        node->online_generators_milli_units)
      node->generator_capacity_milli_units =
          node->online_generators_milli_units;
    if (node->net_resource_flow_milli_units_day != 0 &&
        node->generator_capacity_milli_units == 0)
      node->generator_capacity_milli_units =
          node->net_resource_flow_milli_units_day > 0
              ? node->net_resource_flow_milli_units_day
              : -node->net_resource_flow_milli_units_day;
  }
  node->generator_stage_milli = clamp191(
      node->generator_stage_milli, 0, kMaxGeneratorStageMilli191);
  node->scheduling_need_milli_units_day = clamp191(
      node->scheduling_need_milli_units_day, 0,
      kMaxSchedulingNeedMilliUnitsDay191);
  node->fuel_need_milli_units_day = clamp191(
      node->fuel_need_milli_units_day, 0,
      kMaxFuelNeedMilliUnitsDay191);
  node->temp_min_milli_c = clamp191(
      node->temp_min_milli_c, kMinTemperatureMilliC191,
      kMaxTemperatureMilliC191);
  node->temp_max_milli_c = clamp191(
      node->temp_max_milli_c, kMinTemperatureMilliC191,
      kMaxTemperatureMilliC191);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind191::GeneratorBank) {
    if (node->generator_class == GeneratorClass191::Empty)
      node->generator_class = GeneratorClass191::SteamTurbine;
    if (node->generator_stage_milli < 1000)
      node->generator_stage_milli = 3000;
    if (node->scheduling_need_milli_units_day <= 0)
      node->scheduling_need_milli_units_day = 5000;
    if (node->fuel_need_milli_units_day <= 0)
      node->fuel_need_milli_units_day = 8000;
    const std::int64_t congestion_floor =
        node->scheduling_need_milli_units_day *
        kCongestionPerSchedulingNeed191;
    if (node->service_readiness_share_milli_permille < congestion_floor)
      node->service_readiness_share_milli_permille = congestion_floor;
    if (node->generator_class != GeneratorClass191::GasTurbine &&
        facility_kind != FacilityKind191::GeothermalPlant &&
        node->generator_capacity_milli_units > 0 &&
        node->online_generators_milli_units * 1000 >
            kGeneratorSaturationOccupancyPermille191 *
                node->generator_capacity_milli_units)
      node->online_generators_milli_units =
          kGeneratorSaturationOccupancyPermille191 *
              node->generator_capacity_milli_units / 1000;
  } else {
    node->generator_class = GeneratorClass191::Empty;
    node->generator_stage_milli = 0;
    node->scheduling_need_milli_units_day = 0;
    node->fuel_need_milli_units_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// control_desk), excluding the given id; "" when none.
inline std::string anchor_node191(const Facility191& facility,
                                  const std::string& exclude) {
  for (const Node191* node : distinct_nodes191(facility))
    if (node->id != exclude &&
        node->kind != NodeKind191::ControlDesk)
      return node->id;
  return "";
}
inline std::string unique_link_id191(
    const Facility191& facility, const std::string& base) {
  if (facility.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id191(
    const Facility191& facility, const std::string& base) {
  if (facility.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (facility.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / channel_class / facility_kind contradictions
// and settle scheduling_loss on gatehouse times scheduling_loss
// share, so a
// link heal creates no TopologyConflict,
// SchedulingLossConflict or CapacityExceeded.
inline void settle_link191(Facility191* facility, Link191* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node191(*facility, link->from_node);
    if (target.empty()) {
      for (const Node191* node : distinct_nodes191(*facility))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id191(*facility, "heal_meter");
      facility->nodes.push_back(make_node191(
          target, "Heal control_desk", NodeKind191::ControlDesk, 0, 0,
          facility->catchment_span_milli_km, 1000000, 0));
    } else {
      Node191* node = mutable_node191(facility, target);
      if (node != nullptr && node->kind == NodeKind191::ControlDesk &&
          node_degree191(*facility, target) >= 1) {
        node->kind = NodeKind191::Gatehouse;
        settle_node191(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind191::CrewRoute &&
      facility->kind != FacilityKind191::HydroPlant &&
      facility->kind != FacilityKind191::NuclearPlant &&
      facility->kind != FacilityKind191::WindFarm &&
      facility->kind != FacilityKind191::PumpedStorage)
    link->kind = LinkKind191::Connector;
  if (link->channel_class == ChannelClass191::ControlConsole &&
      facility->kind != FacilityKind191::GeothermalPlant &&
      facility->kind != FacilityKind191::NuclearPlant &&
      facility->kind != FacilityKind191::WindFarm)
    link->channel_class = ChannelClass191::FuelTanker;
  if (facility->kind == FacilityKind191::GeothermalPlant &&
      link->channel_class != ChannelClass191::ControlConsole)
    link->channel_class = ChannelClass191::ControlConsole;
  link->length_milli_km =
      clamp191(link->length_milli_km, 1, kMaxLengthMilliKm191);
  link->leg_count_milli = clamp191(
      (link->leg_count_milli + 500) / 1000 * 1000,
      kMinLegCountMilli191, kMaxLegCountMilli191);
  link->shift_capacity_milli_persons = clamp191(
      link->shift_capacity_milli_persons,
      kMinShiftCapacityMilliPersons191,
      kMaxShiftCapacityMilliPersons191);
  link->service_radius_milli_km = clamp191(
      link->service_radius_milli_km, 0,
      kMaxServiceRadiusMilliDm191);
  std::int64_t rating_cap = kMaxServiceRadiusMilliDm191;
  if (facility->kind == FacilityKind191::SolarFarm)
    rating_cap = kMaxSolarFarmServiceRadiusMilliDm191;
  if (facility->kind == FacilityKind191::BiomassPlant)
    rating_cap = kMaxBiomassPlantServiceRadiusMilliDm191;
  if (link->service_radius_milli_km > rating_cap)
    link->service_radius_milli_km = rating_cap;
  if (link->service_radius_milli_km <
          facility->catchment_span_milli_km &&
      facility->catchment_span_milli_km <= rating_cap &&
      facility->catchment_span_milli_km >=
          kMinServiceSpanMilliKm191)
    link->service_radius_milli_km =
        facility->catchment_span_milli_km;
  link->scheduling_loss_share_milli_permille = clamp191(
      link->scheduling_loss_share_milli_permille, 0,
      kMaxSchedulingLossShareMilliPermille191);
  if (facility->kind == FacilityKind191::GeothermalPlant &&
      link->scheduling_loss_share_milli_permille >
          kMaxGeothermalPlantSchedulingLossShareMilliPermille191)
    link->scheduling_loss_share_milli_permille =
        kMaxGeothermalPlantSchedulingLossShareMilliPermille191;
  link->scheduling_flow_milli_units_day =
      clamp191(link->scheduling_flow_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay191);
  link->scheduling_capacity_milli_units_day =
      clamp191(link->scheduling_capacity_milli_units_day, 0, kMaxLinkFlowMilliUnitsDay191);
  if (link->scheduling_flow_milli_units_day > link->scheduling_capacity_milli_units_day)
    link->scheduling_capacity_milli_units_day = link->scheduling_flow_milli_units_day;
  const Node191* from = facility->find_node(link->from_node);
  const Node191* to = facility->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind191::VisitorRoute &&
        from->kind != NodeKind191::PlantYard &&
        to->kind != NodeKind191::PlantYard)
      link->kind = LinkKind191::Connector;
    if (link->kind == LinkKind191::GridRoute &&
        from->kind != NodeKind191::BusbarCorridor &&
        from->kind != NodeKind191::GenerationLine &&
        to->kind != NodeKind191::BusbarCorridor &&
        to->kind != NodeKind191::GenerationLine)
      link->kind = LinkKind191::Connector;
  }
  link->scheduling_loss_milli_units_day = clamp191(expected_scheduling_loss191(*link), 0,
                                 kMaxSchedulingLossMilliUnitsDay191);
}
// Placeholder connector link between two nodes, authored
// clean for the facility kind (kind, channel_class,
// service radius at catchment span,
// scheduling_loss settled, gatehouse
// under capacity, signature new in the facility).
inline Link191 placeholder_connector_link191(
    const Facility191& facility, const std::string& from,
    const std::string& to) {
  ChannelClass191 channel_class = ChannelClass191::FuelTanker;
  std::int64_t circuits = 2000;
  if (facility.kind == FacilityKind191::GeothermalPlant)
    channel_class = ChannelClass191::ControlConsole;
  if (facility.kind == FacilityKind191::SolarFarm) {
    channel_class = ChannelClass191::MobileAccess;
    circuits = 1000;
  }
  if (facility.kind == FacilityKind191::BiomassPlant) {
    channel_class = ChannelClass191::RemoteMonitoring;
    circuits = 1000;
  }
  const std::int64_t rating = clamp191(
      facility.catchment_span_milli_km,
      kMinServiceSpanMilliKm191,
      kMaxServiceRadiusMilliDm191);
  const std::int64_t share =
      facility.kind == FacilityKind191::GeothermalPlant ? 10000 : 20000;
  Link191 link = make_link191(
      unique_link_id191(facility, "heal_tie"), "Heal connector",
      LinkKind191::Connector, channel_class, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link191* existing : distinct_links191(facility))
    signatures.insert(link_signature191(*existing));
  while (signatures.find(link_signature191(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-control_desk node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors191(
    const Facility191& facility) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node191* node : distinct_nodes191(facility))
    node_ids.insert(node->id);
  for (const Link191* link :
       distinct_links191(facility)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node191* node : distinct_nodes191(facility)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!valid.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (valid.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node191* member_node = facility.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind191::ControlDesk) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first191(State191* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err191("NullTarget", "heal_first");
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(*state);
  if (diagnostics.empty())
    return detail::err191("NoDiagnostic", "heal_first");
  const Diagnostic191 first = diagnostics.front();
  State191 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind191::CapacityExceeded: {
      if (first.entity == "facilities") {
        candidate.capacity = std::min<std::size_t>(
            kMaxFacilitys191, candidate.facilities.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Facility191& facility = candidate.facilities[first.index];
        Link191& link =
            facility.links[first.sub_index];
        const std::int64_t was =
            link.scheduling_capacity_milli_units_day;
        detail::settle_link191(&facility, &link);
        action = "raised placeholder "
                 "scheduling_capacity_milli_units_day to " +
                 std::to_string(
                     link.scheduling_capacity_milli_units_day) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Facility191& facility = candidate.facilities[first.index];
        Node191& node = facility.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_resource_flow_milli_units_day;
        const std::int64_t was_online =
            node.online_generators_milli_units;
        detail::settle_node191(&node);
        action = "settled placeholder net_resource_flow_milli_units_day " +
                 std::to_string(node.net_resource_flow_milli_units_day) +
                 " and online_generators_milli_units " +
                 std::to_string(node.online_generators_milli_units) +
                 " within authored capacity for node " +
                 node.id + " in " + facility.id + " (was net resource flow " +
                 std::to_string(was_net_flow) + ", online " +
                 std::to_string(was_online) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_facility =
            std::min<std::size_t>(
                kMaxNodesPerFacility191,
                candidate.facilities[first.index].nodes.size());
        action = "raised authored max_nodes_per_facility to " +
                 std::to_string(
                     candidate.max_nodes_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_facility =
            std::min<std::size_t>(
                kMaxLinksPerFacility191,
                candidate.facilities[first.index]
                    .links.size());
        action = "raised authored max_links_per_facility "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_facility) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length191(candidate.facilities[first.index]);
        candidate.max_total_length_per_facility =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_facility to " +
            std::to_string(
                candidate.max_total_length_per_facility) +
            " (disclosed placeholder)";
      } else {
        Facility191& facility = candidate.facilities[first.index];
        const std::int64_t was =
            facility.daily_service_capacity_milli_units;
        detail::settle_facility191(&facility);
        action = "raised placeholder "
                 "daily_service_capacity_milli_units to " +
                 std::to_string(
                     facility.daily_service_capacity_milli_units) +
                 " for " + facility.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind191::DuplicateFacilityId: {
      action = "dropped duplicate facility row " + first.subject +
               " (disclosed placeholder)";
      candidate.facilities.erase(
          candidate.facilities.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind191::EmptyFacilityName: {
      Facility191& facility = candidate.facilities[first.index];
      facility.name = "Unnamed facility";
      action = "authored placeholder facility name for " +
               facility.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::ParameterOutOfRange: {
      Facility191& facility = candidate.facilities[first.index];
      if (first.entity == "facility") {
        for (const detail::ParamDomain191& domain :
             detail::facility_domains191(facility)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::facility_field191(&facility, domain.field);
          const std::int64_t placeholder = detail::clamp191(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", facility_kind window, resource balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_facility191(&facility);
      } else if (first.entity == "node") {
        Node191& node = facility.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain191& domain :
             detail::node_domains191(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field191(&node, domain.field);
          const std::int64_t placeholder = detail::clamp191(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node191(&node);
      } else {
        Link191& link =
            facility.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain191& domain :
             detail::link_domains191(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field191(&link, domain.field);
          const std::int64_t placeholder = detail::clamp191(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   facility.id + " (was " +
                   std::to_string(domain.value) +
                   ", scheduling_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link191(&facility, &link);
      }
      break;
    }
    case DiagnosticKind191::FacilityKindConflict: {
      Facility191& facility = candidate.facilities[first.index];
      const FacilityKindRange191 range =
          facility_kind_range191(facility.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp191(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("floor_area_milli_m2",
          &facility.floor_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("operational_power_milli_kw",
          &facility.operational_power_milli_kw, range.operational_power_lo,
          range.operational_power_hi);
      fix("availability_share_milli_permille",
          &facility.availability_share_milli_permille, range.availability_window_lo,
          range.availability_window_hi);
      fix("catchment_span_milli_km",
          &facility.catchment_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &facility.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_facility191(&facility);
      action = "authored placeholder " + fixes + " for " +
               facility.id + " facility_kind " +
               facility_kind_name191(facility.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::DuplicateNodeId: {
      Facility191& facility = candidate.facilities[first.index];
      action = "dropped duplicate node row " +
               facility.nodes[first.sub_index].id + " in " +
               facility.id + " (disclosed placeholder)";
      facility.nodes.erase(facility.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind191::DuplicateLink: {
      Facility191& facility = candidate.facilities[first.index];
      Link191& link = facility.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + facility.id +
                 " (disclosed placeholder)";
        facility.links.erase(facility.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // facility, scheduling_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < facility.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature191(
                facility.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm191; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link191 probe = link;
          if (up <= kMaxLengthMilliKm191) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature191(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature191(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link191(&facility, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 facility.id + " (was " + std::to_string(was) +
                 ", scheduling_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind191::TopologyConflict:
    case DiagnosticKind191::SchedulingLossConflict: {
      Facility191& facility = candidate.facilities[first.index];
      if (first.entity == "node") {
        Node191& node = facility.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind191 was = node.kind;
          node.kind = was == NodeKind191::ControlDesk
                          ? NodeKind191::Gatehouse
                          : NodeKind191::ControlDesk;
          detail::settle_node191(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name191(node.kind)) +
                   " for node " + node.id + " in " + facility.id +
                   " (was " + node_kind_name191(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_resource_flow_milli_units_day;
          detail::settle_node191(&node);
          action = "settled placeholder net-gatehouse/generator_bank/generator_class "
                   "for node " +
                   node.id + " in " + facility.id +
                   " (net_resource_flow_milli_units_day " +
                   std::to_string(node.net_resource_flow_milli_units_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", online_generators_milli_units " +
                   std::to_string(
                       node.online_generators_milli_units) +
                   ", generator_capacity_milli_units " +
                   std::to_string(
                       node.generator_capacity_milli_units) +
                   ", disclosed placeholder)";
        }
      } else {
        Link191& link =
            facility.links[first.sub_index];
        detail::settle_link191(&facility, &link);
        action = "authored placeholder kind/channel_class/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + facility.id + " (kind " +
                 link_kind_name191(link.kind) +
                 ", channel_class " +
                 channel_class_name191(link.channel_class) +
                 ", scheduling_loss_milli_units_day " +
                 std::to_string(link.scheduling_loss_milli_units_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind191::ResourceImbalance: {
      Facility191& facility = candidate.facilities[first.index];
      const std::int64_t was_consumption =
          facility.resource_outbound_milli_units_day;
      detail::rebalance_generator_class191(&facility);
      action = "rebalanced placeholder "
               "resource_outbound_milli_units_day to " +
               std::to_string(facility.resource_outbound_milli_units_day) +
               " for " + facility.id + " (was " +
               std::to_string(was_consumption) +
               ", resource inbound equals resource outbound plus resource losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::DanglingNode: {
      Facility191& facility = candidate.facilities[first.index];
      Link191& link = facility.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&facility](std::string* meter,
                                      const std::string& other) {
        if (facility.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node191(facility, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // control_desk (degree one once attached).
          facility.nodes.push_back(make_node191(
              *meter, *meter, NodeKind191::ControlDesk, 0, 0,
              facility.catchment_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link191(&facility, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + facility.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::IsolatedNode: {
      Facility191& facility = candidate.facilities[first.index];
      Node191& node = facility.nodes[first.sub_index];
      std::string target =
          detail::anchor_node191(facility, node.id);
      if (target.empty()) {
        for (const Node191* other : distinct_nodes191(facility))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id191(facility,
                                           "heal_meter");
        facility.nodes.push_back(make_node191(
            target, "Heal control_desk", NodeKind191::ControlDesk, 0,
            0, facility.catchment_span_milli_km, 1000000, 0));
      }
      const Link191 tie =
          detail::placeholder_connector_link191(facility, node.id,
                                           target);
      facility.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind191::Gatehouse) {
        node.kind = NodeKind191::ControlDesk;
        detail::settle_node191(&node);
        rekind = ", node rekinded gatehouse to control_desk";
      }
      Node191* target_node =
          detail::mutable_node191(&facility, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind191::ControlDesk &&
          node_degree191(facility, target) > 1) {
        target_node->kind = NodeKind191::Gatehouse;
        detail::settle_node191(target_node);
        rekind += ", target rekinded control_desk to gatehouse";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::DisconnectedComponent: {
      Facility191& facility = candidate.facilities[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors191(facility);
      const Link191 tie =
          detail::placeholder_connector_link191(facility, anchors[0],
                                           anchors[1]);
      facility.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node191* anchor =
            detail::mutable_node191(&facility, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind191::ControlDesk &&
            node_degree191(facility, anchors[a]) > 1) {
          anchor->kind = NodeKind191::Gatehouse;
          detail::settle_node191(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded control_desk to gatehouse";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               facility.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind191::CongestionRisk:
    case DiagnosticKind191::GeneratorSaturationRisk:
    case DiagnosticKind191::TemperatureConflict: {
      Facility191& facility = candidate.facilities[first.index];
      Node191& node = facility.nodes[first.sub_index];
      const std::int64_t was_service_readiness_share =
          node.service_readiness_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node191(&node, facility.kind);
      if (node.kind == NodeKind191::GeneratorBank &&
          node.generator_class != GeneratorClass191::Empty) {
        if (facility.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = facility.temperature_milli_c;
        if (facility.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = facility.temperature_milli_c;
      }
      action =
          std::string("settled placeholder generator_class "
                      "definition for node ") +
          node.id + " in " + facility.id +
          " (service_readiness_share_milli_permille " +
          std::to_string(
              node.service_readiness_share_milli_permille) +
          " was " + std::to_string(was_service_readiness_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state191(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count191(candidate) >= diagnostics.size())
    return detail::err191(
        "HealNotReducing",
        std::string(diagnostic_kind_name191(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name191(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_generation_simulation191() {
  return detail::err191(
      "RuntimeGenerationSimulationRefused",
      "authored_only=true:runtime_generation_simulation=NOT_DONE");
}
inline std::string claim_fuel_simulation191() {
  return detail::err191(
      "FuelSimulationRefused",
      "authored_only=true:fuel_simulation=NOT_DONE");
}
inline std::string claim_persistence191() {
  return detail::err191("PersistenceRefused",
                        "serialize191=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window191() {
  return detail::err191("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe191(const State191& state) {
  const Summary191 summary = summary191(state);
  return "Powerplant191 facilities=" +
         std::to_string(summary.facility_count) + " distinct=" +
         std::to_string(summary.distinct_facility_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_generation_demand_milli_units=" +
         std::to_string(
             summary.total_daily_generation_demand_milli_units) +
         " mean_daily_generation_demand_milli_units=" +
         std::to_string(
             summary.mean_daily_generation_demand_milli_units) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " generator_banks=" +
         std::to_string(summary.generator_bank_count) +
         " mean_generator_stage_milli=" +
         std::to_string(summary.mean_generator_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_generation_simulation=NOT_DONE "
         "fuel_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe191 {
  bool drawn = false;
  std::string title;
  std::vector<FacilityRow191> facility_rows;
  std::vector<LinkRow191> link_rows;
  std::vector<NodeRow191> node_rows;
  std::vector<Diagnostic191> diagnostics;
  Summary191 summary;
  std::size_t facility_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_generation_demand_milli_units = 0;
  std::int64_t mean_daily_generation_demand_milli_units = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t grid_bank_count = 0;
  std::int64_t mean_generator_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult191 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t facility_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit191(State191* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text191(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_facility_id191(
    const State191& state, const std::string& base) {
  if (state.find_facility(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_facility(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note191(
    const FacilityEvaluation191& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateFacilityId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult191 render_section191(
    State191* state, Probe191* probe = nullptr) {
  SectionResult191 result;
  Probe191 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe191();
  if (state == nullptr) {
    result.error = detail::err191("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Powerplant / energy station facilities (191)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Powerplant / energy station facilities (191)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175/airport176/basestation177/waterworks178/firerescue179/hospital180/school181/police182/tourism183/retail185/food186/hotel187/office188/residential189/factory190; authored_only, "
      "runtime generation simulation NOT_DONE, "
      "fuel simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##191"))
    detail::apply_edit191(
        state, load_demo191(state),
        "loaded authored demo (11 facility rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or energized)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##191"))
    detail::apply_edit191(state, clear191(state),
                          "cleared to no facility "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##191")) {
    std::string healed;
    const std::string error = heal_first191(state, &healed);
    detail::apply_edit191(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Hydro Plant Facility##191")) {
    const std::string id =
        detail::unique_facility_id191(*state, "hydro_plant");
    Facility191 facility = make_facility191(
        id, id, FacilityKind191::HydroPlant, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    facility.nodes.push_back(make_node191(
        "fuel_dock_node", "FuelDock", NodeKind191::FuelDock,
        -12000000, 0, 10000, 5000000, 4000000));
    facility.nodes.push_back(make_node191(
        "generation_line_node", "GenerationLine", NodeKind191::GenerationLine,
        0, 0, 10000, 6000000, 0));
    facility.nodes.push_back(make_node191(
        "grid_bank", "GridBank", NodeKind191::GridBank, 10000000, 0,
        10000, 3000000, -2500000));
    facility.nodes.push_back(make_node191(
        "generator_bank_node", "GeneratorBank", NodeKind191::GeneratorBank, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    facility.links.push_back(make_link191(
        "inbound_fuel", "Inbound fuel route", LinkKind191::FuelRoute,
        ChannelClass191::FuelTanker, "fuel_dock_node", "generation_line_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link191(
        "grid_bank_feed", "GridBank feed", LinkKind191::CrewRoute,
        ChannelClass191::FuelTanker, "generation_line_node", "grid_bank", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    facility.links.push_back(make_link191(
        "generator_bank_tie", "GeneratorBank connector", LinkKind191::Connector,
        ChannelClass191::PlantVan, "generation_line_node", "generator_bank_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit191(
        state, add_facility191(state, facility),
        "added hydro_plant facility " + id +
            " (fuel_dock/generation_line/grid_bank/generator_bank nodes, "
            "fuel_route/crew_route/connector links)");
  }

  const std::vector<FacilityRow191> facility_rows =
      facility_rows191(*state);
  const std::vector<LinkRow191> link_rows =
      link_rows191(*state);
  const std::vector<NodeRow191> node_rows =
      node_rows191(*state);
  const std::vector<Diagnostic191> diagnostics =
      diagnostics191(*state);
  const Summary191 summary = summary191(*state);
  probe->facility_rows = facility_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->facility_count = summary.facility_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_generation_demand_milli_units =
      summary.total_daily_generation_demand_milli_units;
  probe->mean_daily_generation_demand_milli_units =
      summary.mean_daily_generation_demand_milli_units;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->grid_bank_count = summary.grid_bank_count;
  probe->mean_generator_stage_milli =
      summary.mean_generator_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu facility definitions (%zu distinct, known "
      "total daily generation demand %lld milli units, mean "
      "daily generation demand %lld, total floor area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu generator-bank nodes, mean readiness stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu facility, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.facility_count, summary.distinct_facility_count,
      static_cast<long long>(
          summary.total_daily_generation_demand_milli_units),
      static_cast<long long>(
          summary.mean_daily_generation_demand_milli_units),
      static_cast<long long>(summary.total_floor_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_facility_count, summary.node_count,
      summary.generator_bank_count,
      static_cast<long long>(
          summary.mean_generator_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.facility_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored facility row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->facilities.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->facilities.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##powerplant191_connectivity", ImVec2(0.0f, canvas_h),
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
                    "facility (kind, floor area, "
                    "operational power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 facility_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 191, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 191, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility191& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation191 evaluation =
            evaluate_facility191(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, operational_power %lld)",
            facility.id.c_str(),
            facility_kind_name191(facility.kind),
            static_cast<long long>(
                facility.floor_area_milli_m2),
            static_cast<long long>(
                facility.operational_power_milli_kw));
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
              static_cast<int>(facility.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              facility_kind_colors[color_index]);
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
              detail::withheld_note191(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.link_count) +
              " links, " +
              std::to_string(evaluation.component_count) +
              " component, " +
              std::to_string(evaluation.generator_bank_count) +
              " generator-bank nodes, mean readiness stage " +
              std::to_string(
                  evaluation.mean_generator_stage_milli);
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
        "facilities are grey and named, no channel_class runs.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // facilities are grey and named.
  if (!state->facilities.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->facilities.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##powerplant191_links", ImVec2(0.0f, canvas_h), true,
            ImGuiWindowFlags_NoScrollbar |
                ImGuiWindowFlags_NoScrollWithMouse)) {
      const ImVec2 origin = ImGui::GetCursorScreenPos();
      ImDrawList* draw = ImGui::GetWindowDrawList();
      const float node_x = origin.x + label_w;
      const float node_w = std::max(
          80.0f,
          ImGui::GetContentRegionAvail().x - label_w - 500.0f);
      draw->AddText(ImVec2(origin.x + 4.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "facility (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 191, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->facilities.size(); ++i) {
        const Facility191& facility = state->facilities[i];
        const bool duplicate = !seen.insert(facility.id).second;
        const FacilityEvaluation191 evaluation =
            evaluate_facility191(*state, facility.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            facility.id.c_str(), evaluation.node_count,
            evaluation.link_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 node_min(node_x, y + 4.0f);
        const ImVec2 node_max(node_x + node_w, y + strip_h - 6.0f);
        draw->AddRectFilled(node_min, node_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = node_x;
          for (const Link191* link :
               distinct_links191(facility)) {
            const float block_w =
                node_w *
                static_cast<float>(link->length_milli_km) /
                static_cast<float>(
                    evaluation.total_length_milli_km);
            const int color_index =
                static_cast<int>(link->kind);
            draw->AddRectFilled(
                ImVec2(cursor, node_min.y),
                ImVec2(cursor + block_w, node_max.y),
                kind_colors[color_index]);
            draw->AddRect(ImVec2(cursor, node_min.y),
                          ImVec2(cursor + block_w, node_max.y),
                          IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
            if (block_w > 44.0f)
              draw->AddText(ImVec2(cursor + 3.0f, y + 7.0f),
                            IM_COL32(20, 22, 28, 255),
                            link->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(node_min, node_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note191(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.link_count) +
                      " links, total length " +
                      std::to_string(
                          evaluation.total_length_milli_km) +
                      " milli km";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(node_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.link_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Link strips: authored links only "
        "(fuel_route orange, crew_route yellow, "
        "connector blue, visitor_route grey, "
        "grid_route purple, access_route red); "
        "withheld facilities are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic191& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!facility_rows.empty() &&
      ImGui::BeginTable("##powerplant191_facilities_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            191.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / operational power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily resource demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            191.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FacilityRow191& row : facility_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.floor_area_milli_m2),
                  static_cast<long long>(
                      row.operational_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli units",
          static_cast<long long>(
              row.daily_generation_demand_milli_units));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text191(row.status);
      ++result.facility_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##powerplant191_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Facility",
                            ImGuiTableColumnFlags_WidthFixed,
                            191.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / channel_class",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Service / resource flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow191& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.facility_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.channel_class.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli units/day",
          static_cast<long long>(row.service_radius_milli_km),
          static_cast<long long>(row.scheduling_flow_milli_units_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text191(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Generator-bank table: authored generator-class definitions
  // (generator_class, generator stage, service readiness share, congestion /
  // fuel need, temperature window) per generator_class
  // node; empty nodes are in the node rows.
  {
    std::size_t generator_class_rows = 0;
    for (const NodeRow191& row : node_rows)
      if (row.kind == "generator_bank") ++generator_class_rows;
    if (generator_class_rows > 0 &&
        ImGui::BeginTable("##powerplant191_generator_banks_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Facility",
                              ImGuiTableColumnFlags_WidthFixed,
                              191.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("GeneratorClass",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / service readiness share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / fuel need",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Temp window",
                              ImGuiTableColumnFlags_WidthFixed,
                              200.0f);
      ImGui::TableSetupColumn("Kind",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Status",
                              ImGuiTableColumnFlags_WidthStretch);
      ImGui::TableHeadersRow();
      for (const NodeRow191& row : node_rows) {
        if (row.kind != "generator_bank") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.facility_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.generator_class.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.generator_stage_milli),
            static_cast<long long>(
                row.service_readiness_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli units/day, %lld milli h/day",
            static_cast<long long>(
                row.scheduling_need_milli_units_day),
            static_cast<long long>(
                row.fuel_need_milli_units_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text191(row.status);
        ++result.node_rows_shown;
        ++result.rows_shown;
      }
      ImGui::EndTable();
    }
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
  probe->footer = describe191(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::powerplant191
