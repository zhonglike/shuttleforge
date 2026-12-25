#include "weftforge/platform/window.h"

#include <memory>
#include <utility>

namespace wf {

void InputState::apply(const WindowEvent& event) {
  switch (event.type) {
    case WindowEventType::KeyPressed: {
      const auto idx = static_cast<std::size_t>(event.key);
      if (idx < 64) {
        keys_down[idx] = true;
      }
      break;
    }
    case WindowEventType::KeyReleased: {
      const auto idx = static_cast<std::size_t>(event.key);
      if (idx < 64) {
        keys_down[idx] = false;
      }
      break;
    }
    case WindowEventType::MouseMoved:
      mouse_dx += event.mouse_x - mouse_x;
      mouse_dy += event.mouse_y - mouse_y;
      mouse_x = event.mouse_x;
      mouse_y = event.mouse_y;
      break;
    case WindowEventType::MouseButtonPressed:
      if (event.button == MouseButton::Left) mouse_left = true;
      if (event.button == MouseButton::Right) mouse_right = true;
      if (event.button == MouseButton::Middle) mouse_middle = true;
      break;
    case WindowEventType::MouseButtonReleased:
      if (event.button == MouseButton::Left) mouse_left = false;
      if (event.button == MouseButton::Right) mouse_right = false;
      if (event.button == MouseButton::Middle) mouse_middle = false;
      break;
    case WindowEventType::MouseWheel:
      wheel += event.wheel_delta;
      break;
    default:
      break;
  }
}

namespace {

class HeadlessWindow final : public Window {
 public:
  explicit HeadlessWindow(const WindowDesc& desc)
      : width_(desc.width), height_(desc.height), visible_(desc.initially_visible) {}

  WindowBackend backend() const override { return WindowBackend::Headless; }
  std::uint32_t width() const override { return width_; }
  std::uint32_t height() const override { return height_; }
  float dpi_scale() const override { return 1.0f; }
  bool focused() const override { return focused_; }
  bool minimized() const override { return minimized_; }
  bool visible() const override { return visible_ && !minimized_; }
  bool close_requested() const override { return close_requested_; }
  void display_size(std::uint32_t* width, std::uint32_t* height) const override {
    // Headless virtual display equals the window size.
    *width = width_;
    *height = height_;
  }

  void poll_events() override {}
  std::vector<WindowEvent> drain_events() override {
    std::vector<WindowEvent> out = std::move(queue_);
    queue_.clear();
    return out;
  }

  void* native_display() const override { return nullptr; }
  void* native_window() const override { return nullptr; }

  bool inject_event(const WindowEvent& event) override {
    apply_state(event);
    queue_.push_back(event);
    return true;
  }
  bool set_size(std::uint32_t width, std::uint32_t height) override {
    if (width == width_ && height == height_) {
      return true;
    }
    width_ = width;
    height_ = height;
    WindowEvent event;
    event.type = WindowEventType::Resized;
    event.width = width;
    event.height = height;
    queue_.push_back(event);
    return true;
  }
  bool set_focused(bool focused) override {
    if (focused == focused_) {
      return true;
    }
    focused_ = focused;
    WindowEvent event;
    event.type = focused ? WindowEventType::FocusGained : WindowEventType::FocusLost;
    queue_.push_back(event);
    return true;
  }
  bool set_minimized(bool minimized) override {
    if (minimized == minimized_) {
      return true;
    }
    minimized_ = minimized;
    WindowEvent event;
    event.type = minimized ? WindowEventType::Minimized : WindowEventType::Restored;
    queue_.push_back(event);
    return true;
  }
  bool set_visible(bool show) override {
    if (show == visible_) {
      return true;
    }
    const bool was_visible = visible();
    visible_ = show;
    if (!was_visible && visible()) {
      WindowEvent event;
      event.type = WindowEventType::Restored;
      queue_.push_back(event);
    }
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
  void apply_state(const WindowEvent& event) {
    switch (event.type) {
      case WindowEventType::Resized:
        width_ = event.width;
        height_ = event.height;
        break;
      case WindowEventType::FocusGained:
        focused_ = true;
        break;
      case WindowEventType::FocusLost:
        focused_ = false;
        break;
      case WindowEventType::Minimized:
        minimized_ = true;
        break;
      case WindowEventType::Restored:
        minimized_ = false;
        break;
      case WindowEventType::CloseRequested:
        close_requested_ = true;
        break;
      default:
        break;
    }
  }

  std::uint32_t width_;
  std::uint32_t height_;
  bool focused_ = true;
  bool minimized_ = false;
  bool visible_ = true;
  bool close_requested_ = false;
  std::vector<WindowEvent> queue_;
};

}  // namespace

#if defined(WF_HAVE_X11)
Result<std::unique_ptr<Window>> create_x11_window(const WindowDesc& desc);
#endif
#if defined(_WIN32)
Result<std::unique_ptr<Window>> create_win32_window(const WindowDesc& desc);
#endif

Result<std::unique_ptr<Window>> create_window(const WindowDesc& desc) {
  if (desc.width == 0 || desc.height == 0) {
    return make_error(ErrorCode::InvalidArgument, "window size must be non-zero");
  }
  switch (desc.backend) {
    case WindowBackend::Headless:
      return std::unique_ptr<Window>(std::make_unique<HeadlessWindow>(desc));
    case WindowBackend::X11:
#if defined(WF_HAVE_X11)
      return create_x11_window(desc);
#else
      return make_error(ErrorCode::Unavailable, "X11 backend not compiled in");
#endif
    case WindowBackend::Win32:
#if defined(_WIN32)
      return create_win32_window(desc);
#else
      return make_error(ErrorCode::Unavailable, "Win32 backend not compiled in");
#endif
  }
  return make_error(ErrorCode::InvalidArgument, "unknown window backend");
}

}  // namespace wf
