// A3 foot IK (2026-12-18): analytic two-bone IK with
// pole direction, ground planting with pelvis drop and
// foot-normal alignment, deterministic CPU scope.
// Boundary: no shipped-scene terrain integration or
// visual-quality claim; real GPU NOT_VERIFIED unchanged.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstring>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/foot_ik.h"

using namespace wf::framework;
namespace {

// pelvis(0) hip_l(1) knee_l(2) ankle_l(3)
//           hip_r(4) knee_r(5) ankle_r(6)
// Legs straight down: hip y .98, ankle y .08, bones .45.
Skeleton biped() {
  Skeleton skel;
  skel.joint_names = {"pelvis", "hip_l", "knee_l", "ankle_l",
                      "hip_r",  "knee_r", "ankle_r"};
  skel.parents = {-1, 0, 1, 2, 0, 4, 5};
  skel.bind_pose.assign(7, JointPose{});
  skel.bind_pose[0].translation = {0, 0.98f, 0};
  skel.bind_pose[1].translation = {-0.1f, 0, 0};
  skel.bind_pose[2].translation = {0, -0.45f, 0};
  skel.bind_pose[3].translation = {0, -0.45f, 0};
  skel.bind_pose[4].translation = {0.1f, 0, 0};
  skel.bind_pose[5].translation = {0, -0.45f, 0};
  skel.bind_pose[6].translation = {0, -0.45f, 0};
  return skel;
}
FootIkChain leg_l() { return FootIkChain{1, 2, 3, {0, 0, 1}}; }
FootIkChain leg_r() { return FootIkChain{4, 5, 6, {0, 0, 1}}; }

AnimVec3 global_pos(const Skeleton& skel,
                    const std::vector<JointPose>& pose, std::size_t joint) {
  std::vector<AnimVec3> pos;
  std::vector<AnimQuat> rot;
  REQUIRE(joint_global_transforms(skel, pose, &pos, &rot).ok());
  return pos[joint];
}
float dist(AnimVec3 a, AnimVec3 b) {
  const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace

TEST_CASE("a3 two-bone ik reaches target, pole bends knee forward", "[a3]") {
  const Skeleton skel = biped();
  std::vector<JointPose> pose = skel.bind_pose;
  TwoBoneIkReport report;
  REQUIRE(solve_two_bone_ik(skel, leg_l(), {-0.1f, 0.3f, 0.25f}, 1.0f, &pose,
                            &report)
              .ok());
  REQUIRE(report.reached);
  REQUIRE(report.ankle_error_m <= 1e-3f);
  REQUIRE(dist(global_pos(skel, pose, 3), {-0.1f, 0.3f, 0.25f}) <= 1e-3f);
  // Knee bends toward +z pole, bone lengths preserved.
  REQUIRE(global_pos(skel, pose, 2).z > 0.05f);
  REQUIRE(std::fabs(dist(global_pos(skel, pose, 1),
                         global_pos(skel, pose, 2)) -
                    0.45f) < 1e-4f);
  REQUIRE(std::fabs(dist(global_pos(skel, pose, 2),
                         global_pos(skel, pose, 3)) -
                    0.45f) < 1e-4f);
  // Other leg untouched.
  REQUIRE(dist(global_pos(skel, pose, 6), {0.1f, 0.08f, 0}) < 1e-5f);
}

TEST_CASE("a3 unreachable clamps without stretching, weight blends", "[a3]") {
  const Skeleton skel = biped();
  std::vector<JointPose> pose = skel.bind_pose;
  TwoBoneIkReport report;
  REQUIRE(solve_two_bone_ik(skel, leg_l(), {-0.1f, -1.0f, 0}, 1.0f, &pose,
                            &report)
              .ok());
  REQUIRE_FALSE(report.reached);
  REQUIRE(report.ankle_error_m > 0.5f);
  // Fully extended toward target: ankle y = .98 - .90.
  REQUIRE(std::fabs(global_pos(skel, pose, 3).y - 0.08f) < 1e-3f);

  std::vector<JointPose> zero = skel.bind_pose;
  REQUIRE(solve_two_bone_ik(skel, leg_l(), {-0.1f, 0.3f, 0.25f}, 0.0f, &zero)
              .ok());
  REQUIRE(dist(global_pos(skel, zero, 3), {-0.1f, 0.08f, 0}) < 1e-5f);

  std::vector<JointPose> half = skel.bind_pose;
  REQUIRE(solve_two_bone_ik(skel, leg_l(), {-0.1f, 0.3f, 0.25f}, 0.5f, &half)
              .ok());
  const float err_half =
      dist(global_pos(skel, half, 3), {-0.1f, 0.3f, 0.25f});
  REQUIRE(err_half > 1e-3f);
  REQUIRE(err_half < dist({-0.1f, 0.08f, 0}, {-0.1f, 0.3f, 0.25f}));
}

TEST_CASE("a3 ground planting: flat, step-down pelvis drop, slope align",
          "[a3]") {
  const Skeleton skel = biped();
  const std::vector<FootIkChain> legs = {leg_l(), leg_r()};

  // Flat ground at 0: already planted, no drop, no error.
  std::vector<JointPose> pose = skel.bind_pose;
  FootIkReport report;
  REQUIRE(apply_foot_ik_ground(
              skel, legs, 0,
              [](float, float) {
                return wf::Result<GroundSample>(GroundSample{0.0f, {0, 1, 0}});
              },
              FootIkParams{}, &pose, &report)
              .ok());
  REQUIRE(report.pelvis_drop_m == 0.0f);
  REQUIRE(report.feet.size() == 2);
  REQUIRE(report.feet[0].reached);
  REQUIRE(report.feet[1].reached);

  // Ground 0.2 lower: legs fully extended reach only
  // .08, deficit .2 -> pelvis drops .2, feet plant.
  pose = skel.bind_pose;
  REQUIRE(apply_foot_ik_ground(
              skel, legs, 0,
              [](float, float) {
                return wf::Result<GroundSample>(
                    GroundSample{-0.2f, {0, 1, 0}});
              },
              FootIkParams{}, &pose, &report)
              .ok());
  REQUIRE(std::fabs(report.pelvis_drop_m - 0.2f) < 1e-4f);
  REQUIRE(report.feet[0].reached);
  REQUIRE(std::fabs(global_pos(skel, pose, 3).y - (-0.12f)) < 1e-3f);

  // Slope normal: ankle up aligns to normal.
  pose = skel.bind_pose;
  const AnimVec3 normal = [] {
    AnimVec3 n{0, 1, 0.5f};
    const float len = std::sqrt(n.y * n.y + n.z * n.z);
    return AnimVec3{0, n.y / len, n.z / len};
  }();
  REQUIRE(apply_foot_ik_ground(
              skel, legs, 0,
              [normal](float, float) {
                return wf::Result<GroundSample>(GroundSample{0.0f, normal});
              },
              FootIkParams{}, &pose, &report)
              .ok());
  std::vector<AnimVec3> pos;
  std::vector<AnimQuat> rot;
  REQUIRE(joint_global_transforms(skel, pose, &pos, &rot).ok());
  const AnimQuat q = rot[3];
  // Rotate (0,1,0) by q.
  const AnimVec3 up{2 * (q.x * q.y - q.w * q.z),
                    1 - 2 * (q.x * q.x + q.z * q.z),
                    2 * (q.y * q.z + q.w * q.x)};
  REQUIRE(std::fabs(up.y - normal.y) < 1e-3f);
  REQUIRE(std::fabs(up.z - normal.z) < 1e-3f);
}

TEST_CASE("a3 rejections keep pose untouched, determinism", "[a3]") {
  const Skeleton skel = biped();
  std::vector<JointPose> pose = skel.bind_pose;
  const std::vector<JointPose> before = pose;

  // Bad parentage chain.
  REQUIRE_FALSE(
      solve_two_bone_ik(skel, FootIkChain{1, 3, 2, {0, 0, 1}},
                        {0, 0, 0}, 1.0f, &pose)
          .ok());
  // Non-unit scale on chain.
  std::vector<JointPose> scaled = skel.bind_pose;
  scaled[2].scale = {1, 2, 1};
  REQUIRE_FALSE(solve_two_bone_ik(skel, leg_l(), {0, 0.3f, 0}, 1.0f, &scaled)
                    .ok());
  // Ground sampler error propagates.
  REQUIRE_FALSE(apply_foot_ik_ground(
                    skel, {leg_l(), leg_r()}, 0,
                    [](float, float) {
                      return wf::Result<GroundSample>(wf::make_error(
                          wf::ErrorCode::Unavailable, "no terrain"));
                    },
                    FootIkParams{}, &pose)
                    .ok());
  REQUIRE(std::memcmp(pose.data(), before.data(),
                      pose.size() * sizeof(JointPose)) == 0);

  // Determinism: identical inputs, bit-identical pose.
  std::vector<JointPose> a = skel.bind_pose, b = skel.bind_pose;
  auto ground = [](float x, float) {
    return wf::Result<GroundSample>(
        GroundSample{x < 0 ? -0.1f : 0.05f, {0, 1, 0}});
  };
  REQUIRE(apply_foot_ik_ground(skel, {leg_l(), leg_r()}, 0, ground,
                               FootIkParams{}, &a)
              .ok());
  REQUIRE(apply_foot_ik_ground(skel, {leg_l(), leg_r()}, 0, ground,
                               FootIkParams{}, &b)
              .ok());
  REQUIRE(std::memcmp(a.data(), b.data(), a.size() * sizeof(JointPose)) == 0);
}

TEST_CASE("a3 composes after state machine sampling", "[a3]") {
  const Skeleton skel = biped();
  AnimStateMachine machine;
  AnimClip idle;
  idle.name = "idle";
  idle.duration_s = 1.0f;
  AnimTrack track;
  track.joint = 0;
  AnimKey key;
  key.time_s = 0;
  key.pose.translation = {0, 1.05f, 0};  // pelvis raised: feet float .07
  track.keys = {key};
  idle.tracks = {track};
  REQUIRE(machine.add_state("idle", idle).ok());
  REQUIRE(machine.set_initial("idle").ok());
  std::vector<JointPose> pose;
  REQUIRE(machine.update(skel, 0.016f, &pose).ok());
  REQUIRE(global_pos(skel, pose, 3).y > 0.14f);
  FootIkReport report;
  REQUIRE(apply_foot_ik_ground(
              skel, {leg_l(), leg_r()}, 0,
              [](float, float) {
                return wf::Result<GroundSample>(GroundSample{0.0f, {0, 1, 0}});
              },
              FootIkParams{}, &pose, &report)
              .ok());
  REQUIRE(report.feet[0].reached);
  REQUIRE(report.feet[1].reached);
  REQUIRE(std::fabs(global_pos(skel, pose, 3).y - 0.08f) < 1e-3f);
}
