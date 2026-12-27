// One-hundred-sixty-fifth cut B group: editor
// ecology / biome definition upgrade data layer
// (editor_ecology165.h), mounted as a section of
// the existing Ecology / Foliage panel (panels79
// draw_ecology over ecology65, below the ecology65
// species rows / selected species editor /
// distribution zones / zone map and the
// encounter157 section; no new panel exists in the
// registry and the upgraded definitions sit beside
// the ecology65 species they extend).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - biome definitions (id, name, category
//     rainforest/temperate_forest/grassland/desert/
//     tundra/wetland/alpine/coastal, temperature /
//     humidity / elevation / precipitation /
//     vegetation / carrying-density parameters with
//     stated legal domains, category agreement) and
//     species tables (producer/herbivore/carnivore/
//     omnivore/detritivore diets, diurnal/nocturnal/
//     crepuscular/cathemeral/sessile activity,
//     density / tolerance / body mass / group size)
//     as species-total / mean-density / diversity
//     pure functions withheld by name;
//   - named diagnostics (duplicate biome id, empty
//     name, parameter out of range, category
//     conflict, duplicate species id, duplicate
//     species, species conflict, tolerance conflict,
//     density over limit, no producer, no consumer,
//     apex without prey, authored capacity) healed
//     one at a time, strictly reducing, until
//     summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology panel frames (the real
//     draw_ecology with the ecology165 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime ecology simulation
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
//   tests/test_editor165.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance165-20261227).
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
#include "weftforge/editor/editor_ecology165.h"
#include "weftforge/editor/editor_ecology65.h"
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

namespace ec = wf::editor::ecology165;
namespace e65 = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const ec::Diagnostic165* diag_of(
    const std::vector<ec::Diagnostic165>& diagnostics,
    ec::DiagnosticKind165 kind, const char* subject) {
  for (const ec::Diagnostic165& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean seven-species community (total density
// 5220000 milli per km^2, diversity 860 permille).
void add_community(ec::Biome165* biome) {
  biome->species.push_back(ec::make_species165(
      "canopy_producer", "Canopy producer",
      ec::Diet165::Producer, ec::Activity165::Sessile, 2000000,
      -50000, 50000, 0, 100000, 150000000, 1));
  biome->species.push_back(ec::make_species165(
      "understory_producer", "Understory producer",
      ec::Diet165::Producer, ec::Activity165::Sessile, 1500000,
      -50000, 50000, 0, 100000, 20000000, 40));
  biome->species.push_back(ec::make_species165(
      "grazer", "Grazer", ec::Diet165::Herbivore,
      ec::Activity165::Diurnal, 500000, -50000, 50000, 0,
      100000, 80000, 12));
  biome->species.push_back(ec::make_species165(
      "night_browser", "Night browser",
      ec::Diet165::Herbivore, ec::Activity165::Nocturnal,
      300000, -50000, 50000, 0, 100000, 25000, 3));
  biome->species.push_back(ec::make_species165(
      "apex_hunter", "Apex hunter", ec::Diet165::Carnivore,
      ec::Activity165::Nocturnal, 20000, -50000, 50000, 0,
      100000, 60000, 1));
  biome->species.push_back(ec::make_species165(
      "opportunist", "Opportunist", ec::Diet165::Omnivore,
      ec::Activity165::Cathemeral, 100000, -50000, 50000, 0,
      100000, 15000, 6));
  biome->species.push_back(ec::make_species165(
      "litter_recycler", "Litter recycler",
      ec::Diet165::Detritivore, ec::Activity165::Nocturnal,
      800000, -50000, 50000, 0, 100000, 500, 200));
}

// A clean two-biome state: grassland and wetland.
ec::State165 clean_state() {
  ec::State165 state;
  ec::Biome165 grassland = ec::make_biome165(
      "open_grassland", "Open grassland",
      ec::Category165::Grassland, 20000, 45000, 500000, 600000,
      500, 10000000);
  add_community(&grassland);
  state.biomes.push_back(grassland);
  ec::Biome165 wetland = ec::make_biome165(
      "reed_wetland", "Reed wetland", ec::Category165::Wetland,
      18000, 80000, 100000, 1200000, 700, 10000000);
  add_community(&wetland);
  state.biomes.push_back(wetland);
  return state;
}

void test_verdict_and_demo() {
  check(!ec::kRealWindowVerified && !ec::kRealClickVerified &&
            !ec::kGpuVerified && !ec::kRegisteredAsPanel &&
            ec::kEmbeddedInEcologyPanel &&
            ec::kEditorAppMounted &&
            !ec::kRuntimeEcologySimulationDone &&
            !ec::kPersistenceDone && ec::kAuthoredBiomeOnly &&
            ec::kAppPanelCount165 == 68 &&
            ec::kI18nEntryCount165 == 114 &&
            ec::kCjkMergeCount165 == 359 &&
            !ec::kA3Authorized && !ec::kBeyondUeClaimed,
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
  check(contains(ec::claim_runtime_ecology_simulation165(),
                 "RuntimeEcologySimulationRefused") &&
            contains(ec::claim_runtime_ecology_simulation165(),
                     "NOT_DONE") &&
            contains(ec::claim_persistence165(),
                     "PersistenceRefused") &&
            contains(ec::claim_real_window165(),
                     "RealWindowRefused") &&
            contains(ec::claim_real_window165(),
                     "NOT_VERIFIED"),
        "honest-gap claims named");

  const ec::State165 demo = ec::make_demo_state165();
  check(ec::validate_state165(demo).empty(),
        "demo structurally valid");
  const ec::Summary165 summary = ec::summary165(demo);
  check(summary.biome_count == 11 &&
            summary.distinct_biome_count == 10 &&
            summary.species_count == 67,
        "demo counts");
  check(summary.total_density_milli_per_km2 == 48400000 &&
            summary.mean_density_milli_per_km2 == 722388 &&
            summary.mean_temperature_milli_c == 16400 &&
            summary.mean_precipitation_milli_mm == 755000 &&
            summary.mean_diversity_permille == 837 &&
            summary.withheld_biome_count == 6,
        "demo known totals");
  check(summary.diagnostic_count == 6 &&
            summary.biome_diag_count == 4 &&
            summary.species_diag_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo diagnostic breakdown");
  const std::vector<ec::Diagnostic165> diagnostics =
      ec::diagnostics165(demo);
  check(diag_of(diagnostics,
                ec::DiagnosticKind165::ParameterOutOfRange,
                "cracked_badlands") != nullptr &&
            diag_of(diagnostics,
                    ec::DiagnosticKind165::CategoryConflict,
                    "dry_rainforest") != nullptr &&
            diag_of(diagnostics,
                    ec::DiagnosticKind165::ToleranceConflict,
                    "cold_snap") != nullptr &&
            diag_of(diagnostics,
                    ec::DiagnosticKind165::DensityOverLimit,
                    "crowded_savanna") != nullptr &&
            diag_of(diagnostics,
                    ec::DiagnosticKind165::NoProducer,
                    "barren_rookery") != nullptr &&
            diag_of(diagnostics,
                    ec::DiagnosticKind165::DuplicateBiomeId,
                    "temperate_forest") != nullptr,
        "demo six named diagnostics");
  check(contains(ec::describe165(demo), "registry=68") &&
            contains(ec::describe165(demo),
                     "runtime_ecology_simulation=NOT_DONE") &&
            contains(ec::describe165(demo),
                     "persistence=NOT_DONE") &&
            contains(ec::describe165(demo),
                     "authored_only=true"),
        "describe caliber");

  // Heal one at a time, strictly reducing.
  ec::State165 healed = demo;
  for (std::size_t expected = 5; expected > 0; --expected) {
    std::string line;
    check(ec::heal_first165(&healed, &line).empty() &&
              contains(line, "disclosed"),
          "heal step disclosed");
    check(ec::diagnostic_count165(healed) == expected,
          "heal strictly reduces");
  }
  std::string line;
  check(ec::heal_first165(&healed, &line).empty(), "final heal");
  const ec::Summary165 healed_summary = ec::summary165(healed);
  check(healed_summary.diagnostic_count == 0 &&
            healed_summary.status == "ok" &&
            healed_summary.biome_count == 10 &&
            healed_summary.species_count == 68 &&
            healed_summary.total_density_milli_per_km2 ==
                49400000 &&
            healed_summary.mean_density_milli_per_km2 == 726470 &&
            healed_summary.mean_temperature_milli_c == 16400 &&
            healed_summary.mean_diversity_permille == 854 &&
            healed_summary.withheld_biome_count == 0,
        "healed summary ok");
  check(healed.find_biome("cracked_badlands") != nullptr &&
            healed.find_biome("cracked_badlands")
                    ->find_species("grazer")
                    ->group_size == 1 &&
            healed.find_biome("dry_rainforest") != nullptr &&
            healed.find_biome("dry_rainforest")
                    ->humidity_milli_percent == 70000 &&
            healed.find_biome("dry_rainforest")
                    ->precipitation_milli_mm == 1500000 &&
            healed.find_biome("cold_snap") != nullptr &&
            healed.find_biome("cold_snap")
                    ->find_species("grazer")
                    ->temp_min_milli_c == -15000 &&
            healed.find_biome("crowded_savanna") != nullptr &&
            healed.find_biome("crowded_savanna")
                    ->carrying_density_milli_per_km2 == 5220000 &&
            healed.find_biome("barren_rookery") != nullptr &&
            ec::diet_count165(
                *healed.find_biome("barren_rookery"),
                ec::Diet165::Producer) == 1,
        "healed placeholder values");
  check(contains(ec::heal_first165(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_pure_functions() {
  const ec::State165 demo = ec::make_demo_state165();
  const ec::BiomeEvaluation165 rainforest =
      ec::evaluate_biome165(demo, "rainforest_canopy");
  check(rainforest.known && !rainforest.withheld &&
            rainforest.category ==
                ec::Category165::Rainforest &&
            rainforest.species_count == 7 &&
            rainforest.producer_count == 2 &&
            rainforest.distinct_diet_count == 5 &&
            rainforest.distinct_activity_count == 4 &&
            rainforest.total_density_milli_per_km2 == 5220000 &&
            rainforest.mean_density_milli_per_km2 == 745714 &&
            rainforest.producer_density_milli_per_km2 ==
                3500000 &&
            rainforest.consumer_density_milli_per_km2 ==
                1720000 &&
            rainforest.density_ratio_permille == 522 &&
            rainforest.diversity_permille == 860 &&
            rainforest.health_permille == 599,
        "clean rainforest diversity evaluation");
  const ec::BiomeEvaluation165 desert =
      ec::evaluate_biome165(demo, "sand_sea");
  check(!desert.withheld && desert.species_count == 7 &&
            desert.diversity_permille == 860 &&
            desert.density_ratio_permille == 522,
        "desert evaluation inside category window");
  const ec::Biome165* grassland =
      demo.find_biome("open_grassland");
  check(grassland != nullptr &&
            ec::diet_count165(*grassland,
                              ec::Diet165::Herbivore) == 2 &&
            ec::diet_count165(*grassland,
                              ec::Diet165::Carnivore) == 1 &&
            ec::total_density165(*grassland) == 5220000 &&
            ec::mean_density165(*grassland) == 745714 &&
            ec::diversity_permille165(*grassland) == 860 &&
            ec::health_permille165(*grassland) == 599,
        "density and diversity arithmetic");
  check(contains(ec::evaluate_biome165(demo, "cracked_badlands")
                     .status,
                 "ParameterOutOfRange") &&
            contains(ec::evaluate_biome165(demo, "dry_rainforest")
                         .status,
                     "CategoryConflict") &&
            contains(ec::evaluate_biome165(demo, "cold_snap")
                         .status,
                     "ToleranceConflict") &&
            contains(
                ec::evaluate_biome165(demo, "crowded_savanna")
                    .status,
                "DensityOverLimit") &&
            contains(ec::evaluate_biome165(demo, "barren_rookery")
                         .status,
                     "NoProducer") &&
            contains(
                ec::evaluate_biome165(demo, "temperate_forest")
                    .status,
                "DuplicateBiomeId") &&
            contains(ec::evaluate_biome165(demo, "missing")
                         .status,
                     "UnknownBiome"),
        "evaluation withheld by name");
  check(ec::category_range165(ec::Category165::Desert)
                    .humidity_hi == 35000 &&
            ec::category_range165(ec::Category165::Alpine)
                    .elevation_lo == 1500000 &&
            ec::density_cap165(ec::Diet165::Carnivore) == 500000 &&
            ec::density_cap165(ec::Diet165::Producer) ==
                80000000,
        "category windows and diet caps");
  // Empty biome: no species, no diagnostic, zero
  // figures are authored arithmetic, not withheld.
  ec::State165 empty;
  empty.biomes.push_back(ec::make_biome165(
      "empty_steppe", "Empty steppe", ec::Category165::Grassland,
      20000, 45000, 500000, 600000, 500, 10000000));
  check(ec::diagnostic_count165(empty) == 0 &&
            !ec::evaluate_biome165(empty, "empty_steppe")
                 .withheld &&
            ec::evaluate_biome165(empty, "empty_steppe")
                    .diversity_permille == 0 &&
            ec::summary165(empty).mean_density_milli_per_km2 ==
                0,
        "empty biome zero figures not withheld");
}

void test_diagnostic_kinds() {
  const auto expect_heal = [](ec::State165 state,
                              ec::DiagnosticKind165 kind,
                              const char* subject,
                              const char* what) {
    const std::vector<ec::Diagnostic165> diagnostics =
        ec::diagnostics165(state);
    check(diag_of(diagnostics, kind, subject) != nullptr, what);
    const std::size_t before = diagnostics.size();
    std::string line;
    check(ec::heal_first165(&state, &line).empty() &&
              ec::diagnostic_count165(state) < before,
          what);
    return state;
  };

  {
    ec::State165 state = clean_state();
    check(ec::diagnostic_count165(state) == 0,
          "clean state no diagnostics");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].name = "  ";
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::EmptyBiomeName,
        "open_grassland", "empty biome name");
    check(healed.biomes[0].name == "Unnamed biome",
          "empty name placeholder authored");
    check(!ec::evaluate_biome165(state, "open_grassland")
               .withheld,
          "empty name does not withhold");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[2].density_milli_per_km2 = -5;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::ParameterOutOfRange,
        "open_grassland", "species density below range");
    check(healed.biomes[0].species[2].density_milli_per_km2 ==
                  0 &&
              ec::diagnostic_count165(healed) == 0,
          "density clamped to legal bound");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].humidity_milli_percent = 150000;
    // Out of legal domain and outside the grassland
    // window: heal the first named diagnostic and
    // keep reducing to zero.
    check(diag_of(ec::diagnostics165(state),
                  ec::DiagnosticKind165::ParameterOutOfRange,
                  "open_grassland") != nullptr &&
              diag_of(ec::diagnostics165(state),
                      ec::DiagnosticKind165::CategoryConflict,
                      "open_grassland") != nullptr,
          "humidity out of range and category conflict");
    std::size_t before = ec::diagnostic_count165(state);
    while (ec::diagnostic_count165(state) > 0) {
      std::string line;
      check(ec::heal_first165(&state, &line).empty() &&
                ec::diagnostic_count165(state) < before,
            "humidity state heals strictly");
      before = ec::diagnostic_count165(state);
    }
    check(state.biomes[0].humidity_milli_percent == 70000,
          "humidity clamped into category window");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].category = ec::Category165::Desert;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::CategoryConflict,
        "open_grassland", "desert climate conflict");
    check(healed.biomes[0].humidity_milli_percent == 35000 &&
              healed.biomes[0].precipitation_milli_mm == 300000 &&
              healed.biomes[0].vegetation_cover_permille == 300 &&
              ec::diagnostic_count165(healed) == 0,
          "category heal fixes every broken rule");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species.push_back(state.biomes[0].species[2]);
    expect_heal(state, ec::DiagnosticKind165::DuplicateSpeciesId,
                "open_grassland", "duplicate species id");
  }
  {
    ec::State165 state = clean_state();
    ec::Species165 twin = state.biomes[0].species[2];
    twin.id = "grazer_twin";
    state.biomes[0].species.push_back(twin);
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::DuplicateSpecies,
        "open_grassland", "duplicate species signature");
    check(healed.biomes[0].find_species("grazer_twin")
                      ->group_size == 13 &&
              ec::diagnostic_count165(healed) == 0,
          "duplicate species regrouped to own signature");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[0].activity =
        ec::Activity165::Diurnal;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::SpeciesConflict,
        "open_grassland", "mobile producer conflict");
    check(healed.biomes[0].species[0].activity ==
                  ec::Activity165::Sessile &&
              ec::diagnostic_count165(healed) == 0,
          "producer rooted sessile");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[2].activity =
        ec::Activity165::Sessile;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::SpeciesConflict,
        "open_grassland", "sessile consumer conflict");
    check(healed.biomes[0].species[2].activity ==
                  ec::Activity165::Diurnal &&
              ec::diagnostic_count165(healed) == 0,
          "consumer made diurnal");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[2].temp_min_milli_c = 40000;
    state.biomes[0].species[2].temp_max_milli_c = 10000;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::SpeciesConflict,
        "open_grassland", "inverted tolerance window");
    check(healed.biomes[0].species[2].temp_min_milli_c <=
                  20000 &&
              healed.biomes[0].species[2].temp_max_milli_c >=
                  20000 &&
              ec::diagnostic_count165(healed) == 0,
          "tolerance window ordered and widened");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[2].humidity_min_milli_percent =
        90000;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::ToleranceConflict,
        "open_grassland", "humidity tolerance conflict");
    check(healed.biomes[0]
                      .species[2]
                      .humidity_min_milli_percent == 45000 &&
              ec::diagnostic_count165(healed) == 0,
          "humidity tolerance widened to biome");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species[4].density_milli_per_km2 = 900000;
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::DensityOverLimit,
        "open_grassland", "carnivore density over diet cap");
    check(healed.biomes[0].species[4].density_milli_per_km2 ==
                  500000 &&
              ec::diagnostic_count165(healed) == 0,
          "carnivore density clamped to diet cap");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species.erase(state.biomes[0].species.begin());
    state.biomes[0].species.erase(state.biomes[0].species.begin());
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::NoProducer,
        "open_grassland", "biome without producer");
    check(ec::diet_count165(healed.biomes[0],
                            ec::Diet165::Producer) == 1 &&
              ec::diagnostic_count165(healed) == 0,
          "placeholder producer authored");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species.erase(
        state.biomes[0].species.begin() + 2,
        state.biomes[0].species.end());
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::NoConsumer,
        "open_grassland", "biome with only producers");
    check(ec::diet_count165(healed.biomes[0],
                            ec::Diet165::Herbivore) == 1 &&
              ec::diagnostic_count165(healed) == 0,
          "placeholder herbivore authored");
  }
  {
    ec::State165 state = clean_state();
    state.biomes[0].species.erase(
        state.biomes[0].species.begin() + 2,
        state.biomes[0].species.begin() + 4);
    state.biomes[0].species.erase(
        state.biomes[0].species.begin() + 3);
    // Producer, producer, carnivore, detritivore:
    // apex with no herbivore / omnivore prey.
    const ec::State165 healed = expect_heal(
        state, ec::DiagnosticKind165::ApexWithoutPrey,
        "open_grassland", "apex without prey");
    check(ec::diet_count165(healed.biomes[0],
                            ec::Diet165::Herbivore) == 1 &&
              ec::diagnostic_count165(healed) == 0,
          "placeholder prey authored");
  }
  {
    ec::State165 state = clean_state();
    state.capacity = 1;
    expect_heal(state, ec::DiagnosticKind165::CapacityExceeded,
                "biomes", "biome capacity exceeded");
  }
  {
    ec::State165 state = clean_state();
    state.max_species_per_biome = 4;
    expect_heal(state, ec::DiagnosticKind165::CapacityExceeded,
                "open_grassland", "species capacity exceeded");
  }
  {
    ec::State165 state = clean_state();
    state.max_total_density_per_biome = 1000000;
    expect_heal(state, ec::DiagnosticKind165::CapacityExceeded,
                "open_grassland", "density capacity exceeded");
  }
}

void test_edits_and_refusals() {
  ec::State165 state = clean_state();
  const std::string before = ec::serialize165(state);

  check(contains(ec::add_biome165(&state, state.biomes[0]),
                 "EditCreatesDiagnostic") &&
            ec::serialize165(state) == before,
        "add duplicate biome refused byte-identical");
  ec::Biome165 bad = ec::make_biome165(
      "bad_climate", "Bad climate", ec::Category165::Grassland,
      20000, 45000, 500000, 600000, 1500, 10000000);
  add_community(&bad);
  check(contains(ec::add_biome165(&state, bad),
                 "ParameterOutOfRange") &&
            ec::serialize165(state) == before,
        "add out-of-range biome refused by name");
  bad.vegetation_cover_permille = 500;
  bad.category = ec::Category165::Rainforest;
  check(contains(ec::add_biome165(&state, bad),
                 "CategoryConflict") &&
            ec::serialize165(state) == before,
        "add category-conflict biome refused by name");
  bad.category = ec::Category165::Grassland;
  bad.species.erase(bad.species.begin(),
                    bad.species.begin() + 2);
  check(contains(ec::add_biome165(&state, bad), "NoProducer") &&
            ec::serialize165(state) == before,
        "add producerless biome refused by name");
  bad.species.insert(bad.species.begin(),
                     ec::make_species165(
                         "producer", "Producer",
                         ec::Diet165::Producer,
                         ec::Activity165::Sessile, 2000000, -50000,
                         50000, 0, 100000, 10000000, 10));
  check(ec::add_biome165(&state, bad).empty() &&
            state.biomes.size() == 3,
        "add clean biome");
  check(ec::remove_biome165(&state, "bad_climate").empty(),
        "remove biome");
  check(contains(ec::remove_biome165(&state, "missing"),
                 "BiomeUnknown"),
        "remove unknown biome refused by name");

  // Atomic parameter authoring grassland -> desert
  // (climate window moves with it).
  check(ec::set_biome_params165(
            &state, "open_grassland", ec::Category165::Desert,
            35000, 20000, 400000, 100000, 100, 10000000)
            .empty() &&
            state.find_biome("open_grassland")->category ==
                ec::Category165::Desert,
        "set params atomic category change");
  const std::string desert_before = ec::serialize165(state);
  check(contains(ec::set_biome_params165(
                     &state, "open_grassland",
                     ec::Category165::Desert, 35000, 60000,
                     400000, 100000, 100, 10000000),
                 "CategoryConflict") &&
            ec::serialize165(state) == desert_before,
        "set params conflict refused identical");
  check(contains(ec::set_biome_params165(
                     &state, "open_grassland",
                     ec::Category165::Grassland, -30000, 45000,
                     500000, 600000, 500, 10000000),
                 "CategoryConflict"),
        "set params below category window refused");
  check(ec::set_biome_params165(
            &state, "open_grassland", ec::Category165::Grassland,
            20000, 45000, 500000, 600000, 500, 10000000)
            .empty(),
        "set params back to grassland");

  check(ec::rename_biome_id165(&state, "open_grassland",
                               "grassland_a")
            .empty() &&
            state.find_biome("grassland_a") != nullptr,
        "rename biome");
  const std::string renamed_before = ec::serialize165(state);
  check(contains(ec::rename_biome_id165(&state, "reed_wetland",
                                        "grassland_a"),
                 "EditCreatesDiagnostic") &&
            ec::serialize165(state) == renamed_before,
        "rename to existing id refused identical");
  check(contains(ec::set_biome_name165(&state, "missing",
                                       "Name"),
                 "BiomeUnknown"),
        "set unknown biome name refused");
  check(contains(ec::set_biome_name165(&state, "grassland_a",
                                       "  "),
                 "EmptyBiomeName"),
        "set empty biome name refused");

  // Species edits.
  check(ec::add_species165(
            &state, "grassland_a",
            ec::make_species165(
                "dawn_forager", "Dawn forager",
                ec::Diet165::Omnivore,
                ec::Activity165::Crepuscular, 50000, -50000,
                50000, 0, 100000, 8000, 4))
            .empty() &&
            state.find_biome("grassland_a")->species.size() == 8,
        "add crepuscular species");
  const std::string species_before = ec::serialize165(state);
  check(contains(ec::add_species165(
                     &state, "grassland_a",
                     ec::make_species165(
                         "dawn_forager", "Dawn forager",
                         ec::Diet165::Omnivore,
                         ec::Activity165::Crepuscular, 50000,
                         -50000, 50000, 0, 100000, 8000, 4)),
                 "DuplicateSpeciesId") &&
            ec::serialize165(state) == species_before,
        "add duplicate species refused identical");
  check(contains(ec::add_species165(
                     &state, "grassland_a",
                     ec::make_species165(
                         "walking_tree", "Walking tree",
                         ec::Diet165::Producer,
                         ec::Activity165::Diurnal, 100000, -50000,
                         50000, 0, 100000, 10000000, 2)),
                 "SpeciesConflict"),
        "add mobile producer refused");
  check(contains(ec::add_species165(
                     &state, "grassland_a",
                     ec::make_species165(
                         "frost_grazer", "Frost grazer",
                         ec::Diet165::Herbivore,
                         ec::Activity165::Diurnal, 100000, -50000,
                         -10000, 0, 100000, 30000, 5)),
                 "ToleranceConflict"),
        "add intolerant species refused");
  check(contains(ec::add_species165(
                     &state, "grassland_a",
                     ec::make_species165(
                         "dense_pack", "Dense pack",
                         ec::Diet165::Carnivore,
                         ec::Activity165::Nocturnal, 900000,
                         -50000, 50000, 0, 100000, 40000, 20)),
                 "DensityOverLimit"),
        "add over-cap carnivore refused");
  check(ec::remove_species165(&state, "grassland_a",
                              "canopy_producer")
            .empty(),
        "remove one of two producers allowed");
  const std::string one_producer = ec::serialize165(state);
  check(contains(ec::remove_species165(&state, "grassland_a",
                                       "understory_producer"),
                 "NoProducer") &&
            ec::serialize165(state) == one_producer,
        "remove last producer refused identical");
  check(contains(ec::remove_species165(&state, "grassland_a",
                                       "missing"),
                 "SpeciesUnknown"),
        "remove unknown species refused by name");
  ec::Species165 sessile_grazer =
      *state.find_biome("grassland_a")->find_species("grazer");
  sessile_grazer.activity = ec::Activity165::Sessile;
  check(contains(ec::set_species165(&state, "grassland_a",
                                    sessile_grazer),
                 "SpeciesConflict"),
        "set sessile grazer refused");
  ec::Species165 denser_grazer =
      *state.find_biome("grassland_a")->find_species("grazer");
  denser_grazer.density_milli_per_km2 = 600000;
  denser_grazer.group_size = 15;
  check(ec::set_species165(&state, "grassland_a", denser_grazer)
            .empty(),
        "set species atomic");
  check(contains(ec::rename_species_id165(
                     &state, "grassland_a", "grazer",
                     "night_browser"),
                 "DuplicateSpeciesId"),
        "rename species to existing refused");
  check(ec::rename_species_id165(&state, "grassland_a",
                                 "grazer", "day_grazer")
            .empty() &&
            state.find_biome("grassland_a")
                    ->find_species("day_grazer") != nullptr,
        "rename species");
  check(ec::swap_species165(&state, "grassland_a",
                            "understory_producer", "day_grazer")
            .empty() &&
            state.find_biome("grassland_a")->species[0].id ==
                "day_grazer",
        "swap species");
  check(contains(ec::swap_species165(&state, "grassland_a",
                                     "day_grazer", "missing"),
                 "SpeciesUnknown"),
        "swap unknown species refused by name");

  // Limits that would create diagnostics refuse.
  const std::string limits_before = ec::serialize165(state);
  check(contains(ec::set_limits165(&state, 4, 200000000),
                 "CapacityExceeded") &&
            ec::serialize165(state) == limits_before,
        "tighten species bound refused identical");
  check(contains(ec::set_capacity165(&state, 1),
                 "CapacityExceeded"),
        "shrink capacity refused");
  check(ec::set_limits165(&state, 32, 100000000).empty(),
        "set limits clean");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  ec::State165 demo = ec::make_demo_state165();
  ec::Biome165 extra = ec::make_biome165(
      "extra_wetland", "Extra wetland", ec::Category165::Wetland,
      18000, 80000, 100000, 1200000, 700, 10000000);
  add_community(&extra);
  check(ec::add_biome165(&demo, extra).empty() &&
            ec::diagnostic_count165(demo) == 6,
        "unrelated edit beside diagnostics");
  check(ec::heal_first165(&demo, nullptr).empty() &&
            ec::diagnostic_count165(demo) == 5,
        "heal beside unrelated edit");

  check(ec::load_demo165(&state).empty() &&
            ec::diagnostic_count165(state) == 6,
        "load demo");
  check(ec::clear165(&state).empty() && state.biomes.empty(),
        "clear definitions");

  check(contains(ec::add_biome165(nullptr, extra),
                 "NullTarget") &&
            contains(ec::heal_first165(nullptr, nullptr),
                     "NullTarget") &&
            contains(ec::load_demo165(nullptr), "NullTarget") &&
            contains(ec::deserialize165("", nullptr),
                     "NullTarget") &&
            contains(ec::render_section165(nullptr).error,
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
  const ec::State165 demo = ec::make_demo_state165();
  const std::string text = ec::serialize165(demo);
  ec::State165 round;
  check(ec::deserialize165(text, &round).empty() &&
            ec::serialize165(round) == text &&
            ec::diagnostic_count165(round) == 6,
        "demo round-trip exact with diagnostics");
  ec::State165 healed = demo;
  for (int step = 0; step < 6; ++step)
    (void)ec::heal_first165(&healed, nullptr);
  const std::string healed_text = ec::serialize165(healed);
  ec::State165 healed_round;
  check(ec::deserialize165(healed_text, &healed_round).empty() &&
            ec::serialize165(healed_round) == healed_text &&
            ec::diagnostic_count165(healed_round) == 0,
        "healed round-trip exact");
  const ec::State165 clean = clean_state();
  ec::State165 clean_round;
  check(ec::deserialize165(ec::serialize165(clean), &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip equal");
  // Percent-encoded names round-trip.
  ec::State165 named = clean_state();
  named.biomes[0].name = "Open grassland (north) 100%";
  named.biomes[0].species[2].common_name = "Grazer / day";
  ec::State165 named_round;
  check(ec::deserialize165(ec::serialize165(named), &named_round)
                .empty() &&
            named_round == named,
        "encoded names round-trip");

  const auto malformed = [](const std::string& bad,
                            const char* needle,
                            const char* what) {
    ec::State165 target = clean_state();
    const std::string before = ec::serialize165(target);
    check(contains(ec::deserialize165(bad, &target), needle) &&
              ec::serialize165(target) == before,
          what);
  };
  malformed(replaced(text, "weftforge-ecology165 1",
                     "weftforge-ecology165 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1", "authored_only=0"),
            "AuthoredOnlyRequired", "authored-only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "biomes count=11", "biomes count=999"),
            "Malformed:biomes_count_range",
            "biome count range refused");
  malformed(replaced(text, "category=rainforest",
                     "category=castle"),
            "Malformed:biome_category", "bad category refused");
  malformed(replaced(text, "diet=producer", "diet=fungus"),
            "Malformed:species_diet", "bad diet refused");
  malformed(replaced(text, "activity=sessile",
                     "activity=always"),
            "Malformed:species_activity", "bad activity refused");
  malformed(replaced(text, "temperature_milli_c=27000",
                     "temperature_milli_c=+27000"),
            "Malformed:biome_temperature",
            "signed number refused");
  malformed(replaced(text, "temperature_milli_c=27000",
                     "temperature_milli_c=027000"),
            "Malformed:biome_temperature",
            "leading-zero number refused");
  malformed(replaced(text, "name=Rainforest%20canopy",
                     "name=Rainforest%2fcanopy"),
            "Malformed:biome_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Rainforest%20canopy",
                     "name=Rainforest canopy"),
            "Malformed:biome_shape", "unescaped space refused");
  malformed(replaced(text, "biome id=rainforest_canopy",
                     "biome id=rainforest/canopy"),
            "BiomeIdInvalid", "invalid biome id refused");
  malformed(replaced(text, "species id=canopy_producer",
                     "species id=canopy/producer"),
            "SpeciesIdInvalid", "invalid species id refused");
  malformed(replaced(text, "species=7", "species=999"),
            "Malformed:biome_species_count",
            "species count range refused");
  malformed(replaced(text, "end\n", ""), "Malformed:missing_end",
            "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}

// Headless frame evidence: the real draw_ecology
// with the ecology165 section inside,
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

struct Frame165 {
  p79::EcologyState state;
  e65::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame165(Frame165& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_ecology("Ecology / Foliage###ecology",
                                   &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "ecology panel submits geometry");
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

  Frame165 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "canopy_tree";
  frame.state.selected_zone = "north_zone";
  ec::State165& ecology = frame.state.ecology165;
  check(ec::load_demo165(&ecology).empty(),
        "frame load authored demo");
  ecology.last_status =
      "loaded authored demo (11 biome rows, 10 distinct, "
      "67 species, 6 named diagnostics; authored data "
      "only, nothing is simulated)";
  ecology.last_error =
      "Ecology165ParameterOutOfRange:entity=species:"
      "subject=cracked_badlands:field=grazer:group_size:"
      "species=grazer:group_size=0:range=1..100000";
  render_frame165(frame, ui, width, height);
  const ec::Probe165& probe = frame.result.ecology165_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 2 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            frame.result.validation_error.empty() &&
            probe.biome_count == 11 && probe.species_count == 67 &&
            probe.total_density_milli_per_km2 == 48400000 &&
            probe.mean_density_milli_per_km2 == 722388 &&
            probe.mean_diversity_permille == 837 &&
            probe.diagnostic_count == 6 &&
            probe.biome_rows.size() == 11 &&
            probe.species_rows.size() == 74 &&
            probe.diagnostics.size() == 6 && probe.authored_only,
        "ecology165 section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_ecology_simulation=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer, "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("ecology165_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(ec::heal_first165(&ecology, nullptr).empty(),
          "frame heal step");
  ecology.last_error.clear();
  ecology.last_status =
      "all diagnostics healed (group size clamped to legal "
      "bound, humidity and precipitation clamped into the "
      "rainforest window, grazer tolerance widened, "
      "carrying density raised to total density, "
      "placeholder producer added, duplicate biome "
      "dropped; runtime ecology simulation NOT_DONE)";
  render_frame165(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.biome_count == 10 && probe.species_count == 68 &&
            probe.total_density_milli_per_km2 == 49400000 &&
            probe.mean_density_milli_per_km2 == 726470 &&
            probe.mean_diversity_permille == 854 &&
            probe.summary.status == "ok" &&
            probe.biome_rows[1].biome_id == "temperate_forest" &&
            probe.biome_rows[1].category ==
                "temperate_forest" &&
            probe.biome_rows[1].status == "ok" &&
            probe.species_rows[0].biome_id ==
                "rainforest_canopy" &&
            probe.species_rows[0].species_id ==
                "canopy_producer" &&
            probe.species_rows[0].diet == "producer",
        "healed ecology165 stands in frame, rows read");
  (void)capture("ecology165_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  ec::SectionResult165 null_section =
      ec::render_section165(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "ecology165 section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance165-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor165 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
