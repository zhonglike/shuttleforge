// One-hundred-eighty-second cut B group: editor
// law enforcement / police upgrade data layer
// (editor_police182.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// the mining172 section, the logistics173
// warehouse section, the port174 shipping
// section and the airport176 airport section, the basestation177 base-station section and the waterworks178 waterworks section and the firerescue179 fire/rescue section and the hospital180 hospital section and the school181 school section; no new panel exists in the
// registry and the facility network
// definitions sit beside what they carry).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - facility definitions (id, name, kind
//     precinct/patrol_station/traffic_unit/k9_unit/
//     swat_base/community_post/dispatch_center/forensics_lab,
//     catchment-span / site-area /
//     patrol-power / daily-case-demand /
//     daily-case-capacity / resource-inbound /
//     resource-outbound / resource-losses /
//     availability-share / temperature parameters
//     with stated legal domains, facility-kind
//     agreement, exact inbound-outbound-losses case_class
//     conservation), node tables (dispatch/
//     patrol_post/holding/evidence_room/checkpoint/
//     armory/court_liaison/case_bank kinds,
//     milli coordinates, readiness_share, signed
//     net resource dispatch sign rules, case_bank stored-cases
//     / case-capacity constraints, authored case_class
//     definitions with case stage / dispatch need
//     / crew need / temperature window) and
//     route link tables (patrol_route/
//     escort_route/connector/response_route/supply_route/
//     liaison_route kinds, patrol_car/prisoner_transport/
//     equipment_van/mobile_command/community_unit/radio_channel
//     channel_classes, from/to nodes, length / leg-count
//     / crew-capacity / service-radius /
//     dispatch-loss-share / dispatch / dispatch-capacity /
//     dispatch_loss, dispatch_loss agreement) as component /
//     connectivity / resource pure functions withheld
//     by name;
//   - named diagnostics (duplicate facility id,
//     empty name, parameter out of range,
//     facility-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     dispatch-loss conflict, resource imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, congestion risk,
//     case_saturation, temperature conflict) healed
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
//     draw_ecology with the police182 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime patrol simulation
// NOT_DONE, dispatch simulation NOT_DONE,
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
//   tests/test_editor182.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance182-20261228).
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
#include "weftforge/editor/editor_police182.h"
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

namespace fi = wf::editor::police182;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic182* diag_of(
    const std::vector<fi::Diagnostic182>& diagnostics,
    fi::DiagnosticKind182 kind, const char* subject) {
  for (const fi::Diagnostic182& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean patrol_station facility: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Facility182 clean_facility(const char* id) {
  fi::Facility182 facility = fi::make_facility182(
      id, id, fi::FacilityKind182::PatrolStation, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  facility.nodes.push_back(fi::make_node182(
      "armory_node", "Armory", fi::NodeKind182::Armory,
      -12000000, 0, 10000, 5000000, 4000000));
  facility.nodes.push_back(fi::make_node182(
      "checkpoint_node", "Checkpoint", fi::NodeKind182::Checkpoint,
      -4000000, 0, 10000, 6000000, 0));
  facility.nodes.push_back(fi::make_node182(
      "holding_node", "Holding",
      fi::NodeKind182::Holding, 0, 0, 10000, 4000000, 0));
  facility.nodes.push_back(fi::make_node182(
      "court_liaison", "CourtLiaison", fi::NodeKind182::CourtLiaison, 6000000,
      0, 10000, 3000000, -2500000));
  facility.nodes.push_back(fi::make_node182(
      "case_bank_node", "CaseBank", fi::NodeKind182::CaseBank,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  facility.nodes.push_back(fi::make_node182(
      "patrol_post_node", "PatrolPost", fi::NodeKind182::PatrolPost,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&facility](const char* link_id,
                            fi::LinkKind182 kind,
                            fi::ChannelClass182 channel_class,
                            const char* from, const char* to,
                            std::int64_t length) {
    facility.links.push_back(fi::make_link182(
        link_id, link_id, kind, channel_class, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_raw", fi::LinkKind182::PatrolRoute,
       fi::ChannelClass182::PatrolCar, "armory_node", "checkpoint_node", 12000);
  link("response_route", fi::LinkKind182::ResponseRoute,
       fi::ChannelClass182::PrisonerTransport, "checkpoint_node", "holding_node", 2000);
  link("court_liaison_feed", fi::LinkKind182::EscortRoute,
       fi::ChannelClass182::PatrolCar, "holding_node", "court_liaison", 5000);
  link("case_bank_tie", fi::LinkKind182::Connector,
       fi::ChannelClass182::EquipmentVan, "checkpoint_node", "case_bank_node", 3000);
  link("patrol_post_liaison_route", fi::LinkKind182::LiaisonRoute,
       fi::ChannelClass182::PatrolCar, "court_liaison", "patrol_post_node", 1000);
  return facility;
}

// A clean two-facility state.
fi::State182 clean_state() {
  fi::State182 state;
  state.facilities.push_back(clean_facility("coastal_patrol_station"));
  state.facilities.push_back(clean_facility("ring_patrol_station"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimePatrolSimulationDone &&
            !fi::kDispatchSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredFacilityOnly &&
            fi::kAppPanelCount182 == 68 &&
            fi::kI18nEntryCount182 == 114 &&
            fi::kCjkMergeCount182 == 359 &&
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
  check(contains(fi::claim_runtime_patrol_simulation182(),
                 "RuntimePatrolSimulationRefused") &&
            contains(fi::claim_runtime_patrol_simulation182(),
                     "NOT_DONE") &&
            contains(fi::claim_dispatch_simulation182(),
                     "DispatchSimulationRefused") &&
            contains(fi::claim_dispatch_simulation182(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence182(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window182(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window182(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State182 demo = fi::make_demo_state182();
  check(fi::validate_state182(demo).empty(),
        "demo structurally valid");
  const fi::Summary182 summary = fi::summary182(demo);
  check(summary.facility_count == 11 &&
            summary.distinct_facility_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_case_demand_milli_units == 380000000 &&
            summary.mean_daily_case_demand_milli_units == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_resource_inbound_milli_units_day ==
                442000000 &&
            summary.total_resource_outbound_milli_units_day ==
                380000000 &&
            summary.total_resource_losses_milli_units_day == 52000000 &&
            summary.total_stored_cases_milli_units == 20000000 &&
            summary.total_case_capacity_milli_units ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_facility_count == 6 &&
            summary.court_liaison_count == 10 &&
            summary.mean_case_stage_milli == 3000 &&
            summary.total_dispatch_need_milli_units_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.facility_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic182> diagnostics =
      fi::diagnostics182(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind182::ParameterOutOfRange,
                "broken_main") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind182::FacilityKindConflict,
                    "windowless_traffic_unit") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind182::ResourceImbalance,
                    "imbalanced_patrol_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind182::DanglingNode,
                    "dangling_patrol_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind182::DisconnectedComponent,
                    "disconnected_patrol_station") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind182::DuplicateFacilityId,
                    "north_precinct") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe182(demo), "registry=68") &&
            contains(fi::describe182(demo),
                     "runtime_patrol_simulation=NOT_DONE") &&
            contains(fi::describe182(demo),
                     "dispatch_simulation=NOT_DONE") &&
            contains(fi::describe182(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe182(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State182 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first182(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count182(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary182 healed_summary = fi::summary182(healed);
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
  check(contains(fi::heal_first182(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first182(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State182 clean = clean_state();
  check(fi::diagnostic_count182(clean) == 0,
        "clean state no diagnostics");
  const fi::FacilityEvaluation182 evaluation =
      fi::evaluate_facility182(clean, "coastal_patrol_station");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.dispatch_count == 0 &&
            evaluation.armory_count == 1 &&
            evaluation.court_liaison_count == 1 &&
            evaluation.case_bank_count == 1 &&
            evaluation.total_net_resource_flow_milli_units_day == 1000000 &&
            evaluation.total_stored_cases_milli_units ==
                2000000 &&
            evaluation.total_case_capacity_milli_units ==
                4000000 &&
            evaluation.case_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_channel_class_count == 3 &&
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
            evaluation.mean_case_stage_milli == 3000 &&
            evaluation.total_dispatch_need_milli_units_day ==
                5000 &&
            evaluation.mean_crew_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Facility182& facility = clean.facilities[0];
  check(fi::node_degree182(facility, "checkpoint_node") == 3 &&
            fi::node_degree182(facility, "patrol_post_node") == 1 &&
            fi::node_degree182(facility, "ghost_node") == 0 &&
            fi::component_count182(facility) == 1 &&
            fi::link_kind_count182(facility,
                                   fi::LinkKind182::EscortRoute) ==
                1 &&
            fi::node_kind_count182(facility,
                                  fi::NodeKind182::CaseBank) ==
                1,
        "degree and kind counts");
  check(fi::expected_dispatch_loss182(facility.links[0]) == 20000,
        "expected dispatch_loss dispatch times dispatch_loss_dispatch_loss loss share");

  const fi::State182 demo = fi::make_demo_state182();
  const fi::FacilityEvaluation182 north =
      fi::evaluate_facility182(demo, "north_precinct");
  check(north.withheld &&
            contains(north.status, "DuplicateFacilityId") &&
            north.connectivity_permille == 820,
        "duplicate facility evaluation withheld by name");
  const fi::FacilityEvaluation182 split = fi::evaluate_facility182(
      demo, "disconnected_patrol_station");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::FacilityEvaluation182 dc =
      fi::evaluate_facility182(demo, "community_post_site");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.case_fill_permille == 500,
        "community_post evaluation clean known values");
  const fi::FacilityEvaluation182 unknown =
      fi::evaluate_facility182(demo, "no_such_facility");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownFacility"),
        "unknown facility withheld by name");
  const std::vector<fi::FacilityRow182> rows =
      fi::facility_rows182(demo);
  check(rows.size() == 11 &&
            rows[0].facility_id == "north_precinct" &&
            rows[0].kind == "precinct" &&
            rows[10].status == "DuplicateFacilityId",
        "facility rows read");
  const std::vector<fi::LinkRow182> link_rows =
      fi::link_rows182(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_raw" &&
            link_rows[0].from_node == "armory_node",
        "link rows read");
  const std::vector<fi::NodeRow182> node_rows =
      fi::node_rows182(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].facility_id == "north_precinct" &&
            node_rows[4].node_id == "case_bank_node" &&
            node_rows[4].kind == "case_bank" &&
            node_rows[4].case_class == "routine" &&
            node_rows[4].case_stage_milli == 3000 &&
            node_rows[4].readiness_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with case-class definition");
  // An empty name does not withhold a figure.
  fi::State182 unnamed = clean_state();
  unnamed.facilities[0].name = "";
  const fi::FacilityEvaluation182 unnamed_eval =
      fi::evaluate_facility182(unnamed, "coastal_patrol_station");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count182(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State182 state,
                 fi::DiagnosticKind182 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count182(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic182& diagnostic :
       fi::diagnostics182(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first182(&state, &link).empty(), what);
  check(fi::diagnostic_count182(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name182(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind182;
  {
    fi::State182 state = clean_state();
    state.facilities.push_back(state.facilities[0]);
    expect_heal(state, Kind::DuplicateFacilityId,
                "duplicate facility id named and healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].name = "  ";
    expect_heal(state, Kind::EmptyFacilityName,
                "empty facility name named and healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].operational_power_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "facility operational power out of range named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[0].readiness_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node readiness_share out of range named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind182::TrafficUnit;
    state.facilities[0].availability_share_milli_permille = 0;
    expect_heal(state, Kind::FacilityKindConflict,
                "traffic_unit availability window named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind182::CommunityPost;
    state.facilities[0].operational_power_milli_kw = 50000;
    expect_heal(state, Kind::FacilityKindConflict,
                "community_post nonzero operational power named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes.push_back(state.facilities[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links.push_back(state.facilities[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State182 state = clean_state();
    fi::Link182 copy = state.facilities[0].links[0];
    copy.id = "inbound_raw_copy";
    state.facilities[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind182::Precinct;
    state.facilities[0].catchment_span_milli_km = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "escort_route/rating in precinct named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].channel_class =
        fi::ChannelClass182::CommunityUnit;
    expect_heal(state, Kind::TopologyConflict,
                "community_unit outside community_post/traffic_unit/k9_unit named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind182::SwatBase;
    state.facilities[0].site_area_milli_m2 = 100000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "swat_base service radius cap named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].kind = fi::FacilityKind182::ForensicsLab;
    state.facilities[0].availability_share_milli_permille = 300000;
    state.facilities[0].site_area_milli_m2 = 50000;
    state.facilities[0].operational_power_milli_kw = 100000;
    state.facilities[0].temperature_milli_c = 5000;
    state.facilities[0].links[0].service_radius_milli_km = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "forensics_lab rating cap named/healed");
  }
  {
    fi::State182 state = clean_state();
    for (fi::Link182& link : state.facilities[0].links)
      link.channel_class = fi::ChannelClass182::CommunityUnit;
    state.facilities[0].kind = fi::FacilityKind182::CommunityPost;
    state.facilities[0].operational_power_milli_kw = 0;
    state.facilities[0].catchment_span_milli_km = 100000;
    for (fi::Link182& link : state.facilities[0].links) {
      link.service_radius_milli_km = 100000;
      link.dispatch_loss_share_milli_permille = 50000;
      link.dispatch_loss_milli_units_day = 50000;
    }
    state.facilities[0].links[2].kind = fi::LinkKind182::PatrolRoute;
    expect_heal(state, Kind::TopologyConflict,
                "community_post dispatch_loss_dispatch_loss loss share cap named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].leg_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[1].to_node = "checkpoint_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].service_radius_milli_km = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under catchment span named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[1].to_node = "court_liaison";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[4].kind = fi::LinkKind182::SupplyRoute;
    expect_heal(state, Kind::TopologyConflict,
                "supply_route without evidence_room/checkpoint "
                "named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link182(
        "meter_tie", "meter_tie", fi::LinkKind182::Connector,
        fi::ChannelClass182::PatrolCar, "checkpoint_node", "patrol_post_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node182(
        "dispatch_node", "Dispatch node",
        fi::NodeKind182::Dispatch, 0, 3000000, 10000, 1000000,
        0));
    state.facilities[0].links.push_back(fi::make_link182(
        "dispatch_tie", "dispatch_tie", fi::LinkKind182::Connector,
        fi::ChannelClass182::PatrolCar, "checkpoint_node", "dispatch_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "dispatch degree below two named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[0].net_resource_flow_milli_units_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "armory negative net resource dispatch named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[3].net_resource_flow_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "court_liaison positive net resource dispatch named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[1].net_resource_flow_milli_units_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net resource dispatch named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[3].stored_cases_milli_units = 1000000;
    state.facilities[0].nodes[3].case_capacity_milli_units =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored cases on case node named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].stored_cases_milli_units = 0;
    state.facilities[0].nodes[4].case_capacity_milli_units = 0;
    expect_heal(state, Kind::TopologyConflict,
                "case_bank net resource dispatch without case_bank capacity "
                "named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[0].net_resource_flow_milli_units_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net resource dispatch over dispatch capacity named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].stored_cases_milli_units = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over case_bank capacity named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].dispatch_loss_milli_units_day = 900000;
    expect_heal(state, Kind::DispatchLossConflict,
                "dispatch_loss disagreement named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].resource_inbound_milli_units_day = 90000000;
    expect_heal(state, Kind::ResourceImbalance,
                "resource imbalance named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links.push_back(fi::make_link182(
        "ghost_liaison_route", "ghost_liaison_route", fi::LinkKind182::LiaisonRoute,
        fi::ChannelClass182::PatrolCar, "checkpoint_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes.push_back(fi::make_node182(
        "spare_node", "Spare node", fi::NodeKind182::EvidenceRoom, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[3].from_node = "court_liaison";
    state.facilities[0].links[3].to_node = "case_bank_node";
    state.facilities[0].links[4].from_node = "case_bank_node";
    state.facilities[0].links[4].to_node = "patrol_post_node";
    state.facilities[0].links.erase(state.facilities[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "facility rows over capacity named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.max_nodes_per_facility = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.max_links_per_facility = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.max_total_length_per_facility = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].daily_case_demand_milli_units = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State182 state = clean_state();
    state.facilities[0].links[0].dispatch_flow_milli_units_day = 3000000;
    state.facilities[0].links[0].dispatch_loss_milli_units_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link resource dispatch over capacity named/healed");
  }
  // CaseBank filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].net_resource_flow_milli_units_day = 500000;
    check(fi::diagnostic_count182(state) == 0,
          "case_bank release authored clean");
    state.facilities[0].nodes[4].net_resource_flow_milli_units_day = -500000;
    check(fi::diagnostic_count182(state) == 0,
          "case_bank fill authored clean");
  }
}


void test_case_class_definitions() {
  using Kind = fi::DiagnosticKind182;
  // Low-grade: readiness_share share under twenty milli
  // permille per milli units/day of dispatch need.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].readiness_share_milli_permille =
        50000;
    expect_heal(state, Kind::CongestionRisk,
                "congestion risk named/healed");
  }
  // CaseSaturationRisk: readiness_share over 900000 on a
  // non-priority case_class in a non-forensics_lab facility.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].stored_cases_milli_units =
        3800000;
    expect_heal(state, Kind::CaseSaturationRisk,
                "case_saturation named/healed");
  }
  // Priority is exempt from case_saturation.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].case_class = fi::CaseClass182::Priority;
    state.facilities[0].nodes[4].stored_cases_milli_units =
        3800000;
    check(fi::diagnostic_count182(state) == 0,
          "priority case_saturation exempt authored clean");
  }
  // CommunityPost facilities are exempt from case_saturation.
  {
    fi::State182 state;
    state.facilities.push_back(
        fi::make_demo_state182().facilities[4]);
    state.facilities[0].nodes[4].stored_cases_milli_units =
        3800000;
    check(fi::diagnostic_count182(state) == 0,
          "community_post case_saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // case-class window.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].temp_min_milli_c = 40000;
    state.facilities[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // CaseClass definition must match the node kind:
  // empty case_class on an court_liaison.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].case_class = fi::CaseClass182::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty court_liaison named/healed");
  }
  // Non-empty case_class on a passive node.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[1].case_class = fi::CaseClass182::TrafficCase;
    state.facilities[0].nodes[1].case_stage_milli = 2000;
    state.facilities[0].nodes[1].dispatch_need_milli_units_day = 4000;
    state.facilities[0].nodes[1].crew_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "case_class on passive node named/healed");
  }
  // Congestion stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].case_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "case stage out of range named/healed");
  }
  // Transactional case_class edits: a set_node that
  // would author congestion is refused whole.
  {
    fi::State182 state = clean_state();
    const std::string before = fi::serialize182(state);
    fi::Node182 dry = *state.facilities[0].find_node("case_bank_node");
    dry.readiness_share_milli_permille = 10000;
    check(contains(fi::set_node182(&state, "coastal_patrol_station",
                                   dry),
                   "CongestionRisk"),
          "congestion edit refused by name");
    check(fi::serialize182(state) == before,
          "refused congestion edit byte-identical");
    // A different case class authored atomically is
    // accepted (traffic_case, finishing, warmer window).
    fi::Node182 traffic_case =
        *state.facilities[0].find_node("case_bank_node");
    traffic_case.case_class = fi::CaseClass182::TrafficCase;
    traffic_case.case_stage_milli = 4000;
    traffic_case.dispatch_need_milli_units_day = 6000;
    traffic_case.crew_need_milli_hours_day = 9000;
    traffic_case.temp_min_milli_c = 10000;
    traffic_case.temp_max_milli_c = 35000;
    check(fi::set_node182(&state, "coastal_patrol_station", traffic_case)
              .empty(),
          "atomic case-class definition edit accepted");
    const fi::FacilityEvaluation182 evaluation =
        fi::evaluate_facility182(state, "coastal_patrol_station");
    check(!evaluation.withheld &&
              evaluation.mean_case_stage_milli == 4000 &&
              evaluation.total_dispatch_need_milli_units_day ==
                  6000 &&
              evaluation.mean_crew_need_milli_hours_day ==
                  9000,
          "emergency_reserve case_class follows authored case_class");
    // Facility ambient outside the traffic_case window is
    // refused whole.
    const std::string before_params =
        fi::serialize182(state);
    const std::string error = fi::set_facility_params182(
        &state, "coastal_patrol_station", fi::FacilityKind182::PatrolStation,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside case-class window refused by name");
    check(fi::serialize182(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under congestion: the facility
  // figure is not guessed.
  {
    fi::State182 state = clean_state();
    state.facilities[0].nodes[4].readiness_share_milli_permille =
        10000;
    const fi::FacilityEvaluation182 evaluation =
        fi::evaluate_facility182(state, "coastal_patrol_station");
    check(evaluation.withheld &&
              contains(evaluation.status, "CongestionRisk"),
          "congestion evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State182 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize182(state) == before, what);
  };

  check(fi::add_facility182(&state, clean_facility("extra_facility"))
            .empty() &&
            state.facilities.size() == 3,
        "add facility");
  {
    const std::string before = fi::serialize182(state);
    const std::string error =
        fi::add_facility182(&state, clean_facility("extra_facility"));
    check(contains(error, "DuplicateFacilityId"),
          "add duplicate facility refused by name");
    unchanged(before, "refused add facility byte-identical");
  }
  check(fi::rename_facility_id182(&state, "extra_facility",
                              "renamed_facility")
                .empty() &&
            state.find_facility("renamed_facility") != nullptr,
        "rename facility id");
  check(fi::set_facility_name182(&state, "renamed_facility",
                             "Renamed Facility")
            .empty(),
        "set facility name");
  {
    const std::string before = fi::serialize182(state);
    check(contains(fi::set_facility_name182(&state, "renamed_facility",
                                        ""),
                   "EmptyFacilityName"),
          "empty facility name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic facility kind + parameters: patrol_station to
  // traffic_unit in one edit, no intermediate conflict.
  check(fi::set_facility_params182(
            &state, "renamed_facility", fi::FacilityKind182::TrafficUnit,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set facility params atomically");
  {
    const std::string before = fi::serialize182(state);
    // Precinct pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_facility_params182(
        &state, "renamed_facility", fi::FacilityKind182::Precinct,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_facility_params182(
        &state, "renamed_facility", fi::FacilityKind182::TrafficUnit,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "ResourceImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_facility182(&state, "no_such_facility"),
                 "FacilityUnknown"),
        "remove unknown facility refused by name");
  check(fi::remove_facility182(&state, "renamed_facility").empty() &&
            state.facilities.size() == 2,
        "remove facility");

  // Node edits.
  check(fi::add_node182(&state, "coastal_patrol_station",
                       fi::make_node182(
                           "spare_evidence_room", "Spare bulk bay",
                           fi::NodeKind182::EvidenceRoom, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize182(state);
    fi::Node182 bad = *state.facilities[0].find_node("armory_node");
    bad.net_resource_flow_milli_units_day = -1000000;
    check(contains(fi::set_node182(&state, "coastal_patrol_station",
                                  bad),
                   "TopologyConflict"),
          "armory negative net resource dispatch edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node182 over = *state.facilities[0].find_node("case_bank_node");
    over.stored_cases_milli_units = 9000000;
    check(contains(fi::set_node182(&state, "coastal_patrol_station",
                                  over),
                   "CapacityExceeded"),
          "stored over case_bank capacity edit refused");
    unchanged(before, "refused case_bank edit byte-identical");
  }
  {
    fi::Node182 store = *state.facilities[0].find_node("case_bank_node");
    store.net_resource_flow_milli_units_day = 500000;  // release
    check(fi::set_node182(&state, "coastal_patrol_station", store)
              .empty(),
          "case_bank release edit accepted");
    store.net_resource_flow_milli_units_day = -500000;  // fill again
    check(fi::set_node182(&state, "coastal_patrol_station", store)
              .empty(),
          "case_bank fill edit accepted");
  }
  check(fi::rename_node_id182(&state, "coastal_patrol_station",
                             "patrol_post_node", "meter_main")
                .empty() &&
            state.facilities[0].find_node("meter_main") != nullptr &&
            state.facilities[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node182(&state, "coastal_patrol_station",
                                   "checkpoint_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id182(&state,
                                      "coastal_patrol_station",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize182(state);
    fi::Link182 bad = *state.facilities[0].find_link("inbound_raw");
    bad.service_radius_milli_km = 400;
    check(contains(fi::set_link182(&state, "coastal_patrol_station",
                                   bad),
                   "TopologyConflict"),
          "rating under catchment span edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link182 lossy = *state.facilities[0].find_link("inbound_raw");
    lossy.dispatch_loss_milli_units_day = 900000;
    check(contains(fi::set_link182(&state, "coastal_patrol_station",
                                   lossy),
                   "DispatchLossConflict"),
          "dispatch_loss disagreement edit refused");
    unchanged(before, "refused dispatch_loss edit byte-identical");
  }
  check(fi::add_link182(&state, "coastal_patrol_station",
                        fi::make_link182(
                            "hub_response_route", "hub_response_route",
                            fi::LinkKind182::Connector,
                            fi::ChannelClass182::MobileCommand, "checkpoint_node",
                            "holding_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id182(&state, "coastal_patrol_station",
                              "hub_response_route", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link182(&state, "coastal_patrol_station",
                         "inbound_raw", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link182(&state, "coastal_patrol_station",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link182(&state,
                                    "coastal_patrol_station",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity182(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize182(state);
    check(contains(fi::set_capacity182(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits182(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits182(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State182 demo;
  check(fi::load_demo182(&demo).empty() &&
            fi::diagnostic_count182(demo) == 6,
        "load demo");
  check(fi::set_facility_name182(&demo, "coastal_patrol_station",
                             "City PatrolStation Facility")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear182(&demo).empty() && demo.facilities.empty(),
        "clear");
  check(contains(fi::add_facility182(nullptr, clean_facility("x_facility")),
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
  const fi::State182 demo = fi::make_demo_state182();
  const std::string text = fi::serialize182(demo);
  fi::State182 round;
  check(fi::deserialize182(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize182(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count182(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State182 clean = clean_state();
  fi::State182 clean_round;
  check(fi::deserialize182(fi::serialize182(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State182 target = clean_state();
    const std::string before = fi::serialize182(target);
    const std::string error = fi::deserialize182(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize182(target) == before, what);
  };
  malformed(replaced(text, "weftforge-police182 1",
                     "weftforge-police182 2"),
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
  malformed(replaced(text, "facility_kind=precinct",
                     "facility_kind=skyway"),
            "Malformed:facility_kind",
            "bad facility kind refused");
  malformed(replaced(text, "kind=armory", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "channel_class=equipment_van", "channel_class=ice"),
            "Malformed:link_channel_class",
            "bad channel_class refused");
  malformed(replaced(text, "name=north_precinct",
                     "name=north%2final"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_precinct",
                     "name=north precinct"),
            "Malformed:facility_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_precinct",
                     "id=north..precinct"),
            "FacilityIdInvalid", "invalid facility id refused");
  malformed(replaced(text, "from_node=armory_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_cases_milli_units=2000000",
                     "stored_cases_milli_units=02000000"),
            "Malformed:node_stored_cases",
            "noncanonical stored cases refused");
  malformed(replaced(text, "case_class=routine", "case_class=skyweed"),
            "Malformed:node_case_class", "bad case_class refused");
  malformed(replaced(text, "case_stage_milli=3000",
                     "case_stage_milli=03000"),
            "Malformed:node_case_stage",
            "noncanonical case stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize182(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the police182 section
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
        "frame ecology65 add case_class");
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

struct Frame182 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame182(Frame182& frame, UiContext& ui,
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

  Frame182 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State182& facility = frame.state.police182;
  check(fi::load_demo182(&facility).empty(),
        "frame load authored demo");
  facility.last_status =
      "loaded authored demo (11 facility rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "moved or stored)";
  facility.last_error =
      "Police182ParameterOutOfRange:entity=link:"
      "subject=broken_main:"
      "field=inbound_raw:length_milli_km:"
      "link=inbound_raw:length_milli_km=0:"
      "range=1..10000000";
  render_frame182(frame, ui, width, height);
  const fi::Probe182& probe =
      frame.result.police182_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.facility_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_case_demand_milli_units ==
                380000000 &&
            probe.mean_daily_case_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.court_liaison_count == 10 &&
            probe.mean_case_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.facility_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "police182 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_patrol_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "dispatch_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame182(frame, ui, width, height);
  render_frame182(frame, ui, width, height);
  render_frame182(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("police182_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first182(&facility, nullptr).empty(),
          "frame heal step");
  facility.last_error.clear();
  facility.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, availability share clamped into the "
      "traffic_unit window, resource outbound rebalanced "
      "to resource inbound minus resource losses, dangling "
      "liaison_route repointed at the armory node, "
      "placeholder connector link authored between "
      "components, duplicate facility dropped; runtime "
      "route simulation NOT_DONE, case_class "
      "simulation NOT_DONE)";
  render_frame182(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.facility_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_case_demand_milli_units ==
                380000000 &&
            probe.mean_daily_case_demand_milli_units ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.facility_rows[1].facility_id == "coastal_patrol_station" &&
            probe.facility_rows[1].kind == "patrol_station" &&
            probe.facility_rows[1].status == "ok" &&
            probe.link_rows[0].facility_id ==
                "north_precinct" &&
            probe.link_rows[0].link_id ==
                "inbound_raw" &&
            probe.link_rows[0].kind == "patrol_route" &&
            probe.node_rows[4].case_class == "routine",
        "healed police182 stands in frame, rows read");
  (void)capture("police182_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult182 null_section =
      fi::render_section182(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "police182 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance182-20261228";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_case_class_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor182 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
