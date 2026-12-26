// Fifty-fifth cut: editor step 5 data layers -- viewport
// orbit camera (orbit/pan/zoom, pitch+distance clamping,
// gizmo modes + deterministic deltas), Outliner drag
// reorder (state machine, drop into own descendant /
// locked refusals, move descriptor + stale apply),
// Details edit writeback to document + ECS mirror with
// undo/redo stack (validation, typed restore, stale /
// invalidated / eviction named), Content Browser import
// queue over Model Forge pack manifest data (state
// machine, manifest field validation, failure isolation,
// ready != imported). Own main, single TU, header-only.
// Real-window GUI / real GPU / real import NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall -Wextra
//   tests/test_editor55.cpp -o /tmp/t55editor
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "weftforge/editor/editor_content_import55.h"
#include "weftforge/editor/editor_details_writeback55.h"
#include "weftforge/editor/editor_outliner_drag55.h"
#include "weftforge/editor/editor_viewport_camera55.h"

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

using namespace wf::editor;

// ---- camera + gizmo ------------------------------------------
void test_camera() {
  using namespace camera55;
  check(!kRealWindowVerified && !kRealGpuVerified,
        "camera55 not verified flags");
  OrbitCamera c;
  check(validate_camera(c).empty(), "default camera valid");
  const DVec3 eye = eye_position(c);
  check(near(eye.x, 0) && near(eye.y, 0) && near(eye.z, 10),
        "eye at target+(0,0,d)");
  check(near(forward_dir(c).z, -1) && near(right_dir(c).x, 1) &&
            near(up_dir(c).y, 1),
        "basis at yaw0 pitch0");
  // Orbit 90deg yaw: eye on +X.
  auto r = orbit(c, 360.0, 0.0);  // 360px * 0.25 = 90deg
  check(r.ok() && near(c.yaw_deg, 90.0), "orbit yaw 90");
  check(near(eye_position(c).x, 10.0, 1e-9) &&
            near(eye_position(c).z, 0.0, 1e-9),
        "eye on +X after yaw90");
  // Yaw wraps past 180.
  r = orbit(c, 720.0, 0.0);  // +180 -> 270 wraps to -90
  check(r.ok() && near(c.yaw_deg, -90.0), "yaw wraps");
  check(near(wrap_degrees(180.0), 180.0) &&
            near(wrap_degrees(-180.0), 180.0) &&
            near(wrap_degrees(540.0), 180.0),
        "wrap boundaries");
  // Pitch clamps and reports.
  r = orbit(c, 0.0, 10000.0);
  check(r.ok() && r.clamped && near(c.pitch_deg, 89.0),
        "pitch clamped high reported");
  r = orbit(c, 0.0, -10000.0);
  check(r.ok() && r.clamped && near(c.pitch_deg, -89.0),
        "pitch clamped low reported");
  // Non-finite input refused, state untouched.
  const double yaw_before = c.yaw_deg;
  r = orbit(c, std::numeric_limits<double>::quiet_NaN(), 0.0);
  check(contains(r.error, "CameraOrbitInputInvalid") &&
            c.yaw_deg == yaw_before,
        "orbit NaN refused untouched");
  // Pan: exact world-per-pixel at target depth.
  OrbitCamera p;
  r = pan(p, 100.0, 50.0, 1000.0, 45.0);
  const double wpp = 20.0 * std::tan(45.0 * kPi / 360.0) / 1000.0;
  check(r.ok() && near(p.target.x, -100.0 * wpp) &&
            near(p.target.y, 50.0 * wpp) && near(p.target.z, 0),
        "pan exact offset");
  check(contains(pan(p, 1, 1, 0.0).error,
                 "CameraPanInputInvalid"),
        "pan bad viewport named");
  check(contains(pan(p, 1, 1, 100.0, 180.0).error,
                 "CameraPanInputInvalid"),
        "pan bad fov named");
  // Zoom in/out and distance clamping.
  OrbitCamera z;
  r = zoom(z, 1.0);
  check(r.ok() && !r.clamped &&
            near(z.distance, 10.0 * std::exp(-0.1)),
        "zoom one notch");
  r = zoom(z, 1000.0);
  check(r.ok() && r.clamped &&
            near(z.distance, z.min_distance),
        "zoom clamps at min distance");
  r = zoom(z, -1000.0);
  check(r.ok() && r.clamped &&
            near(z.distance, z.max_distance),
        "zoom clamps at max distance");
  check(contains(zoom(z, 1001.0).error,
                 "CameraZoomInputInvalid"),
        "zoom huge steps named");
  // Dolly / focus / frame.
  OrbitCamera f;
  r = dolly_to(f, 0.001);
  check(r.ok() && r.clamped && near(f.distance, 0.1),
        "dolly clamps to min");
  check(contains(dolly_to(f, -1.0).error,
                 "CameraDollyInputInvalid"),
        "dolly negative named");
  r = focus(f, {1.0, 2.0, 3.0}, 5.0);
  check(r.ok() && near(f.target.x, 1) && near(f.distance, 5),
        "focus sets target+distance");
  r = focus(f, {4.0, 5.0, 6.0});
  check(r.ok() && near(f.distance, 5.0),
        "focus keeps distance");
  check(contains(focus(f, {std::numeric_limits<double>::infinity(),
                           0, 0})
                     .error,
                 "CameraTargetNotFinite"),
        "focus inf target named");
  r = frame_bounds(f, {0, 0, 0}, 2.0, 90.0);
  check(r.ok() && near(f.distance, 2.0 / std::sin(kPi / 4.0)),
        "frame bounds distance");
  f.max_distance = 3.0;
  r = frame_bounds(f, {0, 0, 0}, 100.0, 45.0);
  check(r.ok() && r.clamped && near(f.distance, 3.0),
        "frame too large clamps reported");
  check(contains(frame_bounds(f, {0, 0, 0}, 0.0).error,
                 "CameraFrameInputInvalid"),
        "frame zero radius named");
  // Invalid state refused by every op, named.
  OrbitCamera bad;
  bad.distance = 0.01;  // below min
  check(contains(validate_camera(bad),
                 "CameraDistanceOutOfRange"),
        "distance out of range named");
  check(contains(orbit(bad, 1, 1).error,
                 "CameraDistanceOutOfRange"),
        "op on invalid camera refused");
  bad = OrbitCamera{};
  bad.max_pitch_deg = 90.0;
  check(contains(validate_camera(bad),
                 "CameraPitchLimitInvalid"),
        "pitch limit 90 invalid");
  bad = OrbitCamera{};
  bad.pitch_deg = 95.0;
  check(contains(validate_camera(bad), "CameraPitchOutOfRange"),
        "pitch out of range named");
  // Determinism: same op sequence, bit-identical result.
  OrbitCamera a, b;
  for (int i = 0; i < 50; ++i) {
    (void)orbit(a, 3.7, -1.2);
    (void)orbit(b, 3.7, -1.2);
    (void)zoom(a, 0.3);
    (void)zoom(b, 0.3);
    (void)pan(a, 2.0, 5.0, 720.0);
    (void)pan(b, 2.0, 5.0, 720.0);
  }
  check(a.yaw_deg == b.yaw_deg && a.pitch_deg == b.pitch_deg &&
            a.distance == b.distance &&
            a.target.x == b.target.x &&
            a.target.y == b.target.y,
        "camera ops deterministic");

  // Gizmo modes + deltas.
  GizmoState g;
  GizmoTransform t;
  check(std::string(gizmo_mode_name(GizmoMode::Translate)) ==
                "translate" &&
            std::string(gizmo_mode_name(GizmoMode::None)) ==
                "none",
        "gizmo mode names");
  auto gr = apply_gizmo_delta(g, t, {1, 0, 0});
  check(contains(gr.error, "GizmoModeNone"),
        "gizmo none refused");
  (void)set_gizmo_mode(g, GizmoMode::Translate);
  gr = apply_gizmo_delta(g, t, {1, 0, 0});
  check(contains(gr.error, "GizmoNoSelection"),
        "gizmo no selection refused");
  (void)set_gizmo_selection(g, true);
  gr = apply_gizmo_delta(g, t, {1.5, -2.0, 0.25});
  check(gr.ok() && near(gr.transform.position.x, 1.5) &&
            near(gr.transform.position.y, -2.0),
        "gizmo translate applies");
  GizmoAxisMask x_only{true, false, false};
  gr = apply_gizmo_delta(g, t, {1.0, 9.0, 9.0}, x_only);
  check(gr.ok() && near(gr.transform.position.x, 1.0) &&
            near(gr.transform.position.y, 0.0),
        "gizmo axis mask");
  check(contains(apply_gizmo_delta(g, t, {1, 0, 0},
                                   {false, false, false})
                     .error,
                 "GizmoAxisMaskEmpty"),
        "gizmo empty mask named");
  (void)set_gizmo_mode(g, GizmoMode::Rotate);
  t.rotation_deg = {170.0, 0.0, -170.0};
  gr = apply_gizmo_delta(g, t, {20.0, 45.0, -20.0});
  check(gr.ok() && near(gr.transform.rotation_deg.x, -170.0) &&
            near(gr.transform.rotation_deg.y, 45.0) &&
            near(gr.transform.rotation_deg.z, 170.0),
        "gizmo rotate wraps");
  (void)set_gizmo_mode(g, GizmoMode::Scale);
  t.scale = {2.0, 1.0, 1.0};
  gr = apply_gizmo_delta(g, t, {0.5, -0.5, -2.0});
  check(gr.ok() && near(gr.transform.scale.x, 3.0) &&
            near(gr.transform.scale.y, 0.5) &&
            near(gr.transform.scale.z, kGizmoMinScale) &&
            gr.clamped,
        "gizmo scale multiplies with floor");
  check(g.mode_changes == 3, "gizmo mode changes counted");
  check(contains(describe_camera(c, g), "NOT_VERIFIED"),
        "describe camera not verified");
}

// ---- Outliner drag --------------------------------------------
std::vector<drag55::OutlinerNode> make_tree() {
  using drag55::OutlinerNode;
  return {{1, 0, "A", "Actor", false, false},
          {2, 0, "B", "Actor", false, false},
          {3, 0, "C", "Actor", false, false},
          {4, 1, "A1", "Actor", false, false},
          {5, 1, "A2", "Actor", false, false},
          {6, 2, "B1", "Actor", false, false}};
}
void test_drag() {
  using namespace drag55;
  check(!kRealWindowVerified, "drag55 not verified flag");
  const auto tree = make_tree();
  check(validate_tree(tree).empty(), "tree valid");
  auto bad = tree;
  bad.push_back(bad[0]);
  check(contains(validate_tree(bad), "OutlinerDuplicateNodeId"),
        "duplicate id named");
  bad = tree;
  bad[0].id = 0;
  check(contains(validate_tree(bad), "OutlinerNodeIdZero"),
        "id zero named");
  bad = tree;
  bad[3].parent = 99;
  check(contains(validate_tree(bad), "OutlinerParentMissing"),
        "parent missing named");
  bad = tree;
  bad[0].parent = 1;
  check(contains(validate_tree(bad), "OutlinerSelfParent"),
        "self parent named");
  bad = tree;
  bad[0].parent = 4;  // A under A1: cycle
  check(contains(validate_tree(bad), "OutlinerCycle"),
        "cycle named");
  check(is_descendant(tree, 4, 1) &&
            !is_descendant(tree, 1, 4) &&
            !is_descendant(tree, 1, 1),
        "descendant checks");

  // Reorder within root: C before A.
  auto plan = plan_move(tree, 3, 1, DropPosition::Before);
  check(plan.ok() && plan.move.old_index == 2 &&
            plan.move.new_index == 0 &&
            !plan.move.parent_changed && !plan.move.noop,
        "plan C before A");
  auto applied = apply_move(tree, plan.move);
  check(applied.ok() &&
            sibling_ids(applied.nodes, 0) ==
                std::vector<std::uint64_t>({3, 1, 2}),
        "apply C before A order");
  check(validate_tree(applied.nodes).empty(),
        "tree still valid after move");
  // A after B.
  plan = plan_move(tree, 1, 2, DropPosition::After);
  check(plan.ok() && plan.move.new_index == 1,
        "plan A after B index");
  applied = apply_move(tree, plan.move);
  check(sibling_ids(applied.nodes, 0) ==
            std::vector<std::uint64_t>({2, 1, 3}),
        "apply A after B order");
  // Reparent: C inside A (appended after A1,A2).
  plan = plan_move(tree, 3, 1, DropPosition::Inside);
  check(plan.ok() && plan.move.parent_changed &&
            plan.move.new_parent == 1 &&
            plan.move.new_index == 2,
        "plan C inside A");
  applied = apply_move(tree, plan.move);
  check(applied.ok() &&
            sibling_ids(applied.nodes, 0) ==
                std::vector<std::uint64_t>({1, 2}) &&
            sibling_ids(applied.nodes, 1) ==
                std::vector<std::uint64_t>({4, 5, 3}),
        "apply C inside A");
  // Move out: B1 before A (to root).
  plan = plan_move(tree, 6, 1, DropPosition::Before);
  check(plan.ok() && plan.move.old_parent == 2 &&
            plan.move.new_parent == 0 &&
            plan.move.new_index == 0,
        "plan B1 to root");
  // No-ops: B before C, A2 inside A (already last child).
  plan = plan_move(tree, 2, 3, DropPosition::Before);
  check(plan.ok() && plan.move.noop, "B before C noop");
  applied = apply_move(tree, plan.move);
  check(applied.ok() &&
            sibling_ids(applied.nodes, 0) ==
                std::vector<std::uint64_t>({1, 2, 3}),
        "noop apply unchanged");
  plan = plan_move(tree, 5, 1, DropPosition::Inside);
  check(plan.ok() && plan.move.noop, "A2 inside A noop");
  // Illegal drops.
  check(contains(plan_move(tree, 1, 1, DropPosition::Inside)
                     .error,
                 "OutlinerDropOnSelf"),
        "drop on self named");
  check(contains(plan_move(tree, 1, 4, DropPosition::Inside)
                     .error,
                 "OutlinerDropIntoOwnDescendant"),
        "drop into descendant named");
  check(contains(plan_move(tree, 1, 4, DropPosition::Before)
                     .error,
                 "OutlinerDropIntoOwnDescendant"),
        "drop before descendant named");
  check(contains(plan_move(tree, 1, 5, DropPosition::After)
                     .error,
                 "OutlinerDropIntoOwnDescendant"),
        "drop after descendant named");
  check(contains(plan_move(tree, 99, 1, DropPosition::After)
                     .error,
                 "OutlinerDragNodeMissing"),
        "drag missing named");
  check(contains(plan_move(tree, 1, 99, DropPosition::After)
                     .error,
                 "OutlinerDropTargetMissing"),
        "target missing named");
  auto locked = tree;
  locked[1].locked = true;  // B locked
  check(contains(plan_move(locked, 2, 1, DropPosition::After)
                     .error,
                 "OutlinerDragLockedNode"),
        "drag locked named");
  check(contains(plan_move(locked, 3, 2, DropPosition::Inside)
                     .error,
                 "OutlinerDropIntoLockedParent"),
        "drop into locked parent named");
  check(plan_move(locked, 6, 1, DropPosition::Before).ok(),
        "move out of locked parent allowed");
  // Stale descriptor: revision + tree changed.
  plan = plan_move(tree, 3, 1, DropPosition::Before, 7);
  check(contains(apply_move(tree, plan.move, 8).error,
                 "OutlinerMoveStaleRevision"),
        "stale revision named");
  check(apply_move(tree, plan.move, 7).ok(),
        "matching revision applies");
  auto changed = tree;
  changed[2].parent = 2;  // C moved elsewhere meanwhile
  check(contains(apply_move(changed, plan.move).error,
                 "OutlinerMoveStale"),
        "stale tree named");

  // State machine.
  OutlinerDrag drag;
  check(contains(drag.hover(1, DropPosition::After),
                 "OutlinerDragNotActive"),
        "hover idle named");
  check(contains(drag.drop().error, "OutlinerDragNotActive"),
        "drop idle named");
  check(contains(drag.cancel(), "OutlinerDragNotActive"),
        "cancel idle named");
  check(contains(drag.begin(tree, 99), "OutlinerDragNodeMissing"),
        "begin missing named");
  check(contains(drag.begin(locked, 2),
                 "OutlinerDragLockedNode"),
        "begin locked named");
  check(drag.begin(tree, 1, 3).empty() && drag.dragging(),
        "begin drag A");
  check(contains(drag.begin(tree, 2),
                 "OutlinerDragAlreadyActive"),
        "begin twice named");
  check(contains(drag.drop().error, "OutlinerDropNoTarget") &&
            drag.dragging(),
        "drop no target stays dragging");
  check(contains(drag.hover(4, DropPosition::Inside),
                 "OutlinerDropIntoOwnDescendant") &&
            !drag.hover_legal(),
        "hover descendant illegal");
  check(contains(drag.drop().error,
                 "OutlinerDropIntoOwnDescendant") &&
            drag.dragging(),
        "illegal drop stays dragging");
  check(drag.hover(3, DropPosition::After).empty() &&
            drag.hover_legal(),
        "hover legal after illegal");
  const DropResult dropped = drag.drop();
  check(dropped.ok() && dropped.move.dragged_id == 1 &&
            dropped.move.new_index == 2 &&
            dropped.move.tree_revision == 3 &&
            !drag.dragging(),
        "drop produces descriptor, back to idle");
  check(drag.begin(tree, 3).empty() && drag.cancel().empty() &&
            !drag.dragging(),
        "cancel returns to idle");
  check(contains(describe_move(dropped.move), "NOT_VERIFIED"),
        "describe move not verified");
}

// ---- Details writeback + undo ---------------------------------
SceneObject make_object() {
  SceneObject obj;
  obj.id = ObjectId{7, 1};
  obj.name = "Crate";
  obj.transform.position = {0.0f, 1.0f, 0.0f};
  MaterialComponent mat;
  mat.metallic = 0.2f;
  mat.roughness = 0.8f;
  obj.components.material = mat;
  CameraComponent cam;
  cam.fov_y_degrees = 45.0f;
  cam.near_plane = 0.1f;
  cam.far_plane = 100.0f;
  obj.components.camera = cam;
  return obj;
}
void test_writeback() {
  using namespace writeback55;
  check(!kRealWindowVerified, "writeback55 not verified flag");
  SceneObject obj = make_object();
  wf::ecs::World world;
  check(register_writeback_components(world).empty(),
        "register mirror components");
  check(register_writeback_components(world).empty(),
        "register mirror idempotent");
  const wf::ecs::Entity entity = world.create();

  DetailsUndoStack stack;
  check(contains(stack.undo(obj, &world, entity).error,
                 "UndoStackEmpty"),
        "undo empty named");
  check(contains(stack.redo(obj, &world, entity).error,
                 "RedoStackEmpty"),
        "redo empty named");

  auto r = stack.apply_edit(obj, &world, entity, "Transform",
                            "Location", "1.5,2.5,-3");
  check(r.ok() && r.mirrored_to_ecs &&
            obj.transform.position.x == 1.5f &&
            obj.transform.position.z == -3.0f,
        "edit location committed");
  const wf::Transform* ecs_t = world.get<wf::Transform>(entity);
  check(ecs_t != nullptr && ecs_t->position.x == 1.5f &&
            ecs_t->position.y == 2.5f,
        "ecs transform mirrored");
  const EcsActorMirror* actor =
      world.get<EcsActorMirror>(entity);
  check(actor != nullptr && actor->name == "Crate",
        "ecs actor mirrored");
  r = stack.apply_edit(obj, &world, entity, "Actor", "Name",
                       "Barrel");
  check(r.ok() && obj.name == "Barrel" &&
            world.get<EcsActorMirror>(entity)->name == "Barrel",
        "edit name mirrored");
  r = stack.apply_edit(obj, &world, entity, "Material",
                       "Metallic", "0.9");
  check(r.ok() &&
            world.get<EcsMaterialMirror>(entity)->metallic ==
                0.9f,
        "edit metallic mirrored");
  r = stack.apply_edit(obj, &world, entity, "Camera",
                       "FovYDegrees", "60");
  check(r.ok() &&
            world.get<EcsCameraMirror>(entity)->fov_y_degrees ==
                60.0f,
        "edit fov mirrored");
  check(stack.undo_depth() == 4, "undo depth tracks edits");

  // Validation refusals leave object + stack untouched.
  const std::size_t depth = stack.undo_depth();
  check(contains(stack.apply_edit(obj, &world, entity,
                                  "Material", "Metallic", "1.5")
                     .error,
                 "DetailsFieldOutOfRange"),
        "metallic range named");
  check(contains(stack.apply_edit(obj, &world, entity, "Actor",
                                  "Kind", "Camera")
                     .error,
                 "DetailsFieldReadOnly"),
        "read-only field named");
  check(contains(stack.apply_edit(obj, &world, entity, "Actor",
                                  "Nope", "x")
                     .error,
                 "DetailsUnknownField"),
        "unknown field named");
  check(contains(stack.apply_edit(obj, &world, entity,
                                  "Transform", "Location",
                                  "1,2")
                     .error,
                 "DetailsFieldTypeInvalid"),
        "vec3 shape named");
  check(contains(stack.apply_edit(obj, &world, entity, "Camera",
                                  "FarPlane", "0.05")
                     .error,
                 "DetailsCameraPlanesInvalid"),
        "camera planes cross-field named");
  check(obj.components.camera->far_plane == 100.0f,
        "cross-field refusal untouched");
  check(contains(stack.apply_edit(obj, &world, entity,
                                  "Transform", "Scale", "1,0,1")
                     .error,
                 "DetailsScaleZeroComponent"),
        "zero scale named");
  check(contains(stack.apply_edit(obj, &world, entity,
                                  "Transform", "RotationQuat",
                                  "0,0,0,0")
                     .error,
                 "DetailsRotationQuatZero"),
        "zero quat named");
  check(contains(stack.apply_edit(obj, &world, entity, "Actor",
                                  "Name", "")
                     .error,
                 "DetailsNameEmpty"),
        "empty name named");
  check(stack.undo_depth() == depth,
        "refusals do not push undo");
  // Quat normalizes.
  r = stack.apply_edit(obj, &world, entity, "Transform",
                       "RotationQuat", "0,0,0,2");
  check(r.ok() && obj.transform.rotation.w == 1.0f,
        "quat normalized on writeback");
  (void)stack.undo(obj, &world, entity);

  // Absent component / locked / dead entity / unregistered.
  SceneObject bare;
  bare.id = ObjectId{7, 2};
  bare.name = "Bare";
  check(contains(stack.apply_edit(bare, nullptr,
                                  wf::ecs::kNullEntity,
                                  "Material", "Metallic", "0.5")
                     .error,
                 "DetailsComponentAbsent"),
        "absent material named");
  SceneObject locked_obj = make_object();
  locked_obj.locked = true;
  check(contains(stack.apply_edit(locked_obj, nullptr,
                                  wf::ecs::kNullEntity, "Actor",
                                  "Name", "X")
                     .error,
                 "DetailsObjectLocked"),
        "locked object named");
  wf::ecs::World world2;
  const wf::ecs::Entity e2 = world2.create();
  const std::string name_before = obj.name;
  check(contains(stack.apply_edit(obj, &world2, e2, "Actor",
                                  "Name", "Nope")
                     .error,
                 "DetailsMirrorUnregistered"),
        "unregistered mirror named");
  check(obj.name == name_before,
        "unregistered mirror leaves document untouched");
  const wf::ecs::Entity dead = world.create();
  (void)world.destroy(dead);
  check(contains(stack.apply_edit(obj, &world, dead, "Actor",
                                  "Name", "Nope")
                     .error,
                 "DetailsEcsEntityStale"),
        "dead entity named");
  check(obj.name == name_before,
        "dead entity leaves document untouched");
  // Document-only edit is honest about not mirroring.
  r = stack.apply_edit(obj, nullptr, wf::ecs::kNullEntity,
                       "Actor", "Hidden", "true");
  check(r.ok() && !r.mirrored_to_ecs && obj.hidden,
        "document-only edit not faked as mirrored");
  (void)stack.undo(obj, nullptr, wf::ecs::kNullEntity);
  check(!obj.hidden, "undo hidden");

  // Undo/redo round trip with typed precision.
  DetailsUndoStack s2;
  SceneObject o2 = make_object();
  r = s2.apply_edit(o2, nullptr, wf::ecs::kNullEntity,
                    "Transform", "Location",
                    "1.23456789,0,0");
  check(r.ok(), "precision edit ok");
  const float exact = o2.transform.position.x;
  check(s2.undo(o2, nullptr, wf::ecs::kNullEntity).ok() &&
            o2.transform.position.x == 0.0f,
        "undo restores old position");
  check(s2.redo(o2, nullptr, wf::ecs::kNullEntity).ok() &&
            o2.transform.position.x == exact,
        "redo restores exact float, not display string");
  // Stale field: outside edit blocks undo, record stays.
  o2.transform.position.x = 9.0f;
  check(contains(s2.undo(o2, nullptr, wf::ecs::kNullEntity)
                     .error,
                 "UndoStaleFieldValue") &&
            s2.undo_depth() == 1,
        "undo stale named, record kept");
  o2.transform.position.x = exact;
  // Wrong object.
  SceneObject other = make_object();
  other.id = ObjectId{7, 99};
  check(contains(s2.undo(other, nullptr, wf::ecs::kNullEntity)
                     .error,
                 "UndoObjectMismatch"),
        "undo wrong object named");
  check(s2.undo(o2, nullptr, wf::ecs::kNullEntity).ok(),
        "undo after stale fix");
  // New edit invalidates redo by name.
  (void)s2.apply_edit(o2, nullptr, wf::ecs::kNullEntity,
                      "Actor", "Name", "New");
  check(contains(s2.redo(o2, nullptr, wf::ecs::kNullEntity)
                     .error,
                 "RedoInvalidatedByNewEdit"),
        "redo invalidated named");
  // Capacity eviction.
  DetailsUndoStack s3(2);
  SceneObject o3 = make_object();
  (void)s3.apply_edit(o3, nullptr, wf::ecs::kNullEntity,
                      "Actor", "Name", "One");
  (void)s3.apply_edit(o3, nullptr, wf::ecs::kNullEntity,
                      "Actor", "Name", "Two");
  r = s3.apply_edit(o3, nullptr, wf::ecs::kNullEntity, "Actor",
                    "Name", "Three");
  check(r.ok() && r.evicted_oldest && s3.evicted_count() == 1 &&
            s3.undo_depth() == 2,
        "capacity eviction reported");
  check(s3.undo(o3, nullptr, wf::ecs::kNullEntity).ok() &&
            o3.name == "Two",
        "undo within retained history");
  check(s3.undo(o3, nullptr, wf::ecs::kNullEntity).ok() &&
            o3.name == "One",
        "undo to oldest retained");
  check(contains(s3.undo(o3, nullptr, wf::ecs::kNullEntity)
                     .error,
                 "UndoStackEmpty"),
        "undo past evicted history named");
  DetailsUndoStack s0(0);
  check(contains(s0.apply_edit(o3, nullptr,
                               wf::ecs::kNullEntity, "Actor",
                               "Name", "X")
                     .error,
                 "UndoStackCapacityZero"),
        "zero capacity named");
  check(contains(describe_edit(r), "NOT_VERIFIED"),
        "describe edit not verified");
}

// ---- Content import queue -------------------------------------
import55::PackManifest good_manifest(
    const std::string& name = "crate_pack") {
  import55::PackManifest m;
  m.format = "wmfproj";
  m.schema_version = "wmf.project.v1";
  m.project_name = name;
  m.content_sha256 = std::string(64, 'a');
  m.producer_name = "WEFT MODEL FORGE";
  m.producer_version = "1.0";
  m.entry_count = 3;
  m.project_bytes = 4096;
  m.content_hash_verified = true;
  m.formal_assets_present = 0;
  return m;
}
void test_import() {
  using namespace import55;
  check(!kRealWindowVerified && !kRealImportVerified,
        "import55 not verified flags");
  check(validate_pack_manifest(good_manifest()).empty(),
        "good manifest valid");
  auto m = good_manifest();
  m.format = "zip";
  check(contains(validate_pack_manifest(m),
                 "ImportPackFormatInvalid"),
        "format named");
  m = good_manifest();
  m.schema_version = "wmf.project.v2";
  check(contains(validate_pack_manifest(m),
                 "ImportPackSchemaUnsupported"),
        "schema named");
  m = good_manifest();
  m.project_name = "../evil";
  check(contains(validate_pack_manifest(m),
                 "ImportPackProjectNameInvalid"),
        "project name path named");
  m = good_manifest();
  m.content_sha256 = std::string(64, 'A');  // uppercase
  check(contains(validate_pack_manifest(m),
                 "ImportPackContentShaInvalid"),
        "sha hex named");
  m = good_manifest();
  m.content_hash_verified = false;
  check(contains(validate_pack_manifest(m),
                 "ImportPackHashNotVerified"),
        "hash not verified named");
  m = good_manifest();
  m.producer_name.clear();
  check(contains(validate_pack_manifest(m),
                 "ImportPackProducerMissing"),
        "producer named");
  m = good_manifest();
  m.entry_count = 1;
  check(contains(validate_pack_manifest(m),
                 "ImportPackEntryCountInvalid"),
        "entry count named");
  m = good_manifest();
  m.project_bytes = 0;
  check(contains(validate_pack_manifest(m),
                 "ImportPackProjectEmpty"),
        "project empty named");
  m = good_manifest();
  m.formal_assets_present = 1;
  check(contains(validate_pack_manifest(m),
                 "ImportPackFormalClaimRefused"),
        "formal claim refused");

  ImportQueue q;
  check(contains(q.step().error, "ImportQueueEmpty"),
        "step empty queue named");
  check(contains(q.enqueue("/abs/pack.wmfproj", "Meshes",
                           good_manifest())
                     .error,
                 "ImportSourcePathInvalid"),
        "absolute source named");
  check(contains(q.enqueue("packs/crate.zip", "Meshes",
                           good_manifest())
                     .error,
                 "ImportSourcePathInvalid"),
        "non-wmfproj source named");
  check(contains(q.enqueue("packs/crate.wmfproj", "../out",
                           good_manifest())
                     .error,
                 "ImportDestFolderInvalid"),
        "bad dest folder named");
  const auto e1 = q.enqueue("packs/crate.wmfproj", "Meshes",
                            good_manifest());
  check(e1.ok() && e1.item_id == 1, "enqueue first");
  check(contains(q.enqueue("packs/crate.wmfproj", "Meshes",
                           good_manifest())
                     .error,
                 "ImportDuplicateSource"),
        "duplicate active source named");
  // Failure isolation: bad pack in the middle.
  auto bad = good_manifest("broken_pack");
  bad.content_hash_verified = false;
  const auto e2 = q.enqueue("packs/broken.wmfproj", "Meshes",
                            bad);
  const auto e3 = q.enqueue("packs/barrel.wmfproj", "Meshes",
                            good_manifest("barrel_pack"));
  check(e2.ok() && e3.ok(), "enqueue bad+good");
  check(q.process_all(10) == 3, "process all three");
  const QueueSummary s = q.summary();
  check(s.ready == 2 && s.failed == 1 && s.queued == 0,
        "failure isolated, later item processed");
  const ImportItem* i1 = q.find(e1.item_id);
  check(i1 != nullptr &&
            i1->state == ImportState::ReadyToImport &&
            i1->planned_entry.path ==
                "Meshes/crate_pack.wmfproj" &&
            !i1->planned_entry.registered &&
            i1->planned_entry.size_bytes == 4096,
        "ready item planned, not registered/imported");
  const ImportItem* i2 = q.find(e2.item_id);
  check(i2 != nullptr && i2->state == ImportState::Failed &&
            contains(i2->error, "ImportPackHashNotVerified") &&
            i2->attempts == 1,
        "failed item named error");
  // Retry with refreshed manifest succeeds.
  check(q.retry(e2.item_id, good_manifest("broken_pack"))
            .empty(),
        "retry failed requeues");
  check(contains(q.retry(e2.item_id, good_manifest()),
                 "ImportRetryNotFailed"),
        "retry queued named");
  check(q.step().processed &&
            q.find(e2.item_id)->state ==
                ImportState::ReadyToImport,
        "retried item ready");
  check(contains(q.cancel(e1.item_id),
                 "ImportCancelNotQueued"),
        "cancel ready named");
  check(contains(q.cancel(999), "ImportItemMissing"),
        "cancel missing named");
  // Failed source may be re-enqueued (not active).
  ImportQueue q2;
  auto bad2 = good_manifest("x_pack");
  bad2.format = "nope";
  const auto f1 = q2.enqueue("packs/x.wmfproj", "", bad2);
  (void)q2.step();
  check(q2.find(f1.item_id)->state == ImportState::Failed,
        "bad format item failed");
  check(q2.enqueue("packs/x.wmfproj", "", good_manifest("x_pack"))
            .ok(),
        "failed source re-enqueue allowed");
  // Retry exhaustion: 3 attempts max.
  ImportQueue q3;
  const auto g1 = q3.enqueue("packs/y.wmfproj", "", bad2);
  for (int i = 0; i < 3; ++i) {
    (void)q3.step();
    if (i < 2) (void)q3.retry(g1.item_id, bad2);
  }
  check(q3.find(g1.item_id)->attempts == 3 &&
            contains(q3.retry(g1.item_id, good_manifest()),
                     "ImportRetryExhausted"),
        "retry exhausted named");
  // Cancel queued + clear finished.
  ImportQueue q4;
  const auto c1 = q4.enqueue("packs/a.wmfproj", "",
                             good_manifest("a_pack"));
  const auto c2 = q4.enqueue("packs/b.wmfproj", "",
                             good_manifest("b_pack"));
  check(q4.cancel(c1.item_id).empty() &&
            q4.find(c1.item_id)->state ==
                ImportState::Cancelled,
        "cancel queued");
  check(q4.clear_finished() == 1 && q4.summary().queued == 1 &&
            q4.find(c2.item_id) != nullptr,
        "clear finished keeps queued");
  // Dest collision with existing browser content.
  ImportQueue q5;
  q5.set_existing_paths({"Meshes/crate_pack.wmfproj"});
  const auto d1 = q5.enqueue("packs/crate.wmfproj", "Meshes",
                             good_manifest());
  const StepResult ds = q5.step();
  check(ds.processed && ds.state == ImportState::Failed &&
            contains(ds.item_error, "ImportDestCollision") &&
            q5.find(d1.item_id)->state == ImportState::Failed,
        "dest collision existing named");
  // Dest collision between two queued packs.
  ImportQueue q6;
  (void)q6.enqueue("packs/one.wmfproj", "Meshes",
                   good_manifest("same_pack"));
  (void)q6.enqueue("packs/two.wmfproj", "Meshes",
                   good_manifest("same_pack"));
  check(q6.process_all(10) == 2 &&
            q6.summary().ready == 1 &&
            q6.summary().failed == 1,
        "dest collision between packs isolated");
  // Capacity.
  ImportQueue q7(1);
  check(q7.enqueue("packs/a.wmfproj", "", good_manifest()).ok(),
        "capacity first ok");
  check(contains(q7.enqueue("packs/b.wmfproj", "",
                            good_manifest("b_pack"))
                     .error,
                 "ImportQueueFull"),
        "queue full named");
  (void)q7.step();
  check(q7.enqueue("packs/b.wmfproj", "",
                   good_manifest("b_pack"))
            .ok(),
        "capacity frees after step");
  check(contains(describe_item(*q.find(e1.item_id)),
                 "real_import=NOT_VERIFIED"),
        "describe item not verified");
}
}  // namespace

int main() {
  test_camera();
  test_drag();
  test_writeback();
  test_import();
  std::printf(
      "editor55 checks=%d fail=%d real_window=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED real_import=NOT_VERIFIED\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
