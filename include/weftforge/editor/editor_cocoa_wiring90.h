#pragma once

// Shuttleforge editor step 36 (ninetieth cut B
// group, 2026-12-26): Cocoa wiring. The
// eighty-ninth cut landed the Mac Cocoa window
// backend first step (editor_cocoa_window89.h data
// layer + src/editor/cocoa_window.mm real
// Objective-C++ NSWindow + CAMetalLayer, CMake
// APPLE only) and named the missing wiring: no
// wf::WindowBackend::Cocoa in create_window and no
// apps/editor --cocoa flag. This cut wires both:
//
//   1. wf::WindowBackend::Cocoa exists;
//      wf::create_window routes it through the pure
//      wf::decide_window_factory decision (window.h):
//      APPLE + registered bridge -> the
//      cocoa_window.mm bridge factory below;
//      non-APPLE -> named refusal
//      CocoaBackendRequiresApple; APPLE without a
//      registered bridge -> CocoaBackendNotRegistered.
//      Headless / X11 / Win32 routing and refusal
//      messages are unchanged. The bridge registers
//      instead of the platform factory linking editor
//      code directly (ADR-0007: game/viewer targets
//      link the platform layer, never the editor).
//   2. apps/editor --cocoa (APPLE only; elsewhere a
//      named refusal before any device/window work,
//      never a silent headless fallback) and --help.
//   3. The RHI refuses a Cocoa swapchain by name
//      (CocoaMetalSurfaceNotWired) instead of falling
//      into the X11 surface branch:
//      VK_EXT_metal_surface over the CAMetalLayer is
//      a later step.
//
// Caliber, in plain fields: kRealMacRunVerified and
// kMetalSurfaceWired stay false. Mac compilation,
// the real NSWindow, real clicks, CAMetalLayer
// drawable present and real GPU are NOT_VERIFIED
// (the preparation VM has no Mac/Xcode). The
// acceptance gap MacCocoaWindowBackendMissing stays
// open until a real Mac run passes; landing wiring
// does not close it. A3 stays unauthorized,
// AiPolicy not widened. carrier 0/4, template 0/7,
// READY NONE, formal 0. Header-only data layer; the
// bridge definitions live in cocoa_window.mm
// (APPLE only).

#include <memory>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cocoa_window89.h"
#include "weftforge/platform/window.h"

namespace wf::editor::cocoa90 {

inline constexpr bool kRealMacRunVerified = false;
inline constexpr bool kMetalSurfaceWired = false;
// Same gap name as the eighty-eighth/ninth cuts; it
// is retired by a passing real Mac run, not by
// source landing.
inline constexpr const char* kAcceptanceGapName =
    cocoa89::kAcceptanceGapName;

inline constexpr bool kPlatformIsApple =
#if defined(__APPLE__)
    true;
#else
    false;
#endif

// ---- Editor backend flag parsing ------------------
// Scans argv (without program name) for the window
// backend flags and --help/-h only; every other
// editor option stays with apps/editor/main.cpp.
// Unknown arguments are not this layer's business.
struct EditorBackendArgs {
  WindowBackendFlags flags;
  bool help = false;
};
inline EditorBackendArgs parse_editor_backend_args(
    const std::vector<std::string>& argv) {
  EditorBackendArgs out;
  for (const std::string& arg : argv) {
    if (arg == "--win32") {
      out.flags.win32 = true;
    } else if (arg == "--x11") {
      out.flags.x11 = true;
    } else if (arg == "--cocoa") {
      out.flags.cocoa = true;
    } else if (arg == "--help" || arg == "-h") {
      out.help = true;
    }
  }
  return out;
}

// Selection for this build's platform; the pure
// rules (precedence, conflict, non-APPLE refusal)
// live in wf::select_window_backend (window.h).
inline WindowBackendSelection select_editor_backend(
    const WindowBackendFlags& flags) {
  return select_window_backend(flags, kPlatformIsApple);
}

// ---- Usage text (--help) --------------------------
// One source for the editor app's --help output so
// the acceptance script and tests check the same
// text the binary prints.
inline const char* editor_usage_text() {
  return
      "Usage: weftforge_editor [options]\n"
      "  --project <path>        open an existing project\n"
      "  --new-project <path>    create a project at path\n"
      "  --project-name <name>   name for --new-project\n"
      "  --script <path>         run an editor script\n"
      "  --screenshot <path>     write a PNG screenshot\n"
      "  --work-dir <path>       script working directory\n"
      "  --source-dir <path>     script source directory\n"
      "  --frames <n>            frames to pump (default 6)\n"
      "  --width <n>             window width (default 1280)\n"
      "  --height <n>            window height (default 720)\n"
      "  --win32                 real Win32 window (Windows only)\n"
      "  --x11                   real X11 window (needs a display)\n"
      "  --cocoa                 real Cocoa NSWindow + CAMetalLayer\n"
      "                          window (macOS/APPLE only; refused\n"
      "                          by name CocoaBackendRequiresApple\n"
      "                          on other platforms; Mac run and\n"
      "                          Metal present NOT_VERIFIED)\n"
      "  --dpi <scale>           override window DPI scale\n"
      "  --no-validation         disable Vulkan validation\n"
      "  --help, -h              show this help and exit\n"
      "Default (no backend flag): headless window.\n";
}

// ---- Native bridge (defined in cocoa_window.mm) ---
// APPLE only, like the eighty-ninth cut bridge:
// calling these on a non-Apple build is a link error
// by design, not a silent stub. The editor app calls
// register_cocoa_window_bridge() under __APPLE__
// before create_window when --cocoa was selected;
// registration failure is a named error string,
// empty on success.
Result<std::unique_ptr<Window>> cocoa_window_factory(
    const WindowDesc& desc);
std::string register_cocoa_window_bridge();

}  // namespace wf::editor::cocoa90
