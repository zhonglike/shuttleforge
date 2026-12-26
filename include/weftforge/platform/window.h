#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf {

// Cocoa joined in the ninetieth cut B group: the
// eighty-ninth cut landed the editor-side NSWindow +
// CAMetalLayer source (src/editor/cocoa_window.mm),
// this cut wires it into create_window and the editor
// app's --cocoa flag. Mac compilation, the real
// NSWindow, clicks, CAMetalLayer drawable present and
// real GPU are NOT_VERIFIED (no Mac/Xcode in the
// preparation VM); the acceptance gap
// MacCocoaWindowBackendMissing stays open until a
// real Mac run passes.
enum class WindowBackend { Headless, X11, Win32, Cocoa };

// Named Cocoa refusals, shared by the factory, the
// editor app and the RHI so every layer refuses by
// the same name instead of falling back silently.
inline constexpr const char* kCocoaBackendRequiresApple =
    "CocoaBackendRequiresApple";
inline constexpr const char* kCocoaBackendNotRegistered =
    "CocoaBackendNotRegistered";
inline constexpr const char* kCocoaBackendConflict =
    "CocoaBackendConflict";
inline constexpr const char* kCocoaMetalSurfaceNotWired =
    "CocoaMetalSurfaceNotWired";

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
  // Ninety-third cut B group: keys the editor shortcut
  // master table (editor_shortcuts73.h, 29 chords)
  // needs that the set above could not even receive:
  // I/L/N/O/P letters, F2 (rename), F7 (compile
  // graph), F4 + Super so the reserved Alt+F4 /
  // Super+L chords are recognised and refused by
  // name instead of silently ignored. Appended at
  // the end so existing ordinals (and the 64-entry
  // InputState table) are unchanged.
  I,
  L,
  N,
  O,
  P,
  F2,
  F4,
  F7,
  Super,
  // One-hundred-twenty-eighth cut B group: H for
  // the global find/replace chords (Ctrl+H /
  // Ctrl+Shift+H, editor_findreplace128.h).
  // Appended at the end so existing ordinals (and
  // the 64-entry InputState table) are unchanged.
  H,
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
  // Platform drag-and-drop (122nd cut B group).
  // Appended at the end so existing ordinals are
  // unchanged. DragEntered / DragOver / DragLeft
  // carry mouse_x/mouse_y client coordinates;
  // drop_paths holds the parsed OS paths when the
  // platform knows them during hover (Cocoa
  // NSDragging) and is empty when it cannot
  // (Xdnd before the selection is read, where
  // drop_file_count is also 0 = unknown).
  // FilesDropped is terminal: drop_paths plus
  // drop_error (a named platform refusal when the
  // drop was malformed and no paths dispatched).
  // Win32 WM_DROPFILES is drop-only, so it emits
  // FilesDropped with no preceding hover events.
  // Real-window drag-and-drop on all three
  // platforms is NOT_VERIFIED (see
  // platform/dragsource122.h).
  DragEntered,
  DragOver,
  DragLeft,
  FilesDropped,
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
  // Drag events only (122nd cut B group).
  std::vector<std::string> drop_paths;
  std::size_t drop_file_count = 0;  // 0 = unknown
  std::string drop_error;           // named refusal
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
  bool super_down() const { return key_down(KeyCode::Super); }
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
  //  - Cocoa: display = null, window = CAMetalLayer*
  //    (the handle VK_EXT_metal_surface will consume;
  //    that RHI wiring is not done yet and refuses by
  //    name, CocoaMetalSurfaceNotWired)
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

// ---- Backend flag selection (editor --win32/--x11/
// --cocoa) -------------------------------------------
// Platform-independent data layer so the selection is
// testable without a Mac. Existing precedence is
// unchanged (Win32 over X11 over Headless); --cocoa is
// new: combined with --win32/--x11 it is a named
// conflict, and off APPLE it is refused by name
// (CocoaBackendRequiresApple) instead of silently
// falling back to headless.
struct WindowBackendFlags {
  bool win32 = false;
  bool x11 = false;
  bool cocoa = false;
};
struct WindowBackendSelection {
  WindowBackend backend = WindowBackend::Headless;
  std::string error;  // empty means selected
};
inline WindowBackendSelection select_window_backend(
    const WindowBackendFlags& flags, bool platform_apple) {
  WindowBackendSelection out;
  if (flags.cocoa && (flags.win32 || flags.x11)) {
    out.error = std::string(kCocoaBackendConflict) +
                ": --cocoa cannot be combined with "
                "--win32/--x11";
    return out;
  }
  if (flags.cocoa && !platform_apple) {
    out.error = std::string(kCocoaBackendRequiresApple) +
                ": --cocoa is only available on macOS "
                "(APPLE); this build is not APPLE, "
                "refusing instead of falling back to "
                "headless";
    return out;
  }
  if (flags.cocoa) {
    out.backend = WindowBackend::Cocoa;
  } else if (flags.win32) {
    out.backend = WindowBackend::Win32;
  } else if (flags.x11) {
    out.backend = WindowBackend::X11;
  } else {
    out.backend = WindowBackend::Headless;
  }
  return out;
}

// ---- create_window factory decision -----------------
// The factory's routing as a pure function of the
// requested backend and what this build/platform
// actually has, so every branch (including the Cocoa
// refusals) is testable on any platform. create_window
// is a thin switch over this decision; the X11/Win32
// refusal messages are the pre-existing ones,
// unchanged.
enum class WindowFactoryRoute {
  Headless,
  X11,
  Win32,
  CocoaBridge,
  Refused,
};
struct WindowFactoryDecision {
  WindowFactoryRoute route = WindowFactoryRoute::Refused;
  ErrorCode error_code = ErrorCode::Unavailable;
  std::string error;  // set only when route == Refused
};
inline WindowFactoryDecision decide_window_factory(
    WindowBackend backend, bool platform_apple,
    bool cocoa_factory_registered, bool x11_compiled_in,
    bool win32_platform) {
  WindowFactoryDecision out;
  switch (backend) {
    case WindowBackend::Headless:
      out.route = WindowFactoryRoute::Headless;
      return out;
    case WindowBackend::X11:
      if (x11_compiled_in) {
        out.route = WindowFactoryRoute::X11;
      } else {
        out.error = "X11 backend not compiled in";
      }
      return out;
    case WindowBackend::Win32:
      if (win32_platform) {
        out.route = WindowFactoryRoute::Win32;
      } else {
        out.error = "Win32 backend not compiled in";
      }
      return out;
    case WindowBackend::Cocoa:
      if (!platform_apple) {
        out.error = std::string(kCocoaBackendRequiresApple) +
                    ": Cocoa backend not compiled in "
                    "(APPLE only)";
      } else if (!cocoa_factory_registered) {
        // The Cocoa implementation lives in the editor
        // library (src/editor/cocoa_window.mm); the
        // platform factory must not link editor code
        // (ADR-0007), so the editor registers its
        // bridge factory at startup. A target that
        // never registers gets this named refusal,
        // never a fake window.
        out.error = std::string(kCocoaBackendNotRegistered) +
                    ": no Cocoa window factory registered "
                    "(editor bridge not linked/registered)";
      } else {
        out.route = WindowFactoryRoute::CocoaBridge;
      }
      return out;
  }
  out.error_code = ErrorCode::InvalidArgument;
  out.error = "unknown window backend";
  return out;
}

// Cocoa bridge registration. The editor library's
// Objective-C++ TU (APPLE only) registers its
// wf::Window factory here; see
// editor_cocoa_wiring90.h. Registration is a startup
// action (main thread, before create_window), not
// thread-safe against concurrent create_window calls.
// Returns false for a null factory or when a
// different factory is already registered (the first
// registration wins); re-registering the same factory
// is a no-op success.
using CocoaWindowFactory =
    Result<std::unique_ptr<Window>> (*)(const WindowDesc& desc);
bool register_cocoa_window_factory(CocoaWindowFactory factory);
// APPLE build with a registered bridge factory.
// Always false off APPLE.
bool cocoa_available();

}  // namespace wf
