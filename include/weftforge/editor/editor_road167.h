#pragma once

// Shuttleforge editor, 167th cut B group
// (2026-12-27): editor road / path network
// definition upgrade (road-network definitions,
// node table, segment table and connectivity
// diagnostics data layer), mounted as a section
// of the existing Vehicle panel (panels79
// draw_vehicle over vehicle64, below the
// vehicle64 rows / selected-vehicle sliders /
// wheel plot and the vehicle163 definition
// section), not a new panel: the Vehicle panel
// already authors the vehicles that travel these
// networks, so the network definitions live
// beside them. Registry stays 68, the editor
// i18n table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over vehicle64 / vehicle163
// (which author vehicles, never the roads they
// travel; no node graph, no segment table and no
// connectivity figure exists in the editor):
//   - road-network definitions: id / name /
//     category (highway, arterial, collector,
//     local, trail, railway, busway or
//     pedestrian) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- base elevation in milli m
//     [-500000, 9000000], service area in milli
//     km^2 [1, 400000000000], design speed in
//     milli km/h [0, 400000], daily demand and
//     authored daily capacity in milli vehicles
//     per day [0, 2000000000000], entry / exit /
//     internal-sink flow in milli vehicles per
//     day [0, 1000000000], paved share in milli
//     permille [0, 1000000] and temperature in
//     milli deg C [-10000, 60000]. A parameter
//     outside its legal domain is a
//     ParameterOutOfRange diagnostic, never
//     clamped silently; an edit that would author
//     one is refused by name. The category must
//     also agree with the numbers that define it
//     (each category states a legal service-area
//     / design-speed / paved-share /
//     base-elevation / temperature window, see
//     category_range167), else CategoryConflict.
//     Authored flow must conserve exactly: entry
//     equals exit plus internal sink, else
//     FlowImbalance; authored daily demand over
//     the authored daily capacity is
//     CapacityExceeded;
//   - a node table per network: node id, name,
//     kind (junction / endpoint / bridge /
//     tunnel / interchange / station / portal /
//     depot), authored coordinates x / y in
//     milli m [-20000000000, 20000000000],
//     elevation in milli m [-500000, 9000000],
//     capacity in milli vehicles per hour
//     [0, 1000000000] and signal cycle in milli s
//     [0, 300000]. Duplicate node ids are named;
//     a node no segment touches is IsolatedNode;
//     an endpoint with degree above one or a
//     junction with degree below two is
//     TopologyConflict;
//   - a segment table per network: segment id,
//     name, kind (mainline / ramp / connector /
//     bridge / tunnel / spur), surface (asphalt /
//     concrete / gravel / dirt / rail /
//     boardwalk), from / to node references and
//     milli parameters with stated legal domains
//     -- length in milli km [1, 10000000], lane
//     count in milli lanes [1000, 20000], width
//     in milli m [1000, 200000], speed limit in
//     milli km/h [0, 400000], grade in milli
//     permille [-200000, 200000], demand and
//     capacity in milli vehicles per hour
//     [0, 1000000000] and authored travel time in
//     milli s [0, 100000000]. A from / to naming
//     no node in the network is DanglingEndpoint;
//     duplicate segment ids and duplicate segment
//     signatures (same unordered endpoints, kind,
//     surface and parameters) are named; kind /
//     surface / category contradictions (a ramp
//     outside a highway / arterial / busway
//     network, a rail surface outside a railway
//     network or a non-rail surface inside one, a
//     trail segment faster than 30000 or a
//     pedestrian segment faster than 10000 milli
//     km/h, a railway grade steeper than 40000
//     milli permille, a fractional lane count, a
//     self-loop, a bridge segment touching no
//     bridge node, a tunnel segment touching no
//     tunnel or portal node) are TopologyConflict;
//     authored travel time that disagrees with
//     length over speed limit beyond ten percent
//     plus 1000 milli s is TravelTimeConflict; a
//     segment demand over its authored capacity
//     is CapacityExceeded; a network whose
//     touched nodes split into more than one
//     connected component is
//     DisconnectedComponent (one diagnostic per
//     network);
//   - pure-function network summary: node and
//     segment totals, component count, total
//     segment length, mean speed limit, total
//     segment demand and capacity, flow-balance
//     residual, demand ratio in permille (daily
//     demand over authored daily capacity),
//     distinct node-kind / segment-kind / surface
//     counts and a connectivity index in permille
//     (segment richness plus node-kind,
//     segment-kind and surface breadth, capped,
//     divided by the component count), plus a
//     health figure (connectivity minus half the
//     demand ratio, capped), withheld by name
//     under a diagnostic that makes the figure
//     untrustworthy, never guessed. An empty name
//     does not withhold a figure. This is
//     authored-data arithmetic, not pathfinding
//     and not a traffic simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162 /
//     vehicle163 / building164 / ecology165 /
//     water166 paradigm), 13 kinds: duplicate
//     network id, empty network name, parameter
//     out of range, category conflict, duplicate
//     node id, duplicate segment, topology
//     conflict, travel-time conflict, flow
//     imbalance, dangling endpoint, isolated
//     node, disconnected component and authored
//     capacity exceeded (network rows, nodes per
//     network, segments per network, total length
//     per network, segment demand, daily demand).
//     Each is named and can be healed one at a
//     time, strictly reducing the count, until
//     summary ok; placeholder heals are disclosed
//     in the healed line;
//   - every edit transactional: the candidate is
//     validated whole and refused by name if it
//     would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize167). Pre-existing
//     diagnostics never block unrelated edits or
//     heals; category and every network parameter
//     are authored atomically, a node's kind and
//     parameters are authored atomically and a
//     segment's kind, surface, endpoints and
//     parameters are authored atomically, so no
//     intermediate diagnostic is created. Renaming
//     a node rewrites segment endpoint references
//     to it in the same candidate;
//   - strict serialization round-trip exact
//     (diagnostic states round-trip as
//     diagnostics); malformed header / settings /
//     count / shape / enum / number / range /
//     escape / missing-end / trailing text is
//     refused by name.
//
// Honest limits: runtime pathfinding NOT_DONE
// (nothing here routes a vehicle, runs A* or
// touches a navmesh), traffic simulation
// NOT_DONE (no vehicle moves, no queue forms, no
// signal cycles; definitions are authored data
// and pure functions only, and vehicle64
// simulated stays false), persistence NOT_DONE
// (serialize167 is canonical in-memory text, not
// a saved format), real window / real click /
// GPU NOT_VERIFIED. A3 unauthorized, no AiPolicy
// widened, no claim of surpassing UE.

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

namespace wf::editor::road167 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInVehiclePanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimePathfindingDone = false;
inline constexpr bool kTrafficSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredRoadOnly = true;
inline constexpr std::size_t kAppPanelCount167 = 68;
inline constexpr std::size_t kI18nEntryCount167 = 114;
inline constexpr std::size_t kCjkMergeCount167 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxNetworks167 = 256;
inline constexpr std::size_t kMaxNodesPerNetwork167 = 1024;
inline constexpr std::size_t kMaxSegmentsPerNetwork167 = 2048;
inline constexpr std::size_t kMaxIdLength167 = 64;
inline constexpr std::size_t kMaxNodeIdLength167 = 48;
inline constexpr std::size_t kMaxNameLength167 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinBaseElevationMilliM167 =
    -500000;
inline constexpr std::int64_t kMaxBaseElevationMilliM167 =
    9000000;
inline constexpr std::int64_t kMaxServiceAreaMilliKm2_167 =
    400000000000LL;
inline constexpr std::int64_t kMaxDesignSpeedMilliKmh167 =
    400000;
inline constexpr std::int64_t kMaxDailyMilliVehicles167 =
    2000000000000LL;
inline constexpr std::int64_t kMaxFlowMilliVehDay167 =
    1000000000;
inline constexpr std::int64_t kMaxPavedShareMilliPermille167 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC167 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC167 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM167 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeCapacityMilliVehHour167 =
    1000000000;
inline constexpr std::int64_t kMaxSignalCycleMilliS167 = 300000;
inline constexpr std::int64_t kMaxLengthMilliKm167 = 10000000;
inline constexpr std::int64_t kMinLaneCountMilli167 = 1000;
inline constexpr std::int64_t kMaxLaneCountMilli167 = 20000;
inline constexpr std::int64_t kMinWidthMilliM167 = 1000;
inline constexpr std::int64_t kMaxWidthMilliM167 = 200000;
inline constexpr std::int64_t kMaxSpeedLimitMilliKmh167 = 400000;
inline constexpr std::int64_t kMaxGradeMilliPermille167 = 200000;
inline constexpr std::int64_t kMaxSegmentMilliVehHour167 =
    1000000000;
inline constexpr std::int64_t kMaxTravelTimeMilliS167 = 100000000;
inline constexpr std::int64_t kMaxTrailSpeedMilliKmh167 = 30000;
inline constexpr std::int64_t kMaxPedestrianSpeedMilliKmh167 =
    10000;
inline constexpr std::int64_t kMaxRailwayGradeMilliPermille167 =
    40000;

enum class Category167 {
  Highway,
  Arterial,
  Collector,
  Local,
  Trail,
  Railway,
  Busway,
  Pedestrian,
};

inline const char* category_name167(Category167 category) {
  switch (category) {
    case Category167::Highway: return "highway";
    case Category167::Arterial: return "arterial";
    case Category167::Collector: return "collector";
    case Category167::Local: return "local";
    case Category167::Trail: return "trail";
    case Category167::Railway: return "railway";
    case Category167::Busway: return "busway";
    case Category167::Pedestrian: return "pedestrian";
  }
  return "highway";
}

// Window that defines a category. A network
// authored outside its window is a
// CategoryConflict; heal clamps every broken
// field back into the window (disclosed).
struct CategoryRange167 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t speed_lo;
  std::int64_t speed_hi;
  std::int64_t paved_lo;
  std::int64_t paved_hi;
  std::int64_t elevation_lo;
  std::int64_t elevation_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline CategoryRange167 category_range167(
    Category167 category) {
  switch (category) {
    case Category167::Highway:
      return {100000, 500000000, 80000, 130000, 900000, 1000000,
              -500000, 4000000, -10000, 50000};
    case Category167::Arterial:
      return {10000, 100000000, 40000, 80000, 800000, 1000000,
              -500000, 4000000, -10000, 50000};
    case Category167::Collector:
      return {1000, 10000000, 30000, 60000, 600000, 1000000,
              -500000, 5000000, -10000, 50000};
    case Category167::Local:
      return {100, 1000000, 10000, 50000, 0, 1000000, -500000,
              5000000, -10000, 50000};
    case Category167::Trail:
      return {1, 1000000, 0, 30000, 0, 500000, -500000, 6000000,
              -10000, 50000};
    case Category167::Railway:
      return {10000, 500000000, 40000, 350000, 0, 200000,
              -500000, 4000000, -10000, 50000};
    case Category167::Busway:
      return {1000, 10000000, 30000, 80000, 900000, 1000000,
              -500000, 4000000, -10000, 50000};
    case Category167::Pedestrian:
      return {1, 100000, 0, 10000, 0, 1000000, -500000, 6000000,
              -10000, 50000};
  }
  return {100000, 500000000, 80000, 130000, 900000, 1000000,
          -500000, 4000000, -10000, 50000};
}

enum class NodeKind167 {
  Junction,
  Endpoint,
  Bridge,
  Tunnel,
  Interchange,
  Station,
  Portal,
  Depot,
};

inline const char* node_kind_name167(NodeKind167 kind) {
  switch (kind) {
    case NodeKind167::Junction: return "junction";
    case NodeKind167::Endpoint: return "endpoint";
    case NodeKind167::Bridge: return "bridge";
    case NodeKind167::Tunnel: return "tunnel";
    case NodeKind167::Interchange: return "interchange";
    case NodeKind167::Station: return "station";
    case NodeKind167::Portal: return "portal";
    case NodeKind167::Depot: return "depot";
  }
  return "junction";
}

enum class SegmentKind167 {
  Mainline,
  Ramp,
  Connector,
  Bridge,
  Tunnel,
  Spur,
};

inline const char* segment_kind_name167(SegmentKind167 kind) {
  switch (kind) {
    case SegmentKind167::Mainline: return "mainline";
    case SegmentKind167::Ramp: return "ramp";
    case SegmentKind167::Connector: return "connector";
    case SegmentKind167::Bridge: return "bridge";
    case SegmentKind167::Tunnel: return "tunnel";
    case SegmentKind167::Spur: return "spur";
  }
  return "mainline";
}

enum class Surface167 {
  Asphalt,
  Concrete,
  Gravel,
  Dirt,
  Rail,
  Boardwalk,
};

inline const char* surface_name167(Surface167 surface) {
  switch (surface) {
    case Surface167::Asphalt: return "asphalt";
    case Surface167::Concrete: return "concrete";
    case Surface167::Gravel: return "gravel";
    case Surface167::Dirt: return "dirt";
    case Surface167::Rail: return "rail";
    case Surface167::Boardwalk: return "boardwalk";
  }
  return "asphalt";
}

enum class DiagnosticKind167 {
  DuplicateNetworkId,
  EmptyNetworkName,
  ParameterOutOfRange,
  CategoryConflict,
  DuplicateNodeId,
  DuplicateSegment,
  TopologyConflict,
  TravelTimeConflict,
  FlowImbalance,
  DanglingEndpoint,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
};

inline const char* diagnostic_kind_name167(
    DiagnosticKind167 kind) {
  switch (kind) {
    case DiagnosticKind167::DuplicateNetworkId:
      return "DuplicateNetworkId";
    case DiagnosticKind167::EmptyNetworkName:
      return "EmptyNetworkName";
    case DiagnosticKind167::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind167::CategoryConflict:
      return "CategoryConflict";
    case DiagnosticKind167::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind167::DuplicateSegment:
      return "DuplicateSegment";
    case DiagnosticKind167::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind167::TravelTimeConflict:
      return "TravelTimeConflict";
    case DiagnosticKind167::FlowImbalance:
      return "FlowImbalance";
    case DiagnosticKind167::DanglingEndpoint:
      return "DanglingEndpoint";
    case DiagnosticKind167::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind167::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind167::CapacityExceeded:
      return "CapacityExceeded";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err167(const char* name,
                          const std::string& detail) {
  return std::string("Road167") + name + ":" + detail;
}
inline bool valid_id167(const std::string& id,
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
inline bool blank167(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free167(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp167(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node167 {
  std::string id;
  std::string name;
  NodeKind167 kind = NodeKind167::Junction;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t elevation_milli_m = 100000;
  std::int64_t capacity_milli_veh_hour = 2000000;
  std::int64_t signal_cycle_milli_s = 60000;
  bool operator==(const Node167& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           elevation_milli_m == o.elevation_milli_m &&
           capacity_milli_veh_hour ==
               o.capacity_milli_veh_hour &&
           signal_cycle_milli_s == o.signal_cycle_milli_s;
  }
};

struct Segment167 {
  std::string id;
  std::string name;
  SegmentKind167 kind = SegmentKind167::Mainline;
  Surface167 surface = Surface167::Asphalt;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t lane_count_milli = 2000;
  std::int64_t width_milli_m = 7000;
  std::int64_t speed_limit_milli_kmh = 60000;
  std::int64_t grade_milli_permille = 0;
  std::int64_t demand_milli_veh_hour = 1000000;
  std::int64_t capacity_milli_veh_hour = 2000000;
  std::int64_t travel_time_milli_s = 600000;
  bool operator==(const Segment167& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           surface == o.surface && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           lane_count_milli == o.lane_count_milli &&
           width_milli_m == o.width_milli_m &&
           speed_limit_milli_kmh == o.speed_limit_milli_kmh &&
           grade_milli_permille == o.grade_milli_permille &&
           demand_milli_veh_hour == o.demand_milli_veh_hour &&
           capacity_milli_veh_hour ==
               o.capacity_milli_veh_hour &&
           travel_time_milli_s == o.travel_time_milli_s;
  }
};

struct Network167 {
  std::string id;
  std::string name;
  Category167 category = Category167::Arterial;
  std::int64_t base_elevation_milli_m = 200000;
  std::int64_t service_area_milli_km2 = 5000000;
  std::int64_t design_speed_milli_kmh = 60000;
  std::int64_t daily_demand_milli_vehicles = 60000000;
  // Authored daily capacity, milli vehicles per
  // day; daily demand over it is CapacityExceeded.
  std::int64_t daily_capacity_milli_vehicles = 120000000;
  std::int64_t entry_flow_milli_veh_day = 70000000;
  std::int64_t exit_flow_milli_veh_day = 60000000;
  std::int64_t internal_sink_milli_veh_day = 10000000;
  std::int64_t paved_share_milli_permille = 900000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node167> nodes;
  std::vector<Segment167> segments;
  const Node167* find_node(const std::string& node_id) const {
    for (const Node167& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Segment167* find_segment(
      const std::string& segment_id) const {
    for (const Segment167& entry : segments)
      if (entry.id == segment_id) return &entry;
    return nullptr;
  }
  bool operator==(const Network167& o) const {
    return id == o.id && name == o.name &&
           category == o.category &&
           base_elevation_milli_m == o.base_elevation_milli_m &&
           service_area_milli_km2 == o.service_area_milli_km2 &&
           design_speed_milli_kmh == o.design_speed_milli_kmh &&
           daily_demand_milli_vehicles ==
               o.daily_demand_milli_vehicles &&
           daily_capacity_milli_vehicles ==
               o.daily_capacity_milli_vehicles &&
           entry_flow_milli_veh_day ==
               o.entry_flow_milli_veh_day &&
           exit_flow_milli_veh_day ==
               o.exit_flow_milli_veh_day &&
           internal_sink_milli_veh_day ==
               o.internal_sink_milli_veh_day &&
           paved_share_milli_permille ==
               o.paved_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && segments == o.segments;
  }
};

struct State167 {
  std::size_t capacity = 64;  // authored network rows
  // Authored node / segment bounds per network.
  std::size_t max_nodes_per_network = 128;
  std::size_t max_segments_per_network = 256;
  // Authored total-length bound per network, milli
  // km summed over distinct segments.
  std::int64_t max_total_length_per_network = 100000000;
  std::vector<Network167> networks;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateNetworkId diagnostic, never used.
  const Network167* find_network(const std::string& id) const {
    for (const Network167& network : networks)
      if (network.id == id) return &network;
    return nullptr;
  }
  bool operator==(const State167& o) const {
    return capacity == o.capacity &&
           max_nodes_per_network == o.max_nodes_per_network &&
           max_segments_per_network ==
               o.max_segments_per_network &&
           max_total_length_per_network ==
               o.max_total_length_per_network &&
           networks == o.networks &&
           authored_only == o.authored_only;
  }
};

inline State167 make_default_state167() { return State167(); }

inline Node167 make_node167(
    const std::string& id, const std::string& name,
    NodeKind167 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t elevation_milli_m,
    std::int64_t capacity_milli_veh_hour,
    std::int64_t signal_cycle_milli_s) {
  Node167 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.elevation_milli_m = elevation_milli_m;
  node.capacity_milli_veh_hour = capacity_milli_veh_hour;
  node.signal_cycle_milli_s = signal_cycle_milli_s;
  return node;
}

inline Segment167 make_segment167(
    const std::string& id, const std::string& name,
    SegmentKind167 kind, Surface167 surface,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t lane_count_milli, std::int64_t width_milli_m,
    std::int64_t speed_limit_milli_kmh,
    std::int64_t grade_milli_permille,
    std::int64_t demand_milli_veh_hour,
    std::int64_t capacity_milli_veh_hour,
    std::int64_t travel_time_milli_s) {
  Segment167 segment;
  segment.id = id;
  segment.name = name;
  segment.kind = kind;
  segment.surface = surface;
  segment.from_node = from_node;
  segment.to_node = to_node;
  segment.length_milli_km = length_milli_km;
  segment.lane_count_milli = lane_count_milli;
  segment.width_milli_m = width_milli_m;
  segment.speed_limit_milli_kmh = speed_limit_milli_kmh;
  segment.grade_milli_permille = grade_milli_permille;
  segment.demand_milli_veh_hour = demand_milli_veh_hour;
  segment.capacity_milli_veh_hour = capacity_milli_veh_hour;
  segment.travel_time_milli_s = travel_time_milli_s;
  return segment;
}

inline Network167 make_network167(
    const std::string& id, const std::string& name,
    Category167 category, std::int64_t base_elevation_milli_m,
    std::int64_t service_area_milli_km2,
    std::int64_t design_speed_milli_kmh,
    std::int64_t daily_demand_milli_vehicles,
    std::int64_t daily_capacity_milli_vehicles,
    std::int64_t entry_flow_milli_veh_day,
    std::int64_t exit_flow_milli_veh_day,
    std::int64_t internal_sink_milli_veh_day,
    std::int64_t paved_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Network167 network;
  network.id = id;
  network.name = name;
  network.category = category;
  network.base_elevation_milli_m = base_elevation_milli_m;
  network.service_area_milli_km2 = service_area_milli_km2;
  network.design_speed_milli_kmh = design_speed_milli_kmh;
  network.daily_demand_milli_vehicles =
      daily_demand_milli_vehicles;
  network.daily_capacity_milli_vehicles =
      daily_capacity_milli_vehicles;
  network.entry_flow_milli_veh_day = entry_flow_milli_veh_day;
  network.exit_flow_milli_veh_day = exit_flow_milli_veh_day;
  network.internal_sink_milli_veh_day =
      internal_sink_milli_veh_day;
  network.paved_share_milli_permille =
      paved_share_milli_permille;
  network.temperature_milli_c = temperature_milli_c;
  return network;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / segments are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node167*> distinct_nodes167(
    const Network167& network) {
  std::vector<const Node167*> out;
  std::set<std::string> seen;
  for (const Node167& node : network.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Segment167*> distinct_segments167(
    const Network167& network) {
  std::vector<const Segment167*> out;
  std::set<std::string> seen;
  for (const Segment167& segment : network.segments)
    if (seen.insert(segment.id).second) out.push_back(&segment);
  return out;
}

// Degree of a node over distinct segments whose
// endpoints both exist (a dangling segment touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree167(const Network167& network,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node167* node : distinct_nodes167(network))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Segment167* segment :
       distinct_segments167(network)) {
    if (node_ids.find(segment->from_node) == node_ids.end() ||
        node_ids.find(segment->to_node) == node_ids.end())
      continue;
    if (segment->from_node == node_id) ++degree;
    if (segment->to_node == node_id) ++degree;
  }
  return degree;
}

// Connected components over touched nodes (degree
// above zero); isolated nodes are their own
// diagnostic and never inflate this count. Zero
// when no segment touches a node.
inline std::size_t component_count167(
    const Network167& network) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node167* node : distinct_nodes167(network))
    node_ids.insert(node->id);
  for (const Segment167* segment :
       distinct_segments167(network)) {
    if (node_ids.find(segment->from_node) == node_ids.end() ||
        node_ids.find(segment->to_node) == node_ids.end())
      continue;
    adjacency[segment->from_node].push_back(segment->to_node);
    adjacency[segment->to_node].push_back(segment->from_node);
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

inline std::size_t node_kind_count167(const Network167& network,
                                      NodeKind167 kind) {
  std::size_t count = 0;
  for (const Node167* node : distinct_nodes167(network))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t segment_kind_count167(
    const Network167& network, SegmentKind167 kind) {
  std::size_t count = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    if (segment->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count167(
    const Network167& network) {
  std::set<int> seen;
  for (const Node167* node : distinct_nodes167(network))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_segment_kind_count167(
    const Network167& network) {
  std::set<int> seen;
  for (const Segment167* segment :
       distinct_segments167(network))
    seen.insert(static_cast<int>(segment->kind));
  return seen.size();
}

inline std::size_t distinct_surface_count167(
    const Network167& network) {
  std::set<int> seen;
  for (const Segment167* segment :
       distinct_segments167(network))
    seen.insert(static_cast<int>(segment->surface));
  return seen.size();
}

inline std::int64_t total_length167(
    const Network167& network) {
  std::int64_t total = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    total += segment->length_milli_km;
  return total;
}

inline std::int64_t total_segment_demand167(
    const Network167& network) {
  std::int64_t total = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    total += segment->demand_milli_veh_hour;
  return total;
}

inline std::int64_t total_segment_capacity167(
    const Network167& network) {
  std::int64_t total = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    total += segment->capacity_milli_veh_hour;
  return total;
}

// Mean segment speed limit, milli km/h; zero with
// no segments.
inline std::int64_t mean_speed_limit167(
    const Network167& network) {
  const std::size_t count = distinct_segments167(network).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    total += segment->speed_limit_milli_kmh;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_lane_count167(
    const Network167& network) {
  const std::size_t count = distinct_segments167(network).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Segment167* segment :
       distinct_segments167(network))
    total += segment->lane_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Entry minus exit minus internal sink, milli
// vehicles per day; zero is exact authored
// conservation.
inline std::int64_t flow_residual167(
    const Network167& network) {
  return network.entry_flow_milli_veh_day -
         network.exit_flow_milli_veh_day -
         network.internal_sink_milli_veh_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille167(
    const Network167& network) {
  if (network.daily_capacity_milli_vehicles <= 0) return 0;
  return network.daily_demand_milli_vehicles * 1000 /
         network.daily_capacity_milli_vehicles;
}

// Travel time at the authored speed limit, milli
// s: length_milli_km * 3600000 /
// speed_limit_milli_kmh. Only meaningful inside
// the legal domains with a positive speed limit;
// outside them the authored travel time is
// returned so no travel-time diagnostic is
// stacked on a ParameterOutOfRange.
inline std::int64_t expected_travel_time167(
    const Segment167& segment) {
  if (segment.length_milli_km < 1 ||
      segment.length_milli_km > kMaxLengthMilliKm167 ||
      segment.speed_limit_milli_kmh <= 0 ||
      segment.speed_limit_milli_kmh >
          kMaxSpeedLimitMilliKmh167)
    return segment.travel_time_milli_s;
  return segment.length_milli_km * 3600000 /
         segment.speed_limit_milli_kmh;
}

// Connectivity index in permille: segment
// richness (20 per distinct segment) plus
// node-kind breadth (60 per distinct node kind)
// plus segment-kind breadth (60 per distinct
// segment kind) plus surface breadth (40 per
// distinct surface), capped at 1000, divided by
// the connected-component count (a split network
// is less connected). Authored arithmetic only,
// not a measured network index.
inline std::int64_t connectivity_permille167(
    const Network167& network) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_segments167(network).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count167(network)) *
          60 +
      static_cast<std::int64_t>(
          distinct_segment_kind_count167(network)) *
          60 +
      static_cast<std::int64_t>(
          distinct_surface_count167(network)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count167(network);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille167(
    const Network167& network) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille167(network) / 2);
  const std::int64_t score =
      connectivity_permille167(network) - penalty;
  return score < 0 ? 0 : score;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state167(const State167& state) {
  if (!state.authored_only)
    return detail::err167("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxNetworks167)
    return detail::err167(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_network < 1 ||
      state.max_nodes_per_network > kMaxNodesPerNetwork167)
    return detail::err167(
        "MaxNodesInvalid",
        "max_nodes_per_network=" +
            std::to_string(state.max_nodes_per_network));
  if (state.max_segments_per_network < 1 ||
      state.max_segments_per_network >
          kMaxSegmentsPerNetwork167)
    return detail::err167(
        "MaxSegmentsInvalid",
        "max_segments_per_network=" +
            std::to_string(state.max_segments_per_network));
  if (state.max_total_length_per_network < 1 ||
      state.max_total_length_per_network > 4000000000000LL)
    return detail::err167(
        "MaxTotalLengthInvalid",
        "max_total_length_per_network=" +
            std::to_string(state.max_total_length_per_network));
  if (state.networks.size() > kMaxNetworks167)
    return detail::err167(
        "NetworkCountOverCap",
        "count=" + std::to_string(state.networks.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Network167& network : state.networks) {
    if (!detail::valid_id167(network.id, kMaxIdLength167))
      return detail::err167("NetworkIdInvalid",
                            "id=" + network.id);
    if (network.name.size() > kMaxNameLength167 ||
        !detail::control_free167(network.name))
      return detail::err167("NetworkNameInvalid",
                            "id=" + network.id);
    if (!wide(network.base_elevation_milli_m) ||
        !wide(network.service_area_milli_km2) ||
        !wide(network.design_speed_milli_kmh) ||
        !wide(network.daily_demand_milli_vehicles) ||
        !wide(network.daily_capacity_milli_vehicles) ||
        !wide(network.entry_flow_milli_veh_day) ||
        !wide(network.exit_flow_milli_veh_day) ||
        !wide(network.internal_sink_milli_veh_day) ||
        !wide(network.paved_share_milli_permille) ||
        !wide(network.temperature_milli_c))
      return detail::err167("NetworkParameterInvalid",
                            "id=" + network.id);
    if (network.nodes.size() > kMaxNodesPerNetwork167)
      return detail::err167(
          "NodeCountOverCap",
          "id=" + network.id +
              ":count=" + std::to_string(network.nodes.size()));
    for (const Node167& node : network.nodes) {
      if (!detail::valid_id167(node.id, kMaxNodeIdLength167))
        return detail::err167(
            "NodeIdInvalid",
            "network=" + network.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength167 ||
          !detail::control_free167(node.name))
        return detail::err167(
            "NodeNameInvalid",
            "network=" + network.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.elevation_milli_m) ||
          !wide(node.capacity_milli_veh_hour) ||
          !wide(node.signal_cycle_milli_s))
        return detail::err167(
            "NodeParameterInvalid",
            "network=" + network.id + ":node=" + node.id);
    }
    if (network.segments.size() > kMaxSegmentsPerNetwork167)
      return detail::err167(
          "SegmentCountOverCap",
          "id=" + network.id + ":count=" +
              std::to_string(network.segments.size()));
    for (const Segment167& segment : network.segments) {
      if (!detail::valid_id167(segment.id, kMaxNodeIdLength167))
        return detail::err167(
            "SegmentIdInvalid",
            "network=" + network.id +
                ":segment=" + segment.id);
      if (segment.name.size() > kMaxNameLength167 ||
          !detail::control_free167(segment.name))
        return detail::err167(
            "SegmentNameInvalid",
            "network=" + network.id +
                ":segment=" + segment.id);
      if (!detail::valid_id167(segment.from_node,
                               kMaxNodeIdLength167) ||
          !detail::valid_id167(segment.to_node,
                               kMaxNodeIdLength167))
        return detail::err167(
            "SegmentEndpointInvalid",
            "network=" + network.id +
                ":segment=" + segment.id +
                ":from_node=" + segment.from_node +
                ":to_node=" + segment.to_node);
      if (!wide(segment.length_milli_km) ||
          !wide(segment.lane_count_milli) ||
          !wide(segment.width_milli_m) ||
          !wide(segment.speed_limit_milli_kmh) ||
          !wide(segment.grade_milli_permille) ||
          !wide(segment.demand_milli_veh_hour) ||
          !wide(segment.capacity_milli_veh_hour) ||
          !wide(segment.travel_time_milli_s))
        return detail::err167(
            "SegmentParameterInvalid",
            "network=" + network.id +
                ":segment=" + segment.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic167 {
  DiagnosticKind167 kind =
      DiagnosticKind167::ParameterOutOfRange;
  std::string entity;     // network / node / segment / networks
  std::string subject;    // network id (or networks)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // network row
  std::size_t sub_index = 0;  // node / segment row
  std::string detail;         // full named line
};

namespace detail {
inline Diagnostic167 make_diagnostic167(
    DiagnosticKind167 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic167 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err167(diagnostic_kind_name167(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain167 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain167> network_domains167(
    const Network167& network) {
  std::vector<ParamDomain167> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain167 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("base_elevation_milli_m", network.base_elevation_milli_m,
      kMinBaseElevationMilliM167, kMaxBaseElevationMilliM167);
  add("service_area_milli_km2", network.service_area_milli_km2,
      1, kMaxServiceAreaMilliKm2_167);
  add("design_speed_milli_kmh", network.design_speed_milli_kmh,
      0, kMaxDesignSpeedMilliKmh167);
  add("daily_demand_milli_vehicles",
      network.daily_demand_milli_vehicles, 0,
      kMaxDailyMilliVehicles167);
  add("daily_capacity_milli_vehicles",
      network.daily_capacity_milli_vehicles, 0,
      kMaxDailyMilliVehicles167);
  add("entry_flow_milli_veh_day",
      network.entry_flow_milli_veh_day, 0,
      kMaxFlowMilliVehDay167);
  add("exit_flow_milli_veh_day",
      network.exit_flow_milli_veh_day, 0, kMaxFlowMilliVehDay167);
  add("internal_sink_milli_veh_day",
      network.internal_sink_milli_veh_day, 0,
      kMaxFlowMilliVehDay167);
  add("paved_share_milli_permille",
      network.paved_share_milli_permille, 0,
      kMaxPavedShareMilliPermille167);
  add("temperature_milli_c", network.temperature_milli_c,
      kMinTemperatureMilliC167, kMaxTemperatureMilliC167);
  return domains;
}
inline std::vector<ParamDomain167> node_domains167(
    const Node167& node) {
  std::vector<ParamDomain167> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain167 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM167,
      kMaxCoordinateMilliM167);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM167,
      kMaxCoordinateMilliM167);
  add("elevation_milli_m", node.elevation_milli_m,
      kMinBaseElevationMilliM167, kMaxBaseElevationMilliM167);
  add("capacity_milli_veh_hour", node.capacity_milli_veh_hour,
      0, kMaxNodeCapacityMilliVehHour167);
  add("signal_cycle_milli_s", node.signal_cycle_milli_s, 0,
      kMaxSignalCycleMilliS167);
  return domains;
}
inline std::vector<ParamDomain167> segment_domains167(
    const Segment167& segment) {
  std::vector<ParamDomain167> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain167 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", segment.length_milli_km, 1,
      kMaxLengthMilliKm167);
  add("lane_count_milli", segment.lane_count_milli,
      kMinLaneCountMilli167, kMaxLaneCountMilli167);
  add("width_milli_m", segment.width_milli_m, kMinWidthMilliM167,
      kMaxWidthMilliM167);
  add("speed_limit_milli_kmh", segment.speed_limit_milli_kmh, 0,
      kMaxSpeedLimitMilliKmh167);
  add("grade_milli_permille", segment.grade_milli_permille,
      -kMaxGradeMilliPermille167, kMaxGradeMilliPermille167);
  add("demand_milli_veh_hour", segment.demand_milli_veh_hour, 0,
      kMaxSegmentMilliVehHour167);
  add("capacity_milli_veh_hour",
      segment.capacity_milli_veh_hour, 0,
      kMaxSegmentMilliVehHour167);
  add("travel_time_milli_s", segment.travel_time_milli_s, 0,
      kMaxTravelTimeMilliS167);
  return domains;
}
// First category rule the network breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string category_conflict167(
    const Network167& network, std::string* field) {
  const CategoryRange167 range =
      category_range167(network.category);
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
                               network.service_area_milli_km2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("design_speed_milli_kmh",
                   network.design_speed_milli_kmh, range.speed_lo,
                   range.speed_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("paved_share_milli_permille",
                   network.paved_share_milli_permille,
                   range.paved_lo, range.paved_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("base_elevation_milli_m",
                   network.base_elevation_milli_m,
                   range.elevation_lo, range.elevation_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   network.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a segment in its
// network; empty when it agrees. Heal fixes every
// broken rule of the segment at once. Endpoint
// node kinds are only judged when both endpoints
// exist (a dangling endpoint is its own
// diagnostic).
inline std::string segment_conflict167(
    const Network167& network, const Segment167& segment,
    std::string* field) {
  const auto conflict = [field](const char* name,
                                const std::string& extra) {
    *field = name;
    return extra;
  };
  if (segment.from_node == segment.to_node)
    return conflict("to_node",
                    "from_node=" + segment.from_node +
                        ":to_node=" + segment.to_node +
                        ":expected=distinct_endpoints");
  if (segment.kind == SegmentKind167::Ramp &&
      network.category != Category167::Highway &&
      network.category != Category167::Arterial &&
      network.category != Category167::Busway)
    return conflict(
        "kind",
        std::string("kind=ramp:category=") +
            category_name167(network.category) +
            ":expected=highway_or_arterial_or_busway");
  if (segment.surface == Surface167::Rail &&
      network.category != Category167::Railway)
    return conflict(
        "surface",
        std::string("surface=rail:category=") +
            category_name167(network.category) +
            ":expected=railway");
  if (network.category == Category167::Railway &&
      segment.surface != Surface167::Rail)
    return conflict(
        "surface",
        std::string("surface=") +
            surface_name167(segment.surface) +
            ":category=railway:expected=rail");
  if (network.category == Category167::Trail &&
      segment.speed_limit_milli_kmh >
          kMaxTrailSpeedMilliKmh167)
    return conflict(
        "speed_limit_milli_kmh",
        "category=trail:speed_limit_milli_kmh=" +
            std::to_string(segment.speed_limit_milli_kmh) +
            ":expected<=" +
            std::to_string(kMaxTrailSpeedMilliKmh167));
  if (network.category == Category167::Pedestrian &&
      segment.speed_limit_milli_kmh >
          kMaxPedestrianSpeedMilliKmh167)
    return conflict(
        "speed_limit_milli_kmh",
        "category=pedestrian:speed_limit_milli_kmh=" +
            std::to_string(segment.speed_limit_milli_kmh) +
            ":expected<=" +
            std::to_string(kMaxPedestrianSpeedMilliKmh167));
  if (network.category == Category167::Railway &&
      (segment.grade_milli_permille >
           kMaxRailwayGradeMilliPermille167 ||
       segment.grade_milli_permille <
           -kMaxRailwayGradeMilliPermille167))
    return conflict(
        "grade_milli_permille",
        "category=railway:grade_milli_permille=" +
            std::to_string(segment.grade_milli_permille) +
            ":expected_abs<=" +
            std::to_string(kMaxRailwayGradeMilliPermille167));
  if (segment.lane_count_milli % 1000 != 0)
    return conflict(
        "lane_count_milli",
        "lane_count_milli=" +
            std::to_string(segment.lane_count_milli) +
            ":expected=whole_lanes");
  const Node167* from = network.find_node(segment.from_node);
  const Node167* to = network.find_node(segment.to_node);
  if (from != nullptr && to != nullptr) {
    if (segment.kind == SegmentKind167::Bridge &&
        from->kind != NodeKind167::Bridge &&
        to->kind != NodeKind167::Bridge)
      return conflict(
          "kind",
          "kind=bridge:from_kind=" +
              std::string(node_kind_name167(from->kind)) +
              ":to_kind=" + node_kind_name167(to->kind) +
              ":expected=bridge_node_at_an_endpoint");
    if (segment.kind == SegmentKind167::Tunnel &&
        from->kind != NodeKind167::Tunnel &&
        from->kind != NodeKind167::Portal &&
        to->kind != NodeKind167::Tunnel &&
        to->kind != NodeKind167::Portal)
      return conflict(
          "kind",
          "kind=tunnel:from_kind=" +
              std::string(node_kind_name167(from->kind)) +
              ":to_kind=" + node_kind_name167(to->kind) +
              ":expected=tunnel_or_portal_node_at_an_endpoint");
  }
  field->clear();
  return "";
}
// Why authored travel time disagrees with length
// over speed limit; empty when it agrees within
// ten percent plus 1000 milli s.
inline std::string travel_time_conflict167(
    const Segment167& segment, std::string* field) {
  const std::int64_t expected =
      expected_travel_time167(segment);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      segment.travel_time_milli_s > expected
          ? segment.travel_time_milli_s - expected
          : expected - segment.travel_time_milli_s;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "travel_time_milli_s";
  return "travel_time_milli_s=" +
         std::to_string(segment.travel_time_milli_s) +
         ":length_over_speed_limit=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string segment_signature167(
    const Segment167& segment) {
  const std::string low = segment.from_node < segment.to_node
                              ? segment.from_node
                              : segment.to_node;
  const std::string high = segment.from_node < segment.to_node
                               ? segment.to_node
                               : segment.from_node;
  return low + "|" + high + "|" +
         segment_kind_name167(segment.kind) + "|" +
         surface_name167(segment.surface) + "|" +
         std::to_string(segment.length_milli_km) + "|" +
         std::to_string(segment.lane_count_milli) + "|" +
         std::to_string(segment.width_milli_m) + "|" +
         std::to_string(segment.speed_limit_milli_kmh) + "|" +
         std::to_string(segment.grade_milli_permille) + "|" +
         std::to_string(segment.demand_milli_veh_hour) + "|" +
         std::to_string(segment.capacity_milli_veh_hour) + "|" +
         std::to_string(segment.travel_time_milli_s);
}
}  // namespace detail

inline std::vector<Diagnostic167> diagnostics167(
    const State167& state) {
  std::vector<Diagnostic167> out;
  if (state.networks.size() > state.capacity) {
    out.push_back(detail::make_diagnostic167(
        DiagnosticKind167::CapacityExceeded, "networks",
        "networks", "capacity", state.networks.size(), 0,
        "networks=" + std::to_string(state.networks.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_networks;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Network167& network = state.networks[i];
    if (!seen_networks.insert(network.id).second) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::DuplicateNetworkId, "network",
          network.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank167(network.name)) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::EmptyNetworkName, "network",
          network.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain167& domain :
         detail::network_domains167(network)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::ParameterOutOfRange, "network",
          network.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::category_conflict167(network, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::CategoryConflict, "network",
          network.id, conflict_field, i, 0,
          std::string("category=") +
              category_name167(network.category) + ":" +
              conflict));
    }
    if (flow_residual167(network) != 0) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::FlowImbalance, "network",
          network.id, "entry_flow_milli_veh_day", i, 0,
          "entry_flow_milli_veh_day=" +
              std::to_string(network.entry_flow_milli_veh_day) +
              ":exit_flow_milli_veh_day=" +
              std::to_string(network.exit_flow_milli_veh_day) +
              ":internal_sink_milli_veh_day=" +
              std::to_string(
                  network.internal_sink_milli_veh_day) +
              ":residual=" +
              std::to_string(flow_residual167(network)) +
              ":expected=entry_equals_exit_plus_internal_sink"));
    }
    if (network.daily_demand_milli_vehicles >
        network.daily_capacity_milli_vehicles) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::CapacityExceeded, "network",
          network.id, "daily_capacity_milli_vehicles", i, 0,
          "daily_demand_milli_vehicles=" +
              std::to_string(
                  network.daily_demand_milli_vehicles) +
              ":daily_capacity_milli_vehicles=" +
              std::to_string(
                  network.daily_capacity_milli_vehicles)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node167& node : network.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < network.nodes.size(); ++s) {
      const Node167& node = network.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::DuplicateNodeId, "node",
            network.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain167& domain :
           detail::node_domains167(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::ParameterOutOfRange, "node",
            network.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree167(network, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::IsolatedNode, "node", network.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name167(node.kind) +
                ":degree=0:expected=segment_touches_node"));
      } else if (node.kind == NodeKind167::Endpoint &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::TopologyConflict, "node",
            network.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=endpoint:degree=" +
                std::to_string(degree) +
                ":expected=endpoint_degree_one"));
      } else if (node.kind == NodeKind167::Junction &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::TopologyConflict, "node",
            network.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=junction:degree=" +
                std::to_string(degree) +
                ":expected=junction_degree_at_least_two"));
      }
    }
    // Segment table.
    std::set<std::string> seen_segments;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < network.segments.size(); ++s) {
      const Segment167& segment = network.segments[s];
      if (!seen_segments.insert(segment.id).second) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::DuplicateSegment, "segment",
            network.id, segment.id + ":id", i, s,
            "segment=" + segment.id +
                ":row=" + std::to_string(s) +
                ":duplicate_segment_id"));
        continue;  // duplicate segments not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::segment_signature167(segment))
               .second) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::DuplicateSegment, "segment",
            network.id, segment.id + ":signature", i, s,
            "segment=" + segment.id + ":from_node=" +
                segment.from_node + ":to_node=" +
                segment.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain167& domain :
           detail::segment_domains167(segment)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::ParameterOutOfRange, "segment",
            network.id, segment.id + ":" + domain.field, i, s,
            "segment=" + segment.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string segment_field;
      const std::string segment_conflict =
          detail::segment_conflict167(network, segment,
                                      &segment_field);
      if (!segment_conflict.empty()) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::TopologyConflict, "segment",
            network.id, segment.id + ":" + segment_field, i, s,
            "segment=" + segment.id + ":" + segment_conflict));
      }
      std::string travel_field;
      const std::string travel =
          detail::travel_time_conflict167(segment,
                                          &travel_field);
      if (!travel.empty()) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::TravelTimeConflict, "segment",
            network.id, segment.id + ":" + travel_field, i, s,
            "segment=" + segment.id + ":" + travel));
      }
      if (segment.demand_milli_veh_hour >
          segment.capacity_milli_veh_hour) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::CapacityExceeded, "segment",
            network.id,
            segment.id + ":capacity_milli_veh_hour", i, s,
            "segment=" + segment.id +
                ":demand_milli_veh_hour=" +
                std::to_string(segment.demand_milli_veh_hour) +
                ":capacity_milli_veh_hour=" +
                std::to_string(
                    segment.capacity_milli_veh_hour)));
      }
      const bool from_missing =
          node_ids.find(segment.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(segment.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic167(
            DiagnosticKind167::DanglingEndpoint, "segment",
            network.id,
            segment.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "segment=" + segment.id +
                ":from_node=" + segment.from_node +
                ":to_node=" + segment.to_node +
                ":expected=node_id_in_network"));
      }
    }
    const std::size_t components = component_count167(network);
    if (components > 1) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::DisconnectedComponent, "network",
          network.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (network.nodes.size() > state.max_nodes_per_network) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::CapacityExceeded, "network",
          network.id, "nodes", i, network.nodes.size(),
          "nodes=" + std::to_string(network.nodes.size()) +
              ":max_nodes_per_network=" +
              std::to_string(state.max_nodes_per_network)));
    }
    if (network.segments.size() >
        state.max_segments_per_network) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::CapacityExceeded, "network",
          network.id, "segments", i, network.segments.size(),
          "segments=" +
              std::to_string(network.segments.size()) +
              ":max_segments_per_network=" +
              std::to_string(state.max_segments_per_network)));
    }
    const std::int64_t total = total_length167(network);
    if (total > state.max_total_length_per_network) {
      out.push_back(detail::make_diagnostic167(
          DiagnosticKind167::CapacityExceeded, "network",
          network.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_network=" +
              std::to_string(state.max_total_length_per_network)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count167(const State167& state) {
  return diagnostics167(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, category conflict, flow imbalance, any
// node or segment defect, dangling endpoint,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason167(
    const State167& state, const std::string& network_id) {
  std::size_t rows = 0;
  for (const Network167& row : state.networks)
    if (row.id == network_id) ++rows;
  if (rows > 1) return "DuplicateNetworkId";
  for (const Diagnostic167& diagnostic :
       diagnostics167(state)) {
    if (diagnostic.subject != network_id) continue;
    if (diagnostic.kind == DiagnosticKind167::EmptyNetworkName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind167::DuplicateNetworkId)
      continue;
    return diagnostic_kind_name167(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct NetworkEvaluation167 {
  std::string network_id;
  bool known = false;
  bool withheld = true;
  Category167 category = Category167::Arterial;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t segment_count = 0;  // distinct segments
  std::size_t component_count = 0;
  std::size_t junction_count = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_segment_kind_count = 0;
  std::size_t distinct_surface_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_segment_demand_milli_veh_hour = 0;
  std::int64_t total_segment_capacity_milli_veh_hour = 0;
  std::int64_t mean_speed_limit_milli_kmh = 0;
  std::int64_t mean_lane_count_milli = 0;
  std::int64_t flow_residual_milli_veh_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline NetworkEvaluation167 evaluate_network167(
    const State167& state, const std::string& network_id) {
  NetworkEvaluation167 evaluation;
  evaluation.network_id = network_id;
  const Network167* network = state.find_network(network_id);
  if (network == nullptr) {
    evaluation.status = detail::err167(
        "EvaluationWithheld",
        "network=" + network_id + ":reason=UnknownNetwork");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.category = network->category;
  evaluation.node_count = distinct_nodes167(*network).size();
  evaluation.segment_count =
      distinct_segments167(*network).size();
  evaluation.component_count = component_count167(*network);
  evaluation.junction_count =
      node_kind_count167(*network, NodeKind167::Junction);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count167(*network);
  evaluation.distinct_segment_kind_count =
      distinct_segment_kind_count167(*network);
  evaluation.distinct_surface_count =
      distinct_surface_count167(*network);
  evaluation.total_length_milli_km = total_length167(*network);
  evaluation.total_segment_demand_milli_veh_hour =
      total_segment_demand167(*network);
  evaluation.total_segment_capacity_milli_veh_hour =
      total_segment_capacity167(*network);
  evaluation.mean_speed_limit_milli_kmh =
      mean_speed_limit167(*network);
  evaluation.mean_lane_count_milli =
      mean_lane_count167(*network);
  evaluation.flow_residual_milli_veh_day =
      flow_residual167(*network);
  evaluation.demand_ratio_permille =
      demand_ratio_permille167(*network);
  evaluation.connectivity_permille =
      connectivity_permille167(*network);
  evaluation.health_permille = health_permille167(*network);
  const std::string reason =
      detail::withheld_reason167(state, network_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err167(
        "EvaluationWithheld",
        "network=" + network_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct NetworkRow167 {
  std::string network_id;
  std::string name;
  std::string category;
  std::int64_t service_area_milli_km2 = 0;
  std::int64_t design_speed_milli_kmh = 0;
  std::int64_t daily_demand_milli_vehicles = 0;
  std::size_t node_count = 0;
  std::size_t segment_count = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<NetworkRow167> network_rows167(
    const State167& state) {
  const std::vector<Diagnostic167> diagnostics =
      diagnostics167(state);
  std::vector<NetworkRow167> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Network167& network = state.networks[i];
    NetworkRow167 row;
    row.network_id = network.id;
    row.name = network.name;
    row.category = category_name167(network.category);
    row.service_area_milli_km2 = network.service_area_milli_km2;
    row.design_speed_milli_kmh = network.design_speed_milli_kmh;
    row.daily_demand_milli_vehicles =
        network.daily_demand_milli_vehicles;
    row.node_count = distinct_nodes167(network).size();
    row.segment_count = distinct_segments167(network).size();
    row.connectivity_permille =
        connectivity_permille167(network);
    row.demand_ratio_permille =
        demand_ratio_permille167(network);
    row.status = "ok";
    for (const Diagnostic167& diagnostic : diagnostics) {
      if (diagnostic.subject == network.id &&
          diagnostic.index == i &&
          diagnostic.entity != "networks") {
        row.status = diagnostic_kind_name167(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(network.id).second && row.status == "ok")
      row.status = "DuplicateNetworkId";
    rows.push_back(row);
  }
  return rows;
}

struct SegmentRow167 {
  std::string network_id;
  std::string segment_id;
  std::string kind;
  std::string surface;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t speed_limit_milli_kmh = 0;
  std::int64_t demand_milli_veh_hour = 0;
  std::string status;
};

inline std::vector<SegmentRow167> segment_rows167(
    const State167& state) {
  const std::vector<Diagnostic167> diagnostics =
      diagnostics167(state);
  std::vector<SegmentRow167> rows;
  std::set<std::string> seen_networks;
  for (std::size_t i = 0; i < state.networks.size(); ++i) {
    const Network167& network = state.networks[i];
    const bool duplicate_network =
        !seen_networks.insert(network.id).second;
    for (std::size_t s = 0; s < network.segments.size(); ++s) {
      const Segment167& segment = network.segments[s];
      SegmentRow167 row;
      row.network_id = network.id;
      row.segment_id = segment.id;
      row.kind = segment_kind_name167(segment.kind);
      row.surface = surface_name167(segment.surface);
      row.from_node = segment.from_node;
      row.to_node = segment.to_node;
      row.length_milli_km = segment.length_milli_km;
      row.speed_limit_milli_kmh = segment.speed_limit_milli_kmh;
      row.demand_milli_veh_hour = segment.demand_milli_veh_hour;
      row.status = duplicate_network ? "DuplicateNetworkId"
                                     : "ok";
      if (!duplicate_network) {
        for (const Diagnostic167& diagnostic : diagnostics) {
          if (diagnostic.entity == "segment" &&
              diagnostic.subject == network.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name167(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary167 {
  std::size_t network_count = 0;
  std::size_t distinct_network_count = 0;
  std::size_t node_count = 0;     // distinct networks/nodes
  std::size_t segment_count = 0;  // distinct segments
  // Known contributions of distinct networks (a
  // withheld network still contributes its authored
  // numbers here, as in water166; the per-network
  // evaluation is what withholds).
  std::int64_t total_daily_demand_milli_vehicles = 0;
  std::int64_t mean_daily_demand_milli_vehicles = 0;
  std::int64_t total_service_area_milli_km2 = 0;
  std::int64_t mean_service_area_milli_km2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_exit_flow_milli_veh_day = 0;
  std::int64_t total_entry_flow_milli_veh_day = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t withheld_network_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t network_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t segment_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary167 summary167(const State167& state) {
  Summary167 summary;
  summary.network_count = state.networks.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::set<std::string> seen;
  for (const Network167& network : state.networks) {
    if (!seen.insert(network.id).second) continue;
    ++summary.distinct_network_count;
    summary.node_count += distinct_nodes167(network).size();
    summary.segment_count +=
        distinct_segments167(network).size();
    summary.total_daily_demand_milli_vehicles +=
        network.daily_demand_milli_vehicles;
    summary.total_service_area_milli_km2 +=
        network.service_area_milli_km2;
    summary.total_length_milli_km += total_length167(network);
    summary.total_exit_flow_milli_veh_day +=
        network.exit_flow_milli_veh_day;
    summary.total_entry_flow_milli_veh_day +=
        network.entry_flow_milli_veh_day;
    temperature_sum += network.temperature_milli_c;
    connectivity_sum += connectivity_permille167(network);
    if (evaluate_network167(state, network.id).withheld)
      ++summary.withheld_network_count;
  }
  if (summary.distinct_network_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_network_count);
    summary.mean_daily_demand_milli_vehicles =
        summary.total_daily_demand_milli_vehicles / distinct;
    summary.mean_service_area_milli_km2 =
        summary.total_service_area_milli_km2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  const std::vector<Diagnostic167> diagnostics =
      diagnostics167(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic167& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind167::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "segment")
      ++summary.segment_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.network_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven network rows / ten distinct, 60 distinct
// nodes, 50 distinct segments, exactly six
// diagnostics: broken_segment authors a zero
// length on its west mainline
// (ParameterOutOfRange); unpaved_highway authors
// a paved share far under the highway window
// (CategoryConflict); imbalanced_arterial authors
// entry flow above exit plus internal sink
// (FlowImbalance); dangling_collector authors a
// spur segment into a node that does not exist
// (DanglingEndpoint); disconnected_local authors
// two touched components with no segment between
// them (DisconnectedComponent); a duplicate
// north_highway row stands last
// (DuplicateNetworkId). north_highway,
// city_arterial, village_local, forest_trail and
// coast_railway are clean. Known total daily
// demand 430000000 milli vehicles, mean daily
// demand 43000000, total service area 68100000
// milli km^2, total segment length 320000 milli
// km, mean temperature 13000 milli deg C and
// mean connectivity 449 permille over the ten
// distinct networks; six evaluations are withheld
// by name. Healing clamps the length to the legal
// minimum, clamps the paved share into the
// highway window, rebalances exit flow to entry
// minus internal sink, repoints the dangling spur
// at the interchange node, authors a placeholder
// connector segment between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten networks, 60 nodes, 51
// segments, total length 321001 milli km, total
// exit flow 450000000 milli vehicles per day,
// mean connectivity 472 permille.
inline State167 make_demo_state167() {
  State167 state;
  state.capacity = 64;
  state.max_nodes_per_network = 128;
  state.max_segments_per_network = 256;
  state.max_total_length_per_network = 100000000;

  // Standard six-node / five-segment network: west
  // and east endpoints on a mainline through a
  // central junction, north and south endpoint
  // connectors, and an interchange segment (a ramp
  // where the category allows one, else a
  // connector). Segment speed, surface, lanes and
  // demand follow the category; authored travel
  // times satisfy length over speed limit exactly
  // and the five lengths sum to 35000 milli km.
  const auto network = [](Network167* net) {
    std::int64_t speed = 60000;
    std::int64_t lanes = 2000;
    std::int64_t demand = 800000;
    std::int64_t capacity = 1600000;
    Surface167 surface = Surface167::Asphalt;
    SegmentKind167 interchange_kind =
        SegmentKind167::Connector;
    switch (net->category) {
      case Category167::Highway:
        speed = 100000;
        lanes = 4000;
        demand = 1500000;
        capacity = 3000000;
        interchange_kind = SegmentKind167::Ramp;
        break;
      case Category167::Arterial:
        speed = 60000;
        demand = 1500000;
        capacity = 3000000;
        interchange_kind = SegmentKind167::Ramp;
        break;
      case Category167::Collector:
        speed = 50000;
        break;
      case Category167::Local:
        speed = 40000;
        break;
      case Category167::Trail:
        speed = 15000;
        lanes = 1000;
        demand = 100000;
        capacity = 200000;
        surface = Surface167::Dirt;
        break;
      case Category167::Railway:
        speed = 160000;
        demand = 1200000;
        capacity = 2400000;
        surface = Surface167::Rail;
        break;
      case Category167::Busway:
        speed = 60000;
        demand = 1500000;
        capacity = 3000000;
        interchange_kind = SegmentKind167::Ramp;
        break;
      case Category167::Pedestrian:
        speed = 5000;
        lanes = 1000;
        demand = 100000;
        capacity = 200000;
        surface = Surface167::Boardwalk;
        break;
    }
    const auto node = [net](const char* id, const char* name,
                            NodeKind167 kind, std::int64_t x,
                            std::int64_t y) {
      const bool endpoint = kind == NodeKind167::Endpoint;
      net->nodes.push_back(make_node167(
          id, name, kind, x, y, 100000,
          endpoint ? 1000000 : 2000000,
          endpoint ? 0 : 60000));
    };
    node("west_endpoint", "West endpoint",
         NodeKind167::Endpoint, -12000000, 0);
    node("central_junction", "Central junction",
         NodeKind167::Junction, 0, 0);
    node("east_endpoint", "East endpoint",
         NodeKind167::Endpoint, 10000000, 0);
    node("north_endpoint", "North endpoint",
         NodeKind167::Endpoint, 0, 6000000);
    node("south_endpoint", "South endpoint",
         NodeKind167::Endpoint, 0, -5000000);
    node("interchange", "Interchange",
         NodeKind167::Interchange, 2000000, 2000000);
    const auto segment = [net, speed, lanes, demand, capacity,
                          surface](const char* id,
                                   const char* name,
                                   SegmentKind167 kind,
                                   const char* from,
                                   const char* to,
                                   std::int64_t length) {
      net->segments.push_back(make_segment167(
          id, name, kind, surface, from, to, length, lanes,
          lanes * 3500 / 1000, speed, 0, demand, capacity,
          length * 3600000 / speed));
    };
    segment("west_mainline", "West mainline",
            SegmentKind167::Mainline, "west_endpoint",
            "central_junction", 12000);
    segment("east_mainline", "East mainline",
            SegmentKind167::Mainline, "central_junction",
            "east_endpoint", 10000);
    segment("north_connector", "North connector",
            SegmentKind167::Connector, "central_junction",
            "north_endpoint", 6000);
    segment("south_connector", "South connector",
            SegmentKind167::Connector, "central_junction",
            "south_endpoint", 5000);
    segment("interchange_link", "Interchange link",
            interchange_kind, "interchange", "central_junction",
            2000);
  };

  Network167 north = make_network167(
      "north_highway", "North highway", Category167::Highway,
      500000, 20000000, 100000, 80000000, 160000000, 90000000,
      80000000, 10000000, 950000, 12000);
  network(&north);

  Network167 city = make_network167(
      "city_arterial", "City arterial", Category167::Arterial,
      200000, 5000000, 60000, 60000000, 120000000, 70000000,
      60000000, 10000000, 900000, 14000);
  network(&city);

  Network167 village = make_network167(
      "village_local", "Village local", Category167::Local,
      300000, 500000, 40000, 10000000, 20000000, 12000000,
      10000000, 2000000, 700000, 13000);
  network(&village);

  Network167 forest = make_network167(
      "forest_trail", "Forest trail", Category167::Trail,
      800000, 200000, 15000, 2000000, 4000000, 2500000, 2000000,
      500000, 100000, 10000);
  network(&forest);

  Network167 coast = make_network167(
      "coast_railway", "Coast railway", Category167::Railway,
      50000, 10000000, 160000, 40000000, 80000000, 45000000,
      40000000, 5000000, 50000, 15000);
  network(&coast);

  Network167 broken = make_network167(
      "broken_segment", "Broken segment", Category167::Highway,
      600000, 15000000, 100000, 80000000, 160000000, 90000000,
      80000000, 10000000, 950000, 11000);
  network(&broken);
  broken.segments[0].length_milli_km = 0;  // west mainline

  Network167 unpaved = make_network167(
      "unpaved_highway", "Unpaved highway",
      Category167::Highway, 400000, 12000000, 100000, 70000000,
      140000000, 80000000, 70000000, 10000000, 100000, 16000);
  network(&unpaved);

  Network167 imbalanced = make_network167(
      "imbalanced_arterial", "Imbalanced arterial",
      Category167::Arterial, 250000, 4000000, 60000, 60000000,
      120000000, 90000000, 60000000, 10000000, 900000, 14000);
  network(&imbalanced);

  Network167 dangling = make_network167(
      "dangling_collector", "Dangling collector",
      Category167::Collector, 350000, 1000000, 50000, 20000000,
      40000000, 24000000, 20000000, 4000000, 800000, 13000);
  network(&dangling);
  dangling.segments.push_back(make_segment167(
      "ghost_spur", "Ghost spur", SegmentKind167::Spur,
      Surface167::Asphalt, "central_junction", "ghost_node",
      3000, 2000, 7000, 50000, 0, 800000, 1600000,
      3000LL * 3600000 / 50000));

  Network167 split = make_network167(
      "disconnected_local", "Disconnected local",
      Category167::Local, 300000, 400000, 40000, 8000000,
      16000000, 10000000, 8000000, 2000000, 600000, 12000);
  split.nodes.push_back(make_node167(
      "a_west", "A west", NodeKind167::Endpoint, -8000000, 0,
      100000, 1000000, 0));
  split.nodes.push_back(make_node167(
      "a_junction", "A junction", NodeKind167::Junction,
      -4000000, 0, 100000, 2000000, 60000));
  split.nodes.push_back(make_node167(
      "a_east", "A east", NodeKind167::Endpoint, 0, 0, 100000,
      1000000, 0));
  split.nodes.push_back(make_node167(
      "b_west", "B west", NodeKind167::Endpoint, 4000000,
      3000000, 100000, 1000000, 0));
  split.nodes.push_back(make_node167(
      "b_junction", "B junction", NodeKind167::Junction,
      8000000, 3000000, 100000, 2000000, 60000));
  split.nodes.push_back(make_node167(
      "b_east", "B east", NodeKind167::Endpoint, 12000000,
      3000000, 100000, 1000000, 0));
  const auto split_segment = [&split](const char* id,
                                      const char* from,
                                      const char* to,
                                      std::int64_t length) {
    split.segments.push_back(make_segment167(
        id, id, SegmentKind167::Mainline, Surface167::Asphalt,
        from, to, length, 2000, 7000, 40000, 0, 800000,
        1600000, length * 3600000 / 40000));
  };
  split_segment("a_west_link", "a_west", "a_junction", 4000);
  split_segment("a_east_link", "a_junction", "a_east", 4000);
  split_segment("b_west_link", "b_west", "b_junction", 3000);
  split_segment("b_east_link", "b_junction", "b_east", 3000);

  state.networks.push_back(north);
  state.networks.push_back(city);
  state.networks.push_back(village);
  state.networks.push_back(forest);
  state.networks.push_back(coast);
  state.networks.push_back(broken);
  state.networks.push_back(unpaved);
  state.networks.push_back(imbalanced);
  state.networks.push_back(dangling);
  state.networks.push_back(split);
  state.networks.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte167(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text167(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte167(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text167(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte167(static_cast<unsigned char>(c)))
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
    if (safe_byte167(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines167(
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
inline std::vector<std::string> split_fields167(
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
inline bool field_value167(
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
inline bool parse_u64_167(const std::string& text,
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
inline bool parse_i64_167(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_167(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag167(const std::string& text, bool* out) {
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
inline std::string malformed167(const std::string& where) {
  return err167("Malformed", where);
}
inline bool category_from167(const std::string& name,
                             Category167* out) {
  const Category167 all[] = {
      Category167::Highway,   Category167::Arterial,
      Category167::Collector, Category167::Local,
      Category167::Trail,     Category167::Railway,
      Category167::Busway,    Category167::Pedestrian};
  for (Category167 value : all)
    if (name == category_name167(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from167(const std::string& name,
                              NodeKind167* out) {
  const NodeKind167 all[] = {
      NodeKind167::Junction,    NodeKind167::Endpoint,
      NodeKind167::Bridge,      NodeKind167::Tunnel,
      NodeKind167::Interchange, NodeKind167::Station,
      NodeKind167::Portal,      NodeKind167::Depot};
  for (NodeKind167 value : all)
    if (name == node_kind_name167(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool segment_kind_from167(const std::string& name,
                                 SegmentKind167* out) {
  const SegmentKind167 all[] = {
      SegmentKind167::Mainline, SegmentKind167::Ramp,
      SegmentKind167::Connector, SegmentKind167::Bridge,
      SegmentKind167::Tunnel,   SegmentKind167::Spur};
  for (SegmentKind167 value : all)
    if (name == segment_kind_name167(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool surface_from167(const std::string& name,
                            Surface167* out) {
  const Surface167 all[] = {
      Surface167::Asphalt, Surface167::Concrete,
      Surface167::Gravel,  Surface167::Dirt,
      Surface167::Rail,    Surface167::Boardwalk};
  for (Surface167 value : all)
    if (name == surface_name167(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_line167(const std::string& line,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (line.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed167(std::string(head) + "_count_line");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_167(line.substr(prefix.size()), &parsed)) {
    *error = malformed167(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed167(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize167(const State167& state) {
  std::string out = "weftforge-road167 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_network=" +
         std::to_string(state.max_nodes_per_network);
  out += " max_segments_per_network=" +
         std::to_string(state.max_segments_per_network);
  out += " max_total_length_per_network=" +
         std::to_string(state.max_total_length_per_network);
  out += "\n";
  out += "networks count=" +
         std::to_string(state.networks.size()) + "\n";
  for (const Network167& network : state.networks) {
    out += "network id=" + network.id;
    out += " name=" + detail::encode_text167(network.name);
    out += " category=";
    out += category_name167(network.category);
    out += " base_elevation_milli_m=" +
           std::to_string(network.base_elevation_milli_m);
    out += " service_area_milli_km2=" +
           std::to_string(network.service_area_milli_km2);
    out += " design_speed_milli_kmh=" +
           std::to_string(network.design_speed_milli_kmh);
    out += " daily_demand_milli_vehicles=" +
           std::to_string(network.daily_demand_milli_vehicles);
    out += " daily_capacity_milli_vehicles=" +
           std::to_string(
               network.daily_capacity_milli_vehicles);
    out += " entry_flow_milli_veh_day=" +
           std::to_string(network.entry_flow_milli_veh_day);
    out += " exit_flow_milli_veh_day=" +
           std::to_string(network.exit_flow_milli_veh_day);
    out += " internal_sink_milli_veh_day=" +
           std::to_string(network.internal_sink_milli_veh_day);
    out += " paved_share_milli_permille=" +
           std::to_string(network.paved_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(network.temperature_milli_c);
    out += " nodes=" + std::to_string(network.nodes.size());
    out += " segments=" +
           std::to_string(network.segments.size());
    out += "\n";
    for (const Node167& node : network.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text167(node.name);
      out += " kind=";
      out += node_kind_name167(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " elevation_milli_m=" +
             std::to_string(node.elevation_milli_m);
      out += " capacity_milli_veh_hour=" +
             std::to_string(node.capacity_milli_veh_hour);
      out += " signal_cycle_milli_s=" +
             std::to_string(node.signal_cycle_milli_s);
      out += "\n";
    }
    for (const Segment167& segment : network.segments) {
      out += "segment id=" + segment.id;
      out += " name=" + detail::encode_text167(segment.name);
      out += " kind=";
      out += segment_kind_name167(segment.kind);
      out += " surface=";
      out += surface_name167(segment.surface);
      out += " from_node=" + segment.from_node;
      out += " to_node=" + segment.to_node;
      out += " length_milli_km=" +
             std::to_string(segment.length_milli_km);
      out += " lane_count_milli=" +
             std::to_string(segment.lane_count_milli);
      out += " width_milli_m=" +
             std::to_string(segment.width_milli_m);
      out += " speed_limit_milli_kmh=" +
             std::to_string(segment.speed_limit_milli_kmh);
      out += " grade_milli_permille=" +
             std::to_string(segment.grade_milli_permille);
      out += " demand_milli_veh_hour=" +
             std::to_string(segment.demand_milli_veh_hour);
      out += " capacity_milli_veh_hour=" +
             std::to_string(segment.capacity_milli_veh_hour);
      out += " travel_time_milli_s=" +
             std::to_string(segment.travel_time_milli_s);
      out += "\n";
    }
  }
  out += "end\n";
  return out;
}

// Strict parse: any defect is a named refusal and
// the target stays byte-identical. Diagnostic
// states (duplicate ids, out-of-range parameters,
// node / segment defects) round-trip as
// diagnostics.
inline std::string deserialize167(const std::string& text,
                                  State167* target) {
  if (target == nullptr)
    return detail::err167("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines167(text);
  std::size_t at = 0;
  const auto next = [&lines, &at]() -> std::string {
    return at < lines.size() ? lines[at++] : std::string();
  };
  if (next() != "weftforge-road167 1")
    return detail::malformed167("header");
  State167 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields167(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_segments;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value167(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value167(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value167(fields, 3,
                                "max_nodes_per_network",
                                &max_nodes) ||
        !detail::field_value167(fields, 4,
                                "max_segments_per_network",
                                &max_segments) ||
        !detail::field_value167(
            fields, 5, "max_total_length_per_network",
            &max_length))
      return detail::malformed167("settings");
    bool authored_only = false;
    if (!detail::parse_flag167(authored, &authored_only))
      return detail::malformed167("settings_authored_only");
    if (!authored_only)
      return detail::err167("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_167(capacity, &parsed) ||
        parsed > kMaxNetworks167)
      return detail::malformed167("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_167(max_nodes, &parsed) ||
        parsed > kMaxNodesPerNetwork167)
      return detail::malformed167("settings_max_nodes");
    candidate.max_nodes_per_network =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_167(max_segments, &parsed) ||
        parsed > kMaxSegmentsPerNetwork167)
      return detail::malformed167("settings_max_segments");
    candidate.max_segments_per_network =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_167(
            max_length, &candidate.max_total_length_per_network))
      return detail::malformed167("settings_max_length");
  }
  std::size_t network_count = 0;
  {
    std::string error;
    if (!detail::parse_count_line167(next(), "networks",
                                     kMaxNetworks167,
                                     &network_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < network_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields167(next());
    if (fields.size() != 16 || fields[0] != "network")
      return detail::malformed167("network_shape");
    Network167 network;
    std::string value;
    if (!detail::field_value167(fields, 1, "id", &network.id))
      return detail::malformed167("network_id_field");
    if (!detail::field_value167(fields, 2, "name", &value) ||
        !detail::decode_text167(value, &network.name))
      return detail::malformed167("network_name_escape");
    if (!detail::field_value167(fields, 3, "category",
                                &value) ||
        !detail::category_from167(value, &network.category))
      return detail::malformed167("network_category");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value167(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_167(value, out);
    };
    if (!number(4, "base_elevation_milli_m",
                &network.base_elevation_milli_m))
      return detail::malformed167("network_base_elevation");
    if (!number(5, "service_area_milli_km2",
                &network.service_area_milli_km2))
      return detail::malformed167("network_service_area");
    if (!number(6, "design_speed_milli_kmh",
                &network.design_speed_milli_kmh))
      return detail::malformed167("network_design_speed");
    if (!number(7, "daily_demand_milli_vehicles",
                &network.daily_demand_milli_vehicles))
      return detail::malformed167("network_daily_demand");
    if (!number(8, "daily_capacity_milli_vehicles",
                &network.daily_capacity_milli_vehicles))
      return detail::malformed167("network_daily_capacity");
    if (!number(9, "entry_flow_milli_veh_day",
                &network.entry_flow_milli_veh_day))
      return detail::malformed167("network_entry_flow");
    if (!number(10, "exit_flow_milli_veh_day",
                &network.exit_flow_milli_veh_day))
      return detail::malformed167("network_exit_flow");
    if (!number(11, "internal_sink_milli_veh_day",
                &network.internal_sink_milli_veh_day))
      return detail::malformed167("network_internal_sink");
    if (!number(12, "paved_share_milli_permille",
                &network.paved_share_milli_permille))
      return detail::malformed167("network_paved_share");
    if (!number(13, "temperature_milli_c",
                &network.temperature_milli_c))
      return detail::malformed167("network_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value167(fields, 14, "nodes", &value) ||
        !detail::parse_u64_167(value, &node_count) ||
        node_count > kMaxNodesPerNetwork167)
      return detail::malformed167("network_node_count");
    std::uint64_t segment_count = 0;
    if (!detail::field_value167(fields, 15, "segments",
                                &value) ||
        !detail::parse_u64_167(value, &segment_count) ||
        segment_count > kMaxSegmentsPerNetwork167)
      return detail::malformed167("network_segment_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields167(next());
      if (node_fields.size() != 9 || node_fields[0] != "node")
        return detail::malformed167("node_shape");
      Node167 node;
      if (!detail::field_value167(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed167("node_id_field");
      if (!detail::field_value167(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text167(value, &node.name))
        return detail::malformed167("node_name_escape");
      if (!detail::field_value167(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from167(value, &node.kind))
        return detail::malformed167("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value167(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_167(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed167("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed167("node_y");
      if (!node_number(6, "elevation_milli_m",
                       &node.elevation_milli_m))
        return detail::malformed167("node_elevation");
      if (!node_number(7, "capacity_milli_veh_hour",
                       &node.capacity_milli_veh_hour))
        return detail::malformed167("node_capacity");
      if (!node_number(8, "signal_cycle_milli_s",
                       &node.signal_cycle_milli_s))
        return detail::malformed167("node_signal_cycle");
      network.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < segment_count; ++s) {
      const std::vector<std::string> segment_fields =
          detail::split_fields167(next());
      if (segment_fields.size() != 15 ||
          segment_fields[0] != "segment")
        return detail::malformed167("segment_shape");
      Segment167 segment;
      if (!detail::field_value167(segment_fields, 1, "id",
                                  &segment.id))
        return detail::malformed167("segment_id_field");
      if (!detail::field_value167(segment_fields, 2, "name",
                                  &value) ||
          !detail::decode_text167(value, &segment.name))
        return detail::malformed167("segment_name_escape");
      if (!detail::field_value167(segment_fields, 3, "kind",
                                  &value) ||
          !detail::segment_kind_from167(value, &segment.kind))
        return detail::malformed167("segment_kind");
      if (!detail::field_value167(segment_fields, 4, "surface",
                                  &value) ||
          !detail::surface_from167(value, &segment.surface))
        return detail::malformed167("segment_surface");
      if (!detail::field_value167(segment_fields, 5,
                                  "from_node",
                                  &segment.from_node))
        return detail::malformed167("segment_from_node_field");
      if (!detail::field_value167(segment_fields, 6, "to_node",
                                  &segment.to_node))
        return detail::malformed167("segment_to_node_field");
      const auto segment_number =
          [&segment_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value167(segment_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_167(value, out);
          };
      if (!segment_number(7, "length_milli_km",
                          &segment.length_milli_km))
        return detail::malformed167("segment_length");
      if (!segment_number(8, "lane_count_milli",
                          &segment.lane_count_milli))
        return detail::malformed167("segment_lane_count");
      if (!segment_number(9, "width_milli_m",
                          &segment.width_milli_m))
        return detail::malformed167("segment_width");
      if (!segment_number(10, "speed_limit_milli_kmh",
                          &segment.speed_limit_milli_kmh))
        return detail::malformed167("segment_speed_limit");
      if (!segment_number(11, "grade_milli_permille",
                          &segment.grade_milli_permille))
        return detail::malformed167("segment_grade");
      if (!segment_number(12, "demand_milli_veh_hour",
                          &segment.demand_milli_veh_hour))
        return detail::malformed167("segment_demand");
      if (!segment_number(13, "capacity_milli_veh_hour",
                          &segment.capacity_milli_veh_hour))
        return detail::malformed167("segment_capacity");
      if (!segment_number(14, "travel_time_milli_s",
                          &segment.travel_time_milli_s))
        return detail::malformed167("segment_travel_time");
      network.segments.push_back(segment);
    }
    candidate.networks.push_back(network);
  }
  if (next() != "end") return detail::malformed167("missing_end");
  if (at != lines.size()) return detail::malformed167("trailing");
  const std::string error = validate_state167(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity167(
    const Diagnostic167& diagnostic) {
  return std::string(diagnostic_kind_name167(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit167(State167* state,
                             State167 candidate) {
  const std::string error = validate_state167(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic167& diagnostic : diagnostics167(*state))
    ++before[diagnostic_identity167(diagnostic)];
  for (const Diagnostic167& diagnostic :
       diagnostics167(candidate)) {
    const std::string identity =
        diagnostic_identity167(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err167("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Network167* mutable_network167(State167* state,
                                      const std::string& id) {
  for (Network167& network : state->networks)
    if (network.id == id) return &network;
  return nullptr;
}
inline Node167* mutable_node167(Network167* network,
                                const std::string& node_id) {
  for (Node167& node : network->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Segment167* mutable_segment167(
    Network167* network, const std::string& segment_id) {
  for (Segment167& segment : network->segments)
    if (segment.id == segment_id) return &segment;
  return nullptr;
}
inline std::string network_unknown167(const std::string& id) {
  return err167("NetworkUnknown", "network=" + id);
}
inline std::string node_unknown167(const std::string& id,
                                   const std::string& node_id) {
  return err167("NodeUnknown",
                "network=" + id + ":node=" + node_id);
}
inline std::string segment_unknown167(
    const std::string& id, const std::string& segment_id) {
  return err167("SegmentUnknown",
                "network=" + id + ":segment=" + segment_id);
}
}  // namespace detail

inline std::string add_network167(State167* state,
                                  const Network167& network) {
  if (state == nullptr)
    return detail::err167("NullTarget", "add_network");
  State167 candidate = *state;
  candidate.networks.push_back(network);
  return detail::commit167(state, std::move(candidate));
}

inline std::string remove_network167(State167* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "remove_network");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown167(id);
  State167 candidate = *state;
  candidate.networks.erase(
      std::remove_if(candidate.networks.begin(),
                     candidate.networks.end(),
                     [&id](const Network167& network) {
                       return network.id == id;
                     }),
      candidate.networks.end());
  return detail::commit167(state, std::move(candidate));
}

inline std::string rename_network_id167(
    State167* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "rename_network_id");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown167(id);
  State167 candidate = *state;
  detail::mutable_network167(&candidate, id)->id = new_id;
  return detail::commit167(state, std::move(candidate));
}

inline std::string set_network_name167(State167* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_network_name");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown167(id);
  State167 candidate = *state;
  detail::mutable_network167(&candidate, id)->name = name;
  return detail::commit167(state, std::move(candidate));
}

// Category and every network parameter atomically,
// so no intermediate CategoryConflict or
// FlowImbalance is created.
inline std::string set_network_params167(
    State167* state, const std::string& id, Category167 category,
    std::int64_t base_elevation_milli_m,
    std::int64_t service_area_milli_km2,
    std::int64_t design_speed_milli_kmh,
    std::int64_t daily_demand_milli_vehicles,
    std::int64_t daily_capacity_milli_vehicles,
    std::int64_t entry_flow_milli_veh_day,
    std::int64_t exit_flow_milli_veh_day,
    std::int64_t internal_sink_milli_veh_day,
    std::int64_t paved_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_network_params");
  if (state->find_network(id) == nullptr)
    return detail::network_unknown167(id);
  State167 candidate = *state;
  Network167* network = detail::mutable_network167(&candidate, id);
  network->category = category;
  network->base_elevation_milli_m = base_elevation_milli_m;
  network->service_area_milli_km2 = service_area_milli_km2;
  network->design_speed_milli_kmh = design_speed_milli_kmh;
  network->daily_demand_milli_vehicles =
      daily_demand_milli_vehicles;
  network->daily_capacity_milli_vehicles =
      daily_capacity_milli_vehicles;
  network->entry_flow_milli_veh_day = entry_flow_milli_veh_day;
  network->exit_flow_milli_veh_day = exit_flow_milli_veh_day;
  network->internal_sink_milli_veh_day =
      internal_sink_milli_veh_day;
  network->paved_share_milli_permille =
      paved_share_milli_permille;
  network->temperature_milli_c = temperature_milli_c;
  return detail::commit167(state, std::move(candidate));
}

inline std::string add_node167(State167* state,
                               const std::string& network_id,
                               const Node167& node) {
  if (state == nullptr)
    return detail::err167("NullTarget", "add_node");
  if (state->find_network(network_id) == nullptr)
    return detail::network_unknown167(network_id);
  State167 candidate = *state;
  detail::mutable_network167(&candidate, network_id)
      ->nodes.push_back(node);
  return detail::commit167(state, std::move(candidate));
}

inline std::string remove_node167(State167* state,
                                  const std::string& network_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "remove_node");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_node(node_id) == nullptr)
    return detail::node_unknown167(network_id, node_id);
  State167 candidate = *state;
  Network167* target =
      detail::mutable_network167(&candidate, network_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node167& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit167(state, std::move(candidate));
}

// Renaming a node rewrites segment endpoint
// references to it in the same network, in the
// same candidate.
inline std::string rename_node_id167(
    State167* state, const std::string& network_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "rename_node_id");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_node(node_id) == nullptr)
    return detail::node_unknown167(network_id, node_id);
  State167 candidate = *state;
  Network167* target =
      detail::mutable_network167(&candidate, network_id);
  detail::mutable_node167(target, node_id)->id = new_id;
  for (Segment167& segment : target->segments) {
    if (segment.from_node == node_id)
      segment.from_node = new_id;
    if (segment.to_node == node_id) segment.to_node = new_id;
  }
  return detail::commit167(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node167(State167* state,
                               const std::string& network_id,
                               const Node167& node) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_node");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_node(node.id) == nullptr)
    return detail::node_unknown167(network_id, node.id);
  State167 candidate = *state;
  *detail::mutable_node167(
      detail::mutable_network167(&candidate, network_id),
      node.id) = node;
  return detail::commit167(state, std::move(candidate));
}

inline std::string add_segment167(State167* state,
                                  const std::string& network_id,
                                  const Segment167& segment) {
  if (state == nullptr)
    return detail::err167("NullTarget", "add_segment");
  if (state->find_network(network_id) == nullptr)
    return detail::network_unknown167(network_id);
  State167 candidate = *state;
  detail::mutable_network167(&candidate, network_id)
      ->segments.push_back(segment);
  return detail::commit167(state, std::move(candidate));
}

inline std::string remove_segment167(
    State167* state, const std::string& network_id,
    const std::string& segment_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "remove_segment");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_segment(segment_id) == nullptr)
    return detail::segment_unknown167(network_id, segment_id);
  State167 candidate = *state;
  Network167* target =
      detail::mutable_network167(&candidate, network_id);
  target->segments.erase(
      std::remove_if(target->segments.begin(),
                     target->segments.end(),
                     [&segment_id](const Segment167& segment) {
                       return segment.id == segment_id;
                     }),
      target->segments.end());
  return detail::commit167(state, std::move(candidate));
}

inline std::string rename_segment_id167(
    State167* state, const std::string& network_id,
    const std::string& segment_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "rename_segment_id");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_segment(segment_id) == nullptr)
    return detail::segment_unknown167(network_id, segment_id);
  State167 candidate = *state;
  detail::mutable_segment167(
      detail::mutable_network167(&candidate, network_id),
      segment_id)
      ->id = new_id;
  return detail::commit167(state, std::move(candidate));
}

// Kind, surface, endpoints and every segment
// parameter atomically, so no intermediate
// TopologyConflict or TravelTimeConflict is
// created.
inline std::string set_segment167(State167* state,
                                  const std::string& network_id,
                                  const Segment167& segment) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_segment");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_segment(segment.id) == nullptr)
    return detail::segment_unknown167(network_id, segment.id);
  State167 candidate = *state;
  *detail::mutable_segment167(
      detail::mutable_network167(&candidate, network_id),
      segment.id) = segment;
  return detail::commit167(state, std::move(candidate));
}

inline std::string swap_segment167(State167* state,
                                   const std::string& network_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err167("NullTarget", "swap_segment");
  const Network167* network = state->find_network(network_id);
  if (network == nullptr)
    return detail::network_unknown167(network_id);
  if (network->find_segment(first_id) == nullptr)
    return detail::segment_unknown167(network_id, first_id);
  if (network->find_segment(second_id) == nullptr)
    return detail::segment_unknown167(network_id, second_id);
  State167 candidate = *state;
  Network167* target =
      detail::mutable_network167(&candidate, network_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->segments.size(); ++s) {
    if (target->segments[s].id == first_id) first = s;
    if (target->segments[s].id == second_id) second = s;
  }
  std::swap(target->segments[first], target->segments[second]);
  return detail::commit167(state, std::move(candidate));
}

inline std::string set_capacity167(State167* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_capacity");
  State167 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit167(state, std::move(candidate));
}

inline std::string set_limits167(
    State167* state, std::size_t max_nodes_per_network,
    std::size_t max_segments_per_network,
    std::int64_t max_total_length_per_network) {
  if (state == nullptr)
    return detail::err167("NullTarget", "set_limits");
  State167 candidate = *state;
  candidate.max_nodes_per_network = max_nodes_per_network;
  candidate.max_segments_per_network = max_segments_per_network;
  candidate.max_total_length_per_network =
      max_total_length_per_network;
  return detail::commit167(state, std::move(candidate));
}

inline std::string load_demo167(State167* state) {
  if (state == nullptr)
    return detail::err167("NullTarget", "load_demo");
  State167 candidate = make_demo_state167();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear167(State167* state) {
  if (state == nullptr)
    return detail::err167("NullTarget", "clear");
  State167 candidate = *state;
  candidate.networks.clear();
  return detail::commit167(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// line. Fixes that would create a knock-on
// diagnostic (a category clamp unbalancing flow, a
// segment clamp breaking travel time, a connector
// landing on an endpoint) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* network_field167(
    Network167* network, const std::string& field) {
  if (field == "base_elevation_milli_m")
    return &network->base_elevation_milli_m;
  if (field == "service_area_milli_km2")
    return &network->service_area_milli_km2;
  if (field == "design_speed_milli_kmh")
    return &network->design_speed_milli_kmh;
  if (field == "daily_demand_milli_vehicles")
    return &network->daily_demand_milli_vehicles;
  if (field == "daily_capacity_milli_vehicles")
    return &network->daily_capacity_milli_vehicles;
  if (field == "entry_flow_milli_veh_day")
    return &network->entry_flow_milli_veh_day;
  if (field == "exit_flow_milli_veh_day")
    return &network->exit_flow_milli_veh_day;
  if (field == "internal_sink_milli_veh_day")
    return &network->internal_sink_milli_veh_day;
  if (field == "paved_share_milli_permille")
    return &network->paved_share_milli_permille;
  if (field == "temperature_milli_c")
    return &network->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field167(Node167* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "elevation_milli_m")
    return &node->elevation_milli_m;
  if (field == "capacity_milli_veh_hour")
    return &node->capacity_milli_veh_hour;
  if (field == "signal_cycle_milli_s")
    return &node->signal_cycle_milli_s;
  return nullptr;
}
inline std::int64_t* segment_field167(
    Segment167* segment, const std::string& field) {
  if (field == "length_milli_km")
    return &segment->length_milli_km;
  if (field == "lane_count_milli")
    return &segment->lane_count_milli;
  if (field == "width_milli_m") return &segment->width_milli_m;
  if (field == "speed_limit_milli_kmh")
    return &segment->speed_limit_milli_kmh;
  if (field == "grade_milli_permille")
    return &segment->grade_milli_permille;
  if (field == "demand_milli_veh_hour")
    return &segment->demand_milli_veh_hour;
  if (field == "capacity_milli_veh_hour")
    return &segment->capacity_milli_veh_hour;
  if (field == "travel_time_milli_s")
    return &segment->travel_time_milli_s;
  return nullptr;
}
// Rebalance authored flow exactly: exit takes
// entry minus internal sink; a sink above entry
// is trimmed to entry with zero exit.
inline void rebalance_flow167(Network167* network) {
  network->entry_flow_milli_veh_day = clamp167(
      network->entry_flow_milli_veh_day, 0,
      kMaxFlowMilliVehDay167);
  network->internal_sink_milli_veh_day = clamp167(
      network->internal_sink_milli_veh_day, 0,
      kMaxFlowMilliVehDay167);
  if (network->internal_sink_milli_veh_day >
      network->entry_flow_milli_veh_day)
    network->internal_sink_milli_veh_day =
        network->entry_flow_milli_veh_day;
  network->exit_flow_milli_veh_day =
      network->entry_flow_milli_veh_day -
      network->internal_sink_milli_veh_day;
}
// Clamp the category-window fields into the
// window, rebalance flow and raise daily capacity
// to the authored daily demand, so a network heal
// creates no CategoryConflict, FlowImbalance or
// CapacityExceeded.
inline void settle_network167(Network167* network) {
  const CategoryRange167 range =
      category_range167(network->category);
  network->service_area_milli_km2 = clamp167(
      network->service_area_milli_km2, range.area_lo,
      range.area_hi);
  network->design_speed_milli_kmh = clamp167(
      network->design_speed_milli_kmh, range.speed_lo,
      range.speed_hi);
  network->paved_share_milli_permille = clamp167(
      network->paved_share_milli_permille, range.paved_lo,
      range.paved_hi);
  network->base_elevation_milli_m = clamp167(
      network->base_elevation_milli_m, range.elevation_lo,
      range.elevation_hi);
  network->temperature_milli_c = clamp167(
      network->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_flow167(network);
  if (network->daily_demand_milli_vehicles >
      network->daily_capacity_milli_vehicles) {
    network->daily_capacity_milli_vehicles =
        std::min<std::int64_t>(
            kMaxDailyMilliVehicles167,
            network->daily_demand_milli_vehicles);
    if (network->daily_demand_milli_vehicles >
        network->daily_capacity_milli_vehicles)
      network->daily_demand_milli_vehicles =
          network->daily_capacity_milli_vehicles;
  }
}
// First distinct node that can take another
// segment without a degree diagnostic (not an
// endpoint), excluding the given id; "" when none.
inline std::string anchor_node167(const Network167& network,
                                  const std::string& exclude) {
  for (const Node167* node : distinct_nodes167(network))
    if (node->id != exclude &&
        node->kind != NodeKind167::Endpoint)
      return node->id;
  return "";
}
inline std::string unique_segment_id167(
    const Network167& network, const std::string& base) {
  if (network.find_segment(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (network.find_segment(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id167(
    const Network167& network, const std::string& base) {
  if (network.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (network.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / surface / category contradictions and
// settle travel time on length over speed limit,
// so a segment heal creates no TopologyConflict,
// TravelTimeConflict or CapacityExceeded.
inline void settle_segment167(Network167* network,
                              Segment167* segment) {
  if (segment->from_node == segment->to_node) {
    std::string target =
        anchor_node167(*network, segment->from_node);
    if (target.empty()) {
      for (const Node167* node : distinct_nodes167(*network))
        if (node->id != segment->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id167(*network, "heal_endpoint");
      network->nodes.push_back(make_node167(
          target, "Heal endpoint", NodeKind167::Endpoint, 0, 0,
          100000, 1000000, 0));
    } else {
      Node167* node = mutable_node167(network, target);
      if (node != nullptr &&
          node->kind == NodeKind167::Endpoint &&
          node_degree167(*network, target) >= 1)
        node->kind = NodeKind167::Junction;
    }
    segment->to_node = target;
  }
  if (segment->kind == SegmentKind167::Ramp &&
      network->category != Category167::Highway &&
      network->category != Category167::Arterial &&
      network->category != Category167::Busway)
    segment->kind = SegmentKind167::Connector;
  if (segment->surface == Surface167::Rail &&
      network->category != Category167::Railway)
    segment->surface = Surface167::Asphalt;
  if (network->category == Category167::Railway &&
      segment->surface != Surface167::Rail)
    segment->surface = Surface167::Rail;
  if (network->category == Category167::Trail &&
      segment->speed_limit_milli_kmh >
          kMaxTrailSpeedMilliKmh167)
    segment->speed_limit_milli_kmh =
        kMaxTrailSpeedMilliKmh167;
  if (network->category == Category167::Pedestrian &&
      segment->speed_limit_milli_kmh >
          kMaxPedestrianSpeedMilliKmh167)
    segment->speed_limit_milli_kmh =
        kMaxPedestrianSpeedMilliKmh167;
  if (network->category == Category167::Railway)
    segment->grade_milli_permille = clamp167(
        segment->grade_milli_permille,
        -kMaxRailwayGradeMilliPermille167,
        kMaxRailwayGradeMilliPermille167);
  segment->length_milli_km = clamp167(segment->length_milli_km,
                                      1, kMaxLengthMilliKm167);
  segment->lane_count_milli =
      clamp167((segment->lane_count_milli + 500) / 1000 * 1000,
               kMinLaneCountMilli167, kMaxLaneCountMilli167);
  segment->width_milli_m = clamp167(segment->width_milli_m,
                                    kMinWidthMilliM167,
                                    kMaxWidthMilliM167);
  segment->speed_limit_milli_kmh =
      clamp167(segment->speed_limit_milli_kmh, 0,
               kMaxSpeedLimitMilliKmh167);
  segment->grade_milli_permille =
      clamp167(segment->grade_milli_permille,
               -kMaxGradeMilliPermille167,
               kMaxGradeMilliPermille167);
  segment->demand_milli_veh_hour =
      clamp167(segment->demand_milli_veh_hour, 0,
               kMaxSegmentMilliVehHour167);
  segment->capacity_milli_veh_hour =
      clamp167(segment->capacity_milli_veh_hour, 0,
               kMaxSegmentMilliVehHour167);
  if (segment->demand_milli_veh_hour >
      segment->capacity_milli_veh_hour)
    segment->capacity_milli_veh_hour =
        segment->demand_milli_veh_hour;
  const Node167* from = network->find_node(segment->from_node);
  const Node167* to = network->find_node(segment->to_node);
  if (from != nullptr && to != nullptr) {
    if (segment->kind == SegmentKind167::Bridge &&
        from->kind != NodeKind167::Bridge &&
        to->kind != NodeKind167::Bridge)
      segment->kind = SegmentKind167::Connector;
    if (segment->kind == SegmentKind167::Tunnel &&
        from->kind != NodeKind167::Tunnel &&
        from->kind != NodeKind167::Portal &&
        to->kind != NodeKind167::Tunnel &&
        to->kind != NodeKind167::Portal)
      segment->kind = SegmentKind167::Connector;
  }
  if (segment->speed_limit_milli_kmh > 0) {
    segment->travel_time_milli_s = clamp167(
        expected_travel_time167(*segment), 0,
        kMaxTravelTimeMilliS167);
  } else {
    segment->travel_time_milli_s = clamp167(
        segment->travel_time_milli_s, 0,
        kMaxTravelTimeMilliS167);
  }
}
// Placeholder connector segment between two nodes,
// authored clean for the network category (kind,
// surface, speed cap, travel time, demand under
// capacity, signature new in the network).
inline Segment167 placeholder_connector167(
    const Network167& network, const std::string& from,
    const std::string& to) {
  Surface167 surface = Surface167::Asphalt;
  std::int64_t speed_cap = kMaxSpeedLimitMilliKmh167;
  std::int64_t lanes = 2000;
  if (network.category == Category167::Railway)
    surface = Surface167::Rail;
  if (network.category == Category167::Trail) {
    surface = Surface167::Dirt;
    speed_cap = kMaxTrailSpeedMilliKmh167;
    lanes = 1000;
  }
  if (network.category == Category167::Pedestrian) {
    surface = Surface167::Boardwalk;
    speed_cap = kMaxPedestrianSpeedMilliKmh167;
    lanes = 1000;
  }
  const std::int64_t speed = clamp167(
      network.design_speed_milli_kmh, 5000, speed_cap);
  Segment167 segment = make_segment167(
      unique_segment_id167(network, "heal_connector"),
      "Heal connector", SegmentKind167::Connector, surface,
      from, to, 1000, lanes, lanes * 3500 / 1000, speed, 0,
      100000, 200000, 1000LL * 3600000 / speed);
  std::set<std::string> signatures;
  for (const Segment167* existing :
       distinct_segments167(network))
    signatures.insert(segment_signature167(*existing));
  while (signatures.find(segment_signature167(segment)) !=
         signatures.end()) {
    segment.length_milli_km += 1000;
    segment.travel_time_milli_s =
        segment.length_milli_km * 3600000 / speed;
  }
  return segment;
}
// Component representative node ids (first
// non-endpoint node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors167(
    const Network167& network) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node167* node : distinct_nodes167(network))
    node_ids.insert(node->id);
  for (const Segment167* segment :
       distinct_segments167(network)) {
    if (node_ids.find(segment->from_node) == node_ids.end() ||
        node_ids.find(segment->to_node) == node_ids.end())
      continue;
    adjacency[segment->from_node].push_back(segment->to_node);
    adjacency[segment->to_node].push_back(segment->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> visited;
  for (const Node167* node : distinct_nodes167(network)) {
    if (adjacency.find(node->id) == adjacency.end()) continue;
    if (!visited.insert(node->id).second) continue;
    std::vector<std::string> members;
    std::vector<std::string> stack;
    stack.push_back(node->id);
    while (!stack.empty()) {
      const std::string at = stack.back();
      stack.pop_back();
      members.push_back(at);
      for (const std::string& next : adjacency[at])
        if (visited.insert(next).second) stack.push_back(next);
    }
    std::string anchor = members.front();
    for (const std::string& member : members) {
      const Node167* member_node = network.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind167::Endpoint) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first167(State167* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err167("NullTarget", "heal_first");
  const std::vector<Diagnostic167> diagnostics =
      diagnostics167(*state);
  if (diagnostics.empty())
    return detail::err167("NoDiagnostic", "heal_first");
  const Diagnostic167 first = diagnostics.front();
  State167 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind167::CapacityExceeded: {
      if (first.entity == "networks") {
        candidate.capacity = std::min<std::size_t>(
            kMaxNetworks167, candidate.networks.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "segment") {
        Network167& network = candidate.networks[first.index];
        Segment167& segment =
            network.segments[first.sub_index];
        const std::int64_t was =
            segment.capacity_milli_veh_hour;
        detail::settle_segment167(&network, &segment);
        action = "raised placeholder "
                 "capacity_milli_veh_hour to " +
                 std::to_string(
                     segment.capacity_milli_veh_hour) +
                 " for segment " + segment.id + " in " +
                 network.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_network =
            std::min<std::size_t>(
                kMaxNodesPerNetwork167,
                candidate.networks[first.index].nodes.size());
        action = "raised authored max_nodes_per_network to " +
                 std::to_string(
                     candidate.max_nodes_per_network) +
                 " (disclosed placeholder)";
      } else if (first.reference == "segments") {
        candidate.max_segments_per_network =
            std::min<std::size_t>(
                kMaxSegmentsPerNetwork167,
                candidate.networks[first.index]
                    .segments.size());
        action = "raised authored max_segments_per_network "
                 "to " +
                 std::to_string(
                     candidate.max_segments_per_network) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length167(candidate.networks[first.index]);
        candidate.max_total_length_per_network =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_network to " +
            std::to_string(
                candidate.max_total_length_per_network) +
            " (disclosed placeholder)";
      } else {
        Network167& network = candidate.networks[first.index];
        const std::int64_t was =
            network.daily_capacity_milli_vehicles;
        detail::settle_network167(&network);
        action = "raised placeholder "
                 "daily_capacity_milli_vehicles to " +
                 std::to_string(
                     network.daily_capacity_milli_vehicles) +
                 " for " + network.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind167::DuplicateNetworkId: {
      action = "dropped duplicate network row " + first.subject +
               " (disclosed placeholder)";
      candidate.networks.erase(
          candidate.networks.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind167::EmptyNetworkName: {
      Network167& network = candidate.networks[first.index];
      network.name = "Unnamed road network";
      action = "authored placeholder network name for " +
               network.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind167::ParameterOutOfRange: {
      Network167& network = candidate.networks[first.index];
      if (first.entity == "network") {
        for (const detail::ParamDomain167& domain :
             detail::network_domains167(network)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::network_field167(&network, domain.field);
          const std::int64_t placeholder = detail::clamp167(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   network.id + " (was " +
                   std::to_string(domain.value) +
                   ", category window, flow balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_network167(&network);
      } else if (first.entity == "node") {
        Node167& node = network.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain167& domain :
             detail::node_domains167(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field167(&node, domain.field);
          const std::int64_t placeholder = detail::clamp167(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + network.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
      } else {
        Segment167& segment =
            network.segments[first.sub_index];
        const std::string field =
            first.reference.substr(segment.id.size() + 1);
        for (const detail::ParamDomain167& domain :
             detail::segment_domains167(segment)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::segment_field167(&segment, domain.field);
          const std::int64_t placeholder = detail::clamp167(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for segment " + segment.id + " in " +
                   network.id + " (was " +
                   std::to_string(domain.value) +
                   ", travel time settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_segment167(&network, &segment);
      }
      break;
    }
    case DiagnosticKind167::CategoryConflict: {
      Network167& network = candidate.networks[first.index];
      const CategoryRange167 range =
          category_range167(network.category);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp167(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("service_area_milli_km2",
          &network.service_area_milli_km2, range.area_lo,
          range.area_hi);
      fix("design_speed_milli_kmh",
          &network.design_speed_milli_kmh, range.speed_lo,
          range.speed_hi);
      fix("paved_share_milli_permille",
          &network.paved_share_milli_permille, range.paved_lo,
          range.paved_hi);
      fix("base_elevation_milli_m",
          &network.base_elevation_milli_m, range.elevation_lo,
          range.elevation_hi);
      fix("temperature_milli_c", &network.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_network167(&network);
      action = "authored placeholder " + fixes + " for " +
               network.id + " category " +
               category_name167(network.category) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind167::DuplicateNodeId: {
      Network167& network = candidate.networks[first.index];
      action = "dropped duplicate node row " +
               network.nodes[first.sub_index].id + " in " +
               network.id + " (disclosed placeholder)";
      network.nodes.erase(network.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind167::DuplicateSegment: {
      Network167& network = candidate.networks[first.index];
      Segment167& segment = network.segments[first.sub_index];
      if (first.reference == segment.id + ":id") {
        action = "dropped duplicate segment row " + segment.id +
                 " in " + network.id +
                 " (disclosed placeholder)";
        network.segments.erase(network.segments.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // network, travel time settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < network.segments.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::segment_signature167(
                network.segments[s]));
        const std::int64_t was = segment.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm167; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Segment167 probe = segment;
          if (up <= kMaxLengthMilliKm167) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::segment_signature167(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::segment_signature167(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        segment.length_milli_km = placeholder;
        detail::settle_segment167(&network, &segment);
        action = "authored placeholder length_milli_km " +
                 std::to_string(segment.length_milli_km) +
                 " for segment " + segment.id + " in " +
                 network.id + " (was " + std::to_string(was) +
                 ", travel time settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind167::TopologyConflict:
    case DiagnosticKind167::TravelTimeConflict: {
      Network167& network = candidate.networks[first.index];
      if (first.entity == "node") {
        Node167& node = network.nodes[first.sub_index];
        const NodeKind167 was = node.kind;
        node.kind = was == NodeKind167::Endpoint
                        ? NodeKind167::Junction
                        : NodeKind167::Endpoint;
        action = "authored placeholder kind " +
                 std::string(node_kind_name167(node.kind)) +
                 " for node " + node.id + " in " + network.id +
                 " (was " + node_kind_name167(was) +
                 ", disclosed placeholder)";
      } else {
        Segment167& segment =
            network.segments[first.sub_index];
        detail::settle_segment167(&network, &segment);
        action = "authored placeholder kind/surface/"
                 "speed/grade/lane/travel-time settlement "
                 "for segment " +
                 segment.id + " in " + network.id + " (kind " +
                 segment_kind_name167(segment.kind) +
                 ", surface " +
                 surface_name167(segment.surface) +
                 ", travel_time_milli_s " +
                 std::to_string(segment.travel_time_milli_s) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind167::FlowImbalance: {
      Network167& network = candidate.networks[first.index];
      const std::int64_t was_exit =
          network.exit_flow_milli_veh_day;
      detail::rebalance_flow167(&network);
      action = "rebalanced placeholder "
               "exit_flow_milli_veh_day to " +
               std::to_string(network.exit_flow_milli_veh_day) +
               " for " + network.id + " (was " +
               std::to_string(was_exit) +
               ", entry equals exit plus internal sink, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind167::DanglingEndpoint: {
      Network167& network = candidate.networks[first.index];
      Segment167& segment = network.segments[first.sub_index];
      const std::string was_from = segment.from_node;
      const std::string was_to = segment.to_node;
      const auto repoint = [&network](std::string* endpoint,
                                      const std::string& other) {
        if (network.find_node(*endpoint) != nullptr) return;
        std::string target =
            detail::anchor_node167(network, other);
        if (target.empty() || target == *endpoint) {
          // Author the missing node as a placeholder
          // endpoint (degree one once attached).
          network.nodes.push_back(make_node167(
              *endpoint, *endpoint, NodeKind167::Endpoint, 0, 0,
              100000, 1000000, 0));
          return;
        }
        *endpoint = target;
      };
      repoint(&segment.from_node, segment.to_node);
      repoint(&segment.to_node, segment.from_node);
      detail::settle_segment167(&network, &segment);
      action = "repointed placeholder endpoints of segment " +
               segment.id + " in " + network.id + " from " +
               was_from + "->" + was_to + " to " +
               segment.from_node + "->" + segment.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind167::IsolatedNode: {
      Network167& network = candidate.networks[first.index];
      Node167& node = network.nodes[first.sub_index];
      std::string target =
          detail::anchor_node167(network, node.id);
      if (target.empty()) {
        for (const Node167* other : distinct_nodes167(network))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id167(network,
                                           "heal_endpoint");
        network.nodes.push_back(make_node167(
            target, "Heal endpoint", NodeKind167::Endpoint, 0,
            0, 100000, 1000000, 0));
      }
      const Segment167 connector =
          detail::placeholder_connector167(network, node.id,
                                           target);
      network.segments.push_back(connector);
      std::string rekind;
      if (node.kind == NodeKind167::Junction) {
        node.kind = NodeKind167::Endpoint;
        rekind = ", node rekinded junction to endpoint";
      }
      Node167* target_node =
          detail::mutable_node167(&network, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind167::Endpoint &&
          node_degree167(network, target) > 1) {
        target_node->kind = NodeKind167::Junction;
        rekind += ", target rekinded endpoint to junction";
      }
      action = "authored placeholder connector segment " +
               connector.id + " from isolated node " + node.id +
               " to " + target + " in " + network.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind167::DisconnectedComponent: {
      Network167& network = candidate.networks[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors167(network);
      const Segment167 connector =
          detail::placeholder_connector167(network, anchors[0],
                                           anchors[1]);
      network.segments.push_back(connector);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node167* anchor =
            detail::mutable_node167(&network, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind167::Endpoint &&
            node_degree167(network, anchors[a]) > 1) {
          anchor->kind = NodeKind167::Junction;
          rekind += ", " + anchors[a] +
                    " rekinded endpoint to junction";
        }
      }
      action = "authored placeholder connector segment " +
               connector.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               network.id + rekind +
               " (disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state167(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count167(candidate) >= diagnostics.size())
    return detail::err167(
        "HealNotReducing",
        std::string(diagnostic_kind_name167(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name167(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_pathfinding167() {
  return detail::err167(
      "RuntimePathfindingRefused",
      "authored_only=true:runtime_pathfinding=NOT_DONE");
}
inline std::string claim_traffic_simulation167() {
  return detail::err167(
      "TrafficSimulationRefused",
      "authored_only=true:traffic_simulation=NOT_DONE");
}
inline std::string claim_persistence167() {
  return detail::err167("PersistenceRefused",
                        "serialize167=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window167() {
  return detail::err167("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe167(const State167& state) {
  const Summary167 summary = summary167(state);
  return "Road167 networks=" +
         std::to_string(summary.network_count) + " distinct=" +
         std::to_string(summary.distinct_network_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " segments=" + std::to_string(summary.segment_count) +
         " total_daily_demand_milli_vehicles=" +
         std::to_string(
             summary.total_daily_demand_milli_vehicles) +
         " mean_daily_demand_milli_vehicles=" +
         std::to_string(
             summary.mean_daily_demand_milli_vehicles) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_pathfinding=NOT_DONE "
         "traffic_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Vehicle panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe167 {
  bool drawn = false;
  std::string title;
  std::vector<NetworkRow167> network_rows;
  std::vector<SegmentRow167> segment_rows;
  std::vector<Diagnostic167> diagnostics;
  Summary167 summary;
  std::size_t network_count = 0;
  std::size_t node_count = 0;
  std::size_t segment_count = 0;
  std::int64_t total_daily_demand_milli_vehicles = 0;
  std::int64_t mean_daily_demand_milli_vehicles = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult167 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t segment_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t network_rows_shown = 0;
  std::size_t segment_rows_shown = 0;
};

namespace detail {
inline void apply_edit167(State167* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text167(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_network_id167(
    const State167& state, const std::string& base) {
  if (state.find_network(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_network(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note167(
    const NetworkEvaluation167& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateNetworkId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult167 render_section167(
    State167* state, Probe167* probe = nullptr) {
  SectionResult167 result;
  Probe167 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe167();
  if (state == nullptr) {
    result.error = detail::err167("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Road networks / nodes & segments (167)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Road networks / nodes & segments (167)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Vehicle below vehicle64/vehicle163; "
      "authored_only, runtime pathfinding NOT_DONE, "
      "traffic simulation NOT_DONE, real window "
      "NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##167"))
    detail::apply_edit167(
        state, load_demo167(state),
        "loaded authored demo (11 network rows, 10 "
        "distinct, 60 nodes, 50 segments, 6 named "
        "diagnostics; authored data only, nothing is "
        "routed or simulated)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##167"))
    detail::apply_edit167(state, clear167(state),
                          "cleared to no road-network "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##167")) {
    std::string healed;
    const std::string error = heal_first167(state, &healed);
    detail::apply_edit167(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Highway##167")) {
    const std::string id =
        detail::unique_network_id167(*state, "highway");
    Network167 network = make_network167(
        id, id, Category167::Highway, 500000, 20000000, 100000,
        80000000, 160000000, 90000000, 80000000, 10000000,
        950000, 12000);
    network.nodes.push_back(make_node167(
        "west_endpoint", "West endpoint", NodeKind167::Endpoint,
        -12000000, 0, 100000, 1000000, 0));
    network.nodes.push_back(make_node167(
        "central_junction", "Central junction",
        NodeKind167::Junction, 0, 0, 100000, 2000000, 60000));
    network.nodes.push_back(make_node167(
        "east_endpoint", "East endpoint", NodeKind167::Endpoint,
        10000000, 0, 100000, 1000000, 0));
    network.segments.push_back(make_segment167(
        "west_mainline", "West mainline",
        SegmentKind167::Mainline, Surface167::Asphalt,
        "west_endpoint", "central_junction", 12000, 4000,
        14000, 100000, 0, 1500000, 3000000,
        12000LL * 3600000 / 100000));
    network.segments.push_back(make_segment167(
        "east_mainline", "East mainline",
        SegmentKind167::Mainline, Surface167::Asphalt,
        "central_junction", "east_endpoint", 10000, 4000,
        14000, 100000, 0, 1500000, 3000000,
        10000LL * 3600000 / 100000));
    detail::apply_edit167(
        state, add_network167(state, network),
        "added highway network " + id +
            " (west/central/east nodes, two mainline "
            "segments)");
  }

  const std::vector<NetworkRow167> network_rows =
      network_rows167(*state);
  const std::vector<SegmentRow167> segment_rows =
      segment_rows167(*state);
  const std::vector<Diagnostic167> diagnostics =
      diagnostics167(*state);
  const Summary167 summary = summary167(*state);
  probe->network_rows = network_rows;
  probe->segment_rows = segment_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->network_count = summary.network_count;
  probe->node_count = summary.node_count;
  probe->segment_count = summary.segment_count;
  probe->total_daily_demand_milli_vehicles =
      summary.total_daily_demand_milli_vehicles;
  probe->mean_daily_demand_milli_vehicles =
      summary.mean_daily_demand_milli_vehicles;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu road-network definitions (%zu distinct, known "
      "total daily demand %lld milli vehicles, mean daily "
      "demand %lld, total service area %lld milli km2, "
      "total length %lld milli km, mean temperature %lld "
      "milli C, mean connectivity %lld permille, %zu "
      "withheld), %zu nodes, %zu segments, capacity %zu, "
      "%zu diagnostics (%zu network, %zu node, %zu "
      "segment, %zu capacity), summary %s",
      summary.network_count, summary.distinct_network_count,
      static_cast<long long>(
          summary.total_daily_demand_milli_vehicles),
      static_cast<long long>(
          summary.mean_daily_demand_milli_vehicles),
      static_cast<long long>(summary.total_service_area_milli_km2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_network_count, summary.node_count,
      summary.segment_count, state->capacity,
      summary.diagnostic_count, summary.network_diag_count,
      summary.node_diag_count, summary.segment_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored network row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->networks.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->networks.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##road167_connectivity", ImVec2(0.0f, canvas_h),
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
                    "network (category, service area, design "
                    "speed)");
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
      for (std::size_t i = 0; i < state->networks.size(); ++i) {
        const Network167& network = state->networks[i];
        const bool duplicate = !seen.insert(network.id).second;
        const NetworkEvaluation167 evaluation =
            evaluate_network167(*state, network.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, speed %lld)",
            network.id.c_str(),
            category_name167(network.category),
            static_cast<long long>(
                network.service_area_milli_km2),
            static_cast<long long>(
                network.design_speed_milli_kmh));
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
              static_cast<int>(network.category);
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
              detail::withheld_note167(evaluation, duplicate);
        } else {
          note_text =
              std::to_string(evaluation.connectivity_permille) +
              " permille, demand ratio " +
              std::to_string(evaluation.demand_ratio_permille) +
              ", health " +
              std::to_string(evaluation.health_permille) + ", " +
              std::to_string(evaluation.segment_count) +
              " segments, " +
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
        "networks are grey and named, nothing is routed.");
  }

  // Segment strips: one block per distinct segment,
  // width by length, coloured by kind. Withheld
  // networks are grey and named.
  if (!state->networks.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->networks.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##road167_segments", ImVec2(0.0f, canvas_h), true,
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
                    "network (nodes, segments, components)");
      draw->AddText(ImVec2(plot_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "segment blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->networks.size(); ++i) {
        const Network167& network = state->networks[i];
        const bool duplicate = !seen.insert(network.id).second;
        const NetworkEvaluation167 evaluation =
            evaluate_network167(*state, network.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu segments, %zu components)",
            network.id.c_str(), evaluation.node_count,
            evaluation.segment_count, evaluation.component_count);
        draw->AddText(ImVec2(origin.x + 4.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), label);
        const ImVec2 plot_min(plot_x, y + 4.0f);
        const ImVec2 plot_max(plot_x + plot_w, y + strip_h - 6.0f);
        draw->AddRectFilled(plot_min, plot_max,
                            IM_COL32(42, 45, 56, 255));
        if (!duplicate && !evaluation.withheld &&
            evaluation.total_length_milli_km > 0) {
          float cursor = plot_x;
          for (const Segment167* segment :
               distinct_segments167(network)) {
            const float block_w =
                plot_w *
                static_cast<float>(segment->length_milli_km) /
                static_cast<float>(
                    evaluation.total_length_milli_km);
            const int color_index =
                static_cast<int>(segment->kind);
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
                            segment->id.c_str());
            cursor += block_w;
          }
        }
        draw->AddRect(plot_min, plot_max,
                      IM_COL32(20, 22, 28, 255), 0.0f, 0, 1.0f);
        std::string note_text;
        if (duplicate || evaluation.withheld) {
          note_text =
              detail::withheld_note167(evaluation, duplicate);
        } else {
          note_text = std::to_string(evaluation.segment_count) +
                      " segments, total length " +
                      std::to_string(
                          evaluation.total_length_milli_km) +
                      " milli km";
        }
        char note[512];
        std::snprintf(note, sizeof(note), "%s", note_text.c_str());
        draw->AddText(ImVec2(plot_max.x + 8.0f, y + 7.0f),
                      IM_COL32(215, 218, 226, 255), note);
        ++result.segment_strips_shown;
      }
    }
    ImGui::EndChild();
    ImGui::TextDisabled(
        "Segment strips: authored segments only (mainline "
        "orange, ramp yellow, connector blue, bridge grey, "
        "tunnel purple, spur red); withheld networks are "
        "grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic167& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!network_rows.empty() &&
      ImGui::BeginTable("##road167_networks_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Network",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Category",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / speed",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Nodes / segments",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const NetworkRow167& row : network_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.network_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.category.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli km2, %lld milli km/h",
                  static_cast<long long>(
                      row.service_area_milli_km2),
                  static_cast<long long>(
                      row.design_speed_milli_kmh));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli vehicles",
          static_cast<long long>(
              row.daily_demand_milli_vehicles));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.segment_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text167(row.status);
      ++result.network_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!segment_rows.empty() &&
      ImGui::BeginTable("##road167_segments_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Network",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Segment",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / surface",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Speed / demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const SegmentRow167& row : segment_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.network_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.segment_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.surface.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km/h / %lld milli veh/h",
          static_cast<long long>(row.speed_limit_milli_kmh),
          static_cast<long long>(row.demand_milli_veh_hour));
      ImGui::TableSetColumnIndex(6);
      detail::status_text167(row.status);
      ++result.segment_rows_shown;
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
  probe->footer = describe167(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::road167
