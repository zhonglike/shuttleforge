// 126th cut B group: multi-document autosave
// slots + session persistence
// (editor_session126.h). Covers:
//   - per-tab recovery slots: project slot keeps
//     the 123rd cut's root file, untitled slot
//     lives in the session directory under its
//     slot key (no directory = no path, named),
//     identity / duplicate / title refusals leave
//     the manager untouched, config applies to
//     every slot transactionally;
//   - inactive dirty tab autosave: the scheduler
//     ticks per slot, due after one interval from
//     the first unsaved edit, already-autosaved
//     revision not rewritten, refusal backoff,
//     an undecided prompt blocks its own slot's
//     autosave but not the other slots;
//   - prompt queue: several slots queue, head
//     resolves recover / discard transactionally
//     (callback refusal keeps the head, counted),
//     later rotates to the back, illegal / empty
//     / null-callback refusals byte-identical;
//   - session format round-trip (project dirty,
//     untitled dirty with recovery reference,
//     untitled dirty with honest "none", clean
//     untitled, escapes) and a malformed battery
//     refused by name with the target untouched;
//   - prompt overrides keep an undecided prompt's
//     dirty save point + content reference in the
//     session write; duplicate / unknown / clean
//     overrides refuse untouched;
//   - session ini four startup states (disabled /
//     seed / load / refused-named, malformed file
//     preserved, prepare-save refuses for
//     disabled/refused, round-trip write text);
//   - restore plan classification per tab;
//   - registration verdict: behaviour + overlay,
//     not a panel -- registry stays 68, i18n
//     table 114, multi-slot + session persisted;
//   - bilingual prompt-queue copy, authored zh
//     in the CJK atlas merge (i18n106
//     authored_session list + cjk112), every
//     drawn zh codepoint covered, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (tab bar
//     with dirty dots, prompt-queue card showing
//     queue position + document, injected later
//     click rotates the queue, injected recover
//     click resolves the next head).
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs an
// RHI device, so the evidence mirrors the editor
// chrome around the real tab bar + prompt-queue
// card + toast stack, not a captured EditorApp
// frame (editor_app.cpp is syntax-checked
// separately; its slot/session paths drive
// exactly the data transactions exercised here).
// The real crash flow -- kill a real process
// with several dirty tabs, relaunch, restore and
// decide every prompt -- is NOT_VERIFIED in a
// real process. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor126.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance126-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_session126.h"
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
std::string replaced(std::string text, const char* from,
                     const char* to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, std::string(from).size(), to);
  return text;
}

namespace se = wf::editor::session126;
namespace md = wf::editor::multidoc125;
namespace as = wf::editor::autosave123;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace t120 = wf::editor::toast120;
using wf::editor::UiContext;

// Atlas merge size: 356 at the 125th cut, the
// session zh copy adds the new glyphs asserted
// here (pinned after the first run printed it).
constexpr std::size_t kExpectedMerge126 = 359;

std::string hash64(char ch) { return std::string(64, ch); }

as::RecoveryRecord123 make_record(const char* project,
                                  char hash_ch) {
  as::RecoveryRecord123 record;
  record.project_name = project;
  record.scene_file = "main.wfscene";
  record.saved_unix = 1767225600;
  record.cursor = 3;
  record.saved_cursor = 1;
  record.save_superseded = false;
  record.dirty = true;
  record.payload_hash = hash64(hash_ch);
  record.payload = "{\"scene\":true}";
  return record;
}

as::DirtySample123 dirty_sample(std::uint64_t revision) {
  as::DirtySample123 sample;
  sample.dirty = true;
  sample.cursor = 3;
  sample.saved_cursor = 1;
  sample.save_valid = true;
  sample.save_superseded = false;
  sample.revision = revision;
  return sample;
}

void test_flags_registry() {
  check(se::kEditorAppMounted && !se::kRegisteredAsPanel &&
            se::kAppPanelCount126 == 68 &&
            !se::kRealWindowVerified &&
            !se::kRealClickVerified &&
            !se::kGpuUploadVerified &&
            !se::kRealCrashRecoveryVerified &&
            se::kAutosaveMultiSlot126 &&
            se::kSessionPersisted126 && !se::kA3Authorized &&
            !se::kBeyondUeClaimed,
        "126 flags overlay multi-slot session persisted");
  check(md::kAutosaveMultiSlot,
        "125 flag now reads multi-slot true");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  se::Manager126 manager;
  const std::string described = se::describe126(manager);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "slots=0") &&
            contains(described, "prompt_queue=0") &&
            contains(described,
                     "autosave_multi_slot=true") &&
            contains(described, "session_persisted=true") &&
            contains(described,
                     "real_window=NOT_VERIFIED") &&
            contains(described,
                     "crash_recovery_e2e=NOT_VERIFIED") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe panels 68 multi-slot session");
  check(se::validate_manager126(manager).empty(),
        "empty manager valid");
}

void test_slot_paths() {
  const se::Path126 project = se::slot_file_path126(
      se::SlotKind126::Project, "projects/alpha", "",
      "config");
  check(project.ok() &&
            project.path ==
                "projects/alpha/"
                "shuttleforge_autosave123.recovery",
        "project slot keeps 123 root file");
  const se::Path126 untitled = se::slot_file_path126(
      se::SlotKind126::Untitled, "", "gabc-u2", "config");
  check(untitled.ok() &&
            untitled.path ==
                "config/shuttleforge_untitled126-gabc-u2."
                "recovery",
        "untitled slot in session dir under key");
  const se::Path126 no_dir = se::slot_file_path126(
      se::SlotKind126::Untitled, "", "gabc-u2", "");
  check(no_dir.ok() && !no_dir.has_path(),
        "untitled without session dir has no path");
  check(!se::slot_file_path126(se::SlotKind126::Untitled,
                               "", "bad key!", "config")
             .ok(),
        "bad slot key refused");
  check(!se::slot_file_path126(se::SlotKind126::Untitled,
                               "projects/x", "gabc-u2",
                               "config")
             .ok(),
        "untitled with root refused");
  check(!se::slot_file_path126(se::SlotKind126::Project,
                               "projects/x", "gabc-u2",
                               "config")
             .ok(),
        "project with slot key refused");
  check(!se::slot_file_path126(se::SlotKind126::Project, "",
                               "", "config")
             .ok(),
        "project empty root refused");
  check(se::valid_token126("g0123abcd-u12") &&
            !se::valid_token126("") &&
            !se::valid_token126("has space") &&
            !se::valid_token126(std::string(65, 'a')),
        "token shape bounds");
}

se::Manager126 fixture_manager() {
  se::Manager126 manager;
  manager.generation = "gfixture";
  (void)se::ensure_slot126(&manager, 1,
                           se::SlotKind126::Project, "alpha",
                           "projects/alpha", "", "config");
  (void)se::ensure_slot126(&manager, 2,
                           se::SlotKind126::Project, "beta",
                           "projects/beta", "", "config");
  (void)se::ensure_slot126(&manager, 3,
                           se::SlotKind126::Untitled,
                           "Untitled", "", "gfixture-u3",
                           "config");
  return manager;
}

void test_ensure_remove_config() {
  se::Manager126 manager = fixture_manager();
  check(manager.slots.size() == 3 &&
            se::validate_manager126(manager).empty(),
        "three slots ensured valid");
  check(manager.find(1)->file_path ==
                "projects/alpha/"
                "shuttleforge_autosave123.recovery" &&
            manager.find(3)->file_path ==
                "config/shuttleforge_untitled126-gfixture-"
                "u3.recovery",
        "slot files per tab distinct");
  // Keep standing slot: title follows, scheduler
  // stands, not recreated.
  const se::EnsureResult126 kept = se::ensure_slot126(
      &manager, 2, se::SlotKind126::Project, "beta II",
      "projects/beta", "", "config");
  check(kept.ok() && !kept.created &&
            manager.find(2)->title == "beta II" &&
            manager.slots.size() == 3,
        "ensure keeps standing slot retitles");
  // Identity mismatch refuses untouched (slots +
  // queue identical; only the refusal counts).
  const std::vector<se::Slot126> before = manager.slots;
  const se::EnsureResult126 mismatch = se::ensure_slot126(
      &manager, 2, se::SlotKind126::Project, "beta",
      "projects/other", "", "config");
  check(contains(mismatch.error,
                 "SlotIdentityMismatchRefused") &&
            manager.slots == before,
        "identity mismatch refused untouched");
  const se::EnsureResult126 dup_path = se::ensure_slot126(
      &manager, 9, se::SlotKind126::Project, "alpha2",
      "projects/alpha", "", "config");
  check(contains(dup_path.error,
                 "DuplicateSlotPathRefused") &&
            manager.slots == before,
        "duplicate slot path refused untouched");
  const se::EnsureResult126 dup_key = se::ensure_slot126(
      &manager, 9, se::SlotKind126::Untitled, "Untitled",
      "", "gfixture-u3", "other");
  check(contains(dup_key.error, "DuplicateSlotKeyRefused") &&
            manager.slots == before,
        "duplicate slot key refused untouched");
  check(contains(se::ensure_slot126(
                     &manager, 0, se::SlotKind126::Project,
                     "x", "projects/x", "", "config")
                     .error,
                 "SlotDocIdRefused"),
        "doc id zero refused");
  check(contains(se::ensure_slot126(
                     &manager, 9, se::SlotKind126::Project,
                     "", "projects/x", "", "config")
                     .error,
                 "SlotTitleRefused"),
        "empty title refused");
  // Config applies to every slot or neither.
  as::Config123 config = manager.config;
  config.interval_s = 30.0;
  check(se::set_config126(&manager, config).empty() &&
            manager.config.interval_s == 30.0 &&
            manager.find(1)->sched.config.interval_s ==
                30.0 &&
            manager.find(3)->sched.config.interval_s ==
                30.0,
        "config applies to all slots");
  as::Config123 bad = config;
  bad.interval_s = 1.0;
  check(!se::set_config126(&manager, bad).empty() &&
            manager.config.interval_s == 30.0 &&
            manager.find(1)->sched.config.interval_s ==
                30.0,
        "bad config refused all ends untouched");
  // Remove: unknown refused; prompt-pending
  // refused; clean removal returns the file.
  check(contains(se::remove_slot126(&manager, 99).error,
                 "SlotUnknownRefused"),
        "remove unknown refused");
  check(se::begin_prompt126(
            &manager, 2, make_record("beta", 'b'),
            as::compare_recovery123(
                as::meta_of123(make_record("beta", 'b')),
                1767225500, hash64('c')))
            .empty(),
        "begin prompt for remove test");
  check(contains(se::remove_slot126(&manager, 2).error,
                 "PromptPendingRefused") &&
            manager.find(2) != nullptr,
        "remove prompt-pending slot refused");
  const se::RemoveResult126 removed =
      se::remove_slot126(&manager, 3);
  check(removed.ok() &&
            removed.file_path ==
                "config/shuttleforge_untitled126-gfixture-"
                "u3.recovery" &&
            manager.find(3) == nullptr &&
            se::validate_manager126(manager).empty(),
        "remove clean slot returns file");
}

void test_inactive_autosave() {
  se::Manager126 manager = fixture_manager();
  as::Config123 config = manager.config;
  config.interval_s = 30.0;
  (void)se::set_config126(&manager, config);
  // Tab 2 is "inactive": its sample still ticks
  // and goes due one interval after the first
  // unsaved edit.
  const as::TickResult123 first =
      se::tick_slot126(&manager, 2, dirty_sample(7), 100.0);
  check(first.ok() && first.became_dirty && !first.due &&
            first.reason ==
                as::DueReason123::WaitingInterval,
        "inactive dirty waits interval");
  const as::TickResult123 early =
      se::tick_slot126(&manager, 2, dirty_sample(7), 120.0);
  check(early.ok() && !early.due && early.wait_s == 10.0,
        "inactive not due before interval");
  const as::TickResult123 due =
      se::tick_slot126(&manager, 2, dirty_sample(7), 130.0);
  check(due.ok() && due.due, "inactive dirty due");
  check(se::note_written126(&manager, 2, 130.0, hash64('b'))
            .empty() &&
            manager.find(2)->last_hash == hash64('b') &&
            manager.autosaves_written() == 1,
        "inactive autosave noted");
  const as::TickResult123 again =
      se::tick_slot126(&manager, 2, dirty_sample(7), 200.0);
  check(again.ok() && !again.due &&
            again.reason ==
                as::DueReason123::AlreadyAutosaved,
        "same revision not rewritten");
  // A refused write backs off one interval.
  (void)se::tick_slot126(&manager, 2, dirty_sample(8),
                         200.0);
  check(se::note_refused126(&manager, 2, 200.0,
                            "Session126:TestWriteRefused")
            .find("TestWriteRefused") != std::string::npos,
        "refusal noted verbatim");
  const as::TickResult123 backed =
      se::tick_slot126(&manager, 2, dirty_sample(8), 210.0);
  check(backed.ok() && !backed.due,
        "refused write backs off");
  const as::TickResult123 retry =
      se::tick_slot126(&manager, 2, dirty_sample(8), 230.0);
  check(retry.ok() && retry.due, "due again after backoff");
  // An undecided prompt blocks its own slot only.
  check(se::begin_prompt126(
            &manager, 2, make_record("beta", 'b'),
            as::Comparison123())
            .empty(),
        "prompt on inactive slot");
  const as::TickResult123 blocked =
      se::tick_slot126(&manager, 2, dirty_sample(9), 300.0);
  check(blocked.ok() && !blocked.due &&
            blocked.reason ==
                as::DueReason123::PromptPending,
        "prompt blocks own slot autosave");
  (void)se::tick_slot126(&manager, 1, dirty_sample(4),
                         300.0);
  const as::TickResult123 other =
      se::tick_slot126(&manager, 1, dirty_sample(4), 330.0);
  check(other.ok() && other.due,
        "other slot still autosaves");
  check(contains(se::tick_slot126(&manager, 99,
                                  dirty_sample(1), 330.0)
                     .error,
                 "SlotUnknownRefused"),
        "tick unknown slot refused");
  // Slot write preparation: round-trip text and
  // the no-path untitled refusal.
  const se::SlotWrite126 write = se::prepare_slot_write126(
      *manager.find(1), make_record("alpha", 'a'),
      manager.config.max_payload_bytes);
  check(write.ok() &&
            write.path ==
                "projects/alpha/"
                "shuttleforge_autosave123.recovery" &&
            contains(write.text, "shuttleforge-autosave123"),
        "slot write prepared round-trip");
  se::Manager126 no_dir;
  (void)se::ensure_slot126(&no_dir, 5,
                           se::SlotKind126::Untitled,
                           "Untitled", "", "gfixture-u5",
                           "");
  const se::SlotWrite126 refused =
      se::prepare_slot_write126(
          *no_dir.find(5), make_record("Untitled", 'd'),
          no_dir.config.max_payload_bytes);
  check(contains(refused.error, "NoSlotPathRefused"),
        "untitled no-dir write refused named");
}

void test_prompt_queue() {
  se::Manager126 manager = fixture_manager();
  const auto comparison = as::compare_recovery123(
      as::meta_of123(make_record("alpha", 'a')), 1767225500,
      hash64('c'));
  check(se::begin_prompt126(&manager, 1,
                            make_record("alpha", 'a'),
                            comparison)
            .empty() &&
            se::begin_prompt126(&manager, 3,
                                make_record("Untitled", 'd'),
                                as::Comparison123())
                .empty() &&
            manager.prompt_count() == 2 &&
            manager.prompt_head()->doc_id == 1,
        "two prompts queue head first");
  const se::Manager126 before = manager;
  check(contains(se::begin_prompt126(
                     &manager, 1, make_record("alpha", 'a'),
                     comparison),
                 "PromptAlreadyActiveRefused") &&
            manager.slots == before.slots &&
            manager.prompt_queue == before.prompt_queue,
        "second prompt same slot refused untouched");
  // Illegal action / null callback: byte-identical
  // (recapture: the duplicate-begin refusal above
  // counted, as refusals do).
  const se::Manager126 before_resolve = manager;
  const se::ResolveResult126 illegal =
      se::resolve_prompt126(
          &manager,
          static_cast<as::PromptAction123>(9),
          [](std::uint64_t, as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string();
          });
  check(contains(illegal.error,
                 "IllegalPromptActionRefused") &&
            manager == before_resolve,
        "illegal action byte-identical");
  const se::ResolveResult126 null_cb =
      se::resolve_prompt126(&manager,
                            as::PromptAction123::Recover,
                            nullptr);
  check(contains(null_cb.error, "NullCallbackRefused") &&
            manager == before_resolve,
        "null callback byte-identical");
  // Callback refusal keeps the head, counted.
  const se::ResolveResult126 refused =
      se::resolve_prompt126(
          &manager, as::PromptAction123::Recover,
          [](std::uint64_t, as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string(
                "Autosave123:RecoveryPayloadRefused:test");
          });
  check(!refused.ok() && refused.prompt_still_active &&
            manager.prompt_head()->doc_id == 1 &&
            manager.find(1)->sched.prompt_refusals == 1,
        "callback refusal keeps head counted");
  // Later rotates the head to the back.
  const se::ResolveResult126 later =
      se::resolve_prompt126(
          &manager, as::PromptAction123::Later,
          [](std::uint64_t, as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string();
          });
  check(later.ok() && later.prompt_still_active &&
            later.queue_remaining == 2 &&
            manager.prompt_head()->doc_id == 3 &&
            manager.find(1)->sched.prompt.deferrals == 1,
        "later rotates queue");
  // Recover the new head, then discard the last.
  std::uint64_t recovered_doc = 0;
  const se::ResolveResult126 recovered =
      se::resolve_prompt126(
          &manager, as::PromptAction123::Recover,
          [&recovered_doc](std::uint64_t doc_id,
                           as::PromptAction123,
                           const as::RecoveryMeta123&) {
            recovered_doc = doc_id;
            return std::string();
          });
  check(recovered.ok() && recovered_doc == 3 &&
            recovered.queue_remaining == 1 &&
            !manager.find(3)->has_pending &&
            manager.prompt_head()->doc_id == 1,
        "recover dequeues head");
  const se::ResolveResult126 discarded =
      se::resolve_prompt126(
          &manager, as::PromptAction123::Discard,
          [](std::uint64_t, as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string();
          });
  check(discarded.ok() && discarded.queue_remaining == 0 &&
            manager.prompt_count() == 0 &&
            se::validate_manager126(manager).empty(),
        "discard empties queue");
  const se::Manager126 empty_before = manager;
  const se::ResolveResult126 none =
      se::resolve_prompt126(
          &manager, as::PromptAction123::Recover,
          [](std::uint64_t, as::PromptAction123,
             const as::RecoveryMeta123&) {
            return std::string();
          });
  check(contains(none.error, "NoPromptRefused") &&
            manager == empty_before,
        "resolve empty queue byte-identical");
}

se::Session126 fixture_session() {
  se::Session126 session;
  session.generation = "gfixture";
  md::State125& tabs = session.tabs;
  (void)md::open_document125(&tabs, "alpha",
                             "projects/alpha");
  const md::Result125 beta =
      md::open_document125(&tabs, "beta", "projects/beta");
  const md::Result125 untitled =
      md::create_untitled125(&tabs, "Scratch ~ notes");
  const md::Result125 clean_untitled =
      md::create_untitled125(&tabs, "Untitled");
  (void)md::note_edit125(&tabs, beta.doc_id);
  (void)md::note_edit125(&tabs, untitled.doc_id);
  (void)md::switch_document125(&tabs, beta.doc_id);
  for (const md::Entry125& entry : tabs.docs) {
    se::SessionTabMeta126 meta;
    meta.doc_id = entry.id;
    if (!entry.untitled) {
      meta.content_ref = se::ContentRef126::Project;
    } else if (entry.id == untitled.doc_id) {
      meta.slot_key =
          "gfixture-u" + std::to_string(entry.id);
      meta.content_ref = se::ContentRef126::Recovery;
      meta.content_file =
          se::untitled_filename126(meta.slot_key);
    } else {
      meta.slot_key =
          "gfixture-u" + std::to_string(entry.id);
      meta.content_ref = se::ContentRef126::None;
    }
    session.metas.push_back(meta);
  }
  (void)clean_untitled;
  return session;
}

void test_session_format() {
  const se::Session126 session = fixture_session();
  check(se::validate_session126(session).empty(),
        "fixture session valid");
  std::string text;
  check(se::serialize_session126(session, &text).empty() &&
            contains(text, "shuttleforge-session126 v1") &&
            contains(text, "generation gfixture") &&
            contains(text, "active 2") &&
            contains(text, "recovery:shuttleforge_"
                           "untitled126-gfixture-u3.recovery") &&
            contains(text, " none"),
        "session text carries refs honestly");
  se::Session126 parsed;
  check(se::parse_session126(text, &parsed).empty() &&
            parsed == session &&
            parsed.tabs.active_id == 2 &&
            parsed.tabs.docs.size() == 4 &&
            parsed.tabs.docs[2].title == "Scratch ~ notes" &&
            parsed.tabs.docs[1].dirty() &&
            parsed.tabs.docs[2].dirty() &&
            !parsed.tabs.docs[3].dirty(),
        "session round-trip identical");
  std::string reserialized;
  check(se::serialize_session126(parsed, &reserialized)
                .empty() &&
            reserialized == text,
        "session reserialize identical");
  // Restore plan classification.
  std::vector<se::RestoreItem126> plan;
  check(se::plan_restore126(session, &plan).empty() &&
            plan.size() == 4 &&
            plan[0].kind == se::RestoreKind126::ProjectClean &&
            plan[1].kind == se::RestoreKind126::ProjectDirty &&
            plan[2].kind ==
                se::RestoreKind126::UntitledDirtyWithRef &&
            plan[2].has_recovery_ref &&
            plan[3].kind ==
                se::RestoreKind126::UntitledClean,
        "restore plan kinds");
  // Dirty untitled with no reference: honest none.
  se::Session126 no_ref = session;
  no_ref.metas[2].content_ref = se::ContentRef126::None;
  no_ref.metas[2].content_file.clear();
  std::vector<se::RestoreItem126> no_ref_plan;
  check(se::plan_restore126(no_ref, &no_ref_plan).empty() &&
            no_ref_plan[2].kind ==
                se::RestoreKind126::UntitledDirtyNoRef &&
            !no_ref_plan[2].has_recovery_ref,
        "dirty untitled no-ref classified honest");
  // Malformed battery: named, target untouched.
  const se::Session126 sentinel = fixture_session();
  const auto malformed = [&sentinel](
                             const std::string& bad,
                             const char* needle,
                             const char* what) {
    se::Session126 target = sentinel;
    const std::string error =
        se::parse_session126(bad, &target);
    check(contains(error, needle) && target == sentinel,
          what);
  };
  malformed(replaced(text, "shuttleforge-session126 v1",
                     "shuttleforge-session126 v9"),
            "SessionMagicRefused", "bad magic refused");
  malformed(replaced(text, "generation gfixture",
                     "generation bad token!"),
            "SessionHeaderRefused", "bad generation refused");
  malformed(replaced(text, "capacity 16", "capacity 999"),
            "SessionHeaderRefused", "capacity bound refused");
  malformed(replaced(text, "count 4", "count 3"),
            "SessionCountRefused", "count mismatch refused");
  malformed(replaced(text, "end\n", "done\n"),
            "SessionEndRefused", "bad end refused");
  malformed(text.substr(0, text.size() - 20),
            "Session", "truncated refused");
  malformed(text + "extra\n", "SessionCountRefused",
            "trailing refused");
  malformed(replaced(text, "generation gfixture\n",
                     "generation gfixture\r\n"),
            "SessionCarriageReturnRefused", "CR refused");
  malformed(replaced(text, " project\n", " bogus\n"),
            "SessionContentRefRefused", "bogus ref refused");
  malformed(replaced(text, "active 2", "active 99"),
            "SessionInvalidRefused", "unknown active refused");
  malformed(replaced(text, "gfixture-u4", "gfixture-u3"),
            "SessionInvalidRefused",
            "duplicate slot key refused");
  // Clean untitled with a recovery reference is
  // inconsistent at validate + parse.
  se::Session126 clean_ref = session;
  clean_ref.metas[3].content_ref =
      se::ContentRef126::Recovery;
  clean_ref.metas[3].content_file =
      se::untitled_filename126(clean_ref.metas[3].slot_key);
  check(contains(se::validate_session126(clean_ref),
                 "clean_untitled_with_recovery_ref"),
        "clean untitled recovery ref refused");
  std::string clean_ref_text;
  check(!se::serialize_session126(clean_ref,
                                  &clean_ref_text)
             .empty(),
        "clean ref session not serialized");
  // Pending close never serializes.
  se::Session126 pending = session;
  pending.tabs.pending.active = true;
  pending.tabs.pending.doc_id = 2;
  std::string pending_text;
  check(contains(se::serialize_session126(pending,
                                          &pending_text),
                 "SessionPendingCloseRefused"),
        "pending close not serialized");
  // Prompt override: live-clean tab, undecided
  // prompt dirty truth + reference restored.
  se::Session126 live = session;
  live.tabs.docs[2].save = md::SavePointRef125();
  live.metas[2].content_ref = se::ContentRef126::None;
  live.metas[2].content_file.clear();
  se::PromptOverride126 override;
  override.doc_id = 3;
  override.cursor = 3;
  override.saved_cursor = 1;
  check(se::apply_prompt_overrides126(&live, {override})
                .empty() &&
            live.tabs.docs[2].dirty() &&
            live.metas[2].content_ref ==
                se::ContentRef126::Recovery,
        "prompt override restores dirty ref");
  const se::Session126 live_before = live;
  check(contains(se::apply_prompt_overrides126(
                     &live, {override, override}),
                 "PromptOverrideDuplicateRefused") &&
            live == live_before,
        "duplicate override refused untouched");
  se::PromptOverride126 unknown = override;
  unknown.doc_id = 99;
  check(contains(se::apply_prompt_overrides126(&live,
                                               {unknown}),
                 "PromptOverrideUnknownRefused") &&
            live == live_before,
        "unknown override refused untouched");
  se::PromptOverride126 clean = override;
  clean.cursor = 1;
  check(contains(se::apply_prompt_overrides126(&live,
                                               {clean}),
                 "PromptOverrideCleanRefused") &&
            live == live_before,
        "clean override refused untouched");
}

void test_session_startup() {
  const se::Session126 session = fixture_session();
  std::string text;
  (void)se::serialize_session126(session, &text);
  // Disabled.
  const se::SessionStartup126 disabled =
      se::decide_session_startup126(false, "config",
                                    std::nullopt);
  check(disabled.decision ==
                se::SessionStartupDecision126::Disabled &&
            !disabled.persistence_active() &&
            !disabled.has_session,
        "startup disabled");
  check(contains(se::prepare_session_save126(disabled,
                                             session)
                     .error,
                 "SessionIniSaveRefused"),
        "disabled save refused named");
  // Seed.
  const se::SessionStartup126 seed =
      se::decide_session_startup126(true, "config",
                                    std::nullopt);
  check(seed.decision ==
                se::SessionStartupDecision126::SeedDefault &&
            seed.persistence_active() &&
            seed.path ==
                "config/shuttleforge_editor_session.v1.ini",
        "startup seed sixth sibling");
  const se::SessionSave126 save =
      se::prepare_session_save126(seed, session);
  check(save.ok() && save.text == text &&
            save.path == seed.path,
        "seed save round-trip text");
  // Load.
  const se::SessionStartup126 loaded =
      se::decide_session_startup126(true, "config", text);
  check(loaded.decision ==
                se::SessionStartupDecision126::LoadExisting &&
            loaded.has_session &&
            loaded.session == session &&
            loaded.persistence_active(),
        "startup load existing");
  // Refused: malformed preserved, no write.
  const se::SessionStartup126 refused =
      se::decide_session_startup126(
          true, "config",
          std::string("not a session\nat all\n"));
  check(refused.decision ==
                se::SessionStartupDecision126::RefusedNamed &&
            !refused.persistence_active() &&
            contains(refused.status, "file_preserved"),
        "startup refused named preserved");
  check(contains(se::prepare_session_save126(refused,
                                             session)
                     .error,
                 "no_silent_overwrite"),
        "refused save never overwrites");
  // Bad directory + version gate.
  const se::SessionStartup126 bad_dir =
      se::decide_session_startup126(true, "../config",
                                    std::nullopt);
  check(bad_dir.decision ==
            se::SessionStartupDecision126::RefusedNamed,
        "bad directory refused named");
  check(!se::session_ini_path126("config", 99).ok(),
        "version mismatch refused");
  check(se::session_ini_filename126(1) ==
            "shuttleforge_editor_session.v1.ini",
        "session filename v1");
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
  for (const std::string& text : se::drawn_zh_copy126()) {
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
        "every drawn session zh codepoint in merge set");
  check(i18n::authored_session_zh_copy106().size() ==
            se::drawn_zh_copy126().size(),
        "authored session copy lockstep size");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge126,
        "atlas merge size over 125");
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
        "ui atlas full merge incl session copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : se::drawn_zh_copy126()) {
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
  check(glyphs, "session zh glyphs resolve no fallback");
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



// Tab + slot fixture: alpha clean, beta dirty
// active, untitled dirty; recovery prompts
// queued for beta (head) and the untitled tab.
struct FrameFixture126 {
  md::State125 tabs;
  se::Manager126 manager;
};
FrameFixture126 frame_fixture() {
  FrameFixture126 fixture;
  md::State125& tabs = fixture.tabs;
  (void)md::open_document125(&tabs, "alpha",
                             "projects/alpha");
  const md::Result125 beta =
      md::open_document125(&tabs, "beta", "projects/beta");
  const md::Result125 untitled =
      md::create_untitled125(&tabs, "Untitled");
  (void)md::note_edit125(&tabs, beta.doc_id);
  (void)md::note_edit125(&tabs, untitled.doc_id);
  (void)md::switch_document125(&tabs, beta.doc_id);
  fixture.manager = fixture_manager();
  (void)se::tick_slot126(&fixture.manager, beta.doc_id,
                         dirty_sample(2), 0.0);
  (void)se::tick_slot126(&fixture.manager, untitled.doc_id,
                         dirty_sample(2), 0.0);
  const auto comparison = as::compare_recovery123(
      as::meta_of123(make_record("beta", 'b')), 1767225500,
      hash64('c'));
  (void)se::begin_prompt126(&fixture.manager, beta.doc_id,
                            make_record("beta", 'b'),
                            comparison);
  (void)se::begin_prompt126(&fixture.manager,
                            untitled.doc_id,
                            make_record("Untitled", 'd'),
                            as::Comparison123());
  return fixture;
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
      [&](const FrameFixture126& fixture,
          t120::ToastQueue120* toasts,
          const s110::EditorSettings110& settings,
          se::WholeWindowProbe126* probe) {
        i18n::I18nState language = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            se::render_whole_window126(
                fixture.manager, fixture.tabs, toasts,
                settings, copy, theme, 10.0, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };
  const auto region_gray = [&](const std::vector<std::uint8_t>& image,
                               int x0, int y0, int x1, int y1,
                               std::uint8_t value) {
    std::size_t count = 0;
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) {
        const std::size_t pixel =
            (static_cast<std::size_t>(y) *
                 static_cast<std::size_t>(width) +
             static_cast<std::size_t>(x)) *
            4;
        if (image[pixel] == value &&
            image[pixel + 1] == value &&
            image[pixel + 2] == value)
          ++count;
      }
    return count;
  };
  const auto click_at = [&](float cx, float cy,
                            const FrameFixture126& fixture,
                            t120::ToastQueue120* toasts,
                            const s110::EditorSettings110&
                                settings,
                            se::WholeWindowProbe126* probe) {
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
      i18n::I18nState language = settings.language;
      const s111::LocalizedCopy111 copy =
          s111::build_localized_copy111(
              rc::app_i18n_table118(), &language);
      (void)se::render_whole_window126(
          fixture.manager, fixture.tabs, toasts, settings,
          copy, theme, 10.0, probe);
      (void)ui.end_frame();
    }
  };

  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  FrameFixture126 fixture = frame_fixture();
  t120::ToastQueue120 toasts;
  const as::Copy123 en_copy =
      as::copy123(i18n::Language::En);
  const t120::PushSpec120 toast_spec = as::toast_spec123(
      as::ToastEvent123::PromptFound, i18n::Language::En,
      en_copy.detail_newer);
  (void)t120::push_toast120(&toasts, toast_spec, 10.0);

  // EN whole window: tab bar with two dirty dots,
  // prompt-queue card at the head (beta, 1 / 2).
  se::WholeWindowProbe126 en_probe;
  check(render_whole(fixture, &toasts, en_settings,
                     &en_probe)
                .empty() &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8,
        "en whole chrome panels 68");
  check(en_probe.tab_bar.drawn &&
            en_probe.tab_bar.tabs.size() == 3 &&
            en_probe.tab_bar.dirty_drawn == 2,
        "en tab bar three tabs two dirty dots");
  check(en_probe.prompt.drawn &&
            en_probe.prompt.doc_id == 2 &&
            en_probe.prompt.queue_count == 2 &&
            en_probe.prompt.queue_label ==
                "Recovery queue: 1 / 2" &&
            contains(en_probe.prompt.document_line,
                     "Document: beta") &&
            en_probe.prompt.title ==
                "Recover unsaved changes",
        "en prompt queue head beta 1 of 2");
  check(en_probe.prompt.recover_x0 <
                en_probe.prompt.discard_x0 &&
            en_probe.prompt.discard_x0 <
                en_probe.prompt.later_x0 &&
            en_probe.prompt.recover_y1 <= en_probe.prompt.y1,
        "en prompt button rects ordered inside card");
  const std::vector<std::uint8_t> en_image =
      capture("session126_en_prompt_queue.png");
  check(region_gray(
            en_image,
            static_cast<int>(en_probe.prompt.x0) + 8,
            static_cast<int>(en_probe.prompt.y0) + 8,
            static_cast<int>(en_probe.prompt.x1) - 8,
            static_cast<int>(en_probe.prompt.y1) - 8,
            28) > 5000,
        "en prompt card rasterized");
  std::printf(
      "EVIDENCE en prompt doc=%llu queue=%zu label=%s\n",
      static_cast<unsigned long long>(en_probe.prompt.doc_id),
      en_probe.prompt.queue_count,
      en_probe.prompt.queue_label.c_str());

  // Injected Later click rotates the queue: the
  // untitled tab's prompt becomes the head.
  se::WholeWindowProbe126 later_click;
  click_at((en_probe.prompt.later_x0 +
            en_probe.prompt.later_x1) *
               0.5f,
           (en_probe.prompt.later_y0 +
            en_probe.prompt.later_y1) *
               0.5f,
           fixture, &toasts, en_settings, &later_click);
  check(later_click.prompt.clicked &&
            later_click.prompt.clicked_action ==
                as::PromptAction123::Later,
        "injected later click reported");
  check(se::resolve_prompt126(
            &fixture.manager,
            later_click.prompt.clicked_action,
            [](std::uint64_t, as::PromptAction123,
               const as::RecoveryMeta123&) {
              return std::string();
            })
            .ok() &&
            fixture.manager.prompt_head()->doc_id == 3,
        "later click rotates to untitled head");
  se::WholeWindowProbe126 second_probe;
  check(render_whole(fixture, &toasts, en_settings,
                     &second_probe)
                .empty() &&
            second_probe.prompt.drawn &&
            second_probe.prompt.doc_id == 3 &&
            contains(second_probe.prompt.document_line,
                     "Untitled document"),
        "second head untitled document line");
  (void)capture("session126_en_prompt_second.png");
  // Injected Recover click resolves the untitled
  // head; beta's prompt returns to the front.
  se::WholeWindowProbe126 recover_click;
  click_at((second_probe.prompt.recover_x0 +
            second_probe.prompt.recover_x1) *
               0.5f,
           (second_probe.prompt.recover_y0 +
            second_probe.prompt.recover_y1) *
               0.5f,
           fixture, &toasts, en_settings, &recover_click);
  check(recover_click.prompt.clicked &&
            recover_click.prompt.clicked_action ==
                as::PromptAction123::Recover,
        "injected recover click reported");
  check(se::resolve_prompt126(
            &fixture.manager,
            recover_click.prompt.clicked_action,
            [](std::uint64_t, as::PromptAction123,
               const as::RecoveryMeta123&) {
              return std::string();
            })
            .ok() &&
            fixture.manager.prompt_count() == 1 &&
            fixture.manager.prompt_head()->doc_id == 2,
        "recover click dequeues untitled");

  // ZH whole window: zh queue label + document
  // line on the prompt card.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  FrameFixture126 zh_fixture = frame_fixture();
  t120::ToastQueue120 zh_toasts;
  se::WholeWindowProbe126 zh_probe;
  check(render_whole(zh_fixture, &zh_toasts, zh_settings,
                     &zh_probe)
                .empty() &&
            zh_probe.view_menu_items == 68 &&
            zh_probe.tab_bar.drawn &&
            zh_probe.tab_bar.documents_label == "文档" &&
            zh_probe.prompt.drawn &&
            zh_probe.prompt.queue_label == "恢复队列: 1 / 2" &&
            contains(zh_probe.prompt.document_line, "文档") &&
            zh_probe.prompt.title == "恢复未保存的修改",
        "zh prompt queue card drawn");
  const std::vector<std::uint8_t> zh_image =
      capture("session126_zh_prompt_queue.png");
  check(region_gray(
            zh_image,
            static_cast<int>(zh_probe.prompt.x0) + 8,
            static_cast<int>(zh_probe.prompt.y0) + 8,
            static_cast<int>(zh_probe.prompt.x1) - 8,
            static_cast<int>(zh_probe.prompt.y1) - 8,
            28) > 5000,
        "zh prompt card rasterized");
  std::printf(
      "EVIDENCE zh prompt x0=%.1f y0=%.1f x1=%.1f "
      "y1=%.1f queue=%s\n",
      zh_probe.prompt.x0, zh_probe.prompt.y0,
      zh_probe.prompt.x1, zh_probe.prompt.y1,
      zh_probe.prompt.queue_label.c_str());

  // Empty queue: no card; broken theme refused.
  FrameFixture126 empty_fixture;
  empty_fixture.tabs = fixture.tabs;
  t120::ToastQueue120 empty_toasts;
  se::WholeWindowProbe126 empty_probe;
  check(render_whole(empty_fixture, &empty_toasts,
                     en_settings, &empty_probe)
                .empty() &&
            empty_probe.tab_bar.drawn &&
            !empty_probe.prompt.drawn,
        "empty queue whole window no card");
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  th::Theme broken = theme;
  broken.tokens.clear();
  se::PromptProbe126 broken_probe;
  check(!se::render_prompt_queue126(
             zh_fixture.manager, zh_fixture.tabs, broken,
             i18n::Language::En, &broken_probe)
             .empty(),
        "invalid theme prompt refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance126-20261227";
  test_flags_registry();
  test_slot_paths();
  test_ensure_remove_config();
  test_inactive_autosave();
  test_prompt_queue();
  test_session_format();
  test_session_startup();
  test_atlas();
  test_frames(dir);
  std::printf("editor126 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
