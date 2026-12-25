// Apple Metal compatibility data-layer tests (2026-12-25).
// MSL generation is text + structural validation only: no
// Metal compiler or Apple GPU exists on this VM, so nothing
// here claims MSL compiles or runs (NOT_VERIFIED).
#include "catch_amalgamated.hpp"

#include <set>
#include <string>
#include <vector>

#include "weftforge/render/metal_compat.h"

using namespace wf::render;

namespace {

bool has_code(const std::vector<CapsIssue>& issues,
              const char* code) {
  for (const CapsIssue& i : issues)
    if (i.code == code) return true;
  return false;
}

}  // namespace

TEST_CASE("pixel format mapping resolves and names gaps",
          "[metal]") {
  const FormatLookup rgba =
      lookup_pixel_format("RGBA8Srgb", RhiApi::Metal);
  REQUIRE(rgba.ok);
  REQUIRE(rgba.api_name == "MTLPixelFormatRGBA8Unorm_sRGB");
  REQUIRE(lookup_pixel_format("RGBA8Srgb", RhiApi::Vulkan)
              .api_name == "VK_FORMAT_R8G8B8A8_SRGB");
  REQUIRE(lookup_pixel_format("BGRA8Unorm", RhiApi::D3d12)
              .api_name == "DXGI_FORMAT_B8G8R8A8_UNORM");
  // BC does not exist on Apple silicon: named, not faked.
  const FormatLookup bc =
      lookup_pixel_format("BC7RgbaSrgb", RhiApi::Metal);
  REQUIRE(!bc.ok);
  REQUIRE(bc.issue == "FormatNotOnApi:BC7RgbaSrgb@Metal");
  // ASTC has no DXGI equivalent.
  REQUIRE(!lookup_pixel_format("ASTC6x6Srgb", RhiApi::D3d12)
               .ok);
  REQUIRE(lookup_pixel_format("ASTC6x6Srgb", RhiApi::Metal)
              .ok);
  REQUIRE(lookup_pixel_format("NoSuchFormat", RhiApi::Metal)
              .issue == "UnknownPixelFormat:NoSuchFormat");
  // No duplicate canonical names; every entry resolves on
  // at least one API.
  std::set<std::string> seen;
  for (const PixelFormatMapping& m : pixel_format_mappings()) {
    REQUIRE(seen.insert(m.canonical).second);
    REQUIRE((m.vulkan[0] || m.metal[0] || m.dxgi[0]));
    REQUIRE(m.bytes > 0);
  }
  REQUIRE(pixel_format_mappings().size() >= 18);
}

TEST_CASE("caps presets and requirement checks", "[metal]") {
  const DeviceCaps mac = caps_metal_macos_apple_silicon();
  REQUIRE(mac.supports_astc);
  REQUIRE(!mac.supports_bc);
  const DeviceCaps vk = caps_vulkan_desktop();
  REQUIRE(vk.supports_bc);
  REQUIRE(!vk.supports_astc);
  const DeviceCaps mvk = caps_moltenvk_on_apple_silicon();
  REQUIRE(mvk.api == RhiApi::Vulkan);
  REQUIRE(mvk.supports_astc);
  REQUIRE(!mvk.supports_bc);  // intersection, not union

  CapsRequirements req;
  req.need_astc = true;
  REQUIRE(check_caps(mac, req).empty());
  const auto vk_issues = check_caps(vk, req);
  REQUIRE(has_code(vk_issues, "AstcUnsupported"));
  REQUIRE(caps_hard_failure(vk_issues));

  CapsRequirements rt;
  rt.need_ray_tracing = true;
  const auto rt_issues = check_caps(mac, rt);
  REQUIRE(has_code(rt_issues, "ProbeRequired:RayTracing"));
  REQUIRE(!caps_hard_failure(rt_issues));  // probe, not fail

  CapsRequirements big;
  big.min_texture_2d = 32768;
  big.min_msaa_samples = 16;
  const auto big_issues = check_caps(mac, big);
  REQUIRE(has_code(big_issues, "TextureSizeTooSmall"));
  REQUIRE(has_code(big_issues, "MsaaTooLow"));
}

TEST_CASE("texture cook plan per platform", "[metal]") {
  REQUIRE(texture_cook_choice(PlatformFamily::Apple,
                              TextureRole::Albedo)
              .canonical_format == "ASTC6x6Srgb");
  REQUIRE(texture_cook_choice(PlatformFamily::Windows,
                              TextureRole::Normal)
              .canonical_format == "BC5RgUnorm");
  REQUIRE(texture_cook_choice(PlatformFamily::Android,
                              TextureRole::Albedo)
              .fallback_format == "ETC2RgbaSrgb");
  // Plans validate clean against matching caps/API...
  REQUIRE(validate_cook_plan(
              PlatformFamily::Apple, RhiApi::Metal,
              caps_metal_macos_apple_silicon())
              .empty());
  REQUIRE(validate_cook_plan(PlatformFamily::Windows,
                             RhiApi::D3d12,
                             caps_vulkan_desktop())
              .empty());
  REQUIRE(validate_cook_plan(PlatformFamily::Android,
                             RhiApi::Vulkan, caps_metal_ios())
              .empty());
  // ...and fail by name when crossed (BC plan on Metal).
  const auto crossed = validate_cook_plan(
      PlatformFamily::Windows, RhiApi::Metal,
      caps_metal_macos_apple_silicon());
  REQUIRE(!crossed.empty());
  REQUIRE(has_code(crossed, "CookFormatNotOnApi"));
}

TEST_CASE("MSL generation from example material", "[metal]") {
  const MaterialGraph material = build_example_material_graph();
  const MetalCodegenResult gen = generate_metal_shaders(material);
  REQUIRE(gen.ok);
  REQUIRE(gen.material_textures.size() == 1);
  REQUIRE(gen.material_textures[0] == "u_tex_albedo");
  REQUIRE(validate_msl_structure(gen).empty());
  REQUIRE(validate_metal_bindings(gen.bindings).empty());
  // Binding plan spot checks.
  bool shadow_tex = false, albedo_tex = false;
  for (const MetalBindingDecl& b : gen.bindings) {
    if (b.name == "u_shadow_map")
      shadow_tex = b.kind == MetalBindingKind::Texture &&
                   b.index == 0;
    if (b.name == "u_tex_albedo")
      albedo_tex = b.kind == MetalBindingKind::Texture &&
                   b.index == 1;
  }
  REQUIRE(shadow_tex);
  REQUIRE(albedo_tex);
  // Deterministic: same graph, byte-identical text.
  const MetalCodegenResult again =
      generate_metal_shaders(material);
  REQUIRE(again.vertex_msl == gen.vertex_msl);
  REQUIRE(again.fragment_msl == gen.fragment_msl);
  // GLSL twin exists for the same graph (dual-track source).
  REQUIRE(generate_fragment_shader(material).error ==
          ShaderIfaceError::Ok);
}

TEST_CASE("MSL skinning variant and option validation",
          "[metal]") {
  MetalShaderOptions opt;
  opt.skinning = true;
  opt.tangent = true;
  const MetalCodegenResult gen =
      generate_metal_shaders(build_example_material_graph(),
                             opt);
  REQUIRE(gen.ok);
  REQUIRE(gen.vertex_msl.find("u_bones [[buffer(1)]]") !=
          std::string::npos);
  REQUIRE(gen.vertex_msl.find("a_joints") !=
          std::string::npos);
  REQUIRE(validate_msl_structure(gen).empty());

  MetalShaderOptions bad;
  bad.skinning = true;
  bad.max_bones = 0;
  const MetalCodegenResult rejected = generate_metal_shaders(
      build_example_material_graph(), bad);
  REQUIRE(!rejected.ok);
  REQUIRE(rejected.detail == "InvalidBoneCount");

  MetalShaderOptions no_shadow;
  no_shadow.shadow = false;
  const MetalCodegenResult plain = generate_metal_shaders(
      build_example_material_graph(), no_shadow);
  REQUIRE(plain.ok);
  REQUIRE(plain.fragment_msl.find("u_shadow_map") ==
          std::string::npos);
  // Without shadow, material texture takes texture(0).
  bool albedo0 = false;
  for (const MetalBindingDecl& b : plain.bindings)
    if (b.name == "u_tex_albedo") albedo0 = b.index == 0;
  REQUIRE(albedo0);
}

TEST_CASE("metal binding conflicts are named", "[metal]") {
  std::vector<MetalBindingDecl> decls = {
      {"fragment", MetalBindingKind::Texture, 0, "a"},
      {"fragment", MetalBindingKind::Texture, 0, "b"},
      // Same index in the other stage is legal in Metal.
      {"vertex", MetalBindingKind::Buffer, 0, "u"},
      {"fragment", MetalBindingKind::Buffer, 0, "f"},
  };
  const auto issues = validate_metal_bindings(decls);
  REQUIRE(issues.size() == 1);
  REQUIRE(has_code(issues, "MetalBindingConflict"));

  std::vector<MetalBindingDecl> dup = {
      {"vertex", MetalBindingKind::Buffer, 0, "u"},
      {"vertex", MetalBindingKind::Buffer, 1, "u"},
  };
  REQUIRE(has_code(validate_metal_bindings(dup),
                   "MetalDuplicateBindingName"));
}
