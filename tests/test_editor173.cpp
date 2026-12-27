// One-hundred-seventy-third cut B group: editor
// logistics / warehouse upgrade data layer
// (editor_logistics173.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// the ecology165 biome definition section,
// the agriculture170 / fisheries171 sections
// and the mining172 section; no new panel
// exists in the registry and the warehouse
// definitions sit beside what they store).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - warehouse definitions (id, name, kind
//     regional_hub/cross_dock/depot/bulk_silo/
//     hazmat/automated/bonded/cold_chain,
//     floor-pressure / site-area /
//     refrigeration-load / daily-dispatch-demand /
//     daily-throughput-capacity / goods-inbound /
//     goods-outbound / handling-losses /
//     automation-share / temperature parameters
//     with stated legal domains, warehouse-kind
//     agreement, exact inbound-outbound-losses goods
//     conservation), node tables (sort_hub/
//     charge_bay/cold_room/bulk_bay/hazmat_cell/
//     dock/pick_face/storage_rack kinds,
//     milli coordinates, shelf_life_share, signed
//     net goods flow sign rules, storage_rack stored-stock
//     / storage-capacity constraints, authored cargo
//     definitions with turnover stage / turnover need
//     / cold-chain need / temperature window) and
//     transport-line link tables (trunk_line/
//     feeder_line/connector_line/cold_chain_line/bulk_transfer_line/
//     spur_line kinds, road_truck/conveyor_belt/
//     forklift_lane/rail_track/agv_lane/pipeline
//     vehicles, from/to nodes, length / checkpoint-count
//     / line-section / surface-rating /
//     handling_loss-share / flow / flow-capacity /
//     handling_loss, handling_loss agreement) as component /
//     connectivity / cargo pure functions withheld
//     by name;
//   - named diagnostics (duplicate warehouse id,
//     empty name, parameter out of range,
//     warehouse-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     loss conflict, inventory imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, spoilage risk,
//     overstock, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (spoilage, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the logistics173 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime transport simulation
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
//   tests/test_editor173.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance173-20261227).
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
#include "weftforge/editor/editor_logistics173.h"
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

namespace fi = wf::editor::logistics173;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic173* diag_of(
    const std::vector<fi::Diagnostic173>& diagnostics,
    fi::DiagnosticKind173 kind, const char* subject) {
  for (const fi::Diagnostic173& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean cross_dock warehouse: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Warehouse173 clean_warehouse(const char* id) {
  fi::Warehouse173 warehouse = fi::make_warehouse173(
      id, id, fi::WarehouseKind173::CrossDock, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  warehouse.nodes.push_back(fi::make_node173(
      "dock_node", "Dock", fi::NodeKind173::Dock,
      -12000000, 0, 10000, 5000000, 4000000));
  warehouse.nodes.push_back(fi::make_node173(
      "hazmat_cell_node", "Hazmat cell", fi::NodeKind173::HazmatCell,
      -4000000, 0, 10000, 6000000, 0));
  warehouse.nodes.push_back(fi::make_node173(
      "cold_room_node", "Cold room",
      fi::NodeKind173::ColdRoom, 0, 0, 10000, 4000000, 0));
  warehouse.nodes.push_back(fi::make_node173(
      "pick_face", "Pick face", fi::NodeKind173::PickFace, 6000000,
      0, 10000, 3000000, -2500000));
  warehouse.nodes.push_back(fi::make_node173(
      "storage_rack_node", "Storage rack", fi::NodeKind173::StorageRack,
      -4000000, 6000000, 350000, 1000000, -500000, 2000000,
      4000000));
  warehouse.nodes.push_back(fi::make_node173(
      "charge_bay_node", "Charge bay", fi::NodeKind173::ChargeBay,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&warehouse](const char* link_id,
                            fi::LinkKind173 kind,
                            fi::Vehicle173 vehicle,
                            const char* from, const char* to,
                            std::int64_t length) {
    warehouse.links.push_back(fi::make_link173(
        link_id, link_id, kind, vehicle, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("inbound_main", fi::LinkKind173::TrunkLine,
       fi::Vehicle173::RoadTruck, "dock_node", "hazmat_cell_node", 12000);
  link("cold_chain_line", fi::LinkKind173::ColdChainLine,
       fi::Vehicle173::ConveyorBelt, "hazmat_cell_node", "cold_room_node", 2000);
  link("pick_feed", fi::LinkKind173::FeederLine,
       fi::Vehicle173::RoadTruck, "cold_room_node", "pick_face", 5000);
  link("storage_rack_tie", fi::LinkKind173::ConnectorLine,
       fi::Vehicle173::ForkliftLane, "hazmat_cell_node", "storage_rack_node", 3000);
  link("charge_bay_spur", fi::LinkKind173::SpurLine,
       fi::Vehicle173::RoadTruck, "pick_face", "charge_bay_node", 1000);
  return warehouse;
}

// A clean two-warehouse state.
fi::State173 clean_state() {
  fi::State173 state;
  state.warehouses.push_back(clean_warehouse("coastal_cross_dock"));
  state.warehouses.push_back(clean_warehouse("ring_cross_dock"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeTransportSimulationDone &&
            !fi::kInventorySimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredLogisticsOnly &&
            fi::kAppPanelCount173 == 68 &&
            fi::kI18nEntryCount173 == 114 &&
            fi::kCjkMergeCount173 == 359 &&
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
  check(contains(fi::claim_runtime_transport_simulation173(),
                 "RuntimeTransportSimulationRefused") &&
            contains(fi::claim_runtime_transport_simulation173(),
                     "NOT_DONE") &&
            contains(fi::claim_inventory_simulation173(),
                     "InventorySimulationRefused") &&
            contains(fi::claim_inventory_simulation173(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence173(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window173(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window173(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State173 demo = fi::make_demo_state173();
  check(fi::validate_state173(demo).empty(),
        "demo structurally valid");
  const fi::Summary173 summary = fi::summary173(demo);
  check(summary.warehouse_count == 11 &&
            summary.distinct_warehouse_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_dispatch_demand_milli_t == 380000000 &&
            summary.mean_daily_dispatch_demand_milli_t == 38000000 &&
            summary.total_site_area_milli_m2 == 41450000 &&
            summary.mean_site_area_milli_m2 == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_goods_inbound_milli_t_day ==
                442000000 &&
            summary.total_goods_outbound_milli_t_day ==
                380000000 &&
            summary.total_handling_losses_milli_t_day == 52000000 &&
            summary.total_stored_stock_milli_t == 20000000 &&
            summary.total_storage_capacity_milli_t ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_warehouse_count == 6 &&
            summary.pick_face_count == 10 &&
            summary.mean_turnover_stage_milli == 3000 &&
            summary.total_turnover_need_milli_t_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.warehouse_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic173> diagnostics =
      fi::diagnostics173(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind173::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind173::WarehouseKindConflict,
                    "automationless_depot") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind173::InventoryImbalance,
                    "imbalanced_cross_dock") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind173::DanglingNode,
                    "dangling_cross_dock") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind173::DisconnectedComponent,
                    "disconnected_cross_dock") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind173::DuplicateWarehouseId,
                    "north_regional_hub") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe173(demo), "registry=68") &&
            contains(fi::describe173(demo),
                     "runtime_transport_simulation=NOT_DONE") &&
            contains(fi::describe173(demo),
                     "inventory_simulation=NOT_DONE") &&
            contains(fi::describe173(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe173(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State173 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first173(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count173(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary173 healed_summary = fi::summary173(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.warehouse_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_goods_outbound_milli_t_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_warehouse_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first173(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first173(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State173 clean = clean_state();
  check(fi::diagnostic_count173(clean) == 0,
        "clean state no diagnostics");
  const fi::WarehouseEvaluation173 evaluation =
      fi::evaluate_warehouse173(clean, "coastal_cross_dock");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.sort_hub_count == 0 &&
            evaluation.dock_count == 1 &&
            evaluation.pick_face_count == 1 &&
            evaluation.storage_rack_count == 1 &&
            evaluation.total_net_goods_flow_milli_t_day == 1000000 &&
            evaluation.total_stored_stock_milli_t ==
                2000000 &&
            evaluation.total_storage_capacity_milli_t ==
                4000000 &&
            evaluation.storage_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_vehicle_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_goods_flow_milli_t_day == 5000000 &&
            evaluation.total_link_line_capacity_milli_t_day ==
                10000000 &&
            evaluation.mean_surface_rating_milli_kpa == 10000 &&
            evaluation.mean_checkpoint_count_milli == 2000 &&
            evaluation.inventory_residual_milli_m3_day == 0 &&
            evaluation.demand_ratio_permille == 500 &&
            evaluation.connectivity_permille == 880 &&
            evaluation.health_permille == 630 &&
            evaluation.mean_turnover_stage_milli == 3000 &&
            evaluation.total_turnover_need_milli_t_day ==
                5000 &&
            evaluation.mean_cold_chain_need_milli_hours_day ==
                8000,
        "clean evaluation known values");
  const fi::Warehouse173& warehouse = clean.warehouses[0];
  check(fi::node_degree173(warehouse, "hazmat_cell_node") == 3 &&
            fi::node_degree173(warehouse, "charge_bay_node") == 1 &&
            fi::node_degree173(warehouse, "ghost_node") == 0 &&
            fi::component_count173(warehouse) == 1 &&
            fi::link_kind_count173(warehouse,
                                   fi::LinkKind173::FeederLine) ==
                1 &&
            fi::node_kind_count173(warehouse,
                                  fi::NodeKind173::StorageRack) ==
                1,
        "degree and kind counts");
  check(fi::expected_handling_loss173(warehouse.links[0]) == 20000,
        "expected handling_loss flow times handling_loss share");

  const fi::State173 demo = fi::make_demo_state173();
  const fi::WarehouseEvaluation173 north =
      fi::evaluate_warehouse173(demo, "north_regional_hub");
  check(north.withheld &&
            contains(north.status, "DuplicateWarehouseId") &&
            north.connectivity_permille == 820,
        "duplicate warehouse evaluation withheld by name");
  const fi::WarehouseEvaluation173 split = fi::evaluate_warehouse173(
      demo, "disconnected_cross_dock");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::WarehouseEvaluation173 dc =
      fi::evaluate_warehouse173(demo, "automated_hall");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_fill_permille == 500,
        "automated evaluation clean known values");
  const fi::WarehouseEvaluation173 unknown =
      fi::evaluate_warehouse173(demo, "no_such_warehouse");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownWarehouse"),
        "unknown warehouse withheld by name");
  const std::vector<fi::WarehouseRow173> rows =
      fi::warehouse_rows173(demo);
  check(rows.size() == 11 &&
            rows[0].warehouse_id == "north_regional_hub" &&
            rows[0].kind == "regional_hub" &&
            rows[10].status == "DuplicateWarehouseId",
        "warehouse rows read");
  const std::vector<fi::LinkRow173> link_rows =
      fi::link_rows173(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "inbound_main" &&
            link_rows[0].from_node == "dock_node",
        "link rows read");
  const std::vector<fi::NodeRow173> node_rows =
      fi::node_rows173(demo);
  check(node_rows.size() == 66 &&
            node_rows[4].warehouse_id == "north_regional_hub" &&
            node_rows[4].node_id == "storage_rack_node" &&
            node_rows[4].kind == "storage_rack" &&
            node_rows[4].cargo == "general" &&
            node_rows[4].turnover_stage_milli == 3000 &&
            node_rows[4].shelf_life_share_milli_permille ==
                350000 &&
            node_rows[4].status == "ok",
        "node rows read with cargo definition");
  // An empty name does not withhold a figure.
  fi::State173 unnamed = clean_state();
  unnamed.warehouses[0].name = "";
  const fi::WarehouseEvaluation173 unnamed_eval =
      fi::evaluate_warehouse173(unnamed, "coastal_cross_dock");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count173(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State173 state,
                 fi::DiagnosticKind173 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count173(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic173& diagnostic :
       fi::diagnostics173(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first173(&state, &link).empty(), what);
  check(fi::diagnostic_count173(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name173(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind173;
  {
    fi::State173 state = clean_state();
    state.warehouses.push_back(state.warehouses[0]);
    expect_heal(state, Kind::DuplicateWarehouseId,
                "duplicate warehouse id named and healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].name = "  ";
    expect_heal(state, Kind::EmptyWarehouseName,
                "empty warehouse name named and healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].refrigeration_load_milli_kw = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "warehouse refrigeration load out of range named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[0].shelf_life_share_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node shelf_life_share out of range named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].kind = fi::WarehouseKind173::Depot;
    state.warehouses[0].automation_share_milli_permille = 0;
    expect_heal(state, Kind::WarehouseKindConflict,
                "depot automation window named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].kind = fi::WarehouseKind173::Automated;
    state.warehouses[0].refrigeration_load_milli_kw = 50000;
    expect_heal(state, Kind::WarehouseKindConflict,
                "automated nonzero refrigeration load named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes.push_back(state.warehouses[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links.push_back(state.warehouses[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State173 state = clean_state();
    fi::Link173 copy = state.warehouses[0].links[0];
    copy.id = "inbound_main_copy";
    state.warehouses[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].kind = fi::WarehouseKind173::RegionalHub;
    state.warehouses[0].floor_pressure_milli_kpa = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "feeder_line/rating in regional_hub named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].vehicle =
        fi::Vehicle173::AgvLane;
    expect_heal(state, Kind::TopologyConflict,
                "agv_lane outside automated/depot/bulk_silo named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].kind = fi::WarehouseKind173::Hazmat;
    state.warehouses[0].site_area_milli_m2 = 100000;
    state.warehouses[0].links[0].surface_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "hazmat rating cap named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].kind = fi::WarehouseKind173::ColdChain;
    state.warehouses[0].automation_share_milli_permille = 300000;
    state.warehouses[0].site_area_milli_m2 = 50000;
    state.warehouses[0].refrigeration_load_milli_kw = 100000;
    state.warehouses[0].temperature_milli_c = 5000;
    state.warehouses[0].links[0].surface_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "cold_chain rating cap named/healed");
  }
  {
    fi::State173 state = clean_state();
    for (fi::Link173& link : state.warehouses[0].links)
      link.vehicle = fi::Vehicle173::AgvLane;
    state.warehouses[0].kind = fi::WarehouseKind173::Automated;
    state.warehouses[0].refrigeration_load_milli_kw = 0;
    state.warehouses[0].floor_pressure_milli_kpa = 100000;
    for (fi::Link173& link : state.warehouses[0].links) {
      link.surface_rating_milli_kpa = 100000;
      link.loss_share_milli_permille = 50000;
      link.handling_loss_milli_t_day = 50000;
    }
    state.warehouses[0].links[2].kind = fi::LinkKind173::TrunkLine;
    expect_heal(state, Kind::TopologyConflict,
                "automated handling_loss share cap named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].checkpoint_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[1].to_node = "hazmat_cell_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].surface_rating_milli_kpa = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under floor pressure named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[1].to_node = "pick_face";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[4].kind = fi::LinkKind173::BulkTransferLine;
    expect_heal(state, Kind::TopologyConflict,
                "bulk_transfer_line without bulk_bay/hazmat_cell "
                "named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links.push_back(fi::make_link173(
        "meter_tie", "meter_tie", fi::LinkKind173::ConnectorLine,
        fi::Vehicle173::RoadTruck, "hazmat_cell_node", "charge_bay_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes.push_back(fi::make_node173(
        "sort_hub_node", "SortHub node",
        fi::NodeKind173::SortHub, 0, 3000000, 10000, 1000000,
        0));
    state.warehouses[0].links.push_back(fi::make_link173(
        "sort_hub_tie", "sort_hub_tie", fi::LinkKind173::ConnectorLine,
        fi::Vehicle173::RoadTruck, "hazmat_cell_node", "sort_hub_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "sort_hub degree below two named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[0].net_goods_flow_milli_t_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "dock negative net goods flow named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[3].net_goods_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "pick_face positive net goods flow named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[1].net_goods_flow_milli_t_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net goods flow named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[3].stored_stock_milli_t = 1000000;
    state.warehouses[0].nodes[3].storage_capacity_milli_t =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored goods on cargo node named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].stored_stock_milli_t = 0;
    state.warehouses[0].nodes[4].storage_capacity_milli_t = 0;
    expect_heal(state, Kind::TopologyConflict,
                "storage_rack net goods flow without storage_rack capacity "
                "named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[0].net_goods_flow_milli_t_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net goods flow over line capacity named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].stored_stock_milli_t = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over storage_rack capacity named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].handling_loss_milli_t_day = 900000;
    expect_heal(state, Kind::LossConflict,
                "handling_loss disagreement named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].goods_inbound_milli_t_day = 90000000;
    expect_heal(state, Kind::InventoryImbalance,
                "inventory imbalance named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links.push_back(fi::make_link173(
        "ghost_spur", "ghost_spur", fi::LinkKind173::SpurLine,
        fi::Vehicle173::RoadTruck, "hazmat_cell_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes.push_back(fi::make_node173(
        "spare_node", "Spare node", fi::NodeKind173::BulkBay, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[3].from_node = "pick_face";
    state.warehouses[0].links[3].to_node = "storage_rack_node";
    state.warehouses[0].links[4].from_node = "storage_rack_node";
    state.warehouses[0].links[4].to_node = "charge_bay_node";
    state.warehouses[0].links.erase(state.warehouses[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "warehouse rows over capacity named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.max_nodes_per_warehouse = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.max_links_per_warehouse = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.max_total_length_per_warehouse = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].daily_dispatch_demand_milli_t = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State173 state = clean_state();
    state.warehouses[0].links[0].goods_flow_milli_t_day = 3000000;
    state.warehouses[0].links[0].handling_loss_milli_t_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link goods flow over capacity named/healed");
  }
  // StorageRack filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].net_goods_flow_milli_t_day = 500000;
    check(fi::diagnostic_count173(state) == 0,
          "storage_rack release authored clean");
    state.warehouses[0].nodes[4].net_goods_flow_milli_t_day = -500000;
    check(fi::diagnostic_count173(state) == 0,
          "storage_rack fill authored clean");
  }
}


void test_cargo_definitions() {
  using Kind = fi::DiagnosticKind173;
  // Low-grade: shelf-life share under twenty milli
  // permille per milli t/day of turnover need.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].shelf_life_share_milli_permille =
        50000;
    expect_heal(state, Kind::SpoilageRisk,
                "spoilage risk named/healed");
  }
  // OverstockRisk: shelf_life_share over 900000 on a
  // non-high_value cargo in a non-cold_chain warehouse.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].stored_stock_milli_t =
        3800000;
    expect_heal(state, Kind::OverstockRisk,
                "overstock named/healed");
  }
  // HighValue is exempt from overstock.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].cargo = fi::Cargo173::HighValue;
    state.warehouses[0].nodes[4].stored_stock_milli_t =
        3800000;
    check(fi::diagnostic_count173(state) == 0,
          "high_value overstock exempt authored clean");
  }
  // Automated warehouses are exempt from overstock.
  {
    fi::State173 state;
    state.warehouses.push_back(
        fi::make_demo_state173().warehouses[4]);
    state.warehouses[0].nodes[4].stored_stock_milli_t =
        3800000;
    check(fi::diagnostic_count173(state) == 0,
          "automated overstock exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // cargo window.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].temp_min_milli_c = 40000;
    state.warehouses[0].nodes[4].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Cargo definition must match the node kind:
  // empty cargo on an pick_face.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].cargo = fi::Cargo173::Empty;
    expect_heal(state, Kind::TopologyConflict,
                "empty pick_face named/healed");
  }
  // Non-empty cargo on a passive node.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[1].cargo = fi::Cargo173::Perishable;
    state.warehouses[0].nodes[1].turnover_stage_milli = 2000;
    state.warehouses[0].nodes[1].turnover_need_milli_t_day = 4000;
    state.warehouses[0].nodes[1].cold_chain_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "cargo on passive node named/healed");
  }
  // Turnover stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].turnover_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "turnover stage out of range named/healed");
  }
  // Transactional cargo edits: a set_node that
  // would author spoilage is refused whole.
  {
    fi::State173 state = clean_state();
    const std::string before = fi::serialize173(state);
    fi::Node173 dry = *state.warehouses[0].find_node("storage_rack_node");
    dry.shelf_life_share_milli_permille = 10000;
    check(contains(fi::set_node173(&state, "coastal_cross_dock",
                                   dry),
                   "SpoilageRisk"),
          "spoilage edit refused by name");
    check(fi::serialize173(state) == before,
          "refused spoilage edit byte-identical");
    // A different cargo authored atomically is
    // accepted (perishable, finishing, warmer window).
    fi::Node173 perishable =
        *state.warehouses[0].find_node("storage_rack_node");
    perishable.cargo = fi::Cargo173::Perishable;
    perishable.turnover_stage_milli = 4000;
    perishable.turnover_need_milli_t_day = 6000;
    perishable.cold_chain_need_milli_hours_day = 9000;
    perishable.temp_min_milli_c = 10000;
    perishable.temp_max_milli_c = 35000;
    check(fi::set_node173(&state, "coastal_cross_dock", perishable)
              .empty(),
          "atomic cargo definition edit accepted");
    const fi::WarehouseEvaluation173 evaluation =
        fi::evaluate_warehouse173(state, "coastal_cross_dock");
    check(!evaluation.withheld &&
              evaluation.mean_turnover_stage_milli == 4000 &&
              evaluation.total_turnover_need_milli_t_day ==
                  6000 &&
              evaluation.mean_cold_chain_need_milli_hours_day ==
                  9000,
          "cargo oversizes follow authored cargo");
    // Warehouse ambient outside the perishable window is
    // refused whole.
    const std::string before_params =
        fi::serialize173(state);
    const std::string error = fi::set_warehouse_params173(
        &state, "coastal_cross_dock", fi::WarehouseKind173::CrossDock,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside cargo window refused by name");
    check(fi::serialize173(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under spoilage: the warehouse
  // figure is not guessed.
  {
    fi::State173 state = clean_state();
    state.warehouses[0].nodes[4].shelf_life_share_milli_permille =
        10000;
    const fi::WarehouseEvaluation173 evaluation =
        fi::evaluate_warehouse173(state, "coastal_cross_dock");
    check(evaluation.withheld &&
              contains(evaluation.status, "SpoilageRisk"),
          "spoilage evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State173 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize173(state) == before, what);
  };

  check(fi::add_warehouse173(&state, clean_warehouse("extra_warehouse"))
            .empty() &&
            state.warehouses.size() == 3,
        "add warehouse");
  {
    const std::string before = fi::serialize173(state);
    const std::string error =
        fi::add_warehouse173(&state, clean_warehouse("extra_warehouse"));
    check(contains(error, "DuplicateWarehouseId"),
          "add duplicate warehouse refused by name");
    unchanged(before, "refused add warehouse byte-identical");
  }
  check(fi::rename_warehouse_id173(&state, "extra_warehouse",
                              "renamed_warehouse")
                .empty() &&
            state.find_warehouse("renamed_warehouse") != nullptr,
        "rename warehouse id");
  check(fi::set_warehouse_name173(&state, "renamed_warehouse",
                             "Renamed Warehouse")
            .empty(),
        "set warehouse name");
  {
    const std::string before = fi::serialize173(state);
    check(contains(fi::set_warehouse_name173(&state, "renamed_warehouse",
                                        ""),
                   "EmptyWarehouseName"),
          "empty warehouse name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic warehouse kind + parameters: cross_dock to
  // depot in one edit, no intermediate conflict.
  check(fi::set_warehouse_params173(
            &state, "renamed_warehouse", fi::WarehouseKind173::Depot,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set warehouse params atomically");
  {
    const std::string before = fi::serialize173(state);
    // RegionalHub pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_warehouse_params173(
        &state, "renamed_warehouse", fi::WarehouseKind173::RegionalHub,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_warehouse_params173(
        &state, "renamed_warehouse", fi::WarehouseKind173::Depot,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "InventoryImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_warehouse173(&state, "no_such_warehouse"),
                 "WarehouseUnknown"),
        "remove unknown warehouse refused by name");
  check(fi::remove_warehouse173(&state, "renamed_warehouse").empty() &&
            state.warehouses.size() == 2,
        "remove warehouse");

  // Node edits.
  check(fi::add_node173(&state, "coastal_cross_dock",
                       fi::make_node173(
                           "spare_bulk_bay", "Spare bulk bay",
                           fi::NodeKind173::BulkBay, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize173(state);
    fi::Node173 bad = *state.warehouses[0].find_node("dock_node");
    bad.net_goods_flow_milli_t_day = -1000000;
    check(contains(fi::set_node173(&state, "coastal_cross_dock",
                                  bad),
                   "TopologyConflict"),
          "dock negative net goods flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node173 over = *state.warehouses[0].find_node("storage_rack_node");
    over.stored_stock_milli_t = 9000000;
    check(contains(fi::set_node173(&state, "coastal_cross_dock",
                                  over),
                   "CapacityExceeded"),
          "stored over storage_rack capacity edit refused");
    unchanged(before, "refused storage_rack edit byte-identical");
  }
  {
    fi::Node173 store = *state.warehouses[0].find_node("storage_rack_node");
    store.net_goods_flow_milli_t_day = 500000;  // release
    check(fi::set_node173(&state, "coastal_cross_dock", store)
              .empty(),
          "storage_rack release edit accepted");
    store.net_goods_flow_milli_t_day = -500000;  // fill again
    check(fi::set_node173(&state, "coastal_cross_dock", store)
              .empty(),
          "storage_rack fill edit accepted");
  }
  check(fi::rename_node_id173(&state, "coastal_cross_dock",
                             "charge_bay_node", "meter_main")
                .empty() &&
            state.warehouses[0].find_node("meter_main") != nullptr &&
            state.warehouses[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node173(&state, "coastal_cross_dock",
                                   "hazmat_cell_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id173(&state,
                                      "coastal_cross_dock",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize173(state);
    fi::Link173 bad = *state.warehouses[0].find_link("inbound_main");
    bad.surface_rating_milli_kpa = 400;
    check(contains(fi::set_link173(&state, "coastal_cross_dock",
                                   bad),
                   "TopologyConflict"),
          "rating under floor pressure edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link173 lossy = *state.warehouses[0].find_link("inbound_main");
    lossy.handling_loss_milli_t_day = 900000;
    check(contains(fi::set_link173(&state, "coastal_cross_dock",
                                   lossy),
                   "LossConflict"),
          "handling_loss disagreement edit refused");
    unchanged(before, "refused handling_loss edit byte-identical");
  }
  check(fi::add_link173(&state, "coastal_cross_dock",
                        fi::make_link173(
                            "hub_cold_chain_line", "hub_cold_chain_line",
                            fi::LinkKind173::ConnectorLine,
                            fi::Vehicle173::RailTrack, "hazmat_cell_node",
                            "cold_room_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector_line link");
  check(fi::rename_link_id173(&state, "coastal_cross_dock",
                              "hub_cold_chain_line", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link173(&state, "coastal_cross_dock",
                         "inbound_main", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link173(&state, "coastal_cross_dock",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link173(&state,
                                    "coastal_cross_dock",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity173(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize173(state);
    check(contains(fi::set_capacity173(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits173(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits173(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State173 demo;
  check(fi::load_demo173(&demo).empty() &&
            fi::diagnostic_count173(demo) == 6,
        "load demo");
  check(fi::set_warehouse_name173(&demo, "coastal_cross_dock",
                             "City CrossDock")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear173(&demo).empty() && demo.warehouses.empty(),
        "clear");
  check(contains(fi::add_warehouse173(nullptr, clean_warehouse("x_warehouse")),
                 "NullTarget"),
        "add warehouse null refused by name");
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
  const fi::State173 demo = fi::make_demo_state173();
  const std::string text = fi::serialize173(demo);
  fi::State173 round;
  check(fi::deserialize173(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize173(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count173(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State173 clean = clean_state();
  fi::State173 clean_round;
  check(fi::deserialize173(fi::serialize173(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State173 target = clean_state();
    const std::string before = fi::serialize173(target);
    const std::string error = fi::deserialize173(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize173(target) == before, what);
  };
  malformed(replaced(text, "weftforge-logistics173 1",
                     "weftforge-logistics173 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "warehouses count=11",
                     "warehouses count=999"),
            "count_range", "warehouse count range refused");
  malformed(replaced(text, "warehouse_kind=regional_hub",
                     "warehouse_kind=skyway"),
            "Malformed:warehouse_kind",
            "bad warehouse kind refused");
  malformed(replaced(text, "kind=dock", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "vehicle=forklift_lane", "vehicle=ice"),
            "Malformed:link_vehicle",
            "bad vehicle refused");
  malformed(replaced(text, "name=north_regional_hub",
                     "name=north%2fregional_hub"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_regional_hub",
                     "name=north regional_hub"),
            "Malformed:warehouse_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_regional_hub",
                     "id=north..regional_hub"),
            "WarehouseIdInvalid", "invalid warehouse id refused");
  malformed(replaced(text, "from_node=dock_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_stock_milli_t=2000000",
                     "stored_stock_milli_t=02000000"),
            "Malformed:node_stored_stock",
            "noncanonical stored goods refused");
  malformed(replaced(text, "cargo=general", "cargo=skyweed"),
            "Malformed:node_cargo", "bad cargo refused");
  malformed(replaced(text, "turnover_stage_milli=3000",
                     "turnover_stage_milli=03000"),
            "Malformed:node_turnover_stage",
            "noncanonical turnover stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize173(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the logistics173 section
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
        "frame ecology65 add cargo");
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

struct Frame173 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame173(Frame173& frame, UiContext& ui,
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

  Frame173 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State173& logistics = frame.state.logistics173;
  check(fi::load_demo173(&logistics).empty(),
        "frame load authored demo");
  logistics.last_status =
      "loaded authored demo (11 warehouse rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "transported or stored)";
  logistics.last_error =
      "Logistics173ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=inbound_main:length_milli_km:"
      "link=inbound_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame173(frame, ui, width, height);
  const fi::Probe173& probe =
      frame.result.logistics173_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.warehouse_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_dispatch_demand_milli_t ==
                380000000 &&
            probe.mean_daily_dispatch_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.pick_face_count == 10 &&
            probe.mean_turnover_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.warehouse_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "logistics173 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_transport_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "inventory_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  // Warm frames so table row heights and the
  // window clip settle before the evidence
  // capture.
  render_frame173(frame, ui, width, height);
  render_frame173(frame, ui, width, height);
  render_frame173(frame, ui, width, height);
  const std::vector<std::uint8_t> en_image =
      capture("logistics173_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first173(&logistics, nullptr).empty(),
          "frame heal step");
  logistics.last_error.clear();
  logistics.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, automation share clamped into the "
      "depot window, goods outbound rebalanced "
      "to goods inbound minus handling losses, dangling "
      "spur_line repointed at the dock node, "
      "placeholder connector_line link authored between "
      "components, duplicate warehouse dropped; runtime "
      "transport simulation NOT_DONE, inventory "
      "simulation NOT_DONE)";
  render_frame173(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.warehouse_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_dispatch_demand_milli_t ==
                380000000 &&
            probe.mean_daily_dispatch_demand_milli_t ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.warehouse_rows[1].warehouse_id == "coastal_cross_dock" &&
            probe.warehouse_rows[1].kind == "cross_dock" &&
            probe.warehouse_rows[1].status == "ok" &&
            probe.link_rows[0].warehouse_id ==
                "north_regional_hub" &&
            probe.link_rows[0].link_id ==
                "inbound_main" &&
            probe.link_rows[0].kind == "trunk_line" &&
            probe.node_rows[4].cargo == "general",
        "healed logistics173 stands in frame, rows read");
  (void)capture("logistics173_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult173 null_section =
      fi::render_section173(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "logistics173 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance173-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_cargo_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor173 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
