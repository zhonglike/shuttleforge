// One-hundred-fifty-sixth cut B group: editor
// skill / ability definition upgrade data layer
// (editor_skill156.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64, below quest153,
// dialogue154 and inventory155; no skill panel
// exists in the registry and that panel already
// authors progression unlock references). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - skill definitions (id, name, category,
//     description, level cap, cooldown / cast time
//     ms, cost resource with base and per-level
//     amount, required character level,
//     prerequisite skill and level), loadouts
//     (character level, slot capacity, point
//     budget) with entries, point spend / cost at
//     authored levels / longest cooldown as pure
//     functions withheld by name;
//   - named diagnostics (duplicate skill/loadout
//     id, empty skill name/description/loadout
//     name, invalid level cap/cooldown/cast time/
//     cost/required level/loadout limits, cost
//     resource mismatch, unknown/self/cyclic
//     prerequisite, invalid prerequisite level,
//     unknown/duplicate entry, entry level outside
//     the cap, prerequisite unmet, required level
//     unmet, point budget, loadout capacity,
//     authored capacity) healed one at a time,
//     strictly reducing, until summary ok; zero
//     cooldown, zero cast time and zero cost on a
//     named resource are legitimate and never
//     diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the quest153,
//     dialogue154, inventory155 and skill156
//     sections inside) CPU-rasterized to PNG
//     evidence: authored demo diagnostic state,
//     then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime casting NOT_DONE,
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
//   tests/test_editor156.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance156-20261227).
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
#include "weftforge/editor/editor_dialogue154.h"
#include "weftforge/editor/editor_inventory155.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_skill156.h"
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

namespace sk = wf::editor::skill156;
namespace inv = wf::editor::inventory155;
namespace d154 = wf::editor::dialogue154;
namespace q153 = wf::editor::quest153;
namespace q64 = wf::editor::quest64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const sk::Diagnostic156* diag_of(
    const std::vector<sk::Diagnostic156>& diagnostics,
    sk::DiagnosticKind156 kind, const char* subject) {
  for (const sk::Diagnostic156& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

sk::SkillDef156 ember() {
  return sk::make_skill156(
      "ember_bolt", "Ember bolt", sk::Category156::Offense,
      "A bolt of harbor ember, thrown straight.", 5, 6000,
      1200, sk::CostResource156::Mana, 18, 2, 1, "", 0);
}
sk::SkillDef156 flame() {
  return sk::make_skill156(
      "flame_wave", "Flame wave", sk::Category156::Offense,
      "A wave of flame across the deck boards.", 5, 12000,
      2000, sk::CostResource156::Mana, 30, 4, 5,
      "ember_bolt", 2);
}
sk::SkillDef156 swift() {
  return sk::make_skill156(
      "swift_step", "Swift step", sk::Category156::Utility,
      "A quick step aside, no cast time.", 3, 8000, 0,
      sk::CostResource156::Stamina, 15, 0, 2, "", 0);
}

// Clean base: three definitions, one loadout at
// character level 10 holding ember_bolt 3 and
// flame_wave 2 (5 of 12 points, known cost 56,
// longest cooldown 12000 ms).
sk::State156 base_state() {
  sk::State156 state;
  state.skills.push_back(ember());
  state.skills.push_back(flame());
  state.skills.push_back(swift());
  sk::Loadout156 build =
      sk::make_loadout156("build", "Build", 10, 6, 12);
  build.entries.push_back(sk::make_entry156("ember_bolt", 3));
  build.entries.push_back(sk::make_entry156("flame_wave", 2));
  state.loadouts.push_back(build);
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize156).
template <typename Fn>
void expect_refusal(sk::State156& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = sk::serialize156(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(sk::serialize156(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(sk::State156& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (sk::diagnostic_count156(state) == 0) break;
    const std::size_t before =
        sk::diagnostic_count156(state);
    check(sk::heal_first156(&state, nullptr).empty(), what);
    check(sk::diagnostic_count156(state) < before,
          "heal strictly reduces");
  }
  check(sk::diagnostic_count156(state) == 0 &&
            sk::summary156(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!sk::kRealWindowVerified &&
            !sk::kRealClickVerified && !sk::kGpuVerified &&
            !sk::kRegisteredAsPanel &&
            sk::kEmbeddedInQuestPanel &&
            sk::kEditorAppMounted &&
            !sk::kRuntimeCastingDone &&
            !sk::kPersistenceDone &&
            sk::kAuthoredSkillOnly &&
            sk::kAppPanelCount156 == 68 &&
            sk::kI18nEntryCount156 == 114 &&
            sk::kCjkMergeCount156 == 359 &&
            !sk::kA3Authorized && !sk::kBeyondUeClaimed,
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
  check(contains(sk::claim_runtime_casting156(),
                 "RuntimeCastingNotDone") &&
            contains(sk::claim_persistence156(),
                     "PersistenceNotDone") &&
            contains(sk::claim_real_window156(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");
  check(std::string(sk::category_name156(
            sk::Category156::Passive)) == "passive" &&
            std::string(sk::cost_resource_name156(
                sk::CostResource156::Health)) == "health" &&
            std::string(sk::diagnostic_kind_name156(
                sk::DiagnosticKind156::PrerequisiteCycle)) ==
                "PrerequisiteCycle",
        "enum names");

  const sk::State156 empty = sk::make_default_state156();
  check(empty.skills.empty() && empty.loadouts.empty() &&
            sk::validate_state156(empty).empty() &&
            sk::diagnostics156(empty).empty() &&
            sk::summary156(empty).status == "ok",
        "empty state clean");
  const sk::LoadoutEvaluation156 unknown =
      sk::evaluate_loadout156(empty, "nope");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownLoadout"),
        "unknown loadout withheld by name");

  sk::State156 demo = sk::make_demo_state156();
  check(sk::validate_state156(demo).empty(),
        "demo validates structurally");
  const sk::Summary156 summary = sk::summary156(demo);
  check(summary.skill_count == 5 &&
            summary.distinct_skill_count == 5 &&
            summary.loadout_count == 3 &&
            summary.distinct_loadout_count == 2 &&
            summary.entry_count == 7 &&
            summary.points_spent == 20 &&
            summary.total_cost == 131 &&
            summary.longest_cooldown_ms == 20000 &&
            summary.withheld_loadout_count == 2 &&
            summary.diagnostic_count == 5 &&
            summary.definition_count == 0 &&
            summary.prerequisite_count == 2 &&
            summary.entry_diagnostic_count == 2 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo summary numbers");
  const std::vector<sk::Diagnostic156> diagnostics =
      sk::diagnostics156(demo);
  check(diagnostics.size() == 5 &&
            diag_of(diagnostics,
                    sk::DiagnosticKind156::PrerequisiteUnmet,
                    "tide_build") != nullptr &&
            diag_of(diagnostics,
                    sk::DiagnosticKind156::RequiredLevelUnmet,
                    "tide_build") != nullptr &&
            diag_of(diagnostics,
                    sk::DiagnosticKind156::UnknownLoadoutSkill,
                    "tide_build") != nullptr &&
            diag_of(diagnostics,
                    sk::DiagnosticKind156::EntryLevelInvalid,
                    "tide_build") != nullptr &&
            diag_of(diagnostics,
                    sk::DiagnosticKind156::DuplicateLoadoutId,
                    "harbor_build") != nullptr,
        "demo exactly five named diagnostics");
  check(contains(diagnostics[0].detail,
                 "prerequisite=ember_bolt") &&
            contains(diagnostics[0].detail,
                     "required_level=2") &&
            contains(diagnostics[1].detail,
                     "required_level=5") &&
            contains(diagnostics[3].detail, "level=9") &&
            contains(diagnostics[3].detail, "max_level=3"),
        "demo diagnostic details named");
  const sk::LoadoutEvaluation156 harbor =
      sk::evaluate_loadout156(demo, "harbor_build");
  check(harbor.known && harbor.withheld &&
            contains(harbor.status, "DuplicateLoadoutId") &&
            harbor.points_spent == 8 &&
            harbor.point_budget == 12 &&
            harbor.total_cost == 82 &&
            harbor.longest_cooldown_ms == 20000 &&
            harbor.entry_count == 4 &&
            harbor.character_level == 10,
        "harbor total withheld by duplicate name");
  const sk::LoadoutEvaluation156 tide =
      sk::evaluate_loadout156(demo, "tide_build");
  check(tide.known && tide.withheld &&
            contains(tide.status, "PrerequisiteUnmet") &&
            tide.points_spent == 12 &&
            tide.total_cost == 49,
        "tide total withheld by prerequisite name");
  check(sk::cost_at_level156(ember(), 1) == 18 &&
            sk::cost_at_level156(ember(), 3) == 22 &&
            sk::cost_at_level156(flame(), 5) == 46 &&
            sk::cost_at_level156(swift(), 3) == 15,
        "cost at authored level pure function");
  const std::vector<sk::SkillRow156> skill_rows =
      sk::skill_rows156(demo);
  const std::vector<sk::EntryRow156> entry_rows =
      sk::entry_rows156(demo);
  check(skill_rows.size() == 5 && entry_rows.size() == 11 &&
            skill_rows[1].prerequisite_id == "ember_bolt" &&
            skill_rows[1].prerequisite_level == 2 &&
            skill_rows[1].carried_entries == 2 &&
            entry_rows[4].skill_id == "flame_wave" &&
            entry_rows[4].status == "PrerequisiteUnmet" &&
            entry_rows[7].status == "DuplicateLoadoutId",
        "demo rows read with statuses");

  const std::size_t expected[5] = {4, 3, 2, 1, 0};
  for (int step = 0; step < 5; ++step) {
    std::string healed;
    check(sk::heal_first156(&demo, &healed).empty() &&
              !healed.empty(),
          "demo heal step named");
    check(sk::diagnostic_count156(demo) ==
              expected[step],
          "demo heal strictly reduces 5-4-3-2-1-0");
  }
  const sk::Summary156 healed_summary = sk::summary156(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.loadout_count == 2 &&
            healed_summary.entry_count == 7 &&
            healed_summary.points_spent == 15 &&
            healed_summary.total_cost == 151 &&
            healed_summary.longest_cooldown_ms == 20000 &&
            healed_summary.withheld_loadout_count == 0,
        "healed demo summary ok numbers");
  const sk::LoadoutEvaluation156 harbor_ok =
      sk::evaluate_loadout156(demo, "harbor_build");
  const sk::LoadoutEvaluation156 tide_ok =
      sk::evaluate_loadout156(demo, "tide_build");
  check(!harbor_ok.withheld && harbor_ok.status == "ok" &&
            harbor_ok.points_spent == 8 &&
            harbor_ok.total_cost == 82 &&
            !tide_ok.withheld && tide_ok.status == "ok" &&
            tide_ok.character_level == 5 &&
            tide_ok.points_spent == 7 &&
            tide_ok.point_budget == 20 &&
            tide_ok.total_cost == 69 &&
            tide_ok.longest_cooldown_ms == 12000,
        "healed loadout totals stand");
  check(contains(sk::heal_first156(&demo, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
  check(contains(sk::describe156(demo), "summary=ok") &&
            contains(sk::describe156(demo),
                     "runtime_casting=NOT_DONE") &&
            contains(sk::describe156(demo), "registry=68"),
        "describe caliber");
}

void test_legitimacy() {
  // Zero cooldown, zero cast time, zero cost on a
  // named resource, passive category, entry at the
  // level cap, required level equal to the
  // character level and a point budget spent
  // exactly are authored and legitimate.
  sk::State156 state;
  state.skills.push_back(sk::make_skill156(
      "still_mind", "Still mind", sk::Category156::Passive,
      "A quiet mind, always on.", 5, 0, 0,
      sk::CostResource156::Focus, 0, 0, 10, "", 0));
  state.skills.push_back(sk::make_skill156(
      "free_step", "Free step", sk::Category156::Utility,
      "Costs nothing, waits for nothing.", 1, 0, 0,
      sk::CostResource156::None, 0, 0, 1, "", 0));
  sk::Loadout156 build =
      sk::make_loadout156("build", "Build", 10, 2, 6);
  build.entries.push_back(sk::make_entry156("still_mind", 5));
  build.entries.push_back(sk::make_entry156("free_step", 1));
  state.loadouts.push_back(build);
  check(sk::diagnostics156(state).empty() &&
            sk::summary156(state).status == "ok" &&
            !sk::evaluate_loadout156(state, "build").withheld,
        "zero cooldown/cast/cost legitimate");
  // A prerequisite held exactly at its required
  // level is met.
  const sk::State156 base = base_state();
  check(sk::diagnostics156(base).empty() &&
            sk::summary156(base).points_spent == 5 &&
            sk::summary156(base).total_cost == 56,
        "prerequisite held exactly is met");
}

void expect_one(sk::State156& state,
                sk::DiagnosticKind156 kind,
                const char* subject, const char* what) {
  const std::vector<sk::Diagnostic156> diagnostics =
      sk::diagnostics156(state);
  check(diagnostics.size() == 1 &&
            diag_of(diagnostics, kind, subject) != nullptr,
        what);
  heal_to_ok(state, what);
}

void test_diagnostic_kinds() {
  {
    sk::State156 state = base_state();
    state.skills.push_back(ember());
    expect_one(state, sk::DiagnosticKind156::DuplicateSkillId,
               "ember_bolt", "duplicate skill id healed");
    check(state.skills.size() == 3,
          "duplicate skill row dropped");
  }
  {
    sk::State156 state = base_state();
    state.loadouts.push_back(state.loadouts[0]);
    expect_one(state,
               sk::DiagnosticKind156::DuplicateLoadoutId,
               "build", "duplicate loadout id healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].name = "  ";
    expect_one(state, sk::DiagnosticKind156::EmptySkillName,
               "ember_bolt", "empty skill name healed");
    check(state.skills[0].name == "ember_bolt",
          "placeholder skill name disclosed form");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].description.clear();
    expect_one(state, sk::DiagnosticKind156::EmptyDescription,
               "ember_bolt", "empty description healed");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].name.clear();
    expect_one(state, sk::DiagnosticKind156::EmptyLoadoutName,
               "build", "empty loadout name healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[2].max_level = 0;
    expect_one(state, sk::DiagnosticKind156::InvalidMaxLevel,
               "swift_step", "invalid level cap healed");
    check(state.skills[2].max_level == 1,
          "level cap placeholder one");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].cooldown_ms = -1;
    expect_one(state, sk::DiagnosticKind156::InvalidCooldown,
               "ember_bolt", "invalid cooldown healed");
    check(state.skills[0].cooldown_ms == 0,
          "cooldown placeholder zero");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].cast_time_ms = -5;
    expect_one(state, sk::DiagnosticKind156::InvalidCastTime,
               "ember_bolt", "invalid cast time healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].cost_amount = -5;
    expect_one(state, sk::DiagnosticKind156::InvalidCost,
               "ember_bolt", "invalid cost healed");
    check(state.skills[0].cost_amount == 0,
          "cost placeholder zero");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].cost_per_level = -1;
    expect_one(state, sk::DiagnosticKind156::InvalidCost,
               "ember_bolt", "invalid per-level cost healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].cost_resource = sk::CostResource156::None;
    expect_one(state,
               sk::DiagnosticKind156::CostResourceMismatch,
               "ember_bolt", "cost resource mismatch healed");
    check(state.skills[0].cost_resource ==
              sk::CostResource156::Mana,
          "cost resource placeholder mana disclosed");
  }
  {
    sk::State156 state = base_state();
    state.skills[2].required_level = 0;
    expect_one(state,
               sk::DiagnosticKind156::InvalidRequiredLevel,
               "swift_step", "invalid required level healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[2].prerequisite_id = "ghost_skill";
    state.skills[2].prerequisite_level = 1;
    expect_one(state,
               sk::DiagnosticKind156::UnknownPrerequisite,
               "swift_step", "unknown prerequisite healed");
    check(state.skills[2].prerequisite_id.empty(),
          "unknown prerequisite cleared");
  }
  {
    sk::State156 state = base_state();
    state.skills[2].prerequisite_id = "swift_step";
    state.skills[2].prerequisite_level = 1;
    expect_one(state,
               sk::DiagnosticKind156::SelfPrerequisite,
               "swift_step", "self prerequisite healed");
  }
  {
    sk::State156 state = base_state();
    state.skills[1].prerequisite_level = 0;
    expect_one(
        state,
        sk::DiagnosticKind156::PrerequisiteLevelInvalid,
        "flame_wave", "zero prerequisite level healed");
    check(state.skills[1].prerequisite_level == 1,
          "prerequisite level placeholder one");
  }
  {
    sk::State156 state = base_state();
    state.skills[2].prerequisite_level = 2;
    expect_one(
        state,
        sk::DiagnosticKind156::PrerequisiteLevelInvalid,
        "swift_step", "stray prerequisite level healed");
    check(state.skills[2].prerequisite_level == 0,
          "stray prerequisite level cleared");
  }
  {
    sk::State156 state = base_state();
    state.loadouts.clear();
    state.skills[1].prerequisite_level = 6;
    expect_one(
        state,
        sk::DiagnosticKind156::PrerequisiteLevelInvalid,
        "flame_wave", "prerequisite level over cap healed");
    check(state.skills[1].prerequisite_level == 5,
          "prerequisite level clamped to cap");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].prerequisite_id = "flame_wave";
    state.skills[0].prerequisite_level = 1;
    const std::vector<sk::Diagnostic156> diagnostics =
        sk::diagnostics156(state);
    check(diagnostics.size() == 2 &&
              diag_of(diagnostics,
                      sk::DiagnosticKind156::
                          PrerequisiteCycle,
                      "ember_bolt") != nullptr &&
              diag_of(diagnostics,
                      sk::DiagnosticKind156::
                          PrerequisiteCycle,
                      "flame_wave") != nullptr,
          "prerequisite cycle named for both skills");
    heal_to_ok(state, "prerequisite cycle healed");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].point_budget = 0;
    expect_one(state,
               sk::DiagnosticKind156::InvalidLoadoutLimits,
               "build", "invalid point budget healed");
    check(state.loadouts[0].point_budget == 5,
          "point budget placeholder is the spend");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].character_level = 0;
    expect_one(state,
               sk::DiagnosticKind156::InvalidLoadoutLimits,
               "build", "invalid character level healed");
    check(state.loadouts[0].character_level == 5,
          "character level placeholder covers entries");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].slot_capacity = 0;
    expect_one(state,
               sk::DiagnosticKind156::InvalidLoadoutLimits,
               "build", "invalid slot capacity healed");
    check(state.loadouts[0].slot_capacity == 2,
          "slot capacity placeholder is entry count");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries.push_back(
        sk::make_entry156("ghost_skill", 1));
    expect_one(state,
               sk::DiagnosticKind156::UnknownLoadoutSkill,
               "build", "unknown loadout skill healed");
    check(state.loadouts[0].entries.size() == 2,
          "unknown entry removed");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries.push_back(
        sk::make_entry156("ember_bolt", 1));
    expect_one(state,
               sk::DiagnosticKind156::DuplicateLoadoutSkill,
               "build", "duplicate loadout skill healed");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries[0].level = 9;
    expect_one(state,
               sk::DiagnosticKind156::EntryLevelInvalid,
               "build", "entry level over cap healed");
    check(state.loadouts[0].entries[0].level == 5,
          "entry level clamped to cap");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries.push_back(
        sk::make_entry156("swift_step", 0));
    expect_one(state,
               sk::DiagnosticKind156::EntryLevelInvalid,
               "build", "zero entry level healed");
    check(state.loadouts[0].entries[2].level == 1,
          "zero entry level placeholder one");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries.erase(
        state.loadouts[0].entries.begin());
    expect_one(state,
               sk::DiagnosticKind156::PrerequisiteUnmet,
               "build", "prerequisite unmet healed by adding");
    check(state.loadouts[0].entries.size() == 2 &&
              state.loadouts[0].entries[1].skill_id ==
                  "ember_bolt" &&
              state.loadouts[0].entries[1].level == 2,
          "prerequisite entry added at required level");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries[0].level = 1;
    expect_one(state,
               sk::DiagnosticKind156::PrerequisiteUnmet,
               "build", "prerequisite unmet healed by raising");
    check(state.loadouts[0].entries[0].level == 2,
          "prerequisite entry raised to required level");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].entries.erase(
        state.loadouts[0].entries.begin());
    state.loadouts[0].point_budget = 3;
    expect_one(state,
               sk::DiagnosticKind156::PrerequisiteUnmet,
               "build",
               "prerequisite unmet healed by removal");
    check(state.loadouts[0].entries.empty(),
          "dependent removed when prerequisite no fit");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].character_level = 4;
    expect_one(state,
               sk::DiagnosticKind156::RequiredLevelUnmet,
               "build", "required level unmet healed");
    check(state.loadouts[0].character_level == 5,
          "character level raised to required");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].point_budget = 4;
    const std::vector<sk::Diagnostic156> diagnostics =
        sk::diagnostics156(state);
    check(diagnostics.size() == 1 &&
              contains(diagnostics[0].detail, "over_by=1"),
          "point budget overrun named with over-by");
    heal_to_ok(state, "point budget exceeded healed");
    check(state.loadouts[0].entries[0].level == 3 &&
              state.loadouts[0].entries[1].level == 1,
          "budget trim spares depended-on entry first");
  }
  {
    sk::State156 state = base_state();
    state.loadouts[0].slot_capacity = 1;
    expect_one(state,
               sk::DiagnosticKind156::LoadoutCapacityExceeded,
               "build", "loadout capacity exceeded healed");
    check(state.loadouts[0].slot_capacity == 2,
          "slot capacity raised disclosed");
  }
  {
    sk::State156 state = base_state();
    state.capacity = 2;
    expect_one(state,
               sk::DiagnosticKind156::CapacityExceeded,
               "table", "authored skill capacity healed");
    check(state.capacity == 3, "capacity raised to rows");
  }
  {
    sk::State156 state = base_state();
    state.max_entries_per_loadout = 1;
    expect_one(state,
               sk::DiagnosticKind156::CapacityExceeded,
               "build", "authored entry capacity healed");
  }
  {
    sk::State156 state = base_state();
    sk::Loadout156 second =
        sk::make_loadout156("second", "Second", 10, 6, 12);
    state.loadouts.push_back(second);
    state.max_loadouts = 1;
    expect_one(state,
               sk::DiagnosticKind156::CapacityExceeded,
               "loadouts", "authored loadout capacity healed");
  }
  // Withheld evaluation names the referenced
  // definition defect, not just entry defects.
  {
    sk::State156 state = base_state();
    state.skills[0].cooldown_ms = -1;
    const sk::LoadoutEvaluation156 evaluation =
        sk::evaluate_loadout156(state, "build");
    check(evaluation.withheld &&
              contains(evaluation.status, "InvalidCooldown"),
          "referenced invalid definition withholds total");
  }
  {
    sk::State156 state = base_state();
    state.skills[0].name.clear();
    const sk::LoadoutEvaluation156 evaluation =
        sk::evaluate_loadout156(state, "build");
    check(!evaluation.withheld &&
              evaluation.status == "ok",
          "empty name does not withhold total");
  }
}

void test_edits_and_refusals() {
  sk::State156 state = base_state();
  check(sk::add_skill156(
            &state,
            sk::make_skill156(
                "harbor_mend", "Harbor mend",
                sk::Category156::Support,
                "Mend a companion with steady hands.", 5,
                10000, 2500, sk::CostResource156::Mana, 25,
                3, 4, "", 0))
            .empty() &&
            state.skills.size() == 4,
        "add skill");
  check(sk::set_skill_name156(&state, "harbor_mend",
                              "Harbor mend II")
                .empty() &&
            sk::set_skill_category156(
                &state, "harbor_mend",
                sk::Category156::Defense)
                .empty() &&
            sk::set_skill_description156(
                &state, "harbor_mend", "Mend, revised.")
                .empty() &&
            sk::set_skill_max_level156(&state, "harbor_mend",
                                       6)
                .empty() &&
            sk::set_skill_cooldown156(&state, "harbor_mend",
                                      9000)
                .empty() &&
            sk::set_skill_cast_time156(&state, "harbor_mend",
                                       2000)
                .empty() &&
            sk::set_skill_cost156(&state, "harbor_mend",
                                  sk::CostResource156::Focus,
                                  12, 1)
                .empty() &&
            sk::set_skill_required_level156(
                &state, "harbor_mend", 3)
                .empty() &&
            sk::set_skill_prerequisite156(
                &state, "harbor_mend", "swift_step", 1)
                .empty(),
        "set skill fields");
  check(state.find_skill("harbor_mend")->max_level == 6 &&
            state.find_skill("harbor_mend")->cooldown_ms ==
                9000 &&
            state.find_skill("harbor_mend")->cost_resource ==
                sk::CostResource156::Focus &&
            state.find_skill("harbor_mend")
                    ->prerequisite_id == "swift_step",
        "skill fields stand");
  check(sk::rename_skill_id156(&state, "ember_bolt",
                               "ember_lance")
                .empty() &&
            state.find_skill("ember_lance") != nullptr &&
            state.find_skill("flame_wave")
                    ->prerequisite_id == "ember_lance" &&
            state.loadouts[0].entries[0].skill_id ==
                "ember_lance",
        "rename skill rewrites references");
  check(sk::rename_skill_id156(&state, "ember_lance",
                               "ember_bolt")
            .empty(),
        "rename skill back");
  check(sk::add_loadout156(
            &state,
            sk::make_loadout156("second", "Second", 10, 4, 10))
                .empty() &&
            sk::rename_loadout_id156(&state, "second",
                                     "reserve")
                .empty() &&
            sk::set_loadout_name156(&state, "reserve",
                                    "Reserve build")
                .empty() &&
            sk::set_loadout_limits156(&state, "reserve", 12,
                                      5, 14)
                .empty() &&
            sk::add_entry156(&state, "reserve", "swift_step",
                             2)
                .empty() &&
            sk::add_entry156(&state, "reserve",
                             "harbor_mend", 1)
                .empty() &&
            sk::set_entry_level156(&state, "reserve", 1, 3)
                .empty() &&
            sk::swap_entries156(&state, "reserve", 0, 1)
                .empty() &&
            state.loadouts[1].entries[0].skill_id ==
                "harbor_mend" &&
            sk::remove_entry156(&state, "reserve", 0)
                .empty() &&
            sk::remove_loadout156(&state, "reserve")
                .empty(),
        "loadout and entry edits");
  check(sk::set_capacity156(&state, 32).empty() &&
            sk::set_limits156(&state, 8, 32).empty() &&
            state.capacity == 32 && state.max_loadouts == 8,
        "set authored limits");
  check(sk::remove_skill156(&state, "harbor_mend").empty() &&
            state.skills.size() == 3,
        "remove unreferenced skill");

  // Refusals: named, byte-identical.
  expect_refusal(
      state, [&] { return sk::add_skill156(&state, ember()); },
      "DuplicateSkillId", "add duplicate skill refused");
  expect_refusal(
      state,
      [&] { return sk::remove_skill156(&state, "ember_bolt"); },
      "EditCreatesDiagnostic",
      "remove referenced skill refused");
  expect_refusal(
      state,
      [&] {
        return sk::rename_skill_id156(&state, "ember_bolt",
                                      "flame_wave");
      },
      "DuplicateSkillId", "rename onto existing refused");
  expect_refusal(
      state,
      [&] {
        return sk::rename_skill_id156(&state, "ghost",
                                      "new_id");
      },
      "SkillUnknown", "rename unknown skill refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_max_level156(&state,
                                          "ember_bolt", 2);
      },
      "EditCreatesDiagnostic",
      "level cap below carried entry refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_max_level156(&state,
                                          "ember_bolt", 0);
      },
      "InvalidMaxLevel", "zero level cap refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_cooldown156(&state,
                                         "ember_bolt", -1);
      },
      "InvalidCooldown", "negative cooldown refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_cast_time156(&state,
                                          "ember_bolt", -1);
      },
      "InvalidCastTime", "negative cast time refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_cost156(
            &state, "ember_bolt", sk::CostResource156::Mana,
            -1, 0);
      },
      "InvalidCost", "negative cost refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_cost156(
            &state, "ember_bolt", sk::CostResource156::None,
            5, 0);
      },
      "CostResourceMismatch", "cost on none refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_name156(&state, "ember_bolt",
                                     "");
      },
      "EmptySkillName", "blank skill name refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_description156(
            &state, "ember_bolt", " ");
      },
      "EmptyDescription", "blank description refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_required_level156(
            &state, "ember_bolt", 0);
      },
      "InvalidRequiredLevel", "zero required level refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_required_level156(
            &state, "flame_wave", 11);
      },
      "RequiredLevelUnmet",
      "required above character level refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_prerequisite156(
            &state, "swift_step", "ghost_skill", 1);
      },
      "UnknownPrerequisite", "unknown prerequisite refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_prerequisite156(
            &state, "swift_step", "swift_step", 1);
      },
      "SelfPrerequisite", "self prerequisite refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_prerequisite156(
            &state, "ember_bolt", "flame_wave", 1);
      },
      "PrerequisiteCycle", "prerequisite cycle refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_skill_prerequisite156(
            &state, "flame_wave", "ember_bolt", 6);
      },
      "PrerequisiteLevelInvalid",
      "prerequisite level over cap refused");
  expect_refusal(
      state,
      [&] {
        return sk::add_entry156(&state, "build",
                                "ember_bolt", 1);
      },
      "DuplicateLoadoutSkill", "duplicate entry refused");
  expect_refusal(
      state,
      [&] {
        return sk::add_entry156(&state, "build",
                                "ghost_skill", 1);
      },
      "SkillUnknown", "add unknown skill entry refused");
  expect_refusal(
      state,
      [&] {
        return sk::add_entry156(&state, "ghost_loadout",
                                "swift_step", 1);
      },
      "LoadoutUnknown", "add entry to unknown loadout");
  expect_refusal(
      state,
      [&] {
        return sk::add_entry156(&state, "build",
                                "swift_step", 0);
      },
      "EntryLevelInvalid", "zero entry level refused");
  expect_refusal(
      state,
      [&] {
        return sk::add_entry156(&state, "build",
                                "swift_step", 4);
      },
      "EntryLevelInvalid", "entry over cap refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_entry_level156(&state, "build", 0,
                                      1);
      },
      "PrerequisiteUnmet",
      "entry below prerequisite need refused");
  expect_refusal(
      state,
      [&] {
        return sk::remove_entry156(&state, "build", 0);
      },
      "PrerequisiteUnmet",
      "remove prerequisite entry refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_loadout_limits156(&state, "build",
                                         4, 6, 12);
      },
      "RequiredLevelUnmet",
      "character level below required refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_loadout_limits156(&state, "build",
                                         10, 6, 4);
      },
      "PointBudgetExceeded", "budget below spend refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_loadout_limits156(&state, "build",
                                         10, 1, 12);
      },
      "LoadoutCapacityExceeded",
      "slot capacity below entries refused");
  expect_refusal(
      state,
      [&] {
        return sk::set_loadout_limits156(&state, "build",
                                         0, 6, 12);
      },
      "InvalidLoadoutLimits", "zero loadout limits refused");
  expect_refusal(
      state, [&] { return sk::set_capacity156(&state, 2); },
      "CapacityExceeded", "capacity below rows refused");
  expect_refusal(
      state,
      [&] {
        return sk::add_loadout156(
            &state, sk::make_loadout156("build", "Build", 10,
                                        6, 12));
      },
      "DuplicateLoadoutId", "duplicate loadout refused");
  {
    // Budget and slot capacity through add_entry.
    sk::State156 tight = base_state();
    tight.loadouts[0].point_budget = 5;
    expect_refusal(
        tight,
        [&] {
          return sk::add_entry156(&tight, "build",
                                  "swift_step", 1);
        },
        "PointBudgetExceeded", "add entry over budget");
    sk::State156 full = base_state();
    full.loadouts[0].slot_capacity = 2;
    expect_refusal(
        full,
        [&] {
          return sk::add_entry156(&full, "build",
                                  "swift_step", 1);
        },
        "LoadoutCapacityExceeded", "add entry over slots");
    sk::State156 empty_build = base_state();
    empty_build.loadouts[0].entries.clear();
    expect_refusal(
        empty_build,
        [&] {
          return sk::add_entry156(&empty_build, "build",
                                  "flame_wave", 1);
        },
        "PrerequisiteUnmet",
        "add entry without prerequisite refused");
  }
  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  {
    sk::State156 broken = sk::make_demo_state156();
    check(sk::set_skill_name156(&broken, "harbor_mend",
                                "Harbor mend II")
                  .empty() &&
              sk::diagnostic_count156(broken) == 5,
          "unrelated edit stands over diagnostics");
    check(sk::heal_first156(&broken, nullptr).empty() &&
              sk::diagnostic_count156(broken) == 4,
          "heal stands over diagnostics");
  }
  // Load demo / clear / null targets.
  {
    sk::State156 demo;
    check(sk::load_demo156(&demo).empty() &&
              demo.skills.size() == 5 &&
              sk::clear156(&demo).empty() &&
              demo.skills.empty() && demo.loadouts.empty() &&
              sk::diagnostic_count156(demo) == 0,
          "load demo and clear");
  }
  check(contains(sk::add_skill156(nullptr, ember()),
                 "NullTarget") &&
            contains(sk::remove_skill156(nullptr, "x"),
                     "NullTarget") &&
            contains(sk::add_entry156(nullptr, "a", "b", 1),
                     "NullTarget") &&
            contains(sk::heal_first156(nullptr, nullptr),
                     "NullTarget") &&
            contains(sk::load_demo156(nullptr),
                     "NullTarget") &&
            contains(sk::clear156(nullptr), "NullTarget"),
        "null edit targets refused by name");
  // Structural refusals are named too.
  {
    sk::State156 bad = base_state();
    bad.authored_only = false;
    check(contains(sk::validate_state156(bad),
                   "AuthoredOnlyRequired"),
          "authored-only structural refusal");
    bad = base_state();
    bad.skills[0].id = "Ember";
    check(contains(sk::validate_state156(bad),
                   "SkillIdInvalid"),
          "invalid skill id structural refusal");
    bad = base_state();
    bad.skills[0].cooldown_ms = sk::kMaxTimeMs156 + 1;
    check(contains(sk::validate_state156(bad),
                   "CooldownInvalid"),
          "cooldown range structural refusal");
  }
}

void test_serialization() {
  const sk::State156 demo = sk::make_demo_state156();
  const std::string text = sk::serialize156(demo);
  sk::State156 restored;
  check(sk::deserialize156(text, &restored).empty() &&
            restored == demo &&
            sk::serialize156(restored) == text &&
            sk::diagnostic_count156(restored) == 5,
        "demo round-trip exact, diagnostics kept");
  const sk::State156 base = base_state();
  sk::State156 base_restored;
  check(sk::deserialize156(sk::serialize156(base),
                           &base_restored)
                .empty() &&
            base_restored == base,
        "clean base round-trip exact");
  {
    sk::State156 escaped = base_state();
    escaped.skills[0].name = "Ember 100% bolt!";
    escaped.skills[0].description =
        "Costs 18 mana; see notes (draft).";
    sk::State156 round;
    check(sk::deserialize156(sk::serialize156(escaped),
                             &round)
                  .empty() &&
              round == escaped &&
              round.skills[0].name == "Ember 100% bolt!",
          "escaped text round-trip exact");
  }
  const auto mutated = [&text](const char* from,
                               const char* to) {
    std::string copy = text;
    const std::size_t at = copy.find(from);
    check(at != std::string::npos, "mutation anchor found");
    if (at != std::string::npos)
      copy.replace(at, std::strlen(from), to);
    return copy;
  };
  const auto expect_malformed = [](const std::string& bad,
                                   const char* needle,
                                   const char* what) {
    sk::State156 target = base_state();
    const std::string before = sk::serialize156(target);
    const std::string error =
        sk::deserialize156(bad, &target);
    check(!error.empty() && contains(error, needle), what);
    check(sk::serialize156(target) == before,
          "malformed target byte-identical");
  };
  expect_malformed(mutated("weftforge-skill156 1",
                           "weftforge-skill156 2"),
                   "Malformed", "bad header refused");
  expect_malformed(mutated("authored_only=1",
                           "authored_only=0"),
                   "AuthoredOnlyRequired",
                   "authored-only zero refused");
  expect_malformed(mutated("capacity=64", "capacity=064"),
                   "Malformed", "non-canonical capacity");
  expect_malformed(mutated("capacity=64", "capacity=999"),
                   "Malformed", "capacity range refused");
  expect_malformed(mutated("skills count=5",
                           "skills count=05"),
                   "Malformed", "non-canonical skill count");
  expect_malformed(mutated("skills count=5",
                           "skills count=999"),
                   "Malformed", "skill count range refused");
  expect_malformed(mutated("category=offense",
                           "category=arcane"),
                   "Malformed", "bad category refused");
  expect_malformed(mutated("cost_resource=mana",
                           "cost_resource=rage"),
                   "Malformed", "bad cost resource refused");
  expect_malformed(mutated("max_level=5", "max_level=05"),
                   "Malformed", "non-canonical max level");
  expect_malformed(mutated("cooldown_ms=6000",
                           "cooldown_ms=60x00"),
                   "Malformed", "bad cooldown refused");
  expect_malformed(mutated("cast_time_ms=1200",
                           "cast_time_ms=-0"),
                   "Malformed", "negative zero cast refused");
  expect_malformed(mutated("cost_amount=18",
                           "cost_amount=018"),
                   "Malformed", "non-canonical cost refused");
  expect_malformed(mutated("required_level=1",
                           "required_level=999999"),
                   "Malformed", "required range refused");
  expect_malformed(mutated("prerequisite=ember_bolt",
                           "prerequisite=Ember_bolt"),
                   "PrerequisiteIdInvalid",
                   "invalid prerequisite id refused");
  expect_malformed(mutated("name=Ember%20bolt",
                           "name=Ember bolt"),
                   "Malformed", "unescaped space refused");
  expect_malformed(mutated("name=Ember%20bolt",
                           "name=Ember%2fbolt"),
                   "Malformed", "lowercase escape refused");
  expect_malformed(mutated("id=ember_bolt", "id=Ember_bolt"),
                   "SkillIdInvalid", "invalid skill id");
  expect_malformed(mutated("character_level=10",
                           "character_level=010"),
                   "Malformed", "non-canonical character");
  expect_malformed(mutated("slot_capacity=6",
                           "slot_capacity=999"),
                   "Malformed", "slot capacity range refused");
  expect_malformed(mutated("point_budget=12",
                           "point_budget=12x"),
                   "Malformed", "bad point budget refused");
  expect_malformed(mutated("entries=4", "entries=04"),
                   "Malformed", "non-canonical entries count");
  expect_malformed(mutated("entry skill=ember_bolt level=3",
                           "entry skill=ember_bolt level=03"),
                   "Malformed", "non-canonical entry level");
  expect_malformed(mutated("entry skill=ember_bolt level=3",
                           "entry skill=ember_bolt"),
                   "Malformed", "entry shape refused");
  expect_malformed(text.substr(0, text.size() - 4),
                   "Malformed", "missing end refused");
  expect_malformed(text + "extra\n", "Malformed",
                   "trailing text refused");
  check(contains(sk::deserialize156(text, nullptr),
                 "NullTarget"),
        "null deserialize target refused");
}
// Headless frame evidence: the real draw_quest
// with the quest153, dialogue154, inventory155
// and skill156 sections inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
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

q64::QuestPanel sample_panel() {
  q64::QuestPanel panel;
  q64::Quest quest;
  quest.id = "harbor_intro";
  quest.title = "Harbor intro";
  q64::Objective objective;
  objective.id = "stack_crates";
  objective.type = q64::ObjectiveType::Collect;
  objective.target_id = "harbor_crate";
  objective.required_count = 5;
  quest.objectives.push_back(objective);
  q64::Reward reward;
  reward.kind = q64::RewardKind::Xp;
  reward.amount = 100;
  quest.rewards.push_back(reward);
  check(q64::add_quest(&panel, quest).empty(),
        "frame quest64 add quest");
  q64::DialogueTree tree;
  tree.id = "keeper_talk";
  tree.quest_id = "harbor_intro";
  tree.start_node_id = "start";
  q64::DialogueNode start;
  start.id = "start";
  start.speaker = "Keeper";
  start.text = "Stack the crates, then we talk.";
  q64::DialogueChoice choice;
  choice.id = "continue";
  choice.text = "Continue";
  choice.next_node_id = "end";
  start.choices.push_back(choice);
  q64::DialogueNode end;
  end.id = "end";
  end.speaker = "Keeper";
  end.text = "Good work.";
  end.is_terminal = true;
  tree.nodes.push_back(start);
  tree.nodes.push_back(end);
  check(q64::add_dialogue(&panel, tree).empty(),
        "frame quest64 add dialogue");
  check(q64::validate_panel(panel).empty(),
        "frame quest64 panel validates");
  return panel;
}

struct Frame156 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame156(Frame156& frame, UiContext& ui, int width,
                     int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_quest("Quest / Dialogue###quest",
                                 &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "quest panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 3850;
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

  Frame156 frame;
  frame.panel = sample_panel();
  frame.state.selected_dialogue = "keeper_talk";
  q153::State153& chain = frame.state.quest153;
  check(q153::load_demo153(&chain).empty(),
        "frame load quest153 demo");
  d154::State154& dialogue = frame.state.dialogue154;
  check(d154::load_demo154(&dialogue).empty(),
        "frame load dialogue154 demo");
  inv::State155& inventory = frame.state.inventory155;
  check(inv::load_demo155(&inventory).empty(),
        "frame load inventory155 demo");
  sk::State156& skill = frame.state.skill156;
  check(sk::load_demo156(&skill).empty(),
        "frame load authored demo");
  skill.last_status =
      "loaded authored demo (5 skill definitions, 3 "
      "loadout rows, 2 distinct, 5 named diagnostics; "
      "authored data only, nothing is cast)";
  skill.last_error =
      "Skill156PrerequisiteUnmet:subject=tide_build:"
      "field=skill:flame_wave:prerequisite=ember_bolt:"
      "required_level=2:held_level=0";
  render_frame156(frame, ui, width, height);
  const sk::Probe156& probe = frame.result.skill156_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            frame.result.quest153_probe.diagnostic_count ==
                5 &&
            frame.result.dialogue154_probe.diagnostic_count ==
                5 &&
            frame.result.inventory155_probe
                    .diagnostic_count == 5 &&
            probe.skill_count == 5 &&
            probe.loadout_count == 3 &&
            probe.entry_count == 7 &&
            probe.points_spent == 20 &&
            probe.total_cost == 131 &&
            probe.diagnostic_count == 5 &&
            probe.skill_rows.size() == 5 &&
            probe.entry_rows.size() == 11 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "skill section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "runtime_casting=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("skill156_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(sk::heal_first156(&skill, nullptr).empty(),
          "frame heal step");
  skill.last_error.clear();
  skill.last_status =
      "all diagnostics healed (prerequisite entry "
      "added, character level raised, unknown entry "
      "removed, over-cap entry clamped, duplicate "
      "dropped; runtime casting NOT_DONE)";
  render_frame156(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.loadout_count == 2 &&
            probe.entry_count == 7 &&
            probe.points_spent == 15 &&
            probe.total_cost == 151 &&
            probe.summary.status == "ok" &&
            probe.entry_rows.size() == 7 &&
            probe.entry_rows[0].skill_id == "ember_bolt" &&
            probe.entry_rows[0].status == "ok" &&
            probe.skill_rows[1].carried_entries == 2,
        "healed skill stands in frame, rows read");
  (void)capture("skill156_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  sk::SectionResult156 null_section =
      sk::render_section156(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "skill section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance156-20261227";
  test_verdict_and_demo();
  test_legitimacy();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor156 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
