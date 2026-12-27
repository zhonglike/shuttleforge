// One-hundred-fifty-second cut B group: editor
// save-slot management upgrade data layer
// (editor_saveslot152.h), mounted as a section of
// the existing Save slots panel (panels85
// draw_save_slots over save63). Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - slot table metadata (id, name, kind,
//     occupied/quarantined, timestamp from an
//     injected clock, version, declared versus
//     actual size, payload checksum, thumbnail
//     placeholder, playtime, chapter, completion)
//     and the pure load verdict (loadable or
//     withheld by name, never invented);
//   - named corruption diagnostics (duplicate id,
//     checksum mismatch, truncated payload, size
//     mismatch, version too new / too old, missing
//     metadata, future timestamp, invalid playtime
//     / completion, over size cap, empty slot with
//     metadata, occupied slot empty payload,
//     capacity exceeded) healed one at a time
//     until summary ok, corruption quarantined;
//   - transactional edits with named refusals
//     byte-identical, including edits that would
//     create a diagnostic;
//   - strict serialization round-trip (diagnostic
//     states round-trip as diagnostics) and named
//     malformed-text refusals;
//   - headless Save slots panel frames (the real
//     draw_save_slots with the metadata section
//     inside) CPU-rasterized to PNG evidence:
//     authored demo diagnostic state, then healed.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: real file IO NOT_DONE, cloud save
// NOT_DONE, persistence NOT_DONE; real window /
// real click / GPU NOT_VERIFIED (injected ImGui IO
// + CPU rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor152.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance152-20261227).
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
#include "weftforge/editor/editor_panels85.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_save63.h"
#include "weftforge/editor/editor_saveslot152.h"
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

namespace sv = wf::editor::saveslot152;
namespace sv63 = wf::editor::save63;
namespace p85 = wf::editor::panels85;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const sv::Diagnostic152* diag_of(
    const std::vector<sv::Diagnostic152>& diagnostics,
    sv::DiagnosticKind152 kind, const char* subject) {
  for (const sv::Diagnostic152& diagnostic : diagnostics)
    if (diagnostic.kind == kind &&
        diagnostic.subject == subject)
      return &diagnostic;
  return nullptr;
}

sv::Slot152 healthy(const char* id, std::int64_t now) {
  return sv::make_slot152(id, id,
                          std::string("payload-") + id,
                          now - 60, 3, "chapter_01", 600,
                          2500);
}

// A refusal must be named and leave the state
// byte-identical (serialize152).
template <typename Fn>
void expect_refusal(sv::State152& state, Fn&& edit,
                    const char* needle, const char* what) {
  const std::string before = sv::serialize152(state);
  const std::string error = edit();
  check(!error.empty() && contains(error, needle), what);
  check(sv::serialize152(state) == before,
        "refusal byte-identical");
}

void heal_to_ok(sv::State152& state, const char* what) {
  for (int step = 0; step < 32; ++step) {
    if (sv::diagnostic_count152(state) == 0) break;
    check(sv::heal_first152(&state, nullptr).empty(), what);
  }
  check(sv::diagnostic_count152(state) == 0 &&
            sv::summary152(state).status == "ok",
        what);
}

void test_verdict_and_demo() {
  check(!sv::kRealWindowVerified &&
            !sv::kRealClickVerified && !sv::kGpuVerified &&
            !sv::kRegisteredAsPanel &&
            sv::kEmbeddedInSavePanel &&
            sv::kEditorAppMounted && !sv::kFileIoDone &&
            !sv::kCloudSaveDone && !sv::kPersistenceDone &&
            sv::kAuthoredSlotsOnly &&
            sv::kAppPanelCount152 == 68 &&
            sv::kI18nEntryCount152 == 114 &&
            sv::kCjkMergeCount152 == 359 &&
            !sv::kA3Authorized && !sv::kBeyondUeClaimed,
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
  check(contains(sv::claim_file_io152(), "FileIoNotDone") &&
            contains(sv::claim_cloud_save152(),
                     "CloudSaveNotDone") &&
            contains(sv::claim_persistence152(),
                     "PersistenceNotDone") &&
            contains(sv::claim_real_window152(),
                     "RealWindowNotVerified"),
        "honest-gap claims refused by name");

  const sv::State152 empty = sv::make_default_state152();
  check(empty.slots.empty() &&
            sv::validate_state152(empty).empty() &&
            sv::diagnostics152(empty).empty() &&
            sv::summary152(empty).status == "ok" &&
            sv::summary152(empty).loadable_count == 0,
        "empty table validates, summary ok");
  check(sv::format_playtime152(-1) == "unknown" &&
            sv::format_playtime152(45) == "45s" &&
            sv::format_playtime152(125) == "2m05s" &&
            sv::format_playtime152(3661) == "1h01m01s",
        "playtime formatting, unknown named not zero");
  check(sv::compute_checksum152("") == 2166136261u &&
            sv::compute_checksum152("a") !=
                sv::compute_checksum152("b"),
        "checksum is FNV-1a over payload bytes");

  const sv::State152 demo = sv::make_demo_state152();
  check(sv::validate_state152(demo).empty(),
        "demo validates structurally (diagnostics only)");
  const sv::Summary152 summary = sv::summary152(demo);
  check(summary.slot_count == 9 &&
            summary.distinct_count == 8 &&
            summary.occupied_count == 8 &&
            summary.empty_count == 1 &&
            summary.quarantined_count == 0 &&
            summary.loadable_count == 1 &&
            summary.withheld_count == 7 &&
            summary.diagnostic_count == 6 &&
            summary.checksum_count == 1 &&
            summary.size_count == 1 &&
            summary.version_count == 2 &&
            summary.metadata_count == 1 &&
            summary.status == "diagnostics",
        "demo summary: 9 rows, 6 diagnostics, 1 loadable");
  const std::vector<sv::Diagnostic152> diagnostics =
      sv::diagnostics152(demo);
  check(diag_of(diagnostics,
                sv::DiagnosticKind152::ChecksumMismatch,
                "slot_03") != nullptr &&
            diag_of(diagnostics,
                    sv::DiagnosticKind152::TruncatedPayload,
                    "slot_04") != nullptr &&
            diag_of(diagnostics,
                    sv::DiagnosticKind152::VersionTooNew,
                    "slot_05") != nullptr &&
            diag_of(diagnostics,
                    sv::DiagnosticKind152::VersionTooOld,
                    "slot_06") != nullptr &&
            diag_of(diagnostics,
                    sv::DiagnosticKind152::MissingThumbnail,
                    "slot_07") != nullptr &&
            diag_of(diagnostics,
                    sv::DiagnosticKind152::DuplicateSlotId,
                    "slot_01") != nullptr,
        "demo diagnostics named per slot");
  check(contains(diag_of(diagnostics,
                         sv::DiagnosticKind152::
                             TruncatedPayload,
                         "slot_04")
                     ->detail,
                 "missing=512"),
        "truncation names the missing byte count");
  // Load verdicts: healthy loadable, every corrupted
  // or empty slot withheld by name.
  check(sv::evaluate_load152(demo, "slot_02").loadable &&
            contains(sv::evaluate_load152(demo, "slot_01")
                         .status,
                     "reason=DuplicateSlotId"),
        "only unambiguous healthy demo slot loadable");
  check(contains(sv::evaluate_load152(demo, "slot_03")
                     .status,
                 "reason=ChecksumMismatch") &&
            contains(sv::evaluate_load152(demo, "slot_04")
                         .status,
                     "reason=TruncatedPayload") &&
            contains(sv::evaluate_load152(demo, "slot_05")
                         .status,
                     "reason=VersionTooNew") &&
            contains(sv::evaluate_load152(demo, "slot_08")
                         .status,
                     "reason=EmptySlot") &&
            contains(sv::evaluate_load152(demo, "nope")
                         .status,
                     "reason=UnknownSlot"),
        "corrupted/empty/unknown verdicts withheld named");
  const std::vector<sv::SlotRow152> rows =
      sv::slot_rows152(demo);
  check(rows.size() == 9 &&
            rows[0].status == "DuplicateSlotId" &&
            rows[0].checksum_ok && rows[0].age_known &&
            rows[0].age_seconds == 3600 &&
            rows[0].playtime_text == "1h01m01s" &&
            rows[2].status == "ChecksumMismatch" &&
            !rows[2].checksum_ok &&
            rows[7].status == "empty" &&
            rows[1].kind == "auto",
        "slot rows: age from injected clock, status named");

  // Heal one at a time: 6-5-4-3-2-1-0, summary ok,
  // corruption quarantined, nothing invented.
  sv::State152 healed = demo;
  std::size_t expect = 6;
  while (sv::diagnostic_count152(healed) > 0) {
    std::string line;
    check(sv::heal_first152(&healed, &line).empty() &&
              !line.empty(),
          "demo heal step succeeds, disclosed");
    --expect;
    check(sv::diagnostic_count152(healed) == expect,
          "demo heal strictly reduces by one");
  }
  const sv::Summary152 healed_summary =
      sv::summary152(healed);
  check(healed_summary.status == "ok" &&
            healed_summary.slot_count == 8 &&
            healed_summary.loadable_count == 4 &&
            healed_summary.quarantined_count == 3 &&
            healed_summary.empty_count == 1 &&
            healed_summary.withheld_count == 4,
        "healed demo: ok, 4 loadable, 3 quarantined");
  check(healed.find_slot("slot_03")->quarantined &&
            healed.find_slot("slot_04")->quarantined &&
            healed.find_slot("slot_05")->quarantined &&
            healed.find_slot("slot_06")->version == 2 &&
            healed.find_slot("slot_07")->thumbnail ==
                "thumb_slot_07" &&
            sv::evaluate_load152(healed, "slot_06")
                .loadable &&
            contains(sv::evaluate_load152(healed, "slot_03")
                         .status,
                     "reason=Quarantined"),
        "heals: quarantine/migrate/placeholder disclosed");
  check(contains(sv::heal_first152(&healed, nullptr),
                 "NoDiagnostic"),
        "heal with no diagnostic refused by name");
}

void test_diagnostic_kinds() {
  // One authored state per remaining kind; each is a
  // diagnostic, not structural invalidity, and heals
  // to summary ok.
  const auto single = [](sv::State152 state,
                         sv::DiagnosticKind152 kind,
                         const char* what) {
    check(sv::validate_state152(state).empty(), what);
    const std::vector<sv::Diagnostic152> diagnostics =
        sv::diagnostics152(state);
    check(diagnostics.size() == 1 &&
              diagnostics[0].kind == kind,
          what);
    heal_to_ok(state, what);
  };
  const std::int64_t now = 1700000000;
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.declared_size_bytes = slot.payload.size() - 2;
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::SizeMismatch,
           "size mismatch diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.name = "  ";
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::EmptySlotName,
           "empty name diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.chapter.clear();
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::MissingChapter,
           "missing chapter diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.timestamp_unix = 0;
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::MissingTimestamp,
           "missing timestamp diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.timestamp_unix = now + 86400;
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::TimestampInFuture,
           "future timestamp diagnosed and healed");
    check(!sv::slot_rows152(state)[0].age_known,
          "future timestamp age withheld, not negative");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.playtime_seconds = -1;
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::InvalidPlaytime,
           "unknown playtime diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.completion_bp = 12000;
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::InvalidCompletion,
           "completion over 10000 diagnosed and healed");
  }
  {
    sv::State152 state;
    state.max_slot_bytes = 1024;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.payload = std::string(2048, 'x');
    slot.declared_size_bytes = slot.payload.size();
    slot.checksum = sv::compute_checksum152(slot.payload);
    state.slots.push_back(slot);
    single(state, sv::DiagnosticKind152::SlotOverSizeCap,
           "over size cap diagnosed, heal quarantines");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = sv::make_empty_slot152("slot_a");
    slot.name = "stale";
    state.slots.push_back(slot);
    single(state,
           sv::DiagnosticKind152::EmptySlotWithMetadata,
           "empty slot with metadata diagnosed and healed");
  }
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("slot_a", now);
    slot.payload.clear();
    slot.declared_size_bytes = 0;
    slot.checksum = 0;
    state.slots.push_back(slot);
    single(state,
           sv::DiagnosticKind152::OccupiedSlotEmptyPayload,
           "occupied empty payload diagnosed and healed");
  }
  {
    sv::State152 state;
    state.capacity = 1;
    state.slots.push_back(healthy("slot_a", now));
    state.slots.push_back(healthy("slot_b", now));
    single(state, sv::DiagnosticKind152::CapacityExceeded,
           "capacity exceeded diagnosed and healed");
  }
  // Structural invalidity is refused by validate, not
  // diagnosed: bad id, bad thumbnail shape, settings.
  {
    sv::State152 state;
    sv::Slot152 slot = healthy("Slot Bad", now);
    state.slots.push_back(slot);
    check(contains(sv::validate_state152(state),
                   "SlotIdInvalid"),
          "bad slot id structural");
    slot = healthy("slot_a", now);
    slot.thumbnail = "../escape";
    state.slots[0] = slot;
    check(contains(sv::validate_state152(state),
                   "ThumbnailInvalid"),
          "thumbnail traversal structural");
    state = sv::State152();
    state.min_supported_version = 9;
    check(contains(sv::validate_state152(state),
                   "MinSupportedVersionInvalid"),
          "min above current structural");
  }
}

void test_edits_and_refusals() {
  sv::State152 state;
  check(sv::add_slot152(&state,
                        healthy("slot_a", state.now_unix))
            .empty() &&
            sv::add_slot152(
                &state,
                sv::make_empty_slot152("slot_b"))
                .empty() &&
            sv::diagnostic_count152(state) == 0,
        "add healthy + empty slot");
  expect_refusal(
      state,
      [&] {
        return sv::add_slot152(
            &state, healthy("slot_a", state.now_unix));
      },
      "DuplicateSlotId", "duplicate add refused named");
  expect_refusal(
      state,
      [&] {
        sv::Slot152 bad = healthy("slot_c", state.now_unix);
        bad.checksum ^= 0xffu;
        return sv::add_slot152(&state, bad);
      },
      "ChecksumMismatch", "corrupted add refused named");
  expect_refusal(
      state,
      [&] {
        return sv::set_slot_name152(&state, "slot_a", "");
      },
      "EmptySlotName", "blanking name refused named");
  expect_refusal(
      state,
      [&] {
        return sv::set_playtime152(&state, "slot_a", -1);
      },
      "InvalidPlaytime", "unknown playtime edit refused");
  expect_refusal(
      state,
      [&] {
        return sv::set_completion152(&state, "slot_a",
                                     10001);
      },
      "InvalidCompletion", "completion edit refused");
  expect_refusal(
      state,
      [&] {
        return sv::set_timestamp152(
            &state, "slot_a", state.now_unix + 86400);
      },
      "TimestampInFuture", "future timestamp edit refused");
  expect_refusal(
      state,
      [&] {
        return sv::set_now152(&state,
                              state.now_unix - 86400);
      },
      "TimestampInFuture",
      "clock moved back past a slot refused named");
  expect_refusal(
      state,
      [&] { return sv::set_capacity152(&state, 1); },
      "CapacityExceeded", "shrinking capacity refused");
  expect_refusal(
      state,
      [&] { return sv::set_versions152(&state, 2, 2); },
      "EditCreatesDiagnostic",
      "lowering current below a slot version refused");
  expect_refusal(
      state,
      [&] {
        return sv::rename_slot_id152(&state, "slot_a",
                                     "slot_b");
      },
      "DuplicateSlotId", "rename onto existing refused");
  expect_refusal(
      state,
      [&] {
        return sv::overwrite_payload152(&state, "slot_b",
                                        "new-bytes");
      },
      "EditCreatesDiagnostic",
      "overwrite empty slot without metadata refused");
  expect_refusal(
      state,
      [&] {
        return sv::remove_slot152(&state, "slot_zz");
      },
      "SlotUnknown", "remove unknown refused named");
  check(contains(sv::add_slot152(nullptr, healthy("x", 0)),
                 "NullTarget"),
        "null edit target refused named");

  // Accepted edits: metadata, kind, touch with the
  // injected clock, overwrite recomputes size and
  // checksum atomically, rename, quarantine cycle.
  check(sv::set_slot_name152(&state, "slot_a", "Harbor")
                .empty() &&
            sv::set_slot_kind152(&state, "slot_a",
                                 sv::SlotKind152::Quick)
                .empty() &&
            sv::set_chapter152(&state, "slot_a",
                               "chapter_02")
                .empty() &&
            sv::set_thumbnail152(&state, "slot_a",
                                 "thumb/harbor")
                .empty() &&
            sv::set_playtime152(&state, "slot_a", 7200)
                .empty() &&
            sv::set_completion152(&state, "slot_a", 5000)
                .empty() &&
            sv::touch_slot152(&state, "slot_a").empty() &&
            state.find_slot("slot_a")->timestamp_unix ==
                state.now_unix,
        "metadata edits + touch from injected clock");
  check(sv::set_now152(&state, state.now_unix + 3600)
                .empty() &&
            sv::slot_rows152(state)[0].age_seconds == 3600,
        "injected clock advance ages slots");
  check(sv::overwrite_payload152(&state, "slot_a",
                                 "replacement payload bytes")
                .empty() &&
            state.find_slot("slot_a")
                    ->declared_size_bytes ==
                std::string("replacement payload bytes")
                    .size() &&
            sv::evaluate_load152(state, "slot_a").loadable,
        "overwrite recomputes size+checksum, loadable");
  check(sv::rename_slot_id152(&state, "slot_a", "slot_z")
                .empty() &&
            state.find_slot("slot_z") != nullptr,
        "rename slot id");
  check(sv::set_quarantined152(&state, "slot_z", true)
                .empty() &&
            contains(sv::evaluate_load152(state, "slot_z")
                         .status,
                     "reason=Quarantined") &&
            sv::set_quarantined152(&state, "slot_z", false)
                .empty() &&
            sv::evaluate_load152(state, "slot_z").loadable,
        "quarantine and release a healthy slot");

  // Pre-existing diagnostics never block heals or
  // unrelated edits; releasing a quarantined
  // corrupted slot is refused by name.
  sv::State152 demo = sv::make_demo_state152();
  check(sv::set_slot_name152(&demo, "slot_01", "Renamed")
            .empty(),
        "unrelated edit beside diagnostics accepted");
  std::string healed;
  check(sv::heal_first152(&demo, &healed).empty() &&
            contains(healed, "ChecksumMismatch") &&
            contains(healed, "quarantined"),
        "heal discloses quarantine");
  expect_refusal(
      demo,
      [&] {
        return sv::set_quarantined152(&demo, "slot_03",
                                      false);
      },
      "ChecksumMismatch",
      "releasing corrupted quarantine refused named");
  check(sv::load_demo152(&demo).empty() &&
            sv::diagnostic_count152(demo) == 6 &&
            sv::clear152(&demo).empty() &&
            demo.slots.empty() && demo.capacity == 10,
        "load demo / clear keep authored settings");
}

void test_serialization() {
  const sv::State152 demo = sv::make_demo_state152();
  const std::string text = sv::serialize152(demo);
  sv::State152 round;
  check(sv::deserialize152(text, &round).empty() &&
            round == demo &&
            sv::serialize152(round) == text &&
            sv::diagnostic_count152(round) == 6,
        "demo round-trip exact, diagnostics preserved");
  // Escaped text and payload round-trip exactly.
  sv::State152 escaped;
  sv::Slot152 slot = healthy("slot_a", escaped.now_unix);
  slot.name = "A name with spaces & %percent%";
  slot.payload = "line one\nline two\ttabbed";
  slot.declared_size_bytes = slot.payload.size();
  slot.checksum = sv::compute_checksum152(slot.payload);
  check(sv::add_slot152(&escaped, slot).empty(),
        "escaped fixture added");
  const std::string escaped_text = sv::serialize152(escaped);
  sv::State152 escaped_round;
  check(sv::deserialize152(escaped_text, &escaped_round)
                .empty() &&
            escaped_round == escaped,
        "escaped name/payload round-trip exact");
  check(contains(sv::deserialize152(text, nullptr),
                 "NullTarget"),
        "null deserialize target refused");

  const auto mutated = [&text](const std::string& from,
                               const std::string& to) {
    std::string copy = text;
    const std::size_t at = copy.find(from);
    check(at != std::string::npos, "mutation anchor found");
    if (at != std::string::npos)
      copy.replace(at, from.size(), to);
    return copy;
  };
  struct Case {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<Case> cases;
  cases.push_back(Case{mutated("weftforge-saveslot152 1",
                               "weftforge-saveslot152 2"),
                       "header", "bad header refused"});
  cases.push_back(Case{mutated("authored_only=1",
                               "authored_only=0"),
                       "AuthoredOnlyRequired",
                       "authored_only=0 refused"});
  cases.push_back(Case{mutated("capacity=10", "capacity=010"),
                       "settings_capacity",
                       "non-canonical capacity refused"});
  cases.push_back(Case{mutated("slots count=9",
                               "slots count=65"),
                       "slots_count_range",
                       "count over cap refused"});
  cases.push_back(Case{mutated("slots count=9",
                               "slots count=09"),
                       "slots_count_number",
                       "non-canonical count refused"});
  cases.push_back(Case{mutated("kind=manual", "kind=cloud"),
                       "slot_kind", "unknown kind refused"});
  cases.push_back(Case{mutated("occupied=1", "occupied=2"),
                       "slot_occupied",
                       "bad occupied flag refused"});
  cases.push_back(Case{mutated("version=3 declared", "version=03 declared"),
                       "slot_version",
                       "non-canonical version refused"});
  cases.push_back(Case{mutated("name=Harbor%20dawn",
                               "name=Harbor dawn"),
                       "slot_shape",
                       "unescaped space refused"});
  cases.push_back(Case{mutated("name=Harbor%20dawn",
                               "name=Harbor%2fdawn"),
                       "slot_name_escape",
                       "lowercase escape refused"});
  cases.push_back(Case{mutated("chapter=chapter_03",
                               "chapter=chapter%5F03"),
                       "slot_chapter_escape",
                       "escape of safe byte refused"});
  {
    std::string copy = text;
    const std::size_t at = copy.find("checksum=");
    check(at != std::string::npos, "checksum anchor found");
    copy.replace(at + 9, 8, "ABCDEF12");
    cases.push_back(Case{copy, "slot_checksum",
                         "uppercase checksum refused"});
  }
  cases.push_back(Case{mutated("now_unix=1700000000",
                               "now_unix=-1"),
                       "NowInvalid",
                       "negative injected clock refused"});
  cases.push_back(Case{text.substr(0, text.size() - 4),
                       "missing_end",
                       "missing end refused"});
  cases.push_back(Case{text + "extra\n", "trailing",
                       "trailing line refused"});
  for (const Case& row : cases) {
    sv::State152 target = sv::make_demo_state152();
    const std::string target_before =
        sv::serialize152(target);
    const std::string error =
        sv::deserialize152(row.text, &target);
    check(!error.empty() && contains(error, row.needle),
          row.what);
    check(sv::serialize152(target) == target_before,
          "malformed deserialize target byte-identical");
  }
}

// ---- Headless frames -------------------------------
// The real Save slots panel (draw_save_slots) with
// the metadata section inside, CPU-rasterized.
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





sv63::SavePanel sample_panel() {
  sv63::SavePanel panel;
  sv63::Slot slot;
  slot.id = "slot_1";
  slot.name = "slot_1";
  slot.payload = "authored-save63-payload";
  check(sv63::write_slot(&panel, slot, false).empty(),
        "frame save63 write slot");
  check(sv63::validate_panel(panel).empty(),
        "frame save63 panel validates");
  return panel;
}

struct Frame152 {
  p85::SaveState state;
  sv63::SavePanel panel;
  p85::SaveResult result;
};

void render_frame152(Frame152& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p85::draw_save_slots(
      "Save slots###save", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "save slots panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1400;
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

  Frame152 frame;
  frame.panel = sample_panel();
  sv::State152& slots = frame.state.saveslot152;
  check(sv::load_demo152(&slots).empty(),
        "frame load authored demo");
  slots.last_status =
      "loaded authored demo (9 rows, 8 distinct, 6 "
      "named diagnostics; payloads are in-memory "
      "text, nothing is read from disk)";
  slots.last_error =
      "SaveSlot152ChecksumMismatch:slot=slot_03:"
      "field=checksum";
  render_frame152(frame, ui, width, height);
  const sv::Probe152& probe =
      frame.result.saveslot152_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.slot_rows == 1 &&
            probe.slot_count == 9 &&
            probe.occupied_count == 8 &&
            probe.loadable_count == 1 &&
            probe.quarantined_count == 0 &&
            probe.diagnostic_count == 6 &&
            probe.slot_rows.size() == 9 &&
            probe.diagnostics.size() == 6 &&
            probe.authored_only,
        "metadata section inside save slots panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer, "file_io=NOT_DONE") &&
            contains(probe.footer, "cloud_save=NOT_DONE") &&
            contains(probe.footer,
                     "persistence=NOT_DONE") &&
            contains(probe.footer, "authored_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber in frame");
  const std::vector<std::uint8_t> en_image =
      capture("saveslot152_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en save slots panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal every demo diagnostic through the API.
  // Summary goes ok, sibling rows read.
  for (int step = 0; step < 6; ++step)
    check(sv::heal_first152(&slots, nullptr).empty(),
          "frame heal step");
  slots.last_error.clear();
  slots.last_status =
      "all diagnostics healed (corruption quarantined, "
      "version stamp migrated, thumbnail placeholder "
      "authored, duplicate dropped; file IO NOT_DONE)";
  render_frame152(frame, ui, width, height);
  check(probe.drawn && probe.diagnostic_count == 0 &&
            probe.slot_count == 8 &&
            probe.loadable_count == 4 &&
            probe.quarantined_count == 3 &&
            probe.summary.status == "ok" &&
            probe.slot_rows.size() == 8 &&
            probe.slot_rows[0].status == "ok" &&
            probe.slot_rows[0].verdict.loadable &&
            probe.slot_rows[2].status == "quarantined",
        "healed slots stand in frame, rows read");
  (void)capture("saveslot152_en_healed.png");

  // Null targets refused by name (legacy paths).
  p85::SaveResult null_result =
      p85::draw_save_slots("Save slots###save", nullptr,
                           &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "save slots null state refused by name");
  sv::SectionResult152 null_section =
      sv::render_section152(nullptr);
  check(contains(null_section.error, "NullTarget"),
        "metadata section null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance152-20261227";
  test_verdict_and_demo();
  test_diagnostic_kinds();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor152 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
