// Vertex/compute shader codegen + SPIR-V reflection +
// pipeline-state tests (2026-12-25). CPU data layer only:
// generated GLSL is compile-checked outside this suite
// with glslangValidator -V + spirv-val and reflected back
// with tools/shader_stages_demo.cpp (evidence in
// docs/reports/shader-stages-20261225/). SPIR-V modules
// here are hand-built word streams. Real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/render/shader_stages.h"

using namespace wf::render;

namespace {

bool has_code(const std::vector<LinkIssue>& issues,
              const char* code) {
  for (const LinkIssue& i : issues)
    if (i.code == code) return true;
  return false;
}

std::uint32_t pack4(const char* s) {
  std::uint32_t w = 0;
  for (int i = 0; i < 4 && s[i]; ++i)
    w |= static_cast<std::uint32_t>(
             static_cast<unsigned char>(s[i]))
         << (8 * i);
  return w;
}

// Hand-built minimal vertex module:
//   in vec3 a_position @0, out vec2 v_uv @0,
//   uniform WfDrawUniforms { float } set 0 binding 0.
std::vector<std::uint32_t> synthetic_module() {
  std::vector<std::uint32_t> w = {
      0x07230203u, 0x00010300u, 0, 20, 0,  // header, SPIR-V 1.3
      // OpName 4 "main"
      (4u << 16) | 5, 4, pack4("main"), 0,
      // OpName 10 "a_position"
      (5u << 16) | 5, 10, pack4("a_po"), pack4("siti"),
      pack4("on"),
      // OpName 11 "v_uv"
      (4u << 16) | 5, 11, pack4("v_uv"), 0,
      // OpName 12 "WfDrawUniforms"
      (6u << 16) | 5, 12, pack4("WfDr"), pack4("awUn"),
      pack4("ifor"), pack4("ms"),
      // OpEntryPoint Vertex 4 "main" interface 10 11 13
      (8u << 16) | 15, 0, 4, pack4("main"), 0, 10, 11, 13,
      // OpDecorate 10 Location 0
      (4u << 16) | 71, 10, 30, 0,
      // OpDecorate 11 Location 0
      (4u << 16) | 71, 11, 30, 0,
      // OpDecorate 12 Block
      (3u << 16) | 71, 12, 2,
      // OpDecorate 13 DescriptorSet 0 / Binding 0
      (4u << 16) | 71, 13, 34, 0,
      (4u << 16) | 71, 13, 33, 0,
      // OpTypeFloat 1 32
      (3u << 16) | 22, 1, 32,
      // OpTypeVector 2 (float) 3 ; 3 (float) 2
      (4u << 16) | 23, 2, 1, 3,
      (4u << 16) | 23, 3, 1, 2,
      // OpTypePointer 5 Input 2 ; 6 Output 3 ; 14 Uniform 12
      (4u << 16) | 32, 5, 1, 2,
      (4u << 16) | 32, 6, 3, 3,
      // OpTypeStruct 12 { float }
      (3u << 16) | 30, 12, 1,
      (4u << 16) | 32, 14, 2, 12,
      // OpVariable 5 10 Input ; 6 11 Output ; 14 13 Uniform
      (4u << 16) | 59, 5, 10, 1,
      (4u << 16) | 59, 6, 11, 3,
      (4u << 16) | 59, 14, 13, 2,
  };
  return w;
}

const SpirvVariable* find_var(const SpirvReflection& r,
                              const std::string& name) {
  for (const SpirvVariable& v : r.variables)
    if (v.name == name) return &v;
  return nullptr;
}

}  // namespace

TEST_CASE("vertex shader default pairs with opaque fragment",
          "[shader_stages]") {
  const VertexCodegenResult v =
      generate_vertex_shader(VertexShaderOptions{});
  REQUIRE(v.error == StageCodegenError::Ok);
  REQUIRE(v.attributes.size() == 3);
  REQUIRE(v.attributes[0].name == "a_position");
  REQUIRE(v.attributes[0].location == 0);
  REQUIRE(v.attributes[1].name == "a_normal");
  REQUIRE(v.attributes[2].name == "a_uv");
  REQUIRE(v.attributes[2].type == "vec2");
  REQUIRE(v.varyings.size() == 5);  // + v_shadow_coord
  REQUIRE(v.varyings[4].name == "v_shadow_coord");
  REQUIRE(v.varyings[4].location == 4);
  REQUIRE(v.bindings.size() == 1);
  REQUIRE(v.bindings[0].name == "WfDrawUniforms");
  REQUIRE(validate_shader_interface(v.interface, v.glsl)
              .empty());
  REQUIRE(validate_varying_link(v.varyings,
                                opaque_fragment_varyings())
              .empty());
  REQUIRE(v.glsl.find("gl_Position = u_view_proj * world_pos;") !=
          std::string::npos);
  // Deterministic generation.
  REQUIRE(generate_vertex_shader(VertexShaderOptions{}).glsl ==
          v.glsl);

  VertexShaderOptions bare;
  bare.normal = false;
  bare.uv = false;
  bare.shadow_coords = false;
  const VertexCodegenResult b = generate_vertex_shader(bare);
  REQUIRE(b.attributes.size() == 1);
  REQUIRE(b.varyings.size() == 4);
  REQUIRE(b.glsl.find("v_uv = vec2(0.0);") !=
          std::string::npos);
  REQUIRE(b.glsl.find("u_shadow_view_proj") ==
          std::string::npos);
  REQUIRE(validate_shader_interface(b.interface, b.glsl)
              .empty());
  REQUIRE(validate_varying_link(b.varyings,
                                opaque_fragment_varyings())
              .empty());
}

TEST_CASE("vertex skinning uniform vs storage buffer",
          "[shader_stages]") {
  VertexShaderOptions o;
  o.tangent = true;
  o.skinning = true;
  const VertexCodegenResult uni = generate_vertex_shader(o);
  REQUIRE(uni.error == StageCodegenError::Ok);
  REQUIRE(uni.attributes.size() == 6);
  REQUIRE(uni.attributes[4].name == "a_joints");
  REQUIRE(uni.attributes[4].type == "ivec4");
  REQUIRE(uni.attributes[4].location == 4);
  REQUIRE(uni.attributes[5].name == "a_weights");
  REQUIRE(uni.bindings.size() == 2);
  REQUIRE(uni.bindings[1].name == "WfSkinPalette");
  REQUIRE(uni.bindings[1].descriptor_set == 0);
  REQUIRE(uni.bindings[1].binding == 1);
  REQUIRE(uni.glsl.find("mat4 u_bone_palette[64];") !=
          std::string::npos);
  REQUIRE(uni.glsl.find("u_bone_palette[a_joints.w]") !=
          std::string::npos);
  REQUIRE(validate_shader_interface(uni.interface, uni.glsl)
              .empty());

  o.skinning_source = SkinningSource::StorageBuffer;
  const VertexCodegenResult ssbo = generate_vertex_shader(o);
  REQUIRE(ssbo.bindings[1].descriptor_set == 1);
  REQUIRE(ssbo.bindings[1].binding == 0);
  REQUIRE(ssbo.glsl.find("readonly buffer WfSkinPalette") !=
          std::string::npos);
  REQUIRE(ssbo.glsl.find("mat4 u_bone_palette[];") !=
          std::string::npos);
  REQUIRE(validate_shader_interface(ssbo.interface, ssbo.glsl)
              .empty());

  o.skinning_source = SkinningSource::UniformArray;
  o.max_bones = 0;
  REQUIRE(generate_vertex_shader(o).error ==
          StageCodegenError::InvalidBoneCount);
  o.max_bones = 257;
  REQUIRE(generate_vertex_shader(o).error ==
          StageCodegenError::InvalidBoneCount);
  o.max_bones = 256;
  REQUIRE(generate_vertex_shader(o).error ==
          StageCodegenError::Ok);
}

TEST_CASE("varying link rejection battery", "[shader_stages]") {
  const std::vector<VaryingDecl> vs = opaque_fragment_varyings();
  REQUIRE(validate_varying_link(vs, vs).empty());
  // Extra vertex output is legal.
  std::vector<VaryingDecl> vs_extra = vs;
  vs_extra.push_back({"v_shadow_coord", "vec4", 4});
  REQUIRE(validate_varying_link(vs_extra, vs).empty());

  std::vector<VaryingDecl> fs = vs;
  fs.push_back({"v_color", "vec4", 5});
  REQUIRE(has_code(validate_varying_link(vs, fs),
                   "MissingVarying"));
  fs = vs;
  fs[0].type = "vec3";
  REQUIRE(has_code(validate_varying_link(vs, fs),
                   "VaryingTypeMismatch"));
  fs = vs;
  fs[1].location = 7;
  REQUIRE(has_code(validate_varying_link(vs, fs),
                   "VaryingLocationMismatch"));
  fs = vs;
  fs.push_back(vs[0]);
  REQUIRE(has_code(validate_varying_link(vs, fs),
                   "DuplicateVarying"));
  // Generated fragment input declarations carry locations.
  const std::string decls = generate_varying_inputs(vs);
  REQUIRE(decls.find("layout(location = 3) in vec3 "
                     "v_world_pos;") != std::string::npos);
}

TEST_CASE("compute kernels generate and validate",
          "[shader_stages]") {
  const ComputeKernelKind kinds[] = {
      ComputeKernelKind::VegetationWind,
      ComputeKernelKind::ParticleIntegrate,
      ComputeKernelKind::HeightfieldNormals};
  for (ComputeKernelKind kind : kinds) {
    ComputeShaderOptions o;
    o.kind = kind;
    if (kind == ComputeKernelKind::HeightfieldNormals) {
      o.local_size_x = 16;
      o.local_size_y = 16;
    }
    const ComputeCodegenResult c = generate_compute_shader(o);
    REQUIRE(c.error == StageCodegenError::Ok);
    REQUIRE(validate_shader_interface(c.interface, c.glsl)
                .empty());
    REQUIRE(c.glsl.find("#version 450") == 0);
    REQUIRE(generate_compute_shader(o).glsl == c.glsl);
  }
  ComputeShaderOptions wind;
  const ComputeCodegenResult w = generate_compute_shader(wind);
  REQUIRE(w.bindings.size() == 2);
  REQUIRE(w.bindings[0].name == "InstanceBuffer");
  REQUIRE(w.glsl.find("local_size_x = 64") !=
          std::string::npos);
  REQUIRE(w.glsl.find("instances.length()") !=
          std::string::npos);

  ComputeShaderOptions bad;
  bad.local_size_x = 0;
  REQUIRE(generate_compute_shader(bad).error ==
          StageCodegenError::InvalidWorkgroupSize);
  bad.local_size_x = 2048;
  REQUIRE(generate_compute_shader(bad).error ==
          StageCodegenError::InvalidWorkgroupSize);
  bad.local_size_x = 32;
  bad.local_size_y = 64;  // product 2048 > 1024
  REQUIRE(generate_compute_shader(bad).error ==
          StageCodegenError::InvalidWorkgroupSize);
  bad.local_size_y = 32;  // product exactly 1024
  REQUIRE(generate_compute_shader(bad).error ==
          StageCodegenError::Ok);
}

TEST_CASE("spirv reflection synthetic module",
          "[shader_stages]") {
  const SpirvReflection r = parse_spirv(synthetic_module());
  REQUIRE(r.error == SpirvError::Ok);
  REQUIRE(r.version_major == 1);
  REQUIRE(r.version_minor == 3);
  REQUIRE(r.entry_point == "main");
  REQUIRE(r.execution_model == 0);
  REQUIRE(r.entry_interface_ids.size() == 3);
  REQUIRE(r.variables.size() == 3);
  const SpirvVariable* pos = find_var(r, "a_position");
  REQUIRE(pos != nullptr);
  REQUIRE(pos->type_name == "vec3");
  REQUIRE(pos->storage_class == 1);
  REQUIRE(pos->location == 0);
  REQUIRE_FALSE(pos->builtin);
  const SpirvVariable* uv = find_var(r, "v_uv");
  REQUIRE(uv != nullptr);
  REQUIRE(uv->type_name == "vec2");
  REQUIRE(uv->storage_class == 3);
  // Block variable has no OpName of its own in glslang
  // output; the struct name must surface.
  const SpirvVariable* uni = find_var(r, "WfDrawUniforms");
  REQUIRE(uni != nullptr);
  REQUIRE(uni->descriptor_set == 0);
  REQUIRE(uni->binding == 0);
  REQUIRE_FALSE(uni->is_buffer_block);

  const std::vector<DescriptorBindingDecl> bindings = {
      {"WfDrawUniforms", 0, 0}};
  const std::vector<ExpectedLocation> locations = {
      {"a_position", 0, true}, {"v_uv", 0, false}};
  REQUIRE(reconcile_spirv(r, bindings, locations).empty());
}

TEST_CASE("spirv reflection rejection battery",
          "[shader_stages]") {
  REQUIRE(parse_spirv({}).error == SpirvError::TooSmall);
  REQUIRE(parse_spirv({0x07230203u, 0x00010000u}).error ==
          SpirvError::TooSmall);
  std::vector<std::uint32_t> w = synthetic_module();
  w[0] = 0xDEADBEEFu;
  REQUIRE(parse_spirv(w).error == SpirvError::BadMagic);
  w[0] = 0x03022307u;
  REQUIRE(parse_spirv(w).error ==
          SpirvError::ByteSwappedMagic);
  w = synthetic_module();
  w.resize(w.size() - 2);  // cut last OpVariable short
  REQUIRE(parse_spirv(w).error ==
          SpirvError::TruncatedInstruction);
  w = synthetic_module();
  w[5] = 5;  // word count 0
  REQUIRE(parse_spirv(w).error == SpirvError::BadWordCount);
  // Header only: no entry point.
  REQUIRE(parse_spirv({0x07230203u, 0x00010000u, 0, 1, 0})
              .error == SpirvError::MissingEntryPoint);
  // Entry name without terminator.
  w = {0x07230203u, 0x00010000u, 0, 8, 0,
       (4u << 16) | 15, 0, 4, pack4("main")};
  REQUIRE(parse_spirv(w).error ==
          SpirvError::BadStringLiteral);
  // Byte-size guard.
  REQUIRE(parse_spirv_bytes({1, 2, 3}).error ==
          SpirvError::BadByteSize);
  // Byte round-trip of the synthetic module.
  const std::vector<std::uint32_t> words = synthetic_module();
  std::vector<std::uint8_t> bytes;
  for (std::uint32_t word : words)
    for (int b = 0; b < 4; ++b)
      bytes.push_back(
          static_cast<std::uint8_t>((word >> (8 * b)) & 0xFF));
  const SpirvReflection r = parse_spirv_bytes(bytes);
  REQUIRE(r.error == SpirvError::Ok);
  REQUIRE(r.variables.size() == 3);
}

TEST_CASE("spirv reconcile mismatch battery",
          "[shader_stages]") {
  const SpirvReflection r = parse_spirv(synthetic_module());
  REQUIRE(has_code(reconcile_spirv(r, {{"WfDrawUniforms", 1, 0}},
                                   {}),
                   "DescriptorSetMismatch"));
  REQUIRE(has_code(reconcile_spirv(r, {{"WfDrawUniforms", 0, 3}},
                                   {}),
                   "BindingMismatch"));
  REQUIRE(has_code(reconcile_spirv(r, {{"Nope", 0, 0}}, {}),
                   "MissingVariable"));
  REQUIRE(has_code(reconcile_spirv(r, {}, {}),
                   "UnexpectedBinding"));
  REQUIRE(has_code(
      reconcile_spirv(r, {}, {{"a_position", 2, true}}),
      "LocationMismatch"));
  REQUIRE(has_code(
      reconcile_spirv(r, {}, {{"a_position", 0, false}}),
      "StorageClassMismatch"));

  // Second uniform variable sharing set 0 binding 0.
  std::vector<std::uint32_t> w = synthetic_module();
  const std::uint32_t extra[] = {
      (4u << 16) | 5, 15, pack4("othe"), pack4("r"),
      (4u << 16) | 71, 15, 34, 0,
      (4u << 16) | 71, 15, 33, 0,
      (4u << 16) | 59, 14, 15, 2,
  };
  w.insert(w.end(), extra, extra + 16);
  const SpirvReflection dup = parse_spirv(w);
  REQUIRE(dup.error == SpirvError::Ok);
  const std::vector<LinkIssue> issues = reconcile_spirv(
      dup, {{"WfDrawUniforms", 0, 0}, {"other", 0, 0}}, {});
  REQUIRE(has_code(issues, "DuplicateBinding"));
}

TEST_CASE("vertex layout stride and offsets", "[shader_stages]") {
  VertexShaderOptions o;
  o.tangent = true;
  o.skinning = true;
  const VertexCodegenResult v = generate_vertex_shader(o);
  const VertexLayoutResult layout =
      vertex_layout_from_attributes(v.attributes);
  REQUIRE(layout.error.empty());
  // pos12 + normal12 + uv8 + tangent16 + joints16 +
  // weights16 = 80, tightly packed.
  REQUIRE(layout.stride == 80);
  REQUIRE(layout.attributes[0].offset == 0);
  REQUIRE(layout.attributes[1].offset == 12);
  REQUIRE(layout.attributes[2].offset == 24);
  REQUIRE(layout.attributes[3].offset == 32);
  REQUIRE(layout.attributes[4].offset == 48);
  REQUIRE(layout.attributes[4].format == VertexAttrFormat::Int4);
  REQUIRE(layout.attributes[5].offset == 64);

  REQUIRE(compute_vertex_layout({}).error == "EmptyLayout");
  REQUIRE(compute_vertex_layout({{"a", 0,
                                  VertexAttrFormat::Float3, 0},
                                 {"a", 1,
                                  VertexAttrFormat::Float3, 0}})
              .error == "DuplicateAttributeName");
  REQUIRE(compute_vertex_layout({{"a", 0,
                                  VertexAttrFormat::Float3, 0},
                                 {"b", 0,
                                  VertexAttrFormat::Float3, 0}})
              .error == "DuplicateAttributeLocation");
  std::vector<VertexLayoutAttribute> many;
  for (std::uint32_t i = 0; i < 17; ++i)
    many.push_back(
        {"a" + std::to_string(i), i, VertexAttrFormat::Float, 0});
  REQUIRE(compute_vertex_layout(many).error ==
          "TooManyAttributes");
  REQUIRE(vertex_layout_from_attributes(
              {{"a_x", "mat4", 0}})
              .error == "UnknownAttributeType");
}

TEST_CASE("pipeline state against frame graph pass",
          "[shader_stages]") {
  std::vector<FgResourceDecl> resources;
  FgResourceDecl hdr;
  hdr.name = "hdr_color";
  hdr.kind = FgResourceKind::Color;
  hdr.format = FgFormat::R16G16B16A16_SFLOAT;
  resources.push_back(hdr);
  FgResourceDecl depth;
  depth.name = "depth";
  depth.kind = FgResourceKind::Depth;
  depth.format = FgFormat::D32_SFLOAT;
  resources.push_back(depth);
  FgResourceDecl shadow;
  shadow.name = "shadow_cascade";
  shadow.kind = FgResourceKind::Shadow;
  shadow.format = FgFormat::D32_SFLOAT;
  shadow.fixed_width = 2048;
  shadow.fixed_height = 2048;
  resources.push_back(shadow);

  const FgPassDecl opaque{
      "Opaque",
      {{"shadow_cascade", FgLayout::ShaderReadOnly}},
      {{"hdr_color", FgLayout::ColorAttachment},
       {"depth", FgLayout::DepthAttachment}},
      false};
  PassAttachments att;
  REQUIRE(make_pass_attachments(resources, opaque, att).empty());
  REQUIRE(att.color_formats.size() == 1);
  REQUIRE(att.color_formats[0] ==
          FgFormat::R16G16B16A16_SFLOAT);
  REQUIRE(att.depth_format == FgFormat::D32_SFLOAT);
  REQUIRE(att.samples == 1);

  const VertexLayoutResult layout = vertex_layout_from_attributes(
      generate_vertex_shader(VertexShaderOptions{}).attributes);
  const PipelineStateDesc good = opaque_pipeline_state(
      layout.attributes, att.color_formats, att.depth_format);
  REQUIRE(validate_pipeline_state(good, att).empty());

  PipelineStateDesc wrong = good;
  wrong.color_formats = {FgFormat::R8G8B8A8_UNORM};
  REQUIRE(has_code(validate_pipeline_state(wrong, att),
                   "ColorFormatMismatch"));
  wrong = good;
  wrong.color_formats.clear();
  REQUIRE(has_code(validate_pipeline_state(wrong, att),
                   "ColorAttachmentCountMismatch"));
  wrong = good;
  wrong.depth_format = FgFormat::Undefined;
  REQUIRE(has_code(validate_pipeline_state(wrong, att),
                   "DepthFormatMismatch"));
  wrong = good;
  wrong.samples = 4;
  REQUIRE(has_code(validate_pipeline_state(wrong, att),
                   "SampleCountMismatch"));
  wrong = good;
  wrong.samples = 3;
  REQUIRE(has_code(validate_pipeline_state(wrong, att),
                   "InvalidSampleCount"));

  // Depth-only shadow pass: blend and color are illegal,
  // shadow preset is legal.
  const FgPassDecl shadow_pass{
      "ShadowCSM",
      {},
      {{"shadow_cascade", FgLayout::DepthAttachment}},
      false};
  PassAttachments satt;
  REQUIRE(make_pass_attachments(resources, shadow_pass, satt)
              .empty());
  REQUIRE(satt.color_formats.empty());
  const PipelineStateDesc shadow_pipe =
      shadow_pipeline_state(layout.attributes);
  REQUIRE(validate_pipeline_state(shadow_pipe, satt).empty());
  const PipelineStateDesc transparent = transparent_pipeline_state(
      layout.attributes, {}, FgFormat::D32_SFLOAT);
  REQUIRE(has_code(validate_pipeline_state(transparent, satt),
                   "BlendWithoutColorAttachment"));

  // Attachment derivation failures.
  const FgPassDecl unknown{
      "Bad", {}, {{"nope", FgLayout::ColorAttachment}}, false};
  PassAttachments uatt;
  REQUIRE(has_code(make_pass_attachments(resources, unknown,
                                         uatt),
                   "UnknownResource"));
  const FgPassDecl two_depth{
      "Bad2",
      {},
      {{"depth", FgLayout::DepthAttachment},
       {"shadow_cascade", FgLayout::DepthAttachment}},
      false};
  REQUIRE(has_code(make_pass_attachments(resources, two_depth,
                                         uatt),
                   "MultipleDepthAttachments"));
  resources[0].samples = 4;  // hdr 4x vs depth 1x
  REQUIRE(has_code(make_pass_attachments(resources, opaque, att),
                   "AttachmentSampleMismatch"));
}

TEST_CASE("pipeline presets and snapshot", "[shader_stages]") {
  const VertexLayoutResult layout = vertex_layout_from_attributes(
      generate_vertex_shader(VertexShaderOptions{}).attributes);
  const PipelineStateDesc opaque = opaque_pipeline_state(
      layout.attributes, {FgFormat::R16G16B16A16_SFLOAT},
      FgFormat::D32_SFLOAT);
  const PipelineStateDesc transparent =
      transparent_pipeline_state(
          layout.attributes, {FgFormat::R16G16B16A16_SFLOAT},
          FgFormat::D32_SFLOAT);
  REQUIRE_FALSE(opaque.blend.enabled);
  REQUIRE(opaque.depth.write_enabled);
  REQUIRE(transparent.blend.enabled);
  REQUIRE_FALSE(transparent.depth.write_enabled);
  REQUIRE(transparent.raster.cull == CullMode::None);
  const std::string snap = pipeline_state_snapshot(opaque);
  REQUIRE(snap == pipeline_state_snapshot(opaque));
  REQUIRE(snap.find("stride=32") != std::string::npos);
  REQUIRE(snap.find("attr a_uv loc=2 Float2 offset=24") !=
          std::string::npos);
  REQUIRE(snap.find("depth=D32_SFLOAT") != std::string::npos);
  REQUIRE(snap != pipeline_state_snapshot(transparent));
}

TEST_CASE("descriptor set placement and cross-stage conflict",
          "[shader_stages]") {
  // Defaults collide: vertex WfDrawUniforms and fragment
  // WfFrameUniforms both claim set 0 binding 0. The Vulkan
  // offscreen probe (2026-12-25) found this by trying to
  // build one pipeline from both generated stages.
  VertexShaderOptions vo;
  vo.tangent = true;
  vo.skinning = true;
  vo.skinning_source = SkinningSource::StorageBuffer;
  const VertexCodegenResult vert = generate_vertex_shader(vo);
  REQUIRE(vert.error == StageCodegenError::Ok);
  const auto conflict = validate_descriptor_compatibility(
      vert.bindings, opaque_fragment_bindings());
  REQUIRE(conflict.size() == 1);
  REQUIRE(has_code(conflict, "DescriptorConflict"));
  REQUIRE(conflict[0].name == "WfDrawUniforms/WfFrameUniforms");

  // Moving the fragment to set 2 (vertex draw set 0, SSBO
  // palette set 1) resolves it and rewrites every layout.
  FragmentShaderOptions fo;
  fo.descriptor_set = 2;
  const FragmentCodegenResult frag = generate_fragment_shader(
      build_example_material_graph(), fo);
  REQUIRE(frag.error == ShaderIfaceError::Ok);
  REQUIRE(frag.glsl.find("layout(set = 2, binding = 0) uniform "
                         "WfFrameUniforms") !=
          std::string::npos);
  REQUIRE(frag.glsl.find("layout(set = 2, binding = 1) uniform "
                         "sampler2D u_shadow_map") !=
          std::string::npos);
  REQUIRE(frag.glsl.find("layout(set = 2, binding = 2) uniform "
                         "sampler2D u_tex_albedo") !=
          std::string::npos);
  REQUIRE(frag.glsl.find("set = 0") == std::string::npos);
  REQUIRE(validate_descriptor_compatibility(
              vert.bindings, opaque_fragment_bindings(2))
              .empty());

  // Default fragment output is unchanged (set 0 everywhere).
  const FragmentCodegenResult frag0 = generate_fragment_shader(
      build_example_material_graph());
  REQUIRE(frag0.glsl.find("layout(set = 0, binding = 0) uniform "
                          "WfFrameUniforms") !=
          std::string::npos);

  // Vertex set placement: draw uniforms at the chosen set,
  // SSBO palette one set above, uniform palette binding 1.
  VertexShaderOptions vo3 = vo;
  vo3.descriptor_set = 3;
  const VertexCodegenResult vert3 = generate_vertex_shader(vo3);
  REQUIRE(vert3.bindings.size() == 2);
  REQUIRE(vert3.bindings[0].descriptor_set == 3);
  REQUIRE(vert3.bindings[1].descriptor_set == 4);
  REQUIRE(vert3.glsl.find("layout(set = 3, binding = 0) uniform "
                          "WfDrawUniforms") !=
          std::string::npos);
  REQUIRE(vert3.glsl.find("layout(set = 4, binding = 0) "
                          "readonly buffer WfSkinPalette") !=
          std::string::npos);
  VertexShaderOptions vou = vo;
  vou.skinning_source = SkinningSource::UniformArray;
  vou.descriptor_set = 5;
  const VertexCodegenResult vertu = generate_vertex_shader(vou);
  REQUIRE(vertu.bindings[1].descriptor_set == 5);
  REQUIRE(vertu.bindings[1].binding == 1);
  REQUIRE(vertu.glsl.find("layout(set = 5, binding = 1) uniform "
                          "WfSkinPalette") !=
          std::string::npos);

  // Same name at the same slot across stages is legal.
  REQUIRE(validate_descriptor_compatibility(
              {{"WfFrameUniforms", 0, 0}},
              {{"WfFrameUniforms", 0, 0}})
              .empty());
}
