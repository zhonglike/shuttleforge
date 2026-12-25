#include "catch_amalgamated.hpp"
#include "weftforge/platform/window.h"

TEST_CASE("headless window lifecycle and events", "[unit]") {
  wf::WindowDesc desc;
  desc.width = 800;
  desc.height = 600;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  REQUIRE(window.value()->backend() == wf::WindowBackend::Headless);
  REQUIRE(window.value()->width() == 800);
  REQUIRE(window.value()->height() == 600);
  REQUIRE(window.value()->focused());
  REQUIRE(!window.value()->minimized());
  REQUIRE(!window.value()->close_requested());
  REQUIRE(window.value()->dpi_scale() == 1.0f);
  REQUIRE(window.value()->native_display() == nullptr);

  REQUIRE(window.value()->set_size(1024, 768));
  REQUIRE(window.value()->width() == 1024);
  auto events = window.value()->drain_events();
  REQUIRE(events.size() == 1);
  REQUIRE(events[0].type == wf::WindowEventType::Resized);
  REQUIRE(events[0].width == 1024);
  REQUIRE(events[0].height == 768);

  REQUIRE(window.value()->set_focused(false));
  REQUIRE(!window.value()->focused());
  REQUIRE(window.value()->set_minimized(true));
  REQUIRE(window.value()->minimized());
  REQUIRE(window.value()->set_minimized(false));
  REQUIRE(!window.value()->minimized());
  events = window.value()->drain_events();
  REQUIRE(events.size() == 3);
  REQUIRE(events[0].type == wf::WindowEventType::FocusLost);
  REQUIRE(events[1].type == wf::WindowEventType::Minimized);
  REQUIRE(events[2].type == wf::WindowEventType::Restored);

  REQUIRE(window.value()->request_close());
  REQUIRE(window.value()->close_requested());
  events = window.value()->drain_events();
  REQUIRE(events.size() == 1);
  REQUIRE(events[0].type == wf::WindowEventType::CloseRequested);
}

TEST_CASE("headless input injection drives InputState", "[unit]") {
  wf::WindowDesc desc;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());

  wf::WindowEvent key;
  key.type = wf::WindowEventType::KeyPressed;
  key.key = wf::KeyCode::W;
  REQUIRE(window.value()->inject_event(key));
  wf::WindowEvent move;
  move.type = wf::WindowEventType::MouseMoved;
  move.mouse_x = 120.0f;
  move.mouse_y = 45.0f;
  REQUIRE(window.value()->inject_event(move));
  wf::WindowEvent button;
  button.type = wf::WindowEventType::MouseButtonPressed;
  button.button = wf::MouseButton::Left;
  REQUIRE(window.value()->inject_event(button));
  wf::WindowEvent wheel;
  wheel.type = wf::WindowEventType::MouseWheel;
  wheel.wheel_delta = -2.0f;
  REQUIRE(window.value()->inject_event(wheel));

  wf::InputState input;
  input.begin_frame();
  for (const auto& event : window.value()->drain_events()) {
    input.apply(event);
  }
  REQUIRE(input.key_down(wf::KeyCode::W));
  REQUIRE(!input.key_down(wf::KeyCode::A));
  REQUIRE(input.mouse_x == 120.0f);
  REQUIRE(input.mouse_dx == 120.0f);
  REQUIRE(input.mouse_left);
  REQUIRE(input.wheel == -2.0f);

  wf::WindowEvent release;
  release.type = wf::WindowEventType::KeyReleased;
  release.key = wf::KeyCode::W;
  REQUIRE(window.value()->inject_event(release));
  input.begin_frame();
  for (const auto& event : window.value()->drain_events()) {
    input.apply(event);
  }
  REQUIRE(!input.key_down(wf::KeyCode::W));
  REQUIRE(input.mouse_dx == 0.0f);
  REQUIRE(input.wheel == 0.0f);
}

TEST_CASE("window creation rejects zero size", "[unit]") {
  wf::WindowDesc desc;
  desc.width = 0;
  auto window = wf::create_window(desc);
  REQUIRE(!window.ok());
  REQUIRE(window.error().code == wf::ErrorCode::InvalidArgument);
}

TEST_CASE("X11 backend availability is reported honestly", "[unit]") {
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::X11;
  auto window = wf::create_window(desc);
  if (wf::x11_available()) {
    REQUIRE(window.ok());
    REQUIRE(window.value()->backend() == wf::WindowBackend::X11);
    REQUIRE(window.value()->native_display() != nullptr);
    window.value()->poll_events();
    REQUIRE(!window.value()->inject_event(wf::WindowEvent{}));  // real backend rejects injection
  } else {
    REQUIRE(!window.ok());
    REQUIRE(window.error().code == wf::ErrorCode::Unavailable);
  }
}

TEST_CASE("window visibility and display-size contract (stage 6)", "[unit][m6][stage6]") {
  // Headless arm of the stage-6 contract (W6-G10): visible()
  // tracks shown && !minimized; display_size reports the
  // virtual display (window size); initially_visible=false
  // starts hidden and set_visible(true) restores with a
  // Restored event.
  wf::WindowDesc desc;
  desc.width = 640;
  desc.height = 480;
  desc.initially_visible = false;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  REQUIRE(!window.value()->visible());
  std::uint32_t display_w = 0;
  std::uint32_t display_h = 0;
  window.value()->display_size(&display_w, &display_h);
  REQUIRE(display_w == 640);
  REQUIRE(display_h == 480);

  REQUIRE(window.value()->set_visible(true));
  REQUIRE(window.value()->visible());
  auto events = window.value()->drain_events();
  REQUIRE(events.size() == 1);
  REQUIRE(events[0].type == wf::WindowEventType::Restored);

  REQUIRE(window.value()->set_minimized(true));
  REQUIRE(!window.value()->visible());
  REQUIRE(window.value()->width() == 640);  // restore size retained
  REQUIRE(window.value()->set_minimized(false));
  REQUIRE(window.value()->visible());

  REQUIRE(window.value()->set_visible(false));
  REQUIRE(!window.value()->visible());
  REQUIRE(!window.value()->minimized());
}

#if defined(_WIN32)
#include <windows.h>

namespace {

bool saw_event(wf::Window& window, wf::WindowEventType wanted, int max_rounds = 200) {
  for (int i = 0; i < max_rounds; ++i) {
    window.poll_events();
    for (const auto& event : window.drain_events()) {
      if (event.type == wanted) return true;
    }
    Sleep(5);
  }
  return false;
}

}  // namespace

TEST_CASE("win32 window lifecycle: create/resize/minimize/restore/close",
          "[unit][m6][stage6][win32]") {
  // W6-G1/G2/G3/G4 on the real Win32 backend (interactive
  // session required; creation fails by name otherwise).
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::Win32;
  desc.title = "WEFTFORGE stage6 test";
  desc.width = 800;
  desc.height = 600;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  auto& win = *window.value();
  REQUIRE(win.backend() == wf::WindowBackend::Win32);
  REQUIRE(win.visible());
  REQUIRE(!win.minimized());
  REQUIRE(win.width() == 800);
  REQUIRE(win.height() == 600);
  REQUIRE(win.dpi_scale() > 0.0f);
  REQUIRE(win.native_window() != nullptr);
  REQUIRE(win.native_display() != nullptr);
  std::uint32_t display_w = 0;
  std::uint32_t display_h = 0;
  win.display_size(&display_w, &display_h);
  REQUIRE(display_w >= 800);
  REQUIRE(display_h >= 600);
  REQUIRE(!win.inject_event(wf::WindowEvent{}));  // real backend rejects injection

  // Resize: set_size drives a real WM_SIZE.
  REQUIRE(win.set_size(1024, 700));
  REQUIRE(saw_event(win, wf::WindowEventType::Resized));
  REQUIRE(win.width() == 1024);
  REQUIRE(win.height() == 700);

  // Minimize: state + event; logical size retained.
  REQUIRE(win.set_minimized(true));
  REQUIRE(saw_event(win, wf::WindowEventType::Minimized));
  REQUIRE(win.minimized());
  REQUIRE(!win.visible());
  REQUIRE(win.width() == 1024);
  REQUIRE(win.height() == 700);

  // Restore.
  REQUIRE(win.set_minimized(false));
  REQUIRE(saw_event(win, wf::WindowEventType::Restored));
  REQUIRE(!win.minimized());
  REQUIRE(win.visible());
  REQUIRE(win.width() == 1024);

  // Close request: event + state, window stays alive.
  REQUIRE(win.request_close());
  REQUIRE(saw_event(win, wf::WindowEventType::CloseRequested));
  REQUIRE(win.close_requested());
  REQUIRE(win.visible());

  // Destroy + recreate (scope exit destroys).
  window.value().reset();
  auto recreated = wf::create_window(desc);
  REQUIRE(recreated.ok());
  REQUIRE(recreated.value()->visible());
  REQUIRE(recreated.value()->width() == 800);
}

TEST_CASE("win32 hidden window: visible false, show restores",
          "[unit][m6][stage6][win32]") {
  // W6-G5 window arm: initially_visible=false must not
  // report visible; set_visible(true) shows for real.
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::Win32;
  desc.width = 640;
  desc.height = 480;
  desc.initially_visible = false;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  auto& win = *window.value();
  REQUIRE(!win.visible());
  REQUIRE(win.set_visible(true));
  REQUIRE(win.visible());
  REQUIRE(win.width() == 640);
  REQUIRE(win.height() == 480);
  REQUIRE(win.set_visible(false));
  REQUIRE(!win.visible());
}

TEST_CASE("win32 input mapping via posted messages", "[unit][m6][stage6][win32]") {
  // W6-G6: real WM_KEYDOWN/WM_CHAR/mouse messages posted to
  // the window map to engine events.
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::Win32;
  desc.width = 640;
  desc.height = 480;
  auto window = wf::create_window(desc);
  REQUIRE(window.ok());
  auto& win = *window.value();
  auto hwnd = static_cast<HWND>(win.native_window());
  REQUIRE(hwnd != nullptr);
  win.drain_events();

  PostMessageW(hwnd, WM_KEYDOWN, 'W', 0);
  PostMessageW(hwnd, WM_CHAR, 'w', 0);
  PostMessageW(hwnd, WM_KEYUP, 'W', 0);
  PostMessageW(hwnd, WM_MOUSEMOVE, 0, MAKELPARAM(123, 45));
  PostMessageW(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(123, 45));
  PostMessageW(hwnd, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(10, 10));

  bool key_pressed = false;
  bool key_released = false;
  bool text = false;
  bool moved = false;
  bool button = false;
  bool wheel = false;
  for (int i = 0; i < 200 && !(key_pressed && key_released && text && moved && button && wheel);
       ++i) {
    win.poll_events();
    for (const auto& event : win.drain_events()) {
      switch (event.type) {
        case wf::WindowEventType::KeyPressed:
          if (event.key == wf::KeyCode::W) key_pressed = true;
          break;
        case wf::WindowEventType::KeyReleased:
          if (event.key == wf::KeyCode::W) key_released = true;
          break;
        case wf::WindowEventType::TextInput:
          if (event.text_char == U'w') text = true;
          break;
        case wf::WindowEventType::MouseMoved:
          if (event.mouse_x == 123.0f && event.mouse_y == 45.0f) moved = true;
          break;
        case wf::WindowEventType::MouseButtonPressed:
          if (event.button == wf::MouseButton::Left) button = true;
          break;
        case wf::WindowEventType::MouseWheel:
          if (event.wheel_delta == 1.0f) wheel = true;
          break;
        default:
          break;
      }
    }
    Sleep(5);
  }
  REQUIRE(key_pressed);
  REQUIRE(key_released);
  REQUIRE(text);
  REQUIRE(moved);
  REQUIRE(button);
  REQUIRE(wheel);
}
#else
TEST_CASE("win32 backend unavailable off Windows is named", "[unit][m6][stage6]") {
  wf::WindowDesc desc;
  desc.backend = wf::WindowBackend::Win32;
  auto window = wf::create_window(desc);
  REQUIRE(!window.ok());
  REQUIRE(window.error().code == wf::ErrorCode::Unavailable);
}
#endif
