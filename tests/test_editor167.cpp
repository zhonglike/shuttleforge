// One-hundred-sixty-seventh cut B group: editor
// road / path network definition upgrade data
// layer (editor_road167.h), mounted as a section
// of the existing Vehicle panel (panels79
// draw_vehicle over vehicle64, below the
// vehicle64 rows / selected-vehicle sliders /
// wheel plot and the vehicle163 definition
// section; no new panel exists in the registry
// and the network definitions sit beside the
// vehicles that travel them).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - road-network definitions (id, name, category
//     highway/arterial/collector/local/trail/
//     railway/busway/pedestrian, base-elevation /
//     service-area / design-speed / daily-demand /
//     daily-capacity / entry / exit /
//     internal-sink / paved-share / temperature
//     parameters with stated legal domains,
//     category agreement, exact flow conservation),
//     node tables (junction/endpoint/bridge/
//     tunnel/interchange/station/portal/depot
//     kinds, milli coordinates) and segment tables
//     (mainline/ramp/connector/bridge/tunnel/spur
//     kinds, asphalt/concrete/gravel/dirt/rail/
//     boardwalk surfaces, from/to endpoints,
//     length / lane-count / width / speed-limit /
//     grade / demand / capacity / travel-time,
//     travel-time agreement) as component /
//     connectivity pure functions withheld by name;
//   - named diagnostics (duplicate network id,
//     empty name, parameter out of range, category
//     conflict, duplicate node id, duplicate
//     segment, topology conflict, travel-time
//     conflict, flow imbalance, dangling endpoint,
//     isolated node, disconnected component,
//     authored capacity) healed one at a time,
//     strictly reducing, until summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Vehicle panel frames (the real
//     draw_vehicle with the road167 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime pathfinding NOT_DONE,
// traffic simulation NOT_DONE, persistence
// NOT_DONE; real window / real click / GPU
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only).
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor167.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance167-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_road167.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_vehicle64.h"
#include "weftforge/editor/ui_context.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}

namespace rd = wf::editor::road167;
namespace v64 = wf::editor::vehicle64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const rd::Diagnostic167* diag_of(
    const std::vector<rd::Diagnostic167>& diagnostics,
    rd::DiagnosticKind167 kind, const char* subject) {
  for (const rd::Diagnostic167& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean arterial network: six nodes, five
// segments, total length 35000 milli km,
// connectivity 500 permille.
rd::Network167 clean_network(const char* id) {
  rd::Network167 network = rd::make_network167(
      id, id, rd::Category167::Arterial, 200000, 5000000, 60000,
      60000000, 120000000, 70000000, 60000000, 10000000, 900000,
      14000);
  const auto node = [&network](const char* node_id,
                               rd::NodeKind167 kind,
                               std::int64_t x, std::int64_t y) {
    const bool endpoint = kind == rd::NodeKind167::Endpoint;
    network.nodes.push_back(rd::make_node167(
        node_id, node_id, kind, x, y, 100000,
        endpoint ? 1000000 : 2000000, endpoint ? 0 : 60000));
  };
  node("west_endpoint", rd::NodeKind167::Endpoint, -12000000,
       0);
  node("central_junction", rd::NodeKind167::Junction, 0, 0);
  node("east_endpoint", rd::NodeKind167::Endpoint, 10000000, 0);
  node("north_endpoint", rd::NodeKind167::Endpoint, 0, 6000000);
  node("south_endpoint", rd::NodeKind167::Endpoint, 0,
       -5000000);
  node("interchange", rd::NodeKind167::Interchange, 2000000,
       2000000);
  const auto segment = [&network](const char* segment_id,
                                  rd::SegmentKind167 kind,
                                  const char* from,
                                  const char* to,
                                  std::int64_t length) {
    network.segments.push_back(rd::make_segment167(
        segment_id, segment_id, kind, rd::Surface167::Asphalt,
        from, to, length, 2000, 7000, 60000, 0, 1500000,
        3000000, length * 3600000 / 60000));
  };
  segment("west_mainline", rd::SegmentKind167::Mainline,
          "west_endpoint", "central_junction", 12000);
  segment("east_mainline", rd::SegmentKind167::Mainline,
          "central_junction", "east_endpoint", 10000);
  segment("north_connector", rd::SegmentKind167::Connector,
          "central_junction", "north_endpoint", 6000);
  segment("south_connector", rd::SegmentKind167::Connector,
          "central_junction", "south_endpoint", 5000);
  segment("interchange_ramp", rd::SegmentKind167::Ramp,
          "interchange", "central_junction", 2000);
  return network;
}

// A clean two-network state.
rd::State167 clean_state() {
  rd::State167 state;
  state.networks.push_back(clean_network("city_arterial"));
  state.networks.push_back(clean_network("ring_arterial"));
  return state;
}

void test_verdict_and_demo() {
  check(!rd::kRealWindowVerified && !rd::kRealClickVerified &&
            !rd::kGpuVerified && !rd::kRegisteredAsPanel &&
            rd::kEmbeddedInVehiclePanel &&
            rd::kEditorAppMounted &&
            !rd::kRuntimePathfindingDone &&
            !rd::kTrafficSimulationDone &&
            !rd::kPersistenceDone && rd::kAuthoredRoadOnly &&
            rd::kAppPanelCount167 == 68 &&
            rd::kI18nEntryCount167 == 114 &&
            rd::kCjkMergeCount167 == 359 &&
            !rd::kA3Authorized && !rd::kBeyondUeClaimed,
        "caliber flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(rd::claim_runtime_pathfinding167(),
                 "RuntimePathfindingRefused") &&
            contains(rd::claim_runtime_pathfinding167(),
                     "NOT_DONE") &&
            contains(rd::claim_traffic_simulation167(),
                     "TrafficSimulationRefused") &&
            contains(rd::claim_traffic_simulation167(),
                     "NOT_DONE") &&
            contains(rd::claim_persistence167(),
                     "PersistenceRefused") &&
            contains(rd::claim_real_window167(),
                     "RealWindowRefused") &&
            contains(rd::claim_real_window167(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const rd::State167 demo = rd::make_demo_state167();
  check(rd::validate_state167(demo).empty(),
        "demo structurally valid");
  const rd::Summary167 summary = rd::summary167(demo);
  check(summary.network_count == 11 &&
            summary.distinct_network_count == 10 &&
            summary.node_count == 60 &&
            summary.segment_count == 50,
        "demo counts");
  check(summary.total_daily_demand_milli_vehicles ==
                430000000 &&
            summary.mean_daily_demand_milli_vehicles ==
                43000000 &&
            summary.total_service_area_milli_km2 == 68100000 &&
            summary.mean_service_area_milli_km2 == 6810000 &&
            summary.total_length_milli_km == 320000 &&
            summary.total_exit_flow_milli_veh_day == 430000000 &&
            summary.total_entry_flow_milli_veh_day ==
                513500000 &&
            summary.mean_temperature_milli_c == 13000 &&
            summary.mean_connectivity_permille == 449 &&
            summary.withheld_network_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.network_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.segment_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<rd::Diagnostic167> diagnostics =
      rd::diagnostics167(demo);
  check(diag_of(diagnostics,
                rd::DiagnosticKind167::ParameterOutOfRange,
                "broken_segment") != nullptr &&
            diag_of(diagnostics,
                    rd::DiagnosticKind167::CategoryConflict,
                    "unpaved_highway") != nullptr &&
            diag_of(diagnostics,
                    rd::DiagnosticKind167::FlowImbalance,
                    "imbalanced_arterial") != nullptr &&
            diag_of(diagnostics,
                    rd::DiagnosticKind167::DanglingEndpoint,
                    "dangling_collector") != nullptr &&
            diag_of(diagnostics,
                    rd::DiagnosticKind167::DisconnectedComponent,
                    "disconnected_local") != nullptr &&
            diag_of(diagnostics,
                    rd::DiagnosticKind167::DuplicateNetworkId,
                    "north_highway") != nullptr,
        "demo six named diagnostics");
  check(contains(rd::describe167(demo), "registry=68") &&
            contains(rd::describe167(demo),
                     "runtime_pathfinding=NOT_DONE") &&
            contains(rd::describe167(demo),
                     "traffic_simulation=NOT_DONE") &&
            contains(rd::describe167(demo),
                     "persistence=NOT_DONE") &&
            contains(rd::describe167(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  rd::State167 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string line;
    check(rd::heal_first167(&healed, &line).empty(),
          "demo heal step");
    check(contains(line, "disclosed placeholder"),
          "demo heal disclosed");
    check(rd::diagnostic_count167(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const rd::Summary167 healed_summary = rd::summary167(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.network_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.segment_count == 51 &&
            healed_summary.total_length_milli_km == 321001 &&
            healed_summary.total_exit_flow_milli_veh_day ==
                450000000 &&
            healed_summary.mean_connectivity_permille == 472 &&
            healed_summary.withheld_network_count == 0,
        "demo healed known totals");
  check(contains(rd::heal_first167(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(rd::heal_first167(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const rd::State167 clean = clean_state();
  check(rd::diagnostic_count167(clean) == 0,
        "clean state no diagnostics");
  const rd::NetworkEvaluation167 evaluation =
      rd::evaluate_network167(clean, "city_arterial");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.segment_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.junction_count == 1 &&
            evaluation.distinct_node_kind_count == 3 &&
            evaluation.distinct_segment_kind_count == 3 &&
            evaluation.distinct_surface_count == 1 &&
            evaluation.total_length_milli_km == 35000 &&
            evaluation.total_segment_demand_milli_veh_hour ==
                7500000 &&
            evaluation.total_segment_capacity_milli_veh_hour ==
                15000000 &&
            evaluation.mean_speed_limit_milli_kmh == 60000 &&
            evaluation.mean_lane_count_milli == 2000 &&
            evaluation.flow_residual_milli_veh_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 500 &&
            evaluation.health_permille == 250,
        "clean evaluation known values");
  const rd::Network167& network = clean.networks[0];
  check(rd::node_degree167(network, "central_junction") == 5 &&
            rd::node_degree167(network, "west_endpoint") == 1 &&
            rd::node_degree167(network, "ghost") == 0 &&
            rd::component_count167(network) == 1 &&
            rd::segment_kind_count167(
                network, rd::SegmentKind167::Mainline) == 2 &&
            rd::node_kind_count167(
                network, rd::NodeKind167::Endpoint) == 4,
        "degree and kind counts");
  check(rd::expected_travel_time167(network.segments[0]) ==
            720000,
        "expected travel time length over speed");

  const rd::State167 demo = rd::make_demo_state167();
  const rd::NetworkEvaluation167 north =
      rd::evaluate_network167(demo, "north_highway");
  check(north.withheld &&
            contains(north.status, "DuplicateNetworkId"),
        "duplicate network evaluation withheld by name");
  const rd::NetworkEvaluation167 split =
      rd::evaluate_network167(demo, "disconnected_local");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 150,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const rd::NetworkEvaluation167 unknown =
      rd::evaluate_network167(demo, "no_such_network");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownNetwork"),
        "unknown network withheld by name");
  const std::vector<rd::NetworkRow167> rows =
      rd::network_rows167(demo);
  check(rows.size() == 11 && rows[0].network_id ==
                "north_highway" &&
            rows[0].category == "highway" &&
            rows[10].status == "DuplicateNetworkId",
        "network rows read");
  const std::vector<rd::SegmentRow167> segment_rows =
      rd::segment_rows167(demo);
  check(segment_rows.size() == 55 &&
            segment_rows[0].segment_id == "west_mainline" &&
            segment_rows[0].from_node == "west_endpoint",
        "segment rows read");
  // An empty name does not withhold a figure.
  rd::State167 unnamed = clean_state();
  unnamed.networks[0].name = "";
  const rd::NetworkEvaluation167 unnamed_eval =
      rd::evaluate_network167(unnamed, "city_arterial");
  check(!unnamed_eval.withheld &&
            rd::diagnostic_count167(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(rd::State167 state,
                 rd::DiagnosticKind167 kind, const char* what) {
  const std::size_t before = rd::diagnostic_count167(state);
  check(before >= 1, what);
  bool found = false;
  for (const rd::Diagnostic167& diagnostic :
       rd::diagnostics167(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string line;
  check(rd::heal_first167(&state, &line).empty(), what);
  check(rd::diagnostic_count167(state) < before, what);
  check(contains(line, rd::diagnostic_kind_name167(kind)),
        what);
}

void test_diagnostic_kinds() {
  {
    rd::State167 state = clean_state();
    state.networks.push_back(state.networks[0]);
    expect_heal(state, rd::DiagnosticKind167::DuplicateNetworkId,
                "duplicate network id healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].name = "  ";
    expect_heal(state, rd::DiagnosticKind167::EmptyNetworkName,
                "empty network name healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].length_milli_km = 0;
    expect_heal(state,
                rd::DiagnosticKind167::ParameterOutOfRange,
                "segment length out of range healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].nodes[0].x_milli_m = 99999999999LL;
    expect_heal(state,
                rd::DiagnosticKind167::ParameterOutOfRange,
                "node coordinate out of range healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].temperature_milli_c = 99999;
    expect_heal(state,
                rd::DiagnosticKind167::ParameterOutOfRange,
                "network parameter out of range healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].paved_share_milli_permille = 100000;
    expect_heal(state, rd::DiagnosticKind167::CategoryConflict,
                "category window conflict healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].nodes.push_back(
        state.networks[0].nodes[0]);
    expect_heal(state, rd::DiagnosticKind167::DuplicateNodeId,
                "duplicate node id healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments.push_back(
        state.networks[0].segments[0]);
    expect_heal(state, rd::DiagnosticKind167::DuplicateSegment,
                "duplicate segment id healed");
  }
  {
    rd::State167 state = clean_state();
    rd::Segment167 twin = state.networks[0].segments[4];
    twin.id = "interchange_ramp_twin";
    twin.from_node = "central_junction";
    twin.to_node = "interchange";
    state.networks[0].segments.push_back(twin);
    // Reversed endpoints, same signature; neither
    // endpoint kind has a degree rule here.
    expect_heal(state, rd::DiagnosticKind167::DuplicateSegment,
                "duplicate segment signature healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].category = rd::Category167::Local;
    state.networks[0].service_area_milli_km2 = 500000;
    state.networks[0].design_speed_milli_kmh = 40000;
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "ramp outside arterial healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].surface =
        rd::Surface167::Rail;
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "rail surface outside railway healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].to_node = "west_endpoint";
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "self-loop segment healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].kind =
        rd::SegmentKind167::Bridge;
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "bridge segment without bridge node healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].lane_count_milli = 2500;
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "fractional lane count healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].nodes[1].kind = rd::NodeKind167::Endpoint;
    expect_heal(state, rd::DiagnosticKind167::TopologyConflict,
                "endpoint degree above one healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].travel_time_milli_s = 1000;
    expect_heal(state,
                rd::DiagnosticKind167::TravelTimeConflict,
                "travel time conflict healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].entry_flow_milli_veh_day = 90000000;
    expect_heal(state, rd::DiagnosticKind167::FlowImbalance,
                "flow imbalance healed");
  }
  {
    rd::State167 state = clean_state();
    rd::Segment167 spur = state.networks[0].segments[0];
    spur.id = "ghost_spur";
    spur.kind = rd::SegmentKind167::Spur;
    spur.from_node = "central_junction";
    spur.to_node = "ghost_node";
    state.networks[0].segments.push_back(spur);
    expect_heal(state, rd::DiagnosticKind167::DanglingEndpoint,
                "dangling endpoint healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].nodes.push_back(rd::make_node167(
        "lonely_depot", "Lonely depot", rd::NodeKind167::Depot,
        3000000, 3000000, 100000, 1000000, 0));
    expect_heal(state, rd::DiagnosticKind167::IsolatedNode,
                "isolated node healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments.erase(
        state.networks[0].segments.begin() + 4);
    state.networks[0].segments.erase(
        state.networks[0].segments.begin() + 3);
    state.networks[0].segments.erase(
        state.networks[0].segments.begin() + 2);
    // north/south endpoints and interchange lose
    // their segments too; first diagnostic is the
    // isolated north endpoint. Rebuild a pure split
    // instead from the demo network.
    rd::State167 demo = rd::make_demo_state167();
    rd::State167 split;
    split.networks.push_back(demo.networks[9]);
    expect_heal(split,
                rd::DiagnosticKind167::DisconnectedComponent,
                "disconnected component healed");
    (void)state;
  }
  {
    rd::State167 state = clean_state();
    state.capacity = 1;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "network row capacity healed");
  }
  {
    rd::State167 state = clean_state();
    state.max_nodes_per_network = 3;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "node bound capacity healed");
  }
  {
    rd::State167 state = clean_state();
    state.max_segments_per_network = 2;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "segment bound capacity healed");
  }
  {
    rd::State167 state = clean_state();
    state.max_total_length_per_network = 1000;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "total length capacity healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].segments[0].demand_milli_veh_hour =
        9000000;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "segment demand over capacity healed");
  }
  {
    rd::State167 state = clean_state();
    state.networks[0].daily_demand_milli_vehicles = 999000000;
    expect_heal(state, rd::DiagnosticKind167::CapacityExceeded,
                "daily demand over capacity healed");
  }
  // Trail speed and railway grade topology rules.
  {
    rd::State167 demo = rd::make_demo_state167();
    rd::State167 trail;
    trail.networks.push_back(demo.networks[3]);
    trail.networks[0].segments[0].speed_limit_milli_kmh = 90000;
    trail.networks[0].segments[0].travel_time_milli_s =
        12000LL * 3600000 / 90000;
    expect_heal(trail, rd::DiagnosticKind167::TopologyConflict,
                "trail segment over speed cap healed");
  }
  {
    rd::State167 demo = rd::make_demo_state167();
    rd::State167 railway;
    railway.networks.push_back(demo.networks[4]);
    railway.networks[0].segments[0].grade_milli_permille =
        90000;
    expect_heal(railway,
                rd::DiagnosticKind167::TopologyConflict,
                "railway grade over cap healed");
  }
}

void test_edits_and_refusals() {
  rd::State167 state = clean_state();
  const std::string before = rd::serialize167(state);
  // Refusals are named and byte-identical.
  check(contains(rd::add_network167(
                     &state, clean_network("city_arterial")),
                 "DuplicateNetworkId"),
        "add duplicate network refused by name");
  check(rd::serialize167(state) == before,
        "refused add byte-identical");
  rd::Segment167 dangling = state.networks[0].segments[0];
  dangling.id = "ghost_link";
  dangling.to_node = "ghost_node";
  check(contains(rd::add_segment167(&state, "city_arterial",
                                    dangling),
                 "DanglingEndpoint"),
        "add dangling segment refused by name");
  check(rd::serialize167(state) == before,
        "refused segment byte-identical");
  check(contains(rd::add_node167(
                     &state, "city_arterial",
                     rd::make_node167(
                         "lonely", "Lonely",
                         rd::NodeKind167::Depot, 0, 0, 100000,
                         1000000, 0)),
                 "IsolatedNode"),
        "add isolated node refused by name");
  check(contains(rd::remove_node167(&state, "city_arterial",
                                    "central_junction"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(rd::set_network_params167(
                     &state, "city_arterial",
                     rd::Category167::Trail, 200000, 5000000,
                     60000, 60000000, 120000000, 70000000,
                     60000000, 10000000, 900000, 14000),
                 "CategoryConflict"),
        "category change breaking window refused by name");
  rd::Node167 endpoint = state.networks[0].nodes[1];
  endpoint.kind = rd::NodeKind167::Endpoint;
  check(contains(rd::set_node167(&state, "city_arterial",
                                 endpoint),
                 "TopologyConflict"),
        "junction to endpoint refused by name");
  rd::Segment167 broken = state.networks[0].segments[0];
  broken.length_milli_km = 0;
  check(contains(rd::set_segment167(&state, "city_arterial",
                                    broken),
                 "ParameterOutOfRange"),
        "zero length segment refused by name");
  check(contains(rd::remove_network167(&state, "ghost"),
                 "NetworkUnknown"),
        "remove unknown network refused by name");
  check(contains(rd::add_segment167(&state, "ghost", dangling),
                 "NetworkUnknown"),
        "add segment to unknown network refused by name");
  check(contains(rd::remove_node167(&state, "city_arterial",
                                    "ghost"),
                 "NodeUnknown"),
        "remove unknown node refused by name");
  check(contains(rd::remove_segment167(&state, "city_arterial",
                                       "ghost"),
                 "SegmentUnknown"),
        "remove unknown segment refused by name");
  check(contains(rd::add_network167(nullptr,
                                    clean_network("x")),
                 "NullTarget"),
        "null add refused by name");
  check(rd::serialize167(state) == before,
        "all refusals byte-identical");

  // Accepted edits.
  check(rd::rename_node_id167(&state, "city_arterial",
                              "central_junction", "hub")
            .empty(),
        "rename node accepted");
  check(state.networks[0].segments[0].to_node == "hub" &&
            state.networks[0].segments[4].to_node == "hub",
        "rename node rewrites segment endpoints");
  check(rd::rename_segment_id167(&state, "city_arterial",
                                 "west_mainline", "west_link")
            .empty(),
        "rename segment accepted");
  check(rd::swap_segment167(&state, "city_arterial",
                            "west_link", "east_mainline")
            .empty(),
        "swap segments accepted");
  check(rd::set_network_name167(&state, "city_arterial",
                                "City arterial renamed")
            .empty(),
        "set network name accepted");
  check(rd::set_network_params167(
            &state, "city_arterial", rd::Category167::Arterial,
            210000, 6000000, 70000, 70000000, 140000000,
            80000000, 70000000, 10000000, 950000, 15000)
            .empty(),
        "set network params atomically accepted");
  rd::Node167 moved = state.networks[0].nodes[0];
  moved.x_milli_m = -13000000;
  check(rd::set_node167(&state, "city_arterial", moved)
            .empty(),
        "set node accepted");
  rd::Segment167 widened = state.networks[0].segments[0];
  widened.width_milli_m = 10500;
  widened.lane_count_milli = 3000;
  check(rd::set_segment167(&state, "city_arterial", widened)
            .empty(),
        "set segment accepted");
  check(rd::add_network167(&state, clean_network("new_ring"))
            .empty(),
        "add network accepted");
  check(rd::remove_network167(&state, "new_ring").empty(),
        "remove network accepted");
  check(rd::set_capacity167(&state, 32).empty() &&
            state.capacity == 32,
        "set capacity accepted");
  check(rd::set_limits167(&state, 64, 128, 50000000).empty(),
        "set limits accepted");
  check(contains(rd::set_capacity167(&state, 1),
                 "CapacityExceeded"),
        "capacity below rows refused by name");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  rd::State167 demo = rd::make_demo_state167();
  check(rd::set_network_name167(&demo, "forest_trail",
                                "Forest trail renamed")
            .empty(),
        "unrelated edit beside diagnostics accepted");
  check(rd::diagnostic_count167(demo) == 6,
        "diagnostics unchanged by unrelated edit");
  check(rd::load_demo167(&state).empty() &&
            rd::diagnostic_count167(state) == 6,
        "load demo accepted");
  check(rd::clear167(&state).empty() &&
            state.networks.empty() &&
            rd::diagnostic_count167(state) == 0,
        "clear accepted");
  check(contains(rd::render_section167(nullptr).error,
                 "NullTarget"),
        "render null refused by name");
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  check(at != std::string::npos, "malformed fixture anchor");
  if (at != std::string::npos)
    text.replace(at, std::strlen(from), to);
  return text;
}

void test_serialization() {
  const rd::State167 demo = rd::make_demo_state167();
  const std::string text = rd::serialize167(demo);
  rd::State167 round;
  check(rd::deserialize167(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && rd::serialize167(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(rd::diagnostic_count167(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const rd::State167 clean = clean_state();
  rd::State167 clean_round;
  check(rd::deserialize167(rd::serialize167(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    rd::State167 target = clean_state();
    const std::string before = rd::serialize167(target);
    const std::string error = rd::deserialize167(bad, &target);
    check(contains(error, needle), what);
    check(rd::serialize167(target) == before, what);
  };
  malformed(replaced(text, "weftforge-road167 1",
                     "weftforge-road167 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "networks count=11",
                     "networks count=999"),
            "count_range", "network count range refused");
  malformed(replaced(text, "category=highway",
                     "category=skyway"),
            "Malformed:network_category",
            "bad category refused");
  malformed(replaced(text, "kind=endpoint", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "surface=asphalt", "surface=ice"),
            "Malformed:segment_surface",
            "bad surface refused");
  malformed(replaced(text, "name=North%20highway",
                     "name=North%2fhighway"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=North%20highway",
                     "name=North highway"),
            "Malformed:network_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_highway",
                     "id=north..highway"),
            "NetworkIdInvalid", "invalid network id refused");
  malformed(replaced(text, "from_node=west_endpoint",
                     "from_node=west..endpoint"),
            "SegmentEndpointInvalid",
            "invalid endpoint id refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:segment_length",
            "noncanonical number refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(rd::deserialize167(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}
// Headless frame evidence: the real
// draw_vehicle with the road167 section
// inside, CPU-rasterized. EditorApp::frame
// needs an RHI device, so this is the real
// panel window, not a captured whole
// EditorApp frame.
std::vector<std::uint8_t> rasterize(
    const std::uint8_t* atlas_rgba, int atlas_w, int atlas_h,
    const th::Color& bg, int width, int height) {
  std::vector<std::uint8_t> image(
      static_cast<std::size_t>(width) *
          static_cast<std::size_t>(height) * 4,
      255);
  for (std::size_t i = 0; i + 3 < image.size(); i += 4) {
    image[i] = bg.r;
    image[i + 1] = bg.g;
    image[i + 2] = bg.b;
    image[i + 3] = 255;
  }
  const ImDrawData* draw = ImGui::GetDrawData();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "raster draw data present");
  if (draw == nullptr) return image;
  for (int list_index = 0; list_index < draw->CmdListsCount;
       ++list_index) {
    const ImDrawList* list = draw->CmdLists[list_index];
    for (const ImDrawCmd& cmd : list->CmdBuffer) {
      const int clip_x0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.x)));
      const int clip_y0 = std::max(
          0, static_cast<int>(std::floor(cmd.ClipRect.y)));
      const int clip_x1 = std::min(
          width, static_cast<int>(std::ceil(cmd.ClipRect.z)));
      const int clip_y1 = std::min(
          height, static_cast<int>(std::ceil(cmd.ClipRect.w)));
      for (unsigned int e = 0; e + 2 < cmd.ElemCount; e += 3) {
        const ImDrawVert& a =
            list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset + e]];
        const ImDrawVert& b = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 1]];
        const ImDrawVert& c = list->VtxBuffer
            [list->IdxBuffer[cmd.IdxOffset + e + 2]];
        const float area = (b.pos.x - a.pos.x) *
                               (c.pos.y - a.pos.y) -
                           (b.pos.y - a.pos.y) *
                               (c.pos.x - a.pos.x);
        if (std::fabs(area) < 1e-6f) continue;
        const int x0 = std::max(
            clip_x0,
            static_cast<int>(std::floor(std::min(
                a.pos.x, std::min(b.pos.x, c.pos.x)))));
        const int x1 = std::min(
            clip_x1,
            static_cast<int>(std::ceil(std::max(
                a.pos.x, std::max(b.pos.x, c.pos.x)))));
        const int y0 = std::max(
            clip_y0,
            static_cast<int>(std::floor(std::min(
                a.pos.y, std::min(b.pos.y, c.pos.y)))));
        const int y1 = std::min(
            clip_y1,
            static_cast<int>(std::ceil(std::max(
                a.pos.y, std::max(b.pos.y, c.pos.y)))));
        for (int y = y0; y < y1; ++y) {
          for (int x = x0; x < x1; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float w0 = ((b.pos.x - px) * (c.pos.y - py) -
                              (b.pos.y - py) * (c.pos.x - px)) /
                             area;
            const float w1 = ((c.pos.x - px) * (a.pos.y - py) -
                              (c.pos.y - py) * (a.pos.x - px)) /
                             area;
            const float w2 = 1.0f - w0 - w1;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            const float u = w0 * a.uv.x + w1 * b.uv.x +
                            w2 * c.uv.x;
            const float v = w0 * a.uv.y + w1 * b.uv.y +
                            w2 * c.uv.y;
            const int tx = std::clamp(
                static_cast<int>(u * static_cast<float>(atlas_w)),
                0, atlas_w - 1);
            const int ty = std::clamp(
                static_cast<int>(v * static_cast<float>(atlas_h)),
                0, atlas_h - 1);
            const std::size_t texel =
                (static_cast<std::size_t>(ty) *
                     static_cast<std::size_t>(atlas_w) +
                 static_cast<std::size_t>(tx)) *
                4;
            const ImDrawVert* verts[3] = {&a, &b, &c};
            const float weights[3] = {w0, w1, w2};
            float src[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            for (int k = 0; k < 3; ++k) {
              const std::uint32_t col = verts[k]->col;
              src[0] += weights[k] *
                        static_cast<float>(col & 0xffu);
              src[1] += weights[k] *
                        static_cast<float>((col >> 8) & 0xffu);
              src[2] += weights[k] *
                        static_cast<float>((col >> 16) & 0xffu);
              src[3] += weights[k] *
                        static_cast<float>((col >> 24) & 0xffu);
            }
            const float alpha =
                (src[3] / 255.0f) *
                (static_cast<float>(atlas_rgba[texel + 3]) /
                 255.0f);
            if (alpha <= 0.0f) continue;
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            for (int ch = 0; ch < 3; ++ch) {
              const float tex = static_cast<float>(
                  atlas_rgba[texel + static_cast<std::size_t>(ch)]);
              const float shaded = src[ch] * tex / 255.0f;
              const float dst =
                  static_cast<float>(image[pixel + ch]);
              image[pixel + ch] = static_cast<std::uint8_t>(
                  std::clamp(shaded * alpha + dst * (1.0f - alpha),
                             0.0f, 255.0f));
            }
            image[pixel + 3] = 255;
          }
        }
      }
    }
  }
  return image;
}

std::size_t count_non_clear(const std::vector<std::uint8_t>& img,
                            const th::Color& bg) {
  std::size_t count = 0;
  for (std::size_t i = 0; i + 3 < img.size(); i += 4)
    if (img[i] != bg.r || img[i + 1] != bg.g ||
        img[i + 2] != bg.b)
      ++count;
  return count;
}

bool png_sig_ok(const std::vector<std::uint8_t>& png) {
  const std::uint8_t sig[8] = {137, 80, 78, 71,
                               13,  10, 26, 10};
  if (png.size() < 24) return false;
  for (int i = 0; i < 8; ++i)
    if (png[static_cast<std::size_t>(i)] != sig[i])
      return false;
  return true;
}
std::uint32_t png_be32(const std::vector<std::uint8_t>& png,
                       std::size_t at) {
  return (static_cast<std::uint32_t>(png[at]) << 24) |
         (static_cast<std::uint32_t>(png[at + 1]) << 16) |
         (static_cast<std::uint32_t>(png[at + 2]) << 8) |
         png[at + 3];
}

void write_evidence_png(const std::string& dir,
                        const char* name,
                        const std::vector<std::uint8_t>& image,
                        int width, int height) {
  std::filesystem::create_directories(dir);
  const std::string path = dir + "/" + name;
  const int written = stbi_write_png(
      path.c_str(), width, height, 4, image.data(), width * 4);
  check(written != 0, "evidence png written");
  std::ifstream in(path, std::ios::binary);
  std::vector<std::uint8_t> png(
      (std::istreambuf_iterator<char>(in)),
      std::istreambuf_iterator<char>());
  check(png_sig_ok(png), "evidence png signature");
  check(png_be32(png, 16) == static_cast<std::uint32_t>(width) &&
            png_be32(png, 20) ==
                static_cast<std::uint32_t>(height),
        "evidence png IHDR dimensions");
  check(png.size() > 5000, "evidence png size sane");
  std::printf("EVIDENCE png=%s bytes=%zu canvas=%dx%d\n",
              path.c_str(), png.size(), width, height);
}


v64::VehiclePanel sample_panel() {
  v64::VehiclePanel panel;
  check(v64::add_vehicle(
            &panel, p79::default_vehicle(
                        "car", v64::VehicleType::Wheeled))
            .empty(),
        "frame vehicle64 add car");
  check(v64::add_vehicle(
            &panel, p79::default_vehicle(
                        "tank", v64::VehicleType::Tracked))
            .empty(),
        "frame vehicle64 add tank");
  check(v64::validate_panel(panel).empty() &&
            !panel.simulated,
        "frame vehicle64 panel validates, not simulated");
  return panel;
}

struct Frame167 {
  p79::VehicleState state;
  v64::VehiclePanel panel;
  p79::VehicleResult result;
};

void render_frame167(Frame167& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_vehicle(
      "Vehicle###vehicle", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "vehicle panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 5600;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame167 frame;
  frame.panel = sample_panel();
  frame.state.selected_id = "car";
  rd::State167& road = frame.state.road167;
  check(rd::load_demo167(&road).empty(),
        "frame load authored demo");
  road.last_status =
      "loaded authored demo (11 network rows, 10 "
      "distinct, 60 nodes, 50 segments, 6 named "
      "diagnostics; authored data only, nothing is "
      "routed or simulated)";
  road.last_error =
      "Road167ParameterOutOfRange:entity=segment:"
      "subject=broken_segment:"
      "field=west_mainline:length_milli_km:"
      "segment=west_mainline:length_milli_km=0:"
      "range=1..10000000";
  render_frame167(frame, ui, width, height);
  const rd::Probe167& probe = frame.result.road167_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.draw.rows_shown == 2 &&
            !frame.result.simulated &&
            frame.result.validation_error.empty() &&
            probe.network_count == 11 &&
            probe.node_count == 60 &&
            probe.segment_count == 50 &&
            probe.total_daily_demand_milli_vehicles ==
                430000000 &&
            probe.mean_daily_demand_milli_vehicles == 43000000 &&
            probe.total_length_milli_km == 320000 &&
            probe.mean_connectivity_permille == 449 &&
            probe.diagnostic_count == 6 &&
            probe.network_rows.size() == 11 &&
            probe.segment_rows.size() == 55 &&
            probe.diagnostics.size() == 6 && probe.authored_only,
        "road167 section inside vehicle panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_pathfinding=NOT_DONE") &&
            contains(probe.footer,
                     "traffic_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("road167_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en vehicle panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(rd::heal_first167(&road, nullptr).empty(),
          "frame heal step");
  road.last_error.clear();
  road.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, paved share clamped into the highway "
      "window, exit flow rebalanced to entry minus "
      "internal sink, dangling spur repointed at the "
      "interchange, placeholder connector authored "
      "between components, duplicate network dropped; "
      "runtime pathfinding NOT_DONE, traffic "
      "simulation NOT_DONE)";
  render_frame167(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.network_count == 10 &&
            probe.node_count == 60 &&
            probe.segment_count == 51 &&
            probe.total_daily_demand_milli_vehicles ==
                430000000 &&
            probe.mean_daily_demand_milli_vehicles == 43000000 &&
            probe.total_length_milli_km == 321001 &&
            probe.mean_connectivity_permille == 472 &&
            probe.summary.status == "ok" &&
            probe.network_rows[1].network_id == "city_arterial" &&
            probe.network_rows[1].category == "arterial" &&
            probe.network_rows[1].status == "ok" &&
            probe.segment_rows[0].network_id == "north_highway" &&
            probe.segment_rows[0].segment_id == "west_mainline" &&
            probe.segment_rows[0].kind == "mainline",
        "healed road167 stands in frame, rows read");
  (void)capture("road167_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::VehicleResult null_result = p79::draw_vehicle(
      "Vehicle###vehicle", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "vehicle panel null state refused by name");
  rd::SectionResult167 null_section =
      rd::render_section167(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "road167 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance167-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor167 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
