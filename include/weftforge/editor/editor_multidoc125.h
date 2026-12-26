#pragma once

// Shuttleforge editor, 125th cut B group
// (2026-12-27): multi-document tabs. Until this
// cut EditorApp held exactly one document:
// opening a second project replaced the first
// (its undo timeline reset by explicit confirm,
// unsaved edits gone with no close prompt at
// all). This cut adds a real tab layer:
//
//   1. Data layer (this header): an ordered set
//      of document entries (stable id, title,
//      path or untitled, per-document save-point
//      reference mirroring the 116 history view:
//      cursor / saved_cursor / save_valid /
//      save_superseded, dirty derived exactly as
//      History116::dirty() defines it, plus a
//      host revision counter). Opening a path
//      that is already open focuses its tab
//      instead of duplicating it (light path
//      normalisation for the comparison only;
//      the stored path is the caller's).
//      Switching is transactional: the target is
//      validated before the active id moves, the
//      active document is unique by construction
//      (one active_id, 0 only when empty).
//      Capacity is bounded (default 16, valid
//      1..64) and a full tab set refuses a new
//      document by name, state untouched.
//      Same-title documents disambiguate in the
//      display title with the parent directory
//      name (untitled / parentless entries fall
//      back to their id; a still-colliding group
//      gains the id as well).
//   2. Close confirmation state machine: closing
//      a clean document closes it at once (the
//      active neighbour takes over: next tab,
//      else previous, else none). Closing a
//      dirty document only arms a pending
//      confirmation; while it stands, open /
//      switch / close / retitle refuse by name
//      (the dialog is modal) with documents,
//      active id and pending state untouched --
//      only the refusal counter moves. Resolving
//      is save-and-close (host save callback; a
//      named callback refusal or a missing
//      callback keeps the document and the
//      pending confirmation standing),
//      discard-and-close, or cancel. Resolving
//      with nothing pending refuses by name.
//      Syncing a save point that turns the
//      pending document clean (saved elsewhere)
//      clears the now-moot confirmation.
//   3. Session serialization: a strict line
//      format (magic + version, capacity, active
//      id, next id, one escaped line per
//      document) for session restore. Malformed
//      input refuses by name and leaves the
//      parse target untouched. The pending
//      confirmation and the session counters are
//      deliberately not serialized: a restored
//      dirty document comes back open and dirty,
//      never mid-dialog.
//   4. Rendering: a tab bar strip (document
//      label, one tab per document with the
//      disambiguated title, a dirty dot in the
//      theme warning token, a close cross,
//      overflow counted and shown as +N, the
//      unsaved count at the right) and the
//      centred close-confirmation card. Both
//      report click requests through probes; the
//      host performs them, rendering never
//      mutates the tab set. Themed from the 108
//      tokens (Tab / TabSelected / Panel /
//      PanelAlt / BorderStrong / Text /
//      TextSecondary / Warning), no new colour.
//   5. Registration verdict: a tab bar plus a
//      modal confirmation card is chrome /
//      overlay, not a panel -- no dock slot, no
//      View-menu toggle, no visibility state
//      (the toast120 / dragdrop121 / autosave123
//      precedent). It is therefore NOT
//      registered; the app registry stays at 68
//      panels, the View menu / dock seed /
//      settings visibility rows stay 68, the
//      i18n app table stays 114 entries and the
//      palette catalog is unchanged. The only
//      ripple is the authored zh copy below,
//      listed in
//      i18n106::authored_multidoc_zh_copy106 and
//      merged into the CJK atlas by
//      editor_cjk112.h, drawn-zh coverage
//      asserted in test_editor125.
//   6. EditorApp wiring (editor_app.cpp): each
//      tab stashes its own EditorDocument,
//      manifest, project info / root, 116 undo
//      timeline (its command closures capture
//      the stable &document_ member, so swapping
//      document content keeps them valid),
//      selection and interrupted-save flag;
//      switching swaps the stash with the live
//      members transactionally. open_project
//      registers / focuses tabs (a pristine
//      untitled tab is reused for the first
//      project), save / undo / redo / edits sync
//      the active tab's save point from the live
//      history view, and the tab bar reserves a
//      strip above the dockspace.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real tab bar + confirmation card (the
// 111th/115th/117th/118th/123rd cut pattern), it
// is not a captured EditorApp frame. Each
// document has its own save point, but the
// autosave123 crash-recovery file is still ONE
// slot per project root: only the active
// project is tracked / autosaved, an inactive
// dirty tab has no recovery file, and switching
// re-tracks the newly active project (recovery
// check included). Multi-slot recovery is a
// named gap, not claimed. Session restore is
// the data-layer format only; EditorApp does
// not yet persist / restore the tab set across
// restarts. Caller-supplied zh titles outside
// the authored copy125 set are not guaranteed
// atlas glyphs (the same limit the status bar
// already has). A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: an overlay window
// that is not begun every frame sinks behind the
// dock windows in ImGui's display order; the
// tab bar / confirmation card are brought to
// the front explicitly each render instead of
// stealing keyboard focus (the toast120 /
// autosave123 precedent).
#include "imgui_internal.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::multidoc125 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Chrome / overlay, not a panel: no registry
// entry, the app panel count stays 68 (header
// note 5).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount125 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Autosave recovery was one slot per project
// root in this cut (header gap note); the
// 126th cut (editor_session126.h) gives every
// tab its own slot, inactive dirty tabs
// included, so the flag now reads true. The
// 125th cut's historical record stands.
inline constexpr bool kAutosaveMultiSlot = true;

inline constexpr std::size_t kDefaultCapacity125 = 16;
inline constexpr std::size_t kMinCapacity125 = 1;
inline constexpr std::size_t kMaxCapacity125 = 64;
inline constexpr std::size_t kMaxTitleBytes125 = 256;
inline constexpr std::size_t kMaxPathBytes125 = 1024;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Multidoc125:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Save-point reference -------------------------
// Mirrors the 116 history view fields the dirty
// judgement needs. dirty() is History116::dirty()
// verbatim: superseded, or cursor off the saved
// position.
struct SavePointRef125 {
  std::size_t cursor = 0;
  long long saved_cursor = 0;
  bool save_valid = true;
  bool save_superseded = false;
  bool dirty() const {
    return save_superseded ||
           static_cast<long long>(cursor) != saved_cursor;
  }
  bool operator==(const SavePointRef125& other) const {
    return cursor == other.cursor &&
           saved_cursor == other.saved_cursor &&
           save_valid == other.save_valid &&
           save_superseded == other.save_superseded;
  }
};

struct Entry125 {
  std::uint64_t id = 0;
  std::string title;
  // Empty iff untitled. Stored as the caller
  // supplied it; dedup compares the normalised
  // form (normalize_path125).
  std::string path;
  bool untitled = true;
  SavePointRef125 save;
  // Host edit revision (EditorApp document
  // revision at sync time); informational, the
  // dirty judgement never reads it.
  std::uint64_t revision = 0;
  bool dirty() const { return save.dirty(); }
  bool operator==(const Entry125& other) const {
    return id == other.id && title == other.title &&
           path == other.path &&
           untitled == other.untitled &&
           save == other.save &&
           revision == other.revision;
  }
};

struct PendingClose125 {
  bool active = false;
  std::uint64_t doc_id = 0;
};

struct State125 {
  std::vector<Entry125> docs;
  // 0 only when docs is empty; otherwise the id
  // of exactly one entry (unique active).
  std::uint64_t active_id = 0;
  std::uint64_t next_id = 1;
  std::size_t capacity = kDefaultCapacity125;
  PendingClose125 pending;
  std::uint64_t opened_total = 0;
  std::uint64_t focused_total = 0;
  std::uint64_t closed_total = 0;
  std::uint64_t switch_total = 0;
  std::uint64_t confirm_requests = 0;
  std::uint64_t confirm_cancelled = 0;
  std::uint64_t confirm_discarded = 0;
  std::uint64_t confirm_saved = 0;
  std::uint64_t refusals_total = 0;
  std::string last_status = "initial";
  const Entry125* find(std::uint64_t id) const {
    for (const Entry125& entry : docs)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  Entry125* find(std::uint64_t id) {
    for (Entry125& entry : docs)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  const Entry125* active() const {
    return active_id == 0 ? nullptr : find(active_id);
  }
  std::size_t dirty_count() const {
    std::size_t count = 0;
    for (const Entry125& entry : docs)
      if (entry.dirty()) ++count;
    return count;
  }
};

struct Result125 {
  std::string error;
  std::uint64_t doc_id = 0;
  std::uint64_t active_id = 0;
  bool created = false;
  bool focused_existing = false;
  bool switched = false;
  bool closed = false;
  bool needs_confirm = false;
  bool ok() const { return error.empty(); }
};

// ---- Path helpers ---------------------------------
// Comparison-only normalisation: backslashes to
// slashes, duplicate slashes collapsed, leading
// "./" stripped, trailing slash stripped (a lone
// root slash stands). Case is preserved.
inline std::string normalize_path125(
    const std::string& path) {
  std::string out;
  out.reserve(path.size());
  bool last_slash = false;
  for (char ch : path) {
    const char c = ch == '\\' ? '/' : ch;
    if (c == '/') {
      if (last_slash) continue;
      last_slash = true;
    } else {
      last_slash = false;
    }
    out.push_back(c);
  }
  while (out.size() > 2 && out[0] == '.' && out[1] == '/')
    out.erase(0, 2);
  while (out.size() > 1 && out.back() == '/')
    out.pop_back();
  return out;
}

inline std::string basename125(const std::string& path) {
  const std::string norm = normalize_path125(path);
  const std::size_t slash = norm.rfind('/');
  if (slash == std::string::npos) return norm;
  return norm.substr(slash + 1);
}

// Parent directory's basename, "" when the path
// has no parent component worth showing.
inline std::string parent_name125(
    const std::string& path) {
  const std::string norm = normalize_path125(path);
  const std::size_t slash = norm.rfind('/');
  if (slash == std::string::npos || slash == 0)
    return "";
  const std::string parent = norm.substr(0, slash);
  return basename125(parent);
}

// ---- Validation -----------------------------------
inline std::string validate_entry125(
    const Entry125& entry) {
  if (entry.id == 0)
    return detail::err("EntryIdInvalidRefused", "id=0");
  if (entry.title.empty() ||
      entry.title.size() > kMaxTitleBytes125)
    return detail::err(
        "TitleInvalidRefused",
        "id=" + std::to_string(entry.id) +
            " title_bytes=" +
            std::to_string(entry.title.size()));
  if (entry.path.size() > kMaxPathBytes125)
    return detail::err(
        "PathTooLongRefused",
        "id=" + std::to_string(entry.id) +
            " path_bytes=" +
            std::to_string(entry.path.size()));
  if (entry.untitled && !entry.path.empty())
    return detail::err("UntitledWithPathRefused",
                       "id=" + std::to_string(entry.id));
  if (!entry.untitled && entry.path.empty())
    return detail::err("TitledWithoutPathRefused",
                       "id=" + std::to_string(entry.id));
  if (entry.save.saved_cursor < -1)
    return detail::err(
        "SavePointInvalidRefused",
        "id=" + std::to_string(entry.id) +
            " saved_cursor=" +
            std::to_string(entry.save.saved_cursor));
  if (entry.save.save_valid &&
      entry.save.save_superseded)
    return detail::err(
        "SavePointInvalidRefused",
        "id=" + std::to_string(entry.id) +
            " valid_and_superseded=true");
  if (entry.save.save_valid &&
      entry.save.saved_cursor < 0)
    return detail::err(
        "SavePointInvalidRefused",
        "id=" + std::to_string(entry.id) +
            " valid_saved_cursor=" +
            std::to_string(entry.save.saved_cursor));
  return "";
}

inline std::string validate_state125(
    const State125& state) {
  if (state.capacity < kMinCapacity125 ||
      state.capacity > kMaxCapacity125)
    return detail::err(
        "CapacityInvalidRefused",
        "capacity=" + std::to_string(state.capacity));
  if (state.docs.size() > state.capacity)
    return detail::err(
        "CapacityExceededRefused",
        "docs=" + std::to_string(state.docs.size()) +
            " capacity=" +
            std::to_string(state.capacity));
  if (state.next_id == 0)
    return detail::err("NextIdInvalidRefused",
                       "next_id=0");
  for (std::size_t i = 0; i < state.docs.size(); ++i) {
    const Entry125& entry = state.docs[i];
    const std::string valid = validate_entry125(entry);
    if (!valid.empty()) return valid;
    if (entry.id >= state.next_id)
      return detail::err(
          "NextIdInvalidRefused",
          "id=" + std::to_string(entry.id) +
              " next_id=" +
              std::to_string(state.next_id));
    for (std::size_t j = i + 1; j < state.docs.size();
         ++j) {
      const Entry125& other = state.docs[j];
      if (other.id == entry.id)
        return detail::err(
            "DuplicateIdRefused",
            "id=" + std::to_string(entry.id));
      if (!entry.path.empty() && !other.path.empty() &&
          normalize_path125(entry.path) ==
              normalize_path125(other.path))
        return detail::err(
            "DuplicatePathRefused",
            "path=" + normalize_path125(entry.path));
    }
  }
  if (state.docs.empty()) {
    if (state.active_id != 0)
      return detail::err(
          "ActiveInvalidRefused",
          "active_id=" +
              std::to_string(state.active_id) +
              " docs=0");
  } else if (state.find(state.active_id) == nullptr) {
    return detail::err(
        "ActiveInvalidRefused",
        "active_id=" + std::to_string(state.active_id) +
            " docs=" + std::to_string(state.docs.size()));
  }
  if (state.pending.active) {
    const Entry125* pending =
        state.find(state.pending.doc_id);
    if (pending == nullptr)
      return detail::err(
          "PendingInvalidRefused",
          "doc_id=" +
              std::to_string(state.pending.doc_id));
    if (!pending->dirty())
      return detail::err(
          "PendingInvalidRefused",
          "doc_id=" +
              std::to_string(state.pending.doc_id) +
              " dirty=false");
  } else if (state.pending.doc_id != 0) {
    return detail::err(
        "PendingInvalidRefused",
        "inactive_doc_id=" +
            std::to_string(state.pending.doc_id));
  }
  return "";
}

namespace detail {
inline Result125 refuse125(State125* state,
                           const std::string& error) {
  Result125 out;
  out.error = error;
  if (state != nullptr) {
    out.active_id = state->active_id;
    state->refusals_total += 1;
    state->last_status = error;
  }
  return out;
}
inline std::string pending_refusal125(
    const State125& state, const char* what) {
  return err("CloseConfirmPendingRefused",
             std::string(what) + " pending_doc=" +
                 std::to_string(state.pending.doc_id));
}
// Erase one document (already validated, no
// pending on it) and repair the active id: the
// next tab takes over, else the previous, else
// none. Caller counts / statuses.
inline void erase_doc125(State125* state,
                         std::uint64_t id) {
  std::size_t index = state->docs.size();
  for (std::size_t i = 0; i < state->docs.size(); ++i)
    if (state->docs[i].id == id) index = i;
  if (index >= state->docs.size()) return;
  const bool was_active = state->active_id == id;
  state->docs.erase(state->docs.begin() +
                    static_cast<std::ptrdiff_t>(index));
  if (!was_active) return;
  if (state->docs.empty()) {
    state->active_id = 0;
  } else if (index < state->docs.size()) {
    state->active_id = state->docs[index].id;
  } else {
    state->active_id = state->docs.back().id;
  }
}
}  // namespace detail

// ---- Display title --------------------------------
// Base title, disambiguated when another open
// document shares it: "title (parent)" from the
// path's parent directory, "title (#id)" when
// there is no parent to show, and the id joins
// the suffix when title+parent still collide.
inline std::string display_title125(
    const State125& state, std::uint64_t id) {
  const Entry125* entry = state.find(id);
  if (entry == nullptr) return "";
  bool title_clash = false;
  for (const Entry125& other : state.docs)
    if (other.id != id && other.title == entry->title)
      title_clash = true;
  if (!title_clash) return entry->title;
  const std::string parent = parent_name125(entry->path);
  if (parent.empty())
    return entry->title + " (#" +
           std::to_string(entry->id) + ")";
  const std::string suffixed =
      entry->title + " (" + parent + ")";
  for (const Entry125& other : state.docs) {
    if (other.id == id || other.title != entry->title)
      continue;
    if (parent_name125(other.path) == parent)
      return suffixed + " #" + std::to_string(entry->id);
  }
  return suffixed;
}

// ---- Open / create / switch -----------------------
// Open a path-backed document. An already-open
// path (normalised comparison) focuses its tab:
// no duplicate entry, focused_existing set, the
// stored title / path / save point stand. A new
// document becomes active. Empty title derives
// from the path basename. Refusals (null state,
// invalid state, pending confirmation, empty
// path, overlong title / path, full capacity)
// leave documents / active / pending untouched.
inline Result125 open_document125(
    State125* state, const std::string& title,
    const std::string& path) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "open_document125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (state->pending.active)
    return detail::refuse125(
        state, detail::pending_refusal125(*state, "open"));
  if (path.empty())
    return detail::refuse125(
        state, detail::err("PathEmptyRefused",
                           "open_document125"));
  if (path.size() > kMaxPathBytes125)
    return detail::refuse125(
        state, detail::err("PathTooLongRefused",
                           "path_bytes=" +
                               std::to_string(path.size())));
  const std::string norm = normalize_path125(path);
  for (const Entry125& entry : state->docs) {
    if (entry.path.empty() ||
        normalize_path125(entry.path) != norm)
      continue;
    Result125 out;
    out.doc_id = entry.id;
    out.focused_existing = true;
    out.switched = state->active_id != entry.id;
    state->active_id = entry.id;
    state->focused_total += 1;
    if (out.switched) state->switch_total += 1;
    state->last_status =
        "focused:" + std::to_string(entry.id);
    out.active_id = state->active_id;
    return out;
  }
  std::string resolved_title = title;
  if (resolved_title.empty())
    resolved_title = basename125(path);
  if (resolved_title.empty())
    resolved_title = "Untitled";
  if (resolved_title.size() > kMaxTitleBytes125)
    return detail::refuse125(
        state,
        detail::err("TitleInvalidRefused",
                    "title_bytes=" +
                        std::to_string(
                            resolved_title.size())));
  if (state->docs.size() >= state->capacity)
    return detail::refuse125(
        state,
        detail::err("CapacityFullRefused",
                    "docs=" +
                        std::to_string(state->docs.size()) +
                        " capacity=" +
                        std::to_string(state->capacity) +
                        " path=" + norm));
  Entry125 entry;
  entry.id = state->next_id;
  entry.title = resolved_title;
  entry.path = path;
  entry.untitled = false;
  state->next_id += 1;
  state->docs.push_back(entry);
  state->active_id = entry.id;
  state->opened_total += 1;
  state->last_status = "opened:" + std::to_string(entry.id);
  Result125 out;
  out.doc_id = entry.id;
  out.created = true;
  out.switched = true;
  out.active_id = state->active_id;
  return out;
}

// Create an untitled document (never deduplicated:
// every call is a new tab). Empty title becomes
// "Untitled"; the host localises by passing its
// own title.
inline Result125 create_untitled125(
    State125* state, const std::string& title) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "create_untitled125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (state->pending.active)
    return detail::refuse125(
        state,
        detail::pending_refusal125(*state, "create"));
  std::string resolved_title =
      title.empty() ? std::string("Untitled") : title;
  if (resolved_title.size() > kMaxTitleBytes125)
    return detail::refuse125(
        state,
        detail::err("TitleInvalidRefused",
                    "title_bytes=" +
                        std::to_string(
                            resolved_title.size())));
  if (state->docs.size() >= state->capacity)
    return detail::refuse125(
        state,
        detail::err("CapacityFullRefused",
                    "docs=" +
                        std::to_string(state->docs.size()) +
                        " capacity=" +
                        std::to_string(state->capacity) +
                        " untitled=true"));
  Entry125 entry;
  entry.id = state->next_id;
  entry.title = resolved_title;
  entry.path = "";
  entry.untitled = true;
  state->next_id += 1;
  state->docs.push_back(entry);
  state->active_id = entry.id;
  state->opened_total += 1;
  state->last_status =
      "created_untitled:" + std::to_string(entry.id);
  Result125 out;
  out.doc_id = entry.id;
  out.created = true;
  out.switched = true;
  out.active_id = state->active_id;
  return out;
}

// Transactional switch: unknown id and a standing
// close confirmation refuse by name before the
// active id moves; switching to the active
// document is a successful no-op.
inline Result125 switch_document125(State125* state,
                                    std::uint64_t id) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "switch_document125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (state->pending.active)
    return detail::refuse125(
        state,
        detail::pending_refusal125(*state, "switch"));
  if (state->find(id) == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  Result125 out;
  out.doc_id = id;
  out.switched = state->active_id != id;
  state->active_id = id;
  if (out.switched) state->switch_total += 1;
  state->last_status = "switched:" + std::to_string(id);
  out.active_id = state->active_id;
  return out;
}

inline Result125 set_capacity125(State125* state,
                                 std::size_t capacity) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "set_capacity125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (capacity < kMinCapacity125 ||
      capacity > kMaxCapacity125)
    return detail::refuse125(
        state, detail::err("CapacityInvalidRefused",
                           "capacity=" +
                               std::to_string(capacity)));
  if (capacity < state->docs.size())
    return detail::refuse125(
        state,
        detail::err("CapacityBelowOpenRefused",
                    "capacity=" +
                        std::to_string(capacity) +
                        " docs=" +
                        std::to_string(state->docs.size())));
  state->capacity = capacity;
  state->last_status =
      "capacity:" + std::to_string(capacity);
  Result125 out;
  out.active_id = state->active_id;
  return out;
}

// Retitle / repath one document (first project
// open reusing a pristine untitled tab, save-as).
// A path another document already holds refuses
// by name; so does any retitle while a close
// confirmation stands.
inline Result125 retitle125(State125* state,
                            std::uint64_t id,
                            const std::string& title,
                            const std::string& path) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget", "retitle125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (state->pending.active)
    return detail::refuse125(
        state,
        detail::pending_refusal125(*state, "retitle"));
  Entry125* entry = state->find(id);
  if (entry == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  std::string resolved_title = title;
  if (resolved_title.empty() && !path.empty())
    resolved_title = basename125(path);
  if (resolved_title.empty())
    resolved_title = "Untitled";
  if (resolved_title.size() > kMaxTitleBytes125)
    return detail::refuse125(
        state,
        detail::err("TitleInvalidRefused",
                    "title_bytes=" +
                        std::to_string(
                            resolved_title.size())));
  if (path.size() > kMaxPathBytes125)
    return detail::refuse125(
        state, detail::err("PathTooLongRefused",
                           "path_bytes=" +
                               std::to_string(path.size())));
  if (!path.empty()) {
    const std::string norm = normalize_path125(path);
    for (const Entry125& other : state->docs) {
      if (other.id == id || other.path.empty())
        continue;
      if (normalize_path125(other.path) == norm)
        return detail::refuse125(
            state, detail::err("DuplicatePathRefused",
                               "path=" + norm));
    }
  }
  entry->title = resolved_title;
  entry->path = path;
  entry->untitled = path.empty();
  state->last_status = "retitled:" + std::to_string(id);
  Result125 out;
  out.doc_id = id;
  out.active_id = state->active_id;
  return out;
}

// ---- Save-point sync ------------------------------
// Install the host's live save-point view (the
// 116 history view fields) on one document. An
// inconsistent combination refuses by name. When
// the synced document was the pending-close one
// and is now clean, the moot confirmation clears.
inline Result125 sync_save_point125(
    State125* state, std::uint64_t id,
    const SavePointRef125& save,
    std::uint64_t revision) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "sync_save_point125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  Entry125* entry = state->find(id);
  if (entry == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  Entry125 probe = *entry;
  probe.save = save;
  const std::string entry_valid = validate_entry125(probe);
  if (!entry_valid.empty())
    return detail::refuse125(state, entry_valid);
  entry->save = save;
  entry->revision = revision;
  if (state->pending.active &&
      state->pending.doc_id == id && !entry->dirty()) {
    state->pending = PendingClose125();
    state->last_status =
        "pending_cleared_saved:" + std::to_string(id);
  } else {
    state->last_status = "synced:" + std::to_string(id);
  }
  Result125 out;
  out.doc_id = id;
  out.active_id = state->active_id;
  return out;
}

// One edit on a document without a live history
// view (data-layer hosts / tests): cursor and
// revision advance, dirty follows the save point.
inline Result125 note_edit125(State125* state,
                              std::uint64_t id) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget", "note_edit125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  Entry125* entry = state->find(id);
  if (entry == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  entry->save.cursor += 1;
  entry->revision += 1;
  state->last_status = "edited:" + std::to_string(id);
  Result125 out;
  out.doc_id = id;
  out.active_id = state->active_id;
  return out;
}

// Mark one document saved at its current cursor
// (History116::mark_saved mirror). Clears a moot
// pending confirmation on that document.
inline Result125 mark_saved125(State125* state,
                               std::uint64_t id) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "mark_saved125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  Entry125* entry = state->find(id);
  if (entry == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  entry->save.saved_cursor =
      static_cast<long long>(entry->save.cursor);
  entry->save.save_valid = true;
  entry->save.save_superseded = false;
  if (state->pending.active &&
      state->pending.doc_id == id)
    state->pending = PendingClose125();
  state->last_status = "saved:" + std::to_string(id);
  Result125 out;
  out.doc_id = id;
  out.active_id = state->active_id;
  return out;
}

// ---- Close confirmation state machine -------------
enum class CloseAction125 {
  SaveAndClose,
  DiscardAndClose,
  CancelClose,
};

// Request closing one document. Clean closes at
// once (active neighbour takes over); dirty only
// arms the pending confirmation (needs_confirm).
// Unknown id, or any request while a confirmation
// already stands, refuses by name untouched.
inline Result125 request_close125(State125* state,
                                  std::uint64_t id) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "request_close125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (state->pending.active)
    return detail::refuse125(
        state,
        detail::pending_refusal125(*state, "close"));
  const Entry125* entry = state->find(id);
  if (entry == nullptr)
    return detail::refuse125(
        state, detail::err("DocumentUnknownRefused",
                           "id=" + std::to_string(id)));
  Result125 out;
  out.doc_id = id;
  if (entry->dirty()) {
    state->pending.active = true;
    state->pending.doc_id = id;
    state->confirm_requests += 1;
    state->last_status =
        "close_confirm:" + std::to_string(id);
    out.needs_confirm = true;
    out.active_id = state->active_id;
    return out;
  }
  detail::erase_doc125(state, id);
  state->closed_total += 1;
  state->last_status = "closed:" + std::to_string(id);
  out.closed = true;
  out.active_id = state->active_id;
  return out;
}

// Resolve the standing confirmation. Save runs
// the host callback on a copy of the entry; a
// named refusal (or a missing callback) keeps the
// document and the confirmation standing, counted.
// Discard closes unsaved. Cancel keeps the
// document and clears the confirmation. Nothing
// pending refuses by name.
inline Result125 resolve_close125(
    State125* state, CloseAction125 action,
    const std::function<std::string(const Entry125&)>&
        save_callback) {
  if (state == nullptr) {
    Result125 out;
    out.error = detail::err("NullTarget",
                            "resolve_close125");
    return out;
  }
  const std::string valid = validate_state125(*state);
  if (!valid.empty())
    return detail::refuse125(state, valid);
  if (!state->pending.active)
    return detail::refuse125(
        state, detail::err("NoCloseConfirmRefused",
                           "resolve_close125"));
  const std::uint64_t id = state->pending.doc_id;
  Result125 out;
  out.doc_id = id;
  if (action == CloseAction125::CancelClose) {
    state->pending = PendingClose125();
    state->confirm_cancelled += 1;
    state->last_status =
        "close_cancelled:" + std::to_string(id);
    out.active_id = state->active_id;
    return out;
  }
  if (action == CloseAction125::SaveAndClose) {
    if (!save_callback)
      return detail::refuse125(
          state,
          detail::err("SaveCallbackMissingRefused",
                      "doc=" + std::to_string(id)));
    const Entry125* entry = state->find(id);
    const Entry125 copy = *entry;
    const std::string save_error = save_callback(copy);
    if (!save_error.empty())
      return detail::refuse125(
          state,
          detail::err("SaveBeforeCloseFailed",
                      "doc=" + std::to_string(id) + ":" +
                          save_error));
    state->confirm_saved += 1;
  } else {
    state->confirm_discarded += 1;
  }
  state->pending = PendingClose125();
  detail::erase_doc125(state, id);
  state->closed_total += 1;
  state->last_status =
      std::string(action == CloseAction125::SaveAndClose
                      ? "saved_and_closed:"
                      : "discarded_and_closed:") +
      std::to_string(id);
  out.closed = true;
  out.active_id = state->active_id;
  return out;
}

// ---- Session serialization ------------------------
// Strict line format for session restore:
//   shuttleforge_multidoc125 v1
//   capacity <n>
//   active <id>
//   next_id <n>
//   count <n>
//   doc <id> <untitled> <cursor> <saved_cursor>
//       <save_valid> <save_superseded> <revision>
//       <escaped title> <escaped path>
//   end
// Escaping is %XX for %, tab, newline, CR and ~;
// an empty field is a lone ~. Pending state and
// session counters are not serialized (header
// note 3). Parsing is all-or-nothing: any
// malformed line refuses by name and the target
// stands untouched.
namespace detail {
inline std::string escape125(const std::string& text) {
  if (text.empty()) return "~";
  std::string out;
  const char* hex = "0123456789ABCDEF";
  for (unsigned char ch : text) {
    if (ch == '%' || ch == '\t' || ch == '\n' ||
        ch == '\r' || ch == '~' || ch == ' ') {
      out.push_back('%');
      out.push_back(hex[ch >> 4]);
      out.push_back(hex[ch & 0x0f]);
    } else {
      out.push_back(static_cast<char>(ch));
    }
  }
  return out;
}
inline bool unescape125(const std::string& text,
                        std::string* out) {
  if (text == "~") {
    *out = "";
    return true;
  }
  if (text.empty()) return false;
  std::string result;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char ch = text[i];
    if (ch != '%') {
      if (ch == '~' || ch == ' ' || ch == '\t')
        return false;
      result.push_back(ch);
      continue;
    }
    if (i + 2 >= text.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(text[i + 1]);
    const int lo = digit(text[i + 2]);
    if (hi < 0 || lo < 0) return false;
    const int value = hi * 16 + lo;
    if (value != '%' && value != '\t' && value != '\n' &&
        value != '\r' && value != '~' && value != ' ')
      return false;
    result.push_back(static_cast<char>(value));
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines125(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t at = 0;
  while (at < text.size()) {
    const std::size_t nl = text.find('\n', at);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(at));
      break;
    }
    lines.push_back(text.substr(at, nl - at));
    at = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields125(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t at = 0;
  while (at <= line.size()) {
    const std::size_t sp = line.find(' ', at);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(at));
      break;
    }
    fields.push_back(line.substr(at, sp - at));
    at = sp + 1;
  }
  return fields;
}
inline bool parse_u64_125(const std::string& text,
                          std::uint64_t* out) {
  if (text.empty() || text.size() > 19) return false;
  std::uint64_t value = 0;
  for (char ch : text) {
    if (ch < '0' || ch > '9') return false;
    value = value * 10 + static_cast<std::uint64_t>(ch - '0');
  }
  *out = value;
  return true;
}
inline bool parse_i64_125(const std::string& text,
                          long long* out) {
  if (text.empty()) return false;
  if (text[0] != '-') {
    std::uint64_t value = 0;
    if (!parse_u64_125(text, &value) ||
        value > 9223372036854775807ull)
      return false;
    *out = static_cast<long long>(value);
    return true;
  }
  std::uint64_t value = 0;
  if (!parse_u64_125(text.substr(1), &value) ||
      value > 9223372036854775808ull)
    return false;
  *out = value == 9223372036854775808ull
             ? (-9223372036854775807ll - 1)
             : -static_cast<long long>(value);
  return true;
}
inline bool parse_bool125(const std::string& text,
                          bool* out) {
  if (text == "0") {
    *out = false;
    return true;
  }
  if (text == "1") {
    *out = true;
    return true;
  }
  return false;
}
}  // namespace detail

inline std::string serialize125(const State125& state,
                                std::string* out_text) {
  if (out_text == nullptr)
    return detail::err("NullTarget", "serialize125");
  const std::string valid = validate_state125(state);
  if (!valid.empty()) return valid;
  std::string text = "shuttleforge_multidoc125 v1\n";
  text += "capacity " + std::to_string(state.capacity) +
          "\n";
  text += "active " + std::to_string(state.active_id) +
          "\n";
  text += "next_id " + std::to_string(state.next_id) +
          "\n";
  text += "count " + std::to_string(state.docs.size()) +
          "\n";
  for (const Entry125& entry : state.docs) {
    text += "doc " + std::to_string(entry.id);
    text += entry.untitled ? " 1" : " 0";
    text += " " + std::to_string(entry.save.cursor);
    text += " " + std::to_string(entry.save.saved_cursor);
    text += entry.save.save_valid ? " 1" : " 0";
    text += entry.save.save_superseded ? " 1" : " 0";
    text += " " + std::to_string(entry.revision);
    text += " " + detail::escape125(entry.title);
    text += " " + detail::escape125(entry.path);
    text += "\n";
  }
  text += "end\n";
  *out_text = text;
  return "";
}

inline std::string parse125(const std::string& text,
                            State125* out_state) {
  if (out_state == nullptr)
    return detail::err("NullTarget", "parse125");
  const auto refuse = [](const char* name,
                         const std::string& ctx) {
    return detail::err(name, ctx);
  };
  std::vector<std::string> lines =
      detail::split_lines125(text);
  // One trailing newline is the format's own; a
  // blank line anywhere else is malformed.
  if (!lines.empty() && lines.back().empty())
    lines.pop_back();
  if (lines.size() < 6)
    return refuse("SessionTruncatedRefused",
                  "lines=" + std::to_string(lines.size()));
  if (lines[0] != "shuttleforge_multidoc125 v1")
    return refuse("SessionMagicRefused",
                  "line0=" + lines[0].substr(0, 48));
  State125 parsed;
  const auto header_u64 = [&lines, &refuse](
                              std::size_t index,
                              const char* key,
                              std::uint64_t* value)
      -> std::string {
    const std::vector<std::string> fields =
        detail::split_fields125(lines[index]);
    if (fields.size() != 2 || fields[0] != key ||
        !detail::parse_u64_125(fields[1], value))
      return refuse("SessionHeaderRefused",
                    std::string(key) + " line=" +
                        std::to_string(index));
    return "";
  };
  std::uint64_t capacity = 0;
  std::uint64_t count = 0;
  std::string error =
      header_u64(1, "capacity", &capacity);
  if (!error.empty()) return error;
  error = header_u64(2, "active", &parsed.active_id);
  if (!error.empty()) return error;
  error = header_u64(3, "next_id", &parsed.next_id);
  if (!error.empty()) return error;
  error = header_u64(4, "count", &count);
  if (!error.empty()) return error;
  if (capacity > kMaxCapacity125)
    return refuse("SessionHeaderRefused",
                  "capacity=" + std::to_string(capacity));
  parsed.capacity = static_cast<std::size_t>(capacity);
  if (lines.size() != 6 + count)
    return refuse("SessionCountRefused",
                  "count=" + std::to_string(count) +
                      " lines=" +
                      std::to_string(lines.size()));
  if (lines.back() != "end")
    return refuse("SessionEndRefused",
                  "last=" + lines.back().substr(0, 48));
  for (std::uint64_t i = 0; i < count; ++i) {
    const std::string& line =
        lines[static_cast<std::size_t>(5 + i)];
    const std::vector<std::string> fields =
        detail::split_fields125(line);
    if (fields.size() != 10 || fields[0] != "doc")
      return refuse("SessionDocRefused",
                    "line=" + std::to_string(5 + i) +
                        " fields=" +
                        std::to_string(fields.size()));
    Entry125 entry;
    std::uint64_t cursor = 0;
    long long saved_cursor = 0;
    if (!detail::parse_u64_125(fields[1], &entry.id) ||
        !detail::parse_bool125(fields[2],
                               &entry.untitled) ||
        !detail::parse_u64_125(fields[3], &cursor) ||
        !detail::parse_i64_125(fields[4], &saved_cursor) ||
        !detail::parse_bool125(fields[5],
                               &entry.save.save_valid) ||
        !detail::parse_bool125(
            fields[6], &entry.save.save_superseded) ||
        !detail::parse_u64_125(fields[7],
                               &entry.revision) ||
        !detail::unescape125(fields[8], &entry.title) ||
        !detail::unescape125(fields[9], &entry.path))
      return refuse("SessionDocRefused",
                    "line=" + std::to_string(5 + i));
    entry.save.cursor = static_cast<std::size_t>(cursor);
    entry.save.saved_cursor = saved_cursor;
    parsed.docs.push_back(entry);
  }
  const std::string valid = validate_state125(parsed);
  if (!valid.empty())
    return refuse("SessionInvalidRefused", valid);
  parsed.last_status = "session_restored";
  *out_state = std::move(parsed);
  return "";
}

// ---- Bilingual copy -------------------------------
// Authored zh below is listed in
// i18n106::authored_multidoc_zh_copy106 and merged
// into the CJK atlas by editor_cjk112.h; keep the
// two lists in lockstep (test_editor125 asserts
// coverage and size).
struct Copy125 {
  std::string documents_label = "Documents";
  std::string untitled = "Untitled";
  std::string close_title = "Close document?";
  // Appended to the display title.
  std::string close_detail_suffix =
      " has unsaved changes.";
  std::string dirty_label = "Unsaved";
  std::string save_and_close = "Save and close";
  std::string discard = "Discard changes";
  std::string cancel = "Cancel";
  std::string close_detail(
      const std::string& display_title) const {
    return display_title + close_detail_suffix;
  }
  std::string action_label(CloseAction125 action) const {
    switch (action) {
      case CloseAction125::SaveAndClose:
        return save_and_close;
      case CloseAction125::DiscardAndClose:
        return discard;
      case CloseAction125::CancelClose:
        return cancel;
    }
    return cancel;
  }
};

inline Copy125 copy125(i18n106::Language language) {
  Copy125 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.documents_label = "文档";
  copy.untitled = "未命名";
  copy.close_title = "关闭文档？";
  copy.close_detail_suffix = "有未保存的修改。";
  copy.dirty_label = "未保存";
  copy.save_and_close = "保存并关闭";
  copy.discard = "放弃修改";
  copy.cancel = "取消";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy125() {
  const Copy125 copy = copy125(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.documents_label);
  out.push_back(copy.untitled);
  out.push_back(copy.close_title);
  out.push_back(copy.close_detail_suffix);
  out.push_back(copy.dirty_label);
  out.push_back(copy.save_and_close);
  out.push_back(copy.discard);
  out.push_back(copy.cancel);
  return out;
}

inline std::string describe125(
    const State125& state,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  return "Multidoc125 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true"
         " docs=" +
         std::to_string(state.docs.size()) +
         " active=" + std::to_string(state.active_id) +
         " dirty_docs=" +
         std::to_string(state.dirty_count()) +
         " capacity=" + std::to_string(state.capacity) +
         " pending=" +
         std::string(state.pending.active
                         ? std::to_string(
                               state.pending.doc_id)
                         : "none") +
         " opened=" + std::to_string(state.opened_total) +
         " focused=" +
         std::to_string(state.focused_total) +
         " closed=" + std::to_string(state.closed_total) +
         " switches=" +
         std::to_string(state.switch_total) +
         " confirm_requests=" +
         std::to_string(state.confirm_requests) +
         " confirm_saved=" +
         std::to_string(state.confirm_saved) +
         " confirm_discarded=" +
         std::to_string(state.confirm_discarded) +
         " confirm_cancelled=" +
         std::to_string(state.confirm_cancelled) +
         " refusals=" +
         std::to_string(state.refusals_total) +
         " autosave_multi_slot=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Tab bar rendering ----------------------------
inline constexpr float kTabBarHeight125 = 34.0f;
inline constexpr float kTabMinWidth125 = 120.0f;
inline constexpr float kTabMaxWidth125 = 240.0f;

struct TabRect125 {
  std::uint64_t id = 0;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  float close_x0 = 0.0f;
  float close_y0 = 0.0f;
  float close_x1 = 0.0f;
  float close_y1 = 0.0f;
  bool active = false;
  bool dirty = false;
  bool dirty_dot_drawn = false;
  std::string display_title;
};

struct TabBarProbe125 {
  std::string error;
  bool drawn = false;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  std::vector<TabRect125> tabs;
  std::size_t overflow_count = 0;
  std::size_t dirty_drawn = 0;
  std::string documents_label;
  std::string unsaved_label;
  // Click requests for the host to perform via
  // switch_document125 / request_close125 (the
  // EditorApp wrappers); rendering never mutates.
  // A close click wins over the tab click.
  std::uint64_t clicked_tab_id = 0;
  std::uint64_t clicked_close_id = 0;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline ImVec4 token_color125(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
inline ImGuiWindowFlags overlay_flags125() {
  return ImGuiWindowFlags_NoTitleBar |
         ImGuiWindowFlags_NoResize |
         ImGuiWindowFlags_NoMove |
         ImGuiWindowFlags_NoScrollbar |
         ImGuiWindowFlags_NoSavedSettings |
         ImGuiWindowFlags_NoFocusOnAppearing |
         ImGuiWindowFlags_NoNav |
         ImGuiWindowFlags_NoBackground;
}
inline void begin_idle125(const char* name) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x - 32.0f, display.y - 32.0f),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                           ImGuiCond_Always);
  ImGui::Begin(name, nullptr,
               overlay_flags125() |
                   ImGuiWindowFlags_NoInputs);
  ImGui::End();
}
}  // namespace detail

// Draw the tab bar strip at `top_y` (the host
// reserves kTabBarHeight125 above the dockspace;
// EditorApp passes the menu-bar height). Tabs
// that do not fit are counted as overflow and
// shown as +N; only drawn tabs report clicks.
inline std::string render_tab_bar125(
    const State125& state, const theme108::Theme& theme,
    i18n106::Language language, float top_y,
    TabBarProbe125* probe) {
  TabBarProbe125 local;
  TabBarProbe125& out = probe != nullptr ? *probe : local;
  out = TabBarProbe125();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_tab_bar125");
    return out.error;
  }
  out.error = validate_state125(state);
  if (!out.error.empty()) {
    detail::begin_idle125("###multidoc_tabbar125");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    detail::begin_idle125("###multidoc_tabbar125");
    return out.error;
  }
  const Copy125 copy = copy125(language);
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float bar_y = std::max(0.0f, top_y);
  out.x0 = 0.0f;
  out.y0 = bar_y;
  out.x1 = display.x;
  out.y1 = bar_y + kTabBarHeight125;
  out.documents_label = copy.documents_label;
  if (state.dirty_count() > 0)
    out.unsaved_label =
        copy.dirty_label + ": " +
        std::to_string(state.dirty_count());

  const ImVec4 bar_bg = detail::token_color125(
      theme, theme108::Token::Panel, theme108::gray(20));
  const ImVec4 tab_bg = detail::token_color125(
      theme, theme108::Token::Tab, theme108::gray(28));
  const ImVec4 tab_active_bg = detail::token_color125(
      theme, theme108::Token::TabSelected,
      theme108::gray(46));
  const ImVec4 edge = detail::token_color125(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color125(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color125(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color125(
      theme, theme108::Token::Warning,
      theme108::gray(184));

  ImGui::SetNextWindowPos(ImVec2(0.0f, bar_y),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x, kTabBarHeight125),
      ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_Border,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,
                      0.0f);
  if (ImGui::Begin("###multidoc_tabbar125", nullptr,
                   detail::overlay_flags125())) {
    if (ImGuiWindow* window = ImGui::FindWindowByName(
            "###multidoc_tabbar125");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        ImVec2(0.0f, bar_y),
        ImVec2(display.x, bar_y + kTabBarHeight125),
        ImGui::ColorConvertFloat4ToU32(bar_bg));
    draw->AddLine(
        ImVec2(0.0f, bar_y + kTabBarHeight125 - 1.0f),
        ImVec2(display.x, bar_y + kTabBarHeight125 - 1.0f),
        ImGui::ColorConvertFloat4ToU32(edge));
    const float line = ImGui::GetTextLineHeight();
    const float text_y =
        bar_y + (kTabBarHeight125 - line) * 0.5f;
    float cursor_x = 12.0f;
    ImGui::SetCursorScreenPos(ImVec2(cursor_x, text_y));
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::Text("%s", copy.documents_label.c_str());
    ImGui::PopStyleColor();
    cursor_x +=
        ImGui::CalcTextSize(copy.documents_label.c_str()).x +
        16.0f;
    const float unsaved_width =
        out.unsaved_label.empty()
            ? 0.0f
            : ImGui::CalcTextSize(
                  out.unsaved_label.c_str())
                      .x +
                  24.0f;
    const float tabs_right =
        display.x - 12.0f - unsaved_width;
    for (const Entry125& entry : state.docs) {
      const std::string title =
          display_title125(state, entry.id);
      const float wanted =
          ImGui::CalcTextSize(title.c_str()).x + 58.0f;
      const float width =
          std::clamp(wanted, kTabMinWidth125,
                     kTabMaxWidth125);
      if (cursor_x + width > tabs_right &&
          !out.tabs.empty()) {
        out.overflow_count += 1;
        continue;
      }
      TabRect125 rect;
      rect.id = entry.id;
      rect.x0 = cursor_x;
      rect.y0 = bar_y + 4.0f;
      rect.x1 = cursor_x + width;
      rect.y1 = bar_y + kTabBarHeight125 - 4.0f;
      rect.active = entry.id == state.active_id;
      rect.dirty = entry.dirty();
      rect.display_title = title;
      const float close_size = 16.0f;
      rect.close_x1 = rect.x1 - 6.0f;
      rect.close_x0 = rect.close_x1 - close_size;
      rect.close_y0 =
          bar_y + (kTabBarHeight125 - close_size) * 0.5f;
      rect.close_y1 = rect.close_y0 + close_size;
      draw->AddRectFilled(
          ImVec2(rect.x0, rect.y0),
          ImVec2(rect.x1, rect.y1),
          ImGui::ColorConvertFloat4ToU32(
              rect.active ? tab_active_bg : tab_bg),
          4.0f);
      draw->AddRect(ImVec2(rect.x0, rect.y0),
                    ImVec2(rect.x1, rect.y1),
                    ImGui::ColorConvertFloat4ToU32(edge),
                    4.0f);
      float title_x = rect.x0 + 10.0f;
      if (rect.dirty) {
        const float dot_cx = rect.x0 + 12.0f;
        const float dot_cy = bar_y + kTabBarHeight125 * 0.5f;
        draw->AddCircleFilled(
            ImVec2(dot_cx, dot_cy), 4.0f,
            ImGui::ColorConvertFloat4ToU32(warning));
        rect.dirty_dot_drawn = true;
        out.dirty_drawn += 1;
        title_x += 14.0f;
      }
      draw->PushClipRect(
          ImVec2(title_x, rect.y0),
          ImVec2(rect.close_x0 - 4.0f, rect.y1), true);
      draw->AddText(
          ImVec2(title_x, text_y),
          ImGui::ColorConvertFloat4ToU32(
              rect.active ? text_color : secondary),
          title.c_str());
      draw->PopClipRect();
      const float cx =
          (rect.close_x0 + rect.close_x1) * 0.5f;
      const float cy =
          (rect.close_y0 + rect.close_y1) * 0.5f;
      const ImU32 cross =
          ImGui::ColorConvertFloat4ToU32(secondary);
      draw->AddLine(ImVec2(cx - 4.0f, cy - 4.0f),
                    ImVec2(cx + 4.0f, cy + 4.0f), cross,
                    1.5f);
      draw->AddLine(ImVec2(cx - 4.0f, cy + 4.0f),
                    ImVec2(cx + 4.0f, cy - 4.0f), cross,
                    1.5f);
      ImGui::SetCursorScreenPos(ImVec2(rect.x0, rect.y0));
      const std::string tab_button_id =
          "##multidoc_tab125_" + std::to_string(entry.id);
      // The tab hit area stops before the close
      // cross so the two InvisibleButtons never
      // overlap (ImGui hover would otherwise go
      // to the tab and swallow the close click).
      if (ImGui::InvisibleButton(
              tab_button_id.c_str(),
              ImVec2(rect.close_x0 - rect.x0,
                     rect.y1 - rect.y0)))
        out.clicked_tab_id = entry.id;
      ImGui::SetCursorScreenPos(
          ImVec2(rect.close_x0, rect.close_y0));
      const std::string close_button_id =
          "##multidoc_close125_" +
          std::to_string(entry.id);
      if (ImGui::InvisibleButton(
              close_button_id.c_str(),
              ImVec2(close_size, close_size))) {
        out.clicked_close_id = entry.id;
        if (out.clicked_tab_id == entry.id)
          out.clicked_tab_id = 0;
      }
      out.tabs.push_back(rect);
      cursor_x = rect.x1 + 6.0f;
    }
    if (out.overflow_count > 0) {
      const std::string more =
          "+" + std::to_string(out.overflow_count);
      ImGui::SetCursorScreenPos(ImVec2(cursor_x, text_y));
      ImGui::PushStyleColor(ImGuiCol_Text, secondary);
      ImGui::Text("%s", more.c_str());
      ImGui::PopStyleColor();
    }
    if (!out.unsaved_label.empty()) {
      const float label_width =
          ImGui::CalcTextSize(out.unsaved_label.c_str()).x;
      ImGui::SetCursorScreenPos(
          ImVec2(display.x - 12.0f - label_width, text_y));
      ImGui::PushStyleColor(ImGuiCol_Text, warning);
      ImGui::Text("%s", out.unsaved_label.c_str());
      ImGui::PopStyleColor();
    }
    out.drawn = true;
  }
  ImGui::End();
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(2);
  return "";
}

// ---- Close-confirmation card ----------------------
struct ConfirmProbe125 {
  std::string error;
  bool drawn = false;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  float save_x0 = 0.0f;
  float save_y0 = 0.0f;
  float save_x1 = 0.0f;
  float save_y1 = 0.0f;
  float discard_x0 = 0.0f;
  float discard_y0 = 0.0f;
  float discard_x1 = 0.0f;
  float discard_y1 = 0.0f;
  float cancel_x0 = 0.0f;
  float cancel_y0 = 0.0f;
  float cancel_x1 = 0.0f;
  float cancel_y1 = 0.0f;
  std::uint64_t doc_id = 0;
  std::string title;
  std::string detail;
  // Click request for the host to perform via
  // resolve_close125; rendering never mutates.
  bool clicked = false;
  CloseAction125 clicked_action =
      CloseAction125::CancelClose;
  bool ok() const { return error.empty(); }
};

inline constexpr float kConfirmCardWidth125 = 520.0f;

// Draw the centred confirmation card inside an
// already-begun frame. No pending confirmation
// draws no card and is not an error, but still
// Begins the idle window (display-order guard).
inline std::string render_close_confirm125(
    const State125& state, const theme108::Theme& theme,
    i18n106::Language language,
    ConfirmProbe125* probe) {
  ConfirmProbe125 local;
  ConfirmProbe125& out = probe != nullptr ? *probe : local;
  out = ConfirmProbe125();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_close_confirm125");
    return out.error;
  }
  out.error = validate_state125(state);
  if (!out.error.empty()) {
    detail::begin_idle125("###multidoc_confirm125");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    detail::begin_idle125("###multidoc_confirm125");
    return out.error;
  }
  if (!state.pending.active) {
    detail::begin_idle125("###multidoc_confirm125");
    return "";
  }
  const Copy125 copy = copy125(language);
  const Entry125* entry = state.find(state.pending.doc_id);
  out.doc_id = entry->id;
  out.title = copy.close_title;
  out.detail =
      copy.close_detail(display_title125(state, entry->id));
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float width =
      std::min(kConfirmCardWidth125,
               std::max(280.0f, display.x - 32.0f));
  const float line = ImGui::GetTextLineHeight();
  const float text_width = width - 32.0f;
  const ImVec2 detail_size = ImGui::CalcTextSize(
      out.detail.c_str(), nullptr, false, text_width);
  float height = 16.0f + line;
  height += 6.0f + detail_size.y;
  height += 6.0f + line + 8.0f;
  height += 10.0f + ImGui::GetFrameHeight();
  height += 16.0f;
  const float x = (display.x - width) * 0.5f;
  const float y = (display.y - height) * 0.5f;
  out.x0 = x;
  out.y0 = y;
  out.x1 = x + width;
  out.y1 = y + height;

  const ImVec4 card_bg = detail::token_color125(
      theme, theme108::Token::PanelAlt,
      theme108::gray(28));
  const ImVec4 card_edge = detail::token_color125(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color125(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color125(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color125(
      theme, theme108::Token::Warning,
      theme108::gray(184));

  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, height),
                           ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_Border,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,
                      0.0f);
  if (ImGui::Begin("###multidoc_confirm125", nullptr,
                   detail::overlay_flags125())) {
    if (ImGuiWindow* window = ImGui::FindWindowByName(
            "###multidoc_confirm125");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(x, y),
                        ImVec2(x + width, y + height),
                        ImGui::ColorConvertFloat4ToU32(
                            card_bg),
                        6.0f);
    draw->AddRect(ImVec2(x, y),
                  ImVec2(x + width, y + height),
                  ImGui::ColorConvertFloat4ToU32(card_edge),
                  6.0f);
    draw->AddRectFilled(ImVec2(x, y),
                        ImVec2(x + 4.0f, y + height),
                        ImGui::ColorConvertFloat4ToU32(
                            warning),
                        2.0f);
    float cursor_y = y + 16.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, text_color);
    ImGui::Text("%s", out.title.c_str());
    ImGui::PopStyleColor();
    cursor_y += line + 6.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::PushTextWrapPos(x + width - 16.0f);
    ImGui::TextWrapped("%s", out.detail.c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    cursor_y += detail_size.y + 6.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, warning);
    ImGui::Text("%s", copy.dirty_label.c_str());
    ImGui::PopStyleColor();
    cursor_y += line + 18.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    const CloseAction125 actions[3] = {
        CloseAction125::SaveAndClose,
        CloseAction125::DiscardAndClose,
        CloseAction125::CancelClose};
    for (int i = 0; i < 3; ++i) {
      if (i > 0) ImGui::SameLine();
      if (ImGui::Button(
              copy.action_label(actions[i]).c_str())) {
        out.clicked = true;
        out.clicked_action = actions[i];
      }
      const ImVec2 min = ImGui::GetItemRectMin();
      const ImVec2 max = ImGui::GetItemRectMax();
      if (actions[i] == CloseAction125::SaveAndClose) {
        out.save_x0 = min.x;
        out.save_y0 = min.y;
        out.save_x1 = max.x;
        out.save_y1 = max.y;
      } else if (actions[i] ==
                 CloseAction125::DiscardAndClose) {
        out.discard_x0 = min.x;
        out.discard_y0 = min.y;
        out.discard_x1 = max.x;
        out.discard_y1 = max.y;
      } else {
        out.cancel_x0 = min.x;
        out.cancel_y0 = min.y;
        out.cancel_x1 = max.x;
        out.cancel_y1 = max.y;
      }
    }
    out.drawn = true;
  }
  ImGui::End();
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(2);
  return "";
}

// ---- Whole-window evidence frame ------------------
// One whole-editor-window frame inside an
// already-begun ImGui frame, mirroring the editor
// chrome for evidence; it is not EditorApp::frame
// (which needs an RHI device). Menu bar, then the
// real tab bar strip, panels / viewport below it,
// status bar, and the real confirmation card
// last -- the order EditorApp::frame uses. Real
// window / real click / GPU NOT_VERIFIED.
struct WholeWindowProbe125 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  TabBarProbe125 tab_bar;
  ConfirmProbe125 confirm;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window125(
    const State125& state,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme,
    WholeWindowProbe125* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe125 local;
  WholeWindowProbe125& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe125();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window125");
    return out.error;
  }
  if (!copy.ok()) {
    out.error = copy.error;
    return out.error;
  }
  const std::string valid =
      settings110::validate_settings110(settings, registry);
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const window75::ViewMenu view_menu =
      window75::build_view_menu(registry,
                                settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry,
                                settings.visibility);
  if (!seed.ok()) {
    out.error = seed.error;
    return out.error;
  }
  out.dock_seed_entries = seed.entries.size();

  const Copy125 doc_copy = copy125(settings.language.current);
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  if (ImGui::BeginMainMenuBar()) {
    for (const char* key : recent118::kEvidenceMenuKeys118) {
      const std::string label = copy.label(key);
      const bool open = ImGui::BeginMenu(label.c_str());
      ++out.menu_labels;
      if (open) {
        ImGui::MenuItem("Panels", nullptr, false, false);
        ImGui::EndMenu();
      }
    }
    ImGui::Separator();
    ImGui::Text("Panels (%zu)", out.view_menu_items);
    ImGui::EndMainMenuBar();
  }
  const float menu_height = ImGui::GetFrameHeight();
  std::string error = render_tab_bar125(
      state, theme, settings.language.current,
      menu_height, &out.tab_bar);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  const float body_top = menu_height + kTabBarHeight125;
  const float left_width = 320.0f;
  const float status_height = 24.0f;
  const float body_height =
      display.y - body_top - status_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, body_top),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels125", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe125(state, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, body_top),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport125", nullptr,
                   panel_flags)) {
    const Entry125* active = state.active();
    if (active != nullptr) {
      ImGui::TextWrapped(
          "%s",
          display_title125(state, active->id).c_str());
      ImGui::TextWrapped(
          "%s", active->untitled
                    ? doc_copy.untitled.c_str()
                    : active->path.c_str());
      ImGui::TextWrapped(
          "%s", active->dirty()
                    ? doc_copy.dirty_label.c_str()
                    : doc_copy.documents_label.c_str());
    }
    ImGui::TextWrapped("%s",
                       describe125(state, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(
      ImVec2(0.0f, display.y - status_height),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, status_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags status_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse |
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar###status125", nullptr,
                   status_flags)) {
    ImGui::Text("Documents: %zu | Dirty: %zu | Theme: %s",
                state.docs.size(), state.dirty_count(),
                theme.name.c_str());
  }
  ImGui::End();

  error = render_close_confirm125(
      state, theme, settings.language.current,
      &out.confirm);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::multidoc125
