#pragma once

// Shuttleforge editor step 33 (eighty-sixth cut B
// group, 2026-12-26): eleventh and final batch of
// real ImGui rendering for registry panels that were
// data-layer stubs after the eighty-fifth cut. The
// five panels are the whole remaining stub set
// (panels85::stub_panels85, registry sorted order),
// each drawn from its existing data layer, never
// from invented rows:
//
//   viewport_scene (Viewport scene wiring) --
//     viewport53 wiring + frame-descriptor contract:
//     the wiring starts unwired (no scene, no camera,
//     zero rect -- named in the window), frame
//     descriptors are submitted through the monotonic
//     FrameSequenceValidator (duplicate / regression /
//     gap refused by name, sequence untouched), and a
//     canvas preview shows the wired rect aspect only.
//     real_gpu_claimed=false, real_gpu_presented=
//     false, texture_sampled=false; presenting on a
//     real GPU is refused by name, real GPU
//     NOT_VERIFIED (software_vulkan_llvmpipe only).
//   viewport_camera (Viewport camera) -- camera55
//     orbit camera at its data-layer defaults plus
//     the gizmo mode/selection state: orbit/pan/zoom/
//     dolly/focus/frame through the data ops (clamps
//     reported, never silent), numeric edits are
//     transactional against validate_camera, gizmo
//     deltas apply only with a mode and a selection
//     (otherwise refused by name, transform
//     untouched), top-down orbit canvas preview.
//     real_mouse_captured=false, real_gpu_presented=
//     false; capturing real mouse input is refused by
//     name, real input and real GPU NOT_VERIFIED.
//   multi_viewport (Multi viewport layout) --
//     viewport58 layout starting with no slots (named
//     empty state): stock layout builders with split
//     ratio, slot rows, canvas preview of the slot
//     rects, focus/view-mode/camera binding (one
//     camera feeds at most one slot, duplicate
//     binding refused by name) and transactional rect
//     edits (overlap refused, layout untouched).
//     real_mouse_drag=false, real_gpu_presented=
//     false; splitter dragging with a real mouse and
//     real-GPU slot presentation are refused by name,
//     real window/mouse/GPU NOT_VERIFIED.
//   profiler (Profiler) -- profiler61 panel starting
//     empty (no samples, no budgets -- named empty
//     states): authored frame samples (user action
//     only, labelled authored, never captured),
//     category/frame budgets, per-category statistics
//     rows with share bars and the budget report.
//     captured=false, sampled_process=false; starting
//     a real profiler capture is refused by name,
//     real capture NOT_VERIFIED. Nothing here samples
//     a running process.
//   vcs (Version control) -- vcs61 panel starting
//     detached with no entries (named empty states):
//     branch/ahead/behind editing, working-tree entry
//     rows with transactional stage/unstage/resolve/
//     remove, authored entries, diff summary rows
//     with addition/deletion bars and the commit
//     readiness gate. git_executed=false,
//     committed=false, pushed=false; commit/push/pull
//     and refreshing from git are refused by name,
//     real git execution NOT_VERIFIED. Nothing here
//     runs git or reads the filesystem.
//
// All five were verified against the registry and
// the panels76..85 rendered sets before this batch:
// none was already implemented, so implemented
// panels are 60 + 5 = 65 of 65 and the remaining
// data-layer stubs are 0; stub_panels86 below is
// therefore always empty and the View menu carries
// no (stub) suffix on any panel. Window titles stay
// the window75 titles ("Title###panel_id") so the
// docking seed tab assignment still lands; the panel
// name above is the in-window heading. Documents
// start empty or at their data layer's own defaults
// and draw their named empty states; nothing is
// fabricated to fill a panel (Add/Author/Build
// buttons author rows with data-layer defaults on
// user action only). Caliber: kRealWindowVerified
// stays false -- the VM has no DISPLAY, real-window
// GUI rendering is NOT_VERIFIED, and real clicks are
// not verified either. What is verified headless
// (tests/test_editor86.cpp) is that each draw
// function submits real ImGui vertices/draw commands
// for real data-layer rows in a headless ImGui
// context, plus the 65-panel summary self-check
// (every registry panel is_rendered_any exactly
// once, stub_remaining=0, validate_rendered passes,
// no panel submitted twice). A3 stays unauthorized;
// no AiPolicy is widened. Header-only; the vendored
// ImGui is the docking branch (1.91.9b).

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_multi_viewport58.h"
#include "weftforge/editor/editor_panels85.h"
#include "weftforge/editor/editor_profiler61.h"
#include "weftforge/editor/editor_vcs61.h"
#include "weftforge/editor/editor_viewport_camera55.h"
#include "weftforge/editor/editor_viewport_scene53.h"

namespace wf::editor::panels86 {

namespace reg = registry73;
namespace win = window75;

inline constexpr bool kRealWindowVerified = false;
// A3 (AICL online channel) is not authorized and no
// AiPolicy is widened by rendering these panels;
// mirrors panels85's caliber flags.
inline constexpr bool kA3OnlineAuthorized =
    panels85::kA3OnlineAuthorized;
inline constexpr bool kAiPolicyWidened =
    panels85::kAiPolicyWidened;

// DrawResult / FrameStats are shared with panels76 so
// EditorApp handles every batch identically.
using DrawResult = panels76::DrawResult;
using FrameStats = panels76::FrameStats;
inline FrameStats collect_frame_stats() {
  return panels76::collect_frame_stats();
}

// ---- Rendered-panel registry -----------------------
struct RenderedPanel {
  const char* panel_id;
  const char* panel_name;
  const char* data_header;
};

// Registry sorted order (category, then cut, then
// id), matching panels85::stub_panels85.
inline constexpr RenderedPanel kRenderedPanels[] = {
    {"profiler", "Profiler", "editor_profiler61.h"},
    {"vcs", "Version control", "editor_vcs61.h"},
    {"viewport_scene", "Viewport scene wiring",
     "editor_viewport_scene53.h"},
    {"viewport_camera", "Viewport camera",
     "editor_viewport_camera55.h"},
    {"multi_viewport", "Multi viewport layout",
     "editor_multi_viewport58.h"}};

inline constexpr std::size_t kRenderedCount =
    sizeof(kRenderedPanels) / sizeof(kRenderedPanels[0]);

// Implemented total after this batch: panels85 total
// plus the five newly rendered stubs (none of the
// five was already implemented; validate_rendered
// checks that against every earlier batch). This
// closes the registry: 65 of 65, stubs 0.
inline constexpr std::size_t kImplementedTotal =
    panels85::kImplementedTotal + kRenderedCount;

inline const RenderedPanel* find_rendered(
    const std::string& panel_id) {
  for (const RenderedPanel& panel : kRenderedPanels)
    if (panel_id == panel.panel_id) return &panel;
  return nullptr;
}

inline bool is_rendered86(const std::string& panel_id) {
  return find_rendered(panel_id) != nullptr;
}

// True when the panel has a real window from any
// batch (window75, panels76..85 or this one). After
// this batch that is every registry panel.
inline bool is_rendered_any(const std::string& panel_id) {
  return panels85::is_rendered_any(panel_id) ||
         is_rendered86(panel_id);
}

// How many batches claim a real window for this
// panel (window75's five plus panels76..86). The
// summary self-check requires exactly 1 for every
// registry panel: rendered once, never submitted
// twice, never left a stub.
inline std::size_t rendered_claim_count(
    const std::string& panel_id) {
  std::size_t claims = 0;
  if (win::is_implemented(panel_id)) ++claims;
  if (panels76::is_rendered76(panel_id)) ++claims;
  if (panels77::is_rendered77(panel_id)) ++claims;
  if (panels78::is_rendered78(panel_id)) ++claims;
  if (panels79::is_rendered79(panel_id)) ++claims;
  if (panels80::is_rendered80(panel_id)) ++claims;
  if (panels81::is_rendered81(panel_id)) ++claims;
  if (panels82::is_rendered82(panel_id)) ++claims;
  if (panels83::is_rendered83(panel_id)) ++claims;
  if (panels84::is_rendered84(panel_id)) ++claims;
  if (panels85::is_rendered85(panel_id)) ++claims;
  if (is_rendered86(panel_id)) ++claims;
  return claims;
}

// "" when every rendered id exists in the registry
// and none collides with an earlier batch's window
// (which would double-submit a panel).
inline std::string validate_rendered(
    const reg::PanelRegistry& registry) {
  const std::string registry_error =
      reg::validate_registry(registry);
  if (!registry_error.empty()) return registry_error;
  const std::string prior_error =
      panels85::validate_rendered(registry);
  if (!prior_error.empty()) return prior_error;
  for (const RenderedPanel& panel : kRenderedPanels) {
    if (reg::find_panel(registry, panel.panel_id) == nullptr)
      return std::string("Panels86UnknownPanelRefused:id=") +
             panel.panel_id;
    if (panels85::is_rendered_any(panel.panel_id))
      return std::string("Panels86AlreadyImplemented:id=") +
             panel.panel_id;
  }
  return "";
}

// Data-layer stubs remaining after this batch:
// registry panels with no real window at all. Zero
// once the registry is fully rendered.
inline std::size_t stub_remaining_count(
    const reg::PanelRegistry& registry) {
  if (registry.panels.size() <= kImplementedTotal) return 0;
  return registry.panels.size() - kImplementedTotal;
}

// Visible panels EditorApp still submits as labelled
// data-layer stubs (panels85 stub set minus the five
// rendered here), in registry sorted order. Empty
// for every visibility after this batch.
inline std::vector<reg::PanelEntry> stub_panels86(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       panels85::stub_panels85(registry, visibility))
    if (!is_rendered86(entry.panel_id)) out.push_back(entry);
  return out;
}

// Visible panels drawn by this header as new windows,
// registry sorted order.
inline std::vector<reg::PanelEntry> rendered_visible(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  std::vector<reg::PanelEntry> out;
  for (const reg::PanelEntry& entry :
       reg::sorted_panels(registry))
    if (win::is_visible(visibility, entry.panel_id) &&
        is_rendered86(entry.panel_id))
      out.push_back(entry);
  return out;
}

inline std::string describe_panels86(
    const reg::PanelRegistry& registry,
    const win::PanelVisibility& visibility) {
  return "EditorPanels86 panels=" +
         std::to_string(registry.panels.size()) +
         " implemented=" + std::to_string(kImplementedTotal) +
         " rendered86=" + std::to_string(kRenderedCount) +
         " stubs_remaining=" +
         std::to_string(stub_remaining_count(registry)) +
         " stubs_shown=" +
         std::to_string(
             stub_panels86(registry, visibility).size()) +
         " rendered_shown=" +
         std::to_string(
             rendered_visible(registry, visibility).size()) +
         " window_open=false"
         " real_window=NOT_VERIFIED";
}

namespace detail {

inline bool slider_float(const char* label, float* value,
                         float lo, float hi,
                         const char* fmt) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderFloat(label, value, lo, hi, fmt);
}

inline bool slider_int(const char* label, int* value, int lo,
                       int hi) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::SliderInt(label, value, lo, hi);
}

inline void error_line(const std::string& error) {
  if (!error.empty())
    ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s",
                       error.c_str());
}

// Enum combo over a name table; returns true and
// writes *index when the user picks another entry.
inline bool combo_index(const char* label, int* index,
                        const char* const* names, int count) {
  ImGui::SetNextItemWidth(180.0f);
  return ImGui::Combo(label, index, names, count);
}

inline float clamp01(float value) {
  return std::clamp(value, 0.0f, 1.0f);
}

inline bool text_input(const char* label, char* buffer,
                       std::size_t capacity) {
  ImGui::SetNextItemWidth(220.0f);
  return ImGui::InputText(
      label, buffer, capacity,
      ImGuiInputTextFlags_EnterReturnsTrue);
}

inline void copy_to_buffer(char* buffer, std::size_t capacity,
                           const std::string& value) {
  std::snprintf(buffer, capacity, "%s", value.c_str());
}

inline void bar(float fraction, const char* overlay) {
  ImGui::ProgressBar(clamp01(fraction), ImVec2(180.0f, 0.0f),
                     overlay);
}

// Canvas preview box of the given pixel size; returns
// its top-left in screen space. The caller draws
// rects/lines into the window draw list inside it.
inline ImVec2 canvas_box(float width, float height) {
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  ImDrawList* draw = ImGui::GetWindowDrawList();
  draw->AddRectFilled(
      origin, ImVec2(origin.x + width, origin.y + height),
      IM_COL32(24, 26, 32, 255));
  draw->AddRect(origin,
                ImVec2(origin.x + width, origin.y + height),
                IM_COL32(120, 130, 145, 255));
  ImGui::Dummy(ImVec2(width, height));
  return origin;
}

}  // namespace detail

// ---- Viewport scene wiring (viewport_scene) --------
// The wiring starts unwired: no scene name, no
// camera, zero rect (the data layer's own defaults),
// so validation names the gap until the user wires a
// scene. Frame descriptors go through the monotonic
// validator; a refused frame never advances the
// sequence. The canvas preview shows the wired rect
// aspect only -- no texture is sampled here.
struct ViewportSceneState {
  viewport53::ViewportSceneWiring wiring;
  viewport53::FrameSequenceValidator sequence;
  viewport53::ViewportFrameDesc last_desc;
  bool has_desc = false;
  int play_index = 0;  // shell::PlayMode order
  char scene_input[128] = {};
  char texture_input[256] = "viewport/frame.png";
  std::string last_error;
};

struct ViewportSceneResult {
  DrawResult draw;  // rows = wiring + descriptor rows
  std::size_t wiring_rows = 0;
  std::size_t desc_rows = 0;
  bool wiring_valid = false;
  bool sequence_started = false;
  std::uint64_t accepted = 0;
  std::uint64_t last_frame = 0;
  std::uint64_t desc_hash = 0;
  bool real_gpu_claimed = false;    // never claimed
  bool real_gpu_presented = false;  // never presented
  bool texture_sampled = false;     // preview is aspect only
  std::string wiring_error;
  std::string backend_label;
};

inline shell::PlayMode viewport_play_mode(
    const ViewportSceneState& state) {
  switch (state.play_index) {
    case 1: return shell::PlayMode::PlayInEditor;
    case 2: return shell::PlayMode::Paused;
    case 3: return shell::PlayMode::Simulate;
    default: return shell::PlayMode::Edit;
  }
}

// Submit one descriptor through the sequence
// validator. Refusals (invalid descriptor, duplicate,
// regression, gap, real-GPU claim) are named and
// leave the sequence and last descriptor untouched.
inline std::string submit_frame_desc(
    ViewportSceneState* state,
    const viewport53::ViewportFrameDesc& desc) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_scene_submit";
  const std::string error = state->sequence.accept(desc);
  if (!error.empty()) return error;
  state->last_desc = desc;
  state->has_desc = true;
  return "";
}

// Build the next descriptor from the wiring (frame
// index = last accepted + 1, or 0 before the first)
// and submit it. An unwired scene refuses by name
// through descriptor validation.
inline std::string accept_next_frame(
    ViewportSceneState* state) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_scene_accept";
  const std::uint64_t next =
      state->sequence.started()
          ? state->sequence.last_frame() + 1
          : 0;
  return submit_frame_desc(
      state, viewport53::make_frame_desc(
                 state->wiring, next, state->texture_input,
                 viewport_play_mode(*state)));
}

// Presenting the frame on a real GPU is refused by
// name; only software Vulkan (llvmpipe) is exercised
// on this VM and even that frame is not sampled here.
inline std::string refuse_present_real_gpu(
    const ViewportSceneState& state) {
  return "ViewportRealGpuPresentRefused:scene=" +
         (state.wiring.scene_name.empty()
              ? std::string("none")
              : state.wiring.scene_name) +
         ":real_gpu_presented=false"
         ":texture_sampled=false"
         ":real_gpu=NOT_VERIFIED"
         ":software_vulkan_llvmpipe_only";
}

inline ViewportSceneResult draw_viewport_scene_wiring(
    const char* window_title, ViewportSceneState* state) {
  ViewportSceneResult result;
  if (state == nullptr) {
    result.draw.error = "Panels86NullRefused:viewport_scene";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Viewport scene wiring");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(descriptor contract only; real_gpu_claimed="
        "false, real_gpu_presented=false, "
        "texture_sampled=false, real GPU NOT_VERIFIED)");
    viewport53::ViewportSceneWiring& wiring = state->wiring;
    result.wiring_error = viewport53::validate_wiring(wiring);
    result.wiring_valid = result.wiring_error.empty();
    result.sequence_started = state->sequence.started();
    result.accepted = state->sequence.accepted_count();
    result.last_frame = state->sequence.last_frame();
    result.backend_label = viewport53::viewport_backend_label(
        viewport53::ViewportBackend::SoftwareVulkan);

    ImGui::Separator();
    ImGui::TextUnformatted("Scene wiring");
    if (wiring.scene_name.empty())
      ImGui::TextDisabled(
          "No scene wired yet (empty wiring; name a "
          "scene and give it a camera, nothing is "
          "invented)");
    if (detail::text_input("Scene name", state->scene_input,
                           sizeof(state->scene_input)))
      wiring.scene_name = state->scene_input;
    ImGui::SameLine();
    if (ImGui::SmallButton("Wire Scene"))
      wiring.scene_name = state->scene_input;
    int objects = static_cast<int>(
        std::min<std::uint64_t>(wiring.scene_object_count,
                                100000));
    if (detail::slider_int("Scene objects", &objects, 0,
                           100000))
      wiring.scene_object_count =
          static_cast<std::uint64_t>(objects);
    bool has_camera = wiring.has_camera;
    if (ImGui::Checkbox("Has camera", &has_camera))
      wiring.has_camera = has_camera;
    ImGui::SameLine();
    bool has_light = wiring.has_light;
    if (ImGui::Checkbox("Has light", &has_light))
      wiring.has_light = has_light;
    float rect_w = wiring.viewport_rect.w;
    if (detail::slider_float("Rect width", &rect_w, 0.0f,
                             3840.0f, "%.0f"))
      wiring.viewport_rect.w = rect_w;
    float rect_h = wiring.viewport_rect.h;
    if (detail::slider_float("Rect height", &rect_h, 0.0f,
                             2160.0f, "%.0f"))
      wiring.viewport_rect.h = rect_h;
    float dpi = wiring.dpi;
    if (detail::slider_float("DPI scale", &dpi, 0.25f, 4.0f,
                             "%.2f"))
      wiring.dpi = dpi;
    const char* play_modes[4] = {"Edit", "PlayInEditor",
                                 "Paused", "Simulate"};
    int play_index = state->play_index;
    if (detail::combo_index("Play mode", &play_index,
                            play_modes, 4))
      state->play_index = play_index;
    char wiring_label[512];
    std::snprintf(
        wiring_label, sizeof(wiring_label),
        "scene=%s objects=%llu camera=%s light=%s "
        "rect=%.0fx%.0f dpi=%.2f",
        wiring.scene_name.empty() ? "(none)"
                                  : wiring.scene_name.c_str(),
        static_cast<unsigned long long>(
            wiring.scene_object_count),
        wiring.has_camera ? "true" : "false",
        wiring.has_light ? "true" : "false",
        static_cast<double>(wiring.viewport_rect.w),
        static_cast<double>(wiring.viewport_rect.h),
        static_cast<double>(wiring.dpi));
    ImGui::Selectable(wiring_label, result.wiring_valid);
    ++result.wiring_rows;
    ++result.draw.rows_shown;
    detail::error_line(result.wiring_error);

    ImGui::Separator();
    ImGui::TextUnformatted("Rect preview (aspect only)");
    const float canvas_w = 360.0f;
    const float canvas_h = 200.0f;
    const ImVec2 origin = detail::canvas_box(canvas_w, canvas_h);
    if (wiring.viewport_rect.w > 0.0f &&
        wiring.viewport_rect.h > 0.0f) {
      const float scale =
          std::min((canvas_w - 16.0f) / wiring.viewport_rect.w,
                   (canvas_h - 16.0f) / wiring.viewport_rect.h);
      const float w = wiring.viewport_rect.w * scale;
      const float h = wiring.viewport_rect.h * scale;
      const ImVec2 lo(origin.x + (canvas_w - w) * 0.5f,
                      origin.y + (canvas_h - h) * 0.5f);
      ImDrawList* draw = ImGui::GetWindowDrawList();
      draw->AddRectFilled(
          lo, ImVec2(lo.x + w, lo.y + h),
          result.wiring_valid ? IM_COL32(38, 64, 52, 255)
                              : IM_COL32(64, 44, 38, 255));
      draw->AddRect(lo, ImVec2(lo.x + w, lo.y + h),
                    IM_COL32(170, 200, 185, 255));
      draw->AddLine(lo, ImVec2(lo.x + w, lo.y + h),
                    IM_COL32(120, 140, 130, 255));
      draw->AddLine(ImVec2(lo.x + w, lo.y),
                    ImVec2(lo.x, lo.y + h),
                    IM_COL32(120, 140, 130, 255));
    } else {
      ImGui::TextDisabled(
          "No rect yet (zero-size wiring draws no "
          "preview rect)");
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Frame sequence");
    detail::text_input("Texture path", state->texture_input,
                       sizeof(state->texture_input));
    if (ImGui::SmallButton("Accept Next Frame"))
      state->last_error = accept_next_frame(state);
    ImGui::SameLine();
    if (ImGui::SmallButton("Reset Sequence")) {
      state->sequence.reset();
      state->has_desc = false;
      state->last_error.clear();
    }
    ImGui::SameLine();
    ImGui::TextDisabled(
        "started=%s accepted=%llu last=%llu",
        state->sequence.started() ? "true" : "false",
        static_cast<unsigned long long>(
            state->sequence.accepted_count()),
        static_cast<unsigned long long>(
            state->sequence.last_frame()));
    result.sequence_started = state->sequence.started();
    result.accepted = state->sequence.accepted_count();
    result.last_frame = state->sequence.last_frame();
    if (!state->has_desc) {
      ImGui::TextDisabled(
          "No frame accepted yet (no descriptor is "
          "invented)");
    } else {
      const viewport53::ViewportFrameDesc& desc =
          state->last_desc;
      result.desc_hash = viewport53::frame_desc_hash(desc);
      result.real_gpu_claimed = desc.real_gpu_claimed;
      char rows[8][512];
      std::snprintf(rows[0], sizeof(rows[0]), "frame=%llu",
                    static_cast<unsigned long long>(
                        desc.frame_index));
      std::snprintf(rows[1], sizeof(rows[1]), "size=%ux%u",
                    desc.width, desc.height);
      std::snprintf(rows[2], sizeof(rows[2]), "backend=%s",
                    viewport53::viewport_backend_label(
                        desc.backend));
      std::snprintf(rows[3], sizeof(rows[3]), "scene=%s",
                    desc.scene_name.c_str());
      std::snprintf(rows[4], sizeof(rows[4]), "objects=%llu",
                    static_cast<unsigned long long>(
                        desc.scene_object_count));
      std::snprintf(rows[5], sizeof(rows[5]), "play=%s",
                    shell::play_mode_name(desc.play));
      std::snprintf(rows[6], sizeof(rows[6]), "texture=%s",
                    desc.texture_path.c_str());
      std::snprintf(rows[7], sizeof(rows[7]), "hash=%016llx",
                    static_cast<unsigned long long>(
                        result.desc_hash));
      for (const auto& row : rows) {
        ImGui::Selectable(row, false);
        ++result.desc_rows;
        ++result.draw.rows_shown;
      }
      ImGui::TextDisabled("%s",
                          viewport53::describe_frame(desc)
                              .c_str());
    }
    if (ImGui::SmallButton("Present On Real GPU"))
      state->last_error = refuse_present_real_gpu(*state);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in this layer)");
    detail::error_line(state->last_error);
  }
  ImGui::End();
  return result;
}

// ---- Viewport camera (viewport_camera) -------------
// The camera starts at the camera55 defaults (target
// origin, yaw/pitch 0, distance 10) and the gizmo at
// mode none with no selection, so a gizmo delta is
// refused by name until the user picks a mode and a
// selection. Numeric edits are transactional against
// validate_camera; orbit/pan/zoom go through the data
// ops and report clamping. The canvas is a top-down
// orbit diagram (target cross, eye point), not a
// rendered view.
struct ViewportCameraState {
  camera55::OrbitCamera camera;
  camera55::GizmoState gizmo;
  camera55::GizmoTransform transform;
  bool mask_x = true;
  bool mask_y = true;
  bool mask_z = true;
  float delta[3] = {0.0f, 0.0f, 0.0f};
  bool last_clamped = false;
  std::string last_error;
};

struct ViewportCameraResult {
  DrawResult draw;  // rows = camera + transform rows
  std::size_t camera_rows = 0;
  std::size_t transform_rows = 0;
  double yaw_deg = 0.0;
  double pitch_deg = 0.0;
  double distance = 0.0;
  camera55::DVec3 eye;
  bool clamped = false;
  std::uint64_t gizmo_mode_changes = 0;
  bool real_mouse_captured = false;  // never captured
  bool real_gpu_presented = false;   // never presented
  std::string gizmo_mode;
  std::string validate_error;
};

// Transactional numeric edit: the candidate camera
// must validate, otherwise the refusal is named and
// the live camera is untouched.
inline std::string apply_camera_edit(
    ViewportCameraState* state,
    const camera55::OrbitCamera& candidate) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_camera_edit";
  const std::string error = camera55::validate_camera(candidate);
  if (!error.empty()) return error;
  state->camera = candidate;
  state->last_clamped = false;
  return "";
}

// Orbit through the data op; clamping is recorded,
// refusals leave the camera untouched.
inline std::string camera_orbit(ViewportCameraState* state,
                                double dx_px, double dy_px) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_camera_orbit";
  const camera55::CameraOpResult op =
      camera55::orbit(state->camera, dx_px, dy_px);
  state->last_clamped = op.clamped;
  return op.error;
}

inline std::string camera_zoom(ViewportCameraState* state,
                               double steps) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_camera_zoom";
  const camera55::CameraOpResult op =
      camera55::zoom(state->camera, steps);
  state->last_clamped = op.clamped;
  return op.error;
}

// Apply the state's gizmo delta through the data
// layer. Mode none / no selection / empty axis mask
// are named refusals and the transform is untouched.
inline std::string gizmo_apply_delta(
    ViewportCameraState* state) {
  if (state == nullptr)
    return "Panels86NullRefused:viewport_camera_gizmo";
  camera55::GizmoAxisMask mask;
  mask.x = state->mask_x;
  mask.y = state->mask_y;
  mask.z = state->mask_z;
  const camera55::GizmoResult applied =
      camera55::apply_gizmo_delta(
          state->gizmo, state->transform,
          camera55::DVec3{state->delta[0], state->delta[1],
                          state->delta[2]},
          mask);
  state->last_clamped = applied.clamped;
  if (!applied.ok()) return applied.error;
  state->transform = applied.transform;
  return "";
}

// Capturing real mouse input for orbit/gizmo drags
// is refused by name in this layer.
inline std::string refuse_capture_real_mouse(
    const ViewportCameraState& state) {
  return "ViewportCameraRealMouseRefused:gizmo=" +
         std::string(camera55::gizmo_mode_name(
             state.gizmo.mode)) +
         ":real_mouse_captured=false"
         ":real_gpu_presented=false"
         ":real_window=NOT_VERIFIED"
         ":real_gpu=NOT_VERIFIED";
}

inline ViewportCameraResult draw_viewport_camera(
    const char* window_title, ViewportCameraState* state) {
  ViewportCameraResult result;
  if (state == nullptr) {
    result.draw.error = "Panels86NullRefused:viewport_camera";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Viewport camera");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(closed-form orbit model; real_mouse_captured="
        "false, real_gpu_presented=false, real input "
        "and real GPU NOT_VERIFIED)");
    camera55::OrbitCamera& camera = state->camera;
    result.validate_error = camera55::validate_camera(camera);

    ImGui::Separator();
    ImGui::TextUnformatted("Orbit camera");
    camera55::OrbitCamera edited = camera;
    bool changed = false;
    float yaw = static_cast<float>(edited.yaw_deg);
    if (detail::slider_float("Yaw deg", &yaw, -180.0f, 180.0f,
                             "%.1f")) {
      edited.yaw_deg = yaw;
      changed = true;
    }
    float pitch = static_cast<float>(edited.pitch_deg);
    if (detail::slider_float("Pitch deg", &pitch, -89.0f,
                             89.0f, "%.1f")) {
      edited.pitch_deg = pitch;
      changed = true;
    }
    float distance = static_cast<float>(
        std::min(camera.distance, 1000.0));
    if (detail::slider_float("Distance", &distance, 0.1f,
                             1000.0f, "%.2f")) {
      edited.distance = distance;
      changed = true;
    }
    float target[3] = {static_cast<float>(edited.target.x),
                       static_cast<float>(edited.target.y),
                       static_cast<float>(edited.target.z)};
    const char* axes[3] = {"Target X", "Target Y", "Target Z"};
    for (int i = 0; i < 3; ++i) {
      if (detail::slider_float(axes[i], &target[i], -100.0f,
                               100.0f, "%.2f")) {
        edited.target = camera55::DVec3{target[0], target[1],
                                        target[2]};
        changed = true;
      }
    }
    if (changed)
      state->last_error = apply_camera_edit(state, edited);
    if (ImGui::SmallButton("Orbit Left"))
      state->last_error = camera_orbit(state, -40.0, 0.0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Orbit Right"))
      state->last_error = camera_orbit(state, 40.0, 0.0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Orbit Up"))
      state->last_error = camera_orbit(state, 0.0, 40.0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Orbit Down"))
      state->last_error = camera_orbit(state, 0.0, -40.0);
    if (ImGui::SmallButton("Zoom In"))
      state->last_error = camera_zoom(state, 1.0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Zoom Out"))
      state->last_error = camera_zoom(state, -1.0);
    ImGui::SameLine();
    if (ImGui::SmallButton("Pan Left")) {
      const camera55::CameraOpResult op =
          camera55::pan(camera, -40.0, 0.0, 720.0);
      state->last_clamped = op.clamped;
      state->last_error = op.error;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Focus Origin")) {
      const camera55::CameraOpResult op =
          camera55::focus(camera, camera55::DVec3{});
      state->last_clamped = op.clamped;
      state->last_error = op.error;
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Frame Unit Sphere")) {
      const camera55::CameraOpResult op =
          camera55::frame_bounds(camera, camera55::DVec3{},
                                 1.0);
      state->last_clamped = op.clamped;
      state->last_error = op.error;
    }
    result.yaw_deg = camera.yaw_deg;
    result.pitch_deg = camera.pitch_deg;
    result.distance = camera.distance;
    result.eye = camera55::eye_position(camera);
    result.clamped = state->last_clamped;
    result.validate_error = camera55::validate_camera(camera);
    const camera55::DVec3 forward =
        camera55::forward_dir(camera);
    char rows[6][256];
    std::snprintf(rows[0], sizeof(rows[0]),
                  "target=(%.2f, %.2f, %.2f)", camera.target.x,
                  camera.target.y, camera.target.z);
    std::snprintf(rows[1], sizeof(rows[1]),
                  "eye=(%.2f, %.2f, %.2f)", result.eye.x,
                  result.eye.y, result.eye.z);
    std::snprintf(rows[2], sizeof(rows[2]),
                  "forward=(%.3f, %.3f, %.3f)", forward.x,
                  forward.y, forward.z);
    std::snprintf(rows[3], sizeof(rows[3]), "yaw=%.2f deg",
                  camera.yaw_deg);
    std::snprintf(rows[4], sizeof(rows[4]),
                  "pitch=%.2f deg (limit +-%.0f)",
                  camera.pitch_deg, camera.max_pitch_deg);
    std::snprintf(rows[5], sizeof(rows[5]),
                  "distance=%.3f (range %.1f..%.0f)%s",
                  camera.distance, camera.min_distance,
                  camera.max_distance,
                  state->last_clamped ? " clamped" : "");
    for (const auto& row : rows) {
      ImGui::Selectable(row, false);
      ++result.camera_rows;
      ++result.draw.rows_shown;
    }
    char overlay[96];
    std::snprintf(overlay, sizeof(overlay),
                  "distance log share");
    const double log_span =
        std::log10(camera.max_distance) -
        std::log10(camera.min_distance);
    detail::bar(
        log_span > 0.0
            ? static_cast<float>(
                  (std::log10(std::max(camera.distance,
                                       camera.min_distance)) -
                   std::log10(camera.min_distance)) /
                  log_span)
            : 0.0f,
        overlay);
    detail::error_line(result.validate_error);

    ImGui::Separator();
    ImGui::TextUnformatted("Orbit preview (top-down)");
    const float canvas_w = 360.0f;
    const float canvas_h = 200.0f;
    const ImVec2 origin = detail::canvas_box(canvas_w, canvas_h);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 centre(origin.x + canvas_w * 0.5f,
                        origin.y + canvas_h * 0.5f);
    const float radius = 80.0f;
    draw->AddCircle(centre, radius, IM_COL32(90, 100, 115, 255));
    draw->AddLine(ImVec2(centre.x - 8.0f, centre.y),
                  ImVec2(centre.x + 8.0f, centre.y),
                  IM_COL32(200, 205, 215, 255));
    draw->AddLine(ImVec2(centre.x, centre.y - 8.0f),
                  ImVec2(centre.x, centre.y + 8.0f),
                  IM_COL32(200, 205, 215, 255));
    const double yaw_rad = camera.yaw_deg * camera55::kPi / 180.0;
    const ImVec2 eye_point(
        centre.x + static_cast<float>(std::sin(yaw_rad)) * radius,
        centre.y + static_cast<float>(std::cos(yaw_rad)) * radius);
    draw->AddLine(centre, eye_point,
                  IM_COL32(140, 175, 220, 255));
    draw->AddCircleFilled(eye_point, 5.0f,
                          IM_COL32(140, 175, 220, 255));
    ImGui::TextDisabled(
        "target cross, eye on orbit circle (diagram "
        "only, no scene is rendered)");

    ImGui::Separator();
    ImGui::TextUnformatted("Gizmo");
    if (state->gizmo.mode == camera55::GizmoMode::None)
      ImGui::TextDisabled(
          "No gizmo mode yet (mode none; deltas are "
          "refused by name until a mode is picked)");
    if (!state->gizmo.has_selection)
      ImGui::TextDisabled(
          "No selection (deltas are refused by name "
          "until a selection exists)");
    const char* modes[4] = {"none", "translate", "rotate",
                            "scale"};
    int mode_index = static_cast<int>(state->gizmo.mode);
    if (detail::combo_index("Gizmo mode", &mode_index, modes,
                            4))
      state->last_error = camera55::set_gizmo_mode(
          state->gizmo,
          static_cast<camera55::GizmoMode>(mode_index));
    bool has_selection = state->gizmo.has_selection;
    if (ImGui::Checkbox("Has selection", &has_selection))
      state->last_error = camera55::set_gizmo_selection(
          state->gizmo, has_selection);
    ImGui::SameLine();
    ImGui::Checkbox("Axis X", &state->mask_x);
    ImGui::SameLine();
    ImGui::Checkbox("Axis Y", &state->mask_y);
    ImGui::SameLine();
    ImGui::Checkbox("Axis Z", &state->mask_z);
    const char* delta_axes[3] = {"Delta X", "Delta Y",
                                 "Delta Z"};
    for (int i = 0; i < 3; ++i)
      detail::slider_float(delta_axes[i], &state->delta[i],
                           -10.0f, 10.0f, "%.2f");
    if (ImGui::SmallButton("Apply Gizmo Delta"))
      state->last_error = gizmo_apply_delta(state);
    result.gizmo_mode =
        camera55::gizmo_mode_name(state->gizmo.mode);
    result.gizmo_mode_changes = state->gizmo.mode_changes;
    const camera55::GizmoTransform& transform =
        state->transform;
    char trows[3][256];
    std::snprintf(trows[0], sizeof(trows[0]),
                  "position=(%.3f, %.3f, %.3f)",
                  transform.position.x, transform.position.y,
                  transform.position.z);
    std::snprintf(trows[1], sizeof(trows[1]),
                  "rotation_deg=(%.2f, %.2f, %.2f)",
                  transform.rotation_deg.x,
                  transform.rotation_deg.y,
                  transform.rotation_deg.z);
    std::snprintf(trows[2], sizeof(trows[2]),
                  "scale=(%.4f, %.4f, %.4f)", transform.scale.x,
                  transform.scale.y, transform.scale.z);
    for (const auto& row : trows) {
      ImGui::Selectable(row, false);
      ++result.transform_rows;
      ++result.draw.rows_shown;
    }
    if (ImGui::SmallButton("Capture Real Mouse"))
      state->last_error = refuse_capture_real_mouse(*state);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in this layer)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled(
        "%s", camera55::describe_camera(camera, state->gizmo)
                  .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Multi viewport layout (multi_viewport) --------
// The layout starts with no slots (the data layer's
// own default before the first build/install), so the
// empty state is named until the user builds a stock
// layout. Slot edits go through the data layer:
// focus, view mode, camera binding (duplicate binding
// refused by name) and rect moves (overlap refused,
// layout untouched). The canvas previews slot rects
// only; no slot presents a real frame here.
struct MultiViewportState {
  int kind_index = 0;  // viewport58::LayoutKind order
  float ratio = 0.5f;
  std::string selected_slot;  // empty = none
  char camera_input[128] = {};
  std::string last_error;
};

struct MultiViewportResult {
  DrawResult draw;  // rows = slot rows
  std::size_t slot_rows = 0;
  std::size_t bound_cameras = 0;
  double covered_fraction = 0.0;
  std::uint64_t revision = 0;
  bool real_mouse_drag = false;     // never dragged
  bool real_gpu_presented = false;  // never presented
  std::string kind;
  std::string focused_id;
};

inline viewport58::LayoutKind multi_layout_kind(
    const MultiViewportState& state) {
  switch (state.kind_index) {
    case 1: return viewport58::LayoutKind::SplitVertical;
    case 2: return viewport58::LayoutKind::SplitHorizontal;
    case 3: return viewport58::LayoutKind::TripleLeft;
    case 4: return viewport58::LayoutKind::Quad;
    default: return viewport58::LayoutKind::Single;
  }
}

// Build the state's stock layout through the data
// layer; an out-of-range ratio is refused by name and
// the previous layout is untouched.
inline std::string build_multi_layout(
    MultiViewportState* state,
    viewport58::MultiViewportLayout* layout) {
  if (state == nullptr || layout == nullptr)
    return "Panels86NullRefused:multi_viewport_build";
  const std::string error = layout->build(
      multi_layout_kind(*state),
      static_cast<double>(state->ratio));
  if (error.empty()) state->selected_slot = layout->focused_id();
  return error;
}

// Splitter dragging with a real mouse is refused by
// name in this layer; ratios move by slider only.
inline std::string refuse_splitter_drag(
    const viewport58::MultiViewportLayout& layout) {
  return "MultiViewportSplitterDragRefused:kind=" +
         std::string(viewport58::layout_kind_name(
             layout.kind())) +
         ":slots=" + std::to_string(layout.slot_count()) +
         ":real_mouse_drag=false"
         ":real_mouse=NOT_VERIFIED";
}

// Presenting the slots on a real GPU is refused by
// name; the canvas is a rect preview only.
inline std::string refuse_present_slots_gpu(
    const viewport58::MultiViewportLayout& layout) {
  return "MultiViewportRealGpuPresentRefused:slots=" +
         std::to_string(layout.slot_count()) +
         ":real_gpu_presented=false"
         ":real_gpu=NOT_VERIFIED";
}

inline MultiViewportResult draw_multi_viewport(
    const char* window_title, MultiViewportState* state,
    viewport58::MultiViewportLayout* layout) {
  MultiViewportResult result;
  if (state == nullptr || layout == nullptr) {
    result.draw.error = "Panels86NullRefused:multi_viewport";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Multi viewport layout");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(slot rect model only; real_mouse_drag=false, "
        "real_gpu_presented=false, real window/mouse/"
        "GPU NOT_VERIFIED)");
    result.kind = viewport58::layout_kind_name(layout->kind());
    result.focused_id = layout->focused_id();
    result.covered_fraction = layout->covered_fraction();
    result.revision = layout->revision();

    ImGui::Separator();
    ImGui::TextUnformatted("Stock layout");
    const char* kinds[5] = {"single", "split_vertical",
                            "split_horizontal", "triple_left",
                            "quad"};
    int kind_index = state->kind_index;
    if (detail::combo_index("Layout kind", &kind_index, kinds,
                            5))
      state->kind_index = kind_index;
    float ratio = state->ratio;
    if (detail::slider_float("Split ratio", &ratio, 0.05f,
                             0.95f, "%.2f"))
      state->ratio = ratio;
    if (ImGui::SmallButton("Build Layout"))
      state->last_error = build_multi_layout(state, layout);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "kind=%s slots=%zu focused=%s revision=%llu",
        viewport58::layout_kind_name(layout->kind()),
        layout->slot_count(),
        layout->focused_id().empty()
            ? "(none)"
            : layout->focused_id().c_str(),
        static_cast<unsigned long long>(layout->revision()));
    if (ImGui::SmallButton("Focus Next Slot")) {
      if (layout->focus_next().empty())
        state->last_error =
            "MultiViewportNoSlots:focus_next refused, no "
            "layout built yet";
      else
        state->last_error.clear();
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Slots");
    if (layout->slots().empty())
      ImGui::TextDisabled(
          "No layout built yet (empty document; build "
          "a stock layout, no slot is invented)");
    for (const viewport58::ViewportSlot& slot :
         layout->slots()) {
      ImGui::PushID(slot.id.c_str());
      char label[512];
      std::snprintf(
          label, sizeof(label),
          "%s %s rect=(%.2f, %.2f, %.2f, %.2f) camera=%s%s",
          slot.id.c_str(),
          viewport58::view_mode_name(slot.mode), slot.rect.x,
          slot.rect.y, slot.rect.w, slot.rect.h,
          slot.camera_id.empty() ? "(unbound)"
                                 : slot.camera_id.c_str(),
          layout->focused_id() == slot.id ? " (focused)"
                                          : "");
      if (ImGui::Selectable(label,
                            state->selected_slot == slot.id))
        state->selected_slot = slot.id;
      ++result.slot_rows;
      ++result.draw.rows_shown;
      if (!slot.camera_id.empty()) ++result.bound_cameras;
      ImGui::SameLine();
      if (ImGui::SmallButton("Focus"))
        state->last_error = layout->set_focus(slot.id);
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Slot"))
        state->last_error = layout->remove_slot(slot.id);
      ImGui::PopID();
    }
    char overlay[96];
    std::snprintf(overlay, sizeof(overlay),
                  "covered %.0f%%",
                  layout->covered_fraction() * 100.0);
    detail::bar(static_cast<float>(layout->covered_fraction()),
                overlay);

    ImGui::Separator();
    ImGui::TextUnformatted("Layout preview (rects only)");
    const float canvas_w = 360.0f;
    const float canvas_h = 220.0f;
    const ImVec2 origin = detail::canvas_box(canvas_w, canvas_h);
    if (layout->slots().empty()) {
      ImGui::TextDisabled(
          "No slots to preview (build a layout first)");
    } else {
      ImDrawList* draw = ImGui::GetWindowDrawList();
      for (const viewport58::ViewportSlot& slot :
           layout->slots()) {
        const ImVec2 lo(
            origin.x + static_cast<float>(slot.rect.x) * canvas_w,
            origin.y +
                static_cast<float>(slot.rect.y) * canvas_h);
        const ImVec2 hi(
            lo.x + static_cast<float>(slot.rect.w) * canvas_w,
            lo.y + static_cast<float>(slot.rect.h) * canvas_h);
        const bool focused = layout->focused_id() == slot.id;
        draw->AddRectFilled(
            lo, hi,
            focused ? IM_COL32(44, 62, 84, 255)
                    : IM_COL32(34, 38, 46, 255));
        draw->AddRect(lo, hi,
                      focused ? IM_COL32(150, 190, 235, 255)
                              : IM_COL32(110, 118, 132, 255),
                      0.0f, 0, focused ? 2.0f : 1.0f);
        char text[160];
        std::snprintf(text, sizeof(text), "%s %s",
                      slot.id.c_str(),
                      viewport58::view_mode_name(slot.mode));
        draw->AddText(ImVec2(lo.x + 6.0f, lo.y + 4.0f),
                      IM_COL32(205, 212, 222, 255), text);
      }
    }

    const viewport58::ViewportSlot* selected =
        layout->find(state->selected_slot);
    if (selected != nullptr) {
      ImGui::Separator();
      ImGui::Text("Selected slot %s", selected->id.c_str());
      const char* modes[4] = {"perspective", "top", "front",
                              "side"};
      int mode_index = static_cast<int>(selected->mode);
      if (detail::combo_index("View mode", &mode_index, modes,
                              4))
        state->last_error = layout->set_view_mode(
            selected->id,
            static_cast<viewport58::ViewMode>(mode_index));
      detail::text_input("Camera id", state->camera_input,
                         sizeof(state->camera_input));
      if (ImGui::SmallButton("Bind Camera"))
        state->last_error = layout->bind_camera(
            selected->id, state->camera_input);
      ImGui::SameLine();
      if (ImGui::SmallButton("Unbind Camera"))
        state->last_error =
            layout->unbind_camera(selected->id);
      viewport58::SlotRect rect = selected->rect;
      bool rect_changed = false;
      float rx = static_cast<float>(rect.x);
      if (detail::slider_float("Rect X", &rx, 0.0f, 0.9f,
                               "%.2f")) {
        rect.x = rx;
        rect_changed = true;
      }
      float ry = static_cast<float>(rect.y);
      if (detail::slider_float("Rect Y", &ry, 0.0f, 0.9f,
                               "%.2f")) {
        rect.y = ry;
        rect_changed = true;
      }
      float rw = static_cast<float>(rect.w);
      if (detail::slider_float("Rect W", &rw, 0.1f, 1.0f,
                               "%.2f")) {
        rect.w = rw;
        rect_changed = true;
      }
      float rh = static_cast<float>(rect.h);
      if (detail::slider_float("Rect H", &rh, 0.1f, 1.0f,
                               "%.2f")) {
        rect.h = rh;
        rect_changed = true;
      }
      if (rect_changed)
        state->last_error = layout->set_rect(selected->id, rect);
    }
    result.kind = viewport58::layout_kind_name(layout->kind());
    result.focused_id = layout->focused_id();
    result.covered_fraction = layout->covered_fraction();
    result.revision = layout->revision();
    if (ImGui::SmallButton("Drag Splitter With Real Mouse"))
      state->last_error = refuse_splitter_drag(*layout);
    ImGui::SameLine();
    if (ImGui::SmallButton("Present Slots On Real GPU"))
      state->last_error = refuse_present_slots_gpu(*layout);
    ImGui::SameLine();
    ImGui::TextDisabled("(both refused by name)");
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        viewport58::describe_layout(*layout)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Profiler (profiler) ---------------------------
// The document starts empty: no samples and no
// budgets, so statistics draw their named empty
// states. Samples are authored on user action only
// and labelled authored -- nothing here samples a
// running process, and starting a real capture is
// refused by name.
struct ProfilerState {
  float frame_ms = 16.7f;
  float cpu_ms = 0.0f;
  float gpu_ms = 0.0f;
  float render_ms = 0.0f;
  int budget_category_index = 0;  // profiler61::Category order
  float budget_ms = 8.0f;
  float frame_budget_ms = 16.7f;
  std::string last_error;
};

struct ProfilerResult {
  DrawResult draw;  // rows = samples + stats + budgets
  std::size_t sample_rows = 0;
  std::size_t category_rows = 0;
  std::size_t budget_rows = 0;
  std::size_t over_budget_categories = 0;
  std::size_t frames_over_frame_budget = 0;
  double avg_frame_ms = 0.0;
  double p95_frame_ms = 0.0;
  bool captured = false;         // never captured
  bool sampled_process = false;  // nothing is sampled
  std::string validate_error;
};

// Author one frame sample from the state's sliders on
// user action only. The index continues the stored
// sequence; category slices that exceed the frame
// time are refused by name and the panel is untouched.
inline std::string author_frame_sample(
    ProfilerState* state, profiler61::ProfilerPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels86NullRefused:profiler_sample";
  profiler61::FrameSample sample;
  sample.index =
      panel->samples.empty() ? 0 : panel->samples.back().index + 1;
  sample.frame_ms = state->frame_ms;
  const struct {
    profiler61::Category category;
    float ms;
  } slices[3] = {{profiler61::Category::Cpu, state->cpu_ms},
                 {profiler61::Category::Gpu, state->gpu_ms},
                 {profiler61::Category::Render,
                  state->render_ms}};
  for (const auto& slice : slices)
    if (slice.ms > 0.0f)
      sample.categories.push_back(
          profiler61::CategorySample{slice.category, slice.ms});
  return profiler61::add_sample(panel, sample);
}

// Starting a real profiler capture is refused by
// name; samples here are authored or imported data.
inline std::string refuse_start_capture(
    const profiler61::ProfilerPanel& panel) {
  return "ProfilerCaptureRefused:samples=" +
         std::to_string(panel.samples.size()) +
         ":captured=false:sampled_process=false"
         ":real_capture=NOT_VERIFIED";
}

inline ProfilerResult draw_profiler(
    const char* window_title, ProfilerState* state,
    profiler61::ProfilerPanel* panel) {
  ProfilerResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels86NullRefused:profiler";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Profiler");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(authored/imported data only; captured=false, "
        "sampled_process=false, real capture "
        "NOT_VERIFIED)");
    result.validate_error = profiler61::validate_panel(*panel);
    const profiler61::FrameStats frames =
        profiler61::frame_stats(*panel);
    const std::vector<profiler61::CategoryStats> stats =
        profiler61::category_stats(*panel);
    const profiler61::BudgetReport report =
        profiler61::budget_report(*panel);
    result.avg_frame_ms = frames.avg_ms;
    result.p95_frame_ms = frames.p95_ms;
    result.over_budget_categories =
        report.over_budget_categories.size();
    result.frames_over_frame_budget =
        report.frames_over_frame_budget;

    ImGui::Separator();
    ImGui::TextUnformatted("Frame samples (authored)");
    if (panel->samples.empty())
      ImGui::TextDisabled(
          "No frame samples yet (empty document; no "
          "capture is invented, author a sample below)");
    const double bar_scale =
        panel->frame_budget_ms > 0.0
            ? panel->frame_budget_ms
            : std::max(frames.max_ms, 1.0);
    for (const profiler61::FrameSample& sample :
         panel->samples) {
      ImGui::PushID(static_cast<int>(sample.index));
      char label[512];
      int written = std::snprintf(
          label, sizeof(label), "frame %llu %.3f ms",
          static_cast<unsigned long long>(sample.index),
          sample.frame_ms);
      for (const profiler61::CategorySample& entry :
           sample.categories) {
        if (written < 0 ||
            static_cast<std::size_t>(written) >= sizeof(label))
          break;
        written += std::snprintf(
            label + written, sizeof(label) - written, " %s=%.3f",
            profiler61::category_name(entry.category),
            entry.ms);
      }
      ImGui::Selectable(
          label,
          panel->frame_budget_ms > 0.0 &&
              sample.frame_ms > panel->frame_budget_ms);
      ++result.sample_rows;
      ++result.draw.rows_shown;
      char overlay[96];
      std::snprintf(overlay, sizeof(overlay), "frame %llu",
                    static_cast<unsigned long long>(
                        sample.index));
      detail::bar(static_cast<float>(sample.frame_ms /
                                     bar_scale),
                  overlay);
      ImGui::PopID();
    }
    float frame_ms = state->frame_ms;
    if (detail::slider_float("Frame ms", &frame_ms, 0.0f,
                             100.0f, "%.2f"))
      state->frame_ms = frame_ms;
    float cpu_ms = state->cpu_ms;
    if (detail::slider_float("CPU ms", &cpu_ms, 0.0f, 100.0f,
                             "%.2f"))
      state->cpu_ms = cpu_ms;
    float gpu_ms = state->gpu_ms;
    if (detail::slider_float("GPU ms", &gpu_ms, 0.0f, 100.0f,
                             "%.2f"))
      state->gpu_ms = gpu_ms;
    float render_ms = state->render_ms;
    if (detail::slider_float("Render ms", &render_ms, 0.0f,
                             100.0f, "%.2f"))
      state->render_ms = render_ms;
    if (ImGui::SmallButton("Add Authored Sample"))
      state->last_error = author_frame_sample(state, panel);
    ImGui::SameLine();
    if (ImGui::SmallButton("Clear Samples"))
      profiler61::clear_samples(panel);
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(authored data, never a capture)");

    ImGui::Separator();
    ImGui::TextUnformatted("Frame statistics");
    if (frames.frames == 0) {
      ImGui::TextDisabled(
          "No statistics yet (no samples to aggregate)");
    } else {
      ImGui::TextDisabled(
          "frames=%zu min=%.3f avg=%.3f p50=%.3f "
          "p95=%.3f p99=%.3f max=%.3f worst=%llu",
          frames.frames, frames.min_ms, frames.avg_ms,
          frames.p50_ms, frames.p95_ms, frames.p99_ms,
          frames.max_ms,
          static_cast<unsigned long long>(
              frames.worst_frame_index));
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Category statistics");
    if (stats.empty())
      ImGui::TextDisabled(
          "No category rows yet (no category present "
          "in any sample)");
    for (const profiler61::CategoryStats& row : stats) {
      char label[512];
      std::snprintf(
          label, sizeof(label),
          "%s frames=%zu min=%.3f avg=%.3f p95=%.3f "
          "max=%.3f share=%.1f%% budget=%s%s",
          profiler61::category_name(row.category),
          row.frames_present, row.min_ms, row.avg_ms,
          row.p95_ms, row.max_ms, row.mean_share * 100.0,
          row.budget_ms < 0.0
              ? "unset"
              : std::to_string(row.budget_ms).c_str(),
          row.over_budget ? " OVER BUDGET" : "");
      ImGui::Selectable(label, row.over_budget);
      ++result.category_rows;
      ++result.draw.rows_shown;
      char overlay[96];
      std::snprintf(overlay, sizeof(overlay), "%s share",
                    profiler61::category_name(row.category));
      detail::bar(static_cast<float>(row.mean_share), overlay);
    }

    ImGui::Separator();
    ImGui::TextUnformatted("Budgets");
    if (panel->budgets.empty() && panel->frame_budget_ms == 0.0)
      ImGui::TextDisabled(
          "No budgets yet (frame budget unset, no "
          "category budget is invented)");
    for (const profiler61::CategoryBudget& budget :
         panel->budgets) {
      ImGui::PushID(profiler61::category_name(budget.category));
      char label[256];
      std::snprintf(label, sizeof(label), "%s budget=%.3f ms",
                    profiler61::category_name(budget.category),
                    budget.budget_ms);
      ImGui::Selectable(label, false);
      ++result.budget_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Budget"))
        state->last_error =
            profiler61::remove_budget(panel, budget.category);
      ImGui::PopID();
    }
    if (panel->frame_budget_ms > 0.0)
      ImGui::TextDisabled("frame budget=%.3f ms over=%zu",
                          panel->frame_budget_ms,
                          report.frames_over_frame_budget);
    const char* categories[9] = {"cpu",    "gpu",  "render",
                                 "physics", "audio", "script",
                                 "ui",     "io",   "other"};
    int category_index = state->budget_category_index;
    if (detail::combo_index("Budget category", &category_index,
                            categories, 9))
      state->budget_category_index = category_index;
    float budget_ms = state->budget_ms;
    if (detail::slider_float("Category budget ms", &budget_ms,
                             0.1f, 100.0f, "%.2f"))
      state->budget_ms = budget_ms;
    if (ImGui::SmallButton("Set Category Budget"))
      state->last_error = profiler61::set_budget(
          panel,
          profiler61::CategoryBudget{
              static_cast<profiler61::Category>(
                  state->budget_category_index),
              state->budget_ms});
    float frame_budget = state->frame_budget_ms;
    if (detail::slider_float("Frame budget ms", &frame_budget,
                             0.0f, 100.0f, "%.2f"))
      state->frame_budget_ms = frame_budget;
    if (ImGui::SmallButton("Set Frame Budget"))
      state->last_error = profiler61::set_frame_budget(
          panel, state->frame_budget_ms);
    if (report.any_overrun())
      ImGui::TextColored(
          ImVec4(1.0f, 0.8f, 0.4f, 1.0f),
          "overruns: categories=%zu frames_over=%zu",
          report.over_budget_categories.size(),
          report.frames_over_frame_budget);
    if (ImGui::SmallButton("Start Real Capture"))
      state->last_error = refuse_start_capture(*panel);
    ImGui::SameLine();
    ImGui::TextDisabled("(refused by name in this layer)");
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        profiler61::describe_panel(*panel)
                            .c_str());
  }
  ImGui::End();
  return result;
}

// ---- Version control (vcs) -------------------------
// The document starts detached (empty branch) with no
// entries, so both empty states are named until the
// user authors data. Entries are authored on user
// action only and every mutation is transactional
// through vcs61 (staging an untracked entry, an
// invalid path, a duplicate -- all refused by name,
// document untouched). Nothing here runs git, touches
// a repository or reads the filesystem.
struct VcsState {
  std::string selected_path;  // empty = none
  char branch_input[128] = {};
  int ahead = 0;
  int behind = 0;
  char path_input[256] = {};
  char old_path_input[256] = {};
  int status_index = 1;    // vcs61::FileStatus order
  int conflict_index = 0;  // vcs61::ConflictKind order
  int additions = 0;
  int deletions = 0;
  bool staged = false;
  std::string last_error;
};

struct VcsResult {
  DrawResult draw;  // rows = entries + summary rows
  std::size_t entry_rows = 0;
  std::size_t summary_rows = 0;
  std::size_t staged = 0;
  std::size_t dirty = 0;
  std::size_t conflicted = 0;
  bool clean = true;
  bool detached = true;
  bool git_executed = false;  // git never runs here
  bool committed = false;     // nothing is committed
  bool pushed = false;        // nothing is pushed
  std::string validate_error;
  std::string commit_error;
};

// Author one working-tree entry from the state's
// fields on user action only; validation refusals
// leave the document untouched.
inline std::string author_vcs_entry(VcsState* state,
                                    vcs61::VcsPanel* panel) {
  if (state == nullptr || panel == nullptr)
    return "Panels86NullRefused:vcs_entry";
  vcs61::VcsEntry entry;
  entry.path = state->path_input;
  entry.status =
      static_cast<vcs61::FileStatus>(state->status_index);
  entry.staged = state->staged;
  entry.additions = static_cast<std::uint32_t>(state->additions);
  entry.deletions = static_cast<std::uint32_t>(state->deletions);
  entry.old_path = state->old_path_input;
  entry.conflict =
      static_cast<vcs61::ConflictKind>(state->conflict_index);
  const std::string error = vcs61::add_entry(panel, entry);
  if (error.empty()) state->selected_path = entry.path;
  return error;
}

// Running git (commit / push / pull / refresh) is
// refused by name; this layer only models status data
// the caller feeds in.
inline std::string refuse_git_action(
    const vcs61::VcsPanel& panel, const char* action) {
  return std::string("VcsGitExecutionRefused:action=") + action +
         ":branch=" +
         (panel.detached() ? std::string("detached")
                           : panel.branch) +
         ":git_executed=false:committed=false:pushed=false"
         ":real_git=NOT_VERIFIED";
}

inline VcsResult draw_version_control(
    const char* window_title, VcsState* state,
    vcs61::VcsPanel* panel) {
  VcsResult result;
  if (state == nullptr || panel == nullptr) {
    result.draw.error = "Panels86NullRefused:vcs";
    return result;
  }
  bool open = true;
  const bool visible = ImGui::Begin(
      window_title, &open, ImGuiWindowFlags_NoCollapse);
  result.draw.open = open;
  result.draw.visible = visible;
  if (visible) {
    ImGui::TextUnformatted("Version control");
    ImGui::SameLine();
    ImGui::TextDisabled(
        "(status model only; git_executed=false, "
        "committed=false, pushed=false, real git "
        "NOT_VERIFIED)");
    result.validate_error = vcs61::validate_panel(*panel);
    result.commit_error = vcs61::commit_readiness(*panel);
    const vcs61::DiffSummary summary =
        vcs61::diff_summary(*panel);
    result.staged = summary.staged;
    result.dirty = summary.dirty;
    result.conflicted = summary.conflicted_paths.size();
    result.clean = summary.clean();
    result.detached = panel->detached();

    ImGui::Separator();
    ImGui::TextUnformatted("Branch");
    if (panel->detached())
      ImGui::TextDisabled(
          "Detached HEAD (no branch yet; set a branch "
          "below, none is invented)");
    else
      ImGui::TextDisabled("branch=%s ahead=%u behind=%u",
                          panel->branch.c_str(), panel->ahead,
                          panel->behind);
    detail::text_input("Branch name", state->branch_input,
                       sizeof(state->branch_input));
    int ahead = state->ahead;
    if (detail::slider_int("Ahead", &ahead, 0, 1000))
      state->ahead = ahead;
    int behind = state->behind;
    if (detail::slider_int("Behind", &behind, 0, 1000))
      state->behind = behind;
    if (ImGui::SmallButton("Set Branch"))
      state->last_error = vcs61::set_branch(
          panel, state->branch_input,
          static_cast<std::uint32_t>(state->ahead),
          static_cast<std::uint32_t>(state->behind));
    ImGui::SameLine();
    ImGui::TextDisabled("(empty name = detached HEAD)");

    ImGui::Separator();
    ImGui::TextUnformatted("Working tree entries");
    if (panel->entries.empty())
      ImGui::TextDisabled(
          "No entries yet (empty document; no status "
          "is read from a repository)");
    for (const vcs61::VcsEntry& entry : panel->entries) {
      ImGui::PushID(entry.path.c_str());
      char label[768];
      std::snprintf(
          label, sizeof(label), "%s %s%s +%u -%u%s%s",
          entry.path.c_str(),
          vcs61::file_status_name(entry.status),
          entry.staged ? " staged" : "", entry.additions,
          entry.deletions,
          entry.old_path.empty()
              ? ""
              : (" from " + entry.old_path).c_str(),
          entry.conflict == vcs61::ConflictKind::None
              ? ""
              : (" conflict=" +
                 std::string(vcs61::conflict_kind_name(
                     entry.conflict)))
                    .c_str());
      if (ImGui::Selectable(label,
                            state->selected_path == entry.path))
        state->selected_path = entry.path;
      ++result.entry_rows;
      ++result.draw.rows_shown;
      ImGui::SameLine();
      if (ImGui::SmallButton(entry.staged ? "Unstage"
                                          : "Stage"))
        state->last_error =
            vcs61::set_staged(panel, entry.path, !entry.staged);
      if (entry.status == vcs61::FileStatus::Conflicted) {
        ImGui::SameLine();
        if (ImGui::SmallButton("Mark Resolved"))
          state->last_error =
              vcs61::mark_resolved(panel, entry.path);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove Entry"))
        state->last_error =
            vcs61::remove_entry(panel, entry.path);
      ImGui::PopID();
    }
    detail::text_input("Path", state->path_input,
                       sizeof(state->path_input));
    const char* statuses[10] = {
        "unmodified", "modified",  "added",    "deleted",
        "renamed",    "copied",    "untracked", "ignored",
        "conflicted", "type-changed"};
    int status_index = state->status_index;
    if (detail::combo_index("Status", &status_index, statuses,
                            10))
      state->status_index = status_index;
    const char* conflicts[8] = {
        "none",        "both-modified", "both-added",
        "both-deleted", "deleted-by-us", "deleted-by-them",
        "added-by-us", "added-by-them"};
    int conflict_index = state->conflict_index;
    if (detail::combo_index("Conflict", &conflict_index,
                            conflicts, 8))
      state->conflict_index = conflict_index;
    detail::text_input("Old path", state->old_path_input,
                       sizeof(state->old_path_input));
    int additions = state->additions;
    if (detail::slider_int("Additions", &additions, 0, 10000))
      state->additions = additions;
    int deletions = state->deletions;
    if (detail::slider_int("Deletions", &deletions, 0, 10000))
      state->deletions = deletions;
    ImGui::Checkbox("Staged", &state->staged);
    ImGui::SameLine();
    if (ImGui::SmallButton("Add Entry"))
      state->last_error = author_vcs_entry(state, panel);

    ImGui::Separator();
    ImGui::TextUnformatted("Diff summary");
    for (std::size_t i = 0; i < vcs61::kFileStatusCount; ++i) {
      const vcs61::FileStatus status =
          static_cast<vcs61::FileStatus>(i);
      if (summary.count(status) == 0) continue;
      char label[256];
      std::snprintf(label, sizeof(label), "%s=%zu",
                    vcs61::file_status_name(status),
                    summary.count(status));
      ImGui::Selectable(label, false);
      ++result.summary_rows;
      ++result.draw.rows_shown;
    }
    if (summary.total_entries == 0)
      ImGui::TextDisabled(
          "Clean tree by emptiness (dirty=0, staged=0; "
          "no entry rows above)");
    const std::uint64_t line_total =
        summary.additions + summary.deletions;
    char overlay[96];
    std::snprintf(overlay, sizeof(overlay), "additions %llu",
                  static_cast<unsigned long long>(
                      summary.additions));
    detail::bar(line_total == 0
                    ? 0.0f
                    : static_cast<float>(summary.additions) /
                          static_cast<float>(line_total),
                overlay);
    std::snprintf(overlay, sizeof(overlay), "deletions %llu",
                  static_cast<unsigned long long>(
                      summary.deletions));
    detail::bar(line_total == 0
                    ? 0.0f
                    : static_cast<float>(summary.deletions) /
                          static_cast<float>(line_total),
                overlay);
    ImGui::TextDisabled(
        "dirty=%zu staged=%zu staged_lines=+%llu -%llu "
        "clean=%s",
        summary.dirty, summary.staged,
        static_cast<unsigned long long>(
            summary.staged_additions),
        static_cast<unsigned long long>(
            summary.staged_deletions),
        summary.clean() ? "true" : "false");
    for (const std::string& path : summary.conflicted_paths) {
      ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f),
                         "conflicted %s", path.c_str());
      ++result.summary_rows;
      ++result.draw.rows_shown;
    }
    ImGui::Separator();
    ImGui::TextUnformatted("Commit readiness (gate only)");
    if (result.commit_error.empty())
      ImGui::TextDisabled(
          "ready (gate passes; committing still runs "
          "no git here)");
    else
      detail::error_line(result.commit_error);
    if (ImGui::SmallButton("Commit"))
      state->last_error = refuse_git_action(*panel, "commit");
    ImGui::SameLine();
    if (ImGui::SmallButton("Push"))
      state->last_error = refuse_git_action(*panel, "push");
    ImGui::SameLine();
    if (ImGui::SmallButton("Pull"))
      state->last_error = refuse_git_action(*panel, "pull");
    ImGui::SameLine();
    if (ImGui::SmallButton("Refresh From Git"))
      state->last_error = refuse_git_action(*panel, "refresh");
    ImGui::SameLine();
    ImGui::TextDisabled("(all refused by name)");
    detail::error_line(result.validate_error);
    detail::error_line(state->last_error);
    ImGui::TextDisabled("%s",
                        vcs61::describe_panel(*panel).c_str());
  }
  ImGui::End();
  return result;
}

}  // namespace wf::editor::panels86
