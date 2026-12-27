// One-hundred-seventy-fourth cut B group: editor
// port / shipping upgrade data layer
// (editor_port174.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section and the logistics173
// warehouse section; no new panel
// exists in the registry and the port
// definitions sit beside what they berth and ship).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - port definitions (id, name, kind
//     container_terminal/inland_port/ferry_port/bulk_terminal/
//     oil_terminal/naval_base/cruise_terminal/fishing_harbor,
//     water-depth / harbor-area /
//     firefighting-capacity / daily-cargo-demand /
//     daily-berth-capacity / cargo-inbound /
//     cargo-outbound / cargo-losses /
//     tide-window-share / temperature parameters
//     with stated legal domains, port-kind
//     agreement, exact inbound-outbound-losses cargo
//     conservation), node tables (crane_yard/
//     repair_dock/passenger_terminal/anchorage/fuel_dock/
//     berth/customs/storage_yard kinds,
//     milli coordinates, laytime_share, signed
//     net cargo flow sign rules, storage_yard stored-cargo
//     / storage-capacity constraints, authored cargo
//     definitions with dwell stage / handling need
//     / reefer need / temperature window) and
//     shipping-route link tables (trunk_route/
//     feeder_route/connector/ferry_route/tanker_route/
//     channel kinds, container_ship/barge/
//     tug_assist/rail_ferry/naval_vessel/pipeline
//     vessels, from/to nodes, length / waypoint-count
//     / channel-section / channel-depth-rating /
//     route_loss-share / flow / flow-capacity /
//     route_loss, route_loss agreement) as component /
//     connectivity / cargo pure functions withheld
//     by name;
//   - named diagnostics (duplicate port id,
//     empty name, parameter out of range,
//     port-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     route-loss conflict, cargo imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, dwell risk,
//     overstorage, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (dwell, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the port174 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime shipping simulation
// NOT_DONE, inventory simulation NOT_DONE,
// persistence NOT_DONE; real window / real click
// / GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only).
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor174.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance174-20261227).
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

#include "weftforge/editor/editor_ecology65.h"
#include "weftforge/editor/editor_port174.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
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

namespace fi = wf::editor::port174;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic174* diag_of(
    const std::vector<fi::Diagnostic174>& diagnostics,
    fi::DiagnosticKind174 kind, const char* subject) {
  for (const fi::Diagnostic174& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean inland_port port: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Port174 clean_port(const char* id) {
  fi::Port174 port = fi::make_port174(
      id, id, fi::PortKind174::InlandPort, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  port.nodes.push_back(fi::make_node174(
      "berth_node", "Berth", fi::NodeKind174::Berth,
      -12000000, 0, 10000, 5000000, 4000000));
  port.nodes.push_back(fi::make_node174(
      "fuel_dock_node", "Fuel dock", fi::NodeKind174::FuelDock,
      -4000000, 0, 10000, 6000000, 0));
  port.nodes.push_back(fi::make_node174(
      "passenger_terminal_node", "Passenger terminal",
      fi::NodeKind174::PassengerTerminal, 0, 0, 10000, 4000000, 0));
  port.nodes.push_back(fi::make_node174(
      "customs", "Customs", fi::NodeKind174::Customs, 6000000,
      0, 10000, 3000000, -2500000));
  port.nodes.push_back(fi::make_node174(
      "storage_yard_node", "Storage yard", fi::NodeKind174::StorageYard,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  port.nodes.push_back(fi::make_node174(
      "repair_dock_node", "Repair dock", fi::NodeKind174::RepairDock,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&port](const char* link_id,
                            fi::LinkKind174 kind,
                            fi::Vessel174 vessel,
                            const char* from, const char* to,
                            std::int64_t length) {
    port.links.push_back(fi::make_link174(
        link_id, link_id, kind, vessel, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_main", fi::LinkKind174::TrunkRoute,
       fi::Vessel174::ContainerShip, "berth_node", "fuel_dock_node", 12000);
  link("ferry_route", fi::LinkKind174::FerryRoute,
       fi::Vessel174::Barge, "fuel_dock_node", "passenger_terminal_node", 2000);
  link("customs_feed", fi::LinkKind174::FeederRoute,
       fi::Vessel174::ContainerShip, "passenger_terminal_node", "customs", 5000);
  link("storage_yard_tie", fi::LinkKind174::Connector,
       fi::Vessel174::TugAssist, "fuel_dock_node", "storage_yard_node", 3000);
  link("repair_dock_channel", fi::LinkKind174::Channel,
       fi::Vessel174::ContainerShip, "customs", "repair_dock_node", 1000);
  return port;
}

// A clean two-port state.
fi::State174 clean_state() {
  fi::State174 state;
  state.ports.push_back(clean_port("coastal_inland_port"));
  state.ports.push_back(clean_port("ring_inland_port"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeShippingSimulationDone &&
            !fi::kInventorySimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredPortOnly &&
            fi::kAppPanelCount174 == 68 &&
            fi::kI18nEntryCount174 == 114 &&
            fi::kCjkMergeCount174 == 359 &&
            !fi::kA3Authorized && !fi::kBeyondUeClaimed,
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
  check(contains(fi::claim_runtime_shipping_simulation174(),
                 "RuntimeTransportSimulationRefused") &&
            contains(fi::claim_runtime_shipping_simulation174(),
                     "NOT_DONE") &&
            contains(fi::claim_inventory_simulation174(),
                     "InventorySimulationRefused") &&
            contains(fi::claim_inventory_simulation174(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence174(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window174(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window174(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State174 demo = fi::make_demo_state174();
  check(fi::validate_state174(demo).empty(),
        "demo structurally valid");
  const fi::Summary174 summary = fi::summary174(demo);
  check(summary.port_count == 11 &&
            summary.distinct_port_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_cargo_demand_milli_t == 380000000 &&
            summary.mean_daily_cargo_demand_milli_t == 38000000 &&
            summary.total_harbor_area_milli_m2 == 41450000 &&
            summary.mean_harbor_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_cargo_inbound_milli_t_day ==
                442000000 &&
            summary.total_cargo_outbound_milli_t_day ==
                380000000 &&
            summary.total_cargo_losses_milli_t_day == 52000000 &&
            summary.total_stored_cargo_milli_t == 20000000 &&
            summary.total_storage_capacity_milli_t ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_port_count == 6 &&
            summary.customs_count == 10 &&
            summary.mean_dwell_stage_milli == 3000 &&
            summary.total_handling_need_milli_t_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.port_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic174> diagnostics =
      fi::diagnostics174(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind174::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind174::PortKindConflict,
                    "tidewindowless_ferry_port") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind174::CargoImbalance,
                    "imbalanced_inland_port") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind174::DanglingNode,
                    "dangling_inland_port") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind174::DisconnectedComponent,
                    "disconnected_inland_port") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind174::DuplicatePortId,
                    "north_container_terminal") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe174(demo), "registry=68") &&
            contains(fi::describe174(demo),
                     "runtime_shipping_simulation=NOT_DONE") &&
            contains(fi::describe174(demo),
                     "inventory_simulation=NOT_DONE") &&
            contains(fi::describe174(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe174(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State174 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first174(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count174(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary174 healed_summary = fi::summary174(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.port_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_cargo_outbound_milli_t_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_port_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first174(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first174(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State174 clean = clean_state();
  check(fi::diagnostic_count174(clean) == 0,
        "clean state no diagnostics");
  const fi::PortEvaluation174 evaluation =
      fi::evaluate_port174(clean, "coastal_inland_port");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.crane_yard_count == 0 &&
            evaluation.berth_count == 1 &&
            evaluation.customs_count == 1 &&
            evaluation.storage_yard_count == 1 &&
            evaluation.total_net_cargo_flow_milli_t_day == 1000000 &&
            evaluation.total_stored_cargo_milli_t ==
                2000000 &&
            evaluation.total_storage_capacity_milli_t ==
                4000000 &&
            evaluation.storage_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_vessel_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_cargo_flow_milli_t_day == 5000000 &&
            evaluation.total_link_route_capacity_milli_t_day ==
                10000000 &&
            evaluation.mean_channel_depth_rating_milli_dm == 10000 &&
            evaluation.mean_waypoint_count_milli == 2000 &&
            evaluation.inventory_residual_milli_m3_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_dwell_stage_milli == 3000 &&
            evaluation.total_handling_need_milli_t_day ==
                5000 &&
            evaluation.mean_reefer_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Port174& port = clean.ports[0];
  check(fi::node_degree174(port, "fuel_dock_node") == 3 &&
            fi::node_degree174(port, "repair_dock_node") == 1 &&
            fi::node_degree174(port, "ghost_node") == 0 &&
            fi::component_count174(port) == 1 &&
            fi::link_kind_count174(port,
                                   fi::LinkKind174::FeederRoute) ==
                1 &&
            fi::node_kind_count174(port,
                                  fi::NodeKind174::StorageYard) ==
                1,
        "degree and kind counts");
  check(fi::expected_route_loss174(port.links[0]) == 20000,
        "expected route_loss flow times route_loss share");

  const fi::State174 demo = fi::make_demo_state174();
  const fi::PortEvaluation174 north =
      fi::evaluate_port174(demo, "north_container_terminal");
  check(north.withheld &&
            contains(north.status, "DuplicatePortId") &&
            north.connectivity_permille == 820,
        "duplicate port evaluation withheld by name");
  const fi::PortEvaluation174 split = fi::evaluate_port174(
      demo, "disconnected_inland_port");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::PortEvaluation174 dc =
      fi::evaluate_port174(demo, "naval_base_port");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_fill_permille == 500,
        "naval_base evaluation clean known values");
  const fi::PortEvaluation174 unknown =
      fi::evaluate_port174(demo, "no_such_port");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownPort"),
        "unknown port withheld by name");
  const std::vector<fi::PortRow174> rows =
      fi::port_rows174(demo);
  check(rows.size() == 11 &&
            rows[0].port_id == "north_container_terminal" &&
            rows[0].kind == "container_terminal" &&
            rows[10].status == "DuplicatePortId",
        "port rows read");
  const std::vector<fi::LinkRow174> link_rows =
      fi::link_rows174(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_main" &&
            link_rows[0].from_node == "berth_node",
        "link rows read");
  const std::vector<fi::NodeRow174> node_rows =
      fi::node_rows174(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].port_id == "north_container_terminal" &&
            node_rows[4].node_id == "storage_yard_node" &&
            node_rows[4].kind == "storage_yard" &&
            node_rows[4].cargo == "general" &&
            node_rows[4].dwell_stage_milli == 3000 &&
            node_rows[4].laytime_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with cargo definition");
  // An empty name does not withhold a figure.
  fi::State174 unnamed = clean_state();
  unnamed.ports[0].name = "";
  const fi::PortEvaluation174 unnamed_eval =
      fi::evaluate_port174(unnamed, "coastal_inland_port");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count174(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State174 state,
                 fi::DiagnosticKind174 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count174(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic174& diagnostic :
       fi::diagnostics174(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first174(&state, &link).empty(), what);
  check(fi::diagnostic_count174(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name174(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind174;
  {
    fi::State174 state = clean_state();
    state.ports.push_back(state.ports[0]);
    expect_heal(state, Kind::DuplicatePortId,
                "duplicate port id named and healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].name = "  ";
    expect_heal(state, Kind::EmptyPortName,
                "empty port name named and healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].firefighting_capacity_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "port firefighting capacity out of range named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[0].laytime_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node laytime_share out of range named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].kind = fi::PortKind174::FerryPort;
    state.ports[0].tide_window_share_milli_permille = 0;
    expect_heal(state, Kind::PortKindConflict,
                "ferry_port tide-window window named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].kind = fi::PortKind174::NavalBase;
    state.ports[0].firefighting_capacity_milli_kw = 50000;
    expect_heal(state, Kind::PortKindConflict,
                "naval_base nonzero firefighting capacity named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes.push_back(state.ports[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links.push_back(state.ports[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State174 state = clean_state();
    fi::Link174 copy = state.ports[0].links[0];
    copy.id = "inbound_main_copy";
    state.ports[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].kind = fi::PortKind174::ContainerTerminal;
    state.ports[0].water_depth_milli_dm = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "feeder_route/rating in container_terminal named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].vessel =
        fi::Vessel174::NavalVessel;
    expect_heal(state, Kind::TopologyConflict,
                "naval_vessel outside naval_base/ferry_port/bulk_terminal named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].kind = fi::PortKind174::OilTerminal;
    state.ports[0].harbor_area_milli_m2 = 100000;
    state.ports[0].links[0].channel_depth_rating_milli_dm = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "oil_terminal channel-depth rating cap named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].kind = fi::PortKind174::FishingHarbor;
    state.ports[0].tide_window_share_milli_permille = 300000;
    state.ports[0].harbor_area_milli_m2 = 50000;
    state.ports[0].firefighting_capacity_milli_kw = 100000;
    state.ports[0].temperature_milli_c = 5000;
    state.ports[0].links[0].channel_depth_rating_milli_dm = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "fishing_harbor rating cap named/healed");
  }
  {
    fi::State174 state = clean_state();
    for (fi::Link174& link : state.ports[0].links)
      link.vessel = fi::Vessel174::NavalVessel;
    state.ports[0].kind = fi::PortKind174::NavalBase;
    state.ports[0].firefighting_capacity_milli_kw = 0;
    state.ports[0].water_depth_milli_dm = 100000;
    for (fi::Link174& link : state.ports[0].links) {
      link.channel_depth_rating_milli_dm = 100000;
      link.loss_share_milli_permille = 50000;
      link.route_loss_milli_t_day = 50000;
    }
    state.ports[0].links[2].kind = fi::LinkKind174::TrunkRoute;
    expect_heal(state, Kind::TopologyConflict,
                "naval_base route_loss share cap named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].waypoint_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[1].to_node = "fuel_dock_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].channel_depth_rating_milli_dm = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under water depth named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[1].to_node = "customs";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[4].kind = fi::LinkKind174::TankerRoute;
    expect_heal(state, Kind::TopologyConflict,
                "tanker_route without anchorage/fuel_dock "
                "named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links.push_back(fi::make_link174(
        "meter_tie", "meter_tie", fi::LinkKind174::Connector,
        fi::Vessel174::ContainerShip, "fuel_dock_node", "repair_dock_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes.push_back(fi::make_node174(
        "crane_yard_node", "CraneYard node",
        fi::NodeKind174::CraneYard, 0, 3000000, 10000, 1000000,
        0));
    state.ports[0].links.push_back(fi::make_link174(
        "crane_yard_tie", "crane_yard_tie", fi::LinkKind174::Connector,
        fi::Vessel174::ContainerShip, "fuel_dock_node", "crane_yard_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "crane_yard degree below two named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[0].net_cargo_flow_milli_t_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "berth negative net cargo flow named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[3].net_cargo_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "customs positive net cargo flow named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[1].net_cargo_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net cargo flow named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[3].stored_cargo_milli_t = 1000000;
    state.ports[0].nodes[3].storage_capacity_milli_t =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored cargo on cargo node named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].stored_cargo_milli_t = 0;
    state.ports[0].nodes[4].storage_capacity_milli_t = 0;
    expect_heal(state, Kind::TopologyConflict,
                "storage_yard net cargo flow without storage_yard capacity "
                "named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[0].net_cargo_flow_milli_t_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net cargo flow over route capacity named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].stored_cargo_milli_t = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over storage_yard capacity named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].route_loss_milli_t_day = 900000;
    expect_heal(state, Kind::RouteLossConflict,
                "route_loss disagreement named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].cargo_inbound_milli_t_day = 90000000;
    expect_heal(state, Kind::CargoImbalance,
                "inventory imbalance named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links.push_back(fi::make_link174(
        "ghost_channel", "ghost_channel", fi::LinkKind174::Channel,
        fi::Vessel174::ContainerShip, "fuel_dock_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes.push_back(fi::make_node174(
        "spare_node", "Spare node", fi::NodeKind174::Anchorage, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[3].from_node = "customs";
    state.ports[0].links[3].to_node = "storage_yard_node";
    state.ports[0].links[4].from_node = "storage_yard_node";
    state.ports[0].links[4].to_node = "repair_dock_node";
    state.ports[0].links.erase(state.ports[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "port rows over capacity named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.max_nodes_per_port = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.max_links_per_port = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.max_total_length_per_port = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].daily_cargo_demand_milli_t = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State174 state = clean_state();
    state.ports[0].links[0].cargo_flow_milli_t_day = 3000000;
    state.ports[0].links[0].route_loss_milli_t_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link cargo flow over capacity named/healed");
  }
  // StorageYard filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].net_cargo_flow_milli_t_day = 500000;
    check(fi::diagnostic_count174(state) == 0,
          "storage_yard release authored clean");
    state.ports[0].nodes[4].net_cargo_flow_milli_t_day = -500000;
    check(fi::diagnostic_count174(state) == 0,
          "storage_yard fill authored clean");
  }
}


void test_cargo_definitions() {
  using Kind = fi::DiagnosticKind174;
  // Low-grade: laytime share under twenty milli
  // permille per milli t/day of handling need.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].laytime_share_milli_permille =
        50000;
    expect_heal(state, Kind::DwellRisk,
                "dwell risk named/healed");
  }
  // OverstorageRisk: laytime_share over 900000 on a
  // non-high_value cargo in a non-fishing_harbor port.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].stored_cargo_milli_t =
        3800000;
    expect_heal(state, Kind::OverstorageRisk,
                "overstorage named/healed");
  }
  // HighValue is exempt from overstorage.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].cargo = fi::Cargo174::HighValue;
    state.ports[0].nodes[4].stored_cargo_milli_t =
        3800000;
    check(fi::diagnostic_count174(state) == 0,
          "high_value overstorage exempt authored clean");
  }
  // NavalBase ports are exempt from overstorage.
  {
    fi::State174 state;
    state.ports.push_back(
        fi::make_demo_state174().ports[4]);
    state.ports[0].nodes[4].stored_cargo_milli_t =
        3800000;
    check(fi::diagnostic_count174(state) == 0,
          "naval_base overstorage exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // cargo window.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].temp_min_milli_c = 40000;
    state.ports[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Cargo definition must match the node kind:
  // empty cargo on an customs.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].cargo = fi::Cargo174::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty customs named/healed");
  }
  // Non-empty cargo on a passive node.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[1].cargo = fi::Cargo174::Perishable;
    state.ports[0].nodes[1].dwell_stage_milli = 2000;
    state.ports[0].nodes[1].handling_need_milli_t_day = 4000;
    state.ports[0].nodes[1].reefer_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "cargo on passive node named/healed");
  }
  // Dwell stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].dwell_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "dwell stage out of range named/healed");
  }
  // Transactional cargo edits: a set_node that
  // would author dwell is refused whole.
  {
    fi::State174 state = clean_state();
    const std::string before = fi::serialize174(state);
    fi::Node174 dry = *state.ports[0].find_node("storage_yard_node");
    dry.laytime_share_milli_permille = 10000;
    check(contains(fi::set_node174(&state, "coastal_inland_port",
                                   dry),
                   "DwellRisk"),
          "dwell edit refused by name");
    check(fi::serialize174(state) == before,
          "refused dwell edit byte-identical");
    // A different cargo authored atomically is
    // accepted (perishable, finishing, warmer window).
    fi::Node174 perishable =
        *state.ports[0].find_node("storage_yard_node");
    perishable.cargo = fi::Cargo174::Perishable;
    perishable.dwell_stage_milli = 4000;
    perishable.handling_need_milli_t_day = 6000;
    perishable.reefer_need_milli_hours_day = 9000;
    perishable.temp_min_milli_c = 10000;
    perishable.temp_max_milli_c = 35000;
    check(fi::set_node174(&state, "coastal_inland_port", perishable)
              .empty(),
          "atomic cargo definition edit accepted");
    const fi::PortEvaluation174 evaluation =
        fi::evaluate_port174(state, "coastal_inland_port");
    check(!evaluation.withheld &&
              evaluation.mean_dwell_stage_milli == 4000 &&
              evaluation.total_handling_need_milli_t_day ==
                  6000 &&
              evaluation.mean_reefer_need_milli_hours_day ==
                  9000,
          "cargo oversizes follow authored cargo");
    // Port ambient outside the perishable window is
    // refused whole.
    const std::string before_params =
        fi::serialize174(state);
    const std::string error = fi::set_port_params174(
        &state, "coastal_inland_port", fi::PortKind174::InlandPort,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside cargo window refused by name");
    check(fi::serialize174(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under dwell: the port
  // figure is not guessed.
  {
    fi::State174 state = clean_state();
    state.ports[0].nodes[4].laytime_share_milli_permille =
        10000;
    const fi::PortEvaluation174 evaluation =
        fi::evaluate_port174(state, "coastal_inland_port");
    check(evaluation.withheld &&
              contains(evaluation.status, "DwellRisk"),
          "dwell evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State174 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize174(state) == before, what);
  };

  check(fi::add_port174(&state, clean_port("extra_port"))
            .empty() &&
            state.ports.size() == 3,
        "add port");
  {
    const std::string before = fi::serialize174(state);
    const std::string error =
        fi::add_port174(&state, clean_port("extra_port"));
    check(contains(error, "DuplicatePortId"),
          "add duplicate port refused by name");
    unchanged(before, "refused add port byte-identical");
  }
  check(fi::rename_port_id174(&state, "extra_port",
                              "renamed_port")
                .empty() &&
            state.find_port("renamed_port") != nullptr,
        "rename port id");
  check(fi::set_port_name174(&state, "renamed_port",
                             "Renamed Port")
            .empty(),
        "set port name");
  {
    const std::string before = fi::serialize174(state);
    check(contains(fi::set_port_name174(&state, "renamed_port",
                                        ""),
                   "EmptyPortName"),
          "empty port name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic port kind + parameters: inland_port to
  // ferry_port in one edit, no intermediate conflict.
  check(fi::set_port_params174(
            &state, "renamed_port", fi::PortKind174::FerryPort,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set port params atomically");
  {
    const std::string before = fi::serialize174(state);
    // ContainerTerminal pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_port_params174(
        &state, "renamed_port", fi::PortKind174::ContainerTerminal,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_port_params174(
        &state, "renamed_port", fi::PortKind174::FerryPort,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "CargoImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_port174(&state, "no_such_port"),
                 "PortUnknown"),
        "remove unknown port refused by name");
  check(fi::remove_port174(&state, "renamed_port").empty() &&
            state.ports.size() == 2,
        "remove port");

  // Node edits.
  check(fi::add_node174(&state, "coastal_inland_port",
                       fi::make_node174(
                           "spare_anchorage", "Spare bulk bay",
                           fi::NodeKind174::Anchorage, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize174(state);
    fi::Node174 bad = *state.ports[0].find_node("berth_node");
    bad.net_cargo_flow_milli_t_day = -1000000;
    check(contains(fi::set_node174(&state, "coastal_inland_port",
                                  bad),
                   "TopologyConflict"),
          "berth negative net cargo flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node174 over = *state.ports[0].find_node("storage_yard_node");
    over.stored_cargo_milli_t = 9000000;
    check(contains(fi::set_node174(&state, "coastal_inland_port",
                                  over),
                   "CapacityExceeded"),
          "stored over storage_yard capacity edit refused");
    unchanged(before, "refused storage_yard edit byte-identical");
  }
  {
    fi::Node174 store = *state.ports[0].find_node("storage_yard_node");
    store.net_cargo_flow_milli_t_day = 500000;  // release
    check(fi::set_node174(&state, "coastal_inland_port", store)
              .empty(),
          "storage_yard release edit accepted");
    store.net_cargo_flow_milli_t_day = -500000;  // fill again
    check(fi::set_node174(&state, "coastal_inland_port", store)
              .empty(),
          "storage_yard fill edit accepted");
  }
  check(fi::rename_node_id174(&state, "coastal_inland_port",
                             "repair_dock_node", "meter_main")
                .empty() &&
            state.ports[0].find_node("meter_main") != nullptr &&
            state.ports[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node174(&state, "coastal_inland_port",
                                   "fuel_dock_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id174(&state,
                                      "coastal_inland_port",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize174(state);
    fi::Link174 bad = *state.ports[0].find_link("inbound_main");
    bad.channel_depth_rating_milli_dm = 400;
    check(contains(fi::set_link174(&state, "coastal_inland_port",
                                   bad),
                   "TopologyConflict"),
          "rating under water depth edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link174 lossy = *state.ports[0].find_link("inbound_main");
    lossy.route_loss_milli_t_day = 900000;
    check(contains(fi::set_link174(&state, "coastal_inland_port",
                                   lossy),
                   "RouteLossConflict"),
          "route_loss disagreement edit refused");
    unchanged(before, "refused route_loss edit byte-identical");
  }
  check(fi::add_link174(&state, "coastal_inland_port",
                        fi::make_link174(
                            "hub_ferry_route", "hub_ferry_route",
                            fi::LinkKind174::Connector,
                            fi::Vessel174::RailFerry, "fuel_dock_node",
                            "passenger_terminal_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id174(&state, "coastal_inland_port",
                              "hub_ferry_route", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link174(&state, "coastal_inland_port",
                         "inbound_main", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link174(&state, "coastal_inland_port",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link174(&state,
                                    "coastal_inland_port",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity174(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize174(state);
    check(contains(fi::set_capacity174(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits174(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits174(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State174 demo;
  check(fi::load_demo174(&demo).empty() &&
            fi::diagnostic_count174(demo) == 6,
        "load demo");
  check(fi::set_port_name174(&demo, "coastal_inland_port",
                             "City Inland Port")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear174(&demo).empty() && demo.ports.empty(),
        "clear");
  check(contains(fi::add_port174(nullptr, clean_port("x_port")),
                 "NullTarget"),
        "add port null refused by name");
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
  const fi::State174 demo = fi::make_demo_state174();
  const std::string text = fi::serialize174(demo);
  fi::State174 round;
  check(fi::deserialize174(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize174(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count174(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State174 clean = clean_state();
  fi::State174 clean_round;
  check(fi::deserialize174(fi::serialize174(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State174 target = clean_state();
    const std::string before = fi::serialize174(target);
    const std::string error = fi::deserialize174(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize174(target) == before, what);
  };
  malformed(replaced(text, "weftforge-port174 1",
                     "weftforge-port174 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "ports count=11",
                     "ports count=999"),
            "count_range", "port count range refused");
  malformed(replaced(text, "port_kind=container_terminal",
                     "port_kind=skyway"),
            "Malformed:port_kind",
            "bad port kind refused");
  malformed(replaced(text, "kind=berth", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "vessel=tug_assist", "vessel=ice"),
            "Malformed:link_vessel",
            "bad vessel refused");
  malformed(replaced(text, "name=north_container_terminal",
                     "name=north%2fcontainer_terminal"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_container_terminal",
                     "name=north container_terminal"),
            "Malformed:port_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_container_terminal",
                     "id=north..container_terminal"),
            "PortIdInvalid", "invalid port id refused");
  malformed(replaced(text, "from_node=berth_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_cargo_milli_t=2000000",
                     "stored_cargo_milli_t=02000000"),
            "Malformed:node_stored_cargo",
            "noncanonical stored cargo refused");
  malformed(replaced(text, "cargo=general", "cargo=skyweed"),
            "Malformed:node_cargo", "bad cargo refused");
  malformed(replaced(text, "dwell_stage_milli=3000",
                     "dwell_stage_milli=03000"),
            "Malformed:node_dwell_stage",
            "noncanonical dwell stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize174(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the port174 section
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

e65::EcologyPanel sample_panel() {
  e65::EcologyPanel panel;
  e65::Species tree;
  tree.id = "canopy_tree";
  check(e65::add_species(&panel, tree).empty(),
        "frame ecology65 add cargo");
  e65::Species shrub;
  shrub.id = "reed_shrub";
  shrub.kind = e65::SpeciesKind::Shrub;
  shrub.density_per_hectare = 900.0f;
  shrub.min_spacing_m = 3.0f;
  shrub.mature_height_m = 3.0f;
  shrub.growth_rate_m_per_year = 0.5f;
  shrub.lifespan_years = 40.0f;
  check(e65::add_species(&panel, shrub).empty(),
        "frame ecology65 add shrub");
  e65::DistributionZone zone;
  zone.id = "north_zone";
  zone.species_id = "canopy_tree";
  check(e65::add_zone(&panel, zone).empty(),
        "frame ecology65 add zone");
  check(e65::validate_panel(panel).empty() &&
            !panel.applied_to_scene,
        "frame ecology65 panel validates, not applied");
  return panel;
}

struct Frame174 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame174(Frame174& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_ecology(
      "Ecology / Foliage###ecology", &frame.state,
      &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "ecology panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 3800;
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

  Frame174 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State174& port = frame.state.port174;
  check(fi::load_demo174(&port).empty(),
        "frame load authored demo");
  port.last_status =
      "loaded authored demo (11 port rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "shipped or stored)";
  port.last_error =
      "Port174ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=inbound_main:length_milli_km:"
      "link=inbound_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame174(frame, ui, width, height);
  const fi::Probe174& probe =
      frame.result.port174_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.port_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_cargo_demand_milli_t ==
                380000000 &&
            probe.mean_daily_cargo_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.customs_count == 10 &&
            probe.mean_dwell_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.port_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "port174 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_shipping_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "inventory_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame174(frame, ui, width, height);
  render_frame174(frame, ui, width, height);
  render_frame174(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("port174_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first174(&port, nullptr).empty(),
          "frame heal step");
  port.last_error.clear();
  port.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, tide-window share clamped into the "
      "ferry_port window, cargo outbound rebalanced "
      "to cargo inbound minus cargo losses, dangling "
      "channel repointed at the berth node, "
      "placeholder connector link authored between "
      "components, duplicate port dropped; runtime "
      "shipping simulation NOT_DONE, inventory "
      "simulation NOT_DONE)";
  render_frame174(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.port_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_cargo_demand_milli_t ==
                380000000 &&
            probe.mean_daily_cargo_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.port_rows[1].port_id == "coastal_inland_port" &&
            probe.port_rows[1].kind == "inland_port" &&
            probe.port_rows[1].status == "ok" &&
            probe.link_rows[0].port_id ==
                "north_container_terminal" &&
            probe.link_rows[0].link_id ==
                "inbound_main" &&
            probe.link_rows[0].kind == "trunk_route" &&
            probe.node_rows[4].cargo == "general",
        "healed port174 stands in frame, rows read");
  (void)capture("port174_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult174 null_section =
      fi::render_section174(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "port174 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance174-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_cargo_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor174 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
