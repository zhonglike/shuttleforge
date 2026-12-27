// One-hundred-seventy-seventh cut B group: editor
// basestation / communications upgrade data layer
// (editor_basestation177.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section; no new panel exists in the
// registry and the basestation network
// definitions sit beside what they carry).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - basestation definitions (id, name, kind
//     macro/micro/pico/iot_gateway/
//     emergency/mesh_relay/femto/satellite_ground,
//     coverage-span / site-area /
//     backup-power / daily-traffic-demand /
//     daily-link-capacity / traffic-inbound /
//     traffic-outbound / traffic-losses /
//     uptime-share / temperature parameters
//     with stated legal domains, basestation-kind
//     agreement, exact inbound-outbound-losses traffic
//     conservation), node tables (baseband_unit/
//     cooling_unit/antenna_array/rf_unit/power_unit/
//     backhaul_gateway/subscriber_cluster/edge_cache kinds,
//     milli coordinates, spectrum_share, signed
//     net traffic flow sign rules, edge_cache stored-traffic
//     / storage-capacity constraints, authored traffic
//     definitions with service stage / throughput need
//     / cooling need / temperature window) and
//     radio link tables (backhaul_link/
//     feeder_link/connector/access_link/power_link/
//     radio_link kinds, low_band/mid_band/
//     high_band/mmwave_band/mesh_band/iot_band
//     carriers, from/to nodes, length / hop-count
//     / channel-width / coverage-radius /
//     packet_loss-share / flow / flow-capacity /
//     packet_loss, packet_loss agreement) as component /
//     connectivity / traffic pure functions withheld
//     by name;
//   - named diagnostics (duplicate basestation id,
//     empty name, parameter out of range,
//     basestation-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     packet-loss conflict, traffic imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, congestion risk,
//     buffer_saturation, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (congestion, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the basestation177 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime radio / network simulation
// NOT_DONE, traffic simulation NOT_DONE,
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
//   tests/test_editor177.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance177-20261227).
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
#include "weftforge/editor/editor_basestation177.h"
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

namespace fi = wf::editor::basestation177;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic177* diag_of(
    const std::vector<fi::Diagnostic177>& diagnostics,
    fi::DiagnosticKind177 kind, const char* subject) {
  for (const fi::Diagnostic177& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean micro basestation: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Basestation177 clean_basestation(const char* id) {
  fi::Basestation177 basestation = fi::make_basestation177(
      id, id, fi::BasestationKind177::Micro, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  basestation.nodes.push_back(fi::make_node177(
      "backhaul_gateway_node", "BackhaulGateway", fi::NodeKind177::BackhaulGateway,
      -12000000, 0, 10000, 5000000, 4000000));
  basestation.nodes.push_back(fi::make_node177(
      "power_unit_node", "Power unit", fi::NodeKind177::PowerUnit,
      -4000000, 0, 10000, 6000000, 0));
  basestation.nodes.push_back(fi::make_node177(
      "antenna_array_node", "AntennaArray",
      fi::NodeKind177::AntennaArray, 0, 0, 10000, 4000000, 0));
  basestation.nodes.push_back(fi::make_node177(
      "subscriber_cluster", "Traffic antenna_array", fi::NodeKind177::SubscriberCluster, 6000000,
      0, 10000, 3000000, -2500000));
  basestation.nodes.push_back(fi::make_node177(
      "edge_cache_node", "EdgeCache", fi::NodeKind177::EdgeCache,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  basestation.nodes.push_back(fi::make_node177(
      "cooling_unit_node", "CoolingUnit", fi::NodeKind177::CoolingUnit,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&basestation](const char* link_id,
                            fi::LinkKind177 kind,
                            fi::Carrier177 carrier,
                            const char* from, const char* to,
                            std::int64_t length) {
    basestation.links.push_back(fi::make_link177(
        link_id, link_id, kind, carrier, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_backhaul", fi::LinkKind177::BackhaulLink,
       fi::Carrier177::LowBand, "backhaul_gateway_node", "power_unit_node", 12000);
  link("access_link", fi::LinkKind177::AccessLink,
       fi::Carrier177::MidBand, "power_unit_node", "antenna_array_node", 2000);
  link("subscriber_cluster_feed", fi::LinkKind177::FeederLink,
       fi::Carrier177::LowBand, "antenna_array_node", "subscriber_cluster", 5000);
  link("edge_cache_tie", fi::LinkKind177::Connector,
       fi::Carrier177::HighBand, "power_unit_node", "edge_cache_node", 3000);
  link("cooling_unit_radio_link", fi::LinkKind177::RadioLink,
       fi::Carrier177::LowBand, "subscriber_cluster", "cooling_unit_node", 1000);
  return basestation;
}

// A clean two-basestation state.
fi::State177 clean_state() {
  fi::State177 state;
  state.basestations.push_back(clean_basestation("coastal_micro"));
  state.basestations.push_back(clean_basestation("ring_micro"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeRadioSimulationDone &&
            !fi::kTrafficSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredBasestationOnly &&
            fi::kAppPanelCount177 == 68 &&
            fi::kI18nEntryCount177 == 114 &&
            fi::kCjkMergeCount177 == 359 &&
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
  check(contains(fi::claim_runtime_radio_simulation177(),
                 "RuntimeRadioSimulationRefused") &&
            contains(fi::claim_runtime_radio_simulation177(),
                     "NOT_DONE") &&
            contains(fi::claim_traffic_simulation177(),
                     "InventorySimulationRefused") &&
            contains(fi::claim_traffic_simulation177(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence177(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window177(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window177(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State177 demo = fi::make_demo_state177();
  check(fi::validate_state177(demo).empty(),
        "demo structurally valid");
  const fi::Summary177 summary = fi::summary177(demo);
  check(summary.basestation_count == 11 &&
            summary.distinct_basestation_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_traffic_demand_milli_gb == 380000000 &&
            summary.mean_daily_traffic_demand_milli_gb == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_traffic_inbound_milli_gb_day ==
                442000000 &&
            summary.total_traffic_outbound_milli_gb_day ==
                380000000 &&
            summary.total_traffic_losses_milli_gb_day == 52000000 &&
            summary.total_stored_content_milli_gb == 20000000 &&
            summary.total_cache_capacity_milli_gb ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_basestation_count == 6 &&
            summary.subscriber_cluster_count == 10 &&
            summary.mean_service_stage_milli == 3000 &&
            summary.total_throughput_need_milli_gb_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.basestation_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic177> diagnostics =
      fi::diagnostics177(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind177::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind177::BasestationKindConflict,
                    "windowless_pico") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind177::TrafficImbalance,
                    "imbalanced_micro") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind177::DanglingNode,
                    "dangling_micro") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind177::DisconnectedComponent,
                    "disconnected_micro") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind177::DuplicateBasestationId,
                    "north_macro") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe177(demo), "registry=68") &&
            contains(fi::describe177(demo),
                     "runtime_radio_simulation=NOT_DONE") &&
            contains(fi::describe177(demo),
                     "traffic_simulation=NOT_DONE") &&
            contains(fi::describe177(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe177(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State177 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first177(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count177(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary177 healed_summary = fi::summary177(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.basestation_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_traffic_outbound_milli_gb_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_basestation_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first177(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first177(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State177 clean = clean_state();
  check(fi::diagnostic_count177(clean) == 0,
        "clean state no diagnostics");
  const fi::BasestationEvaluation177 evaluation =
      fi::evaluate_basestation177(clean, "coastal_micro");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.baseband_unit_count == 0 &&
            evaluation.backhaul_gateway_count == 1 &&
            evaluation.subscriber_cluster_count == 1 &&
            evaluation.edge_cache_count == 1 &&
            evaluation.total_net_traffic_flow_milli_gb_day == 1000000 &&
            evaluation.total_stored_content_milli_gb ==
                2000000 &&
            evaluation.total_cache_capacity_milli_gb ==
                4000000 &&
            evaluation.storage_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_carrier_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_traffic_flow_milli_gb_day == 5000000 &&
            evaluation.total_link_throughput_capacity_milli_gb_day ==
                10000000 &&
            evaluation.mean_coverage_radius_milli_km == 10000 &&
            evaluation.mean_hop_count_milli == 2000 &&
            evaluation.traffic_residual_milli_gb_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_service_stage_milli == 3000 &&
            evaluation.total_throughput_need_milli_gb_day ==
                5000 &&
            evaluation.mean_cooling_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Basestation177& basestation = clean.basestations[0];
  check(fi::node_degree177(basestation, "power_unit_node") == 3 &&
            fi::node_degree177(basestation, "cooling_unit_node") == 1 &&
            fi::node_degree177(basestation, "ghost_node") == 0 &&
            fi::component_count177(basestation) == 1 &&
            fi::link_kind_count177(basestation,
                                   fi::LinkKind177::FeederLink) ==
                1 &&
            fi::node_kind_count177(basestation,
                                  fi::NodeKind177::EdgeCache) ==
                1,
        "degree and kind counts");
  check(fi::expected_packet_loss177(basestation.links[0]) == 20000,
        "expected packet_loss flow times packet_packet loss share");

  const fi::State177 demo = fi::make_demo_state177();
  const fi::BasestationEvaluation177 north =
      fi::evaluate_basestation177(demo, "north_macro");
  check(north.withheld &&
            contains(north.status, "DuplicateBasestationId") &&
            north.connectivity_permille == 820,
        "duplicate basestation evaluation withheld by name");
  const fi::BasestationEvaluation177 split = fi::evaluate_basestation177(
      demo, "disconnected_micro");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::BasestationEvaluation177 dc =
      fi::evaluate_basestation177(demo, "mesh_relay_field");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_fill_permille == 500,
        "mesh_relay evaluation clean known values");
  const fi::BasestationEvaluation177 unknown =
      fi::evaluate_basestation177(demo, "no_such_basestation");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownBasestation"),
        "unknown basestation withheld by name");
  const std::vector<fi::BasestationRow177> rows =
      fi::basestation_rows177(demo);
  check(rows.size() == 11 &&
            rows[0].basestation_id == "north_macro" &&
            rows[0].kind == "macro" &&
            rows[10].status == "DuplicateBasestationId",
        "basestation rows read");
  const std::vector<fi::LinkRow177> link_rows =
      fi::link_rows177(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_backhaul" &&
            link_rows[0].from_node == "backhaul_gateway_node",
        "link rows read");
  const std::vector<fi::NodeRow177> node_rows =
      fi::node_rows177(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].basestation_id == "north_macro" &&
            node_rows[4].node_id == "edge_cache_node" &&
            node_rows[4].kind == "edge_cache" &&
            node_rows[4].traffic == "best_effort" &&
            node_rows[4].service_stage_milli == 3000 &&
            node_rows[4].spectrum_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with traffic-class definition");
  // An empty name does not withhold a figure.
  fi::State177 unnamed = clean_state();
  unnamed.basestations[0].name = "";
  const fi::BasestationEvaluation177 unnamed_eval =
      fi::evaluate_basestation177(unnamed, "coastal_micro");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count177(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State177 state,
                 fi::DiagnosticKind177 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count177(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic177& diagnostic :
       fi::diagnostics177(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first177(&state, &link).empty(), what);
  check(fi::diagnostic_count177(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name177(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind177;
  {
    fi::State177 state = clean_state();
    state.basestations.push_back(state.basestations[0]);
    expect_heal(state, Kind::DuplicateBasestationId,
                "duplicate basestation id named and healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].name = "  ";
    expect_heal(state, Kind::EmptyBasestationName,
                "empty basestation name named and healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].backup_power_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "basestation backup power out of range named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[0].spectrum_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node spectrum_share out of range named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].kind = fi::BasestationKind177::Pico;
    state.basestations[0].uptime_share_milli_permille = 0;
    expect_heal(state, Kind::BasestationKindConflict,
                "pico uptime window named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].kind = fi::BasestationKind177::MeshRelay;
    state.basestations[0].backup_power_milli_kw = 50000;
    expect_heal(state, Kind::BasestationKindConflict,
                "mesh_relay nonzero backup power named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes.push_back(state.basestations[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links.push_back(state.basestations[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State177 state = clean_state();
    fi::Link177 copy = state.basestations[0].links[0];
    copy.id = "inbound_backhaul_copy";
    state.basestations[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].kind = fi::BasestationKind177::Macro;
    state.basestations[0].coverage_span_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "feeder_link/rating in macro named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].carrier =
        fi::Carrier177::MeshBand;
    expect_heal(state, Kind::TopologyConflict,
                "mesh_band outside mesh_relay/pico/iot_gateway named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].kind = fi::BasestationKind177::Emergency;
    state.basestations[0].site_area_milli_m2 = 100000;
    state.basestations[0].links[0].coverage_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "emergency coverage radius cap named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].kind = fi::BasestationKind177::SatelliteGround;
    state.basestations[0].uptime_share_milli_permille = 300000;
    state.basestations[0].site_area_milli_m2 = 50000;
    state.basestations[0].backup_power_milli_kw = 100000;
    state.basestations[0].temperature_milli_c = 5000;
    state.basestations[0].links[0].coverage_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "satellite_ground rating cap named/healed");
  }
  {
    fi::State177 state = clean_state();
    for (fi::Link177& link : state.basestations[0].links)
      link.carrier = fi::Carrier177::MeshBand;
    state.basestations[0].kind = fi::BasestationKind177::MeshRelay;
    state.basestations[0].backup_power_milli_kw = 0;
    state.basestations[0].coverage_span_milli_km = 100000;
    for (fi::Link177& link : state.basestations[0].links) {
      link.coverage_radius_milli_km = 100000;
      link.packet_loss_share_milli_permille = 50000;
      link.packet_loss_milli_gb_day = 50000;
    }
    state.basestations[0].links[2].kind = fi::LinkKind177::BackhaulLink;
    expect_heal(state, Kind::TopologyConflict,
                "mesh_relay packet_packet loss share cap named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].hop_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[1].to_node = "power_unit_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].coverage_radius_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under coverage span named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[1].to_node = "subscriber_cluster";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[4].kind = fi::LinkKind177::PowerLink;
    expect_heal(state, Kind::TopologyConflict,
                "power_link without rf_unit/power_unit "
                "named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links.push_back(fi::make_link177(
        "meter_tie", "meter_tie", fi::LinkKind177::Connector,
        fi::Carrier177::LowBand, "power_unit_node", "cooling_unit_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes.push_back(fi::make_node177(
        "baseband_unit_node", "BasebandUnit node",
        fi::NodeKind177::BasebandUnit, 0, 3000000, 10000, 1000000,
        0));
    state.basestations[0].links.push_back(fi::make_link177(
        "baseband_unit_tie", "baseband_unit_tie", fi::LinkKind177::Connector,
        fi::Carrier177::LowBand, "power_unit_node", "baseband_unit_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "baseband_unit degree below two named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[0].net_traffic_flow_milli_gb_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "backhaul_gateway negative net traffic flow named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[3].net_traffic_flow_milli_gb_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "subscriber_cluster positive net traffic flow named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[1].net_traffic_flow_milli_gb_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net traffic flow named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[3].stored_content_milli_gb = 1000000;
    state.basestations[0].nodes[3].cache_capacity_milli_gb =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored content on cache node named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].stored_content_milli_gb = 0;
    state.basestations[0].nodes[4].cache_capacity_milli_gb = 0;
    expect_heal(state, Kind::TopologyConflict,
                "edge_cache net traffic flow without edge_cache capacity "
                "named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[0].net_traffic_flow_milli_gb_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net traffic flow over throughput capacity named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].stored_content_milli_gb = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over edge_cache capacity named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].packet_loss_milli_gb_day = 900000;
    expect_heal(state, Kind::PacketLossConflict,
                "packet_loss disagreement named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].traffic_inbound_milli_gb_day = 90000000;
    expect_heal(state, Kind::TrafficImbalance,
                "traffic imbalance named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links.push_back(fi::make_link177(
        "ghost_radio_link", "ghost_radio_link", fi::LinkKind177::RadioLink,
        fi::Carrier177::LowBand, "power_unit_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes.push_back(fi::make_node177(
        "spare_node", "Spare node", fi::NodeKind177::RfUnit, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[3].from_node = "subscriber_cluster";
    state.basestations[0].links[3].to_node = "edge_cache_node";
    state.basestations[0].links[4].from_node = "edge_cache_node";
    state.basestations[0].links[4].to_node = "cooling_unit_node";
    state.basestations[0].links.erase(state.basestations[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "basestation rows over capacity named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.max_nodes_per_basestation = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.max_links_per_basestation = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.max_total_length_per_basestation = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].daily_traffic_demand_milli_gb = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State177 state = clean_state();
    state.basestations[0].links[0].traffic_flow_milli_gb_day = 3000000;
    state.basestations[0].links[0].packet_loss_milli_gb_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link traffic flow over capacity named/healed");
  }
  // EdgeCache filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].net_traffic_flow_milli_gb_day = 500000;
    check(fi::diagnostic_count177(state) == 0,
          "edge_cache release authored clean");
    state.basestations[0].nodes[4].net_traffic_flow_milli_gb_day = -500000;
    check(fi::diagnostic_count177(state) == 0,
          "edge_cache fill authored clean");
  }
}


void test_traffic_definitions() {
  using Kind = fi::DiagnosticKind177;
  // Low-grade: spectrum share under twenty milli
  // permille per milli GB/day of throughput need.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].spectrum_share_milli_permille =
        50000;
    expect_heal(state, Kind::CongestionRisk,
                "congestion risk named/healed");
  }
  // BufferSaturationRisk: spectrum_share over 900000 on a
  // non-priority traffic in a non-satellite_ground basestation.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].stored_content_milli_gb =
        3800000;
    expect_heal(state, Kind::BufferSaturationRisk,
                "buffer_saturation named/healed");
  }
  // Priority is exempt from buffer_saturation.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].traffic = fi::Traffic177::Priority;
    state.basestations[0].nodes[4].stored_content_milli_gb =
        3800000;
    check(fi::diagnostic_count177(state) == 0,
          "priority buffer_saturation exempt authored clean");
  }
  // MeshRelay basestations are exempt from buffer_saturation.
  {
    fi::State177 state;
    state.basestations.push_back(
        fi::make_demo_state177().basestations[4]);
    state.basestations[0].nodes[4].stored_content_milli_gb =
        3800000;
    check(fi::diagnostic_count177(state) == 0,
          "mesh_relay buffer_saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // traffic window.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].temp_min_milli_c = 40000;
    state.basestations[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Traffic definition must match the node kind:
  // empty traffic on an subscriber_cluster.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].traffic = fi::Traffic177::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty subscriber_cluster named/healed");
  }
  // Non-empty traffic on a passive node.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[1].traffic = fi::Traffic177::Realtime;
    state.basestations[0].nodes[1].service_stage_milli = 2000;
    state.basestations[0].nodes[1].throughput_need_milli_gb_day = 4000;
    state.basestations[0].nodes[1].cooling_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "traffic on passive node named/healed");
  }
  // Congestion stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].service_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "service stage out of range named/healed");
  }
  // Transactional traffic edits: a set_node that
  // would author congestion is refused whole.
  {
    fi::State177 state = clean_state();
    const std::string before = fi::serialize177(state);
    fi::Node177 dry = *state.basestations[0].find_node("edge_cache_node");
    dry.spectrum_share_milli_permille = 10000;
    check(contains(fi::set_node177(&state, "coastal_micro",
                                   dry),
                   "CongestionRisk"),
          "congestion edit refused by name");
    check(fi::serialize177(state) == before,
          "refused congestion edit byte-identical");
    // A different traffic authored atomically is
    // accepted (realtime, finishing, warmer window).
    fi::Node177 realtime =
        *state.basestations[0].find_node("edge_cache_node");
    realtime.traffic = fi::Traffic177::Realtime;
    realtime.service_stage_milli = 4000;
    realtime.throughput_need_milli_gb_day = 6000;
    realtime.cooling_need_milli_hours_day = 9000;
    realtime.temp_min_milli_c = 10000;
    realtime.temp_max_milli_c = 35000;
    check(fi::set_node177(&state, "coastal_micro", realtime)
              .empty(),
          "atomic traffic-class definition edit accepted");
    const fi::BasestationEvaluation177 evaluation =
        fi::evaluate_basestation177(state, "coastal_micro");
    check(!evaluation.withheld &&
              evaluation.mean_service_stage_milli == 4000 &&
              evaluation.total_throughput_need_milli_gb_day ==
                  6000 &&
              evaluation.mean_cooling_need_milli_hours_day ==
                  9000,
          "signaling traffic follows authored traffic");
    // Basestation ambient outside the realtime window is
    // refused whole.
    const std::string before_params =
        fi::serialize177(state);
    const std::string error = fi::set_basestation_params177(
        &state, "coastal_micro", fi::BasestationKind177::Micro,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside traffic window refused by name");
    check(fi::serialize177(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under congestion: the basestation
  // figure is not guessed.
  {
    fi::State177 state = clean_state();
    state.basestations[0].nodes[4].spectrum_share_milli_permille =
        10000;
    const fi::BasestationEvaluation177 evaluation =
        fi::evaluate_basestation177(state, "coastal_micro");
    check(evaluation.withheld &&
              contains(evaluation.status, "CongestionRisk"),
          "congestion evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State177 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize177(state) == before, what);
  };

  check(fi::add_basestation177(&state, clean_basestation("extra_basestation"))
            .empty() &&
            state.basestations.size() == 3,
        "add basestation");
  {
    const std::string before = fi::serialize177(state);
    const std::string error =
        fi::add_basestation177(&state, clean_basestation("extra_basestation"));
    check(contains(error, "DuplicateBasestationId"),
          "add duplicate basestation refused by name");
    unchanged(before, "refused add basestation byte-identical");
  }
  check(fi::rename_basestation_id177(&state, "extra_basestation",
                              "renamed_basestation")
                .empty() &&
            state.find_basestation("renamed_basestation") != nullptr,
        "rename basestation id");
  check(fi::set_basestation_name177(&state, "renamed_basestation",
                             "Renamed Basestation")
            .empty(),
        "set basestation name");
  {
    const std::string before = fi::serialize177(state);
    check(contains(fi::set_basestation_name177(&state, "renamed_basestation",
                                        ""),
                   "EmptyBasestationName"),
          "empty basestation name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic basestation kind + parameters: micro to
  // pico in one edit, no intermediate conflict.
  check(fi::set_basestation_params177(
            &state, "renamed_basestation", fi::BasestationKind177::Pico,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set basestation params atomically");
  {
    const std::string before = fi::serialize177(state);
    // Macro pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_basestation_params177(
        &state, "renamed_basestation", fi::BasestationKind177::Macro,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_basestation_params177(
        &state, "renamed_basestation", fi::BasestationKind177::Pico,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "TrafficImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_basestation177(&state, "no_such_basestation"),
                 "BasestationUnknown"),
        "remove unknown basestation refused by name");
  check(fi::remove_basestation177(&state, "renamed_basestation").empty() &&
            state.basestations.size() == 2,
        "remove basestation");

  // Node edits.
  check(fi::add_node177(&state, "coastal_micro",
                       fi::make_node177(
                           "spare_rf_unit", "Spare bulk bay",
                           fi::NodeKind177::RfUnit, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize177(state);
    fi::Node177 bad = *state.basestations[0].find_node("backhaul_gateway_node");
    bad.net_traffic_flow_milli_gb_day = -1000000;
    check(contains(fi::set_node177(&state, "coastal_micro",
                                  bad),
                   "TopologyConflict"),
          "backhaul_gateway negative net traffic flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node177 over = *state.basestations[0].find_node("edge_cache_node");
    over.stored_content_milli_gb = 9000000;
    check(contains(fi::set_node177(&state, "coastal_micro",
                                  over),
                   "CapacityExceeded"),
          "stored over edge_cache capacity edit refused");
    unchanged(before, "refused edge_cache edit byte-identical");
  }
  {
    fi::Node177 store = *state.basestations[0].find_node("edge_cache_node");
    store.net_traffic_flow_milli_gb_day = 500000;  // release
    check(fi::set_node177(&state, "coastal_micro", store)
              .empty(),
          "edge_cache release edit accepted");
    store.net_traffic_flow_milli_gb_day = -500000;  // fill again
    check(fi::set_node177(&state, "coastal_micro", store)
              .empty(),
          "edge_cache fill edit accepted");
  }
  check(fi::rename_node_id177(&state, "coastal_micro",
                             "cooling_unit_node", "meter_main")
                .empty() &&
            state.basestations[0].find_node("meter_main") != nullptr &&
            state.basestations[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node177(&state, "coastal_micro",
                                   "power_unit_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id177(&state,
                                      "coastal_micro",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize177(state);
    fi::Link177 bad = *state.basestations[0].find_link("inbound_backhaul");
    bad.coverage_radius_milli_km = 400;
    check(contains(fi::set_link177(&state, "coastal_micro",
                                   bad),
                   "TopologyConflict"),
          "rating under coverage span edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link177 lossy = *state.basestations[0].find_link("inbound_backhaul");
    lossy.packet_loss_milli_gb_day = 900000;
    check(contains(fi::set_link177(&state, "coastal_micro",
                                   lossy),
                   "PacketLossConflict"),
          "packet_loss disagreement edit refused");
    unchanged(before, "refused packet_loss edit byte-identical");
  }
  check(fi::add_link177(&state, "coastal_micro",
                        fi::make_link177(
                            "hub_access_link", "hub_access_link",
                            fi::LinkKind177::Connector,
                            fi::Carrier177::MmwaveBand, "power_unit_node",
                            "antenna_array_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id177(&state, "coastal_micro",
                              "hub_access_link", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link177(&state, "coastal_micro",
                         "inbound_backhaul", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link177(&state, "coastal_micro",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link177(&state,
                                    "coastal_micro",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity177(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize177(state);
    check(contains(fi::set_capacity177(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits177(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits177(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State177 demo;
  check(fi::load_demo177(&demo).empty() &&
            fi::diagnostic_count177(demo) == 6,
        "load demo");
  check(fi::set_basestation_name177(&demo, "coastal_micro",
                             "City Micro Basestation")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear177(&demo).empty() && demo.basestations.empty(),
        "clear");
  check(contains(fi::add_basestation177(nullptr, clean_basestation("x_basestation")),
                 "NullTarget"),
        "add basestation null refused by name");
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
  const fi::State177 demo = fi::make_demo_state177();
  const std::string text = fi::serialize177(demo);
  fi::State177 round;
  check(fi::deserialize177(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize177(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count177(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State177 clean = clean_state();
  fi::State177 clean_round;
  check(fi::deserialize177(fi::serialize177(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State177 target = clean_state();
    const std::string before = fi::serialize177(target);
    const std::string error = fi::deserialize177(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize177(target) == before, what);
  };
  malformed(replaced(text, "weftforge-basestation177 1",
                     "weftforge-basestation177 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "basestations count=11",
                     "basestations count=999"),
            "count_range", "basestation count range refused");
  malformed(replaced(text, "basestation_kind=macro",
                     "basestation_kind=skyway"),
            "Malformed:basestation_kind",
            "bad basestation kind refused");
  malformed(replaced(text, "kind=backhaul_gateway", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "carrier=high_band", "carrier=ice"),
            "Malformed:link_carrier",
            "bad carrier refused");
  malformed(replaced(text, "name=north_macro",
                     "name=north%2final"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_macro",
                     "name=north macro"),
            "Malformed:basestation_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_macro",
                     "id=north..macro"),
            "BasestationIdInvalid", "invalid basestation id refused");
  malformed(replaced(text, "from_node=backhaul_gateway_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_content_milli_gb=2000000",
                     "stored_content_milli_gb=02000000"),
            "Malformed:node_stored_content",
            "noncanonical stored content refused");
  malformed(replaced(text, "traffic=best_effort", "traffic=skyweed"),
            "Malformed:node_traffic", "bad traffic refused");
  malformed(replaced(text, "service_stage_milli=3000",
                     "service_stage_milli=03000"),
            "Malformed:node_service_stage",
            "noncanonical service stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize177(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the basestation177 section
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
        "frame ecology65 add traffic");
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

struct Frame177 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame177(Frame177& frame, UiContext& ui,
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

  Frame177 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State177& basestation = frame.state.basestation177;
  check(fi::load_demo177(&basestation).empty(),
        "frame load authored demo");
  basestation.last_status =
      "loaded authored demo (11 basestation rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or stored)";
  basestation.last_error =
      "Basestation177ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=inbound_backhaul:length_milli_km:"
      "link=inbound_backhaul:length_milli_km=0:"
      "range=1..10000000";
  render_frame177(frame, ui, width, height);
  const fi::Probe177& probe =
      frame.result.basestation177_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.basestation_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_traffic_demand_milli_gb ==
                380000000 &&
            probe.mean_daily_traffic_demand_milli_gb ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.subscriber_cluster_count == 10 &&
            probe.mean_service_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.basestation_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "basestation177 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_radio_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "traffic_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame177(frame, ui, width, height);
  render_frame177(frame, ui, width, height);
  render_frame177(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("basestation177_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first177(&basestation, nullptr).empty(),
          "frame heal step");
  basestation.last_error.clear();
  basestation.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, uptime share clamped into the "
      "pico window, traffic outbound rebalanced "
      "to traffic inbound minus traffic losses, dangling "
      "radio_link repointed at the backhaul_gateway node, "
      "placeholder connector link authored between "
      "components, duplicate basestation dropped; runtime "
      "radio simulation NOT_DONE, traffic "
      "simulation NOT_DONE)";
  render_frame177(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.basestation_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_traffic_demand_milli_gb ==
                380000000 &&
            probe.mean_daily_traffic_demand_milli_gb ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.basestation_rows[1].basestation_id == "coastal_micro" &&
            probe.basestation_rows[1].kind == "micro" &&
            probe.basestation_rows[1].status == "ok" &&
            probe.link_rows[0].basestation_id ==
                "north_macro" &&
            probe.link_rows[0].link_id ==
                "inbound_backhaul" &&
            probe.link_rows[0].kind == "backhaul_link" &&
            probe.node_rows[4].traffic == "best_effort",
        "healed basestation177 stands in frame, rows read");
  (void)capture("basestation177_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult177 null_section =
      fi::render_section177(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "basestation177 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance177-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_traffic_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor177 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
