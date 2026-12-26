#pragma once

// Shuttleforge editor step 5 (fifty-fifth cut, 2026-12-26):
// viewport camera manipulation, data layer. Orbit / pan /
// zoom over a target+distance orbit camera with pitch and
// distance clamping, plus the gizmo mode state
// (none/translate/rotate/scale) and deterministic gizmo
// delta application to a position/rotation/scale triple.
// All math is double-precision and closed-form (no frame
// integration, no smoothing state), so the same input
// sequence always lands on the same camera. Invalid state
// or non-finite input is a named refusal and leaves the
// camera untouched; clamping is reported, never silent.
// Convention: yaw=0/pitch=0 puts the eye at target+(0,0,d)
// looking down -Z, yaw rotates about +Y, pitch is eye
// elevation. Header-only; real-window mouse input and
// real GPU rendering NOT_VERIFIED.

#include <cmath>
#include <cstdint>
#include <string>

namespace wf::editor::camera55 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealGpuVerified = false;
inline constexpr double kPi = 3.14159265358979323846;
inline constexpr double kDefaultMinDistance = 0.1;
inline constexpr double kDefaultMaxDistance = 10000.0;
inline constexpr double kDefaultMaxPitchDeg = 89.0;

struct DVec3 {
  double x = 0.0, y = 0.0, z = 0.0;
  DVec3 operator+(const DVec3& o) const {
    return {x + o.x, y + o.y, z + o.z};
  }
  DVec3 operator-(const DVec3& o) const {
    return {x - o.x, y - o.y, z - o.z};
  }
  DVec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  double dot(const DVec3& o) const {
    return x * o.x + y * o.y + z * o.z;
  }
  DVec3 cross(const DVec3& o) const {
    return {y * o.z - z * o.y, z * o.x - x * o.z,
            x * o.y - y * o.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
  bool finite() const {
    return std::isfinite(x) && std::isfinite(y) &&
           std::isfinite(z);
  }
};

inline double clampd(double v, double lo, double hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
// Wrap to (-180, 180].
inline double wrap_degrees(double deg) {
  double w = std::fmod(deg + 180.0, 360.0);
  if (w <= 0.0) w += 360.0;
  return w - 180.0;
}

enum class GizmoMode { None, Translate, Rotate, Scale };
inline const char* gizmo_mode_name(GizmoMode m) {
  switch (m) {
    case GizmoMode::None: return "none";
    case GizmoMode::Translate: return "translate";
    case GizmoMode::Rotate: return "rotate";
    case GizmoMode::Scale: return "scale";
  }
  return "?";
}

struct OrbitCamera {
  DVec3 target{0.0, 0.0, 0.0};
  double yaw_deg = 0.0;
  double pitch_deg = 0.0;
  double distance = 10.0;
  double min_distance = kDefaultMinDistance;
  double max_distance = kDefaultMaxDistance;
  double max_pitch_deg = kDefaultMaxPitchDeg;
};

// "" when the camera state is usable. A distance/pitch
// outside its clamp range is invalid state (callers go
// through the ops below, which clamp), not silently fixed.
inline std::string validate_camera(const OrbitCamera& c) {
  if (!c.target.finite()) return "CameraTargetNotFinite";
  if (!std::isfinite(c.yaw_deg) || !std::isfinite(c.pitch_deg))
    return "CameraAnglesNotFinite";
  if (!(c.min_distance > 0.0) ||
      !(c.max_distance >= c.min_distance) ||
      !std::isfinite(c.max_distance))
    return "CameraDistanceRangeInvalid:min=" +
           std::to_string(c.min_distance) +
           ":max=" + std::to_string(c.max_distance);
  if (!(c.max_pitch_deg > 0.0) || c.max_pitch_deg >= 90.0)
    return "CameraPitchLimitInvalid:max_pitch=" +
           std::to_string(c.max_pitch_deg) +
           ":expected=0<max_pitch<90";
  if (!std::isfinite(c.distance) ||
      c.distance < c.min_distance ||
      c.distance > c.max_distance)
    return "CameraDistanceOutOfRange:distance=" +
           std::to_string(c.distance) + ":range=" +
           std::to_string(c.min_distance) + ".." +
           std::to_string(c.max_distance);
  if (c.pitch_deg < -c.max_pitch_deg ||
      c.pitch_deg > c.max_pitch_deg)
    return "CameraPitchOutOfRange:pitch=" +
           std::to_string(c.pitch_deg) + ":range=-" +
           std::to_string(c.max_pitch_deg) + ".." +
           std::to_string(c.max_pitch_deg);
  return "";
}

inline DVec3 eye_position(const OrbitCamera& c) {
  const double yaw = c.yaw_deg * kPi / 180.0;
  const double pitch = c.pitch_deg * kPi / 180.0;
  const double cp = std::cos(pitch);
  return c.target +
         DVec3{cp * std::sin(yaw), std::sin(pitch),
               cp * std::cos(yaw)} *
             c.distance;
}
inline DVec3 forward_dir(const OrbitCamera& c) {
  const DVec3 f = c.target - eye_position(c);
  const double len = f.length();
  return len > 0.0 ? f * (1.0 / len) : DVec3{0.0, 0.0, -1.0};
}
inline DVec3 right_dir(const OrbitCamera& c) {
  // Pitch is clamped below 90, so forward is never
  // parallel to world up and this never degenerates.
  const DVec3 r = forward_dir(c).cross(DVec3{0.0, 1.0, 0.0});
  const double len = r.length();
  return len > 0.0 ? r * (1.0 / len) : DVec3{1.0, 0.0, 0.0};
}
inline DVec3 up_dir(const OrbitCamera& c) {
  return right_dir(c).cross(forward_dir(c));
}

struct CameraOpResult {
  std::string error;  // "" when applied
  bool clamped = false;
  double yaw_deg = 0.0;
  double pitch_deg = 0.0;
  double distance = 0.0;
  DVec3 target;
  bool ok() const { return error.empty(); }
};

inline CameraOpResult op_snapshot(const OrbitCamera& c,
                                  bool clamped) {
  CameraOpResult out;
  out.clamped = clamped;
  out.yaw_deg = c.yaw_deg;
  out.pitch_deg = c.pitch_deg;
  out.distance = c.distance;
  out.target = c.target;
  return out;
}

// Drag-orbit: dx>0 yaws right, dy>0 pitches the eye up.
// Yaw wraps to (-180,180]; pitch clamps to +-max_pitch
// and reports clamped=true.
inline CameraOpResult orbit(OrbitCamera& c, double dx_px,
                            double dy_px,
                            double deg_per_px = 0.25) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!std::isfinite(dx_px) || !std::isfinite(dy_px) ||
      !(deg_per_px > 0.0) || !std::isfinite(deg_per_px)) {
    out.error = "CameraOrbitInputInvalid:dx=" +
                std::to_string(dx_px) +
                ":dy=" + std::to_string(dy_px) +
                ":deg_per_px=" + std::to_string(deg_per_px);
    return out;
  }
  c.yaw_deg = wrap_degrees(c.yaw_deg + dx_px * deg_per_px);
  const double want_pitch = c.pitch_deg + dy_px * deg_per_px;
  const double clamped_pitch =
      clampd(want_pitch, -c.max_pitch_deg, c.max_pitch_deg);
  c.pitch_deg = clamped_pitch;
  return op_snapshot(c, clamped_pitch != want_pitch);
}

// Screen-space pan: dragging right/down moves the scene
// with the cursor, i.e. the target moves left/up in
// camera space. World-per-pixel is exact at the target
// depth: 2*distance*tan(fov_y/2)/viewport_height_px.
inline CameraOpResult pan(OrbitCamera& c, double dx_px,
                          double dy_px,
                          double viewport_height_px,
                          double fov_y_deg = 45.0) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!std::isfinite(dx_px) || !std::isfinite(dy_px) ||
      !(viewport_height_px > 0.0) ||
      !std::isfinite(viewport_height_px) ||
      !(fov_y_deg > 0.0) || !(fov_y_deg < 180.0)) {
    out.error = "CameraPanInputInvalid:dx=" +
                std::to_string(dx_px) +
                ":dy=" + std::to_string(dy_px) +
                ":viewport_h=" +
                std::to_string(viewport_height_px) +
                ":fov_y=" + std::to_string(fov_y_deg);
    return out;
  }
  const double world_per_px =
      2.0 * c.distance *
      std::tan(fov_y_deg * kPi / 360.0) / viewport_height_px;
  c.target = c.target - right_dir(c) * (dx_px * world_per_px) +
             up_dir(c) * (dy_px * world_per_px);
  return op_snapshot(c, false);
}

// Wheel zoom: steps>0 zooms in. distance *= exp(-0.1*steps)
// (one notch ~ 0.905x), then clamps to the distance range
// and reports clamped=true instead of silently sticking.
inline CameraOpResult zoom(OrbitCamera& c, double steps) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!std::isfinite(steps) || steps < -1000.0 ||
      steps > 1000.0) {
    out.error = "CameraZoomInputInvalid:steps=" +
                std::to_string(steps) + ":range=-1000..1000";
    return out;
  }
  const double want = c.distance * std::exp(-0.1 * steps);
  const double clamped =
      clampd(want, c.min_distance, c.max_distance);
  c.distance = clamped;
  return op_snapshot(c, clamped != want);
}

// Set distance directly (frame/focus helpers, numeric
// field). Clamps like zoom; non-finite is refused.
inline CameraOpResult dolly_to(OrbitCamera& c, double distance) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!std::isfinite(distance) || !(distance > 0.0)) {
    out.error = "CameraDollyInputInvalid:distance=" +
                std::to_string(distance);
    return out;
  }
  const double clamped =
      clampd(distance, c.min_distance, c.max_distance);
  c.distance = clamped;
  return op_snapshot(c, clamped != distance);
}

// Focus a point, keeping angles; optionally also set the
// distance (<=0 keeps the current one).
inline CameraOpResult focus(OrbitCamera& c, DVec3 target,
                            double distance = 0.0) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!target.finite()) {
    out.error = "CameraTargetNotFinite";
    return out;
  }
  bool clamped = false;
  if (distance > 0.0) {
    if (!std::isfinite(distance)) {
      out.error = "CameraDollyInputInvalid:distance=" +
                  std::to_string(distance);
      return out;
    }
    const double cl =
        clampd(distance, c.min_distance, c.max_distance);
    clamped = cl != distance;
    c.distance = cl;
  }
  c.target = target;
  return op_snapshot(c, clamped);
}

// Frame a bounding sphere: distance = radius/sin(fov_y/2)
// so the sphere fits vertically, then clamps (a sphere
// too large for max_distance reports clamped, the caller
// must not claim it fits).
inline CameraOpResult frame_bounds(OrbitCamera& c, DVec3 center,
                                   double radius,
                                   double fov_y_deg = 45.0) {
  CameraOpResult out;
  out.error = validate_camera(c);
  if (!out.error.empty()) return out;
  if (!center.finite()) {
    out.error = "CameraTargetNotFinite";
    return out;
  }
  if (!std::isfinite(radius) || !(radius > 0.0) ||
      !(fov_y_deg > 0.0) || !(fov_y_deg < 180.0)) {
    out.error = "CameraFrameInputInvalid:radius=" +
                std::to_string(radius) +
                ":fov_y=" + std::to_string(fov_y_deg);
    return out;
  }
  const double want =
      radius / std::sin(fov_y_deg * kPi / 360.0);
  const double clamped =
      clampd(want, c.min_distance, c.max_distance);
  c.target = center;
  c.distance = clamped;
  return op_snapshot(c, clamped != want);
}

// ---- Gizmo ---------------------------------------------------
// Mode state plus deterministic delta application. The
// data layer owns no selection: a gizmo drag with no
// selection, or in mode none, is a named refusal rather
// than a transform of nothing.
struct GizmoState {
  GizmoMode mode = GizmoMode::None;
  bool has_selection = false;
  std::uint64_t mode_changes = 0;
};

inline std::string set_gizmo_mode(GizmoState& g, GizmoMode mode) {
  if (mode != g.mode) {
    g.mode = mode;
    ++g.mode_changes;
  }
  return "";
}
inline std::string set_gizmo_selection(GizmoState& g,
                                       bool has_selection) {
  g.has_selection = has_selection;
  return "";
}

struct GizmoTransform {
  DVec3 position{0.0, 0.0, 0.0};
  DVec3 rotation_deg{0.0, 0.0, 0.0};  // euler, wrapped
  DVec3 scale{1.0, 1.0, 1.0};
};
struct GizmoAxisMask {
  bool x = true, y = true, z = true;
  bool any() const { return x || y || z; }
};
struct GizmoResult {
  std::string error;
  GizmoTransform transform;
  bool clamped = false;  // scale hit the positive floor
  bool ok() const { return error.empty(); }
};
inline constexpr double kGizmoMinScale = 1e-4;

// Apply one gizmo drag delta in the current mode:
// translate adds delta (masked axes), rotate adds degrees
// and wraps each axis to (-180,180], scale multiplies by
// (1+delta) per masked axis with a positive floor
// (clamped reported). Unmasked axes are untouched.
inline GizmoResult apply_gizmo_delta(const GizmoState& g,
                                     const GizmoTransform& in,
                                     DVec3 delta,
                                     GizmoAxisMask mask = {}) {
  GizmoResult out;
  out.transform = in;
  if (g.mode == GizmoMode::None) {
    out.error = "GizmoModeNone:no_active_gizmo";
    return out;
  }
  if (!g.has_selection) {
    out.error = "GizmoNoSelection:mode=" +
                std::string(gizmo_mode_name(g.mode));
    return out;
  }
  if (!delta.finite() || !in.position.finite() ||
      !in.rotation_deg.finite() || !in.scale.finite()) {
    out.error = "GizmoDeltaNotFinite:mode=" +
                std::string(gizmo_mode_name(g.mode));
    return out;
  }
  if (!mask.any()) {
    out.error = "GizmoAxisMaskEmpty:mode=" +
                std::string(gizmo_mode_name(g.mode));
    return out;
  }
  const bool m[3] = {mask.x, mask.y, mask.z};
  const double d[3] = {delta.x, delta.y, delta.z};
  double pos[3] = {in.position.x, in.position.y, in.position.z};
  double rot[3] = {in.rotation_deg.x, in.rotation_deg.y,
                   in.rotation_deg.z};
  double scl[3] = {in.scale.x, in.scale.y, in.scale.z};
  for (int i = 0; i < 3; ++i) {
    if (!m[i]) continue;
    switch (g.mode) {
      case GizmoMode::Translate: pos[i] += d[i]; break;
      case GizmoMode::Rotate:
        rot[i] = wrap_degrees(rot[i] + d[i]);
        break;
      case GizmoMode::Scale: {
        const double want = scl[i] * (1.0 + d[i]);
        const double cl =
            want < kGizmoMinScale ? kGizmoMinScale : want;
        out.clamped = out.clamped || cl != want;
        scl[i] = cl;
        break;
      }
      case GizmoMode::None: break;
    }
  }
  out.transform.position = {pos[0], pos[1], pos[2]};
  out.transform.rotation_deg = {rot[0], rot[1], rot[2]};
  out.transform.scale = {scl[0], scl[1], scl[2]};
  return out;
}

inline std::string describe_camera(const OrbitCamera& c,
                                   const GizmoState& g) {
  const DVec3 eye = eye_position(c);
  return "ViewportCamera target=(" +
         std::to_string(c.target.x) + "," +
         std::to_string(c.target.y) + "," +
         std::to_string(c.target.z) + ") eye=(" +
         std::to_string(eye.x) + "," + std::to_string(eye.y) +
         "," + std::to_string(eye.z) +
         ") yaw=" + std::to_string(c.yaw_deg) +
         " pitch=" + std::to_string(c.pitch_deg) +
         " distance=" + std::to_string(c.distance) +
         " gizmo=" + gizmo_mode_name(g.mode) +
         " real_window=NOT_VERIFIED real_gpu=NOT_VERIFIED";
}

}  // namespace wf::editor::camera55
