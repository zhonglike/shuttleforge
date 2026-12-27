// 134th cut B group: entity layers / visibility
// groups (editor_layers134.h, a section of the
// existing Hierarchy panel). Covers:
//   - model: default (ungrouped) layer always
//     present and undeletable / unrenamable,
//     entity belongs to exactly one layer,
//     unassigned entities fall to the default;
//   - layer add / rename / delete / reorder /
//     select with named transactional refusals
//     (duplicate, empty, overlong, control-char
//     and invalid-UTF-8 names, capacity, gone
//     layer, order edge, index out of range)
//     leaving the serialized state untouched;
//   - assignment: single + all-or-nothing batch
//     (empty, duplicate, invalid entity), delete
//     returns entities to the default layer,
//     prune of stale assignments;
//   - visibility / lock semantics combined with
//     entity hidden / locked flags: hidden
//     layer entities invisible + unselectable,
//     locked layer entities uneditable but
//     selectable, assign into / out of a locked
//     layer refused, rename / delete / reorder
//     of a locked layer refused, hide prunes
//     the standing selection, stale selection
//     prune;
//   - layer order: stable entity sort by layer
//     index, visible-only draw list;
//   - strict serialization: byte-exact round
//     trip and a malformed-input table (version
//     mismatch, carriage return, missing
//     trailing newline, count mismatch, extra /
//     reordered fields, non-canonical numbers,
//     escapes and entity hex, duplicate /
//     out-of-order assignments, assignment to
//     the default layer, unknown layer,
//     duplicate name, missing default, next-id
//     and selected-layer violations), each
//     refused by name with the output untouched;
//   - registration verdict: section of the
//     Hierarchy panel, not a new panel --
//     registry stays 68, i18n table 114, not
//     mounted in EditorApp yet;
//   - bilingual copy reuses merged-atlas glyphs
//     only, merge unchanged 359, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (mirrored
//     chrome around the real layers section and
//     real outline rows): injected hide click
//     drops the layer's entities from the
//     viewport list and prunes the selection,
//     injected lock + assign clicks refuse by
//     name, injected reorder and new-layer
//     clicks apply.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome around the real section, not a
// captured EditorApp frame, and the section is
// not mounted in EditorApp yet. Persistence to
// disk is not wired; serialize/parse is the
// text contract. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the
// editor core document sources and vendored
// ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor134.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance134-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_layers134.h"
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
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace ed = wf::editor;
using wf::editor::UiContext;

constexpr std::size_t kExpectedMerge134 = 359;

// ---- Fixture --------------------------------------
// Neutral scene: two terrain meshes, two props,
// a camera, a hidden mesh, a locked plain and
// one ungrouped marker.
struct Fixture134 {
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

Fixture134 make_fixture() {
  Fixture134 fixture;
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
struct Layered134 {
  ly::State134 state = ly::make_default_state134();
  ly::LayerId terrain = ly::kNoLayer134;
  ly::LayerId props = ly::kNoLayer134;
  ly::LayerId cameras = ly::kNoLayer134;
};

Layered134 make_layered(const Fixture134& fixture) {
  Layered134 layered;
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

const ly::EntityRef134* find_ref(
    const std::vector<ly::EntityRef134>& refs,
    ed::ObjectId id) {
  for (const ly::EntityRef134& ref : refs)
    if (ref.id == id) return &ref;
  return nullptr;
}

void test_flags_registration() {
  check(!ly::kRealWindowVerified &&
            !ly::kRealClickVerified &&
            !ly::kGpuUploadVerified &&
            !ly::kEditorAppMounted &&
            !ly::kRegisteredAsPanel &&
            ly::kEmbeddedInHierarchy &&
            ly::kAppPanelCount134 == 68 &&
            !ly::kA3Authorized && !ly::kBeyondUeClaimed,
        "honest flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_model_and_crud() {
  const Fixture134 fixture = make_fixture();
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(fixture.document);
  check(refs.size() == 8, "document snapshot size");
  check(refs[0].id == fixture.terrain_a &&
            refs[7].id == fixture.marker,
        "document snapshot traversal order");
  const ly::EntityRef134* hidden =
      find_ref(refs, fixture.hidden_one);
  const ly::EntityRef134* locked =
      find_ref(refs, fixture.locked_one);
  check(hidden != nullptr && hidden->hidden &&
            locked != nullptr && locked->locked,
        "document snapshot flags");

  ly::State134 state = ly::make_default_state134();
  check(ly::validate_state134(state).empty(),
        "default state valid");
  check(state.layers.size() == 1 &&
            state.layers[0].is_default() &&
            state.selected_layer ==
                ly::kDefaultLayerId134,
        "default layer present and selected");
  check(ly::entity_layer134(state, fixture.marker) ==
            ly::kDefaultLayerId134,
        "unassigned entity in default layer");
  check(ly::layer_entity_count134(
            state, ly::kDefaultLayerId134, refs) == 8,
        "default layer counts all ungrouped");

  // Add / rename / select, with refusals that
  // leave the serialized state untouched.
  ly::Op134 op = ly::add_layer134(&state, "  Terrain  ");
  check(op.ok() && op.index == 1 && op.layers == 2 &&
            state.selected_layer == op.id,
        "add layer trims, appends, selects");
  const ly::LayerId terrain = op.id;
  check(ly::find_layer134(state, terrain)->name ==
            "Terrain",
        "added layer name normalized");
  const std::string before = serialized(state);
  op = ly::add_layer134(&state, "Terrain");
  check(!op.ok() &&
            contains(op.error, "DuplicateNameRefused") &&
            serialized(state) == before,
        "duplicate layer name refused untouched");
  op = ly::add_layer134(&state, "   ");
  check(!op.ok() && contains(op.error, "NameEmptyRefused"),
        "empty layer name refused");
  op = ly::add_layer134(&state, std::string(65, 'x'));
  check(!op.ok() &&
            contains(op.error, "NameTooLongRefused"),
        "overlong layer name refused");
  op = ly::add_layer134(&state, "bad\nname");
  check(!op.ok() &&
            contains(op.error, "NameControlCharRefused"),
        "control-char layer name refused");
  std::string invalid_utf8 = "bad";
  invalid_utf8 += static_cast<char>(0xff);
  op = ly::add_layer134(&state, invalid_utf8);
  check(!op.ok() &&
            contains(op.error, "NameInvalidUtf8Refused"),
        "invalid utf8 layer name refused");
  op = ly::add_layer134(&state, "Default");
  check(!op.ok() &&
            contains(op.error, "DuplicateNameRefused"),
        "default name reserved by uniqueness");
  check(serialized(state) == before &&
            state.refusals == 6,
        "refusals counted, state untouched");

  op = ly::rename_layer134(&state, terrain, "Ground");
  check(op.ok() &&
            ly::find_layer134(state, terrain)->name ==
                "Ground",
        "rename layer");
  op = ly::rename_layer134(&state, terrain, "Ground");
  check(op.ok(), "rename to same name is a no-op ok");
  op = ly::rename_layer134(&state,
                           ly::kDefaultLayerId134, "Base");
  check(!op.ok() &&
            contains(op.error, "DefaultLayerRenameRefused"),
        "default layer rename refused");
  op = ly::rename_layer134(&state, 999, "Nope");
  check(!op.ok() && contains(op.error, "LayerGoneRefused"),
        "rename gone layer refused");
  op = ly::add_layer134(&state, "Props");
  check(op.ok(), "add second layer");
  const ly::LayerId props = op.id;
  op = ly::rename_layer134(&state, props, "Ground");
  check(!op.ok() &&
            contains(op.error, "DuplicateNameRefused"),
        "rename onto taken name refused");

  // Order: Default, Ground, Props -> move Props
  // to the front, then step it back down.
  check(ly::layer_index134(state, props) == 2,
        "layer order before move");
  op = ly::move_layer134(&state, props, 0);
  check(op.ok() && op.index == 0 &&
            state.layers[0].id == props,
        "move layer to front");
  op = ly::move_layer_by134(&state, props, 1);
  check(op.ok() && ly::layer_index134(state, props) == 1,
        "move layer down one");
  op = ly::move_layer_by134(&state, state.layers[0].id, -1);
  check(!op.ok() &&
            contains(op.error, "LayerOrderEdgeRefused"),
        "move past top edge refused");
  op = ly::move_layer_by134(&state, state.layers.back().id,
                            1);
  check(!op.ok() &&
            contains(op.error, "LayerOrderEdgeRefused"),
        "move past bottom edge refused");
  op = ly::move_layer134(&state, props, 3);
  check(!op.ok() &&
            contains(op.error, "LayerIndexOutOfRangeRefused"),
        "move index out of range refused");
  op = ly::move_layer_by134(&state, props, 0);
  check(!op.ok() &&
            contains(op.error, "LayerMoveDeltaRefused"),
        "zero move delta refused");
  op = ly::select_layer134(&state, terrain);
  check(op.ok() && state.selected_layer == terrain,
        "select layer");
  op = ly::select_layer134(&state, 999);
  check(!op.ok() && contains(op.error, "LayerGoneRefused") &&
            state.selected_layer == terrain,
        "select gone layer refused untouched");

  // Delete returns entities to the default.
  check(ly::assign_entity134(&state, fixture.prop_a, props)
            .ok(),
        "assign before delete");
  check(ly::select_layer134(&state, props).ok(),
        "select layer to delete");
  op = ly::delete_layer134(&state, props);
  check(op.ok() && op.affected == 1 &&
            ly::entity_layer134(state, fixture.prop_a) ==
                ly::kDefaultLayerId134 &&
            state.selected_layer ==
                ly::kDefaultLayerId134 &&
            ly::find_layer134(state, props) == nullptr,
        "delete layer ungroups its entities");
  op = ly::delete_layer134(&state, ly::kDefaultLayerId134);
  check(!op.ok() &&
            contains(op.error, "DefaultLayerDeleteRefused"),
        "default layer delete refused");
  op = ly::delete_layer134(&state, props);
  check(!op.ok() && contains(op.error, "LayerGoneRefused"),
        "delete gone layer refused");
  check(ly::add_layer134(nullptr, "X").error ==
            "Layers134:NullTarget:add_layer134",
        "null state named refusal");

  // Capacity: 64 layers including the default.
  ly::State134 full = ly::make_default_state134();
  for (std::size_t i = 1; i < ly::kCapacity134; ++i) {
    check(ly::add_layer134(
              &full, "L" + std::to_string(i))
              .ok(),
          "fill to capacity");
  }
  op = ly::add_layer134(&full, "OneTooMany");
  check(!op.ok() && contains(op.error, "CapacityRefused") &&
            full.layers.size() == ly::kCapacity134,
        "capacity refused untouched");
}

void test_assignment_uniqueness() {
  const Fixture134 fixture = make_fixture();
  Layered134 layered = make_layered(fixture);
  ly::State134& state = layered.state;
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(fixture.document);
  check(state.assignments.size() == 5,
        "five assignment entries");
  check(ly::layer_entity_count134(state, layered.terrain,
                                  refs) == 2 &&
            ly::layer_entity_count134(state, layered.props,
                                      refs) == 2 &&
            ly::layer_entity_count134(state, layered.cameras,
                                      refs) == 1 &&
            ly::layer_entity_count134(
                state, ly::kDefaultLayerId134, refs) == 3,
        "per-layer entity counts");

  // Reassignment moves the single entry.
  ly::Op134 op = ly::assign_entity134(
      &state, fixture.prop_a, layered.terrain);
  check(op.ok() && op.affected == 1 &&
            state.assignments.size() == 5 &&
            ly::entity_layer134(state, fixture.prop_a) ==
                layered.terrain,
        "reassign keeps exactly one layer");
  op = ly::assign_entity134(&state, fixture.prop_a,
                            layered.terrain);
  check(op.ok() && op.affected == 0,
        "assign to current layer is a no-op ok");
  op = ly::unassign_entity134(&state, fixture.prop_a);
  check(op.ok() && op.affected == 1 &&
            state.assignments.size() == 4 &&
            ly::entity_layer134(state, fixture.prop_a) ==
                ly::kDefaultLayerId134,
        "unassign returns to default, entry erased");

  // Batch refusals are all-or-nothing.
  const std::string before = serialized(state);
  std::vector<ed::ObjectId> batch;
  batch.push_back(fixture.prop_a);
  batch.push_back(fixture.prop_a);
  op = ly::assign_many134(&state, batch, layered.props);
  check(!op.ok() &&
            contains(op.error, "DuplicateEntityRefused") &&
            serialized(state) == before,
        "batch duplicate entity refused untouched");
  batch.clear();
  batch.push_back(ed::kInvalidObjectId);
  op = ly::assign_many134(&state, batch, layered.props);
  check(!op.ok() &&
            contains(op.error, "EntityIdInvalidRefused"),
        "batch invalid entity refused");
  batch.clear();
  op = ly::assign_many134(&state, batch, layered.props);
  check(!op.ok() &&
            contains(op.error, "EmptySelectionRefused"),
        "empty batch refused");
  batch.push_back(fixture.marker);
  op = ly::assign_many134(&state, batch, 999);
  check(!op.ok() && contains(op.error, "LayerGoneRefused") &&
            serialized(state) == before,
        "batch gone layer refused untouched");

  // Stale assignments prune against the host list.
  std::vector<ly::EntityRef134> shrunk = refs;
  shrunk.erase(
      std::remove_if(shrunk.begin(), shrunk.end(),
                     [&fixture](const ly::EntityRef134& ref) {
                       return ref.id == fixture.camera;
                     }),
      shrunk.end());
  op = ly::prune_assignments134(&state, shrunk);
  check(op.ok() && op.affected == 1 &&
            ly::entity_layer134(state, fixture.camera) ==
                ly::kDefaultLayerId134,
        "prune stale assignment");
  op = ly::prune_assignments134(&state, refs);
  check(op.ok() && op.affected == 0, "prune with none stale");
}

void test_visibility_and_lock() {
  const Fixture134 fixture = make_fixture();
  Layered134 layered = make_layered(fixture);
  ly::State134& state = layered.state;
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(fixture.document);
  const ly::EntityRef134& prop_a =
      *find_ref(refs, fixture.prop_a);
  const ly::EntityRef134& terrain_a =
      *find_ref(refs, fixture.terrain_a);
  const ly::EntityRef134& hidden_one =
      *find_ref(refs, fixture.hidden_one);
  const ly::EntityRef134& locked_one =
      *find_ref(refs, fixture.locked_one);
  const ly::EntityRef134& marker =
      *find_ref(refs, fixture.marker);

  check(ly::effective_visible134(state, prop_a) &&
            ly::selectable134(state, prop_a) &&
            ly::editable134(state, prop_a),
        "visible layer entity fully usable");
  check(!ly::effective_visible134(state, hidden_one) &&
            contains(ly::select_guard134(state, hidden_one),
                     "EntityHiddenNotSelectableRefused") &&
            ly::editable134(state, hidden_one),
        "own-hidden entity invisible unselectable");
  check(ly::selectable134(state, locked_one) &&
            contains(ly::edit_guard134(state, locked_one),
                     "EntityLockedNotEditableRefused"),
        "own-locked entity selectable uneditable");

  // Hide Props: entities invisible + unselectable,
  // standing selection pruned in the transaction.
  std::set<ed::ObjectId> selection;
  selection.insert(fixture.prop_a);
  selection.insert(fixture.marker);
  ly::Op134 op = ly::set_layer_visible134(
      &state, layered.props, false, &selection);
  check(op.ok() && op.affected == 1 &&
            selection.size() == 1 &&
            selection.count(fixture.marker) == 1,
        "hide layer prunes its selected entities");
  check(!ly::effective_visible134(state, prop_a) &&
            contains(ly::select_guard134(state, prop_a),
                     "HiddenLayerNotSelectableRefused") &&
            ly::editable134(state, prop_a),
        "hidden layer entity invisible unselectable");
  // Organizing into a hidden layer is allowed.
  op = ly::assign_entity134(&state, fixture.marker,
                            layered.props);
  check(op.ok() &&
            !ly::selectable134(state, marker),
        "assign into hidden layer allowed, unselectable");
  check(ly::unassign_entity134(&state, fixture.marker).ok(),
        "assign back out of hidden layer");
  op = ly::set_layer_visible134(&state, layered.props, true);
  check(op.ok() && ly::selectable134(state, prop_a),
        "show layer restores selectability");
  op = ly::set_layer_visible134(&state, 999, true);
  check(!op.ok() && contains(op.error, "LayerGoneRefused"),
        "hide gone layer refused");

  // Lock Terrain: content edits refuse, flags
  // still toggle, entities selectable not editable.
  check(ly::set_layer_locked134(&state, layered.terrain,
                                true)
            .ok(),
        "lock layer");
  check(ly::selectable134(state, terrain_a) &&
            contains(ly::edit_guard134(state, terrain_a),
                     "LockedLayerNotEditableRefused"),
        "locked layer entity selectable uneditable");
  const std::string before = serialized(state);
  op = ly::assign_entity134(&state, fixture.marker,
                            layered.terrain);
  check(!op.ok() &&
            contains(op.error, "LayerLockedRefused") &&
            contains(op.error, "assign_in"),
        "assign into locked layer refused");
  op = ly::assign_entity134(&state, fixture.terrain_a,
                            layered.props);
  check(!op.ok() &&
            contains(op.error, "LayerLockedRefused") &&
            contains(op.error, "assign_out"),
        "assign out of locked layer refused");
  std::vector<ed::ObjectId> batch;
  batch.push_back(fixture.marker);
  batch.push_back(fixture.terrain_a);
  op = ly::assign_many134(&state, batch, layered.props);
  check(!op.ok() && serialized(state) == before &&
            ly::entity_layer134(state, fixture.marker) ==
                ly::kDefaultLayerId134,
        "locked batch member refuses whole batch");
  op = ly::assign_entity134(&state, fixture.terrain_a,
                            layered.terrain);
  check(op.ok() && op.affected == 0,
        "assign locked entity to its own layer no-op");
  op = ly::rename_layer134(&state, layered.terrain, "Soil");
  check(!op.ok() &&
            contains(op.error, "LayerLockedRefused"),
        "rename locked layer refused");
  op = ly::delete_layer134(&state, layered.terrain);
  check(!op.ok() &&
            contains(op.error, "LayerLockedRefused"),
        "delete locked layer refused");
  op = ly::move_layer_by134(&state, layered.terrain, 1);
  check(!op.ok() &&
            contains(op.error, "LayerLockedRefused"),
        "reorder locked layer refused");
  check(serialized(state) == before,
        "locked refusals leave state untouched");
  op = ly::move_layer_by134(&state, layered.props, -1);
  check(op.ok(), "reordering around a locked layer allowed");
  check(ly::set_layer_visible134(&state, layered.terrain,
                                 false)
            .ok() &&
            ly::set_layer_visible134(&state, layered.terrain,
                                     true)
                .ok(),
        "visibility toggle on locked layer allowed");
  check(ly::set_layer_locked134(&state, layered.terrain,
                                false)
            .ok() &&
            ly::editable134(state, terrain_a),
        "unlock restores editability");

  // Selection prune: stale + unselectable entries.
  check(ly::set_layer_visible134(&state, layered.cameras,
                                 false)
            .ok(),
        "hide cameras for prune");
  std::set<ed::ObjectId> standing;
  standing.insert(fixture.camera);
  standing.insert(fixture.marker);
  standing.insert(ed::ObjectId{7, 7});
  const std::size_t removed =
      ly::prune_selection134(state, refs, &standing);
  check(removed == 2 && standing.size() == 1 &&
            standing.count(fixture.marker) == 1,
        "prune selection stale and hidden-layer entries");
  check(ly::prune_selection134(state, refs, nullptr) == 0,
        "prune selection null is zero");
}

void test_order_queries() {
  const Fixture134 fixture = make_fixture();
  Layered134 layered = make_layered(fixture);
  ly::State134& state = layered.state;
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(fixture.document);
  // Order Default, Terrain, Props, Cameras.
  const std::vector<ly::EntityRef134> sorted =
      ly::sorted_entities134(state, refs);
  check(sorted.size() == 8 &&
            sorted[0].id == fixture.hidden_one &&
            sorted[1].id == fixture.locked_one &&
            sorted[2].id == fixture.marker &&
            sorted[3].id == fixture.terrain_a &&
            sorted[4].id == fixture.terrain_b &&
            sorted[5].id == fixture.prop_a &&
            sorted[6].id == fixture.prop_b &&
            sorted[7].id == fixture.camera,
        "stable sort by layer order");
  std::vector<ly::EntityRef134> visible =
      ly::visible_entities134(state, refs);
  check(visible.size() == 7,
        "visible list drops own-hidden entity");
  check(ly::set_layer_visible134(&state, layered.props,
                                 false)
            .ok(),
        "hide props for visible list");
  visible = ly::visible_entities134(state, refs);
  check(visible.size() == 5 &&
            find_ref(visible, fixture.prop_a) == nullptr &&
            find_ref(visible, fixture.camera) != nullptr,
        "visible list drops hidden layer entities");
  check(ly::move_layer134(&state, layered.cameras, 0).ok(),
        "move cameras first");
  const std::vector<ly::EntityRef134> resorted =
      ly::sorted_entities134(state, refs);
  check(resorted[0].id == fixture.camera,
        "layer reorder changes entity sort");
  const std::string described = ly::describe134(state, refs);
  check(contains(described, "layers=4") &&
            contains(described, "registry=68") &&
            contains(described, "mounted=0") &&
            contains(described, "real_window=NOT_VERIFIED"),
        "describe line honest");
}

void test_serialization() {
  const Fixture134 fixture = make_fixture();
  Layered134 layered = make_layered(fixture);
  ly::State134& state = layered.state;
  check(ly::set_layer_visible134(&state, layered.props,
                                 false)
            .ok(),
        "serialize fixture hide");
  check(ly::set_layer_locked134(&state, layered.terrain,
                                true)
            .ok(),
        "serialize fixture lock");
  check(ly::select_layer134(&state, layered.props).ok(),
        "serialize fixture select");
  // A name needing escapes round-trips too.
  ly::Op134 op = ly::add_layer134(&state, "Water FX #2");
  check(op.ok(), "serialize fixture escaped name layer");
  const std::string text = serialized(state);
  check(contains(text, "shuttleforge-layers134 v1 layers=5"),
        "serialize header");
  check(contains(text, "name=Water%20FX%20%232"),
        "serialize escapes name");
  ly::State134 parsed;
  check(ly::parse134(text, &parsed).empty(),
        "parse round trip ok");
  check(parsed.layers == state.layers &&
            parsed.assignments == state.assignments &&
            parsed.next_id == state.next_id &&
            parsed.selected_layer == state.selected_layer,
        "round trip state equal");
  std::string again;
  check(ly::serialize134(parsed, &again).empty() &&
            again == text,
        "round trip byte exact");

  // Default-only state and selected=none form.
  ly::State134 bare = ly::make_default_state134();
  bare.selected_layer = ly::kNoLayer134;
  const std::string bare_text = serialized(bare);
  check(contains(bare_text, "selected=-"),
        "serialize selected none");
  check(ly::parse134(bare_text, &parsed).empty() &&
            parsed.selected_layer == ly::kNoLayer134,
        "parse selected none");

  // Malformed table: each refuses by name and
  // leaves the output state untouched.
  const std::string good = text;
  const auto replace_once = [](std::string base,
                               const char* from,
                               const char* to) {
    const std::size_t at = base.find(from);
    check(at != std::string::npos, "malformed fixture anchor");
    if (at != std::string::npos)
      base.replace(at, std::strlen(from), to);
    return base;
  };
  struct BadCase {
    std::string text;
    const char* needle;
    const char* what;
  };
  std::vector<BadCase> bad;
  bad.push_back(BadCase{
      replace_once(good, "v1 layers=", "v2 layers="),
      "LayersIniVersionMismatch", "version mismatch named"});
  bad.push_back(BadCase{good.substr(0, good.size() - 1),
                        "trailing_newline",
                        "missing trailing newline refused"});
  bad.push_back(BadCase{replace_once(good, "layers=5",
                                     "layers=4"),
                        "count_mismatch",
                        "layer count mismatch refused"});
  bad.push_back(BadCase{replace_once(good, "assignments=5",
                                     "assignments=6"),
                        "count_mismatch",
                        "assignment count mismatch refused"});
  bad.push_back(BadCase{
      replace_once(good, "visible=1 locked=0",
                   "visible=1 locked=0 extra=1"),
      "layer_fields", "extra layer field refused"});
  bad.push_back(BadCase{
      replace_once(good, "name=Terrain visible=1",
                   "visible=1 name=Terrain"),
      "layer_line", "reordered layer fields refused"});
  bad.push_back(BadCase{replace_once(good, "layers=5",
                                     "layers=05"),
                        "header",
                        "leading-zero number refused"});
  bad.push_back(BadCase{replace_once(good, "visible=0",
                                     "visible=2"),
                        "layer_line", "visible=2 refused"});
  bad.push_back(BadCase{
      replace_once(good, "name=Water%20FX%20%232",
                   "name=Water%2fFX"),
      "layer_line", "non-canonical escape refused"});
  bad.push_back(BadCase{replace_once(good, "name=Props",
                                     "name=Terrain"),
                        "DuplicateNameRefused",
                        "duplicate name in file refused"});
  bad.push_back(BadCase{
      replace_once(replace_once(good, "next=6", "next=10"),
                   "id=1 name=Default", "id=9 name=Default"),
                        "DefaultLayerMissingRefused",
                        "missing default layer refused"});
  bad.push_back(BadCase{replace_once(good, "next=6", "next=3"),
                        "NextIdRefused",
                        "next id not past layers refused"});
  bad.push_back(BadCase{
      replace_once(good, "selected=5", "selected=99"),
      "SelectedLayerGoneRefused",
      "selected gone layer refused"});
  bad.push_back(BadCase{
      replace_once(good, "layer=2\n", "layer=1\n"),
      "AssignmentNotCanonicalRefused",
      "assignment to default in file refused"});
  bad.push_back(BadCase{
      replace_once(good, "layer=2\n", "layer=77\n"),
      "AssignmentLayerGoneRefused",
      "assignment to unknown layer refused"});
  std::string crlf = good;
  crlf.insert(crlf.find('\n'), "\r");
  bad.push_back(BadCase{crlf, "carriage_return",
                        "carriage return refused"});
  bad.push_back(BadCase{"", "trailing_newline",
                        "empty text refused"});
  bad.push_back(BadCase{"hello\n", "header",
                        "foreign header refused"});

  // Assignment order / duplicate / hex cases are
  // built from the real assignment lines.
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < good.size()) {
    const std::size_t newline = good.find('\n', begin);
    lines.push_back(good.substr(begin, newline - begin));
    begin = newline + 1;
  }
  const auto join = [](const std::vector<std::string>& parts) {
    std::string out;
    for (const std::string& part : parts) out += part + "\n";
    return out;
  };
  check(lines.size() == 11, "serialized line count");
  std::vector<std::string> swapped = lines;
  std::swap(swapped[6], swapped[7]);
  bad.push_back(BadCase{join(swapped), "assign_order",
                        "out-of-order assignments refused"});
  std::vector<std::string> duplicated = lines;
  duplicated[7] = duplicated[6];
  bad.push_back(BadCase{join(duplicated), "assign_order",
                        "duplicate assignment refused"});
  std::vector<std::string> upper = lines;
  const std::size_t hex_at = upper[6].find("entity=") + 7;
  upper[6][hex_at] = 'A';
  if (good.find(upper[6]) != std::string::npos)
    upper[6][hex_at] = 'B';
  bad.push_back(BadCase{join(upper), "assign_line",
                        "non-canonical entity hex refused"});

  for (const BadCase& entry : bad) {
    ly::State134 sentinel = ly::make_default_state134();
    check(ly::add_layer134(&sentinel, "Sentinel").ok(),
          "sentinel state");
    const std::string sentinel_text = serialized(sentinel);
    const std::string error =
        ly::parse134(entry.text, &sentinel);
    check(!error.empty() && contains(error, entry.needle),
          entry.what);
    check(serialized(sentinel) == sentinel_text,
          "refused parse leaves output untouched");
  }
  check(ly::parse134(good, nullptr) ==
            "Layers134:NullTarget:parse134",
        "parse null output named");
  std::string untouched = "keep";
  ly::State134 invalid_state;
  check(!ly::serialize134(invalid_state, &untouched)
             .empty() &&
            untouched == "keep",
        "serialize invalid state refused untouched");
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
        "every drawn layers134 zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge134,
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
  check(glyphs, "layers134 zh glyphs resolve");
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
// entities visibly drop out of it.
struct Frame134 {
  Fixture134 fixture = make_fixture();
  Layered134 layered = make_layered(fixture);
  std::set<ed::ObjectId> selection;
  ly::Probe134 probe;
};

void render_frame134(Frame134& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  const ly::Copy134 copy = ly::copy134(language);
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(frame.fixture.document);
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
        if (ly::selectable134(frame.layered.state, ref)) {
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
      ImGui::Text("selectable: %s editable: %s",
                  ly::selectable134(frame.layered.state, *ref)
                      ? "yes"
                      : "no",
                  ly::editable134(frame.layered.state, *ref)
                      ? "yes"
                      : "no");
    }
    ImGui::Separator();
    ImGui::TextWrapped("%s",
                       ly::describe134(frame.layered.state,
                                       refs)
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

void click_at134(Frame134& frame, UiContext& ui,
                 i18n::Language language, float x, float y,
                 int width, int height) {
  render_frame134(frame, ui, language, {mouse_move(x, y)},
                  width, height);
  render_frame134(
      frame, ui, language,
      {mouse_move(x, y), mouse_button(true, x, y)}, width,
      height);
  render_frame134(
      frame, ui, language,
      {mouse_move(x, y), mouse_button(false, x, y)}, width,
      height);
}

const ly::RowProbe134* probe_row(const Frame134& frame,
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
  // hidden through its real checkbox.
  Frame134 frame;
  frame.selection.insert(frame.fixture.prop_a);
  render_frame134(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn && frame.probe.layers_drawn == 4,
        "en layers section drawn");
  const std::vector<std::uint8_t> en_image =
      capture("layers134_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              frame.probe.footer.c_str());
  const ly::RowProbe134* props_row =
      probe_row(frame, frame.layered.props);
  check(props_row != nullptr, "en props row probed");
  click_at134(frame, ui, i18n::Language::En,
              (props_row->visible_x0 + props_row->visible_x1) *
                  0.5f,
              (props_row->visible_y0 + props_row->visible_y1) *
                  0.5f,
              width, height);
  render_frame134(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(!ly::layer_visible134(frame.layered.state,
                              frame.layered.props) &&
            frame.selection.empty(),
        "injected hide click hides layer, prunes selection");
  const std::vector<ly::EntityRef134> refs =
      ly::entities_from_document134(frame.fixture.document);
  check(ly::visible_entities134(frame.layered.state, refs)
                .size() == 5,
        "hidden layer entities leave viewport list");
  const std::vector<std::uint8_t> after_image =
      capture("layers134_en_after.png");
  check(after_image != en_image,
        "after-hide frame differs from initial");

  // ZH: layer names from merged glyphs, marker
  // selected; lock the terrain layer through its
  // real checkbox, select it, then the assign
  // button refuses by name; reorder + new layer
  // clicks apply.
  Frame134 zh_frame;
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
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.probe.drawn &&
            zh_frame.probe.layers_drawn == 4 &&
            zh_frame.probe.title == "对象分组",
        "zh layers section drawn");
  const ly::RowProbe134* terrain_row =
      probe_row(zh_frame, zh_frame.layered.terrain);
  check(terrain_row != nullptr, "zh terrain row probed");
  click_at134(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->locked_x0 + terrain_row->locked_x1) *
                  0.5f,
              (terrain_row->locked_y0 + terrain_row->locked_y1) *
                  0.5f,
              width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(ly::layer_locked134(zh_frame.layered.state,
                            zh_frame.layered.terrain),
        "zh injected lock click locks layer");
  terrain_row = probe_row(zh_frame, zh_frame.layered.terrain);
  click_at134(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->row_x0 + terrain_row->row_x1) * 0.5f,
              (terrain_row->row_y0 + terrain_row->row_y1) * 0.5f,
              width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.layered.state.selected_layer ==
            zh_frame.layered.terrain,
        "zh injected row click selects layer");
  click_at134(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.assign_x0 + zh_frame.probe.assign_x1) *
          0.5f,
      (zh_frame.probe.assign_y0 + zh_frame.probe.assign_y1) *
          0.5f,
      width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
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
  click_at134(zh_frame, ui, i18n::Language::ZhCn,
              (cameras_row->up_x0 + cameras_row->up_x1) * 0.5f,
              (cameras_row->up_y0 + cameras_row->up_y1) * 0.5f,
              width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(ly::layer_index134(zh_frame.layered.state,
                           zh_frame.layered.cameras) == 2,
        "zh injected up click reorders layer");
  click_at134(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.new_x0 + zh_frame.probe.new_x1) * 0.5f,
      (zh_frame.probe.new_y0 + zh_frame.probe.new_y1) * 0.5f,
      width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.layered.state.layers.size() == 5 &&
            zh_frame.probe.layers_drawn == 5,
        "zh injected new-layer click adds layer");
  // Re-select the locked layer and retry the
  // assign so the named refusal is standing in
  // the captured zh frame.
  terrain_row = probe_row(zh_frame, zh_frame.layered.terrain);
  click_at134(zh_frame, ui, i18n::Language::ZhCn,
              (terrain_row->row_x0 + terrain_row->row_x1) * 0.5f,
              (terrain_row->row_y0 + terrain_row->row_y1) * 0.5f,
              width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  click_at134(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.probe.assign_x0 + zh_frame.probe.assign_x1) *
          0.5f,
      (zh_frame.probe.assign_y0 + zh_frame.probe.assign_y1) *
          0.5f,
      width, height);
  render_frame134(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(contains(zh_frame.layered.state.status,
                 "LayerLockedRefused"),
        "zh refusal standing in captured frame");
  const std::vector<std::uint8_t> zh_image =
      capture("layers134_zh.png");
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
               : "docs/reports/m8-m11-advance134-20261227";
  test_flags_registration();
  test_model_and_crud();
  test_assignment_uniqueness();
  test_visibility_and_lock();
  test_order_queries();
  test_serialization();
  test_atlas();
  test_frames(dir);
  std::printf("editor134 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
