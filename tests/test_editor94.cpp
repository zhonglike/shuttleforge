// Ninety-fourth cut B group: shortcut no-backend 8
// actions gain real backends. Covers
// editor_actions94.h + the dispatch93 coverage update:
//   - coverage: all 29 chords execute (25 real + 3
//     panel + 1 native ImGui, 0 no-backend refused);
//     the eight actions94 ids are exactly the former
//     refusals and now route to the host;
//   - save_scene_as: path/extension validation,
//     proposal seeding, overwrite-confirmation gate
//     (unconfirmed existing target preserved byte for
//     byte), atomic write of the plan via tmp+rename
//     in a temp dir, session state machine refusals;
//   - play/stop: PlayMode state machine over the
//     sequencer56 transport, illegal edges refused by
//     name (already playing / not playing /
//     Simulate->PlayInEditor), pause/resume, caller-
//     driven advance while playing;
//   - import_content: import55 queue session, enqueue
//     validation, drain failure isolation (bad pack
//     fails alone, later pack still ready);
//   - add_node: blueprint56 palette kinds, explicit
//     duplicate title refused, auto titles unique,
//     AICL script node refused (A3 unauthorized, no
//     AiPolicy widening), graph validates;
//   - sequencer_keyframe: key at frame-snapped
//     playhead with curve-sampled value, duplicate
//     time refused, no-clip / locked-track refused;
//   - find_in_text: Outliner+Content search, cycling,
//     refresh after document change, empty/no-match
//     refusals;
//   - reset_details: field defaults planned from
//     document.h, already-default / read-only /
//     unknown / absent / no-default / locked refused,
//     apply + snapshot restore (undo equivalent at
//     this layer; EditorApp applies via the command
//     stack).
//
// Honest caliber: EditorApp wiring is syntax-checked
// only here; real-window GUI, real clicks/key presses,
// the native file dialog and PIE runtime simulation
// are NOT_VERIFIED (development VM has no DISPLAY).
// A3 unauthorized, AiPolicy not widened. Own main,
// single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Wpedantic -Werror
//   tests/test_editor94.cpp -o /tmp/test_editor94
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "weftforge/editor/editor_actions94.h"
#include "weftforge/editor/editor_dispatch93.h"

namespace {

using namespace wf::editor;
namespace a94 = actions94;
namespace d93 = dispatch93;

int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool starts_with(const std::string& text, const char* prefix) {
  return text.rfind(prefix, 0) == 0;
}
bool contains(const std::string& text, const char* needle) {
  return text.find(needle) != std::string::npos;
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

std::string read_file(const std::filesystem::path& path) {
  std::ifstream in(path, std::ios::binary);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}
// The atomic publish EditorApp performs through the
// core writer (tmp + rename), reproduced at test scale
// to prove the plan path/overwrite semantics.
bool atomic_write(const std::filesystem::path& path,
                  const std::string& text) {
  const std::filesystem::path tmp =
      path.string() + ".tmp-test94";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    out << text;
    out.flush();
    if (!out) return false;
  }
  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);
  return !ec;
}

void test_caliber_and_coverage() {
  check(!a94::kRealWindowVerified, "real window NOT_VERIFIED");
  check(!a94::kRealClickVerified, "real click NOT_VERIFIED");
  check(!a94::kNativeFileDialogVerified,
        "native file dialog NOT_VERIFIED");
  check(!a94::kPieRuntimeVerified, "PIE runtime NOT_VERIFIED");
  check(!a94::kA3OnlineAuthorized, "A3 unauthorized");
  check(!a94::kAiPolicyWidened, "AiPolicy not widened");
  check(a94::is_backend_action94("save_scene_as"), "save_as backend");
  check(a94::is_backend_action94("play_in_editor"), "play backend");
  check(a94::is_backend_action94("stop_play"), "stop backend");
  check(a94::is_backend_action94("import_content"),
        "import backend");
  check(a94::is_backend_action94("add_node"), "add_node backend");
  check(a94::is_backend_action94("sequencer_keyframe"),
        "keyframe backend");
  check(a94::is_backend_action94("find_in_text"), "find backend");
  check(a94::is_backend_action94("reset_details"),
        "reset backend");
  check(!a94::is_backend_action94("save_scene"),
        "save_scene not in actions94 set");
  check(!a94::is_backend_action94("undo"), "undo not in set");

  const d93::CoverageReport93 report =
      d93::validate_coverage93(shortcuts73::default_table());
  check(report.ok(), "coverage matches master table");
  check(report.total == 29, "coverage total 29");
  check(report.real_action == 25, "25 real actions");
  check(report.panel_action == 3, "3 panel actions");
  check(report.native_imgui == 1, "1 native imgui");
  check(report.no_backend_refused == 0, "0 no-backend refused");
  check(report.executed() == 29, "29 executed of 29");
  for (const char* id : a94::kBackendActions94) {
    const d93::CoverageEntry93* coverage = d93::coverage_for(id);
    check(coverage != nullptr, "actions94 coverage exists");
    check(coverage != nullptr &&
              coverage->backend == d93::DispatchBackend::RealAction,
          "actions94 action is real backend");
  }
  check(contains(d93::describe_dispatch93(),
                 "no_backend_refused=0"),
        "describe shows zero refusals");
  const a94::Actions94State state;
  const std::string desc = a94::describe_actions94(state);
  check(contains(desc, "backends=8"), "describe backends=8");
  check(contains(desc, "native_file_dialog=NOT_VERIFIED"),
        "describe dialog NOT_VERIFIED");
  check(contains(desc, "pie_runtime=NOT_VERIFIED"),
        "describe PIE NOT_VERIFIED");
  check(contains(desc, "A3=unauthorized"), "describe A3");
}

void test_save_as_validation() {
  check(a94::validate_scene_path("scenes/main.wfscene").empty(),
        "relative scene path ok");
  check(a94::validate_scene_path("/tmp/proj/scenes/a.wfscene")
            .empty(),
        "absolute scene path ok");
  check(a94::validate_scene_path("scenes/A.WFSCENE").empty(),
        "extension case-insensitive");
  check(starts_with(a94::validate_scene_path(""),
                    "SaveAsPathEmpty"),
        "empty path refused");
  check(contains(a94::validate_scene_path("scenes\\a.wfscene"),
                 "reason=backslash"),
        "backslash refused");
  check(contains(a94::validate_scene_path("../a.wfscene"),
                 "reason=dotdot"),
        "dotdot refused");
  check(contains(a94::validate_scene_path("scenes/../a.wfscene"),
                 "reason=dotdot"),
        "inner dotdot refused");
  check(starts_with(a94::validate_scene_path("scenes/a.json"),
                    "SaveAsExtensionInvalid"),
        "wrong extension refused");
  check(starts_with(a94::validate_scene_path("scenes/a"),
                    "SaveAsExtensionInvalid"),
        "missing extension refused");
  check(contains(a94::validate_scene_path("scenes/.wfscene"),
                 "reason=empty_stem"),
        "empty stem refused");
  check(contains(a94::validate_scene_path("scenes/a.wfscene/"),
                 "reason=trailing_slash"),
        "trailing slash refused");
  check(contains(a94::validate_scene_path("scenes//a.wfscene"),
                 "reason=empty_component"),
        "empty component refused");
  std::string control = "scenes/a";
  control.push_back('\x01');
  control += ".wfscene";
  check(contains(a94::validate_scene_path(control),
                 "reason=control_char"),
        "control char refused");
  check(a94::scene_basename("a/b/c.wfscene") == "c.wfscene",
        "basename");
  check(a94::scene_directory("a/b/c.wfscene") == "a/b",
        "directory");
  check(a94::scene_directory("c.wfscene").empty(),
        "directory empty for bare name");
  check(a94::scene_directory("/c.wfscene") == "/",
        "directory root");
  check(a94::save_as_proposal("proj/scenes/main.wfscene") ==
            "proj/scenes/main_copy.wfscene",
        "proposal beside current");
  check(a94::save_as_proposal("main.wfscene") ==
            "main_copy.wfscene",
        "proposal bare name");
  check(a94::save_as_proposal("/main.wfscene") ==
            "/main_copy.wfscene",
        "proposal root");
}

void test_save_as_session_and_write() {
  namespace fs = std::filesystem;
  std::error_code ec;
  const fs::path dir =
      fs::temp_directory_path(ec) / "wf_actions94_test";
  fs::remove_all(dir, ec);
  fs::create_directories(dir / "scenes", ec);
  const std::string current =
      (dir / "scenes" / "main.wfscene").string();
  check(atomic_write(current, "{\"scene\":\"original\"}"),
        "seed current scene file");

  a94::SaveAsSession session;
  check(session.state() == a94::SaveAsState::Idle, "session idle");
  const a94::SaveAsPlan idle_plan =
      session.confirm("scenes/x.wfscene", false, false);
  check(starts_with(idle_plan.error, "SaveAsNotOpen"),
        "confirm while idle refused");
  check(starts_with(session.cancel().error, "SaveAsNotOpen"),
        "cancel while idle refused");
  check(starts_with(session.begin("scenes/bad.json").error,
                    "SaveAsCurrentSceneInvalid"),
        "begin with invalid current refused");

  const a94::ActionResult94 begun = session.begin(current);
  check(begun.ok(), "begin ok");
  check(contains(begun.message, "main_copy.wfscene"),
        "begin proposes copy name");
  check(contains(begun.message, "NOT_VERIFIED"),
        "begin discloses dialog NOT_VERIFIED");
  check(session.state() == a94::SaveAsState::AwaitingPath,
        "awaiting path");
  check(starts_with(session.begin(current).error,
                    "SaveAsAlreadyOpen"),
        "double begin refused, session preserved");
  check(session.proposal() ==
            (dir / "scenes" / "main_copy.wfscene")
                .generic_string(),
        "proposal preserved after double begin");

  // Invalid target keeps the session open.
  const a94::SaveAsPlan bad =
      session.confirm("scenes/x.json", false, false);
  check(starts_with(bad.error, "SaveAsExtensionInvalid"),
        "invalid target refused");
  check(session.state() == a94::SaveAsState::AwaitingPath,
        "still awaiting after invalid target");

  // Existing target without confirmation: gate refuses
  // and the file stays byte-identical.
  const a94::SaveAsPlan gated =
      session.confirm(current, true, false);
  check(starts_with(gated.error,
                    "SaveAsOverwriteConfirmationRequired"),
        "overwrite gate refuses by name");
  check(session.state() == a94::SaveAsState::AwaitingOverwrite,
        "awaiting overwrite confirmation");
  check(read_file(current) == "{\"scene\":\"original\"}",
        "existing file preserved unconfirmed");
  const a94::SaveAsPlan overwrite =
      session.confirm_overwrite(true);
  check(overwrite.ok(), "confirm overwrite ok");
  check(overwrite.overwrites_existing, "plan marks overwrite");
  check(overwrite.file_name == "main.wfscene", "plan file name");
  check(atomic_write(overwrite.path, "{\"scene\":\"v2\"}"),
        "atomic overwrite write");
  check(read_file(current) == "{\"scene\":\"v2\"}",
        "overwritten content landed");
  check(session.mark_written(overwrite).empty(),
        "mark written ok");
  check(session.state() == a94::SaveAsState::Idle,
        "idle after write");
  check(session.current_scene_path() ==
            fs::path(current).generic_string(),
        "current path adopted");

  // New target: no gate, write lands, mark mismatch
  // refused before the real mark.
  check(session.begin(current).ok(), "begin again");
  const std::string target =
      (dir / "scenes" / "level2.wfscene").string();
  const a94::SaveAsPlan plan =
      session.confirm(target, false, false);
  check(plan.ok(), "new target plan ok");
  check(!plan.overwrites_existing, "plan not overwrite");
  a94::SaveAsPlan wrong = plan;
  wrong.path = (dir / "scenes" / "other.wfscene").string();
  check(starts_with(session.mark_written(wrong),
                    "SaveAsMarkWrittenPathMismatch"),
        "mark mismatch refused");
  check(atomic_write(plan.path, "{\"scene\":\"level2\"}"),
        "atomic new write");
  check(read_file(target) == "{\"scene\":\"level2\"}",
        "new scene content landed");
  check(session.mark_written(plan).empty(), "mark new written");
  check(session.current_scene_path() ==
            fs::path(target).generic_string(),
        "new current adopted");

  // Cancel path writes nothing.
  check(session.begin(target).ok(), "begin for cancel");
  const a94::ActionResult94 cancelled = session.cancel();
  check(cancelled.ok(), "cancel ok");
  check(session.state() == a94::SaveAsState::Idle,
        "idle after cancel");
  check(!fs::exists(dir / "scenes" / "level2_copy.wfscene"),
        "cancel wrote nothing");
  check(starts_with(session.confirm_overwrite(true).error,
                    "SaveAsNoOverwritePending"),
        "confirm overwrite with none pending refused");

  // Native Windows separators fold to the canonical
  // forward-slash form at the session boundary
  // (Windows-host probe6: temp paths are backslash form
  // on Windows); dotdot through a backslash still
  // refuses by name.
  check(session.begin("scenes\\main.wfscene").ok(),
        "begin native separators ok");
  check(session.proposal() == "scenes/main_copy.wfscene",
        "proposal canonical after folding");
  const a94::SaveAsPlan native_plan =
      session.confirm("scenes\\level2.wfscene", false, false);
  check(native_plan.ok() &&
            native_plan.path == "scenes/level2.wfscene" &&
            native_plan.directory == "scenes" &&
            native_plan.file_name == "level2.wfscene",
        "confirm native separators canonical plan");
  check(session.cancel().ok(), "cancel native session");
  check(starts_with(session.begin("..\\escape.wfscene").error,
                    "SaveAsCurrentSceneInvalid") &&
            contains(session.begin("..\\escape.wfscene").error,
                     "dotdot"),
        "backslash dotdot refused by name");
  fs::remove_all(dir, ec);
}

sequencer56::SequencerPanel make_panel() {
  sequencer56::SequencerPanel panel(10.0, 30.0);
  sequencer56::PanelTrack track;
  track.id = 1;
  track.kind = sequencer56::TrackKind::Transform;
  track.name = "Hero";
  (void)panel.add_track(track);
  sequencer56::PanelClip clip;
  clip.id = 10;
  clip.track_id = 1;
  clip.clip.name = "move";
  clip.clip.kind = sequencer56::TrackKind::Transform;
  clip.clip.start_s = 0.0;
  clip.clip.end_s = 4.0;
  sequencer56::SeqKey k0;
  k0.t = 0.0;
  k0.value = 0.0;
  sequencer56::SeqKey k1;
  k1.t = 2.0;
  k1.value = 10.0;
  clip.clip.channels["pos.x"] = {k0, k1};
  (void)panel.add_clip(clip);
  return panel;
}

void test_play_stop() {
  sequencer56::SequencerPanel panel = make_panel();
  a94::PlaySession play;
  check(play.mode() == shell::PlayMode::Edit, "starts in Edit");
  check(starts_with(play.stop(panel).error, "StopNotPlaying"),
        "stop in Edit refused by name");
  check(starts_with(play.pause(panel).error,
                    "PlayPauseNotPlaying"),
        "pause in Edit refused by name");
  const a94::ActionResult94 started = play.play(panel);
  check(started.ok(), "play ok");
  check(contains(started.message, "PIE runtime NOT_VERIFIED"),
        "play discloses PIE NOT_VERIFIED");
  check(play.playing(), "mode PlayInEditor");
  check(panel.playing(), "sequencer transport running");
  check(starts_with(play.play(panel).error, "PlayAlreadyPlaying"),
        "double play refused by name");
  const sequencer56::AdvanceResult advanced = panel.advance(0.5);
  check(advanced.ok() && near(panel.playhead_s(), 0.5),
        "transport advances while playing");
  check(play.pause(panel).ok(), "pause ok");
  check(play.mode() == shell::PlayMode::Paused, "mode Paused");
  check(!panel.playing(), "transport paused");
  const a94::ActionResult94 resumed = play.play(panel);
  check(resumed.ok() && contains(resumed.message, "resumed"),
        "resume from pause");
  check(play.stop(panel).ok(), "stop ok");
  check(play.mode() == shell::PlayMode::Edit, "back to Edit");
  check(!panel.playing() && near(panel.playhead_s(), 0.0),
        "transport stopped at range start");
  // Simulate edge rules.
  check(play.simulate(panel).ok(), "simulate from Edit ok");
  check(play.mode() == shell::PlayMode::Simulate, "mode Simulate");
  const a94::ActionResult94 illegal = play.play(panel);
  check(starts_with(illegal.error, "PlayIllegalTransition"),
        "Simulate->PlayInEditor illegal by name");
  check(contains(illegal.error, "from=Simulate"),
        "illegal edge names source");
  check(play.mode() == shell::PlayMode::Simulate,
        "mode unchanged after illegal edge");
  check(play.stop(panel).ok(), "stop from Simulate ok");
  check(starts_with(play.simulate(panel).error, "") == false ||
            play.mode() == shell::PlayMode::Simulate,
        "simulate again from Edit");
  check(play.stop(panel).ok(), "stop again ok");
}

import55::PackManifest good_manifest(const std::string& name) {
  import55::PackManifest m;
  m.format = "wmfproj";
  m.schema_version = "wmf.project.v1";
  m.project_name = name;
  m.content_sha256 = std::string(64, 'a');
  m.producer_name = "WEFT MODEL FORGE";
  m.producer_version = "1.0";
  m.entry_count = 3;
  m.project_bytes = 128;
  m.content_hash_verified = true;
  m.formal_assets_present = 0;
  return m;
}

void test_import() {
  a94::ImportSession session;
  const a94::ActionResult94 begun = session.begin();
  check(begun.ok() && session.open(), "import begin ok");
  check(contains(begun.message, "queued=0"),
        "begin reports queue state");
  check(starts_with(session.drain().error, "ImportQueueEmpty"),
        "drain empty refused by name");
  const import55::EnqueueResult bad_path = session.enqueue(
      "packs/hero.zip", "", good_manifest("hero"));
  check(!bad_path.ok(), "non-wmfproj source refused");
  const import55::EnqueueResult good = session.enqueue(
      "packs/hero.wmfproj", "imported", good_manifest("hero"));
  check(good.ok(), "good pack enqueued");
  import55::PackManifest formal = good_manifest("formal");
  formal.formal_assets_present = 2;
  const import55::EnqueueResult bad = session.enqueue(
      "packs/formal.wmfproj", "", formal);
  check(bad.ok(), "bad pack enqueues (fails at drain)");
  const import55::EnqueueResult later = session.enqueue(
      "packs/tree.wmfproj", "", good_manifest("tree"));
  check(later.ok(), "later pack enqueued");
  const import55::EnqueueResult dup = session.enqueue(
      "packs/hero.wmfproj", "", good_manifest("hero"));
  check(!dup.ok() && contains(dup.error, "ImportDuplicateSource"),
        "duplicate active source refused");
  const a94::ImportDrainResult drained = session.drain();
  check(drained.ok(), "drain ok");
  check(drained.processed == 3, "drain processed all 3");
  check(drained.ready == 2, "two ready");
  check(drained.failed == 1, "one failed isolated");
  check(contains(drained.message, "real import NOT_VERIFIED"),
        "drain discloses real import NOT_VERIFIED");
  const import55::QueueSummary summary = session.summary();
  check(summary.ready == 2 && summary.failed == 1 &&
            summary.queued == 0,
        "summary counts");
  const import55::ImportItem* failed_item =
      session.queue().find(bad.item_id);
  check(failed_item != nullptr &&
            failed_item->state == import55::ImportState::Failed,
        "bad pack failed alone");
  check(failed_item != nullptr &&
            starts_with(failed_item->error,
                        "ImportPackFormalClaimRefused"),
        "failure named, licence gate untouched");
  const import55::ImportItem* later_item =
      session.queue().find(later.item_id);
  check(later_item != nullptr &&
            later_item->state ==
                import55::ImportState::ReadyToImport,
        "later pack ready despite earlier failure");
  check(later_item != nullptr &&
            !later_item->planned_entry.registered,
        "ready is planned, not registered/imported");
}

void test_add_node() {
  blueprint56::NodeGraph graph;
  a94::NodePalette palette;
  const a94::AddNodeResult first = palette.add(graph);
  check(first.ok() && first.title == "Function",
        "palette adds Function");
  check(first.node_id == 1, "first node id 1");
  const a94::AddNodeResult second = palette.add(graph);
  check(second.ok() && second.title == "Function 2",
        "auto title made unique");
  check(second.node_id == 2, "ids monotonic");
  const blueprint56::GraphNode* node = graph.find_node(1);
  check(node != nullptr && node->pins.size() == 2,
        "function pins In/Out");
  check(graph.find_node(2) != nullptr &&
            graph.find_node(2)->x != graph.find_node(1)->x,
        "cascade placement differs");
  const a94::AddNodeResult dup = a94::add_node_from_palette(
      graph, blueprint56::NodeKind::Function, "Function");
  check(starts_with(dup.error, "AddNodeDuplicateTitle"),
        "explicit duplicate title refused by name");
  check(graph.nodes().size() == 2,
        "duplicate add left graph untouched");
  const a94::AddNodeResult named = a94::add_node_from_palette(
      graph, blueprint56::NodeKind::Event, "OnBeginPlay");
  check(named.ok() && named.title == "OnBeginPlay",
        "explicit title event added");
  const a94::AddNodeResult branch = a94::add_node_from_palette(
      graph, blueprint56::NodeKind::Branch, "");
  check(branch.ok() && branch.title == "Branch", "branch added");
  const blueprint56::GraphNode* branch_node =
      graph.find_node(branch.node_id);
  check(branch_node != nullptr && branch_node->pins.size() == 4,
        "branch pins In/Condition/True/False");
  check(a94::add_node_from_palette(
            graph, blueprint56::NodeKind::VariableGet, "")
            .ok(),
        "variable get added");
  check(a94::add_node_from_palette(
            graph, blueprint56::NodeKind::VariableSet, "")
            .ok(),
        "variable set added");
  check(a94::add_node_from_palette(
            graph, blueprint56::NodeKind::Return, "")
            .ok(),
        "return added");
  const a94::AddNodeResult script = a94::add_node_from_palette(
      graph, blueprint56::NodeKind::AiclScript, "");
  check(starts_with(script.error, "AddNodeScriptNeedsPath"),
        "aicl script node refused by name");
  check(contains(script.error, "A3=unauthorized"),
        "script refusal names A3");
  check(contains(script.error, "ai_policy_widened=false"),
        "script refusal names policy");
  check(graph.validate().empty(), "graph validates after adds");
  check(graph.entry_points().size() == 1, "one entry point");
  // Palette explicit title consumed once.
  palette.explicit_title = "HeroLogic";
  check(palette.add(graph).ok(), "palette explicit title add");
  check(palette.explicit_title.empty(),
        "explicit title consumed");
  const a94::AddNodeResult again = palette.add(graph);
  check(again.ok() && again.title == "Function 3",
        "next palette add auto-uniques");
}

void test_keyframe() {
  sequencer56::SequencerPanel panel = make_panel();
  check(near(a94::channel_value_at({}, 1.0), 0.0),
        "empty channel evaluates 0");
  (void)panel.seek(1.0);
  const a94::KeyframeResult key =
      a94::add_keyframe_at_playhead(panel);
  check(key.ok(), "keyframe at playhead ok");
  check(key.clip_id == 10 && key.channel == "pos.x",
        "key on clip channel");
  check(near(key.global_t, 1.0) && near(key.local_t, 1.0),
        "key time at playhead");
  check(near(key.value, 5.0), "value sampled from curve");
  const sequencer56::PanelClip* clip = panel.find_clip(10);
  check(clip != nullptr &&
            clip->clip.channels.at("pos.x").size() == 3,
        "key inserted into channel");
  const a94::KeyframeResult dup =
      a94::add_keyframe_at_playhead(panel);
  check(starts_with(dup.error, "SequencerPanelKeyDuplicateTime"),
        "duplicate time refused by name");
  // Frame snapping: 1.04s at 30fps snaps to frame 31.
  (void)panel.seek(1.04);
  const a94::KeyframeResult snapped =
      a94::add_keyframe_at_playhead(panel);
  check(snapped.ok() && near(snapped.global_t, 31.0 / 30.0),
        "playhead frame-snapped");
  // Preferred new channel starts at 0.
  (void)panel.seek(3.0);
  const a94::KeyframeResult fresh =
      a94::add_keyframe_at_playhead(panel, "rot.y");
  check(fresh.ok() && fresh.channel == "rot.y" &&
            near(fresh.value, 0.0),
        "preferred channel created at 0");
  // No clip under playhead.
  (void)panel.seek(9.0);
  const a94::KeyframeResult none =
      a94::add_keyframe_at_playhead(panel);
  check(starts_with(none.error, "KeyframeNoClipAtPlayhead"),
        "no clip at playhead refused by name");
  // Locked track.
  (void)panel.set_track_locked(1, true);
  (void)panel.seek(0.5);
  const a94::KeyframeResult locked =
      a94::add_keyframe_at_playhead(panel);
  check(starts_with(locked.error, "KeyframeTrackLocked"),
        "locked track refused by name");
  (void)panel.set_track_locked(1, false);
  // Empty panel.
  sequencer56::SequencerPanel empty;
  check(starts_with(a94::add_keyframe_at_playhead(empty).error,
                    "KeyframeNoClipAtPlayhead"),
        "empty panel refused by name");
}

SceneObject make_object(std::uint64_t id, const std::string& name) {
  SceneObject object;
  object.id.high = 0;
  object.id.low = id;
  object.name = name;
  return object;
}

void test_find() {
  std::vector<SceneObject> objects = {
      make_object(1, "Hero"),
      make_object(2, "heroine"),
      make_object(3, "Tree"),
  };
  const std::vector<std::string> content = {
      "assets/hero_mesh.gltf", "assets/tree.png",
      "assets/rock.gltf"};
  a94::FindSession find;
  check(starts_with(find.next().error, "FindQueryEmpty"),
        "next without query refused");
  check(starts_with(find.set_query("", objects, content).error,
                    "FindQueryEmpty"),
        "empty query refused");
  const a94::ActionResult94 result =
      find.set_query("HERO", objects, content);
  check(result.ok(), "find query ok (case-insensitive)");
  check(find.matches().size() == 3,
        "outliner 2 + content 1 matches");
  check(find.current() != nullptr &&
            find.current()->kind == a94::FindKind::Outliner &&
            find.current()->name == "Hero",
        "first match outliner Hero");
  check(find.next().ok() && find.current()->name == "heroine",
        "next cycles to heroine");
  check(find.next().ok() &&
            find.current()->kind == a94::FindKind::Content &&
            find.current()->path == "assets/hero_mesh.gltf",
        "next cycles to content match");
  check(find.next().ok() && find.current()->name == "Hero",
        "next wraps around");
  check(find.previous().ok() &&
            find.current()->kind == a94::FindKind::Content,
        "previous wraps back");
  check(contains(find.describe_current(), "3/3"),
        "describe shows cursor position");
  check(starts_with(
            find.set_query("dragon", objects, content).error,
            "FindNoMatches"),
        "no matches refused by name");
  // Refresh after the document changes.
  check(find.set_query("tree", objects, content).ok(),
        "tree query ok");
  check(find.matches().size() == 2, "tree outliner+content");
  objects.erase(objects.begin() + 2);
  check(find.refresh(objects, content).ok(), "refresh ok");
  check(find.matches().size() == 1 &&
            find.current()->kind == a94::FindKind::Content,
        "refresh drops deleted object match");
  check(starts_with(find.refresh({}, {}).error, "FindNoMatches"),
        "refresh to empty refused by name");
}

void test_reset_details() {
  SceneObject object = make_object(7, "Hero");
  object.transform.position = wf::Vec3{3.0f, -2.0f, 5.0f};
  object.transform.scale = wf::Vec3{2.0f, 2.0f, 2.0f};
  object.hidden = true;
  object.components.material = MaterialComponent{};
  object.components.material->metallic = 0.8f;
  object.components.material->roughness = 0.25f;
  object.components.camera = CameraComponent{};
  object.components.camera->fov_y_degrees = 90.0f;

  const a94::ResetPlan location =
      a94::plan_reset_details(object, "Transform", "Location");
  check(location.ok(), "reset location plan ok");
  check(location.after == "0,0,0", "location default 0,0,0");
  check(location.apply_kind == a94::ResetApplyKind::Transform,
        "location applies via transform command");
  check(location.transform.position.x == 0.0f &&
            location.transform.position.y == 0.0f &&
            location.transform.position.z == 0.0f,
        "planned position reset");
  check(location.transform.scale.x == 2.0f,
        "other transform fields intact");
  // Apply + snapshot restore (undo at this layer).
  const SceneObject snapshot = object;
  object.transform = location.transform;
  check(object.transform.position.x == 0.0f, "reset applied");
  object = snapshot;
  check(object.transform.position.x == 3.0f,
        "undo snapshot restores value");

  const a94::ResetPlan metallic =
      a94::plan_reset_details(object, "Material", "Metallic");
  check(metallic.ok() && metallic.after == "0",
        "metallic default 0");
  check(metallic.apply_kind == a94::ResetApplyKind::Components,
        "metallic applies via components command");
  check(metallic.components.material.has_value() &&
            metallic.components.material->metallic == 0.0f &&
            metallic.components.material->roughness == 0.25f,
        "only metallic reset");
  const a94::ResetPlan roughness =
      a94::plan_reset_details(object, "Material", "Roughness");
  check(roughness.ok() && roughness.after == "1",
        "roughness default 1");
  const a94::ResetPlan fov =
      a94::plan_reset_details(object, "Camera", "FovYDegrees");
  check(fov.ok() && fov.after == "45", "fov default 45");
  check(fov.components.camera.has_value() &&
            fov.components.camera->fov_y_degrees == 45.0f &&
            fov.components.camera->near_plane == 0.05f,
        "only fov reset");
  const a94::ResetPlan hidden =
      a94::plan_reset_details(object, "Actor", "Hidden");
  check(hidden.ok() && hidden.after == "false" &&
            hidden.apply_kind == a94::ResetApplyKind::Visibility,
        "hidden reset via visibility command");
  check(!hidden.hidden && !hidden.locked, "visibility payload");

  // Refusals.
  SceneObject plain = make_object(8, "Plain");
  check(starts_with(
            a94::plan_reset_details(plain, "Transform", "Location")
                .error,
            "ResetDetailsAlreadyDefault"),
        "already default refused (no undo pollution)");
  check(starts_with(
            a94::plan_reset_details(object, "Actor", "Id").error,
            "ResetDetailsFieldReadOnly"),
        "read-only refused");
  check(starts_with(
            a94::plan_reset_details(object, "Actor", "Kind").error,
            "ResetDetailsFieldReadOnly"),
        "kind read-only refused");
  check(starts_with(
            a94::plan_reset_details(object, "Nope", "Field").error,
            "ResetDetailsUnknownField"),
        "unknown field refused");
  check(starts_with(
            a94::plan_reset_details(plain, "Material", "Metallic")
                .error,
            "ResetDetailsComponentAbsent"),
        "absent component refused");
  check(starts_with(
            a94::plan_reset_details(object, "Actor", "Name").error,
            "ResetDetailsNoDefault"),
        "name has no default, refused");
  SceneObject locked = object;
  locked.locked = true;
  check(starts_with(a94::plan_reset_details(locked, "Transform",
                                            "Location")
                        .error,
                    "ResetDetailsObjectLocked"),
        "locked object refused");
  check(!a94::details_default_string("Actor", "Name").has_value(),
        "no default string for name");
  check(a94::details_default_string("Camera", "NearPlane") ==
            std::optional<std::string>("0.05"),
        "near plane default string");
  a94::DetailsFocus focus;
  check(!focus.set(), "focus unset initially");
  focus.component = "Transform";
  focus.field = "Scale";
  check(focus.set(), "focus set");
  focus.clear();
  check(!focus.set(), "focus cleared");
}

}  // namespace

int main() {
  test_caliber_and_coverage();
  test_save_as_validation();
  test_save_as_session_and_write();
  test_play_stop();
  test_import();
  test_add_node();
  test_keyframe();
  test_find();
  test_reset_details();
  std::printf("test_editor94: %d checks, %d failures\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
