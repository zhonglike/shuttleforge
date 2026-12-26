// 132nd cut B group: measure tool viewport click
// placement (editor_measure132.h, wired into
// EditorApp's viewport mouse/keyboard routing).
// Covers:
//   - screen -> ray through the live wf::Camera
//     and the viewport rectangle (centre ray aims
//     at the camera target, project/ray round
//     trip lands back on the clicked pixel,
//     outside/invalid camera/rect/aspect/click
//     named refusals with the output untouched);
//   - picking: nearest entity AABB vs ground
//     plane, entity wins a tie, nearer ground
//     wins over a buried box, inside-box exit
//     face, sky / beyond-max-distance no-hit,
//     invalid box/options/ray named refusals;
//   - click state machine over the 131 pending
//     list: arm/disarm, Distance and Angle
//     auto-finish staying armed, Area Enter
//     finish, right/Esc cancel-then-disarm,
//     disarm cancels pending, entity snap wins
//     over grid snap, grid snap alone, and
//     transactional named refusals (not armed,
//     outside viewport, no surface, coincident,
//     vertex-coincident, full list, finish
//     with too few points) leaving the list,
//     pending points and selection untouched;
//   - routing decision table (armed owns left
//     press, gizmo drag in progress keeps the
//     mouse, Escape/Enter gated by the host,
//     not-armed ignores everything) and gizmo /
//     orbit suppression while armed + hovered;
//   - registration verdict: section + overlay of
//     the Viewport panel, not a new panel --
//     registry stays 68, i18n table 114;
//   - bilingual copy reuses merged-atlas glyphs
//     only, merge unchanged 359, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh + after
//     frames CPU-rasterized to PNG evidence
//     (mirrored chrome around the real 131
//     measure section, the real 132 click row
//     and the real overlay, projected through a
//     live camera): injected toggle click arms,
//     injected viewport clicks at projected
//     ground points place and auto-finish a
//     distance, injected right press cancels.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome and host routing around the
// real sections and overlay, not a captured
// EditorApp frame (editor_app.cpp is syntax-
// checked separately; its mount drives exactly
// the transactions exercised here). Entity pick
// volumes are transform-scaled unit-cube
// proxies; mesh-accurate picking NOT_VERIFIED.
// Measurements session-only. A3 unauthorized
// (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources, scene.cpp for the live
// camera methods and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor132.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance132-20261227).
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
#include "weftforge/editor/editor_measure132.h"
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
bool near3(const wf::Vec3& a, const wf::Vec3& b, double eps) {
  return near(a.x, b.x, eps) && near(a.y, b.y, eps) &&
         near(a.z, b.z, eps);
}

namespace ms = wf::editor::measure131;
namespace mc = wf::editor::measure132;
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;
using wf::Vec3;

constexpr std::size_t kExpectedMerge132 = 359;
const double kNan = std::numeric_limits<double>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

ms::Point131 pt(float x, float y, float z) {
  ms::Point131 point;
  point.pos = Vec3{x, y, z};
  return point;
}

bool same_state(const ms::State131& a, const ms::State131& b) {
  if (a.items.size() != b.items.size() ||
      a.pending.size() != b.pending.size() ||
      a.selected_id != b.selected_id ||
      a.next_id != b.next_id || a.mode != b.mode)
    return false;
  for (std::size_t i = 0; i < a.items.size(); ++i)
    if (a.items[i].id != b.items[i].id ||
        a.items[i].points.size() != b.items[i].points.size())
      return false;
  for (std::size_t i = 0; i < a.pending.size(); ++i)
    if (!near3(a.pending[i].pos, b.pending[i].pos, 0.0))
      return false;
  return true;
}

wf::Camera fixture_camera() {
  wf::Camera camera;
  camera.target = Vec3{0.0f, 0.0f, 0.0f};
  camera.yaw = 0.6f;
  camera.pitch = 0.45f;
  camera.distance = 14.0f;
  camera.fov_y = 0.7853981f;
  camera.near_plane = 0.05f;
  camera.far_plane = 200.0f;
  return camera;
}

mc::Rect132 fixture_rect() {
  mc::Rect132 rect;
  rect.x = 100.0f;
  rect.y = 80.0f;
  rect.width = 800.0f;
  rect.height = 500.0f;
  rect.valid = true;
  return rect;
}

double fixture_aspect() { return 800.0 / 500.0; }

// Screen pixel projecting the given world point,
// through the same forward projection the
// overlay uses.
bool screen_of(const Vec3& world, float* sx, float* sy) {
  return mc::project_to_screen132(fixture_camera(),
                                  fixture_rect(),
                                  fixture_aspect(), world, sx,
                                  sy);
}

mc::EntityBox132 box_at(const Vec3& center, float half,
                        const char* label) {
  mc::EntityBox132 box;
  box.min = Vec3{center.x - half, center.y - half,
                 center.z - half};
  box.max = Vec3{center.x + half, center.y + half,
                 center.z + half};
  box.label = label;
  return box;
}

void test_flags_registration() {
  check(!mc::kRealWindowVerified && !mc::kRealClickVerified &&
            !mc::kGpuUploadVerified && mc::kEditorAppMounted &&
            !mc::kRegisteredAsPanel &&
            mc::kEmbeddedInViewport &&
            mc::kAppPanelCount132 == 68 && !mc::kA3Authorized &&
            !mc::kBeyondUeClaimed &&
            !mc::kMeshAccuratePicking,
        "honest flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_ray() {
  const wf::Camera camera = fixture_camera();
  const mc::Rect132 rect = fixture_rect();
  mc::Ray132 ray;
  check(mc::ray_from_screen132(camera, rect, fixture_aspect(),
                               rect.x + rect.width * 0.5f,
                               rect.y + rect.height * 0.5f, &ray)
            .empty(),
        "centre ray ok");
  check(near3(ray.origin, camera.position(), 1e-5),
        "ray origin is live camera position");
  const Vec3 to_target =
      (camera.target - camera.position()).normalized();
  check(near3(ray.direction, to_target, 1e-4),
        "centre ray aims at camera target");
  check(near(ray.direction.length(), 1.0, 1e-5),
        "ray direction normalized");

  // Round trip: world -> screen -> ray -> the
  // world point lies on the ray.
  const Vec3 world{3.0f, 0.0f, -2.0f};
  float sx = 0.0f;
  float sy = 0.0f;
  check(screen_of(world, &sx, &sy) && rect.contains(sx, sy),
        "fixture point projects inside viewport");
  check(mc::ray_from_screen132(camera, rect, fixture_aspect(),
                               sx, sy, &ray)
            .empty(),
        "round trip ray ok");
  const Vec3 rel = world - ray.origin;
  const float along = rel.dot(ray.direction);
  const Vec3 closest = ray.origin + ray.direction * along;
  check(along > 0.0f && near3(closest, world, 1e-3),
        "round trip point lies on ray");

  // Corner click is inside; just outside refuses
  // and leaves the output ray untouched.
  const mc::Ray132 before = ray;
  check(contains(mc::ray_from_screen132(
                     camera, rect, fixture_aspect(),
                     rect.x - 1.0f, rect.y + 10.0f, &ray),
                 "ClickOutsideViewportRefused") &&
            near3(ray.origin, before.origin, 0.0) &&
            near3(ray.direction, before.direction, 0.0),
        "outside click refused untouched");
  check(mc::ray_from_screen132(camera, rect, fixture_aspect(),
                               rect.x, rect.y, &ray)
            .empty(),
        "corner click inside");
  check(contains(mc::ray_from_screen132(
                     camera, rect, fixture_aspect(),
                     static_cast<float>(kNan), rect.y, &ray),
                 "ClickNonFiniteRefused"),
        "non-finite click refused");
  mc::Rect132 bad_rect = rect;
  bad_rect.valid = false;
  check(contains(mc::ray_from_screen132(camera, bad_rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, &ray),
                 "ViewportRectInvalidRefused"),
        "invalid rect refused");
  bad_rect = rect;
  bad_rect.width = 0.0f;
  check(contains(mc::ray_from_screen132(camera, bad_rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, &ray),
                 "ViewportRectInvalidRefused"),
        "zero width rect refused");
  wf::Camera bad_camera = camera;
  bad_camera.fov_y = kInf;
  check(contains(mc::ray_from_screen132(bad_camera, rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, &ray),
                 "CameraInvalidRefused"),
        "non-finite camera refused");
  bad_camera = camera;
  bad_camera.distance = 0.0f;
  check(contains(mc::ray_from_screen132(bad_camera, rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, &ray),
                 "CameraInvalidRefused"),
        "zero distance camera refused");
  bad_camera = camera;
  bad_camera.far_plane = bad_camera.near_plane;
  check(contains(mc::ray_from_screen132(bad_camera, rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, &ray),
                 "CameraInvalidRefused"),
        "degenerate planes refused");
  check(contains(mc::ray_from_screen132(camera, rect, 0.0,
                                        rect.x, rect.y, &ray),
                 "AspectInvalidRefused"),
        "zero aspect refused");
  check(contains(mc::ray_from_screen132(camera, rect,
                                        fixture_aspect(),
                                        rect.x, rect.y, nullptr),
                 "NullTarget"),
        "null ray target refused");

  // Behind the camera does not project.
  const Vec3 behind = camera.position() +
                      (camera.position() - camera.target);
  float bx = -1.0f;
  float by = -1.0f;
  check(!mc::project_to_screen132(camera, rect,
                                  fixture_aspect(), behind,
                                  &bx, &by) &&
            bx == -1.0f && by == -1.0f,
        "behind camera projection refused untouched");
  std::printf("EVIDENCE ray origin=%.3f,%.3f,%.3f\n",
              ray.origin.x, ray.origin.y, ray.origin.z);
}

void test_pick() {
  const mc::PickOptions132 options;
  // Straight down onto the ground.
  mc::Ray132 down;
  down.origin = Vec3{1.0f, 10.0f, 2.0f};
  down.direction = Vec3{0.0f, -1.0f, 0.0f};
  mc::Pick132 pick = mc::pick132(down, {}, options);
  check(pick.ok() && pick.kind == mc::HitKind132::Ground &&
            near3(pick.point, Vec3{1, 0, 2}, 1e-6) &&
            near(pick.distance, 10.0, 1e-9) &&
            near3(pick.normal, Vec3{0, 1, 0}, 0.0),
        "ground hit");
  // Entity box in front of the ground wins.
  const std::vector<mc::EntityBox132> boxes = {
      box_at(Vec3{1, 2, 2}, 1.0f, "Gate")};
  pick = mc::pick132(down, boxes, options);
  check(pick.ok() && pick.kind == mc::HitKind132::Entity &&
            pick.label == "Gate" && pick.box_index == 0 &&
            near3(pick.point, Vec3{1, 3, 2}, 1e-6) &&
            near3(pick.normal, Vec3{0, 1, 0}, 0.0),
        "entity hit nearer than ground");
  // Tie: box top exactly on the ground plane.
  const std::vector<mc::EntityBox132> tie_boxes = {
      box_at(Vec3{1, -1, 2}, 1.0f, "Slab")};
  pick = mc::pick132(down, tie_boxes, options);
  check(pick.ok() && pick.kind == mc::HitKind132::Entity &&
            pick.label == "Slab",
        "entity wins tie against ground");
  // Buried box: nearer ground surface wins.
  const std::vector<mc::EntityBox132> buried = {
      box_at(Vec3{1, -3, 2}, 1.0f, "Buried")};
  pick = mc::pick132(down, buried, options);
  check(pick.ok() && pick.kind == mc::HitKind132::Ground,
        "nearer ground wins over buried box");
  // Nearest of two boxes wins regardless of order.
  const std::vector<mc::EntityBox132> two = {
      box_at(Vec3{1, 2, 2}, 1.0f, "Far"),
      box_at(Vec3{1, 6, 2}, 1.0f, "Near")};
  pick = mc::pick132(down, two, options);
  check(pick.ok() && pick.label == "Near" &&
            pick.box_index == 1,
        "nearest entity wins");
  // Origin inside a box hits the exit face.
  mc::Ray132 inside;
  inside.origin = Vec3{1.0f, 2.0f, 2.0f};
  inside.direction = Vec3{0.0f, -1.0f, 0.0f};
  pick = mc::pick132(inside, boxes, options);
  check(pick.ok() && pick.kind == mc::HitKind132::Entity &&
            near3(pick.point, Vec3{1, 1, 2}, 1e-6),
        "inside box exit face");
  // Sky ray: no surface.
  mc::Ray132 up;
  up.origin = Vec3{0.0f, 5.0f, 0.0f};
  up.direction = Vec3{0.0f, 1.0f, 0.0f};
  pick = mc::pick132(up, boxes, options);
  check(contains(pick.error, "NoSurfaceHitRefused") &&
            pick.kind == mc::HitKind132::None,
        "sky ray no hit refused");
  // Parallel to the ground, ground only.
  mc::Ray132 flat;
  flat.origin = Vec3{0.0f, 5.0f, 0.0f};
  flat.direction = Vec3{1.0f, 0.0f, 0.0f};
  pick = mc::pick132(flat, {}, options);
  check(contains(pick.error, "NoSurfaceHitRefused"),
        "parallel ray no ground hit");
  // Beyond max distance.
  mc::PickOptions132 short_options = options;
  short_options.max_distance = 5.0;
  pick = mc::pick132(down, {}, short_options);
  check(contains(pick.error, "NoSurfaceHitRefused"),
        "beyond max distance refused");
  // Ground disabled, box still hits.
  mc::PickOptions132 no_ground = options;
  no_ground.use_ground = false;
  pick = mc::pick132(down, boxes, no_ground);
  check(pick.ok() && pick.kind == mc::HitKind132::Entity,
        "ground disabled entity still hits");
  pick = mc::pick132(down, {}, no_ground);
  check(contains(pick.error, "NoSurfaceHitRefused"),
        "ground disabled no hit refused");
  // Raised ground plane.
  mc::PickOptions132 raised = options;
  raised.ground_y = 2.5;
  pick = mc::pick132(down, {}, raised);
  check(pick.ok() && near(pick.point.y, 2.5, 1e-6),
        "raised ground plane");
  // Invalid inputs refuse by name.
  std::vector<mc::EntityBox132> bad_boxes = {
      box_at(Vec3{0, 0, 0}, 1.0f, "Bad")};
  bad_boxes[0].min.x = 5.0f;
  pick = mc::pick132(down, bad_boxes, options);
  check(contains(pick.error, "InvalidEntityBoxRefused"),
        "inverted box refused");
  bad_boxes[0] = box_at(Vec3{kInf, 0, 0}, 1.0f, "Bad");
  pick = mc::pick132(down, bad_boxes, options);
  check(contains(pick.error, "InvalidEntityBoxRefused"),
        "non-finite box refused");
  mc::PickOptions132 bad_options = options;
  bad_options.max_distance = -1.0;
  pick = mc::pick132(down, {}, bad_options);
  check(contains(pick.error, "MaxDistanceInvalidRefused"),
        "invalid max distance refused");
  bad_options = options;
  bad_options.ground_y = kNan;
  pick = mc::pick132(down, {}, bad_options);
  check(contains(pick.error, "GroundInvalidRefused"),
        "invalid ground refused");
  mc::Ray132 bad_ray = down;
  bad_ray.direction = Vec3{0.0f, 0.0f, 0.0f};
  pick = mc::pick132(bad_ray, {}, options);
  check(contains(pick.error, "RayInvalidRefused"),
        "zero direction ray refused");
  std::printf("EVIDENCE pick entity/ground/tie ok\n");
}

struct Rig132 {
  mc::ClickState132 click;
  ms::State131 measure;
  std::vector<mc::EntityBox132> boxes;
  std::vector<ms::SnapTarget131> targets;
  mc::PickOptions132 options;
};

mc::Op132 click_world(Rig132& rig, const Vec3& world) {
  float sx = 0.0f;
  float sy = 0.0f;
  if (!screen_of(world, &sx, &sy)) {
    mc::Op132 result;
    result.error = "fixture project failed";
    return result;
  }
  return mc::click_place132(&rig.click, &rig.measure,
                            fixture_camera(), fixture_rect(),
                            fixture_aspect(), sx, sy,
                            rig.boxes, rig.targets,
                            rig.options);
}

void test_state_machine() {
  Rig132 rig;
  // Not armed: named refusal, nothing moves.
  const ms::State131 empty_before = rig.measure;
  mc::Op132 op = click_world(rig, Vec3{-4, 0, -2});
  check(contains(op.error, "NotArmedRefused") &&
            same_state(rig.measure, empty_before) &&
            rig.click.placed == 0 && rig.click.refusals == 1,
        "click while not armed refused untouched");
  check(contains(mc::cancel_or_disarm132(&rig.click,
                                         &rig.measure)
                     .error,
                 "NotArmedRefused"),
        "cancel while not armed refused");
  check(contains(mc::finish_click132(&rig.click, &rig.measure)
                     .error,
                 "NotArmedRefused"),
        "finish while not armed refused");

  op = mc::set_armed132(&rig.click, &rig.measure, true);
  check(op.ok() && op.action == mc::Action132::Armed &&
            rig.click.armed,
        "arm");
  op = mc::set_armed132(&rig.click, &rig.measure, true);
  check(op.ok() && rig.click.armed, "arm idempotent");

  // Distance: two ground clicks auto-finish and
  // stay armed.
  op = click_world(rig, Vec3{-4, 0, -2});
  check(op.ok() && op.action == mc::Action132::Placed &&
            op.kind == mc::HitKind132::Ground &&
            rig.measure.pending.size() == 1 &&
            near3(rig.measure.pending[0].pos,
                  Vec3{-4, 0, -2}, 1e-3),
        "first ground click places pending");
  const ms::State131 one_pending = rig.measure;
  op = click_world(rig, Vec3{-4, 0, -2});
  check(contains(op.error, "CoincidentPointsRefused") &&
            same_state(rig.measure, one_pending) &&
            rig.click.armed,
        "coincident click refused untouched");
  op = click_world(rig, Vec3{3, 0, 2});
  check(op.ok() &&
            op.action == mc::Action132::PlacedFinished &&
            op.measurement_id != 0 &&
            rig.measure.items.size() == 1 &&
            rig.measure.pending.empty() && rig.click.armed &&
            rig.click.finished == 1,
        "second click auto-finishes distance, stays armed");
  ms::Result131 computed;
  check(ms::compute131(rig.measure.items[0], &computed)
                .empty() &&
            near(computed.distance, std::sqrt(65.0), 1e-3),
        "clicked distance value");

  // Outside-viewport click refuses untouched.
  const ms::State131 after_distance = rig.measure;
  op = mc::click_place132(&rig.click, &rig.measure,
                          fixture_camera(), fixture_rect(),
                          fixture_aspect(), 10.0f, 10.0f,
                          rig.boxes, rig.targets,
                          rig.options);
  check(contains(op.error, "ClickOutsideViewportRefused") &&
            same_state(rig.measure, after_distance),
        "outside click refused untouched");

  // Entity snap wins over grid snap: grid on,
  // click ground near the Gate centre (inside
  // snap radius), point lands on the centre.
  rig.boxes = {box_at(Vec3{5, 0.5f, -3}, 0.5f, "Gate")};
  ms::SnapTarget131 gate;
  gate.pos = Vec3{5, 0.5f, -3};
  gate.label = "Gate";
  rig.targets = {gate};
  check(ms::set_snap131(&rig.measure, true, true, 1.0, 2.0)
            .empty(),
        "snap entity+grid on");
  op = click_world(rig, Vec3{4.2f, 0, -3});
  check(op.ok() && rig.measure.pending.size() == 1 &&
            rig.measure.pending[0].snapped_entity &&
            !rig.measure.pending[0].snapped_grid &&
            rig.measure.pending[0].label == "Gate" &&
            near3(rig.measure.pending[0].pos,
                  Vec3{5, 0.5f, -3}, 0.0),
        "entity snap wins over grid snap");
  // Cancel pending, stay armed; cancel again
  // disarms.
  op = mc::cancel_or_disarm132(&rig.click, &rig.measure);
  check(op.ok() && op.action == mc::Action132::Cancelled &&
            rig.measure.pending.empty() && rig.click.armed &&
            rig.click.cancelled == 1,
        "cancel pending stays armed");
  op = mc::cancel_or_disarm132(&rig.click, &rig.measure);
  check(op.ok() && op.action == mc::Action132::Disarmed &&
            !rig.click.armed,
        "cancel with nothing pending disarms");

  // Grid snap alone: entity snap off, click
  // lands rounded to the grid step.
  check(ms::set_snap131(&rig.measure, false, true, 1.0, 2.0)
            .empty(),
        "grid snap only");
  check(mc::set_armed132(&rig.click, &rig.measure, true).ok(),
        "re-arm");
  op = click_world(rig, Vec3{-3.4f, 0, 1.6f});
  check(op.ok() && rig.measure.pending.size() == 1 &&
            rig.measure.pending[0].snapped_grid &&
            near3(rig.measure.pending[0].pos, Vec3{-3, 0, 2},
                  0.0),
        "grid snap rounds click point");
  // Disarm with pending cancels it.
  op = mc::set_armed132(&rig.click, &rig.measure, false);
  check(op.ok() && !rig.click.armed &&
            rig.measure.pending.empty() &&
            rig.click.cancelled == 2,
        "disarm cancels pending");
  check(ms::set_snap131(&rig.measure, true, false, 1.0, 2.0)
            .empty(),
        "snap defaults restored");
  rig.boxes.clear();
  rig.targets.clear();

  // Angle: three clicks auto-finish.
  check(ms::set_mode131(&rig.measure, ms::Kind131::Angle)
            .empty(),
        "angle mode");
  check(mc::set_armed132(&rig.click, &rig.measure, true).ok(),
        "arm angle");
  check(click_world(rig, Vec3{4, 0, -4}).ok(), "angle p1");
  check(click_world(rig, Vec3{0, 0, -4}).ok(), "angle vertex");
  op = click_world(rig, Vec3{0, 0, 0});
  check(op.ok() &&
            op.action == mc::Action132::PlacedFinished &&
            rig.measure.items.size() == 2,
        "angle auto-finishes on third click");
  check(ms::compute131(rig.measure.items[1], &computed)
                .empty() &&
            near(computed.angle_deg, 90.0, 0.1),
        "clicked angle value");

  // Third point on the vertex refuses at add
  // time (zero-length arm), pending kept; a
  // valid third point then auto-finishes. (A
  // third point coinciding with the first is a
  // valid 0-degree angle in the 131 geometry.)
  check(click_world(rig, Vec3{4, 0, 3}).ok(), "deg p1");
  check(click_world(rig, Vec3{0, 0, 3}).ok(), "deg vertex");
  const std::size_t items_before = rig.measure.items.size();
  op = click_world(rig, Vec3{0, 0, 3});
  check(contains(op.error, "CoincidentPointsRefused") &&
            rig.measure.pending.size() == 2 &&
            rig.measure.items.size() == items_before &&
            rig.click.armed,
        "vertex-coincident click refused, pending kept");
  op = click_world(rig, Vec3{0, 0, -1});
  check(op.ok() &&
            op.action == mc::Action132::PlacedFinished &&
            rig.measure.items.size() == items_before + 1,
        "valid third click auto-finishes after refusal");

  // Area: clicks accumulate, Enter finish; too
  // few points refuses untouched.
  check(ms::set_mode131(&rig.measure, ms::Kind131::Area)
            .empty(),
        "area mode");
  check(click_world(rig, Vec3{-5, 0, -5}).ok(), "area p1");
  check(click_world(rig, Vec3{5, 0, -5}).ok(), "area p2");
  const ms::State131 two_pending = rig.measure;
  op = mc::finish_click132(&rig.click, &rig.measure);
  check(contains(op.error, "WrongPointCountRefused") &&
            same_state(rig.measure, two_pending) &&
            rig.click.armed,
        "area finish too few refused untouched");
  check(click_world(rig, Vec3{5, 0, 5}).ok(), "area p3");
  check(click_world(rig, Vec3{-5, 0, 5}).ok(), "area p4");
  check(rig.measure.pending.size() == 4,
        "area clicks accumulate without auto-finish");
  op = mc::finish_click132(&rig.click, &rig.measure);
  check(op.ok() && op.action == mc::Action132::Finished &&
            rig.measure.pending.empty() && rig.click.armed,
        "area Enter finish");
  check(ms::compute131(rig.measure.items.back(), &computed)
                .empty() &&
            near(computed.area_3d, 100.0, 0.5),
        "clicked area value");

  // No surface: ground disabled and no boxes.
  Rig132 sky;
  sky.options.use_ground = false;
  check(mc::set_armed132(&sky.click, &sky.measure, true).ok(),
        "arm sky rig");
  op = click_world(sky, Vec3{0, 0, 0});
  check(contains(op.error, "NoSurfaceHitRefused") &&
            sky.measure.pending.empty() && sky.click.armed,
        "no-surface click refused untouched");

  // Full measurement list: auto-finish refuses
  // with capacity, pending kept, list untouched.
  Rig132 full;
  bool filled = true;
  for (std::size_t i = 0; i < ms::kCapacity131; ++i) {
    const float x = static_cast<float>(i) * 2.0f;
    if (!ms::add_measurement131(&full.measure,
                                ms::Kind131::Distance,
                                {pt(x, 0, 0), pt(x + 1, 0, 0)})
             .ok())
      filled = false;
  }
  check(filled, "capacity fixture fills");
  check(mc::set_armed132(&full.click, &full.measure, true)
            .ok(),
        "arm full rig");
  check(click_world(full, Vec3{-4, 0, -2}).ok(),
        "full rig first click");
  op = click_world(full, Vec3{3, 0, 2});
  check(contains(op.error, "CapacityRefused") &&
            full.measure.items.size() == ms::kCapacity131 &&
            full.measure.pending.size() == 2 &&
            full.click.armed,
        "capacity auto-finish refused, pending kept");

  // Null targets refuse by name.
  check(contains(mc::set_armed132(nullptr, &rig.measure, true)
                     .error,
                 "NullTarget"),
        "null click state refused");
  check(contains(mc::click_place132(&rig.click, nullptr,
                                    fixture_camera(),
                                    fixture_rect(),
                                    fixture_aspect(), 0.0f,
                                    0.0f, {}, {},
                                    rig.options)
                     .error,
                 "NullTarget"),
        "null measure state refused");
  std::printf("EVIDENCE state %s\n",
              mc::describe132(rig.click, rig.measure).c_str());
}

void test_routing() {
  using mc::Route132;
  check(mc::decide_route132(false, true, false, true, false,
                            false, false) == Route132::Ignore,
        "not armed left ignored (gizmo/orbit untouched)");
  check(mc::decide_route132(false, true, false, false, true,
                            true, true) == Route132::Ignore,
        "not armed everything ignored");
  check(mc::decide_route132(true, true, false, true, false,
                            false, false) == Route132::Place,
        "armed hovered left places");
  check(mc::decide_route132(true, false, false, true, false,
                            false, false) == Route132::Ignore,
        "armed not hovered left ignored");
  check(mc::decide_route132(true, true, false, false, true,
                            false, false) ==
            Route132::CancelOrDisarm,
        "armed hovered right cancels");
  check(mc::decide_route132(true, false, false, false, true,
                            false, false) == Route132::Ignore,
        "armed not hovered right ignored");
  check(mc::decide_route132(true, true, true, true, false,
                            false, false) == Route132::Ignore,
        "gizmo drag in progress keeps mouse");
  check(mc::decide_route132(true, false, false, false, false,
                            true, false) ==
            Route132::CancelOrDisarm,
        "gated escape cancels");
  check(mc::decide_route132(true, false, false, false, false,
                            false, true) == Route132::Finish,
        "gated enter finishes");
  check(mc::decide_route132(true, true, false, true, false,
                            true, false) ==
            Route132::CancelOrDisarm,
        "escape beats left press");
  check(mc::suppress_gizmo_orbit132(true, true),
        "armed hovered suppresses gizmo/orbit");
  check(!mc::suppress_gizmo_orbit132(true, false),
        "armed not hovered does not suppress");
  check(!mc::suppress_gizmo_orbit132(false, true),
        "not armed does not suppress");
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
  for (const std::string& text : mc::drawn_zh_copy132()) {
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
        "every drawn measure132 zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge132,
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
        "ui atlas full merge incl click copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : mc::drawn_zh_copy132()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty()) glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "measure132 zh glyphs resolve");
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
// the real 131 measure section, the real 132
// click row and the real overlay in a Viewport
// window, projected through a live wf::Camera.
// The host routing mirrored here is exactly
// EditorApp's: decide_route132 on the press,
// click_place132 with the viewport rectangle,
// entity boxes and snap targets; the section
// toggle arms through the real checkbox.
struct Frame132 {
  ms::State131 measure;
  mc::ClickState132 click;
  ms::Probe131 probe;
  mc::Probe132 click_probe;
  mc::Rect132 viewport;
  wf::Camera camera = fixture_camera();
  std::vector<mc::EntityBox132> boxes;
  std::vector<ms::SnapTarget131> targets;
  int overlay_segments = 0;
  float mouse_x = 0.0f;
  float mouse_y = 0.0f;
};

Frame132 make_frame132() {
  Frame132 frame;
  check(ms::add_measurement131(&frame.measure,
                               ms::Kind131::Distance,
                               {pt(-6, 0, -4), pt(-1, 2, 0)})
            .ok(),
        "frame fixture distance");
  check(ms::add_measurement131(&frame.measure,
                               ms::Kind131::Area,
                               {pt(-6, 0, 2), pt(-1, 0, 2),
                                pt(-1, 0, 6), pt(-6, 0, 6)})
            .ok(),
        "frame fixture area");
  frame.boxes = {box_at(Vec3{5, 0.5f, -3}, 0.5f, "Gate"),
                 box_at(Vec3{-5, 1, 4}, 1.0f, "Pier")};
  ms::SnapTarget131 gate;
  gate.pos = Vec3{5, 0.5f, -3};
  gate.label = "Gate";
  ms::SnapTarget131 pier;
  pier.pos = Vec3{-5, 1, 4};
  pier.label = "Pier";
  frame.targets = {gate, pier};
  return frame;
}

void render_frame132(Frame132& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(300.0f, 640.0f));
  if (ImGui::Begin("Hierarchy")) {
    ImGui::TextUnformatted("Create Object   Delete");
    ImGui::Separator();
    ImGui::TextUnformatted("Gate");
    ImGui::TextUnformatted("Pier");
    ImGui::TextUnformatted("Scene Camera");
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(332.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(640.0f, 640.0f));
  if (ImGui::Begin("Viewport")) {
    ImGui::TextUnformatted(
        "Translate (W)  Rotate (E)  Scale (R)  World  "
        "Frame All  Close");
    ms::Host131 host;
    host.current_point = [&frame]() {
      return frame.camera.target;
    };
    host.targets = [&frame]() { return frame.targets; };
    (void)ms::render131(&frame.measure, theme, language, host,
                        &frame.probe);
    (void)mc::render_click132(&frame.click, &frame.measure,
                              theme, language,
                              &frame.click_probe);
    ImGui::Separator();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const float canvas_w = 608.0f;
    const float canvas_h = 340.0f;
    frame.viewport.x = at.x;
    frame.viewport.y = at.y;
    frame.viewport.width = canvas_w;
    frame.viewport.height = canvas_h;
    frame.viewport.valid = true;
    const double aspect =
        static_cast<double>(canvas_w) / canvas_h;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(at, ImVec2(at.x + canvas_w,
                                   at.y + canvas_h),
                        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + canvas_w, at.y + canvas_h),
                  IM_COL32(74, 74, 74, 255));
    draw->PushClipRect(at, ImVec2(at.x + canvas_w,
                                  at.y + canvas_h), true);
    const auto project = [&frame, aspect](const Vec3& world,
                                          float* sx, float* sy) {
      return mc::project_to_screen132(frame.camera,
                                      frame.viewport, aspect,
                                      world, sx, sy);
    };
    // Ground grid through the live camera.
    for (int i = -8; i <= 8; i += 2) {
      const float f = static_cast<float>(i);
      float ax = 0.0f;
      float ay = 0.0f;
      float bx = 0.0f;
      float by = 0.0f;
      if (project(Vec3{f, 0, -8}, &ax, &ay) &&
          project(Vec3{f, 0, 8}, &bx, &by))
        draw->AddLine(ImVec2(ax, ay), ImVec2(bx, by),
                      IM_COL32(52, 52, 52, 255), 1.0f);
      if (project(Vec3{-8, 0, f}, &ax, &ay) &&
          project(Vec3{8, 0, f}, &bx, &by))
        draw->AddLine(ImVec2(ax, ay), ImVec2(bx, by),
                      IM_COL32(52, 52, 52, 255), 1.0f);
    }
    // Entity pick boxes as projected wireframes.
    for (const mc::EntityBox132& box : frame.boxes) {
      float sx = 0.0f;
      float sy = 0.0f;
      if (project(box.min, &sx, &sy)) {
        float ex = 0.0f;
        float ey = 0.0f;
        if (project(box.max, &ex, &ey))
          draw->AddRect(ImVec2(std::min(sx, ex),
                               std::min(sy, ey)),
                        ImVec2(std::max(sx, ex),
                               std::max(sy, ey)),
                        IM_COL32(120, 160, 220, 255), 0.0f, 0,
                        1.5f);
      }
      const Vec3 centre{(box.min.x + box.max.x) * 0.5f,
                        (box.min.y + box.max.y) * 0.5f,
                        (box.min.z + box.max.z) * 0.5f};
      if (project(centre, &sx, &sy))
        draw->AddText(ImVec2(sx + 6.0f, sy - 8.0f),
                      IM_COL32(180, 200, 230, 255),
                      box.label.c_str());
    }
    frame.overlay_segments =
        ms::draw_overlay131(frame.measure, theme, project);
    frame.probe.overlay_segments = frame.overlay_segments;
    (void)mc::draw_cursor132(
        frame.click, theme, frame.mouse_x, frame.mouse_y,
        frame.viewport.contains(frame.mouse_x, frame.mouse_y));
    draw->PopClipRect();
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(988.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(276.0f, 640.0f));
  if (ImGui::Begin("Inspector")) {
    ImGui::TextUnformatted(
        mc::describe132(frame.click, frame.measure).c_str());
    ImGui::TextUnformatted(
        ms::describe131(frame.measure).c_str());
  }
  ImGui::End();
  ImDrawData* draw_data = ui.end_frame();
  check(draw_data != nullptr && draw_data->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move132(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button132(bool pressed, float x, float y,
                                wf::MouseButton button) {
  wf::WindowEvent event;
  event.type = pressed ? wf::WindowEventType::MouseButtonPressed
                       : wf::WindowEventType::MouseButtonReleased;
  event.button = button;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

// Injected click on an ImGui widget (the toggle).
void click_widget132(Frame132& frame, UiContext& ui,
                     i18n::Language language, float x, float y,
                     int width, int height) {
  frame.mouse_x = x;
  frame.mouse_y = y;
  render_frame132(frame, ui, language, {mouse_move132(x, y)},
                  width, height);
  render_frame132(
      frame, ui, language,
      {mouse_move132(x, y),
       mouse_button132(true, x, y, wf::MouseButton::Left)},
      width, height);
  render_frame132(
      frame, ui, language,
      {mouse_move132(x, y),
       mouse_button132(false, x, y, wf::MouseButton::Left)},
      width, height);
}

// Injected viewport press routed exactly as
// EditorApp::handle_viewport_mouse routes it.
mc::Op132 press_viewport132(Frame132& frame, UiContext& ui,
                            i18n::Language language, float x,
                            float y, wf::MouseButton button,
                            int width, int height) {
  frame.mouse_x = x;
  frame.mouse_y = y;
  render_frame132(frame, ui, language, {mouse_move132(x, y)},
                  width, height);
  const bool hovered = frame.viewport.contains(x, y);
  const mc::Route132 route = mc::decide_route132(
      frame.click.armed, hovered, false,
      button == wf::MouseButton::Left,
      button == wf::MouseButton::Right, false, false);
  mc::Op132 result;
  if (route == mc::Route132::Place) {
    const double aspect =
        static_cast<double>(frame.viewport.width) /
        static_cast<double>(frame.viewport.height);
    mc::PickOptions132 options;
    options.max_distance =
        static_cast<double>(frame.camera.far_plane);
    result = mc::click_place132(
        &frame.click, &frame.measure, frame.camera,
        frame.viewport, aspect, x, y, frame.boxes,
        frame.targets, options);
  } else if (route == mc::Route132::CancelOrDisarm) {
    result = mc::cancel_or_disarm132(&frame.click,
                                     &frame.measure);
  }
  render_frame132(
      frame, ui, language,
      {mouse_move132(x, y), mouse_button132(true, x, y, button)},
      width, height);
  render_frame132(
      frame, ui, language,
      {mouse_move132(x, y),
       mouse_button132(false, x, y, button)},
      width, height);
  return result;
}

bool frame_screen_of(Frame132& frame, const Vec3& world,
                     float* sx, float* sy) {
  const double aspect =
      static_cast<double>(frame.viewport.width) /
      static_cast<double>(frame.viewport.height);
  return mc::project_to_screen132(frame.camera, frame.viewport,
                                  aspect, world, sx, sy) &&
         frame.viewport.contains(*sx, *sy);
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

  Frame132 frame = make_frame132();
  render_frame132(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn && frame.click_probe.drawn &&
            !frame.click.armed && frame.overlay_segments >= 5,
        "en measure section + click row + overlay drawn");
  const std::vector<std::uint8_t> en_image =
      capture("measure132_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en segments=%d footer=%s\n",
              frame.overlay_segments,
              frame.click_probe.footer.c_str());

  // Injected toggle click arms click placement.
  click_widget132(
      frame, ui, i18n::Language::En,
      (frame.click_probe.toggle_x0 + frame.click_probe.toggle_x1) *
          0.5f,
      (frame.click_probe.toggle_y0 + frame.click_probe.toggle_y1) *
          0.5f,
      width, height);
  render_frame132(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.click.armed && frame.click_probe.armed,
        "injected toggle click arms");

  // Injected viewport clicks at projected ground
  // points place and auto-finish a distance.
  float sx = 0.0f;
  float sy = 0.0f;
  check(frame_screen_of(frame, Vec3{-4, 0, -2}, &sx, &sy),
        "first click target inside viewport");
  mc::Op132 op = press_viewport132(frame, ui, i18n::Language::En,
                                   sx, sy, wf::MouseButton::Left,
                                   width, height);
  check(op.ok() && op.action == mc::Action132::Placed &&
            frame.measure.pending.size() == 1 &&
            near3(frame.measure.pending[0].pos,
                  Vec3{-4, 0, -2}, 0.05),
        "injected viewport click places point");
  check(frame_screen_of(frame, Vec3{3, 0, 2}, &sx, &sy),
        "second click target inside viewport");
  op = press_viewport132(frame, ui, i18n::Language::En, sx, sy,
                         wf::MouseButton::Left, width, height);
  check(op.ok() &&
            op.action == mc::Action132::PlacedFinished &&
            frame.measure.items.size() == 3 &&
            frame.measure.pending.empty() && frame.click.armed,
        "injected viewport click auto-finishes distance");
  render_frame132(frame, ui, i18n::Language::En, {}, width,
                  height);
  const std::vector<std::uint8_t> after_image =
      capture("measure132_en_after.png");
  check(after_image != en_image,
        "after-click frame differs from initial");

  // One more point, then injected right press
  // cancels the pending point and stays armed.
  check(frame_screen_of(frame, Vec3{0, 0, -5}, &sx, &sy),
        "third click target inside viewport");
  op = press_viewport132(frame, ui, i18n::Language::En, sx, sy,
                         wf::MouseButton::Left, width, height);
  check(op.ok() && frame.measure.pending.size() == 1,
        "third click places pending");
  op = press_viewport132(frame, ui, i18n::Language::En, sx, sy,
                         wf::MouseButton::Right, width, height);
  check(op.ok() && op.action == mc::Action132::Cancelled &&
            frame.measure.pending.empty() && frame.click.armed,
        "injected right press cancels pending");

  Frame132 zh_frame = make_frame132();
  render_frame132(zh_frame, ui, i18n::Language::ZhCn, {}, width,
                  height);
  check(zh_frame.probe.drawn && zh_frame.click_probe.drawn,
        "zh measure section + click row drawn");
  click_widget132(
      zh_frame, ui, i18n::Language::ZhCn,
      (zh_frame.click_probe.toggle_x0 +
       zh_frame.click_probe.toggle_x1) *
          0.5f,
      (zh_frame.click_probe.toggle_y0 +
       zh_frame.click_probe.toggle_y1) *
          0.5f,
      width, height);
  render_frame132(zh_frame, ui, i18n::Language::ZhCn, {}, width,
                  height);
  check(zh_frame.click.armed, "zh injected toggle click arms");
  check(frame_screen_of(zh_frame, Vec3{-4, 0, -2}, &sx, &sy),
        "zh click target inside viewport");
  op = press_viewport132(zh_frame, ui, i18n::Language::ZhCn, sx,
                         sy, wf::MouseButton::Left, width,
                         height);
  check(op.ok() && zh_frame.measure.pending.size() == 1,
        "zh injected viewport click places point");
  render_frame132(zh_frame, ui, i18n::Language::ZhCn, {}, width,
                  height);
  const std::vector<std::uint8_t> zh_image =
      capture("measure132_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf("EVIDENCE zh footer=%s\n",
              zh_frame.click_probe.footer.c_str());
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance132-20261227";
  test_flags_registration();
  test_ray();
  test_pick();
  test_state_machine();
  test_routing();
  test_atlas();
  test_frames(dir);
  std::printf("editor132 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
