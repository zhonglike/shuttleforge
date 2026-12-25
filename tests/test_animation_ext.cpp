// Animation deepening CPU reference tests (2026-12-25):
// two-bone position IK with limits, FABRIK, look-at
// distribution, transition planner, event track.
// Visual quality / GPU NOT_VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <string>
#include <vector>

#include "weftforge/framework/animation_ext.h"

using namespace wf;
using namespace wf::framework;

namespace {
float dist(AnimVec3 a, AnimVec3 b) {
  float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}
AnimVec3 rotate(AnimQuat q, AnimVec3 v) {
  return anim_ext_detail::quat_rotate(q, v);
}
}  // namespace

TEST_CASE("two-bone chain IK reach pole and limits", "[anim_ext][ik]") {
  // Reachable target: bones keep length, end lands on it,
  // mid bends toward pole (+z).
  auto r = solve_two_bone_chain({0, 0, 0}, 0.3f, 0.28f, {0.4f, -0.1f, 0},
                                {0, 0, 1});
  REQUIRE(r.ok());
  REQUIRE(r.value().reached);
  REQUIRE(r.value().end_error_m <= 0.001f);
  REQUIRE(std::fabs(dist({0, 0, 0}, r.value().mid) - 0.3f) < 1e-4f);
  REQUIRE(std::fabs(dist(r.value().mid, r.value().end) - 0.28f) < 1e-4f);
  REQUIRE(r.value().mid.z > 0.01f);  // pole side
  auto flipped = solve_two_bone_chain({0, 0, 0}, 0.3f, 0.28f,
                                      {0.4f, -0.1f, 0}, {0, 0, -1});
  REQUIRE(flipped.value().mid.z < -0.01f);

  // Unreachable: clamps along ray, bones not stretched,
  // near-straight interior cap respected.
  auto far = solve_two_bone_chain({0, 0, 0}, 0.3f, 0.28f, {2, 0, 0},
                                  {0, 0, 1});
  REQUIRE(far.ok());
  REQUIRE(!far.value().reached);
  REQUIRE(far.value().limit_clamped);
  REQUIRE(dist({0, 0, 0}, far.value().end) < 0.58f);
  REQUIRE(far.value().interior_angle_deg <= 175.01f);
  REQUIRE(std::fabs(dist(far.value().mid, far.value().end) - 0.28f) < 1e-4f);

  // Too close: max-fold limit keeps interior >= min.
  auto near_r = solve_two_bone_chain({0, 0, 0}, 0.3f, 0.28f,
                                     {0.01f, 0, 0}, {0, 0, 1},
                                     {60.0f, 175.0f});
  REQUIRE(near_r.ok());
  REQUIRE(near_r.value().interior_angle_deg >= 59.9f);
  REQUIRE(near_r.value().limit_clamped);

  REQUIRE(!solve_two_bone_chain({0, 0, 0}, 0, 0.28f, {0, 0, 0},
                                {0, 0, 1}).ok());
  REQUIRE(!solve_two_bone_chain({0, 0, 0}, 0.3f, 0.28f, {0, 0, 0},
                                {0, 0, 1}, {170.0f, 20.0f}).ok());
}

TEST_CASE("fabrik chain reach stretch and determinism", "[anim_ext][ik]") {
  std::vector<AnimVec3> chain{{0, 0, 0}, {0.25f, 0, 0}, {0.5f, 0, 0},
                              {0.75f, 0, 0}, {1.0f, 0, 0}};
  auto r = solve_fabrik(chain, {0.3f, 0.45f, 0.2f});
  REQUIRE(r.ok());
  REQUIRE(r.value().reached);
  REQUIRE(r.value().end_error_m <= 0.001f);
  REQUIRE(dist(r.value().joints[0], {0, 0, 0}) == 0.0f);  // root pinned
  for (std::size_t i = 1; i < chain.size(); ++i)
    REQUIRE(std::fabs(dist(r.value().joints[i], r.value().joints[i - 1]) -
                      0.25f) < 1e-4f);  // bone lengths preserved
  auto again = solve_fabrik(chain, {0.3f, 0.45f, 0.2f});
  for (std::size_t i = 0; i < chain.size(); ++i)
    REQUIRE(dist(r.value().joints[i], again.value().joints[i]) == 0.0f);

  // Unreachable: straight stretch toward target, error = gap.
  auto far = solve_fabrik(chain, {3, 0, 0});
  REQUIRE(far.ok());
  REQUIRE(!far.value().reached);
  REQUIRE(std::fabs(far.value().end_error_m - 2.0f) < 1e-4f);
  REQUIRE(std::fabs(far.value().joints.back().x - 1.0f) < 1e-5f);

  REQUIRE(!solve_fabrik({{0, 0, 0}}, {0, 0, 0}).ok());
  REQUIRE(!solve_fabrik({{0, 0, 0}, {0, 0, 0}}, {0, 0, 0}).ok());
}

TEST_CASE("look-at distribution clamp and composition", "[anim_ext][ik]") {
  // Target 90 deg left, cap 60: applied 60, distributed
  // 0.3/0.3/0.4; composed rotation turns forward by 60.
  auto r = solve_look_at({0, 0, 1}, {1, 0, 0}, 60.0f, 1.0f,
                         {0.3f, 0.3f, 0.4f});
  REQUIRE(r.ok());
  REQUIRE(r.value().clamped);
  REQUIRE(std::fabs(r.value().applied_angle_deg - 60.0f) < 1e-4f);
  AnimVec3 v{0, 0, 1};
  for (auto q : r.value().joint_rotations) v = rotate(q, v);
  float angle = std::acos(std::clamp(v.z, -1.0f, 1.0f)) * 180.0f / 3.14159265f;
  REQUIRE(std::fabs(angle - 60.0f) < 0.01f);
  REQUIRE(v.x > 0);  // turned toward target side

  // Within cap + half weight: applied = angle * weight.
  auto half = solve_look_at({0, 0, 1}, {0, 0, 1}, 60.0f, 0.5f, {1.0f});
  REQUIRE(half.ok());
  REQUIRE(half.value().applied_angle_deg == 0.0f);
  auto diag = solve_look_at({0, 0, 1}, {1, 0, 1}, 90.0f, 0.5f, {1.0f});
  REQUIRE(std::fabs(diag.value().applied_angle_deg - 22.5f) < 0.01f);
  REQUIRE(!solve_look_at({0, 0, 1}, {1, 0, 0}, 60, 1, {}).ok());
  REQUIRE(!solve_look_at({0, 0, 1}, {1, 0, 0}, 60, 2, {1}).ok());
  REQUIRE(!solve_look_at({0, 0, 0}, {1, 0, 0}, 60, 1, {1}).ok());
}

TEST_CASE("transition planner priority interrupt min-time curves",
          "[anim_ext][state]") {
  TransitionPlanner planner;
  REQUIRE(planner.add_rule({"idle", "walk", "moving", 1, 0.25f,
                            CrossfadeCurve::Smoothstep, 0.0f, false}).ok());
  REQUIRE(planner.add_rule({"idle", "jump", "jump_pressed", 10, 0.1f,
                            CrossfadeCurve::Linear, 0.0f, true}).ok());
  REQUIRE(planner.add_rule({"walk", "run", "sprinting", 5, 0.3f,
                            CrossfadeCurve::EaseInOut, 0.5f, false}).ok());
  REQUIRE(planner.add_rule({"", "hit", "damaged", 20, 0.05f,
                            CrossfadeCurve::Linear, 0.0f, true}).ok());
  REQUIRE(!planner.add_rule({"idle", "", "x", 0, 0.1f,
                             CrossfadeCurve::Linear, 0, false}).ok());

  std::vector<std::pair<std::string, bool>> conds{
      {"moving", true}, {"jump_pressed", true}};
  const auto* win = planner.evaluate("idle", 1.0f, false, conds);
  REQUIRE(win != nullptr);
  REQUIRE(win->to_state == "jump");  // priority beats walk

  // Mid-crossfade: only interruptible rules fire.
  conds = {{"moving", true}};
  REQUIRE(planner.evaluate("idle", 1.0f, true, conds) == nullptr);
  conds = {{"damaged", true}};
  win = planner.evaluate("walk", 0.1f, true, conds);
  REQUIRE(win != nullptr);
  REQUIRE(win->to_state == "hit");  // any-state + interrupt

  // Min time in state gates walk->run.
  conds = {{"sprinting", true}};
  REQUIRE(planner.evaluate("walk", 0.2f, false, conds) == nullptr);
  REQUIRE(planner.evaluate("walk", 0.6f, false, conds) != nullptr);
  // Self-transition never fires; condition false never fires.
  conds = {{"moving", false}};
  REQUIRE(planner.evaluate("idle", 1.0f, false, conds) == nullptr);

  for (auto curve : {CrossfadeCurve::Linear, CrossfadeCurve::Smoothstep,
                     CrossfadeCurve::EaseInOut}) {
    for (float t : {0.0f, 0.25f, 0.5f, 0.75f, 1.0f}) {
      auto [a, b] = TransitionPlanner::blend_weights(curve, t);
      REQUIRE(std::fabs(a + b - 1.0f) < 1e-6f);
      REQUIRE(a >= 0.0f);
      REQUIRE(b >= 0.0f);
    }
    REQUIRE(crossfade_weight(curve, 0.0f) == 0.0f);
    REQUIRE(crossfade_weight(curve, 1.0f) == 1.0f);
    REQUIRE(std::fabs(crossfade_weight(curve, 0.5f) - 0.5f) < 1e-6f);
  }
  // Smoothstep eases in slower than linear.
  REQUIRE(crossfade_weight(CrossfadeCurve::Smoothstep, 0.25f) < 0.25f);
}

TEST_CASE("anim event track loop wrap exactly once order",
          "[anim_ext][events]") {
  AnimEventCursor cursor;
  REQUIRE(cursor.init({{0.5f, "hit", 3},
                       {0.0f, "start", 0},
                       {0.25f, "footstep_l", 1},
                       {0.75f, "footstep_r", 2}},
                      true).ok());
  std::vector<std::string> all;
  // 3 loops in uneven steps.
  for (float dt : {0.1f, 0.2f, 0.4f, 0.29f, 0.01f, 1.0f, 0.5f, 0.5f}) {
    auto fired = cursor.advance(dt);
    REQUIRE(fired.ok());
    for (auto& e : fired.value()) all.push_back(e.name);
  }
  // start fires at clip start and each wrap; order preserved.
  std::vector<std::string> expected = {
      "start", "footstep_l", "hit", "footstep_r",   // loop 1 (to 1.0)
      "start", "footstep_l", "hit", "footstep_r",   // loop 2 (exact 1.0)
      "start", "footstep_l", "hit", "footstep_r",   // loop 3
      "start"};                                     // wrap into loop 4
  REQUIRE(all == expected);

  // Non-looping: clamp at end, never refire.
  AnimEventCursor once;
  REQUIRE(once.init({{0.9f, "land", 0}, {1.0f, "end", 0}}, false).ok());
  auto a = once.advance(2.0f);
  REQUIRE(a.ok());
  REQUIRE(a.value().size() == 2);
  auto b = once.advance(1.0f);
  REQUIRE(b.ok());
  REQUIRE(b.value().empty());
  REQUIRE(once.position() == 1.0f);

  AnimEventCursor bad;
  REQUIRE(!bad.init({{1.5f, "x", 0}}, true).ok());
  REQUIRE(!cursor.advance(-0.1f).ok());
}
