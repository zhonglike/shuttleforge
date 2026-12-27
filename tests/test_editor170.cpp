// One-hundred-seventieth cut B group: editor
// agriculture / crop upgrade data layer
// (editor_agriculture170.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// and the ecology165 biome definition section;
// no new panel exists in the registry and the
// farm definitions sit beside the species and
// zones they cultivate).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - farm definitions (id, name, kind
//     irrigated/rainfed/hydroponic/allotment/
//     pasture/greenhouse/orchard/paddy,
//     irrigation-pressure / cultivated-area /
//     annual-rainfall / daily-water-demand /
//     daily-water-capacity / water-supply /
//     crop-water-use / water-losses /
//     recycled-share / temperature parameters
//     with stated legal domains, farm-kind
//     agreement, exact supply-use-losses water
//     conservation), plot tables (junction/
//     flow_meter/sluice/pump/distribution_hub/
//     water_source/crop_plot/reservoir kinds,
//     milli coordinates, soil moisture, signed
//     net flow sign rules, reservoir stored-water
//     / water-capacity constraints, authored crop
//     definitions with growth stage / water need
//     / light need / temperature window) and
//     irrigation channel tables (main_canal/
//     lateral/connector/sluice_link/buried_pipe/
//     spur_ditch kinds, concrete/geomembrane/
//     earthen/steel_pipe/drip_line/pvc_pipe
//     linings, from/to plots, length / gate-count
//     / channel-section / pressure-rating /
//     seepage-share / flow / flow-capacity /
//     seepage, seepage agreement) as component /
//     connectivity / crop pure functions withheld
//     by name;
//   - named diagnostics (duplicate farm id,
//     empty name, parameter out of range,
//     farm-kind conflict, duplicate plot id,
//     duplicate channel, topology conflict,
//     seepage conflict, water imbalance, dangling
//     plot, isolated plot, disconnected
//     component, authored capacity, drought risk,
//     waterlogging, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (drought, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the agriculture170 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime growth simulation
// NOT_DONE, irrigation simulation NOT_DONE,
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
//   tests/test_editor170.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance170-20261227).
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
#include "weftforge/editor/editor_agriculture170.h"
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

namespace ag = wf::editor::agriculture170;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const ag::Diagnostic170* diag_of(
    const std::vector<ag::Diagnostic170>& diagnostics,
    ag::DiagnosticKind170 kind, const char* subject) {
  for (const ag::Diagnostic170& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean rainfed farm: six plots, five
// channels, total length 23000 milli km,
// connectivity 880 permille.
ag::Farm170 clean_farm(const char* id) {
  ag::Farm170 farm = ag::make_farm170(
      id, id, ag::FarmKind170::Rainfed, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  farm.plots.push_back(ag::make_plot170(
      "source_node", "Water source", ag::PlotKind170::WaterSource,
      -12000000, 0, 10000, 5000000, 4000000));
  farm.plots.push_back(ag::make_plot170(
      "hub_node", "Distribution hub", ag::PlotKind170::DistributionHub,
      -4000000, 0, 10000, 6000000, 0));
  farm.plots.push_back(ag::make_plot170(
      "sluice_node", "Sluice",
      ag::PlotKind170::Sluice, 0, 0, 10000, 4000000, 0));
  farm.plots.push_back(ag::make_plot170(
      "crop_plot", "Crop plot", ag::PlotKind170::CropPlot, 6000000,
      0, 350000, 3000000, -2500000));
  farm.plots.push_back(ag::make_plot170(
      "reservoir_node", "Reservoir", ag::PlotKind170::Reservoir,
      -4000000, 6000000, 10000, 1000000, -500000, 2000000,
      4000000));
  farm.plots.push_back(ag::make_plot170(
      "meter_node", "Flow meter", ag::PlotKind170::FlowMeter,
      10000000, 0, 10000, 1000000, 0));
  const auto channel = [&farm](const char* channel_id,
                            ag::ChannelKind170 kind,
                            ag::Lining170 lining,
                            const char* from, const char* to,
                            std::int64_t length) {
    farm.channels.push_back(ag::make_channel170(
        channel_id, channel_id, kind, lining, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  channel("source_main", ag::ChannelKind170::MainCanal,
       ag::Lining170::Concrete, "source_node", "hub_node", 12000);
  channel("sluice_link", ag::ChannelKind170::SluiceLink,
       ag::Lining170::Geomembrane, "hub_node", "sluice_node", 2000);
  channel("crop_feed", ag::ChannelKind170::Lateral,
       ag::Lining170::Concrete, "sluice_node", "crop_plot", 5000);
  channel("reservoir_tie", ag::ChannelKind170::Connector,
       ag::Lining170::Earthen, "hub_node", "reservoir_node", 3000);
  channel("meter_spur", ag::ChannelKind170::SpurDitch,
       ag::Lining170::Concrete, "crop_plot", "meter_node", 1000);
  return farm;
}

// A clean two-farm state.
ag::State170 clean_state() {
  ag::State170 state;
  state.farms.push_back(clean_farm("city_rainfed"));
  state.farms.push_back(clean_farm("ring_rainfed"));
  return state;
}

void test_verdict_and_demo() {
  check(!ag::kRealWindowVerified && !ag::kRealClickVerified &&
            !ag::kGpuVerified && !ag::kRegisteredAsPanel &&
            ag::kEmbeddedInEcologyPanel &&
            ag::kEditorAppMounted &&
            !ag::kRuntimeGrowthSimulationDone &&
            !ag::kIrrigationSimulationDone &&
            !ag::kPersistenceDone && ag::kAuthoredAgricultureOnly &&
            ag::kAppPanelCount170 == 68 &&
            ag::kI18nEntryCount170 == 114 &&
            ag::kCjkMergeCount170 == 359 &&
            !ag::kA3Authorized && !ag::kBeyondUeClaimed,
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
  check(contains(ag::claim_runtime_growth_simulation170(),
                 "RuntimeGrowthSimulationRefused") &&
            contains(ag::claim_runtime_growth_simulation170(),
                     "NOT_DONE") &&
            contains(ag::claim_irrigation_simulation170(),
                     "IrrigationSimulationRefused") &&
            contains(ag::claim_irrigation_simulation170(),
                     "NOT_DONE") &&
            contains(ag::claim_persistence170(),
                     "PersistenceRefused") &&
            contains(ag::claim_real_window170(),
                     "RealWindowRefused") &&
            contains(ag::claim_real_window170(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const ag::State170 demo = ag::make_demo_state170();
  check(ag::validate_state170(demo).empty(),
        "demo structurally valid");
  const ag::Summary170 summary = ag::summary170(demo);
  check(summary.farm_count == 11 &&
            summary.distinct_farm_count == 10 &&
            summary.plot_count == 60 &&
            summary.channel_count == 50,
        "demo counts");
  check(summary.total_daily_water_demand_milli_m3 == 380000000 &&
            summary.mean_daily_water_demand_milli_m3 == 38000000 &&
            summary.total_cultivated_area_milli_ha == 41450000 &&
            summary.mean_cultivated_area_milli_ha == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_water_supply_milli_m3_day ==
                442000000 &&
            summary.total_crop_water_use_milli_m3_day ==
                380000000 &&
            summary.total_water_losses_milli_m3_day == 52000000 &&
            summary.total_stored_water_milli_m3 == 20000000 &&
            summary.total_water_capacity_milli_m3 ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_farm_count == 6 &&
            summary.crop_plot_count == 10 &&
            summary.mean_growth_stage_milli == 3000 &&
            summary.total_water_need_milli_mm_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.farm_diag_count == 4 &&
            summary.plot_diag_count == 0 &&
            summary.channel_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<ag::Diagnostic170> diagnostics =
      ag::diagnostics170(demo);
  check(diag_of(diagnostics,
                ag::DiagnosticKind170::ParameterOutOfRange,
                "broken_channel") != nullptr &&
            diag_of(diagnostics,
                    ag::DiagnosticKind170::FarmKindConflict,
                    "recycledless_hydroponic") != nullptr &&
            diag_of(diagnostics,
                    ag::DiagnosticKind170::WaterImbalance,
                    "imbalanced_rainfed") != nullptr &&
            diag_of(diagnostics,
                    ag::DiagnosticKind170::DanglingPlot,
                    "dangling_rainfed") != nullptr &&
            diag_of(diagnostics,
                    ag::DiagnosticKind170::DisconnectedComponent,
                    "disconnected_rainfed") != nullptr &&
            diag_of(diagnostics,
                    ag::DiagnosticKind170::DuplicateFarmId,
                    "north_irrigated") != nullptr,
        "demo six named diagnostics");
  check(contains(ag::describe170(demo), "registry=68") &&
            contains(ag::describe170(demo),
                     "runtime_growth_simulation=NOT_DONE") &&
            contains(ag::describe170(demo),
                     "irrigation_simulation=NOT_DONE") &&
            contains(ag::describe170(demo),
                     "persistence=NOT_DONE") &&
            contains(ag::describe170(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  ag::State170 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string channel;
    check(ag::heal_first170(&healed, &channel).empty(),
          "demo heal step");
    check(contains(channel, "disclosed placeholder"),
          "demo heal disclosed");
    check(ag::diagnostic_count170(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const ag::Summary170 healed_summary = ag::summary170(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.farm_count == 10 &&
            healed_summary.plot_count == 60 &&
            healed_summary.channel_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_crop_water_use_milli_m3_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_farm_count == 0,
        "demo healed known totals");
  check(contains(ag::heal_first170(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(ag::heal_first170(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const ag::State170 clean = clean_state();
  check(ag::diagnostic_count170(clean) == 0,
        "clean state no diagnostics");
  const ag::FarmEvaluation170 evaluation =
      ag::evaluate_farm170(clean, "city_rainfed");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.plot_count == 6 &&
            evaluation.channel_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.junction_count == 0 &&
            evaluation.water_source_count == 1 &&
            evaluation.crop_plot_count == 1 &&
            evaluation.reservoir_count == 1 &&
            evaluation.total_net_flow_milli_m3_day == 1000000 &&
            evaluation.total_stored_water_milli_m3 ==
                2000000 &&
            evaluation.total_water_capacity_milli_m3 ==
                4000000 &&
            evaluation.reservoir_fill_permille == 500 &&
            evaluation.distinct_plot_kind_count == 6 &&
            evaluation.distinct_channel_kind_count == 5 &&
            evaluation.distinct_lining_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_channel_flow_milli_m3_day == 5000000 &&
            evaluation.total_channel_flow_capacity_milli_m3_day ==
                10000000 &&
            evaluation.mean_pressure_rating_milli_kpa == 10000 &&
            evaluation.mean_gate_count_milli == 2000 &&
            evaluation.water_residual_milli_m3_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_growth_stage_milli == 3000 &&
            evaluation.total_water_need_milli_mm_day ==
                5000 &&
            evaluation.mean_light_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const ag::Farm170& farm = clean.farms[0];
  check(ag::plot_degree170(farm, "hub_node") == 3 &&
            ag::plot_degree170(farm, "meter_node") == 1 &&
            ag::plot_degree170(farm, "ghost_plot") == 0 &&
            ag::component_count170(farm) == 1 &&
            ag::channel_kind_count170(farm,
                                   ag::ChannelKind170::Lateral) ==
                1 &&
            ag::plot_kind_count170(farm,
                                  ag::PlotKind170::Reservoir) ==
                1,
        "degree and kind counts");
  check(ag::expected_seepage170(farm.channels[0]) == 20000,
        "expected seepage flow times seepage share");

  const ag::State170 demo = ag::make_demo_state170();
  const ag::FarmEvaluation170 north =
      ag::evaluate_farm170(demo, "north_irrigated");
  check(north.withheld &&
            contains(north.status, "DuplicateFarmId") &&
            north.connectivity_permille == 820,
        "duplicate farm evaluation withheld by name");
  const ag::FarmEvaluation170 split = ag::evaluate_farm170(
      demo, "disconnected_rainfed");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const ag::FarmEvaluation170 dc =
      ag::evaluate_farm170(demo, "glasshouse_greenhouse");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.reservoir_fill_permille == 500,
        "greenhouse evaluation clean known values");
  const ag::FarmEvaluation170 unknown =
      ag::evaluate_farm170(demo, "no_such_farm");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownFarm"),
        "unknown farm withheld by name");
  const std::vector<ag::FarmRow170> rows =
      ag::farm_rows170(demo);
  check(rows.size() == 11 &&
            rows[0].farm_id == "north_irrigated" &&
            rows[0].kind == "irrigated" &&
            rows[10].status == "DuplicateFarmId",
        "farm rows read");
  const std::vector<ag::ChannelRow170> channel_rows =
      ag::channel_rows170(demo);
  check(channel_rows.size() == 55 &&
            channel_rows[0].channel_id == "source_main" &&
            channel_rows[0].from_plot == "source_node",
        "channel rows read");
  const std::vector<ag::PlotRow170> plot_rows =
      ag::plot_rows170(demo);
  check(plot_rows.size() == 66 &&
            plot_rows[3].farm_id == "north_irrigated" &&
            plot_rows[3].plot_id == "crop_plot" &&
            plot_rows[3].kind == "crop_plot" &&
            plot_rows[3].crop == "wheat" &&
            plot_rows[3].growth_stage_milli == 3000 &&
            plot_rows[3].soil_moisture_milli_permille ==
                350000 &&
            plot_rows[3].status == "ok",
        "plot rows read with crop definition");
  // An empty name does not withhold a figure.
  ag::State170 unnamed = clean_state();
  unnamed.farms[0].name = "";
  const ag::FarmEvaluation170 unnamed_eval =
      ag::evaluate_farm170(unnamed, "city_rainfed");
  check(!unnamed_eval.withheld &&
            ag::diagnostic_count170(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(ag::State170 state,
                 ag::DiagnosticKind170 kind, const char* what) {
  const std::size_t before = ag::diagnostic_count170(state);
  check(before >= 1, what);
  bool found = false;
  for (const ag::Diagnostic170& diagnostic :
       ag::diagnostics170(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string channel;
  check(ag::heal_first170(&state, &channel).empty(), what);
  check(ag::diagnostic_count170(state) < before, what);
  check(contains(channel, ag::diagnostic_kind_name170(kind)),
        what);
  check(contains(channel, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = ag::DiagnosticKind170;
  {
    ag::State170 state = clean_state();
    state.farms.push_back(state.farms[0]);
    expect_heal(state, Kind::DuplicateFarmId,
                "duplicate farm id named and healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].name = "  ";
    expect_heal(state, Kind::EmptyFarmName,
                "empty farm name named and healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].annual_rainfall_milli_cm = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "farm annual rainfall out of range named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[0].soil_moisture_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "plot soil moisture out of range named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "channel length out of range named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].kind = ag::FarmKind170::Hydroponic;
    state.farms[0].recycled_share_milli_permille = 0;
    expect_heal(state, Kind::FarmKindConflict,
                "hydroponic recycled window named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].kind = ag::FarmKind170::Greenhouse;
    state.farms[0].annual_rainfall_milli_cm = 50000;
    expect_heal(state, Kind::FarmKindConflict,
                "greenhouse nonzero annual rainfall named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots.push_back(state.farms[0].plots[0]);
    expect_heal(state, Kind::DuplicatePlotId,
                "duplicate plot id named and healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels.push_back(state.farms[0].channels[0]);
    expect_heal(state, Kind::DuplicateChannel,
                "duplicate channel id named and healed");
  }
  {
    ag::State170 state = clean_state();
    ag::Channel170 copy = state.farms[0].channels[0];
    copy.id = "source_main_copy";
    state.farms[0].channels.push_back(copy);
    expect_heal(state, Kind::DuplicateChannel,
                "duplicate channel signature named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].kind = ag::FarmKind170::Irrigated;
    state.farms[0].irrigation_pressure_milli_kpa = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "lateral/rating in irrigated named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].lining =
        ag::Lining170::DripLine;
    expect_heal(state, Kind::TopologyConflict,
                "drip_line outside greenhouse/hydroponic/allotment named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].kind = ag::FarmKind170::Pasture;
    state.farms[0].cultivated_area_milli_ha = 100000;
    state.farms[0].channels[0].pressure_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "pasture rating cap named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].kind = ag::FarmKind170::Paddy;
    state.farms[0].recycled_share_milli_permille = 300000;
    state.farms[0].cultivated_area_milli_ha = 50000;
    state.farms[0].annual_rainfall_milli_cm = 100000;
    state.farms[0].temperature_milli_c = 20000;
    state.farms[0].channels[0].pressure_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "paddy rating cap named/healed");
  }
  {
    ag::State170 state = clean_state();
    for (ag::Channel170& channel : state.farms[0].channels)
      channel.lining = ag::Lining170::DripLine;
    state.farms[0].kind = ag::FarmKind170::Greenhouse;
    state.farms[0].annual_rainfall_milli_cm = 0;
    state.farms[0].irrigation_pressure_milli_kpa = 100000;
    for (ag::Channel170& channel : state.farms[0].channels) {
      channel.pressure_rating_milli_kpa = 100000;
      channel.seepage_share_milli_permille = 50000;
      channel.seepage_milli_m3_day = 50000;
    }
    state.farms[0].channels[2].kind = ag::ChannelKind170::MainCanal;
    expect_heal(state, Kind::TopologyConflict,
                "greenhouse seepage share cap named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].gate_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[1].to_plot = "hub_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop channel named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].pressure_rating_milli_kpa = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under irrigation pressure named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[1].to_plot = "crop_plot";
    expect_heal(state, Kind::TopologyConflict,
                "sluice link without sluice "
                "named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[4].kind = ag::ChannelKind170::BuriedPipe;
    expect_heal(state, Kind::TopologyConflict,
                "buried_pipe without pump/distribution_hub "
                "named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels.push_back(ag::make_channel170(
        "meter_tie", "meter_tie", ag::ChannelKind170::Connector,
        ag::Lining170::Concrete, "hub_node", "meter_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots.push_back(ag::make_plot170(
        "junction_node", "Junction node",
        ag::PlotKind170::Junction, 0, 3000000, 10000, 1000000,
        0));
    state.farms[0].channels.push_back(ag::make_channel170(
        "junction_tie", "junction_tie", ag::ChannelKind170::Connector,
        ag::Lining170::Concrete, "hub_node", "junction_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "junction degree below two named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[0].net_flow_milli_m3_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "water_source negative net flow named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].net_flow_milli_m3_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "crop_plot positive net flow named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[1].net_flow_milli_m3_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive plot net flow named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].stored_water_milli_m3 = 1000000;
    state.farms[0].plots[3].water_capacity_milli_m3 =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored water on crop plot named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[4].stored_water_milli_m3 = 0;
    state.farms[0].plots[4].water_capacity_milli_m3 = 0;
    expect_heal(state, Kind::TopologyConflict,
                "reservoir net flow without water capacity "
                "named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[0].net_flow_milli_m3_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net flow over flow capacity named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[4].stored_water_milli_m3 = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over water capacity named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].seepage_milli_m3_day = 900000;
    expect_heal(state, Kind::SeepageConflict,
                "seepage disagreement named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].water_supply_milli_m3_day = 90000000;
    expect_heal(state, Kind::WaterImbalance,
                "water imbalance named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels.push_back(ag::make_channel170(
        "ghost_spur", "ghost_spur", ag::ChannelKind170::SpurDitch,
        ag::Lining170::Concrete, "hub_node", "ghost_plot",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingPlot,
                "dangling plot named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].plots.push_back(ag::make_plot170(
        "spare_node", "Spare node", ag::PlotKind170::Pump, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedPlot,
                "isolated plot named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[3].from_plot = "crop_plot";
    state.farms[0].channels[3].to_plot = "reservoir_node";
    state.farms[0].channels[4].from_plot = "reservoir_node";
    state.farms[0].channels[4].to_plot = "meter_node";
    state.farms[0].channels.erase(state.farms[0].channels.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "farm rows over capacity named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.max_plots_per_farm = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "plots over authored bound named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.max_channels_per_farm = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "channels over authored bound named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.max_total_length_per_farm = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].daily_water_demand_milli_m3 = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    ag::State170 state = clean_state();
    state.farms[0].channels[0].flow_milli_m3_day = 3000000;
    state.farms[0].channels[0].seepage_milli_m3_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "channel flow over capacity named/healed");
  }
  // Reservoir filling and release are both authored
  // clean; only the sign rules above bind.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[4].net_flow_milli_m3_day = 500000;
    check(ag::diagnostic_count170(state) == 0,
          "reservoir release authored clean");
    state.farms[0].plots[4].net_flow_milli_m3_day = -500000;
    check(ag::diagnostic_count170(state) == 0,
          "reservoir fill authored clean");
  }
}


void test_crop_definitions() {
  using Kind = ag::DiagnosticKind170;
  // Drought: moisture under twenty milli
  // permille per milli mm/day of water need.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].soil_moisture_milli_permille =
        50000;
    expect_heal(state, Kind::DroughtRisk,
                "drought risk named/healed");
  }
  // Waterlogging: moisture over 900000 on a
  // non-rice crop in a non-paddy farm.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].soil_moisture_milli_permille =
        950000;
    expect_heal(state, Kind::Waterlogging,
                "waterlogging named/healed");
  }
  // Rice is exempt from waterlogging.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].crop = ag::Crop170::Rice;
    state.farms[0].plots[3].soil_moisture_milli_permille =
        950000;
    check(ag::diagnostic_count170(state) == 0,
          "rice waterlogging exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // crop window.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].temp_min_milli_c = 40000;
    state.farms[0].plots[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Crop definition must match the plot kind:
  // fallow crop on a crop_plot.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].crop = ag::Crop170::Fallow;
    expect_heal(state, Kind::TopologyConflict,
                "fallow crop_plot named/healed");
  }
  // Non-fallow crop on a passive plot.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[1].crop = ag::Crop170::Maize;
    state.farms[0].plots[1].growth_stage_milli = 2000;
    state.farms[0].plots[1].water_need_milli_mm_day = 4000;
    state.farms[0].plots[1].light_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "crop on passive plot named/healed");
  }
  // Growth stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].growth_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "growth stage out of range named/healed");
  }
  // Transactional crop edits: a set_plot that
  // would author drought is refused whole.
  {
    ag::State170 state = clean_state();
    const std::string before = ag::serialize170(state);
    ag::Plot170 dry = *state.farms[0].find_plot("crop_plot");
    dry.soil_moisture_milli_permille = 10000;
    check(contains(ag::set_plot170(&state, "city_rainfed",
                                   dry),
                   "DroughtRisk"),
          "drought edit refused by name");
    check(ag::serialize170(state) == before,
          "refused drought edit byte-identical");
    // A different crop authored atomically is
    // accepted (maize, flowering, warmer window).
    ag::Plot170 maize =
        *state.farms[0].find_plot("crop_plot");
    maize.crop = ag::Crop170::Maize;
    maize.growth_stage_milli = 4000;
    maize.water_need_milli_mm_day = 6000;
    maize.light_need_milli_hours_day = 9000;
    maize.temp_min_milli_c = 10000;
    maize.temp_max_milli_c = 35000;
    check(ag::set_plot170(&state, "city_rainfed", maize)
              .empty(),
          "atomic crop definition edit accepted");
    const ag::FarmEvaluation170 evaluation =
        ag::evaluate_farm170(state, "city_rainfed");
    check(!evaluation.withheld &&
              evaluation.mean_growth_stage_milli == 4000 &&
              evaluation.total_water_need_milli_mm_day ==
                  6000 &&
              evaluation.mean_light_need_milli_hours_day ==
                  9000,
          "crop aggregates follow authored crop");
    // Farm ambient outside the maize window is
    // refused whole.
    const std::string before_params =
        ag::serialize170(state);
    const std::string error = ag::set_farm_params170(
        &state, "city_rainfed", ag::FarmKind170::Rainfed,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside crop window refused by name");
    check(ag::serialize170(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under drought: the farm
  // figure is not guessed.
  {
    ag::State170 state = clean_state();
    state.farms[0].plots[3].soil_moisture_milli_permille =
        10000;
    const ag::FarmEvaluation170 evaluation =
        ag::evaluate_farm170(state, "city_rainfed");
    check(evaluation.withheld &&
              contains(evaluation.status, "DroughtRisk"),
          "drought evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  ag::State170 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(ag::serialize170(state) == before, what);
  };

  check(ag::add_farm170(&state, clean_farm("extra_farm"))
            .empty() &&
            state.farms.size() == 3,
        "add farm");
  {
    const std::string before = ag::serialize170(state);
    const std::string error =
        ag::add_farm170(&state, clean_farm("extra_farm"));
    check(contains(error, "DuplicateFarmId"),
          "add duplicate farm refused by name");
    unchanged(before, "refused add farm byte-identical");
  }
  check(ag::rename_farm_id170(&state, "extra_farm",
                              "renamed_farm")
                .empty() &&
            state.find_farm("renamed_farm") != nullptr,
        "rename farm id");
  check(ag::set_farm_name170(&state, "renamed_farm",
                             "Renamed Farm")
            .empty(),
        "set farm name");
  {
    const std::string before = ag::serialize170(state);
    check(contains(ag::set_farm_name170(&state, "renamed_farm",
                                        ""),
                   "EmptyFarmName"),
          "empty farm name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic farm kind + parameters: rainfed to
  // hydroponic in one edit, no intermediate conflict.
  check(ag::set_farm_params170(
            &state, "renamed_farm", ag::FarmKind170::Hydroponic,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set farm params atomically");
  {
    const std::string before = ag::serialize170(state);
    // Irrigated pressure would strand every
    // channel rating under it: refused whole.
    const std::string error = ag::set_farm_params170(
        &state, "renamed_farm", ag::FarmKind170::Irrigated,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding channel ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = ag::set_farm_params170(
        &state, "renamed_farm", ag::FarmKind170::Hydroponic,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "WaterImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(ag::remove_farm170(&state, "no_such_farm"),
                 "FarmUnknown"),
        "remove unknown farm refused by name");
  check(ag::remove_farm170(&state, "renamed_farm").empty() &&
            state.farms.size() == 2,
        "remove farm");

  // Plot edits.
  check(ag::add_plot170(&state, "city_rainfed",
                       ag::make_plot170(
                           "spare_pump", "Spare pump",
                           ag::PlotKind170::Pump, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated plot refused (would diagnose)");
  {
    const std::string before = ag::serialize170(state);
    ag::Plot170 bad = *state.farms[0].find_plot("source_node");
    bad.net_flow_milli_m3_day = -1000000;
    check(contains(ag::set_plot170(&state, "city_rainfed",
                                  bad),
                   "TopologyConflict"),
          "water_source negative net flow edit refused");
    unchanged(before, "refused set plot byte-identical");
    ag::Plot170 over = *state.farms[0].find_plot("reservoir_node");
    over.stored_water_milli_m3 = 9000000;
    check(contains(ag::set_plot170(&state, "city_rainfed",
                                  over),
                   "CapacityExceeded"),
          "stored over water capacity edit refused");
    unchanged(before, "refused reservoir edit byte-identical");
  }
  {
    ag::Plot170 store = *state.farms[0].find_plot("reservoir_node");
    store.net_flow_milli_m3_day = 500000;  // release
    check(ag::set_plot170(&state, "city_rainfed", store)
              .empty(),
          "reservoir release edit accepted");
    store.net_flow_milli_m3_day = -500000;  // fill again
    check(ag::set_plot170(&state, "city_rainfed", store)
              .empty(),
          "reservoir fill edit accepted");
  }
  check(ag::rename_plot_id170(&state, "city_rainfed",
                             "meter_node", "meter_main")
                .empty() &&
            state.farms[0].find_plot("meter_main") != nullptr &&
            state.farms[0].channels[4].to_plot == "meter_main",
        "rename plot rewrites channel references");
  check(contains(ag::remove_plot170(&state, "city_rainfed",
                                   "hub_node"),
                 "EditCreatesDiagnostic"),
        "remove touched plot refused by name");
  check(contains(ag::rename_plot_id170(&state,
                                      "city_rainfed",
                                      "ghost_plot", "x_plot"),
                 "PlotUnknown"),
        "rename unknown plot refused by name");

  // Channel edits.
  {
    const std::string before = ag::serialize170(state);
    ag::Channel170 bad = *state.farms[0].find_channel("source_main");
    bad.pressure_rating_milli_kpa = 400;
    check(contains(ag::set_channel170(&state, "city_rainfed",
                                   bad),
                   "TopologyConflict"),
          "rating under irrigation pressure edit refused");
    unchanged(before, "refused set channel byte-identical");
    ag::Channel170 lossy = *state.farms[0].find_channel("source_main");
    lossy.seepage_milli_m3_day = 900000;
    check(contains(ag::set_channel170(&state, "city_rainfed",
                                   lossy),
                   "SeepageConflict"),
          "seepage disagreement edit refused");
    unchanged(before, "refused seepage edit byte-identical");
  }
  check(ag::add_channel170(&state, "city_rainfed",
                        ag::make_channel170(
                            "hub_sluice_link", "hub_sluice_link",
                            ag::ChannelKind170::Connector,
                            ag::Lining170::SteelPipe, "hub_node",
                            "sluice_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector channel");
  check(ag::rename_channel_id170(&state, "city_rainfed",
                              "hub_sluice_link", "hub_sluice_connector")
            .empty(),
        "rename channel id");
  check(ag::swap_channel170(&state, "city_rainfed",
                         "source_main", "hub_sluice_connector")
            .empty(),
        "swap channels");
  check(ag::remove_channel170(&state, "city_rainfed",
                           "hub_sluice_connector")
            .empty(),
        "remove channel");
  check(contains(ag::remove_channel170(&state,
                                    "city_rainfed",
                                    "no_such_channel"),
                 "ChannelUnknown"),
        "remove unknown channel refused by name");

  // Authored bounds.
  check(ag::set_capacity170(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = ag::serialize170(state);
    check(contains(ag::set_capacity170(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(ag::set_limits170(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "plot bound under plots refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(ag::set_limits170(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  ag::State170 demo;
  check(ag::load_demo170(&demo).empty() &&
            ag::diagnostic_count170(demo) == 6,
        "load demo");
  check(ag::set_farm_name170(&demo, "city_rainfed",
                             "City Rainfed")
            .empty(),
        "unrelated edit with diagnostics present");
  check(ag::clear170(&demo).empty() && demo.farms.empty(),
        "clear");
  check(contains(ag::add_farm170(nullptr, clean_farm("x_farm")),
                 "NullTarget"),
        "add farm null refused by name");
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
  const ag::State170 demo = ag::make_demo_state170();
  const std::string text = ag::serialize170(demo);
  ag::State170 round;
  check(ag::deserialize170(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && ag::serialize170(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(ag::diagnostic_count170(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const ag::State170 clean = clean_state();
  ag::State170 clean_round;
  check(ag::deserialize170(ag::serialize170(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    ag::State170 target = clean_state();
    const std::string before = ag::serialize170(target);
    const std::string error = ag::deserialize170(bad, &target);
    check(contains(error, needle), what);
    check(ag::serialize170(target) == before, what);
  };
  malformed(replaced(text, "weftforge-agriculture170 1",
                     "weftforge-agriculture170 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "farms count=11",
                     "farms count=999"),
            "count_range", "farm count range refused");
  malformed(replaced(text, "farm_kind=irrigated",
                     "farm_kind=skyway"),
            "Malformed:farm_kind",
            "bad farm kind refused");
  malformed(replaced(text, "kind=water_source", "kind=void"),
            "Malformed:plot_kind", "bad plot kind refused");
  malformed(replaced(text, "lining=earthen", "lining=ice"),
            "Malformed:channel_lining",
            "bad lining refused");
  malformed(replaced(text, "name=north_irrigated",
                     "name=north%2firrigated"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_irrigated",
                     "name=north irrigated"),
            "Malformed:farm_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_irrigated",
                     "id=north..irrigated"),
            "FarmIdInvalid", "invalid farm id refused");
  malformed(replaced(text, "from_plot=source_node",
                     "from_plot=gen..plot"),
            "ChannelPlotInvalid",
            "invalid plot reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:channel_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_water_milli_m3=2000000",
                     "stored_water_milli_m3=02000000"),
            "Malformed:plot_stored_water",
            "noncanonical stored water refused");
  malformed(replaced(text, "crop=wheat", "crop=skyweed"),
            "Malformed:plot_crop", "bad crop refused");
  malformed(replaced(text, "growth_stage_milli=3000",
                     "growth_stage_milli=03000"),
            "Malformed:plot_growth_stage",
            "noncanonical growth stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(ag::deserialize170(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the agriculture170 section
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
        "frame ecology65 add species");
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

struct Frame170 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame170(Frame170& frame, UiContext& ui,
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
  const int height = 3600;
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

  Frame170 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  ag::State170& agriculture = frame.state.agriculture170;
  check(ag::load_demo170(&agriculture).empty(),
        "frame load authored demo");
  agriculture.last_status =
      "loaded authored demo (11 farm rows, 10 "
      "distinct, 60 plots, 50 channels, 6 named "
      "diagnostics; authored data only, nothing is "
      "grown or irrigated)";
  agriculture.last_error =
      "Agriculture170ParameterOutOfRange:entity=channel:"
      "subject=broken_channel:"
      "field=source_main:length_milli_km:"
      "channel=source_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame170(frame, ui, width, height);
  const ag::Probe170& probe =
      frame.result.agriculture170_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.farm_count == 11 && probe.plot_count == 60 &&
            probe.channel_count == 50 &&
            probe.total_daily_water_demand_milli_m3 ==
                380000000 &&
            probe.mean_daily_water_demand_milli_m3 ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.crop_plot_count == 10 &&
            probe.mean_growth_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.farm_rows.size() == 11 &&
            probe.channel_rows.size() == 55 &&
            probe.plot_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "agriculture170 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_growth_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "irrigation_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("agriculture170_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(ag::heal_first170(&agriculture, nullptr).empty(),
          "frame heal step");
  agriculture.last_error.clear();
  agriculture.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, recycled share clamped into the "
      "hydroponic window, crop water use rebalanced "
      "to water supply minus water losses, dangling "
      "spur_ditch repointed at the water_source plot, "
      "placeholder connector channel authored between "
      "components, duplicate farm dropped; runtime "
      "growth simulation NOT_DONE, irrigation "
      "simulation NOT_DONE)";
  render_frame170(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.farm_count == 10 && probe.plot_count == 60 &&
            probe.channel_count == 51 &&
            probe.total_daily_water_demand_milli_m3 ==
                380000000 &&
            probe.mean_daily_water_demand_milli_m3 ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.farm_rows[1].farm_id == "city_rainfed" &&
            probe.farm_rows[1].kind == "rainfed" &&
            probe.farm_rows[1].status == "ok" &&
            probe.channel_rows[0].farm_id ==
                "north_irrigated" &&
            probe.channel_rows[0].channel_id ==
                "source_main" &&
            probe.channel_rows[0].kind == "main_canal" &&
            probe.plot_rows[3].crop == "wheat",
        "healed agriculture170 stands in frame, rows read");
  (void)capture("agriculture170_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  ag::SectionResult170 null_section =
      ag::render_section170(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "agriculture170 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance170-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_crop_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor170 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
