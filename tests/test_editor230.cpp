// Two-hundred-thirtieth cut B group: editor
// ocean / fishery-administration data layer
// (editor_ocean230.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the enwindow157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section and the police182 police section, the tourism183 tourism section, the retail185 retail section, the food186 food section, the hotel187 hotel section, the office188 office section and the residential189 residential section and the factory190 factory section and the powerplant191 powerplant section and the recycling192 recycling section and the park193 park section, the cemetery194 cemetery section, the worship195 worship section and the theatre196 theatre section and the library197 library section and the museum198 museum section, the zoo199 zoo section and the amusement200 amusement section and the cinema201 cinema section and the fitness202 fitness section and the beauty203 beauty section and the pet204 pet section and the autorepair205 auto-repair section and the fuelstation206 section and the parking207 section and the transit209 section, the taxi210 section, the courier211 section, the bank212 section, the civic213 section and the court214 section, the prison216 section, the insurance217 section and the telecom218 section and the media219 section and the datacenter220 section and the ecommerce221 section and the freight222 section and the coldchain223 section and the customs224 section and the quality225 section, the meteorology226 section and the seismic227 section and the hydrology228 section and the forestry229 section; no new panel exists in the
// registry and the facility network
// definitions sit beside what they carry).
// Checks:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - facility definitions (id, name, kind
//     sea_surveillance_station/fishing_port_supervision_station/fishery_administration_station/
//     ocean_center/search_rescue_coordination_station/
//     marine_reserve_station/island_station/ocean_observation_station,
//     service-span / site-area /
//     patrol-power / daily-patrol-demand /
//     daily-patrol-capacity / resource-inbound /
//     resource-outbound / resource-losses /
//     availability-share / temperature parameters
//     with stated legal domains, facility-kind
//     agreement, exact inbound-outbound-losses resource
//     conservation), node tables (duty_office/
//     harbour_gate/command_bench/reserve_staging_yard/sealed_gear_lane/
//     supply_kiosk/patrol_bank/sea_bank kinds,
//     milli coordinates, patrol_readiness_share, signed
//     net resource transfer sign rules, sea_bank assigned-officer
//     / officer-capacity constraints, authored sea_category
//     definitions with patrol stage / scheduling need
//     / officer need / temperature window) and
//     ocean/fishery-administration link tables (ocean_route/
//     patrol_route/sea_connector/harbour_road/backup_patrol_route/
//     supply_route kinds, patrol_vessel/crew_boat/
//     gear_container/supply_access/heavy_ocean_dispatch/sea_telemetry
//     channel_classes, from/to nodes, length / leg-count
//     / crew-capacity / service-radius /
//     scheduling-loss-share / scheduling-transfer / scheduling-capacity /
//     scheduling_loss, scheduling-loss agreement) as component /
//     connectivity / resource pure functions withheld
//     by name;
//   - named diagnostics (duplicate facility id,
//     empty name, parameter out of range,
//     facility-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     scheduling-loss conflict, resource imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, congestion risk,
//     officer_saturation, temperature conflict) healed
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
//     draw_ecology with the ocean230 section
//     inside) CPU-rasterized to PNG harness:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no supply
// physical location appears in evidence.
// Honest gaps: runtime marine-surveillance/fishery scheduling
// NOT_DONE, runtime sea-area simulation NOT_DONE,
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
//   tests/test_editor230.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance230-20261231).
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
#include "weftforge/editor/editor_ocean230.h"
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

namespace fi = wf::editor::ocean230;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic230* diag_of(
    const std::vector<fi::Diagnostic230>& diagnostics,
    fi::DiagnosticKind230 kind, const char* subject) {
  for (const fi::Diagnostic230& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean sea_surveillance_station facility: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Facility230 clean_facility(const char* id) {
  fi::Facility230 facility = fi::make_facility230(
      id, id, fi::FacilityKind230::SeaSurveillanceStation, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  facility.nodes.push_back(fi::make_node230(
      "supply_kiosk_node", "SupplyKiosk", fi::NodeKind230::SupplyKiosk,
      -12000000, 0, 10000, 5000000, 4000000));
  facility.nodes.push_back(fi::make_node230(
      "sealed_gear_lane_node", "SealedGearLane", fi::NodeKind230::SealedGearLane,
      -4000000, 0, 10000, 6000000, 0));
  facility.nodes.push_back(fi::make_node230(
      "command_bench_node", "CommandBench",
      fi::NodeKind230::CommandBench, 0, 0, 10000, 4000000, 0));
  facility.nodes.push_back(fi::make_node230(
      "patrol_bank", "PatrolBank", fi::NodeKind230::PatrolBank, 6000000,
      0, 350000, 3000000, -2500000));
  facility.nodes.push_back(fi::make_node230(
      "sea_bank_node", "SeaBank", fi::NodeKind230::SeaBank,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  facility.nodes.push_back(fi::make_node230(
      "harbour_gate_node", "HarbourGate", fi::NodeKind230::HarbourGate,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&facility](const char* link_id,
                            fi::LinkKind230 kind,
                            fi::ChannelClass230 channel_class,
                            const char* from, const char* to,
                            std::int64_t length) {
    facility.links.push_back(fi::make_link230(
        link_id, link_id, kind, channel_class, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_resource", fi::LinkKind230::OceanRoute,
       fi::ChannelClass230::PatrolVessel, "supply_kiosk_node", "sealed_gear_lane_node", 12000);
  link("harbour_road", fi::LinkKind230::HarbourRoad,
       fi::ChannelClass230::CrewBoat, "sealed_gear_lane_node", "command_bench_node", 2000);
  link("patrol_bank_feed", fi::LinkKind230::PatrolRoute,
       fi::ChannelClass230::PatrolVessel, "command_bench_node", "patrol_bank", 5000);
  link("sea_bank_tie", fi::LinkKind230::SeaConnector,
       fi::ChannelClass230::GearContainer, "sealed_gear_lane_node", "sea_bank_node", 3000);
  link("harbour_gate_supply_route", fi::LinkKind230::SupplyRoute,
       fi::ChannelClass230::PatrolVessel, "patrol_bank", "harbour_gate_node", 1000);
  return facility;
}

// A clean two-facility state.
fi::State230 clean_state() {
  fi::State230 state;
  state.facilities.push_back(clean_facility("coastal_sea_surveillance_station"));
  state.facilities.push_back(clean_facility("ring_sea_surveillance_station"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeMarineSurveillanceFisherySchedulingDone &&
            !fi::kRuntimeSeaAreaSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredFacilityOnly &&
            fi::kAppPanelCount230 == 68 &&
            fi::kI18nEntryCount230 == 114 &&
            fi::kCjkMergeCount230 == 359 &&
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
  check(contains(fi::refuse_runtime_marine_surveillance_fishery_scheduling230(),
                 "RuntimeMarineSurveillanceFisherySchedulingRefused") &&
            contains(fi::refuse_runtime_marine_surveillance_fishery_scheduling230(),
                     "NOT_DONE") &&
            contains(fi::refuse_runtime_sea_area_simulation230(),
                     "RuntimeTransferSimulationRefused") &&
            contains(fi::refuse_runtime_sea_area_simulation230(),
                     "NOT_DONE") &&
            contains(fi::refuse_persistence230(),
                     "PersistenceRefused") &&
            contains(fi::refuse_real_window230(),
                     "RealWindowRefused") &&
            contains(fi::refuse_real_window230(),
                     "NOT_VERIFIED"),
        "honest-gap refusals named");

  const fi::State230 demo = fi::make_demo_state230();
  check(fi::validate_state230(demo).empty(),
        "demo structurally valid");
  const fi::Summary230 summary = fi::summary230(demo);
  check(summary.facility_count == 11 &&
            summary.distinct_facility_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_patrol_demand_milli_units == 380000000 &&
            summary.mean_daily_patrol_demand_milli_units == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_resource_inbound_milli_units_day ==
                442000000 &&
            summary.total_resource_outbound_milli_units_day ==
                380000000 &&
            summary.total_resource_losses_milli_units_day == 52000000 &&
            summary.total_assigned_officers_milli_units == 20000000 &&
            summary.total_officer_capacity_milli_units ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_facility_count == 6 &&
            summary.patrol_bank_count == 10 &&
            summary.mean_patrol_stage_milli == 3000 &&
            summary.total_scheduling_need_milli_units_day == 100000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.facility_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic230> diagnostics =
      fi::diagnostics230(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind230::ParameterOutOfRange,
                "broken_main") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind230::FacilityKindConflict,
                    "categoryless_island_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind230::ResourceImbalance,
                    "imbalanced_sea_surveillance_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind230::DanglingNode,
                    "dangling_sea_surveillance_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind230::DisconnectedComponent,
                    "disconnected_sea_surveillance_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind230::DuplicateFacilityId,
                    "north_ocean_center") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe230(demo), "registry=68") &&
            contains(fi::describe230(demo),
                     "runtime_marine_surveillance_fishery_scheduling=NOT_DONE") &&
            contains(fi::describe230(demo),
                     "runtime_sea_area_simulation=NOT_DONE") &&
            contains(fi::describe230(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe230(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State230 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first230(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count230(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary230 healed_summary = fi::summary230(healed);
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
  check(contains(fi::heal_first230(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first230(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State230 clean = clean_state();
  check(fi::diagnostic_count230(clean) == 0,
        "clean state no diagnostics");
  const fi::FacilityEvaluation230 evaluation =
      fi::evaluate_facility230(clean, "coastal_sea_surveillance_station");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.scheduling_count == 0 &&
            evaluation.supply_kiosk_count == 1 &&
            evaluation.patrol_bank_count == 1 &&
            evaluation.sea_bank_count == 1 &&
            evaluation.total_net_resource_transfer_milli_units_day == 1000000 &&
            evaluation.total_assigned_officers_milli_units ==
                2000000 &&
            evaluation.total_officer_capacity_milli_units ==
                4000000 &&
            evaluation.officer_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_channel_class_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_scheduling_transfer_milli_units_day == 5000000 &&
            evaluation.total_link_scheduling_capacity_milli_units_day ==
                10000000 &&
            evaluation.mean_service_radius_milli_km == 10000 &&
            evaluation.mean_leg_count_milli == 2000 &&
            evaluation.resource_residual_milli_units_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_patrol_stage_milli == 3000 &&
            evaluation.total_scheduling_need_milli_units_day ==
                10000 &&
            evaluation.mean_officer_need_milli_units_day ==
                8000,
        "clean evaluation known values");
  const fi::Facility230& facility = clean.facilities[0];
  check(fi::node_degree230(facility, "sealed_gear_lane_node") == 3 &&
            fi::node_degree230(facility, "harbour_gate_node") == 1 &&
            fi::node_degree230(facility, "ghost_node") == 0 &&
            fi::component_count230(facility) == 1 &&
            fi::link_kind_count230(facility,
                                   fi::LinkKind230::PatrolRoute) ==
                1 &&
            fi::node_kind_count230(facility,
                                  fi::NodeKind230::SeaBank) ==
                1,
        "degree and kind counts");
  check(fi::expected_scheduling_loss230(facility.links[0]) == 20000,
        "expected scheduling_loss duty_office times scheduling-loss share");

  const fi::State230 demo = fi::make_demo_state230();
  const fi::FacilityEvaluation230 north =
      fi::evaluate_facility230(demo, "north_ocean_center");
  check(north.withheld &&
            contains(north.status, "DuplicateFacilityId") &&
            north.connectivity_permille == 820,
        "duplicate facility evaluation withheld by name");
  const fi::FacilityEvaluation230 split = fi::evaluate_facility230(
      demo, "disconnected_sea_surveillance_station");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::FacilityEvaluation230 dc =
      fi::evaluate_facility230(demo, "marine_reserve_station_site");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.officer_fill_permille == 500,
        "marine_reserve_station evaluation clean known values");
  const fi::FacilityEvaluation230 unknown =
      fi::evaluate_facility230(demo, "no_such_facility");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownFacility"),
        "unknown facility withheld by name");
  const std::vector<fi::FacilityRow230> rows =
      fi::facility_rows230(demo);
  check(rows.size() == 11 &&
            rows[0].facility_id == "north_ocean_center" &&
            rows[0].kind == "ocean_center" &&
            rows[10].status == "DuplicateFacilityId",
        "facility rows read");
  const std::vector<fi::LinkRow230> link_rows =
      fi::link_rows230(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_resource" &&
            link_rows[0].from_node == "supply_kiosk_node",
        "link rows read");
  const std::vector<fi::NodeRow230> node_rows =
      fi::node_rows230(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].facility_id == "north_ocean_center" &&
            node_rows[4].node_id == "sea_bank_node" &&
            node_rows[4].kind == "sea_bank" &&
            node_rows[4].sea_category == "sea_patrol" &&
            node_rows[4].patrol_stage_milli == 3000 &&
            node_rows[4].patrol_readiness_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok" &&
            node_rows[3].node_id == "patrol_bank" &&
            node_rows[3].kind == "patrol_bank" &&
            node_rows[3].sea_category == "sea_patrol" &&
            node_rows[3].patrol_stage_milli == 3000,
        "node rows read, sea_bank/patrol_bank author ocean category");
  // An empty name does not withhold a figure.
  fi::State230 unnamed = clean_state();
  unnamed.facilities[0].name = "";
  const fi::FacilityEvaluation230 unnamed_eval =
      fi::evaluate_facility230(unnamed, "coastal_sea_surveillance_station");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count230(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State230 state,
                 fi::DiagnosticKind230 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count230(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic230& diagnostic :
       fi::diagnostics230(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first230(&state, &link).empty(), what);
  check(fi::diagnostic_count230(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name230(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind230;
  {
    fi::State230 state = clean_state();
    state.facilities.push_back(state.facilities[0]);
    expect_heal(state, Kind::DuplicateFacilityId,
                "duplicate facility id named and healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].name = "  ";
    expect_heal(state, Kind::EmptyFacilityName,
                "empty facility name named and healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].patrol_power_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "facility patrol power out of range named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[0].patrol_readiness_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node patrol_readiness_share out of range named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind230::IslandStation;
    state.facilities[0].availability_share_milli_permille = 0;
    expect_heal(state, Kind::FacilityKindConflict,
                "island_station availability window named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind230::MarineReserveStation;
    state.facilities[0].patrol_power_milli_kw = 50000;
    expect_heal(state, Kind::FacilityKindConflict,
                "marine_reserve_station service-span window named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes.push_back(state.facilities[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links.push_back(state.facilities[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State230 state = clean_state();
    fi::Link230 copy = state.facilities[0].links[0];
    copy.id = "inbound_resource_copy";
    state.facilities[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind230::OceanCenter;
    state.facilities[0].service_span_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "patrol_route/rating in ocean named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].channel_class =
        fi::ChannelClass230::HeavyOceanDispatch;
    expect_heal(state, Kind::TopologyConflict,
                "heavy_ocean_dispatch outside marine_reserve_station/island_station/ocean_observation_station named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind230::FishingPortSupervisionStation;
    state.facilities[0].site_area_milli_m2 = 100000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "fishing_port_supervision_station service radius cap named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind230::FisheryAdministrationStation;
    state.facilities[0].availability_share_milli_permille = 300000;
    state.facilities[0].site_area_milli_m2 = 50000;
    state.facilities[0].patrol_power_milli_kw = 100000;
    state.facilities[0].temperature_milli_c = 5000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "fishery_administration_station rating cap named/healed");
  }
  {
    fi::State230 state = clean_state();
    for (fi::Link230& link : state.facilities[0].links)
      link.channel_class = fi::ChannelClass230::HeavyOceanDispatch;
    state.facilities[0].kind = fi::FacilityKind230::MarineReserveStation;
    state.facilities[0].patrol_power_milli_kw = 0;
    state.facilities[0].service_span_milli_km = 100000;
    for (fi::Link230& link : state.facilities[0].links) {
      link.service_radius_milli_km = 100000;
      link.scheduling_loss_share_milli_permille = 50000;
      link.scheduling_loss_milli_units_day = 50000;
    }
    state.facilities[0].links[2].kind = fi::LinkKind230::OceanRoute;
    expect_heal(state, Kind::TopologyConflict,
                "marine_reserve_station scheduling-loss share cap named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].leg_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[1].to_node = "sealed_gear_lane_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].service_radius_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under service span named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[1].to_node = "patrol_bank";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[4].kind = fi::LinkKind230::BackupPatrolRoute;
    expect_heal(state, Kind::TopologyConflict,
                "backup_patrol_route without reserve_staging_yard/sealed_gear_lane "
                "named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link230(
        "meter_tie", "meter_tie", fi::LinkKind230::SeaConnector,
        fi::ChannelClass230::PatrolVessel, "sealed_gear_lane_node", "harbour_gate_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node230(
        "scheduling_node", "DutyOffice node",
        fi::NodeKind230::DutyOffice, 0, 3000000, 10000, 1000000,
        0));
    state.facilities[0].links.push_back(fi::make_link230(
        "scheduling_tie", "scheduling_tie", fi::LinkKind230::SeaConnector,
        fi::ChannelClass230::PatrolVessel, "sealed_gear_lane_node", "scheduling_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "duty_office degree below two named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[0].net_resource_transfer_milli_units_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "supply_kiosk negative net resource transfer named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[3].net_resource_transfer_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "patrol_bank positive net resource transfer named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[1].net_resource_transfer_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net resource transfer named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[3].assigned_officers_milli_units = 1000000;
    state.facilities[0].nodes[3].officer_capacity_milli_units =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "assigned officer on workload node named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].assigned_officers_milli_units = 0;
    state.facilities[0].nodes[4].officer_capacity_milli_units = 0;
    expect_heal(state, Kind::TopologyConflict,
                "sea_bank net resource transfer without sea_bank capacity "
                "named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[0].net_resource_transfer_milli_units_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net resource transfer over scheduling capacity named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].assigned_officers_milli_units = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over sea_bank capacity named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].scheduling_loss_milli_units_day = 900000;
    expect_heal(state, Kind::SchedulingLossConflict,
                "scheduling_loss disagreement named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].resource_inbound_milli_units_day = 90000000;
    expect_heal(state, Kind::ResourceImbalance,
                "resource imbalance named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link230(
        "ghost_supply_route", "ghost_supply_route", fi::LinkKind230::SupplyRoute,
        fi::ChannelClass230::PatrolVessel, "sealed_gear_lane_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node230(
        "spare_node", "Spare node", fi::NodeKind230::ReserveStagingYard, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[3].from_node = "patrol_bank";
    state.facilities[0].links[3].to_node = "sea_bank_node";
    state.facilities[0].links[4].from_node = "sea_bank_node";
    state.facilities[0].links[4].to_node = "harbour_gate_node";
    state.facilities[0].links.erase(state.facilities[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "facility rows over capacity named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.max_nodes_per_facility = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.max_links_per_facility = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.max_total_length_per_facility = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].daily_patrol_demand_milli_units = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State230 state = clean_state();
    state.facilities[0].links[0].scheduling_transfer_milli_units_day = 3000000;
    state.facilities[0].links[0].scheduling_loss_milli_units_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link resource transfer over capacity named/healed");
  }
  // SeaBank filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].net_resource_transfer_milli_units_day = 500000;
    check(fi::diagnostic_count230(state) == 0,
          "sea_bank release authored clean");
    state.facilities[0].nodes[4].net_resource_transfer_milli_units_day = -500000;
    check(fi::diagnostic_count230(state) == 0,
          "sea_bank fill authored clean");
  }
}


void test_sea_category_definitions() {
  using Kind = fi::DiagnosticKind230;
  // Low-grade: patrol readiness share under twenty milli
  // permille per milli units/day of scheduling need.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].patrol_readiness_share_milli_permille =
        50000;
    expect_heal(state, Kind::CongestionRisk,
                "congestion risk named/healed");
  }
  // OfficerSaturationRisk: assigned officer over 900 permille of
  // officer capacity on a
  // non-rescue_response sea_category in a non-marine_reserve_station facility.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].assigned_officers_milli_units =
        3800000;
    expect_heal(state, Kind::OfficerSaturationRisk,
                "officer_saturation named/healed");
  }
  // RescueResponse is exempt from officer_saturation.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].sea_category = fi::SeaCategory230::RescueResponse;
    state.facilities[0].nodes[4].assigned_officers_milli_units =
        3800000;
    check(fi::diagnostic_count230(state) == 0,
          "rescue_response officer_saturation exempt authored clean");
  }
  // MarineReserveStation facilities are exempt from officer_saturation.
  {
    fi::State230 state;
    state.facilities.push_back(
        fi::make_demo_state230().facilities[4]);
    state.facilities[0].nodes[4].assigned_officers_milli_units =
        3800000;
    check(fi::diagnostic_count230(state) == 0,
          "marine_reserve_station officer_saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // sea-category window.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].temp_min_milli_c = 40000;
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // SeaCategory definition must match the node kind:
  // empty sea_category on an patrol_bank (only
  // sea_bank / patrol_bank author a ocean category).
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[3].sea_category = fi::SeaCategory230::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty patrol_bank named/healed");
  }
  // Non-empty sea_category on a passive node.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[1].sea_category = fi::SeaCategory230::HabitatRestoration;
    state.facilities[0].nodes[1].patrol_stage_milli = 2000;
    state.facilities[0].nodes[1].scheduling_need_milli_units_day = 4000;
    state.facilities[0].nodes[1].officer_need_milli_units_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "sea_category on passive node named/healed");
  }
  // Congestion stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].patrol_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "patrol stage out of range named/healed");
  }
  // Transactional sea_category edits: a set_node that
  // would author congestion is refused whole.
  {
    fi::State230 state = clean_state();
    const std::string before = fi::serialize230(state);
    fi::Node230 dry = *state.facilities[0].find_node("sea_bank_node");
    dry.patrol_readiness_share_milli_permille = 10000;
    check(contains(fi::set_node230(&state, "coastal_sea_surveillance_station",
                                   dry),
                   "CongestionRisk"),
          "congestion edit refused by name");
    check(fi::serialize230(state) == before,
          "refused congestion edit byte-identical");
    // A different ocean category authored atomically is
    // accepted (habitat_restoration, finishing, warmer window).
    fi::Node230 habitat_restoration =
        *state.facilities[0].find_node("sea_bank_node");
    habitat_restoration.sea_category = fi::SeaCategory230::HabitatRestoration;
    habitat_restoration.patrol_stage_milli = 4000;
    habitat_restoration.scheduling_need_milli_units_day = 6000;
    habitat_restoration.officer_need_milli_units_day = 9000;
    habitat_restoration.temp_min_milli_c = 10000;
    habitat_restoration.temp_max_milli_c = 35000;
    check(fi::set_node230(&state, "coastal_sea_surveillance_station", habitat_restoration)
              .empty(),
          "atomic sea-category definition edit accepted");
    const fi::FacilityEvaluation230 evaluation =
        fi::evaluate_facility230(state, "coastal_sea_surveillance_station");
    check(!evaluation.withheld &&
              evaluation.mean_patrol_stage_milli == 3500 &&
              evaluation.total_scheduling_need_milli_units_day ==
                  11000 &&
              evaluation.mean_officer_need_milli_units_day ==
                  8500,
          "sea_product sea_category follows authored sea_category");
    // Facility ambient outside the habitat_restoration window is
    // refused whole.
    const std::string before_params =
        fi::serialize230(state);
    const std::string error = fi::set_facility_params230(
        &state, "coastal_sea_surveillance_station", fi::FacilityKind230::SeaSurveillanceStation,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside sea-category window refused by name");
    check(fi::serialize230(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under congestion: the facility
  // figure is not guessed.
  {
    fi::State230 state = clean_state();
    state.facilities[0].nodes[4].patrol_readiness_share_milli_permille =
        10000;
    const fi::FacilityEvaluation230 evaluation =
        fi::evaluate_facility230(state, "coastal_sea_surveillance_station");
    check(evaluation.withheld &&
              contains(evaluation.status, "CongestionRisk"),
          "congestion evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State230 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize230(state) == before, what);
  };

  check(fi::add_facility230(&state, clean_facility("extra_facility"))
            .empty() &&
            state.facilities.size() == 3,
        "add facility");
  {
    const std::string before = fi::serialize230(state);
    const std::string error =
        fi::add_facility230(&state, clean_facility("extra_facility"));
    check(contains(error, "DuplicateFacilityId"),
          "add duplicate facility refused by name");
    unchanged(before, "refused add facility byte-identical");
  }
  check(fi::rename_facility_id230(&state, "extra_facility",
                              "renamed_facility")
                .empty() &&
            state.find_facility("renamed_facility") != nullptr,
        "rename facility id");
  check(fi::set_facility_name230(&state, "renamed_facility",
                             "Renamed Facility")
            .empty(),
        "set facility name");
  {
    const std::string before = fi::serialize230(state);
    check(contains(fi::set_facility_name230(&state, "renamed_facility",
                                        ""),
                   "EmptyFacilityName"),
          "empty facility name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic facility kind + parameters: sea_surveillance_station to
  // island_station in one edit, no intermediate conflict.
  check(fi::set_facility_params230(
            &state, "renamed_facility", fi::FacilityKind230::IslandStation,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set facility params atomically");
  {
    const std::string before = fi::serialize230(state);
    // OceanCenter pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_facility_params230(
        &state, "renamed_facility", fi::FacilityKind230::OceanCenter,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_facility_params230(
        &state, "renamed_facility", fi::FacilityKind230::IslandStation,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "ResourceImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_facility230(&state, "no_such_facility"),
                 "FacilityUnknown"),
        "remove unknown facility refused by name");
  check(fi::remove_facility230(&state, "renamed_facility").empty() &&
            state.facilities.size() == 2,
        "remove facility");

  // Node edits.
  check(fi::add_node230(&state, "coastal_sea_surveillance_station",
                       fi::make_node230(
                           "spare_reserve_staging_yard", "Spare overtransfer workload",
                           fi::NodeKind230::ReserveStagingYard, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize230(state);
    fi::Node230 bad = *state.facilities[0].find_node("supply_kiosk_node");
    bad.net_resource_transfer_milli_units_day = -1000000;
    check(contains(fi::set_node230(&state, "coastal_sea_surveillance_station",
                                  bad),
                   "TopologyConflict"),
          "supply_kiosk negative net resource transfer edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node230 over = *state.facilities[0].find_node("sea_bank_node");
    over.assigned_officers_milli_units = 9000000;
    check(contains(fi::set_node230(&state, "coastal_sea_surveillance_station",
                                  over),
                   "CapacityExceeded"),
          "stored over sea_bank capacity edit refused");
    unchanged(before, "refused sea_bank edit byte-identical");
  }
  {
    fi::Node230 venue = *state.facilities[0].find_node("sea_bank_node");
    venue.net_resource_transfer_milli_units_day = 500000;  // release
    check(fi::set_node230(&state, "coastal_sea_surveillance_station", venue)
              .empty(),
          "sea_bank release edit accepted");
    venue.net_resource_transfer_milli_units_day = -500000;  // fill again
    check(fi::set_node230(&state, "coastal_sea_surveillance_station", venue)
              .empty(),
          "sea_bank fill edit accepted");
  }
  check(fi::rename_node_id230(&state, "coastal_sea_surveillance_station",
                             "harbour_gate_node", "meter_main")
                .empty() &&
            state.facilities[0].find_node("meter_main") != nullptr &&
            state.facilities[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node230(&state, "coastal_sea_surveillance_station",
                                   "sealed_gear_lane_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id230(&state,
                                      "coastal_sea_surveillance_station",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize230(state);
    fi::Link230 bad = *state.facilities[0].find_link("inbound_resource");
    bad.service_radius_milli_km = 400;
    check(contains(fi::set_link230(&state, "coastal_sea_surveillance_station",
                                   bad),
                   "TopologyConflict"),
          "rating under service span edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link230 lossy = *state.facilities[0].find_link("inbound_resource");
    lossy.scheduling_loss_milli_units_day = 900000;
    check(contains(fi::set_link230(&state, "coastal_sea_surveillance_station",
                                   lossy),
                   "SchedulingLossConflict"),
          "scheduling_loss disagreement edit refused");
    unchanged(before, "refused scheduling_loss edit byte-identical");
  }
  check(fi::add_link230(&state, "coastal_sea_surveillance_station",
                        fi::make_link230(
                            "center_harbour_road", "center_harbour_road",
                            fi::LinkKind230::SeaConnector,
                            fi::ChannelClass230::SupplyAccess, "sealed_gear_lane_node",
                            "command_bench_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id230(&state, "coastal_sea_surveillance_station",
                              "center_harbour_road", "center_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link230(&state, "coastal_sea_surveillance_station",
                         "inbound_resource", "center_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link230(&state, "coastal_sea_surveillance_station",
                           "center_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link230(&state,
                                    "coastal_sea_surveillance_station",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity230(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize230(state);
    check(contains(fi::set_capacity230(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits230(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits230(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State230 demo;
  check(fi::load_demo230(&demo).empty() &&
            fi::diagnostic_count230(demo) == 6,
        "load demo");
  check(fi::set_facility_name230(&demo, "coastal_sea_surveillance_station",
                             "City Casual OceanCenter Facility")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear230(&demo).empty() && demo.facilities.empty(),
        "clear");
  check(contains(fi::add_facility230(nullptr, clean_facility("x_facility")),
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
  const fi::State230 demo = fi::make_demo_state230();
  const std::string text = fi::serialize230(demo);
  fi::State230 round;
  check(fi::deserialize230(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize230(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count230(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State230 clean = clean_state();
  fi::State230 clean_round;
  check(fi::deserialize230(fi::serialize230(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State230 target = clean_state();
    const std::string before = fi::serialize230(target);
    const std::string error = fi::deserialize230(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize230(target) == before, what);
  };
  malformed(replaced(text, "weftforge-ocean230 1",
                     "weftforge-ocean230 2"),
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
  malformed(replaced(text, "facility_kind=ocean_center",
                     "facility_kind=skyway"),
            "Malformed:facility_kind",
            "bad facility kind refused");
  malformed(replaced(text, "kind=supply_kiosk", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "channel_class=gear_container", "channel_class=ice"),
            "Malformed:link_channel_class",
            "bad channel_class refused");
  malformed(replaced(text, "name=north_ocean_center",
                     "name=north%2final"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_ocean_center",
                     "name=north ocean"),
            "Malformed:facility_shape",
            "unescaped workload refused");
  malformed(replaced(text, "id=north_ocean_center",
                     "id=north..ocean"),
            "FacilityIdInvalid", "invalid facility id refused");
  malformed(replaced(text, "from_node=supply_kiosk_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "assigned_officers_milli_units=2000000",
                     "assigned_officers_milli_units=02000000"),
            "Malformed:node_assigned_officers",
            "noncanonical assigned officer refused");
  malformed(replaced(text, "sea_category=sea_patrol", "sea_category=skyweed"),
            "Malformed:node_sea_category", "bad sea_category refused");
  malformed(replaced(text, "patrol_stage_milli=3000",
                     "patrol_stage_milli=03000"),
            "Malformed:node_patrol_stage",
            "noncanonical patrol stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize230(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame harness: the real
// draw_ecology with the ocean230 section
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

struct Frame230 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame230(Frame230& frame, UiContext& ui,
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

  Frame230 frame;
  frame.panel = ecology_panel_fixture();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State230& facility = frame.state.ocean230;
  check(fi::load_demo230(&facility).empty(),
        "frame load authored demo");
  facility.last_status =
      "loaded authored demo (11 facility rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or dispatched)";
  facility.last_error =
      "Ocean230ParameterOutOfRange:entity=link:"
      "subject=broken_main:"
      "field=inbound_resource:length_milli_km:"
      "link=inbound_resource:length_milli_km=0:"
      "range=1..10000000";
  render_frame230(frame, ui, width, height);
  const fi::Probe230& probe =
      frame.result.ocean230_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.facility_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_patrol_demand_milli_units ==
                380000000 &&
            probe.mean_daily_patrol_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.patrol_bank_count == 10 &&
            probe.mean_patrol_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.facility_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "ocean230 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_marine_surveillance_fishery_scheduling=NOT_DONE") &&
            contains(probe.footer,
                     "runtime_sea_area_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame230(frame, ui, width, height);
  render_frame230(frame, ui, width, height);
  render_frame230(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("ocean230_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first230(&facility, nullptr).empty(),
          "frame heal step");
  facility.last_error.clear();
  facility.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, availability share clamped into the "
      "island_station window, resource outbound rebalanced "
      "to resource inbound minus resource losses, dangling "
      "supply_route repointed at the supply_kiosk node, "
      "placeholder connector link authored between "
      "components, duplicate facility dropped; runtime "
      "marine-surveillance/fishery scheduling NOT_DONE, runtime "
      "sea-area simulation NOT_DONE)";
  render_frame230(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.facility_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_patrol_demand_milli_units ==
                380000000 &&
            probe.mean_daily_patrol_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.facility_rows[1].facility_id == "coastal_sea_surveillance_station" &&
            probe.facility_rows[1].kind == "sea_surveillance_station" &&
            probe.facility_rows[1].status == "ok" &&
            probe.link_rows[0].facility_id ==
                "north_ocean_center" &&
            probe.link_rows[0].link_id ==
                "inbound_resource" &&
            probe.link_rows[0].kind == "ocean_route" &&
            probe.node_rows[4].sea_category == "sea_patrol",
        "healed ocean230 stands in frame, rows read");
  (void)capture("ocean230_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult230 null_section =
      fi::render_section230(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "ocean230 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance230-20261231";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_sea_category_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor230 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
