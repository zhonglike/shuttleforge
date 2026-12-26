// Win32 window backend (WF-M6-021, M6 stage 6 WIN-NODE-005).
// Real Win32 window: lifecycle, message pump, input mapping,
// visibility/size/focus/minimize state, per-monitor DPI and
// display-change handling. Contract parity with the Headless
// and X11 backends is defined in
// docs/design/M6_STAGE6_WIN32_BACKEND.md. Compiled only on
// Windows; other platforms get a named Unavailable error from
// create_window.

#include "weftforge/platform/window.h"
// After window.h: on Windows the drag header
// includes windows.h/shellapi.h.
#include "weftforge/platform/dragsource122.h"

#if defined(_WIN32)

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <windowsx.h>

#include <atomic>
#include <memory>
#include <string>
#include <utility>

namespace wf {
namespace {

constexpr wchar_t kWindowClassName[] = L"WEFTFORGE_WIN32_WINDOW";
std::atomic<int> g_class_refcount{0};
std::atomic<bool> g_dpi_awareness_set{false};

std::string win32_error_suffix(DWORD code) {
  return " (GetLastError=" + std::to_string(code) + ")";
}

std::wstring widen(const std::string& text) {
  if (text.empty()) return L"WEFTFORGE";
  const int needed = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, nullptr, 0);
  if (needed <= 0) return L"WEFTFORGE";
  std::wstring out(static_cast<std::size_t>(needed), L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, out.data(), needed);
  out.pop_back();  // drop the NUL written by the -1 length form
  return out;
}

KeyCode map_vk(WPARAM vk) {
  switch (vk) {
    case VK_ESCAPE: return KeyCode::Escape;
    case VK_SPACE: return KeyCode::Space;
    case 'W': return KeyCode::W;
    case 'A': return KeyCode::A;
    case 'S': return KeyCode::S;
    case 'D': return KeyCode::D;
    case 'Q': return KeyCode::Q;
    case 'E': return KeyCode::E;
    case 'R': return KeyCode::R;
    case 'F': return KeyCode::F;
    case VK_UP: return KeyCode::ArrowUp;
    case VK_DOWN: return KeyCode::ArrowDown;
    case VK_LEFT: return KeyCode::ArrowLeft;
    case VK_RIGHT: return KeyCode::ArrowRight;
    case '1': return KeyCode::Digit1;
    case '2': return KeyCode::Digit2;
    case '3': return KeyCode::Digit3;
    case '4': return KeyCode::Digit4;
    case '5': return KeyCode::Digit5;
    case '6': return KeyCode::Digit6;
    case '7': return KeyCode::Digit7;
    case '8': return KeyCode::Digit8;
    case '9': return KeyCode::Digit9;
    case '0': return KeyCode::Digit0;
    case VK_CONTROL:
    case VK_LCONTROL:
    case VK_RCONTROL: return KeyCode::Control;
    case VK_SHIFT:
    case VK_LSHIFT:
    case VK_RSHIFT: return KeyCode::Shift;
    case VK_MENU:
    case VK_LMENU:
    case VK_RMENU: return KeyCode::Alt;
    case 'Z': return KeyCode::Z;
    case 'Y': return KeyCode::Y;
    case 'X': return KeyCode::X;
    case 'C': return KeyCode::C;
    case 'V': return KeyCode::V;
    case VK_DELETE: return KeyCode::Delete;
    case VK_BACK: return KeyCode::Backspace;
    case VK_RETURN: return KeyCode::Enter;
    case VK_TAB: return KeyCode::Tab;
    case 'I': return KeyCode::I;
    case 'L': return KeyCode::L;
    case 'N': return KeyCode::N;
    case 'O': return KeyCode::O;
    case 'P': return KeyCode::P;
    case 'H': return KeyCode::H;
    case VK_F2: return KeyCode::F2;
    case VK_F4: return KeyCode::F4;
    case VK_F7: return KeyCode::F7;
    case VK_LWIN: case VK_RWIN: return KeyCode::Super;
    default: return KeyCode::Unknown;
  }
}

class Win32Window final : public Window {
 public:
  static Result<std::unique_ptr<Win32Window>> create(const WindowDesc& desc) {
    ensure_dpi_awareness();
    HINSTANCE hinstance = GetModuleHandleW(nullptr);
    if (g_class_refcount.fetch_add(1) == 0) {
      WNDCLASSEXW wc{};
      wc.cbSize = sizeof(wc);
      wc.style = CS_OWNDC;
      wc.lpfnWndProc = &Win32Window::wnd_proc;
      wc.hInstance = hinstance;
      wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
      wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
      wc.lpszClassName = kWindowClassName;
      if (RegisterClassExW(&wc) == 0) {
        const DWORD err = GetLastError();
        g_class_refcount.fetch_sub(1);
        if (err != ERROR_CLASS_ALREADY_EXISTS) {
          return make_error(ErrorCode::Unavailable,
                            "Win32 window class registration failed" +
                                win32_error_suffix(err));
        }
        g_class_refcount.fetch_add(1);
      }
    }

    auto window = std::unique_ptr<Win32Window>(new Win32Window());
    window->hinstance_ = hinstance;
    window->class_held_ = true;

    const DWORD style = WS_OVERLAPPEDWINDOW;
    const DWORD ex_style = WS_EX_APPWINDOW;
    RECT rect{0, 0, static_cast<LONG>(desc.width), static_cast<LONG>(desc.height)};
    const UINT dpi = 96;
    if (!AdjustWindowRectExForDpi(&rect, style, FALSE, ex_style, dpi)) {
      AdjustWindowRectEx(&rect, style, FALSE, ex_style);
    }
    const int win_w = rect.right - rect.left;
    const int win_h = rect.bottom - rect.top;
    const std::wstring title = widen(desc.title);
    HWND hwnd = CreateWindowExW(ex_style, kWindowClassName, title.c_str(), style,
                                CW_USEDEFAULT, CW_USEDEFAULT, win_w, win_h, nullptr,
                                nullptr, hinstance, nullptr);
    if (hwnd == nullptr) {
      const DWORD err = GetLastError();
      return make_error(ErrorCode::Unavailable,
                        "Win32 window creation failed" + win32_error_suffix(err));
    }
    window->hwnd_ = hwnd;
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window.get()));
    // Drag-and-drop file import (122nd cut B
    // group): opt in to WM_DROPFILES. Legacy
    // DragAcceptFiles is drop-only (no hover
    // enter/over/leave; OLE IDropTarget is not
    // implemented), so the editor adapter
    // synthesizes the hover enter at the drop
    // point. Real-window drag-and-drop
    // NOT_VERIFIED (mock HDROP table in tests).
    dragsource122::win32_drag_accept122(hwnd, true);
    window->width_ = desc.width;
    window->height_ = desc.height;
    window->dpi_scale_ = query_dpi_scale(hwnd);
    // The pre-creation rect used 96 DPI (no window existed
    // yet to query). Now that the window exists, recompute
    // with its real DPI and size it so the client area is
    // exactly the requested size.
    window->enforce_client_size(desc.width, desc.height);

    if (desc.initially_visible) {
      ShowWindow(hwnd, SW_SHOW);
      UpdateWindow(hwnd);
      window->pump();
      // Never report init success for an invisible window:
      // the window must be visible and its client area must
      // match the requested size (design W6-G1/W6-G5).
      if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) {
        return make_error(ErrorCode::Unavailable,
                          "Win32 window not visible after show (non-interactive "
                          "session?); refusing to report init success");
      }
      // Showing can change frame metrics (DPI assignment);
      // enforce once more before judging.
      window->enforce_client_size(desc.width, desc.height);
      window->pump();
      RECT client{};
      GetClientRect(hwnd, &client);
      const auto client_w = static_cast<std::uint32_t>(client.right - client.left);
      const auto client_h = static_cast<std::uint32_t>(client.bottom - client.top);
      if (client_w != desc.width || client_h != desc.height) {
        return make_error(ErrorCode::Unavailable,
                          "Win32 client size mismatch after show: requested " +
                              std::to_string(desc.width) + "x" +
                              std::to_string(desc.height) + ", client " +
                              std::to_string(client_w) + "x" +
                              std::to_string(client_h));
      }
      window->shown_ = true;
    }
    return window;
  }

  ~Win32Window() override {
    if (hwnd_ != nullptr) {
      dragsource122::win32_drag_accept122(hwnd_, false);
      SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
      DestroyWindow(hwnd_);
      hwnd_ = nullptr;
    }
    if (class_held_ && g_class_refcount.fetch_sub(1) == 1) {
      UnregisterClassW(kWindowClassName, hinstance_);
    }
  }

  WindowBackend backend() const override { return WindowBackend::Win32; }
  std::uint32_t width() const override { return width_; }
  std::uint32_t height() const override { return height_; }
  float dpi_scale() const override { return dpi_scale_; }
  bool focused() const override { return focused_; }
  bool minimized() const override { return minimized_; }
  bool visible() const override {
    return hwnd_ != nullptr && shown_ && !minimized_ && IsWindowVisible(hwnd_) != 0;
  }
  bool close_requested() const override { return close_requested_; }
  void display_size(std::uint32_t* width, std::uint32_t* height) const override {
    HMONITOR monitor = hwnd_ != nullptr
                           ? MonitorFromWindow(hwnd_, MONITOR_DEFAULTTOPRIMARY)
                           : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (monitor != nullptr && GetMonitorInfoW(monitor, &info)) {
      *width = static_cast<std::uint32_t>(info.rcMonitor.right - info.rcMonitor.left);
      *height = static_cast<std::uint32_t>(info.rcMonitor.bottom - info.rcMonitor.top);
      return;
    }
    *width = width_;
    *height = height_;
  }

  void poll_events() override { pump(); }
  std::vector<WindowEvent> drain_events() override {
    std::vector<WindowEvent> out = std::move(queue_);
    queue_.clear();
    return out;
  }

  void* native_display() const override { return hinstance_; }
  void* native_window() const override { return hwnd_; }

  bool inject_event(const WindowEvent&) override { return false; }
  bool set_size(std::uint32_t width, std::uint32_t height) override {
    if (hwnd_ == nullptr || width == 0 || height == 0) return false;
    RECT rect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    const UINT dpi = static_cast<UINT>(dpi_scale_ * 96.0f + 0.5f);
    if (!AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW,
                                  dpi)) {
      AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW);
    }
    return SetWindowPos(hwnd_, nullptr, 0, 0, rect.right - rect.left,
                        rect.bottom - rect.top,
                        SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE) != 0;
  }
  bool set_focused(bool focused) override {
    if (hwnd_ == nullptr) return false;
    if (focused) {
      SetForegroundWindow(hwnd_);
      SetFocus(hwnd_);
      return GetFocus() == hwnd_;
    }
    if (GetFocus() == hwnd_) {
      SetFocus(nullptr);
    }
    return true;
  }
  bool set_minimized(bool minimized) override {
    if (hwnd_ == nullptr) return false;
    ShowWindow(hwnd_, minimized ? SW_MINIMIZE : SW_RESTORE);
    return true;
  }
  bool set_visible(bool show) override {
    if (hwnd_ == nullptr) return false;
    if (show) {
      ShowWindow(hwnd_, SW_SHOW);
      UpdateWindow(hwnd_);
      pump();
      if (!IsWindowVisible(hwnd_) || IsIconic(hwnd_)) return false;
      // Frame metrics can settle only once shown; restore
      // the exact logical client size if showing drifted it.
      enforce_client_size(width_, height_);
      pump();
      shown_ = true;
      return true;
    }
    ShowWindow(hwnd_, SW_HIDE);
    shown_ = false;
    return true;
  }
  bool request_close() override {
    if (hwnd_ == nullptr) return false;
    return PostMessageW(hwnd_, WM_CLOSE, 0, 0) != 0;
  }

 private:
  Win32Window() = default;

  // Sizes the window so its client area is exactly
  // width x height at the window's current DPI.
  void enforce_client_size(std::uint32_t width, std::uint32_t height) {
    if (hwnd_ == nullptr) return;
    RECT client{};
    if (GetClientRect(hwnd_, &client) &&
        static_cast<std::uint32_t>(client.right - client.left) == width &&
        static_cast<std::uint32_t>(client.bottom - client.top) == height) {
      return;
    }
    const UINT dpi = GetDpiForWindow(hwnd_);
    RECT rect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    if (!AdjustWindowRectExForDpi(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW,
                                  dpi != 0 ? dpi : 96)) {
      AdjustWindowRectEx(&rect, WS_OVERLAPPEDWINDOW, FALSE, WS_EX_APPWINDOW);
    }
    SetWindowPos(hwnd_, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
  }

  static void ensure_dpi_awareness() {
    bool expected = false;
    if (!g_dpi_awareness_set.compare_exchange_strong(expected, true)) return;
    // Per-Monitor-Aware V2 (Windows 10 1703+). Failure is
    // non-fatal: the process keeps system DPI awareness and
    // dpi_scale() still reports the window DPI.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  }

  static float query_dpi_scale(HWND hwnd) {
    const UINT dpi = GetDpiForWindow(hwnd);
    if (dpi > 0) return static_cast<float>(dpi) / 96.0f;
    HDC dc = GetDC(hwnd);
    if (dc != nullptr) {
      const int logpixels = GetDeviceCaps(dc, LOGPIXELSX);
      ReleaseDC(hwnd, dc);
      if (logpixels > 0) return static_cast<float>(logpixels) / 96.0f;
    }
    return 1.0f;
  }

  void pump() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }

  void push(WindowEventType type) {
    WindowEvent event;
    event.type = type;
    event.width = width_;
    event.height = height_;
    queue_.push_back(event);
  }

  void on_size(WPARAM wparam, LPARAM lparam) {
    const auto new_w = static_cast<std::uint32_t>(LOWORD(lparam));
    const auto new_h = static_cast<std::uint32_t>(HIWORD(lparam));
    if (wparam == SIZE_MINIMIZED) {
      if (!minimized_) {
        minimized_ = true;
        push(WindowEventType::Minimized);
      }
      return;  // logical size retains the restore size
    }
    const bool was_minimized = minimized_;
    minimized_ = false;
    const bool size_changed = new_w != width_ || new_h != height_;
    if (new_w > 0 && new_h > 0) {
      width_ = new_w;
      height_ = new_h;
    }
    if (was_minimized) {
      push(WindowEventType::Restored);
    }
    if (size_changed && new_w > 0 && new_h > 0) {
      push(WindowEventType::Resized);
    }
  }

  void on_char(WPARAM wparam) {
    const auto unit = static_cast<std::uint16_t>(wparam);
    if (unit >= 0xD800 && unit <= 0xDBFF) {
      pending_high_surrogate_ = unit;
      return;
    }
    char32_t code_point = unit;
    if (unit >= 0xDC00 && unit <= 0xDFFF && pending_high_surrogate_ != 0) {
      code_point = 0x10000 + ((static_cast<char32_t>(pending_high_surrogate_) - 0xD800) << 10) +
                   (static_cast<char32_t>(unit) - 0xDC00);
    }
    pending_high_surrogate_ = 0;
    if (code_point < 0x20 && code_point != U'\t') return;  // control chars are keys
    WindowEvent event;
    event.type = WindowEventType::TextInput;
    event.text_char = code_point;
    queue_.push_back(event);
  }

  LRESULT handle(UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
      case WM_SIZE:
        on_size(wparam, lparam);
        return 0;
      case WM_CLOSE:
        close_requested_ = true;
        push(WindowEventType::CloseRequested);
        return 0;  // application decides; window stays alive
      case WM_DESTROY:
        hwnd_ = nullptr;
        shown_ = false;
        return 0;
      case WM_SHOWWINDOW: {
        const bool was_visible = shown_ && !minimized_;
        shown_ = wparam != 0;
        if (!was_visible && shown_ && !minimized_) {
          push(WindowEventType::Restored);
        }
        return 0;
      }
      case WM_SETFOCUS:
        focused_ = true;
        push(WindowEventType::FocusGained);
        return 0;
      case WM_KILLFOCUS:
        focused_ = false;
        push(WindowEventType::FocusLost);
        return 0;
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN: {
        WindowEvent event;
        event.type = WindowEventType::KeyPressed;
        event.key = map_vk(wparam);
        queue_.push_back(event);
        return 0;
      }
      case WM_KEYUP:
      case WM_SYSKEYUP: {
        WindowEvent event;
        event.type = WindowEventType::KeyReleased;
        event.key = map_vk(wparam);
        queue_.push_back(event);
        return 0;
      }
      case WM_CHAR:
        on_char(wparam);
        return 0;
      case WM_MOUSEMOVE: {
        WindowEvent event;
        event.type = WindowEventType::MouseMoved;
        event.mouse_x = static_cast<float>(GET_X_LPARAM(lparam));
        event.mouse_y = static_cast<float>(GET_Y_LPARAM(lparam));
        queue_.push_back(event);
        return 0;
      }
      case WM_LBUTTONDOWN:
      case WM_RBUTTONDOWN:
      case WM_MBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_RBUTTONUP:
      case WM_MBUTTONUP: {
        WindowEvent event;
        event.type = (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN ||
                      msg == WM_MBUTTONDOWN)
                         ? WindowEventType::MouseButtonPressed
                         : WindowEventType::MouseButtonReleased;
        event.button = (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP)
                           ? MouseButton::Left
                           : (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP)
                                 ? MouseButton::Right
                                 : MouseButton::Middle;
        event.mouse_x = static_cast<float>(GET_X_LPARAM(lparam));
        event.mouse_y = static_cast<float>(GET_Y_LPARAM(lparam));
        queue_.push_back(event);
        return 0;
      }
      case WM_MOUSEWHEEL: {
        WindowEvent event;
        event.type = WindowEventType::MouseWheel;
        event.wheel_delta =
            static_cast<float>(GET_WHEEL_DELTA_WPARAM(wparam)) / 120.0f;
        POINT point{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        ScreenToClient(hwnd_, &point);
        event.mouse_x = static_cast<float>(point.x);
        event.mouse_y = static_cast<float>(point.y);
        queue_.push_back(event);
        return 0;
      }
      case WM_DPICHANGED: {
        const UINT dpi_x = LOWORD(wparam);
        dpi_scale_ = dpi_x > 0 ? static_cast<float>(dpi_x) / 96.0f : 1.0f;
        const RECT* suggested = reinterpret_cast<const RECT*>(lparam);
        if (suggested != nullptr) {
          SetWindowPos(hwnd_, nullptr, suggested->left, suggested->top,
                       suggested->right - suggested->left,
                       suggested->bottom - suggested->top,
                       SWP_NOZORDER | SWP_NOACTIVATE);
        }
        WindowEvent event;
        event.type = WindowEventType::DpiChanged;
        event.width = width_;
        event.height = height_;
        event.dpi_scale = dpi_scale_;
        queue_.push_back(event);
        return 0;
      }
      case WM_DISPLAYCHANGE: {
        dpi_scale_ = query_dpi_scale(hwnd_);
        push(WindowEventType::DisplayChanged);
        return 0;
      }
      case WM_DROPFILES: {
        // 122nd cut B group: extract through the
        // DragQueryFileW model (DragFinish runs
        // exactly once inside the extraction,
        // including refusal paths), parse, and
        // queue the terminal FilesDropped event.
        // A malformed drop queues the named
        // refusal in drop_error with no paths.
        const dragsource122::Win32DropMessage122 message =
            dragsource122::win32_extract122<
                dragsource122::Win32Api122>(
                reinterpret_cast<HDROP>(wparam));
        const dragsource122::ParsedDrop122 parsed =
            dragsource122::parse_win32_drop122(message);
        WindowEvent event;
        event.type = WindowEventType::FilesDropped;
        event.mouse_x = parsed.x;
        event.mouse_y = parsed.y;
        event.drop_paths = parsed.paths;
        event.drop_file_count = parsed.source_count;
        event.drop_error = parsed.error.empty()
                               ? parsed.first_refusal()
                               : parsed.error;
        queue_.push_back(std::move(event));
        return 0;
      }
      default:
        return DefWindowProcW(hwnd_, msg, wparam, lparam);
    }
  }

  static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    auto* self = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self != nullptr) {
      return self->handle(msg, wparam, lparam);
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
  }

  HINSTANCE hinstance_ = nullptr;
  HWND hwnd_ = nullptr;
  bool class_held_ = false;
  std::uint32_t width_ = 0;
  std::uint32_t height_ = 0;
  float dpi_scale_ = 1.0f;
  bool focused_ = false;
  bool minimized_ = false;
  bool shown_ = false;
  bool close_requested_ = false;
  std::uint16_t pending_high_surrogate_ = 0;
  std::vector<WindowEvent> queue_;
};

}  // namespace

Result<std::unique_ptr<Window>> create_win32_window(const WindowDesc& desc) {
  auto result = Win32Window::create(desc);
  if (!result.ok()) {
    return result.error();
  }
  return std::unique_ptr<Window>(std::move(result.value()));
}

}  // namespace wf

#endif  // _WIN32
