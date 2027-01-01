// Two-hundred-forty-third cut B group: editor
// housing construction / urban construction data layer
// (editor_housing_construction243.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the enwindow157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section, the tourism183 tourism section, the retail185 retail section, the food186 food section, the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section and the ocean230 section and the miningadmin231 section and the ecoadmin232 section and the emergency233 section and the safety234 section and the market235 section and the traffic236 section and the urban237 section and the health238 section and the education_admin239 section and the civil_affairs240 section and the human_resources241 section and the medical_insurance242 section; no new panel exists in the
// registry and the facility network
// definitions sit beside what they carry).
// Checks:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - facility definitions (id, name, kind
//     quality_inspection_station/property_management_station/community_housing_station/
//     housing_construction_bureau/housing_fund_station/
//     emergency_construction_center/construction_permit_station/urban_renewal_station,
//     service-span / site-area /
//     response-power / daily-construction-demand /
//     daily-construction-capacity / resource-inbound /
//     resource-outbound / resource-losses /
//     availability-share / temperature parameters
//     with stated legal domains, facility-kind
//     agreement, exact inbound-outbound-losses resource
//     conservation), node tables (housing_office/
//     inspection_gate/quality_inspection_bench/permit_archive_yard/property_service_lane/
//     housing_kiosk/inspection_bank/construction_bank kinds,
//     milli coordinates, construction_readiness_share, signed
//     net resource transfer sign rules, construction_bank assigned-inspector
//     / inspector-capacity constraints, authored construction_category
//     definitions with construction stage / inspection need
//     / inspector need / temperature window) and
//     housing-construction/urban-construction link tables (construction_dispatch_route/
//     quality_inspection_route/housing_connector/housing_construction_station_road/backup_inspection_route/
//     property_service_route kinds, construction_vehicle/inspector_shuttle/
//     permit_container/inspection_access/emergency_construction_dispatch/housing_construction_telemetry
//     channel_classes, from/to nodes, length / leg-count
//     / inspector-capacity / service-radius /
//     inspection-loss-share / inspection-transfer / inspection-capacity /
//     inspection_loss, inspection-loss agreement) as component /
//     connectivity / resource pure functions withheld
//     by name;
//   - named diagnostics (duplicate facility id,
//     empty name, parameter out of range,
//     facility-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     inspection-loss conflict, resource imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, backlog risk,
//     inspector_saturation, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (backlog, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the housing_construction243 section
//     inside) CPU-rasterized to PNG harness:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no real
// physical location appears in evidence.
// Honest gaps: runtime housing-construction scheduling
// NOT_DONE, runtime urban-construction simulation NOT_DONE,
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
//   tests/test_editor243.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance243-20270102).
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
#include "weftforge/editor/editor_housing_construction243.h"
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

namespace fi = wf::editor::housing_construction243;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic243* diag_of(
    const std::vector<fi::Diagnostic243>& diagnostics,
    fi::DiagnosticKind243 kind, const char* subject) {
  for (const fi::Diagnostic243& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean quality_inspection_station facility: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Facility243 clean_facility(const char* id) {
  fi::Facility243 facility = fi::make_facility243(
      id, id, fi::FacilityKind243::QualityInspectionStation, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  facility.nodes.push_back(fi::make_node243(
      "housing_kiosk_node", "HousingKiosk", fi::NodeKind243::HousingKiosk,
      -12000000, 0, 10000, 5000000, 4000000));
  facility.nodes.push_back(fi::make_node243(
      "property_service_lane_node", "PropertyServiceLane", fi::NodeKind243::PropertyServiceLane,
      -4000000, 0, 10000, 6000000, 0));
  facility.nodes.push_back(fi::make_node243(
      "quality_inspection_bench_node", "QualityInspectionBench",
      fi::NodeKind243::QualityInspectionBench, 0, 0, 10000, 4000000, 0));
  facility.nodes.push_back(fi::make_node243(
      "inspection_bank", "InspectionBank", fi::NodeKind243::InspectionBank, 6000000,
      0, 350000, 3000000, -2500000));
  facility.nodes.push_back(fi::make_node243(
      "construction_bank_node", "ConstructionBank", fi::NodeKind243::ConstructionBank,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  facility.nodes.push_back(fi::make_node243(
      "inspection_gate_node", "InspectionGate", fi::NodeKind243::InspectionGate,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&facility](const char* link_id,
                            fi::LinkKind243 kind,
                            fi::ChannelClass243 channel_class,
                            const char* from, const char* to,
                            std::int64_t length) {
    facility.links.push_back(fi::make_link243(
        link_id, link_id, kind, channel_class, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_resource", fi::LinkKind243::ConstructionDispatchRoute,
       fi::ChannelClass243::ConstructionVehicle, "housing_kiosk_node", "property_service_lane_node", 12000);
  link("housing_construction_station_road", fi::LinkKind243::HousingConstructionStationRoad,
       fi::ChannelClass243::InspectorShuttle, "property_service_lane_node", "quality_inspection_bench_node", 2000);
  link("inspection_bank_feed", fi::LinkKind243::QualityInspectionRoute,
       fi::ChannelClass243::ConstructionVehicle, "quality_inspection_bench_node", "inspection_bank", 5000);
  link("construction_bank_tie", fi::LinkKind243::HousingConnector,
       fi::ChannelClass243::PermitContainer, "property_service_lane_node", "construction_bank_node", 3000);
  link("inspection_gate_property_service_route", fi::LinkKind243::PropertyServiceRoute,
       fi::ChannelClass243::ConstructionVehicle, "inspection_bank", "inspection_gate_node", 1000);
  return facility;
}

// A clean two-facility state.
fi::State243 clean_state() {
  fi::State243 state;
  state.facilities.push_back(clean_facility("district_quality_inspection_station"));
  state.facilities.push_back(clean_facility("ring_quality_inspection_station"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeHousingConstructionSchedulingDone &&
            !fi::kRuntimeUrbanConstructionSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredFacilityOnly &&
            fi::kAppPanelCount243 == 68 &&
            fi::kI18nEntryCount243 == 114 &&
            fi::kCjkMergeCount243 == 359 &&
            !fi::kA3Authorized && !fi::kBeyondUeClaimed &&
            !fi::kClaimsSuperior && !fi::kClaimsParity,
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
  check(contains(fi::refuse_runtime_housing_construction_scheduling243(),
                 "RuntimeHousingConstructionSchedulingRefused") &&
            contains(fi::refuse_runtime_housing_construction_scheduling243(),
                     "NOT_DONE") &&
            contains(fi::refuse_runtime_urban_construction_simulation243(),
                     "RuntimeUrbanConstructionSimulationRefused") &&
            contains(fi::refuse_runtime_urban_construction_simulation243(),
                     "NOT_DONE") &&
            contains(fi::refuse_persistence243(),
                     "PersistenceRefused") &&
            contains(fi::refuse_real_window243(),
                     "RealWindowRefused") &&
            contains(fi::refuse_real_window243(),
                     "NOT_VERIFIED"),
        "honest-gap refusals named");

  const fi::State243 demo = fi::make_demo_state243();
  check(fi::validate_state243(demo).empty(),
        "demo structurally valid");
  const fi::Summary243 summary = fi::summary243(demo);
  check(summary.facility_count == 11 &&
            summary.distinct_facility_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_construction_demand_milli_units == 380000000 &&
            summary.mean_daily_construction_demand_milli_units == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_resource_inbound_milli_units_day ==
                442000000 &&
            summary.total_resource_outbound_milli_units_day ==
                380000000 &&
            summary.total_resource_losses_milli_units_day == 52000000 &&
            summary.total_assigned_inspectors_milli_units == 20000000 &&
            summary.total_inspector_capacity_milli_units ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_facility_count == 6 &&
            summary.inspection_bank_count == 10 &&
            summary.mean_construction_stage_milli == 3000 &&
            summary.total_inspection_need_milli_units_day == 100000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.facility_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic243> diagnostics =
      fi::diagnostics243(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind243::ParameterOutOfRange,
                "broken_main") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind243::FacilityKindConflict,
                    "categoryless_construction_permit_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind243::ResourceImbalance,
                    "imbalanced_quality_inspection_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind243::DanglingNode,
                    "dangling_quality_inspection_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind243::DisconnectedComponent,
                    "disconnected_quality_inspection_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind243::DuplicateFacilityId,
                    "north_housing_construction_bureau") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe243(demo), "registry=68") &&
            contains(fi::describe243(demo),
                     "runtime_housing_construction_scheduling=NOT_DONE") &&
            contains(fi::describe243(demo),
                     "runtime_urban_construction_simulation=NOT_DONE") &&
            contains(fi::describe243(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe243(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State243 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first243(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count243(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary243 healed_summary = fi::summary243(healed);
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
  check(contains(fi::heal_first243(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first243(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State243 clean = clean_state();
  check(fi::diagnostic_count243(clean) == 0,
        "clean state no diagnostics");
  const fi::FacilityEvaluation243 evaluation =
      fi::evaluate_facility243(clean, "district_quality_inspection_station");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.inspection_count == 0 &&
            evaluation.housing_kiosk_count == 1 &&
            evaluation.inspection_bank_count == 1 &&
            evaluation.construction_bank_count == 1 &&
            evaluation.total_net_resource_transfer_milli_units_day == 1000000 &&
            evaluation.total_assigned_inspectors_milli_units ==
                2000000 &&
            evaluation.total_inspector_capacity_milli_units ==
                4000000 &&
            evaluation.inspector_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_channel_class_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_inspection_transfer_milli_units_day == 5000000 &&
            evaluation.total_link_inspection_capacity_milli_units_day ==
                10000000 &&
            evaluation.mean_service_radius_milli_km == 10000 &&
            evaluation.mean_leg_count_milli == 2000 &&
            evaluation.resource_residual_milli_units_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.quality_permille == 630 &&
            evaluation.mean_construction_stage_milli == 3000 &&
            evaluation.total_inspection_need_milli_units_day ==
                10000 &&
            evaluation.mean_inspector_need_milli_units_day ==
                8000,
        "clean evaluation known values");
  const fi::Facility243& facility = clean.facilities[0];
  check(fi::node_degree243(facility, "property_service_lane_node") == 3 &&
            fi::node_degree243(facility, "inspection_gate_node") == 1 &&
            fi::node_degree243(facility, "ghost_node") == 0 &&
            fi::component_count243(facility) == 1 &&
            fi::link_kind_count243(facility,
                                   fi::LinkKind243::QualityInspectionRoute) ==
                1 &&
            fi::node_kind_count243(facility,
                                  fi::NodeKind243::ConstructionBank) ==
                1,
        "degree and kind counts");
  check(fi::expected_inspection_loss243(facility.links[0]) == 20000,
        "expected inspection_loss housing_office times inspection-loss share");

  const fi::State243 demo = fi::make_demo_state243();
  const fi::FacilityEvaluation243 north =
      fi::evaluate_facility243(demo, "north_housing_construction_bureau");
  check(north.withheld &&
            contains(north.status, "DuplicateFacilityId") &&
            north.connectivity_permille == 820,
        "duplicate facility evaluation withheld by name");
  const fi::FacilityEvaluation243 split = fi::evaluate_facility243(
      demo, "disconnected_quality_inspection_station");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::FacilityEvaluation243 dc =
      fi::evaluate_facility243(demo, "emergency_construction_center_site");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.inspector_fill_permille == 500,
        "emergency_construction_center evaluation clean known values");
  const fi::FacilityEvaluation243 unknown =
      fi::evaluate_facility243(demo, "no_such_facility");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownFacility"),
        "unknown facility withheld by name");
  const std::vector<fi::FacilityRow243> rows =
      fi::facility_rows243(demo);
  check(rows.size() == 11 &&
            rows[0].facility_id == "north_housing_construction_bureau" &&
            rows[0].kind == "housing_construction_bureau" &&
            rows[10].status == "DuplicateFacilityId",
        "facility rows read");
  const std::vector<fi::LinkRow243> link_rows =
      fi::link_rows243(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_resource" &&
            link_rows[0].from_node == "housing_kiosk_node",
        "link rows read");
  const std::vector<fi::NodeRow243> node_rows =
      fi::node_rows243(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].facility_id == "north_housing_construction_bureau" &&
            node_rows[4].node_id == "construction_bank_node" &&
            node_rows[4].kind == "construction_bank" &&
            node_rows[4].construction_category == "construction_quality_category" &&
            node_rows[4].construction_stage_milli == 3000 &&
            node_rows[4].construction_readiness_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok" &&
            node_rows[3].node_id == "inspection_bank" &&
            node_rows[3].kind == "inspection_bank" &&
            node_rows[3].construction_category == "construction_quality_category" &&
            node_rows[3].construction_stage_milli == 3000,
        "node rows read, construction_bank/inspection_bank author construction category");
  // An empty name does not withhold a figure.
  fi::State243 unnamed = clean_state();
  unnamed.facilities[0].name = "";
  const fi::FacilityEvaluation243 unnamed_eval =
      fi::evaluate_facility243(unnamed, "district_quality_inspection_station");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count243(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State243 state,
                 fi::DiagnosticKind243 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count243(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic243& diagnostic :
       fi::diagnostics243(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first243(&state, &link).empty(), what);
  check(fi::diagnostic_count243(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name243(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind243;
  {
    fi::State243 state = clean_state();
    state.facilities.push_back(state.facilities[0]);
    expect_heal(state, Kind::DuplicateFacilityId,
                "duplicate facility id named and healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].name = "  ";
    expect_heal(state, Kind::EmptyFacilityName,
                "empty facility name named and healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].response_power_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "facility response power out of range named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[0].construction_readiness_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node construction_readiness_share out of range named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind243::ConstructionPermitStation;
    state.facilities[0].availability_share_milli_permille = 0;
    expect_heal(state, Kind::FacilityKindConflict,
                "construction_permit_station availability window named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind243::EmergencyConstructionCenter;
    state.facilities[0].response_power_milli_kw = 50000;
    expect_heal(state, Kind::FacilityKindConflict,
                "emergency_construction_center service-span window named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes.push_back(state.facilities[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links.push_back(state.facilities[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State243 state = clean_state();
    fi::Link243 copy = state.facilities[0].links[0];
    copy.id = "inbound_resource_copy";
    state.facilities[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind243::HousingConstructionBureau;
    state.facilities[0].service_span_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "quality_inspection_route/rating in construction named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].channel_class =
        fi::ChannelClass243::EmergencyConstructionDispatch;
    expect_heal(state, Kind::TopologyConflict,
                "emergency_construction_dispatch outside emergency_construction_center/construction_permit_station/urban_renewal_station named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind243::PropertyManagementStation;
    state.facilities[0].site_area_milli_m2 = 100000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "property_management_station service radius cap named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind243::CommunityHousingStation;
    state.facilities[0].availability_share_milli_permille = 300000;
    state.facilities[0].site_area_milli_m2 = 50000;
    state.facilities[0].response_power_milli_kw = 100000;
    state.facilities[0].temperature_milli_c = 5000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "community_housing_station rating cap named/healed");
  }
  {
    fi::State243 state = clean_state();
    for (fi::Link243& link : state.facilities[0].links)
      link.channel_class = fi::ChannelClass243::EmergencyConstructionDispatch;
    state.facilities[0].kind = fi::FacilityKind243::EmergencyConstructionCenter;
    state.facilities[0].response_power_milli_kw = 0;
    state.facilities[0].service_span_milli_km = 100000;
    for (fi::Link243& link : state.facilities[0].links) {
      link.service_radius_milli_km = 100000;
      link.inspection_loss_share_milli_permille = 50000;
      link.inspection_loss_milli_units_day = 50000;
    }
    state.facilities[0].links[2].kind = fi::LinkKind243::ConstructionDispatchRoute;
    expect_heal(state, Kind::TopologyConflict,
                "emergency_construction_center inspection-loss share cap named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].leg_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[1].to_node = "property_service_lane_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].service_radius_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under service span named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[1].to_node = "inspection_bank";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[4].kind = fi::LinkKind243::BackupInspectionRoute;
    expect_heal(state, Kind::TopologyConflict,
                "backup_inspection_route without permit_archive_yard/property_service_lane "
                "named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link243(
        "meter_tie", "meter_tie", fi::LinkKind243::HousingConnector,
        fi::ChannelClass243::ConstructionVehicle, "property_service_lane_node", "inspection_gate_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node243(
        "inspection_node", "HousingOffice node",
        fi::NodeKind243::HousingOffice, 0, 3000000, 10000, 1000000,
        0));
    state.facilities[0].links.push_back(fi::make_link243(
        "inspection_tie", "inspection_tie", fi::LinkKind243::HousingConnector,
        fi::ChannelClass243::ConstructionVehicle, "property_service_lane_node", "inspection_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "housing_office degree below two named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[0].net_resource_transfer_milli_units_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "housing_kiosk negative net resource transfer named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[3].net_resource_transfer_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "inspection_bank positive net resource transfer named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[1].net_resource_transfer_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net resource transfer named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[3].assigned_inspectors_milli_units = 1000000;
    state.facilities[0].nodes[3].inspector_capacity_milli_units =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "assigned inspector on workload node named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].assigned_inspectors_milli_units = 0;
    state.facilities[0].nodes[4].inspector_capacity_milli_units = 0;
    expect_heal(state, Kind::TopologyConflict,
                "construction_bank net resource transfer without construction_bank capacity "
                "named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[0].net_resource_transfer_milli_units_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net resource transfer over inspection capacity named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].assigned_inspectors_milli_units = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over construction_bank capacity named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].inspection_loss_milli_units_day = 900000;
    expect_heal(state, Kind::InspectionLossConflict,
                "inspection_loss disagreement named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].resource_inbound_milli_units_day = 90000000;
    expect_heal(state, Kind::ResourceImbalance,
                "resource imbalance named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link243(
        "ghost_property_service_route", "ghost_property_service_route", fi::LinkKind243::PropertyServiceRoute,
        fi::ChannelClass243::ConstructionVehicle, "property_service_lane_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node243(
        "spare_node", "Spare node", fi::NodeKind243::PermitArchiveYard, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[3].from_node = "inspection_bank";
    state.facilities[0].links[3].to_node = "construction_bank_node";
    state.facilities[0].links[4].from_node = "construction_bank_node";
    state.facilities[0].links[4].to_node = "inspection_gate_node";
    state.facilities[0].links.erase(state.facilities[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "facility rows over capacity named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.max_nodes_per_facility = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.max_links_per_facility = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.max_total_length_per_facility = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].daily_construction_demand_milli_units = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State243 state = clean_state();
    state.facilities[0].links[0].inspection_transfer_milli_units_day = 3000000;
    state.facilities[0].links[0].inspection_loss_milli_units_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link resource transfer over capacity named/healed");
  }
  // ConstructionBank filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].net_resource_transfer_milli_units_day = 500000;
    check(fi::diagnostic_count243(state) == 0,
          "construction_bank release authored clean");
    state.facilities[0].nodes[4].net_resource_transfer_milli_units_day = -500000;
    check(fi::diagnostic_count243(state) == 0,
          "construction_bank fill authored clean");
  }
}


void test_construction_category_definitions() {
  using Kind = fi::DiagnosticKind243;
  // Low-grade: housing-construction readiness share under twenty milli
  // permille per milli units/day of inspection need.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].construction_readiness_share_milli_permille =
        50000;
    expect_heal(state, Kind::BacklogRisk,
                "backlog risk named/healed");
  }
  // InspectorSaturationRisk: assigned inspector over 900 permille of
  // inspector capacity on a
  // non-housing_security_category construction_category in a non-emergency_construction_center facility.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].assigned_inspectors_milli_units =
        3800000;
    expect_heal(state, Kind::InspectorSaturationRisk,
                "inspector_saturation named/healed");
  }
  // HousingSecurityCategory is exempt from inspector_saturation.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].construction_category = fi::ConstructionCategory243::HousingSecurityCategory;
    state.facilities[0].nodes[4].assigned_inspectors_milli_units =
        3800000;
    check(fi::diagnostic_count243(state) == 0,
          "housing_security_category inspector_saturation exempt authored clean");
  }
  // EmergencyConstructionCenter facilities are exempt from inspector_saturation.
  {
    fi::State243 state;
    state.facilities.push_back(
        fi::make_demo_state243().facilities[4]);
    state.facilities[0].nodes[4].assigned_inspectors_milli_units =
        3800000;
    check(fi::diagnostic_count243(state) == 0,
          "emergency_construction_center inspector_saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // construction-category window.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].temp_min_milli_c = 40000;
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // ConstructionCategory definition must match the node kind:
  // empty construction_category on a inspection_bank (only
  // construction_bank / inspection_bank author a construction category).
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[3].construction_category = fi::ConstructionCategory243::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty inspection_bank named/healed");
  }
  // Non-empty construction_category on a passive node.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[1].construction_category = fi::ConstructionCategory243::PropertyServiceCategory;
    state.facilities[0].nodes[1].construction_stage_milli = 2000;
    state.facilities[0].nodes[1].inspection_need_milli_units_day = 4000;
    state.facilities[0].nodes[1].inspector_need_milli_units_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "construction_category on passive node named/healed");
  }
  // Backlog stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].construction_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "construction stage out of range named/healed");
  }
  // Transactional construction_category edits: a set_node that
  // would author backlog is refused whole.
  {
    fi::State243 state = clean_state();
    const std::string before = fi::serialize243(state);
    fi::Node243 dry = *state.facilities[0].find_node("construction_bank_node");
    dry.construction_readiness_share_milli_permille = 10000;
    check(contains(fi::set_node243(&state, "district_quality_inspection_station",
                                   dry),
                   "BacklogRisk"),
          "backlog edit refused by name");
    check(fi::serialize243(state) == before,
          "refused backlog edit byte-identical");
    // A different construction category authored atomically is
    // accepted (property_service_category, finishing, warmer window).
    fi::Node243 property_service_category =
        *state.facilities[0].find_node("construction_bank_node");
    property_service_category.construction_category = fi::ConstructionCategory243::PropertyServiceCategory;
    property_service_category.construction_stage_milli = 4000;
    property_service_category.inspection_need_milli_units_day = 6000;
    property_service_category.inspector_need_milli_units_day = 9000;
    property_service_category.temp_min_milli_c = 10000;
    property_service_category.temp_max_milli_c = 35000;
    check(fi::set_node243(&state, "district_quality_inspection_station", property_service_category)
              .empty(),
          "atomic construction-category definition edit accepted");
    const fi::FacilityEvaluation243 evaluation =
        fi::evaluate_facility243(state, "district_quality_inspection_station");
    check(!evaluation.withheld &&
              evaluation.mean_construction_stage_milli == 3500 &&
              evaluation.total_inspection_need_milli_units_day ==
                  11000 &&
              evaluation.mean_inspector_need_milli_units_day ==
                  8500,
          "unclassified_category construction_category follows authored construction_category");
    // Facility ambient outside the property_service_category window is
    // refused whole.
    const std::string before_params =
        fi::serialize243(state);
    const std::string error = fi::set_facility_params243(
        &state, "district_quality_inspection_station", fi::FacilityKind243::QualityInspectionStation,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside construction-category window refused by name");
    check(fi::serialize243(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under backlog: the facility
  // figure is not guessed.
  {
    fi::State243 state = clean_state();
    state.facilities[0].nodes[4].construction_readiness_share_milli_permille =
        10000;
    const fi::FacilityEvaluation243 evaluation =
        fi::evaluate_facility243(state, "district_quality_inspection_station");
    check(evaluation.withheld &&
              contains(evaluation.status, "BacklogRisk"),
          "backlog evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State243 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize243(state) == before, what);
  };

  check(fi::add_facility243(&state, clean_facility("extra_facility"))
            .empty() &&
            state.facilities.size() == 3,
        "add facility");
  {
    const std::string before = fi::serialize243(state);
    const std::string error =
        fi::add_facility243(&state, clean_facility("extra_facility"));
    check(contains(error, "DuplicateFacilityId"),
          "add duplicate facility refused by name");
    unchanged(before, "refused add facility byte-identical");
  }
  check(fi::rename_facility_id243(&state, "extra_facility",
                              "renamed_facility")
                .empty() &&
            state.find_facility("renamed_facility") != nullptr,
        "rename facility id");
  check(fi::set_facility_name243(&state, "renamed_facility",
                             "Renamed Facility")
            .empty(),
        "set facility name");
  {
    const std::string before = fi::serialize243(state);
    check(contains(fi::set_facility_name243(&state, "renamed_facility",
                                        ""),
                   "EmptyFacilityName"),
          "empty facility name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic facility kind + parameters: quality_inspection_station to
  // construction_permit_station in one edit, no intermediate conflict.
  check(fi::set_facility_params243(
            &state, "renamed_facility", fi::FacilityKind243::ConstructionPermitStation,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set facility params atomically");
  {
    const std::string before = fi::serialize243(state);
    // HousingConstructionBureau pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_facility_params243(
        &state, "renamed_facility", fi::FacilityKind243::HousingConstructionBureau,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_facility_params243(
        &state, "renamed_facility", fi::FacilityKind243::ConstructionPermitStation,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "ResourceImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_facility243(&state, "no_such_facility"),
                 "FacilityUnknown"),
        "remove unknown facility refused by name");
  check(fi::remove_facility243(&state, "renamed_facility").empty() &&
            state.facilities.size() == 2,
        "remove facility");

  // Node edits.
  check(fi::add_node243(&state, "district_quality_inspection_station",
                       fi::make_node243(
                           "spare_permit_archive_yard", "Spare overtransfer workload",
                           fi::NodeKind243::PermitArchiveYard, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize243(state);
    fi::Node243 bad = *state.facilities[0].find_node("housing_kiosk_node");
    bad.net_resource_transfer_milli_units_day = -1000000;
    check(contains(fi::set_node243(&state, "district_quality_inspection_station",
                                  bad),
                   "TopologyConflict"),
          "housing_kiosk negative net resource transfer edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node243 over = *state.facilities[0].find_node("construction_bank_node");
    over.assigned_inspectors_milli_units = 9000000;
    check(contains(fi::set_node243(&state, "district_quality_inspection_station",
                                  over),
                   "CapacityExceeded"),
          "stored over construction_bank capacity edit refused");
    unchanged(before, "refused construction_bank edit byte-identical");
  }
  {
    fi::Node243 venue = *state.facilities[0].find_node("construction_bank_node");
    venue.net_resource_transfer_milli_units_day = 500000;  // release
    check(fi::set_node243(&state, "district_quality_inspection_station", venue)
              .empty(),
          "construction_bank release edit accepted");
    venue.net_resource_transfer_milli_units_day = -500000;  // fill again
    check(fi::set_node243(&state, "district_quality_inspection_station", venue)
              .empty(),
          "construction_bank fill edit accepted");
  }
  check(fi::rename_node_id243(&state, "district_quality_inspection_station",
                             "inspection_gate_node", "meter_main")
                .empty() &&
            state.facilities[0].find_node("meter_main") != nullptr &&
            state.facilities[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node243(&state, "district_quality_inspection_station",
                                   "property_service_lane_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id243(&state,
                                      "district_quality_inspection_station",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize243(state);
    fi::Link243 bad = *state.facilities[0].find_link("inbound_resource");
    bad.service_radius_milli_km = 400;
    check(contains(fi::set_link243(&state, "district_quality_inspection_station",
                                   bad),
                   "TopologyConflict"),
          "rating under service span edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link243 lossy = *state.facilities[0].find_link("inbound_resource");
    lossy.inspection_loss_milli_units_day = 900000;
    check(contains(fi::set_link243(&state, "district_quality_inspection_station",
                                   lossy),
                   "InspectionLossConflict"),
          "inspection_loss disagreement edit refused");
    unchanged(before, "refused inspection_loss edit byte-identical");
  }
  check(fi::add_link243(&state, "district_quality_inspection_station",
                        fi::make_link243(
                            "center_housing_construction_station_road", "center_housing_construction_station_road",
                            fi::LinkKind243::HousingConnector,
                            fi::ChannelClass243::InspectionAccess, "property_service_lane_node",
                            "quality_inspection_bench_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id243(&state, "district_quality_inspection_station",
                              "center_housing_construction_station_road", "center_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link243(&state, "district_quality_inspection_station",
                         "inbound_resource", "center_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link243(&state, "district_quality_inspection_station",
                           "center_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link243(&state,
                                    "district_quality_inspection_station",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity243(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize243(state);
    check(contains(fi::set_capacity243(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits243(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits243(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State243 demo;
  check(fi::load_demo243(&demo).empty() &&
            fi::diagnostic_count243(demo) == 6,
        "load demo");
  check(fi::set_facility_name243(&demo, "district_quality_inspection_station",
                             "City Casual HousingConstructionBureau Facility")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear243(&demo).empty() && demo.facilities.empty(),
        "clear");
  check(contains(fi::add_facility243(nullptr, clean_facility("x_facility")),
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
  const fi::State243 demo = fi::make_demo_state243();
  const std::string text = fi::serialize243(demo);
  fi::State243 round;
  check(fi::deserialize243(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize243(round) == text,
        "demo round-trip exact, diagnostics pinned");
  check(fi::diagnostic_count243(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State243 clean = clean_state();
  fi::State243 clean_round;
  check(fi::deserialize243(fi::serialize243(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State243 target = clean_state();
    const std::string before = fi::serialize243(target);
    const std::string error = fi::deserialize243(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize243(target) == before, what);
  };
  malformed(replaced(text, "weftforge-housing_construction243 1",
                     "weftforge-housing_construction243 2"),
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
  malformed(replaced(text, "facility_kind=housing_construction_bureau",
                     "facility_kind=skyway"),
            "Malformed:facility_kind",
            "bad facility kind refused");
  malformed(replaced(text, "kind=housing_kiosk", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "channel_class=permit_container", "channel_class=ice"),
            "Malformed:link_channel_class",
            "bad channel_class refused");
  malformed(replaced(text, "name=north_housing_construction_bureau",
                     "name=north%2final"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_housing_construction_bureau",
                     "name=north resource-admin"),
            "Malformed:facility_shape",
            "unescaped workload refused");
  malformed(replaced(text, "id=north_housing_construction_bureau",
                     "id=north..resource-admin"),
            "FacilityIdInvalid", "invalid facility id refused");
  malformed(replaced(text, "from_node=housing_kiosk_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "assigned_inspectors_milli_units=2000000",
                     "assigned_inspectors_milli_units=02000000"),
            "Malformed:node_assigned_inspectors",
            "noncanonical assigned inspector refused");
  malformed(replaced(text, "construction_category=construction_quality_category", "construction_category=skyweed"),
            "Malformed:node_construction_category", "bad construction_category refused");
  malformed(replaced(text, "construction_stage_milli=3000",
                     "construction_stage_milli=03000"),
            "Malformed:node_construction_stage",
            "noncanonical construction stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize243(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame harness: the real
// draw_ecology with the housing_construction243 section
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

e65::EcologyPanel ecology_panel_fixture() {
  e65::EcologyPanel panel;
  e65::Species tree;
  tree.id = "canopy_tree";
  check(e65::add_species(&panel, tree).empty(),
        "frame ecology65 add tree");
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

struct Frame243 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame243(Frame243& frame, UiContext& ui,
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

  Frame243 frame;
  frame.panel = ecology_panel_fixture();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State243& facility = frame.state.housing_construction243;
  check(fi::load_demo243(&facility).empty(),
        "frame load authored demo");
  facility.last_status =
      "loaded authored demo (11 facility rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or processed)";
  facility.last_error =
      "HousingConstruction243ParameterOutOfRange:entity=link:"
      "subject=broken_main:"
      "field=inbound_resource:length_milli_km:"
      "link=inbound_resource:length_milli_km=0:"
      "range=1..10000000";
  render_frame243(frame, ui, width, height);
  const fi::Probe243& probe =
      frame.result.housing_construction243_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.facility_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_construction_demand_milli_units ==
                380000000 &&
            probe.mean_daily_construction_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.inspection_bank_count == 10 &&
            probe.mean_construction_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.facility_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "housing_construction243 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_housing_construction_scheduling=NOT_DONE") &&
            contains(probe.footer,
                     "runtime_urban_construction_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame243(frame, ui, width, height);
  render_frame243(frame, ui, width, height);
  render_frame243(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("housing_construction243_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first243(&facility, nullptr).empty(),
          "frame heal step");
  facility.last_error.clear();
  facility.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, availability share clamped into the "
      "construction_permit_station window, resource outbound rebalanced "
      "to resource inbound minus resource losses, dangling "
      "property_service_route repointed at the housing_kiosk node, "
      "placeholder connector link authored between "
      "components, duplicate facility dropped; runtime "
      "housing-construction scheduling NOT_DONE, runtime "
      "construction simulation NOT_DONE)";
  render_frame243(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.facility_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_construction_demand_milli_units ==
                380000000 &&
            probe.mean_daily_construction_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.facility_rows[1].facility_id == "district_quality_inspection_station" &&
            probe.facility_rows[1].kind == "quality_inspection_station" &&
            probe.facility_rows[1].status == "ok" &&
            probe.link_rows[0].facility_id ==
                "north_housing_construction_bureau" &&
            probe.link_rows[0].link_id ==
                "inbound_resource" &&
            probe.link_rows[0].kind == "construction_dispatch_route" &&
            probe.node_rows[4].construction_category == "construction_quality_category",
        "healed housing_construction243 stands in frame, rows read");
  (void)capture("housing_construction243_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult243 null_section =
      fi::render_section243(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "housing_construction243 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance243-20270102";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_construction_category_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor243 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
