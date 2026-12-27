// One-hundred-seventy-fifth cut B group: editor
// railway / track upgrade data layer
// (editor_rail175.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section and the port174 shipping
// section; no new panel exists in the
// registry and the rail network
// definitions sit beside what they carry).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - network definitions (id, name, kind
//     mainline/branch/metro/freight_yard/
//     industrial_spur/high_speed/depot_line/mountain_line,
//     network-length / corridor-area /
//     firefighting-capacity / daily-traffic-demand /
//     daily-line-capacity / freight-inbound /
//     freight-outbound / freight-losses /
//     service-window-share / temperature parameters
//     with stated legal domains, network-kind
//     agreement, exact inbound-outbound-losses freight
//     conservation), node tables (signal_box/
//     turntable/platform/siding/fuel_point/
//     station/freight_terminal/depot kinds,
//     milli coordinates, schedule_share, signed
//     net freight flow sign rules, depot stored-freight
//     / storage-capacity constraints, authored freight
//     definitions with handling stage / handling need
//     / reefer need / temperature window) and
//     railway link tables (trunk_line/
//     feeder_line/connector/passenger_line/fuel_line/
//     running_line kinds, freight_train/shunter/
//     banking_locomotive/passenger_train/express_train/works_train
//     trains, from/to nodes, length / signal-count
//     / formation-section / signalling-coverage /
//     transit_loss-share / flow / flow-capacity /
//     transit_loss, transit_loss agreement) as component /
//     connectivity / freight pure functions withheld
//     by name;
//   - named diagnostics (duplicate network id,
//     empty name, parameter out of range,
//     network-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     transit-loss conflict, freight imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, dwell risk,
//     overstock, temperature conflict) healed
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
//     draw_ecology with the rail175 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime train simulation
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
//   tests/test_editor175.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance175-20261227).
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
#include "weftforge/editor/editor_rail175.h"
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

namespace fi = wf::editor::rail175;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic175* diag_of(
    const std::vector<fi::Diagnostic175>& diagnostics,
    fi::DiagnosticKind175 kind, const char* subject) {
  for (const fi::Diagnostic175& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean branch network: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Rail175 clean_network(const char* id) {
  fi::Rail175 network = fi::make_rail175(
      id, id, fi::RailKind175::Branch, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  network.nodes.push_back(fi::make_node175(
      "station_node", "Station", fi::NodeKind175::Station,
      -12000000, 0, 10000, 5000000, 4000000));
  network.nodes.push_back(fi::make_node175(
      "fuel_point_node", "Fuel point", fi::NodeKind175::FuelPoint,
      -4000000, 0, 10000, 6000000, 0));
  network.nodes.push_back(fi::make_node175(
      "platform_node", "Platform",
      fi::NodeKind175::Platform, 0, 0, 10000, 4000000, 0));
  network.nodes.push_back(fi::make_node175(
      "freight_terminal", "Freight terminal", fi::NodeKind175::FreightTerminal, 6000000,
      0, 10000, 3000000, -2500000));
  network.nodes.push_back(fi::make_node175(
      "depot_node", "Depot", fi::NodeKind175::Depot,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  network.nodes.push_back(fi::make_node175(
      "turntable_node", "Turntable", fi::NodeKind175::Turntable,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&network](const char* link_id,
                            fi::LinkKind175 kind,
                            fi::Train175 train,
                            const char* from, const char* to,
                            std::int64_t length) {
    network.links.push_back(fi::make_link175(
        link_id, link_id, kind, train, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_main", fi::LinkKind175::TrunkLine,
       fi::Train175::FreightTrain, "station_node", "fuel_point_node", 12000);
  link("passenger_line", fi::LinkKind175::PassengerLine,
       fi::Train175::Shunter, "fuel_point_node", "platform_node", 2000);
  link("freight_terminal_feed", fi::LinkKind175::FeederLine,
       fi::Train175::FreightTrain, "platform_node", "freight_terminal", 5000);
  link("depot_tie", fi::LinkKind175::Connector,
       fi::Train175::BankingLocomotive, "fuel_point_node", "depot_node", 3000);
  link("turntable_running_line", fi::LinkKind175::RunningLine,
       fi::Train175::FreightTrain, "freight_terminal", "turntable_node", 1000);
  return network;
}

// A clean two-network state.
fi::State175 clean_state() {
  fi::State175 state;
  state.networks.push_back(clean_network("coastal_branch"));
  state.networks.push_back(clean_network("ring_branch"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeTrainSimulationDone &&
            !fi::kInventorySimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredRailOnly &&
            fi::kAppPanelCount175 == 68 &&
            fi::kI18nEntryCount175 == 114 &&
            fi::kCjkMergeCount175 == 359 &&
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
  check(contains(fi::claim_runtime_train_simulation175(),
                 "RuntimeTransnetworkSimulationRefused") &&
            contains(fi::claim_runtime_train_simulation175(),
                     "NOT_DONE") &&
            contains(fi::claim_inventory_simulation175(),
                     "InventorySimulationRefused") &&
            contains(fi::claim_inventory_simulation175(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence175(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window175(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window175(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State175 demo = fi::make_demo_state175();
  check(fi::validate_state175(demo).empty(),
        "demo structurally valid");
  const fi::Summary175 summary = fi::summary175(demo);
  check(summary.network_count == 11 &&
            summary.distinct_network_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_traffic_demand_milli_t == 380000000 &&
            summary.mean_daily_traffic_demand_milli_t == 38000000 &&
            summary.total_corridor_area_milli_m2 == 41450000 &&
            summary.mean_corridor_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_freight_inbound_milli_t_day ==
                442000000 &&
            summary.total_freight_outbound_milli_t_day ==
                380000000 &&
            summary.total_freight_losses_milli_t_day == 52000000 &&
            summary.total_stored_freight_milli_t == 20000000 &&
            summary.total_storage_capacity_milli_t ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_network_count == 6 &&
            summary.freight_terminal_count == 10 &&
            summary.mean_handling_stage_milli == 3000 &&
            summary.total_handling_need_milli_t_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.network_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic175> diagnostics =
      fi::diagnostics175(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind175::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind175::RailKindConflict,
                    "windowless_metro") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind175::FreightImbalance,
                    "imbalanced_branch") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind175::DanglingNode,
                    "dangling_branch") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind175::DisconnectedComponent,
                    "disconnected_branch") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind175::DuplicateNetworkId,
                    "north_mainline") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe175(demo), "registry=68") &&
            contains(fi::describe175(demo),
                     "runtime_train_simulation=NOT_DONE") &&
            contains(fi::describe175(demo),
                     "inventory_simulation=NOT_DONE") &&
            contains(fi::describe175(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe175(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State175 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first175(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count175(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary175 healed_summary = fi::summary175(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.network_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_freight_outbound_milli_t_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_network_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first175(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first175(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State175 clean = clean_state();
  check(fi::diagnostic_count175(clean) == 0,
        "clean state no diagnostics");
  const fi::NetworkEvaluation175 evaluation =
      fi::evaluate_rail175(clean, "coastal_branch");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.signal_box_count == 0 &&
            evaluation.station_count == 1 &&
            evaluation.freight_terminal_count == 1 &&
            evaluation.depot_count == 1 &&
            evaluation.total_net_freight_flow_milli_t_day == 1000000 &&
            evaluation.total_stored_freight_milli_t ==
                2000000 &&
            evaluation.total_storage_capacity_milli_t ==
                4000000 &&
            evaluation.storage_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_train_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_freight_flow_milli_t_day == 5000000 &&
            evaluation.total_link_line_capacity_milli_t_day ==
                10000000 &&
            evaluation.mean_signalling_coverage_milli_km == 10000 &&
            evaluation.mean_signal_count_milli == 2000 &&
            evaluation.freight_residual_milli_t_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_handling_stage_milli == 3000 &&
            evaluation.total_handling_need_milli_t_day ==
                5000 &&
            evaluation.mean_reefer_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Rail175& network = clean.networks[0];
  check(fi::node_degree175(network, "fuel_point_node") == 3 &&
            fi::node_degree175(network, "turntable_node") == 1 &&
            fi::node_degree175(network, "ghost_node") == 0 &&
            fi::component_count175(network) == 1 &&
            fi::link_kind_count175(network,
                                   fi::LinkKind175::FeederLine) ==
                1 &&
            fi::node_kind_count175(network,
                                  fi::NodeKind175::Depot) ==
                1,
        "degree and kind counts");
  check(fi::expected_transit_loss175(network.links[0]) == 20000,
        "expected transit_loss flow times transit_loss share");

  const fi::State175 demo = fi::make_demo_state175();
  const fi::NetworkEvaluation175 north =
      fi::evaluate_rail175(demo, "north_mainline");
  check(north.withheld &&
            contains(north.status, "DuplicateNetworkId") &&
            north.connectivity_permille == 820,
        "duplicate network evaluation withheld by name");
  const fi::NetworkEvaluation175 split = fi::evaluate_rail175(
      demo, "disconnected_branch");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::NetworkEvaluation175 dc =
      fi::evaluate_rail175(demo, "high_speed_network");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_fill_permille == 500,
        "high_speed evaluation clean known values");
  const fi::NetworkEvaluation175 unknown =
      fi::evaluate_rail175(demo, "no_such_network");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownNetwork"),
        "unknown network withheld by name");
  const std::vector<fi::NetworkRow175> rows =
      fi::network_rows175(demo);
  check(rows.size() == 11 &&
            rows[0].network_id == "north_mainline" &&
            rows[0].kind == "mainline" &&
            rows[10].status == "DuplicateNetworkId",
        "network rows read");
  const std::vector<fi::LinkRow175> link_rows =
      fi::link_rows175(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_main" &&
            link_rows[0].from_node == "station_node",
        "link rows read");
  const std::vector<fi::NodeRow175> node_rows =
      fi::node_rows175(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].network_id == "north_mainline" &&
            node_rows[4].node_id == "depot_node" &&
            node_rows[4].kind == "depot" &&
            node_rows[4].freight == "general" &&
            node_rows[4].handling_stage_milli == 3000 &&
            node_rows[4].schedule_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with freight definition");
  // An empty name does not withhold a figure.
  fi::State175 unnamed = clean_state();
  unnamed.networks[0].name = "";
  const fi::NetworkEvaluation175 unnamed_eval =
      fi::evaluate_rail175(unnamed, "coastal_branch");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count175(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State175 state,
                 fi::DiagnosticKind175 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count175(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic175& diagnostic :
       fi::diagnostics175(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first175(&state, &link).empty(), what);
  check(fi::diagnostic_count175(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name175(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind175;
  {
    fi::State175 state = clean_state();
    state.networks.push_back(state.networks[0]);
    expect_heal(state, Kind::DuplicateNetworkId,
                "duplicate network id named and healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].name = "  ";
    expect_heal(state, Kind::EmptyNetworkName,
                "empty network name named and healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].firefighting_capacity_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "network firefighting capacity out of range named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[0].schedule_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node schedule_share out of range named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].kind = fi::RailKind175::Metro;
    state.networks[0].service_window_share_milli_permille = 0;
    expect_heal(state, Kind::RailKindConflict,
                "metro service-window window named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].kind = fi::RailKind175::HighSpeed;
    state.networks[0].firefighting_capacity_milli_kw = 50000;
    expect_heal(state, Kind::RailKindConflict,
                "high_speed nonzero firefighting capacity named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes.push_back(state.networks[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links.push_back(state.networks[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State175 state = clean_state();
    fi::Link175 copy = state.networks[0].links[0];
    copy.id = "inbound_main_copy";
    state.networks[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].kind = fi::RailKind175::Mainline;
    state.networks[0].network_length_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "feeder_line/rating in mainline named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].train =
        fi::Train175::ExpressTrain;
    expect_heal(state, Kind::TopologyConflict,
                "express_train outside high_speed/metro/freight_yard named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].kind = fi::RailKind175::IndustrialSpur;
    state.networks[0].corridor_area_milli_m2 = 100000;
    state.networks[0].links[0].signalling_coverage_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "industrial_spur signalling coverage cap named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].kind = fi::RailKind175::MountainLine;
    state.networks[0].service_window_share_milli_permille = 300000;
    state.networks[0].corridor_area_milli_m2 = 50000;
    state.networks[0].firefighting_capacity_milli_kw = 100000;
    state.networks[0].temperature_milli_c = 5000;
    state.networks[0].links[0].signalling_coverage_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "mountain_line rating cap named/healed");
  }
  {
    fi::State175 state = clean_state();
    for (fi::Link175& link : state.networks[0].links)
      link.train = fi::Train175::ExpressTrain;
    state.networks[0].kind = fi::RailKind175::HighSpeed;
    state.networks[0].firefighting_capacity_milli_kw = 0;
    state.networks[0].network_length_milli_km = 100000;
    for (fi::Link175& link : state.networks[0].links) {
      link.signalling_coverage_milli_km = 100000;
      link.loss_share_milli_permille = 50000;
      link.transit_loss_milli_t_day = 50000;
    }
    state.networks[0].links[2].kind = fi::LinkKind175::TrunkLine;
    expect_heal(state, Kind::TopologyConflict,
                "high_speed transit_loss share cap named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].signal_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[1].to_node = "fuel_point_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].signalling_coverage_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under network length named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[1].to_node = "freight_terminal";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[4].kind = fi::LinkKind175::FuelLine;
    expect_heal(state, Kind::TopologyConflict,
                "fuel_line without siding/fuel_point "
                "named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links.push_back(fi::make_link175(
        "meter_tie", "meter_tie", fi::LinkKind175::Connector,
        fi::Train175::FreightTrain, "fuel_point_node", "turntable_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes.push_back(fi::make_node175(
        "signal_box_node", "SignalBox node",
        fi::NodeKind175::SignalBox, 0, 3000000, 10000, 1000000,
        0));
    state.networks[0].links.push_back(fi::make_link175(
        "signal_box_tie", "signal_box_tie", fi::LinkKind175::Connector,
        fi::Train175::FreightTrain, "fuel_point_node", "signal_box_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "signal_box degree below two named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[0].net_freight_flow_milli_t_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "station negative net freight flow named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[3].net_freight_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "freight_terminal positive net freight flow named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[1].net_freight_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net freight flow named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[3].stored_freight_milli_t = 1000000;
    state.networks[0].nodes[3].storage_capacity_milli_t =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored freight on freight node named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].stored_freight_milli_t = 0;
    state.networks[0].nodes[4].storage_capacity_milli_t = 0;
    expect_heal(state, Kind::TopologyConflict,
                "depot net freight flow without depot capacity "
                "named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[0].net_freight_flow_milli_t_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net freight flow over line capacity named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].stored_freight_milli_t = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over depot capacity named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].transit_loss_milli_t_day = 900000;
    expect_heal(state, Kind::TransitLossConflict,
                "transit_loss disagreement named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].freight_inbound_milli_t_day = 90000000;
    expect_heal(state, Kind::FreightImbalance,
                "freight imbalance named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links.push_back(fi::make_link175(
        "ghost_running_line", "ghost_running_line", fi::LinkKind175::RunningLine,
        fi::Train175::FreightTrain, "fuel_point_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes.push_back(fi::make_node175(
        "spare_node", "Spare node", fi::NodeKind175::Siding, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[3].from_node = "freight_terminal";
    state.networks[0].links[3].to_node = "depot_node";
    state.networks[0].links[4].from_node = "depot_node";
    state.networks[0].links[4].to_node = "turntable_node";
    state.networks[0].links.erase(state.networks[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "network rows over capacity named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.max_nodes_per_network = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.max_links_per_network = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.max_total_length_per_network = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].daily_traffic_demand_milli_t = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State175 state = clean_state();
    state.networks[0].links[0].freight_flow_milli_t_day = 3000000;
    state.networks[0].links[0].transit_loss_milli_t_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link freight flow over capacity named/healed");
  }
  // Depot filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].net_freight_flow_milli_t_day = 500000;
    check(fi::diagnostic_count175(state) == 0,
          "depot release authored clean");
    state.networks[0].nodes[4].net_freight_flow_milli_t_day = -500000;
    check(fi::diagnostic_count175(state) == 0,
          "depot fill authored clean");
  }
}


void test_freight_definitions() {
  using Kind = fi::DiagnosticKind175;
  // Low-grade: schedule share under twenty milli
  // permille per milli t/day of handling need.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].schedule_share_milli_permille =
        50000;
    expect_heal(state, Kind::DwellRisk,
                "dwell risk named/healed");
  }
  // OverstockRisk: schedule_share over 900000 on a
  // non-high_value freight in a non-mountain_line network.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].stored_freight_milli_t =
        3800000;
    expect_heal(state, Kind::OverstockRisk,
                "overstock named/healed");
  }
  // HighValue is exempt from overstock.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].freight = fi::Freight175::HighValue;
    state.networks[0].nodes[4].stored_freight_milli_t =
        3800000;
    check(fi::diagnostic_count175(state) == 0,
          "high_value overstock exempt authored clean");
  }
  // HighSpeed networks are exempt from overstock.
  {
    fi::State175 state;
    state.networks.push_back(
        fi::make_demo_state175().networks[4]);
    state.networks[0].nodes[4].stored_freight_milli_t =
        3800000;
    check(fi::diagnostic_count175(state) == 0,
          "high_speed overstock exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // freight window.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].temp_min_milli_c = 40000;
    state.networks[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Freight definition must match the node kind:
  // empty freight on an freight_terminal.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].freight = fi::Freight175::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty freight_terminal named/healed");
  }
  // Non-empty freight on a passive node.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[1].freight = fi::Freight175::Perishable;
    state.networks[0].nodes[1].handling_stage_milli = 2000;
    state.networks[0].nodes[1].handling_need_milli_t_day = 4000;
    state.networks[0].nodes[1].reefer_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "freight on passive node named/healed");
  }
  // Dwell stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].handling_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "handling stage out of range named/healed");
  }
  // Transactional freight edits: a set_node that
  // would author dwell is refused whole.
  {
    fi::State175 state = clean_state();
    const std::string before = fi::serialize175(state);
    fi::Node175 dry = *state.networks[0].find_node("depot_node");
    dry.schedule_share_milli_permille = 10000;
    check(contains(fi::set_node175(&state, "coastal_branch",
                                   dry),
                   "DwellRisk"),
          "dwell edit refused by name");
    check(fi::serialize175(state) == before,
          "refused dwell edit byte-identical");
    // A different freight authored atomically is
    // accepted (perishable, finishing, warmer window).
    fi::Node175 perishable =
        *state.networks[0].find_node("depot_node");
    perishable.freight = fi::Freight175::Perishable;
    perishable.handling_stage_milli = 4000;
    perishable.handling_need_milli_t_day = 6000;
    perishable.reefer_need_milli_hours_day = 9000;
    perishable.temp_min_milli_c = 10000;
    perishable.temp_max_milli_c = 35000;
    check(fi::set_node175(&state, "coastal_branch", perishable)
              .empty(),
          "atomic freight definition edit accepted");
    const fi::NetworkEvaluation175 evaluation =
        fi::evaluate_rail175(state, "coastal_branch");
    check(!evaluation.withheld &&
              evaluation.mean_handling_stage_milli == 4000 &&
              evaluation.total_handling_need_milli_t_day ==
                  6000 &&
              evaluation.mean_reefer_need_milli_hours_day ==
                  9000,
          "freight oversizes follow authored freight");
    // Network ambient outside the perishable window is
    // refused whole.
    const std::string before_params =
        fi::serialize175(state);
    const std::string error = fi::set_network_params175(
        &state, "coastal_branch", fi::RailKind175::Branch,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside freight window refused by name");
    check(fi::serialize175(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under dwell: the network
  // figure is not guessed.
  {
    fi::State175 state = clean_state();
    state.networks[0].nodes[4].schedule_share_milli_permille =
        10000;
    const fi::NetworkEvaluation175 evaluation =
        fi::evaluate_rail175(state, "coastal_branch");
    check(evaluation.withheld &&
              contains(evaluation.status, "DwellRisk"),
          "dwell evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State175 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize175(state) == before, what);
  };

  check(fi::add_rail175(&state, clean_network("extra_network"))
            .empty() &&
            state.networks.size() == 3,
        "add network");
  {
    const std::string before = fi::serialize175(state);
    const std::string error =
        fi::add_rail175(&state, clean_network("extra_network"));
    check(contains(error, "DuplicateNetworkId"),
          "add duplicate network refused by name");
    unchanged(before, "refused add network byte-identical");
  }
  check(fi::rename_network_id175(&state, "extra_network",
                              "renamed_network")
                .empty() &&
            state.find_network("renamed_network") != nullptr,
        "rename network id");
  check(fi::set_network_name175(&state, "renamed_network",
                             "Renamed Network")
            .empty(),
        "set network name");
  {
    const std::string before = fi::serialize175(state);
    check(contains(fi::set_network_name175(&state, "renamed_network",
                                        ""),
                   "EmptyNetworkName"),
          "empty network name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic network kind + parameters: branch to
  // metro in one edit, no intermediate conflict.
  check(fi::set_network_params175(
            &state, "renamed_network", fi::RailKind175::Metro,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set network params atomically");
  {
    const std::string before = fi::serialize175(state);
    // Mainline pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_network_params175(
        &state, "renamed_network", fi::RailKind175::Mainline,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_network_params175(
        &state, "renamed_network", fi::RailKind175::Metro,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "FreightImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_rail175(&state, "no_such_network"),
                 "NetworkUnknown"),
        "remove unknown network refused by name");
  check(fi::remove_rail175(&state, "renamed_network").empty() &&
            state.networks.size() == 2,
        "remove network");

  // Node edits.
  check(fi::add_node175(&state, "coastal_branch",
                       fi::make_node175(
                           "spare_siding", "Spare bulk bay",
                           fi::NodeKind175::Siding, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize175(state);
    fi::Node175 bad = *state.networks[0].find_node("station_node");
    bad.net_freight_flow_milli_t_day = -1000000;
    check(contains(fi::set_node175(&state, "coastal_branch",
                                  bad),
                   "TopologyConflict"),
          "station negative net freight flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node175 over = *state.networks[0].find_node("depot_node");
    over.stored_freight_milli_t = 9000000;
    check(contains(fi::set_node175(&state, "coastal_branch",
                                  over),
                   "CapacityExceeded"),
          "stored over depot capacity edit refused");
    unchanged(before, "refused depot edit byte-identical");
  }
  {
    fi::Node175 store = *state.networks[0].find_node("depot_node");
    store.net_freight_flow_milli_t_day = 500000;  // release
    check(fi::set_node175(&state, "coastal_branch", store)
              .empty(),
          "depot release edit accepted");
    store.net_freight_flow_milli_t_day = -500000;  // fill again
    check(fi::set_node175(&state, "coastal_branch", store)
              .empty(),
          "depot fill edit accepted");
  }
  check(fi::rename_node_id175(&state, "coastal_branch",
                             "turntable_node", "meter_main")
                .empty() &&
            state.networks[0].find_node("meter_main") != nullptr &&
            state.networks[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node175(&state, "coastal_branch",
                                   "fuel_point_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id175(&state,
                                      "coastal_branch",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize175(state);
    fi::Link175 bad = *state.networks[0].find_link("inbound_main");
    bad.signalling_coverage_milli_km = 400;
    check(contains(fi::set_link175(&state, "coastal_branch",
                                   bad),
                   "TopologyConflict"),
          "rating under network length edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link175 lossy = *state.networks[0].find_link("inbound_main");
    lossy.transit_loss_milli_t_day = 900000;
    check(contains(fi::set_link175(&state, "coastal_branch",
                                   lossy),
                   "TransitLossConflict"),
          "transit_loss disagreement edit refused");
    unchanged(before, "refused transit_loss edit byte-identical");
  }
  check(fi::add_link175(&state, "coastal_branch",
                        fi::make_link175(
                            "hub_passenger_line", "hub_passenger_line",
                            fi::LinkKind175::Connector,
                            fi::Train175::PassengerTrain, "fuel_point_node",
                            "platform_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id175(&state, "coastal_branch",
                              "hub_passenger_line", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link175(&state, "coastal_branch",
                         "inbound_main", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link175(&state, "coastal_branch",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link175(&state,
                                    "coastal_branch",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity175(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize175(state);
    check(contains(fi::set_capacity175(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits175(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits175(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State175 demo;
  check(fi::load_demo175(&demo).empty() &&
            fi::diagnostic_count175(demo) == 6,
        "load demo");
  check(fi::set_network_name175(&demo, "coastal_branch",
                             "City Branch Network")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear175(&demo).empty() && demo.networks.empty(),
        "clear");
  check(contains(fi::add_rail175(nullptr, clean_network("x_network")),
                 "NullTarget"),
        "add network null refused by name");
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
  const fi::State175 demo = fi::make_demo_state175();
  const std::string text = fi::serialize175(demo);
  fi::State175 round;
  check(fi::deserialize175(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize175(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count175(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State175 clean = clean_state();
  fi::State175 clean_round;
  check(fi::deserialize175(fi::serialize175(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State175 target = clean_state();
    const std::string before = fi::serialize175(target);
    const std::string error = fi::deserialize175(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize175(target) == before, what);
  };
  malformed(replaced(text, "weftforge-rail175 1",
                     "weftforge-rail175 2"),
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
  malformed(replaced(text, "rail_kind=mainline",
                     "rail_kind=skyway"),
            "Malformed:rail_kind",
            "bad network kind refused");
  malformed(replaced(text, "kind=station", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "train=banking_locomotive", "train=ice"),
            "Malformed:link_train",
            "bad train refused");
  malformed(replaced(text, "name=north_mainline",
                     "name=north%2fmainline"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_mainline",
                     "name=north mainline"),
            "Malformed:network_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_mainline",
                     "id=north..mainline"),
            "NetworkIdInvalid", "invalid network id refused");
  malformed(replaced(text, "from_node=station_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_freight_milli_t=2000000",
                     "stored_freight_milli_t=02000000"),
            "Malformed:node_stored_freight",
            "noncanonical stored freight refused");
  malformed(replaced(text, "freight=general", "freight=skyweed"),
            "Malformed:node_freight", "bad freight refused");
  malformed(replaced(text, "handling_stage_milli=3000",
                     "handling_stage_milli=03000"),
            "Malformed:node_handling_stage",
            "noncanonical handling stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize175(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the rail175 section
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
        "frame ecology65 add freight");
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

struct Frame175 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame175(Frame175& frame, UiContext& ui,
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

  Frame175 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State175& network = frame.state.rail175;
  check(fi::load_demo175(&network).empty(),
        "frame load authored demo");
  network.last_status =
      "loaded authored demo (11 network rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or stored)";
  network.last_error =
      "Rail175ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=inbound_main:length_milli_km:"
      "link=inbound_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame175(frame, ui, width, height);
  const fi::Probe175& probe =
      frame.result.rail175_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.network_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_traffic_demand_milli_t ==
                380000000 &&
            probe.mean_daily_traffic_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.freight_terminal_count == 10 &&
            probe.mean_handling_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.network_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "rail175 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_train_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "inventory_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame175(frame, ui, width, height);
  render_frame175(frame, ui, width, height);
  render_frame175(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("rail175_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first175(&network, nullptr).empty(),
          "frame heal step");
  network.last_error.clear();
  network.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, service-window share clamped into the "
      "metro window, freight outbound rebalanced "
      "to freight inbound minus freight losses, dangling "
      "running_line repointed at the station node, "
      "placeholder connector link authored between "
      "components, duplicate network dropped; runtime "
      "train simulation NOT_DONE, inventory "
      "simulation NOT_DONE)";
  render_frame175(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.network_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_traffic_demand_milli_t ==
                380000000 &&
            probe.mean_daily_traffic_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.network_rows[1].network_id == "coastal_branch" &&
            probe.network_rows[1].kind == "branch" &&
            probe.network_rows[1].status == "ok" &&
            probe.link_rows[0].network_id ==
                "north_mainline" &&
            probe.link_rows[0].link_id ==
                "inbound_main" &&
            probe.link_rows[0].kind == "trunk_line" &&
            probe.node_rows[4].freight == "general",
        "healed rail175 stands in frame, rows read");
  (void)capture("rail175_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult175 null_section =
      fi::render_section175(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "rail175 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance175-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_freight_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor175 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
