#pragma once

// Shuttleforge editor step 35 (eighty-ninth cut B
// group, 2026-12-26): Mac Cocoa window backend,
// first step. Closes the source side of the gap the
// eighty-eighth cut acceptance package recorded as
// BLOCKED MacCocoaWindowBackendMissing (no Cocoa
// backend existed; WindowBackend was Headless / X11
// / Win32 only and the Mac run was headless smoke).
//
// Two layers, split so everything testable is
// testable without a Mac:
//
//   1. This header: the platform-independent data
//      layer. NSWindow + CAMetalLayer configuration
//      model, macOS virtual-keycode / modifier-flag /
//      mouse-button / wheel / resize / focus /
//      backing-scale (DPI) event mapping into engine
//      events (wf::WindowEvent, the same event type
//      the Win32/X11/headless backends emit), the
//      named close-request state machine, and
//      CocoaEditorWindowAdapter implementing
//      shell::IEditorWindow over that mapping.
//      Illegal input is refused by name, never
//      silently clamped into a plausible event.
//   2. src/editor/cocoa_window.mm: the real
//      Objective-C++ NSWindow + CAMetalLayer
//      creation and event pump feeding this layer.
//      CMake registers it only on APPLE; it is never
//      compiled on other platforms.
//
// Caliber, in plain fields: kRealWindowVerified and
// kMetalPresentVerified stay false. The preparation
// VM has no Mac/Xcode, so the .mm source is
// statically checked only (tools/editor-cocoa89/
// verify_cocoa89.py: bracket balance, header/.mm
// declaration-definition consistency, CMake APPLE
// guard) and its compilation is NOT_VERIFIED, as
// are the real NSWindow, real clicks, CAMetalLayer
// drawable presentation and real GPU. present()
// here counts frames; no Metal drawable is acquired
// until a renderer (MoltenVK VK_EXT_metal_surface
// over the CAMetalLayer) is wired in a later step.
// Wiring wf::WindowBackend::Cocoa into create_window
// and apps/editor --cocoa landed in the ninetieth
// cut B group (editor_cocoa_wiring90.h); this step
// landed the editor-side adapter + native source.
// The gap name above still stands until a real Mac
// run passes.
// A3 stays unauthorized, AiPolicy not widened.
// carrier 0/4, template 0/7, READY NONE, formal 0.
// Header-only data layer.

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/editor/editor_shell.h"
#include "weftforge/platform/window.h"

namespace wf::editor::cocoa89 {

inline constexpr bool kRealWindowVerified = false;
inline constexpr bool kMetalPresentVerified = false;
// The eighty-eighth cut gap name. It stays the
// acceptance record until a real Mac run passes;
// landing source does not retire it by itself.
inline constexpr const char* kAcceptanceGapName =
    "MacCocoaWindowBackendMissing";

// ---- NSWindow + CAMetalLayer configuration model --

// NSWindowStyleMask bits used by the editor window,
// modelled platform-independently; the .mm maps
// each bit to its NSWindowStyleMask constant.
enum class CocoaStyleBit : std::uint32_t {
  Titled = 1u << 0,             // NSWindowStyleMaskTitled
  Closable = 1u << 1,           // NSWindowStyleMaskClosable
  Miniaturizable = 1u << 2,     // NSWindowStyleMaskMiniaturizable
  Resizable = 1u << 3,          // NSWindowStyleMaskResizable
  FullSizeContentView = 1u << 4 // NSWindowStyleMaskFullSizeContentView
};
inline constexpr std::uint32_t kCocoaStyleKnownMask =
    static_cast<std::uint32_t>(CocoaStyleBit::Titled) |
    static_cast<std::uint32_t>(CocoaStyleBit::Closable) |
    static_cast<std::uint32_t>(CocoaStyleBit::Miniaturizable) |
    static_cast<std::uint32_t>(CocoaStyleBit::Resizable) |
    static_cast<std::uint32_t>(CocoaStyleBit::FullSizeContentView);
inline constexpr std::uint32_t kCocoaEditorStyleMask =
    static_cast<std::uint32_t>(CocoaStyleBit::Titled) |
    static_cast<std::uint32_t>(CocoaStyleBit::Closable) |
    static_cast<std::uint32_t>(CocoaStyleBit::Miniaturizable) |
    static_cast<std::uint32_t>(CocoaStyleBit::Resizable);

// CAMetalLayer pixel formats the editor may request;
// the .mm maps each to its MTLPixelFormat constant.
enum class CocoaMetalPixelFormat { Bgra8Unorm, Bgra8UnormSrgb };

struct CocoaMetalLayerConfig {
  CocoaMetalPixelFormat pixel_format =
      CocoaMetalPixelFormat::Bgra8Unorm;
  bool framebuffer_only = true;        // CAMetalLayer.framebufferOnly
  bool presents_with_transaction = false;
  std::uint32_t maximum_drawable_count = 3;  // CAMetalLayer range 2..3
  // contentsScale follows the window backing scale;
  // drawableSize is content points x backing scale.
  bool contents_scale_follows_backing = true;
};

struct CocoaWindowConfig {
  std::string title = "WEFTFORGE Editor";
  // Content size in points (Cocoa logical units),
  // the size IEditorWindow::open is asked for. The
  // backing pixel size is derived, never stored as
  // the logical size (Retina: points != pixels).
  std::uint32_t content_width_points = 1280;
  std::uint32_t content_height_points = 720;
  std::uint32_t min_width_points = 320;
  std::uint32_t min_height_points = 200;
  std::uint32_t style_mask = kCocoaEditorStyleMask;
  bool initially_visible = true;
  // NSWindow.backingScaleFactor at creation; the
  // .mm re-reads the real factor and reports any
  // change as DpiChanged instead of assuming this.
  float backing_scale = 1.0f;
  CocoaMetalLayerConfig metal;
};

inline constexpr std::uint32_t kCocoaMaxContentPoints = 16384;
inline constexpr float kCocoaMinBackingScale = 0.5f;
inline constexpr float kCocoaMaxBackingScale = 4.0f;

inline bool backing_scale_valid(float scale) {
  return std::isfinite(scale) && scale >= kCocoaMinBackingScale &&
         scale <= kCocoaMaxBackingScale;
}

// Named validation; empty string means valid.
inline std::string validate_config(const CocoaWindowConfig& cfg) {
  if (cfg.title.empty()) return "CocoaTitleEmpty";
  if (cfg.content_width_points == 0 ||
      cfg.content_height_points == 0)
    return "CocoaContentSizeZero";
  if (cfg.content_width_points > kCocoaMaxContentPoints ||
      cfg.content_height_points > kCocoaMaxContentPoints)
    return "CocoaContentSizeTooLarge";
  if (cfg.min_width_points == 0 || cfg.min_height_points == 0)
    return "CocoaMinSizeZero";
  if (cfg.min_width_points > cfg.content_width_points ||
      cfg.min_height_points > cfg.content_height_points)
    return "CocoaMinSizeExceedsContent";
  if ((cfg.style_mask & ~kCocoaStyleKnownMask) != 0)
    return "CocoaStyleMaskUnknownBits";
  if ((cfg.style_mask &
       static_cast<std::uint32_t>(CocoaStyleBit::Titled)) == 0)
    return "CocoaStyleMaskMissingTitled";
  if ((cfg.style_mask &
       static_cast<std::uint32_t>(CocoaStyleBit::Closable)) == 0)
    return "CocoaStyleMaskMissingClosable";
  if ((cfg.style_mask &
       static_cast<std::uint32_t>(CocoaStyleBit::Resizable)) == 0)
    return "CocoaStyleMaskMissingResizable";
  if (!backing_scale_valid(cfg.backing_scale))
    return "CocoaBackingScaleInvalid";
  if (cfg.metal.maximum_drawable_count < 2 ||
      cfg.metal.maximum_drawable_count > 3)
    return "CocoaDrawableCountInvalid";
  return "";
}

// Backing pixels for a content size in points:
// round(points * scale), at least 1. Caller must
// have validated points/scale (see validate_config
// and map_resize); overflow is refused by name.
inline std::string backing_pixel_size(std::uint32_t width_points,
                                      std::uint32_t height_points,
                                      float scale,
                                      std::uint32_t* out_width_px,
                                      std::uint32_t* out_height_px) {
  if (out_width_px == nullptr || out_height_px == nullptr)
    return "CocoaBackingSizeNullOut";
  if (width_points == 0 || height_points == 0)
    return "CocoaContentSizeZero";
  if (!backing_scale_valid(scale))
    return "CocoaBackingScaleInvalid";
  const double w = std::round(static_cast<double>(width_points) *
                              static_cast<double>(scale));
  const double h = std::round(static_cast<double>(height_points) *
                              static_cast<double>(scale));
  if (w < 1.0 || h < 1.0 || w > 65536.0 || h > 65536.0)
    return "CocoaBackingSizeOverflow";
  *out_width_px = static_cast<std::uint32_t>(w);
  *out_height_px = static_cast<std::uint32_t>(h);
  return "";
}

// ---- Keyboard: macOS virtual keycodes -------------

// kVK_* virtual keycodes (Carbon HIToolbox Events.h
// values, layout-independent physical keys) mapped
// to the engine KeyCode set the Win32 backend maps
// VK_* into. Command maps to KeyCode::Control: the
// editor shortcut layer speaks Ctrl chords, and on
// macOS those chords are Command chords; the raw
// command flag stays distinct in CocoaModifiers so
// nothing is lost. Unmapped keycodes are Unknown,
// never guessed.
struct CocoaKeyMapping {
  std::uint16_t keycode;
  KeyCode key;
};
inline constexpr CocoaKeyMapping kCocoaKeyMap[] = {
    {0, KeyCode::A},     // kVK_ANSI_A
    {1, KeyCode::S},     // kVK_ANSI_S
    {2, KeyCode::D},     // kVK_ANSI_D
    {3, KeyCode::F},     // kVK_ANSI_F
    {6, KeyCode::Z},     // kVK_ANSI_Z
    {7, KeyCode::X},     // kVK_ANSI_X
    {8, KeyCode::C},     // kVK_ANSI_C
    {9, KeyCode::V},     // kVK_ANSI_V
    {12, KeyCode::Q},    // kVK_ANSI_Q
    {13, KeyCode::W},    // kVK_ANSI_W
    {14, KeyCode::E},    // kVK_ANSI_E
    {15, KeyCode::R},    // kVK_ANSI_R
    {16, KeyCode::Y},    // kVK_ANSI_Y
    {18, KeyCode::Digit1},
    {19, KeyCode::Digit2},
    {20, KeyCode::Digit3},
    {21, KeyCode::Digit4},
    {22, KeyCode::Digit6},
    {23, KeyCode::Digit5},
    {25, KeyCode::Digit9},
    {26, KeyCode::Digit7},
    {28, KeyCode::Digit8},
    {29, KeyCode::Digit0},
    {36, KeyCode::Enter},      // kVK_Return
    {48, KeyCode::Tab},        // kVK_Tab
    {49, KeyCode::Space},      // kVK_Space
    {51, KeyCode::Backspace},  // kVK_Delete (backspace key)
    {53, KeyCode::Escape},     // kVK_Escape
    {54, KeyCode::Control},    // kVK_RightCommand
    {55, KeyCode::Control},    // kVK_Command
    {56, KeyCode::Shift},      // kVK_Shift
    {57, KeyCode::Unknown},    // kVK_CapsLock: no engine key
    {58, KeyCode::Alt},        // kVK_Option
    {59, KeyCode::Control},    // kVK_Control
    {60, KeyCode::Shift},      // kVK_RightShift
    {61, KeyCode::Alt},        // kVK_RightOption
    {62, KeyCode::Control},    // kVK_RightControl
    {76, KeyCode::Enter},      // kVK_ANSI_KeypadEnter
    {117, KeyCode::Delete},    // kVK_ForwardDelete
    {123, KeyCode::ArrowLeft},
    {124, KeyCode::ArrowRight},
    {125, KeyCode::ArrowDown},
    {126, KeyCode::ArrowUp},
    // Ninety-third cut B group: shortcut-table keys
    // (kVK_ANSI_I/L/N/O/P, kVK_F2/F4/F7). Command
    // stays Control (see above), so no Super entry:
    // Super+L cannot be formed on macOS through this
    // map and stays a named refusal at the chord
    // layer only.
    {34, KeyCode::I},    // kVK_ANSI_I
    {37, KeyCode::L},    // kVK_ANSI_L
    {45, KeyCode::N},    // kVK_ANSI_N
    {31, KeyCode::O},    // kVK_ANSI_O
    {35, KeyCode::P},    // kVK_ANSI_P
    {4, KeyCode::H},     // kVK_ANSI_H (128th cut)
    {120, KeyCode::F2},  // kVK_F2
    {118, KeyCode::F4},  // kVK_F4
    {98, KeyCode::F7},   // kVK_F7
};

inline KeyCode map_cocoa_keycode(std::uint16_t keycode) {
  for (const CocoaKeyMapping& m : kCocoaKeyMap)
    if (m.keycode == keycode) return m.key;
  return KeyCode::Unknown;
}
inline bool cocoa_keycode_mapped(std::uint16_t keycode) {
  return map_cocoa_keycode(keycode) != KeyCode::Unknown;
}

// NSEventModifierFlags high bits. The low 16 bits
// are device-dependent and ignored; bits at or
// above 1<<24 are not modifier flags at all and
// are refused by name.
inline constexpr std::uint64_t kCocoaModifierCapsLock = 1ull << 16;
inline constexpr std::uint64_t kCocoaModifierShift = 1ull << 17;
inline constexpr std::uint64_t kCocoaModifierControl = 1ull << 18;
inline constexpr std::uint64_t kCocoaModifierOption = 1ull << 19;
inline constexpr std::uint64_t kCocoaModifierCommand = 1ull << 20;
inline constexpr std::uint64_t kCocoaModifierNumericPad = 1ull << 21;
inline constexpr std::uint64_t kCocoaModifierHelp = 1ull << 22;
inline constexpr std::uint64_t kCocoaModifierFunction = 1ull << 23;
inline constexpr std::uint64_t kCocoaModifierKnownMask =
    kCocoaModifierCapsLock | kCocoaModifierShift |
    kCocoaModifierControl | kCocoaModifierOption |
    kCocoaModifierCommand | kCocoaModifierNumericPad |
    kCocoaModifierHelp | kCocoaModifierFunction;

struct CocoaModifiers {
  bool caps_lock = false;
  bool shift = false;
  bool control = false;
  bool option = false;   // engine Alt
  bool command = false;  // engine Control (see above)
  bool numeric_pad = false;
  bool help = false;
  bool function = false;
  bool effective_control() const { return control || command; }
  bool operator==(const CocoaModifiers& o) const {
    return caps_lock == o.caps_lock && shift == o.shift &&
           control == o.control && option == o.option &&
           command == o.command && numeric_pad == o.numeric_pad &&
           help == o.help && function == o.function;
  }
  bool operator!=(const CocoaModifiers& o) const {
    return !(*this == o);
  }
};

inline std::string decode_modifiers(std::uint64_t flags,
                                    CocoaModifiers* out) {
  if (out == nullptr) return "CocoaModifiersNullOut";
  if ((flags & ~kCocoaModifierKnownMask & ~0xFFFFull) != 0)
    return "CocoaModifierFlagsUnknownBits";
  CocoaModifiers m;
  m.caps_lock = (flags & kCocoaModifierCapsLock) != 0;
  m.shift = (flags & kCocoaModifierShift) != 0;
  m.control = (flags & kCocoaModifierControl) != 0;
  m.option = (flags & kCocoaModifierOption) != 0;
  m.command = (flags & kCocoaModifierCommand) != 0;
  m.numeric_pad = (flags & kCocoaModifierNumericPad) != 0;
  m.help = (flags & kCocoaModifierHelp) != 0;
  m.function = (flags & kCocoaModifierFunction) != 0;
  *out = m;
  return "";
}

// flagsChanged carries no key up/down of its own;
// the transition is the diff against the previous
// modifier state. Effective control (Control or
// Command) diffs as one engine key so holding both
// and releasing one never emits a spurious release.
inline std::vector<WindowEvent> modifier_transition_events(
    const CocoaModifiers& before, const CocoaModifiers& after) {
  std::vector<WindowEvent> out;
  auto diff = [&out](bool was, bool now, KeyCode key) {
    if (was == now) return;
    WindowEvent e;
    e.type = now ? WindowEventType::KeyPressed
                 : WindowEventType::KeyReleased;
    e.key = key;
    out.push_back(e);
  };
  diff(before.effective_control(), after.effective_control(),
       KeyCode::Control);
  diff(before.shift, after.shift, KeyCode::Shift);
  diff(before.option, after.option, KeyCode::Alt);
  return out;
}

// ---- Mouse, wheel, coordinates --------------------

// NSEvent buttonNumber: 0 left, 1 right, 2 middle.
// Extra buttons have no engine MouseButton and are
// refused by name instead of aliasing to middle.
inline std::string map_mouse_button(std::int64_t button_number,
                                    MouseButton* out) {
  if (out == nullptr) return "CocoaMouseButtonNullOut";
  switch (button_number) {
    case 0: *out = MouseButton::Left; return "";
    case 1: *out = MouseButton::Right; return "";
    case 2: *out = MouseButton::Middle; return "";
    default: return "CocoaMouseButtonUnsupported";
  }
}

// Cocoa view coordinates are origin bottom-left,
// y up, in points. Engine coordinates (Win32/X11
// parity) are origin top-left, y down, in logical
// points. Positions outside the content rect are
// legal (drag capture) and pass through; only
// non-finite input is refused.
inline std::string flip_mouse_y(float cocoa_x, float cocoa_y,
                                float content_height_points,
                                float* out_x, float* out_y) {
  if (out_x == nullptr || out_y == nullptr)
    return "CocoaCoordinateNullOut";
  if (!std::isfinite(cocoa_x) || !std::isfinite(cocoa_y) ||
      !std::isfinite(content_height_points))
    return "CocoaCoordinateNonFinite";
  if (content_height_points <= 0.0f)
    return "CocoaContentHeightInvalid";
  *out_x = cocoa_x;
  *out_y = content_height_points - cocoa_y;
  return "";
}

// Wheel normalization to engine notches (Win32
// parity: +1 = one notch up/away). Line deltas
// (classic wheel) pass through; precise deltas
// (trackpad, in points) scale by the model
// constant below. Sign is preserved: Cocoa
// scrollingDeltaY positive is scroll up, matching
// the engine convention.
inline constexpr float kCocoaPreciseWheelPointsPerNotch = 10.0f;
inline std::string normalize_wheel(float delta_y, bool precise,
                                   float* out_notches) {
  if (out_notches == nullptr) return "CocoaWheelNullOut";
  if (!std::isfinite(delta_y)) return "CocoaWheelNonFinite";
  if (delta_y == 0.0f) return "CocoaWheelDeltaZero";
  *out_notches = precise
                     ? delta_y / kCocoaPreciseWheelPointsPerNotch
                     : delta_y;
  return "";
}

// ---- Resize / backing scale / text ----------------

struct CocoaResize {
  std::uint32_t content_width_points = 0;
  std::uint32_t content_height_points = 0;
  std::uint32_t backing_width_px = 0;
  std::uint32_t backing_height_px = 0;
  float backing_scale = 1.0f;
  bool scale_changed = false;
};

// Content size arrives as CGFloat points (may be
// fractional mid-drag); the logical engine size is
// the rounded point size, the drawable size is
// points x backing scale. Both are reported so a
// Retina resize never conflates them.
inline std::string map_resize(double content_width_points,
                              double content_height_points,
                              float backing_scale,
                              float previous_backing_scale,
                              CocoaResize* out) {
  if (out == nullptr) return "CocoaResizeNullOut";
  if (!std::isfinite(content_width_points) ||
      !std::isfinite(content_height_points))
    return "CocoaResizeNonFinite";
  if (content_width_points <= 0.0 || content_height_points <= 0.0)
    return "CocoaResizeSizeZero";
  if (content_width_points >
          static_cast<double>(kCocoaMaxContentPoints) ||
      content_height_points >
          static_cast<double>(kCocoaMaxContentPoints))
    return "CocoaResizeSizeTooLarge";
  if (!backing_scale_valid(backing_scale) ||
      !backing_scale_valid(previous_backing_scale))
    return "CocoaBackingScaleInvalid";
  CocoaResize r;
  r.content_width_points = static_cast<std::uint32_t>(
      std::round(content_width_points));
  r.content_height_points = static_cast<std::uint32_t>(
      std::round(content_height_points));
  if (r.content_width_points == 0 || r.content_height_points == 0)
    return "CocoaResizeSizeZero";
  const std::string err = backing_pixel_size(
      r.content_width_points, r.content_height_points,
      backing_scale, &r.backing_width_px, &r.backing_height_px);
  if (!err.empty()) return err;
  r.backing_scale = backing_scale;
  r.scale_changed = backing_scale != previous_backing_scale;
  *out = r;
  return "";
}

// One Unicode code point from NSEvent characters.
// Control characters are keys, not text (tab is
// the exception, Win32 WM_CHAR parity); surrogate
// halves and out-of-range values are refused.
inline std::string validate_text_code_point(char32_t cp) {
  if (cp == 0) return "CocoaTextCodePointZero";
  if (cp > 0x10FFFF) return "CocoaTextCodePointOutOfRange";
  if (cp >= 0xD800 && cp <= 0xDFFF)
    return "CocoaTextSurrogateHalf";
  if (cp < 0x20 && cp != U'\t') return "CocoaTextControlChar";
  if (cp == 0x7F) return "CocoaTextControlChar";
  return "";
}

// ---- Close-request state machine ------------------

// Mirrors the Win32 contract (WM_CLOSE records the
// request, the application decides, the window
// stays alive): windowShouldClose: asks this
// machine and always answers NO to AppKit until
// the application confirms.
enum class CocoaCloseState {
  Open,
  CloseRequested,
  CloseConfirmed,
  Closed
};
inline const char* close_state_name(CocoaCloseState s) {
  switch (s) {
    case CocoaCloseState::Open: return "Open";
    case CocoaCloseState::CloseRequested: return "CloseRequested";
    case CocoaCloseState::CloseConfirmed: return "CloseConfirmed";
    case CocoaCloseState::Closed: return "Closed";
  }
  return "?";
}

class CocoaCloseMachine {
 public:
  CocoaCloseState state() const { return state_; }
  bool close_requested() const {
    return state_ == CocoaCloseState::CloseRequested ||
           state_ == CocoaCloseState::CloseConfirmed;
  }
  // User clicked the close button / Cmd+W.
  std::string request_close() {
    switch (state_) {
      case CocoaCloseState::Open:
        state_ = CocoaCloseState::CloseRequested;
        return "";
      case CocoaCloseState::CloseRequested:
        return "CocoaCloseAlreadyRequested";
      case CocoaCloseState::CloseConfirmed:
        return "CocoaCloseAlreadyConfirmed";
      case CocoaCloseState::Closed:
        return "CocoaWindowClosed";
    }
    return "CocoaCloseStateUnknown";
  }
  // Application accepted the request (after save
  // prompts etc.); the native window may now close.
  std::string confirm_close() {
    switch (state_) {
      case CocoaCloseState::CloseRequested:
        state_ = CocoaCloseState::CloseConfirmed;
        return "";
      case CocoaCloseState::Open:
        return "CocoaCloseConfirmWithoutRequest";
      case CocoaCloseState::CloseConfirmed:
        return "CocoaCloseAlreadyConfirmed";
      case CocoaCloseState::Closed:
        return "CocoaWindowClosed";
    }
    return "CocoaCloseStateUnknown";
  }
  // Application vetoed the request; window lives on.
  std::string cancel_close() {
    switch (state_) {
      case CocoaCloseState::CloseRequested:
        state_ = CocoaCloseState::Open;
        return "";
      case CocoaCloseState::Open:
        return "CocoaCloseCancelWithoutRequest";
      case CocoaCloseState::CloseConfirmed:
        return "CocoaCloseAlreadyConfirmed";
      case CocoaCloseState::Closed:
        return "CocoaWindowClosed";
    }
    return "CocoaCloseStateUnknown";
  }
  // Native window is gone (confirmed close finished,
  // or programmatic IEditorWindow::close()).
  std::string mark_closed() {
    if (state_ == CocoaCloseState::Closed)
      return "CocoaWindowClosed";
    state_ = CocoaCloseState::Closed;
    return "";
  }
  void reset() { state_ = CocoaCloseState::Open; }

 private:
  CocoaCloseState state_ = CocoaCloseState::Open;
};

// ---- IEditorWindow adapter ------------------------

struct CocoaNativeHandles {
  void* ns_window = nullptr;    // NSWindow*
  void* content_view = nullptr; // NSView*
  void* metal_layer = nullptr;  // CAMetalLayer*
};

// Platform-independent core of the Cocoa backend.
// The .mm owns the NSWindow/CAMetalLayer and feeds
// inject_*; tests drive the same inject_* surface
// headlessly. Full-fidelity events queue as
// wf::WindowEvent (drain_window_events); poll()
// converts to the shell::EditorWindowEvent shape
// IEditorWindow promises, which has no button /
// pressed / focus / DPI fields, so that conversion
// is documented-lossy and whichever drain runs
// first wins.
class CocoaEditorWindowAdapter final
    : public shell::IEditorWindow {
 public:
  shell::WindowCaps caps() const override {
    shell::WindowCaps c;
    c.backend = shell::EditorWindowBackend::Cocoa;
    c.real_window = native_attached_;
    c.verified = false;  // no real Mac run yet
    c.software_rendering = false;
    c.note = native_attached_
                 ? "NSWindow+CAMetalLayer attached; real-window "
                   "GUI and Metal present NOT_VERIFIED"
                 : "Cocoa data-layer adapter, no NSWindow "
                   "attached; real-window GUI NOT_VERIFIED";
    return c;
  }

  bool open(const std::string& title, std::uint32_t w,
            std::uint32_t h) override {
    CocoaWindowConfig cfg = config_;
    cfg.title = title;
    cfg.content_width_points = w;
    cfg.content_height_points = h;
    return open_with_config(cfg).empty();
  }
  // Named-error form of open(); empty means open.
  std::string open_with_config(const CocoaWindowConfig& cfg) {
    if (open_) return "CocoaWindowAlreadyOpen";
    const std::string err = validate_config(cfg);
    if (!err.empty()) return err;
    config_ = cfg;
    width_points_ = cfg.content_width_points;
    height_points_ = cfg.content_height_points;
    backing_scale_ = cfg.backing_scale;
    std::uint32_t bw = 0, bh = 0;
    const std::string berr = backing_pixel_size(
        width_points_, height_points_, backing_scale_, &bw, &bh);
    if (!berr.empty()) return berr;
    backing_width_px_ = bw;
    backing_height_px_ = bh;
    close_machine_.reset();
    modifiers_ = CocoaModifiers{};
    queue_.clear();
    frames_presented_ = 0;
    focused_ = false;
    minimized_ = false;
    open_ = true;
    return "";
  }

  std::vector<shell::EditorWindowEvent> poll() override {
    std::vector<WindowEvent> raw;
    raw.swap(queue_);
    std::vector<shell::EditorWindowEvent> out;
    for (const WindowEvent& e : raw) {
      shell::EditorWindowEvent se;
      bool keep = true;
      switch (e.type) {
        case WindowEventType::CloseRequested:
          se.type = shell::EditorWindowEvent::Type::Close;
          break;
        case WindowEventType::Resized:
        case WindowEventType::DpiChanged:
        case WindowEventType::DisplayChanged:
          se.type = shell::EditorWindowEvent::Type::Resize;
          se.width = e.width;
          se.height = e.height;
          break;
        case WindowEventType::KeyPressed:
        case WindowEventType::KeyReleased:
          se.type = shell::EditorWindowEvent::Type::Key;
          se.key = static_cast<int>(e.key);
          break;
        case WindowEventType::MouseMoved:
          se.type = shell::EditorWindowEvent::Type::MouseMove;
          se.x = e.mouse_x;
          se.y = e.mouse_y;
          break;
        case WindowEventType::MouseButtonPressed:
        case WindowEventType::MouseButtonReleased:
          se.type = shell::EditorWindowEvent::Type::MouseButton;
          se.x = e.mouse_x;
          se.y = e.mouse_y;
          break;
        case WindowEventType::MouseWheel:
          se.type = shell::EditorWindowEvent::Type::Wheel;
          se.x = e.mouse_x;
          se.y = e.mouse_y;
          se.wheel = e.wheel_delta;
          break;
        case WindowEventType::TextInput:
          se.type = shell::EditorWindowEvent::Type::Text;
          se.text = e.text_char;
          break;
        case WindowEventType::FocusGained:
        case WindowEventType::FocusLost:
        case WindowEventType::Minimized:
        case WindowEventType::Restored:
        case WindowEventType::DragEntered:
        case WindowEventType::DragOver:
        case WindowEventType::DragLeft:
        case WindowEventType::FilesDropped:
          keep = false;  // no shell shape; use raw drain
          break;
      }
      if (keep) out.push_back(se);
    }
    return out;
  }
  std::vector<WindowEvent> drain_window_events() {
    std::vector<WindowEvent> out;
    out.swap(queue_);
    return out;
  }

  // Frame counting only until a Metal drawable path
  // exists; never claims a presented drawable.
  bool present() override {
    if (!open_ || minimized_) return false;
    if (close_machine_.state() ==
        CocoaCloseState::CloseConfirmed)
      return false;
    ++frames_presented_;
    return true;
  }
  void close() override {
    if (!open_) return;
    close_machine_.mark_closed();
    open_ = false;
    native_attached_ = false;
    handles_ = CocoaNativeHandles{};
  }
  bool is_open() const override { return open_; }

  // -- native attachment (called by the .mm only) --
  std::string mark_native_attached(CocoaNativeHandles handles) {
    if (!open_) return "CocoaWindowNotOpen";
    if (handles.ns_window == nullptr ||
        handles.content_view == nullptr ||
        handles.metal_layer == nullptr)
      return "CocoaNativeHandlesIncomplete";
    if (native_attached_) return "CocoaNativeAlreadyAttached";
    handles_ = handles;
    native_attached_ = true;
    return "";
  }
  void mark_native_detached() {
    native_attached_ = false;
    handles_ = CocoaNativeHandles{};
  }
  bool native_attached() const { return native_attached_; }
  CocoaNativeHandles native_handles() const { return handles_; }

  // -- event injection (the .mm event pump) --------
  std::string inject_key(std::uint16_t keycode, bool pressed,
                         bool repeat) {
    std::string err = require_open();
    if (!err.empty()) return err;
    // Auto-repeat keyDown is a real KeyPressed on
    // Win32/X11 parity; repeat is recorded for the
    // caller but does not suppress the event.
    (void)repeat;
    WindowEvent e;
    e.type = pressed ? WindowEventType::KeyPressed
                     : WindowEventType::KeyReleased;
    e.key = map_cocoa_keycode(keycode);
    queue_.push_back(e);
    return "";
  }
  std::string inject_modifiers(std::uint64_t flags) {
    std::string err = require_open();
    if (!err.empty()) return err;
    CocoaModifiers next;
    err = decode_modifiers(flags, &next);
    if (!err.empty()) return err;
    std::vector<WindowEvent> events =
        modifier_transition_events(modifiers_, next);
    modifiers_ = next;
    for (const WindowEvent& e : events) queue_.push_back(e);
    return "";
  }
  std::string inject_text(char32_t cp) {
    std::string err = require_open();
    if (!err.empty()) return err;
    err = validate_text_code_point(cp);
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = WindowEventType::TextInput;
    e.text_char = cp;
    queue_.push_back(e);
    return "";
  }
  std::string inject_mouse_move(float cocoa_x, float cocoa_y) {
    float x = 0.0f, y = 0.0f;
    std::string err = flip_checked(cocoa_x, cocoa_y, &x, &y);
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = WindowEventType::MouseMoved;
    e.mouse_x = x;
    e.mouse_y = y;
    queue_.push_back(e);
    return "";
  }
  std::string inject_mouse_button(std::int64_t button_number,
                                  bool pressed, float cocoa_x,
                                  float cocoa_y) {
    MouseButton button = MouseButton::Left;
    std::string err = map_mouse_button(button_number, &button);
    if (!err.empty()) return err;
    float x = 0.0f, y = 0.0f;
    err = flip_checked(cocoa_x, cocoa_y, &x, &y);
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = pressed ? WindowEventType::MouseButtonPressed
                     : WindowEventType::MouseButtonReleased;
    e.button = button;
    e.mouse_x = x;
    e.mouse_y = y;
    queue_.push_back(e);
    return "";
  }
  std::string inject_wheel(float delta_y, bool precise,
                           float cocoa_x, float cocoa_y) {
    float notches = 0.0f;
    std::string err = normalize_wheel(delta_y, precise, &notches);
    if (!err.empty()) return err;
    float x = 0.0f, y = 0.0f;
    err = flip_checked(cocoa_x, cocoa_y, &x, &y);
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = WindowEventType::MouseWheel;
    e.wheel_delta = notches;
    e.mouse_x = x;
    e.mouse_y = y;
    queue_.push_back(e);
    return "";
  }
  std::string inject_resize(double content_width_points,
                            double content_height_points,
                            float backing_scale) {
    std::string err = require_open();
    if (!err.empty()) return err;
    CocoaResize r;
    err = map_resize(content_width_points, content_height_points,
                     backing_scale, backing_scale_, &r);
    if (!err.empty()) return err;
    const bool size_changed =
        r.content_width_points != width_points_ ||
        r.content_height_points != height_points_;
    width_points_ = r.content_width_points;
    height_points_ = r.content_height_points;
    backing_width_px_ = r.backing_width_px;
    backing_height_px_ = r.backing_height_px;
    backing_scale_ = r.backing_scale;
    if (size_changed) {
      WindowEvent e;
      e.type = WindowEventType::Resized;
      e.width = width_points_;
      e.height = height_points_;
      queue_.push_back(e);
    }
    if (r.scale_changed) {
      WindowEvent e;
      e.type = WindowEventType::DpiChanged;
      e.width = width_points_;
      e.height = height_points_;
      e.dpi_scale = backing_scale_;
      queue_.push_back(e);
    }
    return "";
  }
  std::string inject_focus(bool gained) {
    std::string err = require_open();
    if (!err.empty()) return err;
    if (focused_ == gained)
      return gained ? "CocoaFocusAlreadyGained"
                    : "CocoaFocusAlreadyLost";
    focused_ = gained;
    WindowEvent e;
    e.type = gained ? WindowEventType::FocusGained
                    : WindowEventType::FocusLost;
    e.width = width_points_;
    e.height = height_points_;
    queue_.push_back(e);
    return "";
  }
  std::string inject_minimized(bool minimized) {
    std::string err = require_open();
    if (!err.empty()) return err;
    if (minimized_ == minimized)
      return minimized ? "CocoaAlreadyMinimized"
                       : "CocoaAlreadyRestored";
    minimized_ = minimized;
    WindowEvent e;
    e.type = minimized ? WindowEventType::Minimized
                       : WindowEventType::Restored;
    e.width = width_points_;  // restore size retained
    e.height = height_points_;
    queue_.push_back(e);
    return "";
  }
  // windowShouldClose: path. Records the request and
  // queues CloseRequested; the .mm answers NO to
  // AppKit so the application decides (Win32
  // WM_CLOSE parity).
  std::string inject_close_request() {
    std::string err = require_open();
    if (!err.empty()) return err;
    err = close_machine_.request_close();
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = WindowEventType::CloseRequested;
    e.width = width_points_;
    e.height = height_points_;
    queue_.push_back(e);
    return "";
  }
  // Drag-and-drop (122nd cut B group): the .mm
  // NSDraggingDestination methods parse the
  // pasteboard through platform/dragsource122.h
  // and queue the result here. Coordinates arrive
  // in Cocoa view points (origin bottom-left) and
  // flip through the same checked path as mouse
  // events; a refused flip queues nothing and
  // returns the named error. drop_error carries a
  // named platform refusal for malformed drags.
  // Real Mac drag-and-drop NOT_VERIFIED.
  std::string inject_drag122(
      WindowEventType type,
      const std::vector<std::string>& paths,
      std::size_t file_count, float cocoa_x,
      float cocoa_y, const std::string& drop_error) {
    float x = 0.0f, y = 0.0f;
    std::string err = flip_checked(cocoa_x, cocoa_y, &x, &y);
    if (!err.empty()) return err;
    WindowEvent e;
    e.type = type;
    e.mouse_x = x;
    e.mouse_y = y;
    e.drop_paths = paths;
    e.drop_file_count = file_count;
    e.drop_error = drop_error;
    queue_.push_back(e);
    return "";
  }
  std::string confirm_close() {
    std::string err = require_open();
    if (!err.empty()) return err;
    return close_machine_.confirm_close();
  }
  std::string cancel_close() {
    std::string err = require_open();
    if (!err.empty()) return err;
    return close_machine_.cancel_close();
  }

  // -- state readback ------------------------------
  const CocoaWindowConfig& config() const { return config_; }
  std::uint32_t width_points() const { return width_points_; }
  std::uint32_t height_points() const { return height_points_; }
  std::uint32_t backing_width_px() const {
    return backing_width_px_;
  }
  std::uint32_t backing_height_px() const {
    return backing_height_px_;
  }
  float backing_scale() const { return backing_scale_; }
  bool focused() const { return focused_; }
  bool minimized() const { return minimized_; }
  bool close_requested() const {
    return close_machine_.close_requested();
  }
  CocoaCloseState close_state() const {
    return close_machine_.state();
  }
  CocoaModifiers modifiers() const { return modifiers_; }
  std::uint64_t frames_presented() const {
    return frames_presented_;
  }
  std::size_t queued_events() const { return queue_.size(); }

 private:
  std::string require_open() const {
    if (!open_) return "CocoaWindowNotOpen";
    if (close_machine_.state() == CocoaCloseState::Closed)
      return "CocoaWindowClosed";
    return "";
  }
  std::string flip_checked(float cocoa_x, float cocoa_y, float* x,
                           float* y) {
    std::string err = require_open();
    if (!err.empty()) return err;
    return flip_mouse_y(cocoa_x, cocoa_y,
                        static_cast<float>(height_points_), x, y);
  }

  CocoaWindowConfig config_;
  CocoaCloseMachine close_machine_;
  CocoaModifiers modifiers_;
  CocoaNativeHandles handles_;
  std::vector<WindowEvent> queue_;
  std::uint32_t width_points_ = 0;
  std::uint32_t height_points_ = 0;
  std::uint32_t backing_width_px_ = 0;
  std::uint32_t backing_height_px_ = 0;
  float backing_scale_ = 1.0f;
  std::uint64_t frames_presented_ = 0;
  bool open_ = false;
  bool native_attached_ = false;
  bool focused_ = false;
  bool minimized_ = false;
};

// ---- Native bridge (defined in cocoa_window.mm) ---
// Declared here so the adapter contract is one
// place; definitions exist only in the APPLE-only
// Objective-C++ translation unit. Calling these on
// a non-Apple build is a link error by design, not
// a silent stub. All return a named error string,
// empty on success.
std::string cocoa_native_create(CocoaEditorWindowAdapter& adapter,
                                const CocoaWindowConfig& cfg);
std::string cocoa_native_pump_events(
    CocoaEditorWindowAdapter& adapter);
std::string cocoa_native_present(CocoaEditorWindowAdapter& adapter);
std::string cocoa_native_destroy(CocoaEditorWindowAdapter& adapter);

}  // namespace wf::editor::cocoa89
