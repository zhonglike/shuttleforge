// One-hundred-sixty-first cut B group: editor
// status effect / buff definition upgrade data
// layer (editor_buff161.h), mounted as a section
// of the existing Quest / Dialogue panel
// (panels79 draw_quest over quest64, directly
// below the loot160 section and above the
// skill156 section; no buff panel exists in the
// registry and effects sit beside the skills and
// loot that would grant them). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - buff definitions (id, name, category
//     buff/debuff/neutral, duration timed/instant/
//     permanent with the legitimate zero pairing
//     stated, stack policy refresh/stack/
//     independent/strongest-only/replace with its
//     limit, dispel dispellable/purge-only/
//     undispellable with its purge class,
//     attribute modifiers flat milliunits and
//     percentage basis points, tick interval and
//     per-tick amount); full-stack totals, total
//     ticks / tick amount and the dispel verdict
//     as pure functions withheld by name;
//   - named diagnostics (duplicate id, empty
//     name, invalid duration, invalid stack
//     limit, stack policy conflict, dispel class
//     missing/conflict, empty modifiers, unknown
//     attribute, duplicate modifier, empty
//     modifier, invalid modifier value, invalid
//     tick, authored capacity) healed one at a
//     time, strictly reducing, until summary ok;
//     instant and permanent zero durations, a
//     permanent tick aura and no tick authored
//     are legitimate and never diagnosed;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Quest / Dialogue panel frames (the
//     real draw_quest with the buff161 section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: runtime buff application NOT_DONE,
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
//   tests/test_editor161.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance161-20261227).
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

#include "weftforge/editor/editor_buff161.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_craft159.h"
#include "weftforge/editor/editor_dialogue154.h"
#include "weftforge/editor/editor_inventory155.h"
#include "weftforge/editor/editor_loot160.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_quest153.h"
#include "weftforge/editor/editor_quest64.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_shop158.h"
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

namespace bf = wf::editor::buff161;
namespace lt = wf::editor::loot160;
namespace cr = wf::editor::craft159;
namespace q64 = wf::editor::quest64;
namespace q153 = wf::editor::quest153;
namespace d154 = wf::editor::dialogue154;
namespace inv = wf::editor::inventory155;
namespace sh = wf::editor::shop158;
namespace sk = wf::editor::skill156;
namespace p79 = wf::editor::panels79;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const bf::Diagnostic161* diag_of(
    const std::vector<bf::Diagnostic161>& diagnostics,
    bf::DiagnosticKind161 kind, const char* subject) {
  for (const bf::Diagnostic161& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

// A clean one-buff state: timed 10000ms, stack to
// four, dispellable magic, tick 2500ms for 2000
// milli, move_speed +1000bp and armor +3000
// milli per stack.
bf::Buff161 haste() {
  bf::Buff161 buff = bf::make_buff161(
      "haste", "Haste", bf::Category161::Buff,
      bf::DurationKind161::Timed, 10000,
      bf::StackPolicy161::Stack, 4,
      bf::Dispel161::Dispellable, bf::DispelClass161::Magic,
      2500, 2000, "Quickened step and guard.");
  buff.modifiers.push_back(
      bf::make_modifier161("move_speed", 0, 1000));
  buff.modifiers.push_back(
      bf::make_modifier161("armor", 3000, 0));
  return buff;
}
bf::State161 clean_state() {
  bf::State161 state;
  state.buffs.push_back(haste());
  return state;
}

void test_verdict_and_demo() {
  check(!bf::kRealWindowVerified && !bf::kRealClickVerified &&
            !bf::kGpuVerified && !bf::kRegisteredAsPanel &&
            bf::kEmbeddedInQuestPanel &&
            bf::kEditorAppMounted && !bf::kRuntimeBuffDone &&
            !bf::kPersistenceDone && bf::kAuthoredBuffOnly &&
            bf::kAppPanelCount161 == 68 &&
            bf::kI18nEntryCount161 == 114 &&
            bf::kCjkMergeCount161 == 359 &&
            !bf::kA3Authorized && !bf::kBeyondUeClaimed,
        "verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const auto codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(bf::claim_runtime_buff161(),
                 "RuntimeBuffNotDone"),
        "runtime buff claim named");
  check(contains(bf::claim_persistence161(),
                 "PersistenceNotDone"),
        "persistence claim named");
  check(contains(bf::claim_real_window161(),
                 "RealWindowNotVerified"),
        "real window claim named");
  check(bf::known_attributes161().size() == 18 &&
            bf::attribute_known161("move_speed") &&
            !bf::attribute_known161("luck"),
        "known attribute table");

  bf::State161 demo = bf::make_demo_state161();
  check(bf::validate_state161(demo).empty(),
        "demo validates structurally");
  const bf::Summary161 summary = bf::summary161(demo);
  check(summary.buff_count == 9 &&
            summary.distinct_buff_count == 8 &&
            summary.modifier_count == 10 &&
            summary.total_full_stack_flat_milli == 14000 &&
            summary.total_full_stack_percent_bp == -5000 &&
            summary.total_tick_amount_milli == -140000 &&
            summary.withheld_buff_count == 5 &&
            summary.tick_withheld_count == 6 &&
            summary.diagnostic_count == 6 &&
            summary.definition_count == 2 &&
            summary.modifier_diag_count == 2 &&
            summary.dispel_count == 1 &&
            summary.capacity_count == 0 &&
            summary.status == "diagnostics",
        "demo summary exact");
  const std::vector<bf::Diagnostic161> diagnostics =
      bf::diagnostics161(demo);
  check(diagnostics.size() == 6 &&
            diagnostics[0].kind ==
                bf::DiagnosticKind161::UnknownAttribute &&
            diagnostics[0].subject == "venom" &&
            diagnostics[1].kind ==
                bf::DiagnosticKind161::InvalidDuration &&
            diagnostics[1].subject == "rally" &&
            diagnostics[2].kind ==
                bf::DiagnosticKind161::InvalidStackLimit &&
            diagnostics[2].subject == "curse_of_frailty" &&
            diagnostics[3].kind ==
                bf::DiagnosticKind161::EmptyModifiers &&
            diagnostics[3].subject == "second_wind" &&
            diagnostics[4].kind ==
                bf::DiagnosticKind161::DispelClassMissing &&
            diagnostics[4].subject == "frostbite" &&
            diagnostics[5].kind ==
                bf::DiagnosticKind161::DuplicateBuffId &&
            diagnostics[5].subject == "swift_wind",
        "demo exactly six diagnostics in order");
  check(diag_of(diagnostics,
                bf::DiagnosticKind161::UnknownAttribute,
                "venom") == &diagnostics[0] &&
            diag_of(diagnostics,
                    bf::DiagnosticKind161::InvalidTick,
                    "venom") == nullptr,
        "diagnostic lookup by kind and subject");
  check(contains(diagnostics[0].detail,
                 "Buff161UnknownAttribute:subject=venom") &&
            contains(diagnostics[4].detail,
                     "dispel=dispellable:dispel_class=none"),
        "demo diagnostics named in detail");
  const bf::BuffEvaluation161 swift =
      bf::evaluate_buff161(demo, "swift_wind");
  check(swift.known && swift.withheld &&
            contains(swift.status, "reason=DuplicateBuffId") &&
            swift.tick_withheld &&
            contains(swift.tick_status,
                     "reason=NoTickAuthored") &&
            swift.full_stack_percent_bp == 6500,
        "swift withheld by name, known totals stand");
  const bf::BuffEvaluation161 frost =
      bf::evaluate_buff161(demo, "frostbite");
  check(!frost.withheld && frost.status == "ok" &&
            frost.full_stack_percent_bp == -4000 &&
            frost.total_ticks == 3 &&
            frost.total_tick_amount_milli == -18000 &&
            contains(bf::dispel_verdict161(
                         demo, "frostbite",
                         bf::DispelClass161::Magic, false),
                     "reason=DispelClassMissing"),
        "dispel defect withholds verdict only");
  const bf::BuffEvaluation161 unknown =
      bf::evaluate_buff161(demo, "no_such_buff");
  check(!unknown.known && unknown.withheld &&
            contains(unknown.status, "reason=UnknownBuff"),
        "unknown buff evaluation withheld by name");
  check(contains(bf::describe161(demo), "buff161") &&
            contains(bf::describe161(demo), "registry=68") &&
            contains(bf::describe161(demo),
                     "runtime_buff=NOT_DONE") &&
            contains(bf::describe161(demo),
                     "diagnostics=6"),
        "describe demo caliber");

  // Heal one at a time, strictly reducing 6..0.
  const char* healed_kinds[6] = {
      "UnknownAttribute:", "InvalidDuration:",
      "InvalidStackLimit:", "EmptyModifiers:",
      "DispelClassMissing:", "DuplicateBuffId:"};
  for (int step = 0; step < 6; ++step) {
    std::string healed;
    check(bf::heal_first161(&demo, &healed).empty(),
          "demo heal step succeeds");
    check(contains(healed, healed_kinds[step]) &&
              contains(healed, "disclosed"),
          "demo heal names kind, discloses placeholder");
    check(bf::diagnostic_count161(demo) ==
              static_cast<std::size_t>(5 - step),
          "demo heal strictly reduces");
  }
  const bf::Summary161 healed_summary = bf::summary161(demo);
  check(healed_summary.status == "ok" &&
            healed_summary.buff_count == 8 &&
            healed_summary.modifier_count == 11 &&
            healed_summary.total_full_stack_flat_milli ==
                19000 &&
            healed_summary.total_full_stack_percent_bp == 0 &&
            healed_summary.total_tick_amount_milli ==
                -140000 &&
            healed_summary.withheld_buff_count == 0 &&
            healed_summary.tick_withheld_count == 5,
        "healed demo summary ok exact");
  std::string healed;
  const std::string before = bf::serialize161(demo);
  check(contains(bf::heal_first161(&demo, &healed),
                 "NoDiagnostic") &&
            bf::serialize161(demo) == before,
        "heal with no diagnostic refused byte-identical");
}

void test_pure_functions() {
  const bf::State161 state = clean_state();
  const bf::Buff161& buff = state.buffs[0];
  check(bf::diagnostic_count161(state) == 0 &&
            bf::summary161(state).status == "ok",
        "clean state summary ok");
  check(bf::full_stack_percent_bp161(buff, "move_speed") ==
                4000 &&
            bf::full_stack_flat_milli161(buff, "armor") ==
                12000 &&
            bf::full_stack_flat_milli161(buff, "stamina") ==
                0 &&
            bf::buff_full_stack_flat_milli161(buff) == 12000 &&
            bf::buff_full_stack_percent_bp161(buff) == 4000,
        "full-stack totals add per stack");
  check(bf::total_ticks161(buff) == 4 &&
            bf::total_tick_amount_milli161(buff) == 8000 &&
            bf::full_stack_tick_amount_milli161(buff) ==
                32000,
        "total ticks and tick amount exact");
  const bf::BuffEvaluation161 evaluation =
      bf::evaluate_buff161(state, "haste");
  check(evaluation.known && !evaluation.withheld &&
            !evaluation.tick_withheld &&
            evaluation.status == "ok" &&
            evaluation.tick_status == "ok",
        "clean evaluation not withheld");
  check(bf::dispel_verdict161(state, "haste",
                              bf::DispelClass161::Magic,
                              false) == "dispellable" &&
            bf::dispel_verdict161(state, "haste",
                                  bf::DispelClass161::Curse,
                                  false) ==
                "not_dispellable:ClassMismatch" &&
            contains(bf::dispel_verdict161(
                         state, "no_such_buff",
                         bf::DispelClass161::Magic, false),
                     "reason=UnknownBuff"),
        "dispel verdict branches");

  // Legitimate authored states, never diagnosed:
  // instant zero duration, permanent tick aura,
  // purge-only curse, neutral replace, no tick.
  bf::State161 legit;
  bf::Buff161 instant = bf::make_buff161(
      "mend", "Mend", bf::Category161::Buff,
      bf::DurationKind161::Instant, 0,
      bf::StackPolicy161::Refresh, 1,
      bf::Dispel161::Undispellable, bf::DispelClass161::None,
      0, 0, "Restores at once.");
  instant.modifiers.push_back(
      bf::make_modifier161("max_health", 25000, 0));
  bf::Buff161 aura = bf::make_buff161(
      "thorn_aura", "Thorn aura", bf::Category161::Neutral,
      bf::DurationKind161::Permanent, 0,
      bf::StackPolicy161::Replace, 1,
      bf::Dispel161::PurgeOnly, bf::DispelClass161::Enrage,
      2000, -3000, "Thorns until purged.");
  aura.modifiers.push_back(
      bf::make_modifier161("armor", 2000, 0));
  legit.buffs.push_back(instant);
  legit.buffs.push_back(aura);
  check(bf::diagnostic_count161(legit) == 0,
        "instant/permanent/purge-only legitimate");
  const bf::BuffEvaluation161 aura_eval =
      bf::evaluate_buff161(legit, "thorn_aura");
  check(!aura_eval.withheld && aura_eval.tick_withheld &&
            contains(aura_eval.tick_status,
                     "reason=PermanentDuration") &&
            bf::total_ticks161(aura) == 0,
        "permanent tick total withheld by name");
  check(bf::dispel_verdict161(legit, "thorn_aura",
                              bf::DispelClass161::Enrage,
                              false) ==
                "not_dispellable:PurgeOnly" &&
            bf::dispel_verdict161(legit, "thorn_aura",
                                  bf::DispelClass161::Enrage,
                                  true) == "dispellable" &&
            bf::dispel_verdict161(legit, "mend",
                                  bf::DispelClass161::Magic,
                                  true) ==
                "not_dispellable:Undispellable",
        "purge-only and undispellable verdicts");
  const std::vector<bf::BuffRow161> rows =
      bf::buff_rows161(legit);
  check(rows.size() == 2 && rows[0].duration == "instant" &&
            rows[1].duration == "permanent" &&
            rows[0].status == "ok" && rows[1].status == "ok",
        "buff rows read duration semantics");
  const std::vector<bf::ModifierRow161> modifier_rows =
      bf::modifier_rows161(state);
  check(modifier_rows.size() == 2 &&
            modifier_rows[0].full_stack_percent_bp == 4000 &&
            modifier_rows[1].full_stack_flat_milli == 12000,
        "modifier rows full-stack figures");
}

// One diagnostic at a time: named, healed in one
// step, strictly reducing to summary ok.
void expect_single_heal(bf::State161 state,
                        bf::DiagnosticKind161 kind,
                        const char* what) {
  const std::vector<bf::Diagnostic161> diagnostics =
      bf::diagnostics161(state);
  check(diagnostics.size() == 1 &&
            diagnostics[0].kind == kind,
        what);
  std::string healed;
  check(bf::heal_first161(&state, &healed).empty() &&
            bf::diagnostic_count161(state) == 0 &&
            bf::summary161(state).status == "ok",
        what);
}

void test_diagnostic_kinds() {
  {
    bf::State161 state = clean_state();
    state.buffs.push_back(haste());
    expect_single_heal(state,
                       bf::DiagnosticKind161::DuplicateBuffId,
                       "duplicate buff id heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].name = "  ";
    expect_single_heal(state,
                       bf::DiagnosticKind161::EmptyBuffName,
                       "empty buff name heal");
    check(!bf::evaluate_buff161(state, "haste").withheld,
          "empty name does not withhold totals");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].duration_ms = 0;
    state.buffs[0].tick_interval_ms = 0;
    state.buffs[0].tick_amount_milli = 0;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidDuration,
                       "timed zero duration heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].duration_kind =
        bf::DurationKind161::Instant;
    state.buffs[0].duration_ms = 5000;
    state.buffs[0].stack_policy = bf::StackPolicy161::Refresh;
    state.buffs[0].max_stacks = 1;
    state.buffs[0].tick_interval_ms = 0;
    state.buffs[0].tick_amount_milli = 0;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidDuration,
                       "instant nonzero duration heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].duration_kind =
        bf::DurationKind161::Permanent;
    state.buffs[0].duration_ms = -1;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidDuration,
                       "permanent nonzero duration heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].stack_policy = bf::StackPolicy161::Refresh;
    state.buffs[0].max_stacks = 3;
    expect_single_heal(
        state, bf::DiagnosticKind161::InvalidStackLimit,
        "refresh three stacks heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].max_stacks = 0;
    expect_single_heal(
        state, bf::DiagnosticKind161::InvalidStackLimit,
        "stack zero limit heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].duration_kind =
        bf::DurationKind161::Instant;
    state.buffs[0].duration_ms = 0;
    state.buffs[0].tick_interval_ms = 0;
    state.buffs[0].tick_amount_milli = 0;
    expect_single_heal(
        state, bf::DiagnosticKind161::StackPolicyConflict,
        "instant stack conflict heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].dispel_class = bf::DispelClass161::None;
    expect_single_heal(
        state, bf::DiagnosticKind161::DispelClassMissing,
        "dispel class missing heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].dispel = bf::Dispel161::Undispellable;
    expect_single_heal(
        state, bf::DiagnosticKind161::DispelClassConflict,
        "dispel class conflict heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers.clear();
    expect_single_heal(state,
                       bf::DiagnosticKind161::EmptyModifiers,
                       "empty modifiers heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers[0].attribute = "luck";
    expect_single_heal(
        state, bf::DiagnosticKind161::UnknownAttribute,
        "unknown attribute heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers.push_back(
        bf::make_modifier161("armor", 1000, 0));
    expect_single_heal(
        state, bf::DiagnosticKind161::DuplicateModifier,
        "duplicate modifier heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers[0].percent_bp = 0;
    expect_single_heal(state,
                       bf::DiagnosticKind161::EmptyModifier,
                       "empty modifier heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers[0].percent_bp = -10000;
    expect_single_heal(
        state, bf::DiagnosticKind161::InvalidModifierValue,
        "minus hundred percent heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].tick_interval_ms = 0;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidTick,
                       "tick amount without interval heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].tick_amount_milli = 0;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidTick,
                       "tick interval zero amount heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].tick_interval_ms = 20000;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidTick,
                       "tick longer than duration heal");
  }
  {
    bf::State161 state = clean_state();
    state.buffs[0].duration_kind =
        bf::DurationKind161::Instant;
    state.buffs[0].duration_ms = 0;
    state.buffs[0].stack_policy = bf::StackPolicy161::Refresh;
    state.buffs[0].max_stacks = 1;
    expect_single_heal(state,
                       bf::DiagnosticKind161::InvalidTick,
                       "instant tick heal");
  }
  {
    bf::State161 state = clean_state();
    state.capacity = 1;
    bf::Buff161 second = haste();
    second.id = "ward";
    state.buffs.push_back(second);
    expect_single_heal(state,
                       bf::DiagnosticKind161::CapacityExceeded,
                       "buff capacity heal");
  }
  {
    bf::State161 state = clean_state();
    state.max_modifiers_per_buff = 1;
    expect_single_heal(state,
                       bf::DiagnosticKind161::CapacityExceeded,
                       "modifier capacity heal");
  }
  // Withheld naming under a diagnostic.
  {
    bf::State161 state = clean_state();
    state.buffs[0].modifiers[0].attribute = "luck";
    const bf::BuffEvaluation161 evaluation =
        bf::evaluate_buff161(state, "haste");
    check(evaluation.withheld &&
              contains(evaluation.status,
                       "reason=UnknownAttribute") &&
              evaluation.tick_withheld &&
              contains(evaluation.tick_status,
                       "reason=UnknownAttribute"),
          "totals withheld by name under diagnostic");
    const std::vector<bf::ModifierRow161> rows =
        bf::modifier_rows161(state);
    check(rows[0].status == "UnknownAttribute" &&
              rows[0].full_stack_percent_bp == 0,
          "unknown modifier row named, contributes zero");
  }
}

void test_edits_and_refusals() {
  bf::State161 state = clean_state();
  const auto refused = [&state](const std::string& error,
                                const char* needle,
                                const char* what) {
    check(contains(error, needle), what);
  };
  std::string before = bf::serialize161(state);
  refused(bf::add_buff161(&state, haste()),
          "EditCreatesDiagnostic", "add duplicate refused");
  check(bf::serialize161(state) == before,
        "refusal byte-identical");
  bf::Buff161 ward = haste();
  ward.id = "ward";
  check(bf::add_buff161(&state, ward).empty() &&
            state.buffs.size() == 2,
        "add buff");
  check(bf::rename_buff_id161(&state, "ward", "aegis")
            .empty() &&
            state.find_buff("aegis") != nullptr,
        "rename buff id");
  before = bf::serialize161(state);
  refused(bf::rename_buff_id161(&state, "aegis", "haste"),
          "EditCreatesDiagnostic", "rename to existing refused");
  refused(bf::rename_buff_id161(&state, "aegis", "Bad Id"),
          "BuffIdInvalid", "rename invalid id refused");
  refused(bf::set_buff_name161(&state, "aegis", ""),
          "EditCreatesDiagnostic", "empty name edit refused");
  refused(bf::set_duration161(&state, "aegis",
                              bf::DurationKind161::Timed, 0),
          "EditCreatesDiagnostic", "timed zero edit refused");
  refused(bf::set_duration161(&state, "aegis",
                              bf::DurationKind161::Instant,
                              1000),
          "EditCreatesDiagnostic",
          "instant nonzero edit refused");
  refused(bf::set_stack161(&state, "aegis",
                           bf::StackPolicy161::Refresh, 3),
          "EditCreatesDiagnostic", "refresh stacks refused");
  refused(bf::set_dispel161(&state, "aegis",
                            bf::Dispel161::Dispellable,
                            bf::DispelClass161::None),
          "EditCreatesDiagnostic", "dispel class refused");
  refused(bf::set_tick161(&state, "aegis", 0, 5000),
          "EditCreatesDiagnostic", "tick amount refused");
  refused(bf::add_modifier161(
              &state, "aegis",
              bf::make_modifier161("luck", 1000, 0)),
          "EditCreatesDiagnostic", "unknown attribute refused");
  refused(bf::add_modifier161(
              &state, "aegis",
              bf::make_modifier161("armor", 1000, 0)),
          "EditCreatesDiagnostic", "duplicate modifier refused");
  refused(bf::set_modifier_percent161(&state, "aegis", 0,
                                      -10000),
          "EditCreatesDiagnostic", "percent floor refused");
  refused(bf::set_capacity161(&state, 1),
          "EditCreatesDiagnostic", "capacity shrink refused");
  refused(bf::set_buff_name161(&state, "no_such_buff", "X"),
          "BuffUnknown", "unknown buff edit refused");
  refused(bf::remove_modifier161(&state, "aegis", 9),
          "ModifierUnknown", "unknown modifier refused");
  check(bf::serialize161(state) == before,
        "all refusals byte-identical");

  // Atomic pair edits move between legitimate
  // states with no intermediate diagnostic.
  check(bf::set_duration161(&state, "aegis",
                            bf::DurationKind161::Permanent, 0)
            .empty() &&
            bf::set_stack161(&state, "aegis",
                             bf::StackPolicy161::StrongestOnly,
                             1)
                .empty() &&
            bf::set_dispel161(&state, "aegis",
                              bf::Dispel161::PurgeOnly,
                              bf::DispelClass161::Curse)
                .empty() &&
            bf::set_tick161(&state, "aegis", 0, 0).empty() &&
            bf::diagnostic_count161(state) == 0,
        "atomic pair edits clean");
  check(bf::set_buff_category161(&state, "aegis",
                                 bf::Category161::Neutral)
            .empty() &&
            bf::set_buff_description161(&state, "aegis",
                                        "A ward.")
                .empty() &&
            bf::add_modifier161(
                &state, "aegis",
                bf::make_modifier161("stamina", 5000, 0))
                .empty() &&
            bf::set_modifier_attribute161(&state, "aegis", 2,
                                          "dodge_chance")
                .empty() &&
            bf::set_modifier_flat161(&state, "aegis", 2, 0)
                .empty() == false,
        "modifier edits, emptying refused");
  check(bf::set_modifier_percent161(&state, "aegis", 2, 500)
            .empty() &&
            bf::swap_modifiers161(&state, "aegis", 0, 2)
                .empty() &&
            state.find_buff("aegis")->modifiers[0].attribute ==
                "dodge_chance",
        "modifier percent and swap");
  check(bf::remove_modifier161(&state, "aegis", 0).empty() &&
            bf::remove_modifier161(&state, "aegis", 0).empty(),
        "remove modifiers down to one");
  before = bf::serialize161(state);
  refused(bf::remove_modifier161(&state, "aegis", 0),
          "EditCreatesDiagnostic",
          "removing last modifier refused");
  check(bf::serialize161(state) == before,
        "last modifier refusal byte-identical");
  check(bf::set_limits161(&state, 32, 8).empty() &&
            state.capacity == 32 &&
            bf::remove_buff161(&state, "aegis").empty() &&
            state.buffs.size() == 1,
        "limits and remove buff");

  // Pre-existing diagnostics never block unrelated
  // edits or heals.
  bf::State161 demo = bf::make_demo_state161();
  check(bf::set_buff_name161(&demo, "ember_burn",
                             "Ember burn II")
            .empty() &&
            bf::diagnostic_count161(demo) == 6,
        "unrelated edit under diagnostics");
  check(bf::clear161(&demo).empty() && demo.buffs.empty() &&
            bf::load_demo161(&demo).empty() &&
            bf::diagnostic_count161(demo) == 6,
        "clear and load demo");
  check(contains(bf::add_buff161(nullptr, haste()),
                 "NullTarget") &&
            contains(bf::remove_buff161(nullptr, "haste"),
                     "NullTarget") &&
            contains(bf::load_demo161(nullptr), "NullTarget") &&
            contains(bf::heal_first161(nullptr, nullptr),
                     "NullTarget") &&
            contains(bf::deserialize161("", nullptr),
                     "NullTarget"),
        "null targets refused by name");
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
  const bf::State161 demo = bf::make_demo_state161();
  const std::string text = bf::serialize161(demo);
  bf::State161 round;
  check(bf::deserialize161(text, &round).empty() &&
            round == demo &&
            bf::serialize161(round) == text &&
            bf::diagnostic_count161(round) == 6,
        "demo round-trip exact, diagnostics preserved");
  const bf::State161 clean = clean_state();
  bf::State161 clean_round;
  check(bf::deserialize161(bf::serialize161(clean),
                           &clean_round)
                .empty() &&
            clean_round == clean,
        "clean round-trip exact");
  bf::State161 escaped = clean_state();
  escaped.buffs[0].name = "Haste (greater) 100%";
  escaped.buffs[0].description = "Line one, two; three.";
  bf::State161 escaped_round;
  check(bf::deserialize161(bf::serialize161(escaped),
                           &escaped_round)
                .empty() &&
            escaped_round == escaped,
        "percent-encoded text round-trip exact");

  const auto malformed = [&text](const std::string& broken,
                                 const char* needle,
                                 const char* what) {
    bf::State161 target = clean_state();
    const std::string target_before =
        bf::serialize161(target);
    check(contains(bf::deserialize161(broken, &target),
                   needle) &&
              bf::serialize161(target) == target_before,
          what);
  };
  malformed(replaced(text, "weftforge-buff161 1",
                     "weftforge-buff161 2"),
            "Malformed:header", "bad header refused");
  malformed(replaced(text, "authored_only=1",
                     "authored_only=0"),
            "AuthoredOnlyRequired", "authored only refused");
  malformed(replaced(text, "capacity=64", "capacity=064"),
            "Malformed:settings_capacity",
            "noncanonical capacity refused");
  malformed(replaced(text, "capacity=64", "capacity=999"),
            "Malformed:settings_capacity",
            "capacity range refused");
  malformed(replaced(text, "buffs count=9", "buffs count=99"),
            "Malformed:buff_shape", "buff count refused");
  malformed(replaced(text, "buffs count=9", "buffs count=x"),
            "Malformed:buffs_count_number",
            "buff count number refused");
  malformed(replaced(text, "category=buff", "category=hex"),
            "Malformed:buff_category", "bad category refused");
  malformed(replaced(text, "duration_kind=timed",
                     "duration_kind=long"),
            "Malformed:buff_duration_kind",
            "bad duration kind refused");
  malformed(replaced(text, "duration_ms=12000",
                     "duration_ms=012000"),
            "Malformed:buff_duration_ms",
            "noncanonical duration refused");
  malformed(replaced(text, "stack_policy=stack",
                     "stack_policy=many"),
            "Malformed:buff_stack_policy",
            "bad stack policy refused");
  malformed(replaced(text, "dispel=dispellable",
                     "dispel=maybe"),
            "Malformed:buff_dispel", "bad dispel refused");
  malformed(replaced(text, "dispel_class=magic",
                     "dispel_class=holy"),
            "Malformed:buff_dispel_class",
            "bad dispel class refused");
  malformed(replaced(text, "attribute=move_speed",
                     "attribute=MoveSpeed"),
            "AttributeIdInvalid", "invalid attribute refused");
  malformed(replaced(text, "percent_bp=800",
                     "percent_bp=+800"),
            "Malformed:modifier_percent_bp",
            "signed percent refused");
  malformed(replaced(text, "name=Swift%20wind",
                     "name=Swift%2fwind"),
            "Malformed:buff_name_escape",
            "lowercase escape refused");
  malformed(replaced(text, "name=Swift%20wind",
                     "name=Swift wind"),
            "Malformed:buff_shape",
            "unescaped space refused");
  malformed(replaced(text, "id=swift_wind", "id=SwiftWind"),
            "BuffIdInvalid", "invalid buff id refused");
  malformed(text.substr(0, text.size() - 4),
            "Malformed:missing_end", "missing end refused");
  malformed(text + "extra\n", "Malformed:trailing",
            "trailing text refused");
  malformed("", "Malformed:header", "empty text refused");
}
// Headless frame evidence: the real draw_quest
// with the buff161 section inside,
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

struct Frame161 {
  p79::QuestState state;
  q64::QuestPanel panel;
  p79::QuestResult result;
};

void render_frame161(Frame161& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p79::draw_quest(
      "Quest / Dialogue###quest", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "quest panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 7200;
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

  Frame161 frame;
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
  sh::State158& shop = frame.state.shop158;
  check(sh::load_demo158(&shop).empty(),
        "frame load shop158 demo");
  cr::State159& craft = frame.state.craft159;
  check(cr::load_demo159(&craft).empty(),
        "frame load craft159 demo");
  lt::State160& loot = frame.state.loot160;
  check(lt::load_demo160(&loot).empty(),
        "frame load loot160 demo");
  bf::State161& buff = frame.state.buff161;
  check(bf::load_demo161(&buff).empty(),
        "frame load authored demo");
  buff.last_status =
      "loaded authored demo (9 buff rows, 8 distinct, "
      "6 named diagnostics; authored data only, "
      "nothing is applied)";
  buff.last_error =
      "Buff161UnknownAttribute:subject=venom:field="
      "modifier:luck:modifier=0:attribute=unknown:"
      "flat_milli=1000:percent_bp=0";
  sk::State156& skill = frame.state.skill156;
  check(sk::load_demo156(&skill).empty(),
        "frame load skill156 demo");
  render_frame161(frame, ui, width, height);
  const bf::Probe161& probe = frame.result.buff161_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.quests_shown == 1 &&
            frame.result.dialogues_shown == 1 &&
            !frame.result.executed &&
            frame.result.quest153_probe.diagnostic_count ==
                5 &&
            frame.result.dialogue154_probe
                    .diagnostic_count == 5 &&
            frame.result.inventory155_probe
                    .diagnostic_count == 5 &&
            frame.result.shop158_probe.diagnostic_count ==
                5 &&
            frame.result.craft159_probe.diagnostic_count ==
                5 &&
            frame.result.loot160_probe.diagnostic_count ==
                6 &&
            frame.result.skill156_probe.diagnostic_count ==
                5 &&
            probe.buff_count == 9 &&
            probe.modifier_count == 10 &&
            probe.total_full_stack_flat_milli == 14000 &&
            probe.total_full_stack_percent_bp == -5000 &&
            probe.total_tick_amount_milli == -140000 &&
            probe.diagnostic_count == 6 &&
            probe.buff_rows.size() == 9 &&
            probe.modifier_rows.size() == 12 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "buff section inside quest panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer, "runtime_buff=NOT_DONE") &&
            contains(probe.footer, "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("buff161_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en quest panel rasterized");
  std::printf("EVIDENCE en footer=%s\n", probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(bf::heal_first161(&buff, nullptr).empty(),
          "frame heal step");
  buff.last_error.clear();
  buff.last_status =
      "all diagnostics healed (unknown attribute "
      "reassigned, duration authored, stack limit "
      "authored, placeholder modifier added, purge "
      "class assigned, duplicate buff dropped; "
      "runtime buff NOT_DONE)";
  render_frame161(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.buff_count == 8 &&
            probe.modifier_count == 11 &&
            probe.total_full_stack_flat_milli == 19000 &&
            probe.total_full_stack_percent_bp == 0 &&
            probe.total_tick_amount_milli == -140000 &&
            probe.summary.status == "ok" &&
            probe.modifier_rows.size() == 11 &&
            probe.buff_rows[2].buff_id == "stone_skin" &&
            probe.buff_rows[2].duration == "permanent" &&
            probe.buff_rows[2].status == "ok" &&
            probe.modifier_rows[5].attribute ==
                "max_health",
        "healed buff stands in frame, rows read");
  (void)capture("buff161_en_healed.png");

  // Null targets refused by name (legacy paths).
  p79::QuestResult null_result = p79::draw_quest(
      "Quest / Dialogue###quest", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "quest panel null state refused by name");
  bf::SectionResult161 null_section =
      bf::render_section161(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "buff section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance161-20261227";
  test_verdict_and_demo();
  test_pure_functions();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor161 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
