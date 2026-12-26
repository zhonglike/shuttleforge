#pragma once

// Shuttleforge editor, 132nd cut B group
// (2026-12-27): measure tool viewport click
// placement -- the wiring the 131st cut named
// as its gap. Screen click -> ray through the
// live wf::Camera and the viewport rectangle ->
// nearest hit over entity bounding boxes and
// the ground plane -> the 131st-cut snap rules
// (entity snap wins over grid snap) -> the
// 131st-cut pending list, with an armed /
// place / cancel / finish state machine.
//
// Choice of file: a new header, not an extension
// of editor_measure131.h. The 131 layer is the
// measurement data model, geometry, snapping and
// section/overlay rendering; this layer is
// picking and input routing on top of it. A
// separate header keeps the 131 transactions and
// their tests untouched (zero ripple there) and
// keeps the scene/Camera include out of the 131
// header. This header includes the 131 header
// and drives its public transactions only.
//
//   1. Ray: ray_from_screen132 unprojects the
//      click through the inverse view-projection
//      of the live camera (camera.view_matrix /
//      projection_matrix, origin camera.position),
//      with the same NDC convention as
//      EditorApp::project_to_viewport /
//      viewport_ray (Vulkan NDC y down, screen y
//      grows downward), so a placed point projects
//      back onto the clicked pixel through the
//      131 overlay. The host passes the aspect it
//      projects with (EditorApp: viewport image
//      width/height, exactly as project_to_
//      viewport) and the viewport rectangle in
//      screen pixels. project_to_screen132 is the
//      matching forward projection, exported for
//      evidence and round-trip checks.
//   2. Pick: pick132 intersects the ray with
//      host-supplied entity world AABBs (slab
//      test, double precision) and the ground
//      plane y = options.ground_y. The nearest
//      surface wins; an entity wins an exact tie
//      against the ground. A ray that starts
//      inside a box hits its exit face. Hits
//      behind the camera or beyond
//      options.max_distance do not count; no
//      surface at all is a named refusal, never a
//      fabricated point. EditorApp derives each
//      box from the document object world matrix
//      (centre = world position, half extents =
//      half the world-matrix column lengths): the
//      document carries no per-entity mesh bounds,
//      so the pick volume is a unit-cube proxy
//      scaled by the world transform, axis-aligned
//      (rotation enters only through the column
//      lengths). Mesh-accurate picking is
//      NOT_VERIFIED. Hidden objects are excluded
//      by the host; locked objects stay measurable.
//   3. Snap: the raw hit point enters through
//      measure131::add_pending_point131, so the
//      131 rules apply unchanged: nearest entity
//      target inside the snap radius wins over
//      grid snap, both toggleable in the section.
//      A ground hit near an entity centre can
//      therefore land on that centre; a hit on a
//      large entity surface farther than the snap
//      radius from its centre stays on the surface.
//   4. State machine: click placement is armed
//      explicitly (section toggle / host API),
//      default off. While armed, a viewport left
//      press places a point; Distance (2 points)
//      and Angle (3 points) finish automatically
//      on the last point and stay armed for the
//      next measurement; Area finishes on Enter
//      or the section Finish button. Right press
//      or Escape cancels the pending points, and
//      with nothing pending disarms. Disarming
//      with points pending cancels them. Every
//      refusal is named (Measure132:... or the
//      propagated Measure131:... name) and
//      transactional: the measurement list, the
//      pending points and the selection are left
//      untouched; only the click status string
//      and refusal counter record the refusal,
//      exactly as in the 131 layer. If the
//      automatic finish refuses (a full
//      measurement list is the reachable case;
//      a zero-length angle arm already refuses
//      at add time), the placed point stays
//      pending and armed so the user can cancel;
//      the list is not mutated.
//   5. Routing / conflicts (audited against
//      EditorApp::handle_viewport_mouse and
//      handle_shortcuts): the viewport has no
//      entity click-selection today; left press
//      starts a gizmo-axis drag near an axis and
//      left drag orbits. While armed and hovered,
//      the measure route owns the left press and
//      the host suppresses gizmo-drag start and
//      orbit drag (suppress_gizmo_orbit132); a
//      gizmo drag already in progress keeps the
//      mouse and no point is placed. Wheel zoom
//      and WASD/QE camera move stay live while
//      armed. Escape is the global stop_play
//      chord and Enter is unbound, so the host
//      intercepts Escape/Enter for the measure
//      route only while armed, the viewport is
//      focused, no palette/find-replace overlay
//      is open and no text field wants input;
//      those overlays keep keyboard priority.
//      decide_route132 is the pure decision the
//      host feeds with those gated flags.
//   6. Registration verdict: still a section +
//      overlay of the existing Viewport panel,
//      not a new panel: registry stays 68, i18n
//      app table stays 114, palette catalog
//      unchanged. Zh copy is composed only from
//      glyphs already in the merged atlas set,
//      so the merge count stays 359 (asserted in
//      test_editor132 exactly as in the 131 cut).
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the whole-window evidence
// mirrors the editor chrome around the real
// measure section, click row and overlay, it is
// not a captured EditorApp frame. Measurements
// stay session-only (not persisted). Double-
// click finish is not wired (no double-click
// signal in InputState); Enter and the section
// Finish button finish an area. A3 is not
// authorised (a3_online_authorized=false); no
// claim of surpassing UE is made. Including
// this header needs the vendored ImGui include
// path; only .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/core/math.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_measure131.h"
#include "weftforge/editor/editor_theme108.h"
#include "weftforge/scene/scene.h"

namespace wf::editor::measure132 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// A section + overlay of the Viewport panel, not
// a panel: no registry entry, count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInViewport = true;
inline constexpr std::size_t kAppPanelCount132 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Mesh-accurate picking is not claimed: entity
// pick volumes are transform-scaled unit-cube
// proxies (header note 2).
inline constexpr bool kMeshAccuratePicking = false;
inline constexpr double kDefaultGroundY132 = 0.0;
inline constexpr double kDefaultMaxDistance132 = 1000.0;
inline constexpr double kTieEps132 = 1e-9;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Measure132:") + name + ":" + ctx;
}
inline bool finite(double value) {
  return std::isfinite(value);
}
struct DVec {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};
inline DVec to_d(const Vec3& v) {
  return DVec{static_cast<double>(v.x),
              static_cast<double>(v.y),
              static_cast<double>(v.z)};
}
inline double length(const DVec& a) {
  return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}
}  // namespace detail

// ---- Viewport rectangle + ray ---------------------
struct Rect132 {
  float x = 0.0f;
  float y = 0.0f;
  float width = 0.0f;
  float height = 0.0f;
  bool valid = false;
  bool contains(float px, float py) const {
    return valid && px >= x && px <= x + width && py >= y &&
           py <= y + height;
  }
};

struct Ray132 {
  Vec3 origin{};
  Vec3 direction{0.0f, 0.0f, -1.0f};  // normalized
};

inline std::string validate_rect132(const Rect132& rect) {
  if (!rect.valid)
    return detail::err("ViewportRectInvalidRefused", "rect");
  const double fields[4] = {rect.x, rect.y, rect.width,
                            rect.height};
  for (double field : fields)
    if (!detail::finite(field))
      return detail::err("ViewportRectInvalidRefused", "rect");
  if (rect.width <= 0.0f || rect.height <= 0.0f)
    return detail::err("ViewportRectInvalidRefused", "rect");
  return std::string();
}

inline std::string validate_camera132(const Camera& camera) {
  const std::string target_error = measure131::validate_point131(
      camera.target, "camera.target");
  if (!target_error.empty())
    return detail::err("CameraInvalidRefused", "target");
  const double fields[6] = {camera.yaw,    camera.pitch,
                            camera.distance, camera.fov_y,
                            camera.near_plane,
                            camera.far_plane};
  for (double field : fields)
    if (!detail::finite(field))
      return detail::err("CameraInvalidRefused", "field");
  if (std::fabs(static_cast<double>(camera.pitch)) > 1.55)
    return detail::err("CameraInvalidRefused", "pitch");
  if (camera.distance <= 0.0f || camera.distance > 10000.0f)
    return detail::err("CameraInvalidRefused", "distance");
  if (camera.fov_y <= 0.01f || camera.fov_y >= 3.0f)
    return detail::err("CameraInvalidRefused", "fov_y");
  if (camera.near_plane <= 0.0f ||
      camera.far_plane <= camera.near_plane ||
      camera.far_plane > 10000000.0f)
    return detail::err("CameraInvalidRefused", "planes");
  return std::string();
}

inline std::string validate_aspect132(double aspect) {
  if (!detail::finite(aspect) || aspect <= 0.0 ||
      aspect > 100.0)
    return detail::err("AspectInvalidRefused", "aspect");
  return std::string();
}

// Screen pixel -> world ray through the live
// camera. On refusal *out is untouched.
inline std::string ray_from_screen132(const Camera& camera,
                                      const Rect132& rect,
                                      double aspect,
                                      float screen_x,
                                      float screen_y,
                                      Ray132* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "ray_from_screen132");
  std::string error = validate_rect132(rect);
  if (!error.empty()) return error;
  error = validate_camera132(camera);
  if (!error.empty()) return error;
  error = validate_aspect132(aspect);
  if (!error.empty()) return error;
  if (!detail::finite(screen_x) || !detail::finite(screen_y))
    return detail::err("ClickNonFiniteRefused", "click");
  if (!rect.contains(screen_x, screen_y))
    return detail::err("ClickOutsideViewportRefused", "click");
  const Mat4 view_proj =
      camera.projection_matrix(static_cast<float>(aspect)) *
      camera.view_matrix();
  const Mat4 inverse = view_proj.inverse();
  const float ndc_x =
      2.0f * (screen_x - rect.x) / rect.width - 1.0f;
  const float ndc_y =
      2.0f * (screen_y - rect.y) / rect.height - 1.0f;
  const Vec4 near4 = inverse * Vec4{ndc_x, ndc_y, 0.0f, 1.0f};
  const Vec4 far4 = inverse * Vec4{ndc_x, ndc_y, 1.0f, 1.0f};
  if (std::fabs(near4.w) < 1e-12f ||
      std::fabs(far4.w) < 1e-12f)
    return detail::err("RayDegenerateRefused", "unproject");
  const Vec3 near_point{near4.x / near4.w, near4.y / near4.w,
                        near4.z / near4.w};
  const Vec3 far_point{far4.x / far4.w, far4.y / far4.w,
                       far4.z / far4.w};
  const Vec3 direction = (far_point - near_point).normalized();
  if (direction.length() < 0.5f)
    return detail::err("RayDegenerateRefused", "direction");
  Ray132 ray;
  ray.origin = camera.position();
  ray.direction = direction;
  const std::string origin_error =
      measure131::validate_point131(ray.origin, "ray.origin");
  if (!origin_error.empty())
    return detail::err("CameraInvalidRefused", "position");
  *out = ray;
  return std::string();
}

// Forward projection matching
// EditorApp::project_to_viewport. False when the
// inputs are invalid or the point is behind the
// camera; the outputs are then untouched.
inline bool project_to_screen132(const Camera& camera,
                                 const Rect132& rect,
                                 double aspect,
                                 const Vec3& world, float* out_x,
                                 float* out_y) {
  if (out_x == nullptr || out_y == nullptr) return false;
  if (!validate_rect132(rect).empty()) return false;
  if (!validate_camera132(camera).empty()) return false;
  if (!validate_aspect132(aspect).empty()) return false;
  if (!measure131::validate_point131(world, "project").empty())
    return false;
  const Mat4 view_proj =
      camera.projection_matrix(static_cast<float>(aspect)) *
      camera.view_matrix();
  const Vec4 clip =
      view_proj * Vec4{world.x, world.y, world.z, 1.0f};
  if (clip.w <= 1e-6f) return false;
  const float ndc_x = clip.x / clip.w;
  const float ndc_y = clip.y / clip.w;
  *out_x = rect.x + (ndc_x * 0.5f + 0.5f) * rect.width;
  *out_y = rect.y + (ndc_y * 0.5f + 0.5f) * rect.height;
  return true;
}

// ---- Picking --------------------------------------
struct EntityBox132 {
  Vec3 min{};
  Vec3 max{};
  std::string label;
};

struct PickOptions132 {
  double ground_y = kDefaultGroundY132;
  double max_distance = kDefaultMaxDistance132;
  bool use_ground = true;
};

enum class HitKind132 { None, Entity, Ground };

inline const char* hit_kind_name132(HitKind132 kind) {
  switch (kind) {
    case HitKind132::Entity: return "entity";
    case HitKind132::Ground: return "ground";
    case HitKind132::None: return "none";
  }
  return "none";
}

struct Pick132 {
  std::string error;
  HitKind132 kind = HitKind132::None;
  Vec3 point{};
  Vec3 normal{0.0f, 1.0f, 0.0f};
  double distance = 0.0;
  std::string label;
  int box_index = -1;
  bool ok() const { return error.empty(); }
};

inline std::string validate_options132(
    const PickOptions132& options) {
  if (!detail::finite(options.ground_y) ||
      std::fabs(options.ground_y) >
          measure131::kMaxCoordAbs131)
    return detail::err("GroundInvalidRefused", "options");
  if (!detail::finite(options.max_distance) ||
      options.max_distance <= 0.0 ||
      options.max_distance > 10000000.0)
    return detail::err("MaxDistanceInvalidRefused", "options");
  return std::string();
}

inline std::string validate_box132(const EntityBox132& box) {
  if (!measure131::validate_point131(box.min, "box.min")
           .empty() ||
      !measure131::validate_point131(box.max, "box.max").empty())
    return detail::err("InvalidEntityBoxRefused", box.label);
  if (box.min.x > box.max.x || box.min.y > box.max.y ||
      box.min.z > box.max.z)
    return detail::err("InvalidEntityBoxRefused", box.label);
  return std::string();
}

inline std::string validate_ray132(const Ray132& ray) {
  if (!measure131::validate_point131(ray.origin, "ray.origin")
           .empty())
    return detail::err("RayInvalidRefused", "origin");
  const detail::DVec direction = detail::to_d(ray.direction);
  const double length = detail::length(direction);
  if (!detail::finite(length) || length < 0.5 || length > 2.0)
    return detail::err("RayInvalidRefused", "direction");
  return std::string();
}

// Slab ray/AABB. On a hit returns true and the
// entry distance (exit distance when the origin
// is inside) plus the face normal.
inline bool ray_aabb132(const Ray132& ray,
                        const EntityBox132& box, double* out_t,
                        Vec3* out_normal) {
  const double origin[3] = {ray.origin.x, ray.origin.y,
                            ray.origin.z};
  const double direction[3] = {ray.direction.x, ray.direction.y,
                               ray.direction.z};
  const double lo[3] = {box.min.x, box.min.y, box.min.z};
  const double hi[3] = {box.max.x, box.max.y, box.max.z};
  double t_enter = -1e100;
  double t_exit = 1e100;
  int enter_axis = -1;
  int exit_axis = -1;
  double enter_sign = 0.0;
  double exit_sign = 0.0;
  for (int axis = 0; axis < 3; ++axis) {
    if (std::fabs(direction[axis]) < 1e-12) {
      if (origin[axis] < lo[axis] || origin[axis] > hi[axis])
        return false;
      continue;
    }
    double t0 = (lo[axis] - origin[axis]) / direction[axis];
    double t1 = (hi[axis] - origin[axis]) / direction[axis];
    double sign0 = -1.0;
    double sign1 = 1.0;
    if (t0 > t1) {
      std::swap(t0, t1);
      std::swap(sign0, sign1);
    }
    if (t0 > t_enter) {
      t_enter = t0;
      enter_axis = axis;
      enter_sign = sign0;
    }
    if (t1 < t_exit) {
      t_exit = t1;
      exit_axis = axis;
      exit_sign = sign1;
    }
    if (t_enter > t_exit) return false;
  }
  if (t_exit <= kTieEps132) return false;
  double t = t_enter;
  int axis = enter_axis;
  double sign = enter_sign;
  if (t <= kTieEps132) {
    // Origin inside (or on) the box: exit face.
    t = t_exit;
    axis = exit_axis;
    sign = exit_sign;
  }
  if (axis < 0) return false;
  if (out_t != nullptr) *out_t = t;
  if (out_normal != nullptr) {
    Vec3 normal{0.0f, 0.0f, 0.0f};
    if (axis == 0) normal.x = static_cast<float>(sign);
    if (axis == 1) normal.y = static_cast<float>(sign);
    if (axis == 2) normal.z = static_cast<float>(sign);
    *out_normal = normal;
  }
  return true;
}

// Nearest entity-box / ground-plane hit. Any
// invalid input refuses by name and no hit is
// reported; a valid ray with no surface inside
// max_distance refuses as NoSurfaceHitRefused.
inline Pick132 pick132(const Ray132& ray,
                       const std::vector<EntityBox132>& boxes,
                       const PickOptions132& options) {
  Pick132 out;
  out.error = validate_ray132(ray);
  if (!out.error.empty()) return out;
  out.error = validate_options132(options);
  if (!out.error.empty()) return out;
  for (const EntityBox132& box : boxes) {
    out.error = validate_box132(box);
    if (!out.error.empty()) return out;
  }
  const detail::DVec direction = detail::to_d(ray.direction);
  const double dir_length = detail::length(direction);
  double best_t = options.max_distance * dir_length;
  bool have_entity = false;
  double entity_t = 0.0;
  Vec3 entity_normal{0.0f, 1.0f, 0.0f};
  int entity_index = -1;
  for (std::size_t i = 0; i < boxes.size(); ++i) {
    double t = 0.0;
    Vec3 normal{0.0f, 1.0f, 0.0f};
    if (!ray_aabb132(ray, boxes[i], &t, &normal)) continue;
    if (t > best_t + kTieEps132) continue;
    if (have_entity && t >= entity_t - kTieEps132) continue;
    have_entity = true;
    entity_t = t;
    entity_normal = normal;
    entity_index = static_cast<int>(i);
  }
  bool have_ground = false;
  double ground_t = 0.0;
  if (options.use_ground &&
      std::fabs(direction.y) > 1e-12) {
    const double t =
        (options.ground_y - static_cast<double>(ray.origin.y)) /
        direction.y;
    if (t > kTieEps132 && t <= best_t + kTieEps132) {
      have_ground = true;
      ground_t = t;
    }
  }
  if (!have_entity && !have_ground) {
    out.error = detail::err("NoSurfaceHitRefused", "pick");
    return out;
  }
  // Nearest surface wins; entity wins a tie.
  const bool entity_wins =
      have_entity &&
      (!have_ground || entity_t <= ground_t + kTieEps132);
  const double t = entity_wins ? entity_t : ground_t;
  detail::DVec point = detail::to_d(ray.origin);
  point.x += direction.x * t;
  point.y += direction.y * t;
  point.z += direction.z * t;
  out.point = Vec3{static_cast<float>(point.x),
                   static_cast<float>(point.y),
                   static_cast<float>(point.z)};
  out.error =
      measure131::validate_point131(out.point, "pick.point");
  if (!out.error.empty()) {
    out.kind = HitKind132::None;
    return out;
  }
  out.distance = t * dir_length;
  if (entity_wins) {
    out.kind = HitKind132::Entity;
    out.normal = entity_normal;
    out.box_index = entity_index;
    out.label =
        boxes[static_cast<std::size_t>(entity_index)].label;
  } else {
    out.kind = HitKind132::Ground;
    out.normal = Vec3{0.0f, direction.y < 0.0 ? 1.0f : -1.0f,
                      0.0f};
    out.label = "ground";
  }
  return out;
}

// ---- Click state machine --------------------------
struct ClickState132 {
  bool armed = false;
  std::size_t placed = 0;
  std::size_t finished = 0;
  std::size_t cancelled = 0;
  std::size_t refusals = 0;
  std::string status;
  HitKind132 last_kind = HitKind132::None;
  std::string last_label;
  Vec3 last_point{};
  bool has_last = false;
};

enum class Action132 {
  None,
  Armed,
  Disarmed,
  Placed,
  PlacedFinished,
  Finished,
  Cancelled
};

inline const char* action_name132(Action132 action) {
  switch (action) {
    case Action132::Armed: return "armed";
    case Action132::Disarmed: return "disarmed";
    case Action132::Placed: return "placed";
    case Action132::PlacedFinished: return "placed_finished";
    case Action132::Finished: return "finished";
    case Action132::Cancelled: return "cancelled";
    case Action132::None: return "none";
  }
  return "none";
}

struct Op132 {
  std::string error;
  Action132 action = Action132::None;
  HitKind132 kind = HitKind132::None;
  Vec3 point{};
  std::string label;
  std::uint64_t measurement_id = 0;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline Op132 refused132(ClickState132* click,
                        const std::string& error) {
  Op132 result;
  result.error = error;
  if (click != nullptr) {
    click->status = error;
    ++click->refusals;
  }
  return result;
}
inline Op132 null_click132(const char* ctx) {
  Op132 result;
  result.error = err("NullTarget", ctx);
  return result;
}
}  // namespace detail

// Arm or disarm click placement. Disarming with
// points pending cancels them (counted); arming
// is idempotent and never touches measurements.
inline Op132 set_armed132(ClickState132* click,
                          measure131::State131* measure,
                          bool armed) {
  if (click == nullptr) return detail::null_click132("arm");
  if (measure == nullptr)
    return detail::refused132(
        click, detail::err("NullTarget", "arm.measure"));
  Op132 result;
  if (armed == click->armed) {
    result.action =
        armed ? Action132::Armed : Action132::Disarmed;
    click->status.clear();
    return result;
  }
  if (!armed && !measure->pending.empty()) {
    (void)measure131::cancel_pending131(measure);
    ++click->cancelled;
  }
  click->armed = armed;
  click->status.clear();
  result.action =
      armed ? Action132::Armed : Action132::Disarmed;
  return result;
}

// One viewport click: ray -> pick -> 131 snap +
// pending add -> automatic finish for Distance /
// Angle. Transactional per header note 4.
inline Op132 click_place132(
    ClickState132* click, measure131::State131* measure,
    const Camera& camera, const Rect132& rect, double aspect,
    float screen_x, float screen_y,
    const std::vector<EntityBox132>& boxes,
    const std::vector<measure131::SnapTarget131>& snap_targets,
    const PickOptions132& options) {
  if (click == nullptr) return detail::null_click132("click");
  if (measure == nullptr)
    return detail::refused132(
        click, detail::err("NullTarget", "click.measure"));
  if (!click->armed)
    return detail::refused132(
        click, detail::err("NotArmedRefused", "click"));
  Ray132 ray;
  const std::string ray_error = ray_from_screen132(
      camera, rect, aspect, screen_x, screen_y, &ray);
  if (!ray_error.empty())
    return detail::refused132(click, ray_error);
  const Pick132 pick = pick132(ray, boxes, options);
  if (!pick.ok()) return detail::refused132(click, pick.error);
  const measure131::OpResult131 added =
      measure131::add_pending_point131(measure, pick.point,
                                       snap_targets);
  if (!added.ok()) return detail::refused132(click, added.error);
  ++click->placed;
  click->last_kind = pick.kind;
  click->last_label = pick.label;
  click->last_point = measure->pending.back().pos;
  click->has_last = true;
  Op132 result;
  result.action = Action132::Placed;
  result.kind = pick.kind;
  result.point = click->last_point;
  result.label = pick.label;
  const bool auto_finish =
      measure->mode != measure131::Kind131::Area &&
      measure->pending.size() >=
          measure131::max_pending131(measure->mode);
  if (!auto_finish) {
    click->status.clear();
    return result;
  }
  const measure131::OpResult131 finished =
      measure131::finish_pending131(measure);
  if (!finished.ok()) {
    // The point stays pending and armed so the
    // user can cancel; the list is untouched.
    Op132 refused = detail::refused132(click, finished.error);
    refused.action = Action132::Placed;
    refused.kind = pick.kind;
    refused.point = result.point;
    refused.label = pick.label;
    return refused;
  }
  ++click->finished;
  click->status.clear();
  result.action = Action132::PlacedFinished;
  result.measurement_id = finished.id;
  return result;
}

// Right press / Escape: cancel pending points,
// or disarm when nothing is pending.
inline Op132 cancel_or_disarm132(
    ClickState132* click, measure131::State131* measure) {
  if (click == nullptr) return detail::null_click132("cancel");
  if (measure == nullptr)
    return detail::refused132(
        click, detail::err("NullTarget", "cancel.measure"));
  if (!click->armed)
    return detail::refused132(
        click, detail::err("NotArmedRefused", "cancel"));
  Op132 result;
  click->status.clear();
  if (!measure->pending.empty()) {
    (void)measure131::cancel_pending131(measure);
    ++click->cancelled;
    result.action = Action132::Cancelled;
    return result;
  }
  click->armed = false;
  result.action = Action132::Disarmed;
  return result;
}

// Enter / section Finish: finish the pending
// measurement (the Area path; Distance and Angle
// normally auto-finish on their last click).
inline Op132 finish_click132(ClickState132* click,
                             measure131::State131* measure) {
  if (click == nullptr) return detail::null_click132("finish");
  if (measure == nullptr)
    return detail::refused132(
        click, detail::err("NullTarget", "finish.measure"));
  if (!click->armed)
    return detail::refused132(
        click, detail::err("NotArmedRefused", "finish"));
  const measure131::OpResult131 finished =
      measure131::finish_pending131(measure);
  if (!finished.ok())
    return detail::refused132(click, finished.error);
  ++click->finished;
  click->status.clear();
  Op132 result;
  result.action = Action132::Finished;
  result.measurement_id = finished.id;
  return result;
}

inline std::string describe132(const ClickState132& click,
                               const measure131::State131&
                                   measure) {
  std::string out = "measure132 armed=";
  out += click.armed ? "1" : "0";
  out += " pending=" + std::to_string(measure.pending.size());
  out += " items=" + std::to_string(measure.items.size());
  out += " placed=" + std::to_string(click.placed);
  out += " finished=" + std::to_string(click.finished);
  out += " cancelled=" + std::to_string(click.cancelled);
  out += " last=";
  out += hit_kind_name132(click.last_kind);
  if (!click.last_label.empty())
    out += ":" + click.last_label;
  out += " registry=68";
  if (!click.status.empty()) out += " status=" + click.status;
  return out;
}

// ---- Routing decision -----------------------------
enum class Route132 { Ignore, Place, CancelOrDisarm, Finish };

// Pure route decision. The host gates the
// escape/enter flags (armed + viewport focused
// + no overlay + no text input, header note 5)
// and passes them only when the measure route
// owns the keyboard. A gizmo drag in progress
// keeps the mouse: no placement mid-drag.
inline Route132 decide_route132(bool armed, bool hovered,
                                bool gizmo_dragging,
                                bool left_pressed,
                                bool right_pressed,
                                bool escape_pressed,
                                bool enter_pressed) {
  if (!armed) return Route132::Ignore;
  if (escape_pressed) return Route132::CancelOrDisarm;
  if (enter_pressed) return Route132::Finish;
  if (gizmo_dragging) return Route132::Ignore;
  if (hovered && right_pressed)
    return Route132::CancelOrDisarm;
  if (hovered && left_pressed) return Route132::Place;
  return Route132::Ignore;
}

// While armed and hovered the measure route owns
// the left button: the host suppresses gizmo
// drag start and orbit drag.
inline bool suppress_gizmo_orbit132(bool armed, bool hovered) {
  return armed && hovered;
}

// ---- Copy + rendering -----------------------------
struct Copy132 {
  const char* toggle = "Click place";
  const char* hint =
      "click: place  right/Esc: cancel  Enter: finish";
  const char* armed = "armed";
  const char* ground = "ground";
  const char* entity = "entity";
};

inline Copy132 copy132(i18n106::Language language) {
  Copy132 copy;
  if (language == i18n106::Language::ZhCn) {
    // Glyphs only from the merged atlas set
    // (header note 6): no ripple.
    copy.toggle = "放置";
    copy.hint = "放置 取消 回车 保存";
    copy.armed = "选中";
    copy.ground = "地面";
    copy.entity = "实体";
  }
  return copy;
}

inline std::vector<std::string> drawn_zh_copy132() {
  const Copy132 copy = copy132(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.toggle);
  out.push_back(copy.hint);
  out.push_back(copy.armed);
  out.push_back(copy.ground);
  out.push_back(copy.entity);
  return out;
}

struct Probe132 {
  bool drawn = false;
  bool armed = false;
  std::string footer;
  float toggle_x0 = 0.0f;
  float toggle_y0 = 0.0f;
  float toggle_x1 = 0.0f;
  float toggle_y1 = 0.0f;
};

// Click-placement row under the 131 measure
// section, inside the same Viewport panel.
// Returns the standing named refusal.
inline std::string render_click132(
    ClickState132* click, measure131::State131* measure,
    const theme108::Theme& theme, i18n106::Language language,
    Probe132* probe) {
  if (click == nullptr)
    return detail::err("NullTarget", "render_click132");
  if (measure == nullptr)
    return detail::err("NullTarget", "render_click132.measure");
  const Copy132 copy = copy132(language);
  Probe132 local_probe;
  local_probe.drawn = true;
  bool armed = click->armed;
  if (ImGui::Checkbox(copy.toggle, &armed))
    (void)set_armed132(click, measure, armed);
  const ImVec2 rect_min = ImGui::GetItemRectMin();
  const ImVec2 rect_max = ImGui::GetItemRectMax();
  local_probe.toggle_x0 = rect_min.x;
  local_probe.toggle_y0 = rect_min.y;
  local_probe.toggle_x1 = rect_max.x;
  local_probe.toggle_y1 = rect_max.y;
  ImGui::SameLine();
  const theme108::Color secondary =
      theme.color_or(theme108::Token::TextSecondary,
                     theme108::gray(128));
  ImGui::TextColored(
      theme108::to_imvec4(secondary, 1.0f), "%s",
      click->armed ? copy.hint : copy.toggle);
  std::string footer = copy.toggle;
  footer += ": ";
  footer += click->armed ? copy.armed : "-";
  footer += " ";
  footer += std::to_string(measure->pending.size());
  if (click->has_last) {
    footer += " ";
    footer += click->last_kind == HitKind132::Entity
                  ? copy.entity
                  : copy.ground;
    if (!click->last_label.empty())
      footer += ":" + click->last_label;
  }
  if (!click->status.empty()) footer += "  " + click->status;
  local_probe.footer = footer;
  local_probe.armed = click->armed;
  const theme108::Color text =
      theme.color_or(theme108::Token::Text, theme108::gray(128));
  ImGui::TextColored(theme108::to_imvec4(text, 1.0f), "%s",
                     footer.c_str());
  if (probe != nullptr) *probe = local_probe;
  return click->status;
}

// Armed cursor ring at the mouse position inside
// the viewport. Returns true when drawn.
inline bool draw_cursor132(const ClickState132& click,
                           const theme108::Theme& theme,
                           float mouse_x, float mouse_y,
                           bool hovered) {
  if (!click.armed || !hovered) return false;
  if (!detail::finite(mouse_x) || !detail::finite(mouse_y))
    return false;
  const theme108::Color accent =
      theme.color_or(theme108::Token::Accent,
                     theme108::gray(128));
  const ImU32 color = IM_COL32(accent.r, accent.g, accent.b,
                               255);
  ImDrawList* draw = ImGui::GetWindowDrawList();
  draw->AddCircle(ImVec2(mouse_x, mouse_y), 9.0f, color, 24,
                  2.0f);
  draw->AddLine(ImVec2(mouse_x - 13.0f, mouse_y),
                ImVec2(mouse_x - 4.0f, mouse_y), color, 2.0f);
  draw->AddLine(ImVec2(mouse_x + 4.0f, mouse_y),
                ImVec2(mouse_x + 13.0f, mouse_y), color, 2.0f);
  draw->AddLine(ImVec2(mouse_x, mouse_y - 13.0f),
                ImVec2(mouse_x, mouse_y - 4.0f), color, 2.0f);
  draw->AddLine(ImVec2(mouse_x, mouse_y + 4.0f),
                ImVec2(mouse_x, mouse_y + 13.0f), color, 2.0f);
  return true;
}

}  // namespace wf::editor::measure132
