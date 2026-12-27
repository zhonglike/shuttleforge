// One-hundred-seventy-second cut B group: editor
// mining / resource-point upgrade data layer
// (editor_mining172.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// and the ecology165 biome definition section;
// no new panel exists in the registry and the
// mine definitions sit beside the mineral and
// mineral and zones they extract).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - mine definitions (id, name, kind
//     underground/open_pit/placer/quarry/
//     drilling_field/deep_shaft/block_cave/solution_mine,
//     ventilation-pressure / lease-area /
//     annual-inflow / daily-ore-demand /
//     daily-hoist-capacity / ore-extracted /
//     ore-shipped / tailings-losses /
//     backfill-share / temperature parameters
//     with stated legal domains, mine-kind
//     agreement, exact extracted-shipped-tailings ore
//     conservation), node tables (haulage_junction/
//     weighbridge/vent_gate/pump_station/crusher_hub/
//     shaft_head/extraction_face/stockpile kinds,
//     milli coordinates, ore_grade, signed
//     net ore flow sign rules, stockpile stockpiled-ore
//     / stockpile-capacity constraints, authored mineral
//     definitions with extraction stage / extraction need
//     / ventilation need / temperature window) and
//     haulage-drift link tables (main_drift/
//     lateral_drift/connector/vent_link/conveyor_link/
//     spur_drift kinds, concrete/steel_arch/
//     timber_set/rail_track/conveyor_belt/vent_duct
//     supports, from/to nodes, length / door-count
//     / drift-section / support-rating /
//     haulage_loss-share / flow / flow-capacity /
//     haulage_loss, haulage_loss agreement) as component /
//     connectivity / mineral pure functions withheld
//     by name;
//   - named diagnostics (duplicate mine id,
//     empty name, parameter out of range,
//     mine-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     haulage-loss conflict, ore imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, low-grade risk,
//     grade-anomaly, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (low-grade, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the mining172 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime extraction simulation
// NOT_DONE, haulage simulation NOT_DONE,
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
//   tests/test_editor172.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance172-20261227).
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
#include "weftforge/editor/editor_mining172.h"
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

namespace fi = wf::editor::mining172;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic172* diag_of(
    const std::vector<fi::Diagnostic172>& diagnostics,
    fi::DiagnosticKind172 kind, const char* subject) {
  for (const fi::Diagnostic172& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean open_pit mine: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Mine172 clean_mine(const char* id) {
  fi::Mine172 mine = fi::make_mine172(
      id, id, fi::MineKind172::OpenPit, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  mine.nodes.push_back(fi::make_node172(
      "shaft_head_node", "Shaft head", fi::NodeKind172::ShaftHead,
      -12000000, 0, 10000, 5000000, 4000000));
  mine.nodes.push_back(fi::make_node172(
      "crusher_node", "Crusher hub", fi::NodeKind172::CrusherHub,
      -4000000, 0, 10000, 6000000, 0));
  mine.nodes.push_back(fi::make_node172(
      "vent_gate_node", "Vent gate",
      fi::NodeKind172::VentGate, 0, 0, 10000, 4000000, 0));
  mine.nodes.push_back(fi::make_node172(
      "extraction_face", "Extraction face", fi::NodeKind172::ExtractionFace, 6000000,
      0, 350000, 3000000, -2500000));
  mine.nodes.push_back(fi::make_node172(
      "stockpile_node", "Stockpile", fi::NodeKind172::Stockpile,
      -4000000, 6000000, 10000, 1000000, -500000, 2000000,
      4000000));
  mine.nodes.push_back(fi::make_node172(
      "weighbridge_node", "Weighbridge", fi::NodeKind172::Weighbridge,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&mine](const char* link_id,
                            fi::LinkKind172 kind,
                            fi::Support172 support,
                            const char* from, const char* to,
                            std::int64_t length) {
    mine.links.push_back(fi::make_link172(
        link_id, link_id, kind, support, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("source_main", fi::LinkKind172::MainDrift,
       fi::Support172::Concrete, "shaft_head_node", "crusher_node", 12000);
  link("vent_link", fi::LinkKind172::VentLink,
       fi::Support172::SteelArch, "crusher_node", "vent_gate_node", 2000);
  link("face_haul", fi::LinkKind172::LateralDrift,
       fi::Support172::Concrete, "vent_gate_node", "extraction_face", 5000);
  link("stockpile_tie", fi::LinkKind172::ConnectorDrift,
       fi::Support172::TimberSet, "crusher_node", "stockpile_node", 3000);
  link("weighbridge_spur", fi::LinkKind172::SpurDrift,
       fi::Support172::Concrete, "extraction_face", "weighbridge_node", 1000);
  return mine;
}

// A clean two-mine state.
fi::State172 clean_state() {
  fi::State172 state;
  state.mines.push_back(clean_mine("coastal_open_pit"));
  state.mines.push_back(clean_mine("ring_open_pit"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeExtractionSimulationDone &&
            !fi::kHaulageSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredMiningOnly &&
            fi::kAppPanelCount172 == 68 &&
            fi::kI18nEntryCount172 == 114 &&
            fi::kCjkMergeCount172 == 359 &&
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
  check(contains(fi::claim_runtime_extraction_simulation172(),
                 "RuntimeExtractionSimulationRefused") &&
            contains(fi::claim_runtime_extraction_simulation172(),
                     "NOT_DONE") &&
            contains(fi::claim_haulage_simulation172(),
                     "HaulageSimulationRefused") &&
            contains(fi::claim_haulage_simulation172(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence172(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window172(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window172(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State172 demo = fi::make_demo_state172();
  check(fi::validate_state172(demo).empty(),
        "demo structurally valid");
  const fi::Summary172 summary = fi::summary172(demo);
  check(summary.mine_count == 11 &&
            summary.distinct_mine_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_ore_demand_milli_t == 380000000 &&
            summary.mean_daily_ore_demand_milli_t == 38000000 &&
            summary.total_lease_area_milli_ha == 41450000 &&
            summary.mean_lease_area_milli_ha == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_ore_extracted_milli_t_day ==
                442000000 &&
            summary.total_ore_shipped_milli_t_day ==
                380000000 &&
            summary.total_tailings_losses_milli_t_day == 52000000 &&
            summary.total_stockpiled_ore_milli_t == 20000000 &&
            summary.total_stockpile_capacity_milli_t ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_mine_count == 6 &&
            summary.extraction_face_count == 10 &&
            summary.mean_extraction_stage_milli == 3000 &&
            summary.total_extraction_need_milli_t_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.mine_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic172> diagnostics =
      fi::diagnostics172(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind172::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind172::MineKindConflict,
                    "backfillless_placer") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind172::OreImbalance,
                    "imbalanced_open_pit") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind172::DanglingNode,
                    "dangling_open_pit") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind172::DisconnectedComponent,
                    "disconnected_open_pit") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind172::DuplicateMineId,
                    "north_underground") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe172(demo), "registry=68") &&
            contains(fi::describe172(demo),
                     "runtime_extraction_simulation=NOT_DONE") &&
            contains(fi::describe172(demo),
                     "haulage_simulation=NOT_DONE") &&
            contains(fi::describe172(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe172(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State172 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first172(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count172(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary172 healed_summary = fi::summary172(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.mine_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_ore_shipped_milli_t_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_mine_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first172(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first172(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State172 clean = clean_state();
  check(fi::diagnostic_count172(clean) == 0,
        "clean state no diagnostics");
  const fi::MineEvaluation172 evaluation =
      fi::evaluate_mine172(clean, "coastal_open_pit");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.haulage_junction_count == 0 &&
            evaluation.shaft_head_count == 1 &&
            evaluation.extraction_face_count == 1 &&
            evaluation.stockpile_count == 1 &&
            evaluation.total_net_ore_flow_milli_t_day == 1000000 &&
            evaluation.total_stockpiled_ore_milli_t ==
                2000000 &&
            evaluation.total_stockpile_capacity_milli_t ==
                4000000 &&
            evaluation.stockpile_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_support_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_ore_flow_milli_t_day == 5000000 &&
            evaluation.total_link_haul_capacity_milli_t_day ==
                10000000 &&
            evaluation.mean_support_rating_milli_kpa == 10000 &&
            evaluation.mean_door_count_milli == 2000 &&
            evaluation.ore_residual_milli_m3_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_extraction_stage_milli == 3000 &&
            evaluation.total_extraction_need_milli_t_day ==
                5000 &&
            evaluation.mean_ventilation_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Mine172& mine = clean.mines[0];
  check(fi::node_degree172(mine, "crusher_node") == 3 &&
            fi::node_degree172(mine, "weighbridge_node") == 1 &&
            fi::node_degree172(mine, "ghost_node") == 0 &&
            fi::component_count172(mine) == 1 &&
            fi::link_kind_count172(mine,
                                   fi::LinkKind172::LateralDrift) ==
                1 &&
            fi::node_kind_count172(mine,
                                  fi::NodeKind172::Stockpile) ==
                1,
        "degree and kind counts");
  check(fi::expected_haulage_loss172(mine.links[0]) == 20000,
        "expected haulage_loss flow times haulage_loss share");

  const fi::State172 demo = fi::make_demo_state172();
  const fi::MineEvaluation172 north =
      fi::evaluate_mine172(demo, "north_underground");
  check(north.withheld &&
            contains(north.status, "DuplicateMineId") &&
            north.connectivity_permille == 820,
        "duplicate mine evaluation withheld by name");
  const fi::MineEvaluation172 split = fi::evaluate_mine172(
      demo, "disconnected_open_pit");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::MineEvaluation172 dc =
      fi::evaluate_mine172(demo, "deep_shaft_hall");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.stockpile_fill_permille == 500,
        "deep_shaft evaluation clean known values");
  const fi::MineEvaluation172 unknown =
      fi::evaluate_mine172(demo, "no_such_mine");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownMine"),
        "unknown mine withheld by name");
  const std::vector<fi::MineRow172> rows =
      fi::mine_rows172(demo);
  check(rows.size() == 11 &&
            rows[0].mine_id == "north_underground" &&
            rows[0].kind == "underground" &&
            rows[10].status == "DuplicateMineId",
        "mine rows read");
  const std::vector<fi::LinkRow172> link_rows =
      fi::link_rows172(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "source_main" &&
            link_rows[0].from_node == "shaft_head_node",
        "link rows read");
  const std::vector<fi::NodeRow172> node_rows =
      fi::node_rows172(demo);
  check(node_rows.size() == 66 &&
            node_rows[3].mine_id == "north_underground" &&
            node_rows[3].node_id == "extraction_face" &&
            node_rows[3].kind == "extraction_face" &&
            node_rows[3].mineral == "iron_ore" &&
            node_rows[3].extraction_stage_milli == 3000 &&
            node_rows[3].ore_grade_milli_permille ==
                350000 &&
            node_rows[3].status == "ok",
        "node rows read with mineral definition");
  // An empty name does not withhold a figure.
  fi::State172 unnamed = clean_state();
  unnamed.mines[0].name = "";
  const fi::MineEvaluation172 unnamed_eval =
      fi::evaluate_mine172(unnamed, "coastal_open_pit");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count172(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State172 state,
                 fi::DiagnosticKind172 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count172(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic172& diagnostic :
       fi::diagnostics172(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first172(&state, &link).empty(), what);
  check(fi::diagnostic_count172(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name172(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind172;
  {
    fi::State172 state = clean_state();
    state.mines.push_back(state.mines[0]);
    expect_heal(state, Kind::DuplicateMineId,
                "duplicate mine id named and healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].name = "  ";
    expect_heal(state, Kind::EmptyMineName,
                "empty mine name named and healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].annual_inflow_milli_cm = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "mine annual inflow out of range named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[0].ore_grade_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node ore_grade out of range named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].kind = fi::MineKind172::Placer;
    state.mines[0].backfill_share_milli_permille = 0;
    expect_heal(state, Kind::MineKindConflict,
                "placer backfill window named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].kind = fi::MineKind172::DeepShaft;
    state.mines[0].annual_inflow_milli_cm = 50000;
    expect_heal(state, Kind::MineKindConflict,
                "deep_shaft nonzero annual inflow named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes.push_back(state.mines[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links.push_back(state.mines[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State172 state = clean_state();
    fi::Link172 copy = state.mines[0].links[0];
    copy.id = "source_main_copy";
    state.mines[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].kind = fi::MineKind172::Underground;
    state.mines[0].ventilation_pressure_milli_kpa = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "lateral_drift/rating in underground named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].support =
        fi::Support172::ConveyorBelt;
    expect_heal(state, Kind::TopologyConflict,
                "conveyor_belt outside deep_shaft/placer/quarry named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].kind = fi::MineKind172::DrillingField;
    state.mines[0].lease_area_milli_ha = 100000;
    state.mines[0].links[0].support_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "drilling_field rating cap named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].kind = fi::MineKind172::SolutionMine;
    state.mines[0].backfill_share_milli_permille = 300000;
    state.mines[0].lease_area_milli_ha = 50000;
    state.mines[0].annual_inflow_milli_cm = 100000;
    state.mines[0].temperature_milli_c = 20000;
    state.mines[0].links[0].support_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "solution_mine rating cap named/healed");
  }
  {
    fi::State172 state = clean_state();
    for (fi::Link172& link : state.mines[0].links)
      link.support = fi::Support172::ConveyorBelt;
    state.mines[0].kind = fi::MineKind172::DeepShaft;
    state.mines[0].annual_inflow_milli_cm = 0;
    state.mines[0].ventilation_pressure_milli_kpa = 100000;
    for (fi::Link172& link : state.mines[0].links) {
      link.support_rating_milli_kpa = 100000;
      link.loss_share_milli_permille = 50000;
      link.haulage_loss_milli_t_day = 50000;
    }
    state.mines[0].links[2].kind = fi::LinkKind172::MainDrift;
    expect_heal(state, Kind::TopologyConflict,
                "deep_shaft haulage_loss share cap named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].door_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[1].to_node = "crusher_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].support_rating_milli_kpa = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under ventilation pressure named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[1].to_node = "extraction_face";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[4].kind = fi::LinkKind172::ConveyorLink;
    expect_heal(state, Kind::TopologyConflict,
                "conveyor_link without pump_station/crusher_hub "
                "named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links.push_back(fi::make_link172(
        "meter_tie", "meter_tie", fi::LinkKind172::ConnectorDrift,
        fi::Support172::Concrete, "crusher_node", "weighbridge_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes.push_back(fi::make_node172(
        "haulage_junction_node", "HaulageJunction node",
        fi::NodeKind172::HaulageJunction, 0, 3000000, 10000, 1000000,
        0));
    state.mines[0].links.push_back(fi::make_link172(
        "haulage_junction_tie", "haulage_junction_tie", fi::LinkKind172::ConnectorDrift,
        fi::Support172::Concrete, "crusher_node", "haulage_junction_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "haulage_junction degree below two named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[0].net_ore_flow_milli_t_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "shaft_head negative net ore flow named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].net_ore_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "extraction_face positive net ore flow named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[1].net_ore_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net ore flow named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].stockpiled_ore_milli_t = 1000000;
    state.mines[0].nodes[3].stockpile_capacity_milli_t =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stockpiled ore on mineral node named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[4].stockpiled_ore_milli_t = 0;
    state.mines[0].nodes[4].stockpile_capacity_milli_t = 0;
    expect_heal(state, Kind::TopologyConflict,
                "stockpile net ore flow without stockpile capacity "
                "named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[0].net_ore_flow_milli_t_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net ore flow over haul capacity named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[4].stockpiled_ore_milli_t = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stockpiled over stockpile capacity named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].haulage_loss_milli_t_day = 900000;
    expect_heal(state, Kind::HaulageLossConflict,
                "haulage_loss disagreement named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].ore_extracted_milli_t_day = 90000000;
    expect_heal(state, Kind::OreImbalance,
                "ore imbalance named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links.push_back(fi::make_link172(
        "ghost_spur", "ghost_spur", fi::LinkKind172::SpurDrift,
        fi::Support172::Concrete, "crusher_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes.push_back(fi::make_node172(
        "spare_node", "Spare node", fi::NodeKind172::PumpStation, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[3].from_node = "extraction_face";
    state.mines[0].links[3].to_node = "stockpile_node";
    state.mines[0].links[4].from_node = "stockpile_node";
    state.mines[0].links[4].to_node = "weighbridge_node";
    state.mines[0].links.erase(state.mines[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "mine rows over capacity named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.max_nodes_per_mine = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.max_links_per_mine = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.max_total_length_per_mine = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].daily_ore_demand_milli_t = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State172 state = clean_state();
    state.mines[0].links[0].ore_flow_milli_t_day = 3000000;
    state.mines[0].links[0].haulage_loss_milli_t_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link ore flow over capacity named/healed");
  }
  // Stockpile filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[4].net_ore_flow_milli_t_day = 500000;
    check(fi::diagnostic_count172(state) == 0,
          "stockpile release authored clean");
    state.mines[0].nodes[4].net_ore_flow_milli_t_day = -500000;
    check(fi::diagnostic_count172(state) == 0,
          "stockpile fill authored clean");
  }
}


void test_mineral_definitions() {
  using Kind = fi::DiagnosticKind172;
  // Low-grade: ore grade under twenty milli
  // permille per milli t/day of extraction need.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].ore_grade_milli_permille =
        50000;
    expect_heal(state, Kind::LowGradeRisk,
                "low-grade risk named/healed");
  }
  // GradeAnomalyRisk: ore_grade over 900000 on a
  // non-native_copper mineral in a non-solution_mine mine.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].ore_grade_milli_permille =
        950000;
    expect_heal(state, Kind::GradeAnomalyRisk,
                "grade-anomaly named/healed");
  }
  // NativeCopper is exempt from grade-anomaly.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].mineral = fi::Mineral172::NativeCopper;
    state.mines[0].nodes[3].ore_grade_milli_permille =
        950000;
    check(fi::diagnostic_count172(state) == 0,
          "native_copper grade-anomaly exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // mineral window.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].temp_min_milli_c = 40000;
    state.mines[0].nodes[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Mineral definition must match the node kind:
  // barren mineral on an extraction_face.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].mineral = fi::Mineral172::Barren;
    expect_heal(state, Kind::TopologyConflict,
                "barren extraction_face named/healed");
  }
  // Non-barren mineral on a passive node.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[1].mineral = fi::Mineral172::GoldOre;
    state.mines[0].nodes[1].extraction_stage_milli = 2000;
    state.mines[0].nodes[1].extraction_need_milli_t_day = 4000;
    state.mines[0].nodes[1].ventilation_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "mineral on passive node named/healed");
  }
  // Extraction stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].extraction_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "extraction stage out of range named/healed");
  }
  // Transactional mineral edits: a set_node that
  // would author low-grade is refused whole.
  {
    fi::State172 state = clean_state();
    const std::string before = fi::serialize172(state);
    fi::Node172 dry = *state.mines[0].find_node("extraction_face");
    dry.ore_grade_milli_permille = 10000;
    check(contains(fi::set_node172(&state, "coastal_open_pit",
                                   dry),
                   "LowGradeRisk"),
          "low-grade edit refused by name");
    check(fi::serialize172(state) == before,
          "refused low-grade edit byte-identical");
    // A different mineral authored atomically is
    // accepted (gold_ore, finishing, warmer window).
    fi::Node172 gold_ore =
        *state.mines[0].find_node("extraction_face");
    gold_ore.mineral = fi::Mineral172::GoldOre;
    gold_ore.extraction_stage_milli = 4000;
    gold_ore.extraction_need_milli_t_day = 6000;
    gold_ore.ventilation_need_milli_hours_day = 9000;
    gold_ore.temp_min_milli_c = 10000;
    gold_ore.temp_max_milli_c = 35000;
    check(fi::set_node172(&state, "coastal_open_pit", gold_ore)
              .empty(),
          "atomic mineral definition edit accepted");
    const fi::MineEvaluation172 evaluation =
        fi::evaluate_mine172(state, "coastal_open_pit");
    check(!evaluation.withheld &&
              evaluation.mean_extraction_stage_milli == 4000 &&
              evaluation.total_extraction_need_milli_t_day ==
                  6000 &&
              evaluation.mean_ventilation_need_milli_hours_day ==
                  9000,
          "mineral aggregates follow authored mineral");
    // Mine ambient outside the gold_ore window is
    // refused whole.
    const std::string before_params =
        fi::serialize172(state);
    const std::string error = fi::set_mine_params172(
        &state, "coastal_open_pit", fi::MineKind172::OpenPit,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside mineral window refused by name");
    check(fi::serialize172(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under low-grade: the mine
  // figure is not guessed.
  {
    fi::State172 state = clean_state();
    state.mines[0].nodes[3].ore_grade_milli_permille =
        10000;
    const fi::MineEvaluation172 evaluation =
        fi::evaluate_mine172(state, "coastal_open_pit");
    check(evaluation.withheld &&
              contains(evaluation.status, "LowGradeRisk"),
          "low-grade evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State172 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize172(state) == before, what);
  };

  check(fi::add_mine172(&state, clean_mine("extra_mine"))
            .empty() &&
            state.mines.size() == 3,
        "add mine");
  {
    const std::string before = fi::serialize172(state);
    const std::string error =
        fi::add_mine172(&state, clean_mine("extra_mine"));
    check(contains(error, "DuplicateMineId"),
          "add duplicate mine refused by name");
    unchanged(before, "refused add mine byte-identical");
  }
  check(fi::rename_mine_id172(&state, "extra_mine",
                              "renamed_mine")
                .empty() &&
            state.find_mine("renamed_mine") != nullptr,
        "rename mine id");
  check(fi::set_mine_name172(&state, "renamed_mine",
                             "Renamed Mine")
            .empty(),
        "set mine name");
  {
    const std::string before = fi::serialize172(state);
    check(contains(fi::set_mine_name172(&state, "renamed_mine",
                                        ""),
                   "EmptyMineName"),
          "empty mine name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic mine kind + parameters: open_pit to
  // placer in one edit, no intermediate conflict.
  check(fi::set_mine_params172(
            &state, "renamed_mine", fi::MineKind172::Placer,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set mine params atomically");
  {
    const std::string before = fi::serialize172(state);
    // Underground pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_mine_params172(
        &state, "renamed_mine", fi::MineKind172::Underground,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_mine_params172(
        &state, "renamed_mine", fi::MineKind172::Placer,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "OreImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_mine172(&state, "no_such_mine"),
                 "MineUnknown"),
        "remove unknown mine refused by name");
  check(fi::remove_mine172(&state, "renamed_mine").empty() &&
            state.mines.size() == 2,
        "remove mine");

  // Node edits.
  check(fi::add_node172(&state, "coastal_open_pit",
                       fi::make_node172(
                           "spare_pump_station", "Spare pump station",
                           fi::NodeKind172::PumpStation, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize172(state);
    fi::Node172 bad = *state.mines[0].find_node("shaft_head_node");
    bad.net_ore_flow_milli_t_day = -1000000;
    check(contains(fi::set_node172(&state, "coastal_open_pit",
                                  bad),
                   "TopologyConflict"),
          "shaft_head negative net ore flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node172 over = *state.mines[0].find_node("stockpile_node");
    over.stockpiled_ore_milli_t = 9000000;
    check(contains(fi::set_node172(&state, "coastal_open_pit",
                                  over),
                   "CapacityExceeded"),
          "stockpiled over stockpile capacity edit refused");
    unchanged(before, "refused stockpile edit byte-identical");
  }
  {
    fi::Node172 store = *state.mines[0].find_node("stockpile_node");
    store.net_ore_flow_milli_t_day = 500000;  // release
    check(fi::set_node172(&state, "coastal_open_pit", store)
              .empty(),
          "stockpile release edit accepted");
    store.net_ore_flow_milli_t_day = -500000;  // fill again
    check(fi::set_node172(&state, "coastal_open_pit", store)
              .empty(),
          "stockpile fill edit accepted");
  }
  check(fi::rename_node_id172(&state, "coastal_open_pit",
                             "weighbridge_node", "meter_main")
                .empty() &&
            state.mines[0].find_node("meter_main") != nullptr &&
            state.mines[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node172(&state, "coastal_open_pit",
                                   "crusher_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id172(&state,
                                      "coastal_open_pit",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize172(state);
    fi::Link172 bad = *state.mines[0].find_link("source_main");
    bad.support_rating_milli_kpa = 400;
    check(contains(fi::set_link172(&state, "coastal_open_pit",
                                   bad),
                   "TopologyConflict"),
          "rating under ventilation pressure edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link172 lossy = *state.mines[0].find_link("source_main");
    lossy.haulage_loss_milli_t_day = 900000;
    check(contains(fi::set_link172(&state, "coastal_open_pit",
                                   lossy),
                   "HaulageLossConflict"),
          "haulage_loss disagreement edit refused");
    unchanged(before, "refused haulage_loss edit byte-identical");
  }
  check(fi::add_link172(&state, "coastal_open_pit",
                        fi::make_link172(
                            "hub_vent_link", "hub_vent_link",
                            fi::LinkKind172::ConnectorDrift,
                            fi::Support172::RailTrack, "crusher_node",
                            "vent_gate_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector_drift link");
  check(fi::rename_link_id172(&state, "coastal_open_pit",
                              "hub_vent_link", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link172(&state, "coastal_open_pit",
                         "source_main", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link172(&state, "coastal_open_pit",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link172(&state,
                                    "coastal_open_pit",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity172(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize172(state);
    check(contains(fi::set_capacity172(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits172(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits172(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State172 demo;
  check(fi::load_demo172(&demo).empty() &&
            fi::diagnostic_count172(demo) == 6,
        "load demo");
  check(fi::set_mine_name172(&demo, "coastal_open_pit",
                             "City OpenPit")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear172(&demo).empty() && demo.mines.empty(),
        "clear");
  check(contains(fi::add_mine172(nullptr, clean_mine("x_mine")),
                 "NullTarget"),
        "add mine null refused by name");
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
  const fi::State172 demo = fi::make_demo_state172();
  const std::string text = fi::serialize172(demo);
  fi::State172 round;
  check(fi::deserialize172(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize172(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count172(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State172 clean = clean_state();
  fi::State172 clean_round;
  check(fi::deserialize172(fi::serialize172(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State172 target = clean_state();
    const std::string before = fi::serialize172(target);
    const std::string error = fi::deserialize172(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize172(target) == before, what);
  };
  malformed(replaced(text, "weftforge-mining172 1",
                     "weftforge-mining172 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "mines count=11",
                     "mines count=999"),
            "count_range", "mine count range refused");
  malformed(replaced(text, "mine_kind=underground",
                     "mine_kind=skyway"),
            "Malformed:mine_kind",
            "bad mine kind refused");
  malformed(replaced(text, "kind=shaft_head", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "support=timber_set", "support=ice"),
            "Malformed:link_support",
            "bad support refused");
  malformed(replaced(text, "name=north_underground",
                     "name=north%2funderground"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_underground",
                     "name=north underground"),
            "Malformed:mine_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_underground",
                     "id=north..underground"),
            "MineIdInvalid", "invalid mine id refused");
  malformed(replaced(text, "from_node=shaft_head_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stockpiled_ore_milli_t=2000000",
                     "stockpiled_ore_milli_t=02000000"),
            "Malformed:node_stockpiled_ore",
            "noncanonical stockpiled ore refused");
  malformed(replaced(text, "mineral=iron_ore", "mineral=skyweed"),
            "Malformed:node_mineral", "bad mineral refused");
  malformed(replaced(text, "extraction_stage_milli=3000",
                     "extraction_stage_milli=03000"),
            "Malformed:node_extraction_stage",
            "noncanonical extraction stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize172(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the mining172 section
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
        "frame ecology65 add mineral");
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

struct Frame172 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame172(Frame172& frame, UiContext& ui,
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

  Frame172 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State172& mining = frame.state.mining172;
  check(fi::load_demo172(&mining).empty(),
        "frame load authored demo");
  mining.last_status =
      "loaded authored demo (11 mine rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "extracted or hauled)";
  mining.last_error =
      "Mining172ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=source_main:length_milli_km:"
      "link=source_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame172(frame, ui, width, height);
  const fi::Probe172& probe =
      frame.result.mining172_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.mine_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_ore_demand_milli_t ==
                380000000 &&
            probe.mean_daily_ore_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.extraction_face_count == 10 &&
            probe.mean_extraction_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.mine_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "mining172 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_extraction_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "haulage_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("mining172_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first172(&mining, nullptr).empty(),
          "frame heal step");
  mining.last_error.clear();
  mining.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, backfill share clamped into the "
      "placer window, ore shipped rebalanced "
      "to ore extracted minus tailings losses, dangling "
      "spur_drift repointed at the shaft_head node, "
      "placeholder connector_drift link authored between "
      "components, duplicate mine dropped; runtime "
      "extraction simulation NOT_DONE, haulage "
      "simulation NOT_DONE)";
  render_frame172(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.mine_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_ore_demand_milli_t ==
                380000000 &&
            probe.mean_daily_ore_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.mine_rows[1].mine_id == "coastal_open_pit" &&
            probe.mine_rows[1].kind == "open_pit" &&
            probe.mine_rows[1].status == "ok" &&
            probe.link_rows[0].mine_id ==
                "north_underground" &&
            probe.link_rows[0].link_id ==
                "source_main" &&
            probe.link_rows[0].kind == "main_drift" &&
            probe.node_rows[3].mineral == "iron_ore",
        "healed mining172 stands in frame, rows read");
  (void)capture("mining172_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult172 null_section =
      fi::render_section172(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "mining172 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance172-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_mineral_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor172 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
