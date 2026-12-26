#pragma once

// Shuttleforge editor, 123rd cut B group
// (2026-12-27): editor autosave / crash-recovery
// data layer. Until this cut a crash (or a kill)
// between two manual saves lost every edit since
// the save point: the 116/117 history model knew
// the document was dirty, the 120 toast layer
// could announce events, and project open could
// only report a leftover ".tmp" from an
// interrupted manual save. Nothing wrote the
// dirty document anywhere recoverable. This cut
// adds that layer:
//
//   1. Interval configuration with named bound
//      refusals (interval 5..3600 s, payload cap
//      1 KiB..64 MiB; a refused config leaves the
//      live config untouched). The config is
//      session state in this cut; it is NOT
//      folded into the settings110 model / ini
//      (that would ripple the settings rows and
//      the persisted format -- a named gap, the
//      same shape as the toast120 session queue).
//   2. Dirty tracking tied to the 116 save
//      point: the host feeds DirtySample123
//      snapshots (cursor / saved_cursor /
//      save_valid / save_superseded / document
//      revision, taken from View116) with
//      caller-supplied monotonic time -- the
//      data layer never reads a clock, so tests
//      and headless runs are deterministic. A
//      sample whose dirty flag disagrees with
//      its own cursor/save-point arithmetic is
//      refused by name, state untouched; clock
//      regression refuses by name (the toast120
//      guard). Undo back onto the save point is
//      a clean transition; a superseded save
//      point stays dirty at every cursor, exactly
//      as History116::dirty() defines it.
//   3. Due judgement is a pure function of the
//      state and injected `now`: due only while
//      enabled, tracking a project, dirty, past
//      dirty_since + interval, past the last
//      autosave / refused attempt + interval
//      (a failed write backs off instead of
//      retrying every frame), with a document
//      revision newer than the last autosaved
//      one, and never while a recovery prompt
//      is undecided (an autosave must not
//      overwrite the recovery file the user has
//      not ruled on yet). Every not-due outcome
//      carries its named reason.
//   4. The recovery file is a strict line
//      format: a versioned header, one meta line
//      (project / scene percent-escaped like the
//      118 recent paths, autosave unix time,
//      cursor / saved_cursor / superseded, the
//      host's document content hash, payload
//      byte count) and the document JSON payload
//      framed by that byte count between begin /
//      end markers. Parsing is transactional and
//      refuses malformed input by name (bad
//      header / version, carriage returns,
//      unknown or duplicate fields, bad flags /
//      timestamps / hash shape, payload length
//      mismatch, trailing bytes, oversize);
//      a refused parse leaves the target
//      untouched. The payload is opaque here:
//      EditorApp produces it with
//      document_to_json and re-adopts it with
//      document_from_json + asset verification,
//      so a payload that is not a valid scene
//      document refuses at the host, named,
//      with the prompt still standing.
//   5. Crash-recovery prompt model: recovery
//      metadata plus a new/old comparison
//      against the saved scene (same content by
//      hash, recovery newer / older / same
//      moment by unix time, or disk time
//      unknown). The three actions -- recover /
//      discard / later -- resolve transactionally
//      through a host callback (the toast120
//      invoke shape): a named callback refusal
//      keeps the prompt standing and counts the
//      attempt; recover / discard clear it on
//      success; later keeps it standing and
//      counts the deferral. An illegal action,
//      resolving with no prompt, or a null
//      callback refuse by name with the state
//      byte-identical. The prompt renders as a
//      centred overlay card (themed from the
//      108 tokens, no new colour) with the
//      comparison detail and the three buttons;
//      rendering reports the click through the
//      probe, the host performs it.
//   6. Registration verdict: autosave is a
//      behaviour plus a transient prompt
//      overlay, not a panel -- no dock slot, no
//      View-menu toggle, no visibility state
//      (the toast120 / dragdrop121 precedent).
//      It is therefore NOT registered; the app
//      registry stays at 68 panels, the View
//      menu / dock seed / settings visibility
//      rows stay 68, the i18n app table stays
//      114 entries and the palette catalog stays
//      113 commands. The only ripple is the
//      authored zh copy: prompt / toast titles
//      live in copy123 below, are listed in
//      i18n106::authored_autosave_zh_copy106 and
//      merged into the CJK atlas by
//      editor_cjk112.h, with drawn-zh coverage
//      asserted in test_editor123.
//   7. EditorApp wiring (editor_app.cpp): the
//      frame clock ticks the scheduler against
//      the live history view; when due, the
//      document JSON + recovery record are
//      written atomically (fs::
//      write_text_file_atomic) to
//      shuttleforge_autosave123.recovery in the
//      project root and a toast120 notification
//      fires (failure is a sticky error toast
//      with a retry action). A manual save, a
//      clean transition and a clean shutdown
//      remove the recovery file, so its mere
//      presence at project open means the last
//      session ended dirty -- open then parses
//      it strictly, compares it against the
//      saved scene file, raises the prompt
//      overlay and a warning toast; a malformed
//      recovery file is a named refusal, the
//      file preserved byte-identical, never
//      silently adopted or deleted. Recover
//      re-adopts the payload document (asset
//      verification included) as a dirty
//      document over the saved scene; discard
//      deletes the file; later leaves both the
//      prompt and the file standing.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame itself
// needs an RHI device, so the whole-window
// evidence mirrors the editor chrome around the
// real prompt overlay and toast stack (the
// 120th/121st cut pattern), it is not a captured
// EditorApp frame. The real crash-recovery flow
// -- kill a real editor process mid-edit,
// relaunch, recover -- is NOT_VERIFIED in a real
// process; what is verified is the data layer,
// the strict format, the prompt transactions
// and the EditorApp entry points by syntax
// check. The interval config is session-only
// (not in settings110 / its ini), there is one
// recovery slot per project (no rotating
// generations), and the comparison's disk time
// is the scene file's mtime as the host reads
// it. Caller-supplied zh text outside the
// authored copy123 set is not guaranteed atlas
// glyphs. Fixture project names in
// tests/evidence are neutral placeholders and no
// owner physical location is printed. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including this
// header needs the vendored ImGui include path;
// only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
// BringWindowToDisplayFront, same display-order
// guard as the toast120 overlay: a prompt window
// not begun every frame sinks behind the dock
// windows. Vendored ImGui is pinned.
#include "imgui_internal.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/editor/editor_toast120.h"
#include "weftforge/editor/editor_undohistory116.h"

namespace wf::editor::autosave123 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
// A real process kill + relaunch + recover was
// not run; the data layer and entry points are
// what this cut verifies.
inline constexpr bool kRealCrashRecoveryVerified = false;
inline constexpr bool kEditorAppMounted = true;
// Behaviour + prompt overlay, not a panel: no
// registry entry, the app panel count stays 68
// (see header note 6).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr std::size_t kAppPanelCount123 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Autosave123:") + name + ":" + ctx;
}
inline bool finite(double value) {
  return std::isfinite(value);
}
}  // namespace detail

// ---- Configuration --------------------------------
inline constexpr double kMinIntervalSeconds123 = 5.0;
inline constexpr double kMaxIntervalSeconds123 = 3600.0;
inline constexpr double kDefaultIntervalSeconds123 = 120.0;
inline constexpr std::size_t kMinPayloadBytes123 = 1024;
inline constexpr std::size_t kMaxPayloadBytes123 =
    64u * 1024u * 1024u;
inline constexpr std::size_t kDefaultPayloadBytes123 =
    8u * 1024u * 1024u;
inline constexpr std::size_t kMaxNameBytes123 = 256;

struct Config123 {
  bool enabled = true;
  double interval_s = kDefaultIntervalSeconds123;
  std::size_t max_payload_bytes = kDefaultPayloadBytes123;
  bool operator==(const Config123& other) const {
    return enabled == other.enabled &&
           interval_s == other.interval_s &&
           max_payload_bytes == other.max_payload_bytes;
  }
};

// Named bound refusals; "" when usable.
inline std::string validate_config123(
    const Config123& config) {
  if (!detail::finite(config.interval_s))
    return detail::err("IntervalNotFiniteRefused",
                       "interval_s_not_finite");
  if (config.interval_s < kMinIntervalSeconds123)
    return detail::err(
        "IntervalBelowMinRefused",
        "interval_s=" + std::to_string(config.interval_s) +
            ":min=" +
            std::to_string(kMinIntervalSeconds123));
  if (config.interval_s > kMaxIntervalSeconds123)
    return detail::err(
        "IntervalAboveMaxRefused",
        "interval_s=" + std::to_string(config.interval_s) +
            ":max=" +
            std::to_string(kMaxIntervalSeconds123));
  if (config.max_payload_bytes < kMinPayloadBytes123)
    return detail::err(
        "PayloadCapBelowMinRefused",
        "max_payload_bytes=" +
            std::to_string(config.max_payload_bytes) +
            ":min=" + std::to_string(kMinPayloadBytes123));
  if (config.max_payload_bytes > kMaxPayloadBytes123)
    return detail::err(
        "PayloadCapAboveMaxRefused",
        "max_payload_bytes=" +
            std::to_string(config.max_payload_bytes) +
            ":max=" + std::to_string(kMaxPayloadBytes123));
  return "";
}

// ---- Dirty sample (116 save-point snapshot) -------
// One host observation of the live timeline. The
// dirty flag must agree with the cursor / save
// point arithmetic History116::dirty() defines:
// dirty iff the save point was superseded by a
// branch or the cursor is off the saved cursor.
struct DirtySample123 {
  bool dirty = false;
  long long cursor = 0;
  long long saved_cursor = 0;
  bool save_valid = true;
  bool save_superseded = false;
  // Host document revision (EditorApp's
  // document_revision_): distinguishes "still
  // dirty, nothing new" from "edited again", so
  // an unchanged dirty document is not rewritten
  // every interval.
  std::uint64_t revision = 0;
  bool operator==(const DirtySample123& other) const {
    return dirty == other.dirty && cursor == other.cursor &&
           saved_cursor == other.saved_cursor &&
           save_valid == other.save_valid &&
           save_superseded == other.save_superseded &&
           revision == other.revision;
  }
};

inline DirtySample123 sample_from_view123(
    const undohistory116::View116& view,
    std::uint64_t revision) {
  DirtySample123 sample;
  sample.dirty = view.dirty;
  sample.cursor = static_cast<long long>(view.cursor);
  sample.saved_cursor = view.saved_cursor;
  sample.save_valid = view.save_valid;
  sample.save_superseded = view.save_superseded;
  sample.revision = revision;
  return sample;
}

inline std::string validate_sample123(
    const DirtySample123& sample) {
  if (sample.cursor < 0)
    return detail::err("SampleCursorRefused",
                       "cursor=" +
                           std::to_string(sample.cursor));
  if (sample.saved_cursor < -1)
    return detail::err("SampleSavedCursorRefused",
                       "saved_cursor=" +
                           std::to_string(sample.saved_cursor));
  if (sample.save_valid && sample.saved_cursor < 0)
    return detail::err("SampleSavePointRefused",
                       "save_valid_with_no_saved_cursor");
  // A superseded save point is save_valid=false
  // with the old saved_cursor retained (the 116
  // model keeps it as evidence); any other
  // invalid save point must carry no cursor.
  if (sample.save_superseded && sample.save_valid)
    return detail::err("SampleSavePointRefused",
                       "superseded_and_valid");
  if (!sample.save_valid && !sample.save_superseded &&
      sample.saved_cursor != -1)
    return detail::err("SampleSavePointRefused",
                       "save_invalid_with_saved_cursor=" +
                           std::to_string(sample.saved_cursor));
  const bool expected = sample.save_superseded ||
                        sample.cursor != sample.saved_cursor;
  if (sample.dirty != expected)
    return detail::err(
        "SampleInconsistentRefused",
        std::string("dirty=") +
            (sample.dirty ? "true" : "false") +
            ":cursor=" + std::to_string(sample.cursor) +
            ":saved_cursor=" +
            std::to_string(sample.saved_cursor) +
            ":superseded=" +
            (sample.save_superseded ? "true" : "false"));
  return "";
}

// ---- Recovery record / metadata -------------------
// The recovery file body. `payload` is the host
// document JSON, opaque to this layer;
// `payload_hash` is the host's document content
// hash (64 lower-case hex) the comparison and
// the prompt display use. Only a dirty document
// is ever autosaved, so dirty must be true.
struct RecoveryRecord123 {
  std::string project_name;
  std::string scene_file;
  std::int64_t saved_unix = 0;  // autosave wall time
  std::uint64_t cursor = 0;
  long long saved_cursor = 0;
  bool save_superseded = false;
  bool dirty = true;
  std::string payload_hash;
  std::string payload;
  bool operator==(const RecoveryRecord123& other) const {
    return project_name == other.project_name &&
           scene_file == other.scene_file &&
           saved_unix == other.saved_unix &&
           cursor == other.cursor &&
           saved_cursor == other.saved_cursor &&
           save_superseded == other.save_superseded &&
           dirty == other.dirty &&
           payload_hash == other.payload_hash &&
           payload == other.payload;
  }
};

// Metadata without the payload: what the prompt
// model holds and displays.
struct RecoveryMeta123 {
  std::string project_name;
  std::string scene_file;
  std::int64_t saved_unix = 0;
  std::uint64_t cursor = 0;
  long long saved_cursor = 0;
  bool save_superseded = false;
  std::string payload_hash;
  std::size_t payload_bytes = 0;
  bool operator==(const RecoveryMeta123& other) const {
    return project_name == other.project_name &&
           scene_file == other.scene_file &&
           saved_unix == other.saved_unix &&
           cursor == other.cursor &&
           saved_cursor == other.saved_cursor &&
           save_superseded == other.save_superseded &&
           payload_hash == other.payload_hash &&
           payload_bytes == other.payload_bytes;
  }
};

inline RecoveryMeta123 meta_of123(
    const RecoveryRecord123& record) {
  RecoveryMeta123 meta;
  meta.project_name = record.project_name;
  meta.scene_file = record.scene_file;
  meta.saved_unix = record.saved_unix;
  meta.cursor = record.cursor;
  meta.saved_cursor = record.saved_cursor;
  meta.save_superseded = record.save_superseded;
  meta.payload_hash = record.payload_hash;
  meta.payload_bytes = record.payload.size();
  return meta;
}

namespace detail {
inline bool hash_shape_ok123(const std::string& hash) {
  if (hash.size() != 64) return false;
  for (char c : hash) {
    const bool digit = c >= '0' && c <= '9';
    const bool lower = c >= 'a' && c <= 'f';
    if (!digit && !lower) return false;
  }
  return true;
}
inline std::string validate_meta123(
    const RecoveryMeta123& meta, std::size_t payload_cap) {
  if (meta.project_name.empty() ||
      meta.project_name.size() > kMaxNameBytes123)
    return err("ProjectNameRefused",
               "bytes=" +
                   std::to_string(meta.project_name.size()));
  if (meta.scene_file.empty() ||
      meta.scene_file.size() > kMaxNameBytes123)
    return err("SceneFileRefused",
               "bytes=" +
                   std::to_string(meta.scene_file.size()));
  if (meta.saved_unix < 0)
    return err("SavedUnixRefused",
               "saved_unix=" +
                   std::to_string(meta.saved_unix));
  if (meta.saved_cursor < -1)
    return err("SavedCursorRefused",
               "saved_cursor=" +
                   std::to_string(meta.saved_cursor));
  if (!hash_shape_ok123(meta.payload_hash))
    return err("PayloadHashRefused",
               "hash_not_64_lower_hex");
  if (meta.payload_bytes == 0)
    return err("PayloadEmptyRefused", "payload_bytes=0");
  if (meta.payload_bytes > payload_cap)
    return err("PayloadOversizeRefused",
               "payload_bytes=" +
                   std::to_string(meta.payload_bytes) +
                   ":cap=" + std::to_string(payload_cap));
  return "";
}
}  // namespace detail

inline std::string validate_record123(
    const RecoveryRecord123& record,
    std::size_t payload_cap = kMaxPayloadBytes123) {
  if (!record.dirty)
    return detail::err("CleanRecoveryRefused",
                       "only_dirty_documents_autosave");
  return detail::validate_meta123(meta_of123(record),
                                  payload_cap);
}

// ---- New/old comparison ---------------------------
enum class Relation123 {
  SameContent,   // hash equal: nothing to gain
  RecoveryNewer, // autosave after the saved scene
  RecoveryOlder, // saved scene after the autosave
  SameMoment,    // equal unix times, content differs
  DiskUnknown,   // host could not time the scene
};

inline const char* relation_name123(Relation123 relation) {
  switch (relation) {
    case Relation123::SameContent: return "same_content";
    case Relation123::RecoveryNewer:
      return "recovery_newer";
    case Relation123::RecoveryOlder:
      return "recovery_older";
    case Relation123::SameMoment: return "same_moment";
    case Relation123::DiskUnknown: return "disk_unknown";
  }
  return "unknown";
}

struct Comparison123 {
  Relation123 relation = Relation123::DiskUnknown;
  bool same_content = false;
  // recovery saved_unix - disk unix; 0 when the
  // disk time is unknown.
  long long delta_s = 0;
  std::int64_t disk_unix = -1;  // -1 = unknown
  bool operator==(const Comparison123& other) const {
    return relation == other.relation &&
           same_content == other.same_content &&
           delta_s == other.delta_s &&
           disk_unix == other.disk_unix;
  }
};

// Compare a recovery meta against the saved
// scene: content hash first (equal content is
// same_content whatever the clocks say), then
// unix times. disk_unix < 0 means the host could
// not stat the scene file; disk_hash may be ""
// when the host did not hash it.
inline Comparison123 compare_recovery123(
    const RecoveryMeta123& meta, std::int64_t disk_unix,
    const std::string& disk_hash) {
  Comparison123 out;
  out.disk_unix = disk_unix;
  out.same_content = !disk_hash.empty() &&
                     disk_hash == meta.payload_hash;
  if (out.same_content) {
    out.relation = Relation123::SameContent;
    if (disk_unix >= 0)
      out.delta_s = static_cast<long long>(meta.saved_unix -
                                           disk_unix);
    return out;
  }
  if (disk_unix < 0) {
    out.relation = Relation123::DiskUnknown;
    return out;
  }
  out.delta_s =
      static_cast<long long>(meta.saved_unix - disk_unix);
  if (out.delta_s > 0)
    out.relation = Relation123::RecoveryNewer;
  else if (out.delta_s < 0)
    out.relation = Relation123::RecoveryOlder;
  else
    out.relation = Relation123::SameMoment;
  return out;
}

// ---- Prompt model ---------------------------------
enum class PromptAction123 { Recover, Discard, Later };

inline bool prompt_action_valid123(PromptAction123 action) {
  return action == PromptAction123::Recover ||
         action == PromptAction123::Discard ||
         action == PromptAction123::Later;
}

inline const char* prompt_action_name123(
    PromptAction123 action) {
  switch (action) {
    case PromptAction123::Recover: return "recover";
    case PromptAction123::Discard: return "discard";
    case PromptAction123::Later: return "later";
  }
  return "unknown";
}

struct Prompt123 {
  bool active = false;
  RecoveryMeta123 meta;
  Comparison123 comparison;
  std::size_t deferrals = 0;
  bool operator==(const Prompt123& other) const {
    return active == other.active && meta == other.meta &&
           comparison == other.comparison &&
           deferrals == other.deferrals;
  }
};

// ---- Scheduler state ------------------------------
// Session state. Times are caller-supplied
// monotonic seconds (the frame clock); -1 marks
// "never". Counters are explicit and reported by
// describe123; nothing is silently dropped.
struct State123 {
  Config123 config;
  bool tracking = false;  // a project is open
  DirtySample123 sample;
  bool has_sample = false;
  double dirty_since_s = -1.0;
  double last_autosave_s = -1.0;
  double last_attempt_s = -1.0;  // refused write backoff
  std::uint64_t last_autosaved_revision = 0;
  bool has_autosaved_revision = false;
  double last_now_s = 0.0;
  bool clock_started = false;
  Prompt123 prompt;
  std::size_t autosaves_written = 0;
  std::size_t autosave_refusals = 0;
  std::size_t prompts_shown = 0;
  std::size_t recovered_total = 0;
  std::size_t discarded_total = 0;
  std::size_t deferred_total = 0;
  std::size_t prompt_refusals = 0;
  bool operator==(const State123& other) const {
    return config == other.config &&
           tracking == other.tracking &&
           sample == other.sample &&
           has_sample == other.has_sample &&
           dirty_since_s == other.dirty_since_s &&
           last_autosave_s == other.last_autosave_s &&
           last_attempt_s == other.last_attempt_s &&
           last_autosaved_revision ==
               other.last_autosaved_revision &&
           has_autosaved_revision ==
               other.has_autosaved_revision &&
           last_now_s == other.last_now_s &&
           clock_started == other.clock_started &&
           prompt == other.prompt &&
           autosaves_written == other.autosaves_written &&
           autosave_refusals == other.autosave_refusals &&
           prompts_shown == other.prompts_shown &&
           recovered_total == other.recovered_total &&
           discarded_total == other.discarded_total &&
           deferred_total == other.deferred_total &&
           prompt_refusals == other.prompt_refusals;
  }
  bool dirty() const { return has_sample && sample.dirty; }
};

inline std::string validate_state123(const State123& state) {
  std::string error = validate_config123(state.config);
  if (!error.empty()) return error;
  if (state.has_sample) {
    error = validate_sample123(state.sample);
    if (!error.empty()) return error;
    if (state.sample.dirty && state.dirty_since_s < 0.0)
      return detail::err("StateInconsistentRefused",
                         "dirty_without_dirty_since");
    if (!state.sample.dirty && state.dirty_since_s >= 0.0)
      return detail::err("StateInconsistentRefused",
                         "clean_with_dirty_since");
  }
  if (state.prompt.active) {
    error = detail::validate_meta123(
        state.prompt.meta, kMaxPayloadBytes123);
    if (!error.empty()) return error;
  }
  return "";
}

namespace detail {
inline std::string check_clock123(const State123& state,
                                  double now_s,
                                  const char* what) {
  if (!finite(now_s) || now_s < 0.0)
    return err("InvalidTimeRefused",
               std::string(what) +
                   ":now_not_finite_nonnegative");
  if (state.clock_started && now_s < state.last_now_s)
    return err("ClockRegressionRefused",
               std::string(what) +
                   ":now_before_last_accepted");
  return "";
}
inline void accept_clock123(State123* state, double now_s) {
  state->last_now_s = now_s;
  state->clock_started = true;
}
}  // namespace detail

// Transactional config replace: a refused config
// leaves the live config (and state) untouched.
inline std::string set_config123(State123* state,
                                 const Config123& config) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_config123");
  const std::string error = validate_config123(config);
  if (!error.empty()) return error;
  state->config = config;
  return "";
}

// Begin / end tracking a project. Ending clears
// the dirty observation (the host removes the
// recovery file on a clean close itself); an
// undecided prompt survives an end so the host
// cannot lose it by closing the project under
// it -- resolving it stays possible.
inline std::string begin_tracking123(State123* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "begin_tracking123");
  if (state->tracking)
    return detail::err("AlreadyTrackingRefused",
                       "begin_tracking123");
  state->tracking = true;
  state->has_sample = false;
  state->sample = DirtySample123();
  state->dirty_since_s = -1.0;
  state->last_autosave_s = -1.0;
  state->last_attempt_s = -1.0;
  state->has_autosaved_revision = false;
  return "";
}

inline std::string end_tracking123(State123* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "end_tracking123");
  if (!state->tracking)
    return detail::err("NotTrackingRefused",
                       "end_tracking123");
  state->tracking = false;
  state->has_sample = false;
  state->sample = DirtySample123();
  state->dirty_since_s = -1.0;
  return "";
}

struct ObserveResult123 {
  std::string error;
  bool became_dirty = false;
  bool became_clean = false;
  double dirty_for_s = 0.0;
  bool ok() const { return error.empty(); }
};

// Feed one dirty sample at monotonic `now_s`.
// Clean -> dirty stamps dirty_since; dirty ->
// clean clears it (the host then removes the
// recovery file); dirty -> dirty keeps the
// original stamp, so the interval measures from
// the first unsaved edit, not the latest one.
inline ObserveResult123 observe123(
    State123* state, const DirtySample123& sample,
    double now_s) {
  ObserveResult123 out;
  if (state == nullptr) {
    out.error = detail::err("NullTarget", "observe123");
    return out;
  }
  out.error = validate_state123(*state);
  if (!out.error.empty()) return out;
  if (!state->tracking) {
    out.error = detail::err("NotTrackingRefused",
                            "observe123");
    return out;
  }
  out.error = validate_sample123(sample);
  if (!out.error.empty()) return out;
  out.error =
      detail::check_clock123(*state, now_s, "observe123");
  if (!out.error.empty()) return out;
  const bool was_dirty = state->dirty();
  detail::accept_clock123(state, now_s);
  state->sample = sample;
  state->has_sample = true;
  if (sample.dirty && !was_dirty) {
    state->dirty_since_s = now_s;
    out.became_dirty = true;
  } else if (!sample.dirty && was_dirty) {
    state->dirty_since_s = -1.0;
    out.became_clean = true;
  }
  if (sample.dirty)
    out.dirty_for_s = now_s - state->dirty_since_s;
  return out;
}

// ---- Due judgement --------------------------------
enum class DueReason123 {
  Due,
  Disabled,
  NotTracking,
  NoSample,
  Clean,
  PromptPending,
  AlreadyAutosaved,  // revision already on disk
  WaitingInterval,
};

inline const char* due_reason_name123(DueReason123 reason) {
  switch (reason) {
    case DueReason123::Due: return "due";
    case DueReason123::Disabled: return "disabled";
    case DueReason123::NotTracking: return "not_tracking";
    case DueReason123::NoSample: return "no_sample";
    case DueReason123::Clean: return "clean";
    case DueReason123::PromptPending:
      return "prompt_pending";
    case DueReason123::AlreadyAutosaved:
      return "already_autosaved";
    case DueReason123::WaitingInterval:
      return "waiting_interval";
  }
  return "unknown";
}

struct Due123 {
  std::string error;
  bool due = false;
  DueReason123 reason = DueReason123::Clean;
  // Seconds until due when waiting; 0 otherwise.
  double wait_s = 0.0;
  bool ok() const { return error.empty(); }
};

// Pure due judgement at injected `now_s` (does
// not mutate; a regressed clock refuses by name
// in the error field). The anchor is the latest
// of dirty_since, the last autosave and the last
// refused attempt that fall inside this dirty
// spell, so the first autosave lands one
// interval after the first unsaved edit and
// later ones are interval-spaced.
inline Due123 due123(const State123& state, double now_s) {
  Due123 out;
  out.error = validate_state123(state);
  if (!out.error.empty()) return out;
  out.error =
      detail::check_clock123(state, now_s, "due123");
  if (!out.error.empty()) return out;
  if (!state.config.enabled) {
    out.reason = DueReason123::Disabled;
    return out;
  }
  if (!state.tracking) {
    out.reason = DueReason123::NotTracking;
    return out;
  }
  if (!state.has_sample) {
    out.reason = DueReason123::NoSample;
    return out;
  }
  if (!state.sample.dirty) {
    out.reason = DueReason123::Clean;
    return out;
  }
  if (state.prompt.active) {
    out.reason = DueReason123::PromptPending;
    return out;
  }
  if (state.has_autosaved_revision &&
      state.last_autosaved_revision ==
          state.sample.revision) {
    out.reason = DueReason123::AlreadyAutosaved;
    return out;
  }
  double anchor = state.dirty_since_s;
  if (state.last_autosave_s > anchor)
    anchor = state.last_autosave_s;
  if (state.last_attempt_s > anchor)
    anchor = state.last_attempt_s;
  const double deadline = anchor + state.config.interval_s;
  if (now_s < deadline) {
    out.reason = DueReason123::WaitingInterval;
    out.wait_s = deadline - now_s;
    return out;
  }
  out.due = true;
  out.reason = DueReason123::Due;
  return out;
}

struct TickResult123 {
  std::string error;
  bool due = false;
  DueReason123 reason = DueReason123::Clean;
  double wait_s = 0.0;
  bool became_dirty = false;
  bool became_clean = false;
  bool ok() const { return error.empty(); }
};

// One scheduler tick: observe the sample, then
// judge due. This is the EditorApp frame entry.
inline TickResult123 tick123(State123* state,
                             const DirtySample123& sample,
                             double now_s) {
  TickResult123 out;
  const ObserveResult123 observed =
      observe123(state, sample, now_s);
  if (!observed.ok()) {
    out.error = observed.error;
    return out;
  }
  out.became_dirty = observed.became_dirty;
  out.became_clean = observed.became_clean;
  const Due123 due = due123(*state, now_s);
  out.error = due.error;
  out.due = due.due;
  out.reason = due.reason;
  out.wait_s = due.wait_s;
  return out;
}

// The host wrote the recovery file for the
// current revision at `now_s`.
inline std::string note_autosave_written123(State123* state,
                                            double now_s) {
  if (state == nullptr)
    return detail::err("NullTarget",
                       "note_autosave_written123");
  std::string error = validate_state123(*state);
  if (!error.empty()) return error;
  if (!state->tracking || !state->dirty())
    return detail::err("NotDirtyRefused",
                       "note_autosave_written123");
  error = detail::check_clock123(
      *state, now_s, "note_autosave_written123");
  if (!error.empty()) return error;
  detail::accept_clock123(state, now_s);
  state->last_autosave_s = now_s;
  state->last_autosaved_revision = state->sample.revision;
  state->has_autosaved_revision = true;
  state->autosaves_written += 1;
  return "";
}

// The host's write refused (named by the host):
// stamp the attempt so due backs off one
// interval, count it, return the refusal
// verbatim for the toast / status line.
inline std::string note_autosave_refused123(
    State123* state, double now_s,
    const std::string& refusal) {
  if (state == nullptr)
    return detail::err("NullTarget",
                       "note_autosave_refused123");
  if (refusal.empty())
    return detail::err("EmptyRefusalRefused",
                       "note_autosave_refused123");
  std::string error = validate_state123(*state);
  if (!error.empty()) return error;
  error = detail::check_clock123(
      *state, now_s, "note_autosave_refused123");
  if (!error.empty()) return error;
  detail::accept_clock123(state, now_s);
  state->last_attempt_s = now_s;
  state->autosave_refusals += 1;
  return refusal;
}

// ---- Prompt transactions --------------------------
// Raise the recovery prompt (project open found
// a strictly-parsed recovery file). One prompt
// at a time: raising over a standing prompt
// refuses by name, state untouched.
inline std::string begin_prompt123(
    State123* state, const RecoveryMeta123& meta,
    const Comparison123& comparison) {
  if (state == nullptr)
    return detail::err("NullTarget", "begin_prompt123");
  std::string error = validate_state123(*state);
  if (!error.empty()) return error;
  if (state->prompt.active)
    return detail::err("PromptAlreadyActiveRefused",
                       "begin_prompt123 project=" +
                           state->prompt.meta.project_name);
  error = detail::validate_meta123(meta,
                                   kMaxPayloadBytes123);
  if (!error.empty()) return error;
  state->prompt.active = true;
  state->prompt.meta = meta;
  state->prompt.comparison = comparison;
  state->prompt.deferrals = 0;
  state->prompts_shown += 1;
  return "";
}

struct ResolveResult123 {
  std::string error;  // "" when the action ran
  PromptAction123 action = PromptAction123::Later;
  // The callback itself resolved the prompt;
  // success, nothing left to clear here.
  bool already_gone = false;
  bool prompt_still_active = false;
  bool ok() const { return error.empty(); }
};

// Transactional three-action resolution. The
// callback performs the host effect (recover:
// re-adopt the payload document; discard: delete
// the recovery file; later: no effect beyond
// leaving both standing) and returns "" or a
// named refusal. Refusal: the prompt stays, the
// attempt is counted, the refusal is returned
// verbatim. Success: recover / discard clear the
// prompt, later keeps it and counts the
// deferral. Illegal action / no prompt / null
// callback refuse by name, state byte-identical.
inline ResolveResult123 resolve_prompt123(
    State123* state, PromptAction123 action,
    const std::function<std::string(
        PromptAction123, const RecoveryMeta123&)>&
        callback) {
  ResolveResult123 out;
  out.action = action;
  if (state == nullptr) {
    out.error =
        detail::err("NullTarget", "resolve_prompt123");
    return out;
  }
  out.error = validate_state123(*state);
  if (!out.error.empty()) return out;
  if (!prompt_action_valid123(action)) {
    out.error = detail::err(
        "IllegalPromptActionRefused",
        "action=" +
            std::to_string(static_cast<int>(action)));
    return out;
  }
  if (!state->prompt.active) {
    out.error = detail::err("NoPromptRefused",
                            "resolve_prompt123 action=" +
                                std::string(
                                    prompt_action_name123(
                                        action)));
    return out;
  }
  if (!callback) {
    out.error = detail::err("NullCallbackRefused",
                            "resolve_prompt123");
    return out;
  }
  const RecoveryMeta123 snapshot = state->prompt.meta;
  const std::string refusal = callback(action, snapshot);
  if (!state->prompt.active) {
    // The callback resolved it re-entrantly.
    if (!refusal.empty()) {
      state->prompt_refusals += 1;
      out.error = refusal;
      return out;
    }
    out.already_gone = true;
    return out;
  }
  if (!refusal.empty()) {
    state->prompt_refusals += 1;
    out.error = refusal;
    out.prompt_still_active = true;
    return out;
  }
  switch (action) {
    case PromptAction123::Recover:
      state->prompt = Prompt123();
      state->recovered_total += 1;
      break;
    case PromptAction123::Discard:
      state->prompt = Prompt123();
      state->discarded_total += 1;
      break;
    case PromptAction123::Later:
      state->prompt.deferrals += 1;
      state->deferred_total += 1;
      out.prompt_still_active = true;
      break;
  }
  return out;
}

// ---- Recovery file path ---------------------------
// One recovery slot per project, in the project
// root next to project.wfproj. The name carries
// no ".tmp" suffix, so the interrupted-manual-
// save scan in project open never mistakes it
// for a torn save.
inline constexpr const char* kRecoveryFilename123 =
    "shuttleforge_autosave123.recovery";

struct RecoveryPath123 {
  std::string error;  // "" when usable
  std::string path;
  bool ok() const { return error.empty(); }
};

inline RecoveryPath123 recovery_path123(
    const std::string& project_root) {
  RecoveryPath123 out;
  if (project_root.empty()) {
    out.error =
        detail::err("ProjectRootRefused", "empty_root");
    return out;
  }
  for (char c : project_root) {
    if (static_cast<unsigned char>(c) < 0x20) {
      out.error = detail::err("ProjectRootRefused",
                              "control_char");
      return out;
    }
  }
  if (project_root.find('\\') != std::string::npos) {
    out.error =
        detail::err("ProjectRootRefused", "backslash");
    return out;
  }
  std::string root = project_root;
  while (root.size() > 1 && root.back() == '/')
    root.pop_back();
  out.path = root + "/" + kRecoveryFilename123;
  return out;
}

// ---- Strict serialization -------------------------
//   shuttleforge-autosave123 v1
//   meta project=<esc> scene=<esc>
//        saved_unix=<i64> cursor=<u64>
//        saved_cursor=<i64> superseded=<0|1>
//        dirty=1 hash=<64 lower hex>
//        payload_bytes=<n>
//   payload-begin
//   <exactly n payload bytes>
//   payload-end
// (with a newline after the header, meta and
// begin lines, and one final newline after
// payload-end). Names percent-escape like the
// 118 recent paths. The payload is framed by
// byte count, so payload bytes that look like
// markers cannot break the frame; anything
// after the final newline refuses.
inline constexpr const char* kRecoveryHeader123 =
    "shuttleforge-autosave123 v1";

inline std::string serialize_recovery123(
    const RecoveryRecord123& record, std::string* out,
    std::size_t payload_cap = kMaxPayloadBytes123) {
  if (out == nullptr)
    return detail::err("NullTarget",
                       "serialize_recovery123");
  const std::string error =
      validate_record123(record, payload_cap);
  if (!error.empty()) return error;
  std::string text = kRecoveryHeader123;
  text += "\nmeta project=";
  text += recent118::escape_path118(record.project_name);
  text += " scene=";
  text += recent118::escape_path118(record.scene_file);
  text += " saved_unix=" +
          std::to_string(record.saved_unix);
  text += " cursor=" + std::to_string(record.cursor);
  text += " saved_cursor=" +
          std::to_string(record.saved_cursor);
  text += record.save_superseded ? " superseded=1"
                                 : " superseded=0";
  text += " dirty=1";
  text += " hash=" + record.payload_hash;
  text += " payload_bytes=" +
          std::to_string(record.payload.size());
  text += "\npayload-begin\n";
  text += record.payload;
  text += "\npayload-end\n";
  *out = std::move(text);
  return "";
}

namespace detail {
inline bool parse_u64_123(const std::string& text,
                          std::uint64_t* value) {
  if (text.empty()) return false;
  // Canonical form only: no leading zeros.
  if (text.size() > 1 && text[0] == '0') return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    const std::uint64_t digit =
        static_cast<std::uint64_t>(c - '0');
    if (result > (UINT64_MAX - digit) / 10) return false;
    result = result * 10 + digit;
  }
  *value = result;
  return true;
}
inline bool parse_i64_123(const std::string& text,
                          long long* value) {
  if (text.empty()) return false;
  if (text[0] == '-') {
    std::uint64_t magnitude = 0;
    if (!parse_u64_123(text.substr(1), &magnitude) ||
        magnitude == 0 ||
        magnitude >
            static_cast<std::uint64_t>(INT64_MAX) + 1)
      return false;
    *value = magnitude ==
                     static_cast<std::uint64_t>(INT64_MAX) + 1
                 ? static_cast<long long>(INT64_MIN)
                 : -static_cast<long long>(magnitude);
    return true;
  }
  std::uint64_t magnitude = 0;
  if (!parse_u64_123(text, &magnitude) ||
      magnitude > static_cast<std::uint64_t>(INT64_MAX))
    return false;
  *value = static_cast<long long>(magnitude);
  return true;
}
inline int hex_value123(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
inline std::string unescape_name123(const std::string& text,
                                    std::string* out) {
  std::string result;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const unsigned char byte =
        static_cast<unsigned char>(text[i]);
    if (byte < 0x21 || byte == 0x7f)
      return err("BadEscapeRefused", text);
    if (text[i] != '%') {
      result += text[i];
      continue;
    }
    if (i + 2 >= text.size())
      return err("BadEscapeRefused", text);
    const int hi = hex_value123(text[i + 1]);
    const int lo = hex_value123(text[i + 2]);
    if (hi < 0 || lo < 0)
      return err("BadEscapeRefused", text);
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  // Canonical: re-escaping must reproduce the
  // input, so an unescaped '=' or a lower-case
  // escape refuses instead of being tolerated.
  if (recent118::escape_path118(result) != text)
    return err("NonCanonicalEscapeRefused", text);
  *out = result;
  return "";
}
}  // namespace detail

// Strict transactional parse. A refused parse
// leaves *out untouched; every malformed shape
// is named (see the format note above).
inline std::string parse_recovery123(
    const std::string& text, RecoveryRecord123* out,
    std::size_t payload_cap = kMaxPayloadBytes123) {
  if (out == nullptr)
    return detail::err("NullTarget", "parse_recovery123");
  if (text.empty())
    return detail::err("EmptyDocumentRefused",
                       "parse_recovery123");
  if (text.find('\r') != std::string::npos)
    return detail::err("CarriageReturnRefused",
                       "parse_recovery123");
  const std::size_t header_end = text.find('\n');
  if (header_end == std::string::npos)
    return detail::err("BadHeaderRefused", text);
  const std::string header = text.substr(0, header_end);
  if (header != kRecoveryHeader123) {
    const std::string version_prefix =
        "shuttleforge-autosave123 v";
    if (header.compare(0, version_prefix.size(),
                       version_prefix) == 0)
      return detail::err(
          "RecoveryVersionMismatchRefused",
          "header=" + header +
              ":expected=" + kRecoveryHeader123);
    return detail::err("BadHeaderRefused", header);
  }
  const std::size_t meta_start = header_end + 1;
  const std::size_t meta_end = text.find('\n', meta_start);
  if (meta_end == std::string::npos)
    return detail::err("BadMetaLineRefused",
                       "missing_meta_line");
  const std::string meta_line =
      text.substr(meta_start, meta_end - meta_start);
  std::vector<std::string> fields;
  std::size_t at = 0;
  while (at < meta_line.size()) {
    const std::size_t space = meta_line.find(' ', at);
    if (space == std::string::npos) {
      fields.push_back(meta_line.substr(at));
      break;
    }
    fields.push_back(meta_line.substr(at, space - at));
    at = space + 1;
  }
  if (fields.size() != 10 || fields[0] != "meta")
    return detail::err("BadMetaLineRefused", meta_line);
  RecoveryRecord123 record;
  bool seen_project = false;
  bool seen_scene = false;
  bool seen_saved_unix = false;
  bool seen_cursor = false;
  bool seen_saved_cursor = false;
  bool seen_superseded = false;
  bool seen_dirty = false;
  bool seen_hash = false;
  bool seen_payload_bytes = false;
  std::uint64_t payload_bytes = 0;
  for (std::size_t f = 1; f < fields.size(); ++f) {
    const std::string& field = fields[f];
    const std::size_t eq = field.find('=');
    if (eq == std::string::npos || eq == 0)
      return detail::err("BadFieldRefused", field);
    const std::string key = field.substr(0, eq);
    const std::string value = field.substr(eq + 1);
    if (key == "project" || key == "scene") {
      bool& seen = key == "project" ? seen_project
                                    : seen_scene;
      if (seen)
        return detail::err("DuplicateFieldRefused", key);
      seen = true;
      std::string unescaped;
      const std::string error =
          detail::unescape_name123(value, &unescaped);
      if (!error.empty()) return error;
      if (key == "project")
        record.project_name = unescaped;
      else
        record.scene_file = unescaped;
    } else if (key == "saved_unix" ||
               key == "saved_cursor") {
      bool& seen = key == "saved_unix"
                       ? seen_saved_unix
                       : seen_saved_cursor;
      if (seen)
        return detail::err("DuplicateFieldRefused", key);
      seen = true;
      long long parsed = 0;
      if (!detail::parse_i64_123(value, &parsed))
        return detail::err("BadIntegerRefused", field);
      if (key == "saved_unix")
        record.saved_unix = parsed;
      else
        record.saved_cursor = parsed;
    } else if (key == "cursor" ||
               key == "payload_bytes") {
      bool& seen = key == "cursor" ? seen_cursor
                                   : seen_payload_bytes;
      if (seen)
        return detail::err("DuplicateFieldRefused", key);
      seen = true;
      std::uint64_t parsed = 0;
      if (!detail::parse_u64_123(value, &parsed))
        return detail::err("BadIntegerRefused", field);
      if (key == "cursor")
        record.cursor = parsed;
      else
        payload_bytes = parsed;
    } else if (key == "superseded" || key == "dirty") {
      bool& seen = key == "superseded" ? seen_superseded
                                       : seen_dirty;
      if (seen)
        return detail::err("DuplicateFieldRefused", key);
      seen = true;
      if (value != "0" && value != "1")
        return detail::err("BadFlagRefused", field);
      if (key == "superseded")
        record.save_superseded = value == "1";
      else
        record.dirty = value == "1";
    } else if (key == "hash") {
      if (seen_hash)
        return detail::err("DuplicateFieldRefused", key);
      seen_hash = true;
      record.payload_hash = value;
    } else {
      return detail::err("UnknownFieldRefused", key);
    }
  }
  if (!seen_project || !seen_scene || !seen_saved_unix ||
      !seen_cursor || !seen_saved_cursor ||
      !seen_superseded || !seen_dirty || !seen_hash ||
      !seen_payload_bytes)
    return detail::err("MissingFieldRefused", meta_line);
  if (payload_bytes > payload_cap)
    return detail::err(
        "PayloadOversizeRefused",
        "payload_bytes=" + std::to_string(payload_bytes) +
            ":cap=" + std::to_string(payload_cap));
  const std::string begin_marker = "payload-begin\n";
  const std::size_t payload_start = meta_end + 1;
  if (text.compare(payload_start, begin_marker.size(),
                   begin_marker) != 0)
    return detail::err("BadPayloadFrameRefused",
                       "missing_payload_begin");
  const std::size_t payload_at =
      payload_start + begin_marker.size();
  const std::size_t payload_len =
      static_cast<std::size_t>(payload_bytes);
  const std::string end_marker = "\npayload-end\n";
  if (payload_at + payload_len + end_marker.size() !=
      text.size())
    return detail::err(
        "PayloadLengthMismatchRefused",
        "declared=" + std::to_string(payload_bytes) +
            ":file_bytes=" + std::to_string(text.size()));
  if (text.compare(payload_at + payload_len,
                   end_marker.size(), end_marker) != 0)
    return detail::err("BadPayloadFrameRefused",
                       "missing_payload_end");
  record.payload = text.substr(payload_at, payload_len);
  const std::string error =
      validate_record123(record, payload_cap);
  if (!error.empty()) return error;
  *out = std::move(record);
  return "";
}

struct RecoveryWrite123 {
  std::string error;  // "" when text may be written
  std::string path;
  std::string text;
  bool ok() const { return error.empty(); }
};

// Prepare a recovery write (the recent119
// shape): the serialized text is re-parsed and
// re-serialized before it may land, so what
// reaches disk is exactly what the next open
// will accept. The host writes it atomically.
inline RecoveryWrite123 prepare_recovery_write123(
    const std::string& project_root,
    const RecoveryRecord123& record,
    std::size_t payload_cap = kMaxPayloadBytes123) {
  RecoveryWrite123 out;
  const RecoveryPath123 path = recovery_path123(project_root);
  if (!path.ok()) {
    out.error = path.error;
    return out;
  }
  std::string text;
  std::string error =
      serialize_recovery123(record, &text, payload_cap);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  RecoveryRecord123 round_trip;
  error = parse_recovery123(text, &round_trip, payload_cap);
  std::string reserialized;
  const std::string reserialize_error =
      error.empty() ? serialize_recovery123(
                          round_trip, &reserialized,
                          payload_cap)
                    : error;
  if (!error.empty() || !(round_trip == record) ||
      !reserialize_error.empty() || reserialized != text) {
    out.error = detail::err("RecoveryWriteRefused",
                            "round_trip_failed:" + error);
    return out;
  }
  out.path = path.path;
  out.text = std::move(text);
  return out;
}

// Deterministic UTC rendering of a unix time for
// the prompt card (no localtime, no locale):
// civil-from-days arithmetic. Negative input is
// the unknown marker the caller replaces.
inline std::string format_unix_utc123(std::int64_t unix_s) {
  if (unix_s < 0) return "unknown";
  const long long days = static_cast<long long>(unix_s / 86400);
  const long long secs = static_cast<long long>(unix_s % 86400);
  // Howard Hinnant's civil_from_days.
  const long long z = days + 719468;
  const long long era = (z >= 0 ? z : z - 146096) / 146097;
  const long long doe = z - era * 146097;
  const long long yoe =
      (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const long long y = yoe + era * 400;
  const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const long long mp = (5 * doy + 2) / 153;
  const long long day = doy - (153 * mp + 2) / 5 + 1;
  const long long month = mp < 10 ? mp + 3 : mp - 9;
  const long long year = month <= 2 ? y + 1 : y;
  const auto pad = [](long long value, int width) {
    std::string text = std::to_string(value);
    while (static_cast<int>(text.size()) < width)
      text = "0" + text;
    return text;
  };
  return pad(year, 4) + "-" + pad(month, 2) + "-" +
         pad(day, 2) + " " + pad(secs / 3600, 2) + ":" +
         pad((secs % 3600) / 60, 2) + ":" +
         pad(secs % 60, 2) + " UTC";
}

// ---- Copy (en / zh, authored) ---------------------
// Every zh string this layer or EditorApp's
// autosave events draw. Keep in lockstep with
// i18n106::authored_autosave_zh_copy106;
// test_editor123 asserts atlas coverage of
// drawn_zh_copy123().
struct Copy123 {
  std::string title = "Recover unsaved changes";
  std::string detail_newer =
      "An autosave is newer than the saved scene.";
  std::string detail_older =
      "An autosave exists, but the saved scene is "
      "newer.";
  std::string detail_same =
      "An autosave matches the saved scene content.";
  std::string detail_unknown =
      "An autosave from a previous session was found.";
  std::string project_label = "Project";
  std::string autosaved_label = "Autosaved";
  std::string saved_label = "Saved";
  std::string unknown_time = "unknown";
  std::string recover = "Recover";
  std::string discard = "Discard";
  std::string later = "Later";
  std::string autosave_done = "Autosaved";
  std::string autosave_failed = "Autosave failed";
  std::string recovered = "Recovery applied";
  std::string discarded = "Recovery discarded";
  std::string deferred = "Recovery postponed";
  std::string dirty_label = "Unsaved changes";
  std::string clean_label = "Saved";
  std::string interval_label = "Autosave interval (s)";
  std::string enabled_label = "Autosave enabled";
  std::string detail_for(Relation123 relation) const {
    switch (relation) {
      case Relation123::RecoveryNewer:
        return detail_newer;
      case Relation123::RecoveryOlder:
        return detail_older;
      case Relation123::SameContent:
        return detail_same;
      case Relation123::SameMoment:
      case Relation123::DiskUnknown:
        return detail_unknown;
    }
    return detail_unknown;
  }
  std::string action_label(PromptAction123 action) const {
    switch (action) {
      case PromptAction123::Recover: return recover;
      case PromptAction123::Discard: return discard;
      case PromptAction123::Later: return later;
    }
    return later;
  }
};

inline Copy123 copy123(i18n106::Language language) {
  Copy123 copy;
  if (language != i18n106::Language::ZhCn) return copy;
  copy.title = "恢复未保存的修改";
  copy.detail_newer = "自动保存比已保存的场景更新。";
  copy.detail_older = "存在自动保存，但已保存的场景更新。";
  copy.detail_same = "自动保存与已保存场景内容相同。";
  copy.detail_unknown = "发现上次会话的自动保存。";
  copy.project_label = "项目";
  copy.autosaved_label = "自动保存时间";
  copy.saved_label = "保存时间";
  copy.unknown_time = "未知";
  copy.recover = "恢复";
  copy.discard = "丢弃";
  copy.later = "稍后";
  copy.autosave_done = "已自动保存";
  copy.autosave_failed = "自动保存失败";
  copy.recovered = "已应用恢复";
  copy.discarded = "已丢弃恢复";
  copy.deferred = "已推迟恢复";
  copy.dirty_label = "未保存的修改";
  copy.clean_label = "已保存";
  copy.interval_label = "自动保存间隔（秒）";
  copy.enabled_label = "启用自动保存";
  return copy;
}

inline std::vector<std::string> drawn_zh_copy123() {
  const Copy123 copy = copy123(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.detail_newer);
  out.push_back(copy.detail_older);
  out.push_back(copy.detail_same);
  out.push_back(copy.detail_unknown);
  out.push_back(copy.project_label);
  out.push_back(copy.autosaved_label);
  out.push_back(copy.saved_label);
  out.push_back(copy.unknown_time);
  out.push_back(copy.recover);
  out.push_back(copy.discard);
  out.push_back(copy.later);
  out.push_back(copy.autosave_done);
  out.push_back(copy.autosave_failed);
  out.push_back(copy.recovered);
  out.push_back(copy.discarded);
  out.push_back(copy.deferred);
  out.push_back(copy.dirty_label);
  out.push_back(copy.clean_label);
  out.push_back(copy.interval_label);
  out.push_back(copy.enabled_label);
  return out;
}

// ---- Toast120 notification specs ------------------
// Autosave events announce through the 120
// queue. The prompt-found toast carries the
// recover action (the overlay card is the
// primary surface; the toast is the sticky
// reminder), a failed write is a sticky error
// with a retry action, the rest are timed.
enum class ToastEvent123 {
  Written,
  WriteFailed,
  PromptFound,
  Recovered,
  Discarded,
  Deferred,
};

inline toast120::PushSpec120 toast_spec123(
    ToastEvent123 event, i18n106::Language language,
    const std::string& detail) {
  const Copy123 copy = copy123(language);
  const toast120::Copy120 toast_copy =
      toast120::copy120(language);
  toast120::PushSpec120 spec;
  spec.message = detail;
  switch (event) {
    case ToastEvent123::Written:
      spec.level = toast120::Level120::Info;
      spec.title = copy.autosave_done;
      spec.dedup_key = "autosave123.written";
      spec.ttl_s = 3.0;
      break;
    case ToastEvent123::WriteFailed:
      spec.level = toast120::Level120::Error;
      spec.title = copy.autosave_failed;
      spec.dedup_key = "autosave123.write_failed";
      spec.ttl_s = 0.0;  // sticky until retried
      spec.action_id = "retry_autosave123";
      spec.action_label = toast_copy.retry;
      break;
    case ToastEvent123::PromptFound:
      spec.level = toast120::Level120::Warning;
      spec.title = copy.title;
      spec.dedup_key = "autosave123.prompt";
      spec.ttl_s = 0.0;  // sticky until decided
      spec.action_id = "autosave_recover123";
      spec.action_label = copy.recover;
      break;
    case ToastEvent123::Recovered:
      spec.level = toast120::Level120::Success;
      spec.title = copy.recovered;
      spec.dedup_key = "autosave123.recovered";
      spec.ttl_s = 4.0;
      break;
    case ToastEvent123::Discarded:
      spec.level = toast120::Level120::Info;
      spec.title = copy.discarded;
      spec.dedup_key = "autosave123.discarded";
      spec.ttl_s = 4.0;
      break;
    case ToastEvent123::Deferred:
      spec.level = toast120::Level120::Warning;
      spec.title = copy.deferred;
      spec.dedup_key = "autosave123.prompt";
      spec.ttl_s = 6.0;
      spec.action_id = "autosave_recover123";
      spec.action_label = copy.recover;
      break;
  }
  return spec;
}

inline std::string describe123(
    const State123& state,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  return "Autosave123 panels=" +
         std::to_string(registry.panels.size()) +
         " registered=false overlay=true"
         " enabled=" +
         std::string(state.config.enabled ? "true"
                                          : "false") +
         " interval_s=" +
         std::to_string(
             static_cast<long long>(state.config.interval_s)) +
         " tracking=" +
         std::string(state.tracking ? "true" : "false") +
         " dirty=" +
         std::string(state.dirty() ? "true" : "false") +
         " cursor=" +
         std::to_string(state.sample.cursor) +
         " saved_cursor=" +
         std::to_string(state.sample.saved_cursor) +
         " superseded=" +
         std::string(state.sample.save_superseded
                         ? "true"
                         : "false") +
         " prompt=" +
         std::string(state.prompt.active ? "active"
                                         : "none") +
         " relation=" +
         relation_name123(state.prompt.comparison.relation) +
         " written=" +
         std::to_string(state.autosaves_written) +
         " write_refusals=" +
         std::to_string(state.autosave_refusals) +
         " prompts=" + std::to_string(state.prompts_shown) +
         " recovered=" +
         std::to_string(state.recovered_total) +
         " discarded=" +
         std::to_string(state.discarded_total) +
         " deferred=" +
         std::to_string(state.deferred_total) +
         " prompt_refusals=" +
         std::to_string(state.prompt_refusals) +
         " real_window=NOT_VERIFIED"
         " real_click=NOT_VERIFIED"
         " gpu_upload=NOT_VERIFIED"
         " crash_recovery_e2e=NOT_VERIFIED"
         " a3_online_authorized=false";
}

// ---- Prompt overlay rendering ---------------------
struct PromptProbe123 {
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
  std::string title;
  std::string detail;
  // Click request for the host to perform via
  // resolve_prompt123; rendering never mutates.
  bool clicked = false;
  PromptAction123 clicked_action = PromptAction123::Later;
  bool ok() const { return error.empty(); }
};

inline constexpr float kPromptCardWidth123 = 540.0f;

namespace detail {
inline ImVec4 token_color123(const theme108::Theme& theme,
                             theme108::Token token,
                             theme108::Color fallback) {
  return theme108::to_imvec4(
      theme.color_or(token, fallback));
}
}  // namespace detail

// Draw the centred recovery prompt card inside
// an already-begun ImGui frame. No active prompt
// draws no card and is not an error, but still
// Begins the 1x1-style idle window (the toast120
// display-order guard). Themed from the 108
// tokens: panel_alt card, border_strong edge,
// warning level bar (the theme's chromatic
// caution token), text / text_secondary copy --
// no new colour.
inline std::string render_prompt123(
    const State123& state, const theme108::Theme& theme,
    i18n106::Language language, PromptProbe123* probe) {
  PromptProbe123 local;
  PromptProbe123& out = probe != nullptr ? *probe : local;
  out = PromptProbe123();
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_prompt123");
    return out.error;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const auto begin_idle = [&display]() {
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
    ImGui::Begin("###autosave_prompt123", nullptr,
                 idle_flags);
    ImGui::End();
  };
  out.error = validate_state123(state);
  if (!out.error.empty()) {
    begin_idle();
    return out.error;
  }
  out.error = theme108::validate_theme(theme);
  if (!out.error.empty()) {
    begin_idle();
    return out.error;
  }
  if (!state.prompt.active) {
    begin_idle();
    return "";
  }

  const Copy123 copy = copy123(language);
  const RecoveryMeta123& meta = state.prompt.meta;
  const Comparison123& comparison = state.prompt.comparison;
  out.title = copy.title;
  out.detail = copy.detail_for(comparison.relation);
  const std::string project_line =
      copy.project_label + ": " + meta.project_name +
      " (" + meta.scene_file + ")";
  const std::string autosaved_line =
      copy.autosaved_label + ": " +
      format_unix_utc123(meta.saved_unix);
  const std::string saved_line =
      copy.saved_label + ": " +
      (comparison.disk_unix >= 0
           ? format_unix_utc123(comparison.disk_unix)
           : copy.unknown_time);

  const float width =
      std::min(kPromptCardWidth123,
               std::max(280.0f, display.x - 32.0f));
  const float line = ImGui::GetTextLineHeight();
  const float text_width = width - 32.0f;
  const ImVec2 detail_size = ImGui::CalcTextSize(
      out.detail.c_str(), nullptr, false, text_width);
  float height = 16.0f + line;          // title
  height += 6.0f + detail_size.y;       // detail
  height += 6.0f + line * 3.0f + 8.0f;  // meta lines
  height += 10.0f + ImGui::GetFrameHeight();
  height += 16.0f;
  const float x = (display.x - width) * 0.5f;
  const float y = (display.y - height) * 0.5f;
  out.x0 = x;
  out.y0 = y;
  out.x1 = x + width;
  out.y1 = y + height;

  const ImVec4 card_bg = detail::token_color123(
      theme, theme108::Token::PanelAlt,
      theme108::gray(28));
  const ImVec4 card_edge = detail::token_color123(
      theme, theme108::Token::BorderStrong,
      theme108::gray(74));
  const ImVec4 text_color = detail::token_color123(
      theme, theme108::Token::Text, theme108::gray(242));
  const ImVec4 secondary = detail::token_color123(
      theme, theme108::Token::TextSecondary,
      theme108::gray(184));
  const ImVec4 warning = detail::token_color123(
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
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  const ImGuiWindowFlags flags =
      ImGuiWindowFlags_NoTitleBar |
      ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
      ImGuiWindowFlags_NoScrollbar |
      ImGuiWindowFlags_NoSavedSettings |
      ImGuiWindowFlags_NoFocusOnAppearing |
      ImGuiWindowFlags_NoNav |
      ImGuiWindowFlags_NoBackground;
  if (ImGui::Begin("###autosave_prompt123", nullptr, flags)) {
    if (ImGuiWindow* window =
            ImGui::FindWindowByName(
                "###autosave_prompt123");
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
    const std::string meta_lines[3] = {project_line,
                                       autosaved_line,
                                       saved_line};
    for (const std::string& meta_line : meta_lines) {
      ImGui::SetCursorScreenPos(
          ImVec2(x + 16.0f, cursor_y));
      ImGui::PushStyleColor(ImGuiCol_Text, secondary);
      ImGui::Text("%s", meta_line.c_str());
      ImGui::PopStyleColor();
      cursor_y += line + 2.0f;
    }
    cursor_y += 8.0f;
    ImGui::SetCursorScreenPos(ImVec2(x + 16.0f, cursor_y));
    const PromptAction123 actions[3] = {
        PromptAction123::Recover, PromptAction123::Discard,
        PromptAction123::Later};
    for (int i = 0; i < 3; ++i) {
      if (i > 0) ImGui::SameLine();
      if (ImGui::Button(
              copy.action_label(actions[i]).c_str())) {
        out.clicked = true;
        out.clicked_action = actions[i];
      }
      const ImVec2 min = ImGui::GetItemRectMin();
      const ImVec2 max = ImGui::GetItemRectMax();
      if (actions[i] == PromptAction123::Recover) {
        out.recover_x0 = min.x;
        out.recover_y0 = min.y;
        out.recover_x1 = max.x;
        out.recover_y1 = max.y;
      } else if (actions[i] == PromptAction123::Discard) {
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
// (which needs an RHI device). The prompt card is
// the real render_prompt123 and the toast stack
// the real toast120 overlay (ticked at `now_s`
// here, the same order EditorApp::frame uses:
// toast stack first, prompt above it). Real
// window / real click / GPU NOT_VERIFIED.
struct WholeWindowProbe123 {
  std::string error;
  int menu_labels = 0;
  int panel_titles = 0;
  std::size_t view_menu_items = 0;
  std::size_t dock_seed_entries = 0;
  std::size_t expired_this_frame = 0;
  PromptProbe123 prompt;
  toast120::OverlayProbe120 toast_overlay;
  bool ok() const { return error.empty(); }
};

inline std::string render_whole_window123(
    const State123& state, toast120::ToastQueue120* toasts,
    const settings110::EditorSettings110& settings,
    const settings111::LocalizedCopy111& copy,
    const theme108::Theme& theme, double now_s,
    WholeWindowProbe123* probe,
    const registry73::PanelRegistry& registry =
        recent118::app_registry118()) {
  WholeWindowProbe123 local;
  WholeWindowProbe123& out = probe != nullptr ? *probe : local;
  out = WholeWindowProbe123();
  if (toasts == nullptr) {
    out.error = detail::err("NullTarget",
                            "render_whole_window123");
    return out.error;
  }
  if (ImGui::GetCurrentContext() == nullptr) {
    out.error = detail::err("NoImGuiContextRefused",
                            "render_whole_window123");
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
      window75::build_view_menu(registry, settings.visibility);
  if (!view_menu.ok()) {
    out.error = view_menu.error;
    return out.error;
  }
  out.view_menu_items = view_menu.item_count;
  const window75::DockSeed seed =
      window75::build_dock_seed(registry, settings.visibility);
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
  out.expired_this_frame = tick.expired_ids.size();

  const Copy123 autosave_copy =
      copy123(settings.language.current);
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
  const float left_width = 320.0f;
  const float status_height = 24.0f;
  const float body_height =
      display.y - menu_height - status_height;

  ImGui::SetNextWindowPos(ImVec2(0.0f, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(left_width, body_height),
                           ImGuiCond_Always);
  const ImGuiWindowFlags panel_flags =
      ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
      ImGuiWindowFlags_NoCollapse;
  if (ImGui::Begin("Panels###panels123", nullptr,
                   panel_flags)) {
    for (const char* id : recent118::kEvidencePanelIds118) {
      ImGui::Text("  %s", copy.panel_title(id).c_str());
      ++out.panel_titles;
    }
    ImGui::Separator();
    ImGui::Text("panels=%zu stubs=%zu", out.view_menu_items,
                recent118::stub_remaining118(registry));
    ImGui::TextWrapped("%s",
                       describe123(state, registry).c_str());
  }
  ImGui::End();

  ImGui::SetNextWindowPos(ImVec2(left_width, menu_height),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(
      ImVec2(display.x - left_width, body_height),
      ImGuiCond_Always);
  if (ImGui::Begin("Viewport###viewport123", nullptr,
                   panel_flags)) {
    ImGui::TextWrapped("%s", autosave_copy.title.c_str());
    ImGui::Text("%s: %s", autosave_copy.enabled_label.c_str(),
                state.config.enabled ? "true" : "false");
    ImGui::Text("%s: %lld",
                autosave_copy.interval_label.c_str(),
                static_cast<long long>(
                    state.config.interval_s));
    ImGui::TextWrapped(
        "%s", state.dirty()
                  ? autosave_copy.dirty_label.c_str()
                  : autosave_copy.clean_label.c_str());
    ImGui::TextWrapped("%s",
                       describe123(state, registry).c_str());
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
  if (ImGui::Begin("StatusBar###status123", nullptr,
                   status_flags)) {
    ImGui::Text("Saved | Objects: 0 | Theme: %s | Ready",
                theme.name.c_str());
  }
  ImGui::End();

  std::string error = toast120::render_overlay120(
      *toasts, theme, settings.language.current, now_s,
      &out.toast_overlay);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  error = render_prompt123(state, theme,
                           settings.language.current,
                           &out.prompt);
  if (!error.empty()) {
    out.error = error;
    return out.error;
  }
  return "";
}

}  // namespace wf::editor::autosave123
