// One-hundred-seventy-first cut B group: editor
// fisheries / livestock upgrade data layer
// (editor_fisheries171.h), mounted as a
// section of the existing Ecology panel
// (panels79 draw_ecology over ecology65, below
// the ecology65 species rows / distribution
// zones / zone map, the encounter157 section
// and the ecology165 biome definition section;
// no new panel exists in the registry and the
// site definitions sit beside the species and
// species and zones they stock).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - site definitions (id, name, kind
//     freshwater_aquaculture/marine_cage/hatchery/rice_fish/
//     grazing_pasture/indoor_recirculating/confined_livestock/fattening,
//     waterway-pressure / stocked-area /
//     annual-rainfall / daily-water-demand /
//     daily-water-capacity / water-supply /
//     species-water-use / water-losses /
//     recycled-share / temperature parameters
//     with stated legal domains, site-kind
//     agreement, exact supply-use-losses water
//     conservation), node tables (junction/
//     flow_meter/gate/pump/feed_hub/
//     water_source/stock_unit/storage_tank kinds,
//     milli coordinates, hydration, signed
//     net flow sign rules, storage_tank stored-water
//     / water-capacity constraints, authored species
//     definitions with growth stage / water need
//     / light need / temperature window) and
//     waterway link tables (main_waterway/
//     lateral_link/connector/gate_link/buried_pipe/
//     spur_link kinds, concrete/geomembrane/
//     earthen/steel_pipe/drinker_line/pvc_pipe
//     surfaces, from/to nodes, length / gate-count
//     / link-section / pressure-rating /
//     seepage-share / flow / flow-capacity /
//     seepage, seepage agreement) as component /
//     connectivity / species pure functions withheld
//     by name;
//   - named diagnostics (duplicate site id,
//     empty name, parameter out of range,
//     site-kind conflict, duplicate node id,
//     duplicate link, topology conflict,
//     seepage conflict, water imbalance, dangling
//     node, isolated node, disconnected
//     component, authored capacity, water-stress risk,
//     over-saturation, temperature conflict) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic (water-stress, temperature
//     conflict included);
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the fisheries171 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime growth simulation
// NOT_DONE, feeding / watering simulation NOT_DONE,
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
//   tests/test_editor171.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance171-20261227).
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
#include "weftforge/editor/editor_fisheries171.h"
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

namespace fi = wf::editor::fisheries171;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const fi::Diagnostic171* diag_of(
    const std::vector<fi::Diagnostic171>& diagnostics,
    fi::DiagnosticKind171 kind, const char* subject) {
  for (const fi::Diagnostic171& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean marine_cage site: six nodes, five
// links, total length 23000 milli km,
// connectivity 880 permille.
fi::Site171 clean_site(const char* id) {
  fi::Site171 site = fi::make_site171(
      id, id, fi::SiteKind171::MarineCage, 10000, 5000000,
      50000, 60000000, 120000000, 70000000, 60000000,
      10000000, 300000, 14000);
  site.nodes.push_back(fi::make_node171(
      "source_node", "Water source", fi::NodeKind171::WaterSource,
      -12000000, 0, 10000, 5000000, 4000000));
  site.nodes.push_back(fi::make_node171(
      "hub_node", "Feed hub", fi::NodeKind171::FeedHub,
      -4000000, 0, 10000, 6000000, 0));
  site.nodes.push_back(fi::make_node171(
      "gate_node", "Gate",
      fi::NodeKind171::Gate, 0, 0, 10000, 4000000, 0));
  site.nodes.push_back(fi::make_node171(
      "stock_unit", "Stock unit", fi::NodeKind171::StockUnit, 6000000,
      0, 350000, 3000000, -2500000));
  site.nodes.push_back(fi::make_node171(
      "storage_tank_node", "Storage tank", fi::NodeKind171::StorageTank,
      -4000000, 6000000, 10000, 1000000, -500000, 2000000,
      4000000));
  site.nodes.push_back(fi::make_node171(
      "meter_node", "Flow meter", fi::NodeKind171::FlowMeter,
      10000000, 0, 10000, 1000000, 0));
  const auto link = [&site](const char* link_id,
                            fi::LinkKind171 kind,
                            fi::Surface171 surface,
                            const char* from, const char* to,
                            std::int64_t length) {
    site.links.push_back(fi::make_link171(
        link_id, link_id, kind, surface, from, to, length,
        2000, 70000, 10000, 20000, 1000000, 2000000, 20000));
  };
  link("source_main", fi::LinkKind171::MainWaterway,
       fi::Surface171::Concrete, "source_node", "hub_node", 12000);
  link("gate_link", fi::LinkKind171::GateLink,
       fi::Surface171::Geomembrane, "hub_node", "gate_node", 2000);
  link("species_feed", fi::LinkKind171::LateralLink,
       fi::Surface171::Concrete, "gate_node", "stock_unit", 5000);
  link("storage_tank_tie", fi::LinkKind171::Connector,
       fi::Surface171::Earthen, "hub_node", "storage_tank_node", 3000);
  link("meter_spur", fi::LinkKind171::SpurLink,
       fi::Surface171::Concrete, "stock_unit", "meter_node", 1000);
  return site;
}

// A clean two-site state.
fi::State171 clean_state() {
  fi::State171 state;
  state.sites.push_back(clean_site("coastal_marine_cage"));
  state.sites.push_back(clean_site("ring_marine_cage"));
  return state;
}

void test_verdict_and_demo() {
  check(!fi::kRealWindowVerified && !fi::kRealClickVerified &&
            !fi::kGpuVerified && !fi::kRegisteredAsPanel &&
            fi::kEmbeddedInEcologyPanel &&
            fi::kEditorAppMounted &&
            !fi::kRuntimeGrowthSimulationDone &&
            !fi::kFeedingWateringSimulationDone &&
            !fi::kPersistenceDone && fi::kAuthoredFisheriesOnly &&
            fi::kAppPanelCount171 == 68 &&
            fi::kI18nEntryCount171 == 114 &&
            fi::kCjkMergeCount171 == 359 &&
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
  check(contains(fi::claim_runtime_growth_simulation171(),
                 "RuntimeGrowthSimulationRefused") &&
            contains(fi::claim_runtime_growth_simulation171(),
                     "NOT_DONE") &&
            contains(fi::claim_feeding_watering_simulation171(),
                     "FeedingWateringSimulationRefused") &&
            contains(fi::claim_feeding_watering_simulation171(),
                     "NOT_DONE") &&
            contains(fi::claim_persistence171(),
                     "PersistenceRefused") &&
            contains(fi::claim_real_window171(),
                     "RealWindowRefused") &&
            contains(fi::claim_real_window171(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const fi::State171 demo = fi::make_demo_state171();
  check(fi::validate_state171(demo).empty(),
        "demo structurally valid");
  const fi::Summary171 summary = fi::summary171(demo);
  check(summary.site_count == 11 &&
            summary.distinct_site_count == 10 &&
            summary.node_count == 60 &&
            summary.link_count == 50,
        "demo counts");
  check(summary.total_daily_water_demand_milli_m3 == 380000000 &&
            summary.mean_daily_water_demand_milli_m3 == 38000000 &&
            summary.total_site_area_milli_ha == 41450000 &&
            summary.mean_site_area_milli_ha == 4145000 &&
            summary.total_length_milli_km == 218000 &&
            summary.total_feed_supply_milli_m3_day ==
                442000000 &&
            summary.total_stock_feed_use_milli_m3_day ==
                380000000 &&
            summary.total_feed_losses_milli_m3_day == 52000000 &&
            summary.total_stored_water_milli_m3 == 20000000 &&
            summary.total_water_capacity_milli_m3 ==
                40000000 &&
            summary.mean_temperature_milli_c == 13500 &&
            summary.mean_connectivity_permille == 814 &&
            summary.withheld_site_count == 6 &&
            summary.stock_unit_count == 10 &&
            summary.mean_growth_stage_milli == 3000 &&
            summary.total_water_need_milli_mm_day == 50000,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.site_diag_count == 4 &&
            summary.node_diag_count == 0 &&
            summary.link_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<fi::Diagnostic171> diagnostics =
      fi::diagnostics171(demo);
  check(diag_of(diagnostics,
                fi::DiagnosticKind171::ParameterOutOfRange,
                "broken_link") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind171::SiteKindConflict,
                    "recycledless_hatchery") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind171::FeedImbalance,
                    "imbalanced_marine_cage") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind171::DanglingNode,
                    "dangling_marine_cage") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind171::DisconnectedComponent,
                    "disconnected_marine_cage") != nullptr &&
            diag_of(diagnostics,
                    fi::DiagnosticKind171::DuplicateSiteId,
                    "north_freshwater") != nullptr,
        "demo six named diagnostics");
  check(contains(fi::describe171(demo), "registry=68") &&
            contains(fi::describe171(demo),
                     "runtime_growth_simulation=NOT_DONE") &&
            contains(fi::describe171(demo),
                     "feeding_watering_simulation=NOT_DONE") &&
            contains(fi::describe171(demo),
                     "persistence=NOT_DONE") &&
            contains(fi::describe171(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing 6 -> 0.
  fi::State171 healed = demo;
  for (std::size_t expected = 5;; --expected) {
    std::string link;
    check(fi::heal_first171(&healed, &link).empty(),
          "demo heal step");
    check(contains(link, "disclosed placeholder"),
          "demo heal disclosed");
    check(fi::diagnostic_count171(healed) == expected,
          "demo heal strictly reducing");
    if (expected == 0) break;
  }
  const fi::Summary171 healed_summary = fi::summary171(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.site_count == 10 &&
            healed_summary.node_count == 60 &&
            healed_summary.link_count == 51 &&
            healed_summary.total_length_milli_km == 219001 &&
            healed_summary.total_stock_feed_use_milli_m3_day ==
                390000000 &&
            healed_summary.mean_connectivity_permille == 856 &&
            healed_summary.withheld_site_count == 0,
        "demo healed known totals");
  check(contains(fi::heal_first171(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(fi::heal_first171(nullptr, nullptr),
                 "NullTarget"),
        "heal null refused by name");
}

void test_pure_functions() {
  const fi::State171 clean = clean_state();
  check(fi::diagnostic_count171(clean) == 0,
        "clean state no diagnostics");
  const fi::SiteEvaluation171 evaluation =
      fi::evaluate_site171(clean, "coastal_marine_cage");
  check(evaluation.known && !evaluation.withheld &&
            evaluation.status == "ok" &&
            evaluation.node_count == 6 &&
            evaluation.link_count == 5 &&
            evaluation.component_count == 1 &&
            evaluation.junction_count == 0 &&
            evaluation.water_source_count == 1 &&
            evaluation.stock_unit_count == 1 &&
            evaluation.storage_tank_count == 1 &&
            evaluation.total_net_flow_milli_m3_day == 1000000 &&
            evaluation.total_stored_water_milli_m3 ==
                2000000 &&
            evaluation.total_water_capacity_milli_m3 ==
                4000000 &&
            evaluation.storage_tank_fill_permille == 500 &&
            evaluation.distinct_node_kind_count == 6 &&
            evaluation.distinct_link_kind_count == 5 &&
            evaluation.distinct_surface_count == 3 &&
            evaluation.total_length_milli_km == 23000 &&
            evaluation.total_link_flow_milli_m3_day == 5000000 &&
            evaluation.total_link_flow_capacity_milli_m3_day ==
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
  const fi::Site171& site = clean.sites[0];
  check(fi::node_degree171(site, "hub_node") == 3 &&
            fi::node_degree171(site, "meter_node") == 1 &&
            fi::node_degree171(site, "ghost_node") == 0 &&
            fi::component_count171(site) == 1 &&
            fi::link_kind_count171(site,
                                   fi::LinkKind171::LateralLink) ==
                1 &&
            fi::node_kind_count171(site,
                                  fi::NodeKind171::StorageTank) ==
                1,
        "degree and kind counts");
  check(fi::expected_seepage171(site.links[0]) == 20000,
        "expected seepage flow times seepage share");

  const fi::State171 demo = fi::make_demo_state171();
  const fi::SiteEvaluation171 north =
      fi::evaluate_site171(demo, "north_freshwater");
  check(north.withheld &&
            contains(north.status, "DuplicateSiteId") &&
            north.connectivity_permille == 820,
        "duplicate site evaluation withheld by name");
  const fi::SiteEvaluation171 split = fi::evaluate_site171(
      demo, "disconnected_marine_cage");
  check(split.withheld &&
            contains(split.status, "DisconnectedComponent") &&
            split.component_count == 2 &&
            split.connectivity_permille == 400,
        "disconnected evaluation withheld, connectivity "
        "divided by components");
  const fi::SiteEvaluation171 dc =
      fi::evaluate_site171(demo, "indoor_recirculating_hall");
  check(!dc.withheld && dc.connectivity_permille == 740 &&
            dc.storage_tank_fill_permille == 500,
        "indoor_recirculating evaluation clean known values");
  const fi::SiteEvaluation171 unknown =
      fi::evaluate_site171(demo, "no_such_site");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownSite"),
        "unknown site withheld by name");
  const std::vector<fi::SiteRow171> rows =
      fi::site_rows171(demo);
  check(rows.size() == 11 &&
            rows[0].site_id == "north_freshwater" &&
            rows[0].kind == "freshwater_aquaculture" &&
            rows[10].status == "DuplicateSiteId",
        "site rows read");
  const std::vector<fi::LinkRow171> link_rows =
      fi::link_rows171(demo);
  check(link_rows.size() == 55 &&
            link_rows[0].link_id == "source_main" &&
            link_rows[0].from_node == "source_node",
        "link rows read");
  const std::vector<fi::NodeRow171> node_rows =
      fi::node_rows171(demo);
  check(node_rows.size() == 66 &&
            node_rows[3].site_id == "north_freshwater" &&
            node_rows[3].node_id == "stock_unit" &&
            node_rows[3].kind == "stock_unit" &&
            node_rows[3].species == "grass_carp" &&
            node_rows[3].growth_stage_milli == 3000 &&
            node_rows[3].hydration_milli_permille ==
                350000 &&
            node_rows[3].status == "ok",
        "node rows read with species definition");
  // An empty name does not withhold a figure.
  fi::State171 unnamed = clean_state();
  unnamed.sites[0].name = "";
  const fi::SiteEvaluation171 unnamed_eval =
      fi::evaluate_site171(unnamed, "coastal_marine_cage");
  check(!unnamed_eval.withheld &&
            fi::diagnostic_count171(unnamed) == 1,
        "empty name diagnosed but does not withhold");
}

// One authored defect, named, healed strictly
// reducing (the state is otherwise clean).
void expect_heal(fi::State171 state,
                 fi::DiagnosticKind171 kind, const char* what) {
  const std::size_t before = fi::diagnostic_count171(state);
  check(before >= 1, what);
  bool found = false;
  for (const fi::Diagnostic171& diagnostic :
       fi::diagnostics171(state))
    if (diagnostic.kind == kind) found = true;
  check(found, what);
  std::string link;
  check(fi::heal_first171(&state, &link).empty(), what);
  check(fi::diagnostic_count171(state) < before, what);
  check(contains(link, fi::diagnostic_kind_name171(kind)),
        what);
  check(contains(link, "disclosed placeholder"), what);
}

void test_diagnostic_kinds() {
  using Kind = fi::DiagnosticKind171;
  {
    fi::State171 state = clean_state();
    state.sites.push_back(state.sites[0]);
    expect_heal(state, Kind::DuplicateSiteId,
                "duplicate site id named and healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].name = "  ";
    expect_heal(state, Kind::EmptySiteName,
                "empty site name named and healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].annual_rainfall_milli_cm = 400000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "site annual rainfall out of range named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[0].hydration_milli_permille = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "node hydration out of range named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].length_milli_km = 0;
    expect_heal(state, Kind::ParameterOutOfRange,
                "link length out of range named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].kind = fi::SiteKind171::Hatchery;
    state.sites[0].recycled_share_milli_permille = 0;
    expect_heal(state, Kind::SiteKindConflict,
                "hatchery recycled window named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].kind = fi::SiteKind171::IndoorRecirculating;
    state.sites[0].annual_rainfall_milli_cm = 50000;
    expect_heal(state, Kind::SiteKindConflict,
                "indoor_recirculating nonzero annual rainfall named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes.push_back(state.sites[0].nodes[0]);
    expect_heal(state, Kind::DuplicateNodeId,
                "duplicate node id named and healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links.push_back(state.sites[0].links[0]);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link id named and healed");
  }
  {
    fi::State171 state = clean_state();
    fi::Link171 copy = state.sites[0].links[0];
    copy.id = "source_main_copy";
    state.sites[0].links.push_back(copy);
    expect_heal(state, Kind::DuplicateLink,
                "duplicate link signature named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].kind = fi::SiteKind171::FreshwaterAquaculture;
    state.sites[0].waterway_pressure_milli_kpa = 220000;
    expect_heal(state, Kind::TopologyConflict,
                "lateral_link/rating in freshwater_aquaculture named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].surface =
        fi::Surface171::DrinkerLine;
    expect_heal(state, Kind::TopologyConflict,
                "drinker_line outside indoor_recirculating/hatchery/rice_fish named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].kind = fi::SiteKind171::GrazingPasture;
    state.sites[0].site_area_milli_ha = 100000;
    state.sites[0].links[0].pressure_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "grazing_pasture rating cap named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].kind = fi::SiteKind171::Fattening;
    state.sites[0].recycled_share_milli_permille = 300000;
    state.sites[0].site_area_milli_ha = 50000;
    state.sites[0].annual_rainfall_milli_cm = 100000;
    state.sites[0].temperature_milli_c = 20000;
    state.sites[0].links[0].pressure_rating_milli_kpa = 35000;
    expect_heal(state, Kind::TopologyConflict,
                "fattening rating cap named/healed");
  }
  {
    fi::State171 state = clean_state();
    for (fi::Link171& link : state.sites[0].links)
      link.surface = fi::Surface171::DrinkerLine;
    state.sites[0].kind = fi::SiteKind171::IndoorRecirculating;
    state.sites[0].annual_rainfall_milli_cm = 0;
    state.sites[0].waterway_pressure_milli_kpa = 100000;
    for (fi::Link171& link : state.sites[0].links) {
      link.pressure_rating_milli_kpa = 100000;
      link.seepage_share_milli_permille = 50000;
      link.seepage_milli_m3_day = 50000;
    }
    state.sites[0].links[2].kind = fi::LinkKind171::MainWaterway;
    expect_heal(state, Kind::TopologyConflict,
                "indoor_recirculating seepage share cap named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].gate_count_milli = 1500;
    expect_heal(state, Kind::TopologyConflict,
                "fractional gates named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[1].to_node = "hub_node";
    expect_heal(state, Kind::TopologyConflict,
                "self-loop link named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].pressure_rating_milli_kpa = 400;
    expect_heal(state, Kind::TopologyConflict,
                "rating under aeration pressure named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[1].to_node = "stock_unit";
    expect_heal(state, Kind::TopologyConflict,
                "gate link without gate "
                "named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[4].kind = fi::LinkKind171::BuriedPipe;
    expect_heal(state, Kind::TopologyConflict,
                "buried_pipe without pump/feed_hub "
                "named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links.push_back(fi::make_link171(
        "meter_tie", "meter_tie", fi::LinkKind171::Connector,
        fi::Surface171::Concrete, "hub_node", "meter_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "meter degree above one named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes.push_back(fi::make_node171(
        "junction_node", "Junction node",
        fi::NodeKind171::Junction, 0, 3000000, 10000, 1000000,
        0));
    state.sites[0].links.push_back(fi::make_link171(
        "junction_tie", "junction_tie", fi::LinkKind171::Connector,
        fi::Surface171::Concrete, "hub_node", "junction_node",
        4000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::TopologyConflict,
                "junction degree below two named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[0].net_flow_milli_m3_day = -1000000;
    expect_heal(state, Kind::TopologyConflict,
                "water_source negative net flow named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].net_flow_milli_m3_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "stock_unit positive net flow named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[1].net_flow_milli_m3_day = 1000000;
    expect_heal(state, Kind::TopologyConflict,
                "passive node net flow named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].stored_water_milli_m3 = 1000000;
    state.sites[0].nodes[3].water_capacity_milli_m3 =
        2000000;
    expect_heal(state, Kind::TopologyConflict,
                "stored water on species node named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[4].stored_water_milli_m3 = 0;
    state.sites[0].nodes[4].water_capacity_milli_m3 = 0;
    expect_heal(state, Kind::TopologyConflict,
                "storage_tank net flow without water capacity "
                "named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[0].net_flow_milli_m3_day = 6000000;
    expect_heal(state, Kind::CapacityExceeded,
                "net flow over flow capacity named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[4].stored_water_milli_m3 = 5000000;
    expect_heal(state, Kind::CapacityExceeded,
                "stored over water capacity named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].seepage_milli_m3_day = 900000;
    expect_heal(state, Kind::SeepageConflict,
                "seepage disagreement named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].feed_supply_milli_m3_day = 90000000;
    expect_heal(state, Kind::FeedImbalance,
                "water imbalance named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links.push_back(fi::make_link171(
        "ghost_spur", "ghost_spur", fi::LinkKind171::SpurLink,
        fi::Surface171::Concrete, "hub_node", "ghost_node",
        5000, 2000, 70000, 10000, 20000, 1000000, 2000000,
        20000));
    expect_heal(state, Kind::DanglingNode,
                "dangling node named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes.push_back(fi::make_node171(
        "spare_node", "Spare node", fi::NodeKind171::Pump, 0,
        -3000000, 10000, 1000000, 0));
    expect_heal(state, Kind::IsolatedNode,
                "isolated node named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[3].from_node = "stock_unit";
    state.sites[0].links[3].to_node = "storage_tank_node";
    state.sites[0].links[4].from_node = "storage_tank_node";
    state.sites[0].links[4].to_node = "meter_node";
    state.sites[0].links.erase(state.sites[0].links.begin() +
                               2);
    expect_heal(state, Kind::DisconnectedComponent,
                "disconnected component named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.capacity = 1;
    expect_heal(state, Kind::CapacityExceeded,
                "site rows over capacity named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.max_nodes_per_site = 5;
    expect_heal(state, Kind::CapacityExceeded,
                "nodes over authored bound named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.max_links_per_site = 4;
    expect_heal(state, Kind::CapacityExceeded,
                "links over authored bound named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.max_total_length_per_site = 10000;
    expect_heal(state, Kind::CapacityExceeded,
                "total length over bound named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].daily_water_demand_milli_m3 = 200000000;
    expect_heal(state, Kind::CapacityExceeded,
                "daily demand over capacity named/healed");
  }
  {
    fi::State171 state = clean_state();
    state.sites[0].links[0].flow_milli_m3_day = 3000000;
    state.sites[0].links[0].seepage_milli_m3_day = 60000;
    expect_heal(state, Kind::CapacityExceeded,
                "link flow over capacity named/healed");
  }
  // StorageTank filling and release are both authored
  // clean; only the sign rules above bind.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[4].net_flow_milli_m3_day = 500000;
    check(fi::diagnostic_count171(state) == 0,
          "storage_tank release authored clean");
    state.sites[0].nodes[4].net_flow_milli_m3_day = -500000;
    check(fi::diagnostic_count171(state) == 0,
          "storage_tank fill authored clean");
  }
}


void test_species_definitions() {
  using Kind = fi::DiagnosticKind171;
  // Water-stress: hydration under twenty milli
  // permille per milli mm/day of water need.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].hydration_milli_permille =
        50000;
    expect_heal(state, Kind::WaterStressRisk,
                "water-stress risk named/healed");
  }
  // OverSaturationRisk: hydration over 900000 on a
  // non-shrimp species in a non-fattening site.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].hydration_milli_permille =
        950000;
    expect_heal(state, Kind::OverSaturationRisk,
                "over-saturation named/healed");
  }
  // Shrimp is exempt from over-saturation.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].species = fi::Species171::Shrimp;
    state.sites[0].nodes[3].hydration_milli_permille =
        950000;
    check(fi::diagnostic_count171(state) == 0,
          "shrimp over-saturation exempt authored clean");
  }
  // Temperature conflict: ambient outside the
  // species window.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "temperature conflict named/healed");
  }
  // Inverted temperature window.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].temp_min_milli_c = 40000;
    state.sites[0].nodes[3].temp_max_milli_c = 10000;
    expect_heal(state, Kind::TemperatureConflict,
                "inverted temp window named/healed");
  }
  // Species definition must match the node kind:
  // unstocked species on a stock_unit.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].species = fi::Species171::Unstocked;
    expect_heal(state, Kind::TopologyConflict,
                "unstocked stock_unit named/healed");
  }
  // Non-unstocked species on a passive node.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[1].species = fi::Species171::Crab;
    state.sites[0].nodes[1].growth_stage_milli = 2000;
    state.sites[0].nodes[1].water_need_milli_mm_day = 4000;
    state.sites[0].nodes[1].light_need_milli_hours_day =
        7000;
    expect_heal(state, Kind::TopologyConflict,
                "species on passive node named/healed");
  }
  // Growth stage out of its legal domain is a
  // parameter diagnostic, never clamped silently.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].growth_stage_milli = 6000;
    expect_heal(state, Kind::ParameterOutOfRange,
                "growth stage out of range named/healed");
  }
  // Transactional species edits: a set_node that
  // would author water-stress is refused whole.
  {
    fi::State171 state = clean_state();
    const std::string before = fi::serialize171(state);
    fi::Node171 dry = *state.sites[0].find_node("stock_unit");
    dry.hydration_milli_permille = 10000;
    check(contains(fi::set_node171(&state, "coastal_marine_cage",
                                   dry),
                   "WaterStressRisk"),
          "water-stress edit refused by name");
    check(fi::serialize171(state) == before,
          "refused water-stress edit byte-identical");
    // A different species authored atomically is
    // accepted (crab, finishing, warmer window).
    fi::Node171 crab =
        *state.sites[0].find_node("stock_unit");
    crab.species = fi::Species171::Crab;
    crab.growth_stage_milli = 4000;
    crab.water_need_milli_mm_day = 6000;
    crab.light_need_milli_hours_day = 9000;
    crab.temp_min_milli_c = 10000;
    crab.temp_max_milli_c = 35000;
    check(fi::set_node171(&state, "coastal_marine_cage", crab)
              .empty(),
          "atomic species definition edit accepted");
    const fi::SiteEvaluation171 evaluation =
        fi::evaluate_site171(state, "coastal_marine_cage");
    check(!evaluation.withheld &&
              evaluation.mean_growth_stage_milli == 4000 &&
              evaluation.total_water_need_milli_mm_day ==
                  6000 &&
              evaluation.mean_light_need_milli_hours_day ==
                  9000,
          "species aggregates follow authored species");
    // Site ambient outside the crab window is
    // refused whole.
    const std::string before_params =
        fi::serialize171(state);
    const std::string error = fi::set_site_params171(
        &state, "coastal_marine_cage", fi::SiteKind171::MarineCage,
        10000, 5000000, 50000, 60000000, 120000000,
        70000000, 60000000, 10000000, 300000, 5000);
    check(contains(error, "TemperatureConflict"),
          "ambient outside species window refused by name");
    check(fi::serialize171(state) == before_params,
          "refused temperature params byte-identical");
  }
  // Withheld by name under water-stress: the site
  // figure is not guessed.
  {
    fi::State171 state = clean_state();
    state.sites[0].nodes[3].hydration_milli_permille =
        10000;
    const fi::SiteEvaluation171 evaluation =
        fi::evaluate_site171(state, "coastal_marine_cage");
    check(evaluation.withheld &&
              contains(evaluation.status, "WaterStressRisk"),
          "water-stress evaluation withheld by name");
  }
}

void test_edits_and_refusals() {
  fi::State171 state = clean_state();
  const auto unchanged = [&state](const std::string& before,
                                  const char* what) {
    check(fi::serialize171(state) == before, what);
  };

  check(fi::add_site171(&state, clean_site("extra_site"))
            .empty() &&
            state.sites.size() == 3,
        "add site");
  {
    const std::string before = fi::serialize171(state);
    const std::string error =
        fi::add_site171(&state, clean_site("extra_site"));
    check(contains(error, "DuplicateSiteId"),
          "add duplicate site refused by name");
    unchanged(before, "refused add site byte-identical");
  }
  check(fi::rename_site_id171(&state, "extra_site",
                              "renamed_site")
                .empty() &&
            state.find_site("renamed_site") != nullptr,
        "rename site id");
  check(fi::set_site_name171(&state, "renamed_site",
                             "Renamed Site")
            .empty(),
        "set site name");
  {
    const std::string before = fi::serialize171(state);
    check(contains(fi::set_site_name171(&state, "renamed_site",
                                        ""),
                   "EmptySiteName"),
          "empty site name edit refused by name");
    unchanged(before, "refused set name byte-identical");
  }
  // Atomic site kind + parameters: marine_cage to
  // hatchery in one edit, no intermediate conflict.
  check(fi::set_site_params171(
            &state, "renamed_site", fi::SiteKind171::Hatchery,
            10000, 200000, 50000, 20000000, 40000000, 24000000,
            20000000, 4000000, 600000, 15000)
            .empty(),
        "set site params atomically");
  {
    const std::string before = fi::serialize171(state);
    // FreshwaterAquaculture pressure would strand every
    // link rating under it: refused whole.
    const std::string error = fi::set_site_params171(
        &state, "renamed_site", fi::SiteKind171::FreshwaterAquaculture,
        220000, 20000000, 50000, 80000000, 160000000, 90000000,
        80000000, 10000000, 300000, 12000);
    check(contains(error, "TopologyConflict"),
          "params stranding link ratings refused by name");
    unchanged(before, "refused set params byte-identical");
    const std::string imbalance = fi::set_site_params171(
        &state, "renamed_site", fi::SiteKind171::Hatchery,
        10000, 200000, 50000, 20000000, 40000000, 90000000,
        20000000, 4000000, 600000, 15000);
    check(contains(imbalance, "FeedImbalance"),
          "imbalanced params refused by name");
    unchanged(before, "refused imbalance byte-identical");
  }
  check(contains(fi::remove_site171(&state, "no_such_site"),
                 "SiteUnknown"),
        "remove unknown site refused by name");
  check(fi::remove_site171(&state, "renamed_site").empty() &&
            state.sites.size() == 2,
        "remove site");

  // Node edits.
  check(fi::add_node171(&state, "coastal_marine_cage",
                       fi::make_node171(
                           "spare_pump", "Spare pump",
                           fi::NodeKind171::Pump, 0, -3000000,
                           10000, 1000000, 0))
            .empty() == false,
        "add isolated node refused (would diagnose)");
  {
    const std::string before = fi::serialize171(state);
    fi::Node171 bad = *state.sites[0].find_node("source_node");
    bad.net_flow_milli_m3_day = -1000000;
    check(contains(fi::set_node171(&state, "coastal_marine_cage",
                                  bad),
                   "TopologyConflict"),
          "water_source negative net flow edit refused");
    unchanged(before, "refused set node byte-identical");
    fi::Node171 over = *state.sites[0].find_node("storage_tank_node");
    over.stored_water_milli_m3 = 9000000;
    check(contains(fi::set_node171(&state, "coastal_marine_cage",
                                  over),
                   "CapacityExceeded"),
          "stored over water capacity edit refused");
    unchanged(before, "refused storage_tank edit byte-identical");
  }
  {
    fi::Node171 store = *state.sites[0].find_node("storage_tank_node");
    store.net_flow_milli_m3_day = 500000;  // release
    check(fi::set_node171(&state, "coastal_marine_cage", store)
              .empty(),
          "storage_tank release edit accepted");
    store.net_flow_milli_m3_day = -500000;  // fill again
    check(fi::set_node171(&state, "coastal_marine_cage", store)
              .empty(),
          "storage_tank fill edit accepted");
  }
  check(fi::rename_node_id171(&state, "coastal_marine_cage",
                             "meter_node", "meter_main")
                .empty() &&
            state.sites[0].find_node("meter_main") != nullptr &&
            state.sites[0].links[4].to_node == "meter_main",
        "rename node rewrites link references");
  check(contains(fi::remove_node171(&state, "coastal_marine_cage",
                                   "hub_node"),
                 "EditCreatesDiagnostic"),
        "remove touched node refused by name");
  check(contains(fi::rename_node_id171(&state,
                                      "coastal_marine_cage",
                                      "ghost_node", "x_node"),
                 "NodeUnknown"),
        "rename unknown node refused by name");

  // Link edits.
  {
    const std::string before = fi::serialize171(state);
    fi::Link171 bad = *state.sites[0].find_link("source_main");
    bad.pressure_rating_milli_kpa = 400;
    check(contains(fi::set_link171(&state, "coastal_marine_cage",
                                   bad),
                   "TopologyConflict"),
          "rating under aeration pressure edit refused");
    unchanged(before, "refused set link byte-identical");
    fi::Link171 lossy = *state.sites[0].find_link("source_main");
    lossy.seepage_milli_m3_day = 900000;
    check(contains(fi::set_link171(&state, "coastal_marine_cage",
                                   lossy),
                   "SeepageConflict"),
          "seepage disagreement edit refused");
    unchanged(before, "refused seepage edit byte-identical");
  }
  check(fi::add_link171(&state, "coastal_marine_cage",
                        fi::make_link171(
                            "hub_gate_link", "hub_gate_link",
                            fi::LinkKind171::Connector,
                            fi::Surface171::SteelPipe, "hub_node",
                            "gate_node", 2500, 1000, 50000,
                            10000, 20000, 500000, 1000000,
                            10000))
            .empty(),
        "add parallel connector link");
  check(fi::rename_link_id171(&state, "coastal_marine_cage",
                              "hub_gate_link", "hub_gate_connector")
            .empty(),
        "rename link id");
  check(fi::swap_link171(&state, "coastal_marine_cage",
                         "source_main", "hub_gate_connector")
            .empty(),
        "swap links");
  check(fi::remove_link171(&state, "coastal_marine_cage",
                           "hub_gate_connector")
            .empty(),
        "remove link");
  check(contains(fi::remove_link171(&state,
                                    "coastal_marine_cage",
                                    "no_such_link"),
                 "LinkUnknown"),
        "remove unknown link refused by name");

  // Authored bounds.
  check(fi::set_capacity171(&state, 8).empty() &&
            state.capacity == 8,
        "set capacity");
  {
    const std::string before = fi::serialize171(state);
    check(contains(fi::set_capacity171(&state, 1),
                   "CapacityExceeded"),
          "capacity under rows refused by name");
    unchanged(before, "refused capacity byte-identical");
    check(contains(fi::set_limits171(&state, 5, 256, 100000000),
                   "CapacityExceeded"),
          "node bound under nodes refused by name");
    unchanged(before, "refused limits byte-identical");
  }
  check(fi::set_limits171(&state, 128, 256, 100000000).empty(),
        "set limits");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  fi::State171 demo;
  check(fi::load_demo171(&demo).empty() &&
            fi::diagnostic_count171(demo) == 6,
        "load demo");
  check(fi::set_site_name171(&demo, "coastal_marine_cage",
                             "City MarineCage")
            .empty(),
        "unrelated edit with diagnostics present");
  check(fi::clear171(&demo).empty() && demo.sites.empty(),
        "clear");
  check(contains(fi::add_site171(nullptr, clean_site("x_site")),
                 "NullTarget"),
        "add site null refused by name");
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
  const fi::State171 demo = fi::make_demo_state171();
  const std::string text = fi::serialize171(demo);
  fi::State171 round;
  check(fi::deserialize171(text, &round).empty(),
        "demo deserialize accepted");
  check(round == demo && fi::serialize171(round) == text,
        "demo round-trip exact, diagnostics preserved");
  check(fi::diagnostic_count171(round) == 6,
        "diagnostic state round-trips as diagnostics");
  const fi::State171 clean = clean_state();
  fi::State171 clean_round;
  check(fi::deserialize171(fi::serialize171(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");

  const auto malformed = [&text](const std::string& bad,
                                 const char* needle,
                                 const char* what) {
    fi::State171 target = clean_state();
    const std::string before = fi::serialize171(target);
    const std::string error = fi::deserialize171(bad, &target);
    check(contains(error, needle), what);
    check(fi::serialize171(target) == before, what);
  };
  malformed(replaced(text, "weftforge-fisheries171 1",
                     "weftforge-fisheries171 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired",
            "authored-only false refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "sites count=11",
                     "sites count=999"),
            "count_range", "site count range refused");
  malformed(replaced(text, "site_kind=freshwater_aquaculture",
                     "site_kind=skyway"),
            "Malformed:site_kind",
            "bad site kind refused");
  malformed(replaced(text, "kind=water_source", "kind=void"),
            "Malformed:node_kind", "bad node kind refused");
  malformed(replaced(text, "surface=earthen", "surface=ice"),
            "Malformed:link_surface",
            "bad surface refused");
  malformed(replaced(text, "name=north_freshwater",
                     "name=north%2ffreshwater_aquaculture"),
            "name_escape", "lowercase escape refused");
  malformed(replaced(text, "name=north_freshwater",
                     "name=north freshwater_aquaculture"),
            "Malformed:site_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=north_freshwater",
                     "id=north..freshwater_aquaculture"),
            "SiteIdInvalid", "invalid site id refused");
  malformed(replaced(text, "from_node=source_node",
                     "from_node=gen..node"),
            "LinkNodeInvalid",
            "invalid node reference refused");
  malformed(replaced(text, "length_milli_km=12000",
                     "length_milli_km=012000"),
            "Malformed:link_length",
            "noncanonical number refused");
  malformed(replaced(text, "stored_water_milli_m3=2000000",
                     "stored_water_milli_m3=02000000"),
            "Malformed:node_stored_water",
            "noncanonical stored water refused");
  malformed(replaced(text, "species=grass_carp", "species=skyweed"),
            "Malformed:node_species", "bad species refused");
  malformed(replaced(text, "growth_stage_milli=3000",
                     "growth_stage_milli=03000"),
            "Malformed:node_growth_stage",
            "noncanonical growth stage refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
  check(contains(fi::deserialize171(text, nullptr),
                 "NullTarget"),
        "deserialize null refused by name");
}

// Headless frame evidence: the real
// draw_ecology with the fisheries171 section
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

struct Frame171 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame171(Frame171& frame, UiContext& ui,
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

  Frame171 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  fi::State171& fisheries = frame.state.fisheries171;
  check(fi::load_demo171(&fisheries).empty(),
        "frame load authored demo");
  fisheries.last_status =
      "loaded authored demo (11 site rows, 10 "
      "distinct, 60 nodes, 50 links, 6 named "
      "diagnostics; authored data only, nothing is "
      "grown, fed or watered)";
  fisheries.last_error =
      "Fisheries171ParameterOutOfRange:entity=link:"
      "subject=broken_link:"
      "field=source_main:length_milli_km:"
      "link=source_main:length_milli_km=0:"
      "range=1..10000000";
  render_frame171(frame, ui, width, height);
  const fi::Probe171& probe =
      frame.result.fisheries171_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.site_count == 11 && probe.node_count == 60 &&
            probe.link_count == 50 &&
            probe.total_daily_water_demand_milli_m3 ==
                380000000 &&
            probe.mean_daily_water_demand_milli_m3 ==
                38000000 &&
            probe.total_length_milli_km == 218000 &&
            probe.mean_connectivity_permille == 814 &&
            probe.stock_unit_count == 10 &&
            probe.mean_growth_stage_milli == 3000 &&
            probe.diagnostic_count == 6 &&
            probe.site_rows.size() == 11 &&
            probe.link_rows.size() == 55 &&
            probe.node_rows.size() == 66 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "fisheries171 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_growth_simulation=NOT_DONE") &&
            contains(probe.footer,
                     "feeding_watering_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("fisheries171_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(fi::heal_first171(&fisheries, nullptr).empty(),
          "frame heal step");
  fisheries.last_error.clear();
  fisheries.last_status =
      "all diagnostics healed (length clamped to legal "
      "bound, recycled share clamped into the "
      "hatchery window, stock feed use rebalanced "
      "to feed supply minus feed losses, dangling "
      "spur_link repointed at the water_source node, "
      "placeholder connector link authored between "
      "components, duplicate site dropped; runtime "
      "growth simulation NOT_DONE, waterway "
      "simulation NOT_DONE)";
  render_frame171(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.site_count == 10 && probe.node_count == 60 &&
            probe.link_count == 51 &&
            probe.total_daily_water_demand_milli_m3 ==
                380000000 &&
            probe.mean_daily_water_demand_milli_m3 ==
                38000000 &&
            probe.total_length_milli_km == 219001 &&
            probe.mean_connectivity_permille == 856 &&
            probe.summary.status == "ok" &&
            probe.site_rows[1].site_id == "coastal_marine_cage" &&
            probe.site_rows[1].kind == "marine_cage" &&
            probe.site_rows[1].status == "ok" &&
            probe.link_rows[0].site_id ==
                "north_freshwater" &&
            probe.link_rows[0].link_id ==
                "source_main" &&
            probe.link_rows[0].kind == "main_waterway" &&
            probe.node_rows[3].species == "grass_carp",
        "healed fisheries171 stands in frame, rows read");
  (void)capture("fisheries171_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  fi::SectionResult171 null_section =
      fi::render_section171(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "fisheries171 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance171-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_species_definitions();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor171 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
