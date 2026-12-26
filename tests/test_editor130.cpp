// 130th cut B group: camera bookmarks
// (editor_camerabookmark130.h embedded in the
// Viewport panel of EditorApp). Covers:
//   - model over the live wf::Camera type (target
//     / yaw / pitch radians / distance / fov /
//     near / far stored whole): save-current,
//     save-slot create + overwrite keeping the
//     name, jump by name/slot restoring exactly,
//     rename, remove, select, deterministic list
//     order (slotted by slot, then unslotted by
//     name), capacity 32 named refusal, and
//     transactional refusals (empty/overlong/
//     control-char/invalid-UTF-8/duplicate name,
//     duplicate slot, non-finite or out-of-range
//     camera fields, missing bookmark, empty
//     slot) leaving list + selection untouched;
//   - chords Ctrl+1..9 jump / Ctrl+Shift+1..9
//     save audited free in the historical 29 and
//     the 128 app table 32, registered in the app
//     table (50) transactionally, a chord held by
//     a rebind refuses by name with the holder
//     while the others still register, reserved
//     chords refuse, dispatch93 coverage optional
//     rows validate 29/32/50, dispatch executes
//     jump/save globally and the TextEdit rule
//     keeps them out of text fields, Digit1..9
//     are polled main keys;
//   - persistence: seventh ini sibling strict
//     serialization round-trip, malformed /
//     version / count / order refusals, four
//     startup states, prepare-save refuses
//     disabled/refused (no silent overwrite),
//     session merge over the restored list;
//   - registration verdict: a section of the
//     Viewport panel, not a new panel -- registry
//     stays 68, i18n table 114;
//   - bilingual copy reuses merged-atlas glyphs
//     only, merge unchanged 359, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (mirrored
//     chrome around the real bookmark section):
//     injected bookmark-button click jumps the
//     camera, injected Save click saves the
//     current viewpoint under the field name,
//     injected Rename/Delete clicks land.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the editor chrome around the
// real bookmark section, not a captured
// EditorApp frame (editor_app.cpp is
// syntax-checked separately; its mount drives
// exactly the transactions exercised here). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor130.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance130-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_camerabookmark130.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_recent118.h"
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
bool near(double a, double b, double eps) {
  return std::fabs(a - b) <= eps;
}

namespace bm = wf::editor::camerabookmark130;
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace sc = wf::editor::shortcuts73;
namespace dp = wf::editor::dispatch93;
using wf::editor::UiContext;

constexpr std::size_t kExpectedMerge130 = 359;

wf::Camera make_camera(float x, float y, float z, float yaw,
                       float pitch, float distance) {
  wf::Camera camera;
  camera.target = wf::Vec3{x, y, z};
  camera.yaw = yaw;
  camera.pitch = pitch;
  camera.distance = distance;
  camera.fov_y = 0.7853981f;
  camera.near_plane = 0.05f;
  camera.far_plane = 200.0f;
  return camera;
}

bool same_list(const bm::State130& a, const bm::State130& b) {
  if (a.bookmarks.size() != b.bookmarks.size() ||
      a.selected != b.selected)
    return false;
  for (std::size_t i = 0; i < a.bookmarks.size(); ++i)
    if (!(a.bookmarks[i] == b.bookmarks[i])) return false;
  return true;
}

void test_flags_registration() {
  check(bm::kEditorAppMounted && !bm::kRegisteredAsPanel &&
            bm::kEmbeddedInViewport &&
            bm::kAppPanelCount130 == 68 &&
            bm::kChordsRegisteredInAppTable &&
            bm::kHistoricalDefaultTable29 &&
            bm::kHistoricalChords130 == 29 &&
            bm::kAppChordsBefore130 == 32 &&
            bm::kAppChords130 == 50 &&
            !bm::kRealWindowVerified &&
            !bm::kRealClickVerified &&
            !bm::kRealKeyPressVerified &&
            !bm::kGpuUploadVerified && !bm::kA3Authorized &&
            !bm::kBeyondUeClaimed,
        "130 flags embedded section not panel");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_model() {
  bm::State130 state;
  const wf::Camera gate =
      make_camera(13.0f, 0.5f, -4.0f, 0.65f, 0.38f, 7.5f);
  const wf::Camera harbor =
      make_camera(-14.0f, 2.0f, 8.0f, -1.2f, 0.9f, 22.0f);
  const wf::Camera pier =
      make_camera(0.0f, 0.0f, 14.0f, 3.0f, -0.4f, 4.0f);

  // Save in scrambled order; list order is
  // deterministic: slot 1, slot 2, then unslotted
  // by name.
  check(bm::save_bookmark130(&state, "Pier", pier).ok(),
        "save unslotted pier");
  check(bm::save_bookmark130(&state, "Harbor", harbor, 2)
            .ok(),
        "save harbor slot 2");
  check(bm::save_bookmark130(&state, "Gate", gate, 1).ok(),
        "save gate slot 1");
  check(bm::save_bookmark130(&state, "Anchor", pier).ok(),
        "save unslotted anchor");
  check(state.bookmarks.size() == 4 &&
            state.bookmarks[0].name == "Gate" &&
            state.bookmarks[1].name == "Harbor" &&
            state.bookmarks[2].name == "Anchor" &&
            state.bookmarks[3].name == "Pier",
        "deterministic order slot then name");
  check(state.selected == "Anchor", "save selects new");
  check(bm::validate_state130(state).empty(),
        "state validates");

  // Jump restores the stored viewpoint exactly.
  const bm::OpResult130 jumped =
      bm::jump_slot130(&state, 2);
  check(jumped.ok() && jumped.name == "Harbor" &&
            jumped.camera.target.x == harbor.target.x &&
            jumped.camera.target.y == harbor.target.y &&
            jumped.camera.target.z == harbor.target.z &&
            jumped.camera.yaw == harbor.yaw &&
            jumped.camera.pitch == harbor.pitch &&
            jumped.camera.distance == harbor.distance &&
            jumped.camera.fov_y == harbor.fov_y &&
            jumped.camera.near_plane == harbor.near_plane &&
            jumped.camera.far_plane == harbor.far_plane,
        "jump slot restores camera exactly");
  check(state.selected == "Harbor" && state.jumps == 1,
        "jump selects and counts");

  // Yaw wraps on save.
  wf::Camera spun = gate;
  spun.yaw = 4.0f;  // > pi
  check(bm::save_bookmark130(&state, "Spun", spun).ok(),
        "save spun yaw");
  const bm::Bookmark130* spun_held =
      bm::find_bookmark130(state, "Spun");
  check(spun_held != nullptr &&
            near(spun_held->camera.yaw,
                 4.0 - 2.0 * 3.141592653589793, 1e-6),
        "yaw wrapped to (-pi,pi]");

  // Rename keeps slot, re-sorts unslotted, and
  // follows the selection.
  check(bm::select_bookmark130(&state, "Pier").empty(),
        "select pier");
  check(bm::rename_bookmark130(&state, "Pier", "Aardvark")
            .ok(),
        "rename pier");
  check(state.selected == "Aardvark" &&
            bm::find_bookmark130(state, "Pier") == nullptr,
        "rename follows selection");
  check(bm::rename_bookmark130(&state, "Gate", "Gatehouse")
            .ok() &&
            bm::find_slot130(state, 1) != nullptr &&
            bm::find_slot130(state, 1)->name == "Gatehouse",
        "rename keeps slot");

  // Remove clears a removed selection only.
  check(bm::remove_bookmark130(&state, "Aardvark").ok() &&
            state.selected.empty(),
        "remove selected clears selection");
  check(bm::jump_bookmark130(&state, "Gatehouse").ok() &&
            bm::remove_bookmark130(&state, "Anchor").ok() &&
            state.selected == "Gatehouse",
        "remove other keeps selection");

  // Save-slot: create with auto name, then
  // overwrite keeping the (renamed) name.
  bm::State130 slots;
  const bm::OpResult130 created =
      bm::save_slot130(&slots, 3, gate);
  check(created.ok() && !created.overwritten &&
            created.name == "Bookmark 3",
        "save slot auto name");
  check(bm::rename_bookmark130(&slots, "Bookmark 3",
                               "Lookout")
            .ok(),
        "rename slot bookmark");
  const bm::OpResult130 overwritten =
      bm::save_slot130(&slots, 3, harbor);
  check(overwritten.ok() && overwritten.overwritten &&
            overwritten.name == "Lookout" &&
            slots.bookmarks.size() == 1 &&
            bm::find_slot130(slots, 3)->camera.distance ==
                harbor.distance,
        "save slot overwrites keeping name");
  // Auto-name collision gets a deterministic
  // suffix.
  check(bm::save_bookmark130(&slots, "Bookmark 4", pier)
            .ok(),
        "unslotted bookmark 4 name taken");
  const bm::OpResult130 suffixed =
      bm::save_slot130(&slots, 4, gate);
  check(suffixed.ok() && suffixed.name == "Bookmark 4 (2)",
        "auto name suffix on collision");

  // Transactional refusals: list + selection
  // untouched, refusal named.
  const bm::State130 before = state;
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  wf::Camera bad = gate;
  bad.target.x = nan;
  check(contains(bm::save_bookmark130(&state, "Bad", bad)
                     .error,
                 "CameraTargetNotFiniteRefused") &&
            same_list(state, before),
        "non-finite target refused untouched");
  bad = gate;
  bad.pitch = 1.6f;
  check(contains(bm::save_bookmark130(&state, "Bad", bad)
                     .error,
                 "CameraPitchOutOfRangeRefused") &&
            same_list(state, before),
        "pitch out of range refused untouched");
  bad = gate;
  bad.distance = 0.0f;
  check(contains(bm::save_bookmark130(&state, "Bad", bad)
                     .error,
                 "CameraDistanceOutOfRangeRefused") &&
            same_list(state, before),
        "distance out of range refused untouched");
  bad = gate;
  bad.yaw = inf;
  check(contains(bm::save_bookmark130(&state, "Bad", bad)
                     .error,
                 "CameraYawNotFiniteRefused") &&
            same_list(state, before),
        "non-finite yaw refused untouched");
  bad = gate;
  bad.far_plane = bad.near_plane;
  check(contains(bm::save_bookmark130(&state, "Bad", bad)
                     .error,
                 "CameraFarOutOfRangeRefused") &&
            same_list(state, before),
        "far<=near refused untouched");
  check(contains(
            bm::save_bookmark130(&state, "   ", gate).error,
            "NameEmptyRefused") &&
            same_list(state, before),
        "empty name refused untouched");
  check(contains(bm::save_bookmark130(
                     &state, std::string(65, 'x'), gate)
                     .error,
                 "NameTooLongRefused") &&
            same_list(state, before),
        "overlong name refused untouched");
  check(contains(bm::save_bookmark130(&state, "Bad\nName",
                                      gate)
                     .error,
                 "NameControlCharRefused") &&
            same_list(state, before),
        "control-char name refused untouched");
  std::string invalid_utf8 = "Bad";
  invalid_utf8 += static_cast<char>(0xff);
  check(contains(
            bm::save_bookmark130(&state, invalid_utf8, gate)
                .error,
            "NameInvalidUtf8Refused") &&
            same_list(state, before),
        "invalid utf8 name refused untouched");
  check(contains(
            bm::save_bookmark130(&state, "Gatehouse", gate)
                .error,
            "DuplicateNameRefused") &&
            same_list(state, before),
        "duplicate name refused untouched");
  check(contains(
            bm::save_bookmark130(&state, "Other", gate, 1)
                .error,
            "DuplicateSlotRefused") &&
            same_list(state, before),
        "duplicate slot refused untouched");
  check(contains(
            bm::save_bookmark130(&state, "Other", gate, 10)
                .error,
            "SlotOutOfRangeRefused") &&
            same_list(state, before),
        "slot out of range refused untouched");
  check(contains(bm::jump_bookmark130(&state, "Missing")
                     .error,
                 "BookmarkGoneRefused") &&
            same_list(state, before),
        "jump missing refused untouched");
  check(contains(bm::jump_slot130(&state, 9).error,
                 "SlotEmptyRefused") &&
            same_list(state, before),
        "jump empty slot refused untouched");
  check(contains(bm::rename_bookmark130(&state, "Gatehouse",
                                        "Harbor")
                     .error,
                 "DuplicateNameRefused") &&
            same_list(state, before),
        "rename to duplicate refused untouched");
  check(contains(bm::remove_bookmark130(&state, "Missing")
                     .error,
                 "BookmarkGoneRefused") &&
            same_list(state, before),
        "remove missing refused untouched");
  check(state.refusals >= 15, "refusals counted");

  // Capacity: 32 stand, the 33rd refuses named;
  // overwriting a slot at capacity still works.
  bm::State130 full;
  for (std::size_t i = 0; i < bm::kCapacity130; ++i) {
    const std::string name =
        "View " + std::to_string(i);
    check(bm::save_bookmark130(&full, name, gate).ok(),
          "fill capacity");
  }
  const bm::State130 full_before = full;
  check(contains(bm::save_bookmark130(&full, "One More",
                                      gate)
                     .error,
                 "CapacityRefused") &&
            same_list(full, full_before),
        "capacity refusal untouched");
  check(contains(bm::save_slot130(&full, 1, gate).error,
                 "CapacityRefused"),
        "new slot at capacity refused");
  bm::State130 full_slotted;
  check(bm::save_slot130(&full_slotted, 1, gate).ok(),
        "slot before fill");
  for (std::size_t i = 1; i < bm::kCapacity130; ++i)
    check(bm::save_bookmark130(
              &full_slotted,
              "View " + std::to_string(i), gate)
              .ok(),
          "fill with slot held");
  check(bm::save_slot130(&full_slotted, 1, harbor).ok() &&
            full_slotted.bookmarks.size() ==
                bm::kCapacity130,
        "overwrite slot at capacity works");

  const std::string describe = bm::describe130(state);
  check(contains(describe, "camerabookmark130") &&
            contains(describe, "registry=68") &&
            contains(describe, "app_chords=50") &&
            contains(describe, "NOT_VERIFIED"),
        "describe line honest");
  std::printf("EVIDENCE model %s\n", describe.c_str());
}

struct RecordingHost130 : dp::ShortcutHost93 {
  std::vector<std::string> actions;
  dp::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override {
    actions.push_back(action_id);
    dp::DispatchResult93 result;
    result.outcome = dp::DispatchOutcome::Executed;
    return result;
  }
};

void test_chords() {
  const sc::ShortcutTable historical = sc::default_table();
  check(historical.shortcuts.size() == 29,
        "historical table 29 untouched");
  const bm::ChordAudit130 hist_audit =
      bm::audit_chords130(historical);
  check(hist_audit.ok() && hist_audit.registered == 0 &&
            hist_audit.free_chords == 18 &&
            hist_audit.held_chord.empty() &&
            hist_audit.reserved_refused == 4,
        "digit chords free in historical 29");
  const sc::ShortcutTable before =
      wf::editor::findreplace128::app_table128();
  check(before.shortcuts.size() == 32, "pre-130 app 32");
  const bm::ChordAudit130 before_audit =
      bm::audit_chords130(before);
  check(before_audit.ok() && before_audit.free_chords == 18,
        "digit chords free in app 32");

  const sc::ShortcutTable app = bm::app_table130();
  check(app.shortcuts.size() == 50, "app table 50");
  const bm::ChordAudit130 app_audit =
      bm::audit_chords130(app);
  check(app_audit.ok() && app_audit.registered == 18,
        "all 18 registered in app table");
  check(sc::validate_table(app).empty(),
        "app table validates no conflicts");

  // Coverage optional rows: 29 / 32 / 50 all
  // validate, present counts honest.
  const dp::CoverageReport93 cov29 =
      dp::validate_coverage93(historical);
  check(cov29.ok() && cov29.camera_bookmark_present == 0,
        "coverage historical 29");
  const dp::CoverageReport93 cov32 =
      dp::validate_coverage93(before);
  check(cov32.ok() && cov32.findreplace_present == 2 &&
            cov32.camera_bookmark_present == 0,
        "coverage pre-130 32");
  const dp::CoverageReport93 cov50 =
      dp::validate_coverage93(app);
  check(cov50.ok() && cov50.camera_bookmark_present == 18 &&
            cov50.total == 50,
        "coverage app 50");

  // Digit main keys are polled.
  for (int slot = 1; slot <= 9; ++slot) {
    bool polled = false;
    for (wf::KeyCode key : dp::kDispatchMainKeys) {
      if (std::string(dp::main_key_name(key)) ==
          std::to_string(slot))
        polled = true;
    }
    check(polled, "digit main key polled");
  }

  // Held chord: a user rebind on Ctrl+3 refuses
  // by name with the holder; the other 17 still
  // register.
  // A user rebind of an existing action onto
  // Ctrl+3 (the real held-chord shape).
  sc::ShortcutTable held = before;
  for (sc::ShortcutEntry& entry : held.shortcuts) {
    if (entry.action_id == "toggle_console")
      entry.chord = "Ctrl+3";
  }
  check(sc::validate_table(held).empty(),
        "seed held chord rebind");
  const std::string refusals =
      bm::register_chords130(&held);
  check(contains(refusals, "ChordHeldRefused") &&
            contains(refusals, "chord=Ctrl+3") &&
            contains(refusals,
                     "held_by=toggle_console"),
        "held chord named refusal with holder");
  const bm::ChordAudit130 held_audit =
      bm::audit_chords130(held);
  check(held_audit.registered == 17,
        "other 17 chords still register");
  check(dp::validate_coverage93(held).ok(),
        "coverage validates with held chord absent");

  // Reserved chords refuse through normalize.
  check(!sc::normalize_chord("Alt+F4").ok() &&
            !sc::normalize_chord("Ctrl+Alt+Delete").ok() &&
            !sc::normalize_chord("Super+L").ok() &&
            !sc::normalize_chord("Ctrl+Shift+Escape").ok(),
        "reserved chords refused");
  check(sc::normalize_chord("shift+ctrl+3").chord ==
            "Ctrl+Shift+3",
        "digit chord canonicalizes");

  // Ensure into settings: historical-seeded model
  // gains all 18; second ensure is a no-op.
  wf::editor::settings110::EditorSettings110 settings =
      wf::editor::settings110::default_settings110();
  check(settings.shortcuts.shortcuts.size() == 29,
        "settings seed historical 29");
  // The 115/128 ensures run first in EditorApp;
  // mirror that order here.
  (void)wf::editor::cmdpalette115::
      ensure_alias_in_settings115(&settings,
                                  rc::app_registry118());
  (void)wf::editor::findreplace128::
      ensure_chords_in_settings128(&settings,
                                   rc::app_registry118());
  check(settings.shortcuts.shortcuts.size() == 32,
        "settings at 32 before 130 ensure");
  check(bm::ensure_chords_in_settings130(
            &settings, rc::app_registry118())
            .empty() &&
            settings.shortcuts.shortcuts.size() == 50,
        "ensure registers 18 into settings");
  check(bm::ensure_chords_in_settings130(
            &settings, rc::app_registry118())
            .empty() &&
            settings.shortcuts.shortcuts.size() == 50,
        "ensure idempotent");

  // Dispatch executes jump/save globally; the
  // TextEdit rule keeps them out of text fields.
  RecordingHost130 host;
  dp::KeyEvent93 jump_event;
  jump_event.ctrl = true;
  jump_event.main_key = "3";
  const dp::DispatchResult93 jump_result =
      dp::dispatch_shortcut93(
          app, jump_event, sc::ShortcutContext::Global,
          &host);
  check(jump_result.executed() &&
            jump_result.action_id ==
                "camera_bookmark_jump_3",
        "dispatch Ctrl+3 jump");
  dp::KeyEvent93 save_event;
  save_event.ctrl = true;
  save_event.shift = true;
  save_event.main_key = "3";
  const dp::DispatchResult93 save_result =
      dp::dispatch_shortcut93(
          app, save_event, sc::ShortcutContext::Viewport,
          &host);
  check(save_result.executed() &&
            save_result.action_id ==
                "camera_bookmark_save_3",
        "dispatch Ctrl+Shift+3 save");
  const dp::DispatchResult93 text_result =
      dp::dispatch_shortcut93(
          app, jump_event, sc::ShortcutContext::TextEdit,
          &host);
  check(!text_result.executed() &&
            contains(text_result.message,
                     "ShortcutTextEditOwnsKey"),
        "text field owns digit chord");
  check(host.actions.size() == 2,
        "host saw exactly jump and save");

  bool is_save = false;
  check(bm::slot_for_action130("camera_bookmark_jump_9",
                               &is_save) == 9 &&
            !is_save &&
            bm::slot_for_action130("camera_bookmark_save_9",
                                   &is_save) == 9 &&
            is_save &&
            bm::slot_for_action130("camera_bookmark_jump_0",
                                   nullptr) == 0 &&
            bm::slot_for_action130("save_scene", nullptr) ==
                0,
        "action id slot parsing");
  std::printf(
      "EVIDENCE chords historical=29 before=32 app=50 "
      "registered=%zu held_registered=%zu\n",
      app_audit.registered, held_audit.registered);
}

void test_persistence() {
  bm::State130 state;
  const wf::Camera gate =
      make_camera(13.0f, 0.5f, -4.0f, 0.65f, 0.38f, 7.5f);
  const wf::Camera harbor =
      make_camera(-14.0f, 2.0f, 8.0f, -1.2f, 0.9f, 22.0f);
  check(bm::save_bookmark130(&state, "Gate View", gate, 1)
            .ok(),
        "persist fixture gate");
  check(bm::save_bookmark130(&state, "Harbor", harbor, 2)
            .ok(),
        "persist fixture harbor");
  check(bm::save_bookmark130(&state, "Pier", gate).ok(),
        "persist fixture pier");

  std::string text;
  check(bm::serialize_bookmarks130(state, &text).empty() &&
            contains(text,
                     "shuttleforge-camerabookmarks130 v1 "
                     "count=3"),
        "serialize header count");
  bm::State130 parsed;
  check(bm::parse_bookmarks130(text, &parsed).empty() &&
            same_list(parsed, state),
        "serialize parse round-trip exact");
  std::string reserialized;
  check(bm::serialize_bookmarks130(parsed, &reserialized)
                .empty() &&
            reserialized == text,
        "reserialize byte-identical");

  // Strict refusals leave *out untouched.
  const bm::State130 sentinel = parsed;
  bm::State130 out = sentinel;
  check(contains(bm::parse_bookmarks130(
                     "shuttleforge-camerabookmarks130 v2 "
                     "count=0\n",
                     &out),
                 "BookmarkIniVersionMismatch") &&
            same_list(out, sentinel),
        "foreign version named refusal untouched");
  check(contains(bm::parse_bookmarks130(
                     "shuttleforge-camerabookmarks130 v1 "
                     "count=2 selected=-\n",
                     &out),
                 "count_mismatch") &&
            same_list(out, sentinel),
        "count mismatch refusal untouched");
  std::string crlf = text;
  crlf.insert(crlf.find('\n'), "\r");
  check(contains(bm::parse_bookmarks130(crlf, &out),
                 "carriage_return") &&
            same_list(out, sentinel),
        "carriage return refusal untouched");
  std::string tampered = text;
  const std::size_t at = tampered.find("distance=");
  check(at != std::string::npos, "tamper anchor");
  tampered.replace(at, 9, "distance=nan");
  // distance=nan plus the old digits: still not a
  // clean float field.
  check(!bm::parse_bookmarks130(tampered, &out).empty() &&
            same_list(out, sentinel),
        "tampered float refusal untouched");

  // Four startup states.
  const bm::BookmarkStartup130 disabled =
      bm::decide_bookmark_startup130(false, "workdir",
                                     std::nullopt);
  check(disabled.decision ==
                bm::BookmarkStartupDecision130::Disabled &&
            !disabled.persistence_active(),
        "startup disabled");
  const bm::BookmarkStartup130 seed =
      bm::decide_bookmark_startup130(true, "workdir",
                                     std::nullopt);
  check(seed.decision ==
                bm::BookmarkStartupDecision130::
                    SeedDefault &&
            seed.persistence_active() &&
            contains(seed.path,
                     "shuttleforge_editor_"
                     "camerabookmarks.v1.ini"),
        "startup seed seventh sibling");
  const bm::BookmarkStartup130 loaded =
      bm::decide_bookmark_startup130(true, "workdir", text);
  check(loaded.decision ==
                bm::BookmarkStartupDecision130::
                    LoadExisting &&
            same_list(loaded.state, state),
        "startup load existing");
  const bm::BookmarkStartup130 refused =
      bm::decide_bookmark_startup130(
          true, "workdir",
          std::optional<std::string>("garbage\n"));
  check(refused.decision ==
                bm::BookmarkStartupDecision130::
                    RefusedNamed &&
            !refused.persistence_active() &&
            contains(refused.status, "file_preserved"),
        "startup refused named file preserved");

  // Prepare-save: only seed/load may write.
  check(contains(bm::prepare_save130(disabled, state).error,
                 "BookmarkIniSaveRefused"),
        "prepare save disabled refused");
  check(contains(bm::prepare_save130(refused, state).error,
                 "no_silent_overwrite"),
        "prepare save refused no silent overwrite");
  const bm::BookmarkSave130 save =
      bm::prepare_save130(loaded, state);
  check(save.ok() && save.text == text &&
            save.path == loaded.path,
        "prepare save loaded round-trip");

  // Session merge: session entry wins its slot,
  // restored others stand; capacity refusal
  // leaves base untouched.
  bm::State130 base = loaded.state;
  bm::State130 overlay;
  check(bm::save_slot130(&overlay, 1, harbor).ok(),
        "overlay slot 1");
  check(bm::save_bookmark130(&overlay, "Session View", gate)
            .ok(),
        "overlay unslotted");
  check(bm::merge_bookmarks130(&base, overlay).empty() &&
            bm::find_slot130(base, 1) != nullptr &&
            bm::find_slot130(base, 1)->camera.distance ==
                harbor.distance &&
            bm::find_bookmark130(base, "Session View") !=
                nullptr &&
            bm::find_bookmark130(base, "Harbor") != nullptr,
        "merge session wins slot restored stands");
  bm::State130 full_base;
  for (std::size_t i = 0; i < bm::kCapacity130; ++i)
    check(bm::save_bookmark130(
              &full_base, "View " + std::to_string(i), gate)
              .ok(),
          "merge capacity fixture");
  const bm::State130 full_before = full_base;
  bm::State130 one_more;
  check(bm::save_bookmark130(&one_more, "Extra", gate).ok(),
        "merge overflow overlay");
  check(contains(bm::merge_bookmarks130(&full_base, one_more),
                 "CapacityRefused") &&
            same_list(full_base, full_before),
        "merge capacity refusal untouched");
  std::printf(
      "EVIDENCE ini bytes=%zu seed=%s loaded=%zu\n",
      text.size(), seed.path.c_str(),
      loaded.state.bookmarks.size());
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
  for (const std::string& text : bm::drawn_zh_copy130()) {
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
        "every drawn camerabookmark130 zh codepoint in "
        "merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge130,
        "atlas merge unchanged 359 ripple zero");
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
        "ui atlas full merge incl bookmark copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : bm::drawn_zh_copy130()) {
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
  check(glyphs, "camerabookmark130 zh glyphs resolve");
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



// Whole-window evidence: mirrored chrome around
// the real bookmark section in a Viewport window
// (the EditorApp mount drives the same render130
// and the same save/jump/rename/remove
// transactions; the host here applies jumps to
// the frame camera exactly as EditorApp applies
// them to camera_).
struct Frame130 {
  bm::State130 state;
  wf::Camera camera =
      make_camera(0.0f, 0.5f, 0.0f, 0.65f, 0.38f, 7.5f);
  bm::Probe130 probe;
  std::size_t persists = 0;
};

Frame130 make_frame130() {
  Frame130 frame;
  check(bm::save_bookmark130(
            &frame.state, "Gate View",
            make_camera(13.0f, 0.5f, -4.0f, 0.65f, 0.38f,
                        7.5f),
            1)
            .ok(),
        "frame fixture gate");
  check(bm::save_bookmark130(
            &frame.state, "Harbor",
            make_camera(-14.0f, 2.0f, 8.0f, -1.2f, 0.9f,
                        22.0f),
            2)
            .ok(),
        "frame fixture harbor");
  check(bm::save_bookmark130(
            &frame.state, "Pier",
            make_camera(0.0f, 0.0f, 14.0f, 3.0f, -0.4f,
                        4.0f))
            .ok(),
        "frame fixture pier");
  check(bm::select_bookmark130(&frame.state, "Gate View")
            .empty(),
        "frame fixture select gate");
  return frame;
}

void render_frame130(Frame130& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  const bm::Copy130 copy = bm::copy130(language);
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  // Hierarchy mirror.
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(300.0f, 640.0f));
  if (ImGui::Begin("Hierarchy")) {
    ImGui::TextUnformatted("Create Object   Delete");
    ImGui::Separator();
    ImGui::TextUnformatted("Harbor Group");
    ImGui::TextUnformatted("  Gate Mesh");
    ImGui::TextUnformatted("Scene Camera");
    ImGui::TextUnformatted("Pier Marker");
  }
  ImGui::End();
  // Viewport window: toolbar mirror + the real
  // bookmark section + viewport canvas mirror
  // showing the live camera the section jumps.
  ImGui::SetNextWindowPos(ImVec2(332.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(640.0f, 640.0f));
  if (ImGui::Begin("Viewport")) {
    ImGui::TextUnformatted(
        "Translate (W)  Rotate (E)  Scale (R)  World  "
        "Frame All  Close");
    bm::Host130 host;
    host.apply_camera = [&frame](const wf::Camera& camera,
                                 const std::string& name) {
      const std::string error =
          bm::validate_camera130(camera);
      if (!error.empty()) return error;
      frame.camera = camera;
      (void)name;
      return std::string();
    };
    host.persist = [&frame]() {
      ++frame.persists;
      return std::string();
    };
    const std::string error = bm::render130(
        &frame.state, frame.camera, theme, language, host,
        &frame.probe);
    (void)error;
    ImGui::Separator();
    ImGui::Text(
        "camera target %.2f %.2f %.2f yaw %.2f pitch "
        "%.2f distance %.2f",
        static_cast<double>(frame.camera.target.x),
        static_cast<double>(frame.camera.target.y),
        static_cast<double>(frame.camera.target.z),
        static_cast<double>(frame.camera.yaw),
        static_cast<double>(frame.camera.pitch),
        static_cast<double>(frame.camera.distance));
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        at, ImVec2(at.x + 608.0f, at.y + 430.0f),
        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 608.0f, at.y + 430.0f),
                  IM_COL32(74, 74, 74, 255));
    // Ground grid + target marker, monochrome.
    for (int i = 1; i < 8; ++i) {
      const float gx = at.x + 76.0f * static_cast<float>(i);
      draw->AddLine(ImVec2(gx, at.y),
                    ImVec2(gx, at.y + 430.0f),
                    IM_COL32(52, 52, 52, 255), 1.0f);
      const float gy = at.y + 54.0f * static_cast<float>(i);
      draw->AddLine(ImVec2(at.x, gy),
                    ImVec2(at.x + 608.0f, gy),
                    IM_COL32(52, 52, 52, 255), 1.0f);
    }
    const ImVec2 marker(at.x + 304.0f, at.y + 215.0f);
    draw->AddCircle(marker, 10.0f,
                    IM_COL32(242, 242, 242, 255), 24, 2.0f);
    draw->AddLine(ImVec2(marker.x - 18.0f, marker.y),
                  ImVec2(marker.x + 18.0f, marker.y),
                  IM_COL32(242, 242, 242, 255), 1.5f);
    draw->AddLine(ImVec2(marker.x, marker.y - 18.0f),
                  ImVec2(marker.x, marker.y + 18.0f),
                  IM_COL32(242, 242, 242, 255), 1.5f);
    draw->AddText(ImVec2(at.x + 12.0f, at.y + 12.0f),
                  IM_COL32(242, 242, 242, 255), copy.title);
  }
  ImGui::End();
  // Inspector mirror.
  ImGui::SetNextWindowPos(ImVec2(988.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(276.0f, 640.0f));
  if (ImGui::Begin("Inspector")) {
    ImGui::TextUnformatted(
        frame.state.selected.empty()
            ? "No bookmark selected"
            : frame.state.selected.c_str());
    ImGui::Text("%s: %zu", copy.selected,
                frame.state.bookmarks.size());
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move130(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button130(bool pressed, float x,
                                float y) {
  wf::WindowEvent event;
  event.type = pressed
                   ? wf::WindowEventType::MouseButtonPressed
                   : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at130(Frame130& frame, UiContext& ui,
                 i18n::Language language, float x, float y,
                 int width, int height) {
  render_frame130(frame, ui, language,
                  {mouse_move130(x, y)}, width, height);
  render_frame130(
      frame, ui, language,
      {mouse_move130(x, y), mouse_button130(true, x, y)},
      width, height);
  render_frame130(
      frame, ui, language,
      {mouse_move130(x, y), mouse_button130(false, x, y)},
      width, height);
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 800;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font = ui.font_pixels(font_w, font_h);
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

  // EN whole window.
  Frame130 frame = make_frame130();
  render_frame130(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn &&
            frame.probe.title == "Camera Bookmarks" &&
            frame.probe.bookmarks_drawn == 3 &&
            frame.probe.selected == "Gate View",
        "en bookmark section drawn");
  check(contains(frame.probe.footer, "selected: Gate View"),
        "en footer selected");
  const std::vector<std::uint8_t> en_image =
      capture("camerabookmark130_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en bookmarks=%d footer=%s\n",
              frame.probe.bookmarks_drawn,
              frame.probe.footer.c_str());

  // Injected click on the first bookmark button
  // (slot 1 Gate View): camera jumps to its
  // viewpoint.
  frame.camera =
      make_camera(-30.0f, 9.0f, 30.0f, -2.0f, 1.0f, 40.0f);
  click_at130(frame, ui, i18n::Language::En,
              (frame.probe.first_x0 + frame.probe.first_x1) *
                  0.5f,
              (frame.probe.first_y0 + frame.probe.first_y1) *
                  0.5f,
              width, height);
  check(near(frame.camera.target.x, 13.0, 1e-4) &&
            near(frame.camera.target.z, -4.0, 1e-4) &&
            near(frame.camera.distance, 7.5, 1e-4) &&
            frame.state.selected == "Gate View" &&
            frame.state.jumps >= 1,
        "injected bookmark click jumps camera");
  render_frame130(frame, ui, i18n::Language::En, {}, width,
                  height);
  const std::vector<std::uint8_t> after_image =
      capture("camerabookmark130_en_after.png");
  check(after_image != en_image,
        "after-jump frame differs from initial");

  // Injected Save click with a field name saves
  // the current viewpoint and persists.
  std::snprintf(frame.state.name_buffer,
                sizeof(frame.state.name_buffer), "%s",
                "Lookout");
  const std::size_t persists_before = frame.persists;
  click_at130(frame, ui, i18n::Language::En,
              (frame.probe.save_x0 + frame.probe.save_x1) *
                  0.5f,
              (frame.probe.save_y0 + frame.probe.save_y1) *
                  0.5f,
              width, height);
  check(bm::find_bookmark130(frame.state, "Lookout") !=
                nullptr &&
            frame.state.selected == "Lookout" &&
            frame.persists > persists_before,
        "injected save click saves and persists");

  // Injected Rename click renames the selection
  // to the field name; Delete click removes it.
  std::snprintf(frame.state.name_buffer,
                sizeof(frame.state.name_buffer), "%s",
                "Watchtower");
  render_frame130(frame, ui, i18n::Language::En, {}, width,
                  height);
  click_at130(frame, ui, i18n::Language::En,
              (frame.probe.rename_x0 +
               frame.probe.rename_x1) *
                  0.5f,
              (frame.probe.rename_y0 +
               frame.probe.rename_y1) *
                  0.5f,
              width, height);
  check(bm::find_bookmark130(frame.state, "Watchtower") !=
                nullptr &&
            bm::find_bookmark130(frame.state, "Lookout") ==
                nullptr &&
            frame.state.selected == "Watchtower",
        "injected rename click renames selection");
  render_frame130(frame, ui, i18n::Language::En, {}, width,
                  height);
  const std::size_t count_before =
      frame.state.bookmarks.size();
  click_at130(frame, ui, i18n::Language::En,
              (frame.probe.remove_x0 +
               frame.probe.remove_x1) *
                  0.5f,
              (frame.probe.remove_y0 +
               frame.probe.remove_y1) *
                  0.5f,
              width, height);
  check(frame.state.bookmarks.size() == count_before - 1 &&
            bm::find_bookmark130(frame.state, "Watchtower") ==
                nullptr &&
            frame.state.selected.empty(),
        "injected delete click removes selection");

  // ZH whole window, same fixture and section.
  Frame130 zh_frame = make_frame130();
  render_frame130(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.probe.drawn &&
            zh_frame.probe.bookmarks_drawn == 3,
        "zh bookmark section drawn");
  const std::vector<std::uint8_t> zh_image =
      capture("camerabookmark130_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf("EVIDENCE zh bookmarks=%d footer=%s\n",
              zh_frame.probe.bookmarks_drawn,
              zh_frame.probe.footer.c_str());
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance130-20261227";
  test_flags_registration();
  test_model();
  test_chords();
  test_persistence();
  test_atlas();
  test_frames(dir);
  std::printf("editor130 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
