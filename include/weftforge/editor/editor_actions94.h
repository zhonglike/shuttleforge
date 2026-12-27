#pragma once

// Shuttleforge editor ninety-fourth cut B group
// (2026-12-26): real backends for the eight shortcut
// actions dispatch93 (ninety-third cut) had to refuse
// by name for lack of a backend --
//
//   save_scene_as   file-dialog data layer: scene path
//                   validation, .wfscene extension,
//                   overwrite-confirmation gate, and a
//                   write plan EditorApp executes with
//                   the core atomic writer
//                   (tmp+fsync+rename) over the real
//                   serialized scene document. The
//                   native OS file dialog itself does
//                   not exist yet: NOT_VERIFIED, never
//                   faked; the session state machine is
//                   what a dialog would drive.
//   play_in_editor  play state machine over the
//   stop_play       viewport shell::PlayMode plus the
//                   sequencer56 transport; illegal
//                   edges refuse by name. No PIE
//                   runtime/game simulation runs:
//                   NOT_VERIFIED, disclosed in every
//                   status line.
//   import_content  import55 queue session: enqueue /
//                   drain with per-item failure
//                   isolation (a bad pack fails alone,
//                   later items still process). Ready
//                   means validated+planned, exactly as
//                   import55 defines it; no real
//                   unpack/register importer runs.
//   add_node        blueprint56 palette add: kind
//                   validation, duplicate-title
//                   refusal for explicit titles,
//                   deterministic unique auto titles,
//                   cascade placement, post-add graph
//                   validation with rollback. AICL
//                   script nodes need a script path and
//                   refuse by name here; A3 stays
//                   unauthorized, no AiPolicy widened.
//   sequencer_      keyframe at the (frame-snapped)
//   keyframe        playhead on the deterministic clip
//                   under it, value sampled from the
//                   channel curve so the key preserves
//                   the authored shape; a duplicate
//                   time refuses by name (sequencer56).
//   find_in_text    find session over Outliner objects
//                   and Content paths (case-insensitive
//                   substring), next/previous cycling;
//                   EditorApp locates the match
//                   (selection + camera / asset search).
//   reset_details   focused Details field back to its
//                   document.h default, planned here
//                   and applied by EditorApp through
//                   the command stack, so undo restores
//                   the pre-reset value. Read-only /
//                   unknown / absent-component /
//                   no-default / already-default /
//                   locked all refuse by name.
//
// Caliber: header-only data layer over the real
// in-memory backends (SceneObject, SequencerPanel,
// NodeGraph, ImportQueue, PlayMode); file IO stays
// with the caller (EditorApp owns the atomic write).
// Real-window GUI, real clicks/key presses and the
// native file dialog are NOT_VERIFIED (development
// VM has no DISPLAY). A3 unauthorized.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_content_import55.h"
#include "weftforge/editor/editor_details_extract53.h"
#include "weftforge/editor/editor_node_graph56.h"
#include "weftforge/editor/editor_sequencer_panel56.h"
#include "weftforge/editor/editor_shell.h"

namespace wf::editor::actions94 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kNativeFileDialogVerified = false;
inline constexpr bool kPieRuntimeVerified = false;
inline constexpr bool kA3OnlineAuthorized = false;
inline constexpr bool kAiPolicyWidened = false;

// The eight actions this cut gives a backend. The
// dispatch93 coverage table must list exactly these
// as real actions (checked by test_editor94).
inline constexpr const char* kBackendActions94[] = {
    "save_scene_as", "play_in_editor", "stop_play",
    "import_content", "add_node", "sequencer_keyframe",
    "find_in_text", "reset_details",
};
inline bool is_backend_action94(const std::string& action_id) {
  for (const char* id : kBackendActions94)
    if (action_id == id) return true;
  return false;
}

struct ActionResult94 {
  std::string error;    // "" when the action ran
  std::string message;  // status-bar line when it ran
  bool ok() const { return error.empty(); }
};

// ---------------------------------------------------------------------------
// save_scene_as: file-dialog data layer
// ---------------------------------------------------------------------------

inline constexpr const char* kSceneExtension = ".wfscene";

// Fold native Windows separators to the canonical
// forward-slash form every path in this layer is
// stored/compared in (recent118 precedent). A native
// dialog / temp_directory_path().string() on Windows
// yields backslashes; refusing them made save-as
// unusable there (Windows-host probe6 editor94). Folding
// happens before validation, so "..\\escape" still
// refuses as a dotdot component below.
inline std::string normalize_scene_path(
    const std::string& path) {
  std::string folded = path;
  for (char& c : folded)
    if (c == '\\') c = '/';
  return folded;
}

// "" when `path` (canonical forward-slash form; see
// normalize_scene_path) may be a save-as target.
// Relative and absolute paths are both allowed (a
// native dialog returns absolute; the proposal is
// project-relative); ".." components, backslashes,
// control characters, a missing/wrong extension and
// an empty stem refuse by name. Extension match is
// case-insensitive.
inline std::string validate_scene_path(const std::string& path) {
  if (path.empty()) return "SaveAsPathEmpty";
  for (char c : path) {
    if (static_cast<unsigned char>(c) < 0x20)
      return "SaveAsPathInvalid:reason=control_char:path=" + path;
  }
  if (path.find('\\') != std::string::npos)
    return "SaveAsPathInvalid:reason=backslash:path=" + path;
  if (path.back() == '/')
    return "SaveAsPathInvalid:reason=trailing_slash:path=" + path;
  std::size_t pos = 0;
  while (pos <= path.size()) {
    const std::size_t slash = path.find('/', pos);
    const std::string part = path.substr(
        pos, slash == std::string::npos ? std::string::npos
                                        : slash - pos);
    if (part == "..")
      return "SaveAsPathInvalid:reason=dotdot:path=" + path;
    if (part.empty() && pos != 0)
      return "SaveAsPathInvalid:reason=empty_component:path=" +
             path;
    if (slash == std::string::npos) break;
    pos = slash + 1;
  }
  const std::string lower = shell::lower_ascii(path);
  const std::string ext = kSceneExtension;
  if (lower.size() <= ext.size() ||
      lower.compare(lower.size() - ext.size(), ext.size(), ext) !=
          0)
    return "SaveAsExtensionInvalid:path=" + path +
           ":expected=" + ext;
  const std::size_t slash = path.rfind('/');
  const std::string base = slash == std::string::npos
                               ? path
                               : path.substr(slash + 1);
  if (base.size() <= ext.size())
    return "SaveAsPathInvalid:reason=empty_stem:path=" + path;
  return "";
}

inline std::string scene_basename(const std::string& path) {
  const std::string folded = normalize_scene_path(path);
  const std::size_t slash = folded.rfind('/');
  return slash == std::string::npos
             ? folded
             : folded.substr(slash + 1);
}
inline std::string scene_directory(const std::string& path) {
  const std::string folded = normalize_scene_path(path);
  const std::size_t slash = folded.rfind('/');
  if (slash == std::string::npos) return "";
  if (slash == 0) return "/";
  return folded.substr(0, slash);
}

// Default proposal for the dialog: "<stem>_copy.wfscene"
// beside the current scene, so confirming without
// typing never targets the current file itself.
inline std::string save_as_proposal(
    const std::string& current_scene_path) {
  const std::string dir = scene_directory(current_scene_path);
  std::string base = scene_basename(current_scene_path);
  const std::string lower = shell::lower_ascii(base);
  const std::string ext = kSceneExtension;
  if (lower.size() > ext.size() &&
      lower.compare(lower.size() - ext.size(), ext.size(), ext) ==
          0)
    base = base.substr(0, base.size() - ext.size());
  if (base.empty()) base = "scene";
  const std::string name = base + "_copy" + ext;
  if (dir.empty()) return name;
  if (dir == "/") return "/" + name;
  return dir + "/" + name;
}

enum class SaveAsState {
  Idle,
  AwaitingPath,        // dialog open, no target chosen yet
  AwaitingOverwrite,   // target exists, confirmation pending
};
inline const char* save_as_state_name(SaveAsState s) {
  switch (s) {
    case SaveAsState::Idle: return "idle";
    case SaveAsState::AwaitingPath: return "awaiting_path";
    case SaveAsState::AwaitingOverwrite:
      return "awaiting_overwrite";
  }
  return "unknown";
}

struct SaveAsPlan {
  std::string error;  // "" when the write may proceed
  std::string path;   // validated target
  std::string directory;
  std::string file_name;
  bool overwrites_existing = false;
  bool ok() const { return error.empty(); }
};

// Save-as session: the state machine a native dialog
// (NOT_VERIFIED, does not exist yet) or the programmatic
// EditorApp API drives. The caller stats the target and
// reports `target_exists`; this layer never touches the
// filesystem and never silently overwrites.
class SaveAsSession {
 public:
  SaveAsState state() const { return state_; }
  const std::string& proposal() const { return proposal_; }
  const std::string& pending_path() const { return pending_path_; }
  const std::string& current_scene_path() const {
    return current_scene_path_;
  }

  // Open the dialog state seeded from the current scene
  // path. Opening twice refuses by name (the first
  // session is preserved, not silently reseeded).
  ActionResult94 begin(const std::string& current_scene_path) {
    ActionResult94 out;
    if (state_ != SaveAsState::Idle) {
      out.error = "SaveAsAlreadyOpen:state=" +
                  std::string(save_as_state_name(state_)) +
                  ":pending=" + pending_path_;
      return out;
    }
    const std::string folded =
        normalize_scene_path(current_scene_path);
    const std::string invalid = validate_scene_path(folded);
    if (!invalid.empty()) {
      out.error = "SaveAsCurrentSceneInvalid:" + invalid;
      return out;
    }
    current_scene_path_ = folded;
    proposal_ = save_as_proposal(folded);
    pending_path_.clear();
    state_ = SaveAsState::AwaitingPath;
    out.message = "Save As: awaiting path (proposal=" + proposal_ +
                  "; native file dialog NOT_VERIFIED)";
    return out;
  }

  // Choose a target. An existing target without explicit
  // overwrite confirmation moves to AwaitingOverwrite
  // and refuses by name; nothing is written.
  SaveAsPlan confirm(const std::string& path, bool target_exists,
                     bool overwrite_confirmed) {
    SaveAsPlan plan;
    if (state_ == SaveAsState::Idle) {
      plan.error = "SaveAsNotOpen:no_dialog_session";
      return plan;
    }
    const std::string folded = normalize_scene_path(path);
    plan.error = validate_scene_path(folded);
    if (!plan.error.empty()) return plan;
    if (target_exists && !overwrite_confirmed) {
      pending_path_ = folded;
      state_ = SaveAsState::AwaitingOverwrite;
      plan.error = "SaveAsOverwriteConfirmationRequired:path=" +
                   folded + ":existing_file_preserved";
      return plan;
    }
    plan.path = folded;
    plan.directory = scene_directory(folded);
    plan.file_name = scene_basename(folded);
    plan.overwrites_existing = target_exists;
    pending_path_ = folded;
    return plan;
  }

  // Confirm overwriting the pending existing target.
  SaveAsPlan confirm_overwrite(bool target_still_exists) {
    SaveAsPlan plan;
    if (state_ != SaveAsState::AwaitingOverwrite) {
      plan.error = "SaveAsNoOverwritePending:state=" +
                   std::string(save_as_state_name(state_));
      return plan;
    }
    plan.path = pending_path_;
    plan.directory = scene_directory(pending_path_);
    plan.file_name = scene_basename(pending_path_);
    plan.overwrites_existing = target_still_exists;
    return plan;
  }

  // Caller wrote the plan atomically; close the session
  // and adopt the target as the current scene path.
  std::string mark_written(const SaveAsPlan& plan) {
    if (!plan.ok()) return "SaveAsMarkWrittenInvalidPlan:" +
                           plan.error;
    if (state_ == SaveAsState::Idle)
      return "SaveAsNotOpen:no_dialog_session";
    if (plan.path != pending_path_)
      return "SaveAsMarkWrittenPathMismatch:plan=" + plan.path +
             ":pending=" + pending_path_;
    current_scene_path_ = plan.path;
    proposal_.clear();
    pending_path_.clear();
    state_ = SaveAsState::Idle;
    return "";
  }

  ActionResult94 cancel() {
    ActionResult94 out;
    if (state_ == SaveAsState::Idle) {
      out.error = "SaveAsNotOpen:no_dialog_session";
      return out;
    }
    state_ = SaveAsState::Idle;
    proposal_.clear();
    pending_path_.clear();
    out.message = "Save As cancelled (nothing written)";
    return out;
  }

 private:
  SaveAsState state_ = SaveAsState::Idle;
  std::string current_scene_path_;
  std::string proposal_;
  std::string pending_path_;
};

// ---------------------------------------------------------------------------
// play_in_editor / stop_play: PlayMode + sequencer transport
// ---------------------------------------------------------------------------

// Play state machine over the viewport shell::PlayMode.
// Legal edges are shell::play_transition_legal's; the
// named refusals distinguish already-playing /
// not-playing from a genuinely illegal edge (e.g.
// Simulate -> PlayInEditor). Entering play starts the
// sequencer transport, stopping returns it to the range
// start; a transport refusal leaves the mode unchanged.
// This is editor transport state only -- no PIE runtime
// simulates the game (NOT_VERIFIED).
class PlaySession {
 public:
  shell::PlayMode mode() const { return mode_; }
  bool playing() const {
    return mode_ == shell::PlayMode::PlayInEditor;
  }

  ActionResult94 play(sequencer56::SequencerPanel& sequencer) {
    ActionResult94 out;
    if (mode_ == shell::PlayMode::PlayInEditor) {
      out.error = "PlayAlreadyPlaying:mode=PlayInEditor";
      return out;
    }
    if (!shell::play_transition_legal(
            mode_, shell::PlayMode::PlayInEditor)) {
      out.error = "PlayIllegalTransition:from=" +
                  std::string(shell::play_mode_name(mode_)) +
                  ":to=PlayInEditor";
      return out;
    }
    const std::string transport = sequencer.play();
    if (!transport.empty()) {
      out.error = "PlayTransportRefused:" + transport;
      return out;
    }
    const shell::PlayMode from = mode_;
    mode_ = shell::PlayMode::PlayInEditor;
    out.message =
        std::string(from == shell::PlayMode::Paused
                        ? "Play resumed"
                        : "Play in editor") +
        " (sequencer transport running; PIE runtime "
        "NOT_VERIFIED)";
    return out;
  }

  ActionResult94 pause(sequencer56::SequencerPanel& sequencer) {
    ActionResult94 out;
    if (mode_ != shell::PlayMode::PlayInEditor) {
      out.error = "PlayPauseNotPlaying:mode=" +
                  std::string(shell::play_mode_name(mode_));
      return out;
    }
    const std::string transport = sequencer.pause();
    if (!transport.empty()) {
      out.error = "PlayTransportRefused:" + transport;
      return out;
    }
    mode_ = shell::PlayMode::Paused;
    out.message = "Play paused (PIE runtime NOT_VERIFIED)";
    return out;
  }

  ActionResult94 simulate(sequencer56::SequencerPanel& sequencer) {
    ActionResult94 out;
    if (!shell::play_transition_legal(mode_,
                                      shell::PlayMode::Simulate) ||
        mode_ == shell::PlayMode::Simulate) {
      out.error = "PlayIllegalTransition:from=" +
                  std::string(shell::play_mode_name(mode_)) +
                  ":to=Simulate";
      return out;
    }
    const std::string transport = sequencer.play();
    if (!transport.empty()) {
      out.error = "PlayTransportRefused:" + transport;
      return out;
    }
    mode_ = shell::PlayMode::Simulate;
    out.message =
        "Simulate (sequencer transport running; PIE runtime "
        "NOT_VERIFIED)";
    return out;
  }

  ActionResult94 stop(sequencer56::SequencerPanel& sequencer) {
    ActionResult94 out;
    if (mode_ == shell::PlayMode::Edit) {
      out.error = "StopNotPlaying:mode=Edit";
      return out;
    }
    if (!shell::play_transition_legal(mode_,
                                      shell::PlayMode::Edit)) {
      out.error = "PlayIllegalTransition:from=" +
                  std::string(shell::play_mode_name(mode_)) +
                  ":to=Edit";
      return out;
    }
    const std::string transport = sequencer.stop();
    if (!transport.empty()) {
      out.error = "PlayTransportRefused:" + transport;
      return out;
    }
    mode_ = shell::PlayMode::Edit;
    out.message =
        "Stopped (back to Edit; sequencer at range start)";
    return out;
  }

 private:
  shell::PlayMode mode_ = shell::PlayMode::Edit;
};

// ---------------------------------------------------------------------------
// import_content: import55 queue session
// ---------------------------------------------------------------------------

struct ImportDrainResult {
  std::string error;  // queue-level refusal (e.g. nothing queued)
  std::size_t processed = 0;
  std::size_t ready = 0;
  std::size_t failed = 0;
  std::string message;
  bool ok() const { return error.empty(); }
};

// Import session over the import55 queue. Opening the
// session (the shortcut) reports the queue state; the
// programmatic enqueue feeds validated pack manifests
// (container validation is the caller's, exactly as
// import55 defines); draining isolates failures per
// item. Ready means validated+planned -- no real
// unpack/register importer runs (import55 caliber).
class ImportSession {
 public:
  bool open() const { return open_; }
  import55::ImportQueue& queue() { return queue_; }
  const import55::ImportQueue& queue() const { return queue_; }
  import55::QueueSummary summary() const {
    return queue_.summary();
  }

  ActionResult94 begin() {
    ActionResult94 out;
    open_ = true;
    const import55::QueueSummary s = queue_.summary();
    out.message = "Import: queue queued=" +
                  std::to_string(s.queued) +
                  " ready=" + std::to_string(s.ready) +
                  " failed=" + std::to_string(s.failed) +
                  " (awaiting pack sources; native file "
                  "dialog NOT_VERIFIED)";
    return out;
  }

  import55::EnqueueResult enqueue(
      const std::string& source_path,
      const std::string& dest_folder,
      import55::PackManifest manifest) {
    return queue_.enqueue(source_path, dest_folder,
                          std::move(manifest));
  }

  // Drain every queued item; failures are counted and
  // named in the queue, never stop the drain.
  ImportDrainResult drain() {
    ImportDrainResult out;
    const import55::QueueSummary before = queue_.summary();
    if (before.queued == 0) {
      out.error = "ImportQueueEmpty:no_queued_items";
      return out;
    }
    out.processed = queue_.process_all(before.queued);
    const import55::QueueSummary after = queue_.summary();
    out.ready = after.ready - before.ready;
    out.failed = after.failed - before.failed;
    out.message = "Import drained " +
                  std::to_string(out.processed) + " item(s): " +
                  std::to_string(out.ready) + " ready, " +
                  std::to_string(out.failed) +
                  " failed (isolated; ready=validated+planned, "
                  "real import NOT_VERIFIED)";
    return out;
  }

 private:
  bool open_ = false;
  import55::ImportQueue queue_;
};

// ---------------------------------------------------------------------------
// add_node: blueprint56 palette add
// ---------------------------------------------------------------------------

struct AddNodeResult {
  std::string error;
  std::uint64_t node_id = 0;
  std::string title;
  std::string message;
  bool ok() const { return error.empty(); }
};

inline const char* palette_default_title(
    blueprint56::NodeKind kind) {
  switch (kind) {
    case blueprint56::NodeKind::Event: return "Event";
    case blueprint56::NodeKind::Function: return "Function";
    case blueprint56::NodeKind::Branch: return "Branch";
    case blueprint56::NodeKind::VariableGet:
      return "Get Variable";
    case blueprint56::NodeKind::VariableSet:
      return "Set Variable";
    case blueprint56::NodeKind::AiclScript: return "AICL Script";
    case blueprint56::NodeKind::Return: return "Return";
  }
  return "Node";
}

// Palette node with the kind's standard pins (factories
// where blueprint56 provides them).
inline blueprint56::GraphNode make_palette_node(
    std::uint64_t id, blueprint56::NodeKind kind,
    const std::string& title) {
  using namespace blueprint56;
  GraphNode node;
  switch (kind) {
    case NodeKind::Event:
      node = make_event_node(id, title);
      break;
    case NodeKind::Branch:
      node = make_branch_node(id);
      node.title = title;
      break;
    case NodeKind::Function:
      node = make_function_node(id, title);
      break;
    case NodeKind::VariableGet:
      node.id = id;
      node.title = title;
      node.kind = kind;
      node.pins = {{"Value", PinDirection::Output,
                    PinType::Float}};
      break;
    case NodeKind::VariableSet:
      node.id = id;
      node.title = title;
      node.kind = kind;
      node.pins = {{"In", PinDirection::Input, PinType::Exec},
                   {"Value", PinDirection::Input, PinType::Float},
                   {"Out", PinDirection::Output, PinType::Exec},
                   {"ValueOut", PinDirection::Output,
                    PinType::Float}};
      break;
    case NodeKind::Return:
      node.id = id;
      node.title = title;
      node.kind = kind;
      node.pins = {{"In", PinDirection::Input, PinType::Exec}};
      break;
    case NodeKind::AiclScript:
      node.id = id;
      node.title = title;
      node.kind = kind;
      break;
  }
  return node;
}

// Add one palette node to the graph. An explicit title
// that duplicates an existing node title refuses by
// name (重名校验); an empty title gets the kind default
// made unique deterministically ("Function", "Function
// 2", ...). AICL script nodes refuse here: they need a
// validated script path (blueprint56
// make_aicl_script_node), and nothing here widens
// AiPolicy (A3 unauthorized). The graph is validated
// after the add; a validation failure rolls the node
// back out and refuses by name.
inline AddNodeResult add_node_from_palette(
    blueprint56::NodeGraph& graph, blueprint56::NodeKind kind,
    const std::string& requested_title) {
  AddNodeResult out;
  if (kind == blueprint56::NodeKind::AiclScript) {
    out.error =
        "AddNodeScriptNeedsPath:kind=aicl_script"
        ":use=make_aicl_script_node:A3=unauthorized"
        ":ai_policy_widened=false";
    return out;
  }
  const auto title_taken = [&graph](const std::string& title) {
    for (const blueprint56::GraphNode& n : graph.nodes())
      if (n.title == title) return true;
    return false;
  };
  std::string title = requested_title;
  if (!title.empty() && title_taken(title)) {
    out.error = "AddNodeDuplicateTitle:title=" + title +
                ":kind=" + blueprint56::node_kind_name(kind);
    return out;
  }
  if (title.empty()) {
    title = palette_default_title(kind);
    for (int suffix = 2; title_taken(title); ++suffix)
      title = std::string(palette_default_title(kind)) + " " +
              std::to_string(suffix);
  }
  std::uint64_t next_id = 1;
  for (const blueprint56::GraphNode& n : graph.nodes())
    next_id = std::max(next_id, n.id + 1);
  blueprint56::GraphNode node =
      make_palette_node(next_id, kind, title);
  // Deterministic cascade so repeated adds do not stack
  // on one canvas point.
  const std::size_t slot = graph.nodes().size();
  node.x = 40.0 + static_cast<double>(slot % 8) * 24.0;
  node.y = 40.0 + static_cast<double>(slot / 8) * 24.0;
  out.error = graph.add_node(node);
  if (!out.error.empty()) return out;
  const std::string validation = graph.validate();
  if (!validation.empty()) {
    (void)graph.remove_node(next_id);
    out.error = "AddNodeGraphInvalidRolledBack:" + validation;
    return out;
  }
  out.node_id = next_id;
  out.title = title;
  out.message = "Added node '" + title + "' (" +
                blueprint56::node_kind_name(kind) +
                ") id=" + std::to_string(next_id);
  return out;
}

// Palette selection the Tab shortcut adds. The explicit
// title is consumed by one add (cleared on success) so
// a repeated Tab auto-uniques instead of refusing.
struct NodePalette {
  blueprint56::NodeKind kind = blueprint56::NodeKind::Function;
  std::string explicit_title;
  AddNodeResult add(blueprint56::NodeGraph& graph) {
    AddNodeResult out =
        add_node_from_palette(graph, kind, explicit_title);
    if (out.ok()) explicit_title.clear();
    return out;
  }
};

// ---------------------------------------------------------------------------
// sequencer_keyframe: key at the playhead
// ---------------------------------------------------------------------------

struct KeyframeResult {
  std::string error;
  std::uint64_t clip_id = 0;
  std::uint64_t track_id = 0;
  std::string channel;
  double global_t = 0.0;
  double local_t = 0.0;
  double value = 0.0;
  std::string message;
  bool ok() const { return error.empty(); }
};

// Value of a channel at clip-local t: linear between
// authored keys, clamped to the end keys outside them
// (the value source for a new key, so inserting a key
// on the curve does not change the curve's shape at
// that instant). Empty channel evaluates to 0.
inline double channel_value_at(
    const std::vector<sequencer56::SeqKey>& keys, double t) {
  if (keys.empty()) return 0.0;
  if (t <= keys.front().t) return keys.front().value;
  if (t >= keys.back().t) return keys.back().value;
  for (std::size_t i = 1; i < keys.size(); ++i) {
    if (t > keys[i].t) continue;
    const sequencer56::SeqKey& a = keys[i - 1];
    const sequencer56::SeqKey& b = keys[i];
    const double span = b.t - a.t;
    if (!(span > 0.0)) return b.value;
    const double f = (t - a.t) / span;
    return a.value + (b.value - a.value) * f;
  }
  return keys.back().value;
}

// Add a keyframe at the frame-snapped playhead. Target
// clip: the deterministic first clip (track id, start,
// clip id) containing the playhead on an unlocked
// track; channel: `preferred_channel` when given, else
// the clip's first existing channel, else "value".
// No clip under the playhead, only locked clips there,
// and a duplicate key time all refuse by name; the
// duplicate refusal is sequencer56's own.
inline KeyframeResult add_keyframe_at_playhead(
    sequencer56::SequencerPanel& panel,
    const std::string& preferred_channel = "") {
  KeyframeResult out;
  const std::string valid = panel.validate_panel();
  if (!valid.empty()) {
    out.error = valid;
    return out;
  }
  const double snapped =
      static_cast<double>(panel.playhead_frame()) / panel.fps();
  std::vector<const sequencer56::PanelClip*> containing;
  for (const sequencer56::PanelClip& c : panel.clips())
    if (snapped >= c.clip.start_s && snapped <= c.clip.end_s)
      containing.push_back(&c);
  std::sort(containing.begin(), containing.end(),
            [](const sequencer56::PanelClip* a,
               const sequencer56::PanelClip* b) {
              if (a->track_id != b->track_id)
                return a->track_id < b->track_id;
              if (a->clip.start_s != b->clip.start_s)
                return a->clip.start_s < b->clip.start_s;
              return a->id < b->id;
            });
  if (containing.empty()) {
    out.error = "KeyframeNoClipAtPlayhead:t=" +
                std::to_string(snapped) + ":clips=" +
                std::to_string(panel.clips().size());
    return out;
  }
  const sequencer56::PanelClip* target = nullptr;
  for (const sequencer56::PanelClip* c : containing) {
    const sequencer56::PanelTrack* track =
        panel.find_track(c->track_id);
    if (track != nullptr && !track->locked) {
      target = c;
      break;
    }
  }
  if (target == nullptr) {
    out.error = "KeyframeTrackLocked:clip=" +
                std::to_string(containing.front()->id) +
                ":track=" +
                std::to_string(containing.front()->track_id) +
                ":t=" + std::to_string(snapped);
    return out;
  }
  std::string channel = preferred_channel;
  if (channel.empty() && !target->clip.channels.empty())
    channel = target->clip.channels.begin()->first;
  if (channel.empty()) channel = "value";
  const double local_t = snapped - target->clip.start_s;
  double value = 0.0;
  const auto channel_it = target->clip.channels.find(channel);
  if (channel_it != target->clip.channels.end())
    value = channel_value_at(channel_it->second, local_t);
  sequencer56::SeqKey key;
  key.t = local_t;
  key.value = value;
  out.error = panel.add_key(target->id, channel, key);
  if (!out.error.empty()) return out;
  out.clip_id = target->id;
  out.track_id = target->track_id;
  out.channel = channel;
  out.global_t = snapped;
  out.local_t = local_t;
  out.value = value;
  out.message = "Keyframe clip=" + std::to_string(target->id) +
                " channel=" + channel +
                " t=" + std::to_string(snapped) +
                " value=" + std::to_string(value);
  return out;
}

// ---------------------------------------------------------------------------
// find_in_text: Outliner + Content search/locate
// ---------------------------------------------------------------------------

enum class FindKind { Outliner, Content };
inline const char* find_kind_name(FindKind k) {
  switch (k) {
    case FindKind::Outliner: return "outliner";
    case FindKind::Content: return "content";
  }
  return "unknown";
}

struct FindMatch {
  FindKind kind = FindKind::Outliner;
  ObjectId object_id = kInvalidObjectId;  // Outliner matches
  std::string name;                       // object name / path
  std::string path;                       // Content matches
};

// Case-insensitive substring search: Outliner objects
// in the caller's traversal order first, then Content
// paths in caller order. An empty query matches
// nothing (the session refuses it by name).
inline std::vector<FindMatch> search_find(
    const std::vector<SceneObject>& objects,
    const std::vector<std::string>& content_paths,
    const std::string& query) {
  std::vector<FindMatch> out;
  if (query.empty()) return out;
  const std::string needle = shell::lower_ascii(query);
  for (const SceneObject& object : objects) {
    if (shell::lower_ascii(object.name).find(needle) ==
        std::string::npos)
      continue;
    FindMatch match;
    match.kind = FindKind::Outliner;
    match.object_id = object.id;
    match.name = object.name;
    out.push_back(match);
  }
  for (const std::string& path : content_paths) {
    if (shell::lower_ascii(path).find(needle) ==
        std::string::npos)
      continue;
    FindMatch match;
    match.kind = FindKind::Content;
    match.name = path;
    match.path = path;
    out.push_back(match);
  }
  return out;
}

// Find session: query + match list + cycling cursor.
// EditorApp locates the current match (Outliner:
// select + camera target; Content: asset search +
// selection). A new query resets the cursor.
class FindSession {
 public:
  const std::string& query() const { return query_; }
  const std::vector<FindMatch>& matches() const {
    return matches_;
  }
  std::size_t cursor() const { return cursor_; }
  bool open() const { return open_; }
  const FindMatch* current() const {
    if (matches_.empty()) return nullptr;
    return &matches_[cursor_ % matches_.size()];
  }

  ActionResult94 begin() {
    ActionResult94 out;
    open_ = true;
    out.message =
        query_.empty()
            ? "Find: awaiting query (Outliner + Content)"
            : "Find '" + query_ + "': " +
                  std::to_string(matches_.size()) + " match(es)";
    return out;
  }

  ActionResult94 set_query(
      const std::string& query,
      const std::vector<SceneObject>& objects,
      const std::vector<std::string>& content_paths) {
    ActionResult94 out;
    if (query.empty()) {
      out.error = "FindQueryEmpty";
      return out;
    }
    open_ = true;
    query_ = query;
    matches_ = search_find(objects, content_paths, query);
    cursor_ = 0;
    if (matches_.empty()) {
      out.error = "FindNoMatches:query=" + query;
      return out;
    }
    out.message = describe_current();
    return out;
  }

  // Re-run the current query over fresh Outliner/
  // Content data (the document changed since the last
  // search), preserving the cursor clamped to the new
  // match list. ""/named refusal like set_query.
  ActionResult94 refresh(
      const std::vector<SceneObject>& objects,
      const std::vector<std::string>& content_paths) {
    ActionResult94 out;
    if (query_.empty()) {
      out.error = "FindQueryEmpty:no_query_set";
      return out;
    }
    matches_ = search_find(objects, content_paths, query_);
    if (matches_.empty()) {
      cursor_ = 0;
      out.error = "FindNoMatches:query=" + query_;
      return out;
    }
    cursor_ %= matches_.size();
    out.message = describe_current();
    return out;
  }

  ActionResult94 next() { return step(1); }
  ActionResult94 previous() { return step(-1); }

  std::string describe_current() const {
    const FindMatch* match = current();
    if (match == nullptr)
      return "Find '" + query_ + "': no matches";
    return "Find '" + query_ + "' " +
           std::to_string(cursor_ % matches_.size() + 1) + "/" +
           std::to_string(matches_.size()) + ": " +
           find_kind_name(match->kind) + " '" + match->name + "'";
  }

 private:
  ActionResult94 step(int direction) {
    ActionResult94 out;
    if (query_.empty()) {
      out.error = "FindQueryEmpty:no_query_set";
      return out;
    }
    if (matches_.empty()) {
      out.error = "FindNoMatches:query=" + query_;
      return out;
    }
    const std::size_t count = matches_.size();
    cursor_ = (cursor_ + count +
               (direction > 0 ? 1u : count - 1u)) %
              count;
    out.message = describe_current();
    return out;
  }
  bool open_ = false;
  std::string query_;
  std::vector<FindMatch> matches_;
  std::size_t cursor_ = 0;
};

// ---------------------------------------------------------------------------
// reset_details: focused field back to its default
// ---------------------------------------------------------------------------

// Focused Details field, tracked by the inspector
// (ImGui item focus) or set programmatically. The
// Ctrl+R shortcut resets exactly this field.
struct DetailsFocus {
  std::string component;
  std::string field;
  bool set() const { return !component.empty() && !field.empty(); }
  void clear() {
    component.clear();
    field.clear();
  }
};

// Document.h default for a field, as the details53
// display string; nullopt when the field has no
// meaningful default (Actor.Name) or is not a reset
// target. Defaults are the struct defaults in
// document.h / core Transform, not invented values.
inline std::optional<std::string> details_default_string(
    const std::string& component, const std::string& field) {
  if (component == "Actor" && field == "Hidden") return "false";
  if (component == "Actor" && field == "Locked") return "false";
  if (component == "Transform" && field == "Location")
    return "0,0,0";
  if (component == "Transform" && field == "RotationQuat")
    return "0,0,0,1";
  if (component == "Transform" && field == "Scale")
    return "1,1,1";
  if (component == "Material" && field == "BaseColor")
    return "1,1,1,1";
  if (component == "Material" && field == "Metallic")
    return "0";
  if (component == "Material" && field == "Roughness")
    return "1";
  if (component == "Material" && field == "Emissive")
    return "0,0,0";
  if (component == "Camera" && field == "FovYDegrees")
    return "45";
  if (component == "Camera" && field == "NearPlane")
    return "0.05";
  if (component == "Camera" && field == "FarPlane")
    return "200";
  return std::nullopt;
}

enum class ResetApplyKind {
  Transform,    // EditorApp::set_transform (command stack)
  Components,   // EditorApp::set_components (command stack)
  Visibility,   // EditorApp::set_visibility (command stack)
};

struct ResetPlan {
  std::string error;  // "" when the reset may be applied
  std::string component;
  std::string field;
  std::string before;  // display value before reset
  std::string after;   // default display value
  ResetApplyKind apply_kind = ResetApplyKind::Transform;
  // Payloads for the apply kind (the object's values
  // with the one field reset; everything else intact).
  Transform transform;
  Components components;
  bool hidden = false;
  bool locked = false;
  std::string message;
  bool ok() const { return error.empty(); }
};

// Plan resetting one field of `object` to its default.
// Validation rides the details53 reflection table
// (unknown / read-only / locked) plus absent-component,
// no-default and already-default refusals -- an
// already-default reset never pollutes the undo stack.
// Applying the plan through the EditorApp command
// stack makes undo restore `before` exactly (commands
// capture the typed prior value, not the display
// string).
inline ResetPlan plan_reset_details(const SceneObject& object,
                                    const std::string& component,
                                    const std::string& field) {
  ResetPlan plan;
  plan.component = component;
  plan.field = field;
  const details53::FieldRegistry registry =
      details53::builtin_field_registry();
  const details53::FieldDesc* desc =
      registry.find(component, field);
  if (desc == nullptr) {
    plan.error = "ResetDetailsUnknownField:field=" + component +
                 "." + field;
    return plan;
  }
  if (desc->read_only) {
    plan.error = "ResetDetailsFieldReadOnly:field=" + component +
                 "." + field;
    return plan;
  }
  if (object.locked) {
    plan.error = "ResetDetailsObjectLocked:field=" + component +
                 "." + field + ":object=" + object.name;
    return plan;
  }
  const bool present =
      component == "Actor" || component == "Transform" ||
      (component == "Mesh" && object.components.mesh.has_value()) ||
      (component == "Material" &&
       object.components.material.has_value()) ||
      (component == "Camera" &&
       object.components.camera.has_value());
  if (!present) {
    plan.error = "ResetDetailsComponentAbsent:component=" +
                 component + ":object=" + object.name;
    return plan;
  }
  const std::optional<std::string> fallback =
      details_default_string(component, field);
  if (!fallback.has_value()) {
    plan.error = "ResetDetailsNoDefault:field=" + component + "." +
                 field;
    return plan;
  }
  plan.after = *fallback;
  // Current display value via the details53 extractor.
  const details53::ExtractResult extracted =
      details53::extract_details(object);
  for (const shell::PropertyRow& row : extracted.rows)
    if (row.category == component && row.name == field)
      plan.before = row.value;

  SceneObject reset = object;
  if (component == "Actor" && field == "Hidden") {
    reset.hidden = false;
    plan.apply_kind = ResetApplyKind::Visibility;
  } else if (component == "Actor" && field == "Locked") {
    reset.locked = false;
    plan.apply_kind = ResetApplyKind::Visibility;
  } else if (component == "Transform" && field == "Location") {
    reset.transform.position = Vec3{0.0f, 0.0f, 0.0f};
    plan.apply_kind = ResetApplyKind::Transform;
  } else if (component == "Transform" &&
             field == "RotationQuat") {
    reset.transform.rotation = Quat{};
    plan.apply_kind = ResetApplyKind::Transform;
  } else if (component == "Transform" && field == "Scale") {
    reset.transform.scale = Vec3{1.0f, 1.0f, 1.0f};
    plan.apply_kind = ResetApplyKind::Transform;
  } else if (component == "Material" && field == "BaseColor") {
    reset.components.material->base_color =
        Vec4{1.0f, 1.0f, 1.0f, 1.0f};
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Material" && field == "Metallic") {
    reset.components.material->metallic = 0.0f;
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Material" && field == "Roughness") {
    reset.components.material->roughness = 1.0f;
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Material" && field == "Emissive") {
    reset.components.material->emissive = Vec3{0.0f, 0.0f, 0.0f};
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Camera" && field == "FovYDegrees") {
    reset.components.camera->fov_y_degrees = 45.0f;
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Camera" && field == "NearPlane") {
    reset.components.camera->near_plane = 0.05f;
    plan.apply_kind = ResetApplyKind::Components;
  } else if (component == "Camera" && field == "FarPlane") {
    reset.components.camera->far_plane = 200.0f;
    plan.apply_kind = ResetApplyKind::Components;
  } else {
    plan.error = "ResetDetailsNoDefault:field=" + component +
                 "." + field;
    return plan;
  }
  // Exact typed comparison: display strings round to
  // %.4g, so "already default" is decided on values.
  const bool already_default =
      reset.hidden == object.hidden &&
      reset.locked == object.locked &&
      reset.transform.position.x == object.transform.position.x &&
      reset.transform.position.y == object.transform.position.y &&
      reset.transform.position.z == object.transform.position.z &&
      reset.transform.rotation.x == object.transform.rotation.x &&
      reset.transform.rotation.y == object.transform.rotation.y &&
      reset.transform.rotation.z == object.transform.rotation.z &&
      reset.transform.rotation.w == object.transform.rotation.w &&
      reset.transform.scale.x == object.transform.scale.x &&
      reset.transform.scale.y == object.transform.scale.y &&
      reset.transform.scale.z == object.transform.scale.z &&
      reset.components.material.has_value() ==
          object.components.material.has_value() &&
      reset.components.camera.has_value() ==
          object.components.camera.has_value() &&
      (!reset.components.material ||
       (reset.components.material->base_color.x ==
            object.components.material->base_color.x &&
        reset.components.material->base_color.y ==
            object.components.material->base_color.y &&
        reset.components.material->base_color.z ==
            object.components.material->base_color.z &&
        reset.components.material->base_color.w ==
            object.components.material->base_color.w &&
        reset.components.material->metallic ==
            object.components.material->metallic &&
        reset.components.material->roughness ==
            object.components.material->roughness &&
        reset.components.material->emissive.x ==
            object.components.material->emissive.x &&
        reset.components.material->emissive.y ==
            object.components.material->emissive.y &&
        reset.components.material->emissive.z ==
            object.components.material->emissive.z)) &&
      (!reset.components.camera ||
       (reset.components.camera->fov_y_degrees ==
            object.components.camera->fov_y_degrees &&
        reset.components.camera->near_plane ==
            object.components.camera->near_plane &&
        reset.components.camera->far_plane ==
            object.components.camera->far_plane));
  if (already_default) {
    plan.error = "ResetDetailsAlreadyDefault:field=" + component +
                 "." + field + ":value=" + plan.before;
    return plan;
  }
  plan.transform = reset.transform;
  plan.components = reset.components;
  plan.hidden = reset.hidden;
  plan.locked = reset.locked;
  plan.message = "Reset " + component + "." + field + ": " +
                 plan.before + " -> " + plan.after +
                 " (undo restores)";
  return plan;
}

// ---------------------------------------------------------------------------
// Aggregate session state EditorApp holds
// ---------------------------------------------------------------------------

struct Actions94State {
  SaveAsSession save_as;
  PlaySession play;
  ImportSession import;
  NodePalette palette;
  FindSession find;
  DetailsFocus details_focus;
  // Sequencer keyframe channel preference ("" = clip's
  // first channel / "value").
  std::string keyframe_channel;
};

inline std::string describe_actions94(const Actions94State& s) {
  const import55::QueueSummary q = s.import.summary();
  return "Actions94 backends=8 save_as=" +
         std::string(save_as_state_name(s.save_as.state())) +
         " play=" + shell::play_mode_name(s.play.mode()) +
         " import_queued=" + std::to_string(q.queued) +
         " import_ready=" + std::to_string(q.ready) +
         " import_failed=" + std::to_string(q.failed) +
         " palette=" +
         blueprint56::node_kind_name(s.palette.kind) +
         " find_matches=" +
         std::to_string(s.find.matches().size()) +
         " details_focus=" +
         (s.details_focus.set()
              ? s.details_focus.component + "." +
                    s.details_focus.field
              : std::string("none")) +
         " native_file_dialog=NOT_VERIFIED"
         " pie_runtime=NOT_VERIFIED"
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " A3=unauthorized ai_policy_widened=false";
}

}  // namespace wf::editor::actions94
