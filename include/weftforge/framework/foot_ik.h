#pragma once

// Shuttleforge framework: A3 foot IK (2026-12-18,
// main-chat priority; wishlist section 6 registered gap).
// CPU reference implementation on top of the Q13
// animation core (animation.h): analytic two-bone IK
// (hip/knee/ankle) with pole direction, plus ground
// planting against a caller-supplied terrain sampler
// (height + normal), pelvis drop when a planted target
// is out of leg reach, and optional foot orientation
// alignment to the ground normal.
//
// Deterministic: same skeleton/pose/targets -> bit-
// identical pose (no wall clock, no iteration). Model
// space throughout; the caller composes character world
// transform outside. Chain joints and their ancestors
// must carry unit scale (named rejection otherwise) --
// non-uniform scale IK is not silently approximated.
// Pose is untouched on any failure. This closes the
// missing-IK implementation gap at CPU scope only; it
// does not claim visual quality, terrain integration in
// a shipped scene, or GPU anything (real GPU remains
// NOT_VERIFIED).

#include <cstddef>
#include <functional>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/animation.h"

namespace wf::framework {

// FK globals for every joint (unit-scale assumption is
// NOT imposed here; translations compose with parent
// rotation only, matching animation.cpp skinning when
// scale is 1 -- callers with scaled joints must not
// treat these as skinning matrices).
Status joint_global_transforms(const Skeleton& skeleton,
                               const std::vector<JointPose>& pose,
                               std::vector<AnimVec3>* out_positions,
                               std::vector<AnimQuat>* out_rotations);

struct FootIkChain {
  std::size_t hip = 0;
  std::size_t knee = 0;   // parent must be hip
  std::size_t ankle = 0;  // parent must be knee
  // Model-space direction the knee bends toward.
  AnimVec3 pole_direction{0, 0, 1};
};

struct TwoBoneIkReport {
  bool reached = false;       // ankle within 1mm of target
  float ankle_error_m = 0;    // after solve, vs raw target
  float clamped_distance_m = 0;
};

// Solves one chain in place on *pose (copy-on-write:
// untouched on failure). weight 0 leaves pose unchanged,
// 1 fully plants the ankle at the (reach-clamped)
// target. Unreachable targets clamp along the hip->
// target ray and report reached=false, never stretch
// bone lengths.
Status solve_two_bone_ik(const Skeleton& skeleton,
                         const FootIkChain& chain, AnimVec3 target,
                         float weight, std::vector<JointPose>* pose,
                         TwoBoneIkReport* report = nullptr);

struct GroundSample {
  float height_m = 0;
  AnimVec3 normal{0, 1, 0};
};
// Terrain height/normal query in model space (x,z).
// Adapters wrap e.g. world::HeightfieldLandingProvider
// or render::sample_height; error propagates and the
// pose stays untouched.
using GroundSampler =
    std::function<Result<GroundSample>(float x, float z)>;

struct FootIkParams {
  float weight = 1.0f;             // 0..1 overall blend
  float ankle_height_m = 0.08f;    // ankle above ground
  float max_pelvis_drop_m = 0.35f; // reach-deficit cap
  bool align_foot_to_normal = true;
  float foot_align_weight = 1.0f;  // 0..1, times weight
};

struct FootIkFootResult {
  float ground_height_m = 0;
  AnimVec3 target;
  float ankle_error_m = 0;
  bool reached = false;
};
struct FootIkReport {
  float pelvis_drop_m = 0;
  std::vector<FootIkFootResult> feet;
};

// Plants every chain's ankle on the sampled ground:
// pelvis (root_joint translation) drops by the worst
// leg-reach deficit (capped), then each chain solves to
// its ground target, then ankle orientation aligns to
// the ground normal when enabled. Chains must not share
// joints; root_joint must be an ancestor of every hip
// (or the hip itself). Untouched on failure.
Status apply_foot_ik_ground(const Skeleton& skeleton,
                            const std::vector<FootIkChain>& chains,
                            std::size_t root_joint,
                            const GroundSampler& ground,
                            const FootIkParams& params,
                            std::vector<JointPose>* pose,
                            FootIkReport* report = nullptr);

}  // namespace wf::framework
