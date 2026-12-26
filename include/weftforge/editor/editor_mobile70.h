#pragma once

// Shuttleforge editor step 20 (seventieth cut,
// 2026-12-26): mobile panel, data layer. Touch
// layout controls (virtual joystick / button /
// touchpad / slider / toggle rects in normalised
// screen space), safe-area insets, notch avoidance,
// portrait / landscape orientation rules and touch
// settings are authored with range checks and
// cross-field contradictions refused by name
// (control outside the safe area, enabled controls
// overlapping -- joystick and button zones included,
// touch target below 44dp, notch avoidance claimed
// with an inset smaller than notch depth plus
// clearance, orientation mode against the current
// orientation, deadzone on a non-joystick, haptic
// intensity with haptics off, dual stick with a
// single touch point). Edits are transactional: a
// refused edit leaves the panel untouched.
// Serialisation is deterministic (fixed field order,
// exact float round-trip) and deserialise is strict
// and transactional.
//
// Caliber, in plain fields: applied=false
// everywhere. Nothing here opens a device, reads a
// touch or lays out a real screen; apply_layout is
// refused by name. Header-only; real-window panel
// rendering, real device and real touch input
// NOT_VERIFIED.

#include <cerrno>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace wf::editor::mobile70 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kRealDeviceVerified = false;
inline constexpr bool kRealTouchVerified = false;
inline constexpr std::size_t kMaxControls = 64;
inline constexpr std::size_t kMaxIdLength = 64;
inline constexpr int kMinScreenPx = 240;
inline constexpr int kMaxScreenPx = 7680;
inline constexpr int kMinDpi = 72;
inline constexpr int kMaxDpi = 800;
inline constexpr float kMinTouchTargetDp = 44.0f;
inline constexpr float kMaxInsetFraction = 0.25f;
inline constexpr float kMaxNotchDepthPx = 200.0f;
inline constexpr float kMaxNotchClearancePx = 64.0f;
inline constexpr int kMaxTouchPoints = 10;
inline constexpr std::size_t kMaxJoysticks = 2;

enum class OrientationMode {
  PortraitOnly,
  LandscapeOnly,
  AutoRotate
};
enum class DeviceOrientation {
  Portrait,
  PortraitUpsideDown,
  LandscapeLeft,
  LandscapeRight
};
enum class ScreenEdge { None, Left, Top, Right, Bottom };
enum class ControlKind {
  VirtualJoystick,
  Button,
  Touchpad,
  Slider,
  Toggle
};
enum class Anchor {
  TopLeft,
  TopCenter,
  TopRight,
  MiddleLeft,
  Center,
  MiddleRight,
  BottomLeft,
  BottomCenter,
  BottomRight
};

inline const char* orientation_mode_name(OrientationMode mode) {
  switch (mode) {
    case OrientationMode::PortraitOnly: return "portrait_only";
    case OrientationMode::LandscapeOnly: return "landscape_only";
    case OrientationMode::AutoRotate: return "auto_rotate";
  }
  return "unknown";
}
inline const char* device_orientation_name(
    DeviceOrientation orientation) {
  switch (orientation) {
    case DeviceOrientation::Portrait: return "portrait";
    case DeviceOrientation::PortraitUpsideDown:
      return "portrait_upside_down";
    case DeviceOrientation::LandscapeLeft:
      return "landscape_left";
    case DeviceOrientation::LandscapeRight:
      return "landscape_right";
  }
  return "unknown";
}
inline const char* screen_edge_name(ScreenEdge edge) {
  switch (edge) {
    case ScreenEdge::None: return "none";
    case ScreenEdge::Left: return "left";
    case ScreenEdge::Top: return "top";
    case ScreenEdge::Right: return "right";
    case ScreenEdge::Bottom: return "bottom";
  }
  return "unknown";
}
inline const char* control_kind_name(ControlKind kind) {
  switch (kind) {
    case ControlKind::VirtualJoystick: return "virtual_joystick";
    case ControlKind::Button: return "button";
    case ControlKind::Touchpad: return "touchpad";
    case ControlKind::Slider: return "slider";
    case ControlKind::Toggle: return "toggle";
  }
  return "unknown";
}
inline const char* anchor_name(Anchor anchor) {
  switch (anchor) {
    case Anchor::TopLeft: return "top_left";
    case Anchor::TopCenter: return "top_center";
    case Anchor::TopRight: return "top_right";
    case Anchor::MiddleLeft: return "middle_left";
    case Anchor::Center: return "center";
    case Anchor::MiddleRight: return "middle_right";
    case Anchor::BottomLeft: return "bottom_left";
    case Anchor::BottomCenter: return "bottom_center";
    case Anchor::BottomRight: return "bottom_right";
  }
  return "unknown";
}
inline bool is_landscape(DeviceOrientation orientation) {
  return orientation == DeviceOrientation::LandscapeLeft ||
         orientation == DeviceOrientation::LandscapeRight;
}
inline bool is_portrait(DeviceOrientation orientation) {
  return !is_landscape(orientation);
}

struct ScreenSettings {
  int width_px = 2400;
  int height_px = 1080;
  int dpi = 420;
  OrientationMode orientation_mode =
      OrientationMode::LandscapeOnly;
  DeviceOrientation current_orientation =
      DeviceOrientation::LandscapeLeft;
  bool operator==(const ScreenSettings& o) const {
    return width_px == o.width_px &&
           height_px == o.height_px && dpi == o.dpi &&
           orientation_mode == o.orientation_mode &&
           current_orientation == o.current_orientation;
  }
};

// Safe-area insets in physical pixels per edge.
struct SafeInsets {
  float left_px = 96.0f;
  float top_px = 24.0f;
  float right_px = 48.0f;
  float bottom_px = 24.0f;
  bool operator==(const SafeInsets& o) const {
    return left_px == o.left_px && top_px == o.top_px &&
           right_px == o.right_px && bottom_px == o.bottom_px;
  }
};

// Display cutout. width_px runs along the edge,
// depth_px reaches into the screen. With avoid set,
// the inset on that edge must cover depth+clearance.
struct NotchSettings {
  bool present = true;
  ScreenEdge edge = ScreenEdge::Left;
  float width_px = 320.0f;
  float depth_px = 80.0f;
  float clearance_px = 16.0f;
  bool avoid = true;
  bool operator==(const NotchSettings& o) const {
    return present == o.present && edge == o.edge &&
           width_px == o.width_px && depth_px == o.depth_px &&
           clearance_px == o.clearance_px && avoid == o.avoid;
  }
};

struct TouchSettings {
  int multi_touch_points = 5;
  bool haptic_enabled = true;
  // 0.05..1 when haptics are on, exactly 0 when off.
  float haptic_intensity = 0.5f;
  bool palm_rejection = true;
  bool operator==(const TouchSettings& o) const {
    return multi_touch_points == o.multi_touch_points &&
           haptic_enabled == o.haptic_enabled &&
           haptic_intensity == o.haptic_intensity &&
           palm_rejection == o.palm_rejection;
  }
};

// One touch control. x/y/width/height are normalised
// to the full screen (0..1), top-left origin.
struct TouchControl {
  std::string id;
  ControlKind kind = ControlKind::Button;
  Anchor anchor = Anchor::BottomRight;
  float x = 0.8f;
  float y = 0.7f;
  float width = 0.08f;
  float height = 0.16f;
  float opacity = 0.85f;
  // Joystick only, 0..0.5 of the stick radius.
  float deadzone = 0.0f;
  // Slider 0..1, toggle exactly 0 or 1, else 0.
  float value = 0.0f;
  int z_order = 0;
  bool enabled = true;
  float center_x() const { return x + width * 0.5f; }
  float center_y() const { return y + height * 0.5f; }
  bool operator==(const TouchControl& o) const {
    return id == o.id && kind == o.kind && anchor == o.anchor &&
           x == o.x && y == o.y && width == o.width &&
           height == o.height && opacity == o.opacity &&
           deadzone == o.deadzone && value == o.value &&
           z_order == o.z_order && enabled == o.enabled;
  }
};

struct MobilePanel {
  ScreenSettings screen;
  SafeInsets insets;
  NotchSettings notch;
  TouchSettings touch;
  std::vector<TouchControl> controls;
  // Plain caliber: authoring data only, never
  // applied to a real device by this layer.
  bool applied = false;
  const TouchControl* find_control(const std::string& id) const {
    for (const TouchControl& entry : controls)
      if (entry.id == id) return &entry;
    return nullptr;
  }
  bool operator==(const MobilePanel& o) const {
    return screen == o.screen && insets == o.insets &&
           notch == o.notch && touch == o.touch &&
           controls == o.controls && applied == o.applied;
  }
};

// Default panel: landscape phone, left notch avoided
// by the left inset, left virtual joystick, right
// jump/fire buttons, top-right pause. No overlaps.
inline MobilePanel default_panel() {
  MobilePanel panel;
  TouchControl stick;
  stick.id = "move_stick";
  stick.kind = ControlKind::VirtualJoystick;
  stick.anchor = Anchor::BottomLeft;
  stick.x = 0.06f;
  stick.y = 0.58f;
  stick.width = 0.14f;
  stick.height = 0.32f;
  stick.deadzone = 0.15f;
  panel.controls.push_back(stick);
  TouchControl jump;
  jump.id = "jump_button";
  jump.kind = ControlKind::Button;
  jump.anchor = Anchor::BottomRight;
  jump.x = 0.86f;
  jump.y = 0.72f;
  jump.width = 0.07f;
  jump.height = 0.16f;
  panel.controls.push_back(jump);
  TouchControl fire;
  fire.id = "fire_button";
  fire.kind = ControlKind::Button;
  fire.anchor = Anchor::BottomRight;
  fire.x = 0.76f;
  fire.y = 0.62f;
  fire.width = 0.07f;
  fire.height = 0.16f;
  panel.controls.push_back(fire);
  TouchControl pause;
  pause.id = "pause_button";
  pause.kind = ControlKind::Button;
  pause.anchor = Anchor::TopRight;
  pause.x = 0.90f;
  pause.y = 0.06f;
  pause.width = 0.05f;
  pause.height = 0.12f;
  panel.controls.push_back(pause);
  return panel;
}

inline float aspect_ratio(const ScreenSettings& screen) {
  return static_cast<float>(screen.width_px) /
         static_cast<float>(screen.height_px);
}

// Safe rect in normalised screen space.
struct SafeRect {
  float x = 0.0f;
  float y = 0.0f;
  float width = 1.0f;
  float height = 1.0f;
};
inline SafeRect safe_rect(const MobilePanel& panel) {
  SafeRect rect;
  rect.x = panel.insets.left_px /
           static_cast<float>(panel.screen.width_px);
  rect.y = panel.insets.top_px /
           static_cast<float>(panel.screen.height_px);
  rect.width = 1.0f - (panel.insets.left_px +
                       panel.insets.right_px) /
                          static_cast<float>(
                              panel.screen.width_px);
  rect.height = 1.0f - (panel.insets.top_px +
                        panel.insets.bottom_px) /
                           static_cast<float>(
                               panel.screen.height_px);
  return rect;
}

// Touch target size in density-independent pixels.
inline float control_width_dp(const MobilePanel& panel,
                              const TouchControl& control) {
  return control.width *
         static_cast<float>(panel.screen.width_px) * 160.0f /
         static_cast<float>(panel.screen.dpi);
}
inline float control_height_dp(const MobilePanel& panel,
                               const TouchControl& control) {
  return control.height *
         static_cast<float>(panel.screen.height_px) * 160.0f /
         static_cast<float>(panel.screen.dpi);
}

// Normalised overlap area of two control rects;
// touching edges overlap by exactly zero.
inline float overlap_area(const TouchControl& a,
                          const TouchControl& b) {
  const float x0 = a.x > b.x ? a.x : b.x;
  const float y0 = a.y > b.y ? a.y : b.y;
  const float x1 = a.x + a.width < b.x + b.width
                       ? a.x + a.width
                       : b.x + b.width;
  const float y1 = a.y + a.height < b.y + b.height
                       ? a.y + a.height
                       : b.y + b.height;
  if (x1 <= x0 || y1 <= y0) return 0.0f;
  return (x1 - x0) * (y1 - y0);
}

namespace detail {
inline bool valid_id(const std::string& id) {
  if (id.empty() || id.size() > kMaxIdLength) return false;
  for (char c : id) {
    const bool ok = (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9') || c == '_' ||
                    c == '-' || c == '.';
    if (!ok) return false;
  }
  return id.find("..") == std::string::npos;
}
inline std::string fmt(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%g",
                static_cast<double>(value));
  return buf;
}
inline std::string range_error(const std::string& where,
                               const char* name, float value,
                               float lo, float hi) {
  const bool bad = !std::isfinite(value) || value < lo ||
                   value > hi;
  if (!bad) return "";
  return std::string("MobileFieldOutOfRange:") + where + ":" +
         name + "=" + fmt(value) + ":range=" + fmt(lo) +
         ".." + fmt(hi);
}
inline float inset_on_edge(const SafeInsets& insets,
                           ScreenEdge edge) {
  switch (edge) {
    case ScreenEdge::Left: return insets.left_px;
    case ScreenEdge::Top: return insets.top_px;
    case ScreenEdge::Right: return insets.right_px;
    case ScreenEdge::Bottom: return insets.bottom_px;
    case ScreenEdge::None: return 0.0f;
  }
  return 0.0f;
}
inline bool anchor_matches(const TouchControl& control) {
  const float cx = control.center_x();
  const float cy = control.center_y();
  const bool left = cx < 0.5f;
  const bool right = cx > 0.5f;
  const bool top = cy < 0.5f;
  const bool bottom = cy > 0.5f;
  const bool mid_x = cx >= 1.0f / 3.0f && cx <= 2.0f / 3.0f;
  const bool mid_y = cy >= 1.0f / 3.0f && cy <= 2.0f / 3.0f;
  switch (control.anchor) {
    case Anchor::TopLeft: return left && top;
    case Anchor::TopCenter: return mid_x && top;
    case Anchor::TopRight: return right && top;
    case Anchor::MiddleLeft: return left && mid_y;
    case Anchor::Center: return mid_x && mid_y;
    case Anchor::MiddleRight: return right && mid_y;
    case Anchor::BottomLeft: return left && bottom;
    case Anchor::BottomCenter: return mid_x && bottom;
    case Anchor::BottomRight: return right && bottom;
  }
  return false;
}
}  // namespace detail

inline std::string validate_screen(const ScreenSettings& screen) {
  if (screen.width_px < kMinScreenPx ||
      screen.width_px > kMaxScreenPx)
    return "MobileFieldOutOfRange:screen:width_px=" +
           std::to_string(screen.width_px) + ":range=" +
           std::to_string(kMinScreenPx) + ".." +
           std::to_string(kMaxScreenPx);
  if (screen.height_px < kMinScreenPx ||
      screen.height_px > kMaxScreenPx)
    return "MobileFieldOutOfRange:screen:height_px=" +
           std::to_string(screen.height_px) + ":range=" +
           std::to_string(kMinScreenPx) + ".." +
           std::to_string(kMaxScreenPx);
  if (screen.dpi < kMinDpi || screen.dpi > kMaxDpi)
    return "MobileFieldOutOfRange:screen:dpi=" +
           std::to_string(screen.dpi) + ":range=" +
           std::to_string(kMinDpi) + ".." +
           std::to_string(kMaxDpi);
  if (screen.width_px == screen.height_px)
    return "MobileScreenSquareAmbiguous:width_px=" +
           std::to_string(screen.width_px) +
           ":height_px=" + std::to_string(screen.height_px);
  const bool landscape_dims = screen.width_px > screen.height_px;
  if (landscape_dims != is_landscape(screen.current_orientation))
    return "MobileOrientationAspectMismatch:width_px=" +
           std::to_string(screen.width_px) + ":height_px=" +
           std::to_string(screen.height_px) +
           ":current_orientation=" +
           device_orientation_name(screen.current_orientation);
  if (screen.orientation_mode ==
          OrientationMode::PortraitOnly &&
      !is_portrait(screen.current_orientation))
    return "MobileOrientationModeMismatch:orientation_mode="
           "portrait_only:current_orientation=" +
           std::string(
               device_orientation_name(
                   screen.current_orientation));
  if (screen.orientation_mode ==
          OrientationMode::LandscapeOnly &&
      !is_landscape(screen.current_orientation))
    return "MobileOrientationModeMismatch:orientation_mode="
           "landscape_only:current_orientation=" +
           std::string(
               device_orientation_name(
                   screen.current_orientation));
  return "";
}

inline std::string validate_insets(const ScreenSettings& screen,
                                   const SafeInsets& insets) {
  const float max_x =
      kMaxInsetFraction * static_cast<float>(screen.width_px);
  const float max_y =
      kMaxInsetFraction * static_cast<float>(screen.height_px);
  std::string err;
  if (!(err = detail::range_error("insets", "left_px",
                                  insets.left_px, 0.0f, max_x))
           .empty())
    return err;
  if (!(err = detail::range_error("insets", "right_px",
                                  insets.right_px, 0.0f, max_x))
           .empty())
    return err;
  if (!(err = detail::range_error("insets", "top_px",
                                  insets.top_px, 0.0f, max_y))
           .empty())
    return err;
  if (!(err = detail::range_error("insets", "bottom_px",
                                  insets.bottom_px, 0.0f, max_y))
           .empty())
    return err;
  if (insets.left_px + insets.right_px >=
      static_cast<float>(screen.width_px))
    return "MobileSafeAreaEmpty:axis=x:left_px=" +
           detail::fmt(insets.left_px) + ":right_px=" +
           detail::fmt(insets.right_px) + ":width_px=" +
           std::to_string(screen.width_px);
  if (insets.top_px + insets.bottom_px >=
      static_cast<float>(screen.height_px))
    return "MobileSafeAreaEmpty:axis=y:top_px=" +
           detail::fmt(insets.top_px) + ":bottom_px=" +
           detail::fmt(insets.bottom_px) + ":height_px=" +
           std::to_string(screen.height_px);
  return "";
}

inline std::string validate_notch(const ScreenSettings& screen,
                                  const SafeInsets& insets,
                                  const NotchSettings& notch) {
  if (!notch.present) {
    if (notch.edge != ScreenEdge::None || notch.width_px != 0.0f ||
        notch.depth_px != 0.0f || notch.clearance_px != 0.0f)
      return "MobileNotchAbsentWithGeometry:present=false:edge=" +
             std::string(screen_edge_name(notch.edge)) +
             ":width_px=" + detail::fmt(notch.width_px) +
             ":depth_px=" + detail::fmt(notch.depth_px);
    if (notch.avoid)
      return "MobileNotchAvoidWithoutNotch:present=false"
             ":avoid=true";
    return "";
  }
  if (notch.edge == ScreenEdge::None)
    return "MobileNotchEdgeMissing:present=true:edge=none";
  const float along =
      (notch.edge == ScreenEdge::Left ||
       notch.edge == ScreenEdge::Right)
          ? static_cast<float>(screen.height_px)
          : static_cast<float>(screen.width_px);
  std::string err;
  if (!(err = detail::range_error("notch", "width_px",
                                  notch.width_px, 1.0f, along))
           .empty())
    return err;
  if (!(err = detail::range_error("notch", "depth_px",
                                  notch.depth_px, 1.0f,
                                  kMaxNotchDepthPx))
           .empty())
    return err;
  if (!(err = detail::range_error("notch", "clearance_px",
                                  notch.clearance_px, 0.0f,
                                  kMaxNotchClearancePx))
           .empty())
    return err;
  if (notch.avoid) {
    const float inset = detail::inset_on_edge(insets, notch.edge);
    const float needed = notch.depth_px + notch.clearance_px;
    if (inset < needed)
      return "MobileNotchNotAvoided:edge=" +
             std::string(screen_edge_name(notch.edge)) +
             ":inset_px=" + detail::fmt(inset) +
             ":needed_px=" + detail::fmt(needed) +
             ":depth_px=" + detail::fmt(notch.depth_px) +
             ":clearance_px=" + detail::fmt(notch.clearance_px);
  }
  return "";
}

inline std::string validate_touch(const TouchSettings& touch) {
  if (touch.multi_touch_points < 1 ||
      touch.multi_touch_points > kMaxTouchPoints)
    return "MobileFieldOutOfRange:touch:multi_touch_points=" +
           std::to_string(touch.multi_touch_points) +
           ":range=1.." + std::to_string(kMaxTouchPoints);
  std::string err;
  if (!(err = detail::range_error("touch", "haptic_intensity",
                                  touch.haptic_intensity, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!touch.haptic_enabled && touch.haptic_intensity != 0.0f)
    return "MobileHapticIntensityWhileOff:haptic_enabled=false"
           ":haptic_intensity=" +
           detail::fmt(touch.haptic_intensity);
  if (touch.haptic_enabled && touch.haptic_intensity < 0.05f)
    return "MobileHapticIntensityTooLow:haptic_enabled=true"
           ":haptic_intensity=" +
           detail::fmt(touch.haptic_intensity) +
           ":expected>=0.05";
  return "";
}

inline std::string validate_control(const MobilePanel& panel,
                                    const TouchControl& control) {
  if (!detail::valid_id(control.id))
    return "MobileControlIdInvalid:id=" + control.id;
  std::string err;
  const std::string where = "control:" + control.id;
  if (!(err = detail::range_error(where, "x", control.x, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "y", control.y, 0.0f,
                                  1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "width", control.width,
                                  0.001f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "height",
                                  control.height, 0.001f, 1.0f))
           .empty())
    return err;
  if (!(err = detail::range_error(where, "opacity",
                                  control.opacity, 0.1f, 1.0f))
           .empty())
    return err;
  if (control.z_order < 0 || control.z_order > 100)
    return "MobileFieldOutOfRange:" + where + ":z_order=" +
           std::to_string(control.z_order) + ":range=0..100";
  const SafeRect safe = safe_rect(panel);
  const float eps = 1e-6f;
  if (control.x < safe.x - eps || control.y < safe.y - eps ||
      control.x + control.width > safe.x + safe.width + eps ||
      control.y + control.height > safe.y + safe.height + eps)
    return "MobileControlOutsideSafeArea:id=" + control.id +
           ":x=" + detail::fmt(control.x) +
           ":y=" + detail::fmt(control.y) +
           ":width=" + detail::fmt(control.width) +
           ":height=" + detail::fmt(control.height) +
           ":safe_x=" + detail::fmt(safe.x) +
           ":safe_y=" + detail::fmt(safe.y) +
           ":safe_width=" + detail::fmt(safe.width) +
           ":safe_height=" + detail::fmt(safe.height);
  const float width_dp = control_width_dp(panel, control);
  const float height_dp = control_height_dp(panel, control);
  if (width_dp < kMinTouchTargetDp ||
      height_dp < kMinTouchTargetDp)
    return "MobileTouchTargetTooSmall:id=" + control.id +
           ":width_dp=" + detail::fmt(width_dp) +
           ":height_dp=" + detail::fmt(height_dp) +
           ":min_dp=" + detail::fmt(kMinTouchTargetDp);
  if (!detail::anchor_matches(control))
    return "MobileControlAnchorMismatch:id=" + control.id +
           ":anchor=" + anchor_name(control.anchor) +
           ":center_x=" + detail::fmt(control.center_x()) +
           ":center_y=" + detail::fmt(control.center_y());
  if (control.kind == ControlKind::VirtualJoystick) {
    if (!(err = detail::range_error(where, "deadzone",
                                    control.deadzone, 0.0f,
                                    0.5f))
             .empty())
      return err;
    const float pixel_ratio =
        (control.width *
         static_cast<float>(panel.screen.width_px)) /
        (control.height *
         static_cast<float>(panel.screen.height_px));
    if (pixel_ratio < 0.5f || pixel_ratio > 2.0f)
      return "MobileJoystickAspectInvalid:id=" + control.id +
             ":pixel_ratio=" + detail::fmt(pixel_ratio) +
             ":range=0.5..2";
  } else if (control.deadzone != 0.0f) {
    return "MobileDeadzoneOnNonJoystick:id=" + control.id +
           ":kind=" + control_kind_name(control.kind) +
           ":deadzone=" + detail::fmt(control.deadzone);
  }
  if (control.kind == ControlKind::Slider) {
    if (!(err = detail::range_error(where, "value",
                                    control.value, 0.0f, 1.0f))
             .empty())
      return err;
  } else if (control.kind == ControlKind::Toggle) {
    if (control.value != 0.0f && control.value != 1.0f)
      return "MobileToggleValueInvalid:id=" + control.id +
             ":value=" + detail::fmt(control.value) +
             ":expected=0_or_1";
  } else if (control.value != 0.0f) {
    return "MobileValueOnNonValueControl:id=" + control.id +
           ":kind=" + control_kind_name(control.kind) +
           ":value=" + detail::fmt(control.value);
  }
  return "";
}

inline std::string validate_panel(const MobilePanel& panel) {
  if (panel.applied)
    return "MobileAppliedInDataLayer:applied=true"
           ":expected=false";
  std::string err = validate_screen(panel.screen);
  if (!err.empty()) return err;
  err = validate_insets(panel.screen, panel.insets);
  if (!err.empty()) return err;
  err = validate_notch(panel.screen, panel.insets, panel.notch);
  if (!err.empty()) return err;
  err = validate_touch(panel.touch);
  if (!err.empty()) return err;
  if (panel.controls.size() > kMaxControls)
    return "MobileControlCountInvalid:count=" +
           std::to_string(panel.controls.size()) + ":max=" +
           std::to_string(kMaxControls);
  std::size_t joysticks = 0;
  for (const TouchControl& control : panel.controls) {
    err = validate_control(panel, control);
    if (!err.empty()) return err;
    if (control.kind == ControlKind::VirtualJoystick &&
        control.enabled)
      ++joysticks;
  }
  for (std::size_t i = 0; i < panel.controls.size(); ++i) {
    const TouchControl& control = panel.controls[i];
    for (std::size_t j = i + 1; j < panel.controls.size(); ++j) {
      const TouchControl& other = panel.controls[j];
      if (other.id == control.id)
        return "MobileControlIdDuplicate:id=" + control.id;
      if (control.enabled && other.enabled &&
          overlap_area(control, other) > 0.0f)
        return "MobileControlOverlap:id=" + control.id +
               ":other_id=" + other.id +
               ":kind=" + control_kind_name(control.kind) +
               ":other_kind=" + control_kind_name(other.kind) +
               ":overlap_area=" +
               detail::fmt(overlap_area(control, other));
    }
  }
  if (joysticks > kMaxJoysticks)
    return "MobileJoystickCountInvalid:count=" +
           std::to_string(joysticks) + ":max=" +
           std::to_string(kMaxJoysticks);
  if (joysticks >= 2 && panel.touch.multi_touch_points < 2)
    return "MobileMultiTouchTooFewForDualStick:joysticks=" +
           std::to_string(joysticks) +
           ":multi_touch_points=" +
           std::to_string(panel.touch.multi_touch_points);
  return "";
}

// Transactional edits: validate the would-be panel
// first; on refusal the panel is left untouched.
inline std::string set_screen(MobilePanel* panel,
                              const ScreenSettings& screen) {
  MobilePanel next = *panel;
  next.screen = screen;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_insets(MobilePanel* panel,
                              const SafeInsets& insets) {
  MobilePanel next = *panel;
  next.insets = insets;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_notch(MobilePanel* panel,
                             const NotchSettings& notch) {
  MobilePanel next = *panel;
  next.notch = notch;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_touch(MobilePanel* panel,
                             const TouchSettings& touch) {
  MobilePanel next = *panel;
  next.touch = touch;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string add_control(MobilePanel* panel,
                               const TouchControl& control) {
  MobilePanel next = *panel;
  next.controls.push_back(control);
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string set_control(MobilePanel* panel,
                               const TouchControl& control) {
  if (panel->find_control(control.id) == nullptr)
    return "MobileControlUnknown:id=" + control.id;
  MobilePanel next = *panel;
  for (TouchControl& entry : next.controls)
    if (entry.id == control.id) entry = control;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}
inline std::string remove_control(MobilePanel* panel,
                                  const std::string& id) {
  if (panel->find_control(id) == nullptr)
    return "MobileControlUnknown:id=" + id;
  MobilePanel next = *panel;
  std::vector<TouchControl> kept;
  for (const TouchControl& entry : next.controls)
    if (entry.id != id) kept.push_back(entry);
  next.controls = kept;
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

struct MobileReport {
  std::string error;
  bool landscape = false;
  float aspect_ratio = 0.0f;
  SafeRect safe;
  bool notch_avoided = false;
  std::size_t control_count = 0;
  std::size_t enabled_count = 0;
  std::size_t joystick_count = 0;
  std::size_t overlap_pairs = 0;
  // Report only: nothing is applied to a device.
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline MobileReport report_mobile(const MobilePanel& panel) {
  MobileReport report;
  report.error = validate_panel(panel);
  if (!report.error.empty()) return report;
  report.landscape =
      is_landscape(panel.screen.current_orientation);
  report.aspect_ratio = aspect_ratio(panel.screen);
  report.safe = safe_rect(panel);
  report.notch_avoided =
      !panel.notch.present || panel.notch.avoid;
  report.control_count = panel.controls.size();
  for (const TouchControl& control : panel.controls) {
    if (control.enabled) ++report.enabled_count;
    if (control.kind == ControlKind::VirtualJoystick &&
        control.enabled)
      ++report.joystick_count;
  }
  for (std::size_t i = 0; i < panel.controls.size(); ++i)
    for (std::size_t j = i + 1; j < panel.controls.size(); ++j)
      if (panel.controls[i].enabled &&
          panel.controls[j].enabled &&
          overlap_area(panel.controls[i], panel.controls[j]) >
              0.0f)
        ++report.overlap_pairs;
  return report;
}

// Applying the layout to a real device is outside
// the data layer and is refused by name.
inline std::string apply_layout(const MobilePanel& panel) {
  return "MobileApplyRefused:applied=" +
         std::string(panel.applied ? "true" : "false") +
         ":controls=" + std::to_string(panel.controls.size()) +
         ":orientation=" +
         device_orientation_name(
             panel.screen.current_orientation) +
         ":real_device=NOT_VERIFIED"
         ":real_touch=NOT_VERIFIED";
}

inline std::string describe_panel(const MobilePanel& panel) {
  const MobileReport report = report_mobile(panel);
  return "MobilePanel screen=" +
         std::to_string(panel.screen.width_px) + "x" +
         std::to_string(panel.screen.height_px) +
         " orientation=" +
         device_orientation_name(
             panel.screen.current_orientation) +
         " mode=" +
         orientation_mode_name(panel.screen.orientation_mode) +
         " notch_avoided=" +
         (report.notch_avoided ? "true" : "false") +
         " controls=" + std::to_string(report.control_count) +
         " joysticks=" + std::to_string(report.joystick_count) +
         " overlap_pairs=" +
         std::to_string(report.overlap_pairs) +
         " applied=false"
         " real_window=NOT_VERIFIED"
         " real_device=NOT_VERIFIED"
         " real_touch=NOT_VERIFIED";
}

// ---- Deterministic serialization -------------------
// Line format, fields in fixed order, strings
// percent-escaped (empty string is "~", a literal
// '~' escapes to %7E), floats with %.9g so a float
// round-trips exactly. Same panel always serializes
// to the same bytes; deserialize is strict about
// structure and transactional on the target panel.

namespace detail {
inline std::string escape(const std::string& value) {
  if (value.empty()) return "~";
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : value) {
    const bool plain = (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ||
                       (c >= '0' && c <= '9') || c == '_' ||
                       c == '-' || c == '.';
    if (plain) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 0x0f];
    }
  }
  return out;
}
inline bool unescape(const std::string& value,
                     std::string* out) {
  if (value == "~") {
    *out = "";
    return true;
  }
  std::string result;
  for (std::size_t i = 0; i < value.size(); ++i) {
    if (value[i] != '%') {
      result += value[i];
      continue;
    }
    if (i + 2 >= value.size()) return false;
    const auto digit = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    const int hi = digit(value[i + 1]);
    const int lo = digit(value[i + 2]);
    if (hi < 0 || lo < 0) return false;
    result += static_cast<char>(hi * 16 + lo);
    i += 2;
  }
  *out = result;
  return true;
}
inline std::vector<std::string> split_lines(
    const std::string& text) {
  std::vector<std::string> lines;
  std::size_t start = 0;
  while (start < text.size()) {
    const std::size_t end = text.find('\n', start);
    if (end == std::string::npos) {
      lines.push_back(text.substr(start));
      break;
    }
    lines.push_back(text.substr(start, end - start));
    start = end + 1;
  }
  return lines;
}
inline std::vector<std::string> split_fields(
    const std::string& line) {
  std::vector<std::string> fields;
  std::size_t start = 0;
  while (start <= line.size()) {
    const std::size_t end = line.find(' ', start);
    if (end == std::string::npos) {
      fields.push_back(line.substr(start));
      break;
    }
    fields.push_back(line.substr(start, end - start));
    start = end + 1;
  }
  return fields;
}
inline bool field_value(const std::vector<std::string>& fields,
                        std::size_t index, const char* key,
                        std::string* value) {
  if (index >= fields.size()) return false;
  const std::string prefix = std::string(key) + "=";
  if (fields[index].compare(0, prefix.size(), prefix) != 0)
    return false;
  *value = fields[index].substr(prefix.size());
  return true;
}
inline bool parse_u64(const std::string& text,
                      std::uint64_t* value) {
  if (text.empty() || text.size() > 18) return false;
  std::uint64_t result = 0;
  for (char c : text) {
    if (c < '0' || c > '9') return false;
    result = result * 10 + static_cast<std::uint64_t>(c - '0');
  }
  *value = result;
  return true;
}
inline bool parse_i64(const std::string& text,
                      std::int64_t* value) {
  if (text.empty()) return false;
  const bool negative = text[0] == '-';
  std::uint64_t magnitude = 0;
  if (!parse_u64(text.substr(negative ? 1 : 0), &magnitude) ||
      magnitude > 0x7fffffffffffffffull)
    return false;
  *value = negative ? -static_cast<std::int64_t>(magnitude)
                    : static_cast<std::int64_t>(magnitude);
  return true;
}
inline bool parse_f32(const std::string& text, float* value) {
  if (text.empty()) return false;
  errno = 0;
  char* end = nullptr;
  const float parsed = std::strtof(text.c_str(), &end);
  if (errno != 0 || end == text.c_str() || *end != '\0' ||
      !std::isfinite(parsed))
    return false;
  *value = parsed;
  return true;
}
inline std::string fmt_f32(float value) {
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%.9g",
                static_cast<double>(value == 0.0f ? 0.0f
                                                   : value));
  return buf;
}
inline bool parse_bool(const std::string& text, bool* value) {
  if (text == "0") { *value = false; return true; }
  if (text == "1") { *value = true; return true; }
  return false;
}
inline const char* bool_text(bool value) {
  return value ? "1" : "0";
}
inline bool orientation_mode_from(const std::string& name,
                                  OrientationMode* out) {
  if (name == "portrait_only") *out = OrientationMode::PortraitOnly;
  else if (name == "landscape_only")
    *out = OrientationMode::LandscapeOnly;
  else if (name == "auto_rotate") *out = OrientationMode::AutoRotate;
  else return false;
  return true;
}
inline bool device_orientation_from(const std::string& name,
                                    DeviceOrientation* out) {
  if (name == "portrait") *out = DeviceOrientation::Portrait;
  else if (name == "portrait_upside_down")
    *out = DeviceOrientation::PortraitUpsideDown;
  else if (name == "landscape_left")
    *out = DeviceOrientation::LandscapeLeft;
  else if (name == "landscape_right")
    *out = DeviceOrientation::LandscapeRight;
  else return false;
  return true;
}
inline bool screen_edge_from(const std::string& name,
                             ScreenEdge* out) {
  if (name == "none") *out = ScreenEdge::None;
  else if (name == "left") *out = ScreenEdge::Left;
  else if (name == "top") *out = ScreenEdge::Top;
  else if (name == "right") *out = ScreenEdge::Right;
  else if (name == "bottom") *out = ScreenEdge::Bottom;
  else return false;
  return true;
}
inline bool control_kind_from(const std::string& name,
                              ControlKind* out) {
  if (name == "virtual_joystick")
    *out = ControlKind::VirtualJoystick;
  else if (name == "button") *out = ControlKind::Button;
  else if (name == "touchpad") *out = ControlKind::Touchpad;
  else if (name == "slider") *out = ControlKind::Slider;
  else if (name == "toggle") *out = ControlKind::Toggle;
  else return false;
  return true;
}
inline bool anchor_from(const std::string& name, Anchor* out) {
  if (name == "top_left") *out = Anchor::TopLeft;
  else if (name == "top_center") *out = Anchor::TopCenter;
  else if (name == "top_right") *out = Anchor::TopRight;
  else if (name == "middle_left") *out = Anchor::MiddleLeft;
  else if (name == "center") *out = Anchor::Center;
  else if (name == "middle_right") *out = Anchor::MiddleRight;
  else if (name == "bottom_left") *out = Anchor::BottomLeft;
  else if (name == "bottom_center") *out = Anchor::BottomCenter;
  else if (name == "bottom_right") *out = Anchor::BottomRight;
  else return false;
  return true;
}
}  // namespace detail

struct SerializeResult {
  std::string error;
  std::string text;
  bool applied = false;
  bool ok() const { return error.empty(); }
};

inline SerializeResult serialize_panel(const MobilePanel& panel) {
  SerializeResult result;
  result.error = validate_panel(panel);
  if (!result.error.empty()) return result;
  std::string& out = result.text;
  out += "mobile70-panel v1\n";
  out += "applied=false\n";
  out += "screen width_px=" +
         std::to_string(panel.screen.width_px) +
         " height_px=" + std::to_string(panel.screen.height_px) +
         " dpi=" + std::to_string(panel.screen.dpi) +
         " orientation_mode=" +
         orientation_mode_name(panel.screen.orientation_mode) +
         " current_orientation=" +
         device_orientation_name(
             panel.screen.current_orientation) +
         "\n";
  out += "insets left_px=" + detail::fmt_f32(panel.insets.left_px) +
         " top_px=" + detail::fmt_f32(panel.insets.top_px) +
         " right_px=" + detail::fmt_f32(panel.insets.right_px) +
         " bottom_px=" + detail::fmt_f32(panel.insets.bottom_px) +
         "\n";
  out += "notch present=" +
         std::string(detail::bool_text(panel.notch.present)) +
         " edge=" + screen_edge_name(panel.notch.edge) +
         " width_px=" + detail::fmt_f32(panel.notch.width_px) +
         " depth_px=" + detail::fmt_f32(panel.notch.depth_px) +
         " clearance_px=" +
         detail::fmt_f32(panel.notch.clearance_px) +
         " avoid=" +
         std::string(detail::bool_text(panel.notch.avoid)) + "\n";
  out += "touch multi_touch_points=" +
         std::to_string(panel.touch.multi_touch_points) +
         " haptic_enabled=" +
         std::string(detail::bool_text(panel.touch.haptic_enabled)) +
         " haptic_intensity=" +
         detail::fmt_f32(panel.touch.haptic_intensity) +
         " palm_rejection=" +
         std::string(detail::bool_text(panel.touch.palm_rejection)) +
         "\n";
  out += "controls=" + std::to_string(panel.controls.size()) + "\n";
  for (const TouchControl& control : panel.controls) {
    out += "control id=" + detail::escape(control.id) +
           " kind=" + control_kind_name(control.kind) +
           " anchor=" + anchor_name(control.anchor) +
           " x=" + detail::fmt_f32(control.x) +
           " y=" + detail::fmt_f32(control.y) +
           " width=" + detail::fmt_f32(control.width) +
           " height=" + detail::fmt_f32(control.height) +
           " opacity=" + detail::fmt_f32(control.opacity) +
           " deadzone=" + detail::fmt_f32(control.deadzone) +
           " value=" + detail::fmt_f32(control.value) +
           " z_order=" + std::to_string(control.z_order) +
           " enabled=" +
           std::string(detail::bool_text(control.enabled)) + "\n";
  }
  return result;
}

// Strict, transactional parse: on any refusal the
// target panel is left untouched.
inline std::string deserialize_panel(const std::string& text,
                                     MobilePanel* panel) {
  const std::vector<std::string> lines =
      detail::split_lines(text);
  std::size_t cursor = 0;
  const auto fail = [&cursor](const char* reason) {
    return std::string("MobileDeserializeInvalid:line=") +
           std::to_string(cursor + 1) + ":reason=" + reason;
  };
  const auto next_fields =
      [&lines, &cursor](const char* tag,
                        std::size_t field_count,
                        std::vector<std::string>* fields) {
        if (cursor >= lines.size()) return false;
        *fields = detail::split_fields(lines[cursor]);
        if (fields->size() != field_count + 1 ||
            (*fields)[0] != tag)
          return false;
        ++cursor;
        return true;
      };
  if (lines.size() < 2 || lines[0] != "mobile70-panel v1")
    return "MobileDeserializeInvalid:line=1:reason=header";
  if (lines[1] != "applied=false")
    return "MobileDeserializeInvalid:line=2:reason="
           "applied_not_false";
  cursor = 2;
  MobilePanel next;
  std::vector<std::string> fields;
  std::string value;
  std::int64_t i64 = 0;
  const auto str_field = [&fields, &value](std::size_t index,
                                           const char* key,
                                           std::string* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::unescape(value, out);
  };
  const auto float_field = [&fields, &value](std::size_t index,
                                             const char* key,
                                             float* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_f32(value, out);
  };
  const auto bool_field = [&fields, &value](std::size_t index,
                                            const char* key,
                                            bool* out) {
    return detail::field_value(fields, index, key, &value) &&
           detail::parse_bool(value, out);
  };
  const auto int_field = [&fields, &value, &i64](
                             std::size_t index, const char* key,
                             int* out) {
    if (!detail::field_value(fields, index, key, &value) ||
        !detail::parse_i64(value, &i64) ||
        i64 < -2147483648ll || i64 > 2147483647ll)
      return false;
    *out = static_cast<int>(i64);
    return true;
  };
  if (!next_fields("screen", 5, &fields) ||
      !int_field(1, "width_px", &next.screen.width_px) ||
      !int_field(2, "height_px", &next.screen.height_px) ||
      !int_field(3, "dpi", &next.screen.dpi) ||
      !detail::field_value(fields, 4, "orientation_mode",
                           &value) ||
      !detail::orientation_mode_from(
          value, &next.screen.orientation_mode) ||
      !detail::field_value(fields, 5, "current_orientation",
                           &value) ||
      !detail::device_orientation_from(
          value, &next.screen.current_orientation))
    return fail("screen_line");
  if (!next_fields("insets", 4, &fields) ||
      !float_field(1, "left_px", &next.insets.left_px) ||
      !float_field(2, "top_px", &next.insets.top_px) ||
      !float_field(3, "right_px", &next.insets.right_px) ||
      !float_field(4, "bottom_px", &next.insets.bottom_px))
    return fail("insets_line");
  if (!next_fields("notch", 6, &fields) ||
      !bool_field(1, "present", &next.notch.present) ||
      !detail::field_value(fields, 2, "edge", &value) ||
      !detail::screen_edge_from(value, &next.notch.edge) ||
      !float_field(3, "width_px", &next.notch.width_px) ||
      !float_field(4, "depth_px", &next.notch.depth_px) ||
      !float_field(5, "clearance_px",
                   &next.notch.clearance_px) ||
      !bool_field(6, "avoid", &next.notch.avoid))
    return fail("notch_line");
  if (!next_fields("touch", 4, &fields) ||
      !int_field(1, "multi_touch_points",
                 &next.touch.multi_touch_points) ||
      !bool_field(2, "haptic_enabled",
                  &next.touch.haptic_enabled) ||
      !float_field(3, "haptic_intensity",
                   &next.touch.haptic_intensity) ||
      !bool_field(4, "palm_rejection",
                  &next.touch.palm_rejection))
    return fail("touch_line");
  std::uint64_t count = 0;
  {
    const std::string prefix = "controls=";
    if (cursor >= lines.size() ||
        lines[cursor].compare(0, prefix.size(), prefix) != 0 ||
        !detail::parse_u64(lines[cursor].substr(prefix.size()),
                           &count) ||
        count > kMaxControls)
      return fail("controls_count");
    ++cursor;
  }
  for (std::uint64_t i = 0; i < count; ++i) {
    TouchControl control;
    if (!next_fields("control", 12, &fields) ||
        !str_field(1, "id", &control.id) ||
        !detail::field_value(fields, 2, "kind", &value) ||
        !detail::control_kind_from(value, &control.kind) ||
        !detail::field_value(fields, 3, "anchor", &value) ||
        !detail::anchor_from(value, &control.anchor) ||
        !float_field(4, "x", &control.x) ||
        !float_field(5, "y", &control.y) ||
        !float_field(6, "width", &control.width) ||
        !float_field(7, "height", &control.height) ||
        !float_field(8, "opacity", &control.opacity) ||
        !float_field(9, "deadzone", &control.deadzone) ||
        !float_field(10, "value", &control.value) ||
        !int_field(11, "z_order", &control.z_order) ||
        !bool_field(12, "enabled", &control.enabled))
      return fail("control_line");
    next.controls.push_back(control);
  }
  if (cursor != lines.size()) return fail("trailing_lines");
  const std::string err = validate_panel(next);
  if (!err.empty()) return err;
  *panel = next;
  return "";
}

}  // namespace wf::editor::mobile70
