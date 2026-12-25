#include "weftforge/framework/foot_ik.h"

#include <algorithm>
#include <cmath>

namespace wf::framework {
namespace {

constexpr float kEps = 1e-6f;

AnimVec3 add(AnimVec3 a, AnimVec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
AnimVec3 sub(AnimVec3 a, AnimVec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
AnimVec3 scale(AnimVec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot(AnimVec3 a, AnimVec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
AnimVec3 cross(AnimVec3 a, AnimVec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
}
float length(AnimVec3 a) { return std::sqrt(dot(a, a)); }
bool finite3(AnimVec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
AnimVec3 normalize_or(AnimVec3 v, AnimVec3 fallback) {
  const float len = length(v);
  if (!std::isfinite(len) || len < kEps) return fallback;
  return scale(v, 1.0f / len);
}

AnimQuat qnormalize(AnimQuat q) {
  const float len = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (!std::isfinite(len) || len < kEps) return AnimQuat{};
  return {q.x / len, q.y / len, q.z / len, q.w / len};
}
// a*b applies b first, then a.
AnimQuat qmul(AnimQuat a, AnimQuat b) {
  return qnormalize({a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                     a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                     a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                     a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z});
}
AnimQuat qconj(AnimQuat q) { return {-q.x, -q.y, -q.z, q.w}; }
AnimVec3 qrotate(AnimQuat q, AnimVec3 v) {
  const AnimVec3 u{q.x, q.y, q.z};
  const AnimVec3 t = scale(cross(u, v), 2.0f);
  return add(add(v, scale(t, q.w)), cross(u, t));
}
AnimQuat qslerp(AnimQuat a, AnimQuat b, float t) {
  a = qnormalize(a);
  b = qnormalize(b);
  float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (d < 0) {
    b = {-b.x, -b.y, -b.z, -b.w};
    d = -d;
  }
  if (d > 0.9995f) {
    return qnormalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                       a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
  }
  const float theta = std::acos(std::clamp(d, -1.0f, 1.0f));
  const float s = std::sin(theta);
  const float wa = std::sin((1.0f - t) * theta) / s;
  const float wb = std::sin(t * theta) / s;
  return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb,
          a.w * wa + b.w * wb};
}
// Shortest-arc rotation taking unit a to unit b.
AnimQuat rotation_between(AnimVec3 a, AnimVec3 b) {
  const float d = std::clamp(dot(a, b), -1.0f, 1.0f);
  if (d > 1.0f - 1e-6f) return AnimQuat{};
  if (d < -1.0f + 1e-6f) {
    AnimVec3 axis = cross(a, AnimVec3{1, 0, 0});
    if (length(axis) < 1e-4f) axis = cross(a, AnimVec3{0, 1, 0});
    axis = normalize_or(axis, {0, 0, 1});
    return {axis.x, axis.y, axis.z, 0};
  }
  const AnimVec3 c = cross(a, b);
  return qnormalize({c.x, c.y, c.z, 1.0f + d});
}

Status validate_pose(const Skeleton& skeleton,
                     const std::vector<JointPose>& pose) {
  if (auto s = skeleton.validate(); !s) return s;
  if (pose.size() != skeleton.joint_count())
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik pose size != joint count");
  for (const JointPose& p : pose) {
    if (!finite3(p.translation) || !finite3(p.scale) ||
        !std::isfinite(p.rotation.x) || !std::isfinite(p.rotation.y) ||
        !std::isfinite(p.rotation.z) || !std::isfinite(p.rotation.w))
      return make_error(ErrorCode::InvalidArgument,
                        "foot ik pose has non-finite component");
  }
  return Status{};
}

Status validate_chain(const Skeleton& skeleton, const FootIkChain& chain,
                      const std::vector<JointPose>& pose) {
  const std::size_t n = skeleton.joint_count();
  if (chain.hip >= n || chain.knee >= n || chain.ankle >= n)
    return make_error(ErrorCode::OutOfRange, "foot ik chain joint out of range");
  if (skeleton.parents[chain.knee] != static_cast<std::int32_t>(chain.hip) ||
      skeleton.parents[chain.ankle] != static_cast<std::int32_t>(chain.knee))
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik chain must be hip->knee->ankle parentage");
  if (!finite3(chain.pole_direction) || length(chain.pole_direction) < kEps)
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik pole direction degenerate");
  // Unit scale on chain + ancestors, named rejection.
  std::int32_t j = static_cast<std::int32_t>(chain.ankle);
  while (j >= 0) {
    const AnimVec3 s = pose[static_cast<std::size_t>(j)].scale;
    if (std::fabs(s.x - 1) > 1e-4f || std::fabs(s.y - 1) > 1e-4f ||
        std::fabs(s.z - 1) > 1e-4f)
      return make_error(ErrorCode::InvalidArgument,
                        "foot ik requires unit scale on chain/ancestors: " +
                            skeleton.joint_names[static_cast<std::size_t>(j)]);
    j = skeleton.parents[static_cast<std::size_t>(j)];
  }
  return Status{};
}

void fk(const Skeleton& skeleton, const std::vector<JointPose>& pose,
        std::vector<AnimVec3>* pos, std::vector<AnimQuat>* rot) {
  const std::size_t n = skeleton.joint_count();
  pos->resize(n);
  rot->resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    const std::int32_t parent = skeleton.parents[i];
    if (parent < 0) {
      (*pos)[i] = pose[i].translation;
      (*rot)[i] = qnormalize(pose[i].rotation);
    } else {
      const auto p = static_cast<std::size_t>(parent);
      (*pos)[i] = add((*pos)[p], qrotate((*rot)[p], pose[i].translation));
      (*rot)[i] = qmul((*rot)[p], pose[i].rotation);
    }
  }
}

// Rotates joint's global orientation by delta (blended by
// weight in local space), writing back the local rotation.
void apply_global_delta(const Skeleton& skeleton, std::size_t joint,
                        AnimQuat delta, float weight,
                        std::vector<JointPose>* pose) {
  std::vector<AnimVec3> pos;
  std::vector<AnimQuat> rot;
  fk(skeleton, *pose, &pos, &rot);
  const AnimQuat global_new = qmul(delta, rot[joint]);
  const std::int32_t parent = skeleton.parents[joint];
  const AnimQuat local_new =
      parent < 0 ? global_new
                 : qmul(qconj(rot[static_cast<std::size_t>(parent)]),
                        global_new);
  (*pose)[joint].rotation =
      qslerp((*pose)[joint].rotation, local_new, weight);
}

}  // namespace

Status joint_global_transforms(const Skeleton& skeleton,
                               const std::vector<JointPose>& pose,
                               std::vector<AnimVec3>* out_positions,
                               std::vector<AnimQuat>* out_rotations) {
  if (out_positions == nullptr || out_rotations == nullptr)
    return make_error(ErrorCode::InvalidArgument,
                      "joint_global_transforms out is null");
  if (auto s = validate_pose(skeleton, pose); !s) return s;
  fk(skeleton, pose, out_positions, out_rotations);
  return Status{};
}

Status solve_two_bone_ik(const Skeleton& skeleton, const FootIkChain& chain,
                         AnimVec3 target, float weight,
                         std::vector<JointPose>* pose,
                         TwoBoneIkReport* report) {
  if (pose == nullptr)
    return make_error(ErrorCode::InvalidArgument, "foot ik pose is null");
  if (!finite3(target) || !std::isfinite(weight))
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik target/weight non-finite");
  if (auto s = validate_pose(skeleton, *pose); !s) return s;
  if (auto s = validate_chain(skeleton, chain, *pose); !s) return s;
  const float w = std::clamp(weight, 0.0f, 1.0f);

  std::vector<JointPose> work = *pose;
  std::vector<AnimVec3> pos;
  std::vector<AnimQuat> rot;
  fk(skeleton, work, &pos, &rot);
  const AnimVec3 hip = pos[chain.hip];
  const float l1 = length(sub(pos[chain.knee], hip));
  const float l2 = length(sub(pos[chain.ankle], pos[chain.knee]));
  if (l1 < kEps || l2 < kEps)
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik degenerate bone length");

  AnimVec3 to_target = sub(target, hip);
  float dist = length(to_target);
  AnimVec3 dir;
  if (dist < kEps) {
    dir = normalize_or(sub(pos[chain.ankle], hip), {0, -1, 0});
    dist = 0;
  } else {
    dir = scale(to_target, 1.0f / dist);
  }
  const float clamped =
      std::clamp(dist, std::fabs(l1 - l2) + 1e-5f, l1 + l2);
  const AnimVec3 clamped_target = add(hip, scale(dir, clamped));

  if (w > 0) {
    // Desired knee position via law of cosines + pole.
    const float cos_a = std::clamp(
        (l1 * l1 + clamped * clamped - l2 * l2) / (2.0f * l1 * clamped),
        -1.0f, 1.0f);
    const float sin_a = std::sqrt(std::max(0.0f, 1.0f - cos_a * cos_a));
    AnimVec3 bend = sub(chain.pole_direction,
                        scale(dir, dot(chain.pole_direction, dir)));
    if (length(bend) < 1e-4f) {
      bend = sub(sub(pos[chain.knee], hip),
                 scale(dir, dot(sub(pos[chain.knee], hip), dir)));
    }
    if (length(bend) < 1e-4f) bend = cross(dir, AnimVec3{0, 1, 0});
    if (length(bend) < 1e-4f) bend = cross(dir, AnimVec3{1, 0, 0});
    bend = normalize_or(bend, {0, 0, 1});
    const AnimVec3 new_knee =
        add(hip, add(scale(dir, l1 * cos_a), scale(bend, l1 * sin_a)));

    const AnimVec3 thigh_now =
        normalize_or(sub(pos[chain.knee], hip), dir);
    const AnimVec3 thigh_want = normalize_or(sub(new_knee, hip), dir);
    apply_global_delta(skeleton, chain.hip,
                       rotation_between(thigh_now, thigh_want), w, &work);

    fk(skeleton, work, &pos, &rot);
    const AnimVec3 shin_now =
        normalize_or(sub(pos[chain.ankle], pos[chain.knee]), dir);
    const AnimVec3 shin_want =
        normalize_or(sub(clamped_target, pos[chain.knee]), dir);
    apply_global_delta(skeleton, chain.knee,
                       rotation_between(shin_now, shin_want), w, &work);
  }

  fk(skeleton, work, &pos, &rot);
  const float error = length(sub(pos[chain.ankle], target));
  if (report != nullptr) {
    report->reached = error <= 1e-3f;
    report->ankle_error_m = error;
    report->clamped_distance_m = clamped;
  }
  *pose = std::move(work);
  return Status{};
}

Status apply_foot_ik_ground(const Skeleton& skeleton,
                            const std::vector<FootIkChain>& chains,
                            std::size_t root_joint,
                            const GroundSampler& ground,
                            const FootIkParams& params,
                            std::vector<JointPose>* pose,
                            FootIkReport* report) {
  if (pose == nullptr || !ground)
    return make_error(ErrorCode::InvalidArgument,
                      "foot ik pose/ground sampler missing");
  if (chains.empty())
    return make_error(ErrorCode::InvalidArgument, "foot ik no chains");
  if (!std::isfinite(params.weight) ||
      !std::isfinite(params.ankle_height_m) ||
      !std::isfinite(params.max_pelvis_drop_m) ||
      !std::isfinite(params.foot_align_weight) ||
      params.ankle_height_m < 0 || params.max_pelvis_drop_m < 0)
    return make_error(ErrorCode::InvalidArgument, "foot ik params invalid");
  if (auto s = validate_pose(skeleton, *pose); !s) return s;
  if (root_joint >= skeleton.joint_count())
    return make_error(ErrorCode::OutOfRange, "foot ik root joint out of range");
  for (std::size_t i = 0; i < chains.size(); ++i) {
    if (auto s = validate_chain(skeleton, chains[i], *pose); !s) return s;
    for (std::size_t k = i + 1; k < chains.size(); ++k) {
      const std::size_t a[3] = {chains[i].hip, chains[i].knee, chains[i].ankle};
      const std::size_t b[3] = {chains[k].hip, chains[k].knee, chains[k].ankle};
      for (std::size_t x : a)
        for (std::size_t y : b)
          if (x == y)
            return make_error(ErrorCode::InvalidArgument,
                              "foot ik chains share a joint");
    }
    // root_joint must be hip or its ancestor.
    bool ancestor = false;
    std::int32_t j = static_cast<std::int32_t>(chains[i].hip);
    while (j >= 0) {
      if (static_cast<std::size_t>(j) == root_joint) ancestor = true;
      j = skeleton.parents[static_cast<std::size_t>(j)];
    }
    if (!ancestor)
      return make_error(ErrorCode::InvalidArgument,
                        "foot ik root_joint is not a hip ancestor");
  }
  const float w = std::clamp(params.weight, 0.0f, 1.0f);

  std::vector<JointPose> work = *pose;
  std::vector<AnimVec3> pos;
  std::vector<AnimQuat> rot;
  fk(skeleton, work, &pos, &rot);

  struct Pending {
    GroundSample sample;
    AnimVec3 target;
  };
  std::vector<Pending> pending;
  pending.reserve(chains.size());
  float worst_deficit = 0;
  for (const FootIkChain& chain : chains) {
    const AnimVec3 ankle = pos[chain.ankle];
    auto sampled = ground(ankle.x, ankle.z);
    if (!sampled.ok()) return sampled.error();
    GroundSample sample = sampled.value();
    if (!std::isfinite(sample.height_m) || !finite3(sample.normal) ||
        length(sample.normal) < kEps)
      return make_error(ErrorCode::InvalidArgument,
                        "foot ik ground sample invalid");
    sample.normal = normalize_or(sample.normal, {0, 1, 0});
    const AnimVec3 target{ankle.x, sample.height_m + params.ankle_height_m,
                          ankle.z};
    const float reach = length(sub(pos[chain.knee], pos[chain.hip])) +
                        length(sub(ankle, pos[chain.knee]));
    worst_deficit =
        std::max(worst_deficit, length(sub(target, pos[chain.hip])) - reach);
    pending.push_back({sample, target});
  }

  // 0.1mm deadband: exactly-extended legs must not drop
  // the pelvis on float residue.
  const float drop = worst_deficit <= 1e-4f
                         ? 0.0f
                         : std::clamp(worst_deficit, 0.0f,
                                      params.max_pelvis_drop_m) *
                               w;
  work[root_joint].translation.y -= drop;
  // Targets were sampled pre-drop in model space; ground
  // does not move with the pelvis, targets stay fixed.

  FootIkReport out;
  out.pelvis_drop_m = drop;
  for (std::size_t i = 0; i < chains.size(); ++i) {
    TwoBoneIkReport leg;
    if (auto s = solve_two_bone_ik(skeleton, chains[i], pending[i].target, w,
                                   &work, &leg);
        !s)
      return s;
    if (params.align_foot_to_normal && w > 0) {
      fk(skeleton, work, &pos, &rot);
      const AnimVec3 up = qrotate(rot[chains[i].ankle], AnimVec3{0, 1, 0});
      const AnimQuat delta = rotation_between(
          normalize_or(up, {0, 1, 0}), pending[i].sample.normal);
      apply_global_delta(
          skeleton, chains[i].ankle, delta,
          w * std::clamp(params.foot_align_weight, 0.0f, 1.0f), &work);
    }
    fk(skeleton, work, &pos, &rot);
    FootIkFootResult foot;
    foot.ground_height_m = pending[i].sample.height_m;
    foot.target = pending[i].target;
    foot.ankle_error_m = length(sub(pos[chains[i].ankle], pending[i].target));
    foot.reached = foot.ankle_error_m <= 1e-3f;
    out.feet.push_back(foot);
  }
  if (report != nullptr) *report = out;
  *pose = std::move(work);
  return Status{};
}

}  // namespace wf::framework
