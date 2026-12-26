// Ninety-second cut B group: RHI Cocoa swapchain
// wiring decision layer (cocoa_rhi92.h over
// metal_surface91.h). Single TU, header-only. Covers
// the non-APPLE named refusal (kept compatible with
// window.h kCocoaMetalSurfaceNotWired), APPLE
// extension-probe refusals and create-parameter
// refusals, and the proceed decision with derived
// drawable size. No surface is created; Mac
// real-machine run and real GPU NOT_VERIFIED.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/platform/window.h"
#include "weftforge/render/cocoa_rhi92.h"

namespace c92 = wf::render::cocoa92;
namespace m91 = wf::render::metal91;

static int g_checks = 0;
static int g_failures = 0;
#define CHECK(cond)                                       \
  do {                                                    \
    ++g_checks;                                           \
    if (!(cond)) {                                        \
      ++g_failures;                                       \
      std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,  \
                  #cond);                                 \
    }                                                     \
  } while (0)

static bool contains(const std::string& text,
                     const std::string& needle) {
  return text.find(needle) != std::string::npos;
}

// Stand-in CAMetalLayer address; never dereferenced.
static int g_fake_layer = 0;

static m91::ExtensionProbe good_probe() {
  return c92::make_probe(
      {m91::kKhrSurfaceExtension,
       m91::kExtMetalSurfaceExtension},
      {m91::kKhrSwapchainExtension});
}

static m91::CreateParams good_params() {
  return c92::make_create_params(&g_fake_layer, 1280, 720,
                                 2.0);
}

static void test_caliber_and_names() {
  CHECK(!c92::kCocoaSurfaceCreatedOnMac);
  CHECK(!c92::kRealMacRunVerified);
  CHECK(!c92::kRealGpuVerified);
  CHECK(!m91::kMetalSurfaceCreatedOnMac);
  CHECK(!m91::kRealMacRunVerified);
  CHECK(!m91::kRealGpuVerified);
  // Non-APPLE refusal keeps the pre-existing name
  // pinned by the ninetieth-cut tests.
  CHECK(std::string(c92::kRefusalNonApple) ==
        "CocoaMetalSurfaceNotWired");
  CHECK(std::string(c92::kRefusalNonApple) ==
        std::string(wf::kCocoaMetalSurfaceNotWired));
  CHECK(std::string(c92::kRefusalRequiresApple) ==
        "CocoaMetalSurfaceRequiresApple");
  CHECK(std::string(c92::kRefusalCreateFunctionMissing) ==
        "CocoaMetalSurfaceCreateFunctionMissing");
}

static void test_non_apple_refusal() {
  // Perfect probe and params still refuse off APPLE:
  // no CAMetalLayer exists to create a surface over,
  // and there is no fallback surface type.
  const c92::Decision decision = c92::decide_cocoa_rhi(
      false, good_probe(), good_params());
  CHECK(!decision.proceed());
  CHECK(decision.route == c92::Route::Refused);
  CHECK(decision.refusal_name == "CocoaMetalSurfaceNotWired");
  CHECK(contains(decision.message,
                 "CocoaMetalSurfaceNotWired"));
  CHECK(contains(decision.message,
                 "CocoaMetalSurfaceRequiresApple"));
  CHECK(contains(decision.message, "NOT_VERIFIED"));
  CHECK(decision.drawable_width == 0);
  CHECK(decision.drawable_height == 0);

  // The non-APPLE refusal wins over probe/parameter
  // problems (empty probe, null layer, zero size).
  const c92::Decision garbage = c92::decide_cocoa_rhi(
      false, m91::ExtensionProbe{}, m91::CreateParams{});
  CHECK(!garbage.proceed());
  CHECK(garbage.refusal_name == "CocoaMetalSurfaceNotWired");
}

static void test_apple_extension_refusals() {
  struct Case {
    m91::ExtensionProbe probe;
    const char* refusal;
  };
  const Case cases[] = {
      // No VK_KHR_surface enabled.
      {c92::make_probe({m91::kExtMetalSurfaceExtension},
                       {m91::kKhrSwapchainExtension}),
       "MetalSurfaceMissingKhrSurface"},
      // No VK_EXT_metal_surface enabled: the common
      // MoltenVK-absent case; never falls back.
      {c92::make_probe({m91::kKhrSurfaceExtension},
                       {m91::kKhrSwapchainExtension}),
       "MetalSurfaceMissingExtMetalSurface"},
      // No VK_KHR_swapchain enabled on the device.
      {c92::make_probe({m91::kKhrSurfaceExtension,
                        m91::kExtMetalSurfaceExtension},
                       {}),
       "MetalSurfaceMissingKhrSwapchain"},
      // Empty extension name in either list.
      {c92::make_probe({m91::kKhrSurfaceExtension, ""},
                       {m91::kKhrSwapchainExtension}),
       "MetalSurfaceEmptyExtensionName"},
      {c92::make_probe({m91::kKhrSurfaceExtension,
                        m91::kExtMetalSurfaceExtension},
                       {""}),
       "MetalSurfaceEmptyExtensionName"},
      // Nothing enabled at all.
      {c92::make_probe({}, {}),
       "MetalSurfaceMissingKhrSurface"},
  };
  for (const Case& c : cases) {
    const c92::Decision decision =
        c92::decide_cocoa_rhi(true, c.probe, good_params());
    CHECK(!decision.proceed());
    CHECK(decision.route == c92::Route::Refused);
    CHECK(decision.refusal_name == c.refusal);
    CHECK(contains(decision.message, c.refusal));
    CHECK(!decision.probe.ok);
    CHECK(decision.drawable_width == 0);
    CHECK(decision.drawable_height == 0);
  }

  // Probe failure wins over parameter failure.
  const c92::Decision both_bad = c92::decide_cocoa_rhi(
      true, c92::make_probe({}, {}), m91::CreateParams{});
  CHECK(both_bad.refusal_name ==
        "MetalSurfaceMissingKhrSurface");
}

static void test_apple_parameter_refusals() {
  struct Case {
    m91::CreateParams params;
    const char* refusal;
  };
  const double nan =
      std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const Case cases[] = {
      {c92::make_create_params(nullptr, 1280, 720, 2.0),
       "MetalSurfaceNullMetalLayer"},
      {c92::make_create_params(&g_fake_layer, 0, 720, 2.0),
       "MetalSurfaceZeroLogicalWidth"},
      {c92::make_create_params(&g_fake_layer, 1280, 0, 2.0),
       "MetalSurfaceZeroLogicalHeight"},
      {c92::make_create_params(&g_fake_layer, 1280, 720, 0.0),
       "MetalSurfaceInvalidContentsScale"},
      {c92::make_create_params(&g_fake_layer, 1280, 720,
                               -1.0),
       "MetalSurfaceInvalidContentsScale"},
      {c92::make_create_params(&g_fake_layer, 1280, 720, nan),
       "MetalSurfaceInvalidContentsScale"},
      {c92::make_create_params(&g_fake_layer, 1280, 720, inf),
       "MetalSurfaceInvalidContentsScale"},
      {c92::make_create_params(&g_fake_layer, 1280, 720, 4.5),
       "MetalSurfaceInvalidContentsScale"},
  };
  for (const Case& c : cases) {
    const c92::Decision decision =
        c92::decide_cocoa_rhi(true, good_probe(), c.params);
    CHECK(!decision.proceed());
    CHECK(decision.refusal_name == c.refusal);
    CHECK(contains(decision.message, c.refusal));
    CHECK(decision.probe.ok);
    CHECK(!decision.create.ok);
    CHECK(decision.drawable_width == 0);
    CHECK(decision.drawable_height == 0);
  }
}

static void test_apple_proceed() {
  // Retina scale 2: drawable is logical * scale.
  const c92::Decision retina = c92::decide_cocoa_rhi(
      true, good_probe(), good_params());
  CHECK(retina.proceed());
  CHECK(retina.route == c92::Route::CreateMetalSurface);
  CHECK(retina.refusal_name.empty());
  CHECK(retina.probe.ok);
  CHECK(retina.probe.has_khr_surface);
  CHECK(retina.probe.has_ext_metal_surface);
  CHECK(retina.probe.has_khr_swapchain);
  CHECK(retina.create.ok);
  CHECK(retina.drawable_width == 2560);
  CHECK(retina.drawable_height == 1440);
  CHECK(contains(retina.message, "vkCreateMetalSurfaceEXT"));
  CHECK(contains(retina.message, "NOT_VERIFIED"));
  // Fields the APPLE code copies into
  // VkMetalSurfaceCreateInfoEXT.
  CHECK(retina.create.s_type ==
        m91::kMetalSurfaceCreateInfoSType);
  CHECK(retina.create.flags == 0);

  // Scale 1: drawable equals logical size.
  const c92::Decision plain = c92::decide_cocoa_rhi(
      true, good_probe(),
      c92::make_create_params(&g_fake_layer, 800, 600, 1.0));
  CHECK(plain.proceed());
  CHECK(plain.drawable_width == 800);
  CHECK(plain.drawable_height == 600);

  // Fractional scale rounds to nearest drawable pixel.
  const c92::Decision fractional = c92::decide_cocoa_rhi(
      true, good_probe(),
      c92::make_create_params(&g_fake_layer, 1023, 767, 1.5));
  CHECK(fractional.proceed());
  CHECK(fractional.drawable_width == 1535);
  CHECK(fractional.drawable_height == 1151);

  // Extra enabled extensions do not disturb the probe.
  const c92::Decision extra = c92::decide_cocoa_rhi(
      true,
      c92::make_probe(
          {m91::kKhrSurfaceExtension,
           "VK_KHR_portability_enumeration",
           m91::kExtMetalSurfaceExtension,
           "VK_EXT_debug_utils"},
          {"VK_KHR_portability_subset",
           m91::kKhrSwapchainExtension}),
      good_params());
  CHECK(extra.proceed());
  CHECK(extra.drawable_width == 2560);
}

static void test_plumbing() {
  const m91::ExtensionProbe probe = c92::make_probe(
      {"VK_KHR_surface"}, {"VK_KHR_swapchain"});
  CHECK(probe.instance_extensions.size() == 1);
  CHECK(probe.instance_extensions[0] == "VK_KHR_surface");
  CHECK(probe.device_extensions.size() == 1);
  CHECK(probe.device_extensions[0] == "VK_KHR_swapchain");

  const m91::CreateParams params =
      c92::make_create_params(&g_fake_layer, 640, 480, 1.25);
  CHECK(params.metal_layer == &g_fake_layer);
  CHECK(params.logical_width == 640);
  CHECK(params.logical_height == 480);
  CHECK(params.contents_scale == 1.25);
  // Drawable is derived, never caller-supplied here.
  CHECK(params.drawable_width == 0);
  CHECK(params.drawable_height == 0);
}

int main() {
  test_caliber_and_names();
  test_non_apple_refusal();
  test_apple_extension_refusals();
  test_apple_parameter_refusals();
  test_apple_proceed();
  test_plumbing();
  if (g_failures != 0) {
    std::printf(
        "COCOA_RHI92_FAIL failures=%d checks=%d "
        "mac_run=NOT_VERIFIED real_gpu=NOT_VERIFIED\n",
        g_failures, g_checks);
    return 1;
  }
  std::printf(
      "COCOA_RHI92_OK checks=%d mac_run=NOT_VERIFIED "
      "real_gpu=NOT_VERIFIED carrier=0/4 template=0/7 "
      "READY=NONE formal=0\n",
      g_checks);
  return 0;
}
