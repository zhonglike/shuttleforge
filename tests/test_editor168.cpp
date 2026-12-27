// One-hundred-sixty-eighth cut B group: editor
// power / resource network upgrade data layer
// (editor_power168.h), mounted as a section of
// the existing Building panel (panels79
// draw_building over building65, below the
// building65 component rows / selected component
// editor / report / footprint map and the
// building164 definition section; no new panel
// exists in the registry and the power
// definitions sit beside the buildings they
// feed).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - grid definitions (id, name, category
//     transmission/distribution/microgrid/
//     residential/islanded/hvdc/commercial/
//     emergency, nominal-voltage / service-area /
//     frequency / daily-demand / daily-capacity /
//     generation / consumption / losses /
//     renewable-share / temperature parameters
//     with stated legal domains, category
//     agreement, exact generation-consumption-
//     losses conservation), bus tables (junction/
//     meter/transformer/switch/substation/
//     generator/load/storage kinds, milli
//     coordinates, signed dispatch sign rules,
//     storage stored-energy / energy-capacity
//     constraints) and line tables (trunk/feeder/
//     tie/transformer_link/underground/spur
//     kinds, copper/aluminum/acsr/steel/dc_cable/
//     busbar conductors, from/to buses, length /
//     circuit-count / conductor-section /
//     voltage-rating / loss-share / load /
//     capacity / loss, loss agreement) as
//     component / connectivity pure functions
//     withheld by name;
//   - named diagnostics (duplicate grid id,
//     empty name, parameter out of range,
//     category conflict, duplicate bus id,
//     duplicate line, topology conflict, loss
//     conflict, power imbalance, dangling bus,
//     isolated bus, disconnected component,
//     authored capacity) healed one at a time,
//     strictly reducing, until summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Building panel frames (the real
//     draw_building with the power168 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime power flow NOT_DONE,
// dispatch simulation NOT_DONE, persistence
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
//   tests/test_editor168.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance168-20261227).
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

#include "weftforge/editor/editor_building65.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_power168.h"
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

namespace pw = wf::editor::power168;
namespace b65 = wf::editor::building65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const pw::Diagnostic168* diag_of(
    const std::vector<pw::Diagnostic168>& diagnostics,
    pw::DiagnosticKind168 kind, const char* subject) {
  for (const pw::Diagnostic168& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean distribution grid: six buses, five
// lines, total length 23000 milli km,
// connectivity 880 permille.
pw::Grid168 clean_grid(const char* id) {
  pw::Grid168 grid = pw::make_grid168(
      id, id, pw::Category168::Distribution, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  grid.buses.push_back(pw::make_bus168(
      "gen_bus", "Generator bus", pw::BusKind168::Generator,
      -12000000, 0, 10000, 5000000, 4000000));
  grid.buses.push_back(pw::make_bus168(
      "sub_bus", "Substation bus", pw::BusKind168::Substation,
      -4000000, 0, 10000, 6000000, 0));
  grid.buses.push_back(pw::make_bus168(
      "xfmr_bus", "Transformer bus",
      pw::BusKind168::Transformer, 0, 0, 10000, 4000000, 0));
  grid.buses.push_back(pw::make_bus168(
      "load_bus", "Load bus", pw::BusKind168::Load, 6000000,
      0, 10000, 3000000, -2500000));
  grid.buses.push_back(pw::make_bus168(
      "store_bus", "Storage bus", pw::BusKind168::Storage,
      -4000000, 6000000, 10000, 1000000, -500000, 2000000,
      4000000));
  grid.buses.push_back(pw::make_bus168(
      "meter_bus", "Meter bus", pw::BusKind168::Meter,
      10000000, 0, 10000, 1000000, 0));
  const auto line = [&grid](const char* line_id,
                            pw::LineKind168 kind,
                            pw::Conductor168 conductor,
                            const char* from, const char* to,
                            std::int64_t length) {
    grid.lines.push_back(pw::make_line168(
        line_id, line_id, kind, conductor, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  line("gen_trunk", pw::LineKind168::Trunk,
       pw::Conductor168::Copper, "gen_bus", "sub_bus", 12000);
  line("xfmr_link", pw::LineKind168::TransformerLink,
       pw::Conductor168::Aluminum, "sub_bus", "xfmr_bus", 2000);
  line("load_feed", pw::LineKind168::Feeder,
       pw::Conductor168::Copper, "xfmr_bus", "load_bus", 5000);
  line("store_tie", pw::LineKind168::Tie,
       pw::Conductor168::Acsr, "sub_bus", "store_bus", 3000);
  line("meter_spur", pw::LineKind168::Spur,
       pw::Conductor168::Copper, "load_bus", "meter_bus", 1000);
  return grid;
}

// A clean two-grid state.
pw::State168 clean_state() {
  pw::State168 state;
  state.grids.push_back(clean_grid("city_distribution"));
  state.grids.push_back(clean_grid("ring_distribution"));
  return state;
}

void test_verdict_and_demo() {
  check(!pw::kRealWindowVerified && !pw::kRealClickVerified &&
            !pw::kGpuVerified && !pw::kRegisteredAsPanel &&
            pw::kEmbeddedInBuildingPanel &&
            pw::kEditorAppMounted &&
            !pw::kRuntimePowerFlowDone &&
            !pw::kDispatchSimulationDone &&
            !pw::kPersistenceDone && pw::kAuthoredPowerOnly &&
            pw::kAppPanelCount168 == 68 &&
            pw::kI18nEntryCount168 == 114 &&
            pw::kCjkMergeCount168 == 359 &&
            !pw::kA3Authorized && !pw::kBeyondUeClaimed,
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
  check(contains(pw::claim_runtime_power_flow168(),
                 "RuntimePowerFlowRefused") &&
            contains(pw::claim_runtime_power_flow168(),
                     "NOT_DONE") &&
            contains(pw::claim_dispatch_simulation168(),
                     "DispatchSimulationRefused") &&
            contains(pw::claim_dispatch_simulation168(),
                     "NOT_DONE") &&
            contains(pw::claim_persistence168(),
                     "PersistenceRefused") &&
            contains(pw::claim_real_window168(),
                     "RealWindowRefused") &&
            contains(pw::claim_real_window168(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const pw::State168 demo = pw::make_demo_state168();
  check(pw::validate_state168(demo).empty(),
        "demo structurally valid");
  const pw::Summary168 summary = pw::summary168(demo);
  check(summary.grid_count == 11 &&
            summary.distinct_grid_count == 10 &&
            summary.bus_count == 60 &&
            summary.line_count == 50,
        "demo counts");
  check(summary.total_daily_demand_milli_kwh == 380000000 &&
            summary.mean_daily_demand_milli_kwh == 38000000 &&
            summary.total_service_area_milli_km2 == 51050000 &&
            summary.mean_service_area_milli_km2 == 5105000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_generation_milli_kwh_day ==
                442000000 &&
            summary.total_consumption_milli_kwh_day ==
                380000000 &&
            summary.total_losses_milli_kwh_day == 52000000 &&
            summary.total_stored_energy_milli_kwh == 20000000 &&
            summary.total_energy_capacity_milli_kwh ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_grid_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.grid_diag_count == 4 &&
            summary.bus_diag_count == 0 &&
            summary.line_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<pw::Diagnostic168> diagnostics =
      pw::diagnostics168(demo);
  check(diag_of(diagnostics,
                pw::DiagnosticKind168::ParameterOutOfRange,
                "broken_line") != nullptr &&
            diag_of(diagnostics,
                    pw::DiagnosticKind168::CategoryConflict,
                    "renewableless_microgrid") != nullptr &&
            diag_of(diagnostics,
                    pw::DiagnosticKind168::PowerImbalance,
                    "imbalanced_distribution") != nullptr &&
            diag_of(diagnostics,
                    pw::DiagnosticKind168::DanglingBus,
                    "dangling_distribution") != nullptr &&
            diag_of(diagnostics,
                    pw::DiagnosticKind168::DisconnectedComponent,
                    "disconnected_distribution") != nullptr &&
            diag_of(diagnostics,
                    pw::DiagnosticKind168::DuplicateGridId,
                    "north_transmission") != nullptr,
        "demo six named diagnostics");
  check(contains(pw::describe168(demo), "registry=68") &&
            contains(pw::describe168(demo),
                     "runtime_power_flow=NOT_DONE") &&
            contains(pw::describe168(demo),
                     "dispatch_simulation=NOT_DONE") &&
            contains(pw::describe168(demo),
                     "persistence=NOT_DONE") &&
            contains(pw::describe168(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  pw::State168 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string line;
    check(pw::heal_first168(&healed, &line).empty(),
          "demo heal step");
    check(contains(line, "disclosed placeholder"),
          "demo heal disclosed");
    check(pw::diagnostic_count168(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const pw::Summary168 healed_summary = pw::summary168(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.grid_count == 10 &&
            healed_summary.bus_count == 60 &&
            healed_summary.line_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_consumption_milli_kwh_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_grid_count == 0,
        "demo healed known totals");
  check(contains(pw::heal_first168(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(pw::heal_first168(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const pw::State168 clean = clean_state();
  check(pw::diagnostic_count168(clean) == 0,
        "clean state no diagnostics");
  const pw::GridEvaluation168 evaluation =
      pw::evaluate_grid168(clean, "city_distribution");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.bus_count == 6 &&
            evaluation.line_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.junction_count == 0 &&
            evaluation.generator_count == 1 &&
            evaluation.load_count == 1 &&
            evaluation.storage_count == 1 &&
            evaluation.total_dispatch_milli_kw == 1000000 &&
            evaluation.total_stored_energy_milli_kwh ==
                2000000 &&
            evaluation.total_energy_capacity_milli_kwh ==
                4000000 &&
            evaluation.storage_charge_permille == 500 &&
            evaluation.distinct_bus_kind_count == 6 &&
            evaluation.distinct_line_kind_count == 5 &&
            evaluation.distinct_conductor_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_line_load_milli_kw == 5000000 &&
            evaluation.total_line_capacity_milli_kw ==
                10000000 &&
            evaluation.mean_voltage_rating_milli_kv == 10000 &&
            evaluation.mean_circuit_count_milli == 2000 &&
            evaluation.energy_residual_milli_kwh_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630,
        "clean evaluation known values");
  const pw::Grid168& grid = clean.grids[0];
  check(pw::bus_degree168(grid, "sub_bus") == 3 &&
            pw::bus_degree168(grid, "meter_bus") == 1 &&
            pw::bus_degree168(grid, "ghost_bus") == 0 &&
            pw::component_count168(grid) == 1 &&
            pw::line_kind_count168(grid,
                                   pw::LineKind168::Feeder) ==
                1 &&
            pw::bus_kind_count168(grid,
                                  pw::BusKind168::Storage) ==
                1,
        "degree and kind counts");
  check(pw::expected_loss168(grid.lines[0]) == 20000,
        "expected loss load times loss share");

  const pw::State168 demo = pw::make_demo_state168();
  const pw::GridEvaluation168 north =
      pw::evaluate_grid168(demo, "north_transmission");
  check(north.withheld &&
            contains(north.status, "DuplicateGridId") &&
            north.connectivity_permille == 820,
        "duplicate grid evaluation withheld by name");
  const pw::GridEvaluation168 split = pw::evaluate_grid168(
      demo, "disconnected_distribution");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const pw::GridEvaluation168 dc =
      pw::evaluate_grid168(demo, "dc_link");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_charge_permille == 500,
        "hvdc evaluation clean known values");
  const pw::GridEvaluation168 unknown =
      pw::evaluate_grid168(demo, "no_such_grid");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownGrid"),
        "unknown grid withheld by name");
  const std::vector<pw::GridRow168> rows =
      pw::grid_rows168(demo);
  check(rows.size() == 11 &&
            rows[0].grid_id == "north_transmission" &&
            rows[0].category == "transmission" &&
            rows[10].status == "DuplicateGridId",
        "grid rows read");
  const std::vector<pw::LineRow168> line_rows =
      pw::line_rows168(demo);
  check(line_rows.size() == 55 &&
            line_rows[0].line_id == "gen_trunk" &&
            line_rows[0].from_bus == "gen_bus",
        "line rows read");
  // An empty name does not withhold a figure.
  pw::State168 unnamed = clean_state();
  unnamed.grids[0].name = "";
  const pw::GridEvaluation168 unnamed_eval =
      pw::evaluate_grid168(unnamed, "city_distribution");
  check(!unnamed_eval.withheld &&
            pw::diagnostic_count168(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(pw::State168 state,
                 pw::DiagnosticKind168 kind, const char* what) {
  const std::size_t before = pw::diagnostic_count168(state);
  check(before >= 1, what);
  bool found = false;
  for (const pw::Diagnostic168& diagnostic :
       pw::diagnostics168(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string line;
  check(pw::heal_first168(&state, &line).empty(), what);
  check(pw::diagnostic_count168(state) < before, what);
  check(contains(line, pw::diagnostic_kind_name168(kind)),
        what);
  check(contains(line, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = pw::DiagnosticKind168;
  {
    pw::State168 state = clean_state();
    state.grids.push_back(state.grids[0]);
    expect_heal(state, Kind::DuplicateGridId,
                "duplicate grid id named and healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].name = "  ";
    expect_heal(state, Kind::EmptyGridName,
                "empty grid name named and healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].frequency_milli_hz = 200000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "grid frequency out of range named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[0].voltage_milli_kv = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "bus voltage out of range named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "line length out of range named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].category = pw::Category168::Microgrid;
    state.grids[0].renewable_share_milli_permille = 0;
    expect_heal(state, Kind::CategoryConflict,
                "microgrid renewable window named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].category = pw::Category168::Hvdc;
    state.grids[0].frequency_milli_hz = 50000;
    expect_heal(state, Kind::CategoryConflict,
                "hvdc nonzero frequency named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses.push_back(state.grids[0].buses[0]);
    expect_heal(state, Kind::DuplicateBusId,
                "duplicate bus id named and healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines.push_back(state.grids[0].lines[0]);
    expect_heal(state, Kind::DuplicateLine,
                "duplicate line id named and healed");
  }
  {
    pw::State168 state = clean_state();
    pw::Line168 copy = state.grids[0].lines[0];
    copy.id = "gen_trunk_copy";
    state.grids[0].lines.push_back(copy);
    expect_heal(state, Kind::DuplicateLine,
                "duplicate line signature named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].category = pw::Category168::Transmission;
    state.grids[0].nominal_voltage_milli_kv = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "feeder/rating in transmission named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].conductor =
        pw::Conductor168::DcCable;
    expect_heal(state, Kind::TopologyConflict,
                "dc cable outside hvdc named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].category = pw::Category168::Islanded;
    state.grids[0].service_area_milli_km2 = 100000;
    state.grids[0].lines[0].voltage_rating_milli_kv = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "islanded rating cap named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].category = pw::Category168::Emergency;
    state.grids[0].renewable_share_milli_permille = 300000;
    state.grids[0].service_area_milli_km2 = 50000;
    state.grids[0].lines[0].voltage_rating_milli_kv = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "emergency rating cap named/healed");
  }
  {
    pw::State168 state = clean_state();
    for (pw::Line168& line : state.grids[0].lines)
      line.conductor = pw::Conductor168::DcCable;
    state.grids[0].category = pw::Category168::Hvdc;
    state.grids[0].frequency_milli_hz = 0;
    state.grids[0].nominal_voltage_milli_kv = 100000;
    for (pw::Line168& line : state.grids[0].lines) {
      line.voltage_rating_milli_kv = 100000;
      line.loss_share_milli_permille = 50000;
      line.loss_milli_kw = 50000;
    }
    state.grids[0].lines[2].kind = pw::LineKind168::Trunk;
    expect_heal(state, Kind::TopologyConflict,
                "hvdc loss share cap named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].circuit_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional circuits named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[1].to_bus = "sub_bus";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop line named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].voltage_rating_milli_kv = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under nominal named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[1].to_bus = "load_bus";
    expect_heal(state, Kind::TopologyConflict,
                "transformer link without transformer "
                "named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[4].kind = pw::LineKind168::Underground;
    expect_heal(state, Kind::TopologyConflict,
                "underground without switch/substation "
                "named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines.push_back(pw::make_line168(
        "meter_tie", "meter_tie", pw::LineKind168::Tie,
        pw::Conductor168::Copper, "sub_bus", "meter_bus",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses.push_back(pw::make_bus168(
        "junction_bus", "Junction bus",
        pw::BusKind168::Junction, 0, 3000000, 10000, 1000000,
        0));
    state.grids[0].lines.push_back(pw::make_line168(
        "junction_tie", "junction_tie", pw::LineKind168::Tie,
        pw::Conductor168::Copper, "sub_bus", "junction_bus",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "junction degree below two named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[0].dispatch_milli_kw = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "generator negative dispatch named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[3].dispatch_milli_kw = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "load positive dispatch named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[1].dispatch_milli_kw = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive bus dispatch named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[3].stored_energy_milli_kwh = 1000000;
    state.grids[0].buses[3].energy_capacity_milli_kwh =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored energy on load bus named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[4].stored_energy_milli_kwh = 0;
    state.grids[0].buses[4].energy_capacity_milli_kwh = 0;
    expect_heal(state, Kind::TopologyConflict,
                "storage dispatch without energy capacity "
                "named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[0].dispatch_milli_kw = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "dispatch over power capacity named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[4].stored_energy_milli_kwh = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over energy capacity named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].loss_milli_kw = 900000;
    expect_heal(state, Kind::LossConflict,
                "loss disagreement named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].generation_milli_kwh_day = 90000000;
    expect_heal(state, Kind::PowerImbalance,
                "power imbalance named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines.push_back(pw::make_line168(
        "ghost_spur", "ghost_spur", pw::LineKind168::Spur,
        pw::Conductor168::Copper, "sub_bus", "ghost_bus",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingBus,
                "dangling bus named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].buses.push_back(pw::make_bus168(
        "spare_bus", "Spare bus", pw::BusKind168::Switch, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedBus,
                "isolated bus named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[3].from_bus = "load_bus";
    state.grids[0].lines[3].to_bus = "store_bus";
    state.grids[0].lines[4].from_bus = "store_bus";
    state.grids[0].lines[4].to_bus = "meter_bus";
    state.grids[0].lines.erase(state.grids[0].lines.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "grid rows over capacity named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.max_buses_per_grid = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "buses over authored bound named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.max_lines_per_grid = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "lines over authored bound named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.max_total_length_per_grid = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].daily_demand_milli_kwh = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    pw::State168 state = clean_state();
    state.grids[0].lines[0].load_milli_kw = 3000000;
    state.grids[0].lines[0].loss_milli_kw = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "line load over capacity named/healed");
  }
  // Storage charge and discharge are both authored
  // clean; only the sign rules above bind.
  {
    pw::State168 state = clean_state();
    state.grids[0].buses[4].dispatch_milli_kw = 500000;
    check(pw::diagnostic_count168(state) == 0,
          "storage discharge authored clean");
    state.grids[0].buses[4].dispatch_milli_kw = -500000;
    check(pw::diagnostic_count168(state) == 0,
          "storage charge authored clean");
  }
}

void test_edits_and_refusals() {
  pw::State168 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(pw::serialize168(state) == before, what);
  };

  check(pw::add_grid168(&state, clean_grid("extra_grid"))
            .empty() &&
            state.grids.size() == 3,
        "add grid");
  {
    const std::string before = pw::serialize168(state);
    const std::string error =
        pw::add_grid168(&state, clean_grid("extra_grid"));
    check(contains(error, "DuplicateGridId"),
          "add duplicate grid refused by name");
    unchanged(before, "refused add grid byte-identical");
  }
  check(pw::rename_grid_id168(&state, "extra_grid",
                              "renamed_grid")
                .empty() &&
            state.find_grid("renamed_grid") != nullptr,
        "rename grid id");
  check(pw::set_grid_name168(&state, "renamed_grid",
                             "Renamed Grid")
            .empty(),
        "set grid name");
  {
    const std::string before = pw::serialize168(state);
    check(contains(pw::set_grid_name168(&state, "renamed_grid",
                                        ""),
                   "EmptyGridName"),
          "empty grid name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic category + parameters: distribution to
  // microgrid in one edit, no intermediate conflict.
  check(pw::set_grid_params168(
            &state, "renamed_grid", pw::Category168::Microgrid,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set grid params atomically");
  {
    const std::string before = pw::serialize168(state);
    // Transmission nominal voltage would strand every
    // line rating under nominal: refused whole.
    const std::string error = pw::set_grid_params168(
        &state, "renamed_grid", pw::Category168::Transmission,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding line ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = pw::set_grid_params168(
        &state, "renamed_grid", pw::Category168::Microgrid,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "PowerImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(pw::remove_grid168(&state, "no_such_grid"),
                 "GridUnknown"),
        "remove unknown grid refused by name");
  check(pw::remove_grid168(&state, "renamed_grid").empty() &&
            state.grids.size() == 2,
        "remove grid");

  // Bus edits.
  check(pw::add_bus168(&state, "city_distribution",
                       pw::make_bus168(
                           "spare_switch", "Spare switch",
                           pw::BusKind168::Switch, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated bus refused (would diagnose)");
  {
    const std::string before = pw::serialize168(state);
    pw::Bus168 bad = *state.grids[0].find_bus("gen_bus");
    bad.dispatch_milli_kw = -1000000;
    check(contains(pw::set_bus168(&state, "city_distribution",
                                  bad),
                   "TopologyConflict"),
          "generator negative dispatch edit refused");
    unchanged(before, "refused set bus byte-identical");
    pw::Bus168 over = *state.grids[0].find_bus("store_bus");
    over.stored_energy_milli_kwh = 9000000;
    check(contains(pw::set_bus168(&state, "city_distribution",
                                  over),
                   "CapacityExceeded"),
          "stored over energy capacity edit refused");
    unchanged(before, "refused storage edit byte-identical");
  }
  {
    pw::Bus168 store = *state.grids[0].find_bus("store_bus");
    store.dispatch_milli_kw = 500000;  // discharge
    check(pw::set_bus168(&state, "city_distribution", store)
              .empty(),
          "storage discharge edit accepted");
    store.dispatch_milli_kw = -500000;  // charge again
    check(pw::set_bus168(&state, "city_distribution", store)
              .empty(),
          "storage charge edit accepted");
  }
  check(pw::rename_bus_id168(&state, "city_distribution",
                             "meter_bus", "meter_main")
                .empty() &&
            state.grids[0].find_bus("meter_main") != nullptr &&
            state.grids[0].lines[4].to_bus == "meter_main",
        "rename bus rewrites line references");
  check(contains(pw::remove_bus168(&state, "city_distribution",
                                   "sub_bus"),
                 "EditCreatesDiagnostic"),
        "remove touched bus refused by name");
  check(contains(pw::rename_bus_id168(&state,
                                      "city_distribution",
                                      "ghost_bus", "x_bus"),
                 "BusUnknown"),
        "rename unknown bus refused by name");

  // Line edits.
  {
    const std::string before = pw::serialize168(state);
    pw::Line168 bad = *state.grids[0].find_line("gen_trunk");
    bad.voltage_rating_milli_kv = 400;
    check(contains(pw::set_line168(&state, "city_distribution",
                                   bad),
                   "TopologyConflict"),
          "rating under nominal edit refused");
    unchanged(before, "refused set line byte-identical");
    pw::Line168 lossy = *state.grids[0].find_line("gen_trunk");
    lossy.loss_milli_kw = 900000;
    check(contains(pw::set_line168(&state, "city_distribution",
                                   lossy),
                   "LossConflict"),
          "loss disagreement edit refused");
    unchanged(before, "refused loss edit byte-identical");
  }
  check(pw::add_line168(&state, "city_distribution",
                        pw::make_line168(
                            "sub_meter_tie", "sub_meter_tie",
                            pw::LineKind168::Tie,
                            pw::Conductor168::Steel, "sub_bus",
                            "xfmr_bus", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel tie line");
  check(pw::rename_line_id168(&state, "city_distribution",
                              "sub_meter_tie", "sub_xfmr_tie")
            .empty(),
        "rename line id");
  check(pw::swap_line168(&state, "city_distribution",
                         "gen_trunk", "sub_xfmr_tie")
            .empty(),
        "swap lines");
  check(pw::remove_line168(&state, "city_distribution",
                           "sub_xfmr_tie")
            .empty(),
        "remove line");
  check(contains(pw::remove_line168(&state,
                                    "city_distribution",
                                    "no_such_line"),
                 "LineUnknown"),
        "remove unknown line refused by name");

  // Authored bounds.
  check(pw::set_capacity168(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = pw::serialize168(state);
    check(contains(pw::set_capacity168(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(pw::set_limits168(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "bus bound under buses refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(pw::set_limits168(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  pw::State168 demo;
  check(pw::load_demo168(&demo).empty() &&
            pw::diagnostic_count168(demo) == 6,
        "load demo");
  check(pw::set_grid_name168(&demo, "city_distribution",
                             "City Distribution")
            .empty(),
        "unrelated edit with diagnostics present");
  check(pw::clear168(&demo).empty() && demo.grids.empty(),
        "clear");
  check(contains(pw::add_grid168(nullptr, clean_grid("x_grid")),
                 "NullTarget"),
        "add grid null refused by name");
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
  const pw::State168 demo = pw::make_demo_state168();
  const std::string text = pw::serialize168(demo);
  pw::State168 round;
  check(pw::deserialize168(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && pw::serialize168(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(pw::diagnostic_count168(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const pw::State168 clean = clean_state();
  pw::State168 clean_round;
  check(pw::deserialize168(pw::serialize168(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    pw::State168 target = clean_state();
    const std::string before = pw::serialize168(target);
    const std::string error = pw::deserialize168(bad, &target);
    check(contains(error, needle), what);
    check(pw::serialize168(target) == before, what);
  };
  malformed(replaced(text, "weftforge-power168 1",
                     "weftforge-power168 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "grids count=11",
                     "grids count=999"),
            "count_range", "grid count range refused");
  malformed(replaced(text, "category=transmission",
                     "category=skyway"),
            "Malformed:grid_category",
            "bad category refused");
  malformed(replaced(text, "kind=generator", "kind=void"),
            "Malformed:bus_kind", "bad bus kind refused");
  malformed(replaced(text, "conductor=acsr", "conductor=ice"),
            "Malformed:line_conductor",
            "bad conductor refused");
  malformed(replaced(text, "name=north_transmission",
                     "name=north%2ftransmission"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_transmission",
                     "name=north transmission"),
            "Malformed:grid_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_transmission",
                     "id=north..transmission"),
            "GridIdInvalid", "invalid grid id refused");
  malformed(replaced(text, "from_bus=gen_bus",
                     "from_bus=gen..bus"),
            "LineBusInvalid",
            "invalid bus reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:line_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_energy_milli_kwh=2000000",
                     "stored_energy_milli_kwh=02000000"),
            "Malformed:bus_stored_energy",
            "noncanonical stored energy refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(pw::deserialize168(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_building with the power168 section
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

b65::BuildingPanel sample_panel() {
  b65::BuildingPanel panel;
  b65::Component foundation;
  foundation.id = "foundation";
  foundation.kind = b65::ComponentKind::Foundation;
  foundation.material = b65::Material::Stone;
  foundation.size_x = 4;
  foundation.size_y = 1;
  foundation.size_z = 4;
  check(b65::add_component(&panel, foundation).empty(),
        "frame building65 add foundation");
  b65::Component wall;
  wall.id = "wall_north";
  wall.kind = b65::ComponentKind::Wall;
  wall.material = b65::Material::Wood;
  wall.cell_y = 1;
  wall.size_x = 4;
  wall.size_y = 3;
  wall.size_z = 1;
  wall.support_id = "foundation";
  check(b65::add_component(&panel, wall).empty(),
        "frame building65 add wall");
  b65::Component roof;
  roof.id = "roof";
  roof.kind = b65::ComponentKind::Roof;
  roof.material = b65::Material::Thatch;
  roof.cell_y = 4;
  roof.size_x = 4;
  roof.size_y = 1;
  roof.size_z = 1;
  roof.support_id = "wall_north";
  check(b65::add_component(&panel, roof).empty(),
        "frame building65 add roof");
  check(b65::validate_panel(panel).empty() && !panel.built,
        "frame building65 panel validates, not built");
  return panel;
}

struct Frame168 {
  p79::BuildingState state;
  b65::BuildingPanel panel;
  p79::BuildingResult result;
};

void render_frame168(Frame168& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_building(
      "Building###building", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "building panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 4200;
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

  Frame168 frame;
  frame.panel = sample_panel();
  frame.state.selected_id = "wall_north";
  pw::State168& power = frame.state.power168;
  check(pw::load_demo168(&power).empty(),
        "frame load authored demo");
  power.last_status =
      "loaded authored demo (11 grid rows, 10 "
      "distinct, 60 buses, 50 lines, 6 named "
      "diagnostics; authored data only, nothing is "
      "dispatched or simulated)";
  power.last_error =
      "Power168ParameterOutOfRange:entity=line:"
      "subject=broken_line:"
      "field=gen_trunk:length_milli_km:"
      "line=gen_trunk:length_milli_km=0:"
      "range=1..10000000";
  render_frame168(frame, ui, width, height);
  const pw::Probe168& probe = frame.result.power168_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.draw.rows_shown == 3 &&
            frame.result.components_shown == 3 &&
            !frame.result.built &&
            frame.result.validation_error.empty() &&
            probe.grid_count == 11 && probe.bus_count == 60 &&
            probe.line_count == 50 &&
            probe.total_daily_demand_milli_kwh == 380000000 &&
            probe.mean_daily_demand_milli_kwh == 38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.diagnostic_count == 6 &&
            probe.grid_rows.size() == 11 &&
            probe.line_rows.size() == 55 &&
            probe.diagnostics.size() == 6 && probe.authored_only,
        "power168 section inside building panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_power_flow=NOT_DONE") &&
            contains(probe.footer,
                     "dispatch_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("power168_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en building panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(pw::heal_first168(&power, nullptr).empty(),
          "frame heal step");
  power.last_error.clear();
  power.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, renewable share clamped into the "
      "microgrid window, consumption rebalanced to "
      "generation minus losses, dangling spur "
      "repointed at the generator bus, placeholder "
      "tie line authored between components, "
      "duplicate grid dropped; runtime power flow "
      "NOT_DONE, dispatch simulation NOT_DONE)";
  render_frame168(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.grid_count == 10 && probe.bus_count == 60 &&
            probe.line_count == 51 &&
            probe.total_daily_demand_milli_kwh == 380000000 &&
            probe.mean_daily_demand_milli_kwh == 38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.grid_rows[1].grid_id == "city_distribution" &&
            probe.grid_rows[1].category == "distribution" &&
            probe.grid_rows[1].status == "ok" &&
            probe.line_rows[0].grid_id ==
                "north_transmission" &&
            probe.line_rows[0].line_id == "gen_trunk" &&
            probe.line_rows[0].kind == "trunk",
        "healed power168 stands in frame, rows read");
  (void)capture("power168_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::BuildingResult null_result = p79::draw_building(
      "Building###building", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "building panel null state refused by name");
  pw::SectionResult168 null_section =
      pw::render_section168(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "power168 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance168-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor168 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
