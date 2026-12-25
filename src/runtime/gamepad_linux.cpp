#include "weftforge/runtime/game_ui.h"

#if defined(__linux__)
#include <fcntl.h>
#include <unistd.h>

#include <cstdint>
#endif

namespace wf::runtime {

LinuxJoystickSource::LinuxJoystickSource(std::string path) : path_(std::move(path)) {
#if defined(__linux__)
  fd_ = ::open(path_.c_str(), O_RDONLY | O_NONBLOCK);
#endif
}

LinuxJoystickSource::~LinuxJoystickSource() {
#if defined(__linux__)
  if (fd_ >= 0) ::close(fd_);
#endif
}

bool LinuxJoystickSource::poll(GamepadState& out) {
#if defined(__linux__)
  if (fd_ < 0) {
    fd_ = ::open(path_.c_str(), O_RDONLY | O_NONBLOCK);  // hot-plug retry
    if (fd_ < 0) {
      out = GamepadState{};
      return false;
    }
  }
  struct JsEvent {
    std::uint32_t time_ms;
    std::int16_t value;
    std::uint8_t type;
    std::uint8_t number;
  };
  JsEvent event{};
  bool any = false;
  while (::read(fd_, &event, sizeof(event)) == static_cast<ssize_t>(sizeof(event))) {
    any = true;
    const std::uint8_t type = event.type & 0x7F;  // strip init flag
    if (type == 1 && event.number < 16) {          // button
      state_.buttons[event.number] = event.value != 0;
    } else if (type == 2 && event.number < 8) {    // axis
      state_.axes[event.number] = static_cast<float>(event.value) / 32767.0f;
    }
  }
  (void)any;
  state_.connected = true;
  out = state_;
  return true;
#else
  out = GamepadState{};
  return false;
#endif
}

}  // namespace wf::runtime
