#pragma once

// Shuttleforge editor, 116th cut B group
// (2026-12-27): undo history panel data layer
// + headless render. EditorApp already has a
// hand-written History window (shell
// PanelId::History, build_history_panel over
// CommandStack::undo_labels/redo_labels: text
// rows, Undo/Redo buttons, save-point line),
// and Details writeback (55th cut) has its own
// typed-snapshot undo stack. Neither can jump
// to an arbitrary point, and both discard the
// redo side silently when a new edit lands
// after an undo (CommandStack::execute clears
// redo; DetailsUndoStack only flags it
// invalidated). This layer is the missing
// model the panel rows should be drawn from:
//
//   1. Command-stack visualisation data: one
//      ordered entry list (seq, label, detail,
//      branch id, position), the current
//      position (cursor = applied count), and
//      undo/redo counts + next labels, plus a
//      save point with an explicit superseded
//      state. view116() is a pure snapshot;
//      the render body draws exactly it.
//   2. Jump-to undo/redo, transactional:
//      jump_to(target) reverts/applies step by
//      step; an illegal target (out of range,
//      unknown seq, retained-branch entry) is
//      refused by name with the state
//      untouched, and a step that fails midway
//      rolls the completed steps back in
//      reverse order so the cursor and the
//      document return to where they were
//      (named JumpStepFailedRolledBack). Only
//      if the rollback itself fails does the
//      cursor move to the actual position,
//      named JumpRollbackFailedPartial --
//      never a silent half-jump.
//   3. Branch marking, nothing silently
//      dropped: executing a new command while
//      redo entries exist moves that redo
//      suffix into a retained branch (branch
//      id, fork position, superseding label)
//      instead of clearing it. Retained
//      entries stay listed, marked, and are
//      refused by name if jumped to (they are
//      evidence, not a live timeline). A save
//      point inside the abandoned suffix is
//      marked superseded, not forgotten.
//      Capacity is a named refusal, not
//      eviction, for the same reason; the
//      only way history leaves is the explicit
//      reset_for_new_document116 confirm token,
//      which reports what it discarded.
//
// Registry decision (checked against the live
// registry before writing this): NOT
// registered as a 67th panel in this cut.
// The app registry is 66 (historical 65 of
// cuts 51-72 + settings111), and registering
// would ripple through registry73's
// kLastCut=111 gate, settings111's app
// registry / i18n table (112 entries, 66
// panel titles), the View menu and dock seed
// (66 items/entries), panels86 stub counting
// (0 of 66), cmdpalette114/115's 111-command
// catalog, and the count assertions of cuts
// 111-115 -- a mounting cut of its own, like
// 114 (data layer) before 115 (mounted).
// EditorApp's existing History window is a
// shell panel, not one of the 66, so this
// layer also does not double-register it.
// Counts therefore stay 66 everywhere; the
// tests assert registry / View menu / dock
// seed / i18n panel titles all still 66 and
// the candidate id absent. Mounting (swap
// build_history_panel onto this model +
// register 67 with the full ripple) is the
// named next step, not claimed here.
//
// Entries carry apply/revert callbacks
// returning "" or a named error; the
// execute_command116 adapter wraps a real
// wf::editor::Command + EditorDocument, so
// document edits keep one path. A failed
// apply on execute leaves the redo suffix
// un-branched and the cursor untouched.
//
// Update (117th cut): the mounting cut landed --
// editor_undohistory117.h registers this panel as
// the 67th app-registry panel and EditorApp draws
// this body over its live command timeline. The
// counts and flags in this header stay scoped to
// the 116th cut as written; the 117 layer carries
// the current counts.
//
// Honest gaps at this cut: not mounted in EditorApp (the
// shell History window still draws
// CommandStack labels), real window / real
// click / GPU upload NOT_VERIFIED (injected
// ImGui IO only), retained branches are not
// re-appliable and not persisted to disk,
// zh panel copy not authored (no i18n106
// entry while unregistered; the atlas would
// need the new codepoints merged). A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including
// this header needs the vendored ImGui
// include path; only .cpp files and tests
// include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below
// 15.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/commands.h"

namespace wf::editor::undohistory116 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kBranchRetained = true;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

// Candidate id for the future mounting cut;
// deliberately absent from the 66-panel app
// registry at this cut (asserted in tests).
inline constexpr const char* kCandidatePanelId =
    "undo_history";
inline constexpr std::size_t kAppPanelCount116 = 66;
inline constexpr std::size_t kDefaultCapacity116 = 512;
inline constexpr std::size_t kMaxLabelLength116 = 96;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("UndoHistory116:") + name + ":" + ctx;
}
}  // namespace detail

enum class EntryState116 {
  Applied,
  RedoAvailable,
  BranchRetained
};

inline const char* entry_state_name116(EntryState116 state) {
  switch (state) {
    case EntryState116::Applied: return "applied";
    case EntryState116::RedoAvailable: return "redo";
    case EntryState116::BranchRetained: return "branch";
  }
  return "unknown";
}

struct Entry116 {
  std::uint64_t seq = 0;
  std::string label;
  std::string detail;
  std::uint64_t branch_id = 0;
  // Position on the live timeline when pushed;
  // retained entries keep their fork-relative
  // position from the abandoned suffix.
  std::size_t position = 0;
  std::function<std::string()> apply;
  std::function<std::string()> revert;
};

struct Branch116 {
  std::uint64_t branch_id = 0;
  // Cursor position where the timeline forked.
  std::size_t fork_position = 0;
  std::string superseded_by;
  std::vector<Entry116> entries;
  bool retained = true;
};

struct Result116 {
  std::string error;
  std::size_t from_cursor = 0;
  std::size_t to_cursor = 0;
  std::size_t steps = 0;
  bool branch_created = false;
  std::uint64_t branch_id = 0;
  std::size_t retained_count = 0;
  bool ok() const { return error.empty(); }
};

struct Row116 {
  std::uint64_t seq = 0;
  std::string label;
  std::string detail;
  std::uint64_t branch_id = 0;
  std::size_t position = 0;
  EntryState116 state = EntryState116::Applied;
  bool is_current = false;
  bool is_save_point = false;
  // jump_to argument for live rows; -1 for
  // retained-branch rows (refused by name).
  long long jump_target = -1;
};

struct View116 {
  std::vector<Row116> rows;
  std::vector<Row116> branch_rows;
  std::size_t cursor = 0;
  std::size_t total = 0;
  std::size_t undo_count = 0;
  std::size_t redo_count = 0;
  std::size_t branch_count = 0;
  std::size_t retained_count = 0;
  bool can_undo = false;
  bool can_redo = false;
  std::string undo_label;
  std::string redo_label;
  std::string current_label;
  bool save_valid = false;
  bool save_superseded = false;
  long long saved_cursor = -1;
  bool dirty = false;
};

class History116 {
 public:
  explicit History116(
      std::size_t capacity = kDefaultCapacity116)
      : capacity_(capacity) {}

  std::size_t capacity() const { return capacity_; }
  std::size_t cursor() const { return cursor_; }
  std::size_t total() const { return entries_.size(); }
  std::size_t undo_count() const { return cursor_; }
  std::size_t redo_count() const {
    return entries_.size() - cursor_;
  }
  bool can_undo() const { return cursor_ > 0; }
  bool can_redo() const { return cursor_ < entries_.size(); }
  std::size_t branch_count() const { return branches_.size(); }
  std::size_t retained_count() const {
    std::size_t count = 0;
    for (const Branch116& branch : branches_)
      count += branch.entries.size();
    return count;
  }
  const std::string& last_status() const {
    return last_status_;
  }
  bool save_valid() const { return save_valid_; }
  bool save_superseded() const { return save_superseded_; }
  bool dirty() const {
    return save_superseded_ ||
           static_cast<long long>(cursor_) != saved_cursor_;
  }

  // Execute one new command. Apply runs first:
  // a failed apply changes nothing (the redo
  // suffix is not branched away for a command
  // that never landed). On success with redo
  // entries present, the suffix is retained as
  // a marked branch, then the entry is pushed
  // on a fresh branch id.
  Result116 execute(std::string label, std::string detail,
                    std::function<std::string()> apply,
                    std::function<std::string()> revert) {
    Result116 out;
    out.from_cursor = cursor_;
    out.to_cursor = cursor_;
    if (label.empty() || label.size() > kMaxLabelLength116) {
      out.error = detail::err(
          "LabelInvalidRefused",
          "label_length=" + std::to_string(label.size()));
      last_status_ = out.error;
      return out;
    }
    if (!apply || !revert) {
      out.error = detail::err("CallbackMissingRefused",
                              "label=" + label);
      last_status_ = out.error;
      return out;
    }
    if (capacity_ == 0 ||
        entries_.size() + retained_count() + 1 > capacity_) {
      out.error = detail::err(
          "CapacityRefused",
          "capacity=" + std::to_string(capacity_) +
              " live=" + std::to_string(entries_.size()) +
              " retained=" +
              std::to_string(retained_count()) +
              " label=" + label);
      last_status_ = out.error;
      return out;
    }
    const std::string applied = apply();
    if (!applied.empty()) {
      out.error = detail::err("ExecuteApplyFailed",
                              "label=" + label + ":" + applied);
      last_status_ = out.error;
      return out;
    }
    if (can_redo()) {
      Branch116 branch;
      branch.branch_id = entries_[cursor_].branch_id;
      branch.fork_position = cursor_;
      branch.superseded_by = label;
      for (std::size_t i = cursor_; i < entries_.size(); ++i)
        branch.entries.push_back(std::move(entries_[i]));
      out.branch_created = true;
      out.branch_id = branch.branch_id;
      out.retained_count = branch.entries.size();
      branches_.push_back(std::move(branch));
      entries_.resize(cursor_);
      current_branch_ = next_branch_++;
      if (save_valid_ &&
          saved_cursor_ >
              static_cast<long long>(cursor_)) {
        save_valid_ = false;
        save_superseded_ = true;
      }
    }
    Entry116 entry;
    entry.seq = next_seq_++;
    entry.label = label;
    entry.detail = std::move(detail);
    entry.branch_id = current_branch_;
    entry.position = cursor_;
    entry.apply = std::move(apply);
    entry.revert = std::move(revert);
    entries_.push_back(std::move(entry));
    ++cursor_;
    out.to_cursor = cursor_;
    out.steps = 1;
    last_status_ = "executed:" + label;
    return out;
  }

  Result116 undo() {
    if (!can_undo()) {
      Result116 out;
      out.from_cursor = cursor_;
      out.to_cursor = cursor_;
      out.error = detail::err(
          "UndoEmptyRefused",
          "cursor=0 total=" + std::to_string(total()));
      last_status_ = out.error;
      return out;
    }
    return jump_to(cursor_ - 1);
  }

  Result116 redo() {
    if (!can_redo()) {
      Result116 out;
      out.from_cursor = cursor_;
      out.to_cursor = cursor_;
      out.error = detail::err(
          retained_count() > 0
              ? "RedoUnavailableBranchRetainedRefused"
              : "RedoEmptyRefused",
          "cursor=" + std::to_string(cursor_) +
              " total=" + std::to_string(total()) +
              " retained=" +
              std::to_string(retained_count()));
      last_status_ = out.error;
      return out;
    }
    return jump_to(cursor_ + 1);
  }

  // Transactional jump. Illegal targets refuse
  // by name before anything moves; a failing
  // step rolls completed steps back.
  Result116 jump_to(std::size_t target) {
    Result116 out;
    out.from_cursor = cursor_;
    out.to_cursor = cursor_;
    if (target > entries_.size()) {
      out.error = detail::err(
          "JumpTargetOutOfRangeRefused",
          "target=" + std::to_string(target) +
              " total=" + std::to_string(total()) +
              " cursor=" + std::to_string(cursor_));
      last_status_ = out.error;
      return out;
    }
    if (target == cursor_) {
      last_status_ = "already_at_target:" +
                     std::to_string(target);
      return out;
    }
    const bool forward = target > cursor_;
    std::size_t done = 0;
    std::string failure;
    std::string failed_label;
    while (cursor_ != target) {
      Entry116& entry =
          forward ? entries_[cursor_] : entries_[cursor_ - 1];
      const std::string step_error =
          forward ? entry.apply() : entry.revert();
      if (!step_error.empty()) {
        failure = step_error;
        failed_label = entry.label;
        break;
      }
      cursor_ = forward ? cursor_ + 1 : cursor_ - 1;
      ++done;
    }
    if (failure.empty()) {
      out.to_cursor = cursor_;
      out.steps = done;
      last_status_ = std::string(forward ? "redo_jump:" : "undo_jump:") +
                     std::to_string(out.from_cursor) + "->" +
                     std::to_string(cursor_);
      return out;
    }
    // Roll the completed steps back, reverse
    // direction, so cursor and document return
    // to the pre-jump state.
    std::string rollback_failure;
    while (done > 0) {
      Entry116& entry =
          forward ? entries_[cursor_ - 1] : entries_[cursor_];
      const std::string step_error =
          forward ? entry.revert() : entry.apply();
      if (!step_error.empty()) {
        rollback_failure = step_error;
        break;
      }
      cursor_ = forward ? cursor_ - 1 : cursor_ + 1;
      --done;
    }
    out.steps = 0;
    out.to_cursor = cursor_;
    if (rollback_failure.empty()) {
      out.error = detail::err(
          "JumpStepFailedRolledBack",
          "label=" + failed_label + ":" + failure +
              " cursor=" + std::to_string(cursor_));
    } else {
      out.error = detail::err(
          "JumpRollbackFailedPartial",
          "label=" + failed_label + ":" + failure +
              " rollback=" + rollback_failure +
              " cursor=" + std::to_string(cursor_) +
              " from=" + std::to_string(out.from_cursor));
    }
    last_status_ = out.error;
    return out;
  }

  // Jump so the named live entry is the current
  // (last applied) one. Retained-branch and
  // unknown seqs refuse by name, state intact.
  Result116 jump_to_entry(std::uint64_t seq) {
    for (std::size_t i = 0; i < entries_.size(); ++i)
      if (entries_[i].seq == seq) return jump_to(i + 1);
    for (const Branch116& branch : branches_)
      for (const Entry116& entry : branch.entries)
        if (entry.seq == seq) {
          Result116 out;
          out.from_cursor = cursor_;
          out.to_cursor = cursor_;
          out.error = detail::err(
              "BranchEntryNotJumpableRefused",
              "seq=" + std::to_string(seq) +
                  " label=" + entry.label +
                  " branch=" +
                  std::to_string(branch.branch_id) +
                  " fork=" +
                  std::to_string(branch.fork_position) +
                  " retained=true");
          last_status_ = out.error;
          return out;
        }
    Result116 out;
    out.from_cursor = cursor_;
    out.to_cursor = cursor_;
    out.error = detail::err("JumpEntryUnknownRefused",
                            "seq=" + std::to_string(seq) +
                                " total=" +
                                std::to_string(total()));
    last_status_ = out.error;
    return out;
  }

  void mark_saved() {
    saved_cursor_ = static_cast<long long>(cursor_);
    save_valid_ = true;
    save_superseded_ = false;
    last_status_ = "saved_at:" + std::to_string(cursor_);
  }

  // The only discard path: explicit confirm
  // token, reports live + retained counts it
  // dropped. Anything else refuses by name.
  Result116 reset_for_new_document116(
      const std::string& confirm) {
    Result116 out;
    out.from_cursor = cursor_;
    if (confirm != "discard_all_history") {
      out.to_cursor = cursor_;
      out.error = detail::err(
          "ResetConfirmRefused",
          "live=" + std::to_string(total()) +
              " retained=" +
              std::to_string(retained_count()));
      last_status_ = out.error;
      return out;
    }
    out.retained_count = retained_count();
    out.steps = entries_.size();
    entries_.clear();
    branches_.clear();
    cursor_ = 0;
    current_branch_ = next_branch_++;
    saved_cursor_ = 0;
    save_valid_ = true;
    save_superseded_ = false;
    out.to_cursor = 0;
    last_status_ = "reset_for_new_document";
    return out;
  }

  View116 view() const {
    View116 out;
    out.cursor = cursor_;
    out.total = entries_.size();
    out.undo_count = undo_count();
    out.redo_count = redo_count();
    out.branch_count = branches_.size();
    out.retained_count = retained_count();
    out.can_undo = can_undo();
    out.can_redo = can_redo();
    if (can_undo()) {
      out.undo_label = entries_[cursor_ - 1].label;
      out.current_label = out.undo_label;
    }
    if (can_redo()) out.redo_label = entries_[cursor_].label;
    out.save_valid = save_valid_;
    out.save_superseded = save_superseded_;
    out.saved_cursor = saved_cursor_;
    out.dirty = dirty();
    for (std::size_t i = 0; i < entries_.size(); ++i) {
      Row116 row;
      row.seq = entries_[i].seq;
      row.label = entries_[i].label;
      row.detail = entries_[i].detail;
      row.branch_id = entries_[i].branch_id;
      row.position = i;
      row.state = i < cursor_ ? EntryState116::Applied
                              : EntryState116::RedoAvailable;
      row.is_current = cursor_ > 0 && i == cursor_ - 1;
      row.is_save_point =
          save_valid_ &&
          saved_cursor_ == static_cast<long long>(i + 1);
      row.jump_target = static_cast<long long>(i + 1);
      out.rows.push_back(std::move(row));
    }
    for (const Branch116& branch : branches_)
      for (const Entry116& entry : branch.entries) {
        Row116 row;
        row.seq = entry.seq;
        row.label = entry.label;
        row.detail = entry.detail;
        row.branch_id = branch.branch_id;
        row.position = entry.position;
        row.state = EntryState116::BranchRetained;
        row.jump_target = -1;
        out.branch_rows.push_back(std::move(row));
      }
    return out;
  }

  std::string validate() const {
    if (cursor_ > entries_.size())
      return detail::err("CursorOutOfRange",
                         "cursor=" + std::to_string(cursor_));
    std::vector<std::uint64_t> seqs;
    for (const Entry116& entry : entries_) {
      if (entry.label.empty() || !entry.apply || !entry.revert)
        return detail::err("EntryInvalid",
                           "seq=" + std::to_string(entry.seq));
      seqs.push_back(entry.seq);
    }
    for (const Branch116& branch : branches_) {
      if (!branch.retained || branch.entries.empty())
        return detail::err(
            "BranchInvalid",
            "branch=" + std::to_string(branch.branch_id));
      for (const Entry116& entry : branch.entries)
        seqs.push_back(entry.seq);
    }
    for (std::size_t i = 0; i < seqs.size(); ++i)
      for (std::size_t j = i + 1; j < seqs.size(); ++j)
        if (seqs[i] == seqs[j])
          return detail::err(
              "DuplicateSeq", "seq=" + std::to_string(seqs[i]));
    return "";
  }

 private:
  std::size_t capacity_;
  std::vector<Entry116> entries_;
  std::vector<Branch116> branches_;
  std::size_t cursor_ = 0;
  std::uint64_t next_seq_ = 1;
  std::uint64_t current_branch_ = 1;
  std::uint64_t next_branch_ = 2;
  long long saved_cursor_ = 0;
  bool save_valid_ = true;
  bool save_superseded_ = false;
  std::string last_status_ = "initial";
};

// Adapter: a real editor Command over a real
// document, one path with the rest of the
// editor. Null command/document refuse by
// name before anything is applied.
inline Result116 execute_command116(
    History116* history, std::unique_ptr<Command> command,
    EditorDocument* document, std::string detail = "") {
  Result116 out;
  if (history == nullptr || command == nullptr ||
      document == nullptr) {
    out.error = detail::err(
        "CommandAdapterNullRefused",
        std::string("history=") +
            (history != nullptr ? "set" : "null") +
            " command=" +
            (command != nullptr ? "set" : "null") +
            " document=" +
            (document != nullptr ? "set" : "null"));
    return out;
  }
  std::shared_ptr<Command> shared(std::move(command));
  std::string label = shared->label();
  if (label.size() > kMaxLabelLength116) {
    // A long object name must not make the edit
    // itself refuse (117th cut EditorApp timeline):
    // truncate the row label, disclose it in the
    // detail, keep the command untouched.
    if (!detail.empty()) detail += " ";
    detail += "label_truncated_from=" +
              std::to_string(label.size());
    label.resize(kMaxLabelLength116);
  }
  return history->execute(
      label, std::move(detail),
      [shared, document]() -> std::string {
        const Status status = shared->apply(*document);
        return status.ok() ? std::string()
                           : status.error().message;
      },
      [shared, document]() -> std::string {
        const Status status = shared->revert(*document);
        return status.ok() ? std::string()
                           : status.error().message;
      });
}

inline std::string describe116(const History116& history) {
  const View116 view = history.view();
  return "UndoHistory116 cursor=" +
         std::to_string(view.cursor) +
         " total=" + std::to_string(view.total) +
         " undo=" + std::to_string(view.undo_count) +
         " redo=" + std::to_string(view.redo_count) +
         " branches=" + std::to_string(view.branch_count) +
         " retained=" + std::to_string(view.retained_count) +
         " dirty=" + (view.dirty ? "true" : "false") +
         " save_superseded=" +
         (view.save_superseded ? "true" : "false") +
         " panels=" + std::to_string(kAppPanelCount116) +
         " registered=false mounted=false"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Headless render ------------------------------
// Body drawn inside a caller-begun window; the
// same body a mounted panel would use. Rows
// are Selectables: clicking a live row jumps
// to it (transactional, refusal named in the
// status line), the initial-state row jumps
// to 0, retained-branch rows are disabled
// text with their branch mark. Probe records
// row rects so injected clicks can be aimed.
struct RowRect116 {
  long long jump_target = -1;
  float x0 = 0.0f;
  float y0 = 0.0f;
  float x1 = 0.0f;
  float y1 = 0.0f;
};

struct Probe116 {
  std::string error;
  int rows_drawn = 0;
  int branch_rows_drawn = 0;
  int applied_rows = 0;
  int redo_rows = 0;
  int current_rows = 0;
  bool undo_enabled = false;
  bool redo_enabled = false;
  std::vector<RowRect116> row_rects;
  bool ok() const { return error.empty(); }
};


// Body copy, English by default (116th cut). The
// 117th cut mounting layer passes localized copy
// (zh body labels whose codepoints merge into the
// UiContext CJK atlas through
// i18n106::authored_undohistory_zh_copy106) and a
// footer naming the current registry state; the
// default footer stays the 116th cut's scoped
// truth. Format fields keep their %zu/%s slots.
struct Copy116 {
  std::string header = "Undo History";
  std::string undo_button = "Undo";
  std::string redo_button = "Redo";
  std::string unsaved = "Unsaved changes";
  std::string saved = "Saved";
  std::string initial_state = "(initial state)";
  std::string saved_mark = "  --- saved ---";
  std::string redo_mark = "  (redo)";
  std::string no_edits = "(no edits yet)";
  std::string save_superseded =
      "(save point superseded by branch)";
  // %zu branches, %zu entries.
  std::string retained_header =
      "Retained branches (%zu, %zu entries, not "
      "jumpable)";
  // [branch b%llu] label (retained)
  std::string branch_mark = "branch";
  std::string retained_mark = "(retained)";
  std::string status_prefix = "status: ";
  std::string footer =
      "panels=66 registered=false mounted=false "
      "real_window=NOT_VERIFIED";
};

inline std::string render_history_body116(
    History116* history, Probe116* probe,
    const Copy116& copy = Copy116()) {
  Probe116 local;
  Probe116& out = probe != nullptr ? *probe : local;
  out = Probe116();
  if (history == nullptr) {
    out.error =
        detail::err("NullTarget", "render_history_body116");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_history_body116");
    return out.error;
  }
  const std::string valid = history->validate();
  if (!valid.empty()) {
    out.error = valid;
    return out.error;
  }
  const View116 view = history->view();
  out.undo_enabled = view.can_undo;
  out.redo_enabled = view.can_redo;

  ImGui::Text("%s  cursor %zu / %zu  undo %zu  redo %zu",
              copy.header.c_str(), view.cursor, view.total,
              view.undo_count, view.redo_count);
  ImGui::BeginDisabled(!view.can_undo);
  if (ImGui::Button(copy.undo_button.c_str())) (void)history->undo();
  ImGui::EndDisabled();
  ImGui::SameLine();
  ImGui::BeginDisabled(!view.can_redo);
  if (ImGui::Button(copy.redo_button.c_str())) (void)history->redo();
  ImGui::EndDisabled();
  ImGui::SameLine();
  ImGui::Text("%s", view.dirty ? copy.unsaved.c_str()
                               : copy.saved.c_str());
  ImGui::Separator();

  // Initial-state row: jump target 0.
  {
    const bool selected = view.cursor == 0;
    const std::string text =
        std::string(selected ? "> " : "  ") +
        copy.initial_state +
        (view.save_valid && view.saved_cursor == 0
             ? copy.saved_mark
             : std::string());
    if (ImGui::Selectable(text.c_str(), selected))
      (void)history->jump_to(0);
    RowRect116 rect;
    rect.jump_target = 0;
    rect.x0 = ImGui::GetItemRectMin().x;
    rect.y0 = ImGui::GetItemRectMin().y;
    rect.x1 = ImGui::GetItemRectMax().x;
    rect.y1 = ImGui::GetItemRectMax().y;
    out.row_rects.push_back(rect);
  }
  for (const Row116& row : view.rows) {
    std::string text = row.is_current ? "> " : "  ";
    text += std::to_string(row.position + 1) + ". " + row.label;
    if (!row.detail.empty()) text += "  (" + row.detail + ")";
    text += "  [b" + std::to_string(row.branch_id) + "]";
    if (row.state == EntryState116::RedoAvailable)
      text += copy.redo_mark;
    if (row.is_save_point) text += copy.saved_mark;
    text += "###hist116_" + std::to_string(row.seq);
    if (row.state == EntryState116::RedoAvailable)
      ImGui::PushStyleColor(
          ImGuiCol_Text,
          ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    if (ImGui::Selectable(text.c_str(), row.is_current))
      (void)history->jump_to(
          static_cast<std::size_t>(row.jump_target));
    if (row.state == EntryState116::RedoAvailable)
      ImGui::PopStyleColor();
    RowRect116 rect;
    rect.jump_target = row.jump_target;
    rect.x0 = ImGui::GetItemRectMin().x;
    rect.y0 = ImGui::GetItemRectMin().y;
    rect.x1 = ImGui::GetItemRectMax().x;
    rect.y1 = ImGui::GetItemRectMax().y;
    out.row_rects.push_back(rect);
    ++out.rows_drawn;
    if (row.state == EntryState116::Applied) ++out.applied_rows;
    if (row.state == EntryState116::RedoAvailable)
      ++out.redo_rows;
    if (row.is_current) ++out.current_rows;
  }
  if (view.rows.empty())
    ImGui::TextDisabled("%s", copy.no_edits.c_str());
  if (view.save_superseded)
    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f),
                       "%s", copy.save_superseded.c_str());
  if (!view.branch_rows.empty()) {
    ImGui::Separator();
    ImGui::Text(copy.retained_header.c_str(),
                view.branch_count, view.retained_count);
    for (const Row116& row : view.branch_rows) {
      ImGui::TextDisabled("  [%s b%llu] %s  %s",
                          copy.branch_mark.c_str(),
                          static_cast<unsigned long long>(
                              row.branch_id),
                          row.label.c_str(),
                          copy.retained_mark.c_str());
      ++out.branch_rows_drawn;
    }
  }
  ImGui::Separator();
  ImGui::TextWrapped("%s%s", copy.status_prefix.c_str(),
                     history->last_status().c_str());
  ImGui::TextDisabled("%s", copy.footer.c_str());
  return "";
}

inline std::string render_history_window116(
    History116* history, Probe116* probe, bool* open) {
  if (history == nullptr)
    return detail::err("NullTarget",
                       "render_history_window116");
  if (ImGui::GetCurrentContext() == nullptr)
    return detail::err("NoImGuiContextRefused",
                       "render_history_window116");
  std::string error;
  if (ImGui::Begin("Undo History###undo_history116", open,
                   ImGuiWindowFlags_NoCollapse)) {
    error = render_history_body116(history, probe);
  } else if (probe != nullptr) {
    *probe = Probe116();
  }
  ImGui::End();
  return error;
}

}  // namespace wf::editor::undohistory116
