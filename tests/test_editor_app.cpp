// Editor application tests (M3 phase 2): UI rendering pixels, shortcuts,
// DPI, hierarchy/inspector/gizmo interaction through injected window
// events, viewport lifecycle, save/reopen recovery, asset browser and
// long-session stability. All input goes through the real Window ->
// InputState -> EditorApp path; clicks use UiProbe rects from the
// previous frame's layout.

#include <cmath>
#include <filesystem>
#include <cstring>
#include <string>
#include <vector>

#include "catch_amalgamated.hpp"
#include "weftforge/core/filesystem.h"
#include "weftforge/core/rng.h"
#include "weftforge/editor/editor_app.h"
#include "weftforge/editor/scene_builder.h"
#include "weftforge/editor/script_runner.h"
#include "weftforge/render/renderer.h"
#include "weftforge/platform/window.h"
#include "weftforge/rhi/rhi.h"

using namespace wf::editor;

namespace {

struct EditorFixture {
  std::unique_ptr<wf::rhi::Device> device;
  std::unique_ptr<wf::Window> window;
  wf::rhi::SwapchainHandle swapchain = wf::rhi::kInvalidHandle;
  EditorApp app;
  wf::InputState input;
  std::uint32_t width = 1280;
  std::uint32_t height = 720;
  float dpi = 1.0f;
  // Temp project directories created by make_project; removed on
  // destruction so repeated suite runs cannot fill the 512M tmpfs /tmp
  // (each staged project carries a 3.7MB helmet copy).
  std::vector<std::string> temp_dirs;

  EditorFixture() {
    wf::rhi::DeviceDesc desc;
    desc.enable_validation = true;
    auto created = wf::rhi::Device::create(desc);
    REQUIRE(created.ok());
    device = std::move(created.value());
    wf::WindowDesc window_desc;
    window_desc.width = width;
    window_desc.height = height;
    auto win = wf::create_window(window_desc);
    REQUIRE(win.ok());
    window = std::move(win.value());
    auto sc = device->create_swapchain(*window, width, height);
    REQUIRE(sc.ok());
    swapchain = sc.value();
    REQUIRE(app.init(*device, device->swapchain_format(swapchain)).ok());
  }

  ~EditorFixture() {
    app.shutdown(*device);
    device->destroy_swapchain(swapchain);
    for (const std::string& dir : temp_dirs) {
      std::error_code ec;
      std::filesystem::remove_all(dir, ec);
    }
  }

  void frame() {
    window->poll_events();
    input.begin_frame();
    const std::vector<wf::WindowEvent> events = window->drain_events();
    for (const wf::WindowEvent& event : events) {
      input.apply(event);
    }
    REQUIRE(app.frame(*device, events, input, width, height, dpi, 1.0f / 60.0f).ok());
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i) {
      frame();
    }
  }

  void inject(wf::WindowEvent event) { REQUIRE(window->inject_event(event)); }

  void mouse_move(float x, float y) {
    wf::WindowEvent event;
    event.type = wf::WindowEventType::MouseMoved;
    event.mouse_x = x;
    event.mouse_y = y;
    inject(event);
  }

  void mouse_button(bool down, wf::MouseButton button = wf::MouseButton::Left) {
    wf::WindowEvent event;
    event.type = down ? wf::WindowEventType::MouseButtonPressed
                      : wf::WindowEventType::MouseButtonReleased;
    event.button = button;
    inject(event);
  }

  void click(float x, float y) {
    mouse_move(x, y);
    mouse_button(true);
    frame();
    mouse_button(false);
    frame();
  }

  void key(wf::KeyCode code, bool down) {
    wf::WindowEvent event;
    event.type = down ? wf::WindowEventType::KeyPressed : wf::WindowEventType::KeyReleased;
    event.key = code;
    inject(event);
  }

  void chord(wf::KeyCode code) {
    key(wf::KeyCode::Control, true);
    frame();
    key(code, true);
    frame();
    key(code, false);
    key(wf::KeyCode::Control, false);
    frame();
  }

  void type_text(const std::string& text) {
    for (const char c : text) {
      wf::WindowEvent event;
      event.type = wf::WindowEventType::TextInput;
      event.text_char = static_cast<char32_t>(c);
      inject(event);
    }
    frame();
  }

  wf::RenderedImage screenshot() {
    auto image = app.screenshot(*device, width, height);
    REQUIRE(image.ok());
    return std::move(image.value());
  }
};

int count_non_clear(const wf::RenderedImage& image, std::uint32_t x0, std::uint32_t y0,
                    std::uint32_t x1, std::uint32_t y1) {
  int count = 0;
  for (std::uint32_t y = y0; y < y1 && y < image.height; ++y) {
    for (std::uint32_t x = x0; x < x1 && x < image.width; ++x) {
      const std::uint8_t* p = image.pixel(x, y);
      // Clear color is approx (26,28,33); panels/text differ clearly.
      if (std::abs(static_cast<int>(p[0]) - 26) > 12 || std::abs(static_cast<int>(p[1]) - 28) > 12 ||
          std::abs(static_cast<int>(p[2]) - 33) > 12) {
        count += 1;
      }
    }
  }
  return count;
}

std::string make_project(EditorFixture& fixture, const std::string& name) {
  auto dir = wf::fs::make_temp_directory("wf_editor_test");
  REQUIRE(dir.ok());
  fixture.temp_dirs.push_back(dir.value());
  const std::string root = wf::fs::join_path(dir.value(), "proj");
  REQUIRE(fixture.app.new_project(root, name).ok());
  return root;
}

void stage_helmet(EditorFixture& fixture) {
  auto bytes = wf::fs::read_binary_file(std::string(WF_SOURCE_DIR) +
                                        "/assets/models/DamagedHelmet.glb");
  REQUIRE(bytes.ok());
  REQUIRE(wf::fs::write_binary_file_atomic(
              wf::fs::join_path(fixture.app.project_root(), "assets/DamagedHelmet.glb"),
              bytes.value())
              .ok());
  REQUIRE(fixture.app.import_asset("assets/DamagedHelmet.glb").ok());
}

}  // namespace

TEST_CASE("editor frame renders panels and viewport pixels", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Pixels");
  stage_helmet(fixture);
  auto helmet = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(helmet.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(helmet.value(), components).ok());
  fixture.frames(4);
  const wf::RenderedImage image = fixture.screenshot();
  // Menu bar (top strip) and hierarchy panel (left) must contain UI pixels.
  REQUIRE(count_non_clear(image, 0, 0, 1280, 24) > 200);
  REQUIRE(count_non_clear(image, 0, 24, 300, 400) > 500);
  // Viewport region shows the rendered scene (differs from editor clear).
  const UiRect& viewport = fixture.app.probe().viewport;
  REQUIRE(viewport.valid);
  const int scene_pixels = count_non_clear(
      image, static_cast<std::uint32_t>(viewport.x), static_cast<std::uint32_t>(viewport.y),
      static_cast<std::uint32_t>(viewport.x + viewport.width),
      static_cast<std::uint32_t>(viewport.y + viewport.height));
  REQUIRE(scene_pixels > 1000);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("editor shortcuts save undo redo through injected keys", "[integration]") {
  EditorFixture fixture;
  const std::string root = make_project(fixture, "Shortcuts");
  fixture.frames(2);
  auto object = fixture.app.create_object("Box", kInvalidObjectId);
  REQUIRE(object.ok());
  REQUIRE(fixture.app.dirty());
  fixture.chord(wf::KeyCode::S);
  REQUIRE_FALSE(fixture.app.dirty());
  REQUIRE(wf::fs::file_exists(wf::fs::join_path(root, "scenes/main.wfscene")));
  fixture.chord(wf::KeyCode::Z);
  REQUIRE(fixture.app.document().object_count() == 0);
  REQUIRE(fixture.app.dirty());
  fixture.chord(wf::KeyCode::Y);
  REQUIRE(fixture.app.document().object_count() == 1);
  REQUIRE_FALSE(fixture.app.dirty());
  // Delete key removes the selection.
  fixture.app.select(object.value(), false);
  fixture.key(wf::KeyCode::Delete, true);
  fixture.frame();
  fixture.key(wf::KeyCode::Delete, false);
  fixture.frame();
  REQUIRE(fixture.app.document().object_count() == 0);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("editor dpi scaling widens panels", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Dpi");
  fixture.frames(3);
  const float viewport_x_1x = fixture.app.probe().viewport.x;
  fixture.dpi = 2.0f;
  fixture.frames(3);
  const float viewport_x_2x = fixture.app.probe().viewport.x;
  REQUIRE(viewport_x_2x > viewport_x_1x + 100.0f);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("viewport resize close reopen and runtime independence", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Viewport");
  stage_helmet(fixture);
  auto helmet = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(helmet.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(helmet.value(), components).ok());
  fixture.frames(4);
  const UiRect before = fixture.app.probe().viewport;
  REQUIRE(before.valid);

  // Resize: the viewport target rebuilds at the new size and still renders.
  fixture.width = 900;
  fixture.height = 600;
  fixture.frames(4);
  const UiRect after = fixture.app.probe().viewport;
  REQUIRE(after.valid);
  REQUIRE(after.width < before.width);
  const wf::RenderedImage resized = fixture.screenshot();
  REQUIRE(resized.width == 900);
  REQUIRE(count_non_clear(resized, static_cast<std::uint32_t>(after.x),
                          static_cast<std::uint32_t>(after.y),
                          static_cast<std::uint32_t>(after.x + after.width),
                          static_cast<std::uint32_t>(after.y + after.height)) > 500);

  // Close the viewport: the editor keeps running, and the runtime scene
  // built from the document renders standalone (editor/runtime lifecycles
  // are independent).
  fixture.app.set_viewport_open(false);
  fixture.frames(3);
  REQUIRE(fixture.app.document().object_count() == 1);
  {
    auto built = build_runtime_scene(fixture.app.document(), fixture.app.manifest(),
                                     fixture.app.project_root(), *fixture.device);
    REQUIRE(built.ok());
    wf::Renderer renderer;
    REQUIRE(renderer.init(*fixture.device, wf::rhi::Format::R8G8B8A8_UNORM).ok());
    wf::Camera camera;
    camera.target = {0.0f, 0.1f, 0.0f};
    camera.distance = 3.2f;
    auto rendered = renderer.render_offscreen(*fixture.device, built.value(), camera, 256, 256);
    REQUIRE(rendered.ok());
    REQUIRE(count_non_clear(rendered.value(), 0, 0, 256, 256) > 200);
    renderer.shutdown(*fixture.device);
    built.value().release_gpu(*fixture.device);
  }

  // Reopen: viewport renders again.
  fixture.app.set_viewport_open(true);
  fixture.frames(4);
  REQUIRE(fixture.app.probe().viewport.valid);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("viewport orbit drag changes the rendered view", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Orbit");
  stage_helmet(fixture);
  auto helmet = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(helmet.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(helmet.value(), components).ok());
  fixture.frames(4);
  const wf::RenderedImage first = fixture.screenshot();
  const UiRect viewport = fixture.app.probe().viewport;
  REQUIRE(viewport.valid);
  const float cx = viewport.x + viewport.width * 0.5f;
  const float cy = viewport.y + viewport.height * 0.5f;
  // Drag horizontally inside the viewport (orbit), avoiding the gizmo
  // center: start offset from the object center.
  fixture.mouse_move(cx + 120.0f, cy + 60.0f);
  fixture.mouse_button(true);
  fixture.frame();
  for (int i = 1; i <= 6; ++i) {
    fixture.mouse_move(cx + 120.0f + static_cast<float>(i) * 25.0f, cy + 60.0f);
    fixture.frame();
  }
  fixture.mouse_button(false);
  fixture.frames(3);
  const wf::RenderedImage second = fixture.screenshot();
  int differing = 0;
  const std::size_t total = static_cast<std::size_t>(first.width) * first.height;
  for (std::size_t i = 0; i < total; ++i) {
    if (std::abs(static_cast<int>(first.rgba[i * 4]) - static_cast<int>(second.rgba[i * 4])) > 8) {
      differing += 1;
    }
  }
  REQUIRE(differing > 500);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("hierarchy click multiselect rename reparent hide through injected events",
          "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Hierarchy");
  auto a = fixture.app.create_object("Alpha", kInvalidObjectId);
  auto b = fixture.app.create_object("Beta", kInvalidObjectId);
  auto c = fixture.app.create_object("Gamma", a.value());
  REQUIRE(a.ok());
  REQUIRE(b.ok());
  REQUIRE(c.ok());
  fixture.frames(4);
  const auto& probe = fixture.app.probe();
  REQUIRE(probe.hierarchy_rows.count(a.value()) == 1);
  REQUIRE(probe.hierarchy_rows.count(b.value()) == 1);
  REQUIRE(probe.hierarchy_rows.count(c.value()) == 1);

  auto row_click_point = [&](ObjectId id) {
    const UiRect rect = fixture.app.probe().hierarchy_rows.at(id);
    return std::pair<float, float>{rect.x + 40.0f, rect.y + rect.height * 0.5f};
  };

  // Click selects exactly one object.
  auto [bx, by] = row_click_point(b.value());
  fixture.click(bx, by);
  REQUIRE(fixture.app.selection().size() == 1);
  REQUIRE(fixture.app.primary_selection() == b.value());

  // Ctrl+click adds to the selection.
  auto [ax, ay] = row_click_point(a.value());
  fixture.key(wf::KeyCode::Control, true);
  fixture.click(ax, ay);
  fixture.key(wf::KeyCode::Control, false);
  fixture.frame();
  REQUIRE(fixture.app.selection().size() == 2);
  REQUIRE(fixture.app.selection().count(a.value()) == 1);
  REQUIRE(fixture.app.selection().count(b.value()) == 1);

  // Double-click renames through the inline editor.
  auto [bx2, by2] = row_click_point(b.value());
  fixture.click(bx2, by2);
  fixture.click(bx2, by2);
  fixture.frames(2);
  fixture.type_text("Bravo");
  fixture.key(wf::KeyCode::Enter, true);
  fixture.frame();
  fixture.key(wf::KeyCode::Enter, false);
  fixture.frames(2);
  REQUIRE(fixture.app.document().find(b.value())->name == "Bravo");

  // Drag Beta onto Alpha: reparent through drag-and-drop, then undo.
  auto [sx, sy] = row_click_point(b.value());
  auto [tx, ty] = row_click_point(a.value());
  fixture.mouse_move(sx, sy);
  fixture.mouse_button(true);
  fixture.frame();
  for (int i = 1; i <= 8; ++i) {
    fixture.mouse_move(sx + (tx - sx) * static_cast<float>(i) / 8.0f,
                       sy + (ty - sy) * static_cast<float>(i) / 8.0f);
    fixture.frame();
  }
  fixture.mouse_button(false);
  fixture.frames(2);
  REQUIRE(fixture.app.document().find(b.value())->parent == a.value());
  REQUIRE(fixture.app.undo().ok());
  REQUIRE(fixture.app.document().find(b.value())->parent == kInvalidObjectId);
  REQUIRE(fixture.app.redo().ok());
  REQUIRE(fixture.app.document().find(b.value())->parent == a.value());

  // Hide checkbox toggles visibility through the command stack.
  const UiRect hide_box = fixture.app.probe().hierarchy_hide_boxes.at(b.value());
  REQUIRE(hide_box.valid);
  fixture.click(hide_box.x + hide_box.width * 0.5f, hide_box.y + hide_box.height * 0.5f);
  REQUIRE(fixture.app.document().find(b.value())->hidden);
  REQUIRE(fixture.app.undo().ok());
  REQUIRE_FALSE(fixture.app.document().find(b.value())->hidden);

  // Lock checkbox: locked objects reject transform edits.
  const UiRect lock_box = fixture.app.probe().hierarchy_lock_boxes.at(b.value());
  REQUIRE(lock_box.valid);
  fixture.click(lock_box.x + lock_box.width * 0.5f, lock_box.y + lock_box.height * 0.5f);
  REQUIRE(fixture.app.document().find(b.value())->locked);
  wf::Transform moved;
  moved.position = {5.0f, 0.0f, 0.0f};
  REQUIRE_FALSE(fixture.app.set_transform(b.value(), moved).ok());
  REQUIRE(fixture.device->validation_error_count() == 0);
}

namespace {

void edit_field(EditorFixture& fixture, const UiRect& rect, const std::string& text) {
  fixture.click(rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f);
  fixture.frames(1);
  fixture.key(wf::KeyCode::Control, true);
  fixture.frame();
  fixture.key(wf::KeyCode::A, true);
  fixture.frame();
  fixture.key(wf::KeyCode::A, false);
  fixture.key(wf::KeyCode::Control, false);
  fixture.frame();
  fixture.type_text(text);
  fixture.key(wf::KeyCode::Enter, true);
  fixture.frame();
  fixture.key(wf::KeyCode::Enter, false);
  fixture.frames(2);
}

float quat_angle(const wf::Quat& q) {
  const float w = std::min(1.0f, std::abs(q.w));
  return 2.0f * std::acos(w);
}

}  // namespace

TEST_CASE("gizmo drags move rotate scale in world and local space", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Gizmo");
  auto object = fixture.app.create_object("Box", kInvalidObjectId);
  REQUIRE(object.ok());
  fixture.app.select(object.value(), false);
  fixture.frames(3);
  REQUIRE(fixture.app.probe().gizmo_visible);

  // Translate along world X through the programmatic drag path.
  REQUIRE(fixture.app.gizmo_drag(0, 80.0f).ok());
  const wf::Transform& moved = fixture.app.document().find(object.value())->transform;
  REQUIRE(moved.position.x > 0.1f);
  REQUIRE(std::abs(moved.position.y) < 1e-4f);
  REQUIRE(std::abs(moved.position.z) < 1e-4f);
  REQUIRE(fixture.app.undo().ok());
  REQUIRE(std::abs(fixture.app.document().find(object.value())->transform.position.x) < 1e-6f);
  REQUIRE(fixture.app.redo().ok());

  // Mouse drag on the X axis handle moves the object along X.
  fixture.frames(2);
  const UiProbe& probe = fixture.app.probe();
  const float ox = probe.gizmo_origin_x;
  const float oy = probe.gizmo_origin_y;
  const float tx = probe.gizmo_tip_x[0];
  const float ty = probe.gizmo_tip_y[0];
  const float axis_len = std::sqrt((tx - ox) * (tx - ox) + (ty - oy) * (ty - oy));
  REQUIRE(axis_len > 10.0f);
  const float dir_x = (tx - ox) / axis_len;
  const float dir_y = (ty - oy) / axis_len;
  const float grab_x = ox + dir_x * axis_len * 0.6f;
  const float grab_y = oy + dir_y * axis_len * 0.6f;
  const float before_x = fixture.app.document().find(object.value())->transform.position.x;
  fixture.mouse_move(grab_x, grab_y);
  fixture.mouse_button(true);
  fixture.frame();
  for (int i = 1; i <= 5; ++i) {
    fixture.mouse_move(grab_x + dir_x * 12.0f * static_cast<float>(i),
                       grab_y + dir_y * 12.0f * static_cast<float>(i));
    fixture.frame();
  }
  fixture.mouse_button(false);
  fixture.frames(2);
  const float after_x = fixture.app.document().find(object.value())->transform.position.x;
  REQUIRE(after_x > before_x + 0.05f);

  // Rotate about Y: orientation changes, position does not.
  fixture.app.set_gizmo_mode(GizmoMode::Rotate);
  const wf::Vec3 pos_before = fixture.app.document().find(object.value())->transform.position;
  REQUIRE(fixture.app.gizmo_drag(1, 60.0f).ok());
  const wf::Transform& rotated = fixture.app.document().find(object.value())->transform;
  REQUIRE(quat_angle(rotated.rotation) > 0.05f);
  REQUIRE(std::abs(rotated.position.x - pos_before.x) < 1e-4f);

  // Scale along X only.
  fixture.app.set_gizmo_mode(GizmoMode::Scale);
  REQUIRE(fixture.app.gizmo_drag(0, 60.0f).ok());
  const wf::Transform& scaled = fixture.app.document().find(object.value())->transform;
  REQUIRE(scaled.scale.x > 1.05f);
  REQUIRE(std::abs(scaled.scale.y - 1.0f) < 1e-4f);

  // Local space: with a 90-degree Y rotation, local X drag moves along Z.
  wf::Transform turned;
  turned.rotation = wf::Quat::from_axis_angle({0.0f, 1.0f, 0.0f}, wf::radians(90.0f));
  REQUIRE(fixture.app.set_transform(object.value(), turned).ok());
  fixture.app.set_gizmo_mode(GizmoMode::Translate);
  fixture.app.set_gizmo_space(GizmoSpace::Local);
  REQUIRE(fixture.app.gizmo_drag(0, 80.0f).ok());
  const wf::Transform& local = fixture.app.document().find(object.value())->transform;
  REQUIRE(std::abs(local.position.z) > 0.1f);
  REQUIRE(std::abs(local.position.x) < 1e-3f);
  // World space moves along world X again.
  fixture.app.set_gizmo_space(GizmoSpace::World);
  REQUIRE(fixture.app.gizmo_drag(0, 80.0f).ok());
  const wf::Transform& world = fixture.app.document().find(object.value())->transform;
  REQUIRE(world.position.x > 0.1f);

  // Locked objects reject gizmo drags.
  REQUIRE(fixture.app.set_visibility(object.value(), false, true).ok());
  const float locked_x = fixture.app.document().find(object.value())->transform.position.x;
  REQUIRE_FALSE(fixture.app.gizmo_drag(0, 80.0f).ok());
  REQUIRE(fixture.app.document().find(object.value())->transform.position.x == locked_x);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("inspector edits update document and reject invalid input", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "Inspector");
  stage_helmet(fixture);
  auto object = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(object.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  components.material = MaterialComponent{};
  REQUIRE(fixture.app.set_components(object.value(), components).ok());
  fixture.app.select(object.value(), false);
  fixture.frames(3);

  // Valid position edit changes the document and the rendered view.
  const wf::RenderedImage before = fixture.screenshot();
  edit_field(fixture, fixture.app.probe().inspector_position[0], "2.5");
  REQUIRE(std::abs(fixture.app.document().find(object.value())->transform.position.x - 2.5f) <
          1e-5f);
  REQUIRE(fixture.app.inspector_error().empty());
  fixture.frames(2);
  const wf::RenderedImage after = fixture.screenshot();
  int differing = 0;
  for (std::size_t i = 0; i < before.rgba.size(); i += 4) {
    if (std::abs(static_cast<int>(before.rgba[i]) - static_cast<int>(after.rgba[i])) > 8) {
      differing += 1;
    }
  }
  REQUIRE(differing > 100);

  // Non-numeric input is rejected with feedback; document unchanged.
  edit_field(fixture, fixture.app.probe().inspector_position[0], "abc");
  REQUIRE(std::abs(fixture.app.document().find(object.value())->transform.position.x - 2.5f) <
          1e-5f);
  REQUIRE_FALSE(fixture.app.inspector_error().empty());

  // Zero scale is rejected with feedback.
  edit_field(fixture, fixture.app.probe().inspector_scale[1], "0");
  REQUIRE(fixture.app.document().find(object.value())->transform.scale.y == 1.0f);
  REQUIRE_FALSE(fixture.app.inspector_error().empty());

  // Out-of-range metallic is rejected; in-range value applies.
  edit_field(fixture, fixture.app.probe().inspector_metallic, "1.5");
  REQUIRE(fixture.app.document().find(object.value())->components.material->metallic == 0.0f);
  REQUIRE_FALSE(fixture.app.inspector_error().empty());
  edit_field(fixture, fixture.app.probe().inspector_metallic, "0.25");
  REQUIRE(std::abs(fixture.app.document().find(object.value())->components.material->metallic -
                   0.25f) < 1e-5f);
  REQUIRE(fixture.app.inspector_error().empty());
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("editor save reopen restores the document field by field", "[integration]") {
  EditorFixture fixture;
  const std::string root = make_project(fixture, "RoundTrip");
  stage_helmet(fixture);
  auto parent = fixture.app.create_object("Parent", kInvalidObjectId);
  auto child = fixture.app.create_object("Child", parent.value());
  auto camera_obj = fixture.app.create_object("MainCamera", kInvalidObjectId);
  REQUIRE(parent.ok());
  REQUIRE(child.ok());
  REQUIRE(camera_obj.ok());
  wf::Transform parent_transform;
  parent_transform.position = {1.0f, 2.0f, 3.0f};
  parent_transform.rotation = wf::Quat::from_axis_angle({0.0f, 1.0f, 0.0f}, wf::radians(30.0f));
  parent_transform.scale = {1.5f, 1.0f, 0.5f};
  REQUIRE(fixture.app.set_transform(parent.value(), parent_transform).ok());
  Components child_components;
  child_components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  MaterialComponent material;
  material.base_color = {0.2f, 0.4f, 0.6f, 1.0f};
  material.metallic = 0.75f;
  material.roughness = 0.25f;
  child_components.material = material;
  REQUIRE(fixture.app.set_components(child.value(), child_components).ok());
  Components camera_components;
  CameraComponent camera;
  camera.fov_y_degrees = 60.0f;
  camera.near_plane = 0.5f;
  camera.far_plane = 500.0f;
  camera_components.camera = camera;
  REQUIRE(fixture.app.set_components(camera_obj.value(), camera_components).ok());
  REQUIRE(fixture.app.set_visibility(child.value(), true, false).ok());
  DirectionalLightData directional;
  directional.color = {2.0f, 1.5f, 1.0f};
  PointLightData point;
  point.position = {-3.0f, 4.0f, 5.0f};
  point.intensity = 12.0f;
  REQUIRE(fixture.app.set_lights(directional, point).ok());
  REQUIRE(fixture.app.save_project().ok());
  REQUIRE_FALSE(fixture.app.dirty());
  const std::string saved_hash = fixture.app.document_hash();

  // A fresh editor instance reopens the project from disk.
  EditorApp reopened;
  REQUIRE(reopened.init(*fixture.device, fixture.device->swapchain_format(fixture.swapchain)).ok());
  REQUIRE(reopened.open_project(root).ok());
  REQUIRE_FALSE(reopened.dirty());
  REQUIRE(reopened.document_hash() == saved_hash);
  const EditorDocument& doc = reopened.document();
  REQUIRE(doc.object_count() == 3);
  REQUIRE(doc.validate().ok());
  const SceneObject* reopened_parent = doc.find(parent.value());
  REQUIRE(reopened_parent != nullptr);
  REQUIRE(reopened_parent->name == "Parent");
  REQUIRE(reopened_parent->transform.position.x == 1.0f);
  REQUIRE(reopened_parent->transform.position.y == 2.0f);
  REQUIRE(reopened_parent->transform.scale.x == 1.5f);
  REQUIRE(std::abs(reopened_parent->transform.rotation.y - parent_transform.rotation.y) < 1e-6f);
  const SceneObject* reopened_child = doc.find(child.value());
  REQUIRE(reopened_child != nullptr);
  REQUIRE(reopened_child->parent == parent.value());
  REQUIRE(reopened_child->hidden);
  REQUIRE(reopened_child->components.mesh.has_value());
  REQUIRE(reopened_child->components.material.has_value());
  REQUIRE(std::abs(reopened_child->components.material->metallic - 0.75f) < 1e-6f);
  REQUIRE(std::abs(reopened_child->components.material->base_color.y - 0.4f) < 1e-6f);
  const SceneObject* reopened_camera = doc.find(camera_obj.value());
  REQUIRE(reopened_camera != nullptr);
  REQUIRE(reopened_camera->components.camera.has_value());
  REQUIRE(std::abs(reopened_camera->components.camera->far_plane - 500.0f) < 1e-4f);
  REQUIRE(doc.directional_light().color.x == 2.0f);
  REQUIRE(doc.point_light().intensity == 12.0f);
  REQUIRE(reopened.manifest().records().size() == 1);
  // The reopened editor renders frames without errors.
  wf::InputState input;
  REQUIRE(reopened.frame(*fixture.device, {}, input, 1280, 720, 1.0f, 1.0f / 60.0f).ok());
  reopened.shutdown(*fixture.device);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("interrupted save corrupt scene and missing asset recovery", "[integration]") {
  EditorFixture fixture;
  const std::string root = make_project(fixture, "Recovery");
  stage_helmet(fixture);
  auto object = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(object.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(object.value(), components).ok());
  REQUIRE(fixture.app.save_project().ok());
  const std::string saved_hash = fixture.app.document_hash();
  const std::string scene_path = wf::fs::join_path(root, "scenes/main.wfscene");

  EditorApp reopened;
  REQUIRE(reopened.init(*fixture.device, fixture.device->swapchain_format(fixture.swapchain)).ok());

  // Interrupted save: a half-written .tmp sibling must not pollute the
  // authoritative files; the leftover is reported, content is the last save.
  REQUIRE(wf::fs::write_text_file_atomic(scene_path + ".tmp", "{\"partial\":").ok());
  REQUIRE(reopened.open_project(root).ok());
  REQUIRE(reopened.interrupted_save_found());
  REQUIRE(reopened.document_hash() == saved_hash);
  REQUIRE(std::filesystem::remove(scene_path + ".tmp"));

  // Corrupt scene file: named parse error, previous document untouched.
  auto scene_bytes = wf::fs::read_binary_file(scene_path);
  REQUIRE(scene_bytes.ok());
  REQUIRE(wf::fs::write_text_file_atomic(scene_path, "this is not json {{{").ok());
  const std::string hash_before = reopened.document_hash();
  wf::Status corrupt = reopened.open_project(root);
  REQUIRE_FALSE(corrupt.ok());
  REQUIRE(corrupt.error().code == wf::ErrorCode::ParseError);
  REQUIRE(reopened.document_hash() == hash_before);
  REQUIRE(reopened.document().object_count() == 1);
  REQUIRE(wf::fs::write_binary_file_atomic(scene_path, scene_bytes.value()).ok());

  // Missing asset file: named NotFound, no silent substitution.
  const std::string asset_path = wf::fs::join_path(root, "assets/DamagedHelmet.glb");
  auto asset_bytes = wf::fs::read_binary_file(asset_path);
  REQUIRE(asset_bytes.ok());
  REQUIRE(std::filesystem::remove(asset_path));
  wf::Status missing = reopened.open_project(root);
  REQUIRE_FALSE(missing.ok());
  REQUIRE(missing.error().code == wf::ErrorCode::NotFound);
  REQUIRE(missing.error().message.find("DamagedHelmet.glb") != std::string::npos);
  REQUIRE(reopened.document_hash() == hash_before);
  // Restoring the file makes the project open cleanly again.
  REQUIRE(wf::fs::write_binary_file_atomic(asset_path, asset_bytes.value()).ok());
  REQUIRE(reopened.open_project(root).ok());
  REQUIRE(reopened.document_hash() == saved_hash);
  reopened.shutdown(*fixture.device);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("asset browser dedupe references and relocation", "[integration]") {
  EditorFixture fixture;
  const std::string root = make_project(fixture, "Assets");
  // Stage the helmet under two different paths with identical content.
  auto bytes = wf::fs::read_binary_file(std::string(WF_SOURCE_DIR) +
                                        "/assets/models/DamagedHelmet.glb");
  REQUIRE(bytes.ok());
  REQUIRE(wf::fs::write_binary_file_atomic(
              wf::fs::join_path(root, "assets/DamagedHelmet.glb"), bytes.value())
              .ok());
  REQUIRE(wf::fs::ensure_directory(wf::fs::join_path(root, "assets/models")).ok());
  REQUIRE(wf::fs::write_binary_file_atomic(
              wf::fs::join_path(root, "assets/models/HelmetCopy.glb"), bytes.value())
              .ok());

  // Classification by extension.
  REQUIRE(classify_asset_path("assets/a.glb") == AssetKind::Mesh);
  REQUIRE(classify_asset_path("assets/a.GLTF") == AssetKind::Mesh);
  REQUIRE(classify_asset_path("assets/a.png") == AssetKind::Texture);
  REQUIRE(classify_asset_path("assets/a.txt") == AssetKind::Other);

  // Import dedupes by content: same ID, one manifest record.
  auto first = fixture.app.import_asset("assets/DamagedHelmet.glb");
  REQUIRE(first.ok());
  auto second = fixture.app.import_asset("assets/models/HelmetCopy.glb");
  REQUIRE(second.ok());
  REQUIRE(second.value() == first.value());
  REQUIRE(fixture.app.manifest().records().size() == 1);
  auto again = fixture.app.import_asset("assets/DamagedHelmet.glb");
  REQUIRE(again.ok());
  REQUIRE(again.value() == first.value());
  REQUIRE(fixture.app.manifest().records().size() == 1);

  // Scan reports both files as registered under the shared ID.
  auto scanned = fixture.app.scan_assets();
  REQUIRE(scanned.ok());
  REQUIRE(scanned.value().size() == 2);
  for (const AssetFileInfo& info : scanned.value()) {
    REQUIRE(info.registered);
    REQUIRE(info.asset_id == first.value());
    REQUIRE(info.kind == AssetKind::Mesh);
  }

  // References list every object using the asset.
  auto one = fixture.app.create_object("One", kInvalidObjectId);
  auto two = fixture.app.create_object("Two", kInvalidObjectId);
  auto plain = fixture.app.create_object("Plain", kInvalidObjectId);
  REQUIRE(one.ok());
  REQUIRE(two.ok());
  REQUIRE(plain.ok());
  Components mesh_components;
  mesh_components.mesh = MeshComponent{first.value()};
  REQUIRE(fixture.app.set_components(one.value(), mesh_components).ok());
  REQUIRE(fixture.app.set_components(two.value(), mesh_components).ok());
  const std::vector<ObjectId> references = fixture.app.references_of(first.value());
  REQUIRE(references.size() == 2);
  REQUIRE(std::find(references.begin(), references.end(), one.value()) != references.end());
  REQUIRE(std::find(references.begin(), references.end(), two.value()) != references.end());

  REQUIRE(fixture.app.save_project().ok());
  const std::string saved_hash = fixture.app.document_hash();

  // Move the registered file: verification fails by name, relocation by
  // content hash repairs the manifest without touching the document.
  const std::string recorded_path = fixture.app.manifest().find(first.value())->relative_path;
  const std::string from = wf::fs::join_path(root, recorded_path);
  REQUIRE(wf::fs::ensure_directory(wf::fs::join_path(root, "assets/moved")).ok());
  const std::string to = wf::fs::join_path(root, "assets/moved/Helmet.glb");
  std::filesystem::rename(from, to);
  // Remove the duplicate so relocation must find the moved file.
  const std::string other = recorded_path == "assets/DamagedHelmet.glb"
                                ? "assets/models/HelmetCopy.glb"
                                : "assets/DamagedHelmet.glb";
  REQUIRE(std::filesystem::remove(wf::fs::join_path(root, other)));
  wf::Status verify = fixture.app.manifest().verify_asset(root, first.value());
  REQUIRE_FALSE(verify.ok());
  REQUIRE(verify.error().code == wf::ErrorCode::NotFound);
  REQUIRE(fixture.app.relocate_asset(first.value()).ok());
  REQUIRE(fixture.app.manifest().find(first.value())->relative_path == "assets/moved/Helmet.glb");
  REQUIRE(fixture.app.manifest().verify_asset(root, first.value()).ok());
  REQUIRE(fixture.app.document_hash() == saved_hash);
  REQUIRE(fixture.app.save_project().ok());

  // The project reopens cleanly after relocation.
  EditorApp reopened;
  REQUIRE(reopened.init(*fixture.device, fixture.device->swapchain_format(fixture.swapchain)).ok());
  REQUIRE(reopened.open_project(root).ok());
  REQUIRE(reopened.document_hash() == saved_hash);
  reopened.shutdown(*fixture.device);

  // Relocation with no matching file is a named NotFound.
  REQUIRE(std::filesystem::remove(to));
  wf::Status relocate_missing = fixture.app.relocate_asset(first.value());
  REQUIRE_FALSE(relocate_missing.ok());
  REQUIRE(relocate_missing.error().code == wf::ErrorCode::NotFound);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("undo redo hash chain and save point dirty semantics", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "UndoRedo");
  stage_helmet(fixture);
  std::vector<std::string> hashes;
  hashes.push_back(fixture.app.document_hash());

  auto a = fixture.app.create_object("Alpha", kInvalidObjectId);
  REQUIRE(a.ok());
  hashes.push_back(fixture.app.document_hash());
  auto b = fixture.app.create_object("Beta", a.value());
  REQUIRE(b.ok());
  hashes.push_back(fixture.app.document_hash());
  REQUIRE(fixture.app.rename_object(b.value(), "Bravo").ok());
  hashes.push_back(fixture.app.document_hash());
  wf::Transform moved;
  moved.position = {3.0f, -1.0f, 2.0f};
  REQUIRE(fixture.app.set_transform(b.value(), moved).ok());
  hashes.push_back(fixture.app.document_hash());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(b.value(), components).ok());
  hashes.push_back(fixture.app.document_hash());
  REQUIRE(fixture.app.set_visibility(a.value(), true, false).ok());
  hashes.push_back(fixture.app.document_hash());
  REQUIRE(fixture.app.reparent_object(b.value(), kInvalidObjectId).ok());
  hashes.push_back(fixture.app.document_hash());
  REQUIRE(fixture.app.delete_object(a.value()).ok());
  hashes.push_back(fixture.app.document_hash());

  // History labels reflect the command sequence.
  const std::vector<std::string> labels = fixture.app.command_stack().undo_labels();
  REQUIRE(labels.size() == hashes.size() - 1);
  REQUIRE(labels.front().find("Create") != std::string::npos);

  // Undo walks the hash chain backwards exactly.
  for (std::size_t i = hashes.size() - 1; i > 0; --i) {
    REQUIRE(fixture.app.undo().ok());
    REQUIRE(fixture.app.document_hash() == hashes[i - 1]);
  }
  REQUIRE_FALSE(fixture.app.can_undo());
  REQUIRE_FALSE(fixture.app.undo().ok());
  // Redo walks it forwards exactly (IDs preserved, incl. deleted subtree).
  for (std::size_t i = 1; i < hashes.size(); ++i) {
    REQUIRE(fixture.app.redo().ok());
    REQUIRE(fixture.app.document_hash() == hashes[i]);
  }
  REQUIRE_FALSE(fixture.app.can_redo());
  REQUIRE_FALSE(fixture.app.redo().ok());
  REQUIRE(fixture.app.document().find(b.value()) != nullptr);
  REQUIRE(fixture.app.document().find(a.value()) == nullptr);

  // Save point: dirty tracks distance from the saved depth.
  REQUIRE(fixture.app.save_project().ok());
  REQUIRE_FALSE(fixture.app.dirty());
  REQUIRE(fixture.app.undo().ok());
  REQUIRE(fixture.app.dirty());
  REQUIRE(fixture.app.redo().ok());
  REQUIRE_FALSE(fixture.app.dirty());
  // Undo then a fresh command supersedes the save point.
  REQUIRE(fixture.app.undo().ok());
  REQUIRE(fixture.app.rename_object(b.value(), "Charlie").ok());
  REQUIRE(fixture.app.dirty());
  REQUIRE_FALSE(fixture.app.can_redo());
  REQUIRE(fixture.app.save_project().ok());
  REQUIRE_FALSE(fixture.app.dirty());
  REQUIRE(fixture.app.undo().ok());
  REQUIRE(fixture.app.dirty());

  // History panel renders with the command list.
  fixture.app.set_history_visible(true);
  fixture.frames(3);
  const UiRect history = fixture.app.probe().history_panel;
  REQUIRE(history.valid);
  const wf::RenderedImage image = fixture.screenshot();
  REQUIRE(count_non_clear(image, static_cast<std::uint32_t>(history.x),
                          static_cast<std::uint32_t>(history.y),
                          static_cast<std::uint32_t>(history.x + history.width),
                          static_cast<std::uint32_t>(history.y + history.height)) > 200);
  REQUIRE(fixture.device->validation_error_count() == 0);
}

TEST_CASE("long editing session stays consistent and releases GPU memory", "[integration]") {
  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto device_result = wf::rhi::Device::create(desc);
  REQUIRE(device_result.ok());
  auto device = std::move(device_result.value());
  const wf::rhi::GpuMemoryStats baseline = device->gpu_memory_stats();

  EditorApp app;
  REQUIRE(app.init(*device, wf::rhi::Format::R8G8B8A8_SRGB).ok());
  auto dir = wf::fs::make_temp_directory("wf_editor_stress");
  REQUIRE(dir.ok());
  const std::string root = wf::fs::join_path(dir.value(), "proj");
  REQUIRE(app.new_project(root, "Stress").ok());
  auto bytes = wf::fs::read_binary_file(std::string(WF_SOURCE_DIR) +
                                        "/assets/models/DamagedHelmet.glb");
  REQUIRE(bytes.ok());
  REQUIRE(wf::fs::write_binary_file_atomic(wf::fs::join_path(root, "assets/DamagedHelmet.glb"),
                                           bytes.value())
              .ok());
  auto helmet_asset = app.import_asset("assets/DamagedHelmet.glb");
  REQUIRE(helmet_asset.ok());

  wf::InputState input;
  auto run_frames = [&](int count) {
    for (int i = 0; i < count; ++i) {
      REQUIRE(app.frame(*device, {}, input, 1280, 720, 1.0f, 1.0f / 60.0f).ok());
    }
  };
  run_frames(2);

  wf::RngStream rng(20261208, 3);
  int saves = 0;
  int reopens = 0;
  for (int op = 0; op < 1200; ++op) {
    const std::vector<ObjectId> live = app.document().traversal_order();
    const std::uint32_t roll = rng.next_int(100);
    auto random_live = [&]() -> ObjectId {
      if (live.empty()) {
        return kInvalidObjectId;
      }
      return live[rng.next_int(static_cast<std::uint32_t>(live.size()))];
    };
    if (roll < 25 && live.size() < 48) {
      app.create_object("Obj" + std::to_string(op), random_live());
    } else if (roll < 35 && !live.empty()) {
      app.delete_object(random_live());
    } else if (roll < 50 && !live.empty()) {
      wf::Transform transform;
      transform.position = {static_cast<float>(rng.next_int(2000)) / 100.0f - 10.0f,
                            static_cast<float>(rng.next_int(2000)) / 100.0f - 10.0f,
                            static_cast<float>(rng.next_int(2000)) / 100.0f - 10.0f};
      transform.scale = {0.5f + static_cast<float>(rng.next_int(150)) / 100.0f, 1.0f, 1.0f};
      app.set_transform(random_live(), transform);
    } else if (roll < 60 && !live.empty()) {
      app.rename_object(random_live(), "Renamed" + std::to_string(op));
    } else if (roll < 70 && !live.empty()) {
      Components components;
      if (rng.next_int(2) == 0) {
        components.mesh = MeshComponent{helmet_asset.value()};
      }
      MaterialComponent material;
      material.metallic = static_cast<float>(rng.next_int(100)) / 100.0f;
      material.roughness = static_cast<float>(rng.next_int(100)) / 100.0f;
      components.material = material;
      app.set_components(random_live(), components);
    } else if (roll < 78 && !live.empty()) {
      const ObjectId id = random_live();
      const SceneObject* object = app.document().find(id);
      if (object != nullptr) {
        app.set_visibility(id, !object->hidden, object->locked && rng.next_int(2) == 0);
      }
    } else if (roll < 86 && live.size() >= 2) {
      app.reparent_object(random_live(), random_live());
    } else if (roll < 93) {
      app.undo();
    } else if (roll < 97) {
      app.redo();
    } else {
      REQUIRE(app.save_project().ok());
      saves += 1;
      if (saves % 3 == 0) {
        const std::string hash = app.document_hash();
        REQUIRE(app.open_project(root).ok());
        REQUIRE(app.document_hash() == hash);
        reopens += 1;
      }
    }
    if (op % 50 == 49) {
      REQUIRE(app.document().validate().ok());
      run_frames(2);
    }
  }
  REQUIRE(saves >= 10);
  REQUIRE(reopens >= 3);
  REQUIRE(app.document().validate().ok());
  REQUIRE(app.save_project().ok());
  const std::string final_hash = app.document_hash();
  REQUIRE(app.open_project(root).ok());
  REQUIRE(app.document_hash() == final_hash);
  run_frames(2);
  REQUIRE(device->validation_error_count() == 0);

  // Shutdown returns GPU allocations to the pre-editor baseline.
  app.shutdown(*device);
  {
    std::error_code ec;
    std::filesystem::remove_all(dir.value(), ec);
  }
  const wf::rhi::GpuMemoryStats after = device->gpu_memory_stats();
  REQUIRE(after.allocated_bytes == baseline.allocated_bytes);
  REQUIRE(after.suballocation_count == baseline.suballocation_count);
  REQUIRE(after.dedicated_allocation_count == baseline.dedicated_allocation_count);
}

TEST_CASE("dpi change rebuilds layout and preserves selection", "[integration]") {
  EditorFixture fixture;
  make_project(fixture, "DpiRebuild");
  stage_helmet(fixture);
  auto object = fixture.app.create_object("Helmet", kInvalidObjectId);
  REQUIRE(object.ok());
  Components components;
  components.mesh = MeshComponent{fixture.app.manifest().records().begin()->first};
  REQUIRE(fixture.app.set_components(object.value(), components).ok());
  fixture.app.select(object.value(), false);
  fixture.frames(3);
  const UiRect at_1x = fixture.app.probe().viewport;
  REQUIRE(at_1x.valid);

  fixture.dpi = 2.0f;
  fixture.frames(3);
  const UiRect at_2x = fixture.app.probe().viewport;
  REQUIRE(at_2x.valid);
  REQUIRE(at_2x.x > at_1x.x + 100.0f);
  REQUIRE(fixture.app.primary_selection() == object.value());
  const wf::RenderedImage image_2x = fixture.screenshot();
  REQUIRE(count_non_clear(image_2x, static_cast<std::uint32_t>(at_2x.x),
                          static_cast<std::uint32_t>(at_2x.y),
                          static_cast<std::uint32_t>(at_2x.x + at_2x.width),
                          static_cast<std::uint32_t>(at_2x.y + at_2x.height)) > 500);

  fixture.dpi = 1.25f;
  fixture.frames(3);
  const UiRect at_125x = fixture.app.probe().viewport;
  REQUIRE(at_125x.valid);
  REQUIRE(at_125x.x > at_1x.x);
  REQUIRE(at_125x.x < at_2x.x);
  REQUIRE(fixture.app.primary_selection() == object.value());
  REQUIRE(fixture.app.document().validate().ok());
  REQUIRE(fixture.device->validation_error_count() == 0);
}
