// 128th cut B group: global find/replace overlay
// mounted in EditorApp
// (editor_findreplace128.h over the 127th cut
// data layer). Covers:
//   - chords Ctrl+H / Ctrl+Shift+H audited free
//     in the historical shortcuts73 default table
//     (29, untouched) and the 115th cut app table
//     (30); both registered in the app table (32)
//     transactionally, a chord held by a rebind
//     refuses by name with the holder while the
//     other chord still registers, dispatch93
//     coverage optional rows validate 29/30/32,
//     dispatch executes both actions globally and
//     the TextEdit rule keeps them out of text
//     fields, KeyCode::H is receivable
//     (dispatch main keys + Cocoa map);
//   - real corpus collection from a real project
//     directory: live document entity names,
//     script contents read from assets/ files,
//     manifest asset names; registered scripts
//     read-only (content-addressed identity),
//     invalid-UTF-8 scripts skipped by name,
//     missing manifest assets read-only, no
//     -project collection is entities only;
//   - transactional replace-all over the real
//     sources as ONE History116 entry: entity
//     renames + atomic script writes + asset file
//     rename with manifest path in one batch,
//     undo restores all three together, redo
//     reapplies, dirty/save-point follows, a
//     stale undo after outside edits refuses by
//     name with the timeline rolled back, locked
//     / read-only / target-exists / non-plain
//     -name refusals touch nothing and push no
//     entry;
//   - mount state machine + keyboard routing:
//     open/query/replacement/options edits
//     re-search, illegal edits refuse untouched,
//     Up/Down wrap, Enter jump request, Escape /
//     toggle close, Backspace and other chords
//     consumed while open, closed routing
//     ignored;
//   - registration verdict: overlay, not a panel
//     -- registry stays 68, i18n table 114;
//   - bilingual copy reuses the 127th cut zh
//     verbatim, every drawn zh codepoint in the
//     CJK atlas merge (359, unchanged), glyphs
//     resolve in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (real
//     overlay card over the real fixture corpus,
//     injected typing edits the query through the
//     focused field, injected row click selects,
//     injected match-case toggle recounts,
//     injected replace-all click lands the real
//     transaction, injected close click closes).
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / real
// key press / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the editor chrome around the
// real overlay card, not a captured EditorApp
// frame (editor_app.cpp is syntax-checked
// separately; its mount paths drive exactly the
// transactions exercised here). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document/manifest/asset sources and
// vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor128.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp
//   src/editor/document_io.cpp
//   src/editor/asset_library.cpp
//   src/core/filesystem.cpp src/core/sha256.cpp
//   src/core/result.cpp src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance128-20261227).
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

#include "weftforge/core/filesystem.h"
#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_cocoa_window89.h"
#include "weftforge/editor/editor_findreplace128.h"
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

namespace fr = wf::editor::findreplace127;
namespace m128 = wf::editor::findreplace128;
namespace rc = wf::editor::recent118;
namespace s110 = wf::editor::settings110;
namespace s111 = wf::editor::settings111;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace uh = wf::editor::undohistory116;
namespace sc = wf::editor::shortcuts73;
namespace d93 = wf::editor::dispatch93;
namespace ed = wf::editor;
using wf::editor::UiContext;

// Atlas merge size: 359 since the 126th cut; the
// mounted card reuses the 127th cut zh copy and
// adds no new zh strings, so the count is
// unchanged (ripple = 0 new glyphs).
constexpr std::size_t kExpectedMerge128 = 359;

// ---- Real project fixture -------------------------
struct Fixture128 {
  std::string root;
  ed::EditorDocument document =
      ed::EditorDocument::create("Fixture");
  ed::AssetManifest manifest;
  ed::ObjectId harbor_gate;
  ed::ObjectId harbor_lamp;
  ed::ObjectId locked_pier;
  ed::AssetId gate_asset;
};

void write_file(const std::string& path,
                const std::string& text) {
  std::filesystem::create_directories(
      std::filesystem::path(path).parent_path());
  check(wf::fs::write_text_file_atomic(path, text).ok(),
        "fixture write");
}
std::string read_file(const std::string& path) {
  const auto text = wf::fs::read_text_file(path);
  return text.ok() ? text.value() : std::string("<missing>");
}

Fixture128 make_fixture(const std::string& tag) {
  Fixture128 fixture;
  const auto dir =
      wf::fs::make_temp_directory("findreplace128-" + tag);
  check(dir.ok(), "fixture temp dir");
  fixture.root = dir.ok() ? dir.value() : std::string();
  const std::string& root = fixture.root;
  write_file(root + "/assets/scripts/harbor.aicl",
             "open the Harbor gate\nHARBOR lights on\n");
  write_file(root + "/assets/scripts/notes.aijs",
             "a harbor in winter\n");
  write_file(root + "/assets/scripts/registered.aicl",
             "registered script body\n");
  write_file(root + "/assets/scripts/binary.aicl",
             std::string("bad \xff\xfe bytes\n", 12));
  write_file(root + "/assets/mesh/harbor_gate.glb",
             "gate mesh bytes");
  write_file(root + "/assets/lamp.glb", "lamp bytes");
  const auto registered = fixture.manifest.register_file(
      root, "assets/scripts/registered.aicl",
      ed::AssetKind::Other);
  check(registered.ok(), "fixture register script");
  const auto gate = fixture.manifest.register_file(
      root, "assets/mesh/harbor_gate.glb",
      ed::AssetKind::Mesh);
  check(gate.ok(), "fixture register gate asset");
  fixture.gate_asset = gate.ok() ? gate.value()
                                 : ed::kInvalidAssetId;
  check(fixture.manifest
            .register_file(root, "assets/lamp.glb",
                           ed::AssetKind::Mesh)
            .ok(),
        "fixture register lamp asset");
  const char* ghost = "ghost bytes";
  check(fixture.manifest
            .register_bytes("assets/ghost.glb",
                            ed::AssetKind::Mesh, ghost, 11)
            .ok(),
        "fixture register missing asset");
  const auto add = [&fixture](const char* name) {
    const auto id = fixture.document.add_object(
        name, ed::kInvalidObjectId);
    check(id.ok(), "fixture add object");
    return id.ok() ? id.value() : ed::kInvalidObjectId;
  };
  fixture.harbor_gate = add("Harbor Gate");
  fixture.harbor_lamp = add("harbor lamp");
  add("Gatehouse");
  add("Old Harbor");
  fixture.locked_pier = add("Locked Pier");
  check(fixture.document
            .set_locked(fixture.locked_pier, true)
            .ok(),
        "fixture lock object");
  return fixture;
}

std::string entity_name(const Fixture128& fixture,
                        ed::ObjectId id) {
  const ed::SceneObject* object =
      fixture.document.find(id);
  return object != nullptr ? object->name
                           : std::string("<gone>");
}

void test_flags_chords_coverage() {
  check(m128::kEditorAppMounted &&
            !m128::kRegisteredAsPanel &&
            m128::kAppPanelCount128 == 68 &&
            m128::kChordsRegisteredInAppTable &&
            m128::kHistoricalDefaultTable29 &&
            !m128::kRealWindowVerified &&
            !m128::kRealClickVerified &&
            !m128::kRealKeyPressVerified &&
            !m128::kGpuUploadVerified && !m128::kA3Authorized &&
            !m128::kBeyondUeClaimed,
        "128 flags mounted overlay not panel");
  check(rc::app_registry118().panels.size() == 68 &&
            rc::stub_remaining118(rc::app_registry118()) ==
                0,
        "registry stays 68 stubs 0");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");

  // Historical 29: both H chords (and the 127
  // Ctrl+Shift+F) free, nothing registered.
  const sc::ShortcutTable historical =
      sc::default_table();
  check(historical.shortcuts.size() == 29,
        "historical default stays 29");
  const m128::ChordAudit128 audit29 =
      m128::audit_chords128(historical);
  check(audit29.ok() && audit29.table_size == 29 &&
            audit29.primary_free && audit29.alias_free &&
            audit29.primary_holder.empty() &&
            audit29.alias_holder.empty() &&
            audit29.shift_f_holder.empty() &&
            !audit29.primary_registered &&
            !audit29.alias_registered &&
            audit29.reserved_refused == 4,
        "ctrl h pair free in historical 29");
  // 115 app table 30: still free.
  const sc::ShortcutTable app115 =
      wf::editor::cmdpalette115::app_table115();
  const m128::ChordAudit128 audit30 =
      m128::audit_chords128(app115);
  check(app115.shortcuts.size() == 30 && audit30.ok() &&
            audit30.primary_free && audit30.alias_free,
        "ctrl h pair free in app 30");
  // App table 128: both registered, holders are
  // the find/replace actions, deterministic.
  const sc::ShortcutTable app128 = m128::app_table128();
  const m128::ChordAudit128 audit32 =
      m128::audit_chords128(app128);
  check(app128.shortcuts.size() == 32 && audit32.ok() &&
            audit32.primary_registered &&
            audit32.alias_registered &&
            audit32.primary_holder ==
                "find_replace_global" &&
            audit32.alias_holder ==
                "find_replace_global_alias" &&
            audit32.shift_f_holder.empty(),
        "app table 32 both h chords registered");
  check(m128::app_table128().shortcuts ==
            app128.shortcuts,
        "app table 128 deterministic");
  // Coverage: 29 / 30 / 32 all validate, optional
  // rows counted.
  const d93::CoverageReport93 cov29 =
      d93::validate_coverage93(historical);
  const d93::CoverageReport93 cov30 =
      d93::validate_coverage93(app115);
  const d93::CoverageReport93 cov32 =
      d93::validate_coverage93(app128);
  check(cov29.ok() && cov29.total == 29 &&
            cov29.findreplace_present == 0 &&
            !cov29.alias_present,
        "coverage historical 29 optional absent");
  check(cov30.ok() && cov30.total == 30 &&
            cov30.findreplace_present == 0 &&
            cov30.alias_present,
        "coverage app 30 findreplace absent");
  check(cov32.ok() && cov32.total == 32 &&
            cov32.findreplace_present == 2 &&
            cov32.alias_present &&
            cov32.panel_action == cov30.panel_action + 2,
        "coverage app 32 findreplace panel rows");
  check(d93::coverage_for("find_replace_global") !=
                nullptr &&
            d93::coverage_for("find_replace_global_alias") !=
                nullptr,
        "coverage rows exist");
  // KeyCode::H receivable + dispatchable.
  check(std::string(d93::main_key_name(wf::KeyCode::H)) ==
            "H" &&
            s111::main_key_dispatchable111("H") &&
            ed::cocoa89::map_cocoa_keycode(4) == wf::KeyCode::H,
        "keycode h dispatchable cocoa mapped");
  bool h_polled = false;
  for (const wf::KeyCode key : d93::kDispatchMainKeys)
    if (key == wf::KeyCode::H) h_polled = true;
  check(h_polled, "keycode h in dispatch main keys");

  // Dispatch: both chords execute globally; the
  // TextEdit rule keeps them out of text fields.
  struct FakeHost : d93::ShortcutHost93 {
    std::string last;
    d93::DispatchResult93 execute_shortcut_action(
        const std::string& action_id) override {
      last = action_id;
      d93::DispatchResult93 result;
      result.outcome = d93::DispatchOutcome::Executed;
      result.action_id = action_id;
      result.message = "executed";
      return result;
    }
  };
  FakeHost host;
  d93::KeyEvent93 event;
  event.ctrl = true;
  event.main_key = "H";
  const d93::DispatchResult93 primary =
      d93::dispatch_shortcut93(
          app128, event, d93::ShortcutContext::Global,
          &host);
  check(primary.executed() &&
            primary.action_id == "find_replace_global" &&
            host.last == "find_replace_global",
        "dispatch ctrl h executes");
  event.shift = true;
  const d93::DispatchResult93 alias =
      d93::dispatch_shortcut93(
          app128, event, d93::ShortcutContext::Global,
          &host);
  check(alias.executed() &&
            alias.action_id ==
                "find_replace_global_alias",
        "dispatch ctrl shift h executes");
  event.shift = false;
  const d93::DispatchResult93 text_edit =
      d93::dispatch_shortcut93(
          app128, event, d93::ShortcutContext::TextEdit,
          &host);
  check(!text_edit.executed() &&
            contains(text_edit.message,
                     "ShortcutTextEditOwnsKey"),
        "dispatch ctrl h text edit owns key");
  const d93::DispatchResult93 unbound =
      d93::dispatch_shortcut93(
          historical, event, d93::ShortcutContext::Global,
          &host);
  check(unbound.outcome == d93::DispatchOutcome::NotBound,
        "dispatch ctrl h unbound in historical");

  // Held chord: registration refuses by name with
  // the holder, the other chord still registers.
  sc::ShortcutTable held = app115;
  sc::ShortcutEntry other;
  other.action_id = "other_action";
  other.label = "Other";
  other.chord = "Ctrl+H";
  other.context = sc::ShortcutContext::Global;
  other.panel_id = "shell";
  check(sc::register_shortcut(&held, other).empty(),
        "held chord fixture registers");
  const std::string held_error =
      m128::register_chords128(&held);
  const m128::ChordAudit128 held_audit =
      m128::audit_chords128(held);
  check(contains(held_error, "ChordHeldRefused") &&
            contains(held_error, "chord=Ctrl+H") &&
            contains(held_error, "held_by=other_action") &&
            held.shortcuts.size() == 32 &&
            !held_audit.primary_registered &&
            held_audit.alias_registered &&
            held_audit.alias_holder ==
                "find_replace_global_alias",
        "held ctrl h refused alias still registers");
  // Idempotent re-register.
  check(m128::register_chords128(&held) == held_error &&
            held.shortcuts.size() == 32,
        "register chords idempotent held stands");
  // Both held: both refusals named, size stands.
  sc::ShortcutTable both_held = app115;
  other.chord = "Ctrl+H";
  check(sc::register_shortcut(&both_held, other).empty(),
        "both held primary fixture");
  other.action_id = "other_action_2";
  other.chord = "Ctrl+Shift+H";
  check(sc::register_shortcut(&both_held, other).empty(),
        "both held alias fixture");
  const std::string both_error =
      m128::register_chords128(&both_held);
  check(contains(both_error, "held_by=other_action") &&
            contains(both_error, "held_by=other_action_2") &&
            both_held.shortcuts.size() == 32,
        "both h chords held refused named");
  // Action rebound elsewhere: mismatch named.
  sc::ShortcutTable rebound = app115;
  other.action_id = "find_replace_global";
  other.chord = "Ctrl+J";
  check(sc::register_shortcut(&rebound, other).empty(),
        "rebound action fixture");
  const std::string rebound_error =
      m128::register_chords128(&rebound);
  check(contains(rebound_error,
                 "ChordEntryMismatchRefused") &&
            contains(rebound_error, "chord=Ctrl+J"),
        "rebound action mismatch refused named");
  check(contains(m128::register_chords128(nullptr),
                 "NullTarget"),
        "register null refused named");

  // Settings ensure: defaults 29 -> +H pair;
  // app settings with palette alias -> 32;
  // held chord in settings: alias commits,
  // refusal named, coverage still validates.
  s110::EditorSettings110 settings =
      s111::default_app_settings111();
  check(m128::ensure_chords_in_settings128(
            &settings, rc::app_registry118())
            .empty() &&
            settings.shortcuts.shortcuts.size() == 31 &&
            d93::validate_coverage93(settings.shortcuts)
                .findreplace_present == 2,
        "ensure settings 29 to 31 h pair");
  check(m128::ensure_chords_in_settings128(
            &settings, rc::app_registry118())
            .empty() &&
            settings.shortcuts.shortcuts.size() == 31,
        "ensure settings idempotent");
  s110::EditorSettings110 app_settings =
      s111::default_app_settings111();
  check(wf::editor::cmdpalette115::
                ensure_alias_in_settings115(
                    &app_settings, rc::app_registry118())
            .empty() &&
            m128::ensure_chords_in_settings128(
                &app_settings, rc::app_registry118())
                .empty() &&
            app_settings.shortcuts.shortcuts.size() == 32,
        "ensure app settings to 32");
  s110::EditorSettings110 held_settings =
      s111::default_app_settings111();
  check(wf::editor::cmdpalette115::
                ensure_alias_in_settings115(
                    &held_settings, rc::app_registry118())
            .empty(),
        "held settings palette alias");
  sc::ShortcutEntry holder;
  holder.action_id = "save_scene";
  // Rebind save_scene onto Ctrl+H through the
  // settings transaction (conflict-free here).
  check(s111::rebind_shortcut111(&held_settings,
                                 "save_scene", "Ctrl+H",
                                 rc::app_registry118())
            .empty(),
        "held settings rebind save to ctrl h");
  const std::string ensure_error =
      m128::ensure_chords_in_settings128(
          &held_settings, rc::app_registry118());
  const m128::ChordAudit128 held_settings_audit =
      m128::audit_chords128(held_settings.shortcuts);
  check(contains(ensure_error, "ChordHeldRefused") &&
            contains(ensure_error, "held_by=save_scene") &&
            held_settings.shortcuts.shortcuts.size() == 31 &&
            !held_settings_audit.primary_registered &&
            held_settings_audit.alias_registered &&
            d93::validate_coverage93(
                held_settings.shortcuts)
                .ok(),
        "ensure held ctrl h alias commits named");
  check(contains(m128::ensure_chords_in_settings128(
                     nullptr, rc::app_registry118()),
                 "NullTarget"),
        "ensure null refused named");

  m128::Mount128 mount;
  const std::string described =
      m128::describe128(mount, app128);
  check(contains(described, "panels=68") &&
            contains(described, "registered=false") &&
            contains(described, "mounted=true") &&
            contains(described, "chord=Ctrl+H") &&
            contains(described, "alias=Ctrl+Shift+H") &&
            contains(described, "shortcuts=32") &&
            contains(described,
                     "real_window=NOT_VERIFIED") &&
            contains(described,
                     "a3_online_authorized=false"),
        "describe mounted chords panels 68");
}

void test_collect_real_corpus() {
  Fixture128 fixture = make_fixture("collect");
  const m128::CollectResult128 collected =
      m128::collect_corpus128(fixture.document,
                              fixture.manifest,
                              fixture.root, true);
  check(collected.ok(), "collect real corpus ok");
  check(collected.corpus.entities.size() == 5 &&
            collected.corpus.scripts.size() == 3 &&
            collected.corpus.assets.size() == 4 &&
            collected.entity_ids.size() == 5 &&
            collected.asset_ids.size() == 4,
        "collect counts entities scripts assets");
  check(collected.notes.has_project &&
            collected.notes.skipped_scripts.size() == 1 &&
            contains(collected.notes.skipped_scripts[0],
                     "binary.aicl:invalid_utf8") &&
            collected.notes.registered_scripts_readonly ==
                1 &&
            collected.notes.missing_assets_readonly == 1,
        "collect notes skipped registered missing");
  check(fr::validate_corpus127(collected.corpus).empty(),
        "collected corpus valid");
  // Entity order + locked flag from the document.
  check(collected.corpus.entities[0].name ==
                "Harbor Gate" &&
            collected.entity_ids[0] == fixture.harbor_gate &&
            collected.corpus.entities[4].name ==
                "Locked Pier" &&
            collected.corpus.entities[4].locked,
        "collect entities traversal locked");
  // Script contents are the real file bytes.
  bool script_found = false;
  bool registered_readonly = false;
  for (const fr::Script127& script :
       collected.corpus.scripts) {
    if (script.path == "assets/scripts/harbor.aicl")
      script_found =
          script.content ==
              "open the Harbor gate\nHARBOR lights on\n" &&
          !script.read_only;
    if (script.path == "assets/scripts/registered.aicl")
      registered_readonly = script.read_only;
  }
  check(script_found && registered_readonly,
        "collect script bytes registered readonly");
  // Asset names are manifest file names; the
  // missing ghost is read-only.
  bool gate_found = false;
  bool ghost_readonly = false;
  for (std::size_t i = 0; i < collected.corpus.assets.size();
       ++i) {
    const fr::Asset127& asset = collected.corpus.assets[i];
    if (asset.name == "harbor_gate.glb")
      gate_found =
          asset.path == "assets/mesh/harbor_gate.glb" &&
          !asset.read_only &&
          collected.asset_ids[i] == fixture.gate_asset;
    if (asset.name == "ghost.glb")
      ghost_readonly = asset.read_only;
  }
  check(gate_found && ghost_readonly,
        "collect assets names missing readonly");
  // Search over the real corpus: harbor hits all
  // three sources, total 7.
  const fr::SearchResult127 search = fr::search127(
      collected.corpus, "harbor", "pier",
      fr::Options127());
  check(search.ok() && search.total == 7 &&
            search.entity_total == 3 &&
            search.script_total == 3 &&
            search.asset_total == 1,
        "search real corpus harbor total 7");
  // No project: entities only, named.
  const m128::CollectResult128 no_project =
      m128::collect_corpus128(fixture.document,
                              fixture.manifest, "", false);
  check(no_project.ok() &&
            no_project.corpus.entities.size() == 5 &&
            no_project.corpus.scripts.empty() &&
            no_project.corpus.assets.empty() &&
            !no_project.notes.has_project &&
            contains(no_project.notes.describe(),
                     "project=none"),
        "collect no project entities only");
}

void test_replace_transaction_undo() {
  Fixture128 fixture = make_fixture("replace");
  m128::Mount128 mount;
  uh::History116 history;
  history.mark_saved();
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty() &&
            mount.open() && mount.focus_query,
        "mount opens focus query");
  check(m128::set_query128(&mount, "harbor").empty() &&
            mount.state.total == 7 &&
            m128::set_replacement128(&mount, "pier")
                .empty(),
        "mount query replacement hits 7");
  const fr::ReplaceResult127 done = m128::replace_all128(
      &mount, &fixture.document, &fixture.manifest,
      fixture.root, true, &history, nullptr);
  check(done.ok() && done.total_occurrences == 7 &&
            done.entity_occurrences == 3 &&
            done.script_occurrences == 3 &&
            done.asset_occurrences == 1 &&
            done.items_changed == 6,
        "replace all real sources counts");
  check(history.total() == 1 && history.cursor() == 1 &&
            history.dirty(),
        "replace one history entry dirty");
  check(entity_name(fixture, fixture.harbor_gate) ==
                "pier Gate" &&
            entity_name(fixture, fixture.harbor_lamp) ==
                "pier lamp" &&
            entity_name(fixture, fixture.locked_pier) ==
                "Locked Pier",
        "replace entity names landed");
  check(read_file(fixture.root +
                  "/assets/scripts/harbor.aicl") ==
                "open the pier gate\npier lights on\n" &&
            read_file(fixture.root +
                      "/assets/scripts/notes.aijs") ==
                "a pier in winter\n" &&
            read_file(fixture.root +
                      "/assets/scripts/registered.aicl") ==
                "registered script body\n",
        "replace script bytes landed");
  check(!wf::fs::file_exists(
            fixture.root + "/assets/mesh/harbor_gate.glb") &&
            read_file(fixture.root +
                      "/assets/mesh/pier_gate.glb") ==
                "gate mesh bytes",
        "replace asset file renamed");
  const ed::AssetRecord* record =
      fixture.manifest.find(fixture.gate_asset);
  check(record != nullptr &&
            record->relative_path ==
                "assets/mesh/pier_gate.glb" &&
            fixture.manifest
                .verify_asset(fixture.root,
                              fixture.gate_asset)
                .ok(),
        "replace manifest path identity verified");
  check(mount.state.total == 0 &&
            mount.state.replaces_total == 1 &&
            mount.state.replaced_occurrences == 7,
        "replace preview refreshed zero");
  // Undo restores all three sources together and
  // returns to the save point.
  check(history.undo().ok() && !history.dirty() &&
            history.cursor() == 0,
        "undo one step save point clean");
  check(entity_name(fixture, fixture.harbor_gate) ==
                "Harbor Gate" &&
            read_file(fixture.root +
                      "/assets/scripts/harbor.aicl") ==
                "open the Harbor gate\nHARBOR lights on\n" &&
            wf::fs::file_exists(fixture.root +
                                "/assets/mesh/"
                                "harbor_gate.glb") &&
            !wf::fs::file_exists(fixture.root +
                                 "/assets/mesh/"
                                 "pier_gate.glb") &&
            fixture.manifest.find(fixture.gate_asset)
                    ->relative_path ==
                "assets/mesh/harbor_gate.glb",
        "undo restores names bytes paths");
  // Redo reapplies the whole batch.
  check(history.redo().ok() && history.dirty() &&
            entity_name(fixture, fixture.harbor_gate) ==
                "pier Gate" &&
            wf::fs::file_exists(fixture.root +
                                "/assets/mesh/"
                                "pier_gate.glb"),
        "redo reapplies batch");
  // Stale undo: outside edit to a script file
  // refuses by name, timeline rolled back, names
  // stand; restoring the bytes lets undo land.
  write_file(fixture.root + "/assets/scripts/notes.aijs",
             "outside edit\n");
  const uh::Result116 stale = history.undo();
  check(!stale.ok() &&
            contains(stale.error, "StaleScriptRefused") &&
            history.cursor() == 1 &&
            entity_name(fixture, fixture.harbor_gate) ==
                "pier Gate" &&
            wf::fs::file_exists(fixture.root +
                                "/assets/mesh/"
                                "pier_gate.glb"),
        "stale undo refused timeline stands");
  write_file(fixture.root + "/assets/scripts/notes.aijs",
             "a pier in winter\n");
  check(history.undo().ok() &&
            entity_name(fixture, fixture.harbor_gate) ==
                "Harbor Gate",
        "undo lands after bytes restored");
}

void test_replace_refusals() {
  Fixture128 fixture = make_fixture("refuse");
  m128::Mount128 mount;
  uh::History116 history;
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty(),
        "refusal mount opens");
  const auto attempt = [&]() {
    return m128::replace_all128(
        &mount, &fixture.document, &fixture.manifest,
        fixture.root, true, &history, nullptr);
  };
  // Locked entity hit blocks the batch.
  check(m128::set_query128(&mount, "locked").empty() &&
            m128::set_replacement128(&mount, "open").empty(),
        "locked query set");
  const fr::ReplaceResult127 locked = attempt();
  check(!locked.ok() &&
            contains(locked.error, "LockedItemRefused") &&
            history.total() == 0 &&
            entity_name(fixture, fixture.locked_pier) ==
                "Locked Pier" &&
            mount.open(),
        "locked entity replace refused untouched");
  // Registered script hit is read-only.
  check(m128::set_query128(&mount, "registered").empty() &&
            m128::set_replacement128(&mount, "enlisted")
                .empty(),
        "registered query set");
  const fr::ReplaceResult127 registered = attempt();
  check(!registered.ok() &&
            contains(registered.error, "LockedItemRefused") &&
            history.total() == 0 &&
            read_file(fixture.root +
                      "/assets/scripts/registered.aicl") ==
                "registered script body\n",
        "registered script replace refused untouched");
  // Missing asset hit is read-only.
  check(m128::set_query128(&mount, "ghost").empty() &&
            m128::set_replacement128(&mount, "phantom")
                .empty(),
        "ghost query set");
  const fr::ReplaceResult127 ghost = attempt();
  check(!ghost.ok() &&
            contains(ghost.error, "LockedItemRefused") &&
            history.total() == 0,
        "missing asset replace refused untouched");
  // Non-plain asset name refuses in the validator.
  check(m128::set_query128(&mount, "harbor").empty() &&
            m128::set_replacement128(&mount, "a/b").empty(),
        "slash replacement set");
  const fr::ReplaceResult127 slash = attempt();
  check(!slash.ok() &&
            contains(slash.error,
                     "AssetNameNotPlainFileRefused") &&
            history.total() == 0 &&
            entity_name(fixture, fixture.harbor_gate) ==
                "Harbor Gate",
        "slash asset name refused untouched");
  // Target path already on disk refuses whole.
  write_file(fixture.root + "/assets/mesh/pier_gate.glb",
             "standing file");
  check(m128::set_replacement128(&mount, "pier").empty(),
        "pier replacement set");
  const fr::ReplaceResult127 target = attempt();
  check(!target.ok() &&
            contains(target.error,
                     "AssetTargetExistsRefused") &&
            history.total() == 0 &&
            entity_name(fixture, fixture.harbor_gate) ==
                "Harbor Gate" &&
            read_file(fixture.root +
                      "/assets/mesh/pier_gate.glb") ==
                "standing file" &&
            read_file(fixture.root +
                      "/assets/scripts/harbor.aicl") ==
                "open the Harbor gate\nHARBOR lights on\n",
        "target exists refused whole untouched");
  // Removing the standing file lets it land.
  check(wf::fs::remove_file(fixture.root +
                            "/assets/mesh/pier_gate.glb")
            .ok(),
        "remove standing target");
  const fr::ReplaceResult127 done = attempt();
  check(done.ok() && history.total() == 1,
        "replace lands after target removed");
  // No matches / identical / empty query refuse.
  check(m128::set_query128(&mount, "zzzz").empty(),
        "no match query set");
  check(contains(attempt().error, "NoMatchesRefused") &&
            history.total() == 1,
        "no matches refused no entry");
  check(m128::set_query128(&mount, "pier").empty() &&
            m128::set_replacement128(&mount, "pier")
                .empty() &&
            contains(attempt().error,
                     "ReplaceIdenticalRefused"),
        "identical replacement refused");
  check(m128::set_query128(&mount, "").empty() &&
            contains(attempt().error, "QueryEmptyRefused"),
        "empty query replace refused");
  check(m128::close_mount128(&mount).empty() &&
            contains(attempt().error,
                     "OverlayClosedRefused"),
        "closed replace refused");
  check(contains(m128::replace_all128(
                     nullptr, &fixture.document,
                     &fixture.manifest, fixture.root, true,
                     &history, nullptr)
                     .error,
                 "NullTarget"),
        "replace null mount refused");
}

void test_mount_routing() {
  Fixture128 fixture = make_fixture("route");
  m128::Mount128 mount;
  m128::Host128 host;
  std::string jumped;
  host.jump = [&jumped](const fr::Hit127& hit,
                        const m128::Mount128&) {
    jumped = std::string(fr::source_name127(hit.source)) +
             ":" + hit.item_label;
    return std::string();
  };
  // Closed routing is ignored, nothing consumed.
  const m128::RouteResult128 closed =
      m128::route_key128(&mount, m128::MountKey128::Escape,
                         host);
  check(closed.ok() && closed.action == "ignored_closed",
        "route closed ignored");
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty() &&
            m128::set_query128(&mount, "harbor").empty() &&
            mount.state.total == 7 &&
            mount.state.selected == 0,
        "route mount open hits selected");
  // Illegal edits refuse untouched.
  check(contains(m128::set_query128(&mount, "a\nb"),
                 "QueryNewlineRefused") &&
            mount.state.query == "harbor" &&
            mount.state.total == 7,
        "illegal query refused untouched");
  fr::Options127 none;
  none.include_entities = false;
  none.include_scripts = false;
  none.include_assets = false;
  check(contains(m128::set_options128(&mount, none),
                 "NoSourceSelectedRefused") &&
            mount.state.options.include_entities,
        "no source options refused untouched");
  // Up wraps to the last hit, Down wraps back.
  const m128::RouteResult128 up = m128::route_key128(
      &mount, m128::MountKey128::Up, host);
  check(up.ok() && up.action == "moved" &&
            mount.state.selected == 6,
        "route up wraps to last");
  const m128::RouteResult128 down = m128::route_key128(
      &mount, m128::MountKey128::Down, host);
  check(down.ok() && mount.state.selected == 0,
        "route down wraps to first");
  // Enter jumps through the host, stays open.
  const m128::RouteResult128 enter = m128::route_key128(
      &mount, m128::MountKey128::Enter, host);
  check(enter.ok() && enter.action == "jump" &&
            enter.has_hit && jumped == "entity:Harbor Gate" &&
            mount.open(),
        "route enter jump host stays open");
  // Backspace and other chords are consumed; the
  // query is the field's, not the router's.
  const m128::RouteResult128 backspace =
      m128::route_key128(&mount,
                         m128::MountKey128::Backspace,
                         host);
  const m128::RouteResult128 other = m128::route_key128(
      &mount, m128::MountKey128::Other, host);
  check(backspace.action == "consumed" &&
            other.action == "consumed" &&
            mount.state.query == "harbor" && mount.open(),
        "route backspace other consumed");
  // Toggle closes; reopening keeps the query and
  // re-searches the fresh corpus.
  const m128::RouteResult128 toggle = m128::route_key128(
      &mount, m128::MountKey128::Toggle, host);
  check(toggle.ok() && toggle.action == "closed" &&
            !mount.open() && mount.close_count == 1,
        "route toggle closes");
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty() &&
            mount.state.query == "harbor" &&
            mount.state.total == 7,
        "reopen keeps query research");
  const m128::RouteResult128 escape = m128::route_key128(
      &mount, m128::MountKey128::Escape, host);
  check(escape.ok() && escape.action == "closed" &&
            !mount.open(),
        "route escape closes");
  // Enter with no hits refuses named, stays open.
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty() &&
            m128::set_query128(&mount, "zzzz").empty(),
        "no hits mount set");
  const m128::RouteResult128 no_hit = m128::route_key128(
      &mount, m128::MountKey128::Enter, host);
  check(!no_hit.ok() &&
            contains(no_hit.error, "NoSelectionRefused") &&
            mount.open(),
        "enter no hits refused stays open");
  check(contains(m128::route_key128(
                     nullptr, m128::MountKey128::Escape,
                     host)
                     .error,
                 "NullTarget"),
        "route null refused named");
  // Refresh under a moved document re-searches.
  check(m128::set_query128(&mount, "harbor").empty() &&
            mount.state.total == 7,
        "refresh query harbor");
  check(fixture.document
            .rename(fixture.harbor_lamp, "pier lamp")
            .ok(),
        "outside rename fixture");
  check(m128::refresh_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty() &&
            mount.state.total == 6,
        "refresh recounts moved document");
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
  for (const std::string& text : m128::drawn_zh_copy128()) {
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
        "every drawn findreplace128 zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge128,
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
        "ui atlas full merge incl findreplace copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : m128::drawn_zh_copy128()) {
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
  check(glyphs, "findreplace128 zh glyphs resolve");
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

  Fixture128 fixture = make_fixture("frames");
  m128::Mount128 mount;
  uh::History116 history;
  m128::Host128 host;
  host.jump = [](const fr::Hit127&,
                 const m128::Mount128&) {
    return std::string();
  };
  host.replace_all = [&]() {
    const fr::ReplaceResult127 result =
        m128::replace_all128(&mount, &fixture.document,
                             &fixture.manifest,
                             fixture.root, true, &history,
                             nullptr);
    return result.error;
  };
  s110::EditorSettings110 en_settings =
      s111::default_app_settings111();
  check(wf::editor::cmdpalette115::
                ensure_alias_in_settings115(
                    &en_settings, rc::app_registry118())
            .empty() &&
            m128::ensure_chords_in_settings128(
                &en_settings, rc::app_registry118())
                .empty() &&
            en_settings.shortcuts.shortcuts.size() == 32,
        "frame settings app table 32");

  const auto render_whole =
      [&](const s110::EditorSettings110& settings,
          m128::WholeWindowProbe128* probe,
          const std::vector<wf::WindowEvent>& events) {
        i18n::I18nState language = settings.language;
        const s111::LocalizedCopy111 copy =
            s111::build_localized_copy111(
                rc::app_i18n_table118(), &language);
        check(copy.ok(), "frame copy builds");
        ui.begin_frame(events,
                       static_cast<std::uint32_t>(width),
                       static_cast<std::uint32_t>(height),
                       1.0f, 1.0f / 60.0f);
        const std::string error =
            m128::render_whole_window128(
                &mount, settings, copy, theme, host, probe);
        ImDrawData* draw = ui.end_frame();
        check(draw != nullptr && draw->TotalVtxCount > 0,
              "frame draw data");
        return error;
      };
  const auto click_at = [&](float cx, float cy,
                            const s110::EditorSettings110&
                                settings,
                            m128::WholeWindowProbe128* probe) {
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
      (void)render_whole(settings, probe, events);
    }
  };

  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(fixture.document,
                                    fixture.manifest,
                                    fixture.root, true))
            .empty(),
        "frame mount opens");
  // First frame: focus requested on the query
  // field; injected typing then edits the query
  // through the real InputText.
  m128::WholeWindowProbe128 focus_probe;
  check(render_whole(en_settings, &focus_probe, {})
            .empty() &&
            focus_probe.overlay.body.drawn,
        "frame first render card drawn");
  m128::WholeWindowProbe128 settle_probe;
  check(render_whole(en_settings, &settle_probe, {})
            .empty(),
        "frame focus settle renders");
  check(settle_probe.overlay.query_focused,
        "query field focused after open");
  m128::WholeWindowProbe128 typed_probe;
  for (const char ch : std::string("harbor")) {
    wf::WindowEvent text;
    text.type = wf::WindowEventType::TextInput;
    text.text_char = static_cast<std::uint32_t>(ch);
    check(render_whole(en_settings, &typed_probe, {text})
              .empty(),
          "frame typing renders");
  }
  check(mount.state.query == "harbor" &&
            mount.state.total == 7,
        "injected typing edits query recounts");
  check(m128::set_replacement128(&mount, "pier").empty(),
        "frame replacement set");

  // EN whole window: chrome at 68 panels, overlay
  // card with seven preview rows, first selected.
  m128::WholeWindowProbe128 en_probe;
  check(render_whole(en_settings, &en_probe, {}).empty() &&
            en_probe.view_menu_items == 68 &&
            en_probe.dock_seed_entries == 68 &&
            en_probe.menu_labels == 3 &&
            en_probe.panel_titles == 8,
        "en whole chrome panels 68");
  check(en_probe.overlay.body.drawn &&
            en_probe.overlay.body.title ==
                "Find and Replace (global)" &&
            en_probe.overlay.body.rows_drawn == 7 &&
            en_probe.overlay.body.highlighted_rows == 1 &&
            en_probe.overlay.body.selected_row == 0 &&
            contains(en_probe.overlay.body.counts_label,
                     "Results: 7"),
        "en overlay seven rows first selected");
  check(contains(en_probe.overlay.body.rows[0].text,
                 "[entity] Harbor Gate") &&
            contains(en_probe.overlay.body.rows[0].text,
                     "[Harbor] Gate") &&
            contains(en_probe.overlay.body.rows[0].text,
                     "[pier] Gate") &&
            contains(en_probe.overlay.body.rows[3].text,
                     "[script] "
                     "assets/scripts/harbor.aicl:1:") &&
            contains(en_probe.overlay.body.rows[6].text,
                     "[asset] harbor_gate.glb"),
        "en rows real sources position context after");
  check(en_probe.overlay.body.query_y1 <=
                en_probe.overlay.body.replace_y0 &&
            en_probe.overlay.body.replace_all_x0 <
                en_probe.overlay.body.close_x0 &&
            en_probe.overlay.body.replace_all_y1 <=
                en_probe.overlay.body.y1,
        "en card rects ordered inside card");
  const std::vector<std::uint8_t> en_image =
      capture("findreplace128_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf(
      "EVIDENCE en rows=%d selected=%d counts=%s %s\n",
      en_probe.overlay.body.rows_drawn,
      en_probe.overlay.body.selected_row,
      en_probe.overlay.body.counts_label.c_str(),
      mount.notes.describe().c_str());

  // Injected row click selects the script row.
  const fr::RowRect127 row = en_probe.overlay.body.rows[3];
  m128::WholeWindowProbe128 row_click;
  click_at((row.x0 + row.x1) * 0.5f,
           (row.y0 + row.y1) * 0.5f, en_settings,
           &row_click);
  check(row_click.overlay.body.clicked_row == 3 &&
            mount.state.selected == 3,
        "injected row click selects");
  // Injected match-case toggle performs through
  // the mount transaction and recounts; toggling
  // back restores the total.
  m128::WholeWindowProbe128 case_click;
  click_at((en_probe.overlay.body.case_x0 +
            en_probe.overlay.body.case_x1) *
               0.5f,
           (en_probe.overlay.body.case_y0 +
            en_probe.overlay.body.case_y1) *
               0.5f,
           en_settings, &case_click);
  check(case_click.overlay.body.case_clicked &&
            mount.state.options.case_sensitive &&
            mount.state.total == 3,
        "injected match case toggle recounts");
  m128::WholeWindowProbe128 case_back;
  click_at((en_probe.overlay.body.case_x0 +
            en_probe.overlay.body.case_x1) *
               0.5f,
           (en_probe.overlay.body.case_y0 +
            en_probe.overlay.body.case_y1) *
               0.5f,
           en_settings, &case_back);
  check(!mount.state.options.case_sensitive &&
            mount.state.total == 7,
        "injected match case toggle back recounts");
  // Injected replace-all click performs the real
  // transaction: one history entry, files renamed.
  m128::WholeWindowProbe128 replace_probe;
  check(render_whole(en_settings, &replace_probe, {})
            .empty(),
        "replace frame renders");
  m128::WholeWindowProbe128 replace_click;
  click_at((replace_probe.overlay.body.replace_all_x0 +
            replace_probe.overlay.body.replace_all_x1) *
               0.5f,
           (replace_probe.overlay.body.replace_all_y0 +
            replace_probe.overlay.body.replace_all_y1) *
               0.5f,
           en_settings, &replace_click);
  check(replace_click.overlay.clicked_action ==
                "replace_all" &&
            history.total() == 1 &&
            entity_name(fixture, fixture.harbor_gate) ==
                "pier Gate" &&
            wf::fs::file_exists(fixture.root +
                                "/assets/mesh/"
                                "pier_gate.glb") &&
            mount.state.total == 0,
        "injected replace click lands transaction");
  m128::WholeWindowProbe128 after_probe;
  check(render_whole(en_settings, &after_probe, {})
                .empty() &&
            after_probe.overlay.body.rows_drawn == 0 &&
            contains(after_probe.overlay.body.counts_label,
                     "Results: 0"),
        "after replace card shows zero results");
  (void)capture("findreplace128_en_after.png");
  // Injected close click closes through the mount.
  m128::WholeWindowProbe128 close_click;
  click_at((after_probe.overlay.body.close_x0 +
            after_probe.overlay.body.close_x1) *
               0.5f,
           (after_probe.overlay.body.close_y0 +
            after_probe.overlay.body.close_y1) *
               0.5f,
           en_settings, &close_click);
  check(close_click.overlay.clicked_action == "close" &&
            !mount.open(),
        "injected close click closes");
  m128::WholeWindowProbe128 closed_probe;
  check(render_whole(en_settings, &closed_probe, {})
                .empty() &&
            !closed_probe.overlay.body.drawn,
        "closed overlay draws no card");

  // ZH whole window on a fresh fixture: zh title /
  // tags / counts on the CJK atlas, seven rows.
  Fixture128 zh_fixture = make_fixture("frames-zh");
  check(m128::open_mount128(
            &mount,
            m128::collect_corpus128(zh_fixture.document,
                                    zh_fixture.manifest,
                                    zh_fixture.root, true))
            .empty() &&
            m128::set_query128(&mount, "harbor").empty() &&
            m128::set_replacement128(&mount, "pier")
                .empty() &&
            mount.state.total == 7,
        "zh fixture open query replacement");
  s110::EditorSettings110 zh_settings = en_settings;
  check(s110::set_language110(&zh_settings,
                              i18n::Language::ZhCn,
                              rc::app_registry118())
            .empty(),
        "zh settings");
  m128::WholeWindowProbe128 zh_probe;
  check(render_whole(zh_settings, &zh_probe, {}).empty() &&
            zh_probe.view_menu_items == 68 &&
            zh_probe.overlay.body.drawn &&
            zh_probe.overlay.body.title == "全局找与换" &&
            zh_probe.overlay.body.rows_drawn == 7 &&
            contains(zh_probe.overlay.body.counts_label,
                     "结果: 7") &&
            contains(zh_probe.overlay.body.rows[0].text,
                     "[场景] Harbor Gate") &&
            contains(zh_probe.overlay.body.rows[3].text,
                     "[脚本]") &&
            contains(zh_probe.overlay.body.rows[6].text,
                     "[资产]"),
        "zh overlay title tags counts rows");
  const std::vector<std::uint8_t> zh_image =
      capture("findreplace128_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf(
      "EVIDENCE zh rows=%d title=%s counts=%s\n",
      zh_probe.overlay.body.rows_drawn,
      zh_probe.overlay.body.title.c_str(),
      zh_probe.overlay.body.counts_label.c_str());

  // Broken theme refuses named; null mount too.
  ui.begin_frame({}, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  th::Theme broken = theme;
  broken.tokens.clear();
  m128::Probe128 broken_probe;
  check(!m128::render_overlay128(&mount, broken,
                                 i18n::Language::En, host,
                                 &broken_probe)
             .empty(),
        "invalid theme overlay refused named");
  check(contains(m128::render_overlay128(
                     nullptr, theme, i18n::Language::En,
                     host, &broken_probe),
                 "NullTarget"),
        "null mount overlay refused named");
  (void)ui.end_frame();
  ui.shutdown();
}
}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance128-20261227";
  test_flags_chords_coverage();
  test_collect_real_corpus();
  test_replace_transaction_undo();
  test_replace_refusals();
  test_mount_routing();
  test_atlas();
  test_frames(dir);
  std::printf("editor128 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
