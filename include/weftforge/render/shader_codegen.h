#pragma once

// Shuttleforge shader code generation + interface validation
// data layer (2026-12-25, clean-room).
//
// Wraps the material graph's GLSL-style text skeleton
// (material_graph.h, previously explicitly "not compiled")
// into a complete, self-contained GLSL 450 fragment shader
// with a declared pass interface, and validates that the
// declared interface and the generated text agree:
//   - every interface variable is declared in the shader
//     with the same type (MissingDeclaration / TypeMismatch)
//   - every shader-level uniform/in/out is in the interface
//     (UndeclaredInInterface)
//   - every declared variable is actually used in the body
//     (DeclaredUnused)
// The generated text is meant to be fed to a real GLSL
// compiler (glslangValidator -V + spirv-val) by tools; this
// header itself runs no compiler and claims no GPU result.
// Real GPU NOT_VERIFIED.

#include <cctype>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "weftforge/render/material_graph.h"

namespace wf::render {

enum class ShaderVarKind { Uniform, Input, Output };

struct ShaderVarDecl {
  ShaderVarKind kind = ShaderVarKind::Uniform;
  std::string type;  // float/vec2/vec3/vec4/mat4/sampler2D/...
  std::string name;
};

struct ShaderInterface {
  std::vector<ShaderVarDecl> vars;
};

enum class ShaderIfaceError {
  Ok,
  DuplicateVar,
  MissingDeclaration,
  TypeMismatch,
  UndeclaredInInterface,
  DeclaredUnused,
  MaterialInvalid,
};

inline const char* shader_iface_error_name(ShaderIfaceError e) {
  switch (e) {
    case ShaderIfaceError::Ok: return "Ok";
    case ShaderIfaceError::DuplicateVar: return "DuplicateVar";
    case ShaderIfaceError::MissingDeclaration:
      return "MissingDeclaration";
    case ShaderIfaceError::TypeMismatch: return "TypeMismatch";
    case ShaderIfaceError::UndeclaredInInterface:
      return "UndeclaredInInterface";
    case ShaderIfaceError::DeclaredUnused:
      return "DeclaredUnused";
    case ShaderIfaceError::MaterialInvalid:
      return "MaterialInvalid";
  }
  return "Unknown";
}

struct ShaderIfaceIssue {
  ShaderIfaceError error = ShaderIfaceError::Ok;
  std::string name;
  std::string detail;
};

namespace shader_detail {

inline bool is_ident_char(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

// Split into identifier / punctuation tokens, dropping
// comments and preprocessor lines. String literals do not
// occur in generated GLSL; a quote is treated as punctuation.
inline std::vector<std::string> tokenize(const std::string& src) {
  std::vector<std::string> out;
  std::size_t i = 0;
  const std::size_t n = src.size();
  bool line_start = true;
  while (i < n) {
    const char c = src[i];
    if (c == '\n') { line_start = true; ++i; continue; }
    if (c == ' ' || c == '\t' || c == '\r') { ++i; continue; }
    if (line_start && c == '#') {  // preprocessor line
      while (i < n && src[i] != '\n') ++i;
      continue;
    }
    line_start = false;
    if (c == '/' && i + 1 < n && src[i + 1] == '/') {
      while (i < n && src[i] != '\n') ++i;
      continue;
    }
    if (c == '/' && i + 1 < n && src[i + 1] == '*') {
      i += 2;
      while (i + 1 < n && !(src[i] == '*' && src[i + 1] == '/'))
        ++i;
      i = std::min(n, i + 2);
      continue;
    }
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      std::size_t j = i;
      while (j < n && is_ident_char(src[j])) ++j;
      out.push_back(src.substr(i, j - i));
      i = j;
      continue;
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
      std::size_t j = i;
      while (j < n &&
             (is_ident_char(src[j]) || src[j] == '.'))
        ++j;
      out.push_back(src.substr(i, j - i));
      i = j;
      continue;
    }
    out.push_back(std::string(1, c));
    ++i;
  }
  return out;
}

inline bool is_type_token(const std::string& t) {
  static const std::set<std::string> kTypes = {
      "float", "int", "uint", "bool", "vec2", "vec3", "vec4",
      "ivec2", "ivec3", "ivec4", "uvec2", "uvec3", "uvec4",
      "mat2", "mat3", "mat4", "sampler2D", "samplerCube",
      "sampler2DShadow"};
  return kTypes.count(t) != 0;
}

struct ParsedDecl {
  ShaderVarKind kind;
  std::string type;
  std::string name;
  std::size_t name_token = 0;  // token index of the name
};

// Find `uniform|in|out <type> <name> ;` at any nesting level
// (generated code only declares these at file scope; a
// parameter list never matches because it has no ';' after
// the name before a ')' or ','). layout(...) prefixes are
// skipped naturally since scanning is token based.
inline std::vector<ParsedDecl> parse_declarations(
    const std::vector<std::string>& tok) {
  std::vector<ParsedDecl> out;
  for (std::size_t i = 0; i + 3 < tok.size(); ++i) {
    // Uniform/buffer block:
    // `uniform|buffer <BlockName> { <type> <name>; ... };`
    // Members count as Uniform declarations of their names.
    // Member types may be user structs (SSBO element types)
    // and members may carry an array suffix `name[N];` or
    // `name[];` (skin palette, instance buffers).
    if ((tok[i] == "uniform" || tok[i] == "buffer") &&
        tok[i + 2] == "{" && !is_type_token(tok[i + 1])) {
      auto is_ident = [](const std::string& t) {
        return !t.empty() &&
               (std::isalpha(static_cast<unsigned char>(t[0])) ||
                t[0] == '_');
      };
      std::size_t j = i + 3;
      while (j + 2 < tok.size() && tok[j] != "}") {
        std::size_t k = j + 2;
        if (k < tok.size() && tok[k] == "[") {
          while (k < tok.size() && tok[k] != "]") ++k;
          ++k;  // past ']'
        }
        if (is_ident(tok[j]) && is_ident(tok[j + 1]) &&
            k < tok.size() && tok[k] == ";") {
          out.push_back({ShaderVarKind::Uniform, tok[j],
                         tok[j + 1], j + 1});
          j = k + 1;
        } else {
          ++j;
        }
      }
      i = j;
      continue;
    }
    ShaderVarKind kind;
    if (tok[i] == "uniform") kind = ShaderVarKind::Uniform;
    else if (tok[i] == "in") kind = ShaderVarKind::Input;
    else if (tok[i] == "out") kind = ShaderVarKind::Output;
    else continue;
    if (!is_type_token(tok[i + 1])) continue;
    if (tok[i + 3] != ";") continue;
    // Name must be an identifier, not a number/punctuation.
    const std::string& name = tok[i + 2];
    if (name.empty() ||
        !(std::isalpha(static_cast<unsigned char>(name[0])) ||
          name[0] == '_'))
      continue;
    out.push_back({kind, tok[i + 1], name, i + 2});
    i += 3;
  }
  return out;
}

}  // namespace shader_detail

// Validate a declared interface against shader text. All
// issues are collected (deterministic order: interface
// order first, then shader-declaration order).
inline std::vector<ShaderIfaceIssue> validate_shader_interface(
    const ShaderInterface& iface, const std::string& glsl) {
  using namespace shader_detail;
  std::vector<ShaderIfaceIssue> issues;
  const std::vector<std::string> tok = tokenize(glsl);
  const std::vector<ParsedDecl> decls = parse_declarations(tok);

  std::map<std::string, const ParsedDecl*> by_name;
  std::set<std::size_t> decl_name_tokens;
  for (const ParsedDecl& d : decls) {
    by_name[d.name] = &d;
    decl_name_tokens.insert(d.name_token);
  }
  // Use count = identifier occurrences outside declarations.
  std::map<std::string, int> uses;
  for (std::size_t i = 0; i < tok.size(); ++i) {
    if (decl_name_tokens.count(i)) continue;
    ++uses[tok[i]];
  }

  std::set<std::string> seen;
  for (const ShaderVarDecl& v : iface.vars) {
    if (!seen.insert(v.name).second) {
      issues.push_back(
          {ShaderIfaceError::DuplicateVar, v.name, "interface"});
      continue;
    }
    auto it = by_name.find(v.name);
    if (it == by_name.end()) {
      issues.push_back({ShaderIfaceError::MissingDeclaration,
                        v.name, v.type});
      continue;
    }
    if (it->second->type != v.type ||
        it->second->kind != v.kind) {
      issues.push_back({ShaderIfaceError::TypeMismatch, v.name,
                        "interface " + v.type + " vs shader " +
                            it->second->type});
      continue;
    }
    if (uses[v.name] == 0)
      issues.push_back(
          {ShaderIfaceError::DeclaredUnused, v.name, v.type});
  }
  for (const ParsedDecl& d : decls)
    if (!seen.count(d.name))
      issues.push_back({ShaderIfaceError::UndeclaredInInterface,
                        d.name, d.type});
  return issues;
}

// The fixed opaque-pass fragment interface. Material texture
// uniforms (u_tex_<name>) are appended per material graph.
inline ShaderInterface opaque_fragment_interface() {
  ShaderInterface iface;
  auto add = [&](ShaderVarKind k, const char* type,
                 const char* name) {
    iface.vars.push_back({k, type, name});
  };
  add(ShaderVarKind::Input, "vec2", "v_uv");
  add(ShaderVarKind::Input, "vec3", "v_normal");
  add(ShaderVarKind::Input, "vec3", "v_tangent");
  add(ShaderVarKind::Input, "vec3", "v_world_pos");
  add(ShaderVarKind::Uniform, "vec3", "u_camera_pos");
  add(ShaderVarKind::Uniform, "vec3", "u_sun_dir");
  add(ShaderVarKind::Uniform, "vec3", "u_sun_color");
  add(ShaderVarKind::Uniform, "mat4", "u_shadow_view_proj");
  add(ShaderVarKind::Uniform, "sampler2D", "u_shadow_map");
  add(ShaderVarKind::Output, "vec4", "o_color");
  return iface;
}

struct FragmentCodegenResult {
  ShaderIfaceError error = ShaderIfaceError::Ok;
  std::string detail;
  std::string glsl;
  ShaderInterface interface;
};

struct FragmentShaderOptions {
  // Descriptor set carrying WfFrameUniforms (binding 0),
  // u_shadow_map (binding 1) and material textures
  // (binding >= 2). Default 0 preserves the original
  // output; a combined vertex+fragment pipeline must move
  // one stage off set 0 because the vertex generator also
  // places WfDrawUniforms at set 0 binding 0 (found by the
  // Vulkan offscreen probe, 2026-12-25).
  std::uint32_t descriptor_set = 0;
};

// Generate a complete GLSL 450 fragment shader: pass
// interface declarations + material graph evaluation +
// a deliberately simple direct-lighting main (Lambert +
// shadow-map PCF 3x3 + emissive). This is codegen evidence,
// not the engine's final lighting model.
inline FragmentCodegenResult generate_fragment_shader(
    const MaterialGraph& material,
    const FragmentShaderOptions& opt = {}) {
  FragmentCodegenResult result;
  const MaterialGraph::CodeResult code = material.generate_glsl();
  if (code.error != MatError::Ok) {
    result.error = ShaderIfaceError::MaterialInvalid;
    result.detail = mat_error_name(code.error);
    return result;
  }
  result.interface = opaque_fragment_interface();
  // Material texture uniforms appear in the generated text;
  // register them in the interface so validation is exact.
  {
    using namespace shader_detail;
    const auto decls =
        parse_declarations(tokenize(code.code));
    for (const ParsedDecl& d : decls)
      if (d.kind == ShaderVarKind::Uniform)
        result.interface.vars.push_back({d.kind, d.type, d.name});
  }

  std::string g;
  g += "#version 450\n";
  g += "// Generated by Shuttleforge shader codegen "
       "(material graph + opaque pass interface).\n";
  g += "layout(location = 0) in vec2 v_uv;\n";
  g += "layout(location = 1) in vec3 v_normal;\n";
  g += "layout(location = 2) in vec3 v_tangent;\n";
  g += "layout(location = 3) in vec3 v_world_pos;\n";
  g += "layout(location = 0) out vec4 o_color;\n";
  const std::string set_prefix =
      "layout(set = " + std::to_string(opt.descriptor_set) +
      ", binding = ";
  g += set_prefix + "0) uniform WfFrameUniforms {\n";
  g += "  vec3 u_camera_pos;\n";
  g += "  vec3 u_sun_dir;\n";
  g += "  vec3 u_sun_color;\n";
  g += "  mat4 u_shadow_view_proj;\n";
  g += "};\n";
  g += set_prefix + "1) uniform sampler2D u_shadow_map;\n";
  // Material text declares its own `uniform sampler2D
  // u_tex_*;` without set/binding; rewrite those lines to
  // carry explicit bindings starting at 2.
  {
    std::string mat = code.code;
    std::string out;
    int binding = 2;
    std::size_t pos = 0;
    const std::string needle = "uniform sampler2D ";
    while (true) {
      const std::size_t hit = mat.find(needle, pos);
      if (hit == std::string::npos) {
        out += mat.substr(pos);
        break;
      }
      out += mat.substr(pos, hit - pos);
      out += set_prefix + std::to_string(binding++) + ") " +
             needle;
      pos = hit + needle.size();
    }
    g += out;
  }
  g += "float wf_shadow_factor(vec3 world_pos) {\n";
  g += "  vec4 clip = u_shadow_view_proj * "
       "vec4(world_pos, 1.0);\n";
  g += "  vec3 ndc = clip.xyz / clip.w;\n";
  g += "  vec2 uv = ndc.xy * 0.5 + 0.5;\n";
  g += "  if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || "
       "uv.y > 1.0 || ndc.z > 1.0) return 1.0;\n";
  g += "  float lit = 0.0;\n";
  g += "  vec2 texel = 1.0 / vec2(textureSize(u_shadow_map, "
       "0));\n";
  g += "  for (int y = -1; y <= 1; ++y)\n";
  g += "    for (int x = -1; x <= 1; ++x) {\n";
  g += "      float stored = texture(u_shadow_map, uv + "
       "vec2(float(x), float(y)) * texel).r;\n";
  g += "      lit += (ndc.z - 0.0005 <= stored) ? 1.0 : 0.0;\n";
  g += "    }\n";
  g += "  return lit / 9.0;\n";
  g += "}\n";
  g += "void main() {\n";
  g += "  vec3 normal = normalize(v_normal);\n";
  g += "  vec3 tangent = normalize(v_tangent);\n";
  g += "  vec3 view_dir = normalize(u_camera_pos - "
       "v_world_pos);\n";
  g += "  WfPbr pbr = wf_material_eval(v_uv, normal, tangent, "
       "view_dir);\n";
  g += "  vec3 n = normalize(pbr.normal);\n";
  g += "  float ndl = clamp(dot(n, normalize(u_sun_dir)), "
       "0.0, 1.0);\n";
  g += "  float shadow = wf_shadow_factor(v_world_pos);\n";
  g += "  vec3 diffuse = pbr.basecolor * "
       "(1.0 - pbr.metallic);\n";
  g += "  vec3 color = diffuse * u_sun_color * ndl * shadow;\n";
  g += "  color += diffuse * 0.08;\n";
  g += "  color += pbr.emissive;\n";
  g += "  o_color = vec4(color, pbr.alpha);\n";
  g += "}\n";
  result.glsl = std::move(g);
  return result;
}

// Example material: textured basecolor tinted by a constant,
// constant roughness/metallic, fresnel emissive rim.
inline MaterialGraph build_example_material_graph() {
  MaterialGraph m;
  MatNode tex;
  tex.id = 1;
  tex.kind = MatNodeKind::TextureSample;
  tex.params.texture_name = "albedo";
  m.add_node(tex);
  MatNode rgb;
  rgb.id = 2;
  rgb.kind = MatNodeKind::Rgb;
  m.add_node(rgb);
  MatNode tint;
  tint.id = 3;
  tint.kind = MatNodeKind::Constant;
  tint.params.const_type = MatType::Vec3;
  tint.params.const_value = {0.9f, 0.85f, 0.8f, 1.0f};
  m.add_node(tint);
  MatNode mul;
  mul.id = 4;
  mul.kind = MatNodeKind::Multiply;
  m.add_node(mul);
  MatNode rough;
  rough.id = 5;
  rough.kind = MatNodeKind::Constant;
  rough.params.const_type = MatType::Scalar;
  rough.params.const_value = {0.6f, 0.0f, 0.0f, 0.0f};
  m.add_node(rough);
  MatNode fres;
  fres.id = 6;
  fres.kind = MatNodeKind::Fresnel;
  fres.params.fresnel_exponent = 4.0f;
  fres.params.fresnel_scale = 0.25f;
  m.add_node(fres);
  MatNode out;
  out.id = 7;
  out.kind = MatNodeKind::PbrOutput;
  m.add_node(out);
  m.connect(1, 2, 0);  // tex -> rgb
  m.connect(2, 4, 0);  // rgb * tint
  m.connect(3, 4, 1);
  m.connect(4, 7, 0);  // basecolor
  m.connect(5, 7, 1);  // roughness
  m.connect(6, 7, 4);  // emissive (Scalar broadcast to Vec3)
  return m;
}

}  // namespace wf::render
