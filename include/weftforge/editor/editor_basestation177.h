#pragma once

// Shuttleforge editor, 177th cut B group
// (2026-12-27): editor base station / communications
// upgrade (base-station network definitions, node table with
// authored traffic-class definitions, radio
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
// section and the airport176 airport section), not a new panel: base stations
// carry what the ecology / agriculture
// / fisheries / mining / logistics / port
// sections author, so the base-station definitions
// live beside
// them. Registry stays 68, the editor i18n
// table stays 114 entries and the CJK atlas
// merge stays 359 (English section copy, ripple
// zero asserted in tests). editor_app.cpp
// unchanged.
//
// What this adds over ecology65 / ecology165
// (which author species, zones and biomes,
// never a base station; no node table, no traffic-class
// definition, no radio link and no
// traffic balance exists in the editor):
//   - basestation definitions: id / name / kind
//     (macro, micro, pico,
//     iot_gateway, emergency, mesh_relay, femto
//     or satellite_ground) with authored parameters in
//     stated legal domains, all integer
//     milli-units -- coverage span in
//     milli km [100, 1000000], site area
//     in milli m2 [1, 400000000000],
//     backup power in milli kW [0, 300000],
//     daily traffic demand and authored daily backhaul
//     capacity in milli GB [0, 2000000000000],
//     traffic inbound / traffic outbound /
//     traffic losses in milli GB per day
//     [0, 2000000000000], uptime share
//     in milli permille [0, 1000000] and ambient
//     temperature in milli deg C [-10000,
//     60000]. A parameter outside its legal
//     domain is a ParameterOutOfRange
//     diagnostic, never clamped silently; an
//     edit that would author one is refused by
//     name. The basestation kind must also agree with
//     the numbers that define it (each kind
//     states a legal site-area / backup_power
//     / uptime-share / coverage-span /
//     temperature window, see
//     basestation_kind_range177: an emergency
//     authors coverage span at least 10000 milli km
//     (10 km) and backup power at least
//     30000 milli kW, a pico coverage span at
//     most 35000 milli km (35 km urban
//     window) and at least ten percent uptime
//     share, a satellite_ground ambient at most
//     5 deg C, a macro coverage span at
//     least 110000 milli km (110 km)), else
//     BasestationKindConflict. Authored traffic must
//     conserve exactly: traffic inbound equals
//     traffic outbound plus traffic losses, else
//     TrafficImbalance; authored daily traffic
//     demand over the authored daily backhaul
//     capacity is CapacityExceeded;
//   - a node table per basestation: node id, name,
//     kind (baseband_unit / cooling_unit / antenna_array /
//     rf_unit / power_unit / backhaul_gateway /
//     subscriber_cluster / edge_cache), authored
//     coordinates x / y in milli m
//     [-20000000000, 20000000000], spectrum_share
//     in milli permille [100, 1000000], flow
//     capacity in milli GB/day [0, 1000000000],
//     signed net traffic flow in milli GB/day
//     [-1000000000, 1000000000] (positive =
//     backhaul_gateway supply or edge_cache release,
//     negative = subscriber_cluster draw or edge_cache
//     filling), stored content and cache capacity
//     in milli GB [0, 1000000000000], and an
//     authored traffic-class definition: traffic (empty /
//     best_effort / priority / realtime / buffered / encrypted
//     / bulk_transfer / signaling), service stage in
//     milli stages [0, 5000] (1000 arrived, 2000
//     unloading, 3000 stored, 4000 loading, 5000
//     departed), throughput need in milli
//     t/day [0, 20000], cooling need in milli
//     hours/day [0, 24000] and a temperature
//     window temp_min / temp_max in milli deg C
//     [-10000, 60000]. Only a edge_cache authors a
//     non-empty traffic (with stage at least 1000
//     and positive service / cooling need); every
//     other node authors empty with zero stage
//     and needs, else TopologyConflict. A traffic
//     node whose spectrum_share is below twenty
//     milli permille per milli GB/day of service
//     need is CongestionRisk; stored content above
//     900 permille of cache capacity
//     (priority traffic and mesh_relay basestations
//     exempt) is BufferSaturationRisk; an inverted temperature
//     window, or basestation ambient temperature
//     outside the traffic window, is
//     TemperatureConflict. Duplicate node ids
//     are named; a node no link touches is
//     IsolatedNode; a cooling_unit with degree
//     above one or a baseband_unit with degree below
//     two is TopologyConflict. Net traffic flow must
//     agree with the node kind (a backhaul_gateway
//     never authors negative net traffic flow, a
//     subscriber_cluster never positive, baseband_unit /
//     cooling_unit / antenna_array / rf_unit /
//     power_unit author exactly zero, a
//     edge_cache may fill or release), else
//     TopologyConflict; net traffic flow beyond the
//     authored throughput capacity is
//     CapacityExceeded. Only a edge_cache may
//     author stored content or cache capacity,
//     stored content over cache capacity is
//     CapacityExceeded, and a edge_cache flowing
//     with no cache capacity is
//     TopologyConflict;
//   - a radio link table per basestation:
//     link id, name, kind (backhaul_link /
//     feeder_link / connector / access_link /
//     power_link / radio_link), carrier
//     (low_band / mid_band / high_band /
//     mmwave_band / mesh_band / iot_band), from /
//     to node references and milli parameters
//     with stated legal domains -- length in
//     milli km [1, 10000000], hop count in
//     milli hops [1000, 20000], channel width
//     in milli MHz [1000, 200000], coverage radius
//     in milli km [0, 1000000], packet_packet loss share
//     in milli permille [0, 200000], flow and
//     throughput capacity in milli GB/day
//     [0, 1000000000] and authored packet_loss in
//     milli GB/day [0, 1000000000]. A from / to
//     naming no node in the basestation is
//     DanglingNode; duplicate link ids and
//     duplicate link signatures (same
//     unordered nodes, kind, carrier and
//     parameters) are named; kind / carrier /
//     basestation-kind contradictions (a feeder_link
//     outside a micro / pico / iot_gateway
//     / femto basestation, an mesh_band outside
//     a mesh_relay / pico / iot_gateway basestation
//     or a non-express carrier inside a mesh_relay,
//     an emergency link coverage over 30000 or a
//     satellite_ground link over 10000 milli km, a
//     mesh_relay packet_packet loss share over 40000 milli
//     permille, a fractional hop count, a
//     self-loop, a coverage radius under the
//     coverage span, a access_link
//     touching no antenna_array node, a power_link
//     touching no rf_unit or power_unit node)
//     are TopologyConflict; authored packet_loss
//     that disagrees with flow times packet_loss
//     share beyond ten percent plus 1000 milli
//     t/day is PacketLossConflict; a link traffic flow
//     over its authored throughput capacity is
//     CapacityExceeded; a basestation whose touched
//     nodes split into more than one connected
//     component is DisconnectedComponent (one
//     diagnostic per basestation);
//   - pure-function basestation summary: node and
//     link totals, component count,
//     backhaul_gateway / subscriber_cluster / edge_cache node
//     counts, total signed net traffic flow, total
//     stored content and cache capacity, storage
//     fill in permille, mean service stage and
//     mean cooling need over cache nodes, total
//     stock throughput need, total link length,
//     mean coverage radius, total link traffic flow
//     and throughput capacity, traffic balance residual,
//     demand ratio in permille (daily traffic
//     demand over authored daily backhaul
//     capacity), distinct node-kind /
//     link-kind / carrier counts and a
//     connectivity index in permille (link
//     richness plus node-kind, link-kind and
//     carrier breadth, capped, divided by the
//     component count), plus a health figure
//     (connectivity minus half the demand ratio,
//     capped), withheld by name under a
//     diagnostic that makes the figure
//     untrustworthy, never guessed. An empty
//     name does not withhold a figure. This is
//     authored-data arithmetic, not an communications or
//     traffic simulation;
//   - diagnostics, not structural invalidity
//     (quest153 / dialogue154 / inventory155 /
//     skill156 / encounter157 / shop158 /
//     craft159 / loot160 / buff161 / weather162
//     / vehicle163 / building164 / ecology165 /
//     water166 / road167 / power168 paradigm),
//     16 kinds: duplicate basestation id, empty basestation
//     name, parameter out of range, basestation-kind
//     conflict, duplicate node id, duplicate
//     link, topology conflict, packet_loss
//     conflict, traffic imbalance, dangling node,
//     isolated node, disconnected component,
//     authored capacity exceeded (basestation rows,
//     nodes per basestation, links per basestation, total
//     length per basestation, link traffic flow, daily
//     traffic demand, node net traffic flow,
//     stored content),
//     congestion risk, buffer_saturation and temperature
//     conflict. Each is named and can be healed
//     one at a time, strictly reducing the
//     count, until summary ok; placeholder heals
//     are disclosed in the healed link;
//   - every edit transactional: the candidate
//     is validated whole and refused by name if
//     it would create a diagnostic that was not
//     there before; a refusal leaves the state
//     byte-identical (serialize177).
//     Pre-existing diagnostics never block
//     unrelated edits or heals; basestation kind and
//     every basestation parameter are authored
//     atomically, a node kind, traffic-class definition
//     and parameters are authored atomically and
//     a link kind, carrier, nodes and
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
// Honest limits: runtime radio / network simulation
// NOT_DONE (nothing here moves a traffic, advances
// a service stage or touches a solver),
// traffic simulation NOT_DONE (no traffic
// moves over time, no edge cache fills or
// releases, no spectrum_share changes; definitions
// are authored data and pure functions only, and
// ecology65 applied_to_scene stays false),
// persistence NOT_DONE (serialize177 is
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

namespace wf::editor::basestation177 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInEcologyPanel = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kRuntimeRadioSimulationDone = false;
inline constexpr bool kTrafficSimulationDone = false;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kAuthoredBasestationOnly = true;
inline constexpr std::size_t kAppPanelCount177 = 68;
inline constexpr std::size_t kI18nEntryCount177 = 114;
inline constexpr std::size_t kCjkMergeCount177 = 359;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxBasestations177 = 256;
inline constexpr std::size_t kMaxNodesPerBasestation177 = 1024;
inline constexpr std::size_t kMaxLinksPerBasestation177 = 2048;
inline constexpr std::size_t kMaxIdLength177 = 64;
inline constexpr std::size_t kMaxNodeIdLength177 = 48;
inline constexpr std::size_t kMaxNameLength177 = 128;
// Legal parameter domains (diagnosed, see header).
inline constexpr std::int64_t kMinCoverageSpanMilliKm177 = 100;
inline constexpr std::int64_t kMaxCoverageSpanMilliKm177 =
    1000000;
inline constexpr std::int64_t kMaxSiteAreaMilliM2177 =
    400000000000LL;
inline constexpr std::int64_t kMaxBackupPowerMilliKw177 = 300000;
inline constexpr std::int64_t kMaxDailyTrafficMilliGb177 =
    2000000000000LL;
inline constexpr std::int64_t kMaxTrafficMilliGbDay177 =
    2000000000000LL;
inline constexpr std::int64_t kMaxUptimeShareMilliPermille177 =
    1000000;
inline constexpr std::int64_t kMinTemperatureMilliC177 =
    -10000;
inline constexpr std::int64_t kMaxTemperatureMilliC177 = 60000;
inline constexpr std::int64_t kMaxCoordinateMilliM177 =
    20000000000LL;
inline constexpr std::int64_t kMaxNodeLineCapacityMilliGbDay177 =
    1000000000;
inline constexpr std::int64_t kMaxNetTrafficFlowMilliGbDay177 =
    1000000000;
inline constexpr std::int64_t kMaxLengthMilliKm177 = 10000000;
inline constexpr std::int64_t kMinHopCountMilli177 = 1000;
inline constexpr std::int64_t kMaxHopCountMilli177 = 20000;
inline constexpr std::int64_t kMinChannelWidthMilliMhz177 = 1000;
inline constexpr std::int64_t kMaxChannelWidthMilliMhz177 = 200000;
inline constexpr std::int64_t kMaxCoverageRadiusMilliDm177 =
    1000000;
inline constexpr std::int64_t kMaxPacketLossShareMilliPermille177 = 200000;
inline constexpr std::int64_t kMaxLinkHaulMilliGbDay177 =
    1000000000;
inline constexpr std::int64_t kMaxPacketLossMilliGbDay177 = 1000000000;
inline constexpr std::int64_t
    kMaxStoredContentMilliGb177 = 1000000000000LL;
inline constexpr std::int64_t kMaxEmergencyCoverageRadiusMilliDm177 = 30000;
inline constexpr std::int64_t kMaxSatelliteGroundCoverageRadiusMilliDm177 =
    10000;
inline constexpr std::int64_t kMaxMeshRelayPacketLossShareMilliPermille177 =
    40000;
inline constexpr std::int64_t kMinSpectrumShareMilliPermille177 = 100;
inline constexpr std::int64_t kMaxSpectrumShareMilliPermille177 =
    1000000;
inline constexpr std::int64_t kMaxServiceStageMilli177 = 5000;
inline constexpr std::int64_t kMaxThroughputNeedMilliGbDay177 = 20000;
inline constexpr std::int64_t kMaxCoolingNeedMilliHoursDay177 = 24000;
// Low-grade threshold: spectrum share (milli
// permille) below this factor times the traffic
// throughput need (milli GB/day) is CongestionRisk.
inline constexpr std::int64_t kCongestionPerThroughputNeed177 = 20;
inline constexpr std::int64_t
    kBufferSaturationStoragePermille177 = 900;

enum class BasestationKind177 {
  Macro,
  Micro,
  Pico,
  IotGateway,
  Emergency,
  MeshRelay,
  Femto,
  SatelliteGround,
};

inline const char* basestation_kind_name177(BasestationKind177 basestation_kind) {
  switch (basestation_kind) {
    case BasestationKind177::Macro: return "macro";
    case BasestationKind177::Micro: return "micro";
    case BasestationKind177::Pico: return "pico";
    case BasestationKind177::IotGateway: return "iot_gateway";
    case BasestationKind177::Emergency: return "emergency";
    case BasestationKind177::MeshRelay: return "mesh_relay";
    case BasestationKind177::Femto: return "femto";
    case BasestationKind177::SatelliteGround: return "satellite_ground";
  }
  return "macro";
}

// Window that defines a basestation_kind. A basestation
// authored outside its window is a
// BasestationKindConflict; heal clamps every broken
// field back into the window (disclosed).
struct BasestationKindRange177 {
  std::int64_t area_lo;
  std::int64_t area_hi;
  std::int64_t backup_power_lo;
  std::int64_t backup_power_hi;
  std::int64_t uptime_window_lo;
  std::int64_t uptime_window_hi;
  std::int64_t length_lo;
  std::int64_t length_hi;
  std::int64_t temperature_lo;
  std::int64_t temperature_hi;
};

inline BasestationKindRange177 basestation_kind_range177(
    BasestationKind177 basestation_kind) {
  switch (basestation_kind) {
    case BasestationKind177::Macro:
      return {100000, 500000000, 20000, 120000, 0, 1000000,
              110000, 1000000, -10000, 50000};
    case BasestationKind177::Micro:
      return {10000, 100000000, 45000, 150000, 0, 1000000,
              100, 30000, -10000, 50000};
    case BasestationKind177::Pico:
      return {1, 10000000, 0, 100000, 100000, 1000000, 100,
              35000, 5000, 40000};
    case BasestationKind177::IotGateway:
      return {1, 1000000, 20000, 120000, 0, 1000000, 100,
              10000, -10000, 50000};
    case BasestationKind177::Emergency:
      return {1, 100000000, 30000, 150000, 0, 1000000, 10000,
              30000, -10000, 50000};
    case BasestationKind177::MeshRelay:
      return {10000, 500000000, 0, 300000, 0, 1000000, 100000,
              1000000, -10000, 50000};
    case BasestationKind177::Femto:
      return {1, 10000000, 30000, 150000, 0, 1000000, 100,
              35000, -5000, 45000};
    case BasestationKind177::SatelliteGround:
      return {1, 100000000, 60000, 250000, 0, 1000000, 100,
              10000, -10000, 5000};
  }
  return {10000, 100000000, 45000, 150000, 0, 1000000, 100,
          30000, -10000, 50000};
}

enum class NodeKind177 {
  BasebandUnit,
  CoolingUnit,
  AntennaArray,
  RfUnit,
  PowerUnit,
  BackhaulGateway,
  SubscriberCluster,
  EdgeCache,
};

inline const char* node_kind_name177(NodeKind177 kind) {
  switch (kind) {
    case NodeKind177::BasebandUnit: return "baseband_unit";
    case NodeKind177::CoolingUnit: return "cooling_unit";
    case NodeKind177::AntennaArray:
      return "antenna_array";
    case NodeKind177::RfUnit: return "rf_unit";
    case NodeKind177::PowerUnit: return "power_unit";
    case NodeKind177::BackhaulGateway: return "backhaul_gateway";
    case NodeKind177::SubscriberCluster: return "subscriber_cluster";
    case NodeKind177::EdgeCache: return "edge_cache";
  }
  return "baseband_unit";
}

enum class LinkKind177 {
  BackhaulLink,
  FeederLink,
  Connector,
  AccessLink,
  PowerLink,
  RadioLink,
};

inline const char* link_kind_name177(LinkKind177 kind) {
  switch (kind) {
    case LinkKind177::BackhaulLink: return "backhaul_link";
    case LinkKind177::FeederLink: return "feeder_link";
    case LinkKind177::Connector: return "connector";
    case LinkKind177::AccessLink:
      return "access_link";
    case LinkKind177::PowerLink:
      return "power_link";
    case LinkKind177::RadioLink: return "radio_link";
  }
  return "backhaul_link";
}

enum class Carrier177 {
  LowBand,
  MidBand,
  HighBand,
  MmwaveBand,
  MeshBand,
  IotBand,
};

inline const char* carrier_name177(Carrier177 carrier) {
  switch (carrier) {
    case Carrier177::LowBand: return "low_band";
    case Carrier177::MidBand: return "mid_band";
    case Carrier177::HighBand: return "high_band";
    case Carrier177::MmwaveBand: return "mmwave_band";
    case Carrier177::MeshBand: return "mesh_band";
    case Carrier177::IotBand: return "iot_band";
  }
  return "low_band";
}

enum class Traffic177 {
  Empty,
  BestEffort,
  Priority,
  Realtime,
  Buffered,
  EncryptedTraffic,
  BulkTransfer,
  Signaling,
};

inline const char* traffic_name177(Traffic177 traffic) {
  switch (traffic) {
    case Traffic177::Empty: return "empty";
    case Traffic177::BestEffort: return "best_effort";
    case Traffic177::Priority: return "priority";
    case Traffic177::Realtime: return "realtime";
    case Traffic177::Buffered: return "buffered";
    case Traffic177::EncryptedTraffic: return "encrypted";
    case Traffic177::BulkTransfer: return "bulk_transfer";
    case Traffic177::Signaling: return "signaling";
  }
  return "empty";
}

enum class DiagnosticKind177 {
  DuplicateBasestationId,
  EmptyBasestationName,
  ParameterOutOfRange,
  BasestationKindConflict,
  DuplicateNodeId,
  DuplicateLink,
  TopologyConflict,
  PacketLossConflict,
  TrafficImbalance,
  DanglingNode,
  IsolatedNode,
  DisconnectedComponent,
  CapacityExceeded,
  CongestionRisk,
  BufferSaturationRisk,
  TemperatureConflict,
};

inline const char* diagnostic_kind_name177(
    DiagnosticKind177 kind) {
  switch (kind) {
    case DiagnosticKind177::DuplicateBasestationId:
      return "DuplicateBasestationId";
    case DiagnosticKind177::EmptyBasestationName:
      return "EmptyBasestationName";
    case DiagnosticKind177::ParameterOutOfRange:
      return "ParameterOutOfRange";
    case DiagnosticKind177::BasestationKindConflict:
      return "BasestationKindConflict";
    case DiagnosticKind177::DuplicateNodeId:
      return "DuplicateNodeId";
    case DiagnosticKind177::DuplicateLink:
      return "DuplicateLink";
    case DiagnosticKind177::TopologyConflict:
      return "TopologyConflict";
    case DiagnosticKind177::PacketLossConflict:
      return "PacketLossConflict";
    case DiagnosticKind177::TrafficImbalance:
      return "TrafficImbalance";
    case DiagnosticKind177::DanglingNode:
      return "DanglingNode";
    case DiagnosticKind177::IsolatedNode:
      return "IsolatedNode";
    case DiagnosticKind177::DisconnectedComponent:
      return "DisconnectedComponent";
    case DiagnosticKind177::CapacityExceeded:
      return "CapacityExceeded";
    case DiagnosticKind177::CongestionRisk:
      return "CongestionRisk";
    case DiagnosticKind177::BufferSaturationRisk:
      return "BufferSaturationRisk";
    case DiagnosticKind177::TemperatureConflict:
      return "TemperatureConflict";
  }
  return "ParameterOutOfRange";
}

namespace detail {
inline std::string err177(const char* name,
                          const std::string& detail) {
  return std::string("Basestation177") + name + ":" + detail;
}
inline bool valid_id177(const std::string& id,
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
inline bool blank177(const std::string& text) {
  for (char c : text)
    if (c != ' ' && c != '\t') return false;
  return true;
}
inline bool control_free177(const std::string& text) {
  for (unsigned char c : text)
    if (c < 0x20 || c == 0x7f) return false;
  return true;
}
inline std::int64_t clamp177(std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) {
  return value < lo ? lo : (value > hi ? hi : value);
}
}  // namespace detail

// ---- Model -----------------------------------------
struct Node177 {
  std::string id;
  std::string name;
  NodeKind177 kind = NodeKind177::BasebandUnit;
  std::int64_t x_milli_m = 0;
  std::int64_t y_milli_m = 0;
  std::int64_t spectrum_share_milli_permille = 10000;
  std::int64_t throughput_capacity_milli_gb_day = 2000000;
  // Signed net traffic flow: positive backhaul_gateway
  // supply or edge_cache release, negative traffic
  // uptake or edge_cache filling, zero for
  // passive node kinds.
  std::int64_t net_traffic_flow_milli_gb_day = 0;
  // EdgeCache only: stored content never above
  // edge_cache capacity (CapacityExceeded).
  std::int64_t stored_content_milli_gb = 0;
  std::int64_t cache_capacity_milli_gb = 0;
  // Authored traffic-class definition. Only a edge_cache
  // authors a non-empty traffic; every other node
  // authors empty with zero stage and needs.
  Traffic177 traffic = Traffic177::Empty;
  std::int64_t service_stage_milli = 0;
  std::int64_t throughput_need_milli_gb_day = 0;
  std::int64_t cooling_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 30000;
  bool operator==(const Node177& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           x_milli_m == o.x_milli_m && y_milli_m == o.y_milli_m &&
           spectrum_share_milli_permille == o.spectrum_share_milli_permille &&
           throughput_capacity_milli_gb_day ==
               o.throughput_capacity_milli_gb_day &&
           net_traffic_flow_milli_gb_day == o.net_traffic_flow_milli_gb_day &&
           stored_content_milli_gb ==
               o.stored_content_milli_gb &&
           cache_capacity_milli_gb ==
               o.cache_capacity_milli_gb &&
           traffic == o.traffic &&
           service_stage_milli == o.service_stage_milli &&
           throughput_need_milli_gb_day ==
               o.throughput_need_milli_gb_day &&
           cooling_need_milli_hours_day ==
               o.cooling_need_milli_hours_day &&
           temp_min_milli_c == o.temp_min_milli_c &&
           temp_max_milli_c == o.temp_max_milli_c;
  }
};

struct Link177 {
  std::string id;
  std::string name;
  LinkKind177 kind = LinkKind177::BackhaulLink;
  Carrier177 carrier = Carrier177::LowBand;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 10000;
  std::int64_t hop_count_milli = 2000;
  std::int64_t channel_width_milli_mhz = 70000;
  std::int64_t coverage_radius_milli_km = 35000;
  std::int64_t packet_loss_share_milli_permille = 20000;
  std::int64_t traffic_flow_milli_gb_day = 1000000;
  std::int64_t throughput_capacity_milli_gb_day = 2000000;
  std::int64_t packet_loss_milli_gb_day = 20000;
  bool operator==(const Link177& o) const {
    return id == o.id && name == o.name && kind == o.kind &&
           carrier == o.carrier && from_node == o.from_node &&
           to_node == o.to_node &&
           length_milli_km == o.length_milli_km &&
           hop_count_milli == o.hop_count_milli &&
           channel_width_milli_mhz == o.channel_width_milli_mhz &&
           coverage_radius_milli_km == o.coverage_radius_milli_km &&
           packet_loss_share_milli_permille == o.packet_loss_share_milli_permille &&
           traffic_flow_milli_gb_day == o.traffic_flow_milli_gb_day &&
           throughput_capacity_milli_gb_day ==
               o.throughput_capacity_milli_gb_day &&
           packet_loss_milli_gb_day == o.packet_loss_milli_gb_day;
  }
};

struct Basestation177 {
  std::string id;
  std::string name;
  BasestationKind177 kind = BasestationKind177::Micro;
  std::int64_t coverage_span_milli_km = 10000;
  std::int64_t site_area_milli_m2 = 5000000;
  std::int64_t backup_power_milli_kw = 50000;
  std::int64_t daily_traffic_demand_milli_gb = 60000000;
  // Authored daily capacity, milli GB per day;
  // daily demand over it is CapacityExceeded.
  std::int64_t daily_backhaul_capacity_milli_gb = 120000000;
  std::int64_t traffic_inbound_milli_gb_day = 70000000;
  std::int64_t traffic_outbound_milli_gb_day = 60000000;
  std::int64_t traffic_losses_milli_gb_day = 10000000;
  std::int64_t uptime_share_milli_permille = 300000;
  std::int64_t temperature_milli_c = 14000;
  std::vector<Node177> nodes;
  std::vector<Link177> links;
  const Node177* find_node(const std::string& node_id) const {
    for (const Node177& entry : nodes)
      if (entry.id == node_id) return &entry;
    return nullptr;
  }
  const Link177* find_link(
      const std::string& link_id) const {
    for (const Link177& entry : links)
      if (entry.id == link_id) return &entry;
    return nullptr;
  }
  bool operator==(const Basestation177& o) const {
    return id == o.id && name == o.name &&
           kind == o.kind &&
           coverage_span_milli_km == o.coverage_span_milli_km &&
           site_area_milli_m2 == o.site_area_milli_m2 &&
           backup_power_milli_kw == o.backup_power_milli_kw &&
           daily_traffic_demand_milli_gb ==
               o.daily_traffic_demand_milli_gb &&
           daily_backhaul_capacity_milli_gb ==
               o.daily_backhaul_capacity_milli_gb &&
           traffic_inbound_milli_gb_day ==
               o.traffic_inbound_milli_gb_day &&
           traffic_outbound_milli_gb_day ==
               o.traffic_outbound_milli_gb_day &&
           traffic_losses_milli_gb_day ==
               o.traffic_losses_milli_gb_day &&
           uptime_share_milli_permille ==
               o.uptime_share_milli_permille &&
           temperature_milli_c == o.temperature_milli_c &&
           nodes == o.nodes && links == o.links;
  }
};

struct State177 {
  std::size_t capacity = 64;  // authored basestation rows
  // Authored node / link bounds per basestation.
  std::size_t max_nodes_per_basestation = 128;
  std::size_t max_links_per_basestation = 256;
  // Authored total-length bound per basestation, milli
  // km summed over distinct links.
  std::int64_t max_total_length_per_basestation = 100000000;
  std::vector<Basestation177> basestations;
  bool authored_only = true;
  std::string last_error;
  std::string last_status;
  // First row wins; later duplicates are a
  // DuplicateBasestationId diagnostic, never used.
  const Basestation177* find_basestation(const std::string& id) const {
    for (const Basestation177& basestation : basestations)
      if (basestation.id == id) return &basestation;
    return nullptr;
  }
  bool operator==(const State177& o) const {
    return capacity == o.capacity &&
           max_nodes_per_basestation == o.max_nodes_per_basestation &&
           max_links_per_basestation ==
               o.max_links_per_basestation &&
           max_total_length_per_basestation ==
               o.max_total_length_per_basestation &&
           basestations == o.basestations &&
           authored_only == o.authored_only;
  }
};

inline State177 make_default_state177() { return State177(); }

inline Node177 make_node177(
    const std::string& id, const std::string& name,
    NodeKind177 kind, std::int64_t x_milli_m,
    std::int64_t y_milli_m, std::int64_t spectrum_share_milli_permille,
    std::int64_t throughput_capacity_milli_gb_day,
    std::int64_t net_traffic_flow_milli_gb_day,
    std::int64_t stored_content_milli_gb = 0,
    std::int64_t cache_capacity_milli_gb = 0) {
  Node177 node;
  node.id = id;
  node.name = name;
  node.kind = kind;
  node.x_milli_m = x_milli_m;
  node.y_milli_m = y_milli_m;
  node.spectrum_share_milli_permille = spectrum_share_milli_permille;
  node.throughput_capacity_milli_gb_day = throughput_capacity_milli_gb_day;
  node.net_traffic_flow_milli_gb_day = net_traffic_flow_milli_gb_day;
  node.stored_content_milli_gb = stored_content_milli_gb;
  node.cache_capacity_milli_gb = cache_capacity_milli_gb;
  if (kind == NodeKind177::EdgeCache) {
    // Convenience traffic-class definition for a traffic
    // node; set_node177 authors it atomically
    // when a different traffic is wanted.
    node.traffic = Traffic177::BestEffort;
    node.service_stage_milli = 3000;
    node.throughput_need_milli_gb_day = 5000;
    node.cooling_need_milli_hours_day = 8000;
    node.temp_min_milli_c = 5000;
    node.temp_max_milli_c = 30000;
  }
  return node;
}

inline Link177 make_link177(
    const std::string& id, const std::string& name,
    LinkKind177 kind, Carrier177 carrier,
    const std::string& from_node, const std::string& to_node,
    std::int64_t length_milli_km,
    std::int64_t hop_count_milli, std::int64_t channel_width_milli_mhz,
    std::int64_t coverage_radius_milli_km,
    std::int64_t packet_loss_share_milli_permille,
    std::int64_t traffic_flow_milli_gb_day,
    std::int64_t throughput_capacity_milli_gb_day,
    std::int64_t packet_loss_milli_gb_day) {
  Link177 link;
  link.id = id;
  link.name = name;
  link.kind = kind;
  link.carrier = carrier;
  link.from_node = from_node;
  link.to_node = to_node;
  link.length_milli_km = length_milli_km;
  link.hop_count_milli = hop_count_milli;
  link.channel_width_milli_mhz = channel_width_milli_mhz;
  link.coverage_radius_milli_km = coverage_radius_milli_km;
  link.packet_loss_share_milli_permille = packet_loss_share_milli_permille;
  link.traffic_flow_milli_gb_day = traffic_flow_milli_gb_day;
  link.throughput_capacity_milli_gb_day = throughput_capacity_milli_gb_day;
  link.packet_loss_milli_gb_day = packet_loss_milli_gb_day;
  return link;
}

inline Basestation177 make_basestation177(
    const std::string& id, const std::string& name,
    BasestationKind177 kind, std::int64_t coverage_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t backup_power_milli_kw,
    std::int64_t daily_traffic_demand_milli_gb,
    std::int64_t daily_backhaul_capacity_milli_gb,
    std::int64_t traffic_inbound_milli_gb_day,
    std::int64_t traffic_outbound_milli_gb_day,
    std::int64_t traffic_losses_milli_gb_day,
    std::int64_t uptime_share_milli_permille,
    std::int64_t temperature_milli_c) {
  Basestation177 basestation;
  basestation.id = id;
  basestation.name = name;
  basestation.kind = kind;
  basestation.coverage_span_milli_km = coverage_span_milli_km;
  basestation.site_area_milli_m2 = site_area_milli_m2;
  basestation.backup_power_milli_kw = backup_power_milli_kw;
  basestation.daily_traffic_demand_milli_gb =
      daily_traffic_demand_milli_gb;
  basestation.daily_backhaul_capacity_milli_gb =
      daily_backhaul_capacity_milli_gb;
  basestation.traffic_inbound_milli_gb_day = traffic_inbound_milli_gb_day;
  basestation.traffic_outbound_milli_gb_day = traffic_outbound_milli_gb_day;
  basestation.traffic_losses_milli_gb_day =
      traffic_losses_milli_gb_day;
  basestation.uptime_share_milli_permille =
      uptime_share_milli_permille;
  basestation.temperature_milli_c = temperature_milli_c;
  return basestation;
}

// ---- Pure-function data layer ----------------------
// Pure functions of the authored rows. Distinct
// nodes / links are first rows per id;
// duplicate rows never contribute.
inline std::vector<const Node177*> distinct_nodes177(
    const Basestation177& basestation) {
  std::vector<const Node177*> out;
  std::set<std::string> seen;
  for (const Node177& node : basestation.nodes)
    if (seen.insert(node.id).second) out.push_back(&node);
  return out;
}

inline std::vector<const Link177*> distinct_links177(
    const Basestation177& basestation) {
  std::vector<const Link177*> out;
  std::set<std::string> seen;
  for (const Link177& link : basestation.links)
    if (seen.insert(link.id).second) out.push_back(&link);
  return out;
}

// Degree of a node over distinct links whose
// nodes both exist (a dangling link touches
// nothing). A self-loop counts twice.
inline std::size_t node_degree177(const Basestation177& basestation,
                                  const std::string& node_id) {
  std::set<std::string> node_ids;
  for (const Node177* node : distinct_nodes177(basestation))
    node_ids.insert(node->id);
  std::size_t degree = 0;
  for (const Link177* link :
       distinct_links177(basestation)) {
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
inline std::size_t component_count177(
    const Basestation177& basestation) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node177* node : distinct_nodes177(basestation))
    node_ids.insert(node->id);
  for (const Link177* link :
       distinct_links177(basestation)) {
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

inline std::size_t node_kind_count177(const Basestation177& basestation,
                                      NodeKind177 kind) {
  std::size_t count = 0;
  for (const Node177* node : distinct_nodes177(basestation))
    if (node->kind == kind) ++count;
  return count;
}

inline std::size_t link_kind_count177(
    const Basestation177& basestation, LinkKind177 kind) {
  std::size_t count = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    if (link->kind == kind) ++count;
  return count;
}

inline std::size_t distinct_node_kind_count177(
    const Basestation177& basestation) {
  std::set<int> seen;
  for (const Node177* node : distinct_nodes177(basestation))
    seen.insert(static_cast<int>(node->kind));
  return seen.size();
}

inline std::size_t distinct_link_kind_count177(
    const Basestation177& basestation) {
  std::set<int> seen;
  for (const Link177* link :
       distinct_links177(basestation))
    seen.insert(static_cast<int>(link->kind));
  return seen.size();
}

inline std::size_t distinct_carrier_count177(
    const Basestation177& basestation) {
  std::set<int> seen;
  for (const Link177* link :
       distinct_links177(basestation))
    seen.insert(static_cast<int>(link->carrier));
  return seen.size();
}

inline std::int64_t total_length177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    total += link->length_milli_km;
  return total;
}

inline std::int64_t total_link_traffic_flow177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    total += link->traffic_flow_milli_gb_day;
  return total;
}

inline std::int64_t total_link_throughput_capacity177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    total += link->throughput_capacity_milli_gb_day;
  return total;
}

// Mean link coverage radius, milli km; zero with
// no links.
inline std::int64_t mean_coverage_radius177(
    const Basestation177& basestation) {
  const std::size_t count = distinct_links177(basestation).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    total += link->coverage_radius_milli_km;
  return total / static_cast<std::int64_t>(count);
}

inline std::int64_t mean_hop_count177(
    const Basestation177& basestation) {
  const std::size_t count = distinct_links177(basestation).size();
  if (count == 0) return 0;
  std::int64_t total = 0;
  for (const Link177* link :
       distinct_links177(basestation))
    total += link->hop_count_milli;
  return total / static_cast<std::int64_t>(count);
}

// Traffic inbound minus traffic outbound minus traffic losses
// losses,
// milli GB per day; zero is exact authored
// traffic conservation.
inline std::int64_t traffic_residual177(
    const Basestation177& basestation) {
  return basestation.traffic_inbound_milli_gb_day -
         basestation.traffic_outbound_milli_gb_day -
         basestation.traffic_losses_milli_gb_day;
}

// Daily demand over authored daily capacity, in
// permille; zero when no capacity is authored
// (that absence is diagnosed, not a ratio).
inline std::int64_t demand_ratio_permille177(
    const Basestation177& basestation) {
  if (basestation.daily_backhaul_capacity_milli_gb <= 0) return 0;
  return basestation.daily_traffic_demand_milli_gb * 1000 /
         basestation.daily_backhaul_capacity_milli_gb;
}

// Authored packet_loss at the authored flow and packet_loss
// share, milli GB/day: traffic_flow_milli_gb_day *
// packet_loss_share_milli_permille / 1000000. Only
// meaningful inside the legal domains; outside
// them the authored packet_loss is returned so no
// packet_loss
// diagnostic is stacked on a
// ParameterOutOfRange.
inline std::int64_t expected_packet_loss177(const Link177& link) {
  if (link.traffic_flow_milli_gb_day < 0 ||
      link.traffic_flow_milli_gb_day > kMaxLinkHaulMilliGbDay177 ||
      link.packet_loss_share_milli_permille < 0 ||
      link.packet_loss_share_milli_permille >
          kMaxPacketLossShareMilliPermille177)
    return link.packet_loss_milli_gb_day;
  return link.traffic_flow_milli_gb_day *
         link.packet_loss_share_milli_permille / 1000000;
}

// Connectivity index in permille: link
// richness (20 per distinct link) plus
// node-kind breadth (60 per distinct node kind)
// plus link-kind breadth (60 per distinct
// link kind) plus carrier breadth (40 per
// distinct carrier), capped at 1000, divided by
// the connected-component count (a split basestation
// is less connected). Authored arithmetic only,
// not a measured basestation index.
inline std::int64_t connectivity_permille177(
    const Basestation177& basestation) {
  std::int64_t score =
      static_cast<std::int64_t>(
          distinct_links177(basestation).size()) *
          20 +
      static_cast<std::int64_t>(
          distinct_node_kind_count177(basestation)) *
          60 +
      static_cast<std::int64_t>(
          distinct_link_kind_count177(basestation)) *
          60 +
      static_cast<std::int64_t>(
          distinct_carrier_count177(basestation)) *
          40;
  if (score > 1000) score = 1000;
  const std::size_t components = component_count177(basestation);
  if (components > 1)
    score /= static_cast<std::int64_t>(components);
  return score;
}

// Health figure in permille: connectivity minus
// half the demand ratio capped at 400, floored at
// zero. Authored arithmetic only.
inline std::int64_t health_permille177(
    const Basestation177& basestation) {
  const std::int64_t penalty = std::min<std::int64_t>(
      400, demand_ratio_permille177(basestation) / 2);
  const std::int64_t score =
      connectivity_permille177(basestation) - penalty;
  return score < 0 ? 0 : score;
}

// Mean service stage over distinct cache nodes,
// milli stages; zero with no cache node.
inline std::int64_t mean_service_stage177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node177* node : distinct_nodes177(basestation))
    if (node->kind == NodeKind177::EdgeCache) {
      total += node->service_stage_milli;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Total authored stock throughput need over distinct
// cache nodes, milli GB/day.
inline std::int64_t total_throughput_need177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  for (const Node177* node : distinct_nodes177(basestation))
    if (node->kind == NodeKind177::EdgeCache)
      total += node->throughput_need_milli_gb_day;
  return total;
}

// Mean cooling need over distinct cache nodes,
// milli hours/day; zero with no cache node.
inline std::int64_t mean_cooling_need177(
    const Basestation177& basestation) {
  std::int64_t total = 0;
  std::int64_t count = 0;
  for (const Node177* node : distinct_nodes177(basestation))
    if (node->kind == NodeKind177::EdgeCache) {
      total += node->cooling_need_milli_hours_day;
      ++count;
    }
  return count == 0 ? 0 : total / count;
}

// Structural validation: shapes and wide ranges
// that are not diagnostics. A defect here refuses
// an edit or a deserialize by name. Legal-domain
// defects are diagnostics below, so they can be
// authored in a demo, round-tripped and healed.
inline std::string validate_state177(const State177& state) {
  if (!state.authored_only)
    return detail::err177("AuthoredOnlyRequired",
                          "authored_only=false");
  if (state.capacity < 1 || state.capacity > kMaxBasestations177)
    return detail::err177(
        "CapacityInvalid",
        "capacity=" + std::to_string(state.capacity));
  if (state.max_nodes_per_basestation < 1 ||
      state.max_nodes_per_basestation > kMaxNodesPerBasestation177)
    return detail::err177(
        "MaxNodesInvalid",
        "max_nodes_per_basestation=" +
            std::to_string(state.max_nodes_per_basestation));
  if (state.max_links_per_basestation < 1 ||
      state.max_links_per_basestation >
          kMaxLinksPerBasestation177)
    return detail::err177(
        "MaxLinksInvalid",
        "max_links_per_basestation=" +
            std::to_string(state.max_links_per_basestation));
  if (state.max_total_length_per_basestation < 1 ||
      state.max_total_length_per_basestation > 4000000000000LL)
    return detail::err177(
        "MaxTotalLengthInvalid",
        "max_total_length_per_basestation=" +
            std::to_string(state.max_total_length_per_basestation));
  if (state.basestations.size() > kMaxBasestations177)
    return detail::err177(
        "BasestationCountOverCap",
        "count=" + std::to_string(state.basestations.size()));
  const auto wide = [](std::int64_t value) {
    return value >= -4000000000000LL &&
           value <= 4000000000000LL;
  };
  for (const Basestation177& basestation : state.basestations) {
    if (!detail::valid_id177(basestation.id, kMaxIdLength177))
      return detail::err177("BasestationIdInvalid",
                            "id=" + basestation.id);
    if (basestation.name.size() > kMaxNameLength177 ||
        !detail::control_free177(basestation.name))
      return detail::err177("BasestationNameInvalid",
                            "id=" + basestation.id);
    if (!wide(basestation.coverage_span_milli_km) ||
        !wide(basestation.site_area_milli_m2) ||
        !wide(basestation.backup_power_milli_kw) ||
        !wide(basestation.daily_traffic_demand_milli_gb) ||
        !wide(basestation.daily_backhaul_capacity_milli_gb) ||
        !wide(basestation.traffic_inbound_milli_gb_day) ||
        !wide(basestation.traffic_outbound_milli_gb_day) ||
        !wide(basestation.traffic_losses_milli_gb_day) ||
        !wide(basestation.uptime_share_milli_permille) ||
        !wide(basestation.temperature_milli_c))
      return detail::err177("BasestationParameterInvalid",
                            "id=" + basestation.id);
    if (basestation.nodes.size() > kMaxNodesPerBasestation177)
      return detail::err177(
          "NodeCountOverCap",
          "id=" + basestation.id +
              ":count=" + std::to_string(basestation.nodes.size()));
    for (const Node177& node : basestation.nodes) {
      if (!detail::valid_id177(node.id, kMaxNodeIdLength177))
        return detail::err177(
            "NodeIdInvalid",
            "basestation=" + basestation.id + ":node=" + node.id);
      if (node.name.size() > kMaxNameLength177 ||
          !detail::control_free177(node.name))
        return detail::err177(
            "NodeNameInvalid",
            "basestation=" + basestation.id + ":node=" + node.id);
      if (!wide(node.x_milli_m) || !wide(node.y_milli_m) ||
          !wide(node.spectrum_share_milli_permille) ||
          !wide(node.throughput_capacity_milli_gb_day) ||
          !wide(node.net_traffic_flow_milli_gb_day) ||
          !wide(node.stored_content_milli_gb) ||
          !wide(node.cache_capacity_milli_gb) ||
          !wide(node.service_stage_milli) ||
          !wide(node.throughput_need_milli_gb_day) ||
          !wide(node.cooling_need_milli_hours_day) ||
          !wide(node.temp_min_milli_c) ||
          !wide(node.temp_max_milli_c))
        return detail::err177(
            "NodeParameterInvalid",
            "basestation=" + basestation.id + ":node=" + node.id);
    }
    if (basestation.links.size() > kMaxLinksPerBasestation177)
      return detail::err177(
          "LinkCountOverCap",
          "id=" + basestation.id + ":count=" +
              std::to_string(basestation.links.size()));
    for (const Link177& link : basestation.links) {
      if (!detail::valid_id177(link.id, kMaxNodeIdLength177))
        return detail::err177(
            "LinkIdInvalid",
            "basestation=" + basestation.id +
                ":link=" + link.id);
      if (link.name.size() > kMaxNameLength177 ||
          !detail::control_free177(link.name))
        return detail::err177(
            "LinkNameInvalid",
            "basestation=" + basestation.id +
                ":link=" + link.id);
      if (!detail::valid_id177(link.from_node,
                               kMaxNodeIdLength177) ||
          !detail::valid_id177(link.to_node,
                               kMaxNodeIdLength177))
        return detail::err177(
            "LinkNodeInvalid",
            "basestation=" + basestation.id +
                ":link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node);
      if (!wide(link.length_milli_km) ||
          !wide(link.hop_count_milli) ||
          !wide(link.channel_width_milli_mhz) ||
          !wide(link.coverage_radius_milli_km) ||
          !wide(link.packet_loss_share_milli_permille) ||
          !wide(link.traffic_flow_milli_gb_day) ||
          !wide(link.throughput_capacity_milli_gb_day) ||
          !wide(link.packet_loss_milli_gb_day))
        return detail::err177(
            "LinkParameterInvalid",
            "basestation=" + basestation.id +
                ":link=" + link.id);
    }
  }
  return "";
}

// ---- Diagnostics -----------------------------------
struct Diagnostic177 {
  DiagnosticKind177 kind =
      DiagnosticKind177::ParameterOutOfRange;
  std::string entity;     // basestation / node / link / basestations
  std::string subject;    // basestation id (or basestations)
  std::string reference;  // defect field / node:field
  std::size_t index = 0;      // basestation row
  std::size_t sub_index = 0;  // node / link row
  std::string detail;         // full named link
};

namespace detail {
inline Diagnostic177 make_diagnostic177(
    DiagnosticKind177 kind, const std::string& entity,
    const std::string& subject, const std::string& reference,
    std::size_t index, std::size_t sub_index,
    const std::string& extra) {
  Diagnostic177 diagnostic;
  diagnostic.kind = kind;
  diagnostic.entity = entity;
  diagnostic.subject = subject;
  diagnostic.reference = reference;
  diagnostic.index = index;
  diagnostic.sub_index = sub_index;
  diagnostic.detail =
      err177(diagnostic_kind_name177(kind),
             "entity=" + entity + ":subject=" + subject +
                 ":field=" + reference + ":" + extra);
  return diagnostic;
}
struct ParamDomain177 {
  const char* field;
  std::int64_t value;
  std::int64_t lo;
  std::int64_t hi;  // inclusive
};
inline std::vector<ParamDomain177> basestation_domains177(
    const Basestation177& basestation) {
  std::vector<ParamDomain177> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain177 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("coverage_span_milli_km", basestation.coverage_span_milli_km,
      kMinCoverageSpanMilliKm177, kMaxCoverageSpanMilliKm177);
  add("site_area_milli_m2", basestation.site_area_milli_m2,
      1, kMaxSiteAreaMilliM2177);
  add("backup_power_milli_kw", basestation.backup_power_milli_kw,
      0, kMaxBackupPowerMilliKw177);
  add("daily_traffic_demand_milli_gb",
      basestation.daily_traffic_demand_milli_gb, 0,
      kMaxDailyTrafficMilliGb177);
  add("daily_backhaul_capacity_milli_gb",
      basestation.daily_backhaul_capacity_milli_gb, 0,
      kMaxDailyTrafficMilliGb177);
  add("traffic_inbound_milli_gb_day",
      basestation.traffic_inbound_milli_gb_day, 0,
      kMaxTrafficMilliGbDay177);
  add("traffic_outbound_milli_gb_day",
      basestation.traffic_outbound_milli_gb_day, 0, kMaxTrafficMilliGbDay177);
  add("traffic_losses_milli_gb_day",
      basestation.traffic_losses_milli_gb_day, 0,
      kMaxTrafficMilliGbDay177);
  add("uptime_share_milli_permille",
      basestation.uptime_share_milli_permille, 0,
      kMaxUptimeShareMilliPermille177);
  add("temperature_milli_c", basestation.temperature_milli_c,
      kMinTemperatureMilliC177, kMaxTemperatureMilliC177);
  return domains;
}
inline std::vector<ParamDomain177> node_domains177(
    const Node177& node) {
  std::vector<ParamDomain177> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain177 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("x_milli_m", node.x_milli_m, -kMaxCoordinateMilliM177,
      kMaxCoordinateMilliM177);
  add("y_milli_m", node.y_milli_m, -kMaxCoordinateMilliM177,
      kMaxCoordinateMilliM177);
  add("spectrum_share_milli_permille",
      node.spectrum_share_milli_permille,
      kMinSpectrumShareMilliPermille177,
      kMaxSpectrumShareMilliPermille177);
  add("throughput_capacity_milli_gb_day", node.throughput_capacity_milli_gb_day,
      0, kMaxNodeLineCapacityMilliGbDay177);
  add("net_traffic_flow_milli_gb_day", node.net_traffic_flow_milli_gb_day,
      -kMaxNetTrafficFlowMilliGbDay177, kMaxNetTrafficFlowMilliGbDay177);
  add("stored_content_milli_gb", node.stored_content_milli_gb,
      0, kMaxStoredContentMilliGb177);
  add("cache_capacity_milli_gb",
      node.cache_capacity_milli_gb, 0,
      kMaxStoredContentMilliGb177);
  add("service_stage_milli", node.service_stage_milli, 0,
      kMaxServiceStageMilli177);
  add("throughput_need_milli_gb_day",
      node.throughput_need_milli_gb_day, 0,
      kMaxThroughputNeedMilliGbDay177);
  add("cooling_need_milli_hours_day",
      node.cooling_need_milli_hours_day, 0,
      kMaxCoolingNeedMilliHoursDay177);
  add("temp_min_milli_c", node.temp_min_milli_c,
      kMinTemperatureMilliC177, kMaxTemperatureMilliC177);
  add("temp_max_milli_c", node.temp_max_milli_c,
      kMinTemperatureMilliC177, kMaxTemperatureMilliC177);
  return domains;
}
inline std::vector<ParamDomain177> link_domains177(
    const Link177& link) {
  std::vector<ParamDomain177> domains;
  const auto add = [&domains](const char* field,
                              std::int64_t value,
                              std::int64_t lo, std::int64_t hi) {
    ParamDomain177 domain;
    domain.field = field;
    domain.value = value;
    domain.lo = lo;
    domain.hi = hi;
    domains.push_back(domain);
  };
  add("length_milli_km", link.length_milli_km, 1,
      kMaxLengthMilliKm177);
  add("hop_count_milli", link.hop_count_milli,
      kMinHopCountMilli177, kMaxHopCountMilli177);
  add("channel_width_milli_mhz", link.channel_width_milli_mhz, kMinChannelWidthMilliMhz177,
      kMaxChannelWidthMilliMhz177);
  add("coverage_radius_milli_km", link.coverage_radius_milli_km, 0,
      kMaxCoverageRadiusMilliDm177);
  add("packet_loss_share_milli_permille",
      link.packet_loss_share_milli_permille, 0,
      kMaxPacketLossShareMilliPermille177);
  add("traffic_flow_milli_gb_day", link.traffic_flow_milli_gb_day, 0,
      kMaxLinkHaulMilliGbDay177);
  add("throughput_capacity_milli_gb_day",
      link.throughput_capacity_milli_gb_day, 0,
      kMaxLinkHaulMilliGbDay177);
  add("packet_loss_milli_gb_day", link.packet_loss_milli_gb_day, 0,
      kMaxPacketLossMilliGbDay177);
  return domains;
}
// First basestation_kind rule the basestation breaks, as field
// + expectation; empty when it agrees. Heal fixes
// every broken rule at once.
inline std::string basestation_kind_conflict177(
    const Basestation177& basestation, std::string* field) {
  const BasestationKindRange177 range =
      basestation_kind_range177(basestation.kind);
  const auto check = [field](const char* name,
                             std::int64_t value,
                             std::int64_t lo,
                             std::int64_t hi) -> std::string {
    if (value >= lo && value <= hi) return "";
    *field = name;
    return std::string(name) + "=" + std::to_string(value) +
           ":basestation_kind_range=" + std::to_string(lo) + ".." +
           std::to_string(hi);
  };
  std::string conflict = check("site_area_milli_m2",
                               basestation.site_area_milli_m2,
                               range.area_lo, range.area_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("backup_power_milli_kw",
                   basestation.backup_power_milli_kw, range.backup_power_lo,
                   range.backup_power_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("uptime_share_milli_permille",
                   basestation.uptime_share_milli_permille,
                   range.uptime_window_lo, range.uptime_window_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("coverage_span_milli_km",
                   basestation.coverage_span_milli_km,
                   range.length_lo, range.length_hi);
  if (!conflict.empty()) return conflict;
  conflict = check("temperature_milli_c",
                   basestation.temperature_milli_c,
                   range.temperature_lo, range.temperature_hi);
  if (!conflict.empty()) return conflict;
  field->clear();
  return "";
}
// First topology contradiction of a link in its
// basestation; empty when it agrees. Heal fixes every
// broken rule of the link at once. End node kinds
// are only judged when both nodes exist (a
// dangling node is its own diagnostic).
inline std::string link_conflict177(
    const Basestation177& basestation, const Link177& link,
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
  if (link.kind == LinkKind177::FeederLink &&
      basestation.kind != BasestationKind177::Micro &&
      basestation.kind != BasestationKind177::Pico &&
      basestation.kind != BasestationKind177::IotGateway &&
      basestation.kind != BasestationKind177::Femto)
    return conflict(
        "kind",
        std::string("kind=feeder_link:basestation_kind=") +
            basestation_kind_name177(basestation.kind) +
            ":expected=micro_or_pico_or_"
            "iot_gateway_or_femto");
  if (link.carrier == Carrier177::MeshBand &&
      basestation.kind != BasestationKind177::MeshRelay &&
      basestation.kind != BasestationKind177::Pico &&
      basestation.kind != BasestationKind177::IotGateway)
    return conflict(
        "carrier",
        std::string("carrier=mesh_band:basestation_kind=") +
            basestation_kind_name177(basestation.kind) +
            ":expected=mesh_relay_or_pico_or_"
            "iot_gateway");
  if (basestation.kind == BasestationKind177::MeshRelay &&
      link.carrier != Carrier177::MeshBand)
    return conflict(
        "carrier",
        std::string("carrier=") +
            carrier_name177(link.carrier) +
            ":basestation_kind=mesh_relay:expected=mesh_band");
  if (basestation.kind == BasestationKind177::Emergency &&
      link.coverage_radius_milli_km >
          kMaxEmergencyCoverageRadiusMilliDm177)
    return conflict(
        "coverage_radius_milli_km",
        "basestation_kind=emergency:coverage_radius_milli_km=" +
            std::to_string(link.coverage_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxEmergencyCoverageRadiusMilliDm177));
  if (basestation.kind == BasestationKind177::SatelliteGround &&
      link.coverage_radius_milli_km >
          kMaxSatelliteGroundCoverageRadiusMilliDm177)
    return conflict(
        "coverage_radius_milli_km",
        "basestation_kind=satellite_ground:coverage_radius_milli_km=" +
            std::to_string(link.coverage_radius_milli_km) +
            ":expected<=" +
            std::to_string(kMaxSatelliteGroundCoverageRadiusMilliDm177));
  if (basestation.kind == BasestationKind177::MeshRelay &&
      link.packet_loss_share_milli_permille >
          kMaxMeshRelayPacketLossShareMilliPermille177)
    return conflict(
        "packet_loss_share_milli_permille",
        "basestation_kind=mesh_relay:packet_loss_share_milli_permille=" +
            std::to_string(link.packet_loss_share_milli_permille) +
            ":expected<=" +
            std::to_string(kMaxMeshRelayPacketLossShareMilliPermille177));
  if (link.coverage_radius_milli_km >= 0 &&
      link.coverage_radius_milli_km <
          basestation.coverage_span_milli_km &&
      basestation.coverage_span_milli_km >=
          kMinCoverageSpanMilliKm177 &&
      basestation.coverage_span_milli_km <=
          kMaxCoverageSpanMilliKm177)
    return conflict(
        "coverage_radius_milli_km",
        "coverage_radius_milli_km=" +
            std::to_string(link.coverage_radius_milli_km) +
            ":coverage_span_milli_km=" +
            std::to_string(basestation.coverage_span_milli_km) +
            ":expected=rating_at_least_nominal");
  if (link.hop_count_milli % 1000 != 0)
    return conflict(
        "hop_count_milli",
        "hop_count_milli=" +
            std::to_string(link.hop_count_milli) +
            ":expected=whole_hops");
  const Node177* from = basestation.find_node(link.from_node);
  const Node177* to = basestation.find_node(link.to_node);
  if (from != nullptr && to != nullptr) {
    if (link.kind == LinkKind177::AccessLink &&
        from->kind != NodeKind177::AntennaArray &&
        to->kind != NodeKind177::AntennaArray)
      return conflict(
          "kind",
          "kind=access_link:from_kind=" +
              std::string(node_kind_name177(from->kind)) +
              ":to_kind=" + node_kind_name177(to->kind) +
              ":expected=antenna_array_node_at_an_end");
    if (link.kind == LinkKind177::PowerLink &&
        from->kind != NodeKind177::RfUnit &&
        from->kind != NodeKind177::PowerUnit &&
        to->kind != NodeKind177::RfUnit &&
        to->kind != NodeKind177::PowerUnit)
      return conflict(
          "kind",
          "kind=power_link:from_kind=" +
              std::string(node_kind_name177(from->kind)) +
              ":to_kind=" + node_kind_name177(to->kind) +
              ":expected=rf_unit_or_power_unit_node_at_an_end");
  }
  field->clear();
  return "";
}
// Why authored packet_loss disagrees with flow times
// packet_packet loss share; empty when it agrees within ten
// percent plus 1000 milli GB/day.
inline std::string packet_loss_conflict177(
    const Link177& link, std::string* field) {
  const std::int64_t expected =
      expected_packet_loss177(link);
  const std::int64_t tolerance =
      1000 + (expected > 0 ? expected / 10 : 0);
  const std::int64_t delta =
      link.packet_loss_milli_gb_day > expected
          ? link.packet_loss_milli_gb_day - expected
          : expected - link.packet_loss_milli_gb_day;
  if (delta <= tolerance) {
    field->clear();
    return "";
  }
  *field = "packet_loss_milli_gb_day";
  return "packet_loss_milli_gb_day=" +
         std::to_string(link.packet_loss_milli_gb_day) +
         ":load_times_packet_loss_share=" +
         std::to_string(expected) +
         ":tolerance=" + std::to_string(tolerance);
}
inline std::string link_signature177(
    const Link177& link) {
  const std::string low = link.from_node < link.to_node
                              ? link.from_node
                              : link.to_node;
  const std::string high = link.from_node < link.to_node
                               ? link.to_node
                               : link.from_node;
  return low + "|" + high + "|" +
         link_kind_name177(link.kind) + "|" +
         carrier_name177(link.carrier) + "|" +
         std::to_string(link.length_milli_km) + "|" +
         std::to_string(link.hop_count_milli) + "|" +
         std::to_string(link.channel_width_milli_mhz) + "|" +
         std::to_string(link.coverage_radius_milli_km) + "|" +
         std::to_string(link.packet_loss_share_milli_permille) + "|" +
         std::to_string(link.traffic_flow_milli_gb_day) + "|" +
         std::to_string(link.throughput_capacity_milli_gb_day) + "|" +
         std::to_string(link.packet_loss_milli_gb_day);
}
}  // namespace detail

inline std::vector<Diagnostic177> diagnostics177(
    const State177& state) {
  std::vector<Diagnostic177> out;
  if (state.basestations.size() > state.capacity) {
    out.push_back(detail::make_diagnostic177(
        DiagnosticKind177::CapacityExceeded, "basestations",
        "basestations", "capacity", state.basestations.size(), 0,
        "basestations=" + std::to_string(state.basestations.size()) +
            ":capacity=" + std::to_string(state.capacity)));
  }
  std::set<std::string> seen_basestations;
  for (std::size_t i = 0; i < state.basestations.size(); ++i) {
    const Basestation177& basestation = state.basestations[i];
    if (!seen_basestations.insert(basestation.id).second) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::DuplicateBasestationId, "basestation",
          basestation.id, "id", i, 0, "row=" + std::to_string(i)));
      continue;  // duplicate rows are not re-diagnosed
    }
    if (detail::blank177(basestation.name)) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::EmptyBasestationName, "basestation",
          basestation.id, "name", i, 0, "name=empty"));
    }
    for (const detail::ParamDomain177& domain :
         detail::basestation_domains177(basestation)) {
      if (domain.value >= domain.lo && domain.value <= domain.hi)
        continue;
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::ParameterOutOfRange, "basestation",
          basestation.id, domain.field, i, 0,
          std::string(domain.field) + "=" +
              std::to_string(domain.value) + ":range=" +
              std::to_string(domain.lo) + ".." +
              std::to_string(domain.hi)));
    }
    std::string conflict_field;
    const std::string conflict =
        detail::basestation_kind_conflict177(basestation, &conflict_field);
    if (!conflict.empty()) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::BasestationKindConflict, "basestation",
          basestation.id, conflict_field, i, 0,
          std::string("basestation_kind=") +
              basestation_kind_name177(basestation.kind) + ":" +
              conflict));
    }
    if (traffic_residual177(basestation) != 0) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::TrafficImbalance, "basestation",
          basestation.id, "traffic_inbound_milli_gb_day", i, 0,
          "traffic_inbound_milli_gb_day=" +
              std::to_string(basestation.traffic_inbound_milli_gb_day) +
              ":traffic_outbound_milli_gb_day=" +
              std::to_string(basestation.traffic_outbound_milli_gb_day) +
              ":traffic_losses_milli_gb_day=" +
              std::to_string(
                  basestation.traffic_losses_milli_gb_day) +
              ":residual=" +
              std::to_string(traffic_residual177(basestation)) +
              ":expected=supply_equals_traffic_outbound_plus_losses"));
    }
    if (basestation.daily_traffic_demand_milli_gb >
        basestation.daily_backhaul_capacity_milli_gb) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::CapacityExceeded, "basestation",
          basestation.id, "daily_backhaul_capacity_milli_gb", i, 0,
          "daily_traffic_demand_milli_gb=" +
              std::to_string(
                  basestation.daily_traffic_demand_milli_gb) +
              ":daily_backhaul_capacity_milli_gb=" +
              std::to_string(
                  basestation.daily_backhaul_capacity_milli_gb)));
    }
    // Node table.
    std::set<std::string> node_ids;
    for (const Node177& node : basestation.nodes)
      node_ids.insert(node.id);
    std::set<std::string> seen_nodes;
    for (std::size_t s = 0; s < basestation.nodes.size(); ++s) {
      const Node177& node = basestation.nodes[s];
      if (!seen_nodes.insert(node.id).second) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::DuplicateNodeId, "node",
            basestation.id, node.id + ":id", i, s,
            "node=" + node.id + ":row=" + std::to_string(s)));
        continue;  // duplicate nodes not re-diagnosed
      }
      for (const detail::ParamDomain177& domain :
           detail::node_domains177(node)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::ParameterOutOfRange, "node",
            basestation.id, node.id + ":" + domain.field, i, s,
            "node=" + node.id + ":" + domain.field + "=" +
                std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      const std::size_t degree = node_degree177(basestation, node.id);
      if (degree == 0) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::IsolatedNode, "node", basestation.id,
            node.id + ":degree", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name177(node.kind) +
                ":degree=0:expected=link_touches_node"));
      } else if (node.kind == NodeKind177::CoolingUnit &&
                 degree > 1) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=cooling_unit:degree=" +
                std::to_string(degree) +
                ":expected=cooling_unit_degree_one"));
      } else if (node.kind == NodeKind177::BasebandUnit &&
                 degree < 2) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":kind", i, s,
            "node=" + node.id + ":kind=baseband_unit:degree=" +
                std::to_string(degree) +
                ":expected=baseband_unit_degree_at_least_two"));
      }
      // Net traffic flow sign must agree with the node kind:
      // backhaul_gateway >= 0, subscriber_cluster <= 0, passive
      // exactly 0, edge_cache either (filling
      // negative, release positive).
      const bool passive =
          node.kind != NodeKind177::BackhaulGateway &&
          node.kind != NodeKind177::SubscriberCluster &&
          node.kind != NodeKind177::EdgeCache;
      if ((node.kind == NodeKind177::BackhaulGateway &&
           node.net_traffic_flow_milli_gb_day < 0) ||
          (node.kind == NodeKind177::SubscriberCluster &&
           node.net_traffic_flow_milli_gb_day > 0) ||
          (passive && node.net_traffic_flow_milli_gb_day != 0)) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":net_traffic_flow_milli_gb_day", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name177(node.kind) +
                ":net_traffic_flow_milli_gb_day=" +
                std::to_string(node.net_traffic_flow_milli_gb_day) +
                ":expected=net_flow_sign_matches_kind"));
      }
      if (node.net_traffic_flow_milli_gb_day >
              node.throughput_capacity_milli_gb_day ||
          node.net_traffic_flow_milli_gb_day <
              -node.throughput_capacity_milli_gb_day) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::CapacityExceeded, "node",
            basestation.id, node.id + ":throughput_capacity_milli_gb_day",
            i, s,
            "node=" + node.id + ":net_traffic_flow_milli_gb_day=" +
                std::to_string(node.net_traffic_flow_milli_gb_day) +
                ":throughput_capacity_milli_gb_day=" +
                std::to_string(node.throughput_capacity_milli_gb_day)));
      }
      if (node.kind != NodeKind177::EdgeCache &&
          (node.stored_content_milli_gb != 0 ||
           node.cache_capacity_milli_gb != 0)) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":stored_content_milli_gb",
            i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name177(node.kind) +
                ":stored_content_milli_gb=" +
                std::to_string(node.stored_content_milli_gb) +
                ":cache_capacity_milli_gb=" +
                std::to_string(
                    node.cache_capacity_milli_gb) +
                ":expected=edge_cache_node_only"));
      }
      if (node.kind == NodeKind177::EdgeCache &&
          node.net_traffic_flow_milli_gb_day != 0 &&
          node.cache_capacity_milli_gb == 0) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":cache_capacity_milli_gb",
            i, s,
            "node=" + node.id +
                ":kind=edge_cache:net_traffic_flow_milli_gb_day=" +
                std::to_string(node.net_traffic_flow_milli_gb_day) +
                ":cache_capacity_milli_gb=0"
                ":expected=cache_capacity_for_net_flow"));
      }
      if (node.stored_content_milli_gb >
          node.cache_capacity_milli_gb) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::CapacityExceeded, "node",
            basestation.id, node.id + ":cache_capacity_milli_gb",
            i, s,
            "node=" + node.id +
                ":stored_content_milli_gb=" +
                std::to_string(node.stored_content_milli_gb) +
                ":cache_capacity_milli_gb=" +
                std::to_string(
                    node.cache_capacity_milli_gb)));
      }
      // Traffic definition agreement, congestion,
      // buffer_saturation and temperature window.
      const bool edge_cache =
          node.kind == NodeKind177::EdgeCache;
      if ((edge_cache && node.traffic == Traffic177::Empty) ||
          (!edge_cache && node.traffic != Traffic177::Empty) ||
          (edge_cache &&
           (node.service_stage_milli < 1000 ||
            node.throughput_need_milli_gb_day <= 0 ||
            node.cooling_need_milli_hours_day <= 0)) ||
          (!edge_cache &&
           (node.service_stage_milli != 0 ||
            node.throughput_need_milli_gb_day != 0 ||
            node.cooling_need_milli_hours_day != 0))) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "node",
            basestation.id, node.id + ":traffic", i, s,
            "node=" + node.id + ":kind=" +
                node_kind_name177(node.kind) +
                ":traffic=" + traffic_name177(node.traffic) +
                ":service_stage_milli=" +
                std::to_string(node.service_stage_milli) +
                ":throughput_need_milli_gb_day=" +
                std::to_string(
                    node.throughput_need_milli_gb_day) +
                ":cooling_need_milli_hours_day=" +
                std::to_string(
                    node.cooling_need_milli_hours_day) +
                ":expected=traffic_definition_matches_kind"));
      }
      if (edge_cache && node.traffic != Traffic177::Empty &&
          node.throughput_need_milli_gb_day > 0 &&
          node.spectrum_share_milli_permille <
              node.throughput_need_milli_gb_day *
                  kCongestionPerThroughputNeed177) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::CongestionRisk, "node", basestation.id,
            node.id + ":spectrum_share_milli_permille", i, s,
            "node=" + node.id +
                ":traffic=" + traffic_name177(node.traffic) +
                ":spectrum_share_milli_permille=" +
                std::to_string(
                    node.spectrum_share_milli_permille) +
                ":throughput_need_milli_gb_day=" +
                std::to_string(
                    node.throughput_need_milli_gb_day) +
                ":expected=spectrum_share_at_least_twenty_per_"
                "throughput_need"));
      }
      // BufferSaturation: stored content above 900 permille
      // of cache capacity; priority traffic and
      // mesh_relay basestations are exempt.
      if (edge_cache && node.traffic != Traffic177::Empty &&
          node.traffic != Traffic177::Priority &&
          basestation.kind != BasestationKind177::MeshRelay &&
          node.cache_capacity_milli_gb > 0 &&
          node.stored_content_milli_gb * 1000 >
              kBufferSaturationStoragePermille177 *
                  node.cache_capacity_milli_gb) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::BufferSaturationRisk, "node", basestation.id,
            node.id + ":stored_content_milli_gb", i, s,
            "node=" + node.id +
                ":traffic=" + traffic_name177(node.traffic) +
                ":stored_content_milli_gb=" +
                std::to_string(node.stored_content_milli_gb) +
                ":cache_capacity_milli_gb=" +
                std::to_string(
                    node.cache_capacity_milli_gb) +
                ":expected=stored_at_most_900_permille_of_"
                "cache_capacity_or_priority_or_"
                "mesh_relay_exempt"));
      }
      if (node.temp_min_milli_c > node.temp_max_milli_c ||
          (edge_cache && node.traffic != Traffic177::Empty &&
           (basestation.temperature_milli_c <
                node.temp_min_milli_c ||
            basestation.temperature_milli_c >
                node.temp_max_milli_c))) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TemperatureConflict, "node",
            basestation.id, node.id + ":temp_min_milli_c", i, s,
            "node=" + node.id +
                ":traffic=" + traffic_name177(node.traffic) +
                ":temp_min_milli_c=" +
                std::to_string(node.temp_min_milli_c) +
                ":temp_max_milli_c=" +
                std::to_string(node.temp_max_milli_c) +
                ":basestation_temperature_milli_c=" +
                std::to_string(basestation.temperature_milli_c) +
                ":expected=ambient_inside_traffic_window"));
      }
    }
    // Link table.
    std::set<std::string> seen_links;
    std::set<std::string> seen_signatures;
    for (std::size_t s = 0; s < basestation.links.size(); ++s) {
      const Link177& link = basestation.links[s];
      if (!seen_links.insert(link.id).second) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::DuplicateLink, "link",
            basestation.id, link.id + ":id", i, s,
            "link=" + link.id +
                ":row=" + std::to_string(s) +
                ":duplicate_link_id"));
        continue;  // duplicate links not re-diagnosed
      }
      if (!seen_signatures
               .insert(detail::link_signature177(link))
               .second) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::DuplicateLink, "link",
            basestation.id, link.id + ":signature", i, s,
            "link=" + link.id + ":from_node=" +
                link.from_node + ":to_node=" +
                link.to_node + ":duplicate_signature"));
      }
      for (const detail::ParamDomain177& domain :
           detail::link_domains177(link)) {
        if (domain.value >= domain.lo &&
            domain.value <= domain.hi)
          continue;
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::ParameterOutOfRange, "link",
            basestation.id, link.id + ":" + domain.field, i, s,
            "link=" + link.id + ":" + domain.field +
                "=" + std::to_string(domain.value) + ":range=" +
                std::to_string(domain.lo) + ".." +
                std::to_string(domain.hi)));
      }
      std::string link_field;
      const std::string link_conflict =
          detail::link_conflict177(basestation, link,
                                      &link_field);
      if (!link_conflict.empty()) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::TopologyConflict, "link",
            basestation.id, link.id + ":" + link_field, i, s,
            "link=" + link.id + ":" + link_conflict));
      }
      std::string loss_field;
      const std::string loss =
          detail::packet_loss_conflict177(link,
                                          &loss_field);
      if (!loss.empty()) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::PacketLossConflict, "link",
            basestation.id, link.id + ":" + loss_field, i, s,
            "link=" + link.id + ":" + loss));
      }
      if (link.traffic_flow_milli_gb_day >
          link.throughput_capacity_milli_gb_day) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::CapacityExceeded, "link",
            basestation.id,
            link.id + ":throughput_capacity_milli_gb_day", i, s,
            "link=" + link.id +
                ":traffic_flow_milli_gb_day=" +
                std::to_string(link.traffic_flow_milli_gb_day) +
                ":throughput_capacity_milli_gb_day=" +
                std::to_string(
                    link.throughput_capacity_milli_gb_day)));
      }
      const bool from_missing =
          node_ids.find(link.from_node) == node_ids.end();
      const bool to_missing =
          node_ids.find(link.to_node) == node_ids.end();
      if (from_missing || to_missing) {
        out.push_back(detail::make_diagnostic177(
            DiagnosticKind177::DanglingNode, "link",
            basestation.id,
            link.id + ":" +
                (from_missing ? "from_node" : "to_node"),
            i, s,
            "link=" + link.id +
                ":from_node=" + link.from_node +
                ":to_node=" + link.to_node +
                ":expected=node_id_in_basestation"));
      }
    }
    const std::size_t components = component_count177(basestation);
    if (components > 1) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::DisconnectedComponent, "basestation",
          basestation.id, "components", i, 0,
          "components=" + std::to_string(components) +
              ":expected=one_connected_component"));
    }
    if (basestation.nodes.size() > state.max_nodes_per_basestation) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::CapacityExceeded, "basestation",
          basestation.id, "nodes", i, basestation.nodes.size(),
          "nodes=" + std::to_string(basestation.nodes.size()) +
              ":max_nodes_per_basestation=" +
              std::to_string(state.max_nodes_per_basestation)));
    }
    if (basestation.links.size() >
        state.max_links_per_basestation) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::CapacityExceeded, "basestation",
          basestation.id, "links", i, basestation.links.size(),
          "links=" +
              std::to_string(basestation.links.size()) +
              ":max_links_per_basestation=" +
              std::to_string(state.max_links_per_basestation)));
    }
    const std::int64_t total = total_length177(basestation);
    if (total > state.max_total_length_per_basestation) {
      out.push_back(detail::make_diagnostic177(
          DiagnosticKind177::CapacityExceeded, "basestation",
          basestation.id, "total_length", i, 0,
          "total_length_milli_km=" + std::to_string(total) +
              ":max_total_length_per_basestation=" +
              std::to_string(state.max_total_length_per_basestation)));
    }
  }
  return out;
}

inline std::size_t diagnostic_count177(const State177& state) {
  return diagnostics177(state).size();
}

// ---- Evaluation ------------------------------------
// Pure functions over authored data. A figure is
// withheld by name when a diagnostic makes it
// untrustworthy (duplicate row, parameter out of
// range, basestation_kind conflict, flow imbalance, any
// node or link defect, dangling node,
// isolated node, disconnected component, authored
// capacity bound); it is never guessed. An empty
// name does not withhold.
namespace detail {
inline std::string withheld_reason177(
    const State177& state, const std::string& basestation_id) {
  std::size_t rows = 0;
  for (const Basestation177& row : state.basestations)
    if (row.id == basestation_id) ++rows;
  if (rows > 1) return "DuplicateBasestationId";
  for (const Diagnostic177& diagnostic :
       diagnostics177(state)) {
    if (diagnostic.subject != basestation_id) continue;
    if (diagnostic.kind == DiagnosticKind177::EmptyBasestationName)
      continue;
    if (diagnostic.kind ==
        DiagnosticKind177::DuplicateBasestationId)
      continue;
    return diagnostic_kind_name177(diagnostic.kind);
  }
  return "";
}
}  // namespace detail

struct BasestationEvaluation177 {
  std::string basestation_id;
  bool known = false;
  bool withheld = true;
  BasestationKind177 kind = BasestationKind177::Micro;
  std::size_t node_count = 0;     // distinct nodes
  std::size_t link_count = 0;  // distinct links
  std::size_t component_count = 0;
  std::size_t baseband_unit_count = 0;
  std::size_t backhaul_gateway_count = 0;
  std::size_t subscriber_cluster_count = 0;
  std::size_t edge_cache_count = 0;
  std::int64_t total_net_traffic_flow_milli_gb_day = 0;
  std::int64_t total_stored_content_milli_gb = 0;
  std::int64_t total_cache_capacity_milli_gb = 0;
  std::int64_t storage_fill_permille = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_throughput_need_milli_gb_day = 0;
  std::int64_t mean_cooling_need_milli_hours_day = 0;
  std::size_t distinct_node_kind_count = 0;
  std::size_t distinct_link_kind_count = 0;
  std::size_t distinct_carrier_count = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_link_traffic_flow_milli_gb_day = 0;
  std::int64_t total_link_throughput_capacity_milli_gb_day = 0;
  std::int64_t mean_coverage_radius_milli_km = 0;
  std::int64_t mean_hop_count_milli = 0;
  std::int64_t traffic_residual_milli_gb_day = 0;
  std::int64_t demand_ratio_permille = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t health_permille = 0;
  std::string status;  // ok / named withheld reason
};

inline BasestationEvaluation177 evaluate_basestation177(
    const State177& state, const std::string& basestation_id) {
  BasestationEvaluation177 evaluation;
  evaluation.basestation_id = basestation_id;
  const Basestation177* basestation = state.find_basestation(basestation_id);
  if (basestation == nullptr) {
    evaluation.status = detail::err177(
        "EvaluationWithheld",
        "basestation=" + basestation_id + ":reason=UnknownBasestation");
    return evaluation;
  }
  evaluation.known = true;
  evaluation.kind = basestation->kind;
  evaluation.node_count = distinct_nodes177(*basestation).size();
  evaluation.link_count =
      distinct_links177(*basestation).size();
  evaluation.component_count = component_count177(*basestation);
  evaluation.baseband_unit_count =
      node_kind_count177(*basestation, NodeKind177::BasebandUnit);
  evaluation.backhaul_gateway_count =
      node_kind_count177(*basestation, NodeKind177::BackhaulGateway);
  evaluation.subscriber_cluster_count =
      node_kind_count177(*basestation, NodeKind177::SubscriberCluster);
  evaluation.edge_cache_count =
      node_kind_count177(*basestation, NodeKind177::EdgeCache);
  for (const Node177* node : distinct_nodes177(*basestation)) {
    evaluation.total_net_traffic_flow_milli_gb_day +=
        node->net_traffic_flow_milli_gb_day;
    evaluation.total_stored_content_milli_gb +=
        node->stored_content_milli_gb;
    evaluation.total_cache_capacity_milli_gb +=
        node->cache_capacity_milli_gb;
  }
  if (evaluation.total_cache_capacity_milli_gb > 0)
    evaluation.storage_fill_permille =
        evaluation.total_stored_content_milli_gb * 1000 /
        evaluation.total_cache_capacity_milli_gb;
  evaluation.mean_service_stage_milli =
      mean_service_stage177(*basestation);
  evaluation.total_throughput_need_milli_gb_day =
      total_throughput_need177(*basestation);
  evaluation.mean_cooling_need_milli_hours_day =
      mean_cooling_need177(*basestation);
  evaluation.distinct_node_kind_count =
      distinct_node_kind_count177(*basestation);
  evaluation.distinct_link_kind_count =
      distinct_link_kind_count177(*basestation);
  evaluation.distinct_carrier_count =
      distinct_carrier_count177(*basestation);
  evaluation.total_length_milli_km = total_length177(*basestation);
  evaluation.total_link_traffic_flow_milli_gb_day =
      total_link_traffic_flow177(*basestation);
  evaluation.total_link_throughput_capacity_milli_gb_day =
      total_link_throughput_capacity177(*basestation);
  evaluation.mean_coverage_radius_milli_km =
      mean_coverage_radius177(*basestation);
  evaluation.mean_hop_count_milli =
      mean_hop_count177(*basestation);
  evaluation.traffic_residual_milli_gb_day =
      traffic_residual177(*basestation);
  evaluation.demand_ratio_permille =
      demand_ratio_permille177(*basestation);
  evaluation.connectivity_permille =
      connectivity_permille177(*basestation);
  evaluation.health_permille = health_permille177(*basestation);
  const std::string reason =
      detail::withheld_reason177(state, basestation_id);
  if (!reason.empty()) {
    evaluation.withheld = true;
    evaluation.status = detail::err177(
        "EvaluationWithheld",
        "basestation=" + basestation_id + ":reason=" + reason);
  } else {
    evaluation.withheld = false;
    evaluation.status = "ok";
  }
  return evaluation;
}

// ---- Rows and summary ------------------------------
struct BasestationRow177 {
  std::string basestation_id;
  std::string name;
  std::string kind;
  std::int64_t site_area_milli_m2 = 0;
  std::int64_t backup_power_milli_kw = 0;
  std::int64_t daily_traffic_demand_milli_gb = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::size_t subscriber_cluster_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t connectivity_permille = 0;
  std::int64_t demand_ratio_permille = 0;
  std::string status;  // ok / first diagnostic kind
};

inline std::vector<BasestationRow177> basestation_rows177(
    const State177& state) {
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(state);
  std::vector<BasestationRow177> rows;
  std::set<std::string> seen;
  for (std::size_t i = 0; i < state.basestations.size(); ++i) {
    const Basestation177& basestation = state.basestations[i];
    BasestationRow177 row;
    row.basestation_id = basestation.id;
    row.name = basestation.name;
    row.kind = basestation_kind_name177(basestation.kind);
    row.site_area_milli_m2 = basestation.site_area_milli_m2;
    row.backup_power_milli_kw = basestation.backup_power_milli_kw;
    row.daily_traffic_demand_milli_gb =
        basestation.daily_traffic_demand_milli_gb;
    row.node_count = distinct_nodes177(basestation).size();
    row.link_count = distinct_links177(basestation).size();
    row.subscriber_cluster_count =
        node_kind_count177(basestation, NodeKind177::SubscriberCluster);
    row.mean_service_stage_milli =
        mean_service_stage177(basestation);
    row.connectivity_permille =
        connectivity_permille177(basestation);
    row.demand_ratio_permille =
        demand_ratio_permille177(basestation);
    row.status = "ok";
    for (const Diagnostic177& diagnostic : diagnostics) {
      if (diagnostic.subject == basestation.id &&
          diagnostic.index == i &&
          diagnostic.entity != "basestations") {
        row.status = diagnostic_kind_name177(diagnostic.kind);
        break;
      }
    }
    if (!seen.insert(basestation.id).second && row.status == "ok")
      row.status = "DuplicateBasestationId";
    rows.push_back(row);
  }
  return rows;
}

struct LinkRow177 {
  std::string basestation_id;
  std::string link_id;
  std::string kind;
  std::string carrier;
  std::string from_node;
  std::string to_node;
  std::int64_t length_milli_km = 0;
  std::int64_t coverage_radius_milli_km = 0;
  std::int64_t traffic_flow_milli_gb_day = 0;
  std::string status;
};

inline std::vector<LinkRow177> link_rows177(
    const State177& state) {
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(state);
  std::vector<LinkRow177> rows;
  std::set<std::string> seen_basestations;
  for (std::size_t i = 0; i < state.basestations.size(); ++i) {
    const Basestation177& basestation = state.basestations[i];
    const bool duplicate_basestation =
        !seen_basestations.insert(basestation.id).second;
    for (std::size_t s = 0; s < basestation.links.size(); ++s) {
      const Link177& link = basestation.links[s];
      LinkRow177 row;
      row.basestation_id = basestation.id;
      row.link_id = link.id;
      row.kind = link_kind_name177(link.kind);
      row.carrier = carrier_name177(link.carrier);
      row.from_node = link.from_node;
      row.to_node = link.to_node;
      row.length_milli_km = link.length_milli_km;
      row.coverage_radius_milli_km = link.coverage_radius_milli_km;
      row.traffic_flow_milli_gb_day = link.traffic_flow_milli_gb_day;
      row.status = duplicate_basestation ? "DuplicateBasestationId"
                                     : "ok";
      if (!duplicate_basestation) {
        for (const Diagnostic177& diagnostic : diagnostics) {
          if (diagnostic.entity == "link" &&
              diagnostic.subject == basestation.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name177(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct NodeRow177 {
  std::string basestation_id;
  std::string node_id;
  std::string kind;
  std::string traffic;
  std::int64_t service_stage_milli = 0;
  std::int64_t spectrum_share_milli_permille = 0;
  std::int64_t throughput_need_milli_gb_day = 0;
  std::int64_t cooling_need_milli_hours_day = 0;
  std::int64_t temp_min_milli_c = 0;
  std::int64_t temp_max_milli_c = 0;
  std::string status;
};

inline std::vector<NodeRow177> node_rows177(
    const State177& state) {
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(state);
  std::vector<NodeRow177> rows;
  std::set<std::string> seen_basestations;
  for (std::size_t i = 0; i < state.basestations.size(); ++i) {
    const Basestation177& basestation = state.basestations[i];
    const bool duplicate_basestation =
        !seen_basestations.insert(basestation.id).second;
    for (std::size_t s = 0; s < basestation.nodes.size(); ++s) {
      const Node177& node = basestation.nodes[s];
      NodeRow177 row;
      row.basestation_id = basestation.id;
      row.node_id = node.id;
      row.kind = node_kind_name177(node.kind);
      row.traffic = traffic_name177(node.traffic);
      row.service_stage_milli = node.service_stage_milli;
      row.spectrum_share_milli_permille =
          node.spectrum_share_milli_permille;
      row.throughput_need_milli_gb_day =
          node.throughput_need_milli_gb_day;
      row.cooling_need_milli_hours_day =
          node.cooling_need_milli_hours_day;
      row.temp_min_milli_c = node.temp_min_milli_c;
      row.temp_max_milli_c = node.temp_max_milli_c;
      row.status = duplicate_basestation ? "DuplicateBasestationId"
                                     : "ok";
      if (!duplicate_basestation) {
        for (const Diagnostic177& diagnostic : diagnostics) {
          if (diagnostic.entity == "node" &&
              diagnostic.subject == basestation.id &&
              diagnostic.index == i &&
              diagnostic.sub_index == s) {
            row.status =
                diagnostic_kind_name177(diagnostic.kind);
            break;
          }
        }
      }
      rows.push_back(row);
    }
  }
  return rows;
}

struct Summary177 {
  std::size_t basestation_count = 0;
  std::size_t distinct_basestation_count = 0;
  std::size_t node_count = 0;     // distinct basestations/nodes
  std::size_t link_count = 0;  // distinct links
  // Known contributions of distinct basestations (a
  // withheld basestation still contributes its authored
  // numbers here, as in road167; the per-basestation
  // evaluation is what withholds).
  std::int64_t total_daily_traffic_demand_milli_gb = 0;
  std::int64_t mean_daily_traffic_demand_milli_gb = 0;
  std::int64_t total_site_area_milli_m2 = 0;
  std::int64_t mean_site_area_milli_m2 = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t total_traffic_outbound_milli_gb_day = 0;
  std::int64_t total_traffic_inbound_milli_gb_day = 0;
  std::int64_t total_traffic_losses_milli_gb_day = 0;
  std::int64_t total_stored_content_milli_gb = 0;
  std::int64_t total_cache_capacity_milli_gb = 0;
  std::int64_t mean_temperature_milli_c = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t subscriber_cluster_count = 0;
  std::size_t edge_cache_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::int64_t total_throughput_need_milli_gb_day = 0;
  std::size_t withheld_basestation_count = 0;
  std::size_t diagnostic_count = 0;
  std::size_t basestation_diag_count = 0;
  std::size_t node_diag_count = 0;
  std::size_t link_diag_count = 0;
  std::size_t capacity_count = 0;
  std::string status = "ok";  // ok / diagnostics
};

inline Summary177 summary177(const State177& state) {
  Summary177 summary;
  summary.basestation_count = state.basestations.size();
  std::int64_t temperature_sum = 0;
  std::int64_t connectivity_sum = 0;
  std::int64_t service_stage_sum = 0;
  std::set<std::string> seen;
  for (const Basestation177& basestation : state.basestations) {
    if (!seen.insert(basestation.id).second) continue;
    ++summary.distinct_basestation_count;
    summary.node_count += distinct_nodes177(basestation).size();
    summary.link_count +=
        distinct_links177(basestation).size();
    summary.total_daily_traffic_demand_milli_gb +=
        basestation.daily_traffic_demand_milli_gb;
    summary.total_site_area_milli_m2 +=
        basestation.site_area_milli_m2;
    summary.total_length_milli_km += total_length177(basestation);
    summary.total_traffic_outbound_milli_gb_day +=
        basestation.traffic_outbound_milli_gb_day;
    summary.total_traffic_inbound_milli_gb_day +=
        basestation.traffic_inbound_milli_gb_day;
    summary.total_traffic_losses_milli_gb_day +=
        basestation.traffic_losses_milli_gb_day;
    for (const Node177* node : distinct_nodes177(basestation)) {
      summary.total_stored_content_milli_gb +=
          node->stored_content_milli_gb;
      summary.total_cache_capacity_milli_gb +=
          node->cache_capacity_milli_gb;
    }
    temperature_sum += basestation.temperature_milli_c;
    connectivity_sum += connectivity_permille177(basestation);
    summary.subscriber_cluster_count +=
        node_kind_count177(basestation, NodeKind177::SubscriberCluster);
    summary.edge_cache_count +=
        node_kind_count177(basestation, NodeKind177::EdgeCache);
    summary.total_throughput_need_milli_gb_day +=
        total_throughput_need177(basestation);
    for (const Node177* node : distinct_nodes177(basestation))
      if (node->kind == NodeKind177::EdgeCache)
        service_stage_sum += node->service_stage_milli;
    if (evaluate_basestation177(state, basestation.id).withheld)
      ++summary.withheld_basestation_count;
  }
  if (summary.distinct_basestation_count > 0) {
    const std::int64_t distinct =
        static_cast<std::int64_t>(summary.distinct_basestation_count);
    summary.mean_daily_traffic_demand_milli_gb =
        summary.total_daily_traffic_demand_milli_gb / distinct;
    summary.mean_site_area_milli_m2 =
        summary.total_site_area_milli_m2 / distinct;
    summary.mean_temperature_milli_c =
        temperature_sum / distinct;
    summary.mean_connectivity_permille =
        connectivity_sum / distinct;
  }
  if (summary.edge_cache_count > 0)
    summary.mean_service_stage_milli =
        service_stage_sum /
        static_cast<std::int64_t>(summary.edge_cache_count);
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(state);
  summary.diagnostic_count = diagnostics.size();
  for (const Diagnostic177& diagnostic : diagnostics) {
    if (diagnostic.kind == DiagnosticKind177::CapacityExceeded)
      ++summary.capacity_count;
    else if (diagnostic.entity == "link")
      ++summary.link_diag_count;
    else if (diagnostic.entity == "node")
      ++summary.node_diag_count;
    else
      ++summary.basestation_diag_count;
  }
  summary.status = diagnostics.empty() ? "ok" : "diagnostics";
  return summary;
}

// ---- Authored demo ---------------------------------
// Eleven basestation rows / ten distinct, 60 distinct
// nodes, 50 distinct links, exactly six
// diagnostics: broken_link authors a zero length
// on its backhaul_link link (ParameterOutOfRange);
// windowless_pico authors a uptime
// share under the pico window
// (BasestationKindConflict); imbalanced_micro
// authors traffic inbound above traffic outbound
// plus traffic losses (TrafficImbalance);
// dangling_micro authors a radio_link link
// into a node that does not
// exist (DanglingNode); disconnected_micro
// authors two touched components with no link
// between them (DisconnectedComponent); a
// duplicate north_macro row stands last
// (DuplicateBasestationId). north_macro,
// coastal_micro, harbor_pico,
// river_iot_gateway and mesh_relay_field are clean.
// Known total daily traffic demand 380000000
// milli GB, mean daily traffic demand 38000000,
// total site area 41450000 milli m2,
// total link length 218000
// milli km, mean temperature 13500 milli deg C
// and mean connectivity 814 permille over the
// ten distinct basestations; six evaluations are
// withheld by name. Healing clamps the length to
// the legal minimum, clamps the uptime share
// into the pico window, rebalances
// traffic outbound to traffic inbound minus traffic losses
// losses, repoints the dangling radio_link at
// the backhaul_gateway node, authors a placeholder
// connector link between the two components
// and drops the duplicate row (all disclosed):
// summary ok, ten basestations, 60 nodes, 51 links,
// total length 219001 milli km, total
// traffic outbound 390000000 milli GB per day,
// mean connectivity 856 permille.
inline State177 make_demo_state177() {
  State177 state;
  state.capacity = 64;
  state.max_nodes_per_basestation = 128;
  state.max_links_per_basestation = 256;
  state.max_total_length_per_basestation = 100000000;

  // Standard six-node / five-link basestation:
  // backhaul_gateway, power_unit, antenna_array,
  // subscriber_cluster, edge_cache (best_effort traffic,
  // stored service stage),
  // edge_cache and cooling_unit nodes; backhaul_link,
  // access_link, feeder_link (backhaul_link outside
  // feeder_link basestation kinds), connector and
  // radio_link links. Total length 23000
  // milli km.
  const auto standard = [](const char* id, BasestationKind177 kind,
                           std::int64_t coverage_span,
                           std::int64_t area,
                           std::int64_t backup_power,
                           std::int64_t demand,
                           std::int64_t capacity,
                           std::int64_t inbound,
                           std::int64_t traffic_outbound,
                           std::int64_t traffic_losses,
                           std::int64_t uptime_window,
                           std::int64_t temperature) {
    Basestation177 basestation = make_basestation177(
        id, id, kind, coverage_span, area, backup_power, demand,
        capacity, inbound, traffic_outbound, traffic_losses, uptime_window,
        temperature);
    const bool feeder_link_ok =
        kind == BasestationKind177::Micro ||
        kind == BasestationKind177::Pico ||
        kind == BasestationKind177::IotGateway ||
        kind == BasestationKind177::Femto;
    const bool mesh_relay = kind == BasestationKind177::MeshRelay;
    const std::int64_t share = mesh_relay ? 10000 : 20000;
    const std::int64_t packet_loss = 1000000 * share / 1000000;
    const Carrier177 main_carrier =
        mesh_relay ? Carrier177::MeshBand
             : (kind == BasestationKind177::Macro
                    ? Carrier177::HighBand
                    : Carrier177::LowBand);
    const Carrier177 connector_carrier =
        mesh_relay ? Carrier177::MeshBand : Carrier177::HighBand;
    basestation.nodes.push_back(make_node177(
        "backhaul_gateway_node", "BackhaulGateway", NodeKind177::BackhaulGateway,
        -12000000, 0, coverage_span, 5000000, 4000000));
    basestation.nodes.push_back(make_node177(
        "power_unit_node", "Power unit", NodeKind177::PowerUnit,
        -4000000, 0, coverage_span, 6000000, 0));
    basestation.nodes.push_back(make_node177(
        "antenna_array_node", "AntennaArray",
        NodeKind177::AntennaArray, 0, 0, coverage_span, 4000000, 0));
    basestation.nodes.push_back(make_node177(
        "subscriber_cluster", "Traffic antenna_array", NodeKind177::SubscriberCluster, 6000000, 0,
        coverage_span, 3000000, -2500000));
    basestation.nodes.push_back(make_node177(
        "edge_cache_node", "EdgeCache", NodeKind177::EdgeCache,
        -4000000, 6000000, 350000, 1000000, -500000, 2000000,
        4000000));
    basestation.nodes.push_back(make_node177(
        "cooling_unit_node", "CoolingUnit", NodeKind177::CoolingUnit, 10000000,
        0, coverage_span, 1000000, 0));
    basestation.links.push_back(make_link177(
        "inbound_backhaul", "Inbound backhaul link", LinkKind177::BackhaulLink,
        main_carrier, "backhaul_gateway_node", "power_unit_node", 12000, 2000,
        70000, coverage_span, share, 1000000, 2000000, packet_loss));
    basestation.links.push_back(make_link177(
        "access_link", "Access link",
        LinkKind177::AccessLink,
        mesh_relay ? Carrier177::MeshBand : Carrier177::MidBand,
        "power_unit_node", "antenna_array_node", 2000, 2000, 70000, coverage_span,
        share, 1000000, 2000000, packet_loss));
    basestation.links.push_back(make_link177(
        "subscriber_cluster_feed", "Traffic antenna_array feed",
        feeder_link_ok ? LinkKind177::FeederLink : LinkKind177::BackhaulLink,
        main_carrier, "antenna_array_node", "subscriber_cluster", 5000, 2000,
        70000, coverage_span, share, 1000000, 2000000, packet_loss));
    basestation.links.push_back(make_link177(
        "edge_cache_tie", "EdgeCache connector", LinkKind177::Connector,
        connector_carrier, "power_unit_node", "edge_cache_node", 3000, 2000,
        70000, coverage_span, share, 1000000, 2000000, packet_loss));
    basestation.links.push_back(make_link177(
        "cooling_unit_radio_link", "CoolingUnit air link", LinkKind177::RadioLink,
        mesh_relay ? Carrier177::MeshBand
             : (kind == BasestationKind177::Macro
                    ? Carrier177::MmwaveBand
                    : Carrier177::LowBand),
        "subscriber_cluster", "cooling_unit_node", 1000, 2000, 70000, coverage_span,
        share, 1000000, 2000000, packet_loss));
    return basestation;
  };

  Basestation177 north = standard(
      "north_macro", BasestationKind177::Macro, 220000,
      20000000, 50000, 80000000, 160000000, 90000000, 80000000,
      10000000, 300000, 12000);
  Basestation177 city = standard(
      "coastal_micro", BasestationKind177::Micro, 10000,
      5000000, 50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  Basestation177 campus = standard(
      "harbor_pico", BasestationKind177::Pico, 10000,
      200000, 50000, 20000000, 40000000, 24000000, 20000000,
      4000000, 600000, 15000);
  Basestation177 village = standard(
      "river_iot_gateway", BasestationKind177::IotGateway, 400,
      50000, 50000, 10000000, 20000000, 12000000, 10000000,
      2000000, 200000, 13000);
  Basestation177 mesh_relay_field = standard(
      "mesh_relay_field", BasestationKind177::MeshRelay, 500000, 400000, 120000,
      50000000, 100000000, 55000000, 50000000, 5000000, 400000,
      11000);
  Basestation177 broken = standard(
      "broken_link", BasestationKind177::Micro, 10000,
      4000000, 50000, 40000000, 80000000, 46000000, 40000000,
      6000000, 300000, 14000);
  broken.links[0].length_milli_km = 0;
  Basestation177 windowless = standard(
      "windowless_pico", BasestationKind177::Pico, 10000,
      300000, 50000, 15000000, 30000000, 17000000, 15000000,
      2000000, 0, 15000);
  Basestation177 imbalanced = standard(
      "imbalanced_micro", BasestationKind177::Micro,
      10000, 6000000, 50000, 45000000, 90000000, 60000000,
      45000000, 5000000, 300000, 14000);
  Basestation177 dangling = standard(
      "dangling_micro", BasestationKind177::Micro,
      10000, 3000000, 50000, 35000000, 70000000, 40000000,
      35000000, 5000000, 300000, 14000);
  dangling.links.push_back(make_link177(
      "ghost_radio_link", "Ghost air link", LinkKind177::RadioLink,
      Carrier177::LowBand, "power_unit_node", "ghost_node", 5000,
      2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  Basestation177 split = standard(
      "disconnected_micro", BasestationKind177::Micro,
      10000, 2500000, 50000, 25000000, 50000000, 28000000,
      25000000, 3000000, 300000, 13000);
  // Rewire into two touched components with four
  // links: backhaul_gateway/power_unit/antenna_array and
  // subscriber_cluster/edge_cache/cooling_unit (the
  // dangling basestation carries the sixth link, so the
  // demo still totals fifty links).
  split.links.erase(split.links.begin() + 2);
  split.links[2].from_node = "subscriber_cluster";
  split.links[2].to_node = "edge_cache_node";
  split.links[3].from_node = "edge_cache_node";
  split.links[3].to_node = "cooling_unit_node";

  state.basestations.push_back(north);
  state.basestations.push_back(city);
  state.basestations.push_back(campus);
  state.basestations.push_back(village);
  state.basestations.push_back(mesh_relay_field);
  state.basestations.push_back(broken);
  state.basestations.push_back(windowless);
  state.basestations.push_back(imbalanced);
  state.basestations.push_back(dangling);
  state.basestations.push_back(split);
  state.basestations.push_back(north);  // duplicate row
  return state;
}

// ---- Serialization ---------------------------------
namespace detail {
inline bool safe_byte177(unsigned char byte) {
  return (byte >= 'A' && byte <= 'Z') ||
         (byte >= 'a' && byte <= 'z') ||
         (byte >= '0' && byte <= '9') || byte == '.' ||
         byte == '_' || byte == '-';
}
inline std::string encode_text177(const std::string& text) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (char c : text) {
    const unsigned char byte = static_cast<unsigned char>(c);
    if (safe_byte177(byte)) {
      out += c;
    } else {
      out += '%';
      out += hex[byte >> 4];
      out += hex[byte & 0x0f];
    }
  }
  return out;
}
inline bool decode_text177(const std::string& encoded,
                           std::string* out) {
  std::string decoded;
  for (std::size_t i = 0; i < encoded.size();) {
    const char c = encoded[i];
    if (c != '%') {
      if (!safe_byte177(static_cast<unsigned char>(c)))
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
    if (safe_byte177(byte)) return false;
    decoded += static_cast<char>(byte);
    i += 3;
  }
  *out = decoded;
  return true;
}
inline std::vector<std::string> split_lines177(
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
inline std::vector<std::string> split_fields177(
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
inline bool field_value177(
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
inline bool parse_u64_177(const std::string& text,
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
inline bool parse_i64_177(const std::string& text,
                          std::int64_t* out) {
  if (text.empty() || text.size() > 20) return false;
  const bool negative = text[0] == '-';
  std::uint64_t digits = 0;
  if (!parse_u64_177(text.substr(negative ? 1 : 0), &digits))
    return false;
  if (digits > 9223372036854775807ULL) return false;
  const std::int64_t value =
      negative ? -static_cast<std::int64_t>(digits)
               : static_cast<std::int64_t>(digits);
  if (std::to_string(value) != text) return false;
  *out = value;
  return true;
}
inline bool parse_flag177(const std::string& text, bool* out) {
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
inline std::string malformed177(const std::string& where) {
  return err177("Malformed", where);
}
inline bool basestation_kind_from177(const std::string& name,
                             BasestationKind177* out) {
  const BasestationKind177 all[] = {
      BasestationKind177::Macro,   BasestationKind177::Micro,
      BasestationKind177::Pico, BasestationKind177::IotGateway,
      BasestationKind177::Emergency,     BasestationKind177::MeshRelay,
      BasestationKind177::Femto,    BasestationKind177::SatelliteGround};
  for (BasestationKind177 value : all)
    if (name == basestation_kind_name177(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool node_kind_from177(const std::string& name,
                              NodeKind177* out) {
  const NodeKind177 all[] = {
      NodeKind177::BasebandUnit,    NodeKind177::CoolingUnit,
      NodeKind177::AntennaArray,      NodeKind177::RfUnit,
      NodeKind177::PowerUnit, NodeKind177::BackhaulGateway,
      NodeKind177::SubscriberCluster,      NodeKind177::EdgeCache};
  for (NodeKind177 value : all)
    if (name == node_kind_name177(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool link_kind_from177(const std::string& name,
                                 LinkKind177* out) {
  const LinkKind177 all[] = {
      LinkKind177::BackhaulLink, LinkKind177::FeederLink,
      LinkKind177::Connector, LinkKind177::AccessLink,
      LinkKind177::PowerLink,   LinkKind177::RadioLink};
  for (LinkKind177 value : all)
    if (name == link_kind_name177(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool carrier_from177(const std::string& name,
                            Carrier177* out) {
  const Carrier177 all[] = {
      Carrier177::LowBand, Carrier177::MidBand,
      Carrier177::HighBand,  Carrier177::MmwaveBand,
      Carrier177::MeshBand,    Carrier177::IotBand};
  for (Carrier177 value : all)
    if (name == carrier_name177(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool traffic_from177(const std::string& name,
                         Traffic177* out) {
  const Traffic177 all[] = {
      Traffic177::Empty,   Traffic177::BestEffort,
      Traffic177::Priority,     Traffic177::Realtime,
      Traffic177::Buffered,  Traffic177::EncryptedTraffic,
      Traffic177::BulkTransfer, Traffic177::Signaling};
  for (Traffic177 value : all)
    if (name == traffic_name177(value)) {
      *out = value;
      return true;
    }
  return false;
}
inline bool parse_count_link177(const std::string& link,
                                const char* head,
                                std::uint64_t cap,
                                std::size_t* count,
                                std::string* error) {
  const std::string prefix = std::string(head) + " count=";
  if (link.compare(0, prefix.size(), prefix) != 0) {
    *error = malformed177(std::string(head) + "_count_link");
    return false;
  }
  std::uint64_t parsed = 0;
  if (!parse_u64_177(link.substr(prefix.size()), &parsed)) {
    *error = malformed177(std::string(head) + "_count_number");
    return false;
  }
  if (parsed > cap) {
    *error = malformed177(std::string(head) + "_count_range");
    return false;
  }
  *count = static_cast<std::size_t>(parsed);
  return true;
}
}  // namespace detail

inline std::string serialize177(const State177& state) {
  std::string out = "weftforge-basestation177 1\n";
  out += "settings authored_only=";
  out += state.authored_only ? "1" : "0";
  out += " capacity=" + std::to_string(state.capacity);
  out += " max_nodes_per_basestation=" +
         std::to_string(state.max_nodes_per_basestation);
  out += " max_links_per_basestation=" +
         std::to_string(state.max_links_per_basestation);
  out += " max_total_length_per_basestation=" +
         std::to_string(state.max_total_length_per_basestation);
  out += "\n";
  out += "basestations count=" +
         std::to_string(state.basestations.size()) + "\n";
  for (const Basestation177& basestation : state.basestations) {
    out += "basestation id=" + basestation.id;
    out += " name=" + detail::encode_text177(basestation.name);
    out += " basestation_kind=";
    out += basestation_kind_name177(basestation.kind);
    out += " coverage_span_milli_km=" +
           std::to_string(basestation.coverage_span_milli_km);
    out += " site_area_milli_m2=" +
           std::to_string(basestation.site_area_milli_m2);
    out += " backup_power_milli_kw=" +
           std::to_string(basestation.backup_power_milli_kw);
    out += " daily_traffic_demand_milli_gb=" +
           std::to_string(basestation.daily_traffic_demand_milli_gb);
    out += " daily_backhaul_capacity_milli_gb=" +
           std::to_string(
               basestation.daily_backhaul_capacity_milli_gb);
    out += " traffic_inbound_milli_gb_day=" +
           std::to_string(basestation.traffic_inbound_milli_gb_day);
    out += " traffic_outbound_milli_gb_day=" +
           std::to_string(basestation.traffic_outbound_milli_gb_day);
    out += " traffic_losses_milli_gb_day=" +
           std::to_string(basestation.traffic_losses_milli_gb_day);
    out += " uptime_share_milli_permille=" +
           std::to_string(basestation.uptime_share_milli_permille);
    out += " temperature_milli_c=" +
           std::to_string(basestation.temperature_milli_c);
    out += " nodes=" + std::to_string(basestation.nodes.size());
    out += " links=" +
           std::to_string(basestation.links.size());
    out += "\n";
    for (const Node177& node : basestation.nodes) {
      out += "node id=" + node.id;
      out += " name=" + detail::encode_text177(node.name);
      out += " kind=";
      out += node_kind_name177(node.kind);
      out += " x_milli_m=" + std::to_string(node.x_milli_m);
      out += " y_milli_m=" + std::to_string(node.y_milli_m);
      out += " spectrum_share_milli_permille=" +
             std::to_string(node.spectrum_share_milli_permille);
      out += " throughput_capacity_milli_gb_day=" +
             std::to_string(node.throughput_capacity_milli_gb_day);
      out += " net_traffic_flow_milli_gb_day=" +
             std::to_string(node.net_traffic_flow_milli_gb_day);
      out += " stored_content_milli_gb=" +
             std::to_string(node.stored_content_milli_gb);
      out += " cache_capacity_milli_gb=" +
             std::to_string(node.cache_capacity_milli_gb);
      out += " traffic=";
      out += traffic_name177(node.traffic);
      out += " service_stage_milli=" +
             std::to_string(node.service_stage_milli);
      out += " throughput_need_milli_gb_day=" +
             std::to_string(node.throughput_need_milli_gb_day);
      out += " cooling_need_milli_hours_day=" +
             std::to_string(
                 node.cooling_need_milli_hours_day);
      out += " temp_min_milli_c=" +
             std::to_string(node.temp_min_milli_c);
      out += " temp_max_milli_c=" +
             std::to_string(node.temp_max_milli_c);
      out += "\n";
    }
    for (const Link177& link : basestation.links) {
      out += "link id=" + link.id;
      out += " name=" + detail::encode_text177(link.name);
      out += " kind=";
      out += link_kind_name177(link.kind);
      out += " carrier=";
      out += carrier_name177(link.carrier);
      out += " from_node=" + link.from_node;
      out += " to_node=" + link.to_node;
      out += " length_milli_km=" +
             std::to_string(link.length_milli_km);
      out += " hop_count_milli=" +
             std::to_string(link.hop_count_milli);
      out += " channel_width_milli_mhz=" +
             std::to_string(link.channel_width_milli_mhz);
      out += " coverage_radius_milli_km=" +
             std::to_string(link.coverage_radius_milli_km);
      out += " packet_loss_share_milli_permille=" +
             std::to_string(link.packet_loss_share_milli_permille);
      out += " traffic_flow_milli_gb_day=" +
             std::to_string(link.traffic_flow_milli_gb_day);
      out += " throughput_capacity_milli_gb_day=" +
             std::to_string(link.throughput_capacity_milli_gb_day);
      out += " packet_loss_milli_gb_day=" +
             std::to_string(link.packet_loss_milli_gb_day);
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
inline std::string deserialize177(const std::string& text,
                                  State177* target) {
  if (target == nullptr)
    return detail::err177("NullTarget", "deserialize");
  const std::vector<std::string> links =
      detail::split_lines177(text);
  std::size_t at = 0;
  const auto next = [&links, &at]() -> std::string {
    return at < links.size() ? links[at++] : std::string();
  };
  if (next() != "weftforge-basestation177 1")
    return detail::malformed177("header");
  State177 candidate;
  {
    const std::vector<std::string> fields =
        detail::split_fields177(next());
    std::string authored;
    std::string capacity;
    std::string max_nodes;
    std::string max_links;
    std::string max_length;
    if (fields.size() != 6 || fields[0] != "settings" ||
        !detail::field_value177(fields, 1, "authored_only",
                                &authored) ||
        !detail::field_value177(fields, 2, "capacity",
                                &capacity) ||
        !detail::field_value177(fields, 3,
                                "max_nodes_per_basestation",
                                &max_nodes) ||
        !detail::field_value177(fields, 4,
                                "max_links_per_basestation",
                                &max_links) ||
        !detail::field_value177(
            fields, 5, "max_total_length_per_basestation",
            &max_length))
      return detail::malformed177("settings");
    bool authored_only = false;
    if (!detail::parse_flag177(authored, &authored_only))
      return detail::malformed177("settings_authored_only");
    if (!authored_only)
      return detail::err177("AuthoredOnlyRequired",
                            "authored_only=0");
    candidate.authored_only = true;
    std::uint64_t parsed = 0;
    if (!detail::parse_u64_177(capacity, &parsed) ||
        parsed > kMaxBasestations177)
      return detail::malformed177("settings_capacity");
    candidate.capacity = static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_177(max_nodes, &parsed) ||
        parsed > kMaxNodesPerBasestation177)
      return detail::malformed177("settings_max_nodes");
    candidate.max_nodes_per_basestation =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_u64_177(max_links, &parsed) ||
        parsed > kMaxLinksPerBasestation177)
      return detail::malformed177("settings_max_links");
    candidate.max_links_per_basestation =
        static_cast<std::size_t>(parsed);
    if (!detail::parse_i64_177(
            max_length, &candidate.max_total_length_per_basestation))
      return detail::malformed177("settings_max_length");
  }
  std::size_t basestation_count = 0;
  {
    std::string error;
    if (!detail::parse_count_link177(next(), "basestations",
                                     kMaxBasestations177,
                                     &basestation_count, &error))
      return error;
  }
  for (std::size_t i = 0; i < basestation_count; ++i) {
    const std::vector<std::string> fields =
        detail::split_fields177(next());
    if (fields.size() != 16 || fields[0] != "basestation")
      return detail::malformed177("basestation_shape");
    Basestation177 basestation;
    std::string value;
    if (!detail::field_value177(fields, 1, "id", &basestation.id))
      return detail::malformed177("basestation_id_field");
    if (!detail::field_value177(fields, 2, "name", &value) ||
        !detail::decode_text177(value, &basestation.name))
      return detail::malformed177("basestation_name_escape");
    if (!detail::field_value177(fields, 3, "basestation_kind",
                                &value) ||
        !detail::basestation_kind_from177(value, &basestation.kind))
      return detail::malformed177("basestation_kind");
    const auto number = [&fields, &value](
                            std::size_t at_field,
                            const char* key,
                            std::int64_t* out) {
      return detail::field_value177(fields, at_field, key,
                                    &value) &&
             detail::parse_i64_177(value, out);
    };
    if (!number(4, "coverage_span_milli_km",
                &basestation.coverage_span_milli_km))
      return detail::malformed177("basestation_coverage_span");
    if (!number(5, "site_area_milli_m2",
                &basestation.site_area_milli_m2))
      return detail::malformed177("basestation_site_area");
    if (!number(6, "backup_power_milli_kw",
                &basestation.backup_power_milli_kw))
      return detail::malformed177("basestation_annual_backup_power");
    if (!number(7, "daily_traffic_demand_milli_gb",
                &basestation.daily_traffic_demand_milli_gb))
      return detail::malformed177("basestation_daily_traffic_demand");
    if (!number(8, "daily_backhaul_capacity_milli_gb",
                &basestation.daily_backhaul_capacity_milli_gb))
      return detail::malformed177("basestation_daily_backhaul_capacity");
    if (!number(9, "traffic_inbound_milli_gb_day",
                &basestation.traffic_inbound_milli_gb_day))
      return detail::malformed177("basestation_traffic_inbound");
    if (!number(10, "traffic_outbound_milli_gb_day",
                &basestation.traffic_outbound_milli_gb_day))
      return detail::malformed177("basestation_traffic_outbound");
    if (!number(11, "traffic_losses_milli_gb_day",
                &basestation.traffic_losses_milli_gb_day))
      return detail::malformed177("basestation_traffic_losses");
    if (!number(12, "uptime_share_milli_permille",
                &basestation.uptime_share_milli_permille))
      return detail::malformed177("basestation_uptime_share");
    if (!number(13, "temperature_milli_c",
                &basestation.temperature_milli_c))
      return detail::malformed177("basestation_temperature");
    std::uint64_t node_count = 0;
    if (!detail::field_value177(fields, 14, "nodes", &value) ||
        !detail::parse_u64_177(value, &node_count) ||
        node_count > kMaxNodesPerBasestation177)
      return detail::malformed177("basestation_node_count");
    std::uint64_t link_count = 0;
    if (!detail::field_value177(fields, 15, "links",
                                &value) ||
        !detail::parse_u64_177(value, &link_count) ||
        link_count > kMaxLinksPerBasestation177)
      return detail::malformed177("basestation_link_count");
    for (std::uint64_t s = 0; s < node_count; ++s) {
      const std::vector<std::string> node_fields =
          detail::split_fields177(next());
      if (node_fields.size() != 17 || node_fields[0] != "node")
        return detail::malformed177("node_shape");
      Node177 node;
      if (!detail::field_value177(node_fields, 1, "id",
                                  &node.id))
        return detail::malformed177("node_id_field");
      if (!detail::field_value177(node_fields, 2, "name",
                                  &value) ||
          !detail::decode_text177(value, &node.name))
        return detail::malformed177("node_name_escape");
      if (!detail::field_value177(node_fields, 3, "kind",
                                  &value) ||
          !detail::node_kind_from177(value, &node.kind))
        return detail::malformed177("node_kind");
      const auto node_number =
          [&node_fields, &value](std::size_t at_field,
                                 const char* key,
                                 std::int64_t* out) {
            return detail::field_value177(node_fields, at_field,
                                          key, &value) &&
                   detail::parse_i64_177(value, out);
          };
      if (!node_number(4, "x_milli_m", &node.x_milli_m))
        return detail::malformed177("node_x");
      if (!node_number(5, "y_milli_m", &node.y_milli_m))
        return detail::malformed177("node_y");
      if (!node_number(6, "spectrum_share_milli_permille",
                       &node.spectrum_share_milli_permille))
        return detail::malformed177("node_spectrum_share");
      if (!node_number(7, "throughput_capacity_milli_gb_day",
                       &node.throughput_capacity_milli_gb_day))
        return detail::malformed177("node_flow_capacity");
      if (!node_number(8, "net_traffic_flow_milli_gb_day",
                       &node.net_traffic_flow_milli_gb_day))
        return detail::malformed177("node_net_flow");
      if (!node_number(9, "stored_content_milli_gb",
                       &node.stored_content_milli_gb))
        return detail::malformed177("node_stored_content");
      if (!node_number(10, "cache_capacity_milli_gb",
                       &node.cache_capacity_milli_gb))
        return detail::malformed177("node_cache_capacity");
      if (!detail::field_value177(node_fields, 11, "traffic",
                                  &value) ||
          !detail::traffic_from177(value, &node.traffic))
        return detail::malformed177("node_traffic");
      if (!node_number(12, "service_stage_milli",
                       &node.service_stage_milli))
        return detail::malformed177("node_service_stage");
      if (!node_number(13, "throughput_need_milli_gb_day",
                       &node.throughput_need_milli_gb_day))
        return detail::malformed177("node_throughput_need");
      if (!node_number(14, "cooling_need_milli_hours_day",
                       &node.cooling_need_milli_hours_day))
        return detail::malformed177("node_cooling_need");
      if (!node_number(15, "temp_min_milli_c",
                       &node.temp_min_milli_c))
        return detail::malformed177("node_temp_min");
      if (!node_number(16, "temp_max_milli_c",
                       &node.temp_max_milli_c))
        return detail::malformed177("node_temp_max");
      basestation.nodes.push_back(node);
    }
    for (std::uint64_t s = 0; s < link_count; ++s) {
      const std::vector<std::string> link_fields =
          detail::split_fields177(next());
      if (link_fields.size() != 15 ||
          link_fields[0] != "link")
        return detail::malformed177("link_shape");
      Link177 link;
      if (!detail::field_value177(link_fields, 1, "id",
                                  &link.id))
        return detail::malformed177("link_id_field");
      if (!detail::field_value177(link_fields, 2, "name",
                                  &value) ||
          !detail::decode_text177(value, &link.name))
        return detail::malformed177("link_name_escape");
      if (!detail::field_value177(link_fields, 3, "kind",
                                  &value) ||
          !detail::link_kind_from177(value, &link.kind))
        return detail::malformed177("link_kind");
      if (!detail::field_value177(link_fields, 4, "carrier",
                                  &value) ||
          !detail::carrier_from177(value, &link.carrier))
        return detail::malformed177("link_carrier");
      if (!detail::field_value177(link_fields, 5,
                                  "from_node",
                                  &link.from_node))
        return detail::malformed177("link_from_node_field");
      if (!detail::field_value177(link_fields, 6, "to_node",
                                  &link.to_node))
        return detail::malformed177("link_to_node_field");
      const auto link_number =
          [&link_fields, &value](std::size_t at_field,
                                    const char* key,
                                    std::int64_t* out) {
            return detail::field_value177(link_fields,
                                          at_field, key,
                                          &value) &&
                   detail::parse_i64_177(value, out);
          };
      if (!link_number(7, "length_milli_km",
                          &link.length_milli_km))
        return detail::malformed177("link_length");
      if (!link_number(8, "hop_count_milli",
                          &link.hop_count_milli))
        return detail::malformed177("link_hop_count");
      if (!link_number(9, "channel_width_milli_mhz",
                          &link.channel_width_milli_mhz))
        return detail::malformed177("link_section");
      if (!link_number(10, "coverage_radius_milli_km",
                          &link.coverage_radius_milli_km))
        return detail::malformed177("link_pressure_rating");
      if (!link_number(11, "packet_loss_share_milli_permille",
                          &link.packet_loss_share_milli_permille))
        return detail::malformed177("link_packet_packet_loss_share");
      if (!link_number(12, "traffic_flow_milli_gb_day",
                          &link.traffic_flow_milli_gb_day))
        return detail::malformed177("link_flow");
      if (!link_number(13, "throughput_capacity_milli_gb_day",
                          &link.throughput_capacity_milli_gb_day))
        return detail::malformed177("link_flow_capacity");
      if (!link_number(14, "packet_loss_milli_gb_day",
                          &link.packet_loss_milli_gb_day))
        return detail::malformed177("link_packet_loss");
      basestation.links.push_back(link);
    }
    candidate.basestations.push_back(basestation);
  }
  if (next() != "end") return detail::malformed177("missing_end");
  if (at != links.size()) return detail::malformed177("trailing");
  const std::string error = validate_state177(candidate);
  if (!error.empty()) return error;
  candidate.last_error = target->last_error;
  candidate.last_status = target->last_status;
  *target = std::move(candidate);
  return "";
}

// ---- Transactional edits ---------------------------
namespace detail {
inline std::string diagnostic_identity177(
    const Diagnostic177& diagnostic) {
  return std::string(diagnostic_kind_name177(diagnostic.kind)) +
         "|" + diagnostic.entity + "|" + diagnostic.subject +
         "|" + diagnostic.reference;
}
inline std::string commit177(State177* state,
                             State177 candidate) {
  const std::string error = validate_state177(candidate);
  if (!error.empty()) return error;
  std::map<std::string, std::size_t> before;
  for (const Diagnostic177& diagnostic : diagnostics177(*state))
    ++before[diagnostic_identity177(diagnostic)];
  for (const Diagnostic177& diagnostic :
       diagnostics177(candidate)) {
    const std::string identity =
        diagnostic_identity177(diagnostic);
    const auto found = before.find(identity);
    if (found == before.end() || found->second == 0)
      return err177("EditCreatesDiagnostic", diagnostic.detail);
    --found->second;
  }
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Basestation177* mutable_basestation177(State177* state,
                                      const std::string& id) {
  for (Basestation177& basestation : state->basestations)
    if (basestation.id == id) return &basestation;
  return nullptr;
}
inline Node177* mutable_node177(Basestation177* basestation,
                                const std::string& node_id) {
  for (Node177& node : basestation->nodes)
    if (node.id == node_id) return &node;
  return nullptr;
}
inline Link177* mutable_link177(
    Basestation177* basestation, const std::string& link_id) {
  for (Link177& link : basestation->links)
    if (link.id == link_id) return &link;
  return nullptr;
}
inline std::string basestation_unknown177(const std::string& id) {
  return err177("BasestationUnknown", "basestation=" + id);
}
inline std::string node_unknown177(const std::string& id,
                                   const std::string& node_id) {
  return err177("NodeUnknown",
                "basestation=" + id + ":node=" + node_id);
}
inline std::string link_unknown177(
    const std::string& id, const std::string& link_id) {
  return err177("LinkUnknown",
                "basestation=" + id + ":link=" + link_id);
}
}  // namespace detail

inline std::string add_basestation177(State177* state,
                                  const Basestation177& basestation) {
  if (state == nullptr)
    return detail::err177("NullTarget", "add_basestation");
  State177 candidate = *state;
  candidate.basestations.push_back(basestation);
  return detail::commit177(state, std::move(candidate));
}

inline std::string remove_basestation177(State177* state,
                                     const std::string& id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "remove_basestation");
  if (state->find_basestation(id) == nullptr)
    return detail::basestation_unknown177(id);
  State177 candidate = *state;
  candidate.basestations.erase(
      std::remove_if(candidate.basestations.begin(),
                     candidate.basestations.end(),
                     [&id](const Basestation177& basestation) {
                       return basestation.id == id;
                     }),
      candidate.basestations.end());
  return detail::commit177(state, std::move(candidate));
}

inline std::string rename_basestation_id177(
    State177* state, const std::string& id,
    const std::string& new_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "rename_basestation_id");
  if (state->find_basestation(id) == nullptr)
    return detail::basestation_unknown177(id);
  State177 candidate = *state;
  detail::mutable_basestation177(&candidate, id)->id = new_id;
  return detail::commit177(state, std::move(candidate));
}

inline std::string set_basestation_name177(State177* state,
                                       const std::string& id,
                                       const std::string& name) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_basestation_name");
  if (state->find_basestation(id) == nullptr)
    return detail::basestation_unknown177(id);
  State177 candidate = *state;
  detail::mutable_basestation177(&candidate, id)->name = name;
  return detail::commit177(state, std::move(candidate));
}

// Basestation kind and every basestation parameter atomically,
// so no intermediate BasestationKindConflict or
// TrafficImbalance is created.
inline std::string set_basestation_params177(
    State177* state, const std::string& id, BasestationKind177 kind,
    std::int64_t coverage_span_milli_km,
    std::int64_t site_area_milli_m2,
    std::int64_t backup_power_milli_kw,
    std::int64_t daily_traffic_demand_milli_gb,
    std::int64_t daily_backhaul_capacity_milli_gb,
    std::int64_t traffic_inbound_milli_gb_day,
    std::int64_t traffic_outbound_milli_gb_day,
    std::int64_t traffic_losses_milli_gb_day,
    std::int64_t uptime_share_milli_permille,
    std::int64_t temperature_milli_c) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_basestation_params");
  if (state->find_basestation(id) == nullptr)
    return detail::basestation_unknown177(id);
  State177 candidate = *state;
  Basestation177* basestation = detail::mutable_basestation177(&candidate, id);
  basestation->kind = kind;
  basestation->coverage_span_milli_km = coverage_span_milli_km;
  basestation->site_area_milli_m2 = site_area_milli_m2;
  basestation->backup_power_milli_kw = backup_power_milli_kw;
  basestation->daily_traffic_demand_milli_gb =
      daily_traffic_demand_milli_gb;
  basestation->daily_backhaul_capacity_milli_gb =
      daily_backhaul_capacity_milli_gb;
  basestation->traffic_inbound_milli_gb_day = traffic_inbound_milli_gb_day;
  basestation->traffic_outbound_milli_gb_day = traffic_outbound_milli_gb_day;
  basestation->traffic_losses_milli_gb_day =
      traffic_losses_milli_gb_day;
  basestation->uptime_share_milli_permille =
      uptime_share_milli_permille;
  basestation->temperature_milli_c = temperature_milli_c;
  return detail::commit177(state, std::move(candidate));
}

inline std::string add_node177(State177* state,
                               const std::string& basestation_id,
                               const Node177& node) {
  if (state == nullptr)
    return detail::err177("NullTarget", "add_node");
  if (state->find_basestation(basestation_id) == nullptr)
    return detail::basestation_unknown177(basestation_id);
  State177 candidate = *state;
  detail::mutable_basestation177(&candidate, basestation_id)
      ->nodes.push_back(node);
  return detail::commit177(state, std::move(candidate));
}

inline std::string remove_node177(State177* state,
                                  const std::string& basestation_id,
                                  const std::string& node_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "remove_node");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_node(node_id) == nullptr)
    return detail::node_unknown177(basestation_id, node_id);
  State177 candidate = *state;
  Basestation177* target =
      detail::mutable_basestation177(&candidate, basestation_id);
  target->nodes.erase(
      std::remove_if(target->nodes.begin(), target->nodes.end(),
                     [&node_id](const Node177& node) {
                       return node.id == node_id;
                     }),
      target->nodes.end());
  return detail::commit177(state, std::move(candidate));
}

// Renaming a node rewrites link node
// references to it in the same basestation, in the
// same candidate.
inline std::string rename_node_id177(
    State177* state, const std::string& basestation_id,
    const std::string& node_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "rename_node_id");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_node(node_id) == nullptr)
    return detail::node_unknown177(basestation_id, node_id);
  State177 candidate = *state;
  Basestation177* target =
      detail::mutable_basestation177(&candidate, basestation_id);
  detail::mutable_node177(target, node_id)->id = new_id;
  for (Link177& link : target->links) {
    if (link.from_node == node_id)
      link.from_node = new_id;
    if (link.to_node == node_id) link.to_node = new_id;
  }
  return detail::commit177(state, std::move(candidate));
}

// Kind and every node parameter atomically.
inline std::string set_node177(State177* state,
                               const std::string& basestation_id,
                               const Node177& node) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_node");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_node(node.id) == nullptr)
    return detail::node_unknown177(basestation_id, node.id);
  State177 candidate = *state;
  *detail::mutable_node177(
      detail::mutable_basestation177(&candidate, basestation_id),
      node.id) = node;
  return detail::commit177(state, std::move(candidate));
}

inline std::string add_link177(State177* state,
                                  const std::string& basestation_id,
                                  const Link177& link) {
  if (state == nullptr)
    return detail::err177("NullTarget", "add_link");
  if (state->find_basestation(basestation_id) == nullptr)
    return detail::basestation_unknown177(basestation_id);
  State177 candidate = *state;
  detail::mutable_basestation177(&candidate, basestation_id)
      ->links.push_back(link);
  return detail::commit177(state, std::move(candidate));
}

inline std::string remove_link177(
    State177* state, const std::string& basestation_id,
    const std::string& link_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "remove_link");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_link(link_id) == nullptr)
    return detail::link_unknown177(basestation_id, link_id);
  State177 candidate = *state;
  Basestation177* target =
      detail::mutable_basestation177(&candidate, basestation_id);
  target->links.erase(
      std::remove_if(target->links.begin(),
                     target->links.end(),
                     [&link_id](const Link177& link) {
                       return link.id == link_id;
                     }),
      target->links.end());
  return detail::commit177(state, std::move(candidate));
}

inline std::string rename_link_id177(
    State177* state, const std::string& basestation_id,
    const std::string& link_id, const std::string& new_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "rename_link_id");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_link(link_id) == nullptr)
    return detail::link_unknown177(basestation_id, link_id);
  State177 candidate = *state;
  detail::mutable_link177(
      detail::mutable_basestation177(&candidate, basestation_id),
      link_id)
      ->id = new_id;
  return detail::commit177(state, std::move(candidate));
}

// Kind, carrier, nodes and every link
// parameter atomically, so no intermediate
// TopologyConflict or PacketLossConflict is
// created.
inline std::string set_link177(State177* state,
                                  const std::string& basestation_id,
                                  const Link177& link) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_link");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_link(link.id) == nullptr)
    return detail::link_unknown177(basestation_id, link.id);
  State177 candidate = *state;
  *detail::mutable_link177(
      detail::mutable_basestation177(&candidate, basestation_id),
      link.id) = link;
  return detail::commit177(state, std::move(candidate));
}

inline std::string swap_link177(State177* state,
                                   const std::string& basestation_id,
                                   const std::string& first_id,
                                   const std::string& second_id) {
  if (state == nullptr)
    return detail::err177("NullTarget", "swap_link");
  const Basestation177* basestation = state->find_basestation(basestation_id);
  if (basestation == nullptr)
    return detail::basestation_unknown177(basestation_id);
  if (basestation->find_link(first_id) == nullptr)
    return detail::link_unknown177(basestation_id, first_id);
  if (basestation->find_link(second_id) == nullptr)
    return detail::link_unknown177(basestation_id, second_id);
  State177 candidate = *state;
  Basestation177* target =
      detail::mutable_basestation177(&candidate, basestation_id);
  std::size_t first = 0;
  std::size_t second = 0;
  for (std::size_t s = 0; s < target->links.size(); ++s) {
    if (target->links[s].id == first_id) first = s;
    if (target->links[s].id == second_id) second = s;
  }
  std::swap(target->links[first], target->links[second]);
  return detail::commit177(state, std::move(candidate));
}

inline std::string set_capacity177(State177* state,
                                   std::size_t capacity) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_capacity");
  State177 candidate = *state;
  candidate.capacity = capacity;
  return detail::commit177(state, std::move(candidate));
}

inline std::string set_limits177(
    State177* state, std::size_t max_nodes_per_basestation,
    std::size_t max_links_per_basestation,
    std::int64_t max_total_length_per_basestation) {
  if (state == nullptr)
    return detail::err177("NullTarget", "set_limits");
  State177 candidate = *state;
  candidate.max_nodes_per_basestation = max_nodes_per_basestation;
  candidate.max_links_per_basestation = max_links_per_basestation;
  candidate.max_total_length_per_basestation =
      max_total_length_per_basestation;
  return detail::commit177(state, std::move(candidate));
}

inline std::string load_demo177(State177* state) {
  if (state == nullptr)
    return detail::err177("NullTarget", "load_demo");
  State177 candidate = make_demo_state177();
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}

inline std::string clear177(State177* state) {
  if (state == nullptr)
    return detail::err177("NullTarget", "clear");
  State177 candidate = *state;
  candidate.basestations.clear();
  return detail::commit177(state, std::move(candidate));
}

// ---- Heal ------------------------------------------
// Heal the first diagnostic, one at a time. Every
// heal strictly reduces the diagnostic count;
// placeholder values are disclosed in the healed
// link. Fixes that would create a knock-on
// diagnostic (a basestation_kind clamp unbalancing flow, a
// link clamp breaking loss time, a connector
// landing on a cooling_unit) settle the affected
// authored figures in the same heal, disclosed,
// so the count still strictly drops.
namespace detail {
inline std::int64_t* basestation_field177(
    Basestation177* basestation, const std::string& field) {
  if (field == "coverage_span_milli_km")
    return &basestation->coverage_span_milli_km;
  if (field == "site_area_milli_m2")
    return &basestation->site_area_milli_m2;
  if (field == "backup_power_milli_kw")
    return &basestation->backup_power_milli_kw;
  if (field == "daily_traffic_demand_milli_gb")
    return &basestation->daily_traffic_demand_milli_gb;
  if (field == "daily_backhaul_capacity_milli_gb")
    return &basestation->daily_backhaul_capacity_milli_gb;
  if (field == "traffic_inbound_milli_gb_day")
    return &basestation->traffic_inbound_milli_gb_day;
  if (field == "traffic_outbound_milli_gb_day")
    return &basestation->traffic_outbound_milli_gb_day;
  if (field == "traffic_losses_milli_gb_day")
    return &basestation->traffic_losses_milli_gb_day;
  if (field == "uptime_share_milli_permille")
    return &basestation->uptime_share_milli_permille;
  if (field == "temperature_milli_c")
    return &basestation->temperature_milli_c;
  return nullptr;
}
inline std::int64_t* node_field177(Node177* node,
                                   const std::string& field) {
  if (field == "x_milli_m") return &node->x_milli_m;
  if (field == "y_milli_m") return &node->y_milli_m;
  if (field == "spectrum_share_milli_permille")
    return &node->spectrum_share_milli_permille;
  if (field == "throughput_capacity_milli_gb_day")
    return &node->throughput_capacity_milli_gb_day;
  if (field == "net_traffic_flow_milli_gb_day")
    return &node->net_traffic_flow_milli_gb_day;
  if (field == "stored_content_milli_gb")
    return &node->stored_content_milli_gb;
  if (field == "cache_capacity_milli_gb")
    return &node->cache_capacity_milli_gb;
  if (field == "service_stage_milli")
    return &node->service_stage_milli;
  if (field == "throughput_need_milli_gb_day")
    return &node->throughput_need_milli_gb_day;
  if (field == "cooling_need_milli_hours_day")
    return &node->cooling_need_milli_hours_day;
  if (field == "temp_min_milli_c")
    return &node->temp_min_milli_c;
  if (field == "temp_max_milli_c")
    return &node->temp_max_milli_c;
  return nullptr;
}
inline std::int64_t* link_field177(
    Link177* link, const std::string& field) {
  if (field == "length_milli_km")
    return &link->length_milli_km;
  if (field == "hop_count_milli")
    return &link->hop_count_milli;
  if (field == "channel_width_milli_mhz") return &link->channel_width_milli_mhz;
  if (field == "coverage_radius_milli_km")
    return &link->coverage_radius_milli_km;
  if (field == "packet_loss_share_milli_permille")
    return &link->packet_loss_share_milli_permille;
  if (field == "traffic_flow_milli_gb_day")
    return &link->traffic_flow_milli_gb_day;
  if (field == "throughput_capacity_milli_gb_day")
    return &link->throughput_capacity_milli_gb_day;
  if (field == "packet_loss_milli_gb_day")
    return &link->packet_loss_milli_gb_day;
  return nullptr;
}
// Rebalance authored traffic exactly: traffic outbound
// use takes traffic inbound minus traffic losses;
// traffic losses above traffic inbound are trimmed to
// traffic inbound with zero traffic outbound.
inline void rebalance_traffic177(Basestation177* basestation) {
  basestation->traffic_inbound_milli_gb_day = clamp177(
      basestation->traffic_inbound_milli_gb_day, 0,
      kMaxTrafficMilliGbDay177);
  basestation->traffic_losses_milli_gb_day = clamp177(
      basestation->traffic_losses_milli_gb_day, 0,
      kMaxTrafficMilliGbDay177);
  if (basestation->traffic_losses_milli_gb_day >
      basestation->traffic_inbound_milli_gb_day)
    basestation->traffic_losses_milli_gb_day =
        basestation->traffic_inbound_milli_gb_day;
  basestation->traffic_outbound_milli_gb_day =
      basestation->traffic_inbound_milli_gb_day -
      basestation->traffic_losses_milli_gb_day;
}
// Clamp the basestation_kind-window fields into the
// window, rebalance traffic, raise daily capacity
// to the authored daily demand and raise link
// coverage radiuss to a raised basestation
// length,
// so a basestation heal creates no BasestationKindConflict,
// TrafficImbalance, CapacityExceeded or rating
// TopologyConflict.
inline void settle_basestation177(Basestation177* basestation) {
  const BasestationKindRange177 range =
      basestation_kind_range177(basestation->kind);
  basestation->site_area_milli_m2 = clamp177(
      basestation->site_area_milli_m2, range.area_lo,
      range.area_hi);
  basestation->backup_power_milli_kw = clamp177(
      basestation->backup_power_milli_kw, range.backup_power_lo,
      range.backup_power_hi);
  basestation->uptime_share_milli_permille = clamp177(
      basestation->uptime_share_milli_permille, range.uptime_window_lo,
      range.uptime_window_hi);
  basestation->coverage_span_milli_km = clamp177(
      basestation->coverage_span_milli_km, range.length_lo,
      range.length_hi);
  basestation->temperature_milli_c = clamp177(
      basestation->temperature_milli_c, range.temperature_lo,
      range.temperature_hi);
  rebalance_traffic177(basestation);
  if (basestation->daily_traffic_demand_milli_gb >
      basestation->daily_backhaul_capacity_milli_gb) {
    basestation->daily_backhaul_capacity_milli_gb =
        std::min<std::int64_t>(
            kMaxDailyTrafficMilliGb177,
            basestation->daily_traffic_demand_milli_gb);
    if (basestation->daily_traffic_demand_milli_gb >
        basestation->daily_backhaul_capacity_milli_gb)
      basestation->daily_traffic_demand_milli_gb =
          basestation->daily_backhaul_capacity_milli_gb;
  }
  for (Link177& link : basestation->links)
    if (link.coverage_radius_milli_km >= 0 &&
        link.coverage_radius_milli_km <
            basestation->coverage_span_milli_km)
      link.coverage_radius_milli_km =
          basestation->coverage_span_milli_km;
  // Widen traffic temperature windows to the
  // settled ambient temperature so a basestation heal
  // creates no TemperatureConflict.
  for (Node177& node : basestation->nodes) {
    if (node.temp_min_milli_c > node.temp_max_milli_c)
      std::swap(node.temp_min_milli_c,
                node.temp_max_milli_c);
    if (node.kind == NodeKind177::EdgeCache &&
        node.traffic != Traffic177::Empty) {
      if (basestation->temperature_milli_c <
          node.temp_min_milli_c)
        node.temp_min_milli_c = basestation->temperature_milli_c;
      if (basestation->temperature_milli_c >
          node.temp_max_milli_c)
        node.temp_max_milli_c = basestation->temperature_milli_c;
    }
  }
}
// Settle a node net traffic flow / edge_cache / traffic
// state: clamp domains, net traffic flow sign matches
// the kind, net traffic flow within throughput capacity,
// stored content only on a edge_cache node and
// never above edge_cache capacity, traffic-class definition
// matches the kind, spectrum_share settled out
// of congestion and buffer_saturation, temperature
// window ordered, so a node heal creates no
// knock-on TopologyConflict, CapacityExceeded,
// CongestionRisk, BufferSaturationRisk or
// TemperatureConflict.
inline void settle_node177(
    Node177* node,
    BasestationKind177 basestation_kind =
        BasestationKind177::Micro) {
  node->x_milli_m = clamp177(node->x_milli_m,
                            -kMaxCoordinateMilliM177,
                            kMaxCoordinateMilliM177);
  node->y_milli_m = clamp177(node->y_milli_m,
                            -kMaxCoordinateMilliM177,
                            kMaxCoordinateMilliM177);
  node->spectrum_share_milli_permille = clamp177(
      node->spectrum_share_milli_permille,
      kMinSpectrumShareMilliPermille177,
      kMaxSpectrumShareMilliPermille177);
  node->throughput_capacity_milli_gb_day = clamp177(
      node->throughput_capacity_milli_gb_day, 0,
      kMaxNodeLineCapacityMilliGbDay177);
  node->net_traffic_flow_milli_gb_day = clamp177(
      node->net_traffic_flow_milli_gb_day, -kMaxNetTrafficFlowMilliGbDay177,
      kMaxNetTrafficFlowMilliGbDay177);
  node->stored_content_milli_gb = clamp177(
      node->stored_content_milli_gb, 0,
      kMaxStoredContentMilliGb177);
  node->cache_capacity_milli_gb = clamp177(
      node->cache_capacity_milli_gb, 0,
      kMaxStoredContentMilliGb177);
  if (node->kind == NodeKind177::BackhaulGateway &&
      node->net_traffic_flow_milli_gb_day < 0)
    node->net_traffic_flow_milli_gb_day = 0;
  if (node->kind == NodeKind177::SubscriberCluster &&
      node->net_traffic_flow_milli_gb_day > 0)
    node->net_traffic_flow_milli_gb_day = 0;
  if (node->kind != NodeKind177::BackhaulGateway &&
      node->kind != NodeKind177::SubscriberCluster &&
      node->kind != NodeKind177::EdgeCache)
    node->net_traffic_flow_milli_gb_day = 0;
  node->net_traffic_flow_milli_gb_day = clamp177(
      node->net_traffic_flow_milli_gb_day, -node->throughput_capacity_milli_gb_day,
      node->throughput_capacity_milli_gb_day);
  if (node->kind != NodeKind177::EdgeCache) {
    node->stored_content_milli_gb = 0;
    node->cache_capacity_milli_gb = 0;
  } else {
    if (node->cache_capacity_milli_gb <
        node->stored_content_milli_gb)
      node->cache_capacity_milli_gb =
          node->stored_content_milli_gb;
    if (node->net_traffic_flow_milli_gb_day != 0 &&
        node->cache_capacity_milli_gb == 0)
      node->cache_capacity_milli_gb =
          node->net_traffic_flow_milli_gb_day > 0
              ? node->net_traffic_flow_milli_gb_day
              : -node->net_traffic_flow_milli_gb_day;
  }
  node->service_stage_milli = clamp177(
      node->service_stage_milli, 0, kMaxServiceStageMilli177);
  node->throughput_need_milli_gb_day = clamp177(
      node->throughput_need_milli_gb_day, 0,
      kMaxThroughputNeedMilliGbDay177);
  node->cooling_need_milli_hours_day = clamp177(
      node->cooling_need_milli_hours_day, 0,
      kMaxCoolingNeedMilliHoursDay177);
  node->temp_min_milli_c = clamp177(
      node->temp_min_milli_c, kMinTemperatureMilliC177,
      kMaxTemperatureMilliC177);
  node->temp_max_milli_c = clamp177(
      node->temp_max_milli_c, kMinTemperatureMilliC177,
      kMaxTemperatureMilliC177);
  if (node->temp_min_milli_c > node->temp_max_milli_c)
    std::swap(node->temp_min_milli_c,
              node->temp_max_milli_c);
  if (node->kind == NodeKind177::EdgeCache) {
    if (node->traffic == Traffic177::Empty)
      node->traffic = Traffic177::BestEffort;
    if (node->service_stage_milli < 1000)
      node->service_stage_milli = 3000;
    if (node->throughput_need_milli_gb_day <= 0)
      node->throughput_need_milli_gb_day = 5000;
    if (node->cooling_need_milli_hours_day <= 0)
      node->cooling_need_milli_hours_day = 8000;
    const std::int64_t congestion_floor =
        node->throughput_need_milli_gb_day *
        kCongestionPerThroughputNeed177;
    if (node->spectrum_share_milli_permille < congestion_floor)
      node->spectrum_share_milli_permille = congestion_floor;
    if (node->traffic != Traffic177::Priority &&
        basestation_kind != BasestationKind177::MeshRelay &&
        node->cache_capacity_milli_gb > 0 &&
        node->stored_content_milli_gb * 1000 >
            kBufferSaturationStoragePermille177 *
                node->cache_capacity_milli_gb)
      node->stored_content_milli_gb =
          kBufferSaturationStoragePermille177 *
              node->cache_capacity_milli_gb / 1000;
  } else {
    node->traffic = Traffic177::Empty;
    node->service_stage_milli = 0;
    node->throughput_need_milli_gb_day = 0;
    node->cooling_need_milli_hours_day = 0;
  }
}
// First distinct node that can take another
// link without a degree diagnostic (not an
// cooling_unit), excluding the given id; "" when none.
inline std::string anchor_node177(const Basestation177& basestation,
                                  const std::string& exclude) {
  for (const Node177* node : distinct_nodes177(basestation))
    if (node->id != exclude &&
        node->kind != NodeKind177::CoolingUnit)
      return node->id;
  return "";
}
inline std::string unique_link_id177(
    const Basestation177& basestation, const std::string& base) {
  if (basestation.find_link(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (basestation.find_link(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string unique_node_id177(
    const Basestation177& basestation, const std::string& base) {
  if (basestation.find_node(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (basestation.find_node(id) == nullptr) return id;
  }
  return base + "_x";
}
// Fix kind / carrier / basestation_kind contradictions
// and settle packet_loss on flow times packet_loss
// share, so a
// link heal creates no TopologyConflict,
// PacketLossConflict or CapacityExceeded.
inline void settle_link177(Basestation177* basestation, Link177* link) {
  if (link->from_node == link->to_node) {
    std::string target = anchor_node177(*basestation, link->from_node);
    if (target.empty()) {
      for (const Node177* node : distinct_nodes177(*basestation))
        if (node->id != link->from_node) {
          target = node->id;
          break;
        }
    }
    if (target.empty()) {
      target = unique_node_id177(*basestation, "heal_meter");
      basestation->nodes.push_back(make_node177(
          target, "Heal cooling_unit", NodeKind177::CoolingUnit, 0, 0,
          basestation->coverage_span_milli_km, 1000000, 0));
    } else {
      Node177* node = mutable_node177(basestation, target);
      if (node != nullptr && node->kind == NodeKind177::CoolingUnit &&
          node_degree177(*basestation, target) >= 1) {
        node->kind = NodeKind177::BasebandUnit;
        settle_node177(node);
      }
    }
    link->to_node = target;
  }
  if (link->kind == LinkKind177::FeederLink &&
      basestation->kind != BasestationKind177::Micro &&
      basestation->kind != BasestationKind177::Pico &&
      basestation->kind != BasestationKind177::IotGateway &&
      basestation->kind != BasestationKind177::Femto)
    link->kind = LinkKind177::Connector;
  if (link->carrier == Carrier177::MeshBand &&
      basestation->kind != BasestationKind177::MeshRelay &&
      basestation->kind != BasestationKind177::Pico &&
      basestation->kind != BasestationKind177::IotGateway)
    link->carrier = Carrier177::LowBand;
  if (basestation->kind == BasestationKind177::MeshRelay &&
      link->carrier != Carrier177::MeshBand)
    link->carrier = Carrier177::MeshBand;
  link->length_milli_km =
      clamp177(link->length_milli_km, 1, kMaxLengthMilliKm177);
  link->hop_count_milli = clamp177(
      (link->hop_count_milli + 500) / 1000 * 1000,
      kMinHopCountMilli177, kMaxHopCountMilli177);
  link->channel_width_milli_mhz = clamp177(
      link->channel_width_milli_mhz,
      kMinChannelWidthMilliMhz177,
      kMaxChannelWidthMilliMhz177);
  link->coverage_radius_milli_km = clamp177(
      link->coverage_radius_milli_km, 0,
      kMaxCoverageRadiusMilliDm177);
  std::int64_t rating_cap = kMaxCoverageRadiusMilliDm177;
  if (basestation->kind == BasestationKind177::Emergency)
    rating_cap = kMaxEmergencyCoverageRadiusMilliDm177;
  if (basestation->kind == BasestationKind177::SatelliteGround)
    rating_cap = kMaxSatelliteGroundCoverageRadiusMilliDm177;
  if (link->coverage_radius_milli_km > rating_cap)
    link->coverage_radius_milli_km = rating_cap;
  if (link->coverage_radius_milli_km <
          basestation->coverage_span_milli_km &&
      basestation->coverage_span_milli_km <= rating_cap &&
      basestation->coverage_span_milli_km >=
          kMinCoverageSpanMilliKm177)
    link->coverage_radius_milli_km =
        basestation->coverage_span_milli_km;
  link->packet_loss_share_milli_permille = clamp177(
      link->packet_loss_share_milli_permille, 0,
      kMaxPacketLossShareMilliPermille177);
  if (basestation->kind == BasestationKind177::MeshRelay &&
      link->packet_loss_share_milli_permille >
          kMaxMeshRelayPacketLossShareMilliPermille177)
    link->packet_loss_share_milli_permille =
        kMaxMeshRelayPacketLossShareMilliPermille177;
  link->traffic_flow_milli_gb_day =
      clamp177(link->traffic_flow_milli_gb_day, 0, kMaxLinkHaulMilliGbDay177);
  link->throughput_capacity_milli_gb_day =
      clamp177(link->throughput_capacity_milli_gb_day, 0, kMaxLinkHaulMilliGbDay177);
  if (link->traffic_flow_milli_gb_day > link->throughput_capacity_milli_gb_day)
    link->throughput_capacity_milli_gb_day = link->traffic_flow_milli_gb_day;
  const Node177* from = basestation->find_node(link->from_node);
  const Node177* to = basestation->find_node(link->to_node);
  if (from != nullptr && to != nullptr) {
    if (link->kind == LinkKind177::AccessLink &&
        from->kind != NodeKind177::AntennaArray &&
        to->kind != NodeKind177::AntennaArray)
      link->kind = LinkKind177::Connector;
    if (link->kind == LinkKind177::PowerLink &&
        from->kind != NodeKind177::RfUnit &&
        from->kind != NodeKind177::PowerUnit &&
        to->kind != NodeKind177::RfUnit &&
        to->kind != NodeKind177::PowerUnit)
      link->kind = LinkKind177::Connector;
  }
  link->packet_loss_milli_gb_day = clamp177(expected_packet_loss177(*link), 0,
                                 kMaxPacketLossMilliGbDay177);
}
// Placeholder connector link between two nodes, authored
// clean for the basestation kind (kind, carrier,
// coverage radius at coverage span,
// packet_loss settled, flow
// under capacity, signature new in the basestation).
inline Link177 placeholder_connector_link177(
    const Basestation177& basestation, const std::string& from,
    const std::string& to) {
  Carrier177 carrier = Carrier177::LowBand;
  std::int64_t circuits = 2000;
  if (basestation.kind == BasestationKind177::MeshRelay)
    carrier = Carrier177::MeshBand;
  if (basestation.kind == BasestationKind177::Emergency) {
    carrier = Carrier177::MmwaveBand;
    circuits = 1000;
  }
  if (basestation.kind == BasestationKind177::SatelliteGround) {
    carrier = Carrier177::IotBand;
    circuits = 1000;
  }
  const std::int64_t rating = clamp177(
      basestation.coverage_span_milli_km,
      kMinCoverageSpanMilliKm177,
      kMaxCoverageRadiusMilliDm177);
  const std::int64_t share =
      basestation.kind == BasestationKind177::MeshRelay ? 10000 : 20000;
  Link177 link = make_link177(
      unique_link_id177(basestation, "heal_tie"), "Heal connector",
      LinkKind177::Connector, carrier, from, to, 1000, circuits,
      70000, rating, share, 100000, 200000,
      100000 * share / 1000000);
  std::set<std::string> signatures;
  for (const Link177* existing : distinct_links177(basestation))
    signatures.insert(link_signature177(*existing));
  while (signatures.find(link_signature177(link)) !=
         signatures.end()) {
    link.length_milli_km += 1000;
  }
  return link;
}
// Component representative node ids (first
// non-cooling_unit node per component where one
// exists), in node-table order.
inline std::vector<std::string> component_anchors177(
    const Basestation177& basestation) {
  std::map<std::string, std::vector<std::string>> adjacency;
  std::set<std::string> node_ids;
  for (const Node177* node : distinct_nodes177(basestation))
    node_ids.insert(node->id);
  for (const Link177* link :
       distinct_links177(basestation)) {
    if (node_ids.find(link->from_node) == node_ids.end() ||
        node_ids.find(link->to_node) == node_ids.end())
      continue;
    adjacency[link->from_node].push_back(link->to_node);
    adjacency[link->to_node].push_back(link->from_node);
  }
  std::vector<std::string> anchors;
  std::set<std::string> valid;
  for (const Node177* node : distinct_nodes177(basestation)) {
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
      const Node177* member_node = basestation.find_node(member);
      if (member_node != nullptr &&
          member_node->kind != NodeKind177::CoolingUnit) {
        anchor = member;
        break;
      }
    }
    anchors.push_back(anchor);
  }
  return anchors;
}
}  // namespace detail

inline std::string heal_first177(State177* state,
                                 std::string* healed) {
  if (state == nullptr)
    return detail::err177("NullTarget", "heal_first");
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(*state);
  if (diagnostics.empty())
    return detail::err177("NoDiagnostic", "heal_first");
  const Diagnostic177 first = diagnostics.front();
  State177 candidate = *state;
  std::string action;
  switch (first.kind) {
    case DiagnosticKind177::CapacityExceeded: {
      if (first.entity == "basestations") {
        candidate.capacity = std::min<std::size_t>(
            kMaxBasestations177, candidate.basestations.size());
        action = "raised authored capacity to " +
                 std::to_string(candidate.capacity) +
                 " (disclosed placeholder)";
      } else if (first.entity == "link") {
        Basestation177& basestation = candidate.basestations[first.index];
        Link177& link =
            basestation.links[first.sub_index];
        const std::int64_t was =
            link.throughput_capacity_milli_gb_day;
        detail::settle_link177(&basestation, &link);
        action = "raised placeholder "
                 "throughput_capacity_milli_gb_day to " +
                 std::to_string(
                     link.throughput_capacity_milli_gb_day) +
                 " for link " + link.id + " in " +
                 basestation.id + " (was " + std::to_string(was) +
                 ", disclosed placeholder)";
      } else if (first.entity == "node") {
        Basestation177& basestation = candidate.basestations[first.index];
        Node177& node = basestation.nodes[first.sub_index];
        const std::int64_t was_net_flow =
            node.net_traffic_flow_milli_gb_day;
        const std::int64_t was_stored =
            node.stored_content_milli_gb;
        detail::settle_node177(&node);
        action = "settled placeholder net_traffic_flow_milli_gb_day " +
                 std::to_string(node.net_traffic_flow_milli_gb_day) +
                 " and stored_content_milli_gb " +
                 std::to_string(node.stored_content_milli_gb) +
                 " within authored capacity for node " +
                 node.id + " in " + basestation.id + " (was net traffic flow " +
                 std::to_string(was_net_flow) + ", stored " +
                 std::to_string(was_stored) +
                 ", disclosed placeholder)";
      } else if (first.reference == "nodes") {
        candidate.max_nodes_per_basestation =
            std::min<std::size_t>(
                kMaxNodesPerBasestation177,
                candidate.basestations[first.index].nodes.size());
        action = "raised authored max_nodes_per_basestation to " +
                 std::to_string(
                     candidate.max_nodes_per_basestation) +
                 " (disclosed placeholder)";
      } else if (first.reference == "links") {
        candidate.max_links_per_basestation =
            std::min<std::size_t>(
                kMaxLinksPerBasestation177,
                candidate.basestations[first.index]
                    .links.size());
        action = "raised authored max_links_per_basestation "
                 "to " +
                 std::to_string(
                     candidate.max_links_per_basestation) +
                 " (disclosed placeholder)";
      } else if (first.reference == "total_length") {
        const std::int64_t total =
            total_length177(candidate.basestations[first.index]);
        candidate.max_total_length_per_basestation =
            std::min<std::int64_t>(4000000000000LL, total);
        action =
            "raised authored max_total_length_per_basestation to " +
            std::to_string(
                candidate.max_total_length_per_basestation) +
            " (disclosed placeholder)";
      } else {
        Basestation177& basestation = candidate.basestations[first.index];
        const std::int64_t was =
            basestation.daily_backhaul_capacity_milli_gb;
        detail::settle_basestation177(&basestation);
        action = "raised placeholder "
                 "daily_backhaul_capacity_milli_gb to " +
                 std::to_string(
                     basestation.daily_backhaul_capacity_milli_gb) +
                 " for " + basestation.id + " (was " +
                 std::to_string(was) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind177::DuplicateBasestationId: {
      action = "dropped duplicate basestation row " + first.subject +
               " (disclosed placeholder)";
      candidate.basestations.erase(
          candidate.basestations.begin() +
          static_cast<std::ptrdiff_t>(first.index));
      break;
    }
    case DiagnosticKind177::EmptyBasestationName: {
      Basestation177& basestation = candidate.basestations[first.index];
      basestation.name = "Unnamed basestation";
      action = "authored placeholder basestation name for " +
               basestation.id + " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::ParameterOutOfRange: {
      Basestation177& basestation = candidate.basestations[first.index];
      if (first.entity == "basestation") {
        for (const detail::ParamDomain177& domain :
             detail::basestation_domains177(basestation)) {
          if (domain.field != first.reference) continue;
          std::int64_t* target =
              detail::basestation_field177(&basestation, domain.field);
          const std::int64_t placeholder = detail::clamp177(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for " +
                   basestation.id + " (was " +
                   std::to_string(domain.value) +
                   ", basestation_kind window, traffic balance and "
                   "capacity settled, disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_basestation177(&basestation);
      } else if (first.entity == "node") {
        Node177& node = basestation.nodes[first.sub_index];
        const std::string field =
            first.reference.substr(node.id.size() + 1);
        for (const detail::ParamDomain177& domain :
             detail::node_domains177(node)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::node_field177(&node, domain.field);
          const std::int64_t placeholder = detail::clamp177(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) + " for node " +
                   node.id + " in " + basestation.id + " (was " +
                   std::to_string(domain.value) +
                   ", disclosed placeholder)";
          *target = placeholder;
        }
        detail::settle_node177(&node);
      } else {
        Link177& link =
            basestation.links[first.sub_index];
        const std::string field =
            first.reference.substr(link.id.size() + 1);
        for (const detail::ParamDomain177& domain :
             detail::link_domains177(link)) {
          if (domain.field != field) continue;
          std::int64_t* target =
              detail::link_field177(&link, domain.field);
          const std::int64_t placeholder = detail::clamp177(
              domain.value, domain.lo, domain.hi);
          action = "authored placeholder " +
                   std::string(domain.field) + " " +
                   std::to_string(placeholder) +
                   " for link " + link.id + " in " +
                   basestation.id + " (was " +
                   std::to_string(domain.value) +
                   ", packet_loss settled, disclosed "
                   "placeholder)";
          *target = placeholder;
        }
        detail::settle_link177(&basestation, &link);
      }
      break;
    }
    case DiagnosticKind177::BasestationKindConflict: {
      Basestation177& basestation = candidate.basestations[first.index];
      const BasestationKindRange177 range =
          basestation_kind_range177(basestation.kind);
      std::string fixes;
      const auto fix = [&fixes](const char* name,
                                std::int64_t* target,
                                std::int64_t lo,
                                std::int64_t hi) {
        const std::int64_t placeholder =
            detail::clamp177(*target, lo, hi);
        if (placeholder == *target) return;
        if (!fixes.empty()) fixes += ", ";
        fixes += std::string(name) + " " +
                 std::to_string(placeholder) + " (was " +
                 std::to_string(*target) + ")";
        *target = placeholder;
      };
      fix("site_area_milli_m2",
          &basestation.site_area_milli_m2, range.area_lo,
          range.area_hi);
      fix("backup_power_milli_kw",
          &basestation.backup_power_milli_kw, range.backup_power_lo,
          range.backup_power_hi);
      fix("uptime_share_milli_permille",
          &basestation.uptime_share_milli_permille, range.uptime_window_lo,
          range.uptime_window_hi);
      fix("coverage_span_milli_km",
          &basestation.coverage_span_milli_km, range.length_lo,
          range.length_hi);
      fix("temperature_milli_c", &basestation.temperature_milli_c,
          range.temperature_lo, range.temperature_hi);
      detail::settle_basestation177(&basestation);
      action = "authored placeholder " + fixes + " for " +
               basestation.id + " basestation_kind " +
               basestation_kind_name177(basestation.kind) +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::DuplicateNodeId: {
      Basestation177& basestation = candidate.basestations[first.index];
      action = "dropped duplicate node row " +
               basestation.nodes[first.sub_index].id + " in " +
               basestation.id + " (disclosed placeholder)";
      basestation.nodes.erase(basestation.nodes.begin() +
                          static_cast<std::ptrdiff_t>(
                              first.sub_index));
      break;
    }
    case DiagnosticKind177::DuplicateLink: {
      Basestation177& basestation = candidate.basestations[first.index];
      Link177& link = basestation.links[first.sub_index];
      if (first.reference == link.id + ":id") {
        action = "dropped duplicate link row " + link.id +
                 " in " + basestation.id +
                 " (disclosed placeholder)";
        basestation.links.erase(basestation.links.begin() +
                               static_cast<std::ptrdiff_t>(
                                   first.sub_index));
      } else {
        // Length is part of the signature; pick the
        // first length whose signature is new in this
        // basestation, packet_loss settled.
        std::set<std::string> signatures;
        for (std::size_t s = 0; s < basestation.links.size();
             ++s)
          if (s != first.sub_index)
            signatures.insert(detail::link_signature177(
                basestation.links[s]));
        const std::int64_t was = link.length_milli_km;
        std::int64_t placeholder = was;
        for (std::int64_t step = 1000;
             step <= kMaxLengthMilliKm177; step += 1000) {
          const std::int64_t up = was + step;
          const std::int64_t down = was - step;
          Link177 probe = link;
          if (up <= kMaxLengthMilliKm177) {
            probe.length_milli_km = up;
            if (signatures.find(
                    detail::link_signature177(probe)) ==
                signatures.end()) {
              placeholder = up;
              break;
            }
          }
          if (down >= 1) {
            probe.length_milli_km = down;
            if (signatures.find(
                    detail::link_signature177(probe)) ==
                signatures.end()) {
              placeholder = down;
              break;
            }
          }
        }
        link.length_milli_km = placeholder;
        detail::settle_link177(&basestation, &link);
        action = "authored placeholder length_milli_km " +
                 std::to_string(link.length_milli_km) +
                 " for link " + link.id + " in " +
                 basestation.id + " (was " + std::to_string(was) +
                 ", packet_loss settled, disclosed "
                 "placeholder)";
      }
      break;
    }
    case DiagnosticKind177::TopologyConflict:
    case DiagnosticKind177::PacketLossConflict: {
      Basestation177& basestation = candidate.basestations[first.index];
      if (first.entity == "node") {
        Node177& node = basestation.nodes[first.sub_index];
        if (first.reference == node.id + ":kind") {
          const NodeKind177 was = node.kind;
          node.kind = was == NodeKind177::CoolingUnit
                          ? NodeKind177::BasebandUnit
                          : NodeKind177::CoolingUnit;
          detail::settle_node177(&node);
          action = "authored placeholder kind " +
                   std::string(node_kind_name177(node.kind)) +
                   " for node " + node.id + " in " + basestation.id +
                   " (was " + node_kind_name177(was) +
                   ", disclosed placeholder)";
        } else {
          const std::int64_t was_net_flow =
              node.net_traffic_flow_milli_gb_day;
          detail::settle_node177(&node);
          action = "settled placeholder net-flow/edge_cache/traffic "
                   "for node " +
                   node.id + " in " + basestation.id +
                   " (net_traffic_flow_milli_gb_day " +
                   std::to_string(node.net_traffic_flow_milli_gb_day) +
                   " was " + std::to_string(was_net_flow) +
                   ", stored_content_milli_gb " +
                   std::to_string(
                       node.stored_content_milli_gb) +
                   ", cache_capacity_milli_gb " +
                   std::to_string(
                       node.cache_capacity_milli_gb) +
                   ", disclosed placeholder)";
        }
      } else {
        Link177& link =
            basestation.links[first.sub_index];
        detail::settle_link177(&basestation, &link);
        action = "authored placeholder kind/carrier/"
                 "rating/loss-share/circuit/loss settlement "
                 "for link " +
                 link.id + " in " + basestation.id + " (kind " +
                 link_kind_name177(link.kind) +
                 ", carrier " +
                 carrier_name177(link.carrier) +
                 ", packet_loss_milli_gb_day " +
                 std::to_string(link.packet_loss_milli_gb_day) +
                 ", disclosed placeholder)";
      }
      break;
    }
    case DiagnosticKind177::TrafficImbalance: {
      Basestation177& basestation = candidate.basestations[first.index];
      const std::int64_t was_consumption =
          basestation.traffic_outbound_milli_gb_day;
      detail::rebalance_traffic177(&basestation);
      action = "rebalanced placeholder "
               "traffic_outbound_milli_gb_day to " +
               std::to_string(basestation.traffic_outbound_milli_gb_day) +
               " for " + basestation.id + " (was " +
               std::to_string(was_consumption) +
               ", traffic inbound equals traffic outbound plus traffic losses, "
               "disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::DanglingNode: {
      Basestation177& basestation = candidate.basestations[first.index];
      Link177& link = basestation.links[first.sub_index];
      const std::string was_from = link.from_node;
      const std::string was_to = link.to_node;
      const auto repoint = [&basestation](std::string* meter,
                                      const std::string& other) {
        if (basestation.find_node(*meter) != nullptr) return;
        std::string target =
            detail::anchor_node177(basestation, other);
        if (target.empty() || target == *meter) {
          // Author the missing node as a placeholder
          // cooling_unit (degree one once attached).
          basestation.nodes.push_back(make_node177(
              *meter, *meter, NodeKind177::CoolingUnit, 0, 0,
              basestation.coverage_span_milli_km, 1000000, 0));
          return;
        }
        *meter = target;
      };
      repoint(&link.from_node, link.to_node);
      repoint(&link.to_node, link.from_node);
      detail::settle_link177(&basestation, &link);
      action = "repointed placeholder nodes of link " +
               link.id + " in " + basestation.id + " from " +
               was_from + "->" + was_to + " to " +
               link.from_node + "->" + link.to_node +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::IsolatedNode: {
      Basestation177& basestation = candidate.basestations[first.index];
      Node177& node = basestation.nodes[first.sub_index];
      std::string target =
          detail::anchor_node177(basestation, node.id);
      if (target.empty()) {
        for (const Node177* other : distinct_nodes177(basestation))
          if (other->id != node.id) {
            target = other->id;
            break;
          }
      }
      if (target.empty()) {
        target = detail::unique_node_id177(basestation,
                                           "heal_meter");
        basestation.nodes.push_back(make_node177(
            target, "Heal cooling_unit", NodeKind177::CoolingUnit, 0,
            0, basestation.coverage_span_milli_km, 1000000, 0));
      }
      const Link177 tie =
          detail::placeholder_connector_link177(basestation, node.id,
                                           target);
      basestation.links.push_back(tie);
      std::string rekind;
      if (node.kind == NodeKind177::BasebandUnit) {
        node.kind = NodeKind177::CoolingUnit;
        detail::settle_node177(&node);
        rekind = ", node rekinded baseband_unit to cooling_unit";
      }
      Node177* target_node =
          detail::mutable_node177(&basestation, target);
      if (target_node != nullptr &&
          target_node->kind == NodeKind177::CoolingUnit &&
          node_degree177(basestation, target) > 1) {
        target_node->kind = NodeKind177::BasebandUnit;
        detail::settle_node177(target_node);
        rekind += ", target rekinded cooling_unit to baseband_unit";
      }
      action = "authored placeholder connector link " +
               tie.id + " from isolated node " + node.id +
               " to " + target + " in " + basestation.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::DisconnectedComponent: {
      Basestation177& basestation = candidate.basestations[first.index];
      const std::vector<std::string> anchors =
          detail::component_anchors177(basestation);
      const Link177 tie =
          detail::placeholder_connector_link177(basestation, anchors[0],
                                           anchors[1]);
      basestation.links.push_back(tie);
      std::string rekind;
      for (std::size_t a = 0; a < 2; ++a) {
        Node177* anchor =
            detail::mutable_node177(&basestation, anchors[a]);
        if (anchor != nullptr &&
            anchor->kind == NodeKind177::CoolingUnit &&
            node_degree177(basestation, anchors[a]) > 1) {
          anchor->kind = NodeKind177::BasebandUnit;
          detail::settle_node177(anchor);
          rekind += ", " + anchors[a] +
                    " rekinded cooling_unit to baseband_unit";
        }
      }
      action = "authored placeholder connector link " +
               tie.id + " between components at " +
               anchors[0] + " and " + anchors[1] + " in " +
               basestation.id + rekind +
               " (disclosed placeholder)";
      break;
    }
    case DiagnosticKind177::CongestionRisk:
    case DiagnosticKind177::BufferSaturationRisk:
    case DiagnosticKind177::TemperatureConflict: {
      Basestation177& basestation = candidate.basestations[first.index];
      Node177& node = basestation.nodes[first.sub_index];
      const std::int64_t was_spectrum_share =
          node.spectrum_share_milli_permille;
      const std::int64_t was_temp_min =
          node.temp_min_milli_c;
      const std::int64_t was_temp_max =
          node.temp_max_milli_c;
      detail::settle_node177(&node, basestation.kind);
      if (node.kind == NodeKind177::EdgeCache &&
          node.traffic != Traffic177::Empty) {
        if (basestation.temperature_milli_c <
            node.temp_min_milli_c)
          node.temp_min_milli_c = basestation.temperature_milli_c;
        if (basestation.temperature_milli_c >
            node.temp_max_milli_c)
          node.temp_max_milli_c = basestation.temperature_milli_c;
      }
      action =
          std::string("settled placeholder traffic "
                      "definition for node ") +
          node.id + " in " + basestation.id +
          " (spectrum_share_milli_permille " +
          std::to_string(
              node.spectrum_share_milli_permille) +
          " was " + std::to_string(was_spectrum_share) +
          ", temp window " +
          std::to_string(node.temp_min_milli_c) + ".." +
          std::to_string(node.temp_max_milli_c) +
          " was " + std::to_string(was_temp_min) + ".." +
          std::to_string(was_temp_max) +
          ", disclosed placeholder)";
      break;
    }
  }
  const std::string error = validate_state177(candidate);
  if (!error.empty()) return error;
  if (diagnostic_count177(candidate) >= diagnostics.size())
    return detail::err177(
        "HealNotReducing",
        std::string(diagnostic_kind_name177(first.kind)) +
            ":subject=" + first.subject);
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  if (healed != nullptr)
    *healed = std::string(diagnostic_kind_name177(first.kind)) +
              ": " + action;
  return "";
}

inline std::string claim_runtime_radio_simulation177() {
  return detail::err177(
      "RuntimeRadioSimulationRefused",
      "authored_only=true:runtime_radio_simulation=NOT_DONE");
}
inline std::string claim_traffic_simulation177() {
  return detail::err177(
      "InventorySimulationRefused",
      "authored_only=true:traffic_simulation=NOT_DONE");
}
inline std::string claim_persistence177() {
  return detail::err177("PersistenceRefused",
                        "serialize177=in_memory_text_only:"
                        "persistence=NOT_DONE");
}
inline std::string claim_real_window177() {
  return detail::err177("RealWindowRefused",
                        "real_window=NOT_VERIFIED:real_click="
                        "NOT_VERIFIED:gpu=NOT_VERIFIED");
}

inline std::string describe177(const State177& state) {
  const Summary177 summary = summary177(state);
  return "Basestation177 basestations=" +
         std::to_string(summary.basestation_count) + " distinct=" +
         std::to_string(summary.distinct_basestation_count) +
         " nodes=" + std::to_string(summary.node_count) +
         " links=" + std::to_string(summary.link_count) +
         " total_daily_traffic_demand_milli_gb=" +
         std::to_string(
             summary.total_daily_traffic_demand_milli_gb) +
         " mean_daily_traffic_demand_milli_gb=" +
         std::to_string(
             summary.mean_daily_traffic_demand_milli_gb) +
         " total_length_milli_km=" +
         std::to_string(summary.total_length_milli_km) +
         " edge_caches=" +
         std::to_string(summary.edge_cache_count) +
         " mean_service_stage_milli=" +
         std::to_string(summary.mean_service_stage_milli) +
         " mean_connectivity_permille=" +
         std::to_string(summary.mean_connectivity_permille) +
         " diagnostics=" +
         std::to_string(summary.diagnostic_count) + " status=" +
         summary.status + " registry=68 i18n=114 "
         "cjk_merge=359" +
         " authored_only=true runtime_radio_simulation=NOT_DONE "
         "traffic_simulation=NOT_DONE persistence=NOT_DONE "
         "real_window=NOT_VERIFIED";
}

// ---- Section render --------------------------------
// Section of the existing Ecology panel; not
// registered as a panel. English copy only, so the
// i18n table and CJK atlas merge are unchanged.
struct Probe177 {
  bool drawn = false;
  std::string title;
  std::vector<BasestationRow177> basestation_rows;
  std::vector<LinkRow177> link_rows;
  std::vector<NodeRow177> node_rows;
  std::vector<Diagnostic177> diagnostics;
  Summary177 summary;
  std::size_t basestation_count = 0;
  std::size_t node_count = 0;
  std::size_t link_count = 0;
  std::int64_t total_daily_traffic_demand_milli_gb = 0;
  std::int64_t mean_daily_traffic_demand_milli_gb = 0;
  std::int64_t total_length_milli_km = 0;
  std::int64_t mean_connectivity_permille = 0;
  std::size_t subscriber_cluster_count = 0;
  std::int64_t mean_service_stage_milli = 0;
  std::size_t diagnostic_count = 0;
  bool authored_only = true;
  std::string footer;
};

struct SectionResult177 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t connectivity_bars_shown = 0;
  std::size_t link_strips_shown = 0;
  std::size_t diagnostic_rows_shown = 0;
  std::size_t basestation_rows_shown = 0;
  std::size_t link_rows_shown = 0;
  std::size_t node_rows_shown = 0;
};

namespace detail {
inline void apply_edit177(State177* state,
                          const std::string& error,
                          const std::string& status) {
  if (error.empty()) {
    state->last_error.clear();
    state->last_status = status;
  } else {
    state->last_error = error;
  }
}
inline void status_text177(const std::string& status) {
  if (status == "ok") {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f), "ok");
  } else {
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.4f, 1.0f), "%s",
                       status.c_str());
  }
}
inline std::string unique_basestation_id177(
    const State177& state, const std::string& base) {
  if (state.find_basestation(base) == nullptr) return base;
  for (int n = 2; n < 10000; ++n) {
    const std::string id = base + "_" + std::to_string(n);
    if (state.find_basestation(id) == nullptr) return id;
  }
  return base + "_x";
}
inline std::string withheld_note177(
    const BasestationEvaluation177& evaluation, bool duplicate) {
  if (duplicate) return "withheld: DuplicateBasestationId";
  const std::string marker = ":reason=";
  const std::size_t at = evaluation.status.find(marker);
  if (at == std::string::npos) return "withheld";
  return "withheld: " +
         evaluation.status.substr(at + marker.size());
}
}  // namespace detail

inline SectionResult177 render_section177(
    State177* state, Probe177* probe = nullptr) {
  SectionResult177 result;
  Probe177 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe177();
  if (state == nullptr) {
    result.error = detail::err177("NullTarget", "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "Basestation / communications basestations (177)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "Basestation / communications basestations (177)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Ecology below ecology65/"
      "encounter157/ecology165/agriculture170/"
      "fisheries171/mining172/logistics173/port174/rail175; authored_only, "
      "runtime radio / network simulation NOT_DONE, "
      "traffic simulation NOT_DONE, real "
      "window NOT_VERIFIED)");

  if (ImGui::SmallButton("Load Authored Demo##177"))
    detail::apply_edit177(
        state, load_demo177(state),
        "loaded authored demo (11 basestation rows, 10 "
        "distinct, 60 nodes, 50 links, 6 named "
        "diagnostics; authored data only, nothing is "
        "moved or stored)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear##177"))
    detail::apply_edit177(state, clear177(state),
                          "cleared to no basestation "
                          "definitions");
  ImGui::SameLine();
  if (ImGui::SmallButton("Heal First Diagnostic##177")) {
    std::string healed;
    const std::string error = heal_first177(state, &healed);
    detail::apply_edit177(
        state, error,
        "healed " + healed + " (placeholders are disclosed)");
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Add Micro Basestation##177")) {
    const std::string id =
        detail::unique_basestation_id177(*state, "micro");
    Basestation177 basestation = make_basestation177(
        id, id, BasestationKind177::Micro, 10000, 5000000,
        50000, 60000000, 120000000, 70000000, 60000000,
        10000000, 300000, 14000);
    basestation.nodes.push_back(make_node177(
        "backhaul_gateway_node", "BackhaulGateway", NodeKind177::BackhaulGateway,
        -12000000, 0, 10000, 5000000, 4000000));
    basestation.nodes.push_back(make_node177(
        "power_unit_node", "Power unit", NodeKind177::PowerUnit,
        0, 0, 10000, 6000000, 0));
    basestation.nodes.push_back(make_node177(
        "subscriber_cluster", "Traffic antenna_array", NodeKind177::SubscriberCluster, 10000000, 0,
        10000, 3000000, -2500000));
    basestation.nodes.push_back(make_node177(
        "edge_cache_node", "EdgeCache", NodeKind177::EdgeCache, 0,
        6000000, 350000, 1000000, -500000, 2000000, 4000000));
    basestation.links.push_back(make_link177(
        "inbound_backhaul", "Inbound backhaul link", LinkKind177::BackhaulLink,
        Carrier177::LowBand, "backhaul_gateway_node", "power_unit_node", 12000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    basestation.links.push_back(make_link177(
        "subscriber_cluster_feed", "Traffic antenna_array feed", LinkKind177::FeederLink,
        Carrier177::LowBand, "power_unit_node", "subscriber_cluster", 10000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    basestation.links.push_back(make_link177(
        "edge_cache_tie", "EdgeCache connector", LinkKind177::Connector,
        Carrier177::HighBand, "power_unit_node", "edge_cache_node", 3000,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
    detail::apply_edit177(
        state, add_basestation177(state, basestation),
        "added micro basestation " + id +
            " (backhaul_gateway/power_unit/subscriber_cluster/edge_cache nodes, "
            "backhaul_link/feeder_link/connector links)");
  }

  const std::vector<BasestationRow177> basestation_rows =
      basestation_rows177(*state);
  const std::vector<LinkRow177> link_rows =
      link_rows177(*state);
  const std::vector<NodeRow177> node_rows =
      node_rows177(*state);
  const std::vector<Diagnostic177> diagnostics =
      diagnostics177(*state);
  const Summary177 summary = summary177(*state);
  probe->basestation_rows = basestation_rows;
  probe->link_rows = link_rows;
  probe->node_rows = node_rows;
  probe->diagnostics = diagnostics;
  probe->summary = summary;
  probe->basestation_count = summary.basestation_count;
  probe->node_count = summary.node_count;
  probe->link_count = summary.link_count;
  probe->total_daily_traffic_demand_milli_gb =
      summary.total_daily_traffic_demand_milli_gb;
  probe->mean_daily_traffic_demand_milli_gb =
      summary.mean_daily_traffic_demand_milli_gb;
  probe->total_length_milli_km = summary.total_length_milli_km;
  probe->mean_connectivity_permille =
      summary.mean_connectivity_permille;
  probe->subscriber_cluster_count = summary.subscriber_cluster_count;
  probe->mean_service_stage_milli =
      summary.mean_service_stage_milli;
  probe->diagnostic_count = summary.diagnostic_count;
  probe->authored_only = state->authored_only;

  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped(
      "%zu basestation definitions (%zu distinct, known "
      "total daily traffic demand %lld milli GB, mean "
      "daily traffic demand %lld, total site area "
      "%lld milli m2, total length %lld milli km, "
      "mean temperature %lld milli C, mean "
      "connectivity %lld permille, %zu withheld), "
      "%zu nodes (%zu cache nodes, mean service stage "
      "%lld milli), %zu links, capacity %zu, "
      "%zu diagnostics (%zu basestation, %zu node, %zu "
      "link, %zu capacity), summary %s",
      summary.basestation_count, summary.distinct_basestation_count,
      static_cast<long long>(
          summary.total_daily_traffic_demand_milli_gb),
      static_cast<long long>(
          summary.mean_daily_traffic_demand_milli_gb),
      static_cast<long long>(summary.total_site_area_milli_m2),
      static_cast<long long>(summary.total_length_milli_km),
      static_cast<long long>(summary.mean_temperature_milli_c),
      static_cast<long long>(
          summary.mean_connectivity_permille),
      summary.withheld_basestation_count, summary.node_count,
      summary.edge_cache_count,
      static_cast<long long>(
          summary.mean_service_stage_milli),
      summary.link_count, state->capacity,
      summary.diagnostic_count, summary.basestation_diag_count,
      summary.node_diag_count, summary.link_diag_count,
      summary.capacity_count, summary.status.c_str());
  ImGui::PopStyleColor();

  // Connectivity bars: connectivity permille per
  // authored basestation row, demand ratio as a marker.
  // Withheld rows are grey and named, never shown
  // as a value.
  if (!state->basestations.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->basestations.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##basestation177_connectivity", ImVec2(0.0f, canvas_h),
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
                    "basestation (kind, site area, "
                    "backup power)");
      draw->AddText(ImVec2(bar_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "connectivity permille (marker: demand "
                    "ratio)");
      const ImU32 basestation_kind_colors[8] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 190, 80, 255),
          IM_COL32(120, 200, 120, 255), IM_COL32(90, 180, 170, 255),
          IM_COL32(70, 170, 90, 255),   IM_COL32(170, 120, 220, 255),
          IM_COL32(80, 150, 230, 255),  IM_COL32(220, 220, 150, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->basestations.size(); ++i) {
        const Basestation177& basestation = state->basestations[i];
        const bool duplicate = !seen.insert(basestation.id).second;
        const BasestationEvaluation177 evaluation =
            evaluate_basestation177(*state, basestation.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%s, area %lld, backup_power %lld)",
            basestation.id.c_str(),
            basestation_kind_name177(basestation.kind),
            static_cast<long long>(
                basestation.site_area_milli_m2),
            static_cast<long long>(
                basestation.backup_power_milli_kw));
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
              static_cast<int>(basestation.kind);
          draw->AddRectFilled(
              bar_min,
              ImVec2(bar_x + bar_w * std::min(fraction, 1.0f),
                     bar_max.y),
              basestation_kind_colors[color_index]);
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
              detail::withheld_note177(evaluation, duplicate);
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
              std::to_string(evaluation.edge_cache_count) +
              " cache nodes, mean service stage " +
              std::to_string(
                  evaluation.mean_service_stage_milli);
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
        "basestations are grey and named, no carrier runs.");
  }

  // Link strips: one block per distinct link,
  // width by length, coloured by kind. Withheld
  // basestations are grey and named.
  if (!state->basestations.empty()) {
    const float label_w = 485.0f;
    const float strip_h = 30.0f;
    const float canvas_h =
        30.0f +
        strip_h * static_cast<float>(state->basestations.size()) +
        8.0f;
    if (ImGui::BeginChild(
            "##basestation177_links", ImVec2(0.0f, canvas_h), true,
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
                    "basestation (nodes, links, components)");
      draw->AddText(ImVec2(node_x + 2.0f, origin.y + 6.0f),
                    IM_COL32(215, 218, 226, 255),
                    "link blocks by kind, width = length");
      const ImU32 kind_colors[6] = {
          IM_COL32(230, 150, 60, 255),  IM_COL32(240, 210, 90, 255),
          IM_COL32(90, 180, 230, 255),  IM_COL32(150, 150, 160, 255),
          IM_COL32(110, 90, 140, 255),  IM_COL32(220, 90, 90, 255),
      };
      std::set<std::string> seen;
      for (std::size_t i = 0; i < state->basestations.size(); ++i) {
        const Basestation177& basestation = state->basestations[i];
        const bool duplicate = !seen.insert(basestation.id).second;
        const BasestationEvaluation177 evaluation =
            evaluate_basestation177(*state, basestation.id);
        const float y =
            origin.y + 26.0f + strip_h * static_cast<float>(i);
        char label[384];
        std::snprintf(
            label, sizeof(label),
            "%s (%zu nodes, %zu links, %zu components)",
            basestation.id.c_str(), evaluation.node_count,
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
          for (const Link177* link :
               distinct_links177(basestation)) {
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
              detail::withheld_note177(evaluation, duplicate);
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
        "(backhaul_link orange, feeder_link yellow, "
        "connector blue, access_link grey, "
        "power_link purple, radio_link red); "
        "withheld basestations are grey and named.");
  }

  if (diagnostics.empty()) {
    ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                       "No diagnostics: summary ok");
  } else {
    ImGui::TextUnformatted("Diagnostics (named):");
    for (const Diagnostic177& diagnostic : diagnostics) {
      ImGui::PushStyleColor(ImGuiCol_Text,
                            ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
      ImGui::TextWrapped("%s", diagnostic.detail.c_str());
      ImGui::PopStyleColor();
      ++result.diagnostic_rows_shown;
      ++result.rows_shown;
    }
  }

  if (!basestation_rows.empty() &&
      ImGui::BeginTable("##basestation177_basestations_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Basestation",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Kind",
                            ImGuiTableColumnFlags_WidthFixed,
                            130.0f);
    ImGui::TableSetupColumn("Area / backup power",
                            ImGuiTableColumnFlags_WidthFixed,
                            240.0f);
    ImGui::TableSetupColumn("Daily traffic demand",
                            ImGuiTableColumnFlags_WidthFixed,
                            210.0f);
    ImGui::TableSetupColumn("Connectivity",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Nodes / links",
                            ImGuiTableColumnFlags_WidthFixed,
                            150.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const BasestationRow177& row : basestation_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.basestation_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.kind.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%lld milli m2, %lld milli kW",
                  static_cast<long long>(
                      row.site_area_milli_m2),
                  static_cast<long long>(
                      row.backup_power_milli_kw));
      ImGui::TableSetColumnIndex(3);
      ImGui::Text(
          "%lld milli GB",
          static_cast<long long>(
              row.daily_traffic_demand_milli_gb));
      ImGui::TableSetColumnIndex(4);
      ImGui::Text(
          "%lld permille, ratio %lld",
          static_cast<long long>(row.connectivity_permille),
          static_cast<long long>(row.demand_ratio_permille));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%zu / %zu", row.node_count, row.link_count);
      ImGui::TableSetColumnIndex(6);
      detail::status_text177(row.status);
      ++result.basestation_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!link_rows.empty() &&
      ImGui::BeginTable("##basestation177_links_table", 7,
                        ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_Borders)) {
    ImGui::TableSetupColumn("Basestation",
                            ImGuiTableColumnFlags_WidthFixed,
                            190.0f);
    ImGui::TableSetupColumn("Link",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Kind / carrier",
                            ImGuiTableColumnFlags_WidthFixed,
                            200.0f);
    ImGui::TableSetupColumn("From -> to",
                            ImGuiTableColumnFlags_WidthFixed,
                            260.0f);
    ImGui::TableSetupColumn("Length",
                            ImGuiTableColumnFlags_WidthFixed,
                            170.0f);
    ImGui::TableSetupColumn("Coverage / traffic flow",
                            ImGuiTableColumnFlags_WidthFixed,
                            230.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const LinkRow177& row : link_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.basestation_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::TextUnformatted(row.link_id.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s / %s", row.kind.c_str(),
                  row.carrier.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%s -> %s", row.from_node.c_str(),
                  row.to_node.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%lld milli km",
                  static_cast<long long>(row.length_milli_km));
      ImGui::TableSetColumnIndex(5);
      ImGui::Text(
          "%lld milli km / %lld milli GB/day",
          static_cast<long long>(row.coverage_radius_milli_km),
          static_cast<long long>(row.traffic_flow_milli_gb_day));
      ImGui::TableSetColumnIndex(6);
      detail::status_text177(row.status);
      ++result.link_rows_shown;
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  // Storage-rack table: authored traffic-class definitions
  // (traffic, service stage, spectrum share, congestion /
  // cooling need, temperature window) per traffic
  // node; empty nodes are in the node rows.
  {
    std::size_t traffic_rows = 0;
    for (const NodeRow177& row : node_rows)
      if (row.kind == "edge_cache") ++traffic_rows;
    if (traffic_rows > 0 &&
        ImGui::BeginTable("##basestation177_edge_caches_table",
                          8,
                          ImGuiTableFlags_RowBg |
                              ImGuiTableFlags_Borders)) {
      ImGui::TableSetupColumn("Basestation",
                              ImGuiTableColumnFlags_WidthFixed,
                              190.0f);
      ImGui::TableSetupColumn("Node",
                              ImGuiTableColumnFlags_WidthFixed,
                              130.0f);
      ImGui::TableSetupColumn("Traffic",
                              ImGuiTableColumnFlags_WidthFixed,
                              110.0f);
      ImGui::TableSetupColumn("Stage / spectrum share",
                              ImGuiTableColumnFlags_WidthFixed,
                              220.0f);
      ImGui::TableSetupColumn("Service / cooling need",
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
      for (const NodeRow177& row : node_rows) {
        if (row.kind != "edge_cache") continue;
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(row.basestation_id.c_str());
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(row.node_id.c_str());
        ImGui::TableSetColumnIndex(2);
        ImGui::TextUnformatted(row.traffic.c_str());
        ImGui::TableSetColumnIndex(3);
        ImGui::Text(
            "%lld milli stage, %lld milli permille",
            static_cast<long long>(row.service_stage_milli),
            static_cast<long long>(
                row.spectrum_share_milli_permille));
        ImGui::TableSetColumnIndex(4);
        ImGui::Text(
            "%lld milli GB/day, %lld milli h/day",
            static_cast<long long>(
                row.throughput_need_milli_gb_day),
            static_cast<long long>(
                row.cooling_need_milli_hours_day));
        ImGui::TableSetColumnIndex(5);
        ImGui::Text(
            "%lld..%lld milli C",
            static_cast<long long>(row.temp_min_milli_c),
            static_cast<long long>(row.temp_max_milli_c));
        ImGui::TableSetColumnIndex(6);
        ImGui::TextUnformatted(row.kind.c_str());
        ImGui::TableSetColumnIndex(7);
        detail::status_text177(row.status);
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
  probe->footer = describe177(*state);
  ImGui::PushStyleColor(
      ImGuiCol_Text,
      ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::basestation177
