// Seventieth cut B group: editor step 20 data
// layers -- mobile panel data (touch layout controls
// with safe-area / overlap / 44dp checks, safe-area
// insets, notch avoidance, portrait / landscape
// orientation rules, applied=false), XR panel data
// (comfort vignette / teleport vs smooth locomotion
// / snap vs smooth turning, 72/90/120 Hz frame-rate
// gate, IPD, foveated-rendering parameters,
// applied=false), cloud save panel data (slots,
// conflict-resolution policy, sync state machine,
// quota, checksum tamper refusal, synced=false).
// Each panel serialises deterministically and
// deserialises strictly and transactionally. Own
// main, single TU, header-only. Real-window GUI /
// real device / real touch / real headset / real
// tracking / real network / real cloud NOT_VERIFIED.
//
// Build: g++ -std=c++20 -Iinclude -Ithird_party -O0
//   -Wall -Wextra tests/test_editor70.cpp
//   -o ~/.cache/wf70/t70editor
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cloudsave70.h"
#include "weftforge/editor/editor_mobile70.h"
#include "weftforge/editor/editor_xr70.h"

namespace {
int g_checks = 0;
int g_fail = 0;
void check(bool cond, const char* what) {
  ++g_checks;
  if (!cond) {
    ++g_fail;
    std::printf("FAIL %s\n", what);
  }
}
bool contains(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
bool near(double a, double b, double eps = 1e-4) {
  return std::fabs(a - b) <= eps;
}
std::string replaced(std::string text, const std::string& from,
                     const std::string& to) {
  const std::size_t at = text.find(from);
  if (at != std::string::npos)
    text.replace(at, from.size(), to);
  return text;
}
const float kNan = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ---- Mobile ------------------------------------------------
namespace mob = wf::editor::mobile70;

mob::TouchControl control(const std::string& id,
                          mob::ControlKind kind,
                          mob::Anchor anchor, float x, float y,
                          float width, float height) {
  mob::TouchControl entry;
  entry.id = id;
  entry.kind = kind;
  entry.anchor = anchor;
  entry.x = x;
  entry.y = y;
  entry.width = width;
  entry.height = height;
  return entry;
}

void test_mobile_defaults() {
  check(!mob::kRealWindowVerified && !mob::kRealDeviceVerified &&
            !mob::kRealTouchVerified,
        "mobile caliber flags false");
  const mob::MobilePanel panel = mob::default_panel();
  check(mob::validate_panel(panel).empty(),
        "default mobile panel valid");
  check(!panel.applied, "default mobile applied false");
  check(mob::is_landscape(panel.screen.current_orientation) &&
            !mob::is_portrait(panel.screen.current_orientation),
        "default landscape orientation");
  check(near(mob::aspect_ratio(panel.screen), 2400.0 / 1080.0),
        "default aspect ratio");
  const mob::SafeRect safe = mob::safe_rect(panel);
  check(near(safe.x, 0.04) && near(safe.width, 0.94),
        "safe rect x from notch inset");
  check(near(safe.y, 24.0 / 1080.0) &&
            near(safe.height, 1.0 - 48.0 / 1080.0),
        "safe rect y from insets");
  const mob::TouchControl* stick =
      panel.find_control("move_stick");
  check(stick != nullptr &&
            near(mob::control_width_dp(panel, *stick), 128.0),
        "stick width dp");
  check(stick != nullptr &&
            mob::control_height_dp(panel, *stick) >= 44.0f,
        "stick height above 44dp");
  const mob::TouchControl* jump =
      panel.find_control("jump_button");
  check(stick != nullptr && jump != nullptr &&
            mob::overlap_area(*stick, *jump) == 0.0f,
        "stick and jump zones do not overlap");
  const mob::MobileReport report = mob::report_mobile(panel);
  check(report.ok() && !report.applied && report.landscape,
        "mobile report ok applied false");
  check(report.control_count == 4 && report.enabled_count == 4 &&
            report.joystick_count == 1 &&
            report.overlap_pairs == 0 && report.notch_avoided,
        "mobile report counts");
  check(contains(mob::describe_panel(panel), "applied=false") &&
            contains(mob::describe_panel(panel), "NOT_VERIFIED") &&
            contains(mob::describe_panel(panel),
                     "notch_avoided=true"),
        "mobile describe plain caliber");
  check(contains(mob::apply_layout(panel),
                 "MobileApplyRefused") &&
            contains(mob::apply_layout(panel),
                     "real_device=NOT_VERIFIED") &&
            contains(mob::apply_layout(panel),
                     "real_touch=NOT_VERIFIED"),
        "apply_layout refused named");
  mob::MobilePanel applied = panel;
  applied.applied = true;
  check(contains(mob::validate_panel(applied),
                 "MobileAppliedInDataLayer"),
        "applied true refused named");
}

void test_mobile_screen_notch_touch() {
  mob::MobilePanel panel = mob::default_panel();
  mob::ScreenSettings screen = panel.screen;
  screen.current_orientation = mob::DeviceOrientation::Portrait;
  check(contains(mob::set_screen(&panel, screen),
                 "MobileOrientationAspectMismatch"),
        "portrait on landscape dims refused named");
  check(panel == mob::default_panel(),
        "refused set_screen transactional");
  screen = panel.screen;
  screen.orientation_mode = mob::OrientationMode::PortraitOnly;
  check(contains(mob::set_screen(&panel, screen),
                 "MobileOrientationModeMismatch"),
        "portrait_only with landscape refused named");
  screen = panel.screen;
  screen.width_px = screen.height_px;
  check(contains(mob::validate_screen(screen),
                 "MobileScreenSquareAmbiguous"),
        "square screen refused named");
  screen = panel.screen;
  screen.dpi = 10;
  check(contains(mob::validate_screen(screen), "dpi=10"),
        "dpi under range named");
  screen.width_px = 100;
  screen.dpi = 420;
  check(contains(mob::validate_screen(screen), "width_px=100"),
        "width under range named");
  mob::SafeInsets insets = panel.insets;
  insets.left_px = 50.0f;
  check(contains(mob::set_insets(&panel, insets),
                 "MobileNotchNotAvoided"),
        "inset below notch depth+clearance refused named");
  check(panel == mob::default_panel(),
        "refused set_insets transactional");
  insets = panel.insets;
  insets.left_px = -1.0f;
  check(contains(mob::set_insets(&panel, insets),
                 "left_px=-1"),
        "negative inset named");
  insets.left_px = 700.0f;
  check(contains(mob::set_insets(&panel, insets),
                 "left_px=700"),
        "inset over quarter screen named");
  mob::NotchSettings notch = panel.notch;
  notch.edge = mob::ScreenEdge::None;
  check(contains(mob::set_notch(&panel, notch),
                 "MobileNotchEdgeMissing"),
        "notch without edge refused named");
  notch = panel.notch;
  notch.depth_px = 250.0f;
  check(contains(mob::set_notch(&panel, notch),
                 "depth_px=250"),
        "notch depth over range named");
  notch = panel.notch;
  notch.width_px = 2000.0f;
  check(contains(mob::set_notch(&panel, notch),
                 "width_px=2000"),
        "notch wider than edge named");
  notch = mob::NotchSettings{};
  notch.present = false;
  notch.edge = mob::ScreenEdge::None;
  notch.width_px = 0.0f;
  notch.depth_px = 0.0f;
  notch.clearance_px = 0.0f;
  notch.avoid = true;
  check(contains(mob::set_notch(&panel, notch),
                 "MobileNotchAvoidWithoutNotch"),
        "avoid without notch refused named");
  notch.avoid = false;
  notch.depth_px = 40.0f;
  check(contains(mob::set_notch(&panel, notch),
                 "MobileNotchAbsentWithGeometry"),
        "absent notch with geometry refused named");
  notch.depth_px = 0.0f;
  check(mob::set_notch(&panel, notch).empty() &&
            mob::report_mobile(panel).notch_avoided,
        "no notch panel valid");
  panel = mob::default_panel();
  mob::TouchSettings touch = panel.touch;
  touch.haptic_enabled = false;
  check(contains(mob::set_touch(&panel, touch),
                 "MobileHapticIntensityWhileOff"),
        "haptic intensity while off refused named");
  touch = panel.touch;
  touch.haptic_intensity = 0.01f;
  check(contains(mob::set_touch(&panel, touch),
                 "MobileHapticIntensityTooLow"),
        "haptic intensity too low refused named");
  touch = panel.touch;
  touch.multi_touch_points = 0;
  check(contains(mob::set_touch(&panel, touch),
                 "multi_touch_points=0"),
        "zero touch points named");
  touch.multi_touch_points = 11;
  check(contains(mob::set_touch(&panel, touch),
                 "multi_touch_points=11"),
        "touch points over range named");
  touch = panel.touch;
  touch.haptic_intensity = kNan;
  check(contains(mob::set_touch(&panel, touch),
                 "haptic_intensity=nan"),
        "haptic nan named");
  check(panel == mob::default_panel(),
        "refused set_touch transactional");
}

void test_mobile_controls() {
  mob::MobilePanel panel = mob::default_panel();
  const mob::TouchControl overlap = control(
      "overlap_button", mob::ControlKind::Button,
      mob::Anchor::BottomLeft, 0.10f, 0.65f, 0.07f, 0.16f);
  check(contains(mob::add_control(&panel, overlap),
                 "MobileControlOverlap:id=move_stick"),
        "button overlapping joystick refused named");
  check(panel.controls.size() == 4,
        "refused add_control transactional");
  const mob::TouchControl outside = control(
      "edge_button", mob::ControlKind::Button,
      mob::Anchor::BottomLeft, 0.01f, 0.65f, 0.07f, 0.16f);
  check(contains(mob::add_control(&panel, outside),
                 "MobileControlOutsideSafeArea"),
        "control inside notch inset refused named");
  const mob::TouchControl small = control(
      "tiny_button", mob::ControlKind::Button,
      mob::Anchor::BottomCenter, 0.50f, 0.80f, 0.02f, 0.05f);
  check(contains(mob::add_control(&panel, small),
                 "MobileTouchTargetTooSmall"),
        "target below 44dp refused named");
  const mob::TouchControl anchor_bad = control(
      "anchor_button", mob::ControlKind::Button,
      mob::Anchor::TopLeft, 0.60f, 0.80f, 0.07f, 0.16f);
  check(contains(mob::add_control(&panel, anchor_bad),
                 "MobileControlAnchorMismatch"),
        "anchor against rect refused named");
  mob::TouchControl deadzone = control(
      "dead_button", mob::ControlKind::Button,
      mob::Anchor::BottomCenter, 0.46f, 0.80f, 0.07f, 0.16f);
  deadzone.deadzone = 0.2f;
  check(contains(mob::add_control(&panel, deadzone),
                 "MobileDeadzoneOnNonJoystick"),
        "deadzone on button refused named");
  mob::TouchControl toggle = control(
      "music_toggle", mob::ControlKind::Toggle,
      mob::Anchor::TopCenter, 0.46f, 0.06f, 0.08f, 0.12f);
  toggle.value = 0.5f;
  check(contains(mob::add_control(&panel, toggle),
                 "MobileToggleValueInvalid"),
        "toggle half value refused named");
  toggle.value = 1.0f;
  check(mob::add_control(&panel, toggle).empty(),
        "toggle on valid");
  check(contains(mob::add_control(&panel, toggle),
                 "MobileControlIdDuplicate"),
        "duplicate control id refused named");
  mob::TouchControl slider = control(
      "volume_slider", mob::ControlKind::Slider,
      mob::Anchor::BottomCenter, 0.42f, 0.80f, 0.16f, 0.12f);
  slider.value = 1.5f;
  check(contains(mob::add_control(&panel, slider), "value=1.5"),
        "slider value over range named");
  slider.value = 0.5f;
  slider.opacity = 0.05f;
  check(contains(mob::add_control(&panel, slider),
                 "opacity=0.05"),
        "opacity under range named");
  slider.opacity = kInf;
  check(contains(mob::add_control(&panel, slider),
                 "opacity=inf"),
        "opacity inf named");
  slider.opacity = 0.85f;
  check(mob::add_control(&panel, slider).empty(),
        "slider valid");
  mob::TouchControl bad_id = slider;
  bad_id.id = "bad id!";
  bad_id.y = 0.06f;
  bad_id.anchor = mob::Anchor::TopCenter;
  check(contains(mob::add_control(&panel, bad_id),
                 "MobileControlIdInvalid"),
        "bad control id refused named");
  check(contains(mob::remove_control(&panel, "nope"),
                 "MobileControlUnknown:id=nope"),
        "remove unknown control refused named");
  mob::TouchControl ghost = slider;
  ghost.id = "ghost_slider";
  check(contains(mob::set_control(&panel, ghost),
                 "MobileControlUnknown"),
        "set unknown control refused named");
  slider.value = 0.25f;
  check(mob::set_control(&panel, slider).empty() &&
            panel.find_control("volume_slider")->value == 0.25f,
        "set_control edits value");
  check(mob::remove_control(&panel, "volume_slider").empty() &&
            panel.find_control("volume_slider") == nullptr,
        "remove_control works");
  // Disabled controls may overlap: they take no touch.
  mob::TouchControl disabled = overlap;
  disabled.id = "disabled_button";
  disabled.enabled = false;
  check(mob::add_control(&panel, disabled).empty(),
        "disabled overlapping control valid");
  // Joystick aspect and stick count rules.
  mob::MobilePanel aspect = mob::default_panel();
  aspect.controls[0].width = 0.30f;
  aspect.controls[0].height = 0.12f;
  check(contains(mob::validate_panel(aspect),
                 "MobileJoystickAspectInvalid"),
        "stretched joystick refused named");
  mob::MobilePanel dual = mob::default_panel();
  check(mob::remove_control(&dual, "jump_button").empty() &&
            mob::remove_control(&dual, "fire_button").empty(),
        "dual stick setup removes buttons");
  mob::TouchControl stick2 = control(
      "aim_stick", mob::ControlKind::VirtualJoystick,
      mob::Anchor::BottomRight, 0.76f, 0.58f, 0.14f, 0.32f);
  stick2.deadzone = 0.1f;
  check(mob::add_control(&dual, stick2).empty() &&
            mob::report_mobile(dual).joystick_count == 2,
        "dual stick valid");
  mob::TouchSettings one_point = dual.touch;
  one_point.multi_touch_points = 1;
  check(contains(mob::set_touch(&dual, one_point),
                 "MobileMultiTouchTooFewForDualStick"),
        "dual stick one touch point refused named");
  mob::TouchControl stick3 = control(
      "third_stick", mob::ControlKind::VirtualJoystick,
      mob::Anchor::TopLeft, 0.06f, 0.06f, 0.14f, 0.32f);
  check(contains(mob::add_control(&dual, stick3),
                 "MobileJoystickCountInvalid"),
        "third joystick refused named");
}

void test_mobile_portrait_and_serialize() {
  mob::MobilePanel panel;
  panel.screen.width_px = 1080;
  panel.screen.height_px = 2400;
  panel.screen.orientation_mode =
      mob::OrientationMode::PortraitOnly;
  panel.screen.current_orientation =
      mob::DeviceOrientation::Portrait;
  panel.insets.left_px = 24.0f;
  panel.insets.top_px = 80.0f;
  panel.insets.right_px = 24.0f;
  panel.insets.bottom_px = 48.0f;
  panel.notch.present = true;
  panel.notch.edge = mob::ScreenEdge::Top;
  panel.notch.width_px = 320.0f;
  panel.notch.depth_px = 64.0f;
  panel.notch.clearance_px = 16.0f;
  panel.notch.avoid = true;
  mob::TouchControl stick = control(
      "move_stick", mob::ControlKind::VirtualJoystick,
      mob::Anchor::BottomLeft, 0.06f, 0.72f, 0.30f, 0.14f);
  stick.deadzone = 0.15f;
  panel.controls.push_back(stick);
  panel.controls.push_back(control(
      "jump_button", mob::ControlKind::Button,
      mob::Anchor::BottomRight, 0.66f, 0.72f, 0.24f, 0.14f));
  check(mob::validate_panel(panel).empty(),
        "portrait panel with top notch valid");
  check(!mob::report_mobile(panel).landscape,
        "portrait report not landscape");
  panel.screen.orientation_mode = mob::OrientationMode::AutoRotate;
  panel.screen.current_orientation =
      mob::DeviceOrientation::PortraitUpsideDown;
  check(mob::validate_panel(panel).empty(),
        "auto rotate upside down valid");
  const mob::MobilePanel original = mob::default_panel();
  const mob::SerializeResult first =
      mob::serialize_panel(original);
  const mob::SerializeResult second =
      mob::serialize_panel(original);
  check(first.ok() && !first.applied &&
            first.text == second.text,
        "mobile serialize deterministic applied false");
  check(contains(first.text, "mobile70-panel v1") &&
            contains(first.text, "applied=false") &&
            contains(first.text, "kind=virtual_joystick"),
        "mobile serialize plain fields");
  mob::MobilePanel restored;
  check(mob::deserialize_panel(first.text, &restored).empty() &&
            restored == original,
        "mobile round trip exact");
  mob::MobilePanel target = original;
  check(contains(mob::deserialize_panel(
                     replaced(first.text, "applied=false",
                              "applied=true"),
                     &target),
                 "applied_not_false") &&
            target == original,
        "mobile applied tamper refused transactional");
  check(contains(mob::deserialize_panel(
                     replaced(first.text, "left_px=96", "left_px=200"),
                     &target),
                 "MobileControlOutsideSafeArea") &&
            target == original,
        "mobile safe-area tamper refused transactional");
  check(contains(mob::deserialize_panel(
                     replaced(first.text, "landscape_left",
                              "sideways"),
                     &target),
                 "MobileDeserializeInvalid") &&
            target == original,
        "mobile bad enum refused transactional");
  check(contains(mob::deserialize_panel(first.text + "extra\n",
                                        &target),
                 "trailing_lines") &&
            target == original,
        "mobile trailing lines refused transactional");
  check(contains(mob::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == original,
        "mobile bad header refused transactional");
  mob::MobilePanel broken = original;
  broken.applied = true;
  check(!mob::serialize_panel(broken).ok(),
        "mobile serialize invalid panel refused");
}

// ---- XR ----------------------------------------------------
namespace xr = wf::editor::xr70;

void test_xr_defaults_and_gate() {
  check(!xr::kRealWindowVerified && !xr::kRealHeadsetVerified &&
            !xr::kRealTrackingVerified,
        "xr caliber flags false");
  const xr::XrPanel panel = xr::default_panel();
  check(xr::validate_panel(panel).empty(),
        "default xr panel valid");
  check(!panel.applied, "default xr applied false");
  check(xr::refresh_supported(72) && xr::refresh_supported(90) &&
            xr::refresh_supported(120) &&
            !xr::refresh_supported(60) &&
            !xr::refresh_supported(144),
        "refresh gate 72/90/120 only");
  check(near(xr::frame_budget_ms(panel.display), 1000.0 / 90.0),
        "90hz frame budget");
  check(near(xr::frame_headroom_ms(panel.display),
             1000.0 / 90.0 - 9.0),
        "frame headroom");
  check(near(xr::pixels_per_degree(panel.display), 18.32),
        "pixels per degree");
  check(xr::total_eye_pixels(panel.display) ==
            2ull * 1832ull * 1920ull,
        "total eye pixels both eyes");
  const xr::XrReport report = xr::report_xr(panel);
  check(report.ok() && !report.applied &&
            report.refresh_hz == 90 && report.vignette_active &&
            report.foveation_active,
        "xr report ok applied false");
  check(contains(xr::describe_panel(panel), "applied=false") &&
            contains(xr::describe_panel(panel), "NOT_VERIFIED") &&
            contains(xr::describe_panel(panel), "ipd_mm=64"),
        "xr describe plain caliber");
  check(contains(xr::start_session(panel), "XrSessionRefused") &&
            contains(xr::start_session(panel),
                     "real_headset=NOT_VERIFIED") &&
            contains(xr::start_session(panel),
                     "real_tracking=NOT_VERIFIED"),
        "start_session refused named");
  xr::XrPanel applied = panel;
  applied.applied = true;
  check(contains(xr::validate_panel(applied),
                 "XrAppliedInDataLayer"),
        "xr applied true refused named");
  xr::DisplaySettings display = panel.display;
  display.refresh_hz = 60;
  check(contains(xr::validate_display(display),
                 "XrRefreshRateNotSupported:refresh_hz=60"),
        "60hz refused named");
  display.refresh_hz = 72;
  display.frame_time_ms = 13.0f;
  check(xr::validate_display(display).empty(),
        "72hz 13ms inside budget valid");
  display.refresh_hz = 120;
  check(contains(xr::validate_display(display),
                 "XrFrameBudgetExceeded"),
        "120hz 13ms over budget refused named");
  display.frame_time_ms = 8.0f;
  check(xr::validate_display(display).empty(),
        "120hz 8ms inside budget valid");
  display = panel.display;
  display.frame_time_ms = kNan;
  check(contains(xr::validate_display(display),
                 "frame_time_ms=nan"),
        "frame time nan named");
  display = panel.display;
  display.ipd_mm = 49.0f;
  check(contains(xr::validate_display(display), "ipd_mm=49"),
        "ipd under range named");
  display.ipd_mm = 81.0f;
  check(contains(xr::validate_display(display), "ipd_mm=81"),
        "ipd over range named");
  display.ipd_mm = 58.0f;
  check(xr::validate_display(display).empty(),
        "ipd 58 valid");
  display = panel.display;
  display.fov_deg = 70.0f;
  check(contains(xr::validate_display(display), "fov_deg=70"),
        "fov under range named");
  display = panel.display;
  display.render_scale = 2.5f;
  check(contains(xr::validate_display(display),
                 "render_scale=2.5"),
        "render scale over range named");
  display = panel.display;
  display.per_eye_width_px = 100;
  check(contains(xr::validate_display(display),
                 "per_eye_width_px=100"),
        "eye width under range named");
  xr::XrPanel edited = panel;
  display = panel.display;
  display.refresh_hz = 120;
  check(contains(xr::set_display(&edited, display),
                 "XrFrameBudgetExceeded") &&
            edited == panel,
        "refused set_display transactional");
  display.frame_time_ms = 7.5f;
  check(xr::set_display(&edited, display).empty() &&
            edited.display.refresh_hz == 120,
        "set_display 120hz valid");
}

void test_xr_comfort() {
  const xr::XrPanel panel = xr::default_panel();
  xr::ComfortSettings comfort = panel.comfort;
  comfort.vignette_mode = xr::VignetteMode::Off;
  check(contains(xr::validate_comfort(comfort),
                 "XrVignetteParamsWhileOff"),
        "vignette params while off refused named");
  comfort.vignette_strength = 0.0f;
  comfort.vignette_inner_radius = 0.0f;
  check(xr::validate_comfort(comfort).empty(),
        "vignette off clean valid");
  comfort = panel.comfort;
  comfort.vignette_strength = 0.0f;
  check(contains(xr::validate_comfort(comfort),
                 "vignette_strength=0"),
        "vignette on zero strength named");
  comfort = panel.comfort;
  comfort.vignette_inner_radius = 0.1f;
  check(contains(xr::validate_comfort(comfort),
                 "vignette_inner_radius=0.1"),
        "vignette radius under range named");
  comfort = panel.comfort;
  comfort.vignette_mode = xr::VignetteMode::Always;
  check(xr::validate_comfort(comfort).empty(),
        "vignette always valid");
  comfort = panel.comfort;
  comfort.smooth_speed_mps = 2.0f;
  check(contains(xr::validate_comfort(comfort),
                 "XrSmoothSpeedWithoutSmoothLocomotion"),
        "smooth speed under teleport refused named");
  comfort.locomotion = xr::LocomotionMode::Smooth;
  check(xr::validate_comfort(comfort).empty(),
        "smooth locomotion with speed valid");
  comfort.smooth_speed_mps = 0.0f;
  check(contains(xr::validate_comfort(comfort),
                 "smooth_speed_mps=0"),
        "smooth locomotion zero speed named");
  comfort.smooth_speed_mps = 7.0f;
  check(contains(xr::validate_comfort(comfort),
                 "smooth_speed_mps=7"),
        "smooth speed over range named");
  comfort = panel.comfort;
  comfort.locomotion = xr::LocomotionMode::RoomScaleOnly;
  check(xr::validate_comfort(comfort).empty(),
        "room scale only valid");
  comfort.seated = true;
  comfort.eye_height_m = 1.2f;
  check(contains(xr::validate_comfort(comfort),
                 "XrSeatedWithRoomScaleLocomotion"),
        "seated room scale refused named");
  comfort = panel.comfort;
  comfort.seated = true;
  check(contains(xr::validate_comfort(comfort),
                 "XrSeatedEyeHeightTooHigh"),
        "seated standing eye height refused named");
  comfort.eye_height_m = 1.2f;
  check(xr::validate_comfort(comfort).empty(),
        "seated teleport valid");
  comfort = panel.comfort;
  comfort.snap_angle_deg = 20.0f;
  check(contains(xr::validate_comfort(comfort),
                 "XrSnapAngleNotAllowed"),
        "snap 20deg refused named");
  check(xr::snap_angle_allowed(15.0f) &&
            xr::snap_angle_allowed(45.0f) &&
            !xr::snap_angle_allowed(20.0f),
        "snap angle set");
  comfort = panel.comfort;
  comfort.smooth_turn_deg_per_sec = 45.0f;
  check(contains(xr::validate_comfort(comfort),
                 "XrSmoothTurnRateWithSnapTurn"),
        "smooth rate with snap refused named");
  comfort = panel.comfort;
  comfort.turn_mode = xr::TurnMode::Smooth;
  check(contains(xr::validate_comfort(comfort),
                 "XrSnapAngleWithSmoothTurn"),
        "snap angle with smooth turn refused named");
  comfort.snap_angle_deg = 0.0f;
  comfort.smooth_turn_deg_per_sec = 10.0f;
  check(contains(xr::validate_comfort(comfort),
                 "smooth_turn_deg_per_sec=10"),
        "smooth turn rate under range named");
  comfort.smooth_turn_deg_per_sec = 60.0f;
  check(xr::validate_comfort(comfort).empty(),
        "smooth turn valid");
  comfort = panel.comfort;
  comfort.turn_mode = xr::TurnMode::None;
  check(contains(xr::validate_comfort(comfort),
                 "XrTurnParamsWithoutTurnMode"),
        "turn params without mode refused named");
  comfort.snap_angle_deg = 0.0f;
  check(xr::validate_comfort(comfort).empty(),
        "no turn clean valid");
  comfort.eye_height_m = kInf;
  check(contains(xr::validate_comfort(comfort),
                 "eye_height_m=inf"),
        "eye height inf named");
  xr::XrPanel edited = panel;
  comfort = panel.comfort;
  comfort.locomotion = xr::LocomotionMode::Smooth;
  comfort.smooth_speed_mps = 1.5f;
  check(xr::set_comfort(&edited, comfort).empty() &&
            edited.comfort.locomotion ==
                xr::LocomotionMode::Smooth,
        "set_comfort smooth valid");
}

void test_xr_foveation_guardian_serialize() {
  const xr::XrPanel panel = xr::default_panel();
  xr::FoveationSettings foveation = panel.foveation;
  foveation.level = xr::FoveatedLevel::Off;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "XrFoveationParamsWhileOff"),
        "foveation params while off refused named");
  foveation.inner_radius_deg = 0.0f;
  foveation.outer_radius_deg = 0.0f;
  foveation.peripheral_density = 0.0f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "XrEyeTrackedFoveationWhileOff"),
        "eye tracked while off refused named");
  foveation.eye_tracked = false;
  check(xr::validate_foveation(panel.display, foveation).empty(),
        "foveation off clean valid");
  foveation = panel.foveation;
  foveation.inner_radius_deg = 40.0f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "XrFoveationRadiiInverted"),
        "inverted foveation radii refused named");
  foveation = panel.foveation;
  foveation.outer_radius_deg = 60.0f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "outer_radius_deg=60"),
        "foveation beyond half fov named");
  foveation = panel.foveation;
  foveation.peripheral_density = 0.9f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "XrFoveationDensityAboveLevelCap"),
        "medium density over cap refused named");
  foveation.level = xr::FoveatedLevel::Low;
  foveation.peripheral_density = 0.7f;
  check(xr::validate_foveation(panel.display, foveation).empty(),
        "low foveation density valid");
  foveation.level = xr::FoveatedLevel::High;
  foveation.peripheral_density = 0.35f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "level=high"),
        "high density over cap refused named");
  foveation.peripheral_density = 0.0f;
  check(contains(xr::validate_foveation(panel.display,
                                        foveation),
                 "peripheral_density=0"),
        "peripheral density zero named");
  xr::GuardianSettings guardian = panel.guardian;
  guardian.enabled = false;
  check(contains(xr::validate_guardian(guardian),
                 "XrGuardianParamsWhileDisabled"),
        "guardian params while disabled refused named");
  guardian.radius_m = 0.0f;
  guardian.warning_distance_m = 0.0f;
  check(xr::validate_guardian(guardian).empty(),
        "guardian disabled clean valid");
  guardian = panel.guardian;
  guardian.radius_m = 0.2f;
  check(contains(xr::validate_guardian(guardian), "radius_m=0.2"),
        "guardian radius under range named");
  guardian = panel.guardian;
  guardian.warning_distance_m = guardian.radius_m;
  check(contains(xr::validate_guardian(guardian),
                 "XrGuardianWarningBeyondRadius"),
        "warning at radius refused named");
  guardian.warning_distance_m = 0.01f;
  check(contains(xr::validate_guardian(guardian),
                 "warning_distance_m=0.01"),
        "warning under range named");
  xr::XrPanel edited = panel;
  foveation = panel.foveation;
  foveation.level = xr::FoveatedLevel::Off;
  foveation.inner_radius_deg = 0.0f;
  foveation.outer_radius_deg = 0.0f;
  foveation.peripheral_density = 0.0f;
  foveation.eye_tracked = false;
  check(xr::set_foveation(&edited, foveation).empty() &&
            !xr::report_xr(edited).foveation_active,
        "set_foveation off valid");
  guardian = panel.guardian;
  guardian.enabled = false;
  guardian.radius_m = 0.0f;
  guardian.warning_distance_m = 0.0f;
  check(xr::set_guardian(&edited, guardian).empty(),
        "set_guardian disabled valid");
  const xr::SerializeResult first = xr::serialize_panel(panel);
  const xr::SerializeResult second = xr::serialize_panel(panel);
  check(first.ok() && !first.applied &&
            first.text == second.text,
        "xr serialize deterministic applied false");
  check(contains(first.text, "xr70-panel v1") &&
            contains(first.text, "refresh_hz=90") &&
            contains(first.text, "ipd_mm=64"),
        "xr serialize plain fields");
  xr::XrPanel restored;
  check(xr::deserialize_panel(first.text, &restored).empty() &&
            restored == panel,
        "xr round trip exact");
  xr::XrPanel target = panel;
  check(contains(xr::deserialize_panel(
                     replaced(first.text, "applied=false",
                              "applied=true"),
                     &target),
                 "applied_not_false") &&
            target == panel,
        "xr applied tamper refused transactional");
  check(contains(xr::deserialize_panel(
                     replaced(first.text, "refresh_hz=90",
                              "refresh_hz=60"),
                     &target),
                 "XrRefreshRateNotSupported") &&
            target == panel,
        "xr refresh tamper refused transactional");
  check(contains(xr::deserialize_panel(
                     replaced(first.text, "locomotion=teleport",
                              "locomotion=fly"),
                     &target),
                 "XrDeserializeInvalid") &&
            target == panel,
        "xr bad enum refused transactional");
  check(contains(
            xr::deserialize_panel(first.text + "extra\n", &target),
            "trailing_lines") &&
            target == panel,
        "xr trailing lines refused transactional");
  check(contains(xr::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == panel,
        "xr bad header refused transactional");
}

// ---- Cloud save --------------------------------------------
namespace cloud = wf::editor::cloudsave70;

cloud::SaveSlot written_slot(const std::string& id,
                             std::uint64_t size_bytes,
                             std::uint64_t version) {
  cloud::SaveSlot slot;
  slot.id = id;
  slot.display_name = "Save " + id;
  slot.size_bytes = size_bytes;
  slot.version = version;
  slot.updated_at_unix = 1766707200;
  slot.device_id = "device_a";
  cloud::seal_slot(&slot);
  return slot;
}

void test_cloud_defaults_quota_sync() {
  check(!cloud::kRealWindowVerified &&
            !cloud::kRealNetworkVerified &&
            !cloud::kRealCloudVerified,
        "cloud caliber flags false");
  const cloud::CloudSavePanel panel = cloud::default_panel();
  check(cloud::validate_panel(panel).empty(),
        "default cloud panel valid");
  check(!panel.synced, "default cloud synced false");
  check(cloud::quota_used_bytes(panel) == 2097152ull,
        "quota used bytes");
  check(cloud::quota_free_bytes(panel) ==
            104857600ull - 2097152ull,
        "quota free bytes");
  check(near(cloud::quota_used_percent(panel), 2.0),
        "quota used percent");
  const cloud::CloudSaveReport report =
      cloud::report_cloudsave(panel);
  check(report.ok() && !report.synced &&
            report.slot_count == 2 && report.written_count == 1 &&
            report.pending_count == 1 &&
            report.conflict_count == 0,
        "cloud report ok synced false");
  check(contains(cloud::describe_panel(panel), "synced=false") &&
            contains(cloud::describe_panel(panel),
                     "NOT_VERIFIED") &&
            contains(cloud::describe_panel(panel),
                     "policy=last_write_wins"),
        "cloud describe plain caliber");
  check(contains(cloud::sync_now(panel),
                 "CloudSaveSyncRefused") &&
            contains(cloud::sync_now(panel),
                     "real_network=NOT_VERIFIED") &&
            contains(cloud::sync_now(panel),
                     "real_cloud=NOT_VERIFIED"),
        "sync_now refused named");
  cloud::CloudSavePanel synced = panel;
  synced.synced = true;
  check(contains(cloud::validate_panel(synced),
                 "CloudSaveSyncedInDataLayer"),
        "synced true refused named");
  cloud::QuotaSettings quota = panel.quota;
  quota.quota_bytes = 0;
  check(contains(cloud::validate_quota(quota),
                 "CloudSaveQuotaBytesInvalid"),
        "zero quota refused named");
  quota = panel.quota;
  quota.max_slot_bytes = quota.quota_bytes + 1;
  check(contains(cloud::validate_quota(quota),
                 "CloudSaveMaxSlotBytesInvalid"),
        "slot cap over quota refused named");
  quota = panel.quota;
  quota.max_slots = 0;
  check(contains(cloud::validate_quota(quota), "max_slots=0"),
        "max slots zero named");
  quota.max_slots = 65;
  check(contains(cloud::validate_quota(quota), "max_slots=65"),
        "max slots over cap named");
  quota = panel.quota;
  quota.retention_versions = 0;
  check(contains(cloud::validate_quota(quota),
                 "retention_versions=0"),
        "retention zero named");
  quota.retention_versions = 101;
  check(contains(cloud::validate_quota(quota),
                 "retention_versions=101"),
        "retention over cap named");
  cloud::SyncSettings sync = panel.sync;
  sync.sync_interval_sec = 30;
  check(contains(cloud::validate_sync(sync),
                 "sync_interval_sec=30"),
        "sync interval under range named");
  sync = panel.sync;
  sync.auto_sync = false;
  check(contains(cloud::validate_sync(sync),
                 "CloudSaveSyncIntervalWhileAutoSyncOff"),
        "interval while auto sync off refused named");
  sync.sync_interval_sec = 0;
  check(cloud::validate_sync(sync).empty(),
        "auto sync off clean valid");
  sync = panel.sync;
  sync.encryption_enabled = true;
  check(contains(cloud::validate_sync(sync),
                 "CloudSaveEncryptionWithoutKeyRef"),
        "encryption without key ref refused named");
  sync.key_ref = "key_main";
  check(cloud::validate_sync(sync).empty(),
        "encryption with key ref valid");
  sync.encryption_enabled = false;
  check(contains(cloud::validate_sync(sync),
                 "CloudSaveKeyRefWhileEncryptionOff"),
        "key ref while encryption off refused named");
  cloud::CloudSavePanel edited = panel;
  quota = panel.quota;
  quota.max_slots = 1;
  check(contains(cloud::set_quota(&edited, quota),
                 "CloudSaveSlotCountOverQuota") &&
            edited == panel,
        "slot count over quota refused transactional");
  sync = panel.sync;
  sync.policy = cloud::ConflictPolicy::Manual;
  check(cloud::set_sync(&edited, sync).empty() &&
            edited.sync.policy == cloud::ConflictPolicy::Manual,
        "set_sync manual policy valid");
}

void test_cloud_slots_checksum() {
  cloud::CloudSavePanel panel = cloud::default_panel();
  check(contains(cloud::add_slot(&panel, panel.slots[0]),
                 "CloudSaveSlotIdDuplicate"),
        "duplicate slot id refused named");
  check(contains(cloud::remove_slot(&panel, "nope"),
                 "CloudSaveSlotUnknown:id=nope"),
        "remove unknown slot refused named");
  cloud::SaveSlot slot = written_slot("slot_b", 1024, 1);
  check(cloud::add_slot(&panel, slot).empty() &&
            panel.find_slot("slot_b") != nullptr,
        "add written slot valid");
  check(cloud::remove_slot(&panel, "slot_b").empty() &&
            panel.find_slot("slot_b") == nullptr,
        "remove slot works");
  slot = written_slot("slot_big", 10485761ull, 1);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveSlotOverSizeCap"),
        "slot over size cap refused named");
  slot = cloud::SaveSlot{};
  slot.id = "slot_bad_empty";
  slot.display_name = "Bad empty";
  slot.version = 3;
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveEmptySlotWithData"),
        "empty slot with version refused named");
  slot = written_slot("slot_v0", 1024, 0);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveWrittenSlotVersionZero"),
        "written slot version zero refused named");
  slot = written_slot("slot_notime", 1024, 1);
  slot.updated_at_unix = 0;
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveWrittenSlotWithoutTimestamp"),
        "written slot without timestamp refused named");
  slot = written_slot("slot_nodevice", 1024, 1);
  slot.device_id = "bad device!";
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveSlotDeviceIdInvalid"),
        "bad device id refused named");
  slot = written_slot("slot_err", 1024, 1);
  slot.state = cloud::SyncState::Error;
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveErrorStateWithoutCode"),
        "error state without code refused named");
  slot.state = cloud::SyncState::Idle;
  slot.error_code = "net_down";
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveErrorCodeOutsideErrorState"),
        "error code outside error refused named");
  slot.error_code.clear();
  slot.state = cloud::SyncState::Conflict;
  cloud::seal_slot(&slot);
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveConflictUnderAutomaticPolicy"),
        "conflict under last-write-wins refused named");
  // Tamper: change a field without re-sealing.
  slot = written_slot("slot_tamper", 1024, 1);
  slot.size_bytes = 2048;
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveChecksumMismatch") &&
            contains(cloud::add_slot(&panel, slot),
                     "tampered_or_unsealed=true"),
        "checksum tamper refused named");
  slot = written_slot("slot_unsealed", 1024, 1);
  slot.checksum = 0;
  check(contains(cloud::add_slot(&panel, slot),
                 "CloudSaveChecksumMismatch"),
        "unsealed slot refused named");
  check(panel.slots.size() == 2,
        "refused add_slot transactional");
  // Quota exceeded with each slot under the size cap.
  cloud::CloudSavePanel tight = cloud::default_panel();
  cloud::QuotaSettings quota = tight.quota;
  quota.quota_bytes = 3145728ull;
  quota.max_slot_bytes = 2097152ull;
  check(cloud::set_quota(&tight, quota).empty(),
        "tight quota setup valid");
  check(contains(cloud::write_slot(&tight, "slot_empty",
                                   2097152ull, 1766707300,
                                   "device_a"),
                 "CloudSaveQuotaExceeded"),
        "write over quota refused named");
  check(tight.find_slot("slot_empty")->empty(),
        "refused write_slot transactional");
}

void test_cloud_state_machine_and_write() {
  check(cloud::transition_legal(cloud::SyncState::Idle,
                                cloud::SyncState::PendingUpload),
        "idle to pending upload legal");
  check(!cloud::transition_legal(cloud::SyncState::Idle,
                                 cloud::SyncState::Syncing),
        "idle to syncing illegal");
  check(cloud::transition_legal(
            cloud::SyncState::PendingUpload,
            cloud::SyncState::Syncing),
        "pending to syncing legal");
  check(cloud::transition_legal(cloud::SyncState::Syncing,
                                cloud::SyncState::Idle),
        "syncing to idle legal");
  check(cloud::transition_legal(cloud::SyncState::Syncing,
                                cloud::SyncState::Conflict),
        "syncing to conflict legal");
  check(cloud::transition_legal(
            cloud::SyncState::Conflict,
            cloud::SyncState::PendingUpload),
        "conflict to pending upload legal");
  check(!cloud::transition_legal(cloud::SyncState::Offline,
                                 cloud::SyncState::Syncing),
        "offline to syncing illegal");
  check(cloud::transition_legal(cloud::SyncState::Offline,
                                cloud::SyncState::Idle),
        "offline to idle legal");
  check(!cloud::transition_legal(cloud::SyncState::Error,
                                 cloud::SyncState::Syncing),
        "error to syncing illegal");
  check(cloud::transition_legal(cloud::SyncState::Idle,
                                cloud::SyncState::Idle),
        "same state legal no-op");
  cloud::CloudSavePanel panel = cloud::default_panel();
  check(contains(cloud::advance_state(&panel, "slot_empty",
                                      cloud::SyncState::Syncing,
                                      ""),
                 "CloudSaveTransitionIllegal"),
        "illegal advance refused named");
  check(contains(cloud::advance_state(&panel, "nope",
                                      cloud::SyncState::Idle, ""),
                 "CloudSaveSlotUnknown"),
        "advance unknown slot refused named");
  check(cloud::advance_state(&panel, "slot_main",
                             cloud::SyncState::Syncing, "")
            .empty(),
        "pending to syncing advance valid");
  check(contains(cloud::write_slot(&panel, "slot_main", 1024,
                                   1766707300, "device_a"),
                 "CloudSaveWriteWhileBusy"),
        "write while syncing refused named");
  // Conflict needs a manual policy in this panel.
  check(contains(cloud::advance_state(&panel, "slot_main",
                                      cloud::SyncState::Conflict,
                                      ""),
                 "CloudSaveConflictUnderAutomaticPolicy"),
        "conflict under automatic policy refused named");
  check(panel.find_slot("slot_main")->state ==
            cloud::SyncState::Syncing,
        "refused advance transactional");
  cloud::SyncSettings sync = panel.sync;
  sync.policy = cloud::ConflictPolicy::Manual;
  check(cloud::set_sync(&panel, sync).empty() &&
            cloud::advance_state(&panel, "slot_main",
                                 cloud::SyncState::Conflict, "")
                .empty() &&
            cloud::report_cloudsave(panel).conflict_count == 1,
        "manual policy conflict state valid");
  check(cloud::advance_state(&panel, "slot_main",
                             cloud::SyncState::PendingUpload, "")
            .empty(),
        "conflict resolved to pending upload");
  check(cloud::advance_state(&panel, "slot_main",
                             cloud::SyncState::Error, "net_down")
            .empty() &&
            panel.find_slot("slot_main")->error_code ==
                "net_down",
        "advance to error with code valid");
  check(cloud::advance_state(&panel, "slot_main",
                             cloud::SyncState::Idle, "")
            .empty() &&
            panel.find_slot("slot_main")->error_code.empty(),
        "leaving error clears code");
  const std::uint64_t before =
      panel.find_slot("slot_main")->version;
  check(cloud::write_slot(&panel, "slot_main", 3145728ull,
                          1766707400, "device_b")
            .empty() &&
            panel.find_slot("slot_main")->version == before + 1 &&
            panel.find_slot("slot_main")->state ==
                cloud::SyncState::PendingUpload &&
            panel.find_slot("slot_main")->device_id ==
                "device_b",
        "write bumps version pending upload");
  check(cloud::write_slot(&panel, "slot_empty", 512,
                          1766707400, "device_a")
            .empty() &&
            panel.find_slot("slot_empty")->version == 1,
        "write empty slot version one");
  check(contains(cloud::write_slot(&panel, "slot_main", 0,
                                   1766707500, "device_a"),
                 "CloudSaveWriteEmpty"),
        "write zero bytes refused named");
  check(contains(cloud::write_slot(&panel, "nope", 512,
                                   1766707500, "device_a"),
                 "CloudSaveSlotUnknown"),
        "write unknown slot refused named");
  check(contains(cloud::write_slot(&panel, "slot_main",
                                   20971520ull, 1766707500,
                                   "device_a"),
                 "CloudSaveSlotOverSizeCap"),
        "write over size cap refused named");
}

void test_cloud_resolve_and_serialize() {
  cloud::ConflictInput input;
  input.local_version = 7;
  input.local_updated_at_unix = 1000;
  input.local_device_id = "device_a";
  input.remote_version = 7;
  input.remote_updated_at_unix = 1000;
  input.remote_device_id = "device_a";
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::NoConflict,
        "identical version time device no conflict");
  input.remote_device_id = "device_b";
  input.remote_version = 8;
  input.remote_updated_at_unix = 900;
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::KeepLocal, input) ==
            cloud::Resolution::KeepLocal,
        "keep local policy");
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::KeepRemote, input) ==
            cloud::Resolution::KeepRemote,
        "keep remote policy");
  check(cloud::resolve_conflict(cloud::ConflictPolicy::Manual,
                                input) ==
            cloud::Resolution::ManualRequired,
        "manual policy requires manual");
  check(cloud::resolve_conflict(cloud::ConflictPolicy::Merge,
                                input) ==
            cloud::Resolution::MergeRequired,
        "merge policy requires merge");
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::KeepLocal,
        "last write wins newer local");
  input.local_updated_at_unix = 800;
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::KeepRemote,
        "last write wins newer remote");
  input.local_updated_at_unix = 900;
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::KeepRemote,
        "equal time higher version wins");
  input.local_version = 8;
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::KeepRemote,
        "equal all device tie-break remote");
  input.local_device_id = "device_z";
  check(cloud::resolve_conflict(
            cloud::ConflictPolicy::LastWriteWins, input) ==
            cloud::Resolution::KeepLocal,
        "equal all device tie-break local");
  check(std::string(cloud::resolution_name(
            cloud::Resolution::ManualRequired)) ==
            "manual_required",
        "resolution name plain");
  const cloud::CloudSavePanel panel = cloud::default_panel();
  const cloud::SerializeResult first =
      cloud::serialize_panel(panel);
  const cloud::SerializeResult second =
      cloud::serialize_panel(panel);
  check(first.ok() && !first.synced &&
            first.text == second.text,
        "cloud serialize deterministic synced false");
  check(contains(first.text, "cloudsave70-panel v1") &&
            contains(first.text, "synced=false") &&
            contains(first.text, "state=pending_upload"),
        "cloud serialize plain fields");
  cloud::CloudSavePanel restored;
  check(cloud::deserialize_panel(first.text, &restored).empty() &&
            restored == panel,
        "cloud round trip exact");
  cloud::CloudSavePanel target = panel;
  check(contains(cloud::deserialize_panel(
                     replaced(first.text, "synced=false",
                              "synced=true"),
                     &target),
                 "synced_not_false") &&
            target == panel,
        "cloud synced tamper refused transactional");
  check(contains(cloud::deserialize_panel(
                     replaced(first.text, "size_bytes=2097152",
                              "size_bytes=2097153"),
                     &target),
                 "CloudSaveChecksumMismatch") &&
            target == panel,
        "cloud checksum tamper refused transactional");
  check(contains(cloud::deserialize_panel(
                     replaced(first.text,
                              "policy=last_write_wins",
                              "policy=coin_flip"),
                     &target),
                 "CloudSaveDeserializeInvalid") &&
            target == panel,
        "cloud bad policy refused transactional");
  check(contains(cloud::deserialize_panel(first.text + "extra\n",
                                          &target),
                 "trailing_lines") &&
            target == panel,
        "cloud trailing lines refused transactional");
  check(contains(cloud::deserialize_panel("nope\n", &target),
                 "reason=header") &&
            target == panel,
        "cloud bad header refused transactional");
  cloud::CloudSavePanel broken = panel;
  broken.slots[0].size_bytes += 1;
  check(!cloud::serialize_panel(broken).ok(),
        "cloud serialize tampered panel refused");
}

}  // namespace

int main() {
  test_mobile_defaults();
  test_mobile_screen_notch_touch();
  test_mobile_controls();
  test_mobile_portrait_and_serialize();
  test_xr_defaults_and_gate();
  test_xr_comfort();
  test_xr_foveation_guardian_serialize();
  test_cloud_defaults_quota_sync();
  test_cloud_slots_checksum();
  test_cloud_state_machine_and_write();
  test_cloud_resolve_and_serialize();
  std::printf("editor70 checks=%d fail=%d\n", g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
