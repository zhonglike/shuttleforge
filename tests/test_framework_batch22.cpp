// WF-M7 batch22: B22-01 shared-foundation regression
// continuation (seven-carrier save corruption/version
// rejection with live state intact; invalid migration
// original-state-unchanged; pause mid-drain freeze +
// resume drain), B22-02 GPU skeletal real-execution
// preparation (dispatch plan contract, weight anomaly
// matrix, skinning.comp dispatched through the RHI on
// the available device and compared against the CPU
// reference under pre-registered criteria), B22-05 RTS
// sustained long-run continuation (5000 units, 16
// waves + burst reorder).
// Boundary: this VM's device is lavapipe (software);
// dispatch evidence is software-scope only. Real-GPU
// execution/performance remain NOT VERIFIED,
// gpu_verified=false throughout, weight debt OPEN.
#include "catch_amalgamated.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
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
#include "weftforge/rhi/rhi.h"
#include "weftforge/shaders_embedded.h"

using namespace wf::framework;
namespace {

// Corruption/version contract: flipping one body digit
// (checksum mismatch) and bumping the header version
// are named rejections; live state hash unchanged.
template <typename Session, typename Make, typename Play>
void corruption_contract(Make make, Play play) {
  auto s = make();
  play(s);
  const std::string save = s.serialize_save();
  const auto hash = s.state_hash();
  auto restored = make();
  REQUIRE(restored.load_save(save).ok());
  REQUIRE(restored.state_hash() == hash);
  // Body corruption: flip the first digit after the
  // header line to a different digit.
  std::string corrupt = save;
  const std::size_t body = corrupt.find('\n');
  REQUIRE(body != std::string::npos);
  bool flipped = false;
  for (std::size_t i = body + 1; i < corrupt.size(); ++i) {
    if (corrupt[i] >= '0' && corrupt[i] <= '9') {
      corrupt[i] = corrupt[i] == '9' ? '8' : '9';
      flipped = true;
      break;
    }
  }
  REQUIRE(flipped);
  REQUIRE(!restored.load_save(corrupt).ok());
  REQUIRE(restored.state_hash() == hash);
  // Header version bump: "v1"/" 1" in the first line.
  std::string versioned = save;
  const std::size_t nl = versioned.find('\n');
  const std::size_t vpos = versioned.rfind('1', nl);
  REQUIRE(vpos != std::string::npos);
  versioned.replace(vpos, 1, "99");
  REQUIRE(!restored.load_save(versioned).ok());
  REQUIRE(restored.state_hash() == hash);
  // Valid save still loads after both rejections.
  REQUIRE(restored.load_save(save).ok());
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

double percentile22(std::vector<double> v, double q) {
  std::sort(v.begin(), v.end());
  const std::size_t i = static_cast<std::size_t>(
      q * static_cast<double>(v.size() - 1));
  return v[i];
}

}  // namespace

TEST_CASE("b22 seven-carrier save corruption version rejection",
          "[framework][b22]") {
  corruption_contract<Platformer2dSession>(
      [] {
        return Platformer2dSession::create(platformer2d_default_level())
            .value();
      },
      [](Platformer2dSession& s) {
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(1.0, f == 10).ok());
      });
  corruption_contract<ArpgSession>(
      [] { return ArpgSession::create(arpg_default_level()).value(); },
      [](ArpgSession& s) {
        for (int f = 0; f < 60; ++f)
          REQUIRE(s.frame(0.0, 1.0, f % 20 == 0).ok());
      });
  corruption_contract<Full3dSession>(
      [] { return Full3dSession::create(full3d_default_level()).value(); },
      [](Full3dSession& s) {
        Full3dInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  corruption_contract<FpsTpsSession>(
      [] { return FpsTpsSession::create(fpstps_default_level()).value(); },
      [](FpsTpsSession& s) {
        FpsTpsInput in;
        in.move_z = 1.0;
        for (int f = 0; f < 60; ++f) REQUIRE(s.frame(in).ok());
      });
  corruption_contract<RtsTdSession>(
      [] { return RtsTdSession::create(rtstd_default_td_level()).value(); },
      [](RtsTdSession& s) {
        REQUIRE(s.build_tower(20, 9).ok());
        REQUIRE(s.start_next_wave().ok());
        for (int f = 0; f < 240; ++f) REQUIRE(s.frame().ok());
      });
  corruption_contract<GalVnSession>(
      [] { return GalVnSession::create(galvn_default_story()).value(); },
      [](GalVnSession& s) {
        for (int f = 0; f < 6; ++f) {
          if (s.node().kind == GalVnNodeKind::Choice)
            REQUIRE(s.choose(0).ok());
          else
            REQUIRE(s.advance().ok());
        }
      });
  // Seventh carrier: rpg world corruption/version.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b22_quest";
    q.title = "B22";
    q.giver_npc = "innkeeper";
    q.objective_target = 2;
    q.reward_gold = 10;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(world.accept_quest("b22_quest").ok());
    const std::string save = world.serialize();
    RpgWorld restored;
    REQUIRE(restored.define_quest(q).ok());
    REQUIRE(restored.deserialize(save).ok());
    std::string corrupt = save;
    const std::size_t body = corrupt.find('\n');
    REQUIRE(body != std::string::npos);
    for (std::size_t i = body + 1; i < corrupt.size(); ++i) {
      if (corrupt[i] >= '0' && corrupt[i] <= '9') {
        corrupt[i] = corrupt[i] == '9' ? '8' : '9';
        break;
      }
    }
    REQUIRE(!restored.deserialize(corrupt).ok());
    REQUIRE(restored.serialize() == save);
    std::string versioned = save;
    const std::size_t vpos = versioned.rfind('1', versioned.find('\n'));
    REQUIRE(vpos != std::string::npos);
    versioned.replace(vpos, 1, "99");
    REQUIRE(!restored.deserialize(versioned).ok());
    REQUIRE(restored.serialize() == save);
  }
}

TEST_CASE("b22 invalid migration state unchanged pause mid-drain",
          "[framework][b22]") {
  // RPG: unknown quest, negative units/amounts, double
  // turn-in — named rejections, quest + gold unchanged.
  {
    RpgWorld world;
    REQUIRE(world.create_player().ok());
    QuestDef q;
    q.id = "b22_state";
    q.title = "B22 state";
    q.giver_npc = "innkeeper";
    q.objective_target = 1;
    q.reward_gold = 25;
    REQUIRE(world.define_quest(q).ok());
    REQUIRE(!world.accept_quest("no_such_quest").ok());
    REQUIRE(!world.advance_quest("no_such_quest", 1).ok());
    REQUIRE(!world.turn_in_quest("no_such_quest").ok());
    REQUIRE(world.accept_quest("b22_state").ok());
    REQUIRE(!world.advance_quest("b22_state", -1).ok());
    REQUIRE(!world.advance_quest("b22_state", 0).ok());
    REQUIRE(world.quest_state("b22_state").value() ==
            QuestState::Active);
    REQUIRE(!world.add_gold(-5).ok());
    REQUIRE(!world.spend_gold(-5).ok());
    REQUIRE(world.advance_quest("b22_state", 1).ok());
    REQUIRE(world.turn_in_quest("b22_state").ok());
    const std::string after = world.serialize();
    REQUIRE(!world.turn_in_quest("b22_state").ok());  // double
    REQUIRE(!world.accept_quest("b22_state").ok());   // completed
    REQUIRE(!world.advance_quest("b22_state", 1).ok());
    REQUIRE(world.serialize() == after);
  }
  // gal_vn: negative choice index rejected, state intact.
  {
    auto s = GalVnSession::create(galvn_default_story()).value();
    for (int f = 0; f < 40 && s.node().kind != GalVnNodeKind::Choice;
         ++f)
      REQUIRE(s.advance().ok());
    REQUIRE(s.node().kind == GalVnNodeKind::Choice);
    const auto hash = s.state_hash();
    REQUIRE(!s.choose(static_cast<std::size_t>(-1)).ok());
    REQUIRE(s.state_hash() == hash);
  }
  // RTS pause mid-drain: pending queue + hash frozen
  // while paused; resume drains to zero (no starvation,
  // no lost requests).
  {
    RtsTdLevelDesc d;
    d.grid_w = 96;
    d.grid_h = 96;
    d.base_cell = 48 * 96 + 2;
    d.enemy_base_cell = 48 * 96 + 93;
    d.enemy_base_hp = 1e9;
    d.base_hp = 1e9;
    d.config.time_limit_s = 3600.0;
    for (int i = 0; i < 1000; ++i)
      d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                         std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
    auto s = RtsTdSession::create(d).value();
    REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove, 88.5, 48.5).ok());
    REQUIRE(s.frame().ok());
    const std::int64_t pending_mid = s.path_stats().pending;
    REQUIRE(pending_mid > 0);  // budget leaves a queue
    REQUIRE(s.frame(true).ok());  // pause toggle
    REQUIRE(s.paused());
    const auto hash = s.state_hash();
    for (int f = 0; f < 60; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.state_hash() == hash);
    REQUIRE(s.path_stats().pending == pending_mid);
    REQUIRE(s.frame(true).ok());  // resume
    REQUIRE(!s.paused());
    for (int f = 0; f < 4000 && s.path_stats().pending > 0; ++f)
      REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending == 0);
    const auto stats = s.path_stats();
    REQUIRE(stats.requests_enqueued ==
            stats.requests_served + stats.cancelled +
                stats.stale_discarded);
  }
  // FPS paused inputs (move/fire/interact) inert.
  {
    auto s = FpsTpsSession::create(fpstps_default_level()).value();
    FpsTpsInput in;
    in.move_z = 1.0;
    for (int f = 0; f < 30; ++f) REQUIRE(s.frame(in).ok());
    FpsTpsInput toggle;
    toggle.pause_toggle = true;
    REQUIRE(s.frame(toggle).ok());
    const auto hash = s.state_hash();
    // Illegal input magnitude (>1) is a named rejection
    // even while paused (validation precedes the pause
    // contract); state intact. First-run red preserved:
    // the original test expected acceptance.
    FpsTpsInput illegal;
    illegal.move_x = 1.0;
    illegal.move_z = 1.0;
    REQUIRE(!s.frame(illegal).ok());
    REQUIRE(s.state_hash() == hash);
    FpsTpsInput busy;
    busy.move_x = 0.7;
    busy.move_z = 0.7;
    busy.fire = true;
    busy.interact = true;
    busy.jump = true;
    for (int f = 0; f < 60; ++f) REQUIRE(s.frame(busy).ok());
    REQUIRE(s.state_hash() == hash);
  }
}

TEST_CASE("b22 skinning dispatch plan anomaly matrix lavapipe execution",
          "[framework][b22]") {
  // Dispatch plan contract boundaries.
  REQUIRE(!plan_skinning_dispatch(0, 3, 0).ok());
  REQUIRE(!plan_skinning_dispatch(10, 0, 0).ok());
  REQUIRE(!plan_skinning_dispatch(10, 129, 0).ok());
  REQUIRE(!plan_skinning_dispatch(10, 3, 128).ok());  // unaligned
  REQUIRE(!plan_skinning_dispatch(
               static_cast<std::size_t>(kSkinningMaxGroupsX) * 64 + 1,
               3, 0)
               .ok());
  const auto plan1 = plan_skinning_dispatch(1, 3, 256);
  REQUIRE(plan1.ok());
  REQUIRE(plan1.value().groups_x == 1);
  REQUIRE(plan1.value().push.bone_offset_mat4 == 4);
  REQUIRE(plan_skinning_dispatch(64, 128, 0).value().groups_x == 1);
  REQUIRE(plan_skinning_dispatch(65, 128, 0).value().groups_x == 2);
  REQUIRE(!plan1.value().gpu_verified);

  // Weight anomaly matrix: one vertex per category.
  {
    SkinMesh mesh;
    auto add = [&](std::array<std::int32_t, 4> j,
                   std::array<float, 4> w) {
      SkinVertex v;
      v.position = {1, 0, 0};
      v.normal = {0, 1, 0};
      v.joints = j;
      v.weights = w;
      mesh.vertices.push_back(v);
    };
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    add({0, -1, -1, -1}, {1, 0, 0, 0});        // prepared
    add({0, 1, -1, -1}, {0.5f, 0.5f, 0, 0});  // prepared
    add({0, -1, -1, -1}, {2, 0, 0, 0});       // needs normalize
    add({0, -1, -1, -1}, {0, 0, 0, 0});       // zero sum
    add({0, 1, -1, -1}, {1.5f, -0.5f, 0, 0});// negative
    add({0, -1, -1, -1}, {nan, 0, 0, 0});     // non-finite
    add({0, -1, -1, -1}, {inf, 0, 0, 0});     // non-finite
    add({-1, -1, -1, -1}, {1, 0, 0, 0});      // no joint
    add({99, -1, -1, -1}, {1, 0, 0, 0});      // out of range
    const auto r = classify_skin_weights(mesh, 3);
    REQUIRE(r.vertices == 9);
    REQUIRE(r.prepared == 2);
    REQUIRE(r.needs_normalize == 1);
    REQUIRE(r.zero_sum == 1);
    REQUIRE(r.negative == 1);
    REQUIRE(r.non_finite == 2);
    REQUIRE(r.positive_without_joint == 1);
    REQUIRE(r.joint_out_of_range == 1);
    REQUIRE(!r.gpu_verified);
  }

  // Real dispatch through the RHI on the available
  // device (lavapipe software scope on this VM).
  const Skeleton skel = chain3();
  auto pose = skel.bind_pose;
  pose[1].rotation = {0, 0, 0.70710678f, 0.70710678f};
  SkinMesh raw;
  for (int i = 0; i < 130; ++i) {
    SkinVertex v;
    v.position = {0.5f + 0.01f * i, 0.1f * (i % 7), -0.05f * (i % 5)};
    v.normal = {0, 1, 0};
    v.joints = {2, 1, 0, -1};
    v.weights = {1.0f + 0.1f * (i % 3), 2.0f, 1.0f, 0.0f};
    raw.vertices.push_back(v);
  }
  SkinMesh mesh;
  WeightNormReport norm;
  REQUIRE(normalize_skin_weights(raw, &mesh, &norm).ok());
  // Two anomaly vertices appended unprepared: raw sum 2
  // (deviates by factor 2) and clamped joint index.
  {
    SkinVertex v;
    v.position = {2, 0, 0};
    v.normal = {0, 1, 0};
    v.joints = {2, -1, -1, -1};
    v.weights = {2, 0, 0, 0};
    mesh.vertices.push_back(v);
    SkinVertex u;
    u.position = {1, 0, 0};
    u.normal = {1, 0, 0};
    u.joints = {99, -1, -1, -1};
    u.weights = {1, 0, 0, 0};
    mesh.vertices.push_back(u);
  }
  const std::size_t vcount = mesh.vertices.size();  // 132
  std::vector<SkinnedVertex> cpu;
  {
    SkinMesh prepared_only;
    prepared_only.vertices.assign(mesh.vertices.begin(),
                                  mesh.vertices.begin() + 130);
    REQUIRE(skin_mesh_cpu(skel, pose, prepared_only, &cpu).ok());
  }
  BoneBufferAllocator alloc(65536);
  auto dummy = alloc.allocate(1);
  REQUIRE(dummy.ok());
  auto segment = alloc.allocate(3);
  REQUIRE(segment.ok());
  REQUIRE(segment.value().offset == 256);
  std::vector<std::uint8_t> packed;
  REQUIRE(pack_bone_buffer(skel, pose, &packed).ok());
  REQUIRE(alloc.write(segment.value(), packed).ok());
  const auto plan =
      plan_skinning_dispatch(vcount, 3, segment.value().offset);
  REQUIRE(plan.ok());
  REQUIRE(plan.value().groups_x == 3);  // ceil(132/64)

  wf::rhi::DeviceDesc desc;
  desc.enable_validation = true;
  auto created = wf::rhi::Device::create(desc);
  REQUIRE(created.ok());
  auto& device = *created.value();
  REQUIRE(device.capabilities().compute);
  REQUIRE(device.capabilities().storage_buffer);
  std::printf("DISPATCH22 device=%s software=%d type=%d\n",
              device.info().name.c_str(),
              device.info().software_device ? 1 : 0,
              static_cast<int>(device.info().type));

  auto make_buffer = [&](std::size_t bytes, const void* data) {
    wf::rhi::BufferDesc bd;
    bd.size = bytes;
    bd.usage = wf::rhi::BufferUsage::Storage |
               wf::rhi::BufferUsage::TransferDst |
               wf::rhi::BufferUsage::TransferSrc;
    bd.host_visible = true;
    auto buf = device.create_buffer(bd, data);
    REQUIRE(buf.ok());
    return buf.value();
  };
  const auto bones_buf =
      make_buffer(alloc.bytes().size(), alloc.bytes().data());
  std::vector<std::uint8_t> vin(vcount * kSkinningVertexInBytes, 0);
  for (std::size_t i = 0; i < vcount; ++i) {
    std::uint8_t* p = vin.data() + i * kSkinningVertexInBytes;
    const SkinVertex& v = mesh.vertices[i];
    const float pos[4] = {v.position.x, v.position.y, v.position.z, 1};
    const float nrm[4] = {v.normal.x, v.normal.y, v.normal.z, 0};
    std::memcpy(p, pos, 16);
    std::memcpy(p + 16, nrm, 16);
    std::memcpy(p + 32, v.joints.data(), 16);
    std::memcpy(p + 48, v.weights.data(), 16);
  }
  const auto vin_buf = make_buffer(vin.size(), vin.data());
  const auto vout_buf =
      make_buffer(vcount * kSkinningVertexOutBytes, nullptr);

  auto shader = device.create_shader_module(
      wf::shaders::kShader_skinning_comp.words,
      wf::shaders::kShader_skinning_comp.word_count);
  REQUIRE(shader.ok());
  wf::rhi::ComputePipelineDesc pd;
  pd.compute_shader = shader.value();
  for (std::uint32_t b = 0; b < 3; ++b) {
    wf::rhi::DescriptorBinding binding;
    binding.binding = b;
    binding.type = wf::rhi::DescriptorType::StorageBuffer;
    binding.stages = wf::rhi::kStageCompute;
    pd.descriptors.push_back(binding);
  }
  pd.push_constant_size = sizeof(SkinningPushConstants);
  auto pipeline = device.create_compute_pipeline(pd);
  REQUIRE(pipeline.ok());
  auto set = device.create_descriptor_set(pipeline.value());
  REQUIRE(set.ok());
  std::vector<wf::rhi::DescriptorWrite> writes(3);
  const wf::rhi::BufferHandle bufs[3] = {bones_buf, vin_buf, vout_buf};
  for (std::uint32_t b = 0; b < 3; ++b) {
    writes[b].binding = b;
    writes[b].type = wf::rhi::DescriptorType::StorageBuffer;
    writes[b].buffer = bufs[b];
  }
  REQUIRE(device.update_descriptor_set(set.value(), writes).ok());

  auto cmd = device.create_command_buffer();
  REQUIRE(cmd.ok());
  cmd.value()->begin();
  cmd.value()->barrier_buffer(vout_buf, wf::rhi::BufferAccess::None,
                              wf::rhi::BufferAccess::ComputeWrite);
  cmd.value()->bind_compute_pipeline(pipeline.value());
  cmd.value()->bind_descriptor_set(set.value());
  cmd.value()->push_constants(&plan.value().push,
                              sizeof(SkinningPushConstants));
  cmd.value()->dispatch(plan.value().groups_x, 1, 1);
  cmd.value()->barrier_buffer(vout_buf,
                              wf::rhi::BufferAccess::ComputeWrite,
                              wf::rhi::BufferAccess::TransferRead);
  cmd.value()->end();
  REQUIRE(device.submit_and_wait(*cmd.value()).ok());
  REQUIRE(device.validation_error_count() == 0);

  std::vector<float> out(vcount * 8, 0.0f);
  REQUIRE(device.read_buffer(vout_buf, 0, out.data(),
                             vcount * kSkinningVertexOutBytes)
              .ok());
  std::vector<SkinnedVertex> dispatched(vcount);
  double radius = 0.0;
  for (std::size_t i = 0; i < vcount; ++i) {
    dispatched[i].position = {out[i * 8], out[i * 8 + 1],
                              out[i * 8 + 2]};
    dispatched[i].normal = {out[i * 8 + 4], out[i * 8 + 5],
                            out[i * 8 + 6]};
    const auto& p = mesh.vertices[i].position;
    radius = std::max(radius, std::sqrt(double(p.x) * p.x +
                                        double(p.y) * p.y +
                                        double(p.z) * p.z));
  }
  // Prepared vertices vs CPU reference, pre-registered
  // criteria (software-scope dispatch evidence).
  std::vector<SkinnedVertex> dispatched_prepared(
      dispatched.begin(), dispatched.begin() + 130);
  SkinCompareReport cmp;
  REQUIRE(compare_skinned_vertices(cpu, dispatched_prepared, radius,
                                   &cmp)
              .ok());
  std::printf(
      "DISPATCH22 vertices=%zu groups=%u max_pos_err=%.3g "
      "tol=%.3g max_normal_deg=%.3g within=%d gpu_verified=%d\n",
      vcount, plan.value().groups_x, cmp.max_position_error,
      cmp.position_tolerance, cmp.max_normal_angle_deg,
      cmp.within_criteria ? 1 : 0, cmp.gpu_verified ? 1 : 0);
  REQUIRE(cmp.within_criteria);
  REQUIRE(!cmp.gpu_verified);
  // Anomaly vertices vs strict raw-sum simulation.
  ShaderSkinStrictResult strict;
  REQUIRE(skin_mesh_shader_sim_strict(alloc.bytes(),
                                      segment.value().offset, 3, mesh,
                                      &strict)
              .ok());
  REQUIRE(strict.contract_violations == 1);
  REQUIRE(strict.clamped_joints == 1);
  for (std::size_t i = 130; i < vcount; ++i) {
    REQUIRE(std::abs(dispatched[i].position.x -
                     strict.vertices[i].position.x) < 1e-5);
    REQUIRE(std::abs(dispatched[i].position.y -
                     strict.vertices[i].position.y) < 1e-5);
    REQUIRE(std::abs(dispatched[i].position.z -
                     strict.vertices[i].position.z) < 1e-5);
  }
  device.destroy_descriptor_set(set.value());
  device.destroy_compute_pipeline(pipeline.value());
  device.destroy_shader_module(shader.value());
  device.destroy_buffer(bones_buf);
  device.destroy_buffer(vin_buf);
  device.destroy_buffer(vout_buf);
}

TEST_CASE("b22 rts sustained long-run 5000 sixteen waves burst",
          "[framework][b22]") {
  // B22-05 continuation: 16 sustained waves at 5000
  // units (double batch19) with obstacle toggling and a
  // mid-drain burst reorder every 4th wave (superseded
  // requests cancel/stale, never lost); per-wave drain
  // latency, accounting identity, cache cap, state-size
  // stability. VM measurement, not a promise.
  RtsTdLevelDesc d;
  d.grid_w = 96;
  d.grid_h = 96;
  d.base_cell = 48 * 96 + 2;
  d.enemy_base_cell = 48 * 96 + 93;
  d.enemy_base_hp = 1e9;
  d.base_hp = 1e9;
  d.config.time_limit_s = 3600.0;
  for (int i = 0; i < 2500; ++i)
    d.units.push_back({true, 6.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  for (int i = 0; i < 2500; ++i)
    d.units.push_back({false, 72.0 + (i % 20) * 0.9,
                       std::min(8.0 + (i / 20) * 0.9, 90.0), 0.0});
  auto s = RtsTdSession::create(d).value();
  const std::uint64_t bytes_before = s.state_bytes_estimate();
  const double goals[][2] = {{88.5, 48.5}, {20.5, 20.5},
                             {88.5, 80.5}, {30.5, 70.5},
                             {15.5, 48.5}, {70.5, 15.5},
                             {48.5, 88.5}, {88.5, 20.5}};
  std::vector<double> frame_ms;
  std::vector<double> drain_frames;
  std::int64_t max_pending = 0;
  int bursts = 0;
  for (int wave = 0; wave < 16; ++wave) {
    REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
    REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                          goals[wave % 8][0], goals[wave % 8][1])
                .ok());
    REQUIRE(s.set_dynamic_obstacle(48, 48, wave % 2 == 0).ok());
    int frames = 0;
    bool burst_done = false;
    for (int f = 0; f < 8000; ++f) {
      const auto t0 = std::chrono::steady_clock::now();
      REQUIRE(s.frame().ok());
      const auto t1 = std::chrono::steady_clock::now();
      frame_ms.push_back(
          std::chrono::duration<double, std::milli>(t1 - t0).count());
      ++frames;
      const std::int64_t pending = s.path_stats().pending;
      REQUIRE(pending <= 5000);
      max_pending = std::max(max_pending, pending);
      if (wave % 4 == 3 && !burst_done && frames == 5 &&
          pending > 0) {
        // Burst reorder mid-drain: supersede in-flight
        // requests with a new goal.
        REQUIRE(s.select_box(0.0, 0.0, 96.0, 96.0).value() > 0);
        REQUIRE(s.issue_order(RtsTdOrderKind::AttackMove,
                              goals[(wave + 3) % 8][0],
                              goals[(wave + 3) % 8][1])
                    .ok());
        burst_done = true;
        ++bursts;
      }
      if (pending == 0 && (wave % 4 != 3 || burst_done)) break;
    }
    REQUIRE(s.path_stats().pending == 0);  // no starvation
    drain_frames.push_back(frames);
    for (int f = 0; f < 10; ++f) REQUIRE(s.frame().ok());
    REQUIRE(s.path_stats().pending == 0);
  }
  const auto stats = s.path_stats();
  const std::uint64_t bytes_after = s.state_bytes_estimate();
  REQUIRE(bursts == 4);
  REQUIRE(stats.requests_enqueued ==
          stats.requests_served + stats.cancelled +
              stats.stale_discarded);
  REQUIRE(stats.cache_entries <= 8192);
  double sum = 0.0;
  for (double v : frame_ms) sum += v;
  const double hit_rate =
      stats.cache_hits + stats.cache_misses == 0
          ? 0.0
          : static_cast<double>(stats.cache_hits) /
                static_cast<double>(stats.cache_hits +
                                    stats.cache_misses);
  std::printf(
      "STAB22 units=5000 waves=16 bursts=%d frames=%zu "
      "mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f "
      "max_ms=%.3f drain_p50=%.0f drain_p95=%.0f "
      "drain_p99=%.0f max_pending=%lld enqueued=%llu "
      "served=%llu cancelled=%llu stale=%llu hit_rate=%.3f "
      "cache_entries=%zu bytes_before=%llu bytes_after=%llu\n",
      bursts, frame_ms.size(),
      sum / static_cast<double>(frame_ms.size()),
      percentile22(frame_ms, 0.50), percentile22(frame_ms, 0.95),
      percentile22(frame_ms, 0.99),
      *std::max_element(frame_ms.begin(), frame_ms.end()),
      percentile22(drain_frames, 0.50),
      percentile22(drain_frames, 0.95),
      percentile22(drain_frames, 0.99),
      static_cast<long long>(max_pending),
      static_cast<unsigned long long>(stats.requests_enqueued),
      static_cast<unsigned long long>(stats.requests_served),
      static_cast<unsigned long long>(stats.cancelled),
      static_cast<unsigned long long>(stats.stale_discarded),
      hit_rate, stats.cache_entries,
      static_cast<unsigned long long>(bytes_before),
      static_cast<unsigned long long>(bytes_after));
  REQUIRE(s.alive_count(true) > 0);
}
