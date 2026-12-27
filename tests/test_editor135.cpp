// 135th cut B group: entity layers mounted in
// EditorApp + ini persistence
// (editor_layers135.h over the 134th-cut data
// layer, a section of the existing Hierarchy
// panel). Covers:
//   - registration verdict: section of the
//     Hierarchy panel, not a new panel --
//     registry stays 68, i18n table 114,
//     mounted in EditorApp by this cut;
//   - ini sibling path: eighth versioned file
//     shuttleforge_editor_layers.v1.ini, version
//     mismatch and bad directory refused by
//     name, trailing slash normalised;
//   - four startup states: Disabled /
//     SeedDefault / LoadExisting / RefusedNamed,
//     a malformed-input table each refused by
//     name with file_preserved standing and the
//     default state running (never silent);
//   - prepare_save: only a clean seed/load
//     produces a write, byte-exact round trip,
//     disabled/refused produce no text (the
//     shutdown-only-clean rule at the decision
//     layer EditorApp calls);
//   - host file flow on real temp files: seed
//     writes, reload restores, a malformed file
//     stays byte-identical through decide +
//     refused save;
//   - pre-init session merge: session layer
//     wins its name and flags, new layers
//     append with fresh ids, session
//     assignments win per entity, restored
//     entries stand, capacity refusal is
//     transactional;
//   - live gates EditorApp wires: hidden-layer
//     select refusal by name, locked-layer edit
//     refusal by name, own hidden/locked flags
//     not consulted by the layer gates,
//     hidden-layer selection prune keeps stale
//     and own-hidden entries;
//   - bilingual copy reuses the 134th-cut copy,
//     merged-atlas glyphs only, merge unchanged
//     359, glyphs resolve in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (mirrored
//     chrome around the real layers section and
//     real outline rows, ini decision standing
//     in the inspector mirror): injected hide
//     click prunes the selection and the
//     prepared ini text records the hidden
//     layer, injected lock + assign clicks
//     refuse by name.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome around the real section, not a
// captured EditorApp frame; the EditorApp mount
// itself is verified by editor_app.cpp
// syntax-only -Werror plus this decision-layer
// test, not by a running editor. A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor135.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance135-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_layers135.h"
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

namespace ly = wf::editor::layers134;
namespace l5 = wf::editor::layers135;
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace ed = wf::editor;
using wf::editor::UiContext;

constexpr std::size_t kExpectedMerge135 = 359;

// ---- Fixture --------------------------------------
// Neutral scene: two terrain meshes, two props,
// a camera, a hidden mesh, a locked plain and
// one ungrouped marker (the 134th-cut fixture).
struct Fixture135 {
  ed::EditorDocument document =
      ed::EditorDocument::create("Fixture");
  ed::ObjectId terrain_a = ed::kInvalidObjectId;
  ed::ObjectId terrain_b = ed::kInvalidObjectId;
  ed::ObjectId prop_a = ed::kInvalidObjectId;
  ed::ObjectId prop_b = ed::kInvalidObjectId;
  ed::ObjectId camera = ed::kInvalidObjectId;
  ed::ObjectId hidden_one = ed::kInvalidObjectId;
  ed::ObjectId locked_one = ed::kInvalidObjectId;
  ed::ObjectId marker = ed::kInvalidObjectId;
};

ed::ObjectId add_object(ed::EditorDocument* document,
                        const char* name) {
  const auto result =
      document->add_object(name, ed::kInvalidObjectId);
  check(result.ok(), "fixture add object");
  return result.ok() ? result.value() : ed::kInvalidObjectId;
}

Fixture135 make_fixture() {
  Fixture135 fixture;
  fixture.terrain_a =
      add_object(&fixture.document, "TerrainA");
  fixture.terrain_b =
      add_object(&fixture.document, "TerrainB");
  fixture.prop_a = add_object(&fixture.document, "PropA");
  fixture.prop_b = add_object(&fixture.document, "PropB");
  fixture.camera = add_object(&fixture.document, "Camera");
  fixture.hidden_one =
      add_object(&fixture.document, "HiddenOne");
  fixture.locked_one =
      add_object(&fixture.document, "LockedOne");
  fixture.marker = add_object(&fixture.document, "Marker");
  check(fixture.document
            .set_hidden(fixture.hidden_one, true)
            .ok(),
        "fixture hide");
  check(fixture.document
            .set_locked(fixture.locked_one, true)
            .ok(),
        "fixture lock");
  return fixture;
}

// Default + Terrain + Props + Cameras, with the
// fixture entities assigned (marker, hidden and
// locked stay ungrouped).
struct Layered135 {
  ly::State134 state = ly::make_default_state134();
  ly::LayerId terrain = ly::kNoLayer134;
  ly::LayerId props = ly::kNoLayer134;
  ly::LayerId cameras = ly::kNoLayer134;
};

Layered135 make_layered(const Fixture135& fixture) {
  Layered135 layered;
  ly::Op134 op = ly::add_layer134(&layered.state, "Terrain");
  check(op.ok(), "layered add terrain");
  layered.terrain = op.id;
  op = ly::add_layer134(&layered.state, "Props");
  check(op.ok(), "layered add props");
  layered.props = op.id;
  op = ly::add_layer134(&layered.state, "Cameras");
  check(op.ok(), "layered add cameras");
  layered.cameras = op.id;
  std::vector<ed::ObjectId> terrain_ids;
  terrain_ids.push_back(fixture.terrain_a);
  terrain_ids.push_back(fixture.terrain_b);
  check(ly::assign_many134(&layered.state, terrain_ids,
                           layered.terrain)
            .ok(),
        "layered assign terrain");
  std::vector<ed::ObjectId> prop_ids;
  prop_ids.push_back(fixture.prop_a);
  prop_ids.push_back(fixture.prop_b);
  check(ly::assign_many134(&layered.state, prop_ids,
                           layered.props)
            .ok(),
        "layered assign props");
  check(ly::assign_entity134(&layered.state, fixture.camera,
                             layered.cameras)
            .ok(),
        "layered assign camera");
  return layered;
}

std::string serialized(const ly::State134& state) {
  std::string text;
  check(ly::serialize134(state, &text).empty(),
        "serialize ok");
  return text;
}

void test_flags_registration() {
  check(!l5::kRealWindowVerified &&
            !l5::kRealClickVerified &&
            !l5::kGpuUploadVerified &&
            l5::kEditorAppMounted &&
            !l5::kRegisteredAsPanel &&
            l5::kEmbeddedInHierarchy &&
            l5::kAppPanelCount135 == 68 &&
            !l5::kA3Authorized && !l5::kBeyondUeClaimed,
        "honest flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_ini_path() {
  check(l5::layers_ini_filename135(1) ==
            "shuttleforge_editor_layers.v1.ini",
        "ini filename v1");
  const l5::LayersIniPath135 plain =
      l5::layers_ini_path135("cfg");
  check(plain.ok() &&
            plain.path ==
                "cfg/shuttleforge_editor_layers.v1.ini",
        "ini path joins directory");
  const l5::LayersIniPath135 slashed =
      l5::layers_ini_path135("cfg///");
  check(slashed.ok() && slashed.path == plain.path,
        "ini path trailing slash normalised");
  const l5::LayersIniPath135 cwd = l5::layers_ini_path135("");
  check(cwd.ok() &&
            cwd.path == "shuttleforge_editor_layers.v1.ini",
        "ini path empty directory is cwd");
  const l5::LayersIniPath135 version =
      l5::layers_ini_path135("cfg", 2);
  check(!version.ok() &&
            contains(version.error,
                     "LayersIniVersionMismatch") &&
            version.path.empty(),
        "ini version mismatch refused by name");
  const l5::LayersIniPath135 dotdot =
      l5::layers_ini_path135("cfg/../etc");
  check(!dotdot.ok() &&
            contains(dotdot.error, "DirectoryRefused"),
        "ini dotdot directory refused by name");
  std::string control = "cfg";
  control.push_back('\x01');
  const l5::LayersIniPath135 bad =
      l5::layers_ini_path135(control);
  check(!bad.ok() &&
            contains(bad.error, "DirectoryRefused"),
        "ini control-char directory refused by name");
}

void test_startup_four_states() {
  const Fixture135 fixture = make_fixture();
  const Layered135 layered = make_layered(fixture);
  const std::string text = serialized(layered.state);

  // Disabled: host did not enable persistence.
  const l5::LayersStartup135 disabled =
      l5::decide_layers_startup135(false, "cfg",
                                   std::nullopt);
  check(disabled.decision ==
                l5::LayersStartupDecision135::Disabled &&
            !disabled.persistence_active() &&
            disabled.state.layers.size() == 1 &&
            contains(disabled.status, "LayersIniDisabled"),
        "startup disabled");
  check(std::string(l5::layers_startup_decision_name135(
            disabled.decision)) == "disabled",
        "decision name disabled");
  const l5::LayersSave135 disabled_save =
      l5::prepare_save135(disabled, layered.state);
  check(!disabled_save.ok() &&
            contains(disabled_save.error,
                     "LayersIniSaveRefused") &&
            contains(disabled_save.error,
                     "decision=disabled") &&
            disabled_save.text.empty(),
        "disabled save refused, no text");

  // SeedDefault: enabled, no file yet.
  const l5::LayersStartup135 seed =
      l5::decide_layers_startup135(true, "cfg",
                                   std::nullopt);
  check(seed.decision ==
                l5::LayersStartupDecision135::SeedDefault &&
            seed.persistence_active() &&
            seed.state.layers.size() == 1 &&
            seed.path ==
                "cfg/shuttleforge_editor_layers.v1.ini" &&
            contains(seed.status, "LayersIniSeedDefault"),
        "startup seed default");
  const l5::LayersSave135 seed_save =
      l5::prepare_save135(seed, layered.state);
  check(seed_save.ok() && seed_save.text == text &&
            seed_save.path == seed.path,
        "seed save byte-exact text");

  // LoadExisting: enabled, file parses.
  const l5::LayersStartup135 loaded =
      l5::decide_layers_startup135(true, "cfg", text);
  check(loaded.decision ==
                l5::LayersStartupDecision135::
                    LoadExisting &&
            loaded.persistence_active() &&
            loaded.state.layers == layered.state.layers &&
            loaded.state.assignments ==
                layered.state.assignments &&
            loaded.state.selected_layer ==
                layered.state.selected_layer &&
            contains(loaded.status, "LayersIniLoaded") &&
            contains(loaded.status, "layers=4") &&
            contains(loaded.status, "assignments=5"),
        "startup load existing");
  const l5::LayersSave135 loaded_save =
      l5::prepare_save135(loaded, loaded.state);
  check(loaded_save.ok() && loaded_save.text == text,
        "load save round trip byte-exact");

  // RefusedNamed: malformed table. Each stands
  // named with file_preserved, runs the default
  // state, and produces no save text.
  std::vector<std::string> malformed;
  malformed.push_back("garbage\n");
  malformed.push_back("");
  std::string v2 = text;
  v2.replace(v2.find("v1"), 2, "v2");
  malformed.push_back(v2);
  std::string crlf = text;
  crlf.insert(crlf.find('\n'), "\r");
  malformed.push_back(crlf);
  malformed.push_back(text.substr(0, text.size() - 1));
  std::string count = text;
  count.replace(count.find("layers=4"), 8, "layers=3");
  malformed.push_back(count);
  std::string dup = text;
  dup.replace(dup.find("name=Props"), 10, "name=Terrain");
  malformed.push_back(dup);
  for (const std::string& bad_text : malformed) {
    const l5::LayersStartup135 refused =
        l5::decide_layers_startup135(true, "cfg", bad_text);
    check(refused.decision ==
                  l5::LayersStartupDecision135::
                      RefusedNamed &&
              !refused.persistence_active() &&
              refused.state.layers.size() == 1 &&
              contains(refused.status, "file_preserved") &&
              contains(refused.status,
                       "layers_persistence_disabled"),
          "startup malformed refused named");
    const l5::LayersSave135 refused_save =
        l5::prepare_save135(refused, layered.state);
    check(!refused_save.ok() &&
              contains(refused_save.error,
                       "decision=refused_named") &&
              refused_save.text.empty(),
          "refused save produces no write");
  }
  // The version mismatch is named as such.
  const l5::LayersStartup135 mismatch =
      l5::decide_layers_startup135(true, "cfg", v2);
  check(contains(mismatch.status,
                 "LayersIniVersionMismatch"),
        "startup version mismatch named");
  // Bad directory with persistence enabled.
  const l5::LayersStartup135 bad_dir =
      l5::decide_layers_startup135(true, "cfg/../etc",
                                   std::nullopt);
  check(bad_dir.decision ==
                l5::LayersStartupDecision135::
                    RefusedNamed &&
            contains(bad_dir.status, "DirectoryRefused") &&
            contains(bad_dir.status, "file_preserved"),
        "startup bad directory refused named");
  std::printf(
      "EVIDENCE startup disabled/seed/load/refused "
      "malformed=%zu\n",
      malformed.size());
}

void test_host_file_flow() {
  const Fixture135 fixture = make_fixture();
  const Layered135 layered = make_layered(fixture);
  const std::filesystem::path dir =
      std::filesystem::temp_directory_path() /
      "wf_layers135_test";
  std::filesystem::remove_all(dir);
  std::filesystem::create_directories(dir);
  const std::string dir_text = dir.string();

  // Seed: no file, prepare + host write, reload.
  const l5::LayersStartup135 seed =
      l5::decide_layers_startup135(true, dir_text,
                                   std::nullopt);
  check(seed.decision ==
            l5::LayersStartupDecision135::SeedDefault,
        "file flow seed");
  const l5::LayersSave135 save =
      l5::prepare_save135(seed, layered.state);
  check(save.ok(), "file flow seed save prepared");
  {
    std::ofstream out(save.path, std::ios::binary);
    out << save.text;
  }
  std::string on_disk;
  {
    std::ifstream in(save.path, std::ios::binary);
    on_disk.assign(std::istreambuf_iterator<char>(in),
                   std::istreambuf_iterator<char>());
  }
  check(on_disk == save.text, "file flow bytes on disk");
  const l5::LayersStartup135 loaded =
      l5::decide_layers_startup135(true, dir_text, on_disk);
  check(loaded.decision ==
                l5::LayersStartupDecision135::
                    LoadExisting &&
            loaded.state.assignments ==
                layered.state.assignments,
        "file flow reload restores");

  // Malformed: decide refuses, save refuses, the
  // host writes nothing, bytes stay identical.
  const std::string malformed =
      "shuttleforge-layers134 v9 layers=1 "
      "assignments=0 next=2 selected=1\n"
      "layer id=1 name=Default visible=1 locked=0\n";
  {
    std::ofstream out(save.path, std::ios::binary);
    out << malformed;
  }
  const l5::LayersStartup135 refused =
      l5::decide_layers_startup135(true, dir_text,
                                   malformed);
  check(refused.decision ==
                l5::LayersStartupDecision135::
                    RefusedNamed &&
            contains(refused.status,
                     "LayersIniVersionMismatch"),
        "file flow malformed refused");
  const l5::LayersSave135 refused_save =
      l5::prepare_save135(refused, layered.state);
  check(!refused_save.ok() && refused_save.text.empty(),
        "file flow refused save no write");
  std::string after;
  {
    std::ifstream in(save.path, std::ios::binary);
    after.assign(std::istreambuf_iterator<char>(in),
                 std::istreambuf_iterator<char>());
  }
  check(after == malformed,
        "file flow malformed byte-identical");
  std::filesystem::remove_all(dir);
}

void test_merge() {
  const Fixture135 fixture = make_fixture();
  Layered135 restored = make_layered(fixture);
  // Session made before init: a Terrain layer
  // (same name, hidden+locked), a fresh Fx layer
  // holding the marker, prop_a moved to Fx, the
  // default layer locked, Fx selected.
  ly::State134 session = ly::make_default_state134();
  ly::Op134 op = ly::add_layer134(&session, "Terrain");
  check(op.ok(), "merge session terrain");
  const ly::LayerId session_terrain = op.id;
  op = ly::add_layer134(&session, "Fx");
  check(op.ok(), "merge session fx");
  const ly::LayerId session_fx = op.id;
  check(ly::assign_entity134(&session, fixture.marker,
                             session_fx)
            .ok(),
        "merge session assign marker");
  check(ly::assign_entity134(&session, fixture.prop_a,
                             session_fx)
            .ok(),
        "merge session assign prop");
  check(ly::set_layer_visible134(&session, session_terrain,
                                 false)
            .ok(),
        "merge session hide terrain");
  check(ly::set_layer_locked134(&session, session_terrain,
                                true)
            .ok(),
        "merge session lock terrain");
  check(ly::set_layer_locked134(
            &session, ly::kDefaultLayerId134, true)
            .ok(),
        "merge session lock default");
  check(ly::select_layer134(&session, session_fx).ok(),
        "merge session select fx");
  check(l5::session_layers_nontrivial135(session),
        "session nontrivial");
  check(!l5::session_layers_nontrivial135(
            ly::make_default_state134()),
        "default session trivial");

  ly::State134 base = restored.state;
  check(l5::merge_layers135(&base, session).empty(),
        "merge applies");
  check(base.layers.size() == 5, "merge appends fx only");
  const ly::Layer134* terrain =
      ly::find_layer_by_name134(base, "Terrain");
  check(terrain != nullptr &&
            terrain->id == restored.terrain &&
            !terrain->visible && terrain->locked,
        "merge session wins name and flags");
  const ly::Layer134* fx =
      ly::find_layer_by_name134(base, "Fx");
  check(fx != nullptr && fx->id != session_fx &&
            base.selected_layer == fx->id,
        "merge fx fresh id and selected remapped");
  check(fx != nullptr &&
            ly::entity_layer134(base, fixture.marker) ==
                fx->id &&
            ly::entity_layer134(base, fixture.prop_a) ==
                fx->id,
        "merge session assignments win");
  check(ly::entity_layer134(base, fixture.prop_b) ==
                restored.props &&
            ly::entity_layer134(base, fixture.camera) ==
                restored.cameras &&
            ly::entity_layer134(base, fixture.terrain_a) ==
                restored.terrain,
        "merge restored assignments stand");
  const ly::Layer134* fallback = ly::find_layer134(
      base, ly::kDefaultLayerId134);
  check(fallback != nullptr && fallback->locked,
        "merge default flags from session");
  check(ly::validate_state134(base).empty(),
        "merge result valid");

  // Capacity refusal is transactional.
  ly::State134 full = ly::make_default_state134();
  for (std::size_t i = 1; i < ly::kCapacity134; ++i) {
    check(ly::add_layer134(
              &full, "L" + std::to_string(i))
              .ok(),
          "merge fill capacity");
  }
  ly::State134 extra = ly::make_default_state134();
  check(ly::add_layer134(&extra, "OneMore").ok(),
        "merge extra layer");
  const std::string before = serialized(full);
  const std::string error = l5::merge_layers135(&full, extra);
  check(!error.empty() && serialized(full) == before,
        "merge capacity refusal transactional");
  check(contains(l5::merge_layers135(nullptr, extra),
                 "NullTarget"),
        "merge null base refused by name");
}

void test_gates() {
  const Fixture135 fixture = make_fixture();
  Layered135 layered = make_layered(fixture);
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(fixture.document);

  check(l5::select_refusal135(layered.state,
                              fixture.prop_a)
            .empty() &&
            l5::edit_refusal135(layered.state,
                                fixture.prop_a)
                .empty(),
        "gates open on visible unlocked layer");
  // Own flags are not consulted by the layer
  // gates: own-hidden / own-locked entities in
  // the default layer pass the layer gate (host
  // semantics stand).
  check(l5::select_refusal135(layered.state,
                              fixture.hidden_one)
            .empty() &&
            l5::edit_refusal135(layered.state,
                                fixture.locked_one)
                .empty(),
        "gates ignore own flags");

  check(ly::set_layer_visible134(&layered.state,
                                 layered.props, false)
            .ok(),
        "gates hide props");
  const std::string select_refusal =
      l5::select_refusal135(layered.state, fixture.prop_a);
  check(contains(select_refusal,
                 "HiddenLayerNotSelectableRefused") &&
            contains(select_refusal, "Layers134:"),
        "hidden layer select refused by name");
  check(l5::edit_refusal135(layered.state, fixture.prop_a)
            .empty(),
        "hidden layer alone does not block edit");

  check(ly::set_layer_locked134(&layered.state,
                                layered.terrain, true)
            .ok(),
        "gates lock terrain");
  const std::string edit_refusal =
      l5::edit_refusal135(layered.state, fixture.terrain_a);
  check(contains(edit_refusal,
                 "LockedLayerNotEditableRefused") &&
            contains(edit_refusal, "Layers134:"),
        "locked layer edit refused by name");
  check(l5::select_refusal135(layered.state,
                              fixture.terrain_a)
            .empty(),
        "locked layer stays selectable");

  // Prune: hidden-layer entries go, stale and
  // own-hidden entries stand.
  std::set<ed::ObjectId> selection;
  selection.insert(fixture.prop_a);
  selection.insert(fixture.prop_b);
  selection.insert(fixture.hidden_one);
  selection.insert(fixture.marker);
  ed::ObjectId stale;
  check(ed::ObjectId::from_string(
            "ffffffffffffffffffffffffffffffff", stale),
        "gates stale id parses");
  selection.insert(stale);
  const std::size_t removed =
      l5::prune_hidden_layer_selection135(layered.state,
                                          refs,
                                          &selection);
  check(removed == 2 && selection.size() == 3 &&
            selection.count(fixture.hidden_one) == 1 &&
            selection.count(fixture.marker) == 1 &&
            selection.count(stale) == 1,
        "prune hidden layer only");
  check(l5::prune_hidden_layer_selection135(
            layered.state, refs, nullptr) == 0,
        "prune null selection");

  const l5::LayersStartup135 seed =
      l5::decide_layers_startup135(true, "cfg",
                                   std::nullopt);
  const std::string described =
      l5::describe135(layered.state, refs, seed, 3);
  check(contains(described, "layers135") &&
            contains(described, "registry=68") &&
            contains(described, "panel=0") &&
            contains(described, "mounted=1") &&
            contains(described, "ini_decision=seed_default") &&
            contains(described, "ini_writes=3") &&
            contains(described,
                     "real_window=NOT_VERIFIED") &&
            contains(described,
                     "real_click=NOT_VERIFIED") &&
            contains(described, "gpu=NOT_VERIFIED"),
        "describe135 honest line");
  std::printf("EVIDENCE describe %s\n",
              described.c_str());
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
  for (const std::string& text : ly::drawn_zh_copy134()) {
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
        "every drawn layers zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge135,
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
        "ui atlas full merge incl layers copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : ly::drawn_zh_copy134()) {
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
  check(glyphs, "layers zh glyphs resolve");
  (void)ui.end_frame();
  ui.shutdown();
}

// CPU rasterizer over draw data sampling the
// atlas RGBA alpha (the 129th-cut route).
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
// the real layers section + real outline rows.
// The viewport mirror lists exactly
// visible_entities134, so a hidden layer's
// entities visibly drop out of it; the
// inspector mirror stands the ini decision and
// the live gate verdicts EditorApp wires.
struct Frame135 {
  Fixture135 fixture = make_fixture();
  Layered135 layered = make_layered(fixture);
  std::set<ed::ObjectId> selection;
  ly::Probe134 probe;
  l5::LayersStartup135 startup =
      l5::decide_layers_startup135(true, "cfg",
                                   std::nullopt);
};

const ly::EntityRef134* find_ref(
    const std::vector<ly::EntityRef134>& refs,
    ed::ObjectId id) {
  for (const ly::EntityRef134& ref : refs)
    if (ref.id == id) return &ref;
  return nullptr;
}

void render_frame135(Frame135& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  const ly::Copy134 copy = ly::copy134(language);
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(frame.fixture.document);
  // The EditorApp hierarchy build re-prunes the
  // hidden-layer selection every frame.
  (void)l5::prune_hidden_layer_selection135(
      frame.layered.state, refs, &frame.selection);
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(470.0f, 690.0f));
  if (ImGui::Begin("Hierarchy")) {
    for (const ly::EntityRef134& ref : refs) {
      const ly::LayerId layer =
          ly::entity_layer134(frame.layered.state, ref.id);
      const ly::Layer134* holder =
          ly::find_layer134(frame.layered.state, layer);
      std::string label = ref.name + "  [";
      label += holder != nullptr
                   ? ly::display_name134(*holder, copy)
                   : "?";
      label += "]";
      if (!ly::effective_visible134(frame.layered.state,
                                    ref))
        label += "  (" + std::string(copy.hidden) + ")";
      if (ImGui::Selectable(
              label.c_str(),
              frame.selection.count(ref.id) != 0)) {
        // The EditorApp select() layer gate.
        if (l5::select_refusal135(frame.layered.state,
                                  ref.id)
                .empty()) {
          frame.selection.clear();
          frame.selection.insert(ref.id);
        }
      }
    }
    ImGui::Separator();
    (void)ly::render134(&frame.layered.state, refs,
                        &frame.selection, theme, language,
                        &frame.probe);
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(502.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(500.0f, 690.0f));
  if (ImGui::Begin("Viewport")) {
    const std::vector<ly::EntityRef134> visible =
        ly::visible_entities134(frame.layered.state, refs);
    ImGui::Text("visible entities: %zu", visible.size());
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        at, ImVec2(at.x + 468.0f, at.y + 560.0f),
        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 468.0f, at.y + 560.0f),
                  IM_COL32(74, 74, 74, 255));
    float box_y = at.y + 16.0f;
    for (const ly::EntityRef134& ref : visible) {
      draw->AddRectFilled(
          ImVec2(at.x + 16.0f, box_y),
          ImVec2(at.x + 150.0f, box_y + 34.0f),
          IM_COL32(58, 58, 58, 255));
      draw->AddRect(ImVec2(at.x + 16.0f, box_y),
                    ImVec2(at.x + 150.0f, box_y + 34.0f),
                    IM_COL32(184, 184, 184, 255));
      draw->AddText(ImVec2(at.x + 24.0f, box_y + 10.0f),
                    IM_COL32(242, 242, 242, 255),
                    ref.name.c_str());
      box_y += 46.0f;
    }
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(1018.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(246.0f, 690.0f));
  if (ImGui::Begin("Inspector")) {
    ImGui::Text("%s: %zu", copy.selected,
                frame.selection.size());
    for (ed::ObjectId id : frame.selection) {
      const ly::EntityRef134* ref = find_ref(refs, id);
      if (ref == nullptr) continue;
      const ly::LayerId layer =
          ly::entity_layer134(frame.layered.state, id);
      const ly::Layer134* holder =
          ly::find_layer134(frame.layered.state, layer);
      ImGui::TextUnformatted(ref->name.c_str());
      ImGui::Text("%s: %s", copy.title,
                  holder != nullptr
                      ? ly::display_name134(*holder, copy)
                      : "?");
      ImGui::Text(
          "selectable: %s editable: %s",
          l5::select_refusal135(frame.layered.state, id)
                  .empty()
              ? "yes"
              : "no",
          l5::edit_refusal135(frame.layered.state, id)
                  .empty()
              ? "yes"
              : "no");
    }
    ImGui::Separator();
    ImGui::TextWrapped("%s", frame.startup.status.c_str());
    ImGui::TextWrapped(
        "%s",
        l5::describe135(frame.layered.state, refs,
                        frame.startup, 0)
            .c_str());
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button(bool pressed, float x, float y) {
  wf::WindowEvent event;
  event.type = pressed
                   ? wf::WindowEventType::MouseButtonPressed
                   : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at135(Frame135& frame, UiContext& ui,
                 i18n::Language language, float x, float y,
                 int width, int height) {
  std::vector<wf::WindowEvent> move;
  move.push_back(mouse_move(x, y));
  render_frame135(frame, ui, language, move, width, height);
  std::vector<wf::WindowEvent> press;
  press.push_back(mouse_move(x, y));
  press.push_back(mouse_button(true, x, y));
  render_frame135(frame, ui, language, press, width,
                  height);
  std::vector<wf::WindowEvent> release;
  release.push_back(mouse_move(x, y));
  release.push_back(mouse_button(false, x, y));
  render_frame135(frame, ui, language, release, width,
                  height);
}

const ly::RowProbe134* probe_row(const Frame135& frame,
                                 ly::LayerId id) {
  for (const ly::RowProbe134& row : frame.probe.rows)
    if (row.id == id) return &row;
  return nullptr;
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
    check(font != nullptr && font_w > 0, "frame font pixels");
    const th::Color bg = th::gray(18);
    const std::vector<std::uint8_t> image = rasterize(
        font, static_cast<int>(font_w),
        static_cast<int>(font_h), bg, width, height);
    check(count_non_clear(image, bg) > 30000, "frame ink");
    write_evidence_png(dir, name, image, width, height);
    return image;
  };

  // EN: PropA selected, then the Props layer is
  // hidden through its real checkbox; the
  // selection prunes and the prepared ini text
  // records the hidden layer.
  Frame135 frame;
  frame.selection.insert(frame.fixture.prop_a);
  render_frame135(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn && frame.probe.layers_drawn == 4,
        "en layers section drawn");
  const std::vector<std::uint8_t> en_image =
      capture("layers135_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.probe.footer.c_str());
  const ly::RowProbe134* props_row =
      probe_row(frame, frame.layered.props);
  check(props_row != nullptr, "en props row probed");
  click_at135(frame, ui, i18n::Language::En,
              (props_row->visible_x0 + props_row->visible_x1) *
                  0.5f,
              (props_row->visible_y0 + props_row->visible_y1) *
                  0.5f,
              width, height);
  render_frame135(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(!ly::layer_visible134(frame.layered.state,
                              frame.layered.props) &&
            frame.selection.empty(),
        "injected hide click hides layer, prunes selection");
  check(contains(l5::select_refusal135(
                     frame.layered.state,
                     frame.fixture.prop_a),
                 "HiddenLayerNotSelectableRefused"),
        "hidden layer select gate standing");
  const l5::LayersSave135 after_save =
      l5::prepare_save135(frame.startup,
                          frame.layered.state);
  check(after_save.ok() &&
            contains(after_save.text,
                     "name=Props visible=0"),
        "prepared ini records hidden layer");
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(frame.fixture.document);
  check(ly::visible_entities134(frame.layered.state, refs)
                .size() == 5,
        "hidden layer entities leave viewport list");
  const std::vector<std::uint8_t> after_image =
      capture("layers135_en_after.png");
  check(after_image != en_image,
        "after-hide frame differs from initial");

  // ZH: layer names from merged glyphs, marker
  // selected; lock the terrain layer through its
  // real checkbox (edit gate refuses by name),
  // select it, then the assign button refuses
  // by name; reorder + new layer clicks apply.
  Frame135 zh_frame;
  check(ly::rename_layer134(&zh_frame.layered.state,
                            zh_frame.layered.terrain,
                            "场景")
            .ok(),
        "zh fixture terrain name");
  check(ly::rename_layer134(&zh_frame.layered.state,
                            zh_frame.layered.props, "网格")
            .ok(),
        "zh fixture props name");
  check(ly::rename_layer134(&zh_frame.layered.state,
                            zh_frame.layered.cameras, "相机")
            .ok(),
        "zh fixture cameras name");
  zh_frame.selection.insert(zh_frame.fixture.marker);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.probe.drawn &&
            zh_frame.probe.layers_drawn == 4 &&
            zh_frame.probe.title == "对象分组",
        "zh layers section drawn");
  const ly::RowProbe134* terrain_row =
      probe_row(zh_frame, zh_frame.layered.terrain);
  check(terrain_row != nullptr, "zh terrain row probed");
  click_at135(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->locked_x0 + terrain_row->locked_x1) *
                  0.5f,
              (terrain_row->locked_y0 + terrain_row->locked_y1) *
                  0.5f,
              width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(ly::layer_locked134(zh_frame.layered.state,
                            zh_frame.layered.terrain),
        "zh injected lock click locks layer");
  check(contains(l5::edit_refusal135(
                     zh_frame.layered.state,
                     zh_frame.fixture.terrain_a),
                 "LockedLayerNotEditableRefused"),
        "locked layer edit gate standing");
  terrain_row = probe_row(zh_frame, zh_frame.layered.terrain);
  click_at135(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->row_x0 + terrain_row->row_x1) * 0.5f,
              (terrain_row->row_y0 + terrain_row->row_y1) * 0.5f,
              width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.layered.state.selected_layer ==
            zh_frame.layered.terrain,
        "zh injected row click selects layer");
  click_at135(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.assign_x0 + zh_frame.probe.assign_x1) *
          0.5f,
      (zh_frame.probe.assign_y0 + zh_frame.probe.assign_y1) *
          0.5f,
      width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(contains(zh_frame.layered.state.status,
                 "LayerLockedRefused") &&
            ly::entity_layer134(zh_frame.layered.state,
                                zh_frame.fixture.marker) ==
                ly::kDefaultLayerId134,
        "zh assign into locked layer refused by name");
  const ly::RowProbe134* cameras_row =
      probe_row(zh_frame, zh_frame.layered.cameras);
  check(cameras_row != nullptr, "zh cameras row probed");
  click_at135(zh_frame, ui, i18n::Language::ZhCn,
              (cameras_row->up_x0 + cameras_row->up_x1) * 0.5f,
              (cameras_row->up_y0 + cameras_row->up_y1) * 0.5f,
              width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(ly::layer_index134(zh_frame.layered.state,
                           zh_frame.layered.cameras) == 2,
        "zh injected up click reorders layer");
  click_at135(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.new_x0 + zh_frame.probe.new_x1) * 0.5f,
      (zh_frame.probe.new_y0 + zh_frame.probe.new_y1) * 0.5f,
      width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.layered.state.layers.size() == 5 &&
            zh_frame.probe.layers_drawn == 5,
        "zh injected new-layer click adds layer");
  // Re-select the locked layer and retry the
  // assign so the named refusal is standing in
  // the captured zh frame.
  terrain_row = probe_row(zh_frame, zh_frame.layered.terrain);
  click_at135(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->row_x0 + terrain_row->row_x1) * 0.5f,
              (terrain_row->row_y0 + terrain_row->row_y1) * 0.5f,
              width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  click_at135(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.assign_x0 + zh_frame.probe.assign_x1) *
          0.5f,
      (zh_frame.probe.assign_y0 + zh_frame.probe.assign_y1) *
          0.5f,
      width, height);
  render_frame135(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(contains(zh_frame.layered.state.status,
                 "LayerLockedRefused"),
        "zh refusal standing in captured frame");
  const std::vector<std::uint8_t> zh_image =
      capture("layers135_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf("EVIDENCE zh footer=%s status=%s\n",
              zh_frame.probe.footer.c_str(),
              zh_frame.layered.state.status.c_str());
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance135-20261227";
  test_flags_registration();
  test_ini_path();
  test_startup_four_states();
  test_host_file_flow();
  test_merge();
  test_gates();
  test_atlas();
  test_frames(dir);
  std::printf("editor135 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
