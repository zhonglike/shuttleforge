// One-hundred-sixty-fourth cut B group: editor
// building / construction definition upgrade data
// layer (editor_building164.h), mounted as a
// section of the existing Building panel
// (panels79 draw_building over building65, below
// the building65 component rows / selected
// component editor / report / footprint map; no
// new panel exists in the registry and the
// upgraded definitions sit beside the building65
// components they extend).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - building definitions (id, name, category
//     residential/commercial/industrial/defense/
//     infrastructure, floors/footprint/height
//     parameters with stated legal domains,
//     category agreement) and part tables
//     (foundation/wall/floor/roof/door/window/
//     stair/column/beam kinds, material, support
//     link, level, dimensions, load capacity /
//     dead load / durability) as support-chain /
//     load-ratio / integrity pure functions
//     withheld by name;
//   - named diagnostics (duplicate building id,
//     empty name, parameter out of range,
//     category conflict, duplicate part id,
//     duplicate part, part conflict, support
//     broken, load over limit, no foundation, no
//     roof, no door, authored capacity) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Building panel frames (the real
//     draw_building with the building164 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime construction / placement
// simulation NOT_DONE, persistence NOT_DONE; real
// window / real click / GPU NOT_VERIFIED
// (injected ImGui IO + CPU rasterisation only).
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor164.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance164-20261227).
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

#include "weftforge/editor/editor_building164.h"
#include "weftforge/editor/editor_building65.h"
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

namespace bd = wf::editor::building164;
namespace b65 = wf::editor::building65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const bd::Diagnostic164* diag_of(
    const std::vector<bd::Diagnostic164>& diagnostics,
    bd::DiagnosticKind164 kind, const char* subject) {
  for (const bd::Diagnostic164& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean shell: foundation, two walls, floor,
// door, window, roof (dead load 17600 milli kN).
void add_shell(bd::Building164* building) {
  building->parts.push_back(bd::make_part164(
      "foundation", bd::PartKind164::Foundation,
      bd::Material164::Concrete, "", 0, 10000, 8000, 500,
      100000, 5000, 900));
  building->parts.push_back(bd::make_part164(
      "wall_a", bd::PartKind164::Wall, bd::Material164::Brick,
      "foundation", 0, 10000, 300, 3000, 50000, 3000, 850));
  building->parts.push_back(bd::make_part164(
      "wall_b", bd::PartKind164::Wall, bd::Material164::Brick,
      "foundation", 0, 8000, 300, 3000, 50000, 2800, 850));
  building->parts.push_back(bd::make_part164(
      "floor", bd::PartKind164::Floor,
      bd::Material164::Concrete, "wall_a", 1, 9800, 7800, 300,
      40000, 4000, 880));
  building->parts.push_back(bd::make_part164(
      "door", bd::PartKind164::Door, bd::Material164::Wood,
      "wall_a", 0, 1000, 100, 2100, 0, 200, 700));
  building->parts.push_back(bd::make_part164(
      "window", bd::PartKind164::Window,
      bd::Material164::Glass, "wall_b", 0, 1200, 100, 1200,
      0, 100, 600));
  building->parts.push_back(bd::make_part164(
      "roof", bd::PartKind164::Roof, bd::Material164::Brick,
      "wall_b", 1, 10400, 8400, 1500, 20000, 2500, 820));
}

// A clean two-building state: cottage and office.
bd::State164 clean_state() {
  bd::State164 state;
  bd::Building164 cottage = bd::make_building164(
      "cottage", "Cottage", bd::Category164::Residential, 2,
      80000, 7000);
  add_shell(&cottage);
  state.buildings.push_back(cottage);
  bd::Building164 office = bd::make_building164(
      "office", "Office", bd::Category164::Commercial, 5,
      600000, 18000);
  add_shell(&office);
  state.buildings.push_back(office);
  return state;
}

void test_verdict_and_demo() {
  check(!bd::kRealWindowVerified && !bd::kRealClickVerified &&
            !bd::kGpuVerified && !bd::kRegisteredAsPanel &&
            bd::kEmbeddedInBuildingPanel &&
            bd::kEditorAppMounted &&
            !bd::kRuntimeConstructionDone &&
            !bd::kPersistenceDone &&
            bd::kAuthoredBuildingOnly &&
            bd::kAppPanelCount164 == 68 &&
            bd::kI18nEntryCount164 == 114 &&
            bd::kCjkMergeCount164 == 359 &&
            !bd::kA3Authorized && !bd::kBeyondUeClaimed,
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
  check(contains(bd::claim_runtime_construction164(),
                 "RuntimeConstructionNotDone") &&
            contains(bd::claim_persistence164(),
                     "PersistenceNotDone") &&
            contains(bd::claim_real_window164(),
                     "RealWindowNotVerified"),
        "honest-gap claims named");

  const bd::State164 demo = bd::make_demo_state164();
  check(bd::validate_state164(demo).empty(),
        "demo structurally valid");
  const bd::Summary164 summary = bd::summary164(demo);
  check(summary.building_count == 11 &&
            summary.distinct_building_count == 10 &&
            summary.part_count == 68,
        "demo counts");
  check(summary.total_footprint_milli_m2 == 4680000 &&
            summary.mean_height_milli_m == 10450 &&
            summary.total_dead_load_milli_kn == 172500 &&
            summary.withheld_building_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.building_diag_count == 3 &&
            summary.part_diag_count == 2 &&
            summary.capacity_count == 1 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<bd::Diagnostic164> diagnostics =
      bd::diagnostics164(demo);
  check(diag_of(diagnostics,
                bd::DiagnosticKind164::ParameterOutOfRange,
                "broken_hut") != nullptr &&
            diag_of(diagnostics,
                    bd::DiagnosticKind164::NoRoof,
                    "roofless_house") != nullptr &&
            diag_of(diagnostics,
                    bd::DiagnosticKind164::SupportBroken,
                    "floating_annex") != nullptr &&
            diag_of(diagnostics,
                    bd::DiagnosticKind164::LoadOverLimit,
                    "overloaded_shed") != nullptr &&
            diag_of(diagnostics,
                    bd::DiagnosticKind164::CapacityExceeded,
                    "crowded_hall") != nullptr &&
            diag_of(diagnostics,
                    bd::DiagnosticKind164::DuplicateBuildingId,
                    "cottage") != nullptr,
        "demo six named diagnostics");
  check(contains(bd::describe164(demo), "registry=68") &&
            contains(bd::describe164(demo),
                     "runtime_construction=NOT_DONE") &&
            contains(bd::describe164(demo),
                     "persistence=NOT_DONE") &&
            contains(bd::describe164(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing.
  bd::State164 healed = demo;
  for (std::size_t expected = 5; expected > 0; --expected) {
    std::string line;
    check(bd::heal_first164(&healed, &line).empty() &&
              contains(line, "disclosed"),
          "heal step disclosed");
    check(bd::diagnostic_count164(healed) == expected,
          "heal strictly reduces");
  }
  std::string line;
  check(bd::heal_first164(&healed, &line).empty(),
        "final heal");
  const bd::Summary164 healed_summary =
      bd::summary164(healed);
  check(healed_summary.diagnostic_count == 0 &&
            healed_summary.status == "ok" &&
            healed_summary.building_count == 10 &&
            healed_summary.part_count == 69 &&
            healed_summary.total_footprint_milli_m2 ==
                4680000 &&
            healed_summary.mean_height_milli_m == 10550 &&
            healed_summary.total_dead_load_milli_kn == 175000 &&
            healed_summary.withheld_building_count == 0,
        "healed summary ok");
  check(healed.find_building("broken_hut") != nullptr &&
            healed.find_building("broken_hut")
                    ->height_milli_m == 1000 &&
            healed.find_building("roofless_house") != nullptr &&
            bd::part_kind_count164(
                *healed.find_building("roofless_house"),
                bd::PartKind164::Roof) == 1 &&
            healed.find_building("floating_annex") != nullptr &&
            healed.find_building("floating_annex")
                    ->find_part("wall_a")
                    ->support_id == "foundation" &&
            healed.find_building("overloaded_shed") !=
                nullptr &&
            healed.find_building("overloaded_shed")
                    ->find_part("foundation")
                    ->load_capacity_milli_kn == 17600 &&
            healed.max_parts_per_building == 9,
        "healed placeholder values");
  check(contains(bd::heal_first164(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_pure_functions() {
  const bd::State164 demo = bd::make_demo_state164();
  const bd::BuildingEvaluation164 office =
      bd::evaluate_building164(demo, "office");
  check(office.known && !office.withheld &&
            office.category == bd::Category164::Commercial &&
            office.part_count == 7 &&
            office.foundation_count == 1 &&
            office.roof_count == 1 &&
            office.supported_part_count == 7 &&
            office.max_support_depth == 3 &&
            office.total_dead_load_milli_kn == 17600 &&
            office.foundation_capacity_milli_kn == 100000 &&
            office.load_ratio_permille == 176 &&
            office.integrity_permille == 912,
        "clean office integrity evaluation");
  const bd::BuildingEvaluation164 pier =
      bd::evaluate_building164(demo, "bridge_pier");
  check(!pier.withheld && pier.part_count == 4 &&
            pier.roof_count == 0 &&
            pier.supported_part_count == 4 &&
            pier.max_support_depth == 4 &&
            pier.total_dead_load_milli_kn == 12800 &&
            pier.load_ratio_permille == 128 &&
            pier.integrity_permille == 936,
        "infrastructure pier evaluation, no roof needed");
  const bd::Building164* warehouse =
      demo.find_building("warehouse");
  check(warehouse != nullptr &&
            bd::subtree_dead_load_milli_kn164(*warehouse,
                                              "foundation") ==
                17600 &&
            bd::subtree_dead_load_milli_kn164(*warehouse,
                                              "wall_a") ==
                7200 &&
            bd::subtree_dead_load_milli_kn164(*warehouse,
                                              "wall_b") ==
                5400 &&
            bd::support_depth164(*warehouse, "roof") == 3 &&
            bd::support_depth164(*warehouse, "foundation") ==
                1,
        "support chain and subtree load arithmetic");
  check(contains(bd::evaluate_building164(demo, "broken_hut")
                     .status,
                 "ParameterOutOfRange") &&
            contains(bd::evaluate_building164(
                         demo, "roofless_house")
                         .status,
                     "NoRoof") &&
            contains(
                bd::evaluate_building164(demo, "floating_annex")
                    .status,
                "SupportBroken") &&
            contains(
                bd::evaluate_building164(demo, "overloaded_shed")
                    .status,
                "LoadOverLimit") &&
            contains(
                bd::evaluate_building164(demo, "crowded_hall")
                    .status,
                "CapacityExceeded") &&
            contains(bd::evaluate_building164(demo, "cottage")
                         .status,
                     "DuplicateBuildingId") &&
            contains(bd::evaluate_building164(demo, "missing")
                         .status,
                     "UnknownBuilding"),
        "evaluation withheld by name");
  check(bd::height_cap_milli_m164(bd::Category164::Defense) ==
                60000 &&
            bd::floors_cap164(
                bd::Category164::Infrastructure) == 10 &&
            bd::part_can_support164(bd::PartKind164::Wall) &&
            !bd::part_can_support164(bd::PartKind164::Door) &&
            !bd::part_can_support164(bd::PartKind164::Roof),
        "category caps and structural kinds");
}

void test_diagnostic_kinds() {
  const auto expect_heal = [](bd::State164 state,
                              bd::DiagnosticKind164 kind,
                              const char* subject,
                              const char* what) {
    const std::vector<bd::Diagnostic164> diagnostics =
        bd::diagnostics164(state);
    check(diag_of(diagnostics, kind, subject) != nullptr,
          what);
    const std::size_t before = diagnostics.size();
    std::string line;
    check(bd::heal_first164(&state, &line).empty() &&
              bd::diagnostic_count164(state) < before,
          what);
    return state;
  };

  {
    bd::State164 state = clean_state();
    check(bd::diagnostic_count164(state) == 0,
          "clean state no diagnostics");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].name = "  ";
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::EmptyBuildingName,
        "cottage", "empty building name");
    check(healed.buildings[0].name == "cottage",
          "empty name placeholder is id");
    check(!bd::evaluate_building164(state, "cottage")
               .withheld,
          "empty name does not withhold");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[1].durability_permille = 1500;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::ParameterOutOfRange,
        "cottage", "part durability out of range");
    check(healed.buildings[0].parts[1].durability_permille ==
              1000,
          "durability clamped to legal bound");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[6].level = -2;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::ParameterOutOfRange,
        "cottage", "roof level below range");
    check(healed.buildings[0].parts[6].level == 1 &&
              bd::diagnostic_count164(healed) == 0,
          "roof level clamp authors level one");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].category = bd::Category164::Defense;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::CategoryConflict,
        "cottage", "defense glass window conflict");
    check(healed.buildings[0].find_part("window")->material ==
                  bd::Material164::Steel &&
              bd::diagnostic_count164(healed) == 0,
          "defense heal re-materials glass part");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].category = bd::Category164::Industrial;
    state.buildings[0].floors = 30;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::CategoryConflict,
        "cottage", "industrial floors and footprint conflict");
    check(healed.buildings[0].floors == 20 &&
              healed.buildings[0].footprint_milli_m2 ==
                  100000 &&
              bd::diagnostic_count164(healed) == 0,
          "category heal fixes every broken rule");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts.push_back(
        state.buildings[0].parts[1]);
    expect_heal(state, bd::DiagnosticKind164::DuplicatePartId,
                "cottage", "duplicate part id");
  }
  {
    bd::State164 state = clean_state();
    bd::Part164 twin = state.buildings[0].parts[1];
    twin.id = "wall_a_twin";
    state.buildings[0].parts.push_back(twin);
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::DuplicatePart, "cottage",
        "duplicate part signature");
    check(healed.buildings[0].find_part("wall_a_twin")
                  ->width_milli_m == 10100 &&
              bd::diagnostic_count164(healed) == 0,
          "duplicate part widened to own signature");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[0].material =
        bd::Material164::Glass;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::PartConflict, "cottage",
        "glass foundation conflict");
    check(healed.buildings[0].parts[0].material ==
                  bd::Material164::Concrete &&
              bd::diagnostic_count164(healed) == 0,
          "glass foundation re-materialed concrete");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[4].load_capacity_milli_kn = 5000;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::PartConflict, "cottage",
        "load-bearing door conflict");
    check(healed.buildings[0].parts[4]
                  .load_capacity_milli_kn == 0,
          "door load capacity zeroed");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[6].support_id = "door";
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::SupportBroken, "cottage",
        "roof resting on door");
    check(healed.buildings[0].parts[6].support_id ==
                  "foundation" &&
              bd::diagnostic_count164(healed) == 0,
          "roof re-supported on foundation");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[1].support_id = "wall_b";
    state.buildings[0].parts[2].support_id = "wall_a";
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::SupportBroken, "cottage",
        "support cycle");
    check(bd::diagnostic_count164(healed) == 0,
          "cycle heal re-supports first member");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts[1].load_capacity_milli_kn = 1000;
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::LoadOverLimit, "cottage",
        "wall subtree load over limit");
    check(healed.buildings[0].parts[1]
                  .load_capacity_milli_kn == 7200 &&
              bd::diagnostic_count164(healed) == 0,
          "wall capacity raised to subtree load");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts.erase(
        state.buildings[0].parts.begin());
    // Walls now hang on an unknown foundation and
    // the building has none: heal the first named
    // diagnostic (support) and keep reducing.
    const std::vector<bd::Diagnostic164> diagnostics =
        bd::diagnostics164(state);
    check(diag_of(diagnostics,
                  bd::DiagnosticKind164::NoFoundation,
                  "cottage") != nullptr,
          "no foundation named");
    std::size_t before = diagnostics.size();
    while (bd::diagnostic_count164(state) > 0) {
      std::string line;
      check(bd::heal_first164(&state, &line).empty() &&
                bd::diagnostic_count164(state) < before,
            "no-foundation state heals strictly");
      before = bd::diagnostic_count164(state);
    }
    check(bd::part_kind_count164(
              state.buildings[0],
              bd::PartKind164::Foundation) >= 1,
          "placeholder foundation authored");
  }
  {
    bd::State164 state = clean_state();
    state.buildings[0].parts.erase(
        state.buildings[0].parts.begin() + 4);
    const bd::State164 healed = expect_heal(
        state, bd::DiagnosticKind164::NoDoor, "cottage",
        "residential building without door");
    check(bd::part_kind_count164(healed.buildings[0],
                                 bd::PartKind164::Door) == 1 &&
              bd::diagnostic_count164(healed) == 0,
          "placeholder door authored");
  }
  {
    bd::State164 state = clean_state();
    state.capacity = 1;
    expect_heal(state, bd::DiagnosticKind164::CapacityExceeded,
                "buildings", "building capacity exceeded");
  }
  {
    bd::State164 state = clean_state();
    state.max_parts_per_building = 4;
    expect_heal(state, bd::DiagnosticKind164::CapacityExceeded,
                "cottage", "part capacity exceeded");
  }
  {
    bd::State164 state = clean_state();
    state.max_dead_load_per_building_milli_kn = 10000;
    expect_heal(state, bd::DiagnosticKind164::CapacityExceeded,
                "cottage", "dead load capacity exceeded");
  }
}

void test_edits_and_refusals() {
  bd::State164 state = clean_state();
  const std::string before = bd::serialize164(state);

  check(contains(bd::add_building164(&state,
                                     state.buildings[0]),
                 "EditCreatesDiagnostic") &&
            bd::serialize164(state) == before,
        "add duplicate building refused byte-identical");
  bd::Building164 bad = bd::make_building164(
      "bad_height", "Bad height",
      bd::Category164::Residential, 1, 60000, 0);
  add_shell(&bad);
  check(contains(bd::add_building164(&state, bad),
                 "ParameterOutOfRange") &&
            bd::serialize164(state) == before,
        "add out-of-range building refused by name");
  bad.height_milli_m = 7000;
  bad.category = bd::Category164::Defense;
  check(contains(bd::add_building164(&state, bad),
                 "CategoryConflict") &&
            bd::serialize164(state) == before,
        "add category-conflict building refused by name");
  bad.category = bd::Category164::Residential;
  bad.parts.pop_back();
  check(contains(bd::add_building164(&state, bad), "NoRoof") &&
            bd::serialize164(state) == before,
        "add roofless building refused by name");
  bad.parts.push_back(bd::make_part164(
      "roof", bd::PartKind164::Roof, bd::Material164::Brick,
      "wall_b", 1, 10400, 8400, 1500, 20000, 2500, 820));
  check(bd::add_building164(&state, bad).empty() &&
            state.buildings.size() == 3,
        "add clean building");
  check(bd::remove_building164(&state, "bad_height").empty(),
        "remove building");
  check(contains(bd::remove_building164(&state, "missing"),
                 "BuildingUnknown"),
        "remove unknown building refused by name");

  // Atomic parameter authoring residential ->
  // industrial (footprint floor moves with it).
  check(bd::set_building_params164(
            &state, "cottage", bd::Category164::Industrial, 2,
            200000, 9000)
            .empty() &&
            state.find_building("cottage")->category ==
                bd::Category164::Industrial,
        "set params atomic category change");
  const std::string industrial_before =
      bd::serialize164(state);
  check(contains(bd::set_building_params164(
                     &state, "cottage",
                     bd::Category164::Industrial, 2, 50000,
                     9000),
                 "CategoryConflict") &&
            bd::serialize164(state) == industrial_before,
        "set params conflict refused identical");
  check(bd::set_building_params164(
            &state, "cottage", bd::Category164::Residential,
            2, 80000, 7000)
            .empty(),
        "set params back to residential");

  check(bd::rename_building_id164(&state, "cottage",
                                  "cottage_a")
            .empty() &&
            state.find_building("cottage_a") != nullptr,
        "rename building");
  const std::string renamed_before = bd::serialize164(state);
  check(contains(bd::rename_building_id164(&state, "office",
                                           "cottage_a"),
                 "EditCreatesDiagnostic") &&
            bd::serialize164(state) == renamed_before,
        "rename to existing id refused identical");
  check(contains(bd::set_building_name164(&state, "missing",
                                          "Name"),
                 "BuildingUnknown"),
        "set unknown building name refused");

  // Part edits.
  check(bd::add_part164(
            &state, "cottage_a",
            bd::make_part164("stair", bd::PartKind164::Stair,
                             bd::Material164::Wood, "floor",
                             1, 900, 3000, 2800, 10000, 600,
                             750))
            .empty() &&
            state.find_building("cottage_a")->parts.size() ==
                8,
        "add stair part");
  const std::string part_before = bd::serialize164(state);
  check(contains(bd::add_part164(
                     &state, "cottage_a",
                     bd::make_part164(
                         "stair", bd::PartKind164::Stair,
                         bd::Material164::Wood, "floor", 1,
                         900, 3000, 2800, 10000, 600, 750)),
                 "DuplicatePartId") &&
            bd::serialize164(state) == part_before,
        "add duplicate part refused identical");
  check(contains(bd::add_part164(
                     &state, "cottage_a",
                     bd::make_part164(
                         "beam", bd::PartKind164::Beam,
                         bd::Material164::Thatch, "wall_a", 1,
                         9000, 400, 600, 50000, 1800, 500)),
                 "PartConflict"),
        "add thatch beam refused");
  check(contains(bd::add_part164(
                     &state, "cottage_a",
                     bd::make_part164(
                         "column", bd::PartKind164::Column,
                         bd::Material164::Concrete,
                         "missing_pier", 0, 600, 600, 6000,
                         60000, 2000, 900)),
                 "SupportBroken"),
        "add floating column refused");
  check(contains(bd::remove_part164(&state, "cottage_a",
                                    "foundation"),
                 "SupportBroken") &&
            bd::serialize164(state) == part_before,
        "remove foundation refused identical");
  check(contains(bd::remove_part164(&state, "cottage_a",
                                    "missing"),
                 "PartUnknown"),
        "remove unknown part refused by name");
  bd::Part164 glass_foundation =
      *state.find_building("cottage_a")->find_part(
          "foundation");
  glass_foundation.material = bd::Material164::Glass;
  check(contains(bd::set_part164(&state, "cottage_a",
                                 glass_foundation),
                 "PartConflict"),
        "set glass foundation refused");
  bd::Part164 stronger_wall =
      *state.find_building("cottage_a")->find_part("wall_a");
  stronger_wall.load_capacity_milli_kn = 90000;
  stronger_wall.durability_permille = 950;
  check(bd::set_part164(&state, "cottage_a", stronger_wall)
            .empty(),
        "set part atomic");
  check(contains(bd::rename_part_id164(&state, "cottage_a",
                                       "stair", "wall_a"),
                 "DuplicatePartId"),
        "rename part to existing refused");
  check(bd::rename_part_id164(&state, "cottage_a", "wall_a",
                              "wall_main")
            .empty() &&
            state.find_building("cottage_a")
                    ->find_part("floor")
                    ->support_id == "wall_main" &&
            state.find_building("cottage_a")
                    ->find_part("door")
                    ->support_id == "wall_main",
        "rename part rewrites support references");
  check(bd::swap_parts164(&state, "cottage_a", 0, 7).empty() &&
            state.find_building("cottage_a")->parts[0].id ==
                "stair",
        "swap parts");
  check(contains(bd::swap_parts164(&state, "cottage_a", 0, 9),
                 "PartUnknown"),
        "swap unknown part refused by name");

  // Limits that would create diagnostics refuse.
  const std::string limits_before = bd::serialize164(state);
  check(contains(bd::set_limits164(&state, 64, 4, 100000000),
                 "CapacityExceeded") &&
            bd::serialize164(state) == limits_before,
        "tighten part bound refused identical");
  check(contains(bd::set_capacity164(&state, 1),
                 "CapacityExceeded"),
        "shrink capacity refused");
  check(bd::set_limits164(&state, 32, 16, 1000000).empty(),
        "set limits clean");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  bd::State164 demo = bd::make_demo_state164();
  bd::Building164 extra = bd::make_building164(
      "extra_house", "Extra house",
      bd::Category164::Residential, 2, 70000, 6500);
  add_shell(&extra);
  check(bd::add_building164(&demo, extra).empty() &&
            bd::diagnostic_count164(demo) == 6,
        "unrelated edit beside diagnostics");
  check(bd::heal_first164(&demo, nullptr).empty() &&
            bd::diagnostic_count164(demo) == 5,
        "heal beside unrelated edit");

  check(bd::load_demo164(&state).empty() &&
            bd::diagnostic_count164(state) == 6,
        "load demo");
  check(bd::clear164(&state).empty() &&
            state.buildings.empty(),
        "clear definitions");

  check(contains(bd::add_building164(nullptr, extra),
                 "NullTarget") &&
            contains(bd::heal_first164(nullptr, nullptr),
                     "NullTarget") &&
            contains(bd::load_demo164(nullptr), "NullTarget") &&
            contains(bd::deserialize164("", nullptr),
                     "NullTarget"),
        "null targets refused by name");
}

std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}

void test_serialization() {
  const bd::State164 demo = bd::make_demo_state164();
  const std::string text = bd::serialize164(demo);
  bd::State164 round;
  check(bd::deserialize164(text, &round).empty() &&
            bd::serialize164(round) == text &&
            bd::diagnostic_count164(round) == 6,
        "demo round-trip exact with diagnostics");
  bd::State164 healed = demo;
  for (int step = 0; step < 6; ++step)
    (void)bd::heal_first164(&healed, nullptr);
  const std::string healed_text = bd::serialize164(healed);
  bd::State164 healed_round;
  check(bd::deserialize164(healed_text, &healed_round)
                .empty() &&
            bd::serialize164(healed_round) == healed_text &&
            bd::diagnostic_count164(healed_round) == 0,
        "healed round-trip exact");
  const bd::State164 clean = clean_state();
  bd::State164 clean_round;
  check(bd::deserialize164(bd::serialize164(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip equal");

  const auto malformed = [](const std::string& bad,
                            const char* needle,
                            const char* what) {
    bd::State164 target = clean_state();
    const std::string before = bd::serialize164(target);
    check(contains(bd::deserialize164(bad, &target), needle) &&
              bd::serialize164(target) == before,
          what);
  };
  malformed(replaced(text, "weftforge-building164 1",
                     "weftforge-building164 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "buildings count=11",
                     "buildings count=999"),
            "Malformed:buildings_count_range",
            "building count range refused");
  malformed(replaced(text, "category=residential",
                     "category=castle"),
            "Malformed:building_category",
            "bad category refused");
  malformed(replaced(text, "kind=foundation", "kind=arch"),
            "Malformed:part_kind", "bad part kind refused");
  malformed(replaced(text, "material=concrete",
                     "material=paper"),
            "Malformed:part_material", "bad material refused");
  malformed(replaced(text, "height_milli_m=7000",
                     "height_milli_m=+7000"),
            "Malformed:building_height",
            "signed number refused");
  malformed(replaced(text, "height_milli_m=7000",
                     "height_milli_m=07000"),
            "Malformed:building_height",
            "leading-zero number refused");
  malformed(replaced(text, "name=Roofless%20house",
                     "name=Roofless%2fhouse"),
            "Malformed:building_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Roofless%20house",
                     "name=Roofless house"),
            "Malformed:building_shape",
            "unescaped space refused");
  malformed(replaced(text, "building id=cottage",
                     "building id=cottage/house"),
            "BuildingIdInvalid", "invalid building id refused");
  malformed(replaced(text, "part id=foundation",
                     "part id=foundation/base"),
            "PartIdInvalid", "invalid part id refused");
  malformed(replaced(text, "support_id=missing_pier",
                     "support_id=missing%2Fpier"),
            "PartSupportInvalid",
            "invalid support id refused");
  malformed(replaced(text, "parts=7", "parts=999"),
            "Malformed:building_parts_count",
            "part count range refused");
  malformed(replaced(text, "end\n", ""),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}
// Headless frame evidence: the real draw_building
// with the building164 section inside,
// CPU-rasterized. EditorApp::frame needs an RHI
// device, so this is the real panel window, not a
// captured whole EditorApp frame.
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

struct Frame164 {
  p79::BuildingState state;
  b65::BuildingPanel panel;
  p79::BuildingResult result;
};

void render_frame164(Frame164& frame, UiContext& ui,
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
  const int height = 4400;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
    check(font != nullptr && font_w > 0,
          "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  Frame164 frame;
  frame.panel = sample_panel();
  frame.state.selected_id = "wall_north";
  bd::State164& building = frame.state.building164;
  check(bd::load_demo164(&building).empty(),
        "frame load authored demo");
  building.last_status =
      "loaded authored demo (11 building rows, 10 "
      "distinct, 68 parts, 6 named diagnostics; "
      "authored data only, nothing is built)";
  building.last_error =
      "Building164ParameterOutOfRange:entity=building:"
      "subject=broken_hut:field=height_milli_m:"
      "height_milli_m=0:range=1000..1000000";
  render_frame164(frame, ui, width, height);
  const bd::Probe164& probe = frame.result.building164_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.draw.rows_shown == 3 &&
            frame.result.components_shown == 3 &&
            frame.result.foundations_shown == 1 &&
            !frame.result.built &&
            frame.result.validation_error.empty() &&
            probe.building_count == 11 &&
            probe.part_count == 68 &&
            probe.total_footprint_milli_m2 == 4680000 &&
            probe.mean_height_milli_m == 10450 &&
            probe.total_dead_load_milli_kn == 172500 &&
            probe.diagnostic_count == 6 &&
            probe.building_rows.size() == 11 &&
            probe.part_rows.size() == 75 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "building164 section inside building panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_construction=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("building164_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en building panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(bd::heal_first164(&building, nullptr).empty(),
          "frame heal step");
  building.last_error.clear();
  building.last_status =
      "all diagnostics healed (height clamped to legal "
      "bound, placeholder roof added, floating wall "
      "re-supported on foundation, foundation capacity "
      "raised to subtree load, authored part bound "
      "raised, duplicate building dropped; runtime "
      "construction NOT_DONE)";
  render_frame164(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.building_count == 10 &&
            probe.part_count == 69 &&
            probe.total_footprint_milli_m2 == 4680000 &&
            probe.mean_height_milli_m == 10550 &&
            probe.total_dead_load_milli_kn == 175000 &&
            probe.summary.status == "ok" &&
            probe.building_rows[1].building_id == "office" &&
            probe.building_rows[1].category == "commercial" &&
            probe.building_rows[1].status == "ok" &&
            probe.part_rows[0].building_id == "cottage" &&
            probe.part_rows[0].part_id == "foundation" &&
            probe.part_rows[0].kind == "foundation",
        "healed building164 stands in frame, rows read");
  (void)capture("building164_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::BuildingResult null_result = p79::draw_building(
      "Building###building", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "building panel null state refused by name");
  bd::SectionResult164 null_section =
      bd::render_section164(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "building164 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance164-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor164 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
