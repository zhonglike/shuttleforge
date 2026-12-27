// One-hundred-seventy-ninth cut B group: editor
// facility / resource response / dispatch upgrade data layer
// (editor_firerescue179.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section; no new panel exists in the
// registry and the facility network
// definitions sit beside what they carry).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - facility definitions (id, name, kind
//     air_rescue/rescue_base/fire_station/ambulance/
//     marine_rescue/hazmat/wildfire/mountain_rescue,
//     service-span / site-area /
//     response-power / daily-supply_class-demand /
//     daily-response-capacity / supply_class-inbound /
//     supply_class-outbound / supply_class-losses /
//     availability-share / temperature parameters
//     with stated legal domains, facility-kind
//     agreement, exact inbound-outbound-losses supply_class
//     conservation), node tables (command_post/
//     alarm_point/staging_area/relay_station/checkpoint/
//     response_hub/incident_cluster/equipment_cache kinds,
//     milli coordinates, readiness_share, signed
//     net resource dispatch sign rules, equipment_cache stored-supplies
//     / cache-capacity constraints, authored supply_class
//     definitions with service stage / dispatch need
//     / crew need / temperature window) and
//     route link tables (dispatch_route/
//     evacuation_route/connector/response_route/supply_route/
//     mutual_aid_route kinds, fire_engine/ladder_truck/
//     rescue_boat/ambulance_unit/hazmat_unit/helicopter
//     vehicle_classs, from/to nodes, length / leg-count
//     / crew-capacity / service-radius /
//     dispatch-loss-share / dispatch / dispatch-capacity /
//     dispatch_loss, dispatch_loss agreement) as component /
//     connectivity / supply_class pure functions withheld
//     by name;
//   - named diagnostics (duplicate facility id,
//     empty name, parameter out of range,
//     facility-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     dispatch-loss conflict, resource imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, congestion risk,
//     cache_saturation, temperature conflict) healed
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
//     draw_ecology with the firerescue179 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime route / network simulation
// NOT_DONE, resource simulation NOT_DONE,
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
//   tests/test_editor179.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance179-20261228).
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
#include "weftforge/editor/editor_firerescue179.h"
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

namespace fi = wf::editor::firerescue179;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic179* diag_of(
    const std::vector<fi::Diagnostic179>& diagnostics,
    fi::DiagnosticKind179 kind, const char* subject) {
  for (const fi::Diagnostic179& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean rescue_base facility: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Facility179 clean_facility(const char* id) {
  fi::Facility179 facility = fi::make_facility179(
      id, id, fi::FacilityKind179::RescueBase, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  facility.nodes.push_back(fi::make_node179(
      "response_hub_node", "ResponseHub", fi::NodeKind179::ResponseHub,
      -12000000, 0, 10000, 5000000, 4000000));
  facility.nodes.push_back(fi::make_node179(
      "checkpoint_node", "Checkpoint", fi::NodeKind179::Checkpoint,
      -4000000, 0, 10000, 6000000, 0));
  facility.nodes.push_back(fi::make_node179(
      "staging_area_node", "StagingArea",
      fi::NodeKind179::StagingArea, 0, 0, 10000, 4000000, 0));
  facility.nodes.push_back(fi::make_node179(
      "incident_cluster", "Incident cluster", fi::NodeKind179::IncidentCluster, 6000000,
      0, 10000, 3000000, -2500000));
  facility.nodes.push_back(fi::make_node179(
      "equipment_cache_node", "EquipmentCache", fi::NodeKind179::EquipmentCache,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  facility.nodes.push_back(fi::make_node179(
      "alarm_point_node", "AlarmPoint", fi::NodeKind179::AlarmPoint,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&facility](const char* link_id,
                            fi::LinkKind179 kind,
                            fi::VehicleClass179 vehicle_class,
                            const char* from, const char* to,
                            std::int64_t length) {
    facility.links.push_back(fi::make_link179(
        link_id, link_id, kind, vehicle_class, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_raw", fi::LinkKind179::DispatchRoute,
       fi::VehicleClass179::FireEngine, "response_hub_node", "checkpoint_node", 12000);
  link("response_route", fi::LinkKind179::ResponseRoute,
       fi::VehicleClass179::LadderTruck, "checkpoint_node", "staging_area_node", 2000);
  link("incident_cluster_feed", fi::LinkKind179::EvacuationRoute,
       fi::VehicleClass179::FireEngine, "staging_area_node", "incident_cluster", 5000);
  link("equipment_cache_tie", fi::LinkKind179::Connector,
       fi::VehicleClass179::RescueBoat, "checkpoint_node", "equipment_cache_node", 3000);
  link("alarm_point_mutual_aid_route", fi::LinkKind179::MutualAidRoute,
       fi::VehicleClass179::FireEngine, "incident_cluster", "alarm_point_node", 1000);
  return facility;
}

// A clean two-facility state.
fi::State179 clean_state() {
  fi::State179 state;
  state.facilities.push_back(clean_facility("coastal_rescue_base"));
  state.facilities.push_back(clean_facility("ring_rescue_base"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeFirerescueSimulationDone &&
            !fi::kDispatchSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredFacilityOnly &&
            fi::kAppPanelCount179 == 68 &&
            fi::kI18nEntryCount179 == 114 &&
            fi::kCjkMergeCount179 == 359 &&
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
  check(contains(fi::claim_runtime_firerescue_simulation179(),
                 "RuntimeFirerescueSimulationRefused") &&
            contains(fi::claim_runtime_firerescue_simulation179(),
                     "NOT_DONE") &&
            contains(fi::claim_rescue_dispatch_simulation179(),
                     "DispatchSimulationRefused") &&
            contains(fi::claim_rescue_dispatch_simulation179(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence179(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window179(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window179(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State179 demo = fi::make_demo_state179();
  check(fi::validate_state179(demo).empty(),
        "demo structurally valid");
  const fi::Summary179 summary = fi::summary179(demo);
  check(summary.facility_count == 11 &&
            summary.distinct_facility_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_response_demand_milli_units == 380000000 &&
            summary.mean_daily_response_demand_milli_units == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_resource_inbound_milli_units_day ==
                442000000 &&
            summary.total_resource_outbound_milli_units_day ==
                380000000 &&
            summary.total_resource_losses_milli_units_day == 52000000 &&
            summary.total_stored_supplies_milli_units == 20000000 &&
            summary.total_cache_capacity_milli_units ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_facility_count == 6 &&
            summary.incident_cluster_count == 10 &&
            summary.mean_readiness_stage_milli == 3000 &&
            summary.total_dispatch_need_milli_units_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.facility_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic179> diagnostics =
      fi::diagnostics179(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind179::ParameterOutOfRange,
                "broken_main") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind179::FacilityKindConflict,
                    "windowless_fire_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind179::ResourceImbalance,
                    "imbalanced_rescue_base") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind179::DanglingNode,
                    "dangling_rescue_base") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind179::DisconnectedComponent,
                    "disconnected_rescue_base") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind179::DuplicateFacilityId,
                    "north_air_rescue") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe179(demo), "registry=68") &&
            contains(fi::describe179(demo),
                     "runtime_firerescue_simulation=NOT_DONE") &&
            contains(fi::describe179(demo),
                     "rescue_dispatch_simulation=NOT_DONE") &&
            contains(fi::describe179(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe179(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State179 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first179(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count179(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary179 healed_summary = fi::summary179(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.facility_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_resource_outbound_milli_units_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_facility_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first179(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first179(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State179 clean = clean_state();
  check(fi::diagnostic_count179(clean) == 0,
        "clean state no diagnostics");
  const fi::FacilityEvaluation179 evaluation =
      fi::evaluate_facility179(clean, "coastal_rescue_base");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.command_post_count == 0 &&
            evaluation.response_hub_count == 1 &&
            evaluation.incident_cluster_count == 1 &&
            evaluation.equipment_cache_count == 1 &&
            evaluation.total_net_resource_flow_milli_units_day == 1000000 &&
            evaluation.total_stored_supplies_milli_units ==
                2000000 &&
            evaluation.total_cache_capacity_milli_units ==
                4000000 &&
            evaluation.cache_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_vehicle_class_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_dispatch_flow_milli_units_day == 5000000 &&
            evaluation.total_link_dispatch_capacity_milli_units_day ==
                10000000 &&
            evaluation.mean_service_radius_milli_km == 10000 &&
            evaluation.mean_leg_count_milli == 2000 &&
            evaluation.resource_residual_milli_units_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_readiness_stage_milli == 3000 &&
            evaluation.total_dispatch_need_milli_units_day ==
                5000 &&
            evaluation.mean_crew_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Facility179& facility = clean.facilities[0];
  check(fi::node_degree179(facility, "checkpoint_node") == 3 &&
            fi::node_degree179(facility, "alarm_point_node") == 1 &&
            fi::node_degree179(facility, "ghost_node") == 0 &&
            fi::component_count179(facility) == 1 &&
            fi::link_kind_count179(facility,
                                   fi::LinkKind179::EvacuationRoute) ==
                1 &&
            fi::node_kind_count179(facility,
                                  fi::NodeKind179::EquipmentCache) ==
                1,
        "degree and kind counts");
  check(fi::expected_dispatch_loss179(facility.links[0]) == 20000,
        "expected dispatch_loss dispatch times dispatch_loss_dispatch_loss loss share");

  const fi::State179 demo = fi::make_demo_state179();
  const fi::FacilityEvaluation179 north =
      fi::evaluate_facility179(demo, "north_air_rescue");
  check(north.withheld &&
            contains(north.status, "DuplicateFacilityId") &&
            north.connectivity_permille == 820,
        "duplicate facility evaluation withheld by name");
  const fi::FacilityEvaluation179 split = fi::evaluate_facility179(
      demo, "disconnected_rescue_base");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::FacilityEvaluation179 dc =
      fi::evaluate_facility179(demo, "hazmat_plant");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.cache_fill_permille == 500,
        "hazmat evaluation clean known values");
  const fi::FacilityEvaluation179 unknown =
      fi::evaluate_facility179(demo, "no_such_facility");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownFacility"),
        "unknown facility withheld by name");
  const std::vector<fi::FacilityRow179> rows =
      fi::facility_rows179(demo);
  check(rows.size() == 11 &&
            rows[0].facility_id == "north_air_rescue" &&
            rows[0].kind == "air_rescue" &&
            rows[10].status == "DuplicateFacilityId",
        "facility rows read");
  const std::vector<fi::LinkRow179> link_rows =
      fi::link_rows179(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_raw" &&
            link_rows[0].from_node == "response_hub_node",
        "link rows read");
  const std::vector<fi::NodeRow179> node_rows =
      fi::node_rows179(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].facility_id == "north_air_rescue" &&
            node_rows[4].node_id == "equipment_cache_node" &&
            node_rows[4].kind == "equipment_cache" &&
            node_rows[4].supply_class == "medical" &&
            node_rows[4].readiness_stage_milli == 3000 &&
            node_rows[4].readiness_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with supply-class definition");
  // An empty name does not withhold a figure.
  fi::State179 unnamed = clean_state();
  unnamed.facilities[0].name = "";
  const fi::FacilityEvaluation179 unnamed_eval =
      fi::evaluate_facility179(unnamed, "coastal_rescue_base");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count179(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State179 state,
                 fi::DiagnosticKind179 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count179(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic179& diagnostic :
       fi::diagnostics179(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first179(&state, &link).empty(), what);
  check(fi::diagnostic_count179(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name179(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind179;
  {
    fi::State179 state = clean_state();
    state.facilities.push_back(state.facilities[0]);
    expect_heal(state, Kind::DuplicateFacilityId,
                "duplicate facility id named and healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].name = "  ";
    expect_heal(state, Kind::EmptyFacilityName,
                "empty facility name named and healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].response_power_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "facility response power out of range named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[0].readiness_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node readiness_share out of range named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind179::FireStation;
    state.facilities[0].availability_share_milli_permille = 0;
    expect_heal(state, Kind::FacilityKindConflict,
                "fire_station availability window named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind179::Hazmat;
    state.facilities[0].response_power_milli_kw = 50000;
    expect_heal(state, Kind::FacilityKindConflict,
                "hazmat nonzero response power named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes.push_back(state.facilities[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links.push_back(state.facilities[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State179 state = clean_state();
    fi::Link179 copy = state.facilities[0].links[0];
    copy.id = "inbound_raw_copy";
    state.facilities[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind179::AirRescue;
    state.facilities[0].service_span_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "evacuation_route/rating in air_rescue named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].vehicle_class =
        fi::VehicleClass179::HazmatUnit;
    expect_heal(state, Kind::TopologyConflict,
                "hazmat_unit outside hazmat/fire_station/ambulance named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind179::MarineRescue;
    state.facilities[0].site_area_milli_m2 = 100000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "marine_rescue service radius cap named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind179::MountainRescue;
    state.facilities[0].availability_share_milli_permille = 300000;
    state.facilities[0].site_area_milli_m2 = 50000;
    state.facilities[0].response_power_milli_kw = 100000;
    state.facilities[0].temperature_milli_c = 5000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "mountain_rescue rating cap named/healed");
  }
  {
    fi::State179 state = clean_state();
    for (fi::Link179& link : state.facilities[0].links)
      link.vehicle_class = fi::VehicleClass179::HazmatUnit;
    state.facilities[0].kind = fi::FacilityKind179::Hazmat;
    state.facilities[0].response_power_milli_kw = 0;
    state.facilities[0].service_span_milli_km = 100000;
    for (fi::Link179& link : state.facilities[0].links) {
      link.service_radius_milli_km = 100000;
      link.dispatch_loss_share_milli_permille = 50000;
      link.dispatch_loss_milli_units_day = 50000;
    }
    state.facilities[0].links[2].kind = fi::LinkKind179::DispatchRoute;
    expect_heal(state, Kind::TopologyConflict,
                "hazmat dispatch_loss_dispatch_loss loss share cap named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].leg_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[1].to_node = "checkpoint_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].service_radius_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under service span named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[1].to_node = "incident_cluster";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[4].kind = fi::LinkKind179::SupplyRoute;
    expect_heal(state, Kind::TopologyConflict,
                "supply_route without relay_station/checkpoint "
                "named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link179(
        "meter_tie", "meter_tie", fi::LinkKind179::Connector,
        fi::VehicleClass179::FireEngine, "checkpoint_node", "alarm_point_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node179(
        "command_post_node", "CommandPost node",
        fi::NodeKind179::CommandPost, 0, 3000000, 10000, 1000000,
        0));
    state.facilities[0].links.push_back(fi::make_link179(
        "command_post_tie", "command_post_tie", fi::LinkKind179::Connector,
        fi::VehicleClass179::FireEngine, "checkpoint_node", "command_post_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "command_post degree below two named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[0].net_resource_flow_milli_units_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "response_hub negative net resource dispatch named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[3].net_resource_flow_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "incident_cluster positive net resource dispatch named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[1].net_resource_flow_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net resource dispatch named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[3].stored_supplies_milli_units = 1000000;
    state.facilities[0].nodes[3].cache_capacity_milli_units =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored content on cache node named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].stored_supplies_milli_units = 0;
    state.facilities[0].nodes[4].cache_capacity_milli_units = 0;
    expect_heal(state, Kind::TopologyConflict,
                "equipment_cache net resource dispatch without equipment_cache capacity "
                "named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[0].net_resource_flow_milli_units_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net resource dispatch over dispatch capacity named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].stored_supplies_milli_units = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over equipment_cache capacity named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].dispatch_loss_milli_units_day = 900000;
    expect_heal(state, Kind::DispatchLossConflict,
                "dispatch_loss disagreement named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].resource_inbound_milli_units_day = 90000000;
    expect_heal(state, Kind::ResourceImbalance,
                "resource imbalance named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link179(
        "ghost_mutual_aid_route", "ghost_mutual_aid_route", fi::LinkKind179::MutualAidRoute,
        fi::VehicleClass179::FireEngine, "checkpoint_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node179(
        "spare_node", "Spare node", fi::NodeKind179::RelayStation, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[3].from_node = "incident_cluster";
    state.facilities[0].links[3].to_node = "equipment_cache_node";
    state.facilities[0].links[4].from_node = "equipment_cache_node";
    state.facilities[0].links[4].to_node = "alarm_point_node";
    state.facilities[0].links.erase(state.facilities[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "facility rows over capacity named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.max_nodes_per_facility = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.max_links_per_facility = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.max_total_length_per_facility = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].daily_response_demand_milli_units = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State179 state = clean_state();
    state.facilities[0].links[0].dispatch_flow_milli_units_day = 3000000;
    state.facilities[0].links[0].dispatch_loss_milli_units_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link resource dispatch over capacity named/healed");
  }
  // EquipmentCache filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].net_resource_flow_milli_units_day = 500000;
    check(fi::diagnostic_count179(state) == 0,
          "equipment_cache release authored clean");
    state.facilities[0].nodes[4].net_resource_flow_milli_units_day = -500000;
    check(fi::diagnostic_count179(state) == 0,
          "equipment_cache fill authored clean");
  }
}


void test_supply_class_definitions() {
  using Kind = fi::DiagnosticKind179;
  // Low-grade: readiness_share share under twenty milli
  // permille per milli units/day of dispatch need.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].readiness_share_milli_permille =
        50000;
    expect_heal(state, Kind::CongestionRisk,
                "congestion risk named/healed");
  }
  // CacheSaturationRisk: readiness_share over 900000 on a
  // non-priority supply_class in a non-mountain_rescue facility.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].stored_supplies_milli_units =
        3800000;
    expect_heal(state, Kind::CacheSaturationRisk,
                "cache_saturation named/healed");
  }
  // Priority is exempt from cache_saturation.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].supply_class = fi::SupplyClass179::Priority;
    state.facilities[0].nodes[4].stored_supplies_milli_units =
        3800000;
    check(fi::diagnostic_count179(state) == 0,
          "priority cache_saturation exempt authored clean");
  }
  // Hazmat facilities are exempt from cache_saturation.
  {
    fi::State179 state;
    state.facilities.push_back(
        fi::make_demo_state179().facilities[4]);
    state.facilities[0].nodes[4].stored_supplies_milli_units =
        3800000;
    check(fi::diagnostic_count179(state) == 0,
          "hazmat cache_saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // supply-class window.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].temp_min_milli_c = 40000;
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // SupplyClass definition must match the node kind:
  // empty supply_class on an incident_cluster.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].supply_class = fi::SupplyClass179::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty incident_cluster named/healed");
  }
  // Non-empty supply_class on a passive node.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[1].supply_class = fi::SupplyClass179::Firefighting;
    state.facilities[0].nodes[1].readiness_stage_milli = 2000;
    state.facilities[0].nodes[1].dispatch_need_milli_units_day = 4000;
    state.facilities[0].nodes[1].crew_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "supply_class on passive node named/healed");
  }
  // Congestion stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].readiness_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "service stage out of range named/healed");
  }
  // Transactional supply_class edits: a set_node that
  // would author congestion is refused whole.
  {
    fi::State179 state = clean_state();
    const std::string before = fi::serialize179(state);
    fi::Node179 dry = *state.facilities[0].find_node("equipment_cache_node");
    dry.readiness_share_milli_permille = 10000;
    check(contains(fi::set_node179(&state, "coastal_rescue_base",
                                   dry),
                   "CongestionRisk"),
          "congestion edit refused by name");
    check(fi::serialize179(state) == before,
          "refused congestion edit byte-identical");
    // A different resource class authored atomically is
    // accepted (firefighting, finishing, warmer window).
    fi::Node179 firefighting =
        *state.facilities[0].find_node("equipment_cache_node");
    firefighting.supply_class = fi::SupplyClass179::Firefighting;
    firefighting.readiness_stage_milli = 4000;
    firefighting.dispatch_need_milli_units_day = 6000;
    firefighting.crew_need_milli_hours_day = 9000;
    firefighting.temp_min_milli_c = 10000;
    firefighting.temp_max_milli_c = 35000;
    check(fi::set_node179(&state, "coastal_rescue_base", firefighting)
              .empty(),
          "atomic supply-class definition edit accepted");
    const fi::FacilityEvaluation179 evaluation =
        fi::evaluate_facility179(state, "coastal_rescue_base");
    check(!evaluation.withheld &&
              evaluation.mean_readiness_stage_milli == 4000 &&
              evaluation.total_dispatch_need_milli_units_day ==
                  6000 &&
              evaluation.mean_crew_need_milli_hours_day ==
                  9000,
          "emergency_reserve supply_class follows authored supply_class");
    // Facility ambient outside the firefighting window is
    // refused whole.
    const std::string before_params =
        fi::serialize179(state);
    const std::string error = fi::set_facility_params179(
        &state, "coastal_rescue_base", fi::FacilityKind179::RescueBase,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside supply-class window refused by name");
    check(fi::serialize179(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under congestion: the facility
  // figure is not guessed.
  {
    fi::State179 state = clean_state();
    state.facilities[0].nodes[4].readiness_share_milli_permille =
        10000;
    const fi::FacilityEvaluation179 evaluation =
        fi::evaluate_facility179(state, "coastal_rescue_base");
    check(evaluation.withheld &&
              contains(evaluation.status, "CongestionRisk"),
          "congestion evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State179 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize179(state) == before, what);
  };

  check(fi::add_facility179(&state, clean_facility("extra_facility"))
            .empty() &&
            state.facilities.size() == 3,
        "add facility");
  {
    const std::string before = fi::serialize179(state);
    const std::string error =
        fi::add_facility179(&state, clean_facility("extra_facility"));
    check(contains(error, "DuplicateFacilityId"),
          "add duplicate facility refused by name");
    unchanged(before, "refused add facility byte-identical");
  }
  check(fi::rename_facility_id179(&state, "extra_facility",
                              "renamed_facility")
                .empty() &&
            state.find_facility("renamed_facility") != nullptr,
        "rename facility id");
  check(fi::set_facility_name179(&state, "renamed_facility",
                             "Renamed Facility")
            .empty(),
        "set facility name");
  {
    const std::string before = fi::serialize179(state);
    check(contains(fi::set_facility_name179(&state, "renamed_facility",
                                        ""),
                   "EmptyFacilityName"),
          "empty facility name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic facility kind + parameters: rescue_base to
  // fire_station in one edit, no intermediate conflict.
  check(fi::set_facility_params179(
            &state, "renamed_facility", fi::FacilityKind179::FireStation,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set facility params atomically");
  {
    const std::string before = fi::serialize179(state);
    // AirRescue pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_facility_params179(
        &state, "renamed_facility", fi::FacilityKind179::AirRescue,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_facility_params179(
        &state, "renamed_facility", fi::FacilityKind179::FireStation,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "ResourceImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_facility179(&state, "no_such_facility"),
                 "FacilityUnknown"),
        "remove unknown facility refused by name");
  check(fi::remove_facility179(&state, "renamed_facility").empty() &&
            state.facilities.size() == 2,
        "remove facility");

  // Node edits.
  check(fi::add_node179(&state, "coastal_rescue_base",
                       fi::make_node179(
                           "spare_relay_station", "Spare bulk bay",
                           fi::NodeKind179::RelayStation, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize179(state);
    fi::Node179 bad = *state.facilities[0].find_node("response_hub_node");
    bad.net_resource_flow_milli_units_day = -1000000;
    check(contains(fi::set_node179(&state, "coastal_rescue_base",
                                  bad),
                   "TopologyConflict"),
          "response_hub negative net resource dispatch edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node179 over = *state.facilities[0].find_node("equipment_cache_node");
    over.stored_supplies_milli_units = 9000000;
    check(contains(fi::set_node179(&state, "coastal_rescue_base",
                                  over),
                   "CapacityExceeded"),
          "stored over equipment_cache capacity edit refused");
    unchanged(before, "refused equipment_cache edit byte-identical");
  }
  {
    fi::Node179 store = *state.facilities[0].find_node("equipment_cache_node");
    store.net_resource_flow_milli_units_day = 500000;  // release
    check(fi::set_node179(&state, "coastal_rescue_base", store)
              .empty(),
          "equipment_cache release edit accepted");
    store.net_resource_flow_milli_units_day = -500000;  // fill again
    check(fi::set_node179(&state, "coastal_rescue_base", store)
              .empty(),
          "equipment_cache fill edit accepted");
  }
  check(fi::rename_node_id179(&state, "coastal_rescue_base",
                             "alarm_point_node", "meter_main")
                .empty() &&
            state.facilities[0].find_node("meter_main") != nullptr &&
            state.facilities[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node179(&state, "coastal_rescue_base",
                                   "checkpoint_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id179(&state,
                                      "coastal_rescue_base",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize179(state);
    fi::Link179 bad = *state.facilities[0].find_link("inbound_raw");
    bad.service_radius_milli_km = 400;
    check(contains(fi::set_link179(&state, "coastal_rescue_base",
                                   bad),
                   "TopologyConflict"),
          "rating under service span edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link179 lossy = *state.facilities[0].find_link("inbound_raw");
    lossy.dispatch_loss_milli_units_day = 900000;
    check(contains(fi::set_link179(&state, "coastal_rescue_base",
                                   lossy),
                   "DispatchLossConflict"),
          "dispatch_loss disagreement edit refused");
    unchanged(before, "refused dispatch_loss edit byte-identical");
  }
  check(fi::add_link179(&state, "coastal_rescue_base",
                        fi::make_link179(
                            "hub_response_route", "hub_response_route",
                            fi::LinkKind179::Connector,
                            fi::VehicleClass179::AmbulanceUnit, "checkpoint_node",
                            "staging_area_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id179(&state, "coastal_rescue_base",
                              "hub_response_route", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link179(&state, "coastal_rescue_base",
                         "inbound_raw", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link179(&state, "coastal_rescue_base",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link179(&state,
                                    "coastal_rescue_base",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity179(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize179(state);
    check(contains(fi::set_capacity179(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits179(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits179(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State179 demo;
  check(fi::load_demo179(&demo).empty() &&
            fi::diagnostic_count179(demo) == 6,
        "load demo");
  check(fi::set_facility_name179(&demo, "coastal_rescue_base",
                             "City RescueBase Facility")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear179(&demo).empty() && demo.facilities.empty(),
        "clear");
  check(contains(fi::add_facility179(nullptr, clean_facility("x_facility")),
                 "NullTarget"),
        "add facility null refused by name");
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
  const fi::State179 demo = fi::make_demo_state179();
  const std::string text = fi::serialize179(demo);
  fi::State179 round;
  check(fi::deserialize179(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize179(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count179(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State179 clean = clean_state();
  fi::State179 clean_round;
  check(fi::deserialize179(fi::serialize179(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State179 target = clean_state();
    const std::string before = fi::serialize179(target);
    const std::string error = fi::deserialize179(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize179(target) == before, what);
  };
  malformed(replaced(text, "weftforge-firerescue179 1",
                     "weftforge-firerescue179 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "facilities count=11",
                     "facilities count=999"),
            "count_range", "facility count range refused");
  malformed(replaced(text, "facility_kind=air_rescue",
                     "facility_kind=skyway"),
            "Malformed:facility_kind",
            "bad facility kind refused");
  malformed(replaced(text, "kind=response_hub", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "vehicle_class=rescue_boat", "vehicle_class=ice"),
            "Malformed:link_vehicle_class",
            "bad vehicle_class refused");
  malformed(replaced(text, "name=north_air_rescue",
                     "name=north%2final"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_air_rescue",
                     "name=north air_rescue"),
            "Malformed:facility_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_air_rescue",
                     "id=north..air_rescue"),
            "FacilityIdInvalid", "invalid facility id refused");
  malformed(replaced(text, "from_node=response_hub_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_supplies_milli_units=2000000",
                     "stored_supplies_milli_units=02000000"),
            "Malformed:node_stored_supplies",
            "noncanonical stored content refused");
  malformed(replaced(text, "supply_class=medical", "supply_class=skyweed"),
            "Malformed:node_supply_class", "bad supply_class refused");
  malformed(replaced(text, "readiness_stage_milli=3000",
                     "readiness_stage_milli=03000"),
            "Malformed:node_readiness_stage",
            "noncanonical service stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize179(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the firerescue179 section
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
        "frame ecology65 add supply_class");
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

struct Frame179 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame179(Frame179& frame, UiContext& ui,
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

  Frame179 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State179& facility = frame.state.firerescue179;
  check(fi::load_demo179(&facility).empty(),
        "frame load authored demo");
  facility.last_status =
      "loaded authored demo (11 facility rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or stored)";
  facility.last_error =
      "Firerescue179ParameterOutOfRange:entity=link:"
      "subject=broken_main:"
      "field=inbound_raw:length_milli_km:"
      "link=inbound_raw:length_milli_km=0:"
      "range=1..10000000";
  render_frame179(frame, ui, width, height);
  const fi::Probe179& probe =
      frame.result.firerescue179_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.facility_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_response_demand_milli_units ==
                380000000 &&
            probe.mean_daily_response_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.incident_cluster_count == 10 &&
            probe.mean_readiness_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.facility_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "firerescue179 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_firerescue_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "rescue_dispatch_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame179(frame, ui, width, height);
  render_frame179(frame, ui, width, height);
  render_frame179(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("firerescue179_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first179(&facility, nullptr).empty(),
          "frame heal step");
  facility.last_error.clear();
  facility.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, availability share clamped into the "
      "fire_station window, resource outbound rebalanced "
      "to resource inbound minus resource losses, dangling "
      "mutual_aid_route repointed at the response_hub node, "
      "placeholder connector link authored between "
      "components, duplicate facility dropped; runtime "
      "route simulation NOT_DONE, supply_class "
      "simulation NOT_DONE)";
  render_frame179(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.facility_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_response_demand_milli_units ==
                380000000 &&
            probe.mean_daily_response_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.facility_rows[1].facility_id == "coastal_rescue_base" &&
            probe.facility_rows[1].kind == "rescue_base" &&
            probe.facility_rows[1].status == "ok" &&
            probe.link_rows[0].facility_id ==
                "north_air_rescue" &&
            probe.link_rows[0].link_id ==
                "inbound_raw" &&
            probe.link_rows[0].kind == "dispatch_route" &&
            probe.node_rows[4].supply_class == "medical",
        "healed firerescue179 stands in frame, rows read");
  (void)capture("firerescue179_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult179 null_section =
      fi::render_section179(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "firerescue179 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance179-20261228";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_supply_class_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor179 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
