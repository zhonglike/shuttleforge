#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

enum class WindowBackend { Headless, X11, Win32 };

enum class KeyCode {
  Unknown,
  Escape,
  Space,
  W,
  A,
  S,
  D,
  Q,
  E,
  R,
  F,
  ArrowUp,
  ArrowDown,
  ArrowLeft,
  ArrowRight,
  Digit1,
  Digit2,
  Digit3,
  Digit4,
  Digit5,
  Digit6,
  Digit7,
  Digit8,
  Digit9,
  Digit0,
  // Editor keys (M3): modifiers, editing and shortcut letters.
  Control,
  Shift,
  Alt,
  Z,
  Y,
  X,
  C,
  V,
  Delete,
  Backspace,
  Enter,
  Tab,
};

enum class MouseButton { Left, Right, Middle };

enum class WindowEventType {
  CloseRequested,
  Resized,
  FocusGained,
  FocusLost,
  Minimized,
  Restored,
  KeyPressed,
  KeyReleased,
  MouseMoved,
  MouseButtonPressed,
  MouseButtonReleased,
  MouseWheel,
  TextInput,  // text_char carries one Unicode code point (editor text fields)
  DpiChanged,     // dpi_scale carries the new scale; width/height = client size
  DisplayChanged, // display mode/topology changed; width/height = client size
};

struct WindowEvent {
  WindowEventType type = WindowEventType::Resized;
  std::uint32_t width = 0;
  std::uint32_t height = 0;
  KeyCode key = KeyCode::Unknown;
  MouseButton button = MouseButton::Left;
  float mouse_x = 0.0f;
  float mouse_y = 0.0f;
  float wheel_delta = 0.0f;
  char32_t text_char = 0;
  float dpi_scale = 1.0f;  // DpiChanged only
};

// Aggregated input snapshot updated from events each frame.
struct InputState {
  bool keys_down[64] = {};
  float mouse_x = 0.0f;
  float mouse_y = 0.0f;
  float mouse_dx = 0.0f;
  float mouse_dy = 0.0f;
  bool mouse_left = false;
  bool mouse_right = false;
  bool mouse_middle = false;
  float wheel = 0.0f;

  bool key_down(KeyCode key) const {
    const auto idx = static_cast<std::size_t>(key);
    return idx < 64 && keys_down[idx];
  }
  bool ctrl_down() const { return key_down(KeyCode::Control); }
  bool shift_down() const { return key_down(KeyCode::Shift); }
  bool alt_down() const { return key_down(KeyCode::Alt); }
  void begin_frame() {
    mouse_dx = 0.0f;
    mouse_dy = 0.0f;
    wheel = 0.0f;
  }
  void apply(const WindowEvent& event);
};

struct WindowDesc {
  std::string title = "WEFTFORGE";
  std::uint32_t width = 1280;
  std::uint32_t height = 720;
  WindowBackend backend = WindowBackend::Headless;
  // Real backends show the window at creation; creation fails
  // with a named error when the window is not actually
  // visible afterwards (never report init success for an
  // invisible window). initially_visible=false creates a
  // hidden window (visible()==false) until set_visible(true).
  bool initially_visible = true;
};

// Native window abstraction. The headless backend is a real window state
// machine with an event queue and input injection (used for automated
// verification and offscreen rendering); the X11 backend talks to a real X
// server when one is present. Vulkan surface creation goes through
// native_surface_handles() so window code never depends on Vulkan types.
class Window {
 public:
  virtual ~Window() = default;

  virtual WindowBackend backend() const = 0;
  // Logical client size. While minimized the restore size is
  // retained (never 0); minimized() reports the state.
  virtual std::uint32_t width() const = 0;
  virtual std::uint32_t height() const = 0;
  virtual float dpi_scale() const = 0;
  virtual bool focused() const = 0;
  virtual bool minimized() const = 0;
  // Shown and not minimized (presentable). Swapchain creation
  // on a non-visible real window is refused by name.
  virtual bool visible() const = 0;
  virtual bool close_requested() const = 0;
  // Pixel size of the display the window is on. Headless:
  // virtual display equals the window size.
  virtual void display_size(std::uint32_t* width, std::uint32_t* height) const = 0;

  virtual void poll_events() = 0;
  virtual std::vector<WindowEvent> drain_events() = 0;

  // Platform handles for Vulkan surface creation:
  //  - Headless: both null (RHI uses VK_EXT_headless_surface)
  //  - X11: display = Display*, window = (void*)(uintptr_t)Window
  //  - Win32: display = HINSTANCE, window = HWND
  virtual void* native_display() const = 0;
  virtual void* native_window() const = 0;

  // Headless-only controls (no-op returning false on real backends).
  virtual bool inject_event(const WindowEvent& event) = 0;
  virtual bool set_size(std::uint32_t width, std::uint32_t height) = 0;
  virtual bool set_focused(bool focused) = 0;
  virtual bool set_minimized(bool minimized) = 0;
  virtual bool set_visible(bool visible) = 0;
  virtual bool request_close() = 0;
};

Result<std::unique_ptr<Window>> create_window(const WindowDesc& desc);

// Whether the X11 backend is compiled in and a display is reachable.
bool x11_available();

}  // namespace wf
