// One-hundred-fifty-fourth cut B group: editor
// dialogue tree upgrade data layer
// (editor_dialogue154.h), mounted as a section of
// the existing Quest / Dialogue panel (panels79
// draw_quest over quest64, below quest153).
// Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - dialogue trees (id, title, start node),
//     nodes (id, speaker, text, fallthrough jump,
//     terminal flag), choice branches with named
//     conditions (always, flag set/clear, numeric
//     comparison, quest completed, has item) over
//     an authored snapshot, jump targets,
//     reachability and trapped-cycle graph
//     functions, branch availability as a pure
//     function withheld by name;
//   - named diagnostics (duplicate tree/node/
//     choice/variable id, empty tree, missing
//     start, dangling jump, trapped cycle,
//     unreachable node, empty title/speaker/node/
//     choice text, dead end, terminal with
//     branches, duplicate branch, missing
//     condition ref, invalid condition, missing
//     condition variable, capacity) healed one at
//     a time, strictly reducing, until summary ok;
//     a hub cycle with an exit is legitimate and
//     never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic and the atomic
//     branch-node / fallthrough-node authoring
//     edits;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the quest153 and
//     dialogue154 sections inside) CPU-rasterized
//     to PNG evidence: authored demo diagnostic
//     state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: dialogue runtime execution
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui
// IO + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor154.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance154-20261227).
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

namespace d = wf::editor::dialogue154;
namespace q153 = wf::editor::quest153;
namespace q64 = wf::editor::quest64;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const d::Diagnostic154* diag_of(
    const std::vector<d::Diagnostic154>& diagnostics,
    d::DiagnosticKind154 kind, const char* subject) {
  for (const d::Diagnostic154& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

d::Condition154 always() {
  return d::make_condition154(d::ConditionKind154::Always,
                              "", d::Comparator154::Equal,
                              0);
}

d::Choice154 branch(const char* id, const char* text,
                    const char* target) {
  return d::make_choice154(id, text, target, always());
}

// A clean two-node tree: start --go--> end
// (terminal). Speaker and text authored.
d::Tree154 healthy(const char* id) {
  d::Tree154 tree = d::make_tree154(id, id, "start");
  d::Node154 start = d::make_node154(
      "start", "Keeper", "Opening line.", "", false);
  start.choices.push_back(branch("go", "Continue", "end"));
  d::Node154 end = d::make_node154(
      "end", "Keeper", "Closing line.", "", true);
  tree.nodes.push_back(start);
  tree.nodes.push_back(end);
  return tree;
}

d::State154 base_state() {
  d::State154 state;
  state.variables.push_back(
      d::make_flag_variable154("flag_on", true));
  state.variables.push_back(
      d::make_flag_variable154("flag_off", false));
  state.variables.push_back(
      d::make_numeric_variable154("score", 40));
  state.variables.push_back(
      d::make_flag_variable154("quest_done", true));
  state.variables.push_back(
      d::make_flag_variable154("has_key", false));
  return state;
}

// A refusal must be named and leave the state
// byte-identical (serialize154).
template <typename Fn>
void expect_refusal(d::State154& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = d::serialize154(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(d::serialize154(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(d::State154& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (d::diagnostic_count154(state) == 0) break;
    const std::size_t before = d::diagnostic_count154(state);
    check(d::heal_first154(&state, nullptr).empty(), what);
    check(d::diagnostic_count154(state) < before,
          "heal strictly reduces");
  }
  check(d::diagnostic_count154(state) == 0 &&
            d::summary154(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!d::kRealWindowVerified &&
            !d::kRealClickVerified && !d::kGpuVerified &&
            !d::kRegisteredAsPanel &&
            d::kEmbeddedInQuestPanel &&
            d::kEditorAppMounted &&
            !d::kDialogueRuntimeDone &&
            !d::kPersistenceDone &&
            d::kAuthoredDialogueOnly &&
            d::kAppPanelCount154 == 68 &&
            d::kI18nEntryCount154 == 114 &&
            d::kCjkMergeCount154 == 359 &&
            !d::kA3Authorized && !d::kBeyondUeClaimed,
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
  check(contains(d::claim_dialogue_runtime154(),
                 "DialogueRuntimeNotDone") &&
            contains(d::claim_persistence154(),
                     "PersistenceNotDone") &&
            contains(d::claim_real_window154(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const d::State154 empty = d::make_default_state154();
  check(empty.trees.empty() &&
            d::validate_state154(empty).empty() &&
            d::diagnostics154(empty).empty() &&
            d::summary154(empty).status == "ok" &&
            d::summary154(empty).distinct_tree_count == 0,
        "empty dialogue table validates, summary ok");
  const d::ChoiceEvaluation154 unknown =
      d::evaluate_choice154(empty, "ghost_tree", "start",
                            "go");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "UnknownChoice"),
        "unknown choice withheld by name");

  d::State154 demo = d::make_demo_state154();
  check(d::validate_state154(demo).empty(),
        "demo validates structurally (diagnostics only)");
  const d::Summary154 summary = d::summary154(demo);
  check(summary.tree_count == 3 &&
            summary.distinct_tree_count == 2 &&
            summary.node_count == 10 &&
            summary.reachable_count == 9 &&
            summary.unreachable_count == 1 &&
            summary.terminal_count == 3 &&
            summary.choice_count == 8 &&
            summary.available_count == 2 &&
            summary.unavailable_count == 0 &&
            summary.withheld_count == 6 &&
            summary.variable_count == 4 &&
            summary.diagnostic_count == 5 &&
            summary.graph_count == 3 &&
            summary.text_count == 1 &&
            summary.condition_count == 0 &&
            summary.status == "diagnostics",
        "demo summary counts");
  const std::vector<d::Diagnostic154> diagnostics =
      d::diagnostics154(demo);
  check(diag_of(diagnostics,
                d::DiagnosticKind154::DanglingJump,
                "broken_talk") != nullptr &&
            diag_of(diagnostics,
                    d::DiagnosticKind154::TrappedCycle,
                    "broken_talk") != nullptr &&
            diag_of(diagnostics,
                    d::DiagnosticKind154::UnreachableNode,
                    "broken_talk") != nullptr &&
            diag_of(diagnostics,
                    d::DiagnosticKind154::EmptyNodeText,
                    "broken_talk") != nullptr &&
            diag_of(diagnostics,
                    d::DiagnosticKind154::DuplicateTreeId,
                    "keeper_talk") != nullptr,
        "demo five named diagnostics");

  const d::ChoiceEvaluation154 ask =
      d::evaluate_choice154(demo, "keeper_talk", "greet",
                            "ask_supplies");
  check(ask.known && ask.withheld &&
            ask.target_node_id == "supplies" &&
            ask.condition == "flag_set(keeper_met)" &&
            contains(ask.status, "DuplicateTreeId"),
        "duplicate tree withholds branch, condition named");
  const d::ChoiceEvaluation154 missing =
      d::evaluate_choice154(demo, "broken_talk", "start",
                            "go_missing");
  check(missing.withheld &&
            contains(missing.status, "DanglingJump"),
        "dangling branch withheld by diagnostic name");
  const d::ChoiceEvaluation154 duplicate =
      d::evaluate_choice154(demo, "keeper_talk", "greet",
                            "leave");
  check(duplicate.withheld &&
            contains(duplicate.status, "DuplicateTreeId"),
        "duplicate tree branch withheld by name");

  // Heal one at a time: 5-4-3-2-1-0, summary ok.
  for (std::size_t expected = 5; expected > 0; --expected) {
    check(d::diagnostic_count154(demo) == expected,
          "demo heal sequence count");
    std::string healed;
    check(d::heal_first154(&demo, &healed).empty() &&
              !healed.empty(),
          "demo heal step");
  }
  const d::Summary154 healed = d::summary154(demo);
  check(healed.tree_count == 2 &&
            healed.distinct_tree_count == 2 &&
            healed.node_count == 9 &&
            healed.reachable_count == 9 &&
            healed.unreachable_count == 0 &&
            healed.terminal_count == 2 &&
            healed.choice_count == 8 &&
            healed.available_count == 7 &&
            healed.unavailable_count == 1 &&
            healed.withheld_count == 0 &&
            healed.diagnostic_count == 0 &&
            healed.status == "ok",
        "healed demo summary ok");
  check(d::evaluate_choice154(demo, "keeper_talk", "greet",
                              "ask_supplies")
                .available &&
            d::evaluate_choice154(demo, "keeper_talk",
                                  "greet", "ask_trust")
                .available &&
            !d::evaluate_choice154(demo, "keeper_talk",
                                   "offer", "buy")
                 .available &&
            d::evaluate_choice154(demo, "broken_talk",
                                  "loop_a",
                                  "placeholder_branch")
                .available,
        "healed flag/numeric branches read, exit stands");
  expect_refusal(
      demo,
      [&] { return d::heal_first154(&demo, nullptr); },
      "NoDiagnostic", "heal with no diagnostic refused");
}

void test_conditions() {
  d::State154 state = base_state();
  state.max_choices_per_node = 16;
  d::Tree154 tree = d::make_tree154("conditions",
                                    "Conditions", "start");
  d::Node154 start = d::make_node154(
      "start", "Keeper", "Pick a branch.", "", false);
  const auto add = [&start](const char* id,
                            const d::Condition154& condition) {
    start.choices.push_back(
        d::make_choice154(id, id, "end", condition));
  };
  add("always_branch", always());
  add("flag_set_on",
      d::make_condition154(d::ConditionKind154::FlagSet,
                           "flag_on", d::Comparator154::Equal,
                           0));
  add("flag_set_off",
      d::make_condition154(d::ConditionKind154::FlagSet,
                           "flag_off",
                           d::Comparator154::Equal, 0));
  add("flag_clear_off",
      d::make_condition154(d::ConditionKind154::FlagClear,
                           "flag_off",
                           d::Comparator154::Equal, 0));
  add("flag_clear_on",
      d::make_condition154(d::ConditionKind154::FlagClear,
                           "flag_on", d::Comparator154::Equal,
                           0));
  add("numeric_eq",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score", d::Comparator154::Equal,
                           40));
  add("numeric_ne",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score",
                           d::Comparator154::NotEqual, 40));
  add("numeric_lt",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score", d::Comparator154::Less,
                           41));
  add("numeric_le",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score",
                           d::Comparator154::LessEqual, 39));
  add("numeric_gt",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score",
                           d::Comparator154::Greater, 39));
  add("numeric_ge",
      d::make_condition154(d::ConditionKind154::Numeric,
                           "score",
                           d::Comparator154::GreaterEqual,
                           41));
  add("quest_done_branch",
      d::make_condition154(
          d::ConditionKind154::QuestCompleted, "quest_done",
          d::Comparator154::Equal, 0));
  add("has_key_branch",
      d::make_condition154(d::ConditionKind154::HasItem,
                           "has_key", d::Comparator154::Equal,
                           0));
  d::Node154 end = d::make_node154(
      "end", "Keeper", "Closing line.", "", true);
  tree.nodes.push_back(start);
  tree.nodes.push_back(end);
  check(d::add_tree154(&state, tree).empty(),
        "condition tree added");
  check(d::diagnostics154(state).empty(),
        "condition tree has no diagnostics");
  const auto available = [&state](const char* choice) {
    const d::ChoiceEvaluation154 evaluation =
        d::evaluate_choice154(state, "conditions", "start",
                              choice);
    return !evaluation.withheld && evaluation.available;
  };
  check(available("always_branch") &&
            available("flag_set_on") &&
            !available("flag_set_off") &&
            available("flag_clear_off") &&
            !available("flag_clear_on"),
        "flag conditions read the snapshot");
  check(available("numeric_eq") && !available("numeric_ne") &&
            available("numeric_lt") &&
            !available("numeric_le") &&
            available("numeric_gt") &&
            !available("numeric_ge"),
        "numeric comparators all read score 40");
  check(available("quest_done_branch") &&
            !available("has_key_branch"),
        "quest and item conditions read snapshot flags");
  const d::Summary154 summary = d::summary154(state);
  check(summary.choice_count == 13 &&
            summary.available_count == 7 &&
            summary.unavailable_count == 6 &&
            summary.withheld_count == 0,
        "condition summary counts");
  // Snapshot edits move availability, nothing runs.
  check(d::set_variable_value154(&state, "score", false, 41)
            .empty(),
        "snapshot score raised");
  check(available("numeric_ge") && !available("numeric_eq"),
        "availability follows the authored snapshot");
  check(d::set_variable_value154(&state, "has_key", true, 0)
            .empty() &&
            available("has_key_branch"),
        "item snapshot flag flips availability");

  // A hub cycle with an exit is legitimate dialogue.
  d::State154 hub = base_state();
  d::Tree154 hub_tree =
      d::make_tree154("hub_talk", "Hub talk", "hub");
  d::Node154 hub_node = d::make_node154(
      "hub", "Keeper", "Ask, or leave.", "", false);
  hub_node.choices.push_back(
      branch("ask_again", "Ask again", "hub"));
  hub_node.choices.push_back(
      branch("leave", "Leave", "end"));
  d::Node154 hub_end = d::make_node154(
      "end", "Keeper", "Closing line.", "", true);
  hub_tree.nodes.push_back(hub_node);
  hub_tree.nodes.push_back(hub_end);
  check(d::add_tree154(&hub, hub_tree).empty() &&
            d::diagnostics154(hub).empty() &&
            d::summary154(hub).status == "ok",
        "hub cycle with exit never diagnosed");
}

void expect_diag(d::State154 state,
                 d::DiagnosticKind154 kind,
                 const char* subject, const char* what) {
  check(d::validate_state154(state).empty(), what);
  check(diag_of(d::diagnostics154(state), kind, subject) !=
            nullptr,
        what);
  heal_to_ok(state, what);
}

void test_diagnostic_kinds() {
  {
    d::State154 state = base_state();
    state.trees.push_back(healthy("dup_tree"));
    state.trees.push_back(healthy("dup_tree"));
    expect_diag(state, d::DiagnosticKind154::DuplicateTreeId,
                "dup_tree", "duplicate tree id heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("dup_node_tree");
    tree.nodes.push_back(tree.nodes.back());
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::DuplicateNodeId,
                "dup_node_tree", "duplicate node id heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("dup_choice_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "go", "Go while flagged", "end",
        d::make_condition154(d::ConditionKind154::FlagSet,
                             "flag_on",
                             d::Comparator154::Equal, 0)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::DuplicateChoiceId,
                "dup_choice_tree", "duplicate choice id heals");
    check(d::evaluate_choice154(state, "dup_choice_tree",
                                "start", "go")
              .withheld,
          "duplicate choice withheld by name");
  }
  {
    d::State154 state = base_state();
    state.variables.push_back(
        d::make_flag_variable154("flag_on", false));
    state.trees.push_back(healthy("var_tree"));
    expect_diag(state,
                d::DiagnosticKind154::DuplicateVariableId,
                "variables", "duplicate variable id heals");
  }
  {
    d::State154 state = base_state();
    state.trees.push_back(
        d::make_tree154("empty_tree", "Empty tree", ""));
    expect_diag(state, d::DiagnosticKind154::EmptyTree,
                "empty_tree", "empty tree heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("missing_start_tree");
    tree.start_node_id = "ghost_start";
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::MissingStartNode,
                "missing_start_tree", "missing start heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("dangling_tree");
    tree.nodes[0].choices.push_back(
        branch("go_missing", "Follow it", "ghost_node"));
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::DanglingJump,
                "dangling_tree", "dangling choice jump heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree =
        d::make_tree154("dangling_next", "Dangling next",
                        "start");
    d::Node154 start = d::make_node154(
        "start", "Keeper", "Opening line.", "", false);
    start.choices.push_back(branch("go", "Continue", "mid"));
    start.choices.push_back(branch("leave", "Leave", "end"));
    d::Node154 mid = d::make_node154(
        "mid", "Keeper", "Middle line.", "ghost_node",
        false);
    d::Node154 end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    tree.nodes.push_back(start);
    tree.nodes.push_back(mid);
    tree.nodes.push_back(end);
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::DanglingJump,
                "dangling_next",
                "dangling fallthrough jump heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree =
        d::make_tree154("trapped_tree", "Trapped", "start");
    d::Node154 start = d::make_node154(
        "start", "Keeper", "Opening line.", "", false);
    start.choices.push_back(
        branch("enter", "Enter", "loop_a"));
    start.choices.push_back(branch("leave", "Leave", "end"));
    d::Node154 loop_a = d::make_node154(
        "loop_a", "Keeper", "Round.", "loop_b", false);
    d::Node154 loop_b = d::make_node154(
        "loop_b", "Keeper", "Again.", "loop_a", false);
    d::Node154 end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    tree.nodes.push_back(start);
    tree.nodes.push_back(loop_a);
    tree.nodes.push_back(loop_b);
    tree.nodes.push_back(end);
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::TrappedCycle,
                "trapped_tree", "trapped cycle heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree =
        d::make_tree154("self_trap", "Self trap", "start");
    d::Node154 start = d::make_node154(
        "start", "Keeper", "Opening line.", "", false);
    start.choices.push_back(branch("enter", "Enter", "self"));
    start.choices.push_back(branch("leave", "Leave", "end"));
    d::Node154 self = d::make_node154(
        "self", "Keeper", "Same line.", "", false);
    self.choices.push_back(
        branch("again", "Again", "self"));
    d::Node154 end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    tree.nodes.push_back(start);
    tree.nodes.push_back(self);
    tree.nodes.push_back(end);
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::TrappedCycle,
                "self_trap", "trapped self jump heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("orphan_tree");
    tree.nodes.push_back(d::make_node154(
        "orphan", "Keeper", "Unreachable line.", "", true));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::UnreachableNode,
                "orphan_tree", "unreachable node heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("title_tree");
    tree.title.clear();
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::EmptyTreeTitle,
                "title_tree", "empty tree title heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("speaker_tree");
    tree.nodes[0].speaker.clear();
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::EmptySpeaker,
                "speaker_tree", "empty speaker heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("text_tree");
    tree.nodes[1].text = "   ";
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::EmptyNodeText,
                "text_tree", "empty node text heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("choice_text_tree");
    tree.nodes[0].choices[0].text.clear();
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::EmptyChoiceText,
                "choice_text_tree", "empty choice text heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree =
        d::make_tree154("dead_end_tree", "Dead end", "start");
    d::Node154 start = d::make_node154(
        "start", "Keeper", "Opening line.", "", false);
    start.choices.push_back(branch("go", "Continue", "mid"));
    start.choices.push_back(branch("leave", "Leave", "end"));
    d::Node154 mid = d::make_node154(
        "mid", "Keeper", "No way on.", "", false);
    d::Node154 end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    tree.nodes.push_back(start);
    tree.nodes.push_back(mid);
    tree.nodes.push_back(end);
    state.trees.push_back(tree);
    expect_diag(state, d::DiagnosticKind154::DeadEndNode,
                "dead_end_tree", "dead end heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = d::make_tree154(
        "terminal_tree", "Terminal branches", "start");
    d::Node154 start = d::make_node154(
        "start", "Keeper", "Opening line.", "", false);
    start.choices.push_back(branch("go", "Continue", "mid"));
    start.choices.push_back(branch("leave", "Leave", "end"));
    d::Node154 mid = d::make_node154(
        "mid", "Keeper", "Marked terminal.", "", true);
    mid.choices.push_back(branch("onward", "Onward", "end"));
    d::Node154 end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    tree.nodes.push_back(start);
    tree.nodes.push_back(mid);
    tree.nodes.push_back(end);
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::TerminalWithBranches,
                "terminal_tree",
                "terminal with branches heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("dup_branch_tree");
    tree.nodes[0].choices.push_back(
        branch("go_too", "Continue too", "end"));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::DuplicateBranch,
                "dup_branch_tree", "duplicate branch heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("missing_ref_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "flagged", "Flagged", "end",
        d::make_condition154(d::ConditionKind154::FlagSet,
                             "", d::Comparator154::Equal,
                             0)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::MissingConditionRef,
                "missing_ref_tree",
                "missing condition ref heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("invalid_cond_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "always_ref", "Always with ref", "end",
        d::make_condition154(d::ConditionKind154::Always,
                             "flag_on",
                             d::Comparator154::Equal, 0)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::InvalidCondition,
                "invalid_cond_tree",
                "always with ref heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("invalid_threshold_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "too_big", "Too big", "end",
        d::make_condition154(d::ConditionKind154::Numeric,
                             "score",
                             d::Comparator154::Greater,
                             2000000000LL)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::InvalidCondition,
                "invalid_threshold_tree",
                "numeric threshold over range heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("invalid_flag_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "flag_compared", "Flag compared", "end",
        d::make_condition154(d::ConditionKind154::FlagSet,
                             "flag_on",
                             d::Comparator154::Greater, 3)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::InvalidCondition,
                "invalid_flag_tree",
                "flag condition with comparator heals");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("missing_var_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "ghost_flagged", "Ghost flagged", "end",
        d::make_condition154(d::ConditionKind154::FlagSet,
                             "ghost_flag",
                             d::Comparator154::Equal, 0)));
    state.trees.push_back(tree);
    expect_diag(
        state,
        d::DiagnosticKind154::MissingConditionVariable,
        "missing_var_tree", "missing condition variable heals");
    check(d::evaluate_choice154(state, "missing_var_tree",
                                "start", "ghost_flagged")
              .withheld,
          "missing variable branch withheld by name");
  }
  {
    d::State154 state = base_state();
    d::Tree154 tree = healthy("wrong_kind_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "numeric_flag", "Numeric over flag", "end",
        d::make_condition154(d::ConditionKind154::Numeric,
                             "flag_on",
                             d::Comparator154::Greater, 0)));
    state.trees.push_back(tree);
    expect_diag(
        state,
        d::DiagnosticKind154::MissingConditionVariable,
        "wrong_kind_tree",
        "wrong snapshot kind heals");
  }
  {
    d::State154 state = base_state();
    state.capacity = 1;
    state.trees.push_back(healthy("first_tree"));
    state.trees.push_back(healthy("second_tree"));
    expect_diag(state,
                d::DiagnosticKind154::CapacityExceeded,
                "table", "tree capacity heals");
  }
  {
    d::State154 state = base_state();
    state.max_nodes_per_tree = 1;
    state.trees.push_back(healthy("node_cap_tree"));
    expect_diag(state,
                d::DiagnosticKind154::CapacityExceeded,
                "node_cap_tree", "node capacity heals");
  }
  {
    d::State154 state = base_state();
    state.max_choices_per_node = 1;
    d::Tree154 tree = healthy("choice_cap_tree");
    tree.nodes[0].choices.push_back(d::make_choice154(
        "flagged", "Flagged", "end",
        d::make_condition154(d::ConditionKind154::FlagSet,
                             "flag_on",
                             d::Comparator154::Equal, 0)));
    state.trees.push_back(tree);
    expect_diag(state,
                d::DiagnosticKind154::CapacityExceeded,
                "choice_cap_tree", "choice capacity heals");
  }
  {
    d::State154 state = base_state();
    state.max_variables = 2;
    state.trees.push_back(healthy("variable_cap_tree"));
    expect_diag(state,
                d::DiagnosticKind154::CapacityExceeded,
                "variables", "variable capacity heals");
  }
}

void test_edits_and_refusals() {
  d::State154 state = base_state();
  check(d::add_tree154(&state, healthy("talk_tree")).empty(),
        "add healthy tree");
  check(d::summary154(state).status == "ok",
        "added tree summary ok");
  expect_refusal(
      state,
      [&] { return d::add_tree154(&state, healthy("talk_tree")); },
      "DuplicateTreeId", "add duplicate tree refused");
  expect_refusal(
      state,
      [&] {
        return d::add_tree154(
            &state, d::make_tree154("empty_new", "Empty", ""));
      },
      "EmptyTree", "add empty tree refused");
  expect_refusal(
      state,
      [&] { return d::remove_tree154(&state, "ghost_tree"); },
      "TreeUnknown", "remove unknown tree refused");
  expect_refusal(
      state,
      [&] {
        return d::rename_tree_id154(&state, "talk_tree",
                                    "Bad Id");
      },
      "TreeIdInvalid", "rename tree to invalid id refused");
  check(d::rename_tree_id154(&state, "talk_tree", "keeper_talk")
            .empty(),
        "rename tree id");
  check(d::set_tree_title154(&state, "keeper_talk",
                             "Keeper talk")
            .empty(),
        "set tree title");
  expect_refusal(
      state,
      [&] {
        return d::set_tree_title154(&state, "keeper_talk",
                                    "  ");
      },
      "EmptyTreeTitle", "blank tree title refused");
  expect_refusal(
      state,
      [&] {
        return d::set_start_node154(&state, "keeper_talk",
                                    "ghost_start");
      },
      "MissingStartNode", "set missing start refused");
  expect_refusal(
      state,
      [&] {
        return d::add_node154(
            &state, "keeper_talk",
            d::make_node154("orphan", "Keeper", "Alone.", "",
                            true));
      },
      "UnreachableNode", "add unreachable node refused");
  expect_refusal(
      state,
      [&] {
        return d::add_node154(
            &state, "keeper_talk",
            d::make_node154("end", "Keeper", "Again.", "",
                            true));
      },
      "DuplicateNodeId", "add duplicate node refused");
  expect_refusal(
      state,
      [&] {
        return d::remove_node154(&state, "keeper_talk",
                                 "start");
      },
      "MissingStartNode", "remove start node refused");
  expect_refusal(
      state,
      [&] {
        return d::remove_node154(&state, "keeper_talk", "end");
      },
      "DanglingJump", "remove jump target refused");
  // Atomic authoring: node plus the branch reaching
  // it, then node plus a fallthrough rewiring.
  d::Node154 side = d::make_node154(
      "side", "Keeper", "Side line.", "end", false);
  check(d::add_branch_node154(
            &state, "keeper_talk", "start",
            branch("detour", "Take the detour", "side"), side)
            .empty(),
        "add branch node atomically");
  check(d::summary154(state).node_count == 3 &&
            d::summary154(state).reachable_count == 3,
        "branch node reachable at once");
  expect_refusal(
      state,
      [&] {
        return d::add_branch_node154(
            &state, "keeper_talk", "start",
            d::make_choice154(
                "detour_again", "Detour again", "side",
                d::make_condition154(
                    d::ConditionKind154::FlagSet, "flag_on",
                    d::Comparator154::Equal, 0)),
            d::make_node154("side2", "Keeper", "Again.", "",
                            true));
      },
      "UnreachableNode",
      "branch node stranding its node refused whole");
  d::Node154 epilogue = d::make_node154(
      "epilogue", "Keeper", "Epilogue line.", "", true);
  {
    // Fallthrough rewiring that strands the old
    // target is refused whole.
    d::State154 strand = base_state();
    d::Tree154 strand_tree =
        d::make_tree154("strand_tree", "Strand", "start");
    d::Node154 strand_start = d::make_node154(
        "start", "Keeper", "Opening line.", "mid", false);
    d::Node154 strand_mid = d::make_node154(
        "mid", "Keeper", "Middle line.", "end", false);
    d::Node154 strand_end = d::make_node154(
        "end", "Keeper", "Closing line.", "", true);
    strand_tree.nodes.push_back(strand_start);
    strand_tree.nodes.push_back(strand_mid);
    strand_tree.nodes.push_back(strand_end);
    check(d::add_tree154(&strand, strand_tree).empty(),
          "fallthrough chain tree added");
    expect_refusal(
        strand,
        [&] {
          return d::add_fallthrough_node154(
              &strand, "strand_tree", "mid", epilogue);
        },
        "UnreachableNode",
        "fallthrough rewiring stranding end refused");
    check(d::add_fallthrough_node154(
              &strand, "strand_tree", "end",
              d::make_node154("after", "Keeper",
                              "After line.", "", true))
              .empty() == false,
          "fallthrough from terminal refused");
  }
  check(d::add_branch_node154(
            &state, "keeper_talk", "side",
            branch("finish", "Finish", "epilogue"), epilogue)
            .empty(),
        "add epilogue branch node");
  // Renaming a node rewrites start, fallthrough and
  // choice targets in the same transaction.
  check(d::rename_node_id154(&state, "keeper_talk", "end",
                             "farewell")
            .empty(),
        "rename node id");
  const d::Tree154* tree = state.find_tree("keeper_talk");
  check(tree != nullptr && tree->find_node("farewell") !=
                               nullptr &&
            tree->nodes[0].choices[0].target_node_id ==
                "farewell" &&
            tree->find_node("side")->next_node_id ==
                "farewell",
        "rename rewrote branch and fallthrough targets");
  expect_refusal(
      state,
      [&] {
        return d::rename_node_id154(&state, "keeper_talk",
                                    "farewell", "start");
      },
      "DuplicateNodeId", "rename node onto existing refused");
  check(d::rename_node_id154(&state, "keeper_talk", "start",
                             "greet")
            .empty() &&
            state.find_tree("keeper_talk")->start_node_id ==
                "greet",
        "rename start node rewrites start reference");
  expect_refusal(
      state,
      [&] {
        return d::set_node_speaker154(&state, "keeper_talk",
                                      "greet", "");
      },
      "EmptySpeaker", "blank speaker refused");
  expect_refusal(
      state,
      [&] {
        return d::set_node_text154(&state, "keeper_talk",
                                   "greet", " ");
      },
      "EmptyNodeText", "blank node text refused");
  check(d::set_node_text154(&state, "keeper_talk", "greet",
                            "A new opening line.")
            .empty(),
        "set node text");
  expect_refusal(
      state,
      [&] {
        return d::set_node_terminal154(&state, "keeper_talk",
                                       "greet", true);
      },
      "TerminalWithBranches",
      "branching node marked terminal refused");
  expect_refusal(
      state,
      [&] {
        return d::set_node_next154(&state, "keeper_talk",
                                   "side", "ghost_node");
      },
      "DanglingJump", "dangling fallthrough refused");
  expect_refusal(
      state,
      [&] {
        return d::add_choice154(
            &state, "keeper_talk", "greet",
            branch("go_missing", "Missing", "ghost_node"));
      },
      "DanglingJump", "add dangling choice refused");
  expect_refusal(
      state,
      [&] {
        return d::add_choice154(
            &state, "keeper_talk", "greet",
            branch("go_too", "Continue too", "farewell"));
      },
      "DuplicateBranch", "add duplicate branch refused");
  check(d::add_choice154(
            &state, "keeper_talk", "greet",
            d::make_choice154(
                "flagged", "Flagged way", "farewell",
                d::make_condition154(
                    d::ConditionKind154::FlagSet, "flag_on",
                    d::Comparator154::Equal, 0)))
            .empty(),
        "add conditioned choice");
  expect_refusal(
      state,
      [&] {
        return d::set_choice_text154(&state, "keeper_talk",
                                     "greet", "flagged", "");
      },
      "EmptyChoiceText", "blank choice text refused");
  expect_refusal(
      state,
      [&] {
        return d::set_choice_target154(&state, "keeper_talk",
                                       "greet", "flagged",
                                       "ghost_node");
      },
      "DanglingJump", "choice target dangling refused");
  expect_refusal(
      state,
      [&] {
        return d::set_choice_condition154(
            &state, "keeper_talk", "greet", "flagged",
            d::make_condition154(
                d::ConditionKind154::FlagSet, "ghost_flag",
                d::Comparator154::Equal, 0));
      },
      "MissingConditionVariable",
      "condition on missing variable refused");
  expect_refusal(
      state,
      [&] {
        return d::set_choice_condition154(
            &state, "keeper_talk", "greet", "flagged",
            d::make_condition154(
                d::ConditionKind154::Numeric, "score",
                d::Comparator154::Greater, 2000000000LL));
      },
      "InvalidCondition",
      "condition threshold over range refused");
  check(d::set_choice_condition154(
            &state, "keeper_talk", "greet", "flagged",
            d::make_condition154(
                d::ConditionKind154::Numeric, "score",
                d::Comparator154::GreaterEqual, 30))
            .empty(),
        "set numeric condition");
  check(d::remove_choice154(&state, "keeper_talk", "greet",
                            "flagged")
            .empty(),
        "remove choice");
  expect_refusal(
      state,
      [&] {
        return d::remove_choice154(&state, "keeper_talk",
                                   "side", "finish");
      },
      "UnreachableNode",
      "removing the only branch to a node refused");
  // Variables: duplicate, referenced removal,
  // rename rewriting condition references.
  expect_refusal(
      state,
      [&] {
        return d::add_variable154(
            &state, d::make_flag_variable154("flag_on", false));
      },
      "DuplicateVariableId", "add duplicate variable refused");
  check(d::add_choice154(
            &state, "keeper_talk", "greet",
            d::make_choice154(
                "scored", "Scored way", "farewell",
                d::make_condition154(
                    d::ConditionKind154::Numeric, "score",
                    d::Comparator154::Less, 100)))
            .empty(),
        "add scored choice");
  expect_refusal(
      state,
      [&] { return d::remove_variable154(&state, "score"); },
      "MissingConditionVariable",
      "remove referenced variable refused");
  check(d::rename_variable_id154(&state, "score",
                                 "crew_score")
            .empty(),
        "rename variable id");
  check(d::evaluate_choice154(state, "keeper_talk", "greet",
                              "scored")
                .condition == "numeric(crew_score lt 100)",
        "rename rewrote condition reference");
  check(d::add_variable154(
            &state, d::make_flag_variable154("spare", true))
            .empty() &&
            d::remove_variable154(&state, "spare").empty(),
        "add and remove unreferenced variable");
  expect_refusal(
      state,
      [&] { return d::set_capacity154(&state, 0); },
      "CapacityInvalid", "zero capacity refused");
  check(d::add_tree154(&state, healthy("second_talk"))
            .empty(),
        "add second tree");
  expect_refusal(
      state,
      [&] { return d::set_capacity154(&state, 1); },
      "CapacityExceeded", "shrinking capacity refused");
  expect_refusal(
      state,
      [&] { return d::set_limits154(&state, 1, 8, 32); },
      "CapacityExceeded", "shrinking node limit refused");
  check(d::set_limits154(&state, 64, 8, 32).empty(),
        "set limits unchanged");
  check(d::remove_tree154(&state, "second_talk").empty(),
        "remove tree");
  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  d::State154 demo = d::make_demo_state154();
  check(d::set_tree_title154(&demo, "broken_talk",
                             "Broken talk, retitled")
            .empty(),
        "edit beside pre-existing diagnostics");
  check(d::diagnostic_count154(demo) == 5,
        "unrelated edit kept diagnostic count");
  check(d::load_demo154(&state).empty() &&
            d::diagnostic_count154(state) == 5,
        "load demo replaces state");
  check(d::clear154(&state).empty() && state.trees.empty() &&
            state.variables.empty() &&
            d::summary154(state).status == "ok",
        "clear empties trees and snapshot");
  check(contains(d::add_tree154(nullptr, healthy("x_tree")),
                 "NullTarget") &&
            contains(d::heal_first154(nullptr, nullptr),
                     "NullTarget") &&
            contains(d::deserialize154("", nullptr),
                     "NullTarget"),
        "null targets refused by name");
}

std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, std::strlen(from), to);
  return text;
}

void test_serialization() {
  const d::State154 demo = d::make_demo_state154();
  const std::string text = d::serialize154(demo);
  d::State154 restored;
  check(d::deserialize154(text, &restored).empty(),
        "demo deserializes");
  check(restored == demo &&
            d::serialize154(restored) == text &&
            d::diagnostic_count154(restored) == 5,
        "diagnostic demo round-trips exact");
  d::State154 healed = demo;
  heal_to_ok(healed, "healed demo for serialization");
  d::State154 healed_restored;
  check(d::deserialize154(d::serialize154(healed),
                          &healed_restored)
                .empty() &&
            healed_restored == healed,
        "healed demo round-trips exact");
  // Escaped authored text round-trips byte exact.
  d::State154 escaped = base_state();
  d::Tree154 tree = healthy("escaped_tree");
  tree.title = "A title: 100% \"quoted\" \\ path";
  tree.nodes[0].speaker = "Keeper (senior)";
  tree.nodes[0].text = "Line with %percent and 'quotes'.";
  tree.nodes[0].choices[0].text = "Go: now / later?";
  escaped.trees.push_back(tree);
  d::State154 escaped_restored;
  check(d::deserialize154(d::serialize154(escaped),
                          &escaped_restored)
                .empty() &&
            escaped_restored == escaped,
        "escaped text round-trips exact");
  const d::State154 empty = d::make_default_state154();
  d::State154 empty_restored = demo;
  check(d::deserialize154(d::serialize154(empty),
                          &empty_restored)
                .empty() &&
            empty_restored == empty,
        "empty state round-trips exact");

  struct Case {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<Case> cases;
  const auto add_case = [&cases](std::string mutated,
                                 const char* needle,
                                 const char* what) {
    Case row;
    row.text = std::move(mutated);
    row.needle = needle;
    row.what = what;
    cases.push_back(row);
  };
  add_case(replaced(text, "weftforge-dialogue154 1",
                    "weftforge-dialogue154 2"),
           "header", "bad header refused");
  add_case(replaced(text, "authored_only=1",
                    "authored_only=0"),
           "AuthoredOnlyRequired", "authored-only refused");
  add_case(replaced(text, "capacity=16", "capacity=016"),
           "settings_capacity",
           "non-canonical capacity refused");
  add_case(replaced(text, "capacity=16", "capacity=129"),
           "settings_capacity", "capacity range refused");
  add_case(replaced(text, "variables count=4",
                    "variables count=129"),
           "variables_count_range",
           "variable count range refused");
  add_case(replaced(text, "kind=flag", "kind=boolean"),
           "variable_kind", "bad variable kind refused");
  add_case(replaced(text, "flag=1", "flag=yes"),
           "variable_flag", "bad variable flag refused");
  add_case(replaced(text, "numeric=40", "numeric=040"),
           "variable_numeric",
           "non-canonical numeric refused");
  add_case(replaced(text, "trees count=3", "trees count=x"),
           "trees_count_number", "tree count number refused");
  add_case(replaced(text, "tree id=keeper_talk",
                    "tree id=Keeper_talk"),
           "TreeIdInvalid", "invalid tree id refused");
  add_case(replaced(text, "title=Keeper%20talk",
                    "title=Keeper talk"),
           "tree_shape", "unescaped space refused");
  add_case(replaced(text, "title=Keeper%20talk",
                    "title=Keeper%2ftalk"),
           "tree_title_escape", "lowercase escape refused");
  add_case(replaced(text, "start=greet", "start=gr%65et"),
           "tree_start_escape",
           "escape of safe byte refused");
  add_case(replaced(text, "nodes=5", "nodes=257"),
           "tree_nodes_count", "node count range refused");
  add_case(replaced(text, "terminal=1", "terminal=true"),
           "node_terminal", "bad terminal flag refused");
  add_case(replaced(text, "choices=3", "choices=17"),
           "node_choices_count", "choice count range refused");
  add_case(replaced(text, "condition=flag_set",
                    "condition=flag"),
           "choice_condition", "bad condition kind refused");
  add_case(replaced(text, "comparator=ge", "comparator=gte"),
           "choice_comparator", "bad comparator refused");
  add_case(replaced(text, "threshold=30", "threshold=030"),
           "choice_threshold",
           "non-canonical threshold refused");
  add_case(replaced(text, "end\n", ""), "missing_end",
           "missing end refused");
  add_case(text + "extra\n", "trailing",
           "trailing line refused");
  for (const Case& row : cases) {
    d::State154 target = d::make_demo_state154();
    const std::string target_before = d::serialize154(target);
    const std::string error =
        d::deserialize154(row.text, &target);
    check(!error.empty() && contains(error, row.needle),
          row.what);
    check(d::serialize154(target) == target_before,
          "malformed deserialize target byte-identical");
  }
}

// ---- Headless frames -------------------------------
// The real Quest / Dialogue panel (draw_quest)
// with the quest153 and dialogue154 sections inside, CPU-rasterized.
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

struct Frame154 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame154(Frame154& frame, UiContext& ui, int width,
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
  const int height = 2200;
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

  Frame154 frame;
  frame.panel = sample_panel();
  frame.state.selected_dialogue = "keeper_talk";
  q153::State153& chain = frame.state.quest153;
  check(q153::load_demo153(&chain).empty(),
        "frame load quest153 demo");
  d::State154& dialogue = frame.state.dialogue154;
  check(d::load_demo154(&dialogue).empty(),
        "frame load authored demo");
  dialogue.last_status =
      "loaded authored demo (3 tree rows, 2 distinct, 5 "
      "named diagnostics; authored data only, no "
      "conversation is played)";
  dialogue.last_error =
      "Dialogue154DanglingJump:tree=broken_talk:field="
      "start/go_missing:target:ghost_node:target=unknown";
  render_frame154(frame, ui, width, height);
  const d::Probe154& probe = frame.result.dialogue154_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            frame.result.quest153_probe.diagnostic_count ==
                5 &&
            probe.tree_count == 3 &&
            probe.node_count == 10 &&
            probe.reachable_count == 9 &&
            probe.unreachable_count == 1 &&
            probe.available_count == 2 &&
            probe.diagnostic_count == 5 &&
            probe.node_rows.size() == 15 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "dialogue section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "dialogue_runtime=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("dialogue154_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 5; ++step)
    check(d::heal_first154(&dialogue, nullptr).empty(),
          "frame heal step");
  dialogue.last_error.clear();
  dialogue.last_status =
      "all diagnostics healed (dangling branch removed, "
      "trapped cycle given a disclosed exit, unreachable "
      "node removed, placeholder text authored, "
      "duplicate dropped; dialogue runtime NOT_DONE)";
  render_frame154(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.tree_count == 2 &&
            probe.node_count == 9 &&
            probe.reachable_count == 9 &&
            probe.unreachable_count == 0 &&
            probe.available_count == 7 &&
            probe.summary.status == "ok" &&
            probe.node_rows.size() == 9 &&
            probe.node_rows[0].node_id == "greet" &&
            probe.node_rows[0].available_count == 3 &&
            probe.node_rows[0].status == "ok",
        "healed dialogue stands in frame, rows read");
  (void)capture("dialogue154_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  d::SectionResult154 null_section =
      d::render_section154(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "dialogue section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance154-20261227";
  test_verdict_and_demo();
  test_conditions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor154 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
