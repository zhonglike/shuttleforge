// Material graph CPU data-layer tests (2026-12-25).
// Typed graph + CPU reference evaluator + GLSL-style code
// text skeleton; generated code is not compiled and no
// real texture/GPU is involved. Real GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>

#include "weftforge/render/material_graph.h"

using namespace wf;
using namespace wf::render;

namespace {
MatNode node(std::uint32_t id, MatNodeKind kind) {
  MatNode n;
  n.id = id;
  n.kind = kind;
  return n;
}
MatNode constant(std::uint32_t id, MatType type,
                 std::array<float, 4> v) {
  MatNode n = node(id, MatNodeKind::Constant);
  n.params.const_type = type;
  n.params.const_value = v;
  return n;
}
bool near(float a, float b, float eps = 1e-5f) {
  return std::abs(a - b) <= eps;
}
}  // namespace

TEST_CASE("material vec3 times vec4 rejected", "[material]") {
  // No silent truncation: Vec3 * Vec4 is a TypeMismatch.
  MaterialGraph g;
  REQUIRE(g.add_node(constant(1, MatType::Vec3, {1, 0, 0, 0})) ==
          MatError::Ok);
  auto tex = node(2, MatNodeKind::TextureSample);
  tex.params.texture_name = "albedo";
  REQUIRE(g.add_node(tex) == MatError::Ok);
  REQUIRE(g.add_node(node(3, MatNodeKind::Multiply)) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(4, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(5, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(g.connect(1, 3, 0) == MatError::Ok);
  REQUIRE(g.connect(2, 3, 1) == MatError::Ok);
  REQUIRE(g.connect(3, 5, 0) == MatError::Ok);
  REQUIRE(g.connect(4, 5, 1) == MatError::Ok);
  REQUIRE(g.validate() == MatError::TypeMismatch);
}

TEST_CASE("material graph evaluation with broadcast",
          "[material]") {
  MaterialGraph g;
  REQUIRE(g.add_node(constant(1, MatType::Vec3, {1, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(2, MatType::Vec3, {0, 0, 1, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(3, MatType::Scalar, {0.25f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(4, MatNodeKind::Mix)) == MatError::Ok);
  REQUIRE(g.add_node(constant(5, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(6, MatNodeKind::Multiply)) ==
          MatError::Ok);
  auto tex = node(7, MatNodeKind::TextureSample);
  tex.params.texture_name = "albedo";
  tex.params.pattern = MatTexPattern::Checker;
  tex.params.checker_cells = 2.0f;
  tex.params.color_a = {0.2f, 0.4f, 0.6f, 1};
  tex.params.color_b = {0.9f, 0.9f, 0.9f, 1};
  REQUIRE(g.add_node(tex) == MatError::Ok);
  REQUIRE(g.add_node(constant(8, MatType::Scalar, {0.9f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(9, MatType::Scalar, {0, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(10, MatType::Scalar, {0.8f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(11, MatNodeKind::Clamp)) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(12, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(13, MatType::Scalar, {2, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(14, MatNodeKind::Power)) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(15, MatNodeKind::Fresnel)) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(16, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(g.connect(1, 4, 0) == MatError::Ok);
  REQUIRE(g.connect(2, 4, 1) == MatError::Ok);
  REQUIRE(g.connect(3, 4, 2) == MatError::Ok);
  REQUIRE(g.connect(4, 6, 0) == MatError::Ok);
  REQUIRE(g.connect(5, 6, 1) == MatError::Ok);  // scalar bcast
  REQUIRE(g.connect(8, 11, 0) == MatError::Ok);
  REQUIRE(g.connect(9, 11, 1) == MatError::Ok);
  REQUIRE(g.connect(10, 11, 2) == MatError::Ok);
  REQUIRE(g.connect(12, 14, 0) == MatError::Ok);
  REQUIRE(g.connect(13, 14, 1) == MatError::Ok);
  REQUIRE(g.connect(6, 16, 0) == MatError::Ok);   // basecolor
  REQUIRE(g.connect(11, 16, 1) == MatError::Ok);  // roughness
  REQUIRE(g.connect(14, 16, 2) == MatError::Ok);  // metallic
  REQUIRE(g.connect(15, 16, 5) == MatError::Ok);  // alpha=fresnel
  REQUIRE(g.validate() == MatError::Ok);

  MatEvalContext ctx;
  ctx.uv = {0.1f, 0.1f};  // checker cell (0,0) -> color_a
  ctx.normal = {0, 0, 1};
  ctx.view_dir = {0, 0, 1};  // head-on: fresnel 0
  const auto r = g.evaluate(ctx);
  REQUIRE(r.error == MatError::Ok);
  // mix = (0.75, 0, 0.25), * 0.5 broadcast.
  REQUIRE(near(r.pbr.basecolor.x, 0.375f));
  REQUIRE(near(r.pbr.basecolor.y, 0.0f));
  REQUIRE(near(r.pbr.basecolor.z, 0.125f));
  REQUIRE(near(r.pbr.roughness, 0.8f));
  REQUIRE(near(r.pbr.metallic, 0.25f));
  REQUIRE(near(r.pbr.alpha, 0.0f));
  REQUIRE(near(r.pbr.normal.z, 1.0f));
  // Grazing view: fresnel -> 1.
  ctx.view_dir = {1, 0, 0};
  const auto r2 = g.evaluate(ctx);
  REQUIRE(near(r2.pbr.alpha, 1.0f));
  // Deterministic double-run.
  const auto r3 = g.evaluate(ctx);
  REQUIRE(r3.pbr.basecolor.x == r2.pbr.basecolor.x);
  REQUIRE(r3.pbr.alpha == r2.pbr.alpha);
}

TEST_CASE("material normal perturb and texture pattern",
          "[material]") {
  MaterialGraph g;
  // Tangent-space normal leaning +x: (1, 0.5, 1) in [0,1]
  // -> ts (1, 0, 1); strength 0.5, N=+z, T=+x.
  REQUIRE(g.add_node(constant(1, MatType::Vec3, {1, 0.5f, 1, 0})) ==
          MatError::Ok);
  auto perturb = node(2, MatNodeKind::NormalPerturb);
  perturb.params.normal_strength = 0.5f;
  REQUIRE(g.add_node(perturb) == MatError::Ok);
  REQUIRE(g.add_node(constant(3, MatType::Vec3, {0.2f, 0.2f, 0.2f, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(4, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(5, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(g.connect(1, 2, 0) == MatError::Ok);
  REQUIRE(g.connect(3, 5, 0) == MatError::Ok);
  REQUIRE(g.connect(4, 5, 1) == MatError::Ok);
  REQUIRE(g.connect(2, 5, 3) == MatError::Ok);
  MatEvalContext ctx;
  ctx.normal = {0, 0, 1};
  ctx.tangent = {1, 0, 0};
  const auto r = g.evaluate(ctx);
  REQUIRE(r.error == MatError::Ok);
  // normalize((0.5, 0, 1)) = (0.4472, 0, 0.8944)
  REQUIRE(near(r.pbr.normal.x, 0.4472136f, 1e-5f));
  REQUIRE(near(r.pbr.normal.y, 0.0f));
  REQUIRE(near(r.pbr.normal.z, 0.8944272f, 1e-5f));
  REQUIRE(near(r.pbr.normal.length(), 1.0f));

  // Gradient texture descriptor as emissive via Vec4->Vec3
  // slot must reject (no silent truncation).
  MaterialGraph bad;
  auto tex = node(1, MatNodeKind::TextureSample);
  tex.params.texture_name = "glow";
  tex.params.pattern = MatTexPattern::Gradient;
  tex.params.color_a = {0, 0, 0, 1};
  tex.params.color_b = {1, 0.5f, 0, 1};
  REQUIRE(bad.add_node(tex) == MatError::Ok);
  REQUIRE(bad.add_node(constant(2, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(bad.add_node(node(3, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(bad.connect(1, 3, 0) == MatError::Ok);
  REQUIRE(bad.connect(2, 3, 1) == MatError::Ok);
  REQUIRE(bad.validate() == MatError::TypeMismatch);
}

TEST_CASE("material graph validation and codegen snapshot",
          "[material]") {
  MaterialGraph g;
  REQUIRE(g.evaluate({}).error == MatError::NoOutput);
  REQUIRE(g.add_node(constant(1, MatType::Vec3, {0.8f, 0.2f, 0.1f, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(1, MatType::Scalar, {0, 0, 0, 0})) ==
          MatError::DuplicateNode);
  auto tex = node(2, MatNodeKind::TextureSample);
  tex.params.texture_name = "rough_map";
  tex.params.pattern = MatTexPattern::Solid;
  tex.params.color_a = {0.6f, 0.6f, 0.6f, 1};
  REQUIRE(g.add_node(tex) == MatError::Ok);
  REQUIRE(g.add_node(node(3, MatNodeKind::Multiply)) ==
          MatError::Ok);
  REQUIRE(g.add_node(constant(4, MatType::Scalar, {0.7f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(5, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(g.add_node(node(6, MatNodeKind::PbrOutput)) ==
          MatError::DuplicateOutput);
  REQUIRE(g.connect(1, 3, 0) == MatError::Ok);
  REQUIRE(g.connect(4, 3, 1) == MatError::Ok);
  REQUIRE(g.connect(4, 3, 1) == MatError::SlotOccupied);
  REQUIRE(g.connect(4, 3, 9) == MatError::SlotOutOfRange);
  REQUIRE(g.connect(99, 3, 1) == MatError::UnknownNode);
  REQUIRE(g.connect(5, 3, 1) == MatError::TypeMismatch);
  REQUIRE(g.connect(3, 5, 0) == MatError::Ok);
  REQUIRE(g.connect(4, 5, 1) == MatError::Ok);
  REQUIRE(g.validate() == MatError::Ok);

  const auto code1 = g.generate_glsl();
  const auto code2 = g.generate_glsl();
  REQUIRE(code1.error == MatError::Ok);
  REQUIRE(code1.code == code2.code);  // snapshot-stable
  REQUIRE(code1.code.find("uniform sampler2D u_tex_rough_map;") !=
          std::string::npos);
  REQUIRE(code1.code.find("vec3 n1 = vec3(0.8, 0.2, 0.1);") !=
          std::string::npos);
  REQUIRE(code1.code.find("vec3 n3 = n1 * vec3(n4);") !=
          std::string::npos);
  REQUIRE(code1.code.find("out_pbr.basecolor = n3;") !=
          std::string::npos);
  REQUIRE(code1.code.find("out_pbr.roughness = clamp(n4, 0.0, 1.0);") !=
          std::string::npos);
  // Since 2026-12-25 the wrapped fragment shader is
  // glslang/spirv-val compile-checked via shader_codegen.h;
  // the material text itself still runs on no GPU.
  REQUIRE(code1.code.find("see shader_codegen.h") !=
          std::string::npos);

  // Cycle.
  MaterialGraph cyc;
  REQUIRE(cyc.add_node(node(1, MatNodeKind::Add)) == MatError::Ok);
  REQUIRE(cyc.add_node(node(2, MatNodeKind::Add)) == MatError::Ok);
  REQUIRE(cyc.add_node(constant(3, MatType::Scalar, {1, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(cyc.add_node(node(4, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(cyc.connect(2, 1, 0) == MatError::Ok);
  REQUIRE(cyc.connect(3, 1, 1) == MatError::Ok);
  REQUIRE(cyc.connect(1, 2, 0) == MatError::Ok);
  REQUIRE(cyc.connect(3, 2, 1) == MatError::Ok);
  REQUIRE(cyc.connect(3, 4, 0) == MatError::Ok);  // scalar bcast
  REQUIRE(cyc.connect(3, 4, 1) == MatError::Ok);
  REQUIRE(cyc.validate() == MatError::Cycle);

  // Missing input, vec alpha, empty texture name.
  MaterialGraph miss;
  REQUIRE(miss.add_node(node(1, MatNodeKind::Mix)) == MatError::Ok);
  REQUIRE(miss.add_node(constant(2, MatType::Vec3, {1, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(miss.add_node(node(3, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(miss.connect(2, 1, 0) == MatError::Ok);
  REQUIRE(miss.connect(2, 1, 1) == MatError::Ok);
  REQUIRE(miss.connect(2, 1, 2) == MatError::Ok);  // vec alpha
  REQUIRE(miss.connect(1, 3, 0) == MatError::Ok);
  REQUIRE(miss.connect(2, 3, 1) == MatError::Ok);  // vec3 roughness
  REQUIRE(miss.validate() == MatError::TypeMismatch);

  MaterialGraph badtex;
  auto bt = node(1, MatNodeKind::TextureSample);  // no name
  REQUIRE(badtex.add_node(bt) == MatError::Ok);
  REQUIRE(badtex.add_node(constant(2, MatType::Scalar, {0.5f, 0, 0, 0})) ==
          MatError::Ok);
  REQUIRE(badtex.add_node(node(3, MatNodeKind::PbrOutput)) ==
          MatError::Ok);
  REQUIRE(badtex.connect(2, 3, 0) == MatError::Ok);
  REQUIRE(badtex.connect(2, 3, 1) == MatError::Ok);
  REQUIRE(badtex.validate() == MatError::InvalidParam);
}
