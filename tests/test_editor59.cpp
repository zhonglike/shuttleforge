// Fifty-ninth cut B group: editor step 9 data layers --
// level/scene document save-load (schema version field,
// v1->v2->v3 migration chain, parent/entity/asset
// reference integrity with dangling refs refused by
// name, deterministic round-trip serialization), prefab
// data (nested prefabs expanded under host nodes,
// instance overrides, revert one/node/all, cyclic
// nesting refused by name), lighting panel data
// (directional/point/spot parameter validation, shadow
// resolution/cascade/bias validation, cascade splits).
// Own main, single TU, header-only. Real-window GUI /
// file dialogs / scene instantiation / shadow rendering
// / real GPU NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor59.cpp -o /tmp/t59editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_lighting59.h"
#include "weftforge/editor/editor_prefab59.h"
#include "weftforge/editor/editor_scene_doc59.h"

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
const double kNan = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();

// ---- scene document ----------------------------------------------
using namespace wf::editor::scenedoc59;

SceneDocument sample_document() {
  SceneDocument doc;
  doc.name = "Harbor Level = One";
  doc.assets = {
      {"mesh_turret", "mesh", "meshes/turret base.glb"},
      {"tex_wall", "texture", "textures/wall.png"},
      {"mat_metal", "material", "materials/metal.mat"},
  };
  EntityEntry root;
  root.id = "root";
  root.name = "Root";
  EntityEntry turret;
  turret.id = "turret_1";
  turret.name = "Turret, north";
  turret.parent_id = "root";
  turret.layer = "gameplay";
  turret.position[0] = 0.1;
  turret.position[1] = -2.5;
  turret.position[2] = 123456.789;
  turret.asset_refs = {"mesh_turret", "mat_metal"};
  EntityEntry trigger;
  trigger.id = "trigger_1";
  trigger.name = "Trigger";
  trigger.parent_id = "root";
  trigger.visible = false;
  trigger.entity_refs = {"turret_1"};
  trigger.asset_refs = {"tex_wall"};
  doc.entities = {root, turret, trigger};
  return doc;
}

void test_scene_round_trip() {
  check(!kRealWindowVerified && !kFileIoVerified &&
            !kRealGpuVerified,
        "scenedoc59 not verified flags");
  const SceneDocument doc = sample_document();
  check(validate_document(doc).empty(), "sample doc valid");
  const SaveResult saved = save_to_text(doc);
  check(saved.ok() && contains(saved.text, "version=3") &&
            contains(saved.text, "shuttleforge-scene-doc"),
        "save current version");
  const LoadResult loaded = load_from_text(saved.text);
  check(loaded.ok() && loaded.from_version == 3 &&
            loaded.migrations.empty(),
        "load current version, no migration");
  check(loaded.document == doc,
        "round trip document identical (escapes, doubles)");
  const SaveResult resaved = save_to_text(loaded.document);
  check(resaved.ok() && resaved.text == saved.text,
        "round trip serialization byte-identical");
  check(loaded.document.find_entity("turret_1") != nullptr &&
            loaded.document.find_asset("tex_wall") != nullptr &&
            loaded.document.find_entity("ghost") == nullptr,
        "find entity/asset");
  SceneDocument empty;
  empty.name = "Empty";
  const SaveResult empty_saved = save_to_text(empty);
  const LoadResult empty_loaded =
      load_from_text(empty_saved.text);
  check(empty_saved.ok() && empty_loaded.ok() &&
            empty_loaded.document == empty,
        "empty document round trip");
  check(contains(describe_document(doc), "NOT_VERIFIED"),
        "scene describe carries NOT_VERIFIED");
}

void test_scene_migration() {
  // v1: assets have no kind, entities no visible/layer/refs.
  const std::string v1 =
      "shuttleforge-scene-doc\n"
      "version=1\n"
      "name=Old%20Level\n"
      "asset mesh_a path=meshes/a.glb\n"
      "entity root parent=- pos=0,0,0 assets=- name=Root\n"
      "entity box parent=root pos=1,2,3 assets=mesh_a "
      "name=Box\n"
      "end\n";
  const LoadResult from_v1 = load_from_text(v1);
  check(from_v1.ok() && from_v1.from_version == 1 &&
            from_v1.document.version == kCurrentVersion,
        "v1 loads and migrates to current");
  check(from_v1.migrations.size() == 2 &&
            from_v1.migrations[0] == "1->2" &&
            from_v1.migrations[1] == "2->3",
        "migration chain steps named in order");
  const EntityEntry* box =
      from_v1.document.find_entity("box");
  check(box != nullptr && box->visible &&
            box->layer == "default" && box->entity_refs.empty() &&
            box->asset_refs.size() == 1 &&
            near(box->position[2], 3.0),
        "v1 defaults: visible, layer, refs");
  check(from_v1.document.assets.size() == 1 &&
            from_v1.document.assets[0].kind == "other",
        "v1 asset kind defaulted by migration");
  // Migrated document re-saves as v3 and round-trips.
  const SaveResult resaved = save_to_text(from_v1.document);
  check(resaved.ok() && contains(resaved.text, "version=3") &&
            load_from_text(resaved.text).document ==
                from_v1.document,
        "migrated doc re-saves as current");

  // v2: kind + visible present, layer/refs arrive via 2->3.
  const std::string v2 =
      "shuttleforge-scene-doc\n"
      "version=2\n"
      "name=Mid\n"
      "asset tex_a kind=texture path=textures/a.png\n"
      "entity root parent=- visible=0 pos=0,0,0 assets=- "
      "name=Root\n"
      "end\n";
  const LoadResult from_v2 = load_from_text(v2);
  check(from_v2.ok() && from_v2.migrations.size() == 1 &&
            from_v2.migrations[0] == "2->3" &&
            !from_v2.document.entities[0].visible &&
            from_v2.document.entities[0].layer == "default" &&
            from_v2.document.assets[0].kind == "texture",
        "v2 migrates one step, keeps its fields");

  // migrate_to_current directly, incl. refusal untouched.
  SceneDocument old;
  old.version = 1;
  old.name = "Direct";
  std::vector<std::string> steps;
  check(migrate_to_current(&old, &steps).empty() &&
            old.version == 3 && steps.size() == 2,
        "migrate_to_current chain");
  SceneDocument future;
  future.version = kCurrentVersion + 1;
  check(contains(migrate_to_current(&future, nullptr),
                 "SceneDocVersionUnsupported") &&
            future.version == kCurrentVersion + 1,
        "future version refused, untouched");
  SceneDocument zero;
  zero.version = 0;
  check(contains(migrate_to_current(&zero, nullptr),
                 "SceneDocVersionUnsupported"),
        "version zero refused");
  // Saving an unmigrated document is refused, not upgraded.
  SceneDocument unmigrated;
  unmigrated.version = 2;
  unmigrated.name = "Old";
  check(contains(save_to_text(unmigrated).error,
                 "SceneDocSaveVersionNotCurrent"),
        "save old version named");
}

void test_scene_integrity() {
  SceneDocument doc = sample_document();
  doc.entities[1].asset_refs = {"mesh_ghost"};
  const std::string asset_err = validate_document(doc);
  check(contains(asset_err, "SceneDocAssetRefDangling") &&
            contains(asset_err, "asset=mesh_ghost") &&
            contains(asset_err, "id=turret_1"),
        "dangling asset ref named with entity");
  check(contains(save_to_text(doc).error,
                 "SceneDocAssetRefDangling"),
        "save refuses dangling asset ref");
  doc = sample_document();
  doc.entities[2].entity_refs = {"ghost_entity"};
  check(contains(validate_document(doc),
                 "SceneDocEntityRefDangling"),
        "dangling entity ref named");
  doc = sample_document();
  doc.entities[1].parent_id = "ghost_parent";
  check(contains(validate_document(doc),
                 "SceneDocParentDangling"),
        "dangling parent named");
  doc = sample_document();
  doc.entities[0].parent_id = "turret_1";  // root <-> turret
  const std::string cycle_err = validate_document(doc);
  check(contains(cycle_err, "SceneDocParentCycle") &&
            contains(cycle_err, "root->turret_1->root"),
        "parent cycle named with path");
  doc = sample_document();
  doc.entities[1].parent_id = "turret_1";
  check(contains(validate_document(doc), "SceneDocParentSelf"),
        "parent self named");
  doc = sample_document();
  doc.entities[2].entity_refs = {"trigger_1"};
  check(contains(validate_document(doc),
                 "SceneDocEntityRefSelf"),
        "entity ref self named");
  doc = sample_document();
  doc.entities.push_back(doc.entities[1]);
  check(contains(validate_document(doc),
                 "SceneDocEntityIdDuplicate"),
        "duplicate entity id named");
  doc = sample_document();
  doc.assets.push_back(doc.assets[0]);
  check(contains(validate_document(doc),
                 "SceneDocAssetIdDuplicate"),
        "duplicate asset id named");
  doc = sample_document();
  doc.entities[1].asset_refs = {"mesh_turret", "mesh_turret"};
  check(contains(validate_document(doc),
                 "SceneDocAssetRefDuplicate"),
        "duplicate asset ref named");
  doc = sample_document();
  doc.assets[0].path = "../escape.glb";
  check(contains(validate_document(doc),
                 "SceneDocAssetPathInvalid"),
        "asset path traversal named");
  doc = sample_document();
  doc.assets[0].kind = "hologram";
  check(contains(validate_document(doc),
                 "SceneDocAssetKindInvalid"),
        "asset kind named");
  doc = sample_document();
  doc.entities[1].position[0] = kNan;
  check(contains(validate_document(doc),
                 "SceneDocEntityPositionNotFinite"),
        "position NaN named");
  doc = sample_document();
  doc.name = "   ";
  check(contains(validate_document(doc), "SceneDocNameInvalid"),
        "blank document name named");
  doc = sample_document();
  doc.version = 99;
  check(contains(validate_document(doc),
                 "SceneDocVersionUnsupported"),
        "validate future version named");

  // The same integrity rules apply to loaded text.
  const std::string dangling =
      "shuttleforge-scene-doc\nversion=3\nname=X\n"
      "entity a parent=- layer=default visible=1 pos=0,0,0 "
      "assets=ghost refs=- name=A\nend\n";
  const LoadResult bad = load_from_text(dangling);
  check(contains(bad.error, "SceneDocAssetRefDangling") &&
            bad.document.entities.empty(),
        "load dangling asset named, no partial doc");
  const std::string dangling_ref =
      "shuttleforge-scene-doc\nversion=3\nname=X\n"
      "entity a parent=- layer=default visible=1 pos=0,0,0 "
      "assets=- refs=ghost name=A\nend\n";
  check(contains(load_from_text(dangling_ref).error,
                 "SceneDocEntityRefDangling"),
        "load dangling entity ref named");
}

void test_scene_parse_refusals() {
  check(contains(load_from_text("").error,
                 "SceneDocHeaderInvalid"),
        "empty text named");
  check(contains(load_from_text("hello\nversion=3\nname=X\n"
                                "end\n")
                     .error,
                 "SceneDocHeaderInvalid"),
        "bad header named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "version=3\nname=X\n")
                     .error,
                 "SceneDocTruncated"),
        "missing end named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "version=4\nname=X\nend\n")
                     .error,
                 "SceneDocVersionUnsupported"),
        "future file version named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "version=three\nname=X\nend\n")
                     .error,
                 "SceneDocVersionInvalid"),
        "non-numeric version named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "name=X\nversion=3\nend\n")
                     .error,
                 "SceneDocVersionMissing"),
        "version line missing named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "version=3\nname=X\n"
                                "widget a size=1\nend\n")
                     .error,
                 "SceneDocParseInvalid"),
        "unknown record named");
  // A v1 file carrying v2 fields is malformed, not migrated.
  check(contains(load_from_text(
                     "shuttleforge-scene-doc\nversion=1\n"
                     "name=X\nentity a parent=- visible=1 "
                     "pos=0,0,0 assets=- name=A\nend\n")
                     .error,
                 "SceneDocParseInvalid"),
        "v1 file with v2 field named");
  check(contains(load_from_text(
                     "shuttleforge-scene-doc\nversion=3\n"
                     "name=X\nentity a parent=- layer=default "
                     "visible=2 pos=0,0,0 assets=- refs=- "
                     "name=A\nend\n")
                     .error,
                 "SceneDocParseInvalid"),
        "visible not 0/1 named");
  check(contains(load_from_text(
                     "shuttleforge-scene-doc\nversion=3\n"
                     "name=X\nentity a parent=- layer=default "
                     "visible=1 pos=0,0 assets=- refs=- "
                     "name=A\nend\n")
                     .error,
                 "SceneDocParseInvalid"),
        "short pos named");
  check(contains(load_from_text("shuttleforge-scene-doc\n"
                                "version=3\nname=Bad%2\nend\n")
                     .error,
                 "SceneDocNameInvalid"),
        "bad percent escape named");
}

// ---- prefab --------------------------------------------------------
using namespace wf::editor::prefab59;

PrefabDef cannon_def() {
  PrefabDef def;
  def.id = "cannon";
  PrefabNode root;
  root.name = "cannon";
  root.properties["damage"] = PropValue::num(10.0);
  root.properties["range"] = PropValue::num(30.0);
  PrefabNode barrel;
  barrel.name = "barrel";
  barrel.parent = "cannon";
  barrel.properties["length"] = PropValue::num(2.0);
  barrel.properties["heated"] = PropValue::flag(false);
  def.nodes = {root, barrel};
  return def;
}

PrefabDef turret_def() {
  PrefabDef def;
  def.id = "turret";
  PrefabNode root;
  root.name = "turret";
  root.properties["health"] = PropValue::num(100.0);
  PrefabNode gun;
  gun.name = "gun";
  gun.parent = "turret";
  gun.nested_prefab = "cannon";
  gun.properties["damage"] = PropValue::num(50.0);
  PrefabNode base;
  base.name = "base";
  base.parent = "turret";
  base.properties["material"] = PropValue::str("steel");
  def.nodes = {root, gun, base};
  return def;
}

void test_prefab_expand() {
  check(!wf::editor::prefab59::kRealWindowVerified &&
            !kSceneInstantiationVerified &&
            !wf::editor::prefab59::kRealGpuVerified,
        "prefab59 not verified flags");
  PrefabLibrary library;
  check(library.add(cannon_def()).empty(), "add cannon");
  check(library.add(turret_def()).empty(), "add turret");
  check(library.size() == 2 && library.find("cannon") &&
            !library.find("ghost"),
        "library size/find");
  check(contains(library.add(cannon_def()),
                 "PrefabIdDuplicate"),
        "duplicate prefab named");
  const ExpandResult expanded = library.expand("turret");
  check(expanded.ok() && expanded.nodes.size() == 4,
        "nested expansion node count");
  check(expanded.nodes[0].path == "turret" &&
            expanded.find("turret/gun") != nullptr &&
            expanded.find("turret/gun/barrel") != nullptr &&
            expanded.find("turret/base") != nullptr,
        "expanded paths");
  const ExpandedNode* gun = expanded.find("turret/gun");
  check(gun != nullptr &&
            gun->properties.at("damage") == PropValue::num(50.0) &&
            gun->properties.at("range") == PropValue::num(30.0) &&
            gun->source_prefab == "cannon" && gun->depth == 1,
        "host props override nested root base");
  const ExpandedNode* barrel =
      expanded.find("turret/gun/barrel");
  check(barrel != nullptr &&
            barrel->properties.at("length") ==
                PropValue::num(2.0) &&
            barrel->depth == 1,
        "nested child expanded");
  check(contains(library.expand("ghost").error,
                 "PrefabUnknown"),
        "expand unknown named");
  // Forward reference: expands only once the target exists.
  PrefabLibrary forward;
  PrefabDef host;
  host.id = "host";
  PrefabNode host_root;
  host_root.name = "host";
  host_root.nested_prefab = "later";
  host.nodes = {host_root};
  check(forward.add(host).empty(), "forward reference allowed");
  check(contains(forward.expand("host").error,
                 "PrefabNestedMissing"),
        "missing nested named at expand");
  PrefabDef later;
  later.id = "later";
  PrefabNode later_root;
  later_root.name = "later";
  later_root.properties["x"] = PropValue::num(1.0);
  later.nodes = {later_root};
  check(forward.add(later).empty() &&
            forward.expand("host").ok() &&
            forward.expand("host").nodes[0].path == "host",
        "forward reference resolves once defined");
  check(contains(describe_library(library), "NOT_VERIFIED"),
        "prefab describe carries NOT_VERIFIED");
}

void test_prefab_overrides() {
  PrefabLibrary library;
  (void)library.add(cannon_def());
  (void)library.add(turret_def());
  PrefabInstance instance;
  check(library.make_instance("turret_a", "turret", &instance)
            .empty() &&
            instance.override_count() == 0,
        "make instance");
  check(contains(library.make_instance("x", "ghost", &instance),
                 "PrefabUnknown"),
        "instance of unknown named");
  check(library.set_override(&instance, "turret/gun", "damage",
                             PropValue::num(75.0))
            .empty() &&
            instance.is_overridden("turret/gun", "damage") &&
            instance.override_count() == 1,
        "set override");
  check(library.set_override(&instance, "turret/gun/barrel",
                             "heated", PropValue::flag(true))
            .empty() &&
            library.set_override(&instance, "turret/base",
                                 "material",
                                 PropValue::str("titanium"))
                .empty() &&
            instance.override_count() == 3,
        "set more overrides");
  const ExpandResult resolved = library.resolve(instance);
  check(resolved.ok() &&
            resolved.find("turret/gun")
                    ->properties.at("damage") ==
                PropValue::num(75.0) &&
            resolved.find("turret/gun")
                    ->properties.at("range") ==
                PropValue::num(30.0) &&
            resolved.find("turret/base")
                    ->properties.at("material") ==
                PropValue::str("titanium"),
        "resolve applies overrides, keeps base");
  // Setting the base value removes the override.
  check(library.set_override(&instance, "turret/gun", "damage",
                             PropValue::num(50.0))
            .empty() &&
            !instance.is_overridden("turret/gun", "damage") &&
            instance.override_count() == 2,
        "override to base value self-removes");
  // Refusals.
  check(contains(library.set_override(&instance, "turret/nope",
                                      "damage",
                                      PropValue::num(1.0)),
                 "PrefabOverrideNodeUnknown"),
        "override unknown node named");
  check(contains(library.set_override(&instance, "turret/gun",
                                      "warp",
                                      PropValue::num(1.0)),
                 "PrefabOverridePropertyUnknown"),
        "override unknown property named");
  check(contains(library.set_override(&instance, "turret/gun",
                                      "damage",
                                      PropValue::str("lots")),
                 "PrefabOverrideKindMismatch"),
        "override kind mismatch named");
  check(contains(library.set_override(&instance, "turret/gun",
                                      "damage",
                                      PropValue::num(kInf)),
                 "PrefabOverrideNotFinite"),
        "override non-finite named");
  check(instance.override_count() == 2,
        "override refusals recorded nothing");
  // Revert one, then a node, then all.
  check(library.revert_override(&instance, "turret/gun/barrel",
                                "heated") &&
            !library.revert_override(&instance,
                                     "turret/gun/barrel",
                                     "heated") &&
            instance.override_count() == 1,
        "revert single override");
  (void)library.set_override(&instance, "turret/gun", "damage",
                             PropValue::num(99.0));
  (void)library.set_override(&instance, "turret/gun", "range",
                             PropValue::num(40.0));
  check(library.revert_node(&instance, "turret/gun") == 2 &&
            library.revert_node(&instance, "turret/gun") == 0,
        "revert node overrides");
  const ExpandResult after = library.resolve(instance);
  check(after.ok() &&
            after.find("turret/gun")->properties.at("damage") ==
                PropValue::num(50.0),
        "reverted node back to base");
  check(library.revert_all(&instance) == 1 &&
            instance.override_count() == 0 &&
            library.revert_all(&instance) == 0,
        "revert all overrides");
  // A stale override (definition changed under it) is named.
  instance.overrides["turret/gone"]["damage"] =
      PropValue::num(1.0);
  check(contains(library.resolve(instance).error,
                 "PrefabOverrideDangling"),
        "dangling override named at resolve");
  instance.overrides.clear();
  instance.overrides["turret/gun"]["warp"] =
      PropValue::num(1.0);
  check(contains(library.resolve(instance).error,
                 "PrefabOverrideDangling"),
        "dangling override property named");
}

void test_prefab_cycles_and_validation() {
  // Direct self-nesting.
  PrefabDef self;
  self.id = "ouroboros";
  PrefabNode self_root;
  self_root.name = "ouroboros";
  self_root.nested_prefab = "ouroboros";
  self.nodes = {self_root};
  check(contains(validate_prefab(self), "PrefabNestedCycle"),
        "self nesting named");
  // Indirect cycle closed by a later definition.
  PrefabLibrary library;
  auto nesting = [](const char* id, const char* nested) {
    PrefabDef def;
    def.id = id;
    PrefabNode root;
    root.name = id;
    root.nested_prefab = nested;
    def.nodes = {root};
    return def;
  };
  check(library.add(nesting("aaa", "bbb")).empty(),
        "cycle leg aaa->bbb (forward)");
  const std::string cycle = library.add(nesting("bbb", "aaa"));
  check(contains(cycle, "PrefabNestedCycle") &&
            contains(cycle, "bbb->aaa->bbb"),
        "indirect cycle named with path");
  check(library.size() == 1 && library.find("bbb") == nullptr,
        "cycle refusal leaves library untouched");
  check(library.add(nesting("bbb", "ccc")).empty() &&
            contains(library.add(nesting("ccc", "aaa")),
                     "PrefabNestedCycle"),
        "three-prefab cycle named");
  // Removal guard.
  PrefabLibrary guard;
  (void)guard.add(cannon_def());
  (void)guard.add(turret_def());
  const std::string in_use = guard.remove("cannon");
  check(contains(in_use, "PrefabInUse") &&
            contains(in_use, "nested_by=turret"),
        "remove nested-in-use named");
  check(guard.remove("turret").empty() &&
            guard.remove("cannon").empty() &&
            contains(guard.remove("cannon"), "PrefabUnknown"),
        "remove after host removed");
  // Definition validation.
  PrefabDef bad = cannon_def();
  bad.nodes.push_back(bad.nodes[1]);
  check(contains(validate_prefab(bad),
                 "PrefabNodeNameDuplicate"),
        "duplicate node named");
  bad = cannon_def();
  bad.nodes[1].parent = "";
  check(contains(validate_prefab(bad), "PrefabRootCountInvalid"),
        "two roots named");
  bad = cannon_def();
  bad.nodes[1].parent = "ghost";
  check(contains(validate_prefab(bad),
                 "PrefabNodeParentDangling"),
        "dangling node parent named");
  bad = cannon_def();
  bad.nodes[0].parent = "barrel";  // cannon <-> barrel
  check(contains(validate_prefab(bad), "PrefabNodeParentCycle") ||
            contains(validate_prefab(bad),
                     "PrefabRootCountInvalid"),
        "node parent cycle named");
  bad = cannon_def();
  bad.nodes[0].properties["damage"] = PropValue::num(kNan);
  check(contains(validate_prefab(bad),
                 "PrefabPropertyNotFinite"),
        "property NaN named");
  bad = cannon_def();
  bad.id = "bad id";
  check(contains(validate_prefab(bad), "PrefabIdInvalid"),
        "prefab id named");
  // Expanded path collision: host child vs nested child.
  PrefabLibrary collide;
  PrefabDef inner;
  inner.id = "inner";
  PrefabNode inner_root;
  inner_root.name = "inner";
  PrefabNode inner_tip;
  inner_tip.name = "tip";
  inner_tip.parent = "inner";
  inner.nodes = {inner_root, inner_tip};
  PrefabDef outer;
  outer.id = "outer";
  PrefabNode outer_root;
  outer_root.name = "outer";
  PrefabNode slot;
  slot.name = "slot";
  slot.parent = "outer";
  slot.nested_prefab = "inner";
  PrefabNode outer_tip;
  outer_tip.name = "tip";
  outer_tip.parent = "slot";
  outer.nodes = {outer_root, slot, outer_tip};
  (void)collide.add(inner);
  (void)collide.add(outer);
  check(contains(collide.expand("outer").error,
                 "PrefabExpandedPathDuplicate"),
        "expanded path collision named");
  // Nesting depth cap.
  PrefabLibrary deep;
  for (int i = 20; i >= 0; --i) {
    PrefabDef def;
    def.id = "deep_" + std::to_string(i);
    PrefabNode root;
    root.name = def.id;
    if (i < 20)
      root.nested_prefab = "deep_" + std::to_string(i + 1);
    def.nodes = {root};
    (void)deep.add(def);
  }
  check(contains(deep.expand("deep_0").error,
                 "PrefabNestingTooDeep"),
        "nesting depth cap named");
  check(deep.expand("deep_10").ok(),
        "nesting within depth expands");
}

// ---- lighting ------------------------------------------------------
using namespace wf::editor::lighting59;

Light sun_light() {
  Light light;
  light.id = "sun";
  light.kind = LightKind::Directional;
  light.intensity = 3.0;
  light.cast_shadow = true;
  light.direction[0] = 0.5;
  light.direction[1] = -1.0;
  light.direction[2] = 0.25;
  return light;
}
Light point_light(const std::string& id) {
  Light light;
  light.id = id;
  light.kind = LightKind::Point;
  light.intensity = 10.0;
  light.range = 15.0;
  return light;
}
Light spot_light() {
  Light light;
  light.id = "spot_a";
  light.kind = LightKind::Spot;
  light.intensity = 50.0;
  light.range = 25.0;
  light.inner_cone_deg = 15.0;
  light.outer_cone_deg = 30.0;
  return light;
}

void test_light_validation() {
  check(!wf::editor::lighting59::kRealWindowVerified &&
            !kShadowRenderVerified &&
            !wf::editor::lighting59::kRealGpuVerified,
        "lighting59 not verified flags");
  check(validate_light(sun_light()).empty() &&
            validate_light(point_light("lamp")).empty() &&
            validate_light(spot_light()).empty(),
        "valid lights pass");
  Light light = sun_light();
  light.id = "bad id";
  check(contains(validate_light(light), "LightingLightIdInvalid"),
        "light id named");
  light = sun_light();
  light.color.r = -0.5;
  check(contains(validate_light(light),
                 "LightingColorOutOfRange"),
        "color negative named");
  light = sun_light();
  light.color.g = kMaxColorChannel + 1.0;
  check(contains(validate_light(light),
                 "LightingColorOutOfRange"),
        "color over HDR cap named");
  light = sun_light();
  light.color.b = kNan;
  check(contains(validate_light(light),
                 "LightingColorNotFinite"),
        "color NaN named");
  light = sun_light();
  light.intensity = -1.0;
  check(contains(validate_light(light),
                 "LightingIntensityOutOfRange"),
        "intensity negative named");
  light = sun_light();
  light.intensity = kInf;
  check(contains(validate_light(light),
                 "LightingIntensityNotFinite"),
        "intensity inf named");
  light = sun_light();
  light.direction[0] = light.direction[1] =
      light.direction[2] = 0.0;
  check(contains(validate_light(light), "LightingDirectionZero"),
        "zero direction named");
  light = spot_light();
  light.direction[1] = kNan;
  check(contains(validate_light(light),
                 "LightingDirectionNotFinite"),
        "spot direction NaN named");
  light = point_light("lamp");
  light.range = 0.0;
  check(contains(validate_light(light),
                 "LightingRangeOutOfRange"),
        "point range zero named");
  light.range = kMaxRange + 1.0;
  check(contains(validate_light(light),
                 "LightingRangeOutOfRange"),
        "point range over cap named");
  light = point_light("lamp");
  light.position[0] = kInf;
  check(contains(validate_light(light),
                 "LightingPositionNotFinite"),
        "point position inf named");
  light = spot_light();
  light.outer_cone_deg = 0.0;
  check(contains(validate_light(light),
                 "LightingOuterConeOutOfRange"),
        "spot outer cone zero named");
  light = spot_light();
  light.outer_cone_deg = kMaxSpotOuterDeg + 1.0;
  check(contains(validate_light(light),
                 "LightingOuterConeOutOfRange"),
        "spot outer cone over 90 named");
  light = spot_light();
  light.inner_cone_deg = 40.0;  // > outer 30
  const std::string cone_err = validate_light(light);
  check(contains(cone_err, "LightingInnerConeOutOfRange") &&
            contains(cone_err, "id=spot_a"),
        "spot inner over outer named with id");
  light = spot_light();
  light.inner_cone_deg = -5.0;
  check(contains(validate_light(light),
                 "LightingInnerConeOutOfRange"),
        "spot inner negative named");
  light = spot_light();
  light.inner_cone_deg = light.outer_cone_deg;
  check(validate_light(light).empty(),
        "spot hard edge inner==outer valid");
  // Inert fields for a kind are not policed.
  light = sun_light();
  light.range = -100.0;
  light.outer_cone_deg = 500.0;
  check(validate_light(light).empty(),
        "directional inert range/cone ignored");
  check(std::string(light_kind_name(LightKind::Spot)) ==
            "spot",
        "light kind name stable");
}

void test_light_helpers() {
  double dir[3] = {9.0, 9.0, 9.0};
  check(normalized_direction(sun_light(), dir) &&
            near(std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] +
                           dir[2] * dir[2]),
                 1.0) &&
            dir[1] < 0.0,
        "normalized direction unit");
  check(!normalized_direction(point_light("lamp"), dir),
        "point light has no direction");
  Light zero = sun_light();
  zero.direction[0] = zero.direction[1] = zero.direction[2] = 0;
  check(!normalized_direction(zero, dir),
        "zero direction not normalized");
  check(near(spot_penumbra_fraction(spot_light()), 0.5),
        "spot penumbra fraction");
  check(spot_penumbra_fraction(sun_light()) == -1.0,
        "penumbra non-spot sentinel");
  const Light lamp = point_light("lamp");
  check(near(estimate_point_intensity(lamp, 1.0), 10.0) &&
            near(estimate_point_intensity(lamp, 2.0), 2.5),
        "point inverse-square estimate");
  check(estimate_point_intensity(lamp, 15.0) == 0.0 &&
            estimate_point_intensity(lamp, 100.0) == 0.0,
        "point estimate cut at range");
  check(estimate_point_intensity(lamp, -1.0) == -1.0 &&
            estimate_point_intensity(sun_light(), 1.0) == -1.0,
        "estimate caller errors sentinel");
}

void test_shadow_validation() {
  ShadowSettings shadow;
  check(validate_shadow(shadow).empty(), "default shadow valid");
  shadow.resolution = 1000;  // not a power of two
  check(contains(validate_shadow(shadow),
                 "LightingShadowResolutionInvalid"),
        "shadow resolution non-power-of-two named");
  shadow.resolution = 128;
  check(contains(validate_shadow(shadow),
                 "LightingShadowResolutionInvalid"),
        "shadow resolution too small named");
  shadow.resolution = 16384;
  check(contains(validate_shadow(shadow),
                 "LightingShadowResolutionInvalid"),
        "shadow resolution too large named");
  shadow = ShadowSettings{};
  shadow.cascade_count = 0;
  check(contains(validate_shadow(shadow),
                 "LightingShadowCascadeCountInvalid"),
        "cascade count zero named");
  shadow.cascade_count = kMaxCascades + 1;
  check(contains(validate_shadow(shadow),
                 "LightingShadowCascadeCountInvalid"),
        "cascade count over cap named");
  shadow = ShadowSettings{};
  shadow.cascade_lambda = -0.1;
  check(contains(validate_shadow(shadow),
                 "LightingShadowCascadeLambdaOutOfRange"),
        "cascade lambda negative named");
  shadow.cascade_lambda = 1.1;
  check(contains(validate_shadow(shadow),
                 "LightingShadowCascadeLambdaOutOfRange"),
        "cascade lambda over one named");
  shadow.cascade_lambda = kNan;
  check(contains(validate_shadow(shadow),
                 "LightingShadowCascadeLambdaNotFinite"),
        "cascade lambda NaN named");
  shadow = ShadowSettings{};
  shadow.max_distance = 0.0;
  check(contains(validate_shadow(shadow),
                 "LightingShadowDistanceOutOfRange"),
        "shadow distance zero named");
  shadow = ShadowSettings{};
  shadow.depth_bias = -0.001;
  std::string err = validate_shadow(shadow);
  check(contains(err, "LightingShadowBiasOutOfRange") &&
            contains(err, "field=depth_bias"),
        "depth bias negative named with field");
  shadow = ShadowSettings{};
  shadow.depth_bias = kMaxDepthBias + 0.01;
  check(contains(validate_shadow(shadow),
                 "LightingShadowBiasOutOfRange"),
        "depth bias over cap named");
  shadow = ShadowSettings{};
  shadow.normal_bias = kMaxNormalBias + 1.0;
  err = validate_shadow(shadow);
  check(contains(err, "LightingShadowBiasOutOfRange") &&
            contains(err, "field=normal_bias"),
        "normal bias over cap named with field");
  shadow = ShadowSettings{};
  shadow.slope_bias = kNan;
  err = validate_shadow(shadow);
  check(contains(err, "LightingShadowBiasNotFinite") &&
            contains(err, "field=slope_bias"),
        "slope bias NaN named with field");
  // Disabled shadows still validate stored values.
  shadow = ShadowSettings{};
  shadow.enabled = false;
  shadow.resolution = 1000;
  check(contains(validate_shadow(shadow),
                 "LightingShadowResolutionInvalid"),
        "disabled shadow still validated");
  check(std::string(shadow_filter_name(ShadowFilter::Pcss)) ==
            "pcss",
        "shadow filter name stable");
}

void test_cascade_splits() {
  ShadowSettings shadow;
  shadow.cascade_count = 4;
  shadow.cascade_lambda = 0.0;  // uniform
  shadow.max_distance = 200.0;
  const CascadeSplits uniform =
      compute_cascade_splits(shadow, 0.5, 100.5);
  check(uniform.ok() && uniform.splits.size() == 4 &&
            near(uniform.splits[0], 25.5) &&
            near(uniform.splits[3], 100.5),
        "uniform cascade splits");
  shadow.cascade_lambda = 1.0;  // logarithmic
  const CascadeSplits log_splits =
      compute_cascade_splits(shadow, 1.0, 256.0);
  // far clamps to max_distance 200.
  check(log_splits.ok() && near(log_splits.splits[3], 200.0) &&
            log_splits.splits[0] < uniform.splits[0],
        "log splits clamp far to shadow distance");
  bool monotonic = true;
  for (std::size_t i = 1; i < log_splits.splits.size(); ++i)
    if (log_splits.splits[i] <= log_splits.splits[i - 1])
      monotonic = false;
  check(monotonic, "cascade splits strictly increasing");
  shadow.cascade_lambda = 0.5;
  const CascadeSplits blended =
      compute_cascade_splits(shadow, 0.5, 100.5);
  check(blended.ok() && blended.splits[0] > 0.5 &&
            blended.splits[0] < uniform.splits[0] &&
            near(blended.splits[3], 100.5),
        "blended splits between schemes");
  check(contains(compute_cascade_splits(shadow, 10.0, 10.0)
                     .error,
                 "LightingCascadeRangeInvalid"),
        "near==far named");
  check(contains(compute_cascade_splits(shadow, 0.0, 10.0)
                     .error,
                 "LightingCascadeRangeInvalid"),
        "near zero named");
  check(contains(compute_cascade_splits(shadow, 300.0, 400.0)
                     .error,
                 "LightingCascadeRangeInvalid"),
        "near beyond shadow distance named");
  ShadowSettings bad;
  bad.resolution = 1000;
  check(contains(compute_cascade_splits(bad, 0.5, 100.0).error,
                 "LightingShadowResolutionInvalid"),
        "splits refuse invalid shadow settings");
}

void test_lighting_panel() {
  LightingPanel panel;
  panel.lights = {sun_light(), point_light("lamp"),
                  spot_light()};
  check(validate_panel(panel).empty(), "panel valid");
  check(panel.find("sun") != nullptr &&
            panel.find("ghost") == nullptr,
        "panel find");
  LightingPanel dup = panel;
  dup.lights.push_back(point_light("lamp"));
  check(contains(validate_panel(dup),
                 "LightingLightIdDuplicate"),
        "panel duplicate id named");
  LightingPanel many_suns;
  for (std::size_t i = 0; i < kMaxDirectionalLights + 1; ++i) {
    Light sun = sun_light();
    sun.id = "sun_" + std::to_string(i);
    sun.cast_shadow = false;
    many_suns.lights.push_back(sun);
  }
  check(contains(validate_panel(many_suns),
                 "LightingDirectionalCountInvalid"),
        "directional cap named");
  LightingPanel casters;
  for (std::size_t i = 0; i < kMaxShadowCasters + 1; ++i) {
    Light lamp = point_light("lamp_" + std::to_string(i));
    lamp.cast_shadow = true;
    casters.lights.push_back(lamp);
  }
  check(contains(validate_panel(casters),
                 "LightingShadowCasterCountInvalid"),
        "shadow caster cap named");
  LightingPanel bad = panel;
  bad.shadow.cascade_count = 9;
  check(contains(validate_panel(bad),
                 "LightingShadowCascadeCountInvalid"),
        "panel surfaces shadow refusal");
  bad = panel;
  bad.lights[1].range = -1.0;
  check(contains(validate_panel(bad),
                 "LightingRangeOutOfRange"),
        "panel surfaces light refusal");
  bad = panel;
  bad.exposure = 0.0;
  check(contains(validate_panel(bad),
                 "LightingExposureOutOfRange"),
        "exposure zero named");
  bad = panel;
  bad.ambient_color.r = -1.0;
  check(contains(validate_panel(bad),
                 "LightingColorOutOfRange"),
        "ambient color named");
  bad = panel;
  bad.ambient_intensity = kNan;
  check(contains(validate_panel(bad),
                 "LightingAmbientIntensityOutOfRange"),
        "ambient intensity NaN named");
  check(contains(describe_panel(panel), "NOT_VERIFIED") &&
            contains(describe_panel(panel), "lights=3"),
        "panel describe carries NOT_VERIFIED");
}

}  // namespace

int main() {
  test_scene_round_trip();
  test_scene_migration();
  test_scene_integrity();
  test_scene_parse_refusals();
  test_prefab_expand();
  test_prefab_overrides();
  test_prefab_cycles_and_validation();
  test_light_validation();
  test_light_helpers();
  test_shadow_validation();
  test_cascade_splits();
  test_lighting_panel();
  std::printf("editor59 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
