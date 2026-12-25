#pragma once

// Shuttleforge framework: channel animation sampling,
// masked/additive blending, FK + skin palette, strict CPU
// skinning (2026-12-25, clean-room).
//
// Complements animation.h (Q13 whole-pose keys, linear
// sampling, layers, bind-derived CPU skinning) and
// animation_ext.h (IK / transitions / events) with the
// channel-level model glTF uses: per-joint translation /
// rotation / scale channels, STEP / LINEAR / CUBICSPLINE
// (cubic Hermite with in/out tangents) interpolation,
// root-motion extraction, per-joint float blend masks,
// true additive rotation deltas, explicit world matrices
// and inverse-bind skin palettes (so imported
// inverseBindMatrices can be used verbatim), and a
// strict-weight CPU linear-blend skinning reference.
//
// Pipeline order contract: sample/blend pose (local TRS)
// -> apply IK pose corrections (local rotation deltas)
// -> FK world matrices -> skin palette -> skin vertices.
// Corrections after palette construction would be lost;
// skin_with_corrections() encodes the order.
//
// Deterministic CPU reference only. GPU skinning, visual
// quality and real model files are NOT_VERIFIED.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/animation.h"

namespace wf::framework {

// Row-major 4x4, column-vector convention: p' = M * p.
struct AnimMat4 {
  std::array<std::array<float, 4>, 4> m{{
      {{1, 0, 0, 0}}, {{0, 1, 0, 0}}, {{0, 0, 1, 0}}, {{0, 0, 0, 1}}}};
  static AnimMat4 identity() { return AnimMat4{}; }
  // glTF matrices are column-major; convert verbatim.
  static AnimMat4 from_column_major(const std::array<float, 16>& c) {
    AnimMat4 out;
    for (int r = 0; r < 4; ++r)
      for (int col = 0; col < 4; ++col) out.m[r][col] = c[col * 4 + r];
    return out;
  }
  std::array<float, 16> to_column_major() const {
    std::array<float, 16> c{};
    for (int r = 0; r < 4; ++r)
      for (int col = 0; col < 4; ++col) c[col * 4 + r] = m[r][col];
    return c;
  }
};

namespace anim_clip_detail {
inline bool finite3(AnimVec3 v) {
  return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
inline bool finite4(AnimQuat q) {
  return std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
         std::isfinite(q.w);
}
inline float quat_len(AnimQuat q) {
  return std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
}
inline AnimQuat quat_normalize(AnimQuat q) {
  float len = quat_len(q);
  if (!(len > 1e-12f)) return AnimQuat{};
  return {q.x / len, q.y / len, q.z / len, q.w / len};
}
inline AnimQuat quat_mul(AnimQuat a, AnimQuat b) {  // apply b, then a
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
          a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
          a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline AnimQuat quat_conjugate(AnimQuat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline AnimQuat quat_slerp(AnimQuat a, AnimQuat b, float t) {
  a = quat_normalize(a);
  b = quat_normalize(b);
  float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (dot < 0) {
    b = {-b.x, -b.y, -b.z, -b.w};
    dot = -dot;
  }
  if (dot > 0.9995f)
    return quat_normalize({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                           a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t});
  float theta = std::acos(std::clamp(dot, -1.0f, 1.0f));
  float s = std::sin(theta);
  float wa = std::sin((1.0f - t) * theta) / s;
  float wb = std::sin(t * theta) / s;
  return {a.x * wa + b.x * wb, a.y * wa + b.y * wb, a.z * wa + b.z * wb,
          a.w * wa + b.w * wb};
}
inline AnimVec3 vec_lerp(AnimVec3 a, AnimVec3 b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
          a.z + (b.z - a.z) * t};
}
// Cubic Hermite basis (glTF CUBICSPLINE): tangents are
// derivatives w.r.t. time, scaled by the segment length.
inline float hermite(float p0, float m0_out, float p1, float m1_in,
                     float dt, float t) {
  float t2 = t * t, t3 = t2 * t;
  return (2 * t3 - 3 * t2 + 1) * p0 + dt * (t3 - 2 * t2 + t) * m0_out +
         (-2 * t3 + 3 * t2) * p1 + dt * (t3 - t2) * m1_in;
}
inline AnimVec3 hermite3(AnimVec3 p0, AnimVec3 m0, AnimVec3 p1, AnimVec3 m1,
                         float dt, float t) {
  return {hermite(p0.x, m0.x, p1.x, m1.x, dt, t),
          hermite(p0.y, m0.y, p1.y, m1.y, dt, t),
          hermite(p0.z, m0.z, p1.z, m1.z, dt, t)};
}
inline AnimQuat hermite4(AnimQuat p0, AnimQuat m0, AnimQuat p1, AnimQuat m1,
                         float dt, float t) {
  // Component-wise, then normalize (glTF spec behaviour).
  return quat_normalize({hermite(p0.x, m0.x, p1.x, m1.x, dt, t),
                         hermite(p0.y, m0.y, p1.y, m1.y, dt, t),
                         hermite(p0.z, m0.z, p1.z, m1.z, dt, t),
                         hermite(p0.w, m0.w, p1.w, m1.w, dt, t)});
}
inline AnimMat4 mat_mul(const AnimMat4& a, const AnimMat4& b) {
  AnimMat4 out;
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c) {
      float s = 0;
      for (int k = 0; k < 4; ++k) s += a.m[r][k] * b.m[k][c];
      out.m[r][c] = s;
    }
  return out;
}
inline AnimMat4 mat_from_pose(const JointPose& p) {
  AnimQuat q = quat_normalize(p.rotation);
  float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
  float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
  float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
  AnimMat4 o;
  o.m[0] = {{(1 - 2 * (yy + zz)) * p.scale.x, 2 * (xy - wz) * p.scale.y,
             2 * (xz + wy) * p.scale.z, p.translation.x}};
  o.m[1] = {{2 * (xy + wz) * p.scale.x, (1 - 2 * (xx + zz)) * p.scale.y,
             2 * (yz - wx) * p.scale.z, p.translation.y}};
  o.m[2] = {{2 * (xz - wy) * p.scale.x, 2 * (yz + wx) * p.scale.y,
             (1 - 2 * (xx + yy)) * p.scale.z, p.translation.z}};
  o.m[3] = {{0, 0, 0, 1}};
  return o;
}
// General inverse via Gauss-Jordan in double; false if
// singular. Deterministic partial pivoting.
inline bool mat_invert(const AnimMat4& in, AnimMat4* out) {
  double a[4][8];
  for (int r = 0; r < 4; ++r) {
    for (int c = 0; c < 4; ++c) a[r][c] = in.m[r][c];
    for (int c = 0; c < 4; ++c) a[r][4 + c] = (r == c) ? 1.0 : 0.0;
  }
  for (int col = 0; col < 4; ++col) {
    int pivot = col;
    for (int r = col + 1; r < 4; ++r)
      if (std::fabs(a[r][col]) > std::fabs(a[pivot][col])) pivot = r;
    if (std::fabs(a[pivot][col]) < 1e-12) return false;
    if (pivot != col)
      for (int c = 0; c < 8; ++c) std::swap(a[pivot][c], a[col][c]);
    double d = a[col][col];
    for (int c = 0; c < 8; ++c) a[col][c] /= d;
    for (int r = 0; r < 4; ++r) {
      if (r == col) continue;
      double f = a[r][col];
      for (int c = 0; c < 8; ++c) a[r][c] -= f * a[col][c];
    }
  }
  for (int r = 0; r < 4; ++r)
    for (int c = 0; c < 4; ++c)
      out->m[r][c] = static_cast<float>(a[r][4 + c]);
  return true;
}
inline AnimVec3 xform_point(const AnimMat4& m, AnimVec3 p) {
  return {m.m[0][0] * p.x + m.m[0][1] * p.y + m.m[0][2] * p.z + m.m[0][3],
          m.m[1][0] * p.x + m.m[1][1] * p.y + m.m[1][2] * p.z + m.m[1][3],
          m.m[2][0] * p.x + m.m[2][1] * p.y + m.m[2][2] * p.z + m.m[2][3]};
}
inline AnimVec3 xform_dir(const AnimMat4& m, AnimVec3 p) {
  return {m.m[0][0] * p.x + m.m[0][1] * p.y + m.m[0][2] * p.z,
          m.m[1][0] * p.x + m.m[1][1] * p.y + m.m[1][2] * p.z,
          m.m[2][0] * p.x + m.m[2][1] * p.y + m.m[2][2] * p.z};
}
inline AnimVec3 quat_rotate(AnimQuat q, AnimVec3 v) {
  AnimVec3 u{q.x, q.y, q.z};
  AnimVec3 t{2 * (u.y * v.z - u.z * v.y), 2 * (u.z * v.x - u.x * v.z),
             2 * (u.x * v.y - u.y * v.x)};
  return {v.x + q.w * t.x + (u.y * t.z - u.z * t.y),
          v.y + q.w * t.y + (u.z * t.x - u.x * t.z),
          v.z + q.w * t.z + (u.x * t.y - u.y * t.x)};
}
}  // namespace anim_clip_detail

// --- Channel clip --------------------------------------
enum class AnimPath : std::uint8_t { Translation, Rotation, Scale };
enum class AnimInterp : std::uint8_t { Step, Linear, CubicSpline };

struct Vec3Key {
  float time_s = 0;
  AnimVec3 value;
  AnimVec3 in_tangent;   // CubicSpline only
  AnimVec3 out_tangent;  // CubicSpline only
};
struct QuatKey {
  float time_s = 0;
  AnimQuat value;
  AnimQuat in_tangent{0, 0, 0, 0};
  AnimQuat out_tangent{0, 0, 0, 0};
};
struct AnimChannel {
  std::size_t joint = 0;
  AnimPath path = AnimPath::Translation;
  AnimInterp interp = AnimInterp::Linear;
  std::vector<Vec3Key> vec_keys;    // Translation / Scale
  std::vector<QuatKey> quat_keys;   // Rotation
};
struct ChannelClip {
  std::string name;
  float duration_s = 0;
  bool loop = true;
  std::vector<AnimChannel> channels;

  Status validate(const Skeleton& skeleton) const {
    using namespace anim_clip_detail;
    if (name.empty())
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: clip has no name");
    if (!(duration_s > 0) || !std::isfinite(duration_s))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: clip duration must be positive: " +
                            name);
    for (const AnimChannel& ch : channels) {
      if (ch.joint >= skeleton.joint_count())
        return make_error(ErrorCode::OutOfRange,
                          "anim_clip: channel joint out of range: " + name);
      if (ch.path == AnimPath::Rotation) {
        if (!ch.vec_keys.empty() || ch.quat_keys.empty())
          return make_error(ErrorCode::InvalidArgument,
                            "anim_clip: rotation channel needs quat keys: " +
                                name);
        for (std::size_t i = 0; i < ch.quat_keys.size(); ++i) {
          const QuatKey& k = ch.quat_keys[i];
          if (!std::isfinite(k.time_s) || k.time_s < 0 ||
              k.time_s > duration_s || !finite4(k.value) ||
              !finite4(k.in_tangent) || !finite4(k.out_tangent))
            return make_error(ErrorCode::InvalidArgument,
                              "anim_clip: quat key invalid: " + name);
          float len = quat_len(k.value);
          if (len < 0.5f || len > 1.5f)
            return make_error(ErrorCode::InvalidArgument,
                              "anim_clip: quat key not near unit: " + name);
          if (i && !(k.time_s > ch.quat_keys[i - 1].time_s))
            return make_error(ErrorCode::InvalidArgument,
                              "anim_clip: key times not strictly "
                              "increasing: " +
                                  name);
        }
      } else {
        if (!ch.quat_keys.empty() || ch.vec_keys.empty())
          return make_error(ErrorCode::InvalidArgument,
                            "anim_clip: translation/scale channel needs "
                            "vec3 keys: " +
                                name);
        for (std::size_t i = 0; i < ch.vec_keys.size(); ++i) {
          const Vec3Key& k = ch.vec_keys[i];
          if (!std::isfinite(k.time_s) || k.time_s < 0 ||
              k.time_s > duration_s || !finite3(k.value) ||
              !finite3(k.in_tangent) || !finite3(k.out_tangent))
            return make_error(ErrorCode::InvalidArgument,
                              "anim_clip: vec3 key invalid: " + name);
          if (i && !(k.time_s > ch.vec_keys[i - 1].time_s))
            return make_error(ErrorCode::InvalidArgument,
                              "anim_clip: key times not strictly "
                              "increasing: " +
                                  name);
        }
      }
    }
    return Status{};
  }
};

// Normalized clip time: loop wraps into [0, duration),
// non-loop clamps to [0, duration]. Exact duration wraps
// to 0 when looping (seam), stays at end when clamped.
inline float normalize_clip_time(float time_s, float duration_s, bool loop) {
  if (!loop) return std::clamp(time_s, 0.0f, duration_s);
  float t = std::fmod(time_s, duration_s);
  if (t < 0) t += duration_s;
  return t;
}

namespace anim_clip_detail {
inline AnimVec3 sample_vec_channel(const AnimChannel& ch, float t) {
  const auto& keys = ch.vec_keys;
  if (t <= keys.front().time_s) return keys.front().value;
  if (t >= keys.back().time_s) return keys.back().value;
  std::size_t hi = 1;
  while (keys[hi].time_s < t) ++hi;
  const Vec3Key& a = keys[hi - 1];
  const Vec3Key& b = keys[hi];
  if (ch.interp == AnimInterp::Step) return a.value;
  float dt = b.time_s - a.time_s;
  float f = (t - a.time_s) / dt;
  if (ch.interp == AnimInterp::Linear) return vec_lerp(a.value, b.value, f);
  return hermite3(a.value, a.out_tangent, b.value, b.in_tangent, dt, f);
}
inline AnimQuat sample_quat_channel(const AnimChannel& ch, float t) {
  const auto& keys = ch.quat_keys;
  if (t <= keys.front().time_s) return quat_normalize(keys.front().value);
  if (t >= keys.back().time_s) return quat_normalize(keys.back().value);
  std::size_t hi = 1;
  while (keys[hi].time_s < t) ++hi;
  const QuatKey& a = keys[hi - 1];
  const QuatKey& b = keys[hi];
  if (ch.interp == AnimInterp::Step) return quat_normalize(a.value);
  float dt = b.time_s - a.time_s;
  float f = (t - a.time_s) / dt;
  if (ch.interp == AnimInterp::Linear)
    return quat_slerp(a.value, b.value, f);
  return hermite4(a.value, a.out_tangent, b.value, b.in_tangent, dt, f);
}
}  // namespace anim_clip_detail

struct RootMotion {
  AnimVec3 translation_delta;  // root translation(t) - translation(0)
  AnimQuat rotation_delta;     // rotation(t) * inverse(rotation(0))
  bool extracted = false;      // pose root held at clip-start translation
};
struct SampleOptions {
  std::int32_t root_joint = -1;  // -1 = first parentless joint
  // When true, the root joint's translation in the output
  // pose is held at its clip-start value and the motion is
  // reported in RootMotion for the caller to apply to the
  // entity transform (apply_root_motion). When false the
  // motion stays in the pose; delta is still reported.
  bool extract_root_motion = false;
};

// Samples all channels into a local TRS pose starting from
// bind pose for unchannelled joints/components. Later
// channels for the same joint+path overwrite earlier ones
// (documented, deterministic).
inline Status sample_channel_clip(const Skeleton& skeleton,
                                  const ChannelClip& clip, float time_s,
                                  std::vector<JointPose>* out_pose,
                                  RootMotion* out_root = nullptr,
                                  SampleOptions options = {}) {
  using namespace anim_clip_detail;
  if (!out_pose || !std::isfinite(time_s))
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: sample args invalid");
  if (auto s = skeleton.validate(); !s) return s;
  if (auto s = clip.validate(skeleton); !s) return s;
  std::int32_t root = options.root_joint;
  if (root < 0) {
    for (std::size_t i = 0; i < skeleton.parents.size(); ++i)
      if (skeleton.parents[i] < 0) {
        root = static_cast<std::int32_t>(i);
        break;
      }
  }
  if (root < 0 || root >= static_cast<std::int32_t>(skeleton.joint_count()))
    return make_error(ErrorCode::OutOfRange, "anim_clip: root joint invalid");
  float t = normalize_clip_time(time_s, clip.duration_s, clip.loop);
  auto sample_at = [&](float tt, std::vector<JointPose>* pose) {
    *pose = skeleton.bind_pose;
    for (const AnimChannel& ch : clip.channels) {
      JointPose& dst = (*pose)[ch.joint];
      switch (ch.path) {
        case AnimPath::Translation:
          dst.translation = sample_vec_channel(ch, tt);
          break;
        case AnimPath::Scale:
          dst.scale = sample_vec_channel(ch, tt);
          break;
        case AnimPath::Rotation:
          dst.rotation = sample_quat_channel(ch, tt);
          break;
      }
    }
  };
  std::vector<JointPose> pose, start;
  sample_at(t, &pose);
  sample_at(0.0f, &start);
  RootMotion rm;
  const JointPose& r_now = pose[static_cast<std::size_t>(root)];
  const JointPose& r_start = start[static_cast<std::size_t>(root)];
  rm.translation_delta = {r_now.translation.x - r_start.translation.x,
                          r_now.translation.y - r_start.translation.y,
                          r_now.translation.z - r_start.translation.z};
  rm.rotation_delta = quat_normalize(quat_mul(
      r_now.rotation, quat_conjugate(quat_normalize(r_start.rotation))));
  rm.extracted = options.extract_root_motion;
  if (options.extract_root_motion)
    pose[static_cast<std::size_t>(root)].translation = r_start.translation;
  *out_pose = std::move(pose);
  if (out_root) *out_root = rm;
  return Status{};
}

// Applies extracted root motion to an entity transform:
// position advances by the delta rotated into entity
// space, orientation composes with the rotation delta.
inline void apply_root_motion(AnimVec3* entity_position,
                              AnimQuat* entity_rotation,
                              const RootMotion& motion) {
  using namespace anim_clip_detail;
  AnimVec3 world_delta =
      quat_rotate(quat_normalize(*entity_rotation), motion.translation_delta);
  entity_position->x += world_delta.x;
  entity_position->y += world_delta.y;
  entity_position->z += world_delta.z;
  *entity_rotation = quat_normalize(
      quat_mul(quat_normalize(*entity_rotation), motion.rotation_delta));
}

// --- Masked blend / additive ---------------------------
namespace anim_clip_detail {
inline Status check_blend_args(std::size_t joints, float weight,
                               const std::vector<float>& mask,
                               const char* what) {
  if (!std::isfinite(weight) || weight < 0 || weight > 1)
    return make_error(ErrorCode::InvalidArgument,
                      std::string("anim_clip: ") + what +
                          " weight outside [0,1] (rejected, not clamped)");
  if (!mask.empty() && mask.size() != joints)
    return make_error(ErrorCode::InvalidArgument,
                      std::string("anim_clip: ") + what + " mask size");
  for (float m : mask)
    if (!std::isfinite(m) || m < 0 || m > 1)
      return make_error(ErrorCode::InvalidArgument,
                        std::string("anim_clip: ") + what +
                            " mask entry outside [0,1]");
  return Status{};
}
inline JointPose lerp_pose(const JointPose& a, const JointPose& b, float t) {
  JointPose out;
  out.translation = vec_lerp(a.translation, b.translation, t);
  out.rotation = quat_slerp(a.rotation, b.rotation, t);
  out.scale = vec_lerp(a.scale, b.scale, t);
  return out;
}
}  // namespace anim_clip_detail

// out = a + (b - a) * (weight * mask[joint]); empty mask
// = all ones. Mask 0 joints keep a exactly (upper/lower
// body split); weight/mask outside [0,1] named-rejected.
inline Status blend_masked(const std::vector<JointPose>& a,
                           const std::vector<JointPose>& b, float weight,
                           const std::vector<float>& mask,
                           std::vector<JointPose>* out) {
  using namespace anim_clip_detail;
  if (!out || a.size() != b.size() || a.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: blend pose size mismatch");
  if (auto s = check_blend_args(a.size(), weight, mask, "blend"); !s)
    return s;
  std::vector<JointPose> result(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) {
    float w = weight * (mask.empty() ? 1.0f : mask[i]);
    result[i] = (w == 0.0f) ? a[i] : lerp_pose(a[i], b[i], w);
  }
  *out = std::move(result);
  return Status{};
}

// Additive layer: base += (additive - reference) * w for
// translation; scale multiplies by lerp(1, add/ref, w);
// rotation composes slerp(identity, add * inverse(ref), w)
// in front of base rotation. Reference scale components
// must be non-zero. Masked like blend_masked.
inline Status apply_additive(const std::vector<JointPose>& additive,
                             const std::vector<JointPose>& reference,
                             float weight, const std::vector<float>& mask,
                             std::vector<JointPose>* base) {
  using namespace anim_clip_detail;
  if (!base || additive.size() != reference.size() ||
      base->size() != additive.size() || additive.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: additive pose size mismatch");
  if (auto s = check_blend_args(additive.size(), weight, mask, "additive");
      !s)
    return s;
  for (const JointPose& r : reference)
    if (r.scale.x == 0 || r.scale.y == 0 || r.scale.z == 0)
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: additive reference scale has zero");
  std::vector<JointPose> result = *base;
  for (std::size_t i = 0; i < result.size(); ++i) {
    float w = weight * (mask.empty() ? 1.0f : mask[i]);
    if (w == 0.0f) continue;
    JointPose& dst = result[i];
    const JointPose& add = additive[i];
    const JointPose& ref = reference[i];
    dst.translation.x += (add.translation.x - ref.translation.x) * w;
    dst.translation.y += (add.translation.y - ref.translation.y) * w;
    dst.translation.z += (add.translation.z - ref.translation.z) * w;
    dst.scale.x *= 1.0f + (add.scale.x / ref.scale.x - 1.0f) * w;
    dst.scale.y *= 1.0f + (add.scale.y / ref.scale.y - 1.0f) * w;
    dst.scale.z *= 1.0f + (add.scale.z / ref.scale.z - 1.0f) * w;
    AnimQuat delta = quat_normalize(quat_mul(
        quat_normalize(add.rotation),
        quat_conjugate(quat_normalize(ref.rotation))));
    AnimQuat scaled = quat_slerp(AnimQuat{}, delta, w);
    dst.rotation =
        quat_normalize(quat_mul(scaled, quat_normalize(dst.rotation)));
  }
  *base = std::move(result);
  return Status{};
}

// --- FK, inverse bind, palette, skinning ---------------
inline Status compute_world_matrices(const Skeleton& skeleton,
                                     const std::vector<JointPose>& pose,
                                     std::vector<AnimMat4>* out_world) {
  using namespace anim_clip_detail;
  if (!out_world || pose.size() != skeleton.joint_count())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: fk pose size mismatch");
  if (auto s = skeleton.validate(); !s) return s;
  std::vector<AnimMat4> world(pose.size());
  for (std::size_t i = 0; i < pose.size(); ++i) {
    AnimMat4 local = mat_from_pose(pose[i]);
    std::int32_t parent = skeleton.parents[i];
    world[i] = parent < 0
                   ? local
                   : mat_mul(world[static_cast<std::size_t>(parent)], local);
  }
  *out_world = std::move(world);
  return Status{};
}

// Inverse bind from the skeleton bind pose. Imported
// glTF inverseBindMatrices may be used directly instead
// (AnimMat4::from_column_major) -- palette builder takes
// either.
inline Status compute_inverse_bind(const Skeleton& skeleton,
                                   std::vector<AnimMat4>* out_inverse_bind) {
  using namespace anim_clip_detail;
  if (!out_inverse_bind)
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: inverse bind out null");
  std::vector<AnimMat4> world;
  if (auto s = compute_world_matrices(skeleton, skeleton.bind_pose, &world);
      !s)
    return s;
  std::vector<AnimMat4> inv(world.size());
  for (std::size_t i = 0; i < world.size(); ++i)
    if (!mat_invert(world[i], &inv[i]))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: bind pose singular at joint " +
                            skeleton.joint_names[i]);
  *out_inverse_bind = std::move(inv);
  return Status{};
}

inline Status build_skin_palette(
    const std::vector<AnimMat4>& world,
    const std::vector<AnimMat4>& inverse_bind,
    std::vector<AnimMat4>* out_palette) {
  using namespace anim_clip_detail;
  if (!out_palette || world.size() != inverse_bind.size() || world.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: palette size mismatch");
  std::vector<AnimMat4> palette(world.size());
  for (std::size_t i = 0; i < world.size(); ++i)
    palette[i] = mat_mul(world[i], inverse_bind[i]);
  *out_palette = std::move(palette);
  return Status{};
}

// CPU linear-blend skinning against an explicit palette.
// At most 4 influences (SkinVertex). Weights must be
// finite, >= 0, joint indices in range when weight > 0.
// strict_weights: |sum - 1| <= 1e-3 required, else named
// rejection (never silently fixed); non-strict normalizes
// by the sum (sum must be > 0). Normals renormalized;
// zero-length skinned normal named-rejected. Out untouched
// on failure.
inline Status skin_vertices_cpu(const std::vector<AnimMat4>& palette,
                                const std::vector<SkinVertex>& vertices,
                                bool strict_weights,
                                std::vector<SkinnedVertex>* out) {
  using namespace anim_clip_detail;
  if (!out || palette.empty() || vertices.empty())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: skin args empty");
  std::vector<SkinnedVertex> result;
  result.reserve(vertices.size());
  for (const SkinVertex& v : vertices) {
    if (!finite3(v.position) || !finite3(v.normal))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: skin vertex non-finite");
    float sum = 0;
    for (int k = 0; k < 4; ++k) {
      if (!std::isfinite(v.weights[k]) || v.weights[k] < 0)
        return make_error(ErrorCode::InvalidArgument,
                          "anim_clip: skin weight must be finite and >= 0");
      if (v.weights[k] > 0 &&
          (v.joints[k] < 0 ||
           v.joints[k] >= static_cast<std::int32_t>(palette.size())))
        return make_error(ErrorCode::OutOfRange,
                          "anim_clip: skin joint index out of palette");
      sum += v.weights[k];
    }
    if (!(sum > 0))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: skin weights sum to zero");
    if (strict_weights && std::fabs(sum - 1.0f) > 1e-3f)
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: skin weights not normalized (strict)");
    AnimVec3 pos{0, 0, 0}, nrm{0, 0, 0};
    for (int k = 0; k < 4; ++k) {
      if (v.weights[k] <= 0) continue;
      float w = v.weights[k] / sum;
      const AnimMat4& m = palette[static_cast<std::size_t>(v.joints[k])];
      AnimVec3 p = xform_point(m, v.position);
      AnimVec3 d = xform_dir(m, v.normal);
      pos.x += p.x * w; pos.y += p.y * w; pos.z += p.z * w;
      nrm.x += d.x * w; nrm.y += d.y * w; nrm.z += d.z * w;
    }
    float len = std::sqrt(nrm.x * nrm.x + nrm.y * nrm.y + nrm.z * nrm.z);
    if (!(len > 1e-12f))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: skinned normal degenerate");
    result.push_back(
        {pos, {nrm.x / len, nrm.y / len, nrm.z / len}});
  }
  *out = std::move(result);
  return Status{};
}

// IK / aim corrections as local rotation deltas, applied
// to the sampled pose BEFORE FK and palette building.
// (animation_ext solvers return positions/quaternions;
// converting a solver result to a local delta is the
// caller's rig-specific step, documented not hidden.)
struct PoseCorrection {
  std::size_t joint = 0;
  AnimQuat rotation_delta;  // composed in front of local rotation
};

inline Status apply_pose_corrections(
    const std::vector<PoseCorrection>& corrections,
    std::vector<JointPose>* pose) {
  using namespace anim_clip_detail;
  if (!pose || pose->empty())
    return make_error(ErrorCode::InvalidArgument,
                      "anim_clip: correction pose empty");
  for (const PoseCorrection& c : corrections) {
    if (c.joint >= pose->size() || !finite4(c.rotation_delta) ||
        quat_len(c.rotation_delta) < 0.5f)
      return make_error(ErrorCode::InvalidArgument,
                        "anim_clip: pose correction invalid");
  }
  for (const PoseCorrection& c : corrections) {
    JointPose& dst = (*pose)[c.joint];
    dst.rotation = quat_normalize(quat_mul(
        quat_normalize(c.rotation_delta), quat_normalize(dst.rotation)));
  }
  return Status{};
}

// Full order-encoded pipeline: corrections -> FK ->
// palette -> skin. Pose passed by value (corrected copy).
inline Status skin_with_corrections(
    const Skeleton& skeleton, std::vector<JointPose> pose,
    const std::vector<PoseCorrection>& corrections,
    const std::vector<AnimMat4>& inverse_bind,
    const std::vector<SkinVertex>& vertices, bool strict_weights,
    std::vector<SkinnedVertex>* out) {
  if (auto s = apply_pose_corrections(corrections, &pose); !s) return s;
  std::vector<AnimMat4> world, palette;
  if (auto s = compute_world_matrices(skeleton, pose, &world); !s) return s;
  if (auto s = build_skin_palette(world, inverse_bind, &palette); !s)
    return s;
  return skin_vertices_cpu(palette, vertices, strict_weights, out);
}

}  // namespace wf::framework
