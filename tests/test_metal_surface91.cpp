// Ninety-first cut B group: VK_EXT_metal_surface
// wiring data layer (metal_surface91.h). Single TU,
// header-only. Constants cross-checked against the
// system Vulkan headers when present. No surface is
// created; Mac / real GPU NOT_VERIFIED.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/render/metal_surface91.h"

#if defined(__has_include)
#if __has_include(<vulkan/vulkan_core.h>)
#define VK_USE_PLATFORM_METAL_EXT 1
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_metal.h>
#define WF91_HAVE_VULKAN_HEADERS 1
#endif
#endif

namespace m = wf::render::metal91;

static int g_checks = 0;
static int g_failures = 0;
#define CHECK(cond)                                       \
  do {                                                    \
    ++g_checks;                                           \
    if (!(cond)) {                                        \
      ++g_failures;                                       \
      std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, \
                  #cond);                                 \
    }                                                     \
  } while (0)

#ifdef WF91_HAVE_VULKAN_HEADERS
static_assert(m::kMetalSurfaceCreateInfoSType ==
              VK_STRUCTURE_TYPE_METAL_SURFACE_CREATE_INFO_EXT);
static_assert(m::kFormatUndefined == VK_FORMAT_UNDEFINED);
static_assert(m::kFormatR8G8B8A8Unorm ==
              VK_FORMAT_R8G8B8A8_UNORM);
static_assert(m::kFormatR8G8B8A8Srgb ==
              VK_FORMAT_R8G8B8A8_SRGB);
static_assert(m::kFormatB8G8R8A8Unorm ==
              VK_FORMAT_B8G8R8A8_UNORM);
static_assert(m::kFormatB8G8R8A8Srgb ==
              VK_FORMAT_B8G8R8A8_SRGB);
static_assert(m::kColorSpaceSrgbNonlinear ==
              VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
static_assert(m::kPresentModeImmediate ==
              VK_PRESENT_MODE_IMMEDIATE_KHR);
static_assert(m::kPresentModeMailbox ==
              VK_PRESENT_MODE_MAILBOX_KHR);
static_assert(m::kPresentModeFifo == VK_PRESENT_MODE_FIFO_KHR);
static_assert(m::kPresentModeFifoRelaxed ==
              VK_PRESENT_MODE_FIFO_RELAXED_KHR);
static_assert(m::kTransformIdentityBit ==
              VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR);
static_assert(m::kCompositeAlphaOpaqueBit ==
              VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR);
static_assert(m::kImageUsageColorAttachmentBit ==
              VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
static_assert(std::string(m::kKhrSurfaceExtension) ==
              VK_KHR_SURFACE_EXTENSION_NAME);
static_assert(std::string(m::kExtMetalSurfaceExtension) ==
              VK_EXT_METAL_SURFACE_EXTENSION_NAME);
static_assert(std::string(m::kKhrSwapchainExtension) ==
              VK_KHR_SWAPCHAIN_EXTENSION_NAME);
static_assert(m::kExtMetalSurfaceSpecVersion ==
              VK_EXT_METAL_SURFACE_SPEC_VERSION);
#endif

static m::SurfaceCaps good_caps() {
  m::SurfaceCaps caps;
  caps.min_image_count = 2;
  caps.max_image_count = 3;
  caps.min_extent_width = 1;
  caps.min_extent_height = 1;
  caps.max_extent_width = 8192;
  caps.max_extent_height = 8192;
  caps.supported_transforms = m::kTransformIdentityBit;
  caps.supported_composite_alpha = m::kCompositeAlphaOpaqueBit;
  caps.supported_usage_flags =
      m::kImageUsageColorAttachmentBit | 0x2;  // + transfer dst
  return caps;
}

int main() {
  // Caliber fields stay false.
  CHECK(!m::kMetalSurfaceCreatedOnMac);
  CHECK(!m::kRealMacRunVerified);
  CHECK(!m::kRealGpuVerified);

  // ---- Extension probe matrix ----
  const std::vector<std::string> inst_all = {
      "VK_KHR_surface", "VK_EXT_metal_surface",
      "VK_KHR_get_physical_device_properties2"};
  const std::vector<std::string> dev_all = {
      "VK_KHR_swapchain"};
  {
    auto r = m::evaluate_extension_probe({inst_all, dev_all});
    CHECK(r.ok);
    CHECK(r.has_khr_surface && r.has_ext_metal_surface &&
          r.has_khr_swapchain);
    CHECK(r.refusal == m::Refusal::None);
  }
  // Each absence refuses by name.
  struct ProbeCase {
    std::vector<std::string> inst;
    std::vector<std::string> dev;
    m::Refusal want;
  };
  const ProbeCase probe_cases[] = {
      {{}, dev_all, m::Refusal::MissingKhrSurface},
      {{"VK_EXT_metal_surface"}, dev_all,
       m::Refusal::MissingKhrSurface},
      {{"VK_KHR_surface"}, dev_all,
       m::Refusal::MissingExtMetalSurface},
      {{"VK_KHR_surface", "VK_KHR_xcb_surface"}, dev_all,
       m::Refusal::MissingExtMetalSurface},
      {inst_all, {}, m::Refusal::MissingKhrSwapchain},
      {inst_all, {"VK_KHR_maintenance1"},
       m::Refusal::MissingKhrSwapchain},
      // Swapchain in the instance list does not count.
      {{"VK_KHR_surface", "VK_EXT_metal_surface",
        "VK_KHR_swapchain"},
       {}, m::Refusal::MissingKhrSwapchain},
      // Metal surface in the device list does not count.
      {{"VK_KHR_surface"},
       {"VK_EXT_metal_surface", "VK_KHR_swapchain"},
       m::Refusal::MissingExtMetalSurface},
      {{""}, dev_all, m::Refusal::EmptyExtensionName},
      {inst_all, {""}, m::Refusal::EmptyExtensionName},
      // Case sensitivity: no fuzzy matching.
      {{"vk_khr_surface", "VK_EXT_metal_surface"}, dev_all,
       m::Refusal::MissingKhrSurface},
      {{"VK_KHR_surface", "VK_EXT_metal_surface "}, dev_all,
       m::Refusal::MissingExtMetalSurface},
  };
  for (const ProbeCase& c : probe_cases) {
    auto r = m::evaluate_extension_probe({c.inst, c.dev});
    CHECK(!r.ok);
    CHECK(r.refusal == c.want);
    CHECK(r.message.rfind(m::refusal_name(c.want), 0) == 0);
  }
  CHECK(m::required_instance_extensions().size() == 2);
  CHECK(m::required_device_extensions().size() == 1);
  CHECK(m::required_instance_extensions()[0] ==
        "VK_KHR_surface");
  CHECK(m::required_instance_extensions()[1] ==
        "VK_EXT_metal_surface");
  CHECK(m::required_device_extensions()[0] ==
        "VK_KHR_swapchain");

  // ---- Create-parameter validation ----
  int fake_layer = 0;
  m::CreateParams good;
  good.metal_layer = &fake_layer;
  good.logical_width = 960;
  good.logical_height = 540;
  good.contents_scale = 2.0;
  {
    auto v = m::validate_create_params(good);
    CHECK(v.ok);
    CHECK(v.drawable_width == 1920);
    CHECK(v.drawable_height == 1080);
    CHECK(v.s_type == 1000217000);
    CHECK(v.flags == 0);
  }
  {
    m::CreateParams p = good;
    p.metal_layer = nullptr;
    auto v = m::validate_create_params(p);
    CHECK(!v.ok && v.refusal == m::Refusal::NullMetalLayer);
  }
  {
    m::CreateParams p = good;
    p.logical_width = 0;
    CHECK(m::validate_create_params(p).refusal ==
          m::Refusal::ZeroLogicalWidth);
    p = good;
    p.logical_height = 0;
    CHECK(m::validate_create_params(p).refusal ==
          m::Refusal::ZeroLogicalHeight);
  }
  for (double scale :
       {0.0, -1.0, -0.5, 4.0001, 8.0,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()}) {
    m::CreateParams p = good;
    p.contents_scale = scale;
    auto v = m::validate_create_params(p);
    CHECK(!v.ok);
    CHECK(v.refusal == m::Refusal::InvalidContentsScale);
  }
  for (double scale : {0.5, 1.0, 1.5, 2.0, 3.0, 4.0}) {
    m::CreateParams p = good;
    p.contents_scale = scale;
    auto v = m::validate_create_params(p);
    CHECK(v.ok);
    CHECK(v.drawable_width ==
          static_cast<std::uint32_t>(std::llround(960 * scale)));
  }
  // Supplied drawable size: exact and +-1 pass, off by
  // more refuses by name.
  for (std::uint32_t dw : {1919u, 1920u, 1921u}) {
    m::CreateParams p = good;
    p.drawable_width = dw;
    p.drawable_height = 1080;
    CHECK(m::validate_create_params(p).ok);
  }
  for (std::uint32_t dw : {960u, 1918u, 1922u, 3840u}) {
    m::CreateParams p = good;
    p.drawable_width = dw;
    p.drawable_height = 1080;
    auto v = m::validate_create_params(p);
    CHECK(!v.ok);
    CHECK(v.refusal == m::Refusal::DrawableSizeMismatch);
  }
  {
    m::CreateParams p = good;
    p.drawable_width = 1920;
    p.drawable_height = 540;  // points, not pixels
    CHECK(m::validate_create_params(p).refusal ==
          m::Refusal::DrawableSizeMismatch);
  }
  {
    m::CreateParams p = good;
    p.logical_width = 0xFFFFFFFFu;
    p.contents_scale = 2.0;
    CHECK(m::validate_create_params(p).refusal ==
          m::Refusal::DrawableSizeOverflow);
  }

  // ---- Swapchain format choice ----
  const std::vector<std::int32_t> modes_fifo = {
      m::kPresentModeFifo};
  m::SwapchainPrefs prefs;
  prefs.desired_width = 1920;
  prefs.desired_height = 1080;
  auto choose = [&](std::vector<m::SurfaceFormat> formats,
                    std::vector<std::int32_t> modes,
                    m::SurfaceCaps caps,
                    m::SwapchainPrefs pr) {
    return m::choose_swapchain(formats, modes, caps, pr);
  };
  {
    // BGRA8Unorm preferred over everything else.
    auto c = choose(
        {{m::kFormatR8G8B8A8Srgb, 0},
         {m::kFormatB8G8R8A8Srgb, 0},
         {m::kFormatB8G8R8A8Unorm, 0}},
        modes_fifo, good_caps(), prefs);
    CHECK(c.ok);
    CHECK(c.surface_format.format == m::kFormatB8G8R8A8Unorm);
    CHECK(c.surface_format.color_space ==
          m::kColorSpaceSrgbNonlinear);
    CHECK(c.present_mode == m::kPresentModeFifo);
    CHECK(c.extent_width == 1920 && c.extent_height == 1080);
    CHECK(!c.extent_clamped && !c.extent_from_current);
    CHECK(c.image_count == 3);  // min 2 + 1
    CHECK(!c.image_count_clamped);
    CHECK(c.image_usage == m::kImageUsageColorAttachmentBit);
    CHECK(c.pre_transform == m::kTransformIdentityBit);
    CHECK(c.composite_alpha == m::kCompositeAlphaOpaqueBit);
  }
  // Preference fallthrough order.
  {
    auto c = choose({{m::kFormatR8G8B8A8Unorm, 0},
                     {m::kFormatB8G8R8A8Srgb, 0}},
                    modes_fifo, good_caps(), prefs);
    CHECK(c.ok &&
          c.surface_format.format == m::kFormatB8G8R8A8Srgb);
    c = choose({{m::kFormatR8G8B8A8Srgb, 0},
                {m::kFormatR8G8B8A8Unorm, 0}},
               modes_fifo, good_caps(), prefs);
    CHECK(c.ok &&
          c.surface_format.format == m::kFormatR8G8B8A8Unorm);
    c = choose({{m::kFormatR8G8B8A8Srgb, 0}}, modes_fifo,
               good_caps(), prefs);
    CHECK(c.ok &&
          c.surface_format.format == m::kFormatR8G8B8A8Srgb);
  }
  {
    // Single UNDEFINED entry: any format, pick preferred.
    auto c = choose({{m::kFormatUndefined, 0}}, modes_fifo,
                    good_caps(), prefs);
    CHECK(c.ok &&
          c.surface_format.format == m::kFormatB8G8R8A8Unorm);
  }
  {
    auto c = choose({}, modes_fifo, good_caps(), prefs);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::EmptySurfaceFormatList);
    CHECK(c.extent_width == 0 && c.image_count == 0);
  }
  // Illegal pairings refuse by name: right format with
  // a non-sRGB-nonlinear colorspace, depth format, etc.
  for (m::SurfaceFormat bad :
       std::vector<m::SurfaceFormat>{
           {m::kFormatB8G8R8A8Unorm, 1000104002},
           {m::kFormatB8G8R8A8Srgb, 1000104008},
           {126, 0},   // D32_SFLOAT-ish, not presentable here
       }) {
    auto c = choose({bad}, modes_fifo, good_caps(), prefs);
    CHECK(!c.ok);
    CHECK(c.refusal ==
          m::Refusal::InvalidFormatColorSpacePair);
  }
  CHECK(m::format_pair_supported(
      {m::kFormatB8G8R8A8Unorm, 0}));
  CHECK(!m::format_pair_supported(
      {m::kFormatB8G8R8A8Unorm, 1}));
  CHECK(!m::format_pair_supported({m::kFormatUndefined, 0}));

  // ---- Present modes: FIFO required ----
  {
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    {m::kPresentModeMailbox,
                     m::kPresentModeImmediate},
                    good_caps(), prefs);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::MissingFifoPresentMode);
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, {},
               good_caps(), prefs);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::MissingFifoPresentMode);
  }
  {
    m::SwapchainPrefs pr = prefs;
    pr.prefer_mailbox = true;
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    {m::kPresentModeFifo,
                     m::kPresentModeMailbox},
                    good_caps(), pr);
    CHECK(c.ok && c.present_mode == m::kPresentModeMailbox);
    // Mailbox wanted but not reported: FIFO, no refusal.
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               good_caps(), pr);
    CHECK(c.ok && c.present_mode == m::kPresentModeFifo);
    // Mailbox reported but not wanted: FIFO.
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
               {m::kPresentModeFifo, m::kPresentModeMailbox},
               good_caps(), prefs);
    CHECK(c.ok && c.present_mode == m::kPresentModeFifo);
  }

  // ---- Extent clamp / currentExtent ----
  {
    m::SurfaceCaps caps = good_caps();
    caps.max_extent_width = 1280;
    caps.max_extent_height = 720;
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    modes_fifo, caps, prefs);
    CHECK(c.ok && c.extent_width == 1280 &&
          c.extent_height == 720 && c.extent_clamped);
    caps.min_extent_width = 2560;
    caps.max_extent_width = 4096;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(c.ok && c.extent_width == 2560 && c.extent_clamped);
  }
  {
    m::SurfaceCaps caps = good_caps();
    caps.current_extent_width = 2560;
    caps.current_extent_height = 1440;
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    modes_fifo, caps, prefs);
    CHECK(c.ok && c.extent_from_current);
    CHECK(c.extent_width == 2560 && c.extent_height == 1440);
    CHECK(c.extent_clamped);  // differs from desired
    caps.current_extent_width = 0;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok && c.refusal == m::Refusal::InvalidExtentCaps);
  }
  {
    m::SwapchainPrefs pr = prefs;
    pr.desired_width = 0;
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    modes_fifo, good_caps(), pr);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::ZeroDesiredExtent);
    m::SurfaceCaps caps = good_caps();
    caps.max_extent_width = 0;  // below min
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok && c.refusal == m::Refusal::InvalidExtentCaps);
    caps = good_caps();
    caps.min_extent_height = 0;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok && c.refusal == m::Refusal::InvalidExtentCaps);
  }

  // ---- Image count clamp ----
  {
    m::SwapchainPrefs pr = prefs;
    pr.desired_image_count = 8;
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    modes_fifo, good_caps(), pr);
    CHECK(c.ok && c.image_count == 3 &&
          c.image_count_clamped);
    pr.desired_image_count = 1;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               good_caps(), pr);
    CHECK(c.ok && c.image_count == 2 &&
          c.image_count_clamped);
    pr.desired_image_count = 2;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               good_caps(), pr);
    CHECK(c.ok && c.image_count == 2 &&
          !c.image_count_clamped);
    // maxImageCount == 0: no upper limit.
    m::SurfaceCaps caps = good_caps();
    caps.max_image_count = 0;
    pr.desired_image_count = 8;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, pr);
    CHECK(c.ok && c.image_count == 8 &&
          !c.image_count_clamped);
    // Default desired = min + 1 even when unlimited.
    pr.desired_image_count = 0;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, pr);
    CHECK(c.ok && c.image_count == 3);
    caps = good_caps();
    caps.min_image_count = 0;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::InvalidImageCountCaps);
    caps = good_caps();
    caps.min_image_count = 4;
    caps.max_image_count = 3;
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok &&
          c.refusal == m::Refusal::InvalidImageCountCaps);
  }

  // ---- Usage / transform / alpha gates ----
  {
    m::SurfaceCaps caps = good_caps();
    caps.supported_usage_flags = 0x2;  // transfer dst only
    auto c = choose({{m::kFormatB8G8R8A8Unorm, 0}},
                    modes_fifo, caps, prefs);
    CHECK(!c.ok && c.refusal ==
                       m::Refusal::
                           MissingColorAttachmentUsage);
    caps = good_caps();
    caps.supported_transforms = 0x2;  // rotate 90 only
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok && c.refusal ==
                       m::Refusal::
                           UnsupportedSurfaceTransform);
    caps = good_caps();
    caps.supported_composite_alpha = 0x2;  // pre-multiplied
    c = choose({{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
               caps, prefs);
    CHECK(!c.ok && c.refusal ==
                       m::Refusal::
                           UnsupportedCompositeAlpha);
  }

  // ---- Whole plan ----
  {
    m::SwapchainPrefs pr;  // extent derived from drawable
    auto plan = m::plan_metal_surface(
        {inst_all, dev_all}, good,
        {{m::kFormatB8G8R8A8Unorm, 0}},
        {m::kPresentModeFifo, m::kPresentModeMailbox},
        good_caps(), pr);
    CHECK(plan.ok);
    CHECK(plan.swapchain.extent_width == 1920);
    CHECK(plan.swapchain.extent_height == 1080);
    CHECK(plan.message.find("NOT_VERIFIED") !=
          std::string::npos);
  }
  {
    // Probe refusal short-circuits, named.
    auto plan = m::plan_metal_surface(
        {{"VK_KHR_surface"}, dev_all}, good,
        {{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
        good_caps(), prefs);
    CHECK(!plan.ok);
    CHECK(plan.refusal == m::Refusal::MissingExtMetalSurface);
  }
  {
    m::CreateParams p = good;
    p.metal_layer = nullptr;
    auto plan = m::plan_metal_surface(
        {inst_all, dev_all}, p,
        {{m::kFormatB8G8R8A8Unorm, 0}}, modes_fifo,
        good_caps(), prefs);
    CHECK(!plan.ok &&
          plan.refusal == m::Refusal::NullMetalLayer);
  }
  {
    auto plan = m::plan_metal_surface(
        {inst_all, dev_all}, good,
        {{m::kFormatB8G8R8A8Unorm, 0}},
        {m::kPresentModeImmediate}, good_caps(), prefs);
    CHECK(!plan.ok &&
          plan.refusal == m::Refusal::MissingFifoPresentMode);
  }
  // Every refusal has a distinct non-empty name.
  {
    std::vector<std::string> names;
    for (int i = 0; i <= 19; ++i) {
      names.emplace_back(
          m::refusal_name(static_cast<m::Refusal>(i)));
      CHECK(!names.back().empty());
    }
    for (std::size_t i = 0; i < names.size(); ++i) {
      for (std::size_t j = i + 1; j < names.size(); ++j) {
        CHECK(names[i] != names[j]);
      }
    }
  }

  std::printf("metal_surface91: %d checks, %d failures\n",
              g_checks, g_failures);
  return g_failures == 0 ? 0 : 1;
}
