// Input action abstraction + touch controls logic (2026-12-25).
// Clean-room CPU software layer implementing the owner touch spec
// (docs/design/MOBILE_TOUCH_CONTROLS_SPEC.md): virtual joystick,
// touch look, action buttons, and the source-switch standard
// (touch shown by default -> WASD/keyboard hides -> touch restores).
// Game logic reads abstract actions only; keyboard/gamepad/touch
// are interchangeable sources feeding the same actions.
// NOT_VERIFIED: real-device touch, feel, platform touch events,
// rendering of the controls. No OS input is read here.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace wf::input {

struct Vec2 {
  float x = 0.0f, y = 0.0f;
};

enum class SourceKind { Keyboard, Mouse, Gamepad, Touch };
enum class ActionKind { Digital, Analog1D, Analog2D };

enum class InputError {
  None,
  DuplicateAction,
  UnknownAction,
  BindingConflict,   // same source+control already bound elsewhere
  KindMismatch,      // binding shape does not fit action kind
  InvalidConfig,
  ParseError,
};

inline const char* to_string(InputError e) {
  switch (e) {
    case InputError::None: return "None";
    case InputError::DuplicateAction: return "DuplicateAction";
    case InputError::UnknownAction: return "UnknownAction";
    case InputError::BindingConflict: return "BindingConflict";
    case InputError::KindMismatch: return "KindMismatch";
    case InputError::InvalidConfig: return "InvalidConfig";
    case InputError::ParseError: return "ParseError";
  }
  return "?";
}

inline const char* to_string(SourceKind s) {
  switch (s) {
    case SourceKind::Keyboard: return "keyboard";
    case SourceKind::Mouse: return "mouse";
    case SourceKind::Gamepad: return "gamepad";
    case SourceKind::Touch: return "touch";
  }
  return "?";
}

inline std::optional<SourceKind> source_from_string(const std::string& s) {
  if (s == "keyboard") return SourceKind::Keyboard;
  if (s == "mouse") return SourceKind::Mouse;
  if (s == "gamepad") return SourceKind::Gamepad;
  if (s == "touch") return SourceKind::Touch;
  return std::nullopt;
}

// One physical control feeding an action. Control names are stable
// strings ("W", "Space", "pad_left_y", "touch_stick", "touch_btn_jump")
// so bindings persist without depending on platform key enums.
struct Binding {
  SourceKind source = SourceKind::Keyboard;
  std::string control;
  float scale = 1.0f;  // sign/magnitude, e.g. -1 for S feeding move_y
  bool analog = false; // true: continuous value; false: digital 0/1
};

struct ActionDef {
  std::string name;
  ActionKind kind = ActionKind::Digital;
  std::vector<Binding> bindings;
};

class ActionMap {
 public:
  InputError add_action(const std::string& name, ActionKind kind) {
    if (name.empty()) return InputError::InvalidConfig;
    if (actions_.count(name)) return InputError::DuplicateAction;
    actions_[name] = ActionDef{name, kind, {}};
    return InputError::None;
  }

  // Bind a control to an action. The same source+control bound to a
  // different action is a named conflict unless allow_shared.
  InputError bind(const std::string& action, Binding b,
                  bool allow_shared = false) {
    auto it = actions_.find(action);
    if (it == actions_.end()) return InputError::UnknownAction;
    if (b.control.empty() || b.scale == 0.0f)
      return InputError::InvalidConfig;
    if (it->second.kind == ActionKind::Digital && b.analog)
      return InputError::KindMismatch;
    if (!allow_shared) {
      for (const auto& [name, def] : actions_) {
        if (name == action) continue;
        for (const auto& ob : def.bindings)
          if (ob.source == b.source && ob.control == b.control)
            return InputError::BindingConflict;
      }
    }
    it->second.bindings.push_back(std::move(b));
    return InputError::None;
  }

  // Replace all bindings of one source for an action (rebind UI).
  InputError rebind_source(const std::string& action, SourceKind source,
                           std::vector<Binding> fresh,
                           bool allow_shared = false) {
    auto it = actions_.find(action);
    if (it == actions_.end()) return InputError::UnknownAction;
    ActionMap trial = *this;
    auto& def = trial.actions_[action];
    def.bindings.erase(
        std::remove_if(def.bindings.begin(), def.bindings.end(),
                       [&](const Binding& b) { return b.source == source; }),
        def.bindings.end());
    for (auto& b : fresh) {
      b.source = source;
      InputError e = trial.bind(action, b, allow_shared);
      if (e != InputError::None) return e;  // original untouched
    }
    *this = std::move(trial);
    return InputError::None;
  }

  const ActionDef* find(const std::string& name) const {
    auto it = actions_.find(name);
    return it == actions_.end() ? nullptr : &it->second;
  }
  std::size_t size() const { return actions_.size(); }

  // Persistence: one line per binding,
  // action|kind|source|control|scale|analog  (kind d/a1/a2)
  std::string serialize() const {
    std::string out;
    for (const auto& [name, def] : actions_) {
      const char* k = def.kind == ActionKind::Digital    ? "d"
                      : def.kind == ActionKind::Analog1D ? "a1"
                                                         : "a2";
      if (def.bindings.empty()) {
        out += name + "|" + k + "|||\n";
        continue;
      }
      for (const auto& b : def.bindings) {
        out += name + "|" + k + "|" + to_string(b.source) + "|" +
               b.control + "|" + std::to_string(b.scale) + "|" +
               (b.analog ? "1" : "0") + "\n";
      }
    }
    return out;
  }

  static std::pair<std::optional<ActionMap>, InputError> deserialize(
      const std::string& text) {
    ActionMap map;
    std::size_t pos = 0;
    while (pos < text.size()) {
      std::size_t nl = text.find('\n', pos);
      std::string line = text.substr(
          pos, nl == std::string::npos ? std::string::npos : nl - pos);
      pos = nl == std::string::npos ? text.size() : nl + 1;
      if (line.empty()) continue;
      std::vector<std::string> f;
      std::size_t p = 0;
      while (true) {
        std::size_t bar = line.find('|', p);
        f.push_back(line.substr(
            p, bar == std::string::npos ? std::string::npos : bar - p));
        if (bar == std::string::npos) break;
        p = bar + 1;
      }
      if (f.size() < 2 || f[0].empty())
        return {std::nullopt, InputError::ParseError};
      ActionKind kind;
      if (f[1] == "d") kind = ActionKind::Digital;
      else if (f[1] == "a1") kind = ActionKind::Analog1D;
      else if (f[1] == "a2") kind = ActionKind::Analog2D;
      else return {std::nullopt, InputError::ParseError};
      if (!map.find(f[0])) {
        InputError e = map.add_action(f[0], kind);
        if (e != InputError::None) return {std::nullopt, e};
      } else if (map.find(f[0])->kind != kind) {
        return {std::nullopt, InputError::KindMismatch};
      }
      if (f.size() >= 6 && !f[2].empty()) {
        auto src = source_from_string(f[2]);
        if (!src || f[3].empty()) return {std::nullopt, InputError::ParseError};
        float scale;
        try {
          scale = std::stof(f[4]);
        } catch (...) {
          return {std::nullopt, InputError::ParseError};
        }
        InputError e = map.bind(f[0], Binding{*src, f[3], scale, f[5] == "1"});
        if (e != InputError::None) return {std::nullopt, e};
      }
    }
    return {map, InputError::None};
  }

 private:
  std::map<std::string, ActionDef> actions_;  // sorted: stable output
};

// Axis shaping: deadzone with rescale, response curve, sensitivity,
// invert. process(±1) == ±sensitivity (before clamp by caller).
struct AxisProcessor {
  float deadzone = 0.12f;    // [0, 0.9)
  float exponent = 1.0f;     // >0; 1 linear, >1 finer near center
  float sensitivity = 1.0f;  // >0
  bool invert = false;

  bool valid() const {
    return deadzone >= 0.0f && deadzone < 0.9f && exponent > 0.0f &&
           sensitivity > 0.0f;
  }
  float process(float v) const {
    v = std::clamp(v, -1.0f, 1.0f);
    float a = std::fabs(v);
    if (a <= deadzone) return 0.0f;
    float t = (a - deadzone) / (1.0f - deadzone);
    float shaped = std::pow(t, exponent) * sensitivity;
    float sign = v < 0.0f ? -1.0f : 1.0f;
    return sign * shaped * (invert ? -1.0f : 1.0f);
  }
  // Radial (2D) variant: deadzone on magnitude, direction preserved.
  Vec2 process2(Vec2 v) const {
    float mag = std::sqrt(v.x * v.x + v.y * v.y);
    if (mag <= deadzone || mag == 0.0f) return {0.0f, 0.0f};
    float t = std::min(mag, 1.0f);
    float shaped =
        std::pow((t - deadzone) / (1.0f - deadzone), exponent) *
        sensitivity;
    float s = shaped / mag * (invert ? -1.0f : 1.0f);
    return {v.x * s, v.y * s};
  }
};

// Virtual joystick. Fixed base or dynamic base (base jumps to the
// touch point inside its zone). Claims exactly one touch id; other
// fingers never move it. Output: normalized direction * strength,
// deadzone applied, radius clamped.
struct JoystickConfig {
  Vec2 center{120.0f, 520.0f};  // px, screen space (y down)
  float radius = 70.0f;
  float deadzone = 0.15f;        // fraction of radius
  bool dynamic_base = false;
  // Dynamic mode claim zone (left-bottom quadrant by default).
  Vec2 zone_min{0.0f, 300.0f};
  Vec2 zone_max{400.0f, 800.0f};
  float claim_slack = 1.6f;      // fixed mode: claim within radius*slack
  bool valid() const {
    return radius > 0.0f && deadzone >= 0.0f && deadzone < 0.9f &&
           claim_slack >= 1.0f;
  }
};

class VirtualJoystick {
 public:
  explicit VirtualJoystick(JoystickConfig cfg) : cfg_(cfg) {}
  bool valid() const { return cfg_.valid(); }
  bool active() const { return touch_id_.has_value(); }
  Vec2 base() const { return base_; }
  Vec2 knob() const { return knob_; }

  // Returns true if this touch was claimed.
  bool touch_down(std::int64_t id, Vec2 p) {
    if (touch_id_) return false;
    if (cfg_.dynamic_base) {
      if (p.x < cfg_.zone_min.x || p.x > cfg_.zone_max.x ||
          p.y < cfg_.zone_min.y || p.y > cfg_.zone_max.y)
        return false;
      base_ = p;
    } else {
      base_ = cfg_.center;
      if (dist(p, base_) > cfg_.radius * cfg_.claim_slack) return false;
    }
    touch_id_ = id;
    knob_ = clamp_to_radius(p);
    return true;
  }
  bool touch_move(std::int64_t id, Vec2 p) {
    if (!touch_id_ || *touch_id_ != id) return false;
    knob_ = clamp_to_radius(p);
    return true;
  }
  bool touch_up(std::int64_t id) {
    if (!touch_id_ || *touch_id_ != id) return false;
    touch_id_.reset();
    knob_ = base_;  // spring back to center: output zero
    return true;
  }
  // y up positive (screen y down flipped) to match WASD move axes.
  Vec2 output() const {
    if (!touch_id_) return {0.0f, 0.0f};
    Vec2 d{(knob_.x - base_.x) / cfg_.radius,
           -(knob_.y - base_.y) / cfg_.radius};
    float mag = std::sqrt(d.x * d.x + d.y * d.y);
    if (mag <= cfg_.deadzone) return {0.0f, 0.0f};
    float strength =
        (std::min(mag, 1.0f) - cfg_.deadzone) / (1.0f - cfg_.deadzone);
    float s = strength / mag;
    return {d.x * s, d.y * s};
  }

 private:
  static float dist(Vec2 a, Vec2 b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
  }
  Vec2 clamp_to_radius(Vec2 p) const {
    Vec2 d{p.x - base_.x, p.y - base_.y};
    float mag = std::sqrt(d.x * d.x + d.y * d.y);
    if (mag <= cfg_.radius || mag == 0.0f) return p;
    float s = cfg_.radius / mag;
    return {base_.x + d.x * s, base_.y + d.y * s};
  }
  JoystickConfig cfg_;
  Vec2 base_ = cfg_.center;
  Vec2 knob_ = cfg_.center;
  std::optional<std::int64_t> touch_id_;
};

// Touch look: drag deltas -> yaw/pitch degrees, optional smoothing
// (exponential, frame-rate independent via dt) and invert Y.
struct LookConfig {
  float deg_per_px = 0.12f;
  bool invert_y = false;
  float smoothing_tau_s = 0.0f;  // 0 = raw
  bool valid() const { return deg_per_px > 0.0f && smoothing_tau_s >= 0.0f; }
};

class TouchLook {
 public:
  explicit TouchLook(LookConfig cfg) : cfg_(cfg) {}
  bool active() const { return touch_id_.has_value(); }
  bool touch_down(std::int64_t id, Vec2 p) {
    if (touch_id_) return false;
    touch_id_ = id;
    last_ = p;
    return true;
  }
  // Accumulates pending delta; consume with take_delta(dt).
  bool touch_move(std::int64_t id, Vec2 p) {
    if (!touch_id_ || *touch_id_ != id) return false;
    pending_.x += (p.x - last_.x) * cfg_.deg_per_px;
    pending_.y += (p.y - last_.y) * cfg_.deg_per_px *
                  (cfg_.invert_y ? -1.0f : 1.0f);
    last_ = p;
    return true;
  }
  bool touch_up(std::int64_t id) {
    if (!touch_id_ || *touch_id_ != id) return false;
    touch_id_.reset();
    return true;
  }
  // Returns {yaw_deg, pitch_deg} for this frame. With smoothing the
  // remainder carries over (no angle lost, only delayed).
  Vec2 take_delta(float dt_s) {
    if (cfg_.smoothing_tau_s <= 0.0f || dt_s <= 0.0f) {
      Vec2 out = pending_;
      pending_ = {0.0f, 0.0f};
      return out;
    }
    float k = 1.0f - std::exp(-dt_s / cfg_.smoothing_tau_s);
    Vec2 out{pending_.x * k, pending_.y * k};
    pending_.x -= out.x;
    pending_.y -= out.y;
    return out;
  }

 private:
  LookConfig cfg_;
  std::optional<std::int64_t> touch_id_;
  Vec2 last_{};
  Vec2 pending_{};
};

// Touch action button: press / hold / long-press / tap / double-tap
//判定 with caller-supplied timestamps (seconds, monotonic).
struct ButtonConfig {
  Vec2 center{1050.0f, 560.0f};
  float radius = 44.0f;
  float long_press_s = 0.45f;
  float double_tap_window_s = 0.32f;
  float tap_max_s = 0.30f;
  bool valid() const {
    return radius > 0.0f && long_press_s > 0.0f &&
           double_tap_window_s > 0.0f && tap_max_s > 0.0f;
  }
};

struct ButtonEvents {
  bool pressed = false;       // went down this call
  bool released = false;      // went up this call
  bool long_pressed = false;  // crossed long-press threshold (once)
  bool tapped = false;        // short press released
  bool double_tapped = false; // second tap inside window
};

class TouchButton {
 public:
  explicit TouchButton(ButtonConfig cfg) : cfg_(cfg) {}
  bool down() const { return touch_id_.has_value(); }

  ButtonEvents touch_down(std::int64_t id, Vec2 p, double now_s) {
    ButtonEvents ev;
    if (touch_id_) return ev;
    float dx = p.x - cfg_.center.x, dy = p.y - cfg_.center.y;
    if (dx * dx + dy * dy > cfg_.radius * cfg_.radius) return ev;
    touch_id_ = id;
    down_since_ = now_s;
    long_fired_ = false;
    ev.pressed = true;
    return ev;
  }
  // Poll while held for long-press.
  ButtonEvents poll(double now_s) {
    ButtonEvents ev;
    if (touch_id_ && !long_fired_ &&
        now_s - down_since_ >= cfg_.long_press_s) {
      long_fired_ = true;
      ev.long_pressed = true;
    }
    return ev;
  }
  ButtonEvents touch_up(std::int64_t id, double now_s) {
    ButtonEvents ev;
    if (!touch_id_ || *touch_id_ != id) return ev;
    touch_id_.reset();
    ev.released = true;
    double held = now_s - down_since_;
    if (!long_fired_ && held >= cfg_.long_press_s) {
      ev.long_pressed = true;
      long_fired_ = true;
    }
    if (held <= cfg_.tap_max_s && !long_fired_) {
      ev.tapped = true;
      if (last_tap_release_ &&
          now_s - *last_tap_release_ <= cfg_.double_tap_window_s) {
        ev.double_tapped = true;
        last_tap_release_.reset();
      } else {
        last_tap_release_ = now_s;
      }
    }
    return ev;
  }

 private:
  ButtonConfig cfg_;
  std::optional<std::int64_t> touch_id_;
  double down_since_ = 0.0;
  bool long_fired_ = false;
  std::optional<double> last_tap_release_;
};

// Owner source-switch standard: touch controls visible by default;
// keyboard (WASD etc.) or gamepad activity hides them; next touch
// restores. Last active source wins; switching never zeroes the
// current move vector (no input loss / direction jump).
enum class ActiveSource { Touch, KeyboardMouse, Gamepad };

struct SwitchEvent {
  ActiveSource from;
  ActiveSource to;
  double at_s;
};

class SourceSwitcher {
 public:
  explicit SourceSwitcher(bool touch_capable = true)
      : touch_capable_(touch_capable),
        active_(touch_capable ? ActiveSource::Touch
                              : ActiveSource::KeyboardMouse) {}

  ActiveSource active() const { return active_; }
  bool touch_controls_visible() const {
    return touch_capable_ && active_ == ActiveSource::Touch;
  }
  void set_move(Vec2 v) { move_ = v; }
  Vec2 move() const { return move_; }
  const std::vector<SwitchEvent>& events() const { return events_; }

  void on_touch_activity(double now_s) {
    if (touch_capable_) switch_to(ActiveSource::Touch, now_s);
  }
  void on_keyboard_activity(double now_s) {
    switch_to(ActiveSource::KeyboardMouse, now_s);
  }
  void on_mouse_activity(double now_s) {
    switch_to(ActiveSource::KeyboardMouse, now_s);
  }
  void on_gamepad_activity(double now_s) {
    switch_to(ActiveSource::Gamepad, now_s);
  }

 private:
  void switch_to(ActiveSource to, double now_s) {
    if (to == active_) return;
    events_.push_back(SwitchEvent{active_, to, now_s});
    active_ = to;
    // move_ intentionally preserved across the switch.
  }
  bool touch_capable_;
  ActiveSource active_;
  Vec2 move_{};
  std::vector<SwitchEvent> events_;
};

// Per-frame action values aggregated from every source. Digital:
// OR of bindings. Analog1D: strongest-magnitude binding wins.
// Analog2D: strongest-magnitude vector wins (stick vs WASD pair is
// fed as one vector by the caller). Game reads only this.
class ActionState {
 public:
  void set_digital(const std::string& action, bool v) {
    digital_[action] = digital_[action] || v;
  }
  void set_analog1d(const std::string& action, float v) {
    auto it = analog1d_.find(action);
    if (it == analog1d_.end() || std::fabs(v) > std::fabs(it->second))
      analog1d_[action] = v;
  }
  void set_analog2d(const std::string& action, Vec2 v) {
    auto it = analog2d_.find(action);
    float mag = v.x * v.x + v.y * v.y;
    if (it == analog2d_.end() ||
        mag > it->second.x * it->second.x + it->second.y * it->second.y)
      analog2d_[action] = v;
  }
  bool digital(const std::string& action) const {
    auto it = digital_.find(action);
    return it != digital_.end() && it->second;
  }
  float analog1d(const std::string& action) const {
    auto it = analog1d_.find(action);
    return it == analog1d_.end() ? 0.0f : it->second;
  }
  Vec2 analog2d(const std::string& action) const {
    auto it = analog2d_.find(action);
    return it == analog2d_.end() ? Vec2{} : it->second;
  }
  void clear_frame() {
    digital_.clear();
    analog1d_.clear();
    analog2d_.clear();
  }

 private:
  std::map<std::string, bool> digital_;
  std::map<std::string, float> analog1d_;
  std::map<std::string, Vec2> analog2d_;
};

// Default action set matching the spec example (move/look/jump...)
// with keyboard+gamepad+touch all bound to the same actions.
inline ActionMap default_action_map() {
  ActionMap m;
  m.add_action("move", ActionKind::Analog2D);
  m.bind("move", {SourceKind::Keyboard, "wasd", 1.0f, true});
  m.bind("move", {SourceKind::Gamepad, "pad_left_stick", 1.0f, true});
  m.bind("move", {SourceKind::Touch, "touch_stick", 1.0f, true});
  m.add_action("look", ActionKind::Analog2D);
  m.bind("look", {SourceKind::Mouse, "mouse_delta", 1.0f, true});
  m.bind("look", {SourceKind::Gamepad, "pad_right_stick", 1.0f, true});
  m.bind("look", {SourceKind::Touch, "touch_drag", 1.0f, true});
  m.add_action("jump", ActionKind::Digital);
  m.bind("jump", {SourceKind::Keyboard, "Space", 1.0f, false});
  m.bind("jump", {SourceKind::Gamepad, "pad_a", 1.0f, false});
  m.bind("jump", {SourceKind::Touch, "touch_btn_jump", 1.0f, false});
  m.add_action("interact", ActionKind::Digital);
  m.bind("interact", {SourceKind::Keyboard, "E", 1.0f, false});
  m.bind("interact", {SourceKind::Gamepad, "pad_x", 1.0f, false});
  m.bind("interact", {SourceKind::Touch, "touch_btn_interact", 1.0f, false});
  return m;
}

}  // namespace wf::input
