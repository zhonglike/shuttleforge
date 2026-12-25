// Editor core data-layer extension tests (2026-12-25).
// GUI/viewport/gizmo rendering NOT_VERIFIED; data layer only.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/editor/editor_core_ext.h"

using namespace wf::editor_ext;

namespace {
bool near(double a, double b, double eps = 1e-9) {
  return std::fabs(a - b) <= eps;
}
PropertyBag lamp_bag() {
  PropertyBag b;
  b.descs = {{"intensity", FieldType::Float, 0.0, 100.0, false},
             {"enabled", FieldType::Bool, 0, 0, false},
             {"serial", FieldType::String, 0, 0, true}};
  b.values["intensity"] = 10.0;
  b.values["enabled"] = true;
  b.values["serial"] = std::string("L-1");
  return b;
}
}  // namespace

TEST_CASE("hierarchy world transform propagation analytic", "[editor_ext]") {
  Hierarchy h;
  EdError e;
  // Parent at (10,0,0), rotated +90deg about Z, scale 2.
  NodeId parent = h.create("parent", kNoNode,
                           {{10, 0, 0}, {0, 0, 90}, {2, 2, 2}}, &e);
  REQUIRE(e == EdError::None);
  NodeId child = h.create("child", parent, {{1, 0, 0}, {}, {1, 1, 1}}, &e);
  REQUIRE(e == EdError::None);
  auto wp = h.world_position(child);
  REQUIRE(wp.has_value());
  // Local +x scaled by 2 then rotated to +y: (10, 2, 0).
  REQUIRE(near(wp->x, 10.0));
  REQUIRE(near(wp->y, 2.0));
  REQUIRE(near(wp->z, 0.0));
  // Grandchild offset composes through both.
  NodeId grand = h.create("grand", child, {{0, 1, 0}, {}, {1, 1, 1}});
  auto gp = h.world_position(grand);
  REQUIRE(gp.has_value());
  // child world frame: origin (10,2,0), axes rotated 90deg, scale 2.
  // local (0,1,0) -> scaled (0,2,0) -> rotated (-2,0,0) -> (8,2,0).
  REQUIRE(near(gp->x, 8.0));
  REQUIRE(near(gp->y, 2.0));
}

TEST_CASE("hierarchy cycle rename duplicate delete", "[editor_ext]") {
  Hierarchy h;
  NodeId a = h.create("a", kNoNode, {});
  NodeId b = h.create("b", a, {{1, 0, 0}, {}, {1, 1, 1}});
  NodeId c = h.create("c", b, {});
  REQUIRE(h.reparent(a, c) == EdError::CycleRejected);
  REQUIRE(h.reparent(a, a) == EdError::CycleRejected);
  REQUIRE(h.reparent(a, 9999) == EdError::NodeNotFound);
  REQUIRE(h.rename(b, "") == EdError::EmptyName);
  REQUIRE(h.rename(b, "bee") == EdError::None);
  REQUIRE(h.get(b)->name == "bee");
  // Duplicate subtree: fresh ids, structure preserved.
  NodeId a2 = h.duplicate(a);
  REQUIRE(a2 != kNoNode);
  REQUIRE(a2 != a);
  REQUIRE(h.get(a2)->name == "a copy");
  REQUIRE(h.subtree(a2).size() == 3);
  REQUIRE(h.size() == 6);
  // Delete original subtree.
  auto removed = h.remove_subtree(a);
  REQUIRE(removed.size() == 3);
  REQUIRE(h.size() == 3);
  REQUIRE(!h.contains(b));
  // Invalid transform rejected by name.
  Node bad; bad.name = "bad"; bad.transform.scale = {0, 1, 1};
  REQUIRE(h.add(bad) == EdError::InvalidTransform);
}

TEST_CASE("selection single additive toggle box prune", "[editor_ext]") {
  Hierarchy h;
  NodeId a = h.create("a", kNoNode, {});
  NodeId b = h.create("b", kNoNode, {});
  NodeId c = h.create("c", kNoNode, {});
  Selection sel;
  sel.select_single(a);
  sel.add(b);
  REQUIRE(sel.ids.size() == 2);
  REQUIRE(sel.primary == b);
  sel.toggle(a);
  REQUIRE(sel.ids == std::set<NodeId>{b});
  sel.toggle(c);
  REQUIRE(sel.ids.size() == 2);
  // Box select, reverse drag direction, non-additive.
  std::map<NodeId, std::pair<double, double>> pts{
      {a, {10, 10}}, {b, {50, 50}}, {c, {90, 90}}};
  sel.box_select(pts, 60, 60, 0, 0, false);
  REQUIRE(sel.ids == std::set<NodeId>({a, b}));
  sel.box_select(pts, 80, 80, 100, 100, true);
  REQUIRE(sel.ids.size() == 3);
  h.remove_subtree(b);
  sel.prune(h);
  REQUIRE(sel.ids == std::set<NodeId>({a, c}));
}

TEST_CASE("command stack merge undo redo dirty save point", "[editor_ext]") {
  CommandStack stack(4);
  int value = 0;
  auto set_cmd = [&](int to, const char* key) {
    int from = value;
    return EditCommand{"set", key,
                       [&value, to] { value = to; },
                       [&value, from] { value = from; }};
  };
  REQUIRE(!stack.dirty());
  // Drag: three merged edits = one undo step back to start.
  stack.execute(set_cmd(1, "drag"));
  stack.execute(set_cmd(2, "drag"));
  stack.execute(set_cmd(3, "drag"));
  REQUIRE(value == 3);
  REQUIRE(stack.depth() == 1);
  REQUIRE(stack.dirty());
  REQUIRE(stack.undo() == EdError::None);
  REQUIRE(value == 0);
  REQUIRE(!stack.dirty());  // back at save point
  REQUIRE(stack.redo() == EdError::None);
  REQUIRE(value == 3);
  stack.mark_saved();
  REQUIRE(!stack.dirty());
  // Undo then a fresh edit truncates redo + invalidates save point.
  REQUIRE(stack.undo() == EdError::None);
  stack.execute(set_cmd(7, ""));
  REQUIRE(stack.redo() == EdError::NothingToRedo);
  REQUIRE(stack.dirty());
  REQUIRE(stack.undo() == EdError::None);
  REQUIRE(value == 0);
  REQUIRE(stack.dirty());  // saved state unreachable, still dirty
  stack.mark_saved();
  REQUIRE(!stack.dirty());
  // Capacity eviction drops oldest.
  for (int i = 1; i <= 6; ++i) stack.execute(set_cmd(i * 10, ""));
  REQUIRE(stack.size() == 4);
  REQUIRE(value == 60);
  for (int i = 0; i < 4; ++i) REQUIRE(stack.undo() == EdError::None);
  REQUIRE(stack.undo() == EdError::NothingToUndo);
}

TEST_CASE("property reflection validation and batch edit", "[editor_ext]") {
  PropertyBag a = lamp_bag(), b = lamp_bag();
  b.descs.push_back({"extra", FieldType::Int, 0, 5, false});
  REQUIRE(a.set("intensity", 50.0) == EdError::None);
  REQUIRE(a.set("intensity", 101.0) == EdError::OutOfRange);
  REQUIRE(a.set("intensity", std::int64_t{5}) == EdError::TypeMismatch);
  REQUIRE(a.set("serial", std::string("X")) == EdError::ReadOnlyField);
  REQUIRE(a.set("nope", 1.0) == EdError::FieldNotFound);
  auto common = common_fields({&a, &b});
  REQUIRE(common.size() == 3);  // "extra" excluded
  // Transactional batch: one bag rejects -> neither changes.
  b.descs[0].max_value = 40.0;
  REQUIRE(batch_set({&a, &b}, "intensity", 60.0) == EdError::OutOfRange);
  REQUIRE(std::get<double>(a.values["intensity"]) == 50.0);
  REQUIRE(batch_set({&a, &b}, "intensity", 30.0) == EdError::None);
  REQUIRE(std::get<double>(a.values["intensity"]) == 30.0);
  REQUIRE(std::get<double>(b.values["intensity"]) == 30.0);
}

TEST_CASE("prefab instantiate overrides apply revert diff", "[editor_ext]") {
  PrefabLibrary lib;
  PrefabDef def;
  def.name = "lamp_post";
  PrefabNode root; root.name = "post"; root.props = lamp_bag();
  PrefabNode head; head.name = "head"; head.parent_index = 0;
  head.transform.pos = {0, 3, 0}; head.props = lamp_bag();
  def.nodes = {root, head};
  REQUIRE(lib.define(def) == EdError::None);
  REQUIRE(lib.define(def) == EdError::DuplicateId);

  Hierarchy h;
  NodeId anchor = h.create("anchor", kNoNode, {{5, 0, 0}, {}, {1, 1, 1}});
  PrefabInstance inst;
  // Bad override: transactional, nothing created.
  REQUIRE(lib.instantiate("lamp_post", h, anchor,
                          {{"head.intensity", 999.0}}, inst) ==
          EdError::OutOfRange);
  REQUIRE(h.size() == 1);
  REQUIRE(lib.instantiate("lamp_post", h, anchor,
                          {{"head.intensity", 42.0},
                           {"ghost.intensity", 1.0}}, inst) ==
          EdError::OverrideTargetMissing);
  REQUIRE(h.size() == 1);
  REQUIRE(lib.instantiate("missing", h, anchor, {}, inst) ==
          EdError::PrefabNotFound);

  REQUIRE(lib.instantiate("lamp_post", h, anchor,
                          {{"head.intensity", 42.0}}, inst) ==
          EdError::None);
  REQUIRE(h.size() == 3);
  NodeId head_id = inst.by_template_name["head"];
  REQUIRE(std::get<double>(h.get(head_id)->props.values["intensity"]) ==
          42.0);
  auto wp = h.world_position(head_id);
  REQUIRE(wp.has_value());
  REQUIRE(near(wp->x, 5.0));
  REQUIRE(near(wp->y, 3.0));
  // Diff sees exactly the override.
  auto d = lib.diff(inst, h);
  REQUIRE(d.size() == 1);
  REQUIRE(std::get<double>(d["head.intensity"]) == 42.0);
  // Revert restores template value.
  REQUIRE(lib.revert_overrides(inst, h) == EdError::None);
  REQUIRE(std::get<double>(h.get(head_id)->props.values["intensity"]) ==
          10.0);
  REQUIRE(lib.diff(inst, h).empty());
  // Edit live, apply back to template, new instance inherits.
  h.get(head_id)->props.values["intensity"] = 77.0;
  REQUIRE(lib.apply_overrides(inst, h) == EdError::None);
  PrefabInstance inst2;
  REQUIRE(lib.instantiate("lamp_post", h, anchor, {}, inst2) ==
          EdError::None);
  REQUIRE(std::get<double>(
              h.get(inst2.by_template_name["head"])
                  ->props.values["intensity"]) == 77.0);
}

TEST_CASE("scene serialization envelope roundtrip hash", "[editor_ext]") {
  Hierarchy h;
  NodeId a = h.create("root", kNoNode, {{1, 2, 3}, {0, 45, 0}, {2, 1, 1}});
  Node child;
  child.name = "lamp";
  child.parent = a;
  child.transform.pos = {0, 3, 0};
  child.props = lamp_bag();
  child.prefab_source = "lamp_post";
  child.prefab_node = "head";
  REQUIRE(h.add(child) == EdError::None);

  std::string bytes = pack_scene(h, "test_scene");
  Hierarchy back;
  std::string name;
  REQUIRE(unpack_scene(bytes, back, &name) == EdError::None);
  REQUIRE(name == "test_scene");
  REQUIRE(back.size() == h.size());
  REQUIRE(back.next_id() == h.next_id());
  // Re-pack is byte-identical -> hash roundtrip stable.
  std::string bytes2 = pack_scene(back, "test_scene");
  REQUIRE(bytes2 == bytes);
  REQUIRE(fnv1a64(bytes2) == fnv1a64(bytes));
  const Node* lamp = nullptr;
  for (const auto& [id, n] : back.nodes())
    if (n.name == "lamp") lamp = &n;
  REQUIRE(lamp != nullptr);
  REQUIRE(lamp->parent == a);
  REQUIRE(lamp->prefab_source == "lamp_post");
  REQUIRE(std::get<double>(lamp->props.values.at("intensity")) == 10.0);
  REQUIRE(std::get<std::string>(lamp->props.values.at("serial")) == "L-1");
  REQUIRE(lamp->props.desc("serial")->read_only);
  // Tampered bytes rejected, target untouched.
  std::string bad = bytes;
  bad[bad.size() - 1] = static_cast<char>(bad.back() ^ 0xFF);
  Hierarchy untouched;
  REQUIRE(unpack_scene(bad, untouched) == EdError::BadSceneDocument);
  REQUIRE(untouched.size() == 0);
  REQUIRE(unpack_scene("not a scene", untouched) ==
          EdError::BadSceneDocument);
}
