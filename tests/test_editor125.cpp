// 125th cut B group: multi-document tabs
// (editor_multidoc125.h). Covers:
//   - open / focus-existing (normalised path
//     dedup, no duplicate tab), untitled create,
//     title derivation, capacity bound refusal;
//   - transactional switch (unique active,
//     unknown id named refusal untouched, same-id
//     no-op);
//   - per-document save points mirroring the 116
//     history view (dirty derived, superseded
//     dirty at every cursor, sync / note-edit /
//     mark-saved, inconsistent sync refused);
//   - close state machine: clean closes at once
//     with neighbour takeover, dirty arms the
//     pending confirmation, modal refusals while
//     it stands (open / switch / close / retitle
//     named, documents + active + pending
//     untouched), resolve save (callback refusal
//     and missing callback keep doc + pending),
//     discard, cancel, resolve-without-pending
//     refused, save-point sync clearing a moot
//     confirmation;
//   - title-conflict disambiguation (parent
//     directory suffix, untitled id suffix,
//     still-colliding id join);
//   - session serialization round-trip (escapes,
//     dirty + superseded entries, empty set) and
//     a malformed battery refused by name with
//     the parse target untouched;
//   - registration verdict: chrome / overlay, not
//     a panel -- registry stays 68, i18n table
//     114, autosave recovery single-slot named;
//   - bilingual tab / confirmation copy, authored
//     zh in the CJK atlas merge (i18n106
//     authored_multidoc list + cjk112), every
//     drawn zh codepoint covered, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (tab bar
//     with dirty dot + disambiguated titles,
//     injected tab click switches, injected close
//     click on a dirty tab arms the confirmation
//     card, injected cancel / discard clicks
//     resolve it).
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs an
// RHI device, so the evidence mirrors the editor
// chrome around the real tab bar + confirmation
// card, not a captured EditorApp frame
// (editor_app.cpp is syntax-checked separately;
// its stash-swap paths drive exactly the data
// transactions exercised here). Autosave
// recovery stays one slot per project root; an
// inactive dirty tab has no recovery file. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb -O0
//   -Wall -Wextra -Wshadow -Werror
//   tests/test_editor125.cpp
//   src/editor/ui_context.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance125-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_multidoc125.h"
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

namespace md = wf::editor::multidoc125;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;

// Atlas merge size: 352 at the 124th cut, the
// multidoc zh copy adds exactly four new glyphs.
// 126th cut: session zh copy adds three glyphs
// (356 -> 359); historical record stands.
constexpr std::size_t kExpectedMerge125 = 359;

// Documents / active / pending identity, ignoring
// counters and last_status (refusals count).
bool same_shape(const md::State125& a,
                const md::State125& b) {
  return a.docs == b.docs && a.active_id == b.active_id &&
         a.next_id == b.next_id &&
         a.capacity == b.capacity &&
         a.pending.active == b.pending.active &&
         a.pending.doc_id == b.pending.doc_id;
}

void test_flags_registry() {
  check(md::kEditorAppMounted && !md::kRegisteredAsPanel &&
            md::kAppPanelCount125 == 68 &&
            !md::kRealWindowVerified &&
            !md::kRealClickVerified &&
            !md::kGpuUploadVerified &&
            md::kAutosaveMultiSlot && !md::kA3Authorized &&
            !md::kBeyondUeClaimed,
        "125 flags overlay not panel autosave multi slot 126");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) == 0,
        "registry stays 68 stubs 0");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  md::State125 state;
  const std::string described = md::describe125(state);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "overlay=true") &&
            contains(described, "docs=0") &&
            contains(described,
                     "autosave_multi_slot=true") &&
            contains(described, "real_window=NOT_VERIFIED") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe panels 68 overlay multi slot 126");
  check(md::validate_state125(state).empty() &&
            state.active() == nullptr &&
            state.capacity == md::kDefaultCapacity125,
        "empty state valid no active default capacity");
}

void test_open_focus_switch() {
  md::State125 state;
  const md::Result125 first = md::open_document125(
      &state, "Alpha", "projects/alpha");
  check(first.ok() && first.created && first.switched &&
            state.docs.size() == 1 &&
            state.active_id == first.doc_id &&
            !state.docs[0].untitled &&
            !state.docs[0].dirty(),
        "open first document active clean");
  const md::Result125 second = md::open_document125(
      &state, "", "projects/beta");
  check(second.ok() && second.created &&
            state.docs.size() == 2 &&
            state.active_id == second.doc_id &&
            state.docs[1].title == "beta",
        "open second title derived from basename");
  // Reopen the first path in a different spelling:
  // focuses, never duplicates.
  const md::Result125 refocus = md::open_document125(
      &state, "Alpha Again", "projects//alpha/");
  check(refocus.ok() && refocus.focused_existing &&
            !refocus.created && refocus.switched &&
            refocus.doc_id == first.doc_id &&
            state.docs.size() == 2 &&
            state.active_id == first.doc_id &&
            state.docs[0].title == "Alpha" &&
            state.focused_total == 1,
        "reopen focuses existing no duplicate");
  const md::Result125 refocus_same =
      md::open_document125(&state, "Alpha",
                           "projects\\alpha");
  check(refocus_same.ok() &&
            refocus_same.focused_existing &&
            !refocus_same.switched &&
            state.docs.size() == 2,
        "backslash spelling focuses active no switch");
  check(md::normalize_path125("./a//b/") == "a/b" &&
            md::normalize_path125("/") == "/" &&
            md::basename125("a/b/c") == "c" &&
            md::parent_name125("a/b/c") == "b" &&
            md::parent_name125("c") == "",
        "path helpers normalise basename parent");
  // Switch: same-id no-op, real switch, unknown
  // refused untouched.
  const md::Result125 noop =
      md::switch_document125(&state, first.doc_id);
  check(noop.ok() && !noop.switched &&
            state.active_id == first.doc_id,
        "switch to active is no-op");
  const md::State125 before = state;
  const md::Result125 unknown =
      md::switch_document125(&state, 9999);
  check(contains(unknown.error,
                 "DocumentUnknownRefused") &&
            same_shape(state, before) &&
            state.refusals_total ==
                before.refusals_total + 1,
        "switch unknown named shape untouched");
  const md::Result125 switched =
      md::switch_document125(&state, second.doc_id);
  check(switched.ok() && switched.switched &&
            state.active_id == second.doc_id &&
            state.switch_total >= 2,
        "switch moves unique active");
  // Untitled documents never deduplicate.
  const md::Result125 untitled1 =
      md::create_untitled125(&state, "");
  const md::Result125 untitled2 =
      md::create_untitled125(&state, "");
  check(untitled1.ok() && untitled2.ok() &&
            untitled1.doc_id != untitled2.doc_id &&
            state.docs.size() == 4 &&
            state.active_id == untitled2.doc_id &&
            state.docs[2].untitled &&
            state.docs[2].title == "Untitled",
        "untitled create never deduplicates");
  // Named refusals: empty path, overlong title,
  // null targets.
  const md::State125 shape = state;
  check(contains(md::open_document125(&state, "X", "")
                     .error,
                 "PathEmptyRefused") &&
            same_shape(state, shape),
        "open empty path refused untouched");
  check(contains(md::open_document125(
                     &state,
                     std::string(md::kMaxTitleBytes125 + 1,
                                 't'),
                     "projects/gamma")
                     .error,
                 "TitleInvalidRefused") &&
            same_shape(state, shape),
        "open overlong title refused untouched");
  check(contains(md::open_document125(nullptr, "X", "p")
                     .error,
                 "NullTarget") &&
            contains(md::switch_document125(nullptr, 1)
                         .error,
                     "NullTarget") &&
            contains(md::create_untitled125(nullptr, "")
                         .error,
                     "NullTarget"),
        "null targets refused named");
}

void test_capacity() {
  md::State125 state;
  check(md::set_capacity125(&state, 2).ok() &&
            state.capacity == 2,
        "capacity set 2");
  check(md::open_document125(&state, "A", "p/a").ok() &&
            md::open_document125(&state, "B", "p/b").ok(),
        "fill capacity");
  const md::State125 before = state;
  const md::Result125 full =
      md::open_document125(&state, "C", "p/c");
  check(contains(full.error, "CapacityFullRefused") &&
            same_shape(state, before),
        "capacity full open refused untouched");
  check(contains(md::create_untitled125(&state, "").error,
                 "CapacityFullRefused") &&
            same_shape(state, before),
        "capacity full untitled refused untouched");
  // Focusing an open document still works at
  // capacity (no new entry).
  const md::Result125 focus =
      md::open_document125(&state, "A", "p/a");
  check(focus.ok() && focus.focused_existing &&
            state.docs.size() == 2,
        "focus at capacity allowed");
  check(contains(md::set_capacity125(&state, 1).error,
                 "CapacityBelowOpenRefused") &&
            state.capacity == 2,
        "capacity below open refused");
  check(contains(md::set_capacity125(&state, 0).error,
                 "CapacityInvalidRefused") &&
            contains(md::set_capacity125(
                         &state, md::kMaxCapacity125 + 1)
                         .error,
                     "CapacityInvalidRefused"),
        "capacity out of range refused");
  check(md::set_capacity125(&state,
                            md::kMaxCapacity125)
                .ok() &&
            md::open_document125(&state, "C", "p/c").ok(),
        "capacity raised open proceeds");
}

void test_save_points() {
  md::State125 state;
  const md::Result125 a =
      md::open_document125(&state, "A", "p/a");
  const md::Result125 b =
      md::open_document125(&state, "B", "p/b");
  check(!state.find(a.doc_id)->dirty() &&
            !state.find(b.doc_id)->dirty(),
        "opened documents clean");
  check(md::note_edit125(&state, a.doc_id).ok() &&
            state.find(a.doc_id)->dirty() &&
            !state.find(b.doc_id)->dirty() &&
            state.dirty_count() == 1,
        "edit dirties only its document");
  check(md::mark_saved125(&state, a.doc_id).ok() &&
            !state.find(a.doc_id)->dirty() &&
            state.find(a.doc_id)->save.saved_cursor == 1,
        "mark saved at cursor clean");
  // Sync from a 116-style view: cursor off the
  // save point is dirty, back on it is clean,
  // superseded is dirty at every cursor.
  md::SavePointRef125 view;
  view.cursor = 7;
  view.saved_cursor = 5;
  view.save_valid = true;
  view.save_superseded = false;
  check(md::sync_save_point125(&state, b.doc_id, view,
                               42)
                .ok() &&
            state.find(b.doc_id)->dirty() &&
            state.find(b.doc_id)->revision == 42,
        "sync cursor off save point dirty");
  view.cursor = 5;
  check(md::sync_save_point125(&state, b.doc_id, view,
                               43)
                .ok() &&
            !state.find(b.doc_id)->dirty(),
        "sync back on save point clean");
  view.save_valid = false;
  view.save_superseded = true;
  view.saved_cursor = -1;
  check(md::sync_save_point125(&state, b.doc_id, view,
                               44)
                .ok() &&
            state.find(b.doc_id)->dirty(),
        "superseded save point dirty at cursor");
  view.cursor = 0;
  check(md::sync_save_point125(&state, b.doc_id, view,
                               45)
                .ok() &&
            state.find(b.doc_id)->dirty(),
        "superseded dirty at zero too");
  // Inconsistent sync refuses untouched.
  const md::State125 before = state;
  md::SavePointRef125 bad;
  bad.save_valid = true;
  bad.save_superseded = true;
  check(contains(md::sync_save_point125(&state, b.doc_id,
                                        bad, 46)
                     .error,
                 "SavePointInvalidRefused") &&
            same_shape(state, before),
        "valid+superseded sync refused untouched");
  bad.save_superseded = false;
  bad.saved_cursor = -1;
  check(contains(md::sync_save_point125(&state, b.doc_id,
                                        bad, 46)
                     .error,
                 "SavePointInvalidRefused") &&
            same_shape(state, before),
        "valid negative saved sync refused");
  check(contains(md::note_edit125(&state, 9999).error,
                 "DocumentUnknownRefused") &&
            contains(md::mark_saved125(&state, 9999).error,
                     "DocumentUnknownRefused") &&
            contains(md::sync_save_point125(
                         &state, 9999, view, 1)
                         .error,
                     "DocumentUnknownRefused"),
        "save point ops unknown id refused");
}

void test_close_machine() {
  md::State125 state;
  const md::Result125 a =
      md::open_document125(&state, "A", "p/a");
  const md::Result125 b =
      md::open_document125(&state, "B", "p/b");
  const md::Result125 c =
      md::open_document125(&state, "C", "p/c");
  // Clean inactive close: active stands.
  const md::Result125 closed_a =
      md::request_close125(&state, a.doc_id);
  check(closed_a.ok() && closed_a.closed &&
            !closed_a.needs_confirm &&
            state.docs.size() == 2 &&
            state.active_id == c.doc_id,
        "clean inactive close active stands");
  // Clean active close: previous neighbour (no
  // next) takes over.
  const md::Result125 closed_c =
      md::request_close125(&state, c.doc_id);
  check(closed_c.ok() && closed_c.closed &&
            state.docs.size() == 1 &&
            state.active_id == b.doc_id,
        "clean active close neighbour takes over");
  // Dirty close arms confirmation; modal refusals.
  check(md::note_edit125(&state, b.doc_id).ok(),
        "edit b dirty");
  const md::Result125 armed =
      md::request_close125(&state, b.doc_id);
  check(armed.ok() && armed.needs_confirm &&
            !armed.closed && state.docs.size() == 1 &&
            state.pending.active &&
            state.pending.doc_id == b.doc_id &&
            state.confirm_requests == 1,
        "dirty close arms confirmation doc stands");
  const md::State125 pending_shape = state;
  check(contains(md::switch_document125(&state, b.doc_id)
                     .error,
                 "CloseConfirmPendingRefused") &&
            contains(md::open_document125(&state, "D",
                                          "p/d")
                         .error,
                     "CloseConfirmPendingRefused") &&
            contains(md::create_untitled125(&state, "")
                         .error,
                     "CloseConfirmPendingRefused") &&
            contains(md::request_close125(&state, b.doc_id)
                         .error,
                     "CloseConfirmPendingRefused") &&
            contains(md::retitle125(&state, b.doc_id, "B2",
                                    "p/b2")
                         .error,
                     "CloseConfirmPendingRefused") &&
            same_shape(state, pending_shape),
        "modal refusals while confirm stands untouched");
  // Cancel keeps the document.
  const md::Result125 cancelled = md::resolve_close125(
      &state, md::CloseAction125::CancelClose, nullptr);
  check(cancelled.ok() && !cancelled.closed &&
            state.docs.size() == 1 &&
            !state.pending.active &&
            state.find(b.doc_id)->dirty() &&
            state.confirm_cancelled == 1,
        "cancel keeps dirty document");
  // Resolve with nothing pending refuses.
  check(contains(md::resolve_close125(
                     &state,
                     md::CloseAction125::DiscardAndClose,
                     nullptr)
                     .error,
                 "NoCloseConfirmRefused"),
        "resolve without pending refused");
  // Save with missing callback: pending stands.
  check(md::request_close125(&state, b.doc_id)
            .needs_confirm,
        "rearm confirm");
  const md::State125 rearmed = state;
  check(contains(md::resolve_close125(
                     &state,
                     md::CloseAction125::SaveAndClose,
                     nullptr)
                     .error,
                 "SaveCallbackMissingRefused") &&
            same_shape(state, rearmed),
        "save missing callback pending stands");
  // Save callback refusal: pending stands, named.
  const md::Result125 save_refused =
      md::resolve_close125(
          &state, md::CloseAction125::SaveAndClose,
          [](const md::Entry125& entry) {
            return std::string("DiskFull:path=") +
                   entry.path;
          });
  check(contains(save_refused.error,
                 "SaveBeforeCloseFailed") &&
            contains(save_refused.error, "DiskFull") &&
            same_shape(state, rearmed),
        "save refusal keeps doc and pending named");
  // Save success closes; last tab leaves no active.
  std::string saved_path;
  const md::Result125 saved = md::resolve_close125(
      &state, md::CloseAction125::SaveAndClose,
      [&saved_path](const md::Entry125& entry) {
        saved_path = entry.path;
        return std::string();
      });
  check(saved.ok() && saved.closed &&
            saved_path == "p/b" && state.docs.empty() &&
            state.active_id == 0 &&
            state.confirm_saved == 1 &&
            md::validate_state125(state).empty(),
        "save and close last tab empty valid");
  // Discard path + next-neighbour takeover.
  const md::Result125 d =
      md::open_document125(&state, "D", "p/d");
  const md::Result125 e =
      md::open_document125(&state, "E", "p/e");
  check(md::switch_document125(&state, d.doc_id).ok() &&
            md::note_edit125(&state, d.doc_id).ok(),
        "switch and dirty d");
  check(md::request_close125(&state, d.doc_id)
            .needs_confirm,
        "arm discard confirm");
  const md::Result125 discarded = md::resolve_close125(
      &state, md::CloseAction125::DiscardAndClose,
      nullptr);
  check(discarded.ok() && discarded.closed &&
            state.docs.size() == 1 &&
            state.active_id == e.doc_id &&
            state.confirm_discarded == 1,
        "discard closes next neighbour active");
  // Syncing clean clears a moot confirmation.
  check(md::note_edit125(&state, e.doc_id).ok() &&
            md::request_close125(&state, e.doc_id)
                .needs_confirm,
        "arm moot confirm");
  check(md::mark_saved125(&state, e.doc_id).ok() &&
            !state.pending.active &&
            !state.find(e.doc_id)->dirty(),
        "mark saved clears moot confirmation");
  check(md::note_edit125(&state, e.doc_id).ok() &&
            md::request_close125(&state, e.doc_id)
                .needs_confirm,
        "rearm for sync clear");
  md::SavePointRef125 clean_view;
  clean_view.cursor = 3;
  clean_view.saved_cursor = 3;
  check(md::sync_save_point125(&state, e.doc_id,
                               clean_view, 9)
                .ok() &&
            !state.pending.active,
        "sync clean clears moot confirmation");
  check(contains(md::request_close125(&state, 9999).error,
                 "DocumentUnknownRefused") &&
            contains(md::request_close125(nullptr, 1).error,
                     "NullTarget") &&
            contains(md::resolve_close125(
                         nullptr,
                         md::CloseAction125::CancelClose,
                         nullptr)
                         .error,
                     "NullTarget"),
        "close unknown and null refused");
}

void test_display_titles() {
  md::State125 state;
  const md::Result125 one = md::open_document125(
      &state, "scene", "projects/one/scene");
  check(md::display_title125(state, one.doc_id) ==
            "scene",
        "unique title no suffix");
  const md::Result125 two = md::open_document125(
      &state, "scene", "projects/two/scene");
  check(md::display_title125(state, one.doc_id) ==
            "scene (one)" &&
            md::display_title125(state, two.doc_id) ==
                "scene (two)",
        "same title parent suffix disambiguates");
  const md::Result125 three = md::open_document125(
      &state, "scene", "other/one/scene");
  check(contains(md::display_title125(state, one.doc_id),
                 "scene (one) #") &&
            contains(
                md::display_title125(state, three.doc_id),
                "scene (one) #") &&
            md::display_title125(state, one.doc_id) !=
                md::display_title125(state, three.doc_id) &&
            md::display_title125(state, two.doc_id) ==
                "scene (two)",
        "still colliding gains id suffix");
  const md::Result125 untitled1 =
      md::create_untitled125(&state, "Untitled");
  const md::Result125 untitled2 =
      md::create_untitled125(&state, "Untitled");
  check(md::display_title125(state, untitled1.doc_id) ==
                "Untitled (#" +
                    std::to_string(untitled1.doc_id) + ")" &&
            md::display_title125(state, untitled2.doc_id) ==
                "Untitled (#" +
                    std::to_string(untitled2.doc_id) + ")",
        "untitled clash id suffix");
  check(md::display_title125(state, 9999).empty(),
        "display title unknown empty");
  // Retitle into a clash and out again; duplicate
  // path retitle refused.
  const md::State125 before = state;
  check(contains(md::retitle125(&state, two.doc_id,
                                "scene", "projects/one/scene")
                     .error,
                 "DuplicatePathRefused") &&
            same_shape(state, before),
        "retitle duplicate path refused untouched");
  check(md::retitle125(&state, two.doc_id, "renamed",
                       "projects/two/scene")
                .ok() &&
            md::display_title125(state, two.doc_id) ==
                "renamed",
        "retitle resolves clash");
}

void test_serialization() {
  md::State125 state;
  check(md::set_capacity125(&state, 8).ok(),
        "session capacity 8");
  const md::Result125 a = md::open_document125(
      &state, "Alpha Scene", "projects/alpha scene");
  const md::Result125 b =
      md::create_untitled125(&state, "Untitled ~%");
  const md::Result125 c =
      md::open_document125(&state, "Gamma", "p/gamma");
  check(md::note_edit125(&state, a.doc_id).ok() &&
            md::note_edit125(&state, b.doc_id).ok(),
        "session edits dirty a b");
  md::SavePointRef125 superseded;
  superseded.cursor = 4;
  superseded.saved_cursor = -1;
  superseded.save_valid = false;
  superseded.save_superseded = true;
  check(md::sync_save_point125(&state, c.doc_id,
                               superseded, 77)
                .ok() &&
            md::switch_document125(&state, a.doc_id).ok(),
        "session superseded c active a");
  std::string text;
  check(md::serialize125(state, &text).empty() &&
            contains(text, "shuttleforge_multidoc125 v1") &&
            contains(text, "Alpha%20Scene") &&
            contains(text, "Untitled%20%7E%25"),
        "serialize escapes spaces tilde percent");
  md::State125 restored;
  check(md::parse125(text, &restored).empty() &&
            restored.docs == state.docs &&
            restored.active_id == state.active_id &&
            restored.next_id == state.next_id &&
            restored.capacity == state.capacity &&
            !restored.pending.active &&
            restored.dirty_count() == 3,
        "session round trip docs active dirty");
  // Pending confirmation is not serialized: the
  // dirty document returns open, not mid-dialog.
  check(md::request_close125(&state, a.doc_id)
            .needs_confirm,
        "arm before serialize");
  std::string pending_text;
  check(md::serialize125(state, &pending_text).empty(),
        "serialize with pending");
  md::State125 restored2;
  check(md::parse125(pending_text, &restored2).empty() &&
            !restored2.pending.active &&
            restored2.docs.size() == 3,
        "pending not serialized doc stands");
  // Empty set round trip.
  md::State125 empty;
  std::string empty_text;
  check(md::serialize125(empty, &empty_text).empty(),
        "serialize empty");
  md::State125 empty_restored;
  check(md::parse125(empty_text, &empty_restored)
                .empty() &&
            empty_restored.docs.empty() &&
            empty_restored.active_id == 0,
        "empty session round trip");
  check(contains(md::serialize125(state, nullptr),
                 "NullTarget") &&
            contains(md::parse125(text, nullptr),
                     "NullTarget"),
        "serialize parse null refused");
  // Malformed battery: named refusal, target
  // untouched.
  md::State125 target;
  check(md::open_document125(&target, "Keep", "p/keep")
            .ok(),
        "malformed target fixture");
  const md::State125 target_before = target;
  const auto malformed = [&](const std::string& bad,
                             const char* needle,
                             const char* what) {
    check(contains(md::parse125(bad, &target), needle) &&
              same_shape(target, target_before),
          what);
  };
  malformed("", "SessionTruncatedRefused", "empty text");
  malformed(replaced(text, "shuttleforge_multidoc125 v1",
                     "shuttleforge_multidoc125 v2"),
            "SessionMagicRefused", "bad magic version");
  malformed(replaced(text, "capacity 8", "capacity x"),
            "SessionHeaderRefused", "bad capacity field");
  malformed(replaced(text, "capacity 8", "capacity 999"),
            "SessionHeaderRefused", "capacity over max");
  malformed(replaced(text, "count 3", "count 2"),
            "SessionCountRefused", "count mismatch");
  malformed(replaced(text, "end\n", "done\n"),
            "SessionEndRefused", "bad end line");
  malformed(text + "extra\n", "SessionCountRefused",
            "trailing extra line");
  malformed(replaced(text, "active 1", "active 999"),
            "SessionInvalidRefused", "active unknown");
  malformed(replaced(text, "next_id 4", "next_id 2"),
            "SessionInvalidRefused", "next id collides");
  malformed(replaced(text, "doc 2 1", "doc 1 1"),
            "SessionInvalidRefused", "duplicate id");
  malformed(replaced(text, "p/gamma",
                     "projects/alpha%20scene"),
            "SessionInvalidRefused", "duplicate path");
  malformed(replaced(text, "Alpha%20Scene", "Alpha%2"),
            "SessionDocRefused", "truncated escape");
  malformed(replaced(text, "Alpha%20Scene", "Alpha%41"),
            "SessionDocRefused", "non escape percent");
  malformed(replaced(text, "doc 3 0 4 -1 0 1 77",
                     "doc 3 0 4 -1 1 1 77"),
            "SessionInvalidRefused",
            "valid and superseded in file");
  malformed(replaced(text, "doc 3 0", "doc 3 2"),
            "SessionDocRefused", "bad bool field");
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
  for (const std::string& text : md::drawn_zh_copy125()) {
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
        "every drawn multidoc zh codepoint in merge set");
  check(i18n::authored_multidoc_zh_copy106().size() ==
            md::drawn_zh_copy125().size(),
        "authored multidoc copy lockstep size");
  // Ripple counted honestly: merge was 352 glyphs
  // at the 124th cut; the tab / confirmation zh
  // copy adds the new glyphs asserted here.
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge125,
        "atlas merge size over 124");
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
        "ui atlas full merge incl multidoc copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : md::drawn_zh_copy125()) {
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
  check(glyphs, "multidoc zh glyphs resolve no fallback");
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


// Tab fixture: three documents, two same-title
// (parent disambiguation), middle one dirty and
// active.
md::State125 fixture_state() {
  md::State125 state;
  (void)md::open_document125(&state, "scene",
                             "projects/one/scene");
  const md::Result125 two = md::open_document125(
      &state, "scene", "projects/two/scene");
  (void)md::open_document125(&state, "harbor",
                             "projects/harbor");
  (void)md::switch_document125(&state, two.doc_id);
  (void)md::note_edit125(&state, two.doc_id);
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
      [&](const md::State125& state,
          const s110::EditorSettings110& settings,
          md::WholeWindowProbe125* probe) {
        i18n::I18nState language = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame({}, static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            md::render_whole_window125(state, settings,
                                       copy, theme, probe);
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

  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  md::State125 state = fixture_state();
  const std::uint64_t active_before = state.active_id;

  // EN whole window: tab bar under the menu, three
  // tabs, disambiguated titles, one dirty dot, no
  // confirmation card.
  md::WholeWindowProbe125 en_probe;
  check(render_whole(state, en_settings, &en_probe)
                .empty() &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8,
        "en whole chrome panels 68");
  check(en_probe.tab_bar.drawn &&
            en_probe.tab_bar.tabs.size() == 3 &&
            en_probe.tab_bar.overflow_count == 0 &&
            en_probe.tab_bar.dirty_drawn == 1 &&
            en_probe.tab_bar.documents_label ==
                "Documents" &&
            en_probe.tab_bar.unsaved_label == "Unsaved: 1" &&
            !en_probe.confirm.drawn,
        "en tab bar three tabs one dirty dot");
  check(en_probe.tab_bar.tabs[0].display_title ==
                "scene (one)" &&
            en_probe.tab_bar.tabs[1].display_title ==
                "scene (two)" &&
            en_probe.tab_bar.tabs[1].active &&
            en_probe.tab_bar.tabs[1].dirty &&
            en_probe.tab_bar.tabs[1].dirty_dot_drawn &&
            !en_probe.tab_bar.tabs[0].dirty_dot_drawn &&
            en_probe.tab_bar.tabs[2].display_title ==
                "harbor",
        "en tab titles disambiguated active dirty");
  check(en_probe.tab_bar.y0 > 0.0f &&
            en_probe.tab_bar.tabs[0].x1 <=
                en_probe.tab_bar.tabs[1].x0 &&
            en_probe.tab_bar.tabs[1].close_x0 >
                en_probe.tab_bar.tabs[1].x0 &&
            en_probe.tab_bar.tabs[1].close_x1 <=
                en_probe.tab_bar.tabs[1].x1,
        "en tab rects ordered close inside tab");
  const std::vector<std::uint8_t> en_image =
      capture("multidoc125_en_tabs.png");
  check(region_gray(en_image, 0,
                    static_cast<int>(en_probe.tab_bar.y0),
                    width,
                    static_cast<int>(en_probe.tab_bar.y1),
                    20) > 5000,
        "en tab bar rasterized");
  std::printf(
      "EVIDENCE en tabs=%zu dirty=%zu bar_y0=%.1f "
      "active=%llu\n",
      en_probe.tab_bar.tabs.size(),
      en_probe.tab_bar.dirty_drawn, en_probe.tab_bar.y0,
      static_cast<unsigned long long>(state.active_id));

  // Injected clicks through the real whole window:
  // move / press / release at probe coordinates,
  // then the host performs the reported request
  // through the data transactions (the EditorApp
  // wrapper order).
  const auto click_at = [&](float cx, float cy,
                            const md::State125& click_state,
                            const s110::EditorSettings110&
                                settings,
                            md::WholeWindowProbe125* probe) {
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
      (void)md::render_whole_window125(
          click_state, settings, copy, theme, probe);
      (void)ui.end_frame();
    }
  };

  // Click the third tab: switch transaction runs.
  const md::TabRect125& third = en_probe.tab_bar.tabs[2];
  md::WholeWindowProbe125 tab_click;
  click_at((third.x0 + third.x1) * 0.5f,
           (third.y0 + third.y1) * 0.5f, state,
           en_settings, &tab_click);
  check(tab_click.tab_bar.clicked_tab_id == third.id &&
            tab_click.tab_bar.clicked_close_id == 0,
        "injected tab click reported");
  check(md::switch_document125(
            &state, tab_click.tab_bar.clicked_tab_id)
                .ok() &&
            state.active_id == third.id &&
            state.active_id != active_before,
        "tab click switch transaction");
  // Click the dirty second tab's close cross: arms
  // the confirmation, document stands.
  md::WholeWindowProbe125 close_click;
  const md::TabRect125& second = en_probe.tab_bar.tabs[1];
  click_at((second.close_x0 + second.close_x1) * 0.5f,
           (second.close_y0 + second.close_y1) * 0.5f,
           state, en_settings, &close_click);
  check(close_click.tab_bar.clicked_close_id ==
                second.id &&
            close_click.tab_bar.clicked_tab_id == 0,
        "injected close click reported wins over tab");
  const md::Result125 armed = md::request_close125(
      &state, close_click.tab_bar.clicked_close_id);
  check(armed.ok() && armed.needs_confirm &&
            state.docs.size() == 3 &&
            state.pending.doc_id == second.id,
        "close click arms confirmation");
  // EN confirmation frame + evidence.
  md::WholeWindowProbe125 confirm_probe;
  check(render_whole(state, en_settings, &confirm_probe)
                .empty() &&
            confirm_probe.confirm.drawn &&
            confirm_probe.confirm.doc_id == second.id &&
            confirm_probe.confirm.title ==
                "Close document?" &&
            contains(confirm_probe.confirm.detail,
                     "scene (two)") &&
            contains(confirm_probe.confirm.detail,
                     "unsaved changes"),
        "en confirm card drawn detail");
  check(confirm_probe.confirm.save_x0 <
                confirm_probe.confirm.discard_x0 &&
            confirm_probe.confirm.discard_x0 <
                confirm_probe.confirm.cancel_x0 &&
            confirm_probe.confirm.save_y1 <=
                confirm_probe.confirm.y1,
        "en confirm button rects ordered inside card");
  const std::vector<std::uint8_t> confirm_image =
      capture("multidoc125_en_confirm.png");
  check(region_gray(
            confirm_image,
            static_cast<int>(confirm_probe.confirm.x0) + 8,
            static_cast<int>(confirm_probe.confirm.y0) + 8,
            static_cast<int>(confirm_probe.confirm.x1) - 8,
            static_cast<int>(confirm_probe.confirm.y1) - 8,
            28) > 5000,
        "en confirm card rasterized");
  // Injected Cancel click resolves, doc stands.
  md::WholeWindowProbe125 cancel_click;
  click_at((confirm_probe.confirm.cancel_x0 +
            confirm_probe.confirm.cancel_x1) *
               0.5f,
           (confirm_probe.confirm.cancel_y0 +
            confirm_probe.confirm.cancel_y1) *
               0.5f,
           state, en_settings, &cancel_click);
  check(cancel_click.confirm.clicked &&
            cancel_click.confirm.clicked_action ==
                md::CloseAction125::CancelClose,
        "injected cancel click reported");
  check(md::resolve_close125(
            &state, cancel_click.confirm.clicked_action,
            nullptr)
                .ok() &&
            state.docs.size() == 3 &&
            !state.pending.active,
        "cancel click keeps document");
  // Re-arm and injected Discard click closes it.
  check(md::request_close125(&state, second.id)
            .needs_confirm,
        "rearm for discard click");
  md::WholeWindowProbe125 discard_probe;
  check(render_whole(state, en_settings, &discard_probe)
            .empty(),
        "discard confirm frame");
  md::WholeWindowProbe125 discard_click;
  click_at((discard_probe.confirm.discard_x0 +
            discard_probe.confirm.discard_x1) *
               0.5f,
           (discard_probe.confirm.discard_y0 +
            discard_probe.confirm.discard_y1) *
               0.5f,
           state, en_settings, &discard_click);
  check(discard_click.confirm.clicked &&
            discard_click.confirm.clicked_action ==
                md::CloseAction125::DiscardAndClose,
        "injected discard click reported");
  check(md::resolve_close125(
            &state, discard_click.confirm.clicked_action,
            nullptr)
                .closed &&
            state.docs.size() == 2 &&
            state.find(second.id) == nullptr,
        "discard click closes dirty document");

  // ZH whole window: zh tab label + unsaved count,
  // confirmation card in zh.
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  md::State125 zh_state = fixture_state();
  const std::uint64_t zh_dirty = zh_state.active_id;
  check(md::request_close125(&zh_state, zh_dirty)
            .needs_confirm,
        "zh arm confirm");
  md::WholeWindowProbe125 zh_probe;
  check(render_whole(zh_state, zh_settings, &zh_probe)
                .empty() &&
            zh_probe.view_menu_items == 68 &&
            zh_probe.tab_bar.drawn &&
            zh_probe.tab_bar.documents_label == "文档" &&
            zh_probe.tab_bar.unsaved_label == "未保存: 1" &&
            zh_probe.tab_bar.dirty_drawn == 1 &&
            zh_probe.confirm.drawn &&
            zh_probe.confirm.title == "关闭文档？" &&
            contains(zh_probe.confirm.detail,
                     "有未保存的修改。"),
        "zh tab bar and confirm drawn");
  const std::vector<std::uint8_t> zh_image =
      capture("multidoc125_zh_confirm.png");
  check(region_gray(
            zh_image,
            static_cast<int>(zh_probe.confirm.x0) + 8,
            static_cast<int>(zh_probe.confirm.y0) + 8,
            static_cast<int>(zh_probe.confirm.x1) - 8,
            static_cast<int>(zh_probe.confirm.y1) - 8,
            28) > 5000,
        "zh confirm card rasterized");
  std::printf(
      "EVIDENCE zh confirm x0=%.1f y0=%.1f x1=%.1f "
      "y1=%.1f title=%s\n",
      zh_probe.confirm.x0, zh_probe.confirm.y0,
      zh_probe.confirm.x1, zh_probe.confirm.y1,
      zh_probe.confirm.title.c_str());

  // Empty state: bar drawn with no tabs, no card;
  // broken theme refuses named.
  md::State125 empty_state;
  md::WholeWindowProbe125 empty_probe;
  check(render_whole(empty_state, en_settings,
                     &empty_probe)
                .empty() &&
            empty_probe.tab_bar.drawn &&
            empty_probe.tab_bar.tabs.empty() &&
            !empty_probe.confirm.drawn,
        "empty whole window bar no tabs no card");
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  th::Theme broken = theme;
  broken.tokens.clear();
  md::TabBarProbe125 broken_probe;
  check(!md::render_tab_bar125(zh_state, broken,
                               i18n::Language::En, 0.0f,
                               &broken_probe)
             .empty(),
        "invalid theme tab bar refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance125-20261227";
  test_flags_registry();
  test_open_focus_switch();
  test_capacity();
  test_save_points();
  test_close_machine();
  test_display_titles();
  test_serialization();
  test_atlas();
  test_frames(dir);
  std::printf("editor125 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
