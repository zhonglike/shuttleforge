#pragma once

// Shuttleforge material node graph, CPU data layer
// (2026-12-25, UE5 capability gap clean-room route:
// generic typed node-graph material concept, no
// third-party engine code, shaders, or assets).
//
// Scope honesty: typed graph + deterministic CPU reference
// evaluator + self-owned GLSL-style code *text* skeleton.
// TextureSample is a descriptor (name + procedural CPU
// pattern for reference evaluation); no real texture is
// loaded and nothing is wired to RHI/GPU. The generated
// GLSL text is compile-checked by shader_codegen.h's
// example path (glslangValidator -V + spirv-val, recorded
// in docs/reports/FRAME_GRAPH_SHADER_20261225.md); that
// validates the text, not any GPU execution. Real GPU
// NOT_VERIFIED.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/math.h"

namespace wf::render {

enum class MatError {
  Ok,
  UnknownNode,
  DuplicateNode,
  SlotOccupied,
  SlotOutOfRange,
  TypeMismatch,
  Cycle,
  MissingInput,
  InvalidParam,
  NoOutput,
  DuplicateOutput,
};

inline const char* mat_error_name(MatError e) {
  switch (e) {
    case MatError::Ok: return "Ok";
    case MatError::UnknownNode: return "UnknownNode";
    case MatError::DuplicateNode: return "DuplicateNode";
    case MatError::SlotOccupied: return "SlotOccupied";
    case MatError::SlotOutOfRange: return "SlotOutOfRange";
    case MatError::TypeMismatch: return "TypeMismatch";
    case MatError::Cycle: return "Cycle";
    case MatError::MissingInput: return "MissingInput";
    case MatError::InvalidParam: return "InvalidParam";
    case MatError::NoOutput: return "NoOutput";
    case MatError::DuplicateOutput: return "DuplicateOutput";
  }
  return "Unknown";
}

enum class MatType { Scalar, Vec2, Vec3, Vec4 };
inline int mat_components(MatType t) {
  switch (t) {
    case MatType::Scalar: return 1;
    case MatType::Vec2: return 2;
    case MatType::Vec3: return 3;
    case MatType::Vec4: return 4;
  }
  return 1;
}
inline const char* mat_type_name(MatType t) {
  switch (t) {
    case MatType::Scalar: return "float";
    case MatType::Vec2: return "vec2";
    case MatType::Vec3: return "vec3";
    case MatType::Vec4: return "vec4";
  }
  return "float";
}

struct MatValue {
  MatType type = MatType::Scalar;
  std::array<float, 4> v{0.0f, 0.0f, 0.0f, 0.0f};
  static MatValue scalar(float x) {
    MatValue m; m.type = MatType::Scalar; m.v = {x, x, x, x};
    return m;
  }
  static MatValue vec3(float x, float y, float z) {
    MatValue m; m.type = MatType::Vec3; m.v = {x, y, z, 0.0f};
    return m;
  }
  // Component read with scalar broadcast.
  float comp(int i) const {
    return type == MatType::Scalar ? v[0] : v[static_cast<std::size_t>(i)];
  }
};

enum class MatNodeKind {
  Constant,      // -> params.const_type
  TextureSample, // -> Vec4 (descriptor + CPU pattern)
  Uv,            // -> Vec2 (eval-context uv)
  Add, Subtract, Multiply, Divide,  // binary, promotion
  Mix,           // a, b, alpha(Scalar) -> promoted(a,b)
  Clamp,         // x, min(Scalar), max(Scalar) -> type(x)
  Power,         // base, exp(Scalar) -> type(base)
  Fresnel,       // -> Scalar (context normal/view, params)
  NormalPerturb, // tangentNormal(Vec3), strength(Scalar?) -> Vec3
  Rgb,           // Vec4 -> Vec3 (.rgb; added 2026-12-25 so a
                 // TextureSample can feed Vec3 slots at all --
                 // found when the generated GLSL was first
                 // compile-checked; no silent truncation)
  PbrOutput,     // basecolor/rough/metal/normal/emissive/alpha
};

// CPU reference pattern for a texture descriptor. This is
// a stand-in so reference evaluation is deterministic; it
// is not the real texture and must not be presented as one.
enum class MatTexPattern { Checker, Gradient, Solid };

struct MatNodeParams {
  MatType const_type = MatType::Scalar;
  std::array<float, 4> const_value{0.0f, 0.0f, 0.0f, 0.0f};
  // TextureSample descriptor
  std::string texture_name;
  MatTexPattern pattern = MatTexPattern::Checker;
  float uv_scale = 1.0f;
  Vec2 uv_offset{};
  std::array<float, 4> color_a{1.0f, 1.0f, 1.0f, 1.0f};
  std::array<float, 4> color_b{0.0f, 0.0f, 0.0f, 1.0f};
  float checker_cells = 8.0f;
  // Fresnel: pow(1 - saturate(dot(N,V)), exponent) * scale
  float fresnel_exponent = 5.0f;
  float fresnel_scale = 1.0f;
  // NormalPerturb default strength when slot 1 unconnected
  float normal_strength = 1.0f;
};

struct MatNode {
  std::uint32_t id = 0;
  MatNodeKind kind = MatNodeKind::Constant;
  MatNodeParams params;
  std::vector<std::uint32_t> inputs;  // 0 = unconnected
};

// Input slot count and which slots are required.
inline std::size_t mat_slot_count(MatNodeKind k) {
  switch (k) {
    case MatNodeKind::Constant:
    case MatNodeKind::TextureSample:
    case MatNodeKind::Uv:
    case MatNodeKind::Fresnel: return 0;
    case MatNodeKind::Add: case MatNodeKind::Subtract:
    case MatNodeKind::Multiply: case MatNodeKind::Divide:
    case MatNodeKind::Power:
    case MatNodeKind::NormalPerturb: return 2;
    case MatNodeKind::Mix: case MatNodeKind::Clamp: return 3;
    case MatNodeKind::Rgb: return 1;
    case MatNodeKind::PbrOutput: return 6;
  }
  return 0;
}
inline bool mat_slot_required(MatNodeKind k, std::size_t slot) {
  if (k == MatNodeKind::NormalPerturb && slot == 1) return false;
  if (k == MatNodeKind::PbrOutput) return slot < 2;  // color+rough
  return true;
}
// Expected type for fixed slots; -1 = any (promotion rules).
inline int mat_slot_expected(MatNodeKind k, std::size_t slot) {
  auto c = [](MatType t) { return mat_components(t); };
  switch (k) {
    case MatNodeKind::Mix:
      return slot == 2 ? c(MatType::Scalar) : -1;
    case MatNodeKind::Clamp:
      return slot == 0 ? -1 : c(MatType::Scalar);
    case MatNodeKind::Power:
      return slot == 0 ? -1 : c(MatType::Scalar);
    case MatNodeKind::NormalPerturb:
      return slot == 0 ? c(MatType::Vec3) : c(MatType::Scalar);
    case MatNodeKind::Rgb:
      return c(MatType::Vec4);
    case MatNodeKind::PbrOutput:
      // basecolor Vec3, roughness Scalar, metallic Scalar,
      // normal Vec3, emissive Vec3, alpha Scalar.
      // Scalar broadcast into Vec3 slots is allowed.
      if (slot == 0 || slot == 3 || slot == 4)
        return c(MatType::Vec3);
      return c(MatType::Scalar);
    default: return -1;
  }
}

struct MatEvalContext {
  Vec2 uv{0.0f, 0.0f};
  Vec3 normal{0.0f, 1.0f, 0.0f};   // world, normalized
  Vec3 tangent{1.0f, 0.0f, 0.0f};  // world, normalized
  Vec3 view_dir{0.0f, 0.0f, 1.0f}; // toward camera, normalized
};

struct PbrParams {
  Vec3 basecolor{1.0f, 1.0f, 1.0f};
  float roughness = 0.5f;
  float metallic = 0.0f;
  Vec3 normal{0.0f, 1.0f, 0.0f};
  Vec3 emissive{0.0f, 0.0f, 0.0f};
  float alpha = 1.0f;
};

class MaterialGraph {
 public:
  MatError add_node(MatNode node) {
    if (node.id == 0) return MatError::InvalidParam;
    if (nodes_.count(node.id)) return MatError::DuplicateNode;
    if (node.kind == MatNodeKind::PbrOutput) {
      if (output_id_ != 0) return MatError::DuplicateOutput;
      output_id_ = node.id;
    }
    node.inputs.assign(mat_slot_count(node.kind), 0);
    nodes_.emplace(node.id, std::move(node));
    return MatError::Ok;
  }

  MatError connect(std::uint32_t from, std::uint32_t to,
                   std::size_t slot) {
    auto fit = nodes_.find(from), tit = nodes_.find(to);
    if (fit == nodes_.end() || tit == nodes_.end())
      return MatError::UnknownNode;
    if (slot >= mat_slot_count(tit->second.kind))
      return MatError::SlotOutOfRange;
    if (fit->second.kind == MatNodeKind::PbrOutput)
      return MatError::TypeMismatch;  // output has no value
    if (tit->second.inputs[slot] != 0)
      return MatError::SlotOccupied;
    tit->second.inputs[slot] = from;
    return MatError::Ok;
  }

  // Full validation incl. type inference. Promotion rule:
  // Scalar broadcasts to any vec; vecN op vecM (N!=M, both
  // >1) is a TypeMismatch; fixed slots accept exact type
  // or Scalar broadcast into a vec slot.
  MatError validate() const {
    if (output_id_ == 0) return MatError::NoOutput;
    for (const auto& [id, node] : nodes_) {
      const MatNodeParams& p = node.params;
      if (node.kind == MatNodeKind::TextureSample &&
          (p.texture_name.empty() || !(p.uv_scale > 0.0f) ||
           !(p.checker_cells > 0.0f)))
        return MatError::InvalidParam;
      if (node.kind == MatNodeKind::Fresnel &&
          (!(p.fresnel_exponent > 0.0f) ||
           p.fresnel_scale < 0.0f))
        return MatError::InvalidParam;
      if (node.kind == MatNodeKind::NormalPerturb &&
          p.normal_strength < 0.0f)
        return MatError::InvalidParam;
      for (float f : p.const_value)
        if (!std::isfinite(f)) return MatError::InvalidParam;
      for (std::size_t s = 0; s < node.inputs.size(); ++s) {
        if (node.inputs[s] == 0 &&
            mat_slot_required(node.kind, s))
          return MatError::MissingInput;
        if (node.inputs[s] != 0 && !nodes_.count(node.inputs[s]))
          return MatError::UnknownNode;
      }
      (void)id;
    }
    std::map<std::uint32_t, MatType> types;
    for (const std::uint32_t id : topo_order()) {
      const MatNode& node = nodes_.at(id);
      auto in_type = [&](std::size_t s) -> MatType {
        return types.at(node.inputs[s]);
      };
      // Fixed-slot checks first.
      for (std::size_t s = 0; s < node.inputs.size(); ++s) {
        if (node.inputs[s] == 0) continue;
        const int expected = mat_slot_expected(node.kind, s);
        if (expected < 0) continue;
        const int got = mat_components(in_type(s));
        const bool ok = got == expected ||
                        (got == 1 && expected > 1);
        if (!ok) return MatError::TypeMismatch;
      }
      switch (node.kind) {
        case MatNodeKind::Constant:
          types[id] = node.params.const_type;
          break;
        case MatNodeKind::TextureSample:
          types[id] = MatType::Vec4;
          break;
        case MatNodeKind::Uv:
          types[id] = MatType::Vec2;
          break;
        case MatNodeKind::Fresnel:
          types[id] = MatType::Scalar;
          break;
        case MatNodeKind::Add: case MatNodeKind::Subtract:
        case MatNodeKind::Multiply: case MatNodeKind::Divide: {
          const int a = mat_components(in_type(0));
          const int b = mat_components(in_type(1));
          if (a > 1 && b > 1 && a != b)
            return MatError::TypeMismatch;
          types[id] = a >= b ? in_type(0) : in_type(1);
          break;
        }
        case MatNodeKind::Mix: {
          const int a = mat_components(in_type(0));
          const int b = mat_components(in_type(1));
          if (a > 1 && b > 1 && a != b)
            return MatError::TypeMismatch;
          types[id] = a >= b ? in_type(0) : in_type(1);
          break;
        }
        case MatNodeKind::Clamp:
        case MatNodeKind::Power:
          types[id] = in_type(0);
          break;
        case MatNodeKind::NormalPerturb:
          types[id] = MatType::Vec3;
          break;
        case MatNodeKind::Rgb:
          types[id] = MatType::Vec3;
          break;
        case MatNodeKind::PbrOutput:
          types[id] = MatType::Scalar;  // unused sentinel
          break;
      }
    }
    if (topo_order().size() != nodes_.size())
      return MatError::Cycle;
    return MatError::Ok;
  }

  struct Result {
    MatError error = MatError::Ok;
    PbrParams pbr;
  };

  Result evaluate(const MatEvalContext& ctx) const {
    if (const MatError e = validate(); e != MatError::Ok)
      return {e, {}};
    std::map<std::uint32_t, MatValue> vals;
    PbrParams out;
    out.normal = ctx.normal;
    for (const std::uint32_t id : topo_order()) {
      const MatNode& node = nodes_.at(id);
      const MatNodeParams& p = node.params;
      auto in = [&](std::size_t s) -> const MatValue& {
        return vals.at(node.inputs[s]);
      };
      switch (node.kind) {
        case MatNodeKind::Constant: {
          MatValue m;
          m.type = p.const_type;
          m.v = p.const_value;
          vals[id] = m;
          break;
        }
        case MatNodeKind::Uv: {
          MatValue m;
          m.type = MatType::Vec2;
          m.v = {ctx.uv.x, ctx.uv.y, 0.0f, 0.0f};
          vals[id] = m;
          break;
        }
        case MatNodeKind::TextureSample:
          vals[id] = sample_pattern(p, ctx.uv);
          break;
        case MatNodeKind::Fresnel: {
          const float ndv = std::clamp(
              ctx.normal.normalized().dot(
                  ctx.view_dir.normalized()),
              0.0f, 1.0f);
          vals[id] = MatValue::scalar(
              std::pow(1.0f - ndv, p.fresnel_exponent) *
              p.fresnel_scale);
          break;
        }
        case MatNodeKind::Add: case MatNodeKind::Subtract:
        case MatNodeKind::Multiply: case MatNodeKind::Divide: {
          const MatValue& a = in(0);
          const MatValue& b = in(1);
          MatValue m;
          m.type = mat_components(a.type) >=
                           mat_components(b.type)
                       ? a.type : b.type;
          for (int i = 0; i < 4; ++i) {
            const float x = a.comp(i), y = b.comp(i);
            float r = 0.0f;
            if (node.kind == MatNodeKind::Add) r = x + y;
            if (node.kind == MatNodeKind::Subtract) r = x - y;
            if (node.kind == MatNodeKind::Multiply) r = x * y;
            if (node.kind == MatNodeKind::Divide)
              r = y != 0.0f ? x / y : 0.0f;  // defined, no NaN
            m.v[static_cast<std::size_t>(i)] = r;
          }
          vals[id] = m;
          break;
        }
        case MatNodeKind::Mix: {
          const MatValue& a = in(0);
          const MatValue& b = in(1);
          const float t = std::clamp(in(2).v[0], 0.0f, 1.0f);
          MatValue m;
          m.type = mat_components(a.type) >=
                           mat_components(b.type)
                       ? a.type : b.type;
          for (int i = 0; i < 4; ++i)
            m.v[static_cast<std::size_t>(i)] =
                a.comp(i) + (b.comp(i) - a.comp(i)) * t;
          vals[id] = m;
          break;
        }
        case MatNodeKind::Clamp: {
          const MatValue& x = in(0);
          const float lo = in(1).v[0], hi = in(2).v[0];
          MatValue m = x;
          for (int i = 0; i < 4; ++i)
            m.v[static_cast<std::size_t>(i)] =
                std::clamp(x.comp(i), std::min(lo, hi),
                           std::max(lo, hi));
          vals[id] = m;
          break;
        }
        case MatNodeKind::Power: {
          const MatValue& x = in(0);
          const float e = in(1).v[0];
          MatValue m = x;
          for (int i = 0; i < 4; ++i) {
            const float base = std::max(x.comp(i), 0.0f);
            m.v[static_cast<std::size_t>(i)] = std::pow(base, e);
          }
          vals[id] = m;
          break;
        }
        case MatNodeKind::NormalPerturb: {
          const MatValue& tn = in(0);
          const float strength = node.inputs[1] != 0
                                     ? in(1).v[0]
                                     : p.normal_strength;
          // Tangent-space normal in [0,1] -> [-1,1].
          const Vec3 ts{tn.comp(0) * 2.0f - 1.0f,
                        tn.comp(1) * 2.0f - 1.0f,
                        tn.comp(2) * 2.0f - 1.0f};
          const Vec3 n = ctx.normal.normalized();
          const Vec3 t = ctx.tangent.normalized();
          const Vec3 b = n.cross(t).normalized();
          const Vec3 perturbed =
              (n + (t * ts.x + b * ts.y) * strength).normalized();
          vals[id] = MatValue::vec3(perturbed.x, perturbed.y,
                                    perturbed.z);
          break;
        }
        case MatNodeKind::Rgb: {
          const MatValue& x = in(0);
          vals[id] = MatValue::vec3(x.comp(0), x.comp(1),
                                    x.comp(2));
          break;
        }
        case MatNodeKind::PbrOutput: {
          auto vec3_slot = [&](std::size_t s, Vec3 dflt) {
            if (node.inputs[s] == 0) return dflt;
            const MatValue& m = in(s);
            return Vec3{m.comp(0), m.comp(1), m.comp(2)};
          };
          auto scalar_slot = [&](std::size_t s, float dflt) {
            return node.inputs[s] == 0 ? dflt : in(s).v[0];
          };
          out.basecolor = vec3_slot(0, out.basecolor);
          out.roughness =
              std::clamp(scalar_slot(1, out.roughness), 0.0f, 1.0f);
          out.metallic =
              std::clamp(scalar_slot(2, out.metallic), 0.0f, 1.0f);
          if (node.inputs[3] != 0)
            out.normal = vec3_slot(3, out.normal).normalized();
          out.emissive = vec3_slot(4, out.emissive);
          out.alpha =
              std::clamp(scalar_slot(5, out.alpha), 0.0f, 1.0f);
          break;
        }
      }
    }
    return {MatError::Ok, out};
  }

  // Self-owned GLSL-style code text. Deterministic
  // (topo order, smallest-id tie-break, %.6g floats).
  // shader_codegen.h wraps it into a full fragment shader
  // whose example output is glslang/spirv-val checked; the
  // text itself runs on no GPU here.
  struct CodeResult {
    MatError error = MatError::Ok;
    std::string code;
  };
  CodeResult generate_glsl() const {
    if (const MatError e = validate(); e != MatError::Ok)
      return {e, {}};
    // Re-run type inference for declarations.
    std::map<std::uint32_t, MatType> types;
    for (const std::uint32_t id : topo_order()) {
      const MatNode& node = nodes_.at(id);
      auto in_type = [&](std::size_t s) { return types.at(node.inputs[s]); };
      switch (node.kind) {
        case MatNodeKind::Constant:
          types[id] = node.params.const_type; break;
        case MatNodeKind::TextureSample:
          types[id] = MatType::Vec4; break;
        case MatNodeKind::Uv: types[id] = MatType::Vec2; break;
        case MatNodeKind::Fresnel:
          types[id] = MatType::Scalar; break;
        case MatNodeKind::Add: case MatNodeKind::Subtract:
        case MatNodeKind::Multiply: case MatNodeKind::Divide:
        case MatNodeKind::Mix: {
          const MatType a = in_type(0), b = in_type(1);
          types[id] = mat_components(a) >= mat_components(b) ? a : b;
          break;
        }
        case MatNodeKind::Clamp: case MatNodeKind::Power:
          types[id] = in_type(0); break;
        case MatNodeKind::NormalPerturb:
          types[id] = MatType::Vec3; break;
        case MatNodeKind::Rgb:
          types[id] = MatType::Vec3; break;
        case MatNodeKind::PbrOutput:
          types[id] = MatType::Scalar; break;
      }
    }
    auto var = [](std::uint32_t id) {
      return "n" + std::to_string(id);
    };
    auto num = [](float f) {
      char buf[32];
      std::snprintf(buf, sizeof(buf), "%.6g",
                    static_cast<double>(f));
      std::string s = buf;
      if (s.find_first_of(".eE") == std::string::npos)
        s += ".0";
      return s;
    };
    auto literal = [&](const MatValue& m) {
      const int n = mat_components(m.type);
      if (n == 1) return num(m.v[0]);
      std::string s = mat_type_name(m.type);
      s += "(";
      for (int i = 0; i < n; ++i) {
        if (i) s += ", ";
        s += num(m.v[static_cast<std::size_t>(i)]);
      }
      return s + ")";
    };
    // Operand expression with scalar-broadcast cast to the
    // result type where GLSL would need it spelled out.
    auto operand = [&](std::uint32_t src, MatType want) {
      if (types.at(src) == MatType::Scalar &&
          want != MatType::Scalar)
        return std::string(mat_type_name(want)) + "(" + var(src) +
               ")";
      return var(src);
    };

    std::string code;
    code += "// Generated by Shuttleforge material graph "
            "(see shader_codegen.h).\n";
    for (const auto& [id, node] : nodes_)
      if (node.kind == MatNodeKind::TextureSample)
        code += "uniform sampler2D u_tex_" +
                node.params.texture_name + ";\n";
    code += "struct WfPbr {\n  vec3 basecolor;\n"
            "  float roughness;\n  float metallic;\n"
            "  vec3 normal;\n  vec3 emissive;\n"
            "  float alpha;\n};\n";
    code += "WfPbr wf_material_eval(vec2 uv, vec3 normal, "
            "vec3 tangent, vec3 view_dir) {\n";
    for (const std::uint32_t id : topo_order()) {
      const MatNode& node = nodes_.at(id);
      const MatNodeParams& p = node.params;
      const std::string v = var(id);
      const std::string decl =
          std::string("  ") + mat_type_name(types.at(id)) + " " +
          v + " = ";
      switch (node.kind) {
        case MatNodeKind::Constant: {
          MatValue m;
          m.type = p.const_type;
          m.v = p.const_value;
          code += decl + literal(m) + ";\n";
          break;
        }
        case MatNodeKind::Uv:
          code += decl + "uv;\n";
          break;
        case MatNodeKind::TextureSample:
          code += decl + "texture(u_tex_" + p.texture_name +
                  ", uv * " + num(p.uv_scale) + " + vec2(" +
                  num(p.uv_offset.x) + ", " + num(p.uv_offset.y) +
                  "));\n";
          break;
        case MatNodeKind::Fresnel:
          code += decl + "pow(1.0 - clamp(dot(normal, view_dir), "
                         "0.0, 1.0), " +
                  num(p.fresnel_exponent) + ") * " +
                  num(p.fresnel_scale) + ";\n";
          break;
        case MatNodeKind::Add: case MatNodeKind::Subtract:
        case MatNodeKind::Multiply: case MatNodeKind::Divide: {
          const char* op =
              node.kind == MatNodeKind::Add ? " + " :
              node.kind == MatNodeKind::Subtract ? " - " :
              node.kind == MatNodeKind::Multiply ? " * " : " / ";
          code += decl + operand(node.inputs[0], types.at(id)) +
                  op + operand(node.inputs[1], types.at(id)) +
                  ";\n";
          break;
        }
        case MatNodeKind::Mix:
          code += decl + "mix(" +
                  operand(node.inputs[0], types.at(id)) + ", " +
                  operand(node.inputs[1], types.at(id)) +
                  ", clamp(" + var(node.inputs[2]) +
                  ", 0.0, 1.0));\n";
          break;
        case MatNodeKind::Clamp:
          code += decl + "clamp(" + var(node.inputs[0]) + ", " +
                  operand(node.inputs[1], types.at(id)) + ", " +
                  operand(node.inputs[2], types.at(id)) + ");\n";
          break;
        case MatNodeKind::Power: {
          const std::string zero =
              types.at(id) == MatType::Scalar
                  ? "0.0"
                  : std::string(mat_type_name(types.at(id))) +
                        "(0.0)";
          code += decl + "pow(max(" + var(node.inputs[0]) +
                  ", " + zero + "), " + var(node.inputs[1]) +
                  ");\n";
          break;
        }
        case MatNodeKind::NormalPerturb: {
          const std::string strength =
              node.inputs[1] != 0 ? var(node.inputs[1])
                                  : num(p.normal_strength);
          code += "  vec3 " + v + "_ts = " +
                  var(node.inputs[0]) + " * 2.0 - 1.0;\n";
          code += "  vec3 " + v + "_b = normalize(cross(normal, "
                  "tangent));\n";
          code += decl + "normalize(normal + (tangent * " + v +
                  "_ts.x + " + v + "_b * " + v + "_ts.y) * " +
                  strength + ");\n";
          break;
        }
        case MatNodeKind::Rgb: {
          code += decl + var(node.inputs[0]) + ".rgb;\n";
          break;
        }
        case MatNodeKind::PbrOutput: {
          auto slot3 = [&](std::size_t s, const char* dflt) {
            if (node.inputs[s] == 0) return std::string(dflt);
            return operand(node.inputs[s], MatType::Vec3);
          };
          auto slot1 = [&](std::size_t s, const char* dflt) {
            if (node.inputs[s] == 0) return std::string(dflt);
            return var(node.inputs[s]);
          };
          code += "  WfPbr out_pbr;\n";
          code += "  out_pbr.basecolor = " +
                  slot3(0, "vec3(1.0)") + ";\n";
          code += "  out_pbr.roughness = clamp(" +
                  slot1(1, "0.5") + ", 0.0, 1.0);\n";
          code += "  out_pbr.metallic = clamp(" +
                  slot1(2, "0.0") + ", 0.0, 1.0);\n";
          code += "  out_pbr.normal = " +
                  (node.inputs[3] != 0
                       ? "normalize(" + slot3(3, "normal") + ")"
                       : std::string("normal")) +
                  ";\n";
          code += "  out_pbr.emissive = " +
                  slot3(4, "vec3(0.0)") + ";\n";
          code += "  out_pbr.alpha = clamp(" + slot1(5, "1.0") +
                  ", 0.0, 1.0);\n";
          code += "  return out_pbr;\n";
          break;
        }
      }
    }
    code += "}\n";
    return {MatError::Ok, code};
  }

 private:
  static MatValue sample_pattern(const MatNodeParams& p, Vec2 uv) {
    const float u = uv.x * p.uv_scale + p.uv_offset.x;
    const float v = uv.y * p.uv_scale + p.uv_offset.y;
    MatValue m;
    m.type = MatType::Vec4;
    switch (p.pattern) {
      case MatTexPattern::Solid:
        m.v = p.color_a;
        break;
      case MatTexPattern::Gradient: {
        const float t = std::clamp(u, 0.0f, 1.0f);
        for (int i = 0; i < 4; ++i)
          m.v[static_cast<std::size_t>(i)] =
              p.color_a[static_cast<std::size_t>(i)] +
              (p.color_b[static_cast<std::size_t>(i)] -
               p.color_a[static_cast<std::size_t>(i)]) * t;
        break;
      }
      case MatTexPattern::Checker: {
        const auto cx = static_cast<std::int64_t>(
            std::floor(u * p.checker_cells));
        const auto cy = static_cast<std::int64_t>(
            std::floor(v * p.checker_cells));
        const bool even = ((cx + cy) & 1ll) == 0;
        m.v = even ? p.color_a : p.color_b;
        break;
      }
    }
    return m;
  }

  std::vector<std::uint32_t> topo_order() const {
    std::map<std::uint32_t, int> indeg;
    for (const auto& [id, node] : nodes_) {
      int d = 0;
      for (auto in : node.inputs)
        if (in != 0) ++d;
      indeg[id] = d;
    }
    std::vector<std::uint32_t> order;
    while (order.size() < nodes_.size()) {
      std::uint32_t pick = 0;
      for (const auto& [id, d] : indeg)
        if (d == 0 &&
            std::find(order.begin(), order.end(), id) ==
                order.end()) {
          pick = id;
          break;
        }
      if (pick == 0) break;  // cycle; validate() reports it
      order.push_back(pick);
      for (const auto& [id, node] : nodes_)
        for (auto in : node.inputs)
          if (in == pick) --indeg[id];
    }
    return order;
  }

  std::map<std::uint32_t, MatNode> nodes_;
  std::uint32_t output_id_ = 0;
};

}  // namespace wf::render
