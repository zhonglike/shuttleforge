// One-hundred-fifty-first cut B group: editor
// achievement / stat definition upgrade data layer
// (editor_achievement151.h), mounted as a section
// of the existing Achievements / Profile panel
// (panels82 draw_achievements_profile over
// achievement69). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - stat definitions (int/float, counter /
//     maximum / incremental, bounds), achievement
//     definitions (name/description/icon
//     placeholder/hidden/points), stat threshold
//     conditions combined AND/OR, prerequisite
//     achievements, progress evaluation pure
//     function (current/target/percent/unlock,
//     prerequisite blocking, withheld by name);
//   - named diagnostics (duplicate ids, dangling
//     stat/prerequisite, self/cyclic prerequisite,
//     invalid threshold, empty conditions/text,
//     duplicate condition/prerequisite, invalid
//     points/bounds/values) healed one at a time
//     until summary ok;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Achievements / Profile panel frames
//     (the real draw_achievements_profile with the
//     definition section inside) CPU-rasterized to
//     PNG evidence: authored demo diagnostic state,
//     then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: platform achievement sync NOT_DONE,
// persistence NOT_DONE; real window / real click /
// GPU NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor151.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance151-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_achievement151.h"
#include "weftforge/editor/editor_achievement69.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_panels82.h"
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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace ach = wf::editor::achievement151;
namespace ach69 = wf::editor::achievement69;
namespace p82 = wf::editor::panels82;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

// Returns a copy: several call sites pass a
// temporary diagnostics vector, and a pointer into
// it dangles (Windows-host reverify7 editor151: the
// three detail checks read freed memory under
// MSVC and failed while libstdc++ happened to
// keep the bytes).
std::optional<ach::Diagnostic151> diag_of(
    const std::vector<ach::Diagnostic151>& diagnostics,
    ach::DiagnosticKind151 kind, const char* subject) {
  for (const ach::Diagnostic151& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return diagnostic;
  return std::nullopt;
}

ach::StatDef151 make_stat(
    const char* id, ach::StatValueType151 type,
    ach::StatAggregation151 aggregation, double min_value,
    double max_value) {
  ach::StatDef151 stat;
  stat.id = id;
  stat.name = id;
  stat.value_type = type;
  stat.aggregation = aggregation;
  stat.default_value = min_value;
  stat.min_value = min_value;
  stat.max_value = max_value;
  return stat;
}
ach::AchievementDef151 make_def(const char* id,
                                const char* stat_id,
                                double threshold) {
  ach::AchievementDef151 def;
  def.id = id;
  def.name = id;
  def.description = "Authored description";
  def.icon = "icon_placeholder";
  def.points = 10;
  ach::Condition151 condition;
  condition.stat_id = stat_id;
  condition.comparison = ach::Comparison151::GreaterEqual;
  condition.threshold = threshold;
  def.conditions.push_back(condition);
  return def;
}
void expect_refusal(ach::State151& state,
                    const std::string& error,
                    const char* needle, const char* what) {
  check(!error.empty() && contains(error, needle), what);
  (void)state;
}
// Heal until summary ok; every heal must succeed
// and strictly reduce (enforced by the API).
void heal_to_ok(ach::State151& state, const char* what) {
  for (int step = 0; step < 24; ++step) {
    if (ach::diagnostic_count151(state) == 0) break;
    check(ach::heal_first151(&state, nullptr).empty(),
          what);
  }
  check(ach::diagnostic_count151(state) == 0 &&
            ach::summary151(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!ach::kRealWindowVerified &&
            !ach::kRealClickVerified && !ach::kGpuVerified &&
            !ach::kRegisteredAsPanel &&
            ach::kEmbeddedInAchievementPanel &&
            ach::kEditorAppMounted &&
            !ach::kPersistenceDone &&
            !ach::kPlatformSyncDone &&
            ach::kAuthoredDefinitionsOnly &&
            ach::kAppPanelCount151 == 68 &&
            ach::kI18nEntryCount151 == 114 &&
            ach::kCjkMergeCount151 == 359 &&
            !ach::kA3Authorized && !ach::kBeyondUeClaimed,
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
  check(contains(ach::claim_platform_sync151(),
                 "PlatformSyncNotDone") &&
            contains(ach::claim_persistence151(),
                     "PersistenceNotDone") &&
            contains(ach::claim_real_window151(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const ach::State151 empty = ach::make_default_state151();
  check(empty.stats.empty() && empty.achievements.empty() &&
            ach::validate_state151(empty).empty() &&
            ach::diagnostics151(empty).empty() &&
            ach::summary151(empty).status == "ok",
        "default state empty, no diagnostics");
  const ach::Progress151 unknown =
      ach::evaluate_progress151(empty, "nope");
  check(!unknown.known &&
            contains(unknown.status, "ProgressWithheld") &&
            contains(unknown.status, "achievement_unknown"),
        "unknown achievement progress withheld by name");

  const ach::State151 demo = ach::make_demo_state151();
  check(ach::validate_state151(demo).empty(),
        "demo validates structurally");
  const ach::Summary151 summary = ach::summary151(demo);
  check(summary.stat_count == 4 &&
            summary.achievement_count == 9 &&
            summary.value_count == 4 &&
            summary.hidden_count == 1 &&
            summary.total_points == 275 &&
            summary.unlocked_count == 2 &&
            summary.diagnostic_count == 5 &&
            summary.duplicate_count == 1 &&
            summary.dangling_count == 1 &&
            summary.cycle_count == 2 &&
            summary.threshold_count == 1 &&
            summary.status == "5 diagnostics",
        "demo exactly 5 diagnostics named by kind");
  const std::vector<ach::Diagnostic151> diagnostics =
      ach::diagnostics151(demo);
  check(diag_of(diagnostics,
                ach::DiagnosticKind151::
                    DuplicateAchievementId,
                "marathon").has_value() &&
            diag_of(diagnostics,
                    ach::DiagnosticKind151::
                        DanglingStatReference,
                    "broken_ref").has_value() &&
            diag_of(diagnostics,
                    ach::DiagnosticKind151::InvalidThreshold,
                    "impossible_accuracy").has_value() &&
            diag_of(diagnostics,
                    ach::DiagnosticKind151::
                        CyclicPrerequisite,
                    "loop_a").has_value() &&
            diag_of(diagnostics,
                    ach::DiagnosticKind151::
                        CyclicPrerequisite,
                    "loop_b").has_value(),
        "demo diagnostics located by subject");
  const auto dangling = diag_of(
      diagnostics,
      ach::DiagnosticKind151::DanglingStatReference,
      "broken_ref");
  check(dangling.has_value() &&
            contains(dangling->detail, "stat=ghost_stat"),
        "dangling diagnostic names the stat");
  const auto threshold = diag_of(
      diagnostics, ach::DiagnosticKind151::InvalidThreshold,
      "impossible_accuracy");
  check(threshold.has_value() &&
            contains(threshold->detail,
                     "threshold_outside_stat_bounds") &&
            contains(threshold->detail, "threshold=150"),
        "threshold diagnostic names defect and value");

  const std::vector<ach::StatRow151> stat_rows =
      ach::stat_rows151(demo);
  check(stat_rows.size() == 4 &&
            stat_rows[0].value_type == "int" &&
            stat_rows[0].aggregation == "counter" &&
            stat_rows[1].aggregation == "maximum" &&
            stat_rows[2].value_type == "float" &&
            stat_rows[2].aggregation == "incremental" &&
            near(stat_rows[3].current_value, 82.5) &&
            stat_rows[0].status == "ok",
        "demo stat rows read (int/float, aggregations)");
  const std::vector<ach::AchievementRow151> rows =
      ach::achievement_rows151(demo);
  check(rows.size() == 9 && rows[2].hidden &&
            rows[2].points == 75 &&
            rows[2].combine == "or" &&
            rows[1].condition_count == 2 &&
            rows[1].prerequisite_count == 1 &&
            rows[0].icon == "icon_first_steps",
        "demo achievement rows read");
  const std::string footer = ach::describe151(demo);
  check(contains(footer, "registry=68") &&
            contains(footer, "i18n=114") &&
            contains(footer, "cjk_merge=359") &&
            contains(footer, "platform_sync=NOT_DONE") &&
            contains(footer, "persistence=NOT_DONE") &&
            contains(footer, "real_window=NOT_VERIFIED") &&
            contains(footer, "diagnostics=5"),
        "footer caliber");
}

void test_evaluation() {
  const ach::State151 demo = ach::make_demo_state151();
  const ach::Progress151 first =
      ach::evaluate_progress151(demo, "first_steps");
  check(first.known && first.unlocked &&
            first.conditions_met &&
            first.conditions_satisfied == 1 &&
            first.conditions_total == 1 &&
            near(first.current_value, 120.0) &&
            near(first.target_value, 1.0) &&
            first.basis_points == 10000 &&
            near(first.percent, 100.0) &&
            first.status == "unlocked",
        "first_steps unlocked 100%");
  const ach::Progress151 combo =
      ach::evaluate_progress151(demo, "combo_master");
  check(combo.known && combo.unlocked &&
            combo.conditions_satisfied == 2 &&
            !combo.blocked_by_prerequisite,
        "combo_master AND unlocked behind prerequisite");
  const ach::Progress151 sharp =
      ach::evaluate_progress151(demo, "sharpshooter");
  check(sharp.known && !sharp.unlocked &&
            !sharp.conditions_met &&
            sharp.conditions_satisfied == 0 &&
            sharp.bottleneck_stat == "accuracy" &&
            near(sharp.current_value, 82.5) &&
            near(sharp.target_value, 90.0) &&
            sharp.basis_points == 9167 &&
            near(sharp.percent, 91.67) &&
            sharp.status == "in_progress",
        "sharpshooter OR best fraction 91.67%");
  const ach::Progress151 marathon =
      ach::evaluate_progress151(demo, "marathon");
  check(marathon.known && !marathon.unlocked &&
            near(marathon.percent, 45.0) &&
            marathon.basis_points == 4500,
        "marathon 4.5/10 hours 45%");
  const ach::Progress151 broken =
      ach::evaluate_progress151(demo, "broken_ref");
  check(!broken.known &&
            contains(broken.status, "ProgressWithheld") &&
            contains(broken.status,
                     "dangling_stat_reference") &&
            contains(broken.status, "stat=ghost_stat"),
        "broken_ref progress withheld, not 0%");
  const ach::Progress151 loop =
      ach::evaluate_progress151(demo, "loop_a");
  check(!loop.known &&
            contains(loop.status, "ProgressWithheld"),
        "loop_a progress withheld on cycle");
  const ach::Progress151 impossible =
      ach::evaluate_progress151(demo,
                                "impossible_accuracy");
  check(impossible.known && !impossible.unlocked &&
            near(impossible.percent, 55.0),
        "impossible threshold still evaluates 55%");

  // AND bottleneck + prerequisite blocking.
  ach::State151 blocked = demo;
  check(ach::set_stat_value151(&blocked,
                               "enemies_defeated", 50.0)
            .empty(),
        "set enemies 50 (pre-existing diagnostics kept)");
  const ach::Progress151 combo_half =
      ach::evaluate_progress151(blocked, "combo_master");
  check(combo_half.known && !combo_half.unlocked &&
            combo_half.conditions_satisfied == 1 &&
            combo_half.bottleneck_stat ==
                "enemies_defeated" &&
            near(combo_half.percent, 50.0),
        "AND bottleneck is the lowest fraction");
  check(ach::set_stat_value151(&blocked, "accuracy", 95.0)
            .empty(),
        "set accuracy 95");
  const ach::Progress151 gated =
      ach::evaluate_progress151(blocked, "sharpshooter");
  check(gated.known && gated.conditions_met &&
            !gated.unlocked &&
            gated.blocked_by_prerequisite &&
            gated.blocking_prerequisite == "combo_master" &&
            near(gated.percent, 100.0) &&
            contains(gated.status,
                     "blocked_by_prerequisite"),
        "conditions met but prerequisite blocks unlock");

  // Default value fallback when no authored value.
  ach::State151 defaults = demo;
  defaults.values.clear();
  const ach::Progress151 marathon_zero =
      ach::evaluate_progress151(defaults, "marathon");
  check(marathon_zero.known &&
            near(marathon_zero.current_value, 0.0) &&
            near(marathon_zero.percent, 0.0),
        "missing value falls back to stat default");

  // Comparison families.
  using ach::Comparison151;
  check(ach::comparison_holds151(
            Comparison151::GreaterEqual, 5.0, 5.0) &&
            !ach::comparison_holds151(Comparison151::Greater,
                                      5.0, 5.0) &&
            ach::comparison_holds151(
                Comparison151::LessEqual, 5.0, 5.0) &&
            !ach::comparison_holds151(Comparison151::Less,
                                      5.0, 5.0) &&
            ach::comparison_holds151(Comparison151::Equal,
                                     5.0, 5.0) &&
            ach::comparison_holds151(Comparison151::NotEqual,
                                     4.0, 5.0),
        "comparison holds for all six operators");
  ach::Condition151 le;
  le.stat_id = "deaths";
  le.comparison = Comparison151::LessEqual;
  le.threshold = 3.0;
  check(near(ach::condition_fraction151(le, 6.0), 0.5) &&
            near(ach::condition_fraction151(le, 2.0), 1.0),
        "less-equal fraction approaches from above");
  ach::Condition151 eq;
  eq.stat_id = "deaths";
  eq.comparison = Comparison151::Equal;
  eq.threshold = 10.0;
  check(near(ach::condition_fraction151(eq, 10.0), 1.0) &&
            near(ach::condition_fraction151(eq, 5.0), 0.5),
        "equal fraction by distance");
}

void test_diagnostic_kinds() {
  using ach::Comparison151;
  using ach::DiagnosticKind151;
  using ach::StatAggregation151;
  using ach::StatValueType151;
  const auto base_state = []() {
    ach::State151 state;
    state.stats.push_back(make_stat(
        "kills", StatValueType151::Int,
        StatAggregation151::Counter, 0.0, 1000.0));
    state.stats.push_back(make_stat(
        "ratio", StatValueType151::Float,
        StatAggregation151::Maximum, 0.0, 100.0));
    return state;
  };
  // Duplicate stat id.
  {
    ach::State151 state = base_state();
    state.stats.push_back(state.stats[0]);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::DuplicateStatId,
                  "kills").has_value(),
          "duplicate stat id diagnosed");
    heal_to_ok(state, "heal duplicate stat id");
    check(state.stats.size() == 2, "later stat copy dropped");
  }
  // Dangling prerequisite + self prerequisite.
  {
    ach::State151 state = base_state();
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.prerequisites.push_back("ghost_ach");
    state.achievements.push_back(def);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::DanglingPrerequisite,
                  "a_one").has_value(),
          "dangling prerequisite diagnosed");
    heal_to_ok(state, "heal dangling prerequisite");
    check(state.find_achievement("ghost_ach") != nullptr,
          "placeholder prerequisite authored by heal");
  }
  {
    ach::State151 state = base_state();
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.prerequisites.push_back("a_one");
    state.achievements.push_back(def);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::SelfPrerequisite,
                  "a_one").has_value(),
          "self prerequisite diagnosed");
    check(!ach::evaluate_progress151(state, "a_one").known,
          "self prerequisite progress withheld");
    heal_to_ok(state, "heal self prerequisite");
  }
  // Invalid thresholds: non-integral on int stat,
  // trivially satisfied counter threshold.
  {
    ach::State151 state = base_state();
    state.achievements.push_back(
        make_def("a_one", "kills", 2.5));
    const auto diag = diag_of(
        ach::diagnostics151(state),
        DiagnosticKind151::InvalidThreshold, "a_one");
    check(diag.has_value() &&
              contains(diag->detail,
                       "non_integral_threshold_on_int_stat"),
          "non-integral int threshold diagnosed");
    heal_to_ok(state, "heal non-integral threshold");
    check(near(state.achievements[0]
                   .conditions[0]
                   .threshold,
               3.0),
          "threshold rounded to integral");
  }
  {
    ach::State151 state = base_state();
    state.achievements.push_back(
        make_def("a_one", "kills", 0.0));
    const auto diag = diag_of(
        ach::diagnostics151(state),
        DiagnosticKind151::InvalidThreshold, "a_one");
    check(diag.has_value() &&
              contains(diag->detail,
                       "trivially_satisfied_threshold"),
          "trivial counter threshold diagnosed");
    heal_to_ok(state, "heal trivial threshold");
  }
  // Empty conditions (with and without stats).
  {
    ach::State151 state = base_state();
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.conditions.clear();
    state.achievements.push_back(def);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::EmptyConditions,
                  "a_one").has_value(),
          "empty conditions diagnosed");
    heal_to_ok(state, "heal empty conditions");
  }
  {
    ach::State151 state;
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.conditions.clear();
    state.achievements.push_back(def);
    heal_to_ok(state, "heal empty conditions, no stats");
    check(!state.stats.empty(),
          "placeholder stat authored by heal");
  }
  // Duplicate condition / prerequisite.
  {
    ach::State151 state = base_state();
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.conditions.push_back(def.conditions[0]);
    state.achievements.push_back(
        make_def("a_two", "kills", 1.0));
    def.prerequisites.push_back("a_two");
    def.prerequisites.push_back("a_two");
    state.achievements.push_back(def);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::DuplicateCondition,
                  "a_one").has_value() &&
              diag_of(ach::diagnostics151(state),
                      DiagnosticKind151::
                          DuplicatePrerequisite,
                      "a_one").has_value(),
          "duplicate condition/prerequisite diagnosed");
    heal_to_ok(state, "heal duplicates");
  }
  // Empty text fields + invalid points.
  {
    ach::State151 state = base_state();
    state.stats[0].name.clear();
    ach::AchievementDef151 def =
        make_def("a_one", "kills", 1.0);
    def.name.clear();
    def.description.clear();
    def.icon.clear();
    def.points = 5000;
    state.achievements.push_back(def);
    check(ach::diagnostic_count151(state) == 5,
          "empty text x4 + invalid points diagnosed");
    heal_to_ok(state, "heal empty text and points");
    check(state.achievements[0].points == 1000 &&
              state.achievements[0].icon ==
                  "icon_placeholder",
          "points clamped, icon placeholder filled");
  }
  // Stat bounds defects.
  {
    ach::State151 state;
    ach::StatDef151 stat = make_stat(
        "kills", StatValueType151::Int,
        StatAggregation151::Counter, 10.0, 5.0);
    stat.default_value = 7.0;
    state.stats.push_back(stat);
    check(diag_of(ach::diagnostics151(state),
                  DiagnosticKind151::StatBoundsInvalid,
                  "kills").has_value(),
          "min above max diagnosed");
    heal_to_ok(state, "heal swapped bounds");
  }
  {
    ach::State151 state;
    ach::StatDef151 stat = make_stat(
        "kills", StatValueType151::Int,
        StatAggregation151::Counter, -5.0, 10.0);
    stat.default_value = 0.0;
    state.stats.push_back(stat);
    const auto diag = diag_of(
        ach::diagnostics151(state),
        DiagnosticKind151::StatBoundsInvalid, "kills");
    check(diag.has_value() &&
              contains(diag->detail,
                       "counter_min_below_zero"),
          "counter min below zero diagnosed");
    heal_to_ok(state, "heal counter bounds");
  }
  {
    ach::State151 state;
    ach::StatDef151 stat = make_stat(
        "kills", StatValueType151::Int,
        StatAggregation151::Maximum, 0.5, 10.5);
    stat.default_value = 5.0;
    state.stats.push_back(stat);
    heal_to_ok(state, "heal non-integral int bounds");
  }
  // Stat value defects.
  {
    ach::State151 state = base_state();
    ach::StatValue151 value;
    value.stat_id = "kills";
    value.value = 2.5;
    state.values.push_back(value);
    state.values.push_back(value);
    ach::StatValue151 ghost;
    ghost.stat_id = "ghost_stat";
    ghost.value = 1.0;
    state.values.push_back(ghost);
    ach::StatValue151 over;
    over.stat_id = "ratio";
    over.value = 150.0;
    state.values.push_back(over);
    const std::vector<ach::Diagnostic151> diagnostics =
        ach::diagnostics151(state);
    check(diag_of(diagnostics,
                  DiagnosticKind151::DuplicateStatValue,
                  "kills").has_value() &&
              diag_of(diagnostics,
                      DiagnosticKind151::DanglingStatValue,
                      "ghost_stat").has_value() &&
              diag_of(diagnostics,
                      DiagnosticKind151::
                          StatValueTypeMismatch,
                      "kills").has_value() &&
              diag_of(diagnostics,
                      DiagnosticKind151::
                          StatValueOutOfBounds,
                      "ratio").has_value(),
          "stat value defects diagnosed by kind");
    heal_to_ok(state, "heal stat value defects");
  }
  // Demo heal sequence: 5 -> 4 -> 3 -> 2 -> 0 (the
  // cycle heal drops both cycle diagnostics).
  {
    ach::State151 state = ach::make_demo_state151();
    std::vector<std::size_t> counts;
    counts.push_back(ach::diagnostic_count151(state));
    while (ach::diagnostic_count151(state) > 0) {
      std::string healed;
      check(ach::heal_first151(&state, &healed).empty() &&
                !healed.empty(),
            "demo heal step named");
      counts.push_back(ach::diagnostic_count151(state));
    }
    check(counts.size() == 5 && counts[0] == 5 &&
              counts[1] == 4 && counts[2] == 3 &&
              counts[3] == 2 && counts[4] == 0 &&
              ach::summary151(state).status == "ok",
          "demo heals 5-4-3-2-0 to summary ok");
    check(state.find_stat("ghost_stat") != nullptr,
          "dangling heal authored placeholder stat");
    const ach::Progress151 loop =
        ach::evaluate_progress151(state, "loop_a");
    check(loop.known, "loop progress known after heal");
  }
  // Heal with nothing to heal refused by name.
  {
    ach::State151 state = base_state();
    check(contains(ach::heal_first151(&state, nullptr),
                   "NoDiagnostic"),
          "heal without diagnostic refused by name");
    check(contains(ach::heal_first151(nullptr, nullptr),
                   "NullTarget"),
          "heal null refused by name");
  }
  (void)Comparison151::GreaterEqual;
}

void test_edits_and_refusals() {
  using ach::Comparison151;
  using ach::StatAggregation151;
  using ach::StatValueType151;
  ach::State151 state;
  check(ach::add_stat151(
            &state,
            make_stat("kills", StatValueType151::Int,
                      StatAggregation151::Counter, 0.0,
                      1000.0))
            .empty(),
        "add stat");
  check(ach::add_stat151(
            &state,
            make_stat("deaths", StatValueType151::Int,
                      StatAggregation151::Counter, 0.0,
                      1000.0))
            .empty(),
        "add second stat");
  const std::string before = ach::serialize151(state);
  expect_refusal(
      state,
      ach::add_stat151(
          &state,
          make_stat("kills", StatValueType151::Int,
                    StatAggregation151::Counter, 0.0,
                    1000.0)),
      "DuplicateStatId", "duplicate stat edit refused");
  check(ach::serialize151(state) == before,
        "refusal byte-identical (duplicate stat)");
  check(ach::add_achievement151(
            &state, make_def("first_blood", "kills", 1.0))
            .empty(),
        "add achievement");
  ach::AchievementDef151 second =
      make_def("untouchable", "deaths", 1.0);
  second.conditions[0].comparison =
      Comparison151::LessEqual;
  second.prerequisites.push_back("first_blood");
  check(ach::add_achievement151(&state, second).empty(),
        "add achievement with prerequisite");
  check(ach::set_stat_value151(&state, "kills", 3.0)
            .empty() &&
            ach::evaluate_progress151(state, "first_blood")
                .unlocked,
        "authored value unlocks first_blood");
  // Refusals that would create diagnostics.
  const std::string clean_snapshot =
      ach::serialize151(state);
  const auto refused =
      [&state, &clean_snapshot](const std::string& error,
                               const char* needle,
                               const char* what) {
        expect_refusal(state, error, needle, what);
        check(ach::serialize151(state) == clean_snapshot,
              "refusal byte-identical");
      };
  refused(ach::remove_stat151(&state, "kills"),
          "DanglingStatReference",
          "removing referenced stat refused");
  refused(ach::remove_achievement151(&state,
                                     "first_blood"),
          "DanglingPrerequisite",
          "removing prerequisite achievement refused");
  refused(ach::add_achievement151(
              &state, make_def("bad_ref", "ghost", 1.0)),
          "DanglingStatReference",
          "achievement with dangling stat refused");
  refused(ach::add_achievement151(
              &state, make_def("first_blood", "kills", 2.0)),
          "DuplicateAchievementId",
          "duplicate achievement refused");
  refused(ach::set_threshold151(&state, "first_blood", 0,
                                5000.0),
          "InvalidThreshold",
          "threshold outside bounds refused");
  refused(ach::set_threshold151(&state, "first_blood", 0,
                                1.5),
          "InvalidThreshold",
          "non-integral int threshold refused");
  refused(ach::set_points151(&state, "first_blood", 2000),
          "InvalidPoints", "points over cap refused");
  refused(ach::remove_condition151(&state, "first_blood",
                                   0),
          "EmptyConditions",
          "removing last condition refused");
  refused(ach::add_prerequisite151(&state, "first_blood",
                                   "untouchable"),
          "CyclicPrerequisite",
          "cycle-creating prerequisite refused");
  refused(ach::add_prerequisite151(&state, "first_blood",
                                   "first_blood"),
          "SelfPrerequisite", "self prerequisite refused");
  refused(ach::add_prerequisite151(&state, "untouchable",
                                   "first_blood"),
          "DuplicatePrerequisite",
          "duplicate prerequisite refused");
  refused(ach::set_stat_value151(&state, "kills", 5000.0),
          "StatValueOutOfBounds",
          "value outside bounds refused");
  refused(ach::set_stat_value151(&state, "ghost", 1.0),
          "DanglingStatValue", "dangling value refused");
  refused(ach::rename_achievement151(&state, "untouchable",
                                     "first_blood"),
          "DuplicateAchievementId",
          "rename onto existing id refused");
  // Unknown ids refused by name.
  check(contains(ach::remove_stat151(&state, "ghost"),
                 "StatUnknown") &&
            contains(ach::set_points151(&state, "ghost", 1),
                     "AchievementUnknown") &&
            contains(ach::remove_condition151(
                         &state, "first_blood", 9),
                     "ConditionUnknown") &&
            contains(ach::remove_prerequisite151(
                         &state, "first_blood", "ghost"),
                     "PrerequisiteUnknown") &&
            contains(ach::remove_stat_value151(&state,
                                               "deaths"),
                     "ValueUnknown"),
        "unknown ids refused by name");
  check(contains(ach::add_stat151(nullptr, ach::StatDef151()),
                 "NullTarget"),
        "null edit target refused by name");
  // Successful edits: rename rewrites prerequisites,
  // combine/hidden/points/threshold, condition and
  // prerequisite add/remove, value remove.
  check(ach::rename_achievement151(&state, "first_blood",
                                   "opening")
            .empty() &&
            state.find_achievement("untouchable")
                    ->prerequisites[0] == "opening",
        "rename rewrites prerequisite references");
  check(ach::set_hidden151(&state, "untouchable", true)
                .empty() &&
            ach::set_points151(&state, "untouchable", 90)
                .empty() &&
            ach::set_combine151(&state, "untouchable",
                                ach::Combine151::Or)
                .empty() &&
            ach::set_threshold151(&state, "opening", 0, 2.0)
                .empty(),
        "hidden/points/combine/threshold edits");
  ach::Condition151 extra;
  extra.stat_id = "kills";
  extra.comparison = Comparison151::GreaterEqual;
  extra.threshold = 10.0;
  check(ach::add_condition151(&state, "untouchable", extra)
            .empty() &&
            ach::remove_condition151(&state, "untouchable",
                                     1)
                .empty(),
        "add/remove condition");
  check(ach::remove_prerequisite151(&state, "untouchable",
                                    "opening")
            .empty() &&
            ach::add_prerequisite151(&state, "untouchable",
                                     "opening")
                .empty(),
        "remove/add prerequisite");
  check(ach::remove_stat_value151(&state, "kills")
            .empty() &&
            ach::remove_achievement151(&state, "untouchable")
                .empty() &&
            ach::remove_achievement151(&state, "opening")
                .empty() &&
            ach::remove_stat151(&state, "kills").empty() &&
            ach::remove_stat151(&state, "deaths").empty() &&
            ach::summary151(state).status == "ok",
        "removals in dependency order");
  // Pre-existing diagnostics never block heals or
  // unrelated edits; load demo / clear.
  ach::State151 demo;
  check(ach::load_demo151(&demo).empty() &&
            ach::diagnostic_count151(demo) == 5,
        "load authored demo with diagnostics");
  check(ach::set_points151(&demo, "first_steps", 20)
            .empty() &&
            ach::diagnostic_count151(demo) == 5,
        "unrelated edit allowed over diagnostics");
  check(ach::clear151(&demo).empty() &&
            demo.stats.empty() &&
            ach::summary151(demo).status == "ok",
        "clear to empty definitions");
}

void test_serialization() {
  const ach::State151 demo = ach::make_demo_state151();
  const std::string text = ach::serialize151(demo);
  ach::State151 round;
  check(ach::deserialize151(text, &round).empty() &&
            round == demo &&
            ach::serialize151(round) == text &&
            ach::diagnostic_count151(round) == 5,
        "demo round-trip exact, diagnostics preserved");
  ach::State151 healed = demo;
  heal_to_ok(healed, "heal before serialization");
  ach::State151 healed_round;
  check(ach::deserialize151(ach::serialize151(healed),
                            &healed_round)
                .empty() &&
            healed_round == healed,
        "healed state round-trip exact");
  ach::State151 empty_round;
  check(ach::deserialize151(
            ach::serialize151(ach::make_default_state151()),
            &empty_round)
                .empty() &&
            empty_round.stats.empty(),
        "empty state round-trip");
  // Text needing escapes + exact float threshold.
  ach::State151 fancy;
  ach::StatDef151 stat = make_stat(
      "ratio", ach::StatValueType151::Float,
      ach::StatAggregation151::Incremental, -1.5, 2.5);
  stat.name = "Ratio % (authored)";
  fancy.stats.push_back(stat);
  ach::AchievementDef151 def =
      make_def("fancy_one", "ratio", 0.1);
  def.name = "Fancy % One";
  def.description = "Reach 0.1 ratio: yes/no?";
  def.icon = "icons/fancy-one";
  fancy.achievements.push_back(def);
  ach::State151 fancy_round;
  check(ach::deserialize151(ach::serialize151(fancy),
                            &fancy_round)
                .empty() &&
            fancy_round == fancy &&
            near(fancy_round.achievements[0]
                     .conditions[0]
                     .threshold,
                 0.1, 0.0),
        "escaped text + exact float round-trip");

  const auto mutate = [&text](const char* from,
                              const char* to) {
    std::string copy = text;
    const std::size_t at = copy.find(from);
    check(at != std::string::npos, "mutation anchor found");
    if (at != std::string::npos)
      copy.replace(at, std::strlen(from), to);
    return copy;
  };
  struct Case {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<Case> cases;
  cases.push_back(Case{mutate("weftforge-achievement151 1",
                              "weftforge-achievement151 2"),
                       "header", "bad header refused"});
  cases.push_back(
      Case{mutate("settings authored_only=1",
                  "settings authored_only=0"),
           "AuthoredOnlyRequired",
           "authored_only=0 refused"});
  cases.push_back(Case{mutate("stats count=4",
                              "stats count=x"),
                       "stats_count_number",
                       "count number refused"});
  cases.push_back(Case{mutate("stats count=4",
                              "stats count=999"),
                       "stats_count_range",
                       "count range refused"});
  cases.push_back(Case{mutate("stats count=4",
                              "stats count=04"),
                       "stats_count_number",
                       "non-canonical count refused"});
  cases.push_back(Case{mutate("type=int", "type=long"),
                       "stat_line", "bad stat type refused"});
  cases.push_back(
      Case{mutate("aggregation=counter",
                  "aggregation=sum"),
           "stat_line", "bad aggregation refused"});
  cases.push_back(Case{mutate("default=0 ", "default=0.0 "),
                       "stat_line",
                       "non-canonical number refused"});
  cases.push_back(Case{mutate("hidden=0", "hidden=2"),
                       "achievement_line",
                       "bad hidden flag refused"});
  cases.push_back(Case{mutate("points=10", "points=010"),
                       "achievement_line",
                       "non-canonical points refused"});
  cases.push_back(Case{mutate("combine=and", "combine=xor"),
                       "achievement_line",
                       "bad combine refused"});
  cases.push_back(
      Case{mutate("name=First%20Steps",
                  "name=First Steps"),
           "achievement_line",
           "unescaped space refused"});
  cases.push_back(
      Case{mutate("icon=icon_first_steps",
                  "icon=%69con_first_steps"),
           "achievement_line",
           "non-canonical escape refused"});
  cases.push_back(Case{mutate("comparison=ge",
                              "comparison=gte"),
                       "condition_line",
                       "bad comparison refused"});
  cases.push_back(Case{mutate("threshold=1\n",
                              "threshold=nan\n"),
                       "condition_line",
                       "nan threshold refused"});
  cases.push_back(Case{mutate("prerequisite id=first_steps",
                              "prerequisite id=First_Steps"),
                       "prerequisite_line",
                       "bad prerequisite shape refused"});
  cases.push_back(Case{mutate("values count=4",
                              "values count=3"),
                       "missing_end",
                       "short values refused"});
  cases.push_back(
      Case{text.substr(0, text.size() - 4), "missing_end",
           "missing end refused"});
  cases.push_back(Case{text + "extra\n", "trailing",
                       "trailing line refused"});
  for (const Case& row : cases) {
    ach::State151 target = ach::make_demo_state151();
    const std::string target_before =
        ach::serialize151(target);
    const std::string error =
        ach::deserialize151(row.text, &target);
    check(!error.empty() && contains(error, row.needle),
          row.what);
    check(ach::serialize151(target) == target_before,
          "malformed deserialize target byte-identical");
  }
  check(contains(ach::deserialize151(text, nullptr),
                 "NullTarget"),
        "null deserialize target refused");
}

// ---- Headless frames -------------------------------
// The real Achievements / Profile panel
// (draw_achievements_profile) with the definition
// section inside, CPU-rasterized. EditorApp::frame
// needs an RHI device, so this is the real panel
// window, not a captured whole EditorApp frame.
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




ach69::AchievementPanel sample_panel() {
  ach69::AchievementPanel panel;
  ach69::AchievementDef def;
  def.id = "first_steps";
  def.target_count = 1;
  def.points = 10;
  def.reward_ref = "reward_first_steps";
  check(ach69::add_definition(&panel, def).empty(),
        "frame achievement69 add definition");
  ach69::ProfileSlot slot;
  slot.id = "profile_1";
  slot.display_name = "profile_1";
  check(ach69::add_slot(&panel, slot).empty(),
        "frame achievement69 add slot");
  check(ach69::validate_panel(panel).empty(),
        "frame achievement69 panel validates");
  return panel;
}

struct Frame151 {
  p82::AchievementState state;
  ach69::AchievementPanel panel;
  p82::AchievementResult result;
};

void render_frame151(Frame151& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p82::draw_achievements_profile(
      "Achievements / Profile###achievement", &frame.state,
      &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "achievements panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1200;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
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

  Frame151 frame;
  frame.panel = sample_panel();
  ach::State151& definitions = frame.state.achievement151;
  check(ach::load_demo151(&definitions).empty(),
        "frame load authored demo");
  definitions.last_status =
      "loaded authored demo (4 stats, 8 achievements, "
      "5 named diagnostics; icon names are "
      "placeholders, nothing syncs to a platform)";
  definitions.last_error =
      "Achievement151DanglingStatReference:"
      "achievement=broken_ref:stat=ghost_stat:"
      "condition=0";
  render_frame151(frame, ui, width, height);
  const ach::Probe151& probe =
      frame.result.achievement151_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.definitions_shown == 1 &&
            frame.result.slots_shown == 1 &&
            probe.stat_count == 4 &&
            probe.achievement_count == 9 &&
            probe.value_count == 4 &&
            probe.diagnostic_count == 5 &&
            probe.unlocked_count == 2 &&
            probe.stat_rows.size() == 4 &&
            probe.achievement_rows.size() == 9 &&
            probe.diagnostics.size() == 5 &&
            probe.authored_only,
        "definition section inside achievements panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "platform_sync=NOT_DONE") &&
            contains(probe.footer,
                     "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("achievement151_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en achievements panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 4; ++step)
    check(ach::heal_first151(&definitions, nullptr)
              .empty(),
          "frame heal step");
  definitions.last_error.clear();
  definitions.last_status =
      "all diagnostics healed (duplicate dropped, "
      "placeholder stat authored, threshold clamped, "
      "cycle edge removed; platform sync NOT_DONE)";
  render_frame151(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.stat_count == 5 &&
            probe.achievement_count == 8 &&
            probe.summary.status == "ok" &&
            probe.stat_rows.size() == 5 &&
            probe.achievement_rows.size() == 8 &&
            probe.achievement_rows[0].status == "ok" &&
            probe.achievement_rows[0].progress.unlocked,
        "healed definitions stand in frame, rows read");
  (void)capture("achievement151_en_healed.png");

  // Null targets refused by name (legacy paths).
  p82::AchievementResult null_result =
      p82::draw_achievements_profile(
          "Achievements / Profile###achievement", nullptr,
          &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "achievements null state refused by name");
  ach::SectionResult151 null_section =
      ach::render_section151(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "definition section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance151-20261227";
  test_verdict_and_demo();
  test_evaluation();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor151 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
