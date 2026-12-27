#pragma once

// WEFTFORGE editor application state and panels (ADR-0007/0008).
//
// EditorApp owns the document, manifest, command stack and all editor-
// only state (selection, camera, gizmo, panel state). Every document
// mutation goes through the command stack; panels are thin views over
// the programmatic operation API below, which the headless script runner
// and the tests drive through the same paths as mouse input.
//
// Verification hooks: after each frame the app records UiProbe rects for
// key widgets (hierarchy rows, viewport, inspector fields, asset rows,
// gizmo axes) so tests can inject clicks at real layout coordinates.

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/editor/asset_library.h"
#include "weftforge/editor/commands.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/document_io.h"
#include "weftforge/editor/editor_actions94.h"
#include "weftforge/editor/editor_dispatch93.h"
#include "weftforge/editor/editor_registry73.h"
#include "weftforge/editor/editor_window75.h"
#include "weftforge/editor/minimap.h"
#include "weftforge/editor/minimap_teleport.h"
#include "weftforge/editor/physics_panel.h"
#include "weftforge/editor/project.h"
#include "weftforge/editor/ui_context.h"
#include "weftforge/editor/ui_renderer.h"
#include "weftforge/platform/window.h"
#include "weftforge/render/renderer.h"
#include "weftforge/rhi/rhi.h"
#include "weftforge/scene/scene.h"

namespace wf::aicl_host {
class AiclConsoleModel;
}  // namespace wf::aicl_host

namespace wf::editor {
// Session / multi-slot types (126th cut) live in
// editor_session126.h, which includes ImGui;
// forward-declared here so this header stays
// ImGui-free.
namespace session126 {
struct Session126;
struct SessionStartup126;
}  // namespace session126

struct UiRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  bool valid = false;
  float center_x() const { return x + width * 0.5f; }
  float center_y() const { return y + height * 0.5f; }
  bool contains(float px, float py) const {
    return valid && px >= x && px <= x + width && py >= y && py <= y + height;
  }
};

struct UiProbe {
  UiRect viewport;
  UiRect menu_bar;
  std::map<ObjectId, UiRect> hierarchy_rows;
  std::map<ObjectId, UiRect> hierarchy_hide_boxes;
  std::map<ObjectId, UiRect> hierarchy_lock_boxes;
  std::map<AssetId, UiRect> asset_rows;
  UiRect inspector_position[3];
  UiRect inspector_scale[3];
  UiRect inspector_metallic;
  UiRect inspector_name;
  UiRect save_indicator;
  UiRect history_panel;
  UiRect minimap_canvas;
  UiRect minimap_window;
  bool minimap_visible = false;
  UiRect physics_window;
  UiRect physics_canvas;
  bool physics_visible = false;
  std::size_t physics_overlay_lines = 0;  // segments drawn last frame
  // Gizmo axis screen endpoints (origin -> tip) for the primary selection.
  float gizmo_origin_x = 0.0f;
  float gizmo_origin_y = 0.0f;
  float gizmo_tip_x[3] = {0.0f, 0.0f, 0.0f};
  float gizmo_tip_y[3] = {0.0f, 0.0f, 0.0f};
  bool gizmo_visible = false;
  // Fifty-second cut: docking + panel-adapter evidence.
  UiRect dockspace;
  UiRect aicl_panel;
  bool aicl_visible = false;
  std::size_t outliner_rows_shown = 0;
  std::size_t details_rows_shown = 0;
  std::size_t content_entries_shown = 0;
  std::size_t aicl_scripts_shown = 0;
  // Seventy-fifth cut: registry View menu / docking
  // seed / stub panel evidence. Stub panels are
  // data-layer windows, explicitly labelled as such;
  // real-window GUI rendering is NOT_VERIFIED (the
  // development VM has no DISPLAY).
  std::size_t registry_panels_total = 0;
  std::size_t registry_panels_visible = 0;
  std::size_t registry_stub_panels_submitted = 0;
  std::size_t view_menu_categories = 0;
  std::size_t view_menu_items = 0;
  // One-hundred-ninth cut: View > Theme submenu
  // evidence. theme_name is the current persisted
  // theme name ("dark" / "light" /
  // "high_contrast"); theme_menu_items is the
  // submenu item count (3) whether or not the menu
  // is open this frame. Real-window GUI rendering
  // is NOT_VERIFIED (no DISPLAY).
  std::string theme_name = "dark";
  std::size_t theme_menu_items = 0;
  std::uint64_t theme_switch_count = 0;
  // One-hundred-eleventh cut: settings panel
  // mounted in the 66-panel app registry (the
  // historical registry73 default stays 65).
  // language_tag is the applied UI copy language
  // ("en" / "zh-CN"); effective_dpi is the DPI
  // fed to UiContext (host * settings scale).
  // Real-window GUI rendering is NOT_VERIFIED
  // (no DISPLAY); CJK glyphs in the real-window
  // font atlas are NOT_VERIFIED.
  bool settings_visible = false;
  std::size_t settings_panel_rows = 0;
  std::string language_tag = "en";
  std::uint64_t language_switch_count = 0;
  std::uint64_t language_fallback_count = 0;
  int settings_dpi_milli = 1000;
  float effective_dpi = 1.0f;
  std::uint64_t settings_revision = 0;
  // One-hundred-fifteenth cut: command palette
  // overlay mounted (Ctrl+Shift+P / Ctrl+P).
  // Real window / click / key / GPU NOT_VERIFIED.
  bool palette_open = false;
  std::size_t palette_rows = 0;
  int palette_selected = -1;
  std::size_t palette_hits = 0;
  UiRect palette_overlay;
  UiRect palette_search;
  UiRect palette_selected_row;
  // One-hundred-seventeenth cut: undo history
  // panel registered as the 67th app-registry
  // panel and mounted over the live command
  // timeline (editor_undohistory116/117.h).
  // Real window / click / GPU NOT_VERIFIED.
  bool undo_history_visible = false;
  std::size_t undo_history_cursor = 0;
  std::size_t undo_history_total = 0;
  std::size_t undo_history_rows = 0;
  std::size_t undo_history_branch_rows = 0;
  std::size_t undo_history_branches = 0;
  std::size_t undo_history_retained = 0;
  // One-hundred-eighteenth cut: recent files /
  // project browser panel registered as the 68th
  // app-registry panel (editor_recent118.h).
  // Real window / click / GPU NOT_VERIFIED.
  bool recent_visible = false;
  std::size_t recent_count = 0;
  std::size_t recent_pinned = 0;
  std::size_t recent_missing = 0;
  std::size_t recent_rows = 0;
  std::size_t browser_files = 0;
  std::size_t browser_scenes = 0;
  std::size_t browser_scripts = 0;
  std::size_t browser_assets = 0;
  bool browser_marker_found = false;
  // One-hundred-nineteenth cut: recent-list ini
  // persistence (editor_recent119.h), fifth
  // sibling under the opt-in host directory.
  // recent_persisted is true only on a clean
  // seed/load startup; recent_ini_decision is
  // disabled / seed_default / load_existing /
  // refused_named. Real window / click / GPU
  // NOT_VERIFIED.
  bool recent_persisted = false;
  std::string recent_ini_decision = "disabled";
  std::size_t recent_ini_writes = 0;
  // One-hundred-twentieth cut: toast /
  // notification overlay (editor_toast120.h).
  // An overlay, not a registered panel: the app
  // registry stays at 68 panels. toast_rows is
  // the cards drawn last frame; the totals are
  // the queue's lifetime merged / evicted /
  // expired counters. Real window / click / GPU
  // NOT_VERIFIED.
  std::size_t toast_count = 0;
  std::size_t toast_rows = 0;
  std::size_t toast_merged_total = 0;
  std::size_t toast_evicted_total = 0;
  std::size_t toast_expired_total = 0;
  UiRect toast_overlay;
  // One-hundred-twenty-first cut: drag-and-drop
  // file import (editor_dragdrop121.h). A
  // behaviour plus a transient hover overlay,
  // not a registered panel: the app registry
  // stays at 68 panels. content_browser is the
  // Content Browser window rect captured each
  // frame (the primary import drop zone);
  // drag_hovering / drag_zone_rect mirror the
  // hover state machine; the drop counts are
  // the drop queue summary. Real window / real
  // OS drag-and-drop / GPU NOT_VERIFIED.
  UiRect content_browser;
  bool drag_hovering = false;
  bool drag_accept = false;
  UiRect drag_zone_rect;
  std::size_t drop_queued = 0;
  std::size_t drop_ready = 0;
  std::size_t drop_failed = 0;
  std::size_t drop_cancelled = 0;
  // One-hundred-twenty-third cut: autosave /
  // crash recovery (editor_autosave123.h). A
  // behaviour plus a transient prompt overlay,
  // not a registered panel: the app registry
  // stays at 68 panels. recovery_prompt mirrors
  // the prompt card drawn last frame;
  // autosave_dirty mirrors the scheduler's dirty
  // observation. Real window / real click / GPU
  // / real crash-recovery flow NOT_VERIFIED.
  bool autosave_enabled = true;
  // One-hundred-twenty-fourth cut: the persisted
  // autosave config mirrored from the settings
  // model / live scheduler (kept in sync
  // transactionally, see set_autosave_config124).
  int autosave_interval_seconds = 120;
  std::size_t autosave_payload_cap_bytes =
      8u * 1024u * 1024u;
  bool autosave_dirty = false;
  bool recovery_prompt = false;
  UiRect recovery_prompt_rect;
  std::size_t autosaves_written = 0;
  std::size_t autosave_write_refusals = 0;
  // One-hundred-twenty-fifth cut: multi-document
  // tabs (editor_multidoc125.h). Chrome plus a
  // modal close-confirmation overlay, not a
  // registered panel: the app registry stays at
  // 68 panels. tab_bar mirrors the strip drawn
  // last frame (above the dockspace);
  // multidoc_dirty mirrors the dirty tab count;
  // close_confirm mirrors the standing
  // confirmation card. Real window / real click
  // / GPU NOT_VERIFIED.
  UiRect tab_bar;
  std::size_t multidoc_count = 0;
  std::size_t multidoc_dirty = 0;
  std::size_t multidoc_tabs_drawn = 0;
  std::uint64_t multidoc_active_id = 0;
  bool close_confirm = false;
  UiRect close_confirm_rect;
  // One-hundred-twenty-sixth cut: per-tab
  // autosave slots + session persistence
  // (editor_session126.h). Behaviour plus a
  // transient prompt-queue overlay, not a
  // registered panel: the app registry stays at
  // 68 panels. autosave_slots mirrors the slot
  // count (one per tab, inactive dirty tabs
  // included); recovery_prompts mirrors the
  // undecided prompt queue length;
  // session_restored_tabs / refusals mirror the
  // startup restore outcome. Real window / real
  // click / GPU / real crash flow NOT_VERIFIED.
  std::size_t autosave_slots = 0;
  std::size_t recovery_prompts = 0;
  std::size_t session_restored_tabs = 0;
  std::size_t session_restore_refusals = 0;
  // One-hundred-twenty-eighth cut: global
  // find/replace overlay mounted
  // (editor_findreplace128.h over the 127th cut
  // data layer). An overlay, not a registered
  // panel: the app registry stays at 68 panels.
  // findreplace_hits is the true total,
  // findreplace_rows the preview rows drawn last
  // frame. Real window / click / key / GPU
  // NOT_VERIFIED.
  bool findreplace_open = false;
  std::size_t findreplace_hits = 0;
  std::size_t findreplace_rows = 0;
  int findreplace_selected = -1;
  UiRect findreplace_overlay;
  UiRect findreplace_query;
  UiRect findreplace_replace_all;
  // One-hundred-twenty-ninth cut: scene outline
  // minimap section inside the Hierarchy panel
  // (editor_outlinemap129.h). A section of an
  // existing panel, not a registered panel: the
  // app registry stays at 68 panels. Distinct
  // from the Debug Minimap chunk view above.
  // Real window / click / wheel / GPU
  // NOT_VERIFIED.
  UiRect outlinemap_canvas;
  std::size_t outlinemap_entities = 0;
  std::size_t outlinemap_selected_drawn = 0;
  bool outlinemap_viewport_drawn = false;
  int outlinemap_ppm_milli = 0;
  // One-hundred-thirtieth cut: camera bookmarks
  // section inside the Viewport panel
  // (editor_camerabookmark130.h). A section of
  // an existing panel, not a registered panel:
  // the app registry stays at 68 panels.
  // camerabookmark_count mirrors the bookmark
  // list, camerabookmark_drawn the buttons drawn
  // last frame, camerabookmark_ini_decision the
  // four-state ini startup. Real window / click
  // / key / GPU NOT_VERIFIED.
  UiRect camerabookmark_save;
  UiRect camerabookmark_first;
  std::size_t camerabookmark_count = 0;
  std::size_t camerabookmark_drawn = 0;
  std::string camerabookmark_selected;
  std::string camerabookmark_ini_decision = "disabled";
  std::size_t camerabookmark_ini_writes = 0;
  // One-hundred-thirty-first cut: measure tool
  // section + overlay inside the Viewport panel
  // (editor_measure131.h). Not a registered
  // panel: registry stays 68. measure_count
  // mirrors the measurement list, measure_drawn
  // the list buttons drawn last frame,
  // measure_pending the pending point count,
  // measure_segments the overlay segments drawn.
  // Real window / click / GPU NOT_VERIFIED.
  UiRect measure_add;
  UiRect measure_first;
  std::size_t measure_count = 0;
  std::size_t measure_drawn = 0;
  std::size_t measure_pending = 0;
  int measure_segments = 0;
  std::uint64_t measure_selected_id = 0;
  // One-hundred-thirty-second cut: viewport
  // click placement for the measure tool
  // (editor_measure132.h). measure_click_toggle
  // is the arming checkbox in the measure
  // section, measure_click_armed mirrors the
  // armed state, measure_click_placed the points
  // placed by clicks this session. Real window /
  // real click / GPU NOT_VERIFIED.
  UiRect measure_click_toggle;
  bool measure_click_armed = false;
  std::size_t measure_click_placed = 0;
  // One-hundred-thirty-fifth cut: entity layers
  // / visibility groups section inside the
  // Hierarchy panel (editor_layers135.h over the
  // 134th-cut data layer). A section of an
  // existing panel, not a registered panel: the
  // app registry stays at 68 panels.
  // layers_count mirrors the layer list,
  // layers_drawn the rows drawn last frame,
  // layers_selected the selected layer id,
  // layers_ini_decision the four-state ini
  // startup. Real window / click / GPU
  // NOT_VERIFIED.
  UiRect layers_new;
  std::size_t layers_count = 1;
  std::size_t layers_drawn = 0;
  std::uint64_t layers_selected = 1;
  std::string layers_ini_decision = "disabled";
  std::size_t layers_ini_writes = 0;
};

enum class GizmoMode { Translate, Rotate, Scale };
enum class GizmoSpace { World, Local };

class EditorApp : public dispatch93::ShortcutHost93 {
 public:
  EditorApp();
  ~EditorApp();
  EditorApp(const EditorApp&) = delete;
  EditorApp& operator=(const EditorApp&) = delete;

  // Initializes UI context/renderer and the scene renderer. `color_format`
  // is the swapchain (or screenshot target) format.
  Status init(rhi::Device& device, rhi::Format color_format);
  void shutdown(rhi::Device& device);

  // --- ini layout persistence (ninety-third cut B) -----------------------
  // Opt-in by the host before init(): the real-window
  // host (apps/editor --x11/--win32/--cocoa) enables
  // it with its work dir; headless/scripted runs and
  // tests stay deterministic (io.IniFilename=nullptr).
  // When enabled, init() version-checks the layout
  // ini through dispatch93::decide_ini_startup: a
  // version mismatch / corrupt file / bad directory
  // is a named refusal in layout_ini_status() and
  // the status bar, io.IniFilename stays nullptr and
  // neither ini file is overwritten (no silent
  // upgrade). On a clean seed/load, io.IniFilename
  // points at the versioned ImGui ini sibling and
  // shutdown() writes the layout ini through the
  // layout53 serializer. Real-window GUI remains
  // NOT_VERIFIED headless (no DISPLAY).
  void set_layout_ini_config(bool enabled,
                             const std::string& directory) {
    ini_config_.enabled = enabled;
    ini_config_.directory = directory;
  }
  const dispatch93::IniStartup93& layout_ini_startup() const {
    return ini_startup_;
  }
  const std::string& layout_ini_status() const {
    return ini_startup_.status;
  }
  const shell::DockLayout& current_layout() const {
    return current_layout_;
  }

  // --- Theme (one-hundred-ninth cut B) -----------------------------------
  // The 108th cut's theme token layer wired in:
  // UiContext owns the current theme and every
  // style rebuild (init, DPI reset) applies it --
  // a DPI change never resets back to a hard-coded
  // default. The View menu's Theme submenu
  // (Dark / Light / High Contrast) calls
  // set_theme(); an illegal name is refused by
  // name with the theme untouched and the refusal
  // in last_error_/status bar. Persistence rides
  // the same opt-in host config as the layout ini
  // (set_layout_ini_config): init() loads the
  // versioned theme ini sibling, shutdown() writes
  // it back; an illegal persisted value is a
  // named refusal in
  // theme_status(), the file is preserved and
  // never overwritten. Headless/scripted runs stay
  // deterministic (dark default, no file). Real
  // window GUI is NOT_VERIFIED headless (no
  // DISPLAY).
  std::string set_theme(const std::string& name);
  const std::string& theme_name() const {
    return ui_.theme_name();
  }
  std::uint64_t theme_switch_count() const {
    return ui_.theme_switch_count();
  }
  const std::string& theme_status() const {
    return theme_status_;
  }
  bool theme_persistence_active() const {
    return theme_persistence_active_;
  }

  // --- Settings (one-hundred-eleventh cut B) ------------------------------
  // The 110th cut's unified settings model mounted:
  // the settings panel is registered in the app
  // registry (65 historical panels + settings =
  // 66 at the 111th cut, 67 since the undo history
  // panel registered at the 117th, hidden by
  // default, View menu visible, real
  // rendering, labelled stubs 0) and the four
  // application ends are wired -- language applied
  // to menu / View panel-title copy (i18n106,
  // fallback explicit and counted), shortcut
  // rebinds dispatched through dispatch93
  // (conflict / reserved / non-polled main key
  // refused by name), settings DPI applied to
  // UiContext as a user scale over the host DPI
  // (theme-aware reset, theme never stomped), and
  // layout visibility applied to the docked
  // windows. Every setter is transactional: an
  // illegal value refuses by name with the live
  // state untouched and the refusal in
  // last_error/status bar. Persistence rides the
  // same opt-in host config as the layout/theme
  // inis (fourth sibling
  // shuttleforge_editor_settings.v1.ini); a
  // malformed file is a named refusal in
  // settings_status(), preserved byte-identical.
  // Named limits: docked window titles stay their
  // stable English window75 titles, Theme submenu
  // and settings-panel internal labels stay
  // English (not in the i18n106 table), CJK
  // glyphs in the real-window font atlas are
  // NOT_VERIFIED, no chord-capture widget yet.
  // Real window GUI is NOT_VERIFIED headless.
  std::string set_language(const std::string& tag);
  std::string language_tag() const;
  std::uint64_t language_switch_count() const;
  std::uint64_t language_fallback_count() const;
  // Localized menu/panel copy label by i18n key
  // ("menu.file", "panel.settings", ...); "" for
  // an unknown key.
  std::string localized_label(const std::string& key) const;
  std::string set_settings_dpi_milli(int dpi_milli);
  int settings_dpi_milli() const;
  float effective_dpi() const { return last_dpi_; }
  float host_dpi() const { return host_dpi_; }
  std::string rebind_shortcut(const std::string& action_id,
                              const std::string& chord);
  std::string reset_shortcuts();
  std::string shortcut_chord(
      const std::string& action_id) const;
  bool settings_panel_visible() const {
    return registry_panel_visible("settings");
  }
  std::string set_settings_panel_visible(bool visible) {
    return set_registry_panel_visible("settings", visible);
  }
  std::uint64_t settings_revision() const;
  const std::string& settings_status() const;
  bool settings_persistence_active() const;

  // --- Shortcut dispatch (ninety-third cut B) ------------------------------
  // All 29 master-table chords (editor_shortcuts73.h)
  // dispatch through dispatch93 and execute here;
  // reserved chords and conflicts refuse by name
  // before any action. Real key presses are
  // NOT_VERIFIED headless.
  //
  // Ninety-fourth cut B group: the eight actions
  // dispatch93 refused for lack of a backend
  // (save-as/play/stop/import/add-node/keyframe/
  // find/reset-details) execute through the
  // editor_actions94.h backends held in actions94_.
  // The programmatic API below is what a native file
  // dialog / palette / find bar would drive; the
  // native dialog itself is NOT_VERIFIED (does not
  // exist yet) and PIE runtime simulation is
  // NOT_VERIFIED -- play/stop drive the PlayMode
  // state machine + sequencer transport only.
  dispatch93::DispatchResult93 execute_shortcut_action(
      const std::string& action_id) override;
  dispatch93::DispatchResult93 dispatch_shortcut_event(
      const dispatch93::KeyEvent93& event,
      dispatch93::ShortcutContext context);
  const dispatch93::DispatchResult93& last_shortcut_dispatch()
      const {
    return last_shortcut_dispatch_;
  }
  dispatch93::ShortcutContext shortcut_context() const {
    return shortcut_context_;
  }

  // --- Command palette (115th cut B) --------------------------------------
  // The 114th cut data layer mounted as a centered
  // overlay: Ctrl+Shift+P (master table since cut
  // 73) and Ctrl+P (alias registered in the app
  // table, 30 chords over the historical 29) both
  // toggle it through dispatch93. While open the
  // keyboard belongs to the palette (Up/Down wrap,
  // Enter executes and closes, refused Enter/click
  // stays open named, Escape/toggle closes, typed
  // text edits the query, other chords consumed);
  // while closed dispatch is unchanged and its
  // TextEdit rule keeps both toggle chords from
  // firing inside a text field. Row click
  // executes. Execution goes to the 114 backends
  // (this host / actions54 with real callbacks /
  // settings setters), and setting/panel outcomes
  // apply to theme/language/DPI/visibility ends.
  // A rebound Ctrl+P holder refuses alias
  // registration by name (palette_status) and the
  // primary chord still toggles. Real window /
  // click / key press / GPU upload NOT_VERIFIED.
  std::string open_command_palette();
  std::string close_command_palette();
  std::string toggle_command_palette();
  bool command_palette_open() const;
  std::string set_command_palette_query(
      const std::string& query);
  std::string command_palette_query() const;
  int command_palette_selected() const;
  std::size_t command_palette_hits() const;
  const std::string& palette_status() const;

  // --- Undo history panel (117th cut B) -----------------------------------
  // The 116th cut's history model registered as
  // the 67th app-registry panel (undo_history,
  // Tools, hidden by default) and mounted: this
  // app's live command timeline IS the model --
  // execute() routes real Commands through the
  // 116 adapter over the real document, undo/redo
  // and jump-to are its transactional operations,
  // the save point / dirty state are the model's,
  // and a new edit after undo retains the redo
  // suffix as a marked branch instead of clearing
  // it. The shell History window and the registry
  // panel draw the same body over the same model.
  // Retained branches are evidence: not
  // re-appliable, not persisted. Real window /
  // click / GPU NOT_VERIFIED.
  bool undo_history_panel_visible() const {
    return registry_panel_visible("undo_history");
  }
  std::string set_undo_history_panel_visible(bool visible) {
    return set_registry_panel_visible("undo_history",
                                      visible);
  }
  std::size_t undo_history_cursor() const;
  std::size_t undo_history_total() const;
  std::size_t undo_history_branch_count() const;
  std::size_t undo_history_retained_count() const;
  const std::string& undo_history_status() const;
  // Transactional jump to a cursor position
  // (0 = initial state); "" on success, the named
  // 116 refusal otherwise, state untouched on an
  // illegal target.
  std::string jump_to_history(std::size_t target);
  // Labels oldest-first / in redo order, from the
  // live timeline (retained branch labels are in
  // the panel, not here).
  std::vector<std::string> undo_labels() const;
  std::vector<std::string> redo_labels() const;

  // --- Recent files / project browser (118th cut B) ----------------------
  // The recent118 data layer registered as the
  // 68th app-registry panel (recent_projects,
  // Content, hidden by default) and mounted:
  // opening / creating / saving a project records
  // its root (de-duplicated, capacity-bounded,
  // pinned entries protected) and rescans the
  // browser over the real project directory
  // (marker probe + scene/script/asset counts);
  // clicking a project row reopens it through
  // open_project, pin buttons toggle pins, and
  // vanished paths are marked missing, never
  // silently deleted. Display paths are
  // desensitized (home masked). Real window /
  // click / GPU NOT_VERIFIED.
  //
  // Persistence (119th cut B, editor_recent119.h):
  // the fifth versioned ini sibling
  // (shuttleforge_editor_recent.v1.ini) under the
  // same opt-in host config as the layout/theme/
  // settings inis (set_layout_ini_config). init()
  // restores the list on a clean load; a
  // malformed file is a named refusal in
  // recent_ini_status() and the status bar,
  // preserved byte-identical and never seeded
  // over. Open/create/save records, pin toggles
  // and shutdown write back atomically, but only
  // on a clean seed/load startup; disabled runs
  // stay session-only and write no file.
  bool recent_panel_visible() const {
    return registry_panel_visible("recent_projects");
  }
  std::string set_recent_panel_visible(bool visible) {
    return set_registry_panel_visible("recent_projects",
                                      visible);
  }
  std::size_t recent_count() const;
  std::size_t recent_pinned_count() const;
  std::size_t recent_missing_count() const;
  std::size_t browser_file_count() const;
  bool browser_marker_found() const;
  const std::string& recent_status() const;
  // 119th cut persistence surface: active only on
  // a clean seed/load startup; decision is
  // disabled / seed_default / load_existing /
  // refused_named; writes counts atomic ini
  // writes this session (record / pin / shutdown).
  bool recent_persistence_active() const;
  std::string recent_ini_decision() const;
  const std::string& recent_ini_status() const;
  std::size_t recent_ini_writes() const;

  // --- Toast notifications (120th cut B) ---------------------------------
  // The toast120 queue mounted as a bottom-right
  // overlay above the status bar. It is an
  // overlay, not a registered panel (no dock
  // slot / View toggle / visibility state, the
  // command-palette precedent), so the app
  // registry stays at 68 panels and the View
  // menu / dock seed / settings rows / i18n
  // table / palette catalog do not ripple; only
  // the authored zh copy merges into the CJK
  // atlas. Real events push toasts: project save
  // success / failure (failure carries a
  // retry-save action), project open success /
  // failure (failure carries an
  // open-recent-projects action), an
  // interrupted-save warning, theme / language
  // switches, and any status-bar error change
  // (de-duplicated by message, merging with the
  // specific save/open error toasts instead of
  // doubling). Levels: 0 info / 1 success /
  // 2 warning / 3 error. ttl_seconds 0 = sticky.
  // Action ids this host runs: "retry_save",
  // "open_recent_projects", "open_settings"; an
  // unknown action id refuses by name with the
  // toast standing (transactional dispatch in
  // toast120::invoke_action120). Toasts are
  // session state, not persisted. Real window /
  // click / GPU NOT_VERIFIED.
  std::string push_toast120(int level,
                            const std::string& title,
                            const std::string& message,
                            const std::string& dedup_key,
                            double ttl_seconds,
                            const std::string& action_id,
                            const std::string& action_label);
  std::string dismiss_toast120(std::uint64_t id);
  std::string invoke_toast_action120(std::uint64_t id);
  std::string clear_toasts120();
  std::size_t toast_count() const;
  std::size_t toast_merged_total() const;
  std::size_t toast_evicted_total() const;
  std::size_t toast_expired_total() const;
  const std::string& toast_status() const;

  // --- Drag-and-drop file import (121st cut B) --------------------------
  // The dragdrop121 layer mounted as a behaviour
  // plus hover overlay. It is not a registered
  // panel (no dock slot / View toggle /
  // visibility state, the toast120 precedent),
  // so the app registry stays at 68 panels and
  // the View menu / dock seed / settings rows /
  // i18n table / palette catalog do not ripple;
  // only the authored zh copy merges into the
  // CJK atlas. drag_enter121 / drag_over121 /
  // drag_leave121 feed the hover state machine
  // with zone rects from the frame probe
  // (Content Browser window, viewport); every
  // refusal is named with the hover state
  // untouched. drop_files121 is the drop path
  // API entry a platform drag source calls with
  // OS paths: the app stats each file, reads
  // its head, classifies by extension + magic,
  // enqueues the batch (failure-isolated,
  // duplicate / capacity named; .wmfproj packs
  // delegate to the actions94 import55 queue
  // and refuse by name without a validated
  // manifest), drains the queue and pushes the
  // toast120 import result. It returns "" when
  // every file queued and readied, otherwise
  // the first named refusal / failure (accepted
  // files still import-plan; ready is
  // classified+planned, registered=false, real
  // import NOT_VERIFIED). Real OS drag-and-drop
  // / window / GPU NOT_VERIFIED.
  std::string drag_enter121(std::size_t file_count,
                            float x, float y);
  std::string drag_over121(float x, float y);
  std::string drag_leave121();
  std::string drop_files121(
      const std::vector<std::string>& paths,
      const std::string& dest_folder);
  bool drag_hovering121() const;
  std::size_t drop_queued121() const;
  std::size_t drop_ready121() const;
  std::size_t drop_failed121() const;
  const std::string& drop_status121() const;
  // Platform drag sources (122nd cut B group):
  // frame() consumes WindowEvent DragEntered /
  // DragOver / DragLeft / FilesDropped from the
  // Win32 WM_DROPFILES, Cocoa NSDragging and
  // X11 Xdnd backends through the dragsource122
  // adapter into the hover machine and
  // drop_files121 above. This is the adapter's
  // describe line (counters, Xdnd session state,
  // NOT_VERIFIED caliber). Real OS drag-and-drop
  // / window / GPU NOT_VERIFIED.
  std::string drag_platform_status122() const;

  // --- Autosave / crash recovery (123rd cut B) -------------------------
  // The autosave123 data layer mounted as a
  // behaviour plus a transient prompt overlay.
  // It is not a registered panel (no dock slot /
  // View toggle / visibility state, the toast120
  // precedent), so the app registry stays at 68
  // panels and the View menu / dock seed /
  // settings rows / i18n table / palette catalog
  // do not ripple; only the authored zh copy
  // merges into the CJK atlas. The frame clock
  // ticks the scheduler against the live 116
  // history view (dirty = cursor off the save
  // point or save point superseded); when due
  // (enabled, dirty for one interval, revision
  // not yet autosaved, no undecided prompt) the
  // document JSON is written atomically to
  // shuttleforge_autosave123.recovery in the
  // project root with a toast120 notification. A
  // manual save, a clean transition and a clean
  // shutdown remove the recovery file, so its
  // presence at project open raises the recovery
  // prompt (recover / discard / later, resolved
  // transactionally); a malformed recovery file
  // is a named refusal, preserved byte-identical.
  // The interval config was session state in the
  // 123rd cut; the 124th cut folds it into the
  // settings110 model + ini (below). Action
  // ints at this ImGui-free boundary: 0 recover /
  // 1 discard / 2 later; anything else refuses
  // by name with the prompt standing. Real
  // window / click / GPU / real process crash
  // recovery NOT_VERIFIED.
  std::string set_autosave_config123(bool enabled,
                                     double interval_s);
  bool autosave_enabled123() const;
  double autosave_interval123() const;
  // --- Autosave config in settings (124th cut B) ----------------------
  // The config (enabled / interval 5..3600 whole
  // seconds / payload cap 1 KiB..64 MiB) lives in
  // the settings110 model, persists in the
  // shuttleforge_editor_settings.v1.ini autosave
  // block (four startup states; malformed file
  // preserved byte-identical, shutdown writes
  // only on a clean seed/load; a pre-124 file
  // without the block loads defaults), shows as
  // bilingual rows in the settings panel's
  // Autosave section, and applies transactionally
  // to the live scheduler: panel edits, the
  // startup load and these setters all move the
  // model and the live config together or neither
  // (illegal values refused by name, both ends
  // untouched). set_autosave_config123 above now
  // routes through the same path, so its interval
  // must be whole seconds (fractional refuses by
  // name instead of silently rounding) and it
  // keeps the model's payload cap. Behaviour,
  // not a panel: registry stays 68. Real window /
  // click / GPU NOT_VERIFIED.
  std::string set_autosave_config124(
      bool enabled, int interval_seconds,
      std::size_t max_payload_bytes);
  std::size_t autosave_payload_cap124() const;
  // Settings-model view of the same config (the
  // persisted truth; in sync with the live
  // scheduler after every accepted change).
  bool settings_autosave_enabled124() const;
  int settings_autosave_interval124() const;
  std::size_t settings_autosave_payload_cap124() const;
  bool autosave_dirty123() const;
  bool recovery_prompt_active123() const;
  std::string resolve_recovery123(int action);
  std::size_t autosaves_written123() const;
  const std::string& autosave_status123() const;

  // Multi-document tabs (125th cut B group,
  // editor_multidoc125.h) mounted as chrome + a
  // modal close-confirmation overlay: no dock
  // slot, no View toggle, no visibility state
  // (the toast120 precedent), registry stays 68.
  // Each tab stashes its own document, manifest,
  // project info / root, 116 undo timeline and
  // selection; switching swaps the stash with the
  // live members. open_project registers /
  // focuses tabs; open_document125 is the tab
  // entry (already-open path focuses, never
  // duplicates). Closing a dirty tab arms the
  // confirmation overlay; resolve_close125 takes
  // 0 save-and-close / 1 discard / 2 cancel (a
  // save refusal keeps tab + confirmation). Each
  // document has its own save point. (The
  // 125th cut's named gaps -- one recovery slot
  // per project root, no session persistence --
  // are closed by the 126th cut below.) Real
  // window / real click / GPU NOT_VERIFIED.
  // All return "" or a named refusal.
  std::string open_document125(
      const std::string& project_root);
  std::string new_document125(const std::string& title);
  std::string switch_document125(std::uint64_t id);
  std::string request_close125(std::uint64_t id);
  std::string resolve_close125(int action);
  std::size_t multidoc_count125() const;
  std::size_t multidoc_dirty_count125() const;
  std::uint64_t multidoc_active_id125() const;
  bool close_confirm_active125() const;
  const std::string& multidoc_status125() const;

  // Multi-document autosave slots + session
  // persistence (126th cut B group,
  // editor_session126.h) mounted as behaviour +
  // a transient prompt-queue overlay: no dock
  // slot, no View toggle, no visibility state,
  // registry stays 68. Every tab owns a recovery
  // slot with its own autosave123 scheduler and
  // file (project root for project tabs, the
  // session directory for untitled tabs); the
  // frame tick observes every tab, so an
  // inactive dirty tab autosaves on the same
  // interval rules. Undecided recovery prompts
  // queue per slot: the head card shows its
  // queue position and document, recover /
  // discard resolve it transactionally (recover
  // switches to that tab first), later rotates
  // it to the back. The tab set (list / active /
  // save points / honest untitled content
  // references) persists in the sixth versioned
  // ini sibling shuttleforge_editor_session.v1.ini
  // under the same opt-in directory and four
  // startup states as the settings ini; writes
  // land on tab-set changes and clean shutdown
  // only for a clean seed/load, a malformed file
  // is preserved byte-identical. Startup restore
  // reopens project tabs, recreates untitled
  // tabs and queues every slot's recovery
  // prompt; a tab that no longer opens is a
  // named counted refusal. Real window / real
  // click / GPU / real crash flow NOT_VERIFIED.
  // All return "" or a named refusal.
  std::string perform_autosave126(std::uint64_t doc_id);
  std::size_t autosave_slot_count126() const;
  std::size_t recovery_prompt_count126() const;
  std::string persist_session126();
  const std::string& session_status126() const;

  // Global find/replace (128th cut B group,
  // editor_findreplace128.h over the 127th cut
  // data layer) mounted as a transient overlay:
  // no dock slot, no View toggle, no visibility
  // state (the toast120 precedent), registry
  // stays 68. Ctrl+H and Ctrl+Shift+H are
  // registered in the app shortcut table (32
  // chords over the historical 29 + Ctrl+P
  // alias; a chord held by a user rebind refuses
  // by name in findreplace_status128 and the
  // other chord still toggles). The corpus is
  // collected from the real sources -- live
  // document entity names, script file contents
  // under the project assets/, manifest asset
  // names -- and replace-all lands the whole
  // batch as one History116 entry on the live
  // timeline (entity renames + atomic script
  // writes + asset file renames with manifest
  // paths), undoable/redoable as one step with
  // stale-state refusals by name. While open the
  // keyboard belongs to the overlay (Escape /
  // toggle closes, Up/Down wrap, Enter jumps to
  // the hit, typed text edits the focused field,
  // other chords consumed); closing restores
  // normal dispatch. Registered scripts are
  // read-only (content-addressed identity).
  // Real window / real click / real key / GPU
  // NOT_VERIFIED. All return "" or a named
  // refusal.
  std::string open_find_replace128();
  std::string close_find_replace128();
  std::string toggle_find_replace128();
  bool find_replace_open128() const;
  std::string set_find_replace_query128(
      const std::string& query);
  std::string set_find_replace_replacement128(
      const std::string& replacement);
  std::string replace_all_find_replace128();
  std::string find_replace_query128() const;
  std::size_t find_replace_hits128() const;
  int find_replace_selected128() const;
  const std::string& findreplace_status128() const;
  std::string findreplace_describe128() const;

  // --- Scene outline minimap (129th cut B) -----
  // Top-down entity distribution map embedded in
  // the Hierarchy panel, linked both ways with
  // the outline rows: a map click selects the
  // entity (same selection set) and moves the
  // viewport camera target onto it; an outline
  // selection change rings / reveals / centres
  // it on the map. Not a registered panel
  // (registry stays 68) and not the Debug
  // Minimap chunk view. Real window / real
  // click / real wheel / GPU NOT_VERIFIED.
  void set_outlinemap_visible129(bool visible) {
    outlinemap_visible_ = visible;
  }
  bool outlinemap_visible129() const {
    return outlinemap_visible_;
  }
  void set_outlinemap_follow129(bool follow);
  bool outlinemap_follow129() const;
  void fit_outlinemap129();
  std::string outlinemap_describe129() const;

  // --- Camera bookmarks (130th cut B) ----------
  // Named viewpoints over the live viewport
  // camera (wf::Camera), section inside the
  // Viewport panel: save current / jump /
  // rename / remove, Ctrl+1..9 jump to slot,
  // Ctrl+Shift+1..9 save slot (app shortcut
  // table 32 -> 50 over the historical 29; a
  // chord held by a user rebind refuses by name
  // in camerabookmark_status130 and the other
  // chords still register). The list persists
  // in the seventh versioned ini sibling
  // shuttleforge_editor_camerabookmarks.v1.ini
  // under the same opt-in directory and four
  // startup states as the settings ini; writes
  // land on mutation and clean shutdown only
  // for a clean seed/load, a malformed file is
  // preserved byte-identical. Not a registered
  // panel (registry stays 68). Real window /
  // real click / real key / GPU NOT_VERIFIED.
  // All return "" or a named refusal.
  std::string save_camera_bookmark130(
      const std::string& name);
  std::string save_camera_bookmark_slot130(int slot);
  std::string jump_camera_bookmark130(
      const std::string& name);
  std::string jump_camera_bookmark_slot130(int slot);
  std::string rename_camera_bookmark130(
      const std::string& old_name,
      const std::string& new_name);
  std::string remove_camera_bookmark130(
      const std::string& name);
  std::size_t camera_bookmark_count130() const;
  const std::string& camerabookmark_status130() const;
  const std::string& camerabookmark_ini_status130() const;
  std::string camerabookmark_describe130() const;

  // --- Measure tool (131st cut B) --------------
  // Distance / angle / polygon-area measurements
  // over world points, section + overlay inside
  // the Viewport panel. The point source is the
  // live camera target snapped to document
  // entities / grid as configured; viewport click
  // placement is wired by the 132nd cut below.
  // Session-only, not persisted. Not a registered
  // panel (registry stays 68). Real window /
  // real click / GPU NOT_VERIFIED. All return ""
  // or a named refusal.
  std::string add_measure_point131();
  std::string finish_measure131();
  std::string remove_measure131(std::uint64_t id);
  std::string select_measure131(std::uint64_t id);
  std::size_t measure_count131() const;
  const std::string& measure_status131() const;
  std::string measure_describe131() const;

  // --- Measure click placement (132nd cut B) ---
  // Armed viewport clicks place measurement
  // points: screen -> ray through the live
  // camera and viewport rectangle -> nearest
  // entity-box / ground-plane hit -> 131 snap
  // (entity over grid) -> pending list, with
  // Distance/Angle auto-finish, right-press /
  // Escape cancel-or-disarm and Enter finish.
  // While armed and hovered the route owns the
  // left button (gizmo drag start and orbit drag
  // suppressed; a gizmo drag in progress keeps
  // the mouse). Entity pick volumes are
  // transform-scaled unit-cube proxies (the
  // document has no per-entity mesh bounds;
  // mesh-accurate picking NOT_VERIFIED). Hidden
  // objects are excluded. Session-only. Real
  // window / real click / GPU NOT_VERIFIED. All
  // return "" or a named refusal; refusals leave
  // the measurement list, pending points and
  // selection untouched.
  std::string set_measure_click_armed132(bool armed);
  bool measure_click_armed132() const;
  std::string place_measure_click132(float screen_x,
                                     float screen_y);
  std::string cancel_measure_click132();
  std::string finish_measure_click132();
  std::string measure_click_describe132() const;

  // --- Entity layers (135th cut B) -------------
  // Ordered named layers over the live document
  // (134th-cut data layer, editor_layers134.h),
  // section inside the Hierarchy panel: add /
  // rename / delete / reorder layers, toggle
  // visible / locked, assign the standing
  // selection (or one entity) to a layer. Live
  // gates: an entity in a hidden layer is
  // unselectable (select() refuses by name,
  // hiding prunes the standing selection), an
  // entity in a locked layer is uneditable
  // (rename / delete / reparent / transform /
  // components refuse by name through
  // check_editable). The list persists in the
  // eighth versioned ini sibling
  // shuttleforge_editor_layers.v1.ini under the
  // same opt-in directory and four startup
  // states as the settings ini; writes land on
  // mutation and clean shutdown only for a
  // clean seed/load, a malformed file is
  // preserved byte-identical. App-global, not
  // per document tab. Not a registered panel
  // (registry stays 68). Real window / real
  // click / GPU NOT_VERIFIED. All return "" or
  // a named refusal; layer ids are the
  // layers134 ids (1 = default/ungrouped).
  std::string add_layer135(const std::string& name);
  std::string rename_layer135(std::uint64_t layer_id,
                              const std::string& name);
  std::string delete_layer135(std::uint64_t layer_id);
  std::string move_layer135(std::uint64_t layer_id,
                            int delta);
  std::string set_layer_visible135(
      std::uint64_t layer_id, bool visible);
  std::string set_layer_locked135(
      std::uint64_t layer_id, bool locked);
  std::string select_layer135(std::uint64_t layer_id);
  std::string assign_selection_to_layer135(
      std::uint64_t layer_id);
  std::string assign_entity_to_layer135(
      ObjectId entity, std::uint64_t layer_id);
  std::size_t layer_count135() const;
  const std::string& layers_status135() const;
  const std::string& layers_ini_status135() const;
  std::string layers_describe135() const;

  // --- Actions94 backends (ninety-fourth cut B) ---------------------------
  const actions94::Actions94State& actions94_state() const {
    return actions94_;
  }
  shell::PlayMode play_mode() const { return actions94_.play.mode(); }
  // Save-as: confirm a target path (overwrite gate
  // inside actions94); on a validated plan the scene
  // document is written atomically. Returns "" or a
  // named refusal. confirm_save_as_overwrite() is the
  // overwrite-confirmation step.
  std::string save_scene_as_confirm(const std::string& path,
                                    bool overwrite_confirmed);
  std::string confirm_save_as_overwrite();
  std::string cancel_save_as();
  // Import: enqueue a validated pack manifest into the
  // import55 queue / drain it with failure isolation.
  import55::EnqueueResult enqueue_import(
      const std::string& source_path,
      const std::string& dest_folder,
      import55::PackManifest manifest);
  actions94::ImportDrainResult process_import_queue();
  // Node palette selection the Tab shortcut adds.
  void set_node_palette(blueprint56::NodeKind kind,
                        const std::string& explicit_title) {
    actions94_.palette.kind = kind;
    actions94_.palette.explicit_title = explicit_title;
  }
  // Find: set the query (searches Outliner + Content)
  // and locate the current match. Returns "" or a
  // named refusal.
  std::string set_find_query(const std::string& query);
  // Details focus the Ctrl+R reset shortcut acts on
  // (inspector item focus sets this too).
  void set_details_focus(const std::string& component,
                         const std::string& field) {
    actions94_.details_focus.component = component;
    actions94_.details_focus.field = field;
  }

  // --- Project lifecycle -------------------------------------------------
  Status new_project(const std::string& project_root, const std::string& name);
  Status open_project(const std::string& project_root);
  Status save_project();
  bool has_project() const { return has_project_; }
  const std::string& project_root() const { return project_root_; }
  const ProjectInfo& project_info() const { return project_info_; }
  bool interrupted_save_found() const { return interrupted_save_found_; }

  // --- Document operations (all via the command stack) -------------------
  Result<ObjectId> create_object(const std::string& name, ObjectId parent);
  Status delete_object(ObjectId id);
  Status delete_selected();
  Status rename_object(ObjectId id, const std::string& name);
  Status reparent_object(ObjectId id, ObjectId new_parent);
  Status set_transform(ObjectId id, const Transform& transform);
  Status set_components(ObjectId id, const Components& components);
  Status set_visibility(ObjectId id, bool hidden, bool locked);
  Status set_lights(const DirectionalLightData& directional, const PointLightData& point);
  Status undo();
  Status redo();
  bool can_undo() const;
  bool can_redo() const;
  bool dirty() const;
  std::string document_hash() const { return document_content_hash(document_); }

  // --- Selection (editor-only state, never serialized) -------------------
  void select(ObjectId id, bool additive);
  void clear_selection();
  const std::set<ObjectId>& selection() const { return selection_; }
  ObjectId primary_selection() const { return primary_selection_; }
  ObjectId find_by_name(const std::string& name) const;

  // --- Assets -------------------------------------------------------------
  Result<AssetId> import_asset(const std::string& relative_path);
  Result<std::vector<AssetFileInfo>> scan_assets();
  Status relocate_asset(AssetId asset_id);
  std::vector<ObjectId> references_of(AssetId asset_id) const {
    return asset_references(document_, asset_id);
  }

  // --- Viewport / gizmo ----------------------------------------------------
  void set_gizmo_mode(GizmoMode mode) { gizmo_mode_ = mode; }
  GizmoMode gizmo_mode() const { return gizmo_mode_; }
  void set_gizmo_space(GizmoSpace space) { gizmo_space_ = space; }
  GizmoSpace gizmo_space() const { return gizmo_space_; }
  // Programmatic gizmo drag (script/tests): drags `axis` (0=X,1=Y,2=Z) by
  // the given screen-pixel delta through the same math as mouse dragging.
  Status gizmo_drag(int axis, float delta_pixels);
  void orbit_camera(float delta_yaw, float delta_pitch, float wheel);
  const Camera& camera() const { return camera_; }
  void set_viewport_open(bool open) { viewport_open_ = open; }
  void set_history_visible(bool visible) { show_history_ = visible; }
  bool history_visible() const { return show_history_; }
  // AICL panel (fifty-second cut): renders the attached console
  // registry (non-owning; host polls, panel never executes or
  // widens online policy -- A3 denied) or, unattached, scripts
  // discovered in the asset scan as Unloaded.
  void attach_aicl_console(aicl_host::AiclConsoleModel* console) {
    aicl_console_ = console;
  }
  void set_aicl_panel_visible(bool visible) { show_aicl_ = visible; }
  bool aicl_panel_visible() const { return show_aicl_; }
  // Registry panels (seventy-fifth cut; 111th cut
  // adds the settings panel, 117th the undo
  // history panel, 118th the recent files panel):
  // the View menu lists all 68 app-registry panels
  // (the 65 historical registry73 panels plus
  // settings plus undo history plus recent files)
  // under 14 categories and toggles this
  // visibility state, which is the settings
  // model's visibility. The five implemented
  // windows (Hierarchy/Inspector/Viewport/Asset
  // Browser/AICL) follow the same state; every
  // other visible panel renders for real from its
  // data layer (panels76-86 plus the settings, undo
  // history and recent files panels), so no
  // labelled stub
  // remains.
  // Returns an empty string on success, a named
  // refusal otherwise.
  std::string set_registry_panel_visible(const std::string& panel_id, bool visible);
  bool registry_panel_visible(const std::string& panel_id) const {
    return window75::is_visible(panel_visibility_, panel_id);
  }
  std::size_t registry_visible_count() const {
    return window75::visible_count(panel_visibility_);
  }
  const registry73::PanelRegistry& panel_registry() const { return panel_registry_; }
  const window75::PanelVisibility& panel_visibility() const { return panel_visibility_; }
  window75::ViewMenu view_menu() const {
    return window75::build_view_menu(panel_registry_, panel_visibility_);
  }
  // Headless screenshot self-check over a captured
  // frame (mid-gray antialiased text count etc.).
  static window75::FrameCheck screenshot_self_check(const RenderedImage& image) {
    return window75::analyze_rgba(
        image.rgba.empty() ? nullptr : image.rgba.data(), image.width, image.height,
        static_cast<std::size_t>(image.width) * 4);
  }
  bool viewport_open() const { return viewport_open_; }
  std::uint32_t viewport_width() const { return viewport_width_; }
  std::uint32_t viewport_height() const { return viewport_height_; }
  // Forces a viewport size (tests / DPI changes); the next frame rebuilds.
  void set_viewport_size(std::uint32_t width, std::uint32_t height);

  // --- Debug Minimap (WF-EDITOR-001 Phase A+B+C) ------------------------
  // View over a live WorldPartition (non-owning; the partition
  // must outlive the attachment). The minimap never mutates
  // world state directly; Phase C click-teleport goes through
  // the formal TeleportService API via MinimapTeleportController.
  void attach_minimap_partition(const world::WorldPartition* partition) {
    minimap_partition_ = partition;
  }
  const world::WorldPartition* minimap_partition() const { return minimap_partition_; }
  // Marker layer: the WorldInstance whose Actors are marked, the
  // player Actor, and the runtime-selected Actor (distinct from
  // document selection). All reads are const; missing actors are
  // reported, never recreated.
  void attach_minimap_instance(const world::WorldInstance* instance) {
    minimap_instance_ = instance;
    minimap_teleport_.attach_instance(instance);
  }
  // Click-teleport (Phase C): the host attaches its live
  // TeleportService (non-owning) and drives partition/service/
  // physics updates; the panel issues requests through the
  // controller and displays polled status.
  void attach_minimap_teleport_service(world::TeleportService* service) {
    minimap_teleport_.attach_service(service);
  }
  MinimapTeleportController& minimap_teleport() { return minimap_teleport_; }
  const MinimapTeleportController& minimap_teleport() const {
    return minimap_teleport_;
  }
  const world::WorldInstance* minimap_instance() const { return minimap_instance_; }
  void set_minimap_player_actor(world::WorldObjectId actor) {
    minimap_player_actor_ = actor;
  }
  void set_minimap_selected_actor(world::WorldObjectId actor) {
    minimap_selected_actor_ = actor;
  }
  world::WorldObjectId minimap_player_actor() const { return minimap_player_actor_; }
  world::WorldObjectId minimap_selected_actor() const {
    return minimap_selected_actor_;
  }
  void set_minimap_visible(bool visible) { minimap_visible_ = visible; }
  bool minimap_visible() const { return minimap_visible_; }
  MinimapView& minimap_view() { return minimap_view_; }
  const MinimapView& minimap_view() const { return minimap_view_; }
  const MinimapSnapshot& minimap_snapshot() const { return minimap_snapshot_; }

  // --- Physics Observatory panel (WF-M5-009 P2) ---------------------------
  // Read-only view over a live PhysicsWorld through the public
  // snapshot API + debug-frame buffer. The host attaches its
  // world (non-owning) and publishes debug frames after stepping
  // (physics_panel().publish_debug_frame()); the panel only
  // consumes. Detach/shutdown releases every cached byte.
  void attach_physics_world(physics::PhysicsWorld* world) {
    physics_panel_.attach(world);
  }
  void detach_physics_world() { physics_panel_.detach(); }
  PhysicsPanelModel& physics_panel() { return physics_panel_; }
  const PhysicsPanelModel& physics_panel() const { return physics_panel_; }
  void set_physics_panel_visible(bool visible) { physics_visible_ = visible; }
  bool physics_panel_visible() const { return physics_visible_; }

  // --- Frame flow ----------------------------------------------------------
  // Builds one UI frame from window events and renders the viewport scene
  // into its image. Call render_ui() afterwards with the frame's command
  // buffer, or screenshot() for an offscreen capture.
  Status frame(rhi::Device& device, const std::vector<WindowEvent>& events,
               const InputState& input, std::uint32_t display_width,
               std::uint32_t display_height, float dpi_scale, float delta_seconds);
  Status render_ui(rhi::Device& device, rhi::CommandBuffer& cmd, rhi::ImageHandle target,
                   std::uint32_t width, std::uint32_t height, std::uint32_t frame_slot);
  Result<RenderedImage> screenshot(rhi::Device& device, std::uint32_t width, std::uint32_t height);

  bool quit_requested() const { return quit_requested_; }

  const EditorDocument& document() const { return document_; }
  const AssetManifest& manifest() const { return manifest_; }
  const UiProbe& probe() const { return probe_; }
  const std::string& last_error() const { return last_error_; }
  const std::string& status_message() const { return status_message_; }
  const std::string& inspector_error() const { return inspector_error_; }
  std::uint64_t frame_count() const { return frame_count_; }

 private:
  // Panel builders (editor_app.cpp).
  void build_menu_bar();
  void build_hierarchy_panel();
  void build_inspector_panel();
  void build_viewport_panel(rhi::Device& device);
  void build_asset_panel(rhi::Device& device);
  void build_history_panel();
  void build_aicl_panel();
  void build_registry_stub_panels();
  // Settings wiring (111th cut): fold the legacy
  // visibility state into the settings model,
  // apply a panel-edited settings model
  // transactionally (revert + named refusal on
  // failure), rebuild the localized copy cache
  // when the language changed.
  void sync_settings_visibility();
  std::string apply_settings_from_panel();
  void refresh_localized_copy();
  // Two-way sync between the legacy per-window bools
  // and the registry visibility state (implemented
  // panels only); see frame().
  void sync_visibility_from_bools();
  void sync_bools_from_visibility();
  void build_dockspace();
  void build_minimap_panel();
  void build_physics_panel();
  void draw_physics_overlay();
  void build_status_bar();
  void handle_shortcuts(const InputState& input);
  // Command palette overlay (115th cut): drawn
  // last so it floats over the dock; execution
  // outcomes fold back into the settings ends.
  void build_command_palette_overlay();
  void apply_palette_outcome();
  // Toast overlay (120th cut): tick expiry on
  // the accumulated frame clock, draw the stack
  // above the status bar, perform close / action
  // click requests; watch last_error_ changes
  // into de-duplicated error toasts; push an
  // authored event toast in the current UI
  // language (level as in push_toast120).
  void build_toast_overlay120();
  void watch_status_error120();
  void note_toast_event120(int level,
                           const std::string& title,
                           const std::string& message,
                           const std::string& dedup_key,
                           double ttl_seconds,
                           const std::string& action_id,
                           const std::string& action_label);
  void sync_toast_probe120();
  // Drag-drop hover overlay (121st cut): draw
  // the zone highlight + label above the toast
  // stack, under the command palette; sync the
  // probe mirror of hover + queue counts.
  void build_dragdrop_overlay121();
  void sync_drop_probe121();
  // One platform drag WindowEvent (122nd cut B
  // group); non-drag events are ignored.
  void handle_drag_event122(const WindowEvent& event);
  // Autosave / crash recovery (123rd cut):
  // frame tick (observe the live history view,
  // write when due), prompt overlay build (click
  // requests resolve through resolve_recovery123),
  // recovery check after project open, the
  // atomic write itself, recovery-file removal
  // on save / clean / shutdown, probe sync.
  void tick_autosave123();
  void build_autosave_overlay123();
  void check_recovery123();
  std::string perform_autosave123();
  void clear_recovery_file123(const char* reason);
  void sync_autosave_probe123();
  // Multi-slot + session helpers (126th cut):
  // slot sync for every tab, per-slot recovery
  // check / write / clear, session build /
  // persist / restore, internal tab switch for
  // a recover that targets an inactive tab.
  void sync_slots126(bool check_new);
  std::string ensure_slot_for_tab126(std::uint64_t doc_id);
  void check_recovery_slot126(std::uint64_t doc_id);
  std::string perform_autosave_slot126(
      std::uint64_t doc_id, bool force);
  void clear_recovery_slot126(std::uint64_t doc_id,
                              const char* reason);
  void remove_slot_for_closed126(std::uint64_t doc_id);
  std::string switch_tab_internal126(std::uint64_t doc_id);
  std::string build_session126(
      session126::Session126* out_session);
  std::string persist_session126(const char* reason);
  void restore_session126(
      const session126::SessionStartup126& startup);
  // Multi-document tabs (125th cut): tab bar +
  // confirmation overlay build (click requests
  // resolve through the public wrappers), active
  // tab save-point sync from the live history
  // view, stash swap helpers, probe sync.
  void build_tab_bar125();
  void build_close_confirm125();
  // Global find/replace overlay (128th cut):
  // drawn last so it floats over the dock,
  // status bar, toasts and palette; corpus
  // refresh when the document revision or active
  // tab moved under the open card; host jump /
  // replace-all over the live document, manifest
  // and project files.
  void build_findreplace_overlay128();
  void ensure_findreplace_chords128();
  // Camera bookmarks (130th cut): Viewport-panel
  // section build, chord ensure (reset / rebind-
  // freed / panel edit / palette reset /
  // persisted load), ini write-back + probe sync.
  void build_camerabookmark_section130();
  void ensure_camerabookmark_chords130();
  void persist_camerabookmark130(const char* reason);
  void sync_camerabookmark_probe130();
  // Measure tool (131st cut): Viewport-panel
  // section build, overlay draw, probe sync.
  void build_measure_section131();
  void draw_measure_overlay131();
  void sync_measure_probe131();
  // Entity layers (135th cut): Hierarchy-panel
  // section build, ini write-back, probe sync,
  // hidden-layer selection prune with primary
  // fix-up.
  void build_layers_section135();
  void persist_layers135(const char* reason);
  void sync_layers_probe135();
  void prune_layers_selection135();
  std::string jump_findreplace128(int source,
                                  std::size_t item_index,
                                  const std::string& label);

  void sync_active_tab125();
  void sync_multidoc_probe125();
  void stash_tab125(std::uint64_t id);
  std::string load_tab125(std::uint64_t id);
  std::string ensure_untitled_tab125();
  void retrack_autosave125();
  // Actions94 helpers (ninety-fourth cut B): write a
  // validated save-as plan atomically; locate the
  // current find match in Outliner/Content.
  std::string write_save_as_plan(const actions94::SaveAsPlan& plan);
  std::string locate_find_match();
  void apply_layout_visibility(const shell::DockLayout& layout);
  void capture_layout_visibility();
  void draw_hierarchy_node(ObjectId id);
  void draw_gizmo();
  void handle_viewport_mouse(const InputState& input);
  Status rebuild_viewport_scene(rhi::Device& device);
  Status render_viewport(rhi::Device& device);
  Status ensure_viewport_image(rhi::Device& device, std::uint32_t width, std::uint32_t height);
  Result<rhi::ImageHandle> thumbnail_for(rhi::Device& device, const AssetFileInfo& info);
  void release_viewport(rhi::Device& device);
  void release_thumbnails(rhi::Device& device);
  void mark_saved();
  void note_mutation(bool was_undo_or_redo);
  Status execute(std::unique_ptr<Command> command);
  Mat4 object_world_matrix(ObjectId id) const;
  Vec3 object_world_position(ObjectId id) const;
  bool project_to_viewport(const Vec3& world, float& out_x, float& out_y) const;
  Vec3 viewport_ray(float screen_x, float screen_y, Vec3& origin) const;
  Status apply_gizmo_delta(int axis, float world_delta, float angle_radians, float scale_factor);

  UiContext ui_;
  UiRenderer ui_renderer_;
  Renderer scene_renderer_;
  bool initialized_ = false;
  rhi::Format color_format_ = rhi::Format::B8G8R8A8_UNORM;

  bool has_project_ = false;
  std::string project_root_;
  ProjectInfo project_info_{};
  bool interrupted_save_found_ = false;

  EditorDocument document_ = EditorDocument::create("Untitled");
  AssetManifest manifest_;
  // Live command timeline (117th cut): the 116
  // history model behind a pimpl (its header
  // includes ImGui; this header stays ImGui-free).
  struct HistoryImpl117;
  std::unique_ptr<HistoryImpl117> history_impl_;
  // Recent files / project browser (118th cut):
  // the recent118 model behind a pimpl (its header
  // includes ImGui; this header stays ImGui-free).
  struct RecentImpl118;
  std::unique_ptr<RecentImpl118> recent_impl_;
  void note_recent_project118();
  // 119th cut: atomic ini write-back (record /
  // pin / shutdown / startup-merge reasons) and
  // probe sync; both no-op writes unless the
  // startup decision is a clean seed/load.
  void persist_recent119(const char* reason);
  void sync_recent_probe119();
  std::set<ObjectId> selection_;
  ObjectId primary_selection_ = kInvalidObjectId;

  // Save-point tracking lives in the history model
  // (117th cut): dirty unless the cursor is at the
  // saved position and the save point was not
  // superseded by a branch.
  Camera camera_{};
  bool viewport_open_ = true;
  bool viewport_focused_ = false;
  std::uint32_t viewport_width_ = 640;
  std::uint32_t viewport_height_ = 400;
  std::uint32_t viewport_requested_width_ = 640;
  std::uint32_t viewport_requested_height_ = 400;
  rhi::ImageHandle viewport_image_ = rhi::kInvalidHandle;
  bool viewport_image_ready_ = false;  // layout: ShaderReadOnly when true
  std::unique_ptr<Scene> viewport_scene_;
  std::uint64_t document_revision_ = 0;
  std::uint64_t scene_revision_ = ~0ull;
  std::uint32_t viewport_frame_slot_ = 0;

  GizmoMode gizmo_mode_ = GizmoMode::Translate;
  GizmoSpace gizmo_space_ = GizmoSpace::World;
  int gizmo_drag_axis_ = -1;
  float gizmo_drag_start_t_ = 0.0f;
  float gizmo_drag_start_angle_ = 0.0f;
  Vec3 gizmo_rotate_reference_{0.0f, 0.0f, 0.0f};
  bool gizmo_rotate_reference_valid_ = false;
  Vec3 gizmo_drag_start_position_{};
  Quat gizmo_drag_start_rotation_{};
  Vec3 gizmo_drag_start_scale_{1.0f, 1.0f, 1.0f};
  Transform gizmo_drag_start_transform_{};
  bool gizmo_preview_active_ = false;

  bool show_history_ = false;
  bool show_aicl_ = true;
  bool show_hierarchy_ = true;
  bool show_inspector_ = true;
  bool show_asset_browser_ = true;
  // 68-panel app registry (118th cut): historical
  // 65 + settings (111th) + undo history (117th) +
  // recent files, built in the constructor.
  registry73::PanelRegistry panel_registry_;
  window75::PanelVisibility panel_visibility_ = window75::default_visibility();
  aicl_host::AiclConsoleModel* aicl_console_ = nullptr;
  bool dock_layout_built_ = false;
  float dock_layout_dpi_ = 0.0f;
  char hierarchy_filter_[64] = {};
  bool minimap_visible_ = false;
  const world::WorldPartition* minimap_partition_ = nullptr;
  const world::WorldInstance* minimap_instance_ = nullptr;
  world::WorldObjectId minimap_player_actor_{};
  world::WorldObjectId minimap_selected_actor_{};
  MinimapView minimap_view_{};
  MinimapSnapshot minimap_snapshot_{};
  MinimapTeleportController minimap_teleport_;
  PhysicsPanelModel physics_panel_;
  bool physics_visible_ = false;
  double physics_clock_seconds_ = 0.0;  // accumulated frame time for throttling
  // Click-vs-drag discrimination on the minimap canvas (Phase C):
  // press position in canvas pixels; a release within 4 px is a
  // click (teleport), beyond that it is a pan drag.
  bool minimap_press_active_ = false;
  float minimap_press_x_ = 0.0f;
  float minimap_press_y_ = 0.0f;
  ObjectId renaming_id_ = kInvalidObjectId;
  char rename_buffer_[128] = {};
  char asset_search_[128] = {};
  int asset_kind_filter_ = 0;  // 0 = all, else shell::AssetKind2 + 1
  AssetId selected_asset_ = kInvalidAssetId;
  std::vector<AssetFileInfo> asset_scan_cache_;
  bool asset_scan_dirty_ = true;
  std::map<AssetId, rhi::ImageHandle> thumbnails_;

  InputState previous_input_{};
  InputState last_input_{};
  float last_dpi_ = 1.0f;   // effective DPI (host * settings)
  float host_dpi_ = 1.0f;   // last host-reported DPI
  bool quit_requested_ = false;
  void* last_draw_data_ = nullptr;  // ImDrawData* from the latest frame()
  std::map<std::string, std::string> field_buffers_;
  UiProbe probe_{};
  std::string last_error_;
  std::string status_message_ = "Ready";
  // Ninety-third cut B group state.
  dispatch93::IniConfig93 ini_config_{};
  dispatch93::IniStartup93 ini_startup_{};
  shell::DockLayout current_layout_ =
      shell::shuttleforge_current_layout();
  // Last focused shortcut-relevant panel; Hierarchy
  // (Outliner) is the startup default so Delete/F2
  // work before any click, as Delete did pre-93.
  dispatch93::ShortcutContext shortcut_context_ =
      dispatch93::ShortcutContext::Outliner;
  dispatch93::DispatchResult93 last_shortcut_dispatch_{};
  // One-hundred-ninth cut B group theme persistence
  // state. The decision itself is computed by
  // editor_theme109.h in editor_app.cpp; only the
  // ImGui-free residue is stored here so this
  // header stays ImGui-free. theme_persistence_
  // active_ is true only on a clean seed/load --
  // a refused startup never writes the theme file.
  std::string theme_status_;
  std::string theme_ini_path_;
  // theme109::ThemeStartupDecision109 as int
  // (0 disabled / 1 seed / 2 load / 3 refused).
  int theme_startup_decision_ = 0;
  bool theme_persistence_active_ = false;
  bool focus_asset_search_ = false;
  // Settings state (111th cut B group). The model
  // type lives in editor_settings110.h, which
  // includes ImGui; this header stays ImGui-free
  // behind a pimpl defined in editor_app.cpp.
  struct SettingsImpl111;
  std::unique_ptr<SettingsImpl111> settings_impl_;
  // Command palette mount (115th cut B group).
  // The mount/catalog types live in
  // editor_cmdpalette115.h, which includes ImGui;
  // this header stays ImGui-free behind a pimpl
  // defined in editor_app.cpp.
  struct PaletteImpl115;
  std::unique_ptr<PaletteImpl115> palette_impl_;
  std::string palette_status_;
  // Toast queue mount (120th cut B group). The
  // queue type lives in editor_toast120.h, which
  // includes ImGui; this header stays ImGui-free
  // behind a pimpl defined in editor_app.cpp.
  // toast_clock_s_ accumulates frame delta (the
  // queue's monotonic time source);
  // last_toasted_error_ is the status-error
  // watcher baseline.
  struct ToastImpl120;
  std::unique_ptr<ToastImpl120> toast_impl_;
  std::string toast_status_;
  double toast_clock_s_ = 0.0;
  std::string last_toasted_error_;
  // Drag-drop import mount (121st cut B group).
  // The queue / hover types live in
  // editor_dragdrop121.h, which includes ImGui;
  // this header stays ImGui-free behind a pimpl
  // defined in editor_app.cpp. Session state
  // only, not persisted.
  struct DragDropImpl121;
  std::unique_ptr<DragDropImpl121> dragdrop_impl_;
  std::string drop_status_;
  // Autosave / crash-recovery mount (123rd cut B
  // group). The scheduler / prompt types live in
  // editor_autosave123.h, which includes ImGui;
  // this header stays ImGui-free behind a pimpl
  // defined in editor_app.cpp. The frame clock
  // (toast_clock_s_) is its monotonic time source.
  struct AutosaveImpl123;
  std::unique_ptr<AutosaveImpl123> autosave_impl_;
  std::string autosave_status_;
  // Multi-document tabs mount (125th cut B
  // group). The tab state + per-tab stashes live
  // in editor_multidoc125.h / editor_app.cpp,
  // which include ImGui; this header stays
  // ImGui-free behind a pimpl.
  struct MultidocImpl125;
  std::unique_ptr<MultidocImpl125> multidoc_impl_;
  std::string multidoc_status_;
  // Session persistence mount (126th cut B
  // group). The manager / session types live in
  // editor_session126.h, which includes ImGui;
  // this header stays ImGui-free behind the
  // AutosaveImpl123 pimpl (which now holds the
  // multi-slot manager) plus these primitives:
  // the startup decision (0 disabled / 1 seed /
  // 2 load / 3 refused, the session126 enum
  // order), its ini path, and the generation
  // token untitled slot keys derive from.
  std::string session_status_;
  std::string session_ini_path_;
  std::string session_generation_;
  int session_startup_decision_ = 0;
  bool session_persistence_active_ = false;
  std::size_t session_restored_tabs_ = 0;
  std::size_t session_restore_refusals_ = 0;
  // Global find/replace mount (128th cut B
  // group). The mount type lives in
  // editor_findreplace128.h, which includes
  // ImGui; this header stays ImGui-free behind a
  // pimpl defined in editor_app.cpp. The
  // collected revision / tab pair is the corpus
  // freshness stamp frame() refreshes against.
  struct FindReplaceImpl128;
  std::unique_ptr<FindReplaceImpl128> findreplace_impl_;
  // Scene outline minimap mount (129th cut B
  // group). The state type lives in
  // editor_outlinemap129.h, which includes
  // ImGui; this header stays ImGui-free behind
  // a pimpl defined in editor_app.cpp.
  struct OutlineMapImpl129;
  std::unique_ptr<OutlineMapImpl129> outlinemap_impl_;
  bool outlinemap_visible_ = true;
  void build_outlinemap_section129();
  // Camera bookmarks mount (130th cut B group).
  // The state/startup types live in
  // editor_camerabookmark130.h, which includes
  // ImGui; this header stays ImGui-free behind a
  // pimpl defined in editor_app.cpp.
  struct CameraBookmarkImpl130;
  std::unique_ptr<CameraBookmarkImpl130>
      camerabookmark_impl_;
  std::string camerabookmark_status_;
  std::string camerabookmark_ini_status_;
  // Measure tool mount (131st cut B group), same
  // pimpl pattern; session state only.
  struct MeasureImpl131;
  std::unique_ptr<MeasureImpl131> measure_impl_;
  std::string measure_status_;
  // Entity layers mount (135th cut B group). The
  // state/startup types live in
  // editor_layers135.h, which includes ImGui;
  // this header stays ImGui-free behind a pimpl
  // defined in editor_app.cpp.
  struct LayersImpl135;
  std::unique_ptr<LayersImpl135> layers_impl_;
  std::string layers_status_;
  std::string layers_ini_status_;
  std::string findreplace_status_;
  std::uint64_t findreplace_collected_revision_ = 0;
  std::uint64_t findreplace_collected_tab_ = 0;
  // Ninety-fourth cut B group backend sessions.
  actions94::Actions94State actions94_{};
  std::string inspector_error_;
  std::uint64_t frame_count_ = 0;
  bool frame_built_ = false;
};

}  // namespace wf::editor
