// WF-M7 batch20: B20-01 shared-foundation cross-
// template regression (pause/input isolation, save/
// restore + corrupt rejection across session carriers,
// skin resource lifecycle, scene/state transitions),
// B20-04 GPU skeletal controlled prototype (Bone
// Buffer packing, segment allocation/generation,
// shader-math simulation vs CPU numeric comparison).
// Boundary: shader simulation is NOT GPU execution;
// GPU Skinning / real hardware remain NOT VERIFIED.
#include "catch_amalgamated.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "weftforge/framework/animation.h"
#include "weftforge/framework/arpg.h"
#include "weftforge/framework/fpstps.h"
#include "weftforge/framework/full3d.h"
#include "weftforge/framework/galvn.h"
#include "weftforge/framework/gpu_skeletal.h"
#include "weftforge/framework/platformer2d.h"
#include "weftforge/framework/rtstd.h"
#include "weftforge/framework/skin_render.h"

using namespace wf::framework;
namespace {

template <typename Session, typename Make, typename Play>
void save_restore_corrupt(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  auto restored = make();  // scene unload + recreate
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  // Corrupt save: named rejection, live state intact.
  REQUIRE(!restored.load_save(save + "garbage").ok());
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
  pose[1].rotation = {0, 0, 0.70710678f, 0.70710678f};  // +90 deg z
  return pose;
}
SkinMesh compare_mesh() {
  SkinMesh mesh;
  auto add = [&](AnimVec3 p, AnimVec3 n, std::array<std::int32_t, 4> j,
                 std::array<float, 4> w) {
    SkinVertex v;
    v.position = p;
    v.normal = n;
    v.joints = j;
    v.weights = w;
    mesh.vertices.push_back(v);
  };
  add({2, 0, 0}, {0, 1, 0}, {2, -1, -1, -1}, {1, 0, 0, 0});
  add({1.5f, 0.2f, 0}, {1, 0, 0}, {1, 2, -1, -1}, {0.5f, 0.5f, 0, 0});
  add({0.5f, -0.3f, 0.1f}, {0, 0, 1}, {0, 1, 2, -1},
      {0.25f, 0.25f, 0.5f, 0});
  add({1, 0, 0}, {0, 1, 0}, {0, 1, 2, 2}, {0.25f, 0.25f, 0.25f, 0.25f});
  return mesh;
}

}  // namespace

TEST_CASE("b20 shared base cross-template regression",
          "[framework][b20]") {
  // Pause + input isolation (fps_tps, rts_td): paused
  // frames inert under input, hash/steps frozen, resume.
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
    REQUIRE(s.frame(in).ok());
    REQUIRE(s.steps() > steps);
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
  }
  // Save/restore + corrupt rejection, six carriers.
  save_restore_corrupt<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  save_restore_corrupt<ArpgSession>(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  save_restore_corrupt<Full3dSession>(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_restore_corrupt<FpsTpsSession>(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  save_restore_corrupt<RtsTdSession>(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        REQUIRE(s.build_tower(20, 9).ok());
        REQUIRE(s.start_next_wave().ok());
        for (int f = 0; f < 240; ++f) REQUIRE(s.frame().ok());
      });
  save_restore_corrupt<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 6; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Resource lifecycle: skin apply/fallback generations,
  // failed apply retains binding + counts.
  {
    SkinRenderSession skin;
    const char* anime =
        R"({"schema":"wf-skin v1","design_template":"anime","tokens":{)"
        R"("palette.background":"#1b1026","palette.surface":"#2c1b40",)"
        R"("palette.text":"#f6ecff","palette.accent":"#ff7ac8",)"
        R"("font.family":"MiSans","font.size_body":16,)"
        R"("layout.corner_radius":14,"layout.spacing":10}})";
    REQUIRE(skin.apply_manifest(anime, "skins/anime.json").ok());
    REQUIRE(skin.generation() == 1);
    REQUIRE(!skin.apply_manifest("{bad", "bad.json").ok());
    REQUIRE(skin.generation() == 1);
    REQUIRE(skin.fallback_default_skin("b20 regression").ok());
    REQUIRE(skin.generation() == 2);
    REQUIRE(skin.fallback_count() == 1);
    REQUIRE(skin.bindings_released() >= 1);
  }
  // Scene/state transition: gal_vn node advance changes
  // state deterministically; replay identical hash.
  {
    auto a = GalVnSession::create(galvn_default_story()).value();
    auto b = GalVnSession::create(galvn_default_story()).value();
    for (int f = 0; f < 4; ++f) {
      if (a.node().kind == GalVnNodeKind::Choice) {
        REQUIRE(a.choose(0).ok());
        REQUIRE(b.choose(0).ok());
      } else {
        REQUIRE(a.advance().ok());
        REQUIRE(b.advance().ok());
      }
    }
    REQUIRE(a.state_hash() == b.state_hash());
    REQUIRE(a.steps() == 4);
  }
}

TEST_CASE("b20 bone buffer packing layout", "[framework][b20]") {
  const Skeleton skel = chain3();
  // Bind pose: skin matrices identity, column-major.
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, skel.bind_pose, &packed).ok());
  REQUIRE(packed.size() == 3 * kBoneMatrixBytes);
  const float* f = reinterpret_cast<const float*>(packed.data());
  for (int j = 0; j < 3; ++j)
    for (int c = 0; c < 4; ++c)
      for (int r = 0; r < 4; ++r)
        REQUIRE(f[j * 16 + c * 4 + r] == (r == c ? 1.0f : 0.0f));
  // Deterministic packing.
  std::vector<std::uint8_t> again;
  REQUIRE(pack_bone_buffer(skel, posed90(skel), &again).ok());
  std::vector<std::uint8_t> again2;
  REQUIRE(pack_bone_buffer(skel, posed90(skel), &again2).ok());
  REQUIRE(again == again2);
  // Pose size mismatch named rejection, out untouched.
  std::vector<std::uint8_t> keep = {1, 2, 3};
  REQUIRE(!pack_bone_buffer(skel, {}, &keep).ok());
  REQUIRE(keep.size() == 3);
  // MAX_JOINTS boundary: 128 ok, 129 named rejection.
  Skeleton big;
  for (int i = 0; i < 129; ++i) {
    big.joint_names.push_back("j" + std::to_string(i));
    big.parents.push_back(i - 1);
    JointPose p;
    p.translation = {0.1f, 0, 0};
    big.bind_pose.push_back(p);
  }
  REQUIRE(!pack_bone_buffer(big, big.bind_pose, &packed).ok());
  big.joint_names.pop_back();
  big.parents.pop_back();
  big.bind_pose.pop_back();
  REQUIRE(pack_bone_buffer(big, big.bind_pose, &packed).ok());
  REQUIRE(packed.size() == 128 * kBoneMatrixBytes);
}

TEST_CASE("b20 bone segment allocator lifecycle",
          "[framework][b20]") {
  BoneBufferAllocator alloc(4096);
  auto a = alloc.allocate(3);
  REQUIRE(a.ok());
  REQUIRE(a.value().offset % kBoneSegmentAlign == 0);
  auto b = alloc.allocate(10);
  REQUIRE(b.ok());
  REQUIRE(b.value().offset >= a.value().offset + kBoneSegmentAlign);
  REQUIRE(alloc.live_segments() == 2);
  // Write + stale handle after release.
  const Skeleton skel = chain3();
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, posed90(skel), &packed).ok());
  REQUIRE(alloc.write(a.value(), packed).ok());
  REQUIRE(!alloc.write(b.value(), packed).ok());  // size mismatch
  REQUIRE(alloc.release(a.value()).ok());
  REQUIRE(!alloc.write(a.value(), packed).ok());   // stale
  REQUIRE(!alloc.release(a.value()).ok());         // double release
  // Freed slot reused, generation advanced.
  auto c = alloc.allocate(3);
  REQUIRE(c.ok());
  REQUIRE(c.value().offset == a.value().offset);
  REQUIRE(c.value().generation != a.value().generation);
  REQUIRE(alloc.write(c.value(), packed).ok());
  // Capacity exhaustion named rejection, no partial.
  BoneBufferAllocator small(256);
  REQUIRE(small.allocate(4).ok());
  REQUIRE(!small.allocate(4).ok());
  REQUIRE(small.live_segments() == 1);
  REQUIRE(!alloc.allocate(0).ok());
  REQUIRE(!alloc.allocate(129).ok());
  std::printf("[b20] bone segments alloc=%llu release=%llu live=%zu\n",
              static_cast<unsigned long long>(alloc.allocations()),
              static_cast<unsigned long long>(alloc.releases()),
              alloc.live_segments());
}

TEST_CASE("b20 cpu vs shader-sim numeric comparison",
          "[framework][b20]") {
  const Skeleton skel = chain3();
  const SkinMesh mesh = compare_mesh();
  for (const auto& pose : {skel.bind_pose, posed90(skel)}) {
    SkinCompareReport report;
    REQUIRE(compare_skin_cpu_vs_shader_sim(skel, pose, mesh, &report)
                .ok());
    std::printf(
        "[b20] skin compare max_pos_err=%.3g tol=%.3g "
        "max_normal_deg=%.3g radius=%.3g within=%d gpu_verified=%d\n",
        report.max_position_error, report.position_tolerance,
        report.max_normal_angle_deg, report.bounding_radius,
        report.within_criteria ? 1 : 0,
        report.gpu_verified ? 1 : 0);
    REQUIRE(report.within_criteria);
    REQUIRE(!report.gpu_verified);
  }
  // Analytic check through packed bytes: tip vertex at
  // (2,0,0) fully weighted to tip, elbow +90 deg about
  // (1,0,0) -> (1,1,0).
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, posed90(skel), &packed).ok());
  ShaderSkinResult sim;
  REQUIRE(skin_mesh_shader_sim(packed, 0, 3, mesh, &sim).ok());
  REQUIRE(sim.clamped_joints == 0);
  REQUIRE(std::fabs(sim.vertices[0].position.x - 1.0f) < 1e-5f);
  REQUIRE(std::fabs(sim.vertices[0].position.y - 1.0f) < 1e-5f);
  REQUIRE(!sim.gpu_verified);
  // Out-of-range joint clamped + counted, never UB.
  SkinMesh bad = mesh;
  bad.vertices[0].joints = {99, -1, -1, -1};
  REQUIRE(skin_mesh_shader_sim(packed, 0, 3, bad, &sim).ok());
  REQUIRE(sim.clamped_joints == 1);
  // Segment out of buffer range rejected.
  REQUIRE(!skin_mesh_shader_sim(packed, 64, 3, mesh, &sim).ok());
}
