// Frame graph planning + shader codegen tests (2026-12-25).
// CPU data layer only: no GPU allocation, no barrier
// execution, no shader execution. The generated example
// fragment shader is additionally compile-checked outside
// this suite with glslangValidator -V + spirv-val (see
// docs/reports/FRAME_GRAPH_SHADER_20261225.md). Real GPU
// NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "weftforge/render/frame_graph_plan.h"
#include "weftforge/render/shader_codegen.h"

using namespace wf::render;

namespace {
FgResourceDecl res(const char* name, FgFormat fmt = FgFormat::R8G8B8A8_UNORM,
                   float scale = 1.0f, bool external = false) {
  FgResourceDecl d;
  d.name = name;
  d.format = fmt;
  d.width_scale = scale;
  d.height_scale = scale;
  d.external = external;
  return d;
}
std::vector<std::string> pass_names(const FgPlan& p) {
  std::vector<std::string> out;
  for (const auto& pp : p.passes) out.push_back(pp.name);
  return out;
}
const FgResourcePlan* find_res(const FgPlan& p,
                               const std::string& name) {
  for (const auto& r : p.resources)
    if (r.name == name) return &r;
  return nullptr;
}
}  // namespace

TEST_CASE("example frame graph plan", "[frame_graph_plan]") {
  const FgPlan plan =
      build_example_frame_graph().compile(1920, 1080);
  REQUIRE(plan.error == FgError::Ok);
  REQUIRE(plan.warnings.empty());
  REQUIRE(pass_names(plan) ==
          std::vector<std::string>{
              "ShadowCSM", "DepthPrepass", "SSAO", "Opaque",
              "Sky", "Transparent", "BloomDown", "BloomUp",
              "PostProcess", "UIComposite"});
  REQUIRE(plan.culled_passes ==
          std::vector<std::string>{"DebugHistogram"});
  // Final present barrier for the external swapchain.
  REQUIRE(plan.final_barriers.size() == 1);
  REQUIRE(plan.final_barriers[0].resource == "swapchain");
  REQUIRE(plan.final_barriers[0].to == FgLayout::PresentSrc);
  // ao_half and bloom_half: same format/dims, disjoint
  // lifetimes -> one alias slot. hdr_color overlaps both
  // eras and must not share with either.
  const FgResourcePlan* ao = find_res(plan, "ao_half");
  const FgResourcePlan* bloom = find_res(plan, "bloom_half");
  const FgResourcePlan* hdr = find_res(plan, "hdr_color");
  REQUIRE(ao != nullptr);
  REQUIRE(bloom != nullptr);
  REQUIRE(hdr != nullptr);
  REQUIRE(ao->alias_slot >= 0);
  REQUIRE(ao->alias_slot == bloom->alias_slot);
  REQUIRE(hdr->alias_slot != ao->alias_slot);
  REQUIRE(ao->last_use < bloom->first_use);
  REQUIRE(plan.alias_slots.size() == 5);
  // Exact byte accounting (256B alignment).
  REQUIRE(find_res(plan, "shadow_cascade")->bytes ==
          2048ull * 2048 * 4);
  REQUIRE(hdr->bytes == 1920ull * 1080 * 8);
  REQUIRE(ao->bytes == 960ull * 540 * 8);
  REQUIRE(plan.transient_bytes_total == 58250240ull);
  REQUIRE(plan.aliased_total_bytes ==
          plan.transient_bytes_total - ao->bytes -
              find_res(plan, "histogram")->bytes);
  // Peak is at Opaque (shadow+depth+ao+hdr live); aliasing
  // does not cut this peak, only total allocation.
  REQUIRE(plan.peak_transient_bytes == 45807616ull);
  REQUIRE(plan.peak_aliased_bytes == plan.peak_transient_bytes);
  REQUIRE(plan.peak_transient_bytes <=
          plan.transient_bytes_total);
  // Barrier spot checks: shadow written as depth, read as
  // shader input at Opaque; hdr flips color->read->color.
  const FgPlannedPass& opaque = plan.passes[3];
  bool shadow_barrier = false;
  for (const auto& b : opaque.barriers_before)
    if (b.resource == "shadow_cascade" &&
        b.from == FgLayout::DepthAttachment &&
        b.to == FgLayout::ShaderReadOnly)
      shadow_barrier = true;
  REQUIRE(shadow_barrier);
  // Deterministic snapshot.
  const FgPlan again =
      build_example_frame_graph().compile(1920, 1080);
  REQUIRE(again.snapshot == plan.snapshot);
  REQUIRE(plan.snapshot.find("culled DebugHistogram") !=
          std::string::npos);
  REQUIRE(plan.snapshot.find("holds=ao_half,bloom_half") !=
          std::string::npos);
}

TEST_CASE("frame graph topo reorder and read-before-write",
          "[frame_graph_plan]") {
  FrameGraphPlan g;
  REQUIRE(g.add_resource(res("x")) == FgError::Ok);
  REQUIRE(g.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB,
                             1.0f, true)) == FgError::Ok);
  // Consumer declared before producer.
  REQUIRE(g.add_pass({"Consume",
                      {{"x", FgLayout::ShaderReadOnly}},
                      {{"swap", FgLayout::ColorAttachment}},
                      false}) == FgError::Ok);
  REQUIRE(g.add_pass({"Produce", {},
                      {{"x", FgLayout::ColorAttachment}},
                      false}) == FgError::Ok);
  const FgPlan plan = g.compile(64, 64);
  REQUIRE(plan.error == FgError::Ok);
  REQUIRE(pass_names(plan) ==
          std::vector<std::string>{"Produce", "Consume"});
  REQUIRE(plan.warnings.size() == 1);
  REQUIRE(plan.warnings[0].code == "ReadBeforeWrite");
  REQUIRE(plan.warnings[0].pass == "Consume");
  REQUIRE(plan.warnings[0].resource == "x");
}

TEST_CASE("frame graph cycle named", "[frame_graph_plan]") {
  FrameGraphPlan g;
  g.add_resource(res("a"));
  g.add_resource(res("b"));
  g.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB, 1.0f,
                     true));
  g.add_pass({"P", {{"b", FgLayout::ShaderReadOnly}},
              {{"a", FgLayout::ColorAttachment}}, false});
  g.add_pass({"Q", {{"a", FgLayout::ShaderReadOnly}},
              {{"b", FgLayout::ColorAttachment},
               {"swap", FgLayout::ColorAttachment}},
              false});
  const FgPlan plan = g.compile(64, 64);
  REQUIRE(plan.error == FgError::Cycle);
  REQUIRE(plan.error_detail.find('P') != std::string::npos);
  REQUIRE(plan.error_detail.find('Q') != std::string::npos);
}

TEST_CASE("frame graph culling transitive and side effect",
          "[frame_graph_plan]") {
  FrameGraphPlan g;
  g.add_resource(res("t1"));
  g.add_resource(res("t2"));
  g.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB, 1.0f,
                     true));
  g.add_pass({"Dead1", {}, {{"t1", FgLayout::ColorAttachment}},
              false});
  g.add_pass({"Dead2", {{"t1", FgLayout::ShaderReadOnly}},
              {{"t2", FgLayout::ColorAttachment}}, false});
  g.add_pass({"Capture", {{"t2", FgLayout::ShaderReadOnly}},
              {}, true});  // side effect keeps the chain
  g.add_pass({"Present", {},
              {{"swap", FgLayout::ColorAttachment}}, false});
  const FgPlan plan = g.compile(64, 64);
  REQUIRE(plan.error == FgError::Ok);
  REQUIRE(plan.culled_passes.empty());
  REQUIRE(plan.passes.size() == 4);

  FrameGraphPlan g2;
  g2.add_resource(res("t1"));
  g2.add_resource(res("t2"));
  g2.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB, 1.0f,
                      true));
  g2.add_pass({"Dead1", {}, {{"t1", FgLayout::ColorAttachment}},
               false});
  g2.add_pass({"Dead2", {{"t1", FgLayout::ShaderReadOnly}},
               {{"t2", FgLayout::ColorAttachment}}, false});
  g2.add_pass({"Present", {},
               {{"swap", FgLayout::ColorAttachment}}, false});
  const FgPlan plan2 = g2.compile(64, 64);
  REQUIRE(plan2.error == FgError::Ok);
  REQUIRE(plan2.culled_passes ==
          std::vector<std::string>{"Dead1", "Dead2"});
  REQUIRE(pass_names(plan2) ==
          std::vector<std::string>{"Present"});
  // Culled resources have no lifetime and no slot.
  REQUIRE(find_res(plan2, "t1")->first_use == -1);
  REQUIRE(find_res(plan2, "t1")->alias_slot == -1);
}

TEST_CASE("frame graph named refusals", "[frame_graph_plan]") {
  FrameGraphPlan g;
  REQUIRE(g.add_resource(res("x")) == FgError::Ok);
  REQUIRE(g.add_resource(res("x")) ==
          FgError::DuplicateResource);
  FgResourceDecl bad = res("bad");
  bad.samples = 3;
  REQUIRE(g.add_resource(bad) == FgError::InvalidDesc);
  bad = res("bad2");
  bad.width_scale = 0.0f;
  REQUIRE(g.add_resource(bad) == FgError::InvalidDesc);
  bad = res("bad3");
  bad.format = FgFormat::Undefined;
  REQUIRE(g.add_resource(bad) == FgError::InvalidDesc);
  REQUIRE(g.add_pass({"P", {{"nope", FgLayout::ShaderReadOnly}},
                      {}, false}) == FgError::UnknownResource);
  REQUIRE(g.add_pass({"P", {}, {}, false}) == FgError::Ok);
  REQUIRE(g.add_pass({"P", {}, {}, false}) ==
          FgError::DuplicatePass);
  // No root: nothing external, no side effect.
  const FgPlan plan = g.compile(64, 64);
  REQUIRE(plan.error == FgError::NoRootPass);
  REQUIRE(g.compile(0, 64).error == FgError::InvalidDesc);

  // Conflicting layouts for one resource inside a pass.
  FrameGraphPlan g2;
  g2.add_resource(res("x"));
  g2.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB, 1.0f,
                      true));
  g2.add_pass({"P", {{"x", FgLayout::ShaderReadOnly}},
               {{"x", FgLayout::ColorAttachment},
                {"swap", FgLayout::ColorAttachment}},
               false});
  REQUIRE(g2.compile(64, 64).error ==
          FgError::ConflictingLayoutInPass);
}

TEST_CASE("frame graph peak bytes exact small graph",
          "[frame_graph_plan]") {
  FrameGraphPlan g;
  g.add_resource(res("a"));                    // 100x100 RGBA8
  g.add_resource(res("b", FgFormat::R8G8B8A8_UNORM, 0.5f));
  g.add_resource(res("swap", FgFormat::B8G8R8A8_SRGB, 1.0f,
                     true));
  g.add_pass({"W", {}, {{"a", FgLayout::ColorAttachment},
                        {"b", FgLayout::ColorAttachment}},
              false});
  g.add_pass({"R",
              {{"a", FgLayout::ShaderReadOnly},
               {"b", FgLayout::ShaderReadOnly}},
              {{"swap", FgLayout::ColorAttachment}}, false});
  const FgPlan plan = g.compile(100, 100);
  REQUIRE(plan.error == FgError::Ok);
  // 100*100*4=40000 -> aligned 40192; 50*50*4=10000 -> 10240.
  REQUIRE(find_res(plan, "a")->bytes == 40192ull);
  REQUIRE(find_res(plan, "b")->bytes == 10240ull);
  REQUIRE(plan.peak_transient_bytes == 40192ull + 10240ull);
  // Overlapping lifetimes: different slots despite same
  // format family (dims differ here too).
  REQUIRE(find_res(plan, "a")->alias_slot !=
          find_res(plan, "b")->alias_slot);
}

TEST_CASE("material Rgb node cpu and type gate",
          "[frame_graph_plan][shader]") {
  MaterialGraph m;
  MatNode tex;
  tex.id = 1;
  tex.kind = MatNodeKind::TextureSample;
  tex.params.texture_name = "albedo";
  tex.params.pattern = MatTexPattern::Solid;
  tex.params.color_a = {0.2f, 0.4f, 0.6f, 0.8f};
  REQUIRE(m.add_node(tex) == MatError::Ok);
  MatNode rgb;
  rgb.id = 2;
  rgb.kind = MatNodeKind::Rgb;
  REQUIRE(m.add_node(rgb) == MatError::Ok);
  MatNode rough;
  rough.id = 3;
  rough.kind = MatNodeKind::Constant;
  rough.params.const_type = MatType::Scalar;
  rough.params.const_value = {0.5f, 0, 0, 0};
  REQUIRE(m.add_node(rough) == MatError::Ok);
  MatNode out;
  out.id = 4;
  out.kind = MatNodeKind::PbrOutput;
  REQUIRE(m.add_node(out) == MatError::Ok);
  REQUIRE(m.connect(1, 2, 0) == MatError::Ok);
  REQUIRE(m.connect(2, 4, 0) == MatError::Ok);
  REQUIRE(m.connect(3, 4, 1) == MatError::Ok);
  REQUIRE(m.validate() == MatError::Ok);
  const auto r = m.evaluate(MatEvalContext{});
  REQUIRE(r.error == MatError::Ok);
  REQUIRE(r.pbr.basecolor.x == 0.2f);
  REQUIRE(r.pbr.basecolor.y == 0.4f);
  REQUIRE(r.pbr.basecolor.z == 0.6f);
  const auto code = m.generate_glsl();
  REQUIRE(code.error == MatError::Ok);
  REQUIRE(code.code.find(".rgb") != std::string::npos);

  // Vec3 into Rgb is a named TypeMismatch, no truncation.
  MaterialGraph bad;
  MatNode c;
  c.id = 1;
  c.kind = MatNodeKind::Constant;
  c.params.const_type = MatType::Vec3;
  bad.add_node(c);
  MatNode rgb2;
  rgb2.id = 2;
  rgb2.kind = MatNodeKind::Rgb;
  bad.add_node(rgb2);
  MatNode out2;
  out2.id = 3;
  out2.kind = MatNodeKind::PbrOutput;
  bad.add_node(out2);
  MatNode rough2;
  rough2.id = 4;
  rough2.kind = MatNodeKind::Constant;
  rough2.params.const_type = MatType::Scalar;
  bad.add_node(rough2);
  bad.connect(1, 2, 0);
  bad.connect(2, 3, 0);
  bad.connect(4, 3, 1);
  REQUIRE(bad.validate() == MatError::TypeMismatch);
}

TEST_CASE("fragment codegen interface validation",
          "[frame_graph_plan][shader]") {
  const FragmentCodegenResult gen =
      generate_fragment_shader(build_example_material_graph());
  REQUIRE(gen.error == ShaderIfaceError::Ok);
  REQUIRE(gen.glsl.rfind("#version 450", 0) == 0);
  REQUIRE(gen.glsl.find("void main()") != std::string::npos);
  REQUIRE(gen.glsl.find("binding = 2) uniform sampler2D "
                        "u_tex_albedo") != std::string::npos);
  REQUIRE(validate_shader_interface(gen.interface, gen.glsl)
              .empty());
  // Deterministic.
  const FragmentCodegenResult gen2 =
      generate_fragment_shader(build_example_material_graph());
  REQUIRE(gen2.glsl == gen.glsl);

  auto has_issue = [](const std::vector<ShaderIfaceIssue>& v,
                      ShaderIfaceError e,
                      const std::string& name) {
    for (const auto& i : v)
      if (i.error == e && i.name == name) return true;
    return false;
  };
  {  // Drop a var from the interface.
    ShaderInterface iface = gen.interface;
    iface.vars.erase(
        std::remove_if(iface.vars.begin(), iface.vars.end(),
                       [](const ShaderVarDecl& v) {
                         return v.name == "u_sun_dir";
                       }),
        iface.vars.end());
    REQUIRE(has_issue(validate_shader_interface(iface, gen.glsl),
                      ShaderIfaceError::UndeclaredInInterface,
                      "u_sun_dir"));
  }
  {  // Wrong type in the interface.
    ShaderInterface iface = gen.interface;
    for (auto& v : iface.vars)
      if (v.name == "u_sun_color") v.type = "vec4";
    REQUIRE(has_issue(validate_shader_interface(iface, gen.glsl),
                      ShaderIfaceError::TypeMismatch,
                      "u_sun_color"));
  }
  {  // Interface var absent from the shader.
    ShaderInterface iface = gen.interface;
    iface.vars.push_back(
        {ShaderVarKind::Uniform, "float", "u_missing"});
    REQUIRE(has_issue(validate_shader_interface(iface, gen.glsl),
                      ShaderIfaceError::MissingDeclaration,
                      "u_missing"));
  }
  {  // Declared in both but never used in the body.
    ShaderInterface iface = gen.interface;
    iface.vars.push_back(
        {ShaderVarKind::Uniform, "sampler2D", "u_unused_tex"});
    const std::string glsl =
        gen.glsl +
        "\nlayout(set = 0, binding = 9) uniform sampler2D "
        "u_unused_tex;\n";
    REQUIRE(has_issue(validate_shader_interface(iface, glsl),
                      ShaderIfaceError::DeclaredUnused,
                      "u_unused_tex"));
  }
  {  // Duplicate interface var.
    ShaderInterface iface = gen.interface;
    iface.vars.push_back(iface.vars.front());
    REQUIRE(has_issue(validate_shader_interface(iface, gen.glsl),
                      ShaderIfaceError::DuplicateVar,
                      iface.vars.front().name));
  }
  {  // Invalid material graph is refused by name.
    MaterialGraph empty;
    const FragmentCodegenResult bad =
        generate_fragment_shader(empty);
    REQUIRE(bad.error == ShaderIfaceError::MaterialInvalid);
    REQUIRE(bad.glsl.empty());
  }
}
