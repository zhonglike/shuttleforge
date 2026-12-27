#pragma once

// Shuttleforge editor step: UV unwrap preview data
// layer (one-hundred-forty-fourth cut B group,
// 2026-12-27). The Material Editor panel (panels77
// draw_material_editor over material56) authors the
// material graph, including its Uv node, but there
// was no way to inspect how authored UVs divide
// into islands, where they stretch, or how a
// checker texture would land on them. This cut adds
// that preview data layer as a section of the
// existing Material Editor panel, below the node
// canvas: it is not a new panel, it is not
// registered, the panel registry stays 68 and the
// i18n table stays 114; the section copy is English
// matching the panel, so the CJK atlas merge (359)
// ripple is zero. editor_app.cpp is unchanged
// (reached through the existing material_graph
// dispatch; the UV state lives in panels77
// MaterialState).
//
// Model: the preview state owns authored triangle
// faces. Each face has an id and three corners; a
// corner names a mesh vertex id, carries that
// vertex's authored position in metres and its own
// UV, so one mesh vertex can hold different UVs on
// different faces (a UV seam). The same vertex id
// must carry the same position on every face, or
// the state is refused by name. No mesh is imported
// here and no unwrap is computed: positions and UVs
// are authored data (load_demo144 seeds a disclosed
// authored example, nothing is read from a model
// file).
//
// Islands: two faces are adjacent when they share
// an edge (two vertex ids in common). Adjacent
// faces stay in one UV island unless the edge is
// cut, either by an authored seam mark between the
// two faces or by a UV discontinuity (a shared
// vertex whose UV differs between the two faces).
// Islands are the connected components of the
// uncut adjacency graph, reported as named rows
// (index, face ids, UV bounds, summed areas).
//
// Stretch: every face reports a named row with its
// 3D area, signed UV area, area ratio (the face's
// UV-area/3D-area density over the whole state's
// density, so 1.0 is even texel density), stretch
// factor max(ratio, 1/ratio), and angle distortion
// (per-corner 3D angle versus UV angle, max and
// mean absolute difference in degrees). A flipped
// face (negative signed UV area), a degenerate UV
// face (zero UV area, ratio and angles withheld,
// never faked) and UVs outside the unit square are
// flagged on the row by name. Checker preview data
// gives, per face, the checker cell and parity at
// the UV centroid and how many checker cells the
// face's UV bounds span, for the authored checker
// resolution; the canvas draws the checkerboard
// behind the triangles in islands / stretch /
// checker view modes, with authored seams and UV
// discontinuity seams drawn on their shared edges.
//
// Every edit is transactional: add / remove face,
// set corner UV, translate / scale one island's
// UVs, mark / unmark a seam, set view mode /
// checker cells / stretch thresholds, load demo
// and clear validate a candidate state whole and
// commit only on success; a named refusal
// (duplicate or missing face, degenerate face,
// vertex position conflict, seam on non-adjacent
// faces, parameter out of range, capacity, null)
// leaves the state byte-identical (serialize144).
// Serialization is strict text with a strict
// parser: malformed input is refused by name and
// the target state is untouched.
//
// Honest gaps: no real UV unwrap algorithm
// (islands and stretch are measured from authored
// UVs, never solved), no mesh import, UV
// persistence to disk or project files NOT_DONE
// (serialize144 is a canonical in-memory text
// form, not a saved format wired to files); real
// window, real click/drag and GPU rendering
// NOT_VERIFIED (headless injected ImGui IO + CPU
// rasterisation only). A3 is not authorized and
// no AiPolicy is widened here. Header-only; needs
// the vendored ImGui include path for the section
// render.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"

namespace wf::editor::uv144 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kGpuVerified = false;
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInMaterialEditor = true;
inline constexpr bool kEditorAppMounted = true;
inline constexpr bool kPersistenceDone = false;
inline constexpr bool kMeshImportDone = false;
inline constexpr bool kUnwrapAlgorithmDone = false;
inline constexpr std::size_t kAppPanelCount144 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
inline constexpr std::size_t kMaxFaces144 = 4096;
inline constexpr std::size_t kMaxIdLen144 = 64;
inline constexpr double kMaxPositionM144 = 100.0;
inline constexpr double kMaxUv144 = 10.0;
inline constexpr double kMinArea3d144 = 1e-12;
inline constexpr double kUvEpsilon144 = 1e-9;
inline constexpr int kMinCheckerCells144 = 1;
inline constexpr int kMaxCheckerCells144 = 64;

enum class ViewMode144 { Islands, Stretch, Checker };

inline const char* view_mode_name144(ViewMode144 mode) {
  switch (mode) {
    case ViewMode144::Islands: return "islands";
    case ViewMode144::Stretch: return "stretch";
    case ViewMode144::Checker: return "checker";
  }
  return "unknown";
}

namespace detail {
inline std::string err144(const char* name,
                          const std::string& detail) {
  std::string out = "Uv144";
  out += name;
  if (!detail.empty()) out += ":" + detail;
  return out;
}
inline std::string num144(double value) {
  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%.17g", value);
  return buffer;
}
inline bool id_ok144(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLen144) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline bool finite_in144(double value, double lo, double hi) {
  return std::isfinite(value) && value >= lo && value <= hi;
}
}  // namespace detail

// ---- State -----------------------------------------
struct Corner144 {
  std::string vertex_id;
  // Authored position, metres. Not imported from
  // any mesh (kMeshImportDone=false).
  double x_m = 0.0;
  double y_m = 0.0;
  double z_m = 0.0;
  double u = 0.0;
  double v = 0.0;
  bool operator==(const Corner144& other) const {
    return vertex_id == other.vertex_id &&
           x_m == other.x_m && y_m == other.y_m &&
           z_m == other.z_m && u == other.u && v == other.v;
  }
};

struct Face144 {
  std::string id;
  std::array<Corner144, 3> corners;
  bool operator==(const Face144& other) const {
    return id == other.id && corners == other.corners;
  }
};

// Authored seam mark between two adjacent faces,
// stored normalised (face_a < face_b).
struct Seam144 {
  std::string face_a;
  std::string face_b;
  bool operator==(const Seam144& other) const {
    return face_a == other.face_a && face_b == other.face_b;
  }
};

struct State144 {
  std::vector<Face144> faces;
  std::vector<Seam144> seams;
  ViewMode144 view = ViewMode144::Stretch;
  int checker_cells = 8;
  // Stretch factor at/above warn colours yellow,
  // at/above bad colours red on the canvas.
  double stretch_warn = 1.5;
  double stretch_bad = 2.5;
  // UI-only, excluded from serialization.
  std::string last_error;
  std::string last_status;
};

inline State144 make_default_state144() { return State144(); }

inline const Face144* find_face144(const State144& state,
                                   const std::string& id) {
  for (const Face144& face : state.faces)
    if (face.id == id) return &face;
  return nullptr;
}

inline bool seam_marked144(const State144& state,
                           const std::string& a,
                           const std::string& b) {
  const std::string lo = std::min(a, b);
  const std::string hi = std::max(a, b);
  for (const Seam144& seam : state.seams)
    if (seam.face_a == lo && seam.face_b == hi) return true;
  return false;
}

// ---- Geometry --------------------------------------
inline double face_area3d144(const Face144& face) {
  const Corner144& a = face.corners[0];
  const Corner144& b = face.corners[1];
  const Corner144& c = face.corners[2];
  const double ux = b.x_m - a.x_m;
  const double uy = b.y_m - a.y_m;
  const double uz = b.z_m - a.z_m;
  const double vx = c.x_m - a.x_m;
  const double vy = c.y_m - a.y_m;
  const double vz = c.z_m - a.z_m;
  const double cx = uy * vz - uz * vy;
  const double cy = uz * vx - ux * vz;
  const double cz = ux * vy - uy * vx;
  return 0.5 * std::sqrt(cx * cx + cy * cy + cz * cz);
}

inline double face_uv_area_signed144(const Face144& face) {
  const Corner144& a = face.corners[0];
  const Corner144& b = face.corners[1];
  const Corner144& c = face.corners[2];
  return 0.5 * ((b.u - a.u) * (c.v - a.v) -
                (b.v - a.v) * (c.u - a.u));
}

// Vertex ids shared by two faces, in a's corner
// order. Two shared ids = a shared edge.
inline std::vector<std::string> shared_vertices144(
    const Face144& a, const Face144& b) {
  std::vector<std::string> shared;
  for (const Corner144& corner_a : a.corners)
    for (const Corner144& corner_b : b.corners)
      if (corner_a.vertex_id == corner_b.vertex_id)
        shared.push_back(corner_a.vertex_id);
  return shared;
}

inline bool faces_adjacent144(const Face144& a,
                              const Face144& b) {
  return shared_vertices144(a, b).size() >= 2;
}

// True when a shared vertex carries different UVs
// on the two faces: the edge is a UV seam even
// without an authored seam mark.
inline bool uv_discontinuity144(const Face144& a,
                                const Face144& b) {
  for (const Corner144& corner_a : a.corners)
    for (const Corner144& corner_b : b.corners)
      if (corner_a.vertex_id == corner_b.vertex_id &&
          (std::fabs(corner_a.u - corner_b.u) >
               kUvEpsilon144 ||
           std::fabs(corner_a.v - corner_b.v) >
               kUvEpsilon144))
        return true;
  return false;
}

namespace detail {
inline double corner_angle3d144(const Face144& face,
                                std::size_t at) {
  const Corner144& p = face.corners[at];
  const Corner144& q = face.corners[(at + 1) % 3];
  const Corner144& r = face.corners[(at + 2) % 3];
  const double ux = q.x_m - p.x_m;
  const double uy = q.y_m - p.y_m;
  const double uz = q.z_m - p.z_m;
  const double vx = r.x_m - p.x_m;
  const double vy = r.y_m - p.y_m;
  const double vz = r.z_m - p.z_m;
  const double lu = std::sqrt(ux * ux + uy * uy + uz * uz);
  const double lv = std::sqrt(vx * vx + vy * vy + vz * vz);
  if (lu <= 0.0 || lv <= 0.0) return -1.0;
  const double cosine = std::clamp(
      (ux * vx + uy * vy + uz * vz) / (lu * lv), -1.0, 1.0);
  return std::acos(cosine);
}
inline double corner_angle_uv144(const Face144& face,
                                 std::size_t at) {
  const Corner144& p = face.corners[at];
  const Corner144& q = face.corners[(at + 1) % 3];
  const Corner144& r = face.corners[(at + 2) % 3];
  const double ux = q.u - p.u;
  const double uy = q.v - p.v;
  const double vx = r.u - p.u;
  const double vy = r.v - p.v;
  const double lu = std::sqrt(ux * ux + uy * uy);
  const double lv = std::sqrt(vx * vx + vy * vy);
  if (lu <= kUvEpsilon144 || lv <= kUvEpsilon144)
    return -1.0;
  const double cosine = std::clamp(
      (ux * vx + uy * vy) / (lu * lv), -1.0, 1.0);
  return std::acos(cosine);
}
}  // namespace detail

// ---- Validation ------------------------------------
inline std::string validate_state144(const State144& state) {
  if (state.checker_cells < kMinCheckerCells144 ||
      state.checker_cells > kMaxCheckerCells144)
    return detail::err144(
        "CheckerCellsOutOfRange",
        "cells=" + std::to_string(state.checker_cells));
  if (!detail::finite_in144(state.stretch_warn, 1.0, 10.0) ||
      state.stretch_warn <= 1.0)
    return detail::err144(
        "StretchWarnOutOfRange",
        "warn=" + detail::num144(state.stretch_warn));
  if (!detail::finite_in144(state.stretch_bad, 1.0, 20.0) ||
      state.stretch_bad <= state.stretch_warn)
    return detail::err144(
        "StretchBadOutOfRange",
        "bad=" + detail::num144(state.stretch_bad) +
            " warn=" + detail::num144(state.stretch_warn));
  if (state.faces.size() > kMaxFaces144)
    return detail::err144(
        "TooManyFaces",
        "faces=" + std::to_string(state.faces.size()));
  for (std::size_t i = 0; i < state.faces.size(); ++i) {
    const Face144& face = state.faces[i];
    if (!detail::id_ok144(face.id))
      return detail::err144("FaceIdInvalid", "face=" + face.id);
    for (std::size_t j = i + 1; j < state.faces.size(); ++j)
      if (state.faces[j].id == face.id)
        return detail::err144("DuplicateFace",
                              "face=" + face.id);
    for (std::size_t k = 0; k < 3; ++k) {
      const Corner144& corner = face.corners[k];
      if (!detail::id_ok144(corner.vertex_id))
        return detail::err144(
            "VertexIdInvalid",
            "face=" + face.id + " vertex=" + corner.vertex_id);
      for (std::size_t m = k + 1; m < 3; ++m)
        if (face.corners[m].vertex_id == corner.vertex_id)
          return detail::err144(
              "DuplicateCornerVertex",
              "face=" + face.id +
                  " vertex=" + corner.vertex_id);
      if (!detail::finite_in144(corner.x_m,
                                -kMaxPositionM144,
                                kMaxPositionM144) ||
          !detail::finite_in144(corner.y_m,
                                -kMaxPositionM144,
                                kMaxPositionM144) ||
          !detail::finite_in144(corner.z_m,
                                -kMaxPositionM144,
                                kMaxPositionM144))
        return detail::err144(
            "PositionOutOfRange",
            "face=" + face.id +
                " vertex=" + corner.vertex_id);
      if (!detail::finite_in144(corner.u, -kMaxUv144,
                                kMaxUv144) ||
          !detail::finite_in144(corner.v, -kMaxUv144,
                                kMaxUv144))
        return detail::err144(
            "UvOutOfRange", "face=" + face.id +
                                " vertex=" +
                                corner.vertex_id);
    }
    if (face_area3d144(face) <= kMinArea3d144)
      return detail::err144("DegenerateFace",
                            "face=" + face.id);
  }
  // One vertex id, one authored position, everywhere.
  for (const Face144& face : state.faces)
    for (const Corner144& corner : face.corners)
      for (const Face144& other : state.faces)
        for (const Corner144& other_corner : other.corners)
          if (other_corner.vertex_id == corner.vertex_id &&
              (other_corner.x_m != corner.x_m ||
               other_corner.y_m != corner.y_m ||
               other_corner.z_m != corner.z_m))
            return detail::err144(
                "VertexPositionConflict",
                "vertex=" + corner.vertex_id +
                    " face=" + face.id +
                    " other=" + other.id);
  for (std::size_t i = 0; i < state.seams.size(); ++i) {
    const Seam144& seam = state.seams[i];
    if (seam.face_a == seam.face_b)
      return detail::err144("SeamSelfFace",
                            "face=" + seam.face_a);
    if (seam.face_a > seam.face_b)
      return detail::err144(
          "SeamNotNormalised",
          "a=" + seam.face_a + " b=" + seam.face_b);
    const Face144* a = find_face144(state, seam.face_a);
    const Face144* b = find_face144(state, seam.face_b);
    if (a == nullptr || b == nullptr)
      return detail::err144(
          "SeamFaceMissing",
          "a=" + seam.face_a + " b=" + seam.face_b);
    if (!faces_adjacent144(*a, *b))
      return detail::err144(
          "SeamNotAdjacent",
          "a=" + seam.face_a + " b=" + seam.face_b);
    for (std::size_t j = i + 1; j < state.seams.size(); ++j)
      if (state.seams[j] == seam)
        return detail::err144(
            "DuplicateSeam",
            "a=" + seam.face_a + " b=" + seam.face_b);
  }
  return "";
}

// ---- Islands / stretch rows / checker --------------
struct Island144 {
  int index = -1;
  std::vector<std::string> face_ids;
  double u_min = 0.0;
  double u_max = 0.0;
  double v_min = 0.0;
  double v_max = 0.0;
  double area3d = 0.0;
  double uv_area_abs = 0.0;
};

// Island index per face, parallel to state.faces;
// -1 only when the face list is empty. Adjacency is
// cut by authored seam marks and by UV
// discontinuities on the shared edge.
inline std::vector<int> island_of_face144(
    const State144& state) {
  const std::size_t count = state.faces.size();
  std::vector<int> island(count, -1);
  int next_index = 0;
  for (std::size_t start = 0; start < count; ++start) {
    if (island[start] >= 0) continue;
    std::vector<std::size_t> stack;
    stack.push_back(start);
    island[start] = next_index;
    while (!stack.empty()) {
      const std::size_t at = stack.back();
      stack.pop_back();
      for (std::size_t other = 0; other < count; ++other) {
        if (other == at || island[other] >= 0) continue;
        const Face144& a = state.faces[at];
        const Face144& b = state.faces[other];
        if (!faces_adjacent144(a, b)) continue;
        if (seam_marked144(state, a.id, b.id)) continue;
        if (uv_discontinuity144(a, b)) continue;
        island[other] = next_index;
        stack.push_back(other);
      }
    }
    ++next_index;
  }
  return island;
}

inline std::vector<Island144> islands144(
    const State144& state) {
  const std::vector<int> assignment =
      island_of_face144(state);
  std::vector<Island144> out;
  for (std::size_t i = 0; i < state.faces.size(); ++i) {
    const int index = assignment[i];
    while (static_cast<int>(out.size()) <= index) {
      Island144 island;
      island.index = static_cast<int>(out.size());
      out.push_back(island);
    }
    Island144& island = out[static_cast<std::size_t>(index)];
    const Face144& face = state.faces[i];
    if (island.face_ids.empty()) {
      island.u_min = island.u_max = face.corners[0].u;
      island.v_min = island.v_max = face.corners[0].v;
    }
    island.face_ids.push_back(face.id);
    island.area3d += face_area3d144(face);
    island.uv_area_abs +=
        std::fabs(face_uv_area_signed144(face));
    for (const Corner144& corner : face.corners) {
      island.u_min = std::min(island.u_min, corner.u);
      island.u_max = std::max(island.u_max, corner.u);
      island.v_min = std::min(island.v_min, corner.v);
      island.v_max = std::max(island.v_max, corner.v);
    }
  }
  return out;
}

// Checker cell containing a UV point at the given
// resolution (cells per unit square); floor, so
// negative UVs land in negative cells, never
// clamped into the unit square.
inline void checker_cell144(double u, double v, int cells,
                            int* cell_u, int* cell_v) {
  *cell_u = static_cast<int>(
      std::floor(u * static_cast<double>(cells)));
  *cell_v = static_cast<int>(
      std::floor(v * static_cast<double>(cells)));
}
inline int checker_parity144(double u, double v, int cells) {
  int cell_u = 0;
  int cell_v = 0;
  checker_cell144(u, v, cells, &cell_u, &cell_v);
  const int sum = cell_u + cell_v;
  return ((sum % 2) + 2) % 2;
}

// One named stretch row per face. Withheld values
// are -1 and the status names why; nothing is
// faked for a degenerate UV face.
struct FaceRow144 {
  std::string face_id;
  int island = -1;
  double area3d = 0.0;
  double uv_area_signed = 0.0;
  // (uv_area/area3d) / state density; 1 = even.
  double area_ratio = -1.0;
  // max(area_ratio, 1/area_ratio); >= 1 when set.
  double stretch_factor = -1.0;
  double angle_max_deg = -1.0;
  double angle_mean_deg = -1.0;
  bool flipped = false;
  bool degenerate_uv = false;
  bool outside_unit = false;
  double centroid_u = 0.0;
  double centroid_v = 0.0;
  int checker_cell_u = 0;
  int checker_cell_v = 0;
  int checker_parity = 0;
  int checker_cells_spanned_u = 0;
  int checker_cells_spanned_v = 0;
  std::string status;
};

inline std::vector<FaceRow144> face_rows144(
    const State144& state) {
  const std::vector<int> assignment =
      island_of_face144(state);
  double total_area3d = 0.0;
  double total_uv = 0.0;
  for (const Face144& face : state.faces) {
    total_area3d += face_area3d144(face);
    total_uv += std::fabs(face_uv_area_signed144(face));
  }
  const double state_density =
      total_area3d > 0.0 ? total_uv / total_area3d : 0.0;
  const double rad_to_deg = 180.0 / 3.14159265358979323846;
  std::vector<FaceRow144> rows;
  for (std::size_t i = 0; i < state.faces.size(); ++i) {
    const Face144& face = state.faces[i];
    FaceRow144 row;
    row.face_id = face.id;
    row.island = assignment[i];
    row.area3d = face_area3d144(face);
    row.uv_area_signed = face_uv_area_signed144(face);
    row.flipped = row.uv_area_signed < -kUvEpsilon144;
    row.degenerate_uv =
        std::fabs(row.uv_area_signed) <= kUvEpsilon144;
    double u_min = face.corners[0].u;
    double u_max = face.corners[0].u;
    double v_min = face.corners[0].v;
    double v_max = face.corners[0].v;
    for (const Corner144& corner : face.corners) {
      row.centroid_u += corner.u / 3.0;
      row.centroid_v += corner.v / 3.0;
      u_min = std::min(u_min, corner.u);
      u_max = std::max(u_max, corner.u);
      v_min = std::min(v_min, corner.v);
      v_max = std::max(v_max, corner.v);
      if (corner.u < 0.0 || corner.u > 1.0 ||
          corner.v < 0.0 || corner.v > 1.0)
        row.outside_unit = true;
    }
    checker_cell144(row.centroid_u, row.centroid_v,
                    state.checker_cells, &row.checker_cell_u,
                    &row.checker_cell_v);
    row.checker_parity = checker_parity144(
        row.centroid_u, row.centroid_v, state.checker_cells);
    int lo_u = 0;
    int lo_v = 0;
    int hi_u = 0;
    int hi_v = 0;
    checker_cell144(u_min, v_min, state.checker_cells, &lo_u,
                    &lo_v);
    checker_cell144(u_max, v_max, state.checker_cells, &hi_u,
                    &hi_v);
    row.checker_cells_spanned_u = hi_u - lo_u + 1;
    row.checker_cells_spanned_v = hi_v - lo_v + 1;
    if (!row.degenerate_uv && state_density > 0.0 &&
        row.area3d > 0.0) {
      row.area_ratio =
          (std::fabs(row.uv_area_signed) / row.area3d) /
          state_density;
      row.stretch_factor =
          std::max(row.area_ratio, 1.0 / row.area_ratio);
      double angle_sum = 0.0;
      double angle_max = 0.0;
      int angle_count = 0;
      for (std::size_t k = 0; k < 3; ++k) {
        const double a3 = detail::corner_angle3d144(face, k);
        const double auv =
            detail::corner_angle_uv144(face, k);
        if (a3 < 0.0 || auv < 0.0) continue;
        const double diff =
            std::fabs(a3 - auv) * rad_to_deg;
        angle_sum += diff;
        angle_max = std::max(angle_max, diff);
        ++angle_count;
      }
      if (angle_count > 0) {
        // Snap floating noise on undistorted faces.
        row.angle_max_deg =
            angle_max < 1e-9 ? 0.0 : angle_max;
        const double mean =
            angle_sum / static_cast<double>(angle_count);
        row.angle_mean_deg = mean < 1e-9 ? 0.0 : mean;
      }
    }
    if (row.degenerate_uv)
      row.status = "Uv144DegenerateUv:face=" + face.id;
    else if (row.flipped)
      row.status = "Uv144Flipped:face=" + face.id;
    else if (row.outside_unit)
      row.status = "Uv144OutsideUnit:face=" + face.id;
    else if (row.stretch_factor >= state.stretch_bad)
      row.status = "Uv144StretchBad:face=" + face.id;
    else if (row.stretch_factor >= state.stretch_warn)
      row.status = "Uv144StretchWarn:face=" + face.id;
    else
      row.status = "ok";
    rows.push_back(row);
  }
  return rows;
}

// Checker preview data: grid line positions across
// the unit square plus the per-face checker rows
// (centroid cell / parity / span live on FaceRow144).
struct CheckerPreview144 {
  int cells = 0;
  std::vector<double> grid_lines;  // cells + 1 values
  std::vector<FaceRow144> rows;
};

inline CheckerPreview144 checker_preview144(
    const State144& state) {
  CheckerPreview144 preview;
  preview.cells = state.checker_cells;
  for (int i = 0; i <= state.checker_cells; ++i)
    preview.grid_lines.push_back(
        static_cast<double>(i) /
        static_cast<double>(state.checker_cells));
  preview.rows = face_rows144(state);
  return preview;
}

// Cut edges between adjacent faces: authored seam
// marks and UV discontinuities, named per pair.
struct CutEdge144 {
  std::string face_a;
  std::string face_b;
  bool authored_seam = false;
  bool uv_discontinuity = false;
  std::vector<std::string> shared_vertices;
};

inline std::vector<CutEdge144> cut_edges144(
    const State144& state) {
  std::vector<CutEdge144> out;
  for (std::size_t i = 0; i < state.faces.size(); ++i)
    for (std::size_t j = i + 1; j < state.faces.size(); ++j) {
      const Face144& a = state.faces[i];
      const Face144& b = state.faces[j];
      if (!faces_adjacent144(a, b)) continue;
      CutEdge144 edge;
      edge.face_a = a.id;
      edge.face_b = b.id;
      edge.authored_seam = seam_marked144(state, a.id, b.id);
      edge.uv_discontinuity = uv_discontinuity144(a, b);
      if (!edge.authored_seam && !edge.uv_discontinuity)
        continue;
      edge.shared_vertices = shared_vertices144(a, b);
      out.push_back(edge);
    }
  return out;
}

// ---- Serialization ---------------------------------
// Canonical strict text form (view settings, faces
// with corners, seam marks, fixed field order,
// %.17g doubles). Identity form for byte-identical
// refusal checks and strict round-trip; not a saved
// format wired to files (persistence NOT_DONE).
// UI status excluded.
inline std::string serialize144(const State144& state) {
  std::string out = "weftforge-uv144 1\n";
  out += "view mode=";
  out += view_mode_name144(state.view);
  out += " checker=" + std::to_string(state.checker_cells);
  out += " warn=" + detail::num144(state.stretch_warn);
  out += " bad=" + detail::num144(state.stretch_bad);
  out += "\n";
  out += "faces count=" +
         std::to_string(state.faces.size()) + "\n";
  for (const Face144& face : state.faces) {
    out += "face id=" + face.id + "\n";
    for (const Corner144& corner : face.corners) {
      out += "corner vertex=" + corner.vertex_id;
      out += " x=" + detail::num144(corner.x_m);
      out += " y=" + detail::num144(corner.y_m);
      out += " z=" + detail::num144(corner.z_m);
      out += " u=" + detail::num144(corner.u);
      out += " v=" + detail::num144(corner.v);
      out += "\n";
    }
  }
  out += "seams count=" +
         std::to_string(state.seams.size()) + "\n";
  for (const Seam144& seam : state.seams)
    out += "seam a=" + seam.face_a + " b=" + seam.face_b +
           "\n";
  out += "end\n";
  return out;
}

namespace detail {
inline std::vector<std::string> split_lines144(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t begin = 0;
  while (begin < text.size()) {
    const std::size_t nl = text.find('\n', begin);
    if (nl == std::string::npos) {
      lines.push_back(text.substr(begin));
      break;
    }
    lines.push_back(text.substr(begin, nl - begin));
    begin = nl + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields144(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t begin = 0;
  while (begin < line.size()) {
    const std::size_t sp = line.find(' ', begin);
    if (sp == std::string::npos) {
      fields.push_back(line.substr(begin));
      break;
    }
    fields.push_back(line.substr(begin, sp - begin));
    begin = sp + 1;
  }
  return fields;
}
inline bool field144(const std::vector<std::string>& fields,
                     std::size_t at, const char* key,
                     std::string* value) {
  if (at >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[at].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[at].substr(prefix.size());
  return !value->empty();
}
inline bool parse_double144(const std::string& text,
                            double* value) {
  if (text.empty()) return false;
  char* end = nullptr;
  const double parsed = std::strtod(text.c_str(), &end);
  if (end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline bool parse_count144(const std::string& text,
                           std::size_t* value) {
  if (text.empty() || text.size() > 10) return false;
  std::size_t parsed = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    parsed = parsed * 10 + static_cast<std::size_t>(c - '0');
  }
  *value = parsed;
  return true;
}
inline std::string malformed144(const std::string& where) {
  return err144("MalformedText", where);
}
}  // namespace detail

// Strict parser: exact header, exact field order,
// counts must match the lines that follow, numbers
// must parse whole and finite, no trailing lines.
// Any malformation is refused by name and the
// target state is left byte-identical.
inline std::string deserialize144(const std::string& text,
                                  State144* state) {
  if (state == nullptr)
    return detail::err144("NullTarget", "deserialize");
  const std::vector<std::string> lines =
      detail::split_lines144(text);
  std::size_t at = 0;
  const auto next_fields = [&]() {
    std::vector<std::string> fields;
    if (at < lines.size())
      fields = detail::split_fields144(lines[at]);
    ++at;
    return fields;
  };
  if (lines.empty() || lines[0] != "weftforge-uv144 1")
    return detail::malformed144("header");
  at = 1;
  State144 candidate;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  {
    const std::vector<std::string> fields = next_fields();
    std::string mode;
    std::string checker;
    std::string warn;
    std::string bad;
    std::size_t cells = 0;
    if (fields.size() != 5 || fields[0] != "view" ||
        !detail::field144(fields, 1, "mode", &mode) ||
        !detail::field144(fields, 2, "checker", &checker) ||
        !detail::field144(fields, 3, "warn", &warn) ||
        !detail::field144(fields, 4, "bad", &bad) ||
        !detail::parse_count144(checker, &cells) ||
        cells > 1000000 ||
        !detail::parse_double144(warn,
                                 &candidate.stretch_warn) ||
        !detail::parse_double144(bad, &candidate.stretch_bad))
      return detail::malformed144("view_line");
    if (mode == "islands")
      candidate.view = ViewMode144::Islands;
    else if (mode == "stretch")
      candidate.view = ViewMode144::Stretch;
    else if (mode == "checker")
      candidate.view = ViewMode144::Checker;
    else
      return detail::err144("ViewModeUnknown",
                            "mode=" + mode);
    candidate.checker_cells = static_cast<int>(cells);
  }
  std::size_t face_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "faces" ||
        !detail::field144(fields, 1, "count", &count) ||
        !detail::parse_count144(count, &face_count))
      return detail::malformed144("faces_line");
  }
  if (face_count > kMaxFaces144)
    return detail::err144(
        "TooManyFaces",
        "faces=" + std::to_string(face_count));
  for (std::size_t i = 0; i < face_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string id;
    Face144 face;
    if (fields.size() != 2 || fields[0] != "face" ||
        !detail::field144(fields, 1, "id", &id))
      return detail::malformed144(
          "face_line=" + std::to_string(i));
    face.id = id;
    for (std::size_t k = 0; k < 3; ++k) {
      const std::vector<std::string> cfields = next_fields();
      std::string vertex;
      std::string x;
      std::string y;
      std::string z;
      std::string u;
      std::string v;
      Corner144 corner;
      if (cfields.size() != 7 || cfields[0] != "corner" ||
          !detail::field144(cfields, 1, "vertex", &vertex) ||
          !detail::field144(cfields, 2, "x", &x) ||
          !detail::field144(cfields, 3, "y", &y) ||
          !detail::field144(cfields, 4, "z", &z) ||
          !detail::field144(cfields, 5, "u", &u) ||
          !detail::field144(cfields, 6, "v", &v) ||
          !detail::parse_double144(x, &corner.x_m) ||
          !detail::parse_double144(y, &corner.y_m) ||
          !detail::parse_double144(z, &corner.z_m) ||
          !detail::parse_double144(u, &corner.u) ||
          !detail::parse_double144(v, &corner.v))
        return detail::malformed144(
            "corner_line face=" + id +
            " index=" + std::to_string(k));
      corner.vertex_id = vertex;
      face.corners[k] = corner;
    }
    candidate.faces.push_back(face);
  }
  std::size_t seam_count = 0;
  {
    const std::vector<std::string> fields = next_fields();
    std::string count;
    if (fields.size() != 2 || fields[0] != "seams" ||
        !detail::field144(fields, 1, "count", &count) ||
        !detail::parse_count144(count, &seam_count))
      return detail::malformed144("seams_line");
  }
  for (std::size_t i = 0; i < seam_count; ++i) {
    const std::vector<std::string> fields = next_fields();
    std::string a;
    std::string b;
    if (fields.size() != 3 || fields[0] != "seam" ||
        !detail::field144(fields, 1, "a", &a) ||
        !detail::field144(fields, 2, "b", &b))
      return detail::malformed144(
          "seam_line=" + std::to_string(i));
    Seam144 seam;
    seam.face_a = a;
    seam.face_b = b;
    candidate.seams.push_back(seam);
  }
  if (at >= lines.size() || lines[at] != "end")
    return detail::malformed144("end_line");
  ++at;
  if (at != lines.size())
    return detail::malformed144(
        "trailing_lines=" +
        std::to_string(lines.size() - at));
  const std::string valid = validate_state144(candidate);
  if (!valid.empty()) return valid;
  *state = std::move(candidate);
  return "";
}

namespace detail {
// Commit a candidate only when it validates whole;
// on refusal the state is untouched. UI status
// carries over.
inline std::string commit144(State144* state,
                             State144 candidate) {
  const std::string valid = validate_state144(candidate);
  if (!valid.empty()) return valid;
  candidate.last_error = state->last_error;
  candidate.last_status = state->last_status;
  *state = std::move(candidate);
  return "";
}
inline Corner144 demo_corner144(const char* vertex, double x,
                                double y, double u, double v) {
  Corner144 corner;
  corner.vertex_id = vertex;
  corner.x_m = x;
  corner.y_m = y;
  corner.z_m = 0.0;
  corner.u = u;
  corner.v = v;
  return corner;
}
}  // namespace detail

// ---- Transactional edits ---------------------------
inline std::string add_face144(State144* state,
                               const Face144& face) {
  if (state == nullptr)
    return detail::err144("NullTarget", "add_face");
  if (find_face144(*state, face.id) != nullptr)
    return detail::err144("DuplicateFace", "face=" + face.id);
  if (state->faces.size() >= kMaxFaces144)
    return detail::err144(
        "TooManyFaces",
        "faces=" + std::to_string(state->faces.size()));
  State144 candidate = *state;
  candidate.faces.push_back(face);
  return detail::commit144(state, std::move(candidate));
}

// Removing a face also removes its authored seam
// marks in the same transaction; no seam is left
// pointing at a missing face.
inline std::string remove_face144(State144* state,
                                  const std::string& id) {
  if (state == nullptr)
    return detail::err144("NullTarget", "remove_face");
  if (find_face144(*state, id) == nullptr)
    return detail::err144("FaceMissing", "face=" + id);
  State144 candidate = *state;
  candidate.faces.erase(
      std::remove_if(candidate.faces.begin(),
                     candidate.faces.end(),
                     [&id](const Face144& face) {
                       return face.id == id;
                     }),
      candidate.faces.end());
  candidate.seams.erase(
      std::remove_if(candidate.seams.begin(),
                     candidate.seams.end(),
                     [&id](const Seam144& seam) {
                       return seam.face_a == id ||
                              seam.face_b == id;
                     }),
      candidate.seams.end());
  return detail::commit144(state, std::move(candidate));
}

inline std::string set_corner_uv144(State144* state,
                                    const std::string& face_id,
                                    std::size_t corner_index,
                                    double u, double v) {
  if (state == nullptr)
    return detail::err144("NullTarget", "set_corner_uv");
  if (find_face144(*state, face_id) == nullptr)
    return detail::err144("FaceMissing", "face=" + face_id);
  if (corner_index >= 3)
    return detail::err144(
        "CornerIndexOutOfRange",
        "face=" + face_id +
            " corner=" + std::to_string(corner_index));
  State144 candidate = *state;
  for (Face144& face : candidate.faces)
    if (face.id == face_id) {
      face.corners[corner_index].u = u;
      face.corners[corner_index].v = v;
    }
  return detail::commit144(state, std::move(candidate));
}

// Translate every UV of the island containing the
// named face. Other islands never move.
inline std::string translate_island144(
    State144* state, const std::string& face_id, double du,
    double dv) {
  if (state == nullptr)
    return detail::err144("NullTarget", "translate_island");
  if (find_face144(*state, face_id) == nullptr)
    return detail::err144("FaceMissing", "face=" + face_id);
  if (!std::isfinite(du) || !std::isfinite(dv))
    return detail::err144("TranslateNotFinite",
                          "face=" + face_id);
  const std::vector<int> assignment =
      island_of_face144(*state);
  int target = -1;
  for (std::size_t i = 0; i < state->faces.size(); ++i)
    if (state->faces[i].id == face_id) target = assignment[i];
  State144 candidate = *state;
  for (std::size_t i = 0; i < candidate.faces.size(); ++i) {
    if (assignment[i] != target) continue;
    for (Corner144& corner : candidate.faces[i].corners) {
      corner.u += du;
      corner.v += dv;
    }
  }
  return detail::commit144(state, std::move(candidate));
}

// Scale every UV of the island containing the named
// face about that island's UV centroid.
inline std::string scale_island144(State144* state,
                                   const std::string& face_id,
                                   double factor) {
  if (state == nullptr)
    return detail::err144("NullTarget", "scale_island");
  if (find_face144(*state, face_id) == nullptr)
    return detail::err144("FaceMissing", "face=" + face_id);
  if (!detail::finite_in144(factor, 0.01, 100.0))
    return detail::err144(
        "ScaleFactorOutOfRange",
        "face=" + face_id +
            " factor=" + detail::num144(factor));
  const std::vector<int> assignment =
      island_of_face144(*state);
  int target = -1;
  for (std::size_t i = 0; i < state->faces.size(); ++i)
    if (state->faces[i].id == face_id) target = assignment[i];
  double centroid_u = 0.0;
  double centroid_v = 0.0;
  std::size_t corners = 0;
  for (std::size_t i = 0; i < state->faces.size(); ++i) {
    if (assignment[i] != target) continue;
    for (const Corner144& corner : state->faces[i].corners) {
      centroid_u += corner.u;
      centroid_v += corner.v;
      ++corners;
    }
  }
  if (corners == 0)
    return detail::err144("IslandEmpty", "face=" + face_id);
  centroid_u /= static_cast<double>(corners);
  centroid_v /= static_cast<double>(corners);
  State144 candidate = *state;
  for (std::size_t i = 0; i < candidate.faces.size(); ++i) {
    if (assignment[i] != target) continue;
    for (Corner144& corner : candidate.faces[i].corners) {
      corner.u = centroid_u + (corner.u - centroid_u) * factor;
      corner.v = centroid_v + (corner.v - centroid_v) * factor;
    }
  }
  return detail::commit144(state, std::move(candidate));
}

// Mark or unmark an authored seam between two
// adjacent faces. Marking an already-marked seam
// (or unmarking an unmarked pair) is refused by
// name; a seam between non-adjacent faces is
// refused by validate_state144.
inline std::string set_seam144(State144* state,
                               const std::string& a,
                               const std::string& b,
                               bool marked) {
  if (state == nullptr)
    return detail::err144("NullTarget", "set_seam");
  if (find_face144(*state, a) == nullptr)
    return detail::err144("FaceMissing", "face=" + a);
  if (find_face144(*state, b) == nullptr)
    return detail::err144("FaceMissing", "face=" + b);
  if (a == b)
    return detail::err144("SeamSelfFace", "face=" + a);
  const bool already = seam_marked144(*state, a, b);
  if (marked && already)
    return detail::err144("SeamAlreadyMarked",
                          "a=" + a + " b=" + b);
  if (!marked && !already)
    return detail::err144("SeamNotMarked",
                          "a=" + a + " b=" + b);
  State144 candidate = *state;
  const std::string lo = std::min(a, b);
  const std::string hi = std::max(a, b);
  if (marked) {
    Seam144 seam;
    seam.face_a = lo;
    seam.face_b = hi;
    candidate.seams.push_back(seam);
    std::sort(candidate.seams.begin(), candidate.seams.end(),
              [](const Seam144& x, const Seam144& y) {
                if (x.face_a != y.face_a)
                  return x.face_a < y.face_a;
                return x.face_b < y.face_b;
              });
  } else {
    candidate.seams.erase(
        std::remove_if(candidate.seams.begin(),
                       candidate.seams.end(),
                       [&lo, &hi](const Seam144& seam) {
                         return seam.face_a == lo &&
                                seam.face_b == hi;
                       }),
        candidate.seams.end());
  }
  return detail::commit144(state, std::move(candidate));
}

inline std::string set_view144(State144* state,
                               ViewMode144 view) {
  if (state == nullptr)
    return detail::err144("NullTarget", "set_view");
  State144 candidate = *state;
  candidate.view = view;
  return detail::commit144(state, std::move(candidate));
}

inline std::string set_checker_cells144(State144* state,
                                        int cells) {
  if (state == nullptr)
    return detail::err144("NullTarget", "set_checker_cells");
  State144 candidate = *state;
  candidate.checker_cells = cells;
  return detail::commit144(state, std::move(candidate));
}

inline std::string set_stretch_thresholds144(State144* state,
                                             double warn,
                                             double bad) {
  if (state == nullptr)
    return detail::err144("NullTarget",
                          "set_stretch_thresholds");
  State144 candidate = *state;
  candidate.stretch_warn = warn;
  candidate.stretch_bad = bad;
  return detail::commit144(state, std::move(candidate));
}

inline std::string clear144(State144* state) {
  if (state == nullptr)
    return detail::err144("NullTarget", "clear");
  State144 candidate = *state;
  candidate.faces.clear();
  candidate.seams.clear();
  return detail::commit144(state, std::move(candidate));
}

// Seed the disclosed authored example: three unit
// quads in a row (six triangles). Quad one UVs sit
// at u 0..0.4, quad two at u 0.45..0.85, so the
// shared edge between them is a UV discontinuity
// seam; quad three shares quad two's UVs but an
// authored seam mark splits its two triangles, and
// its UVs are squeezed in v so its faces stretch.
// Nothing is imported and no unwrap is solved.
inline std::string load_demo144(State144* state) {
  if (state == nullptr)
    return detail::err144("NullTarget", "load_demo");
  State144 candidate = *state;
  candidate.faces.clear();
  candidate.seams.clear();
  const auto quad = [&candidate](
                        const char* id_a, const char* id_b,
                        const char* v00, const char* v10,
                        const char* v11, const char* v01,
                        double x0, double u0, double u1,
                        double v_top) {
    Face144 a;
    a.id = id_a;
    a.corners[0] =
        detail::demo_corner144(v00, x0, 0.0, u0, 0.0);
    a.corners[1] =
        detail::demo_corner144(v10, x0 + 1.0, 0.0, u1, 0.0);
    a.corners[2] = detail::demo_corner144(
        v11, x0 + 1.0, 1.0, u1, v_top);
    Face144 b;
    b.id = id_b;
    b.corners[0] =
        detail::demo_corner144(v00, x0, 0.0, u0, 0.0);
    b.corners[1] = detail::demo_corner144(
        v11, x0 + 1.0, 1.0, u1, v_top);
    b.corners[2] =
        detail::demo_corner144(v01, x0, 1.0, u0, v_top);
    candidate.faces.push_back(a);
    candidate.faces.push_back(b);
  };
  quad("face_quad1_a", "face_quad1_b", "v0", "v1", "v2",
       "v3", 0.0, 0.0, 0.4, 0.4);
  quad("face_quad2_a", "face_quad2_b", "v1", "v4", "v5",
       "v2", 1.0, 0.45, 0.85, 0.4);
  // Quad three shares quad two's right-edge UVs
  // (u 0.85) and squeezes v to 0.12: stretched.
  Face144 c;
  c.id = "face_quad3_a";
  c.corners[0] =
      detail::demo_corner144("v4", 2.0, 0.0, 0.85, 0.0);
  c.corners[1] =
      detail::demo_corner144("v6", 3.0, 0.0, 1.0, 0.0);
  c.corners[2] =
      detail::demo_corner144("v7", 3.0, 1.0, 1.0, 0.12);
  Face144 d;
  d.id = "face_quad3_b";
  d.corners[0] =
      detail::demo_corner144("v4", 2.0, 0.0, 0.85, 0.0);
  d.corners[1] =
      detail::demo_corner144("v7", 3.0, 1.0, 1.0, 0.12);
  d.corners[2] =
      detail::demo_corner144("v5", 2.0, 1.0, 0.85, 0.12);
  candidate.faces.push_back(c);
  candidate.faces.push_back(d);
  Seam144 seam;
  seam.face_a = "face_quad3_a";
  seam.face_b = "face_quad3_b";
  candidate.seams.push_back(seam);
  return detail::commit144(state, std::move(candidate));
}

inline std::string claim_real_gpu144() {
  return detail::err144("RealGpuNotVerified", "uv144");
}
inline std::string claim_unwrap144() {
  return detail::err144("UnwrapNotDone", "uv144");
}

inline std::string describe144(const State144& state) {
  const std::vector<FaceRow144> rows = face_rows144(state);
  std::size_t flipped = 0;
  std::size_t degenerate = 0;
  for (const FaceRow144& row : rows) {
    if (row.flipped) ++flipped;
    if (row.degenerate_uv) ++degenerate;
  }
  std::string out = "uv144 faces=";
  out += std::to_string(state.faces.size());
  out += " islands=" +
         std::to_string(islands144(state).size());
  out += " seams=" + std::to_string(state.seams.size());
  out += " cut_edges=" +
         std::to_string(cut_edges144(state).size());
  out += " flipped=" + std::to_string(flipped);
  out += " degenerate_uv=" + std::to_string(degenerate);
  out += " view=";
  out += view_mode_name144(state.view);
  out += " checker=" + std::to_string(state.checker_cells);
  out += " registry=68 i18n=114 cjk_merge=359";
  out += " unwrap=NOT_DONE";
  out += " mesh_import=NOT_DONE";
  out += " persistence=NOT_DONE";
  out += " real_window=NOT_VERIFIED";
  out += " real_click=NOT_VERIFIED";
  out += " gpu=NOT_VERIFIED";
  return out;
}

// ---- Section render --------------------------------
// English copy matching the Material Editor panel;
// drawn inside draw_material_editor below the node
// canvas. Controls edit through the transactional
// API above; the canvas draws the checkerboard and
// the authored UV triangles, and the tables draw
// the island rows and per-face stretch rows with
// flipped / degenerate faces named per row.

struct Probe144 {
  bool drawn = false;
  std::string title;
  std::string footer;
  std::size_t face_count = 0;
  std::size_t island_count = 0;
  std::size_t seam_count = 0;
  std::size_t cut_edge_count = 0;
  std::size_t flipped_count = 0;
  std::size_t degenerate_count = 0;
  std::string view_mode;
  int checker_cells = 0;
  std::vector<Island144> islands;
  std::vector<FaceRow144> rows;
};

struct SectionResult144 {
  std::string error;
  std::size_t rows_shown = 0;
  std::size_t island_rows = 0;
};

namespace detail {
inline void apply_edit144(State144* state,
                          const std::string& error,
                          const std::string& status) {
  state->last_error = error;
  if (error.empty()) state->last_status = status;
}
inline ImU32 island_colour144(int index) {
  static const ImU32 palette[8] = {
      IM_COL32(90, 160, 220, 200), IM_COL32(120, 200, 120, 200),
      IM_COL32(230, 180, 80, 200), IM_COL32(200, 110, 190, 200),
      IM_COL32(90, 200, 200, 200), IM_COL32(230, 120, 90, 200),
      IM_COL32(160, 150, 230, 200), IM_COL32(190, 210, 110, 200)};
  const int slot = ((index % 8) + 8) % 8;
  return palette[slot];
}
inline ImU32 stretch_colour144(const FaceRow144& row,
                               double warn, double bad) {
  if (row.degenerate_uv) return IM_COL32(220, 60, 200, 210);
  if (row.stretch_factor < 0.0)
    return IM_COL32(120, 120, 130, 200);
  if (row.stretch_factor >= bad)
    return IM_COL32(225, 70, 60, 210);
  if (row.stretch_factor >= warn)
    return IM_COL32(235, 190, 70, 210);
  return IM_COL32(90, 200, 110, 200);
}
}  // namespace detail

inline SectionResult144 render_section144(
    State144* state, Probe144* probe = nullptr) {
  SectionResult144 result;
  Probe144 local_probe;
  if (probe == nullptr) probe = &local_probe;
  *probe = Probe144();
  if (state == nullptr) {
    result.error = detail::err144("NullTarget",
                                  "render_section");
    return result;
  }
  probe->drawn = true;
  probe->title = "UV unwrap preview (islands / stretch / "
                 "checker)";

  ImGui::Separator();
  ImGui::TextUnformatted(
      "UV unwrap preview (islands / stretch / checker)");
  ImGui::SameLine();
  ImGui::TextDisabled(
      "(section of Material Editor; unwrap NOT_DONE, "
      "mesh import NOT_DONE, persistence NOT_DONE; "
      "real window NOT_VERIFIED)");

  // View mode buttons, checker resolution and
  // stretch thresholds through the transactional
  // API; slider ranges keep values valid, and a
  // refusal still stands by name below.
  const ViewMode144 modes[3] = {ViewMode144::Islands,
                                ViewMode144::Stretch,
                                ViewMode144::Checker};
  for (int i = 0; i < 3; ++i) {
    if (i > 0) ImGui::SameLine();
    char label[64];
    std::snprintf(label, sizeof(label), "%s%s",
                  state->view == modes[i] ? "[x] " : "[ ] ",
                  view_mode_name144(modes[i]));
    if (ImGui::SmallButton(label))
      detail::apply_edit144(
          state, set_view144(state, modes[i]),
          std::string("view ") + view_mode_name144(modes[i]));
  }
  ImGui::SameLine();
  if (ImGui::SmallButton("Load Authored Demo"))
    detail::apply_edit144(
        state, load_demo144(state),
        "loaded authored demo (6 faces, no mesh "
        "imported, no unwrap solved)");
  ImGui::SameLine();
  if (ImGui::SmallButton("Clear"))
    detail::apply_edit144(state, clear144(state),
                          "cleared UV preview faces");
  int cells = state->checker_cells;
  ImGui::SetNextItemWidth(180.0f);
  if (ImGui::SliderInt("Checker cells", &cells,
                       kMinCheckerCells144, 32))
    detail::apply_edit144(
        state, set_checker_cells144(state, cells),
        "checker cells " + std::to_string(cells));
  ImGui::SameLine();
  float warn = static_cast<float>(state->stretch_warn);
  float bad = static_cast<float>(state->stretch_bad);
  ImGui::SetNextItemWidth(160.0f);
  const bool warn_edited =
      ImGui::SliderFloat("Stretch warn", &warn, 1.05f, 4.0f,
                         "%.3g");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(160.0f);
  const bool bad_edited =
      ImGui::SliderFloat("Stretch bad", &bad, 1.1f, 8.0f,
                         "%.3g");
  if (warn_edited || bad_edited) {
    double new_warn = static_cast<double>(warn);
    double new_bad = static_cast<double>(bad);
    if (new_bad <= new_warn) new_bad = new_warn + 0.05;
    detail::apply_edit144(
        state,
        set_stretch_thresholds144(state, new_warn, new_bad),
        "stretch thresholds updated");
  }
  ImGui::TextDisabled(
      "(%zu authored faces, %zu seam marks; UVs "
      "authored, islands measured not solved)",
      state->faces.size(), state->seams.size());

  const std::vector<FaceRow144> rows = face_rows144(*state);
  const std::vector<Island144> island_rows =
      islands144(*state);
  const std::vector<CutEdge144> cut_edges =
      cut_edges144(*state);
  probe->rows = rows;
  probe->islands = island_rows;
  probe->face_count = state->faces.size();
  probe->island_count = island_rows.size();
  probe->seam_count = state->seams.size();
  probe->cut_edge_count = cut_edges.size();
  probe->view_mode = view_mode_name144(state->view);
  probe->checker_cells = state->checker_cells;
  for (const FaceRow144& row : rows) {
    if (row.flipped) ++probe->flipped_count;
    if (row.degenerate_uv) ++probe->degenerate_count;
  }

  // UV canvas: checkerboard over the unit square,
  // authored triangles mapped from UV [-0.1, 1.1],
  // cut edges on their shared segment (authored
  // seam red, UV discontinuity purple), island
  // labels at island UV centroids.
  if (ImGui::BeginChild("##uv144_canvas",
                        ImVec2(0.0f, 400.0f), true,
                        ImGuiWindowFlags_NoScrollbar |
                            ImGuiWindowFlags_NoScrollWithMouse)) {
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float side =
        std::min(avail.x, avail.y) - 24.0f;
    const ImVec2 box_min(origin.x + 12.0f, origin.y + 12.0f);
    const auto map_uv = [&box_min, side](double u, double v) {
      const float fx =
          static_cast<float>((u + 0.1) / 1.2);
      const float fy =
          static_cast<float>((1.1 - v) / 1.2);
      return ImVec2(box_min.x + fx * side,
                    box_min.y + fy * side);
    };
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        box_min, ImVec2(box_min.x + side, box_min.y + side),
        IM_COL32(28, 30, 38, 255));
    const int draw_cells = std::min(state->checker_cells, 32);
    for (int cy = 0; cy < draw_cells; ++cy)
      for (int cx = 0; cx < draw_cells; ++cx) {
        if ((cx + cy) % 2 != 0) continue;
        const double u0 = static_cast<double>(cx) /
                          static_cast<double>(draw_cells);
        const double u1 = static_cast<double>(cx + 1) /
                          static_cast<double>(draw_cells);
        const double v0 = static_cast<double>(cy) /
                          static_cast<double>(draw_cells);
        const double v1 = static_cast<double>(cy + 1) /
                          static_cast<double>(draw_cells);
        draw->AddRectFilled(map_uv(u0, v1), map_uv(u1, v0),
                            IM_COL32(70, 74, 88, 255));
      }
    draw->AddRect(map_uv(0.0, 1.0), map_uv(1.0, 0.0),
                  IM_COL32(200, 205, 220, 255), 0.0f, 0, 1.5f);
    for (std::size_t i = 0; i < state->faces.size(); ++i) {
      const Face144& face = state->faces[i];
      const FaceRow144& row = rows[i];
      ImU32 fill = IM_COL32(120, 120, 130, 200);
      if (state->view == ViewMode144::Islands)
        fill = detail::island_colour144(row.island);
      else if (state->view == ViewMode144::Stretch)
        fill = detail::stretch_colour144(
            row, state->stretch_warn, state->stretch_bad);
      else
        fill = row.checker_parity == 0
                   ? IM_COL32(215, 218, 226, 190)
                   : IM_COL32(60, 64, 78, 190);
      const ImVec2 p0 =
          map_uv(face.corners[0].u, face.corners[0].v);
      const ImVec2 p1 =
          map_uv(face.corners[1].u, face.corners[1].v);
      const ImVec2 p2 =
          map_uv(face.corners[2].u, face.corners[2].v);
      draw->AddTriangleFilled(p0, p1, p2, fill);
      draw->AddTriangle(
          p0, p1, p2,
          row.flipped ? IM_COL32(255, 140, 40, 255)
                      : IM_COL32(20, 22, 28, 255),
          row.flipped ? 2.5f : 1.0f);
    }
    for (const CutEdge144& edge : cut_edges) {
      const Face144* a = find_face144(*state, edge.face_a);
      if (a == nullptr || edge.shared_vertices.size() < 2)
        continue;
      ImVec2 points[2];
      int found = 0;
      for (const Corner144& corner : a->corners)
        for (const std::string& shared :
             edge.shared_vertices)
          if (corner.vertex_id == shared && found < 2)
            points[found++] = map_uv(corner.u, corner.v);
      if (found == 2)
        draw->AddLine(
            points[0], points[1],
            edge.authored_seam
                ? IM_COL32(240, 60, 60, 255)
                : IM_COL32(200, 90, 240, 255),
            3.0f);
    }
    for (const Island144& island : island_rows) {
      const double cu = 0.5 * (island.u_min + island.u_max);
      const double cv = 0.5 * (island.v_min + island.v_max);
      char label[64];
      std::snprintf(label, sizeof(label), "island %d",
                    island.index);
      draw->AddText(map_uv(cu, cv),
                    IM_COL32(10, 12, 16, 255), label);
    }
    if (state->faces.empty())
      draw->AddText(
          ImVec2(box_min.x + 12.0f, box_min.y + 12.0f),
          IM_COL32(160, 165, 178, 255),
          "No authored UV faces (none is invented); "
          "load the authored demo");
    const ImVec2 legend(box_min.x + side + 16.0f,
                        box_min.y);
    draw->AddText(legend, IM_COL32(215, 218, 226, 255),
                  "UV space [0,1] box");
    draw->AddText(ImVec2(legend.x, legend.y + 20.0f),
                  IM_COL32(240, 60, 60, 255),
                  "red edge: authored seam");
    draw->AddText(ImVec2(legend.x, legend.y + 40.0f),
                  IM_COL32(200, 90, 240, 255),
                  "purple edge: UV discontinuity");
    draw->AddText(ImVec2(legend.x, legend.y + 60.0f),
                  IM_COL32(255, 140, 40, 255),
                  "orange outline: flipped face");
    draw->AddText(ImVec2(legend.x, legend.y + 80.0f),
                  IM_COL32(220, 60, 200, 255),
                  "magenta fill: degenerate UV");
    char counts[192];
    std::snprintf(counts, sizeof(counts),
                  "%zu faces, %zu islands, %zu cut edges",
                  state->faces.size(), island_rows.size(),
                  cut_edges.size());
    draw->AddText(ImVec2(legend.x, legend.y + 104.0f),
                  IM_COL32(180, 205, 220, 255), counts);
  }
  ImGui::EndChild();

  // Island rows.
  if (!island_rows.empty() &&
      ImGui::BeginTable("##uv144_islands", 5,
                        ImGuiTableFlags_Borders |
                            ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Island", ImGuiTableColumnFlags_WidthFixed, 80.0f);
    ImGui::TableSetupColumn("Faces",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupColumn(
        "UV bounds", ImGuiTableColumnFlags_WidthFixed, 230.0f);
    ImGui::TableSetupColumn(
        "3D area", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "UV area", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableHeadersRow();
    for (const Island144& island : island_rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("island %d", island.index);
      ImGui::TableSetColumnIndex(1);
      std::string faces;
      for (const std::string& id : island.face_ids) {
        if (!faces.empty()) faces += " ";
        faces += id;
      }
      ImGui::TextWrapped("%s", faces.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("u %.3g..%.3g v %.3g..%.3g", island.u_min,
                  island.u_max, island.v_min, island.v_max);
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%.4g", island.area3d);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%.4g", island.uv_area_abs);
      ++result.island_rows;
    }
    ImGui::EndTable();
  }

  // Per-face stretch rows; flipped / degenerate /
  // outside / stretched faces named per row.
  if (rows.empty()) {
    ImGui::TextDisabled(
        "No UV faces; load the authored demo above "
        "(none is invented)");
  } else if (ImGui::BeginTable(
                 "##uv144_rows", 7,
                 ImGuiTableFlags_Borders |
                     ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn(
        "Face", ImGuiTableColumnFlags_WidthFixed, 150.0f);
    ImGui::TableSetupColumn(
        "Island", ImGuiTableColumnFlags_WidthFixed, 70.0f);
    ImGui::TableSetupColumn(
        "Area ratio", ImGuiTableColumnFlags_WidthFixed,
        100.0f);
    ImGui::TableSetupColumn(
        "Stretch", ImGuiTableColumnFlags_WidthFixed, 90.0f);
    ImGui::TableSetupColumn(
        "Angle max/mean (deg)",
        ImGuiTableColumnFlags_WidthFixed, 170.0f);
    ImGui::TableSetupColumn(
        "Checker cell/parity/span",
        ImGuiTableColumnFlags_WidthFixed, 210.0f);
    ImGui::TableSetupColumn("Status",
                            ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableHeadersRow();
    for (const FaceRow144& row : rows) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::TextUnformatted(row.face_id.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%d", row.island);
      ImGui::TableSetColumnIndex(2);
      if (row.area_ratio >= 0.0)
        ImGui::Text("%.4g", row.area_ratio);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(3);
      if (row.stretch_factor >= 0.0)
        ImGui::Text("%.4g", row.stretch_factor);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(4);
      if (row.angle_max_deg >= 0.0)
        ImGui::Text("%.4g / %.4g", row.angle_max_deg,
                    row.angle_mean_deg);
      else
        ImGui::TextDisabled("withheld");
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("(%d,%d) p%d %dx%d", row.checker_cell_u,
                  row.checker_cell_v, row.checker_parity,
                  row.checker_cells_spanned_u,
                  row.checker_cells_spanned_v);
      ImGui::TableSetColumnIndex(6);
      if (row.status == "ok") {
        ImGui::TextColored(ImVec4(0.55f, 0.9f, 0.6f, 1.0f),
                           "ok");
      } else {
        ImGui::PushStyleColor(ImGuiCol_Text,
                              ImVec4(1.0f, 0.6f, 0.4f, 1.0f));
        ImGui::TextWrapped("%s", row.status.c_str());
        ImGui::PopStyleColor();
      }
      ++result.rows_shown;
    }
    ImGui::EndTable();
  }

  if (!state->last_error.empty()) {
    ImGui::PushStyleColor(ImGuiCol_Text,
                          ImVec4(1.0f, 0.45f, 0.4f, 1.0f));
    ImGui::TextWrapped("%s", state->last_error.c_str());
    ImGui::PopStyleColor();
  } else if (!state->last_status.empty()) {
    ImGui::TextDisabled("%s", state->last_status.c_str());
  }
  probe->footer = describe144(*state);
  ImGui::PushStyleColor(ImGuiCol_Text,
                        ImGui::GetStyleColorVec4(
                            ImGuiCol_TextDisabled));
  ImGui::TextWrapped("%s", probe->footer.c_str());
  ImGui::PopStyleColor();
  result.error = state->last_error;
  return result;
}

}  // namespace wf::editor::uv144
