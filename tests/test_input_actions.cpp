// Input abstraction + touch logic tests (2026-12-25).
// Synthetic touch sequences only; real-device touch/feel
// NOT_VERIFIED. Spec: docs/design/MOBILE_TOUCH_CONTROLS_SPEC.md.
#include "catch_amalgamated.hpp"

#include <cmath>

#include "weftforge/framework/input_actions.h"

using namespace wf::input;

namespace {
bool near(float a, float b, float eps = 1e-4f) {
  return std::fabs(a - b) <= eps;
}
}  // namespace

TEST_CASE("action map multi-source, conflict, rebind, persistence",
          "[input]") {
  ActionMap m = default_action_map();
  REQUIRE(m.find("move") != nullptr);
  REQUIRE(m.find("move")->bindings.size() == 3);  // kb+pad+touch
  REQUIRE(m.add_action("move", ActionKind::Digital) ==
          InputError::DuplicateAction);
  REQUIRE(m.bind("nope", {SourceKind::Keyboard, "Q", 1.0f, false}) ==
          InputError::UnknownAction);
  // Space already feeds jump: binding it to interact conflicts.
  REQUIRE(m.bind("interact", {SourceKind::Keyboard, "Space", 1.0f, false}) ==
          InputError::BindingConflict);
  REQUIRE(m.bind("interact", {SourceKind::Keyboard, "Space", 1.0f, false},
                 true) == InputError::None);
  // Analog binding onto digital action is a kind mismatch.
  REQUIRE(m.bind("jump", {SourceKind::Gamepad, "pad_rt", 1.0f, true}) ==
          InputError::KindMismatch);
  // Rebind keyboard jump Space->F; conflict rebind leaves map intact.
  REQUIRE(m.rebind_source("jump", SourceKind::Keyboard,
                          {{SourceKind::Keyboard, "F", 1.0f, false}}) ==
          InputError::None);
  bool has_f = false, has_space = false;
  for (const auto& b : m.find("jump")->bindings) {
    if (b.control == "F") has_f = true;
    if (b.control == "Space") has_space = true;
  }
  REQUIRE(has_f);
  REQUIRE(!has_space);
  REQUIRE(m.rebind_source("jump", SourceKind::Keyboard,
                          {{SourceKind::Keyboard, "E", 1.0f, false}}) ==
          InputError::BindingConflict);  // E feeds interact
  has_f = false;
  for (const auto& b : m.find("jump")->bindings)
    if (b.control == "F") has_f = true;
  REQUIRE(has_f);  // failed rebind did not mutate
  // Persistence round trip is byte-stable.
  std::string text = m.serialize();
  auto [back, err] = ActionMap::deserialize(text);
  REQUIRE(err == InputError::None);
  REQUIRE(back.has_value());
  REQUIRE(back->serialize() == text);
  auto [bad, berr] = ActionMap::deserialize("jump|x|keyboard|Space|1|0\n");
  REQUIRE(berr == InputError::ParseError);
  REQUIRE(!bad.has_value());
}

TEST_CASE("axis processor deadzone curve sensitivity invert", "[input]") {
  AxisProcessor a;  // dz 0.12 linear
  REQUIRE(a.valid());
  REQUIRE(a.process(0.10f) == 0.0f);
  REQUIRE(a.process(0.12f) == 0.0f);
  REQUIRE(near(a.process(1.0f), 1.0f));
  REQUIRE(near(a.process(-1.0f), -1.0f));
  REQUIRE(near(a.process(0.56f), 0.5f));  // (0.56-0.12)/0.88
  AxisProcessor curved;
  curved.deadzone = 0.0f;
  curved.exponent = 2.0f;
  REQUIRE(near(curved.process(0.5f), 0.25f));
  AxisProcessor inv;
  inv.deadzone = 0.0f;
  inv.invert = true;
  inv.sensitivity = 2.0f;
  REQUIRE(near(inv.process(0.5f), -1.0f));
  AxisProcessor bad;
  bad.deadzone = 0.95f;
  REQUIRE(!bad.valid());
  // Radial: direction preserved, magnitude shaped.
  AxisProcessor radial;
  radial.deadzone = 0.2f;
  Vec2 v = radial.process2({0.6f, 0.8f});  // mag 1
  REQUIRE(near(std::sqrt(v.x * v.x + v.y * v.y), 1.0f));
  REQUIRE(near(v.x / v.y, 0.75f));
  Vec2 small = radial.process2({0.1f, 0.0f});
  REQUIRE(small.x == 0.0f);
}

TEST_CASE("virtual joystick deadzone clamp multi-touch", "[input][touch]") {
  JoystickConfig cfg;
  cfg.center = {100.0f, 500.0f};
  cfg.radius = 50.0f;
  cfg.deadzone = 0.2f;
  VirtualJoystick stick(cfg);
  REQUIRE(stick.valid());
  // Touch far away is not claimed (fixed base).
  REQUIRE(!stick.touch_down(1, {400.0f, 500.0f}));
  REQUIRE(stick.touch_down(1, {100.0f, 500.0f}));
  REQUIRE(stick.output().x == 0.0f);
  // Inside deadzone (5px = 0.1 radius): no output.
  REQUIRE(stick.touch_move(1, {105.0f, 500.0f}));
  REQUIRE(stick.output().x == 0.0f);
  // Half radius right: strength (0.5-0.2)/0.8 = 0.375.
  REQUIRE(stick.touch_move(1, {125.0f, 500.0f}));
  REQUIRE(near(stick.output().x, 0.375f));
  REQUIRE(near(stick.output().y, 0.0f));
  // Beyond radius clamps to full strength; up on screen = +y.
  REQUIRE(stick.touch_move(1, {100.0f, 380.0f}));
  REQUIRE(near(stick.output().y, 1.0f));
  // Second finger cannot steal or move the stick (no crosstalk).
  REQUIRE(!stick.touch_down(2, {110.0f, 500.0f}));
  REQUIRE(!stick.touch_move(2, {150.0f, 500.0f}));
  REQUIRE(near(stick.output().y, 1.0f));
  REQUIRE(!stick.touch_up(2));
  REQUIRE(stick.active());
  REQUIRE(stick.touch_up(1));
  REQUIRE(stick.output().x == 0.0f);
  REQUIRE(stick.output().y == 0.0f);
  // Dynamic base: base jumps to touch inside zone, outside rejected.
  JoystickConfig dyn;
  dyn.dynamic_base = true;
  dyn.radius = 50.0f;
  dyn.deadzone = 0.0f;
  VirtualJoystick dstick(dyn);
  REQUIRE(!dstick.touch_down(7, {900.0f, 100.0f}));  // outside zone
  REQUIRE(dstick.touch_down(7, {200.0f, 600.0f}));
  REQUIRE(near(dstick.base().x, 200.0f));
  REQUIRE(dstick.touch_move(7, {250.0f, 600.0f}));
  REQUIRE(near(dstick.output().x, 1.0f));
}

TEST_CASE("touch look sensitivity invert smoothing no angle loss",
          "[input][touch]") {
  LookConfig cfg;
  cfg.deg_per_px = 0.1f;
  TouchLook look(cfg);
  REQUIRE(look.touch_down(1, {600.0f, 400.0f}));
  REQUIRE(look.touch_move(1, {700.0f, 450.0f}));  // +100px, +50px
  Vec2 d = look.take_delta(0.016f);
  REQUIRE(near(d.x, 10.0f));  // yaw
  REQUIRE(near(d.y, 5.0f));   // pitch down positive
  REQUIRE(!look.touch_move(2, {0.0f, 0.0f}));  // other finger ignored
  REQUIRE(look.touch_up(1));
  LookConfig inv;
  inv.deg_per_px = 0.1f;
  inv.invert_y = true;
  TouchLook ilook(inv);
  ilook.touch_down(1, {0.0f, 0.0f});
  ilook.touch_move(1, {0.0f, 50.0f});
  REQUIRE(near(ilook.take_delta(0.016f).y, -5.0f));
  // Smoothing delays but never loses total angle.
  LookConfig sm;
  sm.deg_per_px = 0.1f;
  sm.smoothing_tau_s = 0.05f;
  TouchLook slook(sm);
  slook.touch_down(1, {0.0f, 0.0f});
  slook.touch_move(1, {100.0f, 0.0f});  // 10 deg pending
  float total = 0.0f;
  for (int i = 0; i < 200; ++i) total += slook.take_delta(0.016f).x;
  REQUIRE(near(total, 10.0f, 1e-3f));
}

TEST_CASE("touch button tap double long-press", "[input][touch]") {
  ButtonConfig cfg;
  cfg.center = {1000.0f, 500.0f};
  cfg.radius = 40.0f;
  TouchButton btn(cfg);
  REQUIRE(!btn.touch_down(1, {900.0f, 500.0f}, 0.0).pressed);  // outside
  REQUIRE(btn.touch_down(1, {1000.0f, 500.0f}, 0.0).pressed);
  ButtonEvents up1 = btn.touch_up(1, 0.10);
  REQUIRE(up1.tapped);
  REQUIRE(!up1.double_tapped);
  REQUIRE(btn.touch_down(2, {1010.0f, 500.0f}, 0.25).pressed);
  ButtonEvents up2 = btn.touch_up(2, 0.35);
  REQUIRE(up2.tapped);
  REQUIRE(up2.double_tapped);  // within 0.32s window
  // Long press fires once via poll, release is not a tap.
  REQUIRE(btn.touch_down(3, {1000.0f, 500.0f}, 1.0).pressed);
  REQUIRE(!btn.poll(1.30).long_pressed);
  REQUIRE(btn.poll(1.50).long_pressed);
  REQUIRE(!btn.poll(1.60).long_pressed);
  ButtonEvents up3 = btn.touch_up(3, 1.70);
  REQUIRE(up3.released);
  REQUIRE(!up3.tapped);
  REQUIRE(!up3.long_pressed);
}

TEST_CASE("source switch standard: touch default, WASD hides, touch "
          "restores, move preserved",
          "[input][touch]") {
  SourceSwitcher sw(true);
  REQUIRE(sw.active() == ActiveSource::Touch);
  REQUIRE(sw.touch_controls_visible());
  sw.set_move({0.0f, 1.0f});  // walking forward on stick
  sw.on_keyboard_activity(1.0);  // WASD pressed
  REQUIRE(sw.active() == ActiveSource::KeyboardMouse);
  REQUIRE(!sw.touch_controls_visible());
  REQUIRE(near(sw.move().y, 1.0f));  // no input loss on switch
  sw.on_keyboard_activity(1.1);      // repeat: no new event
  REQUIRE(sw.events().size() == 1);
  sw.on_touch_activity(2.0);  // finger back on screen
  REQUIRE(sw.active() == ActiveSource::Touch);
  REQUIRE(sw.touch_controls_visible());
  sw.on_gamepad_activity(3.0);
  REQUIRE(sw.active() == ActiveSource::Gamepad);
  REQUIRE(!sw.touch_controls_visible());
  REQUIRE(sw.events().size() == 3);
  REQUIRE(sw.events()[0].from == ActiveSource::Touch);
  REQUIRE(sw.events()[0].to == ActiveSource::KeyboardMouse);
  // Non-touch device starts on keyboard and never shows controls.
  SourceSwitcher desktop(false);
  REQUIRE(desktop.active() == ActiveSource::KeyboardMouse);
  desktop.on_touch_activity(0.0);
  REQUIRE(!desktop.touch_controls_visible());
}

TEST_CASE("action state aggregation across sources + determinism",
          "[input]") {
  auto run = [] {
    ActionState st;
    st.set_analog2d("move", {0.2f, 0.0f});   // weak stick
    st.set_analog2d("move", {0.0f, 1.0f});   // WASD W wins (stronger)
    st.set_analog2d("move", {0.5f, 0.5f});   // weaker, ignored
    st.set_digital("jump", false);
    st.set_digital("jump", true);  // touch button
    st.set_analog1d("throttle", -0.3f);
    st.set_analog1d("throttle", 0.8f);
    st.set_analog1d("throttle", -0.5f);
    return st;
  };
  ActionState a = run();
  ActionState b = run();
  REQUIRE(near(a.analog2d("move").y, 1.0f));
  REQUIRE(a.digital("jump"));
  REQUIRE(near(a.analog1d("throttle"), 0.8f));
  REQUIRE(a.analog2d("move").x == b.analog2d("move").x);
  REQUIRE(a.analog1d("throttle") == b.analog1d("throttle"));
  a.clear_frame();
  REQUIRE(!a.digital("jump"));
  REQUIRE(a.analog2d("move").y == 0.0f);
}
