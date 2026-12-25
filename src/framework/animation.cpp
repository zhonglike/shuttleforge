#include "weftforge/framework/animation.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {

float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }

AnimQuat normalize(AnimQuat q) {
  const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (len <= 0) return AnimQuat{};
  return {q.x / len, q.y / len, q.z / len, q.w / len};
}

AnimQuat slerp(AnimQuat a, AnimQuat b, float t) {
  a = normalize(a);
  b = normalize(b);
  float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (dot < 0) {
    b = {-b.x, -b.y, -b.z, -b.w};
    dot = -dot;
  }
  if (dot > 0.9995f) {
    return normalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                      a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
  }
  const float theta = std::acos(std::clamp(dot, -1.0f, 1.0f));
  const float sin_theta = std::sin(theta);
  const float wa = std::sin((1.0f - t) * theta) / sin_theta;
  const float wb = std::sin(t * theta) / sin_theta;
  return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb,
          a.w * wa + b.w * wb};
}

AnimVec3 lerp(AnimVec3 a, AnimVec3 b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
          a.z + (b.z - a.z) * t};
}

JointPose lerp_pose(const JointPose& a, const JointPose& b, float t) {
  JointPose out;
  out.translation = lerp(a.translation, b.translation, t);
  out.rotation = slerp(a.rotation, b.rotation, t);
  out.scale = lerp(a.scale, b.scale, t);
  return out;
}

}  // namespace

Status Skeleton::validate() const {
  if (joint_names.empty()) {
    return make_error(ErrorCode::InvalidArgument, "skeleton has no joints");
  }
  if (parents.size() != joint_names.size() ||
      bind_pose.size() != joint_names.size()) {
    return make_error(ErrorCode::InvalidArgument,
                      "skeleton parents/bind_pose size mismatch");
  }
  for (std::size_t i = 0; i < joint_names.size(); ++i) {
    if (joint_names[i].empty()) {
      return make_error(ErrorCode::InvalidArgument, "empty joint name");
    }
    for (std::size_t j = i + 1; j < joint_names.size(); ++j) {
      if (joint_names[i] == joint_names[j]) {
        return make_error(ErrorCode::InvalidArgument,
                          "duplicate joint name: " + joint_names[i]);
      }
    }
    const std::int32_t parent = parents[i];
    if (parent < -1 || parent >= static_cast<std::int32_t>(i)) {
      return make_error(ErrorCode::InvalidArgument,
                        "joint parent must precede joint: " + joint_names[i]);
    }
  }
  return Status{};
}

Result<std::size_t> Skeleton::joint_index(const std::string& name) const {
  for (std::size_t i = 0; i < joint_names.size(); ++i) {
    if (joint_names[i] == name) return i;
  }
  return make_error(ErrorCode::NotFound, "unknown joint: " + name);
}

Status AnimClip::validate(const Skeleton& skeleton) const {
  if (name.empty()) {
    return make_error(ErrorCode::InvalidArgument, "clip has no name");
  }
  if (duration_s <= 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "clip duration must be positive: " + name);
  }
  for (const AnimTrack& track : tracks) {
    if (track.joint >= skeleton.joint_count()) {
      return make_error(ErrorCode::OutOfRange,
                        "clip track joint out of range: " + name);
    }
    if (track.keys.empty()) {
      return make_error(ErrorCode::InvalidArgument,
                        "clip track has no keys: " + name);
    }
    for (std::size_t i = 1; i < track.keys.size(); ++i) {
      if (track.keys[i].time_s < track.keys[i - 1].time_s) {
        return make_error(ErrorCode::InvalidArgument,
                          "clip keys not sorted by time: " + name);
      }
    }
  }
  return Status{};
}

Status sample_clip(const Skeleton& skeleton, const AnimClip& clip, float time_s,
                   std::vector<JointPose>* out_pose) {
  Status valid = skeleton.validate();
  if (!valid.ok()) return valid;
  valid = clip.validate(skeleton);
  if (!valid.ok()) return valid;
  float t = time_s;
  if (clip.loop) {
    t = std::fmod(t, clip.duration_s);
    if (t < 0) t += clip.duration_s;
  } else {
    t = std::clamp(t, 0.0f, clip.duration_s);
  }
  *out_pose = skeleton.bind_pose;
  for (const AnimTrack& track : clip.tracks) {
    const std::vector<AnimKey>& keys = track.keys;
    JointPose pose;
    if (t <= keys.front().time_s) {
      pose = keys.front().pose;
    } else if (t >= keys.back().time_s) {
      pose = keys.back().pose;
    } else {
      std::size_t hi = 1;
      while (keys[hi].time_s < t) ++hi;
      const AnimKey& a = keys[hi - 1];
      const AnimKey& b = keys[hi];
      const float span = b.time_s - a.time_s;
      const float frac = span > 0 ? (t - a.time_s) / span : 0.0f;
      pose = lerp_pose(a.pose, b.pose, frac);
    }
    (*out_pose)[track.joint] = pose;
  }
  return Status{};
}

Status blend_poses(const std::vector<JointPose>& a,
                   const std::vector<JointPose>& b, float weight,
                   std::vector<JointPose>* out) {
  if (a.size() != b.size()) {
    return make_error(ErrorCode::InvalidArgument, "blend pose size mismatch");
  }
  const float w = clamp01(weight);
  out->resize(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    (*out)[i] = lerp_pose(a[i], b[i], w);
  }
  return Status{};
}

Status apply_layer(const Skeleton& skeleton, const AnimLayer& layer,
                   const std::vector<JointPose>& layer_pose,
                   std::vector<JointPose>* base) {
  if (layer_pose.size() != skeleton.joint_count() ||
      base->size() != skeleton.joint_count()) {
    return make_error(ErrorCode::InvalidArgument,
                      "layer pose size mismatch with skeleton");
  }
  if (!layer.joint_mask.empty() &&
      layer.joint_mask.size() != skeleton.joint_count()) {
    return make_error(ErrorCode::InvalidArgument, "layer mask size mismatch");
  }
  const float w = clamp01(layer.weight);
  for (std::size_t i = 0; i < base->size(); ++i) {
    if (!layer.joint_mask.empty() && !layer.joint_mask[i]) continue;
    JointPose& dst = (*base)[i];
    const JointPose& src = layer_pose[i];
    if (layer.mode == AnimLayerMode::Override) {
      dst = lerp_pose(dst, src, w);
    } else {
      const JointPose& bind = skeleton.bind_pose[i];
      dst.translation.x += (src.translation.x - bind.translation.x) * w;
      dst.translation.y += (src.translation.y - bind.translation.y) * w;
      dst.translation.z += (src.translation.z - bind.translation.z) * w;
      dst.scale.x += (src.scale.x - bind.scale.x) * w;
      dst.scale.y += (src.scale.y - bind.scale.y) * w;
      dst.scale.z += (src.scale.z - bind.scale.z) * w;
      dst.rotation = slerp(dst.rotation, src.rotation, w);
    }
  }
  return Status{};
}

const AnimStateMachine::State* AnimStateMachine::find_state(
    const std::string& name) const {
  for (const State& state : states_) {
    if (state.name == name) return &state;
  }
  return nullptr;
}

Status AnimStateMachine::add_state(const std::string& name, AnimClip clip) {
  if (name.empty() || clip.name.empty()) {
    return make_error(ErrorCode::InvalidArgument, "state/clip name empty");
  }
  if (find_state(name)) {
    return make_error(ErrorCode::AlreadyExists, "duplicate state: " + name);
  }
  states_.push_back({name, std::move(clip)});
  return Status{};
}

Status AnimStateMachine::add_transition(AnimTransition transition) {
  if (!find_state(transition.from_state) || !find_state(transition.to_state)) {
    return make_error(ErrorCode::NotFound,
                      "transition references unknown state: " +
                          transition.from_state + "->" + transition.to_state);
  }
  if (transition.condition.empty() || transition.crossfade_s < 0) {
    return make_error(ErrorCode::InvalidArgument,
                      "transition condition/crossfade invalid");
  }
  transitions_.push_back(std::move(transition));
  return Status{};
}

Status AnimStateMachine::set_initial(const std::string& name) {
  if (!find_state(name)) {
    return make_error(ErrorCode::NotFound, "unknown initial state: " + name);
  }
  current_ = name;
  state_time_s_ = 0;
  fade_total_s_ = 0;
  return Status{};
}

void AnimStateMachine::set_condition(const std::string& name, bool value) {
  for (auto& entry : conditions_) {
    if (entry.first == name) {
      entry.second = value;
      return;
    }
  }
  conditions_.push_back({name, value});
}

Result<std::string> AnimStateMachine::update(const Skeleton& skeleton,
                                             float dt_s,
                                             std::vector<JointPose>* out_pose) {
  if (current_.empty()) {
    return make_error(ErrorCode::NotInitialized,
                      "state machine has no initial state");
  }
  if (dt_s < 0) {
    return make_error(ErrorCode::InvalidArgument, "negative dt");
  }
  // Fire at most one transition per update, only when not
  // already crossfading (deterministic, no queue).
  if (fade_total_s_ <= 0) {
    for (const AnimTransition& transition : transitions_) {
      if (transition.from_state != current_) continue;
      bool fired = false;
      for (const auto& entry : conditions_) {
        if (entry.first == transition.condition && entry.second) fired = true;
      }
      if (!fired) continue;
      fading_from_ = current_;
      fade_from_time_s_ = state_time_s_;
      current_ = transition.to_state;
      state_time_s_ = 0;
      fade_elapsed_s_ = 0;
      fade_total_s_ = transition.crossfade_s;
      break;
    }
  }
  state_time_s_ += dt_s;
  const State* current = find_state(current_);
  Status sampled = sample_clip(skeleton, current->clip, state_time_s_, out_pose);
  if (!sampled.ok()) return sampled.error();
  if (fade_total_s_ > 0) {
    fade_elapsed_s_ += dt_s;
    const State* from = find_state(fading_from_);
    std::vector<JointPose> from_pose;
    sampled = sample_clip(skeleton, from->clip,
                          fade_from_time_s_ + fade_elapsed_s_, &from_pose);
    if (!sampled.ok()) return sampled.error();
    const float w = clamp01(fade_elapsed_s_ / fade_total_s_);
    std::vector<JointPose> blended;
    sampled = blend_poses(from_pose, *out_pose, w, &blended);
    if (!sampled.ok()) return sampled.error();
    *out_pose = std::move(blended);
    if (fade_elapsed_s_ >= fade_total_s_) fade_total_s_ = 0;
  }
  return current_;
}


namespace {
// Row-major 4x4, column-vector convention: p' = M * p.
struct Mat4 {
  float m[4][4] = {{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}};
};
Mat4 mul(const Mat4& a, const Mat4& b) {
  Mat4 out;
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c) {
      float s = 0.0f;
      for (int k = 0; k < 4; ++k) s += a.m[r][k] * b.m[k][c];
      out.m[r][c] = s;
    }
  return out;
}
Mat4 from_pose(const JointPose& p) {
  const AnimQuat q = normalize(p.rotation);
  const float xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z;
  const float xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z;
  const float wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;
  Mat4 out;
  out.m[0][0]=(1-2*(yy+zz))*p.scale.x; out.m[0][1]=2*(xy-wz)*p.scale.y; out.m[0][2]=2*(xz+wy)*p.scale.z; out.m[0][3]=p.translation.x;
  out.m[1][0]=2*(xy+wz)*p.scale.x; out.m[1][1]=(1-2*(xx+zz))*p.scale.y; out.m[1][2]=2*(yz-wx)*p.scale.z; out.m[1][3]=p.translation.y;
  out.m[2][0]=2*(xz-wy)*p.scale.x; out.m[2][1]=2*(yz+wx)*p.scale.y; out.m[2][2]=(1-2*(xx+yy))*p.scale.z; out.m[2][3]=p.translation.z;
  out.m[3][0]=out.m[3][1]=out.m[3][2]=0.0f; out.m[3][3]=1.0f;
  return out;
}
// General 4x4 inverse via adjugate; false if singular.
bool invert(const Mat4& in, Mat4* out) {
  const float (*a)[4] = in.m;
  float inv[4][4];
  inv[0][0]=a[1][1]*a[2][2]*a[3][3]-a[1][1]*a[2][3]*a[3][2]-a[2][1]*a[1][2]*a[3][3]+a[2][1]*a[1][3]*a[3][2]+a[3][1]*a[1][2]*a[2][3]-a[3][1]*a[1][3]*a[2][2];
  inv[1][0]=-a[1][0]*a[2][2]*a[3][3]+a[1][0]*a[2][3]*a[3][2]+a[2][0]*a[1][2]*a[3][3]-a[2][0]*a[1][3]*a[3][2]-a[3][0]*a[1][2]*a[2][3]+a[3][0]*a[1][3]*a[2][2];
  inv[2][0]=a[1][0]*a[2][1]*a[3][3]-a[1][0]*a[2][3]*a[3][1]-a[2][0]*a[1][1]*a[3][3]+a[2][0]*a[1][3]*a[3][1]+a[3][0]*a[1][1]*a[2][3]-a[3][0]*a[1][3]*a[2][1];
  inv[3][0]=-a[1][0]*a[2][1]*a[3][2]+a[1][0]*a[2][2]*a[3][1]+a[2][0]*a[1][1]*a[3][2]-a[2][0]*a[1][2]*a[3][1]-a[3][0]*a[1][1]*a[2][2]+a[3][0]*a[1][2]*a[2][1];
  float det=a[0][0]*inv[0][0]+a[0][1]*inv[1][0]+a[0][2]*inv[2][0]+a[0][3]*inv[3][0];
  if (!std::isfinite(det) || std::fabs(det) < 1e-12f) return false;
  det = 1.0f / det;
  inv[0][1]=-a[0][1]*a[2][2]*a[3][3]+a[0][1]*a[2][3]*a[3][2]+a[2][1]*a[0][2]*a[3][3]-a[2][1]*a[0][3]*a[3][2]-a[3][1]*a[0][2]*a[2][3]+a[3][1]*a[0][3]*a[2][2];
  inv[1][1]=a[0][0]*a[2][2]*a[3][3]-a[0][0]*a[2][3]*a[3][2]-a[2][0]*a[0][2]*a[3][3]+a[2][0]*a[0][3]*a[3][2]+a[3][0]*a[0][2]*a[2][3]-a[3][0]*a[0][3]*a[2][2];
  inv[2][1]=-a[0][0]*a[2][1]*a[3][3]+a[0][0]*a[2][3]*a[3][1]+a[2][0]*a[0][1]*a[3][3]-a[2][0]*a[0][3]*a[3][1]-a[3][0]*a[0][1]*a[2][3]+a[3][0]*a[0][3]*a[2][1];
  inv[3][1]=a[0][0]*a[2][1]*a[3][2]-a[0][0]*a[2][2]*a[3][1]-a[2][0]*a[0][1]*a[3][2]+a[2][0]*a[0][2]*a[3][1]+a[3][0]*a[0][1]*a[2][2]-a[3][0]*a[0][2]*a[2][1];
  inv[0][2]=a[0][1]*a[1][2]*a[3][3]-a[0][1]*a[1][3]*a[3][2]-a[1][1]*a[0][2]*a[3][3]+a[1][1]*a[0][3]*a[3][2]+a[3][1]*a[0][2]*a[1][3]-a[3][1]*a[0][3]*a[1][2];
  inv[1][2]=-a[0][0]*a[1][2]*a[3][3]+a[0][0]*a[1][3]*a[3][2]+a[1][0]*a[0][2]*a[3][3]-a[1][0]*a[0][3]*a[3][2]-a[3][0]*a[0][2]*a[1][3]+a[3][0]*a[0][3]*a[1][2];
  inv[2][2]=a[0][0]*a[1][1]*a[3][3]-a[0][0]*a[1][3]*a[3][1]-a[1][0]*a[0][1]*a[3][3]+a[1][0]*a[0][3]*a[3][1]+a[3][0]*a[0][1]*a[1][3]-a[3][0]*a[0][3]*a[1][1];
  inv[3][2]=-a[0][0]*a[1][1]*a[3][2]+a[0][0]*a[1][2]*a[3][1]+a[1][0]*a[0][1]*a[3][2]-a[1][0]*a[0][2]*a[3][1]-a[3][0]*a[0][1]*a[1][2]+a[3][0]*a[0][2]*a[1][1];
  inv[0][3]=-a[0][1]*a[1][2]*a[2][3]+a[0][1]*a[1][3]*a[2][2]+a[1][1]*a[0][2]*a[2][3]-a[1][1]*a[0][3]*a[2][2]-a[2][1]*a[0][2]*a[1][3]+a[2][1]*a[0][3]*a[1][2];
  inv[1][3]=a[0][0]*a[1][2]*a[2][3]-a[0][0]*a[1][3]*a[2][2]-a[1][0]*a[0][2]*a[2][3]+a[1][0]*a[0][3]*a[2][2]+a[2][0]*a[0][2]*a[1][3]-a[2][0]*a[0][3]*a[1][2];
  inv[2][3]=-a[0][0]*a[1][1]*a[2][3]+a[0][0]*a[1][3]*a[2][1]+a[1][0]*a[0][1]*a[2][3]-a[1][0]*a[0][3]*a[2][1]-a[2][0]*a[0][1]*a[1][3]+a[2][0]*a[0][3]*a[1][1];
  inv[3][3]=a[0][0]*a[1][1]*a[2][2]-a[0][0]*a[1][2]*a[2][1]-a[1][0]*a[0][1]*a[2][2]+a[1][0]*a[0][2]*a[2][1]+a[2][0]*a[0][1]*a[1][2]-a[2][0]*a[0][2]*a[1][1];
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c) out->m[r][c] = inv[r][c] * det;
  return true;
}
AnimVec3 xform_point(const Mat4& m, AnimVec3 p) {
  return {m.m[0][0]*p.x + m.m[0][1]*p.y + m.m[0][2]*p.z + m.m[0][3],
          m.m[1][0]*p.x + m.m[1][1]*p.y + m.m[1][2]*p.z + m.m[1][3],
          m.m[2][0]*p.x + m.m[2][1]*p.y + m.m[2][2]*p.z + m.m[2][3]};
}
AnimVec3 xform_dir(const Mat4& m, AnimVec3 p) {
  return {m.m[0][0]*p.x + m.m[0][1]*p.y + m.m[0][2]*p.z,
          m.m[1][0]*p.x + m.m[1][1]*p.y + m.m[1][2]*p.z,
          m.m[2][0]*p.x + m.m[2][1]*p.y + m.m[2][2]*p.z};
}
bool finite3(AnimVec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
}  // namespace

Status SkinMesh::validate(const Skeleton& skeleton) const {
  if (auto s = skeleton.validate(); !s) return s;
  if (vertices.empty())
    return make_error(ErrorCode::InvalidArgument, "skin mesh has no vertices");
  for (std::size_t i = 0; i < vertices.size(); ++i) {
    const SkinVertex& v = vertices[i];
    if (!finite3(v.position) || !finite3(v.normal))
      return make_error(ErrorCode::InvalidArgument,
                        "skin vertex non-finite position/normal");
    float sum = 0.0f;
    for (int k = 0; k < 4; ++k) {
      if (!std::isfinite(v.weights[k]) || v.weights[k] < 0.0f)
        return make_error(ErrorCode::InvalidArgument,
                          "skin weight must be finite and >= 0");
      if (v.weights[k] > 0.0f &&
          (v.joints[k] < 0 ||
           v.joints[k] >= static_cast<std::int32_t>(skeleton.joint_count())))
        return make_error(ErrorCode::InvalidArgument,
                          "skin joint index out of range");
      sum += v.weights[k];
    }
    if (sum <= 0.0f)
      return make_error(ErrorCode::InvalidArgument,
                        "skin vertex weights sum to zero");
  }
  return Status{};
}

Status skin_mesh_cpu(const Skeleton& skeleton,
                     const std::vector<JointPose>& pose,
                     const SkinMesh& mesh,
                     std::vector<SkinnedVertex>* out) {
  if (out == nullptr)
    return make_error(ErrorCode::InvalidArgument, "skin out is null");
  if (auto s = mesh.validate(skeleton); !s) return s;
  if (pose.size() != skeleton.joint_count())
    return make_error(ErrorCode::InvalidArgument,
                      "skin pose size != joint count");
  const std::size_t n = skeleton.joint_count();
  std::vector<Mat4> bind_global(n), pose_global(n), skin_mat(n);
  for (std::size_t i = 0; i < n; ++i) {
    const Mat4 local_bind = from_pose(skeleton.bind_pose[i]);
    const Mat4 local_pose = from_pose(pose[i]);
    const std::int32_t parent = skeleton.parents[i];
    bind_global[i] = parent < 0 ? local_bind
                                : mul(bind_global[parent], local_bind);
    pose_global[i] = parent < 0 ? local_pose
                                : mul(pose_global[parent], local_pose);
    Mat4 inv_bind;
    if (!invert(bind_global[i], &inv_bind))
      return make_error(ErrorCode::InvalidArgument,
                        "skin bind pose singular at joint " +
                            skeleton.joint_names[i]);
    skin_mat[i] = mul(pose_global[i], inv_bind);
  }
  std::vector<SkinnedVertex> result;
  result.reserve(mesh.vertices.size());
  for (const SkinVertex& v : mesh.vertices) {
    float sum = 0.0f;
    for (int k = 0; k < 4; ++k) sum += v.weights[k];
    AnimVec3 pos{0, 0, 0}, nrm{0, 0, 0};
    for (int k = 0; k < 4; ++k) {
      if (v.weights[k] <= 0.0f) continue;
      const float w = v.weights[k] / sum;
      const Mat4& m = skin_mat[static_cast<std::size_t>(v.joints[k])];
      const AnimVec3 p = xform_point(m, v.position);
      const AnimVec3 d = xform_dir(m, v.normal);
      pos.x += p.x * w; pos.y += p.y * w; pos.z += p.z * w;
      nrm.x += d.x * w; nrm.y += d.y * w; nrm.z += d.z * w;
    }
    const float len = std::sqrt(nrm.x*nrm.x + nrm.y*nrm.y + nrm.z*nrm.z);
    if (len > 1e-12f) { nrm.x /= len; nrm.y /= len; nrm.z /= len; }
    result.push_back({pos, nrm});
  }
  *out = std::move(result);
  return Status{};
}

}  // namespace wf::framework
