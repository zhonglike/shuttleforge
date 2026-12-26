// Eighty-sixth cut B group: editor step 33 eleventh
// and final batch of real ImGui panel rendering
// (editor_panels86) -- Viewport scene wiring,
// Viewport camera, Multi viewport layout, Profiler
// and Version control (the whole remaining stub set)
// drawn from their data layers (viewport53, camera55,
// viewport58, profiler61, vcs61) in a headless ImGui
// context: each panel submits real vertices/draw
// commands for real rows, edits through the data APIs
// change what is drawn, refusals are named and leave
// documents untouched, empty documents draw their
// named empty states, and the stub count drops from
// 5 to 0 (implemented 60 -> 65 of 65; none of the
// five was already implemented, checked against every
// earlier batch). The 65-panel summary self-check
// asserts every registry panel is_rendered_any with
// exactly one rendered claim (no panel submitted
// twice), stub_remaining=0, stub_panels86 empty under
// full visibility, and validate_rendered passing.
// Honest caliber kept: viewport real_gpu_claimed=
// false real_gpu_presented=false texture_sampled=
// false, camera real_mouse_captured=false
// real_gpu_presented=false, multi real_mouse_drag=
// false real_gpu_presented=false, profiler captured=
// false sampled_process=false, vcs git_executed=
// false committed=false pushed=false. A3 stays
// unauthorized and no AiPolicy is widened.
// Shown-vs-visible assertion via window75. Own main,
// single TU. The VM has no DISPLAY: real-window GUI
// rendering and real clicks NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party/imgui
//   -O0 -Wall -Wextra -Wpedantic tests/test_editor86.cpp
//   third_party/imgui/imgui.cpp
//   third_party/imgui/imgui_draw.cpp
//   third_party/imgui/imgui_tables.cpp
//   third_party/imgui/imgui_widgets.cpp
//   src/editor/id.cpp -o ~/.cache/wf86/t86editor
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "imgui.h"
#include "weftforge/editor/editor_panels86.h"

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

namespace reg = wf::editor::registry73;
namespace win = wf::editor::window75;
namespace p76 = wf::editor::panels76;
namespace p77 = wf::editor::panels77;
namespace p78 = wf::editor::panels78;
namespace p79 = wf::editor::panels79;
namespace p80 = wf::editor::panels80;
namespace p81 = wf::editor::panels81;
namespace p82 = wf::editor::panels82;
namespace p83 = wf::editor::panels83;
namespace p84 = wf::editor::panels84;
namespace p85 = wf::editor::panels85;
namespace p86 = wf::editor::panels86;
namespace viewport53 = wf::editor::viewport53;
namespace camera55 = wf::editor::camera55;
namespace viewport58 = wf::editor::viewport58;
namespace profiler61 = wf::editor::profiler61;
namespace vcs61 = wf::editor::vcs61;

template <typename Draw>
p86::FrameStats frame(Draw&& draw) {
  ImGuiIO& io = ImGui::GetIO();
  io.DeltaTime = 1.0f / 60.0f;
  ImGui::NewFrame();
  ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f),
                          ImGuiCond_Always);
  ImGui::SetNextWindowSize(ImVec2(760.0f, 640.0f),
                           ImGuiCond_Always);
  draw();
  ImGui::Render();
  return p86::collect_frame_stats();
}

std::string title_of(const reg::PanelRegistry& registry,
                     const char* panel_id) {
  const reg::PanelEntry* entry =
      reg::find_panel(registry, panel_id);
  return entry ? win::window_title(*entry) : "";
}

void test_registry_counts_and_summary() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  check(!p86::kRealWindowVerified,
        "panels86 caliber flag false");
  check(!p86::kA3OnlineAuthorized && !p86::kAiPolicyWidened,
        "A3 unauthorized, AiPolicy not widened");
  check(p86::kRenderedCount == 5,
        "five newly rendered stub panels");
  check(p76::kImplementedTotal == 10 &&
            p77::kImplementedTotal == 15 &&
            p78::kImplementedTotal == 20 &&
            p79::kImplementedTotal == 25 &&
            p80::kImplementedTotal == 30 &&
            p81::kImplementedTotal == 34 &&
            p82::kImplementedTotal == 40 &&
            p83::kImplementedTotal == 46 &&
            p84::kImplementedTotal == 53 &&
            p85::kImplementedTotal == 60,
        "earlier batch totals unchanged");
  check(p86::kImplementedTotal == 65,
        "implemented total 60+5=65");
  check(registry.panels.size() == 65, "registry 65 panels");
  check(p86::validate_rendered(registry).empty(),
        "rendered ids exist, no earlier-batch collision");
  check(p86::stub_remaining_count(registry) == 0,
        "stub remaining 65-65=0");
  check(p85::stub_remaining_count(registry) == 5,
        "panels85 stub count still 5 on its own caliber");
  const char* expected_ids[5] = {"profiler", "vcs",
                                 "viewport_scene",
                                 "viewport_camera",
                                 "multi_viewport"};
  const char* expected_names[5] = {
      "Profiler", "Version control",
      "Viewport scene wiring", "Viewport camera",
      "Multi viewport layout"};
  for (int i = 0; i < 5; ++i) {
    check(std::strcmp(p86::kRenderedPanels[i].panel_id,
                      expected_ids[i]) == 0,
          "rendered panel id matches registry batch");
    check(std::strcmp(p86::kRenderedPanels[i].panel_name,
                      expected_names[i]) == 0,
          "panel name");
    check(p86::is_rendered86(expected_ids[i]),
          "rendered id recognised");
    check(!p85::is_rendered_any(expected_ids[i]),
          "rendered id was a stub before this batch");
    const reg::PanelEntry* entry =
        reg::find_panel(registry, expected_ids[i]);
    check(entry != nullptr &&
              std::strcmp(entry->header_file.c_str(),
                          p86::kRenderedPanels[i]
                              .data_header) == 0,
          "data header matches registry entry");
    check(entry != nullptr &&
              entry->title == expected_names[i],
          "panel name is the registry title");
    check(contains(title_of(registry, expected_ids[i]),
                   (std::string("###") + expected_ids[i])
                       .c_str()),
          "window title keeps dock-seed panel id");
  }
  // The five are the whole remaining stub set in
  // registry sorted order.
  win::PanelVisibility all_visible;
  for (const reg::PanelEntry& entry : registry.panels)
    all_visible.visible_ids.push_back(entry.panel_id);
  std::sort(all_visible.visible_ids.begin(),
            all_visible.visible_ids.end());
  const std::vector<reg::PanelEntry> stubs85 =
      p85::stub_panels85(registry, all_visible);
  check(stubs85.size() == 5, "5 stubs before this batch");
  for (int i = 0; i < 5; ++i)
    check(stubs85[static_cast<std::size_t>(i)].panel_id ==
              expected_ids[i],
          "batch is the remaining stubs in sorted order");
  check(p86::stub_panels86(registry, all_visible).empty(),
        "no stubs remain with everything visible");

  // ---- 65-panel summary self-check -----------------
  // Every registry panel renders for real exactly
  // once: window75 five + panels76..86 batches claim
  // each id once, the batch counts sum to 65, and no
  // panel would be submitted twice or left a stub.
  std::size_t rendered_any = 0;
  std::size_t exactly_once = 0;
  for (const reg::PanelEntry& entry : registry.panels) {
    if (p86::is_rendered_any(entry.panel_id)) ++rendered_any;
    if (p86::rendered_claim_count(entry.panel_id) == 1)
      ++exactly_once;
  }
  check(rendered_any == 65,
        "summary: all 65 registry panels is_rendered_any");
  check(exactly_once == 65,
        "summary: every panel claimed exactly once, no "
        "duplicate submission");
  const std::size_t batch_sum =
      win::kImplementedCount + p76::kRenderedCount +
      p77::kRenderedCount + p78::kRenderedCount +
      p79::kRenderedCount + p80::kRenderedCount +
      p81::kRenderedCount + p82::kRenderedCount +
      p83::kRenderedCount + p84::kRenderedCount +
      p85::kRenderedCount + p86::kRenderedCount;
  check(batch_sum == 65,
        "summary: window75 + panels76..86 counts sum to 65");
  check(p86::stub_remaining_count(registry) == 0 &&
            p86::stub_panels86(registry, all_visible).empty(),
        "summary: stub_remaining=0, no stub submitted");
  check(p86::validate_rendered(registry).empty(),
        "summary: validate_rendered passes");
  check(p86::rendered_claim_count("not_a_panel") == 0 &&
            !p86::is_rendered_any("not_a_panel"),
        "summary: unknown id claimed by nobody");

  win::PanelVisibility visibility =
      win::default_visibility();
  check(p86::rendered_visible(registry, visibility).empty(),
        "default visible renders none of the five");
  check(p86::stub_panels86(registry, visibility).empty(),
        "default visible shows no stubs");
  for (const p86::RenderedPanel& panel :
       p86::kRenderedPanels)
    check(win::set_visible(registry, &visibility,
                           panel.panel_id, true)
              .empty(),
          "open rendered panel");
  check(win::visible_count(visibility) == 10,
        "visible 5+5=10");
  check(p85::stub_panels85(registry, visibility).size() == 5,
        "panels85 stub set counts the five");
  check(p86::stub_panels86(registry, visibility).empty(),
        "panels86 stub set empty");
  check(p86::rendered_visible(registry, visibility).size() ==
            5,
        "five rendered panels visible");
  const std::string description =
      p86::describe_panels86(registry, visibility);
  check(contains(description, "panels=65") &&
            contains(description, "implemented=65") &&
            contains(description, "rendered86=5") &&
            contains(description, "stubs_remaining=0") &&
            contains(description, "stubs_shown=0") &&
            contains(description, "rendered_shown=5") &&
            contains(description, "window_open=false") &&
            contains(description, "real_window=NOT_VERIFIED"),
        "describe line plain caliber");
  const win::VisibilityCheck shown = win::check_shown_panels(
      registry, visibility, visibility.visible_ids);
  check(shown.ok() && shown.expected_visible == 10 &&
            shown.shown == 10,
        "shown equals visible");
  // Full visibility shown-vs-visible over all 65.
  const win::VisibilityCheck shown_all =
      win::check_shown_panels(registry, all_visible,
                              all_visible.visible_ids);
  check(shown_all.ok() && shown_all.expected_visible == 65 &&
            shown_all.shown == 65,
        "shown equals visible for all 65 panels");
}

void test_viewport_scene(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "viewport_scene");
  p86::ViewportSceneState state;
  p86::ViewportSceneResult result;
  p86::FrameStats stats = frame([&] {
    result = p86::draw_viewport_scene_wiring(title.c_str(),
                                             &state);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "viewport scene submits vertices/draw commands");
  check(result.draw.visible && result.wiring_rows == 1 &&
            result.desc_rows == 0,
        "unwired empty state drawn, no descriptor rows");
  check(!result.wiring_valid &&
            contains(result.wiring_error, "ViewportWiringNoScene"),
        "empty wiring gap named");
  check(!result.sequence_started && result.accepted == 0 &&
            !result.real_gpu_claimed &&
            !result.real_gpu_presented &&
            !result.texture_sampled,
        "no frame accepted, caliber flags false");
  check(result.backend_label == "software_vulkan_llvmpipe",
        "backend labelled software vulkan only");
  // Accepting while unwired refuses by name and the
  // sequence does not advance.
  const std::string unwired = p86::accept_next_frame(&state);
  check(contains(unwired, "ViewportBadDimensions") &&
            !state.sequence.started() && !state.has_desc,
        "unwired accept refused, sequence untouched");
  // Wire a scene through the state the sliders edit.
  state.wiring.scene_name = "main";
  state.wiring.scene_object_count = 42;
  state.wiring.has_camera = true;
  state.wiring.has_light = true;
  state.wiring.viewport_rect.w = 1280.0f;
  state.wiring.viewport_rect.h = 720.0f;
  state.wiring.dpi = 1.0f;
  check(p86::accept_next_frame(&state).empty(),
        "first frame accepted");
  check(p86::accept_next_frame(&state).empty(),
        "second frame accepted in sequence");
  stats = frame([&] {
    result = p86::draw_viewport_scene_wiring(title.c_str(),
                                             &state);
  });
  check(stats.vertices > 0 && result.wiring_valid &&
            result.desc_rows == 8 && result.accepted == 2 &&
            result.last_frame == 1 && result.desc_hash != 0,
        "wired scene draws descriptor rows");
  check(state.last_desc.width == 1280 &&
            state.last_desc.height == 720 &&
            state.last_desc.scene_object_count == 42 &&
            !state.last_desc.real_gpu_claimed,
        "descriptor carries rect size and scene identity");
  // Duplicate / gap / real-GPU descriptors refuse by
  // name and leave the sequence untouched.
  viewport53::ViewportFrameDesc dup = state.last_desc;
  check(contains(p86::submit_frame_desc(&state, dup),
                 "ViewportFrameDuplicate") &&
            state.sequence.accepted_count() == 2,
        "duplicate frame refused, sequence untouched");
  viewport53::ViewportFrameDesc gap = state.last_desc;
  gap.frame_index = 9;
  check(contains(p86::submit_frame_desc(&state, gap),
                 "ViewportFrameGap") &&
            state.sequence.last_frame() == 1,
        "gap frame refused, sequence untouched");
  viewport53::ViewportFrameDesc gpu = state.last_desc;
  gpu.frame_index = 2;
  gpu.backend = viewport53::ViewportBackend::RealGpu;
  gpu.real_gpu_claimed = true;
  check(contains(p86::submit_frame_desc(&state, gpu),
                 "ViewportRealGpuNotVerified") &&
            state.sequence.accepted_count() == 2,
        "real-GPU descriptor refused, sequence untouched");
  check(contains(p86::refuse_present_real_gpu(state),
                 "ViewportRealGpuPresentRefused") &&
            contains(p86::refuse_present_real_gpu(state),
                     "real_gpu_presented=false"),
        "real-GPU presentation refused by name");
  check(contains(p86::submit_frame_desc(nullptr, dup),
                 "Panels86NullRefused"),
        "null state refused by name");
}

void test_viewport_camera(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "viewport_camera");
  p86::ViewportCameraState state;
  p86::ViewportCameraResult result;
  p86::FrameStats stats = frame([&] {
    result = p86::draw_viewport_camera(title.c_str(), &state);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "viewport camera submits vertices/draw commands");
  check(result.draw.visible && result.camera_rows == 6 &&
            result.transform_rows == 3,
        "camera and transform rows drawn");
  check(near(result.yaw_deg, 0.0) && near(result.pitch_deg, 0.0) &&
            near(result.distance, 10.0) &&
            near(result.eye.z, 10.0) && near(result.eye.x, 0.0),
        "data-layer defaults: eye at target+(0,0,10)");
  check(result.gizmo_mode == "none" &&
            result.validate_error.empty() &&
            !result.real_mouse_captured &&
            !result.real_gpu_presented,
        "gizmo none empty state, caliber flags false");
  // Gizmo delta with no mode refuses, transform intact.
  state.delta[0] = 1.0f;
  check(contains(p86::gizmo_apply_delta(&state),
                 "GizmoModeNone") &&
            near(state.transform.position.x, 0.0),
        "gizmo delta without mode refused, untouched");
  // Mode without selection refuses too.
  check(camera55::set_gizmo_mode(
            state.gizmo, camera55::GizmoMode::Translate)
            .empty(),
        "gizmo mode set");
  check(contains(p86::gizmo_apply_delta(&state),
                 "GizmoNoSelection") &&
            near(state.transform.position.x, 0.0),
        "gizmo delta without selection refused, untouched");
  check(camera55::set_gizmo_selection(state.gizmo, true)
            .empty(),
        "gizmo selection set");
  check(p86::gizmo_apply_delta(&state).empty() &&
            near(state.transform.position.x, 1.0),
        "gizmo translate applies with mode and selection");
  // Orbit/zoom through the data ops change the camera.
  check(p86::camera_orbit(&state, 40.0, 20.0).empty(),
        "orbit applies");
  check(near(state.camera.yaw_deg, 10.0) &&
            near(state.camera.pitch_deg, 5.0),
        "orbit moved yaw/pitch by drag degrees");
  check(p86::camera_zoom(&state, 1.0).empty() &&
            state.camera.distance < 10.0,
        "zoom in shrinks distance");
  // Pitch clamp is reported, never silent.
  check(p86::camera_orbit(&state, 0.0, 10000.0).empty() &&
            state.last_clamped &&
            near(state.camera.pitch_deg, 89.0),
        "pitch clamp reported at the limit");
  // Transactional numeric edit: invalid candidate
  // refused by name, live camera untouched.
  camera55::OrbitCamera bad = state.camera;
  bad.distance = -5.0;
  const double before = state.camera.distance;
  check(contains(p86::apply_camera_edit(&state, bad),
                 "CameraDistanceOutOfRange") &&
            near(state.camera.distance, before),
        "invalid camera edit refused, untouched");
  camera55::OrbitCamera good = state.camera;
  good.distance = 25.0;
  check(p86::apply_camera_edit(&state, good).empty() &&
            near(state.camera.distance, 25.0),
        "valid camera edit applies");
  stats = frame([&] {
    result = p86::draw_viewport_camera(title.c_str(), &state);
  });
  check(stats.vertices > 0 && near(result.distance, 25.0) &&
            result.gizmo_mode == "translate" &&
            result.gizmo_mode_changes == 1,
        "edited camera and gizmo state drawn");
  check(contains(p86::refuse_capture_real_mouse(state),
                 "ViewportCameraRealMouseRefused") &&
            contains(p86::refuse_capture_real_mouse(state),
                     "real_mouse_captured=false"),
        "real mouse capture refused by name");
  check(contains(p86::camera_orbit(nullptr, 1.0, 1.0),
                 "Panels86NullRefused"),
        "null state refused by name");
}

void test_multi_viewport(const reg::PanelRegistry& registry) {
  const std::string title =
      title_of(registry, "multi_viewport");
  p86::MultiViewportState state;
  viewport58::MultiViewportLayout layout;
  p86::MultiViewportResult result;
  p86::FrameStats stats = frame([&] {
    result =
        p86::draw_multi_viewport(title.c_str(), &state, &layout);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "multi viewport submits vertices/draw commands");
  check(result.draw.visible && result.slot_rows == 0 &&
            result.focused_id.empty() &&
            near(result.covered_fraction, 0.0),
        "no-layout empty state drawn, no slot rows");
  check(!result.real_mouse_drag && !result.real_gpu_presented,
        "caliber flags false");
  // Out-of-range ratio refuses, layout untouched.
  state.kind_index = 4;  // quad
  state.ratio = 0.02f;
  check(contains(p86::build_multi_layout(&state, &layout),
                 "ViewportSplitRatioOutOfRange") &&
            layout.slot_count() == 0,
        "bad ratio refused, layout untouched");
  state.ratio = 0.5f;
  check(p86::build_multi_layout(&state, &layout).empty() &&
            layout.slot_count() == 4,
        "quad layout built on user action");
  stats = frame([&] {
    result =
        p86::draw_multi_viewport(title.c_str(), &state, &layout);
  });
  check(stats.vertices > 0 && result.slot_rows == 4 &&
            result.kind == "quad" &&
            result.focused_id == "vp0" &&
            near(result.covered_fraction, 1.0),
        "quad slot rows drawn, full coverage");
  // Camera binding uniqueness through the data layer.
  check(layout.bind_camera("vp0", "cam_a").empty(),
        "camera bound to vp0");
  check(contains(layout.bind_camera("vp1", "cam_a"),
                 "ViewportCameraAlreadyBound") &&
            layout.find("vp1")->camera_id.empty(),
        "duplicate camera binding refused, untouched");
  check(layout.set_focus("vp2").empty() &&
            layout.focused_id() == "vp2",
        "focus moves to vp2");
  check(layout.set_view_mode("vp2", viewport58::ViewMode::Top)
            .empty(),
        "view mode set");
  // Overlapping rect edit refuses, layout untouched.
  const viewport58::SlotRect before = layout.find("vp1")->rect;
  check(contains(layout.set_rect("vp1", before),
                 "ViewportSlotOverlap") == false,
        "same rect is not an overlap refusal");
  viewport58::SlotRect overlapping = before;
  overlapping.x = 0.25;
  check(contains(layout.set_rect("vp1", overlapping),
                 "ViewportSlotOverlap") &&
            layout.find("vp1")->rect == before,
        "overlapping rect refused, layout untouched");
  stats = frame([&] {
    result =
        p86::draw_multi_viewport(title.c_str(), &state, &layout);
  });
  check(result.bound_cameras == 1 &&
            result.focused_id == "vp2" && result.revision > 0,
        "binding/focus/revision drawn after edits");
  check(contains(p86::refuse_splitter_drag(layout),
                 "MultiViewportSplitterDragRefused") &&
            contains(p86::refuse_present_slots_gpu(layout),
                 "MultiViewportRealGpuPresentRefused"),
        "splitter drag and GPU presentation refused by name");
  check(contains(p86::build_multi_layout(nullptr, &layout),
                 "Panels86NullRefused"),
        "null state refused by name");
}

void test_profiler(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "profiler");
  p86::ProfilerState state;
  profiler61::ProfilerPanel panel;
  p86::ProfilerResult result;
  p86::FrameStats stats = frame([&] {
    result = p86::draw_profiler(title.c_str(), &state, &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "profiler submits vertices/draw commands");
  check(result.draw.visible && result.sample_rows == 0 &&
            result.category_rows == 0 &&
            result.budget_rows == 0,
        "empty profiler drawn, no invented rows");
  check(!result.captured && !result.sampled_process &&
            result.validate_error.empty(),
        "caliber flags false, empty panel valid");
  // Author samples on user action only.
  state.frame_ms = 20.0f;
  state.cpu_ms = 6.0f;
  state.gpu_ms = 8.0f;
  state.render_ms = 4.0f;
  check(p86::author_frame_sample(&state, &panel).empty() &&
            panel.samples.size() == 1 &&
            panel.samples[0].index == 0,
        "authored sample added");
  state.frame_ms = 10.0f;
  state.cpu_ms = 3.0f;
  state.gpu_ms = 4.0f;
  state.render_ms = 2.0f;
  check(p86::author_frame_sample(&state, &panel).empty() &&
            panel.samples.size() == 2 &&
            panel.samples[1].index == 1,
        "second authored sample continues index");
  // Category slices over the frame refuse, untouched.
  state.frame_ms = 5.0f;
  state.cpu_ms = 9.0f;
  check(contains(p86::author_frame_sample(&state, &panel),
                 "ProfilerCategorySumExceedsFrame") &&
            panel.samples.size() == 2,
        "oversum sample refused, panel untouched");
  // Budgets through the data layer.
  check(profiler61::set_budget(
            &panel, profiler61::CategoryBudget{
                        profiler61::Category::Gpu, 5.0})
            .empty(),
        "gpu budget set");
  check(profiler61::set_frame_budget(&panel, 16.7).empty(),
        "frame budget set");
  stats = frame([&] {
    result = p86::draw_profiler(title.c_str(), &state, &panel);
  });
  check(stats.vertices > 0 && result.sample_rows == 2 &&
            result.category_rows == 3 &&
            result.budget_rows == 1,
        "sample/category/budget rows drawn");
  check(near(result.avg_frame_ms, 15.0) &&
            result.frames_over_frame_budget == 1 &&
            result.over_budget_categories == 1,
        "statistics and overruns computed from samples");
  check(contains(p86::refuse_start_capture(panel),
                 "ProfilerCaptureRefused") &&
            contains(p86::refuse_start_capture(panel),
                     "captured=false"),
        "real capture refused by name");
  profiler61::clear_samples(&panel);
  stats = frame([&] {
    result = p86::draw_profiler(title.c_str(), &state, &panel);
  });
  check(result.sample_rows == 0 && result.category_rows == 0,
        "cleared samples return to empty state");
  check(contains(p86::author_frame_sample(nullptr, &panel),
                 "Panels86NullRefused"),
        "null state refused by name");
}

void test_vcs(const reg::PanelRegistry& registry) {
  const std::string title = title_of(registry, "vcs");
  p86::VcsState state;
  vcs61::VcsPanel panel;
  p86::VcsResult result;
  p86::FrameStats stats = frame([&] {
    result = p86::draw_version_control(title.c_str(), &state,
                                       &panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "vcs submits vertices/draw commands");
  check(result.draw.visible && result.entry_rows == 0 &&
            result.detached && result.clean &&
            result.dirty == 0,
        "detached empty tree drawn, no invented entries");
  check(contains(result.commit_error, "VcsDetachedHead") &&
            !result.git_executed && !result.committed &&
            !result.pushed,
        "commit gate names detached HEAD, caliber false");
  // Author entries on user action only.
  std::snprintf(state.path_input, sizeof(state.path_input),
                "%s", "src/main.cpp");
  state.status_index =
      static_cast<int>(vcs61::FileStatus::Modified);
  state.additions = 12;
  state.deletions = 3;
  state.staged = false;
  check(p86::author_vcs_entry(&state, &panel).empty() &&
            panel.entries.size() == 1,
        "modified entry authored");
  std::snprintf(state.path_input, sizeof(state.path_input),
                "%s", "notes.txt");
  state.status_index =
      static_cast<int>(vcs61::FileStatus::Untracked);
  state.additions = 0;
  state.deletions = 0;
  check(p86::author_vcs_entry(&state, &panel).empty() &&
            panel.entries.size() == 2,
        "untracked entry authored");
  // Staging an untracked entry refuses, untouched.
  check(contains(vcs61::set_staged(&panel, "notes.txt", true),
                 "VcsUntrackedStaged") &&
            !panel.find_entry("notes.txt")->staged,
        "staging untracked refused, untouched");
  // Duplicate path refuses, untouched.
  check(contains(p86::author_vcs_entry(&state, &panel),
                 "VcsPathDuplicate") &&
            panel.entries.size() == 2,
        "duplicate path refused, untouched");
  // Branch + stage the modification: gate passes.
  check(vcs61::set_branch(&panel, "main", 1, 0).empty(),
        "branch set");
  check(vcs61::set_staged(&panel, "src/main.cpp", true)
            .empty(),
        "modification staged");
  stats = frame([&] {
    result = p86::draw_version_control(title.c_str(), &state,
                                       &panel);
  });
  check(stats.vertices > 0 && result.entry_rows == 2 &&
            result.summary_rows == 2 && result.staged == 1 &&
            result.dirty == 2 && !result.detached &&
            !result.clean && result.commit_error.empty(),
        "entries/summary drawn, commit gate passes");
  // Conflict flow: author, gate refuses, resolve.
  std::snprintf(state.path_input, sizeof(state.path_input),
                "%s", "src/conflict.cpp");
  state.status_index =
      static_cast<int>(vcs61::FileStatus::Conflicted);
  state.conflict_index =
      static_cast<int>(vcs61::ConflictKind::BothModified);
  state.additions = 1;
  state.deletions = 1;
  check(p86::author_vcs_entry(&state, &panel).empty(),
        "conflicted entry authored");
  check(contains(vcs61::commit_readiness(panel),
                 "VcsConflictsUnresolved"),
        "commit gate names unresolved conflict");
  check(vcs61::mark_resolved(&panel, "src/conflict.cpp")
            .empty() &&
            vcs61::commit_readiness(panel).empty(),
        "resolving clears the gate");
  check(contains(p86::refuse_git_action(panel, "commit"),
                 "VcsGitExecutionRefused") &&
            contains(p86::refuse_git_action(panel, "push"),
                     "git_executed=false"),
        "git execution refused by name");
  check(contains(p86::author_vcs_entry(nullptr, &panel),
                 "Panels86NullRefused"),
        "null state refused by name");
}

void test_all_panels_one_frame(
    const reg::PanelRegistry& registry) {
  p86::ViewportSceneState scene_state;
  scene_state.wiring.scene_name = "main";
  scene_state.wiring.has_camera = true;
  scene_state.wiring.viewport_rect.w = 1280.0f;
  scene_state.wiring.viewport_rect.h = 720.0f;
  check(p86::accept_next_frame(&scene_state).empty(),
        "scene frame accepted before joint frame");
  p86::ViewportCameraState camera_state;
  check(p86::camera_orbit(&camera_state, 40.0, 0.0).empty(),
        "camera orbited before joint frame");
  p86::MultiViewportState multi_state;
  multi_state.kind_index = 1;  // split_vertical
  viewport58::MultiViewportLayout layout;
  check(p86::build_multi_layout(&multi_state, &layout).empty(),
        "layout built before joint frame");
  p86::ProfilerState profiler_state;
  profiler61::ProfilerPanel profiler_panel;
  profiler_state.cpu_ms = 5.0f;
  check(p86::author_frame_sample(&profiler_state,
                                 &profiler_panel)
            .empty(),
        "sample authored before joint frame");
  p86::VcsState vcs_state;
  vcs61::VcsPanel vcs_panel;
  std::snprintf(vcs_state.path_input,
                sizeof(vcs_state.path_input), "%s", "a.txt");
  vcs_state.status_index =
      static_cast<int>(vcs61::FileStatus::Added);
  vcs_state.additions = 4;
  check(p86::author_vcs_entry(&vcs_state, &vcs_panel).empty(),
        "entry authored before joint frame");

  p86::ViewportSceneResult scene_result;
  p86::ViewportCameraResult camera_result;
  p86::MultiViewportResult multi_result;
  p86::ProfilerResult profiler_result;
  p86::VcsResult vcs_result;
  const p86::FrameStats stats = frame([&] {
    scene_result = p86::draw_viewport_scene_wiring(
        title_of(registry, "viewport_scene").c_str(),
        &scene_state);
    camera_result = p86::draw_viewport_camera(
        title_of(registry, "viewport_camera").c_str(),
        &camera_state);
    multi_result = p86::draw_multi_viewport(
        title_of(registry, "multi_viewport").c_str(),
        &multi_state, &layout);
    profiler_result = p86::draw_profiler(
        title_of(registry, "profiler").c_str(),
        &profiler_state, &profiler_panel);
    vcs_result = p86::draw_version_control(
        title_of(registry, "vcs").c_str(), &vcs_state,
        &vcs_panel);
  });
  check(stats.vertices > 0 && stats.draw_commands > 0,
        "all five panels submit one real frame");
  check(scene_result.draw.visible &&
            camera_result.draw.visible &&
            multi_result.draw.visible &&
            profiler_result.draw.visible &&
            vcs_result.draw.visible,
        "all five windows visible in one frame");
  check(scene_result.desc_rows == 8 &&
            camera_result.camera_rows == 6 &&
            multi_result.slot_rows == 2 &&
            profiler_result.sample_rows == 1 &&
            vcs_result.entry_rows == 1,
        "all five panels draw real rows together");
  check(!scene_result.real_gpu_presented &&
            !camera_result.real_mouse_captured &&
            !multi_result.real_mouse_drag &&
            !profiler_result.captured &&
            !vcs_result.git_executed,
        "caliber flags stay false after drawing");
}

}  // namespace

int main() {
  const reg::PanelRegistry registry =
      reg::default_registry();
  test_registry_counts_and_summary();

  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.DisplaySize = ImVec2(1280.0f, 800.0f);
  unsigned char* pixels = nullptr;
  int tex_w = 0;
  int tex_h = 0;
  io.Fonts->GetTexDataAsAlpha8(&pixels, &tex_w, &tex_h);
  check(pixels != nullptr && tex_w > 0 && tex_h > 0,
        "headless font atlas built");
  test_viewport_scene(registry);
  test_viewport_camera(registry);
  test_multi_viewport(registry);
  test_profiler(registry);
  test_vcs(registry);
  test_all_panels_one_frame(registry);

  ImGui::DestroyContext();
  std::printf("editor86 checks=%d fail=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
