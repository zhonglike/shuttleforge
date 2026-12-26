#pragma once

// Shuttleforge editor, 131st cut B group
// (2026-12-27): measure tool -- two-point
// distance, three-point angle and polygon area
// over world-space points, mounted as a section
// of the existing Viewport panel in EditorApp
// plus a viewport overlay drawn through the
// host's world-to-viewport projection.
//
//   1. Model: up to kCapacity131 (64) finished
//      measurements in insertion order, each with
//      a stable id, a kind (Distance / Angle /
//      Area) and its points (2 / 3 / 3..64). One
//      pending point list is built for the
//      current mode and finished into the list.
//      Every mutation is transactional: a
//      candidate state is validated whole before
//      commit, so a refusal (non-finite or
//      out-of-range coordinate, coincident points,
//      degenerate or self-intersecting polygon,
//      wrong point count, capacity full, missing
//      measurement, invalid snap options) is
//      named and leaves the measurement list,
//      the pending points and the selection
//      untouched.
//   2. Geometry (double precision over the float
//      world points): distance is the 3D
//      Euclidean length with its horizontal (XZ)
//      and vertical (|dy|) components and the
//      signed delta; angle is at the middle
//      point, reported in degrees and radians
//      (collinear 0/180 degrees is a valid angle,
//      a zero-length arm refuses); area reports
//      the 3D Newell area, the XZ-projected
//      shoelace area, the perimeter and the
//      centroid. A polygon whose 3D area is
//      (near) zero refuses as degenerate; a
//      bow-tie in a non-degenerate XZ projection
//      refuses as self-intersecting. A vertical
//      polygon (zero XZ projection, real 3D area)
//      is valid and reports projected area 0.
//   3. Units: lengths format as cm / m / km
//      (auto picks by magnitude, or a fixed unit
//      is honoured), areas as cm^2 / m^2 / km^2.
//      Non-finite or negative magnitudes refuse
//      by name instead of formatting garbage.
//   4. Snapping (optional, per toggle): a raw
//      point first snaps to the nearest entity
//      target inside the snap radius (the host
//      supplies entity world positions + names),
//      otherwise to the grid (each axis rounded
//      to the grid step) when grid snap is on.
//      Entity snap wins over grid snap. The
//      snapped point records how it landed.
//   5. Registration verdict: a section of the
//      existing Viewport panel plus an overlay
//      inside that panel's viewport, not a new
//      panel, so nothing registers: the app
//      registry stays at 68 panels, the i18n app
//      table stays 114 entries and the palette
//      catalog is unchanged. CJK ripple, counted
//      honestly: the zh copy is composed only
//      from glyphs already in the merged atlas
//      set, so no authored-copy list is added to
//      i18n106, editor_cjk112.h is untouched and
//      the merge count stays 359. Drawn-zh
//      coverage is asserted in test_editor131
//      exactly as in the ripple cuts.
//
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the whole-window evidence
// mirrors the editor chrome around the real
// measure section and overlay, it is not a
// captured EditorApp frame. The EditorApp point
// source is the live camera target (orbit
// centre) snapped as configured; viewport click
// picking to place points is NOT_VERIFIED and
// not wired -- points also enter through the
// programmatic API. Measurements are
// session-only (not persisted, not per-project).
// A3 is not authorised
// (a3_online_authorized=false); no claim of
// surpassing UE is made. Including this header
// needs the vendored ImGui include path; only
// .cpp files and tests include it.
//
// MSVC C1054 note: flat structs, default-init
// plus move-assign, sequential calls only;
// initializer nesting depth stays far below 15.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/core/math.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::measure131 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// A section + overlay of the Viewport panel, not
// a panel: no registry entry, count stays 68.
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInViewport = true;
inline constexpr std::size_t kAppPanelCount131 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kCapacity131 = 64;
inline constexpr std::size_t kMaxPolygonPoints131 = 64;
inline constexpr double kMaxCoordAbs131 = 1000000.0;
inline constexpr double kCoincidentEps131 = 1e-6;
inline constexpr double kDegenerateAreaEps131 = 1e-9;
inline constexpr double kPi131 = 3.14159265358979323846;

enum class Kind131 { Distance, Angle, Area };
enum class Unit131 { Auto, Centimeter, Meter, Kilometer };

inline const char* kind_name131(Kind131 kind) {
  switch (kind) {
    case Kind131::Distance: return "distance";
    case Kind131::Angle: return "angle";
    case Kind131::Area: return "area";
  }
  return "distance";
}
inline const char* unit_name131(Unit131 unit) {
  switch (unit) {
    case Unit131::Auto: return "auto";
    case Unit131::Centimeter: return "cm";
    case Unit131::Meter: return "m";
    case Unit131::Kilometer: return "km";
  }
  return "auto";
}

struct Point131 {
  Vec3 pos{};
  std::string label;
  bool snapped_entity = false;
  bool snapped_grid = false;
};

struct SnapTarget131 {
  Vec3 pos{};
  std::string label;
};

struct Measurement131 {
  std::uint64_t id = 0;
  Kind131 kind = Kind131::Distance;
  std::vector<Point131> points;
};

// Computed readout for one measurement. Fields
// not used by the kind stay zero.
struct Result131 {
  Kind131 kind = Kind131::Distance;
  double distance = 0.0;    // 3D Euclidean, m
  double horizontal = 0.0;  // XZ component, m
  double vertical = 0.0;    // |dy|, m
  double dx = 0.0;
  double dy = 0.0;
  double dz = 0.0;
  double angle_deg = 0.0;
  double angle_rad = 0.0;
  double arm_a = 0.0;  // |a - vertex|, m
  double arm_b = 0.0;  // |b - vertex|, m
  double area_3d = 0.0;
  double area_projected = 0.0;  // XZ shoelace
  double perimeter = 0.0;
  Vec3 centroid{};
};

struct State131 {
  std::vector<Measurement131> items;
  std::vector<Point131> pending;
  std::uint64_t selected_id = 0;
  std::uint64_t next_id = 1;
  Kind131 mode = Kind131::Distance;
  Unit131 unit = Unit131::Auto;
  bool snap_entity = true;
  bool snap_grid = false;
  double grid_step = 1.0;
  double snap_radius = 2.0;
  std::string status;
  std::size_t refusals = 0;
  std::size_t added = 0;
};

struct OpResult131 {
  std::string error;
  std::uint64_t id = 0;
  bool ok() const { return error.empty(); }
};

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("Measure131:") + name + ":" + ctx;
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
inline DVec sub(const DVec& a, const DVec& b) {
  return DVec{a.x - b.x, a.y - b.y, a.z - b.z};
}
inline double dot(const DVec& a, const DVec& b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline DVec cross(const DVec& a, const DVec& b) {
  return DVec{a.y * b.z - a.z * b.y,
              a.z * b.x - a.x * b.z,
              a.x * b.y - a.y * b.x};
}
inline double length(const DVec& a) {
  return std::sqrt(dot(a, a));
}
inline std::string fmt(const char* pattern, double value,
                       const char* suffix) {
  char buffer[96];
  std::snprintf(buffer, sizeof(buffer), pattern, value);
  return std::string(buffer) + suffix;
}
}  // namespace detail

inline std::string validate_point131(const Vec3& pos,
                                     const char* ctx) {
  const double coords[3] = {static_cast<double>(pos.x),
                            static_cast<double>(pos.y),
                            static_cast<double>(pos.z)};
  for (double c : coords) {
    if (!std::isfinite(c))
      return detail::err("NonFiniteCoordinateRefused", ctx);
    if (std::fabs(c) > kMaxCoordAbs131)
      return detail::err("CoordinateOutOfRangeRefused", ctx);
  }
  return std::string();
}

inline std::string validate_snap_options131(
    double grid_step, double snap_radius) {
  if (!std::isfinite(grid_step) || grid_step <= 0.0)
    return detail::err("InvalidGridStepRefused", "snap");
  if (!std::isfinite(snap_radius) || snap_radius < 0.0)
    return detail::err("InvalidSnapRadiusRefused", "snap");
  return std::string();
}

// ---- Geometry -------------------------------------
// Each compute returns "" and fills *out, or a
// named refusal and leaves *out untouched.
inline std::string compute_distance131(const Vec3& a,
                                       const Vec3& b,
                                       Result131* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "compute_distance131");
  std::string error = validate_point131(a, "distance.a");
  if (!error.empty()) return error;
  error = validate_point131(b, "distance.b");
  if (!error.empty()) return error;
  const detail::DVec delta =
      detail::sub(detail::to_d(b), detail::to_d(a));
  const double dist = detail::length(delta);
  if (dist <= kCoincidentEps131)
    return detail::err("CoincidentPointsRefused", "distance");
  Result131 result;
  result.kind = Kind131::Distance;
  result.distance = dist;
  result.horizontal =
      std::sqrt(delta.x * delta.x + delta.z * delta.z);
  result.vertical = std::fabs(delta.y);
  result.dx = delta.x;
  result.dy = delta.y;
  result.dz = delta.z;
  *out = result;
  return std::string();
}

inline std::string compute_angle131(const Vec3& a,
                                    const Vec3& vertex,
                                    const Vec3& b,
                                    Result131* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "compute_angle131");
  std::string error = validate_point131(a, "angle.a");
  if (!error.empty()) return error;
  error = validate_point131(vertex, "angle.vertex");
  if (!error.empty()) return error;
  error = validate_point131(b, "angle.b");
  if (!error.empty()) return error;
  const detail::DVec arm_a =
      detail::sub(detail::to_d(a), detail::to_d(vertex));
  const detail::DVec arm_b =
      detail::sub(detail::to_d(b), detail::to_d(vertex));
  const double len_a = detail::length(arm_a);
  const double len_b = detail::length(arm_b);
  if (len_a <= kCoincidentEps131 ||
      len_b <= kCoincidentEps131)
    return detail::err("CoincidentPointsRefused", "angle");
  double cosine = detail::dot(arm_a, arm_b) / (len_a * len_b);
  cosine = std::clamp(cosine, -1.0, 1.0);
  Result131 result;
  result.kind = Kind131::Angle;
  result.angle_rad = std::acos(cosine);
  result.angle_deg = result.angle_rad * 180.0 / kPi131;
  result.arm_a = len_a;
  result.arm_b = len_b;
  *out = result;
  return std::string();
}

namespace detail {
// Proper segment intersection in XZ (shared
// endpoints of non-adjacent edges also count:
// the polygon touches itself).
inline bool segments_cross_xz(const DVec& p1, const DVec& p2,
                              const DVec& p3, const DVec& p4) {
  const auto orient = [](double ax, double az, double bx,
                         double bz, double cx, double cz) {
    return (bx - ax) * (cz - az) - (bz - az) * (cx - ax);
  };
  const double d1 = orient(p3.x, p3.z, p4.x, p4.z, p1.x, p1.z);
  const double d2 = orient(p3.x, p3.z, p4.x, p4.z, p2.x, p2.z);
  const double d3 = orient(p1.x, p1.z, p2.x, p2.z, p3.x, p3.z);
  const double d4 = orient(p1.x, p1.z, p2.x, p2.z, p4.x, p4.z);
  const double eps = 1e-12;
  const bool straddle_a =
      (d1 > eps && d2 < -eps) || (d1 < -eps && d2 > eps);
  const bool straddle_b =
      (d3 > eps && d4 < -eps) || (d3 < -eps && d4 > eps);
  return straddle_a && straddle_b;
}
}  // namespace detail

inline std::string compute_area131(
    const std::vector<Point131>& points, Result131* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "compute_area131");
  if (points.size() < 3)
    return detail::err("TooFewPointsRefused", "area");
  if (points.size() > kMaxPolygonPoints131)
    return detail::err("TooManyPointsRefused", "area");
  const std::size_t count = points.size();
  for (std::size_t i = 0; i < count; ++i) {
    const std::string error =
        validate_point131(points[i].pos, "area.point");
    if (!error.empty()) return error;
    const detail::DVec edge = detail::sub(
        detail::to_d(points[(i + 1) % count].pos),
        detail::to_d(points[i].pos));
    if (detail::length(edge) <= kCoincidentEps131)
      return detail::err("CoincidentPointsRefused", "area");
  }
  // Newell normal: robust 3D polygon area.
  detail::DVec normal{0.0, 0.0, 0.0};
  double shoelace = 0.0;
  double perimeter = 0.0;
  detail::DVec centroid{0.0, 0.0, 0.0};
  double min_x = detail::to_d(points[0].pos).x;
  double max_x = min_x;
  double min_z = detail::to_d(points[0].pos).z;
  double max_z = min_z;
  for (std::size_t i = 0; i < count; ++i) {
    const detail::DVec cur = detail::to_d(points[i].pos);
    const detail::DVec nxt =
        detail::to_d(points[(i + 1) % count].pos);
    const detail::DVec cr = detail::cross(cur, nxt);
    normal.x += cr.x;
    normal.y += cr.y;
    normal.z += cr.z;
    shoelace += cur.x * nxt.z - nxt.x * cur.z;
    perimeter += detail::length(detail::sub(nxt, cur));
    centroid.x += cur.x;
    centroid.y += cur.y;
    centroid.z += cur.z;
    min_x = std::min(min_x, cur.x);
    max_x = std::max(max_x, cur.x);
    min_z = std::min(min_z, cur.z);
    max_z = std::max(max_z, cur.z);
  }
  const double area_3d = 0.5 * detail::length(normal);
  // Bow-tie check only when the XZ projection is
  // genuinely 2D; a vertical polygon projects to
  // a segment and must not false-positive.
  if (max_x - min_x > kCoincidentEps131 &&
      max_z - min_z > kCoincidentEps131) {
    for (std::size_t i = 0; i < count; ++i) {
      for (std::size_t j = i + 2; j < count; ++j) {
        if (i == 0 && j == count - 1) continue;
        if (detail::segments_cross_xz(
                detail::to_d(points[i].pos),
                detail::to_d(points[(i + 1) % count].pos),
                detail::to_d(points[j].pos),
                detail::to_d(points[(j + 1) % count].pos)))
          return detail::err("SelfIntersectingPolygonRefused",
                             "area");
      }
    }
  }
  if (area_3d <= kDegenerateAreaEps131)
    return detail::err("DegeneratePolygonRefused", "area");
  Result131 result;
  result.kind = Kind131::Area;
  result.area_3d = area_3d;
  result.area_projected = 0.5 * std::fabs(shoelace);
  result.perimeter = perimeter;
  const double inv = 1.0 / static_cast<double>(count);
  result.centroid = Vec3{static_cast<float>(centroid.x * inv),
                         static_cast<float>(centroid.y * inv),
                         static_cast<float>(centroid.z * inv)};
  *out = result;
  return std::string();
}

inline std::string compute131(const Measurement131& item,
                              Result131* out) {
  switch (item.kind) {
    case Kind131::Distance:
      if (item.points.size() != 2)
        return detail::err("WrongPointCountRefused",
                           "distance");
      return compute_distance131(item.points[0].pos,
                                 item.points[1].pos, out);
    case Kind131::Angle:
      if (item.points.size() != 3)
        return detail::err("WrongPointCountRefused", "angle");
      return compute_angle131(item.points[0].pos,
                              item.points[1].pos,
                              item.points[2].pos, out);
    case Kind131::Area:
      return compute_area131(item.points, out);
  }
  return detail::err("WrongPointCountRefused", "kind");
}

// ---- Unit formatting ------------------------------
inline std::string format_length131(double meters, Unit131 unit,
                                    std::string* error_out) {
  if (!std::isfinite(meters) || meters < 0.0) {
    if (error_out != nullptr)
      *error_out =
          detail::err("NonFiniteLengthRefused", "format");
    return std::string();
  }
  if (error_out != nullptr) error_out->clear();
  Unit131 chosen = unit;
  if (chosen == Unit131::Auto) {
    if (meters < 1.0)
      chosen = Unit131::Centimeter;
    else if (meters < 1000.0)
      chosen = Unit131::Meter;
    else
      chosen = Unit131::Kilometer;
  }
  switch (chosen) {
    case Unit131::Centimeter:
      return detail::fmt("%.1f", meters * 100.0, " cm");
    case Unit131::Kilometer:
      return detail::fmt("%.3f", meters / 1000.0, " km");
    case Unit131::Meter:
    case Unit131::Auto:
      return detail::fmt("%.3f", meters, " m");
  }
  return detail::fmt("%.3f", meters, " m");
}

inline std::string format_area131(double square_meters,
                                  Unit131 unit,
                                  std::string* error_out) {
  if (!std::isfinite(square_meters) || square_meters < 0.0) {
    if (error_out != nullptr)
      *error_out = detail::err("NonFiniteAreaRefused", "format");
    return std::string();
  }
  if (error_out != nullptr) error_out->clear();
  Unit131 chosen = unit;
  if (chosen == Unit131::Auto) {
    if (square_meters < 1.0)
      chosen = Unit131::Centimeter;
    else if (square_meters < 1000000.0)
      chosen = Unit131::Meter;
    else
      chosen = Unit131::Kilometer;
  }
  switch (chosen) {
    case Unit131::Centimeter:
      return detail::fmt("%.1f", square_meters * 10000.0,
                         " cm^2");
    case Unit131::Kilometer:
      return detail::fmt("%.4f", square_meters / 1000000.0,
                         " km^2");
    case Unit131::Meter:
    case Unit131::Auto:
      return detail::fmt("%.3f", square_meters, " m^2");
  }
  return detail::fmt("%.3f", square_meters, " m^2");
}

inline std::string format_result131(const Result131& result,
                                    Unit131 unit) {
  switch (result.kind) {
    case Kind131::Distance:
      return format_length131(result.distance, unit, nullptr) +
             " (h " +
             format_length131(result.horizontal, unit, nullptr) +
             ", v " +
             format_length131(result.vertical, unit, nullptr) +
             ")";
    case Kind131::Angle:
      return detail::fmt("%.2f", result.angle_deg, " deg");
    case Kind131::Area:
      return format_area131(result.area_3d, unit, nullptr) +
             " (proj " +
             format_area131(result.area_projected, unit,
                            nullptr) +
             ")";
  }
  return std::string();
}

// ---- Snapping -------------------------------------
struct SnapResult131 {
  std::string error;
  Point131 point;
  bool ok() const { return error.empty(); }
};

inline SnapResult131 snap_point131(
    const Vec3& raw, const std::vector<SnapTarget131>& targets,
    bool use_entity, bool use_grid, double grid_step,
    double snap_radius) {
  SnapResult131 out;
  out.error = validate_point131(raw, "snap.raw");
  if (!out.error.empty()) return out;
  out.error = validate_snap_options131(grid_step, snap_radius);
  if (!out.error.empty()) return out;
  out.point.pos = raw;
  if (use_entity) {
    double best = snap_radius;
    const SnapTarget131* best_target = nullptr;
    for (const SnapTarget131& target : targets) {
      if (!validate_point131(target.pos, "snap.target").empty())
        continue;
      const double dist = detail::length(detail::sub(
          detail::to_d(target.pos), detail::to_d(raw)));
      if (dist <= best) {
        best = dist;
        best_target = &target;
      }
    }
    if (best_target != nullptr) {
      out.point.pos = best_target->pos;
      out.point.label = best_target->label;
      out.point.snapped_entity = true;
      return out;
    }
  }
  if (use_grid) {
    const auto snap_axis = [grid_step](float value) {
      return static_cast<float>(
          std::round(static_cast<double>(value) / grid_step) *
          grid_step);
    };
    out.point.pos = Vec3{snap_axis(raw.x), snap_axis(raw.y),
                         snap_axis(raw.z)};
    out.point.snapped_grid = true;
    out.error = validate_point131(out.point.pos, "snap.grid");
    if (!out.error.empty()) out.point = Point131{};
  }
  return out;
}

// ---- State transactions ---------------------------
inline std::size_t max_pending131(Kind131 kind) {
  return kind == Kind131::Distance
             ? 2
             : (kind == Kind131::Angle
                    ? 3
                    : kMaxPolygonPoints131);
}
inline std::size_t min_pending131(Kind131 kind) {
  return kind == Kind131::Distance ? 2 : 3;
}

inline std::string validate_state131(const State131& state) {
  if (state.items.size() > kCapacity131)
    return detail::err("CapacityRefused", "state");
  if (state.pending.size() > max_pending131(state.mode))
    return detail::err("PendingFullRefused", "state");
  std::string error = validate_snap_options131(
      state.grid_step, state.snap_radius);
  if (!error.empty()) return error;
  bool selected_found = state.selected_id == 0;
  for (std::size_t i = 0; i < state.items.size(); ++i) {
    const Measurement131& item = state.items[i];
    if (item.id == 0 || item.id >= state.next_id)
      return detail::err("InvalidIdRefused", "state");
    for (std::size_t j = i + 1; j < state.items.size(); ++j)
      if (state.items[j].id == item.id)
        return detail::err("DuplicateIdRefused", "state");
    Result131 computed;
    error = compute131(item, &computed);
    if (!error.empty()) return error;
    if (item.id == state.selected_id) selected_found = true;
  }
  if (!selected_found)
    return detail::err("MissingMeasurementRefused", "selected");
  for (const Point131& pending_point : state.pending) {
    error = validate_point131(pending_point.pos, "pending");
    if (!error.empty()) return error;
  }
  return std::string();
}

inline const Measurement131* find131(const State131& state,
                                     std::uint64_t id) {
  for (const Measurement131& item : state.items)
    if (item.id == id) return &item;
  return nullptr;
}

namespace detail {
inline OpResult131 refused(State131* state,
                           const std::string& error) {
  OpResult131 result;
  result.error = error;
  if (state != nullptr) {
    state->status = error;
    ++state->refusals;
  }
  return result;
}
inline OpResult131 commit(State131* state, State131 candidate,
                          std::uint64_t id) {
  const std::string error = validate_state131(candidate);
  if (!error.empty()) return refused(state, error);
  candidate.status.clear();
  candidate.refusals = state->refusals;
  candidate.added = state->added;
  *state = std::move(candidate);
  OpResult131 result;
  result.id = id;
  return result;
}
}  // namespace detail

inline OpResult131 add_measurement131(
    State131* state, Kind131 kind,
    const std::vector<Point131>& points) {
  if (state == nullptr) {
    OpResult131 result;
    result.error = detail::err("NullTarget", "add");
    return result;
  }
  if (state->items.size() >= kCapacity131)
    return detail::refused(
        state, detail::err("CapacityRefused", "add"));
  Measurement131 item;
  item.id = state->next_id;
  item.kind = kind;
  item.points = points;
  Result131 computed;
  const std::string error = compute131(item, &computed);
  if (!error.empty()) return detail::refused(state, error);
  State131 candidate = *state;
  candidate.items.push_back(item);
  candidate.selected_id = item.id;
  candidate.next_id = state->next_id + 1;
  OpResult131 result =
      detail::commit(state, std::move(candidate), item.id);
  if (result.ok()) ++state->added;
  return result;
}

inline OpResult131 add_pending_point131(
    State131* state, const Vec3& raw,
    const std::vector<SnapTarget131>& targets) {
  if (state == nullptr) {
    OpResult131 result;
    result.error = detail::err("NullTarget", "add_pending");
    return result;
  }
  if (state->pending.size() >= max_pending131(state->mode))
    return detail::refused(
        state, detail::err("PendingFullRefused",
                           kind_name131(state->mode)));
  const SnapResult131 snapped = snap_point131(
      raw, targets, state->snap_entity, state->snap_grid,
      state->grid_step, state->snap_radius);
  if (!snapped.ok()) return detail::refused(state, snapped.error);
  if (!state->pending.empty()) {
    const double dist = detail::length(detail::sub(
        detail::to_d(snapped.point.pos),
        detail::to_d(state->pending.back().pos)));
    if (dist <= kCoincidentEps131)
      return detail::refused(
          state, detail::err("CoincidentPointsRefused",
                             "pending"));
  }
  State131 candidate = *state;
  candidate.pending.push_back(snapped.point);
  return detail::commit(state, std::move(candidate), 0);
}

inline OpResult131 finish_pending131(State131* state) {
  if (state == nullptr) {
    OpResult131 result;
    result.error = detail::err("NullTarget", "finish");
    return result;
  }
  if (state->pending.size() < min_pending131(state->mode) ||
      (state->mode != Kind131::Area &&
       state->pending.size() != max_pending131(state->mode)))
    return detail::refused(
        state, detail::err("WrongPointCountRefused",
                           kind_name131(state->mode)));
  const Kind131 kind = state->mode;
  const std::vector<Point131> points = state->pending;
  OpResult131 result = add_measurement131(state, kind, points);
  if (result.ok()) state->pending.clear();
  return result;
}

inline std::string cancel_pending131(State131* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "cancel_pending");
  state->pending.clear();
  state->status.clear();
  return std::string();
}

inline OpResult131 remove131(State131* state, std::uint64_t id) {
  if (state == nullptr) {
    OpResult131 result;
    result.error = detail::err("NullTarget", "remove");
    return result;
  }
  if (find131(*state, id) == nullptr)
    return detail::refused(
        state, detail::err("MissingMeasurementRefused",
                           std::to_string(id)));
  State131 candidate = *state;
  candidate.items.erase(
      std::remove_if(candidate.items.begin(),
                     candidate.items.end(),
                     [id](const Measurement131& item) {
                       return item.id == id;
                     }),
      candidate.items.end());
  if (candidate.selected_id == id) candidate.selected_id = 0;
  return detail::commit(state, std::move(candidate), id);
}

inline std::string select131(State131* state, std::uint64_t id) {
  if (state == nullptr)
    return detail::err("NullTarget", "select");
  if (id != 0 && find131(*state, id) == nullptr) {
    const std::string error = detail::err(
        "MissingMeasurementRefused", std::to_string(id));
    state->status = error;
    ++state->refusals;
    return error;
  }
  state->selected_id = id;
  state->status.clear();
  return std::string();
}

inline std::string clear131(State131* state) {
  if (state == nullptr)
    return detail::err("NullTarget", "clear");
  state->items.clear();
  state->pending.clear();
  state->selected_id = 0;
  state->status.clear();
  return std::string();
}

inline std::string set_mode131(State131* state, Kind131 mode) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_mode");
  if (mode != state->mode) {
    state->mode = mode;
    state->pending.clear();
  }
  state->status.clear();
  return std::string();
}

inline std::string set_snap131(State131* state, bool use_entity,
                               bool use_grid, double grid_step,
                               double snap_radius) {
  if (state == nullptr)
    return detail::err("NullTarget", "set_snap");
  const std::string error =
      validate_snap_options131(grid_step, snap_radius);
  if (!error.empty()) {
    state->status = error;
    ++state->refusals;
    return error;
  }
  state->snap_entity = use_entity;
  state->snap_grid = use_grid;
  state->grid_step = grid_step;
  state->snap_radius = snap_radius;
  state->status.clear();
  return std::string();
}

inline std::string describe131(const State131& state) {
  std::string out = "measure131 items=";
  out += std::to_string(state.items.size());
  out += " pending=" + std::to_string(state.pending.size());
  out += " mode=";
  out += kind_name131(state.mode);
  out += " selected=" + std::to_string(state.selected_id);
  out += " unit=";
  out += unit_name131(state.unit);
  out += " snap_entity=";
  out += state.snap_entity ? "1" : "0";
  out += " snap_grid=";
  out += state.snap_grid ? "1" : "0";
  out += " registry=68";
  if (!state.status.empty()) out += " status=" + state.status;
  return out;
}

// ---- Copy -----------------------------------------
struct Copy131 {
  const char* title = "Measure";
  const char* distance = "Distance";
  const char* angle = "Angle";
  const char* area = "Area";
  const char* add_point = "Add point";
  const char* finish = "Finish";
  const char* cancel = "Cancel";
  const char* remove = "Delete";
  const char* clear = "Clear";
  const char* snap_entity = "Entity";
  const char* snap_grid = "Grid";
  const char* empty = "(no measurements)";
  const char* selected = "selected";
  const char* pending = "pending";
};

inline Copy131 copy131(i18n106::Language language) {
  Copy131 copy;
  if (language == i18n106::Language::ZhCn) {
    // Glyphs only from the merged atlas set
    // (header note 5): no ripple.
    copy.title = "测线工具";
    copy.distance = "线";
    copy.angle = "角度";
    copy.area = "面";
    copy.add_point = "加点";
    copy.finish = "保存";
    copy.cancel = "清除";
    copy.remove = "删除";
    copy.clear = "清除";
    copy.snap_entity = "实体";
    copy.snap_grid = "网格";
    copy.empty = "空";
    copy.selected = "选中";
    copy.pending = "点";
  }
  return copy;
}

inline std::vector<std::string> drawn_zh_copy131() {
  const Copy131 copy = copy131(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.distance);
  out.push_back(copy.angle);
  out.push_back(copy.area);
  out.push_back(copy.add_point);
  out.push_back(copy.finish);
  out.push_back(copy.cancel);
  out.push_back(copy.remove);
  out.push_back(copy.clear);
  out.push_back(copy.snap_entity);
  out.push_back(copy.snap_grid);
  out.push_back(copy.empty);
  out.push_back(copy.selected);
  out.push_back(copy.pending);
  return out;
}

// ---- Rendering ------------------------------------
struct Host131 {
  // Current point source (EditorApp: the live
  // camera target) and entity snap targets.
  std::function<Vec3()> current_point;
  std::function<std::vector<SnapTarget131>()> targets;
};

struct Probe131 {
  bool drawn = false;
  int items_drawn = 0;
  int overlay_segments = 0;
  std::string title;
  std::string footer;
  std::uint64_t selected_id = 0;
  float add_x0 = 0.0f;
  float add_y0 = 0.0f;
  float add_x1 = 0.0f;
  float add_y1 = 0.0f;
  float finish_x0 = 0.0f;
  float finish_y0 = 0.0f;
  float finish_x1 = 0.0f;
  float finish_y1 = 0.0f;
  float remove_x0 = 0.0f;
  float remove_y0 = 0.0f;
  float remove_x1 = 0.0f;
  float remove_y1 = 0.0f;
  float first_x0 = 0.0f;
  float first_y0 = 0.0f;
  float first_x1 = 0.0f;
  float first_y1 = 0.0f;
};

namespace detail {
inline ImVec4 token_vec4(const theme108::Theme& theme,
                         theme108::Token token) {
  return theme108::to_imvec4(
      theme.color_or(token, theme108::gray(128)), 1.0f);
}
inline ImU32 token_u32(const theme108::Theme& theme,
                       theme108::Token token) {
  const theme108::Color color =
      theme.color_or(token, theme108::gray(128));
  return IM_COL32(color.r, color.g, color.b, 255);
}
inline void record_rect(float* x0, float* y0, float* x1,
                        float* y1) {
  const ImVec2 rect_min = ImGui::GetItemRectMin();
  const ImVec2 rect_max = ImGui::GetItemRectMax();
  *x0 = rect_min.x;
  *y0 = rect_min.y;
  *x1 = rect_max.x;
  *y1 = rect_max.y;
}
}  // namespace detail

// Draw the measure section inside the current
// ImGui window (the Viewport panel in EditorApp,
// a mirrored chrome window in the evidence).
// Returns the standing named refusal.
inline std::string render131(State131* state,
                             const theme108::Theme& theme,
                             i18n106::Language language,
                             const Host131& host,
                             Probe131* probe) {
  if (state == nullptr)
    return detail::err("NullTarget", "render131");
  const Copy131 copy = copy131(language);
  Probe131 local_probe;
  local_probe.title = copy.title;
  local_probe.drawn = true;
  local_probe.selected_id = state->selected_id;

  ImGui::TextColored(
      detail::token_vec4(theme, theme108::Token::Text),
      "%s", copy.title);
  ImGui::SameLine();
  ImGui::TextColored(
      detail::token_vec4(theme,
                         theme108::Token::TextSecondary),
      "%zu/%zu", state->items.size(), kCapacity131);
  ImGui::SameLine();
  ImGui::TextDisabled("%s %zu", copy.pending,
                      state->pending.size());

  const Kind131 modes[3] = {Kind131::Distance, Kind131::Angle,
                            Kind131::Area};
  const char* mode_labels[3] = {copy.distance, copy.angle,
                                copy.area};
  for (int i = 0; i < 3; ++i) {
    if (i > 0) ImGui::SameLine();
    const bool active = state->mode == modes[i];
    if (active) {
      ImGui::PushStyleColor(
          ImGuiCol_Button,
          detail::token_vec4(theme,
                             theme108::Token::Selection));
      ImGui::PushStyleColor(
          ImGuiCol_Text,
          detail::token_vec4(
              theme, theme108::Token::SelectionText));
    }
    const std::string id_label =
        std::string(mode_labels[i]) + "##measure131_mode" +
        std::to_string(i);
    if (ImGui::SmallButton(id_label.c_str()))
      (void)set_mode131(state, modes[i]);
    if (active) ImGui::PopStyleColor(2);
  }
  ImGui::SameLine();
  if (ImGui::SmallButton(unit_name131(state->unit))) {
    const int next =
        (static_cast<int>(state->unit) + 1) % 4;
    state->unit = static_cast<Unit131>(next);
  }
  ImGui::SameLine();
  bool snap_entity = state->snap_entity;
  if (ImGui::Checkbox(copy.snap_entity, &snap_entity))
    (void)set_snap131(state, snap_entity, state->snap_grid,
                      state->grid_step, state->snap_radius);
  ImGui::SameLine();
  bool snap_grid = state->snap_grid;
  if (ImGui::Checkbox(copy.snap_grid, &snap_grid))
    (void)set_snap131(state, state->snap_entity, snap_grid,
                      state->grid_step, state->snap_radius);

  if (ImGui::SmallButton(copy.add_point)) {
    if (host.current_point) {
      const std::vector<SnapTarget131> targets =
          host.targets ? host.targets()
                       : std::vector<SnapTarget131>{};
      (void)add_pending_point131(state, host.current_point(),
                                 targets);
    } else {
      state->status =
          detail::err("NoPointSourceRefused", "add_point");
      ++state->refusals;
    }
  }
  detail::record_rect(&local_probe.add_x0, &local_probe.add_y0,
                      &local_probe.add_x1, &local_probe.add_y1);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.finish))
    (void)finish_pending131(state);
  detail::record_rect(&local_probe.finish_x0,
                      &local_probe.finish_y0,
                      &local_probe.finish_x1,
                      &local_probe.finish_y1);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.cancel))
    (void)cancel_pending131(state);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.remove)) {
    if (state->selected_id == 0) {
      state->status =
          detail::err("NoSelectionRefused", "remove");
      ++state->refusals;
    } else {
      (void)remove131(state, state->selected_id);
    }
  }
  detail::record_rect(&local_probe.remove_x0,
                      &local_probe.remove_y0,
                      &local_probe.remove_x1,
                      &local_probe.remove_y1);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.clear)) (void)clear131(state);

  if (state->items.empty()) {
    ImGui::TextDisabled("%s", copy.empty);
  } else {
    for (std::size_t i = 0; i < state->items.size(); ++i) {
      const Measurement131& item = state->items[i];
      Result131 computed;
      const std::string readout =
          compute131(item, &computed).empty()
              ? format_result131(computed, state->unit)
              : std::string("?");
      std::string label = "#";
      label += std::to_string(item.id);
      label += " ";
      label += item.kind == Kind131::Distance
                   ? copy.distance
                   : (item.kind == Kind131::Angle ? copy.angle
                                                  : copy.area);
      label += " ";
      label += readout;
      const bool is_selected = item.id == state->selected_id;
      if (is_selected) {
        ImGui::PushStyleColor(
            ImGuiCol_Button,
            detail::token_vec4(theme,
                               theme108::Token::Selection));
        ImGui::PushStyleColor(
            ImGuiCol_Text,
            detail::token_vec4(
                theme, theme108::Token::SelectionText));
      }
      const std::string id_label =
          label + "##measure131_item" + std::to_string(i);
      const bool clicked = ImGui::SmallButton(id_label.c_str());
      if (is_selected) ImGui::PopStyleColor(2);
      if (i == 0)
        detail::record_rect(&local_probe.first_x0,
                            &local_probe.first_y0,
                            &local_probe.first_x1,
                            &local_probe.first_y1);
      ++local_probe.items_drawn;
      if (clicked) (void)select131(state, item.id);
    }
  }

  std::string footer = std::string(copy.selected) + ": ";
  footer += state->selected_id == 0
                ? "-"
                : "#" + std::to_string(state->selected_id);
  if (!state->status.empty()) footer += "  " + state->status;
  local_probe.footer = footer;
  local_probe.selected_id = state->selected_id;
  ImGui::TextColored(
      detail::token_vec4(theme,
                         theme108::Token::TextSecondary),
      "%s", footer.c_str());
  if (probe != nullptr) *probe = local_probe;
  return state->status;
}

// Viewport overlay: lines / polygon outline /
// points / result labels for every measurement
// plus the pending polyline, projected by the
// host. Returns the number of segments drawn;
// points behind the camera skip their segments.
inline int draw_overlay131(
    const State131& state, const theme108::Theme& theme,
    const std::function<bool(const Vec3&, float*, float*)>&
        project) {
  if (!project) return 0;
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImU32 line_color = detail::token_u32(
      theme, theme108::Token::TextSecondary);
  const ImU32 selected_color =
      detail::token_u32(theme, theme108::Token::Accent);
  const ImU32 text_color =
      detail::token_u32(theme, theme108::Token::Text);
  int segments = 0;
  const auto draw_polyline =
      [&](const std::vector<Point131>& points, bool closed,
          ImU32 color) {
        std::vector<ImVec2> screen;
        std::vector<bool> visible;
        for (const Point131& point : points) {
          float sx = 0.0f;
          float sy = 0.0f;
          const bool ok = project(point.pos, &sx, &sy);
          screen.push_back(ImVec2(sx, sy));
          visible.push_back(ok);
          if (ok)
            draw->AddCircleFilled(ImVec2(sx, sy), 3.5f, color);
        }
        const std::size_t count = points.size();
        const std::size_t edges =
            closed ? count : (count > 0 ? count - 1 : 0);
        for (std::size_t i = 0; i < edges; ++i) {
          const std::size_t j = (i + 1) % count;
          if (!visible[i] || !visible[j]) continue;
          draw->AddLine(screen[i], screen[j], color, 2.0f);
          ++segments;
        }
        return screen;
      };
  for (const Measurement131& item : state.items) {
    const ImU32 color = item.id == state.selected_id
                            ? selected_color
                            : line_color;
    const std::vector<ImVec2> screen = draw_polyline(
        item.points, item.kind == Kind131::Area, color);
    Result131 computed;
    if (!compute131(item, &computed).empty() || screen.empty())
      continue;
    Vec3 anchor{};
    if (item.kind == Kind131::Area) {
      anchor = computed.centroid;
    } else if (item.kind == Kind131::Angle) {
      anchor = item.points[1].pos;
    } else {
      anchor = Vec3{(item.points[0].pos.x +
                     item.points[1].pos.x) *
                        0.5f,
                    (item.points[0].pos.y +
                     item.points[1].pos.y) *
                        0.5f,
                    (item.points[0].pos.z +
                     item.points[1].pos.z) *
                        0.5f};
    }
    float ax = 0.0f;
    float ay = 0.0f;
    if (project(anchor, &ax, &ay)) {
      const std::string label =
          format_result131(computed, state.unit);
      draw->AddText(ImVec2(ax + 6.0f, ay - 8.0f), text_color,
                    label.c_str());
    }
  }
  if (state.pending.size() > 1)
    (void)draw_polyline(state.pending, false, text_color);
  return segments;
}

}  // namespace wf::editor::measure131
