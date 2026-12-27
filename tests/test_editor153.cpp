// One-hundred-fifty-third cut B group: editor
// quest / objective system upgrade data layer
// (editor_quest153.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - quest definitions (id, name, description,
//     reward points, authored accepted / failed
//     flags), objective conditions (count,
//     threshold, boolean, reach; required or
//     optional), the prerequisite quest chain and
//     the derived state machine (locked /
//     available / active / completed / failed) with
//     progress as a pure function, withheld by
//     name instead of 0 or 100 percent;
//   - named diagnostics (duplicate quest id,
//     dangling / self / cyclic / duplicate
//     prerequisite, empty objectives, duplicate
//     objective id or condition, empty quest text,
//     empty objective label, missing objective
//     target, invalid threshold / progress /
//     reward, state conflicts, chain depth,
//     capacity) healed one at a time, strictly
//     reducing, until summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the chain section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: quest execution NOT_DONE, reward
// grant NOT_DONE, persistence NOT_DONE; real
// window / real click / GPU NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor153.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance153-20261227).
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
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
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

namespace q = wf::editor::quest153;
namespace q64 = wf::editor::quest64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const q::Diagnostic153* diag_of(
    const std::vector<q::Diagnostic153>& diagnostics,
    q::DiagnosticKind153 kind, const char* subject) {
  for (const q::Diagnostic153& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

q::Quest153 healthy(const char* id) {
  q::Quest153 quest =
      q::make_quest153(id, id, "Authored quest.", 10);
  quest.objectives.push_back(q::make_objective153(
      "objective_1", q::ObjectiveKind153::Boolean,
      "objective_done", "Complete the objective", 1, 0,
      false, false));
  return quest;
}

// A refusal must be named and leave the state
// byte-identical (serialize153).
template <typename Fn>
void expect_refusal(q::State153& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = q::serialize153(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(q::serialize153(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(q::State153& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (q::diagnostic_count153(state) == 0) break;
    const std::size_t before = q::diagnostic_count153(state);
    check(q::heal_first153(&state, nullptr).empty(), what);
    check(q::diagnostic_count153(state) < before,
          "heal strictly reduces");
  }
  check(q::diagnostic_count153(state) == 0 &&
            q::summary153(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!q::kRealWindowVerified &&
            !q::kRealClickVerified && !q::kGpuVerified &&
            !q::kRegisteredAsPanel &&
            q::kEmbeddedInQuestPanel &&
            q::kEditorAppMounted &&
            !q::kQuestExecutionDone &&
            !q::kRewardGrantDone && !q::kPersistenceDone &&
            q::kAuthoredQuestsOnly &&
            q::kAppPanelCount153 == 68 &&
            q::kI18nEntryCount153 == 114 &&
            q::kCjkMergeCount153 == 359 &&
            !q::kA3Authorized && !q::kBeyondUeClaimed,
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
  check(contains(q::claim_quest_execution153(),
                 "QuestExecutionNotDone") &&
            contains(q::claim_reward_grant153(),
                     "RewardGrantNotDone") &&
            contains(q::claim_persistence153(),
                     "PersistenceNotDone") &&
            contains(q::claim_real_window153(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const q::State153 empty = q::make_default_state153();
  check(empty.quests.empty() &&
            q::validate_state153(empty).empty() &&
            q::diagnostics153(empty).empty() &&
            q::summary153(empty).status == "ok" &&
            q::summary153(empty).distinct_count == 0,
        "empty quest table validates, summary ok");
  const q::Evaluation153 unknown =
      q::evaluate_quest153(empty, "ghost_quest");
  check(!unknown.known && unknown.progress_withheld &&
            unknown.progress_bp == -1 &&
            contains(unknown.status, "UnknownQuest"),
        "unknown quest withheld by name");

  q::State153 demo = q::make_demo_state153();
  check(q::validate_state153(demo).empty(),
        "demo validates structurally (diagnostics only)");
  const q::Summary153 summary = q::summary153(demo);
  check(summary.quest_count == 11 &&
            summary.distinct_count == 10 &&
            summary.locked_count == 4 &&
            summary.available_count == 2 &&
            summary.active_count == 2 &&
            summary.completed_count == 1 &&
            summary.failed_count == 1 &&
            summary.withheld_count == 6 &&
            summary.diagnostic_count == 5 &&
            summary.max_chain_depth == 2 &&
            summary.completed_reward_points == 100 &&
            summary.status == "diagnostics",
        "demo summary counts");
  const std::vector<q::Diagnostic153> diagnostics =
      q::diagnostics153(demo);
  check(diag_of(diagnostics,
                q::DiagnosticKind153::DanglingPrerequisite,
                "broken_ref") != nullptr &&
            diag_of(diagnostics,
                    q::DiagnosticKind153::CyclicPrerequisite,
                    "loop_a") != nullptr &&
            diag_of(diagnostics,
                    q::DiagnosticKind153::EmptyObjectives,
                    "empty_quest") != nullptr &&
            diag_of(diagnostics,
                    q::DiagnosticKind153::InvalidThreshold,
                    "bad_threshold") != nullptr &&
            diag_of(diagnostics,
                    q::DiagnosticKind153::DuplicateQuestId,
                    "harbor_intro") != nullptr,
        "demo five named diagnostics");

  const q::Evaluation153 intro =
      q::evaluate_quest153(demo, "harbor_intro");
  check(intro.state == q::QuestState153::Completed &&
            intro.progress_withheld &&
            contains(intro.status, "DuplicateQuestId") &&
            intro.objectives_done == 2 &&
            intro.objectives_total == 2 &&
            intro.chain_depth == 0,
        "intro completed, progress withheld by duplicate");
  const q::Evaluation153 supplies =
      q::evaluate_quest153(demo, "harbor_supplies");
  check(supplies.state == q::QuestState153::Active &&
            !supplies.progress_withheld &&
            supplies.progress_bp == 6500 &&
            supplies.objectives_done == 0 &&
            supplies.objectives_total == 2 &&
            supplies.optional_total == 1 &&
            supplies.optional_done == 0 &&
            supplies.chain_depth == 1 &&
            supplies.blocking_prerequisites.empty(),
        "supplies active at 65.00 percent, optional ignored");
  const q::Evaluation153 finale =
      q::evaluate_quest153(demo, "harbor_finale");
  check(finale.state == q::QuestState153::Locked &&
            !finale.progress_withheld &&
            finale.progress_bp == 0 &&
            finale.chain_depth == 2 &&
            finale.blocking_prerequisites.size() == 1 &&
            finale.blocking_prerequisites[0] ==
                "harbor_supplies",
        "finale locked behind supplies, depth two");
  check(q::evaluate_quest153(demo, "meadow_errand").state ==
                q::QuestState153::Available &&
            q::evaluate_quest153(demo, "storm_watch").state ==
                q::QuestState153::Failed &&
            q::evaluate_quest153(demo, "storm_watch")
                    .progress_bp == 3333,
        "errand available, storm failed at 33.33 percent");
  check(contains(q::evaluate_quest153(demo, "broken_ref")
                     .status,
                 "DanglingPrerequisite") &&
            contains(q::evaluate_quest153(demo, "loop_b")
                         .status,
                     "CyclicPrerequisite") &&
            contains(q::evaluate_quest153(demo, "empty_quest")
                         .status,
                     "EmptyObjectives") &&
            contains(
                q::evaluate_quest153(demo, "bad_threshold")
                    .status,
                "InvalidThreshold"),
        "broken quests withheld by diagnostic name");

  // Heal one at a time: 5-4-3-2-1-0, summary ok.
  for (std::size_t expected = 5; expected > 0; --expected) {
    check(q::diagnostic_count153(demo) == expected,
          "demo heal sequence count");
    std::string healed;
    check(q::heal_first153(&demo, &healed).empty() &&
              !healed.empty(),
          "demo heal step");
  }
  const q::Summary153 healed = q::summary153(demo);
  check(healed.quest_count == 10 &&
            healed.distinct_count == 10 &&
            healed.locked_count == 1 &&
            healed.available_count == 5 &&
            healed.active_count == 2 &&
            healed.completed_count == 1 &&
            healed.failed_count == 1 &&
            healed.withheld_count == 0 &&
            healed.diagnostic_count == 0 &&
            healed.status == "ok",
        "healed demo summary ok");
  check(q::evaluate_quest153(demo, "harbor_intro")
                .progress_bp == 10000 &&
            q::evaluate_quest153(demo, "empty_quest").state ==
                q::QuestState153::Available &&
            q::evaluate_quest153(demo, "bad_threshold")
                    .progress_bp == 0,
        "healed intro reads 100 percent, placeholders stand");
  expect_refusal(
      demo,
      [&] { return q::heal_first153(&demo, nullptr); },
      "NoDiagnostic", "heal with no diagnostic refused");
}

void test_state_machine() {
  q::State153 state;
  q::Quest153 first = healthy("first_quest");
  first.objectives[0] = q::make_objective153(
      "collect_tokens", q::ObjectiveKind153::Count,
      "token", "Collect tokens", 4, 1, false, false);
  first.objectives.push_back(q::make_objective153(
      "bonus_flag", q::ObjectiveKind153::Boolean,
      "bonus_done", "Bonus (optional)", 1, 0, false, true));
  q::Quest153 second = healthy("second_quest");
  second.prerequisites.push_back("first_quest");
  second.objectives[0] = q::make_objective153(
      "reach_peak", q::ObjectiveKind153::Reach, "peak",
      "Reach the peak", 1, 0, false, false);
  check(q::add_quest153(&state, first).empty() &&
            q::add_quest153(&state, second).empty(),
        "chain quests added");
  check(q::evaluate_quest153(state, "first_quest").state ==
                q::QuestState153::Available &&
            q::evaluate_quest153(state, "first_quest")
                    .progress_bp == 2500 &&
            q::evaluate_quest153(state, "second_quest")
                    .state == q::QuestState153::Locked,
        "available then locked behind it");
  check(q::set_accepted153(&state, "first_quest", true)
            .empty(),
        "accept available quest");
  check(q::evaluate_quest153(state, "first_quest").state ==
            q::QuestState153::Active,
        "accepted reads active");
  check(q::set_objective_progress153(
            &state, "first_quest", "collect_tokens", 4, false)
            .empty(),
        "count progress to target");
  check(q::evaluate_quest153(state, "first_quest").state ==
                q::QuestState153::Completed &&
            q::evaluate_quest153(state, "first_quest")
                    .progress_bp == 10000 &&
            q::evaluate_quest153(state, "second_quest")
                    .state == q::QuestState153::Available,
        "completed unlocks the chain, optional not gating");
  check(q::set_accepted153(&state, "second_quest", true)
                .empty() &&
            q::set_failed153(&state, "second_quest", true)
                .empty(),
        "accept then fail second quest");
  check(q::evaluate_quest153(state, "second_quest").state ==
            q::QuestState153::Failed,
        "failed state derived");
  // Threshold condition fraction and completion.
  q::Quest153 threshold = healthy("threshold_quest");
  threshold.accepted = true;
  threshold.objectives[0] = q::make_objective153(
      "earn_trust", q::ObjectiveKind153::Threshold,
      "trust", "Earn trust", 80, 20, false, false);
  check(q::add_quest153(&state, threshold).empty() &&
            q::evaluate_quest153(state, "threshold_quest")
                    .progress_bp == 2500,
        "threshold progress quarter");
  check(q::set_objective_progress153(
            &state, "threshold_quest", "earn_trust", 90,
            false)
            .empty() &&
            q::evaluate_quest153(state, "threshold_quest")
                    .state == q::QuestState153::Completed &&
            q::evaluate_quest153(state, "threshold_quest")
                    .progress_bp == 10000,
        "threshold over target clamps to completed");
}

void expect_diag(q::State153 state,
                 q::DiagnosticKind153 kind,
                 const char* subject, const char* what) {
  check(q::validate_state153(state).empty(), what);
  check(diag_of(q::diagnostics153(state), kind, subject) !=
            nullptr,
        what);
  heal_to_ok(state, what);
}

void test_diagnostic_kinds() {
  {
    q::State153 state;
    state.quests.push_back(healthy("dup_quest"));
    state.quests.push_back(healthy("dup_quest"));
    expect_diag(state, q::DiagnosticKind153::DuplicateQuestId,
                "dup_quest", "duplicate quest id heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("dangling_quest");
    quest.prerequisites.push_back("ghost_quest");
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::DanglingPrerequisite,
                "dangling_quest", "dangling prerequisite heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("self_quest");
    quest.prerequisites.push_back("self_quest");
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::SelfPrerequisite,
                "self_quest", "self prerequisite heals");
  }
  {
    q::State153 state;
    q::Quest153 a = healthy("cycle_a");
    a.prerequisites.push_back("cycle_b");
    q::Quest153 b = healthy("cycle_b");
    b.prerequisites.push_back("cycle_c");
    q::Quest153 c = healthy("cycle_c");
    c.prerequisites.push_back("cycle_a");
    state.quests.push_back(a);
    state.quests.push_back(b);
    state.quests.push_back(c);
    check(q::diagnostic_count153(state) == 1,
          "three-cycle is one diagnostic");
    expect_diag(state,
                q::DiagnosticKind153::CyclicPrerequisite,
                "cycle_a", "cyclic prerequisite heals");
  }
  {
    q::State153 state;
    state.quests.push_back(healthy("base_quest"));
    q::Quest153 quest = healthy("dup_prereq_quest");
    quest.prerequisites.push_back("base_quest");
    quest.prerequisites.push_back("base_quest");
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::DuplicatePrerequisite,
                "dup_prereq_quest",
                "duplicate prerequisite heals");
  }
  {
    q::State153 state;
    q::Quest153 quest =
        q::make_quest153("empty_quest", "Empty", "None.", 0);
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::EmptyObjectives,
                "empty_quest", "empty objectives heal");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("optional_quest");
    quest.objectives[0].optional = true;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::EmptyObjectives,
                "optional_quest",
                "all-optional objectives heal");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("dup_objective_quest");
    q::Objective153 extra = quest.objectives[0];
    extra.target_id = "other_done";
    quest.objectives.push_back(extra);
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::DuplicateObjectiveId,
                "dup_objective_quest",
                "duplicate objective id heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("dup_condition_quest");
    q::Objective153 extra = quest.objectives[0];
    extra.id = "objective_2";
    quest.objectives.push_back(extra);
    state.quests.push_back(quest);
    expect_diag(
        state,
        q::DiagnosticKind153::DuplicateObjectiveCondition,
        "dup_condition_quest",
        "duplicate objective condition heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("blank_name_quest");
    quest.name = "  ";
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::EmptyQuestText,
                "blank_name_quest", "empty quest name heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("blank_desc_quest");
    quest.description.clear();
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::EmptyQuestText,
                "blank_desc_quest",
                "empty quest description heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("blank_label_quest");
    quest.objectives[0].label.clear();
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::EmptyObjectiveLabel,
                "blank_label_quest",
                "empty objective label heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("no_target_quest");
    quest.objectives[0].target_id.clear();
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::MissingObjectiveTarget,
                "no_target_quest",
                "missing objective target heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("bad_count_quest");
    quest.objectives[0].kind = q::ObjectiveKind153::Count;
    quest.objectives[0].target_value = 0;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::InvalidThreshold,
                "bad_count_quest",
                "zero count threshold heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("bad_bool_quest");
    quest.objectives[0].target_value = 2;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::InvalidThreshold,
                "bad_bool_quest",
                "boolean target above one heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("bad_progress_quest");
    quest.objectives[0].kind = q::ObjectiveKind153::Count;
    quest.objectives[0].target_value = 3;
    quest.objectives[0].current_value = -2;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::InvalidProgress,
                "bad_progress_quest",
                "negative progress heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("bool_progress_quest");
    quest.objectives[0].current_value = 5;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::InvalidProgress,
                "bool_progress_quest",
                "boolean current value heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("bad_reward_quest");
    quest.reward_points = -50;
    state.quests.push_back(quest);
    expect_diag(state,
                q::DiagnosticKind153::InvalidRewardPoints,
                "bad_reward_quest", "invalid reward heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("failed_early_quest");
    quest.failed = true;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::StateConflict,
                "failed_early_quest",
                "failed before accepted heals");
  }
  {
    q::State153 state;
    q::Quest153 quest = healthy("failed_done_quest");
    quest.accepted = true;
    quest.failed = true;
    quest.objectives[0].flag = true;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::StateConflict,
                "failed_done_quest",
                "failed but complete heals");
  }
  {
    q::State153 state;
    state.quests.push_back(healthy("gate_quest"));
    q::Quest153 quest = healthy("early_quest");
    quest.prerequisites.push_back("gate_quest");
    quest.accepted = true;
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::StateConflict,
                "early_quest",
                "accepted before prerequisite heals");
  }
  {
    q::State153 state;
    state.max_chain_depth = 1;
    state.quests.push_back(healthy("depth_a"));
    q::Quest153 b = healthy("depth_b");
    b.prerequisites.push_back("depth_a");
    q::Quest153 c = healthy("depth_c");
    c.prerequisites.push_back("depth_b");
    state.quests.push_back(b);
    state.quests.push_back(c);
    expect_diag(state,
                q::DiagnosticKind153::ChainDepthExceeded,
                "depth_c", "chain depth exceeded heals");
  }
  {
    q::State153 state;
    state.capacity = 1;
    state.quests.push_back(healthy("capacity_a"));
    state.quests.push_back(healthy("capacity_b"));
    expect_diag(state, q::DiagnosticKind153::CapacityExceeded,
                "table", "table capacity exceeded heals");
  }
  {
    q::State153 state;
    state.max_objectives_per_quest = 1;
    q::Quest153 quest = healthy("many_objectives_quest");
    q::Objective153 extra = quest.objectives[0];
    extra.id = "objective_2";
    extra.target_id = "other_done";
    quest.objectives.push_back(extra);
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::CapacityExceeded,
                "many_objectives_quest",
                "objective capacity exceeded heals");
  }
  {
    q::State153 state;
    state.max_prerequisites_per_quest = 1;
    state.quests.push_back(healthy("prereq_a"));
    state.quests.push_back(healthy("prereq_b"));
    q::Quest153 quest = healthy("many_prereqs_quest");
    quest.prerequisites.push_back("prereq_a");
    quest.prerequisites.push_back("prereq_b");
    state.quests.push_back(quest);
    expect_diag(state, q::DiagnosticKind153::CapacityExceeded,
                "many_prereqs_quest",
                "prerequisite capacity exceeded heals");
  }
}

void test_edits_and_refusals() {
  q::State153 state = q::make_demo_state153();
  // Pre-existing diagnostics never block an
  // unrelated clean edit.
  check(q::set_quest_name153(&state, "meadow_errand",
                             "Meadow errand renamed")
            .empty(),
        "clean edit stands beside diagnostics");
  expect_refusal(
      state,
      [&] {
        return q::add_quest153(&state,
                               healthy("meadow_errand"));
      },
      "DuplicateQuestId", "add duplicate quest refused");
  expect_refusal(
      state,
      [&] {
        q::Quest153 quest = healthy("new_quest");
        quest.prerequisites.push_back("ghost_quest");
        return q::add_quest153(&state, quest);
      },
      "DanglingPrerequisite",
      "add dangling quest refused");
  expect_refusal(
      state,
      [&] {
        return q::add_quest153(
            &state,
            q::make_quest153("bare_quest", "Bare", "None.",
                             0));
      },
      "EmptyObjectives", "add empty quest refused");
  expect_refusal(
      state,
      [&] {
        return q::remove_quest153(&state, "harbor_supplies");
      },
      "DanglingPrerequisite",
      "remove quest with dependent refused");
  expect_refusal(
      state,
      [&] {
        return q::rename_quest_id153(&state, "meadow_errand",
                                     "storm_watch");
      },
      "DuplicateQuestId", "rename onto existing refused");
  expect_refusal(
      state,
      [&] {
        return q::set_quest_name153(&state, "meadow_errand",
                                    " ");
      },
      "EmptyQuestText", "blank quest name refused");
  expect_refusal(
      state,
      [&] {
        return q::set_reward_points153(&state,
                                       "meadow_errand", -1);
      },
      "InvalidRewardPoints", "negative reward refused");
  expect_refusal(
      state,
      [&] {
        return q::set_accepted153(&state, "harbor_finale",
                                  true);
      },
      "StateConflict", "accept locked quest refused");
  expect_refusal(
      state,
      [&] {
        return q::set_failed153(&state, "meadow_errand",
                                true);
      },
      "StateConflict", "fail unaccepted quest refused");
  expect_refusal(
      state,
      [&] {
        return q::set_accepted153(&state, "storm_watch",
                                  false);
      },
      "StateConflict", "unaccept failed quest refused");
  expect_refusal(
      state,
      [&] {
        return q::add_objective153(
            &state, "meadow_errand",
            q::make_objective153(
                "reach_gate", q::ObjectiveKind153::Boolean,
                "other_done", "Duplicate id", 1, 0, false,
                false));
      },
      "DuplicateObjectiveId",
      "add duplicate objective refused");
  expect_refusal(
      state,
      [&] {
        return q::remove_objective153(&state,
                                      "meadow_errand",
                                      "reach_gate");
      },
      "EmptyObjectives",
      "remove last required objective refused");
  expect_refusal(
      state,
      [&] {
        return q::set_objective_progress153(
            &state, "harbor_supplies", "load_barrels", -1,
            false);
      },
      "InvalidProgress", "negative progress edit refused");
  expect_refusal(
      state,
      [&] {
        return q::set_objective_target153(
            &state, "harbor_supplies", "load_barrels", "", 6);
      },
      "MissingObjectiveTarget",
      "blank objective target refused");
  expect_refusal(
      state,
      [&] {
        return q::set_objective_target153(
            &state, "harbor_supplies", "load_barrels",
            "supply_barrel", 0);
      },
      "InvalidThreshold", "zero threshold edit refused");
  expect_refusal(
      state,
      [&] {
        return q::add_prerequisite153(&state,
                                      "meadow_errand",
                                      "ghost_quest");
      },
      "DanglingPrerequisite",
      "add dangling prerequisite refused");
  expect_refusal(
      state,
      [&] {
        return q::add_prerequisite153(&state,
                                      "meadow_errand",
                                      "meadow_errand");
      },
      "SelfPrerequisite", "add self prerequisite refused");
  expect_refusal(
      state,
      [&] {
        return q::add_prerequisite153(&state, "harbor_intro",
                                      "harbor_finale");
      },
      "EditCreatesDiagnostic",
      "add cycle-closing prerequisite refused");
  expect_refusal(
      state,
      [&] {
        return q::remove_prerequisite153(&state,
                                         "meadow_errand",
                                         "harbor_intro");
      },
      "PrerequisiteUnknown",
      "remove unknown prerequisite refused");
  expect_refusal(
      state, [&] { return q::set_capacity153(&state, 4); },
      "CapacityExceeded", "shrink capacity refused");
  expect_refusal(
      state,
      [&] { return q::set_limits153(&state, 16, 8, 1); },
      "ChainDepthExceeded", "shrink chain depth refused");
  expect_refusal(
      state,
      [&] {
        return q::set_quest_name153(&state, "ghost_quest",
                                    "Ghost");
      },
      "QuestUnknown", "edit unknown quest refused");
  expect_refusal(
      state,
      [&] {
        return q::set_objective_progress153(
            &state, "meadow_errand", "ghost_objective", 0,
            true);
      },
      "ObjectiveUnknown", "edit unknown objective refused");
  check(contains(q::add_quest153(nullptr, healthy("x_quest")),
                 "NullTarget") &&
            contains(q::load_demo153(nullptr), "NullTarget") &&
            contains(q::clear153(nullptr), "NullTarget") &&
            contains(q::heal_first153(nullptr, nullptr),
                     "NullTarget"),
        "null targets refused by name");

  // Successful edits on a healed demo.
  heal_to_ok(state, "demo heals before success edits");
  check(q::rename_quest_id153(&state, "harbor_supplies",
                              "harbor_cargo")
                .empty() &&
            state.find_quest("harbor_cargo") != nullptr &&
            state.find_quest("harbor_finale")
                    ->prerequisites[0] == "harbor_cargo",
        "rename rewrites prerequisite references");
  check(q::set_accepted153(&state, "meadow_errand", true)
                .empty() &&
            q::set_objective_progress153(
                &state, "meadow_errand", "reach_gate", 0, true)
                .empty() &&
            q::evaluate_quest153(state, "meadow_errand")
                    .state == q::QuestState153::Completed,
        "accept and reach completes errand");
  check(q::add_objective153(
            &state, "meadow_errand",
            q::make_objective153(
                "bonus_view", q::ObjectiveKind153::Reach,
                "meadow_view", "Bonus view (optional)", 1, 0,
                false, true))
                .empty() &&
            q::remove_objective153(&state, "meadow_errand",
                                   "bonus_view")
                .empty(),
        "optional objective add and remove");
  q::Quest153 extra = healthy("extra_quest");
  check(q::add_quest153(&state, extra).empty() &&
            q::add_prerequisite153(&state, "extra_quest",
                                   "harbor_intro")
                .empty() &&
            q::remove_prerequisite153(&state, "extra_quest",
                                      "harbor_intro")
                .empty() &&
            q::remove_quest153(&state, "extra_quest").empty(),
        "quest and prerequisite add and remove");
  check(q::clear153(&state).empty() && state.quests.empty() &&
            q::load_demo153(&state).empty() &&
            state.quests.size() == 11,
        "clear and load demo");
}

std::string mutated(std::string text, const std::string& from,
                    const std::string& to) {
  const std::size_t at = text.find(from);
  check(at != std::string::npos, "mutation anchor found");
  if (at != std::string::npos) text.replace(at, from.size(), to);
  return text;
}

void test_serialization() {
  const q::State153 demo = q::make_demo_state153();
  const std::string text = q::serialize153(demo);
  q::State153 restored;
  check(q::deserialize153(text, &restored).empty() &&
            restored == demo &&
            q::serialize153(restored) == text &&
            q::diagnostic_count153(restored) == 5,
        "demo round-trip exact, diagnostics preserved");
  q::State153 healed = demo;
  heal_to_ok(healed, "healed state for round-trip");
  const std::string healed_text = q::serialize153(healed);
  q::State153 healed_restored;
  check(q::deserialize153(healed_text, &healed_restored)
                .empty() &&
            healed_restored == healed,
        "healed round-trip exact");
  // Escaped text round-trips byte-exact.
  q::State153 escaped;
  q::Quest153 quest = healthy("escaped_quest");
  quest.name = "A: 100% ready!";
  quest.description = "Symbols % : / \\ and spaces.";
  quest.objectives[0].label = "Label: 50% / done?";
  check(q::add_quest153(&escaped, quest).empty(),
        "escaped fixture quest added");
  const std::string escaped_text = q::serialize153(escaped);
  check(!contains(escaped_text, "100% ready"),
        "text percent-encoded in serialization");
  q::State153 escaped_restored;
  check(q::deserialize153(escaped_text, &escaped_restored)
                .empty() &&
            escaped_restored == escaped,
        "escaped text round-trip exact");
  check(contains(q::deserialize153(text, nullptr),
                 "NullTarget"),
        "deserialize null target refused");

  struct Case {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<Case> cases;
  cases.push_back(Case{mutated(text, "weftforge-quest153 1",
                               "weftforge-quest153 2"),
                       "header", "bad header refused"});
  cases.push_back(Case{mutated(text, "authored_only=1",
                               "authored_only=0"),
                       "AuthoredOnlyRequired",
                       "authored_only false refused"});
  cases.push_back(Case{mutated(text, "capacity=16",
                               "capacity=016"),
                       "settings_capacity",
                       "non-canonical capacity refused"});
  cases.push_back(Case{mutated(text, "quests count=11",
                               "quests count=eleven"),
                       "quests_count_number",
                       "non-numeric count refused"});
  cases.push_back(Case{mutated(text, "quests count=11",
                               "quests count=999"),
                       "quests_count_range",
                       "count over cap refused"});
  cases.push_back(Case{mutated(text, "kind=count",
                               "kind=bogus"),
                       "objective_kind",
                       "unknown objective kind refused"});
  cases.push_back(Case{mutated(text, "accepted=1",
                               "accepted=2"),
                       "quest_accepted", "bad flag refused"});
  cases.push_back(Case{mutated(text, "target_value=5",
                               "target_value=05"),
                       "objective_target_value",
                       "non-canonical number refused"});
  cases.push_back(Case{mutated(text, "Harbor%20intro",
                               "Harbor%2fintro"),
                       "quest_name_escape",
                       "lowercase escape refused"});
  cases.push_back(Case{mutated(text, "Harbor%20intro",
                               "Harbor%41intro"),
                       "quest_name_escape",
                       "escape of safe byte refused"});
  cases.push_back(Case{mutated(text, "Harbor%20intro",
                               "Harbor intro"),
                       "quest_shape",
                       "unescaped space refused"});
  cases.push_back(Case{mutated(text, "id=meadow_errand",
                               "id=Meadow_errand"),
                       "QuestIdInvalid",
                       "invalid quest id refused"});
  cases.push_back(Case{mutated(text, "prerequisite id=harbor_intro",
                               "prerequisite harbor_intro"),
                       "prerequisite_shape",
                       "prerequisite shape refused"});
  cases.push_back(Case{text.substr(0, text.size() - 4),
                       "missing_end", "missing end refused"});
  cases.push_back(Case{text + "extra\n", "trailing",
                       "trailing line refused"});
  for (const Case& row : cases) {
    q::State153 target = q::make_demo_state153();
    const std::string target_before = q::serialize153(target);
    const std::string error =
        q::deserialize153(row.text, &target);
    check(!error.empty() && contains(error, row.needle),
          row.what);
    check(q::serialize153(target) == target_before,
          "malformed deserialize target byte-identical");
  }
}

// ---- Headless frames -------------------------------
// The real Quest / Dialogue panel (draw_quest)
// with the chain section inside, CPU-rasterized.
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

struct Frame153 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame153(Frame153& frame, UiContext& ui, int width,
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
  const int height = 1600;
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

  Frame153 frame;
  frame.panel = sample_panel();
  frame.state.selected_dialogue = "keeper_talk";
  q::State153& chain = frame.state.quest153;
  check(q::load_demo153(&chain).empty(),
        "frame load authored demo");
  chain.last_status =
      "loaded authored demo (11 rows, 10 distinct, 5 "
      "named diagnostics; authored data only, no quest "
      "is run)";
  chain.last_error =
      "Quest153DanglingPrerequisite:quest=broken_ref:"
      "field=ghost_quest";
  render_frame153(frame, ui, width, height);
  const q::Probe153& probe = frame.result.quest153_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            probe.quest_count == 11 &&
            probe.completed_count == 1 &&
            probe.active_count == 2 &&
            probe.locked_count == 4 &&
            probe.diagnostic_count == 5 &&
            probe.quest_rows.size() == 11 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "chain section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "quest_execution=NOT_DONE") &&
            contains(probe.footer, "reward_grant=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("quest153_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(q::heal_first153(&chain, nullptr).empty(),
          "frame heal step");
  chain.last_error.clear();
  chain.last_status =
      "all diagnostics healed (dangling reference "
      "removed, cycle broken, placeholder objective "
      "authored, threshold clamped, duplicate dropped; "
      "quest execution NOT_DONE)";
  render_frame153(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.quest_count == 10 &&
            probe.completed_count == 1 &&
            probe.active_count == 2 &&
            probe.locked_count == 1 &&
            probe.summary.status == "ok" &&
            probe.quest_rows.size() == 10 &&
            probe.quest_rows[0].state == "completed" &&
            probe.quest_rows[0].progress_bp == 10000 &&
            probe.quest_rows[1].progress_bp == 6500,
        "healed quests stand in frame, rows read");
  (void)capture("quest153_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  q::SectionResult153 null_section =
      q::render_section153(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "chain section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance153-20261227";
  test_verdict_and_demo();
  test_state_machine();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor153 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
