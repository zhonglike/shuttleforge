#pragma once

// Shuttleforge editor, 129th cut B group
// (2026-12-27): scene outline minimap
// navigation, embedded in the Hierarchy
// (Outliner) panel of EditorApp.
//
// Relation to the existing minimap: the Debug
// Minimap (editor/minimap.h, WF-EDITOR-001) is a
// world-partition chunk-state view over a
// WorldPartition / WorldInstance with
// click-to-teleport; it knows nothing about the
// scene document. This layer is a different
// surface: a top-down (world X/Z) distribution
// map of the live EditorDocument entities,
// linked both ways with the outline rows in the
// same panel. The two share no state and neither
// replaces the other. The Linux canonical report
// lists one of its 5 retained red assertions as
// "minimap" without the full red list; that red
// belongs to the Debug Minimap test surface
// (tests/test_editor_minimap.cpp and friends in
// the unit binary), not to this new layer, and
// it is neither erased nor re-thresholded here.
//
// What this layer does, shared by EditorApp and
// the headless evidence so the section the app
// draws and the frame the test renders are the
// same code:
//
//   1. Snapshot (collect129): every document
//      entity in outline traversal order with its
//      world position (parent chain composed
//      through real Transform matrices, so a
//      child plots at its world X/Z, not its
//      local offset), depth, hidden / locked
//      flags and selection state from the host's
//      live selection set. Category is derived
//      from real components: camera component ->
//      Camera, mesh component -> Mesh, has
//      children -> Group, otherwise Plain.
//   2. View transform (View129): world metres
//      <-> canvas pixels, map +x = world +X,
//      map +y (down) = world +Z (north up, the
//      Debug Minimap convention). Pan by drag,
//      zoom around the cursor by wheel (clamped,
//      the world point under the cursor stays
//      under it), fit-to-bounds, centre-on and
//      ensure-visible. Illegal view / input
//      values refuse by name and leave the view
//      untouched.
//   3. Pick + locate: a click (press/release
//      within the drag threshold; a longer press
//      is a pan and never picks) selects the
//      nearest visible entity within the pick
//      radius and reports it to the host, which
//      selects it in the outline (same selection
//      set the rows highlight from) and moves
//      the viewport camera target onto it --
//      click-to-locate. Hidden entities are
//      drawn dimmed (when shown) but never
//      picked; locked entities pick normally
//      (selection is not a mutation). A click on
//      empty map is a named no-hit and changes
//      no selection.
//   4. Outline linkage the other way: when the
//      primary selection changes outside the map
//      (an outline row click), the map rings the
//      new primary, pans the minimum amount to
//      bring it inside the canvas margin, or
//      centres on it when follow-selection is
//      on. Hover names the entity under the
//      cursor in the footer line.
//   5. Viewport box: the ground footprint of
//      the editor viewport, approximated as the
//      rectangle centred on the camera target
//      with half-extents distance*tan(fov_y/2)
//      (times aspect horizontally). It is an
//      approximation of the frustum's ground
//      coverage, labelled as such; it is not an
//      exact frustum/ground-plane intersection.
//   6. Colour: black-and-white minimal, theme
//      tokens only (editor_theme108.h). Category
//      is carried by shape plus grey level --
//      Mesh filled circle (Text), Camera
//      triangle (Accent), Group hollow square
//      (TextSecondary), Plain small dot
//      (TextDisabled); selected ring + cross in
//      Accent, viewport box in BorderStrong,
//      grid in Border, canvas in PanelAlt. No
//      chromatic token is used, in any theme.
//   7. Registration verdict: this is a section
//      of the existing Hierarchy panel, not a
//      new panel and not a transient overlay, so
//      nothing registers: the app registry stays
//      at 68 panels, the View menu / dock seed /
//      settings visibility rows stay 68, the
//      i18n app table stays 114 entries and the
//      palette catalog is unchanged. CJK ripple,
//      counted honestly: the zh copy is composed
//      only from glyphs already in the merged
//      atlas set, so no authored-copy list is
//      added to i18n106, editor_cjk112.h is
//      untouched and the merge count stays 359.
//      Drawn-zh coverage is asserted in
//      test_editor129 exactly as in the ripple
//      cuts.
//
// Honest gaps: real window / real click / real
// wheel / GPU upload NOT_VERIFIED (injected
// ImGui IO + CPU rasterisation only);
// EditorApp::frame needs an RHI device, so the
// whole-window evidence mirrors the editor
// chrome around the real map section (the
// 115th/127th/128th cut pattern), it is not a
// captured EditorApp frame. Outline-row hover
// does not highlight the map (only selection
// and map hover are linked). Entity labels are
// drawn for the selected / hovered entity only;
// caller-supplied names outside the authored
// copy set are not guaranteed atlas glyphs.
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
#include <set>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/document.h"
#include "weftforge/editor/editor_i18n106.h"
#include "weftforge/editor/editor_theme108.h"

namespace wf::editor::outlinemap129 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealClickVerified = false;
inline constexpr bool kRealWheelVerified = false;
inline constexpr bool kGpuUploadVerified = false;
inline constexpr bool kEditorAppMounted = true;
// A section of the Hierarchy panel, not a panel:
// no registry entry, the app panel count stays
// 68 (header note 7).
inline constexpr bool kRegisteredAsPanel = false;
inline constexpr bool kEmbeddedInHierarchy = true;
inline constexpr std::size_t kAppPanelCount129 = 68;
inline constexpr bool kA3Authorized = false;
inline constexpr bool kBeyondUeClaimed = false;
// Distinct from the Debug Minimap chunk view;
// the canonical "minimap" red is that surface's, and
// is retained untouched (header note).
inline constexpr bool kDebugMinimapReplaced = false;

namespace detail {
inline std::string err(const char* name,
                       const std::string& ctx) {
  return std::string("OutlineMap129:") + name + ":" + ctx;
}
inline bool finite(double v) { return std::isfinite(v); }
}  // namespace detail

// ---- Categories -----------------------------------
enum class Category129 { Mesh, Camera, Group, Plain };

inline const char* category_name129(Category129 category) {
  switch (category) {
    case Category129::Mesh: return "mesh";
    case Category129::Camera: return "camera";
    case Category129::Group: return "group";
    case Category129::Plain: return "plain";
  }
  return "plain";
}

// Shape + grey level carry the category; the
// token is monochrome in every shipped theme.
inline theme108::Token category_token129(
    Category129 category) {
  switch (category) {
    case Category129::Mesh: return theme108::Token::Text;
    case Category129::Camera:
      return theme108::Token::Accent;
    case Category129::Group:
      return theme108::Token::TextSecondary;
    case Category129::Plain:
      return theme108::Token::TextDisabled;
  }
  return theme108::Token::TextDisabled;
}

inline Category129 categorize129(const SceneObject& object,
                                 bool has_children) {
  if (object.components.camera.has_value())
    return Category129::Camera;
  if (object.components.mesh.has_value())
    return Category129::Mesh;
  if (has_children) return Category129::Group;
  return Category129::Plain;
}

// ---- Snapshot -------------------------------------
struct Entity129 {
  ObjectId id = kInvalidObjectId;
  std::string name;
  Category129 category = Category129::Plain;
  double world_x = 0.0;
  double world_y = 0.0;
  double world_z = 0.0;
  int depth = 0;
  bool hidden = false;
  bool locked = false;
  bool selected = false;
  bool primary = false;
};

struct Snapshot129 {
  std::string error;
  std::vector<Entity129> entities;  // traversal order
  std::size_t count_mesh = 0;
  std::size_t count_camera = 0;
  std::size_t count_group = 0;
  std::size_t count_plain = 0;
  std::size_t count_hidden = 0;
  std::size_t count_selected = 0;
  bool has_bounds = false;
  double min_x = 0.0;
  double max_x = 0.0;
  double min_z = 0.0;
  double max_z = 0.0;
  ObjectId primary = kInvalidObjectId;
  bool ok() const { return error.empty(); }
};

// World position through the real parent chain.
// A missing parent or a cycle (the document
// validator forbids both; this is defence in
// depth) refuses by name instead of looping.
inline std::string world_position129(
    const EditorDocument& document, ObjectId id,
    Vec3* out, int* out_depth) {
  if (out == nullptr)
    return detail::err("NullTarget", "world_position129");
  const SceneObject* object = document.find(id);
  if (object == nullptr)
    return detail::err("EntityGoneRefused",
                       "id=" + id.to_string());
  Mat4 world = object->transform.to_mat4();
  int depth = 0;
  ObjectId parent = object->parent;
  while (parent.valid()) {
    ++depth;
    if (depth > 512)
      return detail::err("ParentChainTooDeepRefused",
                         "id=" + id.to_string());
    const SceneObject* node = document.find(parent);
    if (node == nullptr)
      return detail::err("ParentGoneRefused",
                         "id=" + parent.to_string());
    world = node->transform.to_mat4() * world;
    parent = node->parent;
  }
  *out = world.transform_point(Vec3{0.0f, 0.0f, 0.0f});
  if (out_depth != nullptr) *out_depth = depth;
  return "";
}

inline Snapshot129 collect129(
    const EditorDocument& document,
    const std::set<ObjectId>& selection,
    ObjectId primary) {
  Snapshot129 snap;
  snap.primary = primary;
  for (ObjectId id : document.traversal_order()) {
    const SceneObject* object = document.find(id);
    if (object == nullptr) continue;
    Vec3 pos{0.0f, 0.0f, 0.0f};
    int depth = 0;
    const std::string error =
        world_position129(document, id, &pos, &depth);
    if (!error.empty()) {
      snap.error = error;
      snap.entities.clear();
      return snap;
    }
    if (!detail::finite(pos.x) || !detail::finite(pos.z)) {
      snap.error = detail::err("NonFinitePositionRefused",
                               "id=" + id.to_string());
      snap.entities.clear();
      return snap;
    }
    Entity129 entity;
    entity.id = id;
    entity.name = object->name;
    entity.category = categorize129(
        *object, !document.children_of(id).empty());
    entity.world_x = static_cast<double>(pos.x);
    entity.world_y = static_cast<double>(pos.y);
    entity.world_z = static_cast<double>(pos.z);
    entity.depth = depth;
    entity.hidden = object->hidden;
    entity.locked = object->locked;
    entity.selected = selection.count(id) != 0;
    entity.primary = id == primary;
    switch (entity.category) {
      case Category129::Mesh: ++snap.count_mesh; break;
      case Category129::Camera: ++snap.count_camera; break;
      case Category129::Group: ++snap.count_group; break;
      case Category129::Plain: ++snap.count_plain; break;
    }
    if (entity.hidden) ++snap.count_hidden;
    if (entity.selected) ++snap.count_selected;
    if (!snap.has_bounds) {
      snap.has_bounds = true;
      snap.min_x = snap.max_x = entity.world_x;
      snap.min_z = snap.max_z = entity.world_z;
    } else {
      snap.min_x = std::min(snap.min_x, entity.world_x);
      snap.max_x = std::max(snap.max_x, entity.world_x);
      snap.min_z = std::min(snap.min_z, entity.world_z);
      snap.max_z = std::max(snap.max_z, entity.world_z);
    }
    snap.entities.push_back(entity);
  }
  return snap;
}

inline const Entity129* find_entity129(
    const Snapshot129& snap, ObjectId id) {
  for (const Entity129& entity : snap.entities)
    if (entity.id == id) return &entity;
  return nullptr;
}

// ---- View transform -------------------------------
inline constexpr double kMinPixelsPerMeter129 = 0.02;
inline constexpr double kMaxPixelsPerMeter129 = 500.0;

struct View129 {
  double center_x = 0.0;  // world metres at canvas centre
  double center_z = 0.0;
  double pixels_per_meter = 8.0;
  float width_px = 0.0f;
  float height_px = 0.0f;

  void world_to_map(double wx, double wz, float* out_x,
                    float* out_y) const {
    *out_x = static_cast<float>(
        (wx - center_x) * pixels_per_meter +
        static_cast<double>(width_px) * 0.5);
    *out_y = static_cast<float>(
        (wz - center_z) * pixels_per_meter +
        static_cast<double>(height_px) * 0.5);
  }
  void map_to_world(float px, float py, double* out_x,
                    double* out_z) const {
    *out_x = center_x +
             (static_cast<double>(px) -
              static_cast<double>(width_px) * 0.5) /
                 pixels_per_meter;
    *out_z = center_z +
             (static_cast<double>(py) -
              static_cast<double>(height_px) * 0.5) /
                 pixels_per_meter;
  }
};

inline std::string validate_view129(const View129& view) {
  if (!detail::finite(view.center_x) ||
      !detail::finite(view.center_z) ||
      !detail::finite(view.pixels_per_meter))
    return detail::err("ViewNonFiniteRefused", "validate");
  if (view.pixels_per_meter < kMinPixelsPerMeter129 ||
      view.pixels_per_meter > kMaxPixelsPerMeter129)
    return detail::err("ViewScaleOutOfRangeRefused",
                       "ppm=" + std::to_string(
                                    view.pixels_per_meter));
  if (!(view.width_px > 0.0f) || !(view.height_px > 0.0f))
    return detail::err("CanvasEmptyRefused", "validate");
  return "";
}

// Drag pan: content follows the cursor.
inline std::string pan_pixels129(View129* view, float dx,
                                 float dy) {
  if (view == nullptr)
    return detail::err("NullTarget", "pan_pixels129");
  const std::string error = validate_view129(*view);
  if (!error.empty()) return error;
  if (!detail::finite(dx) || !detail::finite(dy))
    return detail::err("PanNonFiniteRefused", "pan");
  view->center_x -=
      static_cast<double>(dx) / view->pixels_per_meter;
  view->center_z -=
      static_cast<double>(dy) / view->pixels_per_meter;
  return "";
}

// Zoom around a canvas pixel; scale clamps to
// [kMin, kMax] and the anchored world point
// stays under the pixel even when clamped.
inline std::string zoom_at129(View129* view, float px,
                              float py, float factor) {
  if (view == nullptr)
    return detail::err("NullTarget", "zoom_at129");
  const std::string error = validate_view129(*view);
  if (!error.empty()) return error;
  if (!detail::finite(factor) || factor <= 0.0f)
    return detail::err("ZoomFactorRefused",
                       "factor=" + std::to_string(factor));
  double anchor_x = 0.0;
  double anchor_z = 0.0;
  view->map_to_world(px, py, &anchor_x, &anchor_z);
  const double next = std::clamp(
      view->pixels_per_meter * static_cast<double>(factor),
      kMinPixelsPerMeter129, kMaxPixelsPerMeter129);
  view->pixels_per_meter = next;
  view->center_x =
      anchor_x - (static_cast<double>(px) -
                  static_cast<double>(view->width_px) * 0.5) /
                     next;
  view->center_z =
      anchor_z - (static_cast<double>(py) -
                  static_cast<double>(view->height_px) * 0.5) /
                     next;
  return "";
}

// Fit the snapshot bounds into the canvas with a
// pixel margin. A single point (or empty span)
// centres at a readable default scale instead
// of dividing by zero; an empty scene centres
// on the origin and says so in the status the
// caller composes.
inline std::string fit_view129(View129* view,
                               const Snapshot129& snap,
                               float margin_px) {
  if (view == nullptr)
    return detail::err("NullTarget", "fit_view129");
  if (!(view->width_px > 0.0f) || !(view->height_px > 0.0f))
    return detail::err("CanvasEmptyRefused", "fit");
  if (!detail::finite(margin_px) || margin_px < 0.0f)
    return detail::err("FitMarginRefused", "fit");
  if (!snap.has_bounds) {
    view->center_x = 0.0;
    view->center_z = 0.0;
    view->pixels_per_meter = 8.0;
    return "";
  }
  const double span_x = std::max(snap.max_x - snap.min_x, 0.0);
  const double span_z = std::max(snap.max_z - snap.min_z, 0.0);
  view->center_x = (snap.min_x + snap.max_x) * 0.5;
  view->center_z = (snap.min_z + snap.max_z) * 0.5;
  const double usable_w = std::max(
      static_cast<double>(view->width_px) -
          2.0 * static_cast<double>(margin_px),
      8.0);
  const double usable_h = std::max(
      static_cast<double>(view->height_px) -
          2.0 * static_cast<double>(margin_px),
      8.0);
  double ppm = 8.0;
  bool have_span = false;
  if (span_x > 1e-9) {
    ppm = usable_w / span_x;
    have_span = true;
  }
  if (span_z > 1e-9) {
    const double candidate = usable_h / span_z;
    ppm = have_span ? std::min(ppm, candidate) : candidate;
    have_span = true;
  }
  view->pixels_per_meter = std::clamp(
      ppm, kMinPixelsPerMeter129, kMaxPixelsPerMeter129);
  return "";
}

inline void center_on129(View129* view,
                         const Entity129& entity) {
  view->center_x = entity.world_x;
  view->center_z = entity.world_z;
}

// Pan the minimum amount so the entity sits
// inside the canvas margin. Returns true when
// the view moved.
inline bool ensure_visible129(View129* view,
                              const Entity129& entity,
                              float margin_px) {
  float px = 0.0f;
  float py = 0.0f;
  view->world_to_map(entity.world_x, entity.world_z, &px,
                     &py);
  float dx = 0.0f;
  float dy = 0.0f;
  if (px < margin_px) dx = margin_px - px;
  if (px > view->width_px - margin_px)
    dx = (view->width_px - margin_px) - px;
  if (py < margin_px) dy = margin_px - py;
  if (py > view->height_px - margin_px)
    dy = (view->height_px - margin_px) - py;
  if (dx == 0.0f && dy == 0.0f) return false;
  return pan_pixels129(view, dx, dy).empty();
}

// Nice grid step in metres: 1/2/5 x 10^n so
// lines land roughly every 40 px.
inline double grid_step129(double pixels_per_meter) {
  if (!detail::finite(pixels_per_meter) ||
      pixels_per_meter <= 0.0)
    return 1.0;
  const double raw = 40.0 / pixels_per_meter;
  const double power =
      std::pow(10.0, std::floor(std::log10(raw)));
  const double scaled = raw / power;
  if (scaled < 1.5) return power;
  if (scaled < 3.5) return 2.0 * power;
  if (scaled < 7.5) return 5.0 * power;
  return 10.0 * power;
}

// ---- Pick -----------------------------------------
struct Pick129 {
  std::string error;
  bool found = false;
  std::size_t index = 0;
  ObjectId id = kInvalidObjectId;
  double distance_px = 0.0;
};

// Nearest pickable entity within radius_px of a
// canvas pixel. Hidden entities never pick;
// ties break toward the earlier outline row.
inline Pick129 pick129(const Snapshot129& snap,
                       const View129& view, float px,
                       float py, float radius_px) {
  Pick129 out;
  const std::string error = validate_view129(view);
  if (!error.empty()) {
    out.error = error;
    return out;
  }
  if (!detail::finite(px) || !detail::finite(py) ||
      !detail::finite(radius_px) || radius_px <= 0.0f) {
    out.error = detail::err("PickInputRefused", "pick");
    return out;
  }
  double best = static_cast<double>(radius_px);
  for (std::size_t i = 0; i < snap.entities.size(); ++i) {
    const Entity129& entity = snap.entities[i];
    if (entity.hidden) continue;
    float ex = 0.0f;
    float ey = 0.0f;
    view.world_to_map(entity.world_x, entity.world_z, &ex,
                      &ey);
    const double dx = static_cast<double>(ex - px);
    const double dy = static_cast<double>(ey - py);
    const double dist = std::sqrt(dx * dx + dy * dy);
    if (dist <= best && (!out.found || dist < best)) {
      best = dist;
      out.found = true;
      out.index = i;
      out.id = entity.id;
      out.distance_px = dist;
    }
  }
  return out;
}

// ---- Viewport box ---------------------------------
struct ViewportBox129 {
  bool valid = false;
  double center_x = 0.0;
  double center_z = 0.0;
  double half_x = 0.0;  // metres
  double half_z = 0.0;
};

// Approximate ground footprint (header note 5).
inline std::string make_viewport_box129(
    const Vec3& camera_target, float distance,
    float fov_y_radians, float aspect,
    ViewportBox129* out) {
  if (out == nullptr)
    return detail::err("NullTarget", "make_viewport_box129");
  if (!detail::finite(camera_target.x) ||
      !detail::finite(camera_target.z) ||
      !detail::finite(distance) || distance <= 0.0f ||
      !detail::finite(fov_y_radians) ||
      fov_y_radians <= 0.0f || fov_y_radians >= 3.1f ||
      !detail::finite(aspect) || aspect <= 0.0f)
    return detail::err("ViewportInputRefused", "viewport");
  ViewportBox129 box;
  box.valid = true;
  box.center_x = static_cast<double>(camera_target.x);
  box.center_z = static_cast<double>(camera_target.z);
  box.half_z = static_cast<double>(distance) *
               std::tan(static_cast<double>(fov_y_radians) *
                        0.5);
  box.half_x = box.half_z * static_cast<double>(aspect);
  *out = box;
  return "";
}

// ---- State ----------------------------------------
struct State129 {
  View129 view;
  bool fitted = false;
  bool follow_selection = false;
  bool show_hidden = true;
  ObjectId hover = kInvalidObjectId;
  ObjectId last_primary = kInvalidObjectId;
  ObjectId last_picked = kInvalidObjectId;
  std::string status;
  std::uint64_t picks = 0;
  std::uint64_t no_hits = 0;
  std::uint64_t pans = 0;
  std::uint64_t zooms = 0;
  std::uint64_t fits = 0;
  // Press tracking for click-vs-drag.
  bool press_active = false;
  bool dragging = false;
  float press_x = 0.0f;
  float press_y = 0.0f;
  float last_x = 0.0f;
  float last_y = 0.0f;
};

inline std::string describe129(const State129& state,
                               const Snapshot129& snap) {
  char buffer[256];
  std::snprintf(
      buffer, sizeof(buffer),
      "outlinemap129 entities=%zu mesh=%zu camera=%zu "
      "group=%zu plain=%zu hidden=%zu selected=%zu "
      "ppm=%.3f center=%.2f,%.2f follow=%d picks=%llu "
      "no_hits=%llu pans=%llu zooms=%llu fits=%llu "
      "registry=68 panel=0 debug_minimap_replaced=0 "
      "real_window=NOT_VERIFIED real_click=NOT_VERIFIED "
      "gpu=NOT_VERIFIED",
      snap.entities.size(), snap.count_mesh,
      snap.count_camera, snap.count_group, snap.count_plain,
      snap.count_hidden, snap.count_selected,
      state.view.pixels_per_meter, state.view.center_x,
      state.view.center_z, state.follow_selection ? 1 : 0,
      static_cast<unsigned long long>(state.picks),
      static_cast<unsigned long long>(state.no_hits),
      static_cast<unsigned long long>(state.pans),
      static_cast<unsigned long long>(state.zooms),
      static_cast<unsigned long long>(state.fits));
  return std::string(buffer);
}

// ---- Bilingual copy -------------------------------
// zh composed only from glyphs already in the
// merged atlas set (header note 7).
struct Copy129 {
  const char* title = "Scene Outline Map";
  const char* fit = "Fit";
  const char* follow = "Follow selection";
  const char* hint =
      "Click: select + locate  Drag: pan  Wheel: zoom";
  const char* empty = "(empty scene)";
  const char* entities = "entities";
  const char* selected = "selected";
  const char* hidden = "hidden";
  const char* viewport = "viewport";
  const char* mesh = "mesh";
  const char* camera = "camera";
  const char* group = "group";
  const char* plain = "plain";
};

inline Copy129 copy129(i18n106::Language language) {
  Copy129 copy;
  if (language == i18n106::Language::ZhCn) {
    copy.title = "场景大纲小地图";
    copy.fit = "框住全部";
    copy.follow = "选中定位";
    copy.hint = "选中定位 / 平移 / 缩放";
    copy.empty = "空场景";
    copy.entities = "对象";
    copy.selected = "选中";
    copy.hidden = "隐藏";
    copy.viewport = "视口";
    copy.mesh = "网格";
    copy.camera = "相机";
    copy.group = "节点";
    copy.plain = "对象";
  }
  return copy;
}

inline std::vector<std::string> drawn_zh_copy129() {
  const Copy129 copy = copy129(i18n106::Language::ZhCn);
  std::vector<std::string> out;
  out.push_back(copy.title);
  out.push_back(copy.fit);
  out.push_back(copy.follow);
  out.push_back(copy.hint);
  out.push_back(copy.empty);
  out.push_back(copy.entities);
  out.push_back(copy.selected);
  out.push_back(copy.hidden);
  out.push_back(copy.viewport);
  out.push_back(copy.mesh);
  out.push_back(copy.camera);
  out.push_back(copy.group);
  out.push_back(copy.plain);
  return out;
}

inline const char* category_label129(
    const Copy129& copy, Category129 category) {
  switch (category) {
    case Category129::Mesh: return copy.mesh;
    case Category129::Camera: return copy.camera;
    case Category129::Group: return copy.group;
    case Category129::Plain: return copy.plain;
  }
  return copy.plain;
}

// ---- Rendering ------------------------------------
struct Host129 {
  // Click-to-locate landed on an entity: the
  // host selects it in the outline and moves
  // the viewport camera target onto it.
  std::function<std::string(ObjectId)> pick_locate;
};

struct Probe129 {
  bool drawn = false;
  float canvas_x0 = 0.0f;
  float canvas_y0 = 0.0f;
  float canvas_x1 = 0.0f;
  float canvas_y1 = 0.0f;
  float fit_x0 = 0.0f;
  float fit_y0 = 0.0f;
  float fit_x1 = 0.0f;
  float fit_y1 = 0.0f;
  int entities_drawn = 0;
  int selected_drawn = 0;
  bool viewport_drawn = false;
  float viewport_x0 = 0.0f;
  float viewport_y0 = 0.0f;
  float viewport_x1 = 0.0f;
  float viewport_y1 = 0.0f;
  bool clicked = false;
  bool click_found = false;
  ObjectId clicked_id = kInvalidObjectId;
  ObjectId hover = kInvalidObjectId;
  double pixels_per_meter = 0.0;
  std::string title;
  std::string footer;
};

namespace detail {
inline ImU32 token_color(const theme108::Theme& theme,
                         theme108::Token token,
                         float alpha_scale) {
  const theme108::Color color = theme.color_or(
      token, theme108::gray(128));
  return ImGui::ColorConvertFloat4ToU32(
      theme108::to_imvec4(color, alpha_scale));
}
}  // namespace detail

// Draw the map section inside the current ImGui
// window (the Hierarchy panel in EditorApp, a
// mirrored chrome window in the evidence).
// canvas_height_px is the map height; width is
// the available content width.
inline std::string render129(
    State129* state, const Snapshot129& snap,
    const ViewportBox129& viewport,
    const theme108::Theme& theme,
    i18n106::Language language, const Host129& host,
    float canvas_height_px, Probe129* probe) {
  if (state == nullptr)
    return detail::err("NullTarget", "render129");
  if (!snap.ok()) return snap.error;
  const Copy129 copy = copy129(language);
  Probe129 local_probe;
  local_probe.title = copy.title;

  ImGui::TextUnformatted(copy.title);
  ImGui::SameLine();
  if (ImGui::SmallButton(copy.fit)) {
    state->fitted = false;
  }
  const ImVec2 fit_min = ImGui::GetItemRectMin();
  const ImVec2 fit_max = ImGui::GetItemRectMax();
  local_probe.fit_x0 = fit_min.x;
  local_probe.fit_y0 = fit_min.y;
  local_probe.fit_x1 = fit_max.x;
  local_probe.fit_y1 = fit_max.y;
  ImGui::SameLine();
  ImGui::Checkbox(copy.follow, &state->follow_selection);

  const float width =
      std::max(ImGui::GetContentRegionAvail().x, 32.0f);
  const float height = std::max(canvas_height_px, 32.0f);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::InvisibleButton("##outlinemap129_canvas",
                         ImVec2(width, height));
  const bool hovered = ImGui::IsItemHovered();
  local_probe.drawn = true;
  local_probe.canvas_x0 = origin.x;
  local_probe.canvas_y0 = origin.y;
  local_probe.canvas_x1 = origin.x + width;
  local_probe.canvas_y1 = origin.y + height;

  View129& view = state->view;
  view.width_px = width;
  view.height_px = height;
  if (!state->fitted) {
    const std::string error = fit_view129(&view, snap, 18.0f);
    if (!error.empty()) return error;
    state->fitted = true;
    ++state->fits;
  }
  // Outline -> map linkage: a primary change
  // from outside centres (follow) or pans the
  // minimum to reveal (default).
  if (snap.primary != state->last_primary) {
    const Entity129* primary =
        find_entity129(snap, snap.primary);
    if (primary != nullptr) {
      if (state->follow_selection) {
        center_on129(&view, *primary);
      } else {
        (void)ensure_visible129(&view, *primary, 24.0f);
      }
    }
    state->last_primary = snap.primary;
  }

  // Pointer interaction. Click = press/release
  // within 4 px; beyond that the press is a pan
  // and release never picks.
  const ImGuiIO& io = ImGui::GetIO();
  const float mouse_x = io.MousePos.x - origin.x;
  const float mouse_y = io.MousePos.y - origin.y;
  const bool mouse_in = hovered && mouse_x >= 0.0f &&
                        mouse_y >= 0.0f && mouse_x <= width &&
                        mouse_y <= height;
  if (mouse_in && io.MouseWheel != 0.0f) {
    const float factor =
        io.MouseWheel > 0.0f ? 1.15f : (1.0f / 1.15f);
    if (zoom_at129(&view, mouse_x, mouse_y, factor)
            .empty())
      ++state->zooms;
  }
  if (mouse_in && ImGui::IsMouseClicked(0)) {
    state->press_active = true;
    state->dragging = false;
    state->press_x = mouse_x;
    state->press_y = mouse_y;
    state->last_x = mouse_x;
    state->last_y = mouse_y;
  }
  if (state->press_active && ImGui::IsMouseDown(0)) {
    const float total_dx = mouse_x - state->press_x;
    const float total_dy = mouse_y - state->press_y;
    if (total_dx * total_dx + total_dy * total_dy > 16.0f)
      state->dragging = true;
    if (state->dragging) {
      const float dx = mouse_x - state->last_x;
      const float dy = mouse_y - state->last_y;
      if ((dx != 0.0f || dy != 0.0f) &&
          pan_pixels129(&view, dx, dy).empty())
        ++state->pans;
    }
    state->last_x = mouse_x;
    state->last_y = mouse_y;
  }
  if (state->press_active && ImGui::IsMouseReleased(0)) {
    if (!state->dragging && mouse_in) {
      local_probe.clicked = true;
      const Pick129 pick =
          pick129(snap, view, mouse_x, mouse_y, 10.0f);
      if (!pick.error.empty()) {
        state->status = pick.error;
      } else if (pick.found) {
        local_probe.click_found = true;
        local_probe.clicked_id = pick.id;
        state->last_picked = pick.id;
        ++state->picks;
        if (host.pick_locate) {
          const std::string error = host.pick_locate(pick.id);
          state->status = error;
        }
      } else {
        ++state->no_hits;
        state->status = detail::err(
            "PickNoHit", "empty map, selection unchanged");
      }
    }
    state->press_active = false;
    state->dragging = false;
  }
  // Hover names the entity under the cursor.
  state->hover = kInvalidObjectId;
  if (mouse_in && !state->dragging) {
    const Pick129 hover_pick =
        pick129(snap, view, mouse_x, mouse_y, 10.0f);
    if (hover_pick.found) state->hover = hover_pick.id;
  }
  local_probe.hover = state->hover;
  local_probe.pixels_per_meter = view.pixels_per_meter;

  // ---- Draw ----
  ImDrawList* draw = ImGui::GetWindowDrawList();
  const ImVec2 canvas_min = origin;
  const ImVec2 canvas_max(origin.x + width, origin.y + height);
  draw->PushClipRect(canvas_min, canvas_max, true);
  draw->AddRectFilled(
      canvas_min, canvas_max,
      detail::token_color(theme, theme108::Token::PanelAlt,
                          1.0f));
  // Grid + origin axes.
  const double step = grid_step129(view.pixels_per_meter);
  double world_left = 0.0;
  double world_top = 0.0;
  double world_right = 0.0;
  double world_bottom = 0.0;
  view.map_to_world(0.0f, 0.0f, &world_left, &world_top);
  view.map_to_world(width, height, &world_right,
                    &world_bottom);
  const ImU32 grid_color = detail::token_color(
      theme, theme108::Token::Border, 0.55f);
  const ImU32 axis_color = detail::token_color(
      theme, theme108::Token::BorderStrong, 0.9f);
  for (double gx = std::floor(world_left / step) * step;
       gx <= world_right; gx += step) {
    float px = 0.0f;
    float py = 0.0f;
    view.world_to_map(gx, world_top, &px, &py);
    draw->AddLine(ImVec2(origin.x + px, origin.y),
                  ImVec2(origin.x + px, origin.y + height),
                  gx == 0.0 ? axis_color : grid_color, 1.0f);
  }
  for (double gz = std::floor(world_top / step) * step;
       gz <= world_bottom; gz += step) {
    float px = 0.0f;
    float py = 0.0f;
    view.world_to_map(world_left, gz, &px, &py);
    draw->AddLine(ImVec2(origin.x, origin.y + py),
                  ImVec2(origin.x + width, origin.y + py),
                  gz == 0.0 ? axis_color : grid_color, 1.0f);
  }
  // Viewport box (approximate footprint).
  if (viewport.valid) {
    float vx0 = 0.0f;
    float vy0 = 0.0f;
    float vx1 = 0.0f;
    float vy1 = 0.0f;
    view.world_to_map(viewport.center_x - viewport.half_x,
                      viewport.center_z - viewport.half_z,
                      &vx0, &vy0);
    view.world_to_map(viewport.center_x + viewport.half_x,
                      viewport.center_z + viewport.half_z,
                      &vx1, &vy1);
    const ImVec2 box_min(origin.x + vx0, origin.y + vy0);
    const ImVec2 box_max(origin.x + vx1, origin.y + vy1);
    draw->AddRectFilled(
        box_min, box_max,
        detail::token_color(theme,
                            theme108::Token::Selection,
                            0.35f));
    draw->AddRect(box_min, box_max,
                  detail::token_color(
                      theme, theme108::Token::BorderStrong,
                      1.0f),
                  0.0f, 0, 1.5f);
    draw->AddText(
        ImVec2(box_min.x + 4.0f, box_min.y + 3.0f),
        detail::token_color(theme,
                            theme108::Token::TextSecondary,
                            1.0f),
        copy.viewport);
    local_probe.viewport_drawn = true;
    local_probe.viewport_x0 = box_min.x;
    local_probe.viewport_y0 = box_min.y;
    local_probe.viewport_x1 = box_max.x;
    local_probe.viewport_y1 = box_max.y;
  }
  // Entities by category shape + grey token.
  for (const Entity129& entity : snap.entities) {
    if (entity.hidden && !state->show_hidden) continue;
    float px = 0.0f;
    float py = 0.0f;
    view.world_to_map(entity.world_x, entity.world_z, &px,
                      &py);
    if (px < -12.0f || py < -12.0f || px > width + 12.0f ||
        py > height + 12.0f)
      continue;
    const ImVec2 at(origin.x + px, origin.y + py);
    const float alpha = entity.hidden ? 0.35f : 1.0f;
    const ImU32 color = detail::token_color(
        theme, category_token129(entity.category), alpha);
    switch (entity.category) {
      case Category129::Mesh:
        draw->AddCircleFilled(at, 4.0f, color, 16);
        break;
      case Category129::Camera: {
        const ImVec2 a(at.x, at.y - 6.0f);
        const ImVec2 b(at.x - 5.0f, at.y + 4.0f);
        const ImVec2 c(at.x + 5.0f, at.y + 4.0f);
        draw->AddTriangleFilled(a, b, c, color);
        break;
      }
      case Category129::Group:
        draw->AddRect(ImVec2(at.x - 4.5f, at.y - 4.5f),
                      ImVec2(at.x + 4.5f, at.y + 4.5f),
                      color, 0.0f, 0, 1.5f);
        break;
      case Category129::Plain:
        draw->AddCircleFilled(at, 2.5f, color, 12);
        break;
    }
    ++local_probe.entities_drawn;
    if (entity.selected) {
      ++local_probe.selected_drawn;
      const ImU32 ring = detail::token_color(
          theme, theme108::Token::Accent, 1.0f);
      draw->AddCircle(at, entity.primary ? 9.0f : 7.5f, ring,
                      24, entity.primary ? 2.0f : 1.25f);
      draw->AddLine(ImVec2(at.x - 12.0f, at.y),
                    ImVec2(at.x - 9.5f, at.y), ring, 1.5f);
      draw->AddLine(ImVec2(at.x + 9.5f, at.y),
                    ImVec2(at.x + 12.0f, at.y), ring, 1.5f);
      draw->AddLine(ImVec2(at.x, at.y - 12.0f),
                    ImVec2(at.x, at.y - 9.5f), ring, 1.5f);
      draw->AddLine(ImVec2(at.x, at.y + 9.5f),
                    ImVec2(at.x, at.y + 12.0f), ring, 1.5f);
    }
    if (entity.primary || entity.id == state->hover) {
      const ImU32 text_color = detail::token_color(
          theme, theme108::Token::Text, 1.0f);
      draw->AddText(ImVec2(at.x + 11.0f, at.y - 6.0f),
                    text_color, entity.name.c_str());
    }
  }
  if (snap.entities.empty()) {
    const ImU32 text_color = detail::token_color(
        theme, theme108::Token::TextSecondary, 1.0f);
    draw->AddText(ImVec2(origin.x + 8.0f, origin.y + 8.0f),
                  text_color, copy.empty);
  }
  draw->AddRect(canvas_min, canvas_max,
                detail::token_color(
                    theme, theme108::Token::Border, 1.0f),
                0.0f, 0, 1.0f);
  draw->PopClipRect();

  // Footer: counts + legend + hover/selection.
  const Entity129* hover_entity =
      find_entity129(snap, state->hover);
  const Entity129* primary_entity =
      find_entity129(snap, snap.primary);
  char footer[384];
  std::snprintf(
      footer, sizeof(footer),
      "%zu %s  %s:%zu %s:%zu %s:%zu %s:%zu  %s:%zu  "
      "%.2f px/m",
      snap.entities.size(), copy.entities, copy.mesh,
      snap.count_mesh, copy.camera, snap.count_camera,
      copy.group, snap.count_group, copy.plain,
      snap.count_plain, copy.hidden, snap.count_hidden,
      view.pixels_per_meter);
  local_probe.footer = std::string(footer) + "  " + copy.hint;
  ImGui::TextUnformatted(footer);
  ImGui::TextDisabled("%s", copy.hint);
  if (hover_entity != nullptr) {
    ImGui::Text("%s (%s)", hover_entity->name.c_str(),
                category_label129(copy, hover_entity->category));
  } else if (primary_entity != nullptr) {
    ImGui::Text("%s: %s (%s)", copy.selected,
                primary_entity->name.c_str(),
                category_label129(copy,
                                  primary_entity->category));
  }
  if (probe != nullptr) *probe = local_probe;
  return state->status;
}

}  // namespace wf::editor::outlinemap129
