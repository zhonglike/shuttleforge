// 123rd cut B group: editor autosave /
// crash-recovery data layer
// (editor_autosave123.h, mounted in EditorApp as
// a behaviour + prompt overlay). Covers:
//   - interval config bound refusals named, live
//     config untouched on refusal;
//   - dirty tracking tied to the 116 save point
//     (real History116 view samples: edit dirty,
//     undo onto the save point clean, branch
//     superseding the save point dirty at every
//     cursor), inconsistent samples and clock
//     regression refused by name byte-identical;
//   - due judgement with injected time: waiting /
//     due at dirty_since + interval, already
//     autosaved revision, re-edit due again,
//     refused-write backoff, disabled / clean /
//     prompt-pending reasons named;
//   - recovery file strict serialization
//     round-trip (escaped names, payload framing
//     against marker look-alikes) and the
//     malformed battery (version, carriage
//     returns, unknown / duplicate / missing
//     fields, bad flags / integers / hash,
//     payload length mismatch, trailing bytes,
//     oversize, clean record) each named with
//     the parse target untouched;
//   - new/old comparison (same content by hash,
//     newer / older / same moment, disk unknown)
//     and deterministic UTC formatting;
//   - prompt transactions: recover / discard /
//     later through a host callback, callback
//     refusal keeps the prompt and counts,
//     illegal action / no prompt / null callback
//     named byte-identical, counters explicit;
//   - toast120 notification specs en + zh;
//   - registration verdict: behaviour + overlay,
//     not a panel -- registry stays 68, describe
//     says registered=false;
//   - authored zh copy in the CJK atlas merge
//     (i18n106 authored_autosave list + cjk112),
//     every drawn zh codepoint covered, glyphs
//     resolve in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (recovery
//     prompt card visible over the chrome, toast
//     stack below it, injected Recover click
//     reported and resolved).
// Fixture project names are neutral placeholders;
// no owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected state only); the
// real crash-recovery flow (kill a real editor
// process, relaunch, recover) is NOT_VERIFIED in
// a real process; EditorApp::frame needs an RHI
// device, so the evidence mirrors the chrome
// around the real prompt overlay and toast stack
// (editor_app.cpp is syntax-checked separately;
// its frame tick / open check / resolve paths
// drive exactly the scheduler, format and
// prompt transactions exercised here). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor123.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance123-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_autosave123.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_settings111.h"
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

namespace as = wf::editor::autosave123;
namespace ts = wf::editor::toast120;
namespace rc = wf::editor::recent118;
namespace uh = wf::editor::undohistory116;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;

as::DirtySample123 sample(bool dirty, long long cursor,
                          long long saved,
                          std::uint64_t revision,
                          bool superseded = false) {
  as::DirtySample123 out;
  out.dirty = dirty;
  out.cursor = cursor;
  out.saved_cursor = saved;
  out.save_valid = true;
  out.save_superseded = superseded;
  out.revision = revision;
  return out;
}

as::RecoveryRecord123 fixture_record() {
  as::RecoveryRecord123 record;
  record.project_name = "Fixture Project=One";
  record.scene_file = "main scene.wfscene";
  record.saved_unix = 1700003600;
  record.cursor = 7;
  record.saved_cursor = 5;
  record.save_superseded = false;
  record.dirty = true;
  record.payload_hash = std::string(64, 'a');
  record.payload =
      "{\"format\":\"weftforge-scene\",\n"
      "\"note\":\"payload-end\\npayload-begin\"}";
  return record;
}

void test_flags_registry() {
  check(as::kEditorAppMounted && !as::kRegisteredAsPanel &&
            as::kAppPanelCount123 == 68 &&
            !as::kRealWindowVerified &&
            !as::kRealClickVerified &&
            !as::kRealCrashRecoveryVerified &&
            !as::kGpuUploadVerified && !as::kA3Authorized &&
            !as::kBeyondUeClaimed,
        "123 flags behaviour not panel crash not verified");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  as::State123 state;
  const std::string described = as::describe123(state);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "overlay=true") &&
            contains(described,
                     "crash_recovery_e2e=NOT_VERIFIED") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe panels 68 not registered not verified");
}

void test_config() {
  as::State123 state;
  check(as::validate_config123(state.config).empty() &&
            state.config.enabled &&
            state.config.interval_s == 120.0,
        "default config enabled 120s");
  const as::State123 before = state;
  as::Config123 bad = state.config;
  bad.interval_s = 4.0;
  check(contains(as::set_config123(&state, bad),
                 "IntervalBelowMinRefused") &&
            state == before,
        "interval below min named untouched");
  bad.interval_s = 3601.0;
  check(contains(as::set_config123(&state, bad),
                 "IntervalAboveMaxRefused") &&
            state == before,
        "interval above max named untouched");
  bad.interval_s =
      std::numeric_limits<double>::quiet_NaN();
  check(contains(as::set_config123(&state, bad),
                 "IntervalNotFiniteRefused") &&
            state == before,
        "interval nan named untouched");
  bad = state.config;
  bad.max_payload_bytes = 512;
  check(contains(as::set_config123(&state, bad),
                 "PayloadCapBelowMinRefused") &&
            state == before,
        "payload cap below min named untouched");
  bad.max_payload_bytes = as::kMaxPayloadBytes123 + 1;
  check(contains(as::set_config123(&state, bad),
                 "PayloadCapAboveMaxRefused") &&
            state == before,
        "payload cap above max named untouched");
  check(contains(as::set_config123(nullptr, state.config),
                 "NullTarget"),
        "set config null named");
  as::Config123 good;
  good.enabled = false;
  good.interval_s = 5.0;
  good.max_payload_bytes = as::kMinPayloadBytes123;
  check(as::set_config123(&state, good).empty() &&
            !state.config.enabled &&
            state.config.interval_s == 5.0,
        "boundary config accepted");
  good.interval_s = 3600.0;
  good.max_payload_bytes = as::kMaxPayloadBytes123;
  check(as::set_config123(&state, good).empty(),
        "upper boundary config accepted");
}

void test_sample_and_history() {
  // Real 116 timeline: edit -> dirty, undo onto
  // the save point -> clean, branch over the save
  // point -> superseded dirty everywhere.
  uh::History116 history;
  const auto noop = []() { return std::string(); };
  check(history.execute("Edit A", "", noop, noop).ok(),
        "history edit a");
  history.mark_saved();
  check(history.execute("Edit B", "", noop, noop).ok(),
        "history edit b");
  as::DirtySample123 dirty_sample =
      as::sample_from_view123(history.view(), 10);
  check(dirty_sample.dirty && dirty_sample.cursor == 2 &&
            dirty_sample.saved_cursor == 1 &&
            as::validate_sample123(dirty_sample).empty(),
        "sample dirty cursor past save point");
  check(history.undo().ok(), "history undo to save point");
  const as::DirtySample123 clean_sample =
      as::sample_from_view123(history.view(), 11);
  check(!clean_sample.dirty && clean_sample.cursor == 1,
        "sample clean on save point");
  check(history.execute("Edit C", "", noop, noop).ok(),
        "history branch edit");
  // Save point was at 1, cursor 2 on a new branch:
  // redo suffix (Edit B) retained, save point not
  // superseded (it sits before the fork).
  const as::DirtySample123 branched =
      as::sample_from_view123(history.view(), 12);
  check(branched.dirty && !branched.save_superseded &&
            branched.cursor == 2 &&
            branched.saved_cursor == 1,
        "sample branched dirty save point intact");
  check(history.undo().ok() && history.undo().ok(),
        "history undo to initial");
  check(history.execute("Edit D", "", noop, noop).ok(),
        "history edit over save point");
  const as::DirtySample123 superseded =
      as::sample_from_view123(history.view(), 13);
  check(superseded.dirty && superseded.save_superseded &&
            as::validate_sample123(superseded).empty(),
        "sample superseded dirty");
  check(history.undo().ok(), "history undo superseded");
  const as::DirtySample123 still_dirty =
      as::sample_from_view123(history.view(), 14);
  check(still_dirty.dirty && still_dirty.cursor == 0,
        "superseded dirty even at cursor zero");

  // Inconsistent samples refuse by name.
  as::DirtySample123 bad = sample(false, 2, 1, 1);
  check(contains(as::validate_sample123(bad),
                 "SampleInconsistentRefused"),
        "clean flag past save point inconsistent");
  bad = sample(true, 1, 1, 1);
  check(contains(as::validate_sample123(bad),
                 "SampleInconsistentRefused"),
        "dirty flag on save point inconsistent");
  bad = sample(true, -1, 0, 1);
  check(contains(as::validate_sample123(bad),
                 "SampleCursorRefused"),
        "negative cursor named");
  bad = sample(true, 1, 0, 1);
  bad.save_valid = false;
  check(contains(as::validate_sample123(bad),
                 "SampleSavePointRefused"),
        "invalid save point with cursor named");
  bad.saved_cursor = -1;
  bad.dirty = true;
  check(as::validate_sample123(bad).empty(),
        "no save point dirty sample valid");
  bad = sample(true, 0, 1, 1, true);
  check(contains(as::validate_sample123(bad),
                 "SampleSavePointRefused"),
        "superseded and valid inconsistent");
  bad.save_valid = false;
  check(as::validate_sample123(bad).empty(),
        "superseded retains old saved cursor valid");
}

void test_scheduler() {
  as::State123 state;
  as::Config123 config;
  config.interval_s = 60.0;
  check(as::set_config123(&state, config).empty(),
        "scheduler config 60s");
  check(contains(as::observe123(&state,
                                sample(false, 0, 0, 1),
                                0.0)
                     .error,
                 "NotTrackingRefused"),
        "observe before tracking named");
  check(as::begin_tracking123(&state).empty() &&
            contains(as::begin_tracking123(&state),
                     "AlreadyTrackingRefused"),
        "begin tracking once");
  as::TickResult123 tick =
      as::tick123(&state, sample(false, 0, 0, 1), 0.0);
  check(tick.ok() && !tick.due &&
            tick.reason == as::DueReason123::Clean,
        "clean tick not due");
  tick = as::tick123(&state, sample(true, 1, 0, 2), 10.0);
  check(tick.ok() && tick.became_dirty && !tick.due &&
            tick.reason ==
                as::DueReason123::WaitingInterval &&
            tick.wait_s == 60.0,
        "became dirty waits full interval");
  tick = as::tick123(&state, sample(true, 2, 0, 3), 40.0);
  check(tick.ok() && !tick.became_dirty && !tick.due &&
            tick.wait_s == 30.0,
        "second edit keeps dirty_since anchor");
  tick = as::tick123(&state, sample(true, 2, 0, 3), 69.0);
  check(!tick.due && tick.wait_s == 1.0,
        "one second early not due");
  tick = as::tick123(&state, sample(true, 2, 0, 3), 70.0);
  check(tick.due && tick.reason == as::DueReason123::Due,
        "due at dirty_since plus interval");
  check(as::note_autosave_written123(&state, 70.0).empty() &&
            state.autosaves_written == 1,
        "autosave written counted");
  tick = as::tick123(&state, sample(true, 2, 0, 3), 200.0);
  check(!tick.due &&
            tick.reason ==
                as::DueReason123::AlreadyAutosaved,
        "unchanged revision not rewritten");
  // Anchor is max(dirty_since=10, last_autosave=
  // 70): deadline 130, already passed at 200, so
  // a re-edit after a long idle spell is due at
  // once rather than waiting another interval.
  tick = as::tick123(&state, sample(true, 3, 0, 4), 200.0);
  check(tick.due, "re-edit past deadline due at once");
  // Refused write backs off one interval.
  check(as::note_autosave_refused123(
            &state, 200.0,
            "Autosave123:RecoveryWriteFailed:fixture") ==
            "Autosave123:RecoveryWriteFailed:fixture" &&
            state.autosave_refusals == 1,
        "refused write counted verbatim");
  tick = as::tick123(&state, sample(true, 3, 0, 4), 230.0);
  check(!tick.due && tick.wait_s == 30.0,
        "refusal backoff waits interval");
  tick = as::tick123(&state, sample(true, 3, 0, 4), 260.0);
  check(tick.due, "due again after backoff");
  check(as::note_autosave_written123(&state, 260.0)
            .empty(),
        "second autosave written");
  // Undo onto the save point: clean transition.
  tick = as::tick123(&state, sample(false, 0, 0, 5), 270.0);
  check(tick.became_clean && !tick.due &&
            tick.reason == as::DueReason123::Clean &&
            state.dirty_since_s == -1.0,
        "clean transition clears dirty_since");
  check(contains(as::note_autosave_written123(&state, 271.0),
                 "NotDirtyRefused"),
        "written note while clean named");
  // Disabled config never dues.
  config.enabled = false;
  check(as::set_config123(&state, config).empty(),
        "disable autosave");
  tick = as::tick123(&state, sample(true, 1, 0, 6), 280.0);
  check(!tick.due &&
            tick.reason == as::DueReason123::Disabled,
        "disabled not due");
  config.enabled = true;
  check(as::set_config123(&state, config).empty(),
        "re-enable autosave");
  // Clock regression + inconsistent sample leave
  // the state byte-identical.
  const as::State123 before = state;
  check(contains(as::tick123(&state, sample(true, 1, 0, 6),
                             100.0)
                     .error,
                 "ClockRegressionRefused") &&
            state == before,
        "clock regression named untouched");
  check(contains(as::tick123(&state, sample(false, 3, 0, 7),
                             300.0)
                     .error,
                 "SampleInconsistentRefused") &&
            state == before,
        "inconsistent tick named untouched");
  check(contains(as::due123(state, -1.0).error,
                 "InvalidTimeRefused"),
        "due negative time named");
  check(as::end_tracking123(&state).empty() &&
            contains(as::end_tracking123(&state),
                     "NotTrackingRefused"),
        "end tracking once");
  const as::Due123 untracked = as::due123(state, 300.0);
  check(untracked.ok() && !untracked.due &&
            untracked.reason ==
                as::DueReason123::NotTracking,
        "untracked due reason named");
}

void test_serialization() {
  const as::RecoveryRecord123 record = fixture_record();
  std::string text;
  check(as::serialize_recovery123(record, &text).empty() &&
            contains(text, "shuttleforge-autosave123 v1\n") &&
            contains(text, "project=Fixture%20Project%3DOne") &&
            contains(text, "scene=main%20scene.wfscene") &&
            contains(text, "payload_bytes="),
        "serialize header escaped names");
  as::RecoveryRecord123 parsed;
  check(as::parse_recovery123(text, &parsed).empty() &&
            parsed == record,
        "round trip byte identical record");
  std::string reserialized;
  check(as::serialize_recovery123(parsed, &reserialized)
                .empty() &&
            reserialized == text,
        "reserialize identical text");
  const as::RecoveryWrite123 write =
      as::prepare_recovery_write123("fixtures/project",
                                    record);
  check(write.ok() &&
            write.path ==
                "fixtures/project/"
                "shuttleforge_autosave123.recovery" &&
            write.text == text,
        "prepare write path and text");
  check(contains(as::recovery_path123("").error,
                 "ProjectRootRefused") &&
            contains(as::recovery_path123("a\\b").error,
                 "ProjectRootRefused") &&
            as::recovery_path123("fixtures/project/")
                    .path ==
                "fixtures/project/"
                "shuttleforge_autosave123.recovery",
        "recovery path validation");

  const auto refused = [&text](const std::string& mutated,
                               const char* needle,
                               const char* what) {
    as::RecoveryRecord123 target = fixture_record();
    target.project_name = "sentinel";
    const as::RecoveryRecord123 before = target;
    const std::string error =
        as::parse_recovery123(mutated, &target);
    check(contains(error, needle) && target == before, what);
    (void)text;
  };
  refused("", "EmptyDocumentRefused", "empty refused");
  refused("shuttleforge-autosave123 v2\nmeta x=1\n",
          "RecoveryVersionMismatchRefused",
          "version mismatch named");
  refused("other-format v1\nmeta x=1\n",
          "BadHeaderRefused", "foreign header named");
  std::string mutated = text;
  mutated.replace(mutated.find('\n'), 1, "\r\n");
  refused(mutated, "CarriageReturnRefused",
          "carriage return named");
  mutated = text;
  mutated.replace(mutated.find("dirty=1"), 7, "dirty=0");
  refused(mutated, "CleanRecoveryRefused",
          "clean record refused");
  mutated = text;
  mutated.replace(mutated.find("dirty=1"), 7, "dirty=2");
  refused(mutated, "BadFlagRefused", "bad flag named");
  mutated = text;
  mutated.replace(mutated.find("cursor=7"), 8, "cursor=07");
  refused(mutated, "BadIntegerRefused",
          "leading zero integer named");
  mutated = text;
  mutated.replace(mutated.find("hash=") + 5, 64,
                  std::string(64, 'A'));
  refused(mutated, "PayloadHashRefused",
          "uppercase hash named");
  mutated = text;
  mutated.replace(mutated.find("scene="), 6, "scenex=");
  refused(mutated, "UnknownFieldRefused",
          "unknown field named");
  mutated = text;
  mutated.replace(
      mutated.find("scene=main%20scene.wfscene"), 26,
      "cursor=7");
  refused(mutated, "DuplicateFieldRefused",
          "duplicate field named");
  mutated = text;
  mutated.erase(mutated.find(" dirty=1"), 8);
  refused(mutated, "BadMetaLineRefused",
          "missing field named");
  mutated = text + "trailing";
  refused(mutated, "PayloadLengthMismatchRefused",
          "trailing bytes named");
  mutated = text.substr(0, text.size() - 5);
  refused(mutated, "PayloadLengthMismatchRefused",
          "truncated payload named");
  mutated = text;
  mutated.replace(mutated.find("payload-begin"), 13,
                  "payload-begix");
  refused(mutated, "BadPayloadFrameRefused",
          "bad begin marker named");
  mutated = text;
  mutated.replace(mutated.find("Fixture%20"), 10,
                  "Fixture ");
  refused(mutated, "BadMetaLineRefused",
          "unescaped space named");
  mutated = text;
  mutated.replace(mutated.find("%3D"), 3, "%3d");
  refused(mutated, "NonCanonicalEscapeRefused",
          "lowercase escape named");
  // Oversize against a small cap.
  as::RecoveryRecord123 target;
  check(contains(as::parse_recovery123(text, &target, 16),
                 "PayloadOversizeRefused"),
        "oversize payload named");
  check(contains(as::serialize_recovery123(record, nullptr),
                 "NullTarget") &&
            contains(as::parse_recovery123(text, nullptr),
                     "NullTarget"),
        "null targets named");
  as::RecoveryRecord123 bad = record;
  bad.payload.clear();
  std::string sink;
  check(contains(as::serialize_recovery123(bad, &sink),
                 "PayloadEmptyRefused"),
        "empty payload serialize named");
  bad = record;
  bad.saved_unix = -5;
  check(contains(as::serialize_recovery123(bad, &sink),
                 "SavedUnixRefused"),
        "negative saved unix named");
}

void test_comparison_and_time() {
  const as::RecoveryMeta123 meta =
      as::meta_of123(fixture_record());
  as::Comparison123 comparison = as::compare_recovery123(
      meta, 1700000000, std::string(64, 'b'));
  check(comparison.relation ==
                as::Relation123::RecoveryNewer &&
            comparison.delta_s == 3600 &&
            !comparison.same_content,
        "recovery newer by one hour");
  comparison = as::compare_recovery123(
      meta, 1700007200, std::string(64, 'b'));
  check(comparison.relation ==
                as::Relation123::RecoveryOlder &&
            comparison.delta_s == -3600,
        "recovery older by one hour");
  comparison = as::compare_recovery123(
      meta, 1700003600, std::string(64, 'b'));
  check(comparison.relation ==
            as::Relation123::SameMoment,
        "same moment different content");
  comparison = as::compare_recovery123(
      meta, 1700007200, std::string(64, 'a'));
  check(comparison.relation ==
                as::Relation123::SameContent &&
            comparison.same_content,
        "same content beats clock");
  comparison = as::compare_recovery123(meta, -1, "");
  check(comparison.relation ==
                as::Relation123::DiskUnknown &&
            comparison.disk_unix == -1,
        "disk unknown named");
  check(as::format_unix_utc123(0) ==
            "1970-01-01 00:00:00 UTC" &&
            as::format_unix_utc123(1700000000) ==
                "2023-11-14 22:13:20 UTC" &&
            as::format_unix_utc123(-1) == "unknown",
        "utc formatting deterministic");
}

void test_prompt() {
  as::State123 state;
  check(as::begin_tracking123(&state).empty(),
        "prompt tracking");
  const as::RecoveryMeta123 meta =
      as::meta_of123(fixture_record());
  const as::Comparison123 comparison =
      as::compare_recovery123(meta, 1700000000,
                              std::string(64, 'b'));
  const auto ok_callback =
      [](as::PromptAction123,
         const as::RecoveryMeta123&) {
        return std::string();
      };
  // Resolve with no prompt: named, byte-identical.
  as::State123 before = state;
  as::ResolveResult123 result = as::resolve_prompt123(
      &state, as::PromptAction123::Recover, ok_callback);
  check(contains(result.error, "NoPromptRefused") &&
            state == before,
        "resolve without prompt named untouched");
  check(as::begin_prompt123(&state, meta, comparison)
                .empty() &&
            state.prompt.active &&
            state.prompts_shown == 1,
        "prompt raised counted");
  before = state;
  check(contains(as::begin_prompt123(&state, meta,
                                     comparison),
                 "PromptAlreadyActiveRefused") &&
            state == before,
        "second prompt named untouched");
  // Illegal action / null callback: byte-identical.
  result = as::resolve_prompt123(
      &state, static_cast<as::PromptAction123>(9),
      ok_callback);
  check(contains(result.error,
                 "IllegalPromptActionRefused") &&
            state == before,
        "illegal action named untouched");
  result = as::resolve_prompt123(
      &state, as::PromptAction123::Recover, nullptr);
  check(contains(result.error, "NullCallbackRefused") &&
            state == before,
        "null callback named untouched");
  // Prompt pending blocks autosave due.
  check(as::tick123(&state, sample(true, 8, 5, 20), 1000.0)
                .reason ==
            as::DueReason123::PromptPending,
        "prompt pending blocks due");
  // Callback refusal keeps the prompt, counts.
  result = as::resolve_prompt123(
      &state, as::PromptAction123::Recover,
      [](as::PromptAction123,
         const as::RecoveryMeta123&) {
        return std::string(
            "Autosave123:RecoveryPayloadRefused:fixture");
      });
  check(contains(result.error, "RecoveryPayloadRefused") &&
            result.prompt_still_active &&
            state.prompt.active &&
            state.prompt_refusals == 1,
        "callback refusal keeps prompt counted");
  // Later defers, prompt and file stand.
  result = as::resolve_prompt123(
      &state, as::PromptAction123::Later, ok_callback);
  check(result.ok() && result.prompt_still_active &&
            state.prompt.active &&
            state.prompt.deferrals == 1 &&
            state.deferred_total == 1,
        "later defers counted");
  // Recover succeeds and clears.
  result = as::resolve_prompt123(
      &state, as::PromptAction123::Recover, ok_callback);
  check(result.ok() && !state.prompt.active &&
            state.recovered_total == 1,
        "recover clears counted");
  // Discard path on a fresh prompt.
  check(as::begin_prompt123(&state, meta, comparison)
            .empty(),
        "prompt raised again");
  result = as::resolve_prompt123(
      &state, as::PromptAction123::Discard, ok_callback);
  check(result.ok() && !state.prompt.active &&
            state.discarded_total == 1 &&
            state.prompts_shown == 2,
        "discard clears counted");
  // Invalid meta refuses.
  as::RecoveryMeta123 bad_meta = meta;
  bad_meta.payload_hash = "short";
  before = state;
  check(contains(as::begin_prompt123(&state, bad_meta,
                                     comparison),
                 "PayloadHashRefused") &&
            state == before,
        "bad meta prompt named untouched");
}

void test_toast_specs() {
  const ts::PushSpec120 written = as::toast_spec123(
      as::ToastEvent123::Written, i18n::Language::En,
      "Fixture");
  check(written.level == ts::Level120::Info &&
            written.title == "Autosaved" &&
            written.ttl_s == 3.0 &&
            written.action_id.empty(),
        "written toast spec");
  const ts::PushSpec120 failed = as::toast_spec123(
      as::ToastEvent123::WriteFailed, i18n::Language::ZhCn,
      "fixture refusal");
  check(failed.level == ts::Level120::Error &&
            failed.title == "自动保存失败" &&
            failed.ttl_s == 0.0 &&
            failed.action_id == "retry_autosave123" &&
            failed.action_label == "重试",
        "failed toast sticky retry zh");
  const ts::PushSpec120 prompt = as::toast_spec123(
      as::ToastEvent123::PromptFound, i18n::Language::ZhCn,
      "detail");
  check(prompt.level == ts::Level120::Warning &&
            prompt.title == "恢复未保存的修改" &&
            prompt.ttl_s == 0.0 &&
            prompt.action_id == "autosave_recover123" &&
            prompt.action_label == "恢复",
        "prompt toast sticky recover zh");
  const ts::PushSpec120 deferred = as::toast_spec123(
      as::ToastEvent123::Deferred, i18n::Language::En, "");
  check(deferred.dedup_key == prompt.dedup_key &&
            deferred.ttl_s == 6.0,
        "deferred toast merges with prompt toast");
  // Specs push cleanly into the real queue.
  ts::ToastQueue120 queue;
  check(ts::push_toast120(&queue, prompt, 0.0).ok() &&
            ts::push_toast120(&queue, deferred, 1.0).merged &&
            queue.toasts.size() == 1,
        "prompt and deferred merge in queue");
}

void test_atlas() {
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114,
        "atlas codepoints over 114 table");
  const auto in_merge = [&codepoints](std::uint32_t cp) {
    return std::binary_search(
        codepoints.merge_codepoints.begin(),
        codepoints.merge_codepoints.end(), cp);
  };
  bool drawn_covered = true;
  std::size_t drawn_cps = 0;
  for (const std::string& text : as::drawn_zh_copy123()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      drawn_covered = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      ++drawn_cps;
      if (!in_merge(cp)) drawn_covered = false;
    }
  }
  check(drawn_covered && drawn_cps > 0,
        "every drawn autosave zh codepoint in merge set");
  check(i18n::authored_autosave_zh_copy106().size() ==
            as::drawn_zh_copy123().size(),
        "authored autosave copy lockstep size");
  std::printf(
      "EVIDENCE atlas merge=%zu authored_extra=%zu "
      "drawn_zh_cps=%zu\n",
      codepoints.merge_codepoints.size(),
      codepoints.authored_extra_count, drawn_cps);
  UiContext ui;
  check(ui.init().ok(), "ui init for atlas");
  check(ui.cjk_merged() &&
            ui.cjk_glyph_count() ==
                codepoints.merge_codepoints.size(),
        "ui atlas full merge incl autosave copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : as::drawn_zh_copy123()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "autosave zh glyphs resolve no fallback");
  (void)ui.end_frame();
  ui.shutdown();
}
// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (cut-110/113/118/119 route).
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



// Prompt fixture: dirty tracking state with a
// standing recovery prompt (recovery newer).
as::State123 fixture_state() {
  as::State123 state;
  (void)as::begin_tracking123(&state);
  (void)as::observe123(&state, sample(true, 7, 5, 42), 10.0);
  const as::RecoveryMeta123 meta =
      as::meta_of123(fixture_record());
  const as::Comparison123 comparison =
      as::compare_recovery123(meta, 1700000000,
                              std::string(64, 'b'));
  (void)as::begin_prompt123(&state, meta, comparison);
  return state;
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  const th::Theme theme = th::dark_theme();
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
  const auto render_whole =
      [&](const as::State123& state,
          ts::ToastQueue120* toasts,
          const s110::EditorSettings110& settings,
          as::WholeWindowProbe123* probe) {
        i18n::I18nState language = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            as::render_whole_window123(state, toasts,
                                       settings, copy,
                                       theme, 1.0, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };
  const auto region_gray28 =
      [&](const std::vector<std::uint8_t>& image, int x0,
          int y0, int x1, int y1) {
        std::size_t count = 0;
        for (int y = y0; y < y1; ++y)
          for (int x = x0; x < x1; ++x) {
            const std::size_t pixel =
                (static_cast<std::size_t>(y) *
                     static_cast<std::size_t>(width) +
                 static_cast<std::size_t>(x)) *
                4;
            if (image[pixel] == 28 && image[pixel + 1] == 28 &&
                image[pixel + 2] == 28)
              ++count;
          }
        return count;
      };

  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  as::State123 state = fixture_state();
  ts::ToastQueue120 toasts;
  check(ts::push_toast120(
            &toasts,
            as::toast_spec123(
                as::ToastEvent123::PromptFound,
                i18n::Language::En,
                "An autosave is newer than the saved "
                "scene."),
            0.5)
            .ok(),
        "prompt toast pushed");

  // EN whole window: prompt card centred and
  // visible, toast stack below it.
  as::WholeWindowProbe123 en_probe;
  check(render_whole(state, &toasts, en_settings, &en_probe)
                .empty() &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8,
        "en whole chrome panels 68");
  check(en_probe.prompt.drawn &&
            en_probe.prompt.title ==
                "Recover unsaved changes" &&
            contains(en_probe.prompt.detail, "newer") &&
            en_probe.toast_overlay.drawn == 1 &&
            en_probe.toast_overlay.warning_drawn == 1,
        "en prompt drawn toast warning");
  check(en_probe.prompt.recover_x0 <
                en_probe.prompt.discard_x0 &&
            en_probe.prompt.discard_x0 <
                en_probe.prompt.later_x0 &&
            en_probe.prompt.recover_y0 >=
                en_probe.prompt.y0 &&
            en_probe.prompt.recover_y1 <=
                en_probe.prompt.y1,
        "en prompt button rects ordered inside card");
  const std::vector<std::uint8_t> en_image =
      capture("autosave123_en_prompt.png");
  check(region_gray28(
            en_image,
            static_cast<int>(en_probe.prompt.x0) + 8,
            static_cast<int>(en_probe.prompt.y0) + 8,
            static_cast<int>(en_probe.prompt.x1) - 8,
            static_cast<int>(en_probe.prompt.y1) - 8) >
            5000,
        "en prompt card rasterized");
  std::printf(
      "EVIDENCE en prompt x0=%.1f y0=%.1f x1=%.1f y1=%.1f "
      "title=%s\n",
      en_probe.prompt.x0, en_probe.prompt.y0,
      en_probe.prompt.x1, en_probe.prompt.y1,
      en_probe.prompt.title.c_str());

  // Injected click on Recover, then resolve it
  // through the transactional prompt model.
  const auto click_at = [&](float cx, float cy,
                            as::WholeWindowProbe123* probe) {
    for (int step = 0; step < 3; ++step) {
      std::vector<wf::WindowEvent> events;
      wf::WindowEvent move;
      move.type = wf::WindowEventType::MouseMoved;
      move.mouse_x = cx;
      move.mouse_y = cy;
      events.push_back(move);
      if (step == 1) {
        wf::WindowEvent press;
        press.type = wf::WindowEventType::MouseButtonPressed;
        press.button = wf::MouseButton::Left;
        press.mouse_x = cx;
        press.mouse_y = cy;
        events.push_back(press);
      }
      if (step == 2) {
        wf::WindowEvent release;
        release.type =
            wf::WindowEventType::MouseButtonReleased;
        release.button = wf::MouseButton::Left;
        release.mouse_x = cx;
        release.mouse_y = cy;
        events.push_back(release);
      }
      ui.begin_frame(events, static_cast<std::uint32_t>(width),
                     static_cast<std::uint32_t>(height),
                     1.0f, 1.0f / 60.0f);
      i18n::I18nState language = en_settings.language;
      const s111::LocalizedCopy111 copy =
          s111::build_localized_copy111(
              rc::app_i18n_table118(), &language);
      (void)as::render_whole_window123(state, &toasts,
                                       en_settings, copy,
                                       theme, 1.0, probe);
      (void)ui.end_frame();
    }
  };
  as::WholeWindowProbe123 click_probe;
  click_at((en_probe.prompt.recover_x0 +
            en_probe.prompt.recover_x1) *
               0.5f,
           (en_probe.prompt.recover_y0 +
            en_probe.prompt.recover_y1) *
               0.5f,
           &click_probe);
  check(click_probe.prompt.clicked &&
            click_probe.prompt.clicked_action ==
                as::PromptAction123::Recover,
        "injected recover click reported");
  const as::ResolveResult123 resolved =
      as::resolve_prompt123(
          &state, click_probe.prompt.clicked_action,
          [](as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string();
          });
  check(resolved.ok() && !state.prompt.active &&
            state.recovered_total == 1,
        "recover click resolved prompt cleared");

  // ZH whole window with the prompt standing
  // again (fresh fixture) and the zh toast.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  as::State123 zh_state = fixture_state();
  ts::ToastQueue120 zh_toasts;
  check(ts::push_toast120(
            &zh_toasts,
            as::toast_spec123(
                as::ToastEvent123::PromptFound,
                i18n::Language::ZhCn,
                "自动保存比已保存的场景更新。"),
            0.5)
            .ok(),
        "zh prompt toast pushed");
  as::WholeWindowProbe123 zh_probe;
  check(render_whole(zh_state, &zh_toasts, zh_settings,
                     &zh_probe)
                .empty() &&
            zh_probe.view_menu_items == 68 &&
            zh_probe.prompt.drawn &&
            zh_probe.prompt.title == "恢复未保存的修改" &&
            contains(zh_probe.prompt.detail, "更新") &&
            zh_probe.toast_overlay.drawn == 1,
        "zh prompt drawn title detail toast");
  const std::vector<std::uint8_t> zh_image =
      capture("autosave123_zh_prompt.png");
  check(region_gray28(
            zh_image,
            static_cast<int>(zh_probe.prompt.x0) + 8,
            static_cast<int>(zh_probe.prompt.y0) + 8,
            static_cast<int>(zh_probe.prompt.x1) - 8,
            static_cast<int>(zh_probe.prompt.y1) - 8) >
            5000,
        "zh prompt card rasterized");
  std::printf(
      "EVIDENCE zh prompt x0=%.1f y0=%.1f x1=%.1f y1=%.1f "
      "title=%s\n",
      zh_probe.prompt.x0, zh_probe.prompt.y0,
      zh_probe.prompt.x1, zh_probe.prompt.y1,
      zh_probe.prompt.title.c_str());

  // No prompt: card absent, no error; null toast
  // queue and broken theme refuse named.
  as::State123 idle_state;
  (void)as::begin_tracking123(&idle_state);
  ts::ToastQueue120 no_toasts;
  as::WholeWindowProbe123 idle_probe;
  check(render_whole(idle_state, &no_toasts, en_settings,
                     &idle_probe)
                .empty() &&
            !idle_probe.prompt.drawn &&
            idle_probe.toast_overlay.drawn == 0,
        "idle whole window no prompt no toast");
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  check(contains(as::render_whole_window123(
                     idle_state, nullptr, en_settings,
                     s111::LocalizedCopy111(), theme, 0.0,
                     nullptr),
                 "NullTarget"),
        "whole window null toasts refused named");
  th::Theme broken = theme;
  broken.tokens.clear();
  as::PromptProbe123 broken_probe;
  check(!as::render_prompt123(zh_state, broken,
                              i18n::Language::En,
                              &broken_probe)
             .empty(),
        "invalid theme prompt refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance123-20261227";
  test_flags_registry();
  test_config();
  test_sample_and_history();
  test_scheduler();
  test_serialization();
  test_comparison_and_time();
  test_prompt();
  test_toast_specs();
  test_atlas();
  test_frames(dir);
  std::printf("editor123 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
