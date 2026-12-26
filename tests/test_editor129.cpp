// 129th cut B group: scene outline minimap
// navigation (editor_outlinemap129.h embedded
// in the Hierarchy panel of EditorApp). Covers:
//   - snapshot over the live document: traversal
//     order, world position through the parent
//     chain (child plots at world X/Z), category
//     from real components (mesh / camera /
//     group / plain), hidden / locked /
//     selection flags, bounds and counts;
//   - view transform: world<->map round-trip,
//     north-up orientation, drag pan, cursor-
//     anchored zoom with clamping, fit-to-bounds
//     (incl. single-point and empty scene),
//     centre-on, ensure-visible minimum pan,
//     grid step, named refusals leaving the view
//     untouched;
//   - pick: nearest within radius, hidden never
//     picks, locked picks, tie toward the
//     earlier outline row, empty-map no-hit;
//   - viewport box: approximate ground footprint
//     from camera target / distance / fov /
//     aspect, named refusals;
//   - category colour: theme tokens only,
//     monochrome (grey) in all three shipped
//     themes, distinct shape token per category;
//   - registration verdict: a section of the
//     Hierarchy panel, not a new panel --
//     registry stays 68, i18n table 114; the
//     Debug Minimap chunk view is a different
//     surface and is not replaced (the
//     canonical "minimap" red belongs to that
//     surface and stays retained, untouched);
//   - bilingual copy reuses merged-atlas glyphs
//     only, merge unchanged 359, glyphs resolve
//     in the UiContext font;
//   - headless whole-window en + zh frames
//     CPU-rasterized to PNG evidence (mirrored
//     chrome around the real map section and
//     real outline rows): injected marker click
//     selects + locates (camera target moves),
//     injected drag pans without picking,
//     injected wheel zooms around the cursor,
//     injected outline-row click rings / reveals
//     the new primary on the map.
// Fixture names are neutral placeholders; no
// owner physical location appears in evidence.
// Honest gaps: real window / real click / real
// wheel / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// evidence mirrors the editor chrome around the
// real map section, not a captured EditorApp
// frame (editor_app.cpp is syntax-checked
// separately; its mount drives exactly the
// pick_locate transaction exercised here). A3
// unauthorized (a3_online_authorized=false).
// Own main, single TU plus UiContext, the editor
// core document sources and vendored ImGui.
//
// Build: g++ -std=c++20 -Iinclude
//   -Ithird_party/imgui -Ithird_party/stb
//   -Ithird_party -O0
//   -Wall -Wextra -Wshadow -Wpedantic -Werror
//   tests/test_editor129.cpp
//   src/editor/ui_context.cpp src/editor/id.cpp
//   src/editor/document.cpp src/core/result.cpp
//   src/core/math.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
// Optional argv[1]: evidence PNG directory
// (default docs/reports/m8-m11-advance129-20261227).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "weftforge/editor/editor_cjk112.h"
#include "weftforge/editor/editor_outlinemap129.h"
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

namespace m129 = wf::editor::outlinemap129;
namespace rc = wf::editor::recent118;
namespace i18n = wf::editor::i18n106;
namespace th = wf::editor::theme108;
namespace c112 = wf::editor::cjk112;
namespace ed = wf::editor;
using wf::editor::UiContext;

constexpr std::size_t kExpectedMerge129 = 359;

// ---- Fixture --------------------------------------
// Neutral scene: a group at (10, 0, -6) with a
// mesh child offset (+3, 0, +2) -> world (13,-4);
// a camera at (-14, 2, 8); a plain marker at
// (0,0,14); a hidden mesh at (18,0,10); a locked
// plain at (-6,0,-12).
struct Fixture129 {
  ed::EditorDocument document =
      ed::EditorDocument::create("Fixture");
  ed::ObjectId group;
  ed::ObjectId mesh_child;
  ed::ObjectId camera;
  ed::ObjectId plain;
  ed::ObjectId hidden_mesh;
  ed::ObjectId locked_plain;
};

ed::ObjectId add_at(Fixture129& fixture, const char* name,
                    ed::ObjectId parent, float x, float y,
                    float z) {
  const auto id = fixture.document.add_object(name, parent);
  check(id.ok(), "fixture add object");
  const ed::ObjectId object_id =
      id.ok() ? id.value() : ed::kInvalidObjectId;
  wf::Transform transform;
  transform.position = wf::Vec3{x, y, z};
  check(fixture.document.set_transform(object_id, transform)
            .ok(),
        "fixture set transform");
  return object_id;
}

Fixture129 make_fixture() {
  Fixture129 fixture;
  fixture.group = add_at(fixture, "Harbor Group",
                         ed::kInvalidObjectId, 10.0f, 0.0f,
                         -6.0f);
  fixture.mesh_child =
      add_at(fixture, "Gate Mesh", fixture.group, 3.0f,
             0.0f, 2.0f);
  ed::Components mesh_components;
  mesh_components.mesh = ed::MeshComponent{};
  check(fixture.document
            .set_components(fixture.mesh_child,
                            mesh_components)
            .ok(),
        "fixture mesh component");
  fixture.camera = add_at(fixture, "Scene Camera",
                          ed::kInvalidObjectId, -14.0f,
                          2.0f, 8.0f);
  ed::Components camera_components;
  camera_components.camera = ed::CameraComponent{};
  check(fixture.document
            .set_components(fixture.camera, camera_components)
            .ok(),
        "fixture camera component");
  fixture.plain = add_at(fixture, "Pier Marker",
                         ed::kInvalidObjectId, 0.0f, 0.0f,
                         14.0f);
  fixture.hidden_mesh = add_at(fixture, "Hidden Buoy",
                               ed::kInvalidObjectId, 18.0f,
                               0.0f, 10.0f);
  check(fixture.document
            .set_components(fixture.hidden_mesh,
                            mesh_components)
            .ok(),
        "fixture hidden mesh component");
  check(fixture.document.set_hidden(fixture.hidden_mesh, true)
            .ok(),
        "fixture hide object");
  fixture.locked_plain = add_at(fixture, "Locked Post",
                                ed::kInvalidObjectId, -6.0f,
                                0.0f, -12.0f);
  check(fixture.document
            .set_locked(fixture.locked_plain, true)
            .ok(),
        "fixture lock object");
  return fixture;
}

void test_flags_registration() {
  check(m129::kEditorAppMounted &&
            !m129::kRegisteredAsPanel &&
            m129::kEmbeddedInHierarchy &&
            m129::kAppPanelCount129 == 68 &&
            !m129::kDebugMinimapReplaced &&
            !m129::kRealWindowVerified &&
            !m129::kRealClickVerified &&
            !m129::kRealWheelVerified &&
            !m129::kGpuUploadVerified && !m129::kA3Authorized &&
            !m129::kBeyondUeClaimed,
        "129 flags embedded section not panel");
  check(rc::app_registry118().panels.size() == 68,
        "registry stays 68");
  check(rc::app_i18n_table118().entries.size() == 114,
        "i18n table stays 114");
}

void test_snapshot() {
  Fixture129 fixture = make_fixture();
  std::set<ed::ObjectId> selection;
  selection.insert(fixture.mesh_child);
  selection.insert(fixture.plain);
  const m129::Snapshot129 snap = m129::collect129(
      fixture.document, selection, fixture.mesh_child);
  check(snap.ok() && snap.entities.size() == 6,
        "snapshot six entities");
  check(snap.count_mesh == 2 && snap.count_camera == 1 &&
            snap.count_group == 1 && snap.count_plain == 2 &&
            snap.count_hidden == 1 &&
            snap.count_selected == 2,
        "snapshot category counts");
  // Traversal order: group before its child.
  check(snap.entities[0].id == fixture.group &&
            snap.entities[1].id == fixture.mesh_child,
        "snapshot traversal order parent first");
  const m129::Entity129* child =
      m129::find_entity129(snap, fixture.mesh_child);
  check(child != nullptr && near(child->world_x, 13.0, 1e-4) &&
            near(child->world_z, -4.0, 1e-4) &&
            child->depth == 1 && child->selected &&
            child->primary &&
            child->category == m129::Category129::Mesh,
        "child world position through parent chain");
  const m129::Entity129* group =
      m129::find_entity129(snap, fixture.group);
  check(group != nullptr &&
            group->category == m129::Category129::Group &&
            !group->selected,
        "group category from children");
  const m129::Entity129* camera =
      m129::find_entity129(snap, fixture.camera);
  check(camera != nullptr &&
            camera->category == m129::Category129::Camera &&
            near(camera->world_y, 2.0, 1e-4),
        "camera category and height kept");
  check(snap.has_bounds && near(snap.min_x, -14.0, 1e-4) &&
            near(snap.max_x, 18.0, 1e-4) &&
            near(snap.min_z, -12.0, 1e-4) &&
            near(snap.max_z, 14.0, 1e-4),
        "snapshot bounds");
  // Empty document: no bounds, no error.
  ed::EditorDocument empty =
      ed::EditorDocument::create("Empty");
  const m129::Snapshot129 empty_snap =
      m129::collect129(empty, {}, ed::kInvalidObjectId);
  check(empty_snap.ok() && empty_snap.entities.empty() &&
            !empty_snap.has_bounds,
        "empty snapshot");
  // World position of a gone id refuses by name.
  wf::Vec3 pos{0.0f, 0.0f, 0.0f};
  check(contains(m129::world_position129(
                     fixture.document, ed::kInvalidObjectId,
                     &pos, nullptr),
                 "EntityGoneRefused"),
        "gone entity named refusal");
}

void test_view() {
  m129::View129 view;
  view.center_x = 2.0;
  view.center_z = -3.0;
  view.pixels_per_meter = 10.0;
  view.width_px = 400.0f;
  view.height_px = 300.0f;
  float px = 0.0f;
  float py = 0.0f;
  view.world_to_map(2.0, -3.0, &px, &py);
  check(near(px, 200.0, 1e-4) && near(py, 150.0, 1e-4),
        "centre maps to canvas centre");
  // North (-Z) is up, east (+X) is right.
  float north_x = 0.0f;
  float north_y = 0.0f;
  view.world_to_map(2.0, -13.0, &north_x, &north_y);
  float east_x = 0.0f;
  float east_y = 0.0f;
  view.world_to_map(12.0, -3.0, &east_x, &east_y);
  check(north_y < 150.0f && east_x > 200.0f,
        "north up east right");
  double wx = 0.0;
  double wz = 0.0;
  view.map_to_world(east_x, east_y, &wx, &wz);
  check(near(wx, 12.0, 1e-6) && near(wz, -3.0, 1e-6),
        "map world round trip");
  // Pan: content follows cursor (+10px -> centre
  // moves -1m at 10px/m).
  check(m129::pan_pixels129(&view, 10.0f, -20.0f).empty() &&
            near(view.center_x, 1.0, 1e-9) &&
            near(view.center_z, -1.0, 1e-9),
        "pan follows cursor");
  // Zoom anchored at a pixel keeps its world point.
  double anchor_x = 0.0;
  double anchor_z = 0.0;
  view.map_to_world(300.0f, 60.0f, &anchor_x, &anchor_z);
  check(m129::zoom_at129(&view, 300.0f, 60.0f, 2.0f)
            .empty() &&
            near(view.pixels_per_meter, 20.0, 1e-9),
        "zoom doubles scale");
  double after_x = 0.0;
  double after_z = 0.0;
  view.map_to_world(300.0f, 60.0f, &after_x, &after_z);
  check(near(after_x, anchor_x, 1e-9) &&
            near(after_z, anchor_z, 1e-9),
        "zoom anchor world point stays");
  // Clamps hold at both ends, anchor still holds.
  for (int i = 0; i < 40; ++i)
    (void)m129::zoom_at129(&view, 200.0f, 150.0f, 2.0f);
  check(near(view.pixels_per_meter,
             m129::kMaxPixelsPerMeter129, 1e-9),
        "zoom clamps at max");
  for (int i = 0; i < 80; ++i)
    (void)m129::zoom_at129(&view, 200.0f, 150.0f, 0.5f);
  check(near(view.pixels_per_meter,
             m129::kMinPixelsPerMeter129, 1e-9),
        "zoom clamps at min");
  // Refusals leave the view untouched.
  const m129::View129 before = view;
  check(contains(m129::zoom_at129(&view, 0.0f, 0.0f, 0.0f),
                 "ZoomFactorRefused") &&
            view.center_x == before.center_x &&
            view.pixels_per_meter == before.pixels_per_meter,
        "zoom factor refusal untouched");
  check(contains(m129::pan_pixels129(
                     &view,
                     std::numeric_limits<float>::quiet_NaN(),
                     0.0f),
                 "PanNonFiniteRefused"),
        "pan nonfinite refusal");
  m129::View129 bad;
  check(contains(m129::validate_view129(bad),
                 "CanvasEmptyRefused"),
        "empty canvas refusal");
  bad.width_px = 100.0f;
  bad.height_px = 100.0f;
  bad.pixels_per_meter = 1e9;
  check(contains(m129::validate_view129(bad),
                 "ViewScaleOutOfRangeRefused"),
        "scale range refusal");
  // Fit: bounds inside margin on both axes.
  Fixture129 fixture = make_fixture();
  const m129::Snapshot129 snap = m129::collect129(
      fixture.document, {}, ed::kInvalidObjectId);
  m129::View129 fit;
  fit.width_px = 360.0f;
  fit.height_px = 260.0f;
  check(m129::fit_view129(&fit, snap, 18.0f).empty(),
        "fit ok");
  bool inside = true;
  for (const m129::Entity129& entity : snap.entities) {
    float ex = 0.0f;
    float ey = 0.0f;
    fit.world_to_map(entity.world_x, entity.world_z, &ex,
                     &ey);
    if (ex < 17.9f || ex > 342.1f || ey < 17.9f ||
        ey > 242.1f)
      inside = false;
  }
  check(inside, "fit keeps every entity in margin");
  check(near(fit.center_x, 2.0, 1e-9) &&
            near(fit.center_z, 1.0, 1e-9),
        "fit centres on bounds");
  // Single point fit centres, sane scale.
  ed::EditorDocument single =
      ed::EditorDocument::create("Single");
  const auto only = single.add_object(
      "Only", ed::kInvalidObjectId);
  check(only.ok(), "single add");
  wf::Transform transform;
  transform.position = wf::Vec3{5.0f, 0.0f, -7.0f};
  check(single.set_transform(only.value(), transform).ok(),
        "single transform");
  const m129::Snapshot129 single_snap =
      m129::collect129(single, {}, ed::kInvalidObjectId);
  m129::View129 single_view;
  single_view.width_px = 200.0f;
  single_view.height_px = 200.0f;
  check(m129::fit_view129(&single_view, single_snap, 18.0f)
                .empty() &&
            near(single_view.center_x, 5.0, 1e-9) &&
            near(single_view.center_z, -7.0, 1e-9) &&
            single_view.pixels_per_meter >=
                m129::kMinPixelsPerMeter129,
        "single point fit");
  // Empty fit centres origin.
  ed::EditorDocument empty =
      ed::EditorDocument::create("Empty");
  const m129::Snapshot129 empty_snap =
      m129::collect129(empty, {}, ed::kInvalidObjectId);
  check(m129::fit_view129(&single_view, empty_snap, 18.0f)
                .empty() &&
            near(single_view.center_x, 0.0, 1e-9),
        "empty fit origin");
  // Ensure-visible: minimum pan, then stable.
  m129::View129 reveal;
  reveal.center_x = 0.0;
  reveal.center_z = 0.0;
  reveal.pixels_per_meter = 10.0;
  reveal.width_px = 200.0f;
  reveal.height_px = 200.0f;
  const m129::Entity129* camera =
      m129::find_entity129(snap, fixture.camera);
  check(camera != nullptr &&
            m129::ensure_visible129(&reveal, *camera, 24.0f),
        "ensure visible pans");
  float cx = 0.0f;
  float cy = 0.0f;
  reveal.world_to_map(camera->world_x, camera->world_z, &cx,
                      &cy);
  check(cx >= 23.9f && cx <= 176.1f && cy >= 23.9f &&
            cy <= 176.1f,
        "revealed inside margin");
  check(!m129::ensure_visible129(&reveal, *camera, 24.0f),
        "ensure visible stable when inside");
  // Grid step is 1/2/5 x 10^n near 40px.
  check(near(m129::grid_step129(10.0), 5.0, 1e-9) &&
            near(m129::grid_step129(40.0), 1.0, 1e-9) &&
            near(m129::grid_step129(0.1), 500.0, 1e-9),
        "grid step nice values");
}

void test_pick_viewport() {
  Fixture129 fixture = make_fixture();
  const m129::Snapshot129 snap = m129::collect129(
      fixture.document, {}, ed::kInvalidObjectId);
  m129::View129 view;
  view.width_px = 360.0f;
  view.height_px = 260.0f;
  check(m129::fit_view129(&view, snap, 18.0f).empty(),
        "pick fit");
  const auto at = [&view](const m129::Entity129& entity) {
    float px = 0.0f;
    float py = 0.0f;
    view.world_to_map(entity.world_x, entity.world_z, &px,
                      &py);
    return std::pair<float, float>(px, py);
  };
  const m129::Entity129* child =
      m129::find_entity129(snap, fixture.mesh_child);
  const std::pair<float, float> child_px = at(*child);
  const m129::Pick129 pick = m129::pick129(
      snap, view, child_px.first, child_px.second, 10.0f);
  check(pick.found && pick.id == fixture.mesh_child &&
            pick.distance_px < 0.01,
        "pick exact marker");
  // Hidden never picks, even dead centre.
  const m129::Entity129* hidden =
      m129::find_entity129(snap, fixture.hidden_mesh);
  const std::pair<float, float> hidden_px = at(*hidden);
  const m129::Pick129 hidden_pick = m129::pick129(
      snap, view, hidden_px.first, hidden_px.second, 6.0f);
  check(!hidden_pick.found && hidden_pick.error.empty(),
        "hidden entity not pickable");
  // Locked picks normally.
  const m129::Entity129* locked =
      m129::find_entity129(snap, fixture.locked_plain);
  const std::pair<float, float> locked_px = at(*locked);
  check(m129::pick129(snap, view, locked_px.first,
                      locked_px.second, 10.0f)
            .id == fixture.locked_plain,
        "locked entity pickable");
  // Empty corner: named no-hit shape (found=false).
  check(!m129::pick129(snap, view, 2.0f, 2.0f, 4.0f).found,
        "empty map no hit");
  // Bad radius refuses by name.
  check(contains(m129::pick129(snap, view, 0.0f, 0.0f, 0.0f)
                     .error,
                 "PickInputRefused"),
        "pick radius refusal");
  // Viewport box maths + refusals.
  m129::ViewportBox129 box;
  check(m129::make_viewport_box129(
            wf::Vec3{1.0f, 0.0f, 2.0f}, 10.0f, 0.7853981f,
            1.6f, &box)
            .empty() &&
            box.valid && near(box.center_x, 1.0, 1e-9) &&
            near(box.half_z, 10.0 * std::tan(0.39269905),
                 1e-4) &&
            near(box.half_x, box.half_z * 1.6, 1e-6),
        "viewport footprint maths");
  check(contains(m129::make_viewport_box129(
                     wf::Vec3{0.0f, 0.0f, 0.0f}, 0.0f, 0.8f,
                     1.0f, &box),
                 "ViewportInputRefused"),
        "viewport distance refusal");
  check(contains(m129::make_viewport_box129(
                     wf::Vec3{0.0f, 0.0f, 0.0f}, 10.0f, 0.8f,
                     -1.0f, &box),
                 "ViewportInputRefused"),
        "viewport aspect refusal");
}

void test_theme_tokens() {
  const th::Theme themes[3] = {th::dark_theme(),
                               th::light_theme(),
                               th::high_contrast_theme()};
  const m129::Category129 categories[4] = {
      m129::Category129::Mesh, m129::Category129::Camera,
      m129::Category129::Group, m129::Category129::Plain};
  bool all_gray = true;
  bool distinct = true;
  for (const th::Theme& theme : themes) {
    std::set<int> seen;
    for (m129::Category129 category : categories) {
      const th::Token token =
          m129::category_token129(category);
      if (!seen.insert(static_cast<int>(token)).second)
        distinct = false;
      const th::Color* color = theme.find(token);
      if (color == nullptr || !color->is_gray())
        all_gray = false;
    }
    const th::Token chrome[5] = {
        th::Token::PanelAlt, th::Token::Border,
        th::Token::BorderStrong, th::Token::Selection,
        th::Token::Accent};
    for (th::Token token : chrome) {
      const th::Color* color = theme.find(token);
      if (color == nullptr || !color->is_gray())
        all_gray = false;
    }
  }
  check(all_gray, "map tokens monochrome in all themes");
  check(distinct, "category tokens distinct");
  check(std::string(m129::category_name129(
            m129::Category129::Camera)) == "camera",
        "category name");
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
  for (const std::string& text : m129::drawn_zh_copy129()) {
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
        "every drawn outlinemap129 zh codepoint in merge");
  check(codepoints.merge_codepoints.size() ==
            kExpectedMerge129,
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
        "ui atlas full merge incl outlinemap copy");
  ui.begin_frame({}, 1280, 800, 1.0f, 1.0f / 60.0f);
  ImFont* font = ImGui::GetFont();
  bool glyphs = font != nullptr;
  for (const std::string& text : m129::drawn_zh_copy129()) {
    std::vector<std::uint32_t> cps;
    if (!i18n::decode_utf8(text, &cps).empty())
      glyphs = false;
    for (std::uint32_t cp : cps) {
      if (cp < 0x80) continue;
      if (font != nullptr &&
          font->FindGlyphNoFallback(
              static_cast<ImWchar>(cp)) == nullptr)
        glyphs = false;
    }
  }
  check(glyphs, "outlinemap129 zh glyphs resolve");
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
// the real map section + real outline rows (the
// EditorApp mount drives the same render129 and
// the same pick_locate transaction: select +
// camera target onto the entity).
struct Frame129 {
  Fixture129 fixture = make_fixture();
  m129::State129 state;
  std::set<ed::ObjectId> selection;
  ed::ObjectId primary = ed::kInvalidObjectId;
  wf::Vec3 camera_target{0.0f, 0.0f, 0.0f};
  m129::Probe129 probe;
  std::map<ed::ObjectId, std::pair<float, float>> row_at;
};

void render_frame129(Frame129& frame, UiContext& ui,
                     i18n::Language language,
                     const std::vector<wf::WindowEvent>& events,
                     int width, int height) {
  const th::Theme theme = th::dark_theme();
  const m129::Copy129 copy = m129::copy129(language);
  ui.begin_frame(events, static_cast<std::uint32_t>(width),
                 static_cast<std::uint32_t>(height), 1.0f,
                 1.0f / 60.0f);
  // Menu bar mirror.
  if (ImGui::BeginMainMenuBar()) {
    ImGui::TextUnformatted("File  Edit  View  Window");
    ImGui::EndMainMenuBar();
  }
  // Hierarchy window: map section + outline rows,
  // the EditorApp arrangement.
  ImGui::SetNextWindowPos(ImVec2(16.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(430.0f, 640.0f));
  if (ImGui::Begin("Hierarchy")) {
    ImGui::TextUnformatted("Create Object   Delete");
    ImGui::Separator();
    const m129::Snapshot129 snap = m129::collect129(
        frame.fixture.document, frame.selection,
        frame.primary);
    m129::ViewportBox129 viewport;
    (void)m129::make_viewport_box129(frame.camera_target,
                                     16.0f, 0.7853981f,
                                     1.6f, &viewport);
    m129::Host129 host;
    host.pick_locate = [&frame](ed::ObjectId id) {
      const m129::Snapshot129 current = m129::collect129(
          frame.fixture.document, frame.selection,
          frame.primary);
      const m129::Entity129* entity =
          m129::find_entity129(current, id);
      if (entity == nullptr)
        return std::string(
            "OutlineMap129:PickTargetGoneRefused");
      frame.selection.clear();
      frame.selection.insert(id);
      frame.primary = id;
      frame.camera_target = wf::Vec3{
          static_cast<float>(entity->world_x),
          static_cast<float>(entity->world_y),
          static_cast<float>(entity->world_z)};
      return std::string();
    };
    const std::string error = m129::render129(
        &frame.state, snap, viewport, theme, language, host,
        300.0f, &frame.probe);
    (void)error;
    ImGui::Separator();
    frame.row_at.clear();
    for (const m129::Entity129& entity : snap.entities) {
      std::string label;
      for (int i = 0; i < entity.depth; ++i) label += "  ";
      label += entity.name + "  (" +
               m129::category_label129(copy, entity.category) +
               ")";
      if (ImGui::Selectable(label.c_str(), entity.selected)) {
        frame.selection.clear();
        frame.selection.insert(entity.id);
        frame.primary = entity.id;
      }
      const ImVec2 row_min = ImGui::GetItemRectMin();
      const ImVec2 row_max = ImGui::GetItemRectMax();
      frame.row_at[entity.id] = {
          (row_min.x + row_max.x) * 0.5f,
          (row_min.y + row_max.y) * 0.5f};
    }
  }
  ImGui::End();
  // Viewport mirror with the camera target the
  // map click locates.
  ImGui::SetNextWindowPos(ImVec2(462.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(520.0f, 640.0f));
  if (ImGui::Begin("Viewport")) {
    ImGui::Text("camera target %.2f %.2f %.2f",
                static_cast<double>(frame.camera_target.x),
                static_cast<double>(frame.camera_target.y),
                static_cast<double>(frame.camera_target.z));
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(
        at, ImVec2(at.x + 488.0f, at.y + 520.0f),
        IM_COL32(28, 28, 28, 255));
    draw->AddRect(at, ImVec2(at.x + 488.0f, at.y + 520.0f),
                  IM_COL32(74, 74, 74, 255));
    draw->AddText(ImVec2(at.x + 12.0f, at.y + 12.0f),
                  IM_COL32(242, 242, 242, 255), copy.viewport);
  }
  ImGui::End();
  // Inspector mirror.
  ImGui::SetNextWindowPos(ImVec2(998.0f, 48.0f));
  ImGui::SetNextWindowSize(ImVec2(266.0f, 640.0f));
  if (ImGui::Begin("Inspector")) {
    const ed::SceneObject* object =
        frame.fixture.document.find(frame.primary);
    ImGui::TextUnformatted(
        object != nullptr ? object->name.c_str()
                          : "No object selected");
    ImGui::Text("%s: %zu", copy.selected,
                frame.selection.size());
  }
  ImGui::End();
  ImDrawData* draw = ui.end_frame();
  check(draw != nullptr && draw->TotalVtxCount > 0,
        "frame draw data");
}

wf::WindowEvent mouse_move(float x, float y) {
  wf::WindowEvent event;
  event.type = wf::WindowEventType::MouseMoved;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}
wf::WindowEvent mouse_button(bool pressed, float x, float y) {
  wf::WindowEvent event;
  event.type = pressed
                   ? wf::WindowEventType::MouseButtonPressed
                   : wf::WindowEventType::MouseButtonReleased;
  event.button = wf::MouseButton::Left;
  event.mouse_x = x;
  event.mouse_y = y;
  return event;
}

void click_at129(Frame129& frame, UiContext& ui,
                 i18n::Language language, float x, float y,
                 int width, int height) {
  render_frame129(frame, ui, language, {mouse_move(x, y)},
                  width, height);
  render_frame129(
      frame, ui, language,
      {mouse_move(x, y), mouse_button(true, x, y)}, width,
      height);
  render_frame129(
      frame, ui, language,
      {mouse_move(x, y), mouse_button(false, x, y)}, width,
      height);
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

  // EN: initial selection is the mesh child.
  Frame129 frame;
  frame.selection.insert(frame.fixture.mesh_child);
  frame.primary = frame.fixture.mesh_child;
  frame.camera_target = wf::Vec3{13.0f, 0.0f, -4.0f};
  render_frame129(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.drawn &&
            frame.probe.title == "Scene Outline Map" &&
            frame.probe.entities_drawn == 6 &&
            frame.probe.selected_drawn == 1 &&
            frame.probe.viewport_drawn,
        "en map drawn entities selected viewport");
  check(contains(frame.probe.footer, "6 entities") &&
            contains(frame.probe.footer, "mesh:2") &&
            contains(frame.probe.footer, "camera:1"),
        "en footer counts");
  const std::vector<std::uint8_t> en_image =
      capture("outlinemap129_en.png");
  check(count_non_clear(en_image, th::gray(18)) > 60000,
        "en whole window rasterized");
  std::printf("EVIDENCE en entities=%d selected=%d ppm=%.3f "
              "footer=%s\n",
              frame.probe.entities_drawn,
              frame.probe.selected_drawn,
              frame.probe.pixels_per_meter,
              frame.probe.footer.c_str());

  // Injected marker click on the camera entity:
  // selects it in the outline and locates the
  // viewport camera target onto it.
  const m129::Snapshot129 snap = m129::collect129(
      frame.fixture.document, frame.selection, frame.primary);
  const m129::Entity129* camera_entity =
      m129::find_entity129(snap, frame.fixture.camera);
  float marker_x = 0.0f;
  float marker_y = 0.0f;
  frame.state.view.world_to_map(camera_entity->world_x,
                                camera_entity->world_z,
                                &marker_x, &marker_y);
  click_at129(frame, ui, i18n::Language::En,
              frame.probe.canvas_x0 + marker_x,
              frame.probe.canvas_y0 + marker_y, width, height);
  check(frame.probe.clicked && frame.probe.click_found &&
            frame.probe.clicked_id == frame.fixture.camera,
        "injected marker click picks camera");
  check(frame.primary == frame.fixture.camera &&
            frame.selection.size() == 1 &&
            near(frame.camera_target.x, -14.0, 1e-4) &&
            near(frame.camera_target.z, 8.0, 1e-4),
        "click selects and locates camera target");
  render_frame129(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.probe.selected_drawn == 1,
        "map rings new primary after click");
  const std::vector<std::uint8_t> after_image =
      capture("outlinemap129_en_after.png");
  check(after_image != en_image,
        "after-click frame differs from initial");

  // Injected drag pans and never picks.
  const double center_before = frame.state.view.center_x;
  const std::uint64_t picks_before = frame.state.picks;
  const float drag_x = frame.probe.canvas_x0 + 60.0f;
  const float drag_y = frame.probe.canvas_y0 + 60.0f;
  render_frame129(frame, ui, i18n::Language::En,
                  {mouse_move(drag_x, drag_y)}, width, height);
  render_frame129(
      frame, ui, i18n::Language::En,
      {mouse_move(drag_x, drag_y),
       mouse_button(true, drag_x, drag_y)},
      width, height);
  render_frame129(frame, ui, i18n::Language::En,
                  {mouse_move(drag_x + 50.0f, drag_y + 20.0f)},
                  width, height);
  render_frame129(
      frame, ui, i18n::Language::En,
      {mouse_move(drag_x + 50.0f, drag_y + 20.0f),
       mouse_button(false, drag_x + 50.0f, drag_y + 20.0f)},
      width, height);
  check(frame.state.pans > 0 &&
            frame.state.view.center_x < center_before &&
            frame.state.picks == picks_before &&
            frame.primary == frame.fixture.camera,
        "injected drag pans without picking");

  // Injected wheel zooms around the cursor.
  const double ppm_before = frame.state.view.pixels_per_meter;
  wf::WindowEvent wheel;
  wheel.type = wf::WindowEventType::MouseWheel;
  wheel.mouse_x = frame.probe.canvas_x0 + 120.0f;
  wheel.mouse_y = frame.probe.canvas_y0 + 120.0f;
  wheel.wheel_delta = 1.0f;
  render_frame129(frame, ui, i18n::Language::En,
                  {mouse_move(wheel.mouse_x, wheel.mouse_y)},
                  width, height);
  render_frame129(frame, ui, i18n::Language::En, {wheel},
                  width, height);
  check(frame.state.zooms > 0 &&
            frame.state.view.pixels_per_meter > ppm_before,
        "injected wheel zooms in");

  // Injected outline-row click: selection moves
  // to the plain marker and the map reveals it
  // (primary tracked, ring drawn next frame).
  const std::pair<float, float> row =
      frame.row_at[frame.fixture.plain];
  click_at129(frame, ui, i18n::Language::En, row.first,
              row.second, width, height);
  check(frame.primary == frame.fixture.plain,
        "outline row click selects");
  render_frame129(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.state.last_primary == frame.fixture.plain &&
            frame.probe.selected_drawn == 1,
        "map follows outline selection");
  const m129::Entity129* plain_entity =
      m129::find_entity129(snap, frame.fixture.plain);
  float plain_px = 0.0f;
  float plain_py = 0.0f;
  frame.state.view.world_to_map(plain_entity->world_x,
                                plain_entity->world_z,
                                &plain_px, &plain_py);
  check(plain_px >= 0.0f &&
            plain_px <= frame.state.view.width_px &&
            plain_py >= 0.0f &&
            plain_py <= frame.state.view.height_px,
        "outline primary visible on map");

  // Fit button click refits after pan/zoom.
  const std::uint64_t fits_before = frame.state.fits;
  click_at129(frame, ui, i18n::Language::En,
              (frame.probe.fit_x0 + frame.probe.fit_x1) * 0.5f,
              (frame.probe.fit_y0 + frame.probe.fit_y1) * 0.5f,
              width, height);
  render_frame129(frame, ui, i18n::Language::En, {}, width,
                  height);
  check(frame.state.fits > fits_before,
        "fit button refits map");

  // ZH whole window, same fixture and section.
  Frame129 zh_frame;
  zh_frame.selection.insert(zh_frame.fixture.mesh_child);
  zh_frame.primary = zh_frame.fixture.mesh_child;
  zh_frame.camera_target = wf::Vec3{13.0f, 0.0f, -4.0f};
  render_frame129(zh_frame, ui, i18n::Language::ZhCn, {},
                  width, height);
  check(zh_frame.probe.drawn &&
            zh_frame.probe.entities_drawn == 6 &&
            zh_frame.probe.selected_drawn == 1 &&
            zh_frame.probe.viewport_drawn,
        "zh map drawn");
  const std::vector<std::uint8_t> zh_image =
      capture("outlinemap129_zh.png");
  check(count_non_clear(zh_image, th::gray(18)) > 60000,
        "zh whole window rasterized");
  std::printf("EVIDENCE zh entities=%d ppm=%.3f footer=%s\n",
              zh_frame.probe.entities_drawn,
              zh_frame.probe.pixels_per_meter,
              zh_frame.probe.footer.c_str());
  ui.shutdown();
}

}  // namespace

int main(int argc, char** argv) {
  const std::string dir =
      argc > 1 ? argv[1]
               : "docs/reports/m8-m11-advance129-20261227";
  test_flags_registration();
  test_snapshot();
  test_view();
  test_pick_viewport();
  test_theme_tokens();
  test_atlas();
  test_frames(dir);
  std::printf("editor129 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
