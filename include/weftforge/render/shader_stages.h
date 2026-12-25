#pragma once

// Shuttleforge vertex/compute shader code generation,
// SPIR-V reflection reconciliation, and pipeline-state
// data layer (2026-12-25, clean-room).
//
// Builds on shader_codegen.h (fragment generation +
// interface validation) and frame_graph_plan.h (pass /
// resource declarations):
//   - generate_vertex_shader: attribute layout options
//     (position/normal/uv/tangent, optional skinning via
//     uniform-array or SSBO bone palette, optional shadow
//     coordinates) -> complete GLSL 450 vertex shader whose
//     varyings pair with the opaque fragment interface.
//   - generate_compute_shader: three example kernels
//     (vegetation wind instance update, particle integrate,
//     heightfield normals) with SSBO + uniform bindings.
//   - parse_spirv: self-written SPIR-V reflection subset
//     (entry point, variables, storage class, descriptor
//     set/binding/location decorations, basic type names)
//     plus reconcile_spirv() against the bindings/locations
//     the codegen declared. Generated GLSL is compile-
//     checked outside this header with glslangValidator -V
//     + spirv-val (tools/shader_stages_demo.cpp); this
//     header runs no compiler and no GPU. Real GPU
//     NOT_VERIFIED.
//   - Pipeline state: interleaved vertex layout stride /
//     offset computation, blend/depth/raster state structs,
//     and validation against frame-graph pass attachments
//     (color/depth formats, sample count) with named
//     issues. Data layer only: no RHI pipeline creation.

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/render/frame_graph_plan.h"
#include "weftforge/render/shader_codegen.h"

namespace wf::render {

// Shared named-issue shape for link / reflection /
// pipeline validation. `code` is the stable machine name.
struct LinkIssue {
  std::string code;
  std::string name;
  std::string detail;
};

struct DescriptorBindingDecl {
  std::string name;  // SPIR-V variable/block name
  std::int32_t descriptor_set = 0;
  std::int32_t binding = 0;
};

struct ExpectedLocation {
  std::string name;
  std::int32_t location = 0;
  bool input = true;
};

// ----------------------------------------------------------------
// Vertex shader generation
// ----------------------------------------------------------------

enum class SkinningSource { UniformArray, StorageBuffer };

struct VertexShaderOptions {
  bool normal = true;
  bool uv = true;
  bool tangent = false;
  bool skinning = false;
  SkinningSource skinning_source = SkinningSource::UniformArray;
  std::uint32_t max_bones = 64;  // uniform-array palette size
  bool shadow_coords = true;
  // Descriptor set carrying WfDrawUniforms (binding 0) and
  // the uniform-array skin palette (binding 1); the SSBO
  // palette goes to descriptor_set + 1 binding 0. Default 0
  // preserves the original output. A combined pipeline must
  // keep this disjoint from the fragment descriptor set
  // (see validate_descriptor_compatibility).
  std::uint32_t descriptor_set = 0;
};

enum class StageCodegenError {
  Ok,
  InvalidBoneCount,
  InvalidWorkgroupSize,
};

inline const char* stage_codegen_error_name(StageCodegenError e) {
  switch (e) {
    case StageCodegenError::Ok: return "Ok";
    case StageCodegenError::InvalidBoneCount:
      return "InvalidBoneCount";
    case StageCodegenError::InvalidWorkgroupSize:
      return "InvalidWorkgroupSize";
  }
  return "Unknown";
}

struct VertexAttributeDecl {
  std::string name;
  std::string type;  // vec2/vec3/vec4/ivec4
  std::uint32_t location = 0;
};

struct VaryingDecl {
  std::string name;
  std::string type;
  std::uint32_t location = 0;
};

struct VertexCodegenResult {
  StageCodegenError error = StageCodegenError::Ok;
  std::string detail;
  std::string glsl;
  ShaderInterface interface;
  std::vector<VertexAttributeDecl> attributes;
  std::vector<VaryingDecl> varyings;  // vertex outputs
  std::vector<DescriptorBindingDecl> bindings;
};

// Fragment inputs of the opaque pass (shader_codegen.h),
// as varyings with their fixed locations.
inline std::vector<VaryingDecl> opaque_fragment_varyings() {
  return {{"v_uv", "vec2", 0},
          {"v_normal", "vec3", 1},
          {"v_tangent", "vec3", 2},
          {"v_world_pos", "vec3", 3}};
}

// GLSL `in` declarations for a varying list, e.g. to pair a
// generated vertex shader with a fragment shader.
inline std::string generate_varying_inputs(
    const std::vector<VaryingDecl>& varyings) {
  std::string out;
  for (const VaryingDecl& v : varyings)
    out += "layout(location = " + std::to_string(v.location) +
           ") in " + v.type + " " + v.name + ";\n";
  return out;
}

// Link check: every fragment input must be produced by the
// vertex shader with the same type and location. Extra
// vertex outputs are legal in Vulkan and not an issue.
inline std::vector<LinkIssue> validate_varying_link(
    const std::vector<VaryingDecl>& vertex_outputs,
    const std::vector<VaryingDecl>& fragment_inputs) {
  std::vector<LinkIssue> issues;
  std::map<std::string, const VaryingDecl*> by_name;
  std::set<std::string> seen;
  for (const VaryingDecl& v : vertex_outputs) {
    if (!seen.insert(v.name).second)
      issues.push_back({"DuplicateVarying", v.name, "vertex"});
    else
      by_name[v.name] = &v;
  }
  seen.clear();
  for (const VaryingDecl& f : fragment_inputs) {
    if (!seen.insert(f.name).second) {
      issues.push_back({"DuplicateVarying", f.name, "fragment"});
      continue;
    }
    auto it = by_name.find(f.name);
    if (it == by_name.end()) {
      issues.push_back({"MissingVarying", f.name, f.type});
      continue;
    }
    if (it->second->type != f.type)
      issues.push_back({"VaryingTypeMismatch", f.name,
                        "vertex " + it->second->type +
                            " vs fragment " + f.type});
    if (it->second->location != f.location)
      issues.push_back(
          {"VaryingLocationMismatch", f.name,
           "vertex " + std::to_string(it->second->location) +
               " vs fragment " + std::to_string(f.location)});
  }
  return issues;
}

inline VertexCodegenResult generate_vertex_shader(
    const VertexShaderOptions& opt) {
  VertexCodegenResult r;
  if (opt.skinning &&
      opt.skinning_source == SkinningSource::UniformArray &&
      (opt.max_bones == 0 || opt.max_bones > 256)) {
    r.error = StageCodegenError::InvalidBoneCount;
    r.detail = "max_bones=" + std::to_string(opt.max_bones) +
               " outside 1..256 for uniform-array palette";
    return r;
  }
  std::uint32_t loc = 0;
  auto attr = [&](const char* name, const char* type) {
    r.attributes.push_back({name, type, loc++});
    r.interface.vars.push_back(
        {ShaderVarKind::Input, type, name});
  };
  attr("a_position", "vec3");
  if (opt.normal) attr("a_normal", "vec3");
  if (opt.uv) attr("a_uv", "vec2");
  if (opt.tangent) attr("a_tangent", "vec4");
  if (opt.skinning) {
    attr("a_joints", "ivec4");
    attr("a_weights", "vec4");
  }
  r.varyings = opaque_fragment_varyings();
  if (opt.shadow_coords)
    r.varyings.push_back({"v_shadow_coord", "vec4", 4});
  for (const VaryingDecl& v : r.varyings)
    r.interface.vars.push_back(
        {ShaderVarKind::Output, v.type, v.name});
  auto uniform = [&](const char* type, const char* name) {
    r.interface.vars.push_back(
        {ShaderVarKind::Uniform, type, name});
  };
  uniform("mat4", "u_model");
  uniform("mat4", "u_view_proj");
  uniform("mat4", "u_normal_matrix");
  if (opt.shadow_coords) uniform("mat4", "u_shadow_view_proj");
  if (opt.skinning) uniform("mat4", "u_bone_palette");
  const std::int32_t dset =
      static_cast<std::int32_t>(opt.descriptor_set);
  r.bindings.push_back({"WfDrawUniforms", dset, 0});
  if (opt.skinning)
    r.bindings.push_back(
        {"WfSkinPalette",
         opt.skinning_source == SkinningSource::StorageBuffer
             ? dset + 1
             : dset,
         opt.skinning_source == SkinningSource::StorageBuffer
             ? 0
             : 1});

  std::string g = "#version 450\n";
  g += "// Generated by Shuttleforge shader codegen "
       "(vertex stage).\n";
  for (const VertexAttributeDecl& a : r.attributes)
    g += "layout(location = " + std::to_string(a.location) +
         ") in " + a.type + " " + a.name + ";\n";
  for (const VaryingDecl& v : r.varyings)
    g += "layout(location = " + std::to_string(v.location) +
         ") out " + v.type + " " + v.name + ";\n";
  const std::string set_prefix =
      "layout(set = " + std::to_string(opt.descriptor_set) +
      ", binding = ";
  g += set_prefix + "0) uniform WfDrawUniforms {\n";
  g += "  mat4 u_model;\n";
  g += "  mat4 u_view_proj;\n";
  g += "  mat4 u_normal_matrix;\n";
  if (opt.shadow_coords) g += "  mat4 u_shadow_view_proj;\n";
  g += "};\n";
  if (opt.skinning &&
      opt.skinning_source == SkinningSource::UniformArray) {
    g += set_prefix + "1) uniform WfSkinPalette "
         "{\n  mat4 u_bone_palette[" +
         std::to_string(opt.max_bones) + "];\n};\n";
  } else if (opt.skinning) {
    g += "layout(set = " +
         std::to_string(opt.descriptor_set + 1) +
         ", binding = 0) readonly buffer "
         "WfSkinPalette {\n  mat4 u_bone_palette[];\n};\n";
  }
  g += "void main() {\n";
  if (opt.skinning) {
    g += "  mat4 skin = a_weights.x * "
         "u_bone_palette[a_joints.x]\n";
    g += "            + a_weights.y * "
         "u_bone_palette[a_joints.y]\n";
    g += "            + a_weights.z * "
         "u_bone_palette[a_joints.z]\n";
    g += "            + a_weights.w * "
         "u_bone_palette[a_joints.w];\n";
    g += "  vec4 local_pos = skin * vec4(a_position, 1.0);\n";
    g += std::string("  vec3 local_normal = mat3(skin) * ") +
         (opt.normal ? "a_normal" : "vec3(0.0, 1.0, 0.0)") +
         ";\n";
    if (opt.tangent)
      g += "  vec3 local_tangent = mat3(skin) * "
           "a_tangent.xyz;\n";
  } else {
    g += "  vec4 local_pos = vec4(a_position, 1.0);\n";
    g += std::string("  vec3 local_normal = ") +
         (opt.normal ? "a_normal" : "vec3(0.0, 1.0, 0.0)") +
         ";\n";
    if (opt.tangent)
      g += "  vec3 local_tangent = a_tangent.xyz;\n";
  }
  g += "  vec4 world_pos = u_model * local_pos;\n";
  g += "  v_world_pos = world_pos.xyz;\n";
  g += "  v_normal = normalize(mat3(u_normal_matrix) * "
       "local_normal);\n";
  if (opt.tangent) {
    g += "  v_tangent = normalize(mat3(u_normal_matrix) * "
         "local_tangent);\n";
  } else {
    // No tangent attribute: derive a stable orthogonal
    // tangent from the normal (handedness is lost; the
    // fragment interface carries vec3 only).
    g += "  vec3 ref_axis = abs(local_normal.y) < 0.99\n";
    g += "      ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);\n";
    g += "  v_tangent = normalize(mat3(u_normal_matrix) *\n";
    g += "      normalize(cross(ref_axis, local_normal)));\n";
  }
  g += opt.uv ? "  v_uv = a_uv;\n" : "  v_uv = vec2(0.0);\n";
  if (opt.shadow_coords)
    g += "  v_shadow_coord = u_shadow_view_proj * "
         "world_pos;\n";
  g += "  gl_Position = u_view_proj * world_pos;\n";
  g += "}\n";
  r.glsl = std::move(g);
  return r;
}

// Descriptor bindings of the opaque fragment shader
// (shader_codegen.h); material texture bindings (same set,
// binding >= 2) are appended by the caller per material.
inline std::vector<DescriptorBindingDecl>
opaque_fragment_bindings(std::uint32_t descriptor_set = 0) {
  const std::int32_t dset =
      static_cast<std::int32_t>(descriptor_set);
  return {{"WfFrameUniforms", dset, 0},
          {"u_shadow_map", dset, 1}};
}

// Cross-stage descriptor compatibility: two stages of one
// pipeline may share a (set, binding) only for the same
// named block/variable. Different names at one slot are a
// named DescriptorConflict -- this is exactly what the
// default vertex set 0 (WfDrawUniforms) and default
// fragment set 0 (WfFrameUniforms) did before the
// descriptor_set options existed (Vulkan offscreen probe,
// 2026-12-25).
inline std::vector<LinkIssue> validate_descriptor_compatibility(
    const std::vector<DescriptorBindingDecl>& a,
    const std::vector<DescriptorBindingDecl>& b) {
  std::vector<LinkIssue> issues;
  for (const DescriptorBindingDecl& x : a)
    for (const DescriptorBindingDecl& y : b)
      if (x.descriptor_set == y.descriptor_set &&
          x.binding == y.binding && x.name != y.name)
        issues.push_back(
            {"DescriptorConflict", x.name + "/" + y.name,
             "set " + std::to_string(x.descriptor_set) +
                 " binding " + std::to_string(x.binding) +
                 " claimed by both '" + x.name + "' and '" +
                 y.name + "'"});
  return issues;
}

// ----------------------------------------------------------------
// Compute shader generation
// ----------------------------------------------------------------

enum class ComputeKernelKind {
  VegetationWind,
  ParticleIntegrate,
  HeightfieldNormals,
};

inline const char* compute_kernel_name(ComputeKernelKind k) {
  switch (k) {
    case ComputeKernelKind::VegetationWind:
      return "VegetationWind";
    case ComputeKernelKind::ParticleIntegrate:
      return "ParticleIntegrate";
    case ComputeKernelKind::HeightfieldNormals:
      return "HeightfieldNormals";
  }
  return "Unknown";
}

struct ComputeShaderOptions {
  ComputeKernelKind kind = ComputeKernelKind::VegetationWind;
  std::uint32_t local_size_x = 64;
  std::uint32_t local_size_y = 1;
  std::uint32_t local_size_z = 1;
};

struct ComputeCodegenResult {
  StageCodegenError error = StageCodegenError::Ok;
  std::string detail;
  std::string glsl;
  ShaderInterface interface;
  std::vector<DescriptorBindingDecl> bindings;
};

inline ComputeCodegenResult generate_compute_shader(
    const ComputeShaderOptions& opt) {
  ComputeCodegenResult r;
  const std::uint64_t total =
      static_cast<std::uint64_t>(opt.local_size_x) *
      opt.local_size_y * opt.local_size_z;
  if (opt.local_size_x == 0 || opt.local_size_y == 0 ||
      opt.local_size_z == 0 || opt.local_size_x > 1024 ||
      opt.local_size_y > 1024 || opt.local_size_z > 64 ||
      total > 1024) {
    r.error = StageCodegenError::InvalidWorkgroupSize;
    r.detail = "local_size " +
               std::to_string(opt.local_size_x) + "x" +
               std::to_string(opt.local_size_y) + "x" +
               std::to_string(opt.local_size_z) +
               " outside Vulkan-guaranteed limits "
               "(each >= 1, x/y <= 1024, z <= 64, "
               "product <= 1024)";
    return r;
  }
  auto uniform = [&](const char* type, const char* name) {
    r.interface.vars.push_back(
        {ShaderVarKind::Uniform, type, name});
  };
  std::string g = "#version 450\n";
  g += "// Generated by Shuttleforge shader codegen "
       "(compute stage, ";
  g += compute_kernel_name(opt.kind);
  g += ").\n";
  g += "layout(local_size_x = " +
       std::to_string(opt.local_size_x) +
       ", local_size_y = " + std::to_string(opt.local_size_y) +
       ", local_size_z = " + std::to_string(opt.local_size_z) +
       ") in;\n";

  switch (opt.kind) {
    case ComputeKernelKind::VegetationWind: {
      uniform("Instance", "instances");
      uniform("float", "u_time");
      uniform("float", "u_wind_strength");
      uniform("float", "u_wind_frequency");
      uniform("vec3", "u_wind_dir");
      r.bindings = {{"InstanceBuffer", 0, 0},
                    {"WfWindUniforms", 0, 1}};
      g += "struct Instance {\n";
      g += "  vec4 pos_scale;   // xyz position, w scale\n";
      g += "  vec4 rot_phase;   // xyz rotation, w wind "
           "phase\n";
      g += "};\n";
      g += "layout(set = 0, binding = 0) buffer "
           "InstanceBuffer {\n  Instance instances[];\n};\n";
      g += "layout(set = 0, binding = 1) uniform "
           "WfWindUniforms {\n";
      g += "  float u_time;\n";
      g += "  float u_wind_strength;\n";
      g += "  float u_wind_frequency;\n";
      g += "  vec3 u_wind_dir;\n";
      g += "};\n";
      g += "void main() {\n";
      g += "  uint i = gl_GlobalInvocationID.x;\n";
      g += "  if (i >= instances.length()) return;\n";
      g += "  Instance inst = instances[i];\n";
      g += "  float sway = sin(u_time * u_wind_frequency +\n";
      g += "                     inst.rot_phase.w) *\n";
      g += "               u_wind_strength * "
           "inst.pos_scale.w;\n";
      g += "  inst.pos_scale.xz += u_wind_dir.xz * sway;\n";
      g += "  instances[i] = inst;\n";
      g += "}\n";
      break;
    }
    case ComputeKernelKind::ParticleIntegrate: {
      uniform("Particle", "particles");
      uniform("float", "u_dt");
      uniform("float", "u_drag");
      uniform("float", "u_ground_y");
      uniform("vec3", "u_gravity");
      r.bindings = {{"ParticleBuffer", 0, 0},
                    {"WfParticleUniforms", 0, 1}};
      g += "struct Particle {\n";
      g += "  vec4 pos_life;  // xyz position, w life 0..1\n";
      g += "  vec4 vel_size;  // xyz velocity, w size\n";
      g += "};\n";
      g += "layout(set = 0, binding = 0) buffer "
           "ParticleBuffer {\n  Particle particles[];\n};\n";
      g += "layout(set = 0, binding = 1) uniform "
           "WfParticleUniforms {\n";
      g += "  float u_dt;\n";
      g += "  float u_drag;\n";
      g += "  float u_ground_y;\n";
      g += "  vec3 u_gravity;\n";
      g += "};\n";
      g += "void main() {\n";
      g += "  uint i = gl_GlobalInvocationID.x;\n";
      g += "  if (i >= particles.length()) return;\n";
      g += "  Particle p = particles[i];\n";
      g += "  p.vel_size.xyz += u_gravity * u_dt;\n";
      g += "  p.vel_size.xyz *= max(0.0, 1.0 - u_drag * "
           "u_dt);\n";
      g += "  p.pos_life.xyz += p.vel_size.xyz * u_dt;\n";
      g += "  if (p.pos_life.y < u_ground_y) {\n";
      g += "    p.pos_life.y = u_ground_y;\n";
      g += "    p.vel_size.y = abs(p.vel_size.y) * 0.4;\n";
      g += "  }\n";
      g += "  p.pos_life.w -= u_dt * 0.25;\n";
      g += "  if (p.pos_life.w <= 0.0) {\n";
      g += "    p.pos_life.w = 1.0;\n";
      g += "    p.pos_life.y = u_ground_y + 1.0;\n";
      g += "    p.vel_size.xyz = vec3(0.0, 1.0, 0.0);\n";
      g += "  }\n";
      g += "  particles[i] = p;\n";
      g += "}\n";
      break;
    }
    case ComputeKernelKind::HeightfieldNormals: {
      uniform("float", "heights");
      uniform("vec4", "normals");
      uniform("uint", "u_width");
      uniform("uint", "u_height");
      uniform("float", "u_cell_size");
      uniform("float", "u_height_scale");
      r.bindings = {{"HeightBuffer", 0, 0},
                    {"NormalBuffer", 0, 1},
                    {"WfHeightfieldUniforms", 0, 2}};
      g += "layout(set = 0, binding = 0) readonly buffer "
           "HeightBuffer {\n  float heights[];\n};\n";
      g += "layout(set = 0, binding = 1) buffer "
           "NormalBuffer {\n  vec4 normals[];\n};\n";
      g += "layout(set = 0, binding = 2) uniform "
           "WfHeightfieldUniforms {\n";
      g += "  uint u_width;\n";
      g += "  uint u_height;\n";
      g += "  float u_cell_size;\n";
      g += "  float u_height_scale;\n";
      g += "};\n";
      g += "float wf_height_at(uint x, uint y) {\n";
      g += "  return heights[y * u_width + x];\n";
      g += "}\n";
      g += "void main() {\n";
      g += "  uint x = gl_GlobalInvocationID.x;\n";
      g += "  uint y = gl_GlobalInvocationID.y;\n";
      g += "  if (x >= u_width || y >= u_height) return;\n";
      g += "  uint x0 = x > 0u ? x - 1u : x;\n";
      g += "  uint x1 = x + 1u < u_width ? x + 1u : x;\n";
      g += "  uint y0 = y > 0u ? y - 1u : y;\n";
      g += "  uint y1 = y + 1u < u_height ? y + 1u : y;\n";
      g += "  float dx = (wf_height_at(x1, y) -\n";
      g += "              wf_height_at(x0, y)) * "
           "u_height_scale;\n";
      g += "  float dz = (wf_height_at(x, y1) -\n";
      g += "              wf_height_at(x, y0)) * "
           "u_height_scale;\n";
      g += "  vec3 n = normalize(vec3(-dx, 2.0 * "
           "u_cell_size, -dz));\n";
      g += "  normals[y * u_width + x] =\n";
      g += "      vec4(n, wf_height_at(x, y));\n";
      g += "}\n";
      break;
    }
  }
  r.glsl = std::move(g);
  return r;
}

// ----------------------------------------------------------------
// SPIR-V reflection subset + reconciliation
// ----------------------------------------------------------------

enum class SpirvError {
  Ok,
  TooSmall,
  BadMagic,
  ByteSwappedMagic,
  BadByteSize,
  BadWordCount,
  TruncatedInstruction,
  BadStringLiteral,
  MissingEntryPoint,
};

inline const char* spirv_error_name(SpirvError e) {
  switch (e) {
    case SpirvError::Ok: return "Ok";
    case SpirvError::TooSmall: return "TooSmall";
    case SpirvError::BadMagic: return "BadMagic";
    case SpirvError::ByteSwappedMagic:
      return "ByteSwappedMagic";
    case SpirvError::BadByteSize: return "BadByteSize";
    case SpirvError::BadWordCount: return "BadWordCount";
    case SpirvError::TruncatedInstruction:
      return "TruncatedInstruction";
    case SpirvError::BadStringLiteral:
      return "BadStringLiteral";
    case SpirvError::MissingEntryPoint:
      return "MissingEntryPoint";
  }
  return "Unknown";
}

struct SpirvVariable {
  std::uint32_t id = 0;
  // OpName of the variable; for uniform/buffer blocks
  // without an instance name glslang leaves this empty and
  // the block (struct) name is used instead.
  std::string name;
  std::string type_name;  // pointee type, basic description
  std::uint32_t storage_class = 0;
  bool is_buffer_block = false;  // BufferBlock decoration
                                  // or StorageBuffer class
  bool builtin = false;
  std::int32_t descriptor_set = -1;
  std::int32_t binding = -1;
  std::int32_t location = -1;
  std::int32_t component = -1;
};

inline const char* spirv_storage_class_name(std::uint32_t sc) {
  switch (sc) {
    case 0: return "UniformConstant";
    case 1: return "Input";
    case 2: return "Uniform";
    case 3: return "Output";
    case 4: return "Workgroup";
    case 6: return "Private";
    case 7: return "Function";
    case 9: return "PushConstant";
    case 12: return "StorageBuffer";
    default: return "Other";
  }
}

struct SpirvReflection {
  SpirvError error = SpirvError::Ok;
  std::string detail;
  std::uint32_t version_major = 0;
  std::uint32_t version_minor = 0;
  std::string entry_point;
  std::uint32_t execution_model = 0;  // 0 Vertex, 4 Fragment,
                                      // 5 GLCompute
  std::vector<std::uint32_t> entry_interface_ids;
  // Non-function variables only (inputs, outputs, uniforms,
  // buffers, builtins), in declaration order.
  std::vector<SpirvVariable> variables;
};

namespace spirv_detail {

// Opcodes used by the reflection subset.
constexpr std::uint32_t kOpName = 5;
constexpr std::uint32_t kOpEntryPoint = 15;
constexpr std::uint32_t kOpTypeVoid = 19;
constexpr std::uint32_t kOpTypeBool = 20;
constexpr std::uint32_t kOpTypeInt = 21;
constexpr std::uint32_t kOpTypeFloat = 22;
constexpr std::uint32_t kOpTypeVector = 23;
constexpr std::uint32_t kOpTypeMatrix = 24;
constexpr std::uint32_t kOpTypeImage = 25;
constexpr std::uint32_t kOpTypeSampler = 26;
constexpr std::uint32_t kOpTypeSampledImage = 27;
constexpr std::uint32_t kOpTypeArray = 28;
constexpr std::uint32_t kOpTypeRuntimeArray = 29;
constexpr std::uint32_t kOpTypeStruct = 30;
constexpr std::uint32_t kOpTypePointer = 32;
constexpr std::uint32_t kOpVariable = 59;
constexpr std::uint32_t kOpDecorate = 71;
// Decorations.
constexpr std::uint32_t kDecBlock = 2;
constexpr std::uint32_t kDecBufferBlock = 3;
constexpr std::uint32_t kDecBuiltIn = 11;
constexpr std::uint32_t kDecLocation = 30;
constexpr std::uint32_t kDecComponent = 31;
constexpr std::uint32_t kDecBinding = 33;
constexpr std::uint32_t kDecDescriptorSet = 34;

struct TypeInfo {
  std::string desc;
  std::uint32_t pointee = 0;   // pointer target type id
  bool is_struct = false;
};

// Read a null-terminated literal string packed into words
// starting at `first`; returns false when no terminator
// exists inside the instruction. `words_used` counts the
// words the string occupies.
inline bool read_literal_string(const std::uint32_t* words,
                                std::size_t count,
                                std::string& out,
                                std::size_t& words_used) {
  out.clear();
  for (std::size_t i = 0; i < count; ++i) {
    const std::uint32_t w = words[i];
    for (int b = 0; b < 4; ++b) {
      const char c = static_cast<char>((w >> (8 * b)) & 0xFF);
      if (c == '\0') {
        words_used = i + 1;
        return true;
      }
      out.push_back(c);
    }
  }
  return false;
}

}  // namespace spirv_detail

inline SpirvReflection parse_spirv(
    const std::vector<std::uint32_t>& words) {
  using namespace spirv_detail;
  SpirvReflection r;
  if (words.size() < 5) {
    r.error = SpirvError::TooSmall;
    r.detail = "words=" + std::to_string(words.size()) +
               " below 5-word header";
    return r;
  }
  if (words[0] == 0x03022307u) {
    r.error = SpirvError::ByteSwappedMagic;
    r.detail = "magic is byte-swapped; caller must swap "
               "endianness before reflection";
    return r;
  }
  if (words[0] != 0x07230203u) {
    r.error = SpirvError::BadMagic;
    r.detail = "magic word is not SPIR-V 0x07230203";
    return r;
  }
  r.version_major = (words[1] >> 16) & 0xFF;
  r.version_minor = (words[1] >> 8) & 0xFF;

  std::map<std::uint32_t, std::string> names;
  std::map<std::uint32_t, TypeInfo> types;
  struct RawVar {
    std::uint32_t type_id;
    std::uint32_t id;
    std::uint32_t storage;
  };
  std::vector<RawVar> raw_vars;
  std::map<std::uint32_t, SpirvVariable> decorations;
  bool have_entry = false;

  std::size_t i = 5;
  while (i < words.size()) {
    const std::uint32_t op = words[i] & 0xFFFF;
    const std::uint32_t wc = words[i] >> 16;
    if (wc == 0) {
      r.error = SpirvError::BadWordCount;
      r.detail = "word count 0 at word " + std::to_string(i);
      return r;
    }
    if (i + wc > words.size()) {
      r.error = SpirvError::TruncatedInstruction;
      r.detail = "instruction at word " + std::to_string(i) +
                 " runs past end of module";
      return r;
    }
    const std::uint32_t* w = &words[i];
    auto need = [&](std::uint32_t n) { return wc >= n; };
    switch (op) {
      case kOpName: {
        if (need(3)) {
          std::string s;
          std::size_t used = 0;
          if (!read_literal_string(w + 2, wc - 2, s, used)) {
            r.error = SpirvError::BadStringLiteral;
            r.detail = "OpName without terminator";
            return r;
          }
          names[w[1]] = s;
        }
        break;
      }
      case kOpEntryPoint: {
        if (!need(4)) {
          r.error = SpirvError::TruncatedInstruction;
          r.detail = "OpEntryPoint too short";
          return r;
        }
        std::string s;
        std::size_t used = 0;
        if (!read_literal_string(w + 3, wc - 3, s, used)) {
          r.error = SpirvError::BadStringLiteral;
          r.detail = "OpEntryPoint name without terminator";
          return r;
        }
        if (!have_entry) {
          have_entry = true;
          r.execution_model = w[1];
          r.entry_point = s;
          for (std::size_t k = 3 + used; k < wc; ++k)
            r.entry_interface_ids.push_back(w[k]);
        }
        break;
      }
      case kOpTypeVoid:
        if (need(2)) types[w[1]] = {"void", 0, false};
        break;
      case kOpTypeBool:
        if (need(2)) types[w[1]] = {"bool", 0, false};
        break;
      case kOpTypeInt:
        if (need(4))
          types[w[1]] = {w[3] ? (w[2] == 64 ? "int64" : "int")
                              : (w[2] == 64 ? "uint64" : "uint"),
                         0, false};
        break;
      case kOpTypeFloat:
        if (need(3))
          types[w[1]] = {w[2] == 64 ? "double" : "float", 0,
                         false};
        break;
      case kOpTypeVector: {
        if (need(4)) {
          const std::string comp = types.count(w[2])
                                       ? types[w[2]].desc
                                       : "?";
          const char* prefix = comp == "float"  ? "vec"
                               : comp == "int"  ? "ivec"
                               : comp == "uint" ? "uvec"
                               : comp == "bool" ? "bvec"
                                                : "vec";
          types[w[1]] = {std::string(prefix) +
                             std::to_string(w[3]),
                         0, false};
        }
        break;
      }
      case kOpTypeMatrix: {
        if (need(4)) {
          const std::string col = types.count(w[2])
                                      ? types[w[2]].desc
                                      : "?";
          // vecN column x M columns -> matM when square,
          // else matMxN (GLSL naming).
          std::string desc = "mat" + std::to_string(w[3]);
          if (col.size() == 4 &&
              col[3] - '0' != static_cast<int>(w[3]))
            desc += "x" + col.substr(3);
          types[w[1]] = {desc, 0, false};
        }
        break;
      }
      case kOpTypeImage:
        if (need(2)) types[w[1]] = {"image", 0, false};
        break;
      case kOpTypeSampler:
        if (need(2)) types[w[1]] = {"sampler", 0, false};
        break;
      case kOpTypeSampledImage:
        // Dimension detail is not decoded; generated code
        // only declares sampler2D.
        if (need(2)) types[w[1]] = {"sampler2D", 0, false};
        break;
      case kOpTypeArray:
      case kOpTypeRuntimeArray:
        if (need(3))
          types[w[1]] = {(types.count(w[2]) ? types[w[2]].desc
                                            : std::string("?")) +
                             "[]",
                         0, false};
        break;
      case kOpTypeStruct:
        if (need(2)) types[w[1]] = {"struct", 0, true};
        break;
      case kOpTypePointer:
        if (need(4)) types[w[1]] = {"pointer", w[3], false};
        break;
      case kOpVariable:
        if (need(4)) raw_vars.push_back({w[1], w[2], w[3]});
        break;
      case kOpDecorate: {
        if (need(3)) {
          SpirvVariable& d = decorations[w[1]];
          d.id = w[1];
          switch (w[2]) {
            case kDecBufferBlock: d.is_buffer_block = true; break;
            case kDecBuiltIn: d.builtin = true; break;
            case kDecLocation:
              if (need(4))
                d.location = static_cast<std::int32_t>(w[3]);
              break;
            case kDecComponent:
              if (need(4))
                d.component = static_cast<std::int32_t>(w[3]);
              break;
            case kDecBinding:
              if (need(4))
                d.binding = static_cast<std::int32_t>(w[3]);
              break;
            case kDecDescriptorSet:
              if (need(4))
                d.descriptor_set =
                    static_cast<std::int32_t>(w[3]);
              break;
            default: break;
          }
        }
        break;
      }
      default:
        break;  // unknown/other opcodes skipped by word count
    }
    i += wc;
  }
  if (!have_entry) {
    r.error = SpirvError::MissingEntryPoint;
    r.detail = "no OpEntryPoint in module";
    return r;
  }
  for (const RawVar& rv : raw_vars) {
    if (rv.storage == 7) continue;  // Function locals
    SpirvVariable v;
    v.id = rv.id;
    v.storage_class = rv.storage;
    const auto dec = decorations.find(rv.id);
    if (dec != decorations.end()) {
      v.is_buffer_block = dec->second.is_buffer_block;
      v.builtin = dec->second.builtin;
      v.descriptor_set = dec->second.descriptor_set;
      v.binding = dec->second.binding;
      v.location = dec->second.location;
      v.component = dec->second.component;
    }
    if (rv.storage == 12) v.is_buffer_block = true;
    std::uint32_t pointee = 0;
    const auto tit = types.find(rv.type_id);
    if (tit != types.end()) pointee = tit->second.pointee;
    std::string struct_name;
    if (pointee != 0) {
      const auto pit = types.find(pointee);
      if (pit != types.end()) {
        v.type_name = pit->second.desc;
        if (pit->second.is_struct && names.count(pointee))
          struct_name = names[pointee];
      }
    }
    if (v.type_name.empty()) v.type_name = "?";
    if (!struct_name.empty()) v.type_name = struct_name;
    // glslang puts Block/BufferBlock decorations on the
    // struct type, not on the variable.
    if (pointee != 0) {
      const auto pdec = decorations.find(pointee);
      if (pdec != decorations.end() && pdec->second.is_buffer_block)
        v.is_buffer_block = true;
    }
    v.name = names.count(rv.id) ? names[rv.id] : "";
    if (v.name.empty()) v.name = struct_name;
    if (struct_name.rfind("gl_", 0) == 0) v.builtin = true;
    r.variables.push_back(std::move(v));
  }
  return r;
}

inline SpirvReflection parse_spirv_bytes(
    const std::vector<std::uint8_t>& bytes) {
  if (bytes.size() % 4 != 0) {
    SpirvReflection r;
    r.error = SpirvError::BadByteSize;
    r.detail = "byte size " + std::to_string(bytes.size()) +
               " is not a multiple of 4";
    return r;
  }
  std::vector<std::uint32_t> words(bytes.size() / 4);
  for (std::size_t i = 0; i < words.size(); ++i)
    words[i] = static_cast<std::uint32_t>(bytes[4 * i]) |
               (static_cast<std::uint32_t>(bytes[4 * i + 1])
                << 8) |
               (static_cast<std::uint32_t>(bytes[4 * i + 2])
                << 16) |
               (static_cast<std::uint32_t>(bytes[4 * i + 3])
                << 24);
  return parse_spirv(words);
}

// Reconcile reflected variables against declared descriptor
// bindings and IO locations. Builtins are ignored. A
// reflected binding nobody declared is UnexpectedBinding;
// two variables sharing one (set, binding) or one
// (storage class, location) are duplicates.
inline std::vector<LinkIssue> reconcile_spirv(
    const SpirvReflection& refl,
    const std::vector<DescriptorBindingDecl>& bindings,
    const std::vector<ExpectedLocation>& locations) {
  std::vector<LinkIssue> issues;
  if (refl.error != SpirvError::Ok) {
    issues.push_back({"SpirvParseError", refl.entry_point,
                      spirv_error_name(refl.error)});
    return issues;
  }
  std::map<std::string, const SpirvVariable*> by_name;
  for (const SpirvVariable& v : refl.variables)
    if (!v.builtin && !v.name.empty()) by_name[v.name] = &v;

  std::set<std::string> declared_bindings;
  for (const DescriptorBindingDecl& b : bindings) {
    declared_bindings.insert(b.name);
    auto it = by_name.find(b.name);
    if (it == by_name.end()) {
      issues.push_back({"MissingVariable", b.name,
                        "declared binding not in SPIR-V"});
      continue;
    }
    if (it->second->descriptor_set != b.descriptor_set)
      issues.push_back(
          {"DescriptorSetMismatch", b.name,
           "declared set " + std::to_string(b.descriptor_set) +
               " vs reflected " +
               std::to_string(it->second->descriptor_set)});
    if (it->second->binding != b.binding)
      issues.push_back(
          {"BindingMismatch", b.name,
           "declared binding " + std::to_string(b.binding) +
               " vs reflected " +
               std::to_string(it->second->binding)});
  }
  std::set<std::pair<std::int32_t, std::int32_t>> used_bindings;
  std::set<std::pair<std::uint32_t, std::int32_t>> used_locations;
  for (const SpirvVariable& v : refl.variables) {
    if (v.builtin) continue;
    if (v.binding >= 0) {
      if (!declared_bindings.count(v.name))
        issues.push_back({"UnexpectedBinding", v.name,
                          "set " +
                              std::to_string(v.descriptor_set) +
                              " binding " +
                              std::to_string(v.binding)});
      if (!used_bindings
               .insert({v.descriptor_set, v.binding})
               .second)
        issues.push_back({"DuplicateBinding", v.name,
                          "set " +
                              std::to_string(v.descriptor_set) +
                              " binding " +
                              std::to_string(v.binding)});
    }
    if (v.location >= 0 &&
        !used_locations.insert({v.storage_class, v.location})
             .second)
      issues.push_back({"DuplicateLocation", v.name,
                        std::string(spirv_storage_class_name(
                            v.storage_class)) +
                            " location " +
                            std::to_string(v.location)});
  }
  for (const ExpectedLocation& e : locations) {
    auto it = by_name.find(e.name);
    if (it == by_name.end()) {
      issues.push_back({"MissingVariable", e.name,
                        "declared location not in SPIR-V"});
      continue;
    }
    const std::uint32_t want_storage = e.input ? 1 : 3;
    if (it->second->storage_class != want_storage)
      issues.push_back(
          {"StorageClassMismatch", e.name,
           std::string("expected ") +
               (e.input ? "Input" : "Output") + " vs reflected " +
               spirv_storage_class_name(
                   it->second->storage_class)});
    if (it->second->location != e.location)
      issues.push_back(
          {"LocationMismatch", e.name,
           "declared location " + std::to_string(e.location) +
               " vs reflected " +
               std::to_string(it->second->location)});
  }
  return issues;
}

// ----------------------------------------------------------------
// Pipeline state data layer
// ----------------------------------------------------------------

enum class VertexAttrFormat {
  Float,
  Float2,
  Float3,
  Float4,
  Int,
  Int2,
  Int3,
  Int4,
  UInt4,
  UByte4Norm,
};

inline std::uint32_t vertex_attr_format_bytes(
    VertexAttrFormat f) {
  switch (f) {
    case VertexAttrFormat::Float:
    case VertexAttrFormat::Int:
    case VertexAttrFormat::UByte4Norm: return 4;
    case VertexAttrFormat::Float2:
    case VertexAttrFormat::Int2: return 8;
    case VertexAttrFormat::Float3:
    case VertexAttrFormat::Int3: return 12;
    case VertexAttrFormat::Float4:
    case VertexAttrFormat::Int4:
    case VertexAttrFormat::UInt4: return 16;
  }
  return 0;
}

inline const char* vertex_attr_format_name(VertexAttrFormat f) {
  switch (f) {
    case VertexAttrFormat::Float: return "Float";
    case VertexAttrFormat::Float2: return "Float2";
    case VertexAttrFormat::Float3: return "Float3";
    case VertexAttrFormat::Float4: return "Float4";
    case VertexAttrFormat::Int: return "Int";
    case VertexAttrFormat::Int2: return "Int2";
    case VertexAttrFormat::Int3: return "Int3";
    case VertexAttrFormat::Int4: return "Int4";
    case VertexAttrFormat::UInt4: return "UInt4";
    case VertexAttrFormat::UByte4Norm: return "UByte4Norm";
  }
  return "Unknown";
}

struct VertexLayoutAttribute {
  std::string name;
  std::uint32_t location = 0;
  VertexAttrFormat format = VertexAttrFormat::Float3;
  std::uint32_t offset = 0;  // filled by compute_vertex_layout
};

struct VertexLayoutResult {
  std::string error;  // empty = Ok; else named code
  std::string detail;
  std::uint32_t stride = 0;
  std::vector<VertexLayoutAttribute> attributes;
};

// Interleaved layout: attributes packed in declaration
// order, offsets 4-byte aligned (every format size is a
// multiple of 4, so this is tight packing), stride aligned
// up to 4. Limits follow Vulkan-guaranteed minima:
// 16 attributes, 2048-byte stride.
inline VertexLayoutResult compute_vertex_layout(
    std::vector<VertexLayoutAttribute> attrs) {
  VertexLayoutResult r;
  if (attrs.empty()) {
    r.error = "EmptyLayout";
    r.detail = "no vertex attributes";
    return r;
  }
  if (attrs.size() > 16) {
    r.error = "TooManyAttributes";
    r.detail = std::to_string(attrs.size()) +
               " attributes above Vulkan-guaranteed 16";
    return r;
  }
  std::set<std::string> names;
  std::set<std::uint32_t> locations;
  std::uint32_t offset = 0;
  for (VertexLayoutAttribute& a : attrs) {
    if (!names.insert(a.name).second) {
      r.error = "DuplicateAttributeName";
      r.detail = a.name;
      return r;
    }
    if (!locations.insert(a.location).second) {
      r.error = "DuplicateAttributeLocation";
      r.detail = a.name + " location " +
                 std::to_string(a.location);
      return r;
    }
    a.offset = offset;
    offset += vertex_attr_format_bytes(a.format);
  }
  r.stride = (offset + 3) & ~3u;
  if (r.stride > 2048) {
    r.error = "StrideTooLarge";
    r.detail = "stride " + std::to_string(r.stride) +
               " above Vulkan-guaranteed 2048";
    return r;
  }
  r.attributes = std::move(attrs);
  return r;
}

// Map generated vertex-shader attributes to a layout.
inline VertexLayoutResult vertex_layout_from_attributes(
    const std::vector<VertexAttributeDecl>& attrs) {
  std::vector<VertexLayoutAttribute> layout;
  for (const VertexAttributeDecl& a : attrs) {
    VertexAttrFormat f;
    if (a.type == "float") f = VertexAttrFormat::Float;
    else if (a.type == "vec2") f = VertexAttrFormat::Float2;
    else if (a.type == "vec3") f = VertexAttrFormat::Float3;
    else if (a.type == "vec4") f = VertexAttrFormat::Float4;
    else if (a.type == "ivec4") f = VertexAttrFormat::Int4;
    else if (a.type == "uvec4") f = VertexAttrFormat::UInt4;
    else {
      VertexLayoutResult r;
      r.error = "UnknownAttributeType";
      r.detail = a.name + " type " + a.type;
      return r;
    }
    layout.push_back({a.name, a.location, f, 0});
  }
  return compute_vertex_layout(std::move(layout));
}

enum class BlendFactor {
  Zero,
  One,
  SrcAlpha,
  OneMinusSrcAlpha,
  DstAlpha,
  OneMinusDstAlpha,
  SrcColor,
  OneMinusSrcColor,
};
enum class BlendOp { Add, Subtract, ReverseSubtract, Min, Max };
enum class CompareOp {
  Never,
  Less,
  Equal,
  LessOrEqual,
  Greater,
  NotEqual,
  GreaterOrEqual,
  Always,
};
enum class CullMode { None, Front, Back };
enum class FrontFace { CounterClockwise, Clockwise };
enum class PolygonMode { Fill, Line, Point };
enum class PrimitiveTopology {
  TriangleList,
  TriangleStrip,
  LineList,
  PointList,
};

struct BlendState {
  bool enabled = false;
  BlendFactor src_color = BlendFactor::SrcAlpha;
  BlendFactor dst_color = BlendFactor::OneMinusSrcAlpha;
  BlendOp color_op = BlendOp::Add;
  BlendFactor src_alpha = BlendFactor::One;
  BlendFactor dst_alpha = BlendFactor::OneMinusSrcAlpha;
  BlendOp alpha_op = BlendOp::Add;
  std::uint32_t color_write_mask = 0xF;  // RGBA bits
};

struct DepthState {
  bool test_enabled = true;
  bool write_enabled = true;
  CompareOp compare = CompareOp::Less;
};

struct RasterState {
  CullMode cull = CullMode::Back;
  FrontFace front = FrontFace::CounterClockwise;
  PolygonMode polygon = PolygonMode::Fill;
  float line_width = 1.0f;
  bool depth_clamp = false;
};

struct PipelineStateDesc {
  std::vector<VertexLayoutAttribute> vertex_attributes;
  BlendState blend;
  DepthState depth;
  RasterState raster;
  PrimitiveTopology topology = PrimitiveTopology::TriangleList;
  std::vector<FgFormat> color_formats;
  FgFormat depth_format = FgFormat::Undefined;
  std::uint32_t samples = 1;
};

struct PassAttachments {
  std::vector<FgFormat> color_formats;
  FgFormat depth_format = FgFormat::Undefined;
  std::uint32_t samples = 1;
};

// Derive pass attachments from frame-graph declarations:
// writes in ColorAttachment layout are color attachments
// (in declaration order), DepthAttachment is the depth
// attachment. Sample count must agree across attachments.
inline std::vector<LinkIssue> make_pass_attachments(
    const std::vector<FgResourceDecl>& resources,
    const FgPassDecl& pass, PassAttachments& out) {
  std::vector<LinkIssue> issues;
  out = PassAttachments{};
  std::map<std::string, const FgResourceDecl*> by_name;
  for (const FgResourceDecl& r : resources) by_name[r.name] = &r;
  bool have_samples = false;
  for (const FgAccess& w : pass.writes) {
    auto it = by_name.find(w.resource);
    if (it == by_name.end()) {
      issues.push_back(
          {"UnknownResource", w.resource, pass.name});
      continue;
    }
    const FgResourceDecl& res = *it->second;
    if (w.layout == FgLayout::ColorAttachment) {
      out.color_formats.push_back(res.format);
    } else if (w.layout == FgLayout::DepthAttachment) {
      if (out.depth_format != FgFormat::Undefined) {
        issues.push_back(
            {"MultipleDepthAttachments", w.resource, pass.name});
        continue;
      }
      out.depth_format = res.format;
    } else {
      continue;  // storage/transfer writes are not attachments
    }
    if (!have_samples) {
      out.samples = res.samples;
      have_samples = true;
    } else if (res.samples != out.samples) {
      issues.push_back({"AttachmentSampleMismatch", w.resource,
                        std::to_string(res.samples) + " vs " +
                            std::to_string(out.samples)});
    }
  }
  return issues;
}

// Validate a pipeline description against the attachments
// of the frame-graph pass it will run in. Format/sample
// mismatches are the classic silent-corruption class this
// catches before any RHI pipeline creation exists.
inline std::vector<LinkIssue> validate_pipeline_state(
    const PipelineStateDesc& desc,
    const PassAttachments& attachments) {
  std::vector<LinkIssue> issues;
  const VertexLayoutResult layout =
      compute_vertex_layout(desc.vertex_attributes);
  if (!layout.error.empty())
    issues.push_back({layout.error, "vertex_layout",
                      layout.detail});
  if (desc.samples != 1 && desc.samples != 2 &&
      desc.samples != 4 && desc.samples != 8)
    issues.push_back({"InvalidSampleCount", "pipeline",
                      std::to_string(desc.samples)});
  if (desc.color_formats.size() !=
      attachments.color_formats.size()) {
    issues.push_back(
        {"ColorAttachmentCountMismatch", "pipeline",
         "pipeline " +
             std::to_string(desc.color_formats.size()) +
             " vs pass " +
             std::to_string(attachments.color_formats.size())});
  } else {
    for (std::size_t i = 0; i < desc.color_formats.size();
         ++i)
      if (desc.color_formats[i] != attachments.color_formats[i])
        issues.push_back(
            {"ColorFormatMismatch",
             "color[" + std::to_string(i) + "]",
             std::string("pipeline ") +
                 fg_format_name(desc.color_formats[i]) +
                 " vs pass " +
                 fg_format_name(attachments.color_formats[i])});
  }
  if (desc.depth_format != attachments.depth_format)
    issues.push_back(
        {"DepthFormatMismatch", "pipeline",
         std::string("pipeline ") +
             fg_format_name(desc.depth_format) + " vs pass " +
             fg_format_name(attachments.depth_format)});
  if (desc.samples != attachments.samples)
    issues.push_back({"SampleCountMismatch", "pipeline",
                      "pipeline " +
                          std::to_string(desc.samples) +
                          " vs pass " +
                          std::to_string(attachments.samples)});
  if (desc.blend.enabled && attachments.color_formats.empty())
    issues.push_back({"BlendWithoutColorAttachment", "pipeline",
                      "blend enabled in a depth-only pass"});
  if (desc.depth.write_enabled &&
      attachments.depth_format == FgFormat::Undefined)
    issues.push_back({"DepthWriteWithoutAttachment", "pipeline",
                      "depth write with no depth attachment"});
  if (desc.blend.color_write_mask > 0xF)
    issues.push_back({"InvalidColorWriteMask", "pipeline",
                      std::to_string(desc.blend.color_write_mask)});
  if (!(desc.raster.line_width > 0.0f))
    issues.push_back({"InvalidLineWidth", "pipeline",
                      std::to_string(desc.raster.line_width)});
  return issues;
}

inline PipelineStateDesc opaque_pipeline_state(
    std::vector<VertexLayoutAttribute> attrs,
    std::vector<FgFormat> color_formats, FgFormat depth_format,
    std::uint32_t samples = 1) {
  PipelineStateDesc d;
  d.vertex_attributes = std::move(attrs);
  d.color_formats = std::move(color_formats);
  d.depth_format = depth_format;
  d.samples = samples;
  return d;  // blend off, depth test+write Less, cull back
}

inline PipelineStateDesc transparent_pipeline_state(
    std::vector<VertexLayoutAttribute> attrs,
    std::vector<FgFormat> color_formats, FgFormat depth_format,
    std::uint32_t samples = 1) {
  PipelineStateDesc d = opaque_pipeline_state(
      std::move(attrs), std::move(color_formats), depth_format,
      samples);
  d.blend.enabled = true;
  d.depth.write_enabled = false;
  d.raster.cull = CullMode::None;
  return d;
}

inline PipelineStateDesc shadow_pipeline_state(
    std::vector<VertexLayoutAttribute> attrs,
    FgFormat depth_format = FgFormat::D32_SFLOAT) {
  PipelineStateDesc d;
  d.vertex_attributes = std::move(attrs);
  d.depth_format = depth_format;
  d.raster.cull = CullMode::Front;  // reduce peter-panning
  return d;
}

// Deterministic text snapshot of a pipeline description
// (layout offsets/stride included) for diffing in tests
// and reports.
inline std::string pipeline_state_snapshot(
    const PipelineStateDesc& desc) {
  const VertexLayoutResult layout =
      compute_vertex_layout(desc.vertex_attributes);
  std::string s = "pipeline topology=";
  s += desc.topology == PrimitiveTopology::TriangleList
           ? "TriangleList"
           : desc.topology == PrimitiveTopology::TriangleStrip
                 ? "TriangleStrip"
                 : desc.topology == PrimitiveTopology::LineList
                       ? "LineList"
                       : "PointList";
  s += " samples=" + std::to_string(desc.samples);
  s += " stride=" + std::to_string(layout.stride);
  s += "\n";
  for (const VertexLayoutAttribute& a : layout.attributes)
    s += "  attr " + a.name + " loc=" +
         std::to_string(a.location) + " " +
         vertex_attr_format_name(a.format) + " offset=" +
         std::to_string(a.offset) + "\n";
  s += "  color=[";
  for (std::size_t i = 0; i < desc.color_formats.size(); ++i) {
    if (i) s += ",";
    s += fg_format_name(desc.color_formats[i]);
  }
  s += "] depth=";
  s += fg_format_name(desc.depth_format);
  s += desc.blend.enabled ? " blend=on" : " blend=off";
  s += desc.depth.test_enabled ? " depth_test=on"
                                : " depth_test=off";
  s += desc.depth.write_enabled ? " depth_write=on"
                                 : " depth_write=off";
  s += " cull=";
  s += desc.raster.cull == CullMode::Back    ? "Back"
       : desc.raster.cull == CullMode::Front ? "Front"
                                             : "None";
  s += "\n";
  return s;
}

}  // namespace wf::render
