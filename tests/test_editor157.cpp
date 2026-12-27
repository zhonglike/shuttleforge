// One-hundred-fifty-seventh cut B group: editor
// enemy / encounter definition upgrade data layer
// (editor_encounter157.h), mounted as a section
// of the existing Ecology / Foliage panel
// (panels79 draw_ecology over ecology65; no
// encounter panel exists in the registry and that
// panel already authors species rows and
// distribution zones). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - enemy definitions (id, name, role, threat),
//     spawn point definitions (id, name, position
//     mm, radius mm, facing yaw millidegrees),
//     encounter definitions (id, name, threat
//     budget, alive cap) with a wave table (delay
//     ms, trigger condition, groups of enemy
//     kind / count / spawn point reference);
//     enemy totals, threat totals and delay
//     totals as pure functions withheld by name;
//   - named diagnostics (duplicate enemy / spawn
//     point / encounter id, empty names, invalid
//     threat / radius / facing, empty encounter,
//     empty wave, unknown enemy, unknown spawn
//     point, duplicate wave group, invalid count
//     / delay / trigger / encounter limits,
//     threat budget, wave size, authored
//     capacity) healed one at a time, strictly
//     reducing, until summary ok; zero threat,
//     zero radius, zero delay and a facing of
//     exactly zero are legitimate and never
//     diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Ecology / Foliage panel frames
//     (the real draw_ecology with the
//     encounter157 section inside) CPU-rasterized
//     to PNG evidence: authored demo diagnostic
//     state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime spawning NOT_DONE,
// persistence NOT_DONE; real window / real click
// / GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor157.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance157-20261227).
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
#include "weftforge/editor/editor_ecology65.h"
#include "weftforge/editor/editor_encounter157.h"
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

namespace en = wf::editor::encounter157;
namespace eco = wf::editor::ecology65;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const en::Diagnostic157* diag_of(
    const std::vector<en::Diagnostic157>& diagnostics,
    en::DiagnosticKind157 kind, const char* subject) {
  for (const en::Diagnostic157& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

en::EnemyDef157 rat() {
  return en::make_enemy157("dock_rat", "Dock rat",
                           en::Role157::Melee, 2);
}
en::EnemyDef157 caster() {
  return en::make_enemy157("net_caster", "Net caster",
                           en::Role157::Caster, 5);
}
en::EnemyDef157 brute() {
  return en::make_enemy157("crate_brute", "Crate brute",
                           en::Role157::Brute, 12);
}
en::SpawnPoint157 gate() {
  return en::make_spawn_point157("gate_a", "Gate A", 0, 0,
                                 0, 3000, 90000);
}
en::SpawnPoint157 dock() {
  return en::make_spawn_point157(
      "dock_edge", "Dock edge", 12000, 500, -4000, 2500,
      180000);
}

// Clean base: three enemy definitions, two spawn
// points, one encounter (threat budget 40, alive
// cap 8) with two waves, seven enemies, known
// threat 30, longest delay 5000 ms.
en::State157 base_state() {
  en::State157 state;
  state.enemies.push_back(rat());
  state.enemies.push_back(caster());
  state.enemies.push_back(brute());
  state.spawn_points.push_back(gate());
  state.spawn_points.push_back(dock());
  en::Encounter157 ambush = en::make_encounter157(
      "ambush", "Ambush", 40, 8);
  en::Wave157 first =
      en::make_wave157(0, en::Trigger157::Immediate, 0);
  first.groups.push_back(
      en::make_group157("dock_rat", 4, "gate_a"));
  en::Wave157 second = en::make_wave157(
      5000, en::Trigger157::PreviousCleared, 0);
  second.groups.push_back(
      en::make_group157("net_caster", 2, "dock_edge"));
  second.groups.push_back(
      en::make_group157("crate_brute", 1, "gate_a"));
  ambush.waves.push_back(first);
  ambush.waves.push_back(second);
  state.encounters.push_back(ambush);
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize157).
template <typename Fn>
void expect_refusal(en::State157& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = en::serialize157(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(en::serialize157(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(en::State157& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (en::diagnostic_count157(state) == 0) break;
    const std::size_t before =
        en::diagnostic_count157(state);
    check(en::heal_first157(&state, nullptr).empty(), what);
    check(en::diagnostic_count157(state) < before,
          "heal strictly reduces");
  }
  check(en::diagnostic_count157(state) == 0 &&
            en::summary157(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!en::kRealWindowVerified &&
            !en::kRealClickVerified && !en::kGpuVerified &&
            !en::kRegisteredAsPanel &&
            en::kEmbeddedInEcologyPanel &&
            en::kEditorAppMounted &&
            !en::kRuntimeSpawningDone &&
            !en::kPersistenceDone &&
            en::kAuthoredEncounterOnly &&
            en::kAppPanelCount157 == 68 &&
            en::kI18nEntryCount157 == 114 &&
            en::kCjkMergeCount157 == 359 &&
            !en::kA3Authorized && !en::kBeyondUeClaimed,
        "verdict flags: section, not done, not verified");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(en::claim_runtime_spawning157(),
                 "RuntimeSpawningNotDone") &&
            contains(en::claim_persistence157(),
                     "PersistenceNotDone") &&
            contains(en::claim_real_window157(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");
  check(std::string(en::role_name157(en::Role157::Flyer)) ==
                "flyer" &&
            std::string(en::trigger_name157(
                en::Trigger157::BossHealth)) ==
                "boss_health" &&
            std::string(en::diagnostic_kind_name157(
                en::DiagnosticKind157::UnknownSpawnPoint)) ==
                "UnknownSpawnPoint",
        "enum names");

  const en::State157 empty = en::make_default_state157();
  check(empty.enemies.empty() &&
            empty.spawn_points.empty() &&
            empty.encounters.empty() &&
            en::validate_state157(empty).empty() &&
            en::diagnostics157(empty).empty() &&
            en::summary157(empty).status == "ok",
        "empty state clean");
  const en::EncounterEvaluation157 unknown =
      en::evaluate_encounter157(empty, "nope");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownEncounter"),
        "unknown encounter withheld by name");

  en::State157 demo = en::make_demo_state157();
  check(en::validate_state157(demo).empty(),
        "demo validates structurally");
  const en::Summary157 summary = en::summary157(demo);
  check(summary.enemy_count == 4 &&
            summary.distinct_enemy_count == 4 &&
            summary.spawn_point_count == 3 &&
            summary.distinct_spawn_point_count == 3 &&
            summary.encounter_count == 3 &&
            summary.distinct_encounter_count == 2 &&
            summary.wave_count == 5 &&
            summary.group_count == 7 &&
            summary.total_enemies == 14 &&
            summary.total_threat == 51 &&
            summary.longest_delay_ms == 6000 &&
            summary.withheld_encounter_count == 2 &&
            summary.diagnostic_count == 5 &&
            summary.definition_count == 0 &&
            summary.wave_diagnostic_count == 1 &&
            summary.reference_count == 3 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo summary numbers");
  const std::vector<en::Diagnostic157> diagnostics =
      en::diagnostics157(demo);
  check(diagnostics.size() == 5 &&
            diag_of(diagnostics,
                    en::DiagnosticKind157::UnknownEnemy,
                    "tide_surge") != nullptr &&
            diag_of(diagnostics,
                    en::DiagnosticKind157::InvalidCount,
                    "tide_surge") != nullptr &&
            diag_of(diagnostics,
                    en::DiagnosticKind157::EmptyWave,
                    "tide_surge") != nullptr &&
            diag_of(
                diagnostics,
                en::DiagnosticKind157::UnknownSpawnPoint,
                "tide_surge") != nullptr &&
            diag_of(
                diagnostics,
                en::DiagnosticKind157::DuplicateEncounterId,
                "harbor_ambush") != nullptr,
        "demo exactly five named diagnostics");
  check(contains(diagnostics[0].detail,
                 "enemy:mystery_beast") &&
            contains(diagnostics[1].detail, "count=0") &&
            contains(diagnostics[2].detail, "wave=1") &&
            contains(diagnostics[3].detail,
                     "spawn_point:missing_point"),
        "demo diagnostic details named");
  const en::EncounterEvaluation157 harbor =
      en::evaluate_encounter157(demo, "harbor_ambush");
  check(harbor.known && harbor.withheld &&
            contains(harbor.status,
                     "DuplicateEncounterId") &&
            harbor.wave_count == 2 &&
            harbor.group_count == 4 &&
            harbor.total_enemies == 9 &&
            harbor.total_threat == 36 &&
            harbor.threat_budget == 40 &&
            harbor.alive_cap == 8 &&
            harbor.longest_delay_ms == 6000 &&
            harbor.total_delay_ms == 6000,
        "harbor total withheld by duplicate name");
  const en::EncounterEvaluation157 tide =
      en::evaluate_encounter157(demo, "tide_surge");
  check(tide.known && tide.withheld &&
            contains(tide.status, "UnknownEnemy") &&
            tide.wave_count == 3 && tide.group_count == 3 &&
            tide.total_enemies == 5 &&
            tide.total_threat == 15 &&
            tide.longest_delay_ms == 4000 &&
            tide.total_delay_ms == 7000,
        "tide total withheld by unknown enemy name");
  const std::vector<en::EnemyRow157> enemy_rows =
      en::enemy_rows157(demo);
  const std::vector<en::SpawnPointRow157> spawn_rows =
      en::spawn_point_rows157(demo);
  const std::vector<en::GroupRow157> group_rows =
      en::group_rows157(demo);
  check(enemy_rows.size() == 4 && spawn_rows.size() == 3 &&
            group_rows.size() == 11 &&
            enemy_rows[0].carried_groups == 2 &&
            enemy_rows[0].authored_count == 4 &&
            spawn_rows[0].referenced_groups == 3 &&
            group_rows[4].enemy_id == "mystery_beast" &&
            group_rows[4].status == "UnknownEnemy" &&
            group_rows[5].status == "InvalidCount" &&
            group_rows[6].status == "UnknownSpawnPoint" &&
            group_rows[7].status == "DuplicateEncounterId",
        "demo rows read with statuses");

  const std::size_t expected[5] = {4, 3, 2, 1, 0};
  for (int step = 0; step < 5; ++step) {
    std::string healed;
    check(en::heal_first157(&demo, &healed).empty() &&
              !healed.empty(),
          "demo heal step named");
    check(en::diagnostic_count157(demo) == expected[step],
          "demo heal strictly reduces 5-4-3-2-1-0");
  }
  const en::Summary157 healed_summary =
      en::summary157(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.encounter_count == 2 &&
            healed_summary.wave_count == 5 &&
            healed_summary.group_count == 7 &&
            healed_summary.total_enemies == 14 &&
            healed_summary.total_threat == 55 &&
            healed_summary.longest_delay_ms == 6000 &&
            healed_summary.withheld_encounter_count == 0,
        "healed demo summary ok numbers");
  const en::EncounterEvaluation157 harbor_ok =
      en::evaluate_encounter157(demo, "harbor_ambush");
  const en::EncounterEvaluation157 tide_ok =
      en::evaluate_encounter157(demo, "tide_surge");
  check(!harbor_ok.withheld && harbor_ok.status == "ok" &&
            harbor_ok.total_threat == 36 &&
            harbor_ok.total_enemies == 9 &&
            !tide_ok.withheld && tide_ok.status == "ok" &&
            tide_ok.total_threat == 19 &&
            tide_ok.threat_budget == 30 &&
            tide_ok.total_enemies == 5 &&
            tide_ok.wave_count == 3,
        "healed encounter totals stand");
  check(contains(en::heal_first157(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(en::describe157(demo), "summary=ok") &&
            contains(en::describe157(demo),
                     "runtime_spawning=NOT_DONE") &&
            contains(en::describe157(demo), "registry=68"),
        "describe caliber");
}

void test_legitimacy() {
  // Zero threat (decorative), zero radius (point
  // spawn), facing exactly zero, zero delay, a
  // boss-health threshold at the authored edges
  // and a threat budget spent exactly are
  // authored and legitimate.
  en::State157 state;
  state.enemies.push_back(en::make_enemy157(
      "still_statue", "Still statue",
      en::Role157::Support, 0));
  state.enemies.push_back(rat());
  state.spawn_points.push_back(en::make_spawn_point157(
      "point_spawn", "Point spawn", -1000, 0, 2000, 0, 0));
  en::Encounter157 encounter = en::make_encounter157(
      "quiet_room", "Quiet room", 2, 2);
  en::Wave157 first =
      en::make_wave157(0, en::Trigger157::Immediate, 0);
  first.groups.push_back(
      en::make_group157("still_statue", 1, "point_spawn"));
  first.groups.push_back(
      en::make_group157("dock_rat", 1, "point_spawn"));
  en::Wave157 second =
      en::make_wave157(0, en::Trigger157::BossHealth, 99);
  second.groups.push_back(
      en::make_group157("still_statue", 1, "point_spawn"));
  encounter.waves.push_back(first);
  encounter.waves.push_back(second);
  state.encounters.push_back(encounter);
  check(en::diagnostics157(state).empty() &&
            en::summary157(state).status == "ok" &&
            !en::evaluate_encounter157(state, "quiet_room")
                 .withheld &&
            en::summary157(state).total_threat == 2,
        "zero threat/radius/delay legitimate, budget exact");
  const en::State157 base = base_state();
  check(en::diagnostics157(base).empty() &&
            en::summary157(base).total_enemies == 7 &&
            en::summary157(base).total_threat == 30,
        "base state clean");
}

void expect_one(en::State157& state,
                en::DiagnosticKind157 kind,
                const char* subject, const char* what) {
  const std::vector<en::Diagnostic157> diagnostics =
      en::diagnostics157(state);
  check(diagnostics.size() == 1 &&
            diag_of(diagnostics, kind, subject) != nullptr,
        what);
  heal_to_ok(state, what);
}

void test_diagnostic_kinds() {
  {
    en::State157 state = base_state();
    state.enemies.push_back(rat());
    expect_one(state,
               en::DiagnosticKind157::DuplicateEnemyId,
               "dock_rat", "duplicate enemy id");
  }
  {
    en::State157 state = base_state();
    state.spawn_points.push_back(gate());
    expect_one(state,
               en::DiagnosticKind157::DuplicateSpawnPointId,
               "gate_a", "duplicate spawn point id");
  }
  {
    en::State157 state = base_state();
    state.encounters.push_back(state.encounters.front());
    expect_one(state,
               en::DiagnosticKind157::DuplicateEncounterId,
               "ambush", "duplicate encounter id");
  }
  {
    en::State157 state = base_state();
    state.enemies[0].name = "";
    check(!en::evaluate_encounter157(state, "ambush")
               .withheld,
          "empty enemy name does not withhold total");
    expect_one(state, en::DiagnosticKind157::EmptyEnemyName,
               "dock_rat", "empty enemy name");
    check(state.enemies[0].name == "dock_rat",
          "empty enemy name placeholder disclosed");
  }
  {
    en::State157 state = base_state();
    state.spawn_points[0].name = "  ";
    expect_one(state,
               en::DiagnosticKind157::EmptySpawnPointName,
               "gate_a", "empty spawn point name");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].name = "";
    expect_one(state,
               en::DiagnosticKind157::EmptyEncounterName,
               "ambush", "empty encounter name");
  }
  {
    en::State157 state = base_state();
    state.enemies[2].threat = -1;
    const en::EncounterEvaluation157 evaluation =
        en::evaluate_encounter157(state, "ambush");
    check(evaluation.withheld &&
              contains(evaluation.status, "InvalidThreat"),
          "invalid referenced threat withholds by name");
    expect_one(state, en::DiagnosticKind157::InvalidThreat,
               "crate_brute", "invalid threat");
    check(state.enemies[2].threat == 0,
          "invalid threat placeholder zero");
  }
  {
    en::State157 state = base_state();
    state.spawn_points[0].radius_mm = -5;
    expect_one(state, en::DiagnosticKind157::InvalidRadius,
               "gate_a", "invalid radius");
    check(state.spawn_points[0].radius_mm == 0,
          "invalid radius placeholder point spawn");
  }
  {
    en::State157 state = base_state();
    state.spawn_points[0].yaw_millideg = 360000;
    expect_one(state, en::DiagnosticKind157::InvalidFacing,
               "gate_a", "invalid facing full turn");
    check(state.spawn_points[0].yaw_millideg == 0,
          "invalid facing wrapped to zero");
  }
  {
    en::State157 state = base_state();
    state.spawn_points[1].yaw_millideg = -90000;
    expect_one(state, en::DiagnosticKind157::InvalidFacing,
               "dock_edge", "invalid facing negative");
    check(state.spawn_points[1].yaw_millideg == 270000,
          "negative facing wrapped");
  }
  {
    en::State157 state = base_state();
    state.encounters.push_back(en::make_encounter157(
        "empty_room", "Empty room", 40, 8));
    expect_one(state, en::DiagnosticKind157::EmptyEncounter,
               "empty_room", "empty encounter no waves");
    check(state.encounters[1].waves.size() == 1 &&
              state.encounters[1].waves[0].groups.size() ==
                  1,
          "empty encounter placeholder wave authored");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves.push_back(
        en::make_wave157(1000, en::Trigger157::Timer, 0));
    expect_one(state, en::DiagnosticKind157::EmptyWave,
               "ambush", "empty wave no groups");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[0].groups[0].enemy_id =
        "mystery_beast";
    expect_one(state, en::DiagnosticKind157::UnknownEnemy,
               "ambush", "unknown enemy sole group");
    check(state.encounters[0].waves[0].groups[0].enemy_id ==
              "dock_rat",
          "unknown sole enemy reassigned cheapest");
  }
  {
    en::State157 state = base_state();
    state.encounters[0]
        .waves[0]
        .groups[0]
        .spawn_point_id = "missing_point";
    expect_one(state,
               en::DiagnosticKind157::UnknownSpawnPoint,
               "ambush", "unknown spawn point");
    check(state.encounters[0]
                  .waves[0]
                  .groups[0]
                  .spawn_point_id == "gate_a",
          "unknown spawn point reassigned first known");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[1].groups.push_back(
        en::make_group157("net_caster", 1, "dock_edge"));
    expect_one(state,
               en::DiagnosticKind157::DuplicateWaveGroup,
               "ambush", "duplicate wave group");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[0].groups[0].count = 0;
    expect_one(state, en::DiagnosticKind157::InvalidCount,
               "ambush", "invalid count zero");
    check(state.encounters[0].waves[0].groups[0].count ==
              1,
          "invalid count placeholder one");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[0].groups[0].count = -3;
    expect_one(state, en::DiagnosticKind157::InvalidCount,
               "ambush", "invalid count negative");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[1].delay_ms = -1;
    expect_one(state, en::DiagnosticKind157::InvalidDelay,
               "ambush", "invalid delay negative");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[1].trigger =
        en::Trigger157::BossHealth;
    state.encounters[0].waves[1].trigger_threshold = 0;
    expect_one(state, en::DiagnosticKind157::InvalidTrigger,
               "ambush", "boss health threshold zero");
    check(state.encounters[0]
                  .waves[1]
                  .trigger_threshold == 50,
          "boss health placeholder threshold 50");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].waves[0].trigger_threshold = 10;
    expect_one(state, en::DiagnosticKind157::InvalidTrigger,
               "ambush", "stray trigger threshold");
    check(state.encounters[0]
                  .waves[0]
                  .trigger_threshold == 0,
          "stray threshold cleared");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].threat_budget = 0;
    expect_one(state,
               en::DiagnosticKind157::InvalidEncounterLimits,
               "ambush", "invalid limits budget zero");
    check(state.encounters[0].threat_budget == 30,
          "placeholder budget is known threat");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].alive_cap = 0;
    expect_one(state,
               en::DiagnosticKind157::InvalidEncounterLimits,
               "ambush", "invalid limits alive cap zero");
    check(state.encounters[0].alive_cap == 4,
          "placeholder alive cap is widest wave");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].threat_budget = 20;
    const std::vector<en::Diagnostic157> diagnostics =
        en::diagnostics157(state);
    check(diagnostics.size() == 1 &&
              contains(diagnostics[0].detail, "over_by=10"),
          "threat budget over by named");
    expect_one(state,
               en::DiagnosticKind157::ThreatBudgetExceeded,
               "ambush", "threat budget exceeded");
    check(en::summary157(state).total_threat == 19,
          "threat budget heal trims last groups");
  }
  {
    en::State157 state = base_state();
    state.encounters[0].alive_cap = 3;
    const std::vector<en::Diagnostic157> diagnostics =
        en::diagnostics157(state);
    check(diagnostics.size() == 1 &&
              contains(diagnostics[0].detail, "over_by=1"),
          "wave size over by named");
    expect_one(state,
               en::DiagnosticKind157::WaveSizeExceeded,
               "ambush", "wave size exceeded");
    check(state.encounters[0].waves[0].groups[0].count ==
              3,
          "wave size heal trims count to cap");
  }
  {
    en::State157 state = base_state();
    state.capacity = 2;
    expect_one(state,
               en::DiagnosticKind157::CapacityExceeded,
               "table", "authored enemy capacity exceeded");
    check(state.capacity == 3, "capacity heal raises limit");
  }
  {
    en::State157 state = base_state();
    state.max_spawn_points = 1;
    expect_one(state,
               en::DiagnosticKind157::CapacityExceeded,
               "spawn_points", "max spawn points exceeded");
  }
  {
    en::State157 state = base_state();
    en::Encounter157 second = state.encounters.front();
    second.id = "second_ambush";
    state.encounters.push_back(second);
    state.max_encounters = 1;
    expect_one(state,
               en::DiagnosticKind157::CapacityExceeded,
               "encounters", "max encounters exceeded");
  }
  {
    en::State157 state = base_state();
    state.max_waves_per_encounter = 1;
    expect_one(state,
               en::DiagnosticKind157::CapacityExceeded,
               "ambush", "max waves exceeded");
  }
  {
    en::State157 state = base_state();
    state.max_groups_per_wave = 1;
    expect_one(state,
               en::DiagnosticKind157::CapacityExceeded,
               "ambush", "max groups exceeded");
  }
  {
    // Empty wave in an encounter with no enemy or
    // spawn definitions at all: disclosed
    // placeholder definitions are authored.
    en::State157 state;
    en::Encounter157 encounter = en::make_encounter157(
        "bare_room", "Bare room", 10, 4);
    encounter.waves.push_back(
        en::make_wave157(0, en::Trigger157::Immediate, 0));
    state.encounters.push_back(encounter);
    expect_one(state, en::DiagnosticKind157::EmptyWave,
               "bare_room", "empty wave bare state");
    check(state.enemies.size() == 1 &&
              state.spawn_points.size() == 1 &&
              state.enemies[0].id == "placeholder_enemy" &&
              state.spawn_points[0].id ==
                  "placeholder_spawn",
          "placeholder definitions authored disclosed");
  }
}

void test_edits_and_refusals() {
  en::State157 state = base_state();
  check(en::add_enemy157(
            &state,
            en::make_enemy157("gull_scout", "Gull scout",
                              en::Role157::Flyer, 3))
            .empty(),
        "add enemy");
  check(en::add_spawn_point157(
            &state,
            en::make_spawn_point157("roof_perch",
                                    "Roof perch", -6000,
                                    4500, 2000, 1500,
                                    270000))
            .empty(),
        "add spawn point");
  en::Encounter157 patrol =
      en::make_encounter157("patrol", "Patrol", 20, 4);
  en::Wave157 patrol_wave =
      en::make_wave157(2000, en::Trigger157::Timer, 0);
  patrol_wave.groups.push_back(
      en::make_group157("gull_scout", 2, "roof_perch"));
  patrol.waves.push_back(patrol_wave);
  check(en::add_encounter157(&state, patrol).empty(),
        "add encounter");
  check(en::rename_enemy_id157(&state, "gull_scout",
                               "harbor_gull")
            .empty() &&
            state.encounters[1].waves[0].groups[0].enemy_id ==
                "harbor_gull",
        "rename enemy rewrites group references");
  check(en::rename_spawn_point_id157(&state, "roof_perch",
                                     "roof_edge")
            .empty() &&
            state.encounters[1]
                    .waves[0]
                    .groups[0]
                    .spawn_point_id == "roof_edge",
        "rename spawn point rewrites group references");
  check(en::rename_encounter_id157(&state, "patrol",
                                   "harbor_patrol")
            .empty(),
        "rename encounter");
  check(en::set_enemy_name157(&state, "harbor_gull",
                              "Harbor gull")
            .empty() &&
            en::set_enemy_role157(&state, "harbor_gull",
                                  en::Role157::Ranged)
                .empty() &&
            en::set_enemy_threat157(&state, "harbor_gull", 4)
                .empty(),
        "set enemy fields");
  check(en::set_spawn_point_name157(&state, "roof_edge",
                                    "Roof edge")
            .empty() &&
            en::set_spawn_point_position157(
                &state, "roof_edge", -5000, 4500, 2000)
                .empty() &&
            en::set_spawn_point_radius157(&state, "roof_edge",
                                          2000)
                .empty() &&
            en::set_spawn_point_facing157(&state, "roof_edge",
                                          315000)
                .empty(),
        "set spawn point fields");
  check(en::set_encounter_name157(&state, "harbor_patrol",
                                  "Harbor patrol")
            .empty() &&
            en::set_encounter_limits157(&state,
                                        "harbor_patrol", 30,
                                        6)
                .empty(),
        "set encounter fields");
  en::Wave157 extra_wave = en::make_wave157(
      3000, en::Trigger157::TriggerVolume, 0);
  extra_wave.groups.push_back(
      en::make_group157("dock_rat", 2, "gate_a"));
  check(en::add_wave157(&state, "harbor_patrol", extra_wave)
            .empty(),
        "add wave");
  check(en::add_group157(
            &state, "harbor_patrol", 1,
            en::make_group157("net_caster", 1, "dock_edge"))
            .empty(),
        "add group");
  check(en::set_wave_delay157(&state, "harbor_patrol", 1,
                              3500)
            .empty() &&
            en::set_wave_trigger157(
                &state, "harbor_patrol", 1,
                en::Trigger157::BossHealth, 25)
                .empty(),
        "set wave delay and trigger");
  check(en::set_group_count157(&state, "harbor_patrol", 1,
                               0, 1)
            .empty() &&
            en::set_group_enemy157(&state, "harbor_patrol",
                                   1, 0, "crate_brute")
                .empty() &&
            en::set_group_spawn_point157(
                &state, "harbor_patrol", 1, 0, "roof_edge")
                .empty(),
        "set group fields");
  check(en::swap_groups157(&state, "harbor_patrol", 1, 0, 1)
            .empty() &&
            state.encounters[1].waves[1].groups[0].enemy_id ==
                "net_caster",
        "swap groups");
  check(en::swap_waves157(&state, "harbor_patrol", 0, 1)
            .empty() &&
            state.encounters[1].waves[0].delay_ms == 3500,
        "swap waves");
  check(en::remove_group157(&state, "harbor_patrol", 0, 1)
            .empty() &&
            en::remove_wave157(&state, "harbor_patrol", 1)
                .empty() &&
            en::remove_encounter157(&state, "harbor_patrol")
                .empty(),
        "remove group wave encounter");
  check(en::remove_enemy157(&state, "harbor_gull").empty() &&
            en::remove_spawn_point157(&state, "roof_edge")
                .empty(),
        "remove unreferenced enemy and spawn point");
  check(en::set_capacity157(&state, 32).empty() &&
            en::set_limits157(&state, 64, 64, 32, 32, 64)
                .empty(),
        "set capacity and limits");
  check(en::diagnostics157(state).empty(),
        "edited state stays clean");

  // Named refusals, byte-identical.
  expect_refusal(
      state,
      [&] { return en::add_enemy157(&state, rat()); },
      "DuplicateEnemyId", "add duplicate enemy refused");
  expect_refusal(
      state,
      [&] {
        return en::add_enemy157(
            &state,
            en::make_enemy157("new_enemy", "",
                              en::Role157::Melee, 1));
      },
      "EmptyEnemyName", "add empty-name enemy refused");
  expect_refusal(
      state,
      [&] {
        return en::add_enemy157(
            &state,
            en::make_enemy157("new_enemy", "New enemy",
                              en::Role157::Melee, -1));
      },
      "InvalidThreat", "add negative-threat enemy refused");
  expect_refusal(
      state,
      [&] {
        return en::add_spawn_point157(&state, gate());
      },
      "DuplicateSpawnPointId",
      "add duplicate spawn point refused");
  expect_refusal(
      state,
      [&] {
        return en::add_spawn_point157(
            &state,
            en::make_spawn_point157("new_spawn", "New spawn",
                                    0, 0, 0, -100, 0));
      },
      "InvalidRadius", "add negative-radius spawn refused");
  expect_refusal(
      state,
      [&] {
        return en::set_spawn_point_facing157(&state,
                                             "gate_a",
                                             360000);
      },
      "InvalidFacing", "set facing full turn refused");
  expect_refusal(
      state,
      [&] {
        return en::add_encounter157(
            &state, en::make_encounter157("empty_room",
                                          "Empty room", 40,
                                          8));
      },
      "EmptyEncounter", "add empty encounter refused");
  expect_refusal(
      state,
      [&] {
        return en::add_wave157(
            &state, "ambush",
            en::make_wave157(0, en::Trigger157::Immediate,
                             0));
      },
      "EmptyWave", "add empty wave refused");
  expect_refusal(
      state,
      [&] {
        return en::add_group157(
            &state, "ambush", 0,
            en::make_group157("mystery_beast", 1, "gate_a"));
      },
      "UnknownEnemy", "add unknown-enemy group refused");
  expect_refusal(
      state,
      [&] {
        return en::add_group157(
            &state, "ambush", 0,
            en::make_group157("net_caster", 1,
                              "missing_point"));
      },
      "UnknownSpawnPoint",
      "add unknown-spawn group refused");
  expect_refusal(
      state,
      [&] {
        return en::add_group157(
            &state, "ambush", 0,
            en::make_group157("net_caster", 0, "gate_a"));
      },
      "InvalidCount", "add zero-count group refused");
  expect_refusal(
      state,
      [&] {
        return en::add_group157(
            &state, "ambush", 0,
            en::make_group157("dock_rat", 1, "gate_a"));
      },
      "DuplicateWaveGroup", "add duplicate group refused");
  expect_refusal(
      state,
      [&] {
        return en::set_wave_delay157(&state, "ambush", 0,
                                     -5);
      },
      "InvalidDelay", "set negative delay refused");
  expect_refusal(
      state,
      [&] {
        return en::set_wave_trigger157(
            &state, "ambush", 0, en::Trigger157::BossHealth,
            100);
      },
      "InvalidTrigger", "set threshold 100 refused");
  expect_refusal(
      state,
      [&] {
        return en::remove_enemy157(&state, "dock_rat");
      },
      "UnknownEnemy", "remove referenced enemy refused");
  expect_refusal(
      state,
      [&] {
        return en::remove_spawn_point157(&state, "gate_a");
      },
      "UnknownSpawnPoint",
      "remove referenced spawn point refused");
  expect_refusal(
      state,
      [&] {
        return en::remove_group157(&state, "ambush", 0, 0);
      },
      "EmptyWave", "remove sole group refused");
  expect_refusal(
      state,
      [&] {
        return en::set_group_count157(&state, "ambush", 0,
                                      0, 100);
      },
      "ThreatBudgetExceeded",
      "count over threat budget refused");
  expect_refusal(
      state,
      [&] {
        return en::set_encounter_limits157(&state, "ambush",
                                           40, 3);
      },
      "WaveSizeExceeded", "alive cap below wave refused");
  expect_refusal(
      state,
      [&] {
        return en::set_encounter_limits157(&state, "ambush",
                                           10, 8);
      },
      "ThreatBudgetExceeded",
      "budget below known threat refused");
  expect_refusal(
      state,
      [&] {
        return en::rename_enemy_id157(&state, "dock_rat",
                                      "net_caster");
      },
      "DuplicateEnemyId", "rename onto existing refused");
  expect_refusal(
      state,
      [&] {
        return en::rename_enemy_id157(&state, "dock_rat",
                                      "Bad Id");
      },
      "EnemyIdInvalid", "rename to invalid id refused");
  expect_refusal(
      state,
      [&] { return en::set_capacity157(&state, 2); },
      "CapacityExceeded", "capacity below rows refused");
  expect_refusal(
      state,
      [&] {
        return en::set_enemy_name157(&state, "nope", "Nope");
      },
      "EnemyUnknown", "unknown enemy edit refused");
  expect_refusal(
      state,
      [&] {
        return en::set_spawn_point_radius157(&state, "nope",
                                             100);
      },
      "SpawnPointUnknown", "unknown spawn edit refused");
  expect_refusal(
      state,
      [&] {
        return en::set_encounter_name157(&state, "nope",
                                         "Nope");
      },
      "EncounterUnknown", "unknown encounter edit refused");
  expect_refusal(
      state,
      [&] {
        return en::remove_wave157(&state, "ambush", 9);
      },
      "WaveUnknown", "unknown wave edit refused");
  expect_refusal(
      state,
      [&] {
        return en::remove_group157(&state, "ambush", 0, 9);
      },
      "GroupUnknown", "unknown group edit refused");
  check(contains(en::add_enemy157(nullptr, rat()),
                 "NullTarget") &&
            contains(en::heal_first157(nullptr, nullptr),
                     "NullTarget") &&
            contains(en::load_demo157(nullptr),
                     "NullTarget") &&
            contains(en::clear157(nullptr), "NullTarget"),
        "null targets refused by name");

  // Removing the sole wave of a single-wave
  // encounter would empty it: refused by name.
  {
    en::State157 single = base_state();
    single.encounters[0].waves.pop_back();
    expect_refusal(
        single,
        [&] {
          return en::remove_wave157(&single, "ambush", 0);
        },
        "EmptyEncounter", "remove sole wave refused");
  }
  // Pre-existing diagnostics never block
  // unrelated edits or heals.
  {
    en::State157 demo = en::make_demo_state157();
    check(en::set_enemy_name157(&demo, "dock_rat",
                                "Harbor rat")
              .empty() &&
              en::diagnostic_count157(demo) == 5,
          "unrelated edit under diagnostics allowed");
    check(en::heal_first157(&demo, nullptr).empty() &&
              en::diagnostic_count157(demo) == 4,
          "heal under diagnostics allowed");
  }
  // Load demo / clear round through the API.
  {
    en::State157 loaded;
    check(en::load_demo157(&loaded).empty() &&
              en::diagnostic_count157(loaded) == 5 &&
              en::clear157(&loaded).empty() &&
              loaded.enemies.empty() &&
              loaded.encounters.empty() &&
              en::diagnostics157(loaded).empty(),
          "load demo then clear");
  }
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, std::strlen(from), to);
  return text;
}

void expect_malformed(const std::string& text,
                      const char* needle, const char* what) {
  en::State157 target = base_state();
  const std::string before = en::serialize157(target);
  const std::string error = en::deserialize157(text, &target);
  check(!error.empty() && contains(error, needle), what);
  check(en::serialize157(target) == before,
        "malformed target byte-identical");
}

void test_serialization() {
  const en::State157 demo = en::make_demo_state157();
  en::State157 back;
  check(en::deserialize157(en::serialize157(demo), &back)
                .empty() &&
            back == demo &&
            en::diagnostic_count157(back) == 5,
        "diagnostic demo round-trips exact");
  en::State157 healed = demo;
  heal_to_ok(healed, "heal before round-trip");
  check(en::deserialize157(en::serialize157(healed), &back)
                .empty() &&
            back == healed,
        "healed demo round-trips exact");
  const en::State157 empty = en::make_default_state157();
  check(en::deserialize157(en::serialize157(empty), &back)
                .empty() &&
            back == empty,
        "empty state round-trips exact");
  en::State157 named = base_state();
  named.enemies[0].name = "Dock rat %100 (harbor)";
  named.spawn_points[0].name = "Gate A/B";
  check(en::deserialize157(en::serialize157(named), &back)
                .empty() &&
            back == named,
        "escaped names round-trip exact");
  check(contains(en::deserialize157(
                     en::serialize157(demo), nullptr),
                 "NullTarget"),
        "deserialize null target refused");

  const std::string text = en::serialize157(demo);
  expect_malformed(replaced(text, "weftforge-encounter157 1",
                            "weftforge-encounter157 2"),
                   "Malformed:header", "malformed header");
  expect_malformed(replaced(text, "settings authored_only=1",
                            "settings authored=1"),
                   "Malformed:settings", "malformed settings");
  expect_malformed(replaced(text, "authored_only=1",
                            "authored_only=0"),
                   "AuthoredOnlyRequired",
                   "authored_only zero refused");
  expect_malformed(replaced(text, "authored_only=1",
                            "authored_only=2"),
                   "settings_authored_only",
                   "authored_only flag malformed");
  expect_malformed(replaced(text, "capacity=64",
                            "capacity=064"),
                   "settings_capacity",
                   "capacity noncanonical refused");
  expect_malformed(replaced(text, "capacity=64",
                            "capacity=257"),
                   "settings_capacity",
                   "capacity over cap refused");
  expect_malformed(replaced(text, "max_spawn_points=64",
                            "max_spawn_points=0x"),
                   "settings_max_spawn_points",
                   "max spawn points malformed");
  expect_malformed(replaced(text, "enemies count=4",
                            "enemies count=four"),
                   "enemies_count_number",
                   "enemies count number malformed");
  expect_malformed(replaced(text, "enemies count=4",
                            "enemies count=257"),
                   "enemies_count_range",
                   "enemies count range malformed");
  expect_malformed(replaced(text, "enemies count=4",
                            "enemy count=4"),
                   "enemies_count_line",
                   "enemies count line malformed");
  expect_malformed(
      replaced(text, "enemy id=dock_rat name=Dock%20rat",
               "enemy id=dock_rat name=Dock rat"),
      "Malformed:enemy_shape",
      "unescaped space in name refused");
  expect_malformed(replaced(text, "name=Dock%20rat",
                            "name=Dock%2frat"),
                   "enemy_name_escape",
                   "lowercase escape refused");
  expect_malformed(replaced(text, "role=melee",
                            "role=swimmer"),
                   "enemy_role", "unknown role refused");
  expect_malformed(replaced(text, "threat=2", "threat=+2"),
                   "enemy_threat",
                   "threat sign noncanonical refused");
  expect_malformed(replaced(text, "threat=2", "threat=002"),
                   "enemy_threat",
                   "threat leading zeros refused");
  expect_malformed(replaced(text, "spawn_points count=3",
                            "spawn_points count=300"),
                   "spawn_points_count_range",
                   "spawn points count range refused");
  expect_malformed(replaced(text, "x_mm=12000",
                            "x_mm=12.5"),
                   "spawn_point_x_mm",
                   "position fraction refused");
  expect_malformed(replaced(text, "radius_mm=3000",
                            "radius_mm=big"),
                   "spawn_point_radius_mm",
                   "radius malformed refused");
  expect_malformed(replaced(text, "yaw_millideg=90000",
                            "yaw_millideg=90deg"),
                   "spawn_point_yaw_millideg",
                   "yaw malformed refused");
  expect_malformed(replaced(text, "encounters count=3",
                            "encounters count=129"),
                   "encounters_count_range",
                   "encounters count range refused");
  expect_malformed(replaced(text, "threat_budget=40",
                            "threat_budget=40.0"),
                   "encounter_threat_budget",
                   "threat budget malformed refused");
  expect_malformed(replaced(text, "alive_cap=8",
                            "alive_cap=-8"),
                   "encounter_alive_cap",
                   "alive cap negative refused");
  expect_malformed(replaced(text, "waves=2", "waves=129"),
                   "encounter_waves_count",
                   "waves count range refused");
  expect_malformed(replaced(text, "delay_ms=6000",
                            "delay_ms=6s"),
                   "wave_delay_ms", "delay malformed refused");
  expect_malformed(replaced(text, "trigger=previous_cleared",
                            "trigger=whenever"),
                   "wave_trigger", "unknown trigger refused");
  expect_malformed(replaced(text, "trigger_threshold=50",
                            "trigger_threshold=100001"),
                   "wave_trigger_threshold",
                   "threshold range refused");
  expect_malformed(replaced(text, "groups=2", "groups=513"),
                   "wave_groups_count",
                   "groups count range refused");
  expect_malformed(replaced(text, "group enemy=dock_rat",
                            "group foe=dock_rat"),
                   "group_enemy_field",
                   "group enemy field refused");
  expect_malformed(replaced(text, "group enemy=dock_rat count=4",
                            "group enemy=dock_rat count=four"),
                   "group_count", "group count malformed");
  expect_malformed(
      replaced(text, "spawn_point=gate_a",
               "spawn=gate_a"),
      "group_spawn_point_field",
      "group spawn point field refused");
  expect_malformed(replaced(text, "end\n", ""),
                   "missing_end", "missing end refused");
  expect_malformed(text + "extra\n", "trailing",
                   "trailing text refused");
  expect_malformed(replaced(text, "enemy id=dock_rat",
                            "enemy id=DockRat"),
                   "EnemyIdInvalid",
                   "invalid enemy id refused");
  expect_malformed(replaced(text, "group enemy=dock_rat count=4",
                            "group enemy=dock_rat count=10001"),
                   "GroupCountInvalid",
                   "count over structural cap refused");
}

// Headless frame evidence: the real draw_ecology
// with the encounter157 section inside,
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

eco::EcologyPanel sample_panel() {
  eco::EcologyPanel panel;
  eco::Species species;
  species.id = "harbor_pine";
  check(eco::add_species(&panel, species).empty(),
        "frame ecology65 add species");
  eco::DistributionZone zone;
  zone.id = "north_slope";
  zone.species_id = "harbor_pine";
  check(eco::add_zone(&panel, zone).empty(),
        "frame ecology65 add zone");
  check(eco::validate_panel(panel).empty(),
        "frame ecology65 panel validates");
  return panel;
}

struct Frame157 {
  p79::EcologyState state;
  eco::EcologyPanel panel;
  p79::EcologyResult result;
};

void render_frame157(Frame157& frame, UiContext& ui,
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
  const int height = 2300;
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

  Frame157 frame;
  frame.panel = sample_panel();
  frame.state.selected_species = "harbor_pine";
  frame.state.selected_zone = "north_slope";
  en::State157& encounter = frame.state.encounter157;
  check(en::load_demo157(&encounter).empty(),
        "frame load authored demo");
  encounter.last_status =
      "loaded authored demo (4 enemy definitions, 3 "
      "spawn points, 3 encounter rows, 2 distinct, 5 "
      "named diagnostics; authored data only, nothing "
      "is spawned)";
  encounter.last_error =
      "Encounter157UnknownEnemy:subject=tide_surge:"
      "field=enemy:mystery_beast:wave=0:group=0:"
      "enemy=unknown:count=2";
  render_frame157(frame, ui, width, height);
  const en::Probe157& probe =
      frame.result.encounter157_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.species_shown == 1 &&
            frame.result.zones_shown == 1 &&
            !frame.result.applied_to_scene &&
            probe.enemy_count == 4 &&
            probe.spawn_point_count == 3 &&
            probe.encounter_count == 3 &&
            probe.wave_count == 5 &&
            probe.group_count == 7 &&
            probe.total_enemies == 14 &&
            probe.total_threat == 51 &&
            probe.diagnostic_count == 5 &&
            probe.enemy_rows.size() == 4 &&
            probe.spawn_point_rows.size() == 3 &&
            probe.group_rows.size() == 11 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "encounter section inside ecology panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_spawning=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("encounter157_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en ecology panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(en::heal_first157(&encounter, nullptr).empty(),
          "frame heal step");
  encounter.last_error.clear();
  encounter.last_status =
      "all diagnostics healed (unknown group removed, "
      "count authored, empty wave filled, spawn point "
      "reassigned, duplicate dropped; runtime "
      "spawning NOT_DONE)";
  render_frame157(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.encounter_count == 2 &&
            probe.wave_count == 5 &&
            probe.group_count == 7 &&
            probe.total_enemies == 14 &&
            probe.total_threat == 55 &&
            probe.summary.status == "ok" &&
            probe.group_rows.size() == 7 &&
            probe.group_rows[0].enemy_id == "dock_rat" &&
            probe.group_rows[0].status == "ok" &&
            probe.spawn_point_rows[0].referenced_groups ==
                4,
        "healed encounter stands in frame, rows read");
  (void)capture("encounter157_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::EcologyResult null_result = p79::draw_ecology(
      "Ecology / Foliage###ecology", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "ecology panel null state refused by name");
  en::SectionResult157 null_section =
      en::render_section157(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "encounter section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance157-20261227";
  test_verdict_and_demo();
  test_legitimacy();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor157 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
