#pragma once

// WEFTFORGE framework: M7 animation foundation (WF-M7-006;
// Q13 adjudicated WF-M7-BATCH1-REVIEW-001: skeletal
// playback + state machine + blending + layers; IK / cloth
// / facial deferred M10+, not present here).
//
// Deterministic CPU evaluation: clips are keyframed joint
// TRS tracks sampled with linear interpolation (quaternion
// slerp), poses blend by weight, layers composite override
// or additive with per-joint masks, and the state machine
// crossfades between clip states on named conditions.
// Same inputs -> bit-identical pose (no wall clock inside;
// caller supplies dt). glTF skin import/cook integration
// is WF-M7-008 asset-pipeline work; this is the runtime
// evaluation core templates build on.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"

namespace wf::framework {

struct AnimVec3 {
  float x = 0, y = 0, z = 0;
};
struct AnimQuat {
  float x = 0, y = 0, z = 0, w = 1;
};
struct JointPose {
  AnimVec3 translation;
  AnimQuat rotation;
  AnimVec3 scale{1, 1, 1};
};

struct Skeleton {
  std::vector<std::string> joint_names;
  std::vector<std::int32_t> parents;  // -1 = root, index < own index
  std::vector<JointPose> bind_pose;
  Status validate() const;
  std::size_t joint_count() const { return joint_names.size(); }
  Result<std::size_t> joint_index(const std::string& name) const;
};

struct AnimKey {
  float time_s = 0;
  JointPose pose;
};
struct AnimTrack {
  std::size_t joint = 0;
  std::vector<AnimKey> keys;  // sorted by time, at least 1
};
struct AnimClip {
  std::string name;
  float duration_s = 0;
  bool loop = true;
  std::vector<AnimTrack> tracks;
  Status validate(const Skeleton& skeleton) const;
};

// Samples a clip at time t (loop wraps, non-loop clamps)
// into out_pose, starting from bind pose for untracked
// joints. Named rejection on skeleton/clip mismatch.
Status sample_clip(const Skeleton& skeleton, const AnimClip& clip, float time_s,
                   std::vector<JointPose>* out_pose);

// out = a*(1-w) + b*w per joint (slerp rotation).
Status blend_poses(const std::vector<JointPose>& a,
                   const std::vector<JointPose>& b, float weight,
                   std::vector<JointPose>* out);

enum class AnimLayerMode : std::uint32_t { Override = 0, Additive = 1 };
struct AnimLayer {
  AnimLayerMode mode = AnimLayerMode::Override;
  float weight = 1.0f;                 // 0..1
  std::vector<bool> joint_mask;        // empty = all joints
};
// Composites layer_pose onto base in place. Additive adds
// (layer - bind) * weight for translation/scale and
// slerps rotation toward layer rotation by weight.
Status apply_layer(const Skeleton& skeleton, const AnimLayer& layer,
                   const std::vector<JointPose>& layer_pose,
                   std::vector<JointPose>* base);

struct AnimTransition {
  std::string from_state;
  std::string to_state;
  std::string condition;      // named bool parameter
  float crossfade_s = 0.2f;   // >= 0
};

// Clip state machine: states hold clips, transitions fire
// when their named condition is set true; crossfade blends
// outgoing/incoming sampled poses. Deterministic in dt.
class AnimStateMachine {
 public:
  Status add_state(const std::string& name, AnimClip clip);
  Status add_transition(AnimTransition transition);
  Status set_initial(const std::string& name);
  void set_condition(const std::string& name, bool value);
  const std::string& current_state() const { return current_; }
  bool transitioning() const { return fade_total_s_ > 0; }
  // Advances time and evaluates the pose. Returns the
  // state name after any transition fired this step.
  Result<std::string> update(const Skeleton& skeleton, float dt_s,
                             std::vector<JointPose>* out_pose);

 private:
  struct State {
    std::string name;
    AnimClip clip;
  };
  const State* find_state(const std::string& name) const;
  std::vector<State> states_;
  std::vector<AnimTransition> transitions_;
  std::vector<std::pair<std::string, bool>> conditions_;
  std::string current_;
  std::string fading_from_;
  float state_time_s_ = 0;
  float fade_from_time_s_ = 0;
  float fade_elapsed_s_ = 0;
  float fade_total_s_ = 0;
};

// --- B16-02 CPU skinning (WF-M7-BATCH15-REVIEW-001).
// Skeleton contract: validate() + bind pose defines the
// inverse-bind transforms; a vertex carries up to 4
// (joint, weight) influences, weights finite, >= 0, sum
// > 0 (normalized at evaluation, never silently fixed
// when invalid). Linear-blend skinning on CPU is
// deterministic: same skeleton/pose/mesh -> bit-identical
// output. GPU skinning remains NOT VERIFIED.
struct SkinVertex {
  AnimVec3 position;
  AnimVec3 normal{0, 1, 0};
  std::array<std::int32_t, 4> joints{-1, -1, -1, -1};
  std::array<float, 4> weights{0, 0, 0, 0};
};
struct SkinMesh {
  std::vector<SkinVertex> vertices;
  Status validate(const Skeleton& skeleton) const;
};
struct SkinnedVertex {
  AnimVec3 position;
  AnimVec3 normal;
};
// Global (model-space) joint matrices are internal;
// evaluation composes FK globals with inverse-bind.
// pose size must equal joint count; named rejection on
// mismatch/invalid mesh, out untouched on failure.
Status skin_mesh_cpu(const Skeleton& skeleton,
                     const std::vector<JointPose>& pose,
                     const SkinMesh& mesh,
                     std::vector<SkinnedVertex>* out);

}  // namespace wf::framework
