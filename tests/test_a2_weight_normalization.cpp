// A2 skin weight normalization (2026-12-18,
// WF-GPU-SKINNING-WEIGHT-NORMALIZATION-001): production
// preparation entry prepare_skin_weights (validate with
// skeleton + normalize + post-classify assertion),
// empty-mesh named rejection, double accumulation for
// huge/tiny finite weights, CPU raw-vs-prepared
// equivalence, strict shader-sim prepared-vs-CPU match
// and unprepared contract-violation counting.
// Boundary: CPU + shader-math simulation scope only;
// llvmpipe dispatch evidence is B22-B24 archival, real
// GPU NOT_VERIFIED, debt stays OPEN pending hardware.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <limits>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/gpu_skeletal.h"

using namespace wf::framework;
namespace {

Skeleton chain3() {
  Skeleton skel;
  skel.joint_names = {"root", "elbow", "tip"};
  skel.parents = {-1, 0, 1};
  skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  skel.bind_pose[1].translation = {1, 0, 0};
  skel.bind_pose[2].translation = {1, 0, 0};
  return skel;
}

SkinVertex vertex(std::array<std::int32_t, 4> joints,
                  std::array<float, 4> weights) {
  SkinVertex v;
  v.position = {2, 0, 0};
  v.normal = {0, 1, 0};
  v.joints = joints;
  v.weights = weights;
  return v;
}

double weight_sum(const SkinVertex& v) {
  double s = 0;
  for (float w : v.weights) s += double(w);
  return s;
}

}  // namespace

TEST_CASE("a2 prepare_skin_weights production entry", "[a2]") {
  const Skeleton skel = chain3();
  SkinMesh raw;
  raw.vertices.push_back(vertex({2, 1, -1, -1}, {2.0f, 1.0f, 0, 0}));
  raw.vertices.push_back(vertex({0, -1, -1, -1}, {0.25f, 0, 0, 0}));
  raw.vertices.push_back(vertex({0, 1, 2, -1}, {1, 1, 2, 0}));

  SkinMesh prepared;
  SkinPrepareReport rep;
  REQUIRE(prepare_skin_weights(skel, raw, &prepared, &rep).ok());
  REQUIRE(rep.norm.vertices == 3);
  REQUIRE(rep.norm.renormalized == 3);
  REQUIRE(rep.after.vertices == 3);
  REQUIRE(rep.after.prepared == 3);
  REQUIRE_FALSE(rep.gpu_verified);
  for (const auto& v : prepared.vertices)
    REQUIRE(std::fabs(weight_sum(v) - 1.0) <= 1e-6);
  REQUIRE(prepared.vertices[0].weights[0] ==
          Catch::Approx(2.0 / 3.0).epsilon(1e-6));
  // Joints/positions unchanged; input untouched.
  REQUIRE(prepared.vertices[0].joints == raw.vertices[0].joints);
  REQUIRE(raw.vertices[0].weights[0] == 2.0f);

  // Idempotent: preparing prepared output renormalizes 0.
  SkinMesh again;
  SkinPrepareReport rep2;
  REQUIRE(prepare_skin_weights(skel, prepared, &again, &rep2).ok());
  REQUIRE(rep2.norm.renormalized == 0);
  REQUIRE(again.vertices[0].weights == prepared.vertices[0].weights);
}

TEST_CASE("a2 anomaly named rejections keep out untouched", "[a2]") {
  const Skeleton skel = chain3();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  struct Case {
    SkinMesh mesh;
    const char* why;
  };
  std::vector<Case> cases;
  cases.push_back({SkinMesh{}, "empty"});
  SkinMesh m;
  m.vertices.push_back(vertex({0, -1, -1, -1}, {0, 0, 0, 0}));
  cases.push_back({m, "zero-sum"});
  m.vertices[0] = vertex({0, 1, -1, -1}, {1.5f, -0.5f, 0, 0});
  cases.push_back({m, "negative"});
  m.vertices[0] = vertex({0, -1, -1, -1}, {nan, 0, 0, 0});
  cases.push_back({m, "nan"});
  m.vertices[0] = vertex({0, -1, -1, -1}, {inf, 0, 0, 0});
  cases.push_back({m, "inf"});
  m.vertices[0] = vertex({-1, -1, -1, -1}, {1, 0, 0, 0});
  cases.push_back({m, "positive-without-joint"});
  // Joint out of range: normalize alone cannot see this;
  // prepare (skeleton-aware) must reject it by name.
  m.vertices[0] = vertex({3, -1, -1, -1}, {1, 0, 0, 0});
  cases.push_back({m, "joint-out-of-range"});
  m.vertices[0] = vertex({99, -1, -1, -1}, {1, 0, 0, 0});
  cases.push_back({m, "joint-far-out-of-range"});

  for (const auto& c : cases) {
    SkinMesh out;
    out.vertices.push_back(vertex({0, -1, -1, -1}, {1, 0, 0, 0}));
    const auto before = out.vertices[0].weights;
    INFO(c.why);
    REQUIRE_FALSE(prepare_skin_weights(skel, c.mesh, &out, nullptr).ok());
    REQUIRE(out.vertices.size() == 1);
    REQUIRE(out.vertices[0].weights == before);
  }
  // Empty mesh also rejected by normalize alone (A2 fix).
  SkinMesh out;
  REQUIRE_FALSE(normalize_skin_weights(SkinMesh{}, &out, nullptr).ok());
  REQUIRE_FALSE(prepare_skin_weights(skel, SkinMesh{}, nullptr, nullptr)
                    .ok());
}

TEST_CASE("a2 huge and tiny finite weights normalize in double",
          "[a2]") {
  const Skeleton skel = chain3();
  SkinMesh raw;
  // Float sum would overflow to inf; double path is exact.
  raw.vertices.push_back(
      vertex({0, 1, -1, -1}, {3.0e38f, 3.0e38f, 0, 0}));
  raw.vertices.push_back(
      vertex({0, 1, -1, -1}, {1.0e-42f, 3.0e-42f, 0, 0}));
  SkinMesh prepared;
  REQUIRE(prepare_skin_weights(skel, raw, &prepared, nullptr).ok());
  REQUIRE(prepared.vertices[0].weights[0] == Catch::Approx(0.5));
  REQUIRE(prepared.vertices[0].weights[1] == Catch::Approx(0.5));
  // Subnormal float32 quantization: 1e-42f/3e-42f ratio is
  // 0.25009, not exactly 0.25 (measured); margin reflects
  // input representation, not normalization error.
  REQUIRE(prepared.vertices[1].weights[0] ==
          Catch::Approx(0.25).margin(1e-3));
  REQUIRE(prepared.vertices[1].weights[1] ==
          Catch::Approx(0.75).margin(1e-3));
}

TEST_CASE("a2 cpu raw-vs-prepared and strict sim contract", "[a2]") {
  const Skeleton skel = chain3();
  auto pose = skel.bind_pose;
  pose[1].rotation = {0, 0, 0.70710678f, 0.70710678f};
  SkinMesh raw;
  raw.vertices.push_back(vertex({2, 1, -1, -1}, {2.0f, 2.0f, 0, 0}));
  raw.vertices.push_back(vertex({0, -1, -1, -1}, {0.5f, 0, 0, 0}));
  SkinMesh prepared;
  REQUIRE(prepare_skin_weights(skel, raw, &prepared, nullptr).ok());

  // CPU reference renormalizes at evaluation: raw and
  // prepared agree (within float rounding).
  std::vector<SkinnedVertex> cpu_raw, cpu_prepared;
  REQUIRE(skin_mesh_cpu(skel, pose, raw, &cpu_raw).ok());
  REQUIRE(skin_mesh_cpu(skel, pose, prepared, &cpu_prepared).ok());
  for (std::size_t i = 0; i < cpu_raw.size(); ++i) {
    REQUIRE(cpu_raw[i].position.x ==
            Catch::Approx(cpu_prepared[i].position.x).margin(1e-5));
    REQUIRE(cpu_raw[i].position.y ==
            Catch::Approx(cpu_prepared[i].position.y).margin(1e-5));
  }

  // Strict shader sim (raw sum, no renormalize): prepared
  // matches CPU with zero contract violations; raw input
  // is counted as violations, never silently fixed.
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, pose, &packed).ok());
  ShaderSkinStrictResult strict;
  REQUIRE(skin_mesh_shader_sim_strict(packed, 0, 3, prepared, &strict)
              .ok());
  REQUIRE(strict.contract_violations == 0);
  REQUIRE_FALSE(strict.gpu_verified);
  SkinCompareReport cmp;
  REQUIRE(compare_skinned_vertices(cpu_prepared, strict.vertices, 2.0,
                                   &cmp)
              .ok());
  REQUIRE(cmp.within_criteria);
  REQUIRE_FALSE(cmp.gpu_verified);

  ShaderSkinStrictResult strict_raw;
  REQUIRE(skin_mesh_shader_sim_strict(packed, 0, 3, raw, &strict_raw)
              .ok());
  REQUIRE(strict_raw.contract_violations == 2);
}
