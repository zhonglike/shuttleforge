// WF-M7 batch21: B21-01 shared-foundation cross-
// template regression (seven-carrier save contract:
// trailing whitespace accepted, trailing garbage /
// truncation / empty named rejection, repeat load +
// unload-rebuild hash identity; pause/input isolation;
// invalid input/state transitions named rejection with
// state intact; skin resource lifecycle cycles) and
// B21-03 GPU skeletal prototype stage 2 (Bone Buffer
// ABI freeze, weight-normalization contract + strict
// raw-sum sim, allocator pressure/recycle accounting).
// Boundary: shader compile validation is build-side
// (glslangValidator); GPU execution / real hardware
// remain NOT VERIFIED, gpu_verified=false throughout.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/arpg.h"
#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/gpu_skeletal.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/rpg.h"
#include "weftforge/framework/rtstd.h"
#include "weftforge/framework/skin_render.h"

using namespace wf::framework;
namespace {

// Seven-carrier save contract (B21-01, retaining the
// batch20 trailing-garbage regression per
// WF-M7-BATCH20-REVIEW-001): valid load, trailing
// whitespace only accepted, trailing garbage /
// truncated / empty named rejection with live state
// intact, repeat load idempotent, unload-rebuild
// (fresh instance) hash identity.
template <typename Session, typename Make, typename Play>
void save_contract(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  auto restored = make();  // scene unload + recreate
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  // Repeat load of the same save: idempotent.
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  // Trailing whitespace only: accepted.
  REQUIRE(restored.load_save(save + " \n\t").ok());
  REQUIRE(restored.state_hash() == hash);
  // Trailing garbage: named rejection, state intact.
  REQUIRE(!restored.load_save(save + "garbage").ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(!restored.load_save(save + " 12345").ok());
  REQUIRE(restored.state_hash() == hash);
  // Truncated / empty: named rejection, state intact.
  REQUIRE(!restored.load_save(save.substr(0, save.size() / 2)).ok());
  REQUIRE(restored.state_hash() == hash);
  REQUIRE(!restored.load_save("").ok());
  REQUIRE(restored.state_hash() == hash);
}

Skeleton chain3() {
  Skeleton skel;
  skel.joint_names = {"root", "elbow", "tip"};
  skel.parents = {-1, 0, 1};
  skel.bind_pose = {JointPose{}, JointPose{}, JointPose{}};
  skel.bind_pose[1].translation = {1, 0, 0};
  skel.bind_pose[2].translation = {1, 0, 0};
  return skel;
}
std::vector<JointPose> posed90(const Skeleton& skel) {
  auto pose = skel.bind_pose;
  pose[1].rotation = {0, 0, 0.70710678f, 0.70710678f};
  return pose;
}
SkinMesh mesh_with(std::array<float, 4> w0) {
  SkinMesh mesh;
  SkinVertex v;
  v.position = {2, 0, 0};
  v.normal = {0, 1, 0};
  v.joints = {2, 1, -1, -1};
  v.weights = w0;
  mesh.vertices.push_back(v);
  SkinVertex u;
  u.position = {1, 0, 0};
  u.normal = {1, 0, 0};
  u.joints = {0, -1, -1, -1};
  u.weights = {1, 0, 0, 0};
  mesh.vertices.push_back(u);
  return mesh;
}

}  // namespace

TEST_CASE("b21 seven-carrier save contract regression",
          "[framework][b21]") {
  save_contract<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  save_contract<ArpgSession>(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  save_contract<Full3dSession>(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_contract<FpsTpsSession>(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_contract<RtsTdSession>(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        REQUIRE(s.build_tower(20, 9).ok());
        REQUIRE(s.start_next_wave().ok());
        for (int f = 0; f < 240; ++f) REQUIRE(s.frame().ok());
      });
  save_contract<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 6; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Seventh carrier: rpg world serialize/deserialize.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b21_quest";
    q.title = "B21";
    q.giver_npc = "innkeeper";
    q.objective_target = 2;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b21_quest").ok());
    REQUIRE(world.advance_quest("b21_quest", 2).ok());
    REQUIRE(world.turn_in_quest("b21_quest").ok());
    const std::string save = world.serialize();
    RpgWorld restored;
    REQUIRE(restored.define_quest(q).ok());
    REQUIRE(restored.deserialize(save).ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(restored.deserialize(save).ok());  // repeat load
    REQUIRE(restored.serialize() == save);
    REQUIRE(restored.deserialize(save + " \n").ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(!restored.deserialize(save + "garbage").ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(!restored.deserialize(save.substr(0, save.size() / 2)).ok());
    REQUIRE(restored.serialize() == save);
    REQUIRE(!restored.deserialize("").ok());
    REQUIRE(restored.serialize() == save);
  }
}

TEST_CASE("b21 pause input state scene resource regression",
          "[framework][b21]") {
  // Pause + input isolation (fps_tps, rts_td) retained.
  {
    auto s = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    FpsTpsInput toggle;
    toggle.pause_toggle = true;
    REQUIRE(s.frame(toggle).ok());
    const auto hash = s.state_hash();
    const auto steps = s.steps();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.steps() == steps);
    REQUIRE(s.frame(toggle).ok());
    REQUIRE(!s.paused());
  }
  {
    auto s = RtsTdSession::create(rtstd_default_rts_level()).value();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.frame(true).ok());
    const auto hash = s.state_hash();
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.frame(true).ok());
    REQUIRE(!s.paused());
    // Input routing: non-finite selection box named
    // rejection, selection state intact; reversed
    // corners are normalized (accepted by contract).
    const auto sel_before = s.selection().size();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    REQUIRE(!s.select_box(nan, 0, 10, 10).ok());
    REQUIRE(s.selection().size() == sel_before);
    REQUIRE(s.select_box(10, 10, 0, 0).ok());
  }
  // State management: illegal quest transitions named
  // rejection, state intact.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b21_state";
    q.title = "B21 state";
    q.giver_npc = "innkeeper";
    q.objective_target = 1;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(!world.turn_in_quest("b21_state").ok());  // not active
    REQUIRE(world.quest_state("b21_state").value() ==
            QuestState::Available);
    REQUIRE(!world.advance_quest("b21_state", 1).ok());
    REQUIRE(world.accept_quest("b21_state").ok());
    REQUIRE(!world.accept_quest("b21_state").ok());  // double accept
    REQUIRE(world.quest_state("b21_state").value() ==
            QuestState::Active);
    REQUIRE(!world.spend_gold(9999).ok());  // insufficient
  }
  // Scene/state transition: gal_vn illegal choice index
  // named rejection; deterministic replay hash identity.
  {
    auto a = GalVnSession::create(galvn_default_story()).value();
    auto b = GalVnSession::create(galvn_default_story()).value();
    bool saw_choice = false;
    for (int f = 0; f < 40 && a.node().kind != GalVnNodeKind::Ending;
         ++f) {
      if (a.node().kind == GalVnNodeKind::Choice) {
        saw_choice = true;
        const auto hash = a.state_hash();
        REQUIRE(!a.choose(9999).ok());
        REQUIRE(a.state_hash() == hash);
        REQUIRE(!a.advance().ok());  // choice must choose
        REQUIRE(a.state_hash() == hash);
        REQUIRE(a.choose(0).ok());
        REQUIRE(b.choose(0).ok());
      } else {
        REQUIRE(a.advance().ok());
        REQUIRE(b.advance().ok());
      }
    }
    REQUIRE(saw_choice);
    REQUIRE(a.state_hash() == b.state_hash());
  }
  // Resource lifecycle: repeated skin apply/fallback
  // cycles, generation monotonic, releases counted,
  // failed apply retains binding.
  {
    SkinRenderSession skin;
    const char* anime =
        R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
        R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
        R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
        R"("font.family":"MiSans","font.size_body":16,)"
        R"("layout.corner_radius":14,"layout.spacing":10}})";
    std::uint64_t gen = 0;
    for (int cycle = 0; cycle < 5; ++cycle) {
      REQUIRE(skin.apply_manifest(anime, "skins/anime.json").ok());
      REQUIRE(skin.generation() > gen);
      gen = skin.generation();
      REQUIRE(!skin.apply_manifest("{bad", "bad.json").ok());
      REQUIRE(skin.generation() == gen);
      REQUIRE(skin.fallback_default_skin("b21 cycle").ok());
      REQUIRE(skin.generation() > gen);
      gen = skin.generation();
    }
    REQUIRE(skin.fallback_count() == 5);
    REQUIRE(skin.bindings_released() >= 5);
  }
}

TEST_CASE("b21 bone buffer abi and weight contract",
          "[framework][b21]") {
  // ABI freeze descriptor.
  const BoneBufferLayout layout = bone_buffer_layout();
  REQUIRE(layout.abi_version == 1);
  REQUIRE(layout.max_joints == 128);
  REQUIRE(layout.matrix_bytes == 64);
  REQUIRE(layout.segment_align == 256);
  REQUIRE(layout.column_major);
  REQUIRE(!layout.gpu_verified);
  REQUIRE(bone_segment_bytes(0) == 0);
  REQUIRE(bone_segment_bytes(1) == 256);
  REQUIRE(bone_segment_bytes(4) == 256);
  REQUIRE(bone_segment_bytes(5) == 512);
  REQUIRE(bone_segment_bytes(128) == 8192);
  REQUIRE(bone_segment_bytes(129) == 0);

  // Weight contract: sum != 1 prepared to sum == 1.
  {
    SkinMesh prepared;
    WeightNormReport rep;
    REQUIRE(normalize_skin_weights(mesh_with({1.0f, 1.0f, 0, 0}),
                                   &prepared, &rep)
                .ok());
    REQUIRE(rep.vertices == 2);
    REQUIRE(rep.renormalized == 1);
    REQUIRE(rep.max_sum_deviation_before == 1.0);
    REQUIRE(!rep.gpu_verified);
    float sum = 0;
    for (float w : prepared.vertices[0].weights) sum += w;
    REQUIRE(std::fabs(sum - 1.0f) < 1e-6f);
    REQUIRE(prepared.vertices[0].weights[0] == 0.5f);
    REQUIRE(prepared.vertices[0].weights[1] == 0.5f);
  }
  // Named rejections, out untouched: zero-sum, negative,
  // non-finite, positive weight without joint.
  for (const auto& bad :
       {mesh_with({0, 0, 0, 0}), mesh_with({-0.5f, 1.5f, 0, 0}),
        mesh_with({std::numeric_limits<float>::quiet_NaN(), 1, 0, 0}),
        mesh_with({std::numeric_limits<float>::infinity(), 0, 0, 0})}) {
    SkinMesh keep = mesh_with({1, 0, 0, 0});
    REQUIRE(!normalize_skin_weights(bad, &keep, nullptr).ok());
    REQUIRE(keep.vertices[0].weights[0] == 1.0f);
  }
  {
    SkinMesh bad = mesh_with({0.5f, 0.5f, 0, 0});
    bad.vertices[0].joints = {-1, 1, -1, -1};
    SkinMesh keep;
    REQUIRE(!normalize_skin_weights(bad, &keep, nullptr).ok());
  }
  // Strict raw-sum sim: prepared input matches CPU
  // reference analytic position; unprepared (sum=2)
  // deviates by the sum factor and is counted.
  const Skeleton skel = chain3();
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, posed90(skel), &packed).ok());
  {
    SkinMesh prepared;
    REQUIRE(normalize_skin_weights(mesh_with({1.0f, 1.0f, 0, 0}),
                                   &prepared, nullptr)
                .ok());
    ShaderSkinStrictResult strict;
    REQUIRE(skin_mesh_shader_sim_strict(packed, 0, 3, prepared, &strict)
                .ok());
    REQUIRE(strict.contract_violations == 0);
    REQUIRE(!strict.gpu_verified);
    // CPU reference on the same prepared mesh.
    std::vector<SkinnedVertex> cpu;
    REQUIRE(skin_mesh_cpu(skel, posed90(skel), prepared, &cpu).ok());
    for (std::size_t i = 0; i < cpu.size(); ++i) {
      REQUIRE(std::fabs(strict.vertices[i].position.x -
                        cpu[i].position.x) < 1e-5f);
      REQUIRE(std::fabs(strict.vertices[i].position.y -
                        cpu[i].position.y) < 1e-5f);
      REQUIRE(std::fabs(strict.vertices[i].position.z -
                        cpu[i].position.z) < 1e-5f);
    }
    // Unprepared: same mesh before normalization.
    ShaderSkinStrictResult raw;
    REQUIRE(skin_mesh_shader_sim_strict(
                packed, 0, 3, mesh_with({1.0f, 1.0f, 0, 0}), &raw)
                .ok());
    REQUIRE(raw.contract_violations == 1);
    // Raw position is exactly 2x the prepared position
    // for vertex 0 (sum factor, no renormalization).
    REQUIRE(std::fabs(raw.vertices[0].position.x -
                      2.0f * strict.vertices[0].position.x) < 1e-5f);
    REQUIRE(std::fabs(raw.vertices[0].position.y -
                      2.0f * strict.vertices[0].position.y) < 1e-5f);
    std::printf(
        "[b21] weight contract prepared=(%.4f,%.4f) raw=(%.4f,%.4f) "
        "violations=%lld gpu_verified=%d\n",
        strict.vertices[0].position.x, strict.vertices[0].position.y,
        raw.vertices[0].position.x, raw.vertices[0].position.y,
        static_cast<long long>(raw.contract_violations),
        raw.gpu_verified ? 1 : 0);
  }
  // Zero-sum strict: counted, zero position, never UB.
  {
    ShaderSkinStrictResult strict;
    REQUIRE(skin_mesh_shader_sim_strict(packed, 0, 3,
                                        mesh_with({0, 0, 0, 0}),
                                        &strict)
                .ok());
    REQUIRE(strict.contract_violations == 1);
    REQUIRE(strict.vertices[0].position.x == 0.0f);
    REQUIRE(strict.vertices[0].position.y == 0.0f);
  }
}

TEST_CASE("b21 bone allocator pressure recycle accounting",
          "[framework][b21]") {
  // Pressure: many alloc/release cycles across sizes,
  // accounting identity allocations == releases + live,
  // carved bounded by capacity, stale handles rejected.
  BoneBufferAllocator alloc(64 * 1024);
  std::vector<BoneSegmentHandle> live;
  std::uint64_t rng = 0x9e3779b97f4a7c15ull;
  auto next = [&] {
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return rng;
  };
  std::size_t max_live = 0;
  for (int step = 0; step < 4000; ++step) {
    if (live.empty() || (next() % 3) != 0) {
      const std::size_t joints =
          1 + static_cast<std::size_t>(next() % 128);
      auto h = alloc.allocate(joints);
      if (h.ok()) {
        REQUIRE(h.value().offset % kBoneSegmentAlign == 0);
        REQUIRE(h.value().offset + bone_segment_bytes(joints) <=
                alloc.capacity_bytes());
        live.push_back(h.value());
      } else {
        // Capacity exhaustion is a named rejection only
        // when carved space cannot serve the request.
        REQUIRE(alloc.carved_bytes() <= alloc.capacity_bytes());
      }
    } else {
      const std::size_t idx =
          static_cast<std::size_t>(next() % live.size());
      const BoneSegmentHandle h = live[idx];
      REQUIRE(alloc.release(h).ok());
      REQUIRE(!alloc.release(h).ok());  // stale double release
      live[idx] = live.back();
      live.pop_back();
    }
    max_live = std::max(max_live, live.size());
    REQUIRE(alloc.live_segments() == live.size());
    REQUIRE(alloc.allocations() ==
            alloc.releases() + alloc.live_segments());
    REQUIRE(alloc.live_reserved_bytes() <= alloc.carved_bytes());
    REQUIRE(alloc.carved_bytes() <= alloc.capacity_bytes());
  }
  std::printf(
      "[b21] allocator pressure alloc=%llu release=%llu live=%zu "
      "max_live=%zu reserved=%zu carved=%zu capacity=%zu\n",
      static_cast<unsigned long long>(alloc.allocations()),
      static_cast<unsigned long long>(alloc.releases()),
      alloc.live_segments(), max_live,
      alloc.live_reserved_bytes(), alloc.carved_bytes(),
      alloc.capacity_bytes());
  // Drain: all released, reserved back to zero, carved
  // retained for reuse (no split/coalesce documented).
  for (const auto& h : live) REQUIRE(alloc.release(h).ok());
  REQUIRE(alloc.live_segments() == 0);
  REQUIRE(alloc.live_reserved_bytes() == 0);
  REQUIRE(alloc.allocations() == alloc.releases());
  const std::size_t carved = alloc.carved_bytes();
  auto again = alloc.allocate(128);
  REQUIRE(again.ok());
  REQUIRE(alloc.carved_bytes() == carved);  // slot reuse
}
