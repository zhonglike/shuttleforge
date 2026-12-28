#pragma once

// Shuttleforge editor, 126th cut B group
// (2026-12-27): multi-document autosave slots +
// session persistence across restarts. The 125th
// cut named two gaps: the autosave123 recovery
// file was ONE slot per project root with only
// the active project tracked (an inactive dirty
// tab had no recovery file), and the tab set was
// not persisted across restarts (the 125 session
// format was data-layer only). This cut closes
// both:
//
//   1. Per-tab recovery slots (Manager126): one
//      slot per open document, each with its own
//      autosave123 scheduler state (dirty sample,
//      interval anchor, refusal backoff, prompt)
//      and its own recovery file -- a project tab
//      keeps the 123rd cut's file in its project
//      root (shuttleforge_autosave123.recovery,
//      so a pre-126 recovery file is still found),
//      an untitled tab gets
//      shuttleforge_untitled126-<slot_key>.recovery
//      in the session directory. The frame tick
//      observes EVERY tab (active from the live
//      history view, inactive from its stash), so
//      an inactive dirty tab autosaves on the
//      same interval rules as the active one.
//      Slot identity is transactional: ensuring a
//      slot whose kind / root / key disagrees with
//      the standing slot refuses by name with the
//      manager untouched; removing a slot with an
//      undecided prompt refuses by name.
//   2. Multi-slot recovery prompt queue: several
//      slots may hold an undecided prompt at once
//      (session restore finds them together). The
//      queue head renders as the centred card
//      (queue position + document title + the
//      123rd cut's comparison detail and three
//      actions); recover / discard resolve the
//      head transactionally through the host
//      callback (a named refusal keeps the prompt
//      standing and counted), later defers the
//      head to the back of the queue so the next
//      slot can be decided. Illegal action / no
//      prompt / null callback refuse by name with
//      the manager byte-identical. A slot with an
//      undecided prompt never autosaves over its
//      recovery file (the 123rd cut's rule, now
//      per slot).
//   3. Session ini persistence: the sixth
//      versioned sibling
//      shuttleforge_editor_session.v1.ini in the
//      same opt-in directory as the layout /
//      theme / settings / recent inis, under the
//      same four startup states (Disabled /
//      SeedDefault / LoadExisting / RefusedNamed;
//      a malformed file is a named refusal,
//      preserved byte-identical, never seeded
//      over, and no write ever lands on it). The
//      strict line format carries the tab list
//      (id / title / path or untitled / save
//      point / revision), the active tab, the
//      capacity and next id, a session generation
//      token, and per tab an honest content
//      reference: a project tab references its
//      project path, a dirty untitled tab
//      references its recovery slot file (its
//      content lives there, not in the session
//      file), and a dirty untitled tab whose
//      content was never autosaved references
//      "none" -- the session never claims content
//      it does not hold. A clean untitled tab
//      with a recovery reference is inconsistent
//      and refuses. Pending close-confirmation
//      state is not serialized (the 125th cut's
//      rule): a restored dirty document comes
//      back open, never mid-dialog. Writes happen
//      on tab-set changes and at clean shutdown,
//      only for a clean seed/load startup, and
//      the prepared text is re-parsed and
//      re-serialized before it may land.
//   4. Restore plan: each restored tab is
//      classified honestly (project clean /
//      project dirty -- recovery checked in its
//      root / untitled clean / untitled dirty
//      with recovery reference / untitled dirty
//      with no reference, whose edits are named
//      as not recovered, never silently dropped).
//      EditorApp reopens project tabs from disk,
//      recreates untitled tabs fresh, checks
//      every slot's recovery file and queues the
//      prompts; a project that no longer opens
//      is a named per-tab refusal, counted, the
//      other tabs still restore.
//   5. Registration verdict: behaviour plus a
//      transient prompt overlay, not a panel
//      (the toast120 / autosave123 / multidoc125
//      precedent) -- no dock slot, no View-menu
//      toggle, no visibility state. The app
//      registry stays at 68 panels, the View
//      menu / dock seed / settings visibility
//      rows stay 68, the i18n app table stays
//      114 entries and the palette catalog is
//      unchanged. The only ripple is the
//      authored zh copy below, listed in
//      i18n106::authored_session_zh_copy106 and
//      merged into the CJK atlas by
//      editor_cjk112.h, drawn-zh coverage
//      asserted in test_editor126 (the 125th
//      cut's atlas count assertion is updated
//      with a note; its historical record
//      stands).
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real tab bar + prompt-queue card + toast
// stack, it is not a captured EditorApp frame.
// The real crash flow -- kill a real editor
// process mid-edit with several dirty tabs,
// relaunch, restore the session and decide
// every prompt -- is NOT_VERIFIED in a real
// process; what is verified is the data layer,
// the strict formats, the queue transactions
// and the EditorApp entry points by syntax
// check. Untitled recovery slots and the
// session file need the opt-in session
// directory (the real-window host enables it);
// with persistence disabled an untitled slot
// has no file path and its autosave write
// refuses by name instead of inventing a
// location. One recovery generation per tab
// (no rotating generations). Undo timelines
// are not persisted: a restored tab starts a
// fresh timeline over its saved scene / fresh
// untitled document, and its dirty edits come
// back only through the recovery prompt.
// Caller-supplied zh titles outside the
// authored copy126 set are not guaranteed
// atlas glyphs. Fixture names in
// tests/evidence are neutral placeholders and
// no owner physical location is printed. A3 is
// not authorised (a3_online_authorized=false);
// no claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path; only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront: same display-order
// guard as the toast120 / autosave123 overlays.
#include "imgui_internal.h"
#include "weftforge/editor/editor_autosave123.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_multidoc125.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_toast120.h"

namespace wf::editor::session126 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kRealCrashRecoveryVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Behaviour + overlay, not a panel: no registry
// entry, the app panel count stays 68 (header
// note 5).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount126 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// The 125th cut's named gaps, closed here.
inline constexpr bool kAutosaveMultiSlot126 = true;
inline constexpr bool kSessionPersisted126 = true;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Session126:") + name + ":" + ctx;
}
}  // namespace detail

// ---- Slot identity --------------------------------
// A slot key / generation token: 1..64 chars of
// [A-Za-z0-9_-], so it is safe inside a file
// name and a session line without escaping.
inline bool valid_token126(const std::string& token) {
  if (token.empty() || token.size() > 64) return false;
  for (char ch : token) {
    const bool ok = (ch >= 'a' && ch <= 'z') ||
                    (ch >= 'A' && ch <= 'Z') ||
                    (ch >= '0' && ch <= '9') || ch == '-' ||
                    ch == '_';
    if (!ok) return false;
  }
  return true;
}

inline std::string untitled_filename126(
    const std::string& slot_key) {
  return "shuttleforge_untitled126-" + slot_key +
         ".recovery";
}

enum class SlotKind126 { Project, Untitled };

inline const char* slot_kind_name126(SlotKind126 kind) {
  return kind == SlotKind126::Project ? "project"
                                      : "untitled";
}

struct Path126 {
  std::string error;  // "" when usable; empty path
                      // with no error means "no file
                      // location" (untitled slot
                      // without a session directory)
  std::string path;
  bool ok() const { return error.empty(); }
  bool has_path() const { return ok() && !path.empty(); }
};

// The recovery file for one slot. A project slot
// keeps the 123rd cut's file in the project
// root. An untitled slot lives in the session
// directory under its slot key; with no session
// directory it has no path (the write then
// refuses by name, header gap note).
inline Path126 slot_file_path126(
    SlotKind126 kind, const std::string& project_root,
    const std::string& slot_key,
    const std::string& session_dir) {
  Path126 out;
  if (kind == SlotKind126::Project) {
    if (!slot_key.empty()) {
      out.error = detail::err(
          "SlotKeyRefused", "project_slot_key=" + slot_key);
      return out;
    }
    const autosave123::RecoveryPath123 path =
        autosave123::recovery_path123(project_root);
    if (!path.ok()) {
      out.error = path.error;
      return out;
    }
    out.path = path.path;
    return out;
  }
  if (!project_root.empty()) {
    out.error = detail::err("SlotRootRefused",
                            "untitled_root=" + project_root);
    return out;
  }
  if (!valid_token126(slot_key)) {
    out.error = detail::err("SlotKeyRefused",
                            "slot_key=" + slot_key);
    return out;
  }
  if (session_dir.empty()) return out;  // no location
  const std::string folded_directory =
      dispatch93::fold_ini_directory(session_dir);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("SessionDirRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + untitled_filename126(slot_key);
  return out;
}

// ---- Per-tab slot + manager -----------------------
struct Slot126 {
  std::uint64_t doc_id = 0;
  SlotKind126 kind = SlotKind126::Untitled;
  std::string title;
  std::string project_root;  // project slots only
  std::string slot_key;      // untitled slots only
  // Recovery file path; "" only for an untitled
  // slot without a session directory.
  std::string file_path;
  // The 123rd cut's scheduler + prompt state,
  // one per tab. tracking is always true for a
  // live slot; config mirrors the manager's.
  autosave123::State123 sched;
  // The undecided prompt's record (payload the
  // recover action re-adopts); has_pending iff
  // sched.prompt.active.
  autosave123::RecoveryRecord123 pending;
  bool has_pending = false;
  // The recovery file was already checked this
  // session (open / restore); switching back to
  // the tab never re-prompts for a file this
  // session wrote or already decided on.
  bool checked_recovery = false;
  // Content hash of the last autosave this slot
  // wrote ("" = none this session).
  std::string last_hash;
  bool operator==(const Slot126& other) const {
    return doc_id == other.doc_id && kind == other.kind &&
           title == other.title &&
           project_root == other.project_root &&
           slot_key == other.slot_key &&
           file_path == other.file_path &&
           sched == other.sched && pending == other.pending &&
           has_pending == other.has_pending &&
           checked_recovery == other.checked_recovery &&
           last_hash == other.last_hash;
  }
};

struct Manager126 {
  autosave123::Config123 config;
  std::vector<Slot126> slots;
  // Doc ids with an undecided prompt, head
  // first. Exactly the prompt-active slots, each
  // once (validate_manager126).
  std::vector<std::uint64_t> prompt_queue;
  // Session generation token (untitled slot keys
  // derive from it); "" until the host seeds it.
  std::string generation;
  std::uint64_t refusals_total = 0;
  std::string last_status = "initial";
  const Slot126* find(std::uint64_t doc_id) const {
    for (const Slot126& slot : slots)
      if (slot.doc_id == doc_id) return &slot;
    return nullptr;
  }
  Slot126* find(std::uint64_t doc_id) {
    for (Slot126& slot : slots)
      if (slot.doc_id == doc_id) return &slot;
    return nullptr;
  }
  std::size_t prompt_count() const {
    return prompt_queue.size();
  }
  const Slot126* prompt_head() const {
    if (prompt_queue.empty()) return nullptr;
    return find(prompt_queue.front());
  }
  bool any_dirty() const {
    for (const Slot126& slot : slots)
      if (slot.sched.dirty()) return true;
    return false;
  }
  std::size_t autosaves_written() const {
    std::size_t total = 0;
    for (const Slot126& slot : slots)
      total += slot.sched.autosaves_written;
    return total;
  }
  std::size_t autosave_refusals() const {
    std::size_t total = 0;
    for (const Slot126& slot : slots)
      total += slot.sched.autosave_refusals;
    return total;
  }
  bool operator==(const Manager126& other) const {
    return config == other.config && slots == other.slots &&
           prompt_queue == other.prompt_queue &&
           generation == other.generation &&
           refusals_total == other.refusals_total &&
           last_status == other.last_status;
  }
};

inline std::string validate_slot126(const Slot126& slot,
                                    const Manager126& owner) {
  if (slot.doc_id == 0)
    return detail::err("SlotDocIdRefused", "doc_id=0");
  if (slot.title.empty() ||
      slot.title.size() > multidoc125::kMaxTitleBytes125)
    return detail::err(
        "SlotTitleRefused",
        "doc=" + std::to_string(slot.doc_id) +
            " title_bytes=" +
            std::to_string(slot.title.size()));
  const Path126 expected = slot_file_path126(
      slot.kind, slot.project_root, slot.slot_key, "");
  if (slot.kind == SlotKind126::Project) {
    if (!expected.ok()) return expected.error;
    if (slot.file_path != expected.path)
      return detail::err(
          "SlotPathRefused",
          "doc=" + std::to_string(slot.doc_id) +
              " file_path=" + slot.file_path);
  } else {
    if (!expected.ok()) return expected.error;
    if (!slot.file_path.empty()) {
      const std::string filename =
          untitled_filename126(slot.slot_key);
      const bool named =
          slot.file_path == filename ||
          (slot.file_path.size() > filename.size() + 1 &&
           slot.file_path.compare(
               slot.file_path.size() - filename.size() - 1,
               filename.size() + 1, "/" + filename) == 0);
      if (!named)
        return detail::err(
            "SlotPathRefused",
            "doc=" + std::to_string(slot.doc_id) +
                " file_path=" + slot.file_path);
    }
  }
  if (!(slot.sched.config == owner.config))
    return detail::err("SlotConfigRefused",
                       "doc=" + std::to_string(slot.doc_id) +
                           " config_not_manager_config");
  if (!slot.sched.tracking)
    return detail::err("SlotTrackingRefused",
                       "doc=" + std::to_string(slot.doc_id));
  const std::string sched_error =
      autosave123::validate_state123(slot.sched);
  if (!sched_error.empty()) return sched_error;
  if (slot.sched.prompt.active != slot.has_pending)
    return detail::err(
        "SlotPendingRefused",
        "doc=" + std::to_string(slot.doc_id) +
            " prompt_pending_mismatch");
  if (slot.has_pending) {
    const std::string record_error =
        autosave123::validate_record123(slot.pending);
    if (!record_error.empty()) return record_error;
    if (!(autosave123::meta_of123(slot.pending) ==
          slot.sched.prompt.meta))
      return detail::err(
          "SlotPendingRefused",
          "doc=" + std::to_string(slot.doc_id) +
              " pending_meta_mismatch");
  }
  return "";
}

inline std::string validate_manager126(
    const Manager126& manager) {
  const std::string config_error =
      autosave123::validate_config123(manager.config);
  if (!config_error.empty()) return config_error;
  if (!manager.generation.empty() &&
      !valid_token126(manager.generation))
    return detail::err("GenerationRefused",
                       "generation=" + manager.generation);
  for (std::size_t i = 0; i < manager.slots.size(); ++i) {
    const Slot126& slot = manager.slots[i];
    const std::string error = validate_slot126(slot, manager);
    if (!error.empty()) return error;
    for (std::size_t j = i + 1; j < manager.slots.size();
         ++j) {
      const Slot126& other = manager.slots[j];
      if (other.doc_id == slot.doc_id)
        return detail::err(
            "DuplicateSlotRefused",
            "doc=" + std::to_string(slot.doc_id));
      if (!slot.file_path.empty() &&
          other.file_path == slot.file_path)
        return detail::err("DuplicateSlotPathRefused",
                           "file_path=" + slot.file_path);
      if (slot.kind == SlotKind126::Untitled &&
          other.kind == SlotKind126::Untitled &&
          other.slot_key == slot.slot_key)
        return detail::err("DuplicateSlotKeyRefused",
                           "slot_key=" + slot.slot_key);
    }
  }
  std::size_t prompt_active = 0;
  for (const Slot126& slot : manager.slots)
    if (slot.sched.prompt.active) ++prompt_active;
  if (manager.prompt_queue.size() != prompt_active)
    return detail::err(
        "PromptQueueRefused",
        "queue=" +
            std::to_string(manager.prompt_queue.size()) +
            " prompt_active=" +
            std::to_string(prompt_active));
  for (std::size_t i = 0; i < manager.prompt_queue.size();
       ++i) {
    const Slot126* slot = manager.find(manager.prompt_queue[i]);
    if (slot == nullptr || !slot->sched.prompt.active)
      return detail::err(
          "PromptQueueRefused",
          "queued_doc=" +
              std::to_string(manager.prompt_queue[i]));
    for (std::size_t j = i + 1;
         j < manager.prompt_queue.size(); ++j)
      if (manager.prompt_queue[j] == manager.prompt_queue[i])
        return detail::err(
            "PromptQueueRefused",
            "duplicate_doc=" +
                std::to_string(manager.prompt_queue[i]));
  }
  return "";
}

namespace detail {
inline std::string refuse126(Manager126* manager,
                             const std::string& error) {
  if (manager != nullptr) {
    manager->refusals_total += 1;
    manager->last_status = error;
  }
  return error;
}
}  // namespace detail

// Transactional config replace across the
// manager and every slot: a refused config
// leaves every end untouched.
inline std::string set_config126(
    Manager126* manager,
    const autosave123::Config123& config) {
  if (manager == nullptr)
    return detail::err("NullTarget", "set_config126");
  const std::string valid = validate_manager126(*manager);
  if (!valid.empty()) return detail::refuse126(manager, valid);
  const std::string error =
      autosave123::validate_config123(config);
  if (!error.empty()) return detail::refuse126(manager, error);
  manager->config = config;
  for (Slot126& slot : manager->slots)
    slot.sched.config = config;
  manager->last_status = "config_set";
  return "";
}

struct EnsureResult126 {
  std::string error;
  bool created = false;
  std::string file_path;
  bool ok() const { return error.empty(); }
};

// Ensure one tab's slot. A standing slot with
// the same identity is kept (its scheduler,
// prompt and counters stand; the title follows
// the tab and an untitled slot may gain its
// file path when a session directory appears).
// A standing slot with a different kind / root /
// key, or a file path another slot owns,
// refuses by name with the manager untouched.
inline EnsureResult126 ensure_slot126(
    Manager126* manager, std::uint64_t doc_id,
    SlotKind126 kind, const std::string& title,
    const std::string& project_root,
    const std::string& slot_key,
    const std::string& session_dir) {
  EnsureResult126 out;
  if (manager == nullptr) {
    out.error = detail::err("NullTarget", "ensure_slot126");
    return out;
  }
  const auto refuse = [&out, manager](const std::string& e) {
    out.error = detail::refuse126(manager, e);
    return out;
  };
  const std::string valid = validate_manager126(*manager);
  if (!valid.empty()) return refuse(valid);
  if (doc_id == 0)
    return refuse(detail::err("SlotDocIdRefused", "doc_id=0"));
  if (title.empty() ||
      title.size() > multidoc125::kMaxTitleBytes125)
    return refuse(detail::err(
        "SlotTitleRefused",
        "doc=" + std::to_string(doc_id) + " title_bytes=" +
            std::to_string(title.size())));
  const Path126 path =
      slot_file_path126(kind, project_root, slot_key,
                        session_dir);
  if (!path.ok()) return refuse(path.error);
  Slot126* standing = manager->find(doc_id);
  if (standing != nullptr) {
    if (standing->kind != kind ||
        standing->project_root != project_root ||
        standing->slot_key != slot_key)
      return refuse(detail::err(
          "SlotIdentityMismatchRefused",
          "doc=" + std::to_string(doc_id) + " standing=" +
              slot_kind_name126(standing->kind) + ":" +
              standing->project_root + ":" +
              standing->slot_key + " requested=" +
              slot_kind_name126(kind) + ":" + project_root +
              ":" + slot_key));
    if (!path.path.empty() && !standing->file_path.empty() &&
        standing->file_path != path.path)
      return refuse(detail::err(
          "SlotPathMismatchRefused",
          "doc=" + std::to_string(doc_id) + " standing=" +
              standing->file_path +
              " requested=" + path.path));
    if (standing->file_path.empty() && !path.path.empty()) {
      for (const Slot126& other : manager->slots) {
        if (other.doc_id != doc_id &&
            other.file_path == path.path)
          return refuse(detail::err(
              "DuplicateSlotPathRefused",
              "file_path=" + path.path));
      }
      standing->file_path = path.path;
    }
    standing->title = title;
    out.file_path = standing->file_path;
    manager->last_status =
        "slot_kept:" + std::to_string(doc_id);
    return out;
  }
  for (const Slot126& other : manager->slots) {
    if (!path.path.empty() && other.file_path == path.path)
      return refuse(detail::err("DuplicateSlotPathRefused",
                                "file_path=" + path.path));
    if (kind == SlotKind126::Untitled &&
        other.kind == SlotKind126::Untitled &&
        other.slot_key == slot_key)
      return refuse(detail::err("DuplicateSlotKeyRefused",
                                "slot_key=" + slot_key));
  }
  Slot126 slot;
  slot.doc_id = doc_id;
  slot.kind = kind;
  slot.title = title;
  slot.project_root = project_root;
  slot.slot_key = slot_key;
  slot.file_path = path.path;
  slot.sched.config = manager->config;
  const std::string begin_error =
      autosave123::begin_tracking123(&slot.sched);
  if (!begin_error.empty()) return refuse(begin_error);
  manager->slots.push_back(std::move(slot));
  out.created = true;
  out.file_path = path.path;
  manager->last_status =
      "slot_created:" + std::to_string(doc_id);
  return out;
}

struct RemoveResult126 {
  std::string error;
  std::string file_path;  // host deletes the file
  bool ok() const { return error.empty(); }
};

// Remove one tab's slot (tab closed). An
// undecided prompt on the slot refuses by name:
// the decision must land before the tab (and
// its recovery file) can go.
inline RemoveResult126 remove_slot126(Manager126* manager,
                                      std::uint64_t doc_id) {
  RemoveResult126 out;
  if (manager == nullptr) {
    out.error = detail::err("NullTarget", "remove_slot126");
    return out;
  }
  const std::string valid = validate_manager126(*manager);
  if (!valid.empty()) {
    out.error = detail::refuse126(manager, valid);
    return out;
  }
  const Slot126* slot = manager->find(doc_id);
  if (slot == nullptr) {
    out.error = detail::refuse126(
        manager, detail::err("SlotUnknownRefused",
                             "doc=" + std::to_string(doc_id)));
    return out;
  }
  if (slot->sched.prompt.active) {
    out.error = detail::refuse126(
        manager,
        detail::err("PromptPendingRefused",
                    "remove_slot doc=" +
                        std::to_string(doc_id)));
    return out;
  }
  out.file_path = slot->file_path;
  manager->slots.erase(
      std::remove_if(manager->slots.begin(),
                     manager->slots.end(),
                     [doc_id](const Slot126& entry) {
                       return entry.doc_id == doc_id;
                     }),
      manager->slots.end());
  manager->last_status =
      "slot_removed:" + std::to_string(doc_id);
  return out;
}

// One scheduler tick for one tab (the frame
// entry for every tab, active or inactive).
inline autosave123::TickResult123 tick_slot126(
    Manager126* manager, std::uint64_t doc_id,
    const autosave123::DirtySample123& sample, double now_s) {
  autosave123::TickResult123 out;
  if (manager == nullptr) {
    out.error = detail::err("NullTarget", "tick_slot126");
    return out;
  }
  Slot126* slot = manager->find(doc_id);
  if (slot == nullptr) {
    out.error = detail::refuse126(
        manager, detail::err("SlotUnknownRefused",
                             "doc=" + std::to_string(doc_id)));
    return out;
  }
  out = autosave123::tick123(&slot->sched, sample, now_s);
  if (!out.ok()) manager->last_status = out.error;
  return out;
}

inline std::string note_written126(Manager126* manager,
                                   std::uint64_t doc_id,
                                   double now_s,
                                   const std::string& hash) {
  if (manager == nullptr)
    return detail::err("NullTarget", "note_written126");
  Slot126* slot = manager->find(doc_id);
  if (slot == nullptr)
    return detail::refuse126(
        manager, detail::err("SlotUnknownRefused",
                             "doc=" + std::to_string(doc_id)));
  const std::string error =
      autosave123::note_autosave_written123(&slot->sched,
                                            now_s);
  if (!error.empty()) {
    manager->last_status = error;
    return error;
  }
  slot->last_hash = hash;
  slot->checked_recovery = true;
  manager->last_status =
      "autosaved:" + std::to_string(doc_id);
  return "";
}

inline std::string note_refused126(Manager126* manager,
                                   std::uint64_t doc_id,
                                   double now_s,
                                   const std::string& refusal) {
  if (manager == nullptr)
    return detail::err("NullTarget", "note_refused126");
  Slot126* slot = manager->find(doc_id);
  if (slot == nullptr)
    return detail::refuse126(
        manager, detail::err("SlotUnknownRefused",
                             "doc=" + std::to_string(doc_id)));
  const std::string named =
      autosave123::note_autosave_refused123(&slot->sched,
                                            now_s, refusal);
  manager->last_status = named;
  return named;
}

// ---- Prompt queue transactions --------------------
// Raise one slot's prompt (its recovery file
// parsed strictly). Queued behind any standing
// prompts; a second prompt on the same slot
// refuses by name untouched.
inline std::string begin_prompt126(
    Manager126* manager, std::uint64_t doc_id,
    const autosave123::RecoveryRecord123& record,
    const autosave123::Comparison123& comparison) {
  if (manager == nullptr)
    return detail::err("NullTarget", "begin_prompt126");
  const std::string valid = validate_manager126(*manager);
  if (!valid.empty()) return detail::refuse126(manager, valid);
  Slot126* slot = manager->find(doc_id);
  if (slot == nullptr)
    return detail::refuse126(
        manager, detail::err("SlotUnknownRefused",
                             "doc=" + std::to_string(doc_id)));
  if (slot->sched.prompt.active)
    return detail::refuse126(
        manager, detail::err("PromptAlreadyActiveRefused",
                             "doc=" + std::to_string(doc_id)));
  const std::string record_error =
      autosave123::validate_record123(
          record, manager->config.max_payload_bytes);
  if (!record_error.empty())
    return detail::refuse126(manager, record_error);
  const std::string begin_error = autosave123::begin_prompt123(
      &slot->sched, autosave123::meta_of123(record),
      comparison);
  if (!begin_error.empty())
    return detail::refuse126(manager, begin_error);
  slot->pending = record;
  slot->has_pending = true;
  slot->checked_recovery = true;
  manager->prompt_queue.push_back(doc_id);
  manager->last_status =
      "prompt_queued:" + std::to_string(doc_id) + " queue=" +
      std::to_string(manager->prompt_queue.size());
  return "";
}

struct ResolveResult126 {
  std::string error;
  std::uint64_t doc_id = 0;
  autosave123::PromptAction123 action =
      autosave123::PromptAction123::Later;
  bool prompt_still_active = false;
  std::size_t queue_remaining = 0;
  bool ok() const { return error.empty(); }
};

// Resolve the queue head. The callback performs
// the host effect for that slot (recover:
// switch to the tab if needed and re-adopt the
// payload; discard: delete its recovery file;
// later: no effect) and returns "" or a named
// refusal. Refusal: the prompt stays at the
// head, counted. Success: recover / discard
// dequeue the slot; later rotates it to the
// back (deferral counted) so the next slot can
// be decided. Illegal action / empty queue /
// null callback refuse by name with the manager
// byte-identical.
inline ResolveResult126 resolve_prompt126(
    Manager126* manager,
    autosave123::PromptAction123 action,
    const std::function<std::string(
        std::uint64_t, autosave123::PromptAction123,
        const autosave123::RecoveryMeta123&)>& callback) {
  ResolveResult126 out;
  out.action = action;
  if (manager == nullptr) {
    out.error = detail::err("NullTarget", "resolve_prompt126");
    return out;
  }
  out.error = validate_manager126(*manager);
  if (!out.error.empty()) return out;
  if (!autosave123::prompt_action_valid123(action)) {
    out.error = detail::err(
        "IllegalPromptActionRefused",
        "action=" + std::to_string(static_cast<int>(action)));
    return out;
  }
  if (manager->prompt_queue.empty()) {
    out.error = detail::err(
        "NoPromptRefused",
        std::string("resolve_prompt126 action=") +
            autosave123::prompt_action_name123(action));
    return out;
  }
  if (!callback) {
    out.error =
        detail::err("NullCallbackRefused", "resolve_prompt126");
    return out;
  }
  const std::uint64_t doc_id = manager->prompt_queue.front();
  out.doc_id = doc_id;
  Slot126* slot = manager->find(doc_id);
  const autosave123::RecoveryMeta123 snapshot =
      slot->sched.prompt.meta;
  // The host effect runs through the 123rd cut's
  // transaction on this slot, so its counters
  // and prompt clearing keep their meaning.
  const autosave123::ResolveResult123 result =
      autosave123::resolve_prompt123(
          &slot->sched, action,
          [&callback, doc_id](
              autosave123::PromptAction123 act,
              const autosave123::RecoveryMeta123& meta)
              -> std::string {
            return callback(doc_id, act, meta);
          });
  if (!result.ok()) {
    out.error = result.error;
    out.prompt_still_active = true;
    out.queue_remaining = manager->prompt_queue.size();
    manager->last_status = result.error;
    return out;
  }
  // The callback may have ensured / removed other
  // slots (a recover switch does neither), but
  // the head slot itself must still stand.
  slot = manager->find(doc_id);
  if (slot == nullptr) {
    out.error = detail::err(
        "SlotVanishedRefused",
        "doc=" + std::to_string(doc_id) +
            " during_resolve");
    manager->last_status = out.error;
    return out;
  }
  if (action == autosave123::PromptAction123::Later) {
    manager->prompt_queue.erase(manager->prompt_queue.begin());
    manager->prompt_queue.push_back(doc_id);
    out.prompt_still_active = true;
    manager->last_status =
        "prompt_deferred:" + std::to_string(doc_id);
  } else {
    slot->has_pending = false;
    slot->pending = autosave123::RecoveryRecord123();
    manager->prompt_queue.erase(manager->prompt_queue.begin());
    manager->last_status =
        std::string(action ==
                            autosave123::PromptAction123::Recover
                        ? "prompt_recovered:"
                        : "prompt_discarded:") +
        std::to_string(doc_id);
  }
  out.queue_remaining = manager->prompt_queue.size();
  (void)snapshot;
  return out;
}

// Prepare one slot's recovery write: the
// serialized record is re-parsed and
// re-serialized before it may land, so what
// reaches the slot file is exactly what the
// next check will accept (the 123rd cut's
// prepare_recovery_write123 shape, generalised
// to the slot's own path). The host writes it
// atomically.
struct SlotWrite126 {
  std::string error;
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

inline SlotWrite126 prepare_slot_write126(
    const Slot126& slot,
    const autosave123::RecoveryRecord123& record,
    std::size_t payload_cap) {
  SlotWrite126 out;
  if (slot.file_path.empty()) {
    out.error = detail::err(
        "NoSlotPathRefused",
        "doc=" + std::to_string(slot.doc_id) +
            " untitled_without_session_dir");
    return out;
  }
  std::string text;
  std::string error = autosave123::serialize_recovery123(
      record, &text, payload_cap);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  autosave123::RecoveryRecord123 round_trip;
  error = autosave123::parse_recovery123(text, &round_trip,
                                         payload_cap);
  std::string reserialized;
  const std::string reserialize_error =
      error.empty()
          ? autosave123::serialize_recovery123(
                round_trip, &reserialized, payload_cap)
          : error;
  if (!error.empty() || !(round_trip == record) ||
      !reserialize_error.empty() || reserialized != text) {
    out.error = detail::err("SlotWriteRefused",
                            "round_trip_failed:" + error);
    return out;
  }
  out.path = slot.file_path;
  out.text = std::move(text);
  return out;
}

// ---- Session format -------------------------------
// Strict line format (the sixth versioned ini
// sibling's body):
//   shuttleforge-session126 v1
//   generation <token>
//   capacity <n>
//   active <id>
//   next_id <n>
//   count <n>
//   tab <id> <untitled> <cursor> <saved_cursor>
//       <save_valid> <save_superseded> <revision>
//       <escaped title> <escaped path>
//       <slot_key|~> <content_ref>
//   end
// content_ref is "project" for a project tab,
// "recovery:<untitled filename>" for a dirty
// untitled tab whose content lives in its slot
// file, or "none" when no content is held
// anywhere (clean untitled, or dirty untitled
// never autosaved -- named honestly, header
// note 3). Escaping is %XX for %, tab, newline,
// CR, ~ and space; an empty field is a lone ~
// (the 125th cut's scheme). Parsing is
// all-or-nothing: any malformed line refuses by
// name and the target stands untouched.
enum class ContentRef126 { Project, Recovery, None };

inline const char* content_ref_name126(ContentRef126 ref) {
  switch (ref) {
    case ContentRef126::Project: return "project";
    case ContentRef126::Recovery: return "recovery";
    case ContentRef126::None: return "none";
  }
  return "unknown";
}

struct SessionTabMeta126 {
  std::uint64_t doc_id = 0;
  std::string slot_key;  // untitled tabs only
  ContentRef126 content_ref = ContentRef126::None;
  // Recovery filename when content_ref is
  // Recovery, "" otherwise.
  std::string content_file;
  bool operator==(const SessionTabMeta126& other) const {
    return doc_id == other.doc_id &&
           slot_key == other.slot_key &&
           content_ref == other.content_ref &&
           content_file == other.content_file;
  }
};

struct Session126 {
  std::string generation;
  multidoc125::State125 tabs;
  // One meta per tab, same order as tabs.docs.
  std::vector<SessionTabMeta126> metas;
  const SessionTabMeta126* meta_for(
      std::uint64_t doc_id) const {
    for (const SessionTabMeta126& meta : metas)
      if (meta.doc_id == doc_id) return &meta;
    return nullptr;
  }
  bool operator==(const Session126& other) const {
    return generation == other.generation &&
           tabs.docs == other.tabs.docs &&
           tabs.active_id == other.tabs.active_id &&
           tabs.next_id == other.tabs.next_id &&
           tabs.capacity == other.tabs.capacity &&
           metas == other.metas;
  }
};

inline std::string validate_session126(
    const Session126& session) {
  if (!valid_token126(session.generation))
    return detail::err("GenerationRefused",
                       "generation=" + session.generation);
  const std::string tabs_error =
      multidoc125::validate_state125(session.tabs);
  if (!tabs_error.empty()) return tabs_error;
  if (session.tabs.pending.active)
    return detail::err(
        "SessionPendingCloseRefused",
        "pending_doc=" +
            std::to_string(session.tabs.pending.doc_id));
  if (session.metas.size() != session.tabs.docs.size())
    return detail::err(
        "SessionMetaCountRefused",
        "metas=" + std::to_string(session.metas.size()) +
            " docs=" +
            std::to_string(session.tabs.docs.size()));
  for (std::size_t i = 0; i < session.tabs.docs.size();
       ++i) {
    const multidoc125::Entry125& entry =
        session.tabs.docs[i];
    const SessionTabMeta126& meta = session.metas[i];
    if (meta.doc_id != entry.id)
      return detail::err(
          "SessionMetaOrderRefused",
          "index=" + std::to_string(i) +
              " meta_doc=" + std::to_string(meta.doc_id) +
              " doc=" + std::to_string(entry.id));
    if (!entry.untitled) {
      if (!meta.slot_key.empty() ||
          meta.content_ref != ContentRef126::Project ||
          !meta.content_file.empty())
        return detail::err(
            "SessionContentRefRefused",
            "doc=" + std::to_string(entry.id) +
                " project_tab_ref=" +
                content_ref_name126(meta.content_ref));
      continue;
    }
    if (!valid_token126(meta.slot_key))
      return detail::err(
          "SessionSlotKeyRefused",
          "doc=" + std::to_string(entry.id) +
              " slot_key=" + meta.slot_key);
    for (std::size_t j = i + 1; j < session.metas.size();
         ++j)
      if (session.metas[j].slot_key == meta.slot_key &&
          !meta.slot_key.empty())
        return detail::err("DuplicateSlotKeyRefused",
                           "slot_key=" + meta.slot_key);
    if (meta.content_ref == ContentRef126::Project)
      return detail::err(
          "SessionContentRefRefused",
          "doc=" + std::to_string(entry.id) +
              " untitled_tab_ref=project");
    if (meta.content_ref == ContentRef126::Recovery) {
      if (meta.content_file !=
          untitled_filename126(meta.slot_key))
        return detail::err(
            "SessionContentRefRefused",
            "doc=" + std::to_string(entry.id) +
                " content_file=" + meta.content_file);
      if (!entry.dirty())
        return detail::err(
            "SessionContentRefRefused",
            "doc=" + std::to_string(entry.id) +
                " clean_untitled_with_recovery_ref");
    } else if (!meta.content_file.empty()) {
      return detail::err(
          "SessionContentRefRefused",
          "doc=" + std::to_string(entry.id) +
              " none_ref_with_file=" + meta.content_file);
    }
  }
  return "";
}

// One undecided-prompt override for the session
// write: the live tab may read clean (saved
// scene loaded, prompt undecided), but the
// session must still carry the dirty save point
// and content reference so the next startup
// re-queues the prompt instead of losing it.
struct PromptOverride126 {
  std::uint64_t doc_id = 0;
  std::uint64_t cursor = 0;
  long long saved_cursor = 0;
  bool save_superseded = false;
};

// Apply prompt overrides to a session being
// built, transactionally (a copy commits only
// when every override validates).
inline std::string apply_prompt_overrides126(
    Session126* session,
    const std::vector<PromptOverride126>& overrides) {
  if (session == nullptr)
    return detail::err("NullTarget",
                       "apply_prompt_overrides126");
  Session126 candidate = *session;
  for (std::size_t i = 0; i < overrides.size(); ++i) {
    const PromptOverride126& override = overrides[i];
    for (std::size_t j = i + 1; j < overrides.size(); ++j)
      if (overrides[j].doc_id == override.doc_id)
        return detail::err(
            "PromptOverrideDuplicateRefused",
            "doc=" + std::to_string(override.doc_id));
    multidoc125::Entry125* entry =
        candidate.tabs.find(override.doc_id);
    if (entry == nullptr)
      return detail::err(
          "PromptOverrideUnknownRefused",
          "doc=" + std::to_string(override.doc_id));
    const bool dirty =
        override.save_superseded ||
        static_cast<long long>(override.cursor) !=
            override.saved_cursor;
    if (!dirty)
      return detail::err(
          "PromptOverrideCleanRefused",
          "doc=" + std::to_string(override.doc_id));
    if (override.saved_cursor < -1 ||
        (override.save_superseded &&
         override.saved_cursor < -1))
      return detail::err(
          "PromptOverrideSavePointRefused",
          "doc=" + std::to_string(override.doc_id));
    entry->save.cursor =
        static_cast<std::size_t>(override.cursor);
    entry->save.saved_cursor = override.saved_cursor;
    entry->save.save_superseded = override.save_superseded;
    entry->save.save_valid =
        !override.save_superseded &&
        override.saved_cursor >= 0;
    if (entry->untitled) {
      for (SessionTabMeta126& meta : candidate.metas) {
        if (meta.doc_id != override.doc_id) continue;
        meta.content_ref = ContentRef126::Recovery;
        meta.content_file =
            untitled_filename126(meta.slot_key);
      }
    }
  }
  const std::string error = validate_session126(candidate);
  if (!error.empty()) return error;
  *session = std::move(candidate);
  return "";
}

namespace detail {
inline std::string escape126(const std::string& text) {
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
inline bool unescape126(const std::string& text,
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
inline std::vector<std::string> split_lines126(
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
inline std::vector<std::string> split_fields126(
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
inline bool parse_u64_126(const std::string& text,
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
inline bool parse_i64_126(const std::string& text,
                          long long* out) {
  if (text.empty()) return false;
  if (text[0] != '-') {
    std::uint64_t value = 0;
    if (!parse_u64_126(text, &value) ||
        value > 9223372036854775807ull)
      return false;
    *out = static_cast<long long>(value);
    return true;
  }
  std::uint64_t value = 0;
  if (!parse_u64_126(text.substr(1), &value) ||
      value > 9223372036854775808ull)
    return false;
  *out = value == 9223372036854775808ull
             ? (-9223372036854775807ll - 1)
             : -static_cast<long long>(value);
  return true;
}
inline bool parse_bool126(const std::string& text, bool* out) {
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

inline std::string serialize_session126(
    const Session126& session, std::string* out_text) {
  if (out_text == nullptr)
    return detail::err("NullTarget", "serialize_session126");
  const std::string error = validate_session126(session);
  if (!error.empty()) return error;
  std::string text = "shuttleforge-session126 v1\n";
  text += "generation " + session.generation + "\n";
  text += "capacity " +
          std::to_string(session.tabs.capacity) + "\n";
  text += "active " +
          std::to_string(session.tabs.active_id) + "\n";
  text += "next_id " +
          std::to_string(session.tabs.next_id) + "\n";
  text += "count " +
          std::to_string(session.tabs.docs.size()) + "\n";
  for (std::size_t i = 0; i < session.tabs.docs.size();
       ++i) {
    const multidoc125::Entry125& entry =
        session.tabs.docs[i];
    const SessionTabMeta126& meta = session.metas[i];
    text += "tab " + std::to_string(entry.id);
    text += entry.untitled ? " 1" : " 0";
    text += " " + std::to_string(entry.save.cursor);
    text += " " + std::to_string(entry.save.saved_cursor);
    text += entry.save.save_valid ? " 1" : " 0";
    text += entry.save.save_superseded ? " 1" : " 0";
    text += " " + std::to_string(entry.revision);
    text += " " + detail::escape126(entry.title);
    text += " " + detail::escape126(entry.path);
    text += " " + detail::escape126(meta.slot_key);
    if (meta.content_ref == ContentRef126::Project) {
      text += " project";
    } else if (meta.content_ref == ContentRef126::Recovery) {
      text += " recovery:" + meta.content_file;
    } else {
      text += " none";
    }
    text += "\n";
  }
  text += "end\n";
  *out_text = text;
  return "";
}

inline std::string parse_session126(const std::string& text,
                                    Session126* out_session) {
  if (out_session == nullptr)
    return detail::err("NullTarget", "parse_session126");
  const auto refuse = [](const char* name,
                         const std::string& ctx) {
    return detail::err(name, ctx);
  };
  if (text.find('\r') != std::string::npos)
    return refuse("SessionCarriageReturnRefused",
                  "parse_session126");
  std::vector<std::string> lines =
      detail::split_lines126(text);
  if (!lines.empty() && lines.back().empty())
    lines.pop_back();
  if (lines.size() < 7)
    return refuse("SessionTruncatedRefused",
                  "lines=" + std::to_string(lines.size()));
  if (lines[0] != "shuttleforge-session126 v1")
    return refuse("SessionMagicRefused",
                  "line0=" + lines[0].substr(0, 48));
  Session126 parsed;
  {
    const std::vector<std::string> fields =
        detail::split_fields126(lines[1]);
    if (fields.size() != 2 || fields[0] != "generation" ||
        !valid_token126(fields[1]))
      return refuse("SessionHeaderRefused", "generation");
    parsed.generation = fields[1];
  }
  const auto header_u64 = [&lines, &refuse](
                              std::size_t index,
                              const char* key,
                              std::uint64_t* value)
      -> std::string {
    const std::vector<std::string> fields =
        detail::split_fields126(lines[index]);
    if (fields.size() != 2 || fields[0] != key ||
        !detail::parse_u64_126(fields[1], value))
      return refuse("SessionHeaderRefused",
                    std::string(key) + " line=" +
                        std::to_string(index));
    return "";
  };
  std::uint64_t capacity = 0;
  std::uint64_t count = 0;
  std::string error = header_u64(2, "capacity", &capacity);
  if (!error.empty()) return error;
  error = header_u64(3, "active", &parsed.tabs.active_id);
  if (!error.empty()) return error;
  error = header_u64(4, "next_id", &parsed.tabs.next_id);
  if (!error.empty()) return error;
  error = header_u64(5, "count", &count);
  if (!error.empty()) return error;
  if (capacity > multidoc125::kMaxCapacity125)
    return refuse("SessionHeaderRefused",
                  "capacity=" + std::to_string(capacity));
  parsed.tabs.capacity = static_cast<std::size_t>(capacity);
  if (lines.size() != 7 + count)
    return refuse("SessionCountRefused",
                  "count=" + std::to_string(count) +
                      " lines=" +
                      std::to_string(lines.size()));
  if (lines.back() != "end")
    return refuse("SessionEndRefused",
                  "last=" + lines.back().substr(0, 48));
  for (std::uint64_t i = 0; i < count; ++i) {
    const std::string& line =
        lines[static_cast<std::size_t>(6 + i)];
    const std::vector<std::string> fields =
        detail::split_fields126(line);
    if (fields.size() != 12 || fields[0] != "tab")
      return refuse("SessionTabRefused",
                    "line=" + std::to_string(6 + i) +
                        " fields=" +
                        std::to_string(fields.size()));
    multidoc125::Entry125 entry;
    SessionTabMeta126 meta;
    std::uint64_t cursor = 0;
    long long saved_cursor = 0;
    if (!detail::parse_u64_126(fields[1], &entry.id) ||
        !detail::parse_bool126(fields[2], &entry.untitled) ||
        !detail::parse_u64_126(fields[3], &cursor) ||
        !detail::parse_i64_126(fields[4], &saved_cursor) ||
        !detail::parse_bool126(fields[5],
                               &entry.save.save_valid) ||
        !detail::parse_bool126(fields[6],
                               &entry.save.save_superseded) ||
        !detail::parse_u64_126(fields[7], &entry.revision) ||
        !detail::unescape126(fields[8], &entry.title) ||
        !detail::unescape126(fields[9], &entry.path) ||
        !detail::unescape126(fields[10], &meta.slot_key))
      return refuse("SessionTabRefused",
                    "line=" + std::to_string(6 + i));
    entry.save.cursor = static_cast<std::size_t>(cursor);
    entry.save.saved_cursor = saved_cursor;
    meta.doc_id = entry.id;
    const std::string& ref = fields[11];
    if (ref == "project") {
      meta.content_ref = ContentRef126::Project;
    } else if (ref == "none") {
      meta.content_ref = ContentRef126::None;
    } else if (ref.rfind("recovery:", 0) == 0 &&
               ref.size() > 9) {
      meta.content_ref = ContentRef126::Recovery;
      meta.content_file = ref.substr(9);
    } else {
      return refuse("SessionContentRefRefused",
                    "line=" + std::to_string(6 + i) +
                        " ref=" + ref.substr(0, 48));
    }
    parsed.tabs.docs.push_back(entry);
    parsed.metas.push_back(meta);
  }
  const std::string valid = validate_session126(parsed);
  if (!valid.empty())
    return refuse("SessionInvalidRefused", valid);
  parsed.tabs.last_status = "session_restored";
  *out_session = std::move(parsed);
  return "";
}

// ---- Restore plan ---------------------------------
enum class RestoreKind126 {
  ProjectClean,
  ProjectDirty,  // recovery checked in the root
  UntitledClean,
  UntitledDirtyWithRef,
  UntitledDirtyNoRef,  // edits named not recovered
};

inline const char* restore_kind_name126(RestoreKind126 kind) {
  switch (kind) {
    case RestoreKind126::ProjectClean:
      return "project_clean";
    case RestoreKind126::ProjectDirty:
      return "project_dirty";
    case RestoreKind126::UntitledClean:
      return "untitled_clean";
    case RestoreKind126::UntitledDirtyWithRef:
      return "untitled_dirty_with_ref";
    case RestoreKind126::UntitledDirtyNoRef:
      return "untitled_dirty_no_ref";
  }
  return "unknown";
}

struct RestoreItem126 {
  std::uint64_t doc_id = 0;
  RestoreKind126 kind = RestoreKind126::UntitledClean;
  bool dirty = false;
  bool has_recovery_ref = false;
};

inline std::string plan_restore126(
    const Session126& session,
    std::vector<RestoreItem126>* out_items) {
  if (out_items == nullptr)
    return detail::err("NullTarget", "plan_restore126");
  const std::string error = validate_session126(session);
  if (!error.empty()) return error;
  std::vector<RestoreItem126> items;
  for (std::size_t i = 0; i < session.tabs.docs.size();
       ++i) {
    const multidoc125::Entry125& entry =
        session.tabs.docs[i];
    const SessionTabMeta126& meta = session.metas[i];
    RestoreItem126 item;
    item.doc_id = entry.id;
    item.dirty = entry.dirty();
    item.has_recovery_ref =
        meta.content_ref == ContentRef126::Recovery;
    if (!entry.untitled) {
      item.kind = entry.dirty()
                      ? RestoreKind126::ProjectDirty
                      : RestoreKind126::ProjectClean;
    } else if (!entry.dirty()) {
      item.kind = RestoreKind126::UntitledClean;
    } else if (item.has_recovery_ref) {
      item.kind = RestoreKind126::UntitledDirtyWithRef;
    } else {
      item.kind = RestoreKind126::UntitledDirtyNoRef;
    }
    items.push_back(item);
  }
  *out_items = std::move(items);
  return "";
}

// ---- Session ini persistence ----------------------
// Sixth versioned sibling under the same opt-in
// directory, same version gate
// (dispatch93::kIniVersion), same four startup
// states as settings110 / recent119.
inline constexpr int kSessionIniVersion126 =
    dispatch93::kIniVersion;

inline std::string session_ini_filename126(int version) {
  return "shuttleforge_editor_session.v" +
         std::to_string(version) + ".ini";
}

struct SessionIniPath126 {
  std::string error;
  std::string path;
  bool ok() const { return error.empty(); }
};

inline SessionIniPath126 session_ini_path126(
    const std::string& directory,
    int version = kSessionIniVersion126) {
  SessionIniPath126 out;
  if (version != kSessionIniVersion126) {
    out.error = detail::err(
        "SessionIniVersionMismatch",
        "config_version=" + std::to_string(version) +
            ":expected=" +
            std::to_string(kSessionIniVersion126));
    return out;
  }
  const std::string folded_directory =
      dispatch93::fold_ini_directory(directory);
  const std::string dir_error =
      dispatch93::validate_ini_directory(
          folded_directory);
  if (!dir_error.empty()) {
    out.error = detail::err("DirectoryRefused", dir_error);
    return out;
  }
  std::string dir = folded_directory;
  while (!dir.empty() && dir.back() == '/') dir.pop_back();
  const std::string prefix = dir.empty() ? "" : dir + "/";
  out.path = prefix + session_ini_filename126(version);
  return out;
}

enum class SessionStartupDecision126 {
  Disabled,      // host did not enable persistence
  SeedDefault,   // enabled, no session file yet
  LoadExisting,  // enabled, session file parsed ok
  RefusedNamed,  // enabled, refused; file preserved
};

inline const char* session_startup_decision_name126(
    SessionStartupDecision126 decision) {
  switch (decision) {
    case SessionStartupDecision126::Disabled:
      return "disabled";
    case SessionStartupDecision126::SeedDefault:
      return "seed_default";
    case SessionStartupDecision126::LoadExisting:
      return "load_existing";
    case SessionStartupDecision126::RefusedNamed:
      return "refused_named";
  }
  return "unknown";
}

struct SessionStartup126 {
  SessionStartupDecision126 decision =
      SessionStartupDecision126::Disabled;
  std::string status;
  std::string path;
  // Parsed session on LoadExisting; empty
  // otherwise (has_session false). On
  // RefusedNamed the running tab set stands, the
  // status names the refusal, the file is
  // preserved and prepare_session_save126
  // refuses, so the malformed file is never
  // overwritten.
  Session126 session;
  bool has_session = false;
  bool persistence_active() const {
    return decision ==
               SessionStartupDecision126::SeedDefault ||
           decision ==
               SessionStartupDecision126::LoadExisting;
  }
};

// Pure startup decision mirroring
// settings110::decide_settings_startup110. A
// read error on an existing file is the
// caller's to turn into a refusal (never seed
// over an unreadable file).
inline SessionStartup126 decide_session_startup126(
    bool enabled, const std::string& directory,
    const std::optional<std::string>& existing_text) {
  SessionStartup126 out;
  if (!enabled) {
    out.decision = SessionStartupDecision126::Disabled;
    out.status =
        "SessionIniDisabled:host_not_enabled"
        ":session=seed_untitled";
    return out;
  }
  const SessionIniPath126 path =
      session_ini_path126(directory);
  if (!path.ok()) {
    out.decision = SessionStartupDecision126::RefusedNamed;
    out.status = path.error +
                 ":session_persistence_disabled"
                 ":file_preserved";
    return out;
  }
  out.path = path.path;
  if (!existing_text.has_value()) {
    out.decision = SessionStartupDecision126::SeedDefault;
    out.status = "SessionIniSeedDefault:path=" + path.path;
    return out;
  }
  Session126 parsed;
  const std::string error =
      parse_session126(*existing_text, &parsed);
  if (!error.empty()) {
    out.decision = SessionStartupDecision126::RefusedNamed;
    out.status = error +
                 ":session_persistence_disabled"
                 ":file_preserved:path=" +
                 path.path;
    return out;
  }
  out.decision = SessionStartupDecision126::LoadExisting;
  out.session = std::move(parsed);
  out.has_session = true;
  out.status = "SessionIniLoaded:path=" + path.path +
               " tabs=" +
               std::to_string(out.session.tabs.docs.size()) +
               " active=" +
               std::to_string(out.session.tabs.active_id);
  return out;
}

struct SessionSave126 {
  std::string error;
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare a session write (tab-set change /
// clean shutdown). Disabled/refused startups
// never produce a write. The serialized text is
// re-parsed and re-serialized before it may be
// written, so what lands on disk is exactly
// what the next startup will accept.
inline SessionSave126 prepare_session_save126(
    const SessionStartup126& startup,
    const Session126& session) {
  SessionSave126 out;
  if (!startup.persistence_active()) {
    out.error = detail::err(
        "SessionIniSaveRefused",
        std::string("decision=") +
            session_startup_decision_name126(
                startup.decision) +
            ":no_silent_overwrite");
    return out;
  }
  std::string text;
  const std::string error =
      serialize_session126(session, &text);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  Session126 round_trip;
  const std::string parse_error =
      parse_session126(text, &round_trip);
  std::string reserialized;
  const std::string reserialize_error =
      parse_error.empty()
          ? serialize_session126(round_trip, &reserialized)
          : parse_error;
  if (!parse_error.empty() || !(round_trip == session) ||
      !reserialize_error.empty() || reserialized != text) {
    out.error = detail::err("SessionIniSaveRefused",
                            "round_trip_failed:" +
                                parse_error);
    return out;
  }
  out.path = startup.path;
  out.text = std::move(text);
  return out;
}

// ---- Bilingual copy -------------------------------
// Authored zh below is listed in
// i18n106::authored_session_zh_copy106 and merged
// into the CJK atlas by editor_cjk112.h; keep the
// two lists in lockstep (test_editor126 asserts
// coverage and size). The prompt detail / action
// wording reuses autosave123::copy123.
struct Copy126 {
  std::string queue_label = "Recovery queue";
  std::string document_label = "Document";
  std::string untitled_label = "Untitled document";
  std::string session_restored = "Session restored";
  std::string prompts_pending = "recoveries to decide";
  std::string queue_position(std::size_t index,
                             std::size_t count) const {
    return queue_label + ": " + std::to_string(index + 1) +
           " / " + std::to_string(count);
  }
};

inline Copy126 copy126(i18n106::Language language) {
  Copy126 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.queue_label = "恢复队列";
  copy.document_label = "文档";
  copy.untitled_label = "未命名文档";
  copy.session_restored = "会话已恢复";
  copy.prompts_pending = "待决定恢复";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy126() {
  const Copy126 copy = copy126(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.queue_label);
  out.push_back(copy.document_label);
  out.push_back(copy.untitled_label);
  out.push_back(copy.session_restored);
  out.push_back(copy.prompts_pending);
  return out;
}

inline std::string describe126(
    const Manager126& manager,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  std::size_t dirty_slots = 0;
  for (const Slot126& slot : manager.slots)
    if (slot.sched.dirty()) ++dirty_slots;
  return "Session126 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true"
         " slots=" +
         std::to_string(manager.slots.size()) +
         " dirty_slots=" + std::to_string(dirty_slots) +
         " prompt_queue=" +
         std::to_string(manager.prompt_queue.size()) +
         " enabled=" +
         std::string(manager.config.enabled ? "true"
                                            : "false") +
         " interval_s=" +
         std::to_string(static_cast<long long>(
             manager.config.interval_s)) +
         " written=" +
         std::to_string(manager.autosaves_written()) +
         " write_refusals=" +
         std::to_string(manager.autosave_refusals()) +
         " refusals=" +
         std::to_string(manager.refusals_total) +
         " autosave_multi_slot=true"
         " session_persisted=true"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " crash_recovery_e2e=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Prompt-queue card rendering ------------------
struct PromptProbe126 {
  std::string error;
  bool drawn = false;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
  float recover_x0 = 0.0f;
  float recover_y0 = 0.0f;
  float recover_x1 = 0.0f;
  float recover_y1 = 0.0f;
  float discard_x0 = 0.0f;
  float discard_y0 = 0.0f;
  float discard_x1 = 0.0f;
  float discard_y1 = 0.0f;
  float later_x0 = 0.0f;
  float later_y0 = 0.0f;
  float later_x1 = 0.0f;
  float later_y1 = 0.0f;
  std::uint64_t doc_id = 0;
  std::size_t queue_count = 0;
  std::string title;
  std::string detail;
  std::string queue_label;
  std::string document_line;
  // Click request for the host to perform via
  // resolve_prompt126; rendering never mutates.
  bool clicked = false;
  autosave123::PromptAction123 clicked_action =
      autosave123::PromptAction123::Later;
  bool ok() const { return error.empty(); }
};

inline constexpr float kPromptCardWidth126 = 540.0f;

namespace detail {
inline ImVec4 token_color126(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
inline void begin_idle126(const char* name) {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos(
      ImVec2(display.x - 32.0f, display.y - 32.0f),
      ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(32.0f, 32.0f),
                           ImGuiCond_Always);
  const ImGuiWindowFlags idle_flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoNav |
      ImGuiWindowFlags_NoBackground |
      ImGuiWindowFlags_NoInputs;
  ImGui::Begin(name, nullptr, idle_flags);
  ImGui::End();
}
}  // namespace detail

// Draw the queue head's recovery card inside an
// already-begun ImGui frame: queue position,
// document title, the 123rd cut's comparison
// detail and meta lines, and the three actions.
// An empty queue draws no card and is not an
// error, but still Begins the idle window (the
// display-order guard). Themed from the 108
// tokens, no new colour.
inline std::string render_prompt_queue126(
    const Manager126& manager,
    const multidoc125::State125& tabs,
    const theme108::Theme& theme,
    i18n106::Language language, PromptProbe126* probe) {
  PromptProbe126 local;
  PromptProbe126& out = probe != nullptr ? *probe : local;
  out = PromptProbe126();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_prompt_queue126");
    return out.error;
  }
  out.error = validate_manager126(manager);
  if (!out.error.empty()) {
    detail::begin_idle126("###session_prompt126");
    return out.error;
  }
  out.error = multidoc125::validate_state125(tabs);
  if (!out.error.empty()) {
    detail::begin_idle126("###session_prompt126");
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    detail::begin_idle126("###session_prompt126");
    return out.error;
  }
  const Slot126* head = manager.prompt_head();
  if (head == nullptr) {
    detail::begin_idle126("###session_prompt126");
    return "";
  }
  const Copy126 copy = copy126(language);
  const autosave123::Copy123 autosave_copy =
      autosave123::copy123(language);
  const autosave123::RecoveryMeta123& meta =
      head->sched.prompt.meta;
  const autosave123::Comparison123& comparison =
      head->sched.prompt.comparison;
  out.doc_id = head->doc_id;
  out.queue_count = manager.prompt_queue.size();
  out.title = autosave_copy.title;
  out.detail = autosave_copy.detail_for(comparison.relation);
  out.queue_label = copy.queue_position(0, out.queue_count);
  const std::string display_title =
      tabs.find(head->doc_id) != nullptr
          ? multidoc125::display_title125(tabs, head->doc_id)
          : head->title;
  out.document_line =
      copy.document_label + ": " + display_title +
      (head->kind == SlotKind126::Untitled
           ? " (" + copy.untitled_label + ")"
           : "");
  const std::string project_line =
      autosave_copy.project_label + ": " + meta.project_name +
      " (" + meta.scene_file + ")";
  const std::string autosaved_line =
      autosave_copy.autosaved_label + ": " +
      autosave123::format_unix_utc123(meta.saved_unix);
  const std::string saved_line =
      autosave_copy.saved_label + ": " +
      (comparison.disk_unix >= 0
           ? autosave123::format_unix_utc123(
                 comparison.disk_unix)
           : autosave_copy.unknown_time);

  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float width =
      std::min(kPromptCardWidth126,
               std::max(280.0f, display.x - 32.0f));
  const float line = ImGui::GetTextLineHeight();
  const float text_width = width - 32.0f;
  const ImVec2 detail_size = ImGui::CalcTextSize(
      out.detail.c_str(), nullptr, false, text_width);
  float height = 16.0f + line;           // title
  height += 4.0f + line;                 // queue position
  height += 6.0f + detail_size.y;        // detail
  height += 6.0f + line * 4.0f + 8.0f;   // meta lines
  height += 10.0f + ImGui::GetFrameHeight();
  height += 16.0f;
  const float x = (display.x - width) * 0.5f;
  const float y = (display.y - height) * 0.5f;
  out.x0 = x;
  out.y0 = y;
  out.x1 = x + width;
  out.y1 = y + height;

  const ImVec4 card_bg = detail::token_color126(
      theme, theme108::Token::PanelAlt, theme108::gray(28));
  const ImVec4 card_edge = detail::token_color126(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color126(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color126(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color126(
      theme, theme108::Token::Warning, theme108::gray(184));

  ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(width, height),
                           ImGuiCond_Always);
  ImGui::PushStyleColor(ImGuiCol_WindowBg,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleColor(ImGuiCol_Border,
                        ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,
                      ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoNav |
      ImGuiWindowFlags_NoBackground;
  if (ImGui::Begin("###session_prompt126", nullptr, flags)) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName("###session_prompt126");
        window != nullptr)
      ImGui::BringWindowToDisplayFront(window);
    const ImVec2 actual_pos = ImGui::GetWindowPos();
    const ImVec2 actual_size = ImGui::GetWindowSize();
    out.x0 = actual_pos.x;
    out.y0 = actual_pos.y;
    out.x1 = actual_pos.x + actual_size.x;
    out.y1 = actual_pos.y + actual_size.y;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(x, y),
                        ImVec2(x + width, y + height),
                        ImGui::ColorConvertFloat4ToU32(card_bg),
                        6.0f);
    draw->AddRect(ImVec2(x, y),
                  ImVec2(x + width, y + height),
                  ImGui::ColorConvertFloat4ToU32(card_edge),
                  6.0f);
    draw->AddRectFilled(ImVec2(x, y),
                        ImVec2(x + 4.0f, y + height),
                        ImGui::ColorConvertFloat4ToU32(warning),
                        2.0f);
    float cursor_y = y + 16.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, text_color);
    ImGui::Text("%s", out.title.c_str());
    ImGui::PopStyleColor();
    cursor_y += line + 4.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, warning);
    ImGui::Text("%s", out.queue_label.c_str());
    ImGui::PopStyleColor();
    cursor_y += line + 6.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    ImGui::PushStyleColor(ImGuiCol_Text, secondary);
    ImGui::PushTextWrapPos(x + width - 16.0f);
    ImGui::TextWrapped("%s", out.detail.c_str());
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    cursor_y += detail_size.y + 6.0f;
    const std::string meta_lines[4] = {
        out.document_line, project_line, autosaved_line,
        saved_line};
    for (const std::string& meta_line : meta_lines) {
      ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
      ImGui::PushStyleColor(ImGuiCol_Text, secondary);
      ImGui::Text("%s", meta_line.c_str());
      ImGui::PopStyleColor();
      cursor_y += line + 2.0f;
    }
    cursor_y += 8.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    const autosave123::PromptAction123 actions[3] = {
        autosave123::PromptAction123::Recover,
        autosave123::PromptAction123::Discard,
        autosave123::PromptAction123::Later};
    for (int i = 0; i < 3; ++i) {
      if (i > 0) ImGui::SameLine();
      if (ImGui::Button(
              autosave_copy.action_label(actions[i]).c_str())) {
        out.clicked = true;
        out.clicked_action = actions[i];
      }
      const ImVec2 min = ImGui::GetItemRectMin();
      const ImVec2 max = ImGui::GetItemRectMax();
      if (actions[i] ==
          autosave123::PromptAction123::Recover) {
        out.recover_x0 = min.x;
        out.recover_y0 = min.y;
        out.recover_x1 = max.x;
        out.recover_y1 = max.y;
      } else if (actions[i] ==
                 autosave123::PromptAction123::Discard) {
        out.discard_x0 = min.x;
        out.discard_y0 = min.y;
        out.discard_x1 = max.x;
        out.discard_y1 = max.y;
      } else {
        out.later_x0 = min.x;
        out.later_y0 = min.y;
        out.later_x1 = max.x;
        out.later_y1 = max.y;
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
// (which needs an RHI device). Menu bar, the real
// tab bar strip, panels / viewport, status bar,
// the real toast stack and the real prompt-queue
// card last -- the order EditorApp::frame uses.
// Real window / real click / GPU NOT_VERIFIED.
struct WholeWindowProbe126 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  multidoc125::TabBarProbe125 tab_bar;
  PromptProbe126 prompt;
  toast120::OverlayProbe120 toast_overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window126(
    const Manager126& manager,
    const multidoc125::State125& tabs,
    toast120::ToastQueue120* toasts,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme, double now_s,
    WholeWindowProbe126* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe126 local;
  WholeWindowProbe126& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe126();
  if (toasts == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window126");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window126");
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
  const toast120::TickResult120 tick =
      toast120::tick120(toasts, now_s);
  if (!tick.ok()) {
    out.error = tick.error;
    return out.error;
  }

  const Copy126 session_copy =
      copy126(settings.language.current);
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
  std::string error = multidoc125::render_tab_bar125(
      tabs, theme, settings.language.current, menu_height,
      &out.tab_bar);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  const float body_top =
      menu_height + multidoc125::kTabBarHeight125;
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
  if (ImGui::Begin("Panels###panels126", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe126(manager, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, body_top),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport126", nullptr,
                   panel_flags)) {
    ImGui::TextWrapped("%s",
                       session_copy.session_restored.c_str());
    ImGui::Text("%s: %zu",
                session_copy.prompts_pending.c_str(),
                manager.prompt_queue.size());
    ImGui::TextWrapped("%s",
                       describe126(manager, registry).c_str());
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
  if (ImGui::Begin("StatusBar###status126", nullptr,
                   status_flags)) {
    ImGui::Text("Documents: %zu | Dirty: %zu | Theme: %s",
                tabs.docs.size(), tabs.dirty_count(),
                theme.name.c_str());
  }
  ImGui::End();

  error = toast120::render_overlay120(
      *toasts, theme, settings.language.current, now_s,
      &out.toast_overlay);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  error = render_prompt_queue126(manager, tabs, theme,
                                 settings.language.current,
                                 &out.prompt);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::session126
