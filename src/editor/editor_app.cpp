#include "weftforge/editor/editor_app.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>

#include "imgui.h"
#include "imgui_internal.h"  // DockBuilder (docking branch)
#include "weftforge/assets/gltf_loader.h"
#include "weftforge/editor/editor_panels76.h"
#include "weftforge/editor/editor_panels77.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_panels79.h"
#include "weftforge/editor/editor_panels80.h"
#include "weftforge/editor/editor_panels81.h"
#include "weftforge/editor/editor_panels82.h"
#include "weftforge/editor/editor_panels83.h"
#include "weftforge/editor/editor_panels84.h"
#include "weftforge/editor/editor_panels85.h"
#include "weftforge/editor/editor_panels86.h"
#include "weftforge/editor/editor_panels_data.h"
#include "weftforge/editor/editor_shell.h"
#include "weftforge/editor/editor_cmdpalette115.h"
#include "weftforge/editor/editor_settings111.h"
#include "weftforge/editor/editor_theme109.h"
#include "weftforge/editor/editor_recent119.h"
#include "weftforge/editor/editor_dragdrop121.h"
#include "weftforge/editor/editor_dragsource122.h"
#include "weftforge/editor/editor_autosave123.h"
#include "weftforge/editor/editor_autosave_settings124.h"
#include "weftforge/editor/editor_multidoc125.h"
#include "weftforge/editor/editor_session126.h"
#include "weftforge/editor/editor_findreplace128.h"
#include "weftforge/editor/editor_outlinemap129.h"
#include "weftforge/editor/editor_camerabookmark130.h"
#include "weftforge/editor/editor_measure131.h"
#include "weftforge/editor/editor_measure132.h"
#include "weftforge/editor/editor_layers135.h"
#include "weftforge/editor/editor_toast120.h"
#include "weftforge/editor/editor_undohistory117.h"
#include "weftforge/editor/scene_builder.h"
#include "weftforge/assets/image_io.h"
#include "weftforge/core/filesystem.h"

namespace wf::editor {
namespace {

constexpr float kClearColor[4] = {0.10f, 0.11f, 0.13f, 1.0f};
constexpr float kViewportClear[4] = {0.08f, 0.09f, 0.11f, 1.0f};

// Theme wiring (109th cut B group): the UI clear
// color is the current theme's background token,
// so panel gaps match light / high-contrast
// instead of a hard-coded dark blue-gray. The
// fallback only fires on corrupted internal state
// (the theme name is validated on every switch).
void theme_clear_color(const UiContext& ui, float out[4]) {
  theme108::ThemeState state;
  if (theme109::make_state(ui.theme_name(),
                           ui.theme_switch_count(), &state)
          .empty() &&
      theme109::background_clear_color(state, out)
          .empty()) {
    return;
  }
  for (int i = 0; i < 4; ++i) out[i] = kClearColor[i];
}

// View state for the five panels rendered by
// editor_panels76 (seventy-sixth cut): filters,
// folder, console ring and the sequencer panel.
// Document, selection and assets stay EditorApp-owned
// and are passed in every frame; nothing here invents
// rows. The console ring is fed from real editor
// status/error changes (see build_registry_stub_panels)
// and the sequencer starts empty -- no sequence is
// loaded until one is attached by a future cut.
struct Panels76State {
  panels76::OutlinerState outliner;
  panels76::ContentState content;
  panels76::ConsoleState console;
  panels76::SequencerState sequencer;
  console58::ConsoleLog console_log;
  sequencer56::SequencerPanel sequencer_panel;
  bool console_attached = false;
  std::string last_status;
  std::string last_error;
};

Panels76State& panels76_state() {
  static Panels76State state;
  return state;
}

// View state and documents for the five panels
// rendered by editor_panels77 (seventy-seventh cut):
// blueprint / material / terrain / animation documents
// start empty and draw their named empty states -- no
// graph, terrain or state machine is invented for
// them. The particle panel carries the particles57
// default emitter params, which are the data layer's
// own defaults. A3 stays unauthorized; rendering the
// blueprint canvas widens no AiPolicy.
struct Panels77State {
  panels77::BlueprintState blueprint;
  blueprint56::NodeGraph blueprint_graph;
  panels77::MaterialState material;
  material56::MaterialEditorDoc material_doc;
  panels77::ParticleState particle;
  particles57::ParticlePanel particle_panel;
  panels77::TerrainState terrain;
  terrain57::TerrainBrushDoc terrain_doc;
  panels77::AnimState77 anim;
  anim57::AnimBlueprint anim_blueprint;
};

Panels77State& panels77_state() {
  static Panels77State state;
  return state;
}

// View state and documents for the five panels
// rendered by editor_panels78 (seventy-eighth cut):
// physics / audio / input documents start empty and
// draw their named empty states; lighting / weather
// start at their data layers' own defaults (no
// lights, clear noon, no presets) -- nothing is
// invented for them. Physics simulated=false,
// weather applied_to_scene=false; A3 stays
// unauthorized and no AiPolicy is widened.
struct Panels78State {
  panels78::LightingState lighting;
  lighting59::LightingPanel lighting_panel;
  panels78::PhysicsState physics;
  physics60::PhysicsPanel physics_panel;
  panels78::AudioState audio;
  audio60::AudioPanel audio_panel;
  panels78::InputState input;
  input60::InputMap input_map;
  panels78::WeatherState78 weather;
  weather64::WeatherPanel weather_panel;
};

Panels78State& panels78_state() {
  static Panels78State state;
  return state;
}

// View state and documents for the five panels
// rendered by editor_panels79 (seventy-ninth cut):
// vehicle / quest / ecology / building documents
// start empty and draw their named empty states;
// replay starts at its data layer's own defaults
// (120 s, no bookmarks, daylight photo) -- nothing
// is invented for them. Vehicle simulated=false,
// quest executed=false, ecology applied_to_scene=
// false, building built=false, replay executed=
// false captured=false; A3 stays unauthorized and
// no AiPolicy is widened.
struct Panels79State {
  panels79::VehicleState vehicle;
  vehicle64::VehiclePanel vehicle_panel;
  panels79::QuestState quest;
  quest64::QuestPanel quest_panel;
  panels79::EcologyState ecology;
  ecology65::EcologyPanel ecology_panel;
  panels79::BuildingState building;
  building65::BuildingPanel building_panel;
  panels79::ReplayState replay;
  replay65::ReplayPanel replay_panel;
};

Panels79State& panels79_state() {
  static Panels79State state;
  return state;
}

// View state and documents for the five panels
// rendered by editor_panels80 (eightieth cut):
// character / cloth / destruction / streaming / pcg
// documents start empty and draw their named empty
// states; cloth / destruction / streaming / pcg
// settings start at their data layers' own defaults
// -- nothing is invented for them. Character posed=
// false, cloth simulated=false, destruction
// fractured=false, streaming streamed=false, pcg
// generated=false; A3 stays unauthorized and no
// AiPolicy is widened.
struct Panels80State {
  panels80::CharacterState character;
  character66::CharacterPanel character_panel;
  panels80::ClothState cloth;
  cloth66::ClothPanel cloth_panel;
  panels80::DestructionState destruction;
  destruction66::DestructionPanel destruction_panel;
  panels80::StreamingState streaming;
  streaming67::StreamingPanel streaming_panel;
  panels80::PcgState pcg;
  pcg67::PcgPanel pcg_panel;
};

Panels80State& panels80_state() {
  static Panels80State state;
  return state;
}

// View state and documents for the panels rendered
// by editor_panels81 (eighty-first cut): terrain /
// water / postfx documents start empty (settings at
// their data layers' own defaults), text starts at
// text69::default_panel (Basic Latin covered, CJK
// required but not covered -- the gap is named in
// the window), and the script VM document starts
// empty inside the already-implemented AICL window
// (script_vm was never a stub, so implemented goes
// 30 -> 34 and stubs 35 -> 31). Script executed=
// false a3_online_authorized=false, terrain
// applied=false, water simulated=false, postfx
// applied=false, text applied=false; A3 stays
// unauthorized and no AiPolicy is widened.
struct Panels81State {
  panels81::ScriptVmState script_vm;
  scriptvm67::ScriptVmPanel script_vm_panel;
  panels81::TerrainState terrain;
  terrain68::TerrainPanel terrain_panel;
  panels81::WaterState water;
  water68::WaterPanel water_panel;
  panels81::PostFxState postfx;
  postfx68::PostFxPanel postfx_panel;
  panels81::TextState text;
  text69::TextPanel text_panel = text69::default_panel();
};

Panels81State& panels81_state() {
  static Panels81State state;
  return state;
}

// View state and documents for the six panels
// rendered by editor_panels82 (eighty-second cut):
// achievement / accessibility documents start empty,
// mobile / cloud-save documents start with empty
// rows over their data layers' default settings
// (not the default_panel() examples, whose authored
// controls / written slots would be invented rows),
// XR starts at its data layer's own defaults, and
// telemetry starts from
// panels82::empty_telemetry_document (all category
// rules disabled, consent off, crash spec disabled,
// no event schemas -- a category-less panel does not
// validate). Achievement persisted=false,
// accessibility/mobile/xr applied=false, cloud
// synced=false, telemetry collected=false
// uploaded=false; A3 stays unauthorized and no
// AiPolicy is widened. Implemented goes 34 -> 40 of
// 65 and stubs 31 -> 25 (none of the six was already
// implemented).
struct Panels82State {
  panels82::AchievementState achievement;
  achievement69::AchievementPanel achievement_panel;
  panels82::AccessibilityState accessibility;
  accessibility69::AccessibilityPanel accessibility_panel;
  panels82::MobileState mobile;
  mobile70::MobilePanel mobile_panel;
  panels82::XrState xr;
  xr70::XrPanel xr_panel;
  panels82::CloudSaveState cloud_save;
  cloudsave70::CloudSavePanel cloud_save_panel;
  panels82::TelemetryState telemetry;
  telemetry71::TelemetryPanel telemetry_panel =
      panels82::empty_telemetry_document();
};

Panels82State& panels82_state() {
  static Panels82State state;
  return state;
}

// View state and documents for the six panels
// rendered by editor_panels83 (eighty-third cut):
// mod / adnl / character-asset / ui-editor documents
// start empty and validate empty, the behaviour tree
// starts as an empty draft (strict check names
// BehaviorTreeEmpty), and hot update starts from
// panels83::empty_hot_reload_document (no deltas, no
// rollback point, no signature -- the empty manifest
// is named in the window and a package scaffold is
// authored only on explicit user action, never the
// default_panel() example with its authored deltas
// and signature). Hot update applied=false, mod
// loaded=false, ADNL connected=false
// checkpoint_public=false memory_public=false
// personalized_training=false with provenance never
// relabelled, character imported=false
// files_public=false with no public location and a
// private likeness never public, behaviour tree
// executed=false, ui editor applied=false; A3 stays
// unauthorized and no AiPolicy is widened.
// Implemented goes 40 -> 46 of 65 and stubs 25 -> 19
// (none of the six was already implemented; registry
// id behaviour_tree keeps the British spelling).
struct Panels83State {
  panels83::HotReloadState hot_reload;
  hotreload71::HotReloadPanel hot_reload_panel =
      panels83::empty_hot_reload_document();
  panels83::ModState mod;
  mod71::ModPanel mod_panel;
  panels83::AdnlState adnl;
  adnl72::AdnlPanel adnl_panel;
  panels83::CharacterAssetState character_asset;
  character72::CharacterPanel character_asset_panel;
  panels83::BehaviourTreeState behaviour_tree;
  behaviortree72::BehaviorTreePanel behaviour_tree_panel;
  panels83::UiEditorState ui_editor;
  ui62::UiPanel ui_editor_panel;
};

Panels83State& panels83_state() {
  static Panels83State state;
  return state;
}

// View state and documents for the seven panels
// rendered by editor_panels84 (eighty-fourth cut,
// the first seven remaining stubs in registry sorted
// order): the AI assistant catalog is fed from the
// real document each frame and its plan starts
// unparsed, navmesh/prefab/action documents start
// empty (builtin action descriptors register only
// on explicit user action, unbound), the shell and
// layout-persist documents start at
// shuttleforge_current_layout with the layout53
// config defaults, and the panel-data adapters are
// fed the real document/content/AICL rows each
// frame. AI executed=false
// a3_online_authorized=false, navmesh
// registered=false baked=false, prefab
// instantiated=false, shell applied=false, adapters
// executed=false, layout written=false
// loaded=false, actions executed=false; A3 stays
// unauthorized and no AiPolicy is widened.
// Implemented goes 46 -> 53 of 65 and stubs 19 -> 12
// (none of the seven was already implemented).
struct Panels84State {
  panels84::AiAssistState ai_assist;
  panels84::NavmeshState navmesh;
  navmesh63::NavmeshPanel navmesh_panel;
  panels84::PrefabState prefab;
  panels84::PrefabDocument prefab_document;
  panels84::ShellState shell;
  shell::DockLayout shell_layout =
      shell::shuttleforge_current_layout();
  panels84::PanelsDataState panels_data;
  panels84::LayoutPersistState layout_persist;
  panels84::LayoutPersistDocument layout_document;
  panels84::ActionsState actions;
  actions54::ActionRegistry action_registry;
};

Panels84State& panels84_state() {
  static Panels84State state;
  return state;
}

// View state and documents for the seven panels
// rendered by editor_panels85 (eighty-fifth cut,
// the first seven remaining stubs in registry sorted
// order): the CJK font plan starts unprobed on the
// linux candidate list, localization/scene-doc
// documents start empty with their named gaps
// (reference locale not listed, document unnamed),
// build/save/plugin documents start empty, and the
// network panel starts at its data layer defaults
// (offline, no entries). CJK bundled=false
// redistributed=false merged=false, localization
// exported=false written=false applied=false, build
// built=false packaged=false, network
// transport_attached=false socket_opened=false,
// scene written=false loaded_from_file=false
// uploaded=false, save written_to_disk=false
// loaded=false, plugin loaded=false executed=false;
// A3 stays unauthorized and no AiPolicy is widened.
// Implemented goes 53 -> 60 of 65 and stubs 12 -> 5
// (none of the seven was already implemented).
struct Panels85State {
  panels85::CjkFontState cjk_font;
  panels85::LocalizationState localization;
  l10n62::LocPanel localization_panel;
  panels85::BuildState build;
  build61::BuildPanel build_panel;
  panels85::NetworkState network;
  network63::NetworkPanel network_panel;
  panels85::SceneDocState scene_doc;
  scenedoc59::SceneDocument scene_document;
  panels85::SaveState save;
  save63::SavePanel save_panel;
  panels85::PluginState plugin;
  panels85::PluginDocument plugin_document;
};

Panels85State& panels85_state() {
  static Panels85State state;
  return state;
}

// View state and documents for the five panels
// rendered by editor_panels86 (eighty-sixth cut,
// the whole remaining stub set in registry sorted
// order): the viewport wiring starts unwired (no
// scene, no camera, zero rect), the camera starts at
// its data layer defaults with gizmo mode none and
// no selection, the multi-viewport layout starts
// with no slots, and the profiler/VCS documents
// start empty (VCS detached). Viewport
// real_gpu_claimed=false real_gpu_presented=false
// texture_sampled=false, camera
// real_mouse_captured=false, multi
// real_mouse_drag=false, profiler captured=false
// sampled_process=false, vcs git_executed=false
// committed=false pushed=false; A3 stays
// unauthorized and no AiPolicy is widened.
// Implemented goes 60 -> 65 of 65 and stubs 5 -> 0
// (none of the five was already implemented); the
// labelled-stub fallback below is now unreachable
// and the View menu carries no (stub) suffix.
struct Panels86State {
  panels86::ViewportSceneState viewport_scene;
  panels86::ViewportCameraState viewport_camera;
  panels86::MultiViewportState multi_viewport;
  viewport58::MultiViewportLayout multi_layout;
  panels86::ProfilerState profiler;
  profiler61::ProfilerPanel profiler_panel;
  panels86::VcsState vcs;
  vcs61::VcsPanel vcs_panel;
};

Panels86State& panels86_state() {
  static Panels86State state;
  return state;
}

bool finite3(const Vec3& v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// Quaternion from a rotation matrix (upper 3x3, columns normalized first).
Quat quat_from_mat4(const Mat4& m) {
  Vec3 c0{m.m[0], m.m[1], m.m[2]};
  Vec3 c1{m.m[4], m.m[5], m.m[6]};
  Vec3 c2{m.m[8], m.m[9], m.m[10]};
  c0 = c0.normalized();
  c1 = c1.normalized();
  c2 = c2.normalized();
  const float trace = c0.x + c1.y + c2.z;
  Quat q;
  if (trace > 0.0f) {
    const float s = std::sqrt(trace + 1.0f) * 2.0f;
    q.w = 0.25f * s;
    q.x = (c1.z - c2.y) / s;
    q.y = (c2.x - c0.z) / s;
    q.z = (c0.y - c1.x) / s;
  } else if (c0.x > c1.y && c0.x > c2.z) {
    const float s = std::sqrt(1.0f + c0.x - c1.y - c2.z) * 2.0f;
    q.w = (c1.z - c2.y) / s;
    q.x = 0.25f * s;
    q.y = (c0.y + c1.x) / s;
    q.z = (c0.z + c2.x) / s;
  } else if (c1.y > c2.z) {
    const float s = std::sqrt(1.0f + c1.y - c0.x - c2.z) * 2.0f;
    q.w = (c2.x - c0.z) / s;
    q.x = (c0.y + c1.x) / s;
    q.y = 0.25f * s;
    q.z = (c1.z + c2.y) / s;
  } else {
    const float s = std::sqrt(1.0f + c2.z - c0.x - c1.y) * 2.0f;
    q.w = (c0.y - c1.x) / s;
    q.x = (c0.z + c2.x) / s;
    q.y = (c1.z + c2.y) / s;
    q.z = 0.25f * s;
  }
  return q.normalized();
}

// Euler XYZ (degrees): R = Rx * Ry * Rz, q = qx * qy * qz.
Quat quat_from_euler_xyz_degrees(const Vec3& degrees) {
  const Quat qx = Quat::from_axis_angle({1, 0, 0}, radians(degrees.x));
  const Quat qy = Quat::from_axis_angle({0, 1, 0}, radians(degrees.y));
  const Quat qz = Quat::from_axis_angle({0, 0, 1}, radians(degrees.z));
  return (qx * qy * qz).normalized();
}

Vec3 euler_xyz_degrees_from_quat(const Quat& quat) {
  const Mat4 m = quat.to_mat4();
  // R = Rx Ry Rz: m[8] = sin(y) element (col2,row0) with sign per layout.
  const float sy = std::clamp(m.m[8], -1.0f, 1.0f);
  const float y = std::asin(sy);
  float x = 0.0f;
  float z = 0.0f;
  if (std::abs(std::cos(y)) > 1e-4f) {
    x = std::atan2(-m.m[9], m.m[10]);
    z = std::atan2(-m.m[4], m.m[0]);
  } else {
    x = std::atan2(m.m[6], m.m[5]);
    z = 0.0f;
  }
  constexpr float kRadToDeg = 57.29577951308232f;
  return {x * kRadToDeg, y * kRadToDeg, z * kRadToDeg};
}

bool parse_float(const std::string& text, float& out) {
  if (text.empty()) {
    return false;
  }
  char* end = nullptr;
  const float value = std::strtof(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' || !std::isfinite(value)) {
    return false;
  }
  out = value;
  return true;
}

std::string format_float(float value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.4g", static_cast<double>(value));
  return buffer;
}

float point_segment_distance(float px, float py, float ax, float ay, float bx, float by) {
  const float abx = bx - ax;
  const float aby = by - ay;
  const float length_sq = abx * abx + aby * aby;
  float t = 0.0f;
  if (length_sq > 0.0f) {
    t = std::clamp(((px - ax) * abx + (py - ay) * aby) / length_sq, 0.0f, 1.0f);
  }
  const float dx = px - (ax + abx * t);
  const float dy = py - (ay + aby * t);
  return std::sqrt(dx * dx + dy * dy);
}

UiRect current_item_rect() {
  const ImVec2 min = ImGui::GetItemRectMin();
  const ImVec2 max = ImGui::GetItemRectMax();
  return UiRect{min.x, min.y, max.x - min.x, max.y - min.y, true};
}

}  // namespace

// Settings state (111th cut B group): the unified
// settings110 model plus its persistence startup
// and the localized copy cache. Defined here so
// editor_app.h stays ImGui-free.
struct EditorApp::SettingsImpl111 {
  settings110::EditorSettings110 settings =
      settings111::default_app_settings111();
  // Pre-edit snapshot for transactional panel
  // application (revert target on refusal).
  settings110::EditorSettings110 before_panel =
      settings111::default_app_settings111();
  settings110::SettingsStartup110 startup;
  std::string status;
  settings111::LocalizedCopy111 copy;
  std::string copy_language;
  bool copy_valid = false;
};

// Command palette mount (115th cut B group): the
// mount state plus the actions54 registry whose
// menu-only actions (delete/play/pause/stop/
// save-layout/reset-layout) get real EditorApp
// callbacks below, so palette execution never
// lands on an unbound action. Defined here so
// editor_app.h stays ImGui-free.
struct EditorApp::PaletteImpl115 {
  cmdpalette115::Mount115 mount;
  actions54::ActionRegistry actions;
};

// Undo history timeline (117th cut B group): the
// 116 model is this app's live command timeline.
// Defined here so editor_app.h stays ImGui-free.
struct EditorApp::HistoryImpl117 {
  undohistory116::History116 history{
      undohistory117::kAppHistoryCapacity};
};

// Recent files / project browser (118th cut B
// group): recent list plus the browser snapshot
// of the open project. 119th cut B group adds
// the ini persistence startup decision, the last
// persistence status and the atomic-write count.
// Defined here so editor_app.h stays ImGui-free.
struct EditorApp::RecentImpl118 {
  recent118::RecentList118 list;
  recent118::ProjectBrowser118 browser;
  std::string status;
  recent119::RecentStartup119 startup;
  std::string ini_status;
  std::size_t writes = 0;
};

// Toast queue (120th cut B group): the toast120
// bounded queue behind a pimpl so editor_app.h
// stays ImGui-free. Session state only; the
// frame clock in EditorApp is its time source.
struct EditorApp::ToastImpl120 {
  toast120::ToastQueue120 queue;
};

// Drag-drop file import (121st cut B group): the
// dragdrop121 drop queue + hover state machine
// behind a pimpl so editor_app.h stays
// ImGui-free. Session state only; pack drops
// delegate to the actions94 import55 queue,
// rebound at each use.
struct EditorApp::DragDropImpl121 {
  dragdrop121::DropQueue121 queue;
  dragdrop121::Hover121 hover;
  // Platform drag-source adapter (122nd cut B
  // group): Win32 WM_DROPFILES / Cocoa
  // NSDragging / X11 Xdnd messages parsed by
  // platform/dragsource122.h feed this adapter,
  // which drives the hover machine above and
  // dispatches terminal drops into
  // EditorApp::drop_files121. content_dest stays
  // at the project root: EditorApp has no
  // Content Browser current-folder state yet
  // (named gap in editor_dragsource122.h).
  dragsource122::PlatformDragAdapter122 adapter;
};

// Autosave / crash recovery (123rd cut B group,
// multi-slot since the 126th): the session126
// manager -- one recovery slot per tab, each
// with its own autosave123 scheduler, prompt
// and pending record, plus the prompt queue.
// Defined here so editor_app.h stays ImGui-free.
struct EditorApp::AutosaveImpl123 {
  session126::Manager126 manager;
};

// Multi-document tabs (125th cut B group): the
// multidoc125 tab state plus one stash per
// inactive tab. The active tab's document /
// manifest / project / timeline / selection live
// in the EditorApp members; switching swaps the
// stash with the live members. The 116 timeline
// closures capture &document_ (a stable member
// address), so swapping document content keeps
// every tab's undo/redo valid. Defined here so
// editor_app.h stays ImGui-free.
// Global find/replace mount (128th cut B
// group): the findreplace128 mount (127 state
// machine + real-source corpus + buffers)
// behind a pimpl so editor_app.h stays
// ImGui-free. Session state only, not persisted.
struct EditorApp::FindReplaceImpl128 {
  findreplace128::Mount128 mount;
};

// Scene outline minimap mount (129th cut B
// group): the outlinemap129 state behind a
// pimpl so editor_app.h stays ImGui-free.
// Session state only, not persisted.
struct EditorApp::OutlineMapImpl129 {
  outlinemap129::State129 state;
};

// Camera bookmarks mount (130th cut B group):
// the camerabookmark130 state plus its ini
// startup decision behind a pimpl so
// editor_app.h stays ImGui-free.
struct EditorApp::CameraBookmarkImpl130 {
  camerabookmark130::State130 state;
  camerabookmark130::BookmarkStartup130 startup;
  std::size_t writes = 0;
};

// Measure tool mount (131st cut B group): the
// measure131 state behind a pimpl so
// editor_app.h stays ImGui-free. Session state
// only, not persisted. The 132nd cut adds the
// click-placement state beside it.
struct EditorApp::MeasureImpl131 {
  measure131::State131 state;
  measure132::ClickState132 click;
};

// Entity layers mount (135th cut B group): the
// layers134 state plus its ini startup decision
// behind a pimpl so editor_app.h stays
// ImGui-free.
struct EditorApp::LayersImpl135 {
  layers134::State134 state =
      layers134::make_default_state134();
  layers135::LayersStartup135 startup;
  std::size_t writes = 0;
};

struct EditorApp::MultidocImpl125 {
  struct Stash125 {
    EditorDocument document;
    AssetManifest manifest;
    ProjectInfo info;
    std::string root;
    bool has_project = false;
    undohistory116::History116 history{
        undohistory117::kAppHistoryCapacity};
    std::set<ObjectId> selection;
    ObjectId primary = kInvalidObjectId;
    bool interrupted_save_found = false;
  };
  multidoc125::State125 state;
  std::map<std::uint64_t, Stash125> stashes;
};

EditorApp::EditorApp()
    : panel_registry_(recent118::app_registry118()),
      settings_impl_(std::make_unique<SettingsImpl111>()),
      palette_impl_(std::make_unique<PaletteImpl115>()) {
  history_impl_ = std::make_unique<HistoryImpl117>();
  recent_impl_ = std::make_unique<RecentImpl118>();
  toast_impl_ = std::make_unique<ToastImpl120>();
  dragdrop_impl_ = std::make_unique<DragDropImpl121>();
  autosave_impl_ = std::make_unique<AutosaveImpl123>();
  multidoc_impl_ = std::make_unique<MultidocImpl125>();
  findreplace_impl_ =
      std::make_unique<FindReplaceImpl128>();
  outlinemap_impl_ =
      std::make_unique<OutlineMapImpl129>();
  camerabookmark_impl_ =
      std::make_unique<CameraBookmarkImpl130>();
  measure_impl_ = std::make_unique<MeasureImpl131>();
  layers_impl_ = std::make_unique<LayersImpl135>();
  // The editor starts on one pristine untitled
  // tab (125th cut); the first project open
  // reuses it instead of leaving a stray tab.
  (void)multidoc125::create_untitled125(
      &multidoc_impl_->state, "Untitled");
  multidoc_status_ =
      multidoc125::describe125(multidoc_impl_->state,
                               panel_registry_);
  // Session generation token (126th cut):
  // untitled slot keys derive from it, so a
  // later session never collides with this
  // session's untitled recovery files. A loaded
  // session replaces it with its own generation.
  {
    std::uint64_t entropy =
        static_cast<std::uint64_t>(std::time(nullptr));
    try {
      std::random_device device;
      entropy ^= (static_cast<std::uint64_t>(device()) << 32) ^
                 static_cast<std::uint64_t>(device());
    } catch (...) {
      entropy ^= 0x9e3779b97f4a7c15ull;
    }
    const char* hex = "0123456789abcdef";
    std::string token = "g";
    for (int shift = 60; shift >= 0; shift -= 4)
      token.push_back(
          hex[(entropy >> shift) & 0xfull]);
    session_generation_ = token;
  }
  autosave_impl_->manager.generation = session_generation_;
  (void)ensure_slot_for_tab126(
      multidoc_impl_->state.active_id);
  session_status_ = session126::describe126(
      autosave_impl_->manager, panel_registry_);
  sync_autosave_probe123();
  refresh_localized_copy();
  // Ctrl+P alias registered in the app shortcut
  // table (115th cut): historical default 29 +
  // command_palette_alias = 30. A refusal here
  // can only mean corrupted defaults; it is named
  // in palette_status, never silent. A persisted
  // table that holds Ctrl+P elsewhere is handled
  // at init() load, where the rebind wins.
  palette_status_ = cmdpalette115::ensure_alias_in_settings115(
      &settings_impl_->settings, panel_registry_);
  if (!palette_status_.empty()) {
    last_error_ = palette_status_;
    status_message_ = palette_status_;
  }
  // Ctrl+H / Ctrl+Shift+H registered in the app
  // shortcut table (128th cut): app table 30 ->
  // 32 over the historical 29. A refusal here can
  // only mean corrupted defaults; it is named in
  // findreplace_status, never silent. A persisted
  // table that holds an H chord elsewhere is
  // handled at init() load, where the rebind wins.
  findreplace_status_ =
      findreplace128::ensure_chords_in_settings128(
          &settings_impl_->settings, panel_registry_);
  if (!findreplace_status_.empty()) {
    last_error_ = findreplace_status_;
    status_message_ = findreplace_status_;
  }
  // Ctrl+1..9 / Ctrl+Shift+1..9 camera-bookmark
  // chords registered in the app shortcut table
  // (130th cut): app table 32 -> 50 over the
  // historical 29. A refusal here can only mean
  // corrupted defaults; it is named in
  // camerabookmark_status, never silent. A
  // persisted table that holds a digit chord
  // elsewhere is handled at init() load, where
  // the rebind wins.
  camerabookmark_status_ =
      camerabookmark130::ensure_chords_in_settings130(
          &settings_impl_->settings, panel_registry_);
  if (!camerabookmark_status_.empty()) {
    last_error_ = camerabookmark_status_;
    status_message_ = camerabookmark_status_;
  }
  camerabookmark_ini_status_ =
      camerabookmark_impl_->startup.status;
  sync_camerabookmark_probe130();
  layers_ini_status_ = layers_impl_->startup.status;
  sync_layers_probe135();
  actions54::ActionRegistry& actions = palette_impl_->actions;
  (void)actions54::register_builtin_actions(actions);
  (void)actions.bind(
      "delete_selection",
      [this](const actions54::ActionContext&) -> std::string {
        if (selection_.empty())
          return "DeleteSelectionRefused:empty_selection";
        if (Status status = delete_selected(); !status.ok())
          return status.error().message;
        return "";
      });
  (void)actions.bind(
      "play",
      [this](const actions54::ActionContext&) -> std::string {
        if (!has_project_) return "PlayRefused:no_project_open";
        const actions94::ActionResult94 result =
            actions94_.play.play(
                panels76_state().sequencer_panel);
        return result.ok() ? std::string() : result.error;
      });
  (void)actions.bind(
      "pause",
      [this](const actions54::ActionContext&) -> std::string {
        const actions94::ActionResult94 result =
            actions94_.play.pause(
                panels76_state().sequencer_panel);
        return result.ok() ? std::string() : result.error;
      });
  (void)actions.bind(
      "stop",
      [this](const actions54::ActionContext&) -> std::string {
        const actions94::ActionResult94 result =
            actions94_.play.stop(
                panels76_state().sequencer_panel);
        return result.ok() ? std::string() : result.error;
      });
  (void)actions.bind(
      "save_layout",
      [this](const actions54::ActionContext&) -> std::string {
        if (!ini_startup_.persistence_active())
          return "SaveLayoutRefused:layout_ini_not_active";
        capture_layout_visibility();
        const dispatch93::IniSave93 save =
            dispatch93::prepare_ini_save(ini_startup_,
                                         current_layout_);
        if (!save.ok()) return save.error;
        if (Status status =
                fs::write_text_file_atomic(save.path, save.text);
            !status.ok())
          return "LayoutIniWriteFailed:path=" + save.path +
                 ":" + status.error().message;
        return "";
      });
  (void)actions.bind(
      "reset_layout",
      [this](const actions54::ActionContext&) -> std::string {
        current_layout_ = dispatch93::seeded_layout93();
        apply_layout_visibility(current_layout_);
        dock_layout_built_ = false;
        sync_visibility_from_bools();
        sync_settings_visibility();
        return "";
      });
}

EditorApp::~EditorApp() = default;

void EditorApp::refresh_localized_copy() {
  SettingsImpl111& impl = *settings_impl_;
  const std::string tag = i18n106::language_tag(
      impl.settings.language.current);
  if (impl.copy_valid && impl.copy_language == tag) return;
  settings111::LocalizedCopy111 copy =
      settings111::build_localized_copy111(
          recent118::app_i18n_table118(),
          &impl.settings.language);
  if (!copy.ok()) {
    // Keep the previous copy standing; name the
    // refusal instead of silently falling back.
    last_error_ = copy.error;
    status_message_ = copy.error;
    return;
  }
  impl.copy = std::move(copy);
  impl.copy_language = tag;
  impl.copy_valid = true;
  if (!impl.copy.fallback_keys.empty()) {
    status_message_ =
        "LanguageFallback:keys=" +
        std::to_string(impl.copy.fallback_keys.size()) +
        " first=" + impl.copy.fallback_keys.front() +
        " shown=en";
  }
}

void EditorApp::sync_settings_visibility() {
  settings_impl_->settings.visibility = panel_visibility_;
}

// Apply a settings model the panel just edited.
// Everything is validated before any application
// end moves; on refusal the model reverts to the
// pre-edit snapshot and every end (theme,
// language copy, visibility) is restored, with
// the refusal named in the status bar.
std::string EditorApp::apply_settings_from_panel() {
  SettingsImpl111& impl = *settings_impl_;
  // 115th cut: a panel shortcut reset lands on
  // the historical 29; re-register the Ctrl+P
  // alias when Ctrl+P is free. When a rebind
  // holds Ctrl+P the alias stays absent and the
  // refusal is named in palette_status, but the
  // panel edit itself is not reverted for it.
  {
    const cmdpalette115::AliasAudit115 audit =
        cmdpalette115::audit_chords115(impl.settings.shortcuts);
    if (audit.ok() && !audit.alias_registered &&
        audit.alias_free) {
      palette_status_ =
          cmdpalette115::ensure_alias_in_settings115(
              &impl.settings, panel_registry_);
    }
  }
  // 128th cut: same for the H chords -- a panel
  // shortcut reset lands on the historical 29;
  // re-register whichever H chord is free. A held
  // chord is named in findreplace_status, the
  // panel edit itself is not reverted for it.
  ensure_findreplace_chords128();
  // 130th cut: same for the digit chords.
  ensure_camerabookmark_chords130();
  const settings110::EditorSettings110& candidate =
      impl.settings;
  std::string error = settings110::validate_settings110(
      candidate, panel_registry_);
  if (error.empty())
    error = settings111::validate_dispatchable111(
        candidate.shortcuts);
  if (error.empty()) {
    const dispatch93::CoverageReport93 coverage =
        dispatch93::validate_coverage93(candidate.shortcuts);
    if (!coverage.ok()) error = coverage.error;
  }
  if (error.empty()) {
    float effective = 0.0f;
    error = settings111::effective_dpi111(host_dpi_,
                                          candidate,
                                          &effective);
  }
  if (error.empty()) {
    // Autosave end pre-validation (124th cut):
    // the scheduler's own validator over the
    // converted config, before any end moves.
    error = autosave123::validate_config123(
        autosave_settings124::config_from_settings124(
            candidate.autosave));
  }
  if (error.empty()) {
    // Theme end: live switch at the current DPI.
    error = ui_.set_theme(theme108::theme_id_name(
        candidate.theme.current));
  }
  if (!error.empty()) {
    impl.settings = impl.before_panel;
    {
      autosave123::State123 scratch;
      scratch.config = autosave_impl_->manager.config;
      (void)autosave_settings124::apply_settings_autosave124(
          impl.settings, &scratch);
      (void)session126::set_config126(
          &autosave_impl_->manager, scratch.config);
    }
    sync_autosave_probe123();
    (void)ui_.set_theme(theme108::theme_id_name(
        impl.settings.theme.current));
    panel_visibility_ = impl.settings.visibility;
    sync_bools_from_visibility();
    impl.copy_valid = false;
    refresh_localized_copy();
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  // Language end: rebuild the copy cache.
  impl.copy_valid = false;
  refresh_localized_copy();
  // Visibility end: docked windows follow.
  const std::string visibility_error =
      settings111::apply_visibility111(
          candidate, &panel_visibility_, panel_registry_);
  if (!visibility_error.empty()) {
    last_error_ = visibility_error;
    status_message_ = visibility_error;
    return visibility_error;
  }
  sync_bools_from_visibility();
  // Autosave end (124th cut): the model config
  // applies to the live scheduler last, after
  // every other end accepted; pre-validated
  // above, so a refusal here means corrupted
  // state -- revert model + live together and
  // name it, never split the two truths.
  {
    std::string autosave_error;
    {
      autosave123::State123 scratch;
      scratch.config = autosave_impl_->manager.config;
      autosave_error =
          autosave_settings124::apply_settings_autosave124(
              impl.settings, &scratch);
      if (autosave_error.empty())
        autosave_error = session126::set_config126(
            &autosave_impl_->manager, scratch.config);
    }
    if (!autosave_error.empty()) {
      impl.settings = impl.before_panel;
      autosave123::State123 scratch;
      scratch.config = autosave_impl_->manager.config;
      (void)autosave_settings124::
          apply_settings_autosave124(impl.settings,
                                     &scratch);
      (void)session126::set_config126(
          &autosave_impl_->manager, scratch.config);
      sync_autosave_probe123();
      last_error_ = autosave_error;
      status_message_ = autosave_error;
      return autosave_error;
    }
    sync_autosave_probe123();
  }
  // Shortcut end: dispatch reads the model table
  // directly; DPI end: frame() recomputes the
  // effective DPI from the model every frame.
  status_message_ =
      settings111::describe111(impl.settings, panel_registry_);
  return "";
}

std::string EditorApp::set_language(const std::string& tag) {
  SettingsImpl111& impl = *settings_impl_;
  const std::string error = settings110::set_language_by_tag110(
      &impl.settings, tag, panel_registry_);
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  impl.copy_valid = false;
  refresh_localized_copy();
  status_message_ = "Language: " + language_tag();
  {
    // Authored in the newly applied language.
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(0, copy.language_changed,
                        language_tag(), "language.changed",
                        3.0, "", "");
  }
  return "";
}

std::string EditorApp::language_tag() const {
  return i18n106::language_tag(
      settings_impl_->settings.language.current);
}

std::uint64_t EditorApp::language_switch_count() const {
  return settings_impl_->settings.language.switch_count;
}

std::uint64_t EditorApp::language_fallback_count() const {
  return settings_impl_->settings.language.fallback_count;
}

std::string EditorApp::localized_label(
    const std::string& key) const {
  return settings_impl_->copy.label(key);
}

std::string EditorApp::set_settings_dpi_milli(int dpi_milli) {
  SettingsImpl111& impl = *settings_impl_;
  settings110::EditorSettings110 candidate = impl.settings;
  std::string error = settings110::set_dpi_milli110(
      &candidate, dpi_milli, panel_registry_);
  if (error.empty()) {
    float effective = 0.0f;
    error = settings111::effective_dpi111(host_dpi_, candidate,
                                          &effective);
  }
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  impl.settings = std::move(candidate);
  status_message_ =
      "DPI scale: " + std::to_string(dpi_milli) + " milli";
  return "";
}

int EditorApp::settings_dpi_milli() const {
  return settings_impl_->settings.dpi_milli;
}

std::string EditorApp::rebind_shortcut(
    const std::string& action_id, const std::string& chord) {
  SettingsImpl111& impl = *settings_impl_;
  const std::string error = settings111::rebind_shortcut111(
      &impl.settings, action_id, chord, panel_registry_);
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  // 115th cut: if this rebind freed Ctrl+P and
  // the alias was absent (held-refusal state),
  // register it now; a refusal is named in
  // palette_status and does not undo the rebind.
  {
    const cmdpalette115::AliasAudit115 audit =
        cmdpalette115::audit_chords115(impl.settings.shortcuts);
    if (audit.ok() && !audit.alias_registered &&
        audit.alias_free) {
      palette_status_ =
          cmdpalette115::ensure_alias_in_settings115(
              &impl.settings, panel_registry_);
    }
  }
  // 128th cut: if this rebind freed an H chord
  // and that action was absent (held-refusal
  // state), register it now.
  ensure_findreplace_chords128();
  // 130th cut: same for a freed digit chord.
  ensure_camerabookmark_chords130();
  status_message_ = "Shortcut: " + action_id + " = " +
                    shortcut_chord(action_id);
  return "";
}

std::string EditorApp::reset_shortcuts() {
  SettingsImpl111& impl = *settings_impl_;
  const std::string error = settings110::reset_shortcuts110(
      &impl.settings, panel_registry_);
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  // 115th cut: reset lands on the historical 29;
  // the app table re-registers Ctrl+P (30).
  palette_status_ = cmdpalette115::ensure_alias_in_settings115(
      &impl.settings, panel_registry_);
  if (!palette_status_.empty()) {
    last_error_ = palette_status_;
    status_message_ = palette_status_;
    return palette_status_;
  }
  // 128th cut: and both H chords (32).
  findreplace_status_ =
      findreplace128::ensure_chords_in_settings128(
          &impl.settings, panel_registry_);
  if (!findreplace_status_.empty()) {
    last_error_ = findreplace_status_;
    status_message_ = findreplace_status_;
    return findreplace_status_;
  }
  // 130th cut: and the 18 digit chords (50).
  camerabookmark_status_ =
      camerabookmark130::ensure_chords_in_settings130(
          &impl.settings, panel_registry_);
  if (!camerabookmark_status_.empty()) {
    last_error_ = camerabookmark_status_;
    status_message_ = camerabookmark_status_;
    return camerabookmark_status_;
  }
  status_message_ = "Shortcuts reset to defaults";
  return "";
}

std::string EditorApp::shortcut_chord(
    const std::string& action_id) const {
  return settings111::chord_for_action111(
      settings_impl_->settings, action_id);
}

std::uint64_t EditorApp::settings_revision() const {
  return settings_impl_->settings.revision;
}

const std::string& EditorApp::settings_status() const {
  return settings_impl_->status;
}

bool EditorApp::settings_persistence_active() const {
  return settings_impl_->startup.persistence_active();
}

// ---- Command palette (115th cut B group) -------
std::string EditorApp::open_command_palette() {
  sync_visibility_from_bools();
  sync_settings_visibility();
  const std::string error = cmdpalette115::open_mount115(
      &palette_impl_->mount, settings_impl_->settings,
      panel_registry_,
      recent118::app_i18n_table118());
  palette_status_ = error;
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
  } else {
    status_message_ = "Command palette opened";
  }
  return error;
}

std::string EditorApp::close_command_palette() {
  const std::string error =
      cmdpalette115::close_mount115(&palette_impl_->mount);
  if (error.empty()) status_message_ = "Command palette closed";
  return error;
}

std::string EditorApp::toggle_command_palette() {
  if (palette_impl_->mount.open())
    return close_command_palette();
  return open_command_palette();
}

bool EditorApp::command_palette_open() const {
  return palette_impl_->mount.open();
}

std::string EditorApp::set_command_palette_query(
    const std::string& query) {
  cmdpalette115::Mount115& mount = palette_impl_->mount;
  if (!mount.open())
    return "CmdPalette115:PaletteClosedRefused:set_query";
  const std::string error = cmdpalette114::set_query114(
      &mount.state, mount.catalog, query);
  if (!error.empty()) {
    mount.status = error;
    palette_status_ = error;
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  mount.synced_query = mount.state.query;
  std::snprintf(mount.query_buffer,
                sizeof(mount.query_buffer), "%s",
                mount.state.query.c_str());
  return "";
}

std::string EditorApp::command_palette_query() const {
  return palette_impl_->mount.state.query;
}

int EditorApp::command_palette_selected() const {
  return palette_impl_->mount.state.selected;
}

std::size_t EditorApp::command_palette_hits() const {
  return palette_impl_->mount.state.hits.size();
}

const std::string& EditorApp::palette_status() const {
  return palette_status_;
}

// ---- Global find/replace (128th cut B group) --
// Register whichever H chord is missing and free
// (reset / rebind-freed / panel edit / palette
// shortcut reset / persisted load). A held chord
// is named in findreplace_status and does not
// undo the operation that freed the other chord.
void EditorApp::ensure_findreplace_chords128() {
  const findreplace128::ChordAudit128 audit =
      findreplace128::audit_chords128(
          settings_impl_->settings.shortcuts);
  if (!audit.ok()) {
    findreplace_status_ = audit.error;
    return;
  }
  const bool primary_missing =
      !audit.primary_registered && audit.primary_free;
  const bool alias_missing =
      !audit.alias_registered && audit.alias_free;
  if (!primary_missing && !alias_missing) return;
  findreplace_status_ =
      findreplace128::ensure_chords_in_settings128(
          &settings_impl_->settings, panel_registry_);
}

std::string EditorApp::open_find_replace128() {
  findreplace128::Mount128& mount =
      findreplace_impl_->mount;
  const std::string error = findreplace128::open_mount128(
      &mount, findreplace128::collect_corpus128(
                  document_, manifest_, project_root_,
                  has_project_));
  findreplace_collected_revision_ = document_revision_;
  findreplace_collected_tab_ =
      multidoc_impl_->state.active_id;
  findreplace_status_ = error;
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
  } else {
    status_message_ = "Find and replace opened (" +
                      mount.notes.describe() + ")";
  }
  return error;
}

std::string EditorApp::close_find_replace128() {
  const std::string error =
      findreplace128::close_mount128(
          &findreplace_impl_->mount);
  if (error.empty())
    status_message_ = "Find and replace closed";
  return error;
}

std::string EditorApp::toggle_find_replace128() {
  if (findreplace_impl_->mount.open())
    return close_find_replace128();
  return open_find_replace128();
}

bool EditorApp::find_replace_open128() const {
  return findreplace_impl_->mount.open();
}

std::string EditorApp::set_find_replace_query128(
    const std::string& query) {
  const std::string error = findreplace128::set_query128(
      &findreplace_impl_->mount, query);
  findreplace_status_ = error;
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
  }
  return error;
}

std::string EditorApp::set_find_replace_replacement128(
    const std::string& replacement) {
  const std::string error =
      findreplace128::set_replacement128(
          &findreplace_impl_->mount, replacement);
  findreplace_status_ = error;
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
  }
  return error;
}

std::string EditorApp::replace_all_find_replace128() {
  findreplace128::Mount128& mount =
      findreplace_impl_->mount;
  const findreplace127::ReplaceResult127 result =
      findreplace128::replace_all128(
          &mount, &document_, &manifest_, project_root_,
          has_project_, &history_impl_->history,
          [this]() {
            document_revision_ += 1;
            asset_scan_dirty_ = true;
            sync_active_tab125();
          });
  findreplace_collected_revision_ = document_revision_;
  findreplace_collected_tab_ =
      multidoc_impl_->state.active_id;
  if (!result.ok()) {
    findreplace_status_ = result.error;
    last_error_ = result.error;
    status_message_ = result.error;
    return result.error;
  }
  findreplace_status_ = mount.status;
  status_message_ =
      "Find/replace: replaced " +
      std::to_string(result.total_occurrences) +
      " occurrence(s) in " +
      std::to_string(result.items_changed) +
      " item(s) (one undo step)";
  last_error_.clear();
  return "";
}

std::string EditorApp::find_replace_query128() const {
  return findreplace_impl_->mount.state.query;
}

std::size_t EditorApp::find_replace_hits128() const {
  return findreplace_impl_->mount.state.total;
}

int EditorApp::find_replace_selected128() const {
  return findreplace_impl_->mount.state.selected;
}

const std::string& EditorApp::findreplace_status128()
    const {
  return findreplace_status_;
}

std::string EditorApp::findreplace_describe128() const {
  return findreplace128::describe128(
      findreplace_impl_->mount,
      settings_impl_->settings.shortcuts,
      panel_registry_);
}

// Jump-to-hit focus (128th cut): entity selects
// in the hierarchy, asset selects in the asset
// browser, script seeds the browser search with
// its file name (no script text editor exists
// yet; named in editor_findreplace128.h). A hit
// whose item vanished refuses by name.
std::string EditorApp::jump_findreplace128(
    int source, std::size_t item_index,
    const std::string& label) {
  findreplace128::Mount128& mount =
      findreplace_impl_->mount;
  if (source == 0) {
    if (item_index >= mount.entity_ids.size() ||
        !document_.contains(mount.entity_ids[item_index]))
      return "FindReplace128:JumpTargetGoneRefused:"
             "source=entity item=" +
             label;
    show_hierarchy_ = true;
    select(mount.entity_ids[item_index], false);
    status_message_ = "Find/replace jump: entity '" +
                      label + "'";
    return "";
  }
  if (source == 2) {
    if (item_index >= mount.asset_ids.size() ||
        manifest_.find(mount.asset_ids[item_index]) ==
            nullptr)
      return "FindReplace128:JumpTargetGoneRefused:"
             "source=asset item=" +
             label;
    show_asset_browser_ = true;
    selected_asset_ = mount.asset_ids[item_index];
    status_message_ =
        "Find/replace jump: asset '" + label + "'";
    return "";
  }
  show_asset_browser_ = true;
  focus_asset_search_ = true;
  std::snprintf(asset_search_, sizeof(asset_search_),
                "%s", fs::file_name(label).c_str());
  status_message_ =
      "Find/replace jump: script '" + label + "'";
  return "";
}

void EditorApp::build_findreplace_overlay128() {
  findreplace128::Mount128& mount =
      findreplace_impl_->mount;
  probe_.findreplace_open = mount.open();
  if (!mount.open()) {
    probe_.findreplace_hits = 0;
    probe_.findreplace_rows = 0;
    probe_.findreplace_selected = -1;
    probe_.findreplace_overlay = UiRect{};
    probe_.findreplace_query = UiRect{};
    probe_.findreplace_replace_all = UiRect{};
    return;
  }
  // Corpus freshness: the document or active tab
  // moved under the open card (edit, undo, tab
  // switch) -- recollect and re-search so the
  // preview never plans on a stale snapshot.
  if (findreplace_collected_revision_ !=
          document_revision_ ||
      findreplace_collected_tab_ !=
          multidoc_impl_->state.active_id) {
    const std::string error =
        findreplace128::refresh_mount128(
            &mount, findreplace128::collect_corpus128(
                        document_, manifest_,
                        project_root_, has_project_));
    findreplace_collected_revision_ = document_revision_;
    findreplace_collected_tab_ =
        multidoc_impl_->state.active_id;
    if (!error.empty()) {
      findreplace_status_ = error;
      last_error_ = error;
      status_message_ = error;
    }
  }
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  findreplace128::Host128 host;
  host.jump = [this](
                  const findreplace127::Hit127& hit,
                  const findreplace128::Mount128&) {
    return jump_findreplace128(
        static_cast<int>(hit.source), hit.item_index,
        hit.item_label);
  };
  host.replace_all = [this]() {
    return replace_all_find_replace128();
  };
  findreplace128::Probe128 overlay_probe;
  const std::string error =
      findreplace128::render_overlay128(
          &mount, theme,
          settings_impl_->settings.language.current, host,
          &overlay_probe);
  probe_.findreplace_open = mount.open();
  probe_.findreplace_hits = mount.state.total;
  probe_.findreplace_rows = static_cast<std::size_t>(
      overlay_probe.body.rows_drawn);
  probe_.findreplace_selected = mount.state.selected;
  probe_.findreplace_overlay = UiRect{
      overlay_probe.body.x0, overlay_probe.body.y0,
      overlay_probe.body.x1 - overlay_probe.body.x0,
      overlay_probe.body.y1 - overlay_probe.body.y0,
      overlay_probe.body.drawn};
  probe_.findreplace_query = UiRect{
      overlay_probe.body.query_x0,
      overlay_probe.body.query_y0,
      overlay_probe.body.query_x1 -
          overlay_probe.body.query_x0,
      overlay_probe.body.query_y1 -
          overlay_probe.body.query_y0,
      overlay_probe.body.drawn};
  probe_.findreplace_replace_all = UiRect{
      overlay_probe.body.replace_all_x0,
      overlay_probe.body.replace_all_y0,
      overlay_probe.body.replace_all_x1 -
          overlay_probe.body.replace_all_x0,
      overlay_probe.body.replace_all_y1 -
          overlay_probe.body.replace_all_y0,
      overlay_probe.body.drawn};
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    findreplace_status_ = error;
  }
}


// --- Scene outline minimap (129th cut B) -------
void EditorApp::set_outlinemap_follow129(bool follow) {
  outlinemap_impl_->state.follow_selection = follow;
}

bool EditorApp::outlinemap_follow129() const {
  return outlinemap_impl_->state.follow_selection;
}

void EditorApp::fit_outlinemap129() {
  outlinemap_impl_->state.fitted = false;
}

std::string EditorApp::outlinemap_describe129() const {
  const outlinemap129::Snapshot129 snap =
      outlinemap129::collect129(document_, selection_,
                                primary_selection_);
  if (!snap.ok()) return snap.error;
  return outlinemap129::describe129(
      outlinemap_impl_->state, snap);
}

void EditorApp::build_outlinemap_section129() {
  const outlinemap129::Snapshot129 snap =
      outlinemap129::collect129(document_, selection_,
                                primary_selection_);
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  outlinemap129::ViewportBox129 viewport;
  const float aspect =
      viewport_height_ > 0
          ? static_cast<float>(viewport_width_) /
                static_cast<float>(viewport_height_)
          : 1.0f;
  (void)outlinemap129::make_viewport_box129(
      camera_.target, camera_.distance, camera_.fov_y,
      aspect, &viewport);
  outlinemap129::Host129 host;
  host.pick_locate = [this](ObjectId id) {
    if (!document_.contains(id)) {
      return std::string(
          "OutlineMap129:PickTargetGoneRefused:id=") +
          id.to_string();
    }
    // Click-to-locate: select in the outline
    // (same selection set the rows highlight
    // from) and move the viewport camera target
    // onto the entity, the focus_selection path.
    select(id, false);
    camera_.target = object_world_position(id);
    const SceneObject* object = document_.find(id);
    status_message_ =
        "Outline map: " +
        (object != nullptr ? object->name : id.to_string());
    return std::string();
  };
  outlinemap129::Probe129 map_probe;
  const std::string error = outlinemap129::render129(
      &outlinemap_impl_->state, snap, viewport, theme,
      settings_impl_->settings.language.current, host,
      170.0f * last_dpi_, &map_probe);
  probe_.outlinemap_canvas = UiRect{
      map_probe.canvas_x0, map_probe.canvas_y0,
      map_probe.canvas_x1 - map_probe.canvas_x0,
      map_probe.canvas_y1 - map_probe.canvas_y0,
      map_probe.drawn};
  probe_.outlinemap_entities =
      static_cast<std::size_t>(map_probe.entities_drawn);
  probe_.outlinemap_selected_drawn =
      static_cast<std::size_t>(map_probe.selected_drawn);
  probe_.outlinemap_viewport_drawn =
      map_probe.viewport_drawn;
  probe_.outlinemap_ppm_milli = static_cast<int>(
      map_probe.pixels_per_meter * 1000.0);
  if (!error.empty() &&
      error.find("PickNoHit") == std::string::npos) {
    last_error_ = error;
    status_message_ = error;
  }
}


// --- Camera bookmarks (130th cut B) -----------
// Register whichever digit chords are missing
// and free (reset / rebind-freed / panel edit /
// palette shortcut reset / persisted load). A
// held chord is named in camerabookmark_status
// and does not undo the operation that freed
// the others.
void EditorApp::ensure_camerabookmark_chords130() {
  const camerabookmark130::ChordAudit130 audit =
      camerabookmark130::audit_chords130(
          settings_impl_->settings.shortcuts);
  if (!audit.ok()) {
    camerabookmark_status_ = audit.error;
    return;
  }
  if (audit.registered ==
      2 * camerabookmark130::kSlotCount130)
    return;
  if (audit.free_chords == 0) return;
  camerabookmark_status_ =
      camerabookmark130::ensure_chords_in_settings130(
          &settings_impl_->settings, panel_registry_);
}

void EditorApp::sync_camerabookmark_probe130() {
  probe_.camerabookmark_count =
      camerabookmark_impl_->state.bookmarks.size();
  probe_.camerabookmark_selected =
      camerabookmark_impl_->state.selected;
  probe_.camerabookmark_ini_decision =
      camerabookmark130::
          bookmark_startup_decision_name130(
              camerabookmark_impl_->startup.decision);
  probe_.camerabookmark_ini_writes =
      camerabookmark_impl_->writes;
}

// Atomic bookmarks-ini write-back (130th cut).
// Only a clean seed/load startup writes;
// disabled and refused startups return without
// touching any file, so a malformed ini stays
// byte-identical. A prepare/write failure is
// named in camerabookmark_ini_status,
// camerabookmark_status and the status bar,
// never silent; the in-memory list stands.
void EditorApp::persist_camerabookmark130(
    const char* reason) {
  CameraBookmarkImpl130& impl = *camerabookmark_impl_;
  if (!impl.startup.persistence_active()) return;
  const camerabookmark130::BookmarkSave130 save =
      camerabookmark130::prepare_save130(impl.startup,
                                         impl.state);
  if (!save.ok()) {
    camerabookmark_ini_status_ =
        save.error + ":reason=" + reason;
    camerabookmark_status_ = camerabookmark_ini_status_;
    last_error_ = camerabookmark_ini_status_;
    status_message_ = camerabookmark_ini_status_;
    sync_camerabookmark_probe130();
    return;
  }
  if (Status status =
          fs::write_text_file_atomic(save.path, save.text);
      !status.ok()) {
    camerabookmark_ini_status_ =
        "BookmarkIniWriteFailed:path=" + save.path + ":" +
        status.error().message + ":reason=" + reason;
    camerabookmark_status_ = camerabookmark_ini_status_;
    last_error_ = camerabookmark_ini_status_;
    status_message_ = camerabookmark_ini_status_;
    sync_camerabookmark_probe130();
    return;
  }
  ++impl.writes;
  camerabookmark_ini_status_ =
      "BookmarkIniWritten:path=" + save.path +
      ":bookmarks=" +
      std::to_string(impl.state.bookmarks.size()) +
      ":reason=" + reason;
  sync_camerabookmark_probe130();
}

namespace {
// Fold one bookmark operation outcome into the
// status ends; a landed mutation persists at
// once so a crash does not lose it.
std::string bookmark_outcome130(
    EditorApp& app, const std::string& status_line,
    const camerabookmark130::OpResult130& result,
    const char* reason, std::string* status_slot,
    std::string* last_error, std::string* status_message,
    const std::function<void(const char*)>& persist,
    const std::function<void()>& sync_probe) {
  (void)app;
  if (!result.ok()) {
    *status_slot = result.error;
    *last_error = result.error;
    *status_message = result.error;
    sync_probe();
    return result.error;
  }
  *status_slot = "";
  *status_message = status_line;
  persist(reason);
  sync_probe();
  return "";
}
}  // namespace

std::string EditorApp::save_camera_bookmark130(
    const std::string& name) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::save_bookmark130(
          &camerabookmark_impl_->state, name, camera_);
  return bookmark_outcome130(
      *this, "Camera bookmark saved: " + result.name,
      result, "save", &camerabookmark_status_,
      &last_error_, &status_message_,
      [this](const char* reason) {
        persist_camerabookmark130(reason);
      },
      [this]() { sync_camerabookmark_probe130(); });
}

std::string EditorApp::save_camera_bookmark_slot130(
    int slot) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::save_slot130(
          &camerabookmark_impl_->state, slot, camera_);
  return bookmark_outcome130(
      *this,
      std::string("Camera bookmark slot ") +
          std::to_string(slot) +
          (result.overwritten ? " overwritten: "
                              : " saved: ") +
          result.name,
      result, "save_slot", &camerabookmark_status_,
      &last_error_, &status_message_,
      [this](const char* reason) {
        persist_camerabookmark130(reason);
      },
      [this]() { sync_camerabookmark_probe130(); });
}

std::string EditorApp::jump_camera_bookmark130(
    const std::string& name) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::jump_bookmark130(
          &camerabookmark_impl_->state, name);
  if (result.ok()) camera_ = result.camera;
  return bookmark_outcome130(
      *this, "Camera bookmark: " + result.name, result,
      "jump", &camerabookmark_status_, &last_error_,
      &status_message_,
      [this](const char*) {
        // A jump mutates no list; nothing to write.
      },
      [this]() { sync_camerabookmark_probe130(); });
}

std::string EditorApp::jump_camera_bookmark_slot130(
    int slot) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::jump_slot130(
          &camerabookmark_impl_->state, slot);
  if (result.ok()) camera_ = result.camera;
  return bookmark_outcome130(
      *this, "Camera bookmark: " + result.name, result,
      "jump_slot", &camerabookmark_status_, &last_error_,
      &status_message_,
      [this](const char*) {},
      [this]() { sync_camerabookmark_probe130(); });
}

std::string EditorApp::rename_camera_bookmark130(
    const std::string& old_name,
    const std::string& new_name) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::rename_bookmark130(
          &camerabookmark_impl_->state, old_name, new_name);
  return bookmark_outcome130(
      *this, "Camera bookmark renamed: " + result.name,
      result, "rename", &camerabookmark_status_,
      &last_error_, &status_message_,
      [this](const char* reason) {
        persist_camerabookmark130(reason);
      },
      [this]() { sync_camerabookmark_probe130(); });
}

std::string EditorApp::remove_camera_bookmark130(
    const std::string& name) {
  const camerabookmark130::OpResult130 result =
      camerabookmark130::remove_bookmark130(
          &camerabookmark_impl_->state, name);
  return bookmark_outcome130(
      *this, "Camera bookmark deleted: " + result.name,
      result, "remove", &camerabookmark_status_,
      &last_error_, &status_message_,
      [this](const char* reason) {
        persist_camerabookmark130(reason);
      },
      [this]() { sync_camerabookmark_probe130(); });
}

std::size_t EditorApp::camera_bookmark_count130() const {
  return camerabookmark_impl_->state.bookmarks.size();
}

const std::string& EditorApp::camerabookmark_status130()
    const {
  return camerabookmark_status_;
}

const std::string&
EditorApp::camerabookmark_ini_status130() const {
  return camerabookmark_ini_status_;
}

std::string EditorApp::camerabookmark_describe130() const {
  return camerabookmark130::describe130(
             camerabookmark_impl_->state) +
         " ini_decision=" +
         camerabookmark130::
             bookmark_startup_decision_name130(
                 camerabookmark_impl_->startup.decision) +
         " ini_writes=" +
         std::to_string(camerabookmark_impl_->writes);
}

void EditorApp::build_camerabookmark_section130() {
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  camerabookmark130::Host130 host;
  host.apply_camera = [this](const Camera& camera,
                             const std::string& name) {
    const std::string error =
        camerabookmark130::validate_camera130(camera);
    if (!error.empty()) return error;
    camera_ = camera;
    status_message_ = "Camera bookmark: " + name;
    return std::string();
  };
  host.persist = [this]() {
    const std::string before = camerabookmark_ini_status_;
    persist_camerabookmark130("section");
    sync_camerabookmark_probe130();
    // persist names its own refusal in the status
    // ends; report it to the section footer too.
    if (camerabookmark_ini_status_ != before &&
        camerabookmark_ini_status_.find("Written") ==
            std::string::npos)
      return camerabookmark_ini_status_;
    return std::string();
  };
  camerabookmark130::Probe130 bookmark_probe;
  const std::string error = camerabookmark130::render130(
      &camerabookmark_impl_->state, camera_, theme,
      settings_impl_->settings.language.current, host,
      &bookmark_probe);
  probe_.camerabookmark_save = UiRect{
      bookmark_probe.save_x0, bookmark_probe.save_y0,
      bookmark_probe.save_x1 - bookmark_probe.save_x0,
      bookmark_probe.save_y1 - bookmark_probe.save_y0,
      bookmark_probe.drawn};
  probe_.camerabookmark_first = UiRect{
      bookmark_probe.first_x0, bookmark_probe.first_y0,
      bookmark_probe.first_x1 - bookmark_probe.first_x0,
      bookmark_probe.first_y1 - bookmark_probe.first_y0,
      bookmark_probe.bookmarks_drawn > 0};
  probe_.camerabookmark_drawn =
      static_cast<std::size_t>(
          bookmark_probe.bookmarks_drawn);
  sync_camerabookmark_probe130();
  if (!error.empty()) {
    camerabookmark_status_ = error;
    last_error_ = error;
    status_message_ = error;
  }
}



// --- Entity layers (135th cut B) ---------------
// Hierarchy-panel section over the 134th-cut
// data layer, live selection/edit gates, eighth
// ini sibling. See editor_layers135.h.
void EditorApp::sync_layers_probe135() {
  probe_.layers_count = layers_impl_->state.layers.size();
  probe_.layers_selected =
      layers_impl_->state.selected_layer;
  probe_.layers_ini_decision =
      layers135::layers_startup_decision_name135(
          layers_impl_->startup.decision);
  probe_.layers_ini_writes = layers_impl_->writes;
}

// Drop standing-selection entries whose layer
// is hidden, fixing the primary selection.
void EditorApp::prune_layers_selection135() {
  const std::vector<layers134::EntityRef134> refs =
      layers134::entities_from_document134(document_);
  (void)layers135::prune_hidden_layer_selection135(
      layers_impl_->state, refs, &selection_);
  if (selection_.count(primary_selection_) == 0) {
    primary_selection_ = selection_.empty()
                             ? kInvalidObjectId
                             : *selection_.rbegin();
  }
}

// Atomic layers-ini write-back (135th cut).
// Only a clean seed/load startup writes;
// disabled and refused startups return without
// touching any file, so a malformed ini stays
// byte-identical. A prepare/write failure is
// named in layers_ini_status, layers_status
// and the status bar, never silent; the
// in-memory list stands.
void EditorApp::persist_layers135(const char* reason) {
  LayersImpl135& impl = *layers_impl_;
  if (!impl.startup.persistence_active()) return;
  const layers135::LayersSave135 save =
      layers135::prepare_save135(impl.startup, impl.state);
  if (!save.ok()) {
    layers_ini_status_ =
        save.error + ":reason=" + reason;
    layers_status_ = layers_ini_status_;
    last_error_ = layers_ini_status_;
    status_message_ = layers_ini_status_;
    sync_layers_probe135();
    return;
  }
  if (Status status =
          fs::write_text_file_atomic(save.path, save.text);
      !status.ok()) {
    layers_ini_status_ =
        "LayersIniWriteFailed:path=" + save.path + ":" +
        status.error().message + ":reason=" + reason;
    layers_status_ = layers_ini_status_;
    last_error_ = layers_ini_status_;
    status_message_ = layers_ini_status_;
    sync_layers_probe135();
    return;
  }
  ++impl.writes;
  layers_ini_status_ =
      "LayersIniWritten:path=" + save.path +
      ":layers=" +
      std::to_string(impl.state.layers.size()) +
      ":assignments=" +
      std::to_string(impl.state.assignments.size()) +
      ":reason=" + reason;
  sync_layers_probe135();
}

namespace {
// Fold one layer operation outcome into the
// status ends; a landed mutation persists at
// once so a crash does not lose it.
std::string layer_outcome135(
    const std::string& status_line,
    const layers134::Op134& result, const char* reason,
    std::string* status_slot, std::string* last_error,
    std::string* status_message,
    const std::function<void(const char*)>& persist,
    const std::function<void()>& sync_probe) {
  if (!result.ok()) {
    *status_slot = result.error;
    *last_error = result.error;
    *status_message = result.error;
    sync_probe();
    return result.error;
  }
  *status_slot = "";
  *status_message = status_line;
  persist(reason);
  sync_probe();
  return "";
}
}  // namespace

std::string EditorApp::add_layer135(
    const std::string& name) {
  const layers134::Op134 result =
      layers134::add_layer134(&layers_impl_->state, name);
  return layer_outcome135(
      "Layer added: " + name, result, "add",
      &layers_status_, &last_error_, &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::rename_layer135(
    std::uint64_t layer_id, const std::string& name) {
  const layers134::Op134 result =
      layers134::rename_layer134(&layers_impl_->state,
                                 layer_id, name);
  return layer_outcome135(
      "Layer renamed: " + name, result, "rename",
      &layers_status_, &last_error_, &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::delete_layer135(
    std::uint64_t layer_id) {
  const layers134::Op134 result =
      layers134::delete_layer134(&layers_impl_->state,
                                 layer_id);
  return layer_outcome135(
      "Layer deleted, entities ungrouped: " +
          std::to_string(result.affected),
      result, "delete", &layers_status_, &last_error_,
      &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::move_layer135(
    std::uint64_t layer_id, int delta) {
  const layers134::Op134 result =
      layers134::move_layer_by134(&layers_impl_->state,
                                  layer_id, delta);
  return layer_outcome135(
      "Layer moved", result, "move", &layers_status_,
      &last_error_, &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::set_layer_visible135(
    std::uint64_t layer_id, bool visible) {
  // Hiding prunes the layer's entities out of
  // the standing selection in the same step.
  const layers134::Op134 result =
      layers134::set_layer_visible134(
          &layers_impl_->state, layer_id, visible,
          &selection_);
  if (result.ok()) prune_layers_selection135();
  return layer_outcome135(
      visible ? "Layer shown" : "Layer hidden", result,
      "visible", &layers_status_, &last_error_,
      &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::set_layer_locked135(
    std::uint64_t layer_id, bool locked) {
  const layers134::Op134 result =
      layers134::set_layer_locked134(&layers_impl_->state,
                                     layer_id, locked);
  return layer_outcome135(
      locked ? "Layer locked" : "Layer unlocked", result,
      "locked", &layers_status_, &last_error_,
      &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::select_layer135(
    std::uint64_t layer_id) {
  const layers134::Op134 result =
      layers134::select_layer134(&layers_impl_->state,
                                 layer_id);
  return layer_outcome135(
      "Layer selected", result, "select",
      &layers_status_, &last_error_, &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::assign_selection_to_layer135(
    std::uint64_t layer_id) {
  std::vector<ObjectId> ids;
  for (ObjectId entity : selection_) ids.push_back(entity);
  const layers134::Op134 result =
      layers134::assign_many134(&layers_impl_->state, ids,
                                layer_id);
  if (result.ok()) prune_layers_selection135();
  return layer_outcome135(
      "Selection assigned to layer: " +
          std::to_string(result.affected),
      result, "assign", &layers_status_, &last_error_,
      &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::string EditorApp::assign_entity_to_layer135(
    ObjectId entity, std::uint64_t layer_id) {
  const layers134::Op134 result =
      layers134::assign_entity134(&layers_impl_->state,
                                  entity, layer_id);
  if (result.ok()) prune_layers_selection135();
  return layer_outcome135(
      "Entity assigned to layer", result, "assign",
      &layers_status_, &last_error_, &status_message_,
      [this](const char* reason) {
        persist_layers135(reason);
      },
      [this]() { sync_layers_probe135(); });
}

std::size_t EditorApp::layer_count135() const {
  return layers_impl_->state.layers.size();
}

const std::string& EditorApp::layers_status135() const {
  return layers_status_;
}

const std::string& EditorApp::layers_ini_status135()
    const {
  return layers_ini_status_;
}

std::string EditorApp::layers_describe135() const {
  const std::vector<layers134::EntityRef134> refs =
      layers134::entities_from_document134(document_);
  return layers135::describe135(layers_impl_->state, refs,
                                layers_impl_->startup,
                                layers_impl_->writes);
}

void EditorApp::build_layers_section135() {
  // A hidden-layer selection cannot stand: the
  // section build re-prunes every frame (hide
  // via API/section already pruned in-step; this
  // covers load/tab-switch paths).
  prune_layers_selection135();
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  const std::vector<layers134::EntityRef134> refs =
      layers134::entities_from_document134(document_);
  std::string before;
  (void)layers134::serialize134(layers_impl_->state,
                                &before);
  layers134::Probe134 layers_probe;
  const std::string error = layers134::render134(
      &layers_impl_->state, refs, &selection_, theme,
      settings_impl_->settings.language.current,
      &layers_probe);
  // The section may have pruned the selection
  // (hide checkbox); keep the primary valid.
  if (selection_.count(primary_selection_) == 0) {
    primary_selection_ = selection_.empty()
                             ? kInvalidObjectId
                             : *selection_.rbegin();
  }
  probe_.layers_new = UiRect{
      layers_probe.new_x0, layers_probe.new_y0,
      layers_probe.new_x1 - layers_probe.new_x0,
      layers_probe.new_y1 - layers_probe.new_y0,
      layers_probe.drawn};
  probe_.layers_drawn =
      static_cast<std::size_t>(layers_probe.layers_drawn);
  sync_layers_probe135();
  // A section mutation (add / rename / delete /
  // reorder / toggle / assign / select) lands
  // on disk at once, like the API path; the
  // serialized form is the change detector, so
  // typing in the rename buffer writes nothing.
  std::string after;
  (void)layers134::serialize134(layers_impl_->state,
                                &after);
  if (after != before) persist_layers135("section");
  if (!error.empty()) {
    layers_status_ = error;
    last_error_ = error;
    status_message_ = error;
  }
}

// --- Measure tool (131st cut B) ------------------
// Section + overlay inside the Viewport panel.
// Point source: the live camera target, snapped
// to document entity world positions / grid as
// configured in the section. Viewport click
// placement is wired by the 132nd cut below.
void EditorApp::sync_measure_probe131() {
  probe_.measure_count = measure_impl_->state.items.size();
  probe_.measure_pending =
      measure_impl_->state.pending.size();
  probe_.measure_selected_id =
      measure_impl_->state.selected_id;
  probe_.measure_click_armed = measure_impl_->click.armed;
  probe_.measure_click_placed = measure_impl_->click.placed;
}

std::string EditorApp::add_measure_point131() {
  std::vector<measure131::SnapTarget131> targets;
  for (const auto& entry : document_.objects()) {
    measure131::SnapTarget131 target;
    target.pos = object_world_position(entry.first);
    target.label = entry.second.name;
    targets.push_back(target);
  }
  const measure131::OpResult131 result =
      measure131::add_pending_point131(
          &measure_impl_->state, camera_.target, targets);
  measure_status_ = result.error;
  if (!result.ok()) {
    last_error_ = result.error;
    status_message_ = result.error;
  }
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::finish_measure131() {
  const measure131::OpResult131 result =
      measure131::finish_pending131(&measure_impl_->state);
  measure_status_ = result.error;
  if (!result.ok()) {
    last_error_ = result.error;
    status_message_ = result.error;
  }
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::remove_measure131(std::uint64_t id) {
  const measure131::OpResult131 result =
      measure131::remove131(&measure_impl_->state, id);
  measure_status_ = result.error;
  if (!result.ok()) {
    last_error_ = result.error;
    status_message_ = result.error;
  }
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::select_measure131(std::uint64_t id) {
  measure_status_ =
      measure131::select131(&measure_impl_->state, id);
  if (!measure_status_.empty()) {
    last_error_ = measure_status_;
    status_message_ = measure_status_;
  }
  sync_measure_probe131();
  return measure_status_;
}

std::size_t EditorApp::measure_count131() const {
  return measure_impl_->state.items.size();
}

const std::string& EditorApp::measure_status131() const {
  return measure_status_;
}

std::string EditorApp::measure_describe131() const {
  return measure131::describe131(measure_impl_->state);
}

// --- Measure click placement (132nd cut B) -------
// Armed viewport clicks place points through
// measure132: ray from the live camera and the
// viewport rectangle, nearest entity-box /
// ground hit, 131 snap, pending list. Entity
// boxes are transform-scaled unit-cube proxies
// (document has no per-entity mesh bounds);
// hidden objects excluded, locked measurable.
namespace {
void fold_measure_click132(const std::string& error,
                           std::string* status,
                           std::string* last_error,
                           std::string* status_message) {
  *status = error;
  if (!error.empty()) {
    *last_error = error;
    *status_message = error;
  }
}
}  // namespace

std::string EditorApp::set_measure_click_armed132(bool armed) {
  const measure132::Op132 result = measure132::set_armed132(
      &measure_impl_->click, &measure_impl_->state, armed);
  fold_measure_click132(result.error, &measure_status_,
                        &last_error_, &status_message_);
  sync_measure_probe131();
  return result.error;
}

bool EditorApp::measure_click_armed132() const {
  return measure_impl_->click.armed;
}

std::string EditorApp::place_measure_click132(float screen_x,
                                              float screen_y) {
  std::vector<measure132::EntityBox132> boxes;
  std::vector<measure131::SnapTarget131> targets;
  for (const auto& entry : document_.objects()) {
    if (entry.second.hidden) continue;
    const Mat4 world = object_world_matrix(entry.first);
    const Vec3 center =
        world.transform_point(Vec3{0.0f, 0.0f, 0.0f});
    const auto column_length = [&world](int col) {
      const float cx = world.m[col * 4 + 0];
      const float cy = world.m[col * 4 + 1];
      const float cz = world.m[col * 4 + 2];
      return std::sqrt(cx * cx + cy * cy + cz * cz);
    };
    const Vec3 half{0.5f * column_length(0),
                    0.5f * column_length(1),
                    0.5f * column_length(2)};
    measure132::EntityBox132 box;
    box.min = Vec3{center.x - half.x, center.y - half.y,
                   center.z - half.z};
    box.max = Vec3{center.x + half.x, center.y + half.y,
                   center.z + half.z};
    box.label = entry.second.name;
    boxes.push_back(box);
    measure131::SnapTarget131 target;
    target.pos = center;
    target.label = entry.second.name;
    targets.push_back(target);
  }
  measure132::Rect132 rect;
  rect.x = probe_.viewport.x;
  rect.y = probe_.viewport.y;
  rect.width = probe_.viewport.width;
  rect.height = probe_.viewport.height;
  rect.valid = probe_.viewport.valid;
  const double aspect =
      static_cast<double>(std::max(viewport_width_, 1u)) /
      static_cast<double>(std::max(viewport_height_, 1u));
  measure132::PickOptions132 options;
  options.ground_y = measure132::kDefaultGroundY132;
  options.max_distance =
      static_cast<double>(camera_.far_plane);
  options.use_ground = true;
  const measure132::Op132 result = measure132::click_place132(
      &measure_impl_->click, &measure_impl_->state, camera_,
      rect, aspect, screen_x, screen_y, boxes, targets,
      options);
  fold_measure_click132(result.error, &measure_status_,
                        &last_error_, &status_message_);
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::cancel_measure_click132() {
  const measure132::Op132 result =
      measure132::cancel_or_disarm132(&measure_impl_->click,
                                      &measure_impl_->state);
  fold_measure_click132(result.error, &measure_status_,
                        &last_error_, &status_message_);
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::finish_measure_click132() {
  const measure132::Op132 result = measure132::finish_click132(
      &measure_impl_->click, &measure_impl_->state);
  fold_measure_click132(result.error, &measure_status_,
                        &last_error_, &status_message_);
  sync_measure_probe131();
  return result.error;
}

std::string EditorApp::measure_click_describe132() const {
  return measure132::describe132(measure_impl_->click,
                                 measure_impl_->state);
}

void EditorApp::build_measure_section131() {
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  measure131::Host131 host;
  host.current_point = [this]() { return camera_.target; };
  host.targets = [this]() {
    std::vector<measure131::SnapTarget131> targets;
    for (const auto& entry : document_.objects()) {
      measure131::SnapTarget131 target;
      target.pos = object_world_position(entry.first);
      target.label = entry.second.name;
      targets.push_back(target);
    }
    return targets;
  };
  measure131::Probe131 measure_probe;
  const std::string error = measure131::render131(
      &measure_impl_->state, theme,
      settings_impl_->settings.language.current, host,
      &measure_probe);
  probe_.measure_add = UiRect{
      measure_probe.add_x0, measure_probe.add_y0,
      measure_probe.add_x1 - measure_probe.add_x0,
      measure_probe.add_y1 - measure_probe.add_y0,
      measure_probe.drawn};
  probe_.measure_first = UiRect{
      measure_probe.first_x0, measure_probe.first_y0,
      measure_probe.first_x1 - measure_probe.first_x0,
      measure_probe.first_y1 - measure_probe.first_y0,
      measure_probe.items_drawn > 0};
  probe_.measure_drawn =
      static_cast<std::size_t>(measure_probe.items_drawn);
  // Click-placement row (132nd cut B group):
  // arming toggle + hint + last-hit footer under
  // the 131 section, same Viewport panel.
  measure132::Probe132 click_probe;
  const std::string click_error = measure132::render_click132(
      &measure_impl_->click, &measure_impl_->state, theme,
      settings_impl_->settings.language.current, &click_probe);
  probe_.measure_click_toggle = UiRect{
      click_probe.toggle_x0, click_probe.toggle_y0,
      click_probe.toggle_x1 - click_probe.toggle_x0,
      click_probe.toggle_y1 - click_probe.toggle_y0,
      click_probe.drawn};
  sync_measure_probe131();
  if (!error.empty()) {
    measure_status_ = error;
    last_error_ = error;
    status_message_ = error;
  } else if (!click_error.empty()) {
    measure_status_ = click_error;
    last_error_ = click_error;
    status_message_ = click_error;
  }
}

void EditorApp::draw_measure_overlay131() {
  if (!probe_.viewport.valid) {
    probe_.measure_segments = 0;
    return;
  }
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  probe_.measure_segments = measure131::draw_overlay131(
      measure_impl_->state, theme,
      [this](const Vec3& world, float* sx, float* sy) {
        return project_to_viewport(world, *sx, *sy);
      });
  // Armed click cursor ring (132nd cut B group).
  (void)measure132::draw_cursor132(
      measure_impl_->click, theme, last_input_.mouse_x,
      last_input_.mouse_y,
      probe_.viewport.contains(last_input_.mouse_x,
                               last_input_.mouse_y));
}

// Fold a palette execution outcome into the
// application ends (115th cut): the 114 setters
// already committed the settings model
// transactionally; theme / language copy /
// visibility follow it here, DPI recomputes in
// frame(), and a shortcut reset re-registers the
// Ctrl+P alias. Any refusal is named, not silent.
void EditorApp::apply_palette_outcome() {
  SettingsImpl111& impl = *settings_impl_;
  palette_status_ = cmdpalette115::ensure_alias_in_settings115(
      &impl.settings, panel_registry_);
  // 128th cut: a palette shortcut reset also
  // re-registers the H chords.
  ensure_findreplace_chords128();
  // 130th cut: and the digit chords.
  ensure_camerabookmark_chords130();
  const std::string theme_error =
      ui_.set_theme(theme108::theme_id_name(
          impl.settings.theme.current));
  if (!theme_error.empty()) {
    last_error_ = theme_error;
    status_message_ = theme_error;
    return;
  }
  impl.copy_valid = false;
  refresh_localized_copy();
  const std::string visibility_error =
      settings111::apply_visibility111(
          impl.settings, &panel_visibility_, panel_registry_);
  if (!visibility_error.empty()) {
    last_error_ = visibility_error;
    status_message_ = visibility_error;
    return;
  }
  sync_bools_from_visibility();
  if (!palette_status_.empty()) {
    last_error_ = palette_status_;
    status_message_ = palette_status_;
  }
}

void EditorApp::build_command_palette_overlay() {
  cmdpalette115::Mount115& mount = palette_impl_->mount;
  probe_.palette_open = mount.open();
  if (!mount.open()) {
    probe_.palette_rows = 0;
    probe_.palette_selected = -1;
    probe_.palette_hits = 0;
    probe_.palette_overlay = UiRect{};
    probe_.palette_search = UiRect{};
    probe_.palette_selected_row = UiRect{};
    return;
  }
  cmdpalette114::Backends114 backends;
  backends.host = this;
  backends.actions = &palette_impl_->actions;
  backends.action_context.play = actions94_.play.mode();
  backends.action_context.has_document = true;
  backends.action_context.has_selection = !selection_.empty();
  const SceneObject* primary =
      document_.find(primary_selection_);
  backends.action_context.selection_locked =
      primary != nullptr && primary->locked;
  backends.action_context.document_dirty = dirty();
  backends.settings = &settings_impl_->settings;
  backends.registry = panel_registry_;
  cmdpalette115::OverlayProbe115 overlay_probe;
  const std::string error = cmdpalette115::render_overlay115(
      &mount, settings_impl_->settings, &backends,
      &overlay_probe);
  probe_.palette_open = mount.open();
  probe_.palette_rows =
      static_cast<std::size_t>(overlay_probe.body.rows_drawn);
  probe_.palette_selected = overlay_probe.body.selected_row;
  probe_.palette_hits = mount.state.hits.size();
  probe_.palette_overlay = UiRect{
      overlay_probe.x0, overlay_probe.y0,
      overlay_probe.x1 - overlay_probe.x0,
      overlay_probe.y1 - overlay_probe.y0, true};
  probe_.palette_search = UiRect{
      overlay_probe.body.search_x0,
      overlay_probe.body.search_y0,
      overlay_probe.body.search_x1 -
          overlay_probe.body.search_x0,
      overlay_probe.body.search_y1 -
          overlay_probe.body.search_y0,
      true};
  probe_.palette_selected_row = UiRect{
      overlay_probe.body.selected_x0,
      overlay_probe.body.selected_y0,
      overlay_probe.body.selected_x1 -
          overlay_probe.body.selected_x0,
      overlay_probe.body.selected_y1 -
          overlay_probe.body.selected_y0,
      overlay_probe.body.highlighted_rows > 0};
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    palette_status_ = error;
    return;
  }
  if (!overlay_probe.clicked_command.empty()) {
    if (!mount.open()) {
      // Row click executed and closed.
      apply_palette_outcome();
      status_message_ = mount.status;
      palette_status_ = mount.status;
    } else {
      // Refused click: stays open, refusal named.
      last_error_ = mount.status;
      status_message_ = mount.status;
      palette_status_ = mount.status;
    }
  }
}

// ---- Toast notifications (120th cut B) ----------
// Level ints at the ImGui-free header boundary:
// 0 info / 1 success / 2 warning / 3 error. An
// out-of-range level refuses by name through the
// toast120 validator, queue untouched.
namespace {
toast120::Level120 toast_level120(int level) {
  return static_cast<toast120::Level120>(level);
}
// Toast copy caps (toast120): long status errors
// are truncated with an explicit marker instead
// of being refused into silence.
std::string toast_clip120(const std::string& text,
                          std::size_t cap) {
  if (text.size() <= cap) return text;
  const std::string marker = " [truncated]";
  return text.substr(0, cap - marker.size()) + marker;
}
}  // namespace

std::string EditorApp::push_toast120(
    int level, const std::string& title,
    const std::string& message,
    const std::string& dedup_key, double ttl_seconds,
    const std::string& action_id,
    const std::string& action_label) {
  toast120::PushSpec120 spec;
  spec.level = toast_level120(level);
  spec.title = title;
  spec.message = message;
  spec.dedup_key = dedup_key;
  spec.ttl_s = ttl_seconds;
  spec.action_id = action_id;
  spec.action_label = action_label;
  const toast120::PushResult120 result =
      toast120::push_toast120(&toast_impl_->queue, spec,
                              toast_clock_s_);
  if (!result.ok()) {
    toast_status_ = result.error;
    return result.error;
  }
  toast_status_ =
      toast120::describe120(toast_impl_->queue,
                            panel_registry_);
  sync_toast_probe120();
  return "";
}

void EditorApp::note_toast_event120(
    int level, const std::string& title,
    const std::string& message,
    const std::string& dedup_key, double ttl_seconds,
    const std::string& action_id,
    const std::string& action_label) {
  // Internal event path: a refusal is named in
  // toast_status_ (never last_error_, so the
  // status-error watcher cannot loop on it).
  (void)push_toast120(level, title,
                      toast_clip120(message, 512), dedup_key,
                      ttl_seconds, action_id, action_label);
}

std::string EditorApp::dismiss_toast120(std::uint64_t id) {
  const std::string error =
      toast120::dismiss120(&toast_impl_->queue, id);
  if (!error.empty()) toast_status_ = error;
  sync_toast_probe120();
  return error;
}

std::string EditorApp::clear_toasts120() {
  const std::string error =
      toast120::clear120(&toast_impl_->queue);
  if (!error.empty()) toast_status_ = error;
  sync_toast_probe120();
  return error;
}

std::string EditorApp::invoke_toast_action120(
    std::uint64_t id) {
  // Transactional dispatch (toast120): the
  // callback runs the real host action and
  // returns its named refusal; on refusal the
  // toast stays standing, on success it is
  // dismissed. Unknown action ids refuse by
  // name here, never silently no-op.
  const toast120::ActionResult120 result =
      toast120::invoke_action120(
          &toast_impl_->queue, id,
          [this](const toast120::Toast120& toast)
              -> std::string {
            if (toast.action_id == "retry_save") {
              const Status status = save_project();
              return status.ok()
                         ? std::string()
                         : status.error().message;
            }
            if (toast.action_id == "open_recent_projects")
              return set_recent_panel_visible(true);
            if (toast.action_id == "open_settings")
              return set_settings_panel_visible(true);
            if (toast.action_id == "retry_autosave123")
              return perform_autosave123();
            if (toast.action_id == "autosave_recover123")
              return resolve_recovery123(0);
            return "Toast120:UnknownActionRefused:action_id=" +
                   toast.action_id;
          });
  if (!result.ok()) {
    toast_status_ = result.error;
    status_message_ = result.error;
  } else {
    toast_status_ =
        toast120::describe120(toast_impl_->queue,
                              panel_registry_);
  }
  sync_toast_probe120();
  return result.error;
}

std::size_t EditorApp::toast_count() const {
  return toast_impl_->queue.toasts.size();
}
std::size_t EditorApp::toast_merged_total() const {
  return toast_impl_->queue.merged_total;
}
std::size_t EditorApp::toast_evicted_total() const {
  return toast_impl_->queue.evicted_total;
}
std::size_t EditorApp::toast_expired_total() const {
  return toast_impl_->queue.expired_total;
}
const std::string& EditorApp::toast_status() const {
  return toast_status_;
}

void EditorApp::sync_toast_probe120() {
  probe_.toast_count = toast_impl_->queue.toasts.size();
  probe_.toast_merged_total =
      toast_impl_->queue.merged_total;
  probe_.toast_evicted_total =
      toast_impl_->queue.evicted_total;
  probe_.toast_expired_total =
      toast_impl_->queue.expired_total;
}

// Status-bar error watcher: any last_error_
// change to a non-empty value becomes an error
// toast de-duplicated by the message itself, so
// the specific save/open failure toasts (same
// dedup key shape) merge with it instead of
// doubling, and a repeated identical error
// merges with a repeat badge instead of
// stacking. Clearing the error re-arms it.
void EditorApp::watch_status_error120() {
  if (last_error_ == last_toasted_error_) return;
  last_toasted_error_ = last_error_;
  if (last_error_.empty()) return;
  const toast120::Copy120 copy = toast120::copy120(
      settings_impl_->settings.language.current);
  note_toast_event120(
      3, copy.error, last_error_,
      "error:" + toast_clip120(last_error_, 100), 8.0, "",
      "");
}

void EditorApp::build_toast_overlay120() {
  watch_status_error120();
  const toast120::TickResult120 tick =
      toast120::tick120(&toast_impl_->queue, toast_clock_s_);
  if (!tick.ok()) {
    toast_status_ = tick.error;
    probe_.toast_rows = 0;
    probe_.toast_overlay = UiRect{};
    sync_toast_probe120();
    return;
  }
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  toast120::OverlayProbe120 overlay;
  const std::string error = toast120::render_overlay120(
      toast_impl_->queue, theme,
      settings_impl_->settings.language.current,
      toast_clock_s_, &overlay,
      24.0f * last_dpi_ + 16.0f);
  probe_.toast_rows =
      static_cast<std::size_t>(overlay.drawn);
  probe_.toast_overlay =
      overlay.drawn > 0
          ? UiRect{overlay.x0, overlay.y0,
                   overlay.x1 - overlay.x0,
                   overlay.y1 - overlay.y0, true}
          : UiRect{};
  if (!error.empty()) {
    toast_status_ = error;
    sync_toast_probe120();
    return;
  }
  if (overlay.clicked_close_id != 0)
    (void)dismiss_toast120(overlay.clicked_close_id);
  if (overlay.clicked_action_id != 0)
    (void)invoke_toast_action120(overlay.clicked_action_id);
  sync_toast_probe120();
}

// ---- Drag-and-drop file import (121st cut B) ----
// Zone rects from the frame probe: the Content
// Browser window (primary import target) before
// the viewport; absent panels report invalid
// rects and are skipped by the hover machine.
namespace {
std::vector<dragdrop121::ZoneRect121> drag_zones121(
    const UiProbe& probe) {
  std::vector<dragdrop121::ZoneRect121> zones;
  dragdrop121::ZoneRect121 content;
  content.zone = dragdrop121::Zone121::ContentBrowser;
  content.x0 = probe.content_browser.x;
  content.y0 = probe.content_browser.y;
  content.x1 = probe.content_browser.x +
               probe.content_browser.width;
  content.y1 = probe.content_browser.y +
               probe.content_browser.height;
  content.valid = probe.content_browser.valid;
  zones.push_back(content);
  dragdrop121::ZoneRect121 viewport;
  viewport.zone = dragdrop121::Zone121::Viewport;
  viewport.x0 = probe.viewport.x;
  viewport.y0 = probe.viewport.y;
  viewport.x1 = probe.viewport.x + probe.viewport.width;
  viewport.y1 = probe.viewport.y + probe.viewport.height;
  viewport.valid = probe.viewport.valid;
  zones.push_back(viewport);
  return zones;
}
}  // namespace

void EditorApp::sync_drop_probe121() {
  const dragdrop121::Hover121& hover =
      dragdrop_impl_->hover;
  probe_.drag_hovering = hover.hovering();
  probe_.drag_accept =
      hover.state ==
      dragdrop121::HoverState121::HoverAccept;
  probe_.drag_zone_rect =
      hover.zone_rect.valid
          ? UiRect{hover.zone_rect.x0, hover.zone_rect.y0,
                   hover.zone_rect.x1 - hover.zone_rect.x0,
                   hover.zone_rect.y1 - hover.zone_rect.y0,
                   true}
          : UiRect{};
  const dragdrop121::QueueSummary121 summary =
      dragdrop_impl_->queue.summary();
  probe_.drop_queued = summary.queued;
  probe_.drop_ready = summary.ready;
  probe_.drop_failed = summary.failed;
  probe_.drop_cancelled = summary.cancelled;
}

std::string EditorApp::drag_enter121(
    std::size_t file_count, float x, float y) {
  // The platform drag reports a count (kinds are
  // unknown until the drop on most platforms, so
  // the verdict is zone-only here).
  const std::string error = dragdrop121::hover_enter121(
      &dragdrop_impl_->hover, file_count, {},
      drag_zones121(probe_), x, y);
  if (!error.empty()) drop_status_ = error;
  sync_drop_probe121();
  return error;
}

std::string EditorApp::drag_over121(float x, float y) {
  const std::string error = dragdrop121::hover_over121(
      &dragdrop_impl_->hover, drag_zones121(probe_), x, y);
  if (!error.empty()) drop_status_ = error;
  sync_drop_probe121();
  return error;
}

std::string EditorApp::drag_leave121() {
  const std::string error =
      dragdrop121::hover_leave121(&dragdrop_impl_->hover);
  if (!error.empty()) drop_status_ = error;
  sync_drop_probe121();
  return error;
}

std::string EditorApp::drop_files121(
    const std::vector<std::string>& paths,
    const std::string& dest_folder) {
  // Drop path API entry: OS paths in. Each file
  // is statted and its head read for the
  // extension + magic classification; an
  // unreadable file is a named per-file refusal,
  // never a batch abort. Pack drops delegate to
  // the actions94 import55 queue and refuse by
  // name here (no validated manifest on this
  // path -- the drop layer does not parse the
  // container). The queue drains with failure
  // isolation and the outcome is a toast120
  // notification. Ready is classified+planned
  // (registered=false); real import and real OS
  // drag-and-drop are NOT_VERIFIED.
  dragdrop_impl_->queue.bind_pack_queue(
      &actions94_.import.queue());
  std::vector<dragdrop121::DropFile121> files;
  std::size_t unreadable = 0;
  std::string first_refusal;
  for (const std::string& path : paths) {
    dragdrop121::DropFile121 file;
    file.path = path;
    std::error_code ec;
    const std::uintmax_t size =
        std::filesystem::file_size(path, ec);
    if (ec) {
      ++unreadable;
      if (first_refusal.empty())
        first_refusal =
            "DragDrop121:UnreadableFileRefused:path=" + path;
      continue;
    }
    file.size_bytes = static_cast<std::uint64_t>(size);
    std::ifstream in(path, std::ios::binary);
    if (!in) {
      ++unreadable;
      if (first_refusal.empty())
        first_refusal =
            "DragDrop121:UnreadableFileRefused:path=" + path;
      continue;
    }
    file.head.resize(
        static_cast<std::size_t>(std::min<std::uint64_t>(
            file.size_bytes,
            dragdrop121::kHeadBytes121)));
    if (!file.head.empty()) {
      in.read(reinterpret_cast<char*>(file.head.data()),
              static_cast<std::streamsize>(file.head.size()));
      file.head.resize(
          static_cast<std::size_t>(in.gcount()));
    }
    files.push_back(std::move(file));
  }
  const dragdrop121::QueueSummary121 before =
      dragdrop_impl_->queue.summary();
  dragdrop121::BatchResult121 batch;
  if (!files.empty())
    batch = dragdrop121::drop_batch121(
        &dragdrop_impl_->queue, files, dest_folder);
  if (files.empty() && unreadable == 0)
    batch.error = "DragDrop121:EmptyDropRefused:files=0";
  (void)dragdrop_impl_->queue.process_all(
      dragdrop_impl_->queue.summary().queued);
  const dragdrop121::QueueSummary121 after =
      dragdrop_impl_->queue.summary();
  if (first_refusal.empty())
    first_refusal = batch.first_refusal;
  if (first_refusal.empty() && !batch.error.empty())
    first_refusal = batch.error;
  dragdrop121::DropOutcome121 outcome;
  outcome.accepted = batch.accepted;
  outcome.ready = after.ready - before.ready;
  outcome.failed = after.failed - before.failed;
  outcome.refused = batch.refused + unreadable;
  outcome.first_refusal = first_refusal;
  const toast120::PushSpec120 spec =
      dragdrop121::toast_spec121(
          outcome, settings_impl_->settings.language.current);
  note_toast_event120(
      static_cast<int>(spec.level), spec.title,
      spec.message, spec.dedup_key, spec.ttl_s, "", "");
  drop_status_ =
      dragdrop121::describe121(dragdrop_impl_->queue,
                               panel_registry_) +
      " " +
      dragdrop121::describe_hover121(dragdrop_impl_->hover);
  if (!first_refusal.empty()) {
    last_error_ = first_refusal;
    status_message_ = first_refusal;
  }
  sync_drop_probe121();
  return first_refusal;
}

bool EditorApp::drag_hovering121() const {
  return dragdrop_impl_->hover.hovering();
}
std::size_t EditorApp::drop_queued121() const {
  return dragdrop_impl_->queue.summary().queued;
}
std::size_t EditorApp::drop_ready121() const {
  return dragdrop_impl_->queue.summary().ready;
}
std::size_t EditorApp::drop_failed121() const {
  return dragdrop_impl_->queue.summary().failed;
}
const std::string& EditorApp::drop_status121() const {
  return drop_status_;
}

std::string EditorApp::drag_platform_status122() const {
  return dragdrop_impl_->adapter.describe122();
}

// Platform drag WindowEvents (122nd cut B
// group). Zone rects come from the previous
// frame's probe (the current frame has not built
// its panels yet when events drain); a first
// frame with no probe rects rejects by zone
// name through the 121 machine, never silently.
// Cocoa hover events carry parsed paths, so the
// enter knows count and kinds; Xdnd hover
// events carry neither (count 0 = unknown until
// the selection is read at drop), so they only
// surface a named platform refusal when one is
// present and the terminal FilesDropped
// synthesizes the hover enter in the adapter.
// Win32 WM_DROPFILES is drop-only and arrives
// as FilesDropped directly.
void EditorApp::handle_drag_event122(
    const WindowEvent& event) {
  const std::vector<dragdrop121::ZoneRect121> zones =
      drag_zones121(probe_);
  dragsource122::DispatchResult122 result;
  bool handled = true;
  switch (event.type) {
    case WindowEventType::DragEntered:
      // Usable paths enter even when a per-entry
      // refusal rides along in drop_error; the
      // refusal still surfaces in the status.
      if (!event.drop_paths.empty()) {
        result = dragdrop_impl_->adapter.paths_entered(
            event.drop_paths, event.mouse_x, event.mouse_y,
            &dragdrop_impl_->hover, zones);
        if (result.error.empty())
          result.error = event.drop_error;
      } else if (!event.drop_error.empty()) {
        result.error = event.drop_error;
      }
      break;
    case WindowEventType::DragOver:
      if (dragdrop_impl_->hover.hovering()) {
        result.error = dragdrop121::hover_over121(
            &dragdrop_impl_->hover, zones, event.mouse_x,
            event.mouse_y);
      }
      break;
    case WindowEventType::DragLeft:
      if (dragdrop_impl_->hover.hovering()) {
        result.error = dragdrop121::hover_leave121(
            &dragdrop_impl_->hover);
      }
      break;
    case WindowEventType::FilesDropped:
      result = dragdrop_impl_->adapter.paths_drop(
          event.drop_paths, event.mouse_x, event.mouse_y,
          event.drop_error, &dragdrop_impl_->hover, zones,
          [this](const std::vector<std::string>& paths,
                 const std::string& dest_folder) {
            return drop_files121(paths, dest_folder);
          });
      break;
    default:
      handled = false;
      break;
  }
  if (!handled) return;
  if (!result.error.empty()) {
    drop_status_ = result.error;
    last_error_ = result.error;
    status_message_ = result.error;
  }
  sync_drop_probe121();
}

void EditorApp::build_dragdrop_overlay121() {
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  dragdrop121::HoverProbe121 overlay;
  const std::string error = dragdrop121::render_hover121(
      dragdrop_impl_->hover, theme,
      settings_impl_->settings.language.current, &overlay);
  if (!error.empty()) drop_status_ = error;
  sync_drop_probe121();
}


// ---- Autosave slots + session (123rd/126th B) ----
// The session126 multi-slot manager mounted as a
// behaviour plus a transient prompt-queue overlay
// (not a registered panel; registry stays 68).
// Every tab owns a recovery slot with its own
// autosave123 scheduler and file; the frame clock
// (toast_clock_s_) ticks every slot, active from
// the live history view, inactive from its stash,
// so an inactive dirty tab autosaves on the same
// interval rules. Undecided prompts queue per
// slot and resolve transactionally. The tab set
// persists in the session ini sibling (four
// startup states) on tab-set changes and clean
// shutdown. Events announce through toast120.
namespace {
// Scene file mtime as unix seconds, -1 when the
// host cannot stat it (comparison disk_unknown).
std::int64_t scene_mtime_unix123(const std::string& path) {
  std::error_code ec;
  const std::filesystem::file_time_type written =
      std::filesystem::last_write_time(path, ec);
  if (ec) return -1;
  const std::filesystem::file_time_type now =
      std::filesystem::file_time_type::clock::now();
  const long long delta = static_cast<long long>(
      std::chrono::duration_cast<std::chrono::seconds>(
          written - now)
          .count());
  return static_cast<std::int64_t>(std::time(nullptr)) +
         static_cast<std::int64_t>(delta);
}
}  // namespace

std::string EditorApp::set_autosave_config124(
    bool enabled, int interval_seconds,
    std::size_t max_payload_bytes) {
  settings110::AutosaveSettings110 autosave;
  autosave.enabled = enabled;
  autosave.interval_seconds = interval_seconds;
  autosave.max_payload_bytes =
      static_cast<std::uint64_t>(max_payload_bytes);
  // The 124th cut's bridge commits model + a
  // scratch scheduler together; the validated
  // config then applies to the multi-slot
  // manager (same bounds, pre-validated, so the
  // manager end cannot refuse after the model
  // moved).
  autosave123::State123 scratch;
  scratch.config = autosave_impl_->manager.config;
  const std::string error =
      autosave_settings124::set_autosave_both124(
          &settings_impl_->settings, &scratch, autosave,
          panel_registry_);
  if (!error.empty()) {
    autosave_status_ = error;
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  const std::string manager_error = session126::set_config126(
      &autosave_impl_->manager, scratch.config);
  if (!manager_error.empty()) {
    autosave_status_ = manager_error;
    last_error_ = manager_error;
    status_message_ = manager_error;
    return manager_error;
  }
  autosave_status_ = session126::describe126(
      autosave_impl_->manager, panel_registry_);
  sync_autosave_probe123();
  return "";
}

std::string EditorApp::set_autosave_config123(
    bool enabled, double interval_s) {
  // 124th cut: routes through the settings model
  // (the persisted truth), keeping its payload
  // cap. The settings interval is whole seconds;
  // a fractional value refuses by name with both
  // ends untouched, never silently rounded.
  autosave123::Config123 config =
      autosave_impl_->manager.config;
  config.enabled = enabled;
  config.interval_s = interval_s;
  settings110::AutosaveSettings110 autosave;
  std::string error =
      autosave_settings124::settings_from_config124(
          config, &autosave);
  if (error.empty()) {
    autosave.max_payload_bytes =
        settings_impl_->settings.autosave
            .max_payload_bytes;
    error = set_autosave_config124(
        autosave.enabled, autosave.interval_seconds,
        static_cast<std::size_t>(
            autosave.max_payload_bytes));
    return error;
  }
  autosave_status_ = error;
  last_error_ = error;
  status_message_ = error;
  return error;
}

std::size_t EditorApp::autosave_payload_cap124() const {
  return autosave_impl_->manager.config.max_payload_bytes;
}

bool EditorApp::settings_autosave_enabled124() const {
  return settings_impl_->settings.autosave.enabled;
}

int EditorApp::settings_autosave_interval124() const {
  return settings_impl_->settings.autosave
      .interval_seconds;
}

std::size_t
EditorApp::settings_autosave_payload_cap124() const {
  return static_cast<std::size_t>(
      settings_impl_->settings.autosave
          .max_payload_bytes);
}

bool EditorApp::autosave_enabled123() const {
  return autosave_impl_->manager.config.enabled;
}

double EditorApp::autosave_interval123() const {
  return autosave_impl_->manager.config.interval_s;
}

bool EditorApp::autosave_dirty123() const {
  return autosave_impl_->manager.any_dirty();
}

bool EditorApp::recovery_prompt_active123() const {
  return autosave_impl_->manager.prompt_count() > 0;
}

std::size_t EditorApp::autosaves_written123() const {
  return autosave_impl_->manager.autosaves_written();
}

const std::string& EditorApp::autosave_status123() const {
  return autosave_status_;
}

std::size_t EditorApp::autosave_slot_count126() const {
  return autosave_impl_->manager.slots.size();
}

std::size_t EditorApp::recovery_prompt_count126() const {
  return autosave_impl_->manager.prompt_count();
}

const std::string& EditorApp::session_status126() const {
  return session_status_;
}

void EditorApp::sync_autosave_probe123() {
  const session126::Manager126& manager =
      autosave_impl_->manager;
  probe_.autosave_enabled = manager.config.enabled;
  probe_.autosave_interval_seconds =
      static_cast<int>(manager.config.interval_s);
  probe_.autosave_payload_cap_bytes =
      manager.config.max_payload_bytes;
  probe_.autosave_dirty = manager.any_dirty();
  probe_.recovery_prompt = manager.prompt_count() > 0;
  if (manager.prompt_count() == 0)
    probe_.recovery_prompt_rect = UiRect{};
  probe_.autosaves_written = manager.autosaves_written();
  probe_.autosave_write_refusals =
      manager.autosave_refusals();
  probe_.autosave_slots = manager.slots.size();
  probe_.recovery_prompts = manager.prompt_count();
  probe_.session_restored_tabs = session_restored_tabs_;
  probe_.session_restore_refusals =
      session_restore_refusals_;
}

// Ensure one tab's slot from its entry. A slot
// whose kind no longer matches the tab (a
// pristine untitled tab reused for the first
// project) is replaced: the old slot must hold
// no undecided prompt, its file is removed, and
// the new identity ensures fresh. Refusals are
// named and leave the standing slot untouched.
std::string EditorApp::ensure_slot_for_tab126(
    std::uint64_t doc_id) {
  MultidocImpl125& multidoc = *multidoc_impl_;
  session126::Manager126& manager = autosave_impl_->manager;
  const multidoc125::Entry125* entry =
      multidoc.state.find(doc_id);
  if (entry == nullptr)
    return "Session126:SlotUnknownRefused:doc=" +
           std::to_string(doc_id);
  const session126::SlotKind126 kind =
      entry->untitled ? session126::SlotKind126::Untitled
                      : session126::SlotKind126::Project;
  const std::string root =
      entry->untitled ? std::string() : entry->path;
  std::string slot_key;
  if (entry->untitled) {
    const session126::Slot126* standing =
        manager.find(doc_id);
    slot_key = standing != nullptr &&
                       standing->kind ==
                           session126::SlotKind126::Untitled
                   ? standing->slot_key
                   : session_generation_ + "-u" +
                         std::to_string(doc_id);
  }
  const session126::Slot126* standing = manager.find(doc_id);
  if (standing != nullptr && standing->kind != kind) {
    if (standing->sched.prompt.active)
      return "Session126:PromptPendingRefused:"
             "slot_identity_change doc=" +
             std::to_string(doc_id);
    const session126::RemoveResult126 removed =
        session126::remove_slot126(&manager, doc_id);
    if (!removed.ok()) return removed.error;
    if (!removed.file_path.empty() &&
        fs::file_exists(removed.file_path)) {
      if (Status status = fs::remove_file(removed.file_path);
          !status.ok())
        return "Session126:RecoveryRemoveFailed:path=" +
               removed.file_path + ":" +
               status.error().message;
    }
  }
  const std::string session_dir =
      ini_config_.enabled ? ini_config_.directory
                          : std::string();
  const session126::EnsureResult126 ensured =
      session126::ensure_slot126(&manager, doc_id, kind,
                                 entry->title, root,
                                 slot_key, session_dir);
  return ensured.error;
}

// Ensure a slot for every tab, prune slots whose
// tab is gone (close paths remove theirs first;
// this is the safety net), and optionally check
// recovery files for slots not yet checked this
// session, in tab order so the prompt queue
// follows the tab strip.
void EditorApp::sync_slots126(bool check_new) {
  MultidocImpl125& multidoc = *multidoc_impl_;
  session126::Manager126& manager = autosave_impl_->manager;
  manager.generation = session_generation_;
  for (const multidoc125::Entry125& entry :
       multidoc.state.docs) {
    const std::string error =
        ensure_slot_for_tab126(entry.id);
    if (!error.empty()) autosave_status_ = error;
  }
  std::vector<std::uint64_t> stale;
  for (const session126::Slot126& slot : manager.slots)
    if (multidoc.state.find(slot.doc_id) == nullptr)
      stale.push_back(slot.doc_id);
  for (std::uint64_t doc_id : stale)
    remove_slot_for_closed126(doc_id);
  if (check_new) {
    for (const multidoc125::Entry125& entry :
         multidoc.state.docs) {
      const session126::Slot126* slot =
          manager.find(entry.id);
      if (slot != nullptr && !slot->checked_recovery)
        check_recovery_slot126(entry.id);
    }
  }
  sync_autosave_probe123();
}

// Remove a closed tab's slot and its recovery
// file. A removal failure is named in the
// status, never silent; the tab is already
// closed, so it never blocks the caller.
void EditorApp::remove_slot_for_closed126(
    std::uint64_t doc_id) {
  session126::Manager126& manager = autosave_impl_->manager;
  if (manager.find(doc_id) == nullptr) return;
  const session126::RemoveResult126 removed =
      session126::remove_slot126(&manager, doc_id);
  if (!removed.ok()) {
    autosave_status_ = removed.error;
    last_error_ = removed.error;
    return;
  }
  if (!removed.file_path.empty() &&
      fs::file_exists(removed.file_path)) {
    if (Status status = fs::remove_file(removed.file_path);
        !status.ok()) {
      autosave_status_ =
          "Session126:RecoveryRemoveFailed:path=" +
          removed.file_path + ":" +
          status.error().message;
      last_error_ = autosave_status_;
    }
  }
  sync_autosave_probe123();
}

// Remove one slot's recovery file (manual save /
// clean transition / clean shutdown of a clean
// tab). A missing file is the normal case; a
// removal failure is named, never silent, and
// never blocks the caller. An undecided prompt
// keeps its file standing.
void EditorApp::clear_recovery_slot126(
    std::uint64_t doc_id, const char* reason) {
  session126::Slot126* slot =
      autosave_impl_->manager.find(doc_id);
  if (slot == nullptr || slot->sched.prompt.active) return;
  if (slot->file_path.empty() ||
      !fs::file_exists(slot->file_path))
    return;
  if (Status status = fs::remove_file(slot->file_path);
      !status.ok()) {
    autosave_status_ =
        "Session126:RecoveryRemoveFailed:reason=" +
        std::string(reason) + ":path=" + slot->file_path +
        ":" + status.error().message;
    last_error_ = autosave_status_;
    status_message_ = autosave_status_;
  }
}

void EditorApp::clear_recovery_file123(const char* reason) {
  clear_recovery_slot126(multidoc_impl_->state.active_id,
                         reason);
}

// Write one slot's recovery file now (scheduler
// due, the retry toast action for the active
// tab, or a forced clean-shutdown write).
// Refusals are named, counted with backoff on
// that slot, and announced as a sticky error
// toast with a retry action.
std::string EditorApp::perform_autosave_slot126(
    std::uint64_t doc_id, bool force) {
  session126::Manager126& manager = autosave_impl_->manager;
  MultidocImpl125& multidoc = *multidoc_impl_;
  const multidoc125::Entry125* entry =
      multidoc.state.find(doc_id);
  const auto refuse = [this, &manager,
                       doc_id](const std::string& refusal) {
    const std::string named = session126::note_refused126(
        &manager, doc_id, toast_clock_s_, refusal);
    autosave_status_ = named;
    last_error_ = named;
    status_message_ = named;
    const toast120::PushSpec120 spec =
        autosave123::toast_spec123(
            autosave123::ToastEvent123::WriteFailed,
            settings_impl_->settings.language.current,
            toast_clip120(named, 512));
    (void)push_toast120(
        static_cast<int>(spec.level), spec.title,
        spec.message, spec.dedup_key, spec.ttl_s,
        spec.action_id, spec.action_label);
    sync_autosave_probe123();
    return named;
  };
  if (entry == nullptr || manager.find(doc_id) == nullptr)
    return refuse(
        "Session126:SlotUnknownRefused:doc=" +
        std::to_string(doc_id));
  // Observe the tab's current sample first so
  // the write notes against the live revision
  // (a forced shutdown write may be the first
  // observation since the edit).
  sync_active_tab125();
  entry = multidoc.state.find(doc_id);
  const bool active = doc_id == multidoc.state.active_id;
  const MultidocImpl125::Stash125* stash = nullptr;
  if (!active) {
    const auto found = multidoc.stashes.find(doc_id);
    if (found == multidoc.stashes.end())
      return refuse(
          "Multidoc125:TabStashMissingRefused:id=" +
          std::to_string(doc_id));
    stash = &found->second;
  }
  const undohistory116::View116 view =
      active ? history_impl_->history.view()
             : stash->history.view();
  const autosave123::DirtySample123 sample =
      autosave123::sample_from_view123(view,
                                      entry->revision);
  const autosave123::TickResult123 tick =
      session126::tick_slot126(&manager, doc_id, sample,
                               toast_clock_s_);
  if (!tick.ok()) return refuse(tick.error);
  if (!manager.config.enabled)
    return refuse(
        "Autosave123:DisabledRefused:perform_autosave126");
  const session126::Slot126* slot = manager.find(doc_id);
  if (slot->sched.prompt.active)
    return refuse("Autosave123:PromptPendingRefused:"
                  "recovery_file_not_overwritten doc=" +
                  std::to_string(doc_id));
  if (!sample.dirty)
    return refuse(
        "Autosave123:NotDirtyRefused:perform_autosave126");
  // A manual retry before the interval still
  // writes (the 123rd cut's retry semantics);
  // only the scheduler path is interval-gated,
  // and it calls here only when due. `force`
  // (clean shutdown) shares the same write.
  (void)force;
  const EditorDocument& document =
      active ? document_ : stash->document;
  autosave123::RecoveryRecord123 record;
  if (entry->untitled) {
    record.project_name = entry->title;
    record.scene_file = "untitled";
  } else {
    const ProjectInfo& info =
        active ? project_info_ : stash->info;
    record.project_name = info.name;
    record.scene_file = info.default_scene;
  }
  record.saved_unix =
      static_cast<std::int64_t>(std::time(nullptr));
  record.cursor = static_cast<std::uint64_t>(view.cursor);
  record.saved_cursor = view.saved_cursor;
  record.save_superseded = view.save_superseded;
  record.dirty = true;
  record.payload = document_to_json(document);
  record.payload_hash = document_content_hash(document);
  slot = manager.find(doc_id);
  const session126::SlotWrite126 write =
      session126::prepare_slot_write126(
          *slot, record, manager.config.max_payload_bytes);
  if (!write.ok()) return refuse(write.error);
  if (Status status =
          fs::write_text_file_atomic(write.path, write.text);
      !status.ok())
    return refuse("Autosave123:RecoveryWriteFailed:path=" +
                  write.path + ":" +
                  status.error().message);
  const std::string noted = session126::note_written126(
      &manager, doc_id, toast_clock_s_, record.payload_hash);
  if (!noted.empty()) {
    autosave_status_ = noted;
    return noted;
  }
  autosave_status_ =
      session126::describe126(manager, panel_registry_);
  const toast120::PushSpec120 spec =
      autosave123::toast_spec123(
          autosave123::ToastEvent123::Written,
          settings_impl_->settings.language.current,
          entry->title);
  (void)push_toast120(static_cast<int>(spec.level),
                      spec.title, spec.message,
                      spec.dedup_key, spec.ttl_s,
                      spec.action_id, spec.action_label);
  sync_autosave_probe123();
  // An untitled tab's content reference just
  // became real; keep the session file truthful.
  if (entry->untitled && session_persistence_active_)
    (void)persist_session126("autosave");
  return "";
}

std::string EditorApp::perform_autosave126(
    std::uint64_t doc_id) {
  return perform_autosave_slot126(doc_id, false);
}

std::string EditorApp::perform_autosave123() {
  return perform_autosave_slot126(
      multidoc_impl_->state.active_id, false);
}

// Frame tick: observe every tab (active live,
// inactive from stash), clear a slot's recovery
// file on its clean transition, write the slots
// the scheduler says are due -- inactive dirty
// tabs included.
void EditorApp::tick_autosave123() {
  sync_active_tab125();
  sync_slots126(false);
  MultidocImpl125& multidoc = *multidoc_impl_;
  session126::Manager126& manager = autosave_impl_->manager;
  std::vector<std::uint64_t> due;
  for (const multidoc125::Entry125& entry :
       multidoc.state.docs) {
    const bool active = entry.id == multidoc.state.active_id;
    undohistory116::View116 view;
    if (active) {
      view = history_impl_->history.view();
    } else {
      const auto found = multidoc.stashes.find(entry.id);
      if (found == multidoc.stashes.end()) continue;
      view = found->second.history.view();
    }
    const autosave123::DirtySample123 sample =
        autosave123::sample_from_view123(view,
                                        entry.revision);
    const autosave123::TickResult123 tick =
        session126::tick_slot126(&manager, entry.id, sample,
                                 toast_clock_s_);
    if (!tick.ok()) {
      autosave_status_ = tick.error;
      continue;
    }
    if (tick.became_clean) {
      clear_recovery_slot126(entry.id, "clean");
      if (entry.untitled && session_persistence_active_)
        (void)persist_session126("clean");
    }
    if (tick.due) due.push_back(entry.id);
  }
  for (std::uint64_t doc_id : due)
    (void)perform_autosave_slot126(doc_id, false);
  sync_autosave_probe123();
}

// One slot's recovery check (tab opened /
// session restored): a recovery file's presence
// means the last session ended dirty for this
// tab. Parse strictly, compare against the
// saved scene, queue the prompt. A malformed
// file is a named refusal, preserved
// byte-identical, never adopted.
void EditorApp::check_recovery_slot126(
    std::uint64_t doc_id) {
  session126::Manager126& manager = autosave_impl_->manager;
  MultidocImpl125& multidoc = *multidoc_impl_;
  session126::Slot126* slot = manager.find(doc_id);
  const multidoc125::Entry125* entry =
      multidoc.state.find(doc_id);
  if (slot == nullptr || entry == nullptr) return;
  slot->checked_recovery = true;
  if (slot->sched.prompt.active ||
      slot->file_path.empty() ||
      !fs::file_exists(slot->file_path))
    return;
  const std::string file_path = slot->file_path;
  const auto refuse = [this](const std::string& refusal) {
    autosave_status_ = refusal +
                       ":recovery_file_preserved";
    last_error_ = autosave_status_;
    status_message_ = autosave_status_;
    const autosave123::Copy123 copy =
        autosave123::copy123(
            settings_impl_->settings.language.current);
    note_toast_event120(
        2, copy.title,
        toast_clip120(autosave_status_, 512),
        "autosave123.malformed", 0.0, "", "");
    sync_autosave_probe123();
  };
  auto text = fs::read_text_file(file_path);
  if (!text.ok()) {
    refuse("Autosave123:RecoveryReadFailed:path=" +
           file_path + ":" + text.error().message);
    return;
  }
  autosave123::RecoveryRecord123 record;
  const std::string parse_error =
      autosave123::parse_recovery123(
          text.value(), &record,
          manager.config.max_payload_bytes);
  if (!parse_error.empty()) {
    refuse(parse_error);
    return;
  }
  const bool active = doc_id == multidoc.state.active_id;
  std::int64_t disk_unix = -1;
  std::string disk_hash;
  if (!entry->untitled) {
    const ProjectInfo& info =
        active ? project_info_
               : multidoc.stashes[doc_id].info;
    const EditorDocument& document =
        active ? document_
               : multidoc.stashes[doc_id].document;
    disk_unix = scene_mtime_unix123(fs::join_path(
        fs::join_path(entry->path, "scenes"),
        info.default_scene));
    disk_hash = document_content_hash(document);
  }
  const autosave123::Comparison123 comparison =
      autosave123::compare_recovery123(
          autosave123::meta_of123(record), disk_unix,
          disk_hash);
  const std::string begin_error = session126::begin_prompt126(
      &manager, doc_id, record, comparison);
  if (!begin_error.empty()) {
    refuse(begin_error);
    return;
  }
  autosave_status_ =
      session126::describe126(manager, panel_registry_);
  const autosave123::Copy123 copy = autosave123::copy123(
      settings_impl_->settings.language.current);
  const toast120::PushSpec120 spec =
      autosave123::toast_spec123(
          autosave123::ToastEvent123::PromptFound,
          settings_impl_->settings.language.current,
          copy.detail_for(comparison.relation));
  (void)push_toast120(static_cast<int>(spec.level),
                      spec.title, spec.message,
                      spec.dedup_key, spec.ttl_s,
                      spec.action_id, spec.action_label);
  sync_autosave_probe123();
}

void EditorApp::check_recovery123() {
  check_recovery_slot126(multidoc_impl_->state.active_id);
}

// Internal tab switch without the prompt-modal
// guard: a recover resolution targets its own
// tab, switching to it first. The data-layer
// switch stays transactional; the stash swap is
// the 125th cut's.
std::string EditorApp::switch_tab_internal126(
    std::uint64_t doc_id) {
  MultidocImpl125& multidoc = *multidoc_impl_;
  sync_active_tab125();
  if (doc_id == multidoc.state.active_id) return "";
  if (multidoc.state.find(doc_id) == nullptr)
    return "Multidoc125:DocumentUnknownRefused:id=" +
           std::to_string(doc_id);
  if (multidoc.stashes.find(doc_id) ==
      multidoc.stashes.end())
    return "Multidoc125:TabStashMissingRefused:id=" +
           std::to_string(doc_id);
  const std::uint64_t old_active = multidoc.state.active_id;
  const multidoc125::Result125 switched =
      multidoc125::switch_document125(&multidoc.state,
                                      doc_id);
  if (!switched.ok()) return switched.error;
  if (old_active != 0) stash_tab125(old_active);
  const std::string loaded = load_tab125(doc_id);
  if (!loaded.empty()) return loaded;
  sync_slots126(false);
  sync_multidoc_probe125();
  return "";
}

// Resolve the prompt-queue head: 0 recover /
// 1 discard / 2 later. Transactional through
// the data layer: a host refusal (payload not a
// valid document, asset verification, file
// removal) keeps the prompt standing at the
// head and names itself. Recover pre-validates
// the payload against the target tab before
// switching to it, so a refusal moves nothing.
std::string EditorApp::resolve_recovery123(int action) {
  if (action < 0 || action > 2) {
    autosave_status_ =
        "Session126:IllegalPromptActionRefused:action=" +
        std::to_string(action);
    last_error_ = autosave_status_;
    status_message_ = autosave_status_;
    return autosave_status_;
  }
  session126::Manager126& manager = autosave_impl_->manager;
  MultidocImpl125& multidoc = *multidoc_impl_;
  const autosave123::PromptAction123 prompt_action =
      static_cast<autosave123::PromptAction123>(action);
  std::string resolved_title;
  const session126::ResolveResult126 result =
      session126::resolve_prompt126(
          &manager, prompt_action,
          [this, &manager, &multidoc, &resolved_title](
              std::uint64_t doc_id,
              autosave123::PromptAction123 act,
              const autosave123::RecoveryMeta123& meta)
              -> std::string {
            (void)meta;
            const multidoc125::Entry125* entry =
                multidoc.state.find(doc_id);
            if (entry != nullptr)
              resolved_title = entry->title;
            if (act == autosave123::PromptAction123::Later)
              return "";
            const session126::Slot126* slot =
                manager.find(doc_id);
            if (slot == nullptr)
              return "Session126:SlotUnknownRefused:doc=" +
                     std::to_string(doc_id);
            if (act ==
                autosave123::PromptAction123::Discard) {
              if (!slot->file_path.empty() &&
                  fs::file_exists(slot->file_path)) {
                if (Status status =
                        fs::remove_file(slot->file_path);
                    !status.ok())
                  return "Autosave123:"
                         "RecoveryRemoveFailed:path=" +
                         slot->file_path + ":" +
                         status.error().message;
              }
              return "";
            }
            // Recover: pre-validate against the
            // target tab, then switch to it and
            // re-adopt the payload as one undoable
            // timeline entry, dirty against the
            // save point.
            if (!slot->has_pending)
              return "Autosave123:NoPendingRecoveryRefused:"
                     "resolve_recovery123";
            const autosave123::RecoveryRecord123 pending =
                slot->pending;
            auto recovered =
                document_from_json(pending.payload);
            if (!recovered.ok())
              return "Autosave123:RecoveryPayloadRefused:" +
                     recovered.error().message;
            const bool active =
                doc_id == multidoc.state.active_id;
            const AssetManifest& manifest =
                active ? manifest_
                       : multidoc.stashes[doc_id].manifest;
            const std::string& root =
                active ? project_root_
                       : multidoc.stashes[doc_id].root;
            if (Status verified = verify_document_assets(
                    recovered.value(), manifest, root);
                !verified.ok())
              return "Autosave123:RecoveryPayloadRefused:" +
                     verified.error().message;
            if (!active) {
              const std::string switched =
                  switch_tab_internal126(doc_id);
              if (!switched.empty()) return switched;
            }
            const EditorDocument saved = document_;
            const EditorDocument adopted = recovered.value();
            (void)history_impl_->history
                .reset_for_new_document116(
                    "discard_all_history");
            const undohistory116::Result116 executed =
                history_impl_->history.execute(
                    "Recovered autosave",
                    pending.scene_file,
                    [this, adopted]() -> std::string {
                      document_ = adopted;
                      document_revision_ += 1;
                      return "";
                    },
                    [this, saved]() -> std::string {
                      document_ = saved;
                      document_revision_ += 1;
                      return "";
                    });
            if (!executed.ok()) return executed.error;
            selection_.clear();
            primary_selection_ = kInvalidObjectId;
            asset_scan_dirty_ = true;
            sync_active_tab125();
            return "";
          });
  if (!result.ok()) {
    autosave_status_ = result.error;
    last_error_ = result.error;
    status_message_ = result.error;
    sync_autosave_probe123();
    return result.error;
  }
  autosave_status_ =
      session126::describe126(manager, panel_registry_);
  autosave123::ToastEvent123 event =
      autosave123::ToastEvent123::Deferred;
  if (prompt_action == autosave123::PromptAction123::Recover)
    event = autosave123::ToastEvent123::Recovered;
  else if (prompt_action ==
           autosave123::PromptAction123::Discard)
    event = autosave123::ToastEvent123::Discarded;
  const toast120::PushSpec120 spec =
      autosave123::toast_spec123(
          event, settings_impl_->settings.language.current,
          resolved_title);
  (void)push_toast120(static_cast<int>(spec.level),
                      spec.title, spec.message,
                      spec.dedup_key, spec.ttl_s,
                      spec.action_id, spec.action_label);
  sync_autosave_probe123();
  sync_multidoc_probe125();
  if (session_persistence_active_)
    (void)persist_session126("resolve_recovery");
  return "";
}

// Prompt-queue card above the toast stack, under
// the close-confirmation card and the command
// palette; click requests resolve through
// resolve_recovery123.
void EditorApp::build_autosave_overlay123() {
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  session126::PromptProbe126 overlay;
  const std::string error =
      session126::render_prompt_queue126(
          autosave_impl_->manager, multidoc_impl_->state,
          theme, settings_impl_->settings.language.current,
          &overlay);
  probe_.recovery_prompt_rect =
      overlay.drawn
          ? UiRect{overlay.x0, overlay.y0,
                   overlay.x1 - overlay.x0,
                   overlay.y1 - overlay.y0, true}
          : UiRect{};
  if (!error.empty()) {
    autosave_status_ = error;
    sync_autosave_probe123();
    return;
  }
  if (overlay.clicked)
    (void)resolve_recovery123(
        static_cast<int>(overlay.clicked_action));
  sync_autosave_probe123();
}

// Build the session record from the live tab
// set: honest content references (a dirty
// untitled tab references its slot file only
// when that file actually stands) plus
// undecided-prompt overrides, so a prompt the
// user has not ruled on survives the write.
std::string EditorApp::build_session126(
    session126::Session126* out_session) {
  if (out_session == nullptr)
    return "Session126:NullTarget:build_session126";
  sync_active_tab125();
  sync_slots126(false);
  MultidocImpl125& multidoc = *multidoc_impl_;
  session126::Manager126& manager = autosave_impl_->manager;
  session126::Session126 session;
  session.generation = session_generation_;
  session.tabs = multidoc.state;
  // Counters / pending are session state, not
  // persisted truth; the format carries docs /
  // active / next_id / capacity only.
  session.tabs.pending = multidoc125::PendingClose125();
  for (const multidoc125::Entry125& entry :
       session.tabs.docs) {
    session126::SessionTabMeta126 meta;
    meta.doc_id = entry.id;
    const session126::Slot126* slot = manager.find(entry.id);
    if (!entry.untitled) {
      meta.content_ref = session126::ContentRef126::Project;
    } else {
      meta.slot_key =
          slot != nullptr ? slot->slot_key
                          : session_generation_ + "-u" +
                                std::to_string(entry.id);
      const bool file_stands =
          slot != nullptr && !slot->file_path.empty() &&
          fs::file_exists(slot->file_path);
      if (entry.dirty() && file_stands) {
        meta.content_ref =
            session126::ContentRef126::Recovery;
        meta.content_file =
            session126::untitled_filename126(meta.slot_key);
      } else {
        meta.content_ref = session126::ContentRef126::None;
      }
    }
    session.metas.push_back(meta);
  }
  std::vector<session126::PromptOverride126> overrides;
  for (const session126::Slot126& slot : manager.slots) {
    if (!slot.sched.prompt.active) continue;
    session126::PromptOverride126 override;
    override.doc_id = slot.doc_id;
    override.cursor = slot.sched.prompt.meta.cursor;
    override.saved_cursor =
        slot.sched.prompt.meta.saved_cursor;
    override.save_superseded =
        slot.sched.prompt.meta.save_superseded;
    overrides.push_back(override);
  }
  const std::string error =
      session126::apply_prompt_overrides126(&session,
                                            overrides);
  if (!error.empty()) return error;
  *out_session = std::move(session);
  return "";
}

// Write the session ini (tab-set change / clean
// shutdown / content-reference change). Only a
// clean seed/load startup writes; disabled /
// refused startups refuse by name and the file
// (if any) stays byte-identical.
std::string EditorApp::persist_session126(
    const char* reason) {
  if (!session_persistence_active_) {
    session_status_ =
        "Session126:SessionIniSaveRefused:decision=" +
        std::string(session126::
                        session_startup_decision_name126(
                            static_cast<
                                session126::
                                    SessionStartupDecision126>(
                                session_startup_decision_))) +
        ":no_silent_overwrite";
    return session_status_;
  }
  if (multidoc_impl_->state.pending.active) {
    // Mid close-confirmation the tab set is not
    // settled; the resolve path persists after.
    session_status_ =
        "Session126:SessionPendingCloseRefused:reason=" +
        std::string(reason);
    return session_status_;
  }
  session126::Session126 session;
  std::string error = build_session126(&session);
  if (!error.empty()) {
    session_status_ = error;
    return error;
  }
  session126::SessionStartup126 startup;
  startup.decision = static_cast<
      session126::SessionStartupDecision126>(
      session_startup_decision_);
  startup.path = session_ini_path_;
  const session126::SessionSave126 save =
      session126::prepare_session_save126(startup, session);
  if (!save.ok()) {
    session_status_ = save.error;
    return save.error;
  }
  if (Status status =
          fs::write_text_file_atomic(save.path, save.text);
      !status.ok()) {
    session_status_ = "SessionIniWriteFailed:path=" +
                      save.path + ":" +
                      status.error().message;
    last_error_ = session_status_;
    return session_status_;
  }
  session_status_ =
      "SessionIniWritten:reason=" + std::string(reason) +
      " path=" + save.path + " tabs=" +
      std::to_string(session.tabs.docs.size()) +
      " active=" + std::to_string(session.tabs.active_id);
  return "";
}

std::string EditorApp::persist_session126() {
  return persist_session126("host");
}

// Startup restore (LoadExisting): reopen every
// project tab, recreate untitled tabs, queue
// every slot's recovery prompt. Runs only over
// the pristine seed tab; a host that already
// opened something refuses by name and the
// session file is preserved (persistence
// disabled, never overwritten). A tab that no
// longer opens is a named counted refusal; the
// rest still restore.
void EditorApp::restore_session126(
    const session126::SessionStartup126& startup) {
  MultidocImpl125& multidoc = *multidoc_impl_;
  const bool pristine =
      multidoc.state.docs.size() == 1 &&
      multidoc.state.docs[0].untitled && !has_project_ &&
      !dirty() && history_impl_->history.total() == 0 &&
      autosave_impl_->manager.prompt_count() == 0;
  if (!pristine) {
    session_startup_decision_ = static_cast<int>(
        session126::SessionStartupDecision126::RefusedNamed);
    session_persistence_active_ = false;
    session_status_ =
        "Session126:SessionRestoreRefused:"
        "host_state_present:file_preserved:path=" +
        startup.path;
    last_error_ = session_status_;
    status_message_ = session_status_;
    return;
  }
  const session126::Session126& session = startup.session;
  std::vector<session126::RestoreItem126> plan;
  const std::string plan_error =
      session126::plan_restore126(session, &plan);
  if (!plan_error.empty()) {
    session_startup_decision_ = static_cast<int>(
        session126::SessionStartupDecision126::RefusedNamed);
    session_persistence_active_ = false;
    session_status_ = plan_error +
                      ":session_persistence_disabled"
                      ":file_preserved:path=" +
                      startup.path;
    last_error_ = session_status_;
    status_message_ = session_status_;
    return;
  }
  session_generation_ = session.generation;
  // Fresh manager for the restored tab set (the
  // seed untitled slot goes with the seed tab);
  // the live config stands.
  const autosave123::Config123 config =
      autosave_impl_->manager.config;
  autosave_impl_->manager = session126::Manager126();
  autosave_impl_->manager.config = config;
  autosave_impl_->manager.generation = session_generation_;

  multidoc125::State125 restored = session.tabs;
  restored.pending = multidoc125::PendingClose125();
  std::map<std::uint64_t, MultidocImpl125::Stash125>
      stashes;
  struct LiveTab126 {
    EditorDocument document;
    AssetManifest manifest;
    ProjectInfo info;
    std::string root;
    bool has_project = false;
    bool interrupted = false;
  };
  std::map<std::uint64_t, LiveTab126> loaded;
  std::vector<std::uint64_t> failed;
  std::string refusal_detail;
  for (const multidoc125::Entry125& entry : session.tabs.docs) {
    LiveTab126 live;
    if (entry.untitled) {
      live.document = EditorDocument::create(entry.title);
      loaded[entry.id] = std::move(live);
      continue;
    }
    auto opened = ::wf::editor::open_project(entry.path);
    if (!opened.ok()) {
      failed.push_back(entry.id);
      ++session_restore_refusals_;
      refusal_detail +=
          " Session126:RestoreTabRefused:doc=" +
          std::to_string(entry.id) + ":" +
          opened.error().message;
      continue;
    }
    live.document = std::move(opened.value().document);
    live.manifest = std::move(opened.value().manifest);
    live.info = opened.value().info;
    live.root = entry.path;
    live.has_project = true;
    live.interrupted = opened.value().interrupted_save_found;
    loaded[entry.id] = std::move(live);
  }
  restored.docs.erase(
      std::remove_if(restored.docs.begin(), restored.docs.end(),
                     [&failed](
                         const multidoc125::Entry125& e) {
                       return std::find(failed.begin(),
                                        failed.end(),
                                        e.id) != failed.end();
                     }),
      restored.docs.end());
  if (restored.docs.empty()) {
    // Nothing restored: fall back to the seed
    // untitled tab, refusals named above.
    multidoc.state = multidoc125::State125();
    (void)multidoc125::create_untitled125(&multidoc.state,
                                          "Untitled");
    multidoc.stashes.clear();
    document_ = EditorDocument::create("Untitled");
    manifest_ = AssetManifest();
    project_info_ = ProjectInfo();
    project_root_.clear();
    has_project_ = false;
    (void)history_impl_->history.reset_for_new_document116(
        "discard_all_history");
    selection_.clear();
    primary_selection_ = kInvalidObjectId;
    interrupted_save_found_ = false;
    document_revision_ += 1;
    asset_scan_dirty_ = true;
    session_restored_tabs_ = 0;
    session_status_ =
        "Session126:SessionRestoreEmpty:tabs=0" +
        refusal_detail;
    last_error_ = session_status_;
    status_message_ = session_status_;
    sync_slots126(false);
    sync_active_tab125();
    sync_multidoc_probe125();
    sync_autosave_probe123();
    return;
  }
  if (restored.find(restored.active_id) == nullptr)
    restored.active_id = restored.docs.front().id;
  // Fresh timelines over the saved scenes / fresh
  // untitled documents: entries read clean until
  // a recovery prompt is recovered (the prompt
  // override keeps the dirty truth in the
  // session file meanwhile).
  for (multidoc125::Entry125& entry : restored.docs) {
    entry.save = multidoc125::SavePointRef125();
    entry.revision = document_revision_;
  }
  for (const multidoc125::Entry125& entry : restored.docs) {
    if (entry.id == restored.active_id) continue;
    MultidocImpl125::Stash125 stash;
    LiveTab126& live = loaded[entry.id];
    stash.document = std::move(live.document);
    stash.manifest = std::move(live.manifest);
    stash.info = live.info;
    stash.root = live.root;
    stash.has_project = live.has_project;
    stash.interrupted_save_found = live.interrupted;
    stashes[entry.id] = std::move(stash);
  }
  LiveTab126& active_live = loaded[restored.active_id];
  multidoc.state = restored;
  multidoc.stashes = std::move(stashes);
  document_ = std::move(active_live.document);
  manifest_ = std::move(active_live.manifest);
  project_info_ = active_live.info;
  project_root_ = active_live.root;
  has_project_ = active_live.has_project;
  interrupted_save_found_ = active_live.interrupted;
  (void)history_impl_->history.reset_for_new_document116(
      "discard_all_history");
  selection_.clear();
  primary_selection_ = kInvalidObjectId;
  document_revision_ += 1;
  asset_scan_dirty_ = true;
  session_restored_tabs_ = restored.docs.size();
  // Slots for every restored tab (untitled keys
  // from the session metas), then recovery
  // checks in tab order queue the prompts.
  for (const multidoc125::Entry125& entry : restored.docs) {
    const session126::SessionTabMeta126* meta =
        session.meta_for(entry.id);
    const session126::SlotKind126 kind =
        entry.untitled ? session126::SlotKind126::Untitled
                       : session126::SlotKind126::Project;
    const session126::EnsureResult126 ensured =
        session126::ensure_slot126(
            &autosave_impl_->manager, entry.id, kind,
            entry.title,
            entry.untitled ? std::string() : entry.path,
            entry.untitled && meta != nullptr
                ? meta->slot_key
                : std::string(),
            ini_config_.enabled ? ini_config_.directory
                                : std::string());
    if (!ensured.ok()) {
      ++session_restore_refusals_;
      refusal_detail += " " + ensured.error;
    }
  }
  sync_active_tab125();
  for (const multidoc125::Entry125& entry : restored.docs)
    check_recovery_slot126(entry.id);
  // Dirty tabs whose edits have no recovery
  // prompt standing are named not recovered,
  // never silently dropped.
  for (const session126::RestoreItem126& item : plan) {
    if (!item.dirty) continue;
    if (restored.find(item.doc_id) == nullptr) continue;
    const session126::Slot126* slot =
        autosave_impl_->manager.find(item.doc_id);
    if (slot != nullptr && slot->sched.prompt.active)
      continue;
    ++session_restore_refusals_;
    refusal_detail +=
        " Session126:DirtyContentNotRecovered:doc=" +
        std::to_string(item.doc_id) + " kind=" +
        session126::restore_kind_name126(item.kind);
  }
  const session126::Copy126 copy = session126::copy126(
      settings_impl_->settings.language.current);
  session_status_ =
      "Session126:SessionRestored:tabs=" +
      std::to_string(session_restored_tabs_) + " active=" +
      std::to_string(restored.active_id) + " prompts=" +
      std::to_string(autosave_impl_->manager.prompt_count()) +
      " refusals=" +
      std::to_string(session_restore_refusals_) +
      refusal_detail;
  status_message_ = copy.session_restored + " (" +
                    std::to_string(session_restored_tabs_) +
                    ")";
  if (session_restore_refusals_ > 0)
    last_error_ = session_status_;
  note_toast_event120(
      session_restore_refusals_ > 0 ? 2 : 1,
      copy.session_restored,
      copy.prompts_pending + ": " +
          std::to_string(
              autosave_impl_->manager.prompt_count()),
      "session126.restored", 6.0, "", "");
  multidoc_status_ = multidoc125::describe125(
      multidoc.state, panel_registry_);
  sync_multidoc_probe125();
  sync_autosave_probe123();
}


// ---- Multi-document tabs (125th cut B group) ----
// Chrome + modal confirmation overlay, not a
// registered panel (registry stays 68). Each
// inactive tab stashes its document / manifest /
// project / 116 timeline / selection; the active
// tab lives in the EditorApp members. Since the
// 126th cut every tab owns an autosave slot
// (inactive dirty tabs included) and tab-set
// changes persist the session ini; an undecided
// recovery prompt queue is modal for switch /
// open / close, exactly as the single prompt
// was.
namespace {
std::string recovery_prompt_refusal125() {
  return "Multidoc125:RecoveryPromptPendingRefused:"
         "resolve_recovery_first";
}
}  // namespace

void EditorApp::sync_active_tab125() {
  MultidocImpl125& impl = *multidoc_impl_;
  const std::uint64_t active = impl.state.active_id;
  if (active == 0) return;
  const undohistory116::View116 view =
      history_impl_->history.view();
  multidoc125::SavePointRef125 save;
  save.cursor = view.cursor;
  save.saved_cursor = view.saved_cursor;
  save.save_valid = view.save_valid;
  save.save_superseded = view.save_superseded;
  const multidoc125::Result125 synced =
      multidoc125::sync_save_point125(
          &impl.state, active, save, document_revision_);
  if (!synced.ok()) multidoc_status_ = synced.error;
}

void EditorApp::sync_multidoc_probe125() {
  const multidoc125::State125& state = multidoc_impl_->state;
  probe_.multidoc_count = state.docs.size();
  probe_.multidoc_dirty = state.dirty_count();
  probe_.multidoc_active_id = state.active_id;
  probe_.close_confirm = state.pending.active;
  if (!state.pending.active)
    probe_.close_confirm_rect = UiRect{};
}

void EditorApp::stash_tab125(std::uint64_t id) {
  MultidocImpl125& impl = *multidoc_impl_;
  MultidocImpl125::Stash125 stash;
  stash.document = document_;
  stash.manifest = manifest_;
  stash.info = project_info_;
  stash.root = project_root_;
  stash.has_project = has_project_;
  stash.history = std::move(history_impl_->history);
  stash.selection = selection_;
  stash.primary = primary_selection_;
  stash.interrupted_save_found = interrupted_save_found_;
  impl.stashes[id] = std::move(stash);
}

std::string EditorApp::load_tab125(std::uint64_t id) {
  MultidocImpl125& impl = *multidoc_impl_;
  const auto found = impl.stashes.find(id);
  if (found == impl.stashes.end())
    return "Multidoc125:TabStashMissingRefused:id=" +
           std::to_string(id);
  MultidocImpl125::Stash125 stash = std::move(found->second);
  impl.stashes.erase(found);
  document_ = std::move(stash.document);
  manifest_ = std::move(stash.manifest);
  project_info_ = std::move(stash.info);
  project_root_ = std::move(stash.root);
  has_project_ = stash.has_project;
  history_impl_->history = std::move(stash.history);
  selection_ = std::move(stash.selection);
  primary_selection_ = stash.primary;
  interrupted_save_found_ = stash.interrupted_save_found;
  document_revision_ += 1;
  asset_scan_dirty_ = true;
  sync_active_tab125();
  return "";
}

void EditorApp::retrack_autosave125() {
  // 126th cut: slots are per tab and stand
  // across switches; retracking only ensures
  // slots for the current tab set and checks
  // recovery files for slots not yet checked
  // this session (a newly opened project / new
  // untitled tab), never re-prompting a slot
  // this session already wrote or decided on.
  sync_slots126(true);
}

std::string EditorApp::ensure_untitled_tab125() {
  MultidocImpl125& impl = *multidoc_impl_;
  if (!impl.state.docs.empty()) return "";
  const multidoc125::Result125 created =
      multidoc125::create_untitled125(&impl.state,
                                      "Untitled");
  if (!created.ok()) return created.error;
  document_ = EditorDocument::create("Untitled");
  manifest_ = AssetManifest();
  project_info_ = ProjectInfo();
  project_root_.clear();
  has_project_ = false;
  (void)history_impl_->history.reset_for_new_document116(
      "discard_all_history");
  selection_.clear();
  primary_selection_ = kInvalidObjectId;
  interrupted_save_found_ = false;
  document_revision_ += 1;
  asset_scan_dirty_ = true;
  sync_active_tab125();
  retrack_autosave125();
  return "";
}

std::string EditorApp::switch_document125(
    std::uint64_t id) {
  MultidocImpl125& impl = *multidoc_impl_;
  sync_active_tab125();
  if (id == impl.state.active_id) {
    sync_multidoc_probe125();
    return "";
  }
  if (autosave_impl_->manager.prompt_count() > 0) {
    multidoc_status_ = recovery_prompt_refusal125();
    return multidoc_status_;
  }
  if (impl.state.find(id) != nullptr &&
      impl.stashes.find(id) == impl.stashes.end()) {
    multidoc_status_ =
        "Multidoc125:TabStashMissingRefused:id=" +
        std::to_string(id);
    return multidoc_status_;
  }
  const std::uint64_t old_active = impl.state.active_id;
  const multidoc125::Result125 switched =
      multidoc125::switch_document125(&impl.state, id);
  if (!switched.ok()) {
    multidoc_status_ = switched.error;
    sync_multidoc_probe125();
    return switched.error;
  }
  if (old_active != 0) stash_tab125(old_active);
  const std::string loaded = load_tab125(id);
  if (!loaded.empty()) {
    // Stash invariant broken after the data switch:
    // name it and keep the old document live by
    // reloading its stash under the new active id
    // is wrong, so surface the refusal standing.
    multidoc_status_ = loaded;
    last_error_ = loaded;
    sync_multidoc_probe125();
    return loaded;
  }
  retrack_autosave125();
  if (session_persistence_active_)
    (void)persist_session126("switch");
  const multidoc125::Entry125* entry = impl.state.find(id);
  status_message_ =
      "Switched to '" +
      multidoc125::display_title125(impl.state, id) + "'";
  (void)entry;
  last_error_.clear();
  multidoc_status_ = multidoc125::describe125(
      impl.state, panel_registry_);
  sync_multidoc_probe125();
  return "";
}

std::string EditorApp::open_document125(
    const std::string& project_root) {
  if (project_root.empty()) {
    multidoc_status_ =
        "Multidoc125:PathEmptyRefused:open_document125";
    return multidoc_status_;
  }
  MultidocImpl125& impl = *multidoc_impl_;
  const std::string norm =
      multidoc125::normalize_path125(project_root);
  for (const multidoc125::Entry125& entry :
       impl.state.docs) {
    if (entry.path.empty() ||
        multidoc125::normalize_path125(entry.path) !=
            norm)
      continue;
    if (entry.id == impl.state.active_id) {
      sync_multidoc_probe125();
      return "";
    }
    return switch_document125(entry.id);
  }
  const Status opened = open_project(project_root);
  return opened.ok() ? std::string()
                     : opened.error().message;
}

std::string EditorApp::new_document125(
    const std::string& title) {
  MultidocImpl125& impl = *multidoc_impl_;
  sync_active_tab125();
  if (autosave_impl_->manager.prompt_count() > 0) {
    multidoc_status_ = recovery_prompt_refusal125();
    return multidoc_status_;
  }
  const std::uint64_t old_active = impl.state.active_id;
  const std::string resolved =
      title.empty() ? std::string("Untitled") : title;
  const multidoc125::Result125 created =
      multidoc125::create_untitled125(&impl.state,
                                      resolved);
  if (!created.ok()) {
    multidoc_status_ = created.error;
    sync_multidoc_probe125();
    return created.error;
  }
  if (old_active != 0) stash_tab125(old_active);
  document_ = EditorDocument::create(resolved);
  manifest_ = AssetManifest();
  project_info_ = ProjectInfo();
  project_root_.clear();
  has_project_ = false;
  (void)history_impl_->history.reset_for_new_document116(
      "discard_all_history");
  selection_.clear();
  primary_selection_ = kInvalidObjectId;
  interrupted_save_found_ = false;
  document_revision_ += 1;
  asset_scan_dirty_ = true;
  sync_active_tab125();
  retrack_autosave125();
  if (session_persistence_active_)
    (void)persist_session126("new_document");
  status_message_ = "New document '" + resolved + "'";
  last_error_.clear();
  multidoc_status_ = multidoc125::describe125(
      impl.state, panel_registry_);
  sync_multidoc_probe125();
  return "";
}

std::string EditorApp::request_close125(std::uint64_t id) {
  MultidocImpl125& impl = *multidoc_impl_;
  sync_active_tab125();
  if (autosave_impl_->manager.prompt_count() > 0) {
    multidoc_status_ = recovery_prompt_refusal125();
    return multidoc_status_;
  }
  const bool was_active = id == impl.state.active_id;
  const multidoc125::Result125 result =
      multidoc125::request_close125(&impl.state, id);
  if (!result.ok()) {
    multidoc_status_ = result.error;
    sync_multidoc_probe125();
    return result.error;
  }
  if (result.needs_confirm) {
    multidoc_status_ = multidoc125::describe125(
        impl.state, panel_registry_);
    sync_multidoc_probe125();
    return "";
  }
  impl.stashes.erase(id);
  remove_slot_for_closed126(id);
  if (was_active) {
    if (impl.state.docs.empty()) {
      const std::string ensured = ensure_untitled_tab125();
      if (!ensured.empty()) {
        multidoc_status_ = ensured;
        return ensured;
      }
    } else {
      const std::string loaded =
          load_tab125(impl.state.active_id);
      if (!loaded.empty()) {
        multidoc_status_ = loaded;
        last_error_ = loaded;
        sync_multidoc_probe125();
        return loaded;
      }
      retrack_autosave125();
    }
  }
  status_message_ = "Closed document";
  multidoc_status_ = multidoc125::describe125(
      impl.state, panel_registry_);
  sync_multidoc_probe125();
  if (session_persistence_active_)
    (void)persist_session126("close");
  return "";
}

std::string EditorApp::resolve_close125(int action) {
  MultidocImpl125& impl = *multidoc_impl_;
  if (action < 0 || action > 2) {
    multidoc_status_ =
        "Multidoc125:CloseActionInvalidRefused:action=" +
        std::to_string(action);
    return multidoc_status_;
  }
  if (autosave_impl_->manager.prompt_count() > 0) {
    multidoc_status_ = recovery_prompt_refusal125();
    return multidoc_status_;
  }
  const std::uint64_t pending_id = impl.state.pending.doc_id;
  const bool was_active =
      impl.state.pending.active &&
      pending_id == impl.state.active_id;
  const multidoc125::CloseAction125 close_action =
      static_cast<multidoc125::CloseAction125>(action);
  const multidoc125::Result125 result =
      multidoc125::resolve_close125(
          &impl.state, close_action,
          [this, &impl](const multidoc125::Entry125& entry)
              -> std::string {
            if (entry.id == impl.state.active_id) {
              if (!has_project_)
                return "Multidoc125:"
                       "SaveUntitledRefused:doc=" +
                       std::to_string(entry.id) +
                       ":save_as_not_wired";
              const Status saved = save_project();
              return saved.ok()
                         ? std::string()
                         : saved.error().message;
            }
            const auto found = impl.stashes.find(entry.id);
            if (found == impl.stashes.end())
              return "Multidoc125:"
                     "TabStashMissingRefused:id=" +
                     std::to_string(entry.id);
            if (!found->second.has_project)
              return "Multidoc125:"
                     "SaveUntitledRefused:doc=" +
                     std::to_string(entry.id) +
                     ":save_as_not_wired";
            const Status saved = ::wf::editor::save_project(
                found->second.root, found->second.info,
                found->second.manifest,
                found->second.document);
            return saved.ok() ? std::string()
                              : saved.error().message;
          });
  if (!result.ok()) {
    multidoc_status_ = result.error;
    sync_multidoc_probe125();
    return result.error;
  }
  if (result.closed) {
    impl.stashes.erase(pending_id);
    remove_slot_for_closed126(pending_id);
    if (was_active) {
      if (impl.state.docs.empty()) {
        const std::string ensured =
            ensure_untitled_tab125();
        if (!ensured.empty()) {
          multidoc_status_ = ensured;
          return ensured;
        }
      } else {
        const std::string loaded =
            load_tab125(impl.state.active_id);
        if (!loaded.empty()) {
          multidoc_status_ = loaded;
          last_error_ = loaded;
          sync_multidoc_probe125();
          return loaded;
        }
        retrack_autosave125();
      }
    }
    status_message_ = "Closed document";
  }
  multidoc_status_ = multidoc125::describe125(
      impl.state, panel_registry_);
  sync_multidoc_probe125();
  if (result.closed && session_persistence_active_)
    (void)persist_session126("close");
  return "";
}

std::size_t EditorApp::multidoc_count125() const {
  return multidoc_impl_->state.docs.size();
}
std::size_t EditorApp::multidoc_dirty_count125() const {
  return multidoc_impl_->state.dirty_count();
}
std::uint64_t EditorApp::multidoc_active_id125() const {
  return multidoc_impl_->state.active_id;
}
bool EditorApp::close_confirm_active125() const {
  return multidoc_impl_->state.pending.active;
}
const std::string& EditorApp::multidoc_status125() const {
  return multidoc_status_;
}

void EditorApp::build_tab_bar125() {
  sync_active_tab125();
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  multidoc125::TabBarProbe125 bar;
  const std::string error = multidoc125::render_tab_bar125(
      multidoc_impl_->state, theme,
      settings_impl_->settings.language.current,
      ImGui::GetFrameHeight(), &bar);
  probe_.tab_bar =
      bar.drawn ? UiRect{bar.x0, bar.y0, bar.x1 - bar.x0,
                         bar.y1 - bar.y0, true}
                : UiRect{};
  probe_.multidoc_tabs_drawn = bar.tabs.size();
  if (!error.empty()) {
    multidoc_status_ = error;
    sync_multidoc_probe125();
    return;
  }
  if (bar.clicked_close_id != 0)
    (void)request_close125(bar.clicked_close_id);
  else if (bar.clicked_tab_id != 0)
    (void)switch_document125(bar.clicked_tab_id);
  sync_multidoc_probe125();
}

void EditorApp::build_close_confirm125() {
  theme108::Theme theme = theme108::dark_theme();
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    (void)theme108::current_theme(theme_state, &theme);
  }
  multidoc125::ConfirmProbe125 confirm;
  const std::string error =
      multidoc125::render_close_confirm125(
          multidoc_impl_->state, theme,
          settings_impl_->settings.language.current,
          &confirm);
  probe_.close_confirm_rect =
      confirm.drawn
          ? UiRect{confirm.x0, confirm.y0,
                   confirm.x1 - confirm.x0,
                   confirm.y1 - confirm.y0, true}
          : UiRect{};
  if (!error.empty()) {
    multidoc_status_ = error;
    sync_multidoc_probe125();
    return;
  }
  if (confirm.clicked)
    (void)resolve_close125(
        static_cast<int>(confirm.clicked_action));
  sync_multidoc_probe125();
}

Status EditorApp::init(rhi::Device& device, rhi::Format color_format) {
  color_format_ = color_format;
  // Theme persistence (109th cut B group): decide
  // before ui_.init() so the restored theme is the
  // one init applies. Same opt-in host config and
  // directory as the layout ini; the theme file is
  // the versioned sibling
  // shuttleforge_editor_theme.v1.ini. An illegal
  // persisted value is a named refusal (surfaced
  // after the layout decision below): the editor
  // runs on the dark default, the file is
  // preserved, and shutdown writes nothing for it.
  // A read error on an existing file is likewise a
  // refusal, never a seed-overwrite.
  {
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const theme109::ThemeIniPath109 path =
          theme109::theme_ini_path(ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "ThemeIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":theme_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    theme109::ThemeStartup109 startup =
        theme109::decide_theme_startup(
            ini_config_.enabled, ini_config_.directory,
            existing);
    if (!read_refusal.empty()) {
      startup.decision =
          theme109::ThemeStartupDecision109::RefusedNamed;
      startup.status = read_refusal;
      startup.state = theme108::ThemeState{};
    }
    theme_status_ = startup.status;
    theme_ini_path_ = startup.path;
    theme_startup_decision_ =
        static_cast<int>(startup.decision);
    theme_persistence_active_ =
        startup.persistence_active();
    // Only a persistence startup installs its state:
    // with persistence disabled, a theme the host
    // set programmatically before init stands.
    if (ini_config_.enabled) {
      if (const std::string error = ui_.restore_theme(
              theme108::theme_id_name(
                  startup.state.current),
              startup.state.switch_count);
          !error.empty()) {
        // Only corrupted internal state can land
        // here (the startup state is already
        // validated); name it and disable
        // persistence rather than silently running
        // an unrecorded theme.
        theme_status_ = error +
                        ":theme_persistence_disabled";
        theme_persistence_active_ = false;
        theme_startup_decision_ = static_cast<int>(
            theme109::ThemeStartupDecision109::
                RefusedNamed);
      }
    }
  }
  // Settings persistence (111th cut B group):
  // decide before ui_.init() alongside the theme
  // decision. Same opt-in host config/directory;
  // the file is the fourth versioned sibling
  // shuttleforge_editor_settings.v1.ini, parsed
  // against the 67-panel app registry. On a clean
  // load the unified model wins (its theme
  // overrides the theme ini, its visibility is
  // applied after the layout decision below); on
  // seed/disabled/refused the running defaults
  // stand and the theme syncs from UiContext. A
  // malformed file is a named refusal, preserved
  // byte-identical, never seeded over.
  {
    SettingsImpl111& impl = *settings_impl_;
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const settings110::SettingsIniPath110 path =
          settings110::settings_ini_path110(
              ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "SettingsIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":settings_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    impl.startup = settings110::decide_settings_startup110(
        ini_config_.enabled, ini_config_.directory, existing,
        panel_registry_);
    if (!read_refusal.empty()) {
      impl.startup.decision = settings110::
          SettingsStartupDecision110::RefusedNamed;
      impl.startup.status = read_refusal;
      impl.startup.settings =
          settings111::default_app_settings111();
    }
    impl.status = impl.startup.status;
    if (impl.startup.decision ==
        settings110::SettingsStartupDecision110::LoadExisting) {
      impl.settings = impl.startup.settings;
      if (const std::string error = ui_.restore_theme(
              theme108::theme_id_name(
                  impl.settings.theme.current),
              impl.settings.theme.switch_count);
          !error.empty()) {
        impl.status = error +
                      ":settings_persistence_disabled";
        impl.startup.decision = settings110::
            SettingsStartupDecision110::RefusedNamed;
      }
    } else {
      // Seed/disabled/refused: the model starts at
      // defaults with the theme UiContext holds
      // (host preset or theme-ini restore).
      theme108::ThemeState theme_state;
      if (theme109::make_state(ui_.theme_name(),
                               ui_.theme_switch_count(),
                               &theme_state)
              .empty()) {
        impl.settings.theme = theme_state;
      }
    }
    impl.copy_valid = false;
    refresh_localized_copy();
    // Autosave config (124th cut): the settings
    // model is the persisted truth, so the live
    // scheduler takes its config here -- the
    // loaded value on LoadExisting, the running
    // model (defaults or a pre-init programmatic
    // set, which routes through the model) on
    // seed/disabled/refused. A refusal can only
    // mean corrupted state; name it and disable
    // settings persistence rather than running an
    // unrecorded config.
    std::string autosave_apply_error;
    {
      autosave123::State123 scratch;
      scratch.config = autosave_impl_->manager.config;
      autosave_apply_error =
          autosave_settings124::apply_settings_autosave124(
              impl.settings, &scratch);
      if (autosave_apply_error.empty())
        autosave_apply_error = session126::set_config126(
            &autosave_impl_->manager, scratch.config);
    }
    if (const std::string& error = autosave_apply_error;
        !error.empty()) {
      impl.status = error +
                    ":settings_persistence_disabled";
      autosave_status_ = error;
      if (impl.startup.persistence_active())
        impl.startup.decision = settings110::
            SettingsStartupDecision110::RefusedNamed;
    }
    sync_autosave_probe123();
  }
  // Recent-list persistence (119th cut B group):
  // decide alongside the theme/settings decisions.
  // Same opt-in host config/directory; the file is
  // the fifth versioned sibling
  // shuttleforge_editor_recent.v1.ini. On a clean
  // load the restored list wins, with any entries
  // recorded before init (a project opened first)
  // merged over it transactionally and written
  // back at once; on seed the session list stands
  // and is written if it already holds entries.
  // A malformed file is a named refusal (surfaced
  // after the layout decision below): the session
  // list stands, the file is preserved
  // byte-identical, and no write ever lands on
  // it. A read error on an existing file is
  // likewise a refusal, never a seed-overwrite.
  {
    RecentImpl118& impl = *recent_impl_;
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const recent119::RecentIniPath119 path =
          recent119::recent_ini_path119(
              ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "RecentIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":recent_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    impl.startup = recent119::decide_recent_startup119(
        ini_config_.enabled, ini_config_.directory,
        existing);
    if (!read_refusal.empty()) {
      impl.startup.decision =
          recent119::RecentStartupDecision119::RefusedNamed;
      impl.startup.status = read_refusal;
      impl.startup.list = recent118::RecentList118();
    }
    impl.ini_status = impl.startup.status;
    if (impl.startup.persistence_active()) {
      const recent118::RecentList118 session = impl.list;
      impl.list = impl.startup.list;
      if (!session.entries.empty()) {
        const recent119::MergeResult119 merged =
            recent119::merge_recent119(&impl.list, session);
        if (!merged.ok()) {
          // Restored list kept; the session entries
          // that could not fold in are named, never
          // silently dropped.
          impl.ini_status =
              merged.error +
              ":session_merge_refused:restored_list_kept";
          impl.status = impl.ini_status;
        } else {
          persist_recent119("startup_merge");
        }
      }
    }
    sync_recent_probe119();
  }
  // Session persistence (126th cut B group):
  // decide alongside the theme/settings/recent
  // decisions. Same opt-in host config/directory;
  // the file is the sixth versioned sibling
  // shuttleforge_editor_session.v1.ini. On a clean
  // load the tab set restores (projects reopen,
  // untitled tabs recreate, every slot's recovery
  // prompt queues); on seed the running tab set
  // stands and writes on change / shutdown. A
  // malformed file is a named refusal (surfaced
  // after the layout decision below): the seed
  // tab stands, the file is preserved
  // byte-identical, and no write ever lands on
  // it. A read error is likewise a refusal, never
  // a seed-overwrite.
  {
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const session126::SessionIniPath126 path =
          session126::session_ini_path126(
              ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "SessionIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":session_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    session126::SessionStartup126 startup =
        session126::decide_session_startup126(
            ini_config_.enabled, ini_config_.directory,
            existing);
    if (!read_refusal.empty()) {
      startup.decision = session126::
          SessionStartupDecision126::RefusedNamed;
      startup.status = read_refusal;
      startup.has_session = false;
    }
    session_startup_decision_ =
        static_cast<int>(startup.decision);
    session_ini_path_ = startup.path;
    session_persistence_active_ =
        startup.persistence_active();
    session_status_ = startup.status;
    if (startup.decision ==
        session126::SessionStartupDecision126::LoadExisting) {
      restore_session126(startup);
    } else {
      // Seed/disabled/refused: slots gain their
      // session-directory paths and any unchecked
      // slot (a project opened before init) gets
      // its recovery check.
      sync_slots126(true);
    }
    sync_autosave_probe123();
    sync_multidoc_probe125();
  }
  // Camera-bookmark persistence (130th cut B
  // group): decide alongside the theme/settings/
  // recent/session decisions. Same opt-in host
  // config/directory; the file is the seventh
  // versioned sibling
  // shuttleforge_editor_camerabookmarks.v1.ini.
  // On a clean load the restored list wins, with
  // any bookmarks saved before init merged over
  // it transactionally and written back at once;
  // on seed the session list stands. A malformed
  // file is a named refusal (surfaced after the
  // layout decision below): the session list
  // stands, the file is preserved byte-identical,
  // and no write ever lands on it. A read error
  // on an existing file is likewise a refusal,
  // never a seed-overwrite.
  {
    CameraBookmarkImpl130& impl = *camerabookmark_impl_;
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const camerabookmark130::BookmarkIniPath130 path =
          camerabookmark130::bookmark_ini_path130(
              ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "BookmarkIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":bookmark_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    impl.startup =
        camerabookmark130::decide_bookmark_startup130(
            ini_config_.enabled, ini_config_.directory,
            existing);
    if (!read_refusal.empty()) {
      impl.startup.decision = camerabookmark130::
          BookmarkStartupDecision130::RefusedNamed;
      impl.startup.status = read_refusal;
      impl.startup.state =
          camerabookmark130::State130();
    }
    camerabookmark_ini_status_ = impl.startup.status;
    if (impl.startup.persistence_active()) {
      const camerabookmark130::State130 session =
          impl.state;
      const std::uint64_t saves = session.saves;
      const std::uint64_t jumps = session.jumps;
      impl.state = impl.startup.state;
      impl.state.saves = saves;
      impl.state.jumps = jumps;
      if (!session.bookmarks.empty()) {
        const std::string merged =
            camerabookmark130::merge_bookmarks130(
                &impl.state, session);
        if (!merged.empty()) {
          // Restored list kept; the session entries
          // that could not fold in are named, never
          // silently dropped.
          camerabookmark_ini_status_ =
              merged +
              ":session_merge_refused:restored_list_kept";
          camerabookmark_status_ =
              camerabookmark_ini_status_;
        } else {
          persist_camerabookmark130("startup_merge");
        }
      }
    }
    sync_camerabookmark_probe130();
  }
  // Entity-layers persistence (135th cut B
  // group): decide alongside the theme/settings/
  // recent/session/bookmark decisions. Same
  // opt-in host config/directory; the file is
  // the eighth versioned sibling
  // shuttleforge_editor_layers.v1.ini. On a
  // clean load the restored list wins, with any
  // layers made before init merged over it
  // transactionally and written back at once;
  // on seed the session list stands. A
  // malformed file is a named refusal (surfaced
  // after the layout decision below): the
  // session list stands, the file is preserved
  // byte-identical, and no write ever lands on
  // it. A read error on an existing file is
  // likewise a refusal, never a seed-overwrite.
  // Assignments are never auto-pruned against
  // the current document (they may belong to
  // another tab); a hidden-layer standing
  // selection is pruned.
  {
    LayersImpl135& impl = *layers_impl_;
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const layers135::LayersIniPath135 path =
          layers135::layers_ini_path135(
              ini_config_.directory);
      if (path.ok() && fs::file_exists(path.path)) {
        auto text = fs::read_text_file(path.path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "LayersIniReadFailed:path=" +
                         path.path + ":" +
                         text.error().message +
                         ":layers_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    impl.startup =
        layers135::decide_layers_startup135(
            ini_config_.enabled, ini_config_.directory,
            existing);
    if (!read_refusal.empty()) {
      impl.startup.decision = layers135::
          LayersStartupDecision135::RefusedNamed;
      impl.startup.status = read_refusal;
      impl.startup.state =
          layers134::make_default_state134();
    }
    layers_ini_status_ = impl.startup.status;
    if (impl.startup.persistence_active()) {
      const layers134::State134 session = impl.state;
      const std::uint64_t refusals = session.refusals;
      impl.state = impl.startup.state;
      impl.state.refusals = refusals;
      if (layers135::session_layers_nontrivial135(
              session)) {
        const std::string merged =
            layers135::merge_layers135(&impl.state,
                                       session);
        if (!merged.empty()) {
          // Restored list kept; the session layers
          // that could not fold in are named, never
          // silently dropped.
          layers_ini_status_ =
              merged +
              ":session_merge_refused:restored_list_kept";
          layers_status_ = layers_ini_status_;
        } else {
          persist_layers135("startup_merge");
        }
      }
    }
    prune_layers_selection135();
    sync_layers_probe135();
  }
  if (Status status = ui_.init(); !status.ok()) {
    return status;
  }
  // ini layout persistence (ninety-third cut B group):
  // decide before the first frame so io.IniFilename is
  // set (or deliberately left nullptr on a named
  // refusal) before ImGui loads any settings. A read
  // error on an existing layout file is a refusal,
  // never a seed-overwrite.
  {
    std::optional<std::string> existing;
    std::string read_refusal;
    if (ini_config_.enabled) {
      const dispatch93::IniPaths93 paths =
          dispatch93::ini_paths93(ini_config_);
      if (paths.ok() && fs::file_exists(paths.layout_path)) {
        auto text = fs::read_text_file(paths.layout_path);
        if (text.ok()) {
          existing = text.value();
        } else {
          read_refusal = "LayoutIniReadFailed:path=" +
                         paths.layout_path + ":" +
                         text.error().message +
                         ":ini_persistence_disabled"
                         ":file_preserved";
        }
      }
    }
    ini_startup_ =
        dispatch93::decide_ini_startup(ini_config_, existing);
    if (!read_refusal.empty()) {
      ini_startup_.decision =
          dispatch93::IniStartupDecision::RefusedNamed;
      ini_startup_.status = read_refusal;
      ini_startup_.imgui_ini_path.clear();
      ini_startup_.layout.reset();
    }
    if (ini_startup_.persistence_active() &&
        ini_startup_.layout.has_value()) {
      current_layout_ = *ini_startup_.layout;
      apply_layout_visibility(current_layout_);
      ui_.set_ini_filename(ini_startup_.imgui_ini_path);
      status_message_ = ini_startup_.status;
    } else if (ini_startup_.decision ==
               dispatch93::IniStartupDecision::RefusedNamed) {
      // Named refusal, shown in the status bar; the
      // editor still runs on the seeded layout and
      // neither ini file is touched.
      ui_.set_ini_filename("");
      status_message_ = ini_startup_.status;
      last_error_ = ini_startup_.status;
    } else {
      ui_.set_ini_filename("");
    }
  }
  // A refused theme startup is named in the status
  // bar next to the layout status, never silent:
  // the illegal persisted value stays in its file
  // for the user to fix, and shutdown will not
  // overwrite it.
  if (theme_startup_decision_ ==
      static_cast<int>(
          theme109::ThemeStartupDecision109::RefusedNamed)) {
    status_message_ += " | " + theme_status_;
    if (last_error_.empty()) {
      last_error_ = theme_status_;
    } else {
      last_error_ += " | " + theme_status_;
    }
  }
  // Settings visibility (111th cut): a loaded
  // model's visibility overrides the layout ini
  // for registry panels; otherwise the layout
  // bools fold into the model so the first save
  // reflects the running state. A refused
  // settings startup is named in the status bar.
  {
    SettingsImpl111& impl = *settings_impl_;
    if (impl.startup.decision ==
        settings110::SettingsStartupDecision110::LoadExisting) {
      panel_visibility_ = impl.settings.visibility;
      sync_bools_from_visibility();
    } else {
      sync_visibility_from_bools();
      sync_settings_visibility();
    }
    if (impl.startup.decision ==
        settings110::SettingsStartupDecision110::RefusedNamed) {
      status_message_ += " | " + impl.status;
      if (last_error_.empty()) {
        last_error_ = impl.status;
      } else {
        last_error_ += " | " + impl.status;
      }
    }
  }
  // A refused recent-list startup is named in
  // the status bar next to the layout/theme/
  // settings statuses, never silent: the
  // malformed file stays byte-identical for the
  // user to fix, and no record/pin/shutdown write
  // will overwrite it.
  if (recent_impl_->startup.decision ==
      recent119::RecentStartupDecision119::RefusedNamed) {
    status_message_ += " | " + recent_impl_->ini_status;
    if (last_error_.empty()) {
      last_error_ = recent_impl_->ini_status;
    } else {
      last_error_ += " | " + recent_impl_->ini_status;
    }
  }
  // A refused session startup is named in the
  // status bar next to the other ini statuses,
  // never silent: the malformed file stays
  // byte-identical for the user to fix, and no
  // tab-set write will overwrite it.
  if (session_startup_decision_ ==
      static_cast<int>(session126::
                           SessionStartupDecision126::
                               RefusedNamed)) {
    status_message_ += " | " + session_status_;
    if (last_error_.empty()) {
      last_error_ = session_status_;
    } else {
      last_error_ += " | " + session_status_;
    }
  }
  // A refused camera-bookmark startup is named
  // in the status bar next to the other ini
  // statuses, never silent: the malformed file
  // stays byte-identical for the user to fix,
  // and no mutation/shutdown write will
  // overwrite it.
  if (camerabookmark_impl_->startup.decision ==
      camerabookmark130::BookmarkStartupDecision130::
          RefusedNamed) {
    status_message_ += " | " + camerabookmark_ini_status_;
    if (last_error_.empty()) {
      last_error_ = camerabookmark_ini_status_;
    } else {
      last_error_ += " | " + camerabookmark_ini_status_;
    }
  }
  // Command palette alias (115th cut): a loaded
  // settings table may predate the alias (29) or
  // hold Ctrl+P on a rebound action. Register
  // when free; when held, the rebind wins, the
  // refusal is named in palette_status + status
  // bar, and Ctrl+Shift+P still toggles.
  {
    palette_status_ =
        cmdpalette115::ensure_alias_in_settings115(
            &settings_impl_->settings, panel_registry_);
    if (!palette_status_.empty()) {
      status_message_ += " | " + palette_status_;
      if (last_error_.empty()) {
        last_error_ = palette_status_;
      } else {
        last_error_ += " | " + palette_status_;
      }
    }
  }
  // Find/replace chords (128th cut): a loaded
  // settings table may predate them (29/30) or
  // hold an H chord on a rebound action.
  // Register whichever is free; when held, the
  // rebind wins, the refusal is named in
  // findreplace_status + status bar, and the
  // other chord still toggles.
  {
    findreplace_status_ =
        findreplace128::ensure_chords_in_settings128(
            &settings_impl_->settings, panel_registry_);
    if (!findreplace_status_.empty()) {
      status_message_ += " | " + findreplace_status_;
      if (last_error_.empty()) {
        last_error_ = findreplace_status_;
      } else {
        last_error_ += " | " + findreplace_status_;
      }
    }
  }
  // Camera-bookmark chords (130th cut): a loaded
  // settings table may predate them (29/30/32) or
  // hold a digit chord on a rebound action.
  // Register whichever are free; when held, the
  // rebind wins, the refusal is named in
  // camerabookmark_status + status bar, and the
  // other chords still work.
  {
    camerabookmark_status_ =
        camerabookmark130::ensure_chords_in_settings130(
            &settings_impl_->settings, panel_registry_);
    if (!camerabookmark_status_.empty()) {
      status_message_ += " | " + camerabookmark_status_;
      if (last_error_.empty()) {
        last_error_ = camerabookmark_status_;
      } else {
        last_error_ += " | " + camerabookmark_status_;
      }
    }
  }
  if (Status status = ui_renderer_.init(device, color_format); !status.ok()) {
    return status;
  }
  std::uint32_t font_width = 0;
  std::uint32_t font_height = 0;
  const std::uint8_t* pixels = ui_.font_pixels(font_width, font_height);
  auto font = ui_renderer_.upload_font_texture(device, pixels, font_width, font_height);
  if (!font.ok()) {
    return font.error();
  }
  ui_.set_font_texture_id(font.value());
  if (Status status = scene_renderer_.init(device, color_format); !status.ok()) {
    return status;
  }
  camera_.target = {0.0f, 0.5f, 0.0f};
  camera_.yaw = 0.65f;
  camera_.pitch = 0.38f;
  camera_.distance = 7.5f;
  initialized_ = true;
  return ok_status();
}

void EditorApp::shutdown(rhi::Device& device) {
  // Editor close releases the physics panel's debug buffer and
  // every cached snapshot byte (WF-M5-009 P2-03), whether or not
  // the UI was initialized.
  physics_panel_.detach();
  physics_visible_ = false;
  if (!initialized_) {
    return;
  }
  // ini layout persistence (ninety-third cut B group):
  // write the layout ini only on a clean seed/load
  // startup. Disabled/refused startups write nothing,
  // so a version-mismatched or corrupt file stays
  // byte-identical (no silent overwrite/upgrade).
  // ImGui writes its own ini sibling when ui_.shutdown
  // destroys the context below.
  if (ini_startup_.persistence_active()) {
    capture_layout_visibility();
    const dispatch93::IniSave93 save =
        dispatch93::prepare_ini_save(ini_startup_, current_layout_);
    if (!save.ok()) {
      last_error_ = save.error;
      status_message_ = save.error;
    } else if (Status status =
                   fs::write_text_file_atomic(save.path, save.text);
               !status.ok()) {
      last_error_ = "LayoutIniWriteFailed:path=" + save.path +
                    ":" + status.error().message;
      status_message_ = last_error_;
    }
  }
  // Theme persistence (109th cut B group): write
  // the theme ini only on a clean seed/load
  // startup. Disabled/refused startups write
  // nothing, so an illegal persisted value stays
  // byte-identical (no silent overwrite). The
  // save preparation re-parses its own text before
  // it may land on disk.
  if (theme_persistence_active_) {
    theme109::ThemeStartup109 startup;
    startup.decision =
        static_cast<theme109::ThemeStartupDecision109>(
            theme_startup_decision_);
    startup.path = theme_ini_path_;
    theme108::ThemeState state;
    const std::string state_error = theme109::make_state(
        ui_.theme_name(), ui_.theme_switch_count(), &state);
    const theme109::ThemeSave109 save =
        state_error.empty()
            ? theme109::prepare_theme_save(startup, state)
            : theme109::ThemeSave109{state_error, "", ""};
    if (!save.ok()) {
      last_error_ = save.error;
      status_message_ = save.error;
    } else if (Status status =
                   fs::write_text_file_atomic(save.path,
                                              save.text);
               !status.ok()) {
      last_error_ = "ThemeIniWriteFailed:path=" + save.path +
                    ":" + status.error().message;
      status_message_ = last_error_;
    }
  }
  // Settings persistence (111th cut B group):
  // write the settings ini only on a clean
  // seed/load startup, syncing theme/visibility
  // from the running app first. The autosave
  // config block (124th cut) rides the same
  // write: the model is its truth and every
  // accepted change already moved model + live
  // scheduler together, so nothing syncs here.
  // Disabled/refused
  // startups write nothing, so a malformed file
  // stays byte-identical. The save preparation
  // re-parses its own text against the 67-panel
  // registry before it may land on disk.
  if (settings_impl_->startup.persistence_active()) {
    SettingsImpl111& impl = *settings_impl_;
    theme108::ThemeState theme_state;
    if (theme109::make_state(ui_.theme_name(),
                             ui_.theme_switch_count(),
                             &theme_state)
            .empty()) {
      impl.settings.theme = theme_state;
    }
    sync_visibility_from_bools();
    sync_settings_visibility();
    const settings110::SettingsSave110 save =
        settings110::prepare_settings_save110(
            impl.startup, impl.settings, panel_registry_);
    if (!save.ok()) {
      last_error_ = save.error;
      status_message_ = save.error;
    } else if (Status status =
                   fs::write_text_file_atomic(save.path,
                                              save.text);
               !status.ok()) {
      last_error_ = "SettingsIniWriteFailed:path=" + save.path +
                    ":" + status.error().message;
      status_message_ = last_error_;
    }
  }
  // Recent-list persistence (119th cut B group):
  // write the recent ini only on a clean seed/load
  // startup, folding back pin toggles and missing
  // marks made since the last record write.
  // Disabled/refused startups write nothing, so a
  // malformed file stays byte-identical. The save
  // preparation re-parses its own text before it
  // may land on disk; the write itself is atomic.
  // Autosave slots + session (126th cut B
  // group): a clean shutdown first writes every
  // dirty slot (interval aside, enabled config
  // respected) so the session's content
  // references are truthful, then persists the
  // tab set, then removes recovery files only
  // for clean tabs with no undecided prompt --
  // dirty tabs and undecided prompts keep their
  // slot files for the next startup's restore.
  // Disabled/refused session startups write no
  // session file; their dirty slots still
  // autosave to their project roots.
  {
    sync_active_tab125();
    sync_slots126(false);
    std::vector<std::uint64_t> dirty_docs;
    for (const multidoc125::Entry125& entry :
         multidoc_impl_->state.docs)
      if (entry.dirty()) dirty_docs.push_back(entry.id);
    if (autosave_impl_->manager.config.enabled) {
      for (std::uint64_t doc_id : dirty_docs) {
        const session126::Slot126* slot =
            autosave_impl_->manager.find(doc_id);
        if (slot != nullptr && !slot->sched.prompt.active)
          (void)perform_autosave_slot126(doc_id, true);
      }
    }
    if (session_persistence_active_)
      (void)persist_session126("shutdown");
    for (const multidoc125::Entry125& entry :
         multidoc_impl_->state.docs) {
      if (!entry.dirty())
        clear_recovery_slot126(entry.id, "shutdown");
    }
  }
  persist_recent119("shutdown");
  // Camera bookmarks (130th cut): write-back on
  // clean shutdown only for a clean seed/load
  // startup; disabled/refused write nothing.
  persist_camerabookmark130("shutdown");
  // Entity layers (135th cut): write-back on
  // clean shutdown only for a clean seed/load
  // startup; disabled/refused write nothing, so
  // a malformed file stays byte-identical.
  persist_layers135("shutdown");
  release_viewport(device);
  release_thumbnails(device);
  ui_renderer_.shutdown(device);
  scene_renderer_.shutdown(device);
  ui_.shutdown();
  initialized_ = false;
}

std::string EditorApp::set_theme(const std::string& name) {
  // The View > Theme submenu and programmatic
  // callers share this path. UiContext validates
  // the name and applies the theme live at the
  // current DPI; an illegal name refuses by name
  // with the theme untouched, surfaced in the
  // status bar instead of silently defaulting.
  const std::string error = ui_.set_theme(name);
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  // Keep the settings model in sync (111th cut);
  // the name just validated in UiContext, so this
  // can only refuse on corrupted model state,
  // which is named rather than silent.
  const std::string sync_error =
      settings110::set_theme_by_name110(
          &settings_impl_->settings, ui_.theme_name(),
          panel_registry_);
  if (!sync_error.empty()) {
    last_error_ = sync_error;
    status_message_ = sync_error;
    return sync_error;
  }
  status_message_ = "Theme: " + ui_.theme_name();
  {
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(0, copy.theme_changed,
                        ui_.theme_name(), "theme.changed",
                        3.0, "", "");
  }
  return "";
}

void EditorApp::apply_layout_visibility(
    const shell::DockLayout& layout) {
  const auto visible = [&layout](shell::PanelId id, bool fallback) {
    const shell::PanelDesc* desc = layout.find(id);
    return desc != nullptr ? desc->visible : fallback;
  };
  show_hierarchy_ = visible(shell::PanelId::Outliner, show_hierarchy_);
  show_inspector_ = visible(shell::PanelId::Details, show_inspector_);
  show_asset_browser_ =
      visible(shell::PanelId::ContentBrowser, show_asset_browser_);
  show_aicl_ = visible(shell::PanelId::AiclPanel, show_aicl_);
  show_history_ = visible(shell::PanelId::History, show_history_);
  minimap_visible_ = visible(shell::PanelId::Minimap, minimap_visible_);
  physics_visible_ = visible(shell::PanelId::Physics, physics_visible_);
  viewport_open_ = visible(shell::PanelId::Viewport, viewport_open_);
}

void EditorApp::capture_layout_visibility() {
  current_layout_.set_visible(shell::PanelId::Outliner, show_hierarchy_);
  current_layout_.set_visible(shell::PanelId::Details, show_inspector_);
  current_layout_.set_visible(shell::PanelId::ContentBrowser,
                              show_asset_browser_);
  current_layout_.set_visible(shell::PanelId::AiclPanel, show_aicl_);
  current_layout_.set_visible(shell::PanelId::History, show_history_);
  current_layout_.set_visible(shell::PanelId::Minimap, minimap_visible_);
  current_layout_.set_visible(shell::PanelId::Physics, physics_visible_);
  current_layout_.set_visible(shell::PanelId::Viewport, viewport_open_);
}

void EditorApp::release_viewport(rhi::Device& device) {
  device.wait_idle();
  if (viewport_scene_ != nullptr) {
    viewport_scene_->release_gpu(device);
    viewport_scene_.reset();
  }
  ui_renderer_.forget_texture(device, viewport_image_);
  device.destroy_image(viewport_image_);
  viewport_image_ = rhi::kInvalidHandle;
  viewport_image_ready_ = false;
  scene_revision_ = ~0ull;
}

void EditorApp::release_thumbnails(rhi::Device& device) {
  for (auto& [id, image] : thumbnails_) {
    ui_renderer_.forget_texture(device, image);
    device.destroy_image(image);
  }
  thumbnails_.clear();
}

// ---------------------------------------------------------------------------
// Project lifecycle
// ---------------------------------------------------------------------------

Status EditorApp::new_project(const std::string& project_root, const std::string& name) {
  auto info = create_project(project_root, name);
  if (!info.ok()) {
    last_error_ = info.error().message;
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(
        3, copy.open_failed, last_error_,
        "error:" + toast_clip120(last_error_, 100), 0.0,
        "open_recent_projects", copy.open_recent);
    return info.error();
  }
  return open_project(project_root);
}

Status EditorApp::open_project(const std::string& project_root) {
  // Multi-document tabs (125th cut): opening a
  // project registers / focuses its tab instead
  // of replacing the current document. An
  // already-open inactive project focuses (its
  // unsaved edits and timeline stand); the active
  // project reloads from disk as before; a new
  // project reuses a pristine untitled tab or
  // takes a fresh tab, stashing the current one.
  // A standing close confirmation or recovery
  // prompt is modal: the open refuses by name
  // and nothing moves.
  sync_active_tab125();
  MultidocImpl125& multidoc = *multidoc_impl_;
  if (multidoc.state.pending.active) {
    last_error_ =
        "Multidoc125:CloseConfirmPendingRefused:open "
        "pending_doc=" +
        std::to_string(multidoc.state.pending.doc_id);
    multidoc_status_ = last_error_;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  if (autosave_impl_->manager.prompt_count() > 0) {
    last_error_ = recovery_prompt_refusal125();
    multidoc_status_ = last_error_;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  const std::string norm_root =
      multidoc125::normalize_path125(project_root);
  std::uint64_t existing_id = 0;
  for (const multidoc125::Entry125& entry :
       multidoc.state.docs) {
    if (!entry.path.empty() &&
        multidoc125::normalize_path125(entry.path) ==
            norm_root)
      existing_id = entry.id;
  }
  if (existing_id != 0 &&
      existing_id != multidoc.state.active_id) {
    const std::string switched =
        switch_document125(existing_id);
    if (!switched.empty())
      return make_error(ErrorCode::InvalidArgument,
                        switched);
    note_recent_project118();
    return ok_status();
  }
  const multidoc125::Entry125* active_entry =
      multidoc.state.active();
  const bool reuse_untitled =
      existing_id == 0 && active_entry != nullptr &&
      active_entry->untitled && !has_project_ &&
      !dirty() && history_impl_->history.total() == 0;
  if (existing_id == 0 && !reuse_untitled &&
      multidoc.state.docs.size() >=
          multidoc.state.capacity) {
    last_error_ =
        "Multidoc125:CapacityFullRefused:docs=" +
        std::to_string(multidoc.state.docs.size()) +
        " capacity=" +
        std::to_string(multidoc.state.capacity) +
        " path=" + norm_root;
    multidoc_status_ = last_error_;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  auto opened = ::wf::editor::open_project(project_root);
  if (!opened.ok()) {
    last_error_ = opened.error().message;
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(
        3, copy.open_failed, last_error_,
        "error:" + toast_clip120(last_error_, 100), 0.0,
        "open_recent_projects", copy.open_recent);
    return opened.error();
  }
  const std::uint64_t old_active = multidoc.state.active_id;
  if (existing_id == 0 && !reuse_untitled) {
    // Fresh tab for the new project; the current
    // document stashes under its own tab. The
    // capacity pre-check above means creation
    // cannot refuse here.
    const multidoc125::Result125 created =
        multidoc125::open_document125(
            &multidoc.state, opened.value().info.name,
            project_root);
    if (!created.ok()) {
      last_error_ = created.error;
      multidoc_status_ = created.error;
      return make_error(ErrorCode::InvalidArgument,
                        last_error_);
    }
    if (old_active != 0) stash_tab125(old_active);
  } else if (reuse_untitled) {
    const multidoc125::Result125 retitled =
        multidoc125::retitle125(
            &multidoc.state, old_active,
            opened.value().info.name, project_root);
    if (!retitled.ok()) {
      last_error_ = retitled.error;
      multidoc_status_ = retitled.error;
      return make_error(ErrorCode::InvalidArgument,
                        last_error_);
    }
  } else {
    // Reload of the active project: refresh the
    // tab title, the path already stands.
    (void)multidoc125::retitle125(
        &multidoc.state, existing_id,
        opened.value().info.name, project_root);
  }
  project_root_ = project_root;
  project_info_ = opened.value().info;
  manifest_ = std::move(opened.value().manifest);
  document_ = std::move(opened.value().document);
  interrupted_save_found_ = opened.value().interrupted_save_found;
  has_project_ = true;
  // New document, new timeline (117th cut): the
  // explicit reset confirm reports what it
  // discarded; nothing carries over silently.
  (void)history_impl_->history.reset_for_new_document116(
      "discard_all_history");
  selection_.clear();
  primary_selection_ = kInvalidObjectId;
  document_revision_ += 1;
  asset_scan_dirty_ = true;
  mark_saved();
  note_recent_project118();
  status_message_ = "Opened project '" + project_info_.name + "'";
  if (interrupted_save_found_) {
    status_message_ += " (interrupted save file ignored: " +
                       opened.value().interrupted_save_path + ")";
  }
  last_error_.clear();
  {
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(1, copy.project_opened,
                        project_info_.name,
                        "project.open.success", 4.0, "", "");
    if (interrupted_save_found_) {
      note_toast_event120(
          2, copy.interrupted_save,
          opened.value().interrupted_save_path,
          "project.open.interrupted_save", 0.0, "", "");
    }
  }
  // Autosave slot + crash-recovery check (123rd
  // cut, per-tab since the 126th): a recovery
  // file left by a dirty-ended session queues
  // its prompt over the just-opened saved scene;
  // the tab-set change persists the session.
  retrack_autosave125();
  if (session_persistence_active_)
    (void)persist_session126("open_project");
  multidoc_status_ = multidoc125::describe125(
      multidoc.state, panel_registry_);
  sync_multidoc_probe125();
  return ok_status();
}

Status EditorApp::save_project() {
  if (!has_project_) {
    last_error_ = "no project is open";
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(
        3, copy.save_failed, last_error_,
        "error:" + toast_clip120(last_error_, 100), 0.0,
        "retry_save", copy.retry);
    return make_error(ErrorCode::NotInitialized, last_error_);
  }
  if (Status status = ::wf::editor::save_project(project_root_, project_info_, manifest_, document_);
      !status.ok()) {
    last_error_ = status.error().message;
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(
        3, copy.save_failed, last_error_,
        "error:" + toast_clip120(last_error_, 100), 0.0,
        "retry_save", copy.retry);
    return status;
  }
  mark_saved();
  clear_recovery_file123("save");
  note_recent_project118();
  status_message_ = "Saved";
  last_error_.clear();
  {
    const toast120::Copy120 copy = toast120::copy120(
        settings_impl_->settings.language.current);
    note_toast_event120(1, copy.project_saved,
                        copy.project_saved_detail,
                        "project.save.success", 4.0, "", "");
  }
  return ok_status();
}

void EditorApp::mark_saved() {
  history_impl_->history.mark_saved();
  sync_active_tab125();
}

bool EditorApp::dirty() const {
  return history_impl_->history.dirty();
}

// ---------------------------------------------------------------------------
// Document operations
// ---------------------------------------------------------------------------

Status EditorApp::execute(std::unique_ptr<Command> command) {
  // Live timeline is the 116 history model (117th
  // cut): the real Command applies through the
  // adapter over the real document; a new edit
  // after undo retains the redo suffix as a marked
  // branch (save point superseded when it sat in
  // the suffix) instead of clearing it.
  const undohistory116::Result116 result =
      undohistory116::execute_command116(
          &history_impl_->history, std::move(command),
          &document_);
  if (!result.ok()) {
    last_error_ = result.error;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  document_revision_ += 1;
  sync_active_tab125();
  // Prune selection entries that no longer exist.
  for (auto it = selection_.begin(); it != selection_.end();) {
    if (!document_.contains(*it)) {
      it = selection_.erase(it);
    } else {
      ++it;
    }
  }
  if (!document_.contains(primary_selection_)) {
    primary_selection_ = selection_.empty() ? kInvalidObjectId : *selection_.rbegin();
  }
  last_error_.clear();
  return ok_status();
}

namespace {

Status check_editable(const EditorDocument& document, ObjectId id,
                      const layers134::State134& layers) {
  const SceneObject* object = document.find(id);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "object not found: " + id.to_string());
  }
  if (object->locked) {
    return make_error(ErrorCode::InvalidArgument,
                      "object '" + object->name + "' is locked; unlock it before editing");
  }
  // Locked-layer gate (135th cut): an entity in
  // a locked layer is uneditable, refused by
  // name. Visibility toggles do not pass through
  // here, so unlocking stays possible.
  const std::string layer_refusal =
      layers135::edit_refusal135(layers, id);
  if (!layer_refusal.empty()) {
    return make_error(ErrorCode::InvalidArgument,
                      layer_refusal);
  }
  return ok_status();
}

}  // namespace

Result<ObjectId> EditorApp::create_object(const std::string& name, ObjectId parent) {
  auto command = std::make_unique<CreateObjectCommand>(name, parent);
  CreateObjectCommand* raw = command.get();
  if (Status status = execute(std::move(command)); !status.ok()) {
    return status.error();
  }
  select(raw->created_id(), false);
  return raw->created_id();
}

Status EditorApp::delete_object(ObjectId id) {
  if (Status status = check_editable(document_, id,
                               layers_impl_->state); !status.ok()) {
    last_error_ = status.error().message;
    return status;
  }
  return execute(std::make_unique<DeleteObjectCommand>(id));
}

Status EditorApp::delete_selected() {
  if (selection_.empty()) {
    return make_error(ErrorCode::NotFound, "nothing is selected");
  }
  // Delete topmost selected objects only (children go with their parents).
  std::vector<ObjectId> roots;
  for (const ObjectId id : selection_) {
    bool ancestor_selected = false;
    for (const ObjectId other : selection_) {
      if (other != id && document_.is_ancestor(other, id)) {
        ancestor_selected = true;
        break;
      }
    }
    if (!ancestor_selected) {
      roots.push_back(id);
    }
  }
  // One timeline entry for the whole selection
  // (117th cut): pre-check every root, then a
  // single TransactionCommand through execute();
  // its apply rolls back on failure, so a partial
  // delete never lands as a half entry.
  for (const ObjectId id : roots) {
    if (Status status =
            check_editable(document_, id,
                           layers_impl_->state);
        !status.ok()) {
      last_error_ = status.error().message;
      return status;
    }
  }
  auto transaction =
      std::make_unique<TransactionCommand>("Delete selection");
  for (const ObjectId id : roots) {
    transaction->add(std::make_unique<DeleteObjectCommand>(id));
  }
  return execute(std::move(transaction));
}

Status EditorApp::rename_object(ObjectId id, const std::string& name) {
  if (name.empty()) {
    last_error_ = "object name must not be empty";
    return make_error(ErrorCode::InvalidArgument, last_error_);
  }
  if (Status status = check_editable(document_, id,
                               layers_impl_->state); !status.ok()) {
    last_error_ = status.error().message;
    return status;
  }
  return execute(std::make_unique<RenameObjectCommand>(id, name));
}

Status EditorApp::reparent_object(ObjectId id, ObjectId new_parent) {
  if (Status status = check_editable(document_, id,
                               layers_impl_->state); !status.ok()) {
    last_error_ = status.error().message;
    return status;
  }
  return execute(std::make_unique<ReparentObjectCommand>(id, new_parent));
}

Status EditorApp::set_transform(ObjectId id, const Transform& transform) {
  if (Status status = check_editable(document_, id,
                               layers_impl_->state); !status.ok()) {
    last_error_ = status.error().message;
    return status;
  }
  if (!finite3(transform.position) || !finite3(transform.scale) ||
      !std::isfinite(transform.rotation.x) || !std::isfinite(transform.rotation.y) ||
      !std::isfinite(transform.rotation.z) || !std::isfinite(transform.rotation.w)) {
    last_error_ = "transform contains non-finite values";
    return make_error(ErrorCode::InvalidArgument, last_error_);
  }
  return execute(std::make_unique<SetTransformCommand>(id, transform));
}

Status EditorApp::set_components(ObjectId id, const Components& components) {
  if (Status status = check_editable(document_, id,
                               layers_impl_->state); !status.ok()) {
    last_error_ = status.error().message;
    return status;
  }
  return execute(std::make_unique<SetComponentsCommand>(id, components));
}

Status EditorApp::set_visibility(ObjectId id, bool hidden, bool locked) {
  const SceneObject* object = document_.find(id);
  if (object == nullptr) {
    last_error_ = "object not found: " + id.to_string();
    return make_error(ErrorCode::NotFound, last_error_);
  }
  // Visibility toggles stay available on locked objects (unlocking must
  // always be possible); the command itself is undoable.
  return execute(std::make_unique<SetVisibilityCommand>(id, hidden, locked));
}

Status EditorApp::set_lights(const DirectionalLightData& directional, const PointLightData& point) {
  return execute(std::make_unique<SetLightsCommand>(directional, point));
}

bool EditorApp::can_undo() const {
  return history_impl_->history.can_undo();
}

bool EditorApp::can_redo() const {
  return history_impl_->history.can_redo();
}

namespace {
// Shared post-jump bookkeeping: document changed,
// selection pruned to what still exists.
void prune_selection_after_jump(
    const EditorDocument& document,
    std::set<ObjectId>* selection, ObjectId* primary) {
  for (auto it = selection->begin(); it != selection->end();) {
    if (!document.contains(*it)) {
      it = selection->erase(it);
    } else {
      ++it;
    }
  }
  if (!document.contains(*primary)) {
    *primary = selection->empty() ? kInvalidObjectId
                                  : *selection->rbegin();
  }
}
}  // namespace

Status EditorApp::undo() {
  if (!can_undo()) {
    last_error_ = "nothing to undo";
    return make_error(ErrorCode::NotFound, last_error_);
  }
  const undohistory116::Result116 result =
      history_impl_->history.undo();
  if (!result.ok()) {
    last_error_ = result.error;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  document_revision_ += 1;
  sync_active_tab125();
  prune_selection_after_jump(document_, &selection_,
                             &primary_selection_);
  last_error_.clear();
  return ok_status();
}

Status EditorApp::redo() {
  if (!can_redo()) {
    last_error_ = "nothing to redo";
    return make_error(ErrorCode::NotFound, last_error_);
  }
  const undohistory116::Result116 result =
      history_impl_->history.redo();
  if (!result.ok()) {
    last_error_ = result.error;
    return make_error(ErrorCode::InvalidArgument,
                      last_error_);
  }
  document_revision_ += 1;
  sync_active_tab125();
  prune_selection_after_jump(document_, &selection_,
                             &primary_selection_);
  last_error_.clear();
  return ok_status();
}

// ---- Undo history panel (117th cut B group) -----
std::size_t EditorApp::undo_history_cursor() const {
  return history_impl_->history.cursor();
}

std::size_t EditorApp::undo_history_total() const {
  return history_impl_->history.total();
}

std::size_t EditorApp::undo_history_branch_count() const {
  return history_impl_->history.branch_count();
}

std::size_t EditorApp::undo_history_retained_count() const {
  return history_impl_->history.retained_count();
}

const std::string& EditorApp::undo_history_status() const {
  return history_impl_->history.last_status();
}

// ---- Recent files / project browser (118th) ----
// Record the open project's root and rescan the
// browser over its real directory. A refusal is
// named in recent_status, never silent; the
// project operation itself already succeeded.
// 119th cut: a successful record is written to
// the recent ini at once (open/create/save), so
// a crash does not lose the just-recorded entry;
// the write is atomic and only lands on a clean
// seed/load startup.
void EditorApp::note_recent_project118() {
  RecentImpl118& impl = *recent_impl_;
  const std::int64_t now =
      static_cast<std::int64_t>(std::time(nullptr));
  const recent118::RecordResult118 recorded =
      recent118::record_recent118(
          &impl.list, project_root_,
          recent118::EntryKind118::Project, now);
  if (!recorded.ok()) {
    impl.status = recorded.error;
    sync_recent_probe119();
    return;
  }
  impl.browser = recent118::scan_project_dir118(
      project_root_,
      recent118::display_path118(project_root_));
  impl.status = impl.browser.ok() ? "" : impl.browser.error;
  persist_recent119("record");
  sync_recent_probe119();
}

// Atomic recent-ini write-back (119th cut). Only
// a clean seed/load startup writes; disabled and
// refused startups return without touching any
// file, so a malformed ini stays byte-identical.
// A prepare/write failure is named in
// recent_ini_status, recent_status and the
// status bar, never silent; the in-memory list
// stands either way.
void EditorApp::persist_recent119(const char* reason) {
  RecentImpl118& impl = *recent_impl_;
  if (!impl.startup.persistence_active()) return;
  const recent119::RecentSave119 save =
      recent119::prepare_recent_save119(impl.startup,
                                        impl.list);
  if (!save.ok()) {
    impl.ini_status =
        save.error + ":reason=" + reason;
    impl.status = impl.ini_status;
    last_error_ = impl.ini_status;
    status_message_ = impl.ini_status;
    sync_recent_probe119();
    return;
  }
  if (Status status =
          fs::write_text_file_atomic(save.path, save.text);
      !status.ok()) {
    impl.ini_status = "RecentIniWriteFailed:path=" +
                      save.path + ":" +
                      status.error().message +
                      ":reason=" + reason;
    impl.status = impl.ini_status;
    last_error_ = impl.ini_status;
    status_message_ = impl.ini_status;
    sync_recent_probe119();
    return;
  }
  ++impl.writes;
  impl.ini_status =
      "RecentIniWritten:path=" + save.path +
      ":recent=" + std::to_string(impl.list.entries.size()) +
      ":reason=" + reason;
  sync_recent_probe119();
}

void EditorApp::sync_recent_probe119() {
  probe_.recent_count = recent_count();
  probe_.recent_pinned = recent_pinned_count();
  probe_.recent_missing = recent_missing_count();
  probe_.recent_persisted =
      recent_impl_->startup.persistence_active();
  probe_.recent_ini_decision =
      recent119::recent_startup_decision_name119(
          recent_impl_->startup.decision);
  probe_.recent_ini_writes = recent_impl_->writes;
}

std::size_t EditorApp::recent_count() const {
  return recent_impl_->list.entries.size();
}

std::size_t EditorApp::recent_pinned_count() const {
  return recent118::pinned_count118(recent_impl_->list);
}

std::size_t EditorApp::recent_missing_count() const {
  return recent118::missing_count118(recent_impl_->list);
}

std::size_t EditorApp::browser_file_count() const {
  return recent_impl_->browser.total();
}

bool EditorApp::browser_marker_found() const {
  return recent_impl_->browser.marker_found;
}

const std::string& EditorApp::recent_status() const {
  return recent_impl_->status;
}

bool EditorApp::recent_persistence_active() const {
  return recent_impl_->startup.persistence_active();
}

std::string EditorApp::recent_ini_decision() const {
  return recent119::recent_startup_decision_name119(
      recent_impl_->startup.decision);
}

const std::string& EditorApp::recent_ini_status() const {
  return recent_impl_->ini_status;
}

std::size_t EditorApp::recent_ini_writes() const {
  return recent_impl_->writes;
}

std::string EditorApp::jump_to_history(std::size_t target) {
  const undohistory116::Result116 result =
      history_impl_->history.jump_to(target);
  if (!result.ok()) {
    last_error_ = result.error;
    status_message_ = result.error;
    return result.error;
  }
  if (result.steps > 0) {
    document_revision_ += 1;
    prune_selection_after_jump(document_, &selection_,
                               &primary_selection_);
  }
  last_error_.clear();
  status_message_ = history_impl_->history.last_status();
  return "";
}

std::vector<std::string> EditorApp::undo_labels() const {
  std::vector<std::string> labels;
  const undohistory116::View116 view =
      history_impl_->history.view();
  for (const undohistory116::Row116& row : view.rows) {
    if (row.state ==
        undohistory116::EntryState116::Applied)
      labels.push_back(row.label);
  }
  return labels;
}

std::vector<std::string> EditorApp::redo_labels() const {
  std::vector<std::string> labels;
  const undohistory116::View116 view =
      history_impl_->history.view();
  for (const undohistory116::Row116& row : view.rows) {
    if (row.state ==
        undohistory116::EntryState116::RedoAvailable)
      labels.push_back(row.label);
  }
  return labels;
}

void EditorApp::select(ObjectId id, bool additive) {
  if (!document_.contains(id)) {
    return;
  }
  // Hidden-layer gate (135th cut): an entity in
  // a hidden layer is unselectable; the refusal
  // is named and the standing selection is
  // untouched. The entity's own hidden flag
  // keeps its host semantics.
  const std::string layer_refusal =
      layers135::select_refusal135(layers_impl_->state,
                                   id);
  if (!layer_refusal.empty()) {
    layers_status_ = layer_refusal;
    last_error_ = layer_refusal;
    status_message_ = layer_refusal;
    return;
  }
  if (!additive) {
    selection_.clear();
  }
  selection_.insert(id);
  primary_selection_ = id;
  field_buffers_.clear();
  inspector_error_.clear();
}

void EditorApp::clear_selection() {
  selection_.clear();
  primary_selection_ = kInvalidObjectId;
  field_buffers_.clear();
}

ObjectId EditorApp::find_by_name(const std::string& name) const {
  for (const auto& [id, object] : document_.objects()) {
    if (object.name == name) {
      return id;
    }
  }
  return kInvalidObjectId;
}

// ---------------------------------------------------------------------------
// Assets
// ---------------------------------------------------------------------------

Result<AssetId> EditorApp::import_asset(const std::string& relative_path) {
  if (!has_project_) {
    return make_error(ErrorCode::NotInitialized, "no project is open");
  }
  auto id = manifest_.register_file(project_root_, relative_path, classify_asset_path(relative_path));
  if (!id.ok()) {
    last_error_ = id.error().message;
    return id.error();
  }
  asset_scan_dirty_ = true;
  document_revision_ += 1;  // manifest changed; scene rebuild re-verifies
  status_message_ = "Imported " + relative_path;
  return id.value();
}

Result<std::vector<AssetFileInfo>> EditorApp::scan_assets() {
  if (!has_project_) {
    return make_error(ErrorCode::NotInitialized, "no project is open");
  }
  auto scanned = scan_project_assets(project_root_, manifest_);
  if (scanned.ok()) {
    asset_scan_cache_ = scanned.value();
    asset_scan_dirty_ = false;
  }
  return scanned;
}

Status EditorApp::relocate_asset(AssetId asset_id) {
  if (!has_project_) {
    return make_error(ErrorCode::NotInitialized, "no project is open");
  }
  auto relocated = ::wf::editor::relocate_asset(project_root_, manifest_, asset_id);
  if (!relocated.ok()) {
    last_error_ = relocated.error().message;
    return relocated.error();
  }
  asset_scan_dirty_ = true;
  document_revision_ += 1;
  status_message_ = "Relocated asset to " + relocated.value();
  return ok_status();
}

// ---------------------------------------------------------------------------
// Viewport scene + rendering
// ---------------------------------------------------------------------------

Mat4 EditorApp::object_world_matrix(ObjectId id) const {
  const SceneObject* object = document_.find(id);
  if (object == nullptr) {
    return Mat4::identity();
  }
  Mat4 local = object->transform.to_mat4();
  if (object->parent.valid()) {
    return object_world_matrix(object->parent) * local;
  }
  return local;
}

Vec3 EditorApp::object_world_position(ObjectId id) const {
  return object_world_matrix(id).transform_point(Vec3{0.0f, 0.0f, 0.0f});
}

Status EditorApp::rebuild_viewport_scene(rhi::Device& device) {
  if (viewport_scene_ != nullptr) {
    viewport_scene_->release_gpu(device);
    viewport_scene_.reset();
  }
  auto built = build_runtime_scene(document_, manifest_, project_root_, device);
  if (!built.ok()) {
    last_error_ = built.error().message;
    return built.error();
  }
  viewport_scene_ = std::make_unique<Scene>(std::move(built.value()));
  scene_revision_ = document_revision_;
  return ok_status();
}

Status EditorApp::ensure_viewport_image(rhi::Device& device, std::uint32_t width,
                                        std::uint32_t height) {
  if (viewport_image_ != rhi::kInvalidHandle && viewport_width_ == width &&
      viewport_height_ == height) {
    return ok_status();
  }
  device.wait_idle();
  ui_renderer_.forget_texture(device, viewport_image_);
  device.destroy_image(viewport_image_);
  viewport_image_ = rhi::kInvalidHandle;
  viewport_image_ready_ = false;
  rhi::ImageDesc desc;
  desc.width = width;
  desc.height = height;
  desc.format = color_format_;
  desc.usage = rhi::ImageUsage::ColorAttachment | rhi::ImageUsage::Sampled |
               rhi::ImageUsage::TransferSrc;
  auto image = device.create_image(desc);
  if (!image.ok()) {
    return image.error();
  }
  viewport_image_ = image.value();
  viewport_width_ = width;
  viewport_height_ = height;
  return ok_status();
}

void EditorApp::set_viewport_size(std::uint32_t width, std::uint32_t height) {
  viewport_requested_width_ = std::max(width, 16u);
  viewport_requested_height_ = std::max(height, 16u);
}

Status EditorApp::render_viewport(rhi::Device& device) {
  if (!viewport_open_) {
    return ok_status();
  }
  if (Status status = ensure_viewport_image(device, viewport_requested_width_,
                                            viewport_requested_height_);
      !status.ok()) {
    return status;
  }
  if (scene_revision_ != document_revision_ || viewport_scene_ == nullptr) {
    if (Status status = rebuild_viewport_scene(device); !status.ok()) {
      return status;
    }
  }
  auto cmd = device.create_command_buffer();
  if (!cmd.ok()) {
    return cmd.error();
  }
  cmd.value()->begin();
  const std::uint32_t slot = viewport_frame_slot_ % Renderer::kFrameSlots;
  viewport_frame_slot_ += 1;
  if (Status status = scene_renderer_.render(device, *cmd.value(), *viewport_scene_, camera_,
                                             viewport_image_, viewport_width_, viewport_height_,
                                             slot, kViewportClear);
      !status.ok()) {
    cmd.value()->end();
    return status;
  }
  cmd.value()->barrier_image(viewport_image_, rhi::ImageLayout::ColorAttachment,
                             rhi::ImageLayout::ShaderReadOnly);
  cmd.value()->end();
  if (Status status = device.submit_and_wait(*cmd.value()); !status.ok()) {
    return status;
  }
  viewport_image_ready_ = true;
  return ok_status();
}

void EditorApp::orbit_camera(float delta_yaw, float delta_pitch, float wheel) {
  camera_.yaw += delta_yaw;
  camera_.pitch = std::clamp(camera_.pitch + delta_pitch, -1.45f, 1.45f);
  if (wheel != 0.0f) {
    camera_.distance = std::clamp(camera_.distance * std::exp(-wheel * 0.12f), 0.2f, 500.0f);
  }
}

// ---------------------------------------------------------------------------
// Gizmo math
// ---------------------------------------------------------------------------

bool EditorApp::project_to_viewport(const Vec3& world, float& out_x, float& out_y) const {
  if (!probe_.viewport.valid || viewport_width_ == 0 || viewport_height_ == 0) {
    return false;
  }
  const float aspect =
      static_cast<float>(viewport_width_) / static_cast<float>(viewport_height_);
  const Mat4 view_proj = camera_.projection_matrix(aspect) * camera_.view_matrix();
  const Vec4 clip = view_proj * Vec4{world.x, world.y, world.z, 1.0f};
  if (clip.w <= 1e-6f) {
    return false;
  }
  const float ndc_x = clip.x / clip.w;
  const float ndc_y = clip.y / clip.w;
  out_x = probe_.viewport.x + (ndc_x * 0.5f + 0.5f) * probe_.viewport.width;
  out_y = probe_.viewport.y + (ndc_y * 0.5f + 0.5f) * probe_.viewport.height;
  return true;
}

Vec3 EditorApp::viewport_ray(float screen_x, float screen_y, Vec3& origin) const {
  const float aspect =
      static_cast<float>(std::max(viewport_width_, 1u)) / static_cast<float>(std::max(viewport_height_, 1u));
  const Mat4 view_proj = camera_.projection_matrix(aspect) * camera_.view_matrix();
  const Mat4 inverse = view_proj.inverse();
  const float ndc_x = 2.0f * (screen_x - probe_.viewport.x) / std::max(probe_.viewport.width, 1.0f) - 1.0f;
  const float ndc_y = 2.0f * (screen_y - probe_.viewport.y) / std::max(probe_.viewport.height, 1.0f) - 1.0f;
  const Vec4 near4 = inverse * Vec4{ndc_x, ndc_y, 0.0f, 1.0f};
  const Vec4 far4 = inverse * Vec4{ndc_x, ndc_y, 1.0f, 1.0f};
  origin = Vec3{near4.x / near4.w, near4.y / near4.w, near4.z / near4.w};
  const Vec3 far_point{far4.x / far4.w, far4.y / far4.w, far4.z / far4.w};
  return (far_point - origin).normalized();
}

namespace {

Vec3 axis_unit(int axis) {
  switch (axis) {
    case 0: return {1.0f, 0.0f, 0.0f};
    case 1: return {0.0f, 1.0f, 0.0f};
    default: return {0.0f, 0.0f, 1.0f};
  }
}

// Closest-point parameter along the axis line (P + t*A) to the mouse ray.
float axis_ray_parameter(const Vec3& origin, const Vec3& direction, const Vec3& point,
                         const Vec3& axis) {
  const Vec3 w0 = point - origin;
  const float b = axis.dot(direction);
  const float d = axis.dot(w0);
  const float e = direction.dot(w0);
  const float denom = 1.0f - b * b;
  if (std::abs(denom) < 1e-6f) {
    return 0.0f;
  }
  return (b * e - d) / denom;
}

float axis_ray_angle(const Vec3& origin, const Vec3& direction, const Vec3& point,
                     const Vec3& axis, const Vec3& reference) {
  const float denom = direction.dot(axis);
  if (std::abs(denom) < 1e-6f) {
    return 0.0f;
  }
  const float s = (point - origin).dot(axis) / denom;
  const Vec3 hit = origin + direction * s;
  const Vec3 v = hit - point;
  if (v.length() < 1e-6f || reference.length() < 1e-6f) {
    return 0.0f;
  }
  return std::atan2(reference.cross(v).dot(axis), reference.dot(v));
}

Vec3 axis_plane_reference(const Vec3& origin, const Vec3& direction, const Vec3& point,
                          const Vec3& axis) {
  const float denom = direction.dot(axis);
  if (std::abs(denom) < 1e-6f) {
    return axis_unit(0);
  }
  const float s = (point - origin).dot(axis) / denom;
  return (origin + direction * s) - point;
}

}  // namespace

Status EditorApp::apply_gizmo_delta(int axis, float world_delta, float angle_radians,
                                    float scale_factor) {
  const ObjectId id = primary_selection_;
  const SceneObject* object = document_.find(id);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "no object selected for gizmo");
  }
  if (object->locked) {
    return make_error(ErrorCode::InvalidArgument, "object '" + object->name + "' is locked");
  }
  const Mat4 parent_world =
      object->parent.valid() ? object_world_matrix(object->parent) : Mat4::identity();
  const Quat parent_quat = quat_from_mat4(parent_world);
  const Quat start_world_quat = (parent_quat * gizmo_drag_start_transform_.rotation).normalized();
  const Vec3 axis_world =
      gizmo_space_ == GizmoSpace::World
          ? axis_unit(axis)
          : start_world_quat.rotate(axis_unit(axis)).normalized();

  Transform result = gizmo_drag_start_transform_;
  switch (gizmo_mode_) {
    case GizmoMode::Translate: {
      const Vec3 start_world = gizmo_drag_start_position_;
      const Vec3 new_world = start_world + axis_world * world_delta;
      result.position = parent_world.inverse().transform_point(new_world);
      break;
    }
    case GizmoMode::Rotate: {
      const Quat delta = Quat::from_axis_angle(axis_world, angle_radians);
      const Quat new_world_quat = (delta * start_world_quat).normalized();
      const Quat parent_inverse{-parent_quat.x, -parent_quat.y, -parent_quat.z, parent_quat.w};
      result.rotation = (parent_inverse * new_world_quat).normalized();
      break;
    }
    case GizmoMode::Scale: {
      if (gizmo_space_ == GizmoSpace::Local) {
        float* components[3] = {&result.scale.x, &result.scale.y, &result.scale.z};
        *components[axis] = *components[axis] * scale_factor;
      } else {
        const float weights[3] = {std::abs(start_world_quat.rotate(axis_unit(0)).dot(axis_world)),
                                  std::abs(start_world_quat.rotate(axis_unit(1)).dot(axis_world)),
                                  std::abs(start_world_quat.rotate(axis_unit(2)).dot(axis_world))};
        result.scale.x = gizmo_drag_start_scale_.x * (1.0f + (scale_factor - 1.0f) * weights[0]);
        result.scale.y = gizmo_drag_start_scale_.y * (1.0f + (scale_factor - 1.0f) * weights[1]);
        result.scale.z = gizmo_drag_start_scale_.z * (1.0f + (scale_factor - 1.0f) * weights[2]);
      }
      break;
    }
  }
  if (gizmo_preview_active_) {
    // Live preview: mutate directly; the command is committed on release.
    return document_.set_transform(id, result);
  }
  return execute(std::make_unique<SetTransformCommand>(id, result));
}

Status EditorApp::gizmo_drag(int axis, float delta_pixels) {
  const ObjectId id = primary_selection_;
  const SceneObject* object = document_.find(id);
  if (object == nullptr) {
    return make_error(ErrorCode::NotFound, "no object selected for gizmo");
  }
  if (!probe_.gizmo_visible) {
    return make_error(ErrorCode::NotInitialized, "gizmo is not visible (run a frame first)");
  }
  gizmo_drag_start_transform_ = object->transform;
  gizmo_drag_start_position_ = object_world_position(id);
  gizmo_drag_start_rotation_ = object->transform.rotation;
  gizmo_drag_start_scale_ = object->transform.scale;

  const float origin_x = probe_.gizmo_origin_x;
  const float origin_y = probe_.gizmo_origin_y;
  const float tip_x = probe_.gizmo_tip_x[axis];
  const float tip_y = probe_.gizmo_tip_y[axis];
  float dir_x = tip_x - origin_x;
  float dir_y = tip_y - origin_y;
  const float length = std::sqrt(dir_x * dir_x + dir_y * dir_y);
  if (length < 1e-3f) {
    return make_error(ErrorCode::InvalidArgument, "gizmo axis projects to a point");
  }
  dir_x /= length;
  dir_y /= length;

  // Rotation drags tangentially (perpendicular to the axis on screen);
  // translate/scale drag along the axis.
  if (gizmo_mode_ == GizmoMode::Rotate) {
    const float tangent_x = -dir_y;
    const float tangent_y = dir_x;
    dir_x = tangent_x;
    dir_y = tangent_y;
  }
  Vec3 ray_origin;
  const Vec3 start_dir = viewport_ray(tip_x, tip_y, ray_origin);
  const Vec3 end_dir = viewport_ray(tip_x + dir_x * delta_pixels, tip_y + dir_y * delta_pixels,
                                    ray_origin);
  const Quat parent_quat =
      object->parent.valid() ? quat_from_mat4(object_world_matrix(object->parent)) : Quat{};
  const Quat world_quat = (parent_quat * object->transform.rotation).normalized();
  const Vec3 axis_world = gizmo_space_ == GizmoSpace::World
                              ? axis_unit(axis)
                              : world_quat.rotate(axis_unit(axis)).normalized();
  const Vec3 point = gizmo_drag_start_position_;

  float world_delta = 0.0f;
  float angle = 0.0f;
  float scale_factor = 1.0f;
  switch (gizmo_mode_) {
    case GizmoMode::Translate: {
      const float t0 = axis_ray_parameter(ray_origin, start_dir, point, axis_world);
      const float t1 = axis_ray_parameter(ray_origin, end_dir, point, axis_world);
      world_delta = t1 - t0;
      break;
    }
    case GizmoMode::Rotate: {
      const Vec3 reference = axis_plane_reference(ray_origin, start_dir, point, axis_world);
      angle = axis_ray_angle(ray_origin, end_dir, point, axis_world, reference);
      break;
    }
    case GizmoMode::Scale: {
      const float t0 = axis_ray_parameter(ray_origin, start_dir, point, axis_world);
      const float t1 = axis_ray_parameter(ray_origin, end_dir, point, axis_world);
      const float gizmo_world_length = std::max(std::abs(t0), 0.001f);
      scale_factor = std::max(0.01f, 1.0f + (t1 - t0) / gizmo_world_length);
      break;
    }
  }
  return apply_gizmo_delta(axis, world_delta, angle, scale_factor);
}

// ---------------------------------------------------------------------------
// Frame flow
// ---------------------------------------------------------------------------

Status EditorApp::frame(rhi::Device& device, const std::vector<WindowEvent>& events,
                        const InputState& input, std::uint32_t display_width,
                        std::uint32_t display_height, float dpi_scale, float delta_seconds) {
  if (!initialized_) {
    return make_error(ErrorCode::NotInitialized, "editor app is not initialized");
  }
  last_input_ = input;
  // Platform drag-and-drop events (122nd cut B
  // group) drain before the UI build so a drop
  // this frame queues, drains and toasts in the
  // same frame the overlay would have shown.
  for (const WindowEvent& event : events)
    handle_drag_event122(event);
  // Settings DPI applied (111th cut): the DPI fed
  // to UiContext is host * settings user scale.
  // UiContext's reset rebuilds the style from the
  // current theme, so this never stomps the
  // theme. A host move that pushes the product
  // out of range falls back to the host DPI with
  // the refusal named, never silently.
  if (std::isfinite(dpi_scale) && dpi_scale >= 0.25f &&
      dpi_scale <= 8.0f) {
    host_dpi_ = dpi_scale;
  }
  {
    float effective = 0.0f;
    const std::string dpi_error = settings111::effective_dpi111(
        host_dpi_, settings_impl_->settings, &effective);
    if (dpi_error.empty()) {
      last_dpi_ = effective;
    } else {
      last_dpi_ = host_dpi_;
      status_message_ = dpi_error;
      last_error_ = dpi_error;
    }
  }
  if (Status status = render_viewport(device); !status.ok()) {
    last_error_ = status.error().message;
    // Keep the UI alive so the error is visible in the status bar.
  }
  ui_.begin_frame(events, display_width, display_height, last_dpi_, delta_seconds);
  if (ui_.font_atlas_dirty()) {
    // DPI changed: atlas was re-rasterized; re-upload before any
    // draw data referencing the new glyph UVs is rendered.
    std::uint32_t font_width = 0;
    std::uint32_t font_height = 0;
    const std::uint8_t* pixels = ui_.font_pixels(font_width, font_height);
    auto font = ui_renderer_.replace_font_texture(device, pixels, font_width, font_height);
    if (font.ok()) {
      ui_.set_font_texture_id(font.value());
      ui_.clear_font_atlas_dirty();
    } else {
      last_error_ = font.error().message;
    }
  }
  probe_.minimap_visible = minimap_visible_;
  if (!minimap_visible_) probe_.minimap_canvas = UiRect{};
  handle_shortcuts(input);
  // Registry visibility is the single source the View
  // menu toggles; legacy setters (set_viewport_open,
  // set_aicl_panel_visible, panel close buttons) write
  // the bools, so fold them in before the menu reads
  // the state and push the result back afterwards.
  sync_visibility_from_bools();
  build_menu_bar();
  sync_bools_from_visibility();
  // Multi-document tab bar (125th cut) in the
  // strip build_dockspace reserves below the
  // menu bar; click requests switch / close
  // through the multidoc transactions.
  build_tab_bar125();
  build_dockspace();
  if (show_hierarchy_) {
    build_hierarchy_panel();
  } else {
    probe_.hierarchy_rows.clear();
    probe_.hierarchy_hide_boxes.clear();
    probe_.hierarchy_lock_boxes.clear();
    probe_.outliner_rows_shown = 0;
  }
  if (show_inspector_) {
    build_inspector_panel();
  } else {
    probe_.details_rows_shown = 0;
  }
  build_viewport_panel(device);
  if (show_asset_browser_) {
    build_asset_panel(device);
  } else {
    probe_.asset_rows.clear();
    probe_.content_entries_shown = 0;
  }
  // Sequencer transport clock: caller-driven advance
  // with the frame delta, only while playing (paused
  // advance is a named refusal in sequencer56).
  if (panels76_state().sequencer_panel.playing()) {
    (void)panels76_state().sequencer_panel.advance(delta_seconds);
  }
  build_registry_stub_panels();
  probe_.aicl_visible = show_aicl_;
  if (show_aicl_) {
    build_aicl_panel();
  } else {
    probe_.aicl_panel = UiRect{};
    probe_.aicl_scripts_shown = 0;
  }
  if (show_history_) {
    build_history_panel();
  }
  if (minimap_visible_) {
    build_minimap_panel();
  }
  physics_clock_seconds_ += delta_seconds;
  probe_.physics_visible = physics_visible_;
  if (!physics_visible_) {
    probe_.physics_canvas = UiRect{};
    probe_.physics_window = UiRect{};
  }
  if (physics_visible_) {
    // Throttled consumer refresh: UI frame rate never drives
    // physics sampling (WF-M5-009 P2).
    physics_panel_.refresh_if_due(physics_clock_seconds_);
    build_physics_panel();
  }
  build_status_bar();
  // Toast overlay (120th cut) above the status
  // bar: the frame clock is the queue's
  // monotonic time source; expiry ticks and the
  // status-error watcher run inside the build.
  if (std::isfinite(delta_seconds) && delta_seconds > 0.0f)
    toast_clock_s_ += static_cast<double>(delta_seconds);
  build_toast_overlay120();
  // Drag-drop hover overlay (121st cut) above
  // the toast stack: zone highlight + label
  // while an OS drag hovers (real OS drag
  // NOT_VERIFIED; the entry points are
  // drag_enter121 / drag_over121 /
  // drag_leave121 / drop_files121).
  build_dragdrop_overlay121();
  // Autosave tick + recovery prompt overlay
  // (123rd cut) above the toast stack: observe
  // the live history view, write when due, draw
  // the prompt card when a recovery decision is
  // standing.
  tick_autosave123();
  build_autosave_overlay123();
  // Close-confirmation card (125th cut) above
  // the autosave prompt, under the palette.
  build_close_confirm125();
  // Command palette overlay (115th cut) floats
  // over the dock, status bar and toasts.
  build_command_palette_overlay();
  // Global find/replace overlay last (128th cut)
  // so it floats over everything, palette
  // included; while open it also owns the
  // keyboard in handle_shortcuts above.
  build_findreplace_overlay128();
  // Shortcut context for the next frame's dispatch
  // (ninety-third cut B group): the focused ImGui
  // window decides which context chords bind.
  // NavWindow is ImGui's focused-window record. Only
  // shortcut-relevant panels replace the context;
  // focusing e.g. the console or dockspace host
  // keeps the last relevant panel's context (global
  // chords bind in every context regardless).
  if (ImGuiContext* ctx = ImGui::GetCurrentContext();
      ctx != nullptr && ctx->NavWindow != nullptr &&
      ctx->NavWindow->Name != nullptr) {
    const dispatch93::ShortcutContext mapped =
        dispatch93::context_for_window_name(ctx->NavWindow->Name);
    if (mapped != dispatch93::ShortcutContext::Global) {
      shortcut_context_ = mapped;
    }
  }
  last_draw_data_ = ui_.end_frame();
  frame_built_ = true;
  frame_count_ += 1;
  previous_input_ = input;
  return ok_status();
}

Status EditorApp::render_ui(rhi::Device& device, rhi::CommandBuffer& cmd, rhi::ImageHandle target,
                            std::uint32_t width, std::uint32_t height, std::uint32_t frame_slot) {
  if (!frame_built_) {
    return make_error(ErrorCode::NotInitialized, "render_ui called before frame()");
  }
  float clear_color[4];
  theme_clear_color(ui_, clear_color);
  return ui_renderer_.render(device, cmd, static_cast<ImDrawData*>(last_draw_data_), target, width,
                             height, frame_slot, clear_color);
}

Result<RenderedImage> EditorApp::screenshot(rhi::Device& device, std::uint32_t width,
                                            std::uint32_t height) {
  if (Status status = frame(device, {}, last_input_, width, height, host_dpi_, 1.0f / 60.0f);
      !status.ok()) {
    return status.error();
  }
  float clear_color[4];
  theme_clear_color(ui_, clear_color);
  return ui_renderer_.render_offscreen(device, static_cast<ImDrawData*>(last_draw_data_), width,
                                       height, clear_color);
}

namespace {

bool pressed_edge(const InputState& now, const InputState& before, KeyCode key) {
  return now.key_down(key) && !before.key_down(key);
}

}  // namespace

// Shortcut dispatch (ninety-third cut B group): every
// pressed-edge main key becomes a dispatch93 key event
// in the current context (text field > viewport hover
// focus > last focused window, tracked in frame()).
// All 29 master-table chords route through
// dispatch93::dispatch_shortcut93; bound results and
// named refusals land in the status bar, unbound
// chords stay silent. Real key presses are
// NOT_VERIFIED headless (no DISPLAY).
void EditorApp::handle_shortcuts(const InputState& input) {
  // Global find/replace open (128th cut): the
  // keyboard belongs to the overlay, ahead of
  // the palette. Toggle chords (as bound in the
  // live table), Escape, Enter and Up/Down route
  // to the mount; typed text and Backspace belong
  // to the focused InputText field; every other
  // pressed chord is consumed and never reaches
  // dispatch93 (so Escape closes the overlay
  // instead of stopping play, Ctrl+S does not
  // save and Ctrl+Z does not undo underneath it).
  // Closing restores normal dispatch; the stored
  // shortcut context is never written here.
  if (findreplace_impl_->mount.open()) {
    findreplace128::Host128 host;
    host.jump = [this](
                    const findreplace127::Hit127& hit,
                    const findreplace128::Mount128&) {
      return jump_findreplace128(
          static_cast<int>(hit.source), hit.item_index,
          hit.item_label);
    };
    host.replace_all = [this]() {
      return replace_all_find_replace128();
    };
    using MountKey = findreplace128::MountKey128;
    MountKey key = MountKey::Other;
    bool pressed = false;
    if (pressed_edge(input, previous_input_,
                     KeyCode::Escape)) {
      key = MountKey::Escape;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::Enter)) {
      key = MountKey::Enter;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::ArrowUp)) {
      key = MountKey::Up;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::ArrowDown)) {
      key = MountKey::Down;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::Backspace)) {
      key = MountKey::Backspace;
      pressed = true;
    } else {
      for (KeyCode main_key : dispatch93::kDispatchMainKeys) {
        if (!pressed_edge(input, previous_input_, main_key))
          continue;
        pressed = true;
        dispatch93::KeyEvent93 event;
        event.ctrl = input.ctrl_down();
        event.alt = input.alt_down();
        event.shift = input.shift_down();
        event.super = input.super_down();
        event.main_key = dispatch93::main_key_name(main_key);
        const shortcuts73::LookupResult lookup =
            shortcuts73::lookup_shortcut(
                settings_impl_->settings.shortcuts,
                event.chord(),
                dispatch93::ShortcutContext::Global);
        if (lookup.found &&
            (lookup.entry.action_id ==
                 "find_replace_global" ||
             lookup.entry.action_id ==
                 "find_replace_global_alias")) {
          key = MountKey::Toggle;
        }
        break;
      }
    }
    if (pressed) {
      const findreplace128::RouteResult128 routed =
          findreplace128::route_key128(
              &findreplace_impl_->mount, key, host);
      if (!routed.ok()) {
        last_error_ = routed.error;
        status_message_ = routed.error;
        findreplace_status_ = routed.error;
      } else if (routed.action == "closed") {
        status_message_ = "Find and replace closed";
      } else if (routed.action == "jump") {
        findreplace_status_ =
            findreplace_impl_->mount.status;
      }
    }
    return;
  }
  // Command palette open (115th cut): the keyboard
  // belongs to the palette. Toggle chords (as
  // bound in the live table), Escape, Enter,
  // Up/Down and Backspace route to the mount;
  // typed text edits the query through the search
  // InputText; every other pressed chord is
  // consumed and never reaches dispatch93 (so
  // Escape closes the palette instead of stopping
  // play, Ctrl+S does not save underneath it).
  // Closing restores normal dispatch; the stored
  // shortcut context is never written here.
  if (palette_impl_->mount.open()) {
    cmdpalette114::Backends114 backends;
    backends.host = this;
    backends.actions = &palette_impl_->actions;
    backends.action_context.play = actions94_.play.mode();
    backends.action_context.has_document = true;
    backends.action_context.has_selection =
        !selection_.empty();
    const SceneObject* primary =
        document_.find(primary_selection_);
    backends.action_context.selection_locked =
        primary != nullptr && primary->locked;
    backends.action_context.document_dirty = dirty();
    backends.settings = &settings_impl_->settings;
    backends.registry = panel_registry_;
    using MountKey = cmdpalette115::MountKey115;
    MountKey key = MountKey::Other;
    bool pressed = false;
    if (pressed_edge(input, previous_input_, KeyCode::Escape)) {
      key = MountKey::Escape;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::Enter)) {
      key = MountKey::Enter;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::ArrowUp)) {
      key = MountKey::Up;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::ArrowDown)) {
      key = MountKey::Down;
      pressed = true;
    } else if (pressed_edge(input, previous_input_,
                            KeyCode::Backspace)) {
      key = MountKey::Backspace;
      pressed = true;
    } else {
      for (KeyCode main_key : dispatch93::kDispatchMainKeys) {
        if (!pressed_edge(input, previous_input_, main_key))
          continue;
        pressed = true;
        dispatch93::KeyEvent93 event;
        event.ctrl = input.ctrl_down();
        event.alt = input.alt_down();
        event.shift = input.shift_down();
        event.super = input.super_down();
        event.main_key = dispatch93::main_key_name(main_key);
        const shortcuts73::LookupResult lookup =
            shortcuts73::lookup_shortcut(
                settings_impl_->settings.shortcuts,
                event.chord(),
                dispatch93::ShortcutContext::Global);
        if (lookup.found &&
            (lookup.entry.action_id == "command_palette" ||
             lookup.entry.action_id ==
                 "command_palette_alias")) {
          key = MountKey::Toggle;
        }
        break;
      }
    }
    if (pressed) {
      const cmdpalette115::RouteResult115 routed =
          cmdpalette115::route_key115(
              &palette_impl_->mount, key, &backends);
      if (routed.action == "executed_closed") {
        apply_palette_outcome();
        status_message_ = palette_impl_->mount.status;
        palette_status_ = palette_impl_->mount.status;
      } else if (!routed.ok()) {
        last_error_ = routed.error;
        status_message_ = routed.error;
        palette_status_ = routed.error;
      } else if (routed.action == "closed") {
        status_message_ = "Command palette closed";
      }
    }
    return;
  }
  // Measure click placement keyboard (132nd cut
  // B group): while armed, the viewport focused
  // and no text field wanting input, Escape
  // cancels/disarm and Enter finishes, consumed
  // here so Escape does not also dispatch the
  // global stop_play chord. The find-replace and
  // palette overlays above keep priority (they
  // return before this point).
  if (measure_impl_->click.armed && viewport_focused_ &&
      !ui_.wants_text_input()) {
    if (pressed_edge(input, previous_input_,
                     KeyCode::Escape)) {
      (void)cancel_measure_click132();
      return;
    }
    if (pressed_edge(input, previous_input_, KeyCode::Enter)) {
      (void)finish_measure_click132();
      return;
    }
  }
  dispatch93::ShortcutContext context = shortcut_context_;
  if (viewport_focused_) {
    context = dispatch93::ShortcutContext::Viewport;
  }
  if (ui_.wants_text_input()) {
    context = dispatch93::ShortcutContext::TextEdit;
  }
  for (KeyCode key : dispatch93::kDispatchMainKeys) {
    if (!pressed_edge(input, previous_input_, key)) {
      continue;
    }
    dispatch93::KeyEvent93 event;
    event.ctrl = input.ctrl_down();
    event.alt = input.alt_down();
    event.shift = input.shift_down();
    event.super = input.super_down();
    event.main_key = dispatch93::main_key_name(key);
    if (event.main_key.empty()) {
      continue;
    }
    (void)dispatch_shortcut_event(event, context);
  }
}

dispatch93::DispatchResult93 EditorApp::dispatch_shortcut_event(
    const dispatch93::KeyEvent93& event,
    dispatch93::ShortcutContext context) {
  // Rebound table dispatched (111th cut): the
  // settings model's shortcuts, coverage-checked,
  // instead of the shortcuts73 default table.
  const dispatch93::DispatchResult93 result =
      settings111::dispatch_rebound111(
          settings_impl_->settings, event, context, this);
  last_shortcut_dispatch_ = result;
  if (result.outcome != dispatch93::DispatchOutcome::NotBound &&
      !result.message.empty()) {
    status_message_ = result.message;
    if (!result.executed()) {
      last_error_ = result.message;
    }
  }
  return result;
}

namespace {

dispatch93::DispatchResult93 shortcut_executed(
    const std::string& action_id, const std::string& message) {
  dispatch93::DispatchResult93 result;
  result.outcome = dispatch93::DispatchOutcome::Executed;
  result.action_id = action_id;
  result.message = message;
  return result;
}

dispatch93::DispatchResult93 shortcut_refused(
    const std::string& action_id, const std::string& message) {
  dispatch93::DispatchResult93 result;
  result.outcome = dispatch93::DispatchOutcome::RefusedNamed;
  result.action_id = action_id;
  result.message = message;
  return result;
}

}  // namespace

// ---------------------------------------------------------------------------
// Actions94 backends (ninety-fourth cut B group): the
// eight actions dispatch93 refused for lack of a
// backend, executed through editor_actions94.h. The
// native file dialog does not exist yet (NOT_VERIFIED);
// save-as/import run their dialog data-layer sessions,
// driven programmatically here and by a future dialog.
// Play/stop drive the PlayMode state machine plus the
// sequencer transport; no PIE runtime simulates the
// game (NOT_VERIFIED).
// ---------------------------------------------------------------------------

std::string EditorApp::write_save_as_plan(
    const actions94::SaveAsPlan& plan) {
  if (!plan.directory.empty()) {
    if (Status status = fs::ensure_directory(plan.directory);
        !status.ok()) {
      last_error_ = status.error().message;
      return last_error_;
    }
  }
  // Atomic write of the real serialized scene document
  // (core tmp+fsync+rename), same writer as save_project.
  if (Status status = fs::write_text_file_atomic(
          plan.path, document_to_json(document_));
      !status.ok()) {
    last_error_ = status.error().message;
    return last_error_;
  }
  if (const std::string error = actions94_.save_as.mark_written(plan);
      !error.empty()) {
    last_error_ = error;
    return error;
  }
  const std::string scenes_dir = fs::join_path(project_root_, "scenes");
  if (plan.directory == scenes_dir) {
    // The new file becomes the project's scene: future
    // Ctrl+S saves here, and the document is clean.
    project_info_.default_scene = plan.file_name;
    if (std::find(project_info_.scenes.begin(),
                  project_info_.scenes.end(),
                  plan.file_name) == project_info_.scenes.end()) {
      project_info_.scenes.push_back(plan.file_name);
    }
    mark_saved();
    status_message_ = "Saved as '" + plan.path + "'";
  } else {
    // External copy: the project scene is untouched, so
    // the dirty state honestly stays as it was.
    status_message_ = "Saved copy to '" + plan.path +
                      "' (project scene unchanged)";
  }
  last_error_.clear();
  return "";
}

std::string EditorApp::save_scene_as_confirm(
    const std::string& path, bool overwrite_confirmed) {
  if (!has_project_) return "SaveAsNoProjectOpen";
  const actions94::SaveAsPlan plan = actions94_.save_as.confirm(
      path, fs::file_exists(path), overwrite_confirmed);
  if (!plan.ok()) {
    last_error_ = plan.error;
    return plan.error;
  }
  return write_save_as_plan(plan);
}

std::string EditorApp::confirm_save_as_overwrite() {
  if (!has_project_) return "SaveAsNoProjectOpen";
  const actions94::SaveAsPlan plan =
      actions94_.save_as.confirm_overwrite(
          fs::file_exists(actions94_.save_as.pending_path()));
  if (!plan.ok()) {
    last_error_ = plan.error;
    return plan.error;
  }
  return write_save_as_plan(plan);
}

std::string EditorApp::cancel_save_as() {
  const actions94::ActionResult94 result = actions94_.save_as.cancel();
  if (!result.ok()) return result.error;
  status_message_ = result.message;
  return "";
}

import55::EnqueueResult EditorApp::enqueue_import(
    const std::string& source_path, const std::string& dest_folder,
    import55::PackManifest manifest) {
  std::set<std::string> existing;
  for (const auto& [asset_id, record] : manifest_.records()) {
    (void)asset_id;
    existing.insert(record.relative_path);
  }
  for (const AssetFileInfo& info : asset_scan_cache_) {
    existing.insert(info.relative_path);
  }
  actions94_.import.queue().set_existing_paths(std::move(existing));
  return actions94_.import.enqueue(source_path, dest_folder,
                                   std::move(manifest));
}

actions94::ImportDrainResult EditorApp::process_import_queue() {
  actions94::ImportDrainResult result = actions94_.import.drain();
  if (result.ok()) {
    status_message_ = result.message;
    asset_scan_dirty_ = true;
  } else {
    last_error_ = result.error;
  }
  return result;
}

namespace {

// Outliner objects in traversal order + Content paths
// (manifest records and the asset scan cache) for the
// actions94 find session.
void collect_find_data(const EditorDocument& document,
                       const AssetManifest& manifest,
                       std::vector<SceneObject>& objects,
                       std::vector<std::string>& content_paths) {
  for (ObjectId id : document.traversal_order()) {
    if (const SceneObject* object = document.find(id)) {
      objects.push_back(*object);
    }
  }
  std::set<std::string> seen;
  for (const auto& [asset_id, record] : manifest.records()) {
    (void)asset_id;
    if (seen.insert(record.relative_path).second) {
      content_paths.push_back(record.relative_path);
    }
  }
}

}  // namespace

std::string EditorApp::locate_find_match() {
  const actions94::FindMatch* match = actions94_.find.current();
  if (match == nullptr) {
    return "FindNoMatches:query=" + actions94_.find.query();
  }
  if (match->kind == actions94::FindKind::Outliner) {
    const SceneObject* object = document_.find(match->object_id);
    if (object == nullptr) {
      return "FindMatchStale:object=" + match->name +
             ":no_longer_in_document";
    }
    select(match->object_id, false);
    camera_.target = object_world_position(match->object_id);
    show_hierarchy_ = true;
    status_message_ = actions94_.find.describe_current() +
                      " (selected, camera focused)";
    return "";
  }
  show_asset_browser_ = true;
  focus_asset_search_ = true;
  std::snprintf(asset_search_, sizeof(asset_search_), "%s",
                actions94_.find.query().c_str());
  for (const auto& [asset_id, record] : manifest_.records()) {
    if (record.relative_path == match->path) {
      selected_asset_ = asset_id;
      break;
    }
  }
  status_message_ = actions94_.find.describe_current() +
                    " (content search focused)";
  return "";
}

std::string EditorApp::set_find_query(const std::string& query) {
  std::vector<SceneObject> objects;
  std::vector<std::string> content_paths;
  collect_find_data(document_, manifest_, objects,
                    content_paths);
  for (const AssetFileInfo& info : asset_scan_cache_) {
    if (std::find(content_paths.begin(), content_paths.end(),
                  info.relative_path) == content_paths.end()) {
      content_paths.push_back(info.relative_path);
    }
  }
  const actions94::ActionResult94 result =
      actions94_.find.set_query(query, objects, content_paths);
  if (!result.ok()) {
    last_error_ = result.error;
    return result.error;
  }
  return locate_find_match();
}

// Host side of dispatch93: real/panel actions execute
// through the same paths as the menus and panels;
// state-dependent impossibilities refuse by name.
// Ninety-fourth cut B group: the eight formerly
// no-backend actions execute through the actions94
// backends above; their state-dependent refusals are
// named by those backends.
dispatch93::DispatchResult93 EditorApp::execute_shortcut_action(
    const std::string& action_id) {
  const auto refused = [&action_id](const std::string& why) {
    return shortcut_refused(
        action_id,
        "ShortcutRefused:action=" + action_id + ":" + why);
  };
  if (action_id == "save_scene") {
    if (!has_project_) return refused("no_project_open");
    if (Status status = save_project(); !status.ok())
      return refused(status.error().message);
    return shortcut_executed(action_id, "Saved");
  }
  if (action_id == "open_scene") {
    if (!has_project_)
      return refused("no_project_open:no_file_dialog_backend");
    if (dirty())
      return refused("unsaved_changes_would_be_lost");
    if (Status status = open_project(project_root_); !status.ok())
      return refused(status.error().message);
    return shortcut_executed(
        action_id, "Reopened project '" + project_info_.name +
                       "' (no file dialog backend)");
  }
  if (action_id == "new_scene") {
    if (has_project_) return refused("project_already_open");
    if (Status status =
            new_project("weftforge_project", "Untitled Project");
        !status.ok())
      return refused(status.error().message);
    return shortcut_executed(action_id, "New project created");
  }
  if (action_id == "undo") {
    if (!can_undo()) return refused("nothing_to_undo");
    if (Status status = undo(); !status.ok())
      return refused(status.error().message);
    return shortcut_executed(action_id, "Undo");
  }
  if (action_id == "redo" || action_id == "redo_alt") {
    if (!can_redo()) return refused("nothing_to_redo");
    if (Status status = redo(); !status.ok())
      return refused(status.error().message);
    return shortcut_executed(action_id, "Redo");
  }
  if (action_id == "command_palette" ||
      action_id == "command_palette_alias") {
    // 115th cut: both chords toggle the mounted
    // overlay (was: actions panel, no backend).
    const bool was_open = command_palette_open();
    const std::string error = toggle_command_palette();
    if (!error.empty()) return refused(error);
    return shortcut_executed(
        action_id, was_open ? "Command palette closed"
                            : "Command palette opened");
  }
  if (action_id == "find_replace_global" ||
      action_id == "find_replace_global_alias") {
    // 128th cut: both H chords toggle the mounted
    // overlay over the real corpus.
    const bool was_open = find_replace_open128();
    const std::string error = toggle_find_replace128();
    if (!error.empty()) return refused(error);
    return shortcut_executed(
        action_id,
        was_open ? "Find and replace closed"
                 : "Find and replace opened");
  }
  {
    bool is_save = false;
    const int bookmark_slot =
        camerabookmark130::slot_for_action130(action_id,
                                              &is_save);
    if (bookmark_slot != 0) {
      // 130th cut: Ctrl+digit jumps the live
      // viewport camera to the slot viewpoint;
      // Ctrl+Shift+digit saves the current
      // viewpoint into the slot. Refusals (empty
      // slot, invalid camera) are named.
      const std::string error =
          is_save
              ? save_camera_bookmark_slot130(bookmark_slot)
              : jump_camera_bookmark_slot130(bookmark_slot);
      if (!error.empty()) return refused(error);
      return shortcut_executed(action_id, status_message_);
    }
  }
  if (action_id == "toggle_console") {
    const bool next = !registry_panel_visible("console_log");
    const std::string error =
        set_registry_panel_visible("console_log", next);
    if (!error.empty()) return refused(error);
    return shortcut_executed(
        action_id, next ? "Console log shown" : "Console log hidden");
  }
  if (action_id == "gizmo_move") {
    gizmo_mode_ = GizmoMode::Translate;
    return shortcut_executed(action_id, "Gizmo: Translate");
  }
  if (action_id == "gizmo_rotate") {
    gizmo_mode_ = GizmoMode::Rotate;
    return shortcut_executed(action_id, "Gizmo: Rotate");
  }
  if (action_id == "gizmo_scale") {
    gizmo_mode_ = GizmoMode::Scale;
    return shortcut_executed(action_id, "Gizmo: Scale");
  }
  if (action_id == "focus_selection") {
    const SceneObject* object = document_.find(primary_selection_);
    if (object != nullptr) {
      camera_.target = object_world_position(primary_selection_);
      return shortcut_executed(action_id,
                               "Focused '" + object->name + "'");
    }
    if (viewport_scene_ != nullptr) {
      camera_.frame_bounds(viewport_scene_->bounds_min,
                           viewport_scene_->bounds_max);
      return shortcut_executed(action_id, "Framed viewport bounds");
    }
    return refused("no_selection_and_no_viewport_scene");
  }
  if (action_id == "delete_actor" ||
      action_id == "delete_outliner") {
    if (selection_.empty()) return refused("empty_selection");
    if (Status status = delete_selected(); !status.ok())
      return refused(status.error().message);
    return shortcut_executed(action_id, "Deleted selection");
  }
  if (action_id == "duplicate_actor") {
    const SceneObject* object = document_.find(primary_selection_);
    if (object == nullptr) return refused("empty_selection");
    const SceneObject copy = *object;
    auto created = create_object(copy.name + " Copy", copy.parent);
    if (!created.ok()) return refused(created.error().message);
    if (Status status = set_transform(created.value(), copy.transform);
        !status.ok())
      return refused(status.error().message);
    if (Status status =
            set_components(created.value(), copy.components);
        !status.ok())
      return refused(status.error().message);
    if (Status status =
            set_visibility(created.value(), copy.hidden, copy.locked);
        !status.ok())
      return refused(status.error().message);
    select(created.value(), false);
    return shortcut_executed(action_id,
                             "Duplicated '" + copy.name + "'");
  }
  if (action_id == "select_all_actors") {
    selection_.clear();
    const std::vector<ObjectId> order = document_.traversal_order();
    for (ObjectId id : order) {
      selection_.insert(id);
    }
    primary_selection_ =
        order.empty() ? kInvalidObjectId : order.back();
    return shortcut_executed(
        action_id,
        "Selected " + std::to_string(selection_.size()) + " object(s)");
  }
  if (action_id == "rename_actor") {
    const SceneObject* object = document_.find(primary_selection_);
    if (object == nullptr) return refused("empty_selection");
    show_hierarchy_ = true;
    renaming_id_ = primary_selection_;
    std::snprintf(rename_buffer_, sizeof(rename_buffer_), "%s",
                  object->name.c_str());
    return shortcut_executed(action_id,
                             "Renaming '" + object->name + "'");
  }
  if (action_id == "search_content") {
    show_asset_browser_ = true;
    focus_asset_search_ = true;
    return shortcut_executed(action_id, "Content search focused");
  }
  if (action_id == "compile_graph") {
    Panels77State& state77 = panels77_state();
    const std::string validation = state77.blueprint_graph.validate();
    if (!validation.empty()) return refused(validation);
    const blueprint56::OrderResult order =
        state77.blueprint_graph.execution_order();
    if (!order.ok()) return refused(order.error);
    return shortcut_executed(
        action_id,
        "Graph validated: " + std::to_string(order.order.size()) +
            " node(s) in execution order (no codegen backend)");
  }
  if (action_id == "sequencer_play") {
    Panels76State& state76 = panels76_state();
    const std::string error = state76.sequencer_panel.playing()
                                  ? state76.sequencer_panel.pause()
                                  : state76.sequencer_panel.play();
    if (!error.empty()) return refused(error);
    return shortcut_executed(
        action_id, state76.sequencer_panel.playing()
                       ? "Sequencer playing"
                       : "Sequencer paused");
  }
  // --- Actions94 backends (ninety-fourth cut B) -------
  if (action_id == "save_scene_as") {
    if (!has_project_) return refused("no_project_open");
    const std::string current = fs::join_path(
        fs::join_path(project_root_, "scenes"),
        project_info_.default_scene);
    const actions94::ActionResult94 result =
        actions94_.save_as.begin(current);
    if (!result.ok()) return refused(result.error);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "play_in_editor") {
    if (!has_project_) return refused("no_project_open");
    const actions94::ActionResult94 result =
        actions94_.play.play(panels76_state().sequencer_panel);
    if (!result.ok()) return refused(result.error);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "stop_play") {
    const actions94::ActionResult94 result =
        actions94_.play.stop(panels76_state().sequencer_panel);
    if (!result.ok()) return refused(result.error);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "import_content") {
    if (actions94_.import.summary().queued > 0) {
      const actions94::ImportDrainResult drained =
          process_import_queue();
      if (!drained.ok()) return refused(drained.error);
      return shortcut_executed(action_id, drained.message);
    }
    const actions94::ActionResult94 result =
        actions94_.import.begin();
    if (!result.ok()) return refused(result.error);
    (void)set_registry_panel_visible("content_import", true);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "add_node") {
    const actions94::AddNodeResult result =
        actions94_.palette.add(panels77_state().blueprint_graph);
    if (!result.ok()) return refused(result.error);
    (void)set_registry_panel_visible("node_graph", true);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "sequencer_keyframe") {
    const actions94::KeyframeResult result =
        actions94::add_keyframe_at_playhead(
            panels76_state().sequencer_panel,
            actions94_.keyframe_channel);
    if (!result.ok()) return refused(result.error);
    return shortcut_executed(action_id, result.message);
  }
  if (action_id == "find_in_text") {
    if (actions94_.find.query().empty()) {
      // Seed from the visible search fields when the
      // user already typed one; otherwise open the find
      // session awaiting a query.
      const std::string seed = hierarchy_filter_[0] != '\0'
                                   ? hierarchy_filter_
                                   : asset_search_;
      if (!seed.empty()) {
        if (const std::string error = set_find_query(seed);
            !error.empty())
          return refused(error);
        return shortcut_executed(action_id, status_message_);
      }
      const actions94::ActionResult94 result =
          actions94_.find.begin();
      if (!result.ok()) return refused(result.error);
      return shortcut_executed(action_id, result.message);
    }
    std::vector<SceneObject> objects;
    std::vector<std::string> content_paths;
    collect_find_data(document_, manifest_, objects, content_paths);
    for (const AssetFileInfo& info : asset_scan_cache_) {
      if (std::find(content_paths.begin(), content_paths.end(),
                    info.relative_path) == content_paths.end()) {
        content_paths.push_back(info.relative_path);
      }
    }
    if (const actions94::ActionResult94 refreshed =
            actions94_.find.refresh(objects, content_paths);
        !refreshed.ok())
      return refused(refreshed.error);
    const actions94::ActionResult94 result = actions94_.find.next();
    if (!result.ok()) return refused(result.error);
    if (const std::string error = locate_find_match();
        !error.empty())
      return refused(error);
    return shortcut_executed(action_id, status_message_);
  }
  if (action_id == "reset_details") {
    const SceneObject* object = document_.find(primary_selection_);
    if (object == nullptr) return refused("empty_selection");
    if (!actions94_.details_focus.set())
      return refused(
          "ResetDetailsNoFocusedField:focus_a_details_field_first");
    const actions94::ResetPlan plan = actions94::plan_reset_details(
        *object, actions94_.details_focus.component,
        actions94_.details_focus.field);
    if (!plan.ok()) return refused(plan.error);
    Status status = ok_status();
    switch (plan.apply_kind) {
      case actions94::ResetApplyKind::Transform:
        status = set_transform(object->id, plan.transform);
        break;
      case actions94::ResetApplyKind::Components:
        status = set_components(object->id, plan.components);
        break;
      case actions94::ResetApplyKind::Visibility:
        status = set_visibility(object->id, plan.hidden, plan.locked);
        break;
    }
    if (!status.ok()) return refused(status.error().message);
    return shortcut_executed(action_id, plan.message);
  }
  const dispatch93::CoverageEntry93* coverage =
      dispatch93::coverage_for(action_id);
  if (coverage != nullptr &&
      coverage->backend ==
          dispatch93::DispatchBackend::NoBackendRefused) {
    return shortcut_refused(
        action_id, "ShortcutNoBackendRefused:action=" + action_id +
                       ":" + coverage->note);
  }
  return refused("unknown_action");
}

// ---------------------------------------------------------------------------
// Panels
// ---------------------------------------------------------------------------

// Real DockSpace (vendored ImGui docking branch). Initial layout
// zone ratios come from the editor_shell zone model
// (shuttleforge_current_layout) with the pre-docking
// pixel sizes at dpi=1; window-to-zone assignment is
// seeded from the panel registry model
// (editor_window75: default visible set = the five
// implemented windows, all 67 app-registry panels
// pre-docked, settings and undo history included);
// afterwards panels drag/dock/tab-merge freely. The seed is
// rebuilt only on first frame or DPI change. Ninety-third
// cut B group: when the host enabled ini persistence and
// ImGui restored a dock tree from its versioned ini, the
// restored tree wins over the seed on the first frame;
// a loaded layout's ratios (scaled by DPI) drive reseeds.
// A DPI-change reseed still replaces user dock
// arrangement with the layout ratios -- named limit.
// Headless/scripted runs keep the deterministic seed.
void EditorApp::build_dockspace() {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float menu_height = ImGui::GetFrameHeight();
  const float status_height = 24.0f * last_dpi_;
  // The multidoc125 tab bar owns the strip
  // directly under the menu bar (125th cut).
  const float tab_bar_height =
      multidoc125::kTabBarHeight125;
  const ImVec2 pos(0.0f, menu_height + tab_bar_height);
  const ImVec2 size(display.x, std::max(display.y - menu_height - tab_bar_height - status_height, 1.0f));
  probe_.dockspace = UiRect{pos.x, pos.y, size.x, size.y, true};
  ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
  ImGui::SetNextWindowSize(size, ImGuiCond_Always);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
                                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoBringToFrontOnFocus |
                                 ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoDocking;
  ImGui::Begin("##wf_dockspace_host", nullptr, flags);
  const ImGuiID dock_id = ImGui::GetID("wf_editor_dockspace");
  if (!dock_layout_built_ || dock_layout_dpi_ != last_dpi_) {
    const bool first_build = !dock_layout_built_;
    dock_layout_built_ = true;
    dock_layout_dpi_ = last_dpi_;
    // ini-restored dock tree (ninety-third cut B
    // group): keep the user's arrangement instead of
    // reseeding over it.
    ImGuiDockNode* restored =
        first_build && ini_startup_.persistence_active()
            ? ImGui::DockBuilderGetNode(dock_id)
            : nullptr;
    if (restored != nullptr && restored->ChildNodes[0] != nullptr) {
      ImGui::DockBuilderSetNodeSize(dock_id, size);
      ImGui::DockBuilderFinish(dock_id);
    } else {
    ImGui::DockBuilderRemoveNode(dock_id);
    ImGui::DockBuilderAddNode(dock_id, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dock_id, size);
    // Loaded layout ratios (DPI-scaled) when ini
    // persistence is active; the established pixel
    // seed otherwise. seeded_layout93's params make
    // the two agree at 1280x720, dpi=1.
    const bool use_layout_ratios =
        ini_startup_.persistence_active();
    const shell::LayoutParams& params = current_layout_.params;
    const float bottom_ratio = std::clamp(
        use_layout_ratios ? params.bottom_ratio * last_dpi_
                          : 220.0f * last_dpi_ / size.y,
        0.05f, 0.8f);
    ImGuiID center = dock_id;
    ImGuiID bottom = 0;
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, bottom_ratio, &bottom, &center);
    const float left_ratio = std::clamp(
        use_layout_ratios ? params.left_ratio * last_dpi_
                          : 300.0f * last_dpi_ / size.x,
        0.05f, 0.8f);
    ImGuiID left = 0;
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, left_ratio, &left, &center);
    const float right_ratio = std::clamp(
        use_layout_ratios
            ? params.right_ratio * last_dpi_
            : 340.0f * last_dpi_ /
                  std::max(size.x - 300.0f * last_dpi_, 1.0f),
        0.05f, 0.8f);
    ImGuiID right = 0;
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, right_ratio, &right, &center);
    // Bottom row: Content Browser / AICL split
    // (layout bottom_split; 72% in the seed).
    const float bottom_right_ratio = std::clamp(
        use_layout_ratios ? 1.0f - params.bottom_split : 0.28f,
        0.05f, 0.95f);
    ImGuiID bottom_right = 0;
    ImGuiID bottom_left = bottom;
    ImGui::DockBuilderSplitNode(bottom, ImGuiDir_Right, bottom_right_ratio, &bottom_right, &bottom_left);
    // Seed from the registry model (seventy-fifth
    // cut): the default visible set is the five
    // implemented windows in their established zones
    // (Hierarchy left, Inspector right, Viewport
    // center, Asset Browser bottom-left, AICL
    // bottom-right); every other registry panel is
    // pre-docked as a tab in its category zone so
    // toggling it on in the View menu opens it there
    // instead of floating.
    const window75::DockSeed seed =
        window75::build_dock_seed(panel_registry_, window75::default_visibility());
    for (const window75::DockSeedEntry& entry : seed.entries) {
      ImGuiID node = center;
      switch (entry.zone) {
        case window75::DockZone::Left: node = left; break;
        case window75::DockZone::Right: node = right; break;
        case window75::DockZone::Center: node = center; break;
        case window75::DockZone::BottomLeft: node = bottom_left; break;
        case window75::DockZone::BottomRight: node = bottom_right; break;
      }
      ImGui::DockBuilderDockWindow(entry.window_title.c_str(), node);
    }
    ImGui::DockBuilderFinish(dock_id);
    }
  }
  ImGui::DockSpace(dock_id, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
  ImGui::End();
  ImGui::PopStyleVar(3);
}

void EditorApp::build_aicl_panel() {
  probe_.aicl_panel = UiRect{};
  probe_.aicl_scripts_shown = 0;
  if (ImGui::Begin("AICL", &show_aicl_, ImGuiWindowFlags_NoCollapse)) {
    const ImVec2 pos = ImGui::GetWindowPos();
    probe_.aicl_panel =
        UiRect{pos.x, pos.y, ImGui::GetWindowWidth(), ImGui::GetWindowHeight(), true};
    if (aicl_console_ != nullptr) {
      // Attached console registry: host owns polling/execution;
      // the panel renders rows + summary + log tail only.
      const auto rows = panels::aicl_rows_from_console(aicl_console_->rows());
      const shell::AiclPanelModel model = panels::aicl_model_from_console(*aicl_console_);
      probe_.aicl_scripts_shown = rows.size();
      ImGui::Text("Console registry: %zu script(s)", rows.size());
      for (const panels::AiclPanelRow& row : rows) {
        ImGui::Separator();
        ImGui::Text("%s  [%s]  v%llu", row.name.c_str(),
                    shell::aicl_status_name(row.status),
                    static_cast<unsigned long long>(row.version));
        ImGui::TextDisabled("%s", row.script_path.c_str());
        if (!row.outcome.empty()) {
          ImGui::TextDisabled("%s", row.message.c_str());
        }
        for (const std::string& line : row.log_tail) {
          ImGui::TextDisabled("%s", line.c_str());
        }
      }
      if (!model.log.empty()) {
        ImGui::Separator();
        ImGui::TextDisabled("%s", model.log.back().c_str());
      }
    } else {
      // No registry attached: scripts discovered in the asset
      // scan, listed Unloaded and never executed by the panel.
      const std::vector<shell::ContentEntry> entries =
          panels::content_merged(asset_scan_cache_, manifest_);
      const shell::AiclPanelModel model = panels::aicl_model_from_content(entries);
      probe_.aicl_scripts_shown = model.scripts.size();
      ImGui::TextDisabled("No console registry attached");
      for (const shell::AiclScriptEntry& script : model.scripts) {
        ImGui::Text("%s  [%s]", script.path.c_str(),
                    shell::aicl_status_name(script.status));
      }
      if (model.scripts.empty()) {
        ImGui::TextDisabled("(no .aicl/.aijs scripts in project)");
      }
    }
    ImGui::Separator();
    ImGui::TextDisabled("Online AI: %s (A3 not authorized)",
                        shell::AiclPanelModel{}.authorize_online().c_str());
    // Eighty-first cut: the scriptvm67 document drawn
    // as a section of this already-implemented AICL
    // window (script_vm is not double-submitted as a
    // second window and not counted again).
    ImGui::Separator();
    Panels81State& state81 = panels81_state();
    (void)panels81::draw_script_vm_section(
        &state81.script_vm, &state81.script_vm_panel);
  }
  ImGui::End();
}

// ---------------------------------------------------------------------------
// Registry panels (seventy-fifth cut, extended by the
// seventy-sixth, seventy-seventh, seventy-eighth,
// seventy-ninth, eightieth, eighty-first,
// eighty-second, eighty-third, eighty-fourth,
// eighty-fifth and eighty-sixth):
// View menu over the 67-panel app registry, docking seed
// from the same model, sixty panels rendered
// for real by
// editor_panels76 (Outliner/Details/Content Browser/
// Console/Sequencer), editor_panels77 (Blueprint/
// Material Editor/Niagara System/Landscape/Animation
// Blueprint), editor_panels78 (Lighting/Physics/
// Audio/Input Mapping/Weather), editor_panels79
// (Vehicle/Quest / Dialogue/Ecology / Foliage/
// Building/Replay / Photo Mode) and editor_panels80
// (Character Skeleton/Cloth / Rope/Destruction/World
// Streaming/PCG Scatter) and editor_panels81
// (Terrain Erosion/Water Bodies/Post Processing/Font
// Text, plus the Script VM document as a section of
// the AICL window) and editor_panels82
// (Achievements / Profile/Accessibility/Mobile Touch
// Layout/XR Comfort / Display/Cloud Save/Telemetry /
// Crash) and editor_panels83 (Hot Update Packages/
// Mod Manifests/ADNL Character/Character Assets
// (VRM)/Behaviour Tree/UI Editor) and
// editor_panels84 (AI Assistant/Navmesh Bake/
// Prefab/Editor Shell Layout/Panel Data Adapters/
// Layout Persistence/Menu Toolbar Actions) and
// editor_panels85 (CJK font gap plan/Localization/
// Build packaging/Network session/Scene document/
// Save slots/Plugin manifests) and
// editor_panels86 (Profiler/Version control/Viewport
// scene wiring/Viewport camera/Multi viewport
// layout) over their data layers, plus the
// settings panel (111th cut, editor_settings111)
// over the unified settings model, the undo
// history panel (117th cut,
// editor_undohistory117) over the live command
// timeline and the recent files / project browser
// panel (118th cut, editor_recent118) over the
// session recent list. With the five
// window75 windows that is all 68 app-registry
// panels rendered for real; no labelled data-layer
// stub remains (the fallback below is defensive
// only and submits nothing).
// Real-window GUI rendering is NOT_VERIFIED (no
// DISPLAY on the VM); nothing here claims otherwise.
// ---------------------------------------------------------------------------

void EditorApp::sync_visibility_from_bools() {
  const auto fold = [this](const char* panel_id, bool visible) {
    // Implemented ids are known-good; a refusal here
    // would mean the registry changed under us, in
    // which case the state stays as-is and the menu
    // model reports the error through probe counts.
    (void)window75::set_visible(panel_registry_, &panel_visibility_, panel_id, visible);
  };
  fold("outliner_drag", show_hierarchy_);
  fold("details_extract", show_inspector_);
  fold("viewport_panel", viewport_open_);
  fold("content_thumb", show_asset_browser_);
  fold("script_vm", show_aicl_);
  // One visibility state (111th cut): the
  // settings model mirrors the dock state.
  sync_settings_visibility();
}

void EditorApp::sync_bools_from_visibility() {
  show_hierarchy_ = window75::is_visible(panel_visibility_, "outliner_drag");
  show_inspector_ = window75::is_visible(panel_visibility_, "details_extract");
  viewport_open_ = window75::is_visible(panel_visibility_, "viewport_panel");
  show_asset_browser_ = window75::is_visible(panel_visibility_, "content_thumb");
  show_aicl_ = window75::is_visible(panel_visibility_, "script_vm");
}

std::string EditorApp::set_registry_panel_visible(const std::string& panel_id, bool visible) {
  // Through the settings model (111th cut) so the
  // layout checkboxes, View menu and close
  // buttons share one transactional state.
  SettingsImpl111& impl = *settings_impl_;
  settings110::EditorSettings110 candidate = impl.settings;
  candidate.visibility = panel_visibility_;
  const std::string error = settings110::set_panel_visible110(
      &candidate, panel_id, visible, panel_registry_);
  if (!error.empty()) {
    last_error_ = error;
    status_message_ = error;
    return error;
  }
  impl.settings = std::move(candidate);
  panel_visibility_ = impl.settings.visibility;
  sync_bools_from_visibility();
  return "";
}

void EditorApp::build_registry_stub_panels() {
  probe_.content_browser = UiRect{};
  probe_.registry_panels_total = panel_registry_.panels.size();
  probe_.registry_panels_visible = window75::visible_count(panel_visibility_);
  probe_.registry_stub_panels_submitted = 0;
  probe_.settings_panel_rows = 0;
  probe_.undo_history_visible = undo_history_panel_visible();
  probe_.undo_history_cursor = undo_history_cursor();
  probe_.undo_history_total = undo_history_total();
  probe_.undo_history_rows = 0;
  probe_.undo_history_branch_rows = 0;
  probe_.undo_history_branches =
      undo_history_branch_count();
  probe_.undo_history_retained =
      undo_history_retained_count();
  probe_.recent_visible = recent_panel_visible();
  sync_recent_probe119();
  probe_.recent_rows = 0;
  probe_.browser_files = browser_file_count();
  probe_.browser_scenes = recent_impl_->browser.scene_count;
  probe_.browser_scripts = recent_impl_->browser.script_count;
  probe_.browser_assets = recent_impl_->browser.asset_count;
  probe_.browser_marker_found = browser_marker_found();
  Panels76State& state = panels76_state();
  // Console ring feed: real editor status/error
  // changes only, each pushed once when it changes.
  if (!state.console_attached) {
    state.console_attached = true;
    (void)state.console_log.push(LogLevel::Info, "editor",
                                 "console panel attached");
    state.last_status = status_message_;
    state.last_error = last_error_;
  }
  if (status_message_ != state.last_status) {
    state.last_status = status_message_;
    (void)state.console_log.push(LogLevel::Info, "editor",
                                 status_message_);
  }
  if (!last_error_.empty() && last_error_ != state.last_error) {
    state.last_error = last_error_;
    (void)state.console_log.push(LogLevel::Error, "editor",
                                 last_error_);
  }
  for (const registry73::PanelEntry& entry :
       window75::stub_panels(panel_registry_, panel_visibility_)) {
    const std::string title = window75::window_title(entry);
    // Seventy-sixth cut: five panels render for real
    // from their data layers; the rest stay labelled
    // stubs and are the only ones counted as such.
    if (panels76::is_rendered76(entry.panel_id)) {
      bool open = true;
      if (entry.panel_id == "selection_details") {
        std::set<std::uint64_t> selected;
        for (ObjectId id : selection_) {
          selected.insert(panels::encode_object(id));
        }
        const panels76::OutlinerResult result = panels76::draw_outliner(
            title.c_str(), &state.outliner,
            panels::outliner_from_document(document_), selected);
        open = result.draw.open;
        if (result.clicked_id != 0) {
          for (ObjectId id : document_.traversal_order()) {
            if (panels::encode_object(id) == result.clicked_id) {
              select(id, false);
              break;
            }
          }
        }
      } else if (entry.panel_id == "details_writeback") {
        selection54::SelectionState selection;
        std::vector<ObjectId> ids;
        for (ObjectId id : document_.traversal_order()) {
          if (selection_.count(id) > 0) ids.push_back(id);
        }
        (void)selection54::set_selection(selection, ids);
        selection54::SelectionDetailsLink link;
        const selection54::DetailsRefresh refresh =
            link.refresh(selection, document_.objects(), document_revision_);
        open = panels76::draw_details(title.c_str(), refresh, can_undo(),
                                      can_redo())
                   .open;
      } else if (entry.panel_id == "content_import") {
        const bool scan_was_dirty_138 = asset_scan_dirty_;
        if (asset_scan_dirty_) {
          scan_assets();
        }
        // 137th cut: sync the asset reference
        // graph section's node set from the
        // manifest; assets referenced by scene
        // document objects are entry roots so
        // they are not reported as orphans.
        // Edges survive the sync; the 138th cut
        // extracts them from text asset files
        // below whenever the scan was dirty.
        {
          std::set<AssetId> scene_referenced;
          for (const auto& object_entry : document_.objects()) {
            const Components& components =
                object_entry.second.components;
            if (components.mesh &&
                components.mesh->asset.valid())
              scene_referenced.insert(components.mesh->asset);
            if (components.material &&
                components.material->asset.valid())
              scene_referenced.insert(
                  components.material->asset);
          }
          std::vector<assetrefs137::Node137> ref_nodes;
          for (const auto& record_entry : manifest_.records()) {
            const AssetRecord& record = record_entry.second;
            assetrefs137::Node137 node;
            node.id = record.id.to_string();
            node.path = record.relative_path;
            node.kind = shell::lower_ascii(shell::asset_kind_name(
                panels::map_asset_kind(record.kind,
                                       record.relative_path)));
            node.entry =
                scene_referenced.count(record.id) != 0;
            if (node.entry)
              node.entry_reason = "scene_reference";
            ref_nodes.push_back(node);
          }
          const std::string sync_error =
              assetrefs137::sync_nodes137(
                  &state.content.asset_refs.graph, ref_nodes);
          if (!sync_error.empty())
            state.content.asset_refs.last_error = sync_error;
        }
        // 138th cut: extract reference edges from
        // manifest material/scene/prefab text
        // files into the 137 graph, one source
        // per batch so one malformed file cannot
        // block the rest; refusals land named in
        // the extraction section state and the
        // file's previous edges stand.
        if (scan_was_dirty_138 && has_project_) {
          assetextract138::Receipt138 total_138;
          std::size_t failed_138 = 0;
          std::string first_error_138;
          for (const auto& record_entry :
               manifest_.records()) {
            const AssetRecord& record =
                record_entry.second;
            if (!assetextract138::extractable_path138(
                    record.relative_path))
              continue;
            auto text = fs::read_text_file(
                project_root_ + "/" +
                record.relative_path);
            if (!text.ok()) {
              ++failed_138;
              if (first_error_138.empty())
                first_error_138 =
                    "AssetExtract138:ReadFailed:path=" +
                    record.relative_path + ":" +
                    text.error().message;
              continue;
            }
            assetextract138::Source138 source;
            source.id = record.id.to_string();
            source.path = record.relative_path;
            source.text = text.value();
            assetextract138::Receipt138 receipt;
            const std::string extract_error =
                assetextract138::extract138(
                    &state.content.asset_refs.graph,
                    std::vector<assetextract138::Source138>{
                        source},
                    &receipt);
            if (!extract_error.empty()) {
              ++failed_138;
              if (first_error_138.empty())
                first_error_138 = extract_error;
              continue;
            }
            total_138.sources += receipt.sources;
            total_138.material_sources +=
                receipt.material_sources;
            total_138.prefab_sources +=
                receipt.prefab_sources;
            total_138.scene_sources +=
                receipt.scene_sources;
            total_138.refs_found += receipt.refs_found;
            total_138.edges_added += receipt.edges_added;
            total_138.stale_removed +=
                receipt.stale_removed;
            total_138.duplicates_collapsed +=
                receipt.duplicates_collapsed;
            total_138.unresolved += receipt.unresolved;
            total_138.resolved_by_id +=
                receipt.resolved_by_id;
            total_138.resolved_by_path +=
                receipt.resolved_by_path;
            total_138.skipped_none +=
                receipt.skipped_none;
            total_138.unregistered_sources +=
                receipt.unregistered_sources;
          }
          auto& extract_state = state.content.asset_extract;
          extract_state.last_receipt = total_138;
          extract_state.has_receipt = true;
          ++extract_state.extract_runs;
          extract_state.failed_sources = failed_138;
          extract_state.last_error = first_error_138;
          extract_state.last_status =
              "Extracted " +
              std::to_string(total_138.edges_added) +
              " edges from " +
              std::to_string(total_138.sources) +
              " text files (" +
              std::to_string(failed_138) +
              " refused by name)";
        }
        const panels76::ContentResult result = panels76::draw_content_browser(
            title.c_str(), &state.content,
            panels::content_merged(asset_scan_cache_, manifest_));
        open = result.draw.open;
        // Capture the Content Browser window rect
        // as the primary drag-drop import zone
        // (121st cut); the hover machine reads it
        // through the probe next frame.
        if (ImGuiWindow* content_window =
                ImGui::FindWindowByName(title.c_str());
            content_window != nullptr) {
          probe_.content_browser = UiRect{
              content_window->Pos.x, content_window->Pos.y,
              content_window->Size.x, content_window->Size.y,
              true};
        }
        if (!result.clicked_path.empty()) {
          for (const AssetFileInfo& info : asset_scan_cache_) {
            if (info.relative_path == result.clicked_path &&
                info.registered) {
              selected_asset_ = info.asset_id;
              break;
            }
          }
          status_message_ = "Content: " + result.clicked_path;
        }
      } else if (entry.panel_id == "console_log") {
        open = panels76::draw_console(title.c_str(), &state.console,
                                      &state.console_log)
                   .open;
      } else if (entry.panel_id == "sequencer") {
        open = panels76::draw_sequencer(title.c_str(), &state.sequencer,
                                        &state.sequencer_panel)
                   .open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Seventy-seventh cut: five more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels77::is_rendered77(entry.panel_id)) {
      Panels77State& state77 = panels77_state();
      bool open = true;
      if (entry.panel_id == "node_graph") {
        open = panels77::draw_blueprint(
                   title.c_str(), &state77.blueprint,
                   &state77.blueprint_graph)
                   .draw.open;
      } else if (entry.panel_id == "material_graph") {
        open = panels77::draw_material_editor(
                   title.c_str(), &state77.material,
                   &state77.material_doc)
                   .draw.open;
      } else if (entry.panel_id == "particle") {
        open = panels77::draw_particle_panel(
                   title.c_str(), &state77.particle,
                   &state77.particle_panel)
                   .draw.open;
      } else if (entry.panel_id == "terrain_brush") {
        open = panels77::draw_terrain_brush(
                   title.c_str(), &state77.terrain,
                   &state77.terrain_doc)
                   .draw.open;
      } else if (entry.panel_id == "anim_blueprint") {
        open = panels77::draw_anim_blueprint(
                   title.c_str(), &state77.anim,
                   &state77.anim_blueprint)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Seventy-eighth cut: five more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels78::is_rendered78(entry.panel_id)) {
      Panels78State& state78 = panels78_state();
      bool open = true;
      if (entry.panel_id == "lighting") {
        open = panels78::draw_lighting(
                   title.c_str(), &state78.lighting,
                   &state78.lighting_panel)
                   .draw.open;
      } else if (entry.panel_id == "physics") {
        open = panels78::draw_physics(
                   title.c_str(), &state78.physics,
                   &state78.physics_panel)
                   .draw.open;
      } else if (entry.panel_id == "audio") {
        open = panels78::draw_audio(title.c_str(),
                                    &state78.audio,
                                    &state78.audio_panel)
                   .draw.open;
      } else if (entry.panel_id == "input") {
        open = panels78::draw_input_mapping(
                   title.c_str(), &state78.input,
                   &state78.input_map)
                   .draw.open;
      } else if (entry.panel_id == "weather") {
        open = panels78::draw_weather(
                   title.c_str(), &state78.weather,
                   &state78.weather_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Seventy-ninth cut: five more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels79::is_rendered79(entry.panel_id)) {
      Panels79State& state79 = panels79_state();
      bool open = true;
      if (entry.panel_id == "vehicle") {
        open = panels79::draw_vehicle(
                   title.c_str(), &state79.vehicle,
                   &state79.vehicle_panel)
                   .draw.open;
      } else if (entry.panel_id == "quest") {
        open = panels79::draw_quest(title.c_str(),
                                    &state79.quest,
                                    &state79.quest_panel)
                   .draw.open;
      } else if (entry.panel_id == "ecology") {
        open = panels79::draw_ecology(
                   title.c_str(), &state79.ecology,
                   &state79.ecology_panel)
                   .draw.open;
      } else if (entry.panel_id == "building") {
        open = panels79::draw_building(
                   title.c_str(), &state79.building,
                   &state79.building_panel)
                   .draw.open;
      } else if (entry.panel_id == "replay") {
        open = panels79::draw_replay(title.c_str(),
                                     &state79.replay,
                                     &state79.replay_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eightieth cut: five more panels render for real
    // from their data layers; the rest stay labelled
    // stubs and are the only ones counted.
    if (panels80::is_rendered80(entry.panel_id)) {
      Panels80State& state80 = panels80_state();
      bool open = true;
      if (entry.panel_id == "character_skeleton") {
        open = panels80::draw_character_skeleton(
                   title.c_str(), &state80.character,
                   &state80.character_panel)
                   .draw.open;
      } else if (entry.panel_id == "cloth") {
        open = panels80::draw_cloth(title.c_str(),
                                    &state80.cloth,
                                    &state80.cloth_panel)
                   .draw.open;
      } else if (entry.panel_id == "destruction") {
        open = panels80::draw_destruction(
                   title.c_str(), &state80.destruction,
                   &state80.destruction_panel)
                   .draw.open;
      } else if (entry.panel_id == "streaming") {
        open = panels80::draw_streaming(
                   title.c_str(), &state80.streaming,
                   &state80.streaming_panel)
                   .draw.open;
      } else if (entry.panel_id == "pcg") {
        open = panels80::draw_pcg(title.c_str(),
                                  &state80.pcg,
                                  &state80.pcg_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-first cut: four more panels render for
    // real from their data layers (script_vm's data
    // layer rides the AICL window, see
    // build_aicl_panel); the rest stay labelled stubs
    // and are the only ones counted.
    if (panels81::is_rendered81(entry.panel_id)) {
      Panels81State& state81 = panels81_state();
      bool open = true;
      if (entry.panel_id == "terrain") {
        open = panels81::draw_terrain_erosion(
                   title.c_str(), &state81.terrain,
                   &state81.terrain_panel)
                   .draw.open;
      } else if (entry.panel_id == "water") {
        open = panels81::draw_water_bodies(
                   title.c_str(), &state81.water,
                   &state81.water_panel)
                   .draw.open;
      } else if (entry.panel_id == "postfx") {
        open = panels81::draw_post_processing(
                   title.c_str(), &state81.postfx,
                   &state81.postfx_panel)
                   .draw.open;
      } else if (entry.panel_id == "text_font") {
        open = panels81::draw_font_text(
                   title.c_str(), &state81.text,
                   &state81.text_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-second cut: six more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels82::is_rendered82(entry.panel_id)) {
      Panels82State& state82 = panels82_state();
      bool open = true;
      if (entry.panel_id == "achievement") {
        open = panels82::draw_achievements_profile(
                   title.c_str(), &state82.achievement,
                   &state82.achievement_panel)
                   .draw.open;
      } else if (entry.panel_id == "accessibility") {
        open = panels82::draw_accessibility(
                   title.c_str(), &state82.accessibility,
                   &state82.accessibility_panel)
                   .draw.open;
      } else if (entry.panel_id == "mobile") {
        open = panels82::draw_mobile_touch_layout(
                   title.c_str(), &state82.mobile,
                   &state82.mobile_panel)
                   .draw.open;
      } else if (entry.panel_id == "xr") {
        open = panels82::draw_xr_comfort_display(
                   title.c_str(), &state82.xr, &state82.xr_panel)
                   .draw.open;
      } else if (entry.panel_id == "cloud_save") {
        open = panels82::draw_cloud_save(
                   title.c_str(), &state82.cloud_save,
                   &state82.cloud_save_panel)
                   .draw.open;
      } else if (entry.panel_id == "telemetry") {
        open = panels82::draw_telemetry_crash(
                   title.c_str(), &state82.telemetry,
                   &state82.telemetry_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-third cut: six more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels83::is_rendered83(entry.panel_id)) {
      Panels83State& state83 = panels83_state();
      bool open = true;
      if (entry.panel_id == "hot_reload") {
        open = panels83::draw_hot_update(
                   title.c_str(), &state83.hot_reload,
                   &state83.hot_reload_panel)
                   .draw.open;
      } else if (entry.panel_id == "mod") {
        open = panels83::draw_mod_manifests(
                   title.c_str(), &state83.mod,
                   &state83.mod_panel)
                   .draw.open;
      } else if (entry.panel_id == "adnl") {
        open = panels83::draw_adnl_character(
                   title.c_str(), &state83.adnl,
                   &state83.adnl_panel)
                   .draw.open;
      } else if (entry.panel_id == "character_asset") {
        open = panels83::draw_character_assets(
                   title.c_str(), &state83.character_asset,
                   &state83.character_asset_panel)
                   .draw.open;
      } else if (entry.panel_id == "behaviour_tree") {
        open = panels83::draw_behaviour_tree(
                   title.c_str(), &state83.behaviour_tree,
                   &state83.behaviour_tree_panel)
                   .draw.open;
      } else if (entry.panel_id == "ui_editor") {
        open = panels83::draw_ui_editor(
                   title.c_str(), &state83.ui_editor,
                   &state83.ui_editor_panel)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-fourth cut: seven more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels84::is_rendered84(entry.panel_id)) {
      Panels84State& state84 = panels84_state();
      bool open = true;
      if (entry.panel_id == "ai_assist") {
        std::vector<ai62::SceneObjectRef> catalog;
        for (ObjectId id : document_.traversal_order()) {
          const SceneObject* object = document_.find(id);
          if (object == nullptr) continue;
          ai62::SceneObjectRef ref;
          ref.id = object->id.to_string();
          ref.name = object->name;
          ref.type = object->components.camera ? "camera"
                     : object->components.mesh ? "mesh"
                                               : "actor";
          catalog.push_back(ref);
        }
        open = panels84::draw_ai_assistant(
                   title.c_str(), &state84.ai_assist, catalog)
                   .draw.open;
      } else if (entry.panel_id == "navmesh") {
        open = panels84::draw_navmesh_bake(
                   title.c_str(), &state84.navmesh,
                   &state84.navmesh_panel)
                   .draw.open;
      } else if (entry.panel_id == "prefab") {
        open = panels84::draw_prefab(
                   title.c_str(), &state84.prefab,
                   &state84.prefab_document)
                   .draw.open;
      } else if (entry.panel_id == "shell") {
        open = panels84::draw_shell_layout(
                   title.c_str(), &state84.shell,
                   &state84.shell_layout)
                   .draw.open;
      } else if (entry.panel_id == "panels_data") {
        if (asset_scan_dirty_) {
          scan_assets();
        }
        panels84::PanelsDataInput input;
        input.outliner_nodes =
            panels::outliner_from_document(document_);
        input.content_entries =
            panels::content_merged(asset_scan_cache_,
                                   manifest_);
        input.aicl_console_attached =
            aicl_console_ != nullptr;
        if (aicl_console_ != nullptr)
          input.aicl_rows = panels::aicl_rows_from_console(
              aicl_console_->rows());
        open = panels84::draw_panels_data(
                   title.c_str(), &state84.panels_data, input)
                   .draw.open;
      } else if (entry.panel_id == "layout_persist") {
        open = panels84::draw_layout_persistence(
                   title.c_str(), &state84.layout_persist,
                   &state84.layout_document)
                   .draw.open;
      } else if (entry.panel_id == "actions") {
        actions54::ActionContext context;
        context.play = shell::PlayMode::Edit;
        context.has_document = true;
        context.has_selection = !selection_.empty();
        const SceneObject* primary =
            document_.find(primary_selection_);
        context.selection_locked =
            primary != nullptr && primary->locked;
        context.document_dirty = dirty();
        open = panels84::draw_menu_toolbar_actions(
                   title.c_str(), &state84.actions,
                   &state84.action_registry, context)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-fifth cut: seven more panels render for
    // real from their data layers; the rest stay
    // labelled stubs and are the only ones counted.
    if (panels85::is_rendered85(entry.panel_id)) {
      Panels85State& state85 = panels85_state();
      bool open = true;
      if (entry.panel_id == "cjk_font") {
        open = panels85::draw_cjk_font_gap_plan(
                   title.c_str(), &state85.cjk_font)
                   .draw.open;
      } else if (entry.panel_id == "localization") {
        open = panels85::draw_localization(
                   title.c_str(), &state85.localization,
                   &state85.localization_panel)
                   .draw.open;
      } else if (entry.panel_id == "build") {
        open = panels85::draw_build_packaging(
                   title.c_str(), &state85.build,
                   &state85.build_panel)
                   .draw.open;
      } else if (entry.panel_id == "network") {
        open = panels85::draw_network_session(
                   title.c_str(), &state85.network,
                   &state85.network_panel)
                   .draw.open;
      } else if (entry.panel_id == "scene_doc") {
        open = panels85::draw_scene_document(
                   title.c_str(), &state85.scene_doc,
                   &state85.scene_document)
                   .draw.open;
      } else if (entry.panel_id == "save") {
        open = panels85::draw_save_slots(
                   title.c_str(), &state85.save,
                   &state85.save_panel)
                   .draw.open;
      } else if (entry.panel_id == "plugin") {
        open = panels85::draw_plugin_manifests(
                   title.c_str(), &state85.plugin,
                   &state85.plugin_document)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // Eighty-sixth cut: the last five panels render
    // for real from their data layers; no labelled
    // stub remains after this batch.
    if (panels86::is_rendered86(entry.panel_id)) {
      Panels86State& state86 = panels86_state();
      bool open = true;
      if (entry.panel_id == "profiler") {
        open = panels86::draw_profiler(
                   title.c_str(), &state86.profiler,
                   &state86.profiler_panel)
                   .draw.open;
      } else if (entry.panel_id == "vcs") {
        open = panels86::draw_version_control(
                   title.c_str(), &state86.vcs,
                   &state86.vcs_panel)
                   .draw.open;
      } else if (entry.panel_id == "viewport_scene") {
        open = panels86::draw_viewport_scene_wiring(
                   title.c_str(), &state86.viewport_scene)
                   .draw.open;
      } else if (entry.panel_id == "viewport_camera") {
        open = panels86::draw_viewport_camera(
                   title.c_str(), &state86.viewport_camera)
                   .draw.open;
      } else if (entry.panel_id == "multi_viewport") {
        open = panels86::draw_multi_viewport(
                   title.c_str(), &state86.multi_viewport,
                   &state86.multi_layout)
                   .draw.open;
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // One-hundred-eleventh cut: the settings panel
    // renders for real from the unified settings
    // model; edits apply transactionally to theme
    // / language copy / DPI / shortcut dispatch /
    // dock visibility (apply_settings_from_panel).
    if (settings111::is_settings_panel111(entry.panel_id)) {
      SettingsImpl111& impl = *settings_impl_;
      impl.before_panel = impl.settings;
      refresh_localized_copy();
      const std::map<std::string, std::string> titles =
          impl.copy.panel_titles();
      settings110::SettingsPanelProbe110 settings_probe;
      bool open = true;
      const std::string error =
          settings111::render_settings_window111(
              &impl.settings, &settings_probe,
              impl.copy.panel_title(entry.panel_id), &titles,
              &open, panel_registry_);
      probe_.settings_panel_rows =
          static_cast<std::size_t>(settings_probe.panel_rows);
      if (!error.empty()) {
        last_error_ = error;
        status_message_ = error;
      } else if (settings_probe.changed) {
        (void)apply_settings_from_panel();
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // One-hundred-seventeenth cut: the undo history
    // panel renders the 116 body over the live
    // command timeline; row clicks jump
    // transactionally, retained branch rows are
    // marked and not jumpable.
    if (undohistory117::is_undo_history_panel117(
            entry.panel_id)) {
      refresh_localized_copy();
      const std::size_t cursor_before =
          undo_history_cursor();
      undohistory116::Probe116 history_probe;
      bool open = true;
      const std::string error =
          undohistory117::render_history_window117(
              &history_impl_->history, &history_probe,
              settings_impl_->copy.panel_title(
                  entry.panel_id),
              settings_impl_->settings.language.current,
              &open);
      probe_.undo_history_rows =
          static_cast<std::size_t>(history_probe.rows_drawn);
      probe_.undo_history_branch_rows =
          static_cast<std::size_t>(
              history_probe.branch_rows_drawn);
      if (!error.empty()) {
        last_error_ = error;
        status_message_ = error;
      } else if (undo_history_cursor() != cursor_before) {
        document_revision_ += 1;
        prune_selection_after_jump(document_, &selection_,
                                   &primary_selection_);
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    // One-hundred-eighteenth cut: the recent files
    // / project browser panel renders the 118 body
    // over the recent list and the open project's
    // browser snapshot; existence is refreshed
    // (missing marked, never deleted), pin buttons
    // toggle, and a project-row click reopens
    // through open_project. 119th cut: the list is
    // the ini-restored one, the footer names the
    // persistence decision, and a pin toggle is
    // written back at once (missing marks fold
    // back at the next record / shutdown write).
    if (recent118::is_recent_panel118(entry.panel_id)) {
      refresh_localized_copy();
      RecentImpl118& impl = *recent_impl_;
      const recent118::RefreshResult118 refreshed =
          recent118::refresh_missing118(
              &impl.list, [](const std::string& path) {
                std::error_code ec;
                return std::filesystem::exists(
                    std::filesystem::path(path), ec);
              });
      if (!refreshed.ok()) impl.status = refreshed.error;
      recent118::Probe118 recent_probe;
      bool open = true;
      const std::string error =
          recent119::render_recent_window119(
              &impl.list, impl.browser,
              settings_impl_->copy.panel_title(entry.panel_id),
              settings_impl_->settings.language.current,
              impl.startup, &open, &recent_probe);
      probe_.recent_rows =
          static_cast<std::size_t>(recent_probe.recent_rows);
      if (recent_probe.pin_toggles > 0) {
        persist_recent119("pin_toggle");
      }
      sync_recent_probe119();
      if (!error.empty()) {
        last_error_ = error;
        status_message_ = error;
      } else if (recent_probe.clicked &&
                 recent_probe.clicked_kind ==
                     recent118::EntryKind118::Project &&
                 !recent_probe.clicked_missing) {
        std::string root = recent_probe.clicked_path;
        const std::string marker_suffix =
            std::string("/") + recent118::kProjectMarkerFile;
        if (root.size() > marker_suffix.size() &&
            root.compare(root.size() - marker_suffix.size(),
                         marker_suffix.size(), marker_suffix) ==
                0) {
          root = root.substr(0, root.size() -
                                    marker_suffix.size());
        }
        if (root != project_root_ || !has_project_) {
          const Status reopened = open_project(root);
          if (!reopened.ok()) {
            impl.status = reopened.error().message;
          }
        }
      }
      if (!open) {
        (void)set_registry_panel_visible(entry.panel_id, false);
      }
      continue;
    }
    bool open = true;
    if (ImGui::Begin(title.c_str(), &open, ImGuiWindowFlags_NoCollapse)) {
      ImGui::TextDisabled("Data-layer panel (no real window yet)");
      ImGui::Text("Category: %s", window75::category_display_name(entry.category));
      ImGui::Text("Landed: cut %d (%s)", entry.introduced_cut, entry.header_file.c_str());
      ImGui::TextWrapped("Keywords: %s", entry.keywords.c_str());
      ImGui::Separator();
      ImGui::TextDisabled("Real-window rendering: NOT_VERIFIED");
    }
    ImGui::End();
    ++probe_.registry_stub_panels_submitted;
    if (!open) {
      (void)set_registry_panel_visible(entry.panel_id, false);
    }
  }
}

void EditorApp::build_menu_bar() {
  probe_.menu_bar = UiRect{};
  // Localized copy (111th cut): menu / item /
  // category / panel-title labels resolve through
  // i18n106 in the settings language, fallback
  // explicit and counted. The English literals
  // below are only the copy-missing fallback.
  refresh_localized_copy();
  const settings111::LocalizedCopy111& copy =
      settings_impl_->copy;
  const auto label = [&copy](const char* key,
                             const char* fallback) {
    const std::string text = copy.label(key);
    return text.empty() ? std::string(fallback) : text;
  };
  // Shortcut hints follow the rebound table
  // (111th cut), not hard-coded chords.
  const std::string hint_save = shortcut_chord("save_scene");
  const std::string hint_undo = shortcut_chord("undo");
  const std::string hint_redo = shortcut_chord("redo");
  const std::string hint_delete =
      shortcut_chord("delete_actor");
  const std::string hint_gizmo_move =
      shortcut_chord("gizmo_move");
  const std::string hint_gizmo_rotate =
      shortcut_chord("gizmo_rotate");
  const std::string hint_gizmo_scale =
      shortcut_chord("gizmo_scale");
  const std::string hint_frame =
      shortcut_chord("focus_selection");
  // View menu model over the panel registry, rebuilt
  // every frame so probe counts stay current even
  // while the menu is closed.
  const window75::ViewMenu view_menu_model =
      window75::build_view_menu(panel_registry_, panel_visibility_);
  probe_.view_menu_categories = view_menu_model.categories.size();
  probe_.view_menu_items = view_menu_model.item_count;
  probe_.registry_panels_total = panel_registry_.panels.size();
  probe_.registry_panels_visible = view_menu_model.visible_count;
  // Theme submenu model (109th cut B group),
  // rebuilt every frame so probe state stays
  // current even while the menu is closed.
  theme108::ThemeState theme_state;
  if (theme109::make_state(ui_.theme_name(),
                           ui_.theme_switch_count(),
                           &theme_state)
          .empty()) {
    probe_.theme_menu_items =
        theme109::theme_menu_items(theme_state).size();
  }
  probe_.theme_name = ui_.theme_name();
  probe_.theme_switch_count = ui_.theme_switch_count();
  // Settings probe (111th cut).
  probe_.settings_visible = settings_panel_visible();
  probe_.language_tag = language_tag();
  probe_.language_switch_count = language_switch_count();
  probe_.language_fallback_count = language_fallback_count();
  probe_.settings_dpi_milli = settings_dpi_milli();
  probe_.effective_dpi = last_dpi_;
  probe_.settings_revision = settings_revision();
  if (ImGui::BeginMainMenuBar()) {
    probe_.menu_bar = UiRect{0.0f, 0.0f, ImGui::GetIO().DisplaySize.x,
                             ImGui::GetFrameHeight(), true};
    if (ImGui::BeginMenu(label("menu.file", "File").c_str())) {
      if (ImGui::MenuItem(label("menu_item.new_project",
                                "New Project").c_str(),
                          nullptr, false, !has_project_)) {
        new_project("weftforge_project", "Untitled Project");
      }
      if (ImGui::MenuItem(label("menu_item.open_project",
                                "Open Project").c_str(),
                          nullptr, false, has_project_)) {
        open_project(project_root_);
      }
      if (ImGui::MenuItem(label("menu_item.save_project",
                                "Save Project").c_str(),
                          hint_save.c_str(), false,
                          has_project_)) {
        save_project();
      }
      ImGui::Separator();
      if (ImGui::MenuItem(label("menu_item.quit", "Quit").c_str())) {
        quit_requested_ = true;
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(label("menu.edit", "Edit").c_str())) {
      if (ImGui::MenuItem(label("menu_item.undo", "Undo").c_str(),
                          hint_undo.c_str(), false, can_undo())) {
        undo();
      }
      if (ImGui::MenuItem(label("menu_item.redo", "Redo").c_str(),
                          hint_redo.c_str(), false, can_redo())) {
        redo();
      }
      ImGui::Separator();
      if (ImGui::MenuItem(label("menu_item.delete_selected",
                                "Delete Selected").c_str(),
                          hint_delete.c_str(), false,
                          !selection_.empty())) {
        delete_selected();
      }
      if (ImGui::MenuItem(label("menu_item.create_object",
                                "Create Object").c_str())) {
        create_object("Object", primary_selection_);
      }
      ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(label("menu.view", "View").c_str())) {
      ImGui::MenuItem(label("menu_item.history_panel",
                            "History Panel").c_str(),
                      nullptr, &show_history_);
      // AICL and Viewport are registry panels
      // (script_vm / viewport_panel): toggle the
      // visibility state, not the legacy bool, so the
      // category submenus below cannot disagree.
      if (ImGui::MenuItem(label("menu_item.aicl_panel",
                                "AICL Panel").c_str(),
                          nullptr,
                          window75::is_visible(panel_visibility_, "script_vm"))) {
        (void)set_registry_panel_visible(
            "script_vm",
            !window75::is_visible(panel_visibility_,
                                  "script_vm"));
      }
      ImGui::MenuItem(label("menu_item.debug_minimap",
                            "Debug Minimap").c_str(),
                      nullptr, &minimap_visible_);
      ImGui::MenuItem(label("menu_item.physics_observatory",
                            "Physics Observatory").c_str(),
                      nullptr, &physics_visible_);
      if (ImGui::MenuItem(label("menu_item.viewport",
                                "Viewport").c_str(),
                          nullptr,
                          window75::is_visible(panel_visibility_, "viewport_panel"))) {
        (void)set_registry_panel_visible(
            "viewport_panel",
            !window75::is_visible(panel_visibility_,
                                  "viewport_panel"));
      }
      // Settings panel (111th cut): same visibility
      // state as its Interface-category item below.
      if (ImGui::MenuItem(
              label("panel.settings", "Editor Settings").c_str(),
              nullptr, settings_panel_visible())) {
        (void)set_settings_panel_visible(
            !settings_panel_visible());
      }
      ImGui::Separator();
      // Theme submenu (109th cut B group): Dark /
      // Light / High Contrast with the check mark on
      // the current theme. Rendered by the shared
      // theme109 helper the headless evidence frame
      // clicks through injected events; the switch
      // itself goes through set_theme(), which
      // applies live at the current DPI and refuses
      // illegal names by name.
      {
        theme108::ThemeState current_theme_state;
        if (theme109::make_state(ui_.theme_name(),
                                 ui_.theme_switch_count(),
                                 &current_theme_state)
                .empty()) {
          const std::string clicked_theme =
              theme109::render_theme_submenu(
                  current_theme_state, nullptr);
          if (!clicked_theme.empty()) {
            (void)set_theme(clicked_theme);
          }
        }
      }
      // Language submenu (111th cut): applies the
      // i18n106 language to the menu/panel copy
      // above. Labels stay ASCII (the real-window
      // font atlas has no CJK glyphs yet).
      if (ImGui::BeginMenu("Language")) {
        if (ImGui::MenuItem("English (en)", nullptr,
                            language_tag() == "en")) {
          (void)set_language("en");
        }
        if (ImGui::MenuItem("Chinese (zh-CN)", nullptr,
                            language_tag() == "zh-CN")) {
          (void)set_language("zh-CN");
        }
        ImGui::EndMenu();
      }
      ImGui::Separator();
      // All 68 app-registry panels (65 historical
      // plus settings plus undo history plus recent
      // files), grouped
      // by their 14 categories with localized
      // titles. The check mark is the visibility
      // state; every panel renders for real
      // (window75 five, panels76-86 sixty, settings,
      // undo history, recent files), so no item
      // carries a (stub)
      // suffix.
      ImGui::TextDisabled("%s (%zu)",
                          label("menu_item.panels", "Panels")
                              .c_str(),
                          view_menu_model.item_count);
      for (const window75::ViewMenuCategory& group : view_menu_model.categories) {
        const std::string category_label = label(
            (std::string("category.") +
             registry73::panel_category_name(group.category))
                .c_str(),
            group.display_name.c_str());
        char group_label[160];
        std::snprintf(group_label, sizeof(group_label), "%s (%zu/%zu)",
                      category_label.c_str(), group.visible_count, group.items.size());
        if (ImGui::BeginMenu(group_label)) {
          for (const window75::ViewMenuItem& item : group.items) {
            ImGui::PushID(item.panel_id.c_str());
            char cut_label[16];
            std::snprintf(cut_label, sizeof(cut_label), "cut %d", item.introduced_cut);
            const bool rendered =
                recent118::is_rendered118(item.panel_id);
            std::string item_label = copy.panel_title(item.panel_id);
            if (item_label.empty()) item_label = item.title;
            if (!rendered) item_label += " (stub)";
            if (ImGui::MenuItem(item_label.c_str(), cut_label, item.visible)) {
              (void)set_registry_panel_visible(item.panel_id,
                                               !item.visible);
            }
            ImGui::PopID();
          }
          ImGui::EndMenu();
        }
      }
      ImGui::Separator();
      if (ImGui::MenuItem(label("menu_item.gizmo_translate",
                                "Gizmo: Translate").c_str(),
                          hint_gizmo_move.c_str(),
                          gizmo_mode_ == GizmoMode::Translate)) {
        gizmo_mode_ = GizmoMode::Translate;
      }
      if (ImGui::MenuItem(label("menu_item.gizmo_rotate",
                                "Gizmo: Rotate").c_str(),
                          hint_gizmo_rotate.c_str(),
                          gizmo_mode_ == GizmoMode::Rotate)) {
        gizmo_mode_ = GizmoMode::Rotate;
      }
      if (ImGui::MenuItem(label("menu_item.gizmo_scale",
                                "Gizmo: Scale").c_str(),
                          hint_gizmo_scale.c_str(),
                          gizmo_mode_ == GizmoMode::Scale)) {
        gizmo_mode_ = GizmoMode::Scale;
      }
      if (ImGui::MenuItem(label("menu_item.gizmo_space_world",
                                "Gizmo Space: World").c_str(),
                          nullptr, gizmo_space_ == GizmoSpace::World)) {
        gizmo_space_ = GizmoSpace::World;
      }
      if (ImGui::MenuItem(label("menu_item.gizmo_space_local",
                                "Gizmo Space: Local").c_str(),
                          nullptr, gizmo_space_ == GizmoSpace::Local)) {
        gizmo_space_ = GizmoSpace::Local;
      }
      ImGui::Separator();
      if (ImGui::MenuItem(label("menu_item.frame_all",
                                "Frame All").c_str(),
                          hint_frame.c_str())) {
        if (viewport_scene_ != nullptr) {
          camera_.frame_bounds(viewport_scene_->bounds_min, viewport_scene_->bounds_max);
        }
      }
      ImGui::EndMenu();
    }
    ImGui::Separator();
    ImGui::Text("%s%s", has_project_ ? project_info_.name.c_str() : "(no project)",
                dirty() ? " *" : "");
    ImGui::EndMainMenuBar();
  }
}

void EditorApp::draw_hierarchy_node(ObjectId id) {
  const SceneObject* object = document_.find(id);
  if (object == nullptr) {
    return;
  }
  const std::vector<ObjectId> children = document_.children_of(id);
  ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanFullWidth |
                             ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_AllowOverlap;
  if (children.empty()) {
    flags |= ImGuiTreeNodeFlags_Leaf;
  }
  if (selection_.count(id) > 0) {
    flags |= ImGuiTreeNodeFlags_Selected;
  }
  ImGui::PushID(object->id.to_string().c_str());
  if (renaming_id_ == id) {
    ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(-1.0f);
    const bool submitted = ImGui::InputText("##rename", rename_buffer_, sizeof(rename_buffer_),
                                            ImGuiInputTextFlags_EnterReturnsTrue |
                                                ImGuiInputTextFlags_AutoSelectAll);
    if (submitted) {
      rename_object(id, rename_buffer_);
      renaming_id_ = kInvalidObjectId;
    } else if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
      renaming_id_ = kInvalidObjectId;
    }
    probe_.hierarchy_rows[id] = current_item_rect();
    ImGui::PopID();
    for (const ObjectId child : children) {
      draw_hierarchy_node(child);
    }
    return;
  }
  const bool open = ImGui::TreeNodeEx(object->name.c_str(), flags);
  probe_.hierarchy_rows[id] = current_item_rect();
  if (ImGui::IsItemClicked(0)) {
    select(id, ImGui::GetIO().KeyCtrl);
    if (ImGui::IsMouseDoubleClicked(0)) {
      renaming_id_ = id;
      std::snprintf(rename_buffer_, sizeof(rename_buffer_), "%s", object->name.c_str());
    }
  }
  if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceAllowNullID)) {
    ImGui::SetDragDropPayload("WF_OBJECT", &id, sizeof(ObjectId));
    ImGui::Text("%s", object->name.c_str());
    ImGui::EndDragDropSource();
  }
  if (ImGui::BeginDragDropTarget()) {
    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("WF_OBJECT")) {
      ObjectId dragged;
      std::memcpy(&dragged, payload->Data, sizeof(ObjectId));
      if (dragged != id) {
        reparent_object(dragged, id);
      }
    }
    ImGui::EndDragDropTarget();
  }
  // Hide/lock toggles sit at the right edge of the row (the tree item
  // itself spans the full width, so a plain SameLine would overflow).
  const float right_edge = ImGui::GetWindowContentRegionMax().x;
  ImGui::SameLine(right_edge - 92.0f * last_dpi_);
  bool hidden = object->hidden;
  if (ImGui::Checkbox("H", &hidden)) {
    set_visibility(id, hidden, object->locked);
  }
  probe_.hierarchy_hide_boxes[id] = current_item_rect();
  ImGui::SameLine();
  bool locked = object->locked;
  if (ImGui::Checkbox("L", &locked)) {
    set_visibility(id, object->hidden, locked);
  }
  probe_.hierarchy_lock_boxes[id] = current_item_rect();
  if (ImGui::BeginPopupContextItem()) {
    if (ImGui::MenuItem("Create Child")) {
      create_object("Object", id);
    }
    if (ImGui::MenuItem("Rename")) {
      renaming_id_ = id;
      std::snprintf(rename_buffer_, sizeof(rename_buffer_), "%s", object->name.c_str());
    }
    if (ImGui::MenuItem("Reparent to Root")) {
      reparent_object(id, kInvalidObjectId);
    }
    if (ImGui::MenuItem("Delete")) {
      delete_object(id);
    }
    ImGui::EndPopup();
  }
  if (open) {
    for (const ObjectId child : children) {
      draw_hierarchy_node(child);
    }
    ImGui::TreePop();
  }
  ImGui::PopID();
}

void EditorApp::build_hierarchy_panel() {
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
  probe_.hierarchy_rows.clear();
  probe_.outliner_rows_shown = 0;
  if (ImGui::Begin("Hierarchy", nullptr, flags)) {
    if (ImGui::Button("Create Object")) {
      create_object("Object", primary_selection_);
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete") && !selection_.empty()) {
      delete_selected();
    }
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##hierarchy_filter", "Filter (Outliner search)",
                             hierarchy_filter_, sizeof(hierarchy_filter_));
    ImGui::Separator();
    // Scene outline minimap section (129th cut):
    // top-down entity map linked with the rows
    // below; a section of this panel, not a
    // registered panel (registry stays 68).
    if (outlinemap_visible_) {
      build_outlinemap_section129();
      ImGui::Separator();
    } else {
      probe_.outlinemap_canvas = UiRect{};
      probe_.outlinemap_entities = 0;
      probe_.outlinemap_selected_drawn = 0;
      probe_.outlinemap_viewport_drawn = false;
    }
    // Entity layers section (135th cut): ordered
    // visibility groups over the rows below; a
    // section of this panel, not a registered
    // panel (registry stays 68). Building it
    // also re-prunes any hidden-layer selection.
    build_layers_section135();
    ImGui::Separator();
    if (hierarchy_filter_[0] != '\0') {
      // Filtered view renders through the shell Outliner model
      // fed by the document adapter (matches keep ancestors).
      const std::vector<shell::OutlinerNode> nodes =
          panels::outliner_from_document(document_);
      std::map<std::uint64_t, const shell::OutlinerNode*> by_id;
      std::map<std::uint64_t, ObjectId> object_of;
      for (const shell::OutlinerNode& n : nodes) by_id[n.id] = &n;
      for (ObjectId id : document_.traversal_order())
        object_of[panels::encode_object(id)] = id;
      std::set<std::uint64_t> selected;
      for (ObjectId id : selection_) selected.insert(panels::encode_object(id));
      const auto rows = shell::build_outliner_rows(nodes, {}, selected, hierarchy_filter_);
      probe_.outliner_rows_shown = rows.size();
      for (const shell::OutlinerRow& row : rows) {
        const shell::OutlinerNode* node = by_id[row.id];
        if (node == nullptr) continue;
        ImGui::Indent(static_cast<float>(row.depth) * 14.0f * last_dpi_);
        const std::string label = node->name + "  (" + node->kind + ")";
        if (ImGui::Selectable(label.c_str(), row.selected) &&
            object_of.count(row.id) != 0) {
          select(object_of[row.id], ImGui::GetIO().KeyCtrl);
        }
        ImGui::Unindent(static_cast<float>(row.depth) * 14.0f * last_dpi_);
      }
      if (rows.empty()) {
        ImGui::TextDisabled("(no matches)");
      }
    } else {
      probe_.outliner_rows_shown = document_.object_count();
      for (const ObjectId root : document_.roots()) {
        draw_hierarchy_node(root);
      }
      if (document_.object_count() == 0) {
        ImGui::TextDisabled("(empty scene)");
      }
    }
    // Dropping an object on empty hierarchy space reparents it to root.
    const ImVec2 remaining = ImGui::GetContentRegionAvail();
    ImGui::InvisibleButton("##hierarchy_root_drop",
                           ImVec2(std::max(remaining.x, 1.0f), std::max(remaining.y, 24.0f)));
    if (ImGui::BeginDragDropTarget()) {
      if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("WF_OBJECT")) {
        ObjectId dragged;
        std::memcpy(&dragged, payload->Data, sizeof(ObjectId));
        reparent_object(dragged, kInvalidObjectId);
      }
      ImGui::EndDragDropTarget();
    }
  }
  ImGui::End();
}

namespace {

// Numeric text field with explicit parse/range feedback. Returns true when
// the user committed a valid value (Enter). On invalid input the error is
// recorded and the document is untouched.
bool float_field(EditorApp& app, std::map<std::string, std::string>& buffers,
                 const std::string& key, const char* label, float current, float min_value,
                 float max_value, float& out_value, std::string& error, UiRect* probe_rect,
                 float width = 90.0f) {
  auto it = buffers.find(key);
  if (it == buffers.end()) {
    it = buffers.emplace(key, format_float(current)).first;
  }
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%s", it->second.c_str());
  ImGui::SetNextItemWidth(width);
  const bool submitted = ImGui::InputText(label, buffer, sizeof(buffer),
                                          ImGuiInputTextFlags_EnterReturnsTrue);
  // Ninety-fourth cut B group: track the focused
  // Details field for the Ctrl+R reset shortcut.
  if (ImGui::IsItemActive()) {
    if (key.rfind("pos", 0) == 0) {
      app.set_details_focus("Transform", "Location");
    } else if (key.rfind("rot", 0) == 0) {
      app.set_details_focus("Transform", "RotationQuat");
    } else if (key.rfind("scl", 0) == 0) {
      app.set_details_focus("Transform", "Scale");
    } else if (key == "metallic") {
      app.set_details_focus("Material", "Metallic");
    } else if (key == "roughness") {
      app.set_details_focus("Material", "Roughness");
    } else if (key == "fov") {
      app.set_details_focus("Camera", "FovYDegrees");
    } else if (key == "near") {
      app.set_details_focus("Camera", "NearPlane");
    } else if (key == "far") {
      app.set_details_focus("Camera", "FarPlane");
    }
  }
  if (probe_rect != nullptr) {
    *probe_rect = current_item_rect();
  }
  it->second = buffer;
  if (!submitted) {
    return false;
  }
  float parsed = 0.0f;
  if (!parse_float(buffer, parsed)) {
    error = std::string(label) + ": '" + buffer + "' is not a number";
    return false;
  }
  if (parsed < min_value || parsed > max_value) {
    error = std::string(label) + ": value " + buffer + " outside [" + format_float(min_value) +
            ", " + format_float(max_value) + "]";
    return false;
  }
  error.clear();
  out_value = parsed;
  buffers.erase(key);
  return true;
}

}  // namespace

void EditorApp::build_inspector_panel() {
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
  probe_.details_rows_shown = 0;
  if (ImGui::Begin("Inspector", nullptr, flags)) {
    const SceneObject* object = document_.find(primary_selection_);
    if (object == nullptr) {
      ImGui::TextDisabled("No object selected");
    } else {
      ImGui::Text("ID: %s", object->id.to_string().c_str());
      // Details rows through the shell model + document adapter
      // (read-only summary; editable fields below stay the
      // command-stack path).
      if (ImGui::CollapsingHeader("Details", ImGuiTreeNodeFlags_DefaultOpen)) {
        const shell::ObjectSnapshot snapshot =
            panels::snapshot_from_document_object(*object, &manifest_);
        const std::vector<shell::PropertyRow> rows =
            shell::build_details_rows(snapshot);
        probe_.details_rows_shown = rows.size();
        std::string category;
        for (const shell::PropertyRow& row : rows) {
          if (row.category != category) {
            category = row.category;
            ImGui::TextDisabled("%s", category.c_str());
          }
          ImGui::Text("  %s: %s", row.name.c_str(), row.value.c_str());
        }
      }
      auto name_it = field_buffers_.find("__name");
      if (name_it == field_buffers_.end()) {
        name_it = field_buffers_.emplace("__name", object->name).first;
      }
      char name_buffer[128];
      std::snprintf(name_buffer, sizeof(name_buffer), "%s", name_it->second.c_str());
      ImGui::SetNextItemWidth(-1.0f);
      if (ImGui::InputText("Name", name_buffer, sizeof(name_buffer),
                           ImGuiInputTextFlags_EnterReturnsTrue)) {
        rename_object(object->id, name_buffer);
        field_buffers_.erase("__name");
      } else {
        name_it->second = name_buffer;
      }
      if (ImGui::IsItemActive()) {
        set_details_focus("Actor", "Name");
      }
      probe_.inspector_name = current_item_rect();
      bool hidden = object->hidden;
      if (ImGui::Checkbox("Hidden", &hidden)) {
        set_visibility(object->id, hidden, object->locked);
      }
      if (ImGui::IsItemActive()) {
        set_details_focus("Actor", "Hidden");
      }
      ImGui::SameLine();
      bool locked = object->locked;
      if (ImGui::Checkbox("Locked", &locked)) {
        set_visibility(object->id, object->hidden, locked);
      }
      if (ImGui::IsItemActive()) {
        set_details_focus("Actor", "Locked");
      }
      if (object->locked) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.3f, 1.0f), "Locked: unlock to edit");
      }

      ImGui::SeparatorText("Transform");
      Transform transform = object->transform;
      bool transform_changed = false;
      float value = 0.0f;
      ImGui::Text("Position");
      const float triple_width = std::max(40.0f, (ImGui::GetContentRegionAvail().x - 70.0f) / 3.0f);
      if (float_field(*this, field_buffers_, "pos0", "X##pos", transform.position.x, -1e6f, 1e6f,
                      value, inspector_error_, &probe_.inspector_position[0], triple_width)) {
        transform.position.x = value;
        transform_changed = true;
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "pos1", "Y##pos", transform.position.y, -1e6f, 1e6f,
                      value, inspector_error_, &probe_.inspector_position[1], triple_width)) {
        transform.position.y = value;
        transform_changed = true;
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "pos2", "Z##pos", transform.position.z, -1e6f, 1e6f,
                      value, inspector_error_, &probe_.inspector_position[2], triple_width)) {
        transform.position.z = value;
        transform_changed = true;
      }
      Vec3 euler = euler_xyz_degrees_from_quat(transform.rotation);
      bool euler_changed = false;
      ImGui::Text("Rotation (deg)");
      if (float_field(*this, field_buffers_, "rot0", "X##rot", euler.x, -3600.0f, 3600.0f, value,
                      inspector_error_, nullptr, triple_width)) {
        euler.x = value;
        euler_changed = true;
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "rot1", "Y##rot", euler.y, -3600.0f, 3600.0f, value,
                      inspector_error_, nullptr, triple_width)) {
        euler.y = value;
        euler_changed = true;
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "rot2", "Z##rot", euler.z, -3600.0f, 3600.0f, value,
                      inspector_error_, nullptr, triple_width)) {
        euler.z = value;
        euler_changed = true;
      }
      if (euler_changed) {
        transform.rotation = quat_from_euler_xyz_degrees(euler);
        transform_changed = true;
      }
      ImGui::Text("Scale");
      if (float_field(*this, field_buffers_, "scl0", "X##scl", transform.scale.x, -1e4f, 1e4f,
                      value, inspector_error_, &probe_.inspector_scale[0], triple_width)) {
        if (value == 0.0f) {
          inspector_error_ = "Scale X: zero scale is not allowed";
        } else {
          transform.scale.x = value;
          transform_changed = true;
        }
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "scl1", "Y##scl", transform.scale.y, -1e4f, 1e4f,
                      value, inspector_error_, &probe_.inspector_scale[1], triple_width)) {
        if (value == 0.0f) {
          inspector_error_ = "Scale Y: zero scale is not allowed";
        } else {
          transform.scale.y = value;
          transform_changed = true;
        }
      }
      ImGui::SameLine();
      if (float_field(*this, field_buffers_, "scl2", "Z##scl", transform.scale.z, -1e4f, 1e4f,
                      value, inspector_error_, &probe_.inspector_scale[2], triple_width)) {
        if (value == 0.0f) {
          inspector_error_ = "Scale Z: zero scale is not allowed";
        } else {
          transform.scale.z = value;
          transform_changed = true;
        }
      }
      if (transform_changed) {
        set_transform(object->id, transform);
      }

      ImGui::SeparatorText("Components");
      Components components = object->components;
      bool components_changed = false;
      // Mesh asset combo.
      {
        const AssetRecord* current =
            components.mesh.has_value() ? manifest_.find(components.mesh->asset) : nullptr;
        const std::string preview = current != nullptr ? current->relative_path : "(none)";
        if (ImGui::BeginCombo("Mesh", preview.c_str())) {
          if (ImGui::Selectable("(none)", !components.mesh.has_value())) {
            components.mesh.reset();
            components_changed = true;
          }
          for (const auto& [asset_id, record] : manifest_.records()) {
            if (record.kind != AssetKind::Mesh) {
              continue;
            }
            const bool selected =
                components.mesh.has_value() && components.mesh->asset == asset_id;
            if (ImGui::Selectable(record.relative_path.c_str(), selected)) {
              components.mesh = MeshComponent{asset_id};
              components_changed = true;
            }
          }
          ImGui::EndCombo();
        }
      }
      bool has_material = components.material.has_value();
      if (ImGui::Checkbox("Material", &has_material)) {
        if (has_material) {
          components.material = MaterialComponent{};
        } else {
          components.material.reset();
        }
        components_changed = true;
      }
      if (components.material.has_value()) {
        MaterialComponent& material = *components.material;
        float color[4] = {material.base_color.x, material.base_color.y, material.base_color.z,
                          material.base_color.w};
        if (ImGui::ColorEdit4("Base Color", color)) {
          material.base_color = Vec4{color[0], color[1], color[2], color[3]};
          components_changed = true;
        }
        if (float_field(*this, field_buffers_, "metallic", "Metallic", material.metallic, 0.0f,
                        1.0f, value, inspector_error_, &probe_.inspector_metallic)) {
          material.metallic = value;
          components_changed = true;
        }
        if (float_field(*this, field_buffers_, "roughness", "Roughness", material.roughness, 0.0f,
                        1.0f, value, inspector_error_, nullptr)) {
          material.roughness = value;
          components_changed = true;
        }
        float emissive[3] = {material.emissive.x, material.emissive.y, material.emissive.z};
        if (ImGui::ColorEdit3("Emissive", emissive)) {
          material.emissive = Vec3{emissive[0], emissive[1], emissive[2]};
          components_changed = true;
        }
        const AssetRecord* current = manifest_.find(material.asset);
        const std::string preview = current != nullptr ? current->relative_path : "(none)";
        if (ImGui::BeginCombo("Material Asset", preview.c_str())) {
          if (ImGui::Selectable("(none)", !material.asset.valid())) {
            material.asset = kInvalidAssetId;
            components_changed = true;
          }
          for (const auto& [asset_id, record] : manifest_.records()) {
            if (record.kind != AssetKind::Material) {
              continue;
            }
            if (ImGui::Selectable(record.relative_path.c_str(), material.asset == asset_id)) {
              material.asset = asset_id;
              components_changed = true;
            }
          }
          ImGui::EndCombo();
        }
      }
      bool has_camera = components.camera.has_value();
      if (ImGui::Checkbox("Camera", &has_camera)) {
        if (has_camera) {
          components.camera = CameraComponent{};
        } else {
          components.camera.reset();
        }
        components_changed = true;
      }
      if (components.camera.has_value()) {
        CameraComponent& camera = *components.camera;
        if (float_field(*this, field_buffers_, "fov", "FOV Y (deg)", camera.fov_y_degrees, 0.1f,
                        179.9f, value, inspector_error_, nullptr)) {
          camera.fov_y_degrees = value;
          components_changed = true;
        }
        if (float_field(*this, field_buffers_, "near", "Near", camera.near_plane, 0.001f, 1000.0f,
                        value, inspector_error_, nullptr)) {
          camera.near_plane = value;
          components_changed = true;
        }
        if (float_field(*this, field_buffers_, "far", "Far", camera.far_plane, 0.01f, 100000.0f,
                        value, inspector_error_, nullptr)) {
          if (value <= camera.near_plane) {
            inspector_error_ = "Far: must be greater than Near";
          } else {
            camera.far_plane = value;
            components_changed = true;
          }
        }
      }
      if (components_changed) {
        set_components(object->id, components);
      }
      if (!inspector_error_.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.3f, 1.0f), "%s", inspector_error_.c_str());
      }
    }

    ImGui::SeparatorText("Scene Lights");
    DirectionalLightData directional = document_.directional_light();
    PointLightData point = document_.point_light();
    bool lights_changed = false;
    float value = 0.0f;
    ImGui::Text("Directional");
    if (float_field(*this, field_buffers_, "ldir0", "Dir X", directional.direction_to_light.x, -10.0f,
                    10.0f, value, inspector_error_, nullptr)) {
      directional.direction_to_light.x = value;
      lights_changed = true;
    }
    ImGui::SameLine();
    if (float_field(*this, field_buffers_, "ldir1", "Dir Y", directional.direction_to_light.y, -10.0f,
                    10.0f, value, inspector_error_, nullptr)) {
      directional.direction_to_light.y = value;
      lights_changed = true;
    }
    ImGui::SameLine();
    if (float_field(*this, field_buffers_, "ldir2", "Dir Z", directional.direction_to_light.z, -10.0f,
                    10.0f, value, inspector_error_, nullptr)) {
      directional.direction_to_light.z = value;
      lights_changed = true;
    }
    float dir_color[3] = {directional.color.x, directional.color.y, directional.color.z};
    if (ImGui::ColorEdit3("Dir Color", dir_color)) {
      directional.color = Vec3{dir_color[0], dir_color[1], dir_color[2]};
      lights_changed = true;
    }
    ImGui::Text("Point");
    if (float_field(*this, field_buffers_, "ppos0", "Pos X", point.position.x, -1e4f, 1e4f, value,
                    inspector_error_, nullptr)) {
      point.position.x = value;
      lights_changed = true;
    }
    ImGui::SameLine();
    if (float_field(*this, field_buffers_, "ppos1", "Pos Y", point.position.y, -1e4f, 1e4f, value,
                    inspector_error_, nullptr)) {
      point.position.y = value;
      lights_changed = true;
    }
    ImGui::SameLine();
    if (float_field(*this, field_buffers_, "ppos2", "Pos Z", point.position.z, -1e4f, 1e4f, value,
                    inspector_error_, nullptr)) {
      point.position.z = value;
      lights_changed = true;
    }
    if (float_field(*this, field_buffers_, "pint", "Intensity", point.intensity, 0.0f, 1e5f, value,
                    inspector_error_, nullptr)) {
      point.intensity = value;
      lights_changed = true;
    }
    if (float_field(*this, field_buffers_, "prange", "Range", point.range, 0.01f, 1e5f, value,
                    inspector_error_, nullptr)) {
      point.range = value;
      lights_changed = true;
    }
    float point_color[3] = {point.color.x, point.color.y, point.color.z};
    if (ImGui::ColorEdit3("Point Color", point_color)) {
      point.color = Vec3{point_color[0], point_color[1], point_color[2]};
      lights_changed = true;
    }
    if (lights_changed) {
      set_lights(directional, point);
    }
  }
  ImGui::End();
}

void EditorApp::build_viewport_panel(rhi::Device& device) {
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar;
  probe_.viewport = UiRect{};
  if (!viewport_open_) {
    probe_.gizmo_visible = false;
    if (ImGui::Begin("Viewport", nullptr, flags)) {
      ImGui::TextDisabled("Viewport closed");
      if (ImGui::Button("Reopen Viewport")) {
        viewport_open_ = true;
      }
    }
    ImGui::End();
    return;
  }
  if (ImGui::Begin("Viewport", nullptr, flags)) {
    if (ImGui::Button("Translate (W)")) {
      gizmo_mode_ = GizmoMode::Translate;
    }
    ImGui::SameLine();
    if (ImGui::Button("Rotate (E)")) {
      gizmo_mode_ = GizmoMode::Rotate;
    }
    ImGui::SameLine();
    if (ImGui::Button("Scale (R)")) {
      gizmo_mode_ = GizmoMode::Scale;
    }
    ImGui::SameLine();
    if (ImGui::Button(gizmo_space_ == GizmoSpace::World ? "World" : "Local")) {
      gizmo_space_ = gizmo_space_ == GizmoSpace::World ? GizmoSpace::Local : GizmoSpace::World;
    }
    ImGui::SameLine();
    if (ImGui::Button("Frame All")) {
      if (viewport_scene_ != nullptr) {
        camera_.frame_bounds(viewport_scene_->bounds_min, viewport_scene_->bounds_max);
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Close")) {
      viewport_open_ = false;
      release_viewport(device);
    }
    // Camera bookmarks section (130th cut B
    // group): named viewpoints over this panel's
    // live camera, under the toolbar. Not a
    // registered panel (registry stays 68).
    build_camerabookmark_section130();
    // Measure tool section + overlay (131st cut
    // B group): distance/angle/area over world
    // points, under the bookmark section. Not a
    // registered panel (registry stays 68).
    build_measure_section131();
    const ImVec2 content = ImGui::GetContentRegionAvail();
    if (content.x > 16.0f && content.y > 16.0f) {
      viewport_requested_width_ = static_cast<std::uint32_t>(content.x);
      viewport_requested_height_ = static_cast<std::uint32_t>(content.y);
    }
    const ImVec2 image_pos = ImGui::GetCursorScreenPos();
    if (viewport_image_ready_ && viewport_image_ != rhi::kInvalidHandle) {
      ImGui::Image(static_cast<ImTextureID>(viewport_image_),
                   ImVec2(static_cast<float>(viewport_width_), static_cast<float>(viewport_height_)));
      probe_.viewport = UiRect{image_pos.x, image_pos.y, static_cast<float>(viewport_width_),
                               static_cast<float>(viewport_height_), true};
    } else {
      ImGui::TextDisabled("Viewport unavailable: %s", last_error_.c_str());
      probe_.viewport = UiRect{image_pos.x, image_pos.y, content.x, content.y, true};
    }
    // Gizmo geometry first: mouse picking reads probe_.gizmo_* from this
    // frame's projection.
    draw_gizmo();
    draw_measure_overlay131();
    draw_physics_overlay();
    handle_viewport_mouse(last_input_);
  }
  ImGui::End();
}

void EditorApp::handle_viewport_mouse(const InputState& input) {
  if (!probe_.viewport.valid) {
    return;
  }
  const bool hovered = probe_.viewport.contains(input.mouse_x, input.mouse_y);
  const bool pressed = input.mouse_left && !previous_input_.mouse_left;
  const bool released = !input.mouse_left && previous_input_.mouse_left;
  if (pressed) {
    viewport_focused_ = hovered;
  }
  if (hovered && input.wheel != 0.0f) {
    orbit_camera(0.0f, 0.0f, input.wheel);
  }
  // Measure click placement (132nd cut B group):
  // while armed the route owns the left press
  // inside the viewport and the right press
  // cancels/disarm; gizmo drag start and orbit
  // drag are suppressed so a placement click
  // never also drags the gizmo or orbits. A
  // gizmo drag already in progress keeps the
  // mouse (decide_route132). Wheel zoom above
  // and WASD/QE below stay live while armed.
  // Escape/Enter route in handle_shortcuts,
  // gated there. There is no entity click-
  // selection in the viewport to conflict with.
  const bool measure_armed = measure_impl_->click.armed;
  const bool right_pressed =
      input.mouse_right && !previous_input_.mouse_right;
  const measure132::Route132 measure_route =
      measure132::decide_route132(
          measure_armed, hovered, gizmo_drag_axis_ >= 0,
          pressed, right_pressed, false, false);
  if (measure_route == measure132::Route132::Place) {
    (void)place_measure_click132(input.mouse_x, input.mouse_y);
  } else if (measure_route ==
             measure132::Route132::CancelOrDisarm) {
    (void)cancel_measure_click132();
  }
  const bool measure_owns_left =
      measure132::suppress_gizmo_orbit132(measure_armed,
                                          hovered) ||
      (measure_armed && viewport_focused_);
  // Gizmo drag start: nearest axis within threshold.
  if (pressed && hovered && !measure_owns_left &&
      probe_.gizmo_visible && gizmo_drag_axis_ < 0) {
    float best = 10.0f;
    int best_axis = -1;
    for (int axis = 0; axis < 3; ++axis) {
      const float distance =
          point_segment_distance(input.mouse_x, input.mouse_y, probe_.gizmo_origin_x,
                                 probe_.gizmo_origin_y, probe_.gizmo_tip_x[axis],
                                 probe_.gizmo_tip_y[axis]);
      if (distance < best) {
        best = distance;
        best_axis = axis;
      }
    }
    if (best_axis >= 0) {
      const SceneObject* object = document_.find(primary_selection_);
      if (object != nullptr && !object->locked) {
        gizmo_drag_axis_ = best_axis;
        gizmo_preview_active_ = true;
        gizmo_drag_start_transform_ = object->transform;
        gizmo_drag_start_position_ = object_world_position(primary_selection_);
        gizmo_drag_start_rotation_ = object->transform.rotation;
        gizmo_drag_start_scale_ = object->transform.scale;
        const Quat parent_quat = object->parent.valid()
                                     ? quat_from_mat4(object_world_matrix(object->parent))
                                     : Quat{};
        const Quat world_quat = (parent_quat * object->transform.rotation).normalized();
        const Vec3 axis_world = gizmo_space_ == GizmoSpace::World
                                    ? axis_unit(best_axis)
                                    : world_quat.rotate(axis_unit(best_axis)).normalized();
        Vec3 origin;
        const Vec3 direction = viewport_ray(input.mouse_x, input.mouse_y, origin);
        gizmo_drag_start_t_ =
            axis_ray_parameter(origin, direction, gizmo_drag_start_position_, axis_world);
        gizmo_drag_start_angle_ = 0.0f;
        gizmo_rotate_reference_valid_ = false;
      }
    }
  }
  if (gizmo_drag_axis_ >= 0) {
    const SceneObject* object = document_.find(primary_selection_);
    if (object == nullptr) {
      gizmo_drag_axis_ = -1;
      gizmo_preview_active_ = false;
      return;
    }
    const Quat parent_quat = object->parent.valid()
                                 ? quat_from_mat4(object_world_matrix(object->parent))
                                 : Quat{};
    const Quat world_quat = (parent_quat * gizmo_drag_start_transform_.rotation).normalized();
    const Vec3 axis_world = gizmo_space_ == GizmoSpace::World
                                ? axis_unit(gizmo_drag_axis_)
                                : world_quat.rotate(axis_unit(gizmo_drag_axis_)).normalized();
    Vec3 origin;
    const Vec3 direction = viewport_ray(input.mouse_x, input.mouse_y, origin);
    float world_delta = 0.0f;
    float angle = 0.0f;
    float scale_factor = 1.0f;
    switch (gizmo_mode_) {
      case GizmoMode::Translate:
        world_delta = axis_ray_parameter(origin, direction, gizmo_drag_start_position_,
                                         axis_world) -
                      gizmo_drag_start_t_;
        break;
      case GizmoMode::Rotate: {
        // Incremental angle tracking: accumulate the signed angle between
        // successive mouse-plane vectors so full rotations work.
        const Vec3 reference = axis_plane_reference(origin, direction, gizmo_drag_start_position_,
                                                    axis_world);
        if (!gizmo_rotate_reference_valid_) {
          gizmo_rotate_reference_ = reference;
          gizmo_rotate_reference_valid_ = true;
        }
        gizmo_drag_start_angle_ += axis_ray_angle(origin, direction, gizmo_drag_start_position_,
                                                  axis_world, gizmo_rotate_reference_);
        gizmo_rotate_reference_ = reference;
        angle = gizmo_drag_start_angle_;
        break;
      }
      case GizmoMode::Scale: {
        const float t = axis_ray_parameter(origin, direction, gizmo_drag_start_position_,
                                           axis_world);
        const float base = std::max(std::abs(gizmo_drag_start_t_), 0.001f);
        scale_factor = std::max(0.01f, 1.0f + (t - gizmo_drag_start_t_) / base);
        break;
      }
    }
    apply_gizmo_delta(gizmo_drag_axis_, world_delta, angle, scale_factor);
    document_revision_ += 1;
    if (released) {
      // Commit: restore the start transform, then execute the final one
      // as a single undoable command.
      const Transform final_transform = document_.find(primary_selection_)->transform;
      document_.set_transform(primary_selection_, gizmo_drag_start_transform_);
      gizmo_preview_active_ = false;
      gizmo_drag_axis_ = -1;
      gizmo_rotate_reference_valid_ = false;
      execute(std::make_unique<SetTransformCommand>(primary_selection_, final_transform));
    }
    return;
  }
  // Orbit drag (left button, not on a gizmo axis;
  // suppressed while measure click placement is
  // armed, 132nd cut).
  if (hovered && !measure_owns_left && input.mouse_left &&
      previous_input_.mouse_left) {
    orbit_camera(input.mouse_dx * 0.005f, input.mouse_dy * 0.005f, 0.0f);
  }
  if (viewport_focused_) {
    const float speed = camera_.distance * 0.02f;
    const Vec3 forward = (camera_.target - camera_.position()).normalized();
    const Vec3 right = forward.cross(Vec3{0.0f, 1.0f, 0.0f}).normalized();
    Vec3 move{0.0f, 0.0f, 0.0f};
    if (input.key_down(KeyCode::W)) move = move + forward * speed;
    if (input.key_down(KeyCode::S)) move = move - forward * speed;
    if (input.key_down(KeyCode::D)) move = move + right * speed;
    if (input.key_down(KeyCode::A)) move = move - right * speed;
    if (input.key_down(KeyCode::E)) move = move + Vec3{0.0f, speed, 0.0f};
    if (input.key_down(KeyCode::Q)) move = move - Vec3{0.0f, speed, 0.0f};
    camera_.target = camera_.target + move;
  }
}

void EditorApp::draw_gizmo() {
  probe_.gizmo_visible = false;
  const SceneObject* object = document_.find(primary_selection_);
  if (object == nullptr || !probe_.viewport.valid) {
    return;
  }
  const Vec3 origin_world = object_world_position(primary_selection_);
  float origin_x = 0.0f;
  float origin_y = 0.0f;
  if (!project_to_viewport(origin_world, origin_x, origin_y)) {
    return;
  }
  const Quat parent_quat = object->parent.valid()
                               ? quat_from_mat4(object_world_matrix(object->parent))
                               : Quat{};
  const Quat world_quat = (parent_quat * object->transform.rotation).normalized();
  const float distance = (camera_.position() - origin_world).length();
  const float gizmo_length = distance * std::tan(camera_.fov_y * 0.5f) * 2.0f * 90.0f /
                             std::max(probe_.viewport.height, 1.0f);
  ImDrawList* draw_list = ImGui::GetWindowDrawList();
  const ImU32 colors[3] = {IM_COL32(230, 70, 60, 255), IM_COL32(80, 200, 90, 255),
                           IM_COL32(70, 120, 240, 255)};
  probe_.gizmo_origin_x = origin_x;
  probe_.gizmo_origin_y = origin_y;
  for (int axis = 0; axis < 3; ++axis) {
    const Vec3 dir = gizmo_space_ == GizmoSpace::World
                         ? axis_unit(axis)
                         : world_quat.rotate(axis_unit(axis)).normalized();
    const Vec3 tip_world = origin_world + dir * gizmo_length;
    float tip_x = 0.0f;
    float tip_y = 0.0f;
    if (!project_to_viewport(tip_world, tip_x, tip_y)) {
      continue;
    }
    probe_.gizmo_tip_x[axis] = tip_x;
    probe_.gizmo_tip_y[axis] = tip_y;
    const float thickness = gizmo_drag_axis_ == axis ? 4.0f : 2.5f;
    draw_list->AddLine(ImVec2(origin_x, origin_y), ImVec2(tip_x, tip_y), colors[axis], thickness);
    draw_list->AddCircleFilled(ImVec2(tip_x, tip_y), 4.0f, colors[axis]);
    if (gizmo_mode_ == GizmoMode::Rotate) {
      draw_list->AddCircle(ImVec2(origin_x, origin_y), 26.0f, colors[axis], 32, 1.5f);
    }
  }
  probe_.gizmo_visible = true;
}

Result<rhi::ImageHandle> EditorApp::thumbnail_for(rhi::Device& device, const AssetFileInfo& info) {
  if (!info.registered) {
    return make_error(ErrorCode::NotFound, "asset is not registered");
  }
  const auto it = thumbnails_.find(info.asset_id);
  if (it != thumbnails_.end()) {
    return it->second;
  }
  RenderedImage thumb;
  if (info.kind == AssetKind::Mesh) {
    auto path = manifest_.resolve_verified(project_root_, info.asset_id);
    if (!path.ok()) {
      return path.error();
    }
    auto loaded = load_gltf(device, path.value());
    if (!loaded.ok()) {
      return loaded.error();
    }
    auto rendered = scene_renderer_.render_offscreen(device, loaded.value().scene,
                                                     loaded.value().scene.camera, 128, 128);
    loaded.value().scene.release_gpu(device);
    if (!rendered.ok()) {
      return rendered.error();
    }
    thumb = std::move(rendered.value());
  } else if (info.kind == AssetKind::Texture) {
    auto decoded = decode_image_file(fs::join_path(project_root_, info.relative_path));
    if (!decoded.ok()) {
      return decoded.error();
    }
    thumb.width = decoded.value().width;
    thumb.height = decoded.value().height;
    thumb.rgba = std::move(decoded.value().rgba);
  } else {
    return make_error(ErrorCode::InvalidArgument, "no thumbnail for this asset kind");
  }
  auto uploaded = upload_image(device, thumb.rgba.data(), thumb.width, thumb.height,
                               rhi::Format::R8G8B8A8_UNORM);
  if (!uploaded.ok()) {
    return uploaded.error();
  }
  thumbnails_[info.asset_id] = uploaded.value();
  return uploaded.value();
}

void EditorApp::build_asset_panel(rhi::Device& device) {
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
  probe_.asset_rows.clear();
  probe_.content_entries_shown = 0;
  if (ImGui::Begin("Asset Browser", nullptr, flags)) {
    if (!has_project_) {
      ImGui::TextDisabled("Open a project to browse assets");
      ImGui::End();
      return;
    }
    if (asset_scan_dirty_) {
      scan_assets();
    }
    ImGui::SetNextItemWidth(220.0f);
    if (focus_asset_search_) {
      // Ctrl+F search_content dispatch (ninety-third
      // cut B group).
      ImGui::SetKeyboardFocusHere();
      focus_asset_search_ = false;
    }
    ImGui::InputText("Search", asset_search_, sizeof(asset_search_));
    ImGui::SameLine();
    const char* kinds[] = {"All",  "Mesh",  "Texture", "Material",
                           "Script", "Scene", "Audio",   "Other"};
    ImGui::SetNextItemWidth(120.0f);
    ImGui::Combo("Kind", &asset_kind_filter_, kinds, 8);
    ImGui::SameLine();
    if (ImGui::Button("Rescan")) {
      asset_scan_dirty_ = true;
      scan_assets();
    }
    // Content Browser rows through the shell model: scan +
    // manifest merged by the adapter (manifest wins), search is
    // recursive, kind filter uses the refined AssetKind2.
    const std::vector<shell::ContentEntry> entries =
        panels::content_merged(asset_scan_cache_, manifest_);
    std::optional<shell::AssetKind2> kind_filter;
    if (asset_kind_filter_ > 0) {
      kind_filter = static_cast<shell::AssetKind2>(asset_kind_filter_ - 1);
    }
    const std::string search = asset_search_;
    std::vector<shell::ContentEntry> shown;
    if (!search.empty()) {
      shown = shell::browse_content(entries, "", search, kind_filter);
    } else {
      for (const shell::ContentEntry& e : entries) {
        if (!kind_filter || e.kind == *kind_filter) shown.push_back(e);
      }
    }
    probe_.content_entries_shown = shown.size();
    ImGui::SameLine();
    ImGui::TextDisabled("%zu item(s), %zu folder(s)", shown.size(),
                        shell::content_folders(entries).size());
    std::map<std::string, const AssetFileInfo*> scan_by_path;
    for (const AssetFileInfo& info : asset_scan_cache_) {
      scan_by_path[info.relative_path] = &info;
    }
    ImGui::BeginChild("asset_list",
                      ImVec2(ImGui::GetContentRegionAvail().x * 0.6f, 0.0f), true);
    for (const shell::ContentEntry& entry : shown) {
      const auto scan_it = scan_by_path.find(entry.path);
      const AssetFileInfo* info =
          scan_it == scan_by_path.end() ? nullptr : scan_it->second;
      ImGui::PushID(entry.path.c_str());
      const bool selected = info != nullptr && info->registered &&
                            selected_asset_ == info->asset_id;
      const std::string label = entry.path + "  [" +
                                shell::asset_kind_name(entry.kind) + "]" +
                                (entry.registered ? "  [registered]"
                                                  : "  [not imported]");
      if (ImGui::Selectable(label.c_str(), selected)) {
        if (info != nullptr && info->registered) {
          selected_asset_ = info->asset_id;
        }
      }
      if (info != nullptr && info->registered) {
        probe_.asset_rows[info->asset_id] = current_item_rect();
      }
      ImGui::SameLine();
      ImGui::TextDisabled("%llu bytes",
                          static_cast<unsigned long long>(entry.size_bytes));
      if (!entry.registered) {
        ImGui::SameLine();
        if (ImGui::Button("Import")) {
          import_asset(entry.path);
        }
      }
      ImGui::PopID();
    }
    ImGui::EndChild();
    ImGui::SameLine();
    ImGui::BeginChild("asset_detail", ImVec2(0.0f, 0.0f), true);
    const AssetRecord* record = manifest_.find(selected_asset_);
    if (record == nullptr) {
      ImGui::TextDisabled("Select a registered asset");
    } else {
      ImGui::Text("Path: %s", record->relative_path.c_str());
      ImGui::Text("ID: %s", record->id.to_string().c_str());
      ImGui::Text("SHA-256: %.16s...", record->sha256_hex.c_str());
      const Status verified = manifest_.verify_asset(project_root_, record->id);
      if (verified.ok()) {
        ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.4f, 1.0f), "File verified");
      } else {
        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.3f, 1.0f), "%s", verified.error().message.c_str());
        if (ImGui::Button("Relocate by content hash")) {
          relocate_asset(record->id);
        }
      }
      AssetFileInfo info;
      info.relative_path = record->relative_path;
      info.kind = record->kind;
      info.registered = true;
      info.asset_id = record->id;
      auto thumb = thumbnail_for(device, info);
      if (thumb.ok()) {
        ImGui::Image(static_cast<ImTextureID>(thumb.value()), ImVec2(96.0f, 96.0f));
      }
      ImGui::Text("References:");
      const auto references = references_of(record->id);
      if (references.empty()) {
        ImGui::TextDisabled("  (none)");
      }
      for (const ObjectId ref : references) {
        const SceneObject* object = document_.find(ref);
        if (object != nullptr && ImGui::Selectable(object->name.c_str())) {
          select(ref, false);
        }
      }
      if (primary_selection_.valid()) {
        if (record->kind == AssetKind::Mesh && ImGui::Button("Assign as Mesh")) {
          const SceneObject* object = document_.find(primary_selection_);
          if (object != nullptr) {
            Components components = object->components;
            components.mesh = MeshComponent{record->id};
            set_components(primary_selection_, components);
          }
        }
        if (record->kind == AssetKind::Material && ImGui::Button("Assign as Material")) {
          const SceneObject* object = document_.find(primary_selection_);
          if (object != nullptr) {
            Components components = object->components;
            if (!components.material.has_value()) {
              components.material = MaterialComponent{};
            }
            components.material->asset = record->id;
            set_components(primary_selection_, components);
          }
        }
      }
    }
    ImGui::EndChild();
  }
  ImGui::End();
}

void EditorApp::build_history_panel() {
  // Shell History window (117th cut): same 116
  // body over the same live timeline as the
  // registered undo_history panel, so the two
  // windows can never disagree. Row clicks jump
  // transactionally; a jump that moved the cursor
  // bumps the document revision.
  ImGui::SetNextWindowSize(ImVec2(320.0f * last_dpi_, 300.0f * last_dpi_), ImGuiCond_FirstUseEver);
  if (ImGui::Begin("History", &show_history_)) {
    const ImVec2 pos = ImGui::GetWindowPos();
    probe_.history_panel = UiRect{pos.x, pos.y, ImGui::GetWindowWidth(), ImGui::GetWindowHeight(), true};
    refresh_localized_copy();
    const std::size_t cursor_before = undo_history_cursor();
    undohistory116::Probe116 history_probe;
    const std::string error =
        undohistory116::render_history_body116(
            &history_impl_->history, &history_probe,
            undohistory117::copy117(
                settings_impl_->settings.language.current));
    if (!error.empty()) {
      last_error_ = error;
      status_message_ = error;
    } else if (undo_history_cursor() != cursor_before) {
      document_revision_ += 1;
      prune_selection_after_jump(document_, &selection_,
                                 &primary_selection_);
    }
  }
  ImGui::End();
}

void EditorApp::build_status_bar() {
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  const float height = 24.0f * last_dpi_;
  ImGui::SetNextWindowPos(ImVec2(0.0f, display.y - height), ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(display.x, height), ImGuiCond_Always);
  const ImGuiWindowFlags flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
                                 ImGuiWindowFlags_NoScrollbar;
  if (ImGui::Begin("StatusBar", nullptr, flags)) {
    ImGui::Text("%s", dirty() ? "Unsaved changes" : "Saved");
    probe_.save_indicator = current_item_rect();
    ImGui::SameLine();
    ImGui::Text("| Objects: %zu", document_.object_count());
    ImGui::SameLine();
    ImGui::Text("| Theme: %s", ui_.theme_name().c_str());
    ImGui::SameLine();
    ImGui::Text("| %s", status_message_.c_str());
    if (!last_error_.empty()) {
      ImGui::SameLine();
      // Error copy in the theme's error token (the
      // caller-pushed duty from the 108th cut),
      // not a hard-coded red that ignores the theme.
      ImVec4 error_color(1.0f, 0.35f, 0.3f, 1.0f);
      theme108::ThemeState theme_state;
      if (theme109::make_state(ui_.theme_name(),
                               ui_.theme_switch_count(),
                               &theme_state)
              .empty()) {
        (void)theme109::token_imvec4(
            theme_state, theme108::Token::Error,
            &error_color);
      }
      ImGui::TextColored(error_color, "| %s", last_error_.c_str());
    }
  }
  ImGui::End();
}

}  // namespace wf::editor
