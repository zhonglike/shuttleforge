#pragma once

// Shuttleforge framework: animation deepening
// (2026-12-25, UE5 capability-gap follow-up, clean-room).
// Complements animation.h (Q13 clips/state machine) and
// foot_ik.h (pose-space two-bone foot planting) with:
// position-space two-bone IK with joint-angle limits
// (arms/hands), FABRIK multi-bone chains, look-at / aim
// distribution across spine+head joints, a transition
// planner (priority, interrupt rules, min-time-in-state,
// crossfade curves) feeding the existing state machine,
// and a normalized-time animation event track with
// loop-safe exactly-once firing. Deterministic CPU
// reference; no renderer/GPU/visual claim (real GPU
// NOT_VERIFIED), no Control-Rig-style node graph.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "weftforge/core/result.h"
#include "weftforge/framework/animation.h"

namespace wf::framework {

namespace anim_ext_detail {
inline AnimVec3 add(AnimVec3 a, AnimVec3 b) {
  return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline AnimVec3 sub(AnimVec3 a, AnimVec3 b) {
  return {a.x - b.x, a.y - b.y, a.z - b.z};
}
inline AnimVec3 scale(AnimVec3 a, float s) {
  return {a.x * s, a.y * s, a.z * s};
}
inline float dot(AnimVec3 a, AnimVec3 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline AnimVec3 cross(AnimVec3 a, AnimVec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
}
inline float length(AnimVec3 a) { return std::sqrt(dot(a, a)); }
inline AnimVec3 normalize_or(AnimVec3 a, AnimVec3 fallback) {
  float len = length(a);
  return len > 1e-8f ? scale(a, 1.0f / len) : fallback;
}
inline bool finite(AnimVec3 a) {
  return std::isfinite(a.x) && std::isfinite(a.y) && std::isfinite(a.z);
}
inline AnimQuat quat_axis_angle(AnimVec3 axis_unit, float angle_rad) {
  float half = angle_rad * 0.5f;
  float s = std::sin(half);
  return {axis_unit.x * s, axis_unit.y * s, axis_unit.z * s, std::cos(half)};
}
inline AnimQuat quat_mul(AnimQuat a, AnimQuat b) {  // apply b, then a
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
          a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
          a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
          a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline AnimVec3 quat_rotate(AnimQuat q, AnimVec3 v) {
  AnimVec3 u{q.x, q.y, q.z};
  AnimVec3 t = scale(cross(u, v), 2.0f);
  return add(add(v, scale(t, q.w)), cross(u, t));
}
}  // namespace anim_ext_detail

// --- Two-bone IK in position space, with limits -------
struct TwoBoneChainResult {
  AnimVec3 mid;              // elbow/knee position
  AnimVec3 end;              // wrist/ankle position (clamped target)
  bool reached = false;      // end within 1mm of raw target
  float end_error_m = 0;
  float interior_angle_deg = 0;  // angle at mid between the bones
  bool limit_clamped = false;
};
struct TwoBoneLimits {
  // Interior angle at the mid joint: 180 = fully straight.
  float min_interior_deg = 10.0f;   // max fold
  float max_interior_deg = 175.0f;  // near-straight cap (anti-flip)
};

// Law-of-cosines solve. Target distance is clamped to
// [d_min, d_max] implied by bone lengths AND angle
// limits; unreachable targets report reached=false and
// never stretch bones. Pole picks the bend plane side.
inline Result<TwoBoneChainResult> solve_two_bone_chain(
    AnimVec3 root, float len1, float len2, AnimVec3 target,
    AnimVec3 pole_direction, TwoBoneLimits limits = {}) {
  using namespace anim_ext_detail;
  if (!(len1 > 0) || !(len2 > 0) || !finite(root) || !finite(target))
    return make_error(ErrorCode::InvalidArgument,
                      "anim_ext: two-bone lengths/positions invalid");
  if (!(limits.min_interior_deg > 0) ||
      !(limits.max_interior_deg <= 180.0f) ||
      limits.min_interior_deg > limits.max_interior_deg)
    return make_error(ErrorCode::InvalidArgument,
                      "anim_ext: two-bone angle limits invalid");
  const float kDeg = 3.14159265358979f / 180.0f;
  auto dist_for_angle = [&](float deg) {
    float c = std::cos(deg * kDeg);
    return std::sqrt(std::max(0.0f, len1 * len1 + len2 * len2 -
                                        2.0f * len1 * len2 * c));
  };
  float d_min = std::max(dist_for_angle(limits.min_interior_deg),
                         std::fabs(len1 - len2) + 1e-5f);
  float d_max = std::min(dist_for_angle(limits.max_interior_deg),
                         len1 + len2 - 1e-5f);
  if (d_max < d_min) d_max = d_min;
  AnimVec3 to_target = sub(target, root);
  float raw_dist = length(to_target);
  AnimVec3 dir = normalize_or(to_target, {0, 0, 1});
  float dist = std::clamp(raw_dist, d_min, d_max);
  TwoBoneChainResult out;
  out.limit_clamped = std::fabs(dist - raw_dist) > 1e-6f;
  out.end = add(root, scale(dir, dist));
  out.end_error_m = length(sub(out.end, target));
  out.reached = out.end_error_m <= 0.001f;
  // Distance from root to mid's projection on dir.
  float a = (len1 * len1 - len2 * len2 + dist * dist) / (2.0f * dist);
  float h = std::sqrt(std::max(0.0f, len1 * len1 - a * a));
  AnimVec3 pole = sub(pole_direction, scale(dir, dot(pole_direction, dir)));
  AnimVec3 bend = normalize_or(pole, normalize_or(cross(dir, {0, 1, 0}),
                                                   {1, 0, 0}));
  out.mid = add(add(root, scale(dir, a)), scale(bend, h));
  AnimVec3 v1 = normalize_or(sub(root, out.mid), {0, 1, 0});
  AnimVec3 v2 = normalize_or(sub(out.end, out.mid), {0, 1, 0});
  out.interior_angle_deg =
      std::acos(std::clamp(dot(v1, v2), -1.0f, 1.0f)) / kDeg;
  return out;
}

// --- FABRIK multi-bone chain --------------------------
struct FabrikResult {
  std::vector<AnimVec3> joints;  // same size as input, root fixed
  bool reached = false;
  float end_error_m = 0;
  int iterations_used = 0;
};

// Forward-and-backward reaching. Bone lengths are taken
// from the input chain and preserved exactly (each pass
// re-projects). Unreachable targets stretch the chain
// straight toward the target. Deterministic: fixed
// iteration cap, no randomness.
inline Result<FabrikResult> solve_fabrik(
    const std::vector<AnimVec3>& chain, AnimVec3 target,
    int max_iterations = 16, float tolerance_m = 0.001f) {
  using namespace anim_ext_detail;
  if (chain.size() < 2 || max_iterations < 1 || !(tolerance_m > 0) ||
      !finite(target))
    return make_error(ErrorCode::InvalidArgument,
                      "anim_ext: fabrik chain/params invalid");
  std::vector<float> lens;
  float total = 0;
  for (std::size_t i = 1; i < chain.size(); ++i) {
    if (!finite(chain[i]))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_ext: fabrik non-finite joint");
    float l = length(sub(chain[i], chain[i - 1]));
    if (!(l > 0))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_ext: fabrik zero-length bone");
    lens.push_back(l);
    total += l;
  }
  FabrikResult out;
  out.joints = chain;
  AnimVec3 root = chain[0];
  float root_dist = length(sub(target, root));
  if (root_dist >= total) {  // stretch straight at target
    AnimVec3 dir = normalize_or(sub(target, root), {0, 0, 1});
    float acc = 0;
    for (std::size_t i = 1; i < out.joints.size(); ++i) {
      acc += lens[i - 1];
      out.joints[i] = add(root, scale(dir, acc));
    }
    out.end_error_m = length(sub(out.joints.back(), target));
    out.reached = out.end_error_m <= tolerance_m;
    return out;
  }
  for (int iter = 0; iter < max_iterations; ++iter) {
    out.iterations_used = iter + 1;
    // Backward: end at target, walk to root.
    out.joints.back() = target;
    for (std::size_t i = out.joints.size() - 1; i-- > 0;) {
      AnimVec3 dir = normalize_or(sub(out.joints[i], out.joints[i + 1]),
                                  {0, 1, 0});
      out.joints[i] = add(out.joints[i + 1], scale(dir, lens[i]));
    }
    // Forward: root pinned, walk to end.
    out.joints[0] = root;
    for (std::size_t i = 1; i < out.joints.size(); ++i) {
      AnimVec3 dir = normalize_or(sub(out.joints[i], out.joints[i - 1]),
                                  {0, 1, 0});
      out.joints[i] = add(out.joints[i - 1], scale(dir, lens[i - 1]));
    }
    out.end_error_m = length(sub(out.joints.back(), target));
    if (out.end_error_m <= tolerance_m) break;
  }
  out.reached = out.end_error_m <= tolerance_m;
  return out;
}

// --- Look-at / aim distribution -----------------------
struct LookAtResult {
  // Per-joint local rotations, same order as weights.
  std::vector<AnimQuat> joint_rotations;
  float applied_angle_deg = 0;  // after clamp and weight
  bool clamped = false;
};

// Rotates `forward` toward the target direction by at
// most max_angle_deg * weight, distributed across joints
// by normalized weights (e.g. spine 0.3 / neck 0.3 /
// head 0.4). Composing the returned rotations in order
// yields the total rotation. Behind-target (>90 deg)
// still clamps to max_angle instead of flipping.
inline Result<LookAtResult> solve_look_at(
    AnimVec3 forward, AnimVec3 to_target, float max_angle_deg, float weight,
    const std::vector<float>& joint_weights) {
  using namespace anim_ext_detail;
  if (joint_weights.empty() || !(max_angle_deg >= 0) ||
      max_angle_deg > 180.0f || weight < 0 || weight > 1 ||
      !finite(forward) || !finite(to_target) || length(forward) < 1e-8f ||
      length(to_target) < 1e-8f)
    return make_error(ErrorCode::InvalidArgument,
                      "anim_ext: look-at params invalid");
  float wsum = 0;
  for (float w : joint_weights) {
    if (!(w >= 0) || !std::isfinite(w))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_ext: look-at joint weight invalid");
    wsum += w;
  }
  if (!(wsum > 0))
    return make_error(ErrorCode::InvalidArgument,
                      "anim_ext: look-at joint weights sum to zero");
  const float kDeg = 3.14159265358979f / 180.0f;
  AnimVec3 f = normalize_or(forward, {0, 0, 1});
  AnimVec3 t = normalize_or(to_target, f);
  float angle = std::acos(std::clamp(dot(f, t), -1.0f, 1.0f)) / kDeg;
  float applied = std::min(angle, max_angle_deg) * weight;
  AnimVec3 axis = cross(f, t);
  if (length(axis) < 1e-6f)  // parallel or anti-parallel
    axis = normalize_or(cross(f, {0, 1, 0}), {1, 0, 0});
  axis = normalize_or(axis, {1, 0, 0});
  LookAtResult out;
  out.applied_angle_deg = applied;
  out.clamped = angle > max_angle_deg;
  for (float w : joint_weights)
    out.joint_rotations.push_back(
        quat_axis_angle(axis, applied * (w / wsum) * kDeg));
  return out;
}

// --- Transition planner (priority / interrupt / curve) -
enum class CrossfadeCurve : std::uint8_t { Linear, Smoothstep, EaseInOut };

inline float crossfade_weight(CrossfadeCurve curve, float t01) {
  float t = std::clamp(t01, 0.0f, 1.0f);
  switch (curve) {
    case CrossfadeCurve::Linear: return t;
    case CrossfadeCurve::Smoothstep: return t * t * (3.0f - 2.0f * t);
    case CrossfadeCurve::EaseInOut:
      return t < 0.5f ? 2.0f * t * t
                      : 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;
  }
  return t;
}

struct TransitionRule {
  std::string from_state;   // empty = any state
  std::string to_state;
  std::string condition;    // named bool parameter
  int priority = 0;         // higher wins; ties: earliest rule
  float crossfade_s = 0.2f;
  CrossfadeCurve curve = CrossfadeCurve::Smoothstep;
  float min_time_in_state_s = 0;  // gate against thrash
  bool can_interrupt = false;     // may fire mid-crossfade
};

class TransitionPlanner {
 public:
  Status add_rule(TransitionRule rule) {
    if (rule.to_state.empty() || rule.condition.empty() ||
        !(rule.crossfade_s >= 0) || !(rule.min_time_in_state_s >= 0))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_ext: transition rule invalid");
    rules_.push_back(std::move(rule));
    return Status{};
  }
  // Picks the winning rule or nullptr. While a crossfade
  // runs, only can_interrupt rules may fire.
  const TransitionRule* evaluate(
      const std::string& current_state, float time_in_state_s,
      bool transitioning,
      const std::vector<std::pair<std::string, bool>>& conditions) const {
    const TransitionRule* best = nullptr;
    for (const auto& rule : rules_) {
      if (!rule.from_state.empty() && rule.from_state != current_state)
        continue;
      if (rule.to_state == current_state) continue;
      if (time_in_state_s < rule.min_time_in_state_s) continue;
      if (transitioning && !rule.can_interrupt) continue;
      bool cond = false;
      for (const auto& [name, value] : conditions)
        if (name == rule.condition) cond = value;
      if (!cond) continue;
      if (!best || rule.priority > best->priority) best = &rule;
    }
    return best;
  }
  // Blend weights at crossfade progress t01; sum is 1.
  static std::pair<float, float> blend_weights(CrossfadeCurve curve,
                                               float t01) {
    float w = crossfade_weight(curve, t01);
    return {1.0f - w, w};
  }

 private:
  std::vector<TransitionRule> rules_;
};

// --- Animation event track ----------------------------
struct AnimEvent {
  float norm_time = 0;  // 0..1 within the clip
  std::string name;
  std::int32_t payload = 0;
};

// Stateful cursor: advance by normalized dt each update;
// events fire exactly once per loop iteration, in time
// order, including across the loop wrap. Non-looping
// tracks clamp at 1 and never refire.
class AnimEventCursor {
 public:
  Status init(std::vector<AnimEvent> events, bool loop) {
    for (const auto& e : events)
      if (!(e.norm_time >= 0.0f && e.norm_time <= 1.0f) || e.name.empty())
        return make_error(ErrorCode::InvalidArgument,
                          "anim_ext: event norm_time/name invalid");
    std::stable_sort(events.begin(), events.end(),
                     [](const AnimEvent& a, const AnimEvent& b) {
                       return a.norm_time < b.norm_time;
                     });
    events_ = std::move(events);
    loop_ = loop;
    pos_ = 0;
    fired_.assign(events_.size(), false);
    started_ = false;
    return Status{};
  }
  // Events at exactly 0 fire on the first advance.
  Result<std::vector<AnimEvent>> advance(float dt_norm) {
    if (!(dt_norm >= 0) || !std::isfinite(dt_norm))
      return make_error(ErrorCode::InvalidArgument,
                        "anim_ext: event dt_norm invalid");
    std::vector<AnimEvent> fired;
    float remaining = dt_norm;
    if (!started_) {  // fire t==0 events once at clip start
      started_ = true;
      fire_range(0.0f, 0.0f, true, &fired);
    }
    while (remaining > 0) {
      float step = std::min(remaining, 1.0f - pos_);
      float from = pos_;
      pos_ += step;
      remaining -= step;
      fire_range(from, pos_, false, &fired);
      if (pos_ >= 1.0f) {
        if (!loop_) {
          pos_ = 1.0f;
          break;
        }
        pos_ = 0.0f;
        fired_.assign(events_.size(), false);
        fire_range(0.0f, 0.0f, true, &fired);  // t==0 of new loop
        if (step == 0) break;  // dt was an exact multiple; avoid spin
      }
    }
    return fired;
  }
  float position() const { return pos_; }

 private:
  void fire_range(float from, float to, bool include_from,
                  std::vector<AnimEvent>* out) {
    for (std::size_t i = 0; i < events_.size(); ++i) {
      float t = events_[i].norm_time;
      bool in = include_from ? (t >= from && t <= to) : (t > from && t <= to);
      if (in && !fired_[i]) {
        fired_[i] = true;
        out->push_back(events_[i]);
      }
    }
  }
  std::vector<AnimEvent> events_;
  std::vector<bool> fired_;
  bool loop_ = true;
  bool started_ = false;
  float pos_ = 0;
};

}  // namespace wf::framework
