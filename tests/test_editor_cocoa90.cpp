// Ninetieth cut B group: Cocoa wiring tests.
// Covers the platform-independent wiring data layer
// (editor_cocoa_wiring90.h + the selection/factory
// decision in platform/window.h) and the real
// wf::create_window factory TU
// (src/platform/window_headless.cpp, included below
// so the single-TU test exercises the actual factory
// and bridge registration, not a copy):
//   - editor backend flag parsing (--win32/--x11/
//     --cocoa/--help) and selection, including the
//     non-APPLE --cocoa named refusal
//     (CocoaBackendRequiresApple, no silent headless
//     fallback) and the --cocoa conflict refusal;
//   - decide_window_factory routing for every
//     backend/platform/registration combination,
//     with the pre-existing X11/Win32 refusal
//     messages unchanged;
//   - create_window itself: headless unchanged,
//     Cocoa refused by name off APPLE even after a
//     bridge factory is registered (registration
//     semantics: null refused, first wins), Win32/X11
//     refusals unchanged where not compiled in;
//   - --help usage text lists --cocoa with its
//     refusal name and NOT_VERIFIED caliber.
//
// Honest caliber: no Mac here. The APPLE-only
// Objective-C++ bridge (src/editor/cocoa_window.mm)
// compilation, the real NSWindow, real clicks,
// CAMetalLayer drawable present and real GPU are
// NOT_VERIFIED; the acceptance gap
// MacCocoaWindowBackendMissing stays open until a
// real Mac run passes. A3 unauthorized, AiPolicy
// not widened. Own main, single TU.
//
// Build: g++ -std=c++20 -Iinclude -O0 -Wall
//   -Wextra -Wpedantic -Werror
//   tests/test_editor_cocoa90.cpp
//   -o /tmp/test_editor_cocoa90
#include <cstdint>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "weftforge/editor/editor_cocoa_wiring90.h"
#include "../src/platform/window_headless.cpp"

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
bool starts_with(const std::string& text, const char* prefix) {
  return text.rfind(prefix, 0) == 0;
}
bool contains(const std::string& text, const char* needle) {
  return text.find(needle) != std::string::npos;
}

namespace cocoa90 = wf::editor::cocoa90;
using wf::WindowBackend;
using wf::WindowBackendFlags;

void test_caliber() {
  check(!cocoa90::kRealMacRunVerified,
        "real Mac run not verified");
  check(!cocoa90::kMetalSurfaceWired,
        "metal surface not wired");
  check(std::string(cocoa90::kAcceptanceGapName) ==
            "MacCocoaWindowBackendMissing",
        "acceptance gap name retained");
#if defined(__APPLE__)
  check(cocoa90::kPlatformIsApple, "platform apple true");
#else
  check(!cocoa90::kPlatformIsApple, "platform apple false");
#endif
  check(std::string(wf::kCocoaBackendRequiresApple) ==
            "CocoaBackendRequiresApple",
        "refusal name requires-apple");
  check(std::string(wf::kCocoaBackendNotRegistered) ==
            "CocoaBackendNotRegistered",
        "refusal name not-registered");
  check(std::string(wf::kCocoaBackendConflict) ==
            "CocoaBackendConflict",
        "refusal name conflict");
  check(std::string(wf::kCocoaMetalSurfaceNotWired) ==
            "CocoaMetalSurfaceNotWired",
        "refusal name metal-surface");
}

void test_parse_args() {
  using cocoa90::parse_editor_backend_args;
  auto empty = parse_editor_backend_args({});
  check(!empty.flags.win32 && !empty.flags.x11 &&
            !empty.flags.cocoa && !empty.help,
        "parse empty");
  auto cocoa = parse_editor_backend_args({"--cocoa"});
  check(cocoa.flags.cocoa && !cocoa.flags.win32 &&
            !cocoa.flags.x11 && !cocoa.help,
        "parse --cocoa");
  auto all = parse_editor_backend_args(
      {"--project", "p", "--win32", "--x11", "--cocoa",
       "--frames", "6", "--help"});
  check(all.flags.win32 && all.flags.x11 &&
            all.flags.cocoa && all.help,
        "parse all flags among other options");
  auto short_help = parse_editor_backend_args({"-h"});
  check(short_help.help && !short_help.flags.cocoa,
        "parse -h");
  auto unknown = parse_editor_backend_args(
      {"--cocoa=1", "--coco", "cocoa", "--unknown"});
  check(!unknown.flags.cocoa && !unknown.help,
        "parse exact match only");
  auto repeated =
      parse_editor_backend_args({"--cocoa", "--cocoa"});
  check(repeated.flags.cocoa, "parse repeated --cocoa");
}

void test_select_backend() {
  // Existing precedence unchanged on both platforms.
  for (bool apple : {false, true}) {
    auto none = wf::select_window_backend({}, apple);
    check(none.error.empty() &&
              none.backend == WindowBackend::Headless,
          "select none headless");
    WindowBackendFlags f;
    f.x11 = true;
    auto x11 = wf::select_window_backend(f, apple);
    check(x11.error.empty() &&
              x11.backend == WindowBackend::X11,
          "select x11");
    f.win32 = true;
    auto both = wf::select_window_backend(f, apple);
    check(both.error.empty() &&
              both.backend == WindowBackend::Win32,
          "select win32 precedence over x11 unchanged");
    f.x11 = false;
    auto win32 = wf::select_window_backend(f, apple);
    check(win32.error.empty() &&
              win32.backend == WindowBackend::Win32,
          "select win32");
  }
  // --cocoa: APPLE selects, non-APPLE named refusal
  // with no silent headless fallback.
  WindowBackendFlags cocoa;
  cocoa.cocoa = true;
  auto on_apple = wf::select_window_backend(cocoa, true);
  check(on_apple.error.empty() &&
            on_apple.backend == WindowBackend::Cocoa,
        "select cocoa on apple");
  auto off_apple = wf::select_window_backend(cocoa, false);
  check(starts_with(off_apple.error,
                    "CocoaBackendRequiresApple"),
        "select cocoa off apple refused by name");
  check(contains(off_apple.error, "refusing instead of "
                                  "falling back"),
        "select cocoa refusal says no fallback");
  // --cocoa combined with another backend: named
  // conflict on both platforms (conflict wins over
  // the platform refusal so the message is stable).
  for (bool apple : {false, true}) {
    WindowBackendFlags f;
    f.cocoa = true;
    f.win32 = true;
    auto conflict = wf::select_window_backend(f, apple);
    check(starts_with(conflict.error,
                      "CocoaBackendConflict"),
          "select cocoa+win32 conflict");
    f.win32 = false;
    f.x11 = true;
    conflict = wf::select_window_backend(f, apple);
    check(starts_with(conflict.error,
                      "CocoaBackendConflict"),
          "select cocoa+x11 conflict");
  }
  // Editor-layer selection uses this build's platform.
  auto editor = cocoa90::select_editor_backend(cocoa);
  if (cocoa90::kPlatformIsApple) {
    check(editor.error.empty() &&
              editor.backend == WindowBackend::Cocoa,
          "editor select cocoa on apple build");
  } else {
    check(starts_with(editor.error,
                      "CocoaBackendRequiresApple"),
          "editor select cocoa refused on this build");
  }
}

void test_factory_decision() {
  using wf::decide_window_factory;
  using wf::WindowFactoryRoute;
  // Headless always routes.
  for (bool apple : {false, true}) {
    auto d = decide_window_factory(WindowBackend::Headless,
                                   apple, false, false,
                                   false);
    check(d.route == WindowFactoryRoute::Headless &&
              d.error.empty(),
          "decision headless");
  }
  // X11 / Win32: compiled-in routes, otherwise the
  // pre-existing refusal messages verbatim.
  auto d = decide_window_factory(WindowBackend::X11, false,
                                 false, true, false);
  check(d.route == WindowFactoryRoute::X11, "decision x11 in");
  d = decide_window_factory(WindowBackend::X11, true, true,
                            false, true);
  check(d.route == WindowFactoryRoute::Refused &&
            d.error == "X11 backend not compiled in" &&
            d.error_code == wf::ErrorCode::Unavailable,
        "decision x11 refusal unchanged");
  d = decide_window_factory(WindowBackend::Win32, false,
                            false, false, true);
  check(d.route == WindowFactoryRoute::Win32,
        "decision win32 in");
  d = decide_window_factory(WindowBackend::Win32, true, true,
                            true, false);
  check(d.route == WindowFactoryRoute::Refused &&
            d.error == "Win32 backend not compiled in" &&
            d.error_code == wf::ErrorCode::Unavailable,
        "decision win32 refusal unchanged");
  // Cocoa: non-APPLE refused by name whether or not
  // a factory is registered; APPLE needs the bridge.
  for (bool registered : {false, true}) {
    d = decide_window_factory(WindowBackend::Cocoa, false,
                              registered, true, true);
    check(d.route == WindowFactoryRoute::Refused &&
              starts_with(d.error,
                          "CocoaBackendRequiresApple") &&
              d.error_code == wf::ErrorCode::Unavailable,
          "decision cocoa off apple refused");
  }
  d = decide_window_factory(WindowBackend::Cocoa, true,
                            false, false, false);
  check(d.route == WindowFactoryRoute::Refused &&
            starts_with(d.error,
                        "CocoaBackendNotRegistered"),
        "decision cocoa apple unregistered refused");
  d = decide_window_factory(WindowBackend::Cocoa, true, true,
                            false, false);
  check(d.route == WindowFactoryRoute::CocoaBridge &&
            d.error.empty(),
        "decision cocoa apple registered routes to bridge");
  // Unknown backend value: pre-existing refusal.
  d = decide_window_factory(
      static_cast<WindowBackend>(99), true, true, true, true);
  check(d.route == WindowFactoryRoute::Refused &&
            d.error == "unknown window backend" &&
            d.error_code == wf::ErrorCode::InvalidArgument,
        "decision unknown backend unchanged");
}

void test_usage_text() {
  const std::string usage = cocoa90::editor_usage_text();
  check(contains(usage, "--cocoa"), "usage lists --cocoa");
  check(contains(usage, "--win32"), "usage lists --win32");
  check(contains(usage, "--x11"), "usage lists --x11");
  check(contains(usage, "--help"), "usage lists --help");
  check(contains(usage, "CocoaBackendRequiresApple"),
        "usage names cocoa refusal");
  check(contains(usage, "NOT_VERIFIED"),
        "usage keeps NOT_VERIFIED caliber");
  check(contains(usage, "headless"),
        "usage states headless default");
}

int g_fake_factory_calls = 0;
wf::Result<std::unique_ptr<wf::Window>> fake_cocoa_factory(
    const wf::WindowDesc&) {
  ++g_fake_factory_calls;
  return wf::make_error(wf::ErrorCode::Unavailable,
                        "FakeCocoaFactoryCalled");
}
wf::Result<std::unique_ptr<wf::Window>> other_cocoa_factory(
    const wf::WindowDesc&) {
  return wf::make_error(wf::ErrorCode::Unavailable,
                        "OtherCocoaFactoryCalled");
}

void test_real_factory() {
  // Headless path unchanged.
  wf::WindowDesc desc;
  desc.width = 640;
  desc.height = 480;
  auto headless = wf::create_window(desc);
  check(headless.ok(), "factory headless creates");
  if (headless.ok()) {
    check(headless.value()->backend() ==
              WindowBackend::Headless,
          "factory headless backend");
    check(headless.value()->width() == 640 &&
              headless.value()->height() == 480,
          "factory headless size");
    check(headless.value()->visible(),
          "factory headless visible");
  }
  // Zero size refusal unchanged, also for Cocoa.
  wf::WindowDesc zero;
  zero.width = 0;
  auto zero_result = wf::create_window(zero);
  check(!zero_result.ok() &&
            zero_result.error().code ==
                wf::ErrorCode::InvalidArgument,
        "factory zero size refused");
  zero.backend = WindowBackend::Cocoa;
  zero_result = wf::create_window(zero);
  check(!zero_result.ok() &&
            zero_result.error().code ==
                wf::ErrorCode::InvalidArgument,
        "factory cocoa zero size refused first");

  // Before registration nothing is available (this
  // test TU links no editor bridge).
  check(!wf::cocoa_available(),
        "cocoa unavailable before registration");

  // Cocoa through the real factory.
  wf::WindowDesc cocoa_desc;
  cocoa_desc.backend = WindowBackend::Cocoa;
  auto cocoa_result = wf::create_window(cocoa_desc);
  check(!cocoa_result.ok(), "factory cocoa no fake window");
  if (!cocoa90::kPlatformIsApple) {
    check(starts_with(cocoa_result.error().message,
                      "CocoaBackendRequiresApple") &&
              cocoa_result.error().code ==
                  wf::ErrorCode::Unavailable,
          "factory cocoa refused by name off apple");
  } else {
    check(starts_with(cocoa_result.error().message,
                      "CocoaBackendNotRegistered"),
          "factory cocoa unregistered refused on apple");
  }

#if !defined(_WIN32)
  wf::WindowDesc win32_desc;
  win32_desc.backend = WindowBackend::Win32;
  auto win32_result = wf::create_window(win32_desc);
  check(!win32_result.ok() &&
            win32_result.error().message ==
                "Win32 backend not compiled in",
        "factory win32 refusal unchanged");
#endif
#if !defined(WF_HAVE_X11)
  wf::WindowDesc x11_desc;
  x11_desc.backend = WindowBackend::X11;
  auto x11_result = wf::create_window(x11_desc);
  check(!x11_result.ok() &&
            x11_result.error().message ==
                "X11 backend not compiled in",
        "factory x11 refusal unchanged");
#endif

  // Registration semantics: null refused, first
  // factory wins, same factory re-registers cleanly.
  check(!wf::register_cocoa_window_factory(nullptr),
        "register null refused");
  check(wf::register_cocoa_window_factory(
            &fake_cocoa_factory),
        "register bridge factory");
  check(wf::register_cocoa_window_factory(
            &fake_cocoa_factory),
        "re-register same factory ok");
  check(!wf::register_cocoa_window_factory(
            &other_cocoa_factory),
        "register different factory refused");
  check(wf::cocoa_available() == cocoa90::kPlatformIsApple,
        "cocoa_available tracks apple+registered");

  // After registration: off APPLE the platform
  // refusal still wins and the bridge is never
  // called; on APPLE routing reaches the bridge.
  g_fake_factory_calls = 0;
  cocoa_result = wf::create_window(cocoa_desc);
  check(!cocoa_result.ok(), "factory cocoa still no fake");
  if (!cocoa90::kPlatformIsApple) {
    check(starts_with(cocoa_result.error().message,
                      "CocoaBackendRequiresApple"),
          "factory cocoa off apple refusal after register");
    check(g_fake_factory_calls == 0,
          "bridge not called off apple");
  } else {
    check(cocoa_result.error().message ==
              "FakeCocoaFactoryCalled",
          "factory cocoa routes to bridge on apple");
    check(g_fake_factory_calls == 1, "bridge called once");
  }
}

}  // namespace

int main() {
  test_caliber();
  test_parse_args();
  test_select_backend();
  test_factory_decision();
  test_usage_text();
  test_real_factory();
  std::printf(
      "editor_cocoa90 checks=%d failures=%d "
      "real_mac_run=NOT_VERIFIED real_gpu=NOT_VERIFIED "
      "gap=MacCocoaWindowBackendMissing\n",
      g_checks, g_fail);
  return g_fail == 0 ? 0 : 1;
}
