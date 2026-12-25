#pragma once

// Shuttleforge Apple Metal compatibility data layer
// (2026-12-25, clean-room). Owner asked whether to support
// Apple's renderer (Metal). Answer: yes, dual track --
// short term MoltenVK (Vulkan-on-Metal translation layer
// running the existing Vulkan path), long term a native
// Metal backend under the RHI abstraction. This header is
// the part that can be made real on a Linux VM:
//
//   - MSL (Metal Shading Language) vertex+fragment code
//     generation from the same material graph / opaque
//     pass interface that feeds GLSL (shader_codegen.h),
//     with [[buffer(n)]] / [[texture(n)]] / [[sampler(n)]]
//     binding declarations, stage_in/stage_out structs,
//     and named binding-conflict validation mirroring the
//     Vulkan descriptor compatibility check.
//   - RHI backend capability structures (device caps
//     presets for Vulkan desktop / Metal macOS Apple
//     silicon / Metal iOS / MoltenVK intersection) plus a
//     requirements checker with named issues. Presets are
//     documented-typical values, NOT a substitute for a
//     runtime query on a real device.
//   - Pixel format mapping table Vulkan <-> Metal <-> DXGI
//     for the common subset, with named missing entries.
//   - Texture compression cook plan per platform family
//     (ASTC Apple / BC Windows / ETC2 Android) expressed
//     as asset-pipeline validation items.
//
// NOT_VERIFIED, explicitly: this VM has no Metal compiler
// and no Apple GPU. Generated MSL is text + structural
// validation only; it has never been compiled by the
// Metal toolchain, never run on a Mac/iPhone, and MoltenVK
// is not vendored or registered yet. Real GPU (any vendor)
// remains NOT_VERIFIED; carrier/template/READY unchanged.

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/shader_codegen.h"

namespace wf::render {

// ----------------------------------------------------------------
// Pixel format mapping (Vulkan <-> Metal <-> DXGI)
// ----------------------------------------------------------------

enum class CompressionFamily { None, Bc, Astc, Etc2 };

inline const char* compression_family_name(CompressionFamily f) {
  switch (f) {
    case CompressionFamily::None: return "none";
    case CompressionFamily::Bc: return "BC";
    case CompressionFamily::Astc: return "ASTC";
    case CompressionFamily::Etc2: return "ETC2";
  }
  return "unknown";
}

struct PixelFormatMapping {
  const char* canonical;   // engine-side name
  const char* vulkan;      // VK_FORMAT_* or "" if none
  const char* metal;       // MTLPixelFormat* or "" if none
  const char* dxgi;        // DXGI_FORMAT_* or "" if none
  CompressionFamily compression = CompressionFamily::None;
  // Bytes per pixel for uncompressed; bytes per block for
  // compressed (block dims in the canonical name).
  std::uint32_t bytes = 0;
  const char* note = "";
};

// Common subset only. Empty string = no direct equivalent
// on that API; lookup reports it by name instead of
// silently substituting a different format.
inline const std::vector<PixelFormatMapping>&
pixel_format_mappings() {
  static const std::vector<PixelFormatMapping> table = {
      {"R8Unorm", "VK_FORMAT_R8_UNORM", "MTLPixelFormatR8Unorm",
       "DXGI_FORMAT_R8_UNORM", CompressionFamily::None, 1, ""},
      {"RG8Unorm", "VK_FORMAT_R8G8_UNORM",
       "MTLPixelFormatRG8Unorm", "DXGI_FORMAT_R8G8_UNORM",
       CompressionFamily::None, 2, ""},
      {"RGBA8Unorm", "VK_FORMAT_R8G8B8A8_UNORM",
       "MTLPixelFormatRGBA8Unorm", "DXGI_FORMAT_R8G8B8A8_UNORM",
       CompressionFamily::None, 4, ""},
      {"RGBA8Srgb", "VK_FORMAT_R8G8B8A8_SRGB",
       "MTLPixelFormatRGBA8Unorm_sRGB",
       "DXGI_FORMAT_R8G8B8A8_UNORM_SRGB",
       CompressionFamily::None, 4, ""},
      {"BGRA8Unorm", "VK_FORMAT_B8G8R8A8_UNORM",
       "MTLPixelFormatBGRA8Unorm", "DXGI_FORMAT_B8G8R8A8_UNORM",
       CompressionFamily::None, 4,
       "typical swapchain format on Metal/D3D"},
      {"BGRA8Srgb", "VK_FORMAT_B8G8R8A8_SRGB",
       "MTLPixelFormatBGRA8Unorm_sRGB",
       "DXGI_FORMAT_B8G8R8A8_UNORM_SRGB",
       CompressionFamily::None, 4, ""},
      {"RGBA16Float", "VK_FORMAT_R16G16B16A16_SFLOAT",
       "MTLPixelFormatRGBA16Float",
       "DXGI_FORMAT_R16G16B16A16_FLOAT",
       CompressionFamily::None, 8, "HDR render target"},
      {"R32Float", "VK_FORMAT_R32_SFLOAT",
       "MTLPixelFormatR32Float", "DXGI_FORMAT_R32_FLOAT",
       CompressionFamily::None, 4, ""},
      {"Depth32Float", "VK_FORMAT_D32_SFLOAT",
       "MTLPixelFormatDepth32Float",
       "DXGI_FORMAT_D32_FLOAT", CompressionFamily::None, 4, ""},
      {"Depth24Stencil8", "VK_FORMAT_D24_UNORM_S8_UINT",
       "MTLPixelFormatDepth24Unorm_Stencil8",
       "DXGI_FORMAT_D24_UNORM_S8_UINT",
       CompressionFamily::None, 4,
       "Metal variant is macOS-only; iOS uses "
       "Depth32Float_Stencil8"},
      {"Depth32Stencil8", "VK_FORMAT_D32_SFLOAT_S8_UINT",
       "MTLPixelFormatDepth32Float_Stencil8",
       "DXGI_FORMAT_D32_FLOAT_S8X24_UINT",
       CompressionFamily::None, 8,
       "portable depth+stencil choice across Apple OSes"},
      {"BC1RgbSrgb", "VK_FORMAT_BC1_RGB_SRGB_BLOCK", "",
       "DXGI_FORMAT_BC1_UNORM_SRGB", CompressionFamily::Bc, 8,
       "no BC on Apple silicon GPUs; cook ASTC instead"},
      {"BC3RgbaSrgb", "VK_FORMAT_BC3_SRGB_BLOCK", "",
       "DXGI_FORMAT_BC3_UNORM_SRGB", CompressionFamily::Bc, 16,
       "no BC on Apple silicon GPUs; cook ASTC instead"},
      {"BC5RgUnorm", "VK_FORMAT_BC5_UNORM_BLOCK", "",
       "DXGI_FORMAT_BC5_UNORM", CompressionFamily::Bc, 16,
       "normal maps on Windows; ASTC on Apple"},
      {"BC7RgbaSrgb", "VK_FORMAT_BC7_SRGB_BLOCK", "",
       "DXGI_FORMAT_BC7_UNORM_SRGB", CompressionFamily::Bc, 16,
       "no BC on Apple silicon GPUs; cook ASTC instead"},
      {"ASTC4x4Srgb", "VK_FORMAT_ASTC_4x4_SRGB_BLOCK",
       "MTLPixelFormatASTC_4x4_sRGB", "",
       CompressionFamily::Astc, 16,
       "Apple primary compressed format; no DXGI equivalent"},
      {"ASTC6x6Srgb", "VK_FORMAT_ASTC_6x6_SRGB_BLOCK",
       "MTLPixelFormatASTC_6x6_sRGB", "",
       CompressionFamily::Astc, 16, ""},
      {"ASTC8x8Srgb", "VK_FORMAT_ASTC_8x8_SRGB_BLOCK",
       "MTLPixelFormatASTC_8x8_sRGB", "",
       CompressionFamily::Astc, 16, ""},
      {"ETC2RgbSrgb", "VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK", "",
       "", CompressionFamily::Etc2, 8,
       "Android baseline; not on Apple silicon / DXGI"},
      {"ETC2RgbaSrgb", "VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK",
       "", "", CompressionFamily::Etc2, 16, ""},
  };
  return table;
}

enum class RhiApi { Vulkan, Metal, D3d12 };

inline const char* rhi_api_name(RhiApi api) {
  switch (api) {
    case RhiApi::Vulkan: return "Vulkan";
    case RhiApi::Metal: return "Metal";
    case RhiApi::D3d12: return "D3D12";
  }
  return "unknown";
}

struct FormatLookup {
  bool ok = false;
  std::string issue;  // named, e.g. FormatNotOnApi:BC7RgbaSrgb@Metal
  const PixelFormatMapping* mapping = nullptr;
  std::string api_name;  // resolved name on the requested API
};

inline FormatLookup lookup_pixel_format(const std::string& canonical,
                                        RhiApi api) {
  FormatLookup out;
  for (const PixelFormatMapping& m : pixel_format_mappings()) {
    if (canonical != m.canonical) continue;
    out.mapping = &m;
    const char* name = api == RhiApi::Vulkan  ? m.vulkan
                       : api == RhiApi::Metal ? m.metal
                                              : m.dxgi;
    if (name[0] == '\0') {
      out.issue = "FormatNotOnApi:" + canonical + "@" +
                  rhi_api_name(api);
      return out;
    }
    out.ok = true;
    out.api_name = name;
    return out;
  }
  out.issue = "UnknownPixelFormat:" + canonical;
  return out;
}

// ----------------------------------------------------------------
// Device capability presets + requirement checks
// ----------------------------------------------------------------

enum class FeatureSupport { No, Yes, QueryAtRuntime };

struct DeviceCaps {
  std::string profile;  // preset label, not a device claim
  RhiApi api = RhiApi::Vulkan;
  std::uint32_t max_texture_2d = 0;
  std::uint32_t max_msaa_samples = 1;
  bool supports_bc = false;
  bool supports_astc = false;
  bool supports_etc2 = false;
  // Metal feature families (Vulkan equivalents noted in the
  // design doc). QueryAtRuntime = depends on OS/GPU family,
  // must be probed on the real device before use.
  FeatureSupport argument_buffers = FeatureSupport::No;
  FeatureSupport indirect_command_buffers =
      FeatureSupport::No;
  FeatureSupport mesh_shaders = FeatureSupport::No;
  FeatureSupport ray_tracing = FeatureSupport::No;
  std::string note;
};

// Documented-typical presets for planning and cook targets.
// They are NOT measurements: a real backend must query the
// device (MTLDevice feature families / Vulkan physical
// device properties) and override every field.
inline DeviceCaps caps_vulkan_desktop() {
  DeviceCaps c;
  c.profile = "vulkan-desktop-typical";
  c.api = RhiApi::Vulkan;
  c.max_texture_2d = 16384;
  c.max_msaa_samples = 8;
  c.supports_bc = true;
  c.supports_astc = false;  // desktop GPUs: usually no ASTC
  c.supports_etc2 = false;
  c.argument_buffers = FeatureSupport::Yes;  // descriptor sets
  c.indirect_command_buffers = FeatureSupport::Yes;
  c.mesh_shaders = FeatureSupport::QueryAtRuntime;
  c.ray_tracing = FeatureSupport::QueryAtRuntime;
  c.note = "planning preset; query VkPhysicalDeviceProperties";
  return c;
}

inline DeviceCaps caps_metal_macos_apple_silicon() {
  DeviceCaps c;
  c.profile = "metal-macos-apple-silicon-typical";
  c.api = RhiApi::Metal;
  c.max_texture_2d = 16384;
  c.max_msaa_samples = 4;
  c.supports_bc = false;  // Apple silicon GPUs have no BC
  c.supports_astc = true;
  c.supports_etc2 = false;
  c.argument_buffers = FeatureSupport::Yes;  // tier 2 on AS
  c.indirect_command_buffers = FeatureSupport::Yes;
  c.mesh_shaders = FeatureSupport::QueryAtRuntime;
  c.ray_tracing = FeatureSupport::QueryAtRuntime;
  c.note = "mesh shaders / RT depend on GPU family + macOS "
           "version; probe MTLDevice at runtime";
  return c;
}

inline DeviceCaps caps_metal_ios() {
  DeviceCaps c;
  c.profile = "metal-ios-typical";
  c.api = RhiApi::Metal;
  c.max_texture_2d = 16384;
  c.max_msaa_samples = 4;
  c.supports_bc = false;
  c.supports_astc = true;
  c.supports_etc2 = true;  // iOS GPUs expose ETC2 as well
  c.argument_buffers = FeatureSupport::QueryAtRuntime;
  c.indirect_command_buffers = FeatureSupport::QueryAtRuntime;
  c.mesh_shaders = FeatureSupport::QueryAtRuntime;
  c.ray_tracing = FeatureSupport::QueryAtRuntime;
  c.note = "older iOS GPUs cap texture size lower; probe "
           "MTLDevice feature family at runtime";
  return c;
}

// MoltenVK exposes Vulkan on top of Metal: capability is
// the intersection -- Vulkan API surface, Metal hardware
// limits (no BC, ASTC yes, Metal texture/MSAA caps).
inline DeviceCaps caps_moltenvk_on_apple_silicon() {
  DeviceCaps c = caps_metal_macos_apple_silicon();
  c.profile = "moltenvk-on-apple-silicon-intersection";
  c.api = RhiApi::Vulkan;
  c.note = "Vulkan surface over Metal: BC still absent, "
           "ASTC present, some Vulkan features emulated or "
           "missing; verify per MoltenVK release notes";
  return c;
}

struct CapsRequirements {
  std::uint32_t min_texture_2d = 4096;
  std::uint32_t min_msaa_samples = 1;
  bool need_bc = false;
  bool need_astc = false;
  bool need_etc2 = false;
  bool need_mesh_shaders = false;
  bool need_ray_tracing = false;
};

struct CapsIssue {
  std::string code;  // stable machine name
  std::string detail;
};

// Named-issue check. QueryAtRuntime features produce a
// warning-class issue (code prefix ProbeRequired:) rather
// than a hard failure, so planning can proceed while the
// runtime probe stays on the checklist.
inline std::vector<CapsIssue> check_caps(
    const DeviceCaps& caps, const CapsRequirements& req) {
  std::vector<CapsIssue> issues;
  if (caps.max_texture_2d < req.min_texture_2d)
    issues.push_back({"TextureSizeTooSmall",
                      std::to_string(caps.max_texture_2d) +
                          " < " +
                          std::to_string(req.min_texture_2d)});
  if (caps.max_msaa_samples < req.min_msaa_samples)
    issues.push_back({"MsaaTooLow",
                      std::to_string(caps.max_msaa_samples) +
                          " < " +
                          std::to_string(req.min_msaa_samples)});
  if (req.need_bc && !caps.supports_bc)
    issues.push_back({"BcUnsupported", caps.profile});
  if (req.need_astc && !caps.supports_astc)
    issues.push_back({"AstcUnsupported", caps.profile});
  if (req.need_etc2 && !caps.supports_etc2)
    issues.push_back({"Etc2Unsupported", caps.profile});
  auto feature = [&](bool need, FeatureSupport s,
                     const char* name) {
    if (!need) return;
    if (s == FeatureSupport::No)
      issues.push_back({std::string(name) + "Unsupported",
                        caps.profile});
    else if (s == FeatureSupport::QueryAtRuntime)
      issues.push_back({std::string("ProbeRequired:") + name,
                        caps.profile});
  };
  feature(req.need_mesh_shaders, caps.mesh_shaders,
          "MeshShaders");
  feature(req.need_ray_tracing, caps.ray_tracing,
          "RayTracing");
  return issues;
}

inline bool caps_hard_failure(const std::vector<CapsIssue>& issues) {
  for (const CapsIssue& i : issues)
    if (i.code.rfind("ProbeRequired:", 0) != 0) return true;
  return false;
}

// ----------------------------------------------------------------
// Texture compression cook plan
// ----------------------------------------------------------------

enum class PlatformFamily { Apple, Windows, Android, LinuxDesktop };

inline const char* platform_family_name(PlatformFamily p) {
  switch (p) {
    case PlatformFamily::Apple: return "apple";
    case PlatformFamily::Windows: return "windows";
    case PlatformFamily::Android: return "android";
    case PlatformFamily::LinuxDesktop: return "linux-desktop";
  }
  return "unknown";
}

enum class TextureRole { Albedo, Normal, MaskData, Hdr };

struct TextureCookChoice {
  std::string canonical_format;  // into pixel_format_mappings
  std::string fallback_format;   // if caps lack the primary
  std::string rationale;
};

// One source texture cooks to one format per platform
// family; the asset pipeline validates that every shipped
// platform has a cooked variant whose format resolves on
// that platform's API (lookup_pixel_format) and whose
// compression family the device caps support.
inline TextureCookChoice texture_cook_choice(
    PlatformFamily platform, TextureRole role) {
  switch (platform) {
    case PlatformFamily::Apple:
      if (role == TextureRole::Hdr)
        return {"RGBA16Float", "RGBA8Unorm",
                "HDR stays uncompressed half float"};
      if (role == TextureRole::Normal)
        return {"ASTC4x4Srgb", "RGBA8Unorm",
                "ASTC 4x4 for normal detail; sRGB tag is a "
                "placeholder until an ASTC-unorm entry is "
                "added with the cook tool"};
      return {"ASTC6x6Srgb", "ASTC4x4Srgb",
              "ASTC is the Apple-silicon native compressed "
              "format; BC does not exist there"};
    case PlatformFamily::Windows:
    case PlatformFamily::LinuxDesktop:
      if (role == TextureRole::Hdr)
        return {"RGBA16Float", "RGBA8Unorm",
                "HDR stays uncompressed half float"};
      if (role == TextureRole::Normal)
        return {"BC5RgUnorm", "RGBA8Unorm",
                "BC5 two-channel normals on desktop GPUs"};
      if (role == TextureRole::MaskData)
        return {"BC7RgbaSrgb", "RGBA8Unorm",
                "BC7 high quality; unorm variant pending "
                "cook tool table extension"};
      return {"BC7RgbaSrgb", "BC3RgbaSrgb",
              "BC7 primary, BC3 fallback for older GPUs"};
    case PlatformFamily::Android:
      if (role == TextureRole::Hdr)
        return {"RGBA16Float", "RGBA8Unorm",
                "HDR stays uncompressed half float"};
      return {"ASTC6x6Srgb", "ETC2RgbaSrgb",
              "ASTC where the GPU supports it, ETC2 is the "
              "GLES3/Vulkan-Android baseline fallback"};
  }
  return {"RGBA8Unorm", "RGBA8Unorm", "default"};
}

// Asset-pipeline validation items for a cooked texture set:
// returns named issues (empty = plan is consistent).
inline std::vector<CapsIssue> validate_cook_plan(
    PlatformFamily platform, RhiApi api, const DeviceCaps& caps) {
  std::vector<CapsIssue> issues;
  const TextureRole roles[] = {TextureRole::Albedo,
                               TextureRole::Normal,
                               TextureRole::MaskData,
                               TextureRole::Hdr};
  for (TextureRole role : roles) {
    const TextureCookChoice choice =
        texture_cook_choice(platform, role);
    for (const std::string& fmt :
         {choice.canonical_format, choice.fallback_format}) {
      const FormatLookup look = lookup_pixel_format(fmt, api);
      if (!look.ok) {
        issues.push_back({"CookFormatNotOnApi", look.issue});
        continue;
      }
      const CompressionFamily fam = look.mapping->compression;
      const bool supported =
          fam == CompressionFamily::None ||
          (fam == CompressionFamily::Bc && caps.supports_bc) ||
          (fam == CompressionFamily::Astc &&
           caps.supports_astc) ||
          (fam == CompressionFamily::Etc2 &&
           caps.supports_etc2);
      if (!supported)
        issues.push_back(
            {"CookCompressionUnsupported",
             fmt + "@" + platform_family_name(platform)});
    }
  }
  return issues;
}

// ----------------------------------------------------------------
// MSL code generation
// ----------------------------------------------------------------

enum class MetalBindingKind { Buffer, Texture, Sampler, Attribute };

inline const char* metal_binding_kind_name(MetalBindingKind k) {
  switch (k) {
    case MetalBindingKind::Buffer: return "buffer";
    case MetalBindingKind::Texture: return "texture";
    case MetalBindingKind::Sampler: return "sampler";
    case MetalBindingKind::Attribute: return "attribute";
  }
  return "unknown";
}

struct MetalBindingDecl {
  std::string stage;  // "vertex" | "fragment"
  MetalBindingKind kind = MetalBindingKind::Buffer;
  std::uint32_t index = 0;
  std::string name;
};

// Same spirit as validate_descriptor_compatibility for
// Vulkan: one (stage, kind, index) slot may carry exactly
// one resource; duplicate names are also named. Vertex and
// fragment have separate binding tables in Metal, so the
// same index in different stages is legal.
inline std::vector<CapsIssue> validate_metal_bindings(
    const std::vector<MetalBindingDecl>& decls) {
  std::vector<CapsIssue> issues;
  std::map<std::string, std::string> slot_owner;
  std::set<std::string> names;
  for (const MetalBindingDecl& d : decls) {
    const std::string slot =
        d.stage + "/" + metal_binding_kind_name(d.kind) +
        "/" + std::to_string(d.index);
    const auto it = slot_owner.find(slot);
    if (it != slot_owner.end() && it->second != d.name)
      issues.push_back({"MetalBindingConflict",
                        slot + ": " + it->second + " vs " +
                            d.name});
    else
      slot_owner[slot] = d.name;
    const std::string scoped = d.stage + "/" + d.name;
    if (names.count(scoped))
      issues.push_back({"MetalDuplicateBindingName", scoped});
    names.insert(scoped);
  }
  return issues;
}

struct MetalShaderOptions {
  bool normal = true;
  bool uv = true;
  bool tangent = false;
  bool skinning = false;
  std::uint32_t max_bones = 64;
  bool shadow = true;
};

struct MetalCodegenResult {
  bool ok = false;
  std::string detail;  // named error when !ok
  std::string vertex_msl;
  std::string fragment_msl;
  std::vector<MetalBindingDecl> bindings;
  std::vector<std::string> material_textures;  // u_tex_* names
};

namespace metal_detail {

inline bool is_ident(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '_';
}

// Whole-word replacement (vec3 -> float3 etc.).
inline std::string replace_word(std::string s,
                                const std::string& from,
                                const std::string& to) {
  std::string out;
  std::size_t pos = 0;
  while (pos < s.size()) {
    const std::size_t hit = s.find(from, pos);
    if (hit == std::string::npos) {
      out += s.substr(pos);
      break;
    }
    const bool left_ok =
        hit == 0 || !is_ident(s[hit - 1]);
    const std::size_t after = hit + from.size();
    const bool right_ok =
        after >= s.size() || !is_ident(s[after]);
    out += s.substr(pos, hit - pos);
    out += (left_ok && right_ok) ? to : from;
    pos = after;
  }
  return out;
}

// Transform the material graph's GLSL evaluation body into
// MSL: type names, texture() -> tex.sample(sampler, uv),
// drop `uniform sampler2D` declarations (they become
// function parameters), extend the eval signature with the
// texture + sampler parameters. Returns false with a named
// detail on anything it cannot translate -- never guesses.
inline bool glsl_material_to_msl(
    const std::string& glsl,
    const std::vector<std::string>& textures,
    std::string& out, std::string& detail) {
  std::string s;
  // Drop uniform sampler declaration lines.
  std::size_t pos = 0;
  while (pos < glsl.size()) {
    const std::size_t eol = glsl.find('\n', pos);
    const std::string line = glsl.substr(
        pos, eol == std::string::npos ? std::string::npos
                                      : eol - pos);
    if (line.find("uniform sampler2D") == std::string::npos) {
      s += line;
      if (eol != std::string::npos) s += '\n';
    }
    if (eol == std::string::npos) break;
    pos = eol + 1;
  }
  // texture(u_tex_x, EXPR) -> u_tex_x.sample(wf_sampler, EXPR)
  std::string t;
  pos = 0;
  while (pos < s.size()) {
    const std::size_t hit = s.find("texture(", pos);
    if (hit == std::string::npos) {
      t += s.substr(pos);
      break;
    }
    // Find the matching close paren and the top-level comma.
    int depth = 0;
    std::size_t comma = std::string::npos;
    std::size_t close = std::string::npos;
    for (std::size_t i = hit + 8; i < s.size(); ++i) {
      if (s[i] == '(') ++depth;
      else if (s[i] == ')') {
        if (depth == 0) { close = i; break; }
        --depth;
      } else if (s[i] == ',' && depth == 0 &&
                 comma == std::string::npos) {
        comma = i;
      }
    }
    if (close == std::string::npos ||
        comma == std::string::npos) {
      detail = "MslTranslateFailed:texture-call";
      return false;
    }
    const std::string tex =
        s.substr(hit + 8, comma - (hit + 8));
    const std::string expr =
        s.substr(comma + 1, close - comma - 1);
    t += s.substr(pos, hit - pos);
    t += tex + ".sample(wf_sampler," + expr + ")";
    pos = close + 1;
  }
  s = std::move(t);
  s = replace_word(s, "vec2", "float2");
  s = replace_word(s, "vec3", "float3");
  s = replace_word(s, "vec4", "float4");
  s = replace_word(s, "mat4", "float4x4");
  s = replace_word(s, "mat3", "float3x3");
  // Extend eval signature with texture/sampler parameters.
  const std::string sig =
      "WfPbr wf_material_eval(float2 uv, float3 normal, "
      "float3 tangent, float3 view_dir)";
  const std::size_t hit = s.find(sig);
  if (hit == std::string::npos) {
    detail = "MslTranslateFailed:eval-signature";
    return false;
  }
  std::string params;
  for (const std::string& tex : textures)
    params += ", texture2d<float> " + tex;
  params += ", sampler wf_sampler";
  s.replace(hit, sig.size(),
            sig.substr(0, sig.size() - 1) + params + ")");
  out = std::move(s);
  return true;
}

inline std::vector<std::string> material_texture_names(
    const std::string& glsl) {
  std::vector<std::string> names;
  const std::string needle = "uniform sampler2D ";
  std::size_t pos = 0;
  while (true) {
    const std::size_t hit = glsl.find(needle, pos);
    if (hit == std::string::npos) break;
    std::size_t i = hit + needle.size();
    std::string name;
    while (i < glsl.size() && is_ident(glsl[i]))
      name += glsl[i++];
    if (!name.empty()) names.push_back(name);
    pos = i;
  }
  return names;
}

}  // namespace metal_detail

// Generate MSL vertex+fragment for the opaque pass from a
// material graph -- the Metal twin of
// generate_vertex_shader + generate_fragment_shader.
// Binding plan (per-stage tables, Metal style):
//   vertex:   buffer(0) WfDrawUniforms,
//             buffer(1) bone palette (skinning only),
//             attribute(0..) position/normal/uv/tangent/
//             joints/weights
//   fragment: buffer(0) WfFrameUniforms,
//             texture(0) shadow map, sampler(0) shadow
//             comparison sampler,
//             texture(1..) material textures,
//             sampler(1) shared linear sampler
// Coordinate notes (also in generated comments): Metal NDC
// z is 0..1 like Vulkan (no OpenGL -1..1 remap); clip-space
// Y is up in both, but framebuffer/texture row 0 is the
// top in Metal while Vulkan UV origin conventions depend
// on the image -- the shadow UV flip below is explicit and
// must be re-verified on a real device (NOT_VERIFIED).
inline MetalCodegenResult generate_metal_shaders(
    const MaterialGraph& material,
    const MetalShaderOptions& opt = {}) {
  MetalCodegenResult r;
  if (opt.skinning &&
      (opt.max_bones == 0 || opt.max_bones > 256)) {
    r.detail = "InvalidBoneCount";
    return r;
  }
  const MaterialGraph::CodeResult code =
      material.generate_glsl();
  if (code.error != MatError::Ok) {
    r.detail =
        std::string("MaterialInvalid:") +
        mat_error_name(code.error);
    return r;
  }
  r.material_textures =
      metal_detail::material_texture_names(code.code);
  std::string material_msl;
  if (!metal_detail::glsl_material_to_msl(
          code.code, r.material_textures, material_msl,
          r.detail))
    return r;

  // ---- vertex ----
  std::string v;
  v += "// Generated by Shuttleforge Metal codegen "
       "(material graph + opaque pass interface).\n";
  v += "// Text + structural validation only: never "
       "compiled by the Metal toolchain here "
       "(NOT_VERIFIED).\n";
  v += "#include <metal_stdlib>\nusing namespace metal;\n\n";
  v += "struct WfDrawUniforms {\n"
       "  float4x4 u_model;\n"
       "  float4x4 u_view_proj;\n"
       "  float4x4 u_shadow_view_proj;\n"
       "};\n\n";
  v += "struct WfVertexIn {\n";
  std::uint32_t attr = 0;
  auto attribute = [&](const char* type, const char* name) {
    v += "  " + std::string(type) + " " + name +
         " [[attribute(" + std::to_string(attr) + ")]];\n";
    r.bindings.push_back(
        {"vertex", MetalBindingKind::Attribute, attr, name});
    ++attr;
  };
  attribute("float3", "a_position");
  if (opt.normal) attribute("float3", "a_normal");
  if (opt.uv) attribute("float2", "a_uv");
  if (opt.tangent) attribute("float3", "a_tangent");
  if (opt.skinning) {
    attribute("ushort4", "a_joints");
    attribute("float4", "a_weights");
  }
  v += "};\n\n";
  v += "struct WfStageOut {\n"
       "  float4 position [[position]];\n"
       "  float2 v_uv;\n"
       "  float3 v_normal;\n"
       "  float3 v_tangent;\n"
       "  float3 v_world_pos;\n";
  if (opt.shadow) v += "  float4 v_shadow_clip;\n";
  v += "};\n\n";
  v += "vertex WfStageOut wf_vertex_main(\n"
       "    WfVertexIn in [[stage_in]],\n"
       "    constant WfDrawUniforms& u [[buffer(0)]]";
  r.bindings.push_back(
      {"vertex", MetalBindingKind::Buffer, 0,
       "WfDrawUniforms"});
  if (opt.skinning) {
    v += ",\n    constant float4x4* u_bones [[buffer(1)]]";
    r.bindings.push_back(
        {"vertex", MetalBindingKind::Buffer, 1, "u_bones"});
  }
  v += ") {\n  WfStageOut out;\n";
  v += "  float4 local = float4(in.a_position, 1.0);\n";
  if (opt.skinning) {
    v += "  float4x4 skin =\n"
         "      u_bones[in.a_joints.x] * in.a_weights.x +\n"
         "      u_bones[in.a_joints.y] * in.a_weights.y +\n"
         "      u_bones[in.a_joints.z] * in.a_weights.z +\n"
         "      u_bones[in.a_joints.w] * in.a_weights.w;\n"
         "  local = skin * local;\n";
  }
  v += "  float4 world = u.u_model * local;\n"
       "  out.position = u.u_view_proj * world;\n"
       "  out.v_world_pos = world.xyz;\n";
  v += opt.uv ? "  out.v_uv = in.a_uv;\n"
              : "  out.v_uv = float2(0.0);\n";
  v += opt.normal
           ? "  out.v_normal = normalize((u.u_model * "
             "float4(in.a_normal, 0.0)).xyz);\n"
           : "  out.v_normal = float3(0.0, 1.0, 0.0);\n";
  v += opt.tangent
           ? "  out.v_tangent = normalize((u.u_model * "
             "float4(in.a_tangent, 0.0)).xyz);\n"
           : "  out.v_tangent = float3(1.0, 0.0, 0.0);\n";
  if (opt.shadow)
    v += "  out.v_shadow_clip = u.u_shadow_view_proj * "
         "world;\n";
  v += "  return out;\n}\n";
  r.vertex_msl = std::move(v);

  // ---- fragment ----
  std::string f;
  f += "// Generated by Shuttleforge Metal codegen "
       "(material graph + opaque pass interface).\n";
  f += "// NDC z 0..1 matches Vulkan. Shadow UV: Metal "
       "texture row 0 is top; the y-flip below mirrors the "
       "GLSL path and must be re-verified on device "
       "(NOT_VERIFIED).\n";
  f += "#include <metal_stdlib>\nusing namespace metal;\n\n";
  f += "struct WfFrameUniforms {\n"
       "  float3 u_camera_pos;\n"
       "  float3 u_sun_dir;\n"
       "  float3 u_sun_color;\n"
       "};\n\n";
  f += "struct WfStageIn {\n"
       "  float4 position [[position]];\n"
       "  float2 v_uv;\n"
       "  float3 v_normal;\n"
       "  float3 v_tangent;\n"
       "  float3 v_world_pos;\n";
  if (opt.shadow) f += "  float4 v_shadow_clip;\n";
  f += "};\n\n";
  f += material_msl;
  if (opt.shadow) {
    f += "\nfloat wf_shadow_factor(float4 shadow_clip,\n"
         "    depth2d<float> shadow_map,\n"
         "    sampler shadow_sampler) {\n"
         "  float3 ndc = shadow_clip.xyz / shadow_clip.w;\n"
         "  float2 uv = float2(ndc.x * 0.5 + 0.5,\n"
         "                     0.5 - ndc.y * 0.5);\n"
         "  if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 ||\n"
         "      uv.y > 1.0 || ndc.z > 1.0) return 1.0;\n"
         "  float lit = 0.0;\n"
         "  float2 texel = 1.0 / float2(\n"
         "      shadow_map.get_width(),\n"
         "      shadow_map.get_height());\n"
         "  for (int y = -1; y <= 1; ++y)\n"
         "    for (int x = -1; x <= 1; ++x) {\n"
         "      float2 o = float2(float(x), float(y)) * "
         "texel;\n"
         "      lit += shadow_map.sample_compare(\n"
         "          shadow_sampler, uv + o,\n"
         "          ndc.z - 0.0005);\n"
         "    }\n"
         "  return lit / 9.0;\n"
         "}\n";
  }
  f += "\nfragment float4 wf_fragment_main(\n"
       "    WfStageIn in [[stage_in]],\n"
       "    constant WfFrameUniforms& u [[buffer(0)]]";
  r.bindings.push_back(
      {"fragment", MetalBindingKind::Buffer, 0,
       "WfFrameUniforms"});
  std::uint32_t tex_index = 0;
  if (opt.shadow) {
    f += ",\n    depth2d<float> u_shadow_map [[texture(0)]]"
         ",\n    sampler u_shadow_sampler [[sampler(0)]]";
    r.bindings.push_back(
        {"fragment", MetalBindingKind::Texture, 0,
         "u_shadow_map"});
    r.bindings.push_back(
        {"fragment", MetalBindingKind::Sampler, 0,
         "u_shadow_sampler"});
    tex_index = 1;
  }
  for (const std::string& tex : r.material_textures) {
    f += ",\n    texture2d<float> " + tex + " [[texture(" +
         std::to_string(tex_index) + ")]]";
    r.bindings.push_back(
        {"fragment", MetalBindingKind::Texture, tex_index,
         tex});
    ++tex_index;
  }
  f += ",\n    sampler wf_sampler [[sampler(1)]]) {\n";
  r.bindings.push_back(
      {"fragment", MetalBindingKind::Sampler, 1,
       "wf_sampler"});
  f += "  float3 normal = normalize(in.v_normal);\n"
       "  float3 tangent = normalize(in.v_tangent);\n"
       "  float3 view_dir = normalize(u.u_camera_pos -\n"
       "                              in.v_world_pos);\n"
       "  WfPbr pbr = wf_material_eval(in.v_uv, normal,\n"
       "      tangent, view_dir";
  for (const std::string& tex : r.material_textures)
    f += ", " + tex;
  f += ", wf_sampler);\n";
  f += "  float3 n = normalize(pbr.normal);\n"
       "  float ndl = clamp(dot(n, normalize(u.u_sun_dir)),"
       "\n                    0.0, 1.0);\n";
  f += opt.shadow
           ? "  float shadow = wf_shadow_factor(\n"
             "      in.v_shadow_clip, u_shadow_map,\n"
             "      u_shadow_sampler);\n"
           : "  float shadow = 1.0;\n";
  f += "  float3 diffuse = pbr.basecolor *\n"
       "                   (1.0 - pbr.metallic);\n"
       "  float3 color = diffuse * u.u_sun_color * ndl *\n"
       "                 shadow;\n"
       "  color += diffuse * 0.08;\n"
       "  color += pbr.emissive;\n"
       "  return float4(color, pbr.alpha);\n"
       "}\n";
  r.fragment_msl = std::move(f);

  const std::vector<CapsIssue> issues =
      validate_metal_bindings(r.bindings);
  if (!issues.empty()) {
    r.detail = issues.front().code + ":" +
               issues.front().detail;
    return r;
  }
  r.ok = true;
  return r;
}

// Structural validation of generated MSL text: required
// entry points/attributes present, brace balance, and no
// GLSL leftovers. This is NOT a Metal compile.
inline std::vector<CapsIssue> validate_msl_structure(
    const MetalCodegenResult& gen) {
  std::vector<CapsIssue> issues;
  auto require = [&](const std::string& src, const char* token,
                     const char* where) {
    if (src.find(token) == std::string::npos)
      issues.push_back({"MslMissingToken",
                        std::string(where) + ":" + token});
  };
  auto forbid = [&](const std::string& src, const char* token,
                    const char* where) {
    if (src.find(token) != std::string::npos)
      issues.push_back({"MslGlslLeftover",
                        std::string(where) + ":" + token});
  };
  auto braces = [&](const std::string& src, const char* where) {
    int depth = 0;
    for (char c : src) {
      if (c == '{') ++depth;
      if (c == '}') --depth;
      if (depth < 0) break;
    }
    if (depth != 0)
      issues.push_back({"MslBraceImbalance", where});
  };
  require(gen.vertex_msl, "vertex WfStageOut wf_vertex_main",
          "vertex");
  require(gen.vertex_msl, "[[position]]", "vertex");
  require(gen.vertex_msl, "[[stage_in]]", "vertex");
  require(gen.vertex_msl, "[[buffer(0)]]", "vertex");
  require(gen.fragment_msl,
          "fragment float4 wf_fragment_main", "fragment");
  require(gen.fragment_msl, "[[stage_in]]", "fragment");
  require(gen.fragment_msl, "[[buffer(0)]]", "fragment");
  require(gen.fragment_msl, "wf_material_eval", "fragment");
  for (const std::string& tex : gen.material_textures)
    require(gen.fragment_msl, tex.c_str(), "fragment");
  for (const char* bad :
       {"vec2", "vec3", "vec4", "mat4", "uniform ",
        "layout(", "gl_Position",
        // GLSL sampling call; "[[texture(n)]]" attribute
        // syntax must not false-positive.
        " texture("}) {
    forbid(gen.vertex_msl, bad, "vertex");
    forbid(gen.fragment_msl, bad, "fragment");
  }
  braces(gen.vertex_msl, "vertex");
  braces(gen.fragment_msl, "fragment");
  return issues;
}

}  // namespace wf::render
