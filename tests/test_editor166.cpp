// One-hundred-sixty-sixth cut B group: editor
// water-body / river definition upgrade data layer
// (editor_water166.h), mounted as a section of
// the existing Water Bodies panel (panels81
// draw_water_bodies over water68, below the
// water68 settings / body rows / selected-body
// editor / side-profile canvas / report; no new
// panel exists in the registry and the upgraded
// definitions sit beside the water68 bodies they
// extend).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - water-body definitions (id, name, category
//     river/stream/lake/pond/wetland/waterfall/
//     reservoir/ocean, surface-elevation / area /
//     mean-depth / volume / capacity-volume /
//     inflow / outflow / evaporation / salinity /
//     temperature parameters with stated legal
//     domains, category agreement, exact flow
//     conservation) and reach / tributary tables
//     (main_stem/tributary/distributary/canal/
//     spillway kinds, perennial/seasonal/
//     ephemeral/tidal/frozen regimes, flows_into
//     confluence, length / width / depth /
//     gradient / discharge / velocity, continuity)
//     as reach-total / connectivity pure functions
//     withheld by name;
//   - named diagnostics (duplicate body id, empty
//     name, parameter out of range, category
//     conflict, duplicate reach id, duplicate
//     reach, reach conflict, continuity conflict,
//     flow imbalance, dangling confluence,
//     confluence cycle, volume over limit,
//     authored capacity) healed one at a time,
//     strictly reducing, until summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Water Bodies panel frames (the real
//     draw_water_bodies with the water166 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime hydrology simulation
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui IO
// + CPU rasterisation only).
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor166.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance166-20261227).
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
#include "weftforge/editor/editor_panels81.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_water166.h"
#include "weftforge/editor/editor_water68.h"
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

namespace wa = wf::editor::water166;
namespace w68 = wf::editor::water68;
namespace p81 = wf::editor::panels81;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const wa::Diagnostic166* diag_of(
    const std::vector<wa::Diagnostic166>& diagnostics,
    wa::DiagnosticKind166 kind, const char* subject) {
  for (const wa::Diagnostic166& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean five-reach network (total discharge
// 372900 milli m^3/s, connectivity 570 permille).
void add_network(wa::Body166* body) {
  body->reaches.push_back(wa::make_reach166(
      "main_stem", "Main stem", wa::ReachKind166::MainStem,
      wa::FlowRegime166::Perennial, "", 120000, 50000, 4000,
      2000, 300000, 1500));
  body->reaches.push_back(wa::make_reach166(
      "upper_tributary", "Upper tributary",
      wa::ReachKind166::Tributary,
      wa::FlowRegime166::Perennial, "main_stem", 60000, 20000,
      2000, 5000, 40000, 1000));
  body->reaches.push_back(wa::make_reach166(
      "side_tributary", "Side tributary",
      wa::ReachKind166::Tributary, wa::FlowRegime166::Seasonal,
      "main_stem", 45000, 15000, 1500, 8000, 18000, 800));
  body->reaches.push_back(wa::make_reach166(
      "headwater", "Headwater", wa::ReachKind166::Tributary,
      wa::FlowRegime166::Ephemeral, "upper_tributary", 20000,
      5000, 800, 20000, 2400, 600));
  body->reaches.push_back(wa::make_reach166(
      "feed_canal", "Feed canal", wa::ReachKind166::Canal,
      wa::FlowRegime166::Perennial, "main_stem", 30000, 10000,
      2500, 1000, 12500, 500));
}

// A clean two-body state: river and lake.
wa::State166 clean_state() {
  wa::State166 state;
  wa::Body166 river = wa::make_body166(
      "alpine_river", "Alpine river", wa::Category166::River,
      1500000, 2000000, 3000, 6000, 12000, 320000, 300000,
      20000, 500, 8000);
  add_network(&river);
  state.bodies.push_back(river);
  wa::Body166 lake = wa::make_body166(
      "lowland_lake", "Lowland lake", wa::Category166::Lake,
      200000, 50000000, 20000, 1000000, 2000000, 320000,
      300000, 20000, 800, 15000);
  add_network(&lake);
  state.bodies.push_back(lake);
  return state;
}

void test_verdict_and_demo() {
  check(!wa::kRealWindowVerified && !wa::kRealClickVerified &&
            !wa::kGpuVerified && !wa::kRegisteredAsPanel &&
            wa::kEmbeddedInWaterPanel &&
            wa::kEditorAppMounted &&
            !wa::kRuntimeHydrologySimulationDone &&
            !wa::kPersistenceDone && wa::kAuthoredWaterOnly &&
            wa::kAppPanelCount166 == 68 &&
            wa::kI18nEntryCount166 == 114 &&
            wa::kCjkMergeCount166 == 359 &&
            !wa::kA3Authorized && !wa::kBeyondUeClaimed,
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
  check(contains(wa::claim_runtime_hydrology_simulation166(),
                 "RuntimeHydrologySimulationRefused") &&
            contains(wa::claim_runtime_hydrology_simulation166(),
                     "NOT_DONE") &&
            contains(wa::claim_persistence166(),
                     "PersistenceRefused") &&
            contains(wa::claim_real_window166(),
                     "RealWindowRefused") &&
            contains(wa::claim_real_window166(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const wa::State166 demo = wa::make_demo_state166();
  check(wa::validate_state166(demo).empty(),
        "demo structurally valid");
  const wa::Summary166 summary = wa::summary166(demo);
  check(summary.body_count == 11 &&
            summary.distinct_body_count == 10 &&
            summary.reach_count == 50,
        "demo counts");
  check(summary.total_volume_milli_km3 == 740001507380LL &&
            summary.mean_volume_milli_km3 == 74000150738LL &&
            summary.total_area_milli_km2 == 200105635000LL &&
            summary.mean_area_milli_km2 == 20010563500LL &&
            summary.total_outflow_milli_m3s == 3000000 &&
            summary.total_inflow_milli_m3s == 3280000 &&
            summary.mean_temperature_milli_c == 12500 &&
            summary.mean_connectivity_permille == 570 &&
            summary.withheld_body_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.body_diag_count == 3 &&
            summary.reach_diag_count == 3 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<wa::Diagnostic166> diagnostics =
      wa::diagnostics166(demo);
  check(diag_of(diagnostics,
                wa::DiagnosticKind166::ParameterOutOfRange,
                "broken_reach") != nullptr &&
            diag_of(diagnostics,
                    wa::DiagnosticKind166::CategoryConflict,
                    "saltless_sea") != nullptr &&
            diag_of(diagnostics,
                    wa::DiagnosticKind166::FlowImbalance,
                    "imbalanced_lake") != nullptr &&
            diag_of(diagnostics,
                    wa::DiagnosticKind166::DanglingConfluence,
                    "dangling_river") != nullptr &&
            diag_of(diagnostics,
                    wa::DiagnosticKind166::ConfluenceCycle,
                    "cyclic_streams") != nullptr &&
            diag_of(diagnostics,
                    wa::DiagnosticKind166::DuplicateBodyId,
                    "lowland_lake") != nullptr,
        "demo six named diagnostics");
  check(contains(wa::describe166(demo), "registry=68") &&
            contains(wa::describe166(demo),
                     "runtime_hydrology_simulation=NOT_DONE") &&
            contains(wa::describe166(demo),
                     "persistence=NOT_DONE") &&
            contains(wa::describe166(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing.
  wa::State166 healed = demo;
  for (std::size_t expected = 5; expected > 0; --expected) {
    std::string line;
    check(wa::heal_first166(&healed, &line).empty() &&
              contains(line, "disclosed"),
          "heal step disclosed");
    check(wa::diagnostic_count166(healed) == expected,
          "heal strictly reduces");
  }
  std::string line;
  check(wa::heal_first166(&healed, &line).empty(), "final heal");
  const wa::Summary166 healed_summary = wa::summary166(healed);
  check(healed_summary.diagnostic_count == 0 &&
            healed_summary.status == "ok" &&
            healed_summary.body_count == 10 &&
            healed_summary.reach_count == 50 &&
            healed_summary.total_volume_milli_km3 ==
                740001507380LL &&
            healed_summary.total_outflow_milli_m3s == 3080000 &&
            healed_summary.total_inflow_milli_m3s == 3280000 &&
            healed_summary.mean_temperature_milli_c == 12500 &&
            healed_summary.mean_connectivity_permille == 570 &&
            healed_summary.withheld_body_count == 0,
        "healed summary ok");
  check(healed.find_body("broken_reach") != nullptr &&
            healed.find_body("broken_reach")
                    ->reaches[0]
                    .length_milli_km == 1 &&
            healed.find_body("saltless_sea") != nullptr &&
            healed.find_body("saltless_sea")
                    ->salinity_milli_ppt == 20000 &&
            healed.find_body("imbalanced_lake") != nullptr &&
            healed.find_body("imbalanced_lake")
                    ->outflow_milli_m3s == 380000 &&
            healed.find_body("dangling_river") != nullptr &&
            healed.find_body("dangling_river")
                    ->reaches[2]
                    .flows_into == "main_stem" &&
            healed.find_body("cyclic_streams") != nullptr &&
            healed.find_body("cyclic_streams")
                    ->reaches[1]
                    .flows_into == "main_stem" &&
            healed.find_body("cyclic_streams")
                    ->reaches[2]
                    .flows_into == "upper_tributary",
        "healed placeholder values");
  check(contains(wa::heal_first166(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_pure_functions() {
  const wa::State166 demo = wa::make_demo_state166();
  const wa::BodyEvaluation166 alpine =
      wa::evaluate_body166(demo, "alpine_river");
  check(alpine.known && !alpine.withheld &&
            alpine.category == wa::Category166::River &&
            alpine.reach_count == 5 &&
            alpine.tributary_count == 3 &&
            alpine.distinct_kind_count == 3 &&
            alpine.distinct_regime_count == 3 &&
            alpine.total_discharge_milli_m3s == 372900 &&
            alpine.total_length_milli_km == 275000 &&
            alpine.outlet_discharge_milli_m3s == 300000 &&
            alpine.tributary_discharge_milli_m3s == 60400 &&
            alpine.mean_velocity_milli_mps == 880 &&
            alpine.mean_gradient_milli_m_per_km == 7200 &&
            alpine.flow_residual_milli_m3s == 0 &&
            alpine.volume_ratio_permille == 500 &&
            alpine.connectivity_permille == 570 &&
            alpine.health_permille == 320,
        "clean alpine connectivity evaluation");
  const wa::BodyEvaluation166 waterfall =
      wa::evaluate_body166(demo, "cliff_waterfall");
  check(!waterfall.withheld && waterfall.reach_count == 5 &&
            waterfall.connectivity_permille == 570 &&
            waterfall.volume_ratio_permille == 500,
        "waterfall evaluation inside category window");
  const wa::Body166* river = demo.find_body("alpine_river");
  check(river != nullptr &&
            wa::reach_kind_count166(
                *river, wa::ReachKind166::Tributary) == 3 &&
            wa::total_discharge166(*river) == 372900 &&
            wa::mean_velocity166(*river) == 880 &&
            wa::connectivity_permille166(*river) == 570 &&
            wa::health_permille166(*river) == 320 &&
            wa::expected_discharge166(river->reaches[0]) ==
                300000 &&
            wa::flow_residual166(*river) == 0,
        "discharge and connectivity arithmetic");
  check(contains(wa::evaluate_body166(demo, "broken_reach")
                     .status,
                 "ParameterOutOfRange") &&
            contains(wa::evaluate_body166(demo, "saltless_sea")
                         .status,
                     "CategoryConflict") &&
            contains(wa::evaluate_body166(demo, "imbalanced_lake")
                         .status,
                     "FlowImbalance") &&
            contains(
                wa::evaluate_body166(demo, "dangling_river")
                    .status,
                "DanglingConfluence") &&
            contains(wa::evaluate_body166(demo, "cyclic_streams")
                         .status,
                     "ConfluenceCycle") &&
            contains(wa::evaluate_body166(demo, "lowland_lake")
                         .status,
                     "DuplicateBodyId") &&
            contains(wa::evaluate_body166(demo, "missing")
                         .status,
                     "UnknownBody"),
        "evaluation withheld by name");
  check(wa::category_range166(wa::Category166::Ocean)
                    .salinity_lo == 20000 &&
            wa::category_range166(wa::Category166::Pond)
                    .area_hi == 10000 &&
            wa::discharge_cap166(wa::ReachKind166::Canal) ==
                10000000 &&
            wa::discharge_cap166(wa::ReachKind166::MainStem) ==
                500000000,
        "category windows and kind caps");
  // Empty body: no reaches, no diagnostic, zero
  // figures are authored arithmetic, not withheld.
  wa::State166 empty;
  empty.bodies.push_back(wa::make_body166(
      "still_pond", "Still pond", wa::Category166::Pond,
      300000, 5000, 2000, 10, 20, 1000, 900, 100, 600,
      14000));
  check(wa::diagnostic_count166(empty) == 0 &&
            !wa::evaluate_body166(empty, "still_pond")
                 .withheld &&
            wa::evaluate_body166(empty, "still_pond")
                    .connectivity_permille == 0 &&
            wa::summary166(empty).mean_volume_milli_km3 == 10,
        "empty body zero figures not withheld");
}

void test_diagnostic_kinds() {
  const auto expect_heal = [](wa::State166 state,
                              wa::DiagnosticKind166 kind,
                              const char* subject,
                              const char* what) {
    const std::vector<wa::Diagnostic166> diagnostics =
        wa::diagnostics166(state);
    check(diag_of(diagnostics, kind, subject) != nullptr, what);
    std::string line;
    check(wa::heal_first166(&state, &line).empty() &&
              contains(line, "disclosed"),
          what);
    check(wa::diagnostic_count166(state) == 0, what);
    return state;
  };
  {  // EmptyBodyName does not withhold.
    wa::State166 state = clean_state();
    state.bodies[0].name = "  ";
    check(!wa::evaluate_body166(state, "alpine_river")
               .withheld,
          "empty name does not withhold");
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::EmptyBodyName,
        "alpine_river", "empty body name healed");
    check(healed.bodies[0].name == "Unnamed water body",
          "placeholder body name disclosed");
  }
  {  // Body ParameterOutOfRange (salinity over domain).
    wa::State166 state = clean_state();
    state.bodies[0].salinity_milli_ppt = 500000;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ParameterOutOfRange,
        "alpine_river", "body parameter healed");
    check(healed.bodies[0].salinity_milli_ppt == 5000,
          "salinity settled into river window");
  }
  {  // Reach ParameterOutOfRange (width under domain);
     // continuity settled in the same heal.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[1].width_milli_m = 0;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ParameterOutOfRange,
        "alpine_river", "reach parameter healed");
    check(healed.bodies[0].reaches[1].width_milli_m == 100 &&
              healed.bodies[0].reaches[1].discharge_milli_m3s ==
                  200,
          "width clamped, continuity settled");
  }
  {  // CategoryConflict: pond area over the window.
    wa::State166 state;
    wa::Body166 pond = wa::make_body166(
        "wide_pond", "Wide pond", wa::Category166::Pond,
        300000, 50000, 2000, 100, 200, 1000, 900, 100, 600,
        14000);
    add_network(&pond);
    state.bodies.push_back(pond);
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::CategoryConflict,
        "wide_pond", "category conflict healed");
    check(healed.bodies[0].area_milli_km2 == 10000,
          "area clamped into pond window");
  }
  {  // DuplicateReachId.
    wa::State166 state = clean_state();
    state.bodies[0].reaches.push_back(
        state.bodies[0].reaches[1]);
    expect_heal(state, wa::DiagnosticKind166::DuplicateReachId,
                "alpine_river", "duplicate reach id healed");
  }
  {  // DuplicateReach signature under a second id.
    wa::State166 state = clean_state();
    wa::Reach166 twin = state.bodies[0].reaches[1];
    twin.id = "upper_twin";
    state.bodies[0].reaches.push_back(twin);
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::DuplicateReach,
        "alpine_river", "duplicate reach healed");
    check(healed.bodies[0].find_reach("upper_twin") != nullptr &&
              healed.bodies[0]
                      .find_reach("upper_twin")
                      ->length_milli_km == 61000,
          "duplicate signature length placeholder");
  }
  {  // ReachConflict: frozen reach authored moving.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[2].regime =
        wa::FlowRegime166::Frozen;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ReachConflict,
        "alpine_river", "frozen moving reach healed");
    check(healed.bodies[0].reaches[2].regime ==
              wa::FlowRegime166::Perennial,
          "frozen regime placeholder perennial");
  }
  {  // ReachConflict: tidal reach in a river body.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[2].regime =
        wa::FlowRegime166::Tidal;
    expect_heal(state, wa::DiagnosticKind166::ReachConflict,
                "alpine_river", "tidal river reach healed");
  }
  {  // ReachConflict: spillway in a river body and a
     // canal steeper than the canal bound.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[4].kind =
        wa::ReachKind166::Spillway;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ReachConflict,
        "alpine_river", "spillway river reach healed");
    check(healed.bodies[0].reaches[4].kind ==
              wa::ReachKind166::Canal,
          "spillway placeholder canal");
    wa::State166 steep = clean_state();
    steep.bodies[0].reaches[4].gradient_milli_m_per_km = 50000;
    const wa::State166 steep_healed = expect_heal(
        steep, wa::DiagnosticKind166::ReachConflict,
        "alpine_river", "steep canal healed");
    check(steep_healed.bodies[0]
                  .reaches[4]
                  .gradient_milli_m_per_km == 10000,
          "canal gradient clamped to bound");
  }
  {  // ContinuityConflict: discharge far from
     // velocity * width * depth.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[0].discharge_milli_m3s = 100000;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ContinuityConflict,
        "alpine_river", "continuity conflict healed");
    check(healed.bodies[0].reaches[0].discharge_milli_m3s ==
              300000,
          "discharge settled on continuity");
  }
  {  // FlowImbalance: evaporation above inflow.
    wa::State166 state = clean_state();
    state.bodies[0].evaporation_milli_m3s = 400000;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::FlowImbalance,
        "alpine_river", "flow imbalance healed");
    check(healed.bodies[0].evaporation_milli_m3s == 320000 &&
              healed.bodies[0].outflow_milli_m3s == 0,
          "evaporation trimmed, outflow zero");
  }
  {  // DanglingConfluence with no outlet reach:
     // heal clears flows_into to the outlet.
    wa::State166 state;
    wa::Body166 river = wa::make_body166(
        "lonely_river", "Lonely river", wa::Category166::River,
        500000, 2000000, 3000, 6000, 12000, 320000, 300000,
        20000, 500, 12000);
    river.reaches.push_back(wa::make_reach166(
        "only_tributary", "Only tributary",
        wa::ReachKind166::Tributary,
        wa::FlowRegime166::Perennial, "ghost_reach", 60000,
        20000, 2000, 5000, 40000, 1000));
    state.bodies.push_back(river);
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::DanglingConfluence,
        "lonely_river", "dangling confluence healed");
    check(healed.bodies[0].reaches[0].flows_into.empty(),
          "dangling flows_into cleared to outlet");
  }
  {  // ConfluenceCycle: self-flowing reach.
    wa::State166 state = clean_state();
    state.bodies[0].reaches[1].flows_into = "upper_tributary";
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::ConfluenceCycle,
        "alpine_river", "self confluence cycle healed");
    check(healed.bodies[0].reaches[1].flows_into == "main_stem",
          "cycle repointed at outlet main stem");
  }
  {  // VolumeOverLimit: body volume over capacity.
    wa::State166 state = clean_state();
    state.bodies[0].volume_milli_km3 = 20000;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::VolumeOverLimit,
        "alpine_river", "volume over limit healed");
    check(healed.bodies[0].capacity_volume_milli_km3 == 20000,
          "capacity volume raised to volume");
  }
  {  // VolumeOverLimit: reach discharge over kind cap
     // with continuity intact.
    wa::State166 state = clean_state();
    wa::Reach166& main_stem = state.bodies[0].reaches[0];
    main_stem.width_milli_m = 100000000;
    main_stem.depth_milli_m = 1000000;
    main_stem.velocity_milli_mps = 6000;
    main_stem.discharge_milli_m3s = 600000000;
    const wa::State166 healed = expect_heal(
        state, wa::DiagnosticKind166::VolumeOverLimit,
        "alpine_river", "reach discharge cap healed");
    check(healed.bodies[0].reaches[0].discharge_milli_m3s <=
              wa::discharge_cap166(wa::ReachKind166::MainStem),
          "discharge trimmed under kind cap");
  }
  {  // CapacityExceeded: body rows, reaches per body,
     // total discharge per body.
    wa::State166 rows = clean_state();
    rows.capacity = 1;
    expect_heal(rows, wa::DiagnosticKind166::CapacityExceeded,
                "bodies", "body capacity healed");
    wa::State166 reaches = clean_state();
    reaches.max_reaches_per_body = 3;
    expect_heal(reaches,
                wa::DiagnosticKind166::CapacityExceeded,
                "alpine_river", "reach bound healed");
    wa::State166 discharge = clean_state();
    discharge.max_total_discharge_per_body = 100000;
    expect_heal(discharge,
                wa::DiagnosticKind166::CapacityExceeded,
                "alpine_river", "discharge bound healed");
  }
}

void test_edits_and_refusals() {
  wa::State166 state = clean_state();
  const std::string before = wa::serialize166(state);
  check(contains(wa::add_body166(&state, state.bodies[0]),
                 "DuplicateBodyId") &&
            wa::serialize166(state) == before,
        "add duplicate body refused identical");
  wa::Body166 bad = wa::make_body166(
      "bad_flow", "Bad flow", wa::Category166::River, 500000,
      2000000, 3000, 6000, 12000, 100000, 300000, 20000, 500,
      12000);
  add_network(&bad);
  check(contains(wa::add_body166(&state, bad), "FlowImbalance") &&
            wa::serialize166(state) == before,
        "add imbalanced body refused identical");
  bad.inflow_milli_m3s = 320000;
  bad.salinity_milli_ppt = 30000;
  check(contains(wa::add_body166(&state, bad),
                 "CategoryConflict"),
        "add salty river refused");
  bad.salinity_milli_ppt = 500;
  bad.reaches[2].flows_into = "ghost_reach";
  check(contains(wa::add_body166(&state, bad),
                 "DanglingConfluence"),
        "add dangling body refused");
  bad.reaches[2].flows_into = "main_stem";
  bad.id = "second_river";
  check(wa::add_body166(&state, bad).empty() &&
            state.bodies.size() == 3,
        "add clean body");
  check(wa::remove_body166(&state, "second_river").empty(),
        "remove body");
  check(contains(wa::remove_body166(&state, "missing"),
                 "BodyUnknown"),
        "remove unknown body refused by name");

  // Atomic category + parameter authoring.
  check(wa::set_body_params166(
            &state, "alpine_river", wa::Category166::Reservoir,
            900000, 20000000, 50000, 100000, 200000, 320000,
            300000, 20000, 900, 13000)
            .empty(),
        "set body params atomic category change");
  const std::string reservoir = wa::serialize166(state);
  check(contains(wa::set_body_params166(
                     &state, "alpine_river",
                     wa::Category166::Ocean, 0, 20000000, 50000,
                     100000, 200000, 320000, 300000, 20000, 900,
                     13000),
                 "CategoryConflict") &&
            wa::serialize166(state) == reservoir,
        "set ocean params on reservoir refused identical");
  check(contains(wa::set_body_params166(
                     &state, "alpine_river",
                     wa::Category166::Reservoir, 900000,
                     20000000, 50000, 100000, 200000, 100000,
                     300000, 20000, 900, 13000),
                 "FlowImbalance"),
        "set imbalanced params refused");
  check(wa::set_body_params166(
            &state, "alpine_river", wa::Category166::River,
            1500000, 2000000, 3000, 6000, 12000, 320000, 300000,
            20000, 500, 8000)
            .empty(),
        "set body params back to river");
  check(wa::rename_body_id166(&state, "alpine_river",
                              "river_a")
            .empty(),
        "rename body");
  check(contains(wa::rename_body_id166(&state, "river_a",
                                       "lowland_lake"),
                 "DuplicateBodyId"),
        "rename body to existing refused");
  check(contains(wa::set_body_name166(&state, "missing", "Name"),
                 "BodyUnknown"),
        "set unknown body name refused");
  check(contains(wa::set_body_name166(&state, "river_a", "  "),
                 "EmptyBodyName"),
        "set empty body name refused");

  // Reach edits.
  check(wa::add_reach166(
            &state, "river_a",
            wa::make_reach166(
                "delta_branch", "Delta branch",
                wa::ReachKind166::Distributary,
                wa::FlowRegime166::Perennial, "", 25000, 12000,
                1800, 1500, 17280, 800))
            .empty() &&
            state.find_body("river_a")->reaches.size() == 6,
        "add distributary reach");
  const std::string reach_before = wa::serialize166(state);
  check(contains(wa::add_reach166(
                     &state, "river_a",
                     wa::make_reach166(
                         "delta_branch", "Delta branch",
                         wa::ReachKind166::Distributary,
                         wa::FlowRegime166::Perennial, "", 25000,
                         12000, 1800, 1500, 17280, 800)),
                 "DuplicateReachId") &&
            wa::serialize166(state) == reach_before,
        "add duplicate reach refused identical");
  check(contains(wa::add_reach166(
                     &state, "river_a",
                     wa::make_reach166(
                         "frozen_branch", "Frozen branch",
                         wa::ReachKind166::Tributary,
                         wa::FlowRegime166::Frozen, "main_stem",
                         10000, 5000, 1000, 3000, 5000, 1000)),
                 "ReachConflict"),
        "add frozen moving reach refused");
  check(contains(wa::add_reach166(
                     &state, "river_a",
                     wa::make_reach166(
                         "wild_branch", "Wild branch",
                         wa::ReachKind166::Tributary,
                         wa::FlowRegime166::Perennial, "main_stem",
                         10000, 5000, 1000, 3000, 90000, 1000)),
                 "ContinuityConflict"),
        "add continuity-breaking reach refused");
  check(contains(wa::add_reach166(
                     &state, "river_a",
                     wa::make_reach166(
                         "lost_branch", "Lost branch",
                         wa::ReachKind166::Tributary,
                         wa::FlowRegime166::Perennial,
                         "ghost_reach", 10000, 5000, 1000, 3000,
                         5000, 1000)),
                 "DanglingConfluence"),
        "add dangling reach refused");
  check(wa::remove_reach166(&state, "river_a", "delta_branch")
            .empty(),
        "remove unreferenced reach");
  const std::string referenced = wa::serialize166(state);
  check(contains(wa::remove_reach166(&state, "river_a",
                                     "main_stem"),
                 "DanglingConfluence") &&
            wa::serialize166(state) == referenced,
        "remove referenced main stem refused identical");
  check(contains(wa::remove_reach166(&state, "river_a",
                                     "missing"),
                 "ReachUnknown"),
        "remove unknown reach refused by name");
  wa::Reach166 tidal =
      *state.find_body("river_a")->find_reach("side_tributary");
  tidal.regime = wa::FlowRegime166::Tidal;
  check(contains(wa::set_reach166(&state, "river_a", tidal),
                 "ReachConflict"),
        "set tidal river reach refused");
  wa::Reach166 wider =
      *state.find_body("river_a")->find_reach("side_tributary");
  wider.width_milli_m = 20000;
  wider.discharge_milli_m3s = 24000;
  check(wa::set_reach166(&state, "river_a", wider).empty(),
        "set reach atomic width and discharge");
  check(contains(wa::rename_reach_id166(&state, "river_a",
                                        "side_tributary",
                                        "upper_tributary"),
                 "DuplicateReachId"),
        "rename reach to existing refused");
  check(wa::rename_reach_id166(&state, "river_a", "main_stem",
                               "outlet_stem")
            .empty() &&
            state.find_body("river_a")
                    ->find_reach("upper_tributary")
                    ->flows_into == "outlet_stem" &&
            wa::diagnostic_count166(state) == 0,
        "rename reach rewrites confluence references");
  check(wa::swap_reach166(&state, "river_a", "upper_tributary",
                          "side_tributary")
            .empty() &&
            state.find_body("river_a")->reaches[1].id ==
                "side_tributary",
        "swap reaches");
  check(contains(wa::swap_reach166(&state, "river_a",
                                   "side_tributary", "missing"),
                 "ReachUnknown"),
        "swap unknown reach refused by name");

  // Limits that would create diagnostics refuse.
  const std::string limits_before = wa::serialize166(state);
  check(contains(wa::set_limits166(&state, 3, 2000000000LL),
                 "CapacityExceeded") &&
            wa::serialize166(state) == limits_before,
        "tighten reach bound refused identical");
  check(contains(wa::set_capacity166(&state, 1),
                 "CapacityExceeded"),
        "shrink capacity refused");
  check(wa::set_limits166(&state, 32, 1000000000LL).empty(),
        "set limits clean");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  wa::State166 demo = wa::make_demo_state166();
  wa::Body166 extra = wa::make_body166(
      "extra_reservoir", "Extra reservoir",
      wa::Category166::Reservoir, 400000, 20000000, 50000,
      100000, 200000, 320000, 300000, 20000, 900, 13000);
  add_network(&extra);
  check(wa::add_body166(&demo, extra).empty() &&
            wa::diagnostic_count166(demo) == 6,
        "unrelated edit beside diagnostics");
  check(wa::heal_first166(&demo, nullptr).empty() &&
            wa::diagnostic_count166(demo) == 5,
        "heal beside unrelated edit");

  check(wa::load_demo166(&state).empty() &&
            wa::diagnostic_count166(state) == 6,
        "load demo");
  check(wa::clear166(&state).empty() && state.bodies.empty(),
        "clear definitions");

  check(contains(wa::add_body166(nullptr, extra),
                 "NullTarget") &&
            contains(wa::heal_first166(nullptr, nullptr),
                     "NullTarget") &&
            contains(wa::load_demo166(nullptr), "NullTarget") &&
            contains(wa::deserialize166("", nullptr),
                     "NullTarget") &&
            contains(wa::render_section166(nullptr).error,
                     "NullTarget"),
        "null targets refused by name");
}

std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos) text.replace(at, from.size(), to);
  return text;
}

void test_serialization() {
  const wa::State166 demo = wa::make_demo_state166();
  const std::string text = wa::serialize166(demo);
  wa::State166 round;
  check(wa::deserialize166(text, &round).empty() &&
            wa::serialize166(round) == text &&
            wa::diagnostic_count166(round) == 6,
        "demo round-trip exact with diagnostics");
  wa::State166 healed = demo;
  for (int step = 0; step < 6; ++step)
    (void)wa::heal_first166(&healed, nullptr);
  const std::string healed_text = wa::serialize166(healed);
  wa::State166 healed_round;
  check(wa::deserialize166(healed_text, &healed_round).empty() &&
            wa::serialize166(healed_round) == healed_text &&
            wa::diagnostic_count166(healed_round) == 0,
        "healed round-trip exact");
  const wa::State166 clean = clean_state();
  wa::State166 clean_round;
  check(wa::deserialize166(wa::serialize166(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip equal");
  // Percent-encoded names round-trip.
  wa::State166 named = clean_state();
  named.bodies[0].name = "Alpine river (north) 100%";
  named.bodies[0].reaches[0].name = "Main stem / outlet";
  wa::State166 named_round;
  check(wa::deserialize166(wa::serialize166(named),
                           &named_round)
                .empty() &&
            named_round == named,
        "encoded names round-trip");

  const auto malformed = [](const std::string& bad,
                            const char* needle,
                            const char* what) {
    wa::State166 target = clean_state();
    const std::string before = wa::serialize166(target);
    check(contains(wa::deserialize166(bad, &target), needle) &&
              wa::serialize166(target) == before,
          what);
  };
  malformed(replaced(text, "weftforge-water166 1",
                     "weftforge-water166 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "bodies count=11", "bodies count=999"),
            "Malformed:bodies_count_range",
            "body count range refused");
  malformed(replaced(text, "category=river", "category=castle"),
            "Malformed:body_category", "bad category refused");
  malformed(replaced(text, "kind=main_stem", "kind=waterfall"),
            "Malformed:reach_kind", "bad reach kind refused");
  malformed(replaced(text, "regime=perennial", "regime=always"),
            "Malformed:reach_regime", "bad regime refused");
  malformed(replaced(text, "area_milli_km2=2000000",
                     "area_milli_km2=+2000000"),
            "Malformed:body_area", "signed number refused");
  malformed(replaced(text, "area_milli_km2=2000000",
                     "area_milli_km2=02000000"),
            "Malformed:body_area", "leading-zero number refused");
  malformed(replaced(text, "name=Alpine%20river",
                     "name=Alpine%2friver"),
            "Malformed:body_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Alpine%20river",
                     "name=Alpine river"),
            "Malformed:body_shape", "unescaped space refused");
  malformed(replaced(text, "body id=alpine_river",
                     "body id=alpine/river"),
            "BodyIdInvalid", "invalid body id refused");
  malformed(replaced(text, "reach id=main_stem",
                     "reach id=main/stem"),
            "ReachIdInvalid", "invalid reach id refused");
  malformed(replaced(text, "flows_into=main_stem",
                     "flows_into=main/stem"),
            "ConfluenceInvalid", "invalid confluence refused");
  malformed(replaced(text, "reaches=5", "reaches=999"),
            "Malformed:body_reach_count",
            "reach count range refused");
  malformed(replaced(text, "end\n", ""), "Malformed:missing_end",
            "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}

// Headless frame evidence: the real
// draw_water_bodies with the water166 section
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

w68::WaterPanel sample_panel() {
  w68::WaterPanel panel;
  w68::WaterBody lake;
  lake.id = "sample_lake";
  check(w68::add_body(&panel, lake).empty(),
        "frame water68 add lake");
  w68::WaterBody river;
  river.id = "sample_river";
  river.kind = w68::WaterKind::River;
  river.flow_speed_mps = 2.0f;
  river.depth_m = 5.0f;
  check(w68::add_body(&panel, river).empty(),
        "frame water68 add river");
  check(w68::validate_panel(panel).empty() && !panel.simulated,
        "frame water68 panel validates, not simulated");
  return panel;
}

struct Frame166 {
  p81::WaterState state;
  w68::WaterPanel panel;
  p81::WaterResult result;
};

void render_frame166(Frame166& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p81::draw_water_bodies(
      "Water Bodies###water", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "water panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 5200;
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

  Frame166 frame;
  frame.panel = sample_panel();
  frame.state.selected_body = "sample_lake";
  wa::State166& water = frame.state.water166;
  check(wa::load_demo166(&water).empty(),
        "frame load authored demo");
  water.last_status =
      "loaded authored demo (11 body rows, 10 distinct, "
      "50 reaches, 6 named diagnostics; authored data "
      "only, nothing is simulated)";
  water.last_error =
      "Water166ParameterOutOfRange:entity=reach:"
      "subject=broken_reach:field=main_stem:length_milli_km:"
      "reach=main_stem:length_milli_km=0:range=1..10000000";
  render_frame166(frame, ui, width, height);
  const wa::Probe166& probe = frame.result.water166_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.bodies_shown == 2 &&
            !frame.result.simulated &&
            frame.result.validation_error.empty() &&
            probe.body_count == 11 && probe.reach_count == 50 &&
            probe.total_volume_milli_km3 == 740001507380LL &&
            probe.mean_volume_milli_km3 == 74000150738LL &&
            probe.mean_connectivity_permille == 570 &&
            probe.diagnostic_count == 6 &&
            probe.body_rows.size() == 11 &&
            probe.reach_rows.size() == 55 &&
            probe.diagnostics.size() == 6 && probe.authored_only,
        "water166 section inside water panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_hydrology_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("water166_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en water panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(wa::heal_first166(&water, nullptr).empty(),
          "frame heal step");
  water.last_error.clear();
  water.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, salinity clamped into the ocean window, "
      "outflow rebalanced to inflow minus evaporation, "
      "dangling and cyclic tributaries repointed at the "
      "outlet main stem, duplicate body dropped; runtime "
      "hydrology simulation NOT_DONE)";
  render_frame166(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.body_count == 10 && probe.reach_count == 50 &&
            probe.total_volume_milli_km3 == 740001507380LL &&
            probe.mean_volume_milli_km3 == 74000150738LL &&
            probe.mean_connectivity_permille == 570 &&
            probe.summary.status == "ok" &&
            probe.body_rows[1].body_id == "lowland_lake" &&
            probe.body_rows[1].category == "lake" &&
            probe.body_rows[1].status == "ok" &&
            probe.reach_rows[0].body_id == "alpine_river" &&
            probe.reach_rows[0].reach_id == "main_stem" &&
            probe.reach_rows[0].kind == "main_stem",
        "healed water166 stands in frame, rows read");
  (void)capture("water166_en_healed.png");

  // Null targets refused by name (legacy paths).
  p81::WaterResult null_result = p81::draw_water_bodies(
      "Water Bodies###water", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "water panel null state refused by name");
  wa::SectionResult166 null_section =
      wa::render_section166(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "water166 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance166-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor166 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
