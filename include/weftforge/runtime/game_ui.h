#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/platform/window.h"
#include "weftforge/runtime/ui_renderer.h"
#include "weftforge/world/time_system.h"

namespace wf::runtime {

// --- Settings ---------------------------------------------------------------

enum class MoveAction { Forward = 0, Back = 1, Left = 2, Right = 3 };

struct GameSettings {
  double game_speed = 12.0;  // WEFT TIME default rate (5 min = 1 hour)
  int master_volume = 80;    // 0..100
  bool subtitles = true;
  double ui_scale = 1.0;
  double resolution_scale = 1.0;
  bool vsync = true;
  KeyCode bindings[4] = {KeyCode::W, KeyCode::S, KeyCode::A, KeyCode::D};
};

// Persists settings as JSON (atomic write). Load returns defaults on
// a missing file; a corrupt file yields defaults plus a named
// warning in `warning` (never a crash or partial settings).
Status save_settings(const GameSettings& settings, const std::string& path);
GameSettings load_settings(const std::string& path, std::string* warning = nullptr);

std::string key_name(KeyCode key);
const char* move_action_name(MoveAction action);

// --- Input ------------------------------------------------------------------

struct GamepadState {
  bool connected = false;
  bool buttons[16] = {};
  float axes[8] = {};
};

// Gamepad source abstraction: the game polls one source per frame.
// LinuxJoystickSource reads /dev/input/js* (real code; runtime
// verification needs a physical device, absent in CI).
class GamepadSource {
 public:
  virtual ~GamepadSource() = default;
  virtual bool poll(GamepadState& out) = 0;
};

class InjectedGamepadSource : public GamepadSource {
 public:
  void set_state(const GamepadState& state) { state_ = state; }
  bool poll(GamepadState& out) override {
    out = state_;
    return state_.connected;
  }

 private:
  GamepadState state_;
};

class LinuxJoystickSource : public GamepadSource {
 public:
  explicit LinuxJoystickSource(std::string path = "/dev/input/js0");
  ~LinuxJoystickSource() override;
  bool poll(GamepadState& out) override;

 private:
  std::string path_;
  int fd_ = -1;
  GamepadState state_;
};

// One frame of menu input (edge-triggered booleans).
struct UiInputFrame {
  bool up = false;
  bool down = false;
  bool left = false;
  bool right = false;
  bool confirm = false;
  bool cancel = false;
  bool pause_toggle = false;
  bool mouse_active = false;
  float mouse_x = 0.0f;
  float mouse_y = 0.0f;
  bool mouse_click = false;
};

// Maps keyboard/mouse state + gamepad state to menu input with edge
// detection (held keys do not repeat).
class InputMapper {
 public:
  UiInputFrame map(const InputState& state, const GamepadState& pad);

 private:
  bool prev_keys_[64] = {};
  bool prev_buttons_[16] = {};
  bool prev_mouse_left_ = false;
  bool prev_stick_up_ = false;
  bool prev_stick_down_ = false;
  bool prev_stick_left_ = false;
  bool prev_stick_right_ = false;
};

// --- Game UI state machine ----------------------------------------------------

enum class Screen { Title, Playing, Pause, Settings, Controls };

// Pause policy: single-player ESC pauses the Game, Simulation,
// Animation and Cinematic clocks (Audio stays real-rate so menu
// audio works; Network keeps running). Online play never pauses the
// world clocks; the menu overlays the live world.
enum class PausePolicy { SinglePlayerPause, OnlineNoPause };

struct GameUiCallbacks {
  std::function<Status()> on_save;
  std::function<Status()> on_load;
  std::function<void()> on_start;
  std::function<void()> on_quit_to_title;
  std::function<void()> on_quit;
};

struct MenuItemRect {
  float x = 0.0f;
  float y = 0.0f;
  float w = 0.0f;
  float h = 0.0f;
};

struct UiLayout {
  float panel_x = 0.0f;
  float panel_y = 0.0f;
  float panel_w = 0.0f;
  float panel_h = 0.0f;
  std::vector<MenuItemRect> items;
};

// The standard game UI: title screen, ESC pause menu (Continue /
// Save / Load / Settings / Controls / Quit), settings with
// persistence, and control rebinding. Rendered through UiRenderer
// in the UI layer only.
class GameUi {
 public:
  void set_callbacks(GameUiCallbacks callbacks) { callbacks_ = std::move(callbacks); }
  void set_pause_policy(PausePolicy policy) { policy_ = policy; }
  void set_settings_path(std::string path) { settings_path_ = std::move(path); }
  void set_settings(const GameSettings& settings) { settings_ = settings; }
  const GameSettings& settings() const { return settings_; }

  Screen screen() const { return screen_; }
  int selection() const { return selection_; }
  bool quit_requested() const { return quit_requested_; }
  bool capturing_key() const { return capture_action_ >= 0; }
  const std::string& message() const { return message_; }
  bool world_paused() const { return paused_applied_; }

  std::vector<std::string> item_labels() const;
  UiLayout compute_layout(float width, float height) const;

  // Advances the UI one frame. `time` is the world clock system the
  // pause policy and game-speed setting act on.
  void update(const UiInputFrame& input, world::TimeSystem& time, float width, float height);
  // Key-press edge for control rebinding (ignored unless capturing).
  void update_key(KeyCode key);

  void draw(UiRenderer& ui, float width, float height) const;

  // Applies the pause policy to the clock domains.
  void apply_pause(world::TimeSystem& time, bool paused);
  // Applies settings.game_speed to the Game clock (smooth ramp).
  void apply_game_speed(world::TimeSystem& time);

 private:
  void enter_screen(Screen screen, world::TimeSystem& time);
  void activate_selection(world::TimeSystem& time);
  void adjust_setting(int direction, world::TimeSystem& time);
  void persist_settings();

  GameUiCallbacks callbacks_;
  PausePolicy policy_ = PausePolicy::SinglePlayerPause;
  GameSettings settings_;
  std::string settings_path_;
  Screen screen_ = Screen::Title;
  Screen settings_return_ = Screen::Title;
  int selection_ = 0;
  int capture_action_ = -1;
  bool paused_applied_ = false;
  bool quit_requested_ = false;
  std::string message_;
};

}  // namespace wf::runtime
