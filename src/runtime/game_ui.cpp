#include "weftforge/runtime/game_ui.h"

#include <algorithm>
#include <cmath>

#include "nlohmann/json.hpp"
#include "weftforge/core/filesystem.h"

namespace wf::runtime {
namespace {

using world::ClockDomain;

constexpr double kSpeedSteps[] = {1.0, 4.0, 12.0, 60.0};
constexpr double kUiScaleSteps[] = {0.8, 1.0, 1.25, 1.5};
constexpr double kResolutionSteps[] = {0.5, 0.75, 1.0};

int nearest_step(const double* steps, int count, double value) {
  int best = 0;
  for (int i = 1; i < count; ++i) {
    if (std::abs(steps[i] - value) < std::abs(steps[best] - value)) best = i;
  }
  return best;
}

double cycle_step(const double* steps, int count, double value, int direction) {
  int index = nearest_step(steps, count, value) + direction;
  index = std::clamp(index, 0, count - 1);
  return steps[index];
}

std::string format_speed(double speed) {
  if (speed == std::floor(speed)) return std::to_string(static_cast<int>(speed)) + "x";
  return std::to_string(speed) + "x";
}

std::string format_percent(double value) {
  return std::to_string(static_cast<int>(std::round(value * 100.0))) + "%";
}

}  // namespace

std::string key_name(KeyCode key) {
  switch (key) {
    case KeyCode::Unknown: return "Unknown";
    case KeyCode::Escape: return "Esc";
    case KeyCode::Space: return "Space";
    case KeyCode::W: return "W";
    case KeyCode::A: return "A";
    case KeyCode::S: return "S";
    case KeyCode::D: return "D";
    case KeyCode::Q: return "Q";
    case KeyCode::E: return "E";
    case KeyCode::R: return "R";
    case KeyCode::F: return "F";
    case KeyCode::ArrowUp: return "Up";
    case KeyCode::ArrowDown: return "Down";
    case KeyCode::ArrowLeft: return "Left";
    case KeyCode::ArrowRight: return "Right";
    case KeyCode::Digit1: return "1";
    case KeyCode::Digit2: return "2";
    case KeyCode::Digit3: return "3";
    case KeyCode::Digit4: return "4";
    case KeyCode::Digit5: return "5";
    case KeyCode::Digit6: return "6";
    case KeyCode::Digit7: return "7";
    case KeyCode::Digit8: return "8";
    case KeyCode::Digit9: return "9";
    case KeyCode::Digit0: return "0";
    case KeyCode::Control: return "Ctrl";
    case KeyCode::Shift: return "Shift";
    case KeyCode::Alt: return "Alt";
    case KeyCode::Z: return "Z";
    case KeyCode::Y: return "Y";
    case KeyCode::X: return "X";
    case KeyCode::C: return "C";
    case KeyCode::V: return "V";
    case KeyCode::Delete: return "Del";
    case KeyCode::Backspace: return "Backspace";
    case KeyCode::Enter: return "Enter";
    case KeyCode::Tab: return "Tab";
    case KeyCode::I: return "I";
    case KeyCode::L: return "L";
    case KeyCode::N: return "N";
    case KeyCode::O: return "O";
    case KeyCode::P: return "P";
    case KeyCode::H: return "H";
    case KeyCode::F2: return "F2";
    case KeyCode::F4: return "F4";
    case KeyCode::F7: return "F7";
    case KeyCode::Super: return "Super";
  }
  return "Unknown";
}

const char* move_action_name(MoveAction action) {
  switch (action) {
    case MoveAction::Forward: return "Move Forward";
    case MoveAction::Back: return "Move Back";
    case MoveAction::Left: return "Move Left";
    case MoveAction::Right: return "Move Right";
  }
  return "Move";
}

Status save_settings(const GameSettings& settings, const std::string& path) {
  nlohmann::json json;
  json["version"] = 1;
  json["game_speed"] = settings.game_speed;
  json["master_volume"] = settings.master_volume;
  json["subtitles"] = settings.subtitles;
  json["ui_scale"] = settings.ui_scale;
  json["resolution_scale"] = settings.resolution_scale;
  json["vsync"] = settings.vsync;
  json["bindings"] = {static_cast<int>(settings.bindings[0]), static_cast<int>(settings.bindings[1]),
                      static_cast<int>(settings.bindings[2]), static_cast<int>(settings.bindings[3])};
  return fs::write_text_file_atomic(path, json.dump(2));
}

GameSettings load_settings(const std::string& path, std::string* warning) {
  GameSettings settings;
  auto text = fs::read_text_file(path);
  if (!text.ok()) {
    return settings;  // missing file: defaults, no warning
  }
  try {
    const nlohmann::json json = nlohmann::json::parse(text.value());
    if (!json.is_object() || json.value("version", 0) != 1) {
      if (warning) *warning = "settings file has unsupported version; defaults applied";
      return settings;
    }
    settings.game_speed = json.value("game_speed", settings.game_speed);
    settings.master_volume = std::clamp(json.value("master_volume", settings.master_volume), 0, 100);
    settings.subtitles = json.value("subtitles", settings.subtitles);
    settings.ui_scale = json.value("ui_scale", settings.ui_scale);
    settings.resolution_scale = json.value("resolution_scale", settings.resolution_scale);
    settings.vsync = json.value("vsync", settings.vsync);
    if (json.contains("bindings") && json["bindings"].is_array() && json["bindings"].size() == 4) {
      for (int i = 0; i < 4; ++i) {
        const int code = json["bindings"][static_cast<std::size_t>(i)].get<int>();
        if (code >= 0 && code < 64) settings.bindings[i] = static_cast<KeyCode>(code);
      }
    }
    settings.game_speed = cycle_step(kSpeedSteps, 4, settings.game_speed, 0);
    settings.ui_scale = cycle_step(kUiScaleSteps, 4, settings.ui_scale, 0);
    settings.resolution_scale = cycle_step(kResolutionSteps, 3, settings.resolution_scale, 0);
  } catch (const std::exception& e) {
    if (warning) *warning = std::string("settings file corrupt (") + e.what() + "); defaults applied";
    return GameSettings{};
  }
  return settings;
}

// --- InputMapper --------------------------------------------------------------

UiInputFrame InputMapper::map(const InputState& state, const GamepadState& pad) {
  UiInputFrame out;
  auto key_edge = [&](KeyCode key) {
    const std::size_t idx = static_cast<std::size_t>(key);
    const bool now = state.key_down(key);
    const bool edge = now && !prev_keys_[idx];
    prev_keys_[idx] = now;
    return edge;
  };
  auto button_edge = [&](int button) {
    const bool now = pad.connected && pad.buttons[button];
    const bool edge = now && !prev_buttons_[button];
    prev_buttons_[button] = now;
    return edge;
  };
  auto stick_edge = [&](bool now, bool& prev) {
    const bool edge = now && !prev;
    prev = now;
    return edge;
  };

  out.up = key_edge(KeyCode::ArrowUp) || key_edge(KeyCode::W) || button_edge(12) ||
           stick_edge(pad.connected && pad.axes[1] < -0.5f, prev_stick_up_);
  out.down = key_edge(KeyCode::ArrowDown) || key_edge(KeyCode::S) || button_edge(13) ||
             stick_edge(pad.connected && pad.axes[1] > 0.5f, prev_stick_down_);
  out.left = key_edge(KeyCode::ArrowLeft) || key_edge(KeyCode::A) || button_edge(14) ||
             stick_edge(pad.connected && pad.axes[0] < -0.5f, prev_stick_left_);
  out.right = key_edge(KeyCode::ArrowRight) || key_edge(KeyCode::D) || button_edge(15) ||
              stick_edge(pad.connected && pad.axes[0] > 0.5f, prev_stick_right_);
  out.confirm = key_edge(KeyCode::Enter) || key_edge(KeyCode::Space) || button_edge(0);
  const bool escape = key_edge(KeyCode::Escape);
  out.cancel = escape || button_edge(1);
  out.pause_toggle = escape || button_edge(7);
  out.mouse_active = true;
  out.mouse_x = state.mouse_x;
  out.mouse_y = state.mouse_y;
  out.mouse_click = state.mouse_left && !prev_mouse_left_;
  prev_mouse_left_ = state.mouse_left;
  return out;
}

// --- GameUi -------------------------------------------------------------------

std::vector<std::string> GameUi::item_labels() const {
  switch (screen_) {
    case Screen::Title:
      return {"Start Game", "Settings", "Quit"};
    case Screen::Pause:
      return {"Continue", "Save Game", "Load Game", "Settings", "Controls", "Quit to Title"};
    case Screen::Settings:
      return {"Game Speed: " + format_speed(settings_.game_speed),
              "Master Volume: " + std::to_string(settings_.master_volume),
              std::string("Subtitles: ") + (settings_.subtitles ? "On" : "Off"),
              "UI Scale: " + format_percent(settings_.ui_scale),
              "Resolution Scale: " + format_percent(settings_.resolution_scale),
              std::string("VSync: ") + (settings_.vsync ? "On" : "Off"),
              "Back"};
    case Screen::Controls: {
      std::vector<std::string> items;
      for (int i = 0; i < 4; ++i) {
        std::string label = std::string(move_action_name(static_cast<MoveAction>(i))) + ": " +
                            key_name(settings_.bindings[i]);
        if (capture_action_ == i) label += "  (press a key...)";
        items.push_back(label);
      }
      items.push_back("Back");
      return items;
    }
    case Screen::Playing:
      return {};
  }
  return {};
}

UiLayout GameUi::compute_layout(float width, float height) const {
  UiLayout layout;
  const float scale = static_cast<float>(settings_.ui_scale);
  const int count = static_cast<int>(item_labels().size());
  const float item_h = 34.0f * scale;
  const float gap = 6.0f * scale;
  layout.panel_w = std::min(width * 0.6f, 460.0f * scale);
  layout.panel_h = 110.0f * scale + static_cast<float>(count) * (item_h + gap);
  layout.panel_x = (width - layout.panel_w) * 0.5f;
  layout.panel_y = (height - layout.panel_h) * 0.5f;
  const float items_x = layout.panel_x + 24.0f * scale;
  const float items_w = layout.panel_w - 48.0f * scale;
  float y = layout.panel_y + 84.0f * scale;
  for (int i = 0; i < count; ++i) {
    layout.items.push_back({items_x, y, items_w, item_h});
    y += item_h + gap;
  }
  return layout;
}

void GameUi::apply_pause(world::TimeSystem& time, bool paused) {
  paused_applied_ = paused && policy_ == PausePolicy::SinglePlayerPause;
  if (policy_ != PausePolicy::SinglePlayerPause) return;
  (void)time.set_paused(ClockDomain::Game, paused);
  (void)time.set_paused(ClockDomain::Simulation, paused);
  (void)time.set_paused(ClockDomain::Animation, paused);
  (void)time.set_paused(ClockDomain::Cinematic, paused);
  // Audio clock stays real-rate (menu audio); Network keeps running.
}

void GameUi::apply_game_speed(world::TimeSystem& time) {
  (void)time.set_rate(ClockDomain::Game, settings_.game_speed, 0.5);
}

void GameUi::persist_settings() {
  if (!settings_path_.empty()) {
    (void)save_settings(settings_, settings_path_);
  }
}

void GameUi::enter_screen(Screen screen, world::TimeSystem& time) {
  screen_ = screen;
  selection_ = 0;
  capture_action_ = -1;
  if (screen == Screen::Pause) {
    apply_pause(time, true);
  } else if (screen == Screen::Playing || screen == Screen::Title) {
    apply_pause(time, false);
  }
}

void GameUi::adjust_setting(int direction, world::TimeSystem& time) {
  switch (selection_) {
    case 0:
      settings_.game_speed = cycle_step(kSpeedSteps, 4, settings_.game_speed, direction);
      apply_game_speed(time);
      break;
    case 1:
      settings_.master_volume = std::clamp(settings_.master_volume + direction * 5, 0, 100);
      break;
    case 2:
      settings_.subtitles = !settings_.subtitles;
      break;
    case 3:
      settings_.ui_scale = cycle_step(kUiScaleSteps, 4, settings_.ui_scale, direction);
      break;
    case 4:
      settings_.resolution_scale = cycle_step(kResolutionSteps, 3, settings_.resolution_scale, direction);
      break;
    case 5:
      settings_.vsync = !settings_.vsync;
      break;
    default:
      break;
  }
}

void GameUi::activate_selection(world::TimeSystem& time) {
  switch (screen_) {
    case Screen::Title:
      if (selection_ == 0) {
        if (callbacks_.on_start) callbacks_.on_start();
        enter_screen(Screen::Playing, time);
        apply_game_speed(time);
      } else if (selection_ == 1) {
        settings_return_ = Screen::Title;
        enter_screen(Screen::Settings, time);
      } else if (selection_ == 2) {
        quit_requested_ = true;
        if (callbacks_.on_quit) callbacks_.on_quit();
      }
      break;
    case Screen::Pause:
      if (selection_ == 0) {
        enter_screen(Screen::Playing, time);
      } else if (selection_ == 1) {
        if (callbacks_.on_save) {
          Status status = callbacks_.on_save();
          message_ = status.ok() ? "Game saved." : "Save failed: " + status.error().message;
        }
      } else if (selection_ == 2) {
        if (callbacks_.on_load) {
          Status status = callbacks_.on_load();
          message_ = status.ok() ? "Game loaded." : "Load failed: " + status.error().message;
        }
      } else if (selection_ == 3) {
        settings_return_ = Screen::Pause;
        enter_screen(Screen::Settings, time);
      } else if (selection_ == 4) {
        enter_screen(Screen::Controls, time);
      } else if (selection_ == 5) {
        if (callbacks_.on_quit_to_title) callbacks_.on_quit_to_title();
        enter_screen(Screen::Title, time);
      }
      break;
    case Screen::Settings:
      if (selection_ == 6) {
        persist_settings();
        enter_screen(settings_return_, time);
      } else {
        adjust_setting(1, time);
      }
      break;
    case Screen::Controls:
      if (selection_ < 4) {
        capture_action_ = selection_;
      } else {
        persist_settings();
        enter_screen(Screen::Pause, time);
      }
      break;
    case Screen::Playing:
      break;
  }
}

void GameUi::update(const UiInputFrame& input, world::TimeSystem& time, float width,
                    float height) {
  if (screen_ == Screen::Playing) {
    if (input.pause_toggle) {
      message_.clear();
      enter_screen(Screen::Pause, time);
    }
    return;
  }
  if (capture_action_ >= 0) {
    if (input.cancel) capture_action_ = -1;
    return;
  }
  const int count = static_cast<int>(item_labels().size());
  if (count == 0) return;

  if (input.mouse_active) {
    const UiLayout layout = compute_layout(width, height);
    for (int i = 0; i < count; ++i) {
      const MenuItemRect& rect = layout.items[static_cast<std::size_t>(i)];
      if (input.mouse_x >= rect.x && input.mouse_x < rect.x + rect.w && input.mouse_y >= rect.y &&
          input.mouse_y < rect.y + rect.h) {
        selection_ = i;
        if (input.mouse_click) {
          activate_selection(time);
          return;
        }
      }
    }
  }
  if (input.up) selection_ = (selection_ + count - 1) % count;
  if (input.down) selection_ = (selection_ + 1) % count;
  if (screen_ == Screen::Settings) {
    if (input.left) adjust_setting(-1, time);
    if (input.right) adjust_setting(1, time);
  }
  if (input.confirm) {
    activate_selection(time);
    return;
  }
  if (input.cancel || input.pause_toggle) {
    if (screen_ == Screen::Pause) {
      enter_screen(Screen::Playing, time);
    } else if (screen_ == Screen::Settings) {
      persist_settings();
      enter_screen(settings_return_, time);
    } else if (screen_ == Screen::Controls) {
      persist_settings();
      enter_screen(Screen::Pause, time);
    }
  }
}

void GameUi::update_key(KeyCode key) {
  if (capture_action_ < 0) return;
  if (key == KeyCode::Escape) {
    capture_action_ = -1;
    return;
  }
  settings_.bindings[capture_action_] = key;
  capture_action_ = -1;
  persist_settings();
}

void GameUi::draw(UiRenderer& ui, float width, float height) const {
  if (screen_ == Screen::Playing) {
    // Minimal HUD hint in the UI layer (hidden from world captures).
    ui.text(12.0f, height - 22.0f, "ESC: Menu", 1.5f * static_cast<float>(settings_.ui_scale),
            {0.85f, 0.9f, 1.0f, 0.85f});
    return;
  }
  const float scale = static_cast<float>(settings_.ui_scale);
  ui.rect(0.0f, 0.0f, width, height, {0.02f, 0.03f, 0.05f, 0.55f});
  const UiLayout layout = compute_layout(width, height);
  ui.rect(layout.panel_x, layout.panel_y, layout.panel_w, layout.panel_h, {0.07f, 0.09f, 0.13f, 0.96f});
  ui.rect(layout.panel_x, layout.panel_y, layout.panel_w, 3.0f * scale, {0.25f, 0.75f, 1.0f, 1.0f});

  const char* title = screen_ == Screen::Title      ? "WEFTFORGE"
                      : screen_ == Screen::Pause    ? "Paused"
                      : screen_ == Screen::Settings ? "Settings"
                                                    : "Controls";
  const float title_scale = 3.0f * scale;
  const float title_x = layout.panel_x + (layout.panel_w - ui.text_width(title, title_scale)) * 0.5f;
  ui.text(title_x, layout.panel_y + 22.0f * scale, title, title_scale, {0.92f, 0.96f, 1.0f, 1.0f});

  const std::vector<std::string> labels = item_labels();
  const float text_scale = 2.0f * scale;
  for (std::size_t i = 0; i < labels.size(); ++i) {
    const MenuItemRect& rect = layout.items[i];
    if (static_cast<int>(i) == selection_) {
      ui.rect(rect.x, rect.y, rect.w, rect.h, {0.25f, 0.75f, 1.0f, 0.9f});
    } else {
      ui.rect(rect.x, rect.y, rect.w, rect.h, {0.13f, 0.16f, 0.22f, 0.9f});
    }
    const float text_x = rect.x + (rect.w - ui.text_width(labels[i], text_scale)) * 0.5f;
    const float text_y = rect.y + (rect.h - ui.line_height(text_scale)) * 0.5f;
    ui.text(text_x, text_y, labels[i], text_scale, {0.95f, 0.97f, 1.0f, 1.0f});
  }
  if (!message_.empty() && screen_ == Screen::Pause) {
    const float msg_scale = 1.5f * scale;
    const float msg_x = layout.panel_x + (layout.panel_w - ui.text_width(message_, msg_scale)) * 0.5f;
    ui.text(msg_x, layout.panel_y + layout.panel_h - 26.0f * scale, message_, msg_scale,
            {1.0f, 0.9f, 0.55f, 1.0f});
  }
  if (screen_ == Screen::Title) {
    const float hint_scale = 1.5f * scale;
    const std::string hint = "Arrow keys / mouse / gamepad to navigate";
    ui.text((width - ui.text_width(hint, hint_scale)) * 0.5f, height - 30.0f * scale, hint,
            hint_scale, {0.7f, 0.78f, 0.9f, 0.9f});
  }
}

}  // namespace wf::runtime
