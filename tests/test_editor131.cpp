// 131st cut B group: measure tool
// (editor_measure131.h embedded in the Viewport
// panel of EditorApp, section + overlay). Covers:
//   - geometry: two-point distance (3D Euclidean
//     + horizontal/vertical components + signed
//     delta), three-point angle at the vertex
//     (degrees/radians, collinear valid), polygon
//     area (3D Newell + XZ-projected shoelace +
//     perimeter + centroid, vertical polygon
//     projected 0 valid);
//   - unit formatting cm/m/km auto + fixed,
//     cm^2/m^2/km^2, non-finite refusal;
//   - snapping: entity nearest-in-radius wins
//     over grid, grid axis rounding, toggles off
//     passthrough, invalid options refused;
//   - list transactions: add / pending build +
//     finish / cancel / remove / select / clear /
//     mode + snap setters, capacity 64, and
//     transactional refusals (coincident points,
//     degenerate + self-intersecting polygon,
//     non-finite / out-of-range coordinates,
//     wrong point count, missing measurement)
//     leaving list + pending + selection
//     untouched;
//   - registration verdict: a section + overlay
//     of the Viewport panel, not a new panel --
//     registry stays 68, i18n table 114;
//   - bilingual copy reuses merged-atlas glyphs
//     only, merge unchanged 359, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (mirrored
//     chrome around the real measure section and
//     overlay): injected Add-point clicks build
//     a pending distance snapped to an entity,
//     injected Finish lands it, injected list
//     click selects, injected Delete removes.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / GPU
// upload NOT_VERIFIED (injected ImGui IO + CPU
// rasterisation only); EditorApp::frame needs
// an RHI device, so the evidence mirrors the
// editor chrome around the real section +
// overlay, not a captured EditorApp frame
// (editor_app.cpp is syntax-checked separately;
// its mount drives exactly the transactions
// exercised here). Viewport click picking to
// place points NOT_VERIFIED / not wired; the
// EditorApp point source is the camera target.
// A3 unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor131.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance131-20261227).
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
#include "weftforge/editor/editor_measure131.h"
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

namespace ms = wf::editor::measure131;
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
using wf::editor::UiContext;
using wf::Vec3;

constexpr std::size_t kExpectedMerge131 = 359;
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
  return true;
}

void test_flags_registration() {
  check(!ms::kRealWindowVerified && !ms::kRealClickVerified &&
            !ms::kGpuUploadVerified && ms::kEditorAppMounted &&
            !ms::kRegisteredAsPanel &&
            ms::kEmbeddedInViewport &&
            ms::kAppPanelCount131 == 68 && !ms::kA3Authorized &&
            !ms::kBeyondUeClaimed,
        "honest flags");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_geometry() {
  ms::Result131 r;
  // 3-4-5 in XZ plus height: delta (3, 12, 4) ->
  // horizontal 5, vertical 12, distance 13.
  check(ms::compute_distance131(Vec3{0, 0, 0}, Vec3{3, 12, 4},
                                &r)
            .empty() &&
            near(r.distance, 13.0, 1e-9) &&
            near(r.horizontal, 5.0, 1e-9) &&
            near(r.vertical, 12.0, 1e-9) &&
            near(r.dx, 3.0, 1e-9) && near(r.dy, 12.0, 1e-9) &&
            near(r.dz, 4.0, 1e-9),
        "distance 3d + components");
  check(ms::compute_distance131(Vec3{1, 2, 3}, Vec3{1, 2, 3},
                                &r)
                .find("CoincidentPointsRefused") !=
            std::string::npos,
        "distance coincident refused");
  check(contains(ms::compute_distance131(
                     Vec3{kInf, 0, 0}, Vec3{1, 0, 0}, &r),
                 "NonFiniteCoordinateRefused"),
        "distance non-finite refused");
  check(contains(ms::compute_distance131(
                     Vec3{2e6f, 0, 0}, Vec3{1, 0, 0}, &r),
                 "CoordinateOutOfRangeRefused"),
        "distance out-of-range refused");
  check(contains(ms::compute_distance131(Vec3{}, Vec3{1, 0, 0},
                                         nullptr),
                 "NullTarget"),
        "distance null refused");

  check(ms::compute_angle131(Vec3{1, 0, 0}, Vec3{0, 0, 0},
                             Vec3{0, 0, 1}, &r)
            .empty() &&
            near(r.angle_deg, 90.0, 1e-9) &&
            near(r.angle_rad, ms::kPi131 / 2.0, 1e-9) &&
            near(r.arm_a, 1.0, 1e-9) && near(r.arm_b, 1.0, 1e-9),
        "angle right angle");
  check(ms::compute_angle131(Vec3{1, 0, 0}, Vec3{0, 0, 0},
                             Vec3{-2, 0, 0}, &r)
                .empty() &&
            near(r.angle_deg, 180.0, 1e-9),
        "angle collinear 180 valid");
  check(ms::compute_angle131(Vec3{1, 0, 0}, Vec3{0, 0, 0},
                             Vec3{3, 0, 0}, &r)
                .empty() &&
            near(r.angle_deg, 0.0, 1e-9),
        "angle collinear 0 valid");
  check(contains(ms::compute_angle131(Vec3{0, 0, 0},
                                      Vec3{0, 0, 0},
                                      Vec3{1, 0, 0}, &r),
                 "CoincidentPointsRefused"),
        "angle zero arm refused");
  check(contains(ms::compute_angle131(
                     Vec3{1, 0, 0}, Vec3{0, kInf, 0},
                     Vec3{0, 0, 1}, &r),
                 "NonFiniteCoordinateRefused"),
        "angle non-finite vertex refused");

  // Flat 4x3 rectangle: area 12 both ways.
  const std::vector<ms::Point131> rect = {
      pt(0, 0, 0), pt(4, 0, 0), pt(4, 0, 3), pt(0, 0, 3)};
  check(ms::compute_area131(rect, &r).empty() &&
            near(r.area_3d, 12.0, 1e-9) &&
            near(r.area_projected, 12.0, 1e-9) &&
            near(r.perimeter, 14.0, 1e-9) &&
            near(r.centroid.x, 2.0, 1e-6) &&
            near(r.centroid.z, 1.5, 1e-6),
        "area flat rectangle");
  // Tilted square in the XY plane (vertical):
  // 3D area 4, XZ projection 0, still valid.
  const std::vector<ms::Point131> wall = {
      pt(0, 0, 0), pt(2, 0, 0), pt(2, 2, 0), pt(0, 2, 0)};
  check(ms::compute_area131(wall, &r).empty() &&
            near(r.area_3d, 4.0, 1e-9) &&
            near(r.area_projected, 0.0, 1e-9),
        "area vertical polygon projected zero valid");
  // Sloped triangle: legs along X and (0,1,1).
  const std::vector<ms::Point131> tri = {pt(0, 0, 0),
                                         pt(2, 0, 0),
                                         pt(0, 1, 1)};
  check(ms::compute_area131(tri, &r).empty() &&
            near(r.area_3d, std::sqrt(2.0), 1e-9) &&
            near(r.area_projected, 1.0, 1e-9),
        "area sloped triangle 3d vs projected");
  const std::vector<ms::Point131> collinear = {
      pt(0, 0, 0), pt(1, 0, 0), pt(2, 0, 0)};
  check(contains(ms::compute_area131(collinear, &r),
                 "DegeneratePolygonRefused"),
        "area collinear degenerate refused");
  const std::vector<ms::Point131> bowtie = {
      pt(0, 0, 0), pt(2, 0, 2), pt(2, 0, 0), pt(0, 0, 2)};
  check(contains(ms::compute_area131(bowtie, &r),
                 "SelfIntersectingPolygonRefused"),
        "area bowtie refused");
  const std::vector<ms::Point131> dup = {pt(0, 0, 0),
                                         pt(1, 0, 0),
                                         pt(1, 0, 0)};
  check(contains(ms::compute_area131(dup, &r),
                 "CoincidentPointsRefused"),
        "area duplicate point refused");
  const std::vector<ms::Point131> closed = {
      pt(0, 0, 0), pt(1, 0, 0), pt(1, 0, 1), pt(0, 0, 0)};
  check(contains(ms::compute_area131(closed, &r),
                 "CoincidentPointsRefused"),
        "area closing duplicate refused");
  check(contains(ms::compute_area131({pt(0, 0, 0), pt(1, 0, 0)},
                                     &r),
                 "TooFewPointsRefused"),
        "area too few refused");
  std::printf(
      "EVIDENCE geometry dist=13 angle90 area12 "
      "wall_proj=0\n");
}

void test_units() {
  std::string error;
  check(ms::format_length131(0.25, ms::Unit131::Auto, &error) ==
            "25.0 cm" &&
            error.empty(),
        "format auto cm");
  check(ms::format_length131(13.0, ms::Unit131::Auto, nullptr) ==
            "13.000 m",
        "format auto m");
  check(ms::format_length131(2500.0, ms::Unit131::Auto,
                             nullptr) == "2.500 km",
        "format auto km");
  check(ms::format_length131(13.0, ms::Unit131::Centimeter,
                             nullptr) == "1300.0 cm",
        "format fixed cm");
  check(ms::format_length131(0.5, ms::Unit131::Kilometer,
                             nullptr) == "0.001 km",
        "format fixed km");
  check(ms::format_length131(kNan, ms::Unit131::Auto, &error)
                .empty() &&
            contains(error, "NonFiniteLengthRefused"),
        "format nan refused");
  check(ms::format_length131(-1.0, ms::Unit131::Auto, &error)
                .empty() &&
            contains(error, "NonFiniteLengthRefused"),
        "format negative refused");
  check(ms::format_area131(0.5, ms::Unit131::Auto, nullptr) ==
            "5000.0 cm^2",
        "format area auto cm2");
  check(ms::format_area131(12.0, ms::Unit131::Auto, nullptr) ==
            "12.000 m^2",
        "format area auto m2");
  check(ms::format_area131(2.5e6, ms::Unit131::Auto, nullptr) ==
            "2.5000 km^2",
        "format area auto km2");
  check(ms::format_area131(kNan, ms::Unit131::Auto, &error)
                .empty() &&
            contains(error, "NonFiniteAreaRefused"),
        "format area nan refused");
  ms::Result131 r;
  check(ms::compute_distance131(Vec3{0, 0, 0}, Vec3{3, 12, 4},
                                &r)
            .empty(),
        "units fixture distance");
  check(ms::format_result131(r, ms::Unit131::Auto) ==
            "13.000 m (h 5.000 m, v 12.000 m)",
        "format result distance");
}

void test_snap() {
  const std::vector<ms::SnapTarget131> targets = {
      ms::SnapTarget131{Vec3{10, 0, 0}, "Gate"},
      ms::SnapTarget131{Vec3{-5, 1, 2}, "Pier"}};
  ms::SnapResult131 snapped = ms::snap_point131(
      Vec3{9.4f, 0.2f, 0.1f}, targets, true, true, 1.0, 2.0);
  check(snapped.ok() && snapped.point.snapped_entity &&
            !snapped.point.snapped_grid &&
            snapped.point.label == "Gate" &&
            near(snapped.point.pos.x, 10.0, 1e-6),
        "snap entity wins over grid");
  snapped = ms::snap_point131(Vec3{3.4f, 0.6f, -1.2f}, targets,
                              true, true, 1.0, 2.0);
  check(snapped.ok() && snapped.point.snapped_grid &&
            near(snapped.point.pos.x, 3.0, 1e-6) &&
            near(snapped.point.pos.y, 1.0, 1e-6) &&
            near(snapped.point.pos.z, -1.0, 1e-6),
        "snap grid rounding");
  snapped = ms::snap_point131(Vec3{3.4f, 0.6f, -1.2f}, targets,
                              false, false, 1.0, 2.0);
  check(snapped.ok() && !snapped.point.snapped_entity &&
            !snapped.point.snapped_grid &&
            near(snapped.point.pos.x, 3.4, 1e-6),
        "snap off passthrough");
  snapped = ms::snap_point131(Vec3{12.5f, 0, 0}, targets, true,
                              false, 1.0, 2.0);
  check(snapped.ok() && !snapped.point.snapped_entity,
        "snap outside radius no entity snap");
  check(contains(ms::snap_point131(Vec3{}, targets, true, true,
                                   0.0, 2.0)
                     .error,
                 "InvalidGridStepRefused"),
        "snap bad grid step refused");
  check(contains(ms::snap_point131(Vec3{}, targets, true, true,
                                   1.0, -1.0)
                     .error,
                 "InvalidSnapRadiusRefused"),
        "snap bad radius refused");
  check(contains(ms::snap_point131(Vec3{kInf, 0, 0}, targets,
                                   true, true, 1.0, 2.0)
                     .error,
                 "NonFiniteCoordinateRefused"),
        "snap non-finite raw refused");
  // A non-finite target is skipped, not fatal.
  const std::vector<ms::SnapTarget131> dirty = {
      ms::SnapTarget131{Vec3{kInf, 0, 0}, "Bad"},
      ms::SnapTarget131{Vec3{1, 0, 0}, "Good"}};
  snapped = ms::snap_point131(Vec3{1.2f, 0, 0}, dirty, true,
                              false, 1.0, 2.0);
  check(snapped.ok() && snapped.point.label == "Good",
        "snap skips non-finite target");
}

void test_model() {
  ms::State131 state;
  check(ms::add_measurement131(&state, ms::Kind131::Distance,
                               {pt(0, 0, 0), pt(3, 12, 4)})
            .ok() &&
            state.items.size() == 1 &&
            state.selected_id == state.items[0].id &&
            state.added == 1,
        "add distance");
  const std::uint64_t dist_id = state.items[0].id;
  check(ms::add_measurement131(&state, ms::Kind131::Angle,
                               {pt(1, 0, 0), pt(0, 0, 0),
                                pt(0, 0, 1)})
            .ok(),
        "add angle");
  check(ms::add_measurement131(
            &state, ms::Kind131::Area,
            {pt(0, 0, 0), pt(4, 0, 0), pt(4, 0, 3), pt(0, 0, 3)})
            .ok() &&
            state.items.size() == 3,
        "add area");
  check(contains(ms::describe131(state), "items=3") &&
            contains(ms::describe131(state), "registry=68"),
        "describe");

  // Transactional refusals leave everything put.
  const ms::State131 before = state;
  check(contains(ms::add_measurement131(
                     &state, ms::Kind131::Distance,
                     {pt(1, 1, 1), pt(1, 1, 1)})
                     .error,
                 "CoincidentPointsRefused") &&
            same_state(state, before),
        "add coincident refused untouched");
  check(contains(ms::add_measurement131(
                     &state, ms::Kind131::Distance,
                     {pt(0, 0, 0)})
                     .error,
                 "WrongPointCountRefused") &&
            same_state(state, before),
        "add wrong count refused untouched");
  check(contains(ms::add_measurement131(
                     &state, ms::Kind131::Area,
                     {pt(0, 0, 0), pt(1, 0, 0), pt(2, 0, 0)})
                     .error,
                 "DegeneratePolygonRefused") &&
            same_state(state, before),
        "add degenerate refused untouched");
  check(contains(ms::select131(&state, 9999),
                 "MissingMeasurementRefused") &&
            same_state(state, before),
        "select missing refused untouched");
  check(contains(ms::remove131(&state, 9999).error,
                 "MissingMeasurementRefused") &&
            same_state(state, before),
        "remove missing refused untouched");
  check(state.refusals >= 5, "refusals counted");

  check(ms::select131(&state, dist_id).empty() &&
            state.selected_id == dist_id,
        "select by id");
  check(ms::remove131(&state, dist_id).ok() &&
            state.items.size() == 2 && state.selected_id == 0 &&
            ms::find131(state, dist_id) == nullptr,
        "remove selected clears selection");

  // Pending build with entity snap, then finish.
  ms::State131 pending_state;
  const std::vector<ms::SnapTarget131> targets = {
      ms::SnapTarget131{Vec3{10, 0, 0}, "Gate"}};
  check(ms::add_pending_point131(&pending_state,
                                 Vec3{9.5f, 0, 0}, targets)
            .ok() &&
            pending_state.pending.size() == 1 &&
            pending_state.pending[0].snapped_entity,
        "pending add snapped");
  const ms::State131 pending_before = pending_state;
  check(contains(ms::add_pending_point131(&pending_state,
                                          Vec3{10, 0, 0},
                                          targets)
                     .error,
                 "CoincidentPointsRefused") &&
            same_state(pending_state, pending_before),
        "pending coincident refused untouched");
  check(contains(ms::finish_pending131(&pending_state).error,
                 "WrongPointCountRefused") &&
            same_state(pending_state, pending_before),
        "finish too early refused untouched");
  check(ms::add_pending_point131(&pending_state, Vec3{10, 0, 5},
                                 targets)
            .ok(),
        "pending second point");
  check(contains(ms::add_pending_point131(&pending_state,
                                          Vec3{0, 0, 9},
                                          targets)
                     .error,
                 "PendingFullRefused"),
        "pending full refused");
  check(ms::finish_pending131(&pending_state).ok() &&
            pending_state.items.size() == 1 &&
            pending_state.pending.empty(),
        "finish lands measurement");
  ms::Result131 r;
  check(ms::compute131(pending_state.items[0], &r).empty() &&
            near(r.distance, 5.0, 1e-9),
        "finished distance value");

  // Mode switch drops pending; cancel too.
  check(ms::add_pending_point131(&pending_state, Vec3{0, 0, 0},
                                 targets)
            .ok() &&
            ms::set_mode131(&pending_state, ms::Kind131::Area)
                .empty() &&
            pending_state.pending.empty() &&
            pending_state.mode == ms::Kind131::Area,
        "mode switch clears pending");
  check(ms::add_pending_point131(&pending_state, Vec3{0, 0, 0},
                                 targets)
            .ok() &&
            ms::cancel_pending131(&pending_state).empty() &&
            pending_state.pending.empty(),
        "cancel pending");
  check(contains(ms::set_snap131(&pending_state, true, true,
                                 -1.0, 2.0),
                 "InvalidGridStepRefused") &&
            pending_state.grid_step == 1.0,
        "set snap invalid refused untouched");
  check(ms::set_snap131(&pending_state, false, true, 0.5, 3.0)
                .empty() &&
            !pending_state.snap_entity &&
            pending_state.snap_grid &&
            near(pending_state.grid_step, 0.5, 1e-12),
        "set snap applies");

  // Capacity.
  ms::State131 full;
  bool filled = true;
  for (std::size_t i = 0; i < ms::kCapacity131; ++i) {
    const float x = static_cast<float>(i) * 2.0f;
    if (!ms::add_measurement131(&full, ms::Kind131::Distance,
                                {pt(x, 0, 0), pt(x + 1, 0, 0)})
             .ok())
      filled = false;
  }
  check(filled && full.items.size() == ms::kCapacity131,
        "capacity fills");
  const ms::State131 full_before = full;
  check(contains(ms::add_measurement131(
                     &full, ms::Kind131::Distance,
                     {pt(0, 5, 0), pt(1, 5, 0)})
                     .error,
                 "CapacityRefused") &&
            same_state(full, full_before),
        "capacity refusal untouched");
  check(ms::clear131(&full).empty() && full.items.empty() &&
            full.selected_id == 0,
        "clear");
  check(ms::validate_state131(state).empty() &&
            ms::validate_state131(pending_state).empty(),
        "validate state ok");
  std::printf("EVIDENCE model items=%zu refusals=%zu\n",
              state.items.size(), state.refusals);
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
  for (const std::string& text : ms::drawn_zh_copy131()) {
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
        "every drawn measure131 zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge131,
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
        "ui atlas full merge incl measure copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : ms::drawn_zh_copy131()) {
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
  check(glyphs, "measure131 zh glyphs resolve");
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
// the real measure section + overlay in a
// Viewport window (the EditorApp mount drives
// the same render131 / draw_overlay131 and the
// same add/finish/select/remove transactions;
// the host here supplies the point source and
// entity targets exactly as EditorApp supplies
// the camera target and document entities, and
// projects top-down where EditorApp projects
// through the viewport camera).
struct Frame131 {
  ms::State131 state;
  ms::Probe131 probe;
  Vec3 next_point{9.5f, 0.0f, 0.0f};
  int overlay_segments = 0;
};

Frame131 make_frame131() {
  Frame131 frame;
  check(ms::add_measurement131(&frame.state,
                               ms::Kind131::Distance,
                               {pt(-6, 0, -4), pt(-1, 2, 0)})
            .ok(),
        "frame fixture distance");
  check(ms::add_measurement131(&frame.state, ms::Kind131::Angle,
                               {pt(2, 0, -5), pt(5, 0, -5),
                                pt(5, 0, -2)})
            .ok(),
        "frame fixture angle");
  check(ms::add_measurement131(
            &frame.state, ms::Kind131::Area,
            {pt(-6, 0, 2), pt(-1, 0, 2), pt(-1, 0, 6),
             pt(-6, 0, 6)})
            .ok(),
        "frame fixture area");
  check(ms::select131(&frame.state, frame.state.items[0].id)
            .empty(),
        "frame fixture select");
  return frame;
}

void render_frame131(Frame131& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  const ms::Copy131 copy = ms::copy131(language);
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
    ImGui::TextUnformatted("Gate Mesh");
    ImGui::TextUnformatted("Pier Marker");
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
    host.current_point = [&frame]() { return frame.next_point; };
    host.targets = []() {
      return std::vector<ms::SnapTarget131>{
          ms::SnapTarget131{Vec3{10, 0, 0}, "Gate"},
          ms::SnapTarget131{Vec3{-6, 0, -4}, "Pier"}};
    };
    const std::string error = ms::render131(
        &frame.state, theme, language, host, &frame.probe);
    (void)error;
    ImGui::Separator();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(at, ImVec2(at.x + 608.0f, at.y + 400.0f),
                        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 608.0f, at.y + 400.0f),
                  IM_COL32(74, 74, 74, 255));
    for (int i = 1; i < 8; ++i) {
      const float gx = at.x + 76.0f * static_cast<float>(i);
      draw->AddLine(ImVec2(gx, at.y),
                    ImVec2(gx, at.y + 400.0f),
                    IM_COL32(52, 52, 52, 255), 1.0f);
      const float gy = at.y + 50.0f * static_cast<float>(i);
      draw->AddLine(ImVec2(at.x, gy),
                    ImVec2(at.x + 608.0f, gy),
                    IM_COL32(52, 52, 52, 255), 1.0f);
    }
    // Top-down projection mirror: world X/Z in
    // [-12, 12] onto the canvas.
    const auto project = [at](const Vec3& world, float* sx,
                              float* sy) {
      *sx = at.x + (world.x + 12.0f) / 24.0f * 608.0f;
      *sy = at.y + (world.z + 12.0f) / 24.0f * 400.0f;
      return true;
    };
    frame.overlay_segments =
        ms::draw_overlay131(frame.state, theme, project);
    frame.probe.overlay_segments = frame.overlay_segments;
    draw->AddText(ImVec2(at.x + 12.0f, at.y + 12.0f),
                  IM_COL32(242, 242, 242, 255), copy.title);
  }
  ImGui::End();
  ImGui::SetNextWindowPos(ImVec2(988.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(276.0f, 640.0f));
  if (ImGui::Begin("Inspector")) {
    ImGui::TextUnformatted(ms::describe131(frame.state).c_str());
    ImGui::Text("%s: %zu", copy.selected,
                frame.state.items.size());
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move131(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button131(bool pressed, float x, float y) {
  wf::WindowEvent event;
  event.type = pressed ? wf::WindowEventType::MouseButtonPressed
                       : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at131(Frame131& frame, UiContext& ui,
                 i18n::Language language, float x, float y,
                 int width, int height) {
  render_frame131(frame, ui, language, {mouse_move131(x, y)},
                  width, height);
  render_frame131(frame, ui, language,
                  {mouse_move131(x, y),
                   mouse_button131(true, x, y)},
                  width, height);
  render_frame131(frame, ui, language,
                  {mouse_move131(x, y),
                   mouse_button131(false, x, y)},
                  width, height);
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

  Frame131 frame = make_frame131();
  render_frame131(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn && frame.probe.title == "Measure" &&
            frame.probe.items_drawn == 3 &&
            frame.overlay_segments >= 7,
        "en measure section + overlay drawn");
  const std::vector<std::uint8_t> en_image =
      capture("measure131_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en items=%d segments=%d footer=%s\n",
              frame.probe.items_drawn, frame.overlay_segments,
              frame.probe.footer.c_str());

  // Injected Add-point click: raw point near the
  // Gate entity snaps onto it.
  frame.next_point = Vec3{9.5f, 0.0f, 0.0f};
  click_at131(frame, ui, i18n::Language::En,
              (frame.probe.add_x0 + frame.probe.add_x1) * 0.5f,
              (frame.probe.add_y0 + frame.probe.add_y1) * 0.5f,
              width, height);
  check(frame.state.pending.size() == 1 &&
            frame.state.pending[0].snapped_entity &&
            frame.state.pending[0].label == "Gate",
        "injected add click snaps to entity");
  frame.next_point = Vec3{10.0f, 0.0f, 5.0f};
  render_frame131(frame, ui, i18n::Language::En, {}, width,
                  height);
  click_at131(frame, ui, i18n::Language::En,
              (frame.probe.add_x0 + frame.probe.add_x1) * 0.5f,
              (frame.probe.add_y0 + frame.probe.add_y1) * 0.5f,
              width, height);
  check(frame.state.pending.size() == 2,
        "injected add click second point");
  render_frame131(frame, ui, i18n::Language::En, {}, width,
                  height);
  click_at131(frame, ui, i18n::Language::En,
              (frame.probe.finish_x0 + frame.probe.finish_x1) *
                  0.5f,
              (frame.probe.finish_y0 + frame.probe.finish_y1) *
                  0.5f,
              width, height);
  check(frame.state.items.size() == 4 &&
            frame.state.pending.empty(),
        "injected finish click lands measurement");
  render_frame131(frame, ui, i18n::Language::En, {}, width,
                  height);
  const std::vector<std::uint8_t> after_image =
      capture("measure131_en_after.png");
  check(after_image != en_image,
        "after-finish frame differs from initial");

  // Injected list click selects the first item;
  // Delete click removes the selection.
  click_at131(frame, ui, i18n::Language::En,
              (frame.probe.first_x0 + frame.probe.first_x1) *
                  0.5f,
              (frame.probe.first_y0 + frame.probe.first_y1) *
                  0.5f,
              width, height);
  check(frame.state.selected_id == frame.state.items[0].id,
        "injected list click selects");
  render_frame131(frame, ui, i18n::Language::En, {}, width,
                  height);
  const std::size_t count_before = frame.state.items.size();
  click_at131(frame, ui, i18n::Language::En,
              (frame.probe.remove_x0 + frame.probe.remove_x1) *
                  0.5f,
              (frame.probe.remove_y0 + frame.probe.remove_y1) *
                  0.5f,
              width, height);
  check(frame.state.items.size() == count_before - 1 &&
            frame.state.selected_id == 0,
        "injected delete click removes selection");

  Frame131 zh_frame = make_frame131();
  render_frame131(zh_frame, ui, i18n::Language::ZhCn, {}, width,
                  height);
  check(zh_frame.probe.drawn &&
            zh_frame.probe.items_drawn == 3,
        "zh measure section drawn");
  const std::vector<std::uint8_t> zh_image =
      capture("measure131_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf("EVIDENCE zh items=%d footer=%s\n",
              zh_frame.probe.items_drawn,
              zh_frame.probe.footer.c_str());
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance131-20261227";
  test_flags_registration();
  test_geometry();
  test_units();
  test_snap();
  test_model();
  test_atlas();
  test_frames(dir);
  std::printf("editor131 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
