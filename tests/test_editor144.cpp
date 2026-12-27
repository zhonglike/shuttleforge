// One-hundred-forty-fourth cut B group: UV unwrap
// preview data layer (editor_uv144.h), mounted as
// a section of the existing Material Editor panel
// (panels77 draw_material_editor over material56)
// below the node canvas. Covers:
//   - registration verdict: section, not a new
//     panel -- registry stays 68, i18n 114, CJK
//     atlas merge 359 ripple zero (English copy);
//   - island division: face adjacency by shared
//     edge, authored seam marks and UV
//     discontinuities cut islands, unmarking /
//     healing UVs rejoins them;
//   - stretch rows: area ratio against state
//     density, stretch factor, angle distortion,
//     flipped / degenerate-UV / outside-unit faces
//     named with withheld values never faked;
//   - checker preview data: centroid cell, parity
//     and span per face, grid lines, negative UVs
//     in negative cells;
//   - transactional edits (add / remove face, set
//     corner UV, translate / scale island, seam
//     mark, view / checker / thresholds, demo,
//     clear) with named refusals byte-identical;
//   - strict serialization round-trip and named
//     malformed-text refusals;
//   - headless Material Editor panel frames (the
//     real draw_material_editor with the UV section
//     inside) CPU-rasterized to PNG evidence.
// Fixture names are neutral placeholders; no owner
// physical location appears in evidence.
// Honest gaps: no real UV unwrap algorithm, no
// mesh import, UV persistence NOT_DONE; real
// window / real click / GPU NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor144.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp src/scene/scene.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance144-20261227).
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
#include "weftforge/editor/editor_panels77.h"
#include "weftforge/editor/editor_recent118.h"
#include "weftforge/editor/editor_uv144.h"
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

namespace uv = wf::editor::uv144;
namespace mat56 = wf::editor::material56;
namespace p77 = wf::editor::panels77;
namespace rc = wf::editor::recent118;
namespace c112 = wf::editor::cjk112;
namespace th = wf::editor::theme108;
using wf::editor::UiContext;

uv::Corner144 corner(const char* vertex, double x, double y,
                     double u, double v) {
  uv::Corner144 entry;
  entry.vertex_id = vertex;
  entry.x_m = x;
  entry.y_m = y;
  entry.z_m = 0.0;
  entry.u = u;
  entry.v = v;
  return entry;
}

uv::Face144 face(const char* id, const uv::Corner144& a,
                 const uv::Corner144& b,
                 const uv::Corner144& c) {
  uv::Face144 entry;
  entry.id = id;
  entry.corners[0] = a;
  entry.corners[1] = b;
  entry.corners[2] = c;
  return entry;
}

// Two unit quads in a row, four triangles.
// f0/f1: quad one, UV u 0..0.5 v 0..0.5 (even).
// f2/f3: quad two, UV u 0.6..1.0 v 0..0.5; the
// shared edge v1-v2 carries different UVs on the
// two quads, so it is a UV discontinuity seam.
uv::State144 make_state() {
  uv::State144 state;
  check(uv::add_face144(
            &state,
            face("f0", corner("v0", 0, 0, 0.0, 0.0),
                 corner("v1", 1, 0, 0.5, 0.0),
                 corner("v2", 1, 1, 0.5, 0.5)))
            .empty(),
        "fixture f0");
  check(uv::add_face144(
            &state,
            face("f1", corner("v0", 0, 0, 0.0, 0.0),
                 corner("v2", 1, 1, 0.5, 0.5),
                 corner("v3", 0, 1, 0.0, 0.5)))
            .empty(),
        "fixture f1");
  check(uv::add_face144(
            &state,
            face("f2", corner("v1", 1, 0, 0.6, 0.0),
                 corner("v4", 2, 0, 1.0, 0.0),
                 corner("v2", 1, 1, 0.6, 0.5)))
            .empty(),
        "fixture f2");
  check(uv::add_face144(
            &state,
            face("f3", corner("v2", 1, 1, 0.6, 0.5),
                 corner("v4", 2, 0, 1.0, 0.0),
                 corner("v5", 2, 1, 1.0, 0.5)))
            .empty(),
        "fixture f3");
  return state;
}

const uv::FaceRow144* row_of(
    const std::vector<uv::FaceRow144>& rows, const char* id) {
  for (const uv::FaceRow144& row : rows)
    if (row.face_id == id) return &row;
  return nullptr;
}

void refused_edit(uv::State144& state,
                  const std::string& error,
                  const char* needle, const char* what,
                  const std::string& before) {
  check(contains(error, needle), what);
  check(uv::serialize144(state) == before,
        "refusal leaves state byte-identical");
}

void test_verdict_and_islands() {
  check(!uv::kRealWindowVerified &&
            !uv::kRealClickVerified && !uv::kGpuVerified &&
            !uv::kRegisteredAsPanel &&
            uv::kEmbeddedInMaterialEditor &&
            uv::kEditorAppMounted && !uv::kPersistenceDone &&
            !uv::kMeshImportDone &&
            !uv::kUnwrapAlgorithmDone &&
            uv::kAppPanelCount144 == 68 &&
            !uv::kA3Authorized && !uv::kBeyondUeClaimed,
        "144 verdict flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
  const c112::AppCodepoints112 codepoints =
      c112::app_codepoints112(rc::app_i18n_table118());
  check(codepoints.ok() && codepoints.entries == 114 &&
            codepoints.merge_codepoints.size() == 359,
        "CJK atlas merge 359 ripple zero");
  check(contains(uv::claim_real_gpu144(),
                 "RealGpuNotVerified"),
        "real GPU claim refused by name");
  check(contains(uv::claim_unwrap144(), "UnwrapNotDone"),
        "unwrap claim refused by name");

  uv::State144 state = make_state();
  check(uv::validate_state144(state).empty(),
        "fixture validates");
  // f0+f1 one island, f2+f3 another: the shared
  // edge v1-v2 is cut by UV discontinuity alone.
  std::vector<uv::Island144> islands = uv::islands144(state);
  check(islands.size() == 2, "two islands by UV seam");
  check(islands[0].face_ids.size() == 2 &&
            islands[0].face_ids[0] == "f0" &&
            islands[0].face_ids[1] == "f1",
        "island 0 faces named");
  check(islands[1].face_ids.size() == 2 &&
            islands[1].face_ids[0] == "f2",
        "island 1 faces named");
  check(near(islands[0].u_min, 0.0) &&
            near(islands[0].u_max, 0.5) &&
            near(islands[0].area3d, 1.0) &&
            near(islands[0].uv_area_abs, 0.25),
        "island 0 bounds and areas");
  const std::vector<uv::CutEdge144> cuts =
      uv::cut_edges144(state);
  check(cuts.size() == 1 && !cuts[0].authored_seam &&
            cuts[0].uv_discontinuity &&
            cuts[0].shared_vertices.size() == 2,
        "one UV discontinuity cut edge");
  const std::vector<uv::FaceRow144> rows =
      uv::face_rows144(state);
  const uv::FaceRow144* f0 = row_of(rows, "f0");
  const uv::FaceRow144* f2 = row_of(rows, "f2");
  check(f0 != nullptr && f0->island == 0 &&
            f2 != nullptr && f2->island == 1,
        "rows carry island index");

  // Authored seam mark splits f2 from f3.
  check(uv::set_seam144(&state, "f3", "f2", true).empty(),
        "mark seam f2-f3 (order normalised)");
  check(state.seams.size() == 1 &&
            state.seams[0].face_a == "f2" &&
            state.seams[0].face_b == "f3",
        "seam stored normalised");
  islands = uv::islands144(state);
  check(islands.size() == 3, "seam mark splits island");
  check(uv::cut_edges144(state).size() == 2,
        "two cut edges after seam mark");
  // Unmarking rejoins.
  check(uv::set_seam144(&state, "f2", "f3", false).empty(),
        "unmark seam");
  check(uv::islands144(state).size() == 2,
        "unmark rejoins island");

  // Healing the UV discontinuity (f2 corner v1/v2
  // UVs onto f0/f1 values) merges all four faces.
  check(uv::set_corner_uv144(&state, "f2", 0, 0.5, 0.0)
            .empty(),
        "heal f2 v1 uv");
  check(uv::set_corner_uv144(&state, "f2", 2, 0.5, 0.5)
            .empty(),
        "heal f2 v2 uv");
  check(uv::set_corner_uv144(&state, "f3", 0, 0.5, 0.5)
            .empty(),
        "heal f3 v2 uv");
  check(uv::islands144(state).size() == 1,
        "healed UVs merge into one island");
  check(uv::cut_edges144(state).empty(),
        "no cut edges after healing");

  // A lone face is its own island; empty state has
  // none and no rows are invented.
  uv::State144 empty;
  check(uv::islands144(empty).empty() &&
            uv::face_rows144(empty).empty() &&
            uv::cut_edges144(empty).empty(),
        "empty state invents nothing");
  check(contains(uv::describe144(empty), "faces=0") &&
            contains(uv::describe144(empty),
                     "unwrap=NOT_DONE"),
        "empty describe caliber");
}

void test_stretch_and_checker() {
  uv::State144 state = make_state();
  // Areas: each face 0.5 m2. UV areas f0/f1 0.125,
  // f2/f3 0.1. State density 0.45/2 = 0.225.
  // f0 ratio 0.25/0.225 = 1.111..., f2 0.2/0.225.
  std::vector<uv::FaceRow144> rows = uv::face_rows144(state);
  const uv::FaceRow144* f0 = row_of(rows, "f0");
  const uv::FaceRow144* f2 = row_of(rows, "f2");
  check(f0 != nullptr && near(f0->area3d, 0.5) &&
            near(f0->uv_area_signed, 0.125),
        "f0 areas");
  check(f0 != nullptr && near(f0->area_ratio, 0.25 / 0.225),
        "f0 area ratio against state density");
  check(f2 != nullptr && near(f2->area_ratio, 0.2 / 0.225) &&
            near(f2->stretch_factor, 0.225 / 0.2),
        "f2 ratio and stretch factor");
  // f0 UV is a uniform scale of its 3D shape:
  // zero angle distortion.
  check(f0 != nullptr && near(f0->angle_max_deg, 0.0, 1e-6) &&
            near(f0->angle_mean_deg, 0.0, 1e-6),
        "uniform face angle distortion zero");
  check(f0 != nullptr && f0->status == "ok" && !f0->flipped &&
            !f0->degenerate_uv && !f0->outside_unit,
        "f0 status ok");

  // Checker at 8 cells: f0 centroid u=1/3, v=1/6
  // -> cell (2,1) parity 1, bounds span u cells
  // 0..4 (u_max 0.5 lands in cell 4), v 0..4.
  check(f0 != nullptr && f0->checker_cell_u == 2 &&
            f0->checker_cell_v == 1 &&
            f0->checker_parity == 1,
        "f0 checker centroid cell and parity");
  check(f0 != nullptr && f0->checker_cells_spanned_u == 5 &&
            f0->checker_cells_spanned_v == 5,
        "f0 checker span");
  const uv::CheckerPreview144 preview =
      uv::checker_preview144(state);
  check(preview.cells == 8 &&
            preview.grid_lines.size() == 9 &&
            near(preview.grid_lines.front(), 0.0) &&
            near(preview.grid_lines.back(), 1.0) &&
            preview.rows.size() == 4,
        "checker preview grid lines and rows");
  check(uv::checker_parity144(0.01, 0.01, 8) == 0 &&
            uv::checker_parity144(0.2, 0.01, 8) == 1 &&
            uv::checker_parity144(-0.01, 0.01, 8) == 1,
        "checker parity incl negative cell");
  int cell_u = 0;
  int cell_v = 0;
  uv::checker_cell144(-0.01, 1.01, 8, &cell_u, &cell_v);
  check(cell_u == -1 && cell_v == 8,
        "checker cells never clamped");

  // Squeeze f2/f3 v to 0.05: strong stretch and
  // angle distortion, named by thresholds.
  check(uv::set_stretch_thresholds144(&state, 1.5, 2.5)
            .empty(),
        "set thresholds");
  check(uv::set_corner_uv144(&state, "f2", 2, 0.6, 0.05)
            .empty(),
        "squeeze f2");
  check(uv::set_corner_uv144(&state, "f3", 0, 0.6, 0.05)
            .empty(),
        "squeeze f3 a");
  check(uv::set_corner_uv144(&state, "f3", 2, 1.0, 0.05)
            .empty(),
        "squeeze f3 b");
  rows = uv::face_rows144(state);
  f2 = row_of(rows, "f2");
  check(f2 != nullptr && f2->stretch_factor > 2.5 &&
            contains(f2->status, "Uv144StretchBad"),
        "squeezed face stretch bad named");
  check(f2 != nullptr && f2->angle_max_deg > 20.0,
        "squeezed face angle distortion large");

  // Flipped face: reverse UV winding.
  uv::State144 flipped;
  check(uv::add_face144(
            &flipped,
            face("flip", corner("a", 0, 0, 0.0, 0.0),
                 corner("b", 1, 0, 0.0, 0.5),
                 corner("c", 0, 1, 0.5, 0.0)))
            .empty(),
        "fixture flipped face");
  rows = uv::face_rows144(flipped);
  check(rows.size() == 1 && rows[0].flipped &&
            rows[0].uv_area_signed < 0.0 &&
            contains(rows[0].status, "Uv144Flipped"),
        "flipped face named");
  check(near(rows[0].area_ratio, 1.0),
        "single face ratio is one");

  // Degenerate UV: all corners one UV point.
  // Ratio/stretch/angles withheld (-1), named.
  uv::State144 degenerate;
  check(uv::add_face144(
            &degenerate,
            face("deg", corner("a", 0, 0, 0.25, 0.25),
                 corner("b", 1, 0, 0.25, 0.25),
                 corner("c", 0, 1, 0.25, 0.25)))
            .empty(),
        "fixture degenerate uv face");
  rows = uv::face_rows144(degenerate);
  check(rows.size() == 1 && rows[0].degenerate_uv &&
            rows[0].area_ratio == -1.0 &&
            rows[0].stretch_factor == -1.0 &&
            rows[0].angle_max_deg == -1.0 &&
            contains(rows[0].status, "Uv144DegenerateUv"),
        "degenerate uv withheld and named");

  // Outside unit square flagged, values still read.
  uv::State144 outside;
  check(uv::add_face144(
            &outside,
            face("out", corner("a", 0, 0, -0.5, 0.0),
                 corner("b", 1, 0, 0.5, 0.0),
                 corner("c", 0, 1, 0.0, 1.5)))
            .empty(),
        "fixture outside face");
  rows = uv::face_rows144(outside);
  check(rows.size() == 1 && rows[0].outside_unit &&
            contains(rows[0].status, "Uv144OutsideUnit") &&
            rows[0].area_ratio > 0.0,
        "outside unit named, ratio reads");
}

void test_edits_and_refusals() {
  uv::State144 state = make_state();
  std::string before = uv::serialize144(state);

  refused_edit(state,
               uv::add_face144(
                   &state,
                   face("f0", corner("x", 5, 5, 0, 0),
                        corner("y", 6, 5, 0.1, 0),
                        corner("z", 5, 6, 0, 0.1))),
               "DuplicateFace", "duplicate face refused",
               before);
  refused_edit(state, uv::remove_face144(&state, "nope"),
               "FaceMissing", "remove missing refused",
               before);
  refused_edit(state,
               uv::set_corner_uv144(&state, "nope", 0, 0, 0),
               "FaceMissing", "set uv missing refused",
               before);
  refused_edit(state,
               uv::set_corner_uv144(&state, "f0", 3, 0, 0),
               "CornerIndexOutOfRange",
               "corner index refused", before);
  refused_edit(state,
               uv::set_corner_uv144(&state, "f0", 0, 99.0, 0),
               "UvOutOfRange", "uv out of range refused",
               before);
  refused_edit(
      state,
      uv::set_corner_uv144(
          &state, "f0", 0,
          std::numeric_limits<double>::quiet_NaN(), 0),
      "UvOutOfRange", "uv NaN refused", before);
  // Degenerate 3D face (collinear positions).
  refused_edit(state,
               uv::add_face144(
                   &state,
                   face("flat", corner("p", 0, 5, 0, 0),
                        corner("q", 1, 5, 0.1, 0),
                        corner("r", 2, 5, 0.2, 0))),
               "DegenerateFace", "degenerate face refused",
               before);
  // Same vertex id, different position.
  refused_edit(state,
               uv::add_face144(
                   &state,
                   face("conflict",
                        corner("v0", 9, 9, 0, 0),
                        corner("s", 10, 9, 0.1, 0),
                        corner("t", 9, 10, 0, 0.1))),
               "VertexPositionConflict",
               "vertex position conflict refused", before);
  // Duplicate corner vertex inside one face.
  refused_edit(state,
               uv::add_face144(
                   &state,
                   face("dupc", corner("m", 0, 9, 0, 0),
                        corner("m", 0, 9, 0.1, 0),
                        corner("n", 1, 10, 0, 0.1))),
               "DuplicateCornerVertex",
               "duplicate corner refused", before);
  // Seam refusals: self, non-adjacent (f0/f3 share
  // only v2), missing, double-mark, unmark-unmarked.
  refused_edit(state, uv::set_seam144(&state, "f0", "f0", true),
               "SeamSelfFace", "seam self refused", before);
  refused_edit(state, uv::set_seam144(&state, "f0", "f3", true),
               "SeamNotAdjacent", "seam non-adjacent refused",
               before);
  refused_edit(state,
               uv::set_seam144(&state, "f0", "nope", true),
               "FaceMissing", "seam missing refused", before);
  refused_edit(state,
               uv::set_seam144(&state, "f0", "f1", false),
               "SeamNotMarked", "unmark unmarked refused",
               before);
  check(uv::set_seam144(&state, "f0", "f1", true).empty(),
        "mark seam f0-f1");
  before = uv::serialize144(state);
  refused_edit(state, uv::set_seam144(&state, "f1", "f0", true),
               "SeamAlreadyMarked", "double mark refused",
               before);
  // Removing f0 drops its seam in the same edit.
  check(uv::remove_face144(&state, "f0").empty(),
        "remove f0");
  check(state.faces.size() == 3 && state.seams.empty(),
        "remove face drops its seams");
  check(uv::validate_state144(state).empty(),
        "state valid after remove");

  // Island translate moves only that island.
  state = make_state();
  check(uv::translate_island144(&state, "f2", 0.0, 0.25)
            .empty(),
        "translate island of f2");
  const uv::Face144* f0 = uv::find_face144(state, "f0");
  const uv::Face144* f2 = uv::find_face144(state, "f2");
  check(f0 != nullptr && near(f0->corners[0].v, 0.0) &&
            f2 != nullptr && near(f2->corners[0].v, 0.25),
        "translate moves only its island");
  check(uv::islands144(state).size() == 2,
        "translate keeps islands");
  before = uv::serialize144(state);
  refused_edit(state,
               uv::translate_island144(&state, "f2", 99.0, 0),
               "UvOutOfRange", "translate out of range refused",
               before);
  refused_edit(state,
               uv::translate_island144(&state, "nope", 0, 0),
               "FaceMissing", "translate missing refused",
               before);
  // Island scale about its centroid: island f0/f1
  // centroid u 0.25; scaling by 2 sends u 0 -> -0.25
  // and u 0.5 -> 0.75.
  state = make_state();
  check(uv::scale_island144(&state, "f0", 2.0).empty(),
        "scale island of f0");
  f0 = uv::find_face144(state, "f0");
  check(f0 != nullptr && near(f0->corners[0].u, -0.25) &&
            near(f0->corners[1].u, 0.75),
        "scale about island centroid");
  before = uv::serialize144(state);
  refused_edit(state, uv::scale_island144(&state, "f0", 0.0),
               "ScaleFactorOutOfRange", "scale zero refused",
               before);
  refused_edit(state,
               uv::scale_island144(&state, "f0", -1.0),
               "ScaleFactorOutOfRange",
               "scale negative refused", before);

  // Settings refusals.
  refused_edit(state, uv::set_checker_cells144(&state, 0),
               "CheckerCellsOutOfRange", "checker 0 refused",
               before);
  refused_edit(state, uv::set_checker_cells144(&state, 65),
               "CheckerCellsOutOfRange", "checker 65 refused",
               before);
  check(uv::set_checker_cells144(&state, 16).empty() &&
            state.checker_cells == 16,
        "checker 16 accepted");
  before = uv::serialize144(state);
  refused_edit(state,
               uv::set_stretch_thresholds144(&state, 1.0, 2.0),
               "StretchWarnOutOfRange", "warn 1 refused",
               before);
  refused_edit(state,
               uv::set_stretch_thresholds144(&state, 2.0, 2.0),
               "StretchBadOutOfRange", "bad<=warn refused",
               before);
  check(uv::set_view144(&state, uv::ViewMode144::Checker)
                .empty() &&
            state.view == uv::ViewMode144::Checker,
        "set view checker");

  // Null targets refused by name.
  check(contains(uv::add_face144(nullptr, uv::Face144()),
                 "NullTarget"),
        "add null refused");
  check(contains(uv::remove_face144(nullptr, "f0"),
                 "NullTarget"),
        "remove null refused");
  check(contains(uv::set_seam144(nullptr, "f0", "f1", true),
                 "NullTarget"),
        "seam null refused");
  check(contains(uv::load_demo144(nullptr), "NullTarget"),
        "demo null refused");
  check(contains(uv::clear144(nullptr), "NullTarget"),
        "clear null refused");
  check(contains(uv::render_section144(nullptr).error,
                 "NullTarget"),
        "section null refused");

  // Demo: six faces, quad1 island, quad2 island,
  // quad3 split by authored seam into two islands,
  // squeezed quad3 faces stretch.
  uv::State144 demo;
  check(uv::load_demo144(&demo).empty(), "load demo");
  check(demo.faces.size() == 6 && demo.seams.size() == 1,
        "demo shape");
  check(uv::islands144(demo).size() == 4,
        "demo four islands");
  const std::vector<uv::CutEdge144> demo_cuts =
      uv::cut_edges144(demo);
  std::size_t authored = 0;
  std::size_t discontinuity = 0;
  for (const uv::CutEdge144& edge : demo_cuts) {
    if (edge.authored_seam) ++authored;
    if (edge.uv_discontinuity) ++discontinuity;
  }
  check(authored == 1 && discontinuity >= 2,
        "demo cut edges both kinds");
  const std::vector<uv::FaceRow144> demo_rows =
      uv::face_rows144(demo);
  const uv::FaceRow144* quad3 =
      row_of(demo_rows, "face_quad3_a");
  check(quad3 != nullptr && quad3->stretch_factor > 1.5,
        "demo quad3 stretched");
  check(contains(uv::describe144(demo), "islands=4") &&
            contains(uv::describe144(demo),
                     "mesh_import=NOT_DONE") &&
            contains(uv::describe144(demo),
                     "persistence=NOT_DONE") &&
            contains(uv::describe144(demo),
                     "real_window=NOT_VERIFIED") &&
            contains(uv::describe144(demo), "registry=68"),
        "demo describe caliber");
  check(uv::clear144(&demo).empty() && demo.faces.empty() &&
            demo.seams.empty(),
        "clear demo");
}

void test_serialization() {
  uv::State144 state = make_state();
  check(uv::set_seam144(&state, "f2", "f3", true).empty(),
        "fixture seam for serialization");
  check(uv::set_view144(&state, uv::ViewMode144::Islands)
            .empty(),
        "fixture view");
  check(uv::set_checker_cells144(&state, 12).empty(),
        "fixture checker");
  const std::string text = uv::serialize144(state);
  uv::State144 restored;
  check(uv::deserialize144(text, &restored).empty(),
        "deserialize round-trip");
  check(uv::serialize144(restored) == text,
        "round-trip byte-identical");
  check(restored.faces.size() == 4 &&
            restored.seams.size() == 1 &&
            restored.view == uv::ViewMode144::Islands &&
            restored.checker_cells == 12,
        "round-trip fields");

  const auto refused = [&state](const std::string& bad,
                                const char* needle,
                                const char* what) {
    uv::State144 target = state;
    const std::string target_before =
        uv::serialize144(target);
    check(contains(uv::deserialize144(bad, &target), needle),
          what);
    check(uv::serialize144(target) == target_before,
          "malformed target byte-identical");
  };
  refused("weftforge-uv144 2\n", "MalformedText",
          "bad header refused");
  refused("", "MalformedText", "empty text refused");
  {
    std::string bad = text;
    const std::size_t at = bad.find("mode=islands");
    check(at != std::string::npos, "mode text present");
    bad.replace(at, std::string("mode=islands").size(),
                "mode=unwrap");
    refused(bad, "ViewModeUnknown", "unknown mode refused");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("faces count=4");
    bad.replace(at, std::string("faces count=4").size(),
                "faces count=5");
    refused(bad, "MalformedText",
            "face count mismatch refused");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("face id=f1");
    bad.replace(at, std::string("face id=f1").size(),
                "face id=f0");
    refused(bad, "DuplicateFace",
            "duplicate face text refused");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("seam a=f2 b=f3");
    check(at != std::string::npos, "seam text present");
    bad.replace(at, std::string("seam a=f2 b=f3").size(),
                "seam a=f3 b=f2");
    refused(bad, "SeamNotNormalised",
            "unnormalised seam text refused");
  }
  {
    std::string bad = text;
    const std::size_t at = bad.find("u=0.5");
    check(at != std::string::npos, "uv text present");
    bad.replace(at, std::string("u=0.5").size(), "u=wide");
    refused(bad, "MalformedText", "bad number refused");
  }
  refused(text + "extra\n", "MalformedText",
          "trailing line refused");
  {
    std::string bad = text;
    bad.erase(bad.size() - std::string("end\n").size());
    refused(bad, "MalformedText", "missing end refused");
  }
  check(contains(uv::deserialize144(text, nullptr),
                 "NullTarget"),
        "deserialize null refused");
}

// ---- Headless frames -----------------------------
// The real Material Editor panel
// (draw_material_editor) with the UV section
// inside, CPU-rasterized. EditorApp::frame needs
// an RHI device, so this is the real panel window,
// not a captured whole EditorApp frame.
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


mat56::MaterialEditorDoc sample_material() {
  mat56::MaterialEditorDoc doc;
  mat56::EditorMatNode colour;
  colour.id = 1;
  colour.kind = mat56::MatNodeKind::Constant;
  colour.params.const_type = mat56::MatType::Vec3;
  colour.params.const_value = {0.8f, 0.2f, 0.1f, 1.0f};
  colour.label = "Base Colour";
  colour.x = 0.0;
  colour.y = 0.0;
  check(doc.add_node(colour).empty(), "frame colour node");
  mat56::EditorMatNode uv_node;
  uv_node.id = 2;
  uv_node.kind = mat56::MatNodeKind::Uv;
  uv_node.label = "UV";
  uv_node.x = 0.0;
  uv_node.y = 120.0;
  check(doc.add_node(uv_node).empty(), "frame uv node");
  mat56::EditorMatNode roughness;
  roughness.id = 4;
  roughness.kind = mat56::MatNodeKind::Constant;
  roughness.params.const_type = mat56::MatType::Scalar;
  roughness.params.const_value = {0.35f, 0.0f, 0.0f, 0.0f};
  roughness.label = "Roughness Value";
  roughness.x = 0.0;
  roughness.y = 240.0;
  check(doc.add_node(roughness).empty(),
        "frame roughness node");
  mat56::EditorMatNode output;
  output.id = 3;
  output.kind = mat56::MatNodeKind::PbrOutput;
  output.x = 300.0;
  output.y = 40.0;
  check(doc.add_node(output).empty(), "frame output node");
  check(doc.connect(1, 3, 0).empty(),
        "frame connect base colour");
  check(doc.connect(4, 3, 1).empty(),
        "frame connect roughness");
  return doc;
}

struct Frame144 {
  p77::MaterialState state;
  mat56::MaterialEditorDoc doc;
  p77::MaterialResult result;
};

void render_frame144(Frame144& frame, UiContext& ui,
                     int width, int height) {
  ui.begin_frame({}, width, height, 1.0f, 1.0f / 60.0f);
  ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
  ImGui::SetNextWindowSize(
      ImVec2(static_cast<float>(width) - 32.0f,
             static_cast<float>(height) - 32.0f));
  frame.result = p77::draw_material_editor(
      "Material Editor###material_graph", &frame.state,
      &frame.doc);
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "material editor panel submits geometry");
}

void test_frames(const std::string& dir) {
  const int width = 1280;
  const int height = 1260;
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

  Frame144 frame;
  frame.doc = sample_material();
  uv::State144& preview = frame.state.uv144;
  check(uv::load_demo144(&preview).empty(),
        "frame load authored demo");
  check(uv::set_view144(&preview, uv::ViewMode144::Stretch)
            .empty(),
        "frame stretch view");
  preview.last_status =
      "loaded authored demo (6 faces, no mesh "
      "imported, no unwrap solved)";
  render_frame144(frame, ui, width, height);
  const uv::Probe144& probe = frame.result.uv144_probe;
  check(frame.result.draw.visible && probe.drawn &&
            probe.face_count == 6 && probe.island_count == 4 &&
            probe.seam_count == 1 &&
            probe.cut_edge_count >= 3 &&
            probe.rows.size() == 6 &&
            probe.islands.size() == 4 &&
            probe.view_mode == "stretch" &&
            probe.checker_cells == 8,
        "uv section inside material editor panel");
  check(contains(probe.footer, "registry=68") &&
            contains(probe.footer, "unwrap=NOT_DONE") &&
            contains(probe.footer,
                     "mesh_import=NOT_DONE") &&
            contains(probe.footer,
                     "persistence=NOT_DONE") &&
            contains(probe.footer,
                     "real_window=NOT_VERIFIED"),
        "footer caliber");
  const std::vector<std::uint8_t> en_image =
      capture("uv144_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en material editor panel rasterized");
  std::printf("EVIDENCE en footer=%s\n",
              probe.footer.c_str());

  // Checker view with a flipped face added: the row
  // stands named flipped, sibling rows still read.
  check(uv::add_face144(
            &preview,
            face("face_flip", corner("w0", 0, 2, 0.05, 0.65),
                 corner("w1", 1, 2, 0.05, 0.95),
                 corner("w2", 0, 3, 0.35, 0.65)))
            .empty(),
        "frame add flipped face");
  check(uv::set_view144(&preview, uv::ViewMode144::Checker)
            .empty(),
        "frame checker view");
  preview.last_status.clear();
  preview.last_error = "Uv144Flipped:face=face_flip";
  render_frame144(frame, ui, width, height);
  check(probe.drawn && probe.face_count == 7 &&
            probe.flipped_count == 1 &&
            probe.rows.size() == 7 &&
            probe.rows[6].flipped &&
            contains(probe.rows[6].status, "Uv144Flipped") &&
            !probe.rows[0].flipped,
        "flipped row stands in frame, sibling reads");
  (void)capture("uv144_en_checker_flipped.png");

  // Null targets refused by name (legacy paths).
  p77::MaterialResult null_result =
      p77::draw_material_editor(
          "Material Editor###material_graph", nullptr,
          &frame.doc);
  check(contains(null_result.draw.error, "NullRefused"),
        "material editor null state refused by name");
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance144-20261227";
  test_verdict_and_islands();
  test_stretch_and_checker();
  test_edits_and_refusals();
  test_serialization();
  test_frames(dir);
  std::printf("editor144 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
