#include "weftforge/platform/window.h"

#include <cstdlib>
#include <memory>
#include <utility>

#if defined(WF_HAVE_X11)
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#endif

namespace wf {

#if defined(WF_HAVE_X11)
namespace {

KeyCode map_keysym(KeySym sym) {
  switch (sym) {
    case XK_Escape: return KeyCode::Escape;
    case XK_space: return KeyCode::Space;
    case XK_w: case XK_W: return KeyCode::W;
    case XK_a: case XK_A: return KeyCode::A;
    case XK_s: case XK_S: return KeyCode::S;
    case XK_d: case XK_D: return KeyCode::D;
    case XK_q: case XK_Q: return KeyCode::Q;
    case XK_e: case XK_E: return KeyCode::E;
    case XK_r: case XK_R: return KeyCode::R;
    case XK_f: case XK_F: return KeyCode::F;
    case XK_Up: return KeyCode::ArrowUp;
    case XK_Down: return KeyCode::ArrowDown;
    case XK_Left: return KeyCode::ArrowLeft;
    case XK_Right: return KeyCode::ArrowRight;
    case XK_1: return KeyCode::Digit1;
    case XK_2: return KeyCode::Digit2;
    case XK_3: return KeyCode::Digit3;
    case XK_4: return KeyCode::Digit4;
    case XK_5: return KeyCode::Digit5;
    case XK_6: return KeyCode::Digit6;
    case XK_7: return KeyCode::Digit7;
    case XK_8: return KeyCode::Digit8;
    case XK_9: return KeyCode::Digit9;
    case XK_0: return KeyCode::Digit0;
    case XK_Control_L: case XK_Control_R: return KeyCode::Control;
    case XK_Shift_L: case XK_Shift_R: return KeyCode::Shift;
    case XK_Alt_L: case XK_Alt_R: return KeyCode::Alt;
    case XK_z: case XK_Z: return KeyCode::Z;
    case XK_y: case XK_Y: return KeyCode::Y;
    case XK_x: case XK_X: return KeyCode::X;
    case XK_c: case XK_C: return KeyCode::C;
    case XK_v: case XK_V: return KeyCode::V;
    case XK_Delete: return KeyCode::Delete;
    case XK_BackSpace: return KeyCode::Backspace;
    case XK_Return: case XK_KP_Enter: return KeyCode::Enter;
    case XK_Tab: return KeyCode::Tab;
    case XK_i: case XK_I: return KeyCode::I;
    case XK_l: case XK_L: return KeyCode::L;
    case XK_n: case XK_N: return KeyCode::N;
    case XK_o: case XK_O: return KeyCode::O;
    case XK_p: case XK_P: return KeyCode::P;
    case XK_F2: return KeyCode::F2;
    case XK_F4: return KeyCode::F4;
    case XK_F7: return KeyCode::F7;
    case XK_Super_L: case XK_Super_R: return KeyCode::Super;
    default: return KeyCode::Unknown;
  }
}

class X11Window final : public Window {
 public:
  static Result<std::unique_ptr<X11Window>> create(const WindowDesc& desc) {
    Display* display = ::XOpenDisplay(nullptr);
    if (display == nullptr) {
      return make_error(ErrorCode::Unavailable, "XOpenDisplay failed (no X server)");
    }
    auto window = std::unique_ptr<X11Window>(new X11Window());
    window->display_ = display;
    const int screen = DefaultScreen(display);
    window->window_ = ::XCreateSimpleWindow(
        display, RootWindow(display, screen), 0, 0, desc.width, desc.height, 0,
        BlackPixel(display, screen), BlackPixel(display, screen));
    ::XStoreName(display, window->window_, desc.title.c_str());
    ::XSelectInput(display, window->window_,
                   ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask |
                       ButtonReleaseMask | PointerMotionMask | StructureNotifyMask |
                       FocusChangeMask);
    window->wm_delete_ = ::XInternAtom(display, "WM_DELETE_WINDOW", False);
    ::XSetWMProtocols(display, window->window_, &window->wm_delete_, 1);
    if (desc.initially_visible) {
      ::XMapWindow(display, window->window_);
      ::XFlush(display);
      ::XSync(display, False);
      XWindowAttributes attrs{};
      if (::XGetWindowAttributes(display, window->window_, &attrs) == 0 ||
          attrs.map_state != IsViewable) {
        ::XDestroyWindow(display, window->window_);
        ::XCloseDisplay(display);
        return make_error(ErrorCode::Unavailable,
                          "X11 window not viewable after map");
      }
      window->mapped_ = true;
    }
    window->width_ = desc.width;
    window->height_ = desc.height;
    return window;
  }

  ~X11Window() override {
    if (display_ != nullptr) {
      ::XDestroyWindow(display_, window_);
      ::XCloseDisplay(display_);
    }
  }

  WindowBackend backend() const override { return WindowBackend::X11; }
  std::uint32_t width() const override { return width_; }
  std::uint32_t height() const override { return height_; }
  float dpi_scale() const override {
    if (display_ == nullptr) {
      return 1.0f;
    }
    const int screen = DefaultScreen(display_);
    const double dpi = (25.4 * DisplayWidth(display_, screen)) / DisplayWidthMM(display_, screen);
    return dpi > 0.0 ? static_cast<float>(dpi / 96.0) : 1.0f;
  }
  bool focused() const override { return focused_; }
  bool minimized() const override { return minimized_; }
  bool visible() const override { return mapped_ && !minimized_; }
  bool close_requested() const override { return close_requested_; }
  void display_size(std::uint32_t* width, std::uint32_t* height) const override {
    if (display_ == nullptr) {
      *width = width_;
      *height = height_;
      return;
    }
    const int screen = DefaultScreen(display_);
    *width = static_cast<std::uint32_t>(DisplayWidth(display_, screen));
    *height = static_cast<std::uint32_t>(DisplayHeight(display_, screen));
  }

  void poll_events() override {
    while (::XPending(display_) > 0) {
      XEvent event;
      ::XNextEvent(display_, &event);
      handle(event);
    }
  }
  std::vector<WindowEvent> drain_events() override {
    std::vector<WindowEvent> out = std::move(queue_);
    queue_.clear();
    return out;
  }

  void* native_display() const override { return display_; }
  void* native_window() const override {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(window_));
  }

  bool inject_event(const WindowEvent&) override { return false; }
  bool set_size(std::uint32_t width, std::uint32_t height) override {
    ::XResizeWindow(display_, window_, width, height);
    ::XFlush(display_);
    return true;
  }
  bool set_focused(bool) override { return false; }
  bool set_minimized(bool minimized) override {
    if (minimized) {
      ::XIconifyWindow(display_, window_, DefaultScreen(display_));
    } else {
      ::XMapWindow(display_, window_);
    }
    ::XFlush(display_);
    return true;
  }
  bool set_visible(bool show) override {
    if (show) {
      ::XMapWindow(display_, window_);
    } else {
      ::XUnmapWindow(display_, window_);
    }
    ::XFlush(display_);
    return true;
  }
  bool request_close() override {
    close_requested_ = true;
    WindowEvent event;
    event.type = WindowEventType::CloseRequested;
    queue_.push_back(event);
    return true;
  }

 private:
  X11Window() = default;

  void handle(const XEvent& event) {
    WindowEvent out;
    switch (event.type) {
      case ConfigureNotify:
        if (static_cast<std::uint32_t>(event.xconfigure.width) != width_ ||
            static_cast<std::uint32_t>(event.xconfigure.height) != height_) {
          width_ = static_cast<std::uint32_t>(event.xconfigure.width);
          height_ = static_cast<std::uint32_t>(event.xconfigure.height);
          out.type = WindowEventType::Resized;
          out.width = width_;
          out.height = height_;
          queue_.push_back(out);
        }
        break;
      case FocusIn:
        focused_ = true;
        out.type = WindowEventType::FocusGained;
        queue_.push_back(out);
        break;
      case FocusOut:
        focused_ = false;
        out.type = WindowEventType::FocusLost;
        queue_.push_back(out);
        break;
      case MapNotify:
        mapped_ = true;
        minimized_ = false;
        out.type = WindowEventType::Restored;
        queue_.push_back(out);
        break;
      case UnmapNotify:
        mapped_ = false;
        minimized_ = true;
        out.type = WindowEventType::Minimized;
        queue_.push_back(out);
        break;
      case KeyPress:
      case KeyRelease: {
        char buffer[16];
        KeySym sym = NoSymbol;
        const int text_len = ::XLookupString(const_cast<XKeyEvent*>(&event.xkey), buffer,
                                             sizeof(buffer), &sym, nullptr);
        out.type = event.type == KeyPress ? WindowEventType::KeyPressed : WindowEventType::KeyReleased;
        out.key = map_keysym(sym);
        queue_.push_back(out);
        // Printable ASCII becomes a text-input event for editor fields.
        // (Full IME composition is out of scope for the X11 backend, whose
        // runtime is NOT VERIFIED in this environment.)
        if (event.type == KeyPress && text_len == 1 && buffer[0] >= 0x20 && buffer[0] < 0x7f) {
          WindowEvent text_event;
          text_event.type = WindowEventType::TextInput;
          text_event.text_char = static_cast<char32_t>(buffer[0]);
          queue_.push_back(text_event);
        }
        break;
      }
      case MotionNotify:
        out.type = WindowEventType::MouseMoved;
        out.mouse_x = static_cast<float>(event.xmotion.x);
        out.mouse_y = static_cast<float>(event.xmotion.y);
        queue_.push_back(out);
        break;
      case ButtonPress:
      case ButtonRelease: {
        const unsigned int button = event.xbutton.button;
        if (button == 4 || button == 5) {
          if (event.type == ButtonPress) {
            out.type = WindowEventType::MouseWheel;
            out.wheel_delta = button == 4 ? 1.0f : -1.0f;
            queue_.push_back(out);
          }
          break;
        }
        out.type = event.type == ButtonPress ? WindowEventType::MouseButtonPressed
                                             : WindowEventType::MouseButtonReleased;
        out.button = button == 1 ? MouseButton::Left
                     : button == 3 ? MouseButton::Right
                                   : MouseButton::Middle;
        out.mouse_x = static_cast<float>(event.xbutton.x);
        out.mouse_y = static_cast<float>(event.xbutton.y);
        queue_.push_back(out);
        break;
      }
      case ClientMessage:
        if (static_cast<Atom>(event.xclient.data.l[0]) == wm_delete_) {
          close_requested_ = true;
          out.type = WindowEventType::CloseRequested;
          queue_.push_back(out);
        }
        break;
      default:
        break;
    }
  }

  Display* display_ = nullptr;
  ::Window window_ = 0;
  Atom wm_delete_ = 0;
  std::uint32_t width_ = 0;
  std::uint32_t height_ = 0;
  bool focused_ = false;
  bool minimized_ = false;
  bool mapped_ = false;
  bool close_requested_ = false;
  std::vector<WindowEvent> queue_;
};

}  // namespace

Result<std::unique_ptr<Window>> create_x11_window(const WindowDesc& desc) {
  auto result = X11Window::create(desc);
  if (!result.ok()) {
    return result.error();
  }
  return std::unique_ptr<Window>(std::move(result.value()));
}
#endif  // WF_HAVE_X11

bool x11_available() {
#if defined(WF_HAVE_X11)
  Display* display = ::XOpenDisplay(nullptr);
  if (display == nullptr) {
    return false;
  }
  ::XCloseDisplay(display);
  return true;
#else
  return false;
#endif
}

}  // namespace wf
