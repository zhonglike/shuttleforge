// One-hundred-forty-seventh cut B group: physics
// collision matrix visualisation data layer
// (editor_collision147.h), mounted as a section
// of the existing Physics panel (panels78
// draw_physics over physics60) below the
// rigid-body editor. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - named layer table (cap 32, default layer 0
//     always present, removal refused), symmetric
//     layer-by-layer matrix (one-way edit and
//     asymmetric matrix refused by name), layer
//     rows (mask, entity / rigid-body counts,
//     unused / isolated named), entity /
//     rigid-body assignment rows (assigned /
//     orphan / unassigned named, withheld counts
//     never faked), collides(a, b) and entity-pair
//     queries with missing / orphan / unassigned
//     withheld by name, summary pairs/density;
//   - transactional edits (add / remove / rename
//     layer, set / toggle pair, set layer mask,
//     all pairs, add / remove / assign / unassign
//     entity, set kind, demo, clear) with named
//     refusals byte-identical;
//   - strict serialization round-trip and named
//     malformed-text refusals;
//   - headless Physics panel frames (the real
//     draw_physics with the collision section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: physics solve / simulation
// NOT_DONE, scene import NOT_DONE, persistence
// NOT_DONE; real window / real click / GPU
// NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only). A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor147.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance147-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_collision147.h"
#include "weftforge/editor/editor_panels78.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_theme108.h"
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
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}

namespace col = wf::editor::collision147;
namespace phy60 = wf::editor::physics60;
namespace p78 = wf::editor::panels78;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

const col::LayerRow147* layer_row_of(
    const std::vector<col::LayerRow147>& rows, int index) {
  for (const col::LayerRow147& row : rows)
    if (row.index == index) return &row;
  return nullptr;
}

const col::EntityRow147* entity_row_of(
    const std::vector<col::EntityRow147>& rows,
    const char* id) {
  for (const col::EntityRow147& row : rows)
    if (row.id == id) return &row;
  return nullptr;
}

void refused_edit(col::State147& state,
                  const std::string& error,
                  const char* needle, const char* what,
                  const std::string& before) {
  check(contains(error, needle), what);
  check(col::serialize147(state) == before,
        "refusal leaves state byte-identical");
}

void test_verdict_and_demo() {
  check(!col::kRealWindowVerified &&
            !col::kRealClickVerified && !col::kGpuVerified &&
            !col::kRegisteredAsPanel &&
            col::kEmbeddedInPhysicsPanel &&
            col::kEditorAppMounted &&
            !col::kPhysicsSolveDone &&
            !col::kSceneImportDone &&
            !col::kPersistenceDone &&
            col::kAuthoredMatrixOnly &&
            col::kAppPanelCount147 == 68 &&
            !col::kA3Authorized && !col::kBeyondUeClaimed &&
            col::kMaxLayers147 == 32 &&
            col::kDefaultLayerIndex147 == 0,
        "147 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(col::claim_physics_solve147(),
                 "PhysicsSolveNotDone"),
        "physics solve claim refused by name");
  check(contains(col::claim_scene_import147(),
                 "SceneImportNotDone"),
        "scene import claim refused by name");
  check(contains(col::claim_persistence147(),
                 "PersistenceNotDone"),
        "persistence claim refused by name");
  check(contains(col::claim_real_gpu147(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");
  col::EntityKind147 kind = col::EntityKind147::Entity;
  check(col::entity_kind_from_name147("rigid_body",
                                      &kind) &&
            kind == col::EntityKind147::RigidBody &&
            !col::entity_kind_from_name147("ghost", &kind),
        "entity kind names strict");

  // Default state: only the default layer,
  // self-colliding, no entities invented.
  col::State147 fresh = col::make_default_state147();
  check(col::validate_state147(fresh).empty() &&
            fresh.layers.size() == 1 &&
            fresh.entities.empty() &&
            col::layer_mask147(fresh, 0) == 1 &&
            col::layer_mask147(fresh, 7) == -1,
        "default state is default layer only");
  const col::Summary147 fresh_summary =
      col::summary147(fresh);
  check(fresh_summary.pairs_on == 1 &&
            fresh_summary.pairs_total == 1 &&
            near(fresh_summary.density, 1.0) &&
            fresh_summary.status == "ok" &&
            fresh_summary.unused_layer_count == 1,
        "default summary one pair on");

  col::State147 state;
  check(col::load_demo147(&state).empty(), "load demo");
  check(col::validate_state147(state).empty(),
        "demo validates (orphan row representable)");
  check(state.layers.size() == 6 &&
            state.entities.size() == 7,
        "demo 6 layers 7 entities");
  const std::vector<col::LayerRow147> layers =
      col::layer_rows147(state);
  const std::vector<col::EntityRow147> entities =
      col::entity_rows147(state);
  check(layers.size() == 6 && entities.size() == 7,
        "demo row counts");
  const col::LayerRow147* fallback =
      layer_row_of(layers, 0);
  check(fallback != nullptr && fallback->is_default &&
            fallback->name == "default" &&
            fallback->mask == 0xfu &&
            fallback->self_collides &&
            fallback->entity_count == 1 &&
            fallback->rigid_body_count == 1 &&
            fallback->collides_with_names.size() == 4 &&
            fallback->status == "ok",
        "default layer row mask counts");
  const col::LayerRow147* player = layer_row_of(layers, 1);
  check(player != nullptr && player->mask == 0x15u &&
            !player->self_collides &&
            player->entity_count == 1 &&
            player->rigid_body_count == 0,
        "player layer row no self-collision");
  const col::LayerRow147* ghost = layer_row_of(layers, 5);
  check(ghost != nullptr && ghost->isolated &&
            ghost->unused && ghost->mask == 0 &&
            contains(ghost->status, "IsolatedLayer") &&
            contains(ghost->status, "LayerUnused"),
        "ghost isolated and unused named");
  const col::LayerRow147* zone = layer_row_of(layers, 4);
  check(zone != nullptr && zone->mask == 0x2u &&
            !zone->isolated && !zone->unused &&
            zone->status == "ok",
        "trigger zone row collides with player only");

  const col::EntityRow147* hero =
      entity_row_of(entities, "hero");
  check(hero != nullptr && hero->assigned &&
            hero->layer_name == "player" &&
            hero->collides_with_layers.size() == 3 &&
            hero->collides_with_entity_count == 3 &&
            hero->status == "ok",
        "hero row hits crate slime zone");
  const col::EntityRow147* crate =
      entity_row_of(entities, "crate");
  check(crate != nullptr &&
            crate->kind == "rigid_body" &&
            crate->layer_name == "default" &&
            crate->collides_with_entity_count == 3,
        "crate rigid body row");
  const col::EntityRow147* arrow =
      entity_row_of(entities, "arrow");
  check(arrow != nullptr &&
            arrow->collides_with_entity_count == 2,
        "arrow hits crate and slime");
  const col::EntityRow147* stray =
      entity_row_of(entities, "stray");
  check(stray != nullptr && stray->unassigned &&
            !stray->assigned && !stray->orphan &&
            stray->collides_with_entity_count == -1 &&
            contains(stray->status, "UnassignedEntity"),
        "stray unassigned withheld named");
  const col::EntityRow147* old_prop =
      entity_row_of(entities, "old_prop");
  check(old_prop != nullptr && old_prop->orphan &&
            old_prop->layer_index == 6 &&
            old_prop->collides_with_entity_count == -1 &&
            contains(old_prop->status, "OrphanEntity"),
        "old_prop orphan withheld named");

  const col::Summary147 summary = col::summary147(state);
  check(summary.layer_count == 6 &&
            summary.entity_count == 7 &&
            summary.rigid_body_count == 3 &&
            summary.assigned_count == 5 &&
            summary.orphan_count == 1 &&
            summary.unassigned_count == 1 &&
            summary.isolated_layer_count == 1 &&
            summary.unused_layer_count == 1 &&
            summary.pairs_on == 8 &&
            summary.pairs_total == 21 &&
            near(summary.density, 8.0 / 21.0) &&
            contains(summary.status, "OrphanEntities") &&
            contains(summary.status,
                     "UnassignedEntities") &&
            contains(summary.status, "IsolatedLayer"),
        "demo summary pairs density issues named");

  // collides(a, b) matrix queries.
  const col::Query147 pe = col::collides147(state, 1, 2);
  const col::Query147 ep = col::collides147(state, 2, 1);
  check(pe.known && pe.collides && ep.known &&
            ep.collides,
        "collides player/enemy symmetric true");
  const col::Query147 pp = col::collides147(state, 1, 1);
  check(pp.known && !pp.collides &&
            pp.status == "no_collision",
        "collides player/player false");
  const col::Query147 ghost_q =
      col::collides147(state, 5, 0);
  check(ghost_q.known && !ghost_q.collides,
        "collides ghost/default false");
  const col::Query147 missing =
      col::collides147(state, 1, 9);
  check(!missing.known &&
            contains(missing.status, "LayerMissing"),
        "collides missing layer withheld named");
  const col::Query147 hero_slime =
      col::collides_entities147(state, "hero", "slime");
  check(hero_slime.known && hero_slime.collides,
        "entity query hero/slime collides");
  const col::Query147 hero_arrow =
      col::collides_entities147(state, "hero", "arrow");
  check(hero_arrow.known && !hero_arrow.collides,
        "entity query hero/arrow no collision");
  const col::Query147 stray_q =
      col::collides_entities147(state, "stray", "hero");
  check(!stray_q.known &&
            contains(stray_q.status, "UnassignedEntity"),
        "entity query unassigned withheld");
  const col::Query147 orphan_q =
      col::collides_entities147(state, "old_prop", "hero");
  check(!orphan_q.known &&
            contains(orphan_q.status, "OrphanEntity"),
        "entity query orphan withheld");
  const col::Query147 nobody_q =
      col::collides_entities147(state, "nobody", "hero");
  check(!nobody_q.known &&
            contains(nobody_q.status, "EntityMissing"),
        "entity query missing withheld");

  const std::string footer = col::describe147(state);
  check(contains(footer, "registry=68") &&
            contains(footer, "physics_solve=NOT_DONE") &&
            contains(footer,
                     "authored_matrix_only=true") &&
            contains(footer, "real_window=NOT_VERIFIED") &&
            contains(footer, "pairs_on=8/21"),
        "describe footer caliber");
}

void test_edits_and_refusals() {
  col::State147 state;
  check(col::load_demo147(&state).empty(), "edits demo");

  // Symmetric pair edit moves both masks.
  check(col::set_pair147(&state, 1, 3, true).empty(),
        "set pair player/projectile on");
  check(col::collides147(state, 1, 3).collides &&
            col::collides147(state, 3, 1).collides &&
            col::summary147(state).pairs_on == 9,
        "pair edit symmetric both masks");
  check(col::toggle_pair147(&state, 3, 1).empty() &&
            !col::collides147(state, 1, 3).collides,
        "toggle pair off from either side");
  std::string before = col::serialize147(state);
  refused_edit(state,
               col::set_pair_one_way147(&state, 1, 2, false),
               "OneWayMatrixRefused",
               "one-way matrix edit refused by name",
               before);
  refused_edit(state, col::set_pair147(&state, 1, 9, true),
               "LayerMissing", "set pair missing layer",
               before);
  refused_edit(state, col::toggle_pair147(&state, 9, 9),
               "LayerMissing", "toggle missing layer",
               before);
  refused_edit(state, col::set_pair147(nullptr, 1, 2, true),
               "NullTarget", "set pair null", before);

  // Add layer: collides with itself and default.
  check(col::add_layer147(&state, 6, "water").empty(),
        "add layer water at orphan index 6");
  check(col::collides147(state, 6, 6).collides &&
            col::collides147(state, 6, 0).collides &&
            col::collides147(state, 0, 6).collides &&
            !col::collides147(state, 6, 1).collides,
        "new layer self plus default only");
  const std::vector<col::EntityRow147> healed =
      col::entity_rows147(state);
  const col::EntityRow147* old_prop =
      entity_row_of(healed, "old_prop");
  check(old_prop != nullptr && old_prop->assigned &&
            old_prop->layer_name == "water" &&
            col::summary147(state).orphan_count == 0,
        "re-adding layer 6 heals the orphan row");
  before = col::serialize147(state);
  refused_edit(state, col::add_layer147(&state, 6, "magma"),
               "DuplicateLayerIndex", "duplicate index",
               before);
  refused_edit(state, col::add_layer147(&state, 7, "water"),
               "DuplicateLayerName", "duplicate name",
               before);
  refused_edit(state, col::add_layer147(&state, 32, "magma"),
               "LayerIndexOutOfRange", "index past cap",
               before);
  refused_edit(state, col::add_layer147(&state, -1, "magma"),
               "LayerIndexOutOfRange", "negative index",
               before);
  refused_edit(state,
               col::add_layer147(&state, 7, "bad name!"),
               "LayerNameInvalid", "invalid layer name",
               before);
  check(col::add_layer_next147(&state, "magma").empty() &&
            col::find_layer_by_name147(state, "magma") !=
                nullptr &&
            col::find_layer_by_name147(state, "magma")
                    ->index == 7,
        "add layer next free index");

  // Rename, with clash refused.
  check(col::rename_layer147(&state, 7, "magma").empty() &&
            col::find_layer_by_name147(state, "magma") !=
                nullptr,
        "rename layer");
  before = col::serialize147(state);
  refused_edit(state,
               col::rename_layer147(&state, 7, "water"),
               "DuplicateLayerName", "rename clash", before);
  refused_edit(state,
               col::rename_layer147(&state, 9, "steam"),
               "LayerMissing", "rename missing", before);

  // Set layer mask rewrites the column to match.
  check(col::set_layer_mask147(&state, 5, 0x3u).empty(),
        "set ghost mask default+player");
  check(col::collides147(state, 5, 0).collides &&
            col::collides147(state, 0, 5).collides &&
            col::collides147(state, 5, 1).collides &&
            col::collides147(state, 1, 5).collides &&
            !col::collides147(state, 5, 5).collides &&
            col::summary147(state).isolated_layer_count ==
                0,
        "mask edit symmetric column rewritten");
  before = col::serialize147(state);
  refused_edit(state,
               col::set_layer_mask147(&state, 5, 1u << 9),
               "MaskReferencesMissingLayer",
               "mask bit for missing layer", before);
  refused_edit(state,
               col::set_layer_mask147(&state, 9, 0x1u),
               "LayerMissing", "mask for missing layer",
               before);

  // Remove layer: default refused; removing enemy
  // orphans slime and clears the column.
  refused_edit(state, col::remove_layer147(&state, 0),
               "DefaultLayerRemovalRefused",
               "default layer removal refused", before);
  refused_edit(state, col::remove_layer147(&state, 9),
               "LayerMissing", "remove missing layer",
               before);
  check(col::remove_layer147(&state, 2).empty(),
        "remove enemy layer");
  const std::vector<col::EntityRow147> orphaned =
      col::entity_rows147(state);
  const col::EntityRow147* slime =
      entity_row_of(orphaned, "slime");
  check(slime != nullptr && slime->orphan &&
            contains(slime->status, "OrphanEntity") &&
            col::layer_mask147(state, 1) >= 0 &&
            (col::layer_mask147(state, 1) & (1 << 2)) == 0,
        "removed layer orphans slime clears column");
  check(col::validate_state147(state).empty(),
        "state validates with orphan row");

  // Entity edits.
  check(col::assign_entity147(&state, "slime", 0).empty() &&
            col::assign_entity147(&state, "stray", 1)
                .empty(),
        "assign orphan and unassigned rows");
  check(col::add_entity_default147(
            &state, "barrel", col::EntityKind147::RigidBody)
            .empty() &&
            col::find_entity147(state, "barrel")
                    ->layer_index == 0,
        "add rigid body on default layer");
  check(col::add_entity147(&state, "pebble",
                           col::EntityKind147::Entity,
                           col::kUnassignedLayer147)
            .empty(),
        "add explicit unassigned entity");
  before = col::serialize147(state);
  refused_edit(state,
               col::add_entity147(
                   &state, "hero",
                   col::EntityKind147::Entity, 1),
               "DuplicateEntity", "duplicate entity",
               before);
  refused_edit(state,
               col::add_entity147(
                   &state, "wisp",
                   col::EntityKind147::Entity, 9),
               "LayerMissing",
               "add entity on missing layer refused "
               "(edits never create orphans)",
               before);
  refused_edit(state,
               col::add_entity147(
                   &state, "bad id!",
                   col::EntityKind147::Entity, 1),
               "EntityIdInvalid", "invalid entity id",
               before);
  refused_edit(state,
               col::add_entity147(
                   &state, "wisp",
                   static_cast<col::EntityKind147>(7), 1),
               "EntityKindUnknown", "unknown entity kind",
               before);
  refused_edit(state,
               col::assign_entity147(&state, "nobody", 1),
               "EntityMissing", "assign missing entity",
               before);
  refused_edit(state,
               col::assign_entity147(&state, "hero", 9),
               "LayerMissing", "assign to missing layer",
               before);
  refused_edit(state,
               col::remove_entity147(&state, "nobody"),
               "EntityMissing", "remove missing entity",
               before);
  refused_edit(state,
               col::unassign_entity147(&state, "nobody"),
               "EntityMissing", "unassign missing entity",
               before);
  check(col::unassign_entity147(&state, "pebble").empty(),
        "unassign already-unassigned is a no-op commit");
  check(col::set_entity_kind147(
            &state, "hero", col::EntityKind147::RigidBody)
            .empty() &&
            col::find_entity147(state, "hero")->kind ==
                col::EntityKind147::RigidBody,
        "set entity kind");
  check(col::remove_entity147(&state, "pebble").empty() &&
            col::find_entity147(state, "pebble") == nullptr,
        "remove entity");

  // All pairs on/off.
  check(col::set_all_pairs147(&state, true).empty(),
        "all pairs on");
  const col::Summary147 full = col::summary147(state);
  check(full.pairs_on == full.pairs_total &&
            near(full.density, 1.0),
        "all pairs on density one");
  check(col::set_all_pairs147(&state, false).empty(),
        "all pairs off");
  const col::Summary147 empty = col::summary147(state);
  check(empty.pairs_on == 0 &&
            empty.isolated_layer_count ==
                empty.layer_count &&
            contains(empty.status, "IsolatedLayer"),
        "all pairs off every layer isolated named");

  // Capacity: fill to 32 layers, next refused.
  col::State147 packed = col::make_default_state147();
  for (int i = 1; i < 32; ++i)
    check(col::add_layer147(
              &packed, i, "layer_" + std::to_string(i))
              .empty(),
          "fill layer table to cap");
  check(packed.layers.size() == 32, "32 layers at cap");
  const std::string packed_before =
      col::serialize147(packed);
  refused_edit(packed,
               col::add_layer_next147(&packed, "overflow"),
               "TooManyLayers", "layer capacity refused",
               packed_before);

  // Clear returns to the default layer only.
  check(col::clear147(&state).empty() &&
            state.layers.size() == 1 &&
            state.entities.empty() &&
            col::layer_mask147(state, 0) == 1,
        "clear to default layer only");
  before = col::serialize147(state);
  refused_edit(state, col::clear147(nullptr), "NullTarget",
               "clear null", before);
  refused_edit(state, col::load_demo147(nullptr),
               "NullTarget", "load demo null", before);
}

void test_serialization() {
  col::State147 state;
  check(col::load_demo147(&state).empty(), "ser demo");
  const std::string text = col::serialize147(state);
  col::State147 restored;
  check(col::deserialize147(text, &restored).empty() &&
            col::serialize147(restored) == text,
        "serialization round-trip exact");
  check(restored.layers.size() == 6 &&
            restored.entities.size() == 7 &&
            col::summary147(restored).orphan_count == 1,
        "round-trip keeps orphan row");

  const auto malformed = [&](const std::string& bad,
                             const char* needle,
                             const char* what) {
    col::State147 target;
    check(col::load_demo147(&target).empty(),
          "malformed target demo");
    const std::string target_before =
        col::serialize147(target);
    const std::string error =
        col::deserialize147(bad, &target);
    check(contains(error, needle), what);
    check(col::serialize147(target) == target_before,
          "malformed leaves target byte-identical");
  };
  const auto replaced = [&](const char* from,
                            const char* to) {
    std::string bad = text;
    const std::size_t at = bad.find(from);
    check(at != std::string::npos, "replace anchor found");
    bad.replace(at, std::string(from).size(), to);
    return bad;
  };
  malformed(replaced("weftforge-collision147 1",
                     "weftforge-collision147 2"),
            "MalformedText:header", "bad header");
  malformed(replaced("default_layer=0", "default_layer=1"),
            "DefaultLayerOutOfRange", "bad default layer");
  malformed(replaced("authored_matrix_only=1",
                     "authored_matrix_only=0"),
            "AuthoredMatrixOnlyRequired",
            "authored flag required");
  malformed(replaced("layers count=6", "layers count=7"),
            "MalformedText", "layer count mismatch");
  malformed(replaced("entities count=7",
                     "entities count=6"),
            "MalformedText", "entity count mismatch");
  malformed(replaced("mask=0x0000000f", "mask=15"),
            "MalformedText:layer_line",
            "non-canonical mask refused");
  malformed(replaced("mask=0x00000015", "mask=0x0000001g"),
            "MalformedText:layer_line", "bad mask hex");
  malformed(replaced("name=player mask=0x00000015",
                     "name=player mask=0x00000011"),
            "AsymmetricMatrix",
            "serialized asymmetric matrix named");
  malformed(replaced("name=ghost mask=0x00000000",
                     "name=ghost mask=0x00000200"),
            "MaskReferencesMissingLayer",
            "serialized mask missing layer named");
  malformed(replaced("name=enemy", "name=player"),
            "DuplicateLayerName",
            "serialized duplicate layer name");
  malformed(replaced("layer index=2", "layer index=1"),
            "DuplicateLayerIndex",
            "serialized duplicate layer index");
  malformed(replaced("layer index=0", "layer index=8"),
            "DefaultLayerMissing",
            "serialized default layer missing");
  malformed(replaced("kind=rigid_body", "kind=ghost"),
            "EntityKindUnknown", "unknown entity kind");
  malformed(replaced("entity id=crate",
                     "entity id=hero"),
            "DuplicateEntity",
            "serialized duplicate entity");
  malformed(replaced("layer=-1", "layer=-2"),
            "EntityLayerOutOfRange",
            "serialized entity layer out of range");
  malformed(replaced("layer=6", "layer=x"),
            "MalformedText:entity_line",
            "bad entity layer number");
  malformed(text.substr(0, text.size() - 4),
            "MalformedText:end_line", "missing end");
  malformed(text + "extra\n", "MalformedText:trailing",
            "trailing lines refused");
  malformed("", "MalformedText:header", "empty text");
  check(contains(col::deserialize147(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");
}

// ---- Headless frames -----------------------------
// The real Physics panel (draw_physics) with the
// collision section inside, CPU-rasterized.
// EditorApp::frame needs an RHI device, so this is
// the real panel window, not a captured whole
// EditorApp frame.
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



phy60::PhysicsPanel sample_physics() {
  phy60::PhysicsPanel panel;
  phy60::Collider crate;
  crate.id = "crate";
  crate.kind = phy60::ColliderKind::Box;
  crate.layer = 0;
  crate.collision_mask = 0xfu;
  panel.colliders.push_back(crate);
  phy60::Collider hero;
  hero.id = "hero";
  hero.kind = phy60::ColliderKind::Capsule;
  hero.layer = 1;
  hero.collision_mask = 0x15u;
  panel.colliders.push_back(hero);
  phy60::RigidBody body;
  body.id = "crate_body";
  body.collider_id = "crate";
  body.mass = 12.0;
  panel.bodies.push_back(body);
  check(phy60::validate_panel(panel).empty(),
        "frame physics validates");
  return panel;
}

struct Frame147 {
  p78::PhysicsState state;
  phy60::PhysicsPanel panel;
  p78::PhysicsResult result;
};

void render_frame147(Frame147& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p78::draw_physics(
      "Physics###physics", &frame.state, &frame.panel);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "physics panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1600;
  UiContext ui;
  check(ui.init().ok(), "frame ui init");
  const auto capture = [&](const char* name) {
    std::uint32_t font_w = 0;
    std::uint32_t font_h = 0;
    const std::uint8_t* font =
        ui.font_pixels(font_w, font_h);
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

  Frame147 frame;
  frame.panel = sample_physics();
  frame.state.selected_collider = "crate";
  frame.state.selected_body = "crate_body";
  col::State147& matrix = frame.state.collision147;
  check(col::load_demo147(&matrix).empty(),
        "frame load authored demo");
  matrix.last_status =
      "loaded authored demo (6 layers, 7 entity / "
      "rigid-body rows, nothing imported, nothing "
      "solved)";
  matrix.last_error =
      "Collision147OneWayMatrixRefused:pair=1/2 "
      "matrix_is_symmetric";
  render_frame147(frame, ui, width, height);
  const col::Probe147& probe =
      frame.result.collision147_probe;
  check(frame.result.draw.visible && probe.drawn &&
            frame.result.colliders_shown == 2 &&
            frame.result.bodies_shown == 1 &&
            !frame.result.simulated &&
            probe.layer_count == 6 &&
            probe.entity_count == 7 &&
            probe.assigned_count == 5 &&
            probe.orphan_count == 1 &&
            probe.unassigned_count == 1 &&
            probe.pairs_on == 8 &&
            probe.pairs_total == 21 &&
            probe.layer_rows.size() == 6 &&
            probe.entity_rows.size() == 7 &&
            probe.authored_matrix_only,
        "collision section inside physics panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer,
                     "physics_solve=NOT_DONE") &&
            contains(probe.footer,
                     "authored_matrix_only=true") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("collision147_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en physics panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Heal the orphan, assign the stray, and switch
  // ghost on against default: summary goes ok,
  // pairs 9/21, sibling rows still read.
  check(col::assign_entity147(&matrix, "old_prop", 0)
                .empty() &&
            col::assign_entity147(&matrix, "stray", 1)
                .empty() &&
            col::set_pair147(&matrix, 5, 0, true).empty(),
        "frame heal orphan assign stray ghost on");
  matrix.last_error.clear();
  matrix.last_status =
      "orphan assigned, stray assigned, ghost pair "
      "on (authored matrix only; physics solve "
      "NOT_DONE)";
  render_frame147(frame, ui, width, height);
  check(probe.drawn && probe.orphan_count == 0 &&
            probe.unassigned_count == 0 &&
            probe.assigned_count == 7 &&
            probe.pairs_on == 9 &&
            probe.summary.status == "ok" &&
            probe.entity_rows.size() == 7 &&
            probe.entity_rows[0].status == "ok" &&
            contains(probe.layer_rows[5].status,
                     "LayerUnused"),
        "healed matrix stands in frame, rows read");
  (void)capture("collision147_en_healed.png");

  // Null targets refused by name (legacy paths).
  p78::PhysicsResult null_result = p78::draw_physics(
      "Physics###physics", nullptr, &frame.panel);
  check(contains(null_result.draw.error, "NullRefused"),
        "physics null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance147-20261227";
  test_verdict_and_demo();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor147 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
