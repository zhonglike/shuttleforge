// Eighty-ninth cut B group: Mac Cocoa window
// backend first step (editor_cocoa_window89)
// data-layer tests: NSWindow + CAMetalLayer config
// model validation, macOS virtual-keycode /
// modifier-flag / mouse-button / wheel / resize /
// focus / backing-scale event mapping into
// wf::WindowEvent, the named close-request state
// machine, and CocoaEditorWindowAdapter as a
// shell::IEditorWindow (poll conversion + raw
// drain). Illegal input must be refused by name
// with state untouched.
//
// Honest caliber: this exercises the platform-
// independent layer only. The Objective-C++
// NSWindow/CAMetalLayer source
// (src/editor/cocoa_window.mm) is APPLE-only and
// its compilation, the real window, real clicks,
// Metal drawable presentation and real GPU are
// NOT_VERIFIED (preparation VM has no Mac/Xcode);
// the eighty-eighth cut acceptance gap name
// MacCocoaWindowBackendMissing stays until a real
// Mac run passes. A3 unauthorized, AiPolicy not
// widened. Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Wpedantic -Werror
//   tests/test_editor_cocoa89.cpp
//   -o /tmp/test_editor_cocoa89
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cocoa_window89.h"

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
bool near(float a, float b) { return std::fabs(a - b) < 0.001f; }

namespace cocoa = wf::editor::cocoa89;
namespace shell = wf::editor::shell;
using wf::KeyCode;
using wf::MouseButton;
using wf::WindowEvent;
using wf::WindowEventType;

void test_caliber_and_config() {
  check(!cocoa::kRealWindowVerified, "real window not verified");
  check(!cocoa::kMetalPresentVerified, "metal present not verified");
  check(std::string(cocoa::kAcceptanceGapName) ==
            "MacCocoaWindowBackendMissing",
        "acceptance gap name retained");

  cocoa::CocoaWindowConfig cfg;
  check(cocoa::validate_config(cfg).empty(), "default config valid");
  check(cfg.metal.maximum_drawable_count == 3, "drawable count 3");
  check(cfg.style_mask == cocoa::kCocoaEditorStyleMask,
        "editor style mask default");

  cocoa::CocoaWindowConfig bad = cfg;
  bad.title.clear();
  check(cocoa::validate_config(bad) == "CocoaTitleEmpty",
        "empty title refused by name");
  bad = cfg;
  bad.content_width_points = 0;
  check(cocoa::validate_config(bad) == "CocoaContentSizeZero",
        "zero content refused");
  bad = cfg;
  bad.content_height_points = cocoa::kCocoaMaxContentPoints + 1;
  check(cocoa::validate_config(bad) == "CocoaContentSizeTooLarge",
        "oversize content refused");
  bad = cfg;
  bad.min_width_points = 0;
  check(cocoa::validate_config(bad) == "CocoaMinSizeZero",
        "zero min refused");
  bad = cfg;
  bad.min_height_points = cfg.content_height_points + 1;
  check(cocoa::validate_config(bad) == "CocoaMinSizeExceedsContent",
        "min exceeds content refused");
  bad = cfg;
  bad.style_mask |= (1u << 20);
  check(cocoa::validate_config(bad) == "CocoaStyleMaskUnknownBits",
        "unknown style bits refused");
  bad = cfg;
  bad.style_mask &=
      ~static_cast<std::uint32_t>(cocoa::CocoaStyleBit::Titled);
  check(cocoa::validate_config(bad) ==
            "CocoaStyleMaskMissingTitled",
        "missing titled refused");
  bad = cfg;
  bad.style_mask &=
      ~static_cast<std::uint32_t>(cocoa::CocoaStyleBit::Closable);
  check(cocoa::validate_config(bad) ==
            "CocoaStyleMaskMissingClosable",
        "missing closable refused");
  bad = cfg;
  bad.style_mask &=
      ~static_cast<std::uint32_t>(cocoa::CocoaStyleBit::Resizable);
  check(cocoa::validate_config(bad) ==
            "CocoaStyleMaskMissingResizable",
        "missing resizable refused");
  bad = cfg;
  bad.style_mask |= static_cast<std::uint32_t>(
      cocoa::CocoaStyleBit::FullSizeContentView);
  check(cocoa::validate_config(bad).empty(),
        "full-size content view allowed");
  for (float scale : {0.0f, -1.0f, 0.25f, 4.5f,
                      std::numeric_limits<float>::quiet_NaN(),
                      std::numeric_limits<float>::infinity()}) {
    bad = cfg;
    bad.backing_scale = scale;
    check(cocoa::validate_config(bad) ==
              "CocoaBackingScaleInvalid",
          "bad backing scale refused");
  }
  bad = cfg;
  bad.backing_scale = 2.0f;
  check(cocoa::validate_config(bad).empty(), "retina scale valid");
  bad = cfg;
  bad.metal.maximum_drawable_count = 1;
  check(cocoa::validate_config(bad) == "CocoaDrawableCountInvalid",
        "drawable count 1 refused");
  bad = cfg;
  bad.metal.maximum_drawable_count = 4;
  check(cocoa::validate_config(bad) == "CocoaDrawableCountInvalid",
        "drawable count 4 refused");
  bad = cfg;
  bad.metal.pixel_format =
      cocoa::CocoaMetalPixelFormat::Bgra8UnormSrgb;
  check(cocoa::validate_config(bad).empty(), "srgb format valid");
}

void test_backing_pixels() {
  std::uint32_t w = 0, h = 0;
  check(cocoa::backing_pixel_size(1280, 720, 1.0f, &w, &h).empty() &&
            w == 1280 && h == 720,
        "backing 1x identity");
  check(cocoa::backing_pixel_size(1280, 720, 2.0f, &w, &h).empty() &&
            w == 2560 && h == 1440,
        "backing 2x retina");
  check(cocoa::backing_pixel_size(1920, 1080, 1.5f, &w, &h).empty() &&
            w == 2880 && h == 1620,
        "backing 1.5x");
  check(cocoa::backing_pixel_size(801, 601, 2.0f, &w, &h).empty() &&
            w == 1602 && h == 1202,
        "backing odd points");
  check(cocoa::backing_pixel_size(100, 100, 1.0f, nullptr, &h) ==
            "CocoaBackingSizeNullOut",
        "backing null out refused");
  check(cocoa::backing_pixel_size(0, 100, 1.0f, &w, &h) ==
            "CocoaContentSizeZero",
        "backing zero refused");
  check(cocoa::backing_pixel_size(100, 100, 0.0f, &w, &h) ==
            "CocoaBackingScaleInvalid",
        "backing bad scale refused");
}

void test_keymap() {
  // Every engine KeyCode except Unknown is reachable
  // from some macOS virtual keycode, keycodes are
  // unique, and the editor-critical keys map right.
  std::set<std::uint16_t> seen_codes;
  std::set<int> seen_keys;
  for (const cocoa::CocoaKeyMapping& m : cocoa::kCocoaKeyMap) {
    check(seen_codes.insert(m.keycode).second,
          "keycode unique in table");
    if (m.key != KeyCode::Unknown)
      seen_keys.insert(static_cast<int>(m.key));
  }
  for (int i = static_cast<int>(KeyCode::Escape);
       i <= static_cast<int>(KeyCode::Tab); ++i) {
    check(seen_keys.count(i) == 1, "every engine key reachable");
  }
  check(cocoa::map_cocoa_keycode(53) == KeyCode::Escape, "esc");
  check(cocoa::map_cocoa_keycode(49) == KeyCode::Space, "space");
  check(cocoa::map_cocoa_keycode(13) == KeyCode::W, "w");
  check(cocoa::map_cocoa_keycode(0) == KeyCode::A, "a");
  check(cocoa::map_cocoa_keycode(1) == KeyCode::S, "s");
  check(cocoa::map_cocoa_keycode(2) == KeyCode::D, "d");
  check(cocoa::map_cocoa_keycode(12) == KeyCode::Q, "q");
  check(cocoa::map_cocoa_keycode(14) == KeyCode::E, "e");
  check(cocoa::map_cocoa_keycode(15) == KeyCode::R, "r");
  check(cocoa::map_cocoa_keycode(3) == KeyCode::F, "f");
  check(cocoa::map_cocoa_keycode(123) == KeyCode::ArrowLeft,
        "left");
  check(cocoa::map_cocoa_keycode(124) == KeyCode::ArrowRight,
        "right");
  check(cocoa::map_cocoa_keycode(125) == KeyCode::ArrowDown,
        "down");
  check(cocoa::map_cocoa_keycode(126) == KeyCode::ArrowUp, "up");
  check(cocoa::map_cocoa_keycode(18) == KeyCode::Digit1, "1");
  check(cocoa::map_cocoa_keycode(29) == KeyCode::Digit0, "0");
  check(cocoa::map_cocoa_keycode(22) == KeyCode::Digit6, "6");
  check(cocoa::map_cocoa_keycode(23) == KeyCode::Digit5, "5");
  check(cocoa::map_cocoa_keycode(55) == KeyCode::Control,
        "command is editor control");
  check(cocoa::map_cocoa_keycode(59) == KeyCode::Control, "ctrl");
  check(cocoa::map_cocoa_keycode(56) == KeyCode::Shift, "shift");
  check(cocoa::map_cocoa_keycode(58) == KeyCode::Alt, "option");
  check(cocoa::map_cocoa_keycode(6) == KeyCode::Z, "z");
  check(cocoa::map_cocoa_keycode(16) == KeyCode::Y, "y");
  check(cocoa::map_cocoa_keycode(117) == KeyCode::Delete,
        "forward delete");
  check(cocoa::map_cocoa_keycode(51) == KeyCode::Backspace,
        "delete key is backspace");
  check(cocoa::map_cocoa_keycode(36) == KeyCode::Enter, "return");
  check(cocoa::map_cocoa_keycode(48) == KeyCode::Tab, "tab");
  check(cocoa::map_cocoa_keycode(57) == KeyCode::Unknown,
        "caps lock unmapped, not guessed");
  check(!cocoa::cocoa_keycode_mapped(57), "caps lock not mapped");
  check(cocoa::map_cocoa_keycode(200) == KeyCode::Unknown,
        "unknown keycode stays unknown");
  check(cocoa::cocoa_keycode_mapped(13), "w mapped");
}

void test_modifiers() {
  cocoa::CocoaModifiers m;
  check(cocoa::decode_modifiers(0, &m).empty() &&
            m == cocoa::CocoaModifiers{},
        "no modifiers");
  const std::uint64_t all = cocoa::kCocoaModifierKnownMask;
  check(cocoa::decode_modifiers(all, &m).empty() && m.caps_lock &&
            m.shift && m.control && m.option && m.command &&
            m.numeric_pad && m.help && m.function,
        "all modifier bits decode");
  check(m.effective_control(), "effective control from both");
  check(cocoa::decode_modifiers(cocoa::kCocoaModifierCommand, &m)
                .empty() &&
            m.command && !m.control && m.effective_control(),
        "command alone is effective control");
  // Device-dependent low bits are ignored, not refused.
  check(cocoa::decode_modifiers(0xFFFFull, &m).empty() &&
            m == cocoa::CocoaModifiers{},
        "device low bits ignored");
  check(cocoa::decode_modifiers(1ull << 24, &m) ==
            "CocoaModifierFlagsUnknownBits",
        "unknown high bit refused");
  check(cocoa::decode_modifiers(0, nullptr) ==
            "CocoaModifiersNullOut",
        "modifier null out refused");

  cocoa::CocoaModifiers before;
  cocoa::CocoaModifiers after;
  after.command = true;
  after.shift = true;
  std::vector<WindowEvent> ev =
      cocoa::modifier_transition_events(before, after);
  check(ev.size() == 2, "two modifier presses");
  check(ev[0].type == WindowEventType::KeyPressed &&
            ev[0].key == KeyCode::Control,
        "command press is control press");
  check(ev[1].type == WindowEventType::KeyPressed &&
            ev[1].key == KeyCode::Shift,
        "shift press");
  // Holding Command, adding real Control: effective
  // control unchanged, no spurious event.
  cocoa::CocoaModifiers both = after;
  both.control = true;
  ev = cocoa::modifier_transition_events(after, both);
  check(ev.empty(), "ctrl added under command: no event");
  // Releasing Command while Control held: still no
  // release. Releasing both: one release.
  cocoa::CocoaModifiers ctrl_only;
  ctrl_only.control = true;
  ctrl_only.shift = true;
  ev = cocoa::modifier_transition_events(both, ctrl_only);
  check(ev.empty(), "command released under ctrl: no event");
  cocoa::CocoaModifiers none;
  none.shift = true;
  ev = cocoa::modifier_transition_events(ctrl_only, none);
  check(ev.size() == 1 &&
            ev[0].type == WindowEventType::KeyReleased &&
            ev[0].key == KeyCode::Control,
        "last control released once");
  cocoa::CocoaModifiers alt;
  alt.option = true;
  ev = cocoa::modifier_transition_events(cocoa::CocoaModifiers{},
                                        alt);
  check(ev.size() == 1 && ev[0].key == KeyCode::Alt,
        "option press is alt press");
  ev = cocoa::modifier_transition_events(alt, alt);
  check(ev.empty(), "no change no events");
}

void test_mouse_wheel_coords() {
  MouseButton b = MouseButton::Middle;
  check(cocoa::map_mouse_button(0, &b).empty() &&
            b == MouseButton::Left,
        "button 0 left");
  check(cocoa::map_mouse_button(1, &b).empty() &&
            b == MouseButton::Right,
        "button 1 right");
  check(cocoa::map_mouse_button(2, &b).empty() &&
            b == MouseButton::Middle,
        "button 2 middle");
  check(cocoa::map_mouse_button(3, &b) ==
            "CocoaMouseButtonUnsupported",
        "button 3 refused by name");
  check(cocoa::map_mouse_button(-1, &b) ==
            "CocoaMouseButtonUnsupported",
        "negative button refused");
  check(cocoa::map_mouse_button(0, nullptr) ==
            "CocoaMouseButtonNullOut",
        "button null out refused");

  float x = 0.0f, y = 0.0f;
  // Cocoa bottom-left (10, 20) in a 720pt content
  // rect is engine top-left (10, 700).
  check(cocoa::flip_mouse_y(10.0f, 20.0f, 720.0f, &x, &y).empty() &&
            near(x, 10.0f) && near(y, 700.0f),
        "coordinate flip");
  check(cocoa::flip_mouse_y(0.0f, 720.0f, 720.0f, &x, &y).empty() &&
            near(y, 0.0f),
        "top edge flips to zero");
  check(cocoa::flip_mouse_y(0.0f, 0.0f, 720.0f, &x, &y).empty() &&
            near(y, 720.0f),
        "bottom edge flips to height");
  // Drag capture outside the rect is legal.
  check(cocoa::flip_mouse_y(-50.0f, 800.0f, 720.0f, &x, &y)
                .empty() &&
            near(x, -50.0f) && near(y, -80.0f),
        "outside drag passes through");
  const float nan = std::numeric_limits<float>::quiet_NaN();
  check(cocoa::flip_mouse_y(nan, 0.0f, 720.0f, &x, &y) ==
            "CocoaCoordinateNonFinite",
        "nan coordinate refused");
  check(cocoa::flip_mouse_y(0.0f, 0.0f, 0.0f, &x, &y) ==
            "CocoaContentHeightInvalid",
        "zero content height refused");
  check(cocoa::flip_mouse_y(0.0f, 0.0f, 720.0f, nullptr, &y) ==
            "CocoaCoordinateNullOut",
        "coordinate null out refused");

  float notches = 0.0f;
  check(cocoa::normalize_wheel(1.0f, false, &notches).empty() &&
            near(notches, 1.0f),
        "line wheel up one notch");
  check(cocoa::normalize_wheel(-3.0f, false, &notches).empty() &&
            near(notches, -3.0f),
        "line wheel down keeps sign");
  check(cocoa::normalize_wheel(25.0f, true, &notches).empty() &&
            near(notches, 2.5f),
        "precise wheel points scale");
  check(cocoa::normalize_wheel(-10.0f, true, &notches).empty() &&
            near(notches, -1.0f),
        "precise wheel negative");
  check(cocoa::normalize_wheel(0.0f, false, &notches) ==
            "CocoaWheelDeltaZero",
        "zero wheel refused");
  check(cocoa::normalize_wheel(nan, true, &notches) ==
            "CocoaWheelNonFinite",
        "nan wheel refused");
  check(cocoa::normalize_wheel(1.0f, false, nullptr) ==
            "CocoaWheelNullOut",
        "wheel null out refused");
}

void test_resize_and_text() {
  cocoa::CocoaResize r;
  check(cocoa::map_resize(1280.0, 720.0, 2.0f, 1.0f, &r).empty(),
        "resize retina ok");
  check(r.content_width_points == 1280 &&
            r.content_height_points == 720,
        "resize logical points");
  check(r.backing_width_px == 2560 && r.backing_height_px == 1440,
        "resize backing pixels distinct");
  check(r.scale_changed, "scale change flagged");
  check(cocoa::map_resize(1280.4, 719.6, 2.0f, 2.0f, &r).empty() &&
            r.content_width_points == 1280 &&
            r.content_height_points == 720 && !r.scale_changed,
        "fractional points round, same scale");
  check(cocoa::map_resize(0.0, 720.0, 1.0f, 1.0f, &r) ==
            "CocoaResizeSizeZero",
        "zero resize refused");
  check(cocoa::map_resize(0.4, 720.0, 1.0f, 1.0f, &r) ==
            "CocoaResizeSizeZero",
        "sub-point resize rounds to zero refused");
  const double nan = std::numeric_limits<double>::quiet_NaN();
  check(cocoa::map_resize(nan, 720.0, 1.0f, 1.0f, &r) ==
            "CocoaResizeNonFinite",
        "nan resize refused");
  check(cocoa::map_resize(20000.0, 720.0, 1.0f, 1.0f, &r) ==
            "CocoaResizeSizeTooLarge",
        "huge resize refused");
  check(cocoa::map_resize(1280.0, 720.0, 0.0f, 1.0f, &r) ==
            "CocoaBackingScaleInvalid",
        "bad resize scale refused");
  check(cocoa::map_resize(1280.0, 720.0, 1.0f, 1.0f, nullptr) ==
            "CocoaResizeNullOut",
        "resize null out refused");

  check(cocoa::validate_text_code_point(U'a').empty(), "text a");
  check(cocoa::validate_text_code_point(0x4E2D).empty(),
        "text cjk code point");
  check(cocoa::validate_text_code_point(U'\t').empty(),
        "text tab allowed");
  check(cocoa::validate_text_code_point(0) ==
            "CocoaTextCodePointZero",
        "text zero refused");
  check(cocoa::validate_text_code_point(0x110000) ==
            "CocoaTextCodePointOutOfRange",
        "text out of range refused");
  check(cocoa::validate_text_code_point(0xD83D) ==
            "CocoaTextSurrogateHalf",
        "text surrogate refused");
  check(cocoa::validate_text_code_point(0x1B) ==
            "CocoaTextControlChar",
        "text escape refused");
  check(cocoa::validate_text_code_point(0x7F) ==
            "CocoaTextControlChar",
        "text del refused");
}

void test_close_machine() {
  cocoa::CocoaCloseMachine m;
  check(m.state() == cocoa::CocoaCloseState::Open, "close open");
  check(!m.close_requested(), "not requested");
  check(m.confirm_close() == "CocoaCloseConfirmWithoutRequest",
        "confirm without request refused");
  check(m.cancel_close() == "CocoaCloseCancelWithoutRequest",
        "cancel without request refused");
  check(m.state() == cocoa::CocoaCloseState::Open,
        "refusals leave state untouched");
  check(m.request_close().empty(), "request ok");
  check(m.close_requested(), "requested flag");
  check(m.request_close() == "CocoaCloseAlreadyRequested",
        "double request refused");
  check(m.cancel_close().empty(), "veto ok");
  check(m.state() == cocoa::CocoaCloseState::Open, "veto reopens");
  check(m.request_close().empty(), "request again ok");
  check(m.confirm_close().empty(), "confirm ok");
  check(m.state() == cocoa::CocoaCloseState::CloseConfirmed,
        "confirmed state");
  check(m.cancel_close() == "CocoaCloseAlreadyConfirmed",
        "cancel after confirm refused");
  check(m.request_close() == "CocoaCloseAlreadyConfirmed",
        "request after confirm refused");
  check(m.mark_closed().empty(), "mark closed ok");
  check(m.request_close() == "CocoaWindowClosed",
        "request after closed refused");
  check(m.mark_closed() == "CocoaWindowClosed",
        "double close refused");
  check(std::string(cocoa::close_state_name(
            cocoa::CocoaCloseState::CloseRequested)) ==
            "CloseRequested",
        "state name");
  m.reset();
  check(m.state() == cocoa::CocoaCloseState::Open, "reset reopens");
  // Programmatic close from Open is legal.
  check(m.mark_closed().empty(), "programmatic close ok");
}

void test_adapter_lifecycle() {
  cocoa::CocoaEditorWindowAdapter a;
  shell::WindowCaps caps = a.caps();
  check(caps.backend == shell::EditorWindowBackend::Cocoa,
        "caps backend cocoa");
  check(!caps.real_window, "caps no real window unattached");
  check(!caps.verified, "caps unverified");
  check(!caps.software_rendering, "caps not software rendering");
  check(caps.note.find("NOT_VERIFIED") != std::string::npos,
        "caps note names not verified");
  check(!a.is_open(), "starts closed");
  check(!a.present(), "present refused closed");
  check(a.inject_key(13, true, false) == "CocoaWindowNotOpen",
        "inject refused closed");

  check(!a.open("", 1280, 720), "open empty title refused");
  check(!a.open("WEFTFORGE Editor", 0, 720),
        "open zero size refused");
  check(a.open("WEFTFORGE Editor", 1280, 720), "open ok");
  check(a.is_open(), "is open");
  check(a.width_points() == 1280 && a.height_points() == 720,
        "open points");
  check(a.backing_width_px() == 1280 &&
            a.backing_height_px() == 720,
        "open backing at scale 1");
  check(a.open_with_config(cocoa::CocoaWindowConfig{}) ==
            "CocoaWindowAlreadyOpen",
        "double open refused by name");
  check(a.present() && a.frames_presented() == 1,
        "present counts frame");
  a.close();
  check(!a.is_open(), "closed");
  check(a.close_state() == cocoa::CocoaCloseState::Closed,
        "close state closed");
  check(!a.present(), "present refused after close");
  // Reopen after close works (fresh machine).
  cocoa::CocoaWindowConfig cfg;
  cfg.backing_scale = 2.0f;
  check(a.open_with_config(cfg).empty(), "reopen retina ok");
  check(a.backing_width_px() == 2560 &&
            a.backing_height_px() == 1440,
        "reopen backing retina");
  check(a.frames_presented() == 0, "frame count reset");
  a.close();
}

void test_adapter_events() {
  cocoa::CocoaEditorWindowAdapter a;
  check(a.open("WEFTFORGE Editor", 1280, 720), "events open");

  check(a.inject_key(13, true, false).empty(), "inject w down");
  check(a.inject_key(13, true, true).empty(), "inject w repeat");
  check(a.inject_key(13, false, false).empty(), "inject w up");
  check(a.inject_text(U'x').empty(), "inject text");
  check(a.inject_text(0x1B) == "CocoaTextControlChar",
        "inject control text refused");
  check(a.inject_mouse_move(100.0f, 620.0f).empty(),
        "inject mouse move");
  check(a.inject_mouse_button(0, true, 100.0f, 620.0f).empty(),
        "inject left down");
  check(a.inject_mouse_button(3, true, 0.0f, 0.0f) ==
            "CocoaMouseButtonUnsupported",
        "inject extra button refused");
  check(a.inject_wheel(1.0f, false, 100.0f, 620.0f).empty(),
        "inject wheel");
  check(a.inject_wheel(0.0f, false, 0.0f, 0.0f) ==
            "CocoaWheelDeltaZero",
        "inject zero wheel refused");
  const float nan = std::numeric_limits<float>::quiet_NaN();
  check(a.inject_mouse_move(nan, 0.0f) ==
            "CocoaCoordinateNonFinite",
        "inject nan move refused");
  check(a.queued_events() == 7,
        "only legal events queued");

  std::vector<WindowEvent> raw = a.drain_window_events();
  check(raw.size() == 7, "raw drain size");
  check(raw[0].type == WindowEventType::KeyPressed &&
            raw[0].key == KeyCode::W,
        "raw w pressed");
  check(raw[2].type == WindowEventType::KeyReleased,
        "raw w released");
  check(raw[3].type == WindowEventType::TextInput &&
            raw[3].text_char == U'x',
        "raw text");
  check(raw[4].type == WindowEventType::MouseMoved &&
            near(raw[4].mouse_x, 100.0f) &&
            near(raw[4].mouse_y, 100.0f),
        "raw move flipped to top-left");
  check(raw[5].type == WindowEventType::MouseButtonPressed &&
            raw[5].button == MouseButton::Left,
        "raw button");
  check(raw[6].type == WindowEventType::MouseWheel &&
            near(raw[6].wheel_delta, 1.0f),
        "raw wheel");
  check(a.drain_window_events().empty(), "drain empties queue");

  // Modifier injection diffs through the adapter.
  check(a.inject_modifiers(cocoa::kCocoaModifierCommand).empty(),
        "inject command down");
  check(a.modifiers().command, "adapter sees command");
  check(a.inject_modifiers(cocoa::kCocoaModifierCommand |
                           cocoa::kCocoaModifierShift)
            .empty(),
        "inject shift too");
  check(a.inject_modifiers(0).empty(), "inject modifiers up");
  raw = a.drain_window_events();
  check(raw.size() == 4, "modifier transition events queued");
  check(raw[0].key == KeyCode::Control &&
            raw[0].type == WindowEventType::KeyPressed,
        "command press event");
  check(raw[1].key == KeyCode::Shift, "shift press event");
  check(raw[2].key == KeyCode::Control &&
            raw[2].type == WindowEventType::KeyReleased,
        "control release event");
  check(a.inject_modifiers(1ull << 30) ==
            "CocoaModifierFlagsUnknownBits",
        "bad modifier flags refused");
  check(a.queued_events() == 0, "refused modifiers queue nothing");
  a.close();
}

void test_adapter_resize_focus_close() {
  cocoa::CocoaEditorWindowAdapter a;
  check(a.open("WEFTFORGE Editor", 1280, 720), "resize open");

  // Same size, new backing scale: DpiChanged only.
  check(a.inject_resize(1280.0, 720.0, 2.0f).empty(),
        "scale-only resize ok");
  std::vector<WindowEvent> raw = a.drain_window_events();
  check(raw.size() == 1 &&
            raw[0].type == WindowEventType::DpiChanged &&
            near(raw[0].dpi_scale, 2.0f) && raw[0].width == 1280,
        "dpi changed event");
  check(a.backing_width_px() == 2560, "backing follows scale");
  // Size and scale both change: Resized then Dpi.
  check(a.inject_resize(1600.0, 900.0, 1.0f).empty(),
        "size+scale resize ok");
  raw = a.drain_window_events();
  check(raw.size() == 2 &&
            raw[0].type == WindowEventType::Resized &&
            raw[0].width == 1600 && raw[0].height == 900 &&
            raw[1].type == WindowEventType::DpiChanged,
        "resized then dpi");
  // No-op resize queues nothing.
  check(a.inject_resize(1600.0, 900.0, 1.0f).empty(),
        "no-op resize ok");
  check(a.queued_events() == 0, "no-op resize queues nothing");
  check(a.inject_resize(0.0, 900.0, 1.0f) ==
            "CocoaResizeSizeZero",
        "zero resize refused in adapter");
  check(a.width_points() == 1600, "refused resize keeps size");

  check(a.inject_focus(true).empty(), "focus gained");
  check(a.inject_focus(true) == "CocoaFocusAlreadyGained",
        "double focus refused");
  check(a.inject_focus(false).empty(), "focus lost");
  check(a.inject_focus(false) == "CocoaFocusAlreadyLost",
        "double focus lost refused");
  raw = a.drain_window_events();
  check(raw.size() == 2 &&
            raw[0].type == WindowEventType::FocusGained &&
            raw[1].type == WindowEventType::FocusLost,
        "focus events");

  check(a.inject_minimized(true).empty(), "minimize");
  check(a.inject_minimized(true) == "CocoaAlreadyMinimized",
        "double minimize refused");
  check(!a.present(), "present refused minimized");
  check(a.width_points() == 1600,
        "minimized retains restore size");
  check(a.inject_minimized(false).empty(), "restore");
  check(a.present(), "present after restore");
  raw = a.drain_window_events();
  check(raw.size() == 2 &&
            raw[0].type == WindowEventType::Minimized &&
            raw[1].type == WindowEventType::Restored,
        "minimize events");

  // Close request: queued, window stays open and
  // presentable until confirmed (Win32 parity).
  check(a.inject_close_request().empty(), "close request");
  check(a.close_requested(), "close requested flag");
  check(a.is_open(), "still open after request");
  check(a.present(), "presentable while deciding");
  check(a.inject_close_request() ==
            "CocoaCloseAlreadyRequested",
        "double close request refused");
  raw = a.drain_window_events();
  check(raw.size() == 1 &&
            raw[0].type == WindowEventType::CloseRequested,
        "close requested event");
  check(a.cancel_close().empty(), "veto close");
  check(!a.close_requested(), "veto clears request");
  check(a.inject_close_request().empty(), "request again");
  check(a.confirm_close().empty(), "confirm close");
  check(!a.present(), "present refused after confirm");
  a.close();
  check(a.inject_close_request() == "CocoaWindowNotOpen",
        "inject after close refused");
}

void test_adapter_poll_conversion() {
  cocoa::CocoaEditorWindowAdapter a;
  check(a.open("WEFTFORGE Editor", 800, 600), "poll open");
  check(a.inject_key(53, true, false).empty(), "poll esc");
  check(a.inject_mouse_move(10.0f, 590.0f).empty(), "poll move");
  check(a.inject_mouse_button(1, true, 10.0f, 590.0f).empty(),
        "poll right down");
  check(a.inject_wheel(-20.0f, true, 10.0f, 590.0f).empty(),
        "poll precise wheel");
  check(a.inject_text(0x4E2D).empty(), "poll text");
  check(a.inject_focus(true).empty(), "poll focus (raw only)");
  check(a.inject_resize(1024.0, 768.0, 1.0f).empty(),
        "poll resize");
  check(a.inject_close_request().empty(), "poll close request");

  std::vector<shell::EditorWindowEvent> ev = a.poll();
  // Focus has no shell shape and is dropped in this
  // conversion (documented lossy); the rest convert.
  check(ev.size() == 7, "poll converts seven of eight");
  check(ev[0].type == shell::EditorWindowEvent::Type::Key &&
            ev[0].key == static_cast<int>(KeyCode::Escape),
        "poll key");
  check(ev[1].type == shell::EditorWindowEvent::Type::MouseMove &&
            near(ev[1].x, 10.0f) && near(ev[1].y, 10.0f),
        "poll move flipped");
  check(ev[2].type ==
            shell::EditorWindowEvent::Type::MouseButton,
        "poll button");
  check(ev[3].type == shell::EditorWindowEvent::Type::Wheel &&
            near(ev[3].wheel, -2.0f),
        "poll wheel normalized");
  check(ev[4].type == shell::EditorWindowEvent::Type::Text &&
            ev[4].text == 0x4E2D,
        "poll text");
  check(ev[5].type == shell::EditorWindowEvent::Type::Resize &&
            ev[5].width == 1024 && ev[5].height == 768,
        "poll resize");
  check(ev[6].type == shell::EditorWindowEvent::Type::Close,
        "poll close");
  check(a.poll().empty(), "poll drains");
  check(a.is_open(),
        "poll close event does not close adapter");
  a.close();
}

void test_native_attachment_model() {
  cocoa::CocoaEditorWindowAdapter a;
  int fake_window = 0;
  int fake_view = 0;
  int fake_layer = 0;
  cocoa::CocoaNativeHandles handles;
  handles.ns_window = &fake_window;
  handles.content_view = &fake_view;
  handles.metal_layer = &fake_layer;
  check(a.mark_native_attached(handles) == "CocoaWindowNotOpen",
        "attach refused closed");
  check(a.open("WEFTFORGE Editor", 1280, 720), "attach open");
  cocoa::CocoaNativeHandles incomplete = handles;
  incomplete.metal_layer = nullptr;
  check(a.mark_native_attached(incomplete) ==
            "CocoaNativeHandlesIncomplete",
        "incomplete handles refused");
  check(!a.native_attached(), "refused attach leaves detached");
  check(a.mark_native_attached(handles).empty(), "attach ok");
  check(a.native_attached(), "attached flag");
  check(a.native_handles().metal_layer == &fake_layer,
        "handles readback");
  shell::WindowCaps caps = a.caps();
  check(caps.real_window, "caps real window when attached");
  check(!caps.verified, "caps still unverified attached");
  check(a.mark_native_attached(handles) ==
            "CocoaNativeAlreadyAttached",
        "double attach refused");
  a.mark_native_detached();
  check(!a.native_attached(), "detached");
  check(a.mark_native_attached(handles).empty(), "reattach ok");
  a.close();
  check(!a.native_attached(), "close detaches");
}

void test_input_state_parity() {
  // Events the adapter emits drive wf::InputState
  // exactly like Win32/X11 events (Cmd+S chord).
  cocoa::CocoaEditorWindowAdapter a;
  check(a.open("WEFTFORGE Editor", 1280, 720), "input open");
  check(a.inject_modifiers(cocoa::kCocoaModifierCommand).empty(),
        "input command");
  check(a.inject_key(1, true, false).empty(), "input s");
  check(a.inject_mouse_button(0, true, 5.0f, 715.0f).empty(),
        "input click");
  // The chord arrives as Control+S WindowEvents,
  // the same shape Win32/X11 emit into InputState.
  std::vector<WindowEvent> raw = a.drain_window_events();
  check(raw.size() == 3, "chord event count");
  check(raw[0].type == WindowEventType::KeyPressed &&
            raw[0].key == KeyCode::Control,
        "cmd chord reads as ctrl");
  check(raw[1].type == WindowEventType::KeyPressed &&
            raw[1].key == KeyCode::S,
        "s down");
  check(raw[2].type == WindowEventType::MouseButtonPressed &&
            raw[2].button == MouseButton::Left &&
            near(raw[2].mouse_x, 5.0f) &&
            near(raw[2].mouse_y, 5.0f),
        "click flipped to top-left");
  a.close();
}

}  // namespace

int main() {
  test_caliber_and_config();
  test_backing_pixels();
  test_keymap();
  test_modifiers();
  test_mouse_wheel_coords();
  test_resize_and_text();
  test_close_machine();
  test_adapter_lifecycle();
  test_adapter_events();
  test_adapter_resize_focus_close();
  test_adapter_poll_conversion();
  test_native_attachment_model();
  test_input_state_parity();
  std::printf("editor_cocoa89 checks=%d failures=%d\n", g_checks,
              g_fail);
  return g_fail == 0 ? 0 : 1;
}
